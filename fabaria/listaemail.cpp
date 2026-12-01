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
#include "listaemail.h"
#include "ui_listaemail.h"
#include "itdelegato.h"
#include "queryexception.h"
#include "settingsmanager.h"
#include "defines.h"
#include "Debug.h"
#include "email_send.h"
#include "databasesql.h"

using namespace Defines;

ListaEmail::ListaEmail(QWidget* parent) :
    QDialog(parent),
    ui(new Ui::ListaEmail)
{
    ui->setupUi(this);
    ui->label_id->setVisible(false);
    ui->id->setVisible(false);
    //Pulsante chiusura finestra di dialogo:
    connect(ui->esci,SIGNAL(clicked()),this,SLOT(close()));
    //Cliccando sulla tabella si cerca automaticamente:
    connect(ui->tableView,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    //Salvataggio dati:
    connect(ui->salva,SIGNAL(clicked()),this,SLOT(salva()));
    //Eliminazione dati:
    connect(ui->elimina,SIGNAL(clicked()),this,SLOT(elimina()));
    //Inserisco le email
    connect(ui->inserisci,SIGNAL(clicked()),this,SLOT(insertEmailInto()));
    //Query mod_grid per riempire la tabella:
    mod_grid = new  QSqlQueryModel;
    nuovo();
    lista();
}

void ListaEmail::aggiorna()
{
    QString query = "UPDATE email SET descrizione='"+Defines::testoSql(ui->email->toPlainText())+"' "
                  "where id='"+Defines::testoSql(ui->id->text())+"'";

    try{
    DatabaseSql::updateQuery(query, "email");
    ui->id->setText("");;
    ui->email->setText("");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    emit insertEmail();
    lista();
    nuovo();
}

void ListaEmail::cerca()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select * from email where id='"+Defines::testoSql(ui->id->text())+"'");

    if(query.next()){
        ui->id->setText(query.value(0).toString());
        ui->email->append(QString(query.value(1).toString()+';').replace("\n"," "));
    }
    else{
        ui->id->setText("");
        ui->email->setPlainText("");
    }
}

void ListaEmail::clickgrid()
{
    QString id_new;
    int riga = ui->tableView->selectionModel()->currentIndex().row();
    QModelIndex index = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(index).toString();
    ui->id->setText(id_new);

    cerca();
}

void ListaEmail::elimina()
{
    QString flag_controllo = "NO";

        if (!ui->id->text().isEmpty())
        {
            QSqlQuery qctrl = DatabaseSql::selectQueryExec("SELECT * FROM email WHERE id='"+Defines::testoSql(ui->id->text())+"'");

            if (qctrl.next()) //Se esito OK inserimento DB
            {
                flag_controllo = "SI";
             }

            if (qctrl.next()) //Se esito OK inserimento DB
            {
                flag_controllo = "SI";
             }

            // Se si passano i controlli di cui sopra si procede all'eliminazione

            QString query;

            query = "DELETE FROM email WHERE id='"+Defines::testoSql(ui->id->text())+"' LIMIT 1";
	    
	    try{
            DatabaseSql::eliminaQuery(query, "email");
            ui->id->setText("");
            ui->email->setText("");
	    }
	    catch(const FabariaException &e)
	    {
	        //Messaggio all'utente; il resto della funzione non va eseguito
	        Defines::segnalaErrore(e.what());
	        return;
	    }
        }
    emit insertEmail();
    lista();
    nuovo();
}

void ListaEmail::inserisci()
{
    QString query = "INSERT INTO email VALUES('"+Defines::testoSql(ui->id->text())+"','"+Defines::testoSql(ui->email->toPlainText())+"')";

    try{
    DatabaseSql::insertQuery(query, "email");
    ui->id->setText("");;
    ui->email->setPlainText("");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    emit insertEmail();
    lista();
    nuovo();
}

void ListaEmail::insertEmailInto()
{
    QString m_mail = ui->email->toPlainText();
    if(m_mail.endsWith(";"))
    {
        m_mail.chop(1);
    }
    if(m_emailSend)
        m_emailSend->cc_email->setText(m_mail.replace("\n"," "));
    close();
}

void ListaEmail::lista()
{
    mod_grid->setQuery("SELECT * FROM email ORDER BY id");
    mod_grid->setHeaderData(0,Qt::Horizontal,qApp->translate("ListaEmail","ID"));
    mod_grid->setHeaderData(1,Qt::Horizontal,qApp->translate("ListaEmail","Email"));
    ui->tableView->setModel(mod_grid);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setSortingEnabled(true);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->verticalHeader()->hide();
    ui->tableView->setColumnHidden(0,true);
    ui->tableView->setAlternatingRowColors(true);

    ui->tableView->setItemDelegateForColumn(2, new coldxdelegato(this));
}

void ListaEmail::nuovo()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select coalesce(max(id),0)+1 from email");
    QString id_cl;
    if(query.next()){
        if(query.value(0).toInt() == 0){
            ui->id->setText("1");
        }
        else{
           id_cl = (query.value(0).toString());
           ui->id->setText(id_cl);
        }
    }
    ui->email->setText("");
}

void ListaEmail::salva()
{
    if(!ui->id->text().isEmpty())
    {
        QSqlQuery qctrl = DatabaseSql::selectQueryExec("select * from email WHERE id='"+Defines::testoSql(ui->id->text())+"'");

        if(qctrl.next())
        {
           aggiorna();
        }
        else{
            inserisci();
        }

    }
    else
    {
       inserisci();
    }
    lista();
}


ListaEmail::~ListaEmail()
{
    delete ui;
}
