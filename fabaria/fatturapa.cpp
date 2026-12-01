/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          Calogero Scarnà (calogero.scarna@codelinsoft.it)
**          Team Codelinsoft (info@codelinsoft.it)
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
#include "fatturapa.h"

#include <QRegularExpression>
#include <QSet>
#include <QXmlStreamWriter>
#include <cmath>

namespace FatturaPA {

const char *const PubblicaAmministrazione = "FPA12";
const char *const Privati = "FPR12";
const char *const DestinatarioGenerico = "0000000";
const char *const DestinatarioEstero = "XXXXXXX";

namespace {

QString tr(const char *testo)
{
    return QCoreApplication::translate("FatturaPA", testo);
}

const double SogliaBollo = 77.47;
const double Tolleranza = 0.01 + 1e-6;

}

//-------------------------------------------------------------------------
// Codici ufficiali
//-------------------------------------------------------------------------

QList<Voce> regimiFiscali()
{
    return {
        {"RF01", tr("Ordinario")},
        {"RF02", tr("Contribuenti minimi")},
        {"RF04", tr("Agricoltura, attività connesse e pesca")},
        {"RF05", tr("Vendita sali e tabacchi")},
        {"RF06", tr("Commercio dei fiammiferi")},
        {"RF07", tr("Editoria")},
        {"RF08", tr("Gestione di servizi di telefonia pubblica")},
        {"RF09", tr("Rivendita di documenti di trasporto pubblico e di sosta")},
        {"RF10", tr("Intrattenimenti, giochi e altre attività")},
        {"RF11", tr("Agenzie di viaggi e turismo")},
        {"RF12", tr("Agriturismo")},
        {"RF13", tr("Vendite a domicilio")},
        {"RF14", tr("Rivendita di beni usati, oggetti d'arte, antiquariato o da collezione")},
        {"RF15", tr("Agenzie di vendite all'asta di oggetti d'arte, antiquariato o da collezione")},
        {"RF16", tr("IVA per cassa della pubblica amministrazione")},
        {"RF17", tr("IVA per cassa")},
        {"RF18", tr("Altro")},
        {"RF19", tr("Regime forfetario")},
        {"RF20", tr("Franchigia IVA transfrontaliera")},
        {"RF21", tr("Regime forfetario del terzo settore (dal 2027)")}
    };
}

QList<Voce> tipiDocumento()
{
    return {
        {"TD01", tr("Fattura")},
        {"TD02", tr("Acconto o anticipo su fattura")},
        {"TD03", tr("Acconto o anticipo su parcella")},
        {"TD04", tr("Nota di credito")},
        {"TD05", tr("Nota di debito")},
        {"TD06", tr("Parcella")},
        {"TD24", tr("Fattura differita (merce consegnata con DDT)")},
        {"TD25", tr("Fattura differita per cessioni tramite terzi")},
        {"TD26", tr("Cessione di beni ammortizzabili e passaggi interni")},
        {"TD27", tr("Autoconsumo o cessioni gratuite senza rivalsa")}
    };
}

QList<Voce> nature()
{
    return {
        {"N1", tr("Escluse ex art. 15")},
        {"N2.1", tr("Non soggette: artt. da 7 a 7-septies")},
        {"N2.2", tr("Non soggette: altri casi")},
        {"N3.1", tr("Non imponibili: esportazioni")},
        {"N3.2", tr("Non imponibili: cessioni intracomunitarie")},
        {"N3.3", tr("Non imponibili: cessioni verso San Marino")},
        {"N3.4", tr("Non imponibili: operazioni assimilate alle esportazioni")},
        {"N3.5", tr("Non imponibili: dichiarazioni d'intento")},
        {"N3.6", tr("Non imponibili: altre operazioni")},
        {"N4", tr("Esenti")},
        {"N5", tr("Regime del margine o IVA non esposta")},
        {"N6.1", tr("Inversione contabile: rottami e materiali di recupero")},
        {"N6.2", tr("Inversione contabile: oro e argento puro")},
        {"N6.3", tr("Inversione contabile: subappalto in edilizia")},
        {"N6.4", tr("Inversione contabile: cessione di fabbricati")},
        {"N6.5", tr("Inversione contabile: telefoni cellulari")},
        {"N6.6", tr("Inversione contabile: prodotti elettronici")},
        {"N6.7", tr("Inversione contabile: comparto edile e settori connessi")},
        {"N6.8", tr("Inversione contabile: settore energetico")},
        {"N6.9", tr("Inversione contabile: altri casi")},
        {"N7", tr("IVA assolta in un altro Stato dell'Unione europea")}
    };
}

QList<Voce> modalitaPagamento()
{
    return {
        {"MP01", tr("Contanti")},
        {"MP02", tr("Assegno")},
        {"MP03", tr("Assegno circolare")},
        {"MP04", tr("Contanti presso Tesoreria")},
        {"MP05", tr("Bonifico")},
        {"MP06", tr("Vaglia cambiario")},
        {"MP07", tr("Bollettino bancario")},
        {"MP08", tr("Carta di pagamento")},
        {"MP09", tr("RID")},
        {"MP10", tr("RID utenze")},
        {"MP11", tr("RID veloce")},
        {"MP12", tr("Ri.Ba.")},
        {"MP13", tr("MAV")},
        {"MP14", tr("Quietanza erario")},
        {"MP15", tr("Giroconto su conti di contabilità speciale")},
        {"MP16", tr("Domiciliazione bancaria")},
        {"MP17", tr("Domiciliazione postale")},
        {"MP18", tr("Bollettino di conto corrente postale")},
        {"MP19", tr("SEPA Direct Debit")},
        {"MP20", tr("SEPA Direct Debit CORE")},
        {"MP21", tr("SEPA Direct Debit B2B")},
        {"MP22", tr("Trattenuta su somme già riscosse")},
        {"MP23", tr("PagoPA")}
    };
}

QList<Voce> condizioniPagamento()
{
    return {
        {"TP01", tr("Pagamento a rate")},
        {"TP02", tr("Pagamento completo")},
        {"TP03", tr("Anticipo")}
    };
}

QList<Voce> tipiRitenuta()
{
    return {
        {"RT01", tr("Ritenuta persone fisiche")},
        {"RT02", tr("Ritenuta persone giuridiche")},
        {"RT03", tr("Contributo INPS")},
        {"RT04", tr("Contributo ENASARCO")},
        {"RT05", tr("Contributo ENPAM")},
        {"RT06", tr("Altro contributo previdenziale")}
    };
}

//Causali della certificazione unica
QList<Voce> causaliRitenuta()
{
    return {
        {"A", tr("Lavoro autonomo professionale abituale")},
        {"B", tr("Diritti d'autore e brevetti, da parte dell'autore")},
        {"C", tr("Utili da associazione in partecipazione")},
        {"D", tr("Utili a soci promotori e fondatori")},
        {"E", tr("Protesti cambiari levati dai segretari comunali")},
        {"G", tr("Cessazione di attività sportiva professionale")},
        {"H", tr("Cessazione di rapporti di agenzia")},
        {"I", tr("Cessazione di funzioni notarili")},
        {"L", tr("Opere dell'ingegno, non da parte dell'autore")},
        {"L1", tr("Diritti di sfruttamento acquistati a titolo oneroso")},
        {"M", tr("Lavoro autonomo occasionale, obblighi di fare o non fare")},
        {"M1", tr("Obblighi di fare, non fare o permettere")},
        {"M2", tr("Lavoro autonomo occasionale con gestione separata ENPAPI")},
        {"N", tr("Indennità e compensi per attività sportive e artistiche")},
        {"O", tr("Lavoro autonomo occasionale senza obbligo contributivo")},
        {"O1", tr("Obblighi di fare o non fare senza obbligo contributivo")},
        {"P", tr("Compensi a non residenti per l'uso di attrezzature")},
        {"Q", tr("Provvigioni di agente monomandatario")},
        {"R", tr("Provvigioni di agente plurimandatario")},
        {"S", tr("Provvigioni di commissionario")},
        {"T", tr("Provvigioni di mediatore")},
        {"U", tr("Provvigioni di procacciatore d'affari")},
        {"V", tr("Provvigioni per vendite a domicilio")},
        {"V1", tr("Attività commerciali non esercitate abitualmente")},
        {"V2", tr("Vendita diretta a domicilio, prestazioni occasionali")},
        {"W", tr("Contratti d'appalto verso condomìni")},
        {"X", tr("Canoni a società estere (2004)")},
        {"Y", tr("Canoni a società estere (2005)")},
        {"Z", tr("Titolo diverso dai precedenti")},
        {"ZO", tr("Titolo diverso dai precedenti (ZO)")}
    };
}

QList<Voce> tipiCassa()
{
    return {
        {"TC01", tr("Avvocati e procuratori legali")},
        {"TC02", tr("Dottori commercialisti")},
        {"TC03", tr("Geometri")},
        {"TC04", tr("Ingegneri e architetti liberi professionisti")},
        {"TC05", tr("Notariato")},
        {"TC06", tr("Ragionieri e periti commerciali")},
        {"TC07", tr("ENASARCO")},
        {"TC08", tr("ENPACL consulenti del lavoro")},
        {"TC09", tr("ENPAM medici")},
        {"TC10", tr("ENPAF farmacisti")},
        {"TC11", tr("ENPAV veterinari")},
        {"TC12", tr("ENPAIA agricoltura")},
        {"TC13", tr("Imprese di spedizione e agenzie marittime")},
        {"TC14", tr("INPGI giornalisti")},
        {"TC15", tr("ONAOSI")},
        {"TC16", tr("CASAGIT")},
        {"TC17", tr("EPPI periti industriali")},
        {"TC18", tr("EPAP pluricategoriale")},
        {"TC19", tr("ENPAB biologi")},
        {"TC20", tr("ENPAPI infermieri")},
        {"TC21", tr("ENPAP psicologi")},
        {"TC22", tr("INPS")}
    };
}

QList<Voce> esigibilitaIva()
{
    return {
        {"I", tr("Immediata")},
        {"D", tr("Differita")},
        {"S", tr("Scissione dei pagamenti (split payment)")}
    };
}

//-------------------------------------------------------------------------
// Testi e numeri
//-------------------------------------------------------------------------

QString testoAmmesso(const QString &testo, int lunghezza, bool soloAscii)
{
    const ushort massimo = soloAscii ? 0x7E : 0xFF;
    auto ammesso = [massimo](QChar c){
        const ushort u = c.unicode();
        return (u >= 0x20 && u <= 0x7E) || (u >= 0xA1 && u <= massimo);
    };

    QString risultato;
    for(const QChar c : testo){
        switch(c.unicode()){
        case 0x2018: case 0x2019: case 0x201A: case 0x2032: risultato += '\''; continue;
        case 0x201C: case 0x201D: case 0x201E: case 0x2033: risultato += '"'; continue;
        case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: case 0x2212: risultato += '-'; continue;
        case 0x2026: risultato += "..."; continue;
        case 0x20AC: risultato += "EUR"; continue;
        case 0x2022: risultato += '-'; continue;
        case 0x0153: risultato += "oe"; continue;
        case 0x0152: risultato += "OE"; continue;
        default: break;
        }
        if(c.isSpace()){
            risultato += ' ';
            continue;
        }
        if(ammesso(c)){
            risultato += c;
            continue;
        }
        if(c.unicode() == 0x00B0){      //grado, usato in "n°"
            risultato += 'o';
            continue;
        }
        //La lettera senza il segno che la rende estranea allo schema
        QString semplice;
        for(const QChar d : QString(c).normalized(QString::NormalizationForm_KD))
            if(!d.isMark() && ammesso(d))
                semplice += d;
        if(c.category() != QChar::Other_Control)
            risultato += semplice.isEmpty() ? QString("?") : semplice;
    }
    return risultato.simplified().left(lunghezza).trimmed();
}

double centesimi(double valore)
{
    return std::round(valore*100)/100;
}

namespace {

//Numero con il punto e con un numero di decimali compreso tra i due indicati
QString numero(double valore, int minimo = 2, int massimo = 2)
{
    QString testo = QString::number(valore, 'f', massimo);
    for(int decimali = massimo; decimali > minimo && testo.endsWith('0'); --decimali)
        testo.chop(1);
    if(testo.startsWith('-') && testo.count('0') + testo.count('.') + 1 == testo.size())
        testo.remove(0, 1);
    return testo;
}

//Importo con almeno due e al massimo otto decimali
QString preciso(double valore)
{
    return numero(valore, 2, 8);
}

QString senzaSpazi(const QString &testo)
{
    return QString(testo).remove(QRegularExpression("\\s")).toUpper();
}

QString codiceIva(const Soggetto &soggetto)
{
    QString codice = senzaSpazi(soggetto.partitaIva);
    //La sigla del paese davanti alla partita IVA e' gia' indicata a parte
    if(soggetto.paese.toUpper() == "IT" && codice.startsWith("IT") && codice.size() == 13)
        codice.remove(0, 2);
    return codice;
}

bool corrisponde(const QString &testo, const char *espressione)
{
    return QRegularExpression(QString("^(?:%1)$").arg(espressione)).match(testo).hasMatch();
}

//Solo le cifre e il segno iniziale; vuoto se la lunghezza non e' ammessa
QString telefono(const QString &testo)
{
    const QString numeri = QString(testo).remove(QRegularExpression("[^0-9+]"));
    return numeri.size() >= 5 && numeri.size() <= 12 ? numeri : QString();
}

QString emailContatti(const QString &testo)
{
    const QString indirizzo = testo.trimmed();
    return indirizzo.size() >= 7 && indirizzo.size() <= 256 && corrisponde(indirizzo, "[^@\\s]+@[^@\\s]+\\.[^@\\s]+")
            ? indirizzo : QString();
}

QString ibanAmmesso(const QString &testo)
{
    const QString iban = senzaSpazi(testo);
    return corrisponde(iban, "[A-Z]{2}[0-9]{2}[A-Z0-9]{11,30}") ? iban : QString();
}

bool contiene(const QList<Voce> &voci, const QString &codice)
{
    for(const Voce &v : voci)
        if(v.codice == codice)
            return true;
    return false;
}

//Prezzo di una unita' tolto lo sconto, per la quantita'
double totaleAtteso(const Riga &r)
{
    const double quantita = r.quantita == 0 ? 1 : r.quantita;
    return r.prezzoUnitario*(100-r.sconto)/100*quantita;
}

//Modalita' che si pagano sul conto del venditore
bool conConto(const QString &modalita)
{
    return modalita == "MP05" || modalita == "MP07" || modalita == "MP15" || modalita == "MP18";
}

}

//-------------------------------------------------------------------------
// Codici fiscali e partite IVA
//-------------------------------------------------------------------------

bool partitaIvaValida(const QString &partitaIva)
{
    if(!corrisponde(partitaIva, "[0-9]{11}") || partitaIva == QString(11, '0'))
        return false;
    int somma = 0;
    for(int i = 0; i < 10; ++i){
        int cifra = partitaIva.at(i).digitValue();
        if(i % 2 == 1){
            cifra *= 2;
            if(cifra > 9)
                cifra -= 9;
        }
        somma += cifra;
    }
    return (10 - somma % 10) % 10 == partitaIva.at(10).digitValue();
}

bool codiceFiscaleValido(const QString &codiceFiscale)
{
    const QString codice = codiceFiscale.toUpper();
    if(codice.size() == 11)
        return partitaIvaValida(codice);
    if(!corrisponde(codice, "[A-Z0-9]{16}"))
        return false;
    //Valori delle posizioni dispari, per le lettere dalla A alla Z; le cifre valgono come A-J
    static const int dispari[26] = {1,0,5,7,9,13,15,17,19,21,2,4,18,20,11,3,6,8,12,14,16,10,22,25,24,23};
    int somma = 0;
    for(int i = 0; i < 15; ++i){
        const QChar c = codice.at(i);
        const int valore = c.isDigit() ? c.digitValue() : c.unicode() - 'A';
        somma += i % 2 == 0 ? dispari[valore] : valore;
    }
    return codice.at(15) == QChar('A' + somma % 26);
}

//-------------------------------------------------------------------------
// Importi
//-------------------------------------------------------------------------

Totali totali(const Fattura &fattura)
{
    const Documento &d = fattura.documento;
    Totali t;

    double merce = 0, soggetto = 0;
    QMap<QPair<int,QString>,double> gruppi;    //aliquota in centesimi e natura
    auto aggiungi = [&](double iva, const QString &natura, double importo){
        gruppi[qMakePair(qRound(iva*100), natura)] += importo;
    };
    for(const Riga &r : fattura.righe){
        aggiungi(r.iva, r.natura, r.totale);
        if(r.tipoCessione != "AC")
            merce += r.totale;
        if(r.ritenuta)
            soggetto += r.totale;
    }
    if(d.cassa.presente){
        t.cassa = centesimi(merce*d.cassa.aliquota/100);
        aggiungi(d.cassa.aliquotaIva, d.cassa.natura, t.cassa);
        if(d.cassa.ritenuta)
            soggetto += t.cassa;
    }

    for(auto it = gruppi.constBegin(); it != gruppi.constEnd(); ++it){
        Riepilogo r;
        r.aliquota = it.key().first/100.0;
        r.natura = it.key().second;
        r.imponibile = centesimi(it.value());
        r.imposta = centesimi(r.imponibile*r.aliquota/100);
        t.imponibile += r.imponibile;
        t.imposta += r.imposta;
        t.riepilogo << r;
    }
    t.imponibile = centesimi(t.imponibile);
    t.imposta = centesimi(t.imposta);
    t.documento = centesimi(t.imponibile + t.imposta);
    if(d.ritenuta.presente)
        t.ritenuta = centesimi(soggetto*d.ritenuta.aliquota/100);
    t.daPagare = centesimi(t.documento - t.ritenuta - (d.esigibilita == "S" ? t.imposta : 0));
    return t;
}

QString condizioni(const Pagamento &pagamento)
{
    if(!pagamento.condizioni.isEmpty())
        return pagamento.condizioni;
    return pagamento.rate.size() > 1 ? "TP01" : "TP02";
}

//-------------------------------------------------------------------------
// Controlli
//-------------------------------------------------------------------------

namespace {

void controllaSoggetto(const Soggetto &s, const QString &chi, Esito &esito)
{
    const QString iva = codiceIva(s);
    const QString paese = s.paese.toUpper();
    const QString fiscale = senzaSpazi(s.codiceFiscale);

    if(!iva.isEmpty()){
        if(!corrisponde(paese, "[A-Z]{2}"))
            esito.errori << tr("%1: indicare la sigla di due lettere del paese della partita IVA").arg(chi);
        else if(paese == "IT" && !partitaIvaValida(iva))
            esito.errori << tr("%1: la partita IVA %2 non è valida").arg(chi, iva);
        else if(iva.size() > 28 || testoAmmesso(iva, 28, true) != iva)
            esito.errori << tr("%1: la partita IVA %2 non è valida").arg(chi, iva);
    }
    if(!fiscale.isEmpty()){
        if(!corrisponde(fiscale, "[A-Z0-9]{11,16}"))
            esito.errori << tr("%1: il codice fiscale %2 deve avere da 11 a 16 lettere o cifre").arg(chi, fiscale);
        else if(paese == "IT" && !codiceFiscaleValido(fiscale))
            esito.errori << tr("%1: il codice fiscale %2 non è valido").arg(chi, fiscale);
    }
    const bool denominazione = !testoAmmesso(s.denominazione, 80).isEmpty();
    const bool nome = !testoAmmesso(s.nome, 60).isEmpty();
    const bool cognome = !testoAmmesso(s.cognome, 60).isEmpty();
    if(!denominazione && !(nome && cognome))
        esito.errori << tr("%1: indicare la denominazione oppure nome e cognome").arg(chi);
}

void controllaSede(const Sede &s, const QString &chi, Esito &esito)
{
    const QString nazione = s.nazione.toUpper();
    if(testoAmmesso(s.indirizzo, 60).isEmpty())
        esito.errori << tr("%1: manca l'indirizzo").arg(chi);
    if(testoAmmesso(s.comune, 60).isEmpty())
        esito.errori << tr("%1: manca il comune").arg(chi);
    if(!corrisponde(nazione, "[A-Z]{2}"))
        esito.errori << tr("%1: indicare la sigla di due lettere della nazione").arg(chi);
    if(nazione == "IT"){
        if(!corrisponde(s.cap.trimmed(), "[0-9]{5}"))
            esito.errori << tr("%1: il CAP deve avere cinque cifre").arg(chi);
        if(!s.provincia.trimmed().isEmpty() && !corrisponde(s.provincia.trimmed().toUpper(), "[A-Z]{2}"))
            esito.errori << tr("%1: la provincia va indicata con la sigla di due lettere").arg(chi);
    }
}

void controllaAliquota(double iva, const QString &natura, const QString &dove, Esito &esito)
{
    if(iva < 0 || iva > 100 || (iva > 0 && iva < 1))                           //00424
        esito.errori << tr("%1: l'aliquota IVA %2 non è una percentuale valida").arg(dove, numero(iva));
    if(qFuzzyIsNull(iva) && natura.isEmpty())                                  //00400, 00413
        esito.errori << tr("%1: con IVA a zero va indicata la natura dell'operazione").arg(dove);
    else if(!qFuzzyIsNull(iva) && !natura.isEmpty())                           //00401, 00414
        esito.errori << tr("%1: la natura si indica soltanto con IVA a zero").arg(dove);
    else if(!natura.isEmpty() && !contiene(nature(), natura))                  //00445
        esito.errori << tr("%1: la natura %2 non è ammessa").arg(dove, natura);
}

}

Esito controlla(const Fattura &f)
{
    Esito esito;
    const Trasmissione &t = f.trasmissione;
    const Documento &d = f.documento;
    const Totali importi = totali(f);
    const bool pa = t.formato == PubblicaAmministrazione;
    const QString destinatario = senzaSpazi(t.codiceDestinatario);
    const QString paeseCliente = f.cliente.soggetto.paese.toUpper();
    const bool clienteEstero = (!codiceIva(f.cliente.soggetto).isEmpty() && paeseCliente != "IT")
            || f.cliente.sede.nazione.toUpper() != "IT";

    //----- trasmissione
    if(!corrisponde(t.paese.toUpper(), "[A-Z]{2}") || senzaSpazi(t.codice).isEmpty() || senzaSpazi(t.codice).size() > 28)
        esito.errori << tr("Trasmissione: indicare paese e codice fiscale di chi trasmette il file");
    if(!corrisponde(t.progressivo, "[A-Za-z0-9]{1,10}"))
        esito.errori << tr("Trasmissione: il progressivo di invio non è valido");
    if(t.formato != PubblicaAmministrazione && t.formato != Privati)
        esito.errori << tr("Trasmissione: formato sconosciuto");
    if(pa){
        if(!corrisponde(destinatario, "[A-Z0-9]{6}"))                           //00427
            esito.errori << tr("Pubblica amministrazione: il codice univoco ufficio ha sei caratteri "
                               "(si trova nell'indice delle pubbliche amministrazioni, IPA)");
    }
    else{
        if(!corrisponde(destinatario, "[A-Z0-9]{7}"))                           //00427
            esito.errori << tr("Privati: il codice destinatario ha sette caratteri; se il cliente non ne ha uno "
                               "usare 0000000");
        else if(destinatario == DestinatarioEstero
                && (codiceIva(f.cliente.soggetto).isEmpty() || paeseCliente == "IT"))      //00313
            esito.errori << tr("Il codice XXXXXXX vale solo per clienti esteri, con identificativo fiscale estero");
        else if(clienteEstero && destinatario == DestinatarioGenerico)
            esito.avvisi << tr("Per un cliente estero di norma si usa il codice destinatario XXXXXXX");
        if(destinatario == DestinatarioGenerico){
            if(!t.pec.trimmed().isEmpty()){
                if(!corrisponde(t.pec.trimmed(), "[!#-'*+/-9=?A-Z^-~-]+(\\.[!#-'*+/-9=?A-Z^-~-]+)*@"
                                                 "[!#-'*+/-9=?A-Z^-~-]+(\\.[!#-'*+/-9=?A-Z^-~-]+)+")
                        || t.pec.trimmed().size() > 256)
                    esito.errori << tr("L'indirizzo PEC del destinatario non è valido");
            }
            else if(!codiceIva(f.cliente.soggetto).isEmpty() && !clienteEstero)
                esito.avvisi << tr("Senza codice destinatario né PEC il cliente troverà la fattura solo nella sua "
                                   "area riservata: conviene avvisarlo");
        }
    }

    //----- venditore e cliente
    const QString venditore = tr("Azienda"), cliente = tr("Cliente");
    controllaSoggetto(f.cedente.soggetto, venditore, esito);
    controllaSede(f.cedente.sede, venditore, esito);
    if(codiceIva(f.cedente.soggetto).isEmpty())
        esito.errori << tr("Azienda: manca la partita IVA");
    if(!contiene(regimiFiscali(), f.cedente.regime))
        esito.errori << tr("Azienda: scegliere il regime fiscale");
    if(f.cedente.regime == "RF21" && d.data < QDate(2027, 1, 1))
        esito.errori << tr("Il regime RF21 è ammesso dal 2027");
    if(f.cedente.reaUfficio.trimmed().isEmpty() != f.cedente.reaNumero.trimmed().isEmpty())
        esito.errori << tr("Azienda: per l'iscrizione REA servono sia la provincia dell'ufficio sia il numero");
    else if(!f.cedente.reaUfficio.trimmed().isEmpty()
            && !corrisponde(f.cedente.reaUfficio.trimmed().toUpper(), "[A-Z]{2}"))
        esito.errori << tr("Azienda: l'ufficio REA è la sigla di due lettere della provincia");

    controllaSoggetto(f.cliente.soggetto, cliente, esito);
    controllaSede(f.cliente.sede, cliente, esito);
    const QString ivaCliente = codiceIva(f.cliente.soggetto);
    if(ivaCliente.isEmpty() && senzaSpazi(f.cliente.soggetto.codiceFiscale).isEmpty())         //00417
        esito.errori << tr("Cliente: serve la partita IVA o il codice fiscale");
    const bool stesso = !ivaCliente.isEmpty() && ivaCliente == codiceIva(f.cedente.soggetto)
            && paeseCliente == f.cedente.soggetto.paese.toUpper();
    if(d.tipo == "TD27" && !stesso)                                              //00472
        esito.errori << tr("Per l'autoconsumo (TD27) il cliente deve coincidere con l'azienda");
    else if(d.tipo != "TD27" && stesso)                                          //00471
        esito.errori << tr("Il cliente non può avere la stessa partita IVA dell'azienda");
    if(f.cedente.soggetto.paese.toUpper() != "IT" && !ivaCliente.isEmpty() && paeseCliente != "IT")   //00476
        esito.errori << tr("Venditore e cliente non possono essere entrambi esteri");

    //----- documento
    if(!contiene(tipiDocumento(), d.tipo))
        esito.errori << tr("Scegliere il tipo di documento");
    if(!d.data.isValid() || d.data < QDate(1970, 1, 1))
        esito.errori << tr("La data del documento non è valida");
    else if(d.data > QDate::currentDate())                                       //00403
        esito.errori << tr("La data del documento non può essere successiva a oggi");
    const QString numeroDocumento = d.numero.trimmed();
    if(numeroDocumento.isEmpty() || numeroDocumento.size() > 20
            || testoAmmesso(numeroDocumento, 20, true) != numeroDocumento
            || !numeroDocumento.contains(QRegularExpression("[0-9]")))           //00425
        esito.errori << tr("Il numero del documento va indicato, con almeno una cifra e non più di 20 caratteri");
    if(!contiene(esigibilitaIva(), d.esigibilita))
        esito.errori << tr("Scegliere l'esigibilità dell'IVA");

    //----- righe
    if(f.righe.isEmpty())
        esito.errori << tr("La fattura non ha righe");
    if(f.righe.size() > 9999)
        esito.errori << tr("Una fattura può avere al massimo 9999 righe");
    for(int i = 0; i < f.righe.size(); ++i){
        const Riga &r = f.righe.at(i);
        const QString dove = tr("Riga %1").arg(i+1);
        if(testoAmmesso(r.descrizione, 1000).isEmpty())
            esito.errori << tr("%1: manca la descrizione").arg(dove);
        controllaAliquota(r.iva, r.natura, dove, esito);
        if(std::fabs(totaleAtteso(r) - r.totale) > Tolleranza)                   //00423
            esito.errori << tr("%1: il totale %2 non corrisponde a prezzo, sconto e quantità (%3). "
                               "Ricalcolare gli importi del documento").arg(dove, numero(r.totale),
                                                                            numero(totaleAtteso(r)));
        if(d.esigibilita == "S" && r.natura.startsWith("N6"))                    //00420
            esito.errori << tr("%1: la scissione dei pagamenti non è compatibile con l'inversione contabile").arg(dove);
        if(f.cedente.regime == "RF19" && !qFuzzyIsNull(r.iva))
            esito.avvisi << tr("%1: nel regime forfetario di norma l'IVA è zero (natura N2.2)").arg(dove);
    }

    //----- ritenuta, cassa, bollo
    if(d.ritenuta.presente){
        if(!contiene(tipiRitenuta(), d.ritenuta.tipo) || !contiene(causaliRitenuta(), d.ritenuta.causale))
            esito.errori << tr("Ritenuta: scegliere il tipo e la causale");
        if(d.ritenuta.aliquota <= 0 || d.ritenuta.aliquota > 100)
            esito.errori << tr("Ritenuta: l'aliquota non è valida");
        if(importi.ritenuta == 0)
            esito.errori << tr("Ritenuta: nessuna riga è soggetta a ritenuta");
    }
    bool soggette = d.cassa.presente && d.cassa.ritenuta;
    for(const Riga &r : f.righe)
        soggette = soggette || r.ritenuta;
    if(soggette && !d.ritenuta.presente)                                         //00411, 00415
        esito.errori << tr("Ci sono importi soggetti a ritenuta ma i dati della ritenuta mancano");
    if(d.cassa.presente){
        if(!contiene(tipiCassa(), d.cassa.tipo))
            esito.errori << tr("Cassa previdenziale: scegliere il tipo di cassa");
        if(d.cassa.aliquota <= 0 || d.cassa.aliquota > 100)
            esito.errori << tr("Cassa previdenziale: l'aliquota del contributo non è valida");
        controllaAliquota(d.cassa.aliquotaIva, d.cassa.natura, tr("Cassa previdenziale"), esito);
    }
    double senzaIva = 0;
    for(const Riepilogo &r : importi.riepilogo){
        if(r.natura == "N1" || r.natura.startsWith("N2") || r.natura == "N3.5" || r.natura == "N3.6" || r.natura == "N4")
            senzaIva += r.imponibile;
        if(!r.natura.isEmpty() && testoAmmesso(f.riferimentiNormativi.value(r.natura), 100).isEmpty())
            esito.avvisi << tr("Natura %1: conviene indicare la norma di riferimento").arg(r.natura);
    }
    if(d.bollo && d.importoBollo <= 0)
        esito.errori << tr("Bollo: indicare l'importo");
    if(!d.bollo && senzaIva > SogliaBollo)
        esito.avvisi << tr("Gli importi senza IVA superano %1 euro: controllare se è dovuta l'imposta di bollo")
                        .arg(numero(SogliaBollo));

    //----- riferimenti
    bool tracciabilita = false, collegata = false;
    for(const Riferimento &r : d.riferimenti){
        const QString documento = r.documento.trimmed();
        if(documento.isEmpty() || documento.size() > 20)
            esito.errori << tr("Riferimenti: ogni riga ha bisogno del numero del documento (al massimo 20 caratteri)");
        if(r.cup.trimmed().size() > 15 || r.cig.trimmed().size() > 15)
            esito.errori << tr("Riferimenti: CUP e CIG hanno al massimo 15 caratteri");
        if(r.numItem.trimmed().size() > 20 || r.commessa.trimmed().size() > 100)
            esito.errori << tr("Riferimenti: voce o commessa troppo lunga");
        if(r.tipo == Riferimento::FatturaCollegata){
            collegata = true;
            if(r.data.isValid() && d.data < r.data)                              //00418
                esito.errori << tr("La data del documento non può precedere quella della fattura collegata");
        }
        else if(!r.cig.trimmed().isEmpty() || !r.cup.trimmed().isEmpty())
            tracciabilita = true;
    }
    for(const Ddt &ddt : d.ddt)
        if(ddt.numero.trimmed().isEmpty() || ddt.numero.trimmed().size() > 20 || !ddt.data.isValid())
            esito.errori << tr("DDT: indicare numero e data");
    if(d.tipo == "TD04" && !collegata)
        esito.avvisi << tr("Nota di credito: conviene indicare la fattura collegata");
    if((d.tipo == "TD24" || d.tipo == "TD25") && d.ddt.isEmpty())
        esito.avvisi << tr("Fattura differita senza riferimenti ai documenti di trasporto");
    if(pa){
        if(!tracciabilita)
            esito.avvisi << tr("Pubblica amministrazione: mancano CIG e CUP. Se la fornitura li prevede, senza "
                               "di essi la fattura non può essere pagata");
        if(d.esigibilita != "S" && importi.imposta != 0)
            esito.avvisi << tr("Pubblica amministrazione: di norma si applica la scissione dei pagamenti");
    }
    if(d.trasporto.presente && (d.trasporto.colli > 9999 || d.trasporto.pesoLordo >= 10000
                                || d.trasporto.pesoNetto >= 10000))
        esito.errori << tr("Trasporto: colli o pesi troppo grandi");

    //----- pagamento
    if(f.pagamento.presente && !f.pagamento.rate.isEmpty()){
        double somma = 0;
        for(const Rata &r : f.pagamento.rate){
            somma += r.importo;
            if(!contiene(modalitaPagamento(), r.modalita))
                esito.errori << tr("Pagamento: scegliere la modalità");
            if(conConto(r.modalita) && r.modalita == "MP05" && ibanAmmesso(f.pagamento.iban).isEmpty())
                esito.avvisi << tr("Pagamento con bonifico senza un IBAN valido");
        }
        if(!contiene(condizioniPagamento(), condizioni(f.pagamento)))
            esito.errori << tr("Pagamento: scegliere le condizioni");
        if(std::fabs(somma - importi.daPagare) > Tolleranza)
            esito.avvisi << tr("Pagamento: la somma delle rate (%1) è diversa dall'importo da pagare (%2)")
                            .arg(numero(somma), numero(importi.daPagare));
    }
    if(!f.pagamento.iban.trimmed().isEmpty() && ibanAmmesso(f.pagamento.iban).isEmpty())
        esito.avvisi << tr("L'IBAN non è valido e non verrà scritto");

    //----- allegati
    qint64 dimensione = 0;
    for(const Allegato &a : f.allegati){
        if(testoAmmesso(a.nome, 60, false).isEmpty())
            esito.errori << tr("Allegati: ogni allegato deve avere un nome");
        if(a.dati.isEmpty())
            esito.errori << tr("Allegati: il file \"%1\" non si può leggere o è vuoto").arg(a.nome);
        dimensione += (a.dati.size()+2)/3*4;
    }
    if(dimensione >= DimensioneMassima)
        esito.errori << tr("Allegati troppo grandi: il file non può superare 5 MB");

    esito.errori.removeDuplicates();
    esito.avvisi.removeDuplicates();
    return esito;
}

//-------------------------------------------------------------------------
// File
//-------------------------------------------------------------------------

QString progressivo(int numeroInvio)
{
    return QString::number(numeroInvio, 36).toUpper().rightJustified(5, '0').right(5);
}

QString nomeFile(const Trasmissione &t)
{
    return t.paese.toUpper() + senzaSpazi(t.codice) + "_" + t.progressivo.right(5) + ".xml";
}

namespace {

class Scrittore
{
public:
    explicit Scrittore(QByteArray *uscita) : x(uscita)
    {
        x.setAutoFormatting(true);
        x.setAutoFormattingIndent(2);
    }

    //Elemento presente solo se ha un valore
    void campo(const char *nome, const QString &valore)
    {
        if(!valore.isEmpty())
            x.writeTextElement(nome, valore);
    }
    void testo(const char *nome, const QString &valore, int lunghezza)
    {
        campo(nome, testoAmmesso(valore, lunghezza));
    }
    void ascii(const char *nome, const QString &valore, int lunghezza)
    {
        campo(nome, testoAmmesso(valore, lunghezza, true));
    }
    void data(const char *nome, const QDate &valore)
    {
        if(valore.isValid())
            x.writeTextElement(nome, valore.toString("yyyy-MM-dd"));
    }
    void apri(const char *nome) { x.writeStartElement(nome); }
    void chiudi() { x.writeEndElement(); }

    void idFiscale(const QString &paese, const QString &codice)
    {
        apri("IdFiscaleIVA");
        campo("IdPaese", paese.toUpper());
        campo("IdCodice", codice);
        chiudi();
    }

    void anagrafica(const Soggetto &s)
    {
        apri("Anagrafica");
        if(!testoAmmesso(s.denominazione, 80).isEmpty())
            testo("Denominazione", s.denominazione, 80);
        else{
            testo("Nome", s.nome, 60);
            testo("Cognome", s.cognome, 60);
        }
        chiudi();
    }

    void datiFiscali(const Soggetto &s)
    {
        if(!codiceIva(s).isEmpty())
            idFiscale(s.paese, codiceIva(s));
        campo("CodiceFiscale", senzaSpazi(s.codiceFiscale));
    }

    void sede(const Sede &s)
    {
        const bool italiana = s.nazione.toUpper() == "IT";
        apri("Sede");
        testo("Indirizzo", s.indirizzo, 60);
        ascii("NumeroCivico", s.civico, 8);
        //Per gli indirizzi esteri le specifiche chiedono un CAP di zeri
        campo("CAP", italiana ? s.cap.trimmed() : QString("00000"));
        testo("Comune", s.comune, 60);
        if(italiana)
            campo("Provincia", s.provincia.trimmed().toUpper());
        campo("Nazione", s.nazione.toUpper());
        chiudi();
    }

    QXmlStreamWriter x;
};

void intestazione(Scrittore &s, const Fattura &f)
{
    const Trasmissione &t = f.trasmissione;
    const Cedente &c = f.cedente;
    const QString destinatario = senzaSpazi(t.codiceDestinatario);

    s.apri("FatturaElettronicaHeader");

    s.apri("DatiTrasmissione");
    s.apri("IdTrasmittente");
    s.campo("IdPaese", t.paese.toUpper());
    s.campo("IdCodice", senzaSpazi(t.codice));
    s.chiudi();
    s.campo("ProgressivoInvio", t.progressivo);
    s.campo("FormatoTrasmissione", t.formato);
    s.campo("CodiceDestinatario", destinatario);
    if(!telefono(t.telefono).isEmpty() || !emailContatti(t.email).isEmpty()){
        s.apri("ContattiTrasmittente");
        s.campo("Telefono", telefono(t.telefono));
        s.campo("Email", emailContatti(t.email));
        s.chiudi();
    }
    if(destinatario == DestinatarioGenerico)
        s.campo("PECDestinatario", t.pec.trimmed());
    s.chiudi();

    s.apri("CedentePrestatore");
    s.apri("DatiAnagrafici");
    s.datiFiscali(c.soggetto);
    s.anagrafica(c.soggetto);
    s.campo("RegimeFiscale", c.regime);
    s.chiudi();
    s.sede(c.sede);
    if(!c.reaUfficio.trimmed().isEmpty()){
        s.apri("IscrizioneREA");
        s.campo("Ufficio", c.reaUfficio.trimmed().toUpper());
        s.ascii("NumeroREA", c.reaNumero, 20);
        if(c.capitaleSociale > 0)
            s.campo("CapitaleSociale", numero(c.capitaleSociale));
        s.campo("SocioUnico", c.socioUnico);
        s.campo("StatoLiquidazione", c.liquidazione == "LS" ? "LS" : "LN");
        s.chiudi();
    }
    if(!telefono(c.telefono).isEmpty() || !telefono(c.fax).isEmpty() || !emailContatti(c.email).isEmpty()){
        s.apri("Contatti");
        s.campo("Telefono", telefono(c.telefono));
        s.campo("Fax", telefono(c.fax));
        s.campo("Email", emailContatti(c.email));
        s.chiudi();
    }
    s.chiudi();

    s.apri("CessionarioCommittente");
    s.apri("DatiAnagrafici");
    s.datiFiscali(f.cliente.soggetto);
    s.anagrafica(f.cliente.soggetto);
    s.chiudi();
    s.sede(f.cliente.sede);
    s.chiudi();

    s.chiudi();
}

void datiGenerali(Scrittore &s, const Fattura &f, const Totali &importi)
{
    const Documento &d = f.documento;
    s.apri("DatiGenerali");

    s.apri("DatiGeneraliDocumento");
    s.campo("TipoDocumento", d.tipo);
    s.campo("Divisa", "EUR");
    s.data("Data", d.data);
    s.ascii("Numero", d.numero, 20);
    if(d.ritenuta.presente){
        s.apri("DatiRitenuta");
        s.campo("TipoRitenuta", d.ritenuta.tipo);
        s.campo("ImportoRitenuta", numero(importi.ritenuta));
        s.campo("AliquotaRitenuta", numero(d.ritenuta.aliquota));
        s.campo("CausalePagamento", d.ritenuta.causale);
        s.chiudi();
    }
    if(d.bollo){
        s.apri("DatiBollo");
        s.campo("BolloVirtuale", "SI");
        s.campo("ImportoBollo", numero(d.importoBollo));
        s.chiudi();
    }
    if(d.cassa.presente){
        double base = 0;
        for(const Riga &r : f.righe)
            if(r.tipoCessione != "AC")
                base += r.totale;
        s.apri("DatiCassaPrevidenziale");
        s.campo("TipoCassa", d.cassa.tipo);
        s.campo("AlCassa", numero(d.cassa.aliquota));
        s.campo("ImportoContributoCassa", numero(importi.cassa));
        s.campo("ImponibileCassa", numero(base));
        s.campo("AliquotaIVA", numero(d.cassa.aliquotaIva));
        if(d.cassa.ritenuta)
            s.campo("Ritenuta", "SI");
        s.campo("Natura", d.cassa.natura);
        s.chiudi();
    }
    s.campo("ImportoTotaleDocumento", numero(importi.documento));
    //La causale lunga si divide in piu' elementi, senza spezzare le parole
    QString causale = testoAmmesso(d.causale, 4000);
    while(!causale.isEmpty()){
        int taglio = causale.size() <= 200 ? causale.size() : causale.lastIndexOf(' ', 200);
        if(taglio <= 0)
            taglio = 200;
        s.testo("Causale", causale.left(taglio), 200);
        causale = causale.mid(taglio).trimmed();
    }
    s.chiudi();

    const struct { Riferimento::Tipo tipo; const char *nome; } blocchi[] = {
        {Riferimento::Ordine, "DatiOrdineAcquisto"}, {Riferimento::Contratto, "DatiContratto"},
        {Riferimento::Convenzione, "DatiConvenzione"}, {Riferimento::Ricezione, "DatiRicezione"},
        {Riferimento::FatturaCollegata, "DatiFattureCollegate"}
    };
    for(const auto &blocco : blocchi){
        for(const Riferimento &r : d.riferimenti){
            if(r.tipo != blocco.tipo)
                continue;
            s.apri(blocco.nome);
            s.ascii("IdDocumento", r.documento, 20);
            s.data("Data", r.data);
            s.ascii("NumItem", r.numItem, 20);
            s.testo("CodiceCommessaConvenzione", r.commessa, 100);
            s.ascii("CodiceCUP", r.cup, 15);
            s.ascii("CodiceCIG", r.cig, 15);
            s.chiudi();
        }
    }
    for(const Ddt &ddt : d.ddt){
        s.apri("DatiDDT");
        s.ascii("NumeroDDT", ddt.numero, 20);
        s.data("DataDDT", ddt.data);
        s.chiudi();
    }
    const Trasporto &t = d.trasporto;
    if(t.presente){
        s.apri("DatiTrasporto");
        s.testo("MezzoTrasporto", t.mezzo, 80);
        s.testo("CausaleTrasporto", t.causale, 100);
        if(t.colli > 0)
            s.campo("NumeroColli", QString::number(t.colli));
        s.testo("Descrizione", t.aspetto, 100);
        if(t.pesoLordo > 0 || t.pesoNetto > 0)
            s.campo("UnitaMisuraPeso", "KG");
        if(t.pesoLordo > 0)
            s.campo("PesoLordo", numero(t.pesoLordo));
        if(t.pesoNetto > 0)
            s.campo("PesoNetto", numero(t.pesoNetto));
        s.data("DataInizioTrasporto", t.inizio);
        s.chiudi();
    }

    s.chiudi();
}

void beniServizi(Scrittore &s, const Fattura &f, const Totali &importi)
{
    s.apri("DatiBeniServizi");
    for(int i = 0; i < f.righe.size(); ++i){
        const Riga &r = f.righe.at(i);
        //La quantita' non puo' essere negativa: il segno passa al prezzo
        const double segno = r.quantita < 0 ? -1 : 1;

        s.apri("DettaglioLinee");
        s.campo("NumeroLinea", QString::number(i+1));
        s.campo("TipoCessionePrestazione", r.tipoCessione);
        const QPair<const char*,QString> codici[] = { {"EAN", r.codiceEan}, {"INTERNO", r.codiceInterno} };
        for(const auto &codice : codici){
            if(testoAmmesso(codice.second, 35).isEmpty())
                continue;
            s.apri("CodiceArticolo");
            s.campo("CodiceTipo", codice.first);
            s.testo("CodiceValore", codice.second, 35);
            s.chiudi();
        }
        s.testo("Descrizione", r.descrizione, 1000);
        if(r.quantita != 0){
            s.campo("Quantita", preciso(segno*r.quantita));
            s.ascii("UnitaMisura", r.unita, 10);
        }
        s.campo("PrezzoUnitario", preciso(segno*r.prezzoUnitario));
        if(!qFuzzyIsNull(r.sconto)){
            s.apri("ScontoMaggiorazione");
            s.campo("Tipo", r.sconto > 0 ? "SC" : "MG");
            //Con piu' di due decimali la percentuale perderebbe precisione: si scrive l'importo
            const double percentuale = std::fabs(r.sconto);
            if(std::fabs(centesimi(percentuale) - percentuale) < 1e-9 && percentuale <= 100)
                s.campo("Percentuale", numero(percentuale));
            else
                s.campo("Importo", preciso(std::fabs(r.prezzoUnitario*r.sconto/100)));
            s.chiudi();
        }
        s.campo("PrezzoTotale", preciso(r.totale));
        s.campo("AliquotaIVA", numero(r.iva));
        if(r.ritenuta)
            s.campo("Ritenuta", "SI");
        s.campo("Natura", r.natura);
        s.chiudi();
    }
    for(const Riepilogo &r : importi.riepilogo){
        s.apri("DatiRiepilogo");
        s.campo("AliquotaIVA", numero(r.aliquota));
        s.campo("Natura", r.natura);
        s.campo("ImponibileImporto", numero(r.imponibile));
        s.campo("Imposta", numero(r.imposta));
        //La scissione e il differimento riguardano soltanto l'imposta
        s.campo("EsigibilitaIVA", r.natura.isEmpty() ? f.documento.esigibilita : QString("I"));
        if(!r.natura.isEmpty())
            s.testo("RiferimentoNormativo", f.riferimentiNormativi.value(r.natura), 100);
        s.chiudi();
    }
    s.chiudi();
}

}

QByteArray xml(const Fattura &f)
{
    QByteArray uscita;
    Scrittore s(&uscita);
    const Totali importi = totali(f);

    s.x.writeStartDocument("1.0");
    s.x.writeStartElement("p:FatturaElettronica");
    s.x.writeAttribute("xmlns:p", "http://ivaservizi.agenziaentrate.gov.it/docs/xsd/fatture/v1.2");
    s.x.writeAttribute("xmlns:ds", "http://www.w3.org/2000/09/xmldsig#");
    s.x.writeAttribute("versione", f.trasmissione.formato);

    intestazione(s, f);

    s.apri("FatturaElettronicaBody");
    datiGenerali(s, f, importi);
    beniServizi(s, f, importi);

    const Pagamento &p = f.pagamento;
    if(p.presente && !p.rate.isEmpty()){
        s.apri("DatiPagamento");
        s.campo("CondizioniPagamento", condizioni(p));
        for(const Rata &r : p.rate){
            s.apri("DettaglioPagamento");
            s.testo("Beneficiario", p.beneficiario, 200);
            s.campo("ModalitaPagamento", r.modalita);
            s.data("DataScadenzaPagamento", r.scadenza);
            s.campo("ImportoPagamento", numero(r.importo));
            if(conConto(r.modalita)){
                s.testo("IstitutoFinanziario", p.istituto, 80);
                s.campo("IBAN", ibanAmmesso(p.iban));
            }
            s.chiudi();
        }
        s.chiudi();
    }

    for(const Allegato &a : f.allegati){
        const int punto = a.nome.lastIndexOf('.');
        s.apri("Allegati");
        s.testo("NomeAttachment", a.nome, 60);
        if(punto >= 0)
            s.ascii("FormatoAttachment", a.nome.mid(punto+1).toUpper(), 10);
        s.testo("DescrizioneAttachment", a.descrizione, 100);
        s.campo("Attachment", QString::fromLatin1(a.dati.toBase64()));
        s.chiudi();
    }
    s.chiudi();

    s.x.writeEndElement();
    s.x.writeEndDocument();
    return uscita;
}

}
