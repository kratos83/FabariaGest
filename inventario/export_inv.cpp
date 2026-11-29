#include "export_inv.h"
#include "../fabaria/databasesql.h"
#include "../fabaria/modello_html.h"
#include "../fabaria/settingsmanager.h"
#include "../fabaria/stampa_comune.h"

#include <QApplication>
#include <QDate>
#include <QSqlQuery>

using namespace StampaComune;

void export_inv::stampa_inventario(QPrinter *printer)
{
    //Dentro il programma le impostazioni ci sono gia'
    if(!settingsManager)
        new SettingsManager(qApp);

    QSqlQuery query = DatabaseSql::selectQueryExec(
        "SELECT cod_articolo,codbarre,nome_articolo,unita,quantita,prezzo_unitario,iva,prezzo_s_iva,totale "
        "FROM carico_magazzino ORDER BY cod_articolo");

    QVariantList righe;
    double imponibile = 0, totale = 0;
    while(query.next()){
        auto testo = [&](int colonna){ return query.value(colonna).toString(); };
        aggiungiRiga(righe, {{"cod_articolo", testo(0)}, {"codbarre", testo(1)}, {"nome_articolo", testo(2)},
                             {"unita", testo(3)}, {"quantita", numero(query.value(4))},
                             {"prezzo_unitario", prezzo(query.value(5))}, {"iva", percento(query.value(6))},
                             {"imponibile", euro(query.value(7))}, {"totale", euro(query.value(8))}});
        imponibile += aNumero(query.value(7));
        totale += aNumero(query.value(8));
    }

    QVariantMap dati = datiAzienda();
    dati["data_inventario"] = QDate::currentDate().toString("dd/MM/yyyy");
    dati["righe"] = righe;
    dati["somma_imponibile"] = euro(imponibile);
    dati["somma_iva"] = euro(totale - imponibile);
    dati["somma"] = euro(totale);
    ModelloHtml::stampa(printer, ModelloHtml::componiDaRisorsa("inventario.html", dati), QPageLayout::Landscape);
}
