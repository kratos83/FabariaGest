#include "aggiornamento_elenchi.h"
#include "databasesql.h"

#include <QApplication>
#include <QScrollBar>
#include <QTableView>
#include <QTimer>

namespace {

//Millisecondi fra un controllo e l'altro
const int Intervallo = 5000;

}

AggiornamentoElenchi::AggiornamentoElenchi(QWidget *vista, const QStringList &tabelle,
                                           std::function<bool()> ricarica)
    : QObject(vista), vista(vista), tabelle(tabelle), ricarica(ricarica),
      ultima(DatabaseSql::impronta(tabelle))
{
    QTimer *orologio = new QTimer(this);
    connect(orologio, &QTimer::timeout, this, [this](){ controlla(); });
    orologio->start(Intervallo);
}

void AggiornamentoElenchi::elenco(QTableView *vista, const QStringList &tabelle, std::function<void()> ricarica)
{
    new AggiornamentoElenchi(vista, tabelle, [vista, ricarica](){
        const int altezza = vista->verticalScrollBar()->value();
        ricarica();
        vista->verticalScrollBar()->setValue(altezza);
        return true;
    });
}

void AggiornamentoElenchi::controlla()
{
    //Si controlla solo cio' che si vede, e mai in mezzo a un'operazione
    if(!vista->isVisible() || DatabaseSql::inTransazione())
        return;
    if(QApplication::activePopupWidget() || QApplication::mouseButtons() != Qt::NoButton)
        return;
    const QWidget *davanti = QApplication::activeModalWidget();
    if(davanti && davanti != vista->window())
        return;

    const QString ora = DatabaseSql::impronta(tabelle);
    if(ora.isEmpty() || ora == ultima)
        return;
    if(ricarica())
        ultima = ora;
}
