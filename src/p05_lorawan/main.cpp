#include <Arduino.h>
#include <SPI.h>
#include <lmic.h>
#include <hal/hal.h>
#include "board_pins.h"
#include "board_power.h"
#include "secrets.h"
#include "lorawan_keys.h"

// Practica 05: LoRaWAN OTAA amb LMIC (EU868, subbanda 1).
//
// Les claus es posen a include/secrets.h (copiat de secrets.example.h).
// MAI al repositori.
//
// Regió: es fixa amb build_flags al platformio.ini:
//   -DARDUINO_LMIC_PROJECT_CONFIG_H_SUPPRESS -DCFG_eu868=1
// Sense aixo LMIC compila en US915 i el join no acaba mai.

XPowersAXP192  pmu192;
XPowersAXP2101 pmu2101;

static u1_t APPEUI[8], DEVEUI[8], APPKEY[16];

void os_getArtEui(u1_t* b) { memcpy(b, APPEUI, 8); }
void os_getDevEui(u1_t* b) { memcpy(b, DEVEUI, 8); }
void os_getDevKey(u1_t* b) { memcpy(b, APPKEY, 16); }

const lmic_pinmap lmic_pins = {
    .nss  = LORA_CS,
    .rxtx = LMIC_UNUSED_PIN,
    .rst  = LORA_RST,
    .dio  = { LORA_DIO0, LORA_DIO1, LMIC_UNUSED_PIN },
};

osjob_t sendjob;

static const char* evName(ev_t e) {
    switch (e) {
        case EV_JOINING:         return "JOINING";
        case EV_JOINED:          return "JOINED";
        case EV_JOIN_FAILED:     return "JOIN_FAILED";
        case EV_TXSTART:         return "TXSTART";
        case EV_TXCOMPLETE:      return "TXCOMPLETE";
        case EV_RXSTART:         return "RXSTART";
        case EV_JOIN_TXCOMPLETE: return "JOIN_TXCOMPLETE";
        default:                 return "ALTRES";
    }
}

void onEvent(ev_t e) {
    Serial.printf("EV %2d  %s\n", (int)e, evName(e));
}

void doSend(osjob_t* j) {
    uint8_t payload[4] = { 0x01, 0x02, 0x03, 0x04 };
    LMIC_setTxData2(1, payload, sizeof(payload), 0);
}

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("=== P05: LoRaWAN OTAA ===");

    uint8_t model = boardPowerInit(pmu192, pmu2101);
    Serial.printf("PMU = 0x%02X\n", model);
    delay(500);

    SPI.begin(LORA_SCLK, LORA_MISO, LORA_MOSI, LORA_CS);

    hexToBytes(LORAWAN_APPEUI, APPEUI, 8,  true);   // TTN: MSB -> LSB
    hexToBytes(LORAWAN_DEVEUI, DEVEUI, 8,  true);   // TTN: MSB -> LSB
    hexToBytes(LORAWAN_APPKEY, APPKEY, 16, false);  // AppKey: tal qual
    Serial.printf("DevEUI (com el mostra TTN) = %s\n", LORAWAN_DEVEUI);

    os_init();
    LMIC_reset();
    LMIC_setLinkCheckMode(0);
    LMIC_setDrTxpow(DR_SF7, 14);

    Serial.println("LMIC inicialitzat, intentant join...");
    doSend(&sendjob);
}

void loop() {
    os_runloop_once();
}
