#include <QFileDialog>
#include <QMessageBox>
#include <QDebug>
#include <QStringList>
#include "db_bk_rs.h"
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
#include "../fabaria/databasesql.h"
#include "../fabaria/defines.h"

using namespace Defines;
using namespace DatabaseSql;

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

bool esegui(const QString &programma, QStringList argomenti, const QString &host,
                   const QString &password, const QString &fileIngresso,
                   const QString &fileUscita, QString *errore)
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
    if(!processo.waitForStarted() || !processo.waitForFinished(-1) ||
       processo.exitStatus() != QProcess::NormalExit || processo.exitCode() != 0){
        *errore = QString::fromLocal8Bit(processo.readAllStandardError()).trimmed();
        if(errore->isEmpty())
            *errore = processo.errorString();
        return false;
    }
    return true;
}

//Il file di destinazione viene sostituito solo se il salvataggio riesce
bool eseguiBackup(const QString &cartella, const QString &host, const QString &password,
                   const QString &fileName, QString *errore)
{
    const QString parziale = fileName+".part";
    const QString programma = trovaProgramma(cartella, QStringList() << "mariadb-dump" << "mysqldump");

    if(!esegui(programma, QStringList() << "--databases" << "fabaria", host, password,
               QString(), parziale, errore)){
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
                    const QString &fileName, QString *errore)
{
    const QString programma = trovaProgramma(cartella, QStringList() << "mariadb" << "mysql");
    return esegui(programma, QStringList() << "--one-database" << "fabaria", host, password,
                  fileName, QString(), errore);
}

}

db_bk_rs::db_bk_rs(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    connect(bak_but,SIGNAL(clicked()),this,SLOT(crea_backup()));
    connect(ripr_but,SIGNAL(clicked()),this,SLOT(restore_db()));
    connect(chiudi,SIGNAL(clicked()),this,SLOT(close()));
}

db_bk_rs::~db_bk_rs()
{
}

void db_bk_rs::crea_backup()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Save file"), "*.sql", tr("Database(*.sql);;Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;

    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".sql", Qt::CaseInsensitive))
        fileName += ".sql";

    const bool server = getConfigurazioneSql("DatabaseLocale").toString() == "server";
    const QString host = server ? getConfigurazioneSql("DatabaseServerIP").toString() : QString();
    const QString password = Base64ToAscii(server ? getConfigurazioneSql("DatabaseServerPWD").toString() : getConfigurazioneSql("DatabaseLocalePWDDB").toString());

    QString errore;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool riuscito = eseguiBackup(GetRunCommandMySql(), host, password, fileName, &errore);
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
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open file"), QString(), tr("Database(*.sql);;Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;
    fileName = QDir::toNativeSeparators(fileName);

    const bool server = getConfigurazioneSql("DatabaseLocale").toString() == "server";
    const QString host = server ? getConfigurazioneSql("DatabaseServerIP").toString() : QString();
    const QString password = Base64ToAscii(server ? getConfigurazioneSql("DatabaseServerPWD").toString() : getConfigurazioneSql("DatabaseLocalePWDDB").toString());

    QString errore;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool riuscito = eseguiRestore(GetRunCommandMySql(), host, password, fileName, &errore);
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
