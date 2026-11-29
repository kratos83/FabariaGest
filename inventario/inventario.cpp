#include "inventario.h"
#include "ui_inventario.h"
#include "export_inv.h"

inventario::inventario(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::inventario)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    connect(ui->print_inv,SIGNAL(clicked()),this,SLOT(stampa_inv()));
    connect(ui->print_pdf,SIGNAL(clicked()),this,SLOT(esporta_pdf()));
}

void inventario::stampa_inv()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintPreviewDialog preview(&printer);
    preview.setWindowFlags(Qt::Window);
    connect(&preview,SIGNAL(paintRequested(QPrinter*)),SLOT(preview_prev(QPrinter*)));
    preview.exec();
}

void inventario::preview_prev(QPrinter *printer)
{
    export_inv::stampa_inventario(printer);
}

void inventario::esporta_pdf()
{
    QString fileName = QFileDialog::getSaveFileName(this, qApp->translate("export_inv","Esporta PDF"),
                            "inventario.pdf", qApp->translate("export_inv","Pdf Files(*.pdf);;Tutti i file(*.*)"));
    if(fileName.isEmpty())
        return;
    if(!fileName.endsWith(".pdf", Qt::CaseInsensitive))
        fileName += ".pdf";

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    export_inv::stampa_inventario(&printer);
}

inventario::~inventario()
{
    delete ui;
}
