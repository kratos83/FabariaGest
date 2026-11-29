#!/bin/bash
# Prova l'installatore appena creato su un Mac di costruzione: nessuna libreria
# presa da Homebrew, installazione, servizio del database, avvio del programma che
# deve creare le tabelle, aggiornamento sopra la versione presente e rimozione.
set -euo pipefail

pkg=$(ls pacchetti/macos/*.pkg | head -1)
M=/Library/FabariaGest/mariadb

# Se una prova non riesce si mostra quello che serve a capire perche'
diagnosi() {
    echo "--- registro dell'installazione"
    sudo grep -iE 'fabaria|preinstall|postinstall' /var/log/install.log | tail -80 || true
    echo "--- voci previste dall'installatore"
    installer -showChoicesXML -pkg "$pkg" -target / || true
    echo "--- porta 3306 e server di database presenti"
    sudo lsof -nP -iTCP:3306 -sTCP:LISTEN || true
    ls -ld /opt/homebrew/opt/mariadb* /opt/homebrew/opt/mysql* /usr/local/opt/mariadb* \
        /usr/local/opt/mysql* /usr/local/mariadb /usr/local/mysql 2>/dev/null || true
    echo "--- file installati"
    sudo ls -la /Library/FabariaGest /Library/LaunchDaemons || true
    sudo tail -30 /Library/FabariaGest/mariadb.log 2>/dev/null || true
}
trap 'esito=$?; [ $esito = 0 ] || diagnosi' EXIT

installa() {
    sudo installer -pkg "$pkg" -target /
}
tabelle() {
    "$M/bin/mariadb" --no-defaults -S /tmp/mysql.sock -u fabaria -pfabaria -N -e \
        "select count(*) from information_schema.tables where table_schema='fabaria'"
}

# La prima prova parte da un Mac senza server di database: quelli di Homebrew,
# usati per costruire il pacchetto, si mettono da parte
nascosti=$(mktemp -d)
for d in /opt/homebrew/opt/mariadb@* /opt/homebrew/opt/mariadb /opt/homebrew/opt/mysql*; do
    case $d in *connector*) continue ;; esac
    [ -e "$d" ] && sudo mv "$d" "$nascosti/"
done

installa
[ -f /Library/LaunchDaemons/it.codelinsoft.fabariagest.mariadb.plist ] \
    || { echo "il server incluso non e' stato installato"; exit 1; }

# Sui computer degli utenti Homebrew non c'e'
fuori=$(find "/Applications/FabariaGest.app" "/Applications/FabariaGest - Copie di sicurezza.app" "$M" -type f \
        \( -name '*.dylib' -o -name '*.so' -o -perm -u+x \) -print0 | while IFS= read -r -d '' f; do
    # il nome che una libreria da' a se stessa non e' una dipendenza
    proprio=$(otool -D "$f" 2>/dev/null | sed -n '2p' || true)
    otool -L "$f" 2>/dev/null | awk '/^[[:space:]]/ {print $1}' | grep -E '^(/opt/homebrew|/usr/local)/' \
        | grep -vxF "${proprio:-nessuno}" | sed "s|^|$f -> |" || true
done)
[ -z "$fuori" ] || { echo "Librerie fuori dal pacchetto:"; echo "$fuori"; exit 1; }

/Applications/FabariaGest.app/Contents/MacOS/FabariaGest > programma.log 2>&1 &
app=$!
sleep 40
kill -0 $app || { cat programma.log; echo "il programma si e' chiuso"; exit 1; }
n=$(tabelle)
kill $app || true
[ "$n" -ge 60 ] || { cat programma.log; echo "tabelle create: $n"; exit 1; }
echo "Programma avviato, tabelle create: $n"

installa
[ "$(tabelle)" = "$n" ] || { echo "dati persi con la reinstallazione"; exit 1; }

sudo sh /Library/FabariaGest/disinstalla.sh
sudo test -d /Library/FabariaGest/database

# Seconda prova: un server di database installato da altri, qui quello di Homebrew
sudo mv "$nascosti"/* /opt/homebrew/opt/
brew services start mariadb@12.3
i=0
until [ -S /tmp/mysql.sock ] && sudo "$(brew --prefix mariadb@12.3)/bin/mariadb" -S /tmp/mysql.sock -u root -e 'select 1' >/dev/null 2>&1; do
    i=$((i+1)); [ $i -lt 60 ] || { echo "il server di prova non parte"; exit 1; }; sleep 1
done
installa
[ ! -f /Library/LaunchDaemons/it.codelinsoft.fabariagest.mariadb.plist ] \
    || { echo "e' stato installato un secondo server"; exit 1; }
/Applications/FabariaGest.app/Contents/MacOS/FabariaGest > programma.log 2>&1 &
app=$!
sleep 40
kill -0 $app || { cat programma.log; echo "il programma si e' chiuso"; exit 1; }
n=$(tabelle)
kill $app || true
[ "$n" -ge 60 ] || { cat programma.log; echo "tabelle create sul server presente: $n"; exit 1; }
sudo sh /Library/FabariaGest/disinstalla.sh
brew services stop mariadb@12.3
echo "Verifica superata"
