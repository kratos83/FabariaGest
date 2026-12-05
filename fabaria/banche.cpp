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
#include "banche.h"
#include "ui_banche.h"
#include "itdelegato.h"
#include <QMessageBox>
#include <QtGui>
#include "settingsmanager.h"
#include "defines.h"
#include "queryexception.h"
#include "Debug.h"
#include <QCompleter>
#include "databasesql.h"
#include "print.h"

using namespace Defines;
using namespace DatabaseSql;

banche::banche(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    connect(esci,SIGNAL(clicked()),this,SLOT(close()));
    connect(nuovo_b,SIGNAL(clicked()),this,SLOT(nuovo()));
    connect(modifica,SIGNAL(clicked()),this,SLOT(clicca()));
    connect(salva,SIGNAL(clicked()),this,SLOT(inserisci()));
    connect(elimina_b,SIGNAL(clicked()),this,SLOT(elimina()));
    connect(tableView,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    connect(pdf_ex,SIGNAL(clicked()),this,SLOT(esporta_pdf()));
    //Leggo il cap
    m_cap = cap->addAction(QIcon::fromTheme("cerca"),QLineEdit::TrailingPosition);
    m_cap->setToolTip(qApp->translate("azienda","Seleziona cap"));
    m_cap->setCheckable(true);
    m_cap->setChecked(false);
    connect(m_cap,&QAction::toggled,this,&banche::inst_cap);

    //Leggo la città
    m_comuni = citta->addAction(QIcon::fromTheme("cerca"),QLineEdit::TrailingPosition);
    m_comuni->setToolTip(qApp->translate("azienda","Seleziona località"));
    m_comuni->setCheckable(true);
    m_comuni->setChecked(false);
    connect(m_comuni,&QAction::toggled,this,&banche::instPaese);
    model = new QSqlRelationalTableModel();

    lista();
    nuovo();
    SchedaComune::ricercaRapida(this,tableView);
}

void banche::nuovo(){
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    riservato.scrivi(id);
    iban->clear();
    banca->clear();
    cap->clear();
    citta->clear();
    indirizzo->clear();
}

void banche::clearText()
{
    id->clear();
    iban->clear();
    banca->clear();
    cap->clear();
    citta->clear();
    indirizzo->clear();
}

void banche::clicca(){

    if(id->text() == ""){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("banche","Inserisci correttamente i dati"));
    }
    else{
        updateQuery("UPDATE banca SET iban='"+Defines::testoSql(iban->text())+"', nome_banca ='"+Defines::testoSql(banca->text())+"', cap='"+Defines::testoSql(cap->text())+"', comune='"+Defines::testoSql(citta->text())+"', indirizzo='"+Defines::testoSql(indirizzo->text())+"' "
                    " where id='"+Defines::testoSql(id->text())+"'","banca");
        
        lista();
        nuovo();
        emit banca_add();
    }
}

void banche::inserisci(){
    if(!riservato.conferma(id))
        return;

    if(id->text() == ""){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("banche","Inserisci correttamente i dati"));
    }
    else{
        try{
            insertQuery("INSERT INTO banca VALUES('"+Defines::testoSql(id->text())+"','"+Defines::testoSql(iban->text())+"','"+Defines::testoSql(banca->text())+"', '"+Defines::testoSql(cap->text())+"','"+Defines::testoSql(indirizzo->text())+"','"+Defines::testoSql(citta->text())+"')","banca");
        }
        catch(const FabariaException &e)
        {
            Defines::segnalaErrore(e.what());
            return;
        }
        riservato.concluso();
        
        lista();
        emit banca_add();
        nuovo();
    }
}

void banche::elimina(){

    if (!iban->text().isEmpty())
    {   
        eliminaQuery("DELETE FROM banca WHERE id = '"+Defines::testoSql(id->text())+"' LIMIT 1","banca");
    }
    lista();
    emit banca_add();
    nuovo();
}

void banche::clickgrid(){
    riservato.lascia();

    QString id_new;
    int riga = tableView->selectionModel()->currentIndex().row();
    QModelIndex index = model->index(riga,0,QModelIndex());

    id_new = model->data(index).toString();
    id->setText(id_new);

    cerca();
}

void banche::lista(){

    model->setTable("banca");
    model->select();
    model->setHeaderData(0, Qt::Horizontal, qApp->translate("banche","ID"));
    model->setHeaderData(1, Qt::Horizontal, qApp->translate("banche","IBAN"));
    model->setHeaderData(2, Qt::Horizontal, qApp->translate("banche","Banca"));
    model->setHeaderData(3, Qt::Horizontal, qApp->translate("banche","CAP"));
    model->setHeaderData(4, Qt::Horizontal, qApp->translate("banche","Indirizzo"));
    model->setHeaderData(5, Qt::Horizontal, QString::fromUtf8(qApp->translate("banche","Città").toStdString().c_str()));

    tableView->setModel(model);

    tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView->setSortingEnabled(true);
    tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView->verticalHeader()->hide();
    tableView->setModel(model);
    tableView->setAlternatingRowColors(true);

    tableView->setItemDelegateForColumn(6, new coldxdelegato(this));

}

void banche::cerca(){
    id->setText(model->data(model->index(tableView->selectionModel()->currentIndex().row(),0),Qt::DisplayRole).toString());
    iban->setText(model->data(model->index(tableView->selectionModel()->currentIndex().row(),1),Qt::DisplayRole).toString());
    banca->setText(model->data(model->index(tableView->selectionModel()->currentIndex().row(),2),Qt::DisplayRole).toString());
    cap->setText(model->data(model->index(tableView->selectionModel()->currentIndex().row(),3),Qt::DisplayRole).toString());
    citta->setText(model->data(model->index(tableView->selectionModel()->currentIndex().row(),5),Qt::DisplayRole).toString());
    indirizzo->setText(model->data(model->index(tableView->selectionModel()->currentIndex().row(),4),Qt::DisplayRole).toString());
}

void banche::esporta_pdf()
{
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("banche","Esporta PDF"),
                                                    "*.pdf", qApp->translate("banche","Pdf Files(*.pdf);;Tutti i file(*.*)"));

    if (fileName.length() != 0) {
            // Aggiunge estensione alla fine del file se non c'è
            if (fileName.indexOf(".pdf") < 0) {
                fileName += ".pdf";
            }
        }
    if(!fileName.isEmpty()){
       QPrinter *printer = new QPrinter(QPrinter::HighResolution);
        printer->setOutputFileName(fileName);
        Stampe stampe;
        stampe.stampa_banche(printer, model);
    }
}

void banche::inst_cap()
{
    _comune = new Comuni("cap",this);
    connect(_comune,&Comuni::addComuni,this,&banche::inst_paese);
    _comune->exec();
}

void banche::instPaese()
{
    _comune = new Comuni("comune",this);
    connect(_comune,&Comuni::addComuni,this,&banche::inst_paese);
    _comune->exec();
}

void banche::inst_paese(QString m_com, QString m_pr, QString m_cp)
{
    Q_UNUSED(m_pr)
    citta->setText(m_com);
    cap->setText(m_cp);
}

banche::~banche()
{
}

void banche::done(int esito)
{
    riservato.lascia();
    QDialog::done(esito);
}
