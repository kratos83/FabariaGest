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
#include "fattura_elettronica.h"
#include "databasesql.h"
#include "defines.h"
#include "queryexception.h"
#include "righe_documento.h"
#include "settingsmanager.h"
#include "tipi_documento.h"

#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <cmath>

using namespace Defines;

namespace {

//Colonne delle tabelle
enum { RigaDescrizione, RigaQuantita, RigaPrezzo, RigaSconto, RigaImporto, RigaIva, RigaNatura };
enum { RifTipo, RifNumero, RifData, RifVoce, RifCommessa, RifCup, RifCig };
enum { DdtNumero, DdtData };
enum { RataModalita, RataScadenza, RataImporto };
enum { AllNome, AllDescrizione, AllFile };

const char *const FormatoData = "dd/MM/yyyy";

void riempi(QComboBox *casella, const QList<FatturaPA::Voce> &voci)
{
    casella->clear();
    for(const FatturaPA::Voce &v : voci)
        casella->addItem(v.codice+" - "+v.descrizione, v.codice);
}

void scegli(QComboBox *casella, const QString &codice)
{
    casella->setCurrentIndex(qMax(0, casella->findData(codice)));
}

QString scelto(const QComboBox *casella)
{
    return casella->currentData().toString();
}

QString importo(double valore)
{
    return QString::number(valore, 'f', 2);
}

//Fino a cinque decimali, senza zeri inutili
QString decimale(double valore)
{
    QString testo = QString::number(valore, 'f', 5);
    while(testo.endsWith('0'))
        testo.chop(1);
    if(testo.endsWith('.'))
        testo.chop(1);
    return testo;
}

QTableWidgetItem *cella(QTableWidget *tabella, int riga, int colonna, const QString &testo, bool modificabile = true)
{
    QTableWidgetItem *voce = new QTableWidgetItem(testo);
    if(!modificabile)
        voce->setFlags(voce->flags() & ~Qt::ItemIsEditable);
    voce->setToolTip(testo);
    tabella->setItem(riga, colonna, voce);
    return voce;
}

QString testo(const QTableWidget *tabella, int riga, int colonna)
{
    const QTableWidgetItem *voce = tabella->item(riga, colonna);
    return voce ? voce->text().trimmed() : QString();
}

QComboBox *casella(const QTableWidget *tabella, int riga, int colonna)
{
    return qobject_cast<QComboBox*>(tabella->cellWidget(riga, colonna));
}

QDate data(const QString &testo)
{
    return RigheDocumento::leggiData(testo);
}

void larghezze(QTableWidget *tabella, int larga)
{
    tabella->verticalHeader()->setVisible(false);
    tabella->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    tabella->horizontalHeader()->setSectionResizeMode(larga, QHeaderView::Stretch);
}

void elenca(QWidget *parent, QMessageBox::Icon icona, const QString &titolo, const QStringList &voci)
{
    QMessageBox box(parent);
    box.setWindowTitle("FabariaGest");
    box.setIcon(icona);
    box.setText(titolo);
    box.setInformativeText(QStringList(voci.mid(0, 15)).join("\n\n"));
    if(voci.size() > 15)
        box.setDetailedText(voci.join("\n"));
    box.exec();
}

}

fattura_elettronica::fattura_elettronica(QWidget *parent, int numero, int anno) :
    QDialog(parent),
    dati(FatturaPA::carica(numero, anno))
{
    setupUi(this);

    formato->addItem(tr("Privato: azienda, professionista o consumatore"), FatturaPA::Privati);
    formato->addItem(tr("Pubblica amministrazione"), FatturaPA::PubblicaAmministrazione);
    riempi(tipo_documento, FatturaPA::tipiDocumento());
    riempi(esigibilita, FatturaPA::esigibilitaIva());
    riempi(rit_tipo, FatturaPA::tipiRitenuta());
    riempi(rit_causale, FatturaPA::causaliRitenuta());
    riempi(cassa_tipo, FatturaPA::tipiCassa());
    riempi(cassa_natura, FatturaPA::nature());
    cassa_natura->insertItem(0, tr("(con IVA a zero scegliere)"), QString());
    riempi(regime, FatturaPA::regimiFiscali());
    riempi(condizioni, FatturaPA::condizioniPagamento());
    condizioni->insertItem(0, tr("Secondo il numero di rate"), QString());
    socio_unico->addItem(tr("Non indicato"), QString());
    socio_unico->addItem(tr("Socio unico"), "SU");
    socio_unico->addItem(tr("Più soci"), "SM");
    liquidazione->addItem(tr("Non in liquidazione"), "LN");
    liquidazione->addItem(tr("In liquidazione"), "LS");
    data_documento->setCalendarPopup(true);
    causale->setMaximumHeight(90);

    larghezze(tabella_righe, RigaDescrizione);
    larghezze(tabella_riferimenti, RifCommessa);
    larghezze(tabella_ddt, DdtNumero);
    larghezze(tabella_rate, RataModalita);
    larghezze(tabella_allegati, AllFile);
    larghezze(tabella_norme, 1);
    posto_norme->setMaximumHeight(140);

    mostra();

    connect(chiudi, &QPushButton::clicked, this, &QDialog::close);
    connect(controlla, &QPushButton::clicked, this, &fattura_elettronica::mostra_controlli);
    connect(crea, &QPushButton::clicked, this, &fattura_elettronica::crea_file);
    connect(salva, &QPushButton::clicked, this, &fattura_elettronica::salva_dati);
    salva->setShortcut(qApp->translate("fattura_elettronica","Ctrl+S"));
    crea->setShortcut(qApp->translate("fattura_elettronica","Ctrl+F"));

    connect(formato, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](){
        scegli(esigibilita, scelto(formato) == FatturaPA::PubblicaAmministrazione ? "S" : "I");
        applica_formato();
        aggiorna();
    });
    connect(cli_nazione, &QLineEdit::textEdited, this, &fattura_elettronica::nazione_cambiata);
    for(QGroupBox *gruppo : {gruppo_ritenuta, gruppo_cassa, gruppo_bollo})
        connect(gruppo, &QGroupBox::toggled, this, &fattura_elettronica::aggiorna);
    for(QDoubleSpinBox *numerico : {rit_aliquota, cassa_aliquota, cassa_iva, bollo_importo})
        connect(numerico, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                &fattura_elettronica::aggiorna);
    for(QComboBox *scelta : {esigibilita, cassa_natura})
        connect(scelta, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &fattura_elettronica::aggiorna);
    for(QCheckBox *spunta : {cassa_ritenuta, bollo_addebito})
        connect(spunta, &QCheckBox::toggled, this, &fattura_elettronica::aggiorna);
    //Un importo scritto a mano resta com'e'
    connect(tabella_rate, &QTableWidget::cellChanged, this, [this](int, int colonna){
        if(pronta && colonna == RataImporto){
            rateAutomatiche = false;
            aggiorna();
        }
    });

    connect(aggiungi_riferimento_b, &QPushButton::clicked, this, &fattura_elettronica::aggiungi_riferimento);
    connect(togli_riferimento, &QPushButton::clicked, this, [this](){ togli_riga(tabella_riferimenti); });
    connect(aggiungi_ddt_b, &QPushButton::clicked, this, &fattura_elettronica::aggiungi_ddt);
    connect(togli_ddt, &QPushButton::clicked, this, [this](){ togli_riga(tabella_ddt); });
    connect(aggiungi_rata_b, &QPushButton::clicked, this, &fattura_elettronica::aggiungi_rata);
    connect(togli_rata, &QPushButton::clicked, this, [this](){ togli_riga(tabella_rate); aggiorna(); });
    connect(ripartisci, &QPushButton::clicked, this, [this](){
        rateAutomatiche = true;
        aggiorna();
    });
    connect(aggiungi_allegato, &QPushButton::clicked, this, &fattura_elettronica::aggiungi_allegati);
    connect(togli_allegato, &QPushButton::clicked, this, [this](){ togli_riga(tabella_allegati); });

    pronta = true;
    aggiorna();
}

//-------------------------------------------------------------------------
// Dalla fattura alla finestra
//-------------------------------------------------------------------------

void fattura_elettronica::mostra()
{
    using namespace FatturaPA;
    const Fattura &f = dati.fattura;
    const Documento &d = f.documento;

    sottotitolo->setText(tr("%1 n. %2 del %3").arg(Tipi::nome(dati.origine.tipo)).arg(dati.origine.numero)
                         .arg(d.data.toString(FormatoData)));
    QStringList avvisi = dati.note;
    if(!dati.inviiPrecedenti.isEmpty())
        avvisi << tr("File già creati per questa fattura: %1").arg(dati.inviiPrecedenti.mid(0, 3).join(", "));
    note->setText(avvisi.join("\n"));
    note->setVisible(!avvisi.isEmpty());

    const Trasmissione &t = f.trasmissione;
    scegli(formato, t.formato);
    codice_destinatario->setText(t.codiceDestinatario);
    pec->setText(t.pec);
    tras_paese->setText(t.paese);
    tras_codice->setText(t.codice);
    progressivo->setText(t.progressivo);

    const Soggetto &c = f.cliente.soggetto;
    cli_denominazione->setText(c.denominazione);
    cli_nome->setText(c.nome);
    cli_cognome->setText(c.cognome);
    cli_paese->setText(c.paese);
    cli_piva->setText(c.partitaIva);
    cli_cf->setText(c.codiceFiscale);
    const Sede &s = f.cliente.sede;
    cli_indirizzo->setText(s.indirizzo);
    cli_civico->setText(s.civico);
    cli_cap->setText(s.cap);
    cli_comune->setText(s.comune);
    cli_provincia->setText(s.provincia);
    cli_nazione->setText(s.nazione);

    const Cedente &a = f.cedente;
    az_denominazione->setText(a.soggetto.denominazione);
    az_nome->setText(a.soggetto.nome);
    az_cognome->setText(a.soggetto.cognome);
    az_piva->setText(a.soggetto.partitaIva);
    az_cf->setText(a.soggetto.codiceFiscale);
    scegli(regime, a.regime);
    az_indirizzo->setText(a.sede.indirizzo);
    az_cap->setText(a.sede.cap);
    az_comune->setText(a.sede.comune);
    az_provincia->setText(a.sede.provincia);
    az_telefono->setText(a.telefono);
    az_email->setText(a.email);
    rea_ufficio->setText(a.reaUfficio);
    rea_numero->setText(a.reaNumero);
    capitale->setValue(a.capitaleSociale);
    scegli(socio_unico, a.socioUnico);
    scegli(liquidazione, a.liquidazione);

    scegli(tipo_documento, d.tipo);
    numero_documento->setText(d.numero);
    data_documento->setDate(d.data);
    scegli(esigibilita, d.esigibilita);
    causale->setPlainText(d.causale);
    gruppo_ritenuta->setChecked(d.ritenuta.presente);
    scegli(rit_tipo, d.ritenuta.tipo);
    rit_aliquota->setValue(d.ritenuta.aliquota);
    scegli(rit_causale, d.ritenuta.causale);
    gruppo_cassa->setChecked(d.cassa.presente);
    scegli(cassa_tipo, d.cassa.tipo);
    cassa_aliquota->setValue(d.cassa.aliquota);
    cassa_iva->setValue(d.cassa.aliquotaIva);
    scegli(cassa_natura, d.cassa.natura);
    cassa_ritenuta->setChecked(d.cassa.ritenuta);
    gruppo_bollo->setChecked(d.bollo);
    bollo_importo->setValue(d.importoBollo);
    bollo_addebito->setChecked(scelteSalvate(dati.origine).addebitaBollo);

    for(const Riga &r : f.righe){
        const int riga = tabella_righe->rowCount();
        tabella_righe->insertRow(riga);
        cella(tabella_righe, riga, RigaDescrizione, r.descrizione, false);
        cella(tabella_righe, riga, RigaQuantita, r.quantita == 0 ? QString() : decimale(r.quantita), false);
        cella(tabella_righe, riga, RigaPrezzo, decimale(r.prezzoUnitario), false);
        cella(tabella_righe, riga, RigaSconto, r.sconto == 0 ? QString() : decimale(r.sconto), false);
        cella(tabella_righe, riga, RigaImporto, importo(r.totale), false);
        cella(tabella_righe, riga, RigaIva, decimale(r.iva), false);
        if(qFuzzyIsNull(r.iva)){
            QComboBox *natura = new QComboBox(tabella_righe);
            riempi(natura, nature());
            natura->insertItem(0, tr("(scegliere)"), QString());
            scegli(natura, r.natura);
            connect(natura, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &fattura_elettronica::aggiorna);
            tabella_righe->setCellWidget(riga, RigaNatura, natura);
        }
        else
            cella(tabella_righe, riga, RigaNatura, QString(), false);
    }
    norme = f.riferimentiNormativi;

    for(const Riferimento &r : d.riferimenti)
        mostra_riferimento(r);
    for(const Ddt &ddt : d.ddt)
        mostra_ddt(ddt);
    const Trasporto &trasporto = d.trasporto;
    gruppo_trasporto->setChecked(trasporto.presente);
    tr_mezzo->setText(trasporto.mezzo);
    tr_causale->setText(trasporto.causale);
    tr_aspetto->setText(trasporto.aspetto);
    tr_colli->setValue(trasporto.colli);
    tr_peso_lordo->setValue(trasporto.pesoLordo);
    tr_peso_netto->setValue(trasporto.pesoNetto);
    tr_inizio->setText(trasporto.inizio.toString(FormatoData));

    const Pagamento &p = f.pagamento;
    gruppo_pagamento->setChecked(p.presente);
    scegli(condizioni, p.condizioni);
    beneficiario->setText(p.beneficiario);
    istituto->setText(p.istituto);
    iban->setText(p.iban);
    double somma = 0;
    for(const Rata &r : p.rate){
        mostra_rata(r);
        somma += r.importo;
    }
    //Se le rate coprono l'intera fattura seguono ritenuta e scissione dei pagamenti
    Fattura semplice = f;
    semplice.documento = Documento();
    for(Riga &r : semplice.righe)
        r.ritenuta = false;
    rateAutomatiche = std::fabs(somma - totali(semplice).documento) < 0.011
            || std::fabs(somma - totali(f).daPagare) < 0.011;

    for(const Allegato &allegato : f.allegati)
        mostra_allegato(allegato);

    applica_formato();
}

void fattura_elettronica::mostra_riferimento(const FatturaPA::Riferimento &r)
{
    const int riga = tabella_riferimenti->rowCount();
    tabella_riferimenti->insertRow(riga);
    QComboBox *tipo = new QComboBox(tabella_riferimenti);
    tipo->addItems(QStringList() << tr("Ordine di acquisto") << tr("Contratto") << tr("Convenzione")
                                 << tr("Ricezione") << tr("Fattura collegata"));
    tipo->setCurrentIndex(r.tipo);
    tabella_riferimenti->setCellWidget(riga, RifTipo, tipo);
    cella(tabella_riferimenti, riga, RifNumero, r.documento);
    cella(tabella_riferimenti, riga, RifData, r.data.toString(FormatoData));
    cella(tabella_riferimenti, riga, RifVoce, r.numItem);
    cella(tabella_riferimenti, riga, RifCommessa, r.commessa);
    cella(tabella_riferimenti, riga, RifCup, r.cup);
    cella(tabella_riferimenti, riga, RifCig, r.cig);
}

void fattura_elettronica::mostra_ddt(const FatturaPA::Ddt &ddt)
{
    const int riga = tabella_ddt->rowCount();
    tabella_ddt->insertRow(riga);
    cella(tabella_ddt, riga, DdtNumero, ddt.numero);
    cella(tabella_ddt, riga, DdtData, ddt.data.toString(FormatoData));
}

void fattura_elettronica::mostra_rata(const FatturaPA::Rata &r)
{
    const QSignalBlocker blocco(tabella_rate);
    const int riga = tabella_rate->rowCount();
    tabella_rate->insertRow(riga);
    QComboBox *modalita = new QComboBox(tabella_rate);
    riempi(modalita, FatturaPA::modalitaPagamento());
    scegli(modalita, r.modalita);
    tabella_rate->setCellWidget(riga, RataModalita, modalita);
    cella(tabella_rate, riga, RataScadenza, r.scadenza.toString(FormatoData));
    cella(tabella_rate, riga, RataImporto, importo(r.importo));
}

void fattura_elettronica::mostra_allegato(const FatturaPA::Allegato &a)
{
    const int riga = tabella_allegati->rowCount();
    tabella_allegati->insertRow(riga);
    cella(tabella_allegati, riga, AllNome, a.nome);
    cella(tabella_allegati, riga, AllDescrizione, a.descrizione);
    cella(tabella_allegati, riga, AllFile, a.percorso, false);
}

//Una riga della tabella delle norme per ogni natura presente nella fattura
void fattura_elettronica::mostra_norme(const FatturaPA::Fattura &f)
{
    QStringList presenti;
    for(const FatturaPA::Riepilogo &r : FatturaPA::totali(f).riepilogo)
        if(!r.natura.isEmpty() && !presenti.contains(r.natura))
            presenti << r.natura;
    QStringList mostrate;
    for(int i = 0; i < tabella_norme->rowCount(); ++i)
        mostrate << testo(tabella_norme, i, 0);
    if(presenti == mostrate)
        return;
    for(int i = 0; i < tabella_norme->rowCount(); ++i)
        norme[testo(tabella_norme, i, 0)] = testo(tabella_norme, i, 1);
    tabella_norme->setRowCount(presenti.size());
    for(int i = 0; i < presenti.size(); ++i){
        cella(tabella_norme, i, 0, presenti.at(i), false);
        cella(tabella_norme, i, 1, norme.value(presenti.at(i)));
    }
}

//-------------------------------------------------------------------------
// Dalla finestra alla fattura
//-------------------------------------------------------------------------

FatturaPA::Fattura fattura_elettronica::raccogli() const
{
    using namespace FatturaPA;
    Fattura f = dati.fattura;
    auto scritto = [](const QLineEdit *campo){ return campo->text().trimmed(); };
    auto maiuscolo = [](const QLineEdit *campo){ return campo->text().trimmed().toUpper(); };

    Trasmissione &t = f.trasmissione;
    t.formato = scelto(formato);
    t.codiceDestinatario = maiuscolo(codice_destinatario);
    t.pec = t.formato == Privati ? scritto(pec) : QString();
    t.paese = maiuscolo(tras_paese);
    t.codice = maiuscolo(tras_codice);
    t.progressivo = scritto(progressivo);
    t.telefono = scritto(az_telefono);
    t.email = scritto(az_email);

    Cedente &a = f.cedente;
    a.soggetto.denominazione = scritto(az_denominazione);
    a.soggetto.nome = scritto(az_nome);
    a.soggetto.cognome = scritto(az_cognome);
    a.soggetto.partitaIva = maiuscolo(az_piva);
    a.soggetto.codiceFiscale = maiuscolo(az_cf);
    a.regime = scelto(regime);
    a.sede.indirizzo = scritto(az_indirizzo);
    a.sede.cap = scritto(az_cap);
    a.sede.comune = scritto(az_comune);
    a.sede.provincia = maiuscolo(az_provincia);
    a.telefono = scritto(az_telefono);
    a.email = scritto(az_email);
    a.reaUfficio = maiuscolo(rea_ufficio);
    a.reaNumero = scritto(rea_numero);
    a.capitaleSociale = capitale->value();
    a.socioUnico = scelto(socio_unico);
    a.liquidazione = scelto(liquidazione);

    Soggetto &c = f.cliente.soggetto;
    c.denominazione = scritto(cli_denominazione);
    c.nome = scritto(cli_nome);
    c.cognome = scritto(cli_cognome);
    c.paese = maiuscolo(cli_paese);
    c.partitaIva = maiuscolo(cli_piva);
    c.codiceFiscale = maiuscolo(cli_cf);
    Sede &s = f.cliente.sede;
    s.indirizzo = scritto(cli_indirizzo);
    s.civico = scritto(cli_civico);
    s.cap = scritto(cli_cap);
    s.comune = scritto(cli_comune);
    s.provincia = maiuscolo(cli_provincia);
    s.nazione = maiuscolo(cli_nazione);

    Documento &d = f.documento;
    d.tipo = scelto(tipo_documento);
    d.numero = scritto(numero_documento);
    d.data = data_documento->date();
    d.esigibilita = scelto(esigibilita);
    d.causale = causale->toPlainText().trimmed();
    d.ritenuta.presente = gruppo_ritenuta->isChecked();
    d.ritenuta.tipo = scelto(rit_tipo);
    d.ritenuta.aliquota = rit_aliquota->value();
    d.ritenuta.causale = scelto(rit_causale);
    d.cassa.presente = gruppo_cassa->isChecked();
    d.cassa.tipo = scelto(cassa_tipo);
    d.cassa.aliquota = cassa_aliquota->value();
    d.cassa.aliquotaIva = cassa_iva->value();
    d.cassa.natura = scelto(cassa_natura);
    d.cassa.ritenuta = d.ritenuta.presente && cassa_ritenuta->isChecked();
    d.bollo = gruppo_bollo->isChecked();
    d.importoBollo = bollo_importo->value();

    for(int i = 0; i < f.righe.size() && i < tabella_righe->rowCount(); ++i){
        Riga &r = f.righe[i];
        if(const QComboBox *natura = casella(tabella_righe, i, RigaNatura))
            r.natura = scelto(natura);
        //La ritenuta si applica al compenso, non alle spese
        r.ritenuta = d.ritenuta.presente && r.tipoCessione != "AC";
    }
    if(d.bollo && bollo_addebito->isChecked())
        f.righe << rigaBollo(d.importoBollo);
    for(int i = 0; i < tabella_norme->rowCount(); ++i)
        f.riferimentiNormativi[testo(tabella_norme, i, 0)] = testo(tabella_norme, i, 1);

    d.riferimenti.clear();
    for(int i = 0; i < tabella_riferimenti->rowCount(); ++i){
        Riferimento r;
        r.tipo = Riferimento::Tipo(casella(tabella_riferimenti, i, RifTipo)->currentIndex());
        r.documento = testo(tabella_riferimenti, i, RifNumero);
        r.data = ::data(testo(tabella_riferimenti, i, RifData));
        r.numItem = testo(tabella_riferimenti, i, RifVoce);
        r.commessa = testo(tabella_riferimenti, i, RifCommessa);
        r.cup = testo(tabella_riferimenti, i, RifCup).toUpper();
        r.cig = testo(tabella_riferimenti, i, RifCig).toUpper();
        //Una riga lasciata del tutto vuota non conta
        if(!(r.documento+r.numItem+r.commessa+r.cup+r.cig).isEmpty() || r.data.isValid())
            d.riferimenti << r;
    }
    d.ddt.clear();
    for(int i = 0; i < tabella_ddt->rowCount(); ++i){
        Ddt ddt;
        ddt.numero = testo(tabella_ddt, i, DdtNumero);
        ddt.data = ::data(testo(tabella_ddt, i, DdtData));
        if(!ddt.numero.isEmpty() || ddt.data.isValid())
            d.ddt << ddt;
    }
    Trasporto &trasporto = d.trasporto;
    trasporto.presente = gruppo_trasporto->isChecked();
    trasporto.mezzo = scritto(tr_mezzo);
    trasporto.causale = scritto(tr_causale);
    trasporto.aspetto = scritto(tr_aspetto);
    trasporto.colli = tr_colli->value();
    trasporto.pesoLordo = tr_peso_lordo->value();
    trasporto.pesoNetto = tr_peso_netto->value();
    trasporto.inizio = ::data(scritto(tr_inizio));

    Pagamento &p = f.pagamento;
    p.presente = gruppo_pagamento->isChecked();
    p.condizioni = scelto(condizioni);
    p.beneficiario = scritto(beneficiario);
    p.istituto = scritto(istituto);
    p.iban = scritto(iban);
    p.rate.clear();
    for(int i = 0; i < tabella_rate->rowCount(); ++i){
        Rata r;
        r.modalita = scelto(casella(tabella_rate, i, RataModalita));
        r.scadenza = ::data(testo(tabella_rate, i, RataScadenza));
        r.importo = centesimi(RigheDocumento::numero(testo(tabella_rate, i, RataImporto)));
        p.rate << r;
    }

    f.allegati.clear();
    for(int i = 0; i < tabella_allegati->rowCount(); ++i){
        Allegato allegato;
        allegato.nome = testo(tabella_allegati, i, AllNome);
        allegato.descrizione = testo(tabella_allegati, i, AllDescrizione);
        allegato.percorso = testo(tabella_allegati, i, AllFile);
        f.allegati << allegato;
    }
    return f;
}

FatturaPA::Esito fattura_elettronica::verifica(FatturaPA::Fattura *f) const
{
    *f = raccogli();
    for(FatturaPA::Allegato &a : f->allegati){
        QFile file(a.percorso);
        //Un file troppo grande non si legge nemmeno
        if(file.size() < FatturaPA::DimensioneMassima && file.open(QIODevice::ReadOnly))
            a.dati = file.readAll();
        else if(file.size() >= FatturaPA::DimensioneMassima)
            a.dati = QByteArray(FatturaPA::DimensioneMassima, ' ');
    }
    FatturaPA::Esito esito = FatturaPA::controlla(*f);

    //Le date scritte nelle tabelle devono potersi leggere
    auto date = [&](const QTableWidget *tabella, int colonna, const QString &dove){
        for(int i = 0; i < tabella->rowCount(); ++i){
            const QString scritta = testo(tabella, i, colonna);
            if(!scritta.isEmpty() && !::data(scritta).isValid())
                esito.errori << tr("%1: la data \"%2\" non è valida (gg/mm/aaaa)").arg(dove, scritta);
        }
    };
    date(tabella_riferimenti, RifData, tr("Riferimenti"));
    date(tabella_ddt, DdtData, tr("DDT"));
    date(tabella_rate, RataScadenza, tr("Pagamento"));
    if(gruppo_trasporto->isChecked() && !tr_inizio->text().trimmed().isEmpty()
            && !::data(tr_inizio->text()).isValid())
        esito.errori << tr("Trasporto: la data di inizio non è valida (gg/mm/aaaa)");
    return esito;
}

//-------------------------------------------------------------------------
// Comportamento
//-------------------------------------------------------------------------

//Il codice destinatario e la PEC dipendono dal tipo di destinatario
void fattura_elettronica::applica_formato()
{
    const bool pa = scelto(formato) == FatturaPA::PubblicaAmministrazione;
    QString codice = codice_destinatario->text().trimmed();
    if(pa && codice.size() != 6)
        codice.clear();
    else if(!pa && codice.size() != 7)
        codice = cli_nazione->text().trimmed().compare("IT", Qt::CaseInsensitive) == 0
                ? FatturaPA::DestinatarioGenerico : FatturaPA::DestinatarioEstero;
    codice_destinatario->setMaxLength(pa ? 6 : 7);
    codice_destinatario->setText(codice);
    pec->setEnabled(!pa);
    aiuto_destinatario->setText(pa
        ? tr("Codice univoco ufficio di sei caratteri, dall'indice delle pubbliche amministrazioni (IPA). "
             "CIG, CUP e ordine si scrivono nella scheda Riferimenti. Il file va firmato digitalmente "
             "prima dell'invio.")
        : tr("Codice di sette caratteri comunicato dal cliente. Se non ne ha uno: 0000000, con la sua PEC "
             "quando c'è. Per i clienti esteri: XXXXXXX."));
}

void fattura_elettronica::nazione_cambiata()
{
    const QString nazione = cli_nazione->text().trimmed().toUpper();
    if(nazione.size() != 2)
        return;
    cli_paese->setText(nazione);
    const QString codice = codice_destinatario->text();
    if(codice == FatturaPA::DestinatarioGenerico || codice == FatturaPA::DestinatarioEstero)
        codice_destinatario->setText(nazione == "IT" ? FatturaPA::DestinatarioGenerico
                                                     : FatturaPA::DestinatarioEstero);
}

void fattura_elettronica::aggiorna()
{
    if(!pronta)
        return;
    if(rateAutomatiche)
        ripartisci_rate();
    const FatturaPA::Fattura f = raccogli();
    mostra_norme(f);
    const FatturaPA::Totali t = FatturaPA::totali(f);
    QStringList voci;
    voci << tr("Imponibile %1").arg(importo(t.imponibile)) << tr("IVA %1").arg(importo(t.imposta));
    if(f.documento.cassa.presente)
        voci << tr("di cui cassa previdenziale %1").arg(importo(t.cassa));
    voci << tr("Totale documento %1").arg(importo(t.documento));
    if(f.documento.ritenuta.presente)
        voci << tr("Ritenuta %1").arg(importo(t.ritenuta));
    voci << tr("Da pagare %1").arg(importo(t.daPagare));
    riepilogo->setText(voci.join("   -   "));
}

//L'importo da pagare diviso tra le rate in proporzione a quelle presenti
void fattura_elettronica::ripartisci_rate()
{
    const int rate = tabella_rate->rowCount();
    if(rate == 0)
        return;
    const double daPagare = FatturaPA::totali(raccogli()).daPagare;
    QList<double> pesi;
    double somma = 0;
    for(int i = 0; i < rate; ++i){
        pesi << RigheDocumento::numero(testo(tabella_rate, i, RataImporto));
        somma += pesi.last();
    }
    if(std::fabs(somma - daPagare) < 0.005)
        return;
    const QSignalBlocker blocco(tabella_rate);
    double resto = daPagare;
    for(int i = 0; i < rate; ++i){
        const double quota = i == rate-1 ? resto
                : FatturaPA::centesimi(somma == 0 ? daPagare/rate : daPagare*pesi.at(i)/somma);
        resto = FatturaPA::centesimi(resto - quota);
        tabella_rate->item(i, RataImporto)->setText(importo(quota));
    }
}

void fattura_elettronica::aggiungi_riferimento()
{
    FatturaPA::Riferimento r;
    if(scelto(tipo_documento) == "TD04")
        r.tipo = FatturaPA::Riferimento::FatturaCollegata;
    mostra_riferimento(r);
}

void fattura_elettronica::aggiungi_ddt()
{
    mostra_ddt(FatturaPA::Ddt());
}

void fattura_elettronica::aggiungi_rata()
{
    FatturaPA::Rata r;
    if(tabella_rate->rowCount() > 0)
        r.modalita = scelto(casella(tabella_rate, 0, RataModalita));
    mostra_rata(r);
    rateAutomatiche = false;
    aggiorna();
}

void fattura_elettronica::aggiungi_allegati()
{
    for(const QString &percorso : QFileDialog::getOpenFileNames(this, tr("File da allegare"))){
        FatturaPA::Allegato a;
        a.percorso = percorso;
        a.nome = QFileInfo(percorso).fileName();
        mostra_allegato(a);
    }
}

void fattura_elettronica::togli_riga(QTableWidget *tabella)
{
    if(tabella->currentRow() >= 0)
        tabella->removeRow(tabella->currentRow());
}

void fattura_elettronica::mostra_controlli()
{
    FatturaPA::Fattura f;
    const FatturaPA::Esito esito = verifica(&f);
    if(!esito.valida())
        elenca(this, QMessageBox::Critical, tr("Da correggere prima di creare il file:"),
               esito.errori + esito.avvisi);
    else if(!esito.avvisi.isEmpty())
        elenca(this, QMessageBox::Warning, tr("Il file si può creare. Controllare però:"), esito.avvisi);
    else
        QMessageBox::information(this, "FabariaGest", tr("Nessun problema trovato."));
}

bool fattura_elettronica::salvaTutto(const FatturaPA::Fattura &f)
{
    try{
        DatabaseSql::Transazione transazione;
        FatturaPA::Scelte scelte;
        scelte.addebitaBollo = bollo_addebito->isChecked();
        FatturaPA::salvaDati(dati.origine, f, scelte);
        if(salva_anagrafiche->isChecked())
            FatturaPA::salvaAnagrafiche(dati.origine, f);
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
        return false;
    }
    return true;
}

void fattura_elettronica::salva_dati()
{
    if(salvaTutto(raccogli()))
        QMessageBox::information(this, "FabariaGest", tr("Dati salvati."));
}

bool fattura_elettronica::creaFile(const QString &cartella, QString *percorso, QString *errore)
{
    FatturaPA::Fattura f;
    const FatturaPA::Esito esito = verifica(&f);
    if(!esito.valida()){
        *errore = esito.errori.join("\n");
        return false;
    }
    //Due postazioni non devono prendere lo stesso progressivo di invio
    const DatabaseSql::Blocco invii("fattura_elettronica.invio",10);
    if(!invii.preso()){
        *errore = tr("Un'altra postazione sta creando un file: riprovare.");
        return false;
    }
    try{
        //L'invio resta registrato soltanto se il file viene scritto
        DatabaseSql::Transazione transazione;
        const int invio = FatturaPA::prossimoInvio();
        f.trasmissione.progressivo = FatturaPA::progressivo(invio);
        const QByteArray contenuto = FatturaPA::xml(f);
        if(contenuto.size() > FatturaPA::DimensioneMassima){
            *errore = tr("Il file supera i 5 MB: ridurre gli allegati.");
            return false;
        }
        const QString nome = FatturaPA::nomeFile(f.trasmissione);
        FatturaPA::registraInvio(invio, dati.origine, nome);
        if(!salvaTutto(f)){
            *errore = tr("I dati non si possono salvare.");
            return false;
        }
        QSaveFile file(QDir(cartella).filePath(nome));
        if(!file.open(QIODevice::WriteOnly) || file.write(contenuto) != contenuto.size() || !file.commit()){
            *errore = tr("Il file %1 non si può scrivere: %2").arg(file.fileName(), file.errorString());
            return false;
        }
        *percorso = file.fileName();
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        *errore = e.what();
        return false;
    }
    progressivo->setText(f.trasmissione.progressivo);
    return true;
}

void fattura_elettronica::crea_file()
{
    FatturaPA::Fattura f;
    const FatturaPA::Esito esito = verifica(&f);
    if(!esito.valida()){
        elenca(this, QMessageBox::Critical, tr("Da correggere prima di creare il file:"), esito.errori);
        return;
    }
    if(!esito.avvisi.isEmpty()
            && QMessageBox::question(this, "FabariaGest",
                                     tr("%1\n\nCreare comunque il file?").arg(esito.avvisi.join("\n\n")),
                                     QMessageBox::Yes|QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        return;

    const QString cartella = QFileDialog::getExistingDirectory(
                this, tr("Cartella in cui creare il file"),
                settingsManager->generalValue("FatturaElettronica/cartella", QDir::homePath()).toString());
    if(cartella.isEmpty())
        return;
    QString percorso, errore;
    if(!creaFile(cartella, &percorso, &errore)){
        Defines::segnalaErrore(errore);
        return;
    }
    settingsManager->setGeneralValue("FatturaElettronica/cartella", cartella);
    QMessageBox::information(this, "FabariaGest", tr("File creato:\n%1\n\n%2").arg(percorso,
        f.trasmissione.formato == FatturaPA::PubblicaAmministrazione
            ? tr("Prima di inviarlo alla pubblica amministrazione va firmato digitalmente (CAdES .p7m o XAdES).")
            : tr("Si invia dal portale Fatture e Corrispettivi, tramite il proprio intermediario o via PEC "
                 "al Sistema di Interscambio.")));
}
