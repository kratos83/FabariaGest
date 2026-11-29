#ifndef GRAFICO_MENSILE_H
#define GRAFICO_MENSILE_H

#include "statistiche_dati.h"

#include <QWidget>

/**********************************************************
 * Grafico a barre mese per mese: vendite dell'anno scelto e
 * di quello precedente, e acquisti. Passando sopra un mese
 * compaiono i valori.
 * *********************************************************/
class GraficoMensile : public QWidget
{
public:
    explicit GraficoMensile(QWidget *parent = 0);

    void imposta(const Statistiche::Dati &dati);

protected:
    void paintEvent(QPaintEvent *) override;
    bool event(QEvent *evento) override;

private:
    //Area delle barre, esclusi legenda e scritte degli assi
    QRectF area() const;

    Statistiche::Dati dati;
};

#endif // GRAFICO_MENSILE_H
