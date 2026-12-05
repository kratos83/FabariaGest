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
#include "accesso.h"
#include "cifratura.h"
#include "aggiornamento_db.h"
#include "../initdb/connessione.h"
#include "databasesql.h"
#include "defines.h"
#include "documenti.h"
#include "esportazione.h"
#include "tipi_documento.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QInputDialog>
#include <QLineEdit>
#include <QFileInfo>
#include <QMap>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>

#include <memory>

namespace {

QString tr(const char *testo)
{
    return qApp->translate("AggiornamentoDb", testo);
}

//Testi da tradurre, nel contesto "AggiornamentoDb"
struct TestiAggiornamento
{
    Q_DECLARE_TR_FUNCTIONS(AggiornamentoDb)
};

struct Colonna {
    QString nome, tipo;
    int precisione = 0, scala = 0, lunghezza = 0;
    bool annullabile = true;
    QVariant predefinito;
};

//La struttura attuale del database
struct Struttura {
    QMap<QString,QString> motori;           //tabella -> motore
    QMap<QString,QList<Colonna> > colonne;
    QMap<QString,QStringList> chiavi;       //tabella -> colonne della chiave primaria
    QMap<QString,QStringList> indici;           //nomi degli indici di ogni tabella

    bool ha(const QString &tabella) const { return motori.contains(tabella); }
    bool ha(const QString &tabella, const QString &colonna) const
    {
        for(const Colonna &c : colonne.value(tabella))
            if(c.nome.compare(colonna, Qt::CaseInsensitive) == 0)
                return true;
        return false;
    }
};

Struttura leggi_struttura()
{
    Struttura s;
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "SELECT table_name,engine FROM information_schema.tables "
                "WHERE table_schema=DATABASE() AND table_type='BASE TABLE'");
    while(query.next())
        s.motori.insert(query.value(0).toString(), query.value(1).toString());

    query = DatabaseSql::selectQueryExec(
                "SELECT table_name,column_name,data_type,numeric_precision,numeric_scale,"
                "character_maximum_length,is_nullable,column_default FROM information_schema.columns "
                "WHERE table_schema=DATABASE() ORDER BY table_name,ordinal_position");
    while(query.next()){
        Colonna c;
        c.nome = query.value(1).toString();
        c.tipo = query.value(2).toString().toLower();
        c.precisione = query.value(3).toInt();
        c.scala = query.value(4).toInt();
        c.lunghezza = query.value(5).toInt();
        c.annullabile = query.value(6).toString() == "YES";
        if(!query.isNull(7))
            c.predefinito = query.value(7).toString();
        s.colonne[query.value(0).toString()] << c;
    }

    query = DatabaseSql::selectQueryExec(
                "SELECT DISTINCT table_name,index_name FROM information_schema.statistics "
                "WHERE table_schema=DATABASE()");
    while(query.next())
        s.indici[query.value(0).toString()] << query.value(1).toString();

    query = DatabaseSql::selectQueryExec(
                "SELECT table_name,column_name FROM information_schema.key_column_usage "
                "WHERE table_schema=DATABASE() AND constraint_name='PRIMARY' ORDER BY ordinal_position");
    while(query.next())
        s.chiavi[query.value(0).toString()] << query.value(1).toString();
    return s;
}

QList<Documenti::Famiglia> famiglie()
{
    return { Documenti::fatture_vendita(), Documenti::fatture_acquisto(), Documenti::ddt(),
             Documenti::ordini(), Documenti::preventivi() };
}

//Una colonna ridefinita con un tipo piu' capiente, senza cambiare il resto
QString allarga(const Colonna &c, const QString &tipo)
{
    QString definizione = "MODIFY `"+c.nome+"` "+tipo+(c.annullabile ? " NULL" : " NOT NULL");
    //MariaDB scrive NULL e gli apici nel valore predefinito, MySQL no
    QString valore = c.predefinito.toString();
    if(c.predefinito.isNull() || valore.compare("NULL", Qt::CaseInsensitive) == 0){
        if(c.annullabile)
            definizione += " DEFAULT NULL";
    }
    else{
        if(!(valore.startsWith('\'') && valore.endsWith('\'')))
            valore = "'"+Defines::testoSql(valore)+"'";
        definizione += " DEFAULT "+valore;
    }
    return definizione;
}

//Tabelle InnoDB, importi e nomi piu' capienti
QStringList struttura_tabelle(const Struttura &s)
{
    QStringList documenti;
    for(const Documenti::Famiglia &f : famiglie())
        documenti << f.testata << f.dettaglio;

    QStringList comandi;
    for(auto it = s.motori.constBegin(); it != s.motori.constEnd(); ++it){
        QStringList modifiche;
        if(it.value().compare("MyISAM", Qt::CaseInsensitive) == 0
                || it.value().compare("Aria", Qt::CaseInsensitive) == 0)
            modifiche << "ENGINE=InnoDB";
        for(const Colonna &c : s.colonne.value(it.key())){
            if(c.tipo == "decimal" && c.precisione == 10 && c.scala == 5)
                modifiche << allarga(c, "decimal(15,5)");
            else if(documenti.contains(it.key()) && (c.nome == "fornitore" || c.nome == "rag_soc")
                    && c.lunghezza < 300)
                modifiche << allarga(c, "varchar(300)");
        }
        if(!modifiche.isEmpty())
            comandi << "ALTER TABLE `"+it.key()+"` "+modifiche.join(", ");
    }
    return comandi;
}

//I codici articolo sono testo in anagrafica: lo devono essere anche in magazzino e sulle righe,
//altrimenti i codici con lettere si perdono e le ricerche non usano gli indici
QStringList codici_articolo(const Struttura &s)
{
    QList<QPair<QString,QString> > campi = { {"carico_magazzino","cod_articolo"}, {"scarico_mag","cod_articolo"} };
    for(const Documenti::Famiglia &f : famiglie())
        campi << qMakePair(f.articoli, QString("cod_art"));

    QStringList comandi;
    for(const QPair<QString,QString> &campo : qAsConst(campi))
        for(const Colonna &c : s.colonne.value(campo.first))
            if(c.nome == campo.second && c.tipo.endsWith("int"))
                comandi << "ALTER TABLE `"+campo.first+"` "+allarga(c, "varchar(100)");
    return comandi;
}

//Il numero di un documento e' unico solo all'interno del suo anno
QStringList numerazione_per_anno(const Struttura &s)
{
    QStringList comandi;
    for(const Documenti::Famiglia &f : famiglie()){
        QStringList daCambiare;
        for(const QString &tabella : {f.testata, f.dettaglio})
            if(s.chiavi.value(tabella) == QStringList("id"))
                daCambiare << tabella;
        if(daCambiare.isEmpty())
            continue;

        for(const QString &tabella : qAsConst(daCambiare))
            comandi << "UPDATE "+tabella+" SET anno_ins=COALESCE(NULLIF(YEAR(data),0),YEAR(CURDATE())) "
                       "WHERE anno_ins IS NULL OR anno_ins=0";
        comandi << "UPDATE "+f.articoli+" a JOIN "+f.testata+" h ON h.id=a.id SET a.anno_ins=h.anno_ins "
                   "WHERE a.anno_ins IS NULL OR a.anno_ins=0";
        //Modificando un documento in un anno successivo le versioni precedenti ne cambiavano
        //l'anno ma non quello degli articoli: si torna all'anno degli articoli
        for(const QString &tabella : qAsConst(daCambiare))
            comandi << QString("UPDATE %1 h SET h.anno_ins=(SELECT MIN(a.anno_ins) FROM %2 a WHERE a.id=h.id) "
                               "WHERE NOT EXISTS(SELECT 1 FROM %2 a WHERE a.id=h.id AND a.anno_ins=h.anno_ins) "
                               "AND (SELECT COUNT(DISTINCT a.anno_ins) FROM %2 a WHERE a.id=h.id)=1")
                       .arg(tabella, f.articoli);
        for(const QString &tabella : qAsConst(daCambiare))
            comandi << "ALTER TABLE "+tabella+" MODIFY anno_ins int(11) NOT NULL, DROP PRIMARY KEY, "
                       "ADD PRIMARY KEY (id,anno_ins)";

        //Le scadenze portavano l'anno della data della fattura
        if(f.testata == "fattura_vendita" && daCambiare.contains(f.testata) && s.ha("scadenze"))
            comandi << "UPDATE scadenze s JOIN fattura_vendita f ON f.id=s.num_doc AND f.tipo_fattura=s.tipo_doc "
                       "SET s.doc_anno=f.anno_ins WHERE s.doc_anno<>f.anno_ins AND s.doc_anno=YEAR(f.data)";
    }
    return comandi;
}

//Allegati e provvigioni devono sapere di quale anno e' la fattura
QStringList anno_collegati(const Struttura &s)
{
    QStringList comandi;
    const QList<QPair<QString,QString> > tabelle = { {"allegati_fattura","id"}, {"lista_riep_agenti","id_fattura"} };
    for(const QPair<QString,QString> &t : tabelle){
        if(!s.ha(t.first))
            continue;
        const QString assegna = QString("UPDATE %1 x SET x.anno_ins=(SELECT MAX(f.anno_ins) FROM fattura_vendita f "
                                        "WHERE f.id=x.%2) WHERE x.anno_ins IS NULL").arg(t.first, t.second);
        if(!s.ha(t.first, "anno_ins"))
            comandi << "ALTER TABLE "+t.first+" ADD anno_ins int(11) NULL" << assegna;
        else if(s.ha("fattura_vendita", "anno_ins") && DatabaseSql::selectQueryExec(
                    QString("SELECT 1 FROM %1 x JOIN fattura_vendita f ON f.id=x.%2 WHERE x.anno_ins IS NULL LIMIT 1")
                    .arg(t.first, t.second)).next())
            comandi << assegna;
    }
    return comandi;
}

//Documenti collegati a clienti e fornitori per ID; il nome resta quello scritto sul documento.
//"ripeti" ricompleta i collegamenti quando un aggiornamento precedente si e' interrotto
QStringList collegamenti(const Struttura &s, bool ripeti)
{
    QStringList comandi, completamento;
    bool mancano = false;
    for(const Documenti::Famiglia &f : famiglie()){
        const bool vendita = !f.colonnaRiferimento.isEmpty();
        for(const QString &tabella : {f.dettaglio, f.testata}){
            if(!s.ha(tabella))
                continue;
            QStringList nuove;
            if(vendita && !s.ha(tabella, "id_cliente"))
                nuove << "ADD id_cliente int(11) NULL";
            if(!s.ha(tabella, "id_fornitore"))
                nuove << "ADD id_fornitore int(11) NULL";
            if(!nuove.isEmpty()){
                comandi << "ALTER TABLE "+tabella+" "+nuove.join(", ");
                mancano = true;
            }
        }

        //Si collega solo quando il nome corrisponde a una sola voce dell'anagrafica
        if(vendita)
            completamento << "UPDATE "+f.dettaglio+" d SET d.id_cliente=(SELECT MIN(c.id) FROM clienti c "
                             "WHERE TRIM(CONCAT(c.nome,' ',c.cognome))=TRIM(d.fornitore) "
                             "OR TRIM(c.denominazione)=TRIM(d.fornitore) HAVING COUNT(*)=1) "
                             "WHERE d.tipo_cliente='0' AND d.id_cliente IS NULL AND TRIM(d.fornitore)<>''";
        completamento << "UPDATE "+f.dettaglio+" d SET d.id_fornitore=(SELECT MIN(x.id) FROM fornitori x "
                         "WHERE TRIM(x.ragione_sociale)=TRIM(d.fornitore) HAVING COUNT(*)=1) "
                         "WHERE "+QString(vendita ? "d.tipo_cliente='1' AND " : "")+
                         "d.id_fornitore IS NULL AND TRIM(d.fornitore)<>''";
        const QString assegnazioni = vendita ? "h.id_cliente=d.id_cliente, h.id_fornitore=d.id_fornitore"
                                             : "h.id_fornitore=d.id_fornitore";
        completamento << "UPDATE "+f.testata+" h JOIN "+f.dettaglio+" d ON d.id=h.id AND d.anno_ins=h.anno_ins "
                         "SET "+assegnazioni+" WHERE h.id_fornitore IS NULL"
                         +QString(vendita ? " AND h.id_cliente IS NULL" : "");
    }
    if(mancano || ripeti)
        comandi << completamento;
    return comandi;
}

QStringList codici_tipo(const Struttura &s)
{
    QList<QPair<QString,QString> > colonne;
    for(const Documenti::Famiglia &f : famiglie())
        colonne << qMakePair(f.testata, f.colonnaTipo);
    colonne << qMakePair(QString("scadenze"), QString("tipo_doc"));

    QStringList comandi;
    auto converti = [&](const QString &tabella, const QString &colonna, const QMap<QString,QString> &valori){
        QStringList nomi, casi;
        for(auto it = valori.constBegin(); it != valori.constEnd(); ++it){
            nomi << "'"+Defines::testoSql(it.key())+"'";
            casi << "WHEN '"+Defines::testoSql(it.key())+"' THEN '"+it.value()+"'";
        }
        const QString condizione = " WHERE "+colonna+" IN ("+nomi.join(',')+")";
        if(DatabaseSql::selectQueryExec("SELECT 1 FROM "+tabella+condizione+" LIMIT 1").next())
            comandi << "UPDATE "+tabella+" SET "+colonna+"=CASE "+colonna+" "+casi.join(' ')+" ELSE "
                       +colonna+" END"+condizione;
    };

    //Dove nome e codice coincidono (DDT) non c'e' nulla da cambiare
    QMap<QString,QString> tipi, evasi;
    for(const Tipi::Voce &voce : Tipi::elenco()){
        if(QString(voce.nome).compare(voce.codice, Qt::CaseInsensitive) != 0)
            tipi.insert(voce.nome, voce.codice);
        evasi.insert(QString("Evaso in ")+voce.nome, voce.codice);
    }
    for(const QPair<QString,QString> &c : qAsConst(colonne))
        if(s.ha(c.first, c.second))
            converti(c.first, c.second, tipi);

    //Le versioni precedenti, aggiornando un documento, scrivevano in "evaso" il suo stesso tipo
    const QList<QPair<QString,QString> > propri = { {"ddt","DDT"}, {"ordine","Ordine"}, {"preventivi","Preventivo"} };
    for(const QPair<QString,QString> &t : propri){
        if(!s.ha(t.first, "evaso"))
            continue;
        QMap<QString,QString> valori = evasi;
        valori.insert(t.second, QString());
        converti(t.first, "evaso", valori);
    }
    return comandi;
}

//Per ogni riga la parte che ha mosso il magazzino. Per i dati gia' presenti si ricostruisce da
//come si comportavano le versioni precedenti: tutto scaricava, tranne le righe scritte a mano nei DDT.
//La colonna nasce con un nome provvisorio, cosi' un aggiornamento interrotto si riprende da capo
QStringList quantita_mosse(const Struttura &s)
{
    const QString definitiva = "qta_magazzino", provvisoria = "qta_magazzino_nuova";
    QMap<QString,Documenti::Famiglia> daFare;     //tabella articoli -> famiglia
    for(const Documenti::Famiglia &f : famiglie())
        if(s.ha(f.articoli) && !s.ha(f.articoli, definitiva))
            daFare.insert(f.articoli, f);

    QStringList comandi;
    for(auto it = daFare.constBegin(); it != daFare.constEnd(); ++it){
        if(!s.ha(it.key(), provvisoria))
            comandi << "ALTER TABLE "+it.key()+" ADD "+provvisoria+" decimal(15,5) NULL";
        comandi << "UPDATE "+it.key()+" SET "+provvisoria+"="
                   +(it.key() == Documenti::ddt().articoli ? QString("0")
                                                           : QString("IF(cod_art IS NULL,0,COALESCE(quantita,0))"));
        //In vendita un articolo assente dal carico non veniva scaricato
        if(it.value().movimento != RigheDocumento::Carico && s.ha("carico_magazzino"))
            comandi << "UPDATE "+it.key()+" a SET a."+provvisoria+"=0 WHERE NOT EXISTS(SELECT 1 FROM "
                       "carico_magazzino c WHERE c.cod_articolo=a.cod_art)";
    }

    //Nelle trasformazioni la merce non usciva una seconda volta: il movimento resta
    //al documento di partenza, e ora passa a quello nato da lui
    const Documenti::Famiglia &preventivi = Documenti::preventivi(), &ordini = Documenti::ordini(),
                              &fatture = Documenti::fatture_vendita();
    if(daFare.contains(preventivi.articoli)){
        //Trasformando in ordine non si segnava il preventivo come evaso
        comandi << QString::fromUtf8("UPDATE preventivi p SET p.evaso='%1' WHERE COALESCE(p.evaso,'')='' AND EXISTS("
                                     "SELECT 1 FROM ordine_righe o WHERE o.vs_preventivo=CONCAT('Preventivo N°',p.id) "
                                     "AND o.anno_ins=p.anno_ins)").arg(Tipi::Ordine);
    }
    for(const Documenti::Famiglia &f : {preventivi, ordini})
        if(daFare.contains(f.articoli))
            comandi << "UPDATE "+f.articoli+" a JOIN "+f.testata+" h ON h.id=a.id AND h.anno_ins=a.anno_ins "
                       "SET a."+provvisoria+"=0 WHERE COALESCE(h.evaso,'')<>''";
    if(daFare.contains(fatture.articoli))
        //Le fatture nate da un DDT scritto a mano non avevano scaricato nulla
        comandi << QString::fromUtf8("UPDATE %1 a JOIN %2 d ON d.id=a.id AND d.anno_ins=a.anno_ins SET a.%3=0 "
                                     "WHERE d.vs_ordine LIKE 'DDT N°%'")
                   .arg(fatture.articoli, fatture.dettaglio, provvisoria);

    for(auto it = daFare.constBegin(); it != daFare.constEnd(); ++it)
        comandi << "ALTER TABLE "+it.key()+" CHANGE "+provvisoria+" "+definitiva+" decimal(15,5) NULL";
    return comandi;
}

//DDT, ordini e preventivi trasformati devono sapere quale documento ne e' nato. Per i dati
//gia' presenti si ricava dal riferimento che le trasformazioni scrivevano sul documento nuovo
QStringList documenti_nati(const Struttura &s)
{
    QStringList daFare;
    for(const Documenti::Famiglia &f : {Documenti::ddt(), Documenti::ordini(), Documenti::preventivi()})
        //Se ne manca una sola delle due la aggiunge il passo delle colonne mancanti
        if(s.ha(f.testata) && !s.ha(f.testata, "evaso_id") && !s.ha(f.testata, "evaso_anno"))
            daFare << f.testata;

    QStringList comandi;
    //Le colonne nascono con un nome provvisorio, per poter riprendere un aggiornamento interrotto
    for(const QString &tabella : qAsConst(daFare))
        if(!s.ha(tabella, "evaso_id_nuovo"))
            comandi << "ALTER TABLE "+tabella+" ADD evaso_id_nuovo int(11) NULL, ADD evaso_anno_nuovo int(11) NULL";

    const QString fatture = QString("'%1','%2','%3','%4','%5'").arg(Tipi::FatturaImmediata,
            Tipi::FatturaAccompagnatoria, Tipi::Proforma, Tipi::NotaDiCredito, Tipi::Scontrino);
    auto collega = [&](const QString &origine, const QString &nuovi, const QString &colonna,
                       const char *prefisso, const QString &tipi){
        if(daFare.contains(origine))
            comandi << "UPDATE "+origine+" h JOIN "+nuovi+" d ON d."+colonna+"=CONCAT('"
                       +QString::fromUtf8(prefisso)+"',h.id) AND d.anno_ins=h.anno_ins "
                       "SET h.evaso_id_nuovo=d.id, h.evaso_anno_nuovo=d.anno_ins WHERE h.evaso IN ("+tipi+")";
    };
    collega("ddt", "fatture_vendita_righe", "vs_ordine", "DDT N°", fatture);
    collega("ordine", "fatture_vendita_righe", "vs_ordine", "ORDINE N°", fatture);
    collega("preventivi", "fatture_vendita_righe", "vs_ordine", "PREVENTIVO N°", fatture);
    collega("preventivi", "ordine_righe", "vs_preventivo", "Preventivo N°",
            QString("'%1'").arg(Tipi::Ordine));

    for(const QString &tabella : qAsConst(daFare))
        comandi << "ALTER TABLE "+tabella+" CHANGE evaso_id_nuovo evaso_id int(11) NULL, "
                   "CHANGE evaso_anno_nuovo evaso_anno int(11) NULL";
    return comandi;
}

//-------------------------------------------------------------------------
// Confronto con il database di un'installazione nuova
//-------------------------------------------------------------------------

struct TabellaPrevista {
    QString creazione;                          //istruzione CREATE TABLE
    QStringList dati;                           //righe con cui nasce la tabella
    QList<QPair<QString,QString> > colonne;     //nome e definizione, nell'ordine della tabella
    QList<QPair<QString,QString> > indici;      //nome e definizione
};

//Letta dallo script di installazione, chiave il nome della tabella
QMap<QString,TabellaPrevista> struttura_prevista()
{
    static const QRegularExpression creazione("^CREATE TABLE (?:IF NOT EXISTS )?`(\\w+)`"),
                                    dati("^INSERT INTO `(\\w+)`");
    QMap<QString,TabellaPrevista> tabelle;
    for(const QString &istruzione : connessione::istruzioni_installazione()){
        const QRegularExpressionMatch nuova = creazione.match(istruzione);
        if(!nuova.hasMatch()){
            const QRegularExpressionMatch righe = dati.match(istruzione);
            if(righe.hasMatch())
                tabelle[righe.captured(1)].dati << istruzione;
            continue;
        }
        TabellaPrevista &tabella = tabelle[nuova.captured(1)];
        tabella.creazione = istruzione;
        //Nello script ogni colonna sta su una riga che comincia con il suo nome
        for(QString riga : istruzione.split('\n')){
            riga = riga.trimmed();
            if(riga.endsWith(','))
                riga.chop(1);
            if(riga.startsWith("KEY `") || riga.startsWith("FULLTEXT KEY `")){
                tabella.indici << qMakePair(riga.section('`', 1, 1), riga);
                continue;
            }
            if(!riga.startsWith('`'))
                continue;
            tabella.colonne << qMakePair(riga.section('`', 1, 1), riga);
        }
    }
    return tabelle;
}

//Il nome con cui la tabella esiste (in Windows le maiuscole possono differire); vuoto se manca
QString presente(const Struttura &s, const QString &tabella)
{
    for(auto it = s.motori.constBegin(); it != s.motori.constEnd(); ++it)
        if(it.key().compare(tabella, Qt::CaseInsensitive) == 0)
            return it.key();
    return QString();
}

QStringList tabelle_mancanti(const Struttura &s, const QMap<QString,TabellaPrevista> &previste, QStringList *nomi)
{
    QStringList comandi;
    for(auto it = previste.constBegin(); it != previste.constEnd(); ++it){
        if(it.value().creazione.isEmpty() || !presente(s, it.key()).isEmpty())
            continue;
        comandi << it.value().creazione << it.value().dati;
        *nomi << it.key();
    }
    return comandi;
}

//Colonne che un altro passo aggiunge e riempie con i dati gia' presenti: non vanno create vuote
bool aggiunta_da_altro_passo(const Struttura &s, const QString &tabella, const QString &colonna)
{
    for(const Documenti::Famiglia &f : famiglie()){
        if((tabella == f.testata || tabella == f.dettaglio)
                && (colonna == "id_cliente" || colonna == "id_fornitore"))
            return true;
        if(tabella == f.articoli && colonna == "qta_magazzino")
            return true;
    }
    if(colonna == "anno_ins" && (tabella == "allegati_fattura" || tabella == "lista_riep_agenti"))
        return true;
    const bool trasformabile = tabella == Documenti::ddt().testata || tabella == Documenti::ordini().testata
            || tabella == Documenti::preventivi().testata;
    return trasformabile && (colonna == "evaso_id" || colonna == "evaso_anno")
            && !s.ha(tabella, "evaso_id") && !s.ha(tabella, "evaso_anno");
}

//Ogni colonna mancante torna al suo posto: parte del programma legge le colonne per posizione
QStringList colonne_mancanti(const Struttura &s, const QMap<QString,TabellaPrevista> &previste, QStringList *nomi)
{
    QStringList comandi;
    for(auto it = previste.constBegin(); it != previste.constEnd(); ++it){
        const QString tabella = presente(s, it.key());
        if(tabella.isEmpty())
            continue;
        QStringList modifiche;
        QString precedente;
        for(const QPair<QString,QString> &colonna : it.value().colonne){
            if(s.ha(tabella, colonna.first)){
                precedente = colonna.first;
                continue;
            }
            if(aggiunta_da_altro_passo(s, it.key(), colonna.first))
                continue;
            modifiche << "ADD COLUMN "+colonna.second
                         +(precedente.isEmpty() ? QString(" FIRST") : " AFTER `"+precedente+"`");
            //Una numerazione automatica deve essere chiave
            if(colonna.second.contains("AUTO_INCREMENT", Qt::CaseInsensitive) && s.chiavi.value(tabella).isEmpty())
                modifiche << "ADD PRIMARY KEY (`"+colonna.first+"`)";
            precedente = colonna.first;
            *nomi << it.key()+"."+colonna.first;
        }
        if(!modifiche.isEmpty())
            comandi << "ALTER TABLE `"+tabella+"` "+modifiche.join(", ");
    }
    return comandi;
}

//Indici delle tabelle gia' presenti: senza, con molti dati le ricerche rallentano
QStringList indici_mancanti(const Struttura &s, const QMap<QString,TabellaPrevista> &previste)
{
    QStringList comandi;
    for(auto it = previste.constBegin(); it != previste.constEnd(); ++it){
        const QString tabella = presente(s, it.key());
        if(tabella.isEmpty())
            continue;
        QStringList modifiche;
        for(const QPair<QString,QString> &indice : it.value().indici)
            if(!s.indici.value(tabella).contains(indice.first, Qt::CaseInsensitive))
                modifiche << "ADD "+indice.second;
        if(!modifiche.isEmpty())
            comandi << "ALTER TABLE `"+tabella+"` "+modifiche.join(", ");
    }
    return comandi;
}

//I primi nomi dell'elenco, per il messaggio
QString riassunto(const QStringList &nomi)
{
    const int mostrati = 6;
    if(nomi.size() <= mostrati)
        return nomi.join(", ");
    return TestiAggiornamento::tr("%1 e altre %2").arg(nomi.mid(0, mostrati).join(", ")).arg(nomi.size()-mostrati);
}

//La password con cui cifrare la copia fatta prima dell'aggiornamento; vuota: non si cifra.
//false: si rinuncia all'aggiornamento
bool chiedi_password_copia(QWidget *parent, QString *password)
{
    while(true){
        bool confermato = false;
        const QString prima = QInputDialog::getText(parent, "FabariaGest",
                TestiAggiornamento::tr("Password con cui cifrare la copia di sicurezza (almeno 8 caratteri).\n"
                                       "Senza questa password la copia non si potrà ripristinare.\n"
                                       "Lascia vuoto per una copia non cifrata."),
                QLineEdit::Password, QString(), &confermato);
        if(!confermato)
            return false;
        if(prima.isEmpty()){
            password->clear();
            return true;
        }
        if(prima.size() < 8){
            QMessageBox::warning(parent, "FabariaGest",
                                 TestiAggiornamento::tr("La password deve avere almeno 8 caratteri."));
            continue;
        }
        const QString seconda = QInputDialog::getText(parent, "FabariaGest", TestiAggiornamento::tr("Ripeti la password"),
                                                      QLineEdit::Password, QString(), &confermato);
        if(!confermato)
            return false;
        if(prima == seconda){
            *password = prima;
            return true;
        }
        QMessageBox::warning(parent, "FabariaGest", TestiAggiornamento::tr("Le due password sono diverse."));
    }
}

QString trova_programma(const QStringList &nomi)
{
    for(const QString &nome : nomi){
        const QString trovato = QStandardPaths::findExecutable(nome);
        if(!trovato.isEmpty())
            return trovato;
    }
    const QString cartella = Defines::GetRunCommandMySql();
    for(const QString &nome : nomi){
        const QString trovato = QStandardPaths::findExecutable(nome, QStringList(cartella));
        if(!trovato.isEmpty())
            return trovato;
    }
    return nomi.first();
}

}

QList<AggiornamentoDb::Passo> AggiornamentoDb::passi()
{
    const Struttura s = leggi_struttura();
    QList<Passo> passi;
    auto aggiungi = [&](const QString &descrizione, const QStringList &comandi){
        if(!comandi.isEmpty())
            passi << Passo{descrizione, comandi};
    };

    aggiungi(tr("Archiviazione più sicura e importi più capienti"), struttura_tabelle(s));
    aggiungi(tr("Numerazione dei documenti separata per anno"), numerazione_per_anno(s));
    aggiungi(tr("Anno della fattura su allegati e provvigioni"), anno_collegati(s));
    const QStringList codici = codici_tipo(s);
    aggiungi(tr("Collegamento dei documenti a clienti e fornitori"),
             collegamenti(s, !passi.isEmpty() || !codici.isEmpty()));
    aggiungi(tr("Tipi di documento salvati come codici"), codici);
    //Prima del magazzino sulle righe, che confronta i codici fra le tabelle
    aggiungi(tr("Codici articolo di testo in tutte le tabelle"), codici_articolo(s));
    //Per ultimo: legge "evaso" gia' convertito
    aggiungi(tr("Quantità di magazzino registrate su ogni riga"), quantita_mosse(s));
    aggiungi(tr("Collegamento fra i documenti trasformati"), documenti_nati(s));

    //Tabelle e colonne che mancano si aggiungono per prime, perche' i passi precedenti le usano.
    //Si mettono in testa solo ora, per non far ripetere i collegamenti
    QStringList nomi;
    const QMap<QString,TabellaPrevista> previste = struttura_prevista();
    //In coda: le colonne da indicizzare a questo punto ci sono tutte
    aggiungi(tr("Indici per velocizzare le ricerche"), indici_mancanti(s, previste));
    const QStringList colonne = colonne_mancanti(s, previste, &nomi);
    if(!colonne.isEmpty())
        passi.prepend(Passo{tr("Colonne mancanti: %1").arg(riassunto(nomi)), colonne});
    nomi.clear();
    const QStringList tabelle = tabelle_mancanti(s, previste, &nomi);
    if(!tabelle.isEmpty())
        passi.prepend(Passo{tr("Tabelle mancanti: %1").arg(riassunto(nomi)), tabelle});
    return passi;
}

bool AggiornamentoDb::copia_di_sicurezza(const QString &file, QString *errore, const QString &password)
{
    const QSqlDatabase db = QSqlDatabase::database();
    QStringList argomenti;
    argomenti << "--user="+db.userName() << "--default-character-set=utf8";
    bool conSocket = false;
    for(const QString &opzione : db.connectOptions().split(';', Qt::SkipEmptyParts)){
        if(opzione.trimmed().startsWith("UNIX_SOCKET=")){
            argomenti << "--socket="+opzione.trimmed().mid(12);
            conSocket = true;
        }
    }
    if(!conSocket && !db.hostName().isEmpty() && db.hostName() != "localhost"){
        argomenti << "--host="+db.hostName();
        if(db.port() > 0)
            argomenti << "--port="+QString::number(db.port());
    }
    //Se il collegamento in uso e' cifrato lo e' anche quello della copia
    QSqlQuery cifrario = DatabaseSql::selectQueryExec("SHOW SESSION STATUS LIKE 'Ssl_cipher'");
    const QString programma = trova_programma(QStringList() << "mariadb-dump" << "mysqldump");
    if(cifrario.next() && !cifrario.value(1).toString().isEmpty()
            && QFileInfo(programma).fileName().startsWith("mariadb"))
        argomenti << "--ssl";
    argomenti << "--databases" << db.databaseName();

    QDir().mkpath(QFileInfo(file).absolutePath());
    const QString parziale = file+".part";

    QProcess processo;
    //La password non passa dalla riga di comando, visibile agli altri utenti
    QProcessEnvironment ambiente = QProcessEnvironment::systemEnvironment();
    ambiente.insert("MYSQL_PWD", db.password());
#if defined(Q_OS_WIN)
    //Gli strumenti del server hanno i loro moduli, diversi da quelli del programma
    ambiente.remove("MARIADB_PLUGIN_DIR");
#endif
    processo.setProcessEnvironment(ambiente);
    //Con la password la copia si cifra mentre arriva: in chiaro non tocca il disco
    QFile scritto(parziale);
    std::unique_ptr<Cifratura::Scrittore> cifratore;
    if(password.isEmpty())
        processo.setStandardOutputFile(parziale);
    else{
        if(!scritto.open(QIODevice::WriteOnly)){
            *errore = tr("Impossibile scrivere %1").arg(file);
            return false;
        }
        cifratore.reset(new Cifratura::Scrittore(&scritto, password));
    }
    //La fine di una copia completa, per controllarla
    QByteArray coda;
    bool salvata = true;
    auto raccogli = [&](){
        if(!cifratore)
            return;
        const QByteArray dati = processo.readAllStandardOutput();
        coda = (coda+dati.right(200)).right(200);
        salvata = cifratore->scrivi(dati) && salvata;
    };
    processo.start(programma, argomenti);

    bool riuscito = processo.waitForStarted();
    //Aspettando a piccoli passi la finestra di avanzamento continua a muoversi
    while(riuscito && !processo.waitForFinished(100)){
        raccogli();
        if(processo.state() == QProcess::NotRunning)
            break;
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    riuscito = riuscito && processo.exitStatus() == QProcess::NormalExit && processo.exitCode() == 0;
    if(cifratore){
        raccogli();
        salvata = cifratore->chiudi() && salvata && scritto.flush();
        scritto.close();
    }
    if(!riuscito){
        *errore = QString::fromLocal8Bit(processo.readAllStandardError()).trimmed();
        if(errore->isEmpty())
            *errore = processo.errorString();
    }
    else{
        //Una copia completa termina con la riga di chiusura del programma
        if(!cifratore){
            QFile copia(parziale);
            if(copia.open(QIODevice::ReadOnly) && copia.seek(qMax(qint64(0), copia.size()-200)))
                coda = copia.readAll();
        }
        riuscito = salvata && coda.contains("Dump completed");
        if(!riuscito)
            *errore = tr("La copia risulta incompleta");
    }

    if(riuscito){
        QFile::remove(file);
        riuscito = QFile::rename(parziale, file);
        if(!riuscito)
            *errore = tr("Impossibile scrivere %1").arg(file);
    }
    if(!riuscito)
        QFile::remove(parziale);
    return riuscito;
}

bool AggiornamentoDb::applica(const QList<Passo> &passi, QString *errore,
                              const std::function<void(int, int, const QString &)> &avanti)
{
    int totale = 0, fatti = 0;
    for(const Passo &passo : passi)
        totale += passo.comandi.size();
    QSqlQuery modo = DatabaseSql::selectQueryExec("SELECT @@SESSION.sql_mode");
    const QString precedente = modo.next() ? modo.value(0).toString() : QString();
    //I dati gia' presenti (per esempio date a zero) devono passare cosi' come sono
    DatabaseSql::eseguiQuery("SET SESSION sql_mode='NO_AUTO_VALUE_ON_ZERO,NO_ENGINE_SUBSTITUTION'",
                             "aggiornamento database");

    bool riuscito = true;
    for(const Passo &passo : passi){
        for(const QString &comando : passo.comandi){
            if(avanti)
                avanti(fatti++, totale, passo.descrizione);
            QString dettaglio;
            if(!DatabaseSql::eseguiQuery(comando, "aggiornamento database", DatabaseSql::Valori(), &dettaglio)){
                *errore = passo.descrizione+"\n"+comando+"\n"+dettaglio;
                riuscito = false;
                break;
            }
        }
        if(!riuscito)
            break;
    }

    DatabaseSql::eseguiQuery("SET SESSION sql_mode='"+Defines::testoSql(precedente)+"'",
                             "aggiornamento database");
    return riuscito;
}

bool AggiornamentoDb::all_avvio(QWidget *parent)
{
    const QList<Passo> daFare = passi();
    if(daFare.isEmpty())
        return true;
    if(!Accesso::amministratore()){
        QMessageBox::warning(parent, "FabariaGest",
                             tr("Il database va aggiornato: deve prima entrare un amministratore."));
        return false;
    }

    QString file = QDir::homePath()+"/fabaria/backup/"+QSqlDatabase::database().databaseName()+"_"
            +QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")+"_prima_aggiornamento.sql";
    QStringList elenco;
    for(const Passo &passo : daFare)
        elenco << QString::fromUtf8("• ")+passo.descrizione;

    QMessageBox domanda(QMessageBox::Warning, "FabariaGest", tr("Il database va aggiornato"),
                        QMessageBox::NoButton, parent);
    domanda.setInformativeText(tr("Questa versione richiede di aggiornare il database:\n\n%1\n\n"
                                  "Prima viene salvata una copia di sicurezza in:\n%2\n\n"
                                  "Chiudi FabariaGest sugli altri computer che usano lo stesso database. "
                                  "Senza aggiornamento il programma non si può usare.")
                               .arg(elenco.join('\n'), file));
    QPushButton *aggiorna = domanda.addButton(tr("Aggiorna"), QMessageBox::AcceptRole);
    domanda.addButton(tr("Esci"), QMessageBox::RejectRole);
    domanda.exec();
    if(domanda.clickedButton() != aggiorna)
        return false;

    auto problema = [parent](const QString &testo, const QString &dettaglio){
        QMessageBox box(QMessageBox::Critical, "FabariaGest", testo, QMessageBox::Ok, parent);
        box.setDetailedText(dettaglio);
        box.exec();
    };

    QString password;
    if(!chiedi_password_copia(parent, &password))
        return false;
    if(!password.isEmpty())
        file.replace(QRegularExpression("\\.sql$"), ".fgsql");

    QString errore;
    std::unique_ptr<Avanzamento> avanzamento(new Avanzamento(parent, tr("Aggiornamento del database")));
    QApplication::setOverrideCursor(Qt::WaitCursor);
    avanzamento->attesa(tr("Copia di sicurezza in corso..."), false);
    const bool copiato = copia_di_sicurezza(file, &errore, password);
    QApplication::restoreOverrideCursor();
    if(!copiato){
        avanzamento.reset();
        problema(tr("La copia di sicurezza non è riuscita: il database non è stato modificato."), errore);
        return false;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    bool riuscito = applica(daFare, &errore, [&](int fatti, int totale, const QString &descrizione){
        avanzamento->passo(fatti, totale, tr("Aggiornamento del database, può richiedere alcuni minuti.\n\n%1...")
                           .arg(descrizione), false);
    });
    if(riuscito && !passi().isEmpty()){
        riuscito = false;
        errore = tr("Dopo l'aggiornamento restano delle modifiche da fare.");
    }
    QApplication::restoreOverrideCursor();
    avanzamento.reset();
    if(!riuscito){
        problema(tr("L'aggiornamento si è interrotto.\n\nLa copia di sicurezza è in:\n%1\n\n"
                    "Ripristinala con il programma di backup e ripristino del database.").arg(file), errore);
        return false;
    }

    //I permessi degli utenti valgono anche per le tabelle nuove
    Accesso::riassegna();
    QMessageBox::information(parent, "FabariaGest",
                             tr("Database aggiornato.\n\nLa copia di sicurezza è in:\n%1").arg(file));
    return true;
}
