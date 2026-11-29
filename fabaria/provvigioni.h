#ifndef PROVVIGIONI_H
#define PROVVIGIONI_H

#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

/**********************************************************
 * Provvigioni degli agenti sulle fatture di vendita
 * (tabella lista_riep_agenti). Si calcolano sulla merce
 * senza IVA, dopo gli sconti del documento e senza le spese
 * di trasporto e incasso.
 * *********************************************************/
namespace Provvigioni {

struct Voce {
    int id = 0;
    QString agente;
    int idAgente = 0;
    int numero = 0, anno = 0;       //della fattura
    QString tipo;                   //codice del tipo di documento
    QDate data;
    QString cliente;
    double merce = 0, percentuale = 0, importo = 0;
    bool pagata = false;
    bool conDocumento = false;      //false se la fattura non esiste piu'
};

enum Stato { Tutte, DaPagare, Pagate };

//I valori vuoti o a zero non filtrano
struct Filtro {
    QString agente;
    int anno = 0, mese = 0;
    Stato stato = Tutte;
};

//Somme di un insieme di voci
struct Riepilogo {
    QString agente;
    int documenti = 0;
    double merce = 0, totale = 0, pagate = 0, daPagare = 0;
};

//Provvigione di cui l'importo registrato non corrisponde al calcolo
struct Differenza {
    Voce voce;
    double nuovo = 0;
};

//Importo della merce di una fattura, base della provvigione (sempre positivo)
double merce(int numero, int anno);
double importo(double merce, double percentuale);

QList<Voce> elenco(const Filtro &filtro = Filtro());
Riepilogo totali(const QList<Voce> &voci);
//Un riepilogo per agente, in ordine di nome
QList<Riepilogo> per_agente(const QList<Voce> &voci);
//Nomi degli agenti e anni che hanno almeno una provvigione
QStringList agenti();
QList<int> anni();

//Segna le provvigioni indicate come pagate o da pagare
void segna(const QList<int> &id, bool pagate);

//Provvigioni non pagate calcolate con regole diverse; non modifica nulla
QList<Differenza> da_ricalcolare();
//Scrive i nuovi importi, solo sulle provvigioni ancora da pagare
void ricalcola(const QList<Differenza> &scelte);

//Registra la provvigione di una fattura salvata, gia' scritta nel database. "idAgente" e' nullo
//se l'agente non e' in anagrafica; "tolto" indica che l'agente e' stato levato dalla fattura.
//Una provvigione pagata non si modifica: la segnalazione finisce in "avvisi"
void registra(int numero, int anno, const QDate &data, const QVariant &idAgente, const QString &agente,
              double percentuale, bool tolto, QStringList *avvisi);

}

#endif // PROVVIGIONI_H
