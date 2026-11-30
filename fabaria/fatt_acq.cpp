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
#include "elenco_documento.h"
#include "scheda_comune.h"
#include "stampa_comune.h"
#include "ui_fatt_acq.h"
#include "fatt_acq.h"
#include "documenti.h"
#include "tipi_documento.h"
#include "fatt_new.h"
#include <QtGui>
#include <QtSql>
#include "print.h"
#include "articoli.h"
#include "settingsmanager.h"
#include "defines.h"
#include "queryexception.h"
#include "databasesql.h"
QPointer<fatt_acq> fattura_acquisto;

using namespace Defines;
using namespace DatabaseSql;

fatt_acq::fatt_acq(QWidget *parent) :
    QDialog(parent)
{

    fattura_acquisto = this;

    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);



    /*********************************************
     * Connessioni ai diversi metodi
     *********************************************/
    connect(esci,SIGNAL(clicked()),this,SLOT(close()));
    esci->setShortcut(qApp->translate("fatt_acq","Ctrl+E"));
    connect(elimina,SIGNAL(clicked()),this,SLOT(elimina_fatt()));
    elimina->setShortcut(qApp->translate("fatt_acq","Ctrl+D"));
    connect(tab_view,SIGNAL(doubleClicked(QModelIndex)),this,SLOT(aggiorna_fattura()));
    connect(modifica,SIGNAL(clicked()),this,SLOT(aggiorna_fattura()));
    modifica->setShortcut(qApp->translate("fatt_acq","Ctrl+M"));
    connect(stampa,SIGNAL(clicked()),this,SLOT(stampa_fatt()));
    stampa->setShortcut(qApp->translate("fatt_acq","Ctrl+P"));
    connect(Aggiungi,SIGNAL(clicked()),this,SLOT(nuova_fattura()));
    Aggiungi->setShortcut(qApp->translate("fatt_acq","Ctrl+N"));


    id->setVisible(false);
    mod_grid = new QSqlRelationalTableModel;
    mod_grid->setTable("fatture_acq");
    elenco_documento = new ElencoDocumento(Documenti::fatture_acquisto(),
            {tab_view, cerca1, cerca_txt, id, posto_dettaglio}, mod_grid, this);
    SchedaComune::proporzioni(divisore,6,5);
    tab_view->setItemDelegateForColumn(mod_grid->fieldIndex("tipo_fattura"), new DelegatoTipo(tab_view));
    tab_view->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);


    tab_view->setCurrentIndex(tab_view->currentIndex());
    lista();
    salva_fattura();
}

fatt_acq::~fatt_acq()
{
}

void fatt_acq::nuova_fattura(){

    dg_acq = new dialog_fattura_acq(this);
    dg_acq->exec();
}


void fatt_acq::salva_fattura()
{
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "select count(id),coalesce(sum(totale),0) from fatture_acq where anno_ins=?",
                QVariantList() << Documenti::esercizio());
    if(query.next()){
        tot_fatt->setText(query.value(0).toString());
        tot_eur->setText(StampaComune::euro(query.value(1)));
    }
}

void fatt_acq::aggiorna_fattura(){

    if(tab_view->selectionModel()->currentIndex().isValid()){
    QModelIndex modelIndex = tab_view->selectionModel()->currentIndex();
    int riga = modelIndex.row();
    QModelIndex newindex = modelIndex.sibling(riga,0);
    tab_view->setCurrentIndex(newindex);
    agg_fatt(newindex);
    }
    else
    {
        QMessageBox::warning(this,"FabariaGest",qApp->translate("fatt_acq","Seleziona una riga da modificare..."));
    }
}

void fatt_acq::agg_fatt(QModelIndex index){
    if(index.row() < mod_grid->rowCount()){
        const QSqlRecord record = mod_grid->record(index.row());
        fatt_new schermata(this, record.value("tipo_fattura").toString(),SchermataDocumento::Modifica);
        schermata.carica(record.value("id").toInt());
        schermata.exec();
    }
    salva_fattura();
    lista();
}

void fatt_acq::elimina_fatt(){

    if(tab_view->selectionModel()->currentIndex().isValid()){
        if (!id->text().isEmpty())
        {
            // Si controlla che il cd_voce non sia usato in Spese o Budget



                    QMessageBox *box= new QMessageBox(this);
                    box->setWindowTitle("FabariaGest");
                    box->setInformativeText(qApp->translate("fatt_acq","Vuoi eliminare veramente \n il record selezionato?....")
                    +"\n"+qApp->translate("fatt_acq","Il magazzino viene aggiornato di conseguenza."));
                    box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
                    box->setDefaultButton(QMessageBox::Ok);
                    int ret = box->exec();
                    switch(ret){
                    case QMessageBox::Ok:
                         //Close
                         elimina_riga();
                         box->close();
                         break;
                    case QMessageBox::Cancel:
                        //return
                        box->close();
                        break;
                    }


        }
    }
    else{
        QMessageBox::warning(this,"FabariaGest",qApp->translate("fatt_acq","Selezionare una riga da eliminare"));
    }

}

void fatt_acq::elimina_riga(){
    // Se si passano i controlli di cui sopra si procede all'eliminazione

    QStringList avvisi;
    try{
        Documenti::elimina(Documenti::fatture_acquisto(), id->text().toInt(), Documenti::esercizio(), &avvisi);
        id->setText("");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    RigheDocumento::mostraAvvisi(this, avvisi);
    lista();
    salva_fattura();
}



void fatt_acq::lista(){

    mod_grid->setTable("fatture_acq");
    mod_grid->setFilter(elenco_documento->condizione());

    mod_grid->setHeaderData(0,Qt::Horizontal,qApp->translate("fatt_acq","ID"));
    mod_grid->setHeaderData(1,Qt::Horizontal,qApp->translate("fatt_acq","Data"));
    mod_grid->setHeaderData(2,Qt::Horizontal,qApp->translate("fatt_acq","Fornitore"));
    mod_grid->setHeaderData(3,Qt::Horizontal,qApp->translate("fatt_acq","Tipo fattura"));
    mod_grid->setHeaderData(4,Qt::Horizontal,qApp->translate("fatt_acq","Totale"));
    tab_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    tab_view->setSelectionMode(QAbstractItemView::SingleSelection);
    tab_view->setSortingEnabled(true);
    tab_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tab_view->verticalHeader()->hide();
    tab_view->setModel(mod_grid);
    mod_grid->select();
    SchedaComune::leggiTutto(mod_grid);
    elenco_documento->collega();
    tab_view->setColumnHidden(5,true);
    tab_view->setColumnHidden(6,true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("id_fornitore"),true);
    salva_fattura();
}

void fatt_acq::stampa_fatt(){

    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(qApp->translate("fatt_acq","Anteprima di stampa."));
    QIcon icon;
    icon = QIcon::fromTheme("anteprima");
    preview.setWindowIcon(icon);
    connect(&preview,SIGNAL(paintRequested(QPrinter*)),SLOT(preview_view(QPrinter*)));
    preview.exec();
}

void fatt_acq::preview_view(QPrinter *printer){

    Q_UNUSED(printer);
    Stampe *pr = new Stampe();
    pr->stampafattacq(printer,mod_grid);
}
