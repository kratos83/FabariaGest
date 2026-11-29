#ifndef AGGIORNAMENTO_DB_H
#define AGGIORNAMENTO_DB_H

#include <QList>
#include <QString>
#include <QStringList>

class QWidget;

/**********************************************************
 * Porta un database esistente alla struttura usata da
 * questa versione:
 *  - tabelle e colonne mancanti rispetto allo script di
 *    installazione;
 *  - tabelle InnoDB, importi e nomi piu' capienti;
 *  - numerazione dei documenti per anno;
 *  - collegamento dei documenti a clienti e fornitori per ID;
 *  - tipi di documento salvati come codici.
 * Quello che serve si ricava dal database stesso, per cui
 * l'aggiornamento si puo' ripetere (per esempio dopo il
 * ripristino di una copia vecchia).
 * *********************************************************/
namespace AggiornamentoDb {

struct Passo {
    QString descrizione;
    QStringList comandi;
};

//Vuoto se il database e' aggiornato
QList<Passo> passi();

//Salva l'intero database in un file; il file esiste solo se la copia e' completa
bool copia_di_sicurezza(const QString &file, QString *errore);

//Esegue i passi e si ferma al primo comando che non riesce
bool applica(const QList<Passo> &passi, QString *errore);

//All'avvio e dal menu: se serve chiede conferma, salva una copia e aggiorna.
//false: il database non e' utilizzabile e il programma si deve chiudere
bool all_avvio(QWidget *parent = 0);

}

#endif // AGGIORNAMENTO_DB_H
