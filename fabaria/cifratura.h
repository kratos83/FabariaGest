/****************************************************************************
**
** Copyright (C) 2011-2026 Angelo e Calogero Scarna
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**
** This file is part of the project FabariaGest
**
** LGPLv3 License
**
****************************************************************************/
#ifndef CIFRATURA_H
#define CIFRATURA_H

#include <QByteArray>
#include <QString>
#include <functional>

class QIODevice;

//Copie di sicurezza cifrate con una password: AES-256-GCM a blocchi, con la chiave ricavata
//dalla password (PBKDF2). Una copia alterata o troncata non viene accettata.
//Senza la password il contenuto non si puo' recuperare in alcun modo
namespace Cifratura {

//Se il file e' una copia cifrata
bool cifrato(const QString &file);

//Cifra man mano che i dati arrivano, senza che passino in chiaro dal disco
class Scrittore
{
public:
    Scrittore(QIODevice *uscita, const QString &password);
    ~Scrittore();
    bool scrivi(const QByteArray &dati);
    //Da chiamare alla fine: senza, la copia risulta troncata
    bool chiudi();

private:
    bool blocco(const QByteArray &dati, bool ultimo);
    QIODevice *uscita;
    QByteArray chiave;
    QByteArray attesa;
    quint64 numero;
    bool valido;
    Q_DISABLE_COPY(Scrittore)
};

enum Esito { Riuscito, PasswordErrata, Danneggiato, Interrotto };

//Legge una copia cifrata e passa il contenuto, un blocco alla volta, a "destinazione",
//che restituisce false per interrompere
Esito decifra(const QString &file, const QString &password,
              const std::function<bool(const QByteArray&)> &destinazione);

}

#endif // CIFRATURA_H
