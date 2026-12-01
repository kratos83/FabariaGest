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
#ifndef DISTINTA_RIBA_H
#define DISTINTA_RIBA_H

#include <QDialog>
#include <QtGui>
#include <QDebug>
#include <QtSql>
#include <QtPrintSupport/QPrinter>
#include <QtPrintSupport/QAbstractPrintDialog>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrintPreviewDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets>

namespace Ui {
class distinta_riba;
}

class distinta_riba : public QDialog
{
    Q_OBJECT
    
public:
    explicit distinta_riba(QWidget *parent = 0);
    ~distinta_riba();
    
public slots:
    void lista();
    void lista_forn_cli();
    void lista_mese_prec();
    void lista_mese_succ();
    void add_combo_forn();
    void add_combo_cli();
    void add_combo_anno();
    void saldaconto();
    void nonpagaconto();
    void agg_riavvia_count();
    void combo_anno();
    void filtro();
    void seleziona_cli_forn(int index);
    void cerca_riba(const QString &);
    void stampa_riba();
    void anteprima_di_stampa_riba();
    void anteprima(QPrinter *printer);

private:
    void cambia_stato(const QString &stato);
    Ui::distinta_riba *ui;
    QSqlRelationalTableModel *model;
    QAction *salda_conto,*da_pagare;
    QMenu *menu;

signals:
    void riavvia();
};

#endif // DISTINTA_RIBA_H
