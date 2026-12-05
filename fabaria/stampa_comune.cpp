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
#include "stampa_comune.h"
#include "databasesql.h"
#include "modello_html.h"
#include "settingsmanager.h"
#include "versione.h"

#include <QApplication>
#include <QImage>
#include <QLocale>
#include <QSqlQuery>

#include <cmath>

using DatabaseSql::selectQueryExec;

namespace {

//Testi tradotti nel contesto "Stampe" dei file di lingua
//Testi da tradurre, nel contesto "Stampe"
struct TestiStampe
{
    Q_DECLARE_TR_FUNCTIONS(Stampe)
};

QString pieDiPagina()
{
    return TestiStampe::tr("FabariaGest - versione ") + FABARIA_VERSIONE;
}

}

namespace StampaComune {

double aNumero(const QVariant &valore)
{
    return valore.toString().replace(',','.').toDouble();
}

//Numero con al massimo "massimo" decimali, almeno "minimo"
QString numero(const QVariant &valore, int minimo, int massimo)
{
    const QLocale locale;
    const double n = aNumero(valore);
    int decimali = massimo;
    while(decimali > minimo){
        const double scala = std::pow(10.0, decimali-1);
        if(!qFuzzyCompare(1.0 + std::round(n*scala)/scala, 1.0 + std::round(n*scala*10)/(scala*10)))
            break;
        --decimali;
    }
    return locale.toString(n, 'f', decimali);
}

QString euro(const QVariant &valore)
{
    return QString::fromUtf8("€ ") + numero(valore, 2, 2);
}

//Prezzi unitari: si mostrano i decimali in piu' solo se presenti
QString prezzo(const QVariant &valore)
{
    return QString::fromUtf8("€ ") + numero(valore, 2, 5);
}

QString percento(const QVariant &valore)
{
    return numero(valore, 0, 2) + "%";
}

//Unisce le parti non vuote
QString unisci(const QStringList &parti, const QString &separatore)
{
    QStringList piene;
    for(const QString &parte : parti)
        if(!parte.trimmed().isEmpty())
            piene << parte.trimmed();
    return piene.join(separatore);
}

QString conEtichetta(const QString &etichetta, const QString &valore)
{
    return valore.trimmed().isEmpty() ? QString() : etichetta + valore.trimmed();
}

QString localita(const QString &cap, const QString &citta, const QString &provincia)
{
    return unisci({cap, citta, provincia.trimmed().isEmpty() ? QString() : "("+provincia.trimmed()+")"});
}

//Intestazione con i dati dell'azienda predefinita
QVariantMap datiAzienda()
{
    const QString predefinito = TestiStampe::tr("Predefinito");
    QSqlQuery azienda = selectQueryExec("select * from azienda where id = ? and predefinito = ?",
        QVariantList() << settingsManager->generalValue("Azienda/id",QVariant()).toString() << predefinito);
    bool trovata = azienda.next();
    if(!trovata){
        azienda = selectQueryExec("select * from azienda where predefinito = ?", QVariantList() << predefinito);
        trovata = azienda.next();
    }

    QVariantMap dati;
    dati["pie_pagina"] = pieDiPagina();
    dati["logo"] = QString();
    const QImage logo(DatabaseSql::getPreferenzeSql("ImageResizeDirImage").toString());
    if(!logo.isNull())
        dati["logo"] = ModelloHtml::immagine(logo.height() > 120
                       ? logo.scaledToHeight(120, Qt::SmoothTransformation) : logo);
    if(!trovata)
        return dati;

    auto campo = [&](int colonna){ return azienda.value(colonna).toString(); };
    dati["azienda_nome"] = campo(1);
    dati["azienda_dettagli"] = unisci({
        unisci({campo(4), localita(campo(5), campo(6), campo(7))}, " - "),
        unisci({conEtichetta("Tel. ", campo(8)), conEtichetta("Fax ", campo(9))}),
        unisci({conEtichetta("e-mail: ", campo(11)), conEtichetta("Internet: ", campo(10))}),
        unisci({conEtichetta("C.F: ", campo(3)), conEtichetta("P.Iva: ", campo(2))})
    }, "\n");
    return dati;
}

//Aggiunge una riga alla tabella del modello, con il fondo alternato
void aggiungiRiga(QVariantList &righe, QVariantMap riga)
{
    riga["sfondo"] = righe.size()%2 ? "#f4f6f9" : "#ffffff";
    righe << riga;
}

}
