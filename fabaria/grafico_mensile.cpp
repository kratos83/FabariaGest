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
#include "grafico_mensile.h"
#include "lingua.h"
#include "stampa_comune.h"

#include <QApplication>
#include <QHelpEvent>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include <cmath>

namespace {

const int Serie = 3;
const double LarghezzaBarra = 14, SpazioBarre = 2, Raggio = 4;

//Testi da tradurre, nel contesto "Statistiche"
struct TestiStatistiche
{
    Q_DECLARE_TR_FUNCTIONS(Statistiche)
};

double valore(const Statistiche::Mese &m, int serie)
{
    return serie == 0 ? m.venditePrecedenti : serie == 1 ? m.vendite : m.acquisti;
}

//L'anno precedente fa da confronto, in grigio; vendite e acquisti hanno colori
//distinguibili anche con i difetti di visione dei colori, scelti per ciascun tema
QColor colore(int serie, bool scuro)
{
    if(serie == 0)
        return QColor(scuro ? "#6b7280" : "#b4bcc8");
    if(serie == 1)
        return QColor(scuro ? "#338ced" : "#257de0");
    return QColor(scuro ? "#e76624" : "#f47230");
}

//Passo "tondo" della scala
double passo(double intervallo)
{
    const double grezzo = intervallo/4;
    const double base = std::pow(10.0, std::floor(std::log10(grezzo)));
    for(double fattore : {1.0, 2.0, 2.5, 5.0})
        if(grezzo <= fattore*base)
            return fattore*base;
    return 10*base;
}

//Barra con l'estremita' arrotondata, appoggiata sullo zero
QPainterPath barra(double x, double larghezza, double zero, double fine)
{
    const double raggio = std::min(Raggio, std::fabs(fine-zero));
    const double verso = fine < zero ? 1 : -1;
    QPainterPath p;
    p.moveTo(x, zero);
    p.lineTo(x, fine + verso*raggio);
    p.quadTo(x, fine, x+raggio, fine);
    p.lineTo(x+larghezza-raggio, fine);
    p.quadTo(x+larghezza, fine, x+larghezza, fine + verso*raggio);
    p.lineTo(x+larghezza, zero);
    p.closeSubpath();
    return p;
}

}

GraficoMensile::GraficoMensile(QWidget *parent) :
    QWidget(parent)
{
    setMinimumHeight(240);
    setMouseTracking(true);
}

void GraficoMensile::imposta(const Statistiche::Dati &nuovi)
{
    dati = nuovi;
    update();
}

QRectF GraficoMensile::area() const
{
    const double sinistra = fontMetrics().horizontalAdvance("-9.999.999")+14;
    const double sopra = fontMetrics().height()+18, sotto = fontMetrics().height()+10;
    return QRectF(sinistra, sopra, width()-sinistra-10, height()-sopra-sotto);
}

void GraficoMensile::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool scuro = palette().color(QPalette::Base).lightness() < 128;
    const QColor testo = palette().color(QPalette::Text);
    QColor tenue = testo, griglia = testo;
    tenue.setAlphaF(0.65);
    griglia.setAlphaF(0.12);
    p.fillRect(rect(), palette().color(QPalette::Base));

    //Legenda
    const QStringList nomi{TestiStatistiche::tr("Vendite %1").arg(dati.anno-1), TestiStatistiche::tr("Vendite %1").arg(dati.anno),
                           TestiStatistiche::tr("Acquisti %1").arg(dati.anno)};
    double x = area().left();
    for(int s = 0; s < Serie; ++s){
        p.setPen(Qt::NoPen);
        p.setBrush(colore(s, scuro));
        p.drawRoundedRect(QRectF(x, 8, 10, 10), 2, 2);
        p.setPen(testo);
        const int largo = fontMetrics().horizontalAdvance(nomi.at(s));
        p.drawText(QRectF(x+16, 3, largo+4, 20), Qt::AlignVCenter, nomi.at(s));
        x += largo+44;
    }

    double minimo = 0, massimo = 0;
    for(const Statistiche::Mese &m : dati.mesi)
        for(int s = 0; s < Serie; ++s){
            minimo = std::min(minimo, valore(m, s));
            massimo = std::max(massimo, valore(m, s));
        }
    if(qFuzzyIsNull(massimo-minimo))
        massimo = 100;
    const double intervallo = passo(massimo-minimo);
    minimo = std::floor(minimo/intervallo)*intervallo;
    massimo = std::ceil(massimo/intervallo)*intervallo;

    const QRectF spazio = area();
    auto y = [&](double v){ return spazio.bottom() - (v-minimo)/(massimo-minimo)*spazio.height(); };

    for(double v = minimo; v <= massimo + intervallo/2; v += intervallo){
        p.setPen(QPen(griglia, 1));
        p.drawLine(QPointF(spazio.left(), y(v)), QPointF(spazio.right(), y(v)));
        p.setPen(tenue);
        p.drawText(QRectF(0, y(v)-10, spazio.left()-8, 20), Qt::AlignRight | Qt::AlignVCenter,
                   QLocale().toString(v, 'f', intervallo < 1 ? 2 : 0));
    }

    const double colonna = spazio.width()/12;
    const double largo = std::max(2.0, std::min(LarghezzaBarra, (colonna*0.8 - (Serie-1)*SpazioBarre)/Serie));
    const double gruppo = Serie*largo + (Serie-1)*SpazioBarre;
    for(int m = 0; m < 12; ++m){
        const double inizio = spazio.left() + colonna*m;
        if(dati.mese == m+1)
            p.fillRect(QRectF(inizio, spazio.top(), colonna, spazio.height()), griglia);
        p.setPen(Qt::NoPen);
        for(int s = 0; s < Serie; ++s){
            const double v = valore(dati.mesi.at(m), s);
            if(qFuzzyIsNull(v))
                continue;
            p.setBrush(colore(s, scuro));
            p.drawPath(barra(inizio + (colonna-gruppo)/2 + s*(largo+SpazioBarre), largo, y(0), y(v)));
        }
        p.setPen(tenue);
        p.drawText(QRectF(inizio, spazio.bottom()+4, colonna, fontMetrics().height()+4), Qt::AlignCenter,
                   Defines::localeDeiNomi().standaloneMonthName(m+1, QLocale::ShortFormat));
    }
    p.setPen(QPen(tenue, 1));
    p.drawLine(QPointF(spazio.left(), y(0)), QPointF(spazio.right(), y(0)));
}

bool GraficoMensile::event(QEvent *evento)
{
    //Il suggerimento vale per tutta la colonna del mese, non solo per le barre
    if(evento->type() == QEvent::ToolTip){
        const QHelpEvent *aiuto = static_cast<QHelpEvent*>(evento);
        const QRectF spazio = area();
        const int mese = static_cast<int>((aiuto->pos().x()-spazio.left())/(spazio.width()/12));
        if(aiuto->pos().x() >= spazio.left() && mese >= 0 && mese < 12){
            const Statistiche::Mese &m = dati.mesi.at(mese);
            QString nome = Defines::localeDeiNomi().standaloneMonthName(mese+1);
            nome = nome.left(1).toUpper()+nome.mid(1);
            QToolTip::showText(aiuto->globalPos(), nome+"\n"
                +TestiStatistiche::tr("Vendite %1").arg(dati.anno)+": "+StampaComune::euro(m.vendite)+"\n"
                +TestiStatistiche::tr("Vendite %1").arg(dati.anno-1)+": "+StampaComune::euro(m.venditePrecedenti)+"\n"
                +TestiStatistiche::tr("Acquisti %1").arg(dati.anno)+": "+StampaComune::euro(m.acquisti), this);
        }
        else
            QToolTip::hideText();
        return true;
    }
    return QWidget::event(evento);
}
