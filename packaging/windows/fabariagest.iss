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
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#Programma}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\FabariaGest"; Filename: "{app}\FabariaGest.exe"; WorkingDir: "{app}"
Name: "{group}\Copie di sicurezza"; Filename: "{app}\backup_restore.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\FabariaGest"; Filename: "{app}\FabariaGest.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\FabariaGest.exe"; Description: "{cm:LaunchProgram,FabariaGest}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent runasoriginaluser

[UninstallDelete]
Type: files; Name: "{commonappdata}\FabariaGest\collegamento.txt"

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
  PaginaModo: TInputOptionWizardPage;
  PaginaClient: TInputQueryWizardPage;
  PaginaPassword: TInputQueryWizardPage;
  ModoPrecedente: String;

function CartellaDati: String;
begin
  Result := ExpandConstant('{commonappdata}\FabariaGest');
end;

{ La scelta fatta in un'installazione precedente: locale, rete o client }
function ModoSalvato: String;
var
  Righe: TArrayOfString;
begin
  Result := '';
  if LoadStringsFromFile(CartellaDati + '\modo.txt', Righe) and (GetArrayLength(Righe) > 0) then
    Result := Trim(Righe[0]);
end;

{ Il database sta su questo computer }
function DatabaseLocale: Boolean;
begin
  Result := PaginaModo.SelectedValueIndex < 2;
end;

{ Il database sta su questo computer e gli altri si collegano }
function DatabaseCondiviso: Boolean;
begin
  Result := PaginaModo.SelectedValueIndex = 1;
end;

procedure InitializeWizard;
var
  Scelta: String;
begin
  ModoPrecedente := ModoSalvato;

  { per le installazioni senza domande: /MODO=locale, /MODO=rete oppure /MODO=client
    con /INDIRIZZO=, /PORTA=, /DATABASE=, /UTENTE= e /PASSWORD= }
  Scelta := ExpandConstant('{param:MODO|}');
  if Scelta = '' then
    Scelta := ModoPrecedente;
  if (Scelta = '') and ServizioPresente then
    Scelta := 'locale';

  PaginaModo := CreateInputOptionPage(wpSelectDir, 'Come usare FabariaGest',
    'Dove si trova il database?',
    'Il database contiene tutti i dati. Sul computer che li conserva si installa anche il server; '
    + 'gli altri computer si collegano a quello.', True, False);
  PaginaModo.Add('Database su questo computer, usato solo da qui');
  PaginaModo.Add('Database su questo computer, condiviso con gli altri computer della rete (server)');
  PaginaModo.Add('Client: usa il database di un altro computer della rete');
  if Scelta = 'client' then
    PaginaModo.SelectedValueIndex := 2
  else if Scelta = 'rete' then
    PaginaModo.SelectedValueIndex := 1
  else
    PaginaModo.SelectedValueIndex := 0;

  PaginaClient := CreateInputQueryPage(PaginaModo.ID, 'Database su un altro computer',
    'Dati per collegarsi al server.',
    'Li trovi nel file "collegamento da altri computer.txt" del computer che conserva i dati. '
    + 'Se questo computer era già collegato e i dati non cambiano, lascia vuoto l''indirizzo.');
  PaginaClient.Add('Indirizzo del server (nome o IP):', False);
  PaginaClient.Add('Porta:', False);
  PaginaClient.Add('Nome del database:', False);
  PaginaClient.Add('Utente:', False);
  PaginaClient.Add('Password:', True);
  PaginaClient.Values[0] := ExpandConstant('{param:INDIRIZZO|}');
  PaginaClient.Values[1] := ExpandConstant('{param:PORTA|3306}');
  PaginaClient.Values[2] := ExpandConstant('{param:DATABASE|fabaria}');
  PaginaClient.Values[3] := ExpandConstant('{param:UTENTE|fabaria_rete}');
  PaginaClient.Values[4] := ExpandConstant('{param:PASSWORD|}');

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
  Result := False;
  if PageID = PaginaClient.ID then
    Result := DatabaseLocale
  else if PageID = PaginaPassword.ID then
    Result := (not DatabaseLocale) or ServizioPresente or (not ServerEsistente);
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  Porta: Integer;
begin
  Result := True;
  if CurPageID = PaginaClient.ID then
  begin
    { con un client già collegato si può lasciare tutto com'è }
    if (Trim(PaginaClient.Values[0]) = '') and (ModoPrecedente = 'client') then
      Exit;
    Porta := StrToIntDef(Trim(PaginaClient.Values[1]), 0);
    if (Trim(PaginaClient.Values[0]) = '') or (Porta < 1) or (Porta > 65535)
       or (Trim(PaginaClient.Values[2]) = '') or (Trim(PaginaClient.Values[3]) = '')
       or (PaginaClient.Values[4] = '') then
    begin
      MsgBox('Scrivi indirizzo, porta, nome del database, utente e password del server.', mbError, MB_OK);
      Result := False;
    end;
  end;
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

procedure ConfiguraDatabase;
var
  Parametri, Collegamento, FilePassword: String;
  Righe: TArrayOfString;
  Esito: Integer;
begin
  Parametri := '-NoProfile -ExecutionPolicy Bypass -File "' + ExpandConstant('{app}\setup\configura-database.ps1')
               + '" -Cartella "' + ExpandConstant('{app}') + '"';
  if DatabaseCondiviso then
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

  if ((Esito = 0) or (Esito = 5)) and DatabaseCondiviso and not WizardSilent then
  begin
    Collegamento := ExpandConstant('{commonappdata}\FabariaGest\collegamento da altri computer.txt');
    if FileExists(Collegamento) then
      ShellExec('open', Collegamento, '', '', SW_SHOWNORMAL, ewNoWait, Esito);
  end;
end;

{ Lascia al programma la scelta fatta: al primo avvio la applica e, se contiene la password, cancella il file }
procedure ScriviCollegamento;
var
  Righe: TArrayOfString;
  Modo, Elenco: String;
  Esito: Integer;
begin
  ForceDirectories(CartellaDati);
  if PaginaModo.SelectedValueIndex = 2 then
    Modo := 'client'
  else if PaginaModo.SelectedValueIndex = 1 then
    Modo := 'rete'
  else
    Modo := 'locale';

  SetArrayLength(Righe, 0);
  if DatabaseLocale then
  begin
    { un computer che era client torna a usare il suo database }
    if ModoPrecedente = 'client' then
    begin
      SetArrayLength(Righe, 1);
      Righe[0] := 'modo=locale';
    end;
  end
  else if Trim(PaginaClient.Values[0]) <> '' then
  begin
    SetArrayLength(Righe, 6);
    Righe[0] := 'modo=client';
    Righe[1] := 'indirizzo=' + Trim(PaginaClient.Values[0]);
    Righe[2] := 'porta=' + Trim(PaginaClient.Values[1]);
    Righe[3] := 'database=' + Trim(PaginaClient.Values[2]);
    Righe[4] := 'utente=' + Trim(PaginaClient.Values[3]);
    Righe[5] := 'password=' + PaginaClient.Values[4];
  end
  else if ModoPrecedente <> 'client' then
  begin
    { senza i dati li chiede il programma, al primo avvio }
    SetArrayLength(Righe, 1);
    Righe[0] := 'modo=client';
  end;

  if GetArrayLength(Righe) > 0 then
  begin
    Elenco := CartellaDati + '\collegamento.txt';
    SaveStringsToUTF8File(Elenco, Righe, False);
    { il file lo cancella il primo utente che avvia il programma }
    Exec(ExpandConstant('{sys}\icacls.exe'), '"' + Elenco + '" /grant *S-1-5-32-545:M', '', SW_HIDE,
         ewWaitUntilTerminated, Esito);
  end;

  SetArrayLength(Righe, 1);
  Righe[0] := Modo;
  SaveStringsToFile(CartellaDati + '\modo.txt', Righe, False);
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Esito: Integer;
begin
  if CurStep = ssPostInstall then begin
    ScriviCollegamento;
    if DatabaseLocale then
      ConfiguraDatabase
    else if ServizioPresente then
      { il servizio installato in precedenza riparte anche se non lo si riconfigura }
      Exec(ExpandConstant('{sys}\net.exe'), 'start ' + Servizio, '', SW_HIDE, ewWaitUntilTerminated, Esito);
  end;
end;
