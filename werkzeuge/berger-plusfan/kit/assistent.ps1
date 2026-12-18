# Berger-Plus-Fan Funk-Assistent / radio assistant
# Fuehrt durch Aufnahme der Fernbedienung und den Sende-Test am Luefter.
# Guides through capturing the remote and testing replay at the fan.
# Braucht nur Windows-PowerShell, keine Installation. Needs only Windows PowerShell, no install.

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$logs = Join-Path $here 'aufnahmen'
New-Item -ItemType Directory -Force -Path $logs | Out-Null

function Hr { Write-Host ('-' * 64) -ForegroundColor DarkGray }
function Say($t) { Write-Host $t -ForegroundColor White }
function Ok($t)  { Write-Host $t -ForegroundColor Green }
function Warn($t){ Write-Host $t -ForegroundColor Yellow }

# --- Board finden / find the board ------------------------------------------
function Open-Port($name) {
  $p = New-Object System.IO.Ports.SerialPort($name, 115200)
  $p.DtrEnable = $true; $p.RtsEnable = $false
  $p.ReadTimeout = 400; $p.WriteTimeout = 400; $p.NewLine = "`n"
  $p.Open(); Start-Sleep -Milliseconds 350
  return $p
}
function Send($p, $cmd) { $p.DiscardInBuffer(); $p.WriteLine($cmd); Start-Sleep -Milliseconds 120 }
function Drain($p, $ms) {
  $sb = New-Object System.Text.StringBuilder
  $end = (Get-Date).AddMilliseconds($ms)
  while ((Get-Date) -lt $end) {
    try { while ($true) { [void]$sb.Append([char]$p.ReadByte()) } } catch { Start-Sleep -Milliseconds 30 }
  }
  return $sb.ToString()
}
function Candidate-Ports {
  # Bluetooth-Ports blockieren beim Oeffnen -> ausschliessen. Bluetooth ports hang on open -> skip them.
  $cand = @()
  try {
    $cand = Get-CimInstance Win32_PnPEntity |
      Where-Object { $_.Name -match '\(COM(\d+)\)' -and $_.Name -notmatch 'Bluetooth' } |
      ForEach-Object { if ($_.Name -match '\((COM\d+)\)') { $matches[1] } }
  } catch { }
  if (-not $cand) { $cand = [System.IO.Ports.SerialPort]::GetPortNames() | Where-Object { $_ -notin @('COM4','COM5','COM9','COM10') } }
  return ($cand | Sort-Object -Unique)
}
function Find-Board {
  foreach ($n in (Candidate-Ports)) {
    try {
      $p = Open-Port $n
      Send $p 'status'
      $r = Drain $p 500
      if ($r -match 'Adresse' -and $r -match 'Pakete') { Ok "nice!nano gefunden an $n"; return $p }
      $p.Close()
    } catch { }
  }
  return $null
}

Clear-Host
Hr
Say 'Berger Plus Fan - Funk-Assistent / radio assistant'
Say 'Bitte den nice!nano per USB anstecken. / Plug in the nice!nano via USB.'
Hr
Say 'Suche das Geraet... / searching for the device...'
$p = Find-Board
if (-not $p) {
  Warn 'Kein nice!nano gefunden. / No nice!nano found.'
  Warn 'Stecker pruefen, 3 s warten, Programm neu starten. / Check the plug, wait 3 s, restart.'
  Read-Host 'Enter zum Beenden / Enter to quit'; exit 1
}

# Grundeinstellung fuer die Aufnahme / capture settings
Send $p 'preset 6'; [void](Drain $p 200)
Send $p 'len 60';   [void](Drain $p 200)
Send $p 'rssi -55'; [void](Drain $p 200)

# --- Eine Taste aufnehmen / capture one button ------------------------------
function Capture($name, $labelDe, $labelEn) {
  Hr
  Say "TASTE: $labelDe / BUTTON: $labelEn"
  Say "WICHTIG: Die Taste muss MINDESTENS 3 SEKUNDEN gedrueckt bleiben, sonst sendet die FB nicht!"
  Say "IMPORTANT: Hold the button for AT LEAST 3 SECONDS, otherwise the remote sends nothing!"
  Say "Vorgehen: Hier Enter druecken, DANN die Taste >>$labelDe<< druecken und ca. 6 s halten."
  Say "How to: press Enter here, THEN press >>$labelEn<< and hold for about 6 s."
  Read-Host 'Enter -> dann Taste druecken und halten / Enter -> then press and hold the button' | Out-Null
  Say 'Nehme auf... Taste JETZT gedrueckt halten (6 s)! / Recording... HOLD the button now (6 s)!'
  Send $p 'sniff 2440 2'
  $r = Drain $p 6000
  Send $p 'stop'; [void](Drain $p 300)
  $lines = ($r -split "`n") | Where-Object { $_ -match '^P ' }
  $file = Join-Path $logs "$name.log"
  $lines | Set-Content -Encoding UTF8 $file
  $c = $lines.Count
  if ($c -ge 10) { Ok "  $c Pakete gespeichert / packets saved -> $name.log" }
  elseif ($c -ge 1) { Warn "  nur $c Pakete / only $c packets. Naeher ran und wiederholen? / move closer and redo?" }
  else { Warn '  0 Pakete! Fernbedienung naeher an den Stick, Batterie pruefen. / 0 packets! remote closer, check battery.' }
  return $c
}

$buttons = @(
  @('power','Power','Power'),
  @('licht','Licht','Light'),
  @('plus','Plus (+)','Plus (+)'),
  @('minus','Minus (-)','Minus (-)'),
  @('auto','A (Automatik)','A (auto)'),
  @('inout','In/Out','In/Out'),
  @('klappe_auf','Klappe auf','Flap open'),
  @('klappe_zu','Klappe zu','Flap close')
)

Hr
Say 'TEIL 1: Fernbedienung aufnehmen. / PART 1: capture the remote.'
Say 'Lege den nice!nano dicht neben die Fernbedienung. / Put the nice!nano close to the remote.'
Read-Host 'Enter zum Start / Enter to start' | Out-Null
foreach ($b in $buttons) { [void](Capture $b[0] $b[1] $b[2]) }

Hr
Say 'TEIL 1b: Koppeln mitschneiden (freiwillig, aber wertvoll).'
Say 'PART 1b: capture the pairing (optional, but valuable).'
Say 'Ablauf: Luefter stromlos machen. Dann Strom EIN, und INNERHALB 20 Sekunden'
Say 'an der Fernbedienung IN/OUT und LICHT zusammen druecken.'
Say 'Sequence: power the fan OFF. Then power ON, and WITHIN 20 seconds press'
Say 'IN/OUT and LIGHT together on the remote.'
$dk = Read-Host 'Koppel-Mitschnitt machen? (j/n) / capture pairing? (y/n)'
if ($dk -match '^[jy]') {
  Say 'Jetzt Luefter einschalten und In/Out + Licht zusammen ca. 3 s halten. Aufnahme laeuft 25 s.'
  Say 'Now power the fan and hold In/Out + Light together for ~3 s. Recording for 25 s.'
  Read-Host 'Enter = Aufnahme JETZT starten / Enter = start recording NOW' | Out-Null
  Send $p 'sniff 2440 2'
  $r = Drain $p 25000
  Send $p 'stop'; [void](Drain $p 300)
  $lines = ($r -split "`n") | Where-Object { $_ -match '^P ' }
  $lines | Set-Content -Encoding UTF8 (Join-Path $logs 'koppeln.log')
  if ($lines.Count -ge 10) { Ok "  $($lines.Count) Pakete / packets -> koppeln.log" }
  else { Warn "  nur $($lines.Count) Pakete / only $($lines.Count) packets" }
}

Hr
Ok 'Aufnahme fertig. Die Dateien liegen in diesem Ordner unter "aufnahmen".'
Ok 'Capture done. Files are in the "aufnahmen" folder next to this program.'
Say 'Bitte diesen Ordner an mich zurueckschicken. / Please send that folder back.'

# --- TEIL 2: Sende-Test / PART 2: replay test -------------------------------
Hr
Say 'TEIL 2: Sende-Test am Luefter (freiwillig). / PART 2: replay test at the fan (optional).'
Say 'Dafuer muss der komplette Dachluefter am Strom sein und in Funkreichweite.'
Say 'The complete roof fan must be powered and within radio range.'
$do = Read-Host 'Jetzt testen? (j/n) / test now? (y/n)'
if ($do -notmatch '^[jy]') {
  Say 'Alles klar, kein Test. / OK, no test.'
  Send $p 'stop'; $p.Close()
  Read-Host 'Enter zum Beenden / Enter to quit'; exit 0
}

function Replay($name, $labelDe) {
  $file = Join-Path $logs "$name.log"
  if (-not (Test-Path $file)) { Warn "Keine Aufnahme fuer $labelDe. / no capture."; return }
  # staerkstes Paket waehlen / pick the strongest packet (hoechstes dBm)
  $best = $null; $bestR = -999
  foreach ($l in Get-Content $file) {
    $f = $l -split '\s+'
    if ($f.Count -ge 6 -and [int]$f[3] -gt $bestR) { $bestR = [int]$f[3]; $best = $f[5] }
  }
  if (-not $best) { Warn 'kein brauchbares Paket / no usable packet'; return }
  Hr
  Say "Sende >>$labelDe<< 3 Sekunden an den Luefter... / sending for 3 s..."
  Send $p 'preset 6'; [void](Drain $p 150)
  Send $p 'txclr';    [void](Drain $p 150)
  Send $p "txadd $best"; [void](Drain $p 200)
  Send $p 'txpow 8'; [void](Drain $p 150)
  Send $p 'txgo 3 hop'
  $r = Drain $p 3800
  if ($r -match 'beendet') { Ok 'gesendet / sent' } else { Warn $r }
}

do {
  Hr
  Say 'Welche Taste senden? / which button to send?'
  Say ' 1=Licht/Light  2=Power  3=Plus  4=Minus  5=A  6=In/Out  7=Klappe auf/open  8=Klappe zu/close  0=Schluss/done'
  $sel = Read-Host 'Nummer / number'
  switch ($sel) {
    '1' { Replay 'licht' 'Licht' }
    '2' { Replay 'power' 'Power' }
    '3' { Replay 'plus' 'Plus' }
    '4' { Replay 'minus' 'Minus' }
    '5' { Replay 'auto' 'A' }
    '6' { Replay 'inout' 'In/Out' }
    '7' { Replay 'klappe_auf' 'Klappe auf' }
    '8' { Replay 'klappe_zu' 'Klappe zu' }
    '0' { }
    default { Warn 'bitte 0-8 / please 0-8' }
  }
  if ($sel -ne '0') {
    Say 'Hat der Luefter reagiert? Bitte notieren. / Did the fan react? Please note it down.'
  }
} while ($sel -ne '0')

Send $p 'stop'; $p.Close()
Hr
Ok 'Fertig. Danke! / Done. Thanks!'
Read-Host 'Enter zum Beenden / Enter to quit'
