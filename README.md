<img src="docs/immagini/emblema.png" align="right" width="128" alt="L'icona di Ecotono: una lepre dei villaggi contro il sole">

# Ecotono

**Un mondo in pixel art dove le specie cambiano e le società imparano.** Ecotono è insieme un gioco, una simulazione e un piccolo laboratorio: prati, boschi e fiumi seguono un ciclo chiuso dei nutrienti, gli animali ereditano il corpo e il carattere dai genitori, i villaggi si passano costumi, parole e tecniche, il suolo conserva le ossa di chi c'era. Puoi osservare, intervenire, programmare ciò che accadrà, oppure copiare il mondo e misurare che cosa cambia.

![Un villaggio nella riserva, in primavera](docs/immagini/campo-primavera.png)

*Versione 50, nativa · C++20 e SDL3 · 960 × 540 pixel · 256 colori · Linux e Windows · interfaccia italiana · funziona senza rete · GPL-3.0*

È la continuazione di **[Sim-Life-Redux v47](https://github.com/Indr1d-C0ld/Sim-Life-Redux/tree/v47.0.0)** (HTML e JavaScript), riscritta da zero per girare come programma nativo. La v47 resta completa nel tag `v47.0.0` e si gioca ancora nel browser: basta scaricare `Gallerie.html` dalla [sua release](https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/tag/v47.0.0). Che cosa è cambiato, e che cosa della versione precedente qui ancora manca, è scritto [più sotto](#rispetto-alla-versione-47).

## Avvio

### I pacchetti pronti

Si scaricano dalla [pagina delle release](https://github.com/Indr1d-C0ld/Sim-Life-Redux/releases/latest). Dentro ci sono anche `banco`, il laboratorio a riga di comando, e il manuale. `SHA256SUMS.txt` contiene le impronte.

| Sistema | File | Che cosa serve |
|---|---|---|
| **Windows** | `ecotono-50.0.1-windows-x86_64.zip` | Windows 10 (1903 o successivo) o 11, a 64 bit |
| **Debian** | `ecotono_50.0.1_amd64.deb` | Debian 13 o successiva; sulle derivate serve il pacchetto `libsdl3-0` |
| **Altri Linux** | `ecotono-50.0.1-linux-x86_64.tar.gz` | x86_64, glibc 2.38 o successiva, le librerie di un normale desktop |

**Windows.** Si estrae tutta la cartella e si apre `ecotono.exe`. Il programma non ha una firma digitale, quindi la prima volta può comparire l'avviso di SmartScreen. Le partite stanno in `%APPDATA%\ecotono`.

**Debian.** Si installa con il comando qui sotto; il gioco compare nel menu, e da terminale si chiama `ecotono`. Il laboratorio si chiama `ecotono-banco`.

```bash
sudo apt install ./ecotono_50.0.1_amd64.deb
```

**Altri Linux.** Si estrae e si avvia; SDL3 è già dentro.

```bash
tar xf ecotono-50.0.1-linux-x86_64.tar.gz && ./ecotono-50.0.1-linux-x86_64/ecotono
```

Le partite passano da un sistema all'altro senza conversioni: su Linux stanno in `~/.local/share/ecotono`.

### Dai sorgenti

```bash
git clone --depth 1 https://github.com/Indr1d-C0ld/Sim-Life-Redux.git
```

```bash
cd Sim-Life-Redux && ./gioca.sh
```

Lo script compila ciò che serve e avvia il gioco. Si può scegliere subito un mondo:

```bash
./gioca.sh --scenario pestilenza --seme 7 --mappa grande
```

| Opzione | Effetto |
|---|---|
| `--scenario nome` | parte da uno scenario (`--aiuto` li elenca) |
| `--seme n` | lo stesso seme dà sempre lo stesso mondo |
| `--mappa misura` | `piccola`, `media`, `grande` o `vasta` |
| `--velocita 1-5` | velocità iniziale |
| `--cartella dir` | dove tenere partite, foto e verbali |
| `--intero`, `--senza-suono` | schermo intero, silenzio |

Servono un compilatore C++20, CMake 3.25, Ninja e SDL3 3.2 o successivo. Se esiste `tools/deps/sysroot` viene usata la SDL3 che contiene, altrimenti quella del sistema. Il gioco è sviluppato su Linux e la versione per Windows si compila da lì: come si fa è scritto [più sotto](#i-pacchetti). Per macOS non ci sono pacchetti.

Senza SDL3 si possono comunque compilare il laboratorio a riga di comando, le schermate e le prove:

```bash
cmake -S engine -B engine/build -G Ninja -DECOTONO_FINESTRA=OFF && cmake --build engine/build
```

## Che cosa si vede

| | |
|---|---|
| ![Notte d'estate, le finestre accese](docs/immagini/campo-notte.png) | ![Inverno nella riserva, con le dighe dei castori](docs/immagini/campo-inverno.png) |
| Alla prima velocità un giorno dura sette secondi e scende la notte | La neve copre prima le alture; il ghiaccio chiude i laghi, non i fiumi |
| ![Autunno e scheda di un villaggio](docs/immagini/campo-autunno.png) | ![Un villaggio fra i laghi, con i campi dei vicini](docs/immagini/campo-estate.png) |
| La scheda di un villaggio: istituzioni, tecniche, vicini | Campi, sentieri consumati dal passaggio, carovane |

Nessuna immagine è disegnata a mano e nessuna è generata da un modello: **tutto è calcolato dal programma**. Il corpo di ogni animale è scolpito dal suo genoma, quindi una lepre con le orecchie lunghe ha davvero quel gene. Il terreno si ridipinge dai campi della simulazione: dove l'erba manca si vede la terra, dove si cammina molto nasce un sentiero.

Con la rotella o con **M** si passa alla carta, che mostra il mondo intero. Undici veli la colorano per tema: umidità, nutrienti, temperatura, pascolo, tracce, territori, costumi, lingue, ricchezza, contagio, parentela.

![Babele: la parola «cibo» nei villaggi dei tre popoli](docs/immagini/carta-lingue.png)

## Quattordici domande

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
| **Due zolle** | Che cosa resta di una terra che si muove? |
| **Quattro climi** | Dove si aspetta la fine del freddo? |
| **Il ponte di terra** | Che cosa accade quando il mare si apre? |
| **Al lupo!** | Quanto dura la fiducia in chi mente? |
| **Il giardino** | Da dove viene una forma nuova? |

![Le otto isole dell'arcipelago](docs/immagini/carta-arcipelago.png)

Un esempio di risposta. In «Due valli» le lepri partono dallo stesso ceppo e una cresta le divide. Senza toccare nulla, la distanza genetica media fra le due valli cresce così (bit su 192, la soglia di specie è 31):

| Giorno | 0 | 600 | 1200 | 1800 | 2400 |
|---|---:|---:|---:|---:|---:|
| seme 1, fra le valli | 10,0 | 16,7 | 20,6 | 24,6 | 27,1 |
| seme 1, dentro la valle | 10,2 | 15,7 | 19,6 | 21,2 | 23,3 |
| seme 2, fra le valli | 10,1 | 16,8 | 20,3 | 23,8 | 25,1 |
| seme 2, dentro la valle | 10,4 | 15,4 | 19,2 | 20,6 | 22,1 |

In vent'anni la barriera le allontana, ma non basta ancora a farne due specie: gran parte della distanza è varietà interna. Che cosa succede quando si apre un passo con «Abbassa» è da provare.

## Quattro misure

![Lo stesso arcipelago e la stessa riserva nelle quattro misure, un pixel per cella](docs/immagini/misure.png)

Ogni scenario si può cominciare su una mappa **piccola** (80 × 45 celle), **media** (160 × 90), **grande** (240 × 135) o **vasta** (320 × 180). La cella resta la stessa: cambia quanta terra c'è, e quindi quante popolazioni possono vivere senza incontrarsi.

Non è solo una questione di spazio. Qui ci sono otto riserve per misura, lasciate a sé stesse per sei anni con gli arrivi dai margini spenti. Il numero fra parentesi dice in quanti mondi su otto la forma è ancora viva.

| Misura | Lepri | Volpi | Lupi | Castori | Forme rimaste, su 6 | Villaggi |
|---|---:|---:|---:|---:|---:|---:|
| Piccola | 131 (8) | 12 (7) | 6 (5) | 1 (3) | 4,9 | 8 |
| Media | 345 (8) | 30 (8) | 18 (8) | 3 (5) | 5,6 | 28 |
| Grande | 726 (8) | 67 (8) | 31 (8) | 4 (6) | 5,8 | 58 |
| Vasta | 1347 (8) | 101 (8) | 65 (8) | 11 (8) | 6,0 | 104 |

Più terra, più forme che restano: è la relazione fra specie e area, e nessuna regola la contiene. Viene dal fatto che poche decine di animali spariscono per caso più facilmente di molte centinaia. Otto mondi per misura bastano a vedere l'andamento, non a misurarlo con precisione.

```bash
engine/build/banco misure riserva 8 720
```

Il modello è stato tarato sulla media. Un giorno su una mappa vasta costa circa sei volte tanto.

## Le pagine

| Tasto | Pagina | Contenuto |
|---|---|---|
| **P** | Popolazioni | dodici grafici, ciascuno con la sua scala, letti da un solo puntatore |
| **E** | Specie | albero della vita, media e dispersione di ventiquattro caratteri, alleli di ogni gene |
| **I** | Editor | scolpisci un genoma, guarda il corpo che ne viene, liberalo |
| **O** | Società | rete dei villaggi, costumi, tecniche, disuguaglianza |
| **L** | Laboratorio | esperimenti a coppie con statistica |
| **C** | Cronaca | gli avvenimenti, filtrati per tipo |
| **K** | Scoperte | ventotto fenomeni riconosciuti nei dati della tua partita, con prova e fonte; accanto, le medaglie e il registro |
| **R** | Leggi | ventisette manopole naturali e sociali |
| **Z** | Atlante | rilievi a confronto, strati e fossili, placche e livello del mare |
| **B** | Erbario | i rami dei fiori, le tavole, la genealogia di ogni pianta |
| **J** | Voci | tre timbri, i dialetti, chi mente e chi viene creduto |
| **Y** | Enciclopedia | areali, relazioni osservate, anatomia comparata, crescita |
| **U** | Museo | quattro sale dove camminare |
| **Q** | Istituto | cinque naturalisti, dieci campagne, la biblioteca |
| **F2** | Agenda | interventi programmati: che cosa, dove, quando; protocolli |
| **Esc** | Mondi | scenari, semi, misura della mappa, partite salvate |

| | |
|---|---|
| ![Editor di specie](docs/immagini/editor.png) | ![Specie](docs/immagini/specie.png) |
| ![Società](docs/immagini/societa.png) | ![Scoperte](docs/immagini/scoperte.png) |
| ![Popolazioni](docs/immagini/popolazioni.png) | ![Leggi del mondo](docs/immagini/leggi.png) |

Tutto si fa col mouse. **H** apre l'aiuto; l'elenco completo dei comandi è nel [manuale](docs/MANUALE.md). **F5** salva, **F9** ricarica, **F10** cambia la scala dei pixel, **F11** lo schermo intero, **F12** scatta una foto. All'inizio di ogni anno il gioco salva da solo.

Tredici mani modificano il mondo: semina, fiori, acqua, alza, abbassa, pioggia, fuoco, libera, rimuovi, contagio, concime, muro, taglia. Sei calamità lo mettono alla prova: siccità, alluvione, gelo, incendio, eruzione, pestilenza.

## L'agenda

![Sei programmi, l'area di uno sulla cartina, il calendario di tre anni](docs/immagini/agenda.png)

Le mani agiscono subito e dove clicchi. L'agenda agisce **quando e dove hai deciso**: dieci gradi in più per due settimane ogni estate, nessuna caccia dentro un cerchio per un anno, un quinto del bosco tagliato ogni stagione, un recinto che dopo tre anni cade.

- **Che cosa.** Diciannove azioni: temperatura, pioggia, crescita, caccia e contagio locali; pascolo e arvicole imposti; animali da liberare, togliere, nutrire o cambiare in un gene; alberi, fiori, concime, fuoco, taglio; barriere, calamità, leggi tenute a un valore.
- **Dove.** Tutto il mondo, un cerchio o un rettangolo da disegnare sulla cartina, solo nei boschi, nei prati, sulle rive, nelle terre dei villaggi o fuori, a una certa quota, su una parte delle celle.
- **Quando.** Un giorno o una stagione, una volta, ogni mese, ogni anno, a un intervallo scelto, per un numero di volte o senza fine.

| | |
|---|---|
| ![Sei misure dell'area, prima e dopo un taglio ogni mese](docs/immagini/agenda-traccia.png) | ![Il confine di una riserva di caccia sulla carta](docs/immagini/agenda-mappa.png) |
| Ogni sera si misura l'area; le fasce chiare sono i giorni attivi | Il confine si può tenere in vista sul mondo |

Un'agenda si scrive in un **protocollo**, un file di testo che si rilegge in un altro mondo, anche di misura diversa. Otto sono già pronti.

![Il protocollo «Quarantena»](docs/immagini/agenda-protocolli.png)

Vedere che qualcosa è cambiato dopo un intervento non dimostra che sia stato l'intervento: intanto sono passate le stagioni. Per questo ogni programma ha un pulsante, *Metti alla prova*, che porta [nel laboratorio](#il-laboratorio) due copie dello stesso mondo, con e senza.

## Quello che il mondo conserva

### Il museo

![La sala dei fossili](docs/immagini/museo-fossili.png)

Quattro sale da percorrere a piedi: zoologia, erbario, fossili, mondi perduti. Le vetrine non sono un catalogo: mostrano gli animali, le piante e le ossa della **tua** partita, e nella quarta sala le comunità scomparse, ricostruite in diorami. Con Invio ci si avvicina a un esemplare; la lente ne mostra i particolari.

| | |
|---|---|
| ![Sala di zoologia](docs/immagini/museo-zoologia.png) | ![Sala dell'erbario](docs/immagini/museo-erbario.png) |

### L'istituto dei naturalisti

![I cinque naturalisti e i loro scritti](docs/immagini/istituto.png)

Livia Valli conta gli animali, Nadir Serra le piante, Iris Costa i genotipi, Elio Mori i luoghi occupati, Alba Riva i fossili. Ciascuno guarda una misura sola e scrive quando cambia davvero. Propongono anche **dieci campagne**: una previsione dichiarata prima, un esperimento a coppie, un referto che dice se regge, se è smentita o se non si può sapere. Gli scritti restano in biblioteca, con le tue note.

![Una campagna conclusa e il suo referto](docs/immagini/campagna.png)

### Atlante, strati, placche

| | |
|---|---|
| ![Lo stesso luogo in due date](docs/immagini/atlante.png) | ![La carota di un settore e un fossile](docs/immagini/strati.png) |
| Due rilievi a confronto, con il profilo del terreno | Ogni settore ha la sua carota: sedimenti, ceneri, resti |

Una regione ha cinque placche, quattro in «Due zolle». Con la legge «Deriva» si muovono: dove si stringono nasce una catena, al margine si aprono vulcani. La loro cenere cade nello stesso giorno su molti settori e permette di datarli insieme. Con il «Ciclo del clima» si alternano fasi miti, glaciali e calde, il mare scende e risale, i ponti di terra compaiono e scompaiono.

![Le placche e il livello del mare nel mondo «Il ponte di terra»](docs/immagini/placche.png)

### L'erbario

![Una tavola dell'erbario con la genealogia della pianta](docs/immagini/erbario.png)

Ogni pianta erbacea ha una madre e un donatore di polline, portato da un bombo. Quando una forma nuova passa da madre a figlia nasce un ramo, con il suo nome latino. Puoi ribattezzarlo.

### Le voci e l'inganno

![Il dizionario delle voci, i dialetti e la fiducia](docs/immagini/voci.png)

Gli animali selvatici usano tre timbri: trillo, fischio, battito. **Nessun significato è scritto nel programma**: chi ascolta impara dall'esito, e luoghi diversi finiscono per usare lo stesso suono in modo diverso. Chi trova cibo può gridare al pericolo per restare solo. Chi è scappato per niente se ne ricorda, e dopo un po' non gli crede più.

### L'enciclopedia

| | |
|---|---|
| ![Anatomia comparata di due specie](docs/immagini/anatomia.png) | ![Le età di una lepre](docs/immagini/crescita.png) |
| Scheletri a confronto: lo stesso colore indica lo stesso osso | Dal cucciolo al vecchio: chi mangia poco cresce più tardi |

Le relazioni fra le specie sono quelle **osservate** nella partita, con quante volte e quando, non una tabella di chi mangia chi. Gli areali si confrontano a tre scale diverse.

## Medaglie e registro

![La bacheca con le 136 medaglie](docs/immagini/medaglie.png)

Le medaglie sono **136**, ognuna con la sua icona: trenta serie da quattro gradi e sedici imprese. La forma della cornice dice la categoria, il metallo il grado. L'icona del grado che manca si colora dal basso, man mano che ti avvicini. Alcune chiedono di guardare a lungo, altre di provare: una previsione smentita vale quanto una confermata.

| | |
|---|---|
| ![Le quattro serie della categoria Flora](docs/immagini/medaglie-flora.png) | ![Il registro: conti, primati, mondi](docs/immagini/registro.png) |
| Ogni categoria si guarda da vicino | Trentaquattro conti, tredici primati, i mondi visitati; si esporta in CSV |

![L'avviso di una medaglia appena presa](docs/immagini/avviso.png)

Il registro dura da una partita all'altra e guarda soltanto: tenerlo aperto non cambia il mondo di un bit.

## Il laboratorio

![Il laboratorio con un esperimento concluso](docs/immagini/laboratorio.png)

Ogni coppia è fatta di due mondi identici, con lo stesso caso. Uno solo riceve il trattamento. Alla fine si confrontano diciotto esiti, ventitré quando in prova c'è un programma dell'agenda:

- la differenza è calcolata **dentro ogni coppia**, sulla media dell'ultimo sesto della prova;
- l'intervallo al 95% viene da un bootstrap sulle coppie;
- il p viene da una permutazione dei segni, corretta con il metodo di Holm per tutti i confronti;
- gli arrivi di animali dai margini della mappa sono spenti in entrambi i rami, perché nasconderebbero l'effetto.

Con meno di dieci coppie nessun esito può superare la correzione: il gioco lo segnala. I verbali si esportano in Markdown e CSV.

Sette esperimenti già pronti, riproducibili con il programma a riga di comando. I primi cinque risalgono alla 49 e valgono ancora, perché le regole non sono cambiate:

**Senza caccia** (la riserva, 12 mondi diversi, 360 giorni, [verbale](docs/verbali/predazione.md)). La predazione passa dal 100% a zero. Senza predatori le lepri raddoppiano, erba e alberi calano. L'aumento dei caprioli ha un intervallo tutto sopra lo zero, ma non supera la correzione.

| Esito | Controllo | Trattamento | Differenza, 95% | p di Holm |
|---|---:|---:|---:|---:|
| Lepri | 404 | 805 | +400 (292 … 506) | 0,015 |
| Caprioli | 240 | 291 | +51 (20 … 86) | 0,100 |
| Erba | 4601 | 3989 | −612 (−798 … −438) | 0,009 |
| Alberi adulti | 1779 | 1708 | −71 (−108 … −36) | 0,038 |
| Abitanti dei villaggi | 360 | 688 | +328 (241 … 412) | 0,009 |

**Un limite al raccolto** (i beni comuni, 14 mondi diversi, 240 giorni, [verbale](docs/verbali/misura.md)). La regola protegge il prato, ma ha un prezzo: le scorte calano. Il calo degli abitanti qui non si distingue dal caso.

| Esito | Controllo | Trattamento | Differenza, 95% | p di Holm |
|---|---:|---:|---:|---:|
| Erba | 6013 | 6480 | +467 (323 … 608) | 0,004 |
| Germogli | 234 | 265 | +31 (14 … 51) | 0,042 |
| Fiori | 941 | 989 | +49 (28 … 70) | 0,025 |
| Scorte di cibo | 127 | 75 | −52 (−75 … −31) | 0,006 |
| Abitanti dei villaggi | 600 | 521 | −79 (−155 … −8) | 0,739 |

**Un tributo imposto** (la riserva, 14 mondi diversi, 240 giorni, [verbale](docs/verbali/tributo-mondi.md)). Con il 60% del raccolto al granaio la disuguaglianza scende da 37 a 28 (p di Holm 0,010). Le scorte salgono da 69 a 86, ma dopo la correzione non si distinguono dal caso (0,38). Partendo invece da **un solo mondo** al giorno 90, con 12 coppie, nemmeno la disuguaglianza passa la correzione (34 contro 29, 0,075, [verbale](docs/verbali/tributo.md)).

**Meno bombi** (il giardino, 12 mondi diversi, 240 giorni, [verbale](docs/verbali/impollinatori.md)). Con le colonie ridotte a un quarto i fiori passano da 2983 a 2288 (p di Holm 0,009).

**Nessun richiamo** (la riserva, 12 mondi diversi, 360 giorni, [verbale](docs/verbali/richiami.md)). Se gli animali smettono di chiamarsi, **nessun esito cambia in modo misurabile**: le lepri sono 404 con le voci e 408 senza. In questo modello un allarme salva qualcuno, non una popolazione.

**Taglio a rotazione** (la riserva, 12 mondi diversi, 360 giorni, [verbale](docs/verbali/taglio-rotazione.md)). Ogni trenta giorni si abbatte un quinto degli alberi e si riseminano querce. Il bosco adulto si riduce a un terzo e la semina non lo ricostruisce in tempo. L'erba guadagna; l'aumento dei caprioli ha un intervallo tutto sopra lo zero, ma non supera la correzione.

| Esito | Controllo | Trattamento | Differenza, 95% | p di Holm |
|---|---:|---:|---:|---:|
| Alberi adulti | 1779 | 565 | −1213 (−1423 … −1009) | 0,009 |
| Germogli | 139 | 704 | +565 (539 … 595) | 0,009 |
| Erba | 4601 | 5027 | +426 (243 … 635) | 0,023 |
| Caprioli | 240 | 308 | +68 (36 … 97) | 0,066 |

**Una riserva di caccia** (la riserva, 14 mondi diversi, 120 giorni, [verbale](docs/verbali/riserva-caccia.md)). In un cerchio al centro della mappa per un anno nessuno caccia. **Nessun esito supera la correzione**, nemmeno dentro il confine: i selvatici nell'area sono 120 senza riserva e 121 con. Quando si toglie la caccia ovunque l'effetto è grande; in un cerchio di ventiquattro celle di raggio, per un anno, non si vede.

![Il taglio messo alla prova sullo stesso mondo, con le misure dell'area](docs/immagini/agenda-laboratorio.png)

```bash
engine/build/banco lab riserva 1 0 predazione 100 0 360 12 nuovi
```

```bash
engine/build/banco lab riserva 1 0 agenda:2 0 1 120 14 nuovi
```

## Come funziona, in breve

- **Natura.** Da 80 × 45 a 320 × 180 celle, 120 giorni l'anno. Minerali, humus, lettiera ed erba si scambiano la stessa quantità di nutrienti: il bilancio si chiude, e una prova automatica lo controlla in ogni scenario.
- **Genetica.** Trentadue geni in doppia copia su quattro cromosomi, con ricombinazione e mutazione. La distanza fra genomi e la nascita di una specie seguono le regole di SimLife, ricostruite dal codice della versione DOS 1.03: ventiquattro geni da otto bit, soglia di trentuno bit, trentadue specie al massimo.
- **Società.** Sei costumi con cinque varianti, sei parole, sedici tecniche che dipendono l'una dall'altra. Si imita chi è vicino, chi ha fama, la maggioranza. Dal costume nascono tributo, limite al raccolto, ospitalità e onore.
- **Voci.** Tre suoni senza significato fissato, un premio a chi si capisce, un conto della fiducia. Il resto viene dall'uso.
- **Terra.** Placche, vulcani, mare che sale e scende, sedimenti, erosione. Un fossile richiede una morte, una sepoltura in tempo e uno strato più recente.
- **Agenda.** I programmi del giorno si applicano per primi, prima del clima. Un'agenda vuota non cambia nulla.
- **Caso.** Ogni evento pesca da un generatore numerato: stesso seme e stesse mosse danno lo stesso mondo, bit per bit, su Linux e su Windows, con processori x86-64 di generazioni diverse. Per questo il nucleo porta con sé le proprie funzioni matematiche: quelle di sistema cambiano l'ultima cifra da un computer all'altro.

Il modello completo, con le fonti e i limiti, è in [docs/MODELLO.md](docs/MODELLO.md).

> Ecotono mostra conseguenze possibili di regole semplici. Non prevede il comportamento di animali o società reali. Un effetto trovato nel laboratorio vale per questo modello.

## Rispetto alla versione 47

| | v47 | v50 nativa |
|---|---|---|
| Programma | HTML e JavaScript | C++20 e SDL3 |
| Mondi | 45 file, ciascuno con alcune regole | un solo programma, tutte le regole insieme, quattordici scenari |
| Esperimenti | campagne a coppie; tre repliche nell'esempio pubblicato | coppie a decine, con intervalli e correzione per confronti multipli |
| Società | clan, insediamenti, scambi | in più costumi, lingue, tecniche cumulative, tributo, beni comuni, prestigio |
| Regole di specie | proprie | quelle ricostruite da SimLife 1.03 |
| Museo, istituto, fossili, geologia, erbario, voci, enciclopedia | distribuiti fra mondi diversi | tutti nella stessa partita |
| Mappa | dimensione a scelta | quattro misure, fino a 57.600 celle |
| Interventi programmati | area, date, ripetizioni | in più filtri per ambiente, protocolli su file, misure dell'area, prova in laboratorio |
| Medaglie | 64 | 136, con icona, grado e avanzamento |
| Suono | versi degli animali | ambiente, musica, richiami e segnali calcolati in tempo reale |

Con la 49 sono arrivati museo, istituto, strati e fossili, geologia, erbario con le genealogie, voci con l'inganno, crescita, enciclopedia, medaglie. Con la 50 la mappa a scelta e gli interventi programmati, le ultime due funzioni che mancavano. Sono **riscritte, non copiate**: regole e aspetto sono diversi.

**Resta soltanto nella v47** la forma a 45 mondi separati, ciascuno in un suo file. Le partite della v47 non si caricano qui; quelle della 48 e della 49 sì.

Sulla mappa media, senza programmi in agenda, la 50 dà gli stessi mondi della 49, bit per bit: è stato controllato su ventotto mondi, due per scenario.

Rispetto alla 48 era cambiata una regola di base: un fiore brucato perde salute e bocciolo, e muore solo se era già debole. Con «Richiami», «Crescita dal cibo», «Deriva» e «Ciclo del clima» a zero, tutto il resto procede come nella 48, bit per bit: è stato controllato su nove mondi, per 150 giorni.

## Per chi sviluppa

| Cartella | Contenuto |
|---|---|
| `engine/nucleo` | il mondo e il laboratorio, senza grafica: deterministico |
| `engine/grafica` | tela indicizzata, terreno, creature, edifici, carattere tipografico |
| `engine/app` | il gioco, `banco` (simulazioni a riga di comando), `foto` (schermate senza finestra) |
| `engine/piattaforma` | finestra e suono con SDL3, icona, file per Debian e per Windows |
| `engine/test` | le prove, con [doctest](https://github.com/doctest/doctest) |
| `engine/terzi` | `doctest` e le [funzioni matematiche](engine/terzi/matematica/README.md) uguali su ogni sistema |
| `docs` | [manuale](docs/MANUALE.md), [modello](docs/MODELLO.md), immagini, verbali |

```bash
engine/costruisci.sh --prove
```

Le 74 prove girano su Linux e, con Wine, sulla versione per Windows. Controllano fra l'altro: stesso seme stesso mondo, la stessa impronta su ogni sistema, bilancio dei nutrienti anche quando la terra si muove, risultati uguali con uno o più fili, salvataggi e registri anche rovinati, leggi di Mendel, strati in ordine, genealogie coerenti, geografia di ogni scenario in ogni misura, programmi che cominciano e finiscono nel giorno giusto, protocolli che vanno e tornano su file, medaglie tutte diverse, interfaccia sotto migliaia di comandi a caso, suono senza saturazione. Il codice è stato provato anche con AddressSanitizer, UndefinedBehaviorSanitizer e ThreadSanitizer.

La simulazione, la scultura delle creature e il ridisegno del terreno girano in fili separati da quello che disegna. Le immagini di questa pagina si rifanno tutte con uno script, che per ognuna conserva seme, giorno e comandi:

```bash
tools/immagini.sh
```

### I pacchetti

Si preparano tutti da Linux e finiscono in `engine/build`, con le impronte in `SHA256SUMS.txt`:

```bash
tools/pacchetto.sh
```

Se ne può chiedere uno solo: `linux`, `debian` o `windows`. Per Windows servono [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) e la [SDL3 per MinGW](https://github.com/libsdl-org/SDL/releases); dove metterli è scritto in [windows.cmake](tools/windows.cmake). Con Wine si lanciano anche le prove della versione per Windows:

```bash
tools/prove-windows.sh
```

L'icona è disegnata dal gioco, misura per misura: `tools/emblema.py` ne rifà i file.

## Origini e licenza

SimLife è un gioco di Maxis del 1992, ideato da Ken Karakotsios. Le regole di specie vengono dallo studio del suo codice DOS. I file originali e i disassemblati **non sono in questo repository** e nessuna loro parte è nel gioco. Questo progetto non è affiliato a Maxis né a Electronic Arts.

Ecotono è software libero, con licenza [GPL-3.0](LICENSE). `doctest` è di Viktor Kirilov (MIT), SDL3 di Sam Lantinga e altri (zlib). Le funzioni matematiche del nucleo vengono da glibc (LGPL-2.1 o successiva) e da CORE-MATH (MIT): vedi [engine/terzi/matematica](engine/terzi/matematica/README.md). Il pacchetto Linux contiene anche sndio (ISC); quello per Windows i runtime di LLVM e mingw-w64.
