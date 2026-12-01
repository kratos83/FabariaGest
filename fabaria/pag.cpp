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
#include "pag.h"
#include "ui_pag.h"
#include "itdelegato.h"
#include <QtSql>
#include <QMessageBox>
#include "defines.h"
#include "queryexception.h"
#include "databasesql.h"
#include "fatturapa.h"

using namespace Defines;

pag::pag(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    //Esci dalla finestra di dialogo
    connect(esci,SIGNAL(clicked()),this,SLOT(close()));
    esci->setShortcut(tr("Ctrl+E"));
    connect(tableView,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    //Elimino i pagamenti
    connect(del,SIGNAL(clicked()),this,SLOT(elimina()));
    del->setShortcut(tr("Ctrl+D"));
    //Nuovo pagamento
    connect(nuovo,SIGNAL(clicked()),this,SLOT(nuovo_id()));
    nuovo->setShortcut(tr("Ctrl+N"));
    //Salvo il pagamento
    connect(save,SIGNAL(clicked()),this,SLOT(clicca()));
    save->setShortcut(tr("Ctrl+S"));
    
    modalita_fe->addItem(tr("Dedotta dalla descrizione"),QString(""));
    for(const FatturaPA::Voce &voce : FatturaPA::modalitaPagamento())
        modalita_fe->addItem(voce.codice+" - "+voce.descrizione,voce.codice);

    mod_grid = new QSqlQueryModel(this);
    lista();
    nuovo_id();
    SchedaComune::ricercaRapida(this,tableView);
}

void pag::nuovo_id(){

    codice->setText("");
    textEdit->setPlainText("");
    textEdit_2->setPlainText("");

}

void pag::clicca(){

    if(codice->text() == ""){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("pag","Inserisci correttamente i dati"));
    }
    else{
    QSqlQuery Qctrl = DatabaseSql::selectQueryExec("SELECT * FROM pagam WHERE codice = '"+Defines::testoSql(codice->text())+"'");

    if (Qctrl.next()) //Se esiste già
    {
        QString Query;

        Query = "UPDATE pagam SET descrizione='"+Defines::testoSql(textEdit->toPlainText())+"', note_fattura='"+Defines::testoSql(textEdit_2->toPlainText())+"', "
                "modalita_fe='"+Defines::testoSql(modalita_fe->currentData().toString())+"' "
                      "WHERE codice = '"+Defines::testoSql(codice->text())+"'";

	try{
        DatabaseSql::updateQuery(Query, "pagam");
        nuovo_id();
        }
        catch(const FabariaException &e)
        {
            //Messaggio all'utente; il resto della funzione non va eseguito
            Defines::segnalaErrore(e.what());
            return;
        }
    }	
    else
        {
         inserisci();
        }
    }
        lista();
}

void pag::clickgrid(){

    QString id_new;
    int riga = tableView->selectionModel()->currentIndex().row();
    QModelIndex index = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(index).toString();
    codice->setText(id_new);

    cerca();
}

void pag::lista(){

    mod_grid->setQuery("select * from pagam order by codice");
    mod_grid->setHeaderData(0,Qt::Horizontal, qApp->translate("pag","Codice"));
    mod_grid->setHeaderData(1,Qt::Horizontal, qApp->translate("pag","Descrizione"));
    mod_grid->setHeaderData(2,Qt::Horizontal, qApp->translate("pag","Nota su Fattura"));

    tableView->setModel(mod_grid);

    tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    tableView->setAlternatingRowColors(true);

    tableView->setItemDelegateForColumn(3,new coldxdelegato(this));

}

void pag::cerca(){

    QSqlQuery query = DatabaseSql::selectQueryExec("select * from pagam where codice='"+Defines::testoSql(codice->text())+"'");

    if(query.next()){
        codice->setText(query.value(0).toString());
        textEdit->setText(query.value(1).toString());
        textEdit_2->setText(query.value(2).toString());
        modalita_fe->setCurrentIndex(qMax(0,modalita_fe->findData(query.value("modalita_fe").toString())));
    }
    else{
        nuovo_id();
    }
}

void pag::elimina(){

    if(!tableView->selectionModel()->currentIndex().isValid()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("pag","Selezionare una riga da eliminare..."));
    }
     else if (!codice->text().isEmpty())
        {
            QString query;
	    
            query = "DELETE FROM pagam WHERE codice = '"+Defines::testoSql(codice->text())+"'";

	  try{
            DatabaseSql::eliminaQuery(query, "pagam");
            nuovo_id();
	    }
	    catch(const FabariaException &e)
	    {
	        //Messaggio all'utente; il resto della funzione non va eseguito
	        Defines::segnalaErrore(e.what());
	        return;
	    }
        }

       lista();

}

void pag::inserisci(){

    QString query = "INSERT INTO pagam(codice,descrizione,note_fattura,modalita_fe) "
                  "VALUES('"+Defines::testoSql(codice->text())+"','"+Defines::testoSql(textEdit->toPlainText())+"','"+Defines::testoSql(textEdit_2->toPlainText())+"','"
                  +Defines::testoSql(modalita_fe->currentData().toString())+"')";

    try{
    DatabaseSql::insertQuery(query, "pagam");
    nuovo_id();
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    lista();
    nuovo_id();
}

pag::~pag()
{
}
