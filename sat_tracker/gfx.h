// Zeichnen mit geglätteten Kanten in einen RGB565-Bildspeicher. Ohne Arduino.
#pragma once
#include <stdint.h>

struct Glyph { uint16_t cp; int8_t x, y; uint8_t w, h, adv; uint16_t data; };
struct Font  { const Glyph* glyphs; const uint8_t* data; uint16_t count; uint8_t cap; };   // cap: Höhe der Ziffern

constexpr uint16_t rgb(uint32_t c) {      // 0xRRGGBB
  return uint16_t((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F));
}

enum class Align : uint8_t { Left, Center, Right };

class Canvas {
public:
  Canvas(uint16_t* px, int w, int h) : px_(px), w_(w), h_(h) {}
  void fill(uint16_t c);
  void rect(int x, int y, int w, int h, uint16_t c, float alpha = 1);
  void line(float x0, float y0, float x1, float y1, float width, uint16_t c, float alpha = 1);
  void disc(float x, float y, float r, uint16_t c, float alpha = 1);
  void ring(float x, float y, float r, float width, uint16_t c, float alpha = 1);
  void triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c, float alpha = 1);
  void star(float x, float y, float r, uint16_t c, float alpha = 1);     // vier Zacken
  // y ist die Grundlinie; liefert die Breite. Unbekannte Zeichen fallen weg.
  int  text(const Font& f, int x, int y, const char* s, uint16_t c, Align a = Align::Left);
  static int width(const Font& f, const char* s);

private:
  void blend(int x, int y, uint16_t c, float a);
  uint16_t* px_;
  int w_, h_;
};
