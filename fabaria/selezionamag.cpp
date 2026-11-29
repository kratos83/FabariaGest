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

#include "selezionamag.h"
#include "ui_selezionamag.h"
#include "defines.h"
#include "queryexception.h"
#include <QDebug>
#include <QCompleter>
#include "databasesql.h"

using namespace Defines;

SelezionaMag::SelezionaMag(QWidget* parent) :
    QDialog(parent),
    ui(new Ui::SelezionaMag)
{
    ui->setupUi(this);
    setWindowTitle(qApp->translate("SelezionaMag","Seleziona magazzino"));
    connect(ui->button_ok,SIGNAL(clicked()),this,SLOT(accetta()));
    connect(ui->button_cancel,SIGNAL(clicked()),this,SLOT(rifiuta()));
    connect(ui->magCombo,SIGNAL(currentIndexChanged(QString)),this,SLOT(comboString(QString)));
    setCombo();
    cerca();
}

void SelezionaMag::accetta()
{
    QSqlQuery m_query;
    QString Query;
    m_query = DatabaseSql::selectQueryExec("select id from magazzino where predefinito='"+Defines::testoSql(qApp->translate("SelezionaMag","Predefinito"))+"'");
    if(m_query.isActive()){
        if(m_query.next())
        {
                Query = "UPDATE magazzino SET  predefinito='' "
                            "WHERE id='"+Defines::testoSql(m_query.value(0).toString())+"'; UPDATE magazzino SET  predefinito='"+Defines::testoSql(qApp->translate("SelezionaMag","Predefinito"))+"' "
                            "WHERE id='"+Defines::testoSql(getId())+"'";
        }
        else{
        Query = "UPDATE magazzino SET  predefinito='"+Defines::testoSql(qApp->translate("SelezionaMag","Predefinito"))+"' "
                        "WHERE id='"+Defines::testoSql(getId())+"'";
        }
    }
         
    try{
        DatabaseSql::updateQuery(Query, "magazzino");
        settingsManager->setGeneralValue("Magazzino/id",getId());
        }
      catch(const FabariaException &e)
      {
          //Messaggio all'utente; il resto della funzione non va eseguito
          Defines::segnalaErrore(e.what());
          return;
      }
    accept();
}

void SelezionaMag::cerca()
{
    QSqlQuery query;
        if(settingsManager->generalValue("Magazzino/id",QVariant()).toString() == "")
            query = DatabaseSql::selectQueryExec("select * from magazzino where id='"+Defines::testoSql(getId())+"' and predefinito='"+Defines::testoSql(qApp->translate("SelezionaMag","Predefinito"))+"'");
        else
            query = DatabaseSql::selectQueryExec("select * from magazzino where id='"+Defines::testoSql(settingsManager->generalValue("Magazzino/id",QVariant()).toString())+"' and predefinito='"+Defines::testoSql(qApp->translate("SelezionaMag","Predefinito"))+"' ");
        if(query.isActive())
        {
            if(query.next())
                ui->magCombo->setCurrentText(query.value("descrizione").toString());
        }
}

void SelezionaMag::comboString(QString mag)
{
    QSqlQuery Qctrl = DatabaseSql::selectQueryExec("SELECT * FROM magazzino where descrizione='"+Defines::testoSql(mag)+"'");
    if(Qctrl.next()) //Se esiste già
    {
        setId(Qctrl.value("id").toString());
    }
}

QString SelezionaMag::getCombo()
{
    return ui->magCombo->currentText();
}

QString SelezionaMag::getId()
{
    return m_id;
}

void SelezionaMag::rifiuta()
{
    reject();
}

void SelezionaMag::setCombo()
{
    QSqlQuery Qctrl = DatabaseSql::selectQueryExec("SELECT * FROM magazzino");
    QStringList list;
    while(Qctrl.next()) //Se esiste già
    {
         list << Qctrl.value("descrizione").toString();
    }
    QCompleter *complete = new QCompleter(list,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    ui->magCombo->setCompleter(complete);
    ui->magCombo->addItems(list);
}

void SelezionaMag::setId(QString id)
{
     m_id = id;
}

SelezionaMag::~SelezionaMag()
{
    delete ui;
}



