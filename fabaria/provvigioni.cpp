#include "provvigioni.h"
#include "databasesql.h"
#include "documenti.h"
#include "righe_documento.h"

#include <QCoreApplication>
#include <QHash>
#include <QMap>
#include <QSqlQuery>

#include <cmath>

namespace {

typedef QPair<int,int> Chiave;  //numero e anno della fattura

double merceDa(const QMap<double,double> &imponibili, double sconto1, double sconto2, double sconto3)
{
    //Le spese non entrano; il segno della nota di credito nemmeno
    return std::fabs(RigheDocumento::calcolaTotali(imponibili, sconto1, sconto2, sconto3, 0).imponibile);
}

//La merce di tutte le fatture che hanno una provvigione, con due sole letture
QHash<Chiave,double> merceFatture()
{
    const QString conProvvigione = " WHERE EXISTS(SELECT 1 FROM lista_riep_agenti r "
                                   "WHERE r.id_fattura=x.id AND r.anno_ins=x.anno_ins)";

    QHash<Chiave,QMap<double,double> > imponibili;
    QSqlQuery righe = DatabaseSql::selectQueryExec("SELECT x.id,x.anno_ins,COALESCE(x.iva,0),"
        "COALESCE(SUM(x.prezzo_s_iva),0) FROM "+Documenti::fatture_vendita().articoli+" x"+conProvvigione
        +" GROUP BY x.id,x.anno_ins,COALESCE(x.iva,0)");
    while(righe.next())
        imponibili[Chiave(righe.value(0).toInt(), righe.value(1).toInt())][righe.value(2).toDouble()]
                += righe.value(3).toDouble();

    QHash<Chiave,double> merce;
    QSqlQuery sconti = DatabaseSql::selectQueryExec("SELECT x.id,x.anno_ins,x.sconto_1,x.sconto_2,x.sconto_3 FROM "
        +Documenti::fatture_vendita().dettaglio+" x"+conProvvigione);
    while(sconti.next()){
        const Chiave chiave(sconti.value(0).toInt(), sconti.value(1).toInt());
        merce[chiave] = merceDa(imponibili.value(chiave), sconti.value(2).toDouble(),
                                sconti.value(3).toDouble(), sconti.value(4).toDouble());
    }
    return merce;
}

void somma(Provvigioni::Riepilogo &r, const Provvigioni::Voce &v)
{
    ++r.documenti;
    r.merce += v.merce;
    r.totale += v.importo;
    (v.pagata ? r.pagate : r.daPagare) += v.importo;
}

}

double Provvigioni::merce(int numero, int anno)
{
    QSqlQuery sconti = DatabaseSql::selectQueryExec("SELECT sconto_1,sconto_2,sconto_3 FROM "
        +Documenti::fatture_vendita().dettaglio+" WHERE id=? AND anno_ins=?", QVariantList() << numero << anno);
    const bool trovata = sconti.next();
    const RigheDocumento::Documento documento = Documenti::righe(Documenti::fatture_vendita(), numero, anno, QString());
    return merceDa(RigheDocumento::imponibiliPerAliquota(documento, anno),
                   trovata ? sconti.value(0).toDouble() : 0, trovata ? sconti.value(1).toDouble() : 0,
                   trovata ? sconti.value(2).toDouble() : 0);
}

double Provvigioni::importo(double merce, double percentuale)
{
    return std::round(merce*percentuale)/100;
}

QList<Provvigioni::Voce> Provvigioni::elenco(const Filtro &filtro)
{
    QStringList condizioni;
    QVariantList valori;
    if(!filtro.agente.isEmpty()){
        condizioni << "TRIM(r.agente)=?";
        valori << filtro.agente;
    }
    if(filtro.anno){
        condizioni << "r.anno_ins=?";
        valori << filtro.anno;
    }
    if(filtro.mese){
        condizioni << "MONTH(r.data)=?";
        valori << filtro.mese;
    }
    if(filtro.stato != Tutte)
        condizioni << QString("COALESCE(r.flag_agenti,'N')%1'P'").arg(filtro.stato == Pagate ? "=" : "<>");

    const QHash<Chiave,double> basi = merceFatture();
    QSqlQuery query = DatabaseSql::selectQueryExec(
        "SELECT r.id,TRIM(r.agente),r.id_agente,r.id_fattura,r.anno_ins,r.data,r.provvigione,r.importo,"
        "r.flag_agenti,f.id,f.tipo_fattura,f.fornitore FROM lista_riep_agenti r "
        "LEFT JOIN "+Documenti::fatture_vendita().testata+" f ON f.id=r.id_fattura AND f.anno_ins=r.anno_ins"
        +(condizioni.isEmpty() ? QString() : " WHERE "+condizioni.join(" AND "))
        +" ORDER BY r.data,r.anno_ins,r.id_fattura,r.id", valori);

    QList<Voce> voci;
    while(query.next()){
        Voce v;
        v.id = query.value(0).toInt();
        v.agente = query.value(1).toString();
        v.idAgente = query.value(2).toInt();
        v.numero = query.value(3).toInt();
        v.anno = query.value(4).toInt();
        v.data = query.value(5).toDate();
        v.percentuale = query.value(6).toDouble();
        v.importo = query.value(7).toDouble();
        v.pagata = query.value(8).toString() == "P";
        v.conDocumento = !query.isNull(9);
        v.tipo = query.value(10).toString();
        v.cliente = query.value(11).toString();
        if(v.conDocumento)
            v.merce = basi.value(Chiave(v.numero, v.anno));
        voci << v;
    }
    return voci;
}

Provvigioni::Riepilogo Provvigioni::totali(const QList<Voce> &voci)
{
    Riepilogo r;
    for(const Voce &v : voci)
        somma(r, v);
    return r;
}

QList<Provvigioni::Riepilogo> Provvigioni::per_agente(const QList<Voce> &voci)
{
    QMap<QString,Riepilogo> agenti;
    for(const Voce &v : voci){
        Riepilogo &r = agenti[v.agente.toLower()];
        r.agente = v.agente;
        somma(r, v);
    }
    return agenti.values();
}

QStringList Provvigioni::agenti()
{
    QStringList nomi;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT DISTINCT TRIM(agente) FROM lista_riep_agenti "
                                                   "WHERE TRIM(COALESCE(agente,''))<>'' ORDER BY 1");
    while(query.next())
        nomi << query.value(0).toString();
    return nomi;
}

QList<int> Provvigioni::anni()
{
    QList<int> anni;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT DISTINCT anno_ins FROM lista_riep_agenti "
                                                   "WHERE anno_ins>0 ORDER BY 1 DESC");
    while(query.next())
        anni << query.value(0).toInt();
    return anni;
}

void Provvigioni::segna(const QList<int> &id, bool pagate)
{
    DatabaseSql::Transazione transazione;
    for(int uno : id)
        DatabaseSql::updateQuery("UPDATE lista_riep_agenti SET flag_agenti=? WHERE id=?", "lista_riep_agenti",
                                 QVariantList() << (pagate ? "P" : "N") << uno);
    transazione.conferma();
}

QList<Provvigioni::Differenza> Provvigioni::da_ricalcolare()
{
    Filtro filtro;
    filtro.stato = DaPagare;
    QList<Differenza> differenze;
    for(const Voce &v : elenco(filtro)){
        //Senza fattura o senza righe non c'e' una base su cui ricalcolare
        if(!v.conDocumento || qFuzzyIsNull(v.merce))
            continue;
        Differenza d;
        d.voce = v;
        d.nuovo = importo(v.merce, v.percentuale);
        if(std::fabs(d.nuovo - v.importo) > 0.005)
            differenze << d;
    }
    return differenze;
}

void Provvigioni::ricalcola(const QList<Differenza> &scelte)
{
    DatabaseSql::Transazione transazione;
    for(const Differenza &d : scelte)
        DatabaseSql::updateQuery("UPDATE lista_riep_agenti SET importo=? WHERE id=? "
                                 "AND COALESCE(flag_agenti,'N')<>'P'", "lista_riep_agenti",
                                 QVariantList() << d.nuovo << d.voce.id);
    transazione.conferma();
}

void Provvigioni::registra(int numero, int anno, const QDate &data, const QVariant &idAgente,
                           const QString &agente, double percentuale, bool tolto, QStringList *avvisi)
{
    const QVariantList chiave = QVariantList() << numero << anno;
    QSqlQuery registrate = DatabaseSql::selectQueryExec("SELECT TRIM(agente),importo,flag_agenti "
        "FROM lista_riep_agenti WHERE id_fattura=? AND anno_ins=?", chiave);
    bool presente = false;
    const double nuovo = tolto ? 0 : importo(merce(numero, anno), percentuale);
    while(registrate.next()){
        presente = true;
        if(registrate.value(2).toString() != "P")
            continue;
        if(tolto || registrate.value(0).toString() != agente.trimmed()
                || std::fabs(registrate.value(1).toDouble() - nuovo) > 0.005)
            avvisi->append(QCoreApplication::translate("Provvigioni", "La provvigione di questo documento risulta "
                           "già pagata e non è stata modificata: controllarla in Situazione agenti."));
        return;
    }

    if(tolto){
        if(presente)
            DatabaseSql::eliminaQuery("DELETE FROM lista_riep_agenti WHERE id_fattura=? AND anno_ins=?",
                                      "lista_riep_agenti", chiave);
        return;
    }

    const QString giorno = data.toString("yyyy-MM-dd");
    if(presente){
        //Un agente non piu' in anagrafica conserva il nome registrato
        if(idAgente.isValid())
            DatabaseSql::updateQuery("UPDATE lista_riep_agenti SET agente=?,id_agente=? "
                                     "WHERE id_fattura=? AND anno_ins=?", "lista_riep_agenti",
                                     QVariantList() << agente.trimmed() << idAgente << numero << anno);
        DatabaseSql::updateQuery("UPDATE lista_riep_agenti SET provvigione=?,importo=?,data=? "
                                 "WHERE id_fattura=? AND anno_ins=?", "lista_riep_agenti",
                                 QVariantList() << percentuale << nuovo << giorno << numero << anno);
    }
    else if(idAgente.isValid())
        DatabaseSql::insertQuery("INSERT INTO lista_riep_agenti (agente,provvigione,importo,id_agente,data,"
                                 "id_fattura,anno_ins,flag_agenti) VALUES (?,?,?,?,?,?,?,'N')",
                                 "lista_riep_agenti", QVariantList() << agente.trimmed() << percentuale
                                 << nuovo << idAgente << giorno << numero << anno);
}
