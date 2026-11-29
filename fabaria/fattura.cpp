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
#include "elenco_documento.h"
#include "scheda_comune.h"
#include "stampa_comune.h"
#include "fattura.h"
#include "documenti.h"
#include "tipi_documento.h"
#include "ui_fattura.h"
#include "fattura_rg.h"
#include "print.h"
#include "defines.h"
#include "queryexception.h"
#include "pref.h"
#include "databasesql.h"
#include <QtSql>
#include <QtGui>
#include <QtXml>

QPointer<fattura> fatt_vendita;

using namespace Defines;
using namespace DatabaseSql;

fattura::fattura(QWidget *parent) :
    QWidget(parent)
{    
    fatt_vendita = this;

    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    
    id->setVisible(false);

    /***********************************************************
    *  @author Angelo Scarnà
    *  Immagini per il menu a tendina
    ************************************************************/
    QIcon icon;
    icon = QIcon::fromTheme("trasforma");
    
    QIcon icon_email;
    icon_email = QIcon::fromTheme("posta");
    /*
     * Menu bottone trasforma
     */
    esporta_fattura = new QAction(qApp->translate("fattura","Esporta fattura elettronica PA"),this);
    esporta_fattura->setIcon(icon);
    esporta_fattura->setIconVisibleInMenu(true);

    esporta_pdf = new QAction(qApp->translate("fattura","Esporta fattura singola in pdf"),this);
    esporta_pdf->setIcon(icon);
    esporta_pdf->setIconVisibleInMenu(true);
    
    send_mail = new QAction(qApp->translate("fattura","Invia fattura tramite email"),this);
    send_mail->setIcon(icon_email);
    send_mail->setIconVisibleInMenu(true); 
    /*
     * Imposto il menu
     */
    menu = new QMenu(this);
    menu->addAction(esporta_fattura);
    menu->addSeparator();
    menu->addAction(esporta_pdf);
    menu->addSeparator();
    menu->addAction(send_mail);
    pushButton->setMenu(menu);

    
    /*********************************************
     * Connessioni ai diversi metodi
     *********************************************/
    //Esci dalla finestra di dialogo
    connect(esci,SIGNAL(clicked()),this,SLOT(close()));
    esci->setShortcut(qApp->translate("fattura","Ctrl+E"));
    
    //Stampa la fattura
    connect(stampa,SIGNAL(clicked()),this,SLOT(stampa_fat()));
    stampa->setShortcut(qApp->translate("fattura","Ctrl+P"));
    connect(tab_view,SIGNAL(doubleClicked(QModelIndex)),this,SLOT(aggiorna_fattura_prodotti()));
    tab_view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tab_view,SIGNAL(customContextMenuRequested(const QPoint &)),this,SLOT(Popup(const QPoint &)));
    
    //Crea nuova fattura
    connect(Aggiungi,SIGNAL(clicked()),this,SLOT(nuova_fattura_vendita_prodotti()));
    Aggiungi->setShortcut(qApp->translate("fattura","Ctrl+N"));
    
    //Modifica la fattura
    connect(modifica,SIGNAL(clicked()),this,SLOT(aggiorna_fattura_prodotti()));
    modifica->setShortcut(qApp->translate("fattura","Ctrl+M"));
    
    //Stampa lista fatture
    connect(p_fatt_s,SIGNAL(clicked()),this,SLOT(stampa_prodotti()));
    p_fatt_s->setShortcut(qApp->translate("fattura","Ctrl+L"));
    
    //Trasforma una fattura
    connect(trasform,SIGNAL(clicked()),this,SLOT(trasforma()));
    trasform->setShortcut(qApp->translate("fattura","Ctrl+T"));
    
    //Elimina una fattura
    connect(elimina,SIGNAL(clicked()),this,SLOT(elimina_fattura()));
    elimina->setShortcut(qApp->translate("fattura","Ctrl+D"));
    
    
    /*
     * Imposto i paramentri della connessione dei pulsanti
     */
    //Esporta fattura elettronica
    connect(esporta_fattura,SIGNAL(triggered()),this,SLOT(esporta_fatt_elett_forn()));
    esporta_fattura->setShortcut(qApp->translate("fattura","Ctrl+Shift+F"));
    
    //Esporta la fattura in pdf
    connect(esporta_pdf,SIGNAL(triggered()),this,SLOT(esporta_pdf_prodotti()));
    esporta_pdf->setShortcut(qApp->translate("fattura","Ctrl+Shift+P"));
    
    //Invio la fattura tramite email
    connect(send_mail,SIGNAL(triggered()),this,SLOT(invia_email()));
    send_mail->setShortcut(qApp->translate("fattura","Ctrl+Shift+M"));

    /**************************************************
     * Impostazione tabellare di dati sql
     ***************************************************/
    mod_grid = new QSqlRelationalTableModel(this);
    mod_grid->setTable("fattura_vendita");
    elenco_documento = new ElencoDocumento(Documenti::fatture_vendita(),
            {tab_view, cerca1, cerca_txt, id, posto_dettaglio}, mod_grid, this);
    SchedaComune::proporzioni(divisore,6,5);
    tab_view->setItemDelegateForColumn(mod_grid->fieldIndex("tipo_fattura"), new DelegatoTipo(tab_view));
    tab_view->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);

    lista_prodotti();
    vis_dati_fattura_prodotti();
}



void fattura::stampa_fat(){

    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog ft(&printer,this);
    ft.setWindowFlags(Qt::Window);
    ft.setWindowTitle(qApp->translate("fattura","Anteprima di stampa."));
    connect(&ft,SIGNAL(paintRequested(QPrinter*)),SLOT(preview_view(QPrinter*)));
    ft.exec();
}

void fattura::preview_view(QPrinter *printer){

    Q_UNUSED(printer);
    Stampe *ft1 = new Stampe();
    ft1->stampa_fattura(printer,mod_grid);
}

void fattura::nuova_fattura_vendita_prodotti(){

    dg = new dialog_fattura(this);
    dg->exec();
}

void fattura::aggiorna_fattura_prodotti(){
    if(tab_view->selectionModel()->currentIndex().isValid()){
    QModelIndex modelIndex = tab_view->selectionModel()->currentIndex();
    int riga = modelIndex.row();
    QModelIndex newindex = modelIndex.sibling(riga,0);
    tab_view->setCurrentIndex(newindex);
    agg_fatt_prodotti(newindex);
    }
    else
    {
        QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Selezionare una riga da modificare..."));
    }
}

void fattura::agg_fatt_prodotti(QModelIndex index){
    if(index.row() < mod_grid->rowCount()){
        const QSqlRecord record = mod_grid->record(index.row());
        fattura_rg schermata(this, record.value("tipo_fattura").toString());
        schermata.carica(record.value("id").toInt());
        schermata.exec();
    }
    vis_dati_fattura_prodotti();
    lista_prodotti();
}

//Le fatture proforma non contano nel numero e nel totale
void fattura::vis_dati_fattura_prodotti()
{
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "select count(id),coalesce(sum(totale),0) from fattura_vendita where anno_ins=? and tipo_fattura<>?",
                QVariantList() << Documenti::esercizio() << Tipi::Proforma);
    if(query.next()){
        tot_fatt->setText(query.value(0).toString());
        tot_eur->setText(StampaComune::euro(query.value(1)));
    }
}

void fattura::elimina_fattura(){

            if (!id->text().isEmpty())
            {
                // Si controlla che il cd_voce non sia usato in Spese o Budget


                        QMessageBox *box= new QMessageBox(this);
                        box->setWindowTitle("FabariaGest");
                        box->setInformativeText(qApp->translate("fattura","Vuoi eliminare veramente \n il record selezionato?....")
                    +"\n"+qApp->translate("fattura","Il magazzino viene aggiornato di conseguenza."));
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

void fattura::elimina_riga(){

    // Se si passano i controlli di cui sopra si procede all'eliminazione
    QStringList avvisi;
    try{
        Documenti::elimina(Documenti::fatture_vendita(), id->text().toInt(), Documenti::esercizio(), &avvisi);
        id->setText("");
    }
    catch(const FabariaException &e)
    {
        //Messaggio all'utente; il resto della funzione non va eseguito
        Defines::segnalaErrore(e.what());
        return;
    }
    RigheDocumento::mostraAvvisi(this, avvisi);
    lista_prodotti();
    vis_dati_fattura_prodotti();
}

void fattura::lista_prodotti(){
    mod_grid->setTable("fattura_vendita");
    mod_grid->setFilter(elenco_documento->condizione());

    mod_grid->setHeaderData(0,Qt::Horizontal,qApp->translate("fattura","ID"));
    mod_grid->setHeaderData(1,Qt::Horizontal,qApp->translate("fattura","Data"));
    mod_grid->setHeaderData(2,Qt::Horizontal,qApp->translate("fattura","Fornitore"));
    mod_grid->setHeaderData(3,Qt::Horizontal,qApp->translate("fattura","Tipo fattura"));
    mod_grid->setHeaderData(4,Qt::Horizontal,qApp->translate("fattura","Totale"));

    tab_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    tab_view->setSelectionMode(QAbstractItemView::SingleSelection);
    tab_view->setSortingEnabled(true);
    tab_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tab_view->verticalHeader()->hide();
    tab_view->setModel(mod_grid);
    mod_grid->select();
    SchedaComune::leggiTutto(mod_grid);
    elenco_documento->collega();
    tab_view->setColumnHidden(5,true);
    tab_view->setColumnHidden(6,true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("id_fornitore"),true);
    tab_view->setColumnHidden(mod_grid->fieldIndex("id_cliente"),true);
    vis_dati_fattura_prodotti();
}

void fattura::stampa_prodotti()
{
        if(tab_view->selectionModel()->currentIndex().isValid()){
        QPrinter printer(QPrinter::HighResolution);
        QPrintPreviewDialog preview(&printer);
        preview.setWindowFlags(Qt::Window);
        preview.setWindowTitle(qApp->translate("fattura","Anteprima di stampa fattura di vendita"));
        QIcon icon;
        icon = QIcon::fromTheme("anteprima");
        preview.setWindowIcon(icon);
        connect(&preview,SIGNAL(paintRequested(QPrinter*)),SLOT(preview_prodotti(QPrinter*)));
        preview.exec();
        }
        else{
            QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Selezionare una fattura da stampare..."));
        }
}

void fattura::preview_prodotti(QPrinter *printer)
{
    Q_UNUSED(printer);
    QModelIndex in = tab_view->selectionModel()->currentIndex();
    int riga = in.row();
    QModelIndex newindex = in.sibling(riga,0);
    tab_view->setCurrentIndex(newindex);
    tab_view->selectRow(riga);
    Stampe *pr = new Stampe();
    pr->stampa_fatt_vendita_libri(printer,mod_grid,newindex,id->text().toInt());
}

void fattura::esporta_pdf_prodotti()
{
    if(tab_view->selectionModel()->currentIndex().isValid()){
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("fattura","Esporta PDF"),
                                                    "*.pdf", qApp->translate("fattura","Pdf Files(*.pdf);;Tutti i file(*.*)"));

    if(fileName.isEmpty())
        return;
    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".pdf",Qt::CaseInsensitive))
        fileName += ".pdf";
       QPrinter *printer = new QPrinter(QPrinter::HighResolution);
       printer->setPageSize(QPageSize(QPageSize::A4));
       printer->setPageOrientation(QPageLayout::Portrait);
       Q_UNUSED(printer);
       printer->setOutputFormat(QPrinter::PdfFormat);
       printer->setOutputFileName(fileName);
       Stampe *st = new Stampe();
       st->stampa_fatt_vendita_libri(printer,mod_grid,tab_view->currentIndex(),id->text().toDouble());
    }
    else{
        QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Selezionare una riga da esportare"));
    }

}

void fattura::invia_email()
{
  pref *imp = new pref(this);
  if(settingsManager->generalValue("EmailServer/server_smtp",QVariant()).toString() != ""){
    if(tab_view->selectionModel()->currentIndex().isValid()){
      QModelIndex index = tab_view->selectionModel()->currentIndex();
    if(index.row() < mod_grid->rowCount()){
    QSqlRecord record = mod_grid->record(index.row());
    if(!record.isEmpty()){
      if(Tipi::fattura_di_vendita(record.value("tipo_fattura").toString())){
#if defined(Q_OS_WIN)
       QString fileName = settingsManager->generalValue("Cartella/destinazione",QVariant()).toString()+"\\"+Tipi::nome(record.value("tipo_fattura").toString())+"_"+record.value("id").toString()+"_"+record.value("data").toDate().toString("dd-MM-yyyy")+".pdf";
#else
       QString fileName = settingsManager->generalValue("Cartella/destinazione",QVariant()).toString()+"/"+Tipi::nome(record.value("tipo_fattura").toString())+"_"+record.value("id").toString()+"_"+record.value("data").toDate().toString("dd-MM-yyyy")+".pdf";
#endif
       QPrinter *printer = new QPrinter(QPrinter::HighResolution);
       printer->setPageSize(QPageSize(QPageSize::A4));
       printer->setPageOrientation(QPageLayout::Portrait);
       printer->setOutputFileName(fileName);
       Stampe *st = new Stampe();
       st->stampa_fatt_vendita_libri(printer,mod_grid,tab_view->currentIndex(),record.value("id").toString().toDouble());
       
       email = new email_send(this,record.value("id").toString().toDouble(),record.value("fornitore").toString(),record.value("data").toDate().toString("dd-MM-yyyy"),record.value("tipo_fattura").toString());
       
       QString nome_file = Tipi::nome(record.value("tipo_fattura").toString())+QString::fromUtf8(" N° ")+record.value("id").toString()+" del "+record.value("data").toDate().toString("dd-MM-yyyy");
       email->oggetto->setText(nome_file);
       email->a_email->setText(settingsManager->generalValue("EmailServer/mail", QVariant()).toString());
       //Visualizzo allegati
       QSqlQuery query_all = DatabaseSql::selectQueryExec("select * from allegati_email where id='"+Defines::testoSql(record.value("id").toString())+"'");
       if(query_all.next())
       {
	   update_all_email(record.value("id").toString().toDouble(),fileName);
	   if(settingsManager->generalValue("EmailServer/vis_allegati_fattura",QVariant()).toBool() == true)
	   {
	      email->vis_allegati();
	   }
	   email->vis_allegati_email();
	   email->show();
       }
       else{
	 insert_all_email(record.value("id").toString().toDouble(),fileName);
	 if(settingsManager->generalValue("EmailServer/vis_allegati_fattura",QVariant()).toBool() == true)
	 {
	      email->vis_allegati();
	 }
	 email->vis_allegati_email();
	 email->show();
       }
    }
    else{
      QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Non puoi inviare uno scontrino tramite email.\nNon e' previsto dalla normativa vigente..."));
    }
    }
    }
    }
    else{
        QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Selezionare una riga da inviare tramite email"));
    }
  }
  else{
    QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Imposta i paramentri di configurazione per l'invio delle email"));
    imp->tabWidget->setCurrentIndex(2);
    imp->exec();
  }
}

void fattura::insert_all_email(double id, QString fileName)
{
      QString query;
       
       query = "INSERT INTO allegati_email "
		     "VALUES('"+QString::number(id)+"','"+Defines::testoSql(fileName)+"','"+Defines::testoSql(QString(fileName.toLatin1().toBase64()))+"')";

      try{
       DatabaseSql::insertQuery(query, "allegati_email");
      }
      catch(const FabariaException &e)
      {
          //Messaggio all'utente; il resto della funzione non va eseguito
          Defines::segnalaErrore(e.what());
          return;
      }
}

void fattura::update_all_email(double id, QString fileName)
{
      QString query = "UPDATE allegati_email SET nome_file='"+Defines::testoSql(fileName)+"',"
		     " chiave_univoca='"+Defines::testoSql(QString(fileName.toLatin1().toBase64()))+"' WHERE id='"+QString::number(id)+"'";
	  
      try{
       DatabaseSql::updateQuery(query, "allegati_email");
      }
      catch(const FabariaException &e)
      {
          //Messaggio all'utente; il resto della funzione non va eseguito
          Defines::segnalaErrore(e.what());
          return;
      }
}

void fattura::trasforma()
{
    if(tab_view->selectionModel()->currentIndex().isValid()){
    QModelIndex index = tab_view->selectionModel()->currentIndex();
    if(index.row() < mod_grid->rowCount()){
    QSqlRecord record = mod_grid->record(index.row());
    if(!record.isEmpty()){
        if(record.value("tipo_fattura").toString() == Tipi::Proforma){
            const int numero = record.value("id").toInt();
            QStringList avvisi;
            try{
                DatabaseSql::Transazione transazione;
                DatabaseSql::updateQuery("UPDATE fattura_vendita SET tipo_fattura=? WHERE id=? AND anno_ins=?",
                                         "fattura_vendita", QVariantList() << Tipi::FatturaImmediata << numero
                                         << Documenti::esercizio());
                DatabaseSql::updateQuery("UPDATE scadenze SET tipo_doc=? WHERE tipo_doc=? AND num_doc=? AND doc_anno=?",
                                         "scadenze", QVariantList() << Tipi::FatturaImmediata << Tipi::Proforma
                                         << numero << Documenti::esercizio());
                //Diventando fattura la merce esce dal magazzino
                if(!RigheDocumento::scaricaResiduo(Documenti::righe(Documenti::fatture_vendita(), numero,
                        Documenti::esercizio(), Tipi::FatturaImmediata), &avvisi)){
                    RigheDocumento::mostraAvvisi(this, avvisi);
                    return;
                }
                transazione.conferma();
                QMessageBox::information(this,"FabariaGest",qApp->translate("fattura","Aggiornamento effettuato correttamente..."));
                RigheDocumento::mostraAvvisi(this, avvisi);
            }
            catch(const FabariaException &e){
                Defines::segnalaErrore(e.what());
            }
        }
        else{
            QMessageBox::information(this,"FabariaGest",qApp->translate("fattura","Impossibile cambiare il tipo di fattura..."));
        }
    }
    }
    }
    else{
       QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Selezionare una riga da trasformare"));
    }
    lista_prodotti();
}

void fattura::esporta_fatt_elett_forn()
{
   if(tab_view->selectionModel()->currentIndex().isValid()){
     QModelIndex modelIndex = tab_view->selectionModel()->currentIndex();
     int riga = modelIndex.row();
     QModelIndex newindex = modelIndex.sibling(riga,0);
     tab_view->setCurrentIndex(newindex);
     esporta_fatt_elettronica_fornitori(newindex);
   }
    else{
       QMessageBox::warning(this,"FabariaGest",qApp->translate("fattura","Selezionare una riga da\nesportare in fattura elettronica"));
    }
}

void fattura::esporta_fatt_elettronica_fornitori(QModelIndex index)
{
    if(index.row() < mod_grid->rowCount()){
    QSqlRecord record = mod_grid->record(index.row());
    if(!record.isEmpty()){
    if(record.value("tipo_fattura").toString() == Tipi::FatturaImmediata ||
      record.value("tipo_fattura").toString() == Tipi::FatturaAccompagnatoria)
    {
    fatt_elet = new fattura_elettronica(this,id->text().toInt(),mod_grid,index);

    QSqlQuery query = DatabaseSql::selectQueryExec("select coalesce(max(id),0)+1 from fatt_elettronica");
    QSqlQuery query_forn = DatabaseSql::selectQueryExec("select * from azienda");
    QSqlRecord rec = mod_grid->record(index.row());
    if(query.next() && query_forn.next()){
        if(query.value(0).toInt() == 0){
            fatt_elet->id_codice->setText(query_forn.value(2).toString());
            fatt_elet->tel_trasm->setText(query_forn.value(8).toString());
            fatt_elet->email_trasm->setText(query_forn.value(11).toString());
            fatt_elet->progree_invio->setText("1");
	    fatt_elet->lineEdit->setText(rec.value("id").toString());
	    fatt_elet->data_doc->setDate(rec.value("data").toDate());
	    fatt_elet->importo->setText(QString::number(rec.value("totale").toDouble(),'f',2));
            fatt_elet->show();
        }
        else{
            fatt_elet->id_codice->setText(query_forn.value(2).toString());
            fatt_elet->tel_trasm->setText(query_forn.value(8).toString());
            fatt_elet->email_trasm->setText(query_forn.value(11).toString());
            fatt_elet->progree_invio->setText(query.value(0).toString());
	    fatt_elet->lineEdit->setText(rec.value("id").toString());
	    fatt_elet->data_doc->setDate(rec.value("data").toDate());
	    fatt_elet->importo->setText(QString::number(rec.value("totale").toDouble(),'f',2));
            fatt_elet->show();
        }
    }
    }
    }
    }
}

void fattura::Popup(const QPoint &pt){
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

    QIcon icona;
    icona = QIcon::fromTheme("fattura");

    QIcon icon_mail;
    icon_mail = QIcon::fromTheme("posta");

    /***********************************************************
    *  @author Angelo Scarnà
    *  Menu a tendina
    ************************************************************/
    QAction* pAction1 = new QAction(qApp->translate("fattura","Trasforma fattura proforma in fattura"), this);
    pAction1->setIcon(icon);
    pAction1->setIconVisibleInMenu(true);
    QAction* pAction2 = new QAction(qApp->translate("fattura","Esporta in fattura elettronica"),this);
    pAction2->setIcon(icona);
    pAction2->setIconVisibleInMenu(true);
    QAction* pAction3 = new QAction(qApp->translate("fattura","Invia tramite email"),this);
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
        trasforma();
    }
    else if(pItem == pAction2)
    {
        esporta_fatt_elett_forn();
    }
    else if(pItem == pAction3)
    {
	invia_email();
    }
    }
}

fattura::~fattura()
{
}
