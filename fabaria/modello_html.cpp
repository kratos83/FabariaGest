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
#include "modello_html.h"

#include <QAbstractTextDocumentLayout>
#include <QBuffer>
#include <QFile>
#include <QFontMetrics>
#include <QPainter>
#include <QPrinter>
#include <QRegularExpression>
#include <QTextDocument>
#include <QTextFrame>

namespace {

//Cerca il valore partendo dal contesto piu' interno
QVariant cerca(const QList<QVariantMap> &contesti, const QString &nome)
{
    for(int i = contesti.size()-1; i >= 0; --i)
        if(contesti.at(i).contains(nome))
            return contesti.at(i).value(nome);
    return QVariant();
}

QString proteggi(const QString &testo)
{
    QString html = testo.toHtmlEscaped();
    html.replace('\n', "<br>");
    return html;
}

//I valori inseriti non vengono riesaminati: un dato che contiene {{ resta tale
QString riempi(const QString &modello, QList<QVariantMap> &contesti)
{
    static const QRegularExpression segnaposto("\\{\\{\\{(\\w+)\\}\\}\\}|\\{\\{(#?)(\\w+)\\}\\}");

    QString risultato;
    int posizione = 0;
    while(true){
        const QRegularExpressionMatch m = segnaposto.match(modello, posizione);
        if(!m.hasMatch())
            break;
        risultato += modello.midRef(posizione, m.capturedStart()-posizione);
        posizione = m.capturedEnd();

        if(!m.captured(1).isEmpty())
            risultato += cerca(contesti, m.captured(1)).toString();
        else if(m.captured(2).isEmpty())
            risultato += proteggi(cerca(contesti, m.captured(3)).toString());
        else{
            const QString fine = "{{/"+m.captured(3)+"}}";
            const int chiusura = modello.indexOf(fine, posizione);
            if(chiusura < 0){
                qWarning("Modello di stampa: manca %s", qPrintable(fine));
                break;
            }
            const QString corpo = modello.mid(posizione, chiusura-posizione);
            posizione = chiusura + fine.size();

            const QVariant valore = cerca(contesti, m.captured(3));
            if(valore.type() == QVariant::List){
                const QVariantList elenco = valore.toList();
                for(const QVariant &elemento : elenco){
                    contesti.append(elemento.toMap());
                    risultato += riempi(corpo, contesti);
                    contesti.removeLast();
                }
            }
            else if(!valore.toString().isEmpty() && valore.toString() != "false")
                risultato += riempi(corpo, contesti);
        }
    }
    risultato += modello.midRef(posizione);
    return risultato;
}

QString leggiRisorsa(const QString &nome)
{
    QFile file(":/stampa/"+nome);
    if(!file.open(QIODevice::ReadOnly)){
        qWarning("Modello di stampa non trovato: %s", qPrintable(nome));
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

void foglio(QPrinter *printer, QPageLayout::Orientation orientamento)
{
    printer->setPageSize(QPageSize(QPageSize::A4));
    printer->setPageOrientation(orientamento);
    //Margini minimi: QTextDocument aggiunge i propri 2 cm
    printer->setPageMargins(QMarginsF(3,3,3,3), QPageLayout::Millimeter);
}

}

QString ModelloHtml::componi(const QString &modello, const QVariantMap &dati)
{
    QList<QVariantMap> contesti;
    contesti << dati;
    return riempi(modello, contesti);
}

QString ModelloHtml::componiDaRisorsa(const QString &nome, QVariantMap dati)
{
    dati.insert("stile", leggiRisorsa("stile.css"));
    return componi(leggiRisorsa(nome), dati);
}

QString ModelloHtml::immagine(const QImage &img)
{
    if(img.isNull())
        return QString();
    QByteArray dati;
    QBuffer buffer(&dati);
    buffer.open(QIODevice::WriteOnly);
    img.save(&buffer, "PNG");
    return "data:image/png;base64," + QString::fromLatin1(dati.toBase64());
}

void ModelloHtml::stampa(QPrinter *printer, const QString &html, QPageLayout::Orientation orientamento)
{
    foglio(printer, orientamento);

    QTextDocument documento;
    documento.setDocumentMargin(0);
    documento.setHtml(html);
    //Senza dimensione di pagina impostata, print() impagina e numera le pagine
    documento.print(printer);
}

//Impagina come QTextDocument::print, ma su documenti piccoli uno dopo l'altro: la memoria
//resta contenuta e fra una pagina e l'altra si puo' annullare
bool ModelloHtml::stampaBlocchi(QPrinter *printer, int blocchi, const std::function<QString(int)> &html,
                                QPageLayout::Orientation orientamento,
                                const std::function<bool(int, int, int)> &avanti)
{
    if(!avanti(0, 0, 1))
        return false;
    foglio(printer, orientamento);
    QPainter pittore;
    if(!pittore.begin(printer))
        return false;

    const int dpi = printer->logicalDpiY();
    const int margine = int((2/2.54)*dpi);      //2 cm
    const QRectF corpo(0, 0, printer->width(), printer->height());
    int numero = 0;
    for(int blocco = 0; blocco < blocchi; ++blocco){
        QTextDocument documento;
        documento.documentLayout()->setPaintDevice(printer);
        documento.setDocumentMargin(0);
        documento.setHtml(html(blocco));
        QTextFrameFormat cornice = documento.rootFrame()->frameFormat();
        cornice.setMargin(margine);
        documento.rootFrame()->setFrameFormat(cornice);
        documento.setPageSize(corpo.size());

        const int pagine = documento.pageCount();
        for(int pagina = 0; pagina < pagine; ++pagina){
            if(!avanti(blocco, pagina, pagine)){
                printer->abort();
                return false;
            }
            if(numero++ > 0)
                printer->newPage();
            const QRectF vista(0, pagina*corpo.height(), corpo.width(), corpo.height());
            pittore.save();
            pittore.translate(0, -vista.top());
            QAbstractTextDocumentLayout::PaintContext contesto;
            contesto.clip = vista;
            contesto.palette.setColor(QPalette::Text, Qt::black);
            pittore.setClipRect(vista);
            documento.documentLayout()->draw(&pittore, contesto);
            //Numero di pagina in basso a destra
            pittore.setClipping(false);
            pittore.setPen(Qt::black);
            pittore.setFont(documento.defaultFont());
            const QString testo = QString::number(numero);
            const double base = corpo.height() - margine
                    + QFontMetrics(documento.defaultFont(), printer).ascent() + 5*dpi/72.0;
            pittore.drawText(qRound(corpo.width() - margine - pittore.fontMetrics().horizontalAdvance(testo)),
                             qRound(base + vista.top()), testo);
            pittore.restore();
        }
    }
    return true;
}
