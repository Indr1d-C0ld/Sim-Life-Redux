#!/usr/bin/env bash
# Taratura: più semi in parallelo, una riga ogni N giorni, solo le colonne delle popolazioni e della società.
# Uso: tara.sh <scenario> <giorni> <passo> <semi...>
cd "$(dirname "$0")/../engine" && ./costruisci.sh 2>&1 | grep -E 'error|Error'
sc=$1; g=$2; p=$3; shift 3; T=$(mktemp -d)
for s in "$@"; do build/banco corri "$sc" "$s" "$g" "$p" > "$T/$s" & done; wait
for s in "$@"; do echo "== seme $s"; grep -v scoperta "$T/$s" | awk '/giorni\/s/{print;next}{print substr($0,1,6) substr($0,20,6) substr($0,37,30) substr($0,67)}' | cut -c1-185; done; rm -r "$T"
