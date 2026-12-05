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
#ifndef ACCESSO_H
#define ACCESSO_H

#include <QList>
#include <QString>
#include <QStringList>

class QLineEdit;
class QSqlDatabase;
class QWidget;
class SettingsManager;

/**********************************************************
 * Utenti del programma, ruoli e permessi.
 * Ogni utente e' anche un utente del database, per cui i
 * limiti di lettura e scrittura li fa rispettare il server.
 * Se nel database non ci sono utenti tutto e' consentito.
 * *********************************************************/
namespace Accesso {

enum Ruolo { Amministratore, Operatore, Consultazione };

struct Utente {
    QString nome;
    QString descrizione;
    Ruolo ruolo = Operatore;
    QStringList permessi;
    bool attivo = true;
};

//Una parte del programma e le azioni che vi si possono assegnare
struct Sezione {
    QString codice;
    QString nome;
    QStringList azioni;     //fra "vedi", "modifica", "elimina", "stampa" ed "esporta"
};

//I permessi di un utente sono voci "azione.sezione". Ci sono poi "scrivere" e
//"amministrare", che dipendono solo dal ruolo
QList<Sezione> sezioni();
QStringList azioni();
QString nomeAzione(const QString &azione);
//true per le funzioni che modificano i dati anche se si assegnano con il solo "vede":
//chi consulta non le puo' avere
bool scrive(const QString &sezione);
//La sezione dei dati di una tabella
QString sezioneTabella(const QString &tabella);
QStringList predefiniti(Ruolo ruolo);
QString codiceRuolo(Ruolo ruolo);
Ruolo ruoloDaCodice(const QString &codice);
QString nomeRuolo(Ruolo ruolo);

//true se si e' entrati con un utente
bool attivo();
Utente corrente();
bool amministratore();
bool puo(const QString &permesso);
//Come puo(), ma avvisa quando non e' consentito
bool consenti(QWidget *finestra, const QString &permesso);

//Campo per una password, con il comando per vederla
QLineEdit *campoPassword(QWidget *parent);

//Disabilita nelle schermate i comandi che l'utente non puo' usare. Da chiamare una volta
void proteggiSchermate();

//All'avvio: true se il database richiede l'accesso con utente e password
bool richiesto(const QSqlDatabase &db);
//Chiede utente e password e apre il collegamento "db", gia' impostato con server e nome.
//false se si rinuncia: il programma si deve chiudere
bool accedi(QSqlDatabase db, SettingsManager *impostazioni);

//Registro degli accessi. "registraAccesso" va chiamata a database aggiornato: scrive
//l'ingresso e i tentativi falliti rimasti in attesa; l'uscita si registra da sola alla
//chiusura, e va chiamata a mano solo prima di un exit()
void registraAccesso(SettingsManager *impostazioni);
void registraUscita();

//Il nome con cui l'utente e' registrato nel database
QString utenteDatabase(const QString &nome);
bool nomeValido(const QString &nome);
//Gli utenti del database in uso
QList<Utente> elenco();
//I comandi che creano o modificano un utente. "password" vuota: resta quella che ha.
//I diritti sul database seguono i permessi assegnati
//"password_robusta": usa il metodo ed25519 se il server lo offre
QStringList comandiUtente(const QSqlDatabase &db, const Utente &utente, const QString &password,
                          bool password_robusta = true);
//Crea o modifica l'utente; se il metodo robusto qui non funziona usa quello predefinito
bool salva(const QSqlDatabase &db, const Utente &utente, const QString &password, QString *errore);
bool esegui(const QSqlDatabase &db, const QStringList &comandi, QString *errore);
bool elimina(const QSqlDatabase &db, const QString &nome, QString *errore);
//Dopo un aggiornamento della struttura: i permessi valgono anche per le tabelle nuove
void riassegna();
//All'accesso di un amministratore: riassegna i diritti dati con regole di una versione precedente
void allineaDiritti();

}

#endif // ACCESSO_H
