#ifndef INSERISCI_ARTICOLO_H
#define INSERISCI_ARTICOLO_H

#include "righe_documento.h"
#include "ui_inserisci_articolo.h"

#include <QDialog>

class QSqlQuery;
class QSqlRecord;

/**********************************************************
 * Inserimento e modifica di una riga di articolo, per
 * tutti i documenti: fatture di vendita e di acquisto,
 * DDT, ordini e preventivi.
 * *********************************************************/
class InserisciArticolo : public QDialog, public Ui::inserisci_articolo
{
    Q_OBJECT

public:
    //"documento" dice in quale tabella scrivere e come muovere il magazzino
    InserisciArticolo(const RigheDocumento::Documento &documento, QWidget *parent = 0);

    //Apre la finestra su una riga gia' presente nel documento
    void modifica(const QSqlRecord &riga);

signals:
    //La riga e' stata scritta
    void salvata();

public slots:
    void inserisci();
    void aggiorna_riga();

private slots:
    void cerca_codart();
    void leggi_qr();
    void leggi_codice_barre();
    void ricalcola();
    void indexComboMisura(const QString &unita);

private:
    void mostra_lotto(bool visibile);
    void riempi_elenco(QComboBox *casella, const QString &query);
    void carica(const QSqlQuery &articolo);
    void svuota();
    RigheDocumento::Riga riga_dal_modulo() const;

    const RigheDocumento::Documento documento;
    //Riga in modifica, vuota quando si inserisce un nuovo articolo
    RigheDocumento::Riga rigaOriginale;
    bool inModifica = false;
};

#endif // INSERISCI_ARTICOLO_H
