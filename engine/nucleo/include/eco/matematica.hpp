// Le funzioni matematiche del mondo. Sono quelle di glibc 2.41, portate nel progetto (terzi/matematica): quelle di sistema cambiano l'ultima cifra
// da un sistema all'altro, e anche da un processore all'altro, e in un mondo che si ripete una cifra basta a cambiare la storia.
// Nel nucleo si usano solo queste. Vanno bene quelle di std che lo standard IEEE fissa: sqrt, floor, round, abs, fmod.
#pragma once
extern "C" {
float eco_expf(float); float eco_powf(float, float); float eco_sinf(float); float eco_cosf(float); float eco_logf(float); float eco_log2f(float); float eco_hypotf(float, float); float eco_tanhf(float);
double eco_exp(double); double eco_log(double);
}
namespace eco::mat {
inline float exp(float x) { return eco_expf(x); }
inline double exp(double x) { return eco_exp(x); }
inline float log(float x) { return eco_logf(x); }
inline double log(double x) { return eco_log(x); }
inline float log2(float x) { return eco_log2f(x); }
inline float pow(float x, float y) { return eco_powf(x, y); }
inline float quadrato(float x) { return x * x; }
inline float sin(float x) { return eco_sinf(x); }
inline float cos(float x) { return eco_cosf(x); }
inline float tanh(float x) { return eco_tanhf(x); }
inline float hypot(float x, float y) { return eco_hypotf(x, y); }
}  // namespace eco::mat
