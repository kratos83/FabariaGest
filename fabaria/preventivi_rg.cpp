/****************************************************************************
**
** Copyright (C) 2006-2018 Angelo 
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
#include "preventivi_rg.h"
#include "tipi_documento.h"
#include "preventivi.h"

preventivi_rg::preventivi_rg(QWidget *parent, StatoDocumento stato) :
    SchermataDocumento(parent)
{
    setupUi(this);
    annulla_2->setShortcut(tr("Ctrl+E"));
    cliente->setShortcut(tr("Ctrl+C"));
    fornit->setShortcut(tr("Ctrl+F"));
    n_riga->setShortcut(tr("Ctrl+N"));
    md_riga->setShortcut(tr("Ctrl+M"));
    el_riga->setShortcut(tr("Ctrl+D"));
    save_2->setShortcut(tr("Ctrl+S"));
    agg_fatt_2->setShortcut(tr("Ctrl+U"));
    //Il preventivo non ha un documento di riferimento
    ordine->setVisible(false);
    label_25->setVisible(false);
    riempi_pagamenti(pagam);

    Campi campi;
    campi.numero = id1;
    campi.data = data_fatt;
    campi.intestatario = pers;
    campi.tipoIntestatario = tipo_cliente;
    campi.nuovoCliente = cliente;
    campi.nuovoFornitore = fornit;
    campi.ragSoc = rag_soc;
    campi.indirizzo = indirizzo;
    campi.cap = cap;
    campi.localita = local;
    campi.provincia = prov;
    campi.telefono = tel;
    campi.fax = cell;
    campi.partitaIva = paese;
    campi.sconto1 = sconto1;
    campi.sconto2 = sconto2;
    campi.sconto3 = sconto3;
    campi.speseTrasporto = spes_tr;
    campi.speseIncasso = spes_in;
    campi.imponibile = imponibile_2;
    campi.iva = iva_ft_2;
    campi.totale = totale_2;
    campi.note = ann;
    campi.pagamento = pagam;
    campi.listino = tipo_listino;
    campi.notePagamento = lineEdit;
    campi.riferimento = ordine;
    campi.causale = causali;
    campi.aspetto = aspetto_est;
    campi.vettore = vettore;
    campi.consegna = consegna;
    campi.porto = porto_ass;
    campi.colli = num_colli;
    campi.pesoLordo = peso_lordo;
    campi.pesoNetto = peso_netto;
    campi.dataOra = data_ora;
    campi.griglia = tab_view;
    campi.grigliaModificabile = add_row;
    campi.aggiungiRiga = ord_insert_row;
    campi.nuovaRiga = n_riga;
    campi.modificaRiga = md_riga;
    campi.eliminaRiga = {el_riga, del_riga};
    campi.importa = {excel, im_ex_file};
    campi.esci = annulla_2;
    if(stato == Inserimento){
        campi.salva = save_2;
        campi.aggiorna = agg_fatt_2;
        agg_fatt_2->setEnabled(false);
    }
    else{
        campi.aggiorna = agg_fatt_2;
        campi.salva = save_2;
        save_2->setEnabled(false);
    }


    prepara(Documenti::preventivi(), campi);
    imposta_tipo(Tipi::Preventivo);
    setWindowTitle(tr("Crea preventivo"));
}

void preventivi_rg::aggiorna_elenco()
{
    if(prev_wid)
        prev_wid->lista_prev();
}
