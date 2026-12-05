#ifndef ELENCO_LIMITATO_H
#define ELENCO_LIMITATO_H

#include <QCoreApplication>
#include <QSqlRelationalTableModel>
#include <QStringList>

#include <memory>

class QLabel;
class QLineEdit;

/**********************************************************
 * Elenco di una tabella che puo' avere centinaia di migliaia
 * di righe: a video arrivano le prime, la ricerca e
 * l'ordinamento lavorano su tutte.
 * *********************************************************/
class ElencoLimitato : public QSqlRelationalTableModel
{
    Q_DECLARE_TR_FUNCTIONS(ElencoLimitato)

public:
    //Righe mostrate al massimo
    static const int Massimo = 1000;

    explicit ElencoLimitato(QObject *parent = nullptr);

    //Rilegge con la condizione data, una volta sola
    void filtra(const QString &condizione);
    //Prima la condizione veloce, se c'e'; quella completa quando la prima non trova nulla
    void filtra(const QString &veloce, const QString &completa);

    //La casella filtra l'elenco quando si smette di scrivere e l'etichetta dice quante righe
    //si vedono. "indice" sono le colonne dell'indice a parole della tabella
    void collegaRicerca(QLineEdit *casella, QLabel *conteggio, const QStringList &indice,
                        const QStringList &colonne);
    //Rilegge con il testo della casella collegata
    void rileggi();

    //Quante righe si vedono; "ricerca": c'e' del testo nella casella di ricerca
    QString inElenco(bool ricerca) const;

    //Quante sono le righe trovate, comprese quelle non mostrate
    int totale() const;
    //Tutte le righe trovate, nello stesso ordine: per stampe ed esportazioni
    std::unique_ptr<ElencoLimitato> intero() const;

    void setTable(const QString &tabella) override;
    void setSort(int colonna, Qt::SortOrder verso) override;

protected:
    QString selectStatement() const override;

private:
    bool limitato = true;
    int colonnaOrdine = -1;
    Qt::SortOrder versoOrdine = Qt::AscendingOrder;
    QLineEdit *casella = nullptr;
    QLabel *conteggio = nullptr;
    QStringList indice, colonneCercate;
};

#endif // ELENCO_LIMITATO_H
