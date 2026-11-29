/****************************************************************************
**
** Copyright (C) 2006-2018 Angelo 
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
/*
 * Anagrafica clienti
 */
#include "user.h"
#include "ui_user.h"
#include "databasesql.h"
#include "defines.h"
#include "print.h"
#include "queryexception.h"
#include "scheda_comune.h"
#include "tabelle.h"

#include <QCompleter>
#include <QMessageBox>
#include <QShortcut>
#include <QStyledItemDelegate>
#include <QtSql/QtSql>

using namespace Defines;
using namespace QXlsx;

//Colonne della tabella clienti
namespace {
enum { Id, Nome, Cognome, Denominazione, Indirizzo, Cap, Comune, Provincia, Telefono, Email, CodFiscale,
       PartitaIva, Fax };
enum { Tutti, SoloAziende, SoloPrivati };

//Nella colonna della denominazione i privati compaiono con cognome e nome
class DelegatoIntestatario : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem *opzioni, const QModelIndex &indice) const override
    {
        QStyledItemDelegate::initStyleOption(opzioni,indice);
        if(opzioni->text.isEmpty())
            opzioni->text = (indice.sibling(indice.row(),Cognome).data().toString()+" "
                             +indice.sibling(indice.row(),Nome).data().toString()).trimmed();
    }
};
}

user::user(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::user),
    modifica(false)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    //Premendo Invio in un campo non deve partire il primo pulsante
    for(QPushButton *pulsante : findChildren<QPushButton*>())
        pulsante->setAutoDefault(false);

    connect(ui->pushButton,&QPushButton::clicked,this,&user::nuovo);
    ui->pushButton->setShortcut(qApp->translate("user","Ctrl+N"));
    connect(ui->salva,&QPushButton::clicked,this,&user::save);
    ui->salva->setShortcut(qApp->translate("user","Ctrl+S"));
    connect(ui->elimina,&QPushButton::clicked,this,&user::del_rec);
    ui->elimina->setShortcut(qApp->translate("user","Ctrl+D"));
    connect(ui->preview,&QPushButton::clicked,this,&user::anteprima);
    ui->preview->setShortcut(qApp->translate("user","Ctrl+P"));
    connect(ui->esci,&QPushButton::clicked,this,&user::close);
    connect(new QShortcut(QKeySequence(qApp->translate("user","Ctrl+F")),this),&QShortcut::activated,
            this,[this](){ ui->cerca->setFocus(); ui->cerca->selectAll(); });
    connect(new QShortcut(QKeySequence::Delete,ui->g_lista,nullptr,nullptr,Qt::WidgetShortcut),
            &QShortcut::activated,this,&user::del_rec);

    ui->fe_tipo->addItem(tr("Privato: azienda, professionista o consumatore"),"PR");
    ui->fe_tipo->addItem(tr("Pubblica amministrazione"),"PA");
    ui->fe_nazione->setPlaceholderText("IT");
    ui->fe_codice->setPlaceholderText(tr("7 caratteri (6 per la pubblica amministrazione)"));

    //Menu del pulsante esporta
    menu = new QMenu(this);
    menu->addAction(QIcon::fromTheme("excel"),qApp->translate("user","Esporta in excel"),
                    this,&user::esporta_excel_clienti);
    menu->addAction(QIcon::fromTheme("excel"),qApp->translate("user","Esporta in csv"),this,&user::esporta_cvs);
    menu->addAction(QIcon::fromTheme("pdf"),qApp->translate("user","Esporta in pdf"),this,&user::stampa_pdf);
    ui->esporta_all->setMenu(menu);

    totale = Tabelle::riquadro(ui->riquadri,tr("Clienti"));
    aziende = Tabelle::riquadro(ui->riquadri,tr("Aziende"));
    privati = Tabelle::riquadro(ui->riquadri,tr("Privati"));
    in_elenco = Tabelle::riquadro(ui->riquadri,tr("In elenco"));
    situazione = new PannelloSituazione(SchedaComune::Cliente,this);
    ui->posto_attivita->addWidget(situazione);

    mod_grid = new QSqlRelationalTableModel(this);
    mod_grid->setTable("clienti");
    const QStringList titoli{tr("Codice"),tr("Nome"),tr("Cognome"),tr("Intestatario"),tr("Indirizzo"),tr("CAP"),
                             tr("Comune"),tr("Prov."),tr("Telefono"),tr("E-mail"),tr("Codice fiscale"),
                             tr("Partita IVA"),tr("Fax"),tr("Nazione"),tr("Tipo destinatario"),
                             tr("Codice destinatario"),tr("PEC")};
    for(int c = 0; c < titoli.size(); ++c)
        mod_grid->setHeaderData(c,Qt::Horizontal,titoli.at(c));
    ui->g_lista->setModel(mod_grid);
    SchedaComune::preparaElenco(ui->g_lista,{Id,Denominazione,Comune,Telefono,Email},{Denominazione,Email});
    ui->g_lista->setItemDelegateForColumn(Denominazione,new DelegatoIntestatario(this));
    ui->g_lista->horizontalHeader()->setSortIndicator(Id,Qt::AscendingOrder);
    ui->g_lista->setSortingEnabled(true);
    ui->g_lista->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->g_lista,&QWidget::customContextMenuRequested,this,&user::Popup);
    SchedaComune::quandoScelta(ui->g_lista,[this](int riga){ carica(riga); });
    SchedaComune::proporzioni(ui->divisore,3,2);

    connect(ui->cerca,&QLineEdit::textChanged,this,&user::lista);
    connect(ui->combo_pref,QOverload<int>::of(&QComboBox::currentIndexChanged),this,&user::lista);
    connect(ui->cap->lineEdit(),&QLineEdit::textEdited,this,&user::inst_cap);
    connect(ui->comune->lineEdit(),&QLineEdit::textEdited,this,&user::inst_paese);
    connect(ui->radioButton,&QRadioButton::clicked,this,&user::mostra_campi);
    connect(ui->radioButton_2,&QRadioButton::clicked,this,&user::mostra_campi);
    connect(ui->cod_f,&QLineEdit::textChanged,this,&user::leggi_codFis);
    connect(ui->part_iva,&QLineEdit::textChanged,this,&user::leggi_codPartIva);
    for(QLineEdit *campo : {ui->denom,ui->nome,ui->cognome})
        connect(campo,&QLineEdit::textChanged,this,&user::aggiorna_titolo);

    lista();
    nuovo();
}

user::~user()
{
    delete ui;
}

void user::lista()
{
    //La scheda aperta resta quella, anche se l'elenco cambia
    QStringList condizioni;
    const QString cercate = SchedaComune::condizioneRicerca(
                {"id","nome","cognome","denominazione","comune","provincia","telefono","email","cod_fisc",
                 "part_iva"},ui->cerca->text());
    if(!cercate.isEmpty())
        condizioni << cercate;
    if(ui->combo_pref->currentIndex() == SoloAziende)
        condizioni << "denominazione<>''";
    else if(ui->combo_pref->currentIndex() == SoloPrivati)
        condizioni << "denominazione=''";
    mod_grid->setFilter(condizioni.join(" AND "));
    mod_grid->select();
    SchedaComune::leggiTutto(mod_grid);
    somma();
    if(modifica)
        seleziona_corrente();
}

void user::seleziona_corrente()
{
    const QSignalBlocker blocco(ui->g_lista->selectionModel());
    SchedaComune::seleziona(ui->g_lista,Id,ui->id->text());
    ui->g_lista->viewport()->update();
}

void user::somma()
{
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "select count(*),coalesce(sum(denominazione<>''),0) from clienti");
    if(query.next()){
        totale->setText(query.value(0).toString());
        aziende->setText(query.value(1).toString());
        privati->setText(QString::number(query.value(0).toInt()-query.value(1).toInt()));
    }
    in_elenco->setText(QString::number(mod_grid->rowCount()));
}

static QString prossimo_codice()
{
    return DatabaseSql::selectQuery("select coalesce(max(id),0)+1 from clienti",0).toString();
}

void user::nuovo()
{
    modifica = false;
    clear_text();
    ui->id->setText(prossimo_codice());
    ui->radioButton->setChecked(true);
    mostra_campi();
    situazione->pulisci();
    ui->tabWidget->setCurrentIndex(0);
    ui->g_lista->selectionModel()->clear();
    ui->elimina->setEnabled(false);
    aggiorna_titolo();
    ui->denom->setFocus();
}

void user::clear_text()
{
    for(QLineEdit *campo : {ui->id,ui->nome,ui->denom,ui->cognome,ui->indirizzo,ui->prov,ui->telefono,
                            ui->email,ui->cod_f,ui->part_iva,ui->fax,ui->fe_nazione,ui->fe_codice,
                            ui->fe_pec})
        campo->clear();
    ui->fe_tipo->setCurrentIndex(0);
    ui->cap->setCurrentText(QString());
    ui->comune->setCurrentText(QString());
}

void user::carica(int riga)
{
    const QSqlRecord r = mod_grid->record(riga);
    auto testo = [&](const char *colonna){ return r.value(colonna).toString(); };
    modifica = true;
    ui->id->setText(testo("id"));
    ui->nome->setText(testo("nome"));
    ui->cognome->setText(testo("cognome"));
    ui->denom->setText(testo("denominazione"));
    ui->indirizzo->setText(testo("indirizzo"));
    ui->cap->setCurrentText(testo("cap"));
    ui->comune->setCurrentText(testo("comune"));
    ui->prov->setText(testo("provincia"));
    ui->telefono->setText(testo("telefono"));
    ui->email->setText(testo("email"));
    ui->cod_f->setText(testo("cod_fisc").trimmed());
    ui->part_iva->setText(testo("part_iva").trimmed());
    ui->fax->setText(testo("fax").trimmed());
    ui->fe_nazione->setText(testo("nazione"));
    ui->fe_tipo->setCurrentIndex(qMax(0,ui->fe_tipo->findData(testo("tipo_destinatario"))));
    ui->fe_codice->setText(testo("codice_destinatario"));
    ui->fe_pec->setText(testo("pec"));
    (ui->denom->text().isEmpty() ? ui->radioButton_2 : ui->radioButton)->setChecked(true);
    mostra_campi();
    ui->elimina->setEnabled(true);
    aggiorna_titolo();
    //Stesso nome usato nei documenti: nome e cognome, altrimenti la denominazione
    QString nome = ui->nome->text()+" "+ui->cognome->text();
    if(nome.trimmed().isEmpty())
        nome = ui->denom->text();
    situazione->mostra(ui->id->text().toInt(),nome);
}

//Aziende e privati hanno campi diversi; un dato gia' presente resta sempre visibile
void user::mostra_campi()
{
    const bool azienda = ui->radioButton->isChecked();
    const bool denominazione = azienda || !ui->denom->text().isEmpty();
    const bool persona = !azienda || !ui->nome->text().isEmpty() || !ui->cognome->text().isEmpty();
    ui->denom->setVisible(denominazione);
    ui->et_denom->setVisible(denominazione);
    for(QWidget *w : std::initializer_list<QWidget*>{ui->nome,ui->et_nome,ui->cognome,ui->et_cognome})
        w->setVisible(persona);
    aggiorna_titolo();
}

void user::aggiorna_titolo()
{
    const QString persona = (ui->cognome->text()+" "+ui->nome->text()).trimmed();
    const QString nome = ui->denom->text().trimmed().isEmpty() ? persona : ui->denom->text().trimmed();
    if(modifica)
        ui->titolo_scheda->setText(nome);
    else
        ui->titolo_scheda->setText(nome.isEmpty() ? tr("Nuovo cliente") : tr("Nuovo cliente: %1").arg(nome));
    ui->salva->setEnabled(!nome.isEmpty());
}

void user::save()
{
    if(!ui->salva->isEnabled()){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("user","Inserisci correttamente i dati"));
        return;
    }
    //Un cliente nuovo prende il primo codice libero al momento del salvataggio
    if(!modifica)
        ui->id->setText(prossimo_codice());
    const QVariantList dati{ui->nome->text(),ui->cognome->text(),ui->denom->text(),ui->indirizzo->text(),
                            ui->cap->currentText(),ui->comune->currentText(),ui->prov->text(),
                            ui->telefono->text(),ui->email->text(),ui->cod_f->text(),ui->part_iva->text(),
                            ui->fax->text(),ui->fe_nazione->text().toUpper(),
                            ui->fe_tipo->currentData(),ui->fe_codice->text().toUpper(),ui->fe_pec->text()};
    try{
        if(modifica)
            DatabaseSql::updateQuery("UPDATE clienti SET nome=?,cognome=?,denominazione=?,indirizzo=?,cap=?,"
                                     "comune=?,provincia=?,telefono=?,email=?,cod_fisc=?,part_iva=?,fax=?,nazione=?,"
                                     "tipo_destinatario=?,codice_destinatario=?,pec=? "
                                     "WHERE id=?","clienti",QVariantList(dati) << ui->id->text());
        else
            DatabaseSql::insertQuery("INSERT INTO clienti(nome,cognome,denominazione,indirizzo,cap,comune,"
                                     "provincia,telefono,email,cod_fisc,part_iva,fax,nazione,tipo_destinatario,"
                                     "codice_destinatario,pec,id) "
                                     "VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)","clienti",
                                     QVariantList(dati) << ui->id->text());
    }
    catch(const FabariaException &e){
        //Messaggio all'utente; i dati restano nella scheda
        Defines::segnalaErrore(e.what());
        return;
    }
    const QString salvato = ui->id->text();
    modifica = false;
    lista();
    //La scheda salvata resta aperta
    SchedaComune::seleziona(ui->g_lista,Id,salvato);
    if(!modifica)
        nuovo();
    emit clienti_rel();
}

void user::del_rec()
{
    if(!modifica){
        QMessageBox::warning(this,"Fabaria Gest",qApp->translate("user","Selezionare una riga da eliminare..."));
        return;
    }
    if(QMessageBox::question(this,"FabariaGest",tr("Eliminare il cliente \"%1\"?").arg(ui->titolo_scheda->text()),
                             QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes)
        return;
    try{
        DatabaseSql::eliminaQuery("DELETE FROM clienti WHERE id=?","clienti",QVariantList() << ui->id->text());
    }
    catch(const FabariaException &e){
        Defines::segnalaErrore(e.what());
        return;
    }
    modifica = false;
    lista();
    nuovo();
    emit clienti_rel();
}

void user::Popup(const QPoint &pt)
{
    QMenu scelte(this);
    scelte.addAction(QIcon::fromTheme("nuovo"),qApp->translate("user","Nuovo"),this,&user::nuovo);
    QAction *rimuovi = scelte.addAction(QIcon::fromTheme("elimina"),qApp->translate("user","Elimina"),
                                        this,&user::del_rec);
    rimuovi->setEnabled(modifica);
    scelte.addSeparator();
    scelte.addActions(menu->actions());
    scelte.addAction(QIcon::fromTheme("stampa"),qApp->translate("user","Stampa"),this,&user::anteprima);
    scelte.exec(ui->g_lista->viewport()->mapToGlobal(pt));
}

void user::anteprima(){
     //Aggiornamento query
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(qApp->translate("user","Anteprima di stampa."));
    QIcon icon;
    icon = QIcon::fromTheme("anteprima");
    preview.setWindowIcon(icon);
    connect(&preview,SIGNAL(paintRequested(QPrinter*)),this,SLOT(preview_new(QPrinter*)));
    preview.exec();
}

void user::preview_new(QPrinter *printer){

        Q_UNUSED(printer);
        Stampe *report = new Stampe();
        report->StampaVoci1(printer,mod_grid);
}

void user::stampa_pdf(){

    QString fileName = QFileDialog::getSaveFileName(this,qApp->translate("user","Esporta PDF"),
                                                    "*.pdf", qApp->translate("user","Pdf Files(*.pdf);;Tutti i file(*.*)"));

    if(fileName.isEmpty())
        return;
    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".pdf",Qt::CaseInsensitive))
        fileName += ".pdf";
       QPrinter *printer = new QPrinter(QPrinter::HighResolution);
       printer->setPageSize(QPageSize(QPageSize::A4));
       printer->setPageOrientation(QPageLayout::Landscape);
       Q_UNUSED(printer);
       printer->setOutputFormat(QPrinter::PdfFormat);
       printer->setOutputFileName(fileName);
       Stampe *ex_pdf = new Stampe();
       ex_pdf->StampaVoci1(printer,mod_grid);
}

QString user::titolo_esportato(int colonna) const
{
    return colonna == Denominazione ? tr("Denominazione")
                                    : mod_grid->headerData(colonna,Qt::Horizontal,Qt::DisplayRole).toString();
}

void user::esporta_cvs()
{
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("user","Esporta CSV"),
                                                    "*.csv", qApp->translate("user","CSV(*.csv);;Tutti i file(*.*)"));

    if(fileName.isEmpty())
        return;
    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".csv",Qt::CaseInsensitive))
        fileName += ".csv";

    QStringList righe;
    QStringList celle;
    for(int c = 0; c < mod_grid->columnCount(); ++c)
        celle << titolo_esportato(c);
    righe << celle.join(';');
    for(int r = 0; r < mod_grid->rowCount(); ++r){
        celle.clear();
        for(int c = 0; c < mod_grid->columnCount(); ++c)
            celle << mod_grid->data(mod_grid->index(r,c),Qt::DisplayRole).toString();
        righe << celle.join(';');
    }

    QFile file(fileName);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text)){
        Defines::segnalaErrore(qApp->translate("user","File non salvato"));
        return;
    }
    file.write((righe.join('\n')+'\n').toUtf8());
}

void user::esporta_excel_clienti()
{
QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("user","Esporta Excel"),
                                                            "*.xlsx", qApp->translate("user","XLSX(*.xlsx);;Tutti i file(*.*)"));


            if(fileName.isEmpty())
                return;
            // Aggiunge estensione alla fine del file se non c'è
            if(!fileName.endsWith(".xlsx",Qt::CaseInsensitive))
                fileName += ".xlsx";

            Document excel;
            for(int i= 0; i < mod_grid->columnCount();++i){
                    //Imposto header label per la descrizione
		    Format fm;
		    fm.setFontName("OpenSans");
		    fm.setFontBold(true);
		    fm.setFontSize(14);
		    excel.setRowHeight(1,30.0);
                    excel.write(1,1+i,titolo_esportato(i),fm);
                for(int row = 0; row < mod_grid->rowCount(); row++){
                    //Imposto le righe
                    excel.write(2+row,1+i,mod_grid->data(mod_grid->index(row,i),Qt::DisplayRole).toString());
                }
            }

    if(excel.saveAs(fileName))
        QMessageBox::information(this,"FabariaGest",qApp->translate("user","File salvato correttamente"));
    else
        Defines::segnalaErrore(qApp->translate("user","File non salvato"));
}

void user::inst_cap()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select comune,provincia from comuni where codice=?",
                                                   QVariantList() << ui->cap->currentText());
    while(query.next()){
        ui->comune->setCurrentText(query.value(0).toString());
        ui->prov->setText(query.value(1).toString());
    }
}

void user::inst_paese()
{
    QSqlQuery query = DatabaseSql::selectQueryExec("select provincia,codice from comuni where comune=?",
                                                   QVariantList() << ui->comune->currentText());
    while(query.next()){
        ui->prov->setText(query.value(0).toString());
        ui->cap->setCurrentText(query.value(1).toString());
    }
}

void user::leggi_codFis(const QString &)
{
    if(ui->cod_f->text().isEmpty())
        ui->codfis_image->clear();
    else if(SchedaComune::soloCifre(ui->cod_f->text()))
        getPartitaIva(ui->cod_f->text(),ui->codfis_image);
    else
        getVerificaCodiceFiscale(ui->cod_f->text(),ui->codfis_image);
}

void user::leggi_codPartIva(const QString &)
{
    if(ui->part_iva->text().isEmpty())
        ui->codiva_image->clear();
    else
        getPartitaIva(ui->part_iva->text(),ui->codiva_image);
}
