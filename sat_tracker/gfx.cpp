#include "gfx.h"
#include <math.h>

static inline int lo(float v, int min) { const int i = int(floorf(v)); return i < min ? min : i; }
static inline int hi(float v, int max) { const int i = int(ceilf(v)); return i > max ? max : i; }
static inline float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

void Canvas::blend(int x, int y, uint16_t c, float alpha) {
  if (x < 0 || y < 0 || x >= w_ || y >= h_ || alpha <= 0.02f) return;
  uint16_t& p = px_[y * w_ + x];
  const uint32_t a = alpha >= 1 ? 32 : uint32_t(alpha * 32 + 0.5f);
  if (a >= 32) { p = c; return; }
  // Grün in die obere Hälfte, dann alle drei Farben mit einer Multiplikation mischen
  const uint32_t mask = 0x07E0F81F;
  const uint32_t bg = (p | uint32_t(p) << 16) & mask, fg = (c | uint32_t(c) << 16) & mask;
  const uint32_t m = (bg * (32 - a) + fg * a) >> 5 & mask;
  p = uint16_t(m | m >> 16);
}

void Canvas::fill(uint16_t c) {
  for (int i = 0; i < w_ * h_; i++) px_[i] = c;
}

void Canvas::rect(int x, int y, int w, int h, uint16_t c, float alpha) {
  for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) blend(i, j, c, alpha);
}

void Canvas::line(float x0, float y0, float x1, float y1, float width, uint16_t c, float alpha) {
  const float r = width / 2 + 0.5f, dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
  const int xa = lo(fminf(x0, x1) - r, 0), xb = hi(fmaxf(x0, x1) + r, w_ - 1);
  for (int y = lo(fminf(y0, y1) - r, 0), ye = hi(fmaxf(y0, y1) + r, h_ - 1); y <= ye; y++) {
    for (int x = xa; x <= xb; x++) {
      const float t = len2 > 0 ? clamp1(((x - x0) * dx + (y - y0) * dy) / len2) : 0;
      const float ex = x - x0 - t * dx, ey = y - y0 - t * dy, d2 = ex * ex + ey * ey;
      if (d2 < r * r) blend(x, y, c, alpha * clamp1(r - sqrtf(d2)));
    }
  }
}

void Canvas::disc(float cx, float cy, float r, uint16_t c, float alpha) {
  const float o = r + 0.5f;
  for (int y = lo(cy - o, 0), ye = hi(cy + o, h_ - 1); y <= ye; y++)
    for (int x = lo(cx - o, 0), xe = hi(cx + o, w_ - 1); x <= xe; x++) {
      const float d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
      if (d2 < o * o) blend(x, y, c, alpha * clamp1(o - sqrtf(d2)));
    }
}

void Canvas::ring(float cx, float cy, float r, float width, uint16_t c, float alpha) {
  const float out = r + width / 2 + 0.5f, in = fmaxf(0, r - width / 2 - 0.5f);
  for (int y = lo(cy - out, 0), ye = hi(cy + out, h_ - 1); y <= ye; y++) {
    const float dy2 = (y - cy) * (y - cy);
    const float skip = in * in > dy2 ? sqrtf(in * in - dy2) : 0;       // Inneres überspringen
    for (int x = lo(cx - out, 0), xe = hi(cx + out, w_ - 1); x <= xe; x++) {
      if (skip > 1 && x > cx - skip + 1 && x < cx + skip - 1) { x = int(cx + skip - 1); continue; }
      const float d2 = (x - cx) * (x - cx) + dy2;
      if (d2 < out * out && d2 > in * in) blend(x, y, c, alpha * clamp1(width / 2 + 0.5f - fabsf(sqrtf(d2) - r)));
    }
  }
}

void Canvas::triangle(float x0, float y0, float x1, float y1, float x2, float y2, uint16_t c, float alpha) {
  const float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
  if (fabsf(area) < 0.01f) return;
  const float s = area > 0 ? 1 : -1;
  const float px[3] = {x0, x1, x2}, py[3] = {y0, y1, y2};
  for (int y = lo(fminf(y0, fminf(y1, y2)) - 1, 0), ye = hi(fmaxf(y0, fmaxf(y1, y2)) + 1, h_ - 1); y <= ye; y++)
    for (int x = lo(fminf(x0, fminf(x1, x2)) - 1, 0), xe = hi(fmaxf(x0, fmaxf(x1, x2)) + 1, w_ - 1); x <= xe; x++) {
      float d = 1e9f;                     // Abstand zur nächsten Kante, innen positiv
      for (int i = 0; i < 3; i++) {
        const int k = (i + 1) % 3;
        const float ex = px[k] - px[i], ey = py[k] - py[i];
        d = fminf(d, s * (ex * (y - py[i]) - ey * (x - px[i])) / sqrtf(ex * ex + ey * ey));
      }
      blend(x, y, c, alpha * clamp1(d + 0.5f));
    }
}

void Canvas::star(float cx, float cy, float r, uint16_t c, float alpha) {
  const float in = r * 0.22f;             // vier schmale Dreiecke um die Mitte
  for (int i = 0; i < 2; i++) {
    const float s = i ? -1 : 1;
    triangle(cx - in, cy, cx, cy - s * r, cx + in, cy, c, alpha);
    triangle(cx, cy - in, cx + s * r, cy, cx, cy + in, c, alpha);
  }
  disc(cx, cy, in, c, alpha);
}

static const Glyph* find(const Font& f, uint32_t cp) {
  int a = 0, b = f.count - 1;
  while (a <= b) {
    const int m = (a + b) / 2;
    if (f.glyphs[m].cp == cp) return &f.glyphs[m];
    if (f.glyphs[m].cp < cp) a = m + 1; else b = m - 1;
  }
  return nullptr;
}

static uint32_t utf8(const char*& s) {
  const uint8_t c = uint8_t(*s++);
  if (c < 0x80) return c;
  uint32_t cp = c >= 0xF0 ? c & 7 : c >= 0xE0 ? c & 15 : c & 31;
  while ((*s & 0xC0) == 0x80) cp = cp << 6 | (*s++ & 63);
  return cp;
}

int Canvas::width(const Font& f, const char* s) {
  int w = 0;
  while (*s) if (const Glyph* g = find(f, utf8(s))) w += g->adv;
  return w;
}

int Canvas::text(const Font& f, int x, int y, const char* s, uint16_t c, Align a) {
  const int w = width(f, s);
  x -= a == Align::Right ? w : a == Align::Center ? w / 2 : 0;
  while (*s) {
    const Glyph* g = find(f, utf8(s));
    if (!g) continue;
    const uint8_t* d = f.data + g->data;
    for (int i = 0; i < g->w * g->h; i++) {
      const int v = i & 1 ? d[i >> 1] & 15 : d[i >> 1] >> 4;
      if (v) blend(x + g->x + i % g->w, y + g->y + i / g->w, c, v / 15.0f);
    }
    x += g->adv;
  }
  return w;
}
