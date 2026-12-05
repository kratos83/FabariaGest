#include "elenco_limitato.h"

#include "databasesql.h"
#include "scheda_comune.h"

#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QSqlQuery>

ElencoLimitato::ElencoLimitato(QObject *parent) : QSqlRelationalTableModel(parent)
{
}

void ElencoLimitato::setTable(const QString &tabella)
{
    colonnaOrdine = -1;
    QSqlRelationalTableModel::setTable(tabella);
}

void ElencoLimitato::setSort(int colonna, Qt::SortOrder verso)
{
    colonnaOrdine = colonna;
    versoOrdine = verso;
    QSqlRelationalTableModel::setSort(colonna, verso);
}

QString ElencoLimitato::selectStatement() const
{
    const QString istruzione = QSqlRelationalTableModel::selectStatement();
    if(istruzione.isEmpty() || !limitato)
        return istruzione;
    return istruzione+" LIMIT "+QString::number(Massimo);
}

void ElencoLimitato::filtra(const QString &condizione)
{
    //Un elenco gia' letto si rilegge da solo quando cambia la condizione
    const bool letto = query().isActive();
    setFilter(condizione);
    if(!letto)
        select();
    SchedaComune::leggiTutto(this);
}

void ElencoLimitato::filtra(const QString &veloce, const QString &completa)
{
    if(!veloce.isEmpty()){
        filtra(veloce);
        if(rowCount() > 0)
            return;
    }
    filtra(completa);
}

void ElencoLimitato::collegaRicerca(QLineEdit *casella, QLabel *conteggio, const QStringList &indice,
                                    const QStringList &colonne)
{
    this->casella = casella;
    this->conteggio = conteggio;
    this->indice = indice;
    colonneCercate = colonne;
    SchedaComune::quandoSiSmette(casella, [this](){ rileggi(); });
}

void ElencoLimitato::rileggi()
{
    const QString testo = casella ? casella->text() : QString();
    filtra(SchedaComune::condizioneParole(indice, colonneCercate, testo),
           SchedaComune::condizioneRicerca(colonneCercate, testo));
    if(conteggio)
        conteggio->setText(tr("In elenco: %1").arg(inElenco(!testo.trimmed().isEmpty())));
}

QString ElencoLimitato::inElenco(bool ricerca) const
{
    const QLocale lingua;
    if(!limitato || rowCount() < Massimo)
        return QString::number(rowCount());
    //Contare tutti i risultati di una ricerca costerebbe quanto rifarla
    if(ricerca)
        return tr("oltre %1").arg(lingua.toString(Massimo));
    return tr("%1 di %2").arg(lingua.toString(rowCount()), lingua.toString(totale()));
}

int ElencoLimitato::totale() const
{
    if(!limitato || rowCount() < Massimo)
        return rowCount();
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT COUNT(*) FROM "+tableName()
                                                   +(filter().isEmpty() ? QString() : " WHERE "+filter()));
    return query.next() ? query.value(0).toInt() : rowCount();
}

std::unique_ptr<ElencoLimitato> ElencoLimitato::intero() const
{
    QApplication::setOverrideCursor(Qt::WaitCursor);
    std::unique_ptr<ElencoLimitato> tutto(new ElencoLimitato);
    tutto->limitato = false;
    tutto->setTable(tableName());
    for(int c = 0; c < columnCount(); ++c)
        tutto->setHeaderData(c, Qt::Horizontal, headerData(c, Qt::Horizontal));
    if(colonnaOrdine >= 0)
        tutto->setSort(colonnaOrdine, versoOrdine);
    tutto->filtra(filter());
    QApplication::restoreOverrideCursor();
    return tutto;
}
