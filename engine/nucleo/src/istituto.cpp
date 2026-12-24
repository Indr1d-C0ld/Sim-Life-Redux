// L'Istituto: cinque naturalisti con una sola misura ciascuno. Scrivono quando la loro misura cambia davvero, e propongono esperimenti con una previsione.
#include <set>

#include "eco/laboratorio.hpp"
#include "interno.hpp"

namespace eco {
const Naturalista ISTITUTO[NATURALISTI] = {
  {"Livia", "Valli", "Zoologia", "animali viventi", "Conto prima di spiegare."},
  {"Nadir", "Serra", "Botanica", "piante erbacee fiorite o in foglia", "Un prato è una folla."},
  {"Iris", "Costa", "Genetica", "genotipi diversi fra le piante", "La varietà si vede quando manca."},
  {"Elio", "Mori", "Ecologia", "quadrati di 5 × 5 celle occupati da animali", "Dove, non soltanto quanti."},
  {"Alba", "Riva", "Paleontologia", "fossili conservati negli strati", "Ciò che manca è quasi tutto."},
};
const std::vector<Ipotesi> IPOTESI = {
  {0, "Erbivori senza cacciatori", "Se volpi e lupi scompaiono, i caprioli aumentano?", "-predatori", 0, 1, "caprioli", 1, "La predazione toglie individui che altrimenti si riprodurrebbero."},
  {0, "Il richiamo che salva", "Se gli animali smettono di chiamarsi, le lepri diminuiscono?", "voci", 100, 0, "lepri", -1, "Un allarme in tempo dovrebbe valere più di quanto costa."},
  {1, "Fiori senza bombi", "Se le colonie si dimezzano due volte, i fiori calano?", "bombi", 100, 25, "fiori", -1, "Senza visite resta soltanto la poca impollinazione del vento."},
  {1, "Il bosco e la pioggia", "Con metà della pioggia, i germogli calano?", "pioggia", 100, 50, "germogli", -1, "I germogli hanno radici corte: la prima sete li uccide."},
  {2, "Mutazione e varietà", "Quadruplicando la mutazione, l'eterozigosi cresce?", "mutazione", 6, 24, "eterozigosi", 1, "Ogni mutazione è una copia che non somiglia più all'altra."},
  {2, "Una soglia più stretta", "Con una soglia di specie di 16 bit, le specie aumentano?", "soglia", 31, 16, "specie", 1, "Basta meno distanza perché due rami non si incrocino più."},
  {3, "Un anno più caldo", "Quattro gradi in più fanno aumentare l'erba?", "calore", 0, 4, "erba", 1, "La stagione di crescita si allunga."},
  {3, "Erba senza cervi", "Senza predatori l'erba diminuisce?", "-predatori", 0, 1, "erba", -1, "Più erbivori, meno pascolo: la cascata trofica."},
  {4, "Dopo la pestilenza", "Un'epidemia riduce gli abitanti dei villaggi?", "peste", 0, 1, "civili", -1, "Dove si vive fitti un morbo nuovo trova tutti insieme."},
  {4, "Gli ingegneri", "Senza castori i caprioli calano?", "-castori", 0, 1, "caprioli", -1, "Le dighe tengono umide le valli, e le valli umide danno pascolo."},
};

float misura_di(const Rilievo& r, int k) {
  switch (k) {
    case 0: return float(r.misure.animali); case 1: return float(r.piante.size()); case 2: return float(r.misure.genotipi); case 4: return float(r.misure.fossili);
    default: { const Griglia m = r.griglia(); std::set<int> q; for (const auto& a : r.animali) q.insert(m.x(a.cella) / 5 + m.y(a.cella) / 5 * (m.L / 5)); return float(q.size()); }
  }
}
void archivia(Mondo& m, Scritto s) {
  if (m.biblioteca.size() >= 160) { const auto k = std::find_if(m.biblioteca.begin(), m.biblioteca.end(), [](const Volume& v) { return !v.preferito && v.nota.empty(); }); m.biblioteca.erase(k == m.biblioteca.end() ? m.biblioteca.begin() : k); }
  m.biblioteca.push_back({std::make_shared<const Scritto>(std::move(s)), 0, ""});
}

static std::string n0(double x) { return std::to_string(long(std::lround(x))); }
static std::string monografia(const Mondo& m, int k, const Rilievo& a, const Rilievo& b, float da, float ad) {
  const Campione &x = a.misure, &y = b.misure; const bool su = ad > da; const int perc = int(std::lround(100 * (ad - da) / da));
  std::string s = "Dal giorno " + std::to_string(x.giorno) + " al giorno " + std::to_string(y.giorno) + " la mia misura, " + ISTITUTO[k].misura + ", passa da " + n0(da) + " a " + n0(ad) + ": " + (perc > 0 ? "+" : "−") + std::to_string(std::abs(perc)) + "%.\n";
  auto confronto = [&](const char* nome, double p, double q) { return std::string(nome) + " da " + n0(p) + " a " + n0(q); };
  switch (k) {
    case 0: { static const char* const P[6] = {"lepri", "caprioli", "cinghiali", "volpi", "lupi", "castori"}; int chi = 0, d = -1; for (int p = 0; p < 6; ++p) if (const int e = std::abs(int(y.per_piano[size_t(p)]) - int(x.per_piano[size_t(p)])); e > d) { d = e; chi = p; }
      s += std::string("Il cambiamento più grande riguarda: ") + confronto(P[chi], x.per_piano[size_t(chi)], y.per_piano[size_t(chi)]) + ". Nello stesso periodo l'erba va " + confronto("", x.erba, y.erba).substr(1) + "."; break; }
    case 1: s += confronto("I bombi vanno", x.bombi, y.bombi) + "; l'umidità media dal " + n0(x.umidita * 100) + "% al " + n0(y.umidita * 100) + "%. I rami vivi dell'erbario sono " + std::to_string(y.rami) + "."; break;
    case 2: s += confronto("Le piante vanno", double(a.piante.size()), double(b.piante.size())) + ": una popolazione più " + (b.piante.size() < a.piante.size() ? "piccola perde combinazioni per puro caso." : "grande ne conserva di più."); break;
    case 3: { std::array<int, int(Manto::N)> p{}, q{}; for (int i = 0; i < m.N; ++i) { ++p[a.manto[size_t(i)]]; ++q[b.manto[size_t(i)]]; } int chi = 0, d = -1; for (int z = 3; z < int(Manto::N); ++z) if (z != int(Manto::Neve) && std::abs(q[size_t(z)] - p[size_t(z)]) > d) { d = std::abs(q[size_t(z)] - p[size_t(z)]); chi = z; }
      s += std::string("Il manto cambiato di più: ") + confronto(NOME_MANTO[chi], p[size_t(chi)], q[size_t(chi)]) + " celle. " + confronto("Gli animali vanno", x.animali, y.animali) + "."; break; }
    default: s += "Un fossile richiede una morte, una sepoltura e uno strato più recente. Le morti fra i due rilievi e l'erosione spiegano la differenza, che non misura quanti animali vivevano."; break;
  }
  s += su ? "\nÈ un'associazione fra due date, non una causa: per la causa serve un esperimento a coppie." : "\nNon so ancora perché. Proporrei una campagna: due copie del mondo, una sola differenza.";
  (void)m; return s;
}
void giorno_istituto(Mondo& m) {
  if (m.in_prova || m.rilievi.size() < 3 || m.giorno % GIORNI_ANNO != 0) return;
  const Rilievo& b = *m.rilievi.back(); const Rilievo* a = nullptr; for (const auto& r : m.rilievi) if (r->misure.giorno == m.giorno - GIORNI_ANNO) a = r.get(); if (!a) return;
  int chi = -1; float forte = 0, da = 0, ad = 0;
  for (int k = 0; k < NATURALISTI; ++k) { const float x = misura_di(*a, k), y = misura_di(b, k); if (std::max(x, y) < 10 || std::fabs(y - x) < 5 || x <= 0) continue; const float r = std::fabs(y - x) / x; if (r >= .25f && r > forte) { forte = r; chi = k; da = x; ad = y; } }
  if (chi < 0) return;
  static const char* const T[NATURALISTI][2] = {{"Una fauna che cresce", "Una fauna che si dirada"}, {"Il prato si allarga", "Il prato si ritira"}, {"Nuove combinazioni", "Varietà perduta"}, {"Territori conquistati", "Territori vuoti"}, {"Un archivio più ricco", "Pagine cancellate"}};
  Scritto s; s.giorno = m.giorno; s.autore = std::uint8_t(chi); s.titolo = std::string(T[chi][ad < da]) + ", anno " + std::to_string(m.giorno / GIORNI_ANNO); s.testo = monografia(m, chi, *a, b, da, ad);
  annota(m, Fatto::Istituto, -1, std::string(ISTITUTO[chi].nome) + " " + ISTITUTO[chi].cognome + " pubblica «" + s.titolo + "»."); archivia(m, std::move(s));
}

// ---------------------------------------------------------------- campagne
Protocollo protocollo(const Ipotesi& h) {
  Protocollo p; const auto& f = fattori(); for (size_t k = 0; k < f.size(); ++k) if (std::string(f[k].chiave) == h.fattore) p.fattore = int(k);
  p.controllo = h.controllo; p.trattamento = h.trattamento; p.giorni = 240; p.coppie = 12; return p;
}
static const Riga* riga_di(const Ipotesi& h, const Verbale& v) { for (size_t k = 0; k < ESITI.size() && k < v.righe.size(); ++k) if (std::string(ESITI[k].chiave) == h.esito) return &v.righe[k]; return nullptr; }
// Un solo esito, dichiarato prima di guardare i dati: qui la correzione per i confronti multipli non serve. Nel laboratorio, dove si guardano tutti gli esiti insieme, sì.
Giudizio giudica(const Ipotesi& h, const Verbale& v) {
  const Riga* r = riga_di(h, v); if (!r) return Giudizio::Assente; if (r->p > .05f) return Giudizio::Incerta; return (r->differenza > 0) == (h.segno > 0) ? Giudizio::Regge : Giudizio::Smentita;
}
Scritto referto(int ipotesi, const Verbale& v) {
  const Ipotesi& h = IPOTESI[size_t(ipotesi)]; const Riga* r = riga_di(h, v); Scritto s; s.giorno = v.giorno; s.autore = h.autore; s.campagna = std::uint8_t(ipotesi + 1); s.titolo = std::string("Campagna: ") + h.titolo; if (!r) { s.testo = "Il verbale non contiene l'esito cercato."; return s; }
  int dec = 0; const char* nome = ""; for (const auto& e : ESITI) if (std::string(e.chiave) == h.esito) { dec = e.decimali; nome = e.nome; }
  auto n = [&](float x) { char b[40]; std::snprintf(b, sizeof b, "%.*f", dec, double(x)); std::string q = b; if (const auto p = q.find('.'); p != std::string::npos) q[p] = ','; if (q[0] == '-') q = "−" + q.substr(1); return q; };
  auto p3 = [](float x) { char b[16]; std::snprintf(b, sizeof b, "%.3f", double(x)); b[1] = ','; return std::string(b); };
  const int concordi = h.segno > 0 ? r->piu : r->meno, contrarie = h.segno > 0 ? r->meno : r->piu;
  s.testo = std::string(h.domanda) + " Previsione: " + (h.segno > 0 ? "sì, in aumento. " : "sì, in calo. ") + h.perche + "\n" + std::to_string(v.pro.coppie) + " coppie di mondi uguali, " + std::to_string(v.pro.giorni) + " giorni dal giorno " + std::to_string(v.giorno) + ". " + nome + ": controllo " + n(r->controllo) + ", trattamento " + n(r->trattamento) + ", differenza media " + n(r->differenza) + ", intervallo al 95% da " + n(r->basso) + " a " + n(r->alto) + ".\n";
  s.testo += "Coppie concordi con la previsione " + std::to_string(concordi) + ", contrarie " + std::to_string(contrarie) + ", pari " + std::to_string(r->pari) + ". p = " + (r->p < .001f ? std::string("meno di 0,001") : p3(r->p)) + ", con lo scambio dei segni nelle coppie.\n";
  switch (giudica(h, v)) {
    case Giudizio::Regge: s.testo += "La previsione regge, in questo modello e a partire da questo mondo. L'esito era uno solo e scritto prima: per questo p non va corretto."; break;
    case Giudizio::Smentita: s.testo += "I dati dicono il contrario di ciò che mi aspettavo. È il risultato più utile: la spiegazione va rifatta."; break;
    default: s.testo += v.pro.coppie < 6 ? "Non posso dire né sì né no: con meno di sei coppie p non scende mai sotto 0,05, qualunque cosa accada." : "Non posso dire né sì né no: una differenza così può nascere dal caso. Servono più coppie o più giorni."; break;
  }
  return s;
}
}  // namespace eco
