#include <Arduino.h>
#include <TinyGPSPlus.h>
#include "board_pins.h"
#include "board_power.h"

// Practica 04: GPS per UART1.
//
// IMPORTANT: el GPS s'alimenta de LDO3 (AXP192) / ALDO4 (AXP2101).
// Sense boardPowerInit() la UART rep ZERO bytes encara que els pins
// siguin correctes. Es el error mes frequent d'aquesta practica.
//
// Posa GPS_SWEEP a 1 per fer el TEST DE RECEPCIO del lot: prova 8 pins
// RX i diu per quin arriben bytes (util quan el GPS no respon).

#define GPS_SWEEP 0

XPowersAXP192  pmu192;
XPowersAXP2101 pmu2101;
TinyGPSPlus    gps;
HardwareSerial GPSSerial(1);

#if GPS_SWEEP
static const uint8_t CANDIDATS[] = { 34, 39, 36, 15, 13, 4, 25, 35 };
#endif

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("=== P04: GPS ===");

    uint8_t model = boardPowerInit(pmu192, pmu2101);
    Serial.printf("PMU = 0x%02X %s\n", model,
                  model == XPOWERS_AXP192  ? "(AXP192)"  :
                  model == XPOWERS_AXP2101 ? "(AXP2101)" : "(ERROR)");
    if (model == 0) {
        Serial.println("ERROR: PMU no inicialitzada, el GPS no tindra alimentacio");
        return;
    }

    // El modul GPS triga a arrencar despres d'encendre el rail.
    delay(2000);

#if GPS_SWEEP
    Serial.println("-- test de recepcio: escombrat de pins RX --");
    for (uint8_t i = 0; i < sizeof(CANDIDATS); i++) {
        GPSSerial.end();
        GPSSerial.begin(GPS_BAUD, SERIAL_8N1, CANDIDATS[i], GPS_TX_PIN);
        delay(50);

        uint32_t n = 0;
        const uint32_t t0 = millis();
        while (millis() - t0 < 4000) {
            while (GPSSerial.available()) { GPSSerial.read(); n++; }
        }
        Serial.printf("  RX %2u : %6lu bytes\n", CANDIDATS[i], (unsigned long)n);
    }
    Serial.println("-- fi de l'escombrat --");
#endif

    GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    Serial.printf("UART1 a %d bauds, RX=%d TX=%d\n", GPS_BAUD, GPS_RX_PIN, GPS_TX_PIN);
    Serial.println("Sort a l'exterior per obtenir fix.");
}

void loop() {
    while (GPSSerial.available()) {
        gps.encode(GPSSerial.read());
    }

    static uint32_t t = 0;
    if (millis() - t > 2000) {
        t = millis();
        Serial.printf("chars=%lu sats=%d fix=%d lat=%.5f lon=%.5f\n",
                      (unsigned long)gps.charsProcessed(),
                      gps.satellites.value(),
                      gps.location.isValid() ? 1 : 0,
                      gps.location.lat(),
                      gps.location.lng());
    }
}
