#pragma once
// Pinout de la T-Beam v1.1/v1.2 (ESP32 + SX1276), validat sobre placa real.
// Referencia: Xinyuan-LilyGO/TTGO-T-Beam, examples/GPS/TinyGPS_Example/utilities.h
//
// ATENCIO: el GPS NO s'alimenta sol. Va penjat de LDO3 (AXP192) o ALDO4
// (AXP2101). Cal cridar boardPowerInit() abans de fer-lo servir.

// I2C (PMU + OLED)
#define I2C_SDA         21
#define I2C_SCL         22
#define PMU_I2C_ADDR    0x34
#define OLED_I2C_ADDR   0x3C

#define PMU_IRQ         35
#define OLED_RST        16
#define BUTTON_PIN      38

// LED de la placa (existeix a la T-Beam; actiu en LOW)
#define BOARD_LED        4
#define LED_ON         LOW
#define LED_OFF       HIGH

// Radio SX1276
#define LORA_SCLK        5
#define LORA_MISO       19
#define LORA_MOSI       27
#define LORA_CS         18
#define LORA_RST        23
#define LORA_DIO0       26
#define LORA_DIO1       33
#define LORA_DIO2       32
#define LORA_BUSY       32

// GPS per UART1
#define GPS_RX_PIN      34   // ESP32 RX  <- GPS TX
#define GPS_TX_PIN      12   // ESP32 TX  -> GPS RX
#define GPS_BAUD      9600
