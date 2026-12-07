<#
.SYNOPSIS
    Test de recepcio de plaques LilyGo T-Beam v1.2 (curs MICROS).

.DESCRIPTION
    Encadena les cinc practiques del projecte, captura la sortida serie,
    valida els resultats i genera una fitxa de la placa en Markdown.

    No necessita Python ni llibreries externes: fa servir
    System.IO.Ports.SerialPort i el pio de PlatformIO.

.PARAMETER Port
    Port a usar (p. ex. COM4). Si no s'indica, es detecta automaticament.

.PARAMETER Seconds
    Durada de cada captura, en segons. 0 = durades per defecte per practica.

.PARAMETER OutDir
    Carpeta on es desa la fitxa. Per defecte: docs\recepcio.

.PARAMETER NoLorawan
    Salta la practica 5 (util si no hi ha antena connectada).

.PARAMETER Pause
    Espera un Enter abans de sortir, perque la finestra no es tanqui.

.EXAMPLE
    .\tools\recepcio.ps1

.EXAMPLE
    .\tools\recepcio.ps1 -Port COM4 -Seconds 10

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\tools\recepcio.ps1
#>
[CmdletBinding()]
param(
    [string]$Port,
    [int]$Seconds = 0,
    [string]$OutDir,
    [switch]$NoLorawan,
    [switch]$Pause
)

$ErrorActionPreference = 'Continue'
$env:PYTHONIOENCODING = 'utf-8'

$Root = Split-Path -Parent $PSScriptRoot
if (-not $OutDir) { $OutDir = Join-Path $Root 'docs\recepcio' }

# pio busca platformio.ini al directori actual: no depenem d'on s'executi el script
Set-Location $Root

# ---------------------------------------------------------------- pio ------
$Pio = (Get-Command pio -ErrorAction SilentlyContinue).Source
if (-not $Pio) {
    $cand = Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
    if (Test-Path $cand) { $Pio = $cand }
}
if (-not $Pio) {
    throw 'No trobo pio. Instal-la o afegeix ~\.platformio\penv\Scripts al PATH.'
}

# ------------------------------------------------------------- port -------
function Get-BoardPort {
    $devs = @(Get-CimInstance Win32_PnPEntity |
              Where-Object { $_.Name -match '\((COM\d+)\)' })
    if ($devs.Count -eq 0) { return $null }

    $pref = $devs | Where-Object { $_.Name -match 'CH9102|CP210' } | Select-Object -First 1
    if (-not $pref) { $pref = $devs[0] }

    $m = [regex]::Match($pref.Name, '\((COM\d+)\)')
    [pscustomobject]@{
        Port   = $m.Groups[1].Value
        Name   = $pref.Name
        Serial = ($pref.DeviceID -split '\\')[-1]
    }
}

# ------------------------------------------------------------ serie -------
function Read-BoardSerial {
    param(
        [string]$PortName,
        [int]$Duration
    )

    $sp = New-Object System.IO.Ports.SerialPort $PortName, 115200, 'None', 8, 'One'
    $sp.ReadTimeout = 400
    $sp.WriteTimeout = 400

    try {
        $sp.Open()
    } catch {
        throw "No puc obrir $PortName (el fa servir un monitor?). $($_.Exception.Message)"
    }

    try {
        $sp.DiscardInBuffer()
        # Sequencia de reset de l'ESP32 (la mateixa que ha funcionat al banc)
        $sp.DtrEnable = $false
        $sp.RtsEnable = $true
        Start-Sleep -Milliseconds 150
        $sp.RtsEnable = $false

        $sb = New-Object System.Text.StringBuilder
        $buf = New-Object byte[] 4096
        $deadline = (Get-Date).AddSeconds($Duration)

        while ((Get-Date) -lt $deadline) {
            try {
                $n = $sp.Read($buf, 0, $buf.Length)
                if ($n -gt 0) {
                    [void]$sb.Append([System.Text.Encoding]::ASCII.GetString($buf, 0, $n))
                }
            } catch [System.TimeoutException] {
                # cap byte en aquesta finestra: continuem
            }
        }

        $text = $sb.ToString()

        # Si no ha sortit res, provem la polaritat inversa del reset
        if ($text.Trim().Length -eq 0) {
            $sp.DtrEnable = $true
            $sp.RtsEnable = $false
            Start-Sleep -Milliseconds 150
            $sp.DtrEnable = $false
            $sp.RtsEnable = $true

            $deadline = (Get-Date).AddSeconds($Duration)
            while ((Get-Date) -lt $deadline) {
                try {
                    $n = $sp.Read($buf, 0, $buf.Length)
                    if ($n -gt 0) {
                        [void]$sb.Append([System.Text.Encoding]::ASCII.GetString($buf, 0, $n))
                    }
                } catch [System.TimeoutException] { }
            }
            $sp.RtsEnable = $false
            $text = $sb.ToString()
        }

        return $text
    }
    finally {
        if ($sp.IsOpen) { $sp.Close() }
        $sp.Dispose()
    }
}

# ------------------------------------------------------------- tests ------
$Tests = @(
    @{ Env = 'p01_xip';      Dur = 6;  Min = 4;  Name = 'Xip i LED' }
    @{ Env = 'p02_pmu';      Dur = 6;  Min = 4;  Name = 'I2C i PMU' }
    @{ Env = 'p03_lora';     Dur = 6;  Min = 4;  Name = 'Radio SX1276' }
    @{ Env = 'p04_gps';      Dur = 14; Min = 12; Name = 'GPS' }
    @{ Env = 'p05_lorawan';  Dur = 18; Min = 16; Name = 'LoRaWAN (EU868)' }
)
if ($NoLorawan) { $Tests = $Tests | Where-Object { $_.Env -ne 'p05_lorawan' } }

function Get-FirstMatch {
    param([string]$Text, [string]$Pattern, [int]$Group = 1)
    $m = [regex]::Match($Text, $Pattern)
    if ($m.Success) { return $m.Groups[$Group].Value }
    return $null
}

# ------------------------------------------------------------ inici -------
Write-Host ''
Write-Host '=== TEST DE RECEPCIO | T-Beam v1.2 ===' -ForegroundColor Cyan
Write-Host "Projecte : $Root"
Write-Host "pio      : $Pio"

if (-not $Port) {
    $b = Get-BoardPort
    if (-not $b) { throw 'No detecto cap port COM. Connecta la placa amb un cable de dades.' }
    $Port = $b.Port
    Write-Host "Placa    : $($b.Name)"
    Write-Host "Serie    : $($b.Serial)"
} else {
    $all = @(Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match "\($Port\)" })
    if ($all.Count -gt 0) {
        Write-Host "Placa    : $($all[0].Name)"
        Write-Host "Serie    : $(($all[0].DeviceID -split '\\')[-1])"
    }
}
Write-Host "Port     : $Port"
Write-Host ''

$results = @()
$raws = @{}

foreach ($t in $Tests) {
    $dur = if ($Seconds -gt 0) { [Math]::Max($Seconds, $t.Min) } else { $t.Dur }
    Write-Host ("--- {0} ({1}) : compilant i carregant ---" -f $t.Env, $t.Name) -ForegroundColor Yellow

    $upload = (& $Pio run -e $t.Env -t upload 2>&1 | Out-String)
    if ($upload -notmatch 'SUCCESS' -or $LASTEXITCODE -ne 0) {
        Write-Host '    ERROR de compilacio o carrega' -ForegroundColor Red
        $tail = ($upload -split "`n" | Where-Object { $_.Trim().Length -gt 0 } | Select-Object -Last 3) -join ' | '
        Write-Host "    $tail" -ForegroundColor DarkRed
        $results += [pscustomobject]@{ Env = $t.Env; Name = $t.Name; Verdict = 'ERROR'; Detail = 'upload fallit'; Raw = $upload }
        $raws[$t.Env] = $upload
        continue
    }

    Write-Host ("    carregat. Capturant {0} s..." -f $dur)
    $text = Read-BoardSerial -PortName $Port -Duration $dur
    $raws[$t.Env] = $text

    $verdict = 'FAIL'
    $detail  = ''

    switch ($t.Env) {
        'p01_xip' {
            $chip  = Get-FirstMatch $text 'Chip:\s*([^,\r\n]+)'
            $flash = Get-FirstMatch $text 'Flash:\s*(\d+)\s*MB'
            $psram = Get-FirstMatch $text 'PSRAM:\s*(\d+)\s*MB'
            if ($chip -and $flash -eq '4') {
                $verdict = 'OK'
                $detail = "$chip / flash $flash MB / PSRAM $psram MB"
            } else {
                $detail = 'no s''ha llegit la info del xip'
            }
        }
        'p02_pmu' {
            $ic     = Get-FirstMatch $text 'IC_TYPE\(0x03\)\s*=\s*0x([0-9A-Fa-f]{2})'
            $model  = Get-FirstMatch $text 'Model:\s*(\S+)'
            $vbus   = Get-FirstMatch $text 'VBUS\s*(\d+)\s*mV'
            $oled   = if ($text -match '0x3C') { 'si' } else { 'no' }
            if ($model -and $model -ne 'desconegut') {
                $verdict = 'OK'
                $detail = "$model (IC_TYPE 0x$ic) / VBUS $vbus mV / OLED $oled"
            } else {
                $detail = 'la PMU no respon'
            }
        }
        'p03_lora' {
            $begin = Get-FirstMatch $text 'begin\s*=\s*(-?\d+)'
            $chipv = Get-FirstMatch $text 'chip version\s*=\s*0x([0-9A-Fa-f]{2})'
            if ($begin -eq '0') {
                $verdict = 'OK'
                $detail = "begin 0 / chip 0x$chipv"
            } else {
                $detail = "begin = $begin (la radio no respon)"
            }
        }
        'p04_gps' {
            $chars = [regex]::Matches($text, 'chars=(\d+)') |
                     ForEach-Object { [int]$_.Groups[1].Value } |
                     Measure-Object -Maximum
            $max = 0
            if ($chars) { $max = [int]$chars.Maximum }
            $pmu = Get-FirstMatch $text 'PMU\s*=\s*0x([0-9A-Fa-f]{2})'
            if ($max -gt 100) {
                $verdict = 'OK'
                $detail = "NMEA actiu (max chars=$max)"
            } else {
                $detail = "GPS silencios (max chars=$max). Prova GPS_SWEEP 1"
            }
        }
        'p05_lorawan' {
            $joining = if ($text -match 'JOINING') { $true } else { $false }
            $txstart = if ($text -match 'TXSTART') { $true } else { $false }
            $joined  = if ($text -match 'JOINED')  { $true } else { $false }
            if ($joined) {
                $verdict = 'OK'
                $detail = 'JOINED (claus valides) + TX'
            } elseif ($joining -and $txstart) {
                $verdict = 'OK'
                $detail = 'LMIC emissor en EU868 (sense claus valides)'
            } else {
                $detail = 'LMIC no arrenca'
            }
        }
    }

    if ($verdict -eq 'OK') {
        Write-Host "    OK : $detail" -ForegroundColor Green
    } else {
        Write-Host "    $verdict : $detail" -ForegroundColor Red
    }

    $results += [pscustomobject]@{ Env = $t.Env; Name = $t.Name; Verdict = $verdict; Detail = $detail }
}

# ------------------------------------------------------------ fitxa -------
$okCount  = @($results | Where-Object { $_.Verdict -eq 'OK' }).Count
$failCount = @($results | Where-Object { $_.Verdict -ne 'OK' }).Count

$b = Get-BoardPort
$serial = if ($b -and $b.Port -eq $Port) { $b.Serial } else { 'desconegut' }
$stamp  = Get-Date -Format 'yyyyMMdd-HHmm'
$global = if ($failCount -eq 0) { 'APTA' } else { 'REVISAR' }

if (-not (Test-Path $OutDir)) { New-Item -ItemType Directory -Force -Path $OutDir | Out-Null }
$fitxaPath = Join-Path $OutDir ("{0}-{1}.md" -f $stamp, $serial)

$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("# Fitxa de recepcio - T-Beam v1.2")
$lines.Add('')
$lines.Add("| Camp | Valor |")
$lines.Add("|---|---|")
$lines.Add("| Data | $(Get-Date -Format 'yyyy-MM-dd HH:mm') |")
$lines.Add("| Port | $Port |")
$lines.Add("| Numero de serie | $serial |")
$lines.Add("| Equip | $env:COMPUTERNAME |")
$lines.Add("| Usuari | $env:USERNAME |")
$lines.Add("| Resultat global | **$global** ($okCount OK, $failCount amb problemes) |")
$lines.Add('')
$lines.Add("## Resultats")
$lines.Add('')
$lines.Add("| Practica | Contingut | Veredicte | Detall |")
$lines.Add("|---|---|---|---|")
foreach ($r in $results) {
    $lines.Add("| ``$($r.Env)`` | $($r.Name) | $($r.Verdict) | $($r.Detail) |")
}
$lines.Add('')
$lines.Add("## Sortides crues")
foreach ($r in $results) {
    $lines.Add('')
    $lines.Add("### $($r.Env)")
    $lines.Add('```')
    $body = ($raws[$r.Env] -replace "`r", '')
    if ($body.Length -gt 3000) { $body = $body.Substring($body.Length - 3000) }
    $lines.Add($body.Trim())
    $lines.Add('```')
}

Set-Content -Path $fitxaPath -Value $lines -Encoding UTF8

Write-Host ''
Write-Host "=== RESULTAT: $global ($okCount OK, $failCount amb problemes) ===" -ForegroundColor Cyan
Write-Host "Fitxa desada a: $fitxaPath"

if ($Pause) {
    Write-Host ''
    [void](Read-Host 'Prem Enter per tancar')
}

if ($failCount -gt 0) { exit 1 } else { exit 0 }
