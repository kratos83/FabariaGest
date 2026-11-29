#ifndef STAMPA_COMUNE_H
#define STAMPA_COMUNE_H

#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

/**********************************************************
 * Formati e dati comuni a tutte le stampe, usati anche
 * dai plugin.
 * *********************************************************/
namespace StampaComune {

//Un numero scritto con la virgola o con il punto
double aNumero(const QVariant &valore);

//Numero con al massimo "massimo" decimali, almeno "minimo"
QString numero(const QVariant &valore, int minimo = 0, int massimo = 3);
QString euro(const QVariant &valore);
//Prezzi unitari: si mostrano i decimali in piu' solo se presenti
QString prezzo(const QVariant &valore);
QString percento(const QVariant &valore);

//Unisce le parti non vuote
QString unisci(const QStringList &parti, const QString &separatore = " ");
QString conEtichetta(const QString &etichetta, const QString &valore);
QString localita(const QString &cap, const QString &citta, const QString &provincia);

//Intestazione con i dati dell'azienda predefinita, logo e pie' di pagina
QVariantMap datiAzienda();

//Aggiunge una riga alla tabella del modello, con il fondo alternato
void aggiungiRiga(QVariantList &righe, QVariantMap riga);

}

#endif // STAMPA_COMUNE_H
