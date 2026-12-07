#!/bin/bash
# Programma di installazione per Mac con processore Apple (arm64):
#   VERSIONE=3.0.1 bash packaging/macos/costruisci.sh
# Richiede Homebrew. Compila FabariaGest e il driver di MariaDB per Qt (quello di
# Homebrew non lo include), raccoglie le librerie e il server MariaDB e crea
# pacchetti/macos/FabariaGest-<versione>-macos-arm64.pkg
set -euo pipefail

VERSIONE=${VERSIONE:?indicare la versione, per esempio VERSIONE=3.0.1}
SERVER=${SERVER:-mariadb@12.3}

RADICE=$(cd "$(dirname "$0")/../.." && pwd)
LAVORO=$RADICE/build-macos
USCITA=$RADICE/pacchetti/macos
ARCH=$(uname -m)
rm -rf "$LAVORO"
mkdir -p "$LAVORO" "$USCITA"

brew install qt@5 "$SERVER" mariadb-connector-c openssl@3 dylibbundler ninja cmake
QT=$(brew --prefix qt@5)
CONNETTORE=$(brew --prefix mariadb-connector-c)
MARIADB=$(brew --prefix "$SERVER")

#----- programma
cmake -S "$RADICE" -B "$LAVORO/cmake" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)" \
      -DFABARIAGEST_VERSION="$VERSIONE" -DCMAKE_PREFIX_PATH="$QT" \
      -DCMAKE_INSTALL_PREFIX="$LAVORO/programma"
cmake --build "$LAVORO/cmake"
cmake --install "$LAVORO/cmake"

#----- driver di MariaDB, dai sorgenti di Qt della stessa versione
QT_VERSIONE=$("$QT/bin/qmake" -query QT_VERSION)
sorgenti=$LAVORO/qtbase.tar.xz
indirizzo=https://download.qt.io/archive/qt/5.15/$QT_VERSIONE/submodules/qtbase-everywhere-opensource-src-$QT_VERSIONE.tar.xz
curl -fsSL --retry 3 -o "$sorgenti" "$indirizzo"
attesa=$(curl -fsSL --retry 3 "$indirizzo.sha256" | awk '{print $1}')
echo "$attesa  $sorgenti" | shasum -a 256 -c -
mkdir -p "$LAVORO/qtbase"
tar -xf "$sorgenti" -C "$LAVORO/qtbase" --strip-components=1
(cd "$LAVORO/qtbase/src/plugins/sqldrivers" \
    && "$QT/bin/qmake" -- MYSQL_INCDIR="$CONNETTORE/include/mariadb" \
                          "MYSQL_LIBS=-L$CONNETTORE/lib -L$CONNETTORE/lib/mariadb -lmariadb" \
    && make sub-mysql -j"$(sysctl -n hw.ncpu)")
driver=$(find "$LAVORO/qtbase" -name libqsqlmysql.dylib | head -1)
[ -n "$driver" ]

#----- librerie sfuggite a macdeployqt
# Non copia quelle che una libreria richiama con un percorso relativo (per esempio
# libbrotlidec richiama libbrotlicommon): si aggiungono finche' non ne mancano
aggiungi_mancanti() {
    local contenuto=$1 nuove=1 file proprio dipendenza destinazione origine altra homebrew
    homebrew=$(brew --prefix)
    while [ $nuove = 1 ]; do
        nuove=0
        while IFS= read -r -d '' file; do
            # il nome che una libreria da' a se stessa non e' una dipendenza
            proprio=$(otool -D "$file" 2>/dev/null | sed -n '2p' || true)
            while IFS= read -r dipendenza; do
                [ "$dipendenza" != "$proprio" ] || continue
                case $dipendenza in
                    @rpath/*) destinazione=$contenuto/Frameworks/${dipendenza#@rpath/} ;;
                    @loader_path/*) destinazione=$(dirname "$file")/${dipendenza#@loader_path/} ;;
                    @executable_path/*) destinazione=$contenuto/MacOS/${dipendenza#@executable_path/} ;;
                    *) continue ;;
                esac
                [ ! -e "$destinazione" ] || continue
                # con @rpath la libreria puo' stare accanto a chi la richiama
                [[ $dipendenza != @rpath/* || ! -e $(dirname "$file")/${dipendenza#@rpath/} ]] || continue
                origine=$(find -L "$homebrew/lib" "$homebrew"/opt/*/lib -maxdepth 1 \
                          -name "$(basename "$dipendenza")" 2>/dev/null | sed -n '1p' || true)
                [ -n "$origine" ] || { echo "Manca $dipendenza, richiesta da $file" >&2; exit 1; }
                echo "Si aggiunge $origine, richiesta da $(basename "$file")"
                mkdir -p "$(dirname "$destinazione")"
                cp -L "$origine" "$destinazione"
                chmod u+w "$destinazione"
                install_name_tool -id "@rpath/$(basename "$destinazione")" "$destinazione"
                # quello che richiede a sua volta si cerca al giro successivo
                while IFS= read -r altra; do
                    install_name_tool -change "$altra" "@rpath/$(basename "$altra")" "$destinazione"
                done < <(otool -L "$destinazione" | awk -v h="$homebrew/" '/^[[:space:]]/ && index($1, h) == 1 {print $1}')
                nuove=1
            done < <(otool -L "$file" 2>/dev/null | awk '/^[[:space:]]/ && !/, weak/ {print $1}')
        done < <(find "$contenuto/Frameworks" "$contenuto/PlugIns" -type f \
                 \( -name '*.dylib' -o -name '*.so' -o -perm -u+x \) -print0)
    done
}

#----- le due applicazioni complete di librerie
completa() {
    local app=$1 contenuto=$1/Contents
    mkdir -p "$contenuto/PlugIns/sqldrivers" "$contenuto/PlugIns/mariadb"
    cp "$driver" "$contenuto/PlugIns/sqldrivers/"
    local aggiunte=("-executable=$contenuto/PlugIns/sqldrivers/libqsqlmysql.dylib")
    local modulo
    # moduli con cui il driver accede a MySQL
    for modulo in "$CONNETTORE"/lib/mariadb/plugin/*.so; do
        [ -f "$modulo" ] || continue
        cp -L "$modulo" "$contenuto/PlugIns/mariadb/"
        chmod u+w "$contenuto/PlugIns/mariadb/$(basename "$modulo")"
        aggiunte+=("-executable=$contenuto/PlugIns/mariadb/$(basename "$modulo")")
    done
    for modulo in "$contenuto"/PlugIns/*.dylib; do
        [ -f "$modulo" ] && aggiunte+=("-executable=$modulo")
    done
    "$QT/bin/macdeployqt" "$app" -qmldir="$RADICE/fabaria/qml" -libpath="$LAVORO/programma/lib" \
        -libpath="$CONNETTORE/lib" -libpath="$(brew --prefix)/lib" "${aggiunte[@]}"
    aggiungi_mancanti "$contenuto"
    # Dopo le modifiche serve di nuovo una firma, anche se anonima: prima ogni
    # libreria, poi l'applicazione
    find "$contenuto/Frameworks" "$contenuto/PlugIns" -type f \( -name '*.dylib' -o -name '*.so' \) -print0 \
        | while IFS= read -r -d '' modulo; do
            codesign --force --sign - "$modulo"
        done
    codesign --force --deep --sign - "$app"
}

app=$LAVORO/programma/FabariaGest.app
[ -d "$app" ]
mkdir -p "$app/Contents/PlugIns" "$app/Contents/Frameworks"
cp "$LAVORO"/programma/lib/*.dylib "$app/Contents/Frameworks/"
cp "$LAVORO"/programma/plugin/*.dylib "$app/Contents/PlugIns/"
completa "$app"
copie=$LAVORO/programma/backup_restore.app
[ -d "$copie" ]
completa "$copie"

#----- server MariaDB con le sue librerie, spostabile in /Library/FabariaGest
server=$LAVORO/server/Library/FabariaGest/mariadb
mkdir -p "$server/bin" "$server/lib/plugin" "$server/share"
programmi=(mariadbd mariadb mariadb-admin mariadb-dump mariadb-upgrade mariadb-check my_print_defaults resolveip)
da_correggere=()
for p in "${programmi[@]}"; do
    cp -L "$MARIADB/bin/$p" "$server/bin/$p"
    chmod u+w "$server/bin/$p"
    da_correggere+=(-x "$server/bin/$p")
done
cp -L "$MARIADB/bin/mariadb-install-db" "$server/bin/"
# mariadb-upgrade richiama il controllo delle tabelle con questo nome
ln -s mariadb-check "$server/bin/mysqlcheck"
# in Homebrew i file del server stanno in share/mysql, dove li cerca anche mariadb-install-db
cp -R "$MARIADB/share/mysql" "$server/share/"
[ -f "$server/share/mysql/mariadb_system_tables.sql" ]
cp "$MARIADB"/COPYING* "$server/" 2>/dev/null || true
# moduli del server: password ed25519 degli utenti e cifratura dei file
for modulo in auth_ed25519 file_key_management; do
    cp -L "$MARIADB/lib/plugin/$modulo.so" "$server/lib/plugin/"
    chmod u+w "$server/lib/plugin/$modulo.so"
    da_correggere+=(-x "$server/lib/plugin/$modulo.so")
done
# modulo con cui gli strumenti accedono a un server MySQL gia' presente
for modulo in "$MARIADB"/lib/plugin/caching_sha2_password.so "$CONNETTORE"/lib/mariadb/plugin/caching_sha2_password.so; do
    if [ -f "$modulo" ]; then
        cp -L "$modulo" "$server/lib/plugin/"
        chmod u+w "$server/lib/plugin/caching_sha2_password.so"
        da_correggere+=(-x "$server/lib/plugin/caching_sha2_password.so")
        break
    fi
done
dylibbundler -of -cd -b "${da_correggere[@]}" -d "$server/lib" -p @executable_path/../lib/ \
             -s "$(brew --prefix)/lib" < /dev/null
# anche i moduli .so, modificati, vanno firmati di nuovo
find "$server" -type f \( -name '*.dylib' -o -name '*.so' -o -perm -u+x \) -print0 | while IFS= read -r -d '' file; do
    file -b "$file" | grep -q Mach-O && codesign --force --sign - "$file"
done

#----- installatore
pacchetti=$LAVORO/pkg
mkdir -p "$pacchetti" "$LAVORO/applicazioni/Applications" "$LAVORO/script"/{programma,rete,database,client}
cp -R "$app" "$LAVORO/applicazioni/Applications/FabariaGest.app"
cp -R "$copie" "$LAVORO/applicazioni/Applications/FabariaGest - Copie di sicurezza.app"
cp "$RADICE/packaging/macos/configura-database.sh" "$RADICE/packaging/macos/disinstalla.sh" \
   "$RADICE/packaging/macos/cifra-database.sh" \
   "$LAVORO/server/Library/FabariaGest/"
chmod 755 "$LAVORO"/server/Library/FabariaGest/*.sh

# Una nuova installazione parte senza il consenso per la rete
printf '#!/bin/sh\nrm -f /Library/FabariaGest/rete\nexit 0\n' > "$LAVORO/script/programma/preinstall"
printf '#!/bin/sh\nmkdir -p /Library/FabariaGest && touch /Library/FabariaGest/rete\n# Se il database e\047 gia\047 configurato si aggiorna subito, altrimenti ci pensa il suo pacchetto\n[ -f /Library/FabariaGest/configurato ] && exec sh /Library/FabariaGest/configura-database.sh\nexit 0\n' \
    > "$LAVORO/script/rete/postinstall"
# Un Mac che era client e ora ha il database torna a usarlo; chi e' stato sempre locale non cambia nulla
printf '#!/bin/sh\nf=/Library/FabariaGest/collegamento.txt\ngrep -q "^modo=client" "$f" 2>/dev/null && printf "modo=locale\\n" > "$f"\nexec sh /Library/FabariaGest/configura-database.sh\n' \
    > "$LAVORO/script/database/postinstall"
# Un Mac che usa il database di un altro computer: il programma chiede i dati al primo avvio
printf '#!/bin/sh\nmkdir -p /Library/FabariaGest\nf=/Library/FabariaGest/collegamento.txt\ngrep -q "^modo=client" "$f" 2>/dev/null || { printf "modo=client\\n" > "$f"; chmod 644 "$f"; }\nexit 0\n' \
    > "$LAVORO/script/client/postinstall"
chmod 755 "$LAVORO"/script/*/*

# Elenco per gli aggiornamenti parziali: i percorsi partono da "/"; quello che sta in
# /Library/FabariaGest (server e script) richiede l'installatore
rm -rf "$RADICE/pacchetti/aggiornamento"
python3 "$RADICE/packaging/repository/elenco-aggiornamento.py" --versione "$VERSIONE" --sistema "macos-$ARCH" \
    --uscita "$RADICE/pacchetti/aggiornamento" --server Library/ "$LAVORO/applicazioni" "$LAVORO/server"

# Le applicazioni restano dove si installano, senza essere cercate altrove sul disco
pkgbuild --analyze --root "$LAVORO/applicazioni" "$LAVORO/componenti.plist"
i=0
while /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$LAVORO/componenti.plist" 2>/dev/null; do
    i=$((i+1))
done
pkgbuild --root "$LAVORO/applicazioni" --component-plist "$LAVORO/componenti.plist" \
         --scripts "$LAVORO/script/programma" --identifier it.codelinsoft.fabariagest --version "$VERSIONE" \
         --install-location / "$pacchetti/programma.pkg"
pkgbuild --root "$LAVORO/server" --identifier it.codelinsoft.fabariagest.mariadb --version "$VERSIONE" \
         --install-location / "$pacchetti/mariadb.pkg"
pkgbuild --nopayload --scripts "$LAVORO/script/rete" --identifier it.codelinsoft.fabariagest.rete \
         --version "$VERSIONE" "$pacchetti/rete.pkg"
pkgbuild --nopayload --scripts "$LAVORO/script/database" --identifier it.codelinsoft.fabariagest.database \
         --version "$VERSIONE" "$pacchetti/database.pkg"
pkgbuild --nopayload --scripts "$LAVORO/script/client" --identifier it.codelinsoft.fabariagest.client \
         --version "$VERSIONE" "$pacchetti/client.pkg"
sed -e "s/@VERSIONE@/$VERSIONE/g" -e "s/@ARCH@/$ARCH/g" "$RADICE/packaging/macos/distribuzione.xml" \
    > "$LAVORO/distribuzione.xml"
productbuild --distribution "$LAVORO/distribuzione.xml" --package-path "$pacchetti" \
             "$USCITA/FabariaGest-$VERSIONE-macos-$ARCH.pkg"
ls -l "$USCITA"
