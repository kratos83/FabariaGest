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
#ifndef STAMPA_COMUNE_H
#define STAMPA_COMUNE_H

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

/**********************************************************
 * Formati e dati comuni a tutte le stampe, usati anche
 * dai plugin.
 * *********************************************************/
namespace StampaComune {

//Un numero scritto con la virgola o con il punto
double aNumero(const QVariant &valore);

//Numero con al massimo "massimo" decimali, almeno "minimo"
QString numero(const QVariant &valore, int minimo = 0, int massimo = 3);
//Un importo nella valuta scelta nelle preferenze (di partenza l'euro)
QString euro(const QVariant &valore);

//La valuta e' indicata dal paese, per esempio "de_CH"; vuoto: euro, con i numeri scritti
//come li scrive il computer
QString valutaImpostata();
void impostaValuta(const QString &paese);
QString importoInValuta(double valore, int decimali, const QString &paese);
//Sigla internazionale della valuta scelta, per esempio "EUR"
QString siglaValuta();

//Le voci caricate alla creazione del database (pagamenti, causali, porto, aliquote...)
//e le parole piu' comuni (bonifico, contanti, scatole, bancale...) si scrivono nella lingua
//del programma; ogni altro testo resta come l'ha scritto l'utente.
//Vale solo per cio' che si stampa o si esporta: nel database non cambia nulla
QString voceDiSerie(const QString &testo);

//Prezzi unitari: si mostrano i decimali in piu' solo se presenti
QString prezzo(const QVariant &valore);
QString percento(const QVariant &valore);

//Unisce le parti non vuote
QString unisci(const QStringList &parti, const QString &separatore = " ");
QString conEtichetta(const QString &etichetta, const QString &valore);
QString localita(const QString &cap, const QString &citta, const QString &provincia);

//Intestazione con i dati dell'azienda predefinita, logo e pie' di pagina
QVariantMap datiAzienda();

//Aggiunge una riga alla tabella del modello, con il fondo alternato
void aggiungiRiga(QVariantList &righe, QVariantMap riga);

}

#endif // STAMPA_COMUNE_H
