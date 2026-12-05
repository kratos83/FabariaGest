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
#include <QtSql/QtSql>
#include <QMessageBox>
#include <QDebug>
#include "scheda_comune.h"
#include "azienda.h"
#include "ui_azienda.h"
#include <math.h>
#include <ctype.h>
#include <string.h>
#include <QCloseEvent>
#include "itdelegato.h"
#include "mainwindow.h"
#include "queryexception.h"
#include "defines.h"
#include "databasesql.h"

using namespace Defines;
using namespace DatabaseSql;

azienda::azienda(QWidget *parent) :
    QDialog(parent)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    connect(licenza,SIGNAL(clicked()),this,SLOT(inserisci()));
    //Salvo i dati dell'azienda
    licenza->setShortcut(tr("Ctrl+S"));
    connect(update_azienda,SIGNAL(clicked()),this,SLOT(aggiorna()));
    //Esco dalla finestra dell'azienda
    connect(pushButton,SIGNAL(clicked()),this,SLOT(esci()));
    pushButton->setShortcut(tr("Ctrl+E"));
    //Elimino i dati dell'azienda
    connect(pushButton_2,SIGNAL(clicked()),this,SLOT(elimina()));
    pushButton_2->setShortcut(tr("Ctrl+D"));
    //Leggo il cap
    m_cap = cap->addAction(QIcon::fromTheme("cerca"),QLineEdit::TrailingPosition);
    m_cap->setToolTip(qApp->translate("azienda","Seleziona cap"));
    m_cap->setCheckable(true);
    m_cap->setChecked(false);
    connect(m_cap,&QAction::toggled,this,&azienda::inst_cap);

    //Leggo la città
    m_comuni = localita->addAction(QIcon::fromTheme("cerca"),QLineEdit::TrailingPosition);
    m_comuni->setToolTip(qApp->translate("azienda","Seleziona località"));
    m_comuni->setCheckable(true);
    m_comuni->setChecked(false);
    connect(m_comuni,&QAction::toggled,this,&azienda::instPaese);
    connect(tableView,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    connect(cod_f,SIGNAL(textEdited(const QString &)),this,SLOT(leggi_codFis(const QString &)));
    connect(p_iva,SIGNAL(textEdited(const QString &)),this,SLOT(leggi_codPartIva(const QString &)));
    connect(nuova_azienda,SIGNAL(clicked()),this,SLOT(nuovo()));
    connect(predefinita,SIGNAL(clicked()),this,SLOT(messaggioAzienda()));
    mod_grid = new QSqlQueryModel(this);
    manager = new SettingsManager;
    cerca();
    lista();
    nuovo();
    SchedaComune::ricercaRapida(this,tableView);
}

void azienda::clearText()
{
    rag_soc->clear();
    indirizzo->clear();
    cap->clear();
    localita->clear();
    prov->clear();
    telef->clear();
    fax->clear();
    web->clear();
    email->clear();
    p_iva->clear();
    cod_f->clear();
}

void azienda::nuovo()
{
    clearText();
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    riservato.scrivi(id);
}

void azienda::lista()
{
    mod_grid->setQuery("SELECT id,nome_azienda,partita_iva,cod_fisc,indirizzo,cap,localita,prov,telefono,fax,sito,"
                       "email,predefinito FROM azienda ORDER BY id");
    mod_grid->setHeaderData(0, Qt::Horizontal, qApp->translate("azienda","ID"));
    mod_grid->setHeaderData(1, Qt::Horizontal, qApp->translate("azienda","Ragione sociale"));
    mod_grid->setHeaderData(2, Qt::Horizontal, qApp->translate("azienda","Partita Iva"));
    mod_grid->setHeaderData(3, Qt::Horizontal, qApp->translate("azienda","Cod. fiscale"));
    mod_grid->setHeaderData(4,Qt::Horizontal,qApp->translate("azienda","Indirizzo"));
    mod_grid->setHeaderData(5,Qt::Horizontal,qApp->translate("azienda","CAP"));
    mod_grid->setHeaderData(6,Qt::Horizontal,QString::fromUtf8(qApp->translate("azienda","Località").toStdString().c_str()));
    mod_grid->setHeaderData(7,Qt::Horizontal,qApp->translate("azienda","PROV."));
    mod_grid->setHeaderData(8,Qt::Horizontal,qApp->translate("azienda","Telefono"));
    mod_grid->setHeaderData(9,Qt::Horizontal,qApp->translate("azienda","FAX"));
    mod_grid->setHeaderData(10,Qt::Horizontal,qApp->translate("azienda","Sito web"));
    mod_grid->setHeaderData(11,Qt::Horizontal,qApp->translate("azienda","Email"));
    mod_grid->setHeaderData(12,Qt::Horizontal,qApp->translate("azienda","Predefinito"));

    tableView->setModel(mod_grid);

    tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    tableView->setAlternatingRowColors(true);
    tableView->setColumnHidden(0,true);

    tableView->setItemDelegateForColumn(11, new coldxdelegato(this));
}

void azienda::inserisci() {
    if(!riservato.conferma(id))
        return;

    if(id->text().length() == 0)
        QMessageBox::warning(this,"FabariaGest","Clicca su nuovo per poter inserire l'azienda");
    else{
        try{
            insertQuery("INSERT INTO azienda(id,nome_azienda,partita_iva,cod_fisc,indirizzo,cap,localita,prov,telefono,"
                    "fax,sito,email,predefinito) VALUES ('"+Defines::testoSql(id->text())+"','"+Defines::testoSql(rag_soc->text())+"','"+Defines::testoSql(p_iva->text())+"','"+Defines::testoSql(cod_f->text())+"','"+Defines::testoSql(indirizzo->text())+"','"+Defines::testoSql(cap->text())+"','"
                    +Defines::testoSql(localita->text())+"','"+Defines::testoSql(prov->text())+"','"+Defines::testoSql(telef->text())+"','"+Defines::testoSql(fax->text())+"','"+Defines::testoSql(web->text())+"','"+Defines::testoSql(email->text())+"','')","azienda");
        }
        catch(const FabariaException &e)
        {
            Defines::segnalaErrore(e.what());
            return;
        }
        riservato.concluso();
        messaggioAzienda();
        emit readReady(rag_soc->text());
        lista();
    }
}

void azienda::aggiorna()
{
    if(id->text().length() == 0)
        QMessageBox::warning(this,"FabariaGest","Clicca sull'azienda da aggiornare");
    else{
        updateQuery("UPDATE azienda SET nome_azienda='"+Defines::testoSql(rag_soc->text())+"', partita_iva='"+Defines::testoSql(p_iva->text())+"', cod_fisc='"+Defines::testoSql(cod_f->text())+"', indirizzo='"+Defines::testoSql(indirizzo->text())+"', "
                    "cap='"+Defines::testoSql(cap->text())+"', localita='"+Defines::testoSql(localita->text())+"', prov='"+Defines::testoSql(prov->text())+"', telefono='"+Defines::testoSql(telef->text())+"', fax='"+Defines::testoSql(fax->text())+"', sito='"+Defines::testoSql(web->text())+"', email='"+Defines::testoSql(email->text())+"', predefinito='' "
                    "WHERE id='"+Defines::testoSql(id->text())+"'","azienda");
        messaggioAzienda();
        emit readReady(rag_soc->text());
        lista();
    }
}

void azienda::elimina() {

    if (!rag_soc->text().isEmpty())
    {
        eliminaQuery("DELETE FROM azienda WHERE id ='"+Defines::testoSql(id->text())+"' LIMIT 1","azienda");
        clearText();
    }
    lista();
}
void azienda::clickgrid()
{
    riservato.lascia();
    QString id_new;
    int riga = tableView->selectionModel()->currentIndex().row();
    QModelIndex elemento = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(elemento).toString();
    id->setText(id_new);

    cerca_query();
}

void azienda::cerca_query() {

    QSqlQuery query = DatabaseSql::selectQueryExec("select * from azienda where id = ?", QVariantList() << id->text());
    const bool trovato = query.next();
    auto campo = [&](int colonna){ return trovato ? query.value(colonna).toString() : QString(); };
    id->setText(campo(0));
    rag_soc->setText(campo(1));
    indirizzo->setText(campo(4));
    cap->setText(campo(5));
    localita->setText(campo(6));
    prov->setText(campo(7));
    telef->setText(campo(8));
    fax->setText(campo(9));
    web->setText(campo(10));
    email->setText(campo(11));
    p_iva->setText(campo(2));
    cod_f->setText(campo(3));
}

void azienda::cerca() {

    QSqlRecord query;
    if(getConfigurazioneSql("AziendaID").toString() == "")
        query = selectQueryWhileList("select * from azienda where id='"+Defines::testoSql(id->text())+"' and predefinito='Predefinito' ");
    else
        query = selectQueryWhileList("select * from azienda where id='"+Defines::testoSql(getConfigurazioneSql("AziendaID").toString())+"' and predefinito='Predefinito' ");

    if(!query.value(1).toString().isEmpty())
      {  licenza->setEnabled(false); update_azienda->setEnabled(true);}
    else {  licenza->setEnabled(true); update_azienda->setEnabled(false);}
    id->setText(query.value(0).toString());
    rag_soc->setText(query.value(1).toString());
    indirizzo->setText(query.value(4).toString());
    cap->setText(query.value(5).toString());
    localita->setText(query.value(6).toString());
    prov->setText(query.value(7).toString());
    telef->setText(query.value(8).toString());
    fax->setText(query.value(9).toString());
    web->setText(query.value(10).toString());
    email->setText(query.value(11).toString());
    p_iva->setText(query.value(2).toString());
    cod_f->setText(query.value(3).toString());
}

void azienda::esci() {

    close();
}

bool azienda::eventFilter(QObject *o, QEvent *e)
{
    QKeyEvent* ke = (QKeyEvent*)e;
    //Add event to menu key
    if (e->type() == QEvent::KeyPress) {

        if (ke->key() == Qt::Key_Delete) {
            // ESEGUO IL CODICE DI ELIMINAZIONE
            elimina();
        }
        if(ke->key() == Qt::Key_S) {
            //ESEGUO IL CODICE PER INSERIRE
            inserisci();
        }
        if(ke->key() == Qt::Key_M) {
            //ESEGUO IL CODICE PER INSERIRE
            aggiorna();
        }
        if(ke->key() == Qt::Key_E) {
            //ESEGUO IL CODICE PER AGGIORNARE
            esci();
        }

    }

    //Installazione eventi Qt::Key_Tab
    return QDialog::eventFilter(o, e);
}

void azienda::inst_cap()
{
    _comune = new Comuni("cap",this);
    connect(_comune,&Comuni::addComuni,this,&azienda::inst_paese);
    _comune->exec();
}

void azienda::instPaese()
{
    _comune = new Comuni("comune",this);
    connect(_comune,&Comuni::addComuni,this,&azienda::inst_paese);
    _comune->exec();
}

void azienda::inst_paese(QString m_com, QString m_pr, QString m_cp)
{
    localita->setText(m_com);
    prov->setText(m_pr);
    cap->setText(m_cp);
}

void azienda::leggi_codFis(const QString &)
{
    getVerificaCodiceFiscale(cod_f->text(),codfis_image);
}

void azienda::leggi_codPartIva(const QString &)
{
    getPartitaIva(p_iva->text(),codiva_image);
}

void azienda::azienda_predefinita()
{
    if(selectQuery("select id from azienda where predefinito='Predefinito'",0).toString() == getConfigurazioneSql("AziendaID").toString()) 
    {
        updateQuery("UPDATE azienda SET  predefinito='' "
                          "WHERE id='"+Defines::testoSql(getConfigurazioneSql("AziendaID").toString())+"'; UPDATE azienda SET  predefinito='Predefinito' "
                          "WHERE id='"+Defines::testoSql(id->text())+"'","azienda");
    }
    else {
        updateQuery("UPDATE azienda SET  predefinito='Predefinito' "
                    "WHERE id='"+Defines::testoSql(id->text())+"'","azienda");
    }

    emit readReady(rag_soc->text());
    updateQuery("UPDATE configurazione set AziendaID='"+Defines::testoSql(id->text())+"' "
                "WHERE id='1'","azienda");
    lista();
    cerca();
}

void azienda::messaggioAzienda()
{
    QMessageBox *box= new QMessageBox(this);
    box->setWindowTitle("FabariaGest");
    box->setText(qApp->translate("azienda","Azienda predefinita"));
    box->setInformativeText(QString(qApp->translate("azienda","Vuoi rendere predefinita l'azienda ")+rag_soc->text()+qApp->translate("azienda"," inserita?")));
    box->setIcon(QMessageBox::Information);
    box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    box->setDefaultButton(QMessageBox::Ok);
    int ret = box->exec();
    switch(ret) {
    case QMessageBox::Ok: {
        azienda_predefinita();
        cerca();
        emit readReady(rag_soc->text());
        break;
    }
    case QMessageBox::Cancel:
        return;
        break;
    }
}

azienda::~azienda()
{
}

void azienda::done(int esito)
{
    riservato.lascia();
    QDialog::done(esito);
}
