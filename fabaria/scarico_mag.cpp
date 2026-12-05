/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo 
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
#include "scheda_comune.h"
#include "elenco_limitato.h"
#include "stampa_comune.h"
#include "esportazione.h"
#include "scarico_mag.h"
#include "ui_scarico_mag.h"
#include "itdelegato.h"
#include "print.h"
#include "defines.h"
#include"queryexception.h"
#include "databasesql.h"

using namespace std;
using namespace Defines;
using namespace QXlsx;

scarico_mag::scarico_mag(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(qApp->translate("scarico_mag","Scarico magazzino"));
    mod_grid = new ElencoLimitato(this);
    //Prima che la tabella abbia il modello, per non leggere l'elenco due volte
    tab_view->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    tab_view->setSortingEnabled(true);
    tab_view->horizontalHeader()->setResizeContentsPrecision(50);
    mod_grid->collegaRicerca(ricerca_rapida, conteggio,
            {"cod_articolo","codbarre","nome_articolo","descrizione","categoria"},
            {"cod_articolo","codbarre","nome_articolo","descrizione","categoria","unita","codice_listino",
             "numero_lotto"});
    connect(new QShortcut(QKeySequence(tr("Ctrl+F")), this), &QShortcut::activated, this, [this](){
        ricerca_rapida->setFocus();
        ricerca_rapida->selectAll();
    });
    connect(tab_view,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    //Esco dalla finestra di dialogo
    connect(pushButton,SIGNAL(clicked()),this,SLOT(close()));
    pushButton->setShortcut(qApp->translate("scarico_mag","Ctrl+E"));
    //Esporto scarico magazzino in csv
    connect(ex_csv,SIGNAL(clicked()),this,SLOT(esporta_csv()));
    ex_csv->setShortcut(qApp->translate("scarico_mag","Ctrl+C"));
    //Esporto scarico magazzino in pdf
    connect(ex_pdf,SIGNAL(clicked()),this,SLOT(esporta_pdf()));
    ex_pdf->setShortcut(qApp->translate("scarico_mag","Ctrl+F"));
    //Stampo la lista scarico magazzino
    connect(pr_st,SIGNAL(clicked()),this,SLOT(stampa_scarico()));
    pr_st->setShortcut(qApp->translate("scarico_mag","Ctrl+P"));
    //Elimino una riga dallo scarico magazzino
    connect(del_rec,SIGNAL(clicked()),this,SLOT(elimina()));
    del_rec->setShortcut(qApp->translate("scarico_mag","Ctrl+D"));
    //Esporta excel scarico magazzino
    connect(esportaexcel,SIGNAL(clicked()),this,SLOT(esporta_excel_scarico()));
    esportaexcel->setShortcut(qApp->translate("scarico_mag","Ctrl+S"));
    quan->setReadOnly(true);
    tot_scar->setReadOnly(true);
    dettagli->setReadOnly(true);
    quan_art();
    lista_prodotti();
    totale_venduto();
}


void scarico_mag::lista_prodotti()
{
    mod_grid->setTable("scarico_mag");
    mod_grid->setHeaderData(0, Qt::Horizontal, qApp->translate("scarico_mag","ID"));
    mod_grid->setHeaderData(1, Qt::Horizontal, qApp->translate("scarico_mag","Codice a barre."));
    mod_grid->setHeaderData(2, Qt::Horizontal, qApp->translate("scarico_mag","Prodotto."));
    mod_grid->setHeaderData(3, Qt::Horizontal, qApp->translate("scarico_mag","Descrizione."));
    mod_grid->setHeaderData(4, Qt::Horizontal,QString::fromUtf8(qApp->translate("scarico_mag","Unità di misura").toStdString().c_str()));
    mod_grid->setHeaderData(5, Qt::Horizontal, qApp->translate("scarico_mag","Prezzo unitario"));
    mod_grid->setHeaderData(6, Qt::Horizontal, qApp->translate("scarico_mag","Prezzo senza iva"));
    mod_grid->setHeaderData(7, Qt::Horizontal, qApp->translate("scarico_mag","Prezzo con iva"));
    mod_grid->setHeaderData(8, Qt::Horizontal, qApp->translate("scarico_mag","Iva"));
    mod_grid->setHeaderData(9, Qt::Horizontal,QString::fromUtf8(qApp->translate("scarico_mag","Quantità").toStdString().c_str()));
    mod_grid->setHeaderData(10, Qt::Horizontal, qApp->translate("scarico_mag","Sconto"));
    mod_grid->setHeaderData(11, Qt::Horizontal, qApp->translate("scarico_mag","Totale"));
    mod_grid->setHeaderData(13, Qt::Horizontal, qApp->translate("scarico_mag","Codice listino"));
    mod_grid->setHeaderData(14, Qt::Horizontal, qApp->translate("scarico_mag","Categoria"));
    mod_grid->setHeaderData(16,Qt::Horizontal,qApp->translate("scarico_mag","Lotto"));
    mod_grid->setHeaderData(17,Qt::Horizontal,qApp->translate("scarico_mag","Scadenza lotto"));
    tab_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    tab_view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tab_view->setSelectionMode(QAbstractItemView::SingleSelection);
    tab_view->setEditTriggers(QAbstractItemView::NoEditTriggers);

    tab_view->verticalHeader()->hide();
    tab_view->setModel(mod_grid);
    mod_grid->setSort(tab_view->horizontalHeader()->sortIndicatorSection(),
                      tab_view->horizontalHeader()->sortIndicatorOrder());
    mod_grid->rileggi();
    tab_view->setColumnHidden(12,true);
    tab_view->setColumnHidden(15,true);
    tab_view->setAlternatingRowColors(true);

    tab_view->setItemDelegateForColumn(14, new coldxdelegato(this));
}


void scarico_mag::clickgrid()
{
    QString id_new;
    int riga = tab_view->selectionModel()->currentIndex().row();
    QModelIndex elemento = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(elemento).toString();
    cerca();
}

void scarico_mag::cerca()
{
	QSqlQuery query;
	QString cod_articolo = mod_grid->data(mod_grid->index(tab_view->selectionModel()->currentIndex().row(),0),Qt::DisplayRole).toString();
	query = DatabaseSql::selectQueryExec("SELECT * FROM scarico_mag where cod_articolo='"+Defines::testoSql(cod_articolo)+"'");
	
        if (query.next())
        {

            dettagli->setText(qApp->translate("scarico_mag","Id: ")+query.value(0).toString()+"\n"+
                              qApp->translate("scarico_mag","Codice a barre: ")+query.value(1).toString()+"\n"+
                              qApp->translate("scarico_mag","Nome prodotto: ")+query.value(2).toString()+"\n"+
                              qApp->translate("scarico_mag","Descrizione: ")+query.value(3).toString()+"\n"+
                              QString::fromUtf8(qApp->translate("scarico_mag","Unità di misura: ").toStdString().c_str())+query.value(4).toString()+"\n"+
                              qApp->translate("scarico_mag","Prezzo unitario: ")+QString::fromUtf8("\u20AC")+" "+query.value(5).toString()+"\n"+
                              qApp->translate("scarico_mag","Prezzo senza iva: ")+QString::fromUtf8("\u20AC")+" "+query.value(6).toString()+"\n"+
                              qApp->translate("scarico_mag","Aliquota IVA: ")+query.value(8).toString()+"%\n"+
                              QString::fromUtf8(qApp->translate("scarico_mag","Quantità: ").toStdString().c_str())+query.value(9).toString()+"\n"+
                              qApp->translate("scarico_mag","Sconto: ")+QString::fromUtf8("\u20AC")+" "+query.value(10).toString()+"\n"+
                              qApp->translate("scarico_mag","Totale: ")+QString::fromUtf8("\u20AC")+" "+query.value(11).toString()+"\n"+
                             qApp->translate("scarico_mag","Categoria: ")+query.value(14).toString()+"\n"+
                             qApp->translate("scarico_mag","Tipo di listino: ")+query.value(13).toString());

        }
        else
        {
            // Elemento non trovato, pulizia campi di immissione
             QMessageBox::warning(this,"Fabaria Gest",qApp->translate("scarico_mag","Attenzione devi cliccare su ID articolo"));
        }
}



void scarico_mag::quan_art()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT SUM(quantita) from scarico_mag");

    if(query.next()){
        quan->setText(QString::fromUtf8("N°  ")+StampaComune::numero(query.value(0)));
    }
    else{
        QMessageBox::warning(this,"Fabaria Gest",QString::fromUtf8(qApp->translate("scarico_mag","Impossibile instanziare la quantità di articoli non presenti in magazzino...").toStdString().c_str()));
    }
}

void scarico_mag::totale_venduto()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT SUM(totale) from scarico_mag");

    if(query.next()){
        tot_scar->setText(StampaComune::euro(query.value(0)));
    }
    else{
        QMessageBox::warning(this,"Fabaria Gest",QString::fromUtf8(qApp->translate("scarico_mag","Impossibile instanziare il prezzo totale degli articoli non presenti in magazzino...").toStdString().c_str()));
    }
}

void scarico_mag::esporta_csv()
{
    QList<int> colonne;
    for(int c = 0; c < mod_grid->columnCount(); ++c)
        if(!tab_view->isColumnHidden(c))
            colonne << c;
    Esportazione::csv(this, mod_grid, colonne, Esportazione::titoli(mod_grid));
}

void scarico_mag::esporta_pdf()
{
    Esportazione::pdf(this, mod_grid, [](QPrinter *p, ElencoLimitato *righe){
        Stampe stampe;
        stampe.esporta_scarico(p, righe);
    });
}

void scarico_mag::elimina()
{
    elimina_record_prodotti();
}

void scarico_mag::elimina_record_prodotti()
{

    if(tab_view->selectionModel()->currentIndex().isValid()){
	QString cod_articolo = mod_grid->data(mod_grid->index(tab_view->selectionModel()->currentIndex().row(),0),Qt::DisplayRole).toString();

            QMessageBox *box= new QMessageBox(this);
            box->setWindowTitle("Fabaria gest");
            box->setInformativeText(qApp->translate("scarico_mag","Vuoi eliminare veramente \n il record selezionato?...."));
            box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
            box->setDefaultButton(QMessageBox::Ok);
            int ret = box->exec();
            switch(ret){
            case QMessageBox::Ok:
                 //Close
                 elimina_riga_prodotti();
                 box->close();
                 break;
            case QMessageBox::Cancel:
                //return
                box->close();
                break;
            }
    }
    else{
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("scarico_mag","Selezionare una riga da eliminare..."));
    }
}

void scarico_mag::elimina_riga_prodotti()
{
    QString query;
    QString cod_articolo = mod_grid->data(mod_grid->index(tab_view->selectionModel()->currentIndex().row(),0),Qt::DisplayRole).toString();
    query = "DELETE FROM scarico_mag where cod_articolo='"+Defines::testoSql(cod_articolo)+"' LIMIT 1";
    
    try{
    DatabaseSql::eliminaQuery(query, "scarico_mag");
    lista_prodotti();
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    quan_art();
    totale_venduto();
}



void scarico_mag::stampa_scarico()
{
    Esportazione::anteprima(this, mod_grid, qApp->translate("scarico_mag","Anteprima di stampa."),
                            [](QPrinter *p, ElencoLimitato *righe){
        Stampe stampe;
        stampe.esporta_scarico(p, righe);
    });
}

void scarico_mag::esporta_excel_scarico()
{
    Esportazione::excel(this, mod_grid, Esportazione::titoli(mod_grid));
}

scarico_mag::~scarico_mag()
{
    //delete ui;
}
