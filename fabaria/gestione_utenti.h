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
****************************************************************************/
#ifndef GESTIONE_UTENTI_H
#define GESTIONE_UTENTI_H

#include <QCoreApplication>
#include <QDialog>

class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

/**********************************************************
 * Utenti del programma: se non ce ne sono si crea il primo
 * amministratore, altrimenti l'amministratore aggiunge,
 * modifica ed elimina gli utenti e i loro permessi.
 * *********************************************************/
class GestioneUtenti : public QDialog
{
    Q_DECLARE_TR_FUNCTIONS(GestioneUtenti)

public:
    explicit GestioneUtenti(QWidget *parent = nullptr);

private:
    void prepara_attivazione();
    void prepara_elenco();
    void leggi();
    //La scheda a destra dell'utente scelto
    void mostra_scelto();
    //L'utente scelto nell'elenco; vuoto il nome se non c'e'
    QString scelto() const;
    void modifica(const QString &nome);
    void elimina_scelto();
    //Disattiva o riattiva l'utente scelto
    void cambia_stato();
    //Il registro degli accessi, di tutti o dell'utente indicato
    void mostra_accessi(const QString &nome);
    void blocca_condiviso(bool blocca);
    void disattiva();

    QListWidget *lista = nullptr;
    QTableWidget *riassunto = nullptr;
    QLabel *iniziale = nullptr, *nome_scelto = nullptr, *dettaglio = nullptr, *ruolo_scelto = nullptr;
    QLabel *totale = nullptr, *amministratori = nullptr, *operatori = nullptr, *consultazione = nullptr;
    QPushButton *cambia = nullptr, *togli = nullptr, *stato = nullptr, *accessi = nullptr;
};

#endif // GESTIONE_UTENTI_H
