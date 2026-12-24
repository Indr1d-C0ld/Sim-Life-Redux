// Le mani del giocatore: strumenti, leggi naturali e calamità.
#include "interno.hpp"

namespace eco {

const char* const NOME_MANO[int(Mano::N)] = {"Osserva", "Semina", "Fiori", "Acqua", "Alza", "Abbassa", "Pioggia", "Fuoco", "Libera", "Rimuovi", "Contagio", "Concime", "Muro", "Taglia"};
const char* const NOME_CALAMITA[int(Calamita::N)] = {"Siccità", "Alluvione", "Gelo", "Incendio", "Eruzione", "Pestilenza"};

const std::vector<Legge> LEGGI = {
  {"pioggia", "Precipitazioni", "%", "Quantità e frequenza di pioggia e neve", &Regole::pioggia, 0, 250, 10},
  {"calore", "Temperatura", "°", "Gradi aggiunti a ogni stagione", &Regole::calore, -10, 10, 1},
  {"crescita", "Crescita vegetale", "%", "Velocità di erba, alberi e colture", &Regole::crescita, 0, 250, 10},
  {"mutazione", "Mutazione", "%", "Probabilità per locus a ogni nascita", &Regole::mutazione, 0, 40, 1},
  {"incrocio", "Ricombinazione", "%", "Scambi fra cromosomi nella formazione dei gameti", &Regole::incrocio, 0, 100, 10},
  {"soglia", "Soglia di specie", "bit", "Oltre questa distanza non ci si incrocia. 255: mai", &Regole::soglia, 8, 255, 1},
  {"predazione", "Predazione", "%", "Efficacia della caccia, a zero i predatori vivono d'altro", &Regole::predazione, 0, 200, 10},
  {"morbo", "Contagio", "%", "Trasmissione e comparsa di malattie", &Regole::morbo, 0, 250, 10},
  {"bombi", "Impollinatori", "%", "Dimensione delle colonie di bombi", &Regole::bombi, 0, 250, 10},
  {"imitazione", "Imitazione", "%", "Quanto si copiano costumi e parole", &Regole::imitazione, 0, 250, 10},
  {"conformismo", "Conformismo", "%", "Spinta verso il costume di maggioranza", &Regole::conformismo, 0, 200, 10},
  {"prestigio", "Prestigio", "%", "Quanto si imita chi ha fama", &Regole::prestigio, 0, 200, 10},
  {"invenzione", "Invenzione", "%", "Frequenza delle scoperte tecniche", &Regole::invenzione, 0, 400, 20},
  {"insegnamento", "Insegnamento", "%", "Efficacia di maestri e osservazione", &Regole::insegnamento, 0, 300, 10},
  {"scambi", "Commercio", "%", "Frequenza delle carovane", &Regole::scambi, 0, 300, 10},
  {"conflitti", "Conflitti", "%", "Frequenza delle razzie", &Regole::conflitti, 0, 300, 10},
  {"tributo", "Tributo imposto", "%", "Quota del raccolto al granaio. −1: decide ogni villaggio", &Regole::tributo, -1, 90, 1},
  {"misura", "Limite al raccolto", "%", "Quanto lasciare sul pascolo comune. −1: decide ogni villaggio", &Regole::misura, -1, 100, 1},
  {"ospitalita", "Ospitalità imposta", "%", "Accoglienza di migranti e mercanti. −1: decide ogni villaggio", &Regole::ospitalita, -1, 100, 1},
  {"migranti", "Arrivi dai margini", "%", "Piccoli gruppi entrano quando una specie del luogo sta per sparire", &Regole::migranti, 0, 300, 20},
  {"eredita", "Eredità", "%", "Beni che passano ai figli, il resto va al granaio", &Regole::eredita, 0, 100, 10},
  {"voci", "Richiami", "%", "Quanto spesso gli animali selvatici si chiamano", &Regole::voci, 0, 200, 10},
  {"ontogenesi", "Crescita dal cibo", "%", "A zero si diventa adulti con la sola età", &Regole::ontogenesi, 0, 100, 10},
  {"deriva", "Deriva delle placche", "%", "Moto della crosta: rilievi, fosse e vulcani", &Regole::deriva, 0, 400, 20},
  {"ciclo", "Ciclo del clima", "%", "Fasi miti, glaciali e calde, col mare che scende e sale", &Regole::ciclo, 0, 200, 10},
  {"deposito", "Sedimentazione", "%", "Quanto in fretta gli strati coprono i resti", &Regole::deposito, 0, 300, 10},
  {"erosione", "Erosione", "%", "Quanto spesso uno strato viene portato via", &Regole::erosione, 0, 300, 10},
};

void applica_legge(Mondo& m, const Legge& l, float v) {
  m.regole.*(l.campo) = limita(v, l.min, l.max);
  if (l.campo == &Regole::soglia) for (auto& s : m.specie) s.soglia = int(m.regole.soglia);
}

bool sommerge(Mondo& m, int i, Acqua che) {
  ripulisci_flora(m, i);
  m.tolti += double(m.erba[i]) + m.minerale[i] + m.lettiera[i] + m.humus[i] + m.carogna[i];
  m.erba[i] = m.minerale[i] = m.lettiera[i] = m.humus[i] = m.carogna[i] = m.neve[i] = 0;
  m.arvicole[i] = m.usura[i] = m.muro[i] = 0;
  if (m.opera[i] >= 0) { Edificio& e = m.opere[size_t(m.opera[i])]; if (e.tipo == Opera::Campo && !e.rudere) m.tolti += double(e.crescita) * 3.2f * (.6f + .9f * float(e.resa) / 255); e.crescita = 0; e.rudere = 2; e.villaggio = -1; m.opera[i] = -1; }
  m.acqua[i] = che;
  return true;
}

bool interviene(Mondo& m, Mano mano, int cella, int variante, int raggio) {
  if (cella < 0 || cella >= m.N) return false;
  bool fatto = false;
  Caso c = caso(m, Uso::Evento, std::uint64_t(cella) * 31 + std::uint64_t(mano) + m.cronaca.size() * 977);
  std::vector<int> zona; disco(m, cella, raggio, [&](int j) { zona.push_back(j); });
  switch (mano) {
    case Mano::Osserva: case Mano::N: return false;
    case Mano::Semina: for (const int j : zona) if (terra(m, j) && !m.albero[j] && m.opera[j] < 0 && !m.muro[j] && c.prova(raggio ? .55f : 1)) {
      const float serve = N_ALBERO * 60 / 255;
      const float p = preleva(m, j, serve); m.aggiunti += serve - p;
      if (m.fiore[j].vivo) { m.lettiera[j] += N_FIORE; m.fiore[j] = Fiore{}; }
      m.albero[j] = std::uint8_t(1 + variante % (NALBERI - 1)); m.vigore[j] = 60; m.eta_albero[j] = 0; fatto = true;
    } break;
    case Mano::Fiori: for (const int j : zona) if (terra(m, j) && !m.fiore[j].vivo && !m.albero[j] && m.opera[j] < 0 && c.prova(raggio ? .6f : 1)) {
      Fiore& p = m.fiore[j]; p = Fiore{}; p.vivo = 1; p.eta = 20; p.salute = .8f; m.aggiunti += N_FIORE;
      for (auto& k : p.cromo) k = std::uint8_t((variante % 3) | (c.intero(2) << 3) | (c.intero(4) << 4) | (c.intero(4) << 6));
      fatto = true;
    } break;
    case Mano::Acqua: {                          // lo stagno è una conca vera: resta anche quando il rilievo si ricalcola
      float orlo = 1; disco(m, cella, raggio + 1, [&](int j) { if (terra(m, j)) orlo = std::min(orlo, m.quota[j]); });
      for (const int j : zona) if (terra(m, j)) { sommerge(m, j, Acqua::Lago); m.quota[j] = std::max(m.geo.mare + .002f, std::min(m.quota[j], orlo - .03f)); fatto = true; } break;
    }
    case Mano::Alza: case Mano::Abbassa: for (const int j : zona) {
      const float d = 1 - m.distanza(j, cella) / float(raggio + 1);
      m.quota[j] = limita(m.quota[j] + (mano == Mano::Alza ? .05f : -.05f) * (.3f + d));
      if (mano == Mano::Abbassa) m.muro[j] = 0;
      if (terra(m, j) && m.quota[j] < m.geo.mare) sommerge(m, j, Acqua::Lago);
      else if (!terra(m, j) && m.quota[j] > .26f && mano == Mano::Alza) { m.acqua[j] = Acqua::Terra; m.umido[j] = .8f; m.minerale[j] += .3f; m.aggiunti += .3; }
      fatto = true;
    } break;
    case Mano::Pioggia: for (const int j : zona) if (terra(m, j)) { m.umido[j] = limita(m.umido[j] + .35f); m.fuoco[j] = m.fuoco[j] ? 1 : 0; fatto = true; } break;
    case Mano::Fuoco: if (terra(m, cella) && !m.fuoco[cella] && !m.cenere[cella]) { m.fuoco[cella] = 3; annota(m, Fatto::Fuoco, cella, "Un fuoco viene acceso."); fatto = true; } break;
    case Mano::Libera: if (variante >= 0 && variante < int(m.specie.size())) for (int k = 0; k < 1 + raggio * 3; ++k) {
      const int j = zona[size_t(c.intero(int(zona.size())))];
      Genoma g = m.specie[size_t(variante)].prototipo;
      for (auto& filo : g.a) for (int l = 0; l < NLOCI; ++l) filo[l] = std::uint8_t(limita(float(filo[l]) + c.normale() * 15, 0, 255));
      if (Animale* a = nuovo_animale(m, variante, j, &g, nullptr)) { a->eta = std::int16_t(a->t.maturita * (1 + c.uno())); a->energia = capienza(a->t) * .8f; a->femmina = std::uint8_t(k & 1); fatto = true; }
    }
    if (fatto) { sgombera(m); annota(m, Fatto::Intervento, cella, "Liberati esemplari di " + m.specie[size_t(variante)].latino + "."); }
    break;
    case Mano::Rimuovi: for (auto& a : m.animali) if (m.scacchi(a.cella, cella) <= raggio) { m.tolti += double(a.riserva) + a.beni; a.riserva = a.beni = 0; if (a.villaggio >= 0) lascia_villaggio(m, a); a.vivo = 0; fatto = true; } sgombera(m); break;
    case Mano::Contagio: { if (!m.ceppi) m.ceppi = 1; for (auto& a : m.animali) if (m.scacchi(a.cella, cella) <= std::max(1, raggio) && a.morbo != 2) { contagia(m, a, m.ceppi); fatto = true; } if (fatto) annota(m, Fatto::Morbo, cella, "Il ceppo " + std::to_string(m.ceppi) + " viene introdotto."); } break;
    case Mano::Concime: for (const int j : zona) if (terra(m, j)) { m.minerale[j] += .4f; m.aggiunti += .4; fatto = true; } break;
    case Mano::Muro: for (const int j : zona) if (terra(m, j) && m.opera[j] < 0) { if (variante % 2 == 0 && !m.muro[j]) { ripulisci_flora(m, j); m.lettiera[j] += m.erba[j]; m.erba[j] = 0; m.muro[j] = 1; fatto = true; } else if (variante % 2 && m.muro[j]) { m.muro[j] = 0; fatto = true; } } break;
    case Mano::Taglia: for (const int j : zona) if (m.albero[j] || m.fiore[j].vivo) { ripulisci_flora(m, j); fatto = true; } break;
  }
  if (fatto && (mano == Mano::Acqua || mano == Mano::Alza || mano == Mano::Abbassa)) {
    const Campo<Acqua> prima = m.acqua;
    deriva_acque(m);
    for (int i = 0; i < m.N; ++i) if (prima[i] == Acqua::Terra && !terra(m, i)) { const Acqua nuova = m.acqua[i]; m.acqua[i] = Acqua::Terra; sommerge(m, i, nuova); }
  }
  return fatto;
}

void calamita(Mondo& m, Calamita q, int cella) {
  Caso c = caso(m, Uso::Evento, 555 + std::uint64_t(q) + m.cronaca.size() * 31);
  if (cella < 0) { do cella = c.intero(m.N); while (!terra(m, cella)); }
  switch (q) {
    case Calamita::Siccita: m.clima.cielo = 0; m.clima.resta = 45; m.clima.anomalia += 5; annota(m, Fatto::Clima, -1, "Comincia una lunga siccità."); break;
    case Calamita::Gelo: m.clima.anomalia -= 16; m.clima.temperatura -= 9; m.clima.cielo = 4; m.clima.resta = 5; annota(m, Fatto::Clima, -1, "Un'ondata di gelo scende sulla regione."); break;
    case Calamita::Alluvione: {
      m.clima.cielo = 3; m.clima.resta = 4;
      std::vector<std::uint8_t> sotto(size_t(m.N), 0);
      for (int i = 0; i < m.N; ++i) if (terra(m, i) && m.dacqua[i] <= 2 && m.quota[i] < .5f && m.valle[i] >= 0) {
        sotto[size_t(i)] = 1; m.umido[i] = 1; m.fuoco[i] = 0;
        const float limo = m.erba[i] * .6f; m.erba[i] -= limo; m.lettiera[i] += limo; m.minerale[i] += .05f; m.aggiunti += .05f;
        if (m.opera[i] >= 0) { Edificio& e = m.opere[size_t(m.opera[i])]; e.integro -= .45f; }
      }
      for (auto& a : m.animali) if (sotto[size_t(a.cella)] && c.prova(.22f)) muore(m, a, 4);
      sgombera(m); annota(m, Fatto::Clima, -1, "I fiumi escono dagli argini. Le valli si coprono di limo."); break;
    }
    case Calamita::Incendio: { for (int k = 0; k < 5; ++k) { const int x = m.x(cella) + c.intero(7) - 3, y = m.y(cella) + c.intero(7) - 3; if (m.dentro(x, y) && terra(m, x + y * m.L)) m.fuoco[x + y * m.L] = 3; } annota(m, Fatto::Fuoco, cella, "Un incendio divampa."); break; }
    case Calamita::Eruzione: {
      for (int i = 0; i < m.N; ++i) {
        const float d = m.distanza(i, cella);
        if (d > 22) continue;
        m.quota[i] = limita(m.quota[i] + .30f * std::exp(-d * d / 26) - (d < 1.6f ? .16f : 0), 0, .97f);
        if (!terra(m, i)) continue;
        if (d < 7 + 2 * c.uno()) { m.fuoco[i] = 3; }
        const int cen = int(limita(1 - d / 22) * 70 * (.6f + .6f * c.uno()));
        m.cenere[i] = std::uint8_t(std::max<int>(m.cenere[i], cen));
        m.minerale[i] += .35f * (1 - d / 22); m.aggiunti += .35f * (1 - d / 22);
      }
      for (auto& a : m.animali) if (const float d = m.distanza(a.cella, cella); d < 6 || (d < 14 && c.prova(.3f))) muore(m, a, 4);
      for (auto& e : m.opere) if (m.distanza(e.cella, cella) < 8) e.integro = -.1f;
      sgombera(m); m.clima.anomalia -= 4; cade_cenere(m, cella, 22); ++m.geo.eruzioni; m.geo.ultima = m.giorno;
      annota(m, Fatto::Mondo, cella, "Una bocca si apre nella terra: eruzione."); break;
    }
    case Calamita::Pestilenza: {
      ++m.ceppi;
      // comincia dove si vive più fitti
      std::vector<int> folla(size_t(m.N), 0); for (const auto& a : m.animali) disco(m, a.cella, 2, [&](int j) { ++folla[size_t(j)]; });
      const int dove = int(std::max_element(folla.begin(), folla.end()) - folla.begin()); int presi = 0;
      for (auto& a : m.animali) if (m.scacchi(a.cella, dove) <= 2 && presi < 7) { contagia(m, a, m.ceppi); ++presi; }
      annota(m, Fatto::Morbo, dove, "Compare un morbo nuovo, il ceppo " + std::to_string(m.ceppi) + "."); break;
    }
    case Calamita::N: break;
  }
}

}  // namespace eco
