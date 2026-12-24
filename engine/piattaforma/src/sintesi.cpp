#include "piattaforma/sintesi.hpp"

#include <algorithm>
#include <cmath>

namespace {
constexpr float GIRO = 6.2831853f, DT = 1.f / Sintesi::FREQ;
float seno(float fase) { return std::sin(fase * GIRO); }
float nota(float midi) { return 440.f * std::exp2((midi - 69) / 12); }
}  // namespace

Sintesi::Sintesi(std::uint32_t seme) : r_(seme * 2654435761u | 1u) { static const int R[6] = {3613, 4177, 4831, 5557, 6131, 7019}; for (int k = 0; k < 6; ++k) eco_[k].assign(size_t(R[k]), 0.f); ora_.musica = 0; ora_.tutto = 0; }

void Sintesi::suona(float f, float amp, float durata, float pan, float mod, float rapporto, float attacco, float glissa) {
  Corda* c = &corde_[0]; for (auto& q : corde_) if (q.amp < c->amp) c = &q;
  *c = {f, 0, 0, amp, std::exp(-6.9f * DT / durata), 0, DT / std::max(.001f, attacco), mod, rapporto, pan, glissa};
}
void Sintesi::segnale(int q) {
  switch (q) {
    case 0: suona(880, .05f, .07f, .5f, .3f); break;                                                        // tocco
    case 1: suona(520, .05f, .12f, .45f, .4f); suona(780, .04f, .14f, .55f, .4f); break;                     // pagina
    case 2: suona(330, .10f, .18f, .5f, 1.6f, 1.41f); break;                                                 // semina
    case 3: suona(620, .10f, .22f, .5f, .2f, 1, .004f, 1.00006f); suona(900, .06f, .16f, .6f, .2f, 1, .02f, 1.00009f); break;      // acqua
    case 4: suona(90, .20f, .5f, .5f, 6, 1.37f, .02f); break;                                                // fuoco
    case 5: suona(nota(76), .09f, .5f, .4f, .8f); suona(nota(81), .08f, .7f, .6f, .8f, 2, .05f); break;        // nascita
    case 6: for (int k = 0; k < 4; ++k) { static const float N[4] = {72, 76, 79, 84}; suona(nota(N[k]), .10f, 1.6f, .3f + .13f * float(k), 1.1f, 3, .004f + .05f * float(k)); } break;      // scoperta
    case 7: suona(nota(60), .10f, 1.1f, .4f, 1, 2); suona(nota(67), .09f, 1.3f, .6f, 1, 2, .06f); break;       // villaggio
    case 8: suona(nota(51), .13f, 1.8f, .5f, 1.6f, 1.5f, .02f); suona(nota(50), .07f, 1.8f, .4f, 1, 1.5f, .04f); break;      // rovina
    case 9: suona(nota(79), .07f, .5f, .35f, 1.4f, 3.5f); suona(nota(86), .06f, .7f, .65f, 1.4f, 3.5f, .07f); break;          // tecnica
    case 10: suona(nota(57), .10f, .5f, .5f, 2.2f, 1.41f); suona(nota(58), .08f, .6f, .5f, 2.2f, 1.41f, .1f); break;           // allarme
    case 11: suona(150, .10f, .25f, .5f, 3, 1.1f); break;                                                    // errore
    case 12: for (int k = 0; k < 7; ++k) suona(2350 * (k & 1 ? 1.12f : 1.f), .055f, .05f, .42f, .25f, 2, .004f + .034f * float(k)); break;      // trillo
    case 13: suona(3100, .075f, .34f, .5f, .12f, 2, .012f, .999955f); break;                                  // fischio che scende
    case 14: for (int k = 0; k < 2; ++k) { suona(96, .26f, .10f, .5f, 3.5f, 1.41f, .004f + .13f * float(k)); suona(210, .07f, .05f, .5f, 4, 1.73f, .004f + .13f * float(k)); } break;      // battito di zampe
    case 15: suona(170, .045f, .06f, .5f, 3, 1.61f); suona(980, .010f, .03f, .5f, 2, 1.3f); break;           // un passo sul marmo
    case 16: for (int k = 0; k < 5; ++k) { static const float N[5] = {67, 72, 76, 79, 84}; suona(nota(N[k]), .09f, k == 4 ? 2.2f : .5f, .3f + .1f * float(k), 1.4f, 2, .004f + .075f * float(k)); } suona(nota(60), .08f, 1.8f, .5f, .8f, 1, .30f); break;      // una medaglia
    default: break;
  }
}

// Una passeggiata su cinque note; l'accordo sotto cambia ogni otto battute, il modo con la stagione.
void Sintesi::musica(const Voci& v) {
  static const int MODO[4][5] = {{0, 2, 4, 7, 9}, {0, 2, 5, 7, 9}, {0, 3, 5, 7, 10}, {0, 2, 3, 7, 8}};
  static const int BASSO[4][4] = {{0, 7, 9, 5}, {0, 5, 2, 7}, {0, 8, 3, 7}, {0, 8, 5, 0}};
  static const float RADICE[4] = {60, 62, 57, 55}, BATTITO[4] = {.62f, .70f, .78f, .92f};
  const int st = std::clamp(v.stagione, 0, 3); const float battito = BATTITO[st] * (1 + .35f * v.notte);
  if (frase_ % 16 == 0) {
    const float b = RADICE[st] - 12 + float(BASSO[st][accordo_++ % 4]);
    suona(nota(b), .085f * v.musica, battito * 17, .5f, .25f, 1, 2.2f); suona(nota(b + 7), .055f * v.musica, battito * 15, .3f, .2f, 1, 3.0f); suona(nota(b + (st >= 2 ? 15 : 16)), .040f * v.musica, battito * 13, .7f, .2f, 1, 3.6f);
  }
  if (caso() < (frase_ % 4 == 0 ? .78f : .40f)) {
    grado_ = std::clamp(grado_ + int(caso() * 5) - 2, 0, 11);
    const float n = RADICE[st] + 12.f * float(grado_ / 5) + float(MODO[st][grado_ % 5]);
    suona(nota(n), (.050f + .035f * caso()) * v.musica, 2.4f, .25f + .5f * caso(), .7f, 3, .006f);
    if (caso() < .14f) suona(nota(n + 12), .022f * v.musica, 2.0f, .7f, .4f, 2, .02f);
  }
  ++frase_; prossima_nota_ = passo_ + std::int64_t(battito * float(FREQ) * (frase_ % 2 ? 1.04f : .96f)); if (frase_ % 64 == 0) prossima_nota_ += std::int64_t(6 * FREQ + caso() * 9 * FREQ);      // silenzio: si sente il luogo
}

void Sintesi::rendi(float* lr, int campioni, const Voci& v) {
  for (int s = 0; s < campioni; ++s, ++passo_) {
    if (passo_ % 32 == 0) {                        // i volumi scivolano, mai uno scatto
      float* a = &ora_.acqua; const float* b = &v.acqua; for (int k = 0; k < 9; ++k) a[k] += (b[k] - a[k]) * .0016f; ora_.stagione = v.stagione;
      lento_ = seno(float(passo_ % (FREQ * 11)) * DT / 11) * .5f + seno(float(passo_ % (FREQ * 7)) * DT / 7) * .5f;
      onda_ += (caso() - onda_) * .004f;
      if (caso() < ora_.pioggia * .06f) { goccia_ = .10f + .16f * caso(); gocciaf_ = .20f + .5f * caso(); }
      if (caso() < ora_.fuoco * .05f) crepita_ = .3f + .5f * caso();
    }
    if (passo_ >= prossima_nota_) { if (ora_.musica > .02f) musica(ora_); else prossima_nota_ = passo_ + FREQ / 4; }
    if (passo_ >= prossimo_uccello_) {             // versi diversi: trilli, fischi discendenti, richiami doppi
      if (ora_.uccelli > .03f) { const float f = 1900 + 2600 * caso(), p = .1f + .8f * caso(), a = (.012f + .024f * caso()) * ora_.uccelli; const int tipo = int(caso() * 3); const int n = tipo == 0 ? 3 + int(caso() * 5) : tipo == 1 ? 1 : 2; for (int k = 0; k < n; ++k) suona(f * (tipo == 0 ? 1 + .06f * float(k & 1) : tipo == 1 ? 1.2f : 1 - .16f * float(k)), a, .09f + .05f * caso(), p, .3f, 1, .012f + .075f * float(k), tipo == 1 ? .99996f : tipo == 0 ? 1.00002f : .99999f); }
      prossimo_uccello_ = passo_ + std::int64_t(float(FREQ) * (.18f + 2.4f * caso() * (1.4f - std::min(1.f, ora_.uccelli))));
    }
    if (passo_ >= prossimo_colpo_) {               // legno e pietra, lontani
      if (ora_.gente > .05f) suona(240 + 260 * caso(), .030f * ora_.gente * (.4f + caso()), .09f, .2f + .6f * caso(), 2.4f, 1.73f, .002f);
      prossimo_colpo_ = passo_ + std::int64_t(float(FREQ) * (caso() < .6f ? .34f : 1.2f + 3 * caso()));
    }
    const float w1 = bianco(), w2 = bianco(); rosa_[0] += (w1 - rosa_[0]) * .035f; rosa_[1] += (w2 - rosa_[1]) * .035f;
    float l = 0, r = 0;
    { const float t = .028f + .020f * (.5f + .5f * lento_) + .02f * onda_, a = ora_.vento * (.35f + .4f * onda_); l += fi_[0].giro(w1, t, .35f) * a * .11f; r += fi_[1].giro(w2, t * 1.1f, .35f) * a * .11f; }
    { const float a = ora_.acqua; l += (fi_[2].giro(rosa_[0] * 3, .085f + .03f * onda_, .8f) * .30f + fi_[3].giro(w1, .22f, .5f) * .018f) * a; r += (fi_[4].giro(rosa_[1] * 3, .075f + .03f * onda_, .8f) * .30f + fi_[5].giro(w2, .25f, .5f) * .018f) * a; }
    { const float a = ora_.pioggia; l += fi_[6].giro(w1, .62f, 1.2f) * .045f * a; r += fi_[7].giro(w2, .58f, 1.2f) * .045f * a; goccia_ *= .9965f; const float g = fi_[8].giro(w1 * goccia_, gocciaf_, .16f) * .5f * a; l += g; r += g * .7f; }
    { crepita_ *= .990f; const float a = ora_.fuoco, c = w2 * crepita_ * crepita_ * .5f + rosa_[0] * .35f; l += c * a * .35f; r += c * a * .30f; }
    if (ora_.notte > .01f && ora_.stagione != 3) { grillo_ += DT; if (grillo_ > 1.7f) grillo_ = 0; const float in = grillo_ < .62f ? std::max(0.f, seno(grillo_ * 21)) : 0; const float g = seno(std::fmod(float(passo_ % FREQ) * DT * 4150.f, 1.f)) * in * .014f * ora_.notte * (ora_.stagione == 1 ? 1.3f : .8f); l += g; r += g * .45f; }
    float sl = 0, sr = 0;
    for (auto& c : corde_) {
      if (c.amp < 1e-5f) continue;
      c.fase += c.f * DT; c.fase -= std::floor(c.fase); c.fase2 += c.f * c.rapporto * DT; c.fase2 -= std::floor(c.fase2); c.f *= c.glissa;
      if (c.attacco < 1) c.attacco = std::min(1.f, c.attacco + c.sale); else c.amp *= c.cala;
      const float inv = c.attacco * c.attacco, x = seno(c.fase + c.mod * .16f * std::min(1.f, c.amp * 12) * seno(c.fase2)) * c.amp * inv;
      sl += x * (1 - c.pan); sr += x * c.pan;
    }
    l += sl; r += sr;
    // una stanza grande: sei ritardi che si mescolano fra loro
    float e[6], somma = 0; for (int k = 0; k < 6; ++k) { e[k] = eco_[k][size_t(punta_[k])]; somma += e[k]; }
    for (int k = 0; k < 6; ++k) { const float x = (k & 1 ? sr + r * .10f : sl + l * .10f) * .55f + (e[k] - somma / 3) * .80f; smorza_[k] += (x - smorza_[k]) * .42f; eco_[k][size_t(punta_[k])] = smorza_[k]; if (++punta_[k] >= int(eco_[k].size())) punta_[k] = 0; }
    l += (e[0] + e[2] - e[4]) * .34f; r += (e[1] + e[3] - e[5]) * .34f;
    lr[s * 2] = std::tanh(l * 1.5f * ora_.tutto); lr[s * 2 + 1] = std::tanh(r * 1.5f * ora_.tutto);
  }
}
