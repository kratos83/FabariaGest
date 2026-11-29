#!/bin/sh
# Repository apt (Debian, Ubuntu) e rpm (Fedora, Mageia, openSUSE), firmati.
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq apt-utils createrepo-c rpm gnupg >/dev/null

export GNUPGHOME=$(mktemp -d)
printf '%s\n' "$GPG_PRIVATE_KEY" | gpg --batch --quiet --import
CHIAVE=$(gpg --list-secret-keys --with-colons | awk -F: '/^fpr/ {print $10; exit}')
gpg --armor --export "$CHIAVE" > /sito/fabariagest.asc

for origine in /pacchetti/debian-* /pacchetti/ubuntu-*; do
    [ -d "$origine" ] || continue
    nome=$(basename "$origine")
    d=/sito/deb/$nome
    mkdir -p "$d"
    cp "$origine"/*.deb "$d/"
    (cd "$d"
     apt-ftparchive packages . > Packages
     gzip -9kf Packages
     apt-ftparchive -o APT::FTPArchive::Release::Origin=FabariaGest \
                    -o APT::FTPArchive::Release::Label=FabariaGest \
                    -o APT::FTPArchive::Release::Suite=stable release . > /tmp/Release
     mv /tmp/Release Release
     gpg --batch --yes -u "$CHIAVE" --clearsign -o InRelease Release
     gpg --batch --yes -u "$CHIAVE" --armor --detach-sign -o Release.gpg Release)
    printf 'Types: deb\nURIs: %s/deb/%s/\nSuites: ./\nSigned-By: /etc/apt/keyrings/fabariagest.asc\n' \
           "$INDIRIZZO" "$nome" > "$d/fabariagest.sources"
done

for origine in /pacchetti/fedora-* /pacchetti/mageia-* /pacchetti/opensuse-*; do
    [ -d "$origine" ] || continue
    nome=$(basename "$origine")
    d=/sito/rpm/$nome
    mkdir -p "$d"
    cp "$origine"/*.rpm "$d/"
    rpmsign --define "_gpg_name $CHIAVE" --define "__gpg /usr/bin/gpg" --addsign "$d"/*.rpm >/dev/null
    # Un formato dell'indice che leggono anche le versioni meno recenti
    createrepo_c --general-compress-type=gz "$d" >/dev/null
    gpg --batch --yes -u "$CHIAVE" --armor --detach-sign -o "$d/repodata/repomd.xml.asc" "$d/repodata/repomd.xml"
    cat > "$d/fabariagest.repo" <<CONF
[fabariagest]
name=FabariaGest
baseurl=$INDIRIZZO/rpm/$nome/
enabled=1
gpgcheck=1
repo_gpgcheck=1
gpgkey=$INDIRIZZO/fabariagest.asc
CONF
done
chown -R "$PROPRIETARIO" /sito
