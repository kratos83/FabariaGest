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
#include "elenco_documento.h"
#include "elenco_limitato.h"
#include "esportazione.h"
#include "scheda_comune.h"
#include "stampa_comune.h"
#include "ordine.h"
#include "documenti.h"
#include "tipi_documento.h"
#include "schermata_documento.h"
#include "ordine_righe.h"
#include "ui_ordine.h"
#include "print.h"
#include "settingsmanager.h"
#include "defines.h"
#include "queryexception.h"
#include "databasesql.h"

using namespace Defines;
using namespace DatabaseSql;

QPointer<ordine> ordine_prodotti;

ordine::ordine(QWidget *parent) :
    QDialog(parent)
{
    ordine_prodotti = this;

    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    id_3->setVisible(false);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Immagini per il menu a tendina
    ************************************************************/

    QIcon icon_email;
    icon_email = QIcon::fromTheme("posta");
    
    /*
     * Menu bottone trasforma
     */
    
    send_mail = new QAction(qApp->translate("ordine","Invia ordine tramite email"),this);
    send_mail->setIcon(icon_email);
    send_mail->setIconVisibleInMenu(true);

    /*
     * Imposto il menu
     */
    menu = new QMenu(this);
    menu->addAction(send_mail);
    trasform_3->setMenu(menu);
    
    //Esco dalla finestra di dialogo
    connect(esci_3,SIGNAL(clicked()),this,SLOT(close()));
    esci_3->setShortcut(qApp->translate("ordine","Ctrl+E"));
    
    //Stampa lista ordini
    connect(stampa_3,SIGNAL(clicked()),this,SLOT(stampa_ord()));
    stampa_3->setShortcut(qApp->translate("ordine","Ctrl+L"));
    connect(tab_view,SIGNAL(doubleClicked(QModelIndex)),this,SLOT(aggiorna_ord_prodotti()));
    tab_view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tab_view,SIGNAL(customContextMenuRequested(const QPoint &)),this,SLOT(Popup(const QPoint &)));
    
    //Cerca un ordine
    
    //Aggiungo un nuovo ordine
    connect(Aggiungi_3,SIGNAL(clicked()),this,SLOT(nuovo_ord_prodotti()));
    Aggiungi_3->setShortcut(qApp->translate("ordine","Ctrl+N"));
    
    //Modifico un ordine
    connect(modifica_3,SIGNAL(clicked()),this,SLOT(aggiorna_ord_prodotti()));
    modifica_3->setShortcut(qApp->translate("ordine","Ctrl+M"));
    
    //Stampa un ordine
    connect(p_fatt_s_3,SIGNAL(clicked()),this,SLOT(stampa_prodotti()));
    p_fatt_s_3->setShortcut(qApp->translate("ordine","Ctrl+P"));
    
    //Elimino un ordine
    connect(elimina_3,SIGNAL(clicked()),this,SLOT(elimina_ord()));
    elimina_3->setShortcut(qApp->translate("ordine","Ctrl+D"));
    
    //Esporto in pdf un ordine
    connect(pushButton_3,SIGNAL(clicked()),this,SLOT(esporta_pdf_prodotti()));
    pushButton_3->setShortcut(qApp->translate("ordine","Ctrl+O"));
    
    //Invio email di un ordine
    connect(send_mail,SIGNAL(triggered()),this,SLOT(invia_email()));
    send_mail->setShortcut(qApp->translate("ordine","Ctrl+S"));

    /**************************************************
     * Impostazione tabellare di dati sql
     ***************************************************/
    mod_grid = new ElencoLimitato(this);
    mod_grid->setTable("ordine");
    elenco_documento = new ElencoDocumento(Documenti::ordini(),
            {tab_view, cerca1_3, cerca_txt_3, id_3, posto_dettaglio}, mod_grid, this);
    elenco_documento->sorveglia([this](){ vis_dati_ord_prodotti(); });
    SchedaComune::proporzioni(divisore,6,5);
    tab_view->setItemDelegateForColumn(mod_grid->fieldIndex("tipo_ordine"), new DelegatoTipo(tab_view));
    tab_view->setItemDelegateForColumn(mod_grid->fieldIndex("evaso"),
                                       new DelegatoTipo(tab_view, DelegatoTipo::Evaso));

    lista_ord();
    vis_dati_ord_prodotti();
}

void ordine::stampa_ord()
{
    Esportazione::anteprima(this, mod_grid, qApp->translate("ordine","Anteprima di stampa."), [](QPrinter *p, ElencoLimitato *righe){
        Stampe stampe;
        stampe.stampa_ordini(p, righe);
    });
}

void ordine::nuovo_ord_prodotti()
{
    ordine_righe schermata(this, SchermataDocumento::StatoDocumento::Inserimento);
    if(schermata.nuovo())
        schermata.exec();
}

void ordine::aggiorna_ord_prodotti()
{
    if(tab_view->selectionModel()->currentIndex().isValid()){
    QModelIndex modelIndex = tab_view->selectionModel()->currentIndex();
    int riga = modelIndex.row();
    QModelIndex newindex = modelIndex.sibling(riga,0);
    tab_view->setCurrentIndex(newindex);
    agg_ord_prodotti(newindex);
    }
    else
    {
        QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Selezionare una riga da modificare..."));
    }
}

void ordine::agg_ord_prodotti(QModelIndex index)
{
    if(index.row() < mod_grid->rowCount()){
        ordine_righe schermata(this, SchermataDocumento::StatoDocumento::Modifica);
        const int numero = mod_grid->record(index.row()).value("id").toInt();
        if(schermata.prendi(numero)){
            schermata.carica(numero);
            schermata.exec();
        }
    }
}

void ordine::vis_dati_ord_prodotti()
{
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "select count(id),coalesce(sum(totale),0) from ordine where anno_ins=?",
                QVariantList() << Documenti::esercizio());
    if(query.next()){
        tot_fatt_3->setText(query.value(0).toString());
        tot_eur_3->setText(StampaComune::euro(query.value(1)));
    }
}

void ordine::elimina_ord()
{
    if(!Accesso::consenti(this, "elimina.ordini"))
        return;
    if (!id_3->text().isEmpty())
    {

                QMessageBox *box= new QMessageBox(this);
                box->setWindowTitle("FabariaGest");
                box->setInformativeText(qApp->translate("ordine","Vuoi eliminare veramente \n il record selezionato?...."));
                box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
                box->setDefaultButton(QMessageBox::Ok);
                int ret = box->exec();
                switch(ret){
                case QMessageBox::Ok:
                     //Close
                     elimina_riga();
                     box->close();
                     break;
                case QMessageBox::Cancel:
                    //return
                    box->close();
                    break;
                }
    }
}

void ordine::elimina_riga()
{
    if(!Accesso::consenti(this, "elimina.ordini"))
        return;
    QStringList avvisi;
    try{
        Documenti::elimina(Documenti::ordini(), id_3->text().toInt(), Documenti::esercizio(), &avvisi);
        id_3->setText("");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    RigheDocumento::mostraAvvisi(this, avvisi);
    lista_ord();
    vis_dati_ord_prodotti();
}

void ordine::lista_ord()
{
    mod_grid->setTable("ordine");

    mod_grid->setHeaderData(0,Qt::Horizontal,qApp->translate("ordine","ID"));
    mod_grid->setHeaderData(1,Qt::Horizontal,qApp->translate("ordine","Data"));
    mod_grid->setHeaderData(2,Qt::Horizontal,qApp->translate("ordine","Fornitore"));
    mod_grid->setHeaderData(3,Qt::Horizontal,qApp->translate("ordine","Tipo ordine"));
    mod_grid->setHeaderData(4,Qt::Horizontal,qApp->translate("ordine","Totale"));
    mod_grid->setHeaderData(7,Qt::Horizontal,qApp->translate("ordine","Evaso"));

    tab_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    tab_view->setSelectionMode(QAbstractItemView::SingleSelection);
    tab_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tab_view->verticalHeader()->hide();
    tab_view->setModel(mod_grid);
    elenco_documento->rileggi();
    elenco_documento->collega();
    tab_view->setColumnHidden(5,true);
    tab_view->setColumnHidden(6,true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("id_fornitore"),true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("id_cliente"),true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("evaso_id"),true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("evaso_anno"),true);
    vis_dati_ord_prodotti();
}

void ordine::stampa_prodotti()
{
    if(tab_view->selectionModel()->currentIndex().isValid()){
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(qApp->translate("ordine","Anteprima di stampa ordine"));
    QIcon icon;
    icon = QIcon::fromTheme("anteprima");
    preview.setWindowIcon(icon);
    connect(&preview,SIGNAL(paintRequested(QPrinter*)),SLOT(preview_prodotti(QPrinter*)));
    preview.exec();
    }
    else{
        QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Selezionare un ordine da stampare..."));
    }
}

void ordine::preview_prodotti(QPrinter *printer)
{
    Q_UNUSED(printer);
    QModelIndex in = tab_view->selectionModel()->currentIndex();
    int riga = in.row();
    QModelIndex newindex = in.sibling(riga,0);
    tab_view->setCurrentIndex(newindex);
    tab_view->selectRow(riga);
    Stampe *pr = new Stampe();
    pr->stampa_ord_prod(printer,mod_grid,newindex,id_3->text().toInt());
}

void ordine::esporta_pdf_prodotti()
{
    if(tab_view->selectionModel()->currentIndex().isValid()){
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("ordine","Esporta PDF"),
                                                    "*.pdf", qApp->translate("ordine","Pdf Files(*.pdf);;Tutti i file(*.*)"));

    if(fileName.isEmpty())
        return;
    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".pdf",Qt::CaseInsensitive))
        fileName += ".pdf";

       QPrinter *printer = new QPrinter(QPrinter::HighResolution);
       Q_UNUSED(printer)
       printer->setPageSize(QPageSize(QPageSize::A4));
       printer->setPageOrientation(QPageLayout::Portrait);
       printer->setOutputFormat(QPrinter::PdfFormat);
       printer->setOutputFileName(fileName);
       Stampe *st = new Stampe();
       st->stampa_ord_prod(printer,mod_grid,tab_view->currentIndex(),id_3->text().toDouble());
    }
    else{
        QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Selezionare una riga da esportare"));
    }
}

void ordine::trasforma(QString fattura)
{
    if(!Accesso::consenti(this, "modifica.ordini"))
        return;
    const QModelIndex index = tab_view->selectionModel()->currentIndex();
    if(!index.isValid()){
        QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Selezionare una riga da trasformare"));
        return;
    }
    const QSqlRecord record = mod_grid->record(index.row());
    //Si legge dal database: l'elenco a video puo' non essere aggiornato
    if(!Documenti::evaso(Documenti::ordini(), record.value("id").toInt(), Documenti::esercizio()).isEmpty()){
        QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Questo ordine è già stato evaso in fattura"));
        lista_ord();
        return;
    }
    QSqlQuery banca = DatabaseSql::selectQueryExec("select iban,nome_banca from banca where nome_banca = ?",
                      QVariantList() << DatabaseSql::bancaPredefinita());
    if(!banca.next()){
        Defines::segnalaErrore(qApp->translate("ordine","Scegli la banca predefinita nelle preferenze"));
        return;
    }

    //La fattura ha in piu' banca, agente e scadenze
    QVariantMap aggiunte;
    aggiunte["iban"] = banca.value(0);
    aggiunte["banca"] = banca.value(1);
    aggiunte["agente"] = "";
    aggiunte["provvigione"] = 0;
    for(int i = 1; i <= 3; ++i){
        aggiunte[QString("scadenza_%1").arg(i)] = "0000-00-00";
        aggiunte[QString("importo_%1").arg(i)] = 0;
    }

    QStringList avvisi;
    try{
        const int numero = Documenti::copia(Documenti::ordini(), record.value("id").toInt(), Documenti::esercizio(),
                                            Documenti::fatture_vendita(), fattura,
                                            QString::fromUtf8("ORDINE N°")+record.value("id").toString(), &avvisi, aggiunte);
        QMessageBox::information(this,"FabariaGest",qApp->translate("ordine","Creata la %1 numero %2")
                                 .arg(Tipi::nome(fattura).toLower()).arg(numero));
        RigheDocumento::mostraAvvisi(this, avvisi);
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
    }
    lista_ord();
}

void ordine::Popup(const QPoint &pt)
{
    /**************************************************
      * Imposta la variabile pt per abilitare il
      * menu.
      * @param global = mapToGlobal(pt)
      * @author Angelo Scarnà
      *************************************************/
    QModelIndex global = tab_view->indexAt(pt);
    QMenu* pPopup = new QMenu(this);
    if(global.isValid()){
    /***********************************************************
    *  @author Angelo Scarnà
    *  Immagini per il menu a tendina
    ************************************************************/
    QIcon icon;
    icon = QIcon::fromTheme("dividi");
    
    QIcon icon_mail;
    icon_mail = QIcon::fromTheme("posta");

    /***********************************************************
    *  @author Angelo Scarnà
    *  Menu a tendina
    ************************************************************/
    pAction1 = new QAction(qApp->translate("ordine","Trasforma ordine in fattura immediata"), this);
    pAction1->setIcon(icon);
    pAction1->setIconVisibleInMenu(true);

    pAction2 = new QAction(qApp->translate("ordine","Trasforma ordine in fattura accompagnatoria"), this);
    pAction2->setIcon(icon);
    pAction2->setIconVisibleInMenu(true);
    
    QAction* pAction3 = new QAction(qApp->translate("ordine","Invia tramite email"),this);
    pAction3->setIcon(icon_mail);
    pAction3->setIconVisibleInMenu(true);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Instanzio il menu
    ************************************************************/
    pPopup->addAction(pAction1);
    pPopup->addAction(pAction2);
    pPopup->addAction(pAction3);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Imposto la connessione ai moduli
    ************************************************************/
    QAction* pItem = pPopup ->exec(tab_view->mapToGlobal(pt));

    if(pItem == pAction1)
    {
        trasforma(Tipi::FatturaImmediata);
    }
    else if(pItem == pAction2)
    {
        trasforma(Tipi::FatturaAccompagnatoria);
    }
    else if(pItem == pAction3)
    {
	invia_email();
    }
    }
}

void ordine::invia_email()
{
    if(DatabaseSql::getPreferenzeSql("EmailServerSmtp").toString() != ""){
    if(tab_view->selectionModel()->currentIndex().isValid()){
      QModelIndex index = tab_view->selectionModel()->currentIndex();
    if(index.row() < mod_grid->rowCount()){
    QSqlRecord record = mod_grid->record(index.row());
    if(!record.isEmpty()){
#if defined(Q_OS_WIN)
       QString fileName = DatabaseSql::getPreferenzeSql("CartellaDestinazione").toString()+"\\"+Tipi::nome(record.value("tipo_ordine").toString())+"_"+record.value("id").toString()+"_"+record.value("data").toDate().toString("dd-MM-yyyy")+".pdf";
#else
       QString fileName = DatabaseSql::getPreferenzeSql("CartellaDestinazione").toString()+"/"+Tipi::nome(record.value("tipo_ordine").toString())+"_"+record.value("id").toString()+"_"+record.value("data").toDate().toString("dd-MM-yyyy")+".pdf";
#endif
       QPrinter *printer = new QPrinter(QPrinter::HighResolution);
       printer->setPageSize(QPageSize(QPageSize::A4));
       printer->setPageOrientation(QPageLayout::Portrait);
       printer->setOutputFileName(fileName);
       Stampe *st = new Stampe();
       st->stampa_ord_prod(printer,mod_grid,tab_view->currentIndex(),id_3->text().toDouble());
       
       email = new email_send(this,record.value("id").toString().toDouble(),record.value("fornitore").toString(),record.value("data").toDate().toString("dd-MM-yyyy"),record.value("tipo_ordine").toString());
       QString nome_file = Tipi::nome(record.value("tipo_ordine").toString())+" "+QCoreApplication::translate("Tipi","N° %1 del %2")
               .arg(record.value("id").toString(), record.value("data").toDate().toString("dd-MM-yyyy"));
       email->oggetto->setText(nome_file);
       email->a_email->setText(DatabaseSql::getPreferenzeSql("EmailServerMail").toString());
       //Visualizzo allegati
       QSqlQuery query_all = DatabaseSql::selectQueryExec("select * from allegati_email_ord where id='"+Defines::testoSql(id_3->text())+"'");
       if(query_all.next())
       {
	   update_all_email(record.value("id").toString().toDouble(),fileName);
	   email->vis_allegati_email_ord();
	   email->show();
       }
       else{
	 insert_all_email(record.value("id").toString().toDouble(),fileName);
	 email->vis_allegati_email_ord();
	 email->show();
       }
    }
    }
    }
    else{
        QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Selezionare una riga da inviare tramite email"));
    }
  }
  else{
    QMessageBox::warning(this,"FabariaGest",qApp->translate("ordine","Imposta i paramentri di configurazione per l'invio delle email"));
  }
}

void ordine::insert_all_email(double id, QString fileName)
{
      QString query;
	
       query = "INSERT INTO allegati_email_ord "
		     "VALUES('"+QString::number(id)+"','"+Defines::testoSql(fileName)+"','"+Defines::testoSql(fileName.toLatin1().toBase64())+"')";
    try{
       DatabaseSql::insertQuery(query, "allegati_email_ord");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
}

void ordine::update_all_email(double id, QString fileName)
{
      QString query = "UPDATE allegati_email_ord SET nome_file='"+Defines::testoSql(fileName)+"',"
		     " chiave_univoca='"+Defines::testoSql(fileName.toLatin1().toBase64())+"' WHERE id='"+QString::number(id)+"'";
    try{
       DatabaseSql::updateQuery(query, "allegati_email_ord");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
}

ordine::~ordine()
{

}
