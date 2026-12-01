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
#ifndef RIENTRO_MAGAZZINO_H
#define RIENTRO_MAGAZZINO_H

#include <QDate>
#include <QDialog>
#include <QList>
#include <QStringList>

class QLabel;
class QPushButton;
class QTableWidget;

/**********************************************************
 * Preventivi, ordini e proforma non scaricano il magazzino,
 * ma le versioni precedenti lo facevano. Qui si vedono i
 * documenti non ancora trasformati che hanno ancora della
 * merce scaricata, per rimetterla in magazzino.
 * *********************************************************/
namespace Rientro {

struct Documento
{
    QString tipo;               //codice del tipo (vedi tipi_documento.h)
    int id = 0, anno = 0;
    QDate data;
    QString intestatario;
    double quantita = 0;        //merce scaricata dalle righe del documento
    QStringList articoli;       //"nome: quantita'"
};

//Non modifica nulla
QList<Documento> cerca();

//Rimette in magazzino la merce di un documento; il documento resta com'e'
bool applica(const Documento &documento, QStringList *avvisi);

}

//Finestra con l'anteprima: rientra solo cio' che viene selezionato
class RientroMagazzino : public QDialog
{
    Q_OBJECT

public:
    explicit RientroMagazzino(QWidget *parent = 0);

public slots:
    void cerca();
    void rimetti();

private slots:
    void aggiornaPulsante();

private:
    QList<Rientro::Documento> documenti;
    QTableWidget *elenco;
    QLabel *esito;
    QPushButton *esegui;
};

#endif // RIENTRO_MAGAZZINO_H
