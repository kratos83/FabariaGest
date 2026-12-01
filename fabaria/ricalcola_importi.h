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
#ifndef RICALCOLA_IMPORTI_H
#define RICALCOLA_IMPORTI_H

#include "righe_documento.h"

#include <QDate>
#include <QDialog>
#include <QList>
#include <QStringList>
#include <QVariant>

class QLabel;
class QPushButton;
class QTableWidget;

/**********************************************************
 * Ricerca dei documenti i cui importi salvati non
 * corrispondono a prezzi, quantita', sconti e spese.
 * *********************************************************/
namespace Ricalcolo {

//Riga di articolo con importi da correggere
struct Riga
{
    QVariant codArt;
    QString descrizione;
    double prezzoUnit = 0, quantita = 0, sconto = 0, iva = 0;
    double vecchioImponibile = 0, vecchioTotale = 0;
    RigheDocumento::Importi nuovi;
};

struct Documento
{
    int tipo = 0;               //posizione nell'elenco dei tipi di documento
    QString nomeTipo;
    int id = 0, anno = 0;
    QDate data;
    QString intestatario;
    double vecchioImponibile = 0, vecchiaIva = 0, vecchioTotale = 0;
    RigheDocumento::Totali nuovi;
    QList<Riga> righe;          //solo quelle da correggere
    bool fiscale = false;       //fatture e DDT
    bool haScadenze = false;
};

//Documenti con differenze; non modifica nulla
QList<Documento> cerca();

//Scrive i nuovi importi di righe e totali; scadenze, provvigioni e magazzino restano come sono
bool applica(const Documento &documento, QString *errore);

}

//Finestra con l'anteprima: si ricalcola solo cio' che viene selezionato
class RicalcolaImporti : public QDialog
{
    Q_OBJECT

public:
    explicit RicalcolaImporti(QWidget *parent = 0);

public slots:
    void cerca();
    void ricalcola();

private slots:
    void mostraRighe();
    void aggiornaPulsante();

private:
    QList<Ricalcolo::Documento> documenti;
    QTableWidget *elenco, *dettaglio;
    QLabel *esito;
    QPushButton *esegui;
};

#endif // RICALCOLA_IMPORTI_H
