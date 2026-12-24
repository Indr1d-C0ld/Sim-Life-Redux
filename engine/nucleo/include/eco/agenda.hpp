// L'agenda: interventi programmati, limitati a un'area e a un periodo. Ogni giorno, prima del clima, si guarda quali sono attivi e su quali celle.
#pragma once
#include "eco/mondo.hpp"

namespace eco {
enum class Quale : std::uint8_t { Niente, Bestia, Pianta, Colore, Gene, Disastro, Norma };      // che cosa si sceglie oltre al valore
struct SchedaAzione { const char *chiave, *nome, *unita, *spiega; float min, max, passo, predefinito; Quale quale; bool bestie; int durata; };      // bestie: accetta il filtro per specie ed età
extern const SchedaAzione AZIONI[int(Azione::N)];
extern const char* const NOME_FORMA[int(Forma::N)];
extern const char* const NOME_SOLO[int(Solo::N)];
extern const char* const NOME_ETA[3];
extern const char* const NOME_FORME[6];               // Lepri, Caprioli…
extern const char* const NOME_ALBERO[NALBERI];
extern const char* const NOME_COLORE[3];
constexpr size_t PROGRAMMI_MASSIMO = 64, ATTI_MASSIMO = 4000, TRACCIA_MASSIMO = 960;
constexpr int GIORNO_MASSIMO = 100000;

inline const SchedaAzione& scheda(const Programma& p) { return AZIONI[int(p.azione)]; }
inline const SchedaAzione& scheda(Azione a) { return AZIONI[int(a)]; }
void limiti(const Programma& p, float& min, float& max, float& passo);      // per una legge sono i suoi
int quanti_quali(const Mondo& m, Azione a);
std::string nome_quale(const Mondo& m, Azione a, int quale);
std::string nome_chi(const Mondo& m, int chi);        // −1 tutti, 0… una specie, −2−p un piano corporeo
std::string nome_programma(const Mondo& m, const Programma& p);             // il nome dato, oppure uno ricavato da che cosa fa
std::string valore_scritto(const Programma& p);
std::string descrivi_area(const Mondo& m, const Area& a);
std::string descrivi_programma(const Mondo& m, const Programma& p);         // tutto in una riga, con le date contate da oggi: per i verbali

Programma programma(const Mondo& m, Azione a);        // un programma ragionevole da cui partire, da domani
void rimetti(const Mondo& m, Programma& p);           // riporta ogni campo entro i limiti
bool valido(const Mondo& m, const Programma& p);
int prossima_data(int oggi, int stagione, int giorno);       // il primo giorno dopo oggi che cade in quella stagione, al giorno 1-30
int ultimo_giorno(const Programma& p);                // −1 se non finisce mai
bool attivo(const Programma& p, int giorno);
int prossimo(const Programma& p, int dopo);           // il primo giorno attivo dopo quello dato, −1 se non ce ne sono più

float altezza(const Mondo& m, int i);                 // 0 il mare, 100 la vetta più alta possibile
bool nel_perimetro(const Mondo& m, const Area& a, int i);                   // forma e quota soltanto
bool nell_area(const Mondo& m, const Area& a, int i);                       // con tutti i filtri
std::vector<int> celle_di(const Mondo& m, const Area& a);
std::vector<int> contorno(const Mondo& m, const Area& a);                   // dove passa una barriera
void maschera_area(const Mondo& m, const Area& a, std::vector<std::uint8_t>& z);       // 0 fuori, 1 colpita, 2 esclusa dai filtri, 3 acqua nel perimetro

std::uint32_t programma_nuovo(Mondo& m, Programma p); // 0 se l'agenda è piena
bool cambia_programma(Mondo& m, const Programma& p);  // stesso id; la traccia resta
bool cancella_programma(Mondo& m, std::uint32_t id);
bool sospendi(Mondo& m, std::uint32_t id, bool si);
Programma* programma_di(Mondo& m, std::uint32_t id);
const Programma* programma_di(const Mondo& m, std::uint32_t id);
int bersagli(const Mondo& m, const Programma& p);     // gli animali che colpirebbe oggi
Traccia misura_area(const Mondo& m, const Area& a);

void giorno_agenda(Mondo& m);                         // all'inizio del giorno
void sera_agenda(Mondo& m);                           // misura ogni area a giornata finita
Regole regole_proprie(const Mondo& m);                // le leggi senza quelle tenute dall'agenda
const Presa* presa(const Mondo& m, int legge);        // la legge è tenuta da un programma?
void trapianta(Mondo& m, const Mondo& da);            // la stessa agenda in un altro mondo dello stesso scenario, alla stessa distanza di giorni

// Protocolli: l'agenda in un file di testo, leggibile e valido per ogni misura del mondo.
std::string protocollo_testo(const Mondo& m, const std::string& titolo, std::uint32_t solo = 0);
struct Letto { std::string titolo; std::vector<Programma> v; std::vector<std::string> note; };
bool leggi_protocollo(const Mondo& m, const std::string& testo, Letto& l, std::string& errore);
struct Esempio { const char *nome, *spiega, *testo; };
extern const std::vector<Esempio> ESEMPI;
std::string agenda_csv(const Mondo& m);               // un atto per riga
std::string traccia_csv(const Mondo& m, const Programma& p);
}  // namespace eco
