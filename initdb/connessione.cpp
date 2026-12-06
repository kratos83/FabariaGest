#include "connessione.h"
#include "ui_connessione.h"
#include <QtSql>
#include <QSqlDatabase>
#include <QMessageBox>
#include <QTextStream>
#include <stdio.h>
#include <stdlib.h>
#include <QSettings>
#include <QtGui/QtGui>
#include "../fabaria/defines.h"
#include "../fabaria/databasesql.h"
#include "../fabaria/queryexception.h"
#include "../fabaria/tema.h"

using namespace Defines;
using namespace DatabaseSql;

namespace {

//La connessione usata da tutto il programma: si riconfigura quella esistente
QSqlDatabase connessione_predefinita()
{
    QSqlDatabase db = QSqlDatabase::contains()
            ? QSqlDatabase::database(QLatin1String(QSqlDatabase::defaultConnection), false)
            : QSqlDatabase::addDatabase("QMYSQL");
    db.close();
    return db;
}

//Le istruzioni dello script di installazione, senza commenti. Si tralasciano quelle che
//sceglierebbero un altro database, cancellerebbero tabelle o servono solo alla velocita'
QStringList istruzioni(const QString &script)
{
    static const char *const escluse[] = { "CREATE DATABASE", "USE ", "DROP TABLE", "LOCK TABLES",
                                           "UNLOCK TABLES", "/*!40000 ALTER TABLE" };
    QStringList elenco;
    QString corrente;
    for(const QString &linea : script.split('\n')){
        const QString pulita = linea.trimmed();
        if(pulita.isEmpty() || (corrente.isEmpty() && pulita.startsWith("--")))
            continue;
        corrente += linea+'\n';
        if(!pulita.endsWith(';'))
            continue;
        const QString istruzione = corrente.trimmed();
        corrente.clear();
        bool utile = true;
        for(const char *inizio : escluse)
            utile = utile && !istruzione.startsWith(QLatin1String(inizio), Qt::CaseInsensitive);
        if(utile)
            elenco << istruzione;
    }
    return elenco;
}

}

connessione::connessione(QString inizio_update,QWidget *parent, Qt::WindowFlags f) :
    QDialog(parent),
    m_inizio(inizio_update)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlags(f);
    //Centro la schermata
    QRect reale = screenFromWidget(this)->geometry();
    int x = (reale.width()-width())/2;
    int y = (reale.height()-height())/2;
    move(x,y);
    connect(p_crea,SIGNAL(clicked()),this,SLOT(connetti()));
    connect(open_db,SIGNAL(clicked()),this,SLOT(connettidatabase()));
    connect(dat_locale,SIGNAL(clicked(bool)),this,SLOT(add_vis_groupbox(bool)));
    connect(dat_remoto,SIGNAL(clicked(bool)),this,SLOT(add_vis_groupbox(bool)));
    connect(m_ind,SIGNAL(clicked(bool)),this,SLOT(vis_main()));
    connect(m_ind_1,SIGNAL(clicked(bool)),this,SLOT(vis_main()));
    timer = new QTimer(this);
    manager = new SettingsManager;
    prog=0;
    textEdit->setReadOnly(true);
    setModal(true);
    password->setEchoMode(QLineEdit::Password);
    pwd_lan->setEchoMode(QLineEdit::Password);
    //m_ind_1->setVisible(false);
}

connessione::~connessione()
{
}

//Creazione del database su questo computer
void connessione::connetti(){

    const QList<QWidget*> altri = { open_db, ip_dat, port, n_dat_lan, user, pwd_lan, p_crea };
    for(QWidget *campo : altri)
        campo->setEnabled(false);
    add_vis_groupbox(true);

    QSqlDatabase db = connessione_predefinita();
    db.setHostName("localhost");
    db.setPort(-1);
    db.setUserName("root");
    db.setPassword(password->text());
    manager->setGeneralValue("Database/password",password->text().toLatin1().toBase64());
    manager->setGeneralValue("Database/databaselocale","locale");

    if(creadb(db,"fabaria","localhost","root",password->text(),QDate::currentDate().year(),true))
        messaggio();
    else
        for(QWidget *campo : altri)
            campo->setEnabled(true);
}

bool connessione::isNull(){
    return false;
}

void connessione::errore(const QString &testo, const QString &dettaglio)
{
    textEdit->append(testo);
    QMessageBox box(QMessageBox::Warning, "FabariaGest", testo, QMessageBox::Ok, this);
    box.setInformativeText(dettaglio);
    box.exec();
}

//true se il database e' pronto. Le tabelle si creano solo in un database vuoto:
//quelle esistenti non vengono mai modificate
bool connessione::creadb(QSqlDatabase db, QString db_fabaria, QString hostname, QString user, QString m_password,
                         int year, bool locale){

    //Prima senza indicare il database, che potrebbe non esistere ancora
    db.close();
    db.setDatabaseName(QString());
    if(!DatabaseSql::apri(db)){
        errore(tr("Errore di connessione al DB"),
               tr("Controllare che MariaDB sia avviato e che utente e password siano corretti.")
               +"\n"+db.lastError().text());
        return false;
    }
    QSqlQuery query(db);
    const bool creato = query.exec("CREATE DATABASE IF NOT EXISTS `"+QString(db_fabaria).replace('`',"``")
                                   +"` CHARACTER SET utf8 COLLATE utf8_general_ci");
    const QString erroreCreazione = query.lastError().text();
    db.close();
    db.setDatabaseName(db_fabaria);
    if(!DatabaseSql::apri(db)){
        errore(tr("Impossibile creare il database %1").arg(db_fabaria),
               creato ? db.lastError().text() : erroreCreazione);
        return false;
    }

    regole_del_server(db);
    const QStringList presenti = db.tables();
    if(presenti.isEmpty()){
        if(!crea_tabelle(db))
            return false;
        try{
            insertQuery("INSERT INTO anno(anno_ins) VALUES("+QString::number(year)+")","anno");
            if(m_inizio == "inizio"){
                QStringList m_conf;
                m_conf << "'1'"  <<  "''" << "''" << "''" << "''" << "''" << "''"
                       << QString("'"+QString::number(year)+"'") << "''"  << "''" << "''" << "''" <<
                        "''" << QString("'locale'") << QString("'"+Defines::testoSql(hostname)+"'") <<
                        QString("'fabaria'") << QString("'"+Defines::testoSql(user)+"'") <<
                        QString("'"+Defines::testoSql(m_password.toLatin1().toBase64())+"'") <<
                        "''" << "''" << "''" << "''" << "''" << "''" << "''"  << "''" << "''" <<
                        QString("'"+QString::number(year)+"'") << "''";
                insertConfigurazione(m_conf.join(","));
            }
        }
        catch(const FabariaException &e)
        {
            elimina_tabelle(db);
            errore(tr("Configurazione del database non riuscita"), QString::fromUtf8(e.what()));
            return false;
        }
    }
    else if(!presenti.contains("configurazione", Qt::CaseInsensitive)){
        errore(tr("Il database %1 contiene già delle tabelle ma non è un database di FabariaGest completo")
               .arg(db_fabaria), tr("Svuotalo oppure ripristina una copia di sicurezza."));
        return false;
    }
    else
        textEdit->append(tr("Database già presente: le tabelle non vengono modificate."));

    //L'utente con cui il programma si collega al database di questo computer.
    //Tre comandi, validi sia su MariaDB sia su MySQL
    if(locale){
        const QStringList comandi = {
            "CREATE USER IF NOT EXISTS 'fabaria'@'localhost' IDENTIFIED BY 'fabaria'",
            "ALTER USER 'fabaria'@'localhost' IDENTIFIED BY 'fabaria'",
            "GRANT ALL PRIVILEGES ON `"+db_fabaria+"`.* TO 'fabaria'@'localhost'"};
        for(const QString &comando : comandi)
            if(!query.exec(comando)){
                errore(tr("Impossibile creare l'utente fabaria del database"), query.lastError().text());
                return false;
            }
    }
    //Vale per un database nuovo come per uno gia' presente
    cifra_account_rete(db);
    m_cifratura = cifrato(db) ? tr("Il collegamento al database è cifrato.")
                              : tr("Il server non offre la cifratura del collegamento.");
    textEdit->append(m_cifratura);
    return true;
}

void connessione::regole_del_server(QSqlDatabase db)
{
    QSqlQuery query(db);
    if(query.exec("SELECT VERSION()") && query.next()
            && !query.value(0).toString().contains("MariaDB", Qt::CaseInsensitive))
        //Date a zero e raggruppamenti si comportano come su MariaDB
        query.exec("SET SESSION sql_mode='STRICT_TRANS_TABLES,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION'");
}

//Esegue lo script di installazione incorporato nel programma
QStringList connessione::istruzioni_installazione(QString *motivo)
{
    QFile file(":/installdb/install_db.sql");
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        if(motivo)
            *motivo = file.errorString();
        return QStringList();
    }
    return istruzioni(QString::fromUtf8(file.readAll()));
}

bool connessione::crea_tabelle(QSqlDatabase db){

    QString motivo;
    const QStringList elenco = istruzioni_installazione(&motivo);
    if(elenco.isEmpty()){
        errore(tr("Script di installazione non trovato"), motivo);
        return false;
    }
    textEdit->append(tr("Creazione delle tabelle in corso..."));
    progressBar->setRange(0, elenco.size());

    QSqlQuery query(db);
    for(int i = 0; i < elenco.size(); ++i){
        if(!query.exec(elenco.at(i))){
            const QString dettaglio = query.lastError().text()+"\n"+elenco.at(i).left(200);
            elimina_tabelle(db);
            errore(tr("Creazione delle tabelle non riuscita"), dettaglio);
            return false;
        }
        progressBar->setValue(i+1);
        qApp->processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    return true;
}

//Dopo un errore il database torna vuoto, cosi' si puo' riprovare.
//Si usa solo se era vuoto prima di cominciare
void connessione::elimina_tabelle(QSqlDatabase db){

    QSqlQuery query(db);
    query.exec("SET FOREIGN_KEY_CHECKS=0");
    for(const QString &tabella : db.tables())
        query.exec("DROP TABLE `"+tabella+"`");
}

void connessione::messaggio(){
    textEdit->append(tr("Creazione db strutturata con successo...."));
    QMessageBox::information(this,"FabariaGest",tr("Database pronto. Il programma si riavvia.")+"\n\n"+m_cifratura);
    //Il nuovo processo deve sopravvivere alla chiusura di quello corrente
    QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
    exit(0);
}

//Collegamento a un database su un server
void connessione::connettidatabase(){

    if(ip_dat->text().length() == 0 || n_dat_lan->text().length() == 0 || user->text().length() == 0 || pwd_lan->text().length() == 0){
        QMessageBox MsgBox2;
        MsgBox2.setText(tr("Errore di connessione al DB"));
        MsgBox2.setInformativeText(tr("Verificare che i dati siano corretti"));
        MsgBox2.setWindowTitle("Fabaria");
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/images/logo1.png"), QSize(), QIcon::Normal, QIcon::Off);
        MsgBox2.setWindowIcon(icon);
        MsgBox2.setIcon(QMessageBox::Warning);
        MsgBox2.exec();
        Tema::segnalaCampo(ip_dat);
        Tema::segnalaCampo(n_dat_lan);
        Tema::segnalaCampo(user);
        Tema::segnalaCampo(pwd_lan);
    }
    else{
        p_crea->setEnabled(false);
        QSqlDatabase db = connessione_predefinita();
        db.setHostName(ip_dat->text());
        db.setPort(port->value());
        db.setUserName(user->text());
        db.setPassword(pwd_lan->text());
        manager->setGeneralValue("DatabaseServer/indirizzoip",ip_dat->text());
        manager->setGeneralValue("DatabaseServer/portadb",port->value());
        manager->setGeneralValue("DatabaseServer/nomedb",n_dat_lan->text());
        manager->setGeneralValue("DatabaseServer/userdb",user->text());
        manager->setGeneralValue("DatabaseServer/passdb",pwd_lan->text().toLatin1().toBase64());
        manager->setGeneralValue("Database/databaselocale","server");
        if(!creadb(db,n_dat_lan->text(),ip_dat->text(),user->text(),pwd_lan->text(),QDate::currentDate().year(),false)){
            p_crea->setEnabled(true);
            return;
        }
        if(m_inizio == "inizio"){
            QStringList m_list;
            m_list << QString("DatabaseServerIP='"+Defines::testoSql(ip_dat->text())+"'") <<
                      QString("DatabaseServerPortaDB='"+QString::number(port->value())+"'") <<
                      QString("DatabaseServerNomeDB='"+Defines::testoSql(n_dat_lan->text())+"'") <<
                      QString("DatabaseServerUserDB='"+Defines::testoSql(user->text())+"'") <<
                      QString("DatabaseServerPWD='"+Defines::testoSql(pwd_lan->text().toLatin1().toBase64())+"'") <<
                      QString("DatabaseLocale='server'");
            try{
                updateConfigurazione(m_list.join(","));
            }
            catch(const FabariaException &e)
            {
                errore(tr("Configurazione del database non riuscita"), QString::fromUtf8(e.what()));
                p_crea->setEnabled(true);
                return;
            }
        }
        messaggio();
    }
}

void connessione::confread(){

    ip_dat->setText(manager->generalValue("DatabaseServer/indirizzoip").toString());
    port->setValue(manager->generalValue("DatabaseServer/portadb").toInt());
    n_dat_lan->setText(manager->generalValue("DatabaseServer/nomedb").toString());
    user->setText(manager->generalValue("DatabaseServer/userdb").toString());
    pwd_lan->setText(Base64ToAscii(manager->generalValue("DatabaseServer/passdb").toString()));
}

bool connessione::add_vis_groupbox(bool vis)
{
    if(dat_locale->isChecked() == vis)
    {
      stackedWidget->setCurrentIndex(1);
    }
    else if(dat_remoto->isChecked() == vis)
    {
      stackedWidget->setCurrentIndex(2);
    }

    return vis;
}

void connessione::closeEvent(QCloseEvent *event){

    event->ignore();

}

QString connessione::Base64ToAscii(QString String){

    QByteArray ByteArray1=String.toUtf8();

    const char* chArr1=ByteArray1.constData();

    QByteArray ByteArray2=QByteArray::fromBase64(chArr1);

    const char* chArr2=ByteArray2.constData();

    return QString::fromUtf8(chArr2);
}

void connessione::vis_main()
{
  stackedWidget->setCurrentIndex(0);
}

void connessione::scegliRemoto()
{
  dat_remoto->setChecked(true);
  stackedWidget->setCurrentIndex(2);
}

