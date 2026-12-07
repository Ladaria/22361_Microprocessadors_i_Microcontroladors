#pragma once
#include <Arduino.h>
#include <stdlib.h>

// Converteix una cadena hex a bytes.
// DEVEUI/APPEUI: TTN les mostra MSB-first, LMIC les vol LSB-first (rev = true).
// APPKEY no s'inverteix mai (rev = false).
inline void hexToBytes(const char* hex, uint8_t* out, size_t n, bool rev) {
    for (size_t i = 0; i < n; i++) {
        size_t src = rev ? (n - 1 - i) : i;
        char b[3] = { hex[src * 2], hex[src * 2 + 1], 0 };
        out[i] = (uint8_t)strtoul(b, nullptr, 16);
    }
}
