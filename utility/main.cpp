#include <QApplication>
#include "tema.h"
#include <QMessageBox>
#include <QDir>
#include <QFile>
#include "db_bk_rs.h"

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
}

static void message()
{
    db_bk_rs *backup = new db_bk_rs();
    QMessageBox *box= new QMessageBox;
    box->setWindowTitle("Fabaria Gest");
    box->setText("Database");
    box->setInformativeText(QString::fromUtf8(qApp->translate("main","Il database esiste già?Se esiste vai avanti.").toStdString().c_str()));
    box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    box->setDefaultButton(QMessageBox::Ok);
    int ret = box->exec();
    switch(ret){
    case QMessageBox::Ok:
         //Open database
         backup->exec();
         box->close();
         break;
    case QMessageBox::Cancel:
         //Close
         exit(0);
         break;
    }
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    aggiungi_strumenti_database();
    Tema::applica(Tema::salvato());
    message();

    return app.exec();
}
