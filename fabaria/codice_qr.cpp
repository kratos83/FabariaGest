#include "codice_qr.h"
#include "stampa_comune.h"

#include "qrcodegen.hpp"

#include <QCoreApplication>
#include <QLocale>
#include <QPainter>
#include <QRegularExpression>

QString CodiceQr::scheda(const Articolo &articolo)
{
    //Il punto e virgola separa i campi, quindi non puo' comparire al loro interno
    auto pulito = [](QString testo){ return testo.replace(';', ',').simplified(); };

    if(pulito(articolo.codice).isEmpty())
        return QString();
    QStringList parti{"COD:"+pulito(articolo.codice)};
    if(!pulito(articolo.nome).isEmpty())
        parti << pulito(articolo.nome);
    parti << StampaComune::siglaValuta()+" "+QLocale(QLocale::Italian).toString(articolo.prezzo, 'f', 2);
    if(!pulito(articolo.lotto).isEmpty()){
        parti << QCoreApplication::translate("CodiceQr","LOTTO %1").arg(pulito(articolo.lotto));
        if(articolo.scadenza.isValid())
            parti << QCoreApplication::translate("CodiceQr","SCAD %1").arg(articolo.scadenza.toString("dd/MM/yyyy"));
    }
    return parti.join("; ");
}

QString CodiceQr::codice_da_scheda(const QString &testo)
{
    static const QRegularExpression inizio("^\\s*COD:([^;]+)");
    return inizio.match(testo).captured(1).trimmed();
}

QImage CodiceQr::immagine(const QString &testo, int punti)
{
    if(testo.isEmpty() || punti < 1)
        return QImage();
    try{
        const qrcodegen::QrCode codice = qrcodegen::QrCode::encodeText(testo.toUtf8().constData(),
                                                                       qrcodegen::QrCode::Ecc::MEDIUM);
        //Attorno al codice serve un margine bianco di quattro quadretti
        const int margine = 4, quadretti = codice.getSize() + 2*margine;
        QImage img(quadretti*punti, quadretti*punti, QImage::Format_RGB32);
        img.fill(Qt::white);
        QPainter disegno(&img);
        for(int y = 0; y < codice.getSize(); ++y)
            for(int x = 0; x < codice.getSize(); ++x)
                if(codice.getModule(x, y))
                    disegno.fillRect((x+margine)*punti, (y+margine)*punti, punti, punti, Qt::black);
        return img;
    }
    catch(const std::length_error &){
        return QImage();
    }
}
