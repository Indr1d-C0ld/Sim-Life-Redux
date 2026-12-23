// Tela 960x540 a 256 colori indicizzati, tavolozza, tabelle d'ombra e caratteri. Nessuna dipendenza da SDL.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace gra {

constexpr int LARGO = 960, ALTO = 540;
using Px = std::uint8_t;

// La tavolozza è fatta di rampe: dal tono più scuro al più chiaro, con la tinta che scivola verso il blu nelle ombre.
struct Rampa { int inizio, n; Px operator[](int k) const { return Px(inizio + std::clamp(k, 0, n - 1)); } Px f(float x) const { return (*this)[int(x * float(n))]; } };
constexpr Px VUOTO = 0, NERO = 1;
constexpr Rampa PRATO{2, 12}, SECCO{14, 9}, BOSCO{23, 10}, FOGLIA{33, 10}, AUTUNNO{43, 9}, TERRA{52, 9}, ROCCIA{61, 10}, SABBIA{71, 8}, NEVE{79, 8},
    ACQUA{87, 11}, ONDA{98, 8}, RIVO{106, 8}, LEGNO{114, 8}, PAGLIA{122, 8}, COTTO{130, 8},
    PELO_LEPRE{138, 8}, PELO_ROSSO{146, 8}, PELO_BRUNO{154, 8}, PELO_GRIGIO{162, 8}, CREMA{170, 6}, ROSA{176, 3},
    FIORI{179, 12} /* bianco, giallo, rosso, viola, rosa, blu: scuro e chiaro */, FUOCO{191, 6} /* scorre */, LUCE{197, 3}, STEMMI{200, 12};
constexpr int UI0 = 212;                         // da qui in poi i colori dell'interfaccia: la luce del mondo non li tocca
constexpr Px UI_FONDO = 212, UI_PANNELLO = 213, UI_ALTO = 214, UI_BORDO = 215, UI_BORDO2 = 216, UI_TENUE = 217, UI_TESTO = 218, UI_CHIARO = 219, UI_BIANCO = 220,
    UI_VERDE = 221, UI_VERDE2 = 222, UI_ORO = 223, UI_ORO2 = 224, UI_ROSSO = 225, UI_ROSSO2 = 226, UI_BLU = 227, UI_BLU2 = 228, UI_VIOLA = 229, UI_CIANO = 230, UI_ARANCIO = 231, UI_ROSA = 232,
    UI_SCALA = 233 /* otto passi, dal blu notte al giallo: per le carte tematiche */, UI_DIV = 241 /* nove passi, blu, neutro, arancio */,
    UI_SERIE = 250 /* sei colori per i grafici, verificati per il daltonismo sul fondo dei pannelli */;

struct Tavolozza { std::array<std::uint32_t, 256> rgb{}; };
Tavolozza tavolozza_base();
// Colori del momento: le rampe d'acqua e di fuoco scorrono, stagione e tempo spostano di poco le tinte del mondo.
Tavolozza tavolozza_viva(double secondi, float stagione /* 0..4 */, float grigio /* 0..1 cielo coperto */);
Px vicino(std::uint32_t rgb, int da = 1, int a = UI0);     // l'indice più simile

// Tabelle d'ombra: [livello][indice]. Livello 0 = pieno giorno, 15 = notte fonda; il colore resta dentro la tavolozza.
constexpr int BUI = 16;
extern std::array<std::array<Px, 256>, BUI> OMBRA;
extern std::array<Px, 256> SPENTO;                         // versione smorzata, per ciò che sta sotto un pannello
extern std::array<std::array<Px, 256>, 12> TINTA;          // mescola con lo stemma k
extern std::array<Px, 256> VELO;                           // mescola con il fondo dei pannelli: trasparenza
void prepara_colori();

struct Rett { int x = 0, y = 0, w = 0, h = 0; bool ha(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

struct Figura {                                  // un'immagine con trasparenza: 0 è vuoto
  int w = 0, h = 0, px = 0, py = 0;              // px, py: il punto d'appoggio a terra
  std::vector<Px> d;
  Figura() = default;
  Figura(int w_, int h_, int px_ = 0, int py_ = 0) : w(w_), h(h_), px(px_), py(py_), d(size_t(w_ * h_), VUOTO) {}
  Px& at(int x, int y) { return d[size_t(y * w + x)]; }
  Px at(int x, int y) const { return d[size_t(y * w + x)]; }
  bool ha(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
  void metti(int x, int y, Px c) { if (ha(x, y)) at(x, y) = c; }
  Px leggi(int x, int y) const { return ha(x, y) ? at(x, y) : VUOTO; }
  void contorno(Px c);                           // un pixel scuro attorno alla sagoma
};

class Tela {
 public:
  Tela(int w = LARGO, int h = ALTO) : w_(w), h_(h), d_(size_t(w * h), NERO), taglio_{0, 0, w, h} {}
  int w() const { return w_; }
  int h() const { return h_; }
  Px* riga(int y) { return d_.data() + size_t(y) * size_t(w_); }
  const Px* riga(int y) const { return d_.data() + size_t(y) * size_t(w_); }
  const std::vector<Px>& dati() const { return d_; }
  void taglia(Rett r) { taglio_ = {std::max(0, r.x), std::max(0, r.y), 0, 0}; taglio_.w = std::min(w_, r.x + r.w) - taglio_.x; taglio_.h = std::min(h_, r.y + r.h) - taglio_.y; }
  void intera() { taglio_ = {0, 0, w_, h_}; }
  Rett taglio() const { return taglio_; }
  void pixel(int x, int y, Px c) { if (taglio_.ha(x, y)) riga(y)[x] = c; }
  Px leggi(int x, int y) const { return x >= 0 && y >= 0 && x < w_ && y < h_ ? riga(y)[x] : NERO; }
  void riempi(Rett r, Px c);
  void cornice(Rett r, Px c);
  void linea(int x0, int y0, int x1, int y1, Px c, int spesso = 1);
  void disco(int x, int y, int r, Px c);
  void cerchio(int x, int y, int r, Px c);
  void figura(const Figura& f, int x, int y, bool specchio = false);                    // appoggia il punto (px, py) in (x, y)
  void figura_lut(const Figura& f, int x, int y, bool specchio, const std::array<Px, 256>& lut);
  void ombra(int x, int y, int rx, int ry, int livello = 5);                            // ellisse d'ombra a terra
  void filtra(Rett r, const std::array<Px, 256>& lut);
  void ingrandita(const Figura& f, int x, int y, int k, bool specchio = false);

 private:
  int w_, h_;
  std::vector<Px> d_;
  Rett taglio_;
};

// Caratteri: maiuscole di sette pixel, proporzionali, accenti composti sulla lettera. `grande` raddoppia con Scale2x.
enum class Lato { Sinistra, Centro, Destra };
int scrivi(Tela& t, int x, int y, std::string_view s, Px c, Lato l = Lato::Sinistra, int ombra = -1, bool grande = false);
int largo(std::string_view s, bool grande = false);
std::vector<std::string> a_capo(std::string_view s, int max);
std::vector<char32_t> utf8(std::string_view s);

bool salva_bmp(const std::string& file, const Tela& t, const Tavolozza& p);
bool salva_png(const std::string& file, const Tela& t, const Tavolozza& p);

// Rumore a valori, ripetibile, per il paesaggio
std::uint32_t trita(int x, int y, int z = 0);
float grana(int x, int y, int z = 0);                      // 0..1 per punto
float onde(float x, float y, int z = 0);                   // 0..1 liscio
extern const std::uint8_t BAYER[8][8];                     // 0..63

}  // namespace gra
