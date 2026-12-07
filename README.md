<p align="center">
  <img src="fabaria/images/logo4.png" alt="Logo di FabariaGest">
</p>

FabariaGest 3.0.2
=================

(C) Copyright 2011-2026 Angelo Scarnà. Tutti diritti riservati.

Software per la gestione di aziende
-----------------------------------

FabariaGest è un gestionale che aiuta a organizzare le attività commerciali di un'azienda:
fatture, prezzi, schede prodotto, clienti e molto altro, con i dati in un database MariaDB.

Sito: http://www.codelinsoft.it/sito

![Schermata iniziale di FabariaGest, con il menu laterale e le scadenze](docs/immagini/schermata-iniziale.png)

Funzioni
--------

- **Anagrafiche:** clienti, fornitori, agenti, articoli, aziende, banche, listini, aliquote IVA,
  pagamenti.
- **Documenti:** preventivi, ordini, DDT, fatture di vendita e di acquisto, fatture proforma,
  note di credito e scontrini, con la trasformazione da un documento all'altro.
- **Magazzino:** carico e scarico, più magazzini, lotti, bancali e pacchi.
- **Codici articolo:** codice a barre EAN13 e QR code, con stampa delle etichette.
- **Gestione:** scadenze, distinta Ri.Ba., registro IVA, provvigioni degli agenti, statistiche,
  calcolo del codice fiscale.
- **Invio ed esportazione:** documenti per email e in PDF, elenchi in Excel e CSV,
  fattura elettronica XML (FatturaPA) per la pubblica amministrazione e per i privati.
- **Plugin:** inventario, backup e ripristino, controllo del database.
- **Interfaccia:** menu laterale richiudibile, tema chiaro e scuro.

Installazione dai pacchetti
---------------------------

- **Windows e Mac:** scaricare l'installatore dalle
  [pubblicazioni su GitHub](https://github.com/kratos83/FabariaGest/releases/latest).
  Include il database MariaDB e lo prepara da solo; sul Mac servono i processori Apple.
- **Linux** (Debian, Ubuntu, Fedora, Mageia, openSUSE, Alpine, Arch): le istruzioni per
  aggiungere il repository sono su <https://kratos83.github.io/FabariaGest/>.

Gli aggiornamenti arrivano dal gestore dei pacchetti su Linux. Su Windows e Mac il
programma avvisa e scarica soltanto i file cambiati; il programma di installazione
completo serve solo quando cambiano anche il server MariaDB o gli script di installazione. I sistemi previsti sono
elencati in [packaging/README.md](packaging/README.md).

Requisiti
---------

- CMake 3.10 o successivo e un compilatore C++14
- Qt 5.15 con i moduli Widgets, Gui, Core, Concurrent, Network, Xml, Sql, Svg, PrintSupport,
  Qml, Quick e QuickWidgets
- il driver Qt per MySQL/MariaDB
- MariaDB, server e client (il client serve anche per la copia di sicurezza prima di un
  aggiornamento)

Pacchetti su Arch Linux:

    sudo pacman -S base-devel cmake qt5-base qt5-declarative qt5-svg qt5-tools mariadb

Pacchetti su Debian e derivate:

    sudo apt install build-essential cmake qtbase5-dev qtbase5-private-dev qtdeclarative5-dev \
                     libqt5svg5-dev qttools5-dev qttools5-dev-tools libqt5sql5-mysql qml-module-qtquick2 qml-module-qtquick-layouts \
                     mariadb-server mariadb-client

Le librerie per Excel, per l'invio delle email e per il QR code sono incluse nei sorgenti.

Compilazione
------------

    git clone https://github.com/kratos83/FabariaGest.git
    cd FabariaGest
    mkdir build && cd build
    cmake ..
    make -j$(nproc)

Per provare il programma senza installarlo, copiare i plugin accanto all'eseguibile:

    mkdir -p fabaria/plugin
    cp inventario/libinventario.so check_database/libcheck_database.so \
       backup_restore_db/libbackup_restore_db.so fabaria/plugin/
    ./fabaria/FabariaGest

I plugin si attivano da **Strumenti → Gestione plugin** e vanno ricopiati dopo ogni
ricompilazione.

Installazione dai sorgenti (Linux)
----------------------------------

Dalla cartella `build`:

    cmake -DCMAKE_INSTALL_PREFIX=/usr ..
    make -j$(nproc)
    sudo make install

Il programma viene installato in `/opt/FabariaGest` e si avvia con il comando `fabaria`.

Database
--------

### Primo avvio

Su Windows e Mac, installando anche il database, non c'è nulla da fare. Se il programma
trova il database `fabaria` ancora vuoto e vi può accedere, crea le tabelle da solo.
Negli altri casi:

MariaDB deve essere avviato. Se il database non esiste, il programma apre la procedura di
creazione: scegliendo il database locale viene chiesta la password dell'utente `root` di
MariaDB. Se `root` accede soltanto con `sudo`, va prima impostata una password.

La procedura crea il database `fabaria` e l'utente con cui il programma si collega. In
alternativa si possono indicare i dati di un database già presente su un altro computer.

### Aggiornamento da una versione precedente

All'avvio il programma controlla il database. Se mancano tabelle o colonne, o se la struttura
va adattata, mostra l'elenco delle modifiche e chiede conferma. Prima di modificare salva una
copia di sicurezza in `~/fabaria/backup/`. Lo stesso controllo si può richiamare da
**Strumenti → Aggiorna database**.

Prima di aggiornare conviene chiudere il programma sugli altri computer che usano lo stesso
database e fare anche una propria copia dei dati.

Licenza
-------

FabariaGest è distribuito con licenza **GNU Lesser General Public License, versione 3**:
vedere il file [LICENSE](LICENSE).

### Librerie incluse

| Libreria | Cartella o file | Licenza |
|---|---|---|
| [QR Code generator library](https://www.nayuki.io/page/qr-code-generator-library) 1.8.0, di Project Nayuki | `fabaria/qrcodegen.*` | MIT, vedere [LICENSE-qrcodegen.txt](LICENSE-qrcodegen.txt) |
| [QtXlsxWriter](https://github.com/dbzhang800/QtXlsxWriter), di Debao Zhang | `xlsx/` | MIT, testo nelle intestazioni dei sorgenti |
| [SmtpClient for Qt](https://github.com/bluetiger9/SmtpClient-for-Qt), di Tőkés Attila | `smtp/` | LGPL 2.1 o successiva |
