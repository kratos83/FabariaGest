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
#include <cmath>
#include "righe_documento.h"
#include "databasesql.h"
#include "queryexception.h"
#include "defines.h"
#include "settingsmanager.h"

#include <QApplication>
#include <QMessageBox>
#include <QProgressDialog>
#include <QSqlTableModel>

using namespace Defines;
using QXlsx::Cell;
using QXlsx::Document;

namespace {

//Da' accesso ai valori originali conservati dal modello
struct AccessoModello : QSqlTableModel {
    using QSqlTableModel::primaryValues;
};

QString tr(const char *testo)
{
    return qApp->translate("RigheDocumento", testo);
}

//Testi da tradurre, nel contesto "RigheDocumento"
struct TestiRighe
{
    Q_DECLARE_TR_FUNCTIONS(RigheDocumento)
};

QVariant valoreData(const QDate &data)
{
    return data.isValid() ? QVariant(data.toString("yyyy-MM-dd")) : QVariant(QVariant::String);
}

//Quantita' e importi di cui deve variare il magazzino
struct Variazione {
    double quantita = 0, prezzoSIva = 0, prezzoCIva = 0, totale = 0;

    bool nulla() const
    {
        return qFuzzyIsNull(quantita) && qFuzzyIsNull(prezzoSIva)
            && qFuzzyIsNull(prezzoCIva) && qFuzzyIsNull(totale);
    }
};

//Quantita' e importi di una riga, per la sola parte che ha mosso il magazzino
Variazione effetto(const RigheDocumento::Riga &riga)
{
    Variazione v;
    if(qFuzzyIsNull(riga.qtaMagazzino))
        return v;
    const double parte = qFuzzyIsNull(riga.quantita) ? 1 : riga.qtaMagazzino/riga.quantita;
    v.quantita = riga.qtaMagazzino;
    v.prezzoSIva = riga.prezzoSIva*parte;
    v.prezzoCIva = riga.prezzoCIva*parte;
    v.totale = riga.totale*parte;
    return v;
}

Variazione variazione(const RigheDocumento::Riga &nuova, const RigheDocumento::Riga &vecchia, int segno)
{
    const Variazione dopo = effetto(nuova), prima = effetto(vecchia);
    Variazione v;
    v.quantita = segno*(dopo.quantita - prima.quantita);
    v.prezzoSIva = segno*(dopo.prezzoSIva - prima.prezzoSIva);
    v.prezzoCIva = segno*(dopo.prezzoCIva - prima.prezzoCIva);
    v.totale = segno*(dopo.totale - prima.totale);
    return v;
}

//Legge quantita' e importi di un articolo da una tabella di magazzino. Dentro una transazione
//le righe lette restano riservate fino alla conferma, cosi' due postazioni non si sovrascrivono
bool leggiGiacenza(const QString &tabella, const QString &codice, Variazione *giacenza)
{
    //Il codice e' testo in tutte le tabelle: il confronto usa l'indice e riserva solo questa riga
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT quantita,prezzo_s_iva,prezzo_c_iva,totale FROM "+tabella+
                      " WHERE cod_articolo = ? FOR UPDATE", QVariantList() << codice);
    if(!query.next())
        return false;
    giacenza->quantita = query.value(0).toDouble();
    giacenza->prezzoSIva = query.value(1).toDouble();
    giacenza->prezzoCIva = query.value(2).toDouble();
    giacenza->totale = query.value(3).toDouble();
    return true;
}

bool esegui(const QString &sql, const QString &tabella, const QVariantList &valori,
            const QString &operazione, const QString &codice, QStringList *avvisi)
{
    QString errore;
    if(DatabaseSql::eseguiQuery(sql, tabella, valori, &errore))
        return true;
    const QString messaggio = TestiRighe::tr("%1 (articolo %2): %3").arg(operazione, codice, errore);
    LOG_FILE(messaggio, LOG_ERROR_ALL, QIODevice::Append);
    avvisi->append(messaggio);
    return false;
}

//La colonna addMagazzino non esiste in tutte le installazioni di scarico_mag
bool haColonnaMagazzino(const QString &tabella)
{
    return QSqlDatabase::database().record(tabella).contains("addMagazzino");
}

//Aggiorna la giacenza; i campi descrittivi vuoti non cancellano quelli esistenti
bool aggiornaGiacenza(const QString &tabella, const RigheDocumento::Riga &r,
                      const Variazione &g, QStringList *avvisi)
{
    const bool conMagazzino = haColonnaMagazzino(tabella);
    const QString sql = ("UPDATE "+tabella+" SET "
                  "codbarre=COALESCE(NULLIF(?,''),codbarre),"
                  "nome_articolo=COALESCE(NULLIF(?,''),nome_articolo),"
                  "descrizione=COALESCE(NULLIF(?,''),descrizione),"
                  "unita=COALESCE(NULLIF(?,''),unita),"
                  "prezzo_unitario=?,prezzo_s_iva=?,prezzo_c_iva=?,iva=?,quantita=?,sconto=?,totale=?,"
                  "anno_ins=?,"
                  "codice_listino=COALESCE(NULLIF(?,''),codice_listino),"
                  "categoria=COALESCE(NULLIF(?,''),categoria),"
                  "data_insert=?,numero_lotto=?,data_lotto=?"
                  +QString(conMagazzino ? ",addMagazzino=?" : "")+
                  " WHERE cod_articolo = ?");
    QVariantList valori;
    valori << r.codBarre << r.nome << r.descrizione << r.unita << r.prezzoUnit << g.prezzoSIva
           << g.prezzoCIva << r.iva << g.quantita << r.sconto << g.totale << QDate::currentDate().year()
           << r.listino << r.categoria << valoreData(QDate::currentDate()) << r.numeroLotto
           << valoreData(r.dataLotto);
    if(conMagazzino)
        valori << r.magazzino;
    valori << r.codArt;
    return esegui(sql, tabella, valori, TestiRighe::tr("Aggiornamento di %1 non riuscito").arg(tabella), r.codArt, avvisi);
}

bool inserisciGiacenza(const QString &tabella, const RigheDocumento::Riga &r,
                       const Variazione &g, QStringList *avvisi)
{
    const bool conMagazzino = haColonnaMagazzino(tabella);
    const QString sql = ("INSERT INTO "+tabella+"(cod_articolo,codbarre,nome_articolo,descrizione,unita,"
                  "prezzo_unitario,prezzo_s_iva,prezzo_c_iva,iva,quantita,sconto,totale,anno_ins,"
                  "codice_listino,categoria,data_insert,numero_lotto,data_lotto"
                  +QString(conMagazzino ? ",addMagazzino) VALUES(?," : ") VALUES(")+
                  "?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
    QVariantList valori;
    valori << r.codArt << r.codBarre << r.nome << r.descrizione << r.unita << r.prezzoUnit
           << g.prezzoSIva << g.prezzoCIva << r.iva << g.quantita << r.sconto << g.totale
           << QDate::currentDate().year() << r.listino << r.categoria
           << valoreData(QDate::currentDate()) << r.numeroLotto << valoreData(r.dataLotto);
    if(conMagazzino)
        valori << r.magazzino;
    return esegui(sql, tabella, valori, TestiRighe::tr("Inserimento in %1 non riuscito").arg(tabella), r.codArt, avvisi);
}

//false se una delle giacenze non si e' potuta scrivere
bool muovi(RigheDocumento::Movimento movimento, const RigheDocumento::Riga &r,
           const Variazione &v, QStringList *avvisi)
{
    if(r.codArt.isEmpty() || v.nulla())
        return true;

    Variazione carico;
    const bool presente = leggiGiacenza("carico_magazzino", r.codArt, &carico);

    if(movimento == RigheDocumento::Carico){
        if(presente){
            Variazione nuovo;
            nuovo.quantita = carico.quantita + v.quantita;
            nuovo.prezzoSIva = carico.prezzoSIva + v.prezzoSIva;
            nuovo.prezzoCIva = carico.prezzoCIva + v.prezzoCIva;
            nuovo.totale = carico.totale + v.totale;
            return aggiornaGiacenza("articoli", r, nuovo, avvisi)
                    && aggiornaGiacenza("carico_magazzino", r, nuovo, avvisi);
        }
        //Articolo nuovo: viene creato in anagrafica e in magazzino
        Variazione esistente;
        if(!leggiGiacenza("articoli", r.codArt, &esistente) && !inserisciGiacenza("articoli", r, v, avvisi))
            return false;
        return inserisciGiacenza("carico_magazzino", r, v, avvisi);
    }

    if(!presente){
        //Non e' un errore di scrittura: il documento si salva comunque
        avvisi->append(TestiRighe::tr("Articolo %1 non presente nel carico: magazzino non aggiornato").arg(r.codArt));
        return true;
    }

    Variazione nuovo;
    nuovo.quantita = carico.quantita - v.quantita;
    nuovo.prezzoSIva = carico.prezzoSIva - v.prezzoSIva;
    nuovo.prezzoCIva = carico.prezzoCIva - v.prezzoCIva;
    nuovo.totale = carico.totale - v.totale;
    if(!aggiornaGiacenza("articoli", r, nuovo, avvisi)
            || !aggiornaGiacenza("carico_magazzino", r, nuovo, avvisi))
        return false;

    Variazione scaricato;
    if(leggiGiacenza("scarico_mag", r.codArt, &scaricato)){
        scaricato.quantita += v.quantita;
        scaricato.prezzoSIva += v.prezzoSIva;
        scaricato.prezzoCIva += v.prezzoCIva;
        scaricato.totale += v.totale;
        return aggiornaGiacenza("scarico_mag", r, scaricato, avvisi);
    }
    return inserisciGiacenza("scarico_mag", r, v, avvisi);
}

//Valori della riga nell'ordine delle colonne delle tabelle *_art (escluso id)
QVariantList valoriRiga(const RigheDocumento::Riga &r)
{
    return QVariantList() << r.codArt << r.codBarre << r.nome << r.descrizione << r.unita
                          << r.prezzoUnit << r.prezzoSIva << r.prezzoCIva << r.iva
                          << r.quantita << r.sconto << r.totale << r.anno << r.listino
                          << r.categoria << valoreData(r.dataInsert) << r.numeroLotto
                          << valoreData(r.dataLotto) << r.magazzino << r.qtaMagazzino;
}

const char *const colonneRiga[] = {
    "cod_art","codbarre","nome_articolo","descrizione","unita","prezzo_unit","prezzo_s_iva",
    "prezzo_c_iva","iva","quantita","sconto","totale","anno_ins","codice_listino","categoria",
    "data_insert","numero_lotto","data_lotto","addMagazzino","qta_magazzino"
};

const char *const condizioneRiga =
    " WHERE id = ? AND IFNULL(cod_art,'') = ? AND anno_ins = ? AND IFNULL(numero_lotto,'') = ?";

//Valori da associare a condizioneRiga
QVariantList chiaveRiga(const RigheDocumento::Documento &d, const RigheDocumento::Riga &r)
{
    //Una QString nulla verrebbe passata come NULL
    auto testo = [](const QString &valore){ return valore.isNull() ? QString("") : valore; };
    return QVariantList() << d.id << testo(r.codArt) << r.anno << testo(r.numeroLotto);
}

//Fra piu' righe con la stessa chiave si sceglie quella con i valori che aveva
const char *const quellaRiga =
    " ORDER BY (IFNULL(quantita,0)=? AND IFNULL(qta_magazzino,0)=? AND IFNULL(totale,0)=?) DESC LIMIT 1";

//Valori da associare a condizioneRiga seguita da quellaRiga
QVariantList chiaveEsatta(const RigheDocumento::Documento &d, const RigheDocumento::Riga &r)
{
    auto numero = [](double valore){ return QString::number(valore, 'f', 5); };
    return chiaveRiga(d, r) << numero(r.quantita) << numero(r.qtaMagazzino) << numero(r.totale);
}

//Si puo' scaricare solo un articolo presente nel carico
bool inCarico(const QString &codice)
{
    Variazione giacenza;
    return leggiGiacenza("carico_magazzino", codice, &giacenza);
}

//Righe salvate di un documento
QList<RigheDocumento::Riga> righeDi(const RigheDocumento::Documento &d)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT * FROM "+d.tabella+" WHERE id=? AND anno_ins=?",
                                                   QVariantList() << d.id
                                                   << (d.anno ? d.anno : QDate::currentDate().year()));
    QList<RigheDocumento::Riga> righe;
    while(query.next())
        righe << RigheDocumento::daRecord(query.record());
    return righe;
}

//Scrive nella riga la parte mossa, senza toccare il magazzino
bool segna_mossa(const RigheDocumento::Documento &d, const RigheDocumento::Riga &riga, double mossa,
                 QStringList *avvisi)
{
    return esegui("UPDATE "+d.tabella+" SET qta_magazzino=?"+condizioneRiga+quellaRiga, d.tabella,
                  (QVariantList() << mossa) + chiaveEsatta(d, riga),
                  TestiRighe::tr("Aggiornamento della riga non riuscito"), riga.codArt, avvisi);
}

//Cambia la parte mossa da una riga, nella tabella del documento e in magazzino
bool imposta_mossa(const RigheDocumento::Documento &d, const RigheDocumento::Riga &riga, double mossa,
                   QStringList *avvisi)
{
    RigheDocumento::Riga nuova = riga;
    nuova.qtaMagazzino = mossa;
    return segna_mossa(d, riga, mossa, avvisi) && RigheDocumento::aggiornaMagazzino(d, nuova, &riga, avvisi);
}

//Testo di una cella; le date vengono restituite come aaaa-mm-gg
QString testoCella(Document &xlsx, int riga, int colonna)
{
    Cell *cella = xlsx.cellAt(riga, colonna);
    if(!cella)
        return QString();
    if(cella->isDateTime())
        return cella->dateTime().date().toString("yyyy-MM-dd");
    return cella->value().toString().trimmed();
}

//Legge una cella numerica, accettando anche la virgola decimale
bool numeroCella(Document &xlsx, int riga, int colonna, double *numero)
{
    QString testo = testoCella(xlsx, riga, colonna);
    *numero = 0;
    if(testo.isEmpty())
        return true;
    bool ok = false;
    *numero = testo.replace(',','.').toDouble(&ok);
    return ok;
}

bool rigaVuota(Document &xlsx, int riga, int colonne)
{
    for(int c = 1; c <= colonne; ++c)
        if(!testoCella(xlsx, riga, c).isEmpty())
            return false;
    return true;
}

void preparaAvanzamento(QProgressDialog &avanzamento, const QString &titolo, int righe)
{
    avanzamento.setWindowTitle(titolo);
    avanzamento.setRange(0, righe);
    avanzamento.setWindowModality(Qt::WindowModal);
    avanzamento.setMinimumDuration(0);
}

void riepilogo(QWidget *parent, int inserite, int aggiornate, const QStringList &avvisi)
{
    QMessageBox box(parent);
    box.setWindowTitle("FabariaGest");
    box.setText(TestiRighe::tr("Importazione terminata: %1 righe inserite, %2 aggiornate.").arg(inserite).arg(aggiornate));
    if(avvisi.isEmpty())
        box.setIcon(QMessageBox::Information);
    else{
        box.setIcon(QMessageBox::Warning);
        box.setInformativeText(TestiRighe::tr("Ci sono %1 segnalazioni.").arg(avvisi.size()));
        box.setDetailedText(avvisi.join('\n'));
    }
    box.exec();
}

}

RigheDocumento::Riga RigheDocumento::nuovaRiga()
{
    Riga r;
    r.anno = QDate::currentDate().year();
    r.dataInsert = QDate::currentDate();
    r.magazzino = settingsManager->generalValue("Magazzino/nome",QVariant()).toString();
    return r;
}

QSqlRecord RigheDocumento::valoriSalvati(const QSqlTableModel *modello, int riga)
{
    return (modello->*(&AccessoModello::primaryValues))(riga);
}

RigheDocumento::Importi RigheDocumento::calcolaImporti(double prezzoUnitario, double quantita, double iva, double sconto)
{
    auto centesimi = [](double valore){ return std::round(valore*100)/100; };

    Importi importi;
    importi.imponibile = centesimi(prezzoUnitario*quantita*(100-sconto)/100);
    importi.lordo = centesimi(prezzoUnitario*quantita*(100+iva)/100);
    importi.totale = centesimi(importi.imponibile*(100+iva)/100);
    return importi;
}

RigheDocumento::Totali RigheDocumento::calcolaTotali(const QMap<double,double> &imponibili, double sconto1,
                                                     double sconto2, double sconto3, double spese,
                                                     bool notaDiCredito)
{
    auto centesimi = [](double valore){ return std::round(valore*100)/100; };
    const double resta = (100-sconto1)/100 * (100-sconto2)/100 * (100-sconto3)/100;

    QMap<double,double> basi;
    double merce = 0;
    for(auto it = imponibili.constBegin(); it != imponibili.constEnd(); ++it){
        basi[it.key()] = it.value()*resta;
        merce += it.value()*resta;
    }
    if(!qFuzzyIsNull(spese)){
        if(qFuzzyIsNull(merce))
            basi[IvaOrdinaria] += spese;
        else
            for(auto it = basi.begin(); it != basi.end(); ++it)
                it.value() += spese*it.value()/merce;
    }

    //Arrotondando le singole quote la somma non deve cambiare: la differenza va sulla quota maggiore
    double somma = 0, maggiore = 0;
    for(auto it = basi.begin(); it != basi.end(); ++it){
        it.value() = centesimi(it.value());
        somma += it.value();
        if(std::fabs(it.value()) > std::fabs(basi.value(maggiore)))
            maggiore = it.key();
    }
    if(!basi.isEmpty()){
        if(!basi.contains(maggiore))
            maggiore = basi.firstKey();
        basi[maggiore] = centesimi(basi.value(maggiore) + centesimi(merce+spese) - somma);
    }

    const double segno = notaDiCredito ? -1 : 1;
    Totali totali;
    for(auto it = basi.constBegin(); it != basi.constEnd(); ++it){
        QuotaIva quota;
        quota.aliquota = it.key();
        quota.imponibile = segno*it.value();
        quota.imposta = segno*centesimi(it.value()*it.key()/100);
        totali.imponibile += quota.imponibile;
        totali.iva += quota.imposta;
        totali.quote << quota;
    }
    totali.imponibile = centesimi(totali.imponibile);
    totali.iva = centesimi(totali.iva);
    totali.totale = centesimi(totali.imponibile + totali.iva);
    return totali;
}

QMap<double,double> RigheDocumento::imponibiliPerAliquota(const Documento &documento, int anno)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT COALESCE(iva,0),COALESCE(SUM(prezzo_s_iva),0) FROM "
                                                   +documento.tabella+" WHERE id=? AND anno_ins=? GROUP BY COALESCE(iva,0)",
                                                   QVariantList() << documento.id << anno);
    QMap<double,double> imponibili;
    while(query.next())
        imponibili[query.value(0).toDouble()] += query.value(1).toDouble();
    return imponibili;
}

double RigheDocumento::numero(const QString &testo)
{
    return QString(testo).replace(',','.').toDouble();
}

QDate RigheDocumento::leggiData(const QString &testo)
{
    for(const char *formato : {"yyyy-MM-dd","dd/MM/yyyy","dd-MM-yyyy","yyyy/MM/dd"}){
        const QDate data = QDate::fromString(testo.left(10), formato);
        if(data.isValid())
            return data;
    }
    return QDate();
}

QString RigheDocumento::dataSql(const QString &testo)
{
    const QDate data = leggiData(testo);
    return data.isValid() ? "'"+data.toString("yyyy-MM-dd")+"'" : QString("NULL");
}

RigheDocumento::Riga RigheDocumento::daRecord(const QSqlRecord &record)
{
    //Un numero NULL convertito in testo darebbe "0"
    auto testo = [&](const char *campo){
        return record.isNull(campo) ? QString() : record.value(campo).toString();
    };
    auto numero = [&](const char *campo){ return record.value(campo).toDouble(); };
    auto data = [&](const char *campo){
        const QVariant v = record.value(campo);
        return v.type() == QVariant::Date ? v.toDate() : leggiData(v.toString());
    };

    Riga r;
    r.codArt = testo("cod_art");
    r.codBarre = testo("codbarre");
    r.nome = testo("nome_articolo");
    r.descrizione = testo("descrizione");
    r.unita = testo("unita");
    r.prezzoUnit = numero("prezzo_unit");
    r.prezzoSIva = numero("prezzo_s_iva");
    r.prezzoCIva = numero("prezzo_c_iva");
    r.iva = numero("iva");
    r.quantita = numero("quantita");
    r.sconto = numero("sconto");
    r.totale = numero("totale");
    r.anno = record.value("anno_ins").toInt();
    r.listino = testo("codice_listino");
    r.categoria = testo("categoria");
    r.dataInsert = data("data_insert");
    r.numeroLotto = testo("numero_lotto");
    r.dataLotto = data("data_lotto");
    r.magazzino = testo("addMagazzino");
    r.qtaMagazzino = numero("qta_magazzino");
    return r;
}

bool RigheDocumento::cercaRiga(const Documento &documento, const Riga &chiave, Riga *trovata)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT * FROM "+documento.tabella+condizioneRiga+" LIMIT 1",
                                                   chiaveRiga(documento, chiave));
    if(!query.next())
        return false;
    *trovata = daRecord(query.record());
    return true;
}

double RigheDocumento::quantitaInMagazzino(const Documento &documento, const Riga &nuova,
                                           const Riga *precedente, QStringList *avvisi)
{
    const bool stessoArticolo = precedente && precedente->codArt == nuova.codArt;
    const double mossa = stessoArticolo ? precedente->qtaMagazzino : 0;
    if(documento.movimento == NessunMovimento)
        return mossa;
    if(nuova.codArt.isEmpty())
        return 0;

    const double variata = nuova.quantita - (stessoArticolo ? precedente->quantita : 0);
    if(documento.movimento == Scarico && !qFuzzyIsNull(variata) && !inCarico(nuova.codArt)){
        avvisi->append(tr("Articolo %1 non presente nel carico: magazzino non aggiornato").arg(nuova.codArt));
        return mossa;
    }
    //Di una riga non si puo' rendere piu' merce di quella che ha mosso
    return nuova.quantita < 0 ? mossa + variata : qMax(0.0, mossa + variata);
}

//Ogni operazione e' tutta o niente: riga del documento e giacenze insieme
bool RigheDocumento::aggiornaMagazzino(const Documento &documento, const Riga &nuova,
                                       const Riga *precedente, QStringList *avvisi)
{
    //I documenti che non scaricano possono avere righe che avevano gia' scaricato
    //con le versioni precedenti: la loro merce torna in magazzino se la riga si toglie
    const Movimento verso = documento.movimento == NessunMovimento ? Scarico : documento.movimento;
    const int segno = documento.notaDiCredito ? -1 : 1;
    try{
        DatabaseSql::Transazione transazione;
        bool riuscito;
        if(precedente && precedente->codArt != nuova.codArt)
            //Cambiato l'articolo: si annulla il vecchio movimento e si registra il nuovo
            riuscito = muovi(verso, *precedente, variazione(Riga(), *precedente, segno), avvisi)
                    && muovi(verso, nuova, variazione(nuova, Riga(), segno), avvisi);
        else
            riuscito = muovi(verso, nuova,
                             variazione(nuova, precedente ? *precedente : Riga(), segno), avvisi);
        if(riuscito)
            transazione.conferma();
        return riuscito;
    }
    catch(const FabariaException &e)
    {
        avvisi->append(QString::fromUtf8(e.what()));
        return false;
    }
}

bool RigheDocumento::salvaRiga(const Documento &documento, const Riga &nuova, const Riga *precedente,
                               QStringList *avvisi)
{
    QStringList colonne;
    for(const char *colonna : colonneRiga)
        colonne << colonna;

    try{
        DatabaseSql::Transazione transazione;
        Riga riga = nuova;
        riga.qtaMagazzino = quantitaInMagazzino(documento, nuova, precedente, avvisi);

        QString sql;
        QVariantList valori;
        if(precedente){
            sql = "UPDATE "+documento.tabella+" SET "+colonne.join("=?,")+"=?"+condizioneRiga+quellaRiga;
            valori = valoriRiga(riga) + chiaveEsatta(documento, *precedente);
        }
        else{
            sql = "INSERT INTO "+documento.tabella+"(id,"+colonne.join(',')+") VALUES(?"
                  +QString(",?").repeated(colonne.size())+")";
            valori = QVariantList() << documento.id;
            valori += valoriRiga(riga);
        }

        //Il magazzino si muove solo se la riga del documento e' stata salvata
        if(!esegui(sql, documento.tabella, valori, tr("Salvataggio della riga non riuscito"), riga.codArt, avvisi)
                || !aggiornaMagazzino(documento, riga, precedente, avvisi))
            return false;
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        avvisi->append(QString::fromUtf8(e.what()));
        return false;
    }
    return true;
}

bool RigheDocumento::eliminaRiga(const Documento &documento, const Riga &riga, QStringList *avvisi)
{
    Riga tolta = riga;
    tolta.qtaMagazzino = 0;
    try{
        DatabaseSql::Transazione transazione;
        if(!esegui("DELETE FROM "+documento.tabella+condizioneRiga+quellaRiga, documento.tabella,
                   chiaveEsatta(documento, riga), tr("Eliminazione della riga non riuscita"), riga.codArt, avvisi)
                || !aggiornaMagazzino(documento, tolta, &riga, avvisi))
            return false;
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        avvisi->append(QString::fromUtf8(e.what()));
        return false;
    }
    return true;
}

bool RigheDocumento::scaricaResiduo(const Documento &documento, QStringList *avvisi)
{
    if(documento.movimento == NessunMovimento)
        return true;
    try{
        DatabaseSql::Transazione transazione;
        for(const Riga &riga : righeDi(documento)){
            if(riga.codArt.isEmpty() || riga.quantita - riga.qtaMagazzino < 0.000001)
                continue;
            if(documento.movimento == Scarico && !inCarico(riga.codArt)){
                avvisi->append(tr("Articolo %1 non presente nel carico: magazzino non aggiornato").arg(riga.codArt));
                continue;
            }
            if(!imposta_mossa(documento, riga, riga.quantita, avvisi))
                return false;
        }
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        avvisi->append(QString::fromUtf8(e.what()));
        return false;
    }
    return true;
}

bool RigheDocumento::passaMovimenti(const Documento &da, const Documento &a, QStringList *avvisi)
{
    try{
        DatabaseSql::Transazione transazione;
        const QList<Riga> origine = righeDi(da);
        QMap<QString,double> disponibile, passata;
        for(const Riga &riga : origine)
            disponibile[riga.codArt] += riga.qtaMagazzino;

        for(const Riga &riga : righeDi(a)){
            const double presa = qMin(riga.quantita - riga.qtaMagazzino, disponibile.value(riga.codArt));
            if(riga.codArt.isEmpty() || presa < 0.000001)
                continue;
            if(!segna_mossa(a, riga, riga.qtaMagazzino + presa, avvisi))
                return false;
            disponibile[riga.codArt] -= presa;
            passata[riga.codArt] += presa;
        }
        for(const Riga &riga : origine){
            const double ceduta = qMin(riga.qtaMagazzino, passata.value(riga.codArt));
            if(ceduta < 0.000001)
                continue;
            if(!segna_mossa(da, riga, riga.qtaMagazzino - ceduta, avvisi))
                return false;
            passata[riga.codArt] -= ceduta;
        }
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        avvisi->append(QString::fromUtf8(e.what()));
        return false;
    }
    return true;
}

bool RigheDocumento::restituisci(const Documento &documento, QStringList *avvisi)
{
    try{
        DatabaseSql::Transazione transazione;
        for(const Riga &riga : righeDi(documento))
            if(!qFuzzyIsNull(riga.qtaMagazzino) && !imposta_mossa(documento, riga, 0, avvisi))
                return false;
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        avvisi->append(QString::fromUtf8(e.what()));
        return false;
    }
    return true;
}

void RigheDocumento::mostraAvvisi(QWidget *parent, const QStringList &avvisi)
{
    if(!avvisi.isEmpty())
        QMessageBox::warning(parent, "FabariaGest", avvisi.join('\n'));
}

void RigheDocumento::importaRighe(QWidget *parent, const QString &file, const Documento &documento)
{
    Document xlsx(file);
    const int ultima = xlsx.dimension().lastRow();

    QProgressDialog avanzamento(parent);
    preparaAvanzamento(avanzamento, tr("Inserimento dati da excel"), ultima);

    QStringList avvisi;
    int inserite = 0, aggiornate = 0;

    //La prima riga contiene le intestazioni; la prima colonna (ID) viene ignorata
    for(int i = 2; i <= ultima; ++i){
        avanzamento.setValue(i);
        avanzamento.setLabelText(tr("Inserimento dati %1 di %2...").arg(i).arg(ultima));
        qApp->processEvents();
        if(avanzamento.wasCanceled())
            break;
        if(rigaVuota(xlsx, i, 20))
            continue;

        Riga r = nuovaRiga();
        if(documento.anno)
            r.anno = documento.anno;
        r.codArt = testoCella(xlsx, i, 2);
        if(r.codArt.isEmpty()){
            avvisi << tr("Riga %1 saltata: manca il codice articolo").arg(i);
            continue;
        }
        r.codBarre = testoCella(xlsx, i, 3);
        r.nome = testoCella(xlsx, i, 4);
        r.descrizione = testoCella(xlsx, i, 5);
        r.unita = testoCella(xlsx, i, 6);

        double *const numeri[] = { &r.prezzoUnit, &r.prezzoSIva, &r.prezzoCIva, &r.iva,
                                   &r.quantita, &r.sconto, &r.totale };
        bool valida = true;
        for(int n = 0; n < 7; ++n)
            valida = numeroCella(xlsx, i, 7+n, numeri[n]) && valida;
        if(!valida){
            avvisi << tr("Riga %1 saltata: valore numerico non valido").arg(i);
            continue;
        }

        //Colonna 14 (anno): come nell'inserimento manuale vale l'anno del documento
        r.listino = testoCella(xlsx, i, 15);
        r.categoria = testoCella(xlsx, i, 16);
        const QDate inserimento = leggiData(testoCella(xlsx, i, 17));
        if(inserimento.isValid())
            r.dataInsert = inserimento;
        r.numeroLotto = testoCella(xlsx, i, 18);
        r.dataLotto = leggiData(testoCella(xlsx, i, 19));
        const QString magazzino = testoCella(xlsx, i, 20);
        if(!magazzino.isEmpty())
            r.magazzino = magazzino;

        Riga precedente;
        const bool esiste = cercaRiga(documento, r, &precedente);
        if(salvaRiga(documento, r, esiste ? &precedente : nullptr, &avvisi))
            ++(esiste ? aggiornate : inserite);
    }
    avanzamento.setValue(ultima);

    riepilogo(parent, inserite, aggiornate, avvisi);
}

void RigheDocumento::importaArticoli(QWidget *parent, const QString &file)
{
    //Colonne del file, nello stesso ordine
    static const char *const colonne[] = {
        "cod_articolo","codbarre","nome_articolo","descrizione","unita","prezzo_unitario",
        "prezzo_s_iva","prezzo_c_iva","iva","quantita","sconto","totale","anno_ins",
        "codice_listino","categoria","data_insert","numero_lotto","data_lotto","addMagazzino"
    };
    const int numeroColonne = 19;

    Document xlsx(file);
    const int ultima = xlsx.dimension().lastRow();

    QProgressDialog avanzamento(parent);
    preparaAvanzamento(avanzamento, tr("Inserimento dati da excel"), ultima);

    QStringList avvisi;
    int inserite = 0, aggiornate = 0;

    for(int i = 2; i <= ultima; ++i){
        avanzamento.setValue(i);
        avanzamento.setLabelText(tr("Inserimento dati %1 di %2...").arg(i).arg(ultima));
        qApp->processEvents();
        if(avanzamento.wasCanceled())
            break;
        if(rigaVuota(xlsx, i, numeroColonne))
            continue;

        const QString codice = testoCella(xlsx, i, 1);
        if(codice.isEmpty()){
            avvisi << tr("Riga %1 saltata: manca il codice articolo").arg(i);
            continue;
        }

        QSqlQuery cerca = DatabaseSql::selectQueryExec("SELECT cod_articolo FROM articoli WHERE cod_articolo = ?",
                                                       QVariantList() << codice);
        const bool esiste = cerca.next();

        QStringList nomi;
        QVariantList valori;
        bool valida = true;
        for(int c = 0; c < numeroColonne; ++c){
            const QString nome = colonne[c];
            const bool numerica = (c >= 5 && c <= 12);
            const bool data = (nome == "data_insert" || nome == "data_lotto");
            QString testo = testoCella(xlsx, i, c+1);

            if(testo.isEmpty()){
                if(esiste)
                    continue;   //le celle vuote non cancellano i dati presenti
                if(nome == "anno_ins")
                    testo = QString::number(QDate::currentDate().year());
                else if(nome == "data_insert")
                    testo = QDate::currentDate().toString("yyyy-MM-dd");
            }

            QVariant valore(testo);
            if(data)
                valore = valoreData(leggiData(testo));
            else if(numerica){
                double numero = 0;
                valida = numeroCella(xlsx, i, c+1, &numero) && valida;
                valore = (nome == "anno_ins") ? QVariant(testo.toInt()) : QVariant(numero);
            }
            nomi << nome;
            valori << valore;
        }
        if(!valida){
            avvisi << tr("Riga %1 saltata: valore numerico non valido").arg(i);
            continue;
        }

        QString sql;
        if(esiste){
            sql = "UPDATE articoli SET "+nomi.join("=?,")+"=? WHERE cod_articolo = ?";
            valori << codice;
        }
        else
            sql = "INSERT INTO articoli("+nomi.join(',')+") VALUES(?"
                  +QString(",?").repeated(nomi.size()-1)+")";

        if(esegui(sql, "articoli", valori, tr("Riga %1 non importata").arg(i), codice, &avvisi))
            ++(esiste ? aggiornate : inserite);
    }
    avanzamento.setValue(ultima);

    riepilogo(parent, inserite, aggiornate, avvisi);
}
