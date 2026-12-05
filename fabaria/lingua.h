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
#ifndef LINGUA_H
#define LINGUA_H

#include <QCoreApplication>
#include <QLocale>
#include <QString>
#include <QStringList>
#include <QVariant>

namespace Defines {

//La lingua del computer: italiano se il sistema e' in italiano, inglese in ogni altro caso.
//Conta la lingua dell'interfaccia, non il formato di date e numeri
inline QString linguaDelSistema()
{
    const QStringList lingue = QLocale::system().uiLanguages();
    return !lingue.isEmpty() && lingue.first().startsWith("it", Qt::CaseInsensitive) ? "Italian" : "English";
}

//La lingua del programma su questo computer: quella imposta nelle preferenze, altrimenti
//quella del sistema
inline QString linguaDelProgramma(const QString &scelta)
{
    return scelta == "Italian" || scelta == "English" ? scelta : linguaDelSistema();
}

//Per i nomi di giorni e mesi, nella lingua con cui il programma e' stato avviato
inline QLocale localeDeiNomi()
{
    return qApp->property("lingua").toString() == "English" ? QLocale(QLocale::English, QLocale::UnitedKingdom)
                                                            : QLocale(QLocale::Italian);
}

}

#endif // LINGUA_H
