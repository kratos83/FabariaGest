#!/bin/sh
# Costruisce il pacchetto della distribuzione in cui viene eseguito, di norma un
# contenitore:
#   docker run --rm -v "$PWD:/sorgenti:ro" -v "$PWD/pacchetti:/uscita" \
#              -e VERSIONE=3.0.1 debian:13 sh /sorgenti/packaging/linux/costruisci.sh
# Variabili: VERSIONE (obbligatoria), SORGENTI (/sorgenti), USCITA (/uscita),
# APK_PRIVATE_KEY (chiave con cui firmare i pacchetti Alpine; senza se ne crea
# una provvisoria).
set -eu

VERSIONE=${VERSIONE:?indicare la versione, per esempio VERSIONE=3.0.1}
SORGENTI=${SORGENTI:-/sorgenti}
USCITA=${USCITA:-/uscita}

. /etc/os-release
case $ID in
    debian|ubuntu) FAMIGLIA=deb;  NOME=$ID-$VERSION_ID ;;
    fedora)        FAMIGLIA=rpm;  NOME=$ID-$VERSION_ID ;;
    mageia)        FAMIGLIA=rpm;  NOME=$ID-$VERSION_ID ;;
    opensuse-leap) FAMIGLIA=rpm;  NOME=$ID-$VERSION_ID ;;
    opensuse-tumbleweed) FAMIGLIA=rpm; NOME=$ID ;;
    alpine)        FAMIGLIA=apk;  NOME=$ID-${VERSION_ID%.*} ;;
    arch)          FAMIGLIA=arch; NOME=arch ;;
    *) echo "Distribuzione non prevista: $ID" >&2; exit 1 ;;
esac
DEST=$USCITA/$NOME
mkdir -p "$DEST"

LAVORO=$(mktemp -d /tmp/fabaria.XXXXXX)
chmod 755 "$LAVORO"
# L'archivio dei sorgenti, uguale per tutte le distribuzioni
mkdir "$LAVORO/fabariagest-$VERSIONE"
(cd "$SORGENTI" && tar --exclude=./.git --exclude=./build --exclude=./pacchetti -cf - .) \
    | tar -xf - -C "$LAVORO/fabariagest-$VERSIONE"
tar -czf "$LAVORO/fabariagest-$VERSIONE.tar.gz" -C "$LAVORO" "fabariagest-$VERSIONE"

case $FAMIGLIA in
deb)
    export DEBIAN_FRONTEND=noninteractive
    echo 'Acquire::Retries "5";' > /etc/apt/apt.conf.d/80tentativi
    apt-get update -qq
    apt-get install -y -qq build-essential devscripts >/dev/null
    cd "$LAVORO/fabariagest-$VERSIONE"
    # La versione porta il nome della distribuzione: i file restano distinti
    { printf 'fabariagest (%s+%s%s) stable; urgency=medium\n\n  * Versione %s.\n\n' \
             "$VERSIONE" "$ID" "$VERSION_ID" "$VERSIONE"
      printf ' -- Angelo Scarna <angelo.scarna@codelinsoft.it>  %s\n\n' "$(date -R)"
      cat debian/changelog; } > "$LAVORO/changelog"
    cp "$LAVORO/changelog" debian/changelog
    apt-get build-dep -y -qq ./ >/dev/null
    DEB_BUILD_OPTIONS="parallel=$(nproc) noautodbgsym" dpkg-buildpackage -us -uc -b
    cp "$LAVORO"/*.deb "$DEST"/
    ;;
rpm)
    case $ID in
        fedora)    installa="dnf install -y -q" ;;
        mageia)    installa="dnf install -y -q" ;;
        opensuse*) installa="zypper --non-interactive --gpg-auto-import-keys install --no-recommends" ;;
    esac
    $installa rpm-build tar gzip >/dev/null
    spec=$LAVORO/fabariagest-$VERSIONE/packaging/rpm/fabariagest.spec
    rpmspec -q --define "versione $VERSIONE" --buildrequires "$spec" > "$LAVORO/dipendenze"
    # una dipendenza per riga: alcune contengono parentesi
    tr '\n' '\0' < "$LAVORO/dipendenze" | xargs -0 $installa >/dev/null
    # openSUSE non aggiunge da sola il nome della distribuzione
    case $ID in
        opensuse*) dist=".${NOME}" ; dist=$(echo "$dist" | tr '-' '_') ;;
        *) dist= ;;
    esac
    mkdir -p "$LAVORO/rpm/SOURCES"
    cp "$LAVORO/fabariagest-$VERSIONE.tar.gz" "$LAVORO/rpm/SOURCES/"
    rpmbuild -bb --define "_topdir $LAVORO/rpm" --define "versione $VERSIONE" \
             ${dist:+--define "dist $dist"} "$spec"
    cp "$LAVORO"/rpm/RPMS/*/*.rpm "$DEST"/
    ;;
arch)
    pacman -Syu --noconfirm --needed base-devel >/dev/null
    id costruttore >/dev/null 2>&1 || useradd -m costruttore
    # le dipendenze del PKGBUILD
    pacman -S --noconfirm --needed qt5-base qt5-declarative qt5-svg mariadb-libs mariadb-clients openssl unzip cmake qt5-tools >/dev/null
    mkdir "$LAVORO/arch"
    cp "$LAVORO/fabariagest-$VERSIONE/packaging/arch/PKGBUILD" "$LAVORO/fabariagest-$VERSIONE.tar.gz" "$LAVORO/arch/"
    chown -R costruttore "$LAVORO/arch"
    su costruttore -c "cd '$LAVORO/arch' && VERSIONE='$VERSIONE' makepkg --noconfirm"
    cp "$LAVORO"/arch/*.pkg.tar.* "$DEST"/
    ;;
apk)
    apk add -q alpine-sdk sudo
    id costruttore >/dev/null 2>&1 || adduser -D costruttore
    addgroup costruttore abuild
    echo 'costruttore ALL=(ALL) NOPASSWD: ALL' > /etc/sudoers.d/costruttore
    mkdir -p "$LAVORO/alpine/fabariagest" "$LAVORO/repo" /home/costruttore/.abuild
    sed "s/@VERSIONE@/$VERSIONE/" "$LAVORO/fabariagest-$VERSIONE/packaging/alpine/APKBUILD" \
        > "$LAVORO/alpine/fabariagest/APKBUILD"
    cp "$LAVORO/fabariagest-$VERSIONE.tar.gz" "$LAVORO/alpine/fabariagest/"
    chown -R costruttore "$LAVORO/alpine" "$LAVORO/repo" /home/costruttore/.abuild
    if [ -n "${APK_PRIVATE_KEY:-}" ]; then
        chiave=/home/costruttore/.abuild/fabariagest.rsa
        (umask 077; printf '%s\n' "$APK_PRIVATE_KEY" > "$chiave")
        openssl rsa -in "$chiave" -pubout -out "$chiave.pub" 2>/dev/null
        chown costruttore "$chiave" "$chiave.pub"
        echo "PACKAGER_PRIVKEY=$chiave" > /home/costruttore/.abuild/abuild.conf
        chown costruttore /home/costruttore/.abuild/abuild.conf
        cp "$chiave.pub" /etc/apk/keys/
    else
        su costruttore -c 'abuild-keygen -a -n' >/dev/null 2>&1
        cp /home/costruttore/.abuild/*.rsa.pub /etc/apk/keys/
    fi
    su costruttore -c "cd '$LAVORO/alpine/fabariagest' && abuild checksum && REPODEST='$LAVORO/repo' abuild -r"
    cp "$LAVORO"/repo/*/*/*.apk "$DEST"/
    ;;
esac

rm -rf "$LAVORO"
echo "Pacchetti per $NOME:"
ls -l "$DEST"
