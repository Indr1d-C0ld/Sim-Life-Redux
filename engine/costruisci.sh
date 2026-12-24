#!/bin/bash
# Configura e compila senza installare nulla nel sistema: SDL3 3.2.10 è in tools/deps/sysroot, come negli altri nostri motori.
#   engine/costruisci.sh            compila
#   engine/costruisci.sh --prove    compila e lancia le prove
#   engine/costruisci.sh --pulito   ricomincia da zero
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"
LIBDIR="$SYSROOT/lib/x86_64-linux-gnu"
BUILD="$RADICE/engine/build"
prove=0
for a in "$@"; do case "$a" in --pulito) rm -rf "$BUILD";; --prove) prove=1;; *) echo "opzione sconosciuta: $a" >&2; exit 2;; esac; done
cmake -S "$RADICE/engine" -B "$BUILD" -G Ninja -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_BUILD_RPATH="$LIBDIR" \
  -DCMAKE_EXE_LINKER_FLAGS="-Wl,--disable-new-dtags" >/dev/null
cmake --build "$BUILD"
if [[ $prove -eq 1 ]]; then
  # le prove sono indipendenti: ciascuna in un processo suo, tante insieme quanti sono i nuclei
  n=$("$BUILD/prove" -c | grep -o '[0-9]*$' | tail -1); esiti=$(mktemp -d); insieme=${PARALLELI:-$(nproc)}
  for ((k = 1; k <= n; ++k)); do
    while (( $(jobs -rp | wc -l) >= insieme )); do wait -n || true; done
    { "$BUILD/prove" -f=$k -l=$k > "$esiti/$k" 2>&1 || echo "$k" >> "$esiti/falliti"; } &
  done
  wait; male=0; [[ -f "$esiti/falliti" ]] && male=$(wc -l < "$esiti/falliti") && rm "$esiti/falliti"
  if [[ $male -gt 0 ]]; then grep -L 'SUCCESS' "$esiti"/* | xargs cat; echo "prove fallite: $male su $n"; rm -r "$esiti"; exit 1; fi
  rm -r "$esiti"; echo "prove superate: $n su $n"
fi
