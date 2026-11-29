// ---------------------------------------------------------------------------
// Палитра интерфейса, общая для всех экранов и модулей прошивки.
// ---------------------------------------------------------------------------
#pragma once

#include <Arduino.h>

static constexpr uint16_t uiRgb(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

static constexpr uint16_t LC_BG     = uiRgb(9, 12, 20);
static constexpr uint16_t LC_PANEL  = uiRgb(24, 30, 44);
static constexpr uint16_t LC_PANEL2 = uiRgb(44, 54, 76);
static constexpr uint16_t LC_ACCENT = uiRgb(0, 196, 255);
static constexpr uint16_t LC_TEXT   = uiRgb(234, 240, 250);
static constexpr uint16_t LC_MUTED  = uiRgb(120, 134, 158);
static constexpr uint16_t LC_OK     = uiRgb(40, 220, 130);
static constexpr uint16_t LC_ERR    = uiRgb(255, 76, 76);
static constexpr uint16_t LC_WARN   = uiRgb(255, 190, 60);
