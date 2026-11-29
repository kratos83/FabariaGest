#ifndef DATABASESQL_H
#define DATABASESQL_H

#include <QtCore>
#include <QtSql>
#include <iostream>
#include <QtWidgets>

namespace DatabaseSql {

//Valori da associare ai segnaposto di una query: in ordine (?) oppure per nome (:nome)
struct Valori {
    QVariantList inOrdine;
    QVariantMap perNome;

    Valori() {}
    Valori(const QVariantList &valori) : inOrdine(valori) {}
    Valori(const QVariantMap &valori) : perNome(valori) {}
};


 //Seleziona preferenze dal sql
QVariant getPreferenzeSql(QString m_value);

//Banca scelta nelle preferenze, vuota se non e' impostata come predefinita
QString bancaPredefinita();

//Seleziona configurazione dal sql
QVariant getConfigurazioneSql(QString m_value);

//Insert sql preferenze
void insertPreferenze(QString m_preferenze);

//Update sql preferenze
void updatePreferenze(QString m_preferenze);

//Insert sql configurazione
void insertConfigurazione(QString m_configurazione);

//Update sql preferenze
void updateConfigurazione(QString m_configurazione);

//Select Query
QStringList selectQueryWhile(const QString &query_select, int m_value, const Valori &valori = Valori());
QVariant selectQuery(const QString &query_select, int m_value, const Valori &valori = Valori());
QVariant selectQueryString(const QString &query_select, const QString &m_value, const Valori &valori = Valori());
QSqlRecord selectQueryWhileList(const QString &query_select);

//Select da scorrere con next(): se fallisce l'errore viene registrato e il risultato e' vuoto
QSqlQuery selectQueryExec(const QString &query_select, const Valori &valori = Valori());

//Insert, update ed elimina: in caso di errore registrano il log e lanciano InvalidQuery
void insertQuery(const QString &query_insert, const QString &m_table, const Valori &valori = Valori());

//Update query
void updateQuery(const QString &query_update, const QString &m_table, const Valori &valori = Valori());

//EliminaQuery
void eliminaQuery(const QString &query_elimina, const QString &m_table, const Valori &valori = Valori());

//Query exec
void queryExec(const QString &query, const QString &table_or_sql, const Valori &valori = Valori());

//Scrittura che non interrompe il chiamante: restituisce false e registra l'errore
bool eseguiQuery(const QString &query, const QString &m_table, const Valori &valori = Valori(),
                 QString *errore = nullptr);

//Transazione sul database: se non viene confermata, distruggendo l'oggetto si annulla.
//Le transazioni si possono annidare: contano come una sola, quella piu' esterna, e
//se una di quelle interne non viene confermata si annulla tutto
class Transazione
{
public:
    Transazione();
    ~Transazione();
    //Rende definitive le scritture; lancia InvalidQuery se non riesce
    void conferma();

private:
    bool confermata;
    Q_DISABLE_COPY(Transazione)
};

//Riga nella tabella del log (usata da Defines::LOG_FILE)
void insertQueryLog(const QString &livello, const QString &linea);
};

#endif // DATABASESQL_H
