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
#include "inserisci_articolo.h"
#include "codice_qr.h"
#include "databasesql.h"

#include <QCompleter>
#include <QDate>
#include <QDoubleValidator>
#include <QInputDialog>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlRecord>

InserisciArticolo::InserisciArticolo(const RigheDocumento::Documento &documento, QWidget *parent) :
    QDialog(parent),
    documento(documento)
{
    setupUi(this);
    setWindowTitle(tr("Inserisci articoli"));

    for(QLineEdit *campo : {prezzo_unitario, p_s_iva, p_c_iva, totale, sconto})
        campo->setValidator(new QDoubleValidator(-9999999999.99, 9999999999.99, 5, campo));
    for(QLineEdit *campo : {p_s_iva, p_c_iva, totale})
        campo->setText("0.00");

    riempi_elenco(comboBox, "select iva from aliquota");
    riempi_elenco(um, "select unita from misura");
    riempi_elenco(categ, "select tipo_categ from categoria");
    riempi_elenco(tipo_listino, "select descrizione from tipo_listino");

    mostra_lotto(false);
    data_lotto->setText(QDate::currentDate().toString("dd/MM/yyyy"));

    connect(prezzo_unitario, &QLineEdit::textEdited, this, &InserisciArticolo::ricalcola);
    connect(quant, &QLineEdit::textEdited, this, &InserisciArticolo::ricalcola);
    connect(sconto, &QLineEdit::textEdited, this, &InserisciArticolo::ricalcola);
    //Solo la scelta fatta dall'utente: caricando una riga i valori salvati restano
    connect(comboBox, QOverload<int>::of(&QComboBox::activated), this, &InserisciArticolo::ricalcola);
    connect(cod_art, &QLineEdit::textChanged, this, &InserisciArticolo::cerca_codart);
    connect(um, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](){ indexComboMisura(um->currentText()); });

    //Invio, mandato anche dai lettori di codici, non deve premere un pulsante
    for(QPushButton *pulsante : findChildren<QPushButton*>())
        pulsante->setAutoDefault(false);
    cod_art->setPlaceholderText(tr("Codice, o leggi il QR"));
    cod_barre->setPlaceholderText(tr("Leggi il codice a barre"));
    connect(cod_art, &QLineEdit::returnPressed, this, &InserisciArticolo::leggi_qr);
    connect(cod_barre, &QLineEdit::returnPressed, this, &InserisciArticolo::leggi_codice_barre);

    connect(exit_art, &QPushButton::clicked, this, &QDialog::close);
    exit_art->setShortcut(tr("Ctrl+E"));
    connect(agg_art, &QPushButton::clicked, this, &InserisciArticolo::inserisci);
    agg_art->setShortcut(tr("Ctrl+S"));
    connect(aggiorna, &QPushButton::clicked, this, &InserisciArticolo::aggiorna_riga);
    aggiorna->setShortcut(tr("Ctrl+U"));
}

void InserisciArticolo::riempi_elenco(QComboBox *casella, const QString &query)
{
    QStringList voci;
    QSqlQuery elenco = DatabaseSql::selectQueryExec(query);
    while(elenco.next())
        voci << elenco.value(0).toString();

    casella->addItems(voci);
    QCompleter *suggerimenti = new QCompleter(casella->model(), casella);
    suggerimenti->setCaseSensitivity(Qt::CaseInsensitive);
    suggerimenti->setCompletionMode(QCompleter::PopupCompletion);
    casella->setCompleter(suggerimenti);
}

void InserisciArticolo::mostra_lotto(bool visibile)
{
    label_slotto->setVisible(visibile);
    data_lotto->setVisible(visibile);
    label_nlotto->setVisible(visibile);
    numero_lotto->setVisible(visibile);
}

//Le unita' a lotto, bancale e pacco chiedono come calcolare la quantita'
void InserisciArticolo::indexComboMisura(const QString &unita)
{
    const bool lotto = unita == tr("Lotto") || unita == tr("lto") || unita == tr("lotto");
    const bool bancale = unita == tr("bc") || unita == tr("bancale") || unita == tr("Bancale");
    const bool pacchi = unita == tr("pc") || unita == tr("pacchi") || unita == tr("Pacchi");
    mostra_lotto(lotto);

    auto chiedi = [this](const QString &domanda, bool *confermato){
        return QInputDialog::getText(this, domanda, domanda, QLineEdit::Normal, QString(), confermato);
    };
    bool ok = false;
    if(lotto){
        const QString numero = chiedi(tr("Inserisci numero lotto"), &ok);
        if(ok && !numero.isEmpty()){
            numero_lotto->setText(numero);
            const QString quantita = chiedi(tr("Quante sono le quantità?"), &ok);
            quant->setText(QString::number(quantita.toDouble()));
        }
    }
    else if(bancale){
        const QString pacchiPerBancale = chiedi(tr("Quanti pacchi ci sono in un bancale?"), &ok);
        if(ok && !pacchiPerBancale.isEmpty()){
            const QString perPacco = chiedi(tr("Quante quantità ci sono in pacco?"), &ok);
            quant->setText(QString::number(pacchiPerBancale.toDouble() * perPacco.toDouble()));
        }
    }
    else if(pacchi){
        const QString quantita = chiedi(tr("Quante quantità ci sono in pacco?"), &ok);
        quant->setText(QString::number(quantita.toDouble()));
    }
}

void InserisciArticolo::carica(const QSqlQuery &articolo)
{
    const QSqlRecord r = articolo.record();
    auto campo = [&](const char *nome){ return r.value(nome).toString(); };

    cod_barre->setText(campo("codbarre"));
    art_nom->setText(campo("nome_articolo"));
    descrizione->setText(campo("descrizione"));
    um->setCurrentText(campo("unita"));
    prezzo_unitario->setText(campo("prezzo_unitario"));
    p_s_iva->setText(campo("prezzo_s_iva"));
    p_c_iva->setText(campo("prezzo_c_iva"));
    comboBox->setCurrentText(campo("iva"));
    quant->setText(campo("quantita"));
    sconto->setText(campo("sconto"));
    totale->setText(campo("totale"));
    categ->setCurrentText(campo("categoria"));
    tipo_listino->setCurrentText(campo("codice_listino"));
    numero_lotto->setText(campo("numero_lotto"));
    data_lotto->setText(campo("data_lotto"));
}

//Nessun articolo con quel codice: si tolgono i dati di quello precedente
void InserisciArticolo::svuota()
{
    cod_barre->clear();
    art_nom->clear();
    descrizione->clear();
    quant->clear();
    //Negli acquisti l'articolo puo' essere nuovo: anche i prezzi vanno scritti da capo
    if(documento.movimento == RigheDocumento::Carico){
        for(QLineEdit *campo : {prezzo_unitario, sconto})
            campo->clear();
        for(QLineEdit *campo : {p_s_iva, p_c_iva, totale})
            campo->setText("0.00");
    }
}

void InserisciArticolo::cerca_codart()
{
    QSqlQuery articolo = DatabaseSql::selectQueryExec("SELECT * from carico_magazzino where cod_articolo=?",
                                                      QVariantList() << cod_art->text());
    //Il confronto del database puo' accettare codici solo somiglianti (per esempio "7a" per 7)
    if(!cod_art->text().isEmpty() && articolo.next()
            && articolo.record().value("cod_articolo").toString() == cod_art->text()){
        testo_show->setText(tr("Articolo trovato..."));
        carica(articolo);
    }
    else{
        testo_show->setText(tr("Articolo non trovato..."));
        svuota();
    }
}

//Nel campo del codice e' stata letta la scheda di un QR: resta il solo codice
void InserisciArticolo::leggi_qr()
{
    const QString codice = CodiceQr::codice_da_scheda(cod_art->text());
    if(codice.isEmpty())
        return;
    cod_art->setText(codice);
    quant->setFocus();
    quant->selectAll();
}

//Il codice a barre letto sceglie l'articolo del magazzino che lo porta
void InserisciArticolo::leggi_codice_barre()
{
    const QString barre = cod_barre->text().trimmed();
    if(barre.isEmpty())
        return;
    QSqlQuery articolo = DatabaseSql::selectQueryExec(
                "SELECT cod_articolo FROM carico_magazzino WHERE codbarre=?", QVariantList() << barre);
    if(!articolo.next()){
        testo_show->setText(tr("Nessun articolo di magazzino con questo codice a barre"));
        return;
    }
    const QString codice = articolo.value(0).toString();
    if(cod_art->text() != codice)
        cod_art->setText(codice);
    quant->setFocus();
    quant->selectAll();
}

void InserisciArticolo::modifica(const QSqlRecord &riga)
{
    if(riga.isEmpty())
        return;
    auto campo = [&](const char *nome){ return riga.value(nome).toString(); };

    rigaOriginale = RigheDocumento::daRecord(riga);
    inModifica = true;
    //Il codice va scritto per primo: cercandolo si caricano i dati dell'articolo,
    //che subito dopo vengono sostituiti da quelli della riga
    cod_art->setText(campo("cod_art"));
    cod_barre->setText(campo("codbarre"));
    art_nom->setText(campo("nome_articolo"));
    descrizione->setText(campo("descrizione"));
    um->setCurrentText(campo("unita"));
    prezzo_unitario->setText(campo("prezzo_unit"));
    p_s_iva->setText(campo("prezzo_s_iva"));
    p_c_iva->setText(campo("prezzo_c_iva"));
    comboBox->setCurrentText(campo("iva"));
    quant->setText(campo("quantita"));
    sconto->setText(campo("sconto"));
    totale->setText(campo("totale"));
    categ->setCurrentText(campo("categoria"));
    tipo_listino->setCurrentText(campo("codice_listino"));
    numero_lotto->setText(campo("numero_lotto"));
    data_lotto->setText(campo("data_lotto"));
}

void InserisciArticolo::ricalcola()
{
    const RigheDocumento::Importi importi = RigheDocumento::calcolaImporti(
                RigheDocumento::numero(prezzo_unitario->text()), RigheDocumento::numero(quant->text()),
                RigheDocumento::numero(comboBox->currentText()), RigheDocumento::numero(sconto->text()));

    p_s_iva->setText(QString::number(importi.imponibile,'f',2));
    p_c_iva->setText(QString::number(importi.lordo,'f',2));
    totale->setText(QString::number(importi.totale,'f',2));
}

RigheDocumento::Riga InserisciArticolo::riga_dal_modulo() const
{
    auto numero = [](const QLineEdit *campo){ return RigheDocumento::numero(campo->text()); };

    RigheDocumento::Riga riga = RigheDocumento::nuovaRiga();
    if(documento.anno)
        riga.anno = documento.anno;
    riga.codArt = cod_art->text();
    riga.codBarre = cod_barre->text();
    riga.nome = art_nom->text();
    riga.descrizione = descrizione->toPlainText();
    riga.unita = um->currentText();
    riga.prezzoUnit = numero(prezzo_unitario);
    riga.prezzoSIva = numero(p_s_iva);
    riga.prezzoCIva = numero(p_c_iva);
    riga.iva = RigheDocumento::numero(comboBox->currentText());
    riga.quantita = numero(quant);
    riga.sconto = numero(sconto);
    riga.totale = numero(totale);
    riga.listino = tipo_listino->currentText();
    riga.categoria = categ->currentText();
    riga.numeroLotto = numero_lotto->text();
    riga.dataLotto = RigheDocumento::leggiData(data_lotto->text());
    return riga;
}

void InserisciArticolo::inserisci()
{
    QStringList avvisi;
    RigheDocumento::salvaRiga(documento, riga_dal_modulo(), nullptr, &avvisi);
    RigheDocumento::mostraAvvisi(this, avvisi);

    emit salvata();
    close();
}

void InserisciArticolo::aggiorna_riga()
{
    RigheDocumento::Riga precedente = rigaOriginale;
    //Finestra aperta in inserimento: si modifica la riga con lo stesso articolo
    if(!inModifica && !RigheDocumento::cercaRiga(documento, riga_dal_modulo(), &precedente)){
        QMessageBox::warning(this,"FabariaGest",tr("Nessuna riga da aggiornare per questo articolo"));
        return;
    }

    RigheDocumento::Riga nuova = riga_dal_modulo();
    nuova.anno = precedente.anno;
    QStringList avvisi;
    RigheDocumento::salvaRiga(documento, nuova, &precedente, &avvisi);
    RigheDocumento::mostraAvvisi(this, avvisi);

    emit salvata();
    close();
}
