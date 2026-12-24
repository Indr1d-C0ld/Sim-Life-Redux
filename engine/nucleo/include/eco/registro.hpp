// Il registro di chi gioca: conti, primati e medaglie che durano da una partita all'altra. Guarda il mondo e non lo tocca mai.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "eco/laboratorio.hpp"

namespace eco {
enum class Conto : std::uint8_t { Giorni, Nati, Morti, Predati, Fame, Malati, Vecchiaia, SpecieNate, Estinte, Liberate, Rami, Eruzioni, Passaggi, Freddo, Gridi, Falsi, Aiuti, Villaggi, Rovine, Tecniche, Dimenticate, Liti,
  Esperimenti, Coppie, Effetti, Campagne, Monografie, Vetrine, Passi, Foto, Interventi, Calamita, Partite, Programmi, N };
enum class Primato : std::uint8_t { Animali, Generazione, Fiori, Bombi, Alberi, Fossili, Tecniche, Opere, Patti, Villaggio, Eta, Genotipi, Intesa, N };
enum class Insieme : std::uint8_t { Scenari, Ipotesi, Scoperte, Veli, Calamita, Pagine, Misure, N };
struct Voce_ { const char *chiave, *nome; };
extern const Voce_ CONTI[int(Conto::N)], PRIMATI[int(Primato::N)], INSIEMI[int(Insieme::N)];

enum class Fonte : std::uint8_t { Conto, Primato, Insieme };
struct Serie { int categoria; const char *nome, *una, *molte; Fonte fonte; int quale; double soglia[4]; const char* grado[4]; };      // «molte» ha un # al posto del numero
struct Impresa { const char *nome, *testo; };
constexpr int NSERIE = 30, NIMPRESE = 16, NMEDAGLIE = NSERIE * 4 + NIMPRESE, NCATEGORIE = 9;
extern const Serie SERIE[NSERIE];
extern const Impresa IMPRESE[NIMPRESE];
extern const char* const CATEGORIE[NCATEGORIE];
extern const char* const GRADI[4];
enum Imprese_ { DaZero, NessunoPerduto, PartiUguali, AnnoDiPace, Smentita_, Conferma, NomeProprio, AMargine, Nottambulo, Compagno, PrimoScatto, UndiciVeli, SeiPiaghe, DalleCeneri, QuattroClimi, OgniStanza };
int categoria_medaglia(int id);
std::string nome_medaglia(int id);
std::string testo_medaglia(int id);

struct Registro {
  struct Dove { std::string mondo; std::uint32_t seme = 0; int giorno = 0; };
  struct Record { double v = 0; Dove dove; };
  struct Presa { bool ha = false; Dove dove; std::string quando; };
  struct Visita { int volte = 0, giorni = 0, massimo = 0; };
  std::array<double, size_t(Conto::N)> conti{};
  std::array<Record, size_t(Primato::N)> primati{};
  std::array<std::uint32_t, size_t(Insieme::N)> insiemi{};
  std::array<Presa, size_t(NMEDAGLIE)> medaglie{};
  std::map<std::string, Visita> mondi;           // per scenario
  bool mutato = false;                           // c'è qualcosa da scrivere

  void somma(Conto c, double n = 1) { if (n > 0) { conti[size_t(c)] += n; mutato = true; } }
  void segna(Insieme i, int bit) { if (bit >= 0 && bit < 32 && !(insiemi[size_t(i)] >> bit & 1)) { insiemi[size_t(i)] |= 1u << bit; mutato = true; } }
  int quanti(Insieme i) const { return __builtin_popcount(insiemi[size_t(i)]); }
  void primato(Primato p, double v, const Mondo& m);
  double valore(int serie) const;
  int prese() const;
  bool compi(int impresa, const Mondo& m);       // vero se è la prima volta
  std::vector<int> premia(const Mondo& m);       // le medaglie appena raggiunte, dalla più modesta
  void comincia(const Mondo& m, bool nuovo = false);      // un mondo nuovo o caricato: da qui si contano le differenze; quello nuovo conta quando passa il suo primo giorno
  void giorno(const Mondo& m);                   // dopo ogni giorno passato
  void creata() { ++da_.specie; somma(Conto::Liberate); }      // una specie disegnata da chi gioca non è nata nel mondo

  std::string testo() const;                     // un file leggibile, una riga per voce
  bool leggi(const std::string& s);              // le righe che non capisce le salta
  std::string csv() const;

 private:
  bool prendi(int id, const Mondo& m);
  struct { bool nuovo = false; size_t specie = 0, rami = 0, villaggi = 0, passaggi = 0, scritti = 0; int eruzioni = 0, pace = 0, rovine = 0, epoche = 0, avvii = 0; int giorno = -1; std::vector<int> minimo; size_t fatti = 0; } da_;
  std::vector<int> appena_;
};
std::string oggi_();                             // la data del computer, gg/mm/aaaa
}  // namespace eco
