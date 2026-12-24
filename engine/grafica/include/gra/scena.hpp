// La vista sul mondo: suolo, figure in ordine di profondità, tempo atmosferico, luci, veli tematici.
#pragma once
#include "gra/figure.hpp"
#include "gra/paesaggio.hpp"

namespace gra {

enum class Velo : std::uint8_t { Nessuno, Umidita, Nutrienti, Temperatura, Pascolo, Tracce, Territori, Costumi, Lingue, Ricchezza, Contagio, Parentela, N };
struct SchedaVelo { const char* nome; const char* spiega; };
extern const SchedaVelo VELI[int(Velo::N)];
struct Voce { Px colore; std::string testo; };                                 // una riga di legenda
struct Mappa {                                                                 // il velo calcolato: un colore per cella e una legenda
  Velo tipo = Velo::Nessuno; int giorno = -1, par = 0; std::uint32_t rif = 0;
  std::vector<Px> cella;
  std::vector<Voce> legenda;
};
void calcola_velo(Mappa& q, const eco::Mondo& m, Velo v, int par, std::uint32_t rif);
Px colore_piano(int piano);                                                    // lepri, caprioli, cinghiali, volpi, lupi, castori
Px colore_specie(const eco::Mondo& m, int specie);

struct Veduta {
  explicit Veduta(const eco::Griglia& g = eco::Griglia()) : forma(g) {}
  eco::Griglia forma;                            // la misura del mondo che si guarda
  double x = forma.L * 12.0, y = forma.A * 12.0; // centro, in pixel di campo
  bool carta = false;
  Rett area{0, 0, LARGO, ALTO};
  float ora = 0;                                 // 0..1: a che punto è il giorno, per i movimenti
  double tempo = 0;                              // secondi veri, per ciò che oscilla
  float notte = 0;                               // 0 giorno pieno, 1 notte
  bool segni = true, nomi = true, meteo = true;
  Velo velo = Velo::Nessuno; int par = 0;
  std::uint32_t scelto = 0; int villaggio = -1, cella = -1, raggio = 0;       // selezione e pennello
  bool pennello = false;
  const std::vector<std::uint8_t>* zona = nullptr;        // un'area da evidenziare: 1 colpita, 2 esclusa dai filtri, 3 acqua nel perimetro
  int lato() const { return carta ? lato_carta(forma) : CELLA; }
};

class Scena {
 public:
  Paesaggio suolo;
  void disegna(Tela& t, const eco::Mondo& m, const Veduta& v);
  void invalida() { suolo.invalida(); mappa_ = {}; nomi_.clear(); }            // un altro mondo
  int villaggio_a(int sx, int sy) const { for (const auto& [r, k] : nomi_) if (r.ha(sx, sy)) return k; return -1; }      // il nome sotto il puntatore
  static int cella_a(const Veduta& v, int sx, int sy);                         // −1 fuori dal mondo
  static void a_schermo(const Veduta& v, double wx, double wy, int& sx, int& sy);
  std::uint32_t animale_a(int sx, int sy) const;                               // chi c'è sotto il puntatore, dall'ultimo disegno
  static void posizione(const eco::Griglia& m, const eco::Animale& a, float ora, double& x, double& y, double* dx = nullptr, double* dy = nullptr);
  const Mappa& mappa() const { return mappa_; }
  static void limita_vista(Veduta& v);

 private:
  struct Presente { std::uint32_t id; int x, y, h; };
  std::vector<Presente> presenti_; std::vector<std::pair<Rett, int>> nomi_;
  Mappa mappa_;
};
}  // namespace gra
