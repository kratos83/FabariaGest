#!/bin/sh
# Repository di apk per ogni versione di Alpine, con l'indice firmato.
set -eu
apk add -q abuild openssl
# I computer riconoscono la chiave dal nome del file
(umask 077; printf '%s\n' "$APK_PRIVATE_KEY" > /tmp/fabariagest.rsa)
openssl rsa -in /tmp/fabariagest.rsa -pubout -out /sito/fabariagest.rsa.pub 2>/dev/null
cp /sito/fabariagest.rsa.pub /etc/apk/keys/
cp /sito/fabariagest.rsa.pub /tmp/

for origine in /pacchetti/alpine-*; do
    [ -d "$origine" ] || continue
    versione=${origine##*alpine-}
    d=/sito/alpine/$versione/x86_64
    mkdir -p "$d"
    for p in "$origine"/*.apk; do
        # Il nome con cui apk cerca il file e' quello del pacchetto
        cp "$p" "$d/$(basename "$p" | sed "s/^alpine-$versione-//")"
    done
    apk index -q -o "$d/APKINDEX.tar.gz" "$d"/*.apk
    abuild-sign -q -k /tmp/fabariagest.rsa -p /tmp/fabariagest.rsa.pub "$d/APKINDEX.tar.gz"
done
chown -R "$PROPRIETARIO" /sito
