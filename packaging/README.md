Pacchetti, pubblicazioni e aggiornamenti
========================================

Il workflow `.github/workflows/pacchetti.yml` costruisce FabariaGest per:

| Sistema | Versioni | Risultato |
|---|---|---|
| Debian e Ubuntu | Debian 12 e 13, Ubuntu 24.04 e 26.04 | `.deb` |
| Fedora | 44 e 45 | `.rpm` |
| Mageia | 9 e 10 | `.rpm` |
| openSUSE | Leap 16.0 e 16.1, Tumbleweed | `.rpm` |
| Alpine | 3.23 e 3.24 | `.apk` |
| Arch Linux | corrente | `.pkg.tar.zst` |
| Windows | 10 e 11 a 64 bit | installatore `.exe` con MariaDB |
| macOS | processori Apple (arm64) | installatore `.pkg` con MariaDB |

Il database su Windows e Mac
----------------------------

L'installatore include MariaDB 12.3 (versione a lungo supporto) e, se si lascia
selezionata la voce del database, prepara tutto: servizio che parte con il computer,
database `fabaria` e utente. Al primo avvio il programma crea le tabelle senza
chiedere nulla.

- Il server ascolta soltanto il computer stesso, a meno di scegliere il collegamento
  da altri computer: in quel caso viene creato l'utente `fabaria_rete` con una password
  casuale, scritta nel file `collegamento da altri computer.txt`
  (Windows: `C:\ProgramData\FabariaGest`; Mac: `/Library/FabariaGest`).
- L'installatore chiede dove si trova il database: su questo computer (da solo o condiviso
  con la rete) oppure su un altro. Per i computer che si collegano a un altro, su Windows
  chiede indirizzo, porta, nome del database, utente e password e li lascia al programma
  in `C:\ProgramData\FabariaGest\collegamento.txt`, che li legge al primo avvio e
  cancella il file; su Mac, che non ha campi da compilare, si toglie la spunta del database
  e il programma chiede i dati al primo avvio.
- Se sul computer ci sono già MariaDB o MySQL non viene installato un altro server:
  si creano soltanto il database `fabaria` e il suo utente. Su Windows l'installatore
  chiede la password di `root`; sul Mac, se serve una password, la chiede il programma
  al primo avvio.
- Rimuovendo il programma i dati restano.

Firma di Windows e Mac
----------------------

Gli installatori **non sono firmati** con un certificato di Microsoft o Apple:

- Windows può mostrare l'avviso di SmartScreen (*Ulteriori informazioni → Esegui comunque*);
- macOS rifiuta il primo avvio: *Impostazioni di Sistema → Privacy e sicurezza →
  Apri comunque*.

Costruzione sul proprio computer
--------------------------------

Con Docker si costruisce un pacchetto Linux:

    docker run --rm -e VERSIONE=3.0.0 -v "$PWD:/sorgenti:ro" -v "$PWD/pacchetti:/uscita" \
        debian:13 sh /sorgenti/packaging/linux/costruisci.sh
