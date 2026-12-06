#ifndef CONNESSIONE_H
#define CONNESSIONE_H

#include <QtWidgets>
#include <QDialog>
#include <QProcess>
#include <QtSql/QtSql>
#include <QtSql/QSqlDatabase>
#include <QtWidgets/QDesktopWidget>
#include <QTimer>
#include <QDir>
#include <QSettings>
#include "ui_connessione.h"
#include "settingsmanager.h"

namespace Ui {
    class connessione;
}

class connessione : public QDialog, public Ui::connessione
{
    Q_OBJECT

public:
    explicit connessione(QString inizio_update,QWidget *parent,Qt::WindowFlags f = Qt::WindowFlags());
    ~connessione();

    //Le istruzioni dello script di installazione, che descrive il database di questa versione.
    //Vuoto, con il motivo in "motivo", se lo script non si trova
    static QStringList istruzioni_installazione(QString *motivo = nullptr);

private:
    bool crea_tabelle(QSqlDatabase db);
    void elimina_tabelle(QSqlDatabase db);
    void errore(const QString &testo, const QString &dettaglio);

    QTimer *timer;
    int prog;
    SettingsManager *manager;
    QString m_inizio;
    //Come e' risultato il collegamento nell'ultima creazione
    QString m_cifratura;

public:
    //MySQL ha regole piu' severe di MariaDB, per cui il programma e' scritto: su un
    //server MySQL la sessione usa le stesse regole. Da chiamare dopo ogni collegamento
    static void regole_del_server(QSqlDatabase db);

public slots:
    bool creadb(QSqlDatabase db, QString db_fabaria, QString hostname, QString user, QString m_password, int year,
                bool locale);
    void connettidatabase();
    void confread();
    bool add_vis_groupbox(bool vis);
    void vis_main();
    //Apre la scelta direttamente sul collegamento a un database su un altro computer
    void scegliRemoto();
    void messaggio();
    bool isNull();
    void connetti();


protected:
    void closeEvent(QCloseEvent *);
    QString Base64ToAscii(QString String);
};

#endif // CONNESSIONE_H
