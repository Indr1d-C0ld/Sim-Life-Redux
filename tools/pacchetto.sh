#!/bin/bash
# Pacchetto Linux pronto da avviare: engine/build/ecotono-<versione>-linux-x86_64.tar.gz e SHA256SUMS.txt.
# Compila in una cartella sua, senza percorsi locali nell'eseguibile, e porta con sé SDL3 e sndio (presi da tools/deps/sysroot).
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"; LIB="$SYSROOT/lib/x86_64-linux-gnu"
B="$RADICE/engine/build/pacchetto"
V="$(sed -n 's/^project(ecotono VERSION \([0-9.]*\).*/\1/p' "$RADICE/engine/CMakeLists.txt")"
NOME="ecotono-$V-linux-x86_64"; D="$B/$NOME"
cmake -S "$RADICE/engine" -B "$B/cmake" -G Ninja -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_BUILD_RPATH=ON \
  -DCMAKE_CXX_FLAGS="-ffile-prefix-map=$RADICE=." \
  -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc -Wl,--disable-new-dtags -Wl,-rpath,'\$ORIGIN/lib' -Wl,-rpath-link,$LIB" >/dev/null
cmake --build "$B/cmake" --target ecotono banco -j "${FILI:-8}"
rm -rf "$D"; mkdir -p "$D/lib" "$D/licenze"
for p in ecotono banco; do strip -o "$D/$p" "$B/cmake/$p"; chmod 755 "$D/$p"; done
for l in libSDL3.so.0 libsndio.so.7; do cp -L "$LIB/$l" "$D/lib/$l"; chmod 644 "$D/lib/$l"; done
cp "$SYSROOT/share/doc/libsdl3-0/copyright" "$D/licenze/SDL3.txt"; cp "$SYSROOT/share/doc/libsndio7.0/copyright" "$D/licenze/sndio.txt"
cp "$RADICE/LICENSE" "$RADICE/README.md" "$D/"; cp -r "$RADICE/docs" "$D/docs"
if command grep -rlaF "$RADICE" "$D" || command grep -rlaF "$HOME" "$D"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi
cd "$B"
tar --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$(git -C "$RADICE" log -1 --format=%ct)" -cf - "$NOME" | gzip -9n > "$RADICE/engine/build/$NOME.tar.gz"
cd "$RADICE/engine/build" && sha256sum "$NOME.tar.gz" | tee SHA256SUMS.txt
