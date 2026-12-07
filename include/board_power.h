#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <XPowersLib.h>
#include "board_pins.h"

// Inicialitza la PMU i encen els rails que alimenten radio i GPS.
// A la T-Beam v1.2 el GPS NO s'alimenta sol: va penjat de LDO3 (AXP192)
// o d'ALDO4 (AXP2101). Sense aixo la UART del GPS rep zero bytes.
// Retorna el model de xip (XPOWERS_AXP192 / XPOWERS_AXP2101) o 0 si falla.
inline uint8_t boardPowerInit(XPowersAXP192& p192, XPowersAXP2101& p2101) {
    Wire.begin(I2C_SDA, I2C_SCL);
    delay(50);

    uint8_t id = 0;
    Wire.beginTransmission(0x34);
    Wire.write(0x03);                       // registre IC_TYPE
    if (Wire.endTransmission(false) == 0 &&
        Wire.requestFrom((uint8_t)0x34, (uint8_t)1) == 1) {
        id = Wire.read();
    }

    XPowersLibInterface* pmu = nullptr;
    if (id == 0x4A) {                       // AXP2101
        if (p2101.begin(Wire, AXP2101_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) pmu = &p2101;
    } else {                                // AXP192
        if (p192.begin(Wire, AXP192_SLAVE_ADDRESS, I2C_SDA, I2C_SCL)) pmu = &p192;
    }
    if (pmu == nullptr) return 0;

    if (pmu->getChipModel() == XPOWERS_AXP192) {
        pmu->setPowerChannelVoltage(XPOWERS_LDO2, 3300);   // radio
        pmu->enablePowerOutput(XPOWERS_LDO2);
        pmu->setPowerChannelVoltage(XPOWERS_LDO3, 3300);   // GPS
        pmu->enablePowerOutput(XPOWERS_LDO3);
    } else {
        pmu->setPowerChannelVoltage(XPOWERS_ALDO2, 3300);  // radio
        pmu->enablePowerOutput(XPOWERS_ALDO2);
        pmu->setPowerChannelVoltage(XPOWERS_ALDO3, 3300);
        pmu->enablePowerOutput(XPOWERS_ALDO3);
        pmu->setPowerChannelVoltage(XPOWERS_ALDO4, 3300);  // GPS
        pmu->enablePowerOutput(XPOWERS_ALDO4);
    }

    pmu->enableVbusVoltageMeasure();
    delay(100);
    return pmu->getChipModel();
}
