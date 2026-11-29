#!/bin/sh
# Prova il pacchetto in un contenitore pulito: lo installa con le sue dipendenze,
# prepara un database vuoto come farebbe un utente e avvia il programma, che deve
# creare le tabelle da solo.
#   docker run --rm -v "$PWD:/sorgenti:ro" -v "$PWD/pacchetti:/uscita:ro" \
#              debian:13 sh /sorgenti/packaging/linux/verifica.sh
set -eu
USCITA=${USCITA:-/uscita}

. /etc/os-release
case $ID in
    opensuse-tumbleweed) NOME=$ID ;;
    alpine) NOME=$ID-${VERSION_ID%.*} ;;
    arch)   NOME=arch ;;
    *)      NOME=$ID-$VERSION_ID ;;
esac
P=$USCITA/$NOME

case $ID in
    debian|ubuntu)
        export DEBIAN_FRONTEND=noninteractive
        echo 'Acquire::Retries "5";' > /etc/apt/apt.conf.d/80tentativi
        apt-get update -qq
        apt-get install -y -qq "$P"/*.deb mariadb-server >/dev/null ;;
    fedora)
        dnf install -y -q --nogpgcheck "$P"/*.rpm mariadb-server >/dev/null ;;
    mageia)
        dnf install -y -q --nogpgcheck "$P"/*.rpm mariadb >/dev/null ;;
    opensuse*)
        zypper -q --non-interactive --gpg-auto-import-keys install --allow-unsigned-rpm "$P"/*.rpm mariadb >/tmp/zypper.log 2>&1 \
            || { tail -30 /tmp/zypper.log; exit 1; } ;;
    arch)
        pacman -Syu --noconfirm >/dev/null
        pacman -U --noconfirm "$P"/*.pkg.tar.* >/dev/null
        pacman -S --noconfirm mariadb >/dev/null ;;
    alpine)
        apk add -q --allow-untrusted "$P"/*.apk mariadb ;;
esac

# Un server MariaDB di prova, soltanto dentro il contenitore
mariadb_install=$(command -v mariadb-install-db || command -v mysql_install_db)
server=$(command -v mariadbd || ls /usr/sbin/mariadbd /usr/libexec/mariadbd /usr/bin/mariadbd 2>/dev/null | head -1)
mkdir -p /tmp/db /run/mysqld /run/mariadb /var/lib/mysql
"$mariadb_install" --no-defaults --basedir=/usr --user=root --datadir=/tmp/db >/tmp/installazione.log 2>&1 \
    || { cat /tmp/installazione.log; exit 1; }
# Il programma si collega a "localhost": si usa il socket predefinito del client
socket=$(my_print_defaults client 2>/dev/null | sed -n 's/^--socket=//p' | head -1)
if [ -z "$socket" ]; then
    case $ID in
        debian|ubuntu) socket=/run/mysqld/mysqld.sock ;;
        arch) socket=/run/mysqld/mysqld.sock ;;
        alpine) socket=/run/mysqld/mysqld.sock ;;
        opensuse*) socket=/run/mysql/mysql.sock ;;
        *) socket=/var/lib/mysql/mysql.sock ;;
    esac
fi
mkdir -p "$(dirname "$socket")"
"$server" --no-defaults --user=root --datadir=/tmp/db --socket="$socket" --skip-networking >/tmp/server.log 2>&1 &
cliente=$(command -v mariadb || command -v mysql)
i=0
until "$cliente" --no-defaults -S "$socket" -u root -e 'select 1' >/dev/null 2>&1; do
    i=$((i+1)); [ $i -lt 60 ] || { cat /tmp/server.log; exit 1; }; sleep 1
done
"$cliente" --no-defaults -S "$socket" -u root -e "CREATE DATABASE fabaria CHARACTER SET utf8;
    CREATE USER 'fabaria'@'localhost' IDENTIFIED BY 'fabaria'; GRANT ALL ON fabaria.* TO 'fabaria'@'localhost'"

# CUPS_SERVER inesistente: la prova non puo' raggiungere nessuna stampante
mkdir -p /tmp/casa
stato=0
HOME=/tmp/casa QT_QPA_PLATFORM=offscreen CUPS_SERVER=127.0.0.1:1 MYSQL_UNIX_PORT="$socket" \
    timeout 25 fabaria >/tmp/programma.log 2>&1 || stato=$?
tabelle=$("$cliente" --no-defaults -S "$socket" -u root -N -e \
    "select count(*) from information_schema.tables where table_schema='fabaria'")
# Fermato dal limite di tempo, il comando timeout esce con 124; quello di Alpine con 143
[ "$stato" = 143 ] && stato=124
echo "uscita del programma: $stato (124 = era ancora aperto), tabelle create: $tabelle"
grep -iE "not installed|cannot load|driver not loaded|error while loading|symbol|is not a type|unavailable" \
    /tmp/programma.log && { echo "Problemi nel registro del programma"; exit 1; }
[ "$stato" = 124 ] && [ "$tabelle" -ge 60 ] || { cat /tmp/programma.log; exit 1; }
echo "Verifica superata su $NOME"
