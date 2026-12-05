#ifndef AGGIORNAMENTO_ELENCHI_H
#define AGGIORNAMENTO_ELENCHI_H

#include <QObject>
#include <QStringList>

#include <functional>

class QTableView;
class QWidget;

/**********************************************************
 * Con piu' postazioni sullo stesso database: controlla ogni
 * pochi secondi le tabelle indicate e, se sono cambiate,
 * ricarica quello che si vede, senza disturbare chi lavora.
 * *********************************************************/
class AggiornamentoElenchi : public QObject
{
public:
    //"ricarica" restituisce false se in quel momento non si puo': si ritenta
    AggiornamentoElenchi(QWidget *vista, const QStringList &tabelle, std::function<bool()> ricarica);
    //Per un elenco: la tabella resta alla stessa altezza
    static void elenco(QTableView *vista, const QStringList &tabelle, std::function<void()> ricarica);

private:
    void controlla();

    QWidget *const vista;
    const QStringList tabelle;
    const std::function<bool()> ricarica;
    QString ultima;
};

#endif // AGGIORNAMENTO_ELENCHI_H
