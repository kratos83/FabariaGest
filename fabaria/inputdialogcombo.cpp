/*
 * <one line to give the library's name and an idea of what it does.>
 * Copyright (C) 2017  angelo <email>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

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

