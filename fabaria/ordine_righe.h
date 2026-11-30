#ifndef ORDINE_RIGHE_H
#define ORDINE_RIGHE_H

#include "schermata_documento.h"
#include "ui_ordine_righe.h"

//Ordini
class ordine_righe : public SchermataDocumento, public Ui::ordine_righe
{
    Q_OBJECT

public:
    explicit ordine_righe(QWidget *parent = 0, StatoDocumento stato = Inserimento);

protected:
    void aggiorna_elenco() override;
};

#endif // ORDINE_RIGHE_H
