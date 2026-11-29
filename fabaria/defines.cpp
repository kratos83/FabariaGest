/****************************************************************************
**
** Copyright (C) 2006-2018 Angelo 
** Contact: Angelo Scarnà (angelo.scarna@codelinsoft.it)
**          
**          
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
#include "defines.h"
#include <QStandardPaths>
#include "queryexception.h"
#include "databasesql.h"
#include <QIcon>

using namespace QXlsx;
using namespace DatabaseSql;

QString Defines::getSystemInfo()
{
#if defined(Q_OS_WIN)
    return QSysInfo::prettyProductName();
#else
    //QSysInfo evita di lanciare processi esterni (lsb_release non e' sempre installato)
    return QSysInfo::prettyProductName()+" -- "+QSysInfo::kernelType()+" "+QSysInfo::machineHostName()+" "
           +QSysInfo::kernelVersion()+" "+QSysInfo::currentCpuArchitecture();
#endif
}

QString Defines::getSystemRam()
{
      QString os_ram = "";
#if defined(Q_OS_LINUX)
    QFile meminfo("/proc/meminfo");
    if(meminfo.open(QIODevice::ReadOnly | QIODevice::Text)){
        double ram_totale = 0, ram_libera = 0;
        //I file in /proc hanno dimensione zero: si legge tutto il contenuto in una volta
        const QStringList righe = QString::fromLatin1(meminfo.readAll()).split('\n');
        for(const QString &riga : righe){
            //Formato: "MemTotal:       16314236 kB"
            const double gb = riga.section(':',1).trimmed().section(' ',0,0).toDouble()/1024/1024;
            if(riga.startsWith("MemTotal:"))
                ram_totale = gb;
            else if(riga.startsWith("MemAvailable:"))
                ram_libera = gb;
        }
        //Visualizzo la memoria utilizzata
        double ram_utilizzata = ram_totale-ram_libera;
        os_ram += qApp->translate("Defines","Memoria totale: ")+QString::number(ram_totale,'f',2)+" GB\n"+
              qApp->translate("Defines","Memoria utilizzata: ")+QString::number(ram_utilizzata,'f',2)+" GB\n"+
              qApp->translate("Defines","Memoria libera: ")+QString::number(ram_libera,'f',2)+" GB";
    }
#elif defined(Q_OS_WIN)
  MEMORYSTATUSEX memory_status;
  ZeroMemory(&memory_status, sizeof(MEMORYSTATUSEX));
  memory_status.dwLength = sizeof(MEMORYSTATUSEX);
  if (GlobalMemoryStatusEx(&memory_status)) {
    os_ram += QString(qApp->translate("Defines","\nMemoria totale: %1 GB")).arg(memory_status.ullTotalPhys / (1024 * 1024 *1024))+
              QString(qApp->translate("Defines","\nMemoria utilizzata: %1 GB")).arg((memory_status.ullTotalPhys - memory_status.ullAvailPhys) / (1024 * 1024 *1024))+
             QString(qApp->translate("Defines","\nMemoria libera: %1 GB")).arg(memory_status.ullAvailPhys / (1024 * 1024 *1024));
  } else {
    os_ram += qApp->translate("Defines","Memoria sconosciuta");
  }
#elif defined(Q_OS_MACX)
  QString com_ram_freebsd = "sysctl";
  QProcess *add_mem = new QProcess;
  add_mem->setReadChannel(QProcess::StandardOutput);
  add_mem->setProcessChannelMode(QProcess::MergedChannels);
  add_mem->start(com_ram_freebsd,QStringList() << "hw.physmem" << "hw.usermem");
  add_mem->closeWriteChannel();
  if(add_mem->state()!=QProcess::NotRunning){
      add_mem->waitForReadyRead();
      QByteArray result = add_mem->readAll();
  QStringList list = QString(result).split(":");
  //Visualizzo memoria totale
  QStringList ram_tot = list.at(1).split("hw.usermem");
  double ram_totale = (ram_tot.at(0).toDouble()/1024)/1024/1024;
  //Visualizzo la memoria libera
  double ram_libera = (list.at(2).toDouble()/1024)/1024/1024;
  //Visualizzo la ram utilizzata
  double ram_utilizzata = ram_totale-ram_libera;
  os_ram += qApp->translate("Defines","Memoria totale: ")+QString::number(ram_totale,'f',2)+" GB\n"+
        qApp->translate("Defines","Memoria utilizzata: ")+QString::number(ram_utilizzata,'f',2)+" GB\n"+
        qApp->translate("Defines","Memoria libera: ")+QString::number(ram_libera,'f',2)+" GB";
  }
#elif defined(Q_OS_FREEBSD)
  QString com_ram_freebsd = "sysctl";
  QProcess *add_mem = new QProcess;
  add_mem->setReadChannel(QProcess::StandardOutput);
  add_mem->setProcessChannelMode(QProcess::MergedChannels);
  add_mem->start(com_ram_freebsd,QStringList() << "hw.physmem" << "hw.usermem");
  add_mem->closeWriteChannel();
  if(add_mem->state()!=QProcess::NotRunning){
      add_mem->waitForReadyRead();
      QByteArray result = add_mem->readAll();
    QStringList list = QString(result).split(":");
    //Visualizzo memoria totale
    QStringList ram_tot = list.at(1).split("hw.usermem");
    double ram_totale = (ram_tot.at(0).toDouble()/1024)/1024/1024;
    //Visualizzo la memoria libera
    double ram_libera = (list.at(2).toDouble()/1024)/1024/1024;
    //Visualizzo la ram utilizzata
    double ram_utilizzata = ram_totale-ram_libera;
    os_ram += qApp->translate("Defines","Memoria totale: ")+QString::number(ram_totale,'f',2)+" GB\n"+
            qApp->translate("Defines","Memoria utilizzata: ")+QString::number(ram_utilizzata,'f',2)+" GB\n"+
            qApp->translate("Defines","Memoria libera: ")+QString::number(ram_libera,'f',2)+" GB";
  }

#endif

  return os_ram;
}

QString Defines::Base64ToAscii(QString String)
{

    QByteArray ByteArray1=String.toUtf8();

    const char* chArr1=ByteArray1.constData();

    QByteArray ByteArray2=QByteArray::fromBase64(chArr1);

    const char* chArr2=ByteArray2.constData();

    return QString::fromUtf8(chArr2);
}

void Defines::LOG_FILE(QString linea, const Defines::SOFT_LOG soft, QIODevice::OpenModeFlag flags)
{
    Q_UNUSED(flags)
    QString livello;
    if(soft == LOG_ERROR_ALL)
        livello = qApp->translate("Defines","[ERRORE]: ");
    else if(soft == LOG_WARNING_ALL)
        livello = qApp->translate("Defines","[ATTENZIONE]: ");
    else if(soft == LOG_INFO_ALL)
        livello = qApp->translate("Defines","[INFO]: ");
    else
        return;

    DatabaseSql::insertQueryLog(livello, linea);
}

void Defines::segnalaErrore(const QString &messaggio)
{
    LOG_FILE(messaggio,LOG_ERROR_ALL,QIODevice::Append);
    QMessageBox::critical(nullptr,"FabariaGest",messaggio);
}

QString Defines::GetCartellaDatabase()
{
    const QString cartella = DatabaseSql::selectQuery("SHOW VARIABLES WHERE Variable_Name LIKE 'datadir'",1).toString();
    return cartella.isEmpty() ? cartella : cartella+"fabaria";
}

QString Defines::GetRunCommandMySql()
{
    const QString cartella = DatabaseSql::selectQuery("SHOW VARIABLES WHERE Variable_Name LIKE 'basedir'",1).toString();
    if(cartella.isEmpty())
        return cartella;
#if defined(Q_OS_WIN)
    return cartella+"\\bin";
#else
    return cartella+"/bin";
#endif
}

//Mostra accanto al campo l'esito della verifica
static void impostaEsito(QLabel *label, bool valido)
{
    label->setPixmap(QIcon::fromTheme(valido ? "pagato" : "nonpagato").pixmap(16,16));
}

static bool codiceFiscaleValido(const QString &code)
{
    static const int setdisp[] = { 1, 0, 5, 7, 9, 13, 15, 17, 19, 21, 2, 4, 18, 20,
            11, 3, 6, 8, 12, 14, 16, 10, 22, 25, 24, 23 };

    if(code.length() != 16)
        return false;

    const QByteArray cf = code.toUpper().toLatin1();
    for(int i=0; i<16; i++){
        const char c = cf.at(i);
        if(!(c >= '0' && c <= '9') && !(c >= 'A' && c <= 'Z'))
            return false;
    }

    int s = 0;
    for(int i=1; i<=13; i+=2){
        const char c = cf.at(i);
        s += (c <= '9') ? c - '0' : c - 'A';
    }
    for(int i=0; i<=14; i+=2){
        const char c = cf.at(i);
        s += setdisp[(c <= '9') ? c - '0' : c - 'A'];
    }

    return s%26 + 'A' == cf.at(15);
}

static bool partitaIvaValida(const QString &code)
{
    if(code.length() != 11 || code == "00000000000")
        return false;

    int somma = 0;
    for(int i=0; i<11; i++){
        const ushort c = code.at(i).unicode();
        if(c < '0' || c > '9')
            return false;
        if(i == 10)
            break;
        int cifra = c - '0';
        //Le cifre in posizione pari (contando da 1) vanno raddoppiate
        if(i%2 == 1){
            cifra *= 2;
            if(cifra > 9)
                cifra -= 9;
        }
        somma += cifra;
    }

    return (10 - somma%10)%10 == code.at(10).unicode() - '0';
}

QString Defines::getVerificaCodiceFiscale(QString code, QLabel* label1)
{
    impostaEsito(label1, codiceFiscaleValido(code));
    return code;
}

QString Defines::getPartitaIva(QString code, QLabel *label)
{
    impostaEsito(label, partitaIvaValida(code));
    return code;
}

QString Defines::cartellaDownload()
{
    const QString cartella = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(cartella);
    return cartella;
}

bool Defines::extractFileZip(const QString &zipFile, const QString &destDir)
{
    //Extract file into plugin
    if(zipFile.isEmpty() || !QFile::exists(zipFile)){
      LOG_FILE(qApp->translate("Defines","File zip non trovato"),LOG_WARNING_ALL,QIODevice::Append);
      return false;
    }

    QString program = "unzip";
#if defined(Q_OS_WIN)
    //Su Windows unzip viene distribuito insieme al programma
    const QString bundled = QCoreApplication::applicationDirPath()+"/windows/unzip.exe";
    if(QFile::exists(bundled))
        program = bundled;
#endif

    QStringList argomenti = QStringList() << "-o" << zipFile << "-d" << destDir;
#if defined(Q_OS_LINUX) || defined(Q_OS_FREEBSD)
    //Cartella di sistema: si chiedono i privilegi solo per l'estrazione
    if(!QFileInfo(destDir).isWritable()){
        argomenti.prepend(program);
        program = "pkexec";
    }
#endif

    QProcess unzip;
    unzip.setProcessChannelMode(QProcess::MergedChannels);
    unzip.start(program, argomenti);
    if(!unzip.waitForStarted() || !unzip.waitForFinished(-1) ||
       unzip.exitStatus() != QProcess::NormalExit || unzip.exitCode() != 0){
      LOG_FILE(unzip.errorString()+" "+QString::fromLocal8Bit(unzip.readAll()),LOG_ERROR_ALL,QIODevice::Append);
      return false;
    }
    return true;
}

QString Defines::getLineFromCommandOutput(QString command)
{
    FILE *file = popen(command.toLatin1(),"r");

                char buffer[100];
                QString line = "";
                char firstChar;

                if ((firstChar = fgetc(file)) != -1){
                        line += firstChar;
                        line += fgets(buffer,100,file);
                }

                pclose(file);


                return line;
}

QString Defines::cartellaDoc()
{
    QString cartella;
#ifdef Q_OS_WIN
    cartella = QDir::homePath()+"/fabaria";
#else
    cartella = QDir::homePath()+"/.fabaria/";
#endif
    return cartella;
}

//Racchiude tra virgolette i campi che altrimenti spezzerebbero righe o colonne
static QString campoCSV(QString campo)
{
    if(campo.contains(';') || campo.contains('"') || campo.contains('\n') || campo.contains('\r'))
        campo = '"' + campo.replace('"',"\"\"") + '"';
    return campo;
}

void Defines::esportaCSV(QString m_tarns, QTableView *table, QSqlQueryModel *model)
{
    const QByteArray contesto = m_tarns.toUtf8();
    QString fileName = QFileDialog::getSaveFileName(nullptr, qApp->translate(contesto.constData(),"Esporta CSV"),
                                                    "*.csv", qApp->translate(contesto.constData(),"CSV(*.csv);;Tutti i file(*.*)"));
    if (fileName.isEmpty())
        return;

    // Aggiunge estensione alla fine del file se non c'è
    if (!fileName.endsWith(".csv", Qt::CaseInsensitive))
        fileName += ".csv";

    QVector<int> colonne;
    for (int x = 0; x < model->columnCount(); ++x)
        if (!table->isColumnHidden(x))
            colonne << x;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(nullptr,"FabariaGest",file.errorString());
        return;
    }

    //Le righe vengono scritte una alla volta per non tenere in memoria tutto il file
    QStringList campi;
    for (int x : colonne)
        campi << campoCSV(model->headerData(x,Qt::Horizontal,Qt::DisplayRole).toString());
    file.write(campi.join(';').toUtf8()+'\n');

    for (int z = 0; z < model->rowCount(); ++z) {
        campi.clear();
        for (int x : colonne)
            campi << campoCSV(model->data(model->index(z,x),Qt::DisplayRole).toString());
        file.write(campi.join(';').toUtf8()+'\n');
    }
}

void Defines::esportaExcelDefine(QString m_trans, QSqlQueryModel *model)
{
    QString fileName = QFileDialog::getSaveFileName(nullptr, qApp->translate(m_trans.toStdString().c_str(),"Esporta Excel"),
                                                            "*.xlsx", qApp->translate(m_trans.toStdString().c_str(),"XLSX(*.xlsx);;Tutti i file(*.*)"));


            if (fileName.isEmpty())
                return;

            // Aggiunge estensione alla fine del file se non c'è
            if (!fileName.endsWith(".xlsx", Qt::CaseInsensitive))
                fileName += ".xlsx";

            Document excel;
            for(int i= 0; i < model->columnCount();++i){
                    //Imposto header label per la descrizione
		    Format fm;
		    fm.setFontName("OpenSans");
		    fm.setFontBold(true);
		    fm.setFontSize(14);
		    excel.setRowHeight(1,30.0);
                    excel.write(1,1+i,model->headerData(i,Qt::Horizontal,Qt::DisplayRole).toString(),fm);
                for(int row = 0; row < model->rowCount(); row++){
                    //Imposto le righe
                    excel.write(2+row,1+i,model->data(model->index(row,i),Qt::DisplayRole).toString());
                }
            }

         try{
            int ris = excel.saveAs(fileName);
            if(ris )
		QMessageBox::information(nullptr,"FabariaGest",qApp->translate(m_trans.toStdString().c_str(),"File salvato correttamente"));
            else
                throw InvalidFile(qApp->translate(m_trans.toStdString().c_str(),"File non salvato").toStdString(),fileName);
	  }
	  catch(const std::bad_alloc &e)
	  {
	      throw InvalidFile(e.what(),fileName);
	  }
}