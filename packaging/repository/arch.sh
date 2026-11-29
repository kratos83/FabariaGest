#!/bin/sh
# Repository di pacman, firmato. GitHub Pages non conserva i collegamenti
# simbolici creati da repo-add: i file si copiano.
set -eu
export GNUPGHOME=$(mktemp -d)
chmod 700 "$GNUPGHOME"
printf '%s\n' "$GPG_PRIVATE_KEY" | gpg --batch --quiet --import
CHIAVE=$(gpg --list-secret-keys --with-colons | awk -F: '/^fpr/ {print $10; exit}')
gpg --armor --export "$CHIAVE" > /sito/fabariagest.asc

d=/sito/arch/x86_64
mkdir -p "$d"
cp /pacchetti/arch/*.pkg.tar.* "$d/"
cd "$d"
for p in *.pkg.tar.zst *.pkg.tar.xz; do
    [ -f "$p" ] || continue
    gpg --batch --yes -u "$CHIAVE" --detach-sign "$p"
    repo-add --sign --key "$CHIAVE" fabariagest.db.tar.gz "$p" >/dev/null
done
for f in db files; do
    rm -f "fabariagest.$f" "fabariagest.$f.sig"
    cp "fabariagest.$f.tar.gz" "fabariagest.$f"
    cp "fabariagest.$f.tar.gz.sig" "fabariagest.$f.sig"
done
rm -f ./*.old ./*.old.sig
chown -R "$PROPRIETARIO" /sito
