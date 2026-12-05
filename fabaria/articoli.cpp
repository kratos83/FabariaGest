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
#include "articoli.h"
#include "aggiornamento_elenchi.h"
#include "codice_qr.h"
#include "databasesql.h"
#include "defines.h"
#include "ean13.h"
#include "elenco_limitato.h"
#include "esportazione.h"
#include "modello_html.h"
#include "print.h"
#include "queryexception.h"
#include "righe_documento.h"
#include "scheda_comune.h"
#include "settingsmanager.h"
#include "stampa_comune.h"
#include "tabelle.h"
#include "tema.h"
#include <QCompleter>
#include <QInputDialog>
#include <QMessageBox>
#include <QPainter>
#include <QShortcut>
#include <QStringList>
#include <QVariant>
#include <QtSql/QtSql>

using namespace Defines;
using namespace DatabaseSql;
using namespace QXlsx;

//Colonne della tabella articoli
namespace {
enum { Codice, CodBarre, Nome, Descrizione, Unita, PrezzoUnitario, PrezzoSenzaIva, PrezzoConIva, Iva, Quantita,
       Sconto, Totale, Anno, Listino, Categoria, DataInserimento, NumeroLotto, ScadenzaLotto, ColonnaMagazzino };
enum { TuttiICampi, PerCodiceBarre, PerCodice, PerNome };

//Mostra il valore salvato anche se non e' piu' nell'elenco, cosi' salvando non cambia
void mostra_in_elenco(QComboBox *casella, const QString &valore)
{
    int voce = casella->findText(valore);
    if(voce < 0 && !valore.isEmpty()){
        casella->addItem(valore);
        voce = casella->count()-1;
    }
    casella->setCurrentIndex(voce);
    if(voce < 0 && casella->isEditable())
        casella->clearEditText();
}
}

articoli::articoli(QWidget *parent) : QDialog(parent), modifica(false)
{
    setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    //Premendo Invio (anche da un lettore di codici) non deve partire il primo pulsante
    for(QPushButton *pulsante : findChildren<QPushButton*>())
        pulsante->setAutoDefault(false);

    connect(prezzo_unitario,&QLineEdit::textEdited,this,&articoli::ricalcola);
    connect(quant,&QLineEdit::textEdited,this,&articoli::ricalcola);
    connect(sconto,&QLineEdit::textEdited,this,&articoli::ricalcola);
    //Solo la scelta fatta dall'utente: caricando una riga i valori salvati restano
    connect(comboBox,QOverload<int>::of(&QComboBox::activated),this,&articoli::ricalcola);
    connect(um,&QComboBox::textActivated,this,&articoli::indexComboMisura);

    connect(exit_art,&QPushButton::clicked,this,&articoli::close_art);
    exit_art->setShortcut(qApp->translate("articoli","Ctrl+E"));
    connect(del_art,&QPushButton::clicked,this,&articoli::delete_art);
    del_art->setShortcut(qApp->translate("articoli","Ctrl+D"));
    connect(agg_art,&QPushButton::clicked,this,&articoli::aggiungi);
    agg_art->setShortcut(qApp->translate("articoli","Ctrl+S"));
    connect(print_art,&QPushButton::clicked,this,&articoli::stampa);
    print_art->setShortcut(qApp->translate("articoli","Ctrl+P"));
    connect(nuovo1,&QPushButton::clicked,this,&articoli::nuovo);
    nuovo1->setShortcut(qApp->translate("articoli","Ctrl+N"));
    connect(m_iva,&QPushButton::clicked,this,&articoli::gestIva);
    connect(m_misura,&QPushButton::clicked,this,&articoli::gestMisure);
    connect(new QShortcut(QKeySequence(qApp->translate("articoli","Ctrl+F")),this),&QShortcut::activated,
            this,[this](){ cerca1->setFocus(); cerca1->selectAll(); });
    connect(new QShortcut(QKeySequence::Delete,tab_view,nullptr,nullptr,Qt::WidgetShortcut),
            &QShortcut::activated,this,&articoli::delete_art);

    //Menu del pulsante Excel
    menu = new QMenu(this);
    menu->addAction(QIcon::fromTheme("excel"),qApp->translate("articoli","Esporta in excel"),
                    this,&articoli::esporta_file_excel);
    menu->addAction(QIcon::fromTheme("excel"),qApp->translate("articoli","Esporta in csv"),
                    this,&articoli::esporta_file_csv);
    menu->addSeparator();
    menu->addAction(QIcon::fromTheme("excel"),qApp->translate("articoli","Importa da excel"),
                    this,&articoli::importa);
    export_excel->setMenu(menu);

    numero_articoli = Tabelle::riquadro(riquadri,tr("Articoli"));
    pezzi = Tabelle::riquadro(riquadri,tr("Quantità totale"));
    valore = Tabelle::riquadro(riquadri,tr("Valore senza IVA"));
    in_elenco = Tabelle::riquadro(riquadri,tr("In elenco"));

    mod_grid = new ElencoLimitato(this);
    mod_grid->setTable("articoli");
    const QStringList titoli{tr("Codice"),tr("Codice a barre"),tr("Prodotto"),tr("Descrizione"),
        tr("Unità di misura"),tr("Prezzo"),tr("Prezzo senza iva"),tr("Prezzo con iva"),tr("Iva"),
        tr("Quantità"),tr("Sconto"),tr("Totale"),tr("Anno inserimento"),tr("Listino"),tr("Categoria"),
        tr("Data inserimento"),tr("Numero lotto"),tr("Scadenza lotto"),tr("Magazzino")};
    for(int c = 0; c < titoli.size(); ++c)
        mod_grid->setHeaderData(c,Qt::Horizontal,titoli.at(c));
    tab_view->setModel(mod_grid);
    SchedaComune::preparaElenco(tab_view,{Codice,Nome,Quantita,PrezzoUnitario},{Nome});
    tab_view->horizontalHeader()->setSortIndicator(Codice,Qt::AscendingOrder);
    tab_view->setSortingEnabled(true);
    tab_view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tab_view,&QWidget::customContextMenuRequested,this,&articoli::Popup);
    SchedaComune::quandoScelta(tab_view,[this](int riga){ carica(riga); });
    SchedaComune::proporzioni(divisore,1,1);

    attesa = SchedaComune::quandoSiSmette(cerca1,[this](){ lista(); });
    connect(cerca1,&QLineEdit::returnPressed,this,&articoli::scegli_trovato);
    connect(comboBox_2,QOverload<int>::of(&QComboBox::currentIndexChanged),this,&articoli::lista);

    //Codici a barre e QR seguono quello che si scrive nella scheda
    for(QLineEdit *campo : {cod_art,art_nom,cod_barre,prezzo_unitario,numero_lotto,
                            static_cast<QLineEdit*>(scadenza_lotto)})
        connect(campo,&QLineEdit::textChanged,this,&articoli::aggiorna_codici);
    connect(comboBox,&QComboBox::currentTextChanged,this,&articoli::aggiorna_codici);
    for(QLineEdit *campo : {cod_art,art_nom,quant})
        connect(campo,&QLineEdit::textChanged,this,&articoli::aggiorna_titolo);
    connect(descrizione,&QTextEdit::textChanged,this,&articoli::aggiorna_titolo);
    connect(genera_barre,&QPushButton::clicked,this,&articoli::genera_codice);
    connect(salva_qr,&QPushButton::clicked,this,&articoli::salva_immagine_qr);
    connect(pr_bar,&QPushButton::clicked,this,&articoli::stampacodbarreart);
    connect(aggMagazzino,&QPushButton::clicked,this,&articoli::gestMagazzino);
    connect(buttonCateg,&QPushButton::clicked,this,&articoli::gestCategoria);
    connect(buttonListino,&QPushButton::clicked,this,&articoli::gestListino);

    combo_iva();
    combo_um();
    combo_categ();
    comboMagazzino();
    comboListino();
    lista();
    nuovo();
    //Giacenze e articoli cambiati da altre postazioni compaiono da soli
    AggiornamentoElenchi::elenco(tab_view,{"articoli"},[this](){ lista(); });
}

void articoli::close_art() {
    close();
}

void articoli::mostra_lotto(const QString &unita)
{
    const bool lotto = unita == qApp->translate("articoli","Lotto") || unita == qApp->translate("articoli","lto")
                       || unita == qApp->translate("articoli","lotto") || unita == qApp->translate("articoli","lt");
    label_lotto->setVisible(lotto);
    scadenza_lotto->setVisible(lotto);
    label_nlotto->setVisible(lotto);
    numero_lotto->setVisible(lotto);
}

void articoli::indexComboMisura(const QString &combo)
{
    mostra_lotto(combo);
    if(combo == qApp->translate("articoli","Lotto") || combo == qApp->translate("articoli","lto") 
    || combo == qApp->translate("articoli","lotto") || combo == qApp->translate("articoli","lt"))
    {
        bool ok;
        QString text = QInputDialog::getText(this, qApp->translate("articoli","Inserisci numero lotto"),
                                             qApp->translate("articoli","Inserisci numero lotto"), QLineEdit::Normal,
                                             "", &ok);
        if (ok && !text.isEmpty()) {
            numero_lotto->setText(text);
            bool m_ok;
            QString m_text = QInputDialog::getText(this, qApp->translate("articoli","Inserisci le quantità"),
                                                   qApp->translate("articoli","Quante sono le quantità?"), QLineEdit::Normal,
                                                   "", &m_ok);
            double qt = m_text.toDouble();
            quant->setText(QString::number(qt));
        }
    }
    else if(combo == qApp->translate("articoli","bc") || combo == qApp->translate("articoli","bancale") || combo == qApp->translate("articoli","Bancale"))
    {
        bool ok;
        QString text = QInputDialog::getText(this, qApp->translate("articoli","Inserisci le quantità in un bancale"),
                                             qApp->translate("articoli","Quanti pacchi ci sono in un bancale?"), QLineEdit::Normal,
                                             "", &ok);
        if (ok && !text.isEmpty()) {
            double totale = 0;
            double pc = text.toDouble();
            bool m_ok;
            QString m_text = QInputDialog::getText(this, qApp->translate("articoli","Inserisci le quantità in un pacco"),
                                                   qApp->translate("articoli","Quante quantità ci sono in pacco?"), QLineEdit::Normal,
                                                   "", &m_ok);
            double qt = m_text.toDouble();
            totale = pc * qt;
            quant->setText(QString::number(totale));
        }
    }
    else if(combo == qApp->translate("articoli","pc") || combo == qApp->translate("articoli","pacchi") || combo == qApp->translate("articoli","Pacchi"))
    {
        bool m_ok;
        QString m_text = QInputDialog::getText(this, qApp->translate("articoli","Inserisci le quantità in un pacco"),
                                               qApp->translate("articoli","Quante quantità ci sono in pacco?"), QLineEdit::Normal,
                                               "", &m_ok);
        double qt = m_text.toDouble();
        quant->setText(QString::number(qt));
    }
}

void articoli::gestIva()
{
    mIva = new iva(this);
    mIva->nuovo();
    connect(mIva,SIGNAL(add_iva()),this,SLOT(combo_iva()));
    mIva->exec();
}

void articoli::gestMisure()
{
    mMisure = new misure(this);
    mMisure->nuovo();
    connect(mMisure,SIGNAL(add_misure()),this,SLOT(combo_um()));
    mMisure->exec();
}

void articoli::gestMagazzino()
{
    mMagazzino = new Magazzino(this);
    mMagazzino->nuovo();
    connect(mMagazzino,SIGNAL(add_magazzino()),this,SLOT(comboMagazzino()));
    mMagazzino->exec();
}

void articoli::gestCategoria()
{
    mCategoria = new porto(this);
    mCategoria->nuovo();
    connect(mCategoria,SIGNAL(add_categoria()),this,SLOT(combo_categ()));
    mCategoria->exec();
}

void articoli::gestListino()
{
    mListino = new listino(this);
    mListino->nuovo();
    connect(mListino,SIGNAL(add_listino()),this,SLOT(comboListino()));
    mListino->exec();
}

void articoli::lista()
{
    //La scheda aperta resta quella, anche se l'elenco cambia
    const QString scritto = cerca1->text();
    const QString daScheda = CodiceQr::codice_da_scheda(scritto);
    QString veloce, condizione;
    if(!daScheda.isEmpty())
        //Letto un QR: si cerca esattamente quell'articolo
        condizione = "cod_articolo='"+Defines::testoSql(daScheda)+"'";
    else{
        //Le colonne dell'indice a parole degli articoli
        const QStringList indicizzate{"cod_articolo","codbarre","nome_articolo","descrizione","categoria"};
        QStringList colonne = indicizzate;
        if(comboBox_2->currentIndex() == PerCodiceBarre)
            colonne = QStringList{"codbarre"};
        else if(comboBox_2->currentIndex() == PerCodice)
            colonne = QStringList{"cod_articolo"};
        else if(comboBox_2->currentIndex() == PerNome)
            colonne = QStringList{"nome_articolo"};
        condizione = SchedaComune::condizioneRicerca(colonne,scritto);
        veloce = SchedaComune::condizioneParole(indicizzate,colonne,scritto);
    }
    mod_grid->filtra(veloce,condizione);
    somma();
    if(modifica)
        seleziona_corrente();
}

void articoli::seleziona_corrente()
{
    const QSignalBlocker blocco(tab_view->selectionModel());
    SchedaComune::seleziona(tab_view,Codice,codice_caricato);
    tab_view->viewport()->update();
}

//Invio nella ricerca (lo manda anche il lettore): se l'articolo e' uno solo si apre
void articoli::scegli_trovato()
{
    //L'Invio puo' arrivare prima che la ricerca sia partita
    if(attesa->isActive()){
        attesa->stop();
        lista();
    }
    const QString scritto = cerca1->text().trimmed();
    if(scritto.isEmpty())
        return;
    //Il codice esatto vale anche quando e' oltre le righe mostrate
    QString codice;
    QSqlQuery esatto = selectQueryExec("select cod_articolo from articoli where cod_articolo=? or codbarre=? limit 1",
                                       QVariantList() << scritto << scritto);
    if(esatto.next())
        codice = esatto.value(0).toString();
    else if(mod_grid->rowCount() == 1)
        codice = mod_grid->record(0).value("cod_articolo").toString();
    else
        return;
    mostra(SchedaComune::rigaSalvata("articoli","cod_articolo",codice));
    seleziona_corrente();
    //Il prossimo codice letto sostituisce questo
    cerca1->selectAll();
}

void articoli::somma()
{
    //I totali leggono tutti gli articoli: si rifanno solo quando sono cambiati
    const QString ora = DatabaseSql::impronta({"articoli"});
    if(!totali_letti || ora != impronta_totali){
        QSqlQuery query = selectQueryExec("select count(*),coalesce(sum(quantita),0),"
                                          "coalesce(sum(prezzo_unitario*quantita),0) from articoli");
        if(query.next()){
            numero_articoli->setText(query.value(0).toString());
            pezzi->setText(StampaComune::numero(query.value(1)));
            valore->setText(StampaComune::euro(query.value(2)));
            impronta_totali = ora;
            totali_letti = true;
        }
    }
    in_elenco->setText(mod_grid->inElenco(!cerca1->text().trimmed().isEmpty()));
}

void articoli::nuovo()
{
    modifica = false;
    codice_caricato.clear();
    rilascia_barre();
    clearText();
    cod_art->setReadOnly(false);
    tab_view->selectionModel()->clear();
    tabWidget->setCurrentIndex(0);
    del_art->setEnabled(false);
    aggiorna_titolo();
    aggiorna_codici();
    cod_art->setFocus();
}

void articoli::clearText()
{
    for(QLineEdit *campo : {cod_art,cod_barre,art_nom,quant,numero_lotto})
        campo->clear();
    descrizione->clear();
    setImporti();
    scadenza_lotto->setText(QDate::currentDate().toString("dd/MM/yyyy"));
    comboBox->setCurrentIndex(0);
    um->setCurrentIndex(0);
    categ->setCurrentIndex(0);
    list_listino->setCurrentIndex(0);
    //Un articolo nuovo parte dal magazzino predefinito
    mostra_in_elenco(comboBoxMagazzino, settingsManager->generalValue("Magazzino/nome").toString());
    mostra_in_elenco(categ, "");
    mostra_in_elenco(list_listino, "");
    mostra_lotto(um->currentText());
}

void articoli::carica(int riga)
{
    mostra(mod_grid->record(riga));
}

void articoli::mostra(const QSqlRecord &elencata)
{
    //Si rilegge dal database: l'elenco puo' essere di qualche secondo prima
    letta = SchedaComune::rigaSalvata("articoli","cod_articolo",elencata.value("cod_articolo"));
    const QSqlRecord r = letta.isEmpty() ? elencata : letta;
    auto testo = [&](const char *colonna){ return r.value(colonna).toString(); };

    modifica = true;
    rilascia_barre();
    codice_caricato = testo("cod_articolo");
    cod_art->setText(codice_caricato);
    //Il codice identifica l'articolo: per un codice diverso si crea un articolo nuovo
    cod_art->setReadOnly(true);
    cod_barre->setText(testo("codbarre").trimmed());
    art_nom->setText(testo("nome_articolo"));
    descrizione->setPlainText(testo("descrizione"));
    mostra_in_elenco(um,testo("unita"));
    mostra_lotto(um->currentText());
    prezzo_unitario->setText(testo("prezzo_unitario"));
    p_s_iva->setText(testo("prezzo_s_iva"));
    p_c_iva->setText(testo("prezzo_c_iva"));
    //L'aliquota salvata come 22.00 nell'elenco compare come 22
    mostra_in_elenco(comboBox,QString::number(r.value("iva").toDouble()));
    quant->setText(testo("quantita"));
    sconto->setText(testo("sconto"));
    totale->setText(testo("totale"));
    mostra_in_elenco(list_listino,testo("codice_listino"));
    mostra_in_elenco(categ,testo("categoria"));
    numero_lotto->setText(testo("numero_lotto"));
    scadenza_lotto->setText(r.value("data_lotto").toDate().toString("dd/MM/yyyy"));
    del_art->setEnabled(true);
    mostra_in_elenco(comboBoxMagazzino, testo("addMagazzino"));
    mostra_in_elenco(categ, testo("categoria"));
    mostra_in_elenco(list_listino, testo("codice_listino"));
    aggiorna_titolo();
}

void articoli::aggiorna_titolo()
{
    const QString nome = art_nom->text().trimmed();
    if(modifica)
        titolo_scheda->setText(nome);
    else
        titolo_scheda->setText(nome.isEmpty() ? tr("Nuovo articolo") : tr("Nuovo articolo: %1").arg(nome));
}

void articoli::combo_iva()
{
    const QString scelta = comboBox->currentText();
    comboBox->clear();
    const QStringList list = selectQueryWhile("select iva from aliquota",0);
    QCompleter *complete = new QCompleter(list,comboBox);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    complete->setCompletionMode(QCompleter::PopupCompletion);
    comboBox->setCompleter(complete);
    comboBox->addItems(list);
    if(!scelta.isEmpty())
        comboBox->setCurrentText(scelta);
}

void articoli::combo_um()
{
    um->clear();
    QStringList lista;
    lista = selectQueryWhile("select unita from misura",0);
    QCompleter *complete = new QCompleter(lista,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    complete->setCompletionMode(QCompleter::PopupCompletion);
    complete->setModel(um->model());
    um->setCompleter(complete);
    um->addItems(lista);
}

void articoli::combo_categ()
{
    const QString scelta = categ->currentText();
    categ->clear();
    QStringList lista;
    lista = selectQueryWhile("select tipo_categ from categoria",0);
    QCompleter *complete = new QCompleter(lista,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    complete->setCompletionMode(QCompleter::PopupCompletion);
    complete->setModel(categ->model());
    categ->setCompleter(complete);
    categ->addItems(lista);
    const int voce = categ->findText(scelta);
    if(voce >= 0)
        categ->setCurrentIndex(voce);
}

//Visualizzazione magazzino: se l'articolo e' 
//in un magazzino diverso da quello di default si segnala
void articoli::comboMagazzino()
{
    const QString magazzino = settingsManager->generalValue("Magazzino/nome").toString();
    const QString articoloMagazzino = selectQueryWhile("select addMagazzino from articoli where cod_articolo='"+Defines::testoSql(cod_art->text().trimmed())+"'",0).value(0);
    if(!articoloMagazzino.isEmpty() && articoloMagazzino != magazzino){
        QMessageBox::information(this,"FabariaGest",qApp->translate("articoli","L'articolo è registrato in un magazzino diverso da quello di default: %1").arg(articoloMagazzino));
    }
    QSqlQuery query = selectQueryExec("select descrizione from magazzino order by descrizione");
    const QString scelta = comboBoxMagazzino->currentText();
    comboBoxMagazzino->clear();
    while(query.next())
        comboBoxMagazzino->addItem(query.value(0).toString());
    const int voce = comboBoxMagazzino->findText(scelta);
    if(voce >= 0)
        comboBoxMagazzino->setCurrentIndex(voce);
}

void articoli::comboListino()
{
    const QString scelta = list_listino->currentText();
    list_listino->clear();
    QStringList lista;
    lista = selectQueryWhile("select descrizione from tipo_listino",0);
    QCompleter *complete = new QCompleter(lista,this);
    complete->setCaseSensitivity(Qt::CaseInsensitive);
    complete->setCompletionMode(QCompleter::PopupCompletion);
    complete->setModel(list_listino->model());
    list_listino->setCompleter(complete);
    list_listino->addItems(lista);
    const int voce = list_listino->findText(scelta);
    if(voce >= 0)
        list_listino->setCurrentIndex(voce);
}

void articoli::ricalcola()
{
    const RigheDocumento::Importi importi = RigheDocumento::calcolaImporti(
                RigheDocumento::numero(prezzo_unitario->text()), RigheDocumento::numero(quant->text()),
                RigheDocumento::numero(comboBox->currentText()), RigheDocumento::numero(sconto->text()));

    p_s_iva->setText(QString::number(importi.imponibile,'f',2));
    p_c_iva->setText(QString::number(importi.totale,'f',2));
    totale->setText(QString::number(importi.totale,'f',2));
}

//Salva la scheda: un articolo nuovo si aggiunge, uno scelto dall'elenco si aggiorna
void articoli::aggiungi()
{
    if(cod_art->text().trimmed().isEmpty() || art_nom->text().isEmpty() || descrizione->toPlainText().isEmpty()
            || quant->text().isEmpty()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("articoli","Inserisci prima i dati correttamente"));
        Tema::segnalaCampo(cod_art, cod_art->text().trimmed().isEmpty());
        Tema::segnalaCampo(art_nom, art_nom->text().isEmpty());
        Tema::segnalaCampo(descrizione, descrizione->toPlainText().isEmpty());
        Tema::segnalaCampo(quant, quant->text().isEmpty());
        return;
    }
    //Imposto il magazzino
    if(comboBoxMagazzino->currentText().isEmpty()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("articoli","Seleziona il magazzino di appartenenza"));
        Tema::segnalaCampo(comboBoxMagazzino, comboBoxMagazzino->currentText().isEmpty());
        return;
    }
    //Imposto la categoria
    if(categ->currentText().isEmpty()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("articoli","Seleziona la categoria di appartenenza"));
        Tema::segnalaCampo(categ, categ->currentText().isEmpty());
        return;
    }
    //Imposto il listino
    if(list_listino->currentText().isEmpty()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("articoli","Seleziona il listino di appartenenza"));
        Tema::segnalaCampo(list_listino, list_listino->currentText().isEmpty());
        return;
    }

    //Anche una vendita su un'altra postazione cambia l'articolo: la quantita' non va persa
    if(modifica && !SchedaComune::puoSalvare(this,"articoli","cod_articolo",codice_caricato,letta))
        return;

    auto numero = [](const QString &testo){ return RigheDocumento::numero(testo); };
    const QDate scadenza = RigheDocumento::leggiData(scadenza_lotto->text());
    const QVariantList dati{cod_barre->text(),art_nom->text(),descrizione->toPlainText(),um->currentText(),
        numero(prezzo_unitario->text()),numero(p_s_iva->text()),numero(p_c_iva->text()),
        numero(comboBox->currentText()),numero(quant->text()),numero(sconto->text()),numero(totale->text()),
        QDate::currentDate().year(),list_listino->currentText(),categ->currentText(),QDate::currentDate(),
        numero_lotto->text(),scadenza.isValid() ? QVariant(scadenza) : QVariant(QVariant::Date),
        comboBoxMagazzino->currentText()};
    const QString codice = modifica ? codice_caricato : cod_art->text();
    try{
        if(modifica)
            updateQuery("UPDATE articoli SET codbarre=?,nome_articolo=?,descrizione=?,unita=?,prezzo_unitario=?,"
                        "prezzo_s_iva=?,prezzo_c_iva=?,iva=?,quantita=?,sconto=?,totale=?,anno_ins=?,"
                        "codice_listino=?,categoria=?,data_insert=?,numero_lotto=?,data_lotto=?,addMagazzino=? "
                        "WHERE cod_articolo=?","articoli",QVariantList(dati) << codice);
        else
            insertQuery("INSERT INTO articoli(codbarre,nome_articolo,descrizione,unita,prezzo_unitario,"
                        "prezzo_s_iva,prezzo_c_iva,iva,quantita,sconto,totale,anno_ins,codice_listino,categoria,"
                        "data_insert,numero_lotto,data_lotto,addMagazzino,cod_articolo) "
                        "VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)","articoli",QVariantList(dati) << codice);
    }
    catch(const FabariaException &e){
        //Messaggio all'utente; i dati restano nella scheda
        Defines::segnalaErrore(e.what());
        return;
    }
    modifica = false;
    rilascia_barre();
    lista();
    //La scheda salvata resta aperta, anche se non e' fra le righe mostrate
    const QSqlRecord registrato = SchedaComune::rigaSalvata("articoli","cod_articolo",codice);
    if(registrato.isEmpty())
        nuovo();
    else{
        mostra(registrato);
        seleziona_corrente();
    }
    emit article_prod();
}

void articoli::delete_art()
{
    if(!Accesso::consenti(this, "elimina.articoli"))
        return;
    if(!modifica){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("articoli","Selezionare una riga da eliminare..."));
        return;
    }
    if(QMessageBox::question(this,"FabariaGest",tr("Eliminare l'articolo \"%1\"?").arg(titolo_scheda->text()),
                             QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes)
        return;
    try{
        eliminaQuery("DELETE FROM articoli WHERE cod_articolo=?","articoli",QVariantList() << codice_caricato);
    }
    catch(const FabariaException &e){
        Defines::segnalaErrore(e.what());
        return;
    }
    modifica = false;
    lista();
    nuovo();
    emit article_prod();
}

//-------------------------------------------------------------------------
// Codice a barre e QR code
//-------------------------------------------------------------------------

QString articoli::testo_qr_scheda() const
{
    CodiceQr::Articolo a;
    a.codice = cod_art->text();
    a.nome = art_nom->text();
    a.prezzo = prezzo_con_iva();
    a.lotto = numero_lotto->text();
    a.scadenza = RigheDocumento::leggiData(scadenza_lotto->text());
    return CodiceQr::scheda(a);
}

//Prezzo di un pezzo, IVA compresa: e' quello che compare su QR ed etichette
double articoli::prezzo_con_iva() const
{
    const double netto = RigheDocumento::numero(prezzo_unitario->text());
    return qRound64(netto*(100+RigheDocumento::numero(comboBox->currentText())))/100.0;
}

void articoli::aggiorna_codici()
{
    //Codice a barre
    const QString barre = cod_barre->text().trimmed();
    EAN13 ean;
    const QImage disegno = ean.immagine(barre);
    QString stato;
    if(!disegno.isNull()){
        stato = barre.length() == 13 ? tr("Codice EAN13 valido")
                                     : tr("Codice EAN13 valido; con la cifra di controllo: %1").arg(ean.numero());
        //Sotto le barre le cifre, come sull'etichetta
        QPixmap figura(disegno.width(),disegno.height()+28);
        figura.fill(Qt::white);
        QPainter pittore(&figura);
        pittore.drawImage(0,0,disegno);
        QFont carattere = font();
        carattere.setPixelSize(20);
        pittore.setFont(carattere);
        pittore.setPen(Qt::black);
        pittore.drawText(QRect(0,disegno.height(),figura.width(),26),Qt::AlignCenter,ean.numero());
        pittore.end();
        anteprima_barre->setPixmap(figura.scaledToHeight(110,Qt::SmoothTransformation));
    }
    else{
        if(barre.isEmpty())
            stato.clear();
        else if(barre.length() == 13 && QRegularExpression("^[0-9]{13}$").match(barre).hasMatch()){
            ean.immagine(barre.left(12));
            stato = tr("Cifra di controllo errata: quella corretta è %1").arg(ean.numero().right(1));
        }
        else
            stato = tr("Non è un codice EAN13 (12 o 13 cifre): non si può disegnare");
        anteprima_barre->setPixmap(QPixmap());
        anteprima_barre->setText(barre.isEmpty() ? tr("Nessun codice a barre") : stato);
    }
    stato_barre->setText(stato);
    stato_barre->setVisible(!stato.isEmpty());
    Tema::segnalaCampo(cod_barre, !barre.isEmpty() && disegno.isNull());

    //QR code
    const QString scheda = testo_qr_scheda();
    const QImage qr = CodiceQr::immagine(scheda);
    if(qr.isNull()){
        anteprima_qr->setPixmap(QPixmap());
        anteprima_qr->setText(scheda.isEmpty() ? tr("Scrivi il codice prodotto per avere il QR code")
                                               : tr("Testo troppo lungo per un QR code"));
    }
    else
        anteprima_qr->setPixmap(QPixmap::fromImage(qr).scaled(200,200,Qt::KeepAspectRatio));
    testo_qr->setText(scheda);
    salva_qr->setEnabled(!qr.isNull());
    pr_bar->setEnabled(!qr.isNull() || !disegno.isNull());
}

//Codice EAN13 per uso interno: inizia con 20 e deriva, se possibile, dal codice prodotto
void articoli::genera_codice()
{
    if(!cod_barre->text().trimmed().isEmpty()
            && QMessageBox::question(this,"FabariaGest",tr("Sostituire il codice a barre presente?"),
                                     QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes)
        return;
    auto libero = [this](const QString &base){
        return !selectQueryExec("select 1 from articoli where codbarre like ? and cod_articolo<>?",
                                QVariantList() << base+"%" << (modifica ? codice_caricato : QString(""))).next();
    };
    //Il codice generato si riserva: un'altra postazione ne riceve uno diverso
    auto riserva = [this,libero](const QString &base){
        if(base == barre_riservate)
            return libero(base);
        if(!DatabaseSql::blocca("codbarre."+base))
            return false;
        if(!libero(base)){
            DatabaseSql::sblocca("codbarre."+base);
            return false;
        }
        rilascia_barre();
        barre_riservate = base;
        return true;
    };
    bool numerico = false;
    qulonglong numero = cod_art->text().toULongLong(&numerico);
    QString base = QString("20%1").arg(numero,10,10,QChar('0'));
    if(!numerico || base.length() != 12 || !riserva(base)){
        //Si riparte dall'ultimo di questa serie, senza provare uno per uno quelli gia' dati
        QSqlQuery ultimo = selectQueryExec("select codbarre from articoli where codbarre like '29%' "
                                           "order by codbarre desc limit 1");
        numero = ultimo.next() ? ultimo.value(0).toString().mid(2,10).toULongLong() : 0;
        if(numero >= 9999999999ULL)
            numero = 0;
        do
            base = QString("29%1").arg(++numero,10,10,QChar('0'));
        while(!riserva(base));
    }
    EAN13 ean;
    ean.immagine(base);
    cod_barre->setText(ean.numero());
}

void articoli::salva_immagine_qr()
{
    QString file = QFileDialog::getSaveFileName(this,tr("Salva immagine QR"),"qr_"+cod_art->text()+".png",
                                                tr("Immagini PNG (*.png)"));
    if(file.isEmpty())
        return;
    if(!file.endsWith(".png",Qt::CaseInsensitive))
        file += ".png";
    if(!CodiceQr::immagine(testo_qr_scheda(),12).save(file,"PNG"))
        Defines::segnalaErrore(tr("Immagine non salvata"));
}

void articoli::stampacodbarreart()
{
    Stampe::Etichetta etichetta;
    etichetta.nome = art_nom->text();
    etichetta.prezzo = StampaComune::euro(prezzo_con_iva());
    if(etichetta_barre->isChecked())
        etichetta.codiceBarre = cod_barre->text().trimmed();
    if(etichetta_qr->isChecked())
        etichetta.testoQr = testo_qr_scheda();

    QString errore;
    const QString html = Stampe::html_etichette(etichetta,copie->value(),&errore);
    if(html.isEmpty()){
        Defines::segnalaErrore(errore);
        return;
    }
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer,this);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(qApp->translate("articoli","Anteprima di stampa."));
    connect(&preview,&QPrintPreviewDialog::paintRequested,this,[html](QPrinter *p){
        ModelloHtml::stampa(p,html);
    });
    preview.exec();
}

void articoli::stampa()
{
    Esportazione::anteprima(this, mod_grid, qApp->translate("articoli","Anteprima di stampa."),
                            [](QPrinter *p, ElencoLimitato *righe){
        Stampe stampe;
        stampe.stampa_articoli(p, righe);
    });
}

void articoli::Popup(const QPoint &pt)
{
    QMenu scelte(this);
    scelte.addAction(QIcon::fromTheme("nuovo"),qApp->translate("articoli","Nuovo"),this,&articoli::nuovo);
    QAction *rimuovi = scelte.addAction(QIcon::fromTheme("elimina"),qApp->translate("articoli","Elimina"),
                                        this,&articoli::delete_art);
    rimuovi->setEnabled(modifica);
    scelte.addSeparator();
    scelte.addAction(QIcon::fromTheme("stampa"),qApp->translate("articoli","Stampa"),this,&articoli::stampa);
    scelte.exec(tab_view->viewport()->mapToGlobal(pt));
}

void articoli::esporta_file_excel()
{
    Esportazione::excel(this, mod_grid, Esportazione::titoli(mod_grid));
}

void articoli::esporta_file_csv()
{
    QList<int> colonne;
    for(int c = 0; c < mod_grid->columnCount(); ++c)
        colonne << c;
    Esportazione::csv(this, mod_grid, colonne, Esportazione::titoli(mod_grid));
}

void articoli::importa()
{
    if(!Accesso::consenti(this, "modifica.articoli"))
        return;
    QString testo = qApp->translate("articoli","ID\nCodice a barre\nNome prodotto\nDescrizione\nUnità di misura\n"
                                    "Prezzo unitario\nPrezzo senza iva\nPrezzo con iva\nAliquota IVA\n"
                                    "Quantità\nSconto\nTotale\nAnno inserimento\nListino\nCategoria\n"
                                    "Data inserimento\nNumero lotto\nScadenza lotto\nMagazzino\n\n\n\nAttenzione tutte le celle\ndevono essere compilate.");
    QMessageBox *box= new QMessageBox(this);
    box->setWindowTitle(qApp->translate("articoli","FabariaGest"));
    box->setText(qApp->translate("articoli","Il file excel\ndeve essere composto:\n"));
    box->setInformativeText(testo);
    box->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    box->setDefaultButton(QMessageBox::Ok);
    int ret = box->exec();
    switch(ret) {
    case QMessageBox::Ok:
        //Open file excel
        importa_file_excel();
        box->close();
        break;
    case QMessageBox::Cancel:
        //Close
        box->close();
        break;
    }
}

void articoli::importa_file_excel()
{
    const QString filePath = QFileDialog::getOpenFileName(this, qApp->translate("articoli","Apri file excel"), QString(), "*.xlsx");
    if(filePath.isEmpty()){
        QMessageBox::warning(this,"FabariaGest",qApp->translate("articoli","Non hai aperto nesssun file"));
        return;
    }
    RigheDocumento::importaArticoli(this, filePath);
    lista();
}

void articoli::setImporti()
{
    prezzo_unitario->setText("0.00");
    sconto->setText("0.00");
    p_s_iva->setText("0.00");
    p_c_iva->setText("0.00");
    totale->setText("0.00");
}

articoli::~articoli()
{
    rilascia_barre();
}

void articoli::rilascia_barre()
{
    if(!barre_riservate.isEmpty())
        DatabaseSql::sblocca("codbarre."+barre_riservate);
    barre_riservate.clear();
}
