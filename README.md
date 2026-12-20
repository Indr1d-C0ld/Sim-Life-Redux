# Sim-Life-Redux

**Ecotono** è un simulatore di vita artificiale in italiano. Disegna una riserva, osserva come cambiano le popolazioni e metti alla prova le tue ipotesi su copie dello stesso mondo. Il museo conserva le tracce di quello che è accaduto durante la partita.

[**Scarica il gioco offline**](https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/download/v47.0.0/Gallerie.html) · [**Tutti i 45 scenari**](https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/download/v47.0.0/Sim-Life-Redux-v47.0.0.zip) · [Manuale completo](MANUALE.md) · [Licenza GPLv3](LICENSE)

![Un settore della riserva con boschi, corsi d'acqua, animali e minimappa dell'atlante](docs/images/Atlante.png)

*Versione 47 · Pixel art a tavolozza indicizzata di 256 colori · Interfaccia italiana · Funzionamento offline*

## Inizia da qui

1. Scarica [Gallerie.html](https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/download/v47.0.0/Gallerie.html) e aprilo in un browser moderno. Se il browser mostra il sorgente, salva il file con estensione `.html` prima di aprirlo. Il gioco è già interamente nel file.
2. Premi **+30 giorni** nel museo. La riserva si popolerà di osservazioni, monografie e, se le condizioni lo consentono, fossili.
3. Entra in **Mondi perduti**. Scegli un settore e confronta i due rilevamenti. Usa **Localizza oggi** per ritrovarlo sulla mappa.
4. Nell'**Istituto di storia naturale** scegli un ramo animale e uno vegetale. Leggi il protocollo, quindi premi **Avvia su copie**. Il verbale apparirà in biblioteca.
5. Salva la partita in JSON per conservare il mondo e il suo archivio. Per condividere una singola osservazione puoi esportare tavole PNG, serie CSV e relazioni Markdown.

Per giocare bastano il browser e il file HTML. La simulazione gira sul dispositivo. Mappe estese, campagne lunghe e genealogie numerose richiedono più memoria. Per iniziare su un computer meno potente, scegli una riserva di **160 × 100 celle**.

## Dalla singola creatura al pianeta

| Scala | Che cosa puoi fare | Che cosa osservare |
|---|---|---|
| Individuo | Modificare anatomia, fisiologia e dieta | Sviluppo degli organi, età, morfologia, memoria e comportamento |
| Popolazione | Separare gruppi e ripristinare il contatto | Differenze genetiche, incroci, fertilità e comparsa di rami |
| Comunità | Variare risorse, predazione e impollinazione | Diete effettive, dispersione dei semi, cooperazione e competizione |
| Società | Seguire clan, insediamenti, coltivazioni e scambi | Trasmissione culturale, specializzazione, interruzione delle rotte e riuso delle rovine |
| Paesaggio | Generare continenti, coste o arcipelaghi | Rilievi, ghiaccio, eruzioni, ponti terrestri e cambiamenti degli areali |
| Tempo profondo | Confrontare carte e strati sedimentari | Resti sepolti, fossilizzazione, erosione e trasformazioni locali |

### Evoluzione animale e botanica

L'editor permette di intervenire sul piano corporeo e sulle relazioni alimentari. Le schede seguono gli esemplari lungo la crescita. Il catalogo riunisce i rami osservati e mantiene consultabili anche quelli scomparsi. I nomi assegnati dal giocatore accompagnano le nuove scoperte.

![Atlante delle mutazioni con due esemplari a confronto e variazioni morfologiche](docs/images/Genoma.png)

L'erbario affianca alla tavola adulta lo stadio osservato. Per le erbacee si può risalire alla madre e al donatore di polline. Le legnose trasmettono il genoma materno e i loro semi possono viaggiare con gli uccelli. L'albero vegetale raggruppa combinazioni ricorrenti di portamento e foglia. Questo criterio può riunire forme convergenti.

![Tavola botanica, discendenza materna e caratteri ereditari di un esemplare](docs/images/Erbario.png)

### Biogeografia e relazioni ecologiche

L'enciclopedia confronta le celle occupate in due date e può misurare la sovrapposizione fra rami a scale diverse. Le frecce collegano gli eventi registrati, tra cui catture riuscite, pasti, visite ai fiori e germinazioni. Una cella occupata in entrambi i rilievi potrebbe essere rimasta vuota nei giorni intermedi.

![Enciclopedia con areale storico, interazioni osservate e confronto anatomico](docs/images/Enciclopedia.png)

La carta geologica registra il terreno. Nel tempo, una barriera può comparire o scomparire e modificare le possibilità di contatto fra popolazioni isolate.

![Due carte dell'atlante planetario e profilo altimetrico della riserva](docs/images/Pianeta.png)

## L'istituto di storia naturale

Cinque studiosi immaginari osservano lo stesso mondo. Livia Valli segue gli animali, Nadir Serra le piante, Iris Costa la diversità genetica, Elio Mori gli areali e Alba Riva la conservazione dei fossili. Le loro proposte derivano da regole esplicite e dai censimenti locali. Il naturalista funziona senza un servizio esterno.

![Collegio dei naturalisti, configurazione della campagna e biblioteca delle scoperte](docs/images/Istituto.png)

Una campagna può coinvolgere tutto il collegio, una coppia di discipline o un singolo specialista. Ogni prova riparte da copie dello stato iniziale e cambia un fattore globale. Il registro conserva le serie giornaliere, le previsioni e gli esiti, comprese le parità e le risposte opposte alle attese.

### Un esperimento da ripetere

Seleziona **montagne**, seme **6**, **Due laghi**, dimensioni **160 × 100**. Rigenera la riserva, avanza di 18 giorni e scegli i rami R1 e V2. Avvia il programma **Tutto l'istituto** per 18 giorni con una coppia. Nella campagna *Prati e predatori* si ottengono queste differenze finali, calcolate sottraendo il controllo al trattamento.

| Intervento | Animali R1 | Piante V2 | Genotipi V2 | Aree R1 | Fossili del mondo |
|---|---:|---:|---:|---:|---:|
| Caccia dal 26% allo 0% | +94 | 0 | 0 | +1 | −6 |
| Obiettivo bombi da 24 a 0 | 0 | 0 | 0 | 0 | 0 |
| Mutazione per seme dal 12% al 35% | 0 | 0 | +27 | 0 | 0 |
| Precipitazioni dal 100% al 35% | +4 | 0 | 0 | −9 | −1 |
| Deposizione sospesa | 0 | 0 | 0 | 0 | −16 |

Il caso più interessante per la genetica è la terza riga. Al giorno 36 entrambe le popolazioni vegetali contano 1.641 piante. Nel controllo si distinguono 213 genotipi, nel trattamento 240. La quarta riga mostra un altro fenomeno. Gli animali sono più numerosi, ma occupano meno quadrati di 5 × 5 celle.

[Verbale originale](docs/examples/Verbale46.md) · [Scheda della scoperta](docs/examples/Scoperta46.md) · [Serie giornaliere](docs/results/Campagna46.csv) · [Script di verifica](experiments/istituto.cjs)

## Un museo costruito dalla partita

![Sala dell'erbario con vetrine botaniche e visitatore in pixel art](docs/images/SalaErbario47.png)

| Sala | Collezione |
|---|---|
| [I · Zoologia](docs/images/Gallerie.png) | Primo e ultimo rappresentante osservato per ciascun ramo animale |
| [II · Erbario](docs/images/SalaErbario47.png) | Ricostruzioni adulte, fasi osservate e caratteri ereditari |
| [III · Fossili](docs/images/SalaFossili47.png) | Reperti maturi, qualità di conservazione, luogo e cronologia del ritrovamento |
| [IV · Mondi perduti](docs/images/Diorami47.png) | Plastici di settori di 10 × 10 celle ricavati dalle carte storiche |

Seleziona il salone e usa **←** e **→** per muoverti fra le teche. **Invio** apre la lente ed **Esc** la chiude. Con il mouse o il tocco puoi scegliere direttamente una teca o una porta.

| Settore 90, 10 al giorno 0 | Lo stesso settore al giorno 30 |
|---|---|
| ![Plastico del settore al giorno zero](docs/images/Prima47.png) | ![Plastico dello stesso settore al giorno trenta](docs/images/Dopo47.png) |

In questa riserva le celle classificate come prato passano da 50 a zero. Il museo segnala una scomparsa locale quando una copertura presente inizialmente in almeno otto celle del settore è assente al secondo rilievo. La trasformazione può essere stagionale.

## Scegliere uno scenario

L'[archivio completo](https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/download/v47.0.0/Sim-Life-Redux-v47.0.0.zip) raccoglie 45 punti di ingresso autonomi. Estrai l'archivio e apri il file che preferisci nella cartella `dist/`. Ogni scenario mette in primo piano un insieme di regole. I primi sono utili per isolare meccanismi semplici.

| File | Punto di partenza |
|---|---|
| `Ecotono.html` | Lepri, volpi, pascolo e dinamica di popolazione |
| `Bombi.html` · `Boschi.html` | Impollinazione e dispersione dei semi |
| `Continente.html` · `Arcipelago.html` | Esplorazione e isolamento geografico |
| `Editor.html` · `Genoma.html` · `Ontogenesi.html` | Progettazione e sviluppo delle creature |
| `Etologia.html` · `Voci.html` · `Clan.html` | Comportamenti, segnali e gruppi familiari |
| `Nicchie.html` · `Fragilita.html` · `Memoria.html` | Infrastrutture, crisi e rovine |
| `Strati.html` · `Pianeta.html` · `Divergenza.html` | Paleontologia, geologia e isolamento riproduttivo |
| `Albero.html` · `Erbario.html` | Filogenesi animale e vegetale |
| `Enciclopedia.html` · `Naturalista.html` · `Istituto.html` | Osservazione e campagne controllate |
| **`Gallerie.html`** | Esperienza completa con museo esplorabile |

Il [manuale storico](MANUALE.md) raccoglie controlli, ipotesi, limiti ed esperimenti dei singoli scenari. Le schermate sono tratte da diverse tappe dello sviluppo.

## Costruire dai sorgenti

Per generare gli HTML serve Python 3.10 o successivo con la sola libreria standard. Per clonare il repository e generare gli scenari, esegui

```sh
git clone https://github.com/Indr1d-C0ld/Sim-Life-Redux.git
cd Sim-Life-Redux
python3 build.py
```

Apri `dist/Gallerie.html`. Per ricostruire il pacchetto di distribuzione da un checkout pulito sul tag `v47.0.0`, esegui `python3 package_release.py`. I file vengono scritti in `release/`. La build incorpora JavaScript e grafica procedurale nel documento e può essere ripetuta senza connessione.

### Riprodurre esperimenti e test

Gli esperimenti usano Node.js senza dipendenze npm. Il collaudo dell'interfaccia usa Chromium, Playwright e `uv`. Il primo avvio di `uv` può richiedere una connessione per installare la dipendenza Python. Le versioni usate per preparare questa distribuzione sono Python 3.13 e Node.js 26.

```sh
node experiments/gallerie.cjs > gallerie.csv
node experiments/istituto.cjs > istituto.csv
node experiments/repliche46.cjs > repliche46.csv
uv run --no-project smoke.py
```

Confronta i file ottenuti con i [risultati di riferimento](docs/results/). Il test rapido percorre le sale, controlla reperti e diorami, esporta immagini e verifica la riapertura di una partita. Per il collaudo storico esteso usa `uv run --no-project test.py`. Esegui prima la build. Gli scenari estesi possono richiedere diversi minuti.

| Percorso | Contenuto |
|---|---|
| [src/modello.js](src/modello.js) | Stato, simulazione, eredità, ambiente e registri |
| [src/paesaggio.js](src/paesaggio.js) | Tavolozza, sprite, carte, tavole e sale |
| [src/app.js](src/app.js) · [src/struttura.html](src/struttura.html) | Interfaccia, navigazione e salvataggi |
| [src/atlante.js](src/atlante.js) · [src/medaglie.js](src/medaglie.js) · [src/batch.js](src/batch.js) | Esplorazione, traguardi ed esperimenti |
| [experiments/](experiments/) | Protocolli e verifiche riproducibili |
| [docs/examples/](docs/examples/) | Protocolli, monografie, relazioni e richiami sintetici |
| [docs/images/](docs/images/) · [docs/results/](docs/results/) | Immagini e dati delle simulazioni |

## Come interpretare i dati

Ecotono è un gioco sperimentale di vita artificiale. Le specie, i nomi e le dinamiche sono simulati. I risultati dipendono dalle regole, dal seme, dalla durata e dalla scala di osservazione. Le coppie di una campagna condividono il mondo di partenza. Per indagare la generalità di un effetto, ripeti il protocollo su altri semi mantenendo costanti gli altri parametri. Il verdetto automatico descrive la direzione delle differenze e non esegue un test di significatività statistica.

## Progetto e licenza

Sim-Life-Redux è una reinterpretazione indipendente del genere dei simulatori ecologici, ispirata anche a SimLife. Il nome interno del laboratorio è **Ecotono**. Il progetto non è affiliato agli autori o agli editori del gioco storico. Il repository contiene il codice e i materiali originali di Ecotono. Sono esclusi eseguibili DOS, risorse grafiche del gioco storico e disassemblati.

Distribuito con licenza **GNU General Public License, versione 3** (`GPL-3.0-only`). Consulta [LICENSE](LICENSE) per il testo completo. Il software è fornito senza garanzia, nei termini della licenza.
