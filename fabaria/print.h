/****************************************************************************
**
** Copyright (C) 2006-2018 Angelo e Calogero Scarna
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
#ifndef PRINT_H
#define PRINT_H

#include "provvigioni.h"
#include "statistiche_dati.h"

#include <QDate>
#include <QImage>
#include <QModelIndex>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlRelationalTableModel>
#include <QtPrintSupport/QPrinter>

/**********************************************************
 * Stampe del programma. Ogni funzione raccoglie i dati e
 * riempie uno dei modelli HTML della cartella stampa/.
 * *********************************************************/
class Stampe
{
public:
    //Documenti: "index" e' la riga selezionata nell'elenco dei documenti
    void stampa_fatt_vendita_libri(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id);
    void stampa_prev_prod(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id);
    void stampa_ord_prod(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id);
    void stampa_ddt_prod(QPrinter *printer, QSqlRelationalTableModel *dataset, QModelIndex index, int id);

    //Elenchi
    void StampaVoci1(QPrinter *printer, QSqlQueryModel *dataset);          //clienti
    void stampaforn(QPrinter *printer, QSqlQueryModel *dataset);           //fornitori
    void stampafattacq(QPrinter *printer, QSqlQueryModel *dataset);
    void stampa_fattura(QPrinter *printer, QSqlRelationalTableModel *dataset);
    void stampa_preventivi(QPrinter *printer, QSqlRelationalTableModel *dataset);
    void stampa_ordini(QPrinter *printer, QSqlRelationalTableModel *dataset);
    void stampa_ddt(QPrinter *printer, QSqlRelationalTableModel *dataset);
    void esporta_scarico(QPrinter *printer, QSqlRelationalTableModel *dataset);
    void stampa_lista_scadenze(QPrinter *printer, QSqlRelationalTableModel *model);
    void stampa_lista_email(QPrinter *printer, QSqlRelationalTableModel *model);
    void stampa_articoli(QPrinter *printer, QSqlQueryModel *dataset);
    void stampa_banche(QPrinter *printer, QSqlQueryModel *dataset);
    void stampa_carico(QPrinter *printer, QSqlQueryModel *dataset);
    void stampa_agenti(QPrinter *printer, QSqlQueryModel *dataset);

    //Distinta RiBa (cli_forn: 0 clienti, 1 fornitori) e riepilogo agenti
    void stampa_distinta(QPrinter *printer, QSqlRelationalTableModel *model, const QModelIndexList &index,
                         int cli_forn);
    void stampa_riep_agenti(QPrinter *printer, const QList<Provvigioni::Voce> &voci, const QString &periodo);
    QString html_riep_agenti(const QList<Provvigioni::Voce> &voci, const QString &periodo);

    void stampa_statistiche(QPrinter *printer, const Statistiche::Dati &dati);
    QString html_statistiche(const Statistiche::Dati &dati);

    //Registro IVA
    void stampa_lista_iva_acq(QPrinter *printer, QSqlQuery query, const QString &mese, const QString &iva_cr);
    void stampa_lista_iva_vnd(QPrinter *printer, QSqlQuery query, const QString &mese, const QString &iva_cr);

    //Etichette con codice a barre e tesserino del codice fiscale
    //Foglio di etichette uguali di un articolo; vuoto, con il motivo in "errore", se non
    //c'e' un codice da stampare. I campi vuoti non compaiono
    struct Etichetta {
        QString nome, prezzo;
        QString codiceBarre;    //EAN13
        QString testoQr;
    };
    static QString html_etichette(const Etichetta &etichetta, int copie, QString *errore = nullptr);
    void print_codice(QPrinter *printer, const QString &cognome, const QString &nome, bool maschio, bool femmina,
                      const QString &com_st, const QString &pr_st, const QString &codice, const QDate &date);
};

#endif // PRINT_H
