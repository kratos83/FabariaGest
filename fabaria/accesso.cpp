/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**      
**
** This file is part of the project FabariaGest
**
** LGPLv3 License
**
****************************************************************************/
#include "accesso.h"

#include "databasesql.h"
#include "defines.h"
#include "settingsmanager.h"

#include <QAction>
#include <QApplication>
#include <QDateTime>
#include <QDialog>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSysInfo>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QVersionNumber>

namespace {

class Testi
{
    Q_DECLARE_TR_FUNCTIONS(Accesso)
};

bool entrato = false;
//true finche' l'uscita di chi e' entrato non e' stata registrata
bool da_chiudere = false;
Accesso::Utente utente;

//I comandi di ogni schermata (nome dell'oggetto) e il permesso che serve per usarli
struct Regola {
    const char *finestra;
    const char *permesso;
    const char *comandi;
};

const Regola regole[] = {
    //Anagrafiche
    {"user", "modifica.clienti", "pushButton salva"},
    {"user", "elimina.clienti", "elimina"},
    {"user", "stampa.clienti", "preview"},
    {"user", "esporta.clienti", "esporta_all"},
    {"fornitori", "modifica.fornitori", "nuovo_b salva_b"},
    {"fornitori", "elimina.fornitori", "elimina_b"},
    {"fornitori", "stampa.fornitori", "stampa_b"},
    {"fornitori", "esporta.fornitori", "export_excel"},
    {"agenti", "modifica.agenti", "nuovo salva"},
    {"agenti", "elimina.agenti", "elimina"},
    {"agenti", "stampa.agenti", "stampa"},
    {"agenti", "esporta.agenti", "pdf"},
    //Tabelle di base
    {"banche", "modifica.tabelle", "nuovo_b salva modifica"},
    {"banche", "elimina.tabelle", "elimina_b"},
    {"banche", "esporta.tabelle", "pdf_ex"},
    {"porto", "modifica.tabelle", "nuovo salva"},
    {"porto", "elimina.tabelle", "elimina"},
    {"causali", "modifica.tabelle", "nuovo_b salva_b"},
    {"causali", "elimina.tabelle", "elimina_b"},
    {"iva", "modifica.tabelle", "nuovo_b agg_iva"},
    {"iva", "elimina.tabelle", "del_iva"},
    {"misure", "modifica.tabelle", "nuova_unita save_unita"},
    {"misure", "elimina.tabelle", "del_unita"},
    {"pag", "modifica.tabelle", "nuovo save"},
    {"pag", "elimina.tabelle", "del"},
    {"listino", "modifica.tabelle", "nuovo salva aggiorna"},
    {"listino", "elimina.tabelle", "elimina"},
    {"ListaEmail", "modifica.tabelle", "inserisci salva"},
    {"ListaEmail", "elimina.tabelle", "elimina"},
    {"Comuni", "modifica.tabelle", "insert"},
    {"azienda", "modifica.azienda", "nuova_azienda licenza update_azienda predefinita pushButton_2"},
    {"Magazzino", "modifica.magazzini", "nuovo save_magazzino predefinito"},
    {"Magazzino", "elimina.magazzini", "elimina"},
    {"SelezionaMag", "scrivere", "button_ok"},
    //Articoli e magazzino
    {"articoli", "modifica.articoli", "genera_barre nuovo1 agg_art"},
    {"articoli", "elimina.articoli", "del_art"},
    {"articoli", "stampa.articoli", "print_art pr_bar"},
    {"articoli", "esporta.articoli", "salva_qr"},
    {"articoli", "vedi.tabelle", "buttonCateg m_misura m_iva buttonListino"},
    {"articoli", "modifica.magazzini", "aggMagazzino"},
    {"inserisci_articolo", "scrivere", "agg_art aggiorna"},
    {"carico_mag", "elimina.magazzino", "del_rec"},
    {"carico_mag", "stampa.magazzino", "pr_st"},
    {"carico_mag", "esporta.magazzino", "ex_pdf ex_csv export_excel"},
    {"scarico_mag", "elimina.magazzino", "del_rec"},
    {"scarico_mag", "stampa.magazzino", "pr_st"},
    {"scarico_mag", "esporta.magazzino", "ex_pdf ex_csv esportaexcel"},
    //Documenti
    {"preventivi", "modifica.preventivi", "Aggiungi_2 trasform_2"},
    {"preventivi", "elimina.preventivi", "elimina_2"},
    {"preventivi", "stampa.preventivi", "stampa_2 p_fatt_s_2"},
    {"preventivi", "esporta.preventivi", "pushButton_2"},
    {"preventivi_rg", "modifica.preventivi", "n_riga md_riga el_riga excel ord_insert_row del_riga im_ex_file save_2 agg_fatt_2"},
    {"preventivi_rg", "vedi.clienti", "cliente"},
    {"preventivi_rg", "vedi.fornitori", "fornit"},
    {"ordine", "modifica.ordini", "Aggiungi_3 trasform_3"},
    {"ordine", "elimina.ordini", "elimina_3"},
    {"ordine", "stampa.ordini", "stampa_3 p_fatt_s_3"},
    {"ordine", "esporta.ordini", "pushButton_3"},
    {"ordine_righe", "modifica.ordini", "n_riga md_riga el_riga excel ord_insert_row del_riga im_ex_file save_2 agg_fatt_2"},
    {"ordine_righe", "vedi.clienti", "cliente"},
    {"ordine_righe", "vedi.fornitori", "fornit"},
    {"ddt", "modifica.ddt", "Aggiungi_3 trasform_3"},
    {"ddt", "elimina.ddt", "elimina_3"},
    {"ddt", "stampa.ddt", "stampa_3 p_fatt_s_3"},
    {"ddt", "esporta.ddt", "pushButton_3"},
    {"ddt_righe", "modifica.ddt", "n_riga md_riga el_riga excel save_2 agg_fatt_2"},
    {"ddt_righe", "vedi.clienti", "cliente"},
    {"ddt_righe", "vedi.fornitori", "fornit"},
    {"fattura", "modifica.fatture", "Aggiungi trasform"},
    {"fattura", "elimina.fatture", "elimina"},
    {"fattura", "stampa.fatture", "stampa p_fatt_s"},
    {"fattura", "esporta.fatture", "pushButton"},
    {"fattura_rg", "modifica.fatture", "agg_tot agg_banca n_riga md_riga el_riga excel fatt_insert_row del_riga im_ex_file file_allegato_2 del_file_2 save_2 agg_fatt_2"},
    {"fattura_rg", "vedi.clienti", "cliente"},
    {"fattura_rg", "vedi.fornitori", "fornit"},
    {"fattura_rg", "vedi.tabelle", "banca"},
    {"fattura_rg", "vedi.agenti", "agente"},
    {"fattura_elettronica", "modifica.fatture", "salva"},
    {"fattura_elettronica", "esporta.fatture", "crea"},
    {"fatt_acq", "modifica.acquisti", "Aggiungi"},
    {"fatt_acq", "elimina.acquisti", "elimina"},
    {"fatt_acq", "stampa.acquisti", "stampa"},
    {"fatt_new", "modifica.acquisti", "n_riga md_riga el_riga import_excel_file save agg_fatt"},
    {"fatt_new", "vedi.fornitori", "fornitore_fatt"},
    {"dialog_fattura", "scrivere", "bt_ok"},
    {"dialog_fattura_acq", "scrivere", "bt_ok"},
    {"email_send", "vedi.invio_email", "invia"},
    //Scadenze, registro IVA, statistiche, provvigioni e posta
    {"scadenze", "modifica.scadenze", "aggiorna_db cancella"},
    {"scadenze", "stampa.scadenze", "ant_scadenze dist_riba"},
    {"scadenze", "esporta.scadenze", "esportapdf esportaexcel"},
    {"distinta_riba", "modifica.scadenze", "salda"},
    {"distinta_riba", "stampa.scadenze", "ant_stampa stampa"},
    {"reg_iva", "stampa.registro_iva", "azione_stampa"},
    {"reg_iva", "esporta.registro_iva", "azione_excel azione_pdf"},
    {"cod_fisc", "stampa.codice_fiscale", "actionStampa"},
    {"cod_fisc", "esporta.codice_fiscale", "actionEsporta_in_pdf actionEsporta_in_immagine"},
    {"lista_invio_mail", "stampa.email", "stampa_pdf"},
    {"lista_invio_mail", "esporta.email", "esporta"},
    {"statistiche", "stampa.statistiche", "anteprima"},
    {"statistiche", "esporta.statistiche", "pdf"},
    {"riep_agent", "modifica.provvigioni", "segnaPagate segnaDaPagare ricalcola"},
    {"riep_agent", "stampa.provvigioni", "anteprima"},
    {"riep_agent", "esporta.provvigioni", "pdf"},
    {"chiudi_anno_contabile", "vedi.chiusura_anno", "avvia"},
};

//Disabilita i comandi non consentiti, anche quando la schermata prova a riattivarli
class Guardiano : public QObject
{
public:
    using QObject::QObject;

    bool eventFilter(QObject *oggetto, QEvent *evento) override
    {
        if(evento->type() == QEvent::EnabledChange && oggetto->property("vietato").toBool()){
            QWidget *comando = static_cast<QWidget*>(oggetto);
            if(comando->isEnabled())
                comando->setEnabled(false);
        }
        else if(evento->type() == QEvent::Show && oggetto->isWidgetType())
            controlla(static_cast<QWidget*>(oggetto));
        return false;
    }

private:
    void controlla(QWidget *finestra)
    {
        const QString nome = finestra->objectName();
        if(nome.isEmpty())
            return;
        for(const Regola &regola : regole){
            if(nome != QLatin1String(regola.finestra) || Accesso::puo(regola.permesso))
                continue;
            for(const QString &comando : QString::fromLatin1(regola.comandi).split(' ')){
                if(QWidget *pulsante = finestra->findChild<QWidget*>(comando))
                    vieta(pulsante);
                else if(QAction *azione = finestra->findChild<QAction*>(comando))
                    azione->setEnabled(false);
            }
        }
        //Nelle preferenze restano le impostazioni dell'aspetto
        if(nome == "pref" && !Accesso::puo("modifica.preferenze")){
            if(QTabWidget *schede = finestra->findChild<QTabWidget*>("tabWidget")){
                for(int i = 1; i < schede->count(); ++i)
                    schede->setTabEnabled(i, false);
                schede->setCurrentIndex(0);
            }
        }
    }

    void vieta(QWidget *comando)
    {
        if(comando->property("vietato").toBool())
            return;
        comando->setProperty("vietato", true);
        comando->setToolTip(Testi::tr("Non consentito al tuo utente"));
        comando->installEventFilter(this);
        comando->setEnabled(false);
    }
};

QString account(const QString &nome, const char *da)
{
    return "'"+Defines::testoSql(Accesso::utenteDatabase(nome))+"'@'"+QString::fromLatin1(da)+"'";
}

QString identificatore(QString nome)
{
    return "`"+nome.replace('`', "``")+"`";
}

const char *const provenienze[] = { "%", "localhost" };

//Quali diritti sul database servono a ogni permesso. Cosi' i permessi valgono anche per chi si
//collega al database con il proprio utente senza passare dal programma.
//"permessi": basta averne uno; "*" vale per tutti. Ogni scrittura nuova del programma va aggiunta qui
struct Diritto {
    const char *tabella;
    const char *operazione;
    const char *permessi;
};

//Chi scrive documenti muove anche il magazzino
#define SCRIVE_MERCE "modifica.preventivi elimina.preventivi modifica.ordini elimina.ordini modifica.ddt " \
    "elimina.ddt modifica.fatture elimina.fatture modifica.acquisti elimina.acquisti vedi.rientro"
#define VEDE_MERCE "vedi.articoli vedi.magazzino vedi.preventivi vedi.ordini vedi.ddt vedi.fatture " \
    "vedi.acquisti vedi.statistiche vedi.rientro vedi.ricalcolo"
#define MERCE(tabella, elimina) \
    {tabella, "SELECT", VEDE_MERCE}, \
    {tabella, "INSERT", "modifica.articoli " SCRIVE_MERCE}, \
    {tabella, "UPDATE", "modifica.articoli " SCRIVE_MERCE}, \
    {tabella, "DELETE", elimina}

//Testata, righe e articoli di una famiglia di documenti
#define DOCUMENTI(testata, righe, articoli, sezione, lettori) \
    {testata, "SELECT", lettori}, {righe, "SELECT", lettori}, {articoli, "SELECT", lettori}, \
    {testata, "INSERT", "modifica." sezione}, {righe, "INSERT", "modifica." sezione}, \
    {articoli, "INSERT", "modifica." sezione}, \
    {testata, "UPDATE", "modifica." sezione " vedi.ricalcolo"}, \
    {righe, "UPDATE", "modifica." sezione " vedi.ricalcolo"}, \
    {articoli, "UPDATE", "modifica." sezione " vedi.ricalcolo"}, \
    {testata, "DELETE", "elimina." sezione}, \
    {righe, "DELETE", "modifica." sezione " elimina." sezione}, \
    {articoli, "DELETE", "modifica." sezione " elimina." sezione}

//Un documento trasformato, o quello che ne era nato eliminato, cambia solo queste colonne
#define ORIGINE(testata, articoli, permessi) \
    {testata, "UPDATE (evaso, evaso_id, evaso_anno)", permessi}, \
    {articoli, "UPDATE (qta_magazzino)", permessi " vedi.rientro"}

//Tabelle di base: le leggono tutti, perche' servono a documenti e stampe
#define BASE(tabella) \
    {tabella, "SELECT", "*"}, {tabella, "INSERT", "modifica.tabelle"}, \
    {tabella, "UPDATE", "modifica.tabelle"}, {tabella, "DELETE", "elimina.tabelle"}

#define ALLEGATI(tabella, sezione) \
    {tabella, "SELECT", "vedi." sezione " vedi.invio_email"}, \
    {tabella, "INSERT", "modifica." sezione " vedi.invio_email"}, \
    {tabella, "UPDATE", "modifica." sezione " vedi.invio_email"}, \
    {tabella, "DELETE", "modifica." sezione " elimina." sezione " vedi.invio_email"}

const Diritto diritti[] = {
    BASE("aliquota"), BASE("aspetto_esteriore"), BASE("banca"), BASE("categoria"), BASE("caus_pagam"),
    BASE("causali"), BASE("cond_pagam"), BASE("consegna"), BASE("dett_pagam"), BASE("misura"),
    BASE("pagam"), BASE("porto"), BASE("reg_fiscale"), BASE("tipo_cassa"), BASE("tipo_doc"),
    BASE("tipo_listino"), BASE("tipo_natura"), BASE("vettori"),
    BASE("comuni"), BASE("codcomune"), BASE("paesi"), BASE("stati"),

    {"anno", "SELECT", "*"}, {"anno", "INSERT", "vedi.chiusura_anno"},
    {"azienda", "SELECT", "*"}, {"azienda", "INSERT", "modifica.azienda"},
    {"azienda", "UPDATE", "modifica.azienda vedi.scelta_azienda modifica.fatture esporta.fatture"},
    {"azienda", "DELETE", "modifica.azienda"},
    {"magazzino", "SELECT", "*"}, {"magazzino", "INSERT", "modifica.magazzini"},
    {"magazzino", "UPDATE", "modifica.magazzini vedi.scelta_magazzino"},
    {"magazzino", "DELETE", "elimina.magazzini"},
    {"cedprest_cesscomm", "SELECT", "*"},
    {"cedprest_cesscomm", "INSERT", "modifica.fatture esporta.fatture"},
    {"cedprest_cesscomm", "UPDATE", "modifica.fatture esporta.fatture"},

    {"clienti", "SELECT", "vedi.clienti vedi.preventivi vedi.ordini vedi.ddt vedi.fatture vedi.scadenze "
        "vedi.registro_iva vedi.statistiche vedi.provvigioni vedi.email vedi.invio_email vedi.ricalcolo vedi.rientro"},
    {"clienti", "INSERT", "modifica.clienti"},
    {"clienti", "UPDATE", "modifica.clienti modifica.fatture esporta.fatture"},
    {"clienti", "DELETE", "elimina.clienti"},
    {"fornitori", "SELECT", "vedi.fornitori vedi.acquisti vedi.articoli vedi.magazzino vedi.preventivi vedi.ordini "
        "vedi.ddt vedi.fatture vedi.scadenze vedi.registro_iva vedi.statistiche vedi.email vedi.invio_email vedi.ricalcolo"},
    {"fornitori", "INSERT", "modifica.fornitori"},
    {"fornitori", "UPDATE", "modifica.fornitori modifica.fatture esporta.fatture"},
    {"fornitori", "DELETE", "elimina.fornitori"},
    {"lista_agenti", "SELECT", "vedi.agenti vedi.clienti vedi.preventivi vedi.ordini vedi.ddt vedi.fatture "
        "vedi.provvigioni vedi.statistiche"},
    {"lista_agenti", "INSERT", "modifica.agenti"}, {"lista_agenti", "UPDATE", "modifica.agenti"},
    {"lista_agenti", "DELETE", "elimina.agenti"},
    {"email", "SELECT", "vedi.clienti vedi.fornitori vedi.agenti vedi.tabelle vedi.email vedi.invio_email "
        "vedi.preventivi vedi.ordini vedi.ddt vedi.fatture"},
    {"email", "INSERT", "modifica.clienti modifica.fornitori modifica.agenti modifica.tabelle vedi.invio_email"},
    {"email", "UPDATE", "modifica.clienti modifica.fornitori modifica.agenti modifica.tabelle vedi.invio_email"},
    {"email", "DELETE", "modifica.clienti modifica.fornitori modifica.agenti elimina.clienti elimina.fornitori "
        "elimina.agenti elimina.tabelle"},
    {"lista_invio_mail", "SELECT", "vedi.email vedi.invio_email"},
    {"lista_invio_mail", "INSERT", "vedi.invio_email"},
    ALLEGATI("allegati_email", "fatture"), ALLEGATI("allegati_email_prev", "preventivi"),
    ALLEGATI("allegati_email_ord", "ordini"), ALLEGATI("allegati_email_ddt", "ddt"),

    MERCE("articoli", "elimina.articoli elimina.magazzino"),
    MERCE("carico_magazzino", "elimina.articoli elimina.magazzino " SCRIVE_MERCE),
    MERCE("scarico_mag", "elimina.articoli elimina.magazzino " SCRIVE_MERCE),

    DOCUMENTI("preventivi", "prev_righe", "prev_righe_art", "preventivi",
              "vedi.preventivi vedi.ordini vedi.fatture vedi.statistiche vedi.ricalcolo vedi.rientro"),
    DOCUMENTI("ordine", "ordine_righe", "ordine_righe_art", "ordini",
              "vedi.ordini vedi.preventivi vedi.fatture vedi.statistiche vedi.ricalcolo vedi.rientro"),
    DOCUMENTI("ddt", "ddt_righe", "ddt_righe_art", "ddt",
              "vedi.ddt vedi.fatture vedi.statistiche vedi.ricalcolo"),
    DOCUMENTI("fattura_vendita", "fatture_vendita_righe", "fatture_righe_vendita_art", "fatture",
              "vedi.fatture vedi.scadenze vedi.registro_iva vedi.statistiche vedi.provvigioni vedi.ricalcolo "
              "vedi.rientro"),
    DOCUMENTI("fatture_acq", "fatture_acq_righe", "fatture_righe_acq_art", "acquisti",
              "vedi.acquisti vedi.registro_iva vedi.scadenze vedi.statistiche vedi.ricalcolo"),
    ORIGINE("preventivi", "prev_righe_art", "modifica.ordini elimina.ordini modifica.fatture elimina.fatture"),
    ORIGINE("ordine", "ordine_righe_art", "modifica.fatture elimina.fatture"),
    ORIGINE("ddt", "ddt_righe_art", "modifica.fatture elimina.fatture"),
    {"fatture_righe_vendita_art", "UPDATE (qta_magazzino)", "vedi.rientro"},

    {"scadenze", "SELECT", "vedi.scadenze vedi.fatture vedi.acquisti vedi.clienti vedi.statistiche vedi.ricalcolo"},
    {"scadenze", "INSERT", "modifica.fatture modifica.acquisti"},
    {"scadenze", "UPDATE", "modifica.fatture modifica.acquisti modifica.scadenze stampa.scadenze"},
    {"scadenze", "DELETE", "modifica.scadenze modifica.fatture elimina.fatture modifica.acquisti elimina.acquisti"},
    {"lista_riep_agenti", "SELECT", "vedi.provvigioni vedi.fatture vedi.statistiche vedi.agenti vedi.ricalcolo"},
    {"lista_riep_agenti", "INSERT", "modifica.provvigioni modifica.fatture"},
    {"lista_riep_agenti", "UPDATE", "modifica.provvigioni modifica.fatture"},
    {"lista_riep_agenti", "DELETE", "modifica.provvigioni modifica.fatture elimina.fatture"},
    {"allegati_fattura", "SELECT", "vedi.fatture"},
    {"allegati_fattura", "INSERT", "modifica.fatture"}, {"allegati_fattura", "UPDATE", "modifica.fatture"},
    {"allegati_fattura", "DELETE", "modifica.fatture elimina.fatture"},
    {"fatt_elettronica", "SELECT", "vedi.fatture"},
    {"fatt_elettronica", "INSERT", "modifica.fatture esporta.fatture"},
    {"fatt_elettronica", "UPDATE", "modifica.fatture esporta.fatture"},
    {"fatt_elettronica_dati", "SELECT", "vedi.fatture"},
    {"fatt_elettronica_dati", "INSERT", "modifica.fatture esporta.fatture"},
    {"fatt_elettronica_dati", "UPDATE", "modifica.fatture esporta.fatture"},
    {"fatt_elettronica_dati", "DELETE", "modifica.fatture esporta.fatture elimina.fatture"},
};

#undef SCRIVE_MERCE
#undef VEDE_MERCE
#undef MERCE
#undef DOCUMENTI
#undef ORIGINE
#undef BASE
#undef ALLEGATI

//Da aumentare quando cambiano le regole qui sopra: al primo accesso di un amministratore
//i diritti degli utenti vengono riassegnati
const char *const versione_diritti = "diritti=2";

//Che cosa il server consente per proteggere password e collegamento
struct Protezione {
    //Metodo per le password molto piu' robusto di quello predefinito
    bool ed25519 = false;
    //Se agli utenti che arrivano dalla rete si puo' richiedere la connessione cifrata
    bool ssl = false;
};

Protezione protezione_del_server()
{
    Protezione p;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT COUNT(*) FROM information_schema.plugins "
                                                   "WHERE plugin_name='ed25519' AND plugin_status='ACTIVE'");
    p.ed25519 = query.next() && query.value(0).toInt() > 0;

    //Si richiede solo se e' certo che le postazioni riescono a cifrare: o questo collegamento
    //e' gia' cifrato, o il server e' un MariaDB dalla 11.4, che si fa riconoscere con la password
    query = DatabaseSql::selectQueryExec("SHOW SESSION STATUS LIKE 'Ssl_cipher'");
    p.ssl = query.next() && !query.value(1).toString().isEmpty();
    query = DatabaseSql::selectQueryExec("SELECT VERSION(),@@have_ssl");
    if(!p.ssl && query.next() && query.value(1).toString() == "YES"){
        const QString versione = query.value(0).toString();
        p.ssl = versione.contains("MariaDB", Qt::CaseInsensitive)
                && QVersionNumber::fromString(versione) >= QVersionNumber(11, 4);
    }
    return p;
}

//I diritti di un utente non amministratore su una tabella
QString diritti_su(const QString &tabella, const Accesso::Utente &voce)
{
    const QString nome = tabella.toLower();
    const bool consulta = voce.ruolo == Accesso::Consultazione;
    //Impostazioni, registro e numeri in sospeso li salva anche chi consulta
    if(nome == "configurazione" || nome == "preferenze" || nome == "numeri_documento" || nome == "revisioni"
            || nome == "fabarialog" || nome == "lista_iva_liq_mese_trim")
        return "SELECT, INSERT, UPDATE, DELETE";
    //Nel registro degli accessi si puo' solo aggiungere; l'elenco degli utenti si puo' solo leggere
    if(nome == "accessi_utenti")
        return "INSERT";
    if(nome == "utenti_programma")
        return "SELECT";

    bool prevista = false;
    QStringList concessi;
    for(const Diritto &diritto : diritti){
        if(nome != QLatin1String(diritto.tabella))
            continue;
        prevista = true;
        const QString operazione = QLatin1String(diritto.operazione);
        if(consulta && operazione != "SELECT")
            continue;
        for(const QString &permesso : QString::fromLatin1(diritto.permessi).split(' ', Qt::SkipEmptyParts)){
            if(permesso == "*" || voce.permessi.contains(permesso)){
                if(!concessi.contains(operazione))
                    concessi << operazione;
                break;
            }
        }
    }
    //Tabelle che le regole non conoscono, per esempio di un plugin: come il ruolo
    if(!prevista)
        return consulta ? "SELECT" : "SELECT, INSERT, UPDATE, DELETE";
    //Chi puo' gia' modificare tutta la tabella non ha bisogno anche delle singole colonne
    if(concessi.contains("UPDATE"))
        concessi = concessi.filter(QRegularExpression("^(?!UPDATE \\()"));
    //Senza alcun diritto la tabella non si vedrebbe nemmeno nella struttura del database, e il
    //controllo all'avvio la crederebbe mancante: REFERENCES non permette di leggerne i dati
    if(concessi.isEmpty())
        return "REFERENCES";
    //Due UPDATE su colonne diverse della stessa tabella si possono concedere insieme
    return concessi.join(", ");
}

//Nel database i permessi sono scritti in breve, sezione per sezione: "clienti=vm,ddt=vsx"
const char lettere[] = "vmesx";

QString scrivi_permessi(const QStringList &permessi)
{
    QStringList parti;
    for(const Accesso::Sezione &sezione : Accesso::sezioni()){
        QString scelte;
        const QStringList tutte = Accesso::azioni();
        for(int i = 0; i < tutte.size(); ++i)
            if(permessi.contains(tutte.at(i)+"."+sezione.codice))
                scelte += QLatin1Char(lettere[i]);
        //Si scrivono anche le sezioni senza permessi: cosi' si distingue una scelta
        //da una sezione che quando l'utente e' stato salvato non esisteva
        parti << sezione.codice+"="+scelte;
    }
    //Con quali regole sono stati dati i diritti sul database
    parti << versione_diritti;
    return parti.join(',');
}

QStringList leggi_permessi(const QString &testo)
{
    QStringList permessi;
    const QStringList tutte = Accesso::azioni();
    for(const QString &parte : testo.split(',', Qt::SkipEmptyParts))
        for(const QChar lettera : parte.section('=', 1))
            for(int i = 0; i < tutte.size(); ++i)
                if(lettera == QLatin1Char(lettere[i]))
                    permessi << tutte.at(i)+"."+parte.section('=', 0, 0);
    //Utenti salvati quando queste funzioni non avevano un permesso: conservano quello
    //che potevano gia' fare, finche' l'amministratore non sceglie diversamente
    if(!testo.contains("codice_fiscale=")){
        permessi << "vedi.codice_fiscale" << "stampa.codice_fiscale" << "esporta.codice_fiscale"
                 << "vedi.scelta_anno" << "vedi.scelta_magazzino" << "vedi.invio_email" << "vedi.preferenze";
        //Il report del registro IVA comprendeva stampa ed esportazione
        if(permessi.contains("stampa.registro_iva"))
            permessi << "esporta.registro_iva";
    }
    return permessi;
}

}

QList<Accesso::Sezione> Accesso::sezioni()
{
    const QStringList tutto = azioni();
    return {
        {"clienti", Testi::tr("Clienti"), tutto},
        {"fornitori", Testi::tr("Fornitori"), tutto},
        {"agenti", Testi::tr("Agenti"), tutto},
        {"articoli", Testi::tr("Articoli"), tutto},
        {"tabelle", Testi::tr("Banche, pagamenti, IVA, categorie e altre tabelle"),
                    {"vedi", "modifica", "elimina", "esporta"}},
        {"magazzino", Testi::tr("Carico e scarico magazzino"), {"vedi", "elimina", "stampa", "esporta"}},
        {"preventivi", Testi::tr("Preventivi"), tutto},
        {"ordini", Testi::tr("Ordini"), tutto},
        {"ddt", Testi::tr("DDT"), tutto},
        {"fatture", Testi::tr("Fatture di vendita"), tutto},
        {"acquisti", Testi::tr("Fatture d'acquisto"), {"vedi", "modifica", "elimina", "stampa"}},
        {"scadenze", Testi::tr("Scadenze e riba"), {"vedi", "modifica", "stampa", "esporta"}},
        {"registro_iva", Testi::tr("Registro IVA"), {"vedi", "stampa", "esporta"}},
        {"statistiche", Testi::tr("Statistiche"), {"vedi", "stampa", "esporta"}},
        {"provvigioni", Testi::tr("Situazione agenti e provvigioni"), {"vedi", "modifica", "stampa", "esporta"}},
        {"email", Testi::tr("Storico delle email"), {"vedi", "stampa", "esporta"}},
        {"invio_email", Testi::tr("Invio delle email"), {"vedi"}},
        {"codice_fiscale", Testi::tr("Calcolo del codice fiscale"), {"vedi", "stampa", "esporta"}},
        {"azienda", Testi::tr("Anagrafica azienda"), {"vedi", "modifica"}},
        {"scelta_azienda", Testi::tr("Scelta dell'azienda"), {"vedi"}},
        {"magazzini", Testi::tr("Creazione e gestione dei magazzini"), {"vedi", "modifica", "elimina"}},
        {"scelta_magazzino", Testi::tr("Scelta del magazzino"), {"vedi"}},
        {"scelta_anno", Testi::tr("Scelta dell'anno di esercizio"), {"vedi"}},
        {"chiusura_anno", Testi::tr("Chiusura dell'anno contabile"), {"vedi"}},
        {"ricalcolo", Testi::tr("Ricalcolo degli importi dei documenti"), {"vedi"}},
        {"rientro", Testi::tr("Rientro in magazzino di preventivi e ordini"), {"vedi"}},
        {"preferenze", Testi::tr("Preferenze (modifica: tutte le impostazioni)"), {"vedi", "modifica"}},
        {"plugin", Testi::tr("Plugin"), {"vedi"}},
    };
}

bool Accesso::scrive(const QString &sezione)
{
    static const QStringList funzioni{"invio_email", "scelta_azienda", "scelta_magazzino", "chiusura_anno",
                                      "ricalcolo", "rientro", "plugin"};
    return funzioni.contains(sezione);
}

QStringList Accesso::azioni()
{
    return {"vedi", "modifica", "elimina", "stampa", "esporta"};
}

QString Accesso::nomeAzione(const QString &azione)
{
    if(azione == "vedi")
        return Testi::tr("Vede");
    if(azione == "modifica")
        return Testi::tr("Inserisce e modifica");
    if(azione == "elimina")
        return Testi::tr("Elimina");
    if(azione == "stampa")
        return Testi::tr("Stampa");
    return Testi::tr("Esporta");
}

QString Accesso::sezioneTabella(const QString &tabella)
{
    const QString nome = QString(tabella).remove('`');
    if(nome == "clienti" || nome == "fornitori" || nome == "articoli" || nome == "preventivi" || nome == "ddt")
        return nome;
    if(nome == "lista_agenti")
        return "agenti";
    if(nome == "carico_magazzino" || nome == "scarico_mag")
        return "magazzino";
    if(nome == "ordine")
        return "ordini";
    if(nome == "fattura_vendita")
        return "fatture";
    if(nome == "fatture_acq")
        return "acquisti";
    if(nome == "scadenze")
        return "scadenze";
    if(nome == "lista_invio_mail")
        return "email";
    return "tabelle";
}

QStringList Accesso::predefiniti(Ruolo ruolo)
{
    QStringList permessi;
    for(const Sezione &sezione : sezioni()){
        for(const QString &azione : sezione.azioni){
            //Chi consulta parte dal solo vedere; i documenti li elimina, e stampa ed esporta, chi viene scelto
            const bool documento = sezione.codice == "preventivi" || sezione.codice == "ordini"
                    || sezione.codice == "ddt" || sezione.codice == "fatture" || sezione.codice == "acquisti";
            const bool da_concedere = azione == "stampa" || azione == "esporta" || (azione == "elimina" && documento);
            //Le funzioni che riguardano tutti partono spente: le concede l'amministratore
            static const QStringList riservate{"azienda", "scelta_azienda", "magazzini", "chiusura_anno",
                                               "ricalcolo", "rientro", "plugin"};
            const bool riservata = riservate.contains(sezione.codice)
                    || (sezione.codice == "preferenze" && azione != "vedi");
            if(ruolo != Amministratore && (riservata || (ruolo == Consultazione && scrive(sezione.codice))))
                continue;
            if(ruolo == Consultazione ? azione != "vedi" : (ruolo == Operatore && da_concedere))
                continue;
            permessi << azione+"."+sezione.codice;
        }
    }
    return permessi;
}

QString Accesso::codiceRuolo(Ruolo ruolo)
{
    return ruolo == Amministratore ? "amministratore" : ruolo == Operatore ? "operatore" : "consultazione";
}

Accesso::Ruolo Accesso::ruoloDaCodice(const QString &codice)
{
    //Un codice sconosciuto vale il ruolo con meno permessi
    return codice == "amministratore" ? Amministratore : codice == "operatore" ? Operatore : Consultazione;
}

QString Accesso::nomeRuolo(Ruolo ruolo)
{
    return ruolo == Amministratore ? Testi::tr("Amministratore")
           : ruolo == Operatore ? Testi::tr("Operatore") : Testi::tr("Consultazione");
}

bool Accesso::attivo()
{
    return entrato;
}

Accesso::Utente Accesso::corrente()
{
    return utente;
}

bool Accesso::amministratore()
{
    return !entrato || utente.ruolo == Amministratore;
}

bool Accesso::puo(const QString &permesso)
{
    if(amministratore())
        return true;
    if(permesso == "amministrare")
        return false;
    if(permesso == "scrivere")
        return utente.ruolo != Consultazione;
    if(utente.ruolo == Consultazione && (permesso.startsWith("modifica.") || permesso.startsWith("elimina.")
                                         || scrive(permesso.section('.', 1))))
        return false;
    return utente.permessi.contains(permesso);
}

bool Accesso::consenti(QWidget *finestra, const QString &permesso)
{
    if(puo(permesso))
        return true;
    QMessageBox::information(finestra, "FabariaGest",
                             Testi::tr("Il tuo utente non può eseguire questa operazione."));
    return false;
}

QLineEdit *Accesso::campoPassword(QWidget *parent)
{
    QLineEdit *campo = new QLineEdit(parent);
    campo->setEchoMode(QLineEdit::Password);
    QAction *occhio = campo->addAction(QIcon::fromTheme("occhio"), QLineEdit::TrailingPosition);
    occhio->setToolTip(Testi::tr("Mostra la password"));
    occhio->setCheckable(true);
    QObject::connect(occhio, &QAction::toggled, campo, [campo, occhio](bool vista){
        campo->setEchoMode(vista ? QLineEdit::Normal : QLineEdit::Password);
        occhio->setIcon(QIcon::fromTheme(vista ? "occhio_chiuso" : "occhio"));
        occhio->setToolTip(vista ? Testi::tr("Nascondi la password") : Testi::tr("Mostra la password"));
    });
    return campo;
}

void Accesso::proteggiSchermate()
{
    if(!amministratore())
        qApp->installEventFilter(new Guardiano(qApp));
}

bool Accesso::richiesto(const QSqlDatabase &db)
{
    if(!db.tables().contains("utenti_programma", Qt::CaseInsensitive))
        return false;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT COUNT(*) FROM utenti_programma WHERE attivo=1");
    return query.next() && query.value(0).toInt() > 0;
}

//Legge ruolo e permessi di chi si e' collegato; false se non e' un utente attivo
static bool leggi_utente(const QString &nome)
{
    for(const Accesso::Utente &voce : Accesso::elenco()){
        if(voce.nome.compare(nome, Qt::CaseInsensitive) == 0 && voce.attivo){
            utente = voce;
            entrato = true;
            return true;
        }
    }
    return false;
}

//Distingue i database per i tentativi in attesa
static QString quale_database(const QSqlDatabase &db)
{
    return db.hostName()+"/"+db.databaseName();
}

//Un tentativo fallito non si puo' scrivere, perche' non si e' collegati: resta su questo
//computer fino al primo accesso che riesce
static void annota_tentativo(SettingsManager *impostazioni, const QSqlDatabase &db,
                             const QString &nome, const QString &evento)
{
    QStringList attesa = impostazioni->generalValue("Accesso/tentativi").toStringList();
    attesa << QStringList({quale_database(db), nome,
                           QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"), evento}).join("|");
    while(attesa.size() > 50)
        attesa.removeFirst();
    impostazioni->setGeneralValue("Accesso/tentativi", attesa);
}

void Accesso::registraAccesso(SettingsManager *impostazioni)
{
    if(!entrato)
        return;
    const QSqlDatabase db = QSqlDatabase::database();
    const QString computer = QSysInfo::machineHostName().left(100);
    QStringList restano;
    for(const QString &voce : impostazioni->generalValue("Accesso/tentativi").toStringList()){
        const QStringList parti = voce.split('|');
        if(parti.size() != 4)
            continue;
        if(parti.at(0) != quale_database(db)
                || !DatabaseSql::eseguiQuery(
                    "INSERT INTO accessi_utenti(nome_utente,data_ora,computer,evento) VALUES(?,?,?,?)",
                    "accessi_utenti", QVariantList{parti.at(1), parti.at(2), computer, parti.at(3)}))
            restano << voce;
    }
    impostazioni->setGeneralValue("Accesso/tentativi", restano);

    da_chiudere = DatabaseSql::eseguiQuery("INSERT INTO accessi_utenti(nome_utente,computer,evento) VALUES(?,?,'accesso')",
                                           "accessi_utenti", QVariantList{utente.nome, computer});
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, [](){ Accesso::registraUscita(); });
}

void Accesso::registraUscita()
{
    if(!da_chiudere)
        return;
    da_chiudere = false;
    DatabaseSql::eseguiQuery("INSERT INTO accessi_utenti(nome_utente,computer,evento) VALUES(?,?,'uscita')",
                             "accessi_utenti", QVariantList{utente.nome, QSysInfo::machineHostName().left(100)});
}

bool Accesso::accedi(QSqlDatabase db, SettingsManager *impostazioni)
{
    //Con l'accesso degli utenti le credenziali comuni non servono piu' su questo computer
    if(impostazioni->generalValue("DatabaseServer/userdb").toString().startsWith("fg_")){
        impostazioni->setGeneralValue("DatabaseServer/userdb", QString());
        impostazioni->setGeneralValue("DatabaseServer/passdb", QString());
    }

    QDialog finestra;
    finestra.setWindowTitle(Testi::tr("Accesso a FabariaGest"));
    finestra.setWindowIcon(QIcon(":/images/logo4.png"));

    QLabel *logo = new QLabel(&finestra);
    logo->setPixmap(QPixmap(":/images/logo4.png").scaledToWidth(220, Qt::SmoothTransformation));
    logo->setAlignment(Qt::AlignCenter);
    QLabel *titolo = new QLabel(Testi::tr("Benvenuto"), &finestra);
    titolo->setProperty("titolo", true);
    titolo->setAlignment(Qt::AlignCenter);
    const QString server = db.hostName().isEmpty() || db.hostName() == "localhost"
            ? Testi::tr("questo computer") : db.hostName();
    QLabel *dove = new QLabel(Testi::tr("Database %1 su %2").arg(db.databaseName(), server), &finestra);
    dove->setProperty("tenue", true);
    dove->setAlignment(Qt::AlignCenter);

    QFrame *scheda = new QFrame(&finestra);
    scheda->setProperty("scheda", true);
    QLineEdit *nome = new QLineEdit(impostazioni->generalValue("Accesso/ultimo_utente").toString(), scheda);
    nome->addAction(QIcon::fromTheme("utenti"), QLineEdit::LeadingPosition);
    nome->setPlaceholderText(Testi::tr("Nome utente"));
    nome->setProperty("grande", true);
    QLineEdit *password = campoPassword(scheda);
    password->addAction(QIcon::fromTheme("tessera"), QLineEdit::LeadingPosition);
    password->setPlaceholderText(Testi::tr("Password"));
    password->setProperty("grande", true);
    QLabel *avviso = new QLabel(scheda);
    avviso->setProperty("avviso", true);
    avviso->setWordWrap(true);
    avviso->hide();
    QPushButton *entra = new QPushButton(QIcon::fromTheme("avanti"), Testi::tr("Accedi"), scheda);
    entra->setProperty("primario", true);
    entra->setProperty("grande", true);
    entra->setDefault(true);

    QVBoxLayout *campi = new QVBoxLayout(scheda);
    campi->setContentsMargins(20, 18, 20, 20);
    campi->setSpacing(6);
    campi->addWidget(new QLabel(Testi::tr("Utente"), scheda));
    campi->addWidget(nome);
    campi->addSpacing(6);
    campi->addWidget(new QLabel(Testi::tr("Password"), scheda));
    campi->addWidget(password);
    campi->addSpacing(8);
    campi->addWidget(avviso);
    campi->addWidget(entra);

    QPushButton *collegamento = new QPushButton(Testi::tr("Cambia database..."), &finestra);
    QPushButton *esci = new QPushButton(Testi::tr("Esci"), &finestra);
    for(QPushButton *p : {collegamento, esci}){
        p->setProperty("collegamento", true);
        p->setAutoDefault(false);
        p->setCursor(Qt::PointingHandCursor);
    }
    QHBoxLayout *sotto = new QHBoxLayout;
    sotto->addWidget(collegamento);
    sotto->addStretch();
    sotto->addWidget(esci);

    QVBoxLayout *disposizione = new QVBoxLayout(&finestra);
    disposizione->setContentsMargins(28, 24, 28, 18);
    disposizione->setSizeConstraint(QLayout::SetFixedSize);
    disposizione->addWidget(logo);
    disposizione->addWidget(titolo);
    disposizione->addWidget(dove);
    disposizione->addSpacing(10);
    disposizione->addWidget(scheda);
    disposizione->addLayout(sotto);
    scheda->setFixedWidth(360);

    QObject::connect(esci, &QPushButton::clicked, &finestra, &QDialog::reject);
    //Cambiare database non da' accesso a quello protetto
    QObject::connect(collegamento, &QPushButton::clicked, &finestra, [&](){
        impostazioni->setGeneralValue("Database/accesso_utenti", false);
        impostazioni->setGeneralValue("Database/procedura_guidata", true);
        QProcess::startDetached(QCoreApplication::applicationFilePath(), QStringList());
        finestra.reject();
    });
    //La finestra si chiude solo quando l'accesso riesce
    QObject::connect(entra, &QPushButton::clicked, &finestra, [&](){
        const QString chi = nome->text().trimmed().toLower();
        QString problema;
        QApplication::setOverrideCursor(Qt::WaitCursor);
        db.close();
        db.setUserName(utenteDatabase(chi));
        db.setPassword(password->text());
        if(!nomeValido(chi) || password->text().isEmpty())
            problema = Testi::tr("Scrivi utente e password.");
        else if(!DatabaseSql::apri(db)){
            //Si annotano solo i rifiuti del server, non i collegamenti che mancano
            const QString codice = db.lastError().nativeErrorCode();
            const bool disattivato = codice == "4151" || codice == "3118";
            if(disattivato || codice == "1045")
                annota_tentativo(impostazioni, db, chi, disattivato ? "bloccato" : "fallito");
            problema = disattivato ? Testi::tr("Utente disattivato: rivolgiti all'amministratore.")
                                   : Testi::tr("Accesso non riuscito: controlla utente, password e collegamento.");
        }
        else if(!leggi_utente(chi)){
            problema = Testi::tr("L'utente non è attivo in questo database.");
            db.close();
        }
        QApplication::restoreOverrideCursor();
        if(problema.isEmpty()){
            impostazioni->setGeneralValue("Accesso/ultimo_utente", chi);
            finestra.accept();
            return;
        }
        avviso->setText(problema);
        avviso->setToolTip(db.lastError().text());
        avviso->show();
        password->clear();
        password->setFocus();
    });
    (nome->text().isEmpty() ? nome : password)->setFocus();
    return finestra.exec() == QDialog::Accepted;
}

QString Accesso::utenteDatabase(const QString &nome)
{
    //Il prefisso evita di toccare gli altri utenti del server
    return "fg_"+nome;
}

bool Accesso::nomeValido(const QString &nome)
{
    static const QRegularExpression regola("^[a-z0-9._-]{2,28}$");
    return regola.match(nome).hasMatch();
}

QList<Accesso::Utente> Accesso::elenco()
{
    QList<Utente> utenti;
    QSqlQuery query = DatabaseSql::selectQueryExec(
            "SELECT nome_utente,descrizione,ruolo,permessi,attivo FROM utenti_programma ORDER BY nome_utente");
    while(query.next()){
        Utente voce;
        voce.nome = query.value(0).toString();
        voce.descrizione = query.value(1).toString();
        voce.ruolo = ruoloDaCodice(query.value(2).toString());
        voce.permessi = leggi_permessi(query.value(3).toString());
        voce.attivo = query.value(4).toBool();
        utenti << voce;
    }
    return utenti;
}

QStringList Accesso::comandiUtente(const QSqlDatabase &db, const Utente &voce, const QString &password,
                                   bool password_robusta)
{
    QStringList comandi;
    const QString database = identificatore(db.databaseName());
    const Protezione protetto = protezione_del_server();
    for(const char *da : provenienze){
        const QString chi = account(voce.nome, da);
        if(!password.isEmpty()){
            const QString segreta = "'"+Defines::testoSql(password)+"'";
            const QString come = password_robusta && protetto.ed25519
                    ? " IDENTIFIED VIA ed25519 USING PASSWORD("+segreta+")" : " IDENTIFIED BY "+segreta;
            comandi << "CREATE USER IF NOT EXISTS "+chi+come << "ALTER USER "+chi+come;
        }
        //Chi arriva dalla rete deve cifrare il collegamento; su questo computer non serve
        const bool dalla_rete = QLatin1String(da) == QLatin1String("%");
        comandi << "ALTER USER "+chi+(dalla_rete && protetto.ssl ? " REQUIRE SSL" : " REQUIRE NONE");
        comandi << "ALTER USER "+chi+(voce.attivo ? " ACCOUNT UNLOCK" : " ACCOUNT LOCK");
        if(voce.ruolo == Amministratore){
            //Nel nome del database il trattino basso vale come carattere qualsiasi
            comandi << "GRANT ALL PRIVILEGES ON "+QString(database).replace('_', "\\_")+".* TO "+chi+" WITH GRANT OPTION"
                    << "GRANT CREATE USER ON *.* TO "+chi+" WITH GRANT OPTION";
            continue;
        }
        //Si riparte da zero: un permesso tolto deve sparire anche dal database. A un
        //amministratore non si toglie nulla: potrebbe essere chi sta lavorando
        comandi << "REVOKE ALL PRIVILEGES, GRANT OPTION FROM "+chi;
        //Le tabelle una per una, secondo i permessi assegnati
        for(const QString &tabella : db.tables())
            comandi << "GRANT "+diritti_su(tabella, voce)+" ON "+database+"."+identificatore(tabella)+" TO "+chi;
    }
    comandi << "REPLACE INTO "+database+".utenti_programma(nome_utente,descrizione,ruolo,permessi,attivo) VALUES('"
               +Defines::testoSql(voce.nome)+"','"+Defines::testoSql(voce.descrizione)+"','"
               +codiceRuolo(voce.ruolo)+"','"+Defines::testoSql(scrivi_permessi(voce.permessi))+"',"
               +(voce.attivo ? "1" : "0")+")";
    return comandi;
}

bool Accesso::esegui(const QSqlDatabase &db, const QStringList &comandi, QString *errore)
{
    for(const QString &comando : comandi)
        if(!DatabaseSql::comandoServer(db, comando, errore))
            return false;
    return true;
}

bool Accesso::salva(const QSqlDatabase &db, const Utente &voce, const QString &password, QString *errore)
{
    if(!esegui(db, comandiUtente(db, voce, password), errore))
        return false;
    if(password.isEmpty() || !protezione_del_server().ed25519)
        return true;

    //Se questo computer non ha il modulo per il metodo robusto nessuno potrebbe entrare:
    //si prova, e nel caso si torna al metodo predefinito
    const QString nome = "prova_password";
    QString codice;
    {
        QSqlDatabase prova = QSqlDatabase::cloneDatabase(db, nome);
        prova.setUserName(utenteDatabase(voce.nome));
        prova.setPassword(password);
        if(!DatabaseSql::apri(prova))
            codice = prova.lastError().nativeErrorCode();
        prova.close();
    }
    QSqlDatabase::removeDatabase(nome);
    if(codice != "2059" && codice != "1251")
        return true;
    return esegui(db, comandiUtente(db, voce, password, false), errore);
}

bool Accesso::elimina(const QSqlDatabase &db, const QString &nome, QString *errore)
{
    return esegui(db, {"DROP USER IF EXISTS "+account(nome, provenienze[0])+", "+account(nome, provenienze[1]),
                       "DELETE FROM utenti_programma WHERE nome_utente='"+Defines::testoSql(nome)+"'"}, errore);
}

void Accesso::riassegna()
{
    if(!entrato || utente.ruolo != Amministratore)
        return;
    const QSqlDatabase db = QSqlDatabase::database();
    QStringList falliti;
    QString dettagli;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    for(const Utente &voce : elenco()){
        QString errore;
        if(!esegui(db, comandiUtente(db, voce, QString()), &errore)){
            falliti << voce.nome;
            dettagli += voce.nome+": "+errore+"\n";
        }
    }
    QApplication::restoreOverrideCursor();
    if(falliti.isEmpty())
        return;
    QMessageBox avviso(QMessageBox::Warning, "FabariaGest",
                       Testi::tr("Non è stato possibile aggiornare sul database i diritti di: %1. Apri Utenti e "
                                 "permessi e salva di nuovo questi utenti.").arg(falliti.join(", ")));
    avviso.setDetailedText(dettagli);
    avviso.exec();
}

void Accesso::allineaDiritti()
{
    if(!entrato || utente.ruolo != Amministratore)
        return;
    QSqlQuery query = DatabaseSql::selectQueryExec(
                "SELECT COUNT(*) FROM utenti_programma WHERE ruolo<>? AND INSTR(COALESCE(permessi,''),?)=0",
                QVariantList() << codiceRuolo(Amministratore) << QString(versione_diritti));
    if(query.next() && query.value(0).toInt() > 0)
        riassegna();
}
