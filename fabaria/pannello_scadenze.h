#ifndef PANNELLO_SCADENZE_H
#define PANNELLO_SCADENZE_H

#include <QList>
#include <QWidget>

class QLabel;
class QTabWidget;
class QTableWidget;

/**********************************************************
 * Riquadro delle scadenze della finestra principale: una
 * scheda per periodo, con data, giorno e importo.
 * *********************************************************/
class PannelloScadenze : public QWidget
{
    Q_OBJECT

public:
    explicit PannelloScadenze(QWidget *parent = 0);

public slots:
    //Rilegge le scadenze dal database
    void aggiorna();

signals:
    //Doppio clic su una scadenza
    void apriScadenza(int id);
    //Pulsante di gestione
    void apriGestione();

private:
    struct Scheda
    {
        QString titolo;
        QString condizione;
        bool delSoloEsercizio;  //filtra sull'anno di esercizio
        QTableWidget *tabella;
        QLabel *totale;
    };

    void aggiungiScheda(const QString &titolo, const QString &condizione, bool delSoloEsercizio = false);
    int riempi(const Scheda &scheda);

    QTabWidget *schede;
    QList<Scheda> elenco;
    bool primaVolta;
};

#endif // PANNELLO_SCADENZE_H
