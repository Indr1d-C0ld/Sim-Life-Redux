// Le icone delle medaglie: 48 x 48, un soggetto per ciascuna. La forma della cornice dice la categoria, il metallo il grado.
#pragma once
#include "gra/tela.hpp"

namespace gra {
constexpr int LATO_MEDAGLIA = 48;
Figura medaglia(int id);
Px spento(Px c);                                 // lo stesso colore in grigio, per le medaglie non ancora prese
}  // namespace gra
