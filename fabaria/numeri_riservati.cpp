#include "numeri_riservati.h"
#include "databasesql.h"
#include "defines.h"
#include "queryexception.h"

#include <QCoreApplication>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QSqlQuery>

QString NumeriRiservati::blocco(const QString &serie, int anno, int numero)
{
    return QString("%1.%2.%3").arg(serie).arg(anno).arg(numero);
}

void NumeriRiservati::segna(const QString &serie, int anno, int numero)
{
    DatabaseSql::insertQuery("INSERT IGNORE INTO numeri_documento(famiglia,anno,numero) VALUES(?,?,?)",
                             "numeri_documento", QVariantList() << serie << anno << numero);
}

void NumeriRiservati::togli(const QString &serie, int anno, int numero)
{
    DatabaseSql::eliminaQuery("DELETE FROM numeri_documento WHERE famiglia=? AND anno=? AND numero=?",
                              "numeri_documento", QVariantList() << serie << anno << numero);
}

int NumeriRiservati::riserva(const QString &serie, int anno, const std::function<bool(int)> &salvato,
                             const std::function<int()> &primo)
{
    auto errore = [](){
        return InvalidQuery(QCoreApplication::translate("NumeriRiservati",
                            "Non e' stato possibile assegnare il numero: riprovare").toUtf8().constData());
    };

    //Le postazioni scelgono il numero una alla volta
    const DatabaseSql::Blocco scelta("numerazione."+serie, 10);
    if(!scelta.preso())
        throw errore();

    QList<int> sospesi;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT numero FROM numeri_documento WHERE famiglia=? "
                          "AND anno=? ORDER BY numero", QVariantList() << serie << anno);
    while(query.next())
        sospesi << query.value(0).toInt();

    for(int numero : qAsConst(sospesi)){
        if(salvato(numero))
            togli(serie, anno, numero);
        //Un blocco libero: chi aveva quel numero ha rinunciato, o si e' scollegato
        else if(DatabaseSql::blocca(blocco(serie, anno, numero)))
            return numero;
    }

    int numero = qMax(primo(), sospesi.isEmpty() ? 1 : sospesi.last()+1);
    for(int tentativi = 0; tentativi < 1000; ++tentativi, ++numero){
        if(salvato(numero) || !DatabaseSql::blocca(blocco(serie, anno, numero)))
            continue;
        try{
            segna(serie, anno, numero);
        }
        catch(const FabariaException &){
            DatabaseSql::sblocca(blocco(serie, anno, numero));
            throw;
        }
        return numero;
    }
    throw errore();
}

CodiceAnagrafica::CodiceAnagrafica(const QString &tabella, const QString &colonna) :
    tabella(tabella),
    colonna(colonna),
    codice(0)
{
}

CodiceAnagrafica::~CodiceAnagrafica()
{
    lascia();
}

bool CodiceAnagrafica::esiste(int numero) const
{
    return DatabaseSql::selectQueryExec("SELECT "+colonna+" FROM "+tabella+" WHERE "+colonna+"=?",
                                        QVariantList() << numero).next();
}

int CodiceAnagrafica::prendi()
{
    //Il codice tenuto potrebbe essere stato usato senza passare da qui, per esempio importando
    if(codice > 0 && esiste(codice)){
        NumeriRiservati::togli(tabella, 0, codice);
        lascia();
    }
    if(codice <= 0)
        codice = NumeriRiservati::riserva(tabella, 0, [this](int numero){ return esiste(numero); },
                [this](){
            return DatabaseSql::selectQuery("select coalesce(max("+colonna+"),0)+1 from "+tabella,0).toInt();
        });
    return codice;
}

void CodiceAnagrafica::salvato()
{
    if(codice > 0)
        NumeriRiservati::togli(tabella, 0, codice);
}

void CodiceAnagrafica::lascia()
{
    if(codice > 0)
        DatabaseSql::sblocca(NumeriRiservati::blocco(tabella, 0, codice));
    codice = 0;
}

void CodiceAnagrafica::scrivi(QLineEdit *campo)
{
    try{
        const QString nuovo = QString::number(prendi());
        //Il campo non deve far partire la ricerca di un codice esistente
        const QSignalBlocker blocco(campo);
        campo->setText(nuovo);
    }
    catch(const FabariaException &e){
        campo->clear();
        Defines::segnalaErrore(e.what());
    }
}

bool CodiceAnagrafica::conferma(QLineEdit *campo)
{
    if(codice <= 0 || campo->text() != QString::number(codice))
        return true;
    scrivi(campo);
    return !campo->text().isEmpty();
}

void CodiceAnagrafica::concluso()
{
    try{
        if(codice > 0 && esiste(codice))
            salvato();
    }
    catch(const FabariaException &){
        //Il numero in sospeso gia' salvato viene scartato alla prossima assegnazione
    }
    lascia();
}
