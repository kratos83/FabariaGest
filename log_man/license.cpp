#include "license.h"
#include "ui_license.h"
#include <fstream>
#include <iostream>
#include <QSignalMapper>
#include <QMessageBox>
#include <QDebug>
#include <QFile>
#include <QDataStream>
#include <QSettings>
#include <QDate>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QProcess>
#include "../fabaria/databasesql.h"
#include "../fabaria/defines.h"

using namespace std;
using namespace Defines;
using namespace DatabaseSql;

license::license(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::license)
{
    ui->setupUi(this);
    setWindowFlags(Qt::Dialog | Qt::WindowMaximizeButtonHint | Qt::WindowMinimizeButtonHint);
    connect(ui->canc,SIGNAL(clicked()),this,SLOT(esci()));
    connect(ui->next,SIGNAL(pressed()),SLOT(avanti()));
    connect(ui->back,SIGNAL(pressed()),SLOT(indietro()));
    connect(ui->accetto,SIGNAL(clicked(bool)),this,SLOT(button()));
    connect(ui->refur,SIGNAL(clicked(bool)),this,SLOT(page_stack()));
    QIcon ico(":/images/icons32x32.png");
    setWindowIcon(ico);
    setWindowTitle(qApp->translate("export_inv","Configurazione di avvio FabariaGest"));
    ui->next->setEnabled(false);
    ui->back->setEnabled(false);
    ui->canc->setEnabled(false);
    ui->stackedWidget->setCurrentIndex(0);
    read_conf();
}

void license::button(){

    if(ui->accetto->isChecked()){
        ui->canc->setEnabled(false);
        ui->next->setEnabled(true);
        ui->canc->setEnabled(false);
        QStringList list; 
        list << QString("MainLicenza='"+QString::number(ui->accetto->isChecked())+"'") << 
                QString("VersioneMain='freeware'");
        QString m_conf = list.join(",");
        updateConfigurazione(m_conf);
    }
    else{
        page_stack();
    }
}

void license::page_fine(){

    int pageNo = ui->stackedWidget->currentIndex();
    ui->stackedWidget->setCurrentIndex(pageNo+1);

       if(ui->page_6->isVisible()){
           ui->back->setVisible(false);
           ui->next->setVisible(false);
           ui->canc->setEnabled(true);
       }
}

void license::avanti(){
    page_fine();
}

void license::page_stack(){

    if(ui->refur->isChecked()){
        ui->next->setEnabled(false);
        ui->back->setEnabled(false);
        ui->canc->setEnabled(true);
    }
    else{
        button();
    }
}

void license::indietro(){
    int pageNo = ui->stackedWidget->currentIndex();
       if(pageNo<ui->stackedWidget->count()+1)
           ui->stackedWidget->setCurrentIndex(pageNo-1);
        else 
            ui->stackedWidget->setCurrentIndex(0);
}

void license::read_conf(){
        ui->next->setEnabled(false);
        ui->back->setEnabled(false);
        ui->canc->setEnabled(false);
        getConfigurazioneSql("MainLicecenza");
        getConfigurazioneSql("VersioneMain");
}

void license::esci(){

        //Il nuovo processo deve sopravvivere alla chiusura di quello corrente
        QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
        exit(0);
}

void license::closeEvent(QCloseEvent *event){
    event->ignore();
}

license::~license()
{
    delete ui;
}
