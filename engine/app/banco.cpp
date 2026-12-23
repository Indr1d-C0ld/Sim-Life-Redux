// Banco di prova a riga di comando: corse senza grafica, tabelle, esperimenti.
//   banco corri <scenario> <seme> <giorni> [passo]     una riga ogni <passo> giorni
//   banco cronaca <scenario> <seme> <giorni>           gli eventi
//   banco lab <scenario> <seme> <attesa> <fattore> <controllo> <trattamento> <giorni> <coppie> [nuovi]
//   banco scenari <semi> <giorni>                      tenuta di tutti gli scenari, in parallelo
#include <chrono>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "eco/laboratorio.hpp"

using namespace eco;
static void testata() { std::puts("giorno  temp piog |  erba umid min  alb germ fior bomb arvi | lepr capr cing volp lupo cast | nati mort pred fame mala vecc | vill civi cibo camp oper tecn caro patt liti | gini coop dcul omof ling spec H    sp"); }
static void riga(const Mondo& m, const Campione& c) {
  (void)m;
  std::printf("%6d %5.1f %4.1f | %5.0f %4.2f %4.0f %4.0f %4.0f %4.0f %4.0f %4.0f | %4d %4d %4d %4d %4d %4d | %4d %4d %4d %4d %4d %4d | %4d %4d %4.0f %4d %4d %4d %4d %4d %4d | %4.2f %4.2f %4.2f %4.2f %4.2f %4.2f %4.2f %3d\n", c.giorno, double(c.temperatura), double(c.pioggia), double(c.erba), double(c.umidita), double(c.minerale), double(c.alberi), double(c.germogli), double(c.fiori), double(c.bombi), double(c.arvicole), c.per_piano[0], c.per_piano[1], c.per_piano[2], c.per_piano[3], c.per_piano[4], c.per_piano[5], c.nati, c.morti, c.predati, c.fame, c.malati, c.vecchiaia, c.villaggi, c.civili, double(c.scorte), c.campi, c.opere, c.tecniche, c.carovane, c.patti, c.liti, double(c.gini), double(c.cooperazione), double(c.diversita_culturale), double(c.omofilia), double(c.distanza_lingue), double(c.specializzazione), double(c.eterozigosi), c.specie_vive);
}
int main(int n, char** a) {
  const std::string cosa = n > 1 ? a[1] : "";
  if ((cosa == "corri" || cosa == "cronaca") && n >= 5) {
    Mondo m = crea({a[2], std::uint32_t(std::atoi(a[3]))});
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
    Mondo m = crea({a[2], std::uint32_t(std::atoi(a[3]))});
    for (int g = 0; g <= std::atoi(a[4]); ++g) {
      if (g % 240 == 0) for (int p = 0; p < 6; ++p) {
        Caso c{std::uint64_t(g * 7 + p)}; std::vector<const Animale*> v; for (const auto& x : m.animali) if (m.specie[size_t(x.specie)].piano == p) v.push_back(&x);
        if (v.size() < 20) continue;
        double vicini = 0, lontani = 0, proto = 0; int nv = 0, nl = 0, sopra = 0, sopra_v = 0;
        for (int k = 0; k < 4000; ++k) { const Animale &x = *v[size_t(c.intero(int(v.size())))], &y = *v[size_t(c.intero(int(v.size())))]; if (x.id == y.id) continue; const int d = distanza_genetica(x.g, y.g); proto += distanza_genetica(x.g, m.specie[size_t(x.specie)].prototipo) / 4000.; if (scacchi(x.cella, y.cella) < 12) { vicini += d; ++nv; sopra_v += d >= 31; } else { lontani += d; ++nl; sopra += d >= 31; } }
        std::printf("g %5d piano %d n %4zu | vicini %.1f (sopra soglia %.1f%%) | lontani %.1f (%.1f%%) | dal prototipo %.1f | specie %d\n", g, p, v.size(), vicini / std::max(1, nv), 100. * sopra_v / std::max(1, nv), lontani / std::max(1, nl), 100. * sopra / std::max(1, nl), proto, m.oggi.specie_vive);
      }
      avanza(m);
    }
    return 0;
  }
  if (cosa == "lab" && n >= 10) {
    Mondo m = crea({a[2], std::uint32_t(std::atoi(a[3]))});
    for (int g = 0; g < std::atoi(a[4]); ++g) avanza(m);
    Protocollo p; p.fattore = -1;
    for (size_t k = 0; k < fattori().size(); ++k) if (!std::strcmp(fattori()[k].chiave, a[5])) p.fattore = int(k);
    if (p.fattore < 0) { std::fprintf(stderr, "fattore sconosciuto: %s\n", a[5]); return 2; }
    p.controllo = float(std::atof(a[6])); p.trattamento = float(std::atof(a[7])); p.giorni = std::atoi(a[8]); p.coppie = std::atoi(a[9]); p.mondi_nuovi = n > 10;
    const Verbale v = esegui(m, p);
    std::printf("%s\n%.1f s\n", in_markdown(v).c_str(), v.secondi);
    return 0;
  }
  if (cosa == "scenari" && n >= 4) {
    const int semi = std::atoi(a[2]), giorni = std::atoi(a[3]);
    std::atomic<int> k{0}; std::mutex chiave; std::vector<std::thread> t;
    std::vector<std::string> esce(SCENARI.size() * size_t(semi));
    for (int f = 0; f < 18; ++f) t.emplace_back([&] { for (int q; (q = k++) < int(esce.size());) {
      const auto& s = SCENARI[size_t(q) / size_t(semi)];
      Mondo m = crea({s.chiave, std::uint32_t(q % semi) + 1}); const double n0 = nutrienti(m);
      for (int g = 0; g < giorni; ++g) avanza(m);
      const Campione& c = m.oggi; char b[400];
      std::snprintf(b, sizeof b, "%-11s %2d | lep %4d cap %4d cin %4d vol %3d lup %3d cas %3d | erba %5.0f alb %4.0f fio %4.0f | vil %2d civ %4d tec %2d gini %.2f | specie %2d scoperte %2zu | err %.4f", s.chiave, q % semi + 1, c.per_piano[0], c.per_piano[1], c.per_piano[2], c.per_piano[3], c.per_piano[4], c.per_piano[5], double(c.erba), double(c.alberi), double(c.fiori), c.villaggi, c.civili, c.tecniche, double(c.gini), c.specie_vive, m.scoperte.size(), nutrienti(m) - n0 - m.aggiunti + m.tolti);
      esce[size_t(q)] = b;
    } });
    for (auto& x : t) x.join();
    for (const auto& r : esce) std::puts(r.c_str());
    return 0;
  }
  std::puts("banco corri|cronaca <scenario> <seme> <giorni> [passo]\nbanco lab <scenario> <seme> <attesa> <fattore> <controllo> <trattamento> <giorni> <coppie> [nuovi]\nbanco scenari <semi> <giorni>");
  return 2;
}
