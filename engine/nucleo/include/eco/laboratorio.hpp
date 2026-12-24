// Esperimenti appaiati: ogni coppia parte dalla stessa copia del mondo e dallo stesso caso, e differisce per un solo fattore.
#pragma once
#include <atomic>
#include <memory>
#include <thread>

#include "eco/agenda.hpp"

namespace eco {

struct Fattore { const char* chiave; const char* nome; const char* spiega; int legge; float controllo, trattamento; void (*azione)(Mondo&); };
const std::vector<Fattore>& fattori();          // tutte le leggi, più alcuni interventi

struct Esito { const char* chiave; const char* nome; float (*legge)(const Campione&); int decimali; };
extern const std::vector<Esito> ESITI;
struct EsitoArea { const char* chiave; const char* nome; float Traccia::* campo; int decimali; };
extern const std::vector<EsitoArea> ESITI_AREA;      // misurati solo nel perimetro del programma in esame
int fattore(const char* chiave);                  // −1 se non esiste

struct Protocollo {
  int fattore = 0;
  float controllo = 100, trattamento = 0;
  int giorni = 240, coppie = 12;
  bool mondi_nuovi = false;                      // false: repliche dello stesso mondo; true: semi diversi dello stesso scenario
  int fili = 0;
  std::uint32_t programma = 0;                   // con il fattore «agenda»: quale programma manca nel controllo, 0 tutti
};
struct Riga {                                    // un esito, con la differenza media fra trattamento e controllo
  float controllo = 0, trattamento = 0, differenza = 0, basso = 0, alto = 0, p = 1, p_holm = 1;
  int piu = 0, meno = 0, pari = 0;
  std::vector<float> coppie;                     // differenza di ogni coppia
};
struct Verbale {
  Protocollo pro;
  std::string scenario; int giorno = 0; std::uint32_t seme = 0;
  std::vector<Riga> righe;                       // una per esito
  std::vector<Riga> area;                        // una per esito dell'area, se si prova un solo programma
  std::string soggetto;                          // il nome del programma in esame
  std::vector<std::string> programmi;            // che cosa fa ogni programma in esame, una riga ciascuno
  std::vector<std::array<std::vector<float>, 6>> serie;   // per esito, prima quelli del mondo e poi quelli dell'area: media, basso e alto di controllo e trattamento, un punto al giorno
  double secondi = 0;
};
Verbale esegui(const Mondo& base, const Protocollo& p, std::atomic<int>* fatti = nullptr, std::atomic<bool>* ferma = nullptr);
std::string in_markdown(const Verbale& v);
std::string in_csv(const Verbale& v);

// Le campagne dell'Istituto: una previsione dichiarata prima, un esperimento a coppie, un referto.
enum class Giudizio : std::uint8_t { Regge, Smentita, Incerta, Assente };
Protocollo protocollo(const Ipotesi& h);
Giudizio giudica(const Ipotesi& h, const Verbale& v);
Scritto referto(int ipotesi, const Verbale& v);

// Statistica, esposta per le prove
float permutazioni(const std::vector<float>& d);                          // p bilaterale, cambio di segno
std::pair<float, float> intervallo(const std::vector<float>& d, std::uint64_t seme);   // bootstrap percentile al 95%

class Laboratorio {                               // esecuzione in sottofondo per il gioco
 public:
  ~Laboratorio() { interrompi(); }
  void avvia(const Mondo& base, const Protocollo& p);
  void interrompi();
  bool lavora() const { return attivo_; }
  float avanzamento() const { return totale_ ? float(fatti_.load()) / float(totale_) : 0; }
  bool ritira(Verbale& v);                        // vero una volta sola, quando il verbale è pronto
 private:
  std::thread filo_;
  std::atomic<int> fatti_{0};
  std::atomic<bool> attivo_{false}, ferma_{false}, pronto_{false};
  int totale_ = 0;
  Verbale esito_;
};
}  // namespace eco
