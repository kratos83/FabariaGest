#include "databasesql.h"
#include <QRegularExpression>
#include "defines.h"
#include "queryexception.h"

using namespace Defines;

QVariant DatabaseSql::getPreferenzeSql(QString m_value)
{
   QVariant sql_value;
   QSqlQuery query;
   query.prepare("select * from preferenze where id = 1;");
   if(query.exec() && query.next())
   {
       if(m_value == "id")
         sql_value = query.value("id");
       else if(m_value == "menu" )
         sql_value = query.value("menu");
       else if(m_value == "ApplicationFont" )
         sql_value = query.value("ApplicationFont");
       else if(m_value == "ApplicationFont2" )
         sql_value = query.value("ApplicationFont2");
       else if(m_value == "AggEn" )
         sql_value = query.value("AggEn");
       else if(m_value == "AggDis" )
         sql_value = query.value("AggDis");
       else if(m_value == "AutoEn" )
         sql_value = query.value("AutoEn");
       else if(m_value == "AutoDis" )
         sql_value = query.value("AutoDis");
       else if(m_value == "SelTema" )
         sql_value = query.value("SelTema");
       else if(m_value == "EmailServerSmtp" )
         sql_value = query.value("EmailServerSmtp");
       else if(m_value == "EmailServerPortaSmtp" )
         sql_value = query.value("EmailServerPortaSmtp");
       else if(m_value == "EmailServerSSlSmtp" )
         sql_value = query.value("EmailServerSSlSmtp");
       else if(m_value == "EmailServerAuthSmtp" )
         sql_value = query.value("EmailServerAuthSmtp");
       else if(m_value == "EmailServerUserAuthSmtp" )
         sql_value = query.value("EmailServerUserAuthSmtp");
       else if(m_value == "EmailServerPwdAuthSmtp" )
         sql_value = query.value("EmailServerPwdAuthSmtp");
       else if(m_value == "EmailServerAllegatiFattura" )
         sql_value = query.value("EmailServerAllegatiFattura");
       else if(m_value == "EmailServerMail" )
         sql_value = query.value("EmailServerMail");
       else if(m_value == "CartellaDestinazione" )
         sql_value = query.value("CartellaDestinazione");
       else if(m_value == "ListaBancaCheck" )
         sql_value = query.value("ListaBancaCheck");
       else if(m_value == "ListaNomeBanca" )
         sql_value = query.value("ListaNomeBanca");
       else if(m_value == "ListaSelectIva" )
         sql_value = query.value("ListaSelectIva");
       else if(m_value == "ListaIvaCheck" )
         sql_value = query.value("ListaIvaCheck");
       else if(m_value == "Valuta" )
         sql_value = query.value("Valuta");
       else if(m_value == "LinguaMadre" )
         sql_value = query.value("LinguaMadre");
       else if(m_value == "ImageResizeDirImage" )
         sql_value = query.value("ImageResizeDirImage");
       else if(m_value == "ImageResizeLarghezza" )
         sql_value = query.value("ImageResizeLarghezza");
       else if(m_value == "ImageResizeAltezza" )
         sql_value = query.value("ImageResizeAltezza");
   }
   else 
        sql_value = query.lastError().text();
   return sql_value;
}

QString DatabaseSql::bancaPredefinita()
{
    if(!getPreferenzeSql("ListaBancaCheck").toBool())
        return QString();
    return getPreferenzeSql("ListaNomeBanca").toString();
}

void DatabaseSql::insertPreferenze(QString m_preferenze)
{
    QSqlQuery query;
    qDebug() << m_preferenze;
    query.prepare("INSERT INTO preferenze VALUES('1',"+m_preferenze+");");
    if(query.exec())
    {
        LOG_FILE("Inserimento effettuato con successo in preferenze",LOG_INFO_ALL,QIODevice::Append);
    }
    else{
        LOG_FILE("Impossibile inserire in preferenze",LOG_ERROR_ALL,QIODevice::Append);
        LOG_FILE(query.lastError().text(),LOG_ERROR_ALL,QIODevice::Append);
		        throw InvalidQuery(query.lastError().text().toStdString().c_str());   
    }
}

void DatabaseSql::updatePreferenze(QString m_preferenze)
{
    QSqlQuery query;
    qDebug() << m_preferenze;
    query.prepare("UPDATE preferenze SET "+m_preferenze+" WHERE id='1'");
    if(query.exec())
    {
        LOG_FILE("Aggiornamento effettuato con successo in preferenze",LOG_INFO_ALL,QIODevice::Append);
    }
    else{
        LOG_FILE("Impossibile aggiornare in preferenze",LOG_ERROR_ALL,QIODevice::Append);
        LOG_FILE(query.lastError().text(),LOG_ERROR_ALL,QIODevice::Append);
		        throw InvalidQuery(query.lastError().text().toStdString().c_str());   
    }
}

QVariant DatabaseSql::getConfigurazioneSql(QString m_value)
{
   QVariant sql_value;
   QSqlQuery query;
   query.prepare("select * from configurazione where id=1");
   if(query.exec() && query.next())
   {
       if(m_value == "id")
         sql_value = query.value("id");
       else if(m_value == "DatabaseServerIP" )
         sql_value = query.value("DatabaseServerIP");
       else if(m_value == "DatabaseServerPortaDB" )
         sql_value = query.value("DatabaseServerPortaDB");
       else if(m_value == "DatabaseServerNomeDB" )
         sql_value = query.value("DatabaseServerNomeDB");
       else if(m_value == "DatabaseServerUserDB" )
         sql_value = query.value("DatabaseServerUserDB");
       else if(m_value == "DatabaseServerPWD" )
         sql_value = query.value("DatabaseServerPWD");
       else if(m_value == "AziendaID" )
         sql_value = query.value("AziendaID");
       else if(m_value == "Esercizioconfigurazione" )
         sql_value = query.value("Esercizioconfigurazione");
       else if(m_value == "CartellaLOG" )
         sql_value = query.value("CartellaLOG");
       else if(m_value == "MagazzinoNome" )
         sql_value = query.value("MagazzinoNome");
       else if(m_value == "MagazzinoID" )
         sql_value = query.value("MagazzinoID");
       else if(m_value == "BackupDate" )
         sql_value = query.value("BackupDate");
       else if(m_value == "PluginLoad" )
         sql_value = query.value("PluginLoad");
       else if(m_value == "DatabaseLocale" )
         sql_value = query.value("DatabaseLocale");
       else if(m_value == "DatabaseLocaleHost" )
         sql_value = query.value("DatabaseLocaleHost");
       else if(m_value == "DatabaseLocaleDBNome" )
         sql_value = query.value("DatabaseLocaleDBNome");
       else if(m_value == "DatabaseLocaleUserDB" )
         sql_value = query.value("DatabaseLocaleUserDB");
       else if(m_value == "DatabaseLocalePWDDB" )
         sql_value = query.value("DatabaseLocalePWDDB");
       else if(m_value == "DatabaseInitialize" )
         sql_value = query.value("DatabaseInitialize");
       else if(m_value == "VersioneMain" )
         sql_value = query.value("VersioneMain");
       else if(m_value == "MainLicenza" )
         sql_value = query.value("MainLicenza");
       else if(m_value == "VersioneFabariaGest" )
         sql_value = query.value("VersioneFabariaGest");
       else if(m_value == "PosizioneGeometry" )
         sql_value = query.value("PosizioneGeometry");
       else if(m_value == "PosizioneStato" )
         sql_value = query.value("PosizioneStato");
       else if(m_value == "PosizioneMassimizza" )
         sql_value = query.value("PosizioneMassimizza");
       else if(m_value == "PosizionePOS" )
         sql_value = query.value("PosizionePOS");
       else if(m_value == "PosizioneSize" )
         sql_value = query.value("PosizioneSize");
       else if(m_value == "AnnoIns" )
         sql_value = query.value("AnnoIns");
       else if(m_value == "Tutorial")
         sql_value = query.value("Tutorial");
   }
   else 
        sql_value = query.lastError().text();

   return sql_value;
}

void DatabaseSql::insertConfigurazione(QString m_configurazione)
{
    QSqlQuery query;
    query.prepare("INSERT INTO configurazione VALUES("+m_configurazione+")");
    if(query.exec())
    {
        LOG_FILE("Inserimento effettuato con successo in configurazione",LOG_INFO_ALL,QIODevice::Append);
    }
    else{
        LOG_FILE("Impossibile inserire in configurazione",LOG_ERROR_ALL,QIODevice::Append);
        LOG_FILE(query.lastError().text(),LOG_ERROR_ALL,QIODevice::Append);
		    throw InvalidQuery(query.lastError().text().toStdString().c_str());   
    }
}

void DatabaseSql::updateConfigurazione(QString m_configurazione)
{
     QSqlQuery query;
    query.prepare("UPDATE configurazione SET "+m_configurazione+" WHERE id='1'");
    if(query.exec())
    {
        LOG_FILE("Aggiornamento effettuato con successo in configurazione",LOG_INFO_ALL,QIODevice::Append);
    }
    else{
        LOG_FILE("Impossibile aggiornare in configurazione",LOG_ERROR_ALL,QIODevice::Append);
        LOG_FILE(query.lastError().text(),LOG_ERROR_ALL,QIODevice::Append);
		    throw InvalidQuery(query.lastError().text().toStdString().c_str());   
    }
}

//La tabella modificata da un'istruzione; vuota se non scrive o se non interessa alle altre postazioni
static QString tabella_scritta(const QString &testo)
{
    static const QRegularExpression scrittura(
                "^\\s*(?:INSERT(?:\\s+IGNORE)?\\s+INTO|REPLACE\\s+INTO|UPDATE(?:\\s+IGNORE)?|DELETE\\s+FROM)"
                "\\s+`?(\\w+)", QRegularExpression::CaseInsensitiveOption);
    const QString tabella = scrittura.match(testo).captured(1).toLower();
    if(tabella == "fabarialog" || tabella == "revisioni" || tabella == "numeri_documento"
            || tabella == "accessi_utenti")
        return QString();
    return tabella;
}

//Esegue la query, associando gli eventuali valori ai segnaposto
static bool esegui(QSqlQuery &query, const QString &testo, const DatabaseSql::Valori &valori)
{
    bool riuscito;
    //Senza valori l'esecuzione e' diretta: un solo scambio con il server e
    //sono ammesse piu' istruzioni separate da ";"
    if(valori.inOrdine.isEmpty() && valori.perNome.isEmpty())
        riuscito = query.exec(testo);
    else{
        if(!query.prepare(testo))
            return false;
        for(const QVariant &valore : valori.inOrdine)
            query.addBindValue(valore);
        for(auto it = valori.perNome.constBegin(); it != valori.perNome.constEnd(); ++it)
            query.bindValue(it.key(), it.value());
        riuscito = query.exec();
    }
    const QString tabella = riuscito ? tabella_scritta(testo) : QString();
    if(!tabella.isEmpty()){
        //Con piu' istruzioni vanno letti tutti i risultati prima di un'altra query
        while(query.nextResult()){}
        DatabaseSql::segnaModifica(tabella);
    }
    return riuscito;
}

//Registra l'errore e lo restituisce come eccezione
static InvalidQuery registraErrore(const QSqlQuery &query, const QString &messaggio)
{
    const QString errore = query.lastError().text();
    LOG_FILE(messaggio,LOG_ERROR_ALL,QIODevice::Append);
    LOG_FILE(errore,LOG_ERROR_ALL,QIODevice::Append);
    return InvalidQuery(errore.toStdString());
}

QSqlQuery DatabaseSql::selectQueryExec(const QString &query_select, const Valori &valori)
{
    QSqlQuery query;
    if(!esegui(query, query_select, valori))
        registraErrore(query, "Impossibile selezionare");
    return query;
}

QStringList DatabaseSql::selectQueryWhile(const QString &query_select, int m_value, const Valori &valori)
{
    QSqlQuery query;
    if(!esegui(query, query_select, valori))
        throw registraErrore(query, "Impossibile selezionare");

    QStringList m_select;
    while(query.next())
        m_select << query.value(m_value).toString();
    return m_select;
}

QSqlRecord DatabaseSql::selectQueryWhileList(const QString &query_select)
{
    QSqlQueryModel query;
    QSqlRecord m_select;
    query.setQuery(query_select);
    for(int i=0; i < query.rowCount(); i++)
    {
        m_select = query.record(i);
    }
    return m_select;
}

QVariant DatabaseSql::selectQuery(const QString &query_select, int m_value, const Valori &valori)
{
    QSqlQuery query = selectQueryExec(query_select, valori);
    return query.next() ? query.value(m_value) : QVariant();
}

QVariant DatabaseSql::selectQueryString(const QString &query_select, const QString &m_value, const Valori &valori)
{
    QSqlQuery query = selectQueryExec(query_select, valori);
    return query.next() ? query.value(m_value) : QVariant();
}

void DatabaseSql::insertQuery(const QString &query_insert, const QString &m_table, const Valori &valori)
{
    QSqlQuery query;
    if(!esegui(query, query_insert, valori))
        throw registraErrore(query, "Impossibile inserire in "+m_table);
    LOG_FILE("Inserimento effettuato con successo in "+m_table,LOG_INFO_ALL,QIODevice::Append);
}

void DatabaseSql::updateQuery(const QString &query_update, const QString &m_table, const Valori &valori)
{
    QSqlQuery query;
    if(!esegui(query, query_update, valori))
        throw registraErrore(query, "Impossibile aggiornare "+m_table);
    LOG_FILE("Aggiornamento effettuato con successo in "+m_table,LOG_INFO_ALL,QIODevice::Append);
}

void DatabaseSql::eliminaQuery(const QString &query_elimina, const QString &m_table, const Valori &valori)
{
    QSqlQuery query;
    if(!esegui(query, query_elimina, valori))
        throw registraErrore(query, "Impossibile eliminare da "+m_table);
    LOG_FILE("Eliminazione effettuata con successo da "+m_table,LOG_INFO_ALL,QIODevice::Append);
}

void DatabaseSql::queryExec(const QString &query, const QString &table_or_sql, const Valori &valori)
{
    QSqlQuery query_ex;
    if(!esegui(query_ex, query, valori))
        throw registraErrore(query_ex, "Query non effettuata correttamente: "+table_or_sql);
    qDebug() << QString("Query exec effettuata correttamente: "+table_or_sql);
}

bool DatabaseSql::eseguiQuery(const QString &query, const QString &m_table, const Valori &valori,
                              QString *errore)
{
    QSqlQuery query_ex;
    if(esegui(query_ex, query, valori))
        return true;
    if(errore)
        *errore = query_ex.lastError().text();
    registraErrore(query_ex, "Query non riuscita su "+m_table);
    return false;
}

namespace {

//Stato della transazione in corso
int annidamento = 0;
bool daAnnullare = false;
//Righe di log da scrivere a transazione conclusa, perche' un annullamento non le cancelli
QList<QPair<QString,QString> > logInAttesa;

void scrivi_log_in_attesa()
{
    const QList<QPair<QString,QString> > righe = logInAttesa;
    logInAttesa.clear();
    for(const QPair<QString,QString> &riga : righe)
        DatabaseSql::insertQueryLog(riga.first, riga.second);
}

//Tabelle scritte nella transazione in corso
QStringList modificheInAttesa;

void conta_modifica(const QString &tabella)
{
    //Prima dell'aggiornamento del database il contatore non c'e': l'errore si ignora
    QSqlQuery query;
    if(query.prepare("INSERT INTO revisioni(tabella,numero) VALUES(?,1) ON DUPLICATE KEY UPDATE numero=numero+1")){
        query.addBindValue(tabella);
        query.exec();
    }
}

//Il contatore avanza a transazione conclusa: la sua riga non resta bloccata mentre si lavora
void scrivi_modifiche_in_attesa()
{
    const QStringList tabelle = modificheInAttesa;
    modificheInAttesa.clear();
    for(const QString &tabella : tabelle)
        conta_modifica(tabella);
}

//Chiude la transazione piu' esterna annullando le scritture
void annulla()
{
    modificheInAttesa.clear();
    QSqlDatabase::database().rollback();
    scrivi_log_in_attesa();
}

}

DatabaseSql::Transazione::Transazione() :
    confermata(false)
{
    if(annidamento == 0){
        daAnnullare = false;
        QSqlDatabase db = QSqlDatabase::database();
        if(!db.transaction())
            throw InvalidQuery(db.lastError().text().toStdString().c_str());
    }
    ++annidamento;
}

DatabaseSql::Transazione::~Transazione()
{
    if(confermata)
        return;
    daAnnullare = true;
    if(--annidamento == 0)
        annulla();
}

void DatabaseSql::Transazione::conferma()
{
    if(confermata)
        return;
    if(annidamento > 1){
        --annidamento;
        confermata = true;
        return;
    }
    QSqlDatabase db = QSqlDatabase::database();
    if(daAnnullare)
        throw InvalidQuery("Una delle scritture non e' riuscita: le modifiche sono state annullate");
    if(!db.commit()){
        const QString errore = db.lastError().text();
        LOG_FILE("Conferma della transazione non riuscita: "+errore,LOG_ERROR_ALL,QIODevice::Append);
        throw InvalidQuery(errore.toStdString().c_str());
    }
    annidamento = 0;
    confermata = true;
    scrivi_log_in_attesa();
    scrivi_modifiche_in_attesa();
}

bool DatabaseSql::inTransazione()
{
    return annidamento > 0;
}

//Blocchi tenuti da questo programma: il server concederebbe di nuovo lo stesso blocco
//alla stessa connessione
static QStringList blocchiTenuti;

bool DatabaseSql::blocca(const QString &nome, int attesa)
{
    if(blocchiTenuti.contains(nome))
        return false;
    QSqlQuery query = selectQueryExec("SELECT GET_LOCK(CONCAT('fg.',DATABASE(),'.',?),?)",
                                      QVariantList() << nome << attesa);
    if(!query.next() || query.value(0).toInt() != 1)
        return false;
    blocchiTenuti << nome;
    return true;
}

void DatabaseSql::sblocca(const QString &nome)
{
    if(!blocchiTenuti.removeOne(nome))
        return;
    selectQueryExec("SELECT RELEASE_LOCK(CONCAT('fg.',DATABASE(),'.',?))", QVariantList() << nome);
}

QString DatabaseSql::impronta(const QStringList &tabelle)
{
    QVariantList nomi;
    for(const QString &tabella : tabelle)
        nomi << tabella;
    QSqlQuery query = selectQueryExec("SELECT tabella,numero FROM revisioni WHERE tabella IN (?"
                                      +QString(",?").repeated(nomi.size()-1)+") ORDER BY tabella", nomi);
    QString risultato;
    while(query.next())
        risultato += query.value(0).toString()+'='+query.value(1).toString()+';';
    return risultato;
}

bool DatabaseSql::cifrato(const QSqlDatabase &db)
{
    QSqlQuery query(db);
    return query.exec("SHOW SESSION STATUS LIKE 'Ssl_cipher'") && query.next()
            && !query.value(1).toString().isEmpty();
}

bool DatabaseSql::cifratura_imponibile(const QSqlDatabase &db)
{
    //Si richiede solo se e' certo che le postazioni riescono a cifrare: o questo collegamento
    //arriva gia' cifrato dalla rete, o il server e' un MariaDB dalla 11.4, che si fa
    //riconoscere con la password
    const QString host = db.hostName();
    if(!host.isEmpty() && host != "localhost" && host != "127.0.0.1" && host != "::1" && cifrato(db))
        return true;
    QSqlQuery query(db);
    if(!query.exec("SELECT VERSION(),@@have_ssl") || !query.next() || query.value(1).toString() != "YES")
        return false;
    const QString versione = query.value(0).toString();
    return versione.contains("MariaDB", Qt::CaseInsensitive)
            && QVersionNumber::fromString(versione) >= QVersionNumber(11, 4);
}

void DatabaseSql::cifra_account_rete(const QSqlDatabase &db)
{
    if(!cifratura_imponibile(db))
        return;
    QSqlQuery query(db);
    QStringList provenienze;
    //Chi legge l'elenco degli account, di norma root, trova anche quelli limitati a una rete,
    //per esempio '192.168.1.%'. Quello di questo computer non ha bisogno di cifrare
    if(query.exec("SELECT Host FROM mysql.user WHERE User='fabaria_rete' "
                  "AND Host NOT IN ('localhost','127.0.0.1','::1')")){
        while(query.next())
            provenienze << query.value(0).toString();
    }
    else
        //L'amministratore del programma puo' modificare gli account ma non leggerli:
        //resta quello creato dall'installazione
        provenienze << "%";
    for(const QString &da : provenienze){
        const QString chi = "'fabaria_rete'@'"+testoSql(da)+"'";
        //Un obbligo gia' presente, anche piu' severo, quando si puo' vedere resta com'e'
        if(query.exec("SHOW CREATE USER "+chi) && query.next()
                && query.value(0).toString().contains(" REQUIRE ", Qt::CaseInsensitive))
            continue;
        //Senza il permesso di gestire gli utenti il comando viene rifiutato e nulla cambia
        query.exec("ALTER USER IF EXISTS "+chi+" REQUIRE SSL");
    }
}

bool DatabaseSql::apri(QSqlDatabase &db)
{
    //Il driver di Qt cifra solo se riceve un'opzione SSL_: l'elenco dei cifrari vuoto lascia
    //la scelta alla libreria. Un server senza cifratura risponde comunque, in chiaro
    const QString cifrata = "SSL_CIPHER=";
    QStringList opzioni = db.connectOptions().split(';', Qt::SkipEmptyParts);
    opzioni.removeAll(cifrata);
    db.setConnectOptions((opzioni+QStringList(cifrata)).join(';'));
    if(db.open())
        return true;
    //Si riprova in chiaro solo se e' la cifratura a non riuscire: negli altri casi, come la
    //password sbagliata o il server spento, non cambierebbe nulla
    if(db.lastError().nativeErrorCode() != "2026")
        return false;
    db.setConnectOptions(opzioni.join(';'));
    return db.open();
}

bool DatabaseSql::comandoServer(const QSqlDatabase &db, const QString &comando, QString *errore)
{
    QSqlQuery query(db);
    if(query.exec(comando))
        return true;
    if(errore)
        *errore = query.lastError().text();
    return false;
}

void DatabaseSql::segnaModifica(const QString &tabella)
{
    if(annidamento == 0)
        conta_modifica(tabella);
    else if(!modificheInAttesa.contains(tabella))
        modificheInAttesa << tabella;
}

void DatabaseSql::insertQueryLog(const QString &livello, const QString &linea)
{
    if(annidamento > 0){
        logInAttesa << qMakePair(livello, linea);
        return;
    }
    //Non passa da LOG_FILE: un errore del log non deve generare altro log
    QSqlQuery query;
    if(!esegui(query, "INSERT INTO fabarialog(log_error,logo_linea,dataLog) VALUES(?,?,?)",
               QVariantList() << livello << linea << QDate::currentDate().toString("yyyy-MM-dd")))
        qWarning() << "LOG_FILE:" << query.lastError().text() << linea;
}
