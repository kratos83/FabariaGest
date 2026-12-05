#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
#include <QStringList>
#include "db_bk_rs.h"
#include "cifratura.h"
#include <QInputDialog>
#include <functional>
#include <QFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include "ui_db_bk_rs.h"
#include <QApplication>
#include <QLineEdit>
#include <QtGui>
#include <QTextStream>
#include <QtSql>

/**********************************************************
 * Salvataggio e ripristino del database tramite i programmi
 * di MySQL/MariaDB, senza passare dalla shell: i percorsi
 * con spazi funzionano e l'esito viene controllato.
 * *********************************************************/
namespace {

//Cerca il programma prima nella cartella del server, poi nel PATH
QString trovaProgramma(const QString &cartella, const QStringList &nomi)
{
    if(!cartella.isEmpty()){
        for(const QString &nome : nomi){
            const QString percorso = QStandardPaths::findExecutable(nome, QStringList(cartella));
            if(!percorso.isEmpty())
                return percorso;
        }
    }
    for(const QString &nome : nomi){
        const QString percorso = QStandardPaths::findExecutable(nome);
        if(!percorso.isEmpty())
            return percorso;
    }
    return nomi.last();
}

//"alimenta" scrive i dati in ingresso, "raccogli" riceve quelli in uscita: servono alle copie
//cifrate, che in chiaro non devono toccare il disco
bool esegui(const QString &programma, QStringList argomenti, const QString &host,
                   const QString &password, const QString &fileIngresso,
                   const QString &fileUscita, QString *errore,
                   const std::function<bool(QProcess&)> &alimenta = nullptr,
                   const std::function<bool(const QByteArray&)> &raccogli = nullptr)
{
    argomenti.prepend("--user=root");
    if(!host.isEmpty())
        argomenti.prepend("--host="+host);

    QProcess processo;
    //La password non compare nell'elenco dei processi
    QProcessEnvironment ambiente = QProcessEnvironment::systemEnvironment();
    if(!password.isEmpty())
        ambiente.insert("MYSQL_PWD", password);
    processo.setProcessEnvironment(ambiente);

    if(!fileIngresso.isEmpty())
        processo.setStandardInputFile(fileIngresso);
    if(!fileUscita.isEmpty())
        processo.setStandardOutputFile(fileUscita);

    processo.start(programma, argomenti);
    bool riuscito = processo.waitForStarted();
    if(riuscito && alimenta){
        riuscito = alimenta(processo);
        processo.closeWriteChannel();
    }
    if(riuscito && raccogli){
        while(processo.waitForReadyRead(-1))
            riuscito = raccogli(processo.readAllStandardOutput()) && riuscito;
    }
    if(processo.state() != QProcess::NotRunning)
        processo.waitForFinished(-1);
    if(riuscito && raccogli)
        riuscito = raccogli(processo.readAllStandardOutput());
    if(!riuscito || processo.exitStatus() != QProcess::NormalExit || processo.exitCode() != 0){
        *errore = QString::fromLocal8Bit(processo.readAllStandardError()).trimmed();
        if(errore->isEmpty())
            *errore = processo.errorString();
        return false;
    }
    return true;
}

//Il file di destinazione viene sostituito solo se il salvataggio riesce
bool eseguiBackup(const QString &cartella, const QString &host, const QString &password,
                   const QString &fileName, const QString &segreta, QString *errore)
{
    const QString parziale = fileName+".part";
    const QString programma = trovaProgramma(cartella, QStringList() << "mariadb-dump" << "mysqldump");

    bool riuscito;
    if(segreta.isEmpty())
        riuscito = esegui(programma, QStringList() << "--databases" << "fabaria", host, password,
                          QString(), parziale, errore);
    else{
        QFile scritto(parziale);
        if(!scritto.open(QIODevice::WriteOnly)){
            *errore = parziale;
            return false;
        }
        Cifratura::Scrittore cifratore(&scritto, segreta);
        riuscito = esegui(programma, QStringList() << "--databases" << "fabaria", host, password,
                          QString(), QString(), errore, nullptr,
                          [&](const QByteArray &dati){ return cifratore.scrivi(dati); })
                && cifratore.chiudi() && scritto.flush();
    }
    if(!riuscito){
        QFile::remove(parziale);
        return false;
    }

    QFile::remove(fileName);
    if(!QFile::rename(parziale, fileName)){
        *errore = parziale;
        return false;
    }
    return true;
}

bool eseguiRestore(const QString &cartella, const QString &host, const QString &password,
                    const QString &fileName, const QString &segreta, QString *errore)
{
    const QString programma = trovaProgramma(cartella, QStringList() << "mariadb" << "mysql");
    const QStringList argomenti = QStringList() << "--one-database" << "fabaria";
    if(segreta.isEmpty())
        return esegui(programma, argomenti, host, password, fileName, QString(), errore);
    return esegui(programma, argomenti, host, password, QString(), QString(), errore, [&](QProcess &processo){
        return Cifratura::decifra(fileName, segreta, [&](const QByteArray &dati){
            processo.write(dati);
            //Non si accumula in memoria piu' di quanto il database riesce a leggere
            while(processo.bytesToWrite() > 1024*1024)
                if(!processo.waitForBytesWritten(-1))
                    return false;
            return processo.state() != QProcess::NotRunning;
        }) == Cifratura::Riuscito
                && (processo.bytesToWrite() == 0 || processo.waitForBytesWritten(-1));
    });
}

//Password per cifrare una copia nuova; vuota: non si cifra. false: si rinuncia
bool passwordNuova(QWidget *parent, QString *segreta)
{
    while(true){
        bool confermato = false;
        const QString prima = QInputDialog::getText(parent, "FabariaGest",
                QObject::tr("Password con cui cifrare la copia (almeno 8 caratteri).\n"
                            "Senza questa password la copia non si potrà ripristinare.\n"
                            "Lascia vuoto per una copia non cifrata."),
                QLineEdit::Password, QString(), &confermato);
        if(!confermato)
            return false;
        if(prima.isEmpty()){
            segreta->clear();
            return true;
        }
        if(prima.size() < 8){
            QMessageBox::warning(parent, "FabariaGest", QObject::tr("La password deve avere almeno 8 caratteri."));
            continue;
        }
        const QString seconda = QInputDialog::getText(parent, "FabariaGest", QObject::tr("Ripeti la password"),
                                                      QLineEdit::Password, QString(), &confermato);
        if(!confermato)
            return false;
        if(prima == seconda){
            *segreta = prima;
            return true;
        }
        QMessageBox::warning(parent, "FabariaGest", QObject::tr("Le due password sono diverse."));
    }
}

//La password di una copia cifrata; prima di ripristinarla la si legge tutta, cosi' una
//password sbagliata o un file rovinato si scoprono senza aver toccato il database
bool passwordCopia(QWidget *parent, const QString &file, QString *segreta)
{
    while(true){
        bool confermato = false;
        *segreta = QInputDialog::getText(parent, "FabariaGest", QObject::tr("La copia è cifrata: scrivi la sua password"),
                                         QLineEdit::Password, QString(), &confermato);
        if(!confermato)
            return false;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const Cifratura::Esito esito = Cifratura::decifra(file, *segreta, [](const QByteArray &){ return true; });
        QApplication::restoreOverrideCursor();
        if(esito == Cifratura::Riuscito)
            return true;
        if(esito != Cifratura::PasswordErrata){
            QMessageBox::warning(parent, "FabariaGest", QObject::tr("Il file è danneggiato o incompleto."));
            return false;
        }
        QMessageBox::warning(parent, "FabariaGest", QObject::tr("Password errata."));
    }
}

}

db_bk_rs::db_bk_rs(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    connect(bak_but,SIGNAL(clicked()),this,SLOT(crea_backup()));
    connect(ripr_but,SIGNAL(clicked()),this,SLOT(restore_db()));
    connect(chiudi,SIGNAL(clicked()),this,SLOT(esci()));
#ifdef Q_OS_WIN
    settingsDir = new QDir(QDir::homePath()+"/fabaria/");
#else
    settingsDir = new QDir(QDir::homePath()+"/.fabaria/");
#endif

    general = new QSettings(settingsDir->path()+"/config.conf",QSettings::IniFormat);
}

db_bk_rs::~db_bk_rs()
{
}

void db_bk_rs::crea_backup()
{
    QString segreta;
    if(!passwordNuova(this, &segreta))
        return;
    const QString estensione = segreta.isEmpty() ? ".sql" : ".fgsql";
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save file"), "*"+estensione,
                                                    "Database(*"+estensione+");;"+tr("Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;

    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(estensione, Qt::CaseInsensitive))
        fileName += estensione;

    const bool server = general->value("Database/databaselocale").toString() == "server";
    const QString host = server ? general->value("DatabaseServer/indirizzoip").toString() : QString();
    const QString password = Base64ToAscii(server ? general->value("DatabaseServer/passdb").toString() : general->value("Database/password").toString());

    QString errore;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool riuscito = eseguiBackup(QString(), host, password, fileName, segreta, &errore);
    QApplication::restoreOverrideCursor();

    QMessageBox MsgBox;
    MsgBox.setText(tr("Backup database..."));
    if(riuscito){
        MsgBox.setInformativeText(tr("Backup database effettuato correttamente..."));
        MsgBox.setIcon(QMessageBox::Information);
    }
    else{
        MsgBox.setInformativeText(tr("Backup database non effettuato correttamente..."));
        MsgBox.setDetailedText(errore);
        MsgBox.setIcon(QMessageBox::Warning);
    }
    MsgBox.exec();
    this->close();
}

void db_bk_rs::restore_db()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open file"), QString(), tr("Database(*.sql *.fgsql);;Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;
    fileName = QDir::toNativeSeparators(fileName);
    QString segreta;
    if(Cifratura::cifrato(fileName) && !passwordCopia(this, fileName, &segreta))
        return;

    const bool server = general->value("Database/databaselocale").toString() == "server";
    const QString host = server ? general->value("DatabaseServer/indirizzoip").toString() : QString();
    const QString password = Base64ToAscii(server ? general->value("DatabaseServer/passdb").toString() : general->value("Database/password").toString());

    QString errore;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool riuscito = eseguiRestore(QString(), host, password, fileName, segreta, &errore);
    QApplication::restoreOverrideCursor();

    QMessageBox MsgBox;
    MsgBox.setText(tr("Ripristino database..."));
    if(riuscito){
        MsgBox.setInformativeText(tr("Ripristino del database effettuato correttamente..."));
        MsgBox.setIcon(QMessageBox::Information);
    }
    else{
        MsgBox.setInformativeText(tr("Impossibile ripristinare il database..."));
        MsgBox.setDetailedText(errore);
        MsgBox.setIcon(QMessageBox::Warning);
    }
    MsgBox.exec();
    this->close();
}

QString db_bk_rs::Base64ToAscii(QString String){

    QByteArray ByteArray1=String.toUtf8();

    const char* chArr1=ByteArray1.constData();

    QByteArray ByteArray2=QByteArray::fromBase64(chArr1);

    const char* chArr2=ByteArray2.constData();

    return QString::fromUtf8(chArr2);
}

void db_bk_rs::esci()
{
    exit(0);
}
