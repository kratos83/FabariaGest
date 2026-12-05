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
#include "ricalcola_importi.h"
#include "queryexception.h"
#include "tipi_documento.h"
#include "databasesql.h"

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

#include <cmath>

using DatabaseSql::selectQueryExec;

namespace {

//Testi da tradurre, nel contesto "RicalcolaImporti"
struct TestiRicalcolo
{
    Q_DECLARE_TR_FUNCTIONS(RicalcolaImporti)
};

//Tabelle di un tipo di documento
struct Tipo
{
    const char *nome;
    const char *elenco;
    const char *testata;
    const char *righe;
    const char *campoTipo;
    bool fiscale;
};

const Tipo tipi[] = {
    {QT_TRANSLATE_NOOP("RicalcolaImporti", "Fattura di vendita"),  "fattura_vendita", "fatture_vendita_righe", "fatture_righe_vendita_art", "tipo_fattura", true},
    {QT_TRANSLATE_NOOP("RicalcolaImporti", "Fattura di acquisto"), "fatture_acq",     "fatture_acq_righe",     "fatture_righe_acq_art",     "tipo_fattura", true},
    {QT_TRANSLATE_NOOP("RicalcolaImporti", "DDT"),                 "ddt",             "ddt_righe",             "ddt_righe_art",             "tipo_ddt",     true},
    {QT_TRANSLATE_NOOP("RicalcolaImporti", "Ordine"),              "ordine",          "ordine_righe",          "ordine_righe_art",          "tipo_ordine",  false},
    {QT_TRANSLATE_NOOP("RicalcolaImporti", "Preventivo"),          "preventivi",      "prev_righe",            "prev_righe_art",            "tipo_preventivo", false}
};

//Le differenze di pochi centesimi dovute agli arrotondamenti non si segnalano
const double TolleranzaRiga = 0.011;
const double TolleranzaTotali = 0.05;

bool diverso(double a, double b, double tolleranza)
{
    return std::fabs(a-b) > tolleranza;
}

//Un documento e' una nota di credito se lo dice il tipo o se il totale e' negativo
bool notaDiCredito(const Tipo &tipo, int id, int anno, double totale)
{
    if(totale < 0)
        return true;
    QSqlQuery query = selectQueryExec(QString("SELECT %1 FROM %2 WHERE id=? AND anno_ins=?")
                                      .arg(tipo.campoTipo, tipo.elenco), QVariantList() << id << anno);
    if(!query.next())
        return false;
    return query.value(0).toString() == Tipi::NotaDiCredito;
}

bool haScadenze(const Tipo &tipo, int id, int anno)
{
    if(!tipo.fiscale)
        return false;
    QSqlQuery query = selectQueryExec("SELECT id FROM scadenze WHERE num_doc=? AND doc_anno=? LIMIT 1",
                                      QVariantList() << id << anno);
    return query.next();
}

QString euro(double valore)
{
    return QLocale(QLocale::Italian).toString(valore, 'f', 2);
}

}

QList<Ricalcolo::Documento> Ricalcolo::cerca()
{
    QList<Documento> trovati;
    for(int t = 0; t < int(sizeof(tipi)/sizeof(tipi[0])); ++t){
        const Tipo &tipo = tipi[t];
        QSqlQuery testata = selectQueryExec(QString("SELECT * FROM %1 ORDER BY anno_ins,id").arg(tipo.testata));
        while(testata.next()){
            auto valore = [&](const char *nome){ return testata.value(nome).toDouble(); };

            Documento d;
            d.tipo = t;
            d.nomeTipo = TestiRicalcolo::tr(tipo.nome);
            d.id = testata.value("id").toInt();
            d.anno = testata.value("anno_ins").toInt();
            d.data = testata.value("data").toDate();
            d.intestatario = testata.value("fornitore").toString();
            d.vecchioImponibile = valore("prezzo_s_iva");
            d.vecchiaIva = valore("iva");
            d.vecchioTotale = valore("totale");
            d.fiscale = tipo.fiscale;

            QSqlQuery righe = selectQueryExec(QString("SELECT * FROM %1 WHERE id=? AND anno_ins=?").arg(tipo.righe),
                                              QVariantList() << d.id << d.anno);
            QMap<double,double> imponibili;
            bool presenti = false;
            while(righe.next()){
                presenti = true;
                Riga r;
                r.codArt = righe.value("cod_art");
                r.descrizione = righe.value("nome_articolo").toString();
                r.prezzoUnit = righe.value("prezzo_unit").toDouble();
                r.quantita = righe.value("quantita").toDouble();
                r.sconto = righe.value("sconto").toDouble();
                r.iva = righe.value("iva").toDouble();
                r.vecchioImponibile = righe.value("prezzo_s_iva").toDouble();
                r.vecchioTotale = righe.value("totale").toDouble();

                double imponibile = r.vecchioImponibile;
                //Senza prezzo o quantita' non c'e' da cosa ricalcolare: la riga resta com'e'
                if(r.prezzoUnit != 0 && r.quantita != 0){
                    r.nuovi = RigheDocumento::calcolaImporti(r.prezzoUnit, r.quantita, r.iva, r.sconto);
                    if(diverso(r.nuovi.imponibile, r.vecchioImponibile, TolleranzaRiga)
                            || diverso(r.nuovi.totale, r.vecchioTotale, TolleranzaRiga)){
                        d.righe << r;
                        imponibile = r.nuovi.imponibile;
                    }
                }
                imponibili[r.iva] += imponibile;
            }
            //Senza righe non si puo' sapere quali fossero gli importi corretti
            if(!presenti)
                continue;

            d.nuovi = RigheDocumento::calcolaTotali(imponibili, valore("sconto_1"), valore("sconto_2"),
                        valore("sconto_3"), valore("spese_trasporto")+valore("spese_incasso"),
                        notaDiCredito(tipo, d.id, d.anno, d.vecchioTotale));
            if(d.righe.isEmpty()
                    && !diverso(d.nuovi.imponibile, d.vecchioImponibile, TolleranzaTotali)
                    && !diverso(d.nuovi.iva, d.vecchiaIva, TolleranzaTotali)
                    && !diverso(d.nuovi.totale, d.vecchioTotale, TolleranzaTotali))
                continue;

            d.haScadenze = haScadenze(tipo, d.id, d.anno);
            trovati << d;
        }
    }
    return trovati;
}

//Righe, testata ed elenco cambiano insieme oppure per niente
bool Ricalcolo::applica(const Documento &d, QString *errore)
{
    const Tipo &tipo = tipi[d.tipo];
    try{
        DatabaseSql::Transazione transazione;

        for(const Riga &r : d.righe){
            //La riga si riconosce da articolo, prezzo, quantita', sconto e aliquota
            auto numero = [](double valore){ return QString::number(valore, 'f', 5); };
            if(!DatabaseSql::eseguiQuery(QString("UPDATE %1 SET prezzo_s_iva=?,prezzo_c_iva=?,totale=? "
                                                 "WHERE id=? AND anno_ins=? AND cod_art<=>? AND COALESCE(prezzo_unit,0)=? "
                                                 "AND COALESCE(quantita,0)=? AND COALESCE(sconto,0)=? AND COALESCE(iva,0)=?")
                                         .arg(tipo.righe), tipo.righe,
                                         QVariantList() << r.nuovi.imponibile << r.nuovi.lordo << r.nuovi.totale
                                                        << d.id << d.anno << r.codArt << numero(r.prezzoUnit)
                                                        << numero(r.quantita) << numero(r.sconto) << numero(r.iva),
                                         errore))
                return false;
        }

        if(!DatabaseSql::eseguiQuery(QString("UPDATE %1 SET prezzo_s_iva=?,iva=?,totale=? WHERE id=? AND anno_ins=?")
                                     .arg(tipo.testata), tipo.testata,
                                     QVariantList() << d.nuovi.imponibile << d.nuovi.iva << d.nuovi.totale
                                                    << d.id << d.anno, errore))
            return false;

        if(!DatabaseSql::eseguiQuery(QString("UPDATE %1 SET totale=? WHERE id=? AND anno_ins=?").arg(tipo.elenco),
                                     tipo.elenco, QVariantList() << d.nuovi.totale << d.id << d.anno, errore))
            return false;
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        if(errore)
            *errore = QString::fromUtf8(e.what());
        return false;
    }
    return true;
}

// -------------------------------------------------------------------- finestra

RicalcolaImporti::RicalcolaImporti(QWidget *parent) :
    QDialog(parent)
{
    setWindowTitle(TestiRicalcolo::tr("Ricalcola importi dei documenti"));
    resize(1200, 650);

    QLabel *avviso = new QLabel(TestiRicalcolo::tr(
        "Sono elencati i documenti con importi salvati diversi da quelli calcolati su prezzi, quantità, "
        "sconti e spese. Nulla viene modificato finché non premi «Ricalcola selezionati».\n"
        "Una fattura già emessa non andrebbe modificata: in quel caso si emette una nota di credito. "
        "Prima di procedere fai un backup. Scadenze, provvigioni e magazzino non vengono toccati."), this);
    avviso->setWordWrap(true);

    elenco = new QTableWidget(0, 10, this);
    elenco->setHorizontalHeaderLabels({TestiRicalcolo::tr("Documento"), TestiRicalcolo::tr("Data"), TestiRicalcolo::tr("Cliente o fornitore"),
        TestiRicalcolo::tr("Imponibile\nsalvato"), TestiRicalcolo::tr("Imponibile\ncorretto"), TestiRicalcolo::tr("IVA\nsalvata"), TestiRicalcolo::tr("IVA\ncorretta"),
        TestiRicalcolo::tr("Totale\nsalvato"), TestiRicalcolo::tr("Totale\ncorretto"), TestiRicalcolo::tr("Scadenze")});

    dettaglio = new QTableWidget(0, 8, this);
    dettaglio->setHorizontalHeaderLabels({TestiRicalcolo::tr("Articolo"), TestiRicalcolo::tr("Prezzo"), TestiRicalcolo::tr("Quantità"), TestiRicalcolo::tr("Sconto"),
        TestiRicalcolo::tr("Imponibile salvato"), TestiRicalcolo::tr("Imponibile corretto"), TestiRicalcolo::tr("Totale salvato"), TestiRicalcolo::tr("Totale corretto")});
    dettaglio->setMaximumHeight(180);

    for(QTableWidget *tabella : {elenco, dettaglio}){
        tabella->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tabella->setSelectionBehavior(QAbstractItemView::SelectRows);
        tabella->setSelectionMode(QAbstractItemView::SingleSelection);
        tabella->verticalHeader()->hide();
        tabella->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    }
    elenco->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    dettaglio->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);

    esito = new QLabel(this);
    esito->setWordWrap(true);
    QPushButton *nonFiscali = new QPushButton(TestiRicalcolo::tr("Seleziona ordini e preventivi"), this);
    esegui = new QPushButton(TestiRicalcolo::tr("Ricalcola selezionati"), this);
    QPushButton *chiudi = new QPushButton(TestiRicalcolo::tr("Chiudi"), this);

    QHBoxLayout *pulsanti = new QHBoxLayout;
    pulsanti->addWidget(nonFiscali);
    pulsanti->addStretch();
    pulsanti->addWidget(esegui);
    pulsanti->addWidget(chiudi);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    QLabel *titolo = new QLabel(TestiRicalcolo::tr("Ricalcola importi"), this);
    titolo->setProperty("titolo", true);
    disposizione->addWidget(titolo);
    disposizione->addWidget(avviso);
    disposizione->addWidget(elenco);
    disposizione->addWidget(new QLabel(TestiRicalcolo::tr("Righe da correggere nel documento evidenziato:"), this));
    disposizione->addWidget(dettaglio);
    disposizione->addWidget(esito);
    disposizione->addLayout(pulsanti);

    connect(chiudi, &QPushButton::clicked, this, &QDialog::close);
    connect(esegui, &QPushButton::clicked, this, &RicalcolaImporti::ricalcola);
    connect(nonFiscali, &QPushButton::clicked, this, [this](){
        for(int i = 0; i < documenti.size(); ++i)
            if(!documenti.at(i).fiscale)
                elenco->item(i, 0)->setCheckState(Qt::Checked);
    });
    connect(elenco, &QTableWidget::itemSelectionChanged, this, &RicalcolaImporti::mostraRighe);
    connect(elenco, &QTableWidget::itemChanged, this, &RicalcolaImporti::aggiornaPulsante);

    cerca();
}

void RicalcolaImporti::cerca()
{
    documenti = Ricalcolo::cerca();

    elenco->setRowCount(0);
    dettaglio->setRowCount(0);
    for(const Ricalcolo::Documento &d : documenti){
        const int riga = elenco->rowCount();
        elenco->insertRow(riga);
        const QStringList valori{d.nomeTipo+" "+TestiRicalcolo::tr("n. %1").arg(d.id)+"/"+QString::number(d.anno),
            d.data.toString("dd/MM/yyyy"), d.intestatario,
            euro(d.vecchioImponibile), euro(d.nuovi.imponibile), euro(d.vecchiaIva), euro(d.nuovi.iva),
            euro(d.vecchioTotale), euro(d.nuovi.totale), d.haScadenze ? TestiRicalcolo::tr("da controllare") : QString()};
        for(int c = 0; c < valori.size(); ++c){
            QTableWidgetItem *cella = new QTableWidgetItem(valori.at(c));
            if(c >= 3 && c <= 8)
                cella->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if(c == 0)
                cella->setCheckState(Qt::Unchecked);
            elenco->setItem(riga, c, cella);
        }
    }
    if(documenti.isEmpty())
        esito->setText(TestiRicalcolo::tr("Tutti i documenti hanno importi corretti."));
    aggiornaPulsante();
}

void RicalcolaImporti::mostraRighe()
{
    dettaglio->setRowCount(0);
    const int scelto = elenco->currentRow();
    if(scelto < 0 || scelto >= documenti.size())
        return;
    for(const Ricalcolo::Riga &r : documenti.at(scelto).righe){
        const int riga = dettaglio->rowCount();
        dettaglio->insertRow(riga);
        const QStringList valori{r.descrizione, euro(r.prezzoUnit), euro(r.quantita), euro(r.sconto)+"%",
            euro(r.vecchioImponibile), euro(r.nuovi.imponibile), euro(r.vecchioTotale), euro(r.nuovi.totale)};
        for(int c = 0; c < valori.size(); ++c){
            QTableWidgetItem *cella = new QTableWidgetItem(valori.at(c));
            if(c > 0)
                cella->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            dettaglio->setItem(riga, c, cella);
        }
    }
}

void RicalcolaImporti::aggiornaPulsante()
{
    bool scelto = false;
    for(int i = 0; i < elenco->rowCount(); ++i)
        if(elenco->item(i, 0) && elenco->item(i, 0)->checkState() == Qt::Checked)
            scelto = true;
    esegui->setEnabled(scelto);
}

void RicalcolaImporti::ricalcola()
{
    QList<Ricalcolo::Documento> scelti;
    int fiscali = 0;
    for(int i = 0; i < documenti.size(); ++i)
        if(elenco->item(i, 0)->checkState() == Qt::Checked){
            scelti << documenti.at(i);
            if(documenti.at(i).fiscale)
                ++fiscali;
        }
    if(scelti.isEmpty())
        return;

    QString domanda = TestiRicalcolo::tr("Saranno modificati %1 documenti.").arg(scelti.size());
    if(fiscali)
        domanda += "\n" + TestiRicalcolo::tr("%1 sono fatture o DDT: se sono già stati emessi non andrebbero modificati.").arg(fiscali);
    domanda += "\n\n" + TestiRicalcolo::tr("L'operazione non si può annullare. Continuare?");
    if(QMessageBox::warning(this, "FabariaGest", domanda, QMessageBox::Yes | QMessageBox::No,
                            QMessageBox::No) != QMessageBox::Yes)
        return;

    int corretti = 0;
    QStringList problemi, scadenze;
    for(const Ricalcolo::Documento &d : scelti){
        const QString nome = d.nomeTipo+" "+TestiRicalcolo::tr("n. %1").arg(d.id)+"/"+QString::number(d.anno);
        QString errore;
        if(Ricalcolo::applica(d, &errore)){
            ++corretti;
            if(d.haScadenze)
                scadenze << nome;
        }
        else
            problemi << nome+": "+errore;
    }

    cerca();
    QString testo = TestiRicalcolo::tr("Documenti ricalcolati: %1.").arg(corretti);
    if(!scadenze.isEmpty())
        testo += "\n" + TestiRicalcolo::tr("Controlla le scadenze di: %1").arg(scadenze.join(", "));
    if(!problemi.isEmpty())
        testo += "\n" + TestiRicalcolo::tr("Non riusciti: %1").arg(problemi.join("\n"));
    esito->setText(testo);
}
