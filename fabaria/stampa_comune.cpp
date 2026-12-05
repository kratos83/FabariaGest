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
#include <QRegularExpression>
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

//Testi con un numero all'interno
struct TestiVoci
{
    Q_DECLARE_TR_FUNCTIONS(Voci)
};

//Le voci di install_db.sql e quelle piu' comuni, raccolte qui per i file di lingua
Q_DECL_UNUSED const char *const vociDiSerie[] = {
    QT_TRANSLATE_NOOP("Voci", "Rimessa diretta"),
    QT_TRANSLATE_NOOP("Voci", "BONIFICO BANCARIO"),
    QT_TRANSLATE_NOOP("Voci", "BONIFICO BANCARIO GENERICO"),
    QT_TRANSLATE_NOOP("Voci", "BONIFICO BANCARIO (A)"),
    QT_TRANSLATE_NOOP("Voci", "BONIFICO BANCARIO (B)"),
    QT_TRANSLATE_NOOP("Voci", "Coordinate Bancarie per effettuare bonif"),
    QT_TRANSLATE_NOOP("Voci", "C/LAVORAZIONE"),
    QT_TRANSLATE_NOOP("Voci", "C/RIPARAZIONE"),
    QT_TRANSLATE_NOOP("Voci", "C/VISIONE"),
    QT_TRANSLATE_NOOP("Voci", "CESSIONE"),
    QT_TRANSLATE_NOOP("Voci", "CONSEGNA C/TERZI"),
    QT_TRANSLATE_NOOP("Voci", "LAVORAZIONE"),
    QT_TRANSLATE_NOOP("Voci", "OMAGGIO"),
    QT_TRANSLATE_NOOP("Voci", "RESO"),
    QT_TRANSLATE_NOOP("Voci", "RESO C/LAVORAZIONE"),
    QT_TRANSLATE_NOOP("Voci", "RESO C/RIPARAZIONE"),
    QT_TRANSLATE_NOOP("Voci", "RESO C/VISIONE"),
    QT_TRANSLATE_NOOP("Voci", "RESO SCARTO INUTILIZZABILE"),
    QT_TRANSLATE_NOOP("Voci", "RIPARAZIONE"),
    QT_TRANSLATE_NOOP("Voci", "TENTATA VENDITA"),
    QT_TRANSLATE_NOOP("Voci", "VENDITA"),
    QT_TRANSLATE_NOOP("Voci", "A VISTA"),
    QT_TRANSLATE_NOOP("Voci", "BUSTA"),
    QT_TRANSLATE_NOOP("Voci", "CARTONE"),
    QT_TRANSLATE_NOOP("Voci", "SCATOLA"),
    QT_TRANSLATE_NOOP("Voci", "SCATOLA IN PANCALE"),
    QT_TRANSLATE_NOOP("Voci", "Porto franco"),
    QT_TRANSLATE_NOOP("Voci", "Porto assegnato"),
    QT_TRANSLATE_NOOP("Voci", "MITTENTE"),
    QT_TRANSLATE_NOOP("Voci", "DESTINATARIO"),
    QT_TRANSLATE_NOOP("Voci", "VETTORE"),
    QT_TRANSLATE_NOOP("Voci", "Esente IVA art. 15"),
    QT_TRANSLATE_NOOP("Voci", "Non imponibile art. 2"),
    QT_TRANSLATE_NOOP("Voci", "Non imponibile art.41 D.L 513"),
    QT_TRANSLATE_NOOP("Voci", "Esente IVA Art. 1 Fin.2008"),
    QT_TRANSLATE_NOOP("Voci", "Non imponibile art.8"),
    //Parole che si scrivono spesso a mano negli stessi campi
    QT_TRANSLATE_NOOP("Voci", "BONIFICO"),
    QT_TRANSLATE_NOOP("Voci", "Bonifico"),
    QT_TRANSLATE_NOOP("Voci", "CONTANTI"),
    QT_TRANSLATE_NOOP("Voci", "Contanti"),
    QT_TRANSLATE_NOOP("Voci", "ASSEGNO"),
    QT_TRANSLATE_NOOP("Voci", "Assegno"),
    QT_TRANSLATE_NOOP("Voci", "SCATOLE"),
    QT_TRANSLATE_NOOP("Voci", "SCATOLONE"),
    QT_TRANSLATE_NOOP("Voci", "SCATOLONI"),
    QT_TRANSLATE_NOOP("Voci", "CARTONI"),
    QT_TRANSLATE_NOOP("Voci", "BUSTE"),
    QT_TRANSLATE_NOOP("Voci", "SACCO"),
    QT_TRANSLATE_NOOP("Voci", "SACCHI"),
    QT_TRANSLATE_NOOP("Voci", "BANCALE"),
    QT_TRANSLATE_NOOP("Voci", "BANCALI"),
    QT_TRANSLATE_NOOP("Voci", "PANCALE"),
    QT_TRANSLATE_NOOP("Voci", "PANCALI"),
};

}

namespace StampaComune {

QString voceDiSerie(const QString &testo)
{
    if(testo.isEmpty())
        return testo;
    static const QRegularExpression iva("^Iva del ([0-9]+)%$");
    static const QRegularExpression ricevuta("^Ricevuta Bancaria ([0-9/]+) gg( fine mese)?$");
    QRegularExpressionMatch trovato = iva.match(testo);
    if(trovato.hasMatch())
        return TestiVoci::tr("Iva del %1%").arg(trovato.captured(1));
    trovato = ricevuta.match(testo);
    if(trovato.hasMatch())
        return (trovato.captured(2).isEmpty() ? TestiVoci::tr("Ricevuta Bancaria %1 gg")
                                              : TestiVoci::tr("Ricevuta Bancaria %1 gg fine mese"))
               .arg(trovato.captured(1));
    //Un testo che non e' nell'elenco torna uguale
    return QCoreApplication::translate("Voci", testo.toUtf8().constData());
}

double aNumero(const QVariant &valore)
{
    return valore.toString().replace(',','.').toDouble();
}

//Quanti decimali servono davvero, tra "minimo" e "massimo"
static int decimaliUtili(double n, int minimo, int massimo)
{
    int decimali = massimo;
    while(decimali > minimo){
        const double scala = std::pow(10.0, decimali-1);
        if(!qFuzzyCompare(1.0 + std::round(n*scala)/scala, 1.0 + std::round(n*scala*10)/(scala*10)))
            break;
        --decimali;
    }
    return decimali;
}

//Numero con al massimo "massimo" decimali, almeno "minimo"
QString numero(const QVariant &valore, int minimo, int massimo)
{
    const double n = aNumero(valore);
    return QLocale().toString(n, 'f', decimaliUtili(n, minimo, massimo));
}

//La preferenza si legge una volta sola: gli elenchi formattano migliaia di importi
static QString paeseValuta;
static bool valutaLetta = false;

QString valutaImpostata()
{
    if(!valutaLetta)
        impostaValuta(DatabaseSql::getPreferenzeSql("Valuta").toString());
    return paeseValuta;
}

void impostaValuta(const QString &paese)
{
    paeseValuta = paese;
    valutaLetta = true;
}

QString importoInValuta(double valore, int decimali, const QString &paese)
{
    if(paese.isEmpty())
        return QString::fromUtf8("€ ") + QLocale().toString(valore, 'f', decimali);
    //Simbolo, sua posizione e separatori sono quelli del paese
    return QLocale(paese).toCurrencyString(valore, QString(), decimali);
}

QString siglaValuta()
{
    const QString paese = valutaImpostata();
    return paese.isEmpty() ? QString("EUR") : QLocale(paese).currencySymbol(QLocale::CurrencyIsoCode);
}

QString euro(const QVariant &valore)
{
    return importoInValuta(aNumero(valore), 2, valutaImpostata());
}

//Prezzi unitari: si mostrano i decimali in piu' solo se presenti
QString prezzo(const QVariant &valore)
{
    const double n = aNumero(valore);
    return importoInValuta(n, decimaliUtili(n, 2, 5), valutaImpostata());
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
