; Programma di installazione di FabariaGest per Windows (Inno Setup 6).
; Lo compila packaging/windows/costruisci.sh, che passa Versione, Programma e Uscita.

#ifndef Versione
  #define Versione "3.0"
#endif

[Setup]
AppId={{7C1F5C55-9B0E-4E1B-9D5C-3F4B7B0F6A21}
AppName=FabariaGest
AppVersion={#Versione}
AppPublisher=Codelinsoft
AppPublisherURL=https://github.com/kratos83/FabariaGest
AppUpdatesURL=https://github.com/kratos83/FabariaGest/releases
DefaultDirName={autopf}\FabariaGest
DefaultGroupName=FabariaGest
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir={#Uscita}
OutputBaseFilename=FabariaGest-{#Versione}-windows-x64
SetupIconFile=..\..\fabaria\images\logo4.ico
UninstallDisplayIcon={app}\FabariaGest.exe
LicenseFile=..\..\LICENSE
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[Tasks]
Name: "database"; Description: "Prepara il database su questo computer (i dati già presenti si conservano)"; GroupDescription: "Database:"
Name: "database\rete"; Description: "Permetti il collegamento da altri computer della rete"; Flags: unchecked
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#Programma}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\FabariaGest"; Filename: "{app}\FabariaGest.exe"; WorkingDir: "{app}"
Name: "{group}\Copie di sicurezza"; Filename: "{app}\backup_restore.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\FabariaGest"; Filename: "{app}\FabariaGest.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\FabariaGest.exe"; Description: "{cm:LaunchProgram,FabariaGest}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent runasoriginaluser

[UninstallRun]
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\setup\configura-database.ps1"" -Cartella ""{app}"" -Rimuovi"; Flags: runhidden waituntilterminated; RunOnceId: "database"

[Code]
const
  Servizio = 'FabariaGestDB';

function ServizioPresente: Boolean;
begin
  Result := RegKeyExists(HKLM, 'SYSTEM\CurrentControlSet\Services\' + Servizio);
end;

{ MariaDB o MySQL installati da altri, anche se fermi }
function ServerEsistente: Boolean;
var
  Nomi: TArrayOfString;
  I: Integer;
  Percorso: String;
begin
  Result := False;
  if RegGetSubkeyNames(HKLM, 'SYSTEM\CurrentControlSet\Services', Nomi) then
    for I := 0 to GetArrayLength(Nomi) - 1 do
      if (CompareText(Nomi[I], Servizio) <> 0)
         and RegQueryStringValue(HKLM, 'SYSTEM\CurrentControlSet\Services\' + Nomi[I], 'ImagePath', Percorso) then
      begin
        Percorso := Lowercase(Percorso);
        if (Pos('mysqld', Percorso) > 0) or (Pos('mariadbd', Percorso) > 0) then
          Result := True;
      end;
end;

var
  PaginaPassword: TInputQueryWizardPage;

procedure InitializeWizard;
begin
  PaginaPassword := CreateInputQueryPage(wpSelectTasks, 'Server di database già presente',
    'Su questo computer c''è già MariaDB o MySQL: FabariaGest userà quello.',
    'Scrivere la password dell''amministratore del database (utente root) per creare il database di FabariaGest. '
    + 'Se il database di FabariaGest è già configurato, o la password non si conosce, lasciare vuoto.');
  PaginaPassword.Add('Password di root:', True);
  { per le installazioni senza domande: /PASSWORDROOT=... }
  PaginaPassword.Values[0] := ExpandConstant('{param:PASSWORDROOT|}');
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := (PageID = PaginaPassword.ID)
            and (not WizardIsTaskSelected('database') or ServizioPresente or not ServerEsistente);
end;

{ Durante un aggiornamento il server tiene aperti i suoi file }
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Esito: Integer;
begin
  Result := '';
  if ServizioPresente then
    if not Exec(ExpandConstant('{sys}\net.exe'), 'stop ' + Servizio, '', SW_HIDE, ewWaitUntilTerminated, Esito) then
      Result := 'Non è stato possibile fermare il database di FabariaGest.';
end;

{ Chi ha gia' il database di FabariaGest lo vede selezionato }
procedure CurPageChanged(CurPageID: Integer);
begin
  if (CurPageID = wpSelectTasks) and ServizioPresente then
    WizardSelectTasks('database');
end;

procedure ConfiguraDatabase;
var
  Parametri, Collegamento, FilePassword: String;
  Righe: TArrayOfString;
  Esito: Integer;
begin
  Parametri := '-NoProfile -ExecutionPolicy Bypass -File "' + ExpandConstant('{app}\setup\configura-database.ps1')
               + '" -Cartella "' + ExpandConstant('{app}') + '"';
  if WizardIsTaskSelected('database\rete') then
    Parametri := Parametri + ' -Rete';
  { la password passa da un file temporaneo, cancellato subito dopo }
  FilePassword := '';
  if PaginaPassword.Values[0] <> '' then
  begin
    FilePassword := ExpandConstant('{tmp}\accesso.txt');
    SetArrayLength(Righe, 1);
    Righe[0] := PaginaPassword.Values[0];
    SaveStringsToUTF8File(FilePassword, Righe, False);
    Parametri := Parametri + ' -FilePassword "' + FilePassword + '"';
  end;
  WizardForm.StatusLabel.Caption := 'Preparazione del database (può richiedere qualche minuto)...';
  if not Exec('powershell.exe', Parametri, '', SW_HIDE, ewWaitUntilTerminated, Esito) then
    Esito := 1;
  if FilePassword <> '' then
    DeleteFile(FilePassword);

  if Esito = 2 then
    SuppressibleMsgBox('Su questo computer c''è già un server di database.'#13#10
      + 'Al primo avvio FabariaGest chiederà la password di root per creare il suo database.',
      mbInformation, MB_OK, IDOK)
  else if Esito = 4 then
    SuppressibleMsgBox('Il database non è stato creato sul server presente: la password di root non è stata '
      + 'accettata o il server rifiuta i comandi.'#13#10
      + 'Al primo avvio FabariaGest la chiederà di nuovo. Dettagli nel file'#13#10
      + ExpandConstant('{commonappdata}\FabariaGest\installazione.log'), mbError, MB_OK, IDOK)
  else if Esito = 5 then
    SuppressibleMsgBox('Il server di database presente non usa la porta 3306.'#13#10
      + 'Al primo avvio di FabariaGest scegliere "database su un altro computer" e indicare l''indirizzo '
      + '127.0.0.1 con la sua porta.', mbInformation, MB_OK, IDOK)
  else if Esito <> 0 then
    SuppressibleMsgBox('La preparazione del database non è riuscita. I dettagli sono nel file'#13#10
      + ExpandConstant('{commonappdata}\FabariaGest\installazione.log'), mbError, MB_OK, IDOK);

  if ((Esito = 0) or (Esito = 5)) and WizardIsTaskSelected('database\rete') and not WizardSilent then
  begin
    Collegamento := ExpandConstant('{commonappdata}\FabariaGest\collegamento da altri computer.txt');
    if FileExists(Collegamento) then
      ShellExec('open', Collegamento, '', '', SW_SHOWNORMAL, ewNoWait, Esito);
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Esito: Integer;
begin
  if CurStep = ssPostInstall then begin
    if WizardIsTaskSelected('database') then
      ConfiguraDatabase
    else if ServizioPresente then
      { il servizio installato in precedenza riparte anche se non lo si riconfigura }
      Exec(ExpandConstant('{sys}\net.exe'), 'start ' + Servizio, '', SW_HIDE, ewWaitUntilTerminated, Esito);
  end;
end;
