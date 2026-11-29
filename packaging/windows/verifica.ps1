# Prova l'installatore appena creato su un computer di costruzione: installazione
# senza domande, servizio del database, avvio del programma che deve creare le
# tabelle, aggiornamento sopra la versione presente e rimozione.
$ErrorActionPreference = 'Stop'

$installatore = (Get-ChildItem pacchetti/windows/*.exe | Select-Object -First 1).FullName
$programma = Join-Path $env:ProgramFiles 'FabariaGest'
$registro = Join-Path $env:ProgramData 'FabariaGest\installazione.log'

# La prima prova parte da un computer senza server di database
Get-CimInstance Win32_Service | Where-Object { $_.PathName -match 'mysqld|mariadbd' } | ForEach-Object {
    Stop-Service -Name $_.Name -Force -ErrorAction SilentlyContinue
    & sc.exe delete $_.Name | Out-Null
}

function Esegui-Installatore([string[]]$altri) {
    $p = Start-Process $installatore -PassThru -Wait -ArgumentList `
        (@('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/LOG=setup.log') + $altri)
    if ($p.ExitCode -ne 0) { Get-Content setup.log -Tail 60; throw "installatore: codice $($p.ExitCode)" }
}

function Installa {
    Esegui-Installatore '/TASKS="database,database\rete"'
    $servizio = Get-Service -Name FabariaGestDB -ErrorAction SilentlyContinue
    if (-not $servizio -or $servizio.Status -ne 'Running') {
        Get-Content $registro -ErrorAction SilentlyContinue
        throw 'il servizio del database non è attivo'
    }
    if (Select-String -Path $registro -Pattern '^Errore:') { Get-Content $registro; throw 'preparazione del database' }
}

function Tabelle {
    $n = & (Join-Path $programma 'mariadb\bin\mariadb.exe') --no-defaults -h 127.0.0.1 -u fabaria -pfabaria -N -e `
        "select count(*) from information_schema.tables where table_schema='fabaria'"
    if ($LASTEXITCODE -ne 0) { throw 'il database non risponde' }
    [int]$n
}

Installa
if (-not (Test-Path (Join-Path $env:ProgramData 'FabariaGest\collegamento da altri computer.txt'))) {
    throw 'mancano i dati per il collegamento da altri computer'
}

# Il programma, al primo avvio, crea le tabelle da solo
function Avvia {
    $app = Start-Process (Join-Path $programma 'FabariaGest.exe') -WorkingDirectory $programma -PassThru
    Start-Sleep -Seconds 40
    if ($app.HasExited) { throw "il programma si è chiuso con il codice $($app.ExitCode)" }
    $n = Tabelle
    Stop-Process -Id $app.Id -Force
    if ($n -lt 60) { throw "il programma ha creato soltanto $n tabelle" }
    Write-Host "Programma avviato, tabelle create: $n"
    $n
}
$tabelle = Avvia

# Un aggiornamento conserva i dati
Installa
if ((Tabelle) -ne $tabelle) { throw 'dati persi con la reinstallazione' }

$p = Start-Process (Join-Path $programma 'unins000.exe') -PassThru -Wait -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES'
if ($p.ExitCode -ne 0) { throw 'rimozione non riuscita' }
Start-Sleep -Seconds 10
if (Get-Service -Name FabariaGestDB -ErrorAction SilentlyContinue) { throw 'il servizio non è stato rimosso' }
if (-not (Test-Path (Join-Path $env:ProgramData 'FabariaGest\database'))) { throw 'i dati dovevano restare' }

# Seconda prova: un server di database installato da altri, con la sua password.
# Si usa un secondo MariaDB come farebbe l'utente
$altro = 'C:\server-esistente'
$binari = (Resolve-Path 'build-windows\programma\mariadb\bin').Path
$segreta = 'Prova con \spazi e # segni 42!'
& (Join-Path $binari 'mariadb-install-db.exe') "--datadir=$altro" '--service=ServerEsistente' '--password=Provvisoria42!' '--port=3306'
if ($LASTEXITCODE -ne 0) { throw 'preparazione del server di prova' }
Start-Service ServerEsistente
$sql = ('localhost', '127.0.0.1', '::1' | ForEach-Object {
        "ALTER USER IF EXISTS 'root'@'$_' IDENTIFIED BY '$($segreta -replace '\\', '\\')';"
    }) -join ' '
$sql | & (Join-Path $binari 'mariadb.exe') --no-defaults -h localhost -u root '-pProvvisoria42!'
if ($LASTEXITCODE -ne 0) { throw 'password del server di prova' }
Stop-Service ServerEsistente

# Senza password l'installazione riesce e non tocca nulla
Esegui-Installatore '/TASKS="database"'
if (Get-Service -Name FabariaGestDB -ErrorAction SilentlyContinue) { throw 'è stato installato un secondo server' }
# Con la password viene creato il database sul server presente, anche se era fermo
Stop-Service ServerEsistente
Esegui-Installatore '/TASKS="database"', "/PASSWORDROOT=`"$segreta`""
if (Get-Service -Name FabariaGestDB -ErrorAction SilentlyContinue) { throw 'è stato installato un secondo server' }
if (Select-String -Path $registro -SimpleMatch 'Database di FabariaGest creato sul server presente' -Quiet) { }
else { Get-Content $registro -Tail 40; throw 'database non creato sul server presente' }
Avvia | Out-Null
Start-Process (Join-Path $programma 'unins000.exe') -Wait -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES'
if (-not (Get-Service -Name ServerEsistente -ErrorAction SilentlyContinue)) { throw 'il server esistente non va toccato' }
Write-Host 'Verifica superata'
