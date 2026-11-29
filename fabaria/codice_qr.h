#ifndef CODICE_QR_H
#define CODICE_QR_H

#include <QDate>
#include <QImage>
#include <QString>

/**********************************************************
 * QR code degli articoli. Il contenuto e' la scheda
 * dell'articolo, su una riga sola perche' possa essere
 * letto anche dai lettori collegati alla tastiera.
 * *********************************************************/
namespace CodiceQr {

struct Articolo {
    QString codice, nome;
    double prezzo = 0;          //unitario, IVA compresa
    QString lotto;
    QDate scadenza;             //del lotto
};

//Testo della scheda; vuoto se manca il codice
QString scheda(const Articolo &articolo);

//Codice articolo contenuto in una scheda letta; vuoto se il testo e' un'altra cosa
QString codice_da_scheda(const QString &testo);

//Immagine del QR; nulla se il testo e' vuoto o troppo lungo
QImage immagine(const QString &testo, int punti = 8);

}

#endif // CODICE_QR_H
