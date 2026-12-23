#include "gra/tela.hpp"

#include <cmath>
#include <cstring>
#include <fstream>

namespace gra {
std::uint32_t trita(int x, int y, int z) { std::uint32_t h = std::uint32_t(x) * 374761393u + std::uint32_t(y) * 668265263u + std::uint32_t(z) * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2654435761u; return h ^ (h >> 15); }
float grana(int x, int y, int z) { return float(trita(x, y, z) >> 8) / 16777216.f; }
float onde(float x, float y, int z) {
  const int i = int(std::floor(x)), j = int(std::floor(y)); float u = x - float(i), v = y - float(j);
  u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  return (grana(i, j, z) * (1 - u) + grana(i + 1, j, z) * u) * (1 - v) + (grana(i, j + 1, z) * (1 - u) + grana(i + 1, j + 1, z) * u) * v;
}
void Figura::contorno(Px c) {
  const std::vector<Px> o = d;
  auto pieno = [&](int x, int y) { return ha(x, y) && o[size_t(y * w + x)] != VUOTO; };
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (!pieno(x, y) && (pieno(x - 1, y) || pieno(x + 1, y) || pieno(x, y - 1) || pieno(x, y + 1))) at(x, y) = c;
}
void Tela::riempi(Rett r, Px c) {
  const int x0 = std::max(r.x, taglio_.x), x1 = std::min(r.x + r.w, taglio_.x + taglio_.w), y0 = std::max(r.y, taglio_.y), y1 = std::min(r.y + r.h, taglio_.y + taglio_.h);
  if (x1 > x0) for (int y = y0; y < y1; ++y) std::memset(riga(y) + x0, c, size_t(x1 - x0));
}
void Tela::cornice(Rett r, Px c) { riempi({r.x, r.y, r.w, 1}, c); riempi({r.x, r.y + r.h - 1, r.w, 1}, c); riempi({r.x, r.y, 1, r.h}, c); riempi({r.x + r.w - 1, r.y, 1, r.h}, c); }
void Tela::linea(int x0, int y0, int x1, int y1, Px c, int spesso) {
  const int dx = std::abs(x1 - x0), dy = -std::abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  for (int e = dx + dy;;) {
    if (spesso == 1) pixel(x0, y0, c); else riempi({x0 - spesso / 2, y0 - spesso / 2, spesso, spesso}, c);
    if (x0 == x1 && y0 == y1) break;
    const int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}
void Tela::disco(int x, int y, int r, Px c) { for (int j = -r; j <= r; ++j) { const int w = int(std::sqrt(float(r * r - j * j) + .8f * float(r))); riempi({x - w, y + j, 2 * w + 1, 1}, c); } }
void Tela::cerchio(int x, int y, int r, Px c) { const int n = std::max(12, r * 7); for (int k = 0; k < n; ++k) { const float a = float(k) * 6.2831853f / float(n); pixel(x + int(std::lround(float(r) * std::cos(a))), y + int(std::lround(float(r) * std::sin(a))), c); } }
void Tela::figura(const Figura& f, int x, int y, bool specchio) {
  x -= specchio ? f.w - 1 - f.px : f.px; y -= f.py;
  const int y0 = std::max(0, taglio_.y - y), y1 = std::min(f.h, taglio_.y + taglio_.h - y), x0 = std::max(0, taglio_.x - x), x1 = std::min(f.w, taglio_.x + taglio_.w - x);
  for (int j = y0; j < y1; ++j) { const Px* s = f.d.data() + size_t(j * f.w); Px* q = riga(y + j) + x; if (specchio) { for (int i = x0; i < x1; ++i) if (const Px c = s[f.w - 1 - i]) q[i] = c; } else for (int i = x0; i < x1; ++i) if (const Px c = s[i]) q[i] = c; }
}
void Tela::figura_lut(const Figura& f, int x, int y, bool specchio, const std::array<Px, 256>& lut) {
  x -= specchio ? f.w - 1 - f.px : f.px; y -= f.py;
  for (int j = 0; j < f.h; ++j) for (int i = 0; i < f.w; ++i) if (const Px c = f.at(specchio ? f.w - 1 - i : i, j)) pixel(x + i, y + j, lut[c]);
}
void Tela::ombra(int x, int y, int rx, int ry, int livello) {
  const auto& l = OMBRA[size_t(livello)];
  for (int j = -ry; j <= ry; ++j) { const int w = int(float(rx) * std::sqrt(std::max(0.f, 1 - float(j * j) / float(ry * ry + 1)))); if (y + j < taglio_.y || y + j >= taglio_.y + taglio_.h) continue; Px* q = riga(y + j); for (int i = std::max(taglio_.x, x - w); i <= std::min(taglio_.x + taglio_.w - 1, x + w); ++i) q[i] = l[q[i]]; }
}
void Tela::filtra(Rett r, const std::array<Px, 256>& lut) { for (int y = std::max(0, r.y); y < std::min(h_, r.y + r.h); ++y) { Px* q = riga(y); for (int x = std::max(0, r.x); x < std::min(w_, r.x + r.w); ++x) q[x] = lut[q[x]]; } }
void Tela::ingrandita(const Figura& f, int x, int y, int k, bool specchio) { for (int j = 0; j < f.h; ++j) for (int i = 0; i < f.w; ++i) if (const Px c = f.at(specchio ? f.w - 1 - i : i, j)) riempi({x + i * k, y + j * k, k, k}, c); }

// PNG a 256 colori senza compressione: nessuna libreria, si apre ovunque.
bool salva_png(const std::string& file, const Tela& t, const Tavolozza& p) {
  std::ofstream f(file, std::ios::binary); if (!f) return false;
  static const auto T = [] { std::array<std::uint32_t, 256> c{}; for (std::uint32_t n = 0; n < 256; ++n) { std::uint32_t k = n; for (int i = 0; i < 8; ++i) k = k & 1 ? 0xedb88320u ^ (k >> 1) : k >> 1; c[n] = k; } return c; }();
  auto grande = [](std::vector<std::uint8_t>& v, std::uint32_t x) { for (int s = 24; s >= 0; s -= 8) v.push_back(std::uint8_t(x >> s)); };
  auto pezzo = [&](const char* nome, const std::vector<std::uint8_t>& d) {      // lunghezza, nome, dati, somma di controllo
    const size_t n = d.size(); std::vector<std::uint8_t> v(n + 12); auto cifra = [&](size_t k, std::uint32_t x) { for (size_t s = 0; s < 4; ++s) v[k + s] = std::uint8_t(x >> (24 - 8 * s)); };
    cifra(0, std::uint32_t(n)); std::copy_n(nome, 4, v.data() + 4); std::copy_n(d.data(), n, v.data() + 8); std::uint32_t c = ~0u; for (size_t i = 4; i < n + 8; ++i) c = T[(c ^ v[i]) & 255] ^ (c >> 8);
    cifra(n + 8, ~c); f.write(reinterpret_cast<const char*>(v.data()), std::streamsize(v.size()));
  };
  f.write("\x89PNG\r\n\x1a\n", 8);
  std::vector<std::uint8_t> h; h.reserve(16); grande(h, std::uint32_t(t.w())); grande(h, std::uint32_t(t.h())); for (const int q : {8, 3, 0, 0, 0}) h.push_back(std::uint8_t(q)); pezzo("IHDR", h);
  std::vector<std::uint8_t> c; for (const auto x : p.rgb) { c.push_back(std::uint8_t(x >> 16)); c.push_back(std::uint8_t(x >> 8)); c.push_back(std::uint8_t(x)); } pezzo("PLTE", c);
  std::vector<std::uint8_t> g; for (int y = 0; y < t.h(); ++y) { g.push_back(0); g.insert(g.end(), t.riga(y), t.riga(y) + t.w()); }
  std::vector<std::uint8_t> z{0x78, 0x01}; for (size_t i = 0; i < g.size();) { const size_t n = std::min<size_t>(65535, g.size() - i); z.push_back(i + n == g.size()); z.push_back(std::uint8_t(n)); z.push_back(std::uint8_t(n >> 8)); z.push_back(std::uint8_t(~n)); z.push_back(std::uint8_t(~n >> 8)); z.insert(z.end(), g.begin() + std::ptrdiff_t(i), g.begin() + std::ptrdiff_t(i + n)); i += n; }
  std::uint32_t a = 1, b = 0; for (const auto x : g) { a = (a + x) % 65521; b = (b + a) % 65521; } grande(z, b << 16 | a); pezzo("IDAT", z); pezzo("IEND", {});
  return bool(f);
}
bool salva_bmp(const std::string& file, const Tela& t, const Tavolozza& p) {
  std::ofstream f(file, std::ios::binary);
  if (!f) return false;
  const std::uint32_t n = std::uint32_t(t.w() * t.h()), off = 54 + 1024;
  std::uint8_t h[54]{}; auto p32 = [&](int o, std::uint32_t v) { for (int i = 0; i < 4; ++i) h[o + i] = std::uint8_t(v >> (8 * i)); };
  h[0] = 'B'; h[1] = 'M'; p32(2, off + n); p32(10, off); p32(14, 40); p32(18, std::uint32_t(t.w())); p32(22, std::uint32_t(t.h())); h[26] = 1; h[28] = 8; p32(34, n); p32(46, 256);
  f.write(reinterpret_cast<const char*>(h), 54);
  for (const auto c : p.rgb) { const char q[4] = {char(c), char(c >> 8), char(c >> 16), 0}; f.write(q, 4); }
  for (int y = t.h() - 1; y >= 0; --y) f.write(reinterpret_cast<const char*>(t.riga(y)), t.w());
  return bool(f);
}
}  // namespace gra
