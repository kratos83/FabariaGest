#!/usr/bin/env python3
# Elenco dei file installati da Windows o dal Mac, per gli aggiornamenti parziali:
#   python3 elenco-aggiornamento.py --versione 3.0.3 --sistema windows-x64 --uscita DIR \
#           [--server PREFISSO]... RADICE...
# Ogni RADICE contiene i file come verranno installati. In DIR/<sistema>/ si crea:
# - FabariaGest-<versione>-<sistema>-aggiornamento.txt, una riga per file:
#   "impronta dimensione categoria modo percorso" (p programma, s server o installazione,
#   l collegamento simbolico);
# - file/<impronta>: i file del programma compressi come li legge qUncompress di Qt.
# Il programma scarica soltanto i file cambiati; se cambia un file "s" o "l" usa
# l'installatore completo.
import argparse
import hashlib
import os
import stat
import struct
import zlib

parser = argparse.ArgumentParser()
parser.add_argument('--versione', required=True)
parser.add_argument('--sistema', required=True)
parser.add_argument('--uscita', required=True)
parser.add_argument('--server', action='append', default=[])
parser.add_argument('radici', nargs='+')
a = parser.parse_args()

cartella = os.path.join(a.uscita, a.sistema)
compressi = os.path.join(cartella, 'file')
os.makedirs(compressi, exist_ok=True)

righe = []
for radice in a.radici:
    for base, cartelle, file in os.walk(radice):
        cartelle.sort()
        # i collegamenti a cartelle si registrano, senza entrarci
        nomi = sorted(file + [c for c in cartelle if os.path.islink(os.path.join(base, c))])
        for nome in nomi:
            completo = os.path.join(base, nome)
            percorso = os.path.relpath(completo, radice).replace(os.sep, '/')
            info = os.lstat(completo)
            if stat.S_ISLNK(info.st_mode):
                destinazione = os.readlink(completo).encode('utf-8')
                righe.append('%s %d l - %s' % (hashlib.sha256(destinazione).hexdigest(), len(destinazione), percorso))
                continue
            with open(completo, 'rb') as f:
                dati = f.read()
            impronta = hashlib.sha256(dati).hexdigest()
            server = any(percorso.startswith(p) for p in a.server)
            modo = '755' if info.st_mode & stat.S_IXUSR else '644'
            righe.append('%s %d %s %s %s' % (impronta, len(dati), 's' if server else 'p', modo, percorso))
            if not server:
                destinazione = os.path.join(compressi, impronta)
                if not os.path.exists(destinazione):
                    with open(destinazione, 'wb') as f:
                        f.write(struct.pack('>I', len(dati)) + zlib.compress(dati, 9))

elenco = os.path.join(cartella, 'FabariaGest-%s-%s-aggiornamento.txt' % (a.versione, a.sistema))
with open(elenco, 'w', encoding='utf-8', newline='\n') as f:
    f.write('# FabariaGest %s %s\n' % (a.versione, a.sistema))
    f.write(''.join(r + '\n' for r in righe))
print('%s: %d file' % (elenco, len(righe)))
