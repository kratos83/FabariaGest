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
/*********************************
  Classi FabariaGest
 ********************************/
#include "gestione_utenti.h"
#include "accesso.h"
#include "ui_mainwindow.h"
#include "mainwindow.h"
#include "aggiornamenti.h"
#include "pannello_scadenze.h"
#include "ricalcola_importi.h"
#include "rientro_magazzino.h"
#include "statistiche.h"
#include "classe.h"
#include "about.h"
#include "user.h"
#include "articoli.h"
#include "esci.h"
#include "pluginmanager.h"
#include "luxuryim.h"
#include "barra_laterale.h"
#include "aggiornamento_db.h"
#include "tema.h"
#include "minitutorial.h"
#include "../initdb/connessione.h"

/************************************
  Classi QT
 ************************************/
#include <QDateTime>
#include <QtCore>
#include <QCloseEvent>
#include <QMdiSubWindow>
#include <QMdiArea>
#include <QtSql/QtSql>
#include <QToolTip>
#include <QMessageBox>
#include <QDate>
#include <QSettings>
#include <QDesktopWidget>
#include <QDesktopServices>
#include <QApplication>
#include <QProcess>
#include <QTimer>
#include <QShortcut>

/*******************************
  Classi c++
 ******************************/
#include <fstream>
#include <iostream>
#include "defines.h"
#include "databasesql.h"
#include "versione.h"

using namespace Defines;
using namespace DatabaseSql;

MainWindow *form = 0;

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), mdiArea(0)
{
    if(form)
        delete form;
    form = this;

    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    QString st = "";
    titolo(st);
    interfaccia();
    read();
    core();
    createStatusBar();
    gestioneplugin();
    Tema::applica(getPreferenzeSql("SelTema").toString());
    aggiorna_barra();

}
void MainWindow::createActions(){

    minimizeAction = new QAction(qApp->translate("MainWindow","Mi&nimiza"), this);
    connect(minimizeAction, SIGNAL(triggered()), this, SLOT(hide()));

    maximizeAction = new QAction(qApp->translate("MainWindow","Ma&ssimiza"), this);
    connect(maximizeAction, SIGNAL(triggered()), this, SLOT(showMaximized()));

    restoreAction = new QAction(qApp->translate("MainWindow","&Ripristina"), this);
    connect(restoreAction, SIGNAL(triggered()), this, SLOT(showNormal()));

    quitAction = new QAction(qApp->translate("MainWindow","&Esci"), this);
    connect(quitAction, SIGNAL(triggered()), this, SLOT(onclose()));

    ag_tray = new QAction(qApp->translate("MainWindow","Aggiorna"),this);

    impo = new QAction(qApp->translate("MainWindow","Impostazioni"),this);
    connect(impo,SIGNAL(triggered()),this,SLOT(settings()));
}

void MainWindow::createTrayIcon(){
    trayMenu = new QMenu(this);
    trayMenu->addAction(minimizeAction);
    trayMenu->addAction(maximizeAction);
    trayMenu->addAction(restoreAction);
    trayMenu->addSeparator();
    trayMenu->addAction(impo);
    trayMenu->addSeparator();
    trayMenu->addAction(quitAction);

    QIcon icon;
    icon.addPixmap(QPixmap(QString::fromUtf8(":/images/icons32x32.png")), QIcon::Normal, QIcon::Off);

    trayIcon = new QSystemTrayIcon(icon,this);
    trayIcon->setContextMenu(trayMenu);
    trayIcon->show();

}

void MainWindow::messageClicked(QSystemTrayIcon::ActivationReason reason){

    switch(reason){
    case QSystemTrayIcon::Trigger:
        hide();
        break;
    case QSystemTrayIcon::DoubleClick:
        showNormal();
        break;
    default:
        ;
    }
}

void MainWindow::setVisible(bool visible){
    minimizeAction->setEnabled(visible);
    maximizeAction->setEnabled(!isMaximized());
    restoreAction->setEnabled(isMaximized() || !visible);
    QMainWindow::setVisible(visible);
}

void MainWindow::interfaccia(){

    pluginDir = new QDir( QCoreApplication::applicationDirPath()+"/plugin/" );
    loader = new QPluginLoader;

    //Menu laterale a sinistra, finestre di lavoro a destra
    QWidget *centro = new QWidget(this);
    barra = new BarraLaterale(centro);
    mdiArea = new QMdiArea(centro);
    mdiArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mdiArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mdiArea->setBackground(palette().window());
    QHBoxLayout *affiancate = new QHBoxLayout(centro);
    affiancate->setContentsMargins(0,0,0,0);
    affiancate->setSpacing(0);
    affiancate->addWidget(barra);
    affiancate->addWidget(mdiArea, 1);
    setCentralWidget(centro);
    connect(barra,&BarraLaterale::home,this,&MainWindow::vai_home);
    connect(barra,&BarraLaterale::sostieni,this,&MainWindow::open_link);
    //Il menu laterale resta aperto o chiuso come l'ultima volta
    barra->imposta_chiusa(settingsManager->generalValue("Interfaccia/menuLateraleChiuso",false).toBool());
    connect(barra,&BarraLaterale::chiusa_cambiata,this,[this](bool chiusa){
        settingsManager->setGeneralValue("Interfaccia/menuLateraleChiuso",chiusa);
    });
    connect(new QShortcut(QKeySequence(Qt::Key_F9),this),&QShortcut::activated,barra,&BarraLaterale::alterna);

    connect(actionAbout_2,SIGNAL(triggered()),this,SLOT(onactionAbout()));
    actionAbout_2->setIconVisibleInMenu(true);
    actionAbout_2->setShortcut(qApp->translate("MainWindow","Ctrl+H"));
    connect(close_ac,SIGNAL(triggered()),this,SLOT(onclose()));
    close_ac->setIconVisibleInMenu(true);
    close_ac->setShortcut(qApp->translate("MainWindow","Ctrl+ESC"));
    connect(action_articoli,SIGNAL(triggered()),this,SLOT(onarticoli()));
    action_articoli->setIconVisibleInMenu(true);
    action_articoli->setShortcut(qApp->translate("MainWindow","Ctrl+A"));
    connect(clienti,SIGNAL(triggered()),this,SLOT(onclienti()));
    clienti->setIconVisibleInMenu(true);
    clienti->setShortcut(qApp->translate("MainWindow","Ctrl+G"));
    actionCaterorie_libri->setIconVisibleInMenu(true);
    connect(actionAbout_Qt,SIGNAL(triggered()),this,SLOT(onactiondatabasetriggered()));
    actionAbout_Qt->setIconVisibleInMenu(true);
    connect(actionPreferenze,SIGNAL(triggered()),this,SLOT(settings()));
    actionPreferenze->setIconVisibleInMenu(true);
    connect(actionCaterorie_libri,SIGNAL(triggered()),this,SLOT(categorie()));;
    connect(actionCalcola_codicefiscale,SIGNAL(triggered()),this,SLOT(gest_codfisc()));
    connect(actionAnagrafica_pagamenti,SIGNAL(triggered()),this,SLOT(gest_pagamento()));
    connect(actionCausali_di_trasporto,SIGNAL(triggered()),this,SLOT(gest_causali()));
    connect(actionAnagrafica_iva,SIGNAL(triggered()),this,SLOT(gest_iva()));
    connect(actionAnagrafica_azienda,SIGNAL(triggered()),this,SLOT(azienda_cod()));
    connect(actionAnagrafica_banche,SIGNAL(triggered()),this,SLOT(gest_banca()));
    connect(actionFattura_d_aquisto,SIGNAL(triggered()),this,SLOT(gest_fatt_acq()));
    connect(actionAnagraficafornitori,SIGNAL(triggered()),this,SLOT(gest_fornitori()));
    connect(actionFattura_di_vendita_2,SIGNAL(triggered()),this,SLOT(gest_fattura_v()));
    connect(actionCarico_magazzino,SIGNAL(triggered()),this,SLOT(vis_carico_magazzino()));
    connect(actionScarico_magazzino,SIGNAL(triggered()),this,SLOT(vis_scarico_magazzino()));
    connect(actionInstalla_plugin,SIGNAL(triggered()),this,SLOT(installa_plugin()));
    connect(actionGestione_misure,SIGNAL(triggered()),this,SLOT(gest_misure()));
    connect(actionGestione_scadenze,SIGNAL(triggered()),this,SLOT(gest_scadenze()));
    connect(actionRiba_da_emettere,SIGNAL(triggered()),this,SLOT(gest_dist_riba()));
    connect(actionChiudi_anno_contabile,SIGNAL(triggered()),this,SLOT(gest_anno_cont()));
    connect(actionSeleziona_anno_esercizio,SIGNAL(triggered()),this,SLOT(gest_sel_anno()));
    connect(actionGestione_preventivi,SIGNAL(triggered()),this,SLOT(gest_preventivi()));
    connect(actionAnagrafica_listini,SIGNAL(triggered()),this,SLOT(gest_listini()));
    connect(actionGestione_ordini,SIGNAL(triggered()),this,SLOT(gest_ordini()));
    connect(actionGestione_DDT,SIGNAL(triggered()),this,SLOT(gest_ddt()));
    connect(actionAggiorna_database,SIGNAL(triggered()),this,SLOT(aggiorna_database()));
    connect(actionVisualizza_storico_email,SIGNAL(triggered()),this,SLOT(vis_storico_mail()));
    connect(actionRicerca_aggiornamento,SIGNAL(triggered()),this,SLOT(gest_update()));
    connect(actionVisualizza_statitiche,SIGNAL(triggered()),this,SLOT(gest_statistiche()));
    connect(actionRegistro_iva,SIGNAL(triggered()),this,SLOT(gest_registro_iva()));
    connect(actionAnagrafica_agenti,SIGNAL(triggered()),this,SLOT(gest_agenti()));
    connect(actionSituazione_agenti_2,SIGNAL(triggered()),this,SLOT(gest_riep_agenti()));
    connect(actionSeleziona_azienda,SIGNAL(triggered()),this,SLOT(selAzienda()));
    connect(actionCrea_magazzino,SIGNAL(triggered()),this,SLOT(createMagazzino()));
    connect(actionSeleziona_magazzino,SIGNAL(triggered()),this,SLOT(setMagazzino()));
    connect(actionAbout_qt,&QAction::triggered,qApp,&QApplication::aboutQt);
    connect(actionDodumentazione,&QAction::triggered,[](){
        QDesktopServices::openUrl(QUrl("https://codelinsoft.it/docs/fabariagest/documentazione.html"));
    });
    onwid();
    azienda_ok();
    //Controllo dei documenti salvati con importi errati
    QAction *ricalcolo = menuStrumenti_2->addAction(QIcon::fromTheme("aggiorna"),
            qApp->translate("MainWindow","Ricalcola importi dei documenti..."));
    connect(ricalcolo,&QAction::triggered,this,&MainWindow::gest_ricalcolo);
    QAction *rientro = menuStrumenti_2->addAction(QIcon::fromTheme("aggiorna"),
            qApp->translate("MainWindow","Rimetti in magazzino la merce di preventivi e ordini..."));
    connect(rientro,&QAction::triggered,this,&MainWindow::gest_rientro);
    //Utenti e permessi: li gestisce l'amministratore; agli altri restano disabilitate
    //le funzioni che non sono state concesse
    QAction *utenti = menuStrumenti_2->addAction(QIcon::fromTheme("utenti"),
            qApp->translate("MainWindow","Utenti e permessi..."));
    connect(utenti,&QAction::triggered,this,[this](){ GestioneUtenti(this).exec(); });
    if(!Accesso::amministratore()){
        //Questi richiedono i diritti completi sul database: restano all'amministratore
        for(QAction *azione : {utenti, actionAggiorna_database, actionBackup_e_ripristino_con_DropBox})
            azione->setEnabled(false);
    }
    //Le sezioni che l'utente non vede
    const QList<QPair<QString,QList<QAction*> > > voci{
        {"clienti", {clienti}}, {"fornitori", {actionAnagraficafornitori}}, {"agenti", {actionAnagrafica_agenti}},
        {"articoli", {action_articoli}},
        {"tabelle", {actionCaterorie_libri, actionAnagrafica_pagamenti, actionCausali_di_trasporto, actionAnagrafica_iva,
                     actionAnagrafica_banche, actionAnagrafica_listini, actionGestione_misure}},
        {"magazzino", {actionCarico_magazzino, actionScarico_magazzino}},
        {"preventivi", {actionGestione_preventivi}}, {"ordini", {actionGestione_ordini}}, {"ddt", {actionGestione_DDT}},
        {"fatture", {actionFattura_di_vendita_2}}, {"acquisti", {actionFattura_d_aquisto}},
        {"scadenze", {actionGestione_scadenze, actionRiba_da_emettere}}, {"registro_iva", {actionRegistro_iva}},
        {"statistiche", {actionVisualizza_statitiche}}, {"provvigioni", {actionSituazione_agenti_2}},
        {"email", {actionVisualizza_storico_email}},
        {"codice_fiscale", {actionCalcola_codicefiscale, fiscale}},
        {"azienda", {actionAnagrafica_azienda}}, {"scelta_azienda", {actionSeleziona_azienda}},
        {"magazzini", {actionCrea_magazzino}}, {"scelta_magazzino", {actionSeleziona_magazzino}},
        {"scelta_anno", {actionSeleziona_anno_esercizio}}, {"chiusura_anno", {actionChiudi_anno_contabile}},
        {"ricalcolo", {ricalcolo}}, {"rientro", {rientro}}, {"preferenze", {actionPreferenze}},
        {"plugin", {actionGestione_plugin, actionInstalla_plugin}}};
    for(const auto &voce : voci)
        if(!Accesso::puo("vedi."+voce.first))
            for(QAction *azione : voce.second)
                azione->setEnabled(false);
    if(!Accesso::puo("vedi.scadenze"))
        pannello_scadenze->hide();
    if(Accesso::attivo())
        QMainWindow::statusBar()->addPermanentWidget(new QLabel(qApp->translate("MainWindow","Utente: %1 (%2)")
                .arg(Accesso::corrente().nome, Accesso::nomeRuolo(Accesso::corrente().ruolo)), this));
    createActions();
    //Le preferenze si aprono anche dall'icona vicino all'orologio
    impo->setEnabled(Accesso::puo("vedi.preferenze"));
    createTrayIcon();
    connect(trayIcon, SIGNAL(activated(QSystemTrayIcon::ActivationReason)),this,SLOT(messageClicked(QSystemTrayIcon::ActivationReason)));
}

void MainWindow::open_link()
{
      QString apri_link = "https://codelinsoft.it/sostienici/";
      QDesktopServices::openUrl(QUrl(apri_link));
}

void MainWindow::onwid(){

    //Pagina iniziale con le scadenze
    QWidget *pagina = new QWidget;
    pannello_scadenze = new PannelloScadenze(pagina);
    QVBoxLayout *disposizione = new QVBoxLayout(pagina);
    disposizione->addWidget(pannello_scadenze);
    connect(pannello_scadenze,&PannelloScadenze::apriGestione,this,&MainWindow::gest_scadenze);
    connect(pannello_scadenze,&PannelloScadenze::apriScadenza,this,&MainWindow::apri_scadenza);

    pagina_iniziale = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    pagina_iniziale->setWidget(pagina);
    mdiArea->addSubWindow(pagina_iniziale);
    pagina->showMaximized();
}

void MainWindow::vai_home()
{
    mdiArea->setActiveSubWindow(pagina_iniziale);
    pagina_iniziale->showMaximized();
}

void MainWindow::aggiorna_barra()
{
    barra->popola({{menuAnagrafica,"utenti"}, {menuDocumenti,"documento"}, {menuMagazzino,"magazzino"},
                   {menuGestione,"calendario"}, {menuGestione_iva,"grafico"}, {menuStrumenti_2,"impostazioni"},
                   {menuInformazioni,"informazioni"}}, close_ac);
}

void MainWindow::reload_all()
{
    pannello_scadenze->aggiorna();
}

void MainWindow::gest_scadenze()
{
    if(gia_aperta<scadenze>())
        return;
    sc_fatt = new scadenze(this);
    sc_fatt->setWindowModality(Qt::WindowModal);

    QMdiSubWindow *ws_az = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    ws_az->setWidget(sc_fatt);
    mdiArea->addSubWindow(ws_az);
    connect(sc_fatt,SIGNAL(destroyed()),ws_az,SLOT(deleteLater()));
    sc_fatt->showMaximized();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura gestione scadenze...."));
}

void MainWindow::gest_rientro()
{
    RientroMagazzino finestra(this);
    finestra.exec();
}

void MainWindow::gest_ricalcolo()
{
    RicalcolaImporti finestra(this);
    finestra.exec();
}

void MainWindow::apri_scadenza(int id)
{
    //Dalla pagina iniziale si va alla gestione, gia' aperta o no, senza avvisi
    if(scadenze *aperta = gia_aperta<scadenze>(false))
        sc_fatt = aperta;
    else
        gest_scadenze();
    sc_fatt->mostra(id);
}

void MainWindow::gestioneplugin(){
    new pluginmanager(this);

    connect(this,SIGNAL(pluginLoaded(const QString &,bool)),manager,SLOT(pluginLoaded(const QString &,bool)));
    connect(manager,SIGNAL(pluginLoad(QObject*,QTreeWidgetItem*)),this,SLOT(pluginLoad(QObject*,QTreeWidgetItem*)));
    connect(manager,SIGNAL(pluginUnload(QObject*,QTreeWidgetItem*)),this,SLOT(pluginUnload(QObject*,QTreeWidgetItem*)));

    connect(actionGestione_plugin,SIGNAL(triggered()),manager,SLOT(exec()));

    manager->leggiplugin();
}

void MainWindow::pluginLoad(QObject *plugin, QTreeWidgetItem *item){

    bool loaded = true;
    
    if (loaded && qobject_cast<Interface_plugin*>(plugin))
        loaded = loadImPlugin( plugin );

    if(loaded){
        item->setText( 2, qApp->translate("MainWindow","Avviato...") );
        QString ic = ":/images/dialog-ok-apply.png";
        QIcon icona(ic);
        item->setIcon(2,icona);

        emit pluginLoaded( plugin->metaObject()->className(), true );
    } else {
       pluginUnload( plugin, item );
    }
    qDebug() << "True plugin" << plugin->metaObject()->className();
}

void MainWindow::pluginUnload(QObject *plugin, QTreeWidgetItem *item){

    if( qobject_cast<Interface_plugin*>(plugin) )
        unloadImPlugin( plugin );

    item->setText( 2, qApp->translate("MainWindow","Disattivato...") );
    QString ic = ":/images/list-remove.png";
    QIcon icona(ic);
    item->setIcon(2,icona);
    item->setSelected(false);
    qDebug() << "False plugin" << plugin->metaObject()->className();
    emit pluginLoaded( plugin->metaObject()->className(), false );
    delete plugin;
}

bool MainWindow::unloadImPlugin(QObject *pl){
    Interface_plugin *in = qobject_cast<Interface_plugin*>(pl);
    //Disabilito plugin
    removePopulateMenus(pl);
    in->pluginUnload();
    return false;
}

bool MainWindow::loadImPlugin(QObject *plug){
    Interface_plugin *inter = qobject_cast<Interface_plugin*>(plug);
    //Avvio plugin
    populateMenus(plug);
    inter->pluginLoad();
    return true;
}

void MainWindow::populateMenus(QObject *plugin){
    Interface_plugin *in = qobject_cast<Interface_plugin *>(plugin);

    QMenu *menu = 0;
    if(in->name_menu() == qApp->translate("MainWindow","Strumenti"))
        menu = menuStrumenti_2;
    else if(in->name_menu() == qApp->translate("MainWindow","Anagrafica"))
        menu = menuAnagrafica;
    else if(in->name_menu() == qApp->translate("MainWindow","Gestione"))
        menu = menuDocumenti;
    else if(in->name_menu() == qApp->translate("MainWindow","Plugin"))
        menu = menuPlugin_2;
    if(menu)
        addToMenu(plugin,in->icona(),in->nameplugin(),menu,SLOT(avvia_widget()));
    //Il menu laterale si aggiorna quando il caricamento e' finito
    QTimer::singleShot(0,this,&MainWindow::aggiorna_barra);
}

void MainWindow::addToMenu(QObject *plugin, QIcon ico, const QString &name, QMenu *menu_add, const char *member){

    //L'azione appartiene al plugin: sparisce quando il plugin viene scaricato
    QAction *action = new QAction(ico,name, plugin);
    //I plugin lavorano direttamente sul database
    action->setEnabled(Accesso::puo("vedi.plugin"));
    connect(action, SIGNAL(triggered()), this, member);
    menu_add->addAction(action);
}

void MainWindow::removePopulateMenus(QObject *)
{
    QTimer::singleShot(0,this,&MainWindow::aggiorna_barra);
}

void MainWindow::avvia_widget(){

    QAction *action = qobject_cast<QAction *>(sender());
    Interface_plugin *iBrush = qobject_cast<Interface_plugin *>(action->parent());
    QString brush = action->text();
    brush = iBrush->nameplugin();
    iBrush->creaWidget()->show();
}

void MainWindow::avvia_backup(){
#if defined (Q_OS_LINUX) || defined (Q_OS_FREEBSD)
    QString fileName = "libbackup_restore_db.so";
    loader->setFileName( pluginDir->absoluteFilePath(fileName) );
    QObject *plugin=loader->instance();
    if(plugin){
        Interface_plugin *plif=qobject_cast<Interface_plugin*>( plugin );
        if(plif)
            plif->creaWidget()->show();
    }
#elif defined (Q_OS_WIN)
    QString fileName = "backup_restore_db.dll";
    loader->setFileName( pluginDir->absoluteFilePath(fileName) );
    QObject *plugin=loader->instance();
    if(plugin){
        Interface_plugin *plif=qobject_cast<Interface_plugin*>( plugin );
        if(plif)
            plif->creaWidget()->show();
    }
#elif defined (Q_OS_MACX)
    QString fileName = "backup_restore_db.dylib";
    loader->setFileName( pluginDir->absoluteFilePath(fileName) );
    QObject *plugin=loader->instance();
    if(plugin){
        Interface_plugin *plif=qobject_cast<Interface_plugin*>( plugin );
        if(plif)
            plif->creaWidget()->show();
    }
#endif
}

void MainWindow::core(){
    if(getConfigurazioneSql("BackupDate").toDate().addDays(14) < QDate::currentDate() ){
            QMessageBox *box= new QMessageBox(this);
            box->setWindowTitle("FabariaGest");
            box->setText("Backup");
            box->setInformativeText(qApp->translate("MainWindow","Sono passati 15 giorni senza eseguire un backup.\nVuoi eseguirlo adesso?"));
            box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
            box->setDefaultButton(QMessageBox::Ok);
            int ret = box->exec();
            switch(ret){
            case QMessageBox::Ok:
                 //Open backup
                 avvia_backup();
                 updateConfigurazione("BackupDate='"+Defines::testoSql(QDate::currentDate().toString("yyyy-MM-dd"))+"'");
                 box->close();
                 break;
            case QMessageBox::Cancel:
                 //Close
                 updateConfigurazione("BackupDate='"+Defines::testoSql(QDate::currentDate().toString("yyyy-MM-dd"))+"'");
                 box->close();
                 break;
            }
          }
}

void MainWindow::avvio_licenza(){

        lic = new license(this);
        lic->read_conf();
        lic->exec();
}

void MainWindow::azienda_ok(){
    QSqlQuery query = DatabaseSql::selectQueryExec("select * from azienda");
            if(query.next()){

            }
            else{
                QMessageBox MsgBox;
                MsgBox.setWindowTitle("FabariaGest");
                MsgBox.setText(qApp->translate("MainWindow","Errore"));
                MsgBox.setInformativeText(qApp->translate("MainWindow","Inserire i campi dell'azienda"));
                MsgBox.setIcon(QMessageBox::Warning);
                MsgBox.exec();
                azienda_cod();
            }
}

void MainWindow::azienda_cod(){

        azUi = new azienda(this);
        azUi->setWindowModality(Qt::WindowModal);
        azUi->exec();
        QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica azienda...."));
}

void MainWindow::selAzienda()
{
     m_input = new InputDialogCombo(this);
     connect(m_input,SIGNAL(SetAzienda(QString)),this,SLOT(titolo(QString)));
     m_input->exec();
}

void MainWindow::vis_carico_magazzino()
{
    carico_mag *car_mag = new carico_mag(this);
    car_mag->exec();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura carico magazzino...."));
}

void MainWindow::vis_scarico_magazzino()
{
    scarico_mag *scar_mag = new scarico_mag(this);
    scar_mag->exec();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura scarico magazzino...."));
}

void MainWindow::gest_fattura_v(){
    if(gia_aperta<fattura>())
        return;
    fattura *fatt_v = new fattura(this);
    QMdiSubWindow *ws_fa = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    ws_fa->setWidget(fatt_v);
    mdiArea->addSubWindow(ws_fa);

    connect(fatt_v,SIGNAL(destroyed()),ws_fa,SLOT(deleteLater()));
    fatt_v->showMaximized();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura fattura di vendita...."));
}

void MainWindow::gest_banca(){

        banca = new banche(this);
        banca->setWindowModality(Qt::WindowModal);
        banca->exec();
        QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica banca...."));
}

void MainWindow::read(){

    if(getPreferenzeSql("menu").toBool() == 1)
        enable_menu();
    else
        disable_menu();
    
    if(getConfigurazioneSql("Esercizioconfigurazione").toString() == "")
        gest_sel_anno();
    else
        getConfigurazioneSql("Esercizioconfigurazione").toString();
    /***********************************************************
     * Impostazione font mainWindow
     ***********************************************************/
    QFont appfnt;
    appfnt.fromString(getPreferenzeSql("ApplicationFont").toString());
    QApplication::setFont(appfnt);

   if(getConfigurazioneSql("VersioneMain").toString() == "freeware"){
        QString t2 = "freeware";
        titolo(t2);
        actionPreferenze->setEnabled(true);
    }

   if(getPreferenzeSql("AutoEn").toBool() == 1)
       agg_automatico();
   else
       dis_agg_automatico();

   if(getConfigurazioneSql("MainLicenza").toBool() == 0)
       avvio_licenza();
}

void MainWindow::enable_menu(){
    QMainWindow::menuBar()->setVisible(true);
    retranslateUi(this);
}

void MainWindow::disable_menu(){
    QMainWindow::menuBar()->setVisible(false);
    retranslateUi(this);
}

void MainWindow::settings(){

        sh1 = new pref(this);
        sh1->setModal(true);
        connect(sh1,SIGNAL(load_plugins()),this,SLOT(read()));
        sh1->exec();
        QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura preferenze...."));
}

void MainWindow::agg_automatico(){
    QSystemTrayIcon::MessageIcon ts = QSystemTrayIcon::Information;
    trayIcon->showMessage("FabariaGest", qApp->translate("MainWindow","Aggiornamento automantico attivato"),ts, 15*10000);
    Aggiornamenti::controlla(this, false);
    ag_tray->setVisible(true);
}

void MainWindow::dis_agg_automatico(){
    QSystemTrayIcon::MessageIcon ts = QSystemTrayIcon::Information;
    trayIcon->showMessage("FabariaGest", qApp->translate("MainWindow","Aggiornamento automantico disattivato"),ts, 15*10000);
    ag_tray->setVisible(false);
}

void MainWindow::titolo(QString testo){

    QSqlQuery query = DatabaseSql::selectQueryExec("select * from azienda where id='"+Defines::testoSql(getConfigurazioneSql("AziendaID").toString())+"'");

    if(query.next()){
    QString str,title;
        title = "FabariaGest ";
        str = qApp->translate("MainWindow","rilasciato in licenza a ")+query.value(1).toString()+"  v. "+QString(FABARIA_VERSIONE)+"  ";
        setWindowTitle(title+str+testo);
    }
}

void MainWindow::categorie(){

        po = new porto(this);
        po->setWindowModality(Qt::WindowModal);
        po->exec();
        QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura categorie...."));
}

void MainWindow::onclose()
{
    esci *chiudi = new esci(this);
    chiudi->setWindowModality(Qt::WindowModal);
    chiudi->show();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Chiudi FabariaGest...."));
}

void MainWindow::onactionAbout()
{
    aboutUi = new about(this);
    aboutUi->setWindowModality(Qt::WindowModal);
    aboutUi->setWindowTitle(qApp->translate("MainWindow","About"));
    aboutUi->exec();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura about...."));
}

void MainWindow::gest_causali(){

    caus = new causali(this);
    caus->setWindowModality(Qt::WindowModal);
    caus->exec();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura causali di trasporto...."));
}

void MainWindow::gest_codfisc(){

    fisc = new cod_fisc(this);
    fisc->setWindowModality(Qt::WindowModal);
    fisc->show();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura calcolo codice fiscale...."));

}

void MainWindow::gest_pagamento(){

    pagamento = new pag(this);
    pagamento->setWindowModality(Qt::WindowModal);
    pagamento->exec();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica pagamento...."));
}

void MainWindow::gest_iva(){

    iv = new iva(this);
    iv->setWindowModality(Qt::WindowModal);
    iv->exec();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica iva..."));
}

void MainWindow::gest_fatt_acq(){
    if(gia_aperta<fatt_acq>())
        return;

    fatt = new fatt_acq(this);
    fatt->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *ws_fatt = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    ws_fatt->setWidget(fatt);
    mdiArea->addSubWindow(ws_fatt);

    connect(fatt,SIGNAL(destroyed()),ws_fatt,SLOT(deleteLater()));
    fatt->show();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura fattura d'acquisto...."));
}

void MainWindow::gest_fornitori(){
    if(gia_aperta<fornitori>())
        return;

    forn = new fornitori(this);
    apri_riepilogo(forn);
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica fornitori...."));
}

void MainWindow::onclienti()
{
    if(gia_aperta<user>())
        return;
    apri_riepilogo(new user(this));
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura utenti...."));
}



void MainWindow::onarticoli()
{
    if(gia_aperta<articoli>())
        return;
    art = new articoli(this);
    apri_riepilogo(art);
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica prodotti...."));
}

void MainWindow::onactiondatabasetriggered()
{
    MiniTutorial *mini = new MiniTutorial(this);
    mini->exec();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura documentazione FabariaGest...."));
}

void MainWindow::closeEvent(QCloseEvent *event){

    scrivi_posizione();
    event->ignore();
    onclose();
}

void MainWindow::createStatusBar(){
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Database inizializzato correttamente"));

}

void MainWindow::gest_misure()
{
    un = new misure(this);
    un->setWindowModality(Qt::WindowModal);
    un->exec();

    QMainWindow::statusBar()->showMessage(QString::fromUtf8(qApp->translate("MainWindow","Apertura gestione unità di misura...").toStdString().c_str()));
}

void MainWindow::gest_dist_riba()
{
    if(gia_aperta<distinta_riba>())
        return;
    riba = new distinta_riba(this);
    riba->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *sub_riba = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    sub_riba->setWidget(riba);
    mdiArea->addSubWindow(sub_riba);

    connect(riba,SIGNAL(destroyed()),sub_riba,SLOT(deleteLater()));
    riba->show();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura gestione riba..."));
}

void MainWindow::gest_anno_cont()
{
    anno_cont = new chiudi_anno_contabile(this);
    anno_cont->setWindowModality(Qt::WindowModal);
    anno_cont->show();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura gestione anno contabile..."));
}

void MainWindow::gest_sel_anno()
{
    sel_anno = new imposta_anno(this);
    sel_anno->setWindowModality(Qt::WindowModal);
    sel_anno->show();

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura selezione anno dell'esercizio..."));
}

void MainWindow::gest_preventivi()
{
    if(gia_aperta<preventivi>())
        return;
    prev = new preventivi(this);
    prev->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *sub_prev = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    sub_prev->setWidget(prev);
    mdiArea->addSubWindow(sub_prev);

    connect(prev,SIGNAL(destroyed()),sub_prev,SLOT(deleteLater()));
    prev->show();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura gestione preventivi..."));
}

void MainWindow::gest_listini()
{
    listino_gen = new listino(this);
    listino_gen->exec();
}

void MainWindow::gest_ordini()
{
    if(gia_aperta<ordine>())
        return;
    ord_acq_ven = new ordine(this);
    ord_acq_ven->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *sub_ordini = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    sub_ordini->setWidget(ord_acq_ven);
    mdiArea->addSubWindow(sub_ordini);

    connect(ord_acq_ven,SIGNAL(destroyed()),sub_ordini,SLOT(deleteLater()));
    ord_acq_ven->show();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura gestione ordini..."));
}

void MainWindow::gest_ddt()
{
    if(gia_aperta<ddt>())
        return;
    m_ddt = new ddt(this);
    m_ddt->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *sub_ddt = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    sub_ddt->setWidget(m_ddt);
    mdiArea->addSubWindow(sub_ddt);

    connect(m_ddt,SIGNAL(destroyed()),sub_ddt,SLOT(deleteLater()));
    m_ddt->show();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura gestione ddt..."));
}

void MainWindow::vis_storico_mail()
{
    if(gia_aperta<lista_invio_mail>())
        return;
    lista_email = new lista_invio_mail(this);
    lista_email->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *sub_email = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    sub_email->setWidget(lista_email);
    mdiArea->addSubWindow(sub_email);
    
    connect(lista_email,SIGNAL(destroyed()),sub_email,SLOT(deleteLater()));
    lista_email->show();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura storico email"));
}

void MainWindow::gest_statistiche()
{
    if(gia_aperta<statistiche>())
        return;
    apri_riepilogo(new statistiche(this));
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura statistiche"));
}

QList<QWidget*> MainWindow::schermate_aperte() const
{
    QList<QWidget*> aperte;
    for(QMdiSubWindow *sub : mdiArea->subWindowList())
        //Una schermata appena chiusa puo' esserci ancora, nascosta
        if(sub->widget() && !sub->widget()->isHidden())
            aperte << sub->widget();
    return aperte;
}

void MainWindow::porta_davanti(QWidget *schermata, bool avvisa)
{
    QMdiSubWindow *sub = qobject_cast<QMdiSubWindow*>(schermata->parentWidget());
    if(!sub)
        return;
    mdiArea->setActiveSubWindow(sub);
    sub->showMaximized();
    if(avvisa)
        QMessageBox::information(this,"FabariaGest",qApp->translate("MainWindow",
                "Questa schermata è già aperta: si continua in quella, senza aprirne un'altra."));
}

//Le schermate di riepilogo occupano l'area di lavoro
void MainWindow::apri_riepilogo(QDialog *finestra)
{
    finestra->setWindowModality(Qt::WindowModal);
    QMdiSubWindow *sub = new QMdiSubWindow(this,Qt::FramelessWindowHint);
    sub->setWidget(finestra);
    mdiArea->addSubWindow(sub);
    connect(finestra,SIGNAL(destroyed()),sub,SLOT(deleteLater()));
    //Chiusa anche con Esc, la schermata non deve lasciare un riquadro vuoto
    connect(finestra,&QDialog::finished,finestra,&QObject::deleteLater);
    sub->showMaximized();
    finestra->show();
}

void MainWindow::gest_registro_iva()
{
    iva_reg = new reg_iva(this);
    iva_reg->setWindowModality(Qt::WindowModal);
    
    iva_reg->exec();
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura registro iva..."));
} 

void MainWindow::gest_agenti()
{
    if(gia_aperta<agenti>())
        return;
    prov_agent = new agenti(this);
    apri_riepilogo(prov_agent);
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura anagrafica agenti"));
}

void MainWindow::gest_riep_agenti()
{
    if(gia_aperta<riep_agent>())
        return;
    apri_riepilogo(new riep_agent(this));
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura situazione agenti"));
}


MainWindow::~MainWindow()
{
    mdiArea->closeAllSubWindows();
    delete manager;
    delete settingsManager;
}

void MainWindow::ex(){

    //Il nuovo processo deve sopravvivere alla chiusura di quello corrente
    QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
    Accesso::registraUscita();
    exit(0);
}

void MainWindow::installa_plugin()
{
#if defined (Q_OS_WIN)
    const QString cartella = QCoreApplication::applicationDirPath()+"/plugin";
#elif defined (Q_OS_MACX)
    const QString cartella = QCoreApplication::applicationDirPath()+"/../PlugIns";
#else
    const QString cartella = QCoreApplication::applicationDirPath()+"/plugin";
#endif
    const QString fileName = QFileDialog::getOpenFileName(this, qApp->translate("MainWindow","Apri file"), QString(), qApp->translate("MainWindow","Plugin FabariaGest(*.zip);;Tutti i file(*.*)"));

    QString registro, avviso;
    if(!fileName.isEmpty() && extractFileZip(QDir::toNativeSeparators(fileName),cartella)){
        registro = qApp->translate("MainWindow","FabariaGest::Il plugin è stato installato correttamente");
        avviso = qApp->translate("MainWindow","Il plugin è stato installato correttamente...");
    }
    else{
        registro = qApp->translate("MainWindow","FabariaGest::Il plugin non è stato installato correttamente");
        avviso = qApp->translate("MainWindow","Il plugin non è stato installato correttamente...");
    }
    LOG_FILE(registro,LOG_INFO_ALL,QIODevice::Append);
    trayIcon->showMessage("FabariaGest", avviso, QSystemTrayIcon::Information, 15*10000);
    ag_tray->setVisible(false);
}

void MainWindow::changeEvent(QEvent *e)
{
    QMainWindow::changeEvent(e);
    switch (e->type()) {
    case QEvent::LanguageChange:
        retranslateUi(this);
        aggiorna_barra();
        break;
    case QEvent::PaletteChange:
        //Lo sfondo dell'area di lavoro segue il tema
        if(mdiArea)
            mdiArea->setBackground(palette().window());
        break;
    default:
        break;
    }
}

void MainWindow::moveEvent(QMoveEvent *)
{
    programma_salvataggio_posizione();
}

void MainWindow::resizeEvent(QResizeEvent *)
{
    programma_salvataggio_posizione();
}

//Spostando la finestra arrivano centinaia di eventi: si salva solo quando si ferma
void MainWindow::programma_salvataggio_posizione()
{
    if(!timer_posizione){
        timer_posizione = new QTimer(this);
        timer_posizione->setSingleShot(true);
        timer_posizione->setInterval(500);
        connect(timer_posizione,&QTimer::timeout,this,&MainWindow::scrivi_posizione);
    }
    timer_posizione->start();
}

void MainWindow::scrivi_posizione()
{
    QStringList list;
    QString m_list;
    if(!isMaximized())
    {
        list << QString("PosizionePOS='"+QString::number(pos().x())+","+QString::number(pos().y())+"'") 
             << QString("PosizioneSize='"+QString::number(size().width())+","+QString::number(size().height())+"'");
        m_list = list.join(",");
    }
    else{
        list << QString("PosizioneGeometry='"+Defines::testoSql(QString(saveGeometry().toBase64()))+"'") << QString("PosizioneStato='"+Defines::testoSql(QString(saveState().toBase64()))+"'")
            << QString("PosizioneMassimizza='"+QString::number(isMaximized())+"'");
        m_list = list.join(",");
    }
    updateConfigurazione(m_list);
}

void MainWindow::leggi_posizione()
{
    restoreGeometry(QByteArray::fromBase64(getConfigurazioneSql("PosizioneGeometry").toByteArray()));
    restoreState(QByteArray::fromBase64(getConfigurazioneSql("PosizioneStato").toByteArray()));

    //Posizione e dimensione sono salvate nel formato "x,y"
    const QStringList posizione = getConfigurazioneSql("PosizionePOS").toString().split(',');
    if(posizione.size() == 2)
        move(posizione.at(0).toInt(), posizione.at(1).toInt());
    const QStringList dimensione = getConfigurazioneSql("PosizioneSize").toString().split(',');
    if(dimensione.size() == 2)
        resize(dimensione.at(0).toInt(), dimensione.at(1).toInt());

    if(getConfigurazioneSql("PosizioneMassimizza").toBool() == true)
        showMaximized();
}

//Lo stesso controllo dell'avvio: serve per esempio dopo il ripristino di una copia vecchia
void MainWindow::aggiorna_database()
{
    if(AggiornamentoDb::passi().isEmpty()){
        QMessageBox::information(this,"FabariaGest",
                                 qApp->translate("MainWindow","Il database è già aggiornato."));
        return;
    }
    //Le schermate aperte leggono ancora il database vecchio: dopo l'aggiornamento il programma
    //riparte; rinunciando, o se non riesce, si chiude perche' il database non e' utilizzabile
    if(AggiornamentoDb::all_avvio(this))
        QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
    QCoreApplication::quit();
}

void MainWindow::createMagazzino()
{ 
    m_magazzino = new Magazzino(this);
    m_magazzino->exec();
    
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura magazzino..."));
}

void MainWindow::setMagazzino()
{
    m_mag = new SelezionaMag(this);
    m_mag->exec();
    
    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Apertura seleziona magazzino..."));
}

void MainWindow::gest_update()
{
    Aggiornamenti::controlla(this, true);

    QMainWindow::statusBar()->showMessage(qApp->translate("MainWindow","Lancio aggiornamento..."));
}
