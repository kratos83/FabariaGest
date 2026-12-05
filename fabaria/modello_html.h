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
#ifndef MODELLO_HTML_H
#define MODELLO_HTML_H

#include <QImage>
#include <QPageLayout>
#include <QString>
#include <QVariantMap>

#include <functional>

class QPrinter;

/**********************************************************
 * Stampe in HTML: un modello (file in stampa/) viene
 * riempito con i dati e impaginato da QTextDocument.
 *
 * Nei modelli:
 *   [[testo]]             testo fisso, tradotto nella lingua del programma
 *   {{nome}}              valore, protetto per l'HTML
 *   {{{nome}}}            valore inserito cosi' com'e'
 *   {{#nome}}...{{/nome}} ripetuto per ogni elemento di un
 *                         elenco; mostrato una volta se il
 *                         valore non e' vuoto
 * *********************************************************/
namespace ModelloHtml {

//Riempie il testo di un modello con i dati
QString componi(const QString &modello, const QVariantMap &dati);

//Legge un modello dalle risorse e lo riempie; lo stile viene aggiunto come {{{stile}}}
QString componiDaRisorsa(const QString &nome, QVariantMap dati);

//Immagine inseribile direttamente nel modello (<img src="{{...}}">)
QString immagine(const QImage &img);

//Impagina e stampa su carta, anteprima o PDF; i numeri di pagina sono automatici
void stampa(QPrinter *printer, const QString &html,
            QPageLayout::Orientation orientamento = QPageLayout::Portrait);

//Documento molto lungo, impaginato un blocco alla volta con i numeri di pagina che proseguono.
//"avanti" riceve il blocco, la pagina e le pagine del blocco: se risponde false si smette
bool stampaBlocchi(QPrinter *printer, int blocchi, const std::function<QString(int)> &html,
                   QPageLayout::Orientation orientamento,
                   const std::function<bool(int, int, int)> &avanti);

}

#endif // MODELLO_HTML_H
