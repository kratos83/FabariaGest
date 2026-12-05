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
#ifndef FORNITORI_H
#define FORNITORI_H

#include "ui_fornitori.h"
#include "numeri_riservati.h"
#include <QSqlRecord>
#include <QtPrintSupport/QPrinter>
#include <QtPrintSupport/QAbstractPrintDialog>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrintPreviewDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets>
#include <QDialog>
#include <QtSql>

//Importo excel
#include "../xlsx/xlsxdocument.h"
#include "../xlsx/xlsxformat.h"

namespace Ui {
    class fornitori;
}

class ElencoLimitato;
class PannelloSituazione;

class fornitori : public QDialog, public Ui::fornitori
{
    Q_OBJECT

public:
    explicit fornitori(QWidget *parent = 0);
    ~fornitori();

public slots:
    void nuovo();
    void salva();
    void elimina();
    void stampa();
    void lista();
    void leggi_codFis(const QString &);
    void leggi_codPartIva(const QString &);
    void esporta_excel();
    void esporta_csv();
    void inst_cap();
    void inst_paese();

private:
    void carica(int riga);
    void mostra(const QSqlRecord &elencata);
    void seleziona_corrente();
    void clear_text();
    void somma();
    void aggiorna_titolo();

    ElencoLimitato *mod_grid;
    QLabel *totale, *in_elenco;
    PannelloSituazione *situazione;
    CodiceAnagrafica riservato;   //codice della scheda nuova
    QSqlRecord letta;       //la riga del database quando la scheda si e' aperta
    bool modifica;          //la scheda mostra un fornitore gia' registrato

signals:
    void vis_forn();
};

#endif // FORNITORI_H
