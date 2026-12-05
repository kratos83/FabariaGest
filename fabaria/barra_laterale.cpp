/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          Calogero Scarnà (calogero.scarna@codelinsoft.it)
**          Team Codelinsoft (info@codelinsoft.it)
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
#include "barra_laterale.h"
#include "lingua.h"
#include "../analogclock/analogclock.h"

#include <QAction>
#include <QApplication>
#include <QCursor>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

const int LarghezzaAperta = 250, LarghezzaChiusa = 52;

//Il testo di un menu senza il segno della scorciatoia
QString pulito(QString testo)
{
    return testo.replace("&&", "\x01").remove('&').replace('\x01', '&').trimmed();
}

}

BarraLaterale::BarraLaterale(QWidget *parent) :
    QWidget(parent),
    ridotta(false),
    albero(new QTreeWidget(this)),
    data(new QLabel(this)),
    voceHome(0)
{
    setFixedWidth(LarghezzaAperta);

    testata = new QWidget(this);
    testata->setObjectName("intestazioneBarra");
    testata->setAttribute(Qt::WA_StyledBackground);
    logo = new QLabel(testata);
    logo->setPixmap(QPixmap(":/images/icons32x32.png"));
    nome = new QLabel("FabariaGest", testata);
    nome->setProperty("titolo", true);
    interruttore = new QToolButton(testata);
    interruttore->setObjectName("interruttoreBarra");
    interruttore->setCursor(Qt::PointingHandCursor);
    connect(interruttore, &QToolButton::clicked, this, &BarraLaterale::alterna);
    QHBoxLayout *rigaTestata = new QHBoxLayout(testata);
    rigaTestata->addWidget(logo);
    rigaTestata->addWidget(nome, 1);
    rigaTestata->addWidget(interruttore, 0, Qt::AlignCenter);

    albero->setObjectName("barraLaterale");
    albero->setHeaderHidden(true);
    albero->setIndentation(16);
    albero->setIconSize(QSize(18,18));
    albero->setRootIsDecorated(false);
    albero->setExpandsOnDoubleClick(false);
    albero->setCursor(Qt::PointingHandCursor);
    albero->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    //Solo itemClicked: dove il sistema attiva le voci con un clic singolo (come KDE)
    //itemActivated arriverebbe insieme e la sezione si aprirebbe e richiuderebbe subito
    //Dopo un clic la voce non resta evidenziata, anche se poi non si apre nulla
    connect(albero, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *voce){
        albero->clearSelection();
        scelta(voce);
    });
    //Il clic non porta nell'elenco il cursore della tastiera; ci si arriva con Tab
    albero->setFocusPolicy(Qt::TabFocus);
    albero->installEventFilter(this);

    //Barra chiusa: una colonna di icone
    striscia = new QWidget(this);
    striscia->setObjectName("intestazioneBarra");
    striscia->setAttribute(Qt::WA_StyledBackground);
    colonnaIcone = new QVBoxLayout(striscia);
    colonnaIcone->setContentsMargins(6,0,6,6);

    piede = new QWidget(this);
    piede->setObjectName("intestazioneBarra");
    piede->setAttribute(Qt::WA_StyledBackground);
    AnalogClock *orologio = new AnalogClock(piede);
    orologio->setFixedSize(96,96);
    data->setAlignment(Qt::AlignCenter);
    data->setWordWrap(true);
    QPushButton *sostegno = new QPushButton(QIcon::fromTheme("stella"),
                                            qApp->translate("BarraLaterale","Sostieni il progetto"), piede);
    connect(sostegno, &QPushButton::clicked, this, &BarraLaterale::sostieni);
    QVBoxLayout *colonna = new QVBoxLayout(piede);
    colonna->addWidget(orologio, 0, Qt::AlignHCenter);
    colonna->addWidget(data);
    colonna->addWidget(sostegno);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    disposizione->setContentsMargins(0,0,0,0);
    disposizione->setSpacing(0);
    disposizione->addWidget(testata);
    disposizione->addWidget(albero, 1);
    disposizione->addWidget(striscia, 1);
    disposizione->addWidget(piede);

    QTimer *minuti = new QTimer(this);
    connect(minuti, &QTimer::timeout, this, &BarraLaterale::aggiornaData);
    minuti->start(60*1000);
    aggiornaData();
    imposta_chiusa(false);
}

void BarraLaterale::alterna()
{
    imposta_chiusa(!ridotta);
}

void BarraLaterale::imposta_chiusa(bool chiusa)
{
    const bool cambiata = chiusa != ridotta;
    ridotta = chiusa;
    for(QWidget *parte : std::initializer_list<QWidget*>{logo, nome, albero, piede})
        parte->setVisible(!chiusa);
    striscia->setVisible(chiusa);
    setFixedWidth(chiusa ? LarghezzaChiusa : LarghezzaAperta);
    interruttore->setIcon(QIcon::fromTheme(chiusa ? "avanti" : "indietro"));
    interruttore->setToolTip(chiusa ? qApp->translate("BarraLaterale","Apri il menu laterale (F9)")
                                    : qApp->translate("BarraLaterale","Chiudi il menu laterale (F9)"));
    testata->layout()->setContentsMargins(chiusa ? QMargins(6,9,6,9) : QMargins(9,9,9,9));
    if(cambiata)
        emit chiusa_cambiata(chiusa);
}

QToolButton *BarraLaterale::icona(const QString &nome, const QIcon &disegno)
{
    QToolButton *pulsante = new QToolButton(striscia);
    pulsante->setIcon(disegno);
    pulsante->setIconSize(QSize(20,20));
    pulsante->setFixedSize(40,38);
    pulsante->setToolTip(nome);
    pulsante->setAccessibleName(nome);
    pulsante->setCursor(Qt::PointingHandCursor);
    colonnaIcone->addWidget(pulsante, 0, Qt::AlignHCenter);
    return pulsante;
}

bool BarraLaterale::eventFilter(QObject *oggetto, QEvent *evento)
{
    //Da tastiera la voce si sceglie con Invio o con la barra spaziatrice
    if(oggetto == albero && evento->type() == QEvent::KeyPress){
        const int tasto = static_cast<QKeyEvent*>(evento)->key();
        if(tasto == Qt::Key_Return || tasto == Qt::Key_Enter || tasto == Qt::Key_Space){
            if(albero->currentItem())
                scelta(albero->currentItem());
            return true;
        }
    }
    return QWidget::eventFilter(oggetto, evento);
}

void BarraLaterale::aggiornaData()
{
    data->setText(Defines::localeDeiNomi().toString(QDate::currentDate(), "dddd d MMMM yyyy"));
}

void BarraLaterale::popola(const QList<QPair<QMenu*,QString> > &sezioni, QAction *esci)
{
    //La sezione aperta resta aperta
    QString aperta;
    for(int i = 0; i < albero->topLevelItemCount(); ++i)
        if(albero->topLevelItem(i)->isExpanded())
            aperta = albero->topLevelItem(i)->text(0);

    albero->clear();
    azioni.clear();
    while(QLayoutItem *vecchio = colonnaIcone->takeAt(0)){
        delete vecchio->widget();
        delete vecchio;
    }

    voceHome = new QTreeWidgetItem(albero, QStringList(qApp->translate("BarraLaterale","Home")));
    voceHome->setIcon(0, QIcon::fromTheme("home"));
    connect(icona(voceHome->text(0), voceHome->icon(0)), &QToolButton::clicked, this, &BarraLaterale::home);

    for(const QPair<QMenu*,QString> &sezione : sezioni){
        QTreeWidgetItem *voce = new QTreeWidgetItem(albero, QStringList(pulito(sezione.first->title())));
        voce->setIcon(0, QIcon::fromTheme(sezione.second));
        aggiungi(voce, sezione.first);
        voce->setExpanded(voce->text(0) == aperta);

        //Nella striscia la sezione apre il suo menu di fianco all'icona
        QToolButton *pulsante = icona(voce->text(0), voce->icon(0));
        const QPointer<QMenu> menu = sezione.first;
        connect(pulsante, &QToolButton::clicked, pulsante, [pulsante, menu](){
            if(menu)
                menu->popup(pulsante->mapToGlobal(QPoint(pulsante->width()+4, 0)));
        });
        //Mentre il menu e' aperto il pulsante non sa che il puntatore si e' spostato:
        //alla chiusura l'evidenziazione va tolta, altrimenti resta
        connect(sezione.first, &QMenu::aboutToHide, pulsante, [pulsante](){
            if(pulsante->rect().contains(pulsante->mapFromGlobal(QCursor::pos())))
                return;
            pulsante->setAttribute(Qt::WA_UnderMouse, false);
            pulsante->update();
        });
    }

    QTreeWidgetItem *uscita = new QTreeWidgetItem(albero, QStringList(pulito(esci->text())));
    uscita->setIcon(0, QIcon::fromTheme("esci"));
    azioni.insert(uscita, esci);
    colonnaIcone->addStretch();
    const QPointer<QAction> azioneEsci = esci;
    connect(icona(uscita->text(0), uscita->icon(0)), &QToolButton::clicked, this, [azioneEsci](){
        if(azioneEsci)
            azioneEsci->trigger();
    });

    //Punto di partenza per la tastiera, senza evidenziare nulla
    albero->setCurrentItem(voceHome);
    albero->clearSelection();
}

void BarraLaterale::aggiungi(QTreeWidgetItem *sezione, QMenu *menu)
{
    for(QAction *azione : menu->actions()){
        if(azione->isSeparator())
            continue;
        if(azione->menu()){
            //Un sottomenu vuoto non si mostra
            QTreeWidgetItem *sotto = new QTreeWidgetItem(QStringList(pulito(azione->menu()->title())));
            sotto->setIcon(0, QIcon::fromTheme("plugin"));
            aggiungi(sotto, azione->menu());
            if(sotto->childCount())
                sezione->addChild(sotto);
            else
                delete sotto;
            continue;
        }
        QTreeWidgetItem *voce = new QTreeWidgetItem(sezione, QStringList(pulito(azione->text())));
        voce->setIcon(0, azione->icon());
        voce->setToolTip(0, voce->text(0));
        voce->setDisabled(!azione->isEnabled());
        azioni.insert(voce, azione);
    }
}

void BarraLaterale::scelta(QTreeWidgetItem *voce)
{
    if(voce == voceHome){
        emit home();
        return;
    }
    if(voce->childCount()){
        const bool apri = !voce->isExpanded();
        //Una sola sezione aperta per volta
        if(apri && !voce->parent())
            albero->collapseAll();
        voce->setExpanded(apri);
        if(apri){
            //Le voci della sezione devono vedersi anche con la finestra bassa
            albero->scrollToItem(voce->child(voce->childCount()-1));
            albero->scrollToItem(voce);
        }
        return;
    }
    const QPointer<QAction> azione = azioni.value(voce);
    if(azione)
        azione->trigger();
}
