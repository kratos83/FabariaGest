#ifndef TIPI_DOCUMENTO_H
#define TIPI_DOCUMENTO_H

#include <QList>
#include <QString>
#include <QStyledItemDelegate>

/**********************************************************
 * Tipi di documento. Nel database si salva il codice; il
 * nome serve solo per mostrarlo e puo' essere tradotto.
 * *********************************************************/
namespace Tipi {

const char *const FatturaImmediata = "FI";
const char *const FatturaAccompagnatoria = "FA";
const char *const Proforma = "FP";
const char *const NotaDiCredito = "NC";
const char *const Scontrino = "SC";
const char *const FatturaAcquisto = "FAC";
const char *const Ddt = "DDT";
const char *const Ordine = "ORD";
const char *const Preventivo = "PRE";

struct Voce {
    const char *codice;
    const char *nome;       //nome italiano, usato anche nei database da convertire
};
const QList<Voce> &elenco();

//Nome da mostrare; un codice sconosciuto resta com'e'
QString nome(const QString &codice);
//Codice di un tipo scritto con il nome o con il codice; altrimenti il testo invariato
QString codice(const QString &testo);

//La colonna "evaso" contiene il codice del documento nato da questo
QString descrizione_evaso(const QString &codice);
//Fatture emesse al cliente: immediate, accompagnatorie, proforma, note di credito
bool fattura_di_vendita(const QString &codice);

}

//Mostra con il loro nome i codici di una colonna di griglia
class DelegatoTipo : public QStyledItemDelegate
{
public:
    enum Colonna { Tipo, Evaso };

    explicit DelegatoTipo(QObject *parent = 0, Colonna colonna = Tipo);
    QString displayText(const QVariant &valore, const QLocale &locale) const override;

private:
    const Colonna colonna;
};

#endif // TIPI_DOCUMENTO_H
