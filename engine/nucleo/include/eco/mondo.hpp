// Il mondo di Ecotono: tutto lo stato della simulazione, copiabile con un'assegnazione.
// Una copia più lo stesso «sale» produce lo stesso futuro, bit per bit: è la base del laboratorio.
#pragma once
#include "eco/matematica.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace eco {

constexpr int GIORNI_ANNO = 120, GIORNI_STAGIONE = 30, PASSI = 4;   // ogni giorno ha quattro passi di movimento

// La forma di un mondo. Le quattro misure sono tutte 16:9: la carta riempie lo schermo con pixel interi, 12, 6, 4 o 3 per cella.
struct Formato { const char* chiave; const char* nome; const char* spiega; int L, A; };
constexpr int NFORMATI = 4, MEDIA = 1;
extern const Formato FORMATI[NFORMATI];
constexpr int LATO = 10;                          // la memoria della terra è divisa in settori di 10 × 10 celle; ai bordi possono essere più piccoli
struct Griglia {
  int L, A, N;                                    // larghezza, altezza, celle
  int SL, SA, NSETTORI;                           // settori per riga, righe di settori, totale
  std::uint32_t inverso;                          // 2³² / L: la riga di una cella si trova con un prodotto, non con una divisione
  constexpr explicit Griglia(int l = 160, int a = 90) : L(l), A(a), N(l * a), SL((l + LATO - 1) / LATO), SA((a + LATO - 1) / LATO), NSETTORI(SL * SA), inverso(std::uint32_t((0x100000000ull + std::uint64_t(l) - 1) / std::uint64_t(l))) {}
  int y(int i) const { return int((std::int64_t(i) * std::int64_t(inverso)) >> 32); }
  int x(int i) const { return i - y(i) * L; }
  bool dentro(int u, int v) const { return u >= 0 && v >= 0 && u < L && v < A; }
  int scacchi(int i, int j) const { return std::max(std::abs(x(i) - x(j)), std::abs(y(i) - y(j))); }
  float distanza(int i, int j) const { return mat::hypot(float(x(i) - x(j)), float(y(i) - y(j))); }
  int settore(int i) const { return x(i) / LATO + y(i) / LATO * SL; }
  int centro_settore(int s) const { return std::min(L - 1, (s % SL) * LATO + 5) + std::min(A - 1, (s / SL) * LATO + 5) * L; }
  float quota_area() const { return float(N) / 14400.f; }            // 1 per il mondo di misura media: popolazioni e nidi crescono con lo spazio
  int proporzione(int n) const { return n * N / 14400; }
  const Griglia& griglia() const { return *this; }
  bool operator==(const Griglia& g) const { return L == g.L && A == g.A; }
};
int formato_di(const Griglia& g);                 // indice in FORMATI, −1 se non c'è
Griglia griglia_di(size_t celle);                 // la forma di un campo dal numero di celle

// Un indice di cella in due byte. Gli ultimi 256 valori sono i negativi (−1 nessuna, −2 resta a casa): così arriva a 65 280 celle
// e per i mondi di prima ha gli stessi byte dei salvataggi della 48 e della 49.
struct Cella {
  std::uint16_t v = 0;
  constexpr Cella() = default;
  constexpr Cella(int i) : v(std::uint16_t(i)) {}
  constexpr operator int() const { return v >= 0xff00 ? int(v) - 0x10000 : int(v); }
};
static_assert(sizeof(Cella) == 2);

inline float limita(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
extern const int DX[9], DY[9];                    // 0 = fermo, poi le otto direzioni

// ---------------------------------------------------------------- caso
// Nessun generatore globale: ogni estrazione dipende da (seme, sale, giorno, uso, chi). Un intervento cambia solo ciò che tocca.
inline std::uint64_t mescola(std::uint64_t z) {
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}
struct Caso {
  std::uint64_t s;
  std::uint32_t u32() { s += 0x9e3779b97f4a7c15ull; return std::uint32_t(mescola(s) >> 32); }
  float uno() { return float(u32() >> 8) * (1.0f / 16777216.0f); }     // [0,1)
  int intero(int n) { return n <= 0 ? 0 : int((std::uint64_t(u32()) * std::uint64_t(n)) >> 32); }
  bool prova(float p) { return uno() < p; }
  float normale() { float q = 0; for (int i = 0; i < 6; ++i) q += uno(); return (q - 3.0f) * 1.41421356f; }
};
enum class Uso : std::uint32_t { Clima = 1, Suolo, Alberi, Semi, Fiori, Bombi, Arvicole, Mente, Passo, Caccia, Nascita, Genoma, Morbo, Societa, Lavoro, Cultura, Lingua, Tecnica, Scambio, Fuoco, Evento, Fondazione, Fossili, Nomi, Raccolto, Geologia, Strati, Voci, Agenda };

// un valore per cella, su heap: copiare un mondo resta una semplice assegnazione
template <class T> struct Campo {
  std::vector<T> v;
  Campo() = default;
  explicit Campo(int n) : v(size_t(n)) {}
  T& operator[](int i) { return v[size_t(i)]; }
  const T& operator[](int i) const { return v[size_t(i)]; }
  void riempi(T x) { std::fill(v.begin(), v.end(), x); }
  auto begin() { return v.begin(); }
  auto end() { return v.end(); }
  auto begin() const { return v.begin(); }
  auto end() const { return v.end(); }
};

// ---------------------------------------------------------------- terreno e piante
enum class Acqua : std::uint8_t { Terra, Mare, Lago, Fiume };
enum Albero : std::uint8_t { Nessuno, Quercia, Pino, Betulla, Salice, NALBERI };

struct Fiore {                       // pianta erbacea diploide, un individuo per cella
  std::uint8_t vivo = 0, bocciolo = 0, nettare = 0, visite = 0;
  std::uint16_t eta = 0, gen = 0;
  std::uint8_t cromo[2] = {0, 0};    // aplotipi: bit 0-1 colore, 2 macchie, 3 tolleranza | 4-5 calendario, 6-7 nettare
  float salute = 0;
  std::uint32_t id = 0, madre = 0, padre = 0;      // dalla 49: chi è, chi l'ha portata, chi ha dato il polline
  std::uint16_t ramo = 0, riserva_ = 0;            // ramo dell'erbario
};
struct SemeFiore { std::uint8_t vivo = 0, attesa = 0; std::uint8_t cromo[2] = {0, 0}; std::uint16_t gen = 0; std::uint32_t madre = 0, padre = 0; };

struct Clima {
  float temperatura = 12, pioggia = 0, vento = 0.3f, direzione = 0;
  int cielo = 0;                     // 0 sereno, 1 nuvoloso, 2 pioggia, 3 temporale, 4 neve
  int resta = 3;
  float anomalia = 0;                // gradi in più o in meno dopo una calamità, si spegne da sola
};

// ---------------------------------------------------------------- genetica animale
// Ventiquattro caratteri quantitativi e otto marcatori neutri su quattro cromosomi da otto loci.
enum Locus : std::uint8_t {
  TAGLIA, ZAMPE, ORECCHIE, CODA, MUSO, PELO, TINTA, CHIARO,
  DISEGNO, PALCHI, ZANNE, METABOLISMO, LONGEVITA, FERTILITA, VISTA, FIUTO,
  IMMUNE_A, IMMUNE_B, GREGARIO, PRUDENTE, PLASTICO, PARATA, CURA, FIERO,
  NEUTRO0, NLOCI = 32
};
extern const char* const NOME_LOCUS[NLOCI];
struct Genoma { std::uint8_t a[2][NLOCI] = {}; };

struct Tratti {                      // fenotipo: ciò che il corpo mostra e fa
  float massa = 1, passo = 2, vista = 4, dieta = 0, metabolismo = 1, vita = 200, maturita = 25, prole = 2;
  float pelo = .5f, gregario = .5f, prudente = .5f, plastico = .5f, parata = .5f, cura = .5f, fiero = .5f, fiuto = .5f, arma = .3f, mimetismo = .5f, consanguineo = 0;
};

struct Specie {
  std::string nome, latino;
  std::uint32_t radice = 0;          // indice della specie madre + 1, 0 se fondatrice
  int nata = 0, estinta = -1;        // giorni
  Genoma prototipo;                  // come in SimLife 1.03: il riferimento con cui si misura la distanza
  int soglia = 31;                   // valore storico di SimLife, su 192 bit di confronto
  std::uint8_t piano = 0;            // piano corporeo: 0 lepre, 1 capriolo, 2 cinghiale, 3 volpe, 4 lupo, 5 castoro
  std::uint8_t civile = 0;           // può fondare villaggi
  int viva = 0, massimo = 0, nati = 0, morti = 0;
};

// ---------------------------------------------------------------- individui
enum class Atto : std::uint8_t { Riposa, Cammina, Bruca, Beve, Caccia, Fugge, Corteggia, Raccoglie, Coltiva, Taglia, Costruisce, Guardia, Insegna, Mercante, Cura, Rito, Accudisce, Combatte, Migra };
enum class Mestiere : std::uint8_t { Nessuno, Raccoglitore, Contadino, Boscaiolo, Costruttore, Guardia, Maestro, Mercante, Guaritore, N };
extern const char* const NOME_MESTIERE[int(Mestiere::N)];
extern const char* const NOME_ATTO[19];

constexpr int NTRATTI = 6, NVALORI = 5;    // vettore culturale alla Axelrod: sei costumi, cinque varianti ciascuno
enum Costume : std::uint8_t { DONO, MISURA, OSPITALITA, ONORE, RITO, ORNAMENTO };
extern const char* const NOME_COSTUME[NTRATTI];
constexpr int NPAROLE = 6;                 // significati nominati da ogni parlante
extern const char* const NOME_SIGNIFICATO[NPAROLE];
constexpr int NLEGAMI = 6;
// Voci degli animali selvatici: tre timbri senza significato fissato, tre contesti. Ognuno impara la sua corrispondenza.
constexpr int NCONTESTI = 3, NTIMBRI = 3, NCREDITI = 4;
enum Contesto : std::uint8_t { PERICOLO, BISOGNO, CIBO };
extern const char* const NOME_CONTESTO[NCONTESTI];
extern const char* const NOME_TIMBRO[NTIMBRI];

struct Legame { std::uint32_t id = 0; float forza = 0; };

struct Animale {
  std::uint32_t id = 0, madre = 0, padre = 0, radice = 0;
  std::int16_t specie = 0; Cella cella = 0;
  Cella orma[PASSI + 1] = {};      // posizione all'inizio del giorno e dopo ogni passo
  std::int16_t nato = 0, eta = 0, gen = 0;
  std::uint8_t femmina = 0, vivo = 1, gravida = 0, riposo = 0, figli = 0;
  std::int8_t verso = 1;
  Atto atto = Atto::Riposa;
  float energia = 0, salute = 1, riserva = 0;    // riserva: nutrienti trattenuti dal corpo, tornano al suolo alla morte
  Genoma g;
  Genoma gp;                              // genoma del padre dei nascituri (solo se gravida)
  std::uint32_t idp = 0;
  Tratti t;
  // malattia
  std::uint8_t morbo = 0, giorni_morbo = 0;      // 0 sano, 1 incubazione, 2 malato, 3 guarito
  std::uint8_t ceppo = 0, memoria_ceppo = 0;
  // vita sociale
  std::int16_t villaggio = -1;
  std::uint32_t capo = 0;                 // branco: id del capobranco seguito
  Mestiere mestiere = Mestiere::Nessuno;
  float fama = 50, beni = 0;
  float mano[int(Mestiere::N)] = {};      // esperienza per mestiere
  std::uint32_t sapere = 0;               // tecniche conosciute, un bit ciascuna
  std::uint8_t costume[NTRATTI] = {};
  std::uint8_t parola[NPAROLE] = {};
  Legame legame[NLEGAMI];
  Cella bersaglio = -1;            // cella di lavoro del giorno, per il disegno
  float donato = 0, ricevuto = 0;
  // dalla versione 49: voci, crescita, luogo di nascita
  float sviluppo = 0;                     // 0 neonato, 1 adulto: con la legge «Crescita dal cibo» dipende da quanto ha mangiato
  std::uint32_t noto_a[NCREDITI] = {};    // di chi si ricorda i richiami…
  std::uint8_t credito[NCREDITI] = {};    // …e quanto gli crede, in centesimi
  std::uint8_t voce[NCONTESTI][NTIMBRI] = {};      // quanto un timbro richiama un contesto
  std::uint8_t spavento = 0, natale = 0, aiuti = 0;      // pericoli vissuti; terra in cui è nato; volte che ha soccorso
  Cella culla = 0;                 // cella di nascita
  std::uint16_t sviato = 0, mentito = 0;  // falsi allarmi creduti e lanciati
};

// ---------------------------------------------------------------- villaggi
enum Tecnica : std::uint8_t { SEMI, INTRECCIO, FUOCO, CAMPI, CESTE, CERAMICA, IRRIGAZIONE, DISPENSA, ARNIE, ERBE, PALIZZATA, ROTAZIONE, SELCIATO, ASSEMBLEA, MULINO, SCRITTURA, NTECNICHE };
struct SchedaTecnica { const char* nome; const char* effetto; std::uint32_t richiede; float difficolta; Mestiere mestiere; };
extern const SchedaTecnica TECNICHE[NTECNICHE];

enum class Opera : std::uint8_t { Casa, Granaio, Campo, Pozzo, Arnia, Officina, Menhir, Mercato, Archivio, Mulino, Tomba, N };
extern const char* const NOME_OPERA[int(Opera::N)];
struct Edificio {                         // i vuoti fra i campi sono scritti: due salvataggi dello stesso mondo sono uguali byte per byte
  Opera tipo = Opera::Casa;
  std::uint8_t vuoto_a = 0;
  Cella cella = 0; std::int16_t villaggio = 0;
  std::int16_t nato = 0;
  float integro = 1;                      // sotto zero diventa rudere
  std::uint8_t rudere = 0, variante = 0, vuoto_b[2] = {};
  float crescita = 0;                     // campi: 0-1; arnie: miele
  std::uint8_t resa = 128, arido = 128, vuoto_c[2] = {};   // carattere delle sementi, selezionato dal raccolto
};
static_assert(sizeof(Edificio) == 24);

struct Villaggio {
  std::string nome;
  Cella cella = 0; std::int16_t specie = 0, nato = 0, finito = -1, da = -1;
  float cibo = 0, legna = 0, fibre = 0;
  std::uint32_t capo = 0, archivio = 0;   // archivio: tecniche scritte, sopravvivono a chi le sa
  std::uint8_t tinta = 0;                 // colore dello stendardo
  // istituzioni, dedotte ogni dieci giorni dai costumi di chi vi abita
  float tributo = .3f, misura = .3f, ospitale = .5f, onore = .3f;
  // misure
  int abitanti = 0, massimo = 0, affamati = 0, case_ = 0, campi = 0, malati = 0;
  float gini = 0, coesione = 0, benessere = 0;
  int guardie = 0, guaritori = 0;
  int carestia = 0, ultimo_viaggio = 0;
  std::uint32_t noto = 0;                 // tecniche disponibili oggi
  std::uint32_t perse = 0;                // tecniche dimenticate
};
struct Rapporto { float fiducia = 0; std::int16_t scambi = 0, liti = 0, ultimo = 0; std::uint8_t patto = 0, vuoto_ = 0; };

struct Carovana {
  std::int16_t da = 0, a = 0, partita = 0;
  std::uint8_t ritorno = 0, viva = 1, specie = 0;
  float cibo = 0, legna = 0, fibre = 0;
  std::uint32_t mercante = 0;
  std::vector<Cella> via;
  float punto = 0, prima = 0;             // posizione lungo la via, oggi e ieri
};

struct Bombo { Cella cella = 0; std::int16_t nido = 0; Cella orma[PASSI + 1] = {}; std::uint8_t polline = 0, carico = 0, col = 0, ha = 0; std::uint32_t id = 0, donatore = 0; };
struct Nido { Cella cella = 0; std::int16_t vuoto_a = 0; float miele = 0; std::uint8_t vivo = 1, vuoto_b = 0; std::int16_t arnia = -1; };      // i vuoti sono dichiarati: così un salvataggio è riproducibile byte per byte

// ---------------------------------------------------------------- memoria della terra
enum class Roccia : std::uint8_t { Sabbia, Limo, Argilla, Torba, Calcare, Cenere, N };
extern const char* const NOME_ROCCIA[int(Roccia::N)];
struct Strato { std::int32_t dal = 0, al = 0; Roccia tipo = Roccia::Limo; std::uint8_t umido = 0; std::uint16_t spesso = 0; };      // spesso: decimi di millimetro
constexpr int NSTRATI = 24;
struct Colonna { Strato s[NSTRATI]; std::int32_t n = 0; };                       // dal più antico al più recente

struct Resto {                       // ciò che resta di un corpo: esposto, sepolto, fossile
  std::uint32_t id = 0;
  std::int32_t morto = 0, sepolto = -1, fossile = -1;
  Cella cella = 0; std::int16_t specie = 0, eta = 0;
  std::uint8_t causa = 0, femmina = 0, stato = 0, qualita = 0, civile = 0, sviluppo = 0;
  Genoma g;
};
struct Esemplare { std::uint32_t id = 0; std::int32_t giorno = -1; std::int16_t specie = 0; Cella cella = 0; std::int16_t eta = 0; std::uint8_t femmina = 0, civile = 0; Genoma g; };      // il primo e l'ultimo di ogni ramo

struct Placca { float x = 0, y = 0, vx = 0, vy = 0; };                           // centro e moto, in celle e celle l'anno
struct Geologia { float mare = .235f, calore = 0, gelo = 0; std::int32_t moti = 0, eruzioni = 0, ultima = -1; };
struct Epoca { const char* nome; float calore, mare, gelo; };
extern const Epoca EPOCHE[4];
constexpr int GIORNI_EPOCA = 240;    // due anni per fase, otto per l'intero ciclo

enum class Manto : std::uint8_t { Mare, Lago, Fiume, Rupe, Neve, Nudo, Prato, Quercia, Pino, Betulla, Salice, Giovane, Campo, Villaggio, Cenere, N };
extern const char* const NOME_MANTO[int(Manto::N)];

struct Passaggio { enum Tipo : std::uint8_t { Ponte, Distacco, Traversata, Contatto } tipo = Ponte; std::uint8_t a = 0, b = 0, vuoto_ = 0; Cella cella = -1; std::int16_t specie = -1; std::int32_t giorno = 0; };
std::string nome_terra(std::uint32_t seme, int terra);

// ---------------------------------------------------------------- erbario
struct Pianta { std::uint32_t id = 0, madre = 0, padre = 0; std::int32_t nata = 0, morta = -1; Cella cella = 0; std::uint16_t ramo = 0; std::uint8_t cromo[2] = {0, 0}; std::uint16_t gen = 0; };
struct Ramo {
  std::uint16_t madre = 0;           // indice del ramo d'origine + 1, 0 se fondatore
  std::uint8_t forma = 0, cromo[2] = {0, 0}, genere = 0;
  std::int32_t nato = 0, estinto = -1, vive = 0, massimo = 0, nate = 0;
  std::uint32_t tipo = 0;            // l'esemplare su cui è descritto
  Cella cella = 0;
  char nome[34] = {};
};

// ---------------------------------------------------------------- chi incontra chi
enum class Legami : std::uint8_t { Preda, Erba, Germogli, Frutti, Fiori, Visita, Polline, Carogna, Soccorso, Contagio, N };
extern const char* const NOME_RELAZIONE[int(Legami::N)];
struct Relazione { std::int16_t a = -1, b = -1; Legami tipo = Legami::Preda; std::uint8_t piena = 0, vuoto_[2] = {}; std::int32_t n = 0, prima = 0, ultima = 0; };

// ---------------------------------------------------------------- istituto
constexpr int NATURALISTI = 5;
struct Naturalista { const char* nome; const char* cognome; const char* materia; const char* misura; const char* motto; };
extern const Naturalista ISTITUTO[NATURALISTI];
struct Scritto { int giorno = 0; std::uint8_t autore = 0, campagna = 0; std::string titolo, testo; };
struct Volume { std::shared_ptr<const Scritto> scritto; std::uint8_t preferito = 0; std::string nota; };

// ---------------------------------------------------------------- cronaca e misure
enum class Fatto : std::uint8_t { Mondo, Nascita, Morte, Estinzione, Specie, Villaggio, Rovina, Tecnica, Perdita, Patto, Lite, Scambio, Morbo, Clima, Fuoco, Capo, Scoperta, Lingua, Intervento, Terra, Ramo, Istituto, N };
struct Evento { int giorno = 0; Fatto tipo = Fatto::Mondo; Cella cella = -1; std::string testo; };

struct Campione {                         // una riga di statistiche al giorno
  int giorno = 0;
  float erba = 0, alberi = 0, germogli = 0, fiori = 0, bombi = 0, arvicole = 0, minerale = 0, temperatura = 0, pioggia = 0, umidita = 0;
  int animali = 0, nati = 0, morti = 0, predati = 0, fame = 0, malati = 0, vecchiaia = 0;
  int specie_vive = 0;
  int villaggi = 0, civili = 0, opere = 0, campi = 0, tecniche = 0, carovane = 0, patti = 0, liti = 0;
  float scorte = 0, gini = 0, diversita = 0, eterozigosi = 0, diversita_culturale = 0, omofilia = 0, distanza_lingue = 0, fiducia = 0, cooperazione = 0, specializzazione = 0;
  std::array<std::int16_t, 12> per_specie{};       // le prime dodici del catalogo
  std::array<std::int16_t, 6> per_piano{};         // lepri, caprioli, cinghiali, volpi, lupi, castori con tutti i loro rami
  // dalla versione 49
  int gridi = 0, falsi = 0, sviati = 0, aiuti = 0;
  int fossili = 0, rami = 0, genotipi = 0, terre = 0, viaggiatori = 0, miste = 0;
  float mare = 0, ghiaccio = 0, intesa = 0;        // intesa: quanto i vicini danno lo stesso senso allo stesso timbro
};

// Rilievo: la fotografia di un giorno. È immutabile e le copie del mondo la condividono.
struct Presenza { Cella cella = 0; std::int16_t chi = 0; };
struct Rilievo {
  Campione misure; Geologia geo; std::uint8_t epoca = 0;
  std::vector<std::uint8_t> quota, manto, placca, massa;      // uno per cella
  std::vector<Presenza> animali, piante;           // chi: specie, oppure ramo dell'erbario
  Griglia griglia() const { return griglia_di(quota.size()); }
};

struct Regole {                           // leggi naturali e sociali regolabili, in percentuale salvo diversa indicazione
  float pioggia = 100, calore = 0, crescita = 100, mutazione = 6, incrocio = 50, predazione = 100, morbo = 100, bombi = 100, soglia = 31;
  float imitazione = 100, conformismo = 40, prestigio = 40, invenzione = 100, insegnamento = 100, scambi = 100, conflitti = 100;
  float tributo = -1;                     // −1: ogni villaggio decide da sé; altrimenti tributo imposto, 0-100
  float misura = -1;                      // −1: libera; altrimenti limite comune al raccolto, 0-100
  float ospitalita = -1;
  float eredita = 100;                    // quota dei beni che passa ai figli
  float migranti = 0;                    // arrivi dai confini quando una specie del luogo sta per sparire
  // dalla versione 49
  float voci = 100, ontogenesi = 100, deriva = 0, ciclo = 0, deposito = 100, erosione = 100;
};
struct Legge { const char* chiave; const char* nome; const char* unita; const char* spiega; float Regole::* campo; float min, max, passo; };
extern const std::vector<Legge> LEGGI;

// Piccoli avvenimenti del giorno, per i segni che si vedono sulla mappa. Non fanno parte dello stato salvato.
enum class Segno : std::uint8_t { Fame, Vecchiaia, Predato, Malattia, Nascita, Amore, Idea, Lezione, Scambio, Lite, Dono, Parola, Raccolto, Trillo, Fischio, Battito, Inganno, Soccorso };
struct Indizio { Cella cella; Segno tipo; };
struct Grido { std::uint32_t chi = 0; Cella cella = 0; std::int16_t specie = 0; Contesto contesto = PERICOLO; std::uint8_t timbro = 0, falso = 0; };

struct Scoperta { std::uint8_t id = 0; int giorno = 0; Cella cella = -1; std::string prova; };

// ---------------------------------------------------------------- agenda: interventi programmati, vedi agenda.hpp
enum class Azione : std::uint8_t { Calore, Pioggia, Crescita, Caccia, Contagio, Pascolo, Arvicole, Libera, Rimuovi, Riserve, Carattere, Semina, Fiori, Concime, Fuoco, Taglia, Barriera, Calamita, Legge, N };
enum class Forma : std::uint8_t { Ovunque, Cerchio, Rettangolo, N };
enum class Solo : std::uint8_t { Tutto, Prato, Bosco, Rive, Villaggi, Selvatico, N };
struct Area {
  Forma forma = Forma::Ovunque; Solo solo = Solo::Tutto;
  std::uint8_t quota_min = 0, quota_max = 100, copertura = 100, vuoto_ = 0;      // in centesimi; le celle coperte dipendono da «sorte» e non cambiano da un giorno all'altro
  Cella centro = 0; std::int16_t rx = 10, ry = 10;      // mezzi lati oltre la cella centrale
  std::uint32_t sorte = 1;
};
static_assert(sizeof(Area) == 16);       // senza vuoti: due aree uguali sono uguali byte per byte
struct Traccia { std::int32_t giorno = 0; float erba = 0, alberi = 0, animali = 0, abitanti = 0, temperatura = 0, umidita = 0; std::int32_t attivo = 0; };      // il perimetro di un programma, un giorno
struct Programma {
  std::uint32_t id = 0;
  Azione azione = Azione::Calore; std::uint8_t eta = 0, sospeso = 0;      // eta: 0 tutti, 1 giovani, 2 adulti
  std::int16_t quale = 0, chi = -1;
  float valore = 0;
  Area area;
  std::int32_t primo = 1, durata = 1, ogni = 1, volte = 1;                // volte 0: senza fine
  std::int32_t fatti = 0, avvii = 0, celle = 0, soggetti = 0, scritto = 0;      // giorni e cicli compiuti, l'ultima applicazione, il giorno in cui è stato scritto
  std::string nome;
  std::vector<Traccia> traccia;
};
struct Atto_ { std::int32_t giorno = 0; std::uint32_t id = 0; std::int32_t celle = 0, soggetti = 0; float valore = 0; std::int16_t quale = 0; Azione azione = Azione::Calore; std::uint8_t vuoto_ = 0; };
struct Presa { std::int32_t legge = 0; float base = 0, imposta = 0; };       // una legge tenuta dall'agenda e il valore a cui tornerà
struct Agenda { std::vector<Programma> v; std::vector<Atto_> atti; std::vector<Presa> prese; std::uint32_t uid = 0; std::int32_t avvii = 0; };
struct Locale { std::vector<float> calore, pioggia, crescita, caccia, contagio; };      // effetti del giorno cella per cella; vuoti se nessun programma li usa

struct Mondo : Griglia {
  explicit Mondo(const Griglia& g = Griglia());
  std::uint32_t seme = 1, sale = 0;
  int giorno = 0;
  std::string scenario = "riserva", titolo = "La riserva";
  Regole regole;
  Clima clima;

  // terreno
  Campo<float> quota{}, umido{}, erba{}, minerale{}, lettiera{}, humus{}, neve{}, carogna{}, fresco{};   // fresco: umidità media delle ultime settimane
  Campo<Acqua> acqua{};
  Campo<Cella> valle{};     // cella verso cui scorre l'acqua, −1 allo sbocco
  Campo<float> flusso{};
  Campo<std::uint8_t> albero{}, vigore{}, dacqua{}, cenere{}, fuoco{}, muro{}, usura{}, arvicole{}, frutti{}, diga{};
  Campo<std::uint16_t> eta_albero{};
  Campo<std::int16_t> terra_di{};  // villaggio che rivendica la cella
  Campo<std::int16_t> opera{};     // indice in opere, −1 se libera
  Campo<Fiore> fiore{};
  Campo<SemeFiore> seme_fiore{};
  std::vector<Nido> nidi;
  std::vector<Bombo> bombi;
  std::uint32_t uid_bombo = 0;

  // vita
  std::vector<Specie> specie;
  std::vector<Animale> animali;
  std::uint32_t uid = 0;
  std::vector<std::vector<float>> odore;   // tracce per specie, come i passaggi di SimLife
  std::uint8_t ceppi = 0;

  // società
  std::vector<Villaggio> villaggi;
  std::vector<Edificio> opere;
  std::vector<Rapporto> rapporti;          // matrice triangolare: vedi rapporto()
  std::vector<Carovana> carovane;

  // memoria
  std::vector<Evento> cronaca;
  std::vector<Campione> storia;
  std::vector<Scoperta> scoperte;
  std::vector<Indizio> segni;
  Campione oggi;
  double aggiunti = 0, tolti = 0;          // nutrienti entrati e usciti dal sistema per intervento

  // dalla versione 49: la terra, l'erbario, le voci, l'istituto
  Geologia geo;
  std::vector<Placca> placche;
  Campo<std::uint8_t> placca{}, massa{};   // massa: la terra emersa a cui la cella appartiene, 0 se troppo piccola
  std::vector<Colonna> colonne;            // una per settore
  std::vector<Resto> resti;
  std::vector<Esemplare> primi, ultimi;    // per specie
  std::vector<Passaggio> passaggi;
  std::vector<Ramo> rami;
  std::vector<Pianta> piante;              // registro: chi è nata da chi, in ordine di id
  std::uint32_t uid_pianta = 0;
  std::vector<Relazione> relazioni;        // tabella a indirizzo, vedi incontra()
  std::vector<Grido> gridi;                // i richiami di oggi: si vedono e si sentono, non si salvano
  std::vector<std::shared_ptr<const Rilievo>> rilievi;
  std::vector<Volume> biblioteca;
  // dalla versione 50
  Agenda agenda;
  Locale locale;                           // si ricava ogni mattina: non si salva
  bool in_prova = false;                   // copia del laboratorio: niente rilievi, resti e scritti
};

inline Caso caso(const Mondo& m, Uso u, std::uint64_t chi = 0) {
  return Caso{mescola((std::uint64_t(m.seme) << 32 | m.sale) + 0x9e3779b97f4a7c15ull * (std::uint64_t(m.giorno) + 1)) ^ mescola((std::uint64_t(u) << 40) + chi * 0xd6e8feb86659fd93ull + 0x632be59bd9b4e019ull)};
}
inline bool terra(const Mondo& m, int i) { return m.acqua[size_t(i)] == Acqua::Terra; }
inline bool guado(const Mondo& m, int i) { return m.acqua[size_t(i)] == Acqua::Fiume && m.flusso[i] < 420; }   // i ruscelli si attraversano
constexpr float RUPE = .9f;                       // oltre questa quota la roccia non si scala
inline bool percorribile(const Mondo& m, int i) { return m.quota[i] < RUPE && (terra(m, i) || guado(m, i)) && !m.muro[i] && !m.fuoco[i]; }
inline int stagione(int giorno) { return (giorno / GIORNI_STAGIONE) % 4; }       // 0 primavera
extern const char* const NOME_STAGIONE[4];

// ---------------------------------------------------------------- funzioni del nucleo
struct Avvio { std::string scenario = "riserva"; std::uint32_t seme = 1; int formato = MEDIA; };
struct Scenario { const char* chiave; const char* nome; const char* domanda; const char* testo; };
extern const std::vector<Scenario> SCENARI;
Mondo crea(const Avvio& a);
Regole regole_di(const std::string& scenario);     // le leggi con cui nasce uno scenario
void avanza(Mondo& m);                     // un giorno
void sgombera(Mondo& m);                   // toglie i morti e riconta le specie
void misura(Mondo& m);                     // riempie m.oggi e aggiorna la storia
constexpr size_t CRONACA_MASSIMO = 4000, CRONACA_TAGLIO = 800;      // oltre il massimo si dimenticano i fatti più vecchi, tutti insieme
void annota(Mondo& m, Fatto f, int cella, std::string testo);
inline void segui_cronaca(const Mondo& m, size_t& visti) { if (visti > m.cronaca.size()) visti = std::min(m.cronaca.size(), visti > CRONACA_TAGLIO ? visti - CRONACA_TAGLIO : 0); }      // dopo un taglio, il segno torna al posto giusto
std::uint64_t impronta(const Mondo& m);    // riassunto dello stato, per le prove di determinismo
double nutrienti(const Mondo& m);          // totale di azoto e simili: si conserva, salvo aggiunti e tolti

// ambiente.cpp
void giorno_clima(Mondo& m);
void giorno_suolo(Mondo& m);
void giorno_alberi(Mondo& m);
void giorno_fuoco(Mondo& m);
void giorno_fiori(Mondo& m);
void giorno_bombi(Mondo& m);
void giorno_arvicole(Mondo& m);
float temperatura(const Mondo& m, int i);
float idoneita(const Mondo& m, int albero, int i);
void deriva_acque(Mondo& m);               // ricalcola pendenze, laghi e fiumi dalle quote
void ripulisci_flora(Mondo& m, int i);     // restituisce al suolo ciò che cresce nella cella

// genetica.cpp
Genoma incrocia(const Mondo& m, const Genoma& madre, const Genoma& padre, Caso& c);
Tratti esprimi(const Genoma& g, int piano);
int distanza_genetica(const Genoma& a, const Genoma& b);    // bit diversi, massimo 192, come SimLife 1.03
Genoma genoma_base(int piano, Caso& c, float varianza = 1);
std::string nome_latino(const Mondo& m, const Genoma& g, std::uint32_t chiave);
int crea_specie(Mondo& m, const Genoma& g, int piano, bool civile);     // specie voluta dal giocatore; −1 se il catalogo è pieno
float valore(const Genoma& g, int locus);  // 0-1, media dei due alleli

// animali.cpp
Animale* nuovo_animale(Mondo& m, int specie, int cella, const Genoma* g, const Animale* madre);
void giorno_animali(Mondo& m);
void muore(Mondo& m, Animale& a, int causa);   // 0 fame, 1 vecchiaia, 2 predazione, 3 malattia, 4 catastrofe, 5 conflitto
Animale* trova(Mondo& m, std::uint32_t id);
const Animale* trova(const Mondo& m, std::uint32_t id);
float capienza(const Tratti& t);
inline bool adulto(const Animale& a) { return a.sviluppo >= 1; }
inline float vecchiaia(const Animale& a) { return limita((float(a.eta) / a.t.vita - .76f) / .24f); }
void contagia(Mondo& m, Animale& a, std::uint8_t ceppo);
void riclassifica(Mondo& m, const Animale& x, const Animale& y);   // speciazione secondo SimLife 1.03
float preda_di(const Mondo& m, const Tratti& a, const Tratti& b);  // 0-1 attitudine di a a cacciare b

// societa.cpp
void mattino_societa(Mondo& m);            // pasti, istituzioni e assegnazione dei compiti
void sera_societa(Mondo& m);               // raccolti, opere, lezioni, scambi, contatti, migrazioni
int fonda(Mondo& m, int cella, int specie, int da);
Rapporto& rapporto(Mondo& m, int a, int b);
const Rapporto& rapporto(const Mondo& m, int a, int b);
int costruisci(Mondo& m, int villaggio, Opera o, int cella);
std::vector<Cella> strada(const Mondo& m, int da, int a);
std::string parola_detta(std::uint8_t codice);
float distanza_lingua(const Animale& a, const Animale& b);
float somiglianza(const Animale& a, const Animale& b);      // 0-1 costumi in comune
void lascia_villaggio(Mondo& m, Animale& a);

// interventi.cpp
enum class Mano : std::uint8_t { Osserva, Semina, Fiori, Acqua, Alza, Abbassa, Pioggia, Fuoco, Libera, Rimuovi, Contagio, Concime, Muro, Taglia, N };
extern const char* const NOME_MANO[int(Mano::N)];
bool interviene(Mondo& m, Mano mano, int cella, int variante, int raggio);
void applica_legge(Mondo& m, const Legge& l, float v);
enum class Calamita : std::uint8_t { Siccita, Alluvione, Gelo, Incendio, Eruzione, Pestilenza, N };
extern const char* const NOME_CALAMITA[int(Calamita::N)];
void calamita(Mondo& m, Calamita c, int cella);

// scoperte.cpp
struct SchedaScoperta { const char* nome; const char* spiega; const char* fonte; };
extern const std::vector<SchedaScoperta> SCHEDE;
void giorno_scoperte(Mondo& m);

// geologia.cpp
void prepara_terra(Mondo& m);              // placche, colonne e terre emerse di un mondo appena nato
void giorno_terra(Mondo& m);               // moto delle placche, eruzioni, ciclo del clima, livello del mare
void giorno_strati(Mondo& m);              // depositi, erosione, sepolture, fossili
void lascia_resti(Mondo& m, const Animale& a, int causa);
void bocca(Mondo& m, int cella, float forza);      // un vulcano: cono, cenere, uno strato datato
void riconosci_terre(Mondo& m);            // dà un nome stabile a ogni terra emersa e annota ponti e distacchi
inline int epoca(const Mondo& m) { return m.regole.ciclo > 0 ? m.giorno / GIORNI_EPOCA % 4 : 0; }
float profondita(const Mondo& m, const Resto& r);  // centimetri sotto la superficie
int strato_di(const Mondo& m, const Resto& r);     // indice nella colonna del suo settore, −1 se non è sepolto o se l'erosione l'ha raggiunto
bool sommerge(Mondo& m, int i, Acqua che); // la cella diventa acqua: ciò che conteneva esce dal bilancio
inline float metri(float quota) { return (quota - .235f) * 1800; }

// erbario.cpp
int forma_di(const std::uint8_t cromo[2]);         // 0-17: colore, macchie, stagione
std::string descrivi_forma(int forma);
void germoglia(Mondo& m, int i, const SemeFiore& s);       // la pianta nella cella i riceve identità e ramo
void iscrivi_fondatrici(Mondo& m);                 // dà un ramo a ogni pianta che non ne ha
void giorno_erbario(Mondo& m);
const Pianta* pianta(const Mondo& m, std::uint32_t id);
std::string newick(const Mondo& m);
bool battezza_ramo(Mondo& m, int ramo, const std::string& nome);     // un nome scelto dal giocatore: falso se è vuoto o già preso
std::string erbario_csv(const Mondo& m);
int genotipi(const Mondo& m);

// voci.cpp
struct Udito { int n = 0; struct { std::int16_t grido; Cella cella; Contesto senso; float fede; } v[3]; };
void mattino_voci(Mondo& m, const std::vector<std::vector<float>>& paura);
const Udito& udito(size_t k);              // ciò che ha sentito stamattina l'animale k: vale fino a sera, nello stesso filo
void sera_voci(Mondo& m);
void impara_voce(Mondo& m, Animale& a, const Animale* madre);
Contesto senso(const Animale& a, int timbro);
float fiducia_in(const Animale& a, std::uint32_t id);
float intesa(const Animale& a, const Animale& b);  // 0-1 timbri letti allo stesso modo

// enciclopedia.cpp
void incontra(Mondo& m, Legami tipo, int a, int b, int quanti = 1);
Manto manto(const Mondo& m, int i);
void rileva(Mondo& m);                     // aggiunge un rilievo e sfoltisce i più vecchi
struct Areale { int persi = 0, nuovi = 0, comuni = 0; std::vector<std::uint8_t> cella; };      // cella: 1 persa, 2 nuova, 3 comune
Areale areale(const Rilievo& a, const Rilievo& b, bool piante, int chi, int raggio = 0);       // chi < 0: il piano corporeo −1−chi
std::vector<std::uint8_t> presenza(const Rilievo& r, bool piante, int chi, int scala, const std::vector<Specie>& s);
float sovrapposti(const Rilievo& r, int a, int b, int scala);      // indice di Jaccard fra due specie su quadrati di `scala` celle
struct Perduto { std::int16_t settore = 0; Manto manto = Manto::Prato; std::int16_t celle = 0; std::int16_t specie = -1; };
std::vector<Perduto> mondi_perduti(const Rilievo& a, const std::vector<const Rilievo*>& dopo);      // assenti in tutti i rilievi dati: un inverno non è una perdita
std::vector<Perduto> mondi_perduti(const Mondo& m);        // dal primo rilievo all'ultimo anno intero

// istituto.cpp
struct Ipotesi { std::uint8_t autore; const char* titolo; const char* domanda; const char* fattore; float controllo, trattamento; const char* esito; int segno; const char* perche; };
extern const std::vector<Ipotesi> IPOTESI;
float misura_di(const Rilievo& r, int naturalista);        // il numero che ognuno segue
void giorno_istituto(Mondo& m);
void archivia(Mondo& m, Scritto s);

// archivio.cpp
void completa(Mondo& m);                   // riempie ciò che un salvataggio più vecchio non conosceva
std::vector<std::uint8_t> imballa(const Mondo& m);
bool sballa(const std::vector<std::uint8_t>& dati, Mondo& m, std::string& errore);
bool salva(const Mondo& m, const std::string& file, std::string& errore);
struct Testata { std::string scenario, titolo; int giorno = 0, formato = MEDIA; std::uint32_t seme = 0; };
bool sbircia(const std::string& file, Testata& t, std::string& errore);          // solo il principio di un salvataggio: un mondo vasto pesa decine di megabyte
bool carica(const std::string& file, Mondo& m, std::string& errore);

}  // namespace eco
