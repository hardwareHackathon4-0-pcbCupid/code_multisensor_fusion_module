#pragma once
#include <Arduino.h>

// Verify these GPIO numbers against your Glyph-S3 variant pinout:
static constexpr int PIN_LASER_1 = 15;      // Schematic: D15 -> l1 (J4)
static constexpr int PIN_LASER_2 = 16;      // Schematic: D16 -> l2 (J5)
static constexpr int PIN_SOLAR_VS1 = 8;     // Schematic: A8  -> Vs1 (J4)

// Adjust to match your Vs1 voltage divider ratio to 3.3V ADC input
static constexpr float ADC_VREF = 3.3f;
static constexpr float ADC_MAX = 4095.0f;
static constexpr float SOLAR_DIVIDER_SCALE = 1.0f;

static constexpr uint16_t HTTP_PORT = 80;
static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
