#pragma once
// Tutto il suono è calcolato: nessun campione registrato. Ambiente (acqua, vento, pioggia, uccelli, grilli, fuoco, lavoro), una musica rada
// che cambia modo con la stagione, sedici segnali. Senza SDL, così si può provare e scrivere su file.
#include <array>
#include <cstdint>
#include <vector>

struct Voci { float acqua = 0, vento = 0, pioggia = 0, uccelli = 0, fuoco = 0, notte = 0, gente = 0, musica = 1, tutto = 1; int stagione = 0; };

class Sintesi {
 public:
  static constexpr int FREQ = 48000;
  explicit Sintesi(std::uint32_t seme = 1);
  void segnale(int quale);                         // stesso ordine di `Suono` in gioco.hpp
  void rendi(float* lr, int campioni, const Voci& v);      // stereo interlacciato, −1..1
 private:
  struct Corda { float f = 0, fase = 0, fase2 = 0, amp = 0, cala = 0, attacco = 1, sale = 1, mod = 0, rapporto = 2, pan = .5f, glissa = 1; };
  struct Filtro { float b = 0, p = 0; float giro(float x, float taglio, float q) { b += taglio * p; const float a = x - b - q * p; p += taglio * a; return p; } };
  float caso() { r_ ^= r_ << 13; r_ ^= r_ >> 17; r_ ^= r_ << 5; return float(r_) * (1.f / 4294967296.f); }
  float bianco() { return caso() * 2 - 1; }
  void suona(float f, float amp, float durata, float pan, float mod = 1, float rapporto = 2, float attacco = .004f, float glissa = 1);
  void musica(const Voci& v);
  std::uint32_t r_;
  std::array<Corda, 40> corde_{};
  Voci ora_;
  std::array<Filtro, 10> fi_{};
  float rosa_[2] = {}, lento_ = 0, onda_ = 0, grillo_ = 0, goccia_ = 0, gocciaf_ = 0, crepita_ = 0;
  std::int64_t passo_ = 0, prossima_nota_ = 0, prossimo_uccello_ = 0, prossimo_colpo_ = 0; int accordo_ = 0, grado_ = 4, frase_ = 0;
  std::vector<float> eco_[6]; int punta_[6] = {}; float smorza_[6] = {};
};
