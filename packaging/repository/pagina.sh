#!/bin/sh
# La pagina con le istruzioni, nella radice del sito dei repository.
set -eu
SITO=$1
I=$2
esc() { sed 's/&/\&amp;/g; s/</\&lt;/g; s/>/\&gt;/g'; }

sezione() {
    printf '<h2>%s</h2>\n<pre>' "$1"
    esc
    printf '</pre>\n'
}

{
cat <<HTML
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FabariaGest - installazione e aggiornamenti</title>
<style>
body { font-family: sans-serif; max-width: 52rem; margin: 2rem auto; padding: 0 1rem; line-height: 1.5; }
pre { background: #f2f2f2; color: #111; padding: .8rem; overflow-x: auto; border-radius: 6px; }
@media (prefers-color-scheme: dark) { body { background: #151515; color: #ddd; } pre { background: #242424; color: #eee; } a { color: #8ab4f8; } }
</style>
</head>
<body>
<h1>FabariaGest</h1>
<p>Dopo aver aggiunto il repository, gli aggiornamenti arrivano insieme a quelli del sistema.
Per Windows e Mac si scarica l'installatore dalle
<a href="https://github.com/kratos83/FabariaGest/releases/latest">pubblicazioni su GitHub</a>.</p>
<p>Sul computer che conserva i dati va installato anche il server MariaDB.</p>
HTML
for d in "$SITO"/deb/*/; do
    [ -d "$d" ] || continue
    n=$(basename "$d")
    sezione "$n" <<TESTO
sudo install -d /etc/apt/keyrings
sudo wget -qO /etc/apt/keyrings/fabariagest.asc $I/fabariagest.asc
sudo wget -qO /etc/apt/sources.list.d/fabariagest.sources $I/deb/$n/fabariagest.sources
sudo apt update
sudo apt install fabariagest
TESTO
done
for d in "$SITO"/rpm/*/; do
    [ -d "$d" ] || continue
    n=$(basename "$d")
    case $n in
        opensuse*) sezione "$n" <<TESTO
sudo zypper addrepo $I/rpm/$n/fabariagest.repo
sudo zypper refresh
sudo zypper install fabariagest
TESTO
        ;;
        *) sezione "$n" <<TESTO
sudo curl -fsSL -o /etc/yum.repos.d/fabariagest.repo $I/rpm/$n/fabariagest.repo
sudo dnf install fabariagest
TESTO
        ;;
    esac
done
if [ -d "$SITO/arch" ]; then
    sezione "Arch Linux" <<TESTO
curl -fsSL $I/fabariagest.asc | sudo pacman-key --add -
sudo pacman-key --lsign-key \$(curl -fsSL $I/fabariagest.asc | gpg --show-keys --with-colons | awk -F: '/^fpr/{print \$10; exit}')
printf '\n[fabariagest]\nServer = $I/arch/\$arch\n' | sudo tee -a /etc/pacman.conf
sudo pacman -Syu fabariagest
TESTO
fi
for d in "$SITO"/alpine/*/; do
    [ -d "$d" ] || continue
    n=$(basename "$d")
    sezione "Alpine $n" <<TESTO
wget -qO /etc/apk/keys/fabariagest.rsa.pub $I/fabariagest.rsa.pub
echo $I/alpine/$n >> /etc/apk/repositories
apk update
apk add fabariagest
TESTO
done
echo '</body></html>'
} > "$SITO/index.html"
# Il sito si pubblica cosi' com'e'
touch "$SITO/.nojekyll"
