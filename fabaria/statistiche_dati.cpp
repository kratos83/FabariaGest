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
#include "statistiche_dati.h"
#include "databasesql.h"
#include "documenti.h"
#include "tipi_documento.h"

#include <QCoreApplication>
#include <QDate>
#include <QHash>
#include <QSet>
#include <QSqlQuery>

#include <algorithm>
#include <cmath>
#include <functional>

namespace {

//Una nota di credito si sottrae, qualunque segno abbia il valore salvato
double con_segno(const QString &tipo, double valore)
{
    return tipo == Tipi::NotaDiCredito ? -std::fabs(valore) : valore;
}

void ordina(QList<Statistiche::Voce> &voci)
{
    std::sort(voci.begin(), voci.end(), [](const Statistiche::Voce &a, const Statistiche::Voce &b){
        return a.importo != b.importo ? a.importo > b.importo
                                      : QString::localeAwareCompare(a.nome, b.nome) < 0;
    });
}

//Legge i documenti di un anno e passa mese, tipo, importo scelto e intestatario
void scorri(const Documenti::Famiglia &famiglia, int anno, bool conIva,
            const std::function<void(int mese, double importo, const QVariant &idCliente,
                                     const QString &cliente)> &azione)
{
    QSqlQuery query = DatabaseSql::selectQueryExec(
        "SELECT MONTH(t.data),t."+famiglia.colonnaTipo+","+(conIva ? "t.totale" : "d.prezzo_s_iva")
        +",t.id_cliente,t.fornitore FROM "+famiglia.testata+" t LEFT JOIN "+famiglia.dettaglio
        +" d ON d.id=t.id AND d.anno_ins=t.anno_ins WHERE t.anno_ins=? AND COALESCE(t."
        +famiglia.colonnaTipo+",'')<>?", QVariantList() << anno << Tipi::Proforma);
    while(query.next())
        azione(query.value(0).toInt(), con_segno(query.value(1).toString(), query.value(2).toDouble()),
               query.value(3), query.value(4).toString());
}

void leggi_acquisti(Statistiche::Dati &dati)
{
    const Documenti::Famiglia &famiglia = Documenti::fatture_acquisto();
    QSqlQuery query = DatabaseSql::selectQueryExec(
        "SELECT MONTH(t.data),t."+famiglia.colonnaTipo+","+(dati.conIva ? "t.totale" : "d.prezzo_s_iva")
        +" FROM "+famiglia.testata+" t LEFT JOIN "+famiglia.dettaglio
        +" d ON d.id=t.id AND d.anno_ins=t.anno_ins WHERE t.anno_ins=? AND COALESCE(t."
        +famiglia.colonnaTipo+",'')<>?", QVariantList() << dati.anno << Tipi::Proforma);
    while(query.next()){
        const int mese = query.value(0).toInt();
        if(mese >= 1 && mese <= 12)
            dati.mesi[mese-1].acquisti += con_segno(query.value(1).toString(), query.value(2).toDouble());
    }
}

void leggi_articoli(Statistiche::Dati &dati)
{
    const Documenti::Famiglia &famiglia = Documenti::fatture_vendita();
    QString sql = "SELECT a.cod_art,a.nome_articolo,a.quantita,"
        +QString(dati.conIva ? "a.totale" : "a.prezzo_s_iva")+",t."+famiglia.colonnaTipo+",t.id FROM "
        +famiglia.articoli+" a JOIN "+famiglia.testata+" t ON t.id=a.id AND t.anno_ins=a.anno_ins "
        "WHERE t.anno_ins=? AND COALESCE(t."+famiglia.colonnaTipo+",'')<>?";
    QVariantList valori = QVariantList() << dati.anno << Tipi::Proforma;
    if(dati.mese){
        sql += " AND MONTH(t.data)=?";
        valori << dati.mese;
    }
    QSqlQuery query = DatabaseSql::selectQueryExec(sql, valori);

    QHash<QString,Statistiche::Voce> articoli;
    QHash<QString,QSet<int> > documenti;
    while(query.next()){
        const QString codice = query.value(0).toString().trimmed(), nome = query.value(1).toString().trimmed();
        //Le righe scritte a mano, senza codice, si riconoscono dal nome
        const bool senzaCodice = codice.isEmpty() || codice == "0";
        const QString chiave = senzaCodice ? "n:"+nome.toLower() : "c:"+codice;
        const QString tipo = query.value(4).toString();
        Statistiche::Voce &voce = articoli[chiave];
        voce.codice = senzaCodice ? QString() : codice;
        if(!nome.isEmpty())
            voce.nome = nome;
        voce.quantita += con_segno(tipo, query.value(2).toDouble());
        const double importo = con_segno(tipo, query.value(3).toDouble());
        voce.importo += importo;
        dati.righeVendute += importo;
        documenti[chiave] << query.value(5).toInt();
    }
    for(auto it = articoli.begin(); it != articoli.end(); ++it)
        it->documenti = documenti.value(it.key()).size();
    dati.articoli = articoli.values();
    ordina(dati.articoli);
}

enum Esito { Aperto, InCorso, Concluso };

//"evaso" contiene il codice del documento nato da questo: si segue fin dove e' arrivato
Esito esito(const QString &evaso, int id, int anno)
{
    if(evaso.isEmpty())
        return Aperto;
    const QVariantList chiave = QVariantList() << id << anno;
    if(evaso == Tipi::Ordine){
        QSqlQuery ordine = DatabaseSql::selectQueryExec("SELECT evaso,evaso_id,evaso_anno FROM "
            +Documenti::ordini().testata+" WHERE id=? AND anno_ins=?", chiave);
        if(!ordine.next() || ordine.value(0).toString().isEmpty() || ordine.value(0).toString() == Tipi::Ordine)
            return InCorso;
        return esito(ordine.value(0).toString(), ordine.value(1).toInt(), ordine.value(2).toInt());
    }
    if(evaso == Tipi::Proforma){
        //La proforma diventata fattura resta lo stesso documento
        QSqlQuery fattura = DatabaseSql::selectQueryExec("SELECT tipo_fattura FROM "
            +Documenti::fatture_vendita().testata+" WHERE id=? AND anno_ins=?", chiave);
        return fattura.next() && fattura.value(0).toString() != Tipi::Proforma ? Concluso : InCorso;
    }
    return Concluso;
}

Statistiche::Trasformazioni trasformazioni(const Documenti::Famiglia &famiglia, const QString &nome,
                                           const Statistiche::Dati &dati)
{
    QString sql = "SELECT t.evaso,t.evaso_id,t.evaso_anno,"+QString(dati.conIva ? "t.totale" : "d.prezzo_s_iva")
        +" FROM "+famiglia.testata+" t LEFT JOIN "+famiglia.dettaglio
        +" d ON d.id=t.id AND d.anno_ins=t.anno_ins WHERE t.anno_ins=?";
    QVariantList valori = QVariantList() << dati.anno;
    if(dati.mese){
        sql += " AND MONTH(t.data)=?";
        valori << dati.mese;
    }
    QSqlQuery query = DatabaseSql::selectQueryExec(sql, valori);

    Statistiche::Trasformazioni t;
    t.nome = nome;
    auto conta = [](Statistiche::Quantita &q, double valore){ ++q.numero; q.valore += valore; };
    while(query.next()){
        const double valore = query.value(3).toDouble();
        const Esito come = esito(query.value(0).toString(), query.value(1).toInt(), query.value(2).toInt());
        conta(t.totale, valore);
        conta(come == Concluso ? t.conclusi : come == InCorso ? t.inCorso : t.aperti, valore);
    }
    return t;
}

}

QList<int> Statistiche::anni()
{
    QStringList parti;
    for(const Documenti::Famiglia &f : {Documenti::fatture_vendita(), Documenti::fatture_acquisto(),
                                        Documenti::preventivi(), Documenti::ordini()})
        parti << "SELECT anno_ins FROM "+f.testata;
    QSqlQuery query = DatabaseSql::selectQueryExec(parti.join(" UNION "));

    QList<int> anni;
    while(query.next())
        if(query.value(0).toInt() > 0)
            anni << query.value(0).toInt();
    if(!anni.contains(Documenti::esercizio()))
        anni << Documenti::esercizio();
    std::sort(anni.begin(), anni.end(), std::greater<int>());
    return anni;
}

Statistiche::Dati Statistiche::leggi(int anno, int mese, bool conIva)
{
    Dati dati;
    dati.anno = anno;
    dati.mese = mese;
    dati.conIva = conIva;

    QHash<QString,Voce> clienti;
    scorri(Documenti::fatture_vendita(), anno, conIva,
           [&](int m, double importo, const QVariant &id, const QString &nome){
        if(m >= 1 && m <= 12)
            dati.mesi[m-1].vendite += importo;
        if(mese && m != mese)
            return;
        //Il cliente si riconosce dall'ID in anagrafica; senza, dal nome scritto sul documento
        Voce &voce = clienti[id.toInt() > 0 ? "i:"+id.toString() : "n:"+nome.trimmed().toLower()];
        voce.nome = nome.trimmed();
        ++voce.documenti;
        voce.importo += importo;
    });
    dati.clienti = clienti.values();
    ordina(dati.clienti);

    scorri(Documenti::fatture_vendita(), anno-1, conIva,
           [&](int m, double importo, const QVariant &, const QString &){
        if(m >= 1 && m <= 12)
            dati.mesi[m-1].venditePrecedenti += importo;
    });

    leggi_acquisti(dati);
    leggi_articoli(dati);

    dati.documenti << trasformazioni(Documenti::preventivi(),
                                     QCoreApplication::translate("Statistiche", "Preventivi"), dati)
                   << trasformazioni(Documenti::ordini(),
                                     QCoreApplication::translate("Statistiche", "Ordini"), dati);

    Provvigioni::Filtro filtro;
    filtro.anno = anno;
    filtro.mese = mese;
    dati.agenti = Provvigioni::per_agente(Provvigioni::elenco(filtro));
    return dati;
}

int Statistiche::ultimo_mese(const Dati &dati)
{
    return dati.anno == QDate::currentDate().year() ? QDate::currentDate().month() : 12;
}

Statistiche::Mese Statistiche::periodo(const Dati &dati)
{
    Mese somma;
    for(int m = 1; m <= 12; ++m){
        const Mese &mese = dati.mesi.at(m-1);
        if(dati.mese ? m == dati.mese : true){
            somma.vendite += mese.vendite;
            somma.acquisti += mese.acquisti;
        }
        if(dati.mese ? m == dati.mese : m <= ultimo_mese(dati))
            somma.venditePrecedenti += mese.venditePrecedenti;
    }
    return somma;
}
