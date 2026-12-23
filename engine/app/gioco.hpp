// Il gioco senza finestra: riceve ingressi, fa scorrere il tempo, disegna la tela. SDL sta soltanto in main.cpp e nella piattaforma.
#pragma once
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "eco/laboratorio.hpp"
#include "gra/scena.hpp"

struct Ingresso {
  enum Tipo { Muovi, Giu, Su, Rotella, Tasto } tipo = Muovi;
  int x = 0, y = 0, b = 1;                       // b: 1 sinistro, 2 centrale, 3 destro; per la rotella +1 o −1
  int k = 0; bool maiusc = false;
};
enum Tasti { K_ESC = 27, K_INVIO = 13, K_TAB = 9, K_SPAZIO = 32, K_SU = 1000, K_GIU, K_SX, K_DX, K_F1 = 1101, K_F5 = 1105, K_F9 = 1109, K_F12 = 1112 };
enum class Suono : std::uint8_t { Tocco, Pagina, Semina, Acqua, Fuoco, Nascita, Scoperta, Villaggio, Rovina, Tecnica, Allarme, Errore, N };
enum class Pagina : std::uint8_t { Mondo, Popolazioni, Specie, Editor, Societa, Laboratorio, Cronaca, Scoperte, Leggi, Nuovo, Aiuto, N };
struct Ambiente { float acqua = 0, vento = 0, pioggia = 0, uccelli = 0, fuoco = 0, notte = 0, gente = 0; int stagione = 0; bool pausa = false; };

class Gioco {
 public:
  ~Gioco();
  Gioco(const Gioco&) = delete;
  Gioco& operator=(const Gioco&) = delete;
  explicit Gioco(std::string cartella = "");     // cartella dei salvataggi; vuota: niente disco
  void ingresso(const Ingresso& e);
  void passo(double dt);
  void disegna(gra::Tela& t);
  gra::Tavolozza tavolozza() const;
  std::vector<Suono> suoni() { return std::exchange(suoni_, {}); }
  bool pronto() const { return pagina != Pagina::Mondo || scena_.suolo.completo(); }       // niente da ridipingere
  Ambiente ambiente() const;
  bool premi(const std::string& nome);           // aziona il comando con quel nome, se c'è sullo schermo (per le prove e le foto)
  std::vector<std::string> comandi() const;
  bool finito = false, vuole_foto = false, muto = false;

  // stato, aperto alle prove
  eco::Mondo m;
  gra::Veduta v;
  Pagina pagina = Pagina::Mondo;
  int velocita = 1; bool pausa = false;
  void nuovo(const std::string& scenario, std::uint32_t seme);
  void scorri(double dx, double dy);
  void vai(int cella);
  void scegli_animale(std::uint32_t id);
  void scegli_villaggio(int k);
  void avvisa(const std::string& titolo, const std::string& testo, gra::Px colore, int cella = -1);
  bool salva_in(const std::string& nome);
  bool carica_da(const std::string& nome);
  eco::Laboratorio lab; eco::Protocollo pro; eco::Verbale verbale; bool ha_verbale = false;

 private:
  friend struct Disegno;
  struct Zona { gra::Rett r; std::string nome, aiuto; std::function<void()> premi; std::function<void(int, int)> trascina; std::function<void(int)> rotella; };
  struct Avviso { std::string titolo, testo; gra::Px colore; int cella; double nato; };
  struct Casella { std::string nome; bool c = false; std::string titolo; int giorno = 0; std::uint32_t seme = 0; };
  void tick();                                   // un giorno, subito
  void dopo_tick();
  void prepara_domani();                         // il giorno dopo si calcola in un altro filo, su una copia: il disegno non aspetta mai
  bool domani_vale() const;
  void usa(int cella);
  void cerca_mappa(int x, int y);
  void leggi_caselle();
  void tasto(const Ingresso& e);

  std::unique_ptr<struct Disegno> pennelli_;     // vive quanto il gioco: le zone sensibili vi fanno riferimento
  std::string cartella_;
  eco::Mondo domani_; std::future<void> lavoro_; bool toccato_ = false;
  struct Partenza { int giorno = -1; double aggiunti = 0, tolti = 0; size_t cronaca = 0, animali = 0, specie = 0; eco::Regole regole; } da_;
  gra::Scena scena_;
  std::vector<Zona> zone_;
  std::vector<Suono> suoni_;
  std::vector<Avviso> avvisi_;
  std::vector<Casella> caselle_; bool caselle_lette_ = false;
  double tempo_ = 0, ora_ = 0;
  int mx_ = 0, my_ = 0; bool giu_ = false, trascina_mappa_ = false; int ultima_cella_ = -1, presa_ = -1;
  std::function<void(int, int)> presa_fn_;
  eco::Mano mano_ = eco::Mano::Osserva; int variante_ = 0, raggio_ = 1;
  int cella_scelta_ = -1; bool segui_ = false; int scheda_ = 0;
  int scorri_ = 0, intervallo_ = 1, filtro_ = -1;
  int specie_ = 0, locus_ = 0; int esito_ = 0;
  eco::Genoma bozza_; int bozza_piano_ = 0; bool bozza_civile_ = false; std::uint32_t bozza_n_ = 1;
  int scenario_ = 0; std::uint32_t seme_nuovo_ = 1;
  bool interfaccia_ = true, minimappa_ = true, menu_veli_ = false, menu_calamita_ = false, notte_ = true;
  size_t fatti_visti_ = 0, scoperte_viste_ = 0; int anno_salvato_ = 0;
};

// Pennelli dell'interfaccia: disegnano e registrano le zone sensibili nello stesso gesto.
struct Disegno {
  Gioco& g; gra::Tela& t;
  bool sopra(gra::Rett r) const { return r.ha(g.mx_, g.my_); }
  void zona(gra::Rett r, std::string nome, std::function<void()> f, std::string aiuto = "") { g.zone_.push_back({r, std::move(nome), std::move(aiuto), std::move(f), {}, {}}); }
  void pannello(gra::Rett r, gra::Px fondo = gra::UI_PANNELLO);
  bool bottone(gra::Rett r, const std::string& s, bool attivo, std::function<void()> f, const std::string& aiuto = "", const char* icona = nullptr);
  void cursore(gra::Rett r, const std::string& nome, float x, float a, float b, float passo, std::function<void(float)> f, gra::Px c = gra::UI_ORO, float segno = NAN);
  void barra(int x, int y, int w, float x01, gra::Px c, int h = 4);
  int testo(int x, int y, const std::string& s, gra::Px c = gra::UI_TESTO, gra::Lato l = gra::Lato::Sinistra) { return gra::scrivi(t, x, y, s, c, l); }
  int paragrafo(int x, int y, int w, const std::string& s, gra::Px c = gra::UI_TESTO, int righe = 99);
  void titolo(const std::string& s, const std::string& sotto);
  struct Serie { std::vector<float> y; gra::Px c; };
  void grafico(gra::Rett r, const std::string& nome, const std::vector<Serie>& s, int primo_giorno, int decimali, bool croce = true);
  // cornice
  void mondo(); void barra_alta(); void strumenti(); void barra_bassa(); void ispettore(); void minimappa(); void avvisi(); void suggerimento();
  // pagine
  void popolazioni(); void specie(); void editor(); void societa(); void laboratorio(); void cronaca(); void scoperte(); void leggi(); void nuovo(); void aiuto();
};

std::string num(double x, int decimali = 0);
std::string data(int giorno, bool lunga = false);
extern const char* const NOME_PIANO[6];
extern const char* const NOME_PIANI[6];
