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
#ifndef ARTICOLI_H
#define ARTICOLI_H

#include <QSqlRecord>
#include <QDialog>
#include <QtSql/QtSql>
#include <QLocale>
#include <QtGui>
#include <QCompleter>
#include <QKeyEvent>
#include <QtPrintSupport/QPrinter>
#include <QtPrintSupport/QAbstractPrintDialog>
#include <QtPrintSupport/QPrintDialog>
#include <QtPrintSupport/QPrintPreviewDialog>
#include <QtWidgets/QMenu>
#include <QtWidgets>
#include "iva.h"
#include "misure.h"
#include "categoria.h"
#include "magazzino.h"
#include "listino.h"
#include "../xlsx/xlsxdocument.h"
#include "../xlsx/xlsxformat.h"
#include "classe.h"
#include "ui_articoli.h"

using namespace std;

class ElencoLimitato;

namespace Ui {
class articoli;
}

class articoli : public QDialog, public Ui::articoli {
    Q_OBJECT
public:
    explicit articoli(QWidget *parent = 0);
    ~articoli();

public slots:
    void close_art();
    void delete_art();
    void lista();
    void aggiungi();
    void stampa();
    void nuovo();
    void combo_iva();
    void combo_um();
    void stampacodbarreart();
    void Popup(const QPoint& pt);
    void ricalcola();
    void esporta_file_excel();
    void esporta_file_csv();
    void importa();
    void importa_file_excel();
    void combo_categ();
    void comboListino();
    void indexComboMisura(const QString &combo);
    void gestMisure();
    void gestIva();
    void setImporti();
    void clearText();
    void comboMagazzino();
    void gestMagazzino();
    void gestCategoria();
    void gestListino();

private:
    void mostra_lotto(const QString &unita);
    void carica(int riga);
    void mostra(const QSqlRecord &elencata);
    void seleziona_corrente();
    void somma();
    void scegli_trovato();
    void aggiorna_titolo();
    void aggiorna_codici();
    void genera_codice();
    void salva_immagine_qr();
    QString testo_qr_scheda() const;
    double prezzo_con_iva() const;

    ElencoLimitato *mod_grid;
    QMenu *menu;
    iva *mIva;
    misure *mMisure;
    Magazzino *mMagazzino;
    porto *mCategoria;
    listino *mListino;
    QLabel *numero_articoli, *pezzi, *valore, *in_elenco;
    QString codice_caricato;
    QTimer *attesa;             //ricerca in partenza mentre si scrive
    QString impronta_totali;    //articoli contati l'ultima volta
    bool totali_letti = false;
    QString barre_riservate;    //codice a barre generato e non ancora salvato
    void rilascia_barre();
    QSqlRecord letta;       //la riga del database quando la scheda si e' aperta
    bool modifica;          //la scheda mostra un articolo gia' registrato

signals:
    void article_prod();
};

#endif // ARTICOLI_H
