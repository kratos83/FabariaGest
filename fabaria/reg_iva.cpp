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
#include <algorithm>
#include <cmath>
#include <functional>
#include "righe_documento.h"
#include "reg_iva.h"
#include "accesso.h"
#include "stampa_comune.h"
#include "tipi_documento.h"
#include "ui_reg_iva.h"

#include "print.h"
#include "defines.h"
#include "queryexception.h"
#include <iostream>
#include <QDebug>
#include "databasesql.h"

using namespace Defines;
using namespace DatabaseSql;

reg_iva::reg_iva(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::reg_iva)
{
    ui->setupUi(this);
    
    //Imposto data e id
    data = "data";
    id_fatt = "id";
    
    //Esci dalla finestra di dialogo
    connect(ui->esci,SIGNAL(clicked()),this,SLOT(close()));
    ui->esci->setShortcut(tr("Ctrl+E"));
    
    /* Imposto il filtro in modo da poter
     * stampare o esportare i sigoli dati
     */
    connect(ui->mensile,SIGNAL(clicked()),this,SLOT(filtro()));
    connect(ui->trim,SIGNAL(clicked()),this,SLOT(filtro()));
    connect(ui->annuale,SIGNAL(clicked()),this,SLOT(filtro()));
    
    //Imposto le icone per i pulsanti
    QIcon icon_print;
    icon_print = QIcon::fromTheme("stampa");
    
    QIcon icon_excel;
    icon_excel = QIcon::fromTheme("excel");
    
    QIcon icon_pdf;
    icon_pdf = QIcon::fromTheme("pdf");
    
    //Imposto i pulsanti
    esporta_excel = new QAction(qApp->translate("reg_iva","Esporta in excel"),this);
    esporta_excel->setIcon(icon_excel);
    esporta_excel->setIconVisibleInMenu(true);
    
    esporta_pdf = new QAction(qApp->translate("reg_iva","Esporta in pdf"),this);
    esporta_pdf->setIcon(icon_pdf);
    esporta_pdf->setIconVisibleInMenu(true);
    
    stampa = new QAction(qApp->translate("reg_iva","Stampa"),this);
    stampa->setIcon(icon_print);
    stampa->setIconVisibleInMenu(true);

    //I nomi servono ai permessi degli utenti
    esporta_excel->setObjectName("azione_excel");
    esporta_pdf->setObjectName("azione_pdf");
    stampa->setObjectName("azione_stampa");
    
    //Imposto il menu 
    menu = new QMenu(this);
    menu->addAction(esporta_excel);
    menu->addSeparator();
    menu->addAction(esporta_pdf);
    menu->addSeparator();
    menu->addAction(stampa);
    ui->report->setMenu(menu);
    
    //Setto l'anno
    ui->anno->setText(getConfigurazioneSql("Esercizioconfigurazione").toString());
    
    //Setto come valore decimale ui->iva_prec
    QString iva_cr = QString::number(ui->iva_prec->text().toDouble(),'f',2);
    ui->iva_prec->setText(iva_cr);
}

void reg_iva::filtro()
{
      if(ui->mensile->isChecked() == true)
      {
	connect(esporta_excel,SIGNAL(triggered()),this,SLOT(export_excel()),Qt::UniqueConnection);
	connect(esporta_pdf,SIGNAL(triggered()),this,SLOT(export_pdf()),Qt::UniqueConnection);
	connect(stampa,SIGNAL(triggered()),this,SLOT(stampa_registro()),Qt::UniqueConnection);
	ui->trim->setChecked(false);
	ui->annuale->setChecked(false);
	add_combo_mese();
      }
      else if(ui->trim->isChecked() == true)
      {
	connect(esporta_excel,SIGNAL(triggered()),this,SLOT(export_excel()),Qt::UniqueConnection);
	connect(esporta_pdf,SIGNAL(triggered()),this,SLOT(export_pdf()),Qt::UniqueConnection);
	connect(stampa,SIGNAL(triggered()),this,SLOT(stampa_registro()),Qt::UniqueConnection);
	ui->mensile->setChecked(false);
	ui->annuale->setChecked(false);
	add_combo_three_month();
      }
      else if(ui->annuale->isChecked() == true)
      {
	connect(esporta_excel,SIGNAL(triggered()),this,SLOT(export_excel()),Qt::UniqueConnection);
	connect(esporta_pdf,SIGNAL(triggered()),this,SLOT(export_pdf()),Qt::UniqueConnection);
	connect(stampa,SIGNAL(triggered()),this,SLOT(stampa_registro()),Qt::UniqueConnection);
    ui->mese->clear();
    ui->mese->addItem(getConfigurazioneSql("Esercizioconfigurazione").toString());
	ui->mensile->setChecked(false);
	ui->trim->setChecked(false);
      }
}

void reg_iva::stampa_registro()
{
    if(!Accesso::consenti(this, "stampa.registro_iva"))
        return;
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer,this);
    preview.setWindowFlags(Qt::Window);
    preview.setWindowTitle(qApp->translate("reg_iva","Anteprima di stampa."));
    QIcon icon;
    icon = QIcon::fromTheme("anteprima");
    preview.setWindowIcon(icon);
    connect(&preview,SIGNAL(paintRequested(QPrinter*)),SLOT(preview_view(QPrinter*)));
    preview.exec();
}

//Fatture del periodo scelto (mese, trimestre o intero esercizio)
QSqlQuery reg_iva::righe_registro() const
{
    const QString tabella = ui->tipo_fattura->currentIndex() == 0 ? "fatture_acq_righe" : "fatture_vendita_righe";
    const QString ordine = ui->comboBox->currentIndex() == 0 ? data : id_fatt;

    QString periodo;
    if(ui->mensile->isChecked())
        periodo = " AND MONTH(data)="+QString::number(1+ui->mese->currentIndex());
    else if(ui->trim->isChecked())
        periodo = " AND QUARTER(data)="+QString::number(1+ui->mese->currentIndex());

    //Le fatture proforma non sono documenti fiscali
    if(ui->tipo_fattura->currentIndex() != 0)
        periodo += QString(" AND (id,anno_ins) NOT IN (SELECT id,anno_ins FROM fattura_vendita "
                           "WHERE tipo_fattura='%1')").arg(Tipi::Proforma);

    return DatabaseSql::selectQueryExec("SELECT * FROM "+tabella+" WHERE anno_ins='"+Defines::testoSql(ui->anno->text())+"'"
                                        +periodo+" ORDER BY "+ordine+",id");
}

void reg_iva::preview_view(QPrinter *printer)
{
    const QString periodo = ui->annuale->isChecked() ? QString() : ui->mese->currentText();
    Stampe stampe;
    if(ui->tipo_fattura->currentIndex() == 0)
        stampe.stampa_lista_iva_acq(printer,righe_registro(),periodo,ui->iva_prec->text());
    else
        stampe.stampa_lista_iva_vnd(printer,righe_registro(),periodo,ui->iva_prec->text());
}

void reg_iva::export_pdf()
{
    if(!Accesso::consenti(this, "esporta.registro_iva"))
        return;
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("reg_iva","Esporta PDF"),
                                                    "*.pdf", qApp->translate("reg_iva","Pdf Files(*.pdf);;Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;
    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".pdf",Qt::CaseInsensitive))
        fileName += ".pdf";

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    preview_view(&printer);
}

void reg_iva::export_excel()
{
    if(!Accesso::consenti(this, "esporta.registro_iva"))
        return;
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("reg_iva","Esporta Excel"),
                                                    "*.xlsx", qApp->translate("reg_iva","XLSX(*.xlsx);;Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;
    // Aggiunge estensione alla fine del file se non c'è
    if(!fileName.endsWith(".xlsx",Qt::CaseInsensitive))
        fileName += ".xlsx";

    Document excel;
    excel_registro(excel);

    try{
        if(excel.saveAs(fileName))
            QMessageBox::information(this,"FabariaGest",qApp->translate("reg_iva","File salvato correttamente"));
        else
            throw InvalidFile(qApp->translate("reg_iva","File non salvato").toStdString(),fileName);
    }
    catch(const std::bad_alloc &e)
    {
        throw InvalidFile(e.what(),fileName);
    }
}

void reg_iva::excel_registro(Document &excel)
{
    const bool acquisti = ui->tipo_fattura->currentIndex() == 0;
    const QString fattura = acquisti ? qApp->translate("reg_iva","Fattura di acquisto")
                                     : qApp->translate("reg_iva","Fattura di vendita");

    excel.addSheet(fattura);
    excel.setRowHeight(1,30.0);
    excel.write(1,4,qApp->translate("reg_iva","Registro IVA - ")+fattura);
    const QString periodo = ui->annuale->isChecked() ? QString() : ui->mese->currentText()+" ";
    excel.write(2,1,qApp->translate("reg_iva","Periodo:   ")+periodo+ui->anno->text());

    excel.write(7,1,qApp->translate("reg_iva","Data Reg."));
    excel.write(6,3,qApp->translate("reg_iva","Fattura"));
    excel.write(7,3,qApp->translate("reg_iva","Num. Prog."));
    if(acquisti){
        excel.write(7,2,qApp->translate("reg_iva","Data Doc."));
        excel.write(7,4,qApp->translate("reg_iva","Num. Fatt."));
    }
    excel.write(7,5,qApp->translate("reg_iva","Ragione sociale/ Nome e cognome"));
    excel.write(7,6,qApp->translate("reg_iva","Importo"));
    excel.write(7,7,qApp->translate("reg_iva","Imponibile"));
    excel.write(7,8,qApp->translate("reg_iva","IVA"));

    //Per ogni fattura: quote della merce per aliquota e quota delle spese
    struct Fattura { QSqlRecord record; RigheDocumento::Totali merce, tutto; };
    QList<Fattura> fatture;
    QList<double> aliquote;
    RigheDocumento::Documento documento;
    documento.tabella = acquisti ? "fatture_righe_acq_art" : "fatture_righe_vendita_art";
    QSqlQuery query = righe_registro();
    while(query.next()){
        Fattura f;
        f.record = query.record();
        documento.id = f.record.value("id").toInt();
        const QMap<double,double> imponibili =
                RigheDocumento::imponibiliPerAliquota(documento, f.record.value("anno_ins").toInt());
        auto valore = [&](const char *nome){ return f.record.value(nome).toDouble(); };
        const bool nota = valore("totale") < 0;
        f.merce = RigheDocumento::calcolaTotali(imponibili, valore("sconto_1"), valore("sconto_2"),
                                                valore("sconto_3"), 0, nota);
        f.tutto = RigheDocumento::calcolaTotali(imponibili, valore("sconto_1"), valore("sconto_2"),
                                                valore("sconto_3"), valore("spese_trasporto")+valore("spese_incasso"),
                                                nota);
        for(const RigheDocumento::QuotaIva &quota : f.merce.quote)
            if(quota.aliquota > 0 && !aliquote.contains(quota.aliquota))
                aliquote << quota.aliquota;
        fatture << f;
    }
    //Prima l'aliquota scelta nelle preferenze, poi le altre dalla piu' alta
    std::sort(aliquote.begin(), aliquote.end(), std::greater<double>());
    const double scelta = DatabaseSql::getPreferenzeSql("ListaIvaCheck").toBool()
            ? DatabaseSql::getPreferenzeSql("ListaSelectIva").toDouble() : 0;
    const int posizione = aliquote.indexOf(scelta);
    if(posizione > 0)
        aliquote.move(posizione, 0);

    const int primaAliquota = 9;
    const int costi = primaAliquota + 2*aliquote.size();
    const int esenti = costi + 2;
    auto coppia = [&](int colonna, const QString &titolo){
        excel.write(6,colonna,titolo);
        excel.write(7,colonna,qApp->translate("reg_iva","Imponibile"));
        excel.write(7,colonna+1,qApp->translate("reg_iva","IVA"));
    };
    for(int i = 0; i < aliquote.size(); ++i)
        coppia(primaAliquota+2*i, qApp->translate("reg_iva","Aliquota ")+QString::number(aliquote.at(i))+" %");
    coppia(costi, qApp->translate("reg_iva","Costi"));
    excel.write(7,esenti,qApp->translate("reg_iva","Esenti/Non imponibili/Fuori campo"));

    int riga = 8;
    double iva = 0;
    for(const Fattura &f : fatture){
        const QSqlRecord record = f.record;
        for(const RigheDocumento::QuotaIva &quota : f.merce.quote){
            if(quota.aliquota > 0){
                const int colonna = primaAliquota + 2*aliquote.indexOf(quota.aliquota);
                excel.write(riga,colonna,quota.imponibile);
                excel.write(riga,colonna+1,quota.imposta);
            }
            else
                excel.write(riga,esenti,quota.imponibile);
        }
        excel.write(riga,costi,std::round((f.tutto.imponibile - f.merce.imponibile)*100)/100);
        excel.write(riga,costi+1,std::round((f.tutto.iva - f.merce.iva)*100)/100);
        excel.write(riga,1,record.value("data").toDate().toString("dd/MM/yyyy"));
        excel.write(riga,3,record.value("id").toInt());
        if(acquisti){
            excel.write(riga,2,record.value("data_fattura").toDate().toString("dd/MM/yyyy"));
            excel.write(riga,4,record.value("numero_fattura").toString());
        }
        excel.write(riga,5,record.value("fornitore").toString());
        excel.write(riga,6,record.value("totale").toDouble());
        excel.write(riga,7,record.value("prezzo_s_iva").toDouble());
        excel.write(riga,8,record.value("iva").toDouble());
        iva += record.value("iva").toDouble();
        ++riga;
    }

    //Riepilogo delle sole fatture elencate
    const double precedente = RigheDocumento::numero(ui->iva_prec->text());
    auto importo = [](double valore){ return StampaComune::euro(valore); };
    excel.addSheet(qApp->translate("reg_iva","Riepilogo"));
    excel.write(3,2,acquisti ? qApp->translate("reg_iva","Riepilogo fattura di acquisto")
                             : qApp->translate("reg_iva","Riepilogo fattura di vendita"));
    excel.write(5,2,(acquisti ? qApp->translate("reg_iva","Iva per acquisti: ")
                              : qApp->translate("reg_iva","Iva per vendita: "))+importo(iva));
    excel.write(6,2,(acquisti ? qApp->translate("reg_iva","Iva a credito\n(Dal periodo precedente): ")
                              : qApp->translate("reg_iva","Iva a debito\n(Dal periodo precedente): "))+importo(precedente));
    excel.write(7,2,(acquisti ? qApp->translate("reg_iva","Iva a credito: ")
                              : qApp->translate("reg_iva","Iva a debito: "))+importo(iva+precedente));
    excel.setRowHeight(6,35);
    excel.setColumnWidth(2,50);
    excel.selectSheet(fattura);
}

void reg_iva::add_combo_mese()
{
    ui->mese->clear();
    QStringList list_mese;
    list_mese << qApp->translate("reg_iva","Gennaio") << qApp->translate("reg_iva","Febbraio") << qApp->translate("reg_iva","Marzo") << qApp->translate("reg_iva","Aprile") << qApp->translate("reg_iva","Maggio") << qApp->translate("reg_iva","Giugno") << qApp->translate("reg_iva","Luglio") << qApp->translate("reg_iva","Agosto") << qApp->translate("reg_iva","Settembre") << qApp->translate("reg_iva","Ottobre") << qApp->translate("reg_iva","Novembre") << qApp->translate("reg_iva","Dicembre");
    ui->mese->addItems(list_mese);
}

void reg_iva::add_combo_three_month()
{
    ui->mese->clear();
    QStringList list_three_month;
    list_three_month << qApp->translate("reg_iva","Gennaio/Febbraio/Marzo") << qApp->translate("reg_iva","Aprile/Maggio/Giugno") << qApp->translate("reg_iva","Luglio/Agosto/Settembre")  << qApp->translate("reg_iva","Ottobre/Novembre/Dicembre");
    ui->mese->addItems(list_three_month);
}

reg_iva::~reg_iva()
{
    delete ui;
}
