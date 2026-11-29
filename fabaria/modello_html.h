#ifndef MODELLO_HTML_H
#define MODELLO_HTML_H

#include <QImage>
#include <QPageLayout>
#include <QString>
#include <QVariantMap>

class QPrinter;

/**********************************************************
 * Stampe in HTML: un modello (file in stampa/) viene
 * riempito con i dati e impaginato da QTextDocument.
 *
 * Nei modelli:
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

}

#endif // MODELLO_HTML_H
