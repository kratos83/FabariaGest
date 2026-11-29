#ifndef BARRA_LATERALE_H
#define BARRA_LATERALE_H

#include <QHash>
#include <QIcon>
#include <QList>
#include <QPair>
#include <QPointer>
#include <QWidget>

class QAction;
class QLabel;
class QMenu;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class QVBoxLayout;

/**********************************************************
 * Menu laterale della finestra principale. Riprende le voci
 * dei menu, quindi comprende anche quelle dei plugin.
 * Si puo' chiudere: resta una striscia di icone, e ogni
 * sezione apre il suo menu di fianco.
 * *********************************************************/
class BarraLaterale : public QWidget
{
    Q_OBJECT

public:
    explicit BarraLaterale(QWidget *parent = 0);

    //Ricostruisce l'elenco: una sezione per menu, in fondo la voce di uscita
    void popola(const QList<QPair<QMenu*,QString> > &sezioni, QAction *esci);

    bool chiusa() const { return ridotta; }

public slots:
    void imposta_chiusa(bool chiusa);
    //Apre la barra se e' chiusa, la chiude se e' aperta
    void alterna();

signals:
    void home();
    void sostieni();
    //La barra e' stata aperta o chiusa
    void chiusa_cambiata(bool chiusa);

protected:
    bool eventFilter(QObject *oggetto, QEvent *evento) override;

private slots:
    void scelta(QTreeWidgetItem *voce);
    void aggiornaData();

private:
    void aggiungi(QTreeWidgetItem *sezione, QMenu *menu);
    //Pulsante della striscia, con il nome come suggerimento
    QToolButton *icona(const QString &nome, const QIcon &disegno);

    QWidget *testata, *piede, *striscia;
    QLabel *logo, *nome;
    QToolButton *interruttore;
    QVBoxLayout *colonnaIcone;
    bool ridotta;
    QTreeWidget *albero;
    QLabel *data;
    QTreeWidgetItem *voceHome;
    QHash<QTreeWidgetItem*, QPointer<QAction> > azioni;
};

#endif // BARRA_LATERALE_H
