/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          Calogero Scarnà (calogero.scarna@codelinsoft.it)
**          Team Codelinsoft (info@codelinsoft.it)
**
** This file is part of the project FabariaGest
**
** LGPLv3 License
**
**  You may use this file under the terms of the LGPLv3 license as follows:
*
** "Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are
** met:
**   * Redistributions of source code must retain the above copyright
**     notice, this list of conditions and the following disclaimer.
**   * Redistributions in binary form must reproduce the above copyright
**     notice, this list of conditions and the following disclaimer in
**     the documentation and/or other materials provided with the
**     distribution.
**   * Neither the name of Codelinsoft and its Subsidiary(-ies) nor the names
**     of its contributors may be used to endorse or promote products derived
**     from this software without specific prior written permission.
**
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
** "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
** LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
** A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
** OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
** DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
** THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
** (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
** OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE."
**
****************************************************************************/
#include "scheda_comune.h"

#include "databasesql.h"
#include "defines.h"
#include "documenti.h"
#include "provvigioni.h"
#include "stampa_comune.h"
#include "tabelle.h"
#include "tipi_documento.h"

#include <QSqlQuery>
#include <QMessageBox>
#include <QCoreApplication>
#include <QLineEdit>
#include <QRegularExpression>
#include <QShortcut>
#include <QSplitter>
#include <QSqlQueryModel>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

QString SchedaComune::condizioneRicerca(const QStringList &colonne, const QString &testo)
{
    QStringList condizioni;
    const QString tutte = "CONCAT_WS(' ',"+colonne.join(',')+")";
    for(QString parola : testo.simplified().split(' ', Qt::SkipEmptyParts)){
        //I caratteri speciali di LIKE valgono come testo
        parola.replace('\\', "\\\\").replace('%', "\\%").replace('_', "\\_");
        condizioni << tutte+" LIKE '%"+Defines::testoSql(parola)+"%'";
    }
    return condizioni.join(" AND ");
}

QString SchedaComune::condizioneParole(const QStringList &indice, const QStringList &colonne, const QString &testo)
{
    //L'indice non contiene le parole di meno di tre lettere
    static const QRegularExpression intera("^[\\p{L}\\p{N}]{3,}$");
    QStringList cercate, altre;
    for(const QString &parola : testo.simplified().split(' ', Qt::SkipEmptyParts)){
        if(intera.match(parola).hasMatch())
            cercate << "+"+parola+"*";
        else
            altre << parola;
    }
    if(cercate.isEmpty())
        return QString();
    QString condizione = "MATCH("+indice.join(',')+") AGAINST('"+cercate.join(' ')+"' IN BOOLEAN MODE)";
    //Cercando in alcune colonne soltanto, l'indice sceglie le righe e le colonne le confermano
    const QString resto = colonne == indice ? altre.join(' ') : testo;
    if(!resto.simplified().isEmpty())
        condizione += " AND "+condizioneRicerca(colonne, resto);
    return condizione;
}

QTimer *SchedaComune::quandoSiSmette(QLineEdit *casella, std::function<void()> cerca)
{
    QTimer *attesa = new QTimer(casella);
    attesa->setSingleShot(true);
    attesa->setInterval(300);
    QObject::connect(casella, &QLineEdit::textChanged, attesa, QOverload<>::of(&QTimer::start));
    QObject::connect(attesa, &QTimer::timeout, casella, cerca);
    return attesa;
}

void SchedaComune::leggiTutto(QSqlQueryModel *modello)
{
    while(modello->canFetchMore())
        modello->fetchMore();
}

void SchedaComune::preparaElenco(QTableView *vista, const QList<int> &colonne, const QList<int> &larghe)
{
    vista->setSelectionBehavior(QAbstractItemView::SelectRows);
    vista->setSelectionMode(QAbstractItemView::SingleSelection);
    vista->setEditTriggers(QAbstractItemView::NoEditTriggers);
    vista->setAlternatingRowColors(true);
    vista->verticalHeader()->hide();

    QHeaderView *testata = vista->horizontalHeader();
    for(int c = 0; c < testata->count(); ++c)
        testata->setSectionHidden(c, !colonne.contains(c));
    for(int posto = 0; posto < colonne.size(); ++posto)
        testata->moveSection(testata->visualIndex(colonne.at(posto)), posto);
    testata->setSectionResizeMode(QHeaderView::ResizeToContents);
    for(int c : larghe)
        testata->setSectionResizeMode(c, QHeaderView::Stretch);
    //Con molte righe basta misurare le prime
    testata->setResizeContentsPrecision(50);
    testata->setHighlightSections(false);
}

void SchedaComune::ricercaRapida(QWidget *finestra, QTableView *vista)
{
    QLineEdit *casella = finestra->findChild<QLineEdit*>("ricerca_rapida");
    QLabel *conteggio = finestra->findChild<QLabel*>("conteggio");
    if(!casella || !vista->model())
        return;
    auto filtra = [casella, conteggio, vista](){
        QAbstractItemModel *modello = vista->model();
        const QStringList parole = casella->text().simplified().split(' ', Qt::SkipEmptyParts);
        int visibili = 0;
        for(int riga = 0; riga < modello->rowCount(); ++riga){
            QStringList celle;
            for(int c = 0; c < modello->columnCount(); ++c)
                if(!vista->isColumnHidden(c))
                    celle << modello->index(riga, c).data().toString();
            const QString testo = celle.join(' ');
            bool trovata = true;
            for(const QString &parola : parole)
                trovata = trovata && testo.contains(parola, Qt::CaseInsensitive);
            vista->setRowHidden(riga, !trovata);
            visibili += trovata;
        }
        if(conteggio)
            conteggio->setText(parole.isEmpty() ? QObject::tr("In elenco: %1").arg(visibili)
                               : QObject::tr("Trovati %1 su %2").arg(visibili).arg(modello->rowCount()));
    };
    QObject::connect(casella, &QLineEdit::textChanged, vista, filtra);
    //Dopo un ricaricamento il filtro si riapplica, quando la vista ha finito di aggiornarsi
    QObject::connect(vista->model(), &QAbstractItemModel::modelReset, vista, filtra, Qt::QueuedConnection);
    QObject::connect(vista->model(), &QAbstractItemModel::layoutChanged, vista, filtra, Qt::QueuedConnection);
    QObject::connect(new QShortcut(QKeySequence(QObject::tr("Ctrl+F")), finestra), &QShortcut::activated, casella,
                     [casella](){
        casella->setFocus();
        casella->selectAll();
    });
    filtra();
}

bool SchedaComune::soloCifre(const QString &testo)
{
    static const QRegularExpression cifre("^[0-9]{11}$");
    return cifre.match(testo).hasMatch();
}

void SchedaComune::quandoScelta(QTableView *vista, std::function<void(int)> scelta)
{
    //Conta la riga selezionata: prendendo il fuoco la tabella ne rende "corrente" una
    //senza che nessuno l'abbia scelta
    QObject::connect(vista->selectionModel(), &QItemSelectionModel::selectionChanged, vista,
                     [vista, scelta](){
        const QModelIndexList scelte = vista->selectionModel()->selectedIndexes();
        if(!scelte.isEmpty())
            scelta(scelte.first().row());
    });
}

QSqlRecord SchedaComune::rigaSalvata(const QString &tabella, const QString &colonna, const QVariant &chiave)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT * FROM "+tabella+" WHERE "+colonna+"=?",
                                                   QVariantList() << chiave);
    return query.next() ? query.record() : QSqlRecord();
}

bool SchedaComune::puoSalvare(QWidget *finestra, const QString &tabella, const QString &colonna,
                              const QVariant &chiave, const QSqlRecord &letta)
{
    const QSqlRecord ora = rigaSalvata(tabella, colonna, chiave);
    if(ora.isEmpty()){
        QMessageBox::warning(finestra, "FabariaGest", QCoreApplication::translate("SchedaComune",
                "Questi dati sono stati eliminati da un'altra postazione: non si possono salvare."));
        return false;
    }
    for(int i = 0; i < ora.count(); ++i)
        if(ora.value(i).toString() != letta.value(ora.fieldName(i)).toString())
            return QMessageBox::question(finestra, "FabariaGest", QCoreApplication::translate("SchedaComune",
                    "Questi dati sono cambiati mentre la scheda era aperta, per esempio da un'altra "
                    "postazione o con un documento.\n\n"
                    "Salvare comunque, sostituendo le modifiche? Rispondendo No si possono "
                    "rileggere scegliendo di nuovo la riga nell'elenco."),
                    QMessageBox::Yes|QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    return true;
}

void SchedaComune::seleziona(QTableView *vista, int colonna, const QString &valore)
{
    QAbstractItemModel *modello = vista->model();
    //La cella scelta deve stare in una colonna visibile, altrimenti la riga non viene mostrata
    const int prima = vista->horizontalHeader()->logicalIndex(0);
    for(int riga = 0; riga < modello->rowCount(); ++riga){
        if(modello->index(riga, colonna).data().toString() != valore)
            continue;
        int visibile = prima;
        for(int posto = 0; posto < modello->columnCount(); ++posto){
            visibile = vista->horizontalHeader()->logicalIndex(posto);
            if(!vista->isColumnHidden(visibile))
                break;
        }
        vista->setCurrentIndex(modello->index(riga, visibile));
        vista->scrollTo(vista->currentIndex());
        return;
    }
    vista->selectionModel()->clear();
}

void SchedaComune::proporzioni(QSplitter *divisore, int elenco, int scheda)
{
    divisore->setStretchFactor(0, elenco);
    divisore->setStretchFactor(1, scheda);
    divisore->setSizes({elenco*1000, scheda*1000});
}

//-------------------------------------------------------------------------
// Situazione
//-------------------------------------------------------------------------

namespace {

using SchedaComune::Movimento;
using SchedaComune::Situazione;

//Condizione che riconosce i documenti del soggetto; quelli senza codice si cercano per nome
QString del_soggetto(const QString &colonnaId, const QString &altra, const QString &colonnaNome,
                     int id, const QString &nome, QVariantList &valori)
{
    QString sql = "("+colonnaId+"=?";
    valori << id;
    if(!nome.trimmed().isEmpty()){
        sql += " OR ("+colonnaId+" IS NULL"+(altra.isEmpty() ? QString() : " AND "+altra+" IS NULL")
               +" AND "+colonnaNome+"=?)";
        valori << nome;
    }
    return sql+")";
}

void leggi_documenti(Situazione &s, bool cliente, int id, const QString &nome)
{
    struct Tabella { const char *nome, *tipo, *titolo; bool deiClienti, deiFornitori, haCliente; };
    static const Tabella tabelle[] = {
        {"fattura_vendita", "tipo_fattura", "Fattura", true, false, true},
        {"fatture_acq", "tipo_fattura", "Fattura d'acquisto", false, true, false},
        {"ddt", "tipo_ddt", "DDT", true, true, true},
        {"ordine", "tipo_ordine", "Ordine", true, true, true},
        {"preventivi", "tipo_preventivo", "Preventivo", true, true, true}
    };
    QStringList parti;
    QVariantList valori;
    for(const Tabella &t : tabelle){
        if(cliente ? !t.deiClienti : !t.deiFornitori)
            continue;
        QVariantList suoi;
        const QString condizione = cliente
                ? del_soggetto("id_cliente", "id_fornitore", "fornitore", id, nome, suoi)
                : del_soggetto("id_fornitore", t.haCliente ? "id_cliente" : "", "fornitore", id, nome, suoi);
        parti << QString("SELECT '%1',%2,id,anno_ins,data,totale FROM %3 WHERE %4")
                 .arg(Defines::testoSql(t.titolo), t.tipo, t.nome, condizione);
        valori << suoi;
    }
    QSqlQuery query = DatabaseSql::selectQueryExec(parti.join(" UNION ALL ")+" ORDER BY 5 DESC,3 DESC", valori);
    while(query.next()){
        const QString tipo = Tipi::nome(query.value(1).toString());
        Movimento m;
        m.documento = QString("%1 n. %2/%3").arg(tipo.isEmpty() ? query.value(0).toString() : tipo,
                                                 query.value(2).toString(), query.value(3).toString());
        m.data = query.value(4).toDate();
        m.importo = query.value(5).toDouble();
        s.documenti << m;
    }
}

//Fatturato o acquisti dell'anno: senza proforma, le note di credito si sottraggono
double volume_anno(bool cliente, int id, const QString &nome, int anno)
{
    QVariantList valori = QVariantList() << anno << Tipi::Proforma;
    const QString condizione = cliente
            ? del_soggetto("id_cliente", "id_fornitore", "fornitore", id, nome, valori)
            : del_soggetto("id_fornitore", "", "fornitore", id, nome, valori);
    QSqlQuery query = DatabaseSql::selectQueryExec(
                QString("SELECT tipo_fattura,totale FROM %1 WHERE anno_ins=? AND COALESCE(tipo_fattura,'')<>? "
                        "AND %2").arg(cliente ? "fattura_vendita" : "fatture_acq", condizione), valori);
    double somma = 0;
    while(query.next()){
        const double importo = query.value(1).toDouble();
        somma += query.value(0).toString() == Tipi::NotaDiCredito ? -std::fabs(importo) : importo;
    }
    return somma;
}

void leggi_scadenze(Situazione &s, bool cliente, int id, const QString &nome)
{
    QVariantList valori;
    const QString condizione = del_soggetto(cliente ? "idcliente" : "idfornitore",
                                            cliente ? "idfornitore" : "idcliente", "cliente", id, nome, valori);
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "SELECT data_scadenza,tipo_doc,num_doc,doc_anno,importo FROM scadenze WHERE flag_sc='N' AND "
                +condizione+" ORDER BY data_scadenza", valori);
    while(query.next()){
        Movimento m;
        m.data = query.value(0).toDate();
        m.documento = QString("%1 n. %2/%3").arg(Tipi::nome(query.value(1).toString()),
                                                 query.value(2).toString(), query.value(3).toString());
        m.importo = query.value(4).toDouble();
        m.inRitardo = m.data.isValid() && m.data < QDate::currentDate();
        if(m.inRitardo)
            m.nota = QObject::tr("scaduta");
        s.aperto += m.importo;
        s.scadenze << m;
    }
}

}

SchedaComune::Situazione SchedaComune::leggi(Soggetto soggetto, int id, const QString &nome, int anno)
{
    Situazione s;
    if(soggetto == Agente){
        for(const Provvigioni::Voce &v : Provvigioni::elenco()){
            if(v.idAgente != id && !(v.idAgente == 0 && v.agente == nome))
                continue;
            Movimento m;
            m.documento = QString("%1 n. %2/%3 - %4").arg(Tipi::nome(v.tipo), QString::number(v.numero),
                                                          QString::number(v.anno), v.cliente);
            m.data = v.data;
            m.importo = v.importo;
            m.nota = v.pagata ? QObject::tr("Pagata") : QObject::tr("Da pagare");
            s.volume += v.importo;
            (v.pagata ? s.pagato : s.aperto) += v.importo;
            s.documenti << m;
        }
        return s;
    }
    const bool cliente = soggetto == Cliente;
    leggi_documenti(s, cliente, id, nome);
    s.volume = volume_anno(cliente, id, nome, anno);
    leggi_scadenze(s, cliente, id, nome);
    return s;
}

PannelloSituazione::PannelloSituazione(SchedaComune::Soggetto soggetto, QWidget *parent)
    : QWidget(parent), soggetto(soggetto), anno(Documenti::esercizio()), titoloScadenze(nullptr),
      scadenze(nullptr)
{
    using namespace SchedaComune;
    const bool agente = soggetto == Agente;

    QVBoxLayout *colonna = new QVBoxLayout(this);
    colonna->setContentsMargins(0, 0, 0, 0);
    avviso = new QLabel(this);
    avviso->setWordWrap(true);
    colonna->addWidget(avviso);

    QHBoxLayout *riquadri = new QHBoxLayout;
    colonna->addLayout(riquadri);
    volume = Tabelle::riquadro(riquadri, agente ? tr("Provvigioni")
            : soggetto == Cliente ? tr("Fatturato %1").arg(anno) : tr("Acquisti %1").arg(anno));
    aperto = Tabelle::riquadro(riquadri, soggetto == Cliente ? tr("Da incassare") : tr("Da pagare"));
    terzo = Tabelle::riquadro(riquadri, agente ? tr("Pagate") : tr("Documenti"));

    if(!agente){
        titoloScadenze = new QLabel(tr("Scadenze aperte"), this);
        scadenze = Tabelle::crea({tr("Scadenza"), tr("Documento"), tr("Importo"), QString()}, 1, this);
        colonna->addWidget(titoloScadenze);
        colonna->addWidget(scadenze, 1);
        colonna->addWidget(new QLabel(tr("Documenti"), this));
    }
    documenti = Tabelle::crea(agente
            ? QStringList{tr("Data"), tr("Fattura"), tr("Provvigione"), tr("Stato")}
            : QStringList{tr("Data"), tr("Documento"), tr("Totale")}, 1, this);
    colonna->addWidget(documenti, 2);
    pulisci();
}

void PannelloSituazione::pulisci()
{
    avviso->setText(tr("Scegli una riga dell'elenco per vederne la situazione."));
    avviso->show();
    for(QLabel *valore : {volume, aperto, terzo})
        valore->setText("-");
    documenti->setRowCount(0);
    if(scadenze)
        scadenze->setRowCount(0);
}

void PannelloSituazione::mostra(int id, const QString &nome)
{
    using namespace SchedaComune;
    const Situazione s = leggi(soggetto, id, nome, anno);
    const bool agente = soggetto == Agente;
    avviso->hide();
    volume->setText(StampaComune::euro(s.volume));
    aperto->setText(StampaComune::euro(s.aperto));
    terzo->setText(agente ? StampaComune::euro(s.pagato) : QString::number(s.documenti.size()));

    auto data = [](const QDate &d){
        return new Tabelle::Cella(d.toString("dd/MM/yyyy"), d.toString(Qt::ISODate));
    };
    documenti->setSortingEnabled(false);
    documenti->setRowCount(0);
    for(const Movimento &m : s.documenti){
        QList<QTableWidgetItem*> celle{data(m.data), new Tabelle::Cella(m.documento),
                                       Tabelle::numero(StampaComune::euro(m.importo), m.importo)};
        if(agente)
            celle << new Tabelle::Cella(m.nota);
        celle.at(1)->setToolTip(m.documento);
        Tabelle::aggiungi(documenti, celle);
    }
    documenti->setSortingEnabled(true);
    documenti->sortByColumn(0, Qt::DescendingOrder);

    if(!scadenze)
        return;
    scadenze->setRowCount(0);
    for(const Movimento &m : s.scadenze){
        const int riga = Tabelle::aggiungi(scadenze,
                {data(m.data), new Tabelle::Cella(m.documento),
                 Tabelle::numero(StampaComune::euro(m.importo), m.importo), new Tabelle::Cella(m.nota)});
        if(m.inRitardo){
            QFont grassetto = scadenze->font();
            grassetto.setBold(true);
            for(int c = 0; c < scadenze->columnCount(); ++c)
                scadenze->item(riga, c)->setFont(grassetto);
        }
    }
}
