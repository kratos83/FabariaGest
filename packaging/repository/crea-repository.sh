#!/bin/sh
# Crea i repository da cui i computer Linux ricevono gli aggiornamenti, pronti per
# GitHub Pages. Si esegue su un computer con Docker:
#   sh packaging/repository/crea-repository.sh pacchetti sito https://utente.github.io/FabariaGest
# "pacchetti" contiene una cartella per distribuzione (debian-13, fedora-45, ...).
# Variabili: GPG_PRIVATE_KEY (chiave privata in formato testo, senza password),
# APK_PRIVATE_KEY (chiave RSA con cui sono stati firmati i pacchetti Alpine).
set -eu

PACCHETTI=$(cd "$1" && pwd)
mkdir -p "$2"
SITO=$(cd "$2" && pwd)
INDIRIZZO=${3%/}
QUI=$(cd "$(dirname "$0")" && pwd)
: "${GPG_PRIVATE_KEY:?manca la chiave GPG}"

presenti() { find "$PACCHETTI" -mindepth 1 -maxdepth 1 -type d -name "$1" | sort; }

nel_contenitore() {
    immagine=$1; script=$2
    docker run --rm -e GPG_PRIVATE_KEY -e APK_PRIVATE_KEY -e INDIRIZZO="$INDIRIZZO" \
        -e PROPRIETARIO="$(id -u):$(id -g)" \
        -v "$PACCHETTI:/pacchetti:ro" -v "$SITO:/sito" -v "$QUI:/script:ro" "$immagine" sh "/script/$script"
}

if [ -n "$(presenti 'debian-*')$(presenti 'ubuntu-*')$(presenti 'fedora-*')$(presenti 'mageia-*')$(presenti 'opensuse-*')" ]; then
    nel_contenitore ubuntu:24.04 deb-rpm.sh
fi
if [ -n "$(presenti arch)" ]; then
    nel_contenitore archlinux:latest arch.sh
fi
if [ -n "$(presenti 'alpine-*')" ]; then
    : "${APK_PRIVATE_KEY:?manca la chiave dei pacchetti Alpine}"
    nel_contenitore alpine:3.24 alpine.sh
fi

sh "$QUI/pagina.sh" "$SITO" "$INDIRIZZO"
