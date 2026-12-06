# Prepara il database di FabariaGest. Lo esegue il programma di installazione,
# con i permessi di amministratore. Si può ripetere: i dati esistenti si conservano.
# - Se sul computer ci sono già MariaDB o MySQL si crea soltanto il database di
#   FabariaGest su quel server, senza cambiarne le impostazioni.
# - Altrimenti si installa il server incluso, come servizio di Windows.
# Uscita: 0 fatto; 2 server esistente, serve la password di root; 4 server
# esistente, configurazione non riuscita; 5 fatto, ma il server non usa la porta
# 3306; 1 errore.
param(
    [Parameter(Mandatory = $true)][string]$Cartella,
    [switch]$Rete,
    [switch]$Rimuovi,
    # File con la password di root di un server esistente
    [string]$FilePassword
)

$ErrorActionPreference = 'Stop'
$servizio = 'FabariaGestDB'
$regola = 'FabariaGest database'
$porta = 3306
$dati = Join-Path $env:ProgramData 'FabariaGest'
$database = Join-Path $dati 'database'
$fileRoot = Join-Path $dati 'root.txt'
$fileRete = Join-Path $dati 'collegamento da altri computer.txt'
$bin = Join-Path $Cartella 'mariadb\bin'

New-Item -ItemType Directory -Force -Path $dati | Out-Null
Start-Transcript -Path (Join-Path $dati 'installazione.log') -Append | Out-Null

function Esegui([string]$programma, [string[]]$argomenti) {
    & $programma @argomenti
    if ($LASTEXITCODE -ne 0) { throw "$programma terminato con il codice $LASTEXITCODE" }
}

function Casuale([int]$lunghezza) {
    $alfabeto = 'ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnpqrstuvwxyz23456789'
    $byte = New-Object byte[] $lunghezza
    [System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($byte)
    -join ($byte | ForEach-Object { $alfabeto[$_ % $alfabeto.Length] })
}

function Scrivi([string]$file, [string[]]$righe) {
    [System.IO.File]::WriteAllLines($file, $righe, (New-Object System.Text.UTF8Encoding($false)))
}

# Scrive in un file di opzioni i dati di accesso: la password non compare sulla riga di comando
function Accesso([string]$utente, [string]$password, [int]$suPorta) {
    $file = Join-Path $env:TEMP "fabariagest-$([guid]::NewGuid()).cnf"
    $protetta = $password -replace '\\', '\\' -replace '"', '\"'
    Scrivi $file @('[client]', "user=$utente", "password=`"$protetta`"", 'host=127.0.0.1', "port=$suPorta")
    $file
}

# Esegue i comandi SQL; restituisce $true se riescono
function Sql([string]$accesso, [string]$comandi) {
    # Un messaggio di errore del client non deve interrompere lo script
    $ErrorActionPreference = 'Continue'
    $cliente = Join-Path $bin 'mariadb.exe'
    $moduli = Join-Path $Cartella 'mariadb\lib\plugin'
    $comandi | & $cliente "--defaults-extra-file=$accesso" "--plugin-dir=$moduli" 2>&1 | Out-Host
    $LASTEXITCODE -eq 0
}

function Risponde([string]$accesso) {
    $ErrorActionPreference = 'Continue'
    & (Join-Path $bin 'mariadb-admin.exe') "--defaults-extra-file=$accesso" ping 2>&1 | Out-Null
    $LASTEXITCODE -eq 0
}

# L'utente con cui il programma si collega da questo computer e, se richiesto,
# quello degli altri computer. Comandi validi sia per MariaDB sia per MySQL
function Comandi {
    $comandi = @('CREATE DATABASE IF NOT EXISTS fabaria CHARACTER SET utf8 COLLATE utf8_general_ci;')
    foreach ($da in 'localhost', '127.0.0.1', '::1') {
        $comandi += "CREATE USER IF NOT EXISTS 'fabaria'@'$da' IDENTIFIED BY 'fabaria';"
        $comandi += "ALTER USER 'fabaria'@'$da' IDENTIFIED BY 'fabaria';"
        $comandi += "GRANT ALL PRIVILEGES ON fabaria.* TO 'fabaria'@'$da';"
    }
    if ($Rete) {
        # Dagli altri computer serve una password propria, non quella locale
        $script:segreta = $null
        if (Test-Path $fileRete) {
            $trovata = Select-String -Path $fileRete -Pattern '^Password: (\S+)'
            if ($trovata) { $script:segreta = $trovata.Matches[0].Groups[1].Value }
        }
        if (-not $script:segreta) { $script:segreta = "Fg-$(Casuale 16)" }
        $comandi += "CREATE USER IF NOT EXISTS 'fabaria_rete'@'%' IDENTIFIED BY '$script:segreta';"
        $comandi += "ALTER USER 'fabaria_rete'@'%' IDENTIFIED BY '$script:segreta';"
        $comandi += "GRANT ALL PRIVILEGES ON fabaria.* TO 'fabaria_rete'@'%';"
        # Da MariaDB 11.4 il server cifra da solo i collegamenti: alle altre postazioni lo si richiede.
        # La parte nel commento la eseguono soltanto quei server
        $comandi += "SET @fg := 'DO 0' /*M!110400 , @fg := IF(@@have_ssl = 'YES', 'ALTER USER ''fabaria_rete''@''%'' REQUIRE SSL', 'DO 0') */;"
        $comandi += 'PREPARE fg FROM @fg;', 'EXECUTE fg;', 'DEALLOCATE PREPARE fg;'
    }
    else {
        $comandi += "DROP USER IF EXISTS 'fabaria_rete'@'%';"
    }
    $comandi -join "`n"
}

function DatiRete([int]$suPorta, [string]$nota) {
    $indirizzi = @(Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue |
        Where-Object { $_.IPAddress -notmatch '^(127\.|169\.254\.)' } | ForEach-Object { $_.IPAddress })
    $righe = @(
        'Dati da inserire sugli altri computer: nel programma di installazione si sceglie "Client" e si scrivono questi dati;',
        'se FabariaGest è già installato, in Strumenti > Preferenze > Database.', '',
        "Indirizzo: $($indirizzi -join ' oppure ')   (nome del computer: $env:COMPUTERNAME)",
        "Porta: $suPorta", 'Nome del database: fabaria', 'Utente: fabaria_rete', "Password: $script:segreta", '',
        'Il collegamento è cifrato: sugli altri computer serve FabariaGest 3.0.2 o successivo.')
    if ($nota) { $righe += @('', $nota) }
    Scrivi $fileRete $righe
}

# MariaDB o MySQL già presenti su questo computer: si crea soltanto il database.
# Restituisce il codice di uscita
function ConfiguraEsistente($servizi) {
    foreach ($s in $servizi) {
        if ($s.State -ne 'Running') {
            Write-Host "Avvio del servizio $($s.Name)"
            Start-Service -Name $s.Name -ErrorAction SilentlyContinue
        }
    }
    # La porta è quella su cui ascolta il processo del server
    $suPorta = $porta
    $processi = @(Get-Process -Name mysqld, mariadbd -ErrorAction SilentlyContinue | ForEach-Object { $_.Id })
    $ascolti = @()
    for ($i = 0; $i -lt 30 -and -not $ascolti; $i++) {
        $ascolti = @(Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue |
            Where-Object { $_.LocalPort -eq $porta -or $processi -contains $_.OwningProcess })
        if (-not $ascolti) { Start-Sleep -Seconds 1 }
    }
    if ($ascolti -and -not ($ascolti | Where-Object { $_.LocalPort -eq $porta })) {
        # MySQL apre anche la porta 33060, riservata a un altro protocollo
        $suPorta = ($ascolti | Where-Object { $_.LocalPort -ne 33060 } | Sort-Object LocalPort |
            Select-Object -First 1).LocalPort
    }

    # Già configurato in precedenza: non serve altro
    $accesso = Accesso 'fabaria' 'fabaria' $suPorta
    try {
        if (-not $Rete -and (Sql $accesso 'USE fabaria;')) {
            Write-Host 'Il database di FabariaGest è già configurato'
            if ($suPorta -ne $porta) { return 5 }
            return 0
        }
    }
    finally { Remove-Item $accesso -Force -ErrorAction SilentlyContinue }

    if (-not $FilePassword -or -not (Test-Path $FilePassword)) { return 2 }
    $accesso = Accesso 'root' ([string](Get-Content $FilePassword -Encoding UTF8 | Select-Object -First 1)) $suPorta
    try {
        if (-not (Sql $accesso (Comandi))) { return 4 }
    }
    finally { Remove-Item $accesso -Force -ErrorAction SilentlyContinue }
    if ($Rete) {
        DatiRete $suPorta ('Il server di database era già installato: perché gli altri computer possano ' +
            'collegarsi deve accettare collegamenti dalla rete e la sua porta deve essere aperta nel firewall.')
    }
    Write-Host 'Database di FabariaGest creato sul server presente'
    if ($suPorta -ne $porta) { return 5 }
    return 0
}

try {
    if ($Rimuovi) {
        if (Get-Service -Name $servizio -ErrorAction SilentlyContinue) {
            Stop-Service -Name $servizio -Force -ErrorAction SilentlyContinue
            & sc.exe delete $servizio | Out-Null
        }
        Remove-NetFirewallRule -DisplayName $regola -ErrorAction SilentlyContinue
        Write-Host "Servizio rimosso; i dati restano in $dati"
        exit 0
    }

    $nuovo = -not (Get-Service -Name $servizio -ErrorAction SilentlyContinue)
    $configurazione = Join-Path $database 'my.ini'
    if ($nuovo) {
        $altri = @(Get-CimInstance Win32_Service |
            Where-Object { $_.Name -ne $servizio -and $_.PathName -match '(mysqld|mariadbd)(-nt)?(\.exe)?' })
        if ($altri -or (Get-NetTCPConnection -LocalPort $porta -State Listen -ErrorAction SilentlyContinue)) {
            exit (ConfiguraEsistente $altri)
        }
        if (Test-Path $configurazione) {
            # Dati di una installazione precedente: si registra di nuovo il servizio
            Esegui (Join-Path $bin 'mariadbd.exe') @('--install', $servizio, "--defaults-file=$configurazione")
        }
        else {
            $password = Casuale 24
            Scrivi $fileRoot @($password)
            # La password di amministrazione la leggono soltanto gli amministratori
            Esegui 'icacls.exe' @($fileRoot, '/inheritance:r', '/grant', '*S-1-5-32-544:F', '*S-1-5-18:F')
            Esegui (Join-Path $bin 'mariadb-install-db.exe') @(
                "--datadir=$database", "--service=$servizio", "--password=$password", "--port=$porta")
        }
    }
    else {
        Stop-Service -Name $servizio -Force -ErrorAction SilentlyContinue
        # Il servizio segue la cartella in cui si trova ora il programma. Non si usa
        # sc.exe: PowerShell 5.1 gli passa male gli argomenti che contengono virgolette
        $comando = "`"$(Join-Path $bin 'mariadbd.exe')`" `"--defaults-file=$configurazione`" $servizio"
        $esito = Get-CimInstance Win32_Service -Filter "Name='$servizio'" |
            Invoke-CimMethod -MethodName Change -Arguments @{ PathName = $comando }
        if ($esito.ReturnValue -ne 0) { throw "Il servizio non si aggiorna (codice $($esito.ReturnValue))" }
    }

    # Senza il consenso il server ascolta soltanto questo computer
    $indirizzo = if ($Rete) { '0.0.0.0' } else { '127.0.0.1' }
    $righe = @(Get-Content $configurazione | Where-Object { $_ -notmatch '^\s*(bind-address|plugin-dir)\s*=|^\s*plugin_load_add\s*=\s*auth_ed25519' })
    $uscita = New-Object System.Collections.Generic.List[string]
    foreach ($riga in $righe) {
        $uscita.Add($riga)
        if ($riga -match '^\s*\[mysqld\]') {
            $uscita.Add("bind-address=$indirizzo")
            # Metodo robusto per le password degli utenti del programma
            $uscita.Add("plugin_load_add=auth_ed25519")
            $uscita.Add("plugin-dir=$((Join-Path $Cartella 'mariadb\lib\plugin') -replace '\\', '/')")
        }
    }
    Scrivi $configurazione $uscita.ToArray()

    Set-Service -Name $servizio -StartupType Automatic -DisplayName 'FabariaGest - database'
    Start-Service -Name $servizio

    if (-not (Test-Path $fileRoot)) { throw "Manca la password di amministrazione ($fileRoot)" }
    $password = (Get-Content $fileRoot | Select-Object -First 1)
    $accesso = Accesso 'root' $password $porta
    try {
        $pronto = $false
        for ($i = 0; $i -lt 60 -and -not $pronto; $i++) {
            $pronto = Risponde $accesso
            if (-not $pronto) { Start-Sleep -Seconds 1 }
        }
        if (-not $pronto) { throw 'Il server non risponde' }
        if (-not $nuovo) {
            Esegui (Join-Path $bin 'mariadb-upgrade.exe') @("--defaults-extra-file=$accesso")
        }
        # Il server appena installato non ha bisogno dell'utente anonimo
        if (-not (Sql $accesso ("DROP USER IF EXISTS ''@'localhost';`n" + (Comandi)))) {
            throw 'Preparazione del database non riuscita'
        }
    }
    finally {
        Remove-Item $accesso -Force -ErrorAction SilentlyContinue
    }

    Remove-NetFirewallRule -DisplayName $regola -ErrorAction SilentlyContinue
    if ($Rete) {
        New-NetFirewallRule -DisplayName $regola -Direction Inbound -Protocol TCP -LocalPort $porta `
            -Action Allow -Profile Private, Domain | Out-Null
        DatiRete $porta
    }
    else {
        Remove-Item $fileRete -Force -ErrorAction SilentlyContinue
    }
    Write-Host 'Database pronto'
    exit 0
}
catch {
    Write-Host "Errore: $($_.Exception.Message)"
    exit 1
}
finally {
    Stop-Transcript | Out-Null
}
