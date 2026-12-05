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
#include "documenti.h"
#include "accesso.h"
#include "numeri_riservati.h"
#include "databasesql.h"
#include "queryexception.h"
#include "tipi_documento.h"

#include <QCoreApplication>
#include <QDate>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlRecord>

namespace {

Documenti::Famiglia crea(const QString &testata, const QString &dettaglio, const QString &articoli,
                         const QString &colonnaTipo, const QString &colonnaRiferimento, bool evaso,
                         RigheDocumento::Movimento movimento)
{
    Documenti::Famiglia famiglia;
    famiglia.testata = testata;
    famiglia.dettaglio = dettaglio;
    famiglia.articoli = articoli;
    famiglia.colonnaTipo = colonnaTipo;
    famiglia.colonnaRiferimento = colonnaRiferimento;
    famiglia.evaso = evaso;
    famiglia.movimento = movimento;
    return famiglia;
}

//I valori di una riga letta, per le sole colonne presenti nella tabella di destinazione
QVariantMap comuni(const QSqlRecord &origine, const QString &tabella)
{
    const QSqlRecord destinazione = QSqlDatabase::database().record(tabella);
    QVariantMap valori;
    for(int i = 0; i < destinazione.count(); ++i)
        if(origine.contains(destinazione.fieldName(i)))
            valori[destinazione.fieldName(i)] = origine.value(destinazione.fieldName(i));
    return valori;
}

QString documento_occupato()
{
    return QCoreApplication::translate("Documenti",
           "Il documento e' aperto su un'altra postazione: riprovare quando sara' chiuso");
}

//INSERT con le colonne indicate per nome
void inserisci(const QString &tabella, const QVariantMap &valori)
{
    QStringList colonne, segnaposto;
    QVariantMap legati;
    for(auto it = valori.constBegin(); it != valori.constEnd(); ++it){
        colonne << it.key();
        segnaposto << ":"+it.key();
        legati[":"+it.key()] = it.value();
    }
    DatabaseSql::insertQuery("INSERT INTO "+tabella+" ("+colonne.join(',')+") VALUES ("
                             +segnaposto.join(',')+")", tabella, legati);
}

}

const Documenti::Famiglia &Documenti::fatture_vendita()
{
    static const Famiglia f = crea("fattura_vendita", "fatture_vendita_righe", "fatture_righe_vendita_art",
                                   "tipo_fattura", "vs_ordine", false, RigheDocumento::Scarico);
    return f;
}

const Documenti::Famiglia &Documenti::fatture_acquisto()
{
    static const Famiglia f = crea("fatture_acq", "fatture_acq_righe", "fatture_righe_acq_art",
                                   "tipo_fattura", QString(), false, RigheDocumento::Carico);
    return f;
}

const Documenti::Famiglia &Documenti::ddt()
{
    static const Famiglia f = crea("ddt", "ddt_righe", "ddt_righe_art",
                                   "tipo_ddt", "vs_ordine", true, RigheDocumento::Scarico);
    return f;
}

const Documenti::Famiglia &Documenti::ordini()
{
    static const Famiglia f = crea("ordine", "ordine_righe", "ordine_righe_art",
                                   "tipo_ordine", "vs_preventivo", true, RigheDocumento::NessunMovimento);
    return f;
}

const Documenti::Famiglia &Documenti::preventivi()
{
    static const Famiglia f = crea("preventivi", "prev_righe", "prev_righe_art",
                                   "tipo_preventivo", "vs_ordine", true, RigheDocumento::NessunMovimento);
    return f;
}

RigheDocumento::Movimento Documenti::movimento(const Famiglia &famiglia, const QString &tipo)
{
    return tipo == Tipi::Proforma ? RigheDocumento::NessunMovimento : famiglia.movimento;
}

RigheDocumento::Documento Documenti::righe(const Famiglia &famiglia, int numero, int anno, const QString &tipo)
{
    RigheDocumento::Documento documento;
    documento.tabella = famiglia.articoli;
    documento.id = numero;
    documento.anno = anno;
    documento.movimento = movimento(famiglia, tipo);
    documento.notaDiCredito = tipo == Tipi::NotaDiCredito;
    return documento;
}

int Documenti::esercizio()
{
    const int anno = DatabaseSql::getConfigurazioneSql("Esercizioconfigurazione").toInt();
    return anno > 0 ? anno : QDate::currentDate().year();
}

int Documenti::prossimo_numero(const Famiglia &famiglia, int anno)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select coalesce(max(id),0)+1 from "+famiglia.testata
                                                   +" where anno_ins=?", QVariantList() << anno);
    return query.next() ? qMax(1, query.value(0).toInt()) : 1;
}

QString Documenti::blocco(const Famiglia &famiglia, int numero, int anno)
{
    return NumeriRiservati::blocco(famiglia.testata, anno, numero);
}

void Documenti::togli_sospeso(const Famiglia &famiglia, int numero, int anno)
{
    NumeriRiservati::togli(famiglia.testata, anno, numero);
}

void Documenti::segna_sospeso(const Famiglia &famiglia, int numero, int anno)
{
    NumeriRiservati::segna(famiglia.testata, anno, numero);
}

int Documenti::riserva_numero(const Famiglia &famiglia, int anno)
{
    return NumeriRiservati::riserva(famiglia.testata, anno, [&](int numero){
        return esiste(famiglia.testata, numero, anno) || esiste(famiglia.dettaglio, numero, anno);
    }, [&](){ return prossimo_numero(famiglia, anno); });
}

bool Documenti::esiste(const QString &tabella, int numero, int anno)
{
    return DatabaseSql::selectQueryExec("SELECT id FROM "+tabella+" WHERE id=? AND anno_ins=?",
                                        QVariantList() << numero << anno).next();
}

void Documenti::scrivi(const QString &tabella, QVariantMap valori, int numero, int anno, bool nuova)
{
    if(nuova){
        valori["id"] = numero;
        valori["anno_ins"] = anno;
        inserisci(tabella, valori);
        return;
    }
    QStringList assegnazioni;
    QVariantMap legati;
    for(auto it = valori.constBegin(); it != valori.constEnd(); ++it){
        assegnazioni << it.key()+"=:"+it.key();
        legati[":"+it.key()] = it.value();
    }
    legati[":numero_documento"] = numero;
    legati[":anno_documento"] = anno;
    DatabaseSql::updateQuery("UPDATE "+tabella+" SET "+assegnazioni.join(',')
                             +" WHERE id=:numero_documento AND anno_ins=:anno_documento", tabella, legati);
}

QString Documenti::evaso(const Famiglia &famiglia, int numero, int anno)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT evaso FROM "+famiglia.testata
                                                   +" WHERE id=? AND anno_ins=?", QVariantList() << numero << anno);
    return query.next() ? query.value(0).toString() : QString();
}

void Documenti::elimina(const Famiglia &famiglia, int numero, int anno, QStringList *avvisi)
{
    const QVariantList chiave = QVariantList() << numero << anno;
    const DatabaseSql::Blocco riservato(blocco(famiglia, numero, anno));
    if(!riservato.preso())
        throw InvalidQuery(documento_occupato().toUtf8().constData());
    DatabaseSql::Transazione transazione;

    QSqlQuery tipo = DatabaseSql::selectQueryExec("SELECT "+famiglia.colonnaTipo+" FROM "+famiglia.testata
                                                  +" WHERE id=? AND anno_ins=?", chiave);
    const bool presente = tipo.next();
    const RigheDocumento::Documento eliminato = righe(famiglia, numero, anno,
                                                      presente ? tipo.value(0).toString() : QString());
    auto controlla = [](bool riuscito){
        if(!riuscito)
            throw InvalidQuery(QCoreApplication::translate("Documenti", "Il magazzino non si e' potuto aggiornare")
                               .toUtf8().constData());
    };

    //I documenti da cui questo era nato
    const bool vendita = famiglia.testata == fatture_vendita().testata;
    if(vendita || famiglia.testata == ordini().testata){
        const QString tipi = vendita ? QString("'%1','%2','%3','%4','%5'").arg(Tipi::FatturaImmediata,
                                           Tipi::FatturaAccompagnatoria, Tipi::Proforma, Tipi::NotaDiCredito,
                                           Tipi::Scontrino)
                                     : QString("'%1'").arg(Tipi::Ordine);
        for(const Famiglia &origine : {ddt(), ordini(), preventivi()}){
            QSqlQuery query = DatabaseSql::selectQueryExec("SELECT id,anno_ins FROM "+origine.testata
                                  +" WHERE evaso IN ("+tipi+") AND evaso_id=? AND evaso_anno=?", chiave);
            while(query.next()){
                const int id = query.value(0).toInt(), annoOrigine = query.value(1).toInt();
                //La consegna c'e' stata con il DDT: la merce torna a risultare uscita con lui
                const RigheDocumento::Documento nato = righe(origine, id, annoOrigine, QString());
                if(nato.movimento != RigheDocumento::NessunMovimento)
                    controlla(RigheDocumento::passaMovimenti(eliminato, nato, avvisi));
                DatabaseSql::updateQuery("UPDATE "+origine.testata+" SET evaso='',evaso_id=NULL,evaso_anno=NULL "
                                         "WHERE id=? AND anno_ins=?", origine.testata,
                                         QVariantList() << id << annoOrigine);
            }
        }
    }
    controlla(RigheDocumento::restituisci(eliminato, avvisi));

    if(vendita){
        if(presente)
            DatabaseSql::eliminaQuery("DELETE FROM scadenze WHERE num_doc=? AND doc_anno=? AND tipo_doc=? "
                                      "AND flag_sc='N'", "scadenze",
                                      QVariantList(chiave) << tipo.value(0));
        DatabaseSql::eliminaQuery("DELETE FROM lista_riep_agenti WHERE id_fattura=? AND anno_ins=? "
                                  "AND flag_agenti='N'", "lista_riep_agenti", chiave);
        DatabaseSql::eliminaQuery("DELETE FROM allegati_fattura WHERE id=? AND anno_ins=?",
                                  "allegati_fattura", chiave);
        //Il numero potra' essere riusato: le scelte della fattura elettronica non devono passare al nuovo
        DatabaseSql::eliminaQuery("DELETE FROM fatt_elettronica_dati WHERE id=? AND anno_ins=?",
                                  "fatt_elettronica_dati", chiave);
    }

    for(const QString &tabella : {famiglia.testata, famiglia.articoli, famiglia.dettaglio})
        DatabaseSql::eliminaQuery("DELETE FROM "+tabella+" WHERE id=? AND anno_ins=?", tabella, chiave);

    transazione.conferma();
}

int Documenti::copia(const Famiglia &da, int numero, int anno, const Famiglia &a, const QString &tipo,
                     const QString &riferimento, QStringList *avvisi, const QVariantMap &aggiunte)
{
    const QVariantList chiave = QVariantList() << numero << anno;
    auto leggi = [&](const QString &tabella){
        return DatabaseSql::selectQueryExec("SELECT * FROM "+tabella+" WHERE id=? AND anno_ins=?", chiave);
    };

    const QString sezione = a.testata == preventivi().testata ? "preventivi" : a.testata == ordini().testata ? "ordini"
                          : a.testata == ddt().testata ? "ddt" : a.testata == fatture_vendita().testata ? "fatture"
                          : "acquisti";
    if(!Accesso::puo("modifica."+sezione))
        throw InvalidQuery(QCoreApplication::translate("Documenti",
                           "Il tuo utente non può inserire il documento che nascerebbe dalla trasformazione")
                           .toUtf8().constData());

    //Nessun'altra postazione deve modificare o trasformare l'originale nel frattempo
    const DatabaseSql::Blocco riservato(blocco(da, numero, anno));
    if(!riservato.preso())
        throw InvalidQuery(documento_occupato().toUtf8().constData());
    if(da.evaso && !evaso(da, numero, anno).isEmpty())
        throw InvalidQuery(QCoreApplication::translate("Documenti", "Il documento e' gia' stato trasformato")
                           .toUtf8().constData());

    const int annoNuovo = esercizio();
    const int nuovo = riserva_numero(a, annoNuovo);
    //Si libera dopo la transazione; se non riesce, il numero resta in sospeso e verra' ripreso
    struct Rilascio {
        const QString nome;
        ~Rilascio() { DatabaseSql::sblocca(nome); }
    } const rilascio{blocco(a, nuovo, annoNuovo)};

    DatabaseSql::Transazione transazione;
    QSqlQuery testata = leggi(da.testata);
    QSqlQuery dettaglio = leggi(da.dettaglio);
    QSqlQuery articoli = leggi(da.articoli);
    if(!testata.next() || !dettaglio.next() || !articoli.next())
        throw InvalidQuery(QCoreApplication::translate("Documenti",
                           "Il documento da trasformare non e' completo: mancano i dati o gli articoli")
                           .toUtf8().constData());

    QVariantMap valori = comuni(dettaglio.record(), a.dettaglio);
    if(!a.colonnaRiferimento.isEmpty())
        valori[a.colonnaRiferimento] = riferimento;
    for(auto it = aggiunte.constBegin(); it != aggiunte.constEnd(); ++it)
        valori[it.key()] = it.value();
    valori.remove("anno_ins");
    scrivi(a.dettaglio, valori, nuovo, annoNuovo, true);

    valori = comuni(testata.record(), a.testata);
    valori[a.colonnaTipo] = tipo;
    if(a.evaso)
        valori["evaso"] = "";
    else
        valori.remove("evaso");
    for(const char *colonna : {"anno_ins", "evaso_id", "evaso_anno"})
        valori.remove(colonna);
    scrivi(a.testata, valori, nuovo, annoNuovo, true);

    do{
        valori = comuni(articoli.record(), a.articoli);
        valori["id"] = nuovo;
        valori["anno_ins"] = annoNuovo;
        inserisci(a.articoli, valori);
    }while(articoli.next());

    //I movimenti gia' fatti passano al nuovo documento, per non contarli due volte
    DatabaseSql::updateQuery("UPDATE "+da.articoli+" SET qta_magazzino=0 WHERE id=? AND anno_ins=?",
                             da.articoli, chiave);
    if(!RigheDocumento::scaricaResiduo(righe(a, nuovo, annoNuovo, tipo), avvisi))
        throw InvalidQuery(QCoreApplication::translate("Documenti", "Il magazzino non si e' potuto aggiornare")
                           .toUtf8().constData());

    if(da.evaso)
        DatabaseSql::updateQuery("UPDATE "+da.testata+" SET evaso=?,evaso_id=?,evaso_anno=? "
                                 "WHERE id=? AND anno_ins=?", da.testata,
                                 QVariantList() << tipo << nuovo << annoNuovo << numero << anno);

    togli_sospeso(a, nuovo, annoNuovo);
    transazione.conferma();
    return nuovo;
}
