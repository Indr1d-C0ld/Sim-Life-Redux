#!/bin/bash
# Compila la versione per Windows (engine/build/windows) e ne lancia le prove con Wine, ognuna in un processo suo: tools/prove-windows.sh [insieme]
# Usa un prefisso di Wine suo, engine/build/wineprefix, e gira senza finestre. Serve llvm-mingw: vedi tools/windows.cmake.
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"; W="$RADICE/engine/build/windows"; export D="$W/esiti"; insieme="${1:-${PARALLELI:-$(nproc)}}"
export WINEPREFIX="$RADICE/engine/build/wineprefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; unset DISPLAY WAYLAND_DISPLAY
cmake -S "$RADICE/engine" -B "$W" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$RADICE/tools/windows.cmake" >/dev/null; cmake --build "$W" -j "$insieme" >/dev/null
rm -rf "$D"; mkdir -p "$D"; export PROVE="$W/prove.exe"
n="$(wine "$PROVE" -c 2>/dev/null | tr -d '\r' | grep -o '[0-9]*$' | tail -1)"; [[ -n "$n" ]] || { echo "prove.exe non parte" >&2; exit 1; }
una() {                                            # la cartella temporanea si imposta dentro Wine: quella dell'ambiente Linux non la vede
  local q="$D/t$1" z; mkdir -p "$q"; cd "$q"; z="Z:${q//\//\\}"
  wine cmd /c "set TMP=$z&&set TEMP=$z&&Z:${PROVE//\//\\} -f=$1 -l=$1" > "$D/$1.txt" 2>&1 && rm "$D/$1.txt" || echo "$1" >> "$D/falliti"
}
export -f una; seq "$n" | xargs -P "$insieme" -I{} bash -c 'una {}'
if [[ -f "$D/falliti" ]]; then cat "$D"/*.txt | tr -d '\r'; echo "prove fallite con Wine: $(wc -l < "$D/falliti") su $n"; exit 1; fi
rm -r "$D"; echo "prove superate con Wine: $n su $n"
