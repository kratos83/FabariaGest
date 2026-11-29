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
