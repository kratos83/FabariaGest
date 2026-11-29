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
QString tr(const char *testo)
{
    return QApplication::translate("Stampe", testo);
}

QString pieDiPagina()
{
    return tr("FabariaGest - versione ") + FABARIA_VERSIONE;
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
    const QString predefinito = tr("Predefinito");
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
    const QImage logo(settingsManager->generalValue("Image_resize/dir_image",QVariant()).toString());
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
