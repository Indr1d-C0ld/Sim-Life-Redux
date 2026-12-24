#!/bin/bash
# Rifà le schermate della documentazione con «foto», senza aprire finestre. Ogni immagine ha qui la sua ricetta: stesso seme, stesso giorno.
#   tools/immagini.sh                    tutte
#   tools/immagini.sh agenda museo-mondi solo queste
#   PARALLELI=4 DOVE=/tmp/prova tools/immagini.sh      quante insieme, e in quale cartella
set -uo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"; FOTO="${FOTO:-$RADICE/engine/build/foto}"; DOVE="${DOVE:-$RADICE/docs/immagini}"; PARALLELI="${PARALLELI:-8}"
[[ -x "$FOTO" ]] || { echo "manca $FOTO: prima engine/costruisci.sh" >&2; exit 1; }
mkdir -p "$DOVE"; MONDI="$(mktemp -d)"; trap 'rm -r "$MONDI"' EXIT; REG="$RADICE/tools/registro-esempio.txt"; VOLUTE=("$@"); male="$MONDI/male"; : > "$male"
voluta() { [[ ${#VOLUTE[@]} -eq 0 ]] && return 0; local v; for v in "${VOLUTE[@]}"; do [[ "$v" == "$1" ]] && return 0; done; return 1; }
in_fila() { while (( $(jobs -rp | wc -l) >= PARALLELI )); do wait -n; done; }
f() { local n=$1; shift; voluta "$n" || return 0; in_fila; { nice "$FOTO" "$DOVE/$n.png" "$@" > "$MONDI/$n.txt" 2>&1 || { echo "$n: $(head -1 "$MONDI/$n.txt")" >> "$male"; }; } & }
# un mondo già vissuto: si salva una volta e lo aprono in tanti
serve() { local m=$1; shift; local n; for n in "$@"; do voluta "$n" && return 0; done; return 1; }
mondo() { local m=$1 da=$2 giorni=$3; shift 3; serve "$m" "$@" || return 0; mkdir -p "$MONDI/$m"; in_fila; nice "$FOTO" "$MONDI/$m.png" cartella="$MONDI/$m/" nuovo="$da" giorni="$giorni" tasto=1105 > /dev/null 2>&1 & }
v() { local n=$1 m=$2; shift 2; f "$n" cartella="$MONDI/$m/" tasto=1109 tasto=32 passi=1 "$@"; }

mondo riserva riserva:1 840 atlante museo-zoologia museo-fossili campagna anatomia crescita mondi
mondo climi climi:1 1100 strati museo-mondi istituto areali leggi
mondo ponte ponte:1 720 placche atlante
mondo giardino giardino:1 500 erbario museo-erbario
mondo inganno inganno:1 300 voci
wait

f campo-primavera nuovo=riserva:7 giorni=26 villaggio=0
f campo-notte nuovo=babele:2 giorni=44 villaggio=0 velocita=1 passi=362
f campo-inverno nuovo=riserva:4 giorni=228 villaggio=0
f campo-autunno nuovo=riserva:4 giorni=318 villaggio
f campo-estate nuovo=comuni:2 giorni=410 villaggio=0
f carta-lingue nuovo=babele:2 giorni=320 carta=1 velo=8:1
f carta-arcipelago nuovo=arcipelago:1 giorni=62 carta=1
f editor nuovo=riserva:3 giorni=30 tasto=i premi=Capriolo
f societa nuovo=babele:2 giorni=700 tasto=o
f popolazioni nuovo=riserva:7 giorni=840 tasto=p muovi=420,300
f specie nuovo=arcipelago:1 giorni=1500 tasto=e
f scoperte nuovo=riserva:2 giorni=400 tasto=k
f laboratorio nuovo=comuni:1 giorni=1 tasto=l "premi=Avvia l'esperimento" attendi
f individuo nuovo=riserva:7 giorni=26 animale=0 premi=Corpo
f aiuto nuovo=riserva:2 tasto=h
f medaglie nuovo=riserva:2 registro="$REG" giorni=1 tasto=k premi=Medaglie
f medaglie-flora nuovo=riserva:2 registro="$REG" giorni=1 tasto=k premi=Medaglie premi=Flora
f registro nuovo=riserva:2 registro="$REG" giorni=1 tasto=k premi=Registro
f avviso nuovo=riserva:7 medaglie=1 giorni=26 villaggio=0 velocita=1 passi=75

v atlante ponte tasto=z premi=Rilievi
v strati climi tasto=z "premi=Strati e fossili"
v placche ponte tasto=z "premi=Placche, mare e passaggi"
v erbario giardino tasto=b
v voci inganno tasto=j
v museo-zoologia riserva tasto=u
v museo-erbario giardino tasto=u "premi=II. Erbario"
v museo-fossili riserva tasto=u "premi=III. Fossili"
v museo-mondi climi tasto=u "premi=IV. Mondi perduti"
v istituto climi tasto=q
v campagna riserva tasto=q premi=Campagne "premi=Avvia la campagna" attendi passi=2
v anatomia riserva tasto=y "premi=Anatomia comparata"
v crescita riserva tasto=y premi=Crescita
v areali climi tasto=y muovi=300,8 passi=1
v leggi climi tasto=r
v mondi riserva tasto=27

PROTOCOLLI=(tasto=1102 premi=Protocolli "premi=protocollo Taglio a rotazione" "premi=Aggiungi all'agenda" premi=Protocolli "premi=protocollo Riserva di caccia" "premi=Aggiungi all'agenda" premi=Protocolli "premi=protocollo Estate rovente" "premi=Aggiungi all'agenda" premi=Protocolli "premi=protocollo La fine del Dono" "premi=Aggiungi all'agenda")
f agenda nuovo=riserva:7 giorni=20 "${PROTOCOLLI[@]}" giorni=60 "premi=programma 3" premi=Calendario
f agenda-traccia nuovo=riserva:7 giorni=20 "${PROTOCOLLI[@]}" giorni=100 "premi=programma 1" "premi=Prima e dopo"
f agenda-protocolli nuovo=riserva:7 giorni=20 tasto=1102 premi=Protocolli "premi=protocollo Quarantena"
f agenda-mappa nuovo=riserva:7 giorni=20 "${PROTOCOLLI[@]}" giorni=30 "premi=programma 3" "premi=Mostra sul mondo" carta=1
f agenda-laboratorio nuovo=riserva:7 giorni=20 "${PROTOCOLLI[@]}" giorni=3 "premi=programma 1" "premi=Metti alla prova" "premi=Avvia l'esperimento" attendi
f misure misure arcipelago:1 riserva:2
wait

# file più piccoli senza toccare un pixel
python3 -I - "$DOVE" "${VOLUTE[@]:-tutte}" <<'P' || echo "senza Pillow le immagini restano com'erano scritte" >&2
import glob, os, sys
from PIL import Image
dove, volute = sys.argv[1], sys.argv[2:]
for f in glob.glob(dove + "/*.png"):
    if volute == ["tutte"] or os.path.basename(f)[:-4] in volute: Image.open(f).save(f, optimize=True)
P
if [[ -s "$male" ]]; then echo "non riuscite:"; cat "$male"; exit 1; fi
echo "fatte in $DOVE"
