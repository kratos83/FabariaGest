#!/bin/sh
# Rimuove FabariaGest e il servizio del database, conservando i dati:
#   sudo sh /Library/FabariaGest/disinstalla.sh
set -eu
[ "$(id -u)" = 0 ] || { echo "Eseguire con sudo" >&2; exit 1; }
BASE=/Library/FabariaGest
PLIST=/Library/LaunchDaemons/it.codelinsoft.fabariagest.mariadb.plist
launchctl bootout system "$PLIST" >/dev/null 2>&1 || true
rm -f "$PLIST" "$BASE/rete" "$BASE/configurato" "$BASE/collegamento.txt"
rm -rf "/Applications/FabariaGest.app" "/Applications/FabariaGest - Copie di sicurezza.app" "$BASE/mariadb"
for id in it.codelinsoft.fabariagest it.codelinsoft.fabariagest.mariadb it.codelinsoft.fabariagest.rete \
          it.codelinsoft.fabariagest.database; do
    pkgutil --forget "$id" >/dev/null 2>&1 || true
done
echo "FabariaGest rimosso. I dati restano in $BASE/database"
