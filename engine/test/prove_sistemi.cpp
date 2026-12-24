// Ciò che deve valere uguale su ogni sistema e su ogni processore: le stesse prove girano su Linux e su Windows.
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>

#include "doctest.h"
#include "eco/laboratorio.hpp"
#include "gra/figure.hpp"

using namespace eco;

TEST_CASE("le funzioni matematiche danno le stesse cifre su ogni sistema e processore") {
  std::uint32_t r = 2463534242u; std::uint64_t h = 1469598103934665603ull; auto caso_ = [&] { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return float(r >> 8) / 16777216.f; };
  auto metti = [&](auto x) { std::uint64_t q = 0; std::memcpy(&q, &x, sizeof x); h = (h ^ q) * 1099511628211ull; };
  for (int k = 0; k < 200000; ++k) {
    const float x = caso_(), y = caso_(); metti(mat::exp(x * 60 - 45)); metti(mat::pow(x * 4, y * 6 - 2)); metti(mat::sin(x * 200 - 100)); metti(mat::cos(y * 200 - 100)); metti(mat::log(x * 1000 + 1e-6f)); metti(mat::log2(y * 1000 + 1e-6f));
    metti(mat::hypot(x * 400 - 200, y * 400 - 200)); metti(mat::tanh(x * 12 - 6)); metti(mat::tanh(y * 1e-4f)); metti(mat::exp(double(x) * 60 - 45)); metti(mat::log(double(y) * 1000 + 1e-6));
  }
  CHECK(h == 0x3bd0738b1757812eull);
  CHECK(mat::exp(0.f) == 1.f); CHECK(mat::pow(2.f, 10.f) == 1024.f); CHECK(mat::hypot(3.f, 4.f) == 5.f); CHECK(mat::log2(8.f) == 3.f); CHECK(mat::exp(-200.f) == 0.f); CHECK(std::isinf(mat::exp(200.f))); CHECK(std::isnan(mat::log(-1.f)));
}

// Se una regola del mondo cambia di proposito, queste impronte vanno rifatte: banco corri <scenario> <seme> <giorni>.
TEST_CASE("lo stesso seme dà lo stesso mondo su ogni sistema e processore") {
  const struct { const char* scenario; std::uint32_t seme; int formato, giorni; std::uint64_t impronta; } P[] = {
    {"deriva", 5, MEDIA, 120, 0x61be3cbea47584dcull}, {"babele", 5, MEDIA, 120, 0x6876a079cfaa1aa7ull}, {"inganno", 5, MEDIA, 120, 0x0d0927c9ae27b80full}, {"riserva", 5, 2, 60, 0x63d3fd139c9f06caull}, {"lupo", 5, 0, 240, 0xebbfe678f0eda5b8ull},
  };
  for (const auto& p : P) { CAPTURE(p.scenario); Mondo m = crea({p.scenario, p.seme, p.formato}); for (int g = 0; g < p.giorni; ++g) avanza(m); CHECK(impronta(m) == p.impronta); }
}

TEST_CASE("si salva più volte sopra lo stesso file, anche con gli accenti nel nome") {
  const auto d = std::filesystem::temp_directory_path() / ("ecotono-sistemi-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())); std::filesystem::create_directories(d);
  const std::string f = (d / "perché no.eco").string(); std::string e; Mondo m = crea({"riserva", 4, 0});
  for (int k = 0; k < 3; ++k) { REQUIRE_MESSAGE(salva(m, f, e), e); Mondo q; REQUIRE_MESSAGE(carica(f, q, e), e); CHECK(impronta(q) == impronta(m)); avanza(m); }
  int quanti = 0; for (const auto& x : std::filesystem::directory_iterator(d)) { (void)x; ++quanti; } CHECK(quanti == 1);      // niente file parziali
  std::filesystem::remove_all(d);
}

TEST_CASE("l'icona del programma ha gli angoli vuoti e una lepre in mezzo, a ogni misura") {
  gra::prepara_colori();
  for (const int n : {16, 24, 32, 48, 64, 256}) {
    CAPTURE(n); const gra::Tela t = gra::emblema(n); REQUIRE(t.w() == n); REQUIRE(t.h() == n); int vuoti = 0, rossi = 0;
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { vuoti += t.leggi(x, y) == gra::VUOTO; rossi += t.leggi(x, y) >= gra::STEMMI[0] && t.leggi(x, y) < gra::STEMMI[0] + gra::STEMMI.n; }
    CHECK(t.leggi(0, 0) == gra::VUOTO); CHECK(t.leggi(n - 1, n - 1) == gra::VUOTO); CHECK(t.leggi(n / 2, n / 2) != gra::VUOTO); CHECK(vuoti < n * n / 12); CHECK(rossi > n * n / 100);
  }
}
