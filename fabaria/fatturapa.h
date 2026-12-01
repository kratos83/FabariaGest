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
#ifndef FATTURAPA_H
#define FATTURAPA_H

#include <QByteArray>
#include <QCoreApplication>
#include <QDate>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

namespace FatturaPA {

//-------------------------------------------------------------------------
// Codici ufficiali
//-------------------------------------------------------------------------

struct Voce {
    QString codice, descrizione;
};

QList<Voce> regimiFiscali();
QList<Voce> tipiDocumento();        //quelli che nascono da un documento di vendita
QList<Voce> nature();               //solo i codici di dettaglio ammessi
QList<Voce> modalitaPagamento();
QList<Voce> condizioniPagamento();
QList<Voce> tipiRitenuta();
QList<Voce> causaliRitenuta();
QList<Voce> tipiCassa();
QList<Voce> esigibilitaIva();

extern const char *const PubblicaAmministrazione;   //"FPA12"
extern const char *const Privati;                   //"FPR12"
extern const char *const DestinatarioGenerico;      //"0000000"
extern const char *const DestinatarioEstero;        //"XXXXXXX"

//-------------------------------------------------------------------------
// Dati della fattura
//-------------------------------------------------------------------------

struct Soggetto {
    QString paese = "IT";           //paese della partita IVA
    QString partitaIva;
    QString codiceFiscale;
    QString denominazione, nome, cognome;
};

struct Sede {
    QString indirizzo, civico, cap, comune, provincia;
    QString nazione = "IT";
};

struct Trasmissione {
    QString paese = "IT";
    QString codice;                 //codice fiscale o partita IVA di chi trasmette
    QString progressivo;
    QString formato = "FPR12";
    QString codiceDestinatario;
    QString pec;
    QString telefono, email;
};

struct Cedente {
    Soggetto soggetto;
    QString regime = "RF01";
    Sede sede;
    //Iscrizione al registro delle imprese: facoltativa
    QString reaUfficio, reaNumero;
    double capitaleSociale = 0;
    QString socioUnico;             //"SU", "SM" o vuoto
    QString liquidazione = "LN";    //"LN" o "LS"
    QString telefono, fax, email;
};

struct Cliente {
    Soggetto soggetto;
    Sede sede;
};

struct Riga {
    QString codiceEan, codiceInterno;
    QString tipoCessione;           //"SC" sconto, "AC" spesa accessoria, vuoto per la merce
    QString descrizione;
    double quantita = 0;            //0: non indicata
    QString unita;
    double prezzoUnitario = 0;
    double sconto = 0;              //percentuale
    double totale = 0;              //senza IVA
    double iva = 0;                 //aliquota percentuale
    QString natura;                 //obbligatoria se l'aliquota e' zero
    bool ritenuta = false;
};

struct Ritenuta {
    bool presente = false;
    QString tipo = "RT01";
    double aliquota = 20;
    QString causale = "A";
};

struct Cassa {
    bool presente = false;
    QString tipo = "TC22";
    double aliquota = 4;
    double aliquotaIva = 22;
    QString natura;
    bool ritenuta = false;
};

//Ordine, contratto, convenzione, ricezione o fattura collegata
struct Riferimento {
    enum Tipo { Ordine, Contratto, Convenzione, Ricezione, FatturaCollegata };
    Tipo tipo = Ordine;
    QString documento;
    QDate data;
    QString numItem, commessa, cup, cig;
};

struct Ddt {
    QString numero;
    QDate data;
};

struct Trasporto {
    bool presente = false;
    QString mezzo, causale, aspetto;
    int colli = 0;
    double pesoLordo = 0, pesoNetto = 0;
    QDate inizio;
};

struct Rata {
    QString modalita = "MP05";
    QDate scadenza;
    double importo = 0;
};

struct Pagamento {
    bool presente = true;
    QString condizioni;             //vuoto: a rate se sono piu' di una, altrimenti completo
    QList<Rata> rate;
    QString beneficiario, istituto, iban;
};

struct Allegato {
    QString percorso;               //file da cui leggere i dati
    QString nome, descrizione;
    QByteArray dati;
};

struct Documento {
    QString tipo = "TD01";
    QDate data;
    QString numero;
    QString causale;
    QString esigibilita = "I";      //"I" immediata, "D" differita, "S" scissione dei pagamenti
    bool bollo = false;
    double importoBollo = 2;
    Ritenuta ritenuta;
    Cassa cassa;
    QList<Riferimento> riferimenti;
    QList<Ddt> ddt;
    Trasporto trasporto;
};

struct Fattura {
    Trasmissione trasmissione;
    Cedente cedente;
    Cliente cliente;
    Documento documento;
    QList<Riga> righe;
    QMap<QString,QString> riferimentiNormativi;     //per natura
    Pagamento pagamento;
    QList<Allegato> allegati;
};

//-------------------------------------------------------------------------
// Importi
//-------------------------------------------------------------------------

struct Riepilogo {
    double aliquota = 0;
    QString natura;
    double imponibile = 0, imposta = 0;
};

struct Totali {
    QList<Riepilogo> riepilogo;
    double imponibile = 0, imposta = 0;
    double cassa = 0;               //contributo alla cassa previdenziale
    double ritenuta = 0;
    double documento = 0;           //imponibile piu' imposta
    double daPagare = 0;            //tolte la ritenuta e l'IVA in scissione dei pagamenti
};

double centesimi(double valore);
//Condizioni di pagamento effettive
QString condizioni(const Pagamento &pagamento);
Totali totali(const Fattura &fattura);

//-------------------------------------------------------------------------
// Controlli e file
//-------------------------------------------------------------------------

struct Esito {
    QStringList errori;             //il file verrebbe scartato
    QStringList avvisi;             //da controllare, il file si puo' creare comunque
    bool valida() const { return errori.isEmpty(); }
};

bool partitaIvaValida(const QString &partitaIva);          //undici cifre italiane
bool codiceFiscaleValido(const QString &codiceFiscale);    //sedici caratteri o undici cifre

Esito controlla(const Fattura &fattura);

//Testo ridotto ai caratteri ammessi dallo schema: una sola riga, senza spazi doppi
QString testoAmmesso(const QString &testo, int lunghezza, bool soloAscii = false);

//Progressivo di cinque caratteri, usato anche nel nome del file
QString progressivo(int numero);
QString nomeFile(const Trasmissione &trasmissione);

//Gli allegati devono avere gia' i dati
QByteArray xml(const Fattura &fattura);

//Dimensione massima del file accettata dal Sistema di Interscambio
const int DimensioneMassima = 5*1024*1024;

}

#endif // FATTURAPA_H
