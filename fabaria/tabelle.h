#ifndef TABELLE_H
#define TABELLE_H

#include <QAbstractItemView>
#include <QBoxLayout>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVariant>
#include <iostream>

/**********************************************************
 * Elementi comuni alle schermate di riepilogo: tabelle in
 * sola lettura e riquadri con un valore in evidenza.
 * *********************************************************/
namespace Tabelle {

//Cella che si ordina secondo il valore e non secondo il testo
class Cella : public QTableWidgetItem
{
public:
    Cella(const QString &testo, const QVariant &ordine = QVariant()) : QTableWidgetItem(testo)
    {
        setData(Qt::UserRole, ordine.isValid() ? ordine : QVariant(testo));
    }
    bool operator<(const QTableWidgetItem &altra) const override
    {
        const QVariant mio = data(Qt::UserRole), suo = altra.data(Qt::UserRole);
        if(mio.type() == QVariant::String)
            return QString::localeAwareCompare(mio.toString(), suo.toString()) < 0;
        return mio.toDouble() < suo.toDouble();
    }
};

//Cella numerica, allineata a destra
inline Cella *numero(const QString &testo, double valore)
{
    Cella *cella = new Cella(testo, valore);
    cella->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    return cella;
}

//Tabella in sola lettura; la colonna "larga" occupa lo spazio che avanza
inline QTableWidget *crea(const QStringList &titoli, int larga, QWidget *parent)
{
    QTableWidget *tabella = new QTableWidget(0, titoli.size(), parent);
    tabella->setHorizontalHeaderLabels(titoli);
    tabella->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabella->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabella->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tabella->setAlternatingRowColors(true);
    tabella->verticalHeader()->hide();
    tabella->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tabella->horizontalHeader()->setSectionResizeMode(larga, QHeaderView::Stretch);
    return tabella;
}

//Aggiunge in fondo una riga con le celle indicate
inline int aggiungi(QTableWidget *tabella, const QList<QTableWidgetItem*> &celle)
{
    const int riga = tabella->rowCount();
    tabella->insertRow(riga);
    for(int c = 0; c < celle.size(); ++c)
        tabella->setItem(riga, c, celle.at(c));
    return riga;
}

//Riquadro con titolo e valore; restituisce l'etichetta del valore
inline QLabel *riquadro(QBoxLayout *riga, const QString &titolo, QLabel **intestazione = nullptr)
{
    QFrame *cornice = new QFrame;
    cornice->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *colonna = new QVBoxLayout(cornice);
    QLabel *nome = new QLabel(titolo, cornice);
    QLabel *valore = new QLabel(cornice);
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC) || defined(Q_OS_FREEBSD)
    QFont carattere("Noto Sans", 10, QFont::Bold);
#else
    QFont carattere("Segoe UI", 10, QFont::Bold);
#endif
    carattere.setPointSize(carattere.pointSize()+6);
    carattere.setBold(true);
    valore->setFont(carattere);
    colonna->addWidget(nome);
    colonna->addWidget(valore);
    riga->addWidget(cornice, 1);
    if(intestazione)
        *intestazione = nome;
    return valore;
}

}

#endif // TABELLE_H
