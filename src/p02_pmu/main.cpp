#include <Arduino.h>
#include <Wire.h>
#include <XPowersLib.h>
#include "board_pins.h"

// Practica 02: escombrat I2C i identificacio de la PMU.
// Validat: T-Beam v1.2 amb AXP192 retorna IC_TYPE = 0x03;
//          AXP2101 retorna 0x4A (XPOWERS_AXP2101_CHIP_ID).
XPowersAXP192  pmu192;
XPowersAXP2101 pmu2101;

void setup() {
    Serial.begin(115200);
    delay(300);
    Wire.begin(I2C_SDA, I2C_SCL);
    delay(200);

    Serial.println("=== P02: I2C + PMU ===");

    Serial.println("-- escombrat I2C --");
    for (uint8_t a = 1; a < 127; a++) {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0) {
            Serial.printf("  dispositiu a 0x%02X", a);
            if (a == PMU_I2C_ADDR)  Serial.print("  (PMU)");
            if (a == OLED_I2C_ADDR) Serial.print("  (OLED)");
            Serial.println();
        }
    }

    // Identificacio pel registre IC_TYPE (0x03)
    uint8_t id = 0xFF;
    Wire.beginTransmission(PMU_I2C_ADDR);
    Wire.write(0x03);
    if (Wire.endTransmission(false) == 0 &&
        Wire.requestFrom((uint8_t)PMU_I2C_ADDR, (uint8_t)1) == 1) {
        id = Wire.read();
    }
    Serial.printf("-- PMU IC_TYPE(0x03) = 0x%02X --\n", id);

    XPowersLibInterface* pmu = nullptr;
    if (id == 0x4A) {
        if (pmu2101.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) pmu = &pmu2101;
    } else {
        if (pmu192.begin(Wire, AXP192_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) pmu = &pmu192;
    }

    if (pmu == nullptr) {
        Serial.println("ERROR: la PMU no respon");
        return;
    }

    Serial.printf("Model: %s\n",
                  pmu->getChipModel() == XPOWERS_AXP192  ? "AXP192"  :
                  pmu->getChipModel() == XPOWERS_AXP2101 ? "AXP2101" : "desconegut");

    // Els getters de canals son publics a la interficie, protected a les
    // classes concretes: per aixo es fan servir a traves de 'pmu'.
    pmu->enableVbusVoltageMeasure();
    pmu->enableBattVoltageMeasure();
    delay(100);

    Serial.printf("VBUS %u mV (%s) | BAT %u mV | %d %%\n",
                  pmu->getVbusVoltage(),
                  pmu->isVbusIn() ? "USB" : "bateria",
                  pmu->getBattVoltage(),
                  pmu->getBatteryPercent());

    Serial.println("=== FI ===");
}

void loop() {
    delay(1000);
}
