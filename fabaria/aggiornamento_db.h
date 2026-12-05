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
#ifndef AGGIORNAMENTO_DB_H
#define AGGIORNAMENTO_DB_H

#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

class QWidget;

/**********************************************************
 * Porta un database esistente alla struttura usata da
 * questa versione:
 *  - tabelle e colonne mancanti rispetto allo script di
 *    installazione;
 *  - tabelle InnoDB, importi e nomi piu' capienti;
 *  - numerazione dei documenti per anno;
 *  - collegamento dei documenti a clienti e fornitori per ID;
 *  - tipi di documento salvati come codici.
 * Quello che serve si ricava dal database stesso, per cui
 * l'aggiornamento si puo' ripetere (per esempio dopo il
 * ripristino di una copia vecchia).
 * *********************************************************/
namespace AggiornamentoDb {

struct Passo {
    QString descrizione;
    QStringList comandi;
};

//Vuoto se il database e' aggiornato
QList<Passo> passi();

//Salva l'intero database in un file; il file esiste solo se la copia e' completa.
//Con una password la copia e' cifrata
bool copia_di_sicurezza(const QString &file, QString *errore, const QString &password = QString());

//Esegue i passi e si ferma al primo comando che non riesce. "avanti" e' chiamata prima
//di ogni comando con i comandi gia' eseguiti, il loro totale e il passo in corso
bool applica(const QList<Passo> &passi, QString *errore,
             const std::function<void(int, int, const QString &)> &avanti = nullptr);

//All'avvio e dal menu: se serve chiede conferma, salva una copia e aggiorna.
//false: il database non e' utilizzabile e il programma si deve chiudere
bool all_avvio(QWidget *parent = 0);

}

#endif // AGGIORNAMENTO_DB_H
