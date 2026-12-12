# Bau-Runde: alle veroeffentlichten Firmwares nacheinander bauen (fuer release/ und den Online-Flasher).
# Aus PowerShell starten (NICHT aus der Git-Bash - P4/rund nutzen ein eigenes Framework):
#   powershell -ExecutionPolicy Bypass -File tools\build_all.ps1               # alle Panels
#   powershell -ExecutionPolicy Bypass -File tools\build_all.ps1 -Satelliten   # zusaetzlich Satelliten, Shunt, Zigbee-Modul
#   ... -Release                                                               # danach release_local.py --ohne-vorher
#   ... -Nur waveshare-43b,crowpanel-s3-7                                      # nur diese Umgebungen
# Ausgabe: build.log (alles) und build_summary.txt (je Umgebung OK/FEHLER, Dauer, Flash) im Projektordner.
# Committen und Pushen bleiben Handarbeit (erst nach OK). Waehrend der Runde in VS Code nicht bauen/hochladen.
param([switch]$Satelliten, [switch]$Release, [string]$Nur = '')

$ErrorActionPreference = 'Continue'
$env:PYTHONUTF8 = '1'
$env:PANEL_UPLOAD_NOWAIT = '1'
$root = Split-Path -Parent $PSScriptRoot
$pio = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
if (-not (Test-Path $pio)) { $pio = 'pio' }
$log = Join-Path $root 'build.log'
$sum = Join-Path $root 'build_summary.txt'

# Teilprojekt, Umgebung - Reihenfolge: schnelle S3-Panels zuerst, die langen Framework-Neubauten danach
$jobs = @(
    @('.', 'waveshare-7b'),
    @('.', 'waveshare-7b-en'),
    @('.', 'waveshare-7b-es'),
    @('.', 'waveshare-7b-fr'),
    @('.', 'waveshare-43b'),
    @('.', 'waveshare-43b-en'),
    @('.', 'waveshare-43b-es'),
    @('.', 'waveshare-43b-fr'),
    @('.', 'waveshare-7-800'),
    @('.', 'waveshare-7-800-en'),
    @('.', 'waveshare-7-800-es'),
    @('.', 'waveshare-7-800-fr'),
    @('.', 'crowpanel-s3-7'),
    @('.', 'crowpanel-s3-7-en'),
    @('.', 'crowpanel-s3-7-es'),
    @('.', 'crowpanel-s3-7-fr'),
    @('p4-sock32', 'crowpanel-p4-sock32'),
    @('p4-sock32', 'crowpanel-p4-sock32-es'),
    @('p4-sock32', 'crowpanel-p4-sock32-fr'),
    @('p4-sock32', 'crowpanel-p4-sock32-en'),
    @('p4-sock32', 'crowpanel-p4-n2k'),
    @('p4-sock32', 'crowpanel-p4-n2k-en'),
    @('p4-sock32', 'crowpanel-p4-n2k-es'),
    @('p4-sock32', 'crowpanel-p4-n2k-fr'),
    @('p4-sock32', 'crowpanel-p4-5'),
    @('p4-sock32', 'crowpanel-p4-5-es'),
    @('p4-sock32', 'crowpanel-p4-5-fr'),
    @('p4-sock32', 'crowpanel-p4-5-en'),
    @('p4-sock32', 'waveshare-p4-4c-r1'),
    @('p4-sock32', 'waveshare-p4-4c-r1-en'),
    @('p4-sock32', 'waveshare-p4-4c-r1-es'),
    @('p4-sock32', 'waveshare-p4-4c-r1-fr'),
    @('p4-sock32', 'waveshare-p4-wifi6-r1'),
    @('p4-sock32', 'waveshare-p4-wifi6-r1-en'),
    @('p4-sock32', 'guition-jc1060'),
    @('p4-sock32', 'guition-jc1060-en'),
    @('p4-sock32', 'guition-jc1060-es'),
    @('p4-sock32', 'guition-jc1060-fr'),
    @('p4-sock32', 'guition-jc8012'),
    @('p4-sock32', 'guition-jc8012-en'),
    @('p4-sock32', 'guition-jc8012-es'),
    @('p4-sock32', 'guition-jc8012-fr'),
    @('p4-rund4', 'waveshare-p4-4c'),
    @('p4-rund4', 'waveshare-p4-4c-es'),
    @('p4-rund4', 'waveshare-p4-4c-fr'),
    @('p4-rund4', 'waveshare-p4-4c-en'),
    @('p4-rund4', 'waveshare-p4-wifi6'),
    @('p4-rund4', 'waveshare-p4-wifi6-en'),
    @('p4-rund4', 'guition-jc8012-r3'),
    @('p4-rund4', 'guition-jc8012-r3-en'),
    @('p4-rund4', 'guition-jc8012-r3-es'),
    @('p4-rund4', 'guition-jc8012-r3-fr'),
    @('crowpanel146-sock32', 'crowpanel-146-sock32'),
    @('crowpanel146-sock32', 'crowpanel-146-sock32-es'),
    @('crowpanel146-sock32', 'crowpanel-146-sock32-fr'),
    @('crowpanel146-sock32', 'crowpanel-146-sock32-en'),
    @('crowpanel146-sock32', 'freenove28-panel'),
    @('crowpanel146-sock32', 'freenove28-panel-en'),
    @('crowpanel146-sock32', 'freenove28-panel-es'),
    @('crowpanel146-sock32', 'freenove28-panel-fr'),
    @('crowpanel146', 'crowpanel-146-remote')
)
if ($Satelliten) {
    $jobs += @(
        @('satellite', 'esp32-updater'),
        @('satellite', 'esp32-c3-updater'),
        @('satellite', 'esp32'),
        @('satellite', 'esp32-c3'),
        @('satellite', 'esp32-c3-oled'),
        @('satellite', 'esp32-s3'),
        @('satellite', 'esp32-c6'),
        @('satellite', 'esp32-relay16'),
        @('satellite', 'esp32-cyd'),
        @('satellite', 'esp32-cyd-remote'),
        @('satellite', 'esp32-cyd-st7789'),
        @('satellite', 'esp32-cyd-remote-st7789'),
        @('satellite', 'esp32-c3-btmod'),
        @('shunt', 'shunt-c3'),
        @('h2-bt', 'h2-bt'),
        @('h2', 'zigbee-h2')
    )
}
if ($Nur) {
    $want = $Nur.Split(',') | ForEach-Object { $_.Trim() } | Where-Object { $_ }
    $jobs = @($jobs | Where-Object { $want -contains $_[1] })
}

$start = Get-Date
"Bau-Runde gestartet $($start.ToString('yyyy-MM-dd HH:mm')) - $($jobs.Count) Umgebungen" | Out-File $log -Encoding utf8
"Bau-Runde $($start.ToString('yyyy-MM-dd HH:mm'))" | Out-File $sum -Encoding utf8
$fehler = 0
foreach ($j in $jobs) {
    $dir = Join-Path $root $j[0]
    $envName = $j[1]
    $t0 = Get-Date
    "`n===== $envName ($($j[0])) $($t0.ToString('HH:mm')) =====" | Out-File $log -Append -Encoding utf8
    Push-Location $dir
    $out = & $pio run -e $envName 2>&1 | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    Pop-Location
    $out | Out-File $log -Append -Encoding utf8
    $flash = ($out | Select-String -Pattern 'Flash:.*\(used' | Select-Object -Last 1)
    $pct = ''
    if ($flash) { $pct = ($flash.Line -replace '.*\]\s*', '' -replace '\s*\(.*', '') }
    $dauer = [int]((Get-Date) - $t0).TotalMinutes
    # Echte Groessenpruefung: firmware.bin gegen den App-Bereich ab 0x10000 aus partitions.bin (PlatformIOs
    # "Flash %" zaehlt ohne Segment-Ausrichtung - 0.2.24 Freenove zeigte 98,6 % und passte trotzdem nicht)
    $zuGross = ''
    $bd = Join-Path $dir ".pio\build\$envName"
    $fw = Join-Path $bd 'firmware.bin'; $pt = Join-Path $bd 'partitions.bin'
    if ($code -eq 0 -and (Test-Path $fw) -and (Test-Path $pt)) {
        $b = [IO.File]::ReadAllBytes($pt); $app = 0
        for ($i = 0; $i + 32 -le $b.Length; $i += 32) {
            if ($b[$i] -ne 0xAA -or $b[$i + 1] -ne 0x50) { continue }
            if ($b[$i + 2] -ne 0) { continue }   # Typ 0 = app
            if ([BitConverter]::ToUInt32($b, $i + 4) -ne 0x10000) { continue }   # Bereich, in den firmware.bin kommt
            $app = [BitConverter]::ToUInt32($b, $i + 8)
        }
        $len = (Get-Item $fw).Length
        if ($app -gt 0 -and $len -gt $app) { $code = 1; $zuGross = "  ZU GROSS: $len > $app Bytes" }
        elseif ($app -gt 0) { $pct = $pct + (' (bin {0:N0} %)' -f (100.0 * $len / $app)) }
    }
    if ($code -eq 0) { $st = 'OK    ' } else { $st = 'FEHLER'; $fehler++ }
    $pct = $pct + $zuGross
    ('{0}  {1,-26} {2,4} min  Flash {3}' -f $st, $envName, $dauer, $pct) | Out-File $sum -Append -Encoding utf8
}
$ges = [int]((Get-Date) - $start).TotalMinutes
"Fertig nach $ges min, $fehler Fehler" | Out-File $sum -Append -Encoding utf8
"Fertig nach $ges min, $fehler Fehler" | Out-File $log -Append -Encoding utf8

if ($Release) {
    if ($fehler -gt 0) {
        "release_local.py NICHT gestartet (Fehler in der Runde)" | Out-File $sum -Append -Encoding utf8
    } else {
        Push-Location $root
        $py = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\python.exe'
        if (-not (Test-Path $py)) { $py = 'python' }
        & $py tools\release_local.py --ohne-vorher 2>&1 | ForEach-Object { "$_" } | Out-File $sum -Append -Encoding utf8
        Pop-Location
    }
}
Get-Content $sum
