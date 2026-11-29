#!/bin/sh
# Crea le due chiavi con cui si firmano i repository. Si esegue una sola volta,
# sul proprio computer; servono gpg e openssl.
#   sh packaging/repository/crea-chiavi.sh CARTELLA
# Le chiavi private vanno copiate nei "secrets" del progetto su GitHub e
# conservate in un luogo sicuro: senza di esse i computer gia' configurati non
# accettano piu' gli aggiornamenti. Non vanno mai messe nel repository.
set -eu
DEST=${1:?indicare la cartella in cui creare le chiavi, fuori dal progetto}
mkdir -p "$DEST"
chmod 700 "$DEST"
[ ! -e "$DEST/gpg-privata.asc" ] || { echo "In $DEST le chiavi esistono gia'" >&2; exit 1; }
umask 077

casa=$(mktemp -d)
trap 'rm -rf "$casa"' EXIT
GNUPGHOME=$casa gpg --batch --quiet --pinentry-mode loopback --passphrase '' \
    --quick-generate-key "FabariaGest (firma dei pacchetti)" rsa4096 sign never
GNUPGHOME=$casa gpg --batch --armor --pinentry-mode loopback --passphrase '' --export-secret-keys > "$DEST/gpg-privata.asc"
openssl genrsa -out "$DEST/apk-privata.rsa" 4096 2>/dev/null

cat <<FINE
Chiavi create in $DEST
Su GitHub: Settings -> Secrets and variables -> Actions -> New repository secret
  GPG_PRIVATE_KEY  = contenuto di $DEST/gpg-privata.asc
  APK_PRIVATE_KEY  = contenuto di $DEST/apk-privata.rsa
Con il comando gh, dalla cartella del progetto:
  gh secret set GPG_PRIVATE_KEY < "$DEST/gpg-privata.asc"
  gh secret set APK_PRIVATE_KEY < "$DEST/apk-privata.rsa"
FINE
