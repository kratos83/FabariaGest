#ifndef ESPORTAZIONE_H
#define ESPORTAZIONE_H

#include <QCoreApplication>
#include <QProgressDialog>
#include <QString>
#include <QStringList>

#include <functional>

class ElencoLimitato;
class QPrinter;
class QWidget;

//Finestra che mostra a che punto e' un lavoro lungo e permette di annullarlo
class Avanzamento
{
    Q_DECLARE_TR_FUNCTIONS(Avanzamento)

public:
    Avanzamento(QWidget *parent, const QString &titolo);
    //Fase di cui non si conosce la durata; "annullabile" falso toglie il pulsante
    void attesa(const QString &testo, bool annullabile = true);
    //Fase contata; false se l'utente ha annullato
    bool passo(int fatte, int totale, const QString &testo, bool annullabile = true);
    bool annullato() const;

private:
    QProgressDialog dialogo;
};

/**********************************************************
 * Stampe ed esportazioni degli elenchi: comprendono tutte
 * le righe trovate, non solo quelle mostrate, e con molte
 * righe fanno vedere l'avanzamento.
 * *********************************************************/
namespace Esportazione {

//Disegna l'elenco ricevuto sulla stampante
using Stampa = std::function<void(QPrinter *, ElencoLimitato *)>;

//Anteprima di stampa; per gli elenchi molto lunghi si avvisa e si sceglie la stampante
void anteprima(QWidget *parent, const ElencoLimitato *elenco, const QString &titolo, const Stampa &stampa);

//Chiedono il nome del file e lo scrivono
void pdf(QWidget *parent, const ElencoLimitato *elenco, const Stampa &stampa);
void excel(QWidget *parent, const ElencoLimitato *elenco, const QStringList &titoli);
//"colonne": quelle da scrivere, nell'ordine
void csv(QWidget *parent, const ElencoLimitato *elenco, const QList<int> &colonne, const QStringList &titoli);

//I titoli delle colonne cosi' come li ha l'elenco
QStringList titoli(const ElencoLimitato *elenco);

//La finestra di avanzamento della stampa lunga in corso; nulla negli altri casi
Avanzamento *in_corso();

}

#endif // ESPORTAZIONE_H
