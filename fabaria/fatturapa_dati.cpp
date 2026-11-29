/****************************************************************************
** FabariaGest
** Dati della fattura elettronica letti dal database.
****************************************************************************/
#include "fatturapa_dati.h"
#include "databasesql.h"
#include "documenti.h"
#include "righe_documento.h"
#include "tipi_documento.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QtSql/QtSql>
#include <cmath>

namespace FatturaPA {

namespace {

QString tr(const char *testo)
{
    return QCoreApplication::translate("FatturaPA", testo);
}

QSqlRecord primaRiga(const QString &sql, const QVariantList &valori = QVariantList())
{
    QSqlQuery query = DatabaseSql::selectQueryExec(sql, valori);
    return query.next() ? query.record() : QSqlRecord();
}

QString testo(const QSqlRecord &r, const char *colonna)
{
    return r.indexOf(colonna) < 0 ? QString() : r.value(colonna).toString().trimmed();
}

double valore(const QSqlRecord &r, const char *colonna)
{
    return r.indexOf(colonna) < 0 ? 0 : r.value(colonna).toDouble();
}

//Il primo dei due testi che ha un contenuto
QString primo(const QString &uno, const QString &altro)
{
    return uno.isEmpty() ? altro : uno;
}

void caricaCedente(Fattura &f, Origine &origine)
{
    QSqlRecord a = primaRiga("SELECT * FROM azienda WHERE id=?",
                             QVariantList() << DatabaseSql::getConfigurazioneSql("AziendaID"));
    if(a.isEmpty())
        a = primaRiga("SELECT * FROM azienda ORDER BY id LIMIT 1");
    origine.azienda = a.value("id").toInt();

    Cedente &c = f.cedente;
    c.soggetto.denominazione = testo(a, "nome_azienda");
    c.soggetto.partitaIva = testo(a, "partita_iva");
    c.soggetto.codiceFiscale = testo(a, "cod_fisc");
    c.sede.indirizzo = testo(a, "indirizzo");
    c.sede.cap = testo(a, "cap");
    c.sede.comune = testo(a, "localita");
    c.sede.provincia = testo(a, "prov").toUpper();
    c.telefono = testo(a, "telefono");
    c.fax = testo(a, "fax");
    c.email = testo(a, "email");
    c.regime = primo(testo(a, "regime_fiscale"), "RF01");
    c.reaUfficio = testo(a, "rea_ufficio");
    c.reaNumero = testo(a, "rea_numero");
    c.capitaleSociale = valore(a, "capitale_sociale");
    c.socioUnico = testo(a, "socio_unico");
    c.liquidazione = primo(testo(a, "stato_liquidazione"), "LN");

    Trasmissione &t = f.trasmissione;
    t.paese = primo(testo(a, "trasmittente_paese"), "IT");
    t.codice = primo(testo(a, "trasmittente_codice"),
                     primo(c.soggetto.codiceFiscale, c.soggetto.partitaIva));
    t.telefono = c.telefono;
    t.email = c.email;
}

void caricaCliente(Fattura &f, Origine &origine, const QSqlRecord &testata, const QSqlRecord &dettaglio)
{
    //tipo_cliente: 0 cliente, 1 fornitore
    const int idCliente = qMax(testata.value("id_cliente").toInt(), int(valore(dettaglio, "id_cliente")));
    const int idFornitore = qMax(testata.value("id_fornitore").toInt(), int(valore(dettaglio, "id_fornitore")));
    const bool fornitore = idFornitore > 0 && (idCliente <= 0 || testo(dettaglio, "tipo_cliente") == "1");
    const int id = fornitore ? idFornitore : idCliente;

    QSqlRecord a;
    if(id > 0)
        a = primaRiga(QString("SELECT * FROM %1 WHERE id=?").arg(fornitore ? "fornitori" : "clienti"),
                      QVariantList() << id);
    if(!a.isEmpty()){
        origine.tabellaCliente = fornitore ? "fornitori" : "clienti";
        origine.cliente = id;
    }

    Cliente &c = f.cliente;
    if(fornitore){
        c.soggetto.denominazione = testo(a, "ragione_sociale");
        c.soggetto.codiceFiscale = testo(a, "cod_fiscale");
    }
    else{
        c.soggetto.denominazione = testo(a, "denominazione");
        c.soggetto.nome = testo(a, "nome");
        c.soggetto.cognome = testo(a, "cognome");
        c.soggetto.codiceFiscale = testo(a, "cod_fisc");
    }
    c.soggetto.partitaIva = testo(a, "part_iva");
    const QString nazione = primo(testo(a, "nazione").toUpper(), "IT");
    c.soggetto.paese = nazione;
    c.sede.nazione = nazione;

    //I dati scritti nel documento prevalgono su quelli di oggi in anagrafica
    c.sede.indirizzo = primo(testo(dettaglio, "indirizzo"), testo(a, "indirizzo"));
    c.sede.cap = primo(testo(dettaglio, "cap"), testo(a, "cap"));
    c.sede.comune = primo(testo(dettaglio, "localita"), testo(a, fornitore ? "localita" : "comune"));
    c.sede.provincia = primo(testo(dettaglio, "prov"), testo(a, fornitore ? "prov" : "provincia")).toUpper();

    const bool senzaNome = c.soggetto.denominazione.isEmpty()
            && (c.soggetto.nome.isEmpty() || c.soggetto.cognome.isEmpty());
    if(senzaNome)
        c.soggetto.denominazione = primo(testo(dettaglio, "rag_soc"), testata.value("fornitore").toString().trimmed());

    //Per i clienti non in anagrafica resta il campo unico del documento
    if(c.soggetto.partitaIva.isEmpty() && c.soggetto.codiceFiscale.isEmpty()){
        const QString scritto = testo(dettaglio, "piva_cfis").remove(' ').toUpper();
        if(partitaIvaValida(scritto))
            c.soggetto.partitaIva = scritto;
        else if(scritto.size() == 16)
            c.soggetto.codiceFiscale = scritto;
    }

    Trasmissione &t = f.trasmissione;
    t.formato = testo(a, "tipo_destinatario") == "PA" ? PubblicaAmministrazione : Privati;
    t.codiceDestinatario = testo(a, "codice_destinatario").toUpper();
    t.pec = testo(a, "pec");
    if(t.formato == Privati && t.codiceDestinatario.isEmpty())
        t.codiceDestinatario = nazione == "IT" ? DestinatarioGenerico : DestinatarioEstero;
    f.documento.esigibilita = t.formato == PubblicaAmministrazione ? "S" : "I";
}

//Natura e norma di riferimento proposte dalla tabella delle aliquote
QString naturaPrevista(double iva, QMap<QString,QString> *norme)
{
    QString natura;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT iva,natura,riferimento_normativo FROM aliquota "
                                                   "WHERE COALESCE(natura,'')<>'' ORDER BY id");
    while(query.next()){
        const QString norma = query.value(2).toString().trimmed();
        if(!norma.isEmpty() && !norme->contains(query.value(1).toString()))
            norme->insert(query.value(1).toString(), norma);
        if(natura.isEmpty() && qFuzzyIsNull(RigheDocumento::numero(query.value(0).toString()) - iva))
            natura = query.value(1).toString();
    }
    return natura;
}

void caricaRighe(Fattura &f, const Origine &origine, const QSqlRecord &dettaglio, QStringList *note)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT * FROM fatture_righe_vendita_art WHERE id=? AND anno_ins=?",
                                                   QVariantList() << origine.numero << origine.anno);
    while(query.next()){
        const QSqlRecord a = query.record();
        Riga r;
        r.codiceEan = testo(a, "codbarre");
        r.codiceInterno = testo(a, "cod_art");
        const QString nome = testo(a, "nome_articolo"), descrizione = testo(a, "descrizione");
        r.descrizione = primo(nome, descrizione);
        if(!nome.isEmpty() && !descrizione.isEmpty() && descrizione != nome)
            r.descrizione += " - " + descrizione;
        const QString lotto = testo(a, "numero_lotto");
        if(!lotto.isEmpty())
            r.descrizione += tr(" - Lotto %1").arg(lotto);
        r.unita = testo(a, "unita");
        r.quantita = valore(a, "quantita");
        r.prezzoUnitario = valore(a, "prezzo_unit");
        r.sconto = valore(a, "sconto");
        r.totale = centesimi(valore(a, "prezzo_s_iva"));
        r.iva = valore(a, "iva");
        //Senza prezzo o quantita' vale il solo importo della riga
        if(r.quantita == 0 || r.prezzoUnitario == 0){
            r.quantita = 0;
            r.prezzoUnitario = r.totale;
            r.sconto = 0;
        }
        if(qFuzzyIsNull(r.iva))
            r.natura = naturaPrevista(r.iva, &f.riferimentiNormativi);
        f.righe << r;
    }

    //Nelle note di credito gli importi si scrivono positivi
    if(origine.tipo == Tipi::NotaDiCredito){
        double somma = 0;
        for(const Riga &r : qAsConst(f.righe))
            somma += r.totale;
        if(somma < 0)
            for(Riga &r : f.righe){
                r.prezzoUnitario = -r.prezzoUnitario;
                r.totale = -r.totale;
            }
    }

    //Sconti di testata e spese diventano righe, con le stesse quote del documento stampato
    QMap<double,double> imponibili;
    QMap<double,QMap<QString,double> > perNatura;        //per aliquota, la merce di ogni natura
    for(const Riga &r : qAsConst(f.righe)){
        imponibili[r.iva] += r.totale;
        perNatura[r.iva][r.natura] += r.totale;
    }
    const double sconto1 = valore(dettaglio, "sconto_1"), sconto2 = valore(dettaglio, "sconto_2"),
                 sconto3 = valore(dettaglio, "sconto_3");
    const double trasporto = std::fabs(valore(dettaglio, "spese_trasporto")),
                 incasso = std::fabs(valore(dettaglio, "spese_incasso"));
    const RigheDocumento::Totali merce =
            RigheDocumento::calcolaTotali(imponibili, sconto1, sconto2, sconto3, 0, false);
    const RigheDocumento::Totali tutto =
            RigheDocumento::calcolaTotali(imponibili, sconto1, sconto2, sconto3, trasporto+incasso, false);
    auto quota = [](const RigheDocumento::Totali &totali, double aliquota){
        for(const RigheDocumento::QuotaIva &q : totali.quote)
            if(q.aliquota == aliquota)
                return q.imponibile;
        return 0.0;
    };

    QStringList percentuali;
    for(double sconto : {sconto1, sconto2, sconto3})
        if(!qFuzzyIsNull(sconto))
            percentuali << QString::number(sconto) + "%";

    //Divide un importo tra le nature di un'aliquota, in proporzione alla merce
    auto aggiungi = [&](double aliquota, double importo, const QString &tipo, const QString &descrizione){
        if(qFuzzyIsNull(importo))
            return;
        QMap<QString,double> parti = perNatura.value(aliquota);
        if(parti.isEmpty())
            parti[qFuzzyIsNull(aliquota) ? naturaPrevista(aliquota, &f.riferimentiNormativi) : QString()] = 1;
        double somma = 0;
        for(double parte : qAsConst(parti))
            somma += parte;
        double resto = importo;
        for(auto it = parti.constBegin(); it != parti.constEnd(); ++it){
            const bool ultima = std::next(it) == parti.constEnd();
            const double pezzo = ultima || qFuzzyIsNull(somma) ? resto : centesimi(importo*it.value()/somma);
            resto = centesimi(resto - pezzo);
            if(qFuzzyIsNull(pezzo))
                continue;
            Riga r;
            r.tipoCessione = tipo;
            r.descrizione = descrizione;
            r.prezzoUnitario = pezzo;
            r.totale = pezzo;
            r.iva = aliquota;
            r.natura = it.key();
            f.righe << r;
        }
    };

    for(auto it = imponibili.constBegin(); it != imponibili.constEnd(); ++it)
        aggiungi(it.key(), centesimi(quota(merce, it.key()) - centesimi(it.value())), "SC",
                 percentuali.isEmpty() ? tr("Arrotondamento")
                                       : tr("Sconto in fattura %1").arg(percentuali.join(" + ")));
    for(const RigheDocumento::QuotaIva &q : tutto.quote){
        const double spese = centesimi(q.imponibile - quota(merce, q.aliquota));
        const double perTrasporto = qFuzzyIsNull(trasporto+incasso) ? 0
                                    : centesimi(spese*trasporto/(trasporto+incasso));
        aggiungi(q.aliquota, perTrasporto, "AC", tr("Spese di trasporto"));
        aggiungi(q.aliquota, centesimi(spese - perTrasporto), "AC", tr("Spese di incasso"));
    }

    const Totali calcolati = totali(f);
    const double imponibile = std::fabs(valore(dettaglio, "prezzo_s_iva")),
                 totale = std::fabs(valore(dettaglio, "totale"));
    //La cassa e la ritenuta non fanno parte della fattura salvata: qui non ci sono ancora
    if(!f.righe.isEmpty() && (std::fabs(calcolati.imponibile - imponibile) > 0.011
                              || std::fabs(calcolati.documento - totale) > 0.011))
        *note << tr("Gli importi calcolati dalle righe (imponibile %1, totale %2) sono diversi da quelli salvati "
                    "nella fattura (%3 e %4): controllare il documento prima di inviarlo.")
                 .arg(calcolati.imponibile, 0, 'f', 2).arg(calcolati.documento, 0, 'f', 2)
                 .arg(imponibile, 0, 'f', 2).arg(totale, 0, 'f', 2);
}

void caricaCollegati(Fattura &f, const Origine &origine, const QSqlRecord &dettaglio)
{
    Documento &d = f.documento;
    const QString ordine = testo(dettaglio, "vs_ordine");
    if(!ordine.isEmpty()){
        Riferimento r;
        r.documento = ordine;
        d.riferimenti << r;
    }
    bool precedenti = false;
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT id,data FROM ddt WHERE evaso=? AND evaso_id=? "
                                                   "AND evaso_anno=? ORDER BY data,id",
                                                   QVariantList() << origine.tipo << origine.numero << origine.anno);
    while(query.next()){
        Ddt ddt;
        ddt.numero = query.value(0).toString();
        ddt.data = query.value(1).toDate();
        precedenti = precedenti || ddt.data < d.data;
        d.ddt << ddt;
    }
    //Merce consegnata prima della fattura con un documento di trasporto: fattura differita
    if(precedenti && d.tipo == "TD01")
        d.tipo = "TD24";

    if(origine.tipo == Tipi::FatturaAccompagnatoria){
        Trasporto &t = d.trasporto;
        t.presente = true;
        t.mezzo = testo(dettaglio, "vettore");
        t.causale = testo(dettaglio, "causale_trasporto");
        t.aspetto = testo(dettaglio, "asp_est");
        t.colli = qRound(valore(dettaglio, "n_colli"));
        t.pesoLordo = valore(dettaglio, "peso_lordo");
        t.pesoNetto = valore(dettaglio, "peso_netto");
        t.inizio = dettaglio.value("data_ora").toDateTime().date();
    }
}

//Il codice della modalita' scelto nei pagamenti, altrimenti dedotto dalla descrizione
QString modalita(const QString &pagamento)
{
    const QSqlRecord r = primaRiga("SELECT modalita_fe FROM pagam WHERE COALESCE(modalita_fe,'')<>'' "
                                   "AND (descrizione=? OR codice=?) LIMIT 1",
                                   QVariantList() << pagamento << pagamento);
    if(!r.isEmpty())
        return r.value(0).toString();
    const QString p = pagamento.toLower();
    const struct { const char *parola; const char *codice; } ipotesi[] = {
        {"bonifico","MP05"}, {"ri\\.?ba","MP12"}, {"ricevuta bancaria","MP12"}, {"contant","MP01"},
        {"assegno circolare","MP03"}, {"assegno","MP02"}, {"carta","MP08"}, {"bancomat","MP08"},
        {"\\brid\\b","MP19"}, {"\\bsdd\\b","MP19"}, {"\\bmav\\b","MP13"}, {"vaglia","MP06"},
        {"postale","MP18"}, {"pagopa","MP23"}
    };
    for(const auto &i : ipotesi)
        if(p.contains(QRegularExpression(i.parola)))
            return i.codice;
    return "MP05";
}

void caricaPagamento(Fattura &f, const Origine &origine, const QSqlRecord &dettaglio)
{
    Pagamento &p = f.pagamento;
    p.iban = testo(dettaglio, "iban");
    p.istituto = testo(dettaglio, "banca");
    const QString codice = modalita(testo(dettaglio, "tipo_pagamento"));
    auto rata = [&](const QDate &scadenza, double importo){
        Rata r;
        r.modalita = codice;
        r.scadenza = scadenza;
        r.importo = centesimi(std::fabs(importo));
        p.rate << r;
    };

    for(int i = 1; i <= 3; ++i){
        const double importo = dettaglio.value(QString("importo_%1").arg(i)).toDouble();
        if(importo != 0)
            rata(dettaglio.value(QString("scadenza_%1").arg(i)).toDate(), importo);
    }
    if(p.rate.isEmpty()){
        QSqlQuery query = DatabaseSql::selectQueryExec("SELECT data_scadenza,importo FROM scadenze WHERE num_doc=? "
                                                       "AND doc_anno=? AND tipo_doc=? ORDER BY data_scadenza",
                                                       QVariantList() << origine.numero << origine.anno
                                                       << origine.tipo);
        while(query.next())
            rata(query.value(0).toDate(), query.value(1).toDouble());
    }
    if(p.rate.isEmpty())
        rata(QDate(), totali(f).daPagare);
}

void caricaAllegati(Fattura &f, const Origine &origine)
{
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT nome_file FROM allegati_fattura WHERE id=? AND anno_ins=? "
                                                   "ORDER BY riga", QVariantList() << origine.numero << origine.anno);
    while(query.next()){
        Allegato a;
        a.percorso = query.value(0).toString();
        a.nome = QFileInfo(a.percorso).fileName();
        f.allegati << a;
    }
}

//-------------------------------------------------------------------------
// Scelte salvate
//-------------------------------------------------------------------------

QString dataTesto(const QDate &data)
{
    return data.toString(Qt::ISODate);
}

QDate dataLetta(const QJsonValue &valore)
{
    return QDate::fromString(valore.toString(), Qt::ISODate);
}

QJsonObject datiSalvati(const Origine &origine)
{
    const QSqlRecord r = primaRiga("SELECT dati FROM fatt_elettronica_dati WHERE id=? AND anno_ins=?",
                                   QVariantList() << origine.numero << origine.anno);
    return r.isEmpty() ? QJsonObject() : QJsonDocument::fromJson(r.value(0).toString().toUtf8()).object();
}

//Riprende quanto scritto a mano; righe e importi restano quelli attuali della fattura
void applicaSalvati(Fattura &f, const QJsonObject &o)
{
    if(o.isEmpty())
        return;
    Documento &d = f.documento;
    d.tipo = o.value("tipo").toString(d.tipo);
    d.numero = o.value("numero").toString(d.numero);
    d.causale = o.value("causale").toString(d.causale);
    d.esigibilita = o.value("esigibilita").toString(d.esigibilita);
    d.bollo = o.value("bollo").toBool();
    d.importoBollo = o.value("importoBollo").toDouble(d.importoBollo);

    const QJsonObject ritenuta = o.value("ritenuta").toObject();
    d.ritenuta.presente = ritenuta.value("presente").toBool();
    d.ritenuta.tipo = ritenuta.value("tipo").toString(d.ritenuta.tipo);
    d.ritenuta.aliquota = ritenuta.value("aliquota").toDouble(d.ritenuta.aliquota);
    d.ritenuta.causale = ritenuta.value("causale").toString(d.ritenuta.causale);
    const QJsonObject cassa = o.value("cassa").toObject();
    d.cassa.presente = cassa.value("presente").toBool();
    d.cassa.tipo = cassa.value("tipo").toString(d.cassa.tipo);
    d.cassa.aliquota = cassa.value("aliquota").toDouble(d.cassa.aliquota);
    d.cassa.aliquotaIva = cassa.value("iva").toDouble(d.cassa.aliquotaIva);
    d.cassa.natura = cassa.value("natura").toString();
    d.cassa.ritenuta = cassa.value("ritenuta").toBool();

    d.riferimenti.clear();
    for(const QJsonValue &v : o.value("riferimenti").toArray()){
        const QJsonObject voce = v.toObject();
        Riferimento r;
        r.tipo = Riferimento::Tipo(voce.value("tipo").toInt());
        r.documento = voce.value("documento").toString();
        r.data = dataLetta(voce.value("data"));
        r.numItem = voce.value("numItem").toString();
        r.commessa = voce.value("commessa").toString();
        r.cup = voce.value("cup").toString();
        r.cig = voce.value("cig").toString();
        d.riferimenti << r;
    }
    d.ddt.clear();
    for(const QJsonValue &v : o.value("ddt").toArray()){
        Ddt ddt;
        ddt.numero = v.toObject().value("numero").toString();
        ddt.data = dataLetta(v.toObject().value("data"));
        d.ddt << ddt;
    }

    const QJsonObject perNatura = o.value("nature").toObject();
    for(Riga &r : f.righe)
        if(qFuzzyIsNull(r.iva))
            r.natura = perNatura.value(r.descrizione).toString(r.natura);
    const QJsonObject norme = o.value("norme").toObject();
    for(auto it = norme.constBegin(); it != norme.constEnd(); ++it)
        f.riferimentiNormativi[it.key()] = it.value().toString();

    const QJsonObject pagamento = o.value("pagamento").toObject();
    f.pagamento.presente = pagamento.value("presente").toBool(true);
    f.pagamento.condizioni = pagamento.value("condizioni").toString();
    f.pagamento.beneficiario = pagamento.value("beneficiario").toString();
    const QJsonArray modi = pagamento.value("modalita").toArray();
    for(int i = 0; i < f.pagamento.rate.size() && i < modi.size(); ++i)
        f.pagamento.rate[i].modalita = modi.at(i).toString(f.pagamento.rate.at(i).modalita);

    f.allegati.clear();
    for(const QJsonValue &v : o.value("allegati").toArray()){
        Allegato a;
        a.percorso = v.toObject().value("percorso").toString();
        a.nome = v.toObject().value("nome").toString();
        a.descrizione = v.toObject().value("descrizione").toString();
        f.allegati << a;
    }
}

}

bool inviabile(const QString &tipoDocumento)
{
    return tipoDocumento == Tipi::FatturaImmediata || tipoDocumento == Tipi::FatturaAccompagnatoria
            || tipoDocumento == Tipi::NotaDiCredito;
}

Riga rigaBollo(double importo)
{
    Riga r;
    r.tipoCessione = "AC";
    r.descrizione = tr("Imposta di bollo");
    r.prezzoUnitario = importo;
    r.totale = importo;
    r.natura = "N1";
    return r;
}

Caricata carica(int numero, int anno)
{
    Caricata c;
    c.origine.numero = numero;
    c.origine.anno = anno;
    const QVariantList chiave = QVariantList() << numero << anno;
    const QSqlRecord testata = primaRiga("SELECT * FROM fattura_vendita WHERE id=? AND anno_ins=?", chiave);
    if(testata.isEmpty())
        return c;
    const QSqlRecord dettaglio = primaRiga("SELECT * FROM fatture_vendita_righe WHERE id=? AND anno_ins=?", chiave);
    c.trovata = true;
    c.origine.tipo = testata.value("tipo_fattura").toString();

    Fattura &f = c.fattura;
    f.documento.numero = QString::number(numero);
    f.documento.data = testata.value("data").toDate();
    f.documento.tipo = c.origine.tipo == Tipi::NotaDiCredito ? "TD04" : "TD01";
    f.documento.causale = testo(dettaglio, "annotazioni");

    caricaCedente(f, c.origine);
    caricaCliente(f, c.origine, testata, dettaglio);
    caricaRighe(f, c.origine, dettaglio, &c.note);
    caricaCollegati(f, c.origine, dettaglio);
    caricaPagamento(f, c.origine, dettaglio);
    caricaAllegati(f, c.origine);
    applicaSalvati(f, datiSalvati(c.origine));

    f.trasmissione.progressivo = progressivo(prossimoInvio());
    QSqlQuery query = DatabaseSql::selectQueryExec("SELECT data_ora,nome_file FROM fatt_elettronica WHERE num_doc=? "
                                                   "AND anno_doc=? ORDER BY id DESC", chiave);
    while(query.next())
        c.inviiPrecedenti << tr("%1 del %2").arg(query.value(1).toString(),
                                                 query.value(0).toDateTime().toString("dd/MM/yyyy hh:mm"));
    return c;
}

Scelte scelteSalvate(const Origine &origine)
{
    Scelte s;
    s.addebitaBollo = datiSalvati(origine).value("addebitaBollo").toBool();
    return s;
}

void salvaDati(const Origine &origine, const Fattura &f, const Scelte &scelte)
{
    const Documento &d = f.documento;
    QJsonObject o;
    o["tipo"] = d.tipo;
    o["numero"] = d.numero;
    o["causale"] = d.causale;
    o["esigibilita"] = d.esigibilita;
    o["bollo"] = d.bollo;
    o["importoBollo"] = d.importoBollo;
    o["addebitaBollo"] = scelte.addebitaBollo;
    o["ritenuta"] = QJsonObject{{"presente", d.ritenuta.presente}, {"tipo", d.ritenuta.tipo},
                                {"aliquota", d.ritenuta.aliquota}, {"causale", d.ritenuta.causale}};
    o["cassa"] = QJsonObject{{"presente", d.cassa.presente}, {"tipo", d.cassa.tipo},
                             {"aliquota", d.cassa.aliquota}, {"iva", d.cassa.aliquotaIva},
                             {"natura", d.cassa.natura}, {"ritenuta", d.cassa.ritenuta}};
    QJsonArray riferimenti;
    for(const Riferimento &r : d.riferimenti)
        riferimenti << QJsonObject{{"tipo", int(r.tipo)}, {"documento", r.documento}, {"data", dataTesto(r.data)},
                                   {"numItem", r.numItem}, {"commessa", r.commessa}, {"cup", r.cup},
                                   {"cig", r.cig}};
    o["riferimenti"] = riferimenti;
    QJsonArray ddt;
    for(const Ddt &v : d.ddt)
        ddt << QJsonObject{{"numero", v.numero}, {"data", dataTesto(v.data)}};
    o["ddt"] = ddt;
    QJsonObject perNatura;
    for(const Riga &r : f.righe)
        if(qFuzzyIsNull(r.iva) && !r.natura.isEmpty())
            perNatura[r.descrizione] = r.natura;
    o["nature"] = perNatura;
    QJsonObject norme;
    for(auto it = f.riferimentiNormativi.constBegin(); it != f.riferimentiNormativi.constEnd(); ++it)
        norme[it.key()] = it.value();
    o["norme"] = norme;
    QJsonArray modi;
    for(const Rata &r : f.pagamento.rate)
        modi << r.modalita;
    o["pagamento"] = QJsonObject{{"presente", f.pagamento.presente}, {"condizioni", f.pagamento.condizioni},
                                 {"beneficiario", f.pagamento.beneficiario}, {"modalita", modi}};
    QJsonArray allegati;
    for(const Allegato &a : f.allegati)
        allegati << QJsonObject{{"percorso", a.percorso}, {"nome", a.nome}, {"descrizione", a.descrizione}};
    o["allegati"] = allegati;

    const QVariantList chiave = QVariantList() << origine.numero << origine.anno;
    DatabaseSql::Transazione transazione;
    DatabaseSql::eliminaQuery("DELETE FROM fatt_elettronica_dati WHERE id=? AND anno_ins=?",
                              "fatt_elettronica_dati", chiave);
    DatabaseSql::insertQuery("INSERT INTO fatt_elettronica_dati(id,anno_ins,dati) VALUES(?,?,?)",
                             "fatt_elettronica_dati", QVariantList(chiave)
                             << QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)));
    transazione.conferma();
}

void salvaAnagrafiche(const Origine &origine, const Fattura &f)
{
    //Una stringa vuota, non NULL, quando il dato manca
    auto scritto = [](const QString &t, int lunghezza){ return QString("") + t.trimmed().left(lunghezza); };
    const Cedente &c = f.cedente;
    const Trasmissione &t = f.trasmissione;

    DatabaseSql::Transazione transazione;
    if(origine.azienda > 0){
        //Il trasmittente si salva solo se e' diverso da quello che si ricava dall'azienda
        const QSqlRecord a = primaRiga("SELECT cod_fisc,partita_iva FROM azienda WHERE id=?",
                                       QVariantList() << origine.azienda);
        const QString codiceTrasmittente = t.codice.trimmed();
        const bool intermediario = t.paese != "IT"
                || (codiceTrasmittente.compare(primo(c.soggetto.codiceFiscale.trimmed(),
                                                     c.soggetto.partitaIva.trimmed()), Qt::CaseInsensitive) != 0
                    && codiceTrasmittente.compare(primo(testo(a, "cod_fisc"), testo(a, "partita_iva")),
                                                  Qt::CaseInsensitive) != 0);
        DatabaseSql::updateQuery(
                    "UPDATE azienda SET regime_fiscale=?,rea_ufficio=?,rea_numero=?,capitale_sociale=?,"
                    "socio_unico=?,stato_liquidazione=?,trasmittente_paese=?,trasmittente_codice=? WHERE id=?",
                    "azienda", QVariantList() << c.regime << scritto(c.reaUfficio, 2).toUpper()
                    << scritto(c.reaNumero, 20) << c.capitaleSociale << scritto(c.socioUnico, 2)
                    << scritto(c.liquidazione, 2) << scritto(intermediario ? t.paese : QString(), 2)
                    << scritto(intermediario ? t.codice : QString(), 28) << origine.azienda);
    }
    if(!origine.tabellaCliente.isEmpty()){
        const bool pa = t.formato == PubblicaAmministrazione;
        const QString codice = t.codiceDestinatario.trimmed().toUpper();
        //I codici generici non sono un dato del cliente: si ricavano ogni volta
        const bool generico = codice == DestinatarioGenerico || codice == DestinatarioEstero;
        DatabaseSql::updateQuery(
                    "UPDATE "+origine.tabellaCliente+" SET nazione=?,tipo_destinatario=?,codice_destinatario=?,pec=? "
                    "WHERE id=?", origine.tabellaCliente, QVariantList()
                    << scritto(f.cliente.sede.nazione, 2).toUpper() << QString(pa ? "PA" : "PR")
                    << scritto(generico ? QString() : codice, 7) << scritto(t.pec, 256) << origine.cliente);
    }
    transazione.conferma();
}

int prossimoInvio()
{
    const QSqlRecord r = primaRiga("SELECT COALESCE(MAX(id),0)+1 FROM fatt_elettronica");
    return r.isEmpty() ? 1 : r.value(0).toInt();
}

void registraInvio(int invio, const Origine &origine, const QString &nomeFile)
{
    DatabaseSql::insertQuery("INSERT INTO fatt_elettronica(id,data_ora,num_doc,anno_doc,nome_file) VALUES(?,?,?,?,?)",
                             "fatt_elettronica", QVariantList() << invio
                             << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")
                             << origine.numero << origine.anno << nomeFile);
}

}
