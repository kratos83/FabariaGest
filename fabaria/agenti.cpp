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
#include "accesso.h"
#include "agenti.h"
#include "aggiornamento_elenchi.h"
#include "ui_agenti.h"
#include "databasesql.h"
#include "defines.h"
#include "print.h"
#include "queryexception.h"
#include "scheda_comune.h"
#include "stampa_comune.h"
#include "tabelle.h"

#include <QMessageBox>
#include <QShortcut>

using namespace Defines;

agenti::agenti(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::agenti),
    riservato("lista_agenti"),
    modifica(false)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(qApp->translate("agenti","Agenti"));
    //Premendo Invio in un campo non deve partire il primo pulsante
    for(QPushButton *pulsante : findChildren<QPushButton*>())
        pulsante->setAutoDefault(false);

    connect(ui->nuovo,&QPushButton::clicked,this,&agenti::nuovo);
    ui->nuovo->setShortcut(tr("Ctrl+N"));
    connect(ui->salva,&QPushButton::clicked,this,&agenti::salva);
    ui->salva->setShortcut(tr("Ctrl+S"));
    connect(ui->elimina,&QPushButton::clicked,this,&agenti::elimina);
    ui->elimina->setShortcut(tr("Ctrl+D"));
    connect(ui->stampa,&QPushButton::clicked,this,&agenti::stampa);
    ui->stampa->setShortcut(tr("Ctrl+P"));
    connect(ui->esci,&QPushButton::clicked,this,&agenti::close);
    ui->esci->setShortcut(tr("Ctrl+E"));
    connect(new QShortcut(QKeySequence(tr("Ctrl+F")),this),&QShortcut::activated,this,[this](){
        ui->cerca->setFocus();
        ui->cerca->selectAll();
    });
    connect(ui->pdf,&QPushButton::clicked,this,&agenti::esporta_pdf);
    ui->pdf->setShortcut(tr("Ctrl+Shift+P"));

    //Ricerca di CAP e località nell'elenco dei comuni
    QAction *cerca_cap = ui->cap->addAction(QIcon::fromTheme("cerca"),QLineEdit::TrailingPosition);
    cerca_cap->setToolTip(qApp->translate("agenti","Seleziona cap"));
    connect(cerca_cap,&QAction::triggered,this,&agenti::inst_cap);
    QAction *cerca_comune = ui->localita->addAction(QIcon::fromTheme("cerca"),QLineEdit::TrailingPosition);
    cerca_comune->setToolTip(qApp->translate("agenti","Seleziona località"));
    connect(cerca_comune,&QAction::triggered,this,&agenti::instPaese);

    totale = Tabelle::riquadro(ui->riquadri,tr("Agenti"));
    da_pagare = Tabelle::riquadro(ui->riquadri,tr("Provvigioni da pagare"));
    in_elenco = Tabelle::riquadro(ui->riquadri,tr("In elenco"));
    situazione = new PannelloSituazione(SchedaComune::Agente,this);
    ui->posto_attivita->addWidget(situazione);

    mod_grid = new QSqlRelationalTableModel(this);
    mod_grid->setTable("lista_agenti");
    const QStringList titoli{tr("Codice"),tr("Nome"),tr("Cognome"),tr("Indirizzo"),tr("Località"),tr("CAP"),tr("Prov."),
                             tr("Telefono"),tr("E-mail"),tr("Note"),tr("Provv. %"),tr("Data")};
    for(int c = 0; c < titoli.size(); ++c)
        mod_grid->setHeaderData(c,Qt::Horizontal,titoli.at(c));
    ui->tableView->setModel(mod_grid);
    SchedaComune::preparaElenco(ui->tableView,{0,2,1,4,7,8,10},{2,8});
    ui->tableView->horizontalHeader()->setSortIndicator(0,Qt::AscendingOrder);
    ui->tableView->setSortingEnabled(true);
    SchedaComune::quandoScelta(ui->tableView,[this](int riga){ carica(riga); });
    SchedaComune::proporzioni(ui->divisore,3,2);
    connect(ui->cerca,&QLineEdit::textChanged,this,&agenti::lista);
    connect(ui->nome,&QLineEdit::textChanged,this,&agenti::aggiorna_titolo);
    connect(ui->cognome,&QLineEdit::textChanged,this,&agenti::aggiorna_titolo);

    lista();
    nuovo();
    //Gli agenti inseriti da altre postazioni compaiono da soli
    AggiornamentoElenchi::elenco(ui->tableView,{"lista_agenti","lista_riep_agenti"},[this](){ lista(); });
}

agenti::~agenti()
{
    delete ui;
}

void agenti::lista()
{
    //La scheda aperta resta quella, anche se l'elenco cambia
    mod_grid->setFilter(SchedaComune::condizioneRicerca(
            {"id","nome","cognome","localita","telefono","email","note"},ui->cerca->text()));
    mod_grid->select();
    SchedaComune::leggiTutto(mod_grid);
    somma();
    if(modifica){
        const QSignalBlocker blocco(ui->tableView->selectionModel());
        SchedaComune::seleziona(ui->tableView,0,ui->id_agenti->text());
        ui->tableView->viewport()->update();
    }
}

void agenti::somma()
{
    totale->setText(DatabaseSql::selectQuery("select count(*) from lista_agenti",0).toString());
    da_pagare->setText(StampaComune::euro(DatabaseSql::selectQuery(
            "select coalesce(sum(importo),0) from lista_riep_agenti where coalesce(flag_agenti,'N')<>'P'",0)));
    in_elenco->setText(QString::number(mod_grid->rowCount()));
}

void agenti::nuovo()
{
    modifica = false;
    clear_text();
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    try{
        ui->id_agenti->setText(QString::number(riservato.prendi()));
    }
    catch(const FabariaException &e){
        Defines::segnalaErrore(e.what());
    }
    //Commissione proposta per un nuovo agente
    ui->commissione->setText("10");
    situazione->pulisci();
    ui->tabWidget->setCurrentIndex(0);
    ui->tableView->selectionModel()->clear();
    ui->elimina->setEnabled(false);
    aggiorna_titolo();
    ui->cognome->setFocus();
}

void agenti::clear_text()
{
    for(QLineEdit *campo : {ui->id_agenti,ui->nome,ui->cognome,ui->indirizzo,ui->localita,ui->cap,ui->prov,
                            ui->telefono,ui->email,ui->note,ui->commissione})
        campo->clear();
}

void agenti::carica(int riga)
{
    //Si rilegge dal database: l'elenco puo' essere di qualche secondo prima
    const QSqlRecord elencata = mod_grid->record(riga);
    letta = SchedaComune::rigaSalvata("lista_agenti","id",elencata.value("id"));
    const QSqlRecord r = letta.isEmpty() ? elencata : letta;
    auto testo = [&](const char *colonna){ return r.value(colonna).toString(); };
    modifica = true;
    riservato.lascia();
    ui->id_agenti->setText(testo("id"));
    ui->nome->setText(testo("nome"));
    ui->cognome->setText(testo("cognome"));
    ui->indirizzo->setText(testo("indirizzo"));
    ui->localita->setText(testo("localita"));
    ui->cap->setText(testo("cap"));
    ui->prov->setText(testo("prov"));
    ui->telefono->setText(testo("telefono"));
    ui->email->setText(testo("email"));
    ui->note->setText(testo("note"));
    ui->commissione->setText(QString::number(r.value("provvigione").toDouble()));
    ui->elimina->setEnabled(true);
    aggiorna_titolo();
    situazione->mostra(ui->id_agenti->text().toInt(),ui->nome->text()+" "+ui->cognome->text());
}

void agenti::aggiorna_titolo()
{
    const QString nome = (ui->nome->text()+" "+ui->cognome->text()).trimmed();
    if(modifica)
        ui->titolo_scheda->setText(nome);
    else
        ui->titolo_scheda->setText(nome.isEmpty() ? tr("Nuovo agente") : tr("Nuovo agente: %1").arg(nome));
    ui->salva->setEnabled(!nome.isEmpty());
}

void agenti::salva()
{
    if(!ui->salva->isEnabled()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("agenti","Inserisci correttamente i dati"));
        return;
    }
    if(modifica && !SchedaComune::puoSalvare(this,"lista_agenti","id",ui->id_agenti->text(),letta))
        return;
    const QVariantList dati{ui->nome->text(),ui->cognome->text(),ui->indirizzo->text(),ui->localita->text(),
                            ui->cap->text(),ui->prov->text(),ui->telefono->text(),ui->email->text(),
                            ui->note->text(),ui->commissione->text().remove('%'),QDate::currentDate()};
    try{
        if(modifica)
            DatabaseSql::updateQuery("UPDATE lista_agenti SET nome=?,cognome=?,indirizzo=?,localita=?,cap=?,prov=?,"
                                     "telefono=?,email=?,note=?,provvigione=?,data=? "
                                     "WHERE id=?","lista_agenti",
                                     QVariantList(dati) << ui->id_agenti->text());
        else{
            //Il codice riservato all'apertura della scheda
            ui->id_agenti->setText(QString::number(riservato.prendi()));
            DatabaseSql::Transazione transazione;
            DatabaseSql::insertQuery("INSERT INTO lista_agenti(nome,cognome,indirizzo,localita,cap,prov,telefono,"
                                     "email,note,provvigione,data,id) "
                                     "VALUES (?,?,?,?,?,?,?,?,?,?,?,?)","lista_agenti",
                                     QVariantList(dati) << ui->id_agenti->text());
            riservato.salvato();
            transazione.conferma();
            riservato.lascia();
        }
    }
    catch(const FabariaException &e){
        //Messaggio all'utente; i dati restano nella scheda
        Defines::segnalaErrore(e.what());
        return;
    }
    const QString salvato = ui->id_agenti->text();
    modifica = false;
    lista();
    //La scheda salvata resta aperta
    SchedaComune::seleziona(ui->tableView,0,salvato);
    if(!modifica)
        nuovo();
    emit save_agent();
}

void agenti::elimina()
{
    if(!Accesso::consenti(this, "elimina.agenti"))
        return;
    if(!modifica){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("agenti","Selezionare una riga da eliminare..."));
        return;
    }
    if(QMessageBox::question(this,"FabariaGest",
                             tr("Eliminare l'agente \"%1\"? Le provvigioni registrate restano.")
                                     .arg(ui->titolo_scheda->text()),
                             QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes)
        return;
    try{
        DatabaseSql::eliminaQuery("DELETE FROM lista_agenti WHERE id=?","lista_agenti",QVariantList() << ui->id_agenti->text());
    }
    catch(const FabariaException &e){
        Defines::segnalaErrore(e.what());
        return;
    }
    modifica = false;
    lista();
    nuovo();
    emit save_agent();
}

void agenti::stampa()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer);
    preview.setWindowFlags(Qt::Window);
    connect(&preview,SIGNAL(paintRequested(QPrinter*)),SLOT(anteprima(QPrinter*)));
    preview.exec();
}

void agenti::anteprima(QPrinter* printer)
{
    Stampe stampe;
    stampe.stampa_agenti(printer, mod_grid);
}

void agenti::esporta_pdf()
{
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("agenti","Esporta PDF"),
                       "*.pdf", qApp->translate("agenti","Pdf Files(*.pdf);;Tutti i file(*.*)"));

    if (fileName.length() != 0) {
        // Aggiunge estensione alla fine del file se non c'è
        if (fileName.indexOf(".pdf") < 0) {
            fileName += ".pdf";
        }
    }
    if(!fileName.isEmpty()){
        QPrinter *printer = new QPrinter(QPrinter::HighResolution);
        printer->setOutputFormat(QPrinter::PdfFormat);
        printer->setOutputFileName(fileName);
        anteprima(printer);
    }
}

void agenti::inst_cap()
{
    _comune = new Comuni("cap",this);
    connect(_comune,&Comuni::addComuni,this,&agenti::inst_paese);
    _comune->exec();
}

void agenti::instPaese()
{
    _comune = new Comuni("comune",this);
    connect(_comune,&Comuni::addComuni,this,&agenti::inst_paese);
    _comune->exec();
}

void agenti::inst_paese(QString m_com, QString m_pr, QString m_cp)
{
    ui->localita->setText(m_com);
    ui->prov->setText(m_pr);
    ui->cap->setText(m_cp);
}
