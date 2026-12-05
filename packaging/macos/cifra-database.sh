#!/bin/sh
# Attiva la cifratura dei file del database incluso in FabariaGest, sul Mac che
# conserva i dati.
#   sudo sh /Library/FabariaGest/cifra-database.sh /Volumes/chiavetta
# Nella cartella indicata viene messa una copia della chiave. SENZA LA CHIAVE I
# DATI NON SI RECUPERANO PIU': conservarla al sicuro.
set -eu

BASE=/Library/FabariaGest
M=$BASE/mariadb
CNF=$BASE/my.cnf
CHIAVE=$BASE/chiave-database.txt
AGGIUNTE=$BASE/cifratura.cnf

fermati() { echo "$1" >&2; exit 1; }

[ "$(id -u)" = 0 ] || fermati "Eseguire come amministratore: sudo sh $0 <cartella per la copia della chiave>"
[ $# = 1 ] && [ -d "$1" ] || fermati "Indicare la cartella, meglio su un altro supporto, per la copia della chiave"
copia=$(cd "$1" && pwd)/chiave-database-$(uname -n).txt
[ -f "$CNF" ] && [ -f "$M/lib/plugin/file_key_management.so" ] \
    || fermati "Serve il server di database installato da FabariaGest"
[ ! -f "$AGGIUNTE" ] || fermati "La cifratura risulta gia' attivata"

echo "I file del database verranno cifrati. Prima di continuare fare una copia di sicurezza."
echo "Perdendo la chiave si perdono i dati e non esiste modo di recuperarli."
printf 'Scrivere CIFRA per continuare: '
read -r risposta
[ "$risposta" = CIFRA ] || fermati "Annullato"

# Una chiave gia' presente non si sostituisce mai
if [ ! -f "$CHIAVE" ]; then
    (umask 077; printf '1;%s\n' "$(od -An -N32 -tx1 /dev/urandom | tr -d ' \n')" > "$CHIAVE")
fi
[ ! -e "$copia" ] || cmp -s "$CHIAVE" "$copia" || fermati "Esiste gia' una chiave diversa in $copia"
cp "$CHIAVE" "$copia"
cmp -s "$CHIAVE" "$copia" || fermati "La copia della chiave non e' riuscita"
chown _mysql "$CHIAVE"
chmod 400 "$CHIAVE"

cat > "$AGGIUNTE" <<CONF
plugin_load_add=file_key_management
file_key_management_filename=$CHIAVE
innodb_encrypt_tables=ON
innodb_encrypt_log=ON
innodb_encryption_threads=4
aria_encrypt_tables=ON
encrypt_tmp_files=ON
encrypt_binlog=ON
CONF
cp "$CNF" "$CNF.prima"
cat "$AGGIUNTE" >> "$CNF"

PLIST=/Library/LaunchDaemons/it.codelinsoft.fabariagest.mariadb.plist
riavvia() {
    launchctl bootout system "$PLIST" >/dev/null 2>&1 || true
    sleep 3
    launchctl bootstrap system "$PLIST"
    i=0
    until "$M/bin/mariadb" --no-defaults -S /tmp/mysql.sock -u root -e 'select 1' >/dev/null 2>&1; do
        i=$((i+1))
        [ $i -lt 60 ] || return 1
        sleep 1
    done
}
if ! riavvia; then
    # Il server non e' partito: nulla e' stato ancora cifrato
    cp "$CNF.prima" "$CNF"
    rm -f "$AGGIUNTE"
    riavvia || true
    fermati "Il server non e' ripartito con la cifratura: impostazione annullata"
fi

echo "Cifratura attivata. Le tabelle gia' presenti vengono cifrate nei prossimi minuti."
echo "Copia della chiave: $copia"
echo "Togliere ora quel supporto e conservarlo in un luogo sicuro."
