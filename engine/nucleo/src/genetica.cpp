// Genoma diploide, ricombinazione, espressione dei caratteri e distanza fra individui.
#include "interno.hpp"

namespace eco {

const char* const NOME_LOCUS[NLOCI] = {
  "Taglia", "Zampe", "Orecchie", "Coda", "Muso", "Pelo", "Tinta", "Chiarezza",
  "Disegno", "Palchi", "Zanne", "Metabolismo", "Longevità", "Fertilità", "Vista", "Fiuto",
  "Immunità A", "Immunità B", "Gregarietà", "Prudenza", "Plasticità", "Parata", "Cura", "Fierezza",
  "Neutro 1", "Neutro 2", "Neutro 3", "Neutro 4", "Neutro 5", "Neutro 6", "Neutro 7", "Neutro 8"};

// Genomi di riferimento dei sei piani corporei, in centesimi.
static const int BASE[6][24] = {
  // tag zam ore cod mus pel tin chi | dis pal zan met lon fer vis fiu | iA iB gre pru pla par cur fie
  {27, 62, 82, 22, 38, 48, 30, 62, 28, 6, 4, 58, 40, 78, 55, 42, 50, 50, 72, 62, 64, 40, 58, 26},      // lepre
  {72, 70, 58, 16, 66, 42, 34, 50, 34, 66, 3, 42, 62, 16, 60, 50, 50, 50, 56, 72, 34, 58, 48, 32},     // capriolo
  {84, 40, 40, 30, 54, 66, 16, 24, 22, 30, 46, 50, 60, 40, 34, 78, 50, 50, 50, 36, 46, 34, 56, 62},    // cinghiale
  {46, 58, 72, 80, 30, 58, 62, 56, 18, 3, 78, 54, 46, 52, 68, 72, 50, 50, 26, 58, 56, 46, 58, 44},     // volpe
  {80, 72, 56, 62, 36, 70, 12, 42, 16, 5, 94, 46, 58, 42, 70, 80, 50, 50, 78, 40, 58, 42, 62, 72},     // lupo
  {55, 18, 18, 92, 72, 88, 24, 30, 12, 3, 10, 44, 66, 42, 30, 48, 50, 50, 60, 54, 52, 28, 70, 40},     // castoro
};

float valore(const Genoma& g, int l) { return (float(g.a[0][l]) + float(g.a[1][l])) / 510; }

Genoma genoma_base(int piano, Caso& c, float varianza) {
  Genoma g;
  for (int l = 0; l < NLOCI; ++l) {
    const float centro = l < 24 ? float(BASE[piano][l]) * 2.55f : float(mescola(std::uint64_t(piano * 64 + l) * 7919) % 200 + 28);
    const float largo = l == IMMUNE_A || l == IMMUNE_B ? 70 : l >= GREGARIO && l < 24 ? 34 : 17;
    for (auto& filo : g.a) filo[l] = std::uint8_t(limita(centro + (varianza > 0 ? c.normale() * largo * varianza : 0), 0, 255));
  }
  return g;
}

Genoma incrocia(const Mondo& m, const Genoma& madre, const Genoma& padre, Caso& c) {
  Genoma f;
  const Genoma* chi[2] = {&madre, &padre};
  for (int lato = 0; lato < 2; ++lato) for (int k = 0; k < NLOCI; k += 8) {       // quattro cromosomi, al più uno scambio ciascuno
    int filo = int(c.u32() >> 31);
    const int taglio = c.prova(m.regole.incrocio / 100) ? 1 + c.intero(7) : 8;
    for (int j = 0; j < 8; ++j) {
      if (j == taglio) filo ^= 1;
      f.a[lato][k + j] = chi[lato]->a[filo][k + j];
      if (c.prova(m.regole.mutazione / 100)) f.a[lato][k + j] = std::uint8_t(limita(float(f.a[lato][k + j]) + c.normale() * 34, 0, 255));
    }
  }
  return f;
}

// Come in SimLife 1.03 si confrontano 24 byte, 192 bit. Il byte usa un codice a termometro (0-8 tacche):
// la distanza resta un conteggio di bit diversi, ma valori vicini differiscono di pochi bit.
int distanza_genetica(const Genoma& a, const Genoma& b) {
  int d = 0;
  for (int l = 0; l < NLOCI; ++l) {
    if (l >= IMMUNE_A && l < NEUTRO0) continue;                    // difese e comportamento restano fuori dal confronto
    const int x = (a.a[0][l] + a.a[1][l]) * 8 + 255, y = (b.a[0][l] + b.a[1][l]) * 8 + 255;
    d += std::abs(x / 510 - y / 510);
  }
  return d;
}

Tratti esprimi(const Genoma& g, int) {
  Tratti t;
  auto v = [&](int l) { return valore(g, l); };
  t.massa = .25f * mat::exp(2.6f * v(TAGLIA));
  t.passo = limita(1.3f + 2.9f * v(ZAMPE) - .15f * std::abs(t.massa - 1), 1, 4);
  t.vista = 2.5f + 4 * v(VISTA);
  t.fiuto = v(FIUTO);
  t.dieta = v(ZANNE);
  t.metabolismo = .72f + .56f * v(METABOLISMO);
  t.vita = (130 + 330 * v(LONGEVITA)) * mat::pow(t.massa, .18f) * (1.25f - .5f * v(METABOLISMO));
  t.maturita = 14 + 11 * mat::pow(t.massa, .6f) * (1.3f - .6f * v(FERTILITA));
  t.prole = std::max(1.f, (.8f + 1.7f * v(FERTILITA)) * mat::pow(t.massa, -.25f));
  t.pelo = v(PELO); t.gregario = v(GREGARIO); t.prudente = v(PRUDENTE); t.plastico = v(PLASTICO);
  t.parata = v(PARATA); t.cura = v(CURA); t.fiero = v(FIERO);
  t.arma = limita(.62f * v(ZANNE) + .42f * v(PALCHI) + .12f * v(FIERO));
  int uguali = 0;
  for (int l = 0; l < NLOCI; ++l) uguali += std::abs(int(g.a[0][l]) - int(g.a[1][l])) < 4;
  t.consanguineo = limita((float(uguali) - 5) / 27);
  return t;
}

int crea_specie(Mondo& m, const Genoma& g, int piano, bool civile) {
  int vive = 0; for (const auto& s : m.specie) vive += s.viva > 0;
  if (vive >= 32 || m.specie.size() > 4000) return -1;
  Specie s; s.prototipo = g; s.piano = std::uint8_t(piano); s.civile = civile; s.soglia = int(m.regole.soglia); s.nata = m.giorno; s.latino = nome_latino(m, g, 1000u + std::uint32_t(m.specie.size())); s.nome = s.latino;
  m.specie.push_back(std::move(s)); m.odore.emplace_back(size_t(m.N), 0.f);
  annota(m, Fatto::Specie, -1, "Una specie nuova esce dall'editor: " + m.specie.back().latino + ".");
  return int(m.specie.size()) - 1;
}

std::string nome_latino(const Mondo& m, const Genoma& g, std::uint32_t chiave) {
  static const char* const GENERE[6] = {"Lepus", "Capreolus", "Sus", "Vulpes", "Canis", "Castor"};
  static const char* const FONDATORE[6] = {"civilis", "sylvae", "terricola", "callida", "gregarius", "faber"};
  if (chiave < 6) return std::string(GENERE[chiave]) + " " + FONDATORE[chiave];
  // l'epiteto descrive il carattere che più si allontana dal piano di partenza
  int piano = 0, meglio = 1 << 30;
  Caso zero{1};
  for (int p = 0; p < 6; ++p) { const int d = distanza_genetica(g, genoma_base(p, zero, 0)); if (d < meglio) { meglio = d; piano = p; } }
  static const char* const PIU[16] = {"grandis", "velox", "auritus", "caudatus", "rostratus", "villosus", "rubens", "albidus", "maculatus", "cornutus", "dentatus", "ardens", "longaevus", "fecundus", "vigilans", "sagax"};
  static const char* const MENO[16] = {"minor", "brevipes", "microtis", "ecaudatus", "simus", "glaber", "cinereus", "niger", "concolor", "inermis", "mitis", "lentus", "fugax", "rarus", "umbrosus", "vagus"};
  int l = 0; float scarto = 0;
  std::string preso;
  for (const auto& s : m.specie) preso += s.latino + ";";
  for (int giro = 0; giro < 2; ++giro) for (int k = 0; k < 16; ++k) {
    const float d = valore(g, k) - float(BASE[piano][k]) / 100;
    const std::string prova = std::string(GENERE[piano]) + " " + (d > 0 ? PIU[k] : MENO[k]);
    if (std::abs(d) > std::abs(scarto) && (giro || preso.find(prova) == std::string::npos)) { scarto = d; l = k; if (giro) break; }
  }
  std::string nome = std::string(GENERE[piano]) + " " + (scarto > 0 ? PIU[l] : MENO[l]);
  if (preso.find(nome) != std::string::npos) nome += " " + std::string(chiave % 3 == 0 ? "secundus" : chiave % 3 == 1 ? "novus" : "alter");
  return nome;
}

}  // namespace eco
