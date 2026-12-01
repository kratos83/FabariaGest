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
#ifndef BARRA_LATERALE_H
#define BARRA_LATERALE_H

#include <QHash>
#include <QIcon>
#include <QList>
#include <QPair>
#include <QPointer>
#include <QWidget>

class QAction;
class QLabel;
class QMenu;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class QVBoxLayout;

/**********************************************************
 * Menu laterale della finestra principale. Riprende le voci
 * dei menu, quindi comprende anche quelle dei plugin.
 * Si puo' chiudere: resta una striscia di icone, e ogni
 * sezione apre il suo menu di fianco.
 * *********************************************************/
class BarraLaterale : public QWidget
{
    Q_OBJECT

public:
    explicit BarraLaterale(QWidget *parent = 0);

    //Ricostruisce l'elenco: una sezione per menu, in fondo la voce di uscita
    void popola(const QList<QPair<QMenu*,QString> > &sezioni, QAction *esci);

    bool chiusa() const { return ridotta; }

public slots:
    void imposta_chiusa(bool chiusa);
    //Apre la barra se e' chiusa, la chiude se e' aperta
    void alterna();

signals:
    void home();
    void sostieni();
    //La barra e' stata aperta o chiusa
    void chiusa_cambiata(bool chiusa);

protected:
    bool eventFilter(QObject *oggetto, QEvent *evento) override;

private slots:
    void scelta(QTreeWidgetItem *voce);
    void aggiornaData();

private:
    void aggiungi(QTreeWidgetItem *sezione, QMenu *menu);
    //Pulsante della striscia, con il nome come suggerimento
    QToolButton *icona(const QString &nome, const QIcon &disegno);

    QWidget *testata, *piede, *striscia;
    QLabel *logo, *nome;
    QToolButton *interruttore;
    QVBoxLayout *colonnaIcone;
    bool ridotta;
    QTreeWidget *albero;
    QLabel *data;
    QTreeWidgetItem *voceHome;
    QHash<QTreeWidgetItem*, QPointer<QAction> > azioni;
};

#endif // BARRA_LATERALE_H
