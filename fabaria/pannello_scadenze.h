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

#ifndef PANNELLO_SCADENZE_H
#define PANNELLO_SCADENZE_H

#include <QList>
#include <QWidget>

class QLabel;
class QTabWidget;
class QTableWidget;

/**********************************************************
 * Riquadro delle scadenze della finestra principale: una
 * scheda per periodo, con data, giorno e importo.
 * *********************************************************/
class PannelloScadenze : public QWidget
{
    Q_OBJECT

public:
    explicit PannelloScadenze(QWidget *parent = 0);

public slots:
    //Rilegge le scadenze dal database
    void aggiorna();

signals:
    //Doppio clic su una scadenza
    void apriScadenza(int id);
    //Pulsante di gestione
    void apriGestione();

private:
    struct Scheda
    {
        QString titolo;
        QString condizione;
        bool delSoloEsercizio;  //filtra sull'anno di esercizio
        QTableWidget *tabella;
        QLabel *totale;
    };

    void aggiungiScheda(const QString &titolo, const QString &condizione, bool delSoloEsercizio = false);
    int riempi(const Scheda &scheda);

    QTabWidget *schede;
    QList<Scheda> elenco;
    bool primaVolta;
};

#endif // PANNELLO_SCADENZE_H
