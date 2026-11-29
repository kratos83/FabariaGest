#ifndef RIENTRO_MAGAZZINO_H
#define RIENTRO_MAGAZZINO_H

#include <QDate>
#include <QDialog>
#include <QList>
#include <QStringList>

class QLabel;
class QPushButton;
class QTableWidget;

/**********************************************************
 * Preventivi, ordini e proforma non scaricano il magazzino,
 * ma le versioni precedenti lo facevano. Qui si vedono i
 * documenti non ancora trasformati che hanno ancora della
 * merce scaricata, per rimetterla in magazzino.
 * *********************************************************/
namespace Rientro {

struct Documento
{
    QString tipo;               //codice del tipo (vedi tipi_documento.h)
    int id = 0, anno = 0;
    QDate data;
    QString intestatario;
    double quantita = 0;        //merce scaricata dalle righe del documento
    QStringList articoli;       //"nome: quantita'"
};

//Non modifica nulla
QList<Documento> cerca();

//Rimette in magazzino la merce di un documento; il documento resta com'e'
bool applica(const Documento &documento, QStringList *avvisi);

}

//Finestra con l'anteprima: rientra solo cio' che viene selezionato
class RientroMagazzino : public QDialog
{
    Q_OBJECT

public:
    explicit RientroMagazzino(QWidget *parent = 0);

public slots:
    void cerca();
    void rimetti();

private slots:
    void aggiornaPulsante();

private:
    QList<Rientro::Documento> documenti;
    QTableWidget *elenco;
    QLabel *esito;
    QPushButton *esegui;
};

#endif // RIENTRO_MAGAZZINO_H
