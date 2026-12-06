#include <QApplication>
#include <QCalendarWidget>
#include <QString>
#include <QtSql>
#include <QMessageBox>
#include <QProgressBar>
#include <QObject>
#include <QSettings>
#include <QTranslator>
#include <QLocale>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QVariant>
#include <QSysInfo>
#include <QFrame>
#include <time.h>
#include "accesso.h"
#include "mainwindow.h"
#include "splashscreen.h"
#include "settingsmanager.h"
#include "../initdb/connessione.h"
#include "fabariaapplication.h"
#include "queryexception.h"
#include "defines.h"
#include "minitutorial.h"
#include "splashscreen.h"
//Classi C++
#include <iostream>
#include "databasesql.h"
#include "tema.h"
#include "versione.h"
#include "aggiornamento_db.h"

using namespace std;
using namespace Defines;
using namespace DatabaseSql;

//I calendari seguono la lingua del programma, anche quando non e' quella del sistema
class LinguaCalendari : public QObject
{
public:
    using QObject::QObject;
    bool eventFilter(QObject *oggetto, QEvent *evento) override
    {
        if(evento->type() == QEvent::Polish)
            if(QCalendarWidget *calendario = qobject_cast<QCalendarWidget*>(oggetto))
                calendario->setLocale(localeDeiNomi());
        return false;
    }
};

static void addTutorial()
{
    MiniTutorial *mini = new MiniTutorial;
    mini->exec();
}

//Gli strumenti del database installati insieme al programma, su Windows e Mac:
//le copie di sicurezza li cercano nel PATH
static void aggiungi_strumenti_database()
{
#if defined(Q_OS_WIN)
    const QString cartella = QCoreApplication::applicationDirPath()+"/mariadb/bin";
#elif defined(Q_OS_MACOS)
    const QString cartella = "/Library/FabariaGest/mariadb/bin";
#else
    const QString cartella;
#endif
    if(!cartella.isEmpty() && QDir(cartella).exists())
        qputenv("PATH", QFile::encodeName(QDir::toNativeSeparators(cartella))+QDir::listSeparator().toLatin1()
                        +qgetenv("PATH"));
#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
    //I moduli di accesso del driver, necessari per collegarsi a MySQL e per le password ed25519
#if defined(Q_OS_WIN)
    const QString moduli = QCoreApplication::applicationDirPath()+"/moduli_mariadb";
#else
    const QString moduli = QCoreApplication::applicationDirPath()+"/../PlugIns/mariadb";
#endif
    if(QDir(moduli).exists())
        qputenv("MARIADB_PLUGIN_DIR", QFile::encodeName(moduli));
#endif
}

static void impostazioni()
{
    /**********************************
     *Impostazione della versione
     **********************************/
    //La riga delle impostazioni deve esistere, altrimenti gli aggiornamenti non scrivono nulla
    DatabaseSql::eseguiQuery("INSERT IGNORE INTO configurazione(id) VALUES(1)","configurazione",QVariantList());
    //Il database segue la versione del programma, scritta in CMakeLists.txt
    if(getConfigurazioneSql("VersioneFabariaGest").toString() != FABARIA_VERSIONE)
        updateConfigurazione("VersioneFabariaGest='"+Defines::testoSql(FABARIA_VERSIONE)+"'");

    /**********************************
     *Impostazione dei backup
     **********************************/
    //Senza un esercizio gli elenchi dei documenti resterebbero vuoti
    if(getConfigurazioneSql("Esercizioconfigurazione").toInt() <= 0)
        updateConfigurazione("Esercizioconfigurazione='"+QString::number(QDate::currentDate().year())+"'");

    if(getConfigurazioneSql("BackupDate").toString().length() == 0){
            QDate curDate = QDate::currentDate();
             updateConfigurazione("BackupDate='"+Defines::testoSql(curDate.toString("yyyy-MM-dd"))+"'");
    }

    /**********************************
     *Impostazione degli aggiornamenti
     **********************************/
    if(getPreferenzeSql("AggEn").toBool() == false)
        updatePreferenze("AggEn='1'");

    /*************************
     *Impostazione dei plugin
     *************************/
    if(getConfigurazioneSql("PluginLoad").toString().length() == 0)
        updateConfigurazione("PluginLoad='dbbkrs_plugin, checkdatabase_plugin, inventario_plugin'");
    

    /*************************
     *Impostazione del tema
     *************************/
    if(getPreferenzeSql("SelTema").toString() == "")
    {
        updatePreferenze("SelTema='Default'");
    }
    
    if(getConfigurazioneSql("CartellaLOG").toString() == "")
    {   
	    updateConfigurazione("CartellaLOG='"+Defines::testoSql(QDir::homePath())+"/fabaria/log/FABARIALOG.txt'");
    }
}

//I testi del programma sono scritti in italiano: la traduzione si carica solo per l'inglese.
//La lingua si decide prima di collegarsi, cosi' vale anche per le prime finestre
static void traduzione(SettingsManager *settings)
{
    const QString lingua = linguaDelProgramma(settings->generalValue("Interfaccia/lingua_scelta").toString());
    qApp->setProperty("lingua", lingua);
    if(lingua != "English")
        return;
    QTranslator *translator = new QTranslator(qApp);
    if(translator->load(":/language/English"))
        qApp->installTranslator(translator);
    else
        qWarning() << "Traduzione inglese non trovata";
}

//Il programma di installazione di Windows e Mac lascia la scelta fra database su questo computer e
//database su un altro computer in un file comune a tutti gli utenti del computer
static QString file_collegamento()
{
#if defined(Q_OS_WIN)
    return qEnvironmentVariable("ProgramData", "C:/ProgramData")+"/FabariaGest/collegamento.txt";
#elif defined(Q_OS_MAC)
    return "/Library/FabariaGest/collegamento.txt";
#else
    return QString();
#endif
}

//Applica la scelta dell'installatore, una sola volta per ogni file. true se il programma deve aprire
//la procedura guidata sul collegamento a un altro computer, perche' mancano i dati del server
static bool importa_collegamento(SettingsManager *settings)
{
    const QFileInfo info(file_collegamento());
    if(!info.isFile())
        return false;
    const QString marca = info.lastModified().toString(Qt::ISODateWithMs);
    if(settings->generalValue("Database/collegamento_installatore").toString() == marca)
        return false;
    QFile file(info.filePath());
    if(!file.open(QIODevice::ReadOnly))
        return false;
    QMap<QString,QString> voci;
    for(QString riga : QString::fromUtf8(file.readAll()).split('\n')){
        riga.remove(QChar(0xFEFF));
        if(riga.endsWith('\r'))
            riga.chop(1);
        const int uguale = riga.indexOf('=');
        if(uguale > 0)
            voci.insert(riga.left(uguale).trimmed().toLower(), riga.mid(uguale+1));
    }
    file.close();
    settings->setGeneralValue("Database/collegamento_installatore", marca);

    const QString modo = voci.value("modo").trimmed().toLower();
    if(modo == "locale"){
        settings->setGeneralValue("Database/databaselocale", "locale");
        return false;
    }
    if(modo != "client")
        return false;
    const QString indirizzo = voci.value("indirizzo").trimmed();
    if(indirizzo.isEmpty())
        //Un computer gia' collegato a un server non deve rispondere di nuovo
        return settings->generalValue("Database/databaselocale").toString() != "server"
                || settings->generalValue("DatabaseServer/indirizzoip").toString().isEmpty();
    settings->setGeneralValue("Database/databaselocale", "server");
    settings->setGeneralValue("DatabaseServer/indirizzoip", indirizzo);
    settings->setGeneralValue("DatabaseServer/portadb", voci.value("porta").toInt() > 0 ? voci.value("porta").toInt() : 3306);
    settings->setGeneralValue("DatabaseServer/nomedb", voci.value("database").trimmed());
    settings->setGeneralValue("DatabaseServer/userdb", voci.value("utente").trimmed());
    settings->setGeneralValue("DatabaseServer/passdb", voci.value("password").toLatin1().toBase64());
    //Contiene la password: se l'utente puo' cancellarlo non resta in giro
    QFile::remove(info.filePath());
    return false;
}

int main(int argc, char *argv[])
{

  try{
    FabariaApplication a(argc, argv);
    aggiungi_strumenti_database();
    //Il tema va applicato prima di creare le finestre
    Tema::applica(Tema::salvato());
    QPixmap image(":/images/splash.png");
    SplashScreen *splash = new SplashScreen(image,0);
    SettingsManager *settings = new SettingsManager;
    traduzione(settings);
    a.installEventFilter(new LinguaCalendari(&a));
    splash->show();

    time_t t;
    t = time(NULL);

    splash->showMessages(QString(qApp->translate("main","Avvio applicazione")));

    a.processEvents();
    splash->showMessages(QString(qApp->translate("main","Avvio database")));

    a.processEvents();
    splash->showMessages(QString(qApp->translate("main","Avvio traduzione"))); 
    
    connessione *conn = new connessione("inizio",0,Qt::FramelessWindowHint);
    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL");
     //Scelta fatta dal programma di installazione
     const bool guidaRemoto = importa_collegamento(settings);
     if(guidaRemoto)
         settings->setGeneralValue("Database/procedura_guidata",true);
     //Scelta del database chiesta dalle preferenze
     if(settings->generalValue("Database/procedura_guidata",false).toBool()){
         settings->setGeneralValue("Database/procedura_guidata",false);
         splash->hide();
         conn->confread();
         if(guidaRemoto)
             conn->scegliRemoto();
         //Se si sceglie un database il programma si riavvia
         conn->exec();
         delete splash;
         return EXIT_SUCCESS;
     }
     /*************************
     *Impostazione del database
     *************************/
     if(settings->generalValue("Database/databaselocale","locale").toString()== "locale"){
         db.setHostName("localhost");
         db.setDatabaseName("fabaria");
         db.setUserName("fabaria");
         db.setPassword("fabaria");
     }
     else if(settings->generalValue("Database/databaselocale","server").toString()== "server"){
         db.setHostName(settings->generalValue("DatabaseServer/indirizzoip",QVariant()).toString());
         db.setPort(settings->generalValue("DatabaseServer/portadb",QVariant()).toInt());
         db.setDatabaseName(settings->generalValue("DatabaseServer/nomedb",QVariant()).toString());
         db.setUserName(settings->generalValue("DatabaseServer/userdb",QVariant()).toString());
         db.setPassword(Base64ToAscii(settings->generalValue("DatabaseServer/passdb",QVariant()).toString()));
     }
     //Dove ci sono gli utenti ci si collega con il proprio, non con l'account comune
     bool con_utenti = settings->generalValue("Database/accesso_utenti",false).toBool();
     bool aperto = false;
     if(!con_utenti){
         aperto = DatabaseSql::apri(db);
         if(aperto && Accesso::richiesto(db)){
             settings->setGeneralValue("Database/accesso_utenti",true);
             db.close();
             aperto = false;
             con_utenti = true;
         }
     }
     if(con_utenti){
         splash->hide();
         if(!Accesso::accedi(db, settings)){
             delete splash;
             return EXIT_SUCCESS;
         }
         aperto = true;
         splash->show();
     }
     if(aperto)
         connessione::regole_del_server(db);
     //Il database preparato dal programma di installazione e' ancora vuoto:
     //le tabelle si creano senza chiedere nulla. Se non riesce segue la procedura guidata
     if(aperto && db.tables().isEmpty()
             && settings->generalValue("Database/databaselocale","locale").toString() == "locale"){
         splash->showMessages(QString(qApp->translate("main","Preparazione del database")));
         a.processEvents();
         conn->creadb(db,"fabaria","localhost","fabaria","fabaria",QDate::currentDate().year(),false);
     }
     //Senza database, o con un database ancora vuoto, si passa alla creazione
     if(!aperto || !db.tables().contains("configurazione", Qt::CaseInsensitive)){
         splash->hide();
         QMessageBox MsgBox;
         MsgBox.setText(aperto ? qApp->translate("main","Il database è vuoto")
                               : qApp->translate("main","Errore di connessione al DB"));
         MsgBox.setInformativeText(aperto ? qApp->translate("main","Ora viene creato.")
                                   : qApp->translate("main","Controllare di aver installato MySql e di aver creato il DB fabaria"));
         MsgBox.setIcon(QMessageBox::Warning);
         if(!aperto)
             MsgBox.setDetailedText(db.hostName()+":"+QString::number(db.port() > 0 ? db.port() : 3306)
                                    +"\n"+db.lastError().text());
         MsgBox.exec();
         qDebug() << db.lastError().text();
         //Se il database viene creato il programma si riavvia
         conn->exec();
         delete splash;
         return EXIT_FAILURE;
     }
     else
     {     
        splash->showMessages(QString(qApp->translate("main","Connessione al database avvenuta con successo")));
        a.processEvents();
            //Un database di una versione precedente va prima aggiornato
            splash->hide();
            if(!AggiornamentoDb::all_avvio()){
                delete splash;
                return EXIT_FAILURE;
            }
            Accesso::allineaDiritti();
            DatabaseSql::cifra_account_rete(db);
            splash->show();
            splash->avanzamento(qApp->translate("main","Lettura delle impostazioni..."), 40);
            //Visualizzo le impostazioni
            impostazioni();
             Accesso::registraAccesso(settings);
             Accesso::proteggiSchermate();
             //La finestra compare quando i dati sono gia' letti
             splash->avanzamento(qApp->translate("main","Caricamento dei dati..."), 70);
             MainWindow *w = new MainWindow();
             splash->avanzamento(qApp->translate("main","Apertura del programma..."), 100);
             w->leggi_posizione();
             w->show();
             a.processEvents();
             splash->hide();
             if(getConfigurazioneSql("Tutorial").toBool() == 0)
             {
                    addTutorial();
             }
            LOG_FILE(qApp->translate("main","Avvio FabariaGest"),LOG_INFO_ALL,QIODevice::Append);
     }

     delete splash;
     
     return a.exec();
    }
    //Errori sorti durante l'avvio, prima del ciclo degli eventi
    catch(const FabariaException &e)
    {
      qCritical() << qApp->translate("main","Software chiuso inaspettatamente") << e.what();
    }
    return EXIT_FAILURE;
}
