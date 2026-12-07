# Protocol de recepció de plaques (2 minuts per unitat)

Objectiu: detectar lots defectuosos **abans** que arribin a l'alumnat.
Especialment crític amb el GPS: hi ha unitats amb el mòdul present i silenciós.

## Automatització (recomanat)

Des de **PowerShell**:

```powershell
.\tools\recepcio.ps1 -Pause
```

Des de **cmd.exe** o amb **doble clic** (obre la finestra i no la tanca):

```cmd
recepcio.cmd
```

Si la política d'execució et bloqueja el `.ps1`, la forma explícita és:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\recepcio.ps1 -Pause
```

Què fa:

- Detecta el port automàticament (CH9102 o CP210x).
- Compila i carrega les cinc pràctiques (`p01_xip` … `p05_lorawan`).
- Captura la sèrie i valida els resultats.
- Desa una fitxa a `docs/recepcio/AAAAMMDD-HHMM-<sèrie>.md`.
- Retorna codi **0** si tot és correcte i **1** si alguna cosa falla (útil per a lots).

Opcions: `-Port COM4`, `-Seconds 10`, `-NoLorawan`, `-Pause`.

> `-Pause` és imprescindible si l'executeu en una finestra nova: el script acaba
> amb `exit`, i `exit` tanca el procés encara que s'usi `-NoExit` de PowerShell.

> La carpeta `docs/recepcio/` és al `.gitignore`: les fitxes són registre
> d'inventari, no codi del curs.

## Material

- Placa T-Beam v1.2, cable USB de dades, antena LoRa connectada.
- Entorn instal·lat (`pio` operatiu).

## Procediment manual

### 1. Identificació (P01)

```powershell
pio run -e p01_xip -t upload
pio device monitor
```

Anota:

| Camp | Esperat | Valor |
|---|---|---|
| Xip | `ESP32-D0WDQ6-V3` o similar | |
| Flash | 4 MB | |
| PSRAM | 3–4 MB | |
| LED GPIO4 | parpelleja | |

### 2. PMU (P02)

```powershell
pio run -e p02_pmu -t upload
pio device monitor
```

| Camp | Esperat | Valor |
|---|---|---|
| I2C | `0x34` (PMU), `0x3C` (OLED si n'hi ha) | |
| `IC_TYPE` | `0x03` = AXP192 · `0x4A` = AXP2101 | |
| VBUS | 4400–5200 mV amb USB | |
| BAT | > 3500 mV si hi ha bateria | |

**Anota `IC_TYPE` a l'etiqueta de la placa.** Si el lot és mixt, l'alumnat ho ha de saber.

### 3. Ràdio (P03)

```powershell
pio run -e p03_lora -t upload
pio device monitor
```

| Camp | Esperat |
|---|---|
| `begin` | `0` |
| `chip version` | `0x12` |

### 4. GPS (P04) — el test que descarta lots

Posa `#define GPS_SWEEP 1` a `src/p04_gps/main.cpp` i:

```powershell
pio run -e p04_gps -t upload
pio device monitor
```

| Resultat | Interpretació | Acció |
|---|---|---|
| Algun `RX nn : >0 bytes` | GPS OK (pin alternatiu) | Anotar el pin i ajustar `board_pins.h` |
| Tots `0 bytes` | GPS silenciós | **Rebutjar la unitat** o marcar-la sense GPS |

Torna a deixar `GPS_SWEEP 0` quan acabis.

### 5. Registre

Per cada placa:

```
S/N: ____________   IC_TYPE: 0x___   Xip: __________
Flash: ___ MB       Ràdio: 0x12  Sí/No   GPS: OK / SILENCIÓS
Data: __________    Revisat per: __________
```

## Criteri de rebuig

- `begin != 0` a la ràdio.
- GPS silenciós amb els rails correctes (després de confirmar `LDO3` a P02).
- Xip o flash diferents de l'especificat.
- Port USB inestable o caigudes en càrrega repetides.

## Nota per a la compra

Al plec de compra, exigir explícitament:

- PMU **AXP192 o AXP2101** (indicar quina, o acceptar detecció automàtica).
- **GPS muntat i funcional** (NEO-6M/M8N/M10).
- Pont USB-sèrie **CP210x o CH9102**.
- OLED **muntat** (o demanar-lo a part).
