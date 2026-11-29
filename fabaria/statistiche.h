#ifndef STATISTICHE_H
#define STATISTICHE_H

#include "statistiche_dati.h"

#include <QDialog>

class GraficoMensile;
class QComboBox;
class QLabel;
class QPrinter;
class QTableWidget;

/**********************************************************
 * Statistiche: andamento mensile, clienti e articoli,
 * preventivi e ordini, agenti.
 * *********************************************************/
class statistiche : public QDialog
{
    Q_OBJECT

public:
    explicit statistiche(QWidget *parent = 0);

public slots:
    //Rilegge i numeri secondo anno, periodo e importi scelti
    void aggiorna();
    void anteprima();
    void stampa_pdf();

private:
    void stampa(QPrinter *printer);

    Statistiche::Dati dati;
    QComboBox *anno, *mese, *importi;
    QLabel *vendite, *confronto, *acquisti, *differenza;
    QLabel *titoloVendite, *titoloConfronto, *titoloAcquisti;
    GraficoMensile *grafico;
    QTableWidget *mensile, *clienti, *articoli, *documenti, *agenti;
};

#endif // STATISTICHE_H
