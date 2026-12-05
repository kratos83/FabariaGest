# Attiva la cifratura dei file del database incluso in FabariaGest, sul computer
# Windows che conserva i dati. In PowerShell aperto come amministratore:
#   powershell -ExecutionPolicy Bypass -File cifra-database.ps1 -CopiaChiave E:\
# Nella cartella indicata, per esempio una chiavetta, viene messa una copia della
# chiave. SENZA LA CHIAVE I DATI NON SI RECUPERANO PIÙ: conservarla al sicuro.
param(
    [Parameter(Mandatory = $true)][string]$CopiaChiave
)

$ErrorActionPreference = 'Stop'
$servizio = 'FabariaGestDB'
$dati = Join-Path $env:ProgramData 'FabariaGest'
$configurazione = Join-Path $dati 'database\my.ini'
# Fuori dalla cartella dei dati: copiandola non si porta via anche la chiave
$chiave = Join-Path $dati 'chiave-database.txt'

$io = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
if (-not $io.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Serve un amministratore' }
if (-not (Test-Path $CopiaChiave -PathType Container)) { throw "Cartella non trovata: $CopiaChiave" }
if (-not (Test-Path $configurazione) -or -not (Get-Service -Name $servizio -ErrorAction SilentlyContinue)) {
    throw 'Serve il server di database installato da FabariaGest'
}
$righe = @(Get-Content $configurazione)
if ($righe -match '^\s*file_key_management_filename\s*=') { throw 'La cifratura risulta già attivata' }

Write-Host 'I file del database verranno cifrati. Prima di continuare fare una copia di sicurezza.'
Write-Host 'Perdendo la chiave si perdono i dati e non esiste modo di recuperarli.'
if ((Read-Host 'Scrivere CIFRA per continuare') -cne 'CIFRA') { throw 'Annullato' }

# Una chiave già presente non si sostituisce mai
if (-not (Test-Path $chiave)) {
    $byte = New-Object byte[] 32
    [System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($byte)
    [System.IO.File]::WriteAllText($chiave, '1;' + (($byte | ForEach-Object { $_.ToString('x2') }) -join '') + "`n")
}
$copia = Join-Path $CopiaChiave "chiave-database-$env:COMPUTERNAME.txt"
if ((Test-Path $copia) -and (Get-FileHash $copia).Hash -ne (Get-FileHash $chiave).Hash) {
    throw "Esiste già una chiave diversa in $copia"
}
Copy-Item $chiave $copia -Force
if ((Get-FileHash $copia).Hash -ne (Get-FileHash $chiave).Hash) { throw 'La copia della chiave non è riuscita' }
# La leggono soltanto gli amministratori e il servizio del database
$conto = (Get-CimInstance Win32_Service -Filter "Name='$servizio'").StartName
$permessi = @($chiave, '/inheritance:r', '/grant', '*S-1-5-32-544:F', '*S-1-5-18:F')
if ($conto -and $conto -ne 'LocalSystem') { $permessi += "${conto}:R" }
& icacls.exe @permessi | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Impossibile proteggere il file della chiave' }

$percorso = $chiave -replace '\\', '/'
$uscita = New-Object System.Collections.Generic.List[string]
foreach ($riga in $righe) {
    $uscita.Add($riga)
    if ($riga -match '^\s*\[mysqld\]') {
        $uscita.Add('plugin_load_add=file_key_management')
        $uscita.Add("file_key_management_filename=$percorso")
        foreach ($voce in 'innodb_encrypt_tables=ON', 'innodb_encrypt_log=ON', 'innodb_encryption_threads=4',
                          'aria_encrypt_tables=ON', 'encrypt_tmp_files=ON', 'encrypt_binlog=ON') {
            $uscita.Add($voce)
        }
    }
}
Copy-Item $configurazione "$configurazione.prima" -Force
[System.IO.File]::WriteAllLines($configurazione, $uscita.ToArray(), (New-Object System.Text.UTF8Encoding($false)))
try {
    Restart-Service -Name $servizio -Force
}
catch {
    # Il server non è partito: nulla è stato ancora cifrato
    Copy-Item "$configurazione.prima" $configurazione -Force
    Start-Service -Name $servizio
    throw 'Il server non è ripartito con la cifratura: impostazione annullata'
}

Write-Host "Cifratura attivata. Le tabelle già presenti vengono cifrate nei prossimi minuti."
Write-Host "Copia della chiave: $copia"
Write-Host 'Togliere ora quel supporto e conservarlo in un luogo sicuro.'
