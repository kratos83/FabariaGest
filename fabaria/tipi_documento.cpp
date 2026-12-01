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
#include "tipi_documento.h"

#include <QCoreApplication>

const QList<Tipi::Voce> &Tipi::elenco()
{
    static const QList<Voce> voci = {
        {FatturaImmediata,       QT_TRANSLATE_NOOP("Tipi", "Fattura immediata")},
        {FatturaAccompagnatoria, QT_TRANSLATE_NOOP("Tipi", "Fattura accompagnatoria")},
        {Proforma,               QT_TRANSLATE_NOOP("Tipi", "Fattura proforma")},
        {NotaDiCredito,          QT_TRANSLATE_NOOP("Tipi", "Nota di credito")},
        {Scontrino,              QT_TRANSLATE_NOOP("Tipi", "Scontrino")},
        {FatturaAcquisto,        QT_TRANSLATE_NOOP("Tipi", "Fattura acquisto")},
        {Ddt,                    QT_TRANSLATE_NOOP("Tipi", "DDT")},
        {Ordine,                 QT_TRANSLATE_NOOP("Tipi", "Ordine")},
        {Preventivo,             QT_TRANSLATE_NOOP("Tipi", "Preventivo")}
    };
    return voci;
}

QString Tipi::nome(const QString &codice)
{
    for(const Voce &voce : elenco())
        if(codice == voce.codice)
            return QCoreApplication::translate("Tipi", voce.nome);
    return codice;
}

QString Tipi::codice(const QString &testo)
{
    const QString cercato = testo.trimmed();
    for(const Voce &voce : elenco())
        if(cercato.compare(voce.codice, Qt::CaseInsensitive) == 0
                || cercato.compare(voce.nome, Qt::CaseInsensitive) == 0
                || cercato.compare(QCoreApplication::translate("Tipi", voce.nome), Qt::CaseInsensitive) == 0)
            return voce.codice;
    return testo;
}

QString Tipi::descrizione_evaso(const QString &codice)
{
    if(codice.isEmpty())
        return codice;
    return QCoreApplication::translate("Tipi", "Evaso in %1").arg(nome(codice));
}

bool Tipi::fattura_di_vendita(const QString &codice)
{
    return codice == FatturaImmediata || codice == FatturaAccompagnatoria
        || codice == Proforma || codice == NotaDiCredito;
}

DelegatoTipo::DelegatoTipo(QObject *parent, Colonna colonna) :
    QStyledItemDelegate(parent),
    colonna(colonna)
{
}

QString DelegatoTipo::displayText(const QVariant &valore, const QLocale &) const
{
    return colonna == Evaso ? Tipi::descrizione_evaso(valore.toString()) : Tipi::nome(valore.toString());
}
