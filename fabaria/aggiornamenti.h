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
#ifndef AGGIORNAMENTI_H
#define AGGIORNAMENTI_H

#include <QByteArray>
#include <QCoreApplication>
#include <QString>
#include <QUrl>

class QWidget;

namespace Aggiornamenti {

struct Pubblicazione {
    QString versione;           //senza la "v" iniziale; vuota se la risposta non e' valida
    QUrl pagina;
    QString nome;               //programma di installazione per questo computer
    QUrl installatore;
    QUrl somme;                 //elenco SHA256SUMS
    QString nomeElenco;         //elenco dei file del programma, per scaricare solo quelli cambiati
    QUrl elenco;
};

//Legge la risposta di GitHub; "finale" e' la parte finale del nome del file da installare
Pubblicazione leggi(const QByteArray &risposta, const QString &finale);
bool piuRecente(const QString &pubblicata, const QString &installata);
//Impronta del file nell'elenco SHA256SUMS, vuota se non c'e'
QByteArray impronta(const QByteArray &elenco, const QString &nome);
//Parte finale del nome del programma di installazione per questo computer, vuota su Linux
QString finaleInstallatore();
//Parte finale del nome dell'elenco dei file del programma per questo computer, vuota su Linux
QString finaleElenco();

//Cerca una versione nuova. Se richiesto dall'utente si risponde sempre;
//altrimenti si disturba soltanto quando c'e' qualcosa da installare
void controlla(QWidget *finestra, bool richiesto);

}

#endif // AGGIORNAMENTI_H
