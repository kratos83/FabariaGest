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
#include "print.h"
#include "tipi_documento.h"
#include "databasesql.h"
#include "esportazione.h"
#include "defines.h"
#include "ean13.h"
#include "codice_qr.h"
#include "modello_html.h"
#include "righe_documento.h"
#include "stampa_comune.h"

#include <QApplication>
#include <QHash>
#include <QLocale>

using DatabaseSql::selectQueryExec;
using namespace StampaComune;

namespace {

//Testi tradotti nel contesto "Stampe" dei file di lingua
QString tr(const char *testo)
{
    return QApplication::translate("Stampe", testo);
}

//Testi da tradurre, nel contesto "Stampe"
struct TestiStampe
{
    Q_DECLARE_TR_FUNCTIONS(Stampe)
};

// ---------------------------------------------------------------- date

QString data(const QVariant &valore, const QString &formato = "dd/MM/yyyy")
{
    if(valore.type() == QVariant::DateTime)
        return valore.toDateTime().toString(formato);
    const QDate d = valore.toDate();
    return d.isValid() && d.year() > 1 ? d.toString(formato) : QString();
}

// ---------------------------------------------------------------- tabelle

//Campi di un record con il nome usato nel modello
QVariantMap campi(const QSqlRecord &record, std::initializer_list<const char *> nomi)
{
    QVariantMap valori;
    for(const char *nome : nomi)
        valori[nome] = record.value(nome).toString();
    return valori;
}

//Tutte le righe di un modello (alcuni le caricano a blocchi)
QList<QSqlRecord> righeModello(QSqlQueryModel *modello)
{
    while(modello->canFetchMore())
        modello->fetchMore();
    QList<QSqlRecord> righe;
    for(int i = 0; i < modello->rowCount(); ++i)
        righe << modello->record(i);
    return righe;
}

//Righe selezionate in un elenco, ciascuna una sola volta
QList<QSqlRecord> righeSelezionate(QSqlQueryModel *modello, const QModelIndexList &indici)
{
    QList<int> viste;
    QList<QSqlRecord> righe;
    for(const QModelIndex &indice : indici){
        if(viste.contains(indice.row()))
            continue;
        viste << indice.row();
        righe << modello->record(indice.row());
    }
    return righe;
}

//Riempie con i dati e quelli dell'azienda il modello di un elenco
void stampaElenco(QPrinter *printer, const QString &modello, const QVariantMap &dati,
                  QPageLayout::Orientation orientamento = QPageLayout::Landscape)
{
    QVariantMap completi = datiAzienda();
    for(auto it = dati.constBegin(); it != dati.constEnd(); ++it)
        completi[it.key()] = it.value();

    //Righe impaginate insieme in una stampa lunga
    const int perBlocco = 2000;
    const QVariantList righe = completi.value("righe").toList();
    Avanzamento *avanzamento = Esportazione::in_corso();
    if(!avanzamento || righe.size() <= perBlocco){
        ModelloHtml::stampa(printer, ModelloHtml::componiDaRisorsa(modello, completi), orientamento);
        return;
    }
    const int blocchi = (righe.size()+perBlocco-1)/perBlocco;
    ModelloHtml::stampaBlocchi(printer, blocchi, [&](int blocco){
        QVariantMap parte = completi;
        parte["righe"] = QVariant(righe.mid(blocco*perBlocco, perBlocco));
        //Totale e pie' di pagina solo in fondo
        if(blocco < blocchi-1){
            parte["somma"] = QString();
            parte["pie_pagina"] = QString();
        }
        return ModelloHtml::componiDaRisorsa(modello, parte);
    }, orientamento, [&](int blocco, int pagina, int pagine){
        const int fatte = qMin(righe.size(), blocco*perBlocco + pagina*perBlocco/qMax(1, pagine));
        return avanzamento->passo(fatte, righe.size(), TestiStampe::tr("Stampa delle righe: %1 di %2...")
                                  .arg(fatte).arg(righe.size()));
    });
}

//Elenco di documenti: numero, data, intestatario, totale
void stampaElencoDocumenti(QPrinter *printer, QSqlQueryModel *dataset, const QString &titolo,
                           const QString &intestatario)
{
    QVariantList righe;
    double somma = 0;
    for(const QSqlRecord &r : righeModello(dataset)){
        //La proforma si elenca, ma non e' una vendita: resta fuori dal totale
        const bool proforma = r.value("tipo_fattura").toString() == Tipi::Proforma;
        const QString nota = proforma ? " ("+TestiStampe::tr("proforma, esclusa dal totale")+")" : QString();
        aggiungiRiga(righe, {{"id", r.value("id").toString()}, {"data", data(r.value("data"))},
                             {"intestatario", r.value("fornitore").toString()+nota},
                             {"totale", euro(r.value("totale"))}});
        if(!proforma)
            somma += aNumero(r.value("totale"));
    }
    stampaElenco(printer, "elenco_documenti.html",
                 {{"titolo", titolo}, {"intestazione_nome", intestatario}, {"righe", righe}, {"somma", euro(somma)}},
                 QPageLayout::Portrait);
}

// ---------------------------------------------------------------- documenti

struct TipoDocumento {
    QString tabellaTestata;     //dati del documento
    QString tabellaArticoli;
    QString campoTipo;          //campo dell'elenco con il tipo di documento
    QString titolo;             //titolo se il tipo e' vuoto
    QString campoRiferimento;   //ordine o preventivo di riferimento
    bool prezzi;                //il DDT non riporta importi
};

//Righe del documento con quel numero nell'anno indicato
QList<QSqlRecord> leggiRighe(const QString &tabella, int id, const QVariant &anno)
{
    QList<QSqlRecord> righe;
    QSqlQuery query = selectQueryExec("select * from "+tabella+" where id = ? and anno_ins = ?",
                                      QVariantList() << id << anno);
    while(query.next())
        righe << query.record();
    return righe;
}

//Riepilogo per aliquota IVA, con gli sconti di testata e le spese come nei totali del documento
QVariantList riepilogoIva(const QList<QSqlRecord> &articoli, const QSqlRecord &testata)
{
    auto valore = [&](const char *nome){ return aNumero(testata.value(nome)); };

    QMap<double,double> imponibili;
    for(const QSqlRecord &a : articoli)
        imponibili[aNumero(a.value("iva"))] += aNumero(a.value("prezzo_s_iva"));

    //Nelle note di credito i totali del documento sono negativi
    const RigheDocumento::Totali totali = RigheDocumento::calcolaTotali(
                imponibili, valore("sconto_1"), valore("sconto_2"), valore("sconto_3"),
                valore("spese_trasporto") + valore("spese_incasso"), valore("totale") < 0);

    QVariantList righe;
    for(const RigheDocumento::QuotaIva &quota : totali.quote){
        //Con una sola aliquota valgono al centesimo i totali del documento
        const bool unica = totali.quote.size() == 1;
        QSqlQuery aliquota = selectQueryExec("select descrizione from aliquota where iva = ?",
                                             QVariantList() << quota.aliquota);
        righe << QVariantMap{{"codice", numero(quota.aliquota, 0, 2)},
                             {"descrizione", aliquota.next() ? voceDiSerie(aliquota.value(0).toString()) : QString()},
                             {"imponibile", euro(unica ? valore("prezzo_s_iva") : quota.imponibile)},
                             {"aliquota", percento(quota.aliquota)},
                             {"imposta", euro(unica ? valore("iva") : quota.imposta)}};
    }
    return righe;
}

void stampaDocumento(QPrinter *printer, QSqlQueryModel *dataset, const QModelIndex &index, int id,
                     const TipoDocumento &tipo)
{
    const QSqlRecord elenco = dataset->record(index.row());
    const QList<QSqlRecord> testate = leggiRighe(tipo.tabellaTestata, id, elenco.value("anno_ins"));
    if(testate.isEmpty()){
        Defines::segnalaErrore(TestiStampe::tr("Il documento selezionato non ha dati da stampare"));
        return;
    }
    const QSqlRecord t = testate.first();
    const QList<QSqlRecord> articoli = leggiRighe(tipo.tabellaArticoli, id, elenco.value("anno_ins"));
    auto campo = [&](const char *nome){ return t.value(nome).toString(); };

    QVariantMap dati = datiAzienda();
    const QString tipoDocumento = Tipi::nome(elenco.value(tipo.campoTipo).toString());
    dati["titolo"] = tipoDocumento.isEmpty() ? tipo.titolo : tipoDocumento;
    dati["numero"] = QString::number(id);
    dati["data"] = data(elenco.value("data").isNull() ? t.value("data") : elenco.value("data"));

    dati["cliente_nome"] = campo("rag_soc").isEmpty() ? campo("fornitore") : campo("rag_soc");
    dati["cliente_dettagli"] = unisci({
        campo("indirizzo"),
        localita(campo("cap"), campo("localita"), campo("prov")),
        unisci({conEtichetta("Tel. ", campo("telefono")), conEtichetta("Fax ", campo("fax"))}),
        conEtichetta("C.F/P.I: ", campo("piva_cfis"))
    }, "\n");

    dati["riferimento"] = campo(tipo.campoRiferimento.toLatin1().constData());
    dati["prezzi"] = tipo.prezzi;
    dati["senza_prezzi"] = !tipo.prezzi;

    //Righe articolo
    QVariantList righe;
    for(const QSqlRecord &a : articoli){
        const QString nome = a.value("nome_articolo").toString();
        const QString descrizione = a.value("descrizione").toString();
        aggiungiRiga(righe, {
            {"cod_art", a.value("cod_art").toString()},
            {"articolo", unisci({nome, descrizione == nome ? QString() : descrizione}, "\n")},
            {"unita", a.value("unita").toString()},
            {"quantita", numero(a.value("quantita"))},
            {"prezzo_unit", prezzo(a.value("prezzo_unit"))},
            {"sconto", aNumero(a.value("sconto")) != 0 ? percento(a.value("sconto")) : QString()},
            {"importo", euro(a.value("prezzo_s_iva"))},
            {"iva", percento(a.value("iva"))}});
    }
    dati["righe"] = righe;

    //Riepilogo IVA, totali e scadenze
    dati["ha_iva"] = tipo.prezzi && !articoli.isEmpty();
    dati["riepilogo_iva"] = tipo.prezzi ? riepilogoIva(articoli, t) : QVariantList();

    //Valore di un campo numerico, vuoto se zero
    auto seNonZero = [&](const char *nome, bool inEuro){
        if(aNumero(t.value(nome)) == 0)
            return QString();
        return inEuro ? euro(t.value(nome)) : numero(t.value(nome));
    };

    QVariantList scadenze;
    if(tipo.prezzi){
        dati["spese_trasporto"] = seNonZero("spese_trasporto", true);
        dati["spese_incasso"] = seNonZero("spese_incasso", true);
        dati["doc_imponibile"] = euro(t.value("prezzo_s_iva"));
        dati["doc_iva"] = euro(t.value("iva"));
        dati["doc_totale"] = euro(t.value("totale"));
        for(int i = 1; i <= 3; ++i){
            const QString quando = data(t.value(QString("scadenza_%1").arg(i)));
            if(!quando.isEmpty())
                scadenze << QVariantMap{{"data", quando},
                                        {"importo", euro(t.value(QString("importo_%1").arg(i)))}};
        }
    }
    dati["scadenze"] = scadenze;
    dati["ha_scadenze"] = !scadenze.isEmpty();

    //Pagamento, trasporto e note
    const bool trasporto = !campo("causale_trasporto").isEmpty() || !campo("vettore").isEmpty()
                           || !campo("porto").isEmpty() || !campo("asp_est").isEmpty();
    dati["pagamento"] = unisci({voceDiSerie(campo("tipo_pagamento")), voceDiSerie(campo("note_pagamento"))}, "\n");
    dati["banca"] = campo("banca");
    dati["iban"] = campo("iban");
    if(!tipo.prezzi || trasporto){
        dati["causale_trasporto"] = voceDiSerie(campo("causale_trasporto"));
        dati["aspetto"] = voceDiSerie(campo("asp_est"));
        dati["colli"] = seNonZero("n_colli", false);
        dati["peso_lordo"] = seNonZero("peso_lordo", false);
        dati["peso_netto"] = seNonZero("peso_netto", false);
        dati["vettore"] = campo("vettore");
        dati["porto"] = voceDiSerie(campo("porto"));
        dati["consegna"] = voceDiSerie(campo("cons_trasp"));
        dati["data_ora"] = data(t.value("data_ora"), "dd/MM/yyyy hh:mm");
    }
    dati["annotazioni"] = campo("annotazioni");
    dati["firme"] = !tipo.prezzi || trasporto;

    ModelloHtml::stampa(printer, ModelloHtml::componiDaRisorsa("documento.html", dati));
}

//Imponibili per aliquota delle fatture di un anno, letti in una volta sola
QHash<int,QMap<double,double> > imponibiliDelRegistro(bool acquisti, const QString &anno)
{
    QSqlQuery query = selectQueryExec(QString("SELECT id,COALESCE(iva,0),COALESCE(SUM(prezzo_s_iva),0) FROM ")
                                      +(acquisti ? "fatture_righe_acq_art" : "fatture_righe_vendita_art")
                                      +" WHERE anno_ins=? GROUP BY id,COALESCE(iva,0)", QVariantList() << anno);
    QHash<int,QMap<double,double> > imponibili;
    while(query.next())
        imponibili[query.value(0).toInt()][query.value(1).toDouble()] += query.value(2).toDouble();
    return imponibili;
}

QString nomeAliquota(double aliquota)
{
    if(aliquota < 0)
        return QString::fromUtf8("—");
    return qFuzzyIsNull(aliquota) ? TestiStampe::tr("Esente/n.i.") : percento(aliquota);
}

//Registro IVA di acquisti o vendite: per ogni fattura una riga per aliquota
void stampaRegistroIva(QPrinter *printer, QSqlQuery &query, bool acquisti, const QString &mese,
                       const QString &ivaPrecedente)
{
    QVariantList righe;
    double imponibile = 0, iva = 0;
    QString anno;
    QHash<int,QMap<double,double> > imponibili;
    QMap<double,RigheDocumento::QuotaIva> perAliquota;
    int fatture = 0;
    bool qualcunaDiversa = false;
    //L'anteprima richiama la stampa piu' volte: si riparte sempre dall'inizio
    for(bool presente = query.first(); presente; presente = query.next()){
        const QSqlRecord r = query.record();
        if(anno != r.value("anno_ins").toString()){
            anno = r.value("anno_ins").toString();
            imponibili = imponibiliDelRegistro(acquisti, anno);
        }
        auto valore = [&](const char *nome){ return aNumero(r.value(nome)); };
        const double suoImponibile = valore("prezzo_s_iva"), suaIva = valore("iva");
        //Le spese di trasporto e incasso sono ripartite fra le aliquote della merce
        const RigheDocumento::Totali totali = RigheDocumento::calcolaTotali(
                    imponibili.value(r.value("id").toInt()), valore("sconto_1"), valore("sconto_2"),
                    valore("sconto_3"), valore("spese_trasporto")+valore("spese_incasso"), valore("totale") < 0);
        QList<RigheDocumento::QuotaIva> quote = totali.quote;
        bool diversa = false;
        if(quote.isEmpty()){
            //Fattura senza righe: restano gli importi salvati
            RigheDocumento::QuotaIva sola;
            sola.aliquota = -1;
            sola.imponibile = suoImponibile;
            sola.imposta = suaIva;
            quote << sola;
        }
        else
            diversa = qAbs(totali.imponibile-suoImponibile) > 0.011 || qAbs(totali.iva-suaIva) > 0.011;
        qualcunaDiversa = qualcunaDiversa || diversa;

        const QString sfondo = fatture++ % 2 ? "#f4f6f9" : "#ffffff";
        for(int i = 0; i < quote.size(); ++i){
            const RigheDocumento::QuotaIva &quota = quote.at(i);
            const bool prima = i == 0;
            righe << QVariantMap{
                {"sfondo", sfondo},
                {"data", prima ? data(r.value("data")) : QString()},
                {"data_fattura", prima && acquisti ? data(r.value("data_fattura")) : QString()},
                {"id", prima ? r.value("id").toString() : QString()},
                {"numero_fattura", prima && acquisti ? r.value("numero_fattura").toString() : QString()},
                {"fornitore", prima ? r.value("fornitore").toString() : QString()},
                {"totale", prima ? euro(r.value("totale")) : QString()},
                {"aliquota", nomeAliquota(quota.aliquota) + (diversa ? " *" : "")},
                {"imponibile", euro(quota.imponibile)}, {"iva", euro(quota.imposta)}};
            RigheDocumento::QuotaIva &somma = perAliquota[quota.aliquota];
            somma.imponibile += quota.imponibile;
            somma.imposta += quota.imposta;
        }
        imponibile += suoImponibile;
        iva += suaIva;
    }

    //Riepilogo dalle aliquote piu' alte
    QVariantList aliquote;
    for(auto it = perAliquota.constEnd(); it != perAliquota.constBegin(); ){
        --it;
        aggiungiRiga(aliquote, {{"nome", nomeAliquota(it.key())}, {"imponibile", euro(it.value().imponibile)},
                                {"imposta", euro(it.value().imposta)}});
    }

    const double precedente = aNumero(ivaPrecedente);
    stampaElenco(printer, "registro_iva.html", {
        {"acquisti", acquisti}, {"vendite", !acquisti}, {"periodo", unisci({mese, anno})}, {"righe", righe},
        {"aliquote", aliquote}, {"diverse", qualcunaDiversa}, {"somma", true},
        {"somma_imponibile", euro(imponibile)}, {"somma_iva", euro(iva)},
        {"iva_precedente", euro(precedente)}, {"iva_totale", euro(iva + precedente)}});
}

//Prima riga di una query, come funzione di accesso per colonna
QString colonna(QSqlQuery &query, bool presente, int n)
{
    return presente ? query.value(n).toString() : QString();
}

}

// -------------------------------------------------------------------- documenti

void Stampe::stampa_fatt_vendita_libri(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id)
{
    stampaDocumento(printer, dataset, index, id,
                    {"fatture_vendita_righe", "fatture_righe_vendita_art", "tipo_fattura", tr("Fattura"),
                     "vs_ordine", true});
}

void Stampe::stampa_prev_prod(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id)
{
    stampaDocumento(printer, dataset, index, id,
                    {"prev_righe", "prev_righe_art", "tipo_preventivo", tr("Preventivo"), "vs_ordine", true});
}

void Stampe::stampa_ord_prod(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id)
{
    stampaDocumento(printer, dataset, index, id,
                    {"ordine_righe", "ordine_righe_art", "tipo_ordine", tr("Ordine"), "vs_preventivo", true});
}

void Stampe::stampa_ddt_prod(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id)
{
    stampaDocumento(printer, dataset, index, id,
                    {"ddt_righe", "ddt_righe_art", "tipo_ddt", tr("Documento di trasporto"), "vs_ordine", false});
}

// -------------------------------------------------------------------- elenchi

void Stampe::StampaVoci1(QPrinter *printer, QSqlQueryModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset))
        aggiungiRiga(righe, campi(r, {"id","nome","cognome","indirizzo","telefono","email","cod_fisc","part_iva","fax"}));
    stampaElenco(printer, "clienti.html", {{"righe", righe}});
}

void Stampe::stampaforn(QPrinter *printer, QSqlQueryModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset)){
        auto campo = [&](const char *nome){ return r.value(nome).toString(); };
        QVariantMap riga = campi(r, {"id","ragione_sociale","part_iva","cod_fiscale","telefono","fax"});
        riga["indirizzo"] = unisci({campo("indirizzo"), localita(campo("cap"), campo("localita"), campo("prov"))}, "\n");
        riga["email"] = unisci({campo("email"), campo("sito")}, "\n");
        aggiungiRiga(righe, riga);
    }
    stampaElenco(printer, "fornitori.html", {{"righe", righe}});
}

void Stampe::stampafattacq(QPrinter *printer, QSqlQueryModel *dataset)
{
    stampaElencoDocumenti(printer, dataset, tr("Elenco Fatture d'acquisto"), tr("Fornitore"));
}

void Stampe::stampa_fattura(QPrinter *printer, QSqlRelationalTableModel *dataset)
{
    stampaElencoDocumenti(printer, dataset, tr("Elenco Fatture di vendita"), tr("Fornitore o cliente"));
}

void Stampe::stampa_preventivi(QPrinter *printer, QSqlRelationalTableModel *dataset)
{
    stampaElencoDocumenti(printer, dataset, tr("Elenco preventivi"), tr("Fornitore o cliente"));
}

void Stampe::stampa_ordini(QPrinter *printer, QSqlRelationalTableModel *dataset)
{
    stampaElencoDocumenti(printer, dataset, tr("Elenco ordini"), tr("Fornitore o cliente"));
}

void Stampe::stampa_ddt(QPrinter *printer, QSqlRelationalTableModel *dataset)
{
    stampaElencoDocumenti(printer, dataset, tr("Elenco ddt"), tr("Fornitore o cliente"));
}

void Stampe::esporta_scarico(QPrinter *printer, QSqlRelationalTableModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset)){
        QVariantMap riga = campi(r, {"cod_articolo","codbarre","nome_articolo","descrizione"});
        riga["prezzo_unitario"] = prezzo(r.value("prezzo_unitario"));
        riga["iva"] = percento(r.value("iva"));
        riga["totale"] = euro(r.value("totale"));
        aggiungiRiga(righe, riga);
    }
    stampaElenco(printer, "scarico_mag.html", {{"righe", righe}});
}

void Stampe::stampa_lista_scadenze(QPrinter *printer, QSqlRelationalTableModel *model)
{
    QVariantList righe;
    double somma = 0;
    for(const QSqlRecord &r : righeModello(model)){
        QVariantMap riga = campi(r, {"id","cliente","tipo_doc","num_doc","pag_fatt","flag_sc"});
        riga["tipo_doc"] = Tipi::nome(r.value("tipo_doc").toString());
        riga["pag_fatt"] = voceDiSerie(r.value("pag_fatt").toString());
        riga["scadenza"] = data(r.value("data_scadenza"));
        riga["importo"] = euro(r.value("importo"));
        aggiungiRiga(righe, riga);
        somma += aNumero(r.value("importo"));
    }
    stampaElenco(printer, "scadenze.html", {{"righe", righe}, {"somma", euro(somma)}});
}

void Stampe::stampa_lista_email(QPrinter *printer, QSqlRelationalTableModel *model)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(model)){
        QVariantMap riga = campi(r, {"id","nome_file","forn_cl"});
        riga["data"] = data(r.value("data"), "dd/MM/yyyy hh:mm:ss");
        aggiungiRiga(righe, riga);
    }
    stampaElenco(printer, "email.html", {{"righe", righe}});
}

void Stampe::stampa_articoli(QPrinter *printer, QSqlQueryModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset)){
        QVariantMap riga = campi(r, {"cod_articolo","codbarre","nome_articolo","descrizione","unita","categoria"});
        riga["prezzo_unitario"] = prezzo(r.value("prezzo_unitario"));
        riga["prezzo_c_iva"] = euro(r.value("prezzo_c_iva"));
        riga["iva"] = percento(r.value("iva"));
        riga["quantita"] = numero(r.value("quantita"));
        riga["sconto"] = percento(r.value("sconto"));
        riga["totale"] = euro(r.value("totale"));
        aggiungiRiga(righe, riga);
    }
    stampaElenco(printer, "articoli.html", {{"righe", righe}});
}

void Stampe::stampa_banche(QPrinter *printer, QSqlQueryModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset))
        aggiungiRiga(righe, campi(r, {"id","nome_banca","iban","indirizzo","cap","comune"}));
    stampaElenco(printer, "banche.html", {{"righe", righe}});
}

void Stampe::stampa_carico(QPrinter *printer, QSqlQueryModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset)){
        QVariantMap riga = campi(r, {"cod_articolo","codbarre","nome_articolo","descrizione"});
        riga["prezzo_unitario"] = prezzo(r.value("prezzo_unitario"));
        riga["iva"] = percento(r.value("iva"));
        riga["totale"] = euro(r.value("totale"));
        aggiungiRiga(righe, riga);
    }
    stampaElenco(printer, "carico_mag.html", {{"righe", righe}});
}

void Stampe::stampa_agenti(QPrinter *printer, QSqlQueryModel *dataset)
{
    QVariantList righe;
    for(const QSqlRecord &r : righeModello(dataset)){
        auto campo = [&](const char *nome){ return r.value(nome).toString(); };
        QVariantMap riga = campi(r, {"id","nome","cognome","telefono","email","note"});
        riga["indirizzo"] = unisci({campo("indirizzo"), localita(campo("cap"), campo("localita"), campo("prov"))}, "\n");
        riga["provvigione"] = percento(r.value("provvigione"));
        aggiungiRiga(righe, riga);
    }
    stampaElenco(printer, "agenti.html", {{"righe", righe}});
}

// -------------------------------------------------------------------- distinta e riepilogo

void Stampe::stampa_distinta(QPrinter *printer, QSqlRelationalTableModel *model, const QModelIndexList &index,
                             int cli_forn)
{
    QVariantList righe;
    double somma = 0;
    for(const QSqlRecord &r : righeSelezionate(model, index)){
        QString destinatario;
        const bool cliente = cli_forn == 0;
        QSqlQuery chi = selectQueryExec(cliente ? "select * from clienti where id = ?"
                                                : "select * from fornitori where id = ?",
            QVariantList() << r.value(cliente ? "idcliente" : "idfornitore"));
        const bool trovato = chi.next();
        auto d = [&](int n){ return colonna(chi, trovato, n); };
        if(cliente)
            destinatario = unisci({unisci({d(1), d(2)}), d(3), conEtichetta("P.IVA: ", d(7)),
                                   conEtichetta("C.FISC: ", d(6))}, "\n");
        else
            destinatario = unisci({d(1), unisci({d(4), localita(d(5), d(6), d(7))}),
                                   conEtichetta("P.IVA: ", d(2)), conEtichetta("C.FISC: ", d(3))}, "\n");

        QSqlQuery banca = selectQueryExec("select * from banca where nome_banca = ?",
                                          QVariantList() << r.value("banca"));
        const bool haBanca = banca.next();
        const QString domiciliata = unisci({r.value("banca").toString(),
            unisci({colonna(banca, haBanca, 4), colonna(banca, haBanca, 3), colonna(banca, haBanca, 5)}),
            conEtichetta("IBAN: ", r.value("iban").toString())}, "\n");

        QSqlQuery fattura = selectQueryExec("select data from fattura_vendita where anno_ins = ? and id = ?",
                                            QVariantList() << r.value("doc_anno") << r.value("num_doc"));
        QString causale = unisci({Tipi::nome(r.value("tipo_doc").toString()), r.value("num_doc").toString()});
        if(fattura.next())
            causale += tr(" del ") + data(fattura.value(0));

        aggiungiRiga(righe, {{"destinatario", destinatario}, {"domiciliata", domiciliata}, {"causale", causale},
                             {"scadenza", data(r.value("data_scadenza"))}, {"importo", euro(r.value("importo"))}});
        somma += aNumero(r.value("importo"));
    }

    stampaElenco(printer, "distinta_riba.html", {
        {"data_emissione", QDate::currentDate().toString("dd/MM/yyyy")}, {"righe", righe}, {"somma", euro(somma)}});
}

void Stampe::stampa_riep_agenti(QPrinter *printer, const QList<Provvigioni::Voce> &voci, const QString &periodo)
{
    ModelloHtml::stampa(printer, html_riep_agenti(voci, periodo), QPageLayout::Landscape);
}

QString Stampe::html_riep_agenti(const QList<Provvigioni::Voce> &voci, const QString &periodo)
{
    QVariantList agenti;
    int idAgente = 0;
    const QList<Provvigioni::Riepilogo> riepiloghi = Provvigioni::per_agente(voci);
    for(const Provvigioni::Riepilogo &r : riepiloghi){
        QVariantList righe;
        for(const Provvigioni::Voce &v : voci){
            if(v.agente.compare(r.agente, Qt::CaseInsensitive) != 0)
                continue;
            idAgente = v.idAgente;
            const QString tipo = v.conDocumento ? Tipi::nome(v.tipo) : tr("Fattura eliminata");
            aggiungiRiga(righe, {{"documento", tipo+" "+QString::number(v.numero)+"/"+QString::number(v.anno)},
                                 {"data", data(v.data)}, {"cliente", v.cliente},
                                 {"merce", v.conDocumento ? euro(v.merce) : QString()},
                                 {"percentuale", percento(v.percentuale)}, {"importo", euro(v.importo)},
                                 {"stato", v.pagata ? tr("Pagata") : tr("Da pagare")}});
        }
        agenti << QVariantMap{{"agente", r.agente}, {"righe", righe}, {"pagate", euro(r.pagate)},
                              {"da_pagare", euro(r.daPagare)}, {"totale", euro(r.totale)}};
    }

    const Provvigioni::Riepilogo somme = Provvigioni::totali(voci);
    QVariantMap dati = datiAzienda();
    dati["data_emissione"] = QDate::currentDate().toString("dd/MM/yyyy");
    dati["periodo"] = periodo;
    dati["agenti"] = agenti;
    dati["somma"] = euro(somme.totale);
    dati["somma_pagate"] = euro(somme.pagate);
    dati["somma_da_pagare"] = euro(somme.daPagare);

    //Con un solo agente il riepilogo e' indirizzato a lui
    if(riepiloghi.size() == 1){
        QSqlQuery agente = selectQueryExec("select * from lista_agenti where id = ?", QVariantList() << idAgente);
        const bool trovato = agente.next();
        auto d = [&](int n){ return colonna(agente, trovato, n); };
        dati["destinatario"] = unisci({unisci({d(1), d(2)}), d(3), localita(d(5), d(4), d(6)),
                                       conEtichetta("Tel. ", d(7))}, "\n");
    }
    return ModelloHtml::componiDaRisorsa("riepilogo_agenti.html", dati);
}

// -------------------------------------------------------------------- statistiche

void Stampe::stampa_statistiche(QPrinter *printer, const Statistiche::Dati &dati)
{
    ModelloHtml::stampa(printer, html_statistiche(dati));
}

QString Stampe::html_statistiche(const Statistiche::Dati &dati)
{
    const int primi = 15;
    auto nomeMese = [](int mese){
        const QString nome = Defines::localeDeiNomi().standaloneMonthName(mese);
        return nome.left(1).toUpper()+nome.mid(1);
    };

    QVariantList mesi;
    Statistiche::Mese somma;
    auto rigaMese = [&](const QString &nome, const Statistiche::Mese &m){
        aggiungiRiga(mesi, {{"nome", nome}, {"vendite", euro(m.vendite)},
                            {"vendite_precedenti", euro(m.venditePrecedenti)}, {"acquisti", euro(m.acquisti)},
                            {"differenza", euro(m.vendite - m.acquisti)}});
    };
    for(int m = 0; m < 12; ++m){
        rigaMese(nomeMese(m+1), dati.mesi.at(m));
        somma.vendite += dati.mesi.at(m).vendite;
        somma.venditePrecedenti += dati.mesi.at(m).venditePrecedenti;
        somma.acquisti += dati.mesi.at(m).acquisti;
    }
    rigaMese(tr("Totale anno"), somma);

    QVariantList clienti, articoli, documenti, agenti;
    for(const Statistiche::Voce &v : dati.clienti.mid(0, primi))
        aggiungiRiga(clienti, {{"nome", v.nome}, {"documenti", v.documenti}, {"importo", euro(v.importo)}});
    for(const Statistiche::Voce &v : dati.articoli.mid(0, primi))
        aggiungiRiga(articoli, {{"codice", v.codice}, {"nome", v.nome}, {"quantita", numero(v.quantita)},
                                {"importo", euro(v.importo)}});
    auto quanti = [](const Statistiche::Quantita &q){
        return QString::number(q.numero)+" - "+euro(q.valore);
    };
    for(const Statistiche::Trasformazioni &t : dati.documenti)
        aggiungiRiga(documenti, {{"nome", t.nome}, {"totale", quanti(t.totale)}, {"conclusi", quanti(t.conclusi)},
                                 {"in_corso", quanti(t.inCorso)}, {"aperti", quanti(t.aperti)}});
    for(const Provvigioni::Riepilogo &r : dati.agenti)
        aggiungiRiga(agenti, {{"nome", r.agente}, {"documenti", r.documenti}, {"merce", euro(r.merce)},
                              {"provvigioni", euro(r.totale)}, {"pagate", euro(r.pagate)},
                              {"da_pagare", euro(r.daPagare)}});

    QVariantMap completi = datiAzienda();
    completi["anno"] = dati.anno;
    completi["precedente"] = dati.anno-1;
    completi["periodo"] = dati.mese ? nomeMese(dati.mese) : tr("Tutto l'anno");
    completi["importi"] = dati.conIva ? tr("con IVA") : tr("senza IVA");
    completi["primi"] = primi;
    completi["mesi"] = mesi;
    completi["clienti"] = clienti;
    completi["articoli"] = articoli;
    completi["documenti"] = documenti;
    completi["agenti"] = agenti;
    return ModelloHtml::componiDaRisorsa("statistiche.html", completi);
}

// -------------------------------------------------------------------- registro IVA

void Stampe::stampa_lista_iva_acq(QPrinter *printer, QSqlQuery query, const QString &mese, const QString &iva_cr)
{
    stampaRegistroIva(printer, query, true, mese, iva_cr);
}

void Stampe::stampa_lista_iva_vnd(QPrinter *printer, QSqlQuery query, const QString &mese, const QString &iva_cr)
{
    stampaRegistroIva(printer, query, false, mese, iva_cr);
}

// -------------------------------------------------------------------- etichette

QString Stampe::html_etichette(const Etichetta &etichetta, int copie, QString *errore)
{
    QVariantMap dati{{"nome", etichetta.nome}, {"prezzo", etichetta.prezzo}};
    if(!etichetta.codiceBarre.isEmpty()){
        EAN13 codice;
        const QImage immagine = codice.immagine(etichetta.codiceBarre);
        if(immagine.isNull()){
            if(errore)
                *errore = tr("Il codice a barre non e' valido: servono 12 cifre, o 13 con la cifra di controllo corretta");
            return QString();
        }
        dati["barre"] = ModelloHtml::immagine(immagine);
        dati["numero"] = codice.numero();
    }
    if(!etichetta.testoQr.isEmpty()){
        const QImage qr = CodiceQr::immagine(etichetta.testoQr, 4);
        if(!qr.isNull())
            dati["qr"] = ModelloHtml::immagine(qr);
    }
    if(!dati.contains("barre") && !dati.contains("qr")){
        if(errore)
            *errore = tr("Scegli un codice da stampare e controlla che l'articolo lo abbia");
        return QString();
    }

    //Quattro etichette per riga; le celle che avanzano restano vuote
    const int colonne = 4;
    QVariantList file;
    for(int fatte = 0; fatte < copie; ){
        QVariantList riga;
        for(int i = 0; i < colonne; ++i, ++fatte)
            riga << (fatte < copie ? dati : QVariantMap());
        file << QVariantMap{{"etichette", riga}};
    }
    return ModelloHtml::componiDaRisorsa("etichette.html", {{"file", file}});
}

// -------------------------------------------------------------------- codice fiscale

void Stampe::print_codice(QPrinter *printer, const QString &cognome, const QString &nome, bool maschio,
                          bool femmina, const QString &com_st, const QString &pr_st, const QString &codice,
                          const QDate &date)
{
    ModelloHtml::stampa(printer, ModelloHtml::componiDaRisorsa("codice_fiscale.html", {
        {"codice", codice}, {"cognome", cognome}, {"nome", nome},
        {"sesso", maschio ? "M" : (femmina ? "F" : "")}, {"comune", com_st}, {"provincia", pr_st},
        {"data_nascita", date.toString("dd/MM/yyyy")}}));
}
