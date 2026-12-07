#include <Arduino.h>
#include "board_pins.h"

// Practica 01: informacio del xip i prova del LED de la placa.
// La T-Beam te LED a GPIO4 (actiu en LOW), no cal cap LED extern.
void setup() {
    Serial.begin(115200);
    delay(300);

    pinMode(BOARD_LED, OUTPUT);
    digitalWrite(BOARD_LED, LED_OFF);

    Serial.println("=== P01: informacio del xip ===");
    Serial.printf("Chip: %s rev%d, %d nuclis\n",
                  ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
    Serial.printf("Flash: %u MB, PSRAM: %u MB\n",
                  ESP.getFlashChipSize() / 1048576, ESP.getPsramSize() / 1048576);
    Serial.printf("Freq CPU: %u MHz\n", getCpuFrequencyMhz());
    Serial.printf("SDK: %s\n", ESP.getSdkVersion());
    Serial.println("=== FI ===");
}

void loop() {
    digitalWrite(BOARD_LED, LED_ON);
    delay(200);
    digitalWrite(BOARD_LED, LED_OFF);
    delay(1800);
}
