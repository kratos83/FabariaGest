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
#include "ui_fornitori.h"
#include "fornitori.h"
#include "aggiornamento_elenchi.h"
#include "databasesql.h"
#include "defines.h"
#include "elenco_limitato.h"
#include "esportazione.h"
#include "print.h"
#include "queryexception.h"
#include "scheda_comune.h"
#include "tabelle.h"

#include <QMessageBox>
#include <QShortcut>
#include <QtSql>

using namespace Defines;
using namespace QXlsx;

fornitori::fornitori(QWidget *parent) :
    QDialog(parent),
    riservato("fornitori"),
    modifica(false)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(qApp->translate("fornitori","Anagrafica fornitori"));
    //Premendo Invio in un campo non deve partire il primo pulsante
    for(QPushButton *pulsante : findChildren<QPushButton*>())
        pulsante->setAutoDefault(false);

    connect(nuovo_b,&QPushButton::clicked,this,&fornitori::nuovo);
    nuovo_b->setShortcut(tr("Ctrl+N"));
    connect(salva_b,&QPushButton::clicked,this,&fornitori::salva);
    salva_b->setShortcut(tr("Ctrl+S"));
    connect(elimina_b,&QPushButton::clicked,this,&fornitori::elimina);
    elimina_b->setShortcut(tr("Ctrl+D"));
    connect(stampa_b,&QPushButton::clicked,this,&fornitori::stampa);
    stampa_b->setShortcut(tr("Ctrl+P"));
    connect(esci,&QPushButton::clicked,this,&fornitori::close);
    esci->setShortcut(tr("Ctrl+E"));
    connect(new QShortcut(QKeySequence(tr("Ctrl+F")),this),&QShortcut::activated,this,[this](){
        cerca->setFocus();
        cerca->selectAll();
    });
    //Menu del pulsante esporta
    QMenu *esporta = new QMenu(this);
    esporta->addAction(QIcon::fromTheme("excel"),tr("Esporta in excel"),this,&fornitori::esporta_excel);
    esporta->addAction(QIcon::fromTheme("excel"),tr("Esporta in csv"),this,&fornitori::esporta_csv);
    export_excel->setMenu(esporta);
    export_excel->setShortcut(tr("Ctrl+X"));

    totale = Tabelle::riquadro(riquadri,tr("Fornitori"));
    in_elenco = Tabelle::riquadro(riquadri,tr("In elenco"));
    situazione = new PannelloSituazione(SchedaComune::Fornitore,this);
    posto_attivita->addWidget(situazione);

    fe_tipo->addItem(tr("Privato: azienda, professionista o consumatore"),"PR");
    fe_tipo->addItem(tr("Pubblica amministrazione"),"PA");
    fe_nazione->setPlaceholderText("IT");
    fe_codice->setPlaceholderText(tr("7 caratteri (6 per la pubblica amministrazione)"));

    mod_grid = new ElencoLimitato(this);
    mod_grid->setTable("fornitori");
    const QStringList titoli{tr("Codice"),tr("Ragione sociale"),tr("Partita IVA"),tr("Codice fiscale"),tr("Indirizzo"),
                             tr("CAP"),tr("Località"),tr("Prov."),tr("Telefono"),tr("Fax"),tr("E-mail"),tr("Sito web"),
                             tr("Nazione"),tr("Tipo destinatario"),tr("Codice destinatario"),tr("PEC")};
    for(int c = 0; c < titoli.size(); ++c)
        mod_grid->setHeaderData(c,Qt::Horizontal,titoli.at(c));
    tableView->setModel(mod_grid);
    SchedaComune::preparaElenco(tableView,{0,1,2,6,8,10},{1,10});
    tableView->horizontalHeader()->setSortIndicator(0,Qt::AscendingOrder);
    tableView->setSortingEnabled(true);
    SchedaComune::quandoScelta(tableView,[this](int riga){ carica(riga); });
    SchedaComune::proporzioni(divisore,3,2);
    SchedaComune::quandoSiSmette(cerca,[this](){ lista(); });
    connect(cap->lineEdit(),&QLineEdit::textEdited,this,&fornitori::inst_cap);
    connect(localita->lineEdit(),&QLineEdit::textEdited,this,&fornitori::inst_paese);
    connect(cod_fisc,&QLineEdit::textChanged,this,&fornitori::leggi_codFis);
    connect(part_iva,&QLineEdit::textChanged,this,&fornitori::leggi_codPartIva);
    connect(rag_soc,&QLineEdit::textChanged,this,&fornitori::aggiorna_titolo);

    lista();
    nuovo();
    //I fornitori inseriti da altre postazioni compaiono da soli
    AggiornamentoElenchi::elenco(tableView,{"fornitori"},[this](){ lista(); });
}

fornitori::~fornitori()
{
}

void fornitori::lista()
{
    //La scheda aperta resta quella, anche se l'elenco cambia
    mod_grid->filtra(SchedaComune::condizioneRicerca({"id","ragione_sociale","part_iva","cod_fiscale","localita","prov","telefono","email"},cerca->text()));
    somma();
    if(modifica)
        seleziona_corrente();
}

void fornitori::seleziona_corrente()
{
    const QSignalBlocker blocco(tableView->selectionModel());
    SchedaComune::seleziona(tableView,0,id->text());
    tableView->viewport()->update();
}

void fornitori::somma()
{
    totale->setText(DatabaseSql::selectQuery("select count(*) from fornitori",0).toString());
    in_elenco->setText(mod_grid->inElenco(!cerca->text().trimmed().isEmpty()));
}

void fornitori::nuovo()
{
    modifica = false;
    clear_text();
    //Il codice si riserva subito: le altre postazioni mostrano il successivo
    try{
        id->setText(QString::number(riservato.prendi()));
    }
    catch(const FabariaException &e){
        Defines::segnalaErrore(e.what());
    }
    situazione->pulisci();
    tabWidget->setCurrentIndex(0);
    tableView->selectionModel()->clear();
    elimina_b->setEnabled(false);
    aggiorna_titolo();
    rag_soc->setFocus();
}

void fornitori::clear_text()
{
    for(QLineEdit *campo : {id,rag_soc,part_iva,cod_fisc,indirizzo,prov,telefono,fax,email,sito,
                            fe_nazione,fe_codice,fe_pec})
        campo->clear();
    fe_tipo->setCurrentIndex(0);
    cap->setCurrentText(QString());
    localita->setCurrentText(QString());
}

void fornitori::carica(int riga)
{
    mostra(mod_grid->record(riga));
}

void fornitori::mostra(const QSqlRecord &elencata)
{
    //Si rilegge dal database: l'elenco puo' essere di qualche secondo prima
    letta = SchedaComune::rigaSalvata("fornitori","id",elencata.value("id"));
    const QSqlRecord r = letta.isEmpty() ? elencata : letta;
    auto testo = [&](const char *colonna){ return r.value(colonna).toString(); };
    modifica = true;
    riservato.lascia();
    id->setText(testo("id"));
    rag_soc->setText(testo("ragione_sociale"));
    part_iva->setText(testo("part_iva"));
    cod_fisc->setText(testo("cod_fiscale"));
    indirizzo->setText(testo("indirizzo"));
    cap->setCurrentText(testo("cap"));
    localita->setCurrentText(testo("localita"));
    prov->setText(testo("prov"));
    telefono->setText(testo("telefono"));
    fax->setText(testo("fax"));
    email->setText(testo("email"));
    sito->setText(testo("sito"));
    fe_nazione->setText(testo("nazione"));
    fe_tipo->setCurrentIndex(qMax(0,fe_tipo->findData(testo("tipo_destinatario"))));
    fe_codice->setText(testo("codice_destinatario"));
    fe_pec->setText(testo("pec"));
    part_iva->setText(part_iva->text().trimmed());
    cod_fisc->setText(cod_fisc->text().trimmed());
    elimina_b->setEnabled(true);
    aggiorna_titolo();
    situazione->mostra(id->text().toInt(),rag_soc->text());
}

void fornitori::aggiorna_titolo()
{
    const QString nome = (rag_soc->text()).trimmed();
    if(modifica)
        titolo_scheda->setText(nome);
    else
        titolo_scheda->setText(nome.isEmpty() ? tr("Nuovo fornitore") : tr("Nuovo fornitore: %1").arg(nome));
    salva_b->setEnabled(!nome.isEmpty());
}

void fornitori::salva()
{
    if(!salva_b->isEnabled()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("fornitori","Inserisci correttamente i dati"));
        return;
    }
    if(modifica && !SchedaComune::puoSalvare(this,"fornitori","id",id->text(),letta))
        return;
    QVariantList dati{rag_soc->text(),
                            part_iva->text(),
                            cod_fisc->text(),
                            indirizzo->text(),
                            cap->currentText(),
                            localita->currentText(),
                            prov->text(),
                            telefono->text(),
                            fax->text(),
                            email->text(),
                            sito->text(),
                            fe_nazione->text().toUpper(),
                            fe_tipo->currentData(),
                            fe_codice->text().toUpper(),
                            fe_pec->text()};
    try{
        if(modifica)
            DatabaseSql::updateQuery("UPDATE fornitori SET ragione_sociale=?,part_iva=?,cod_fiscale=?,indirizzo=?,cap=?,localita=?,"
                                     "prov=?,telefono=?,fax=?,email=?,sito=?,nazione=?,tipo_destinatario=?,"
                                     "codice_destinatario=?,pec=? "
                                     "WHERE id=?","fornitori",QVariantList(dati) << id->text());
        else{
            //Il codice riservato all'apertura della scheda
            id->setText(QString::number(riservato.prendi()));
            DatabaseSql::Transazione transazione;
            DatabaseSql::insertQuery("INSERT INTO fornitori(ragione_sociale,part_iva,cod_fiscale,indirizzo,cap,localita,prov,"
                                     "telefono,fax,email,sito,nazione,tipo_destinatario,codice_destinatario,pec,id) "
                                     "VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)","fornitori",QVariantList(dati) << id->text());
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
    const QString salvato = id->text();
    modifica = false;
    lista();
    //La scheda salvata resta aperta, anche se non e' fra le righe mostrate
    const QSqlRecord registrata = SchedaComune::rigaSalvata("fornitori","id",salvato);
    if(registrata.isEmpty())
        nuovo();
    else{
        mostra(registrata);
        seleziona_corrente();
    }
    emit vis_forn();
}

void fornitori::elimina()
{
    if(!Accesso::consenti(this, "elimina.fornitori"))
        return;
    if(!modifica){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("fornitori","Selezionare una riga da eliminare..."));
        return;
    }
    if(QMessageBox::question(this,"FabariaGest",tr("Eliminare il fornitore \"%1\"?").arg(titolo_scheda->text()),
                             QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes)
        return;
    try{
        DatabaseSql::eliminaQuery("DELETE FROM fornitori WHERE id=?","fornitori",QVariantList() << id->text());
    }
    catch(const FabariaException &e){
        Defines::segnalaErrore(e.what());
        return;
    }
    modifica = false;
    lista();
    nuovo();
    emit vis_forn();
}

void fornitori::stampa()
{
    Esportazione::anteprima(this, mod_grid, qApp->translate("fornitori","Anteprima di stampa."),
                            [](QPrinter *p, ElencoLimitato *righe){
        Stampe stampe;
        stampe.stampaforn(p, righe);
    });
}

void fornitori::esporta_excel()
{
    Esportazione::excel(this, mod_grid, Esportazione::titoli(mod_grid));
}

void fornitori::esporta_csv()
{
    QList<int> colonne;
    for(int c = 0; c < mod_grid->columnCount(); ++c)
        colonne << c;
    Esportazione::csv(this, mod_grid, colonne, Esportazione::titoli(mod_grid));
}

void fornitori::inst_cap()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select comune,provincia from comuni where codice=?",
                                                   QVariantList() << cap->currentText());
    while(query.next()){
        localita->setCurrentText(query.value(0).toString());
        prov->setText(query.value(1).toString());
    }
}

void fornitori::inst_paese()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select provincia,codice from comuni where comune=?",
                                                   QVariantList() << localita->currentText());
    while(query.next()){
        prov->setText(query.value(0).toString());
        cap->setCurrentText(query.value(1).toString());
    }
}

void fornitori::leggi_codFis(const QString &)
{
    if(cod_fisc->text().isEmpty())
        codfis_image->clear();
    else if(SchedaComune::soloCifre(cod_fisc->text()))
        getPartitaIva(cod_fisc->text(),codfis_image);
    else
        getVerificaCodiceFiscale(cod_fisc->text(),codfis_image);
}

void fornitori::leggi_codPartIva(const QString &)
{
    if(part_iva->text().isEmpty())
        codiva_image->clear();
    else
        getPartitaIva(part_iva->text(),codiva_image);
}
