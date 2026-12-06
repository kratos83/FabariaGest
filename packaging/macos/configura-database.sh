#!/bin/sh
# Prepara il database di FabariaGest. Lo esegue il programma di installazione con
# i permessi di amministratore; si puo' ripetere, i dati esistenti si conservano.
# - Se sul Mac ci sono gia' MariaDB o MySQL si crea soltanto il database di
#   FabariaGest su quel server, senza cambiarne le impostazioni.
# - Altrimenti si installa il server incluso, che parte all'accensione.
# Il consenso per la rete e' la presenza del file "rete" nella stessa cartella.
set -eu

BASE=/Library/FabariaGest
M=$BASE/mariadb
DATI=$BASE/database
CNF=$BASE/my.cnf
FILE_RETE="$BASE/collegamento da altri computer.txt"
NOME=it.codelinsoft.fabariagest.mariadb
PLIST=/Library/LaunchDaemons/$NOME.plist
SOCKET=/tmp/mysql.sock
PORTA=3306
# La cartella temporanea dell'installatore non e' accessibile all'utente del server
export TMPDIR=/tmp
# Segna che il database e' stato scelto: la voce della rete puo' venire prima o dopo
: > "$BASE/configurato"

# I comandi che creano il database e i suoi utenti, validi per MariaDB e MySQL.
# Con il consenso per la rete la password per gli altri computer e' in $segreta
comandi() {
    echo "CREATE DATABASE IF NOT EXISTS fabaria CHARACTER SET utf8 COLLATE utf8_general_ci;"
    for da in localhost 127.0.0.1 ::1; do
        echo "CREATE USER IF NOT EXISTS 'fabaria'@'$da' IDENTIFIED BY 'fabaria';"
        echo "ALTER USER 'fabaria'@'$da' IDENTIFIED BY 'fabaria';"
        echo "GRANT ALL PRIVILEGES ON fabaria.* TO 'fabaria'@'$da';"
    done
    if [ -f "$BASE/rete" ]; then
        echo "CREATE USER IF NOT EXISTS 'fabaria_rete'@'%' IDENTIFIED BY '$segreta';"
        echo "ALTER USER 'fabaria_rete'@'%' IDENTIFIED BY '$segreta';"
        echo "GRANT ALL PRIVILEGES ON fabaria.* TO 'fabaria_rete'@'%';"
        # Da MariaDB 11.4 il server cifra da solo i collegamenti: alle altre postazioni lo si
        # richiede. La parte nel commento la eseguono soltanto quei server
        echo "SET @fg := 'DO 0' /*M!110400 , @fg := IF(@@have_ssl = 'YES', 'ALTER USER ''fabaria_rete''@''%'' REQUIRE SSL', 'DO 0') */;"
        echo "PREPARE fg FROM @fg;"
        echo "EXECUTE fg;"
        echo "DEALLOCATE PREPARE fg;"
    else
        echo "DROP USER IF EXISTS 'fabaria_rete'@'%';"
    fi
}

# Dagli altri computer serve una password propria, non quella locale
prepara_rete() {
    segreta=
    [ -f "$BASE/rete" ] || return 0
    [ -f "$FILE_RETE" ] && segreta=$(sed -n 's/^Password: //p' "$FILE_RETE")
    [ -n "$segreta" ] || segreta=Fg-$(LC_ALL=C tr -dc 'A-HJ-NP-Za-km-z2-9' < /dev/urandom | head -c 16)
}

dati_rete() {
    if [ ! -f "$BASE/rete" ]; then
        rm -f "$FILE_RETE"
        return 0
    fi
    indirizzi=$(ifconfig | awk '/inet / && $2 != "127.0.0.1" {print $2}' | tr '\n' ' ')
    cat > "$FILE_RETE" <<DATI_RETE
Dati da inserire sugli altri computer, al primo avvio di FabariaGest ("Collegati al database remoto"),
oppure in Strumenti > Preferenze > Database se e' gia' installato:

Indirizzo: $indirizzi
Porta: $PORTA
Nome del database: fabaria
Utente: fabaria_rete
Password: $segreta

Il collegamento e' cifrato: sugli altri computer serve FabariaGest 3.0.2 o successivo.
$1
DATI_RETE
    # Lo leggono gli amministratori del Mac
    chown root:admin "$FILE_RETE"
    chmod 640 "$FILE_RETE"
}

# Un server installato da altri: in ascolto sulla porta o presente nelle cartelle
# in cui lo mettono MySQL, Homebrew, XAMPP e MAMP
server_esistente() {
    trovato="un programma in ascolto sulla porta $PORTA"
    lsof -nP -iTCP:$PORTA -sTCP:LISTEN >/dev/null 2>&1 && return 0
    for f in /usr/local/mysql/bin/mysqld /usr/local/mariadb/bin/mariadbd \
             /opt/homebrew/opt/mariadb*/bin/mariadbd /usr/local/opt/mariadb*/bin/mariadbd \
             /opt/homebrew/opt/mysql*/bin/mysqld /usr/local/opt/mysql*/bin/mysqld \
             /Applications/XAMPP/xamppfiles/sbin/mysqld /Applications/MAMP/Library/bin/mysqld; do
        trovato=$f
        [ -x "$f" ] && return 0
    done
    return 1
}

if [ ! -f "$PLIST" ] && server_esistente; then
    echo "MariaDB o MySQL gia' presente ($trovato): si crea soltanto il database di FabariaGest"
    cliente() { "$M/bin/mariadb" --no-defaults --plugin-dir="$M/lib/plugin" "$@"; }
    if [ ! -f "$BASE/rete" ] && cliente -h 127.0.0.1 -P $PORTA -u fabaria -pfabaria -e 'use fabaria' >/dev/null 2>&1; then
        echo "Il database di FabariaGest e' gia' configurato"
        exit 0
    fi
    # Con MariaDB l'amministratore del Mac entra dal socket senza password
    for s in "$SOCKET" /opt/homebrew/var/mysql/mysql.sock /usr/local/var/mysql/mysql.sock \
             /Applications/XAMPP/xamppfiles/var/mysql/mysql.sock /Applications/MAMP/tmp/mysql/mysql.sock; do
        if [ -S "$s" ] && cliente -S "$s" -u root -e 'select 1' >/dev/null 2>&1; then
            prepara_rete
            comandi | cliente -S "$s" -u root
            dati_rete "
Il server di database era gia' installato: perche' gli altri computer possano collegarsi deve accettare collegamenti dalla rete."
            echo "Database di FabariaGest creato sul server presente"
            exit 0
        fi
    done
    # L'installazione riesce comunque: il programma chiede la password al primo avvio
    echo "Serve la password del server (oppure il server e' fermo): avviarlo; al primo avvio"
    echo "FabariaGest chiedera' la password di root e creera' il suo database"
    exit 0
fi

launchctl bootout system "$PLIST" >/dev/null 2>&1 || true

# Senza il consenso il server ascolta soltanto questo computer
indirizzo=127.0.0.1
[ -f "$BASE/rete" ] && indirizzo=0.0.0.0

cat > "$CNF" <<CONF
[mysqld]
basedir=$M
datadir=$DATI
lc-messages-dir=$M/share/mysql
character-sets-dir=$M/share/mysql/charsets
plugin-dir=$M/lib/plugin
plugin_load_add=auth_ed25519
user=_mysql
socket=$SOCKET
port=$PORTA
bind-address=$indirizzo
log-error=$BASE/mariadb.log
CONF
# La cifratura dei file, se attivata con cifra-database.sh, deve restare
[ -f "$BASE/cifratura.cnf" ] && cat "$BASE/cifratura.cnf" >> "$CNF"
chmod 644 "$CNF"
touch "$BASE/mariadb.log"
chown _mysql "$BASE/mariadb.log"

esiste=1
if [ ! -d "$DATI/mysql" ]; then
    esiste=0
    mkdir -p "$DATI"
    chown _mysql "$DATI"
    "$M/bin/mariadb-install-db" --no-defaults --basedir="$M" --datadir="$DATI" --user=_mysql \
        --auth-root-authentication-method=socket
fi
chown -R _mysql "$DATI"
chmod 700 "$DATI"

cat > "$PLIST" <<CONF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>Label</key><string>$NOME</string>
    <key>ProgramArguments</key>
    <array>
        <string>$M/bin/mariadbd</string>
        <string>--defaults-file=$CNF</string>
    </array>
    <key>RunAtLoad</key><true/>
    <key>KeepAlive</key><true/>
</dict>
</plist>
CONF
chown root:wheel "$PLIST"
chmod 644 "$PLIST"
# Se il firewall e' attivo, il server deve poter ricevere collegamenti
if [ -f "$BASE/rete" ] && [ -x /usr/libexec/ApplicationFirewall/socketfilterfw ]; then
    /usr/libexec/ApplicationFirewall/socketfilterfw --add "$M/bin/mariadbd" >/dev/null 2>&1 || true
    /usr/libexec/ApplicationFirewall/socketfilterfw --unblockapp "$M/bin/mariadbd" >/dev/null 2>&1 || true
fi
launchctl bootstrap system "$PLIST"

# Questo script viene eseguito da root, che entra senza password dal socket
sql() { "$M/bin/mariadb" --no-defaults -S "$SOCKET" -u root "$@"; }
i=0
until sql -e 'select 1' >/dev/null 2>&1; do
    i=$((i+1))
    [ $i -lt 60 ] || { echo "Il server non risponde: vedere $BASE/mariadb.log"; exit 1; }
    sleep 1
done
if [ $esiste = 1 ]; then
    PATH="$M/bin:$PATH" "$M/bin/mariadb-upgrade" --no-defaults -S "$SOCKET" -u root
fi

prepara_rete
{
    # Il server appena installato non ha bisogno dell'utente anonimo
    echo "DROP USER IF EXISTS ''@'localhost';"
    comandi
} | sql
dati_rete ""
echo "Database pronto"
