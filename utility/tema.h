#ifndef TEMA_H
#define TEMA_H

#include <QStringList>

class QWidget;

/**********************************************************
 * Aspetto del programma: due temi piatti, chiaro e scuro.
 * I colori stanno in tema.cpp, le forme in tema/tema.qss,
 * le icone nelle cartelle icone/chiaro e icone/scuro.
 * *********************************************************/
namespace Tema {

QStringList nomi();

//Nome di un tema esistente; quelli sconosciuti diventano il tema chiaro
QString normalizza(const QString &nome);

//Applica il tema a tutto il programma e lo ricorda per l'avvio successivo
void applica(const QString &nome);

//Tema usato l'ultima volta (serve prima di collegarsi al database)
QString salvato();

//Evidenzia in rosso un campo da correggere, o toglie l'evidenza
void segnalaCampo(QWidget *campo, bool errore = true);

}

#endif // TEMA_H
