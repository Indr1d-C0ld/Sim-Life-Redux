// Il suolo del mondo, disegnato pixel per pixel dai campi della simulazione e tenuto in memoria: si ridipinge solo ciò che cambia.
#pragma once
#include "eco/mondo.hpp"
#include "gra/tela.hpp"

namespace gra {
constexpr int CELLA = 24;                        // pixel per cella nel campo
inline int lato_carta(const eco::Griglia& g) { return LARGO / g.L; }           // e nella carta, che sta sempre in uno schermo: 12, 6, 4 o 3

class Paesaggio {
 public:
  Paesaggio() : campo_(1, 1), carta_(1, 1) { misura(eco::Griglia()); }
  void invalida() { giorno_ = -1; std::fill(fatta_[0].begin(), fatta_[0].end(), 0); std::fill(fatta_[1].begin(), fatta_[1].end(), 0); }
  void aggiorna(const eco::Mondo& m, bool forza = false);                       // ricalcola le firme, una volta al giorno o dopo un intervento
  void campo(Tela& t, const eco::Mondo& m, int x, int y, double ms = 2.2);      // x, y: angolo della vista in pixel di mondo; ms: tempo per le celle cambiate
  void carta(Tela& t, const eco::Mondo& m, int x, int y, double ms = 2.2);
  bool completo() const { return completo_; }                                   // l'ultimo disegno ha ridipinto tutto?
  static float secchezza(int giorno);                                           // quanto l'erba ingiallisce, dalla stagione

 private:
  void lavora(const eco::Mondo& m, const std::vector<int>& celle, int s, Tela& su);
  std::uint32_t insieme(int c) const;
  void misura(const eco::Griglia& g);            // un mondo di un'altra misura: tele nuove
  void dipingi(const eco::Mondo& m, int i, int s, Tela& su);
  Tela campo_, carta_;
  eco::Griglia g_; std::vector<std::uint32_t> firma_, fatta_[2];
  template <class F> void ripassa(const eco::Mondo& m, int vista, int n, F cella, int s, Tela& su, double ms);
  bool completo_ = true; int giorno_ = -1, giro_[2] = {0, 0};
};
}  // namespace gra
