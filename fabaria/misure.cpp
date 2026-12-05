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
#include "accesso.h"
#include "scheda_comune.h"
#include "misure.h"
#include "ui_misure.h"
#include "itdelegato.h"
#include "defines.h"
#include "queryexception.h"
#include <QtSql>
#include "databasesql.h"
#include "righe_documento.h"

using namespace Defines;

misure::misure(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::misure)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    connect(ui->esci_unita,SIGNAL(clicked()),this,SLOT(close()));
    //Chiamata della tastiera per uscire da misure
    ui->esci_unita->setShortcut(qApp->translate("misure","Ctrl+E"));
    //Chiamata della tastiera per salvare e aggiornare i dati nel db
    ui->save_unita->setShortcut(qApp->translate("misure","Ctrl+S"));
    connect(ui->save_unita,SIGNAL(clicked()),this,SLOT(aggiorna()));
    //Chiamata della tastiera per eliminare i dati dal db
    ui->del_unita->setShortcut(qApp->translate("misure","Ctrl+D"));
    connect(ui->del_unita,SIGNAL(clicked()),this,SLOT(elimina()));
    connect(ui->nuova_unita,SIGNAL(clicked()),this,SLOT(nuovo()));
    //Chiamata della tastiera per inserire una nuova unità misura
    ui->nuova_unita->setShortcut(qApp->translate("misure","Ctrl+N"));
    connect(ui->tableView,SIGNAL(clicked(QModelIndex)),this,SLOT(clickgrid()));
    connect(ui->unita,SIGNAL(textEdited(QString)),this,SLOT(inserisci_lt_pc_bc(QString)));
    ui->tableView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->tableView,SIGNAL(customContextMenuRequested(const QPoint &)),this,SLOT(Popup(const QPoint &)));
    mod_grid = new QSqlRelationalTableModel;
    ui->id->setEnabled(false);
    ui->matricola->setEnabled(false);
    ui->data_scadenza->setEnabled(false);
    lista();
    nuovo();
    SchedaComune::ricercaRapida(this,ui->tableView);
}

void misure::nuovo()
{
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    riservato.scrivi(ui->id);
    ui->unita->setText("");
}

void misure::aggiorna()
{
    if(!riservato.conferma(ui->id))
        return;
    if(ui->id->text() == ""){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("misure","Inserisci correttamente i dati"));
    }
    else{
    QSqlQuery querys;
    if(!ui->id->text().isEmpty()){

    querys = DatabaseSql::selectQueryExec("select * from misura where id='"+Defines::testoSql(ui->id->text())+"'");
    const QString scadenza = RigheDocumento::dataSql(ui->data_scadenza->text());
    if(querys.next()){
        QString query = "UPDATE misura SET unita ='"+Defines::testoSql(ui->unita->text())+"', "
                    "matricola='"+Defines::testoSql(ui->matricola->text())+"',data_scadenza="+scadenza+""
                      " where id='"+Defines::testoSql(ui->id->text())+"'";
	try{
        DatabaseSql::updateQuery(query, "misura");
	}
	catch(const FabariaException &e)
	{
	    //Messaggio all'utente; il resto della funzione non va eseguito
	    Defines::segnalaErrore(e.what());
	    return;
	}
    }
    else{
        salva();
    }
    }
    }
    lista();
    nuovo();
    emit add_misure();
}

void misure::salva()
{
    const QString scadenza = RigheDocumento::dataSql(ui->data_scadenza->text());
    
    QString query = "INSERT INTO misura "
                  "VALUES('"+Defines::testoSql(ui->id->text())+"','"+Defines::testoSql(ui->unita->text())+"','"+Defines::testoSql(ui->matricola->text())+"',"+scadenza+")";

    try{
        DatabaseSql::insertQuery(query, "misura");
	}
	catch(const FabariaException &e)
	{
	    //Messaggio all'utente; il resto della funzione non va eseguito
	    Defines::segnalaErrore(e.what());
	    return;
	}

    riservato.concluso();
    lista();
    nuovo();
    emit add_misure();
}

void misure::elimina()
{
    if(!Accesso::consenti(this, "elimina.tabelle"))
        return;
    if (ui->tableView->selectionModel()->currentIndex().isValid())
    {

	QString query = "DELETE FROM misura WHERE id = '"+Defines::testoSql(ui->id->text())+"'";

        try{
        DatabaseSql::eliminaQuery(query, "misura");
	}
	catch(const FabariaException &e)
	{
	    //Messaggio all'utente; il resto della funzione non va eseguito
	    Defines::segnalaErrore(e.what());
	    return;
	}
    }
    else{
        QMessageBox MsgBox;
        MsgBox.setText(qApp->translate("misure","Errore"));
        MsgBox.setInformativeText(qApp->translate("misure","Seleziona una riga per eliminarla..."));
        MsgBox.setIcon(QMessageBox::Warning);
        MsgBox.exec();
    }

   lista();
    nuovo();
    emit add_misure();
}

void misure::clickgrid()
{
    riservato.lascia();
    QString id_new;
    int riga = ui->tableView->selectionModel()->currentIndex().row();
    QModelIndex index = mod_grid->index(riga,0,QModelIndex());

    id_new = mod_grid->data(index).toString();
    ui->id->setText(id_new);

    cerca();
}


void misure::cerca()
{
    QVariantMap valori;
    valori[":id"] = ui->id->text();
    QSqlQuery query = DatabaseSql::selectQueryExec("select * from misura where id=:id", valori);

    if(query.next()){
        ui->id->setText(query.value(0).toString());
        ui->unita->setText(query.value(1).toString());
        ui->matricola->setText(query.value(2).toString());
        ui->data_scadenza->setText(query.value(3).toDate().toString("dd/MM/yyyy"));
    }
    else{
        ui->id->setText("");
        ui->unita->setText("");
    }
}

void misure::lista()
{
    mod_grid->setTable("misura");
    mod_grid->select();
    mod_grid->setHeaderData(0, Qt::Horizontal, qApp->translate("misure","ID"));
    mod_grid->setHeaderData(1, Qt::Horizontal, QString::fromUtf8(qApp->translate("misure","Tipo di unità").toStdString().c_str()));
    mod_grid->setHeaderData(2, Qt::Horizontal, qApp->translate("misure","Matricola lotto"));
    mod_grid->setHeaderData(3, Qt::Horizontal, qApp->translate("misure","Data di scadenza"));

    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableView->setModel(mod_grid);
    ui->tableView->verticalHeader()->hide();
    ui->tableView->setItemDelegateForColumn(2,new coldxdelegato(this));
}


bool misure::eventFilter(QObject *o, QEvent *e)
{
    if (o==ui->tableView && e->type() == QEvent::KeyPress) {
                        QKeyEvent* ke = (QKeyEvent*)e;
                        if (ke->key() == Qt::Key_Delete) {
                            // ESEGUO IL CODICE DI ELIMINAZIONE
                            elimina();
                        }
                        if(ke->key() == Qt::Key_S){
                            //ESEGUO IL CODICE PER INSERIRE
                            salva();
                        }
                        if(ke->key() == Qt::Key_U){
                            //ESEGUO IL CODICE PER AGGIORNARE
                            aggiorna();
                        }
                        if(ke->key() == Qt::Key_N){
                            //ESEGUO IL CODICE PER UN NUOVO ARTICOLO
                            nuovo();
                        }
                        ke->accept();
                        return true;
                    }

            if( o==ui->tableView && e->type() == QEvent::ContextMenu)
                    {
                        QMouseEvent *mouseEvent = static_cast<QMouseEvent*> (e);
                        this ->Popup(mouseEvent->pos());
                        return false;
            }

            return QDialog::eventFilter(o,e);
}

void misure::mousePressEvent(QMouseEvent *event){
    if (event->button() == Qt::RightButton) {

                 this->Popup(event ->pos());
                 event->accept();
             }
}

void misure::Popup(const QPoint &pt)
{
    QPoint global = ui->tableView->mapToGlobal(pt);
    QMenu* pPopup = new QMenu(this);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Immagini per il menu a tendina
    ************************************************************/
    QIcon icon;
    icon = QIcon::fromTheme("chiudi");
    QIcon icon1;
    icon1 = QIcon::fromTheme("elimina");
    QIcon icon2;
    icon2 = QIcon::fromTheme("nuovo");
    QIcon icon3;
    icon3 = QIcon::fromTheme("salva");
    QIcon icon4;
    icon4 = QIcon::fromTheme("aggiorna");

    /***********************************************************
    *  @author Angelo Scarnà
    *  Menu a tendina
    ************************************************************/
    QAction* pAction1 = new QAction(qApp->translate("misure","Chiudi"), this);
    pAction1->setIcon(icon);
    pAction1->setIconVisibleInMenu(true);
    QAction* pAction2 = new QAction(qApp->translate("misure","Elimina"), this);
    pAction2->setIcon(icon1);
    pAction2->setIconVisibleInMenu(true);
    QAction* nw = new QAction(qApp->translate("misure","Nuovo"),this);
    nw->setIcon(icon2);
    nw->setIconVisibleInMenu(true);
    QAction* sa = new QAction(qApp->translate("misure","Salva"),this);
    sa->setIcon(icon3);
    sa->setIconVisibleInMenu(true);
    QAction* md = new QAction(qApp->translate("misure","Aggiorna"),this);
    md->setIcon(icon4);
    md->setIconVisibleInMenu(true);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Instanzio il menu
    ************************************************************/
    pPopup->addAction(nw);
    pPopup->addSeparator();
    pPopup->addAction(sa);
    pPopup->addSeparator();
    pPopup->addAction(md);
    pPopup->addSeparator();
    pPopup->addAction(pAction2);
    pPopup->addSeparator();
    pPopup->addAction(pAction1);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Imposto la connessione ai moduli
    ************************************************************/
    QAction* pItem = pPopup ->exec(global);

    if(pItem == pAction1)
    {
        close();
    }
    else if(pItem == pAction2)
    {
        elimina();
    }
    else if(pItem == nw){
        nuovo();
    }
    else if(pItem == sa)
    {
        salva();
    }
    else if(pItem == md)
    {
        aggiorna();
    }
}

void misure::inserisci_lt_pc_bc(const QString &)
{
     if(ui->unita->text() == qApp->translate("misure","Lotto") || ui->unita->text() == qApp->translate("misure","lto") || ui->unita->text() == qApp->translate("misure","lotto"))
    {
        ui->matricola->setEnabled(true);
        ui->data_scadenza->setEnabled(true);
    }
    else{
        ui->matricola->setEnabled(false);
        ui->data_scadenza->setEnabled(false);
    }
}

misure::~misure()
{
    delete ui;
}

void misure::clean_all()
{
    ui->id->clear();
    ui->unita->clear();
}

void misure::done(int esito)
{
    riservato.lascia();
    QDialog::done(esito);
}
