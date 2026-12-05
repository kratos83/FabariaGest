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
#ifndef SCHEDA_COMUNE_H
#define SCHEDA_COMUNE_H

#include <QCoreApplication>
#include <QDate>
#include <QSqlRecord>
#include <QVariant>
#include <QStringList>
#include <QWidget>
#include <functional>

class QLabel;
class QLineEdit;
class QTimer;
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

//Ricerca veloce con l'indice a parole: trova le parole che cominciano come quelle scritte.
//"indice" sono le colonne dell'indice, "colonne" quelle in cui si cerca. Vuota se non si
//puo' usare (parole troppo corte o con segni)
QString condizioneParole(const QStringList &indice, const QStringList &colonne, const QString &testo);

//Chiama la funzione quando si smette di scrivere nella casella; il temporizzatore e' attivo
//finche' la chiamata e' in attesa
QTimer *quandoSiSmette(QLineEdit *casella, std::function<void()> cerca);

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

//La riga com'e' ora nel database; vuota se non c'e' piu'
QSqlRecord rigaSalvata(const QString &tabella, const QString &colonna, const QVariant &chiave);

//Da chiamare prima di salvare una scheda: "letta" e' la riga quando la scheda si e' aperta.
//Se un'altra postazione l'ha cambiata chiede se sovrascrivere; false se non si deve salvare
bool puoSalvare(QWidget *finestra, const QString &tabella, const QString &colonna, const QVariant &chiave,
                const QSqlRecord &letta);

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
    Q_DECLARE_TR_FUNCTIONS(PannelloSituazione)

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
