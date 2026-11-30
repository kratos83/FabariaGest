#ifndef SCHERMATA_DOCUMENTO_H
#define SCHERMATA_DOCUMENTO_H

#include "documenti.h"

#include <QDialog>
#include <QSqlRecord>
#include <QStringList>
#include <QVariantMap>

#include <functional>

class QAbstractButton;
class QComboBox;
class QDateEdit;
class QDateTimeEdit;
class QLabel;
class QLineEdit;
class QSqlRelationalTableModel;
class QTableView;
class QTextEdit;

/**********************************************************
 * Parte comune delle schermate dei documenti: fatture di
 * vendita e di acquisto, DDT, ordini e preventivi.
 * Intestatario, righe articolo, totali, salvataggio,
 * riapertura e chiusura stanno qui; ogni schermata indica
 * i propri campi e le proprie tabelle e aggiunge quello
 * che ha in piu'.
 * *********************************************************/
class SchermataDocumento : public QDialog
{
    Q_OBJECT

public:
    //Prepara un documento nuovo, con il primo numero libero dell'esercizio
    void nuovo();
    //Mostra un documento salvato; false se non esiste
    bool carica(int numeroDocumento);

    int numero() const;

    enum StatoDocumento {
        Inserimento, 
        Modifica, 
        Visualizzazione
    };
    //Righe articolo del documento
    QSqlRelationalTableModel *mod_grid;

public slots:
    void lista_prodotti();
    void tot_imp_iva();
    virtual void formatta_num();

    //Finestra di inserimento, o di modifica se si passa una riga del documento
    void apri_articolo(const QSqlRecord &riga = QSqlRecord());
    void modifica_riga();
    void elimina();
    void elimina_riga();
    //Importa le righe da un file Excel
    void importa();
    //Aggiunge una riga vuota nella griglia modificabile
    void addRow();

    void inserisci();
    void aggiorna();
    //Chiede conferma; di un documento mai salvato elimina le righe inserite
    void chiudi();
    void reject() override;

protected:
    //I campi della finestra; a zero quelli che una schermata non ha
    struct Campi {
        QLineEdit *numero = nullptr;
        QDateEdit *data = nullptr;
        QComboBox *intestatario = nullptr;
        QComboBox *tipoIntestatario = nullptr;   //senza: sempre un fornitore
        QAbstractButton *nuovoCliente = nullptr, *nuovoFornitore = nullptr;
        QLabel *ragSoc = nullptr, *indirizzo = nullptr, *cap = nullptr, *localita = nullptr,
               *provincia = nullptr, *telefono = nullptr, *fax = nullptr, *partitaIva = nullptr;
        QLineEdit *sconto1 = nullptr, *sconto2 = nullptr, *sconto3 = nullptr;
        QLineEdit *speseTrasporto = nullptr, *speseIncasso = nullptr;
        QLineEdit *imponibile = nullptr, *iva = nullptr, *totale = nullptr;
        QTextEdit *note = nullptr;
        QComboBox *pagamento = nullptr, *listino = nullptr;
        QLineEdit *notePagamento = nullptr, *riferimento = nullptr;
        //Trasporto
        QComboBox *causale = nullptr, *aspetto = nullptr, *vettore = nullptr,
                  *consegna = nullptr, *porto = nullptr;
        QLineEdit *colli = nullptr, *pesoLordo = nullptr, *pesoNetto = nullptr;
        QDateTimeEdit *dataOra = nullptr;
        //Righe
        QTableView *griglia = nullptr, *grigliaModificabile = nullptr;
        QAbstractButton *nuovaRiga = nullptr, *modificaRiga = nullptr, *aggiungiRiga = nullptr;
        QList<QAbstractButton*> eliminaRiga, importa;
        QAbstractButton *esci = nullptr, *salva = nullptr, *aggiorna = nullptr;
    };

    explicit SchermataDocumento(QWidget *parent = 0);

    //Da chiamare nel costruttore della schermata, dopo setupUi
    void prepara(const Documenti::Famiglia &famigliaSchermata, const Campi &campiSchermata);
    //Codice del tipo di documento (vedi tipi_documento.h)
    void imposta_tipo(const QString &codice);

    QString tipo_documento() const { return codiceTipo; }
    //Esercizio del documento aperto
    int anno() const { return annoDocumento; }

    //Condizioni di pagamento: la descrizione si legge, il codice e' il dato della voce
    static void riempi_pagamenti(QComboBox *casella);
    //Riempie una casella con la colonna indicata di una query
    static void riempi_elenco(QComboBox *casella, const QString &query, int colonna = 0);
    //Sceglie il valore salvato anche se nel frattempo e' uscito dall'elenco
    static void scegli(QComboBox *casella, const QString &testo);
    //ID in anagrafica dell'intestatario scelto, per cliente o per fornitore (nullo se non c'e')
    QVariant id_cliente() const;
    QVariant id_fornitore() const;

    //Campi obbligatori ancora vuoti (nessuno se il documento si puo' salvare)
    virtual QList<QWidget*> campi_mancanti() const;
    //Se i dati del trasporto fanno parte del documento
    virtual bool con_trasporto() const { return true; }
    //Valori della tabella di dettaglio, per nome di colonna
    virtual QVariantMap valori_dettaglio() const;
    //Riporta nella finestra i dati salvati
    virtual void carica_dettaglio(const QSqlRecord &dati);
    //Scritture legate al documento, nella stessa transazione. "precedente" e' vuoto se e' nuovo
    virtual void dopo_salvataggio(const QSqlRecord &precedente, QStringList *avvisi);
    //Dati da eliminare quando si abbandona un documento mai salvato
    virtual void scarta_dati();
    //Chiamata quando la finestra passa a un altro documento
    virtual void documento_cambiato();
    //Aggiorna l'elenco da cui si e' aperta la finestra
    virtual void aggiorna_elenco() = 0;

    bool eventFilter(QObject *oggetto, QEvent *evento) override;

private slots:
    void filtra_intestatari();
    void elenco_intestatari();
    void mostra_intestatario();
    void nuovo_cliente();
    void nuovo_fornitore();
    void ricalcola_griglia();
    void aggiorna_intestazione();

private:
    RigheDocumento::Documento documento() const;
    bool a_fornitore() const;
    //L'intestatario salvato nel documento: l'ID prevale, il nome resta quello scritto
    void scegli_intestatario(const QVariant &id, const QString &nome);
    bool esiste_salvato() const;
    QSqlRecord dettaglio_salvato() const;
    void salva(bool nuovoDocumento);
    void scarta_righe();
    void salva_riga_griglia();
    bool invia_griglia(const std::function<bool()> &seguito = std::function<bool()>());
    //Righe presenti, per riconoscere quelle inserite in questa finestra
    QList<RigheDocumento::Riga> righe_presenti() const;

    Documenti::Famiglia famiglia;
    Campi campi;
    QString codiceTipo;
    bool notaDiCredito;
    int annoDocumento;
    //Righe che c'erano gia' quando la finestra si e' aperta sul documento
    QStringList righeIniziali;
};

#endif // SCHERMATA_DOCUMENTO_H
