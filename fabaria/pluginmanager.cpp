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
#include "pluginmanager.h"
#include <QVersionNumber>
#include "ui_pluginmanager.h"
#include <QPluginLoader>
#include <QtXml>
#include <QDir>

#include <QDebug>
#include "settingsmanager.h"
#include "mainwindow.h"
#include "luxuryim.h"
#include "defines.h"
#include "databasesql.h"
#include "versione.h"

using namespace Defines;
using namespace DatabaseSql;

pluginmanager *manager =0;

pluginmanager::pluginmanager(QWidget *parent) : QDialog(parent)
{
    if(manager)
        delete manager;
    manager = this;

    setupUi(this);
    settings = new SettingsManager(this);
    //Cambia riga
    connect(treeWidget,SIGNAL(currentItemChanged(QTreeWidgetItem*,QTreeWidgetItem*)),this,SLOT(readPluginInfo(QTreeWidgetItem*)));
    //Clicca una volta per abilitare o disabilitare un plugin tramite il checkbox
    connect(treeWidget,SIGNAL(itemClicked(QTreeWidgetItem*,int)),this,SLOT(pluginDoubleClicked(QTreeWidgetItem*,int)));
    //Clicca per abilitare i dettagli dei plugin
    dett_plugin->setShortcut(tr("Ctrl+D"));
    connect(dett_plugin,SIGNAL(clicked()),this,SLOT(add_details()));
    
    //Chiudi plugin loader
    chiudi->setShortcut(tr("Ctrl+E"));
    connect(chiudi,SIGNAL(clicked()),this,SLOT(close()));
#if defined (Q_OS_LINUX) || defined (Q_OS_FREEBSD) || defined Q_OS_WIN
    pluginDir = new QDir( QCoreApplication::applicationDirPath()+"/plugin/" );
#elif defined Q_OS_MACX
    pluginDir = new QDir( QCoreApplication::applicationDirPath()+"/../PlugIns/" );
#endif

    treeWidget->header()->setSectionResizeMode(QHeaderView::Stretch);
    treeWidget->setColumnHidden(0,true);
    //I plugin si aggiornano insieme al programma
    treeWidget->setColumnHidden(3,true);
    loader = new QPluginLoader;
    
    dett_plugin->setEnabled(false);
}

void pluginmanager::leggiplugin(){

#if defined (Q_OS_LINUX) || defined (Q_OS_FREEBSD)
QStringList fileNames=pluginDir->entryList( QStringList("*.so"), QDir::Files, QDir::Name);
QString toLoad=getConfigurazioneSql("PluginLoad").toString();
#elif defined Q_OS_WIN
QStringList fileNames=pluginDir->entryList( QStringList("*.dll"), QDir::Files, QDir::Name);
QString toLoad=getConfigurazioneSql("PluginLoad").toString();
#elif defined (Q_OS_MACX)
QStringList fileNames=pluginDir->entryList( QStringList("*.dylib"), QDir::Files, QDir::Name);
QString toLoad=getConfigurazioneSql("PluginLoad").toString();
#endif
    QTreeWidgetItem *item;
    QString cname;

    foreach( QString fileName, fileNames ) {
        loader->setFileName( pluginDir->absoluteFilePath(fileName) );
        QObject *plugin=loader->instance();
        if ( plugin ) {
            cname=QString::fromLatin1( plugin->metaObject()->className() );
            if ( !pluginList.contains( cname ) ) {
                Interface_plugin *plif=qobject_cast<Interface_plugin*>( plugin );
                if(plif) {
                    pluginList.append( cname );
                    pluginLoaders.append(loader);
                    QStringList values;
                    values << fileName << plif->nameplugin() << "" << "" << plif->version() << plif->vendor();
                    item=new QTreeWidgetItem( treeWidget, values );
                    if(toLoad.contains(cname)){
                          item->setText( 2, qApp->translate("pluginmanager","Avviato...") );
			                item->setFlags(item->flags() | Qt::ItemIsUserCheckable); 
			                item->setCheckState(2, Qt::Checked);
                          QIcon icona = QIcon::fromTheme("conferma");
                          item->setIcon(2,icona);
                              emit pluginLoad( plugin, item );
                    }
                    else{
                        item->setText( 2, qApp->translate("pluginmanager","Disattivato...") );
			            item->setFlags(item->flags() | Qt::ItemIsUserCheckable); 
			            item->setCheckState(2, Qt::Unchecked);
                        QIcon icona = QIcon::fromTheme("rimuovi");
                        item->setIcon(2,icona);
                          emit pluginUnload( plugin, item );
                    }
                }
            }
        }
    }
}

void pluginmanager::readPluginInfo(QTreeWidgetItem *item){

    if(!item)
        return;

    loader->setFileName( pluginDir->absoluteFilePath( item->text(0) ) );
    QObject *plugin=loader->instance();
    if(plugin) {
        Interface_plugin *pi=qobject_cast<Interface_plugin*>( plugin );
        if(!pi)
            return;

        nome->setText(pi->nameplugin());
        autore->setText(pi->vendor());
        versione->setText(pi->version());
        descrizione->setText(pi->description());

        dett_plugin->setEnabled(true);
    }
}

void pluginmanager::add_details()
{

    if(!treeWidget->currentItem())
        return;

    loader->setFileName( pluginDir->absoluteFilePath( treeWidget->currentItem()->text(0) ) );
    QObject *plugin=loader->instance();
    if(plugin) {
        Interface_plugin *pi=qobject_cast<Interface_plugin*>( plugin );

        if(!pi)
            return;

        dettagli = new details_plugin(this,pi->nameplugin(),treeWidget->currentItem()->text(1),pi->vendor(),
                                      pi->version(),pi->description(),pi->name_menu(),pi->displayName(),
                                      pi->icona().pixmap(24,24));
        dettagli->exec();

    }
}

void pluginmanager::pluginDoubleClicked(QTreeWidgetItem *item, int column){

  if(column == 2){
    if(!item)
        return;

    loader->setFileName( pluginDir->absoluteFilePath( item->text(0) ) );
    QObject *plugin = loader->instance();
    if(plugin) {
        QString name=plugin->metaObject()->className();

        if( loadedList.contains(name) )
            emit pluginUnload(plugin,item);
        else
            emit pluginLoad(plugin,item);
    }
  }
}

void pluginmanager::pluginLoaded(const QString &plugin, bool loaded){

    if( loaded )
        loadedList.append( plugin );
    else
       loadedList.removeAll( plugin );
       
    updateConfigurazione("PluginLoad='"+Defines::testoSql(loadedList.join(","))+"'");
}

pluginmanager::~pluginmanager(){
}
