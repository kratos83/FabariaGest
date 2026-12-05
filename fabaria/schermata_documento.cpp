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
#include "schermata_documento.h"
#include "aggiornamento_elenchi.h"
#include "databasesql.h"
#include "defines.h"
#include "fornitori.h"
#include "inserisci_articolo.h"
#include "itdelegato.h"
#include "LineEditDelegate.h"
#include "magazzino.h"
#include "queryexception.h"
#include "scheda_comune.h"
#include "settingsmanager.h"
#include "tema.h"
#include "tipi_documento.h"
#include "user.h"

#include <QApplication>
#include <QComboBox>
#include <QCompleter>
#include <QDateEdit>
#include <QFileDialog>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QTimer>
#include <QSqlRelationalTableModel>
#include <QTableView>
#include <QTextEdit>

using RigheDocumento::Riga;

namespace {

//Colonne delle tabelle delle righe che non si mostrano
const int colonneNascoste[] = { 0, 13, 14, 15, 16 };

//Cio' che distingue una riga dalle altre dello stesso documento
QString chiave(const Riga &riga)
{
    return riga.codArt + '\n' + QString::number(riga.anno) + '\n' + riga.numeroLotto;
}

}

SchermataDocumento::SchermataDocumento(QWidget *parent) :
    QDialog(parent),
    mod_grid(nullptr),
    notaDiCredito(false),
    annoDocumento(0),
    numeroPrenotato(0)
{
}

SchermataDocumento::~SchermataDocumento()
{
    rilascia();
}

void SchermataDocumento::rilascia()
{
    if(!bloccoPreso.isEmpty())
        DatabaseSql::sblocca(bloccoPreso);
    bloccoPreso.clear();
    numeroPrenotato = 0;
}

void SchermataDocumento::done(int esito)
{
    rilascia();
    QDialog::done(esito);
}

void SchermataDocumento::prepara(const Documenti::Famiglia &famigliaSchermata, const Campi &campiSchermata)
{
    famiglia = famigliaSchermata;
    campi = campiSchermata;
    annoDocumento = Documenti::esercizio();
    mod_grid = new QSqlRelationalTableModel(this);

    //Premendo Invio in un campo non deve partire il primo pulsante
    for(QPushButton *pulsante : findChildren<QPushButton*>())
        pulsante->setAutoDefault(false);
    //Il titolo in alto segue il numero del documento
    connect(campi.numero, &QLineEdit::textChanged, this, &SchermataDocumento::aggiorna_intestazione);

    //Pulsanti
    connect(campi.esci, &QAbstractButton::clicked, this, &SchermataDocumento::chiudi);
    connect(campi.salva, &QAbstractButton::clicked, this, &SchermataDocumento::inserisci);
    connect(campi.aggiorna, &QAbstractButton::clicked, this, &SchermataDocumento::aggiorna);
    connect(campi.nuovaRiga, &QAbstractButton::clicked, this, [this](){ apri_articolo(); });
    connect(campi.modificaRiga, &QAbstractButton::clicked, this, &SchermataDocumento::modifica_riga);
    for(QAbstractButton *pulsante : campi.eliminaRiga)
        connect(pulsante, &QAbstractButton::clicked, this, &SchermataDocumento::elimina);
    for(QAbstractButton *pulsante : campi.importa)
        connect(pulsante, &QAbstractButton::clicked, this, &SchermataDocumento::importa);

    //Sconti e spese: un campo svuotato vale zero
    for(QLineEdit *campo : {campi.sconto1, campi.sconto2, campi.sconto3,
                            campi.speseTrasporto, campi.speseIncasso}){
        connect(campo, &QLineEdit::textEdited, this, [this, campo](){
            if(campo->text().isEmpty())
                campo->setText("0.00");
            tot_imp_iva();
        });
    }

    //Date
    campi.data->setCalendarPopup(true);
    campi.data->setDate(QDate::currentDate());
    if(campi.dataOra){
        campi.dataOra->setCalendarPopup(true);
        campi.dataOra->setDateTime(QDateTime::currentDateTime());
    }

    //Griglie
    connect(campi.griglia, &QAbstractItemView::doubleClicked, this, &SchermataDocumento::modifica_riga);
    if(QTableView *modificabile = campi.grigliaModificabile){
        connect(campi.aggiungiRiga, &QAbstractButton::clicked, this, &SchermataDocumento::addRow);
        connect(modificabile, &QAbstractItemView::clicked, this, &SchermataDocumento::ricalcola_griglia);
        for(int colonna : {1, 3, 6, 7, 8, 10, 11})
            modificabile->setItemDelegateForColumn(colonna, new LineEditDelegate(modificabile, this));
        modificabile->setItemDelegateForColumn(5, new combo_um(this));
        modificabile->setItemDelegateForColumn(9, new Iva(this));
        modificabile->viewport()->installEventFilter(this);
    }

    //Elenchi
    if(campi.listino)
        riempi_elenco(campi.listino, "select descrizione from tipo_listino");
    if(campi.causale)
        riempi_elenco(campi.causale, "select * from causali", 1);
    if(campi.porto)
        riempi_elenco(campi.porto, "select * from porto", 1);
    if(campi.aspetto)
        riempi_elenco(campi.aspetto, "select * from aspetto_esteriore", 1);
    if(campi.consegna)
        riempi_elenco(campi.consegna, "select * from consegna", 1);

    //Intestatario
    if(campi.nuovoCliente){
        campi.nuovoCliente->setToolTip(tr("Inserisci cliente"));
        connect(campi.nuovoCliente, &QAbstractButton::clicked, this, &SchermataDocumento::nuovo_cliente);
    }
    if(campi.nuovoFornitore){
        campi.nuovoFornitore->setToolTip(tr("Inserisci fornitore"));
        connect(campi.nuovoFornitore, &QAbstractButton::clicked, this, &SchermataDocumento::nuovo_fornitore);
    }
    prepara_ricerca_intestatario();
    connect(campi.intestatario, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SchermataDocumento::mostra_intestatario);
    if(campi.tipoIntestatario){
        campi.tipoIntestatario->addItems(QStringList() << tr("Cliente") << tr("Fornitore"));
        connect(campi.tipoIntestatario, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &SchermataDocumento::filtra_intestatari);
    }
    filtra_intestatari();
    //Clienti e fornitori inseriti da altre postazioni compaiono senza riaprire il documento
    new AggiornamentoElenchi(campi.intestatario, {"clienti", "fornitori"},
                             [this](){ return ricarica_intestatari(); });
    connect(campi.numero, &QLineEdit::editingFinished, this, &SchermataDocumento::numero_confermato);

    lista_prodotti();
}

void SchermataDocumento::imposta_tipo(const QString &codice)
{
    codiceTipo = codice;
    notaDiCredito = codice == Tipi::NotaDiCredito;
    setWindowTitle(Tipi::nome(codice));
    aggiorna_intestazione();
}

void SchermataDocumento::aggiorna_intestazione()
{
    if(QLabel *titolo = findChild<QLabel*>("titolo"))
        titolo->setText(tr("%1 n. %2/%3").arg(Tipi::nome(codiceTipo), campi.numero->text())
                        .arg(annoDocumento));
}

int SchermataDocumento::numero() const
{
    return campi.numero->text().toInt();
}

//-------------------------------------------------------------------------
// Apertura di un documento
//-------------------------------------------------------------------------

bool SchermataDocumento::nuovo()
{
    rilascia();
    annoDocumento = Documenti::esercizio();
    try{
        numeroPrenotato = Documenti::riserva_numero(famiglia, annoDocumento);
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
        return false;
    }
    bloccoPreso = Documenti::blocco(famiglia, numeroPrenotato, annoDocumento);
    campi.numero->setReadOnly(false);
    campi.numero->setText(QString::number(numeroPrenotato));

    righeIniziali.clear();
    for(const Riga &riga : righe_presenti())
        righeIniziali << chiave(riga);

    lista_prodotti();
    formatta_num();
    documento_cambiato();
    //Righe rimaste da una finestra chiusa senza avvisare, per esempio per un blocco del computer
    if(!righeIniziali.isEmpty())
        QMessageBox::information(this, "FabariaGest",
                tr("Il numero %1 era rimasto in sospeso e ha gia' delle righe: controllarle.").arg(numero()));
    return true;
}

bool SchermataDocumento::prendi(int numeroDocumento)
{
    rilascia();
    const int anno = Documenti::esercizio();
    const QString nome = Documenti::blocco(famiglia, numeroDocumento, anno);
    if(!DatabaseSql::blocca(nome)){
        QMessageBox::warning(parentWidget(), "FabariaGest",
                tr("Il documento n. %1 e' aperto su un'altra postazione: si potra' modificare "
                   "quando sara' chiuso.").arg(numeroDocumento));
        return false;
    }
    if(!Documenti::esiste(famiglia.testata, numeroDocumento, anno)
            && !Documenti::esiste(famiglia.dettaglio, numeroDocumento, anno)){
        DatabaseSql::sblocca(nome);
        QMessageBox::warning(parentWidget(), "FabariaGest",
                tr("Il documento n. %1 non esiste piu': e' stato eliminato.").arg(numeroDocumento));
        return false;
    }
    bloccoPreso = nome;
    campi.numero->setReadOnly(true);
    return true;
}

bool SchermataDocumento::numero_confermato()
{
    if(numeroPrenotato <= 0 || numero() == numeroPrenotato)
        return true;

    const int scelto = numero();
    const QString nome = Documenti::blocco(famiglia, scelto, annoDocumento);
    QString motivo;
    if(scelto <= 0)
        motivo = tr("Il numero del documento non e' valido.");
    else if(DatabaseSql::selectQueryExec("select id from "+famiglia.articoli+" where id=? and anno_ins=?",
                                         QVariantList() << numeroPrenotato << annoDocumento).next())
        motivo = tr("Il numero non si puo' piu' cambiare: il documento ha gia' delle righe.");
    else if(Documenti::esiste(famiglia.testata, scelto, annoDocumento)
            || Documenti::esiste(famiglia.dettaglio, scelto, annoDocumento))
        motivo = tr("Il numero %1 e' gia' usato.").arg(scelto);
    else if(!DatabaseSql::blocca(nome))
        motivo = tr("Il numero %1 e' in uso su un'altra postazione.").arg(scelto);

    if(motivo.isEmpty()){
        try{
            DatabaseSql::Transazione transazione;
            Documenti::togli_sospeso(famiglia, numeroPrenotato, annoDocumento);
            Documenti::segna_sospeso(famiglia, scelto, annoDocumento);
            transazione.conferma();
        }
        catch(const FabariaException &e)
        {
            DatabaseSql::sblocca(nome);
            motivo = QString::fromUtf8(e.what());
        }
    }
    if(!motivo.isEmpty()){
        campi.numero->setText(QString::number(numeroPrenotato));
        QMessageBox::warning(this, "FabariaGest", motivo);
        return false;
    }

    DatabaseSql::sblocca(bloccoPreso);
    bloccoPreso = nome;
    numeroPrenotato = scelto;
    righeIniziali.clear();
    for(const Riga &riga : righe_presenti())
        righeIniziali << chiave(riga);
    lista_prodotti();
    documento_cambiato();
    return true;
}

bool SchermataDocumento::carica(int numeroDocumento)
{
    annoDocumento = Documenti::esercizio();
    campi.numero->setText(QString::number(numeroDocumento));

    righeIniziali.clear();
    for(const Riga &riga : righe_presenti())
        righeIniziali << chiave(riga);

    const QSqlRecord dati = dettaglio_salvato();
    if(!dati.isEmpty())
        carica_dettaglio(dati);

    lista_prodotti();
    formatta_num();
    documento_cambiato();
    return !dati.isEmpty();
}

QSqlRecord SchermataDocumento::dettaglio_salvato() const
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select * from "+famiglia.dettaglio+" where id=? and anno_ins=?",
                                                   QVariantList() << numero() << annoDocumento);
    return query.next() ? query.record() : QSqlRecord();
}

void SchermataDocumento::carica_dettaglio(const QSqlRecord &dati)
{
    auto testo = [&](const QString &colonna){ return dati.value(colonna).toString(); };
    auto metti = [&](QLineEdit *campo, const char *colonna){ if(campo) campo->setText(testo(colonna)); };
    auto mostra = [&](QLabel *etichetta, const char *colonna){ if(etichetta) etichetta->setText(testo(colonna)); };
    auto scelta = [&](QComboBox *casella, const char *colonna){ if(casella) scegli(casella, testo(colonna)); };

    campi.data->setDate(dati.value("data").toDate());
    if(campi.tipoIntestatario)
        campi.tipoIntestatario->setCurrentIndex(dati.value("tipo_cliente").toInt());
    scegli_intestatario(dati.value(a_fornitore() ? "id_fornitore" : "id_cliente"), testo("fornitore"));
    //I dati salvati prevalgono su quelli attuali in anagrafica
    mostra(campi.ragSoc, "rag_soc");
    mostra(campi.indirizzo, "indirizzo");
    mostra(campi.cap, "cap");
    mostra(campi.localita, "localita");
    mostra(campi.provincia, "prov");
    mostra(campi.telefono, "telefono");
    mostra(campi.fax, "fax");
    mostra(campi.partitaIva, "piva_cfis");

    metti(campi.sconto1, "sconto_1");
    metti(campi.sconto2, "sconto_2");
    metti(campi.sconto3, "sconto_3");
    metti(campi.speseTrasporto, "spese_trasporto");
    metti(campi.speseIncasso, "spese_incasso");
    if(campi.note)
        campi.note->setPlainText(testo("annotazioni"));
    if(campi.riferimento)
        campi.riferimento->setText(testo(famiglia.colonnaRiferimento));
    scelta(campi.pagamento, "tipo_pagamento");
    metti(campi.notePagamento, "note_pagamento");
    scelta(campi.listino, "codice_listino");

    if(campi.causale && con_trasporto()){
        scelta(campi.causale, "causale_trasporto");
        scelta(campi.aspetto, "asp_est");
        scelta(campi.vettore, "vettore");
        scelta(campi.consegna, "cons_trasp");
        scelta(campi.porto, "porto");
        metti(campi.colli, "n_colli");
        metti(campi.pesoLordo, "peso_lordo");
        metti(campi.pesoNetto, "peso_netto");
        campi.dataOra->setDateTime(dati.value("data_ora").toDateTime());
    }
}

//-------------------------------------------------------------------------
// Intestatario
//-------------------------------------------------------------------------

bool SchermataDocumento::a_fornitore() const
{
    return !campi.tipoIntestatario || campi.tipoIntestatario->currentIndex() == 1;
}

void SchermataDocumento::filtra_intestatari()
{
    if(campi.nuovoCliente)
        campi.nuovoCliente->setEnabled(!a_fornitore());
    if(campi.nuovoFornitore)
        campi.nuovoFornitore->setEnabled(a_fornitore());
    elenco_intestatari();
}

//Ogni voce porta con se' l'ID in anagrafica
QList<QPair<QVariant,QString> > SchermataDocumento::intestatari(const QString &condizione, int quanti) const
{
    const QString dove = condizione.isEmpty() ? QString() : " where "+condizione;
    QSqlQuery query = DatabaseSql::selectQueryExec((a_fornitore()
            ? "select id,ragione_sociale from fornitori"+dove
            : "select id,nome,cognome,denominazione from clienti"+dove)
            +" order by id limit "+QString::number(quanti));
    QList<QPair<QVariant,QString> > trovati;
    while(query.next()){
        QString nome = query.value(1).toString();
        if(!a_fornitore()){
            nome += " "+query.value(2).toString();
            if(nome.trimmed().isEmpty())
                nome = query.value(3).toString();
        }
        trovati << qMakePair(query.value(0), nome);
    }
    return trovati;
}

//Nella tendina stanno le prime voci; le altre si trovano scrivendo
void SchermataDocumento::elenco_intestatari()
{
    QComboBox *casella = campi.intestatario;
    casella->clear();
    for(const QPair<QVariant,QString> &voce : intestatari(QString(), 200))
        casella->addItem(voce.second, voce.first);
}

void SchermataDocumento::prepara_ricerca_intestatario()
{
    QComboBox *casella = campi.intestatario;
    if(!casella->isEditable())
        return;
    //Un nome scritto a mano non diventa una voce senza codice
    casella->setInsertPolicy(QComboBox::NoInsert);
    casella->setCompleter(nullptr);
    casella->lineEdit()->setPlaceholderText(tr("Scrivi per cercare"));

    suggerimentiNomi = new QStandardItemModel(casella);
    completatoreNomi = new QCompleter(suggerimentiNomi, casella);
    completatoreNomi->setCaseSensitivity(Qt::CaseInsensitive);
    //Le voci sono gia' quelle trovate dalla ricerca
    completatoreNomi->setCompletionMode(QCompleter::UnfilteredPopupCompletion);
    casella->lineEdit()->setCompleter(completatoreNomi);
    connect(completatoreNomi, QOverload<const QModelIndex &>::of(&QCompleter::activated), this,
            [this](const QModelIndex &scelta){
        scegli_intestatario(scelta.data(Qt::UserRole), scelta.data(Qt::DisplayRole).toString());
    });

    QTimer *attesa = new QTimer(casella);
    attesa->setSingleShot(true);
    attesa->setInterval(300);
    connect(casella->lineEdit(), &QLineEdit::textEdited, attesa, QOverload<>::of(&QTimer::start));
    connect(attesa, &QTimer::timeout, this, &SchermataDocumento::suggerisci_intestatari);
    connect(casella->lineEdit(), &QLineEdit::editingFinished, this, &SchermataDocumento::conferma_intestatario);
}

void SchermataDocumento::suggerisci_intestatari()
{
    QComboBox *casella = campi.intestatario;
    const QString scritto = casella->currentText();
    suggerimentiNomi->clear();
    if(!casella->hasFocus() || scritto.trimmed().isEmpty())
        return;
    const QStringList colonne = a_fornitore() ? QStringList{"ragione_sociale","part_iva","cod_fiscale"}
                                              : QStringList{"nome","cognome","denominazione","part_iva","cod_fisc"};
    for(const QPair<QVariant,QString> &voce : intestatari(SchedaComune::condizioneRicerca(colonne, scritto), 50)){
        QStandardItem *riga = new QStandardItem(voce.second);
        riga->setData(voce.first, Qt::UserRole);
        suggerimentiNomi->appendRow(riga);
    }
    if(suggerimentiNomi->rowCount() > 0)
        completatoreNomi->complete();
}

//Un nome scritto per intero vale come scelto; uno che non c'e' resta senza codice
void SchermataDocumento::conferma_intestatario()
{
    QComboBox *casella = campi.intestatario;
    const QString scritto = casella->currentText();
    if(scritto == casella->itemText(casella->currentIndex()))
        return;
    const QString nome = Defines::testoSql(scritto.trimmed());
    const QList<QPair<QVariant,QString> > uguali = scritto.trimmed().isEmpty()
            ? QList<QPair<QVariant,QString> >()
            : intestatari(a_fornitore() ? "ragione_sociale='"+nome+"'"
                                        : "(denominazione='"+nome+"' or trim(concat_ws(' ',nome,cognome))='"+nome+"')", 1);
    if(!uguali.isEmpty())
        scegli_intestatario(uguali.first().first, uguali.first().second);
    else{
        casella->setCurrentIndex(-1);
        casella->setEditText(scritto);
    }
}

void SchermataDocumento::mostra_intestatario()
{
    const QVariant id = campi.intestatario->currentData();
    if(!campi.ragSoc || !id.isValid())
        return;

    QSqlQuery query = DatabaseSql::selectQueryExec(
                QString("select * from %1 where id=?").arg(a_fornitore() ? "fornitori" : "clienti"),
                QVariantList() << id);
    if(!query.next())
        return;
    const QSqlRecord dati = query.record();
    auto testo = [&](const char *colonna){ return dati.value(colonna).toString(); };

    if(a_fornitore()){
        campi.ragSoc->setText(testo("ragione_sociale"));
        campi.localita->setText(testo("localita"));
        campi.provincia->setText(testo("prov"));
        campi.partitaIva->setText(testo("part_iva").isEmpty() ? testo("cod_fiscale") : testo("part_iva"));
    }
    else{
        campi.ragSoc->setText(testo("denominazione").isEmpty() ? testo("nome")+" "+testo("cognome")
                                                               : testo("denominazione"));
        campi.localita->setText(testo("comune"));
        campi.provincia->setText(testo("provincia"));
        campi.partitaIva->setText(testo("part_iva").isEmpty() ? testo("cod_fisc") : testo("part_iva"));
    }
    campi.indirizzo->setText(testo("indirizzo"));
    campi.cap->setText(testo("cap"));
    campi.telefono->setText(testo("telefono"));
    campi.fax->setText(testo("fax"));
}

void SchermataDocumento::scegli_intestatario(const QVariant &id, const QString &nome)
{
    QComboBox *casella = campi.intestatario;
    if(id.isNull()){
        scegli(casella, nome);
        return;
    }
    int voce = casella->findData(id);
    //Cliente o fornitore rinominato, o cancellato: la voce porta il nome del documento
    if(voce < 0 || casella->itemText(voce) != nome){
        voce = qMax(voce, 0);
        casella->insertItem(voce, nome, id);
    }
    casella->setCurrentIndex(voce);
}

QVariant SchermataDocumento::id_cliente() const
{
    return a_fornitore() ? QVariant() : campi.intestatario->currentData();
}

QVariant SchermataDocumento::id_fornitore() const
{
    return a_fornitore() ? campi.intestatario->currentData() : QVariant();
}

bool SchermataDocumento::ricarica_intestatari()
{
    QComboBox *casella = campi.intestatario;
    //Mentre si sta scegliendo si rimanda
    if(casella->hasFocus())
        return false;
    const QSignalBlocker blocco(casella);
    const int voce = casella->currentIndex();
    const QVariant id = casella->currentData();
    const QString nome = casella->currentText();
    elenco_intestatari();
    if(voce < 0){
        casella->setCurrentIndex(-1);
        if(casella->isEditable())
            casella->setEditText(nome);
    }
    else if(id.isValid())
        scegli_intestatario(id, nome);
    else
        scegli(casella, nome);
    return true;
}

void SchermataDocumento::nuovo_cliente()
{
    user *utente = new user(this);
    utente->setModal(true);
    utente->nuovo();
    connect(utente, SIGNAL(clienti_rel()), this, SLOT(elenco_intestatari()));
    utente->exec();
}

void SchermataDocumento::nuovo_fornitore()
{
    fornitori *fornitore = new fornitori(this);
    fornitore->setModal(true);
    fornitore->nuovo();
    connect(fornitore, SIGNAL(vis_forn()), this, SLOT(elenco_intestatari()));
    fornitore->exec();
}

//-------------------------------------------------------------------------
// Elenchi
//-------------------------------------------------------------------------

void SchermataDocumento::riempi_elenco(QComboBox *casella, const QString &query, int colonna)
{
    casella->clear();
    QSqlQuery elenco = DatabaseSql::selectQueryExec(query);
    while(elenco.next())
        casella->addItem(elenco.value(colonna).toString());

    if(casella->isEditable()){
        QCompleter *suggerimenti = new QCompleter(casella->model(), casella);
        suggerimenti->setCaseSensitivity(Qt::CaseInsensitive);
        suggerimenti->setCompletionMode(QCompleter::PopupCompletion);
        casella->setCompleter(suggerimenti);
    }
}

void SchermataDocumento::riempi_pagamenti(QComboBox *casella)
{
    casella->clear();
    QSqlQuery query = DatabaseSql::selectQueryExec(QString("select descrizione,codice from pagam order by ")
                                                   +Documenti::OrdinePagamenti);
    while(query.next())
        casella->addItem(query.value(0).toString(), query.value(1));

    if(casella->isEditable()){
        QCompleter *suggerimenti = new QCompleter(casella->model(), casella);
        suggerimenti->setCaseSensitivity(Qt::CaseInsensitive);
        suggerimenti->setCompletionMode(QCompleter::PopupCompletion);
        casella->setCompleter(suggerimenti);
    }
}

void SchermataDocumento::scegli(QComboBox *casella, const QString &testo)
{
    int voce = casella->findText(testo);
    if(voce < 0 && !testo.isEmpty()){
        casella->addItem(testo);
        voce = casella->count()-1;
    }
    casella->setCurrentIndex(voce);
    if(voce < 0 && casella->isEditable())
        casella->clearEditText();
}

//-------------------------------------------------------------------------
// Righe e totali
//-------------------------------------------------------------------------

RigheDocumento::Documento SchermataDocumento::documento() const
{
    return Documenti::righe(famiglia, numero(), annoDocumento, codiceTipo);
}

QList<Riga> SchermataDocumento::righe_presenti() const
{
    QList<Riga> righe;
    QSqlQuery query = DatabaseSql::selectQueryExec("select * from "+famiglia.articoli+" where id=? and anno_ins=?",
                                                   QVariantList() << numero() << annoDocumento);
    while(query.next())
        righe << RigheDocumento::daRecord(query.record());
    return righe;
}

void SchermataDocumento::lista_prodotti()
{
    mod_grid->setTable(famiglia.articoli);
    mod_grid->setFilter(QString("id=%1 and anno_ins=%2").arg(numero()).arg(annoDocumento));
    mod_grid->setEditStrategy(QSqlTableModel::OnManualSubmit);
    mod_grid->select();

    const QStringList titoli = { tr("Codice"), tr("Cod. Barre"), tr("Prodotto"), tr("Descrizione"),
                                 tr("Unità"), tr("Prezzo unitario"), tr("Prezzo S. IVA"), tr("Prezzo C. IVA"),
                                 tr("IVA"), tr("Quantità"), tr("Sconto"), tr("Totale") };
    for(int i = 0; i < titoli.size(); ++i)
        mod_grid->setHeaderData(i+1, Qt::Horizontal, titoli.at(i));
    mod_grid->setHeaderData(17, Qt::Horizontal, tr("Lotto"));
    mod_grid->setHeaderData(18, Qt::Horizontal, tr("Scadenza lotto"));
    mod_grid->setHeaderData(19, Qt::Horizontal, tr("Magazzino"));

    for(QTableView *griglia : {campi.griglia, campi.grigliaModificabile}){
        if(!griglia)
            continue;
        griglia->setModel(mod_grid);
        griglia->setSelectionBehavior(QAbstractItemView::SelectRows);
        griglia->setSelectionMode(QAbstractItemView::SingleSelection);
        griglia->setEditTriggers(griglia == campi.griglia ? QAbstractItemView::NoEditTriggers
                                                          : QAbstractItemView::DoubleClicked);
        griglia->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        griglia->horizontalHeader()->setStretchLastSection(true);
        griglia->setSortingEnabled(true);
        griglia->verticalHeader()->hide();
        griglia->setAlternatingRowColors(true);
        for(int colonna : colonneNascoste)
            griglia->setColumnHidden(colonna, true);
        griglia->setColumnHidden(mod_grid->fieldIndex("qta_magazzino"), true);
    }

    tot_imp_iva();
}

void SchermataDocumento::tot_imp_iva()
{
    auto valore = [](const QLineEdit *campo){ return RigheDocumento::numero(campo->text()); };
    const RigheDocumento::Totali totali = RigheDocumento::calcolaTotali(
                RigheDocumento::imponibiliPerAliquota(documento(), annoDocumento),
                valore(campi.sconto1), valore(campi.sconto2), valore(campi.sconto3),
                valore(campi.speseTrasporto)+valore(campi.speseIncasso), notaDiCredito);

    campi.imponibile->setText(QString::number(totali.imponibile,'f',2));
    campi.iva->setText(QString::number(totali.iva,'f',2));
    campi.totale->setText(QString::number(totali.totale,'f',2));
}

void SchermataDocumento::formatta_num()
{
    for(QLineEdit *campo : {campi.sconto1, campi.sconto2, campi.sconto3, campi.speseTrasporto,
                            campi.speseIncasso, campi.totale, campi.iva, campi.imponibile})
        campo->setText(QString::number(RigheDocumento::numero(campo->text()),'f',2));
}

void SchermataDocumento::apri_articolo(const QSqlRecord &riga)
{
    if(!numero_confermato())
        return;
    InserisciArticolo *finestra = new InserisciArticolo(documento(), this);
    finestra->setAttribute(Qt::WA_DeleteOnClose);
    finestra->setWindowTitle(finestra->windowTitle()+" - "+Tipi::nome(codiceTipo));
    finestra->modifica(riga);
    connect(finestra, &InserisciArticolo::salvata, this, &SchermataDocumento::lista_prodotti);
    finestra->exec();
    lista_prodotti();
}

void SchermataDocumento::modifica_riga()
{
    const QModelIndex corrente = campi.griglia->selectionModel()->currentIndex();
    if(!corrente.isValid()){
        QMessageBox::warning(this,"FabariaGest",tr("Selezionare una riga da modificare..."));
        return;
    }
    if(corrente.row() < mod_grid->rowCount())
        apri_articolo(mod_grid->record(corrente.row()));
}

void SchermataDocumento::elimina()
{
    const bool selezionata = campi.griglia->selectionModel()->currentIndex().isValid()
            || (campi.grigliaModificabile && campi.grigliaModificabile->selectionModel()->currentIndex().isValid());
    if(!selezionata){
        QMessageBox::warning(this,"FabariaGest",tr("Selezionare una riga da eliminare"));
        return;
    }
    if(QMessageBox::question(this,"FabariaGest",tr("Vuoi eliminare veramente \n il record selezionato?...."),
                             QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Ok) == QMessageBox::Ok)
        elimina_riga();
}

//Si elimina solo la riga selezionata; i dati del documento restano
void SchermataDocumento::elimina_riga()
{
    QModelIndex corrente = campi.griglia->selectionModel()->currentIndex();
    if(!corrente.isValid() && campi.grigliaModificabile)
        corrente = campi.grigliaModificabile->selectionModel()->currentIndex();
    if(!corrente.isValid() || corrente.row() >= mod_grid->rowCount())
        return;

    QStringList avvisi;
    RigheDocumento::eliminaRiga(documento(), RigheDocumento::daRecord(mod_grid->record(corrente.row())),
                                &avvisi);
    RigheDocumento::mostraAvvisi(this, avvisi);
    lista_prodotti();
}

void SchermataDocumento::importa()
{
    if(!numero_confermato())
        return;
    const QString colonne = tr("ID\nCodice articolo\nCodice a barre\nNome prodotto\nDescrizione\nUnità di misura\n"
                               "Prezzo unitario\nPrezzo senza iva\nPrezzo con iva\nAliquota IVA\n"
                               "Quantità\nSconto\nTotale\nAnno inserimento\nListino\nCategoria\n"
                               "Data inserimento\nNumero lotto\nScadenza lotto\nMagazzino\n\n\n\n"
                               "Attenzione tutte le celle\ndevono essere compilate.");
    QMessageBox box(this);
    box.setWindowTitle("FabariaGest");
    box.setText(tr("Il file excel\ndeve essere composto:\n"));
    box.setInformativeText(colonne);
    box.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    box.setDefaultButton(QMessageBox::Ok);
    if(box.exec() != QMessageBox::Ok)
        return;

    const QString file = QFileDialog::getOpenFileName(this, tr("Apri file excel"), QString(), "*.xlsx");
    if(file.isEmpty()){
        QMessageBox::warning(this,"FabariaGest",tr("Non hai aperto nesssun file"));
        return;
    }

    RigheDocumento::importaRighe(this, file, documento());
    lista_prodotti();
}

void SchermataDocumento::addRow()
{
    if(!numero_confermato())
        return;
    if(settingsManager->generalValue("Magazzino/nome",QVariant()).toString().isEmpty()){
        QMessageBox::warning(this,"FabariaGest",tr("Devi creare almeno un deposito magazzino"));
        Magazzino *magazzino = new Magazzino(this);
        magazzino->exec();
        return;
    }

    QSqlQuery unita = DatabaseSql::selectQueryExec("select unita from misura");
    QSqlQuery aliquota = DatabaseSql::selectQueryExec("select iva from aliquota");
    if(unita.next() && aliquota.next()){
        const QString oggi = QDate::currentDate().toString("yyyy/MM/dd");
        QSqlRecord riga = mod_grid->record();
        riga.setValue(0, numero());
        riga.setValue(5, unita.value(0));
        riga.setValue(9, aliquota.value(0));
        riga.setValue(13, annoDocumento);
        riga.setValue(16, oggi);
        riga.setValue(18, oggi);
        riga.setValue(19, settingsManager->generalValue("Magazzino/nome",QVariant()).toString());
        mod_grid->insertRecord(mod_grid->rowCount(), riga);
        invia_griglia();
    }
    lista_prodotti();
}

//Ricalcola gli importi della riga scelta nella griglia modificabile
void SchermataDocumento::ricalcola_griglia()
{
    if(!campi.grigliaModificabile)
        return;
    const QModelIndex corrente = campi.grigliaModificabile->selectionModel()->currentIndex();
    if(!corrente.isValid())
        return;
    const int riga = corrente.row();
    auto valore = [&](int colonna){
        return RigheDocumento::numero(mod_grid->data(mod_grid->index(riga,colonna)).toString());
    };
    //Colonne: 6 prezzo unitario, 7 imponibile, 8 prezzo con IVA, 9 IVA, 10 quantita', 11 sconto, 12 totale.
    //Si parte sempre dal prezzo unitario: confermare di nuovo la riga non cambia gli importi
    const double quantita = valore(10);
    const RigheDocumento::Importi importi = RigheDocumento::calcolaImporti(
                valore(6), qFuzzyIsNull(quantita) ? 1 : quantita, valore(9), valore(11));

    mod_grid->setData(mod_grid->index(riga,7), QString::number(importi.imponibile,'f',2));
    mod_grid->setData(mod_grid->index(riga,8), QString::number(importi.lordo,'f',2));
    mod_grid->setData(mod_grid->index(riga,12), QString::number(importi.totale,'f',2));
    tot_imp_iva();
}

bool SchermataDocumento::eventFilter(QObject *oggetto, QEvent *evento)
{
    if(campi.grigliaModificabile && oggetto == campi.grigliaModificabile->viewport()){
        //La riga della griglia si conferma con Invio o con il tasto destro
        const bool invio = evento->type() == QEvent::KeyPress
                && static_cast<QKeyEvent*>(evento)->key() == Qt::Key_Enter;
        const bool destro = evento->type() == QEvent::MouseButtonPress
                && static_cast<QMouseEvent*>(evento)->button() == Qt::RightButton;
        if(invio || destro)
            salva_riga_griglia();
    }
    return QDialog::eventFilter(oggetto, evento);
}

void SchermataDocumento::salva_riga_griglia()
{
    const QModelIndex corrente = campi.grigliaModificabile->selectionModel()->currentIndex();
    if(!corrente.isValid())
        return;
    ricalcola_griglia();

    const int riga = corrente.row();
    //Valori attualmente nel database, prima delle modifiche fatte in griglia
    const Riga precedente = RigheDocumento::daRecord(RigheDocumento::valoriSalvati(mod_grid, riga));
    Riga nuova = RigheDocumento::daRecord(mod_grid->record(riga));
    const Riga *prima = precedente.codArt.isEmpty() ? nullptr : &precedente;

    QStringList avvisi;
    nuova.qtaMagazzino = RigheDocumento::quantitaInMagazzino(documento(), nuova, prima, &avvisi);
    mod_grid->setData(mod_grid->index(riga, mod_grid->fieldIndex("qta_magazzino")), nuova.qtaMagazzino);
    if(!invia_griglia([&](){
            return RigheDocumento::aggiornaMagazzino(documento(), nuova, prima, &avvisi);
        }))
        lista_prodotti();
    RigheDocumento::mostraAvvisi(this, avvisi);
}

//Scrive le modifiche della griglia insieme a cio' che ne consegue: tutto o niente
bool SchermataDocumento::invia_griglia(const std::function<bool()> &seguito)
{
    bool salvato = false;
    QString errore;
    try{
        DatabaseSql::Transazione transazione;
        if(!mod_grid->submitAll())
            errore = tr("Errore nel database: %1").arg(mod_grid->lastError().text());
        else if(!seguito || seguito()){
            //Le righe le scrive il modello: le altre postazioni vanno avvisate da qui
            DatabaseSql::segnaModifica(famiglia.articoli);
            transazione.conferma();
            salvato = true;
        }
    }
    catch(const FabariaException &e)
    {
        Defines::segnalaErrore(e.what());
    }
    //L'avviso a transazione chiusa: le altre postazioni non aspettano che venga letto
    if(!errore.isEmpty())
        QMessageBox::warning(this,"FabariaGest",errore);
    tot_imp_iva();
    return salvato;
}

//-------------------------------------------------------------------------
// Salvataggio
//-------------------------------------------------------------------------

QList<QWidget*> SchermataDocumento::campi_mancanti() const
{
    if(campi.intestatario->currentText().isEmpty())
        return QList<QWidget*>() << campi.intestatario;
    return QList<QWidget*>();
}

QVariantMap SchermataDocumento::valori_dettaglio() const
{
    auto numerico = [](const QLineEdit *campo){ return RigheDocumento::numero(campo->text()); };

    QVariantMap valori;
    valori["data"] = campi.data->date().toString("yyyy-MM-dd");
    valori["fornitore"] = campi.intestatario->currentText();
    valori["sconto_1"] = numerico(campi.sconto1);
    valori["sconto_2"] = numerico(campi.sconto2);
    valori["sconto_3"] = numerico(campi.sconto3);
    valori["spese_trasporto"] = numerico(campi.speseTrasporto);
    valori["spese_incasso"] = numerico(campi.speseIncasso);
    valori["tipo_pagamento"] = campi.pagamento->currentText();
    valori["prezzo_s_iva"] = numerico(campi.imponibile);
    valori["iva"] = numerico(campi.iva);
    valori["totale"] = numerico(campi.totale);
    valori["codice_listino"] = campi.listino->currentText();
    valori["id_fornitore"] = id_fornitore();

    if(!campi.tipoIntestatario)
        return valori;

    valori["id_cliente"] = id_cliente();
    valori["tipo_cliente"] = campi.tipoIntestatario->currentIndex();
    valori["annotazioni"] = campi.note->toPlainText();
    valori[famiglia.colonnaRiferimento] = campi.riferimento->text();
    valori["note_pagamento"] = campi.notePagamento->text();
    valori["rag_soc"] = campi.ragSoc->text();
    valori["indirizzo"] = campi.indirizzo->text();
    valori["cap"] = campi.cap->text();
    valori["localita"] = campi.localita->text();
    valori["prov"] = campi.provincia->text();
    valori["telefono"] = campi.telefono->text();
    valori["fax"] = campi.fax->text();
    valori["piva_cfis"] = campi.partitaIva->text();

    const bool trasporto = con_trasporto();
    auto scelta = [&](const QComboBox *casella){ return trasporto ? casella->currentText() : QString(""); };
    valori["causale_trasporto"] = scelta(campi.causale);
    valori["asp_est"] = scelta(campi.aspetto);
    valori["vettore"] = scelta(campi.vettore);
    valori["cons_trasp"] = scelta(campi.consegna);
    valori["porto"] = scelta(campi.porto);
    valori["n_colli"] = trasporto ? numerico(campi.colli) : 0;
    valori["peso_lordo"] = trasporto ? numerico(campi.pesoLordo) : 0;
    valori["peso_netto"] = trasporto ? numerico(campi.pesoNetto) : 0;
    valori["data_ora"] = trasporto ? campi.dataOra->dateTime().toString("yyyy-MM-dd hh:mm:ss")
                                   : QString("0000-00-00 00:00:00");
    return valori;
}

void SchermataDocumento::inserisci()
{
    salva(true);
}

void SchermataDocumento::aggiorna()
{
    salva(false);
}

void SchermataDocumento::salva(bool nuovoDocumento)
{
    //Con la scorciatoia da tastiera il nome scritto non e' ancora stato confermato
    if(suggerimentiNomi)
        conferma_intestatario();
    if(!numero_confermato())
        return;
    const QList<QWidget*> mancanti = campi_mancanti();
    if(!mancanti.isEmpty()){
        QMessageBox box(QMessageBox::Warning, "FabariaGest", tr("Errore"), QMessageBox::Ok, this);
        box.setInformativeText(tr("Impossibile salvare il documento,\n poichè non hai inserito i dati correttamente..."));
        box.exec();
        for(QWidget *campo : mancanti)
            Tema::segnalaCampo(campo);
        return;
    }

    tot_imp_iva();
    //Vuoto se il documento non e' ancora stato salvato
    const QSqlRecord precedente = nuovoDocumento ? QSqlRecord() : dettaglio_salvato();

    QVariantMap dettaglio = valori_dettaglio();
    QVariantMap elenco;
    for(const char *colonna : {"data", "fornitore", "totale", "codice_listino", "id_fornitore"})
        elenco[colonna] = dettaglio.value(colonna);
    if(campi.tipoIntestatario)
        elenco["id_cliente"] = dettaglio.value("id_cliente");
    elenco[famiglia.colonnaTipo] = codiceTipo;

    const bool nuovoDettaglio = nuovoDocumento || !Documenti::esiste(famiglia.dettaglio, numero(), annoDocumento);
    const bool nuovoElenco = nuovoDocumento || !Documenti::esiste(famiglia.testata, numero(), annoDocumento);
    //"evaso" lo cambia solo la trasformazione del documento
    if(famiglia.evaso && nuovoElenco)
        elenco["evaso"] = "";

    QStringList avvisi;
    try{
        DatabaseSql::Transazione transazione;
        Documenti::scrivi(famiglia.dettaglio, dettaglio, numero(), annoDocumento, nuovoDettaglio);
        Documenti::scrivi(famiglia.testata, elenco, numero(), annoDocumento, nuovoElenco);
        dopo_salvataggio(precedente, &avvisi);
        if(numeroPrenotato > 0)
            Documenti::togli_sospeso(famiglia, numeroPrenotato, annoDocumento);
        transazione.conferma();
    }
    catch(const FabariaException &e)
    {
        //La finestra resta aperta, cosi' i dati si possono correggere
        Defines::segnalaErrore(e.what());
        return;
    }

    RigheDocumento::mostraAvvisi(this, avvisi);
    aggiorna_elenco();
    done(QDialog::Accepted);
}

void SchermataDocumento::dopo_salvataggio(const QSqlRecord &, QStringList *)
{
}

//-------------------------------------------------------------------------
// Chiusura
//-------------------------------------------------------------------------

bool SchermataDocumento::esiste_salvato() const
{
    return Documenti::esiste(famiglia.dettaglio, numero(), annoDocumento)
            || Documenti::esiste(famiglia.testata, numero(), annoDocumento);
}

//Anche il tasto Esc e la chiusura della finestra passano da qui
void SchermataDocumento::reject()
{
    chiudi();
}

void SchermataDocumento::chiudi()
{
    if(QMessageBox::question(this,"FabariaGest",
                             tr("Sei sicuro di voler uscire dal documento?\n I dati non verranno salvati...."),
                             QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Ok) != QMessageBox::Ok)
        return;

    numero_confermato();
    if(numero() > 0 && !esiste_salvato()){
        scarta_righe();
        scarta_dati();
    }
    QDialog::reject();
}

//Elimina le righe inserite in questa finestra e riporta le quantita' in magazzino
void SchermataDocumento::scarta_righe()
{
    QStringList daTenere = righeIniziali;
    QStringList avvisi;
    for(const Riga &riga : righe_presenti())
        if(!daTenere.removeOne(chiave(riga)))
            RigheDocumento::eliminaRiga(documento(), riga, &avvisi);

    RigheDocumento::mostraAvvisi(this, avvisi);
}

void SchermataDocumento::scarta_dati()
{
}

void SchermataDocumento::documento_cambiato()
{
}
