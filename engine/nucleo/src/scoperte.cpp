// Fenomeni noti che il mondo può produrre da sé. Quando uno compare, si apre una scheda con la spiegazione e la fonte.
#include "interno.hpp"

namespace eco {

const std::vector<SchedaScoperta> SCHEDE = {
  {"Cascata trofica", "Più predatori, meno caprioli, più germogli. L'effetto di chi sta in cima alla rete scende fino alle piante, saltando un livello.", "R. T. Paine, 1980"},
  {"Oscillazione di preda e predatore", "Le volpi seguono le lepri con ritardo: crescono quando le prede abbondano, calano dopo di loro.", "A. J. Lotka, 1925; V. Volterra, 1926"},
  {"Collo di bottiglia", "Una popolazione numerosa si riduce a pochi individui. Anche se si riprende, la varietà genetica perduta non torna in fretta.", "M. Nei e altri, 1975"},
  {"Effetto del fondatore", "Una colonia nata da pochi migranti ha costumi e parole diversi dal villaggio di origine: il campione iniziale non era fedele.", "E. Mayr, 1942"},
  {"Speciazione", "Due rami sono così distanti da non potersi più incrociare. La soglia e la procedura sono quelle ricostruite dal codice di SimLife 1.03.", "E. Mayr, 1963; K. Karakotsios, SimLife, 1992"},
  {"Selezione in atto", "La media di un carattere si è allontanata dal prototipo più di quanto la sola deriva renda probabile.", "R. A. Fisher, 1930"},
  {"Successione ecologica", "Dopo il vuoto arrivano le pioniere, betulle e pini, poi le specie d'ombra. Il bosco si prepara da solo il terreno.", "F. E. Clements, 1916; H. A. Gleason, 1926"},
  {"Tragedia dei beni comuni", "Ciascuno raccoglie quanto può da un prato che è di tutti. L'erba finisce, e con lei le scorte.", "G. Hardin, 1968"},
  {"Governo dei beni comuni", "Un villaggio che si dà un limite conserva il proprio pascolo per anni, senza proprietari e senza sovrani.", "E. Ostrom, 1990"},
  {"Cultura cumulativa", "Ogni tecnica poggia sulle precedenti. Nessuno, da solo, potrebbe reinventare ciò che il villaggio sa.", "R. Boyd e P. Richerson, 1985"},
  {"Effetto Tasmania", "Un villaggio che si spopola dimentica: troppo pochi allievi per copiare le tecniche difficili.", "J. Henrich, 2004"},
  {"Nascita di un dialetto", "Villaggi separati cambiano parole per conto proprio. Dopo qualche generazione madre e figlia si capiscono a fatica.", "L. Steels, 1995"},
  {"Convergenza locale, differenze globali", "Dentro i villaggi ci si somiglia sempre di più, fra villaggi restano confini netti. Lo stesso meccanismo produce entrambe le cose.", "R. Axelrod, 1997"},
  {"Omofilia", "Gli amici si somigliano più di due abitanti presi a caso. Il simile cerca il simile, e la rete si chiude.", "M. McPherson e altri, 2001"},
  {"Effetto San Matteo", "In un villaggio la ricchezza è molto concentrata: chi ha di più, accumula e trasmette di più.", "C. Gini, 1912; R. K. Merton, 1968"},
  {"Immunità di gregge", "L'epidemia si è spenta prima di toccare tutti: i guariti hanno protetto gli altri.", "W. O. Kermack e A. G. McKendrick, 1927"},
  {"Divisione del lavoro", "Quasi tutti hanno un mestiere solo. Il villaggio produce di più e ciascuno dipende dagli altri.", "É. Durkheim, 1893"},
  {"Il dono e il patto", "Gli scambi ripetuti sono diventati alleanze. La fiducia cresce più in fretta delle merci.", "M. Mauss, 1925; R. Trivers, 1971"},
  {"Collasso", "Un villaggio popoloso è stato abbandonato. Restano rovine, e fra le rovine crescerà il bosco.", "J. Tainter, 1988"},
  {"Ingegneri dell'ecosistema", "Le dighe dei castori hanno cambiato una valle intera: più acqua, altre piante, altri abitanti.", "C. G. Jones e altri, 1994"},
  {"Memoria di pietra", "Un corpo coperto in tempo, uno strato sopra, giorni abbastanza: ecco un fossile. Quasi tutti gli altri sono spariti senza traccia.", "A. K. Behrensmeyer, 1978"},
  {"Il ponte di terra", "Due terre si uniscono, popolazioni separate si ritrovano e hanno figli. Un braccio di mare in meno cambia la storia di molte specie.", "G. G. Simpson, 1940"},
  {"Un ramo che regge", "Una forma nuova passa di madre in figlia e si diffonde. I caratteri si separano e si ricombinano, non si mescolano come vernici.", "G. Mendel, 1866"},
  {"Un suono diventa parola", "Nessuno ha deciso che cosa significhi quel timbro. L'uso ripetuto ha messo d'accordo quasi tutti.", "D. Lewis, 1969; B. Skyrms, 2010"},
  {"Al lupo!", "Chi grida al pericolo per restare solo col cibo viene ascoltato poche volte. Poi il suo richiamo non sposta più nessuno.", "D. Cheney e R. Seyfarth, 1988"},
  {"Rifugi", "Nel freddo una specie resiste in pochi luoghi. Da lì, quando torna il caldo, ripopola il resto.", "G. Hewitt, 2000"},
  {"Un giorno scritto dappertutto", "La stessa cenere è caduta su molti settori. Quello strato è un orologio: sotto è prima, sopra è dopo.", "S. Thorarinsson, 1944"},
  {"Dividere il pasto", "Chi ha mangiato cede energia a chi chiama. Funziona finché chi dà trova, un giorno, chi gli rende.", "G. S. Wilkinson, 1984"},
};

void giorno_scoperte(Mondo& m) {
  auto gia = [&](int k) { for (const auto& s : m.scoperte) if (s.id == k) return true; return false; };
  auto trovata = [&](int k, int cella, std::string prova) {
    if (gia(k)) return;
    m.scoperte.push_back({std::uint8_t(k), m.giorno, Cella(cella), prova});
    annota(m, Fatto::Scoperta, cella, std::string("Scoperta: ") + SCHEDE[size_t(k)].nome + ".");
  };
  const auto& st = m.storia;
  const Campione& o = st.back();
  const int n = int(st.size());
  auto cent = [](float x) { return std::to_string(int(std::lround(x * 100))); };
  auto indietro = [&](int g) -> const Campione& { return st[size_t(std::max(0, n - 1 - g))]; };
  if (n > GIORNI_ANNO + 5) {
    const Campione& p = indietro(GIORNI_ANNO);
    const float pred = float(o.per_piano[3] + o.per_piano[4]), pred0 = float(p.per_piano[3] + p.per_piano[4]);
    if (!gia(0) && p.per_piano[1] > 60 && pred0 > 1) {
      if (float(o.per_piano[4]) > 1.35f * float(p.per_piano[4]) && o.per_piano[1] < .72f * float(p.per_piano[1]) && o.germogli > 1.25f * p.germogli)
        trovata(0, -1, "In un anno lupi da " + std::to_string(p.per_piano[4]) + " a " + std::to_string(o.per_piano[4]) + ", caprioli da " + std::to_string(p.per_piano[1]) + " a " + std::to_string(o.per_piano[1]) + ", germogli da " + std::to_string(int(p.germogli)) + " a " + std::to_string(int(o.germogli)) + ".");
      else if (pred < .6f * pred0 && float(o.per_piano[1]) > 1.35f * float(p.per_piano[1]) && o.germogli < .75f * p.germogli)
        trovata(0, -1, "In un anno predatori da " + std::to_string(int(pred0)) + " a " + std::to_string(int(pred)) + ", caprioli da " + std::to_string(p.per_piano[1]) + " a " + std::to_string(o.per_piano[1]) + ", germogli da " + std::to_string(int(p.germogli)) + " a " + std::to_string(int(o.germogli)) + ".");
    }
  }
  if (!gia(1) && n > 3 * GIORNI_ANNO && m.giorno % 60 == 0) {      // correlazione con ritardo, tolta la stagionalità con medie di un anno
    auto media = [&](int g, int piano) { float s = 0; for (int k = 0; k < 40; ++k) s += float(st[size_t(std::max(0, g - k))].per_piano[size_t(piano)]); return s / 40; };
    float meglio = 0; int ritardo = 0;
    for (int lag = 20; lag <= 100; lag += 10) {
      double sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0; int q = 0;
      for (int g = n - 1; g > n - 1 - 240 && g - lag > 40; g -= 10) { const double x = media(g - lag, 0), y = media(g, 3); sx += x; sy += y; sxx += x * x; syy += y * y; sxy += x * y; ++q; }
      const double vx = q * sxx - sx * sx, vy = q * syy - sy * sy;
      if (q > 12 && vx > 1 && vy > 1 && sx / q > 60 && sy / q > 12) { const float r = float((q * sxy - sx * sy) / std::sqrt(vx * vy)); if (r > meglio) { meglio = r; ritardo = lag; } }
    }
    if (meglio > .72f) trovata(1, -1, "Le volpi seguono le lepri con circa " + std::to_string(ritardo) + " giorni di ritardo (r = 0," + cent(meglio) + ").");
  }
  for (const auto& s : m.specie) {
    if (s.massimo >= 90 && s.viva > 0 && s.viva <= s.massimo / 9) trovata(2, -1, s.latino + ": da " + std::to_string(s.massimo) + " a " + std::to_string(s.viva) + " individui.");
    if (s.radice && s.viva >= 6 && m.giorno - s.nata >= 20) trovata(4, -1, s.latino + " conta " + std::to_string(s.viva) + " individui dopo " + std::to_string(m.giorno - s.nata) + " giorni.");
  }
  if (!gia(5) && m.giorno >= 2 * GIORNI_ANNO && m.giorno % 30 == 0) for (size_t s = 0; s < m.specie.size(); ++s) if (m.specie[s].viva >= 60) {
    for (int l = 0; l < 24; ++l) { double t = 0; int q = 0; for (const auto& a : m.animali) if (size_t(a.specie) == s) { t += valore(a.g, l); ++q; } const float d = float(t / q) - valore(m.specie[s].prototipo, l); if (std::abs(d) > .11f) { trovata(5, -1, m.specie[s].latino + ": " + NOME_LOCUS[l] + (d > 0 ? " +" : " −") + cent(std::abs(d)) + " punti rispetto al prototipo."); break; } }
  }
  if (!gia(6) && n > 2 * GIORNI_ANNO && m.giorno % 30 == 0) {
    const Campione& p = indietro(2 * GIORNI_ANNO);
    int giovani[NALBERI] = {}, tot = 0; for (int i = 0; i < m.N; ++i) if (m.albero[i] && m.vigore[i] < 130) { ++giovani[m.albero[i]]; ++tot; }
    if (o.alberi > 1.3f * p.alberi && o.alberi > p.alberi + 150 && (giovani[Betulla] + giovani[Pino]) * 2 > tot) trovata(6, -1, "Alberi adulti da " + std::to_string(int(p.alberi)) + " a " + std::to_string(int(o.alberi)) + " in due anni.");
  }
  for (size_t k = 0; k < m.villaggi.size(); ++k) {
    const Villaggio& v = m.villaggi[k];
    if (v.finito >= 0) { if (v.massimo >= 18 && v.finito >= m.giorno - 10) trovata(18, v.cella, v.nome + " arrivò a " + std::to_string(v.massimo) + " abitanti ed è durato " + std::to_string(v.finito - v.nato) + " giorni."); continue; }
    float erba = 0; int q = 0; disco(m, v.cella, 5, [&](int j) { if (terra(m, j) && m.opera[j] < 0) { erba += m.erba[j]; ++q; } }); erba /= float(std::max(1, q));
    const int st_ = stagione(m.giorno);
    if (v.misura < .40f && erba < .13f && v.carestia > 3 && st_ < 2 && v.abitanti >= 8) trovata(7, v.cella, v.nome + ": erba al " + cent(erba) + "% intorno al villaggio, " + std::to_string(v.affamati) + " affamati su " + std::to_string(v.abitanti) + ".");
    if (v.misura > .58f && m.giorno - v.nato > 240 && erba > .30f && v.abitanti >= 12) trovata(8, v.cella, v.nome + ": Misura al " + cent(v.misura) + "%, erba al " + cent(erba) + "% dopo " + std::to_string(m.giorno - v.nato) + " giorni.");
    if (__builtin_popcount(v.noto) >= 8) trovata(9, v.cella, v.nome + " conserva " + std::to_string(__builtin_popcount(v.noto)) + " tecniche.");
    if (v.perse && v.massimo >= 9 && v.abitanti * 10 < v.massimo * 7) trovata(10, v.cella, v.nome + ": da " + std::to_string(v.massimo) + " a " + std::to_string(v.abitanti) + " abitanti, " + std::to_string(__builtin_popcount(v.perse)) + (__builtin_popcount(v.perse) == 1 ? " tecnica dimenticata." : " tecniche dimenticate."));
    if (v.gini > .58f && v.abitanti >= 12 && m.giorno - v.nato > 100) trovata(14, v.cella, v.nome + ": indice di Gini 0," + cent(v.gini) + ".");
    if (v.da >= 0 && v.abitanti >= 8 && m.villaggi[size_t(v.da)].finito < 0 && v.capo && m.villaggi[size_t(v.da)].capo) {
      const Animale *a = trova(m, v.capo), *b = trova(m, m.villaggi[size_t(v.da)].capo);
      if (a && b) {
        if (m.giorno - v.nato > 40 && somiglianza(*a, *b) < .34f) trovata(3, v.cella, v.nome + " e " + m.villaggi[size_t(v.da)].nome + " condividono " + std::to_string(int(std::lround(somiglianza(*a, *b) * NTRATTI))) + " costumi su 6.");
        if (distanza_lingua(*a, *b) > .36f) trovata(11, v.cella, "Per «" + std::string(NOME_SIGNIFICATO[4]) + "» a " + v.nome + " si dice " + parola_detta(a->parola[4]) + ", a " + m.villaggi[size_t(v.da)].nome + " " + parola_detta(b->parola[4]) + ".");
      }
    }
  }
  float coes = 0; int nv = 0; for (const auto& v : m.villaggi) if (v.finito < 0 && v.abitanti >= 6) { coes += v.coesione; ++nv; }
  if (m.giorno > 150 && nv >= 4 && coes / float(nv) > .72f && o.diversita_culturale > .55f) trovata(12, -1, "Costumi in comune: " + cent(coes / float(nv)) + "% dentro i villaggi, " + cent(1 - o.diversita_culturale) + "% fra villaggi diversi.");
  if (m.giorno > 60 && o.omofilia > .20f && o.civili >= 60) trovata(13, -1, "Gli amici condividono " + cent(o.omofilia) + " punti di costumi in più del caso.");
  if (m.giorno > 120 && o.specializzazione > .60f && o.civili >= 60) trovata(16, -1, "Ha un mestiere prevalente il " + cent(o.specializzazione) + "% degli adulti.");
  if (o.patti >= 3) trovata(17, -1, std::to_string(o.patti) + " patti in vigore.");
  if (!gia(15) && n > 60 && m.ceppi) {
    int malati = 0, guariti = 0; for (const auto& a : m.animali) { malati += a.morbo == 1 || a.morbo == 2; guariti += a.morbo == 3; }
    if (!malati && guariti > 60 && guariti < int(m.animali.size()) * 7 / 10) trovata(15, -1, std::to_string(guariti) + " guariti, " + std::to_string(int(m.animali.size()) - guariti) + " mai contagiati.");
  }
  if (!gia(19)) { int dighe = 0, dove = -1; for (int i = 0; i < m.N; ++i) if (m.diga[i] > 90) { ++dighe; dove = i; } if (dighe >= 4) trovata(19, dove, std::to_string(dighe) + " dighe solide sui ruscelli."); }
  // dalla versione 49: terra, erbario, voci
  if (!gia(20)) for (const auto& r : m.resti) if (r.stato == 2 && profondita(m, r) >= .2f) { const int mm = int(profondita(m, r) * 10 + .5f); trovata(20, r.cella, m.specie[size_t(r.specie)].latino + ", morto il giorno " + std::to_string(r.morto) + ", sotto " + std::to_string(mm) + " mm di sedimento."); break; }
  if (!gia(21)) for (const auto& p : m.passaggi) if (p.tipo == Passaggio::Contatto) { bool ponte = false; for (const auto& q : m.passaggi) ponte = ponte || (q.tipo == Passaggio::Ponte && q.giorno <= p.giorno && std::minmax(q.a, q.b) == std::minmax(p.a, p.b)); if (ponte) { trovata(21, p.cella, m.specie[size_t(p.specie)].latino + ": primo nato fra " + nome_terra(m.seme, p.a) + " e " + nome_terra(m.seme, p.b) + ", il giorno " + std::to_string(p.giorno) + "."); break; } }
  if (!gia(22)) for (const auto& r : m.rami) if (r.madre && r.vive >= 25 && m.giorno - r.nato >= 60) { trovata(22, r.cella, std::string(r.nome) + " conta " + std::to_string(r.vive) + " piante; discende da " + m.rami[size_t(r.madre - 1)].nome + "."); break; }
  if (n > 40 && (!gia(23) || !gia(27))) {
    double in = 0, gr = 0, ai = 0; for (int k = 0; k < 30; ++k) { in += st[size_t(n - 1 - k)].intesa; gr += st[size_t(n - 1 - k)].gridi; ai += st[size_t(n - 1 - k)].aiuti; }
    if (gr > 150 && in / 30 > .90) trovata(23, -1, "Nell'ultimo mese " + std::to_string(int(gr)) + " richiami, capiti nel " + cent(float(in / 30)) + "% dei casi.");
    if (ai >= 60) trovata(27, -1, std::to_string(int(ai)) + " soccorsi in trenta giorni fra animali selvatici.");
  }
  if (!gia(24)) for (const auto& a : m.animali) if (a.mentito >= 2 && a.villaggio < 0) {
    int sordi = 0; for (const auto& b : m.animali) sordi += b.id != a.id && fiducia_in(b, a.id) < .24f;
    if (sordi >= 3) { trovata(24, a.cella, "Un " + std::string(a.femmina ? "esemplare femmina" : "esemplare maschio") + " di " + m.specie[size_t(a.specie)].latino + " ha mentito " + std::to_string(a.mentito) + " volte: " + std::to_string(sordi) + " vicini non lo ascoltano più."); break; }
  }
  if (!gia(25) && m.rilievi.size() > 4 && m.rilievi.back()->epoca == 2) {
    const Rilievo* fredda = nullptr; for (const auto& r : m.rilievi) if (r->epoca == 1) fredda = r.get(); const Rilievo& a = *m.rilievi.front();
    if (fredda) for (size_t s = 0; s < m.specie.size(); ++s) if (m.specie[s].viva > 5) {
      auto quadri = [&](const Rilievo& r) { int q = 0; for (const auto x : presenza(r, false, int(s), 10, m.specie)) q += x; return q; }; const int x = quadri(a), y = quadri(*fredda);
      if (x >= 20 && y > 0 && y * 100 < x * 45) { trovata(25, -1, m.specie[s].latino + ": da " + std::to_string(x) + " settori occupati a " + std::to_string(y) + " alla fine del freddo, e vive ancora."); break; }
    }
  }
  if (!gia(26) && !m.colonne.empty()) { const int g = m.geo.ultima; if (g > 0) { int q = 0; for (const auto& c : m.colonne) for (int k = 0; k < c.n; ++k) q += c.s[k].tipo == Roccia::Cenere && c.s[k].dal == g; if (q >= 10) trovata(26, -1, "La cenere del giorno " + std::to_string(g) + " si trova in " + std::to_string(q) + " settori su " + std::to_string(m.NSETTORI) + "."); } }
}

}  // namespace eco
