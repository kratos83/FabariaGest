/****************************************************************************
** FabariaGest
** Dati della fattura elettronica letti dal database: la fattura di vendita,
** l'azienda, il cliente, i documenti collegati e le scelte fatte l'ultima volta.
****************************************************************************/
#ifndef FATTURAPA_DATI_H
#define FATTURAPA_DATI_H

#include "fatturapa.h"

namespace FatturaPA {

//Da dove arrivano i dati
struct Origine {
    int numero = 0, anno = 0;
    QString tipo;                   //codice del tipo di documento del programma
    int azienda = 0;
    QString tabellaCliente;         //"clienti", "fornitori" o vuoto se non e' in anagrafica
    int cliente = 0;
};

struct Caricata {
    bool trovata = false;
    Origine origine;
    Fattura fattura;
    QStringList note;               //da mostrare a chi compila
    QStringList inviiPrecedenti;    //file gia' creati per questa fattura, dal piu' recente
};

//Solo le fatture immediate e accompagnatorie e le note di credito si inviano
bool inviabile(const QString &tipoDocumento);

Caricata carica(int numero, int anno);

//Riga con cui l'imposta di bollo viene addebitata al cliente
Riga rigaBollo(double importo);

//Scelte da ritrovare quando la stessa fattura viene aperta di nuovo
struct Scelte {
    bool addebitaBollo = false;
};
Scelte scelteSalvate(const Origine &origine);

//Salvataggi: in caso di errore lanciano un'eccezione del database
void salvaDati(const Origine &origine, const Fattura &fattura, const Scelte &scelte);
void salvaAnagrafiche(const Origine &origine, const Fattura &fattura);

int prossimoInvio();
void registraInvio(int invio, const Origine &origine, const QString &nomeFile);

}

#endif // FATTURAPA_DATI_H
