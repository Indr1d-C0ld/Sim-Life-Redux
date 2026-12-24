// Conti, primati, medaglie. Tutto è ricavato dalle misure del giorno e dal confronto con il giorno prima.
#include "eco/registro.hpp"

#include <cmath>
#include <cstdio>
#include <ctime>
#include <sstream>
#include <utility>

namespace eco {
const Voce_ CONTI[int(Conto::N)] = {{"giorni", "Giorni osservati"}, {"nati", "Animali nati"}, {"morti", "Animali morti"}, {"predati", "Uccisi da predatori"}, {"fame", "Morti di fame"}, {"malati", "Morti di malattia"}, {"vecchiaia", "Morti di vecchiaia"},
  {"specie", "Specie nate"}, {"estinte", "Specie estinte"}, {"liberate", "Specie tue liberate"}, {"rami", "Rami di fiori nati"}, {"eruzioni", "Eruzioni"}, {"passaggi", "Ponti, distacchi, traversate"}, {"freddo", "Giorni di mezza terra innevata"},
  {"gridi", "Richiami"}, {"falsi", "Richiami falsi"}, {"aiuti", "Soccorsi"}, {"villaggi", "Villaggi fondati"}, {"rovine", "Villaggi finiti"}, {"tecniche", "Tecniche scoperte"}, {"dimenticate", "Tecniche dimenticate"}, {"liti", "Liti fra villaggi"},
  {"esperimenti", "Esperimenti conclusi"}, {"coppie", "Coppie di mondi confrontate"}, {"effetti", "Effetti oltre la correzione"}, {"campagne", "Campagne concluse"}, {"monografie", "Scritti entrati in biblioteca"}, {"vetrine", "Vetrine esaminate"}, {"passi", "Passi nel museo"},
  {"foto", "Foto scattate"}, {"interventi", "Interventi sul mondo"}, {"calamita", "Calamità mandate"}, {"partite", "Mondi cominciati"}, {"programmi", "Interventi programmati avviati"}};
const Voce_ PRIMATI[int(Primato::N)] = {{"animali", "Animali insieme"}, {"generazione", "Generazione più lontana"}, {"fiori", "Fiori insieme"}, {"bombi", "Bombi insieme"}, {"alberi", "Alberi adulti"}, {"fossili", "Fossili conservati"},
  {"tecniche", "Tecniche note insieme"}, {"opere", "Opere in piedi"}, {"patti", "Patti in vigore"}, {"villaggio", "Il villaggio più grande"}, {"eta", "Il mondo più vecchio, in giorni"}, {"genotipi", "Genotipi di fiori"}, {"intesa", "Intesa fra le voci, %"}};
const Voce_ INSIEMI[int(Insieme::N)] = {{"scenari", "Scenari visitati"}, {"ipotesi", "Ipotesi provate"}, {"scoperte", "Scoperte diverse"}, {"veli", "Veli usati"}, {"calamita_diverse", "Calamità diverse"}, {"pagine", "Pagine aperte"}, {"misure", "Misure del mondo"}};
const char* const CATEGORIE[NCATEGORIE] = {"Vita", "Eredità", "Flora", "Terra", "Voci", "Società", "Scienza", "Sguardo", "Imprese"};
const char* const GRADI[4] = {"bronzo", "argento", "oro", "platino"};

#define C_(x) Fonte::Conto, int(Conto::x)
#define P_(x) Fonte::Primato, int(Primato::x)
#define I_(x) Fonte::Insieme, int(Insieme::x)
// Le soglie vengono da sei anni di ogni scenario: il bronzo arriva presto, il platino chiede molti mondi o un mondo fuori dal comune.
const Serie SERIE[NSERIE] = {
  {0, "Prole", "", "Vedi nascere # animali.", C_(Nati), {100, 5000, 50000, 250000}, {"Primo nato", "Nidiata", "Generazione nuova", "Il mondo rinasce"}},
  {0, "Moltitudine", "", "Fai vivere # animali insieme.", P_(Animali), {1000, 2500, 4000, 5000}, {"Compagnia", "Branco", "Folla", "Arca piena"}},
  {0, "Caccia", "", "Assisti a # catture.", C_(Predati), {50, 1000, 10000, 50000}, {"Agguato", "Zanna", "Capobranco", "La bilancia"}},
  {0, "Vite lunghe", "", "# animali muoiono di vecchiaia.", C_(Vecchiaia), {100, 2000, 15000, 75000}, {"Muso bianco", "Nonni", "Clessidra", "La quercia"}},
  {1, "Rami della vita", "Vedi nascere una specie.", "Vedi nascere # specie.", C_(SpecieNate), {1, 4, 10, 25}, {"Oltre la soglia", "Famiglia", "Albero della vita", "Il taccuino"}},
  {1, "Discendenza", "", "Raggiungi la generazione #.", P_(Generazione), {5, 12, 30, 80}, {"Di madre in figlia", "Catena", "Lignaggio", "Doppia elica"}},
  {1, "Dal tavolo", "Crea una specie nell'editor.", "Crea # specie nell'editor.", C_(Liberate), {1, 5, 15, 40}, {"Bozza", "Scalpello", "Serraglio", "Demiurgo"}},
  {2, "Prato", "", "Conta # fiori vivi insieme.", P_(Fiori), {800, 1400, 3000, 4500}, {"Mazzetto", "Campanule", "Viole", "Ghirlanda"}},
  {2, "Erbario", "", "Vedi nascere # rami di fiori.", C_(Rami), {25, 200, 1000, 5000}, {"Foglio bianco", "Pressa", "Erbario", "Il sistema"}},
  {2, "Bombi", "", "Conta # bombi vivi insieme.", P_(Bombi), {100, 300, 600, 950}, {"Ronzio", "Sciame", "Vasetto di miele", "Arnia madre"}},
  {2, "Bosco", "", "Conta # alberi adulti insieme.", P_(Alberi), {1500, 2500, 3500, 4500}, {"Ghianda", "Betulla", "Pino", "Foresta"}},
  {3, "Ossa", "", "Conserva # fossili nello stesso mondo.", P_(Fossili), {25, 150, 300, 400}, {"Un osso", "Ammonite", "Cranio", "Scheletro intero"}},
  {3, "Vulcani", "Assisti a un'eruzione.", "Assisti a # eruzioni.", C_(Eruzioni), {1, 10, 50, 200}, {"Fumo", "Lava", "Lapilli", "Cuore caldo"}},
  {3, "Terre", "Registra un ponte, un distacco o una traversata.", "Registra # fra ponti, distacchi e traversate.", C_(Passaggi), {1, 10, 40, 120}, {"Ponte", "Orme", "Zolle", "Una terra sola"}},
  {3, "Inverni", "", "Passa # giorni con mezza terra sotto la neve.", C_(Freddo), {30, 300, 1500, 6000}, {"Brina", "Ghiaccioli", "Ghiacciaio", "Il grande inverno"}},
  {4, "Richiami", "", "Ascolta # richiami.", C_(Gridi), {1000, 25000, 150000, 1000000}, {"Un trillo", "Dizionario", "Coro", "Il corno"}},
  {4, "Inganni", "", "Cogli # richiami falsi.", C_(Falsi), {20, 500, 3000, 15000}, {"Al lupo!", "Maschera", "Naso lungo", "Nessuno ascolta"}},
  {4, "Soccorsi", "", "Assisti a # soccorsi.", C_(Aiuti), {100, 2500, 15000, 75000}, {"Una zampa", "Pane diviso", "Cuore", "Mutuo soccorso"}},
  {5, "Fondatori", "", "Vedi nascere # villaggi.", C_(Villaggi), {10, 150, 800, 3000}, {"Un tetto", "Contrada", "Crocevia", "Città alta"}},
  {5, "Ingegno", "", "Raggiungi # tecniche note insieme.", P_(Tecniche), {5, 9, 12, 14}, {"Scintilla", "Ruota", "Mulino", "Scrittura"}},
  {5, "Cantieri", "", "Conta # opere in piedi.", P_(Opere), {100, 250, 350, 420}, {"Mattone", "Martello", "Gru", "Menhir"}},
  {5, "Alleanze", "", "Conta # patti in vigore insieme.", P_(Patti), {5, 15, 30, 40}, {"Nodo", "Due anelli", "Carovana", "Colomba"}},
  {6, "Esperimenti", "Concludi un esperimento a coppie.", "Concludi # esperimenti a coppie.", C_(Esperimenti), {1, 10, 40, 120}, {"Ampolla", "Gemelli", "Microscopio", "La legge"}},
  {6, "Campagne", "Prova un'ipotesi dell'Istituto.", "Prova # ipotesi diverse dell'Istituto.", I_(Ipotesi), {1, 3, 6, 10}, {"Una domanda", "Matita rossa", "Referto", "Cigno nero"}},
  {6, "Scoperte", "", "Registra # scoperte diverse.", I_(Scoperte), {5, 12, 20, 28}, {"Candela", "Lente", "Cannocchiale", "Enciclopedia"}},
  {7, "Tempo", "", "Osserva # giorni.", C_(Giorni), {120, 1200, 6000, 24000}, {"Calendario", "Meridiana", "Pendolo", "Sole e luna"}},
  {7, "Viaggi", "", "Visita # scenari diversi.", I_(Scenari), {2, 5, 9, 14}, {"Due mondi", "Bussola", "Mappamondo", "Carta nautica"}},
  {7, "Museo", "", "Esamina # vetrine da vicino.", C_(Vetrine), {5, 25, 75, 200}, {"Biglietto", "Stivali", "Chiave", "Direzione"}},
  {7, "Interventi", "", "Intervieni # volte sul mondo.", C_(Interventi), {50, 500, 2500, 10000}, {"Innaffiatoio", "Vanga", "Temporale", "Mano del cielo"}},
  {6, "Agenda", "Fai partire un intervento programmato.", "Fai partire # interventi programmati.", C_(Programmi), {1, 20, 100, 500}, {"Promemoria", "Sveglia", "Almanacco", "Orologio delle sfere"}}};      // in fondo: i numeri delle serie già scritte nei registri non cambiano
#undef C_
#undef P_
#undef I_
const Impresa IMPRESE[NIMPRESE] = {{"Da zero", "In «Terra vuota» fai vivere cento animali."}, {"Nessuno perduto", "Arriva all'ottavo anno senza perdere una sola delle specie fondatrici, che devono essere almeno cinque."},
  {"Parti uguali", "Trova un villaggio di almeno quaranta abitanti dove i beni sono divisi quasi alla pari: indice di Gini sotto 0,05."}, {"Un anno di pace", "Centoventi giorni di fila senza una lite, con almeno dieci villaggi."},
  {"Smentita", "Una campagna dell'Istituto dà torto alla previsione. Vale quanto una conferma."}, {"Conferma", "Una campagna dell'Istituto dà ragione alla previsione."}, {"Nome proprio", "Battezza un ramo dell'erbario."}, {"A margine", "Scrivi una nota in biblioteca."},
  {"Nottambulo", "Resta a guardare la notte, alla prima velocità."}, {"Compagno di strada", "Osserva lo stesso animale per cento giorni."}, {"Primo scatto", "Scatta una foto."}, {"Undici veli", "Guarda il mondo attraverso tutti i veli."},
  {"Sei piaghe", "Metti alla prova il mondo con tutte e sei le calamità."}, {"Dalle ceneri", "Una specie ridotta a dieci individui torna ad averne duecento."}, {"Quattro climi", "Attraversa nello stesso mondo tutte le fasi del ciclo del clima."}, {"Ogni stanza", "Apri tutte le pagine del gioco."}};

int categoria_medaglia(int id) { return id < NSERIE * 4 ? SERIE[id / 4].categoria : NCATEGORIE - 1; }
std::string nome_medaglia(int id) { return id < NSERIE * 4 ? SERIE[id / 4].grado[id % 4] : IMPRESE[id - NSERIE * 4].nome; }
static std::string migliaia(double x) { std::string s = std::to_string(static_cast<long long>(x)); for (int k = int(s.size()) - 3; k > 0; k -= 3) s.insert(size_t(k), "."); return s; }
std::string testo_medaglia(int id) {
  if (id >= NSERIE * 4) return IMPRESE[id - NSERIE * 4].testo;
  const Serie& s = SERIE[id / 4]; const double v = s.soglia[id % 4]; if (v == 1 && *s.una) return s.una; std::string t = s.molte; t.replace(t.find('#'), 1, migliaia(v)); return t;
}
std::string oggi_() { const std::time_t t = std::time(nullptr); std::tm x{};
#ifdef _WIN32
  localtime_s(&x, &t);
#else
  localtime_r(&t, &x);
#endif
  char b[16]; std::strftime(b, sizeof b, "%d/%m/%Y", &x); return b; }

void Registro::primato(Primato p, double v, const Mondo& m) { Record& r = primati[size_t(p)]; if (v > r.v) { r.v = v; r.dove = {m.titolo, m.seme, m.giorno}; mutato = true; } }
double Registro::valore(int k) const { const Serie& s = SERIE[k]; return s.fonte == Fonte::Conto ? conti[size_t(s.quale)] : s.fonte == Fonte::Primato ? primati[size_t(s.quale)].v : quanti(Insieme(s.quale)); }
int Registro::prese() const { int n = 0; for (const auto& p : medaglie) n += p.ha; return n; }
bool Registro::prendi(int id, const Mondo& m) { Presa& p = medaglie[size_t(id)]; if (p.ha) return false; p.ha = true; p.dove = {m.titolo, m.seme, m.giorno}; p.quando = oggi_(); appena_.push_back(id); mutato = true; return true; }
bool Registro::compi(int impresa, const Mondo& m) { return prendi(NSERIE * 4 + impresa, m); }
std::vector<int> Registro::premia(const Mondo& m) {
  for (int k = 0; k < NSERIE; ++k) { const double v = valore(k); for (int q = 0; q < 4; ++q) if (v >= SERIE[k].soglia[q]) prendi(k * 4 + q, m); }
  if (quanti(Insieme::Veli) >= 11) compi(UndiciVeli, m); if (quanti(Insieme::Calamita) >= 6) compi(SeiPiaghe, m);
  return std::exchange(appena_, {});
}
void Registro::comincia(const Mondo& m, bool nuovo) {
  da_ = {}; da_.nuovo = nuovo; da_.specie = m.specie.size(); da_.rami = m.rami.size(); da_.villaggi = m.villaggi.size(); da_.passaggi = m.passaggi.size(); da_.scritti = m.biblioteca.size(); da_.eruzioni = m.geo.eruzioni; da_.avvii = m.agenda.avvii; da_.giorno = m.giorno; da_.fatti = m.cronaca.size();
  for (const auto& v : m.villaggi) da_.rovine += v.finito >= 0;
  for (const auto& s : m.scoperte) segna(Insieme::Scoperte, s.id);
}
void Registro::giorno(const Mondo& m) {
  if (m.giorno <= da_.giorno) { comincia(m); return; }
  const Campione& c = m.oggi; const int passati = m.giorno - da_.giorno; da_.giorno = m.giorno; somma(Conto::Giorni, passati); { Visita& v = mondi[m.titolo]; if (std::exchange(da_.nuovo, false)) { ++v.volte; somma(Conto::Partite); } v.giorni += passati; v.massimo = std::max(v.massimo, m.giorno); }
  for (size_t k = 0; k < SCENARI.size(); ++k) if (m.scenario == SCENARI[k].chiave) segna(Insieme::Scenari, int(k));
  somma(Conto::Nati, c.nati); somma(Conto::Morti, c.morti); somma(Conto::Predati, c.predati); somma(Conto::Fame, c.fame); somma(Conto::Malati, c.malati); somma(Conto::Vecchiaia, c.vecchiaia); somma(Conto::Gridi, c.gridi); somma(Conto::Falsi, c.falsi); somma(Conto::Aiuti, c.aiuti); somma(Conto::Liti, c.liti);
  const auto cresce = [&](Conto q, size_t& prima, size_t ora) { if (ora > prima) somma(q, double(ora - prima)); prima = ora; };
  cresce(Conto::SpecieNate, da_.specie, m.specie.size()); cresce(Conto::Rami, da_.rami, m.rami.size()); cresce(Conto::Villaggi, da_.villaggi, m.villaggi.size()); cresce(Conto::Passaggi, da_.passaggi, m.passaggi.size()); cresce(Conto::Monografie, da_.scritti, m.biblioteca.size());
  if (m.geo.eruzioni > da_.eruzioni) somma(Conto::Eruzioni, m.geo.eruzioni - da_.eruzioni); da_.eruzioni = m.geo.eruzioni;
  if (m.agenda.avvii > da_.avvii) somma(Conto::Programmi, m.agenda.avvii - da_.avvii); da_.avvii = m.agenda.avvii; segna(Insieme::Misure, formato_di(m));
  int fini = 0, grande = 0; for (const auto& v : m.villaggi) if (v.finito >= 0) ++fini; else { grande = std::max(grande, int(v.abitanti)); if (v.abitanti >= 40 && v.gini < .05f && m.giorno - v.nato > 60) compi(PartiUguali, m); } if (fini > da_.rovine) somma(Conto::Rovine, fini - da_.rovine); da_.rovine = fini;
  segui_cronaca(m, da_.fatti); for (; da_.fatti < m.cronaca.size(); ++da_.fatti) switch (m.cronaca[da_.fatti].tipo) { case Fatto::Estinzione: somma(Conto::Estinte); break; case Fatto::Tecnica: somma(Conto::Tecniche); break; case Fatto::Perdita: somma(Conto::Dimenticate); break; default: break; }
  if (c.ghiaccio >= .5f) somma(Conto::Freddo, passati);
  primato(Primato::Animali, c.animali, m); primato(Primato::Fiori, std::floor(double(c.fiori)), m); primato(Primato::Bombi, std::floor(double(c.bombi)), m); primato(Primato::Alberi, std::floor(double(c.alberi)), m); primato(Primato::Fossili, c.fossili, m); primato(Primato::Tecniche, c.tecniche, m);
  primato(Primato::Opere, c.opere, m); primato(Primato::Patti, c.patti, m); primato(Primato::Villaggio, grande, m); primato(Primato::Eta, m.giorno, m); primato(Primato::Genotipi, c.genotipi, m); if (m.giorno >= 30 && c.animali > 50) primato(Primato::Intesa, std::floor(double(c.intesa) * 100 + .5), m);
  if (m.giorno % 5 == 0) { int g = 0; for (const auto& a : m.animali) g = std::max(g, int(a.gen)); primato(Primato::Generazione, g, m); }
  for (const auto& s : m.scoperte) segna(Insieme::Scoperte, s.id);
  // le imprese che si leggono nel mondo
  if (m.scenario == "vuota" && c.animali >= 100) compi(DaZero, m);
  da_.pace = c.liti || c.villaggi < 10 ? 0 : da_.pace + passati; if (da_.pace >= GIORNI_ANNO) compi(AnnoDiPace, m);
  if (m.regole.ciclo > 0) { da_.epoche |= 1 << epoca(m); if (da_.epoche == 15) compi(QuattroClimi, m); }
  if (m.giorno >= GIORNI_ANNO * 7) { int fondatrici = 0, vive = 0; for (const auto& s : m.specie) if (s.nata <= 0) { ++fondatrici; vive += s.viva > 0; } if (fondatrici >= 5 && vive == fondatrici) compi(NessunoPerduto, m); }
  da_.minimo.resize(m.specie.size(), 1 << 20); for (size_t k = 0; k < m.specie.size(); ++k) { const auto& s = m.specie[k]; if (s.massimo >= 40 && s.viva > 0) da_.minimo[k] = std::min(da_.minimo[k], int(s.viva)); if (da_.minimo[k] <= 10 && s.viva >= 200) compi(DalleCeneri, m); }
}

// ---------------------------------------------------------------- il file
static std::string dove(const Registro::Dove& d) { return std::to_string(d.seme) + " " + std::to_string(d.giorno) + " " + (d.mondo.empty() ? "-" : d.mondo); }
std::string Registro::testo() const {
  std::ostringstream o; o.precision(15); o << "ecotono-registro 1\n";
  for (size_t k = 0; k < conti.size(); ++k) if (conti[k] > 0) o << "conto " << CONTI[k].chiave << " " << conti[k] << "\n";
  for (size_t k = 0; k < primati.size(); ++k) if (primati[k].v > 0) o << "primato " << PRIMATI[k].chiave << " " << primati[k].v << " " << dove(primati[k].dove) << "\n";
  for (size_t k = 0; k < insiemi.size(); ++k) if (insiemi[k]) o << "insieme " << INSIEMI[k].chiave << " " << insiemi[k] << "\n";
  for (const auto& [n, v] : mondi) o << "mondo " << v.volte << " " << v.giorni << " " << v.massimo << " " << n << "\n";
  for (size_t k = 0; k < medaglie.size(); ++k) if (medaglie[k].ha) o << "medaglia " << (int(k) < NSERIE * 4 ? "s" + std::to_string(k / 4) + "." + std::to_string(k % 4) : "i" + std::to_string(int(k) - NSERIE * 4)) << " " << (medaglie[k].quando.empty() ? "-" : medaglie[k].quando) << " " << dove(medaglie[k].dove) << "\n";
  return o.str();
}
bool Registro::leggi(const std::string& s) {
  std::istringstream f(s); std::string riga; if (!std::getline(f, riga) || riga.rfind("ecotono-registro ", 0) != 0) return false;
  const auto buono = [](double v) { return std::isfinite(v) && v >= 0 && v < 1e15; };
  while (std::getline(f, riga)) {
    std::istringstream r(riga); std::string tipo, k; double v = 0; r >> tipo;
    const auto posto = [&](Dove& d) { if (!(r >> d.seme >> d.giorno)) return; r >> std::ws; std::getline(r, d.mondo); if (d.mondo.size() > 60) d.mondo.resize(60); if (d.mondo == "-") d.mondo.clear(); };
    if (tipo == "conto" && r >> k >> v && buono(v)) { for (size_t i = 0; i < conti.size(); ++i) if (k == CONTI[i].chiave) conti[i] = v; }
    else if (tipo == "primato" && r >> k >> v && buono(v)) { for (size_t i = 0; i < primati.size(); ++i) if (k == PRIMATI[i].chiave) { primati[i].v = v; posto(primati[i].dove); } }
    else if (tipo == "insieme" && r >> k >> v && buono(v) && v < 4294967296.0) { for (size_t i = 0; i < insiemi.size(); ++i) if (k == INSIEMI[i].chiave) insiemi[i] = std::uint32_t(v); }
    else if (tipo == "mondo") { Visita q; if (r >> q.volte >> q.giorni >> q.massimo) { r >> std::ws; std::string n; std::getline(r, n); if (!n.empty() && n.size() <= 60 && mondi.size() < 200) mondi[n] = q; } }
    else if (tipo == "medaglia" && r >> k) { int a = -1, b = 0, id = -1; if (std::sscanf(k.c_str(), "s%d.%d", &a, &b) == 2 && a >= 0 && a < NSERIE && b >= 0 && b < 4) id = a * 4 + b; else if (std::sscanf(k.c_str(), "i%d", &a) == 1 && a >= 0 && a < NIMPRESE) id = NSERIE * 4 + a; if (id >= 0) { Presa& p = medaglie[size_t(id)]; p.ha = true; r >> p.quando; if (p.quando == "-" || p.quando.size() > 10) p.quando.clear(); posto(p.dove); } }
  }
  mutato = false; return true;
}
std::string Registro::csv() const {
  std::ostringstream o; o.precision(15); o << "tipo;voce;valore;mondo;seme;giorno\n";
  for (size_t k = 0; k < conti.size(); ++k) o << "conto;" << CONTI[k].nome << ";" << conti[k] << ";;;\n";
  for (size_t k = 0; k < primati.size(); ++k) o << "primato;" << PRIMATI[k].nome << ";" << primati[k].v << ";" << primati[k].dove.mondo << ";" << primati[k].dove.seme << ";" << primati[k].dove.giorno << "\n";
  for (size_t k = 0; k < insiemi.size(); ++k) o << "insieme;" << INSIEMI[k].nome << ";" << quanti(Insieme(k)) << ";;;\n";
  for (const auto& [n, v] : mondi) o << "mondo;" << n << ";" << v.giorni << ";;;" << v.massimo << "\n";
  for (int k = 0; k < NMEDAGLIE; ++k) if (medaglie[size_t(k)].ha) o << "medaglia;" << nome_medaglia(k) << ";1;" << medaglie[size_t(k)].dove.mondo << ";" << medaglie[size_t(k)].dove.seme << ";" << medaglie[size_t(k)].dove.giorno << "\n";
  return o.str();
}
}  // namespace eco
