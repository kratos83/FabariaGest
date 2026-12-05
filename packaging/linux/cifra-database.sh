#!/bin/sh
# Attiva la cifratura dei file del database sul computer Linux che conserva i dati.
#   sudo sh /opt/FabariaGest/cifra-database.sh /percorso/su/un/altro/supporto
# Nella cartella indicata, per esempio una chiavetta, viene messa una copia della
# chiave. SENZA LA CHIAVE I DATI NON SI RECUPERANO PIU': conservarla al sicuro.
# La cifratura riguarda tutti i database di questo server MariaDB.
set -eu

CARTELLA=/etc/fabariagest
CHIAVE=$CARTELLA/chiave-database.txt

fermati() { echo "$1" >&2; exit 1; }

[ "$(id -u)" = 0 ] || fermati "Eseguire come amministratore: sudo sh $0 <cartella per la copia della chiave>"
[ $# = 1 ] && [ -d "$1" ] || fermati "Indicare la cartella, meglio su un altro supporto, per la copia della chiave"
copia=$(cd "$1" && pwd)/chiave-database-$(uname -n).txt

for d in /etc/my.cnf.d /etc/mysql/mariadb.conf.d; do
    if [ -d "$d" ]; then
        CONF=$d/zz-fabariagest-cifratura.cnf
        break
    fi
done
[ -n "${CONF:-}" ] || fermati "Cartella delle impostazioni di MariaDB non trovata"
[ ! -f "$CONF" ] || fermati "La cifratura risulta gia' attivata ($CONF)"
mariadb -e 'select 1' >/dev/null 2>&1 || fermati "Il server MariaDB non risponde"

echo "I file del database verranno cifrati. Prima di continuare fare una copia di sicurezza."
echo "Perdendo la chiave si perdono i dati e non esiste modo di recuperarli."
printf 'Scrivere CIFRA per continuare: '
read -r risposta
[ "$risposta" = CIFRA ] || fermati "Annullato"

mkdir -p "$CARTELLA"
# Una chiave gia' presente non si sostituisce mai
if [ ! -f "$CHIAVE" ]; then
    (umask 077; printf '1;%s\n' "$(od -An -N32 -tx1 /dev/urandom | tr -d ' \n')" > "$CHIAVE")
fi
[ ! -e "$copia" ] || cmp -s "$CHIAVE" "$copia" || fermati "Esiste gia' una chiave diversa in $copia"
(umask 077; cp "$CHIAVE" "$copia")
cmp -s "$CHIAVE" "$copia" || fermati "La copia della chiave non e' riuscita"
chown root:mysql "$CARTELLA" "$CHIAVE"
chmod 750 "$CARTELLA"
chmod 440 "$CHIAVE"

cat > "$CONF" <<CONF
[mariadb]
plugin_load_add=file_key_management
file_key_management_filename=$CHIAVE
innodb_encrypt_tables=ON
innodb_encrypt_log=ON
innodb_encryption_threads=4
aria_encrypt_tables=ON
encrypt_tmp_files=ON
encrypt_binlog=ON
CONF
chmod 644 "$CONF"

if ! systemctl restart mariadb 2>/dev/null && ! service mariadb restart; then
    # Il server non e' partito: nulla e' stato ancora cifrato
    rm -f "$CONF"
    systemctl restart mariadb 2>/dev/null || service mariadb restart
    fermati "Il server non e' ripartito con la cifratura: impostazione annullata"
fi

echo "Cifratura attivata. Le tabelle gia' presenti vengono cifrate nei prossimi minuti."
echo "Copia della chiave: $copia"
echo "Togliere ora quel supporto e conservarlo in un luogo sicuro."
