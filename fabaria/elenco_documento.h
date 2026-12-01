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
#ifndef ELENCO_DOCUMENTO_H
#define ELENCO_DOCUMENTO_H

#include "documenti.h"

#include <QObject>
#include <QWidget>

class QBoxLayout;
class QComboBox;
class QLabel;
class QLineEdit;
class QSqlTableModel;
class QTableView;
class QTableWidget;

//Contenuto del documento scelto nell'elenco
class PannelloDocumento : public QWidget
{
public:
    explicit PannelloDocumento(const Documenti::Famiglia &famiglia, QWidget *parent = nullptr);
    void mostra(int numero, int anno);
    //Nessun documento scelto
    void pulisci();

private:
    const Documenti::Famiglia famiglia;
    QLabel *titolo, *testata, *totali, *note;
    QTableWidget *righe;
};

/**********************************************************
 * Parte comune delle schermate con l'elenco dei documenti:
 * ricerca mentre si scrive e contenuto del documento scelto.
 * *********************************************************/
class ElencoDocumento : public QObject
{
public:
    struct Parti {
        QTableView *tabella;
        QLineEdit *cerca;
        QComboBox *ambito;      //dove cercare
        QLineEdit *numero;      //nascosto: numero del documento scelto
        QBoxLayout *dettaglio;  //posto del pannello
    };

    ElencoDocumento(const Documenti::Famiglia &famiglia, const Parti &parti, QSqlTableModel *modello,
                    QWidget *schermata);

    //Filtro dell'elenco: documenti dell'esercizio che corrispondono alla ricerca
    QString condizione() const;
    //Da chiamare dopo aver dato il modello alla tabella
    void collega();

private:
    void scegli(int riga);
    void deseleziona();

    const Documenti::Famiglia famiglia;
    const Parti parti;
    QSqlTableModel *const modello;
    PannelloDocumento *pannello;
    bool collegato = false;
};

#endif // ELENCO_DOCUMENTO_H
