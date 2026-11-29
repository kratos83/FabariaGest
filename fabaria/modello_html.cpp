#include "modello_html.h"

#include <QBuffer>
#include <QFile>
#include <QPrinter>
#include <QRegularExpression>
#include <QTextDocument>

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
    printer->setPageSize(QPageSize(QPageSize::A4));
    printer->setPageOrientation(orientamento);
    //Margini minimi: QTextDocument aggiunge i propri 2 cm
    printer->setPageMargins(QMarginsF(3,3,3,3), QPageLayout::Millimeter);

    QTextDocument documento;
    documento.setDocumentMargin(0);
    documento.setHtml(html);
    //Senza dimensione di pagina impostata, print() impagina e numera le pagine
    documento.print(printer);
}
