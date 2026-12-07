# MICROS 2027 — Pràctiques de microcontroladors (LilyGo T-Beam v1.2)

Material del curs de microcontroladors per al grau de Telemàtica.

**Entorn:** VS Code + PlatformIO · `espressif32@6.9.0` (Arduino core 2.0.17) ·
RadioLib 7.8.1 · LMIC 6.1.0 en EU868 · partició `default.csv`.

## Posada en marxa

1. Segueix `docs/entorn.md` (instal·lació validada, sense admin a Windows).
2. Copia les claus:

   ```powershell
   Copy-Item include\secrets.example.h include\secrets.h
   ```

3. Compila i carrega una pràctica:

   ```powershell
   pio run -e p02_pmu -t upload
   pio device monitor
   ```

## Pràctiques

| Entorn | Contingut | Criteri d'èxit |
|---|---|---|
| `p01_xip` | Info del xip, LED GPIO4 | `ESP32-D0WDQ6-V3`, 4 MB, LED parpelleja |
| `p02_pmu` | I2C + AXP192/AXP2101 | `0x34` (+`0x3C`), `IC_TYPE`, tensions |
| `p03_lora` | SX1276 amb RadioLib | `begin = 0`, `chip 0x12` |
| `p04_gps` | GPS amb rails encesos | `chars > 0` |
| `p05_lorawan` | OTAA LMIC a TTN | `EV_JOINED` + uplink |

## Abans de repartir plaques

Executa `docs/recepcio-plaques.md`. **De dues unitats provades, una tenia el GPS
avariat i l'altra anava bé; una era AXP192 i l'altra AXP2101, i només una tenia
OLED.** El lot és mixt: no donis res per fet sense provar-ho.

## Estructura

- `include/board_pins.h` — pinout validat
- `include/board_power.h` — PMU i rails (LDO3/ALDO4 alimenten el GPS)
- `include/lorawan_keys.h` — conversió de claus TTN (MSB→LSB)
- `docs/entorn.md` — guia d'instal·lació i errors coneguts
- `docs/recepcio-plaques.md` — protocol de validació de lots

## Llicència i ús

Material docent. Les claus de dispositiu (`include/secrets.h`) no es versionen.
