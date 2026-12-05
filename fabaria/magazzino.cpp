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
#include "magazzino.h"
#include "ui_magazzino.h"
#include "itdelegato.h"
#include "queryexception.h"
#include "defines.h"
#include "databasesql.h"

using namespace Defines;

Magazzino::Magazzino(QWidget* parent) :
    QDialog(parent),
    ui(new Ui::Magazzino)
{
    ui->setupUi(this);
    setWindowTitle(qApp->translate("Magazzino","Gestisci magazzino"));
    connect(ui->nuovo,SIGNAL(clicked()),this,SLOT(nuovo()));
    connect(ui->save_magazzino,SIGNAL(clicked()),this,SLOT(clicca()));
    connect(ui->predefinito,SIGNAL(clicked()),this,SLOT(Magazzinopredefinito()));
    connect(ui->tableView,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    connect(ui->elimina,SIGNAL(clicked()),this,SLOT(elimina()));
    mod_grid = new QSqlQueryModel(this);
    manager = new SettingsManager;
    cerca();
    lista();
    nuovo();
    SchedaComune::ricercaRapida(this,ui->tableView);
}

Magazzino::~Magazzino()
{
    delete ui;
}

void Magazzino::aggiorna()
{
     QString Query = "UPDATE magazzino SET descrizione='"+Defines::testoSql(ui->lineMagazzino->text())+"', predefinito='' "
                      "WHERE id='"+Defines::testoSql(ui->id->text())+"'";
     
    try{
        DatabaseSql::updateQuery(Query, "magazzino");
        messaggioMagazzino();
        cerca();
        }
      catch(const FabariaException &e)
      {
          //Messaggio all'utente; il resto della funzione non va eseguito
          Defines::segnalaErrore(e.what());
          return;
      }
      lista();
      emit add_magazzino();
}

void Magazzino::cerca()
{
     QSqlQuery query;
        if(manager->generalValue("Magazzino/id",QVariant()).toString() == "")
            query = DatabaseSql::selectQueryExec("select * from magazzino where id='"+Defines::testoSql(ui->id->text())+"' and predefinito='Predefinito' ");
        else
            query = DatabaseSql::selectQueryExec("select * from magazzino where id='"+Defines::testoSql(manager->generalValue("Magazzino/id",QVariant()).toString())+"' and predefinito='Predefinito' ");

        if(query.next()){
            ui->id->setText(query.value(0).toString());
            ui->lineMagazzino->setText(query.value(1).toString());
        }
}

void Magazzino::cerca_query()
{
     QSqlQuery query = DatabaseSql::selectQueryExec("select * from magazzino where id='"+Defines::testoSql(ui->id->text())+"'");

        if(query.next()){
            ui->id->setText(query.value(0).toString());
            ui->lineMagazzino->setText(query.value(1).toString());
        }
}

 void Magazzino::clearText()
{
    ui->id->clear();
    ui->lineMagazzino->clear();
}

void Magazzino::clicca()
{
    if(!riservato.conferma(ui->id))
        return;
     if(ui->id->text() == ""){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("Magazzino","Inserisci correttamente i dati"));
    }
    else{
        QSqlQuery querys;
        if(!ui->id->text().isEmpty()){

        querys = DatabaseSql::selectQueryExec("select id from magazzino where id='"+Defines::testoSql(ui->id->text())+"'");
        try{
        if(querys.next()){
            aggiorna();
        }
        else{
            inserisci();
        }
        }
        catch(const FabariaException &e)
        {
            //Messaggio all'utente; il resto della funzione non va eseguito
            Defines::segnalaErrore(e.what());
            return;
        }
        }
    }
}

void Magazzino::clickgrid()
{
    riservato.lascia();
     QString id_new;
    int riga = ui->tableView->selectionModel()->currentIndex().row();
    QModelIndex elemento = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(elemento).toString();
    ui->id->setText(id_new);

    cerca_query();
}

void Magazzino::elimina()
{
     QString flag_controllo = "NO";

        if (!ui->lineMagazzino->text().isEmpty())
        {

            QSqlQuery qctrl = DatabaseSql::selectQueryExec("SELECT * FROM magazzino where id='"+Defines::testoSql(ui->id->text())+"'");
	  try{
            if (qctrl.next()) //Se esito OK inserimento DB
            {
                flag_controllo = "SI";
             }

            if (qctrl.next()) //Se esito OK inserimento DB
            {
                flag_controllo = "SI";
                LOG_FILE(qApp->translate("Magazzino","Impossibile eliminare dato magazzino"),LOG_WARNING_ALL,QIODevice::Append);
                LOG_FILE(qApp->translate("Magazzino","Impossibile eliminare dato magazzino poichè predefinita"),LOG_WARNING_ALL,QIODevice::Append);
                throw InvalidQuery(qApp->translate("Magazzino","Impossibile eliminare dato magazzino poichè predefinita").toStdString());
                    return;
             }

            // Se si passano i controlli di cui sopra si procede all'eliminazione

            QString query;

            query = "DELETE FROM magazzino WHERE id ='"+Defines::testoSql(ui->id->text())+"' LIMIT 1";

            DatabaseSql::eliminaQuery(query, "magazzino");
            clearText();
	  }
	  catch(const FabariaException &e)
	  {
	      //Messaggio all'utente; il resto della funzione non va eseguito
	      Defines::segnalaErrore(e.what());
	      return;
	  }
        }
        lista();
        emit add_magazzino();
}

void Magazzino::inserisci()
{
    QString query = "INSERT INTO magazzino VALUES ('"+Defines::testoSql(ui->id->text())+"','"+Defines::testoSql(ui->lineMagazzino->text())+"','')";

    try{
        DatabaseSql::insertQuery(query, "magazzino");
        riservato.concluso();
        messaggioMagazzino();
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    lista();
    emit add_magazzino();
}

void Magazzino::lista()
{
    mod_grid->setQuery("SELECT * FROM magazzino ORDER BY id");
     mod_grid->setHeaderData(0, Qt::Horizontal, qApp->translate("Magazzino","ID"));
    mod_grid->setHeaderData(1, Qt::Horizontal, qApp->translate("Magazzino","Magazzino"));
    mod_grid->setHeaderData(2, Qt::Horizontal, qApp->translate("Magazzino","Predefinito"));

    ui->tableView->setModel(mod_grid);

    ui->tableView->setColumnWidth(0, 95);
    ui->tableView->setColumnWidth(1, 100);
    ui->tableView->setColumnWidth(2, 150);
    
    ui->tableView->setAlternatingRowColors(true);

    ui->tableView->setItemDelegateForColumn(3, new coldxdelegato(this));
}

void Magazzino::Magazzinopredefinito()
{
     QSqlQuery m_query;
     QString Query;
    m_query = DatabaseSql::selectQueryExec("select id from magazzino where predefinito='"+Defines::testoSql(qApp->translate("Magazzino","Predefinito"))+"'");
    if(m_query.isActive()){
        if(m_query.next())
        {
                Query = "UPDATE magazzino SET  predefinito='' "
                            "WHERE id='"+Defines::testoSql(m_query.value(0).toString())+"'; UPDATE magazzino SET  predefinito='"+Defines::testoSql(qApp->translate("Magazzino","Predefinito"))+"' "
                            "WHERE id='"+Defines::testoSql(ui->id->text())+"'";
        }
        else{
        Query = "UPDATE magazzino SET  predefinito='"+Defines::testoSql(qApp->translate("Magazzino","Predefinito"))+"'"
                        "WHERE id='"+Defines::testoSql(ui->id->text())+"'";
        }
    }
         
    try{
        DatabaseSql::updateQuery(Query, "magazzino");
        manager->setGeneralValue("Magazzino/id",ui->id->text());
        manager->setGeneralValue("Magazzino/nome",ui->lineMagazzino->text());
        }
      catch(const FabariaException &e)
      {
          //Messaggio all'utente; il resto della funzione non va eseguito
          Defines::segnalaErrore(e.what());
          return;
      }
    lista();
    cerca();
}

void Magazzino::messaggioMagazzino()
{
    QMessageBox *box= new QMessageBox(this);
    box->setWindowTitle("FabariaGest");
    box->setText(qApp->translate("Magazzino","Magazzino predefinito"));
    box->setInformativeText(QString(qApp->translate("Magazzino","Vuoi rendere predefinito il magazzino ")+ui->lineMagazzino->text()+qApp->translate("Magazzino"," inserito?").toStdString().c_str()));
    box->setIcon(QMessageBox::Information);
    box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    box->setDefaultButton(QMessageBox::Ok);
    int ret = box->exec();
    switch(ret){
        case QMessageBox::Ok:{
                Magazzinopredefinito();
                cerca();
                break;
        }
        case QMessageBox::Cancel:
                return;
                break;
    }
}

void Magazzino::nuovo()
{
    clearText();
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    riservato.scrivi(ui->id);
}

void Magazzino::done(int esito)
{
    riservato.lascia();
    QDialog::done(esito);
}
