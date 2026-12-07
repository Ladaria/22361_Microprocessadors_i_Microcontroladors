# Entorn de pràctiques — Curs de Microcontroladors (T-Beam v1.2)

**Versió 1.2** · congelada el desembre de 2026 · **validada sobre placa real**

Aquest document descriu com muntar l'entorn de VS Code + PlatformIO per al curs.
**No és una guia teòrica**: cada passa s'ha executat i verificat en un Windows 11
sense permisos d'administrador. Les correccions respecte a les guies habituals
estan marcades amb ⚠️.

---

## 1. Versions congelades

| Component | Versió | Per què |
|---|---|---|
| PlatformIO Core | **6.2.0** | Fixada al CI i a les aules |
| `espressif32` | **6.9.0** | Porta Arduino core **2.0.17** (`framework-arduinoespressif32 3.20017.x`) |
| Board ID | `ttgo-t-beam` | 4 MB flash, 1,25 MB de partició d'app (`default.csv`) |
| `jgromes/RadioLib` | **7.8.1** | Compila amb C++11 (verificat); la 8.x és API diferent |
| `lewisxhe/XPowersLib` | **0.3.3** | AXP192 **i** AXP2101 |
| `mikalhart/TinyGPSPlus` | **1.1.0** | Parser NMEA |
| `olikraus/U8g2` | **2.36.18** | OLED SSD1306 a `0x3C` |
| `mcci-catena/MCCI LoRaWAN LMIC library` | **6.1.0** | LoRaWAN 1.0.3 classe A |

**Regla d'or:** les versions només es toquen entre semestres i només el professorat.

### Maquinari real verificat (dues unitats del laboratori)

| Element | Unitat A (`S/N 5435015429`) | Unitat B (`S/N 5874105931`) |
|---|---|---|
| Xip | `ESP32-D0WDQ6-V3` rev3 | `ESP32-D0WDQ6-V3` rev3 |
| Flash / PSRAM | 4 MB / 3 MB | 4 MB / 3 MB |
| Pont USB-sèrie | CH9102 (`1A86:55D4`) | CH9102 (`1A86:55D4`) |
| PMU | **AXP192** (`IC_TYPE 0x03`) | **AXP2101** (`IC_TYPE 0x4A`) |
| Ràdio | SX1276 `0x12` | SX1276 `0x12` |
| OLED (`0x3C`) | present | **absent** |
| GPS | ❌ silenciós (avariat) | ✅ operatiu |

**Conclusió:** el lot és **mixt**. Ni la PMU ni l'OLED ni el GPS es poden
assumir: cal detecció automàtica (ja implementada) i el test de recepció
obligatori per a cada unitat.

---

## 2. Requisits

- Windows 10/11, macOS 12+ o Linux (Ubuntu 22.04+/Debian 12+)
- 8 GB lliures de disc (toolchains + caché)
- Cable USB-C **de dades** (els de només càrrega són la causa nº1 de "no troba el port")
- T-Beam v1.2 + antena LoRa connectada abans d'emetre

---

## 3. Instal·lació a Windows (sense administrador)

### 3.1 Git Portable (recomanat per aules)

```powershell
$ver  = '2.56.1'
$url  = "https://github.com/git-for-windows/git/releases/download/v$ver.windows.1/PortableGit-$ver-64-bit.7z.exe"
$sha  = '9dd04a608ceb5f6ab32a73709e0ecb159d211da71b697c45ff81f6dd0c6b49c7'
$tmp  = Join-Path $env:TEMP "PortableGit-$ver-64-bit.7z.exe"
$dest = Join-Path $env:LOCALAPPDATA 'Programs\Git'

Invoke-WebRequest -Uri $url -OutFile $tmp -UseBasicParsing
if ((Get-FileHash $tmp -Algorithm SHA256).Hash.ToLower() -ne $sha) { throw 'hash incorrecte' }
New-Item -ItemType Directory -Force -Path $dest | Out-Null
& $tmp -o"$dest" -y
[Environment]::SetEnvironmentVariable('Path',
  "$([Environment]::GetEnvironmentVariable('Path','User'));$dest\cmd", 'User')
```

Obre una terminal nova: `git --version` → `git version 2.56.1.windows.1`.

> Alternativa amb admin: `winget install --id Git.Git -e`. Al laboratori depèn
> de la imatge; la versió portable funciona a qualsevol aula bloquejada.

### 3.2 VS Code + extensió

Instal·lador **User Installer** (marca *Add to PATH*) i després:

```powershell
code --install-extension platformio.platformio-ide
```

### 3.3 Fixar el nucli de PlatformIO

⚠️ **No feu mai `pio upgrade` a Windows.** El `pio.exe` en execució no es pot
reemplaçar a si mateix i deixa la instal·lació trencada (`~latformio`,
`ModuleNotFoundError`). Cal fer-ho amb pip:

```powershell
$py = "$env:USERPROFILE\.platformio\penv\Scripts\python.exe"
& $py -m pip install --force-reinstall --no-cache-dir "platformio==6.2.0"
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" --version   # 6.2.0
```

Afegeix `%USERPROFILE%\.platformio\penv\Scripts` al PATH d'usuari per tenir `pio`.

### 3.4 Codificació de la consola

⚠️ Amb locale `cp1252`, `pio pkg list` peta amb `UnicodeEncodeError`.
Solució permanent (o `chcp 65001` abans):

```powershell
[Environment]::SetEnvironmentVariable('PYTHONIOENCODING', 'utf-8', 'User')
```

### 3.5 Plataforma

⚠️ Des de la 6.2.0, `pio pkg install` és **per projecte**; cal `--global`:

```powershell
pio pkg install --global --platform "espressif32@6.9.0"
pio boards ttgo-t-beam
```

### 3.6 Driver USB

La placa pot muntar **CH9102** o **CP210x**. Comprova-ho amb la placa connectada:

```powershell
pio device list
```

- `Silicon Labs CP210x` → driver CP210x (Windows 11 sovint ja el porta).
- `USB-Enhanced-SERIAL CH9102` → driver **WCH CH343/CH9102** (és el cas de la
  placa validada; sortia com a `COM3`).

Al laboratori, preinstal·la **els dos** a la imatge.

---

## 4. macOS i Linux

| Tema | macOS | Linux |
|---|---|---|
| Git | `brew install git` o Xcode CLT | `sudo apt install git` |
| Port | `/dev/cu.usbserial-*` | `/dev/ttyUSB*` (CP210x) o `/dev/ttyACM*` (CH9102) |
| Driver | CP210x: pot caler *Silicon Labs VCP* i aprovar-lo a *Privadesa i seguretat* | Nucli: `cp210x`; CH9102: `ch341` |
| Permisos | no cal | `sudo usermod -aG dialout $USER` + tornar a entrar |
| VS Code | `brew install --cask visual-studio-code` | Preferir `.deb`, **no snap** (el snap no veu els ports) |
| udev | — | `99-platformio-udev.rules` si no apareix el port |

**WSL:** no recomanat per a USB-sèrie (cal `usbipd-win`). Flashejar des de Windows.

---

## 5. Projecte i entorns

```
MICROS_2027/
├── .github/workflows/build.yml
├── docs/
│   ├── entorn.md                  (aquest fitxer)
│   └── recepcio-plaques.md
├── include/
│   ├── board_pins.h               pinout validat
│   ├── board_power.h              PMU + rails (LDO3 = GPS)
│   ├── lorawan_keys.h             parser hex amb rev per DEVEUI/APPEUI
│   ├── secrets.example.h          plantilla (al repositori)
│   └── secrets.h                  claus reals (NO al repositori)
├── src/
│   ├── p01_xip/                   info del xip + LED GPIO4
│   ├── p02_pmu/                   I2C + AXP192/AXP2101
│   ├── p03_lora/                  SX1276 amb RadioLib
│   ├── p04_gps/                   GPS (+ test de recepcio)
│   └── p05_lorawan/               OTAA amb LMIC
├── platformio.ini                 un entorn per practica
└── README.md
```

Cada pràctica és un entorn de PlatformIO:

```powershell
pio run -e p03_lora -t upload
pio device monitor
```

A VS Code també es pot triar l'entorn a la barra d'estat (icona de la formiga).

---

## 6. Configuració crítica de LoRaWAN

```ini
build_flags =
    -DARDUINO_LMIC_PROJECT_CONFIG_H_SUPPRESS
    -DCFG_eu868=1
    -DCFG_sx1276_radio=1
```

⚠️ **Sense `ARDUINO_LMIC_PROJECT_CONFIG_H_SUPPRESS`, LMIC compila en US915**
(porta `CFG_us915=1` al seu `project_config/lmic_project_config.h`). Símptomes:
o error de "dues regions definides", o un join que no acaba mai. És l'error
més freqüent d'aquesta pràctica.

Altres punts verificats:

- `SX1276` de RadioLib 7.8.1 **no té** `getFrequency()` ni `getStatusString()`
  (són API de la 8.x). Fes servir `begin()` i `getChipVersion()`.
- Cal `SPI.begin(LORA_SCLK, LORA_MISO, LORA_MOSI, LORA_CS)` abans del mòdul:
  els pins SPI de la T-Beam no són els per defecte de l'ESP32.
- `getPowerChannelVoltage()` és **protected** a les classes concretes; crida'l
  a través de `XPowersLibInterface*`.

---

## 7. TTN (LoRaWAN comunitari)

1. Compte a `console.cloud.thethings.network` → *Create application*.
2. *Register end device* → **manual**:
   - Frequency plan: **Europe 868 MHz**, **sub-band 1**
   - LoRaWAN **1.0.3**, RP001 1.0.3 rev A
   - Genera DevEUI i AppKey
3. Copia AppEUI/DevEUI/AppKey a `include/secrets.h`.
4. `pio run -e p05_lorawan -t upload` i mira *Live Data*.

**Ordre dels bytes:** TTN mostra DEVEUI/APPEUI en MSB; LMIC els vol en LSB.
`lorawan_keys.h` ho fa amb `rev = true`. L'AppKey **no** s'inverteix.
Si l'uplink surt com `04030201` en lloc de `01020304`, tens el `rev` malament.

**Ús de l'aire:** EU868 subbanda 1, duty cycle 1 %, TTN ≈ 30 s d'aire/dia →
**un uplink cada 2–3 minuts** com a màxim a classe.

---

## 8. Integració contínua

`.github/workflows/build.yml` compila les cinc pràctiques a cada `push`.
El CI crea un `secrets.h` fals a partir de `secrets.example.h` perquè el
repositori no contingui claus.

---

## 9. GPS: estat i protocol de recepció

Resultats reals de les dues unitats:

| Comprovació | Unitat A (AXP192) | Unitat B (AXP2101) |
|---|---|---|
| Rails | `LDO2/LDO3 = 3300 mV`, `enable = 1` | `ALDO4` actiu |
| Pins RX provats | 8 (`34, 39, 36, 15, 13, 4, 25, 35`) | 34 |
| Bytes rebuts | **0** | ~103 B/s (NMEA) |
| Veredicte | mòdul avariat | GPS correcte |

A la unitat A el GPIO34 es llegeix alt en flotant, amb pull-up i amb pull-down
(els GPIO 34–39 de l'ESP32 no tenen pull-down intern real), cosa compatible
amb una línia flotant o en repòs. Amb 8 pins provats i zero bytes, **era una
avaria d'unitat**, no del model.

Implicacions per al curs:

- El GPS **no es pot assumir**: hi ha unitats amb el mòdul present i silenciós.
- Cada placa nova passa pel **test de recepció** (`docs/recepcio-plaques.md`,
  `GPS_SWEEP 1` a `src/p04_gps/main.cpp`).
- Una unitat amb `chars = 0` i rails correctes es **rebutja** (és el cas de la A).

Recorda que el GPS s'alimenta de **LDO3 (AXP192) / ALDO4 (AXP2101)**: sense
`boardPowerInit()` la UART rep zero bytes encara que els pins siguin correctes.

---

## 10. Errors coneguts i solució (tots observats)

| Símptoma | Causa | Solució |
|---|---|---|
| `WinError 32` en `pio upgrade` | `pio.exe` s'està reemplaçant a si mateix | `python -m pip install platformio==6.2.0` |
| `ModuleNotFoundError: platformio` | upgrade interromput (`~latformio`) | esborrar `~latformio*` i reinstal·lar amb pip |
| `pins_arduino.h: No such file` | framework descomprimit a mitges (timeout) | esborrar `packages\framework-arduinoespressif32` i reintentar amb timeout llarg |
| `UnicodeEncodeError` a `pio pkg list` | consola `cp1252` | `PYTHONIOENCODING=utf-8` |
| `NotPlatformIOProjectError` a `pkg install` | falta `--global` a Core 6.2 | `pio pkg install --global ...` |
| No apareix cap port | cable de càrrega / driver | cable de dades; CP210x o CH9102 |
| `Timed out waiting for packet header` | baud de càrrega | `upload_speed = 115200` |
| `more than one region defined` | LMIC amb el seu project_config | `-DARDUINO_LMIC_PROJECT_CONFIG_H_SUPPRESS` |
| Join etern (`JOINING` i res) | compilat en US915 o claus invertides | revisa flags i `rev` |
| GPS `chars=0` | rails apagats o mòdul absent | `boardPowerInit()`; després test de recepció |
| `Brownout detector` | pic de corrent en TX LoRa | bateria carregada o font USB potent |
| Build molt lent | antivirus / disc de xarxa | exclusió de `~\.platformio`; disc local |

---

## 11. Imatge de laboratori

1. Instal·la tot amb un usuari de referència i **sense admin**.
2. Preescalfa: `pio run -e p01_xip` … `-e p05_lorawan` (baixa toolchain i libs).
3. Copia `%USERPROFILE%\.platformio` a la imatge.
4. Driver **CP210x i CH9102** preinstal·lats.
5. Exclusió d'antivirus sobre `%USERPROFILE%\.platformio` (requereix admin, es fa un cop).
6. Prova-ho amb un usuari sense privilegis en un equip verge.

Si no es pot instal·lar res: VS Code Portable + `PLATFORMIO_CORE_DIR` en una
carpeta d'escriptura.

---

## 12. Checklist d'acceptació

- [ ] `git --version`, `code --version`, `pio --version` (6.2.0)
- [ ] `pio pkg list --global` mostra `espressif32 @ 6.9.0`
- [ ] Les 5 pràctiques compilen (`pio run -e pNN...`)
- [ ] `p01_xip`: xip `ESP32-D0WDQ6-V3`, 4 MB, LED GPIO4 parpelleja
- [ ] `p02_pmu`: `0x34` + `0x3C`, `IC_TYPE` i tensions
- [ ] `p03_lora`: `begin = 0`, `chip version = 0x12`
- [ ] `p04_gps`: `chars > 0` (o constància que el lot no en té)
- [ ] `p05_lorawan`: `EV_JOINING` (i `EV_JOINED` amb claus reals)
- [ ] `secrets.h` no apareix a `git status`
- [ ] CI en verd
