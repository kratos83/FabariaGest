#include "accesso.h"
#include "esportazione.h"

#include "defines.h"
#include "elenco_limitato.h"

#include "../xlsx/xlsxdocument.h"
#include "../xlsx/xlsxformat.h"

#include <QApplication>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QIcon>
#include <QLocale>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QPrinter>
#include <QSaveFile>
#include <QThread>

#include <memory>
#include <new>

namespace {

//Fino a queste righe la stampa mostra l'anteprima
const int RigheConAnteprima = 5000;
//Oltre queste righe un file Excel richiede molta memoria
const int RigheExcel = 100000;
//Ogni quante righe si aggiorna l'avanzamento
const int Passo = 500;

Avanzamento *stampaInCorso = nullptr;

struct Testi
{
    Q_DECLARE_TR_FUNCTIONS(Esportazione)
};

QString numero(int valore)
{
    return QLocale().toString(valore);
}

bool conferma(QWidget *parent, const QString &domanda)
{
    return QMessageBox::question(parent, "FabariaGest", domanda, QMessageBox::Yes|QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

bool conferma_stampa(QWidget *parent, int righe)
{
    return conferma(parent, Testi::tr("La stampa comprende %1 righe, circa %2 pagine: può richiedere molti minuti.\n"
                                      "Con la ricerca si può restringere l'elenco.\n\nContinuare?")
                    .arg(numero(righe), numero(righe/35+1)));
}

//Il nome del file scelto, con l'estensione; vuoto se si rinuncia
QString nome_file(QWidget *parent, const QString &titolo, const QString &filtro, const QString &estensione)
{
    QString file = QFileDialog::getSaveFileName(parent, titolo, "*."+estensione,
                                                filtro+";;"+Testi::tr("Tutti i file(*.*)"));
    if(!file.isEmpty() && !file.endsWith("."+estensione, Qt::CaseInsensitive))
        file += "."+estensione;
    return file;
}

void esito(QWidget *parent, bool riuscito)
{
    if(riuscito)
        QMessageBox::information(parent, "FabariaGest", Testi::tr("File salvato correttamente"));
    else
        Defines::segnalaErrore(Testi::tr("File non salvato"));
}

//Tutte le righe dell'elenco, avvisando che si stanno leggendo
std::unique_ptr<ElencoLimitato> leggi(Avanzamento &avanzamento, const ElencoLimitato *elenco, int righe)
{
    avanzamento.attesa(Testi::tr("Lettura di %1 righe dal database...").arg(numero(righe)), false);
    return elenco->intero();
}

//Stampa un elenco lungo mostrando l'avanzamento
void stampa_lunga(QWidget *parent, const ElencoLimitato *elenco, int righe, QPrinter *printer,
                  const Esportazione::Stampa &stampa)
{
    bool annullata = false;
    {
        Avanzamento avanzamento(parent, Testi::tr("Stampa in corso"));
        const std::unique_ptr<ElencoLimitato> tutto = leggi(avanzamento, elenco, righe);
        avanzamento.attesa(Testi::tr("Preparazione delle righe..."));
        //Anche con un errore la finestra non resta indicata come in uso
        struct InCorso {
            explicit InCorso(Avanzamento *a) { stampaInCorso = a; }
            ~InCorso() { stampaInCorso = nullptr; }
        } segno(&avanzamento);
        stampa(printer, tutto.get());
        annullata = avanzamento.annullato();
    }
    if(printer->outputFileName().isEmpty())
        return;
    if(annullata)
        QFile::remove(printer->outputFileName());
    else
        esito(parent, QFile::exists(printer->outputFileName()));
}

QString campo_csv(QString campo)
{
    if(campo.contains(';') || campo.contains('"') || campo.contains('\n') || campo.contains('\r'))
        campo = '"' + campo.replace('"',"\"\"") + '"';
    return campo;
}

}

//-------------------------------------------------------------------------
// Avanzamento
//-------------------------------------------------------------------------

Avanzamento::Avanzamento(QWidget *parent, const QString &titolo) : dialogo(parent)
{
    dialogo.setWindowTitle(titolo);
    dialogo.setWindowModality(Qt::ApplicationModal);
    dialogo.setMinimumDuration(0);
    dialogo.setMinimumWidth(420);
    //La finestra resta fino alla fine del lavoro
    dialogo.setAutoClose(false);
    dialogo.setAutoReset(false);
}

void Avanzamento::attesa(const QString &testo, bool annullabile)
{
    if(annullato())
        return;
    dialogo.setCancelButtonText(annullabile ? tr("Annulla") : QString());
    dialogo.setLabelText(testo);
    dialogo.setRange(0, 0);
    dialogo.show();
    //La finestra deve comparire prima che il lavoro occupi il programma
    QApplication::processEvents();
    dialogo.repaint();
    QApplication::processEvents();
}

bool Avanzamento::passo(int fatte, int totale, const QString &testo, bool annullabile)
{
    if(annullato())
        return false;
    dialogo.setCancelButtonText(annullabile ? tr("Annulla") : QString());
    dialogo.setLabelText(testo);
    dialogo.setMaximum(totale);
    dialogo.setValue(fatte);
    QApplication::processEvents();
    return !annullato();
}

bool Avanzamento::annullato() const
{
    return dialogo.wasCanceled();
}

//-------------------------------------------------------------------------
// Stampe ed esportazioni
//-------------------------------------------------------------------------

Avanzamento *Esportazione::in_corso()
{
    return stampaInCorso;
}

QStringList Esportazione::titoli(const ElencoLimitato *elenco)
{
    QStringList nomi;
    for(int c = 0; c < elenco->columnCount(); ++c)
        nomi << elenco->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString();
    return nomi;
}

void Esportazione::anteprima(QWidget *parent, const ElencoLimitato *elenco, const QString &titolo,
                             const Stampa &stampa)
{
    if(!Accesso::consenti(parent, "stampa."+Accesso::sezioneTabella(elenco->tableName())))
        return;
    const int righe = elenco->totale();
    QPrinter printer(QPrinter::HighResolution);
    if(righe <= RigheConAnteprima){
        QPrintPreviewDialog finestra(&printer, parent);
        finestra.setWindowFlags(Qt::Window);
        finestra.setWindowTitle(titolo);
        finestra.setWindowIcon(QIcon::fromTheme("anteprima"));
        QObject::connect(&finestra, &QPrintPreviewDialog::paintRequested, &finestra,
                         [elenco, &stampa](QPrinter *p){ stampa(p, elenco->intero().get()); });
        finestra.exec();
        return;
    }
    //Un'anteprima di centinaia di pagine non serve: si va alla stampante, o a un PDF
    if(!conferma_stampa(parent, righe))
        return;
    QPrintDialog scelta(&printer, parent);
    if(scelta.exec() == QDialog::Accepted)
        stampa_lunga(parent, elenco, righe, &printer, stampa);
}

void Esportazione::pdf(QWidget *parent, const ElencoLimitato *elenco, const Stampa &stampa)
{
    if(!Accesso::consenti(parent, "esporta."+Accesso::sezioneTabella(elenco->tableName())))
        return;
    const QString file = nome_file(parent, Testi::tr("Esporta PDF"), Testi::tr("File PDF(*.pdf)"), "pdf");
    if(file.isEmpty())
        return;
    const int righe = elenco->totale();
    const bool lunga = righe > RigheConAnteprima;
    if(lunga && !conferma_stampa(parent, righe))
        return;
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(file);
    if(lunga)
        stampa_lunga(parent, elenco, righe, &printer, stampa);
    else
        stampa(&printer, elenco->intero().get());
}

void Esportazione::csv(QWidget *parent, const ElencoLimitato *elenco, const QList<int> &colonne,
                       const QStringList &titoli)
{
    if(!Accesso::consenti(parent, "esporta."+Accesso::sezioneTabella(elenco->tableName())))
        return;
    const QString file = nome_file(parent, Testi::tr("Esporta CSV"), Testi::tr("File CSV(*.csv)"), "csv");
    if(file.isEmpty())
        return;
    bool riuscito = false;
    {
        Avanzamento avanzamento(parent, Testi::tr("Esportazione in corso"));
        const std::unique_ptr<ElencoLimitato> tutto = leggi(avanzamento, elenco, elenco->totale());
        //Il file compare solo se e' completo
        QSaveFile uscita(file);
        if(uscita.open(QIODevice::WriteOnly | QIODevice::Text)){
            //Con questo segno iniziale Excel riconosce le lettere accentate
            uscita.write("\xEF\xBB\xBF");
            QStringList campi;
            for(int c : colonne)
                campi << campo_csv(titoli.value(c));
            uscita.write(campi.join(';').toUtf8()+'\n');
            const int righe = tutto->rowCount();
            for(int r = 0; r < righe; ++r){
                if(r % Passo == 0 && !avanzamento.passo(r, righe, Testi::tr("Scrittura riga %1 di %2...")
                                                        .arg(numero(r), numero(righe))))
                    return;
                campi.clear();
                for(int c : colonne)
                    campi << campo_csv(tutto->data(tutto->index(r, c), Qt::DisplayRole).toString());
                uscita.write(campi.join(';').toUtf8()+'\n');
            }
            riuscito = uscita.commit();
        }
    }
    esito(parent, riuscito);
}

void Esportazione::excel(QWidget *parent, const ElencoLimitato *elenco, const QStringList &titoli)
{
    if(!Accesso::consenti(parent, "esporta."+Accesso::sezioneTabella(elenco->tableName())))
        return;
    const QString file = nome_file(parent, Testi::tr("Esporta Excel"), Testi::tr("File Excel(*.xlsx)"), "xlsx");
    if(file.isEmpty())
        return;
    const int previste = elenco->totale();
    if(previste > RigheExcel && !conferma(parent,
            Testi::tr("Il file Excel avrà %1 righe: servono molta memoria e diversi minuti.\n"
                      "Il formato CSV è molto più veloce.\n\nContinuare?").arg(numero(previste))))
        return;
    bool riuscito = false;
    {
        Avanzamento avanzamento(parent, Testi::tr("Esportazione in corso"));
        try{
            const std::unique_ptr<ElencoLimitato> tutto = leggi(avanzamento, elenco, previste);
            QXlsx::Document documento;
            QXlsx::Format intestazione;
            intestazione.setFontName("OpenSans");
            intestazione.setFontBold(true);
            intestazione.setFontSize(14);
            documento.setRowHeight(1, 30.0);
            const int colonne = tutto->columnCount(), righe = tutto->rowCount();
            for(int c = 0; c < colonne; ++c)
                documento.write(1, 1+c, titoli.value(c), intestazione);
            for(int r = 0; r < righe; ++r){
                if(r % Passo == 0 && !avanzamento.passo(r, righe, Testi::tr("Scrittura riga %1 di %2...")
                                                        .arg(numero(r), numero(righe))))
                    return;
                for(int c = 0; c < colonne; ++c)
                    documento.write(2+r, 1+c, tutto->data(tutto->index(r, c), Qt::DisplayRole).toString());
            }
            //Il salvataggio lavora a parte, cosi' la barra continua a muoversi
            avanzamento.attesa(Testi::tr("Salvataggio del file..."), false);
            const std::unique_ptr<QThread> lavoro(QThread::create([&documento, &riuscito, file](){
                try{
                    riuscito = documento.saveAs(file);
                }
                catch(const std::bad_alloc &){
                    riuscito = false;
                }
            }));
            QEventLoop attesa;
            QObject::connect(lavoro.get(), &QThread::finished, &attesa, &QEventLoop::quit);
            lavoro->start();
            attesa.exec(QEventLoop::ExcludeUserInputEvents);
            lavoro->wait();
        }
        catch(const std::bad_alloc &){
            riuscito = false;
        }
    }
    esito(parent, riuscito);
}
