/****************************************************************************
** FabariaGest
** Aggiornamenti del programma dalle pubblicazioni su GitHub. Su Windows e Mac
** si scarica il programma di installazione, se ne controlla l'integrita' e lo
** si avvia; su Linux gli aggiornamenti arrivano dal gestore dei pacchetti.
****************************************************************************/
#ifndef AGGIORNAMENTI_H
#define AGGIORNAMENTI_H

#include <QByteArray>
#include <QCoreApplication>
#include <QString>
#include <QUrl>

class QWidget;

namespace Aggiornamenti {

struct Pubblicazione {
    QString versione;           //senza la "v" iniziale; vuota se la risposta non e' valida
    QUrl pagina;
    QString nome;               //programma di installazione per questo computer
    QUrl installatore;
    QUrl somme;                 //elenco SHA256SUMS
};

//Legge la risposta di GitHub; "finale" e' la parte finale del nome del file da installare
Pubblicazione leggi(const QByteArray &risposta, const QString &finale);
bool piuRecente(const QString &pubblicata, const QString &installata);
//Impronta del file nell'elenco SHA256SUMS, vuota se non c'e'
QByteArray impronta(const QByteArray &elenco, const QString &nome);
//Parte finale del nome del programma di installazione per questo computer, vuota su Linux
QString finaleInstallatore();

//Cerca una versione nuova. Se richiesto dall'utente si risponde sempre;
//altrimenti si disturba soltanto quando c'e' qualcosa da installare
void controlla(QWidget *finestra, bool richiesto);

}

#endif // AGGIORNAMENTI_H
