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
#ifndef INSERISCI_ARTICOLO_H
#define INSERISCI_ARTICOLO_H

#include "righe_documento.h"
#include "ui_inserisci_articolo.h"

#include <QDialog>

class QSqlQuery;
class QSqlRecord;

/**********************************************************
 * Inserimento e modifica di una riga di articolo, per
 * tutti i documenti: fatture di vendita e di acquisto,
 * DDT, ordini e preventivi.
 * *********************************************************/
class InserisciArticolo : public QDialog, public Ui::inserisci_articolo
{
    Q_OBJECT

public:
    //"documento" dice in quale tabella scrivere e come muovere il magazzino
    InserisciArticolo(const RigheDocumento::Documento &documento, QWidget *parent = 0);

    //Apre la finestra su una riga gia' presente nel documento
    void modifica(const QSqlRecord &riga);

signals:
    //La riga e' stata scritta
    void salvata();

public slots:
    void inserisci();
    void aggiorna_riga();

private slots:
    void cerca_codart();
    void leggi_qr();
    void leggi_codice_barre();
    void ricalcola();
    void indexComboMisura(const QString &unita);

private:
    void mostra_lotto(bool visibile);
    void riempi_elenco(QComboBox *casella, const QString &query);
    void carica(const QSqlQuery &articolo);
    void svuota();
    RigheDocumento::Riga riga_dal_modulo() const;

    const RigheDocumento::Documento documento;
    //Riga in modifica, vuota quando si inserisce un nuovo articolo
    RigheDocumento::Riga rigaOriginale;
    bool inModifica = false;
};

#endif // INSERISCI_ARTICOLO_H
