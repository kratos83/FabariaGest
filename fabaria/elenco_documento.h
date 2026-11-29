#ifndef ELENCO_DOCUMENTO_H
#define ELENCO_DOCUMENTO_H

#include "documenti.h"

#include <QObject>
#include <QWidget>

class QBoxLayout;
class QComboBox;
class QLabel;
class QLineEdit;
class QSqlTableModel;
class QTableView;
class QTableWidget;

//Contenuto del documento scelto nell'elenco
class PannelloDocumento : public QWidget
{
public:
    explicit PannelloDocumento(const Documenti::Famiglia &famiglia, QWidget *parent = nullptr);
    void mostra(int numero, int anno);
    //Nessun documento scelto
    void pulisci();

private:
    const Documenti::Famiglia famiglia;
    QLabel *titolo, *testata, *totali, *note;
    QTableWidget *righe;
};

/**********************************************************
 * Parte comune delle schermate con l'elenco dei documenti:
 * ricerca mentre si scrive e contenuto del documento scelto.
 * *********************************************************/
class ElencoDocumento : public QObject
{
public:
    struct Parti {
        QTableView *tabella;
        QLineEdit *cerca;
        QComboBox *ambito;      //dove cercare
        QLineEdit *numero;      //nascosto: numero del documento scelto
        QBoxLayout *dettaglio;  //posto del pannello
    };

    ElencoDocumento(const Documenti::Famiglia &famiglia, const Parti &parti, QSqlTableModel *modello,
                    QWidget *schermata);

    //Filtro dell'elenco: documenti dell'esercizio che corrispondono alla ricerca
    QString condizione() const;
    //Da chiamare dopo aver dato il modello alla tabella
    void collega();

private:
    void scegli(int riga);
    void deseleziona();

    const Documenti::Famiglia famiglia;
    const Parti parti;
    QSqlTableModel *const modello;
    PannelloDocumento *pannello;
    bool collegato = false;
};

#endif // ELENCO_DOCUMENTO_H
