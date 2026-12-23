#!/bin/bash
# Compila se serve e avvia Ecotono. Gli argomenti passano al gioco: ./gioca.sh --scenario pestilenza --seme 7
set -euo pipefail
QUI="$(cd "$(dirname "$0")" && pwd)"
"$QUI/engine/costruisci.sh" >/dev/null
exec "$QUI/engine/build/ecotono" "$@"
