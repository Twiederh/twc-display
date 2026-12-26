// Ersatz für das Display: zeichnet in den Speicher des Macs
#pragma once
#include <Arduino.h>
#include <cmath>
class TFT_eSPI {
 public:
  static const int B = 240, H = 40;
  uint16_t p[B * H];
  void fillSprite(uint16_t c) { for (auto &x : p) x = c; }
  void drawPixel(int x, int y, uint32_t c) { if (x >= 0 && y >= 0 && x < B && y < H) p[y * B + x] = c; }
  void drawFastHLine(int x, int y, int w, uint32_t c) { while (w-- > 0) drawPixel(x++, y, c); }
  void drawFastVLine(int x, int y, int h, uint32_t c) { while (h-- > 0) drawPixel(x, y++, c); }
  static uint16_t misch(float a, uint16_t v, uint16_t h) {
    auto m = [a](int x, int y) { return (int)(x * a + y * (1 - a) + .5f); };
    return m(v >> 11, h >> 11) << 11 | m(v >> 5 & 63, h >> 5 & 63) << 5 | m(v & 31, h & 31);
  }
  void drawSmoothArc(int x, int y, int r, int ir, uint32_t a, uint32_t e, uint32_t fg, uint32_t bg, bool rund) {
    float m = (r + ir) / 2.f, d = (r - ir) / 2.f;
    auto punkt = [&](float w, float &px, float &py) { px = x - m * sinf(w * M_PI / 180); py = y + m * cosf(w * M_PI / 180); };
    float ax, ay, ex, ey; punkt(a, ax, ay); punkt(e, ex, ey);
    for (int j = 0; j < H; j++) for (int i = 0; i < B; i++) {
      float n = 0;
      for (int k = 0; k < 16; k++) {
        float X = i + (k % 4) / 4.f - .375f, Y = j + (k / 4) / 4.f - .375f, q = hypotf(X - x, Y - y);
        float w = atan2f(-(X - x), Y - y) * 180 / M_PI; if (w < 0) w += 360;
        bool in = q <= r && q >= ir && w >= a && w <= e;
        if (rund) in = in || hypotf(X - ax, Y - ay) <= d || hypotf(X - ex, Y - ey) <= d;
        n += in;
      }
      if (n) p[j * B + i] = misch(n / 16, fg, p[j * B + i]);
    }
  }
};
