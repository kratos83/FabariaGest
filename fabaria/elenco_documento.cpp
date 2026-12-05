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
#include "elenco_documento.h"
#include "aggiornamento_elenchi.h"

#include "databasesql.h"
#include "defines.h"
#include "elenco_limitato.h"
#include "scheda_comune.h"
#include "stampa_comune.h"
#include "tabelle.h"
#include "tipi_documento.h"

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QShortcut>
#include <QSqlRecord>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QVBoxLayout>

namespace {

enum Ambito { TuttiICampi, PerNumero, PerIntestatario, PerTipo };

//Importi dell'elenco scritti come somme in euro
class DelegatoEuro : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QString displayText(const QVariant &valore, const QLocale &) const override
    {
        return StampaComune::euro(valore);
    }

protected:
    void initStyleOption(QStyleOptionViewItem *opzioni, const QModelIndex &indice) const override
    {
        QStyledItemDelegate::initStyleOption(opzioni, indice);
        opzioni->displayAlignment = Qt::AlignRight | Qt::AlignVCenter;
    }
};

//Condizione sul tipo: i documenti hanno il codice, la ricerca si fa sul nome
QString condizione_tipo(const QString &colonna, const QString &testo)
{
    QStringList codici;
    for(const Tipi::Voce &voce : Tipi::elenco())
        if(Tipi::nome(voce.codice).contains(testo, Qt::CaseInsensitive)
                || QString(voce.codice).compare(testo, Qt::CaseInsensitive) == 0)
            codici << "'"+QString(voce.codice)+"'";
    return codici.isEmpty() ? QString("1=0") : colonna+" IN ("+codici.join(',')+")";
}

}

//-------------------------------------------------------------------------
// Ricerca
//-------------------------------------------------------------------------

ElencoDocumento::ElencoDocumento(const Documenti::Famiglia &famiglia, const Parti &parti, ElencoLimitato *modello,
                                 QWidget *schermata)
    : QObject(schermata), famiglia(famiglia), parti(parti), modello(modello),
      pannello(new PannelloDocumento(famiglia, schermata))
{
    parti.dettaglio->addWidget(pannello);
    parti.numero->hide();
    parti.ambito->clear();
    parti.ambito->addItems({tr("Tutti i campi"), tr("Numero"), tr("Cliente o fornitore"), tr("Tipo")});

    avviso = new QLabel(schermata);
    avviso->setWordWrap(true);
    avviso->hide();
    parti.dettaglio->addWidget(avviso);
    //Prima che la tabella abbia il modello, per non leggere l'elenco due volte
    parti.tabella->horizontalHeader()->setSortIndicator(0, Qt::DescendingOrder);
    parti.tabella->setSortingEnabled(true);

    SchedaComune::quandoSiSmette(parti.cerca, [this](){ this->modello->filtra(condizione()); });
    connect(parti.ambito, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](){ this->modello->filtra(condizione()); });
    //Cambiando l'elenco non resta scelto un documento che non si vede
    connect(modello, &QAbstractItemModel::modelReset, this, [this](){ deseleziona(); });
    connect(modello, &QAbstractItemModel::modelReset, this, [this](){ aggiorna_avviso(); },
            Qt::QueuedConnection);

    auto *scorciatoia = new QShortcut(QKeySequence(tr("Ctrl+F")), schermata);
    connect(scorciatoia, &QShortcut::activated, this, [parti](){
        parti.cerca->setFocus();
        parti.cerca->selectAll();
    });
}

QString ElencoDocumento::condizione() const
{
    const QString anno = QString("anno_ins=%1").arg(Documenti::esercizio());
    const QString testo = parti.cerca->text().simplified();
    if(testo.isEmpty())
        return anno;

    QString ricerca;
    switch(parti.ambito->currentIndex()){
    case PerNumero:
        //Il numero 1 non deve trovare anche il 21
        ricerca = "CAST(id AS CHAR) LIKE '"+Defines::testoSql(testo)+"%'";
        break;
    case PerIntestatario:
        ricerca = SchedaComune::condizioneRicerca({"fornitore"}, testo);
        break;
    case PerTipo:
        ricerca = condizione_tipo(famiglia.colonnaTipo, testo);
        break;
    default: {
        //Ogni parola deve trovarsi nel numero, nell'intestatario, nella data o nel tipo
        QStringList parole;
        for(const QString &parola : testo.split(' '))
            parole << "("+SchedaComune::condizioneRicerca(
                          {"id", "fornitore", "DATE_FORMAT(data,'%d/%m/%Y')"}, parola)
                      +" OR "+condizione_tipo(famiglia.colonnaTipo, parola)+")";
        ricerca = parole.join(" AND ");
    }
    }
    return anno+" AND "+ricerca;
}

void ElencoDocumento::rileggi()
{
    const QHeaderView *testata = parti.tabella->horizontalHeader();
    modello->setSort(testata->sortIndicatorSection(), testata->sortIndicatorOrder());
    modello->filtra(condizione());
}

void ElencoDocumento::aggiorna_avviso()
{
    const bool tagliato = modello->rowCount() >= ElencoLimitato::Massimo;
    if(tagliato)
        avviso->setText(tr("Documenti in elenco: %1. Gli altri si trovano con la ricerca.")
                        .arg(modello->inElenco(!parti.cerca->text().trimmed().isEmpty())));
    avviso->setVisible(tagliato);
}

void ElencoDocumento::collega()
{
    //Testata delle colonne e importi
    const int totale = modello->record().indexOf("totale");
    if(totale >= 0)
        parti.tabella->setItemDelegateForColumn(totale, new DelegatoEuro(parti.tabella));
    modello->setHeaderData(modello->record().indexOf("fornitore"), Qt::Horizontal,
                           famiglia.testata == Documenti::fatture_acquisto().testata
                           ? tr("Fornitore") : tr("Cliente o fornitore"));
    parti.tabella->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    parti.tabella->horizontalHeader()->setSectionResizeMode(modello->record().indexOf("fornitore"),
                                                            QHeaderView::Stretch);
    if(collegato)
        return;
    collegato = true;
    //Conta la riga selezionata, non quella che la tabella rende "corrente" prendendo il fuoco
    connect(parti.tabella->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this](){
        const QModelIndexList scelte = parti.tabella->selectionModel()->selectedIndexes();
        if(scelte.isEmpty())
            deseleziona();
        else
            scegli(scelte.first().row());
    });
}

void ElencoDocumento::sorveglia(std::function<void()> totali)
{
    AggiornamentoElenchi::elenco(parti.tabella, {famiglia.testata, famiglia.dettaglio, famiglia.articoli},
                                 [this, totali](){
        const QString numero = parti.numero->text();
        deseleziona();
        modello->select();
        SchedaComune::leggiTutto(modello);
        totali();
        if(!numero.isEmpty())
            SchedaComune::seleziona(parti.tabella, 0, numero);
    });
}

void ElencoDocumento::scegli(int riga)
{
    const QSqlRecord r = modello->record(riga);
    parti.numero->setText(r.value("id").toString());
    pannello->mostra(r.value("id").toInt(), r.value("anno_ins").toInt());
}

void ElencoDocumento::deseleziona()
{
    parti.numero->clear();
    pannello->pulisci();
}

//-------------------------------------------------------------------------
// Contenuto del documento
//-------------------------------------------------------------------------

PannelloDocumento::PannelloDocumento(const Documenti::Famiglia &famiglia, QWidget *parent)
    : QWidget(parent), famiglia(famiglia)
{
    QVBoxLayout *colonna = new QVBoxLayout(this);
    colonna->setContentsMargins(0, 0, 0, 0);
    titolo = new QLabel(this);
    titolo->setProperty("titolo", true);
    testata = new QLabel(this);
    totali = new QLabel(this);
    note = new QLabel(this);
    for(QLabel *etichetta : {titolo, testata, totali, note}){
        etichetta->setWordWrap(true);
        etichetta->setTextFormat(Qt::PlainText);
        etichetta->setTextInteractionFlags(Qt::TextSelectableByMouse);
    }
    righe = Tabelle::crea({tr("Articolo"), tr("Q.tà"), tr("Prezzo"), tr("IVA %"), tr("Totale")}, 0, this);
    totali->setAlignment(Qt::AlignRight);
    colonna->addWidget(titolo);
    colonna->addWidget(testata);
    colonna->addWidget(righe, 1);
    colonna->addWidget(totali);
    colonna->addWidget(note);
    pulisci();
}

void PannelloDocumento::pulisci()
{
    titolo->setText(tr("Nessun documento scelto"));
    testata->setText(tr("Scegli una riga dell'elenco per vederne il contenuto."));
    totali->clear();
    note->clear();
    righe->setRowCount(0);
}

void PannelloDocumento::mostra(int numero, int anno)
{
    const QVariantList chiave = QVariantList() << numero << anno;
    const QString condizione = " WHERE id=? AND anno_ins=?";
    QSqlQuery elenco = DatabaseSql::selectQueryExec("SELECT * FROM "+famiglia.testata+condizione, chiave);
    if(!elenco.next()){
        pulisci();
        return;
    }
    const QSqlRecord e = elenco.record();
    QSqlQuery completo = DatabaseSql::selectQueryExec("SELECT * FROM "+famiglia.dettaglio+condizione, chiave);
    const QSqlRecord d = completo.next() ? completo.record() : QSqlRecord();
    //Un campo assente in quella famiglia di documenti vale come vuoto
    auto testo = [&d](const char *nome){
        return d.indexOf(nome) < 0 ? QString() : d.value(nome).toString().trimmed();
    };

    const QString tipo = e.value(famiglia.colonnaTipo).toString();
    titolo->setText(tr("%1 n. %2 del %3").arg(Tipi::nome(tipo)).arg(numero)
                    .arg(e.value("data").toDate().toString("dd/MM/yyyy")));

    QStringList intestazione;
    intestazione << (testo("rag_soc").isEmpty() ? e.value("fornitore").toString() : testo("rag_soc"));
    const QString luogo = StampaComune::unisci({testo("indirizzo"), testo("cap"), testo("localita"), testo("prov")});
    if(!luogo.isEmpty())
        intestazione << luogo;
    if(!testo("piva_cfis").isEmpty())
        intestazione << tr("C.F./P.IVA: %1").arg(testo("piva_cfis"));
    if(famiglia.evaso){
        const QString evaso = e.value("evaso").toString();
        intestazione << (evaso.isEmpty() ? tr("Non ancora trasformato") : Tipi::descrizione_evaso(evaso));
    }
    testata->setText(intestazione.join('\n'));

    righe->setRowCount(0);
    QSqlQuery articoli = DatabaseSql::selectQueryExec(
                "SELECT nome_articolo,quantita,prezzo_unit,iva,totale,descrizione FROM "+famiglia.articoli
                +condizione, chiave);
    while(articoli.next()){
        auto numerica = [&](int c, bool euro){
            const double valore = articoli.value(c).toDouble();
            return Tabelle::numero(euro ? StampaComune::euro(valore) : StampaComune::numero(valore), valore);
        };
        Tabelle::Cella *nome = new Tabelle::Cella(articoli.value(0).toString());
        nome->setToolTip(articoli.value(5).toString());
        Tabelle::aggiungi(righe, {nome, numerica(1, false), numerica(2, true), numerica(3, false), numerica(4, true)});
    }

    if(d.isEmpty())
        totali->setText(tr("Totale %1").arg(StampaComune::euro(e.value("totale"))));
    else
        totali->setText(tr("Imponibile %1    IVA %2\nTotale %3")
                        .arg(StampaComune::euro(d.value("prezzo_s_iva")), StampaComune::euro(d.value("iva")),
                             StampaComune::euro(d.value("totale"))));

    QStringList annotazioni;
    auto aggiungi = [&](const QString &etichetta, const char *campo){
        if(!testo(campo).isEmpty())
            annotazioni << etichetta+": "+testo(campo);
    };
    aggiungi(tr("Pagamento"), "tipo_pagamento");
    aggiungi(tr("Riferimento"), famiglia.colonnaRiferimento.toLatin1().constData());
    aggiungi(tr("Numero fattura del fornitore"), "numero_fattura");
    aggiungi(tr("Agente"), "agente");
    aggiungi(tr("Note"), "annotazioni");
    aggiungi(tr("Note"), "note_fattura");
    QSqlQuery scadenze = DatabaseSql::selectQueryExec(
                "SELECT data_scadenza,importo,flag_sc FROM scadenze WHERE num_doc=? AND doc_anno=? AND tipo_doc=? "
                "ORDER BY data_scadenza", QVariantList() << numero << anno << tipo);
    while(scadenze.next())
        annotazioni << tr("Scadenza %1: %2 (%3)")
                       .arg(scadenze.value(0).toDate().toString("dd/MM/yyyy"),
                            StampaComune::euro(scadenze.value(1)),
                            scadenze.value(2).toString() == "N" ? tr("da pagare") : tr("pagata"));
    note->setText(annotazioni.join('\n'));
}
