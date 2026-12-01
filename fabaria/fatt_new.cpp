/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo 
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          
**          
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
#include "fatt_new.h"
#include "fatt_acq.h"
#include "tipi_documento.h"

fatt_new::fatt_new(QWidget *parent, const QString &tipoFattura, const StatoDocumento stato) :
    SchermataDocumento(parent)
{
    setupUi(this);
    n_riga->setShortcut(tr("Ctrl+N"));
    annulla->setShortcut(tr("Ctrl+A"));
    md_riga->setShortcut(tr("Ctrl+M"));
    fornitore_fatt->setShortcut(tr("Ctrl+F"));
    el_riga->setShortcut(tr("Ctrl+D"));
    save->setShortcut(tr("Ctrl+S"));
    agg_fatt->setShortcut(tr("Ctrl+U"));

    dateEdit->setCalendarPopup(true);
    dateEdit->setDate(QDate::currentDate());
    riempi_elenco(t_pagam, QString("select codice from pagam order by ")+Documenti::OrdinePagamenti);

    Campi campi;
    campi.numero = id;
    campi.data = data_fat;
    campi.intestatario = forn;
    campi.nuovoFornitore = fornitore_fatt;
    campi.sconto1 = sconto_1;
    campi.sconto2 = sconto_2;
    campi.sconto3 = sconto_3;
    campi.speseTrasporto = sp_tr;
    campi.speseIncasso = sp_in;
    campi.imponibile = imponibile;
    campi.iva = iva_ft;
    campi.totale = totale;
    campi.pagamento = t_pagam;
    campi.listino = tipo_listino;
    campi.griglia = tab_view;
    campi.nuovaRiga = n_riga;
    campi.modificaRiga = md_riga;
    campi.eliminaRiga = {el_riga};
    campi.importa = {import_excel_file};
    campi.esci = annulla;
    if(stato == Inserimento){
        campi.salva = save;
        agg_fatt->setEnabled(false);
    }
    else{
        campi.aggiorna = agg_fatt;
        save->setEnabled(false);
    }

    prepara(Documenti::fatture_acquisto(), campi);
    imposta_tipo(tipoFattura.isEmpty() ? QString(Tipi::FatturaAcquisto) : tipoFattura);
}

QList<QWidget*> fatt_new::campi_mancanti() const
{
    //Basta uno fra numero della fattura e fornitore
    if(n_fatt->text().isEmpty() && forn->currentText().isEmpty())
        return QList<QWidget*>() << n_fatt << forn;
    return QList<QWidget*>();
}

QVariantMap fatt_new::valori_dettaglio() const
{
    QVariantMap valori = SchermataDocumento::valori_dettaglio();
    valori["numero_fattura"] = n_fatt->text();
    valori["data_fattura"] = dateEdit->date().toString("yyyy-MM-dd");
    valori["note_fattura"] = textEdit->toPlainText();
    return valori;
}

void fatt_new::carica_dettaglio(const QSqlRecord &dati)
{
    SchermataDocumento::carica_dettaglio(dati);
    n_fatt->setText(dati.value("numero_fattura").toString());
    dateEdit->setDate(dati.value("data_fattura").toDate());
    textEdit->setPlainText(dati.value("note_fattura").toString());
}

void fatt_new::aggiorna_elenco()
{
    if(fattura_acquisto)
        fattura_acquisto->lista();
}
