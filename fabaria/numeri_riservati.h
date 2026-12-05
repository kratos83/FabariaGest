#ifndef NUMERI_RISERVATI_H
#define NUMERI_RISERVATI_H

#include <QString>

#include <functional>

class QLineEdit;

/**********************************************************
 * Con piu' postazioni sullo stesso database: numeri dei
 * documenti e codici delle anagrafiche riservati gia' da
 * quando si vedono nella finestra. Quelli abbandonati li
 * riprende il successivo. Una serie e' il nome della tabella;
 * le anagrafiche non hanno anno (zero).
 * *********************************************************/
namespace NumeriRiservati {

//Nome del blocco che riserva un numero alla postazione
QString blocco(const QString &serie, int anno, int numero);
//Il numero piu' basso fra quelli abbandonati, altrimenti uno nuovo a partire da "primo".
//Restituisce con il blocco del numero gia' preso; lancia FabariaException
int riserva(const QString &serie, int anno, const std::function<bool(int)> &salvato,
            const std::function<int()> &primo);
//Il numero assegnato e non ancora salvato, da riprendere se si abbandona
void segna(const QString &serie, int anno, int numero);
//Il numero non e' piu' in sospeso: salvato, oppure scartato
void togli(const QString &serie, int anno, int numero);

}

//Il codice di una scheda nuova: clienti, fornitori, agenti e le tabelle di base
class CodiceAnagrafica
{
public:
    explicit CodiceAnagrafica(const QString &tabella, const QString &colonna = "id");
    ~CodiceAnagrafica();

    //Il codice riservato a questa scheda; se non ce n'e' uno lo riserva. Lancia FabariaException
    int prendi();
    //Da chiamare nella transazione che salva l'anagrafica
    void salvato();
    //La scheda non e' piu' quella nuova: se non salvato, il codice tocca al prossimo
    void lascia();

    //Riserva il codice e lo scrive nel campo; se non riesce avvisa
    void scrivi(QLineEdit *campo);
    //Prima di salvare: se il campo ha il codice della scheda nuova controlla che sia ancora
    //libero, altrimenti ne scrive un altro. false, con un avviso, se non si puo' salvare
    bool conferma(QLineEdit *campo);
    //Dopo il salvataggio: il codice usato non e' piu' in sospeso
    void concluso();

private:
    bool esiste(int numero) const;

    const QString tabella, colonna;
    int codice;

    Q_DISABLE_COPY(CodiceAnagrafica)
};

#endif // NUMERI_RISERVATI_H
