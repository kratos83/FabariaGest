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
#include "iva.h"
#include "ui_iva.h"
#include <QMessageBox>
#include <QDebug>
#include <QtSql/QtSql>
#include "itdelegato.h"
#include "queryexception.h"
#include "defines.h"
#include "databasesql.h"
#include "fatturapa.h"

using namespace Defines;

iva::iva(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    
    //Esco dalla finestra di dialogo dell'iva
    connect(esci_iva,SIGNAL(clicked()),this,SLOT(close()));
    esci_iva->setShortcut(qApp->translate("iva","Ctrl+E"));
    
    connect(list_view, SIGNAL(clicked(QModelIndex)), this, SLOT(clickgrid()));
    connect(lineEdit, SIGNAL(textChanged(QString)), this, SLOT(ctrlkey()));
    
    //Salvo e aggiorno l'iva
    connect(agg_iva,SIGNAL(clicked()),this,SLOT(aggiungi_iva()));
    agg_iva->setShortcut(qApp->translate("iva","Ctrl+S"));
    
    //Elimino l'iva
    connect(del_iva,SIGNAL(clicked()),this,SLOT(delete_iva()));
    del_iva->setShortcut(qApp->translate("iva","Ctrl+D"));
    
    //Nuova ova
    connect(nuovo_b,SIGNAL(clicked()),this,SLOT(nuovo()));
    nuovo_b->setShortcut(qApp->translate("iva","Ctrl+N"));
    
    natura->addItem(tr("Nessuna"),QString(""));
    for(const FatturaPA::Voce &voce : FatturaPA::nature())
        natura->addItem(voce.codice+" - "+voce.descrizione,voce.codice);
    natura->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    natura->setMinimumContentsLength(20);

    lineEdit->setEnabled(false);
    mod_grid = new QSqlQueryModel;
    lista();
    nuovo();
    SchedaComune::ricercaRapida(this,list_view);
}

iva::~iva()
{
}

void iva::nuovo(){

    clear_text();
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    riservato.scrivi(lineEdit);
}

void iva::lista(){

    mod_grid->setQuery("select id,iva,descrizione,natura from aliquota order by id");
    mod_grid->setHeaderData(0, Qt::Horizontal, qApp->translate("iva","ID"));
    mod_grid->setHeaderData(1, Qt::Horizontal, qApp->translate("iva","Iva"));
    mod_grid->setHeaderData(2, Qt::Horizontal, qApp->translate("iva","Descizione."));
    mod_grid->setHeaderData(3, Qt::Horizontal, tr("Natura"));

    list_view->setModel(mod_grid);

    list_view->setColumnWidth(0, 60);
    list_view->setColumnWidth(1, 100);
    list_view->setColumnWidth(2, 150);

    list_view->setAlternatingRowColors(true);

     list_view->setItemDelegateForColumn(2, new coldxdelegato(this));

}

void iva::clickgrid(){
    riservato.lascia();
    QString id_new;
    int riga = list_view->currentIndex().row();
    QModelIndex elemento = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(elemento).toString();
    lineEdit->setText(id_new);

    cerca();
}

void iva::aggiungi_iva(){
    if(!riservato.conferma(lineEdit))
        return;

    if(lineEdit->text() == ""){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("iva","Inserisci correttamente i dati"));
    }
    else{
         QSqlQuery Qctrl;
         if(!lineEdit->text().isEmpty()){
         Qctrl = DatabaseSql::selectQueryExec("SELECT * FROM aliquota WHERE id = '"+Defines::testoSql(lineEdit->text())+"'");

         if (Qctrl.next()) //Se esiste già
         {
            aggiorna();
         }
         else //Se invece non esiste il record..
         {
            inserisci();
         }
         }
         else{
             inserisci();
         }
    }
    lista();

}

void iva::aggiorna(){

    QString Query;

    Query = "UPDATE aliquota SET descrizione ='"+Defines::testoSql(textEdit->toPlainText())+"', iva = '"+Defines::testoSql(lineEdit_2->text())+"', "
                  "natura = '"+Defines::testoSql(natura->currentData().toString())+"', "
                  "riferimento_normativo = '"+Defines::testoSql(norma->text())+"' "
                  "WHERE id = '"+Defines::testoSql(lineEdit->text())+"'";
    
    try{
    DatabaseSql::updateQuery(Query, "aliquota");
    clear_text();
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    lista();
    nuovo();
    emit add_iva();
}

void iva::inserisci(){

    QString Query = "INSERT INTO aliquota(id,iva,descrizione,natura,riferimento_normativo) "
                  " VALUES ('"+Defines::testoSql(lineEdit->text())+"','"+Defines::testoSql(lineEdit_2->text())+"','"+Defines::testoSql(textEdit->toPlainText())+"','"
                  +Defines::testoSql(natura->currentData().toString())+"','"+Defines::testoSql(norma->text())+"')";

    try{
    DatabaseSql::insertQuery(Query, "aliquota");
    riservato.concluso();
    clear_text();
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
     lista();
     nuovo();
     emit add_iva();
    //Fine Tentativo di inserimento
}

void iva::delete_iva(){

    if(!list_view->selectionModel()->currentIndex().isValid()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("iva","Selezionare una riga da eliminare..."));
    }
     else if (!lineEdit->text().isEmpty())
        {

            QString query;

            query = "DELETE FROM aliquota WHERE id = '"+Defines::testoSql(lineEdit->text())+"'";

            try{
              DatabaseSql::eliminaQuery(query, "aliquota");
              clear_text();
	      }
	      catch(const FabariaException &e)
	      {
	          //Messaggio all'utente; il resto della funzione non va eseguito
	          Defines::segnalaErrore(e.what());
	          return;
	      }
        }
	lista();
    nuovo();
    emit add_iva();
}

void iva::cerca(){

	QSqlQuery query = DatabaseSql::selectQueryExec("SELECT * FROM aliquota WHERE id = '"+Defines::testoSql(lineEdit->text())+"'");

        if (query.next())
        {
            lineEdit_2->setText(query.value(1).toString());
            textEdit->setText(query.value(2).toString());
            natura->setCurrentIndex(qMax(0,natura->findData(query.value("natura").toString())));
            norma->setText(query.value("riferimento_normativo").toString());
        }
        else
        {
            lineEdit_2->setText("");
            textEdit->setText("");

        }
}

void iva::ctrlkey(){

    if (lineEdit->text().length()==3)
        {
           iva::cerca();

        } else
        {
            lineEdit_2->setText("");
            textEdit->setText("");

        }
}

void iva::clear_text()
{
    natura->setCurrentIndex(0);
    norma->clear();
    lineEdit->clear();
    lineEdit_2->clear();
    textEdit->clear();
}

void iva::done(int esito)
{
    riservato.lascia();
    QDialog::done(esito);
}
