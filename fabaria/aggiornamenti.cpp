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
#include "aggiornamenti.h"
#include "versione.h"

#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QProgressDialog>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSysInfo>
#include <QVersionNumber>

namespace Aggiornamenti {

namespace {

QString tr(const char *testo)
{
    return QCoreApplication::translate("Aggiornamenti", testo);
}

//Vale una richiesta alla volta
bool inCorso = false;

QNetworkAccessManager *rete()
{
    static QNetworkAccessManager *gestore = new QNetworkAccessManager(qApp);
    return gestore;
}

QNetworkReply *chiedi(const QUrl &indirizzo)
{
    QNetworkRequest richiesta(indirizzo);
    richiesta.setHeader(QNetworkRequest::UserAgentHeader, "FabariaGest");
    //I file delle pubblicazioni stanno su un altro indirizzo
    richiesta.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    return rete()->get(richiesta);
}

void avvisa(QWidget *finestra, const QString &testo, QMessageBox::Icon icona = QMessageBox::Information)
{
    QMessageBox box(icona, "FabariaGest", testo, QMessageBox::Ok, finestra);
    box.exec();
}

void installa(QWidget *finestra, const Pubblicazione &p, const QByteArray &attesa)
{
    const QString cartella = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString percorso = QDir(cartella).filePath(p.nome);
    QSaveFile *file = new QSaveFile(percorso);
    if(!file->open(QIODevice::WriteOnly)){
        avvisa(finestra, tr("Il file %1 non si può scrivere: %2").arg(percorso, file->errorString()),
               QMessageBox::Warning);
        delete file;
        inCorso = false;
        return;
    }

    QNetworkReply *scarico = chiedi(p.installatore);
    file->setParent(scarico);
    QProgressDialog *avanzamento = new QProgressDialog(tr("Scaricamento della versione %1...").arg(p.versione),
                                                       tr("Annulla"), 0, 1000, finestra);
    avanzamento->setWindowTitle("FabariaGest");
    avanzamento->setWindowModality(Qt::ApplicationModal);
    avanzamento->setMinimumDuration(0);
    avanzamento->setAutoClose(false);
    avanzamento->setAutoReset(false);
    avanzamento->setValue(0);

    QCryptographicHash *calcolo = new QCryptographicHash(QCryptographicHash::Sha256);
    QObject::connect(avanzamento, &QProgressDialog::canceled, scarico, &QNetworkReply::abort);
    QObject::connect(scarico, &QNetworkReply::downloadProgress, avanzamento, [avanzamento](qint64 fatti, qint64 tutti){
        if(tutti > 0)
            avanzamento->setValue(int(fatti*1000/tutti));
    });
    QObject::connect(scarico, &QNetworkReply::readyRead, scarico, [scarico, file, calcolo](){
        const QByteArray dati = scarico->readAll();
        calcolo->addData(dati);
        file->write(dati);
    });
    const QPointer<QWidget> genitore(finestra);
    QObject::connect(scarico, &QNetworkReply::finished, scarico,
                     [scarico, file, calcolo, avanzamento, genitore, percorso, attesa](){
        const QByteArray resto = scarico->readAll();
        calcolo->addData(resto);
        file->write(resto);
        const QByteArray ottenuta = calcolo->result().toHex();
        delete calcolo;
        const bool annullato = avanzamento->wasCanceled();
        avanzamento->hide();
        avanzamento->deleteLater();
        scarico->deleteLater();
        inCorso = false;

        if(annullato)
            return;
        if(scarico->error() != QNetworkReply::NoError){
            avvisa(genitore, tr("Scaricamento non riuscito: %1").arg(scarico->errorString()), QMessageBox::Warning);
            return;
        }
        //Un file diverso da quello pubblicato non si esegue
        if(ottenuta != attesa){
            avvisa(genitore, tr("Il file scaricato è danneggiato o non è quello pubblicato: non viene installato."),
                   QMessageBox::Warning);
            return;
        }
        if(!file->commit()){
            avvisa(genitore, tr("Il file scaricato non si può salvare: %1").arg(file->errorString()),
                   QMessageBox::Warning);
            return;
        }
        avvisa(genitore, tr("Il programma si chiude per installare l'aggiornamento."));
        //Il sistema chiede i permessi di amministratore se servono
        if(QDesktopServices::openUrl(QUrl::fromLocalFile(percorso)))
            qApp->quit();
        else
            avvisa(genitore, tr("Avviare a mano il file %1").arg(percorso), QMessageBox::Warning);
    });
}

void proponi(QWidget *finestra, const Pubblicazione &p)
{
    const QString nuova = tr("È disponibile la versione %1 di FabariaGest (installata: %2).")
            .arg(p.versione, FABARIA_VERSIONE);
    if(finaleInstallatore().isEmpty()){
        avvisa(finestra, nuova+"\n\n"+tr("Si installa con il gestore dei pacchetti del sistema, come gli altri "
                                          "programmi."));
        inCorso = false;
        return;
    }
    if(p.installatore.isEmpty() || p.somme.isEmpty()){
        avvisa(finestra, nuova+"\n\n"+tr("Per questo computer si scarica dalla pagina: %1").arg(p.pagina.toString()));
        inCorso = false;
        return;
    }
    if(QMessageBox::question(finestra, "FabariaGest", nuova+"\n\n"+tr("Scaricarla e installarla adesso?"),
                             QMessageBox::Yes|QMessageBox::No, QMessageBox::Yes) != QMessageBox::Yes){
        inCorso = false;
        return;
    }
    QNetworkReply *elenco = chiedi(p.somme);
    const QPointer<QWidget> genitore(finestra);
    QObject::connect(elenco, &QNetworkReply::finished, elenco, [elenco, genitore, p](){
        elenco->deleteLater();
        const QByteArray attesa = impronta(elenco->readAll(), p.nome);
        if(elenco->error() != QNetworkReply::NoError || attesa.isEmpty()){
            inCorso = false;
            avvisa(genitore, tr("Non si può controllare l'integrità del file: aggiornamento annullato."),
                   QMessageBox::Warning);
            return;
        }
        installa(genitore, p, attesa);
    });
}

//Soltanto indirizzi cifrati
QUrl sicuro(const QJsonValue &valore)
{
    const QUrl indirizzo(valore.toString());
    return indirizzo.scheme() == "https" ? indirizzo : QUrl();
}

}

Pubblicazione leggi(const QByteArray &risposta, const QString &finale)
{
    Pubblicazione p;
    const QJsonObject o = QJsonDocument::fromJson(risposta).object();
    QString versione = o.value("tag_name").toString();
    if(versione.startsWith('v'))
        versione.remove(0, 1);
    if(!QRegularExpression("^[0-9]+(\\.[0-9]+)+$").match(versione).hasMatch())
        return p;
    p.versione = versione;
    p.pagina = sicuro(o.value("html_url"));
    for(const QJsonValue &v : o.value("assets").toArray()){
        const QJsonObject file = v.toObject();
        const QString nome = file.value("name").toString();
        const QUrl indirizzo = sicuro(file.value("browser_download_url"));
        if(nome == "SHA256SUMS")
            p.somme = indirizzo;
        //Il nome diventa un file sul computer: niente percorsi
        else if(!finale.isEmpty() && nome.endsWith(finale) && !nome.contains('/') && !nome.contains('\\')){
            p.nome = nome;
            p.installatore = indirizzo;
        }
    }
    return p;
}

bool piuRecente(const QString &pubblicata, const QString &installata)
{
    //"3.0" e "3.0.0" sono la stessa versione
    return QVersionNumber::compare(QVersionNumber::fromString(pubblicata).normalized(),
                                   QVersionNumber::fromString(installata).normalized()) > 0;
}

QByteArray impronta(const QByteArray &elenco, const QString &nome)
{
    for(const QByteArray &riga : elenco.split('\n')){
        const QList<QByteArray> parti = riga.simplified().split(' ');
        if(parti.size() != 2 || parti.at(0).size() != 64)
            continue;
        QByteArray file = parti.at(1);
        if(file.startsWith('*'))
            file.remove(0, 1);
        if(QString::fromUtf8(file) == nome)
            return parti.at(0).toLower();
    }
    return QByteArray();
}

QString finaleInstallatore()
{
#if defined(Q_OS_WIN)
    return "-windows-x64.exe";
#elif defined(Q_OS_MACOS)
    return "-macos-"+QSysInfo::buildCpuArchitecture()+".pkg";
#else
    return QString();
#endif
}

void controlla(QWidget *finestra, bool richiesto)
{
    if(inCorso){
        if(richiesto)
            avvisa(finestra, tr("Il controllo degli aggiornamenti è già in corso."));
        return;
    }
    inCorso = true;
    QNetworkReply *risposta = chiedi(QUrl(QString("https://api.github.com/repos/%1/releases/latest")
                                          .arg(FABARIA_REPOSITORY)));
    const QPointer<QWidget> genitore(finestra);
    QObject::connect(risposta, &QNetworkReply::finished, risposta, [risposta, genitore, richiesto](){
        risposta->deleteLater();
        const int stato = risposta->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const Pubblicazione p = leggi(risposta->readAll(), finaleInstallatore());
        if(risposta->error() == QNetworkReply::NoError && !p.versione.isEmpty()
                && piuRecente(p.versione, FABARIA_VERSIONE)){
            proponi(genitore, p);
            return;
        }
        inCorso = false;
        if(!richiesto)
            return;
        //404: non e' ancora stata pubblicata alcuna versione
        if(stato == 404 || (risposta->error() == QNetworkReply::NoError && !p.versione.isEmpty()))
            avvisa(genitore, tr("Stai usando la versione più recente (%1).").arg(FABARIA_VERSIONE));
        else
            avvisa(genitore, tr("Non è stato possibile controllare gli aggiornamenti: %1")
                   .arg(risposta->errorString()), QMessageBox::Warning);
    });
}

}
