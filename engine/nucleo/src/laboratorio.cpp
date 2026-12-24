#include "eco/laboratorio.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>

namespace eco {

const std::vector<Esito> ESITI = {
  {"lepri", "Lepri", [](const Campione& c) { return float(c.per_piano[0]); }, 0},
  {"caprioli", "Caprioli", [](const Campione& c) { return float(c.per_piano[1]); }, 0},
  {"predatori", "Volpi e lupi", [](const Campione& c) { return float(c.per_piano[3] + c.per_piano[4]); }, 0},
  {"erba", "Erba", [](const Campione& c) { return c.erba; }, 0},
  {"alberi", "Alberi adulti", [](const Campione& c) { return c.alberi; }, 0},
  {"germogli", "Germogli", [](const Campione& c) { return c.germogli; }, 0},
  {"fiori", "Fiori", [](const Campione& c) { return c.fiori; }, 0},
  {"eterozigosi", "Eterozigosi", [](const Campione& c) { return c.eterozigosi * 100; }, 1},
  {"specie", "Specie viventi", [](const Campione& c) { return float(c.specie_vive); }, 1},
  {"civili", "Abitanti dei villaggi", [](const Campione& c) { return float(c.civili); }, 0},
  {"villaggi", "Villaggi", [](const Campione& c) { return float(c.villaggi); }, 1},
  {"scorte", "Scorte di cibo", [](const Campione& c) { return c.scorte; }, 0},
  {"tecniche", "Tecniche note", [](const Campione& c) { return float(c.tecniche); }, 1},
  {"cooperazione", "Lealtà al tributo", [](const Campione& c) { return c.cooperazione * 100; }, 1},
  {"gini", "Disuguaglianza (Gini)", [](const Campione& c) { return c.gini * 100; }, 1},
  {"cultura", "Diversità culturale", [](const Campione& c) { return c.diversita_culturale * 100; }, 1},
  {"lingue", "Distanza fra lingue", [](const Campione& c) { return c.distanza_lingue * 100; }, 1},
  {"specializzazione", "Specializzazione", [](const Campione& c) { return c.specializzazione * 100; }, 1},
};

const std::vector<EsitoArea> ESITI_AREA = {{"area_erba", "Erba nell'area, %", &Traccia::erba, 1}, {"area_alberi", "Alberi nell'area", &Traccia::alberi, 0}, {"area_animali", "Selvatici nell'area", &Traccia::animali, 1}, {"area_abitanti", "Abitanti nell'area", &Traccia::abitanti, 1}, {"area_umidita", "Umidità nell'area, %", &Traccia::umidita, 1}};

int fattore(const char* chiave) { const auto& f = fattori(); for (size_t k = 0; k < f.size(); ++k) if (!std::strcmp(f[k].chiave, chiave)) return int(k); return -1; }
const std::vector<Fattore>& fattori() {
  static const std::vector<Fattore> F = [] {
    std::vector<Fattore> f;
    const auto scegli = [](const Legge& l) { const std::string k = l.chiave; return k == "calore" ? 4.f : k == "mutazione" ? 20.f : k == "soglia" ? 16.f : k == "tributo" ? 60.f : k == "misura" ? 80.f : k == "deriva" ? 200.f : k == "ciclo" ? 100.f : 0.f; };
    const Regole base;
    for (size_t k = 0; k < LEGGI.size(); ++k) f.push_back({LEGGI[k].chiave, LEGGI[k].nome, LEGGI[k].spiega, int(k), base.*(LEGGI[k].campo), scegli(LEGGI[k]), nullptr});
    auto togli = [](Mondo& m, auto quale) { for (auto& a : m.animali) if (quale(m.specie[size_t(a.specie)])) { m.tolti += double(a.riserva) + a.beni; a.vivo = 0; } sgombera(m); };
    static auto togli_s = togli;
    f.push_back({"-lupi", "Togliere i lupi", "I lupi scompaiono il primo giorno", -1, 0, 1, [](Mondo& m) { togli_s(m, [](const Specie& s) { return s.piano == 4; }); }});
    f.push_back({"-predatori", "Togliere volpi e lupi", "Tutti i predatori scompaiono il primo giorno", -1, 0, 1, [](Mondo& m) { togli_s(m, [](const Specie& s) { return s.piano == 3 || s.piano == 4; }); }});
    f.push_back({"-castori", "Togliere i castori", "Nessuna diga verrà più costruita", -1, 0, 1, [](Mondo& m) { togli_s(m, [](const Specie& s) { return s.piano == 5; }); }});
    f.push_back({"peste", "Una pestilenza", "Un ceppo nuovo compare nel luogo più affollato", -1, 0, 1, [](Mondo& m) { calamita(m, Calamita::Pestilenza, -1); }});
    f.push_back({"siccita", "Una siccità", "Quarantacinque giorni senza pioggia", -1, 0, 1, [](Mondo& m) { calamita(m, Calamita::Siccita, -1); }});
    f.push_back({"egoismo", "Azzerare il Dono", "Tutti dimenticano l'usanza di contribuire", -1, 0, 1, [](Mondo& m) { for (auto& a : m.animali) a.costume[DONO] = 0; }});
    f.push_back({"mescola", "Rimescolare i costumi", "Ogni abitante riceve costumi a caso: la cultura locale si perde", -1, 0, 1, [](Mondo& m) { for (auto& a : m.animali) { Caso c = caso(m, Uso::Cultura, 31000000ull + a.id); for (auto& k : a.costume) k = std::uint8_t(c.intero(NVALORI)); } }});
    f.push_back({"agenda", "L'agenda", "Il trattamento segue gli interventi programmati, il controllo no", -1, 0, 1, nullptr});
    return f;
  }();
  return F;
}

float permutazioni(const std::vector<float>& d) {
  const size_t n = d.size();
  if (n < 2) return 1;
  double oss = 0; for (const float x : d) oss += x;
  oss = std::abs(oss);
  if (oss < 1e-9) return 1;
  std::uint64_t estremi = 0, tutte = 0;
  if (n <= 14) for (std::uint32_t s = 0; s < (1u << n); ++s) { double t = 0; for (size_t k = 0; k < n; ++k) t += (s >> k) & 1 ? d[k] : -d[k]; estremi += std::abs(t) >= oss - 1e-9; ++tutte; }
  else { Caso c{mescola(n * 7717)}; estremi = tutte = 1; for (int g = 0; g < 20000; ++g) { double t = 0; std::uint32_t b = 0; for (size_t k = 0; k < n; ++k) { if (k % 32 == 0) b = c.u32(); t += b & 1 ? d[k] : -d[k]; b >>= 1; } estremi += std::abs(t) >= oss - 1e-9; ++tutte; } }
  return float(double(estremi) / double(tutte));
}
std::pair<float, float> intervallo(const std::vector<float>& d, std::uint64_t seme) {
  const int n = int(d.size());
  if (n < 2) return {n ? d[0] : 0, n ? d[0] : 0};
  Caso c{mescola(seme + 99)};
  std::vector<float> q(2000);
  for (auto& x : q) { double s = 0; for (int k = 0; k < n; ++k) s += d[size_t(c.intero(n))]; x = float(s / n); }
  std::sort(q.begin(), q.end());
  return {q[50], q[1949]};
}

Verbale esegui(const Mondo& base, const Protocollo& p, std::atomic<int>* fatti, std::atomic<bool>* ferma) {
  const auto t0 = std::chrono::steady_clock::now();
  Verbale v;
  v.pro = p; v.scenario = base.titolo; v.giorno = base.giorno; v.seme = base.seme;
  const Fattore& f = fattori()[size_t(p.fattore)];
  const bool con_agenda = f.legge < 0 && !f.azione;
  const Programma* esame = con_agenda && p.programma ? programma_di(base, p.programma) : nullptr;
  if (con_agenda) {
    v.soggetto = esame ? nome_programma(base, *esame) : "tutta l'agenda";
    for (const auto& q : base.agenda.v) if (!esame || &q == esame) v.programmi.push_back(nome_programma(base, q) + " (" + descrivi_programma(base, q) + (q.sospeso ? ", sospeso" : "") + ")");
  }
  const int prove = p.coppie * 2;
  std::vector<std::vector<Campione>> storie(static_cast<size_t>(prove)); std::vector<std::vector<Traccia>> tracce(static_cast<size_t>(prove));
  std::atomic<int> prossimo{0};
  auto lavoro = [&] {
    for (int k; (k = prossimo++) < prove;) {
      if (ferma && *ferma) return;
      const int coppia = k / 2; const bool tratta = k & 1;
      Mondo m;
      if (p.mondi_nuovi) { m = crea({base.scenario, base.seme * 1000u + std::uint32_t(coppia) + 1, std::max(0, formato_di(base))}); m.regole = regole_proprie(base); for (int g = 0; g < 90; ++g) { avanza(m); if (ferma && *ferma) return; } trapianta(m, base); }
      else m = base;
      m.sale = std::uint32_t(mescola(std::uint64_t(base.sale) * 1315423911ull + std::uint64_t(coppia) + 1));      // la coppia condivide il caso
      m.regole.migranti = 0;                                  // gli arrivi coprirebbero gli effetti
      m.storia.assign(1, m.oggi); m.cronaca.clear();
      m.in_prova = true; m.rilievi.clear(); m.resti.clear(); m.biblioteca.clear(); m.piante.clear(); m.piante.shrink_to_fit();      // l'archivio non entra nelle prove
      m.agenda.atti.clear(); for (auto& q : m.agenda.v) q.traccia.clear();
      if (f.legge >= 0) {                                      // la legge in esame la decide l'esperimento, non l'agenda
        std::erase_if(m.agenda.v, [&](const Programma& q) { return q.azione == Azione::Legge && q.quale == f.legge; }); std::erase_if(m.agenda.prese, [&](const Presa& q) { return q.legge == f.legge; });
        applica_legge(m, LEGGI[size_t(f.legge)], tratta ? p.trattamento : p.controllo);
      } else if (con_agenda) { for (auto& q : m.agenda.v) { if (!tratta && (!p.programma || q.id == p.programma)) q.sospeso = 1; if (q.id == p.programma) q.traccia.push_back(misura_area(m, q.area)); } }
      else if (tratta) f.azione(m);
      for (int g = 0; g < p.giorni; ++g) { avanza(m); if (fatti) ++*fatti; if (ferma && *ferma) return; }
      storie[size_t(k)] = std::move(m.storia); if (esame) if (Programma* q = programma_di(m, p.programma)) tracce[size_t(k)] = std::move(q->traccia);
    }
  };
  const int nuclei = int(std::max(2u, std::thread::hardware_concurrency()));
  const int fili = std::clamp(p.fili ? p.fili : nuclei - 4, 1, prove);
  std::vector<std::thread> squadra;
  for (int k = 0; k < fili; ++k) squadra.emplace_back(lavoro);
  for (auto& t : squadra) t.join();
  if (ferma && *ferma) return v;

  // il valore finale è la media dell'ultimo sesto della prova: un giorno solo sarebbe rumore
  const int coda = std::clamp(p.giorni / 6, 1, 60);
  auto confronta = [&](std::uint64_t seme, auto valore) {      // valore(prova, giorno)
    Riga r; std::array<std::vector<float>, 6> s;
    auto finale = [&](int k) { double q = 0; for (int z = 0; z < coda; ++z) q += valore(k, p.giorni - z); return float(q / coda); };
    for (int c = 0; c < p.coppie; ++c) {
      const float a = finale(2 * c), b = finale(2 * c + 1);
      r.controllo += a / float(p.coppie); r.trattamento += b / float(p.coppie);
      const float d = b - a; r.coppie.push_back(d); r.differenza += d / float(p.coppie);
      if (std::abs(d) < 1e-6f) ++r.pari; else if (d > 0) ++r.piu; else ++r.meno;
    }
    std::tie(r.basso, r.alto) = intervallo(r.coppie, seme);
    r.p = permutazioni(r.coppie);
    for (int braccio = 0; braccio < 2; ++braccio) for (int g = 0; g <= p.giorni; ++g) {
      std::vector<float> x; for (int c = 0; c < p.coppie; ++c) x.push_back(valore(2 * c + braccio, g));
      std::sort(x.begin(), x.end());
      double q = 0; for (const float z : x) q += z;
      s[size_t(braccio * 3)].push_back(float(q / double(x.size()))); s[size_t(braccio * 3 + 1)].push_back(x[x.size() / 10]); s[size_t(braccio * 3 + 2)].push_back(x[x.size() - 1 - x.size() / 10]);
    }
    v.serie.push_back(std::move(s)); return r;
  };
  for (size_t e = 0; e < ESITI.size(); ++e) v.righe.push_back(confronta(e + 1, [&](int k, int g) { const auto& st = storie[size_t(k)]; return ESITI[e].legge(st[st.size() - 1 - size_t(p.giorni - g)]); }));
  if (esame && std::all_of(tracce.begin(), tracce.end(), [&](const auto& t) { return int(t.size()) == p.giorni + 1; }))
    for (size_t e = 0; e < ESITI_AREA.size(); ++e) v.area.push_back(confronta(100 + e, [&](int k, int g) { return tracce[size_t(k)][size_t(g)].*(ESITI_AREA[e].campo); }));
  // correzione di Holm: con molti esiti qualcuno sembra «significativo» per caso. Gli esiti dell'area, se ci sono, contano nella stessa famiglia
  auto riga = [&](size_t k) -> Riga& { return k < v.righe.size() ? v.righe[k] : v.area[k - v.righe.size()]; };
  std::vector<size_t> ordine(v.righe.size() + v.area.size()); for (size_t k = 0; k < ordine.size(); ++k) ordine[k] = k;
  std::sort(ordine.begin(), ordine.end(), [&](size_t a, size_t b) { return riga(a).p < riga(b).p; });
  float finora = 0;
  for (size_t k = 0; k < ordine.size(); ++k) { finora = std::max(finora, std::min(1.f, riga(ordine[k]).p * float(ordine.size() - k))); riga(ordine[k]).p_holm = finora; }
  v.secondi = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  return v;
}

static std::string num(float x, int dec) { char b[48]; std::snprintf(b, sizeof b, "%.*f", dec, double(x)); std::string s = b; if (s[0] == '-' && s.find_first_not_of("-0.") == std::string::npos) s.erase(0, 1); for (auto& c : s) if (c == '.') c = ','; return s; }

std::string in_markdown(const Verbale& v) {
  const Fattore& f = fattori()[size_t(v.pro.fattore)];
  std::string s = "# Verbale · " + std::string(f.nome) + "\n\n";
  s += v.scenario + ", seme " + std::to_string(v.seme) + ", dal giorno " + std::to_string(v.giorno) + ". " + std::to_string(v.pro.coppie) + " coppie da " + std::to_string(v.pro.giorni) + " giorni, " + (v.pro.mondi_nuovi ? "ognuna in un mondo diverso" : "tutte dallo stesso mondo") + ".\n\n";
  s += f.legge >= 0 ? "Controllo " + num(v.pro.controllo, 0) + LEGGI[size_t(f.legge)].unita + ", trattamento " + num(v.pro.trattamento, 0) + LEGGI[size_t(f.legge)].unita + ".\n\n" : std::string(f.spiega) + (v.soggetto.empty() ? "" : ". In esame: " + v.soggetto) + ".\n\n";
  for (const auto& q : v.programmi) s += "- " + q + "\n"; if (!v.programmi.empty()) s += "\n";
  s += "| Esito | Controllo | Trattamento | Differenza | Intervallo 95% | p | p di Holm |\n|---|---:|---:|---:|---:|---:|---:|\n";
  for (size_t k = 0; k < v.righe.size(); ++k) { const Riga& r = v.righe[k]; const int d = ESITI[k].decimali; s += std::string("| ") + ESITI[k].nome + " | " + num(r.controllo, d) + " | " + num(r.trattamento, d) + " | " + num(r.differenza, d) + " | " + num(r.basso, d) + " … " + num(r.alto, d) + " | " + num(r.p, 4) + " | " + num(r.p_holm, 4) + " |\n"; }
  for (size_t k = 0; k < v.area.size(); ++k) { const Riga& r = v.area[k]; const int d = ESITI_AREA[k].decimali; s += std::string("| ") + ESITI_AREA[k].nome + " | " + num(r.controllo, d) + " | " + num(r.trattamento, d) + " | " + num(r.differenza, d) + " | " + num(r.basso, d) + " … " + num(r.alto, d) + " | " + num(r.p, 4) + " | " + num(r.p_holm, 4) + " |\n"; }
  s += "\nValori finali: media dell'ultimo sesto della prova. Intervalli: bootstrap percentile. p: test di permutazione sui segni delle differenze appaiate, bilaterale.\n";
  if (!v.pro.mondi_nuovi) s += "Le repliche partono dallo stesso mondo: il risultato vale per questo mondo, non per tutti.\n";
  return s;
}
std::string in_csv(const Verbale& v) {
  std::string s = "giorno";
  for (const auto& e : ESITI) for (const char* q : {"controllo", "controllo_p10", "controllo_p90", "trattamento", "trattamento_p10", "trattamento_p90"}) s += std::string(",") + e.chiave + "_" + q;
  if (!v.area.empty()) for (const auto& e : ESITI_AREA) for (const char* q : {"controllo", "controllo_p10", "controllo_p90", "trattamento", "trattamento_p10", "trattamento_p90"}) s += std::string(",") + e.chiave + "_" + q;
  s += "\n";
  for (int g = 0; g <= v.pro.giorni; ++g) { s += std::to_string(g); for (const auto& e : v.serie) for (const auto& c : e) { char b[32]; std::snprintf(b, sizeof b, ",%.4g", double(c[size_t(g)])); s += b; } s += "\n"; }
  return s;
}

void Laboratorio::avvia(const Mondo& base, const Protocollo& p) {
  interrompi();
  fatti_ = 0; totale_ = p.giorni * p.coppie * 2; ferma_ = false; pronto_ = false; attivo_ = true;
  filo_ = std::thread([this, copia = base, p] { esito_ = esegui(copia, p, &fatti_, &ferma_); if (!ferma_) pronto_ = true; attivo_ = false; });
}
void Laboratorio::interrompi() { ferma_ = true; if (filo_.joinable()) filo_.join(); attivo_ = false; }
bool Laboratorio::ritira(Verbale& v) { if (!pronto_) return false; if (filo_.joinable()) filo_.join(); v = std::move(esito_); pronto_ = false; return true; }

}  // namespace eco
