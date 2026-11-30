/****************************************************************************
**
** Copyright (C) 2006-2018 Angelo 
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          
**          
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
#include "fattura_rg.h"
#include "provvigioni.h"
#include "agenti.h"
#include "banche.h"
#include "databasesql.h"
#include "defines.h"
#include "fattura.h"
#include "IconFileProvider.h"
#include "mainwindow.h"
#include "queryexception.h"
#include "tipi_documento.h"

#include <QCompleter>
#include <QFileDialog>
#include <QRegularExpression>
#include <QSqlQuery>

#include <cmath>

fattura_rg::fattura_rg(QWidget *parent, const QString &tipoFattura, const StatoDocumento stato) :
    SchermataDocumento(parent)
{
    setupUi(this);
    excel->setShortcut(tr("Ctrl+I"));
    lista_file_2->setViewMode(QListWidget::IconMode);

    riempi_pagamenti(pagam);
    elenco_banche();
    elenco_agenti();

    Campi campi;
    campi.numero = id1;
    campi.data = data_fatt;
    campi.intestatario = pers;
    campi.tipoIntestatario = tipo_cliente;
    campi.nuovoCliente = cliente;
    campi.nuovoFornitore = fornit;
    campi.ragSoc = rag_soc;
    campi.indirizzo = indirizzo;
    campi.cap = cap;
    campi.localita = local;
    campi.provincia = prov;
    campi.telefono = tel;
    campi.fax = cell;
    campi.partitaIva = paese;
    campi.sconto1 = sconto1;
    campi.sconto2 = sconto2;
    campi.sconto3 = sconto3;
    campi.speseTrasporto = spes_tr;
    campi.speseIncasso = spes_in;
    campi.imponibile = imponibile_2;
    campi.iva = iva_ft_2;
    campi.totale = totale_2;
    campi.note = ann;
    campi.pagamento = pagam;
    campi.listino = tipo_listino;
    campi.notePagamento = lineEdit;
    campi.riferimento = ordine;
    campi.causale = causali;
    campi.aspetto = aspetto_est;
    campi.vettore = vettore;
    campi.consegna = consegna;
    campi.porto = porto_ass;
    campi.colli = num_colli;
    campi.pesoLordo = peso_lordo;
    campi.pesoNetto = peso_netto;
    campi.dataOra = data_ora;
    campi.griglia = tab_view;
    campi.grigliaModificabile = add_row;
    campi.nuovaRiga = n_riga;
    campi.modificaRiga = md_riga;
    campi.aggiungiRiga = fatt_insert_row;
    campi.eliminaRiga = {el_riga, del_riga};
    campi.importa = {excel, im_ex_file};
    campi.esci = annulla_2;
    if(stato == Inserimento){
        campi.salva = save_2;
        agg_fatt_2->setEnabled(false);
    }
    else{
        campi.aggiorna = agg_fatt_2;
        save_2->setEnabled(false);
    }

    prepara(Documenti::fatture_vendita(), campi);
    imposta_tipo(tipoFattura.isEmpty() ? QString(Tipi::FatturaImmediata) : tipoFattura);

    //Solo la fattura accompagnatoria ha i dati del trasporto
    if(!con_trasporto())
        tabWidget->removeTab(tabWidget->indexOf(scheda_trasporto));
    //Note di credito e scontrini non hanno allegati
    if(tipo_documento() == Tipi::NotaDiCredito || tipo_documento() == Tipi::Scontrino)
        tabWidget->removeTab(tabWidget->indexOf(tab_4));

    connect(banca, &QAbstractButton::clicked, this, &fattura_rg::nuova_banca);
    connect(vis_banca, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &fattura_rg::mostra_iban);
    connect(agente, &QAbstractButton::clicked, this, &fattura_rg::nuovo_agente);
    connect(lineEdit_2, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &fattura_rg::mostra_provvigione);
    connect(pagam, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &fattura_rg::tipo_pagamento);
    connect(file_allegato_2, &QAbstractButton::clicked, this, &fattura_rg::aggiungi_allegati);
    connect(del_file_2, &QAbstractButton::clicked, this, &fattura_rg::elimina_allegato);
    connect(agg_tot, &QAbstractButton::clicked, this, &fattura_rg::tot_imp_iva);

    mostra_iban();
    tipo_pagamento();
}

bool fattura_rg::con_trasporto() const
{
    return tipo_documento() == Tipi::FatturaAccompagnatoria;
}

void fattura_rg::formatta_num()
{
    SchermataDocumento::formatta_num();
    lineEdit_3->setText(QString::number(RigheDocumento::numero(lineEdit_3->text()),'f',2));
}

//-------------------------------------------------------------------------
// Banca e agente
//-------------------------------------------------------------------------

void fattura_rg::elenco_banche()
{
    vis_banca->clear();
    QSqlQuery query = DatabaseSql::selectQueryExec("select id,nome_banca from banca order by id");
    while(query.next())
        vis_banca->addItem(query.value(1).toString(), query.value(0));
}

void fattura_rg::mostra_iban()
{
    const QVariant id = vis_banca->currentData();
    if(!id.isValid())
        return;
    QSqlQuery query = DatabaseSql::selectQueryExec("select iban from banca where id=?", QVariantList() << id);
    if(query.next())
        iban->setText(query.value(0).toString());
}

void fattura_rg::nuova_banca()
{
    banche *finestra = new banche(this);
    finestra->setModal(true);
    finestra->nuovo();
    connect(finestra, SIGNAL(banca_add()), this, SLOT(elenco_banche()));
    finestra->exec();
}

void fattura_rg::elenco_agenti()
{
    lineEdit_2->clear();
    //La prima voce vuota vale "nessun agente"
    lineEdit_2->addItem(" ");
    QSqlQuery query = DatabaseSql::selectQueryExec("select id,nome,cognome from lista_agenti order by id");
    while(query.next())
        lineEdit_2->addItem(query.value(1).toString()+" "+query.value(2).toString(), query.value(0));
}

void fattura_rg::mostra_provvigione()
{
    const QVariant id = lineEdit_2->currentData();
    if(!id.isValid())
        return;
    QSqlQuery query = DatabaseSql::selectQueryExec("select provvigione from lista_agenti where id=?",
                                                   QVariantList() << id);
    if(query.next())
        lineEdit_3->setText(QString::number(query.value(0).toDouble(),'f',2));
}

void fattura_rg::nuovo_agente()
{
    agenti *finestra = new agenti(this);
    finestra->setModal(true);
    finestra->nuovo();
    connect(finestra, SIGNAL(save_agent()), this, SLOT(elenco_agenti()));
    finestra->exec();
}

//-------------------------------------------------------------------------
// Scadenze
//-------------------------------------------------------------------------

//Giorni delle rate scritti nel codice della condizione di pagamento (per esempio "RB 30/60 FM")
static QList<int> giorni_delle_rate(const QString &condizione)
{
    static const QRegularExpression ricevuta("^\\s*(?:RB|Ricevuta Bancaria)\\s*(\\d+(?:/\\d+)*)",
                                             QRegularExpression::CaseInsensitiveOption);
    QList<int> giorni;
    const QRegularExpressionMatch trovata = ricevuta.match(condizione);
    if(trovata.hasMatch())
        for(const QString &parte : trovata.captured(1).split('/'))
            giorni << parte.toInt();
    //La finestra ha posto per tre scadenze
    return giorni.mid(0, 3);
}

void fattura_rg::tipo_pagamento()
{
    //Una condizione salvata e non piu' in elenco ha solo la descrizione
    const QString codice = pagam->currentData().toString();
    const QList<int> rateScelte = giorni_delle_rate(codice.isEmpty() ? pagam->currentText() : codice);

    title_scadenze->setVisible(!rateScelte.isEmpty());
    QDateEdit *const date[] = { scadenza_1, scadenza_2, scadenza_3 };
    for(int i = 0; i < 3; ++i){
        date[i]->setVisible(i < rateScelte.size());
        if(i < rateScelte.size()){
            date[i]->setCalendarPopup(true);
            date[i]->setDate(QDate::currentDate().addDays(rateScelte.at(i)));
        }
    }
}

QList<fattura_rg::Rata> fattura_rg::rate() const
{
    QList<Rata> elenco;
    for(const QDateEdit *data : {scadenza_1, scadenza_2, scadenza_3})
        //Conta se la rata e' prevista, anche quando la sua scheda non e' in primo piano
        if(!data->isHidden())
            elenco << Rata{data->date(), 0};

    //Gli importi si dividono in parti uguali: i centesimi di resto vanno sull'ultima
    const double totale = RigheDocumento::numero(totale_2->text());
    double assegnato = 0;
    for(int i = 0; i < elenco.size(); ++i){
        const double parte = i == elenco.size()-1 ? totale - assegnato : totale/elenco.size();
        elenco[i].importo = std::round(parte*100)/100;
        assegnato += elenco[i].importo;
    }
    return elenco;
}

//-------------------------------------------------------------------------
// Salvataggio e riapertura
//-------------------------------------------------------------------------

QList<QWidget*> fattura_rg::campi_mancanti() const
{
    if(pers->currentText().isEmpty() || iban->text().isEmpty() || vis_banca->currentText().isEmpty())
        return QList<QWidget*>() << pers << iban << vis_banca;
    return QList<QWidget*>();
}

QVariantMap fattura_rg::valori_dettaglio() const
{
    QVariantMap valori = SchermataDocumento::valori_dettaglio();
    valori["banca"] = vis_banca->currentText();
    valori["iban"] = iban->text();
    valori["agente"] = lineEdit_2->currentText();
    valori["provvigione"] = RigheDocumento::numero(lineEdit_3->text());

    const QList<Rata> elenco = rate();
    for(int i = 0; i < 3; ++i){
        const QString data = QString("scadenza_%1").arg(i+1), importo = QString("importo_%1").arg(i+1);
        if(i < elenco.size()){
            valori[data] = elenco.at(i).data.toString("yyyy-MM-dd");
            valori[importo] = elenco.at(i).importo;
        }
        else if(elenco.isEmpty()){
            valori[data] = "0000-00-00";
            valori[importo] = 0;
        }
        else{
            valori[data] = QVariant(QVariant::String);
            valori[importo] = QVariant(QVariant::Double);
        }
    }
    return valori;
}

void fattura_rg::carica_dettaglio(const QSqlRecord &dati)
{
    SchermataDocumento::carica_dettaglio(dati);
    scegli(vis_banca, dati.value("banca").toString());
    iban->setText(dati.value("iban").toString());
    scegli(lineEdit_2, dati.value("agente").toString());
    lineEdit_3->setText(dati.value("provvigione").toString());

    //Le scadenze salvate sostituiscono quelle proposte dalla condizione di pagamento
    QDateEdit *const date[] = { scadenza_1, scadenza_2, scadenza_3 };
    for(int i = 0; i < 3; ++i){
        const QDate salvata = dati.value(QString("scadenza_%1").arg(i+1)).toDate();
        if(salvata.isValid())
            date[i]->setDate(salvata);
    }
}

void fattura_rg::dopo_salvataggio(const QSqlRecord &precedente, QStringList *avvisi)
{
    salva_scadenze(precedente, avvisi);
    salva_agente(precedente, avvisi);
}

void fattura_rg::salva_scadenze(const QSqlRecord &precedente, QStringList *avvisi)
{
    const QList<Rata> elenco = rate();

    if(!precedente.isEmpty()){
        //Se nulla e' cambiato restano come sono, comprese le modifiche fatte in Scadenze
        bool cambiate = precedente.value("fornitore").toString() != pers->currentText()
                     || precedente.value("tipo_pagamento").toString() != pagam->currentText()
                     || precedente.value("iban").toString() != iban->text();
        for(int i = 0; i < 3 && !cambiate; ++i){
            const QDate data = precedente.value(QString("scadenza_%1").arg(i+1)).toDate();
            const double importo = precedente.value(QString("importo_%1").arg(i+1)).toDouble();
            cambiate = data != (i < elenco.size() ? elenco.at(i).data : QDate())
                    || std::fabs(importo - (i < elenco.size() ? elenco.at(i).importo : 0)) > 0.005;
        }
        if(!cambiate)
            return;

        const QString documento = " WHERE num_doc=? AND tipo_doc=? AND doc_anno=?";
        const QVariantList chiave = QVariantList() << numero() << tipo_documento() << anno();
        if(DatabaseSql::selectQueryExec("SELECT id FROM scadenze"+documento+" AND flag_sc<>'N'", chiave).next()){
            avvisi->append(tr("Le scadenze di questo documento hanno pagamenti registrati e non sono "
                              "state modificate: controllarle in Scadenze."));
            return;
        }
        DatabaseSql::eliminaQuery("DELETE FROM scadenze"+documento, "scadenze", chiave);
    }

    for(const Rata &rata : elenco)
        DatabaseSql::insertQuery("INSERT INTO scadenze (cliente,tipo_doc,num_doc,doc_anno,data_scadenza,"
                                 "pag_fatt,importo,note_pag,flag_sc,idcliente,idfornitore,banca,iban) "
                                 "VALUES (?,?,?,?,?,?,?,?,'N',?,?,?,?)", "scadenze",
                                 QVariantList() << pers->currentText() << tipo_documento() << numero()
                                 << anno() << rata.data.toString("yyyy-MM-dd")
                                 << pagam->currentText() << rata.importo << lineEdit->text()
                                 << id_cliente().toInt() << id_fornitore().toInt()
                                 << vis_banca->currentText() << iban->text());
}

void fattura_rg::salva_agente(const QSqlRecord &precedente, QStringList *avvisi)
{
    //La voce vuota scelta al posto di un agente lo toglie dal documento
    const QString nome = lineEdit_2->currentText().trimmed();
    const bool tolto = nome.isEmpty() && !precedente.value("agente").toString().trimmed().isEmpty();
    Provvigioni::registra(numero(), anno(), data_fatt->date(), lineEdit_2->currentData(), nome,
                          RigheDocumento::numero(lineEdit_3->text()), tolto, avvisi);
}

void fattura_rg::aggiorna_elenco()
{
    if(fatt_vendita)
        fatt_vendita->lista_prodotti();
    if(form)
        form->reload_all();
}

//-------------------------------------------------------------------------
// Allegati
//-------------------------------------------------------------------------

void fattura_rg::documento_cambiato()
{
    allegatiAggiunti.clear();
    lista_file_2->clear();
    QSqlQuery query = DatabaseSql::selectQueryExec("select nome_file,riga from allegati_fattura where id=? "
                                                   "and anno_ins=? order by riga",
                                                   QVariantList() << numero() << anno());
    while(query.next())
        mostra_allegato(query.value(0).toString(), query.value(1).toInt());
}

void fattura_rg::mostra_allegato(const QString &percorso, int riga)
{
    const QFileInfo file(percorso);
    QListWidgetItem *voce = new QListWidgetItem(lista_file_2);
    voce->setText(file.fileName());
    voce->setIcon(IconFileProvider().icon(file));
    QFont carattere;
    carattere.setPointSize(10);
    voce->setFont(carattere);
    voce->setData(Qt::UserRole, percorso);
    voce->setData(Qt::UserRole+1, riga);
}

void fattura_rg::aggiungi_allegati()
{
    const QStringList percorsi = QFileDialog::getOpenFileNames(this);
    for(const QString &percorso : percorsi){
        QSqlQuery query = DatabaseSql::selectQueryExec("select coalesce(max(riga)+1,0) from allegati_fattura "
                                                       "where id=? and anno_ins=?",
                                                       QVariantList() << numero() << anno());
        const int riga = query.next() ? query.value(0).toInt() : 0;
        try{
            DatabaseSql::insertQuery("INSERT INTO allegati_fattura (id,nome_file,chiave_univoca,riga,anno_ins) "
                                     "VALUES(?,?,?,?,?)", "allegati_fattura",
                                     QVariantList() << numero() << percorso
                                     << QString(percorso.toLatin1().toBase64()) << riga << anno());
        }
        catch(const FabariaException &e)
        {
            Defines::segnalaErrore(e.what());
            return;
        }
        allegatiAggiunti << riga;
        mostra_allegato(percorso, riga);
    }
}

void fattura_rg::elimina_allegato()
{
    QListWidgetItem *voce = lista_file_2->currentItem();
    if(!voce)
        return;
    try{
        DatabaseSql::eliminaQuery("DELETE from allegati_fattura where id=? and anno_ins=? and riga=? "
                                  "and nome_file=?", "allegati_fattura",
                                  QVariantList() << numero() << anno() << voce->data(Qt::UserRole+1)
                                  << voce->data(Qt::UserRole));
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
        return;
    }
    delete voce;
}

//Di una fattura mai salvata si eliminano gli allegati aggiunti
void fattura_rg::scarta_dati()
{
    for(int riga : qAsConst(allegatiAggiunti))
        DatabaseSql::eseguiQuery("DELETE from allegati_fattura where id=? and anno_ins=? and riga=?",
                                 "allegati_fattura", QVariantList() << numero() << anno() << riga);
}
