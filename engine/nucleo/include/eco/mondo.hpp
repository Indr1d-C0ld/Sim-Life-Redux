// Il mondo di Ecotono: tutto lo stato della simulazione, copiabile con un'assegnazione.
// Una copia più lo stesso «sale» produce lo stesso futuro, bit per bit: è la base del laboratorio.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace eco {

constexpr int L = 160, A = 90, N = L * A;       // celle: a 24 pixel sono quattro schermi per quattro, a 6 pixel uno schermo intero
constexpr int GIORNI_ANNO = 120, GIORNI_STAGIONE = 30, PASSI = 4;   // ogni giorno ha quattro passi di movimento

inline int cx(int i) { return i % L; }
inline int cy(int i) { return i / L; }
inline bool dentro(int x, int y) { return x >= 0 && y >= 0 && x < L && y < A; }
inline int scacchi(int i, int j) { return std::max(std::abs(cx(i) - cx(j)), std::abs(cy(i) - cy(j))); }
inline float distanza(int i, int j) { return std::hypot(float(cx(i) - cx(j)), float(cy(i) - cy(j))); }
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
enum class Uso : std::uint32_t { Clima = 1, Suolo, Alberi, Semi, Fiori, Bombi, Arvicole, Mente, Passo, Caccia, Nascita, Genoma, Morbo, Societa, Lavoro, Cultura, Lingua, Tecnica, Scambio, Fuoco, Evento, Fondazione, Fossili, Nomi, Raccolto };

// un valore per cella, su heap: copiare un mondo resta una semplice assegnazione
template <class T> struct Campo {
  std::vector<T> v = std::vector<T>(size_t(N));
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
};
struct SemeFiore { std::uint8_t vivo = 0, attesa = 0; std::uint8_t cromo[2] = {0, 0}; std::uint16_t gen = 0; };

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

struct Legame { std::uint32_t id = 0; float forza = 0; };

struct Animale {
  std::uint32_t id = 0, madre = 0, padre = 0, radice = 0;
  std::int16_t specie = 0, cella = 0;
  std::int16_t orma[PASSI + 1] = {};      // posizione all'inizio del giorno e dopo ogni passo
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
  std::int16_t bersaglio = -1;            // cella di lavoro del giorno, per il disegno
  float donato = 0, ricevuto = 0;
};

// ---------------------------------------------------------------- villaggi
enum Tecnica : std::uint8_t { SEMI, INTRECCIO, FUOCO, CAMPI, CESTE, CERAMICA, IRRIGAZIONE, DISPENSA, ARNIE, ERBE, PALIZZATA, ROTAZIONE, SELCIATO, ASSEMBLEA, MULINO, SCRITTURA, NTECNICHE };
struct SchedaTecnica { const char* nome; const char* effetto; std::uint32_t richiede; float difficolta; Mestiere mestiere; };
extern const SchedaTecnica TECNICHE[NTECNICHE];

enum class Opera : std::uint8_t { Casa, Granaio, Campo, Pozzo, Arnia, Officina, Menhir, Mercato, Archivio, Mulino, Tomba, N };
extern const char* const NOME_OPERA[int(Opera::N)];
struct Edificio {
  Opera tipo = Opera::Casa;
  std::int16_t cella = 0, villaggio = 0;
  std::int16_t nato = 0;
  float integro = 1;                      // sotto zero diventa rudere
  std::uint8_t rudere = 0, variante = 0;
  float crescita = 0;                     // campi: 0-1; arnie: miele
  std::uint8_t resa = 128, arido = 128;   // carattere delle sementi, selezionato dal raccolto
};

struct Villaggio {
  std::string nome;
  std::int16_t cella = 0, specie = 0, nato = 0, finito = -1, da = -1;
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
struct Rapporto { float fiducia = 0; std::int16_t scambi = 0, liti = 0, ultimo = 0; std::uint8_t patto = 0; };

struct Carovana {
  std::int16_t da = 0, a = 0, partita = 0;
  std::uint8_t ritorno = 0, viva = 1, specie = 0;
  float cibo = 0, legna = 0, fibre = 0;
  std::uint32_t mercante = 0;
  std::vector<std::int16_t> via;
  float punto = 0, prima = 0;             // posizione lungo la via, oggi e ieri
};

struct Bombo { std::int16_t cella = 0, nido = 0; std::int16_t orma[PASSI + 1] = {}; std::uint8_t polline = 0, carico = 0, col = 0, ha = 0; std::uint32_t id = 0; };
struct Nido { std::int16_t cella = 0; float miele = 0; std::uint8_t vivo = 1; std::int16_t arnia = -1; };

// ---------------------------------------------------------------- cronaca e misure
enum class Fatto : std::uint8_t { Mondo, Nascita, Morte, Estinzione, Specie, Villaggio, Rovina, Tecnica, Perdita, Patto, Lite, Scambio, Morbo, Clima, Fuoco, Capo, Scoperta, Lingua, Intervento, N };
struct Evento { int giorno = 0; Fatto tipo = Fatto::Mondo; std::int16_t cella = -1; std::string testo; };

struct Campione {                         // una riga di statistiche al giorno
  int giorno = 0;
  float erba = 0, alberi = 0, germogli = 0, fiori = 0, bombi = 0, arvicole = 0, minerale = 0, temperatura = 0, pioggia = 0, umidita = 0;
  int animali = 0, nati = 0, morti = 0, predati = 0, fame = 0, malati = 0, vecchiaia = 0;
  int specie_vive = 0;
  int villaggi = 0, civili = 0, opere = 0, campi = 0, tecniche = 0, carovane = 0, patti = 0, liti = 0;
  float scorte = 0, gini = 0, diversita = 0, eterozigosi = 0, diversita_culturale = 0, omofilia = 0, distanza_lingue = 0, fiducia = 0, cooperazione = 0, specializzazione = 0;
  std::array<std::int16_t, 12> per_specie{};       // le prime dodici del catalogo
  std::array<std::int16_t, 6> per_piano{};         // lepri, caprioli, cinghiali, volpi, lupi, castori con tutti i loro rami
};

struct Regole {                           // leggi naturali e sociali regolabili, in percentuale salvo diversa indicazione
  float pioggia = 100, calore = 0, crescita = 100, mutazione = 6, incrocio = 50, predazione = 100, morbo = 100, bombi = 100, soglia = 31;
  float imitazione = 100, conformismo = 40, prestigio = 40, invenzione = 100, insegnamento = 100, scambi = 100, conflitti = 100;
  float tributo = -1;                     // −1: ogni villaggio decide da sé; altrimenti tributo imposto, 0-100
  float misura = -1;                      // −1: libera; altrimenti limite comune al raccolto, 0-100
  float ospitalita = -1;
  float eredita = 100;                    // quota dei beni che passa ai figli
  float migranti = 0;                    // arrivi dai confini quando una specie del luogo sta per sparire
};
struct Legge { const char* chiave; const char* nome; const char* unita; const char* spiega; float Regole::* campo; float min, max, passo; };
extern const std::vector<Legge> LEGGI;

// Piccoli avvenimenti del giorno, per i segni che si vedono sulla mappa. Non fanno parte dello stato salvato.
enum class Segno : std::uint8_t { Fame, Vecchiaia, Predato, Malattia, Nascita, Amore, Idea, Lezione, Scambio, Lite, Dono, Parola, Raccolto };
struct Indizio { std::int16_t cella; Segno tipo; };

struct Scoperta { std::uint8_t id = 0; int giorno = 0; std::int16_t cella = -1; std::string prova; };

struct Mondo {
  std::uint32_t seme = 1, sale = 0;
  int giorno = 0;
  std::string scenario = "riserva", titolo = "La riserva";
  Regole regole;
  Clima clima;

  // terreno
  Campo<float> quota{}, umido{}, erba{}, minerale{}, lettiera{}, humus{}, neve{}, carogna{}, fresco{};   // fresco: umidità media delle ultime settimane
  Campo<Acqua> acqua{};
  Campo<std::int16_t> valle{};     // cella verso cui scorre l'acqua, −1 allo sbocco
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
struct Avvio { std::string scenario = "riserva"; std::uint32_t seme = 1; };
struct Scenario { const char* chiave; const char* nome; const char* domanda; const char* testo; };
extern const std::vector<Scenario> SCENARI;
Mondo crea(const Avvio& a);
void avanza(Mondo& m);                     // un giorno
void sgombera(Mondo& m);                   // toglie i morti e riconta le specie
void misura(Mondo& m);                     // riempie m.oggi e aggiorna la storia
void annota(Mondo& m, Fatto f, int cella, std::string testo);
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
std::vector<std::int16_t> strada(const Mondo& m, int da, int a);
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

// archivio.cpp
std::vector<std::uint8_t> imballa(const Mondo& m);
bool sballa(const std::vector<std::uint8_t>& dati, Mondo& m, std::string& errore);
bool salva(const Mondo& m, const std::string& file, std::string& errore);
bool carica(const std::string& file, Mondo& m, std::string& errore);

}  // namespace eco
