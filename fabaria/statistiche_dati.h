#ifndef STATISTICHE_DATI_H
#define STATISTICHE_DATI_H

#include "provvigioni.h"

#include <QList>
#include <QString>
#include <QVector>

/**********************************************************
 * Numeri delle statistiche. Le proforma non contano e le
 * note di credito si sottraggono.
 * *********************************************************/
namespace Statistiche {

struct Mese {
    double vendite = 0, venditePrecedenti = 0, acquisti = 0;
};

//Un cliente o un articolo con quanto ha venduto
struct Voce {
    QString codice, nome;
    int documenti = 0;
    double quantita = 0, importo = 0;
};

struct Quantita {
    int numero = 0;
    double valore = 0;
};

//Che fine hanno fatto preventivi e ordini
struct Trasformazioni {
    QString nome;
    Quantita totale;
    Quantita conclusi;  //arrivati a DDT o fattura
    Quantita inCorso;   //diventati ordine o proforma, non ancora consegnati
    Quantita aperti;
};

struct Dati {
    int anno = 0;
    int mese = 0;           //0: tutto l'anno
    bool conIva = false;
    QVector<Mese> mesi = QVector<Mese>(12);     //sempre l'anno intero
    QList<Voce> clienti, articoli;              //del periodo, dal maggiore
    double righeVendute = 0;                    //somma degli articoli, per le percentuali
    QList<Trasformazioni> documenti;            //preventivi e ordini del periodo
    QList<Provvigioni::Riepilogo> agenti;       //del periodo, sempre senza IVA
};

//Anni che hanno documenti, piu' quello di esercizio, dal piu' recente
QList<int> anni();

Dati leggi(int anno, int mese = 0, bool conIva = false);

//Somme del periodo scelto e dello stesso periodo dell'anno precedente. Per l'anno in corso
//il confronto si ferma al mese corrente
Mese periodo(const Dati &dati);
int ultimo_mese(const Dati &dati);

}

#endif // STATISTICHE_DATI_H
