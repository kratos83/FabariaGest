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
#ifndef RIEP_AGENT_H
#define RIEP_AGENT_H

#include "provvigioni.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLabel;
class QPrinter;
class QPushButton;
class QTabWidget;
class QTableWidget;

/**********************************************************
 * Situazione degli agenti: provvigioni maturate, pagate e
 * da pagare, per agente e per periodo.
 * *********************************************************/
class riep_agent : public QDialog
{
    Q_OBJECT

public:
    explicit riep_agent(QWidget *parent = 0);

public slots:
    //Rilegge le provvigioni secondo i filtri scelti
    void lista();
    //Segna le righe selezionate come pagate o da pagare
    void salda_conto();
    void non_paga_conto();
    //Anteprima dei ricalcoli secondo le regole correnti
    void ricalcola();
    void anteprima();
    void stampa_pdf();

private slots:
    void scegli_agente(int riga);
    void aggiorna_selezione();

private:
    void riempi_filtri();
    Provvigioni::Filtro filtro() const;
    //Le voci selezionate nell'elenco, nell'ordine in cui sono mostrate
    QList<Provvigioni::Voce> selezionate() const;
    void segna(bool pagate);
    //Cio' che va in stampa: le righe mostrate, o solo quelle selezionate
    QList<Provvigioni::Voce> da_stampare();
    QString periodo() const;
    void stampa(QPrinter *printer, const QList<Provvigioni::Voce> &scelte);

    QList<Provvigioni::Voce> voci;
    QComboBox *agente, *anno, *mese, *stato;
    QLabel *totale, *daPagare, *pagate, *scelte;
    QTabWidget *schede;
    QTableWidget *elenco, *perAgente;
    QCheckBox *soloSelezionate;
    QPushButton *segnaPagate, *segnaDaPagare;
};

#endif // RIEP_AGENT_H
