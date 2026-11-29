#include "update.h"
#include <QStandardPaths>
#include "ui_update.h"
#include <QtNetwork/QNetworkRequest>
#include <QDir>
#include <QStringList>

update::update(QWidget *parent) :
    QDialog(parent)
{
}

update::update(QWidget *wig, QString url, QString agg):
    QDialog(wig), downloadedCount(0), totalCount(0), sizepause(0)
{
    setupUi(this);
    setWindowTitle(tr("Gestore aggiornamento"));
    manager = new QNetworkAccessManager(this);
    connect(down_agg,SIGNAL(clicked()),this,SLOT(download()));
    connect(dw_ps,SIGNAL(clicked()),this,SLOT(pause()));
    connect(inst_agg,SIGNAL(clicked()),this,SLOT(install_package()));
    url_up = url;
    txts = agg;
    dw_ps->setEnabled(false);
}

//File scaricato, in una cartella privata dell'utente
static QString percorsoScaricato(const QString &pacchetto)
{
    const QString cartella = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(cartella);
    return cartella+"/"+QFileInfo(QUrl(pacchetto).path()).fileName();
}

void update::download(){

    dw_ps->setEnabled(true);
    inst_agg->setEnabled(false);
    QUrl url(url_up+txts);
    QString filename = QFileInfo(url.path()).fileName();
    sizepause =0;
    mCurrentRequest = QNetworkRequest(url);
    output = new QFile(percorsoScaricato(txts)+".part");
    output->open(QIODevice::WriteOnly | QIODevice::Truncate);
    QString dw = tr("Scaricamento in corso di:  ");
    QString w = filename;
    textEdit->setText(dw+" "+w);
    startNextDownload(mCurrentRequest);
    riavvio = true;
    stop = false;
}

QString update::download(QString av_dw){

   return av_dw;
}

void update::startNextDownload(QNetworkRequest& request){

        currentDownload = manager->get(request);

        connect(currentDownload, SIGNAL(finished()),SLOT(downloadFinished()));
        connect(currentDownload, SIGNAL(readyRead()),SLOT(downloadReadyRead()));
        connect(currentDownload, SIGNAL(downloadProgress(qint64,qint64)),SLOT(downloadProgress(qint64,qint64)));
        connect(currentDownload, SIGNAL(error(QNetworkReply::NetworkError)),this,SLOT(error(QNetworkReply::NetworkError)));

        // prepare the output
        downloadTime.start();
}

void update::downloadProgress(qint64 bytesReceived, qint64 bytesTotal){

        progressBar->setMaximum(bytesTotal);
        progressBar->setValue(bytesReceived);

        // calcolo la velocità di download
        double speed = bytesReceived * 1000.0 / downloadTime.elapsed();
        QString unit;
        if (speed < 1024) {
            unit = "bytes/sec";
        } else if (speed < 1024*1024) {
            speed /= 1024;
            unit = "kB/s";
        } else {
            speed /= 1024*1024;
            unit = "MB/s";
        }

        //Calcolo la dimensione del file da scaricare
        double peso = bytesReceived;

        QString dt;
        if (peso < 1024) {
            dt = "bytes";
        } else if (peso < 1024*1024) {
            peso /= 1024;
            dt = "kB";
        } else {
            peso /= 1024*1024;
            dt = "MB";
        }

        int secs = downloadTime.elapsed()/1000;
        int mins = (secs/60)%60;
        int hours = (secs/3600);
        secs = secs%60;

        QString ts = QString::fromLatin1("%1 %2").arg(speed, 3, 'f', 1).arg(unit);
        QString ts1 = QString::fromLatin1("%1 %2").arg(peso,3,'f',1).arg(dt);
        test_agg->setText(QString::fromUtf8(tr("Velocità di scaricamento: ").toStdString().c_str())+ts+tr("  Dimensione: ")+ts1+tr(" Tempo stimato: ")+QString("%1:%2:%3").arg(hours,2,10, QLatin1Char('0')).arg(mins,2,10, QLatin1Char('0')).arg(secs,2,10, QLatin1Char('0')));
        progressBar->update();
}

void update::downloadFinished(){
    downloadReadyRead();
    output->close();
    const QString scaricato = percorsoScaricato(txts);
    const QString parziale = scaricato+".part";

    if(currentDownload->error()){
        textEdit->setText(tr("Download fallito: ")+currentDownload->errorString());
        QFile::remove(parziale);
    }
    else{
        QFile::remove(scaricato);
        QFile::rename(parziale,scaricato);
        inst_agg->setEnabled(true);
        ++downloadedCount;
        textEdit->setText(tr("Scaricamento completato"));
        emit finished();
        install_package();
    }
}

void update::downloadReadyRead(){
    output->write(currentDownload->readAll());
}

void update::pause(){


    QString p_s = tr("Scaricamento annullato");
    textEdit->setText(p_s);

    if( currentDownload == 0 ) {
        textEdit->setText(tr("Errore scaricamento"));
        return;
    }

    disconnect(currentDownload,SIGNAL(downloadProgress(qint64,qint64)),this,SLOT(downloadProgress(qint64,qint64)));
    disconnect(currentDownload,SIGNAL(finished()),this,SLOT(downloadFinished()));

    dw_ps->setEnabled(false);
    inst_agg->setEnabled(false);
    currentDownload->abort();
    output->remove();
    progressBar->setValue(0);
    progressBar->update();
    test_agg->clear();
}

void update::install_package(){

   const QString file_dir = percorsoScaricato(txts);
#if defined(Q_OS_LINUX)
    lin_start = new QProcess(this);
    connect(lin_start,SIGNAL(readyReadStandardOutput()),this,SLOT(display_progress_bar()));
    lin_start->start("pkexec", QStringList() << "unzip" << "-o" << file_dir << "-d" << "/opt/fabaria_gest/");
#elif defined(Q_OS_WIN)
    win_start = new QProcess(this);
    connect(win_start,SIGNAL(readyReadStandardOutput()),this,SLOT(display_progress_bar()));
    win_start->start(QDir::currentPath()+"\\windows\\unzip.exe", QStringList() << "-o" << file_dir << "-d" << QDir::currentPath()+"\\FabariaGest");
#elif defined(Q_OS_MAC64)
    mac_start = new QProcess(this);
    connect(mac_start,SIGNAL(readyReadStandardOutput()),this,SLOT(display_progress_bar()));
    mac_start->start("unzip", QStringList() << "-o" << file_dir << "-d" << "/Application/FabariaGest/");
#elif defined (Q_OS_FREEBSD)
   unix_start = new QProcess(this);
   connect(unix_start,SIGNAL(readyReadStandardOutput()),this,SLOT(display_progress_bar()));
   unix_start->start("pkexec", QStringList() << "unzip" << "-o" << file_dir << "-d" << "/opt/FabariaGest/");
#endif
}

void update::display_progress_bar()
{
#if defined (Q_OS_LINUX)
    int val = lin_start->readLine().toInt();
#elif defined(Q_OS_WIN)
    int val = win_start->readLine().toInt();
#elif defined(Q_OS_MACX)
    int val = mac_start->readLine().toInt();
#elif defined (Q_OS_FREEBSD)
    int val = unix_start->readLine().toInt();
#endif
    for(val=0;val <= 100; val++){
        unzip_file->setValue(val);
    }
    unzip_file->setValue(100);
}

void update::error(QNetworkReply::NetworkError code){
    textEdit->setText(tr("Download fallito "));
}

update::~update()
{
}

void update::changeEvent(QEvent *e)
{
    QDialog::changeEvent(e);
    switch (e->type()) {
    case QEvent::LanguageChange:
        retranslateUi(this);
        break;
    default:
        break;
    }
}
