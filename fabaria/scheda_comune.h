#ifndef SCHEDA_COMUNE_H
#define SCHEDA_COMUNE_H

#include <QDate>
#include <QStringList>
#include <QWidget>
#include <functional>

class QLabel;
class QSplitter;
class QSqlQueryModel;
class QTableView;
class QTableWidget;
class QBoxLayout;

/**********************************************************
 * Parti comuni alle schermate con elenco a sinistra e
 * scheda a destra (clienti, fornitori, agenti, articoli).
 * *********************************************************/
namespace SchedaComune {

//Condizione SQL: ogni parola scritta deve comparire in almeno una delle colonne
QString condizioneRicerca(const QStringList &colonne, const QString &testo);

//Legge tutte le righe del modello, non solo le prime
void leggiTutto(QSqlQueryModel *modello);

//Elenco in sola lettura con le colonne indicate, nell'ordine dato; quelle "larghe"
//si dividono lo spazio che avanza
void preparaElenco(QTableView *vista, const QList<int> &colonne, const QList<int> &larghe);

//Nelle finestre con elenco e scheda: la casella "ricerca_rapida" nasconde le righe che
//non contengono le parole scritte e l'etichetta "conteggio" dice quante se ne vedono
void ricercaRapida(QWidget *finestra, QTableView *vista);

//Un codice fiscale fatto di sole cifre e' quello di una societa'
bool soloCifre(const QString &testo);

//Chiama la funzione quando cambia la riga scelta, con il mouse o con la tastiera
void quandoScelta(QTableView *vista, std::function<void(int)> scelta);

//Seleziona la riga che nella colonna indicata ha il valore dato
void seleziona(QTableView *vista, int colonna, const QString &valore);

//Divide lo spazio tra elenco e scheda
void proporzioni(QSplitter *divisore, int elenco, int scheda);

//-------------------------------------------------------------------------
// Situazione di un cliente, di un fornitore o di un agente
//-------------------------------------------------------------------------

enum Soggetto { Cliente, Fornitore, Agente };

struct Movimento {
    QString documento;      //tipo e numero
    QDate data;
    double importo = 0;
    QString nota;           //stato di una provvigione, ritardo di una scadenza
    bool inRitardo = false;
};

struct Situazione {
    double volume = 0;      //fatturato o acquisti dell'anno; provvigioni totali
    double aperto = 0;      //da incassare, da pagare
    double pagato = 0;      //solo per gli agenti
    QList<Movimento> documenti;
    QList<Movimento> scadenze;
};

//"nome" serve per i documenti registrati senza il codice del soggetto
Situazione leggi(Soggetto soggetto, int id, const QString &nome, int anno);

}

class PannelloSituazione : public QWidget
{
public:
    explicit PannelloSituazione(SchedaComune::Soggetto soggetto, QWidget *parent = nullptr);
    void mostra(int id, const QString &nome);
    //Nessun soggetto scelto
    void pulisci();

private:
    const SchedaComune::Soggetto soggetto;
    int anno;
    QLabel *volume, *aperto, *terzo, *avviso;
    QLabel *titoloScadenze;
    QTableWidget *documenti, *scadenze;
};

#endif // SCHEDA_COMUNE_H
