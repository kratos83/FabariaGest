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
#include "pannello_scadenze.h"
#include "aggiornamento_elenchi.h"
#include "tipi_documento.h"
#include "databasesql.h"

#include <QApplication>
#include <QDate>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

enum Colonna { Data, Giorno, Quando, Intestatario, Documento, Importo, Pagamento, Colonne };

//Righe mostrate in ogni scheda: il numero e il totale le contano tutte
const int Massimo = 1000;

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

//Testi da tradurre, nel contesto "PannelloScadenze"
struct TestiScadenze
{
    Q_DECLARE_TR_FUNCTIONS(PannelloScadenze)
};

//"oggi", "tra 3 giorni", "scaduta da 5 giorni"...
QString quando(int giorni, bool pagata)
{
    if(pagata)
        return TestiScadenze::tr("pagata");
    if(giorni == 0)
        return TestiScadenze::tr("oggi");
    if(giorni == 1)
        return TestiScadenze::tr("domani");
    if(giorni > 1)
        return TestiScadenze::tr("tra %1 giorni").arg(giorni);
    if(giorni == -1)
        return TestiScadenze::tr("scaduta ieri");
    return TestiScadenze::tr("scaduta da %1 giorni").arg(-giorni);
}

QString euro(double valore)
{
    return QString::fromUtf8("€ ") + QLocale(QLocale::Italian).toString(valore, 'f', 2);
}

}

PannelloScadenze::PannelloScadenze(QWidget *parent) :
    QWidget(parent),
    schede(new QTabWidget(this)),
    primaVolta(true)
{
    QLabel *titolo = new QLabel(TestiScadenze::tr("Scadenze"), this);
    QFont carattere = titolo->font();
    carattere.setPointSize(14);
    carattere.setBold(true);
    titolo->setFont(carattere);

    QPushButton *rileggi = new QPushButton(TestiScadenze::tr("Aggiorna"), this);
    QPushButton *gestione = new QPushButton(TestiScadenze::tr("Gestisci scadenze"), this);
    connect(rileggi, &QPushButton::clicked, this, &PannelloScadenze::aggiorna);
    connect(gestione, &QPushButton::clicked, this, &PannelloScadenze::apriGestione);

    QHBoxLayout *testata = new QHBoxLayout;
    testata->addWidget(titolo);
    testata->addStretch();
    testata->addWidget(rileggi);
    testata->addWidget(gestione);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    disposizione->addLayout(testata);
    disposizione->addWidget(schede);

    aggiungiScheda(TestiScadenze::tr("Scadute"), "flag_sc='N' and data_scadenza<CURDATE()");
    aggiungiScheda(TestiScadenze::tr("Oggi"), "flag_sc='N' and data_scadenza=CURDATE()");
    aggiungiScheda(TestiScadenze::tr("Prossimi 7 giorni"),
                   "flag_sc='N' and data_scadenza>CURDATE() and data_scadenza<=CURDATE() + INTERVAL 7 DAY");
    aggiungiScheda(TestiScadenze::tr("Mese successivo"),
                   "flag_sc='N' and DATE_FORMAT(data_scadenza,'%Y%m')=DATE_FORMAT(CURDATE() + INTERVAL 1 MONTH,'%Y%m')");
    aggiungiScheda(TestiScadenze::tr("Mese precedente"),
                   "flag_sc='N' and DATE_FORMAT(data_scadenza,'%Y%m')=DATE_FORMAT(CURDATE() - INTERVAL 1 MONTH,'%Y%m')");
    aggiungiScheda(TestiScadenze::tr("Anno corrente"), "flag_sc='N' and YEAR(data_scadenza)=YEAR(CURDATE())");
    aggiungiScheda(TestiScadenze::tr("Tutte"), "1=1", true);

    //Le scadenze cambiano anche solo con il passare dei giorni
    QTimer *orologio = new QTimer(this);
    connect(orologio, &QTimer::timeout, this, &PannelloScadenze::aggiorna);
    orologio->start(10*60*1000);

    aggiorna();
    //E quando un'altra postazione registra o salda una scadenza
    new AggiornamentoElenchi(this, {"scadenze"}, [this](){
        aggiorna();
        return true;
    });
}

void PannelloScadenze::aggiungiScheda(const QString &titolo, const QString &condizione, bool delSoloEsercizio)
{
    QWidget *pagina = new QWidget(schede);

    QTableWidget *tabella = new QTableWidget(0, Colonne, pagina);
    tabella->setHorizontalHeaderLabels({TestiScadenze::tr("Data"), TestiScadenze::tr("Giorno"), TestiScadenze::tr("Quando"), TestiScadenze::tr("Cliente o fornitore"),
                                        TestiScadenze::tr("Documento"), TestiScadenze::tr("Importo"), TestiScadenze::tr("Pagamento")});
    tabella->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tabella->setSelectionBehavior(QAbstractItemView::SelectRows);
    tabella->setSelectionMode(QAbstractItemView::SingleSelection);
    tabella->verticalHeader()->hide();
    //Per la larghezza delle colonne bastano le prime righe
    tabella->horizontalHeader()->setResizeContentsPrecision(50);
    connect(tabella, &QTableWidget::cellDoubleClicked, this, [this, tabella](int riga, int){
        emit apriScadenza(tabella->item(riga, Data)->data(Qt::UserRole+1).toInt());
    });

    QLabel *totale = new QLabel(pagina);
    totale->setAlignment(Qt::AlignRight);

    QVBoxLayout *disposizione = new QVBoxLayout(pagina);
    disposizione->addWidget(tabella);
    disposizione->addWidget(totale);

    schede->addTab(pagina, titolo);
    elenco << Scheda{titolo, condizione, delSoloEsercizio, tabella, totale};
}

int PannelloScadenze::riempi(const Scheda &scheda)
{
    QString condizione = scheda.condizione;
    QVariantList valori;
    if(scheda.delSoloEsercizio){
        condizione += " and doc_anno=?";
        valori << DatabaseSql::getConfigurazioneSql("Esercizioconfigurazione");
    }

    int quanteInTutto = 0;
    double somma = 0;
    QSqlQuery totali = DatabaseSql::selectQueryExec(
                "select count(*),coalesce(sum(importo),0) from scadenze where "+condizione, valori);
    if(totali.next()){
        quanteInTutto = totali.value(0).toInt();
        somma = totali.value(1).toDouble();
    }
    const QString sql = "select id,data_scadenza,cliente,tipo_doc,num_doc,importo,pag_fatt,flag_sc from scadenze where "
                        + condizione + " order by data_scadenza,id limit " + QString::number(Massimo);

    QTableWidget *tabella = scheda.tabella;
    tabella->setSortingEnabled(false);
    tabella->setRowCount(0);
    //Ricalcolare le larghezze a ogni riga inserita rallenta molto
    tabella->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);

    const QDate oggi = QDate::currentDate();
    const QLocale italiano(QLocale::Italian);
    QSqlQuery query = DatabaseSql::selectQueryExec(sql, valori);
    while(query.next()){
        const QDate data = query.value("data_scadenza").toDate();
        const int giorni = oggi.daysTo(data);
        const bool pagata = query.value("flag_sc").toString() != "N";
        const double importo = query.value("importo").toDouble();
        QString giorno = italiano.dayName(data.dayOfWeek());
        if(!giorno.isEmpty())
            giorno[0] = giorno[0].toUpper();

        const int riga = tabella->rowCount();
        tabella->insertRow(riga);
        tabella->setItem(riga, Data, new Cella(data.toString("dd/MM/yyyy"), data.toJulianDay()));
        tabella->setItem(riga, Giorno, new Cella(giorno, data.dayOfWeek()));
        tabella->setItem(riga, Quando, new Cella(quando(giorni, pagata), giorni));
        tabella->setItem(riga, Intestatario, new Cella(query.value("cliente").toString()));
        tabella->setItem(riga, Documento, new Cella((Tipi::nome(query.value("tipo_doc").toString())+" "
                                                     + TestiScadenze::tr("n. %1").arg(query.value("num_doc").toString())).trimmed()));
        tabella->setItem(riga, Importo, new Cella(euro(importo), importo));
        tabella->setItem(riga, Pagamento, new Cella(query.value("pag_fatt").toString()));
        tabella->item(riga, Data)->setData(Qt::UserRole+1, query.value("id"));
        tabella->item(riga, Importo)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        //Rosso le scadute, arancio quelle di oggi, giallo quelle della settimana
        QColor fondo;
        if(!pagata && giorni < 0)
            fondo = QColor("#fbd9d3");
        else if(!pagata && giorni == 0)
            fondo = QColor("#ffe0b2");
        else if(!pagata && giorni <= 7)
            fondo = QColor("#fff6c2");
        if(fondo.isValid())
            for(int c = 0; c < Colonne; ++c){
                tabella->item(riga, c)->setBackground(fondo);
                tabella->item(riga, c)->setForeground(QColor("#202020"));
            }
    }
    tabella->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tabella->horizontalHeader()->setSectionResizeMode(Intestatario, QHeaderView::Stretch);
    tabella->setSortingEnabled(true);
    tabella->sortByColumn(Data, Qt::AscendingOrder);

    QString quante = quanteInTutto == 1 ? TestiScadenze::tr("1 scadenza")
                                        : TestiScadenze::tr("%1 scadenze").arg(quanteInTutto);
    if(quanteInTutto > tabella->rowCount())
        quante += TestiScadenze::tr(" (in elenco le prime %1)").arg(tabella->rowCount());
    scheda.totale->setText(quante + TestiScadenze::tr(" - totale ") + euro(somma));
    return quanteInTutto;
}

void PannelloScadenze::aggiorna()
{
    int daMostrare = -1;
    for(int i = 0; i < elenco.size(); ++i){
        const int numero = riempi(elenco.at(i));
        schede->setTabText(i, QString("%1 (%2)").arg(elenco.at(i).titolo).arg(numero));
        //All'avvio si apre la prima scheda urgente che ha qualcosa
        if(daMostrare < 0 && i < 3 && numero > 0)
            daMostrare = i;
    }
    if(primaVolta)
        schede->setCurrentIndex(daMostrare < 0 ? 2 : daMostrare);
    primaVolta = false;
}
