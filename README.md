# Ecotono

**Un mondo in pixel art dove le specie cambiano e le società imparano.** Ecotono è insieme un gioco, una simulazione e un piccolo laboratorio: prati, boschi e fiumi seguono un ciclo chiuso dei nutrienti, gli animali ereditano il corpo e il carattere dai genitori, i villaggi si passano costumi, parole e tecniche. Puoi osservare, intervenire, oppure copiare il mondo e misurare che cosa cambia.

![Un villaggio nella riserva, in primavera](docs/immagini/campo-primavera.png)

*Versione 48, nativa · C++20 e SDL3 · 960 × 540 pixel · 256 colori · interfaccia italiana · funziona senza rete · GPL-3.0*

È la continuazione di **[Sim-Life-Redux v47](https://github.com/Indr1d-C0ld/Sim-Life-Redux/tree/main)** (HTML e JavaScript), riscritta da zero per girare come programma nativo. La v47 resta completa nel ramo `main`; questa versione vive nel ramo `v48-nativa`. Che cosa è cambiato, e che cosa della versione precedente qui ancora manca, è scritto [più sotto](#rispetto-alla-versione-47).

## Avvio

```bash
git clone --single-branch -b v48-nativa https://github.com/Indr1d-C0ld/Sim-Life-Redux.git
```

```bash
cd Sim-Life-Redux && ./gioca.sh
```

Lo script compila ciò che serve e avvia il gioco. Si può scegliere subito un mondo:

```bash
./gioca.sh --scenario pestilenza --seme 7
```

| Opzione | Effetto |
|---|---|
| `--scenario nome` | parte da uno scenario (`--aiuto` li elenca) |
| `--seme n` | lo stesso seme dà sempre lo stesso mondo |
| `--velocita 1-5` | velocità iniziale |
| `--cartella dir` | dove tenere partite, foto e verbali |
| `--intero`, `--senza-suono` | schermo intero, silenzio |

Servono un compilatore C++20, CMake 3.25, Ninja e SDL3 3.2 o successivo. Se esiste `tools/deps/sysroot` viene usata la SDL3 che contiene, altrimenti quella del sistema. Il gioco è sviluppato e provato su Linux. Non ci sono pacchetti già compilati.

Senza SDL3 si possono comunque compilare il laboratorio a riga di comando, le schermate e le prove:

```bash
cmake -S engine -B engine/build -G Ninja -DECOTONO_FINESTRA=OFF && cmake --build engine/build
```

## Che cosa si vede

| | |
|---|---|
| ![Notte d'estate, le finestre accese](docs/immagini/campo-notte.png) | ![Inverno sulla costa](docs/immagini/campo-inverno.png) |
| Alla prima velocità un giorno dura sette secondi e scende la notte | La neve copre prima le alture; il ghiaccio chiude i laghi, non i fiumi |
| ![Autunno e scheda di un villaggio](docs/immagini/campo-autunno.png) | ![Tre villaggi coltivano attorno a un lago](docs/immagini/campo-estate.png) |
| La scheda di un villaggio: istituzioni, tecniche, vicini | Campi, sentieri consumati dal passaggio, carovane |

Nessuna immagine è disegnata a mano e nessuna è generata da un modello: **tutto è calcolato dal programma**. Il corpo di ogni animale è scolpito dal suo genoma, quindi una lepre con le orecchie lunghe ha davvero quel gene. Il terreno si ridipinge dai campi della simulazione: dove l'erba manca si vede la terra, dove si cammina molto nasce un sentiero.

Con la rotella o con **M** si passa alla carta, che mostra il mondo intero. Undici veli la colorano per tema: umidità, nutrienti, temperatura, pascolo, tracce, territori, costumi, lingue, ricchezza, contagio, parentela.

![Babele: la parola «cibo» nei villaggi dei tre popoli](docs/immagini/carta-lingue.png)

## Nove domande

| Scenario | Domanda |
|---|---|
| **La riserva** | Che cosa tiene insieme una comunità? |
| **Arcipelago** | Quanto conta la distanza? |
| **Due valli** | Una barriera basta a fare due specie? |
| **I beni comuni** | Chi si prende cura del pascolo di tutti? |
| **Babele** | Che cosa accade quando le lingue si incontrano? |
| **La pestilenza** | Quando si spegne un'epidemia? |
| **L'ultimo lupo** | Che cosa fa un predatore a un bosco? |
| **Dopo la cenere** | Chi arriva per primo? |
| **Terra vuota** | Da dove cominceresti tu? |

![Le otto isole dell'arcipelago](docs/immagini/carta-arcipelago.png)

Un esempio di risposta. In «Due valli» le lepri partono dallo stesso ceppo e una cresta le divide. Senza toccare nulla, la distanza genetica media fra le due valli cresce così (bit su 192, la soglia di specie è 31):

| Giorno | 0 | 600 | 1200 | 1800 | 2400 |
|---|---:|---:|---:|---:|---:|
| seme 1, fra le valli | 10,0 | 15,9 | 20,8 | 24,1 | 26,9 |
| seme 1, dentro la valle | 10,2 | 15,4 | 20,6 | 20,9 | 23,9 |
| seme 2, fra le valli | 10,1 | 15,2 | 19,3 | 22,3 | 25,5 |
| seme 2, dentro la valle | 10,4 | 13,8 | 17,9 | 20,4 | 23,6 |

In vent'anni la barriera le allontana, ma non basta ancora a farne due specie: gran parte della distanza è varietà interna. Che cosa succede quando si apre un passo con «Abbassa» è da provare.

## Le pagine

| Tasto | Pagina | Contenuto |
|---|---|---|
| **P** | Popolazioni | dodici grafici, ciascuno con la sua scala, letti da un solo puntatore |
| **E** | Specie | albero della vita, media e dispersione di ventiquattro caratteri, alleli di ogni gene |
| **I** | Editor | scolpisci un genoma, guarda il corpo che ne viene, liberalo |
| **O** | Società | rete dei villaggi, costumi, tecniche, disuguaglianza |
| **L** | Laboratorio | esperimenti a coppie con statistica |
| **C** | Cronaca | gli avvenimenti, filtrati per tipo |
| **K** | Scoperte | venti fenomeni riconosciuti nei dati della tua partita, con prova e fonte |
| **R** | Leggi | ventuno manopole naturali e sociali |
| **Esc** | Mondi | scenari, semi, partite salvate |

| | |
|---|---|
| ![Editor di specie](docs/immagini/editor.png) | ![Specie](docs/immagini/specie.png) |
| ![Società](docs/immagini/societa.png) | ![Scoperte](docs/immagini/scoperte.png) |

Tutto si fa col mouse. **H** apre l'aiuto; l'elenco completo dei comandi è nel [manuale](docs/MANUALE.md). **F5** salva, **F9** ricarica, **F10** cambia la scala dei pixel, **F11** lo schermo intero, **F12** scatta una foto. All'inizio di ogni anno il gioco salva da solo.

Tredici mani modificano il mondo: semina, fiori, acqua, alza, abbassa, pioggia, fuoco, libera, rimuovi, contagio, concime, muro, taglia. Sei calamità lo mettono alla prova: siccità, alluvione, gelo, incendio, eruzione, pestilenza.

## Il laboratorio

![Il laboratorio con un esperimento concluso](docs/immagini/laboratorio.png)

Ogni coppia è fatta di due mondi identici, con lo stesso caso. Uno solo riceve il trattamento. Alla fine si confrontano diciotto esiti:

- la differenza è calcolata **dentro ogni coppia**, sulla media dell'ultimo sesto della prova;
- l'intervallo al 95% viene da un bootstrap sulle coppie;
- il p viene da una permutazione dei segni, corretta con il metodo di Holm per i diciotto confronti;
- gli arrivi di animali dai margini della mappa sono spenti in entrambi i rami, perché nasconderebbero l'effetto.

Con meno di dieci coppie nessun esito può superare la correzione: il gioco lo segnala. I verbali si esportano in Markdown e CSV.

Tre esperimenti già pronti, riproducibili con il programma a riga di comando:

**Senza caccia** (la riserva, 12 mondi diversi, 360 giorni, [verbale](docs/verbali/predazione.md)). La predazione passa dal 100% a zero. È una cascata trofica: senza predatori gli erbivori aumentano, erba e alberi calano.

| Esito | Controllo | Trattamento | Differenza, 95% | p di Holm |
|---|---:|---:|---:|---:|
| Lepri | 364 | 722 | +359 (261 … 452) | 0,009 |
| Caprioli | 255 | 309 | +54 (37 … 72) | 0,015 |
| Erba | 4744 | 4067 | −677 (−887 … −474) | 0,009 |
| Alberi adulti | 1789 | 1733 | −56 (−86 … −30) | 0,029 |

**Un limite al raccolto** (i beni comuni, 14 mondi diversi, 240 giorni, [verbale](docs/verbali/misura.md)). La regola protegge il prato, ma ha un prezzo: nel tempo della prova gli abitanti sono meno.

| Esito | Controllo | Trattamento | Differenza, 95% | p di Holm |
|---|---:|---:|---:|---:|
| Erba | 5813 | 6319 | +506 (381 … 635) | 0,002 |
| Germogli | 218 | 256 | +38 (21 … 55) | 0,022 |
| Abitanti dei villaggi | 664 | 542 | −122 (−154 … −84) | 0,004 |
| Scorte di cibo | 139 | 92 | −47 (−65 … −28) | 0,005 |

**Un tributo imposto** (la riserva dal giorno 90, 12 coppie dello stesso mondo, 240 giorni, [verbale](docs/verbali/tributo.md)). Con il 60% del raccolto al granaio le scorte passano da 23 a 65 (p di Holm 0,025). La disuguaglianza scende da 37 a 31, ma dopo la correzione non si distingue dal caso (0,26).

```bash
engine/build/banco lab riserva 1 0 predazione 100 0 360 12 nuovi
```

## Come funziona, in breve

- **Natura.** 160 × 90 celle, 120 giorni l'anno. Minerali, humus, lettiera ed erba si scambiano la stessa quantità di nutrienti: il bilancio si chiude, e una prova automatica lo controlla in ogni scenario.
- **Genetica.** Trentadue geni in doppia copia su quattro cromosomi, con ricombinazione e mutazione. La distanza fra genomi e la nascita di una specie seguono le regole di SimLife, ricostruite dal codice della versione DOS 1.03: ventiquattro geni da otto bit, soglia di trentuno bit, trentadue specie al massimo.
- **Società.** Sei costumi con cinque varianti, sei parole, sedici tecniche che dipendono l'una dall'altra. Si imita chi è vicino, chi ha fama, la maggioranza. Dal costume nascono tributo, limite al raccolto, ospitalità e onore.
- **Caso.** Ogni evento pesca da un generatore numerato: stesso seme e stesse mosse danno lo stesso mondo, bit per bit.

Il modello completo, con le fonti e i limiti, è in [docs/MODELLO.md](docs/MODELLO.md).

> Ecotono mostra conseguenze possibili di regole semplici. Non prevede il comportamento di animali o società reali. Un effetto trovato nel laboratorio vale per questo modello.

## Rispetto alla versione 47

| | v47 | v48 nativa |
|---|---|---|
| Programma | HTML e JavaScript | C++20 e SDL3 |
| Mondi | 45 file, ciascuno con alcune regole | un solo programma, tutte le regole insieme, nove scenari |
| Esperimenti | campagne a coppie; tre repliche nell'esempio pubblicato | coppie a decine, con intervalli e correzione per confronti multipli |
| Società | clan, insediamenti, scambi | in più costumi, lingue, tecniche cumulative, tributo, beni comuni, prestigio |
| Regole di specie | proprie | quelle ricostruite da SimLife 1.03 |
| Suono | versi degli animali | ambiente, musica e segnali calcolati in tempo reale |

**Non ci sono ancora**, e nella v47 sì: il museo con le gallerie e i diorami, l'istituto dei naturalisti, i fossili e gli strati, la geologia planetaria, l'erbario con la genealogia delle piante, le voci animali con l'inganno. Le partite della v47 non si caricano qui.

## Per chi sviluppa

| Cartella | Contenuto |
|---|---|
| `engine/nucleo` | il mondo e il laboratorio, senza grafica: deterministico |
| `engine/grafica` | tela indicizzata, terreno, creature, edifici, carattere tipografico |
| `engine/app` | il gioco, `banco` (simulazioni a riga di comando), `foto` (schermate senza finestra) |
| `engine/piattaforma` | finestra e suono con SDL3 |
| `engine/test` | le prove, con [doctest](https://github.com/doctest/doctest) |
| `docs` | [manuale](docs/MANUALE.md), [modello](docs/MODELLO.md), immagini, verbali |

```bash
engine/costruisci.sh --prove
```

Le 25 prove controllano fra l'altro: stesso seme stesso mondo, bilancio dei nutrienti, risultati uguali con uno o più fili, salvataggi anche rovinati, leggi di Mendel, geografia di ogni scenario, interfaccia sotto migliaia di comandi a caso, suono senza saturazione. Il codice è stato provato anche con AddressSanitizer, UndefinedBehaviorSanitizer e ThreadSanitizer.

La simulazione, la scultura delle creature e il ridisegno del terreno girano in fili separati da quello che disegna. Le immagini di questa pagina si rifanno con `foto`, per esempio:

```bash
engine/build/foto scheda.png nuovo=riserva:7 giorni=26 villaggio
```

## Origini e licenza

SimLife è un gioco di Maxis del 1992, ideato da Ken Karakotsios. Le regole di specie vengono dallo studio del suo codice DOS. I file originali e i disassemblati **non sono in questo ramo** e nessuna loro parte è nel gioco. Questo progetto non è affiliato a Maxis né a Electronic Arts.

Ecotono è software libero, con licenza [GPL-3.0](LICENSE). `doctest` è di Viktor Kirilov (MIT), SDL3 di Sam Lantinga e altri (zlib).
