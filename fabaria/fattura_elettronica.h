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
#ifndef FATTURA_ELETTRONICA_H
#define FATTURA_ELETTRONICA_H

#include "fatturapa_dati.h"
#include "ui_fattura_elettronica.h"

#include <QDialog>

class QTableWidget;

//Compila, controlla e crea il file della fattura elettronica di una fattura di vendita
class fattura_elettronica : public QDialog, public Ui::fattura_elettronica
{
    Q_OBJECT

public:
    fattura_elettronica(QWidget *parent, int numero, int anno);

    bool trovata() const { return dati.trovata; }
    //La fattura come risulta da quanto scritto nella finestra
    FatturaPA::Fattura raccogli() const;
    //Controlli del file e dei campi della finestra, con gli allegati gia' letti
    FatturaPA::Esito verifica(FatturaPA::Fattura *fattura) const;
    //Scrive il file nella cartella, registra l'invio e salva i dati; false con il motivo in "errore"
    bool creaFile(const QString &cartella, QString *percorso, QString *errore);
    bool salvaTutto(const FatturaPA::Fattura &fattura);

private slots:
    void mostra_controlli();
    void crea_file();
    void salva_dati();
    void applica_formato();
    void nazione_cambiata();
    void aggiorna();
    void ripartisci_rate();
    void aggiungi_riferimento();
    void aggiungi_ddt();
    void aggiungi_rata();
    void aggiungi_allegati();

private:
    void mostra();
    void mostra_riferimento(const FatturaPA::Riferimento &riferimento);
    void mostra_ddt(const FatturaPA::Ddt &ddt);
    void mostra_rata(const FatturaPA::Rata &rata);
    void mostra_allegato(const FatturaPA::Allegato &allegato);
    void mostra_norme(const FatturaPA::Fattura &fattura);
    void togli_riga(QTableWidget *tabella);

    FatturaPA::Caricata dati;
    QMap<QString,QString> norme;        //norma di riferimento per natura
    bool rateAutomatiche = false;       //le rate seguono l'importo da pagare
    bool pronta = false;                //finche' si compila la finestra non si ricalcola
};

#endif // FATTURA_ELETTRONICA_H
