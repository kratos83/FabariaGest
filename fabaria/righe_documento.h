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
#ifndef RIGHE_DOCUMENTO_H
#define RIGHE_DOCUMENTO_H

#include <QMap>
#include <QDate>
#include <QSqlRecord>
#include <QString>
#include <QStringList>

class QSqlTableModel;
class QWidget;

/**********************************************************
 * Salvataggio delle righe articolo dei documenti (fatture,
 * DDT, ordini, preventivi) e aggiornamento del magazzino.
 * Inserimento manuale, griglia e importazione da Excel
 * passano tutti da qui.
 * *********************************************************/
namespace RigheDocumento {

struct Riga {
    QString codArt, codBarre, nome, descrizione, unita;
    double prezzoUnit = 0, prezzoSIva = 0, prezzoCIva = 0, iva = 0;
    double quantita = 0, sconto = 0, totale = 0;
    int anno = 0;
    QString listino, categoria;
    QDate dataInsert;
    QString numeroLotto;
    QDate dataLotto;
    QString magazzino;
    //Parte della quantita' che la riga ha effettivamente caricato o scaricato in magazzino
    double qtaMagazzino = 0;
};

//Effetto di un documento sul magazzino
enum Movimento {
    NessunMovimento,    //preventivi, ordini e proforma: la merce non esce
    Carico,     //acquisti
    Scarico     //vendite
};

struct Documento {
    QString tabella;                    //tabella delle righe articolo
    int id = 0;
    Movimento movimento = NessunMovimento;
    bool notaDiCredito = false;         //inverte il movimento
    int anno = 0;                       //esercizio del documento (0: anno corrente)
};

//Riga vuota con anno, data e magazzino correnti
Riga nuovaRiga();

//Converte una riga letta da una delle tabelle *_art
Riga daRecord(const QSqlRecord &record);

//Valori presenti nel database per una riga modificata in griglia
QSqlRecord valoriSalvati(const QSqlTableModel *modello, int riga);

//Importi di una riga. Lo sconto riduce imponibile e totale (l'IVA e' totale - imponibile);
//"lordo" e' il prezzo con IVA prima dello sconto
struct Importi
{
    double imponibile = 0, lordo = 0, totale = 0;
};
Importi calcolaImporti(double prezzoUnitario, double quantita, double iva, double sconto);

//Imponibile e imposta di una aliquota
struct QuotaIva
{
    double aliquota = 0, imponibile = 0, imposta = 0;
};
//Totali di un documento
struct Totali
{
    double imponibile = 0, iva = 0, totale = 0;
    QList<QuotaIva> quote;
};
//Aliquota usata per le spese di un documento senza righe
const double IvaOrdinaria = 22;
//Totali dagli imponibili delle righe divisi per aliquota. I tre sconti di testata si applicano uno
//dopo l'altro; le spese di trasporto e incasso seguono la merce, ripartite in proporzione fra le
//aliquote; l'imposta si calcola aliquota per aliquota. Le note di credito hanno importi negativi
Totali calcolaTotali(const QMap<double,double> &imponibili, double sconto1, double sconto2, double sconto3,
                     double spese, bool notaDiCredito = false);
//Imponibili delle righe salvate di un documento, per aliquota
QMap<double,double> imponibiliPerAliquota(const Documento &documento, int anno);

//Numero scritto in un campo, con la virgola o con il punto
double numero(const QString &testo);

//Interpreta una data scritta come aaaa-mm-gg o gg/mm/aaaa
QDate leggiData(const QString &testo);
//Data scritta in un campo come valore da inserire in una query: 'aaaa-mm-gg' oppure NULL
QString dataSql(const QString &testo);

//Cerca nel documento la riga con stesso articolo, anno e lotto
bool cercaRiga(const Documento &documento, const Riga &chiave, Riga *trovata);

//Inserisce la riga, o aggiorna quella indicata da "precedente",
//poi muove il magazzino della sola differenza
bool salvaRiga(const Documento &documento, const Riga &nuova, const Riga *precedente,
               QStringList *avvisi);

//Elimina la riga indicata e riporta le quantita' in magazzino
bool eliminaRiga(const Documento &documento, const Riga &riga, QStringList *avvisi);

//Quanta merce deve risultare mossa dalla riga dopo il salvataggio. Un documento che non
//muove il magazzino non la cambia; gli altri la variano di quanto cambia la quantita'
double quantitaInMagazzino(const Documento &documento, const Riga &nuova, const Riga *precedente,
                           QStringList *avvisi);

//Muove il magazzino per una riga gia' salvata (usata dalle griglie): la differenza fra
//la parte mossa da "nuova" (qtaMagazzino) e quella di "precedente"
bool aggiornaMagazzino(const Documento &documento, const Riga &nuova, const Riga *precedente,
                       QStringList *avvisi);

//Muove cio' che le righe di un documento non hanno ancora mosso (quando nasce da un
//documento che non scarica, o una proforma diventa fattura)
bool scaricaResiduo(const Documento &documento, QStringList *avvisi);

//Riporta i movimenti di "da" sulle righe di "a", fino alla loro quantita' e articolo per
//articolo, senza toccare il magazzino: la merce resta uscita con l'altro documento
bool passaMovimenti(const Documento &da, const Documento &a, QStringList *avvisi);

//Annulla i movimenti trattenuti dalle righe di un documento, che restano com'erano
bool restituisci(const Documento &documento, QStringList *avvisi);

//Mostra all'utente gli eventuali problemi incontrati
void mostraAvvisi(QWidget *parent, const QStringList &avvisi);

//Importazione delle righe di un documento da un file Excel
void importaRighe(QWidget *parent, const QString &file, const Documento &documento);

//Importazione dell'anagrafica articoli da un file Excel
void importaArticoli(QWidget *parent, const QString &file);

}

#endif // RIGHE_DOCUMENTO_H
