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
#ifndef FATTURA_RG_H
#define FATTURA_RG_H

#include "schermata_documento.h"
#include "ui_fattura_rg.h"

/**********************************************************
 * Fatture di vendita: immediate, accompagnatorie, proforma,
 * note di credito e scontrini. In piu' degli altri documenti
 * hanno banca, agente, scadenze e allegati.
 * *********************************************************/
class fattura_rg : public SchermataDocumento, public Ui::fattura_rg
{
    Q_OBJECT

public:
    //Senza "tipo" si apre una fattura immediata
    explicit fattura_rg(QWidget *parent = 0, const QString &tipo = QString(), const StatoDocumento stato = Inserimento);

public slots:
    void formatta_num() override;

protected:
    QList<QWidget*> campi_mancanti() const override;
    bool con_trasporto() const override;
    QVariantMap valori_dettaglio() const override;
    void carica_dettaglio(const QSqlRecord &dati) override;
    void dopo_salvataggio(const QSqlRecord &precedente, QStringList *avvisi) override;
    void scarta_dati() override;
    void documento_cambiato() override;
    void aggiorna_elenco() override;

private slots:
    void elenco_banche();
    void mostra_iban();
    void nuova_banca();
    void elenco_agenti();
    void mostra_provvigione();
    void nuovo_agente();
    void tipo_pagamento();
    void aggiungi_allegati();
    void elimina_allegato();

private:
    //Una rata del pagamento
    struct Rata {
        QDate data;
        double importo;
    };
    //Rate previste dalla condizione di pagamento scelta
    QList<Rata> rate() const;
    void salva_scadenze(const QSqlRecord &precedente, QStringList *avvisi);
    void salva_agente(const QSqlRecord &precedente, QStringList *avvisi);
    void mostra_allegato(const QString &percorso, int riga);

    //Allegati aggiunti da questa finestra
    QList<int> allegatiAggiunti;
};

#endif // FATTURA_RG_H
