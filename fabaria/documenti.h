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
#ifndef DOCUMENTI_H
#define DOCUMENTI_H

#include "righe_documento.h"

#include <QString>
#include <QVariantMap>

/**********************************************************
 * Tabelle dei documenti e operazioni sull'intero documento.
 * Un documento e' identificato da numero ed esercizio.
 * *********************************************************/
namespace Documenti {

struct Famiglia {
    QString testata;            //tabella dell'elenco
    QString dettaglio;          //tabella con tutti i dati di testata
    QString articoli;           //tabella delle righe
    QString colonnaTipo;        //colonna dell'elenco con il codice del tipo
    QString colonnaRiferimento; //vs_ordine o vs_preventivo; vuota negli acquisti
    bool evaso = false;         //l'elenco ha la colonna "evaso"
    RigheDocumento::Movimento movimento = RigheDocumento::NessunMovimento;
};

const Famiglia &fatture_vendita();
const Famiglia &fatture_acquisto();
const Famiglia &ddt();
const Famiglia &ordini();
const Famiglia &preventivi();

//Ordinamento delle condizioni di pagamento: prima rimesse e bonifici,
//poi le ricevute bancarie per numero di giorni
const char *const OrdinePagamenti = "codice LIKE 'RB %', CAST(SUBSTRING(codice,4) AS UNSIGNED), codice";

//Effetto sul magazzino di un documento di quel tipo (la proforma non scarica)
RigheDocumento::Movimento movimento(const Famiglia &famiglia, const QString &tipo);
//Dati per lavorare sulle righe di un documento
RigheDocumento::Documento righe(const Famiglia &famiglia, int numero, int anno, const QString &tipo);

//Anno su cui si sta lavorando
int esercizio();
//Primo numero libero nell'esercizio
int prossimo_numero(const Famiglia &famiglia, int anno);

//Nome del blocco che riserva un documento alla postazione che lo sta modificando
QString blocco(const Famiglia &famiglia, int numero, int anno);
//Numero per un documento nuovo, diverso per ogni postazione: riprende il piu' basso fra
//quelli assegnati e poi abbandonati. Restituisce con il blocco del documento gia' preso;
//lancia FabariaException
int riserva_numero(const Famiglia &famiglia, int anno);
//Il numero non e' piu' in sospeso: il documento e' stato salvato, o il numero scartato
void togli_sospeso(const Famiglia &famiglia, int numero, int anno);
//Il numero assegnato e non ancora salvato, da riprendere se il documento si abbandona
void segna_sospeso(const Famiglia &famiglia, int numero, int anno);
//Se la tabella ha la riga del documento
bool esiste(const QString &tabella, int numero, int anno);
//Inserisce o aggiorna la riga del documento con i valori indicati per colonna.
//Lancia FabariaException se non riesce
void scrivi(const QString &tabella, QVariantMap valori, int numero, int anno, bool nuova);

//Il documento in cui e' stato trasformato (vuoto se nessuno), letto ora dal database
QString evaso(const Famiglia &famiglia, int numero, int anno);

//Elimina il documento e quanto non ha senso senza di esso (allegati, scadenze e
//provvigioni non ancora pagate). La merce mossa dalle sue righe torna com'era; se il
//documento era nato da un DDT resta invece uscita con quello. I documenti da cui era
//nato tornano trasformabili. Lancia FabariaException
void elimina(const Famiglia &famiglia, int numero, int anno, QStringList *avvisi);

//Crea un documento nuovo dell'esercizio corrente con testata e articoli di un altro,
//e segna l'originale come evaso. "aggiunte" completa o sostituisce i dati di dettaglio.
//La merce non ancora uscita esce se il nuovo documento scarica il magazzino.
//Restituisce il numero del documento creato; lancia FabariaException
int copia(const Famiglia &da, int numero, int anno, const Famiglia &a, const QString &tipo,
          const QString &riferimento, QStringList *avvisi, const QVariantMap &aggiunte = QVariantMap());

}

#endif // DOCUMENTI_H
