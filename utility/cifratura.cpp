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
#include "cifratura.h"

#include <QFile>
#include <QtEndian>

#include <openssl/evp.h>
#include <openssl/rand.h>

namespace {

//Il file: intestazione, sale, giri, poi i blocchi. Ogni blocco: se e' l'ultimo (1 byte),
//lunghezza (4 byte), dati cifrati, sigillo (16 byte)
const char intestazione[] = "FGCOPIA1";
const int lunghezza_intestazione = 8;
const int lunghezza_sale = 16;
const int lunghezza_chiave = 32;
const int lunghezza_sigillo = 16;
const int lunghezza_blocco = 64*1024;
const quint32 giri_chiave = 600000;

QByteArray ricava_chiave(const QString &password, const QByteArray &sale, quint32 giri)
{
    const QByteArray testo = password.toUtf8();
    QByteArray chiave(lunghezza_chiave, 0);
    if(PKCS5_PBKDF2_HMAC(testo.constData(), testo.size(),
                         reinterpret_cast<const unsigned char*>(sale.constData()), sale.size(),
                         int(giri), EVP_sha256(), chiave.size(),
                         reinterpret_cast<unsigned char*>(chiave.data())) != 1)
        return QByteArray();
    return chiave;
}

//Il numero del blocco rende unico il valore usato con la chiave, e impedisce di riordinarli
QByteArray valore_unico(quint64 numero)
{
    QByteArray valore(12, 0);
    qToBigEndian<quint64>(numero, reinterpret_cast<uchar*>(valore.data())+4);
    return valore;
}

//Cifra o decifra un blocco; "ultimo" e' protetto dal sigillo insieme ai dati
bool elabora(bool cifra, const QByteArray &chiave, quint64 numero, char ultimo,
             const QByteArray &ingresso, QByteArray *uscita, QByteArray *sigillo)
{
    EVP_CIPHER_CTX *contesto = EVP_CIPHER_CTX_new();
    if(!contesto)
        return false;
    const QByteArray valore = valore_unico(numero);
    uscita->resize(ingresso.size());
    unsigned char *scritto = reinterpret_cast<unsigned char*>(uscita->data());
    int lunghezza = 0, resto = 0;
    bool riuscito = EVP_CipherInit_ex(contesto, EVP_aes_256_gcm(), nullptr,
                                      reinterpret_cast<const unsigned char*>(chiave.constData()),
                                      reinterpret_cast<const unsigned char*>(valore.constData()),
                                      cifra ? 1 : 0) == 1
            && EVP_CipherUpdate(contesto, nullptr, &lunghezza,
                                reinterpret_cast<const unsigned char*>(&ultimo), 1) == 1;
    lunghezza = 0;
    if(riuscito && !ingresso.isEmpty())
        riuscito = EVP_CipherUpdate(contesto, scritto, &lunghezza,
                                    reinterpret_cast<const unsigned char*>(ingresso.constData()),
                                    ingresso.size()) == 1;
    if(riuscito && !cifra)
        riuscito = EVP_CIPHER_CTX_ctrl(contesto, EVP_CTRL_GCM_SET_TAG, sigillo->size(), sigillo->data()) == 1;
    unsigned char coda[16];
    if(riuscito)
        riuscito = EVP_CipherFinal_ex(contesto, coda, &resto) == 1;
    if(riuscito && cifra){
        sigillo->resize(lunghezza_sigillo);
        riuscito = EVP_CIPHER_CTX_ctrl(contesto, EVP_CTRL_GCM_GET_TAG, sigillo->size(), sigillo->data()) == 1;
    }
    EVP_CIPHER_CTX_free(contesto);
    return riuscito;
}

}

bool Cifratura::cifrato(const QString &file)
{
    QFile letto(file);
    return letto.open(QIODevice::ReadOnly)
            && letto.read(lunghezza_intestazione) == QByteArray(intestazione, lunghezza_intestazione);
}

Cifratura::Scrittore::Scrittore(QIODevice *uscita, const QString &password)
    : uscita(uscita), numero(0), valido(false)
{
    QByteArray sale(lunghezza_sale, 0);
    if(RAND_bytes(reinterpret_cast<unsigned char*>(sale.data()), sale.size()) != 1)
        return;
    chiave = ricava_chiave(password, sale, giri_chiave);
    QByteArray giri(4, 0);
    qToBigEndian<quint32>(giri_chiave, reinterpret_cast<uchar*>(giri.data()));
    const QByteArray testa = QByteArray(intestazione, lunghezza_intestazione)+sale+giri;
    valido = !chiave.isEmpty() && uscita->write(testa) == testa.size();
}

Cifratura::Scrittore::~Scrittore()
{
    chiave.fill(0);
    attesa.fill(0);
}

bool Cifratura::Scrittore::blocco(const QByteArray &dati, bool ultimo)
{
    const char segno = ultimo ? 1 : 0;
    QByteArray cifrati, sigillo;
    if(!elabora(true, chiave, numero++, segno, dati, &cifrati, &sigillo))
        return false;
    QByteArray lunghezza(4, 0);
    qToBigEndian<quint32>(quint32(cifrati.size()), reinterpret_cast<uchar*>(lunghezza.data()));
    const QByteArray tutto = QByteArray(1, segno)+lunghezza+cifrati+sigillo;
    return uscita->write(tutto) == tutto.size();
}

bool Cifratura::Scrittore::scrivi(const QByteArray &dati)
{
    attesa += dati;
    int usati = 0;
    while(valido && attesa.size()-usati >= lunghezza_blocco){
        valido = blocco(attesa.mid(usati, lunghezza_blocco), false);
        usati += lunghezza_blocco;
    }
    attesa.remove(0, usati);
    return valido;
}

bool Cifratura::Scrittore::chiudi()
{
    if(valido)
        valido = blocco(attesa, true);
    attesa.clear();
    const bool riuscito = valido;
    valido = false;
    return riuscito;
}

Cifratura::Esito Cifratura::decifra(const QString &file, const QString &password,
                                    const std::function<bool(const QByteArray&)> &destinazione)
{
    QFile letto(file);
    if(!letto.open(QIODevice::ReadOnly)
            || letto.read(lunghezza_intestazione) != QByteArray(intestazione, lunghezza_intestazione))
        return Danneggiato;
    const QByteArray sale = letto.read(lunghezza_sale);
    const QByteArray giri = letto.read(4);
    if(sale.size() != lunghezza_sale || giri.size() != 4)
        return Danneggiato;
    const quint32 quanti = qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(giri.constData()));
    if(quanti == 0 || quanti > 10*giri_chiave)
        return Danneggiato;
    const QByteArray chiave = ricava_chiave(password, sale, quanti);
    if(chiave.isEmpty())
        return Danneggiato;

    for(quint64 numero = 0; ; ++numero){
        const QByteArray testa = letto.read(5);
        if(testa.size() != 5)
            return Danneggiato;
        const char segno = testa.at(0);
        const quint32 lunghezza = qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(testa.constData())+1);
        if((segno != 0 && segno != 1) || lunghezza > quint32(lunghezza_blocco))
            return Danneggiato;
        const QByteArray cifrati = letto.read(lunghezza);
        QByteArray sigillo = letto.read(lunghezza_sigillo);
        if(cifrati.size() != int(lunghezza) || sigillo.size() != lunghezza_sigillo)
            return Danneggiato;
        QByteArray chiari;
        //Se fallisce gia' il primo blocco, quasi sempre la password non e' quella giusta
        if(!elabora(false, chiave, numero, segno, cifrati, &chiari, &sigillo))
            return numero == 0 ? PasswordErrata : Danneggiato;
        if(!chiari.isEmpty() && !destinazione(chiari))
            return Interrotto;
        if(segno == 1)
            return letto.atEnd() ? Riuscito : Danneggiato;
    }
}
