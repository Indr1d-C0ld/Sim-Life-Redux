// Figure generate da regole: alberi per specie, età e stagione; creature scolpite dal genoma; opere dei villaggi.
#pragma once
#include <memory>
#include <unordered_map>

#include "eco/mondo.hpp"
#include "gra/tela.hpp"

namespace gra {

// ---- alberi
const Figura& albero(int specie, int vigore, int giorno, bool neve, int variante);

// ---- creature
enum class Posa : std::uint8_t { Passo0, Passo1, Passo2, Passo3, Fermo, Bruca, Giace, Lavora0, Lavora1 };
enum Vista : std::uint8_t { Profilo, TreQuarti, Fronte, TreQuartiDietro, Dietro };     // i versi a sinistra sono lo specchio dei primi due e del quarto
struct Aspetto {                                 // ciò che del genoma si vede
  float taglia = .5f, zampe = .5f, orecchie = .5f, coda = .5f, muso = .5f, pelo = .5f, tinta = .5f, chiaro = .5f, disegno = 0, palchi = 0, zanne = 0, parata = 0;
  float crescita = 1, vecchiaia = 0;             // 0 cucciolo, 1 adulto; la vecchiaia comincia dopo tre quarti della vita
  int piano = 0; bool civile = false; int mestiere = 0, veste = -1; bool malato = false, femmina = false;
};
Aspetto aspetto(const eco::Mondo& m, const eco::Animale& a);
Aspetto aspetto(const eco::Genoma& g, int piano, bool civile = false);
void figure_raccogli();                          // a ogni fotogramma: prende le figure finite dagli altri fili
bool figure_attendi();                           // per le foto: aspetta che siano finite tutte; vero se ne mancavano
const Figura& creatura(const Aspetto& a, Posa p, Vista v);                        // figura da campo, con memoria
Figura ritratto(const Aspetto& a, int w, int h, float giro /* gradi */, Posa p = Posa::Fermo);
Figura statua(const Aspetto& a, int w, int h, float giro, float scala, Posa p = Posa::Fermo);      // come il ritratto, ma con la scala fissa: per confrontare le taglie e per camminare
Figura scheletro(const Aspetto& a, int w, int h, float intero, std::uint32_t seme, float giro = 0, bool omologhe = false); // le stesse proporzioni, solo ossa
Rampa pelame(const Aspetto& a, int& scarto);

// ---- opere, cose e simboli
const Figura& opera(eco::Opera o, int variante, int tinta, bool rudere, int fotogramma);
Figura campo_coltivato(float crescita, int resa, bool neve, int variante, int giorno);
const Figura& muro(int vicini, int variante);    // bit: 1 est, 2 ovest, 4 nord, 8 sud
const Figura& diga();
const Figura& fiamma(int k);
const Figura& segno(eco::Segno s);
const Figura& ossa();
const Figura& carretto(int tinta, int k);
const Figura& bombo(int k);
const Figura& arvicola(int k);
const Figura& nido();
const Figura& icona(std::string_view nome);      // simboli dell'interfaccia, 13x13
Tela emblema(int lato);                          // l'icona del programma, da 16 a 256; gli angoli sono VUOTO. Prima serve prepara_colori()
}  // namespace gra
