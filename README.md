# Pràctiques de 22361 Microprocessadors i Microcontroladors (LilyGo T-Beam v1.2)

Material del curs 22361 Microprocessadors i Microcontroladors del grau de Telemàtica de la Universitat de les Illes Balears.

**Entorn de programació:** VS Code + PlatformIO · `espressif32@6.9.0` (Arduino core 2.0.17) · RadioLib 7.8.1 · LMIC 6.1.0 usant la freqüència EU868.

## Posada en marxa de l'entorn de programació

1. Segueix les indicacions de `docs/entorn.md` (procés d'instal·lació validat, sense ser necessari el nivell d'administrador a Windows. També hi ha indicacions per OSx i Linux).

2. Copia les claus per accedir als serveis LORAWAN:

   ```powershell
   Copy-Item include\secrets.example.h include\secrets.h
   ```

3. Per compilar i carregar un codi d'inici de `src/pXX_funcio`  :

   ```powershell
   pio run -e p02_pmu -t upload
   pio device monitor
   ```

## codis d'inici

| Entorn | Contingut | Criteri d'èxit |
|---|---|---|
| `p01_xip` | Ofereix la info del xip i actua sobre el LED GPIO4 | `ESP32-D0WDQ6-V3`, 4 MB, LED parpelleja |
| `p02_pmu` | Accés al bus I2C + activa el gestor d'energia AXP192/AXP2101 | `0x34` (+`0x3C`), `IC_TYPE`, llegeix els valors de les tensions |
| `p03_lora` | Comprova el funcionament del transmissor SX1276 amb RadioLib | `begin = 0`, `chip 0x12` |
| `p04_gps` | Comprova el funcionament del GPS amb alimentació encesa | `chars > 0` |
| `p05_lorawan` | Es connecta com a dispostiu OTAA LMIC a la xarxa TTN | `EV_JOINED` + uplink |

## Per validar que la placa entrenadora funciona correctament

Executa les indicacions de `docs/recepcio-plaques.md`.

## Estructura del repositori

- `include/board_pins.h` — pinout validat
- `include/board_power.h` — PMU i rails (LDO3/ALDO4 alimenten el GPS)
- `include/lorawan_keys.h` — conversió de claus TTN (MSB→LSB)
- `docs/entorn.md` — guia d'instal·lació de l'entorn i errors coneguts
- `docs/recepcio-plaques.md` — protocol de validació de la placa entrenadora

## Llicència i ús

Material docent de l'assignatura generat específicament pels alumnes de l'assignatura. Es dona accés amb llicència oberta. 

Les claus de dispositiu (`include/secrets.h`) no es versionen.
