// Ciò che si espone: strati di roccia, lastre fossili, tavole botaniche, diorami, e la sala che li contiene.
#pragma once
#include "gra/figure.hpp"

namespace gra {
const std::array<Px, 256>& chiarore();           // un gradino più chiaro nella stessa rampa
// Una fascia di roccia con la sua grana; il bordo inferiore è ondulato e copre lo strato di sotto.
void strato(Tela& t, Rett r, eco::Roccia q, int seme, bool onda = true);
// Una lastra spaccata con le ossa ancora nella matrice. Dove l'osso manca resta l'impronta.
Figura lastra(const Aspetto& a, int w, int h, float intero, std::uint32_t seme, eco::Roccia q);

enum class Parte : std::uint8_t { Pianta, Corolla, Foglia, Bocciolo };
Figura botanica(const std::uint8_t cromo[2], int genere, std::uint32_t seme, int w, int h, Parte p = Parte::Pianta);
void foglio(Tela& t, Rett r, int seme);          // carta d'erbario

int diorama(Tela& t, Rett r, eco::Manto m, int giorno, std::uint32_t seme);      // dipinge un ambiente; torna la riga su cui appoggiare le figure

constexpr int VETRINE = 5, PASSO_VETRINA = 188, Y_PAVIMENTO = 392;               // cinque per campata
Rett vetro(int k);                               // l'interno della vetrina k della campata
void sala(Tela& t, int stanza, int giorno);      // pareti, cornici, colonne, basi delle vetrine, pavimento
void cristallo(Tela& t, Rett r, bool vicino);    // ombra e riflessi sul vetro, sopra il contenuto
void lente(Tela& t, int x, int y, int raggio, int ingrandimento);
}  // namespace gra
