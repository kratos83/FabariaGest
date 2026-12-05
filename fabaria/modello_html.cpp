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
#include <QCoreApplication>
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

//I testi fissi dei modelli, scritti [[cosi']] nei file di stampa/. L'elenco serve a
//raccoglierli nei file di lingua: un testo nuovo in un modello va aggiunto anche qui
Q_DECL_UNUSED const char *const testiDeiModelli[] = {
    QT_TRANSLATE_NOOP("Modelli", "Lista agenti"),
    QT_TRANSLATE_NOOP("Modelli", "Nome"),
    QT_TRANSLATE_NOOP("Modelli", "Cognome"),
    QT_TRANSLATE_NOOP("Modelli", "Indirizzo"),
    QT_TRANSLATE_NOOP("Modelli", "Telefono"),
    QT_TRANSLATE_NOOP("Modelli", "Provvigione"),
    QT_TRANSLATE_NOOP("Modelli", "Note"),
    QT_TRANSLATE_NOOP("Modelli", "Lista prodotti"),
    QT_TRANSLATE_NOOP("Modelli", "Codice"),
    QT_TRANSLATE_NOOP("Modelli", "Codice a barre"),
    QT_TRANSLATE_NOOP("Modelli", "Prodotto"),
    QT_TRANSLATE_NOOP("Modelli", "Descrizione"),
    QT_TRANSLATE_NOOP("Modelli", "UM"),
    QT_TRANSLATE_NOOP("Modelli", "Prezzo"),
    QT_TRANSLATE_NOOP("Modelli", "Prezzo con IVA"),
    QT_TRANSLATE_NOOP("Modelli", "Iva"),
    QT_TRANSLATE_NOOP("Modelli", "Quantità"),
    QT_TRANSLATE_NOOP("Modelli", "Sconto"),
    QT_TRANSLATE_NOOP("Modelli", "Totale"),
    QT_TRANSLATE_NOOP("Modelli", "Categoria"),
    QT_TRANSLATE_NOOP("Modelli", "Lista banche"),
    QT_TRANSLATE_NOOP("Modelli", "Banca"),
    QT_TRANSLATE_NOOP("Modelli", "Città"),
    QT_TRANSLATE_NOOP("Modelli", "Lista carico magazzino"),
    QT_TRANSLATE_NOOP("Modelli", "Elenco clienti"),
    QT_TRANSLATE_NOOP("Modelli", "Codice fiscale"),
    QT_TRANSLATE_NOOP("Modelli", "Partita IVA"),
    QT_TRANSLATE_NOOP("Modelli", "Distinta emissione RIBA"),
    QT_TRANSLATE_NOOP("Modelli", "Data emissione:"),
    QT_TRANSLATE_NOOP("Modelli", "Destinatario"),
    QT_TRANSLATE_NOOP("Modelli", "Banca domiciliata"),
    QT_TRANSLATE_NOOP("Modelli", "Causale"),
    QT_TRANSLATE_NOOP("Modelli", "Scadenza"),
    QT_TRANSLATE_NOOP("Modelli", "Importo"),
    QT_TRANSLATE_NOOP("Modelli", "Data:"),
    QT_TRANSLATE_NOOP("Modelli", "Riferimento"),
    QT_TRANSLATE_NOOP("Modelli", "Cliente"),
    QT_TRANSLATE_NOOP("Modelli", "C.IVA"),
    QT_TRANSLATE_NOOP("Modelli", "Imponibile"),
    QT_TRANSLATE_NOOP("Modelli", "Aliquota"),
    QT_TRANSLATE_NOOP("Modelli", "Imposta"),
    QT_TRANSLATE_NOOP("Modelli", "Pagamento"),
    QT_TRANSLATE_NOOP("Modelli", "Causale trasporto"),
    QT_TRANSLATE_NOOP("Modelli", "Aspetto esteriore dei beni"),
    QT_TRANSLATE_NOOP("Modelli", "Numero colli"),
    QT_TRANSLATE_NOOP("Modelli", "Peso lordo"),
    QT_TRANSLATE_NOOP("Modelli", "Peso netto"),
    QT_TRANSLATE_NOOP("Modelli", "Vettore"),
    QT_TRANSLATE_NOOP("Modelli", "Porto"),
    QT_TRANSLATE_NOOP("Modelli", "Consegna o inizio trasporto"),
    QT_TRANSLATE_NOOP("Modelli", "Data e ora"),
    QT_TRANSLATE_NOOP("Modelli", "Annotazioni"),
    QT_TRANSLATE_NOOP("Modelli", "Spese di trasporto"),
    QT_TRANSLATE_NOOP("Modelli", "Spese di incasso"),
    QT_TRANSLATE_NOOP("Modelli", "Scadenze"),
    QT_TRANSLATE_NOOP("Modelli", "Firma conducente"),
    QT_TRANSLATE_NOOP("Modelli", "Firma vettore"),
    QT_TRANSLATE_NOOP("Modelli", "Firma destinatario"),
    QT_TRANSLATE_NOOP("Modelli", "Data"),
    QT_TRANSLATE_NOOP("Modelli", "Elenco storico e-mail"),
    QT_TRANSLATE_NOOP("Modelli", "Nome file"),
    QT_TRANSLATE_NOOP("Modelli", "Fornitore o cliente"),
    QT_TRANSLATE_NOOP("Modelli", "Data invio"),
    QT_TRANSLATE_NOOP("Modelli", "Elenco fornitori"),
    QT_TRANSLATE_NOOP("Modelli", "Ragione sociale"),
    QT_TRANSLATE_NOOP("Modelli", "Inventario magazzino"),
    QT_TRANSLATE_NOOP("Modelli", "in data"),
    QT_TRANSLATE_NOOP("Modelli", "Prezzo unitario"),
    QT_TRANSLATE_NOOP("Modelli", "Registro IVA - Fatture di acquisto"),
    QT_TRANSLATE_NOOP("Modelli", "Registro IVA - Fatture di vendita"),
    QT_TRANSLATE_NOOP("Modelli", "Periodo:"),
    QT_TRANSLATE_NOOP("Modelli", "Data reg."),
    QT_TRANSLATE_NOOP("Modelli", "Data doc."),
    QT_TRANSLATE_NOOP("Modelli", "Num. prog."),
    QT_TRANSLATE_NOOP("Modelli", "Num. fatt."),
    QT_TRANSLATE_NOOP("Modelli", "Ragione sociale / Nome e cognome"),
    QT_TRANSLATE_NOOP("Modelli", "Riepilogo per aliquota"),
    QT_TRANSLATE_NOOP("Modelli", "Iva per acquisti"),
    QT_TRANSLATE_NOOP("Modelli", "Iva per le vendite"),
    QT_TRANSLATE_NOOP("Modelli", "Iva a credito (dal periodo precedente)"),
    QT_TRANSLATE_NOOP("Modelli", "Iva a debito (dal periodo precedente)"),
    QT_TRANSLATE_NOOP("Modelli", "Iva a credito"),
    QT_TRANSLATE_NOOP("Modelli", "Iva a debito"),
    QT_TRANSLATE_NOOP("Modelli", "* Le quote ricalcolate dalle righe non coincidono con gli importi salvati nella fattura: controllare con Strumenti, Ricalcola importi dei documenti. I totali in basso a destra sono quelli salvati."),
    QT_TRANSLATE_NOOP("Modelli", "Situazione agenti"),
    QT_TRANSLATE_NOOP("Modelli", "Destinatario:"),
    QT_TRANSLATE_NOOP("Modelli", "Documento"),
    QT_TRANSLATE_NOOP("Modelli", "Merce senza IVA"),
    QT_TRANSLATE_NOOP("Modelli", "Stato"),
    QT_TRANSLATE_NOOP("Modelli", "Pagate:"),
    QT_TRANSLATE_NOOP("Modelli", "Da pagare:"),
    QT_TRANSLATE_NOOP("Modelli", "Totale agente:"),
    QT_TRANSLATE_NOOP("Modelli", "Pagate"),
    QT_TRANSLATE_NOOP("Modelli", "Da pagare"),
    QT_TRANSLATE_NOOP("Modelli", "Totale provvigioni"),
    QT_TRANSLATE_NOOP("Modelli", "La provvigione si calcola sulla merce senza IVA, dopo gli sconti del documento e senza le spese di trasporto e incasso."),
    QT_TRANSLATE_NOOP("Modelli", "Lista scadenze"),
    QT_TRANSLATE_NOOP("Modelli", "Cliente o fornitore"),
    QT_TRANSLATE_NOOP("Modelli", "Tipo documento"),
    QT_TRANSLATE_NOOP("Modelli", "Numero documento"),
    QT_TRANSLATE_NOOP("Modelli", "Scadenza documento"),
    QT_TRANSLATE_NOOP("Modelli", "Tipo di pagamento"),
    QT_TRANSLATE_NOOP("Modelli", "Pagata (P) o non pagata (N)"),
    QT_TRANSLATE_NOOP("Modelli", "Scarico magazzino"),
    QT_TRANSLATE_NOOP("Modelli", "Statistiche"),
    QT_TRANSLATE_NOOP("Modelli", "Importi:"),
    QT_TRANSLATE_NOOP("Modelli", "Andamento mensile"),
    QT_TRANSLATE_NOOP("Modelli", "Mese"),
    QT_TRANSLATE_NOOP("Modelli", "Vendite"),
    QT_TRANSLATE_NOOP("Modelli", "Acquisti"),
    QT_TRANSLATE_NOOP("Modelli", "Vendite meno acquisti"),
    QT_TRANSLATE_NOOP("Modelli", "Clienti principali"),
    QT_TRANSLATE_NOOP("Modelli", "Documenti"),
    QT_TRANSLATE_NOOP("Modelli", "Venduto"),
    QT_TRANSLATE_NOOP("Modelli", "Articoli più venduti"),
    QT_TRANSLATE_NOOP("Modelli", "Articolo"),
    QT_TRANSLATE_NOOP("Modelli", "Preventivi e ordini"),
    QT_TRANSLATE_NOOP("Modelli", "Emessi"),
    QT_TRANSLATE_NOOP("Modelli", "Conclusi"),
    QT_TRANSLATE_NOOP("Modelli", "In corso"),
    QT_TRANSLATE_NOOP("Modelli", "Aperti"),
    QT_TRANSLATE_NOOP("Modelli", "Agenti"),
    QT_TRANSLATE_NOOP("Modelli", "Agente"),
    QT_TRANSLATE_NOOP("Modelli", "Provvigioni"),
    QT_TRANSLATE_NOOP("Modelli", "Le proforma sono escluse; le note di credito sono sottratte. Gli importi degli articoli sono quelli delle righe, prima degli sconti applicati all'intero documento. Per clienti e articoli sono elencati i primi"),
    QT_TRANSLATE_NOOP("Modelli", "FAC SIMILE"),
    QT_TRANSLATE_NOOP("Modelli", "Sesso"),
    QT_TRANSLATE_NOOP("Modelli", "Comune o stato di nascita"),
    QT_TRANSLATE_NOOP("Modelli", "Provincia"),
    QT_TRANSLATE_NOOP("Modelli", "Data di nascita"),
};

//Mette i testi fissi di un modello nella lingua del programma
QString traduci(const QString &modello)
{
    static const QRegularExpression testo("\\[\\[(.+?)\\]\\]");
    QString risultato;
    int posizione = 0;
    QRegularExpressionMatchIterator trovati = testo.globalMatch(modello);
    while(trovati.hasNext()){
        const QRegularExpressionMatch m = trovati.next();
        risultato += modello.midRef(posizione, m.capturedStart()-posizione);
        risultato += QCoreApplication::translate("Modelli", m.captured(1).toUtf8().constData()).toHtmlEscaped();
        posizione = m.capturedEnd();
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
    return componi(traduci(leggiRisorsa(nome)), dati);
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
