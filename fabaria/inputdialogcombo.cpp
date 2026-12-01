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
#include "inputdialogcombo.h"
#include "ui_inputdialogcombo.h"
#include "defines.h"
#include "queryexception.h"
#include <QDebug>
#include <QCompleter>
#include "databasesql.h"

using namespace Defines;

InputDialogCombo::InputDialogCombo(QWidget* parent) :
    QDialog(parent),
    ui(new Ui::InputDialogCombo)
{
    ui->setupUi(this);
    setWindowTitle(qApp->translate("InputDialogCombo","Seleziona azienda"));
    connect(ui->button_ok,SIGNAL(clicked()),this,SLOT(accetta()));
    connect(ui->button_cancel,SIGNAL(clicked()),this,SLOT(rifiuta()));
    connect(ui->aziendaCombo,SIGNAL(currentIndexChanged(QString)),this,SLOT(comboString(QString)));
    setCombo();
    cerca();
}

QString InputDialogCombo::getCombo()
{
    return ui->aziendaCombo->currentText();
}

void InputDialogCombo::setCombo()
{
    QSqlQuery Qctrl = DatabaseSql::selectQueryExec("SELECT * FROM azienda");
    QStringList list;
    while(Qctrl.next()) //Se esiste già
    {
         list << Qctrl.value("nome_azienda").toString();
    }
    QCompleter *complete = new QCompleter(list,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    ui->aziendaCombo->setCompleter(complete);
    ui->aziendaCombo->addItems(list);
}

void InputDialogCombo::comboString(QString azienda)
{
     QSqlQuery Qctrl = DatabaseSql::selectQueryExec("SELECT * FROM azienda where nome_azienda='"+Defines::testoSql(azienda)+"'");
    if(Qctrl.next()) //Se esiste già
    {
        setId(Qctrl.value("id").toString());
        setAzienda(azienda);
    }
}

void InputDialogCombo::setId(QString id)
{
    m_id = id;
}

QString InputDialogCombo::getId()
{
    return m_id;
}

QString InputDialogCombo::getAzienda()
{
    return m_azienda;
}

void InputDialogCombo::setAzienda(QString azienda)
{
     m_azienda = azienda;
}

void InputDialogCombo::accetta()
{
    QSqlQuery m_query;
    QString Query;
    m_query = DatabaseSql::selectQueryExec("select id from azienda where predefinito='"+Defines::testoSql(qApp->translate("InputDialogCombo","Predefinito"))+"'");
    if(m_query.isActive()){
        if(m_query.next())
        {
                Query = "UPDATE azienda SET  predefinito='' "
                            "WHERE id='"+Defines::testoSql(m_query.value(0).toString())+"'; UPDATE azienda SET  predefinito='"+Defines::testoSql(qApp->translate("InputDialogCombo","Predefinito"))+"' "
                            "WHERE id='"+Defines::testoSql(getId())+"'";
        }
        else{
        Query = "UPDATE azienda SET  predefinito='"+Defines::testoSql(qApp->translate("InputDialogCombo","Predefinito"))+"'"
                        "WHERE id='"+Defines::testoSql(getId())+"'";
        }
    }
         
    try{
        DatabaseSql::updateQuery(Query, "azienda");
        settingsManager->setGeneralValue("Azienda/id",getId());
        emit SetAzienda(getAzienda());
        }
      catch(const FabariaException &e)
      {
          //Messaggio all'utente; il resto della funzione non va eseguito
          Defines::segnalaErrore(e.what());
          return;
      }
    accept();
}

void InputDialogCombo::rifiuta()
{
    reject();
}

void InputDialogCombo::cerca()
{
        QSqlQuery query;
        if(settingsManager->generalValue("Azienda/id",QVariant()).toString() == "")
            query = DatabaseSql::selectQueryExec("select * from azienda where id='"+Defines::testoSql(getId())+"' and predefinito='"+Defines::testoSql(qApp->translate("InputDialogCombo","Predefinito"))+"' ");
        else
            query = DatabaseSql::selectQueryExec("select * from azienda where id='"+Defines::testoSql(settingsManager->generalValue("Azienda/id",QVariant()).toString())+"' and predefinito='"+Defines::testoSql(qApp->translate("InputDialogCombo","Predefinito"))+"'");
        if(query.isActive())
        {
            if(query.next())
                ui->aziendaCombo->setCurrentText(query.value("nome_azienda").toString());
        }
}

InputDialogCombo::~InputDialogCombo()
{
    delete ui;
}

