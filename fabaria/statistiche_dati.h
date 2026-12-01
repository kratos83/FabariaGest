/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          Calogero Scarnà (calogero.scarna@codelinsoft.it)
**          Team Codelinsoft (info@codelinsoft.it)
**
** This file is part of the project FabariaGest
**
** LGPLv3 License
**
**  You may use this file under the terms of the LGPLv3 license as follows:
*
** "Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are
** met:
**   * Redistributions of source code must retain the above copyright
**     notice, this list of conditions and the following disclaimer.
**   * Redistributions in binary form must reproduce the above copyright
**     notice, this list of conditions and the following disclaimer in
**     the documentation and/or other materials provided with the
**     distribution.
**   * Neither the name of Codelinsoft and its Subsidiary(-ies) nor the names
**     of its contributors may be used to endorse or promote products derived
**     from this software without specific prior written permission.
**
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
** "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
** LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
** A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
** OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
** DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
** THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
** (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
** OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE."
**
****************************************************************************/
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
