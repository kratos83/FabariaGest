#ifndef DOCUMENTI_H
#define DOCUMENTI_H

#include "righe_documento.h"

#include <QString>
#include <QVariantMap>

/**********************************************************
 * Tabelle dei documenti e operazioni sull'intero documento.
 * Un documento e' identificato da numero ed esercizio.
 * *********************************************************/
namespace Documenti {

struct Famiglia {
    QString testata;            //tabella dell'elenco
    QString dettaglio;          //tabella con tutti i dati di testata
    QString articoli;           //tabella delle righe
    QString colonnaTipo;        //colonna dell'elenco con il codice del tipo
    QString colonnaRiferimento; //vs_ordine o vs_preventivo; vuota negli acquisti
    bool evaso = false;         //l'elenco ha la colonna "evaso"
    RigheDocumento::Movimento movimento = RigheDocumento::NessunMovimento;
};

const Famiglia &fatture_vendita();
const Famiglia &fatture_acquisto();
const Famiglia &ddt();
const Famiglia &ordini();
const Famiglia &preventivi();

//Ordinamento delle condizioni di pagamento: prima rimesse e bonifici,
//poi le ricevute bancarie per numero di giorni
const char *const OrdinePagamenti = "codice LIKE 'RB %', CAST(SUBSTRING(codice,4) AS UNSIGNED), codice";

//Effetto sul magazzino di un documento di quel tipo (la proforma non scarica)
RigheDocumento::Movimento movimento(const Famiglia &famiglia, const QString &tipo);
//Dati per lavorare sulle righe di un documento
RigheDocumento::Documento righe(const Famiglia &famiglia, int numero, int anno, const QString &tipo);

//Anno su cui si sta lavorando
int esercizio();
//Primo numero libero nell'esercizio
int prossimo_numero(const Famiglia &famiglia, int anno);
//Se la tabella ha la riga del documento
bool esiste(const QString &tabella, int numero, int anno);
//Inserisce o aggiorna la riga del documento con i valori indicati per colonna.
//Lancia FabariaException se non riesce
void scrivi(const QString &tabella, QVariantMap valori, int numero, int anno, bool nuova);

//Il documento in cui e' stato trasformato (vuoto se nessuno), letto ora dal database
QString evaso(const Famiglia &famiglia, int numero, int anno);

//Elimina il documento e quanto non ha senso senza di esso (allegati, scadenze e
//provvigioni non ancora pagate). La merce mossa dalle sue righe torna com'era; se il
//documento era nato da un DDT resta invece uscita con quello. I documenti da cui era
//nato tornano trasformabili. Lancia FabariaException
void elimina(const Famiglia &famiglia, int numero, int anno, QStringList *avvisi);

//Crea un documento nuovo dell'esercizio corrente con testata e articoli di un altro,
//e segna l'originale come evaso. "aggiunte" completa o sostituisce i dati di dettaglio.
//La merce non ancora uscita esce se il nuovo documento scarica il magazzino.
//Restituisce il numero del documento creato; lancia FabariaException
int copia(const Famiglia &da, int numero, int anno, const Famiglia &a, const QString &tipo,
          const QString &riferimento, QStringList *avvisi, const QVariantMap &aggiunte = QVariantMap());

}

#endif // DOCUMENTI_H
