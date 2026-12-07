#include <Arduino.h>
#include <SPI.h>
#include <RadioLib.h>
#include "board_pins.h"

// Practica 03: presencia i resposta del SX1276.
// Els pins SPI de la T-Beam NO son els per defecte de l'ESP32: cal
// inicialitzar SPI amb els pins propis ABANS de crear el modul.
SX1276 radio = new Module(LORA_CS, LORA_DIO0, LORA_RST, LORA_DIO1);

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("=== P03: radio SX1276 ===");

    SPI.begin(LORA_SCLK, LORA_MISO, LORA_MOSI, LORA_CS);

    int16_t st = radio.begin(868.1, 125.0, 9, 7, 0x12, 10);
    Serial.printf("begin = %d\n", st);

    if (st == RADIOLIB_ERR_NONE) {
        // Esperat en un SX1276: 0x12
        Serial.printf("chip version = 0x%02X\n", radio.getChipVersion());
        Serial.println("Radio OK");
    } else {
        Serial.println("ERROR: la radio no respon. Revisa pins i alimentacio.");
    }

    Serial.println("=== FI ===");
}

void loop() {
    delay(1000);
}
