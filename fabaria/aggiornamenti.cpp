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
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSet>
#include <memory>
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

/******************************************************************
 * Aggiornamento parziale (Windows e Mac): si confrontano i file
 * installati con l'elenco pubblicato e si scaricano soltanto quelli
 * cambiati. Se cambiano anche il server MariaDB o gli script di
 * installazione serve il programma di installazione completo.
 ******************************************************************/

//Una riga dell'elenco: "impronta dimensione categoria modo percorso".
//Categoria: p file del programma, si scarica; s server o installazione, serve
//l'installatore completo; l collegamento simbolico (Mac), deve soltanto esserci
struct Voce {
    QByteArray impronta;
    qint64 dimensione = 0;
    char categoria = 'p';
    QString modo;
    QString percorso;
};

//La cartella da cui partono i percorsi dell'elenco; vuota se il programma non sta
//dove lo mette l'installatore, e allora si usa l'installatore completo
QString radiceInstallazione()
{
#if defined(Q_OS_WIN)
    return QCoreApplication::applicationDirPath();
#elif defined(Q_OS_MACOS)
    return QCoreApplication::applicationDirPath() == "/Applications/FabariaGest.app/Contents/MacOS"
            ? QString("/") : QString();
#else
    return QString();
#endif
}

//Un percorso dell'elenco non deve uscire dalla cartella del programma
bool percorsoValido(const QString &percorso)
{
    if(percorso.isEmpty() || percorso.startsWith('/') || percorso.contains('\\') || percorso.contains(':'))
        return false;
    for(const QString &parte : percorso.split('/'))
        if(parte.isEmpty() || parte == "." || parte == "..")
            return false;
    return true;
}

//Vuoto se l'elenco non e' valido o non e' di questa versione
QList<Voce> leggiElenco(const QByteArray &testo, const QString &versione)
{
    QList<Voce> voci;
    const QList<QByteArray> righe = testo.split('\n');
    if(righe.isEmpty() || QString::fromUtf8(righe.first()).simplified().section(' ', 2, 2) != versione)
        return voci;
    for(int i = 1; i < righe.size(); ++i){
        QString riga = QString::fromUtf8(righe.at(i));
        if(riga.endsWith('\r'))
            riga.chop(1);
        if(riga.isEmpty())
            continue;
        Voce v;
        v.impronta = riga.section(' ', 0, 0).toLatin1().toLower();
        bool numero = false;
        v.dimensione = riga.section(' ', 1, 1).toLongLong(&numero);
        const QString categoria = riga.section(' ', 2, 2);
        v.modo = riga.section(' ', 3, 3);
        v.percorso = riga.section(' ', 4);
        if(v.impronta.size() != 64 || !numero || categoria.size() != 1 || !QString("psl").contains(categoria)
                || !percorsoValido(v.percorso))
            return QList<Voce>();
        v.categoria = categoria.at(0).toLatin1();
        voci << v;
    }
    return voci;
}

QByteArray improntaFile(const QString &percorso)
{
    QFile file(percorso);
    if(!file.open(QIODevice::ReadOnly))
        return QByteArray();
    QCryptographicHash calcolo(QCryptographicHash::Sha256);
    if(!calcolo.addData(&file))
        return QByteArray();
    return calcolo.result().toHex();
}

struct Piano {
    bool installatore = false;  //serve il programma di installazione completo
    bool annullato = false;
    QList<Voce> scaricare;
    QStringList togliere;       //file in piu' dentro le applicazioni del Mac
};

Piano confronta(const QList<Voce> &voci, const QString &radice, QWidget *finestra)
{
    Piano piano;
    QProgressDialog avanzamento(tr("Controllo dei file installati..."), tr("Annulla"), 0, voci.size(), finestra);
    avanzamento.setWindowTitle("FabariaGest");
    avanzamento.setWindowModality(Qt::ApplicationModal);
    avanzamento.setMinimumDuration(300);
    QSet<QString> previsti;
    const QDir cartella(radice);
    for(int i = 0; i < voci.size() && !piano.installatore; ++i){
        const Voce &v = voci.at(i);
        previsti << v.percorso;
        const QString locale = cartella.filePath(v.percorso);
        const QFileInfo info(locale);
        if(v.categoria == 'l')
            piano.installatore = !info.isSymLink();
        else{
            const bool uguale = info.isFile() && !info.isSymLink() && info.size() == v.dimensione
                    && improntaFile(locale) == v.impronta;
            if(!uguale){
                if(v.categoria == 'p')
                    piano.scaricare << v;
                else
                    piano.installatore = true;
            }
        }
        avanzamento.setValue(i+1);
        if(avanzamento.wasCanceled()){
            piano.annullato = true;
            return piano;
        }
    }
#if defined(Q_OS_MACOS)
    //Dentro un'applicazione firmata un file in piu' rende la firma non valida
    for(const QString &applicazione : {QString("Applications/FabariaGest.app"),
                                        QString("Applications/FabariaGest - Copie di sicurezza.app")}){
        QDirIterator file(cartella.filePath(applicazione), QDir::Files | QDir::Hidden | QDir::System,
                          QDirIterator::Subdirectories);
        while(file.hasNext()){
            const QString relativo = cartella.relativeFilePath(file.next());
            if(!previsti.contains(relativo) && percorsoValido(relativo))
                piano.togliere << relativo;
        }
    }
#endif
    return piano;
}

//Script che, a programma chiuso, sostituiscono i file con i permessi di amministratore.
//Leggono parametri.txt accanto a loro: cartella del programma, processo da attendere, versione
//nuova, versione installata, messaggio se si rinuncia, messaggio se non riesce
#if defined(Q_OS_WIN)
const char *const scriptAvvio = R"PS(# Aggiornamento di FabariaGest: chiede i permessi di amministratore,
# sostituisce i file cambiati e riapre il programma
$parametri = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'parametri.txt') -Encoding UTF8)
$programma = Join-Path $parametri[0] 'FabariaGest.exe'
$applica = Join-Path $PSScriptRoot 'applica.ps1'
$esito = 1
try {
    $processo = Start-Process powershell.exe -Verb RunAs -Wait -PassThru -WindowStyle Hidden `
        -ArgumentList "-NoProfile -ExecutionPolicy Bypass -File `"$applica`""
    $esito = $processo.ExitCode
}
catch { $esito = 2 }
if ($esito -ne 0) {
    Add-Type -AssemblyName PresentationFramework
    $testo = if ($esito -eq 2) { $parametri[4] } else { $parametri[5] }
    [System.Windows.MessageBox]::Show($testo, 'FabariaGest') | Out-Null
}
Start-Process -FilePath $programma
)PS";

const char *const scriptApplica = R"PS(# Sostituisce i file cambiati. Prima li copia tutti accanto agli originali,
# poi li scambia: se qualcosa non riesce il programma resta com'era
$ErrorActionPreference = 'Stop'
$parametri = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot 'parametri.txt') -Encoding UTF8)
$destinazione = $parametri[0]
$origine = Join-Path $PSScriptRoot 'file'
Start-Transcript -Path (Join-Path $PSScriptRoot 'aggiornamento.log') | Out-Null
$elenco = @()
try {
    $attesa = [int]$parametri[1]
    for ($i = 0; $i -lt 120 -and (Get-Process -Id $attesa -ErrorAction SilentlyContinue); $i++) {
        Start-Sleep -Milliseconds 500
    }
    foreach ($f in @(Get-ChildItem -LiteralPath $origine -Recurse -File)) {
        $elenco += @{ Nuovo = $f.FullName; Finale = (Join-Path $destinazione $f.FullName.Substring($origine.Length).TrimStart('\')) }
    }
    foreach ($v in $elenco) {
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $v.Finale) | Out-Null
        Copy-Item -LiteralPath $v.Nuovo -Destination "$($v.Finale).nuovo" -Force
    }
    foreach ($v in $elenco) {
        if (Test-Path -LiteralPath $v.Finale) {
            Move-Item -LiteralPath $v.Finale -Destination "$($v.Finale).vecchio" -Force
        }
        Move-Item -LiteralPath "$($v.Finale).nuovo" -Destination $v.Finale -Force
    }
    foreach ($v in $elenco) {
        Remove-Item -LiteralPath "$($v.Finale).vecchio" -Force -ErrorAction SilentlyContinue
    }
    # La versione che compare tra le applicazioni installate
    try {
        $chiave = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{7C1F5C55-9B0E-4E1B-9D5C-3F4B7B0F6A21}_is1'
        if (Test-Path -LiteralPath $chiave) {
            $voce = Get-ItemProperty -LiteralPath $chiave
            Set-ItemProperty -LiteralPath $chiave -Name DisplayVersion -Value $parametri[2]
            if ($voce.DisplayName) {
                Set-ItemProperty -LiteralPath $chiave -Name DisplayName -Value $voce.DisplayName.Replace($parametri[3], $parametri[2])
            }
        }
    }
    catch { Write-Host "Versione nel registro non aggiornata: $($_.Exception.Message)" }
    Stop-Transcript | Out-Null
    exit 0
}
catch {
    Write-Host "Errore: $($_.Exception.Message)"
    foreach ($v in $elenco) {
        if (Test-Path -LiteralPath "$($v.Finale).vecchio") {
            Move-Item -LiteralPath "$($v.Finale).vecchio" -Destination $v.Finale -Force -ErrorAction SilentlyContinue
        }
        Remove-Item -LiteralPath "$($v.Finale).nuovo" -Force -ErrorAction SilentlyContinue
    }
    Stop-Transcript | Out-Null
    exit 1
}
)PS";
#elif defined(Q_OS_MACOS)
const char *const scriptAvvio = R"SH(#!/bin/sh
# Aggiornamento di FabariaGest: aspetta la chiusura del programma, chiede la password
# di amministratore, sostituisce i file cambiati e riapre il programma
cartella=$(cd "$(dirname "$0")" && pwd)
attesa=$(sed -n 2p "$cartella/parametri.txt")
i=0
while kill -0 "$attesa" 2>/dev/null && [ $i -lt 240 ]; do
    sleep 0.5
    i=$((i+1))
done
if ! /usr/bin/osascript -e 'on run argv' \
        -e 'do shell script "/bin/sh " & quoted form of (item 1 of argv) with administrator privileges' \
        -e 'end run' "$cartella/applica.sh" >/dev/null 2>&1; then
    messaggio=$(sed -n 6p "$cartella/parametri.txt")
    /usr/bin/osascript -e 'on run argv' -e 'display alert "FabariaGest" message (item 1 of argv)' \
        -e 'end run' "$messaggio" >/dev/null 2>&1
fi
open "/Applications/FabariaGest.app"
)SH";

const char *const scriptApplica = R"SH(#!/bin/sh
# Sostituisce i file cambiati. Prima li copia tutti accanto agli originali, poi li
# scambia: se la copia non riesce il programma resta com'era
cartella=$(cd "$(dirname "$0")" && pwd)
exec >>"$cartella/aggiornamento.log" 2>&1
tab=$(printf '\t')
annulla() {
    while IFS="$tab" read -r modo percorso; do
        [ -n "$percorso" ] && rm -f "/$percorso.nuovo"
    done < "$cartella/elenco.txt"
}
while IFS="$tab" read -r modo percorso; do
    [ -n "$percorso" ] || continue
    if ! { mkdir -p "$(dirname "/$percorso")" && cp "$cartella/file/$percorso" "/$percorso.nuovo" \
            && chmod "$modo" "/$percorso.nuovo"; }; then
        echo "Copia non riuscita: /$percorso"
        annulla
        exit 1
    fi
done < "$cartella/elenco.txt"
while IFS="$tab" read -r modo percorso; do
    [ -n "$percorso" ] || continue
    mv -f "/$percorso.nuovo" "/$percorso" || exit 1
done < "$cartella/elenco.txt"
while IFS= read -r percorso; do
    [ -n "$percorso" ] && rm -f "/$percorso"
done < "$cartella/rimuovi.txt"
exit 0
)SH";
#endif

struct Scaricamento {
    Pubblicazione p;
    QByteArray attesaInstallatore;
    Piano piano;
    QString cartella;
    int indice = 0;
    QPointer<QWidget> genitore;
    QProgressDialog *avanzamento = nullptr;
};

//Se l'aggiornamento parziale non riesce si propone quello completo
void ripiega(const std::shared_ptr<Scaricamento> &s, const QString &motivo)
{
    if(s->avanzamento){
        s->avanzamento->hide();
        s->avanzamento->deleteLater();
        s->avanzamento = nullptr;
    }
    QDir(s->cartella).removeRecursively();
    if(QMessageBox::question(s->genitore, "FabariaGest",
                             tr("Non è stato possibile scaricare soltanto i file cambiati: %1\n\n"
                                "Scaricare il programma di installazione completo?").arg(motivo),
                             QMessageBox::Yes|QMessageBox::No, QMessageBox::Yes) == QMessageBox::Yes)
        installa(s->genitore, s->p, s->attesaInstallatore);
    else
        inCorso = false;
}

bool scrivi(const QString &percorso, const QByteArray &dati)
{
    QDir().mkpath(QFileInfo(percorso).absolutePath());
    QSaveFile file(percorso);
    return file.open(QIODevice::WriteOnly) && file.write(dati) == dati.size() && file.commit();
}

//Tutti i file sono scaricati: si lasciano gli script e si chiude il programma
void applica(const std::shared_ptr<Scaricamento> &s)
{
    s->avanzamento->hide();
    s->avanzamento->deleteLater();
    s->avanzamento = nullptr;

    const QString registro = QDir::toNativeSeparators(QDir(s->cartella).filePath("aggiornamento.log"));
    const QStringList parametri = {
        QDir::toNativeSeparators(radiceInstallazione()),
        QString::number(QCoreApplication::applicationPid()),
        s->p.versione,
        QString(FABARIA_VERSIONE),
        tr("Aggiornamento annullato: FabariaGest resta alla versione %1.").arg(FABARIA_VERSIONE),
        tr("Aggiornamento non riuscito: FabariaGest resta alla versione %1. Dettagli in %2")
                .arg(QString(FABARIA_VERSIONE), registro)};
    QString elenco, rimuovi;
    for(const Voce &v : s->piano.scaricare)
        elenco += v.modo+'\t'+v.percorso+'\n';
    for(const QString &percorso : s->piano.togliere)
        rimuovi += percorso+'\n';
    const QDir cartella(s->cartella);
    bool pronto = scrivi(cartella.filePath("parametri.txt"), parametri.join('\n').toUtf8()+'\n')
            && scrivi(cartella.filePath("elenco.txt"), elenco.toUtf8())
            && scrivi(cartella.filePath("rimuovi.txt"), rimuovi.toUtf8());
#if defined(Q_OS_WIN)
    pronto = pronto && scrivi(cartella.filePath("avvia.ps1"), scriptAvvio)
            && scrivi(cartella.filePath("applica.ps1"), scriptApplica);
    const QString programma = "powershell.exe";
    const QStringList argomenti = {"-NoProfile", "-ExecutionPolicy", "Bypass", "-WindowStyle", "Hidden", "-File",
                                   QDir::toNativeSeparators(cartella.filePath("avvia.ps1"))};
#elif defined(Q_OS_MACOS)
    pronto = pronto && scrivi(cartella.filePath("avvia.sh"), scriptAvvio)
            && scrivi(cartella.filePath("applica.sh"), scriptApplica);
    const QString programma = "/bin/sh";
    const QStringList argomenti = {cartella.filePath("avvia.sh")};
#else
    //Su Linux aggiorna il gestore dei pacchetti
    pronto = false;
    const QString programma;
    const QStringList argomenti;
#endif
    if(!pronto){
        ripiega(s, tr("i file non si possono preparare in %1").arg(s->cartella));
        return;
    }
    inCorso = false;
    avvisa(s->genitore, tr("I file della versione %1 sono pronti. Il programma si chiude per installarli e si "
                           "riapre da solo: il sistema chiederà i permessi di amministratore.").arg(s->p.versione));
    if(QProcess::startDetached(programma, argomenti))
        qApp->quit();
    else
        ripiega(s, tr("l'installazione dei file non si avvia"));
}

void prossimo(const std::shared_ptr<Scaricamento> &s)
{
    if(s->indice >= s->piano.scaricare.size()){
        applica(s);
        return;
    }
    const Voce v = s->piano.scaricare.at(s->indice);
    QNetworkReply *scarico = chiedi(QUrl(QString("https://%1.github.io/%2/aggiornamenti/%3/file/%4")
                                         .arg(QString(FABARIA_REPOSITORY).section('/', 0, 0).toLower(),
                                              QString(FABARIA_REPOSITORY).section('/', 1),
                                              finaleElenco().mid(1).section("-aggiornamento", 0, 0),
                                              QString::fromLatin1(v.impronta))));
    QObject::connect(s->avanzamento, &QProgressDialog::canceled, scarico, &QNetworkReply::abort);
    QObject::connect(scarico, &QNetworkReply::finished, scarico, [scarico, s, v](){
        scarico->deleteLater();
        if(s->avanzamento->wasCanceled()){
            s->avanzamento->hide();
            s->avanzamento->deleteLater();
            QDir(s->cartella).removeRecursively();
            inCorso = false;
            return;
        }
        if(scarico->error() != QNetworkReply::NoError){
            ripiega(s, scarico->errorString());
            return;
        }
        //Ogni file e' compresso; dopo deve essere identico a quello dell'elenco
        const QByteArray dati = qUncompress(scarico->readAll());
        if(QCryptographicHash::hash(dati, QCryptographicHash::Sha256).toHex() != v.impronta){
            ripiega(s, tr("il file %1 scaricato non corrisponde a quello pubblicato").arg(v.percorso));
            return;
        }
        if(!scrivi(QDir(s->cartella).filePath("file/"+v.percorso), dati)){
            ripiega(s, tr("il file %1 non si può salvare").arg(v.percorso));
            return;
        }
        s->indice++;
        s->avanzamento->setValue(s->indice);
        prossimo(s);
    });
}

//Prova l'aggiornamento parziale; se non si puo', quello completo
void parziale(QWidget *finestra, const Pubblicazione &p, const QByteArray &attesaElenco,
              const QByteArray &attesaInstallatore)
{
    QNetworkReply *risposta = chiedi(p.elenco);
    const QPointer<QWidget> genitore(finestra);
    QObject::connect(risposta, &QNetworkReply::finished, risposta, [risposta, genitore, p, attesaElenco,
                                                                     attesaInstallatore](){
        risposta->deleteLater();
        const QByteArray testo = risposta->readAll();
        const QList<Voce> voci = risposta->error() == QNetworkReply::NoError
                && QCryptographicHash::hash(testo, QCryptographicHash::Sha256).toHex() == attesaElenco
                ? leggiElenco(testo, p.versione) : QList<Voce>();
        if(voci.isEmpty()){
            installa(genitore, p, attesaInstallatore);
            return;
        }
        const Piano piano = confronta(voci, radiceInstallazione(), genitore);
        if(piano.annullato){
            inCorso = false;
            return;
        }
        if(piano.installatore || piano.scaricare.isEmpty()){
            avvisa(genitore, tr("Questa versione cambia anche il database o l'installazione: si scarica il "
                                "programma di installazione completo."));
            installa(genitore, p, attesaInstallatore);
            return;
        }

        auto s = std::make_shared<Scaricamento>();
        s->p = p;
        s->attesaInstallatore = attesaInstallatore;
        s->piano = piano;
        s->genitore = genitore;
        s->cartella = QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
                .filePath("fabariagest-aggiornamento-"+p.versione);
        QDir(s->cartella).removeRecursively();
        qint64 totale = 0;
        for(const Voce &v : piano.scaricare)
            totale += v.dimensione;
        s->avanzamento = new QProgressDialog(tr("Scaricamento dei file cambiati: %1 file, %2 MB...")
                                             .arg(piano.scaricare.size())
                                             .arg(qMax<qint64>(1, totale/(1024*1024))),
                                             tr("Annulla"), 0, piano.scaricare.size(), genitore);
        s->avanzamento->setWindowTitle("FabariaGest");
        s->avanzamento->setWindowModality(Qt::ApplicationModal);
        s->avanzamento->setMinimumDuration(0);
        s->avanzamento->setAutoClose(false);
        s->avanzamento->setAutoReset(false);
        s->avanzamento->setValue(0);
        prossimo(s);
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
        const QByteArray somme = elenco->readAll();
        const QByteArray attesa = impronta(somme, p.nome);
        if(elenco->error() != QNetworkReply::NoError || attesa.isEmpty()){
            inCorso = false;
            avvisa(genitore, tr("Non si può controllare l'integrità del file: aggiornamento annullato."),
                   QMessageBox::Warning);
            return;
        }
        //Se la versione pubblica l'elenco dei file si scaricano soltanto quelli cambiati
        const QByteArray attesaElenco = p.nomeElenco.isEmpty() ? QByteArray() : impronta(somme, p.nomeElenco);
        if(!attesaElenco.isEmpty() && !p.elenco.isEmpty() && !radiceInstallazione().isEmpty())
            parziale(genitore, p, attesaElenco, attesa);
        else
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
        else if(!finaleElenco().isEmpty() && nome.endsWith(finaleElenco())){
            p.nomeElenco = nome;
            p.elenco = indirizzo;
        }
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

QString finaleElenco()
{
#if defined(Q_OS_WIN)
    return "-windows-x64-aggiornamento.txt";
#elif defined(Q_OS_MACOS)
    return "-macos-"+QSysInfo::buildCpuArchitecture()+"-aggiornamento.txt";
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
