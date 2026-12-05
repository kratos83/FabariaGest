/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo 
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          
**          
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
#include "riep_agent.h"
#include "databasesql.h"
#include "defines.h"
#include "documenti.h"
#include "print.h"
#include "queryexception.h"
#include "stampa_comune.h"
#include "tabelle.h"
#include "tipi_documento.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QLocale>
#include <QMessageBox>
#include <QPrintPreviewDialog>
#include <QPushButton>
#include <QSet>
#include <QTabWidget>
#include <QtPrintSupport/QPrinter>

#include <algorithm>
#include <functional>

using StampaComune::euro;
using StampaComune::percento;

namespace {

//Testi da tradurre, nel contesto "riep_agent"
struct TestiProvvigioni
{
    Q_DECLARE_TR_FUNCTIONS(riep_agent)
};

QString nome_mese(int mese)
{
    QString nome = Defines::localeDeiNomi().standaloneMonthName(mese);
    return nome.left(1).toUpper()+nome.mid(1);
}

QString documento(const Provvigioni::Voce &v)
{
    const QString tipo = v.conDocumento ? Tipi::nome(v.tipo) : TestiProvvigioni::tr("Fattura eliminata");
    return tipo+" "+TestiProvvigioni::tr("n. %1").arg(v.numero)+"/"+QString::number(v.anno);
}

//Anteprima delle provvigioni da ricalcolare: cambiano solo quelle selezionate
class Ricalcolo : public QDialog
{
public:
    Ricalcolo(const QList<Provvigioni::Differenza> &differenze, QWidget *parent) :
        QDialog(parent),
        differenze(differenze)
    {
        setWindowTitle(TestiProvvigioni::tr("Ricalcola provvigioni"));
        resize(1150, 500);

        QLabel *avviso = new QLabel(TestiProvvigioni::tr(
            "Sono elencate le provvigioni da pagare con un importo diverso da quello calcolato sulla merce "
            "senza IVA e senza spese di trasporto e incasso. Cambiano solo quelle che selezioni; "
            "quelle pagate non vengono toccate."), this);
        avviso->setWordWrap(true);

        tabella = Tabelle::crea({TestiProvvigioni::tr("Agente"), TestiProvvigioni::tr("Documento"), TestiProvvigioni::tr("Cliente"), TestiProvvigioni::tr("Merce senza IVA"),
                                 TestiProvvigioni::tr("%"), TestiProvvigioni::tr("Importo registrato"), TestiProvvigioni::tr("Importo ricalcolato")}, 2, this);
        tabella->setSelectionMode(QAbstractItemView::NoSelection);
        for(const Provvigioni::Differenza &d : differenze){
            const Provvigioni::Voce &v = d.voce;
            QTableWidgetItem *prima = new QTableWidgetItem(v.agente);
            prima->setCheckState(Qt::Unchecked);
            Tabelle::aggiungi(tabella, {prima, new QTableWidgetItem(documento(v)), new QTableWidgetItem(v.cliente),
                Tabelle::numero(euro(v.merce), v.merce), Tabelle::numero(percento(v.percentuale), v.percentuale),
                Tabelle::numero(euro(v.importo), v.importo), Tabelle::numero(euro(d.nuovo), d.nuovo)});
        }

        QPushButton *tutte = new QPushButton(TestiProvvigioni::tr("Seleziona tutte"), this);
        QDialogButtonBox *pulsanti = new QDialogButtonBox(this);
        QPushButton *esegui = pulsanti->addButton(TestiProvvigioni::tr("Ricalcola selezionate"), QDialogButtonBox::AcceptRole);
        pulsanti->addButton(TestiProvvigioni::tr("Annulla"), QDialogButtonBox::RejectRole);
        esegui->setEnabled(false);

        QHBoxLayout *sotto = new QHBoxLayout;
        sotto->addWidget(tutte);
        sotto->addStretch();
        sotto->addWidget(pulsanti);

        QVBoxLayout *disposizione = new QVBoxLayout(this);
        disposizione->addWidget(avviso);
        disposizione->addWidget(tabella);
        disposizione->addLayout(sotto);

        connect(tutte, &QPushButton::clicked, this, [this](){
            for(int i = 0; i < tabella->rowCount(); ++i)
                tabella->item(i, 0)->setCheckState(Qt::Checked);
        });
        connect(tabella, &QTableWidget::itemChanged, this, [this, esegui](){
            esegui->setEnabled(!scelte().isEmpty());
        });
        connect(pulsanti, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(pulsanti, &QDialogButtonBox::rejected, this, &QDialog::reject);
    }

    QList<Provvigioni::Differenza> scelte() const
    {
        QList<Provvigioni::Differenza> elenco;
        for(int i = 0; i < tabella->rowCount(); ++i)
            if(tabella->item(i, 0)->checkState() == Qt::Checked)
                elenco << differenze.at(i);
        return elenco;
    }

private:
    const QList<Provvigioni::Differenza> differenze;
    QTableWidget *tabella;
};

}

riep_agent::riep_agent(QWidget *parent) :
    QDialog(parent)
{
    setObjectName("riep_agent");
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(TestiProvvigioni::tr("Situazione agenti"));
    resize(1100, 700);

    QLabel *titolo = new QLabel(TestiProvvigioni::tr("Situazione agenti"), this);
    QFont carattere = titolo->font();
    carattere.setPointSize(14);
    carattere.setBold(true);
    titolo->setFont(carattere);

    agente = new QComboBox(this);
    agente->setObjectName("agente");
    anno = new QComboBox(this);
    anno->setObjectName("anno");
    mese = new QComboBox(this);
    mese->setObjectName("mese");
    stato = new QComboBox(this);
    stato->setObjectName("stato");

    QHBoxLayout *filtri = new QHBoxLayout;
    filtri->addWidget(titolo);
    filtri->addStretch();
    const QList<QPair<QString,QComboBox*> > campi{{TestiProvvigioni::tr("Agente"), agente}, {TestiProvvigioni::tr("Anno"), anno},
                                                  {TestiProvvigioni::tr("Mese"), mese}, {TestiProvvigioni::tr("Stato"), stato}};
    for(const QPair<QString,QComboBox*> &campo : campi){
        filtri->addWidget(new QLabel(campo.first, this));
        campo.second->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        filtri->addWidget(campo.second);
    }

    QHBoxLayout *riquadri = new QHBoxLayout;
    totale = Tabelle::riquadro(riquadri, TestiProvvigioni::tr("Provvigioni"));
    daPagare = Tabelle::riquadro(riquadri, TestiProvvigioni::tr("Da pagare"));
    pagate = Tabelle::riquadro(riquadri, TestiProvvigioni::tr("Pagate"));
    scelte = Tabelle::riquadro(riquadri, TestiProvvigioni::tr("Selezionate"));

    schede = new QTabWidget(this);
    elenco = Tabelle::crea({TestiProvvigioni::tr("Agente"), TestiProvvigioni::tr("Documento"), TestiProvvigioni::tr("Data"), TestiProvvigioni::tr("Cliente"), TestiProvvigioni::tr("Merce senza IVA"),
                            TestiProvvigioni::tr("%"), TestiProvvigioni::tr("Provvigione"), TestiProvvigioni::tr("Stato")}, 3, schede);
    elenco->setObjectName("elenco");
    perAgente = Tabelle::crea({TestiProvvigioni::tr("Agente"), TestiProvvigioni::tr("Documenti"), TestiProvvigioni::tr("Merce senza IVA"), TestiProvvigioni::tr("Provvigioni"),
                               TestiProvvigioni::tr("Pagate"), TestiProvvigioni::tr("Da pagare")}, 0, schede);
    perAgente->setObjectName("perAgente");
    perAgente->setSelectionMode(QAbstractItemView::SingleSelection);
    perAgente->setToolTip(TestiProvvigioni::tr("Doppio clic per vedere i documenti dell'agente"));
    elenco->horizontalHeader()->setSortIndicator(2, Qt::DescendingOrder);
    perAgente->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    schede->addTab(elenco, TestiProvvigioni::tr("Documenti"));
    schede->addTab(perAgente, TestiProvvigioni::tr("Per agente"));

    auto pulsante = [this](const QString &testo, const char *icona, const QString &scorciatoia){
        QPushButton *p = new QPushButton(QIcon::fromTheme(icona), testo, this);
        p->setAutoDefault(false);
        if(!scorciatoia.isEmpty())
            p->setShortcut(QKeySequence(scorciatoia));
        return p;
    };
    segnaPagate = pulsante(TestiProvvigioni::tr("Segna pagate"), "pagato", QString());
    segnaPagate->setObjectName("segnaPagate");
    segnaDaPagare = pulsante(TestiProvvigioni::tr("Segna da pagare"), "nonpagato", QString());
    segnaDaPagare->setObjectName("segnaDaPagare");
    QPushButton *ricalcoli = pulsante(TestiProvvigioni::tr("Ricalcola..."), "aggiorna", QString());
    ricalcoli->setObjectName("ricalcola");
    ricalcoli->setToolTip(TestiProvvigioni::tr("Ricalcola le provvigioni da pagare, con anteprima"));
    soloSelezionate = new QCheckBox(TestiProvvigioni::tr("Solo selezionate"), this);
    soloSelezionate->setObjectName("soloSelezionate");
    soloSelezionate->setToolTip(TestiProvvigioni::tr("Anteprima e PDF con le sole righe selezionate"));
    QPushButton *vedi = pulsante(TestiProvvigioni::tr("Anteprima"), "stampa", "Ctrl+P");
    vedi->setObjectName("anteprima");
    QPushButton *pdf = pulsante(TestiProvvigioni::tr("Esporta PDF"), "pdf", "Ctrl+D");
    pdf->setObjectName("pdf");
    QPushButton *esci = pulsante(TestiProvvigioni::tr("Chiudi"), "esci", "Ctrl+E");

    QHBoxLayout *pulsanti = new QHBoxLayout;
    pulsanti->addWidget(segnaPagate);
    pulsanti->addWidget(segnaDaPagare);
    pulsanti->addWidget(ricalcoli);
    pulsanti->addStretch();
    pulsanti->addWidget(soloSelezionate);
    pulsanti->addWidget(vedi);
    pulsanti->addWidget(pdf);
    pulsanti->addWidget(esci);

    QVBoxLayout *disposizione = new QVBoxLayout(this);
    disposizione->addLayout(filtri);
    disposizione->addLayout(riquadri);
    disposizione->addWidget(schede, 1);
    disposizione->addLayout(pulsanti);

    riempi_filtri();

    for(QComboBox *casella : {agente, anno, mese, stato})
        connect(casella, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &riep_agent::lista);
    connect(elenco, &QTableWidget::itemSelectionChanged, this, &riep_agent::aggiorna_selezione);
    connect(perAgente, &QTableWidget::cellDoubleClicked, this, &riep_agent::scegli_agente);
    connect(segnaPagate, &QPushButton::clicked, this, &riep_agent::salda_conto);
    connect(segnaDaPagare, &QPushButton::clicked, this, &riep_agent::non_paga_conto);
    connect(ricalcoli, &QPushButton::clicked, this, &riep_agent::ricalcola);
    connect(vedi, &QPushButton::clicked, this, &riep_agent::anteprima);
    connect(pdf, &QPushButton::clicked, this, &riep_agent::stampa_pdf);
    connect(esci, &QPushButton::clicked, this, &QDialog::close);

    lista();
}

void riep_agent::riempi_filtri()
{
    agente->addItem(TestiProvvigioni::tr("Tutti gli agenti"), QString());
    for(const QString &nome : Provvigioni::agenti())
        agente->addItem(nome, nome);

    const int esercizio = Documenti::esercizio();
    QList<int> anni = Provvigioni::anni();
    if(!anni.contains(esercizio))
        anni << esercizio;
    std::sort(anni.begin(), anni.end(), std::greater<int>());
    anno->addItem(TestiProvvigioni::tr("Tutti gli anni"), 0);
    for(int a : anni)
        anno->addItem(QString::number(a), a);
    anno->setCurrentIndex(anno->findData(esercizio));

    mese->addItem(TestiProvvigioni::tr("Tutti i mesi"), 0);
    for(int m = 1; m <= 12; ++m)
        mese->addItem(nome_mese(m), m);

    stato->addItem(TestiProvvigioni::tr("Tutte"), Provvigioni::Tutte);
    stato->addItem(TestiProvvigioni::tr("Da pagare"), Provvigioni::DaPagare);
    stato->addItem(TestiProvvigioni::tr("Pagate"), Provvigioni::Pagate);
}

Provvigioni::Filtro riep_agent::filtro() const
{
    Provvigioni::Filtro f;
    f.agente = agente->currentData().toString();
    f.anno = anno->currentData().toInt();
    f.mese = mese->currentData().toInt();
    f.stato = static_cast<Provvigioni::Stato>(stato->currentData().toInt());
    return f;
}

void riep_agent::lista()
{
    voci = Provvigioni::elenco(filtro());

    elenco->setSortingEnabled(false);
    elenco->setRowCount(0);
    for(int i = 0; i < voci.size(); ++i){
        const Provvigioni::Voce &v = voci.at(i);
        Tabelle::Cella *prima = new Tabelle::Cella(v.agente);
        //La posizione nell'elenco letto resta con la riga anche dopo un riordino
        prima->setData(Qt::UserRole+1, i);
        Tabelle::aggiungi(elenco, {prima,
            new Tabelle::Cella(documento(v), v.anno*1000000.0+v.numero),
            new Tabelle::Cella(v.data.toString("dd/MM/yyyy"), v.data.toJulianDay()),
            new Tabelle::Cella(v.cliente),
            Tabelle::numero(v.conDocumento ? euro(v.merce) : QString(), v.merce),
            Tabelle::numero(percento(v.percentuale), v.percentuale),
            Tabelle::numero(euro(v.importo), v.importo),
            new Tabelle::Cella(v.pagata ? TestiProvvigioni::tr("Pagata") : TestiProvvigioni::tr("Da pagare"))});
    }
    elenco->setSortingEnabled(true);

    perAgente->setSortingEnabled(false);
    perAgente->setRowCount(0);
    for(const Provvigioni::Riepilogo &r : Provvigioni::per_agente(voci))
        Tabelle::aggiungi(perAgente, {new Tabelle::Cella(r.agente),
            Tabelle::numero(QString::number(r.documenti), r.documenti), Tabelle::numero(euro(r.merce), r.merce),
            Tabelle::numero(euro(r.totale), r.totale), Tabelle::numero(euro(r.pagate), r.pagate),
            Tabelle::numero(euro(r.daPagare), r.daPagare)});
    perAgente->setSortingEnabled(true);

    const Provvigioni::Riepilogo somme = Provvigioni::totali(voci);
    totale->setText(euro(somme.totale));
    daPagare->setText(euro(somme.daPagare));
    pagate->setText(euro(somme.pagate));
    aggiorna_selezione();
}

QList<Provvigioni::Voce> riep_agent::selezionate() const
{
    QList<Provvigioni::Voce> scelte;
    for(int riga = 0; riga < elenco->rowCount(); ++riga)
        if(elenco->selectionModel()->isRowSelected(riga, QModelIndex()))
            scelte << voci.at(elenco->item(riga, 0)->data(Qt::UserRole+1).toInt());
    return scelte;
}

void riep_agent::aggiorna_selezione()
{
    const QList<Provvigioni::Voce> elencate = selezionate();
    scelte->setText(euro(Provvigioni::totali(elencate).totale)
                    +(elencate.isEmpty() ? QString() : "  ("+QString::number(elencate.size())+")"));
    bool daSaldare = false, saldate = false;
    for(const Provvigioni::Voce &v : elencate)
        (v.pagata ? saldate : daSaldare) = true;
    segnaPagate->setEnabled(daSaldare);
    segnaDaPagare->setEnabled(saldate);
}

void riep_agent::scegli_agente(int riga)
{
    const int voce = agente->findData(perAgente->item(riga, 0)->text());
    if(voce >= 0)
        agente->setCurrentIndex(voce);
    schede->setCurrentWidget(elenco);
}

void riep_agent::salda_conto()
{
    segna(true);
}

void riep_agent::non_paga_conto()
{
    segna(false);
}

void riep_agent::segna(bool pagare)
{
    QList<Provvigioni::Voce> cambiano;
    for(const Provvigioni::Voce &v : selezionate())
        if(v.pagata != pagare)
            cambiano << v;
    if(cambiano.isEmpty())
        return;

    const QString domanda = (pagare ? TestiProvvigioni::tr("Segnare come pagate %1 provvigioni, per un totale di %2?")
                                    : TestiProvvigioni::tr("Riportare da pagare %1 provvigioni, per un totale di %2?"))
            .arg(cambiano.size()).arg(euro(Provvigioni::totali(cambiano).totale));
    if(QMessageBox::question(this, "FabariaGest", domanda, QMessageBox::Yes | QMessageBox::No,
                             QMessageBox::No) != QMessageBox::Yes)
        return;

    QList<int> id;
    for(const Provvigioni::Voce &v : cambiano)
        id << v.id;
    try{
        Provvigioni::segna(id, pagare);
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
    }
    lista();
}

void riep_agent::ricalcola()
{
    const QList<Provvigioni::Differenza> differenze = Provvigioni::da_ricalcolare();
    if(differenze.isEmpty()){
        QMessageBox::information(this, "FabariaGest",
                                 TestiProvvigioni::tr("Tutte le provvigioni da pagare hanno l'importo corretto."));
        return;
    }
    Ricalcolo finestra(differenze, this);
    if(finestra.exec() != QDialog::Accepted)
        return;
    try{
        Provvigioni::ricalcola(finestra.scelte());
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
    }
    lista();
}

QList<Provvigioni::Voce> riep_agent::da_stampare()
{
    const QList<Provvigioni::Voce> scelte = soloSelezionate->isChecked() ? selezionate() : voci;
    if(scelte.isEmpty())
        QMessageBox::warning(this, "FabariaGest", soloSelezionate->isChecked()
                             ? TestiProvvigioni::tr("Seleziona le righe da stampare.") : TestiProvvigioni::tr("Non ci sono provvigioni da stampare."));
    return scelte;
}

QString riep_agent::periodo() const
{
    const Provvigioni::Filtro f = filtro();
    QString testo = f.anno ? QString::number(f.anno) : TestiProvvigioni::tr("Tutti gli anni");
    if(f.mese)
        testo = nome_mese(f.mese)+" - "+testo;
    if(f.stato != Provvigioni::Tutte)
        testo += " ("+stato->currentText().toLower()+")";
    return testo;
}

void riep_agent::stampa(QPrinter *printer, const QList<Provvigioni::Voce> &daStampare)
{
    Stampe stampe;
    stampe.stampa_riep_agenti(printer, daStampare, periodo());
}

void riep_agent::anteprima()
{
    const QList<Provvigioni::Voce> scelte = da_stampare();
    if(scelte.isEmpty())
        return;
    QPrinter printer(QPrinter::HighResolution);
    printer.setPageOrientation(QPageLayout::Landscape);
    QPrintPreviewDialog preview(&printer, this);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(TestiProvvigioni::tr("Anteprima di stampa"));
    preview.setWindowIcon(QIcon::fromTheme("anteprima"));
    connect(&preview, &QPrintPreviewDialog::paintRequested, this,
            [this, scelte](QPrinter *p){ stampa(p, scelte); });
    preview.exec();
}

void riep_agent::stampa_pdf()
{
    const QList<Provvigioni::Voce> scelte = da_stampare();
    if(scelte.isEmpty())
        return;
    QString file = QFileDialog::getSaveFileName(this, TestiProvvigioni::tr("Esporta PDF"), "situazione_agenti.pdf",
                                                TestiProvvigioni::tr("Pdf Files(*.pdf);;Tutti i file(*.*)"));
    //Annullando non si stampa nulla: senza nome del file la stampa andrebbe su carta
    if(file.isEmpty())
        return;
    if(!file.endsWith(".pdf", Qt::CaseInsensitive))
        file += ".pdf";
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(file);
    stampa(&printer, scelte);
}
