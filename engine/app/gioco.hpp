// Il gioco senza finestra: riceve ingressi, fa scorrere il tempo, disegna la tela. SDL sta soltanto in main.cpp e nella piattaforma.
#pragma once
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "eco/laboratorio.hpp"
#include "eco/registro.hpp"
#include "gra/museo.hpp"
#include "gra/scena.hpp"

struct Ingresso {
  enum Tipo { Muovi, Giu, Su, Rotella, Tasto, Testo } tipo = Muovi;
  int x = 0, y = 0, b = 1;                       // b: 1 sinistro, 2 centrale, 3 destro; per la rotella +1 o −1
  int k = 0; bool maiusc = false;
  std::string testo;                             // ciò che si scrive in una casella, in UTF-8
};
enum Tasti { K_CANC = 8, K_ESC = 27, K_INVIO = 13, K_TAB = 9, K_SPAZIO = 32, K_SU = 1000, K_GIU, K_SX, K_DX, K_F1 = 1101, K_F2, K_F5 = 1105, K_F9 = 1109, K_F12 = 1112 };
enum class Suono : std::uint8_t { Tocco, Pagina, Semina, Acqua, Fuoco, Nascita, Scoperta, Villaggio, Rovina, Tecnica, Allarme, Errore, Trillo, Fischio, Battito, Passi, Medaglia, N };
enum class Pagina : std::uint8_t { Mondo, Popolazioni, Specie, Editor, Societa, Laboratorio, Cronaca, Scoperte, Leggi, Nuovo, Aiuto, Atlante, Erbario, Voci, Museo, Istituto, Enciclopedia, Agenda, N };
struct Ambiente { float acqua = 0, vento = 0, pioggia = 0, uccelli = 0, fuoco = 0, notte = 0, gente = 0; int stagione = 0; bool pausa = false; };

struct Studio {                                  // dove si era rimasti nelle pagine di studio
  int atlante = 0, tavola = 0, da = 0, a = -1, sito = 0; bool differenze = false;      // a: −1 = l'ultimo rilievo
  int settore = -1; std::uint32_t resto = 0;
  int ramo = -1; bool solo_vivi = true; std::uint32_t pianta = 0;
  int voce_specie = -1, contesto = 0;
  int enciclopedia = 0, primo = 0, secondo = 1, legame = -1, scala = 5; float eta = .5f;
  int stanza = 0, campata = 0, pezzi = 0; double x = 110, meta = -1, cammina = 0, fermo = 1; bool destra = true, lente = false, apri_arrivando = false; std::string oggetto;      // oggetto: la vetrina che si guarda da vicino
  int scoperte = 0, categoria = -1;              // scoperte, medaglie, registro; −1 = tutte le medaglie insieme
  int istituto = 0, autore = -1, volume = -1, campagna = 0, filtro_autore = -1; bool preferiti = false; std::string cerca;
  int agenda = 0, agenda_sotto = 0, orizzonte = 1, esempio = 0, scorri_diario = 0; std::uint32_t programma = 0, zona = 0; eco::Programma bozza; bool bozza_c = false, solo_questo = false; double sicuro = -9; std::vector<eco::Programma> tolti; std::string tendina, titolo_protocollo;      // programma: quello aperto, 0 una bozza nuova; zona: quello con l'area in vista sul mondo; tendina: l'elenco aperto
};

struct Anteprima { std::string scenario; std::uint32_t seme = 0; int formato = -1; gra::Figura carta; int animali = 0, specie = 0, villaggi = 0, fiori = 0, terre = 0; };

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
  bool pronto() const;                           // niente da ridipingere
  Ambiente ambiente() const;
  bool premi(const std::string& nome);           // aziona il comando con quel nome, se c'è sullo schermo (per le prove e le foto)
  std::vector<std::string> comandi() const;
  bool finito = false, vuole_foto = false, muto = false;
  bool scrive() const { return !penna_.campo.empty(); }          // una casella di testo aspetta le lettere
  Studio st;

  // stato, aperto alle prove
  eco::Mondo m;
  gra::Veduta v;
  Pagina pagina = Pagina::Mondo;
  int velocita = 1; bool pausa = false;
  void nuovo(const std::string& scenario, std::uint32_t seme, int formato = eco::MEDIA);
  void scorri(double dx, double dy);
  void vai(int cella);
  void scegli_animale(std::uint32_t id);
  void scegli_villaggio(int k);
  void avvisa(const std::string& titolo, const std::string& testo, gra::Px colore, int cella = -1);
  bool salva_in(const std::string& nome);
  bool carica_da(const std::string& nome);
  eco::Registro reg; bool mostra_medaglie = true;      // l'avviso con l'icona; le foto lo spengono
  void scattata();                               // una foto riuscita
  // l'agenda: si lavora su una bozza, che entra nel mondo solo con metti_in_agenda
  void apri_programma(std::uint32_t id); void bozza_nuova(const eco::Programma& p); void programma_qui(int cella); bool metti_in_agenda(); void togli_programma(std::uint32_t id); void prova_programma(std::uint32_t id);
  int esito() const { return esito_; }           // la riga scelta nel verbale
  eco::Laboratorio lab; eco::Protocollo pro; eco::Verbale verbale; bool ha_verbale = false;

 private:
  friend struct Disegno;
  struct Zona { gra::Rett r; std::string nome, aiuto; std::function<void()> premi; std::function<void(int, int)> trascina; std::function<void(int)> rotella; };
  struct Avviso { std::string titolo, testo; gra::Px colore; int cella; double nato; };
  struct Casella { std::string nome; bool c = false; std::string titolo; int giorno = 0, formato = eco::MEDIA; std::uint32_t seme = 0; };
  void tick();                                   // un giorno, subito
  void dopo_tick();
  void prepara_domani();                         // il giorno dopo si calcola in un altro filo, su una copia: il disegno non aspetta mai
  bool domani_vale() const;
  void usa(int cella);
  void cerca_mappa(int x, int y);
  void leggi_caselle();
  void tasto(const Ingresso& e);
  void apri(Pagina p);                           // o la chiude, se è già aperta
  void visita(double dt);                        // i passi al museo
  void esamina();                                // al museo: guarda da vicino la vetrina più vicina
  void lancia_campagna(int k);
  void osserva(double dt);                       // ciò che il registro impara da chi gioca, e le medaglie appena prese
  void leggi_registro();
  void salva_registro();
  void dimentica();                              // un altro mondo: ciò che le pagine ricordavano non vale più
  struct Penna { std::string campo, testo; size_t max = 0; std::function<void(const std::string&)> fine, mentre; } penna_;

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
  std::function<void(int, int)> presa_fn_; int strappo_ = 0, strappo_x_ = 0, strappo_y_ = 0;      // quanti movimenti dal clic: 0 è il clic stesso
  eco::Mano mano_ = eco::Mano::Osserva; int variante_ = 0, raggio_ = 1;
  int cella_scelta_ = -1; bool segui_ = false; int scheda_ = 0;
  int scorri_ = 0, intervallo_ = 1, filtro_ = -1;
  int specie_ = 0, locus_ = 0; int esito_ = 0;
  eco::Genoma bozza_; int bozza_piano_ = 0; bool bozza_civile_ = false; std::uint32_t bozza_n_ = 1;
  int scenario_ = 0, formato_ = eco::MEDIA; std::uint32_t seme_nuovo_ = 1;
  std::vector<std::string> esposti_;             // le vetrine della campata, dall'ultimo disegno
  int verbale_campagna_ = -1; std::uint32_t verbale_seme_ = 0;
  int campagna_ = -1;                            // quale ipotesi sta provando il laboratorio, −1 se è un esperimento del giocatore
  bool interfaccia_ = true, minimappa_ = true, menu_veli_ = false, menu_calamita_ = false, notte_ = true;
  std::vector<int> premi_; double premio_nato_ = -1;      // medaglie da mostrare, una alla volta
  std::vector<std::string> viste_; std::uint32_t compagno_ = 0; int giorni_insieme_ = 0; double notte_vista_ = 0;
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
  // attrezzi delle pagine di studio
  int schede(std::initializer_list<const char*> nomi, int& scelta, int x = 14, int y = 54);
  void casella(gra::Rett r, const std::string& campo, const std::string& valore, const std::string& vuota, size_t max, std::function<void(const std::string&)> fine, std::function<void(const std::string&)> mentre = {});
  const gra::Figura& memo(const std::string& chiave, const std::function<gra::Figura()>& f);
  // Le cartine delle pagine hanno la stessa grandezza per ogni mondo: 160·s × 90·s pixel, comunque sia fitta la griglia.
  void carta(gra::Rett r, int s, const std::function<gra::Px(int)>& colore, std::function<void(int)> clic = {}, const std::string& nome = "carta");
  int px(int x0, int cella, int s) const { return x0 + (g.m.x(cella) * 160 * s + g.m.L - 1) / g.m.L; }      // l'angolo di una cella nella cartina
  int py(int y0, int cella, int s) const { return y0 + (g.m.y(cella) * 160 * s + g.m.L - 1) / g.m.L; }
  int lato(int s) const { return std::max(1, (160 * s + g.m.L - 1) / g.m.L); }                             // e il suo lato
  gra::Rett settore(int x0, int y0, int k, int s) const { const int d = 160 * s * eco::LATO / g.m.L; return {x0 + k % g.m.SL * d, y0 + k / g.m.SL * d, d, std::min(d, 90 * s - k / g.m.SL * d)}; }
  void rotella(gra::Rett r, const std::string& nome, int passo) { Gioco::Zona z; z.r = r; z.nome = nome; z.rotella = [this, passo](int v) { g.scorri_ = std::max(0, g.scorri_ - v * passo); }; g.zone_.push_back(std::move(z)); }
  void freccia(int x0, int y0, int x1, int y1, gra::Px c);
  std::unordered_map<std::string, gra::Figura> memo_; std::unique_ptr<gra::Tela> sala_; std::string sala_chiave_; int accese_ = 0;      // vetrine già dipinte nella sala
  std::vector<gra::Figura> icone_; int dipinte_ = 0;      // le medaglie si dipingono la prima volta che servono, poche alla volta
  const gra::Figura& icona_di(int id); bool icona_medaglia(int x, int y, int id, float quota, int scala = 1);
  Anteprima nata_; std::future<Anteprima> nasce_;      // il mondo che si sta scegliendo
  // l'agenda
  struct Ritaglio { std::string chiave; gra::Figura carta; std::vector<std::uint8_t> z; int celle = 0, animali = 0, villaggi = 0, muro = 0; } ritaglio_; const Ritaglio& ritaglia(const eco::Programma& p);
  std::function<void()> dopo_;                    // l'elenco a tendina si disegna per ultimo, sopra il resto
  std::vector<std::pair<std::string, std::string>> file_; bool file_letti_ = false; void leggi_protocolli(); void scrivi_file(const std::string& nome, const std::string& testo);
  void scelta(gra::Rett r, const std::string& nome, const std::vector<std::string>& voci, int quale, std::function<void(int)> f, const std::vector<std::string>& aiuti = {}, const char* const* icone = nullptr);
  void passi(int x, int y, const std::string& nome, int grande, std::function<void(int)> f);
  void agenda_elenco(gra::Rett r); void agenda_modulo(gra::Rett r); void agenda_area(gra::Rett r); void agenda_calendario(gra::Rett r); void agenda_traccia(gra::Rett r); void agenda_diario(gra::Rett r); void agenda_protocolli(); void chip_agenda(int x);
  // cornice
  void mondo(); void barra_alta(); void strumenti(); void barra_bassa(); void ispettore(); void minimappa(); void avvisi(); void premio(); void suggerimento();
  // pagine
  void atlante(); void erbario(); void voci(); void museo(); void istituto(); void enciclopedia(); void agenda();
  void popolazioni(); void specie(); void editor(); void societa(); void laboratorio(); void cronaca(); void scoperte(); void medaglie(); void registro(); void leggi(); void nuovo(); void aiuto();
};

std::string num(double x, int decimali = 0);
std::string data(int giorno, bool lunga = false);
std::string descrivi_calendario(const eco::Programma& p);
gra::Aspetto aspetto_di(const eco::Mondo& m, int specie, const eco::Genoma& g, bool femmina, float crescita = 1, float vecchiaia = 0);
extern const gra::Px COLORE_MANTO[int(eco::Manto::N)];
gra::Px in_rilievo(const std::vector<std::uint8_t>& quota, int i, gra::Px c);          // luce da nord-ovest
extern const char* const NOME_PIANO[6];
extern const char* const NOME_PIANI[6];
