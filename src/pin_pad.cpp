// ---------------------------------------------------------------------------
//  Экран ввода PIN-кода (общий для разблокировки и служебного режима)
//
//  Тёмный фон, поле со звёздочками и сетка 3x4: цифры 0-9, OK, удаление.
//  Клавиши крупные (46x44), экран не перерисовывается целиком при каждом
//  нажатии — только поле и строка ошибки.
// ---------------------------------------------------------------------------

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <CST816_TouchLib.h>

#include "app_shared.h"
#include "ui_theme.h"
#include "pin_pad.h"

namespace {

struct PadBtn {
  int16_t x, y, w, h;
};

const char *const DIGITS[10] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};

const PadBtn KEY[10] = {
    {8, 100, 46, 44},  {62, 100, 46, 44},  {116, 100, 46, 44},
    {8, 148, 46, 44},  {62, 148, 46, 44},  {116, 148, 46, 44},
    {8, 196, 46, 44},  {62, 196, 46, 44},  {116, 196, 46, 44},
    {8, 244, 46, 44}};

const PadBtn BTN_OK{62, 244, 46, 44};
const PadBtn BTN_DEL{116, 244, 46, 44};
const PadBtn FIELD{10, 58, 150, 34};

const uint8_t PIN_MAX = 16;

String pin;
bool bad = false;

bool inside(const PadBtn &b, int16_t x, int16_t y) {
  return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

void drawKey(const PadBtn &b, const char *label, uint16_t border, uint16_t fg,
             uint8_t font) {
  tft.fillRoundRect(b.x, b.y, b.w, b.h, 8, LC_PANEL);
  tft.drawRoundRect(b.x, b.y, b.w, b.h, 8, border);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(fg, LC_PANEL);
  tft.drawString(label, b.x + b.w / 2, b.y + b.h / 2 + 1, font);
  tft.setTextDatum(TL_DATUM);
}

void drawField() {
  tft.fillRoundRect(FIELD.x, FIELD.y, FIELD.w, FIELD.h, 8, LC_PANEL);
  tft.drawRoundRect(FIELD.x, FIELD.y, FIELD.w, FIELD.h, 8,
                    bad ? LC_ERR : LC_PANEL2);

  String dots;
  for (uint16_t i = 0; i < pin.length() && i < 9; ++i) dots += "*";

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(LC_TEXT, LC_PANEL);
  tft.drawString(dots, FIELD.x + FIELD.w / 2, FIELD.y + FIELD.h / 2 + 2, 4);
  tft.setTextDatum(TL_DATUM);
}

void drawErrorLine() {
  tft.fillRect(0, 294, 170, 14, LC_BG);
  if (!bad) return;
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(LC_ERR, LC_BG);
  tft.drawString("WRONG PIN", 85, 301, 1);
  tft.setTextDatum(TL_DATUM);
}

void drawScreen() {
  tft.setTextSize(1);   // drawString(font) масштабируется текущим размером
  tft.fillScreen(LC_BG);

  tft.fillRect(0, 0, 170, 34, LC_PANEL);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(LC_ACCENT, LC_PANEL);
  tft.drawString("PIN", 10, 9, 2);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(LC_MUTED, LC_BG);
  tft.drawString("ENTER CODE", 85, 46, 1);
  tft.setTextDatum(TL_DATUM);

  drawField();
  for (uint8_t i = 0; i < 10; ++i) drawKey(KEY[i], DIGITS[i], LC_PANEL2, LC_TEXT, 2);
  drawKey(BTN_OK, "OK", LC_ACCENT, LC_ACCENT, 2);
  drawKey(BTN_DEL, "<", LC_PANEL2, LC_TEXT, 2);
  drawErrorLine();
}

// Возвращает true, когда введён верный код.
bool handleTap(int16_t x, int16_t y, const char *expected) {
  for (uint8_t i = 0; i < 10; ++i) {
    if (inside(KEY[i], x, y)) {
      if (pin.length() < PIN_MAX) {
        pin += DIGITS[i];
        bad = false;
        drawField();
        drawErrorLine();
      }
      return false;
    }
  }

  if (inside(BTN_DEL, x, y)) {
    if (pin.length()) pin.remove(pin.length() - 1);
    bad = false;
    drawField();
    drawErrorLine();
    return false;
  }

  if (inside(BTN_OK, x, y)) {
    if (pin == String(expected)) return true;
    Serial.println("[pin] wrong code");
    pin = "";
    bad = true;
    drawField();
    drawErrorLine();
    delay(700);
    bad = false;
    drawField();
    drawErrorLine();
  }
  return false;
}

}  // namespace

void pinPadRun(const char *expectedPin) {
  pin = "";
  bad = false;
  drawScreen();

  // Подсветка ведёт себя как на любом экране блокировки: гаснет через 30 с
  // бездействия, а первое касание только возвращает её.
  const unsigned long idleMs = 30000;
  unsigned long lastActive = millis();

  for (;;) {
    if (backlight && millis() - lastActive > idleMs) {
      backlight = 0;
      digitalWrite(displayPort, LOW);
    }

    oTouch.control();
    if (oTouch.hadTouch()) {
      // Библиотека отдаёт координаты как (вертикаль, горизонталь).
      int vertical = 0, horizontal = 0;
      oTouch.getLastTouchPosition(vertical, horizontal);

      if (!backlight) {          // касание только включает подсветку
        backlight = 1;
        digitalWrite(displayPort, HIGH);
        lastActive = millis();
        continue;
      }

      lastActive = millis();
      if (handleTap((int16_t)horizontal, (int16_t)vertical, expectedPin)) return;
    }
    delay(8);
  }
}
