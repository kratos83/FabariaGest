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
#include "rientro_magazzino.h"
#include "databasesql.h"
#include "documenti.h"
#include "tipi_documento.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

//Testi da tradurre, nel contesto "RientroMagazzino"
struct TestiRientro
{
    Q_DECLARE_TR_FUNCTIONS(RientroMagazzino)
};

QString numero(double valore)
{
    return QLocale(QLocale::Italian).toString(valore, 'g', 10);
}

//La famiglia in cui sta un documento di quel tipo
const Documenti::Famiglia &famiglia(const QString &tipo)
{
    if(tipo == Tipi::Preventivo)
        return Documenti::preventivi();
    if(tipo == Tipi::Ordine)
        return Documenti::ordini();
    return Documenti::fatture_vendita();
}

}

QList<Rientro::Documento> Rientro::cerca()
{
    //Un documento trasformato ha passato i suoi movimenti a quello nuovo
    const QList<QPair<QString,QString> > ricerche = {
        {Tipi::Preventivo, "COALESCE(h.evaso,'')=''"},
        {Tipi::Ordine,     "COALESCE(h.evaso,'')=''"},
        {Tipi::Proforma,   QString("h.tipo_fattura='%1'").arg(Tipi::Proforma)}
    };

    QList<Documento> trovati;
    for(const QPair<QString,QString> &ricerca : ricerche){
        const Documenti::Famiglia &f = famiglia(ricerca.first);
        QSqlQuery query = DatabaseSql::selectQueryExec(
                    "SELECT h.id,h.anno_ins,h.data,h.fornitore,a.nome_articolo,a.cod_art,a.qta_magazzino FROM "
                    +f.testata+" h JOIN "+f.articoli+" a ON a.id=h.id AND a.anno_ins=h.anno_ins WHERE "
                    +ricerca.second+" AND a.qta_magazzino<>0 ORDER BY h.anno_ins,h.id");
        while(query.next()){
            const int id = query.value(0).toInt(), anno = query.value(1).toInt();
            if(trovati.isEmpty() || trovati.last().tipo != ricerca.first
                    || trovati.last().id != id || trovati.last().anno != anno){
                Documento d;
                d.tipo = ricerca.first;
                d.id = id;
                d.anno = anno;
                d.data = query.value(2).toDate();
                d.intestatario = query.value(3).toString();
                trovati << d;
            }
            const QString nome = query.value(4).toString().isEmpty() ? query.value(5).toString()
                                                                     : query.value(4).toString();
            trovati.last().quantita += query.value(6).toDouble();
            trovati.last().articoli << nome+": "+numero(query.value(6).toDouble());
        }
    }
    return trovati;
}

bool Rientro::applica(const Documento &d, QStringList *avvisi)
{
    return RigheDocumento::restituisci(Documenti::righe(famiglia(d.tipo), d.id, d.anno, d.tipo), avvisi);
}

// -------------------------------------------------------------------- finestra

RientroMagazzino::RientroMagazzino(QWidget *parent) :
    QDialog(parent)
{
    setWindowTitle(TestiRientro::tr("Rimetti in magazzino"));
    resize(1100, 550);

    QLabel *avviso = new QLabel(TestiRientro::tr(
        "Preventivi, ordini e fatture proforma non scaricano più il magazzino. Qui sono elencati quelli, non "
        "ancora trasformati, che avevano scaricato merce con le versioni precedenti.\n"
        "Seleziona solo i documenti la cui merce non è mai uscita: le quantità tornano in magazzino e il "
        "documento resta com'è. Nulla viene modificato finché non premi «Rimetti in magazzino»."), this);
    avviso->setWordWrap(true);

    elenco = new QTableWidget(0, 5, this);
    elenco->setHorizontalHeaderLabels({TestiRientro::tr("Documento"), TestiRientro::tr("Data"), TestiRientro::tr("Cliente o fornitore"),
        TestiRientro::tr("Articoli e quantità scaricate"), TestiRientro::tr("Totale quantità")});
    elenco->setEditTriggers(QAbstractItemView::NoEditTriggers);
    elenco->setSelectionBehavior(QAbstractItemView::SelectRows);
    elenco->setSelectionMode(QAbstractItemView::SingleSelection);
    elenco->verticalHeader()->hide();
    elenco->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    elenco->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    esito = new QLabel(this);
    esito->setWordWrap(true);
    QPushButton *preventivi = new QPushButton(TestiRientro::tr("Seleziona i preventivi"), this);
    esegui = new QPushButton(TestiRientro::tr("Rimetti in magazzino"), this);
    QPushButton *chiudi = new QPushButton(TestiRientro::tr("Chiudi"), this);

    QHBoxLayout *pulsanti = new QHBoxLayout;
    pulsanti->addWidget(preventivi);
    pulsanti->addStretch();
    pulsanti->addWidget(esegui);
    pulsanti->addWidget(chiudi);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    QLabel *titolo = new QLabel(TestiRientro::tr("Rimetti in magazzino"), this);
    titolo->setProperty("titolo", true);
    disposizione->addWidget(titolo);
    disposizione->addWidget(avviso);
    disposizione->addWidget(elenco);
    disposizione->addWidget(esito);
    disposizione->addLayout(pulsanti);

    connect(chiudi, &QPushButton::clicked, this, &QDialog::close);
    connect(esegui, &QPushButton::clicked, this, &RientroMagazzino::rimetti);
    connect(preventivi, &QPushButton::clicked, this, [this](){
        for(int i = 0; i < documenti.size(); ++i)
            if(documenti.at(i).tipo == Tipi::Preventivo)
                elenco->item(i, 0)->setCheckState(Qt::Checked);
    });
    connect(elenco, &QTableWidget::itemChanged, this, &RientroMagazzino::aggiornaPulsante);

    cerca();
}

void RientroMagazzino::cerca()
{
    documenti = Rientro::cerca();

    elenco->setRowCount(0);
    for(const Rientro::Documento &d : documenti){
        const int riga = elenco->rowCount();
        elenco->insertRow(riga);
        const QStringList valori{Tipi::nome(d.tipo)+" "+TestiRientro::tr("n. %1").arg(d.id)+"/"+QString::number(d.anno),
            d.data.toString("dd/MM/yyyy"), d.intestatario, d.articoli.join("; "), numero(d.quantita)};
        for(int c = 0; c < valori.size(); ++c){
            QTableWidgetItem *cella = new QTableWidgetItem(valori.at(c));
            cella->setToolTip(c == 3 ? d.articoli.join("\n") : QString());
            if(c == 4)
                cella->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if(c == 0)
                cella->setCheckState(Qt::Unchecked);
            elenco->setItem(riga, c, cella);
        }
    }
    if(documenti.isEmpty())
        esito->setText(TestiRientro::tr("Non ci sono quantità da rimettere in magazzino."));
    aggiornaPulsante();
}

void RientroMagazzino::aggiornaPulsante()
{
    bool scelto = false;
    for(int i = 0; i < elenco->rowCount(); ++i)
        if(elenco->item(i, 0) && elenco->item(i, 0)->checkState() == Qt::Checked)
            scelto = true;
    esegui->setEnabled(scelto);
}

void RientroMagazzino::rimetti()
{
    QList<Rientro::Documento> scelti;
    for(int i = 0; i < documenti.size(); ++i)
        if(elenco->item(i, 0)->checkState() == Qt::Checked)
            scelti << documenti.at(i);
    if(scelti.isEmpty())
        return;

    if(QMessageBox::warning(this, "FabariaGest",
                            TestiRientro::tr("Le quantità di %1 documenti torneranno in magazzino.\n\n"
                                "L'operazione non si può annullare. Continuare?").arg(scelti.size()),
                            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    int riusciti = 0;
    QStringList avvisi;
    for(const Rientro::Documento &d : scelti)
        if(Rientro::applica(d, &avvisi))
            ++riusciti;

    cerca();
    QString testo = TestiRientro::tr("Documenti sistemati: %1 di %2.").arg(riusciti).arg(scelti.size());
    if(!avvisi.isEmpty())
        testo += "\n" + avvisi.join("\n");
    esito->setText(testo);
}
