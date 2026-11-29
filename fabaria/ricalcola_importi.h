#ifndef RICALCOLA_IMPORTI_H
#define RICALCOLA_IMPORTI_H

#include "righe_documento.h"

#include <QDate>
#include <QDialog>
#include <QList>
#include <QStringList>
#include <QVariant>

class QLabel;
class QPushButton;
class QTableWidget;

/**********************************************************
 * Ricerca dei documenti i cui importi salvati non
 * corrispondono a prezzi, quantita', sconti e spese.
 * *********************************************************/
namespace Ricalcolo {

//Riga di articolo con importi da correggere
struct Riga
{
    QVariant codArt;
    QString descrizione;
    double prezzoUnit = 0, quantita = 0, sconto = 0, iva = 0;
    double vecchioImponibile = 0, vecchioTotale = 0;
    RigheDocumento::Importi nuovi;
};

struct Documento
{
    int tipo = 0;               //posizione nell'elenco dei tipi di documento
    QString nomeTipo;
    int id = 0, anno = 0;
    QDate data;
    QString intestatario;
    double vecchioImponibile = 0, vecchiaIva = 0, vecchioTotale = 0;
    RigheDocumento::Totali nuovi;
    QList<Riga> righe;          //solo quelle da correggere
    bool fiscale = false;       //fatture e DDT
    bool haScadenze = false;
};

//Documenti con differenze; non modifica nulla
QList<Documento> cerca();

//Scrive i nuovi importi di righe e totali; scadenze, provvigioni e magazzino restano come sono
bool applica(const Documento &documento, QString *errore);

}

//Finestra con l'anteprima: si ricalcola solo cio' che viene selezionato
class RicalcolaImporti : public QDialog
{
    Q_OBJECT

public:
    explicit RicalcolaImporti(QWidget *parent = 0);

public slots:
    void cerca();
    void ricalcola();

private slots:
    void mostraRighe();
    void aggiornaPulsante();

private:
    QList<Ricalcolo::Documento> documenti;
    QTableWidget *elenco, *dettaglio;
    QLabel *esito;
    QPushButton *esegui;
};

#endif // RICALCOLA_IMPORTI_H
