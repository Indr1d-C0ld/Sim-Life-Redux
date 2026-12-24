// Scrivere nella console di Windows: il gioco è un programma con finestra e la console di chi lo lancia va agganciata; il testo è in UTF-8.
// Altrove non serve niente.
#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdio>
#include <cstdlib>
inline UINT pagina_di_prima = 0;
inline void prepara_console() {
  const HANDLE u = GetStdHandle(STD_OUTPUT_HANDLE);
  if ((!u || u == INVALID_HANDLE_VALUE) && AttachConsole(ATTACH_PARENT_PROCESS)) { std::freopen("CONOUT$", "w", stdout); std::freopen("CONOUT$", "w", stderr); }
  pagina_di_prima = GetConsoleOutputCP(); if (pagina_di_prima && pagina_di_prima != CP_UTF8 && SetConsoleOutputCP(CP_UTF8)) std::atexit([] { std::fflush(nullptr); SetConsoleOutputCP(pagina_di_prima); });
}
#else
inline void prepara_console() {}
#endif
