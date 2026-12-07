#!/bin/sh
# Programma di installazione per Windows. Si esegue in una shell MSYS2 UCRT64:
#   VERSIONE=3.0.1 sh packaging/windows/costruisci.sh
# Compila FabariaGest, raccoglie le librerie, scarica MariaDB e, con Inno Setup,
# crea pacchetti/windows/FabariaGest-<versione>-windows-x64.exe
set -eu

VERSIONE=${VERSIONE:?indicare la versione, per esempio VERSIONE=3.0.1}
# Il server MariaDB incluso: versione a lungo supporto e impronta del file
MARIADB=${MARIADB:-12.3.4}
MARIADB_SHA256=${MARIADB_SHA256:-178020ae8ff7d0caf77b5a3ad7e33e574e13001352d31b02503f97224e4b1f77}

RADICE=$(cd "$(dirname "$0")/../.." && pwd)
LAVORO=$RADICE/build-windows
PIENO=$LAVORO/programma
USCITA=$RADICE/pacchetti/windows
rm -rf "$LAVORO"
mkdir -p "$PIENO" "$USCITA"

cmake -S "$RADICE" -B "$LAVORO/cmake" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DFABARIAGEST_VERSION="$VERSIONE" -DCMAKE_INSTALL_PREFIX="$PIENO"
cmake --build "$LAVORO/cmake"
cmake --install "$LAVORO/cmake"
# Il programma per le copie di sicurezza
[ -f "$PIENO/backup_restore.exe" ]

#----- librerie di Qt
windeployqt=$(command -v windeployqt-qt5 || command -v windeployqt)
# Senza ANGLE: il programma non usa OpenGL e in MSYS2 e' un pacchetto a parte
for eseguibile in "$PIENO"/*.exe "$PIENO"/plugin/*.dll "$PIENO"/lib*_fabaria*.dll; do
    [ -f "$eseguibile" ] || continue
    "$windeployqt" --release --no-translations --no-angle --compiler-runtime \
        --qmldir "$RADICE/fabaria/qml" --dir "$PIENO" "$eseguibile" >/dev/null
done
# Serve soltanto il driver di MariaDB: gli altri richiederebbero altri server
mkdir -p "$PIENO/sqldrivers"
find "$PIENO/sqldrivers" -type f ! -name 'qsqlmysql.dll' -delete
[ -f "$PIENO/sqldrivers/qsqlmysql.dll" ] \
    || cp "$MINGW_PREFIX/share/qt5/plugins/sqldrivers/qsqlmysql.dll" "$PIENO/sqldrivers/"
# Connessioni cifrate per gli aggiornamenti: Qt carica OpenSSL mentre gira
cp "$MINGW_PREFIX"/bin/libssl-*.dll "$MINGW_PREFIX"/bin/libcrypto-*.dll "$PIENO"/

# Moduli di accesso del driver, per esempio quello delle password ed25519
for modulo in "$MINGW_PREFIX"/lib/mariadb/plugin/*.dll; do
    [ -f "$modulo" ] || continue
    mkdir -p "$PIENO/moduli_mariadb"
    cp "$modulo" "$PIENO/moduli_mariadb/"
done

#----- librerie del compilatore e di terze parti, finche' non ne mancano
while :; do
    nuove=0
    for libreria in $(find "$PIENO" -name '*.exe' -o -name '*.dll' | xargs ldd 2>/dev/null \
                      | awk -v p="$MINGW_PREFIX/bin/" '$2 == "=>" && index($3, p) == 1 {print $3}' | sort -u); do
        if [ ! -f "$PIENO/$(basename "$libreria")" ]; then
            cp "$libreria" "$PIENO"/
            nuove=1
        fi
    done
    [ $nuove = 1 ] || break
done

#----- server e strumenti MariaDB
zip=$LAVORO/mariadb.zip
curl -fsSL --retry 3 -o "$zip" \
     "https://archive.mariadb.org/mariadb-$MARIADB/winx64-packages/mariadb-$MARIADB-winx64.zip"
echo "$MARIADB_SHA256  $zip" | sha256sum -c -
unzip -q "$zip" -d "$LAVORO/mariadb"
origine=$LAVORO/mariadb/mariadb-$MARIADB-winx64
mkdir -p "$PIENO/mariadb"
cp -r "$origine/bin" "$origine/lib" "$origine/share" "$PIENO/mariadb/"
cp "$origine"/COPYING* "$origine"/README* "$origine"/THIRDPARTY* "$PIENO/mariadb/" 2>/dev/null || true
# Quello che serve soltanto a chi programma
find "$PIENO/mariadb" -name '*.pdb' -delete
find "$PIENO/mariadb/lib" -maxdepth 1 -name '*.lib' -delete

#----- programma di installazione
mkdir -p "$PIENO/setup"
cp "$RADICE/packaging/windows/configura-database.ps1" "$RADICE/packaging/windows/cifra-database.ps1" "$PIENO/setup/"
# Elenco per gli aggiornamenti parziali: server e script di installazione richiedono l'installatore
rm -rf "$RADICE/pacchetti/aggiornamento"
python3 "$RADICE/packaging/repository/elenco-aggiornamento.py" --versione "$VERSIONE" --sistema windows-x64 \
    --uscita "$RADICE/pacchetti/aggiornamento" --server mariadb/ --server setup/ "$PIENO"
iscc=$(command -v iscc || echo "/c/Program Files (x86)/Inno Setup 6/ISCC.exe")
MSYS2_ARG_CONV_EXCL='*' "$iscc" "/DVersione=$VERSIONE" \
    "/DProgramma=$(cygpath -w "$PIENO")" "/DUscita=$(cygpath -w "$USCITA")" \
    "$(cygpath -w "$RADICE/packaging/windows/fabariagest.iss")"
ls -l "$USCITA"
