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
#include "pref.h"
#include "stampa_comune.h"
#include <QListWidget>
#include <QListWidgetItem>
#include <QSettings>
#include "mainwindow.h"
#include <QtXml/QtXml>
#include <QtGui>
#include <QtSql>
#include <QSqlDatabase>
#include <QSysInfo>
#include "f_rest.h"
#include "articoli.h"
#include "tema.h"
#include "resizedialog.h"
#include "../initdb/connessione.h"
#include "databasesql.h"
#include "defines.h"
#include "tema.h"
#include "versione.h"
#include "aggiornamenti.h"

using namespace Defines;
using namespace DatabaseSql;

pref::pref(QWidget *parent) :
    QDialog(parent), Ui::pref()
{
    setupUi(this);
    setModal(true);
    //Esco dalla finestra di dialogo
    connect(chiudi,SIGNAL(clicked()),this,SLOT(close()));
    chiudi->setShortcut(qApp->translate("pref","Ctrl"));
    connect(menu_d,SIGNAL(pressed()),this,SLOT(menu_ex()));
    //Applico le impostazioni
    connect(apply,SIGNAL(clicked()),this,SLOT(applica()));
    apply->setShortcut(qApp->translate("pref","Ctrl+P"));
    connect(en_update,SIGNAL(clicked(bool)),this,SLOT(agg_en()));
    connect(ds_update,SIGNAL(clicked(bool)),this,SLOT(agg_dis()));
    connect(sel_tema,SIGNAL(currentIndexChanged(QString)),this,SLOT(seleziona_tema(const QString &)));
    connect(update_b,SIGNAL(clicked()),this,SLOT(self_update()));
    connect(open_image,SIGNAL(clicked()),this,SLOT(apri()));
    connect(open_db,SIGNAL(clicked()),this,SLOT(connetti_database()));
    connect(save_dir,SIGNAL(clicked()),this,SLOT(salva_cartella()));
    connect(es_wizard,SIGNAL(clicked()),this,SLOT(riesegui_procedura()));
    connect(db_locale,SIGNAL(clicked()),this,SLOT(usa_database_locale()));
    connect(use_auth, SIGNAL(clicked(bool)),this,SLOT(visEnAuth(bool)));
    pwd->setEchoMode(QLineEdit::Password);
    pwd_smtp->setEchoMode(QLineEdit::Password);
    settings = new SettingsManager(this);
    imageScene = new ImageScene(this);
    graphicsView = new QGraphicsView(imageScene, groupBox_7);
    graphicsView->setMouseTracking(true);
    gridLayout_11->addWidget(graphicsView, 0, 0, 1, 1);
    graphicsView->setStyleSheet("background-color: transparent");
    tabWidget->setTabIcon(0,QIcon::fromTheme("impostazioni"));
    tabWidget->setTabIcon(1,QIcon::fromTheme("conferma"));
    tabWidget->setTabIcon(2,QIcon(":/images/mail.png"));
    tabWidget->setTabIcon(3,QIcon::fromTheme("contanti"));
    tabWidget->setTabIcon(4,QIcon::fromTheme("fattura"));
    tabWidget->setTabIcon(5,QIcon::fromTheme("aggiornamento"));
    sel_tema->addItems(Tema::nomi());

    //Gli elenchi si riempiono prima, altrimenti la scelta salvata non si puo' mostrare
    vis_banca();
    vis_iva();
    readsettings();
    visagg();
    visEnAuth(getPreferenzeSql("EmailServerAuthSmtp").toBool());
}

void pref::readsettings(){

    menu_d->setChecked(getPreferenzeSql("menu").toBool());

    en_update->setChecked(getPreferenzeSql("AggEn").toBool());
    ds_update->setChecked(getPreferenzeSql("AggDis").toBool());

    ip->setText(settings->generalValue("DatabaseServer/indirizzoip").toString());
    porta->setValue(settings->generalValue("DatabaseServer/portadb",3306).toInt());
    db_rete->setText(settings->generalValue("DatabaseServer/nomedb").toString());
    utente->setText(settings->generalValue("DatabaseServer/userdb").toString());
    pwd->setText(Base64ToAscii(settings->generalValue("DatabaseServer/passdb").toString()));
    const bool in_rete = settings->generalValue("Database/databaselocale","locale").toString() == "server";
    db_in_uso->setText(in_rete ? qApp->translate("pref","In uso: database in rete (%1)").arg(ip->text())
                               : qApp->translate("pref","In uso: database di questo computer"));
    db_locale->setEnabled(in_rete);
    
    ser_smtp->setText(getPreferenzeSql("EmailServerSmtp").toString());
    porta_2->setCurrentText(getPreferenzeSql("EmailServerPortaSmtp").toString());
    prot_ssl->setChecked(getPreferenzeSql("EmailServerSSlSmtp").toBool());
    use_auth->setChecked(getPreferenzeSql("EmailServerAuthSmtp").toBool());
    user_smtp->setText(getPreferenzeSql("EmailServerUserAuthSmtp").toString());
    pwd_smtp->setText(Base64ToAscii(getPreferenzeSql("EmailServerPwdAuthSmtp").toString()));
    all_fatt->setChecked(getPreferenzeSql("EmailServerAllegatiFattura").toBool());
    email->setText(getPreferenzeSql("EmailServerMail").toString());

    dir_image->setText(getPreferenzeSql("ImageResizeDirImage").toString());
    images = image_resize(getPreferenzeSql("ImageResizeDirImage").toString());
    alt_larg = new QLabel("Larghezza logo "+QString::number(getPreferenzeSql("ImageResizeLarghezza").toInt())+" px\nAltezza logo     "+QString::number(getPreferenzeSql("ImageResizeAltezza").toInt())+" px",this);

    dir_save->setText(getPreferenzeSql("CartellaDestinazione").toString());
    sel_tema->setCurrentText(Tema::normalizza(getPreferenzeSql("SelTema").toString()));
    
    vis_banca_cmb->setCurrentText(getPreferenzeSql("ListaNomeBanca").toString());
    banca_imposta->setChecked(getPreferenzeSql("ListaBancaCheck").toBool());
    
    combo_iva->setCurrentText(getPreferenzeSql("ListaSelectIva").toString());
    checkBox_iva->setChecked(getPreferenzeSql("ListaIvaCheck").toBool());

    //FONT APPLICATION
    QFont fnt;
    fnt.fromString(getPreferenzeSql("ApplicationFont").toString());
    cmbFontName->setCurrentFont(fnt);
    spinFontSize->setValue(fnt.pixelSize());

    QFont appfnt;
    appfnt.fromString(getPreferenzeSql("ApplicationFont2").toString());
    cmbApplicationFontName->setCurrentFont(appfnt);
    spinApplicationFontSize->setValue(appfnt.pixelSize());

    //Lingua
    //Formato degli importi, con un esempio per ogni paese
    if(combo_valuta->count() == 0){
        const QList<QPair<QString,QString> > paesi{
            {"it_IT", qApp->translate("pref","Italia")},
            {"fr_FR", qApp->translate("pref","Francia")},
            {"de_DE", qApp->translate("pref","Germania")},
            {"de_AT", qApp->translate("pref","Austria")},
            {"es_ES", qApp->translate("pref","Spagna")},
            {"pt_PT", qApp->translate("pref","Portogallo")},
            {"nl_NL", qApp->translate("pref","Paesi Bassi")},
            {"fr_BE", qApp->translate("pref","Belgio")},
            {"en_IE", qApp->translate("pref","Irlanda")},
            {"el_GR", qApp->translate("pref","Grecia")},
            {"en_GB", qApp->translate("pref","Regno Unito")},
            {"it_CH", qApp->translate("pref","Svizzera (italiano)")},
            {"de_CH", qApp->translate("pref","Svizzera (tedesco)")},
            {"fr_CH", qApp->translate("pref","Svizzera (francese)")},
            {"en_US", qApp->translate("pref","Stati Uniti")},
            {"en_CA", qApp->translate("pref","Canada")},
            {"en_AU", qApp->translate("pref","Australia")},
            {"pt_BR", qApp->translate("pref","Brasile")},
            {"sq_AL", qApp->translate("pref","Albania")},
            {"pl_PL", qApp->translate("pref","Polonia")},
            {"ro_RO", qApp->translate("pref","Romania")},
            {"cs_CZ", qApp->translate("pref","Repubblica Ceca")},
            {"hu_HU", qApp->translate("pref","Ungheria")},
            {"sv_SE", qApp->translate("pref","Svezia")},
            {"nb_NO", qApp->translate("pref","Norvegia")},
            {"da_DK", qApp->translate("pref","Danimarca")},
        };
        combo_valuta->addItem(qApp->translate("pref","Euro, numeri come il computer"), QString());
        for(const QPair<QString,QString> &paese : paesi)
            combo_valuta->addItem(paese.second+":  "+StampaComune::importoInValuta(1234.5, 2, paese.first), paese.first);
    }
    combo_valuta->setCurrentIndex(qMax(0, combo_valuta->findData(getPreferenzeSql("Valuta").toString())));

    //Le voci sono: automatica, italiano, inglese. Vale per questo computer
    const QString lingua = settings->generalValue("Interfaccia/lingua_scelta").toString();
    comboBoxLingua->setCurrentIndex(lingua == "Italian" ? 1 : lingua == "English" ? 2 : 0);

    QPixmap px = images.getPixmap();
    imagePixmapItem = imageScene->addPixmap(px);
    gridLayout_8->addWidget(alt_larg,1,0,1,1);
    alt_larg->show();
}

void pref::menu_ex(){
    if(!form)
        return;
    if(menu_d->isChecked())
        form->disable_menu();
    else
        form->enable_menu();
}

void pref::agg_en(){
    if(en_update->isChecked() == true){
        update_b->setVisible(true);
    }
    else
        agg_dis();
}

void pref::agg_dis(){
    if(ds_update->isChecked() == true){
        update_b->setVisible(false);
    }
    else
        agg_en();
}

void pref::visagg(){

    if(getPreferenzeSql("AggEn").toBool() == true){
        update_b->setVisible(true);
    }
    else{
        update_b->setVisible(false);
    }

    if(getPreferenzeSql("AggDis").toBool() == true){
        update_b->setVisible(false);
    }
    else{
        update_b->setVisible(true);
    }

}

void pref::applica(){

    //FONT
    QFont selFont=cmbFontName->currentFont();
    if(spinFontSize->value() > 0)
        selFont.setPixelSize(spinFontSize->value());

    //Lingua: senza una scelta il programma segue il sistema
    const QString scelta = comboBoxLingua->currentIndex() == 1 ? "Italian"
                         : comboBoxLingua->currentIndex() == 2 ? "English" : "";
    settings->setGeneralValue("Interfaccia/lingua_scelta", scelta);
    const QString valuta = combo_valuta->currentData().toString();
    StampaComune::impostaValuta(valuta);
    //FONT APPLICATION
    QFont appfnt=cmbApplicationFontName->currentFont();
    if(spinApplicationFontSize->value() > 0)
        appfnt.setPixelSize(spinApplicationFontSize->value());
    if(getPreferenzeSql("id").toString() == "1")
    {    
        QStringList m_list;
        m_list << QString("menu='")+QVariant(menu_d->isChecked()).toString()+QString("'") << QString(QString("ApplicationFont='")+testoSql(selFont.toString())+QString("'")) << QString(QString("ApplicationFont2='")+testoSql(appfnt.toString())+QString("'")) << QString("AggEn='")+QVariant(en_update->isChecked()).toString()+QString("'") <<
        QString("AggDis='")+QVariant(ds_update->isChecked()).toString()+QString("'") << QString("AutoEn='")+QVariant(en_update->isChecked()).toString()+QString("'") << QString("AutoDis='")+QVariant(ds_update->isChecked()).toString()+QString("'") << QString(QString("SelTema='")+sel_tema->currentText()+QString("'")) <<
        QString(QString("EmailServerSmtp='")+testoSql(ser_smtp->text())+QString("'")) <<  QString(QString("EmailServerPortaSmtp='")+testoSql(porta_2->currentText())+QString("'")) << QString("EmailServerSSlSmtp='")+QVariant(prot_ssl->isChecked()).toString()+QString("'") << QString("EmailServerAuthSmtp='")+QVariant(use_auth->isChecked()).toString()+QString("'") <<
        QString(QString("EmailServerUserAuthSmtp='")+testoSql(user_smtp->text())+QString("'")) <<  QString(QString("EmailServerPwdAuthSmtp='")+pwd_smtp->text().toLatin1().toBase64()+QString("'")) << QString("EmailServerAllegatiFattura='")+QVariant(all_fatt->isChecked()).toString()+QString("'") << QString(QString("EmailServerMail='")+testoSql(email->text())+QString("'")) <<
        QString(QString("CartellaDestinazione='")+testoSql(dir_save->text())+QString("'")) << QString("ListaBancaCheck='")+QVariant(banca_imposta->isChecked()).toString()+QString("'") << QString(QString("ListaNomeBanca='")+testoSql(vis_banca_cmb->currentText())+QString("'")) << QString(QString("ListaSelectIva='")+testoSql(combo_iva->currentText())+QString("'")) <<
        QString("ListaIvaCheck='")+QVariant(checkBox_iva->isChecked()).toString()+QString("'") << QString(QString("LinguaMadre='")+linguaDelProgramma(scelta)+QString("'")) << QString("Valuta='")+valuta+QString("'");
        QString upd = m_list.join(",");
        updatePreferenze(upd);
    }
    else
    {
        QStringList m_list;
        m_list << QString("'")+QVariant(menu_d->isChecked()).toString()+QString("'") << QString(QString("'")+testoSql(selFont.toString())+QString("'")) << QString(QString("'")+testoSql(appfnt.toString())+QString("'")) << QString("'")+QVariant(en_update->isChecked()).toString()+QString("'") <<
        QString("'")+QVariant(ds_update->isChecked()).toString()+QString("'") << QString("'")+QVariant(en_update->isChecked()).toString()+QString("'") << QString("'")+QVariant(ds_update->isChecked()).toString()+QString("'") << QString(QString("'")+sel_tema->currentText()+QString("'")) <<
        QString(QString("'")+testoSql(ser_smtp->text())+QString("'")) <<  QString(QString("'")+testoSql(porta_2->currentText())+QString("'")) << QString("'")+QVariant(prot_ssl->isChecked()).toString()+QString("'") << QString("'")+QVariant(use_auth->isChecked()).toString()+QString("'") <<
        QString(QString("'")+testoSql(user_smtp->text())+QString("'")) <<  QString(QString("'")+pwd_smtp->text().toLatin1().toBase64()+QString("'")) << QString("'")+QVariant(all_fatt->isChecked()).toString()+QString("'") << QString(QString("'")+testoSql(email->text())+QString("'")) <<
        QString(QString("'")+testoSql(dir_save->text())+QString("'")) << QString("'")+QVariant(banca_imposta->isChecked()).toString()+QString("'") << QString(QString("'")+testoSql(vis_banca_cmb->currentText())+QString("'")) << QString(QString("'")+testoSql(combo_iva->currentText())+QString("'")) <<
        QString("'")+QVariant(checkBox_iva->isChecked()).toString()+QString("'") << QString(QString("'")+linguaDelProgramma(scelta)+QString("'")) << QString("'")+QString("")+QString("'") << QString("'")+QString("")+QString("'") << QString("'")+QString("")+QString("'")
               << QString("'")+valuta+QString("'");
        QString ins = m_list.join(",");
        insertPreferenze(ins);
    }
    dir_server();
    readsettings();
    emit load_plugins();
}

void pref::apri(){

if(getPreferenzeSql("id").toString() == "1"){
    QString fileName = QFileDialog::getOpenFileName(this,
                                                        qApp->translate("pref","Open File"), QString(),
                                        qApp->translate("pref","Images (*.png *.xpm *.jpg *.bmp);;Tutti i file(*.*);;JPG(*.jpg);;PNG(*.png);;BMP(*.bmp);;XPM(*.xpm)"));
        if (!fileName.isEmpty()) {
            QImage image(fileName);
            if (image.isNull()) {
                QMessageBox::information(this, qApp->translate("pref","FabariaGest"),
                                         qApp->translate("pref","Impossibile aprire %1.").arg(fileName));
                return;
            }
            QApplication::setOverrideCursor(Qt::WaitCursor);
            imageScene->clear();
            images = image_resize(fileName);
            QPixmap pix = images.getPixmap().mask();
            imagePixmapItem = imageScene->addPixmap(pix);
            imageScene->setSceneRect(imagePixmapItem->boundingRect());

            dir_image->setText(fileName);
            QApplication::restoreOverrideCursor();
            label_file();

            QStringList m_up;
            m_up << QString("ImageResizeDirImage='")+testoSql(fileName)+QString("'") << QString("ImageResizeLarghezza='")+QString::number(images.getPixmap().width())+QString("'")
                 << QString("ImageResizeAltezza='")+QString::number(images.getPixmap().height())+QString("'");
            QString _up;
            _up = m_up.join(",");
            updatePreferenze(_up);
            
        }
        imageScene->clear();
        readsettings();
    }
    else
        QMessageBox::warning(this,"FabariaGest",qApp->translate("pref","Per aprire il logo per la fattura bisogna salvare i dati."));
}

void pref::save_file(){

      if(images.getPixmap().width() > 250 && images.getPixmap().height() >135)
      {
	   QMessageBox::critical(this,"FabariaGest",qApp->translate("pref","Impossibile salvare l'immagine.\n"
				    "Il formato deve essere 250x135")
      );
      }
      else{
	QString fileName = QFileDialog::getSaveFileName(this,
                                qApp->translate("pref","Salva le immagini"),
                                QString(),
                                qApp->translate("pref","Images (*.png);;Tutti i file(*.*);;PNG(*.png)"));
            if (fileName.length() != 0) {
                    // Aggiunge estensione alla fine del file se non c'è
                    if (fileName.indexOf(".png") < 0) {
                        fileName += ".png";
                    }
                }

            if (fileName.isEmpty())
                return;

            QImageWriter imageWriter(fileName);
            if (!imageWriter.canWrite()) {
                    QMessageBox::warning(this, qApp->translate("pref","FabariaGest"),
                                             qApp->translate("pref","Impossibile scrivere %1: %2")
                                             .arg(fileName)
                                             .arg(imageWriter.errorString()));
                }

                QApplication::setOverrideCursor(Qt::WaitCursor);
                imageWriter.write(imagePixmapItem->pixmap().toImage());
                images = image_resize(fileName);
#if QT_VERSION >= QT_VERSION_CHECK(5,15,0)
                graphicsView->resetTransform();
#else
                graphicsView->resetMatrix();
#endif
                QApplication::restoreOverrideCursor();
                updateDisplay();

                QStringList m_up;
                m_up << QString("ImageResizeDirImage='")+testoSql(fileName)+QString("'") << QString("ImageResizeLarghezza='")+QString::number(images.getPixmap().width())+QString("'")
                    << QString("ImageResizeAltezza='")+QString::number(images.getPixmap().height())+QString("'");
                QString _up;
                _up = m_up.join(",");
                updatePreferenze(_up);
		}
                imageScene->clear();
                readsettings();
}

void pref::label_file(){

        classe *cl = new classe(groupBox_5);
        cl->setText(qApp->translate("pref","Ridimensiona immagine"));
        cl->setCursor(QCursor(Qt::PointingHandCursor));
        cl->setAlignment(Qt::AlignCenter);
        cl->show();
        gridLayout_8->addWidget(cl, 0, 0, 1, 1);
        int altezza = images.getPixmap().height();
        int larghezza = images.getPixmap().width();
        alt_larg->setText(qApp->translate("pref","Larghezza logo ")+QString::number(larghezza)+qApp->translate("pref"," px\nAltezza logo     ")+QString::number(altezza)+" px");
        alt_larg->show();
        gridLayout_8->addWidget(alt_larg,1,0,1,1);
        QPushButton *save = new QPushButton();
        save->setText(qApp->translate("pref","Salva immagine"));
        QIcon icon1;
        icon1 = QIcon::fromTheme("salva");
        save->setIcon(icon1);
        gridLayout_8->addWidget(save,1,2,1,1);
        QSpacerItem *spacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
        gridLayout_8->addItem(spacer,1,1,1,1);
        connect(save,SIGNAL(clicked()),this,SLOT(save_file()));
        connect(cl,SIGNAL(clicked()),this,SLOT(showResizeDialog()));
}

void pref::resizeSwitch(QSize size, int filter){

    QApplication::setOverrideCursor(Qt::WaitCursor);
       QString fType;
       switch(filter)
       {
       case AVERAGE:
           images = images.resizeAverage(size.width(), size.height());
           images.getPixmap().mask();
           fType = qApp->translate("pref","Media");
           break;
       case BILINEAR:
           images = images.resizeBilinear(size.width(), size.height());
           images.getPixmap().mask();
           fType = qApp->translate("pref","Bilineare");
           break;
       }

       QApplication::restoreOverrideCursor();

       updateDisplay();
}

void pref::showResizeDialog(){

    ResizeDialog *diag = new ResizeDialog(this, imagePixmapItem->pixmap().size());
        diag->setModal(true);

        connect(diag, SIGNAL(resizeImage(QSize,int)), this, SLOT(resizeSwitch(QSize, int)));

        diag->exec();
}

void pref::updateDisplay(){

    QPixmap img(images.getPixmap());
    imagePixmapItem->setPixmap(img);
}

QGraphicsItem *pref::getPixmapItem(){

    return imagePixmapItem;
}

void pref::self_update(){

    Aggiornamenti::controlla(this, true);
}

bool pref::dir_server(){
    QString sgf = qApp->translate("pref","Devi riavviare per rendere effettive le modifiche....");
    info->setText(sgf);
    return sgf.toStdString().c_str();
}

//Prova un collegamento senza toccare quello in uso: vuoto se riesce, altrimenti il motivo.
//"porta" -1 vale quella predefinita; un database vuoto va bene solo se "vuoto" e' vero
static QString prova_collegamento(const QString &host, int porta, const QString &database,
                                  const QString &utente, const QString &password, bool vuoto)
{
    QString errore;
    const QString prova = "prova_collegamento";
    QApplication::setOverrideCursor(Qt::WaitCursor);
    {
        QSqlDatabase altro = QSqlDatabase::addDatabase("QMYSQL", prova);
        altro.setHostName(host);
        altro.setPort(porta);
        altro.setDatabaseName(database);
        altro.setUserName(utente);
        altro.setPassword(password);
        altro.setConnectOptions("MYSQL_OPT_CONNECT_TIMEOUT=10");
        if(!DatabaseSql::apri(altro))
            errore = qApp->translate("pref","Impossibile connettersi al db.Controllare le impostazioni.")
                     +"\n\n"+altro.lastError().text();
        else{
            const QStringList tabelle = altro.tables();
            if(!tabelle.contains("configurazione", Qt::CaseInsensitive) && !(vuoto && tabelle.isEmpty()))
                errore = qApp->translate("pref","Il database non è di FabariaGest o è vuoto. Per crearlo usa \"Riesegui wizard database\".");
        }
        altro.close();
    }
    QSqlDatabase::removeDatabase(prova);
    QApplication::restoreOverrideCursor();
    return errore;
}

//Collegamento di questa postazione a un database in rete. I dati si salvano nelle impostazioni
//del computer, quelle lette all'avvio, e solo dopo un collegamento riuscito
void pref::connetti_database()
{
    const QList<QLineEdit*> richiesti = { ip, db_rete, utente, pwd };
    bool completi = true;
    for(QLineEdit *campo : richiesti)
        if(campo->text().isEmpty()){
            Tema::segnalaCampo(campo);
            completi = false;
        }
    if(!completi){
        QMessageBox::warning(this,"FabariaGest",qApp->translate("pref","Verificare che i dati siano corretti"));
        return;
    }

    const QString errore = prova_collegamento(ip->text().trimmed(), porta->value(), db_rete->text().trimmed(),
                                              utente->text().trimmed(), pwd->text(), false);
    //Con un utente di FabariaGest le credenziali non si salvano: si chiedono a ogni avvio
    const bool utente_programma = !errore.isEmpty()
            && prova_collegamento(ip->text().trimmed(), porta->value(), db_rete->text().trimmed(),
                                  Accesso::utenteDatabase(utente->text().trimmed().toLower()), pwd->text(), false).isEmpty();
    if(!errore.isEmpty() && !utente_programma){
        QMessageBox::warning(this,"FabariaGest",errore);
        return;
    }

    settings->setGeneralValue("DatabaseServer/indirizzoip", ip->text().trimmed());
    settings->setGeneralValue("DatabaseServer/portadb", porta->value());
    settings->setGeneralValue("DatabaseServer/nomedb", db_rete->text().trimmed());
    settings->setGeneralValue("DatabaseServer/userdb", utente_programma ? QString() : utente->text().trimmed());
    settings->setGeneralValue("DatabaseServer/passdb", utente_programma ? QByteArray() : pwd->text().toLatin1().toBase64());
    if(utente_programma)
        settings->setGeneralValue("Accesso/ultimo_utente", utente->text().trimmed().toLower());
    settings->setGeneralValue("Database/accesso_utenti", utente_programma);
    settings->setGeneralValue("Database/databaselocale", "server");
    messaggio();
}

void pref::messaggio()
{
    QMessageBox *box= new QMessageBox(this);
    box->setWindowTitle("FabariaGest");
    box->setText(qApp->translate("pref","Database"));
    box->setInformativeText(qApp->translate("pref","Collegamento riuscito. Il programma si riavvia."));
    box->setStandardButtons(QMessageBox::Ok);
    box->setDefaultButton(QMessageBox::Ok);
    int ret = box->exec();
    switch(ret){
    case QMessageBox::Ok:
         //Close
        //Il nuovo processo deve sopravvivere alla chiusura di quello corrente
        QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
         box->close();
         Accesso::registraUscita();
         exit(0);
         break;
    }
}

void pref::seleziona_tema(const QString &sheetName)
{
    Tema::applica(sheetName);
}

void pref::changeEvent(QEvent *e)
{
    QDialog::changeEvent(e);
    switch (e->type()) {
    case QEvent::LanguageChange:
        retranslateUi(this);
        break;
    default:
        break;
    }
}

//Torna al database di questo computer; i dati di quello in rete restano salvati nelle
//impostazioni, per potersi ricollegare
void pref::usa_database_locale()
{
    //Gli stessi dati usati all'avvio. Un database vuoto si prepara al riavvio
    const QString errore = prova_collegamento("localhost", -1, "fabaria", "fabaria", "fabaria", true);
    if(!errore.isEmpty()){
        QMessageBox::warning(this,"FabariaGest",
            qApp->translate("pref","Il database di questo computer non è utilizzabile: resta quello in rete.")+"\n\n"+errore);
        return;
    }
    if(QMessageBox::question(this,"FabariaGest",
            qApp->translate("pref","Il programma si riavvia con il database di questo computer. I dati in rete non vengono cancellati.\nContinuare?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    settings->setGeneralValue("Database/databaselocale", "locale");
    //Se quel database ha degli utenti lo si scopre all'avvio
    settings->setGeneralValue("Database/accesso_utenti", false);
    QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
    Accesso::registraUscita();
    exit(0);
}

//Al riavvio si apre la scelta tra database di questo computer e database in rete
void pref::riesegui_procedura()
{
    if(QMessageBox::question(this,"FabariaGest",
            qApp->translate("pref","Il programma si riavvia con la scelta del database. I dati non vengono cancellati.\nContinuare?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;
    settings->setGeneralValue("Database/procedura_guidata", true);
    QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
    Accesso::registraUscita();
    exit(0);
}

void pref::salva_cartella()
{
    QString cartella = QFileDialog::getExistingDirectory(this,qApp->translate("pref","Seleziona cartella"),QDir::currentPath());
    if(!cartella.isNull())
    {
      dir_save->setText(cartella);
    }
    else{
      dir_save->setText(QDir::currentPath());
    }
}

void pref::vis_banca()
{
    vis_banca_cmb->clear();
    QStringList list;
    QSqlQuery query = DatabaseSql::selectQueryExec("select * from banca");
    if(query.isActive()){
    while(query.next()){
        list << query.value(2).toString();
    }
    }
    QCompleter *complete = new QCompleter(list,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    complete->setCompletionMode(QCompleter::PopupCompletion);
    complete->setModel(vis_banca_cmb->model());
    vis_banca_cmb->setCompleter(complete);
    vis_banca_cmb->addItems(list);
}

void pref::vis_iva()
{
    QStringList list;
    QSqlQuery query = DatabaseSql::selectQueryExec("select iva from aliquota");
    if(query.isActive()){
    while(query.next()){
        list << query.value(0).toString();
    }
    QCompleter *complete = new QCompleter(list,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    complete->setCompletionMode(QCompleter::PopupCompletion);
    complete->setModel(combo_iva->model());
    combo_iva->setCompleter(complete);
    combo_iva->addItems(list);
    }
}

void pref::visEnAuth(bool vero)
{
    if(vero == false)
    {
        user_smtp->setEnabled(false);
        pwd_smtp->setEnabled(false);
        porta_2->setCurrentIndex(0);
    }
    else if(vero == true){
        user_smtp->setEnabled(true);
        pwd_smtp->setEnabled(true);
        porta_2->setCurrentIndex(1);
    }
}
