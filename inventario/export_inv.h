#ifndef EXPORT_INV_H
#define EXPORT_INV_H

class QPrinter;

//Stampa dell'inventario, sul modello fabaria/stampa/inventario.html
namespace export_inv {

//Su carta, anteprima o PDF, secondo come e' impostata la stampante
void stampa_inventario(QPrinter *printer);

}

#endif // EXPORT_INV_H
