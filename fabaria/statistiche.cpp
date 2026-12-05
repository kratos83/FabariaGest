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
#include "statistiche.h"
#include "lingua.h"
#include "documenti.h"
#include "grafico_mensile.h"
#include "print.h"
#include "stampa_comune.h"
#include "tabelle.h"

#include <QApplication>
#include <QComboBox>
#include <QFileDialog>
#include <QLocale>
#include <QPrintPreviewDialog>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QtPrintSupport/QPrinter>

#include <cmath>
#include <functional>

using StampaComune::euro;
using StampaComune::numero;

namespace {

//Testi da tradurre, nel contesto "Statistiche"
struct TestiStatistiche
{
    Q_DECLARE_TR_FUNCTIONS(Statistiche)
};

QString nome_mese(int mese)
{
    QString nome = Defines::localeDeiNomi().standaloneMonthName(mese);
    return nome.left(1).toUpper()+nome.mid(1);
}

QTableWidgetItem *importo(double valore)
{
    return Tabelle::numero(euro(valore), valore);
}

QTableWidgetItem *intero(int valore)
{
    return Tabelle::numero(QString::number(valore), valore);
}

//Parte di un totale; senza un totale positivo la percentuale non ha senso
QTableWidgetItem *quota(double parte, double totale)
{
    const double q = totale > 0 ? parte*100/totale : 0;
    return Tabelle::numero(totale > 0 ? StampaComune::percento(std::round(q*10)/10) : QString(), q);
}

QWidget *con_nota(QWidget *contenuto, const QString &testo, QWidget *parent)
{
    QWidget *pagina = new QWidget(parent);
    QVBoxLayout *colonna = new QVBoxLayout(pagina);
    QLabel *nota = new QLabel(testo, pagina);
    nota->setWordWrap(true);
    colonna->addWidget(contenuto, 1);
    colonna->addWidget(nota);
    return pagina;
}

}

statistiche::statistiche(QWidget *parent) :
    QDialog(parent)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setObjectName("statistiche");
    setWindowTitle(TestiStatistiche::tr("Statistiche"));
    resize(1100, 720);

    QLabel *titolo = new QLabel(TestiStatistiche::tr("Statistiche"), this);
    QFont carattere = titolo->font();
    carattere.setPointSize(14);
    carattere.setBold(true);
    titolo->setFont(carattere);

    anno = new QComboBox(this);
    anno->setObjectName("anno");
    mese = new QComboBox(this);
    mese->setObjectName("mese");
    importi = new QComboBox(this);
    importi->setObjectName("importi");
    for(int a : Statistiche::anni())
        anno->addItem(QString::number(a), a);
    anno->setCurrentIndex(anno->findData(Documenti::esercizio()));
    mese->addItem(TestiStatistiche::tr("Tutto l'anno"), 0);
    for(int m = 1; m <= 12; ++m)
        mese->addItem(nome_mese(m), m);
    importi->addItem(TestiStatistiche::tr("Senza IVA"), false);
    importi->addItem(TestiStatistiche::tr("Con IVA"), true);

    auto pulsante = [this](const QString &testo, const char *icona, const QString &scorciatoia){
        QPushButton *p = new QPushButton(QIcon::fromTheme(icona), testo, this);
        p->setAutoDefault(false);
        p->setShortcut(QKeySequence(scorciatoia));
        return p;
    };
    QPushButton *vedi = pulsante(TestiStatistiche::tr("Anteprima di stampa"), "stampa", "Ctrl+P");
    vedi->setObjectName("anteprima");
    QPushButton *pdf = pulsante(TestiStatistiche::tr("Esporta PDF"), "pdf", "Ctrl+D");
    pdf->setObjectName("pdf");
    QPushButton *esci = pulsante(TestiStatistiche::tr("Chiudi"), "esci", "Ctrl+E");

    QHBoxLayout *filtri = new QHBoxLayout;
    filtri->addWidget(titolo);
    filtri->addStretch();
    const QList<QPair<QString,QComboBox*> > campi{{TestiStatistiche::tr("Anno"), anno}, {TestiStatistiche::tr("Periodo"), mese},
                                                  {TestiStatistiche::tr("Importi"), importi}};
    for(const QPair<QString,QComboBox*> &campo : campi){
        filtri->addWidget(new QLabel(campo.first, this));
        campo.second->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        filtri->addWidget(campo.second);
    }

    QHBoxLayout *riquadri = new QHBoxLayout;
    vendite = Tabelle::riquadro(riquadri, TestiStatistiche::tr("Vendite"), &titoloVendite);
    vendite->setObjectName("vendite");
    confronto = Tabelle::riquadro(riquadri, QString(), &titoloConfronto);
    confronto->setObjectName("confronto");
    acquisti = Tabelle::riquadro(riquadri, TestiStatistiche::tr("Acquisti"), &titoloAcquisti);
    acquisti->setObjectName("acquisti");
    differenza = Tabelle::riquadro(riquadri, TestiStatistiche::tr("Vendite meno acquisti"));
    differenza->setObjectName("differenza");

    QTabWidget *schede = new QTabWidget(this);
    schede->setObjectName("schede");

    QSplitter *andamento = new QSplitter(Qt::Vertical, schede);
    grafico = new GraficoMensile(andamento);
    mensile = Tabelle::crea({TestiStatistiche::tr("Mese"), TestiStatistiche::tr("Vendite"), TestiStatistiche::tr("Anno precedente"), TestiStatistiche::tr("Variazione"),
                             TestiStatistiche::tr("Acquisti"), TestiStatistiche::tr("Vendite meno acquisti")}, 0, andamento);
    mensile->setObjectName("mensile");
    andamento->addWidget(grafico);
    andamento->addWidget(mensile);
    andamento->setSizes({1000, 1000});
    andamento->setChildrenCollapsible(false);
    schede->addTab(andamento, TestiStatistiche::tr("Andamento mensile"));

    QSplitter *migliori = new QSplitter(Qt::Vertical, schede);
    clienti = Tabelle::crea({TestiStatistiche::tr("Cliente"), TestiStatistiche::tr("Documenti"), TestiStatistiche::tr("Venduto"), TestiStatistiche::tr("Quota")}, 0, migliori);
    clienti->setObjectName("clienti");
    articoli = Tabelle::crea({TestiStatistiche::tr("Codice"), TestiStatistiche::tr("Articolo"), TestiStatistiche::tr("Quantità"), TestiStatistiche::tr("Venduto"), TestiStatistiche::tr("Quota")},
                             1, migliori);
    articoli->setObjectName("articoli");
    migliori->addWidget(clienti);
    migliori->addWidget(articoli);
    migliori->setChildrenCollapsible(false);
    migliori->setSizes({1000, 1000});
    schede->addTab(con_nota(migliori, TestiStatistiche::tr("Gli importi degli articoli sono quelli delle righe, prima degli "
                   "sconti applicati all'intero documento e senza le spese."), schede), TestiStatistiche::tr("Clienti e articoli"));

    documenti = Tabelle::crea({TestiStatistiche::tr("Documento"), TestiStatistiche::tr("Emessi"), TestiStatistiche::tr("Valore"), TestiStatistiche::tr("Conclusi"),
                               TestiStatistiche::tr("Valore conclusi"), TestiStatistiche::tr("In corso"), TestiStatistiche::tr("Valore in corso"), TestiStatistiche::tr("Aperti"),
                               TestiStatistiche::tr("Valore aperti"), TestiStatistiche::tr("Conclusi %")}, 0, schede);
    documenti->setObjectName("documenti");
    schede->addTab(con_nota(documenti, TestiStatistiche::tr("Conclusi: arrivati a DDT o fattura. In corso: diventati ordine o "
                   "proforma, non ancora consegnati. Aperti: non ancora trasformati."), schede),
                   TestiStatistiche::tr("Preventivi e ordini"));

    agenti = Tabelle::crea({TestiStatistiche::tr("Agente"), TestiStatistiche::tr("Documenti"), TestiStatistiche::tr("Merce senza IVA"), TestiStatistiche::tr("Provvigioni"),
                            TestiStatistiche::tr("Pagate"), TestiStatistiche::tr("Da pagare")}, 0, schede);
    agenti->setObjectName("agenti");
    schede->addTab(con_nota(agenti, TestiStatistiche::tr("Documenti con una provvigione registrata, come in Situazione agenti; "
                   "gli importi sono sempre senza IVA."), schede), TestiStatistiche::tr("Agenti"));

    QHBoxLayout *pulsanti = new QHBoxLayout;
    pulsanti->addWidget(new QLabel(TestiStatistiche::tr("Le proforma sono escluse; le note di credito sono sottratte."), this));
    pulsanti->addStretch();
    pulsanti->addWidget(vedi);
    pulsanti->addWidget(pdf);
    pulsanti->addWidget(esci);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    disposizione->addLayout(filtri);
    disposizione->addLayout(riquadri);
    disposizione->addWidget(schede, 1);
    disposizione->addLayout(pulsanti);

    for(QComboBox *casella : {anno, mese, importi})
        connect(casella, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &statistiche::aggiorna);
    connect(vedi, &QPushButton::clicked, this, &statistiche::anteprima);
    connect(pdf, &QPushButton::clicked, this, &statistiche::stampa_pdf);
    connect(esci, &QPushButton::clicked, this, &QDialog::close);

    aggiorna();
}

void statistiche::aggiorna()
{
    dati = Statistiche::leggi(anno->currentData().toInt(), mese->currentData().toInt(),
                              importi->currentData().toBool());
    const Statistiche::Mese somma = Statistiche::periodo(dati);
    const QString quando = dati.mese ? nome_mese(dati.mese)+" "+QString::number(dati.anno)
                                     : QString::number(dati.anno);

    titoloVendite->setText(TestiStatistiche::tr("Vendite %1").arg(quando));
    titoloAcquisti->setText(TestiStatistiche::tr("Acquisti %1").arg(quando));
    vendite->setText(euro(somma.vendite));
    acquisti->setText(euro(somma.acquisti));
    differenza->setText(euro(somma.vendite - somma.acquisti));

    //Il confronto e' tra periodi uguali: per l'anno in corso fino al mese corrente
    const int ultimo = Statistiche::ultimo_mese(dati);
    QString stesso = QString::number(dati.anno-1);
    if(dati.mese)
        stesso = nome_mese(dati.mese)+" "+stesso;
    else if(ultimo < 12)
        stesso = TestiStatistiche::tr("gennaio-%1 %2").arg(nome_mese(ultimo).toLower()).arg(dati.anno-1);
    titoloConfronto->setText(TestiStatistiche::tr("Vendite rispetto a %1").arg(stesso));
    double finora = somma.vendite;
    if(!dati.mese){
        finora = 0;
        for(int m = 0; m < ultimo; ++m)
            finora += dati.mesi.at(m).vendite;
    }
    if(somma.venditePrecedenti > 0){
        const double variazione = (finora - somma.venditePrecedenti)*100/somma.venditePrecedenti;
        confronto->setText((variazione > 0 ? "+" : "")+numero(variazione, 1, 1)+"%");
        confronto->setToolTip(TestiStatistiche::tr("Allora: %1. Ora: %2.").arg(euro(somma.venditePrecedenti), euro(finora)));
    }
    else{
        confronto->setText(TestiStatistiche::tr("nessun dato"));
        confronto->setToolTip(QString());
    }

    grafico->imposta(dati);

    //I mesi restano nell'ordine del calendario, con il totale in fondo
    mensile->setRowCount(0);
    Statistiche::Mese anno_;
    auto riga = [this](const QString &nome, const Statistiche::Mese &m){
        const double variazione = m.venditePrecedenti > 0
                ? (m.vendite - m.venditePrecedenti)*100/m.venditePrecedenti : 0;
        return Tabelle::aggiungi(mensile, {new QTableWidgetItem(nome), importo(m.vendite),
            importo(m.venditePrecedenti),
            Tabelle::numero(m.venditePrecedenti > 0 && !qFuzzyIsNull(m.vendite)
                            ? (variazione > 0 ? "+" : "")+numero(variazione, 1, 1)+"%" : QString(), variazione),
            importo(m.acquisti), importo(m.vendite - m.acquisti)});
    };
    for(int m = 0; m < 12; ++m){
        riga(nome_mese(m+1), dati.mesi.at(m));
        anno_.vendite += dati.mesi.at(m).vendite;
        anno_.venditePrecedenti += dati.mesi.at(m).venditePrecedenti;
        anno_.acquisti += dati.mesi.at(m).acquisti;
    }
    const int totale = riga(TestiStatistiche::tr("Totale anno"), anno_);
    //La variazione tra un anno incompleto e uno intero trarrebbe in inganno
    if(ultimo < 12)
        mensile->item(totale, 3)->setText(QString());
    for(int c = 0; c < mensile->columnCount(); ++c){
        QFont grassetto = mensile->font();
        grassetto.setBold(true);
        mensile->item(totale, c)->setFont(grassetto);
    }

    //Riempiendo, l'ordinamento va sospeso; poi resta quello dal valore maggiore
    auto riempi = [](QTableWidget *tabella, int colonna, const std::function<void()> &righe){
        tabella->setSortingEnabled(false);
        tabella->setRowCount(0);
        righe();
        tabella->horizontalHeader()->setSortIndicator(colonna, Qt::DescendingOrder);
        tabella->setSortingEnabled(true);
    };
    riempi(clienti, 2, [this, somma](){
        for(const Statistiche::Voce &v : dati.clienti)
            Tabelle::aggiungi(clienti, {new Tabelle::Cella(v.nome), intero(v.documenti), importo(v.importo),
                                        quota(v.importo, somma.vendite)});
    });
    riempi(articoli, 3, [this](){
        for(const Statistiche::Voce &v : dati.articoli)
            Tabelle::aggiungi(articoli, {new Tabelle::Cella(v.codice), new Tabelle::Cella(v.nome),
                Tabelle::numero(numero(v.quantita), v.quantita), importo(v.importo),
                quota(v.importo, dati.righeVendute)});
    });

    documenti->setRowCount(0);
    for(const Statistiche::Trasformazioni &t : dati.documenti)
        Tabelle::aggiungi(documenti, {new QTableWidgetItem(t.nome), intero(t.totale.numero),
            importo(t.totale.valore), intero(t.conclusi.numero), importo(t.conclusi.valore),
            intero(t.inCorso.numero), importo(t.inCorso.valore), intero(t.aperti.numero),
            importo(t.aperti.valore), quota(t.conclusi.numero, t.totale.numero)});

    riempi(agenti, 3, [this](){
        for(const Provvigioni::Riepilogo &r : dati.agenti)
            Tabelle::aggiungi(agenti, {new Tabelle::Cella(r.agente), intero(r.documenti), importo(r.merce),
                importo(r.totale), importo(r.pagate), importo(r.daPagare)});
    });
}

void statistiche::stampa(QPrinter *printer)
{
    Stampe stampe;
    stampe.stampa_statistiche(printer, dati);
}

void statistiche::anteprima()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer, this);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(TestiStatistiche::tr("Anteprima di stampa"));
    preview.setWindowIcon(QIcon::fromTheme("anteprima"));
    connect(&preview, &QPrintPreviewDialog::paintRequested, this, &statistiche::stampa);
    preview.exec();
}

void statistiche::stampa_pdf()
{
    QString file = QFileDialog::getSaveFileName(this, TestiStatistiche::tr("Esporta PDF"),
            "statistiche_"+QString::number(dati.anno)+".pdf", TestiStatistiche::tr("Pdf Files(*.pdf);;Tutti i file(*.*)"));
    //Annullando non si stampa nulla: senza nome del file la stampa andrebbe su carta
    if(file.isEmpty())
        return;
    if(!file.endsWith(".pdf", Qt::CaseInsensitive))
        file += ".pdf";
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(file);
    stampa(&printer);
}
