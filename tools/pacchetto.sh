#!/bin/bash
# I pacchetti pronti, in engine/build: tools/pacchetto.sh [linux] [debian] [windows]   (senza argomenti li fa tutti)
#   ecotono-<versione>-linux-x86_64.tar.gz     si estrae e si avvia; porta con sé SDL3 e sndio (da tools/deps/sysroot)
#   ecotono_<versione>_amd64.deb               per Debian 13 e derivate; SDL3 è quella del sistema
#   ecotono-<versione>-windows-x86_64.zip      compilato da qui con llvm-mingw (tools/windows.cmake); porta con sé SDL3.dll
#   SHA256SUMS.txt                             le impronte dei pacchetti di questa versione
# Ognuno si compila in una cartella sua e non contiene percorsi locali. Le date vengono dal commit: stesso commit, stessi file.
set -euo pipefail
umask 022
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"; LIB="$SYSROOT/lib/x86_64-linux-gnu"
USCITA="$RADICE/engine/build"; B="$USCITA/pacchetto"
V="$(sed -n 's/^project(ecotono VERSION \([0-9.]*\).*/\1/p' "$RADICE/engine/CMakeLists.txt")"
SOURCE_DATE_EPOCH="$(git -C "$RADICE" log -1 --format=%ct)"; export SOURCE_DATE_EPOCH
DATA="$(date -u -d "@$SOURCE_DATE_EPOCH" +%F)"
PREFISSO="-ffile-prefix-map=$RADICE=."
LGPL="$RADICE/engine/terzi/matematica/COPYING.LIB"

pulito() { if command grep -rlaF "$RADICE" "$1" || command grep -rlaF "$HOME" "$1"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi; }
riempi() { sed -e "s/@VERSIONE@/$V/g" -e "s/@DATA@/$DATA/g" "$1"; }
documenti() { mkdir -p "$1"; cp -r "$RADICE/docs" "$1/docs"; cp "$RADICE/README.md" "$1/"; find "$1" -type d -exec chmod 755 {} +; find "$1/docs" "$1/README.md" -type f -exec chmod 644 {} +; }

linux() {
  local nome="ecotono-$V-linux-x86_64"; local d="$B/$nome"
  cmake -S "$RADICE/engine" -B "$B/cmake" -G Ninja -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_BUILD_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO" -DCMAKE_C_FLAGS="$PREFISSO" \
    -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc -Wl,--disable-new-dtags -Wl,-rpath,'\$ORIGIN/lib' -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake" --target ecotono banco -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/lib" "$d/licenze"
  for p in ecotono banco; do strip -o "$d/$p" "$B/cmake/$p"; chmod 755 "$d/$p"; done
  for l in libSDL3.so.0 libsndio.so.7; do cp -L "$LIB/$l" "$d/lib/$l"; chmod 644 "$d/lib/$l"; done
  install -m644 "$SYSROOT/share/doc/libsdl3-0/copyright" "$d/licenze/SDL3.txt"; install -m644 "$SYSROOT/share/doc/libsndio7.0/copyright" "$d/licenze/sndio.txt"
  install -m644 "$LGPL" "$d/licenze/glibc-matematica-LGPL-2.1.txt"; install -m644 "$RADICE/LICENSE" "$d/"; documenti "$d"; pulito "$d"
  tar -C "$B" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$SOURCE_DATE_EPOCH" -cf - "$nome" | gzip -9n > "$USCITA/$nome.tar.gz"
}

debian() {
  local d="$B/debian/radice" f="$RADICE/engine/piattaforma" doc
  cmake -S "$RADICE/engine" -B "$B/cmake-debian" -G Ninja -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO -fstack-protector-strong -fcf-protection" -DCMAKE_C_FLAGS="$PREFISSO -fstack-protector-strong -fcf-protection" \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_EXE_LINKER_FLAGS="-pie -Wl,-z,relro,-z,now -Wl,--as-needed -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake-debian" --target ecotono banco -j "${FILI:-8}" >/dev/null
  rm -rf "$B/debian"; mkdir -p "$d/DEBIAN" "$d/usr/games" "$B/debian/debian"; doc="$d/usr/share/doc/ecotono"
  strip --remove-section=.comment --remove-section=.note -o "$d/usr/games/ecotono" "$B/cmake-debian/ecotono"; strip --remove-section=.comment --remove-section=.note -o "$d/usr/games/ecotono-banco" "$B/cmake-debian/banco"; chmod 755 "$d"/usr/games/*
  install -Dm644 "$f/debian/it.melchior.ecotono.desktop" "$d/usr/share/applications/it.melchior.ecotono.desktop"
  mkdir -p "$d/usr/share/metainfo" "$d/usr/share/man/man6"; riempi "$f/debian/it.melchior.ecotono.metainfo.xml" > "$d/usr/share/metainfo/it.melchior.ecotono.metainfo.xml"
  for n in 16 24 32 48 64 128 256; do install -Dm644 "$f/emblema/ecotono-$n.png" "$d/usr/share/icons/hicolor/${n}x$n/apps/it.melchior.ecotono.png"; done
  for p in ecotono ecotono-banco; do riempi "$f/debian/$p.6" | gzip -9n > "$d/usr/share/man/man6/$p.6.gz"; done
  documenti "$doc"
  printf 'ecotono (%s) stable; urgency=medium\n\n  * https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/tag/v%s\n\n -- Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>  %s\n' "$V" "$V" "$(LC_ALL=C date -u -R -d "@$SOURCE_DATE_EPOCH")" | gzip -9n > "$doc/changelog.gz"
  cat > "$doc/copyright" <<'C'
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: Ecotono
Source: https://github.com/Indr1d-C0ld/Sim-Life-Redux

Files: *
Copyright: 2026 Indr1d-C0ld
License: GPL-3
 On Debian systems, the full text is in /usr/share/common-licenses/GPL-3.

Files: engine/terzi/matematica/*
Copyright: 1993-2025 Free Software Foundation, Inc.
 2017-2024 Arm Limited
License: LGPL-2.1+
 On Debian systems, the full text is in /usr/share/common-licenses/LGPL-2.1.

Files: engine/terzi/matematica/flt-32/s_tanhf.c
Copyright: 2022-2024 Alexei Sibidanov
License: Expat
 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:
 .
 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.
 .
 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
C
  chmod 644 "$doc/copyright" "$doc/changelog.gz"
  # le dipendenze di sistema le calcola dpkg-shlibdeps; SDL3 si dichiara a mano, perché qui sta nella cartella delle dipendenze e non nel sistema
  printf 'Source: ecotono\n\nPackage: ecotono\nArchitecture: amd64\n' > "$B/debian/debian/control"
  local dip; dip="$(cd "$B/debian" && dpkg-shlibdeps -O --ignore-missing-info -l"$LIB" radice/usr/games/ecotono radice/usr/games/ecotono-banco 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
  [[ "$dip" == *libc6* && "$dip" == *libstdc++6* ]] || { echo "dipendenze non trovate: $dip" >&2; exit 1; }
  [[ "$dip" == *libsdl3-0* ]] || dip="$dip, libsdl3-0 (>= 3.2.0)"
  cat > "$d/DEBIAN/control" <<C
Package: ecotono
Version: $V
Architecture: amd64
Maintainer: Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>
Installed-Size: $(du -sk --apparent-size "$d/usr" | cut -f1)
Depends: $dip
Section: games
Priority: optional
Homepage: https://github.com/Indr1d-C0ld/Sim-Life-Redux
Description: sandbox di vita artificiale in pixel art
 Ecosistemi, genetica, evoluzione e villaggi di lepri con lingue e costumi
 propri, da osservare, regolare e mettere alla prova. Quattordici scenari,
 mappe in quattro misure, interventi programmati, un museo, un erbario e un
 laboratorio con esperimenti a coppie.
 .
 Il gioco è in italiano e non usa la rete.
C
  (cd "$d" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums); find "$d" -type d -exec chmod 755 {} +; chmod 644 "$d"/DEBIAN/*; pulito "$d"
  dpkg-deb --root-owner-group -Zxz --build "$d" "$USCITA/ecotono_${V}_amd64.deb" >/dev/null
}

windows() {
  local nome="ecotono-$V-windows-x86_64"; local d="$B/$nome" m="${LLVM_MINGW:-$RADICE/tools/deps/windows/llvm-mingw}" s="${SDL3_MINGW:-$RADICE/tools/deps/windows/sdl3}"
  local vero; vero="$(readlink -f "$m")"
  cmake -S "$RADICE/engine" -B "$B/cmake-windows" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$RADICE/tools/windows.cmake" -DCMAKE_CXX_FLAGS="$PREFISSO -ffile-prefix-map=$vero=llvm-mingw" -DCMAKE_C_FLAGS="$PREFISSO" >/dev/null
  cmake --build "$B/cmake-windows" --target ecotono banco -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/licenze"
  for p in ecotono banco; do "$m/bin/x86_64-w64-mingw32-strip" -o "$d/$p.exe" "$B/cmake-windows/$p.exe"; done
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/SDL3.dll" "$s/bin/SDL3.dll"
  local estranee; estranee="$(for f in "$d"/*.exe "$d"/*.dll; do "$m/bin/llvm-objdump" -p "$f" | sed -n 's/.*DLL Name: //p'; done | sort -uf | command grep -viE '^(SDL3|KERNEL32|USER32|GDI32|SHELL32|ADVAPI32|OLE32|OLEAUT32|IMM32|SETUPAPI|VERSION|WINMM|msvcrt)\.dll$|^api-ms-win-crt-' || true)"
  [[ -z "$estranee" ]] || { echo "DLL che non sono di Windows: $estranee" >&2; exit 1; }
  documenti "$d"; cp "$LGPL" "$d/licenze/glibc-matematica-LGPL-2.1.txt"; cp "$RADICE/LICENSE" "$d/LICENSE.txt"; cp "$s/LICENSE.txt" "$d/licenze/SDL3.txt"
  cp "$m/LICENSE.TXT" "$d/licenze/LLVM-libcxx.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$d/licenze/mingw-w64.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt" "$d/licenze/winpthreads.txt"
  riempi "$RADICE/engine/piattaforma/windows/LEGGIMI.txt" | sed 's/$/\r/' | { printf '\xef\xbb\xbf'; cat; } > "$d/LEGGIMI.txt"; pulito "$d"
  if command grep -rlaF "$vero" "$d"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi
  python3 - "$B" "$nome" "$USCITA/$nome.zip" <<'P'
import os, pathlib, sys, time, zipfile
base, nome, uscita = sys.argv[1:]; quando = time.gmtime(int(os.environ["SOURCE_DATE_EPOCH"]))[:6]
with zipfile.ZipFile(uscita, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for f in sorted(p for p in pathlib.Path(base, nome).rglob("*") if p.is_file()):
        i = zipfile.ZipInfo(f.relative_to(base).as_posix(), quando); i.compress_type = zipfile.ZIP_DEFLATED; i.create_system = 3; i.external_attr = 0o100644 << 16
        z.writestr(i, f.read_bytes())
P
}

[[ $# -gt 0 ]] || set -- linux debian windows
for a in "$@"; do case "$a" in linux|debian|windows) "$a";; *) echo "pacchetto sconosciuto: $a" >&2; exit 2;; esac; done
cd "$USCITA"; shopt -s nullglob; sha256sum "ecotono-$V-"*.tar.gz "ecotono_${V}_"*.deb "ecotono-$V-"*.zip | tee SHA256SUMS.txt
