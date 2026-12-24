// Banco di prova a riga di comando: corse senza grafica, tabelle, esperimenti.
//   banco corri <scenario> <seme> <giorni> [passo]     una riga ogni <passo> giorni
//   banco cronaca <scenario> <seme> <giorni>           gli eventi
//   banco lab <scenario> <seme> <attesa> <fattore> <controllo> <trattamento> <giorni> <coppie> [nuovi]
//   banco agenda <scenario> <seme> <attesa> <protocollo> <giorni> [passo]      un protocollo: un file, oppure il numero di un esempio
//   banco scenari <semi> <giorni> [misura]             tenuta di tutti gli scenari, in parallelo
//   banco misure <scenario> <semi> <giorni>            lo stesso scenario nelle quattro misure
// Dopo lo scenario si può scrivere la misura della mappa: riserva@piccola, @media, @grande, @vasta.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>

#include "console.hpp"
#include "eco/laboratorio.hpp"

using namespace eco;
// Lo scenario può portare con sé la misura della mappa: riserva, riserva@piccola, riserva@grande, riserva@vasta.
static Avvio avvio(const std::string& s, std::uint32_t seme) {
  const auto p = s.find('@'); Avvio a{s.substr(0, p), seme}; if (p == std::string::npos) return a;
  for (int k = 0; k < NFORMATI; ++k) if (s.substr(p + 1) == FORMATI[k].chiave) { a.formato = k; return a; }
  std::fprintf(stderr, "misura sconosciuta: %s\n", s.c_str() + p + 1); std::exit(2);
}
static bool programma_agenda(Mondo& m, const std::string& che) {      // un file, oppure 1-8: un esempio
  std::string t, e; const int k = std::atoi(che.c_str());
  if (k >= 1 && k <= int(ESEMPI.size())) t = ESEMPI[size_t(k - 1)].testo; else { std::ifstream f(che); if (!f) { std::fprintf(stderr, "non trovo %s\n", che.c_str()); return false; } t.assign(std::istreambuf_iterator<char>(f), {}); }
  Letto l; if (!leggi_protocollo(m, t, l, e)) { std::fprintf(stderr, "%s: %s\n", che.c_str(), e.c_str()); return false; }
  for (const auto& n : l.note) std::printf("nota: %s\n", n.c_str());
  for (const auto& p : l.v) programma_nuovo(m, p);
  return true;
}
static void testata() { std::puts("giorno  temp piog |  erba umid min  alb germ fior bomb arvi | lepr capr cing volp lupo cast | nati mort pred fame mala vecc | vill civi cibo camp oper tecn caro patt liti | gini coop dcul omof ling spec H    sp"); }
static void riga(const Mondo& m, const Campione& c) {
  (void)m;
  std::printf("%6d %5.1f %4.1f | %5.0f %4.2f %4.0f %4.0f %4.0f %4.0f %4.0f %4.0f | %4d %4d %4d %4d %4d %4d | %4d %4d %4d %4d %4d %4d | %4d %4d %4.0f %4d %4d %4d %4d %4d %4d | %4.2f %4.2f %4.2f %4.2f %4.2f %4.2f %4.2f %3d\n", c.giorno, double(c.temperatura), double(c.pioggia), double(c.erba), double(c.umidita), double(c.minerale), double(c.alberi), double(c.germogli), double(c.fiori), double(c.bombi), double(c.arvicole), c.per_piano[0], c.per_piano[1], c.per_piano[2], c.per_piano[3], c.per_piano[4], c.per_piano[5], c.nati, c.morti, c.predati, c.fame, c.malati, c.vecchiaia, c.villaggi, c.civili, double(c.scorte), c.campi, c.opere, c.tecniche, c.carovane, c.patti, c.liti, double(c.gini), double(c.cooperazione), double(c.diversita_culturale), double(c.omofilia), double(c.distanza_lingue), double(c.specializzazione), double(c.eterozigosi), c.specie_vive);
}
int main(int n, char** a) {
  prepara_console();
  const std::string cosa = n > 1 ? a[1] : "";
  if ((cosa == "corri" || cosa == "cronaca") && n >= 5) {
    Mondo m = crea(avvio(a[2], std::uint32_t(std::atoi(a[3]))));
    const int giorni = std::atoi(a[4]), passo = n > 5 ? std::atoi(a[5]) : 30;
    const double n0 = nutrienti(m);
    if (cosa == "corri") { testata(); riga(m, m.oggi); }
    const auto t0 = std::chrono::steady_clock::now();
    Campione f{};                                  // i flussi si sommano fra una riga e l'altra, gli stati sono quelli del giorno
    for (int g = 1; g <= giorni; ++g) {
      avanza(m);
      const Campione& o = m.oggi;
      f.nati += o.nati; f.morti += o.morti; f.predati += o.predati; f.fame += o.fame; f.malati += o.malati; f.vecchiaia += o.vecchiaia; f.liti += o.liti;
      if (cosa == "corri" && g % passo == 0) { Campione q = o; q.nati = f.nati; q.morti = f.morti; q.predati = f.predati; q.fame = f.fame; q.malati = f.malati; q.vecchiaia = f.vecchiaia; q.liti = f.liti; f = {}; riga(m, q); }
    }
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (cosa == "cronaca") for (const auto& e : m.cronaca) std::printf("%5d  %s\n", e.giorno, e.testo.c_str());
    std::printf("%.0f giorni/s, bilancio nutrienti %.5f su %.0f, impronta %016llx\n", giorni / s, nutrienti(m) - n0 - m.aggiunti + m.tolti, n0, static_cast<unsigned long long>(impronta(m)));
    for (const auto& q : m.scoperte) std::printf("  scoperta g.%d %s: %s\n", q.giorno, SCHEDE[q.id].nome, q.prova.c_str());
    return 0;
  }
  if (cosa == "geni" && n >= 5) {                   // distanze genetiche dentro e fra gruppi lontani, per tarare la soglia di specie
    Mondo m = crea(avvio(a[2], std::uint32_t(std::atoi(a[3]))));
    for (int g = 0; g <= std::atoi(a[4]); ++g) {
      if (g % 240 == 0) for (int p = 0; p < 6; ++p) {
        Caso c{std::uint64_t(g * 7 + p)}; std::vector<const Animale*> v; for (const auto& x : m.animali) if (m.specie[size_t(x.specie)].piano == p) v.push_back(&x);
        if (v.size() < 20) continue;
        double vicini = 0, lontani = 0, proto = 0; int nv = 0, nl = 0, sopra = 0, sopra_v = 0;
        for (int k = 0; k < 4000; ++k) { const Animale &x = *v[size_t(c.intero(int(v.size())))], &y = *v[size_t(c.intero(int(v.size())))]; if (x.id == y.id) continue; const int d = distanza_genetica(x.g, y.g); proto += distanza_genetica(x.g, m.specie[size_t(x.specie)].prototipo) / 4000.; if (m.scacchi(x.cella, y.cella) < 12) { vicini += d; ++nv; sopra_v += d >= 31; } else { lontani += d; ++nl; sopra += d >= 31; } }
        std::printf("g %5d piano %d n %4zu | vicini %.1f (sopra soglia %.1f%%) | lontani %.1f (%.1f%%) | dal prototipo %.1f | specie %d\n", g, p, v.size(), vicini / std::max(1, nv), 100. * sopra_v / std::max(1, nv), lontani / std::max(1, nl), 100. * sopra / std::max(1, nl), proto, m.oggi.specie_vive);
      }
      avanza(m);
    }
    return 0;
  }
  if (cosa == "lab" && n >= 10) {
    Mondo m = crea(avvio(a[2], std::uint32_t(std::atoi(a[3]))));
    for (int g = 0; g < std::atoi(a[4]); ++g) avanza(m);
    Protocollo p; p.fattore = -1;
    for (size_t k = 0; k < fattori().size(); ++k) if (!std::strcmp(fattori()[k].chiave, a[5])) p.fattore = int(k);
    if (p.fattore < 0 && !std::strncmp(a[5], "agenda:", 7)) { if (!programma_agenda(m, a[5] + 7)) return 2; p.fattore = fattore("agenda"); p.programma = std::uint32_t(std::atoi(a[7])); }      // il trattamento è il programma in esame, 0 tutti
    if (p.fattore < 0) { std::fprintf(stderr, "fattore sconosciuto: %s\n", a[5]); return 2; }
    p.controllo = float(std::atof(a[6])); p.trattamento = float(std::atof(a[7])); p.giorni = std::atoi(a[8]); p.coppie = std::atoi(a[9]); p.mondi_nuovi = n > 10;
    const Verbale v = esegui(m, p);
    std::printf("%s\n%.1f s\n", in_markdown(v).c_str(), v.secondi);
    return 0;
  }
  if (cosa == "agenda" && n >= 7) {
    Mondo m = crea(avvio(a[2], std::uint32_t(std::atoi(a[3])))); for (int g = 0; g < std::atoi(a[4]); ++g) avanza(m);
    if (!programma_agenda(m, a[5])) return 2;
    const double n0 = nutrienti(m), a0 = m.aggiunti, t0 = m.tolti; const int passo = n > 7 ? std::atoi(a[7]) : 30;
    for (const auto& p : m.agenda.v) std::printf("%u. %s: %s; dal giorno %d, %d giorni ogni %d, %d volte\n", p.id, nome_programma(m, p).c_str(), descrivi_area(m, p.area).c_str(), p.primo, p.durata, p.ogni, p.volte);
    testata(); for (int g = 1; g <= std::atoi(a[6]); ++g) { avanza(m); if (g % passo == 0) riga(m, m.oggi); }
    for (const auto& p : m.agenda.v) { const auto &x = p.traccia.front(), &y = p.traccia.back(); std::printf("%u. %s: %d giorni, %d avvii, celle %d, soggetti %d | area: erba %.0f>%.0f alberi %.0f>%.0f selvatici %.0f>%.0f abitanti %.0f>%.0f\n", p.id, nome_programma(m, p).c_str(), p.fatti, p.avvii, p.celle, p.soggetti, double(x.erba), double(y.erba), double(x.alberi), double(y.alberi), double(x.animali), double(y.animali), double(x.abitanti), double(y.abitanti)); }
    for (const auto& e : m.cronaca) if (e.testo.rfind("Agenda", 0) == 0) std::printf("%5d  %s\n", e.giorno, e.testo.c_str());
    std::printf("bilancio nutrienti %.5f su %.0f\n", nutrienti(m) - n0 - (m.aggiunti - a0) + (m.tolti - t0), n0);
    return 0;
  }
  if (cosa == "scenari" && n >= 4) {
    const int semi = std::atoi(a[2]), giorni = std::atoi(a[3]); const std::string misura = n > 4 ? std::string("@") + a[4] : "";
    std::atomic<int> k{0}; std::mutex chiave; std::vector<std::thread> t;
    std::vector<std::string> esce(SCENARI.size() * size_t(semi));
    for (int f = 0; f < 18; ++f) t.emplace_back([&] { for (int q; (q = k++) < int(esce.size());) {
      const auto& s = SCENARI[size_t(q) / size_t(semi)];
      Mondo m = crea(avvio(s.chiave + misura, std::uint32_t(q % semi) + 1)); const double n0 = nutrienti(m);
      for (int g = 0; g < giorni; ++g) avanza(m);
      const Campione& c = m.oggi; char b[400];
      std::snprintf(b, sizeof b, "%-11s %2d | lep %4d cap %4d cin %4d vol %3d lup %3d cas %3d | erba %5.0f alb %4.0f fio %4.0f | vil %2d civ %4d tec %2d gini %.2f | specie %2d scoperte %2zu | err %.4f", s.chiave, q % semi + 1, c.per_piano[0], c.per_piano[1], c.per_piano[2], c.per_piano[3], c.per_piano[4], c.per_piano[5], double(c.erba), double(c.alberi), double(c.fiori), c.villaggi, c.civili, c.tecniche, double(c.gini), c.specie_vive, m.scoperte.size(), nutrienti(m) - n0 - m.aggiunti + m.tolti);
      esce[size_t(q)] = b;
    } });
    for (auto& x : t) x.join();
    for (const auto& r : esce) std::puts(r.c_str());
    return 0;
  }
  if (cosa == "misure" && n >= 5) {                        // lo stesso scenario nelle quattro misure, senza arrivi dai margini: chi resta?
    const int semi = std::clamp(std::atoi(a[3]), 1, 64), giorni = std::atoi(a[4]); struct Esce { Campione c; double ms = 0; }; std::vector<Esce> e(size_t(NFORMATI * semi));
    std::atomic<int> k{0}; std::vector<std::thread> t; const int fili = std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 12);
    for (int f = 0; f < fili; ++f) t.emplace_back([&] { for (int q; (q = k++) < int(e.size());) {      // prima le più grandi, così i fili finiscono insieme
      const int f = NFORMATI - 1 - q / semi; Mondo m = crea(avvio(std::string(a[2]) + "@" + FORMATI[f].chiave, std::uint32_t(q % semi) + 1)); m.regole.migranti = 0;
      const auto t0 = std::chrono::steady_clock::now(); for (int g = 0; g < giorni; ++g) avanza(m);
      e[size_t(f * semi + q % semi)] = {m.oggi, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / std::max(1, giorni)};
    } });
    for (auto& x : t) x.join();
    std::printf("%s, %d semi, giorno %d, senza arrivi. Per ogni forma: media dei capi, poi in quanti mondi è ancora viva\n%-8s", a[2], semi, giorni, "misura"); for (int p = 0; p < 6; ++p) std::printf(" %14s", NOME_FORME[p]); std::printf(" %7s %9s %8s %8s\n", "forme", "villaggi", "tecniche", "ms/giorno");
    for (int f = 0; f < NFORMATI; ++f) {
      double forme = 0, vil = 0, tec = 0, ms = 0; std::printf("%-8s", FORMATI[f].chiave);
      for (int p = 0; p < 6; ++p) { double q = 0; int vivi = 0; for (int s = 0; s < semi; ++s) { const int c = e[size_t(f * semi + s)].c.per_piano[p]; q += c; vivi += c > 0; } forme += vivi; std::printf(" %8.0f %2d/%-2d", q / semi, vivi, semi); }
      for (int s = 0; s < semi; ++s) { const auto& x = e[size_t(f * semi + s)]; vil += x.c.villaggi; tec += x.c.tecniche; ms += x.ms; }
      std::printf(" %7.1f %9.1f %8.1f %8.1f\n", forme / semi, vil / semi, tec / semi, ms / semi);
    }
    return 0;
  }
  std::puts("banco corri|cronaca <scenario> <seme> <giorni> [passo]\nbanco lab <scenario> <seme> <attesa> <fattore> <controllo> <trattamento> <giorni> <coppie> [nuovi]\nbanco agenda <scenario> <seme> <attesa> <protocollo|1-8> <giorni> [passo]\nbanco scenari <semi> <giorni> [misura]\nbanco misure <scenario> <semi> <giorni>");
  return 2;
}
