# Manuale

Tutto si fa col mouse; i tasti accorciano la strada. Dentro il gioco **H** mostra lo stesso elenco.

![La pagina di aiuto](immagini/aiuto.png)

![Un individuo e il suo corpo](immagini/individuo.png)

## Guardare

| Comando | Effetto |
|---|---|
| Clic | osserva un animale, un villaggio o una cella |
| Trascina, tasto destro, WASD, frecce | sposta la vista |
| Rotella, **M**, Invio | passa dal campo (24 pixel per cella) alla carta (6 pixel) e viceversa |
| **F** | segue l'animale scelto |
| **V**, Maiusc+**V** | velo successivo o precedente |
| **G**, **T**, **N** | segni degli avvenimenti, nomi dei villaggi, notte |
| Tab | nasconde l'interfaccia |
| Esc | chiude ciò che è aperto, poi mostra i mondi |

## Il tempo

Spazio mette in pausa. In pausa il punto fa avanzare di un giorno. I tasti da **1** a **5** scelgono la velocità:

| Tasto | 1 | 2 | 3 | 4 | 5 |
|---|---:|---:|---:|---:|---:|
| Giorni al secondo | 0,14 | 0,5 | 2 | 8 | fino a 60 |

La quinta va veloce quanto il computer riesce. La notte si vede solo alla prima.

## Intervenire

Le mani sono nella colonna a sinistra: scegli e trascina sulla mappa. **+** e **−** cambiano la dimensione del pennello. Il fulmine apre le sei calamità.

- *Alza* e *Abbassa* ridisegnano anche i fiumi.
- *Libera* mette in campo la specie scelta, oppure quella scolpita nell'editor.
- *Muro* separa due popolazioni; *Rimuovi* toglie gli animali.
- Ciò che aggiungi o togli entra nel conto dei nutrienti, così il bilancio resta verificabile.

## Le pagine

**P** popolazioni · **E** specie · **I** editor · **O** società · **L** laboratorio · **C** cronaca · **K** scoperte, medaglie, registro · **R** leggi · **Z** atlante · **B** erbario · **J** voci · **Y** enciclopedia · **U** museo · **Q** istituto · **F2** agenda · **H** aiuto

Lo stesso tasto apre e chiude una pagina. Le icone in basso a destra fanno lo stesso col mouse.

### Atlante

Il mondo si rileva da solo a ogni inizio di stagione. In *Rilievi* scegli due date e guarda che cosa è cambiato; un clic sulla carta mostra il diario di quel luogo. In *Strati e fossili* un clic su un settore ne apre la carota, dal più recente al più antico, con i resti trovati. In *Placche, mare e passaggi* ci sono il moto della crosta, il livello del mare e l'elenco di ponti, distacchi e traversate.

### Erbario

A sinistra i rami, al centro la tavola, a destra la famiglia della pianta scelta: un clic su un antenato lo apre. *Lente* ingrandisce. Per dare un nome a un ramo fai clic sulla casella del nome, scrivi e premi Invio. Il registro delle piante si esporta in CSV.

### Voci

La tabella dice che cosa significa ogni timbro per la specie scelta; il simbolo dell'altoparlante lo fa sentire. Sotto c'è quanto la specie si fida dei richiami che riceve, e chi ha mentito di più. Alla prima e alla seconda velocità, nel campo, i richiami vicini si sentono.

### Enciclopedia

*Areali* confronta dove vive una specie in due periodi e quanto due specie si sovrappongono. *Relazioni* elenca ciò che è stato visto accadere. *Anatomia comparata* affianca due scheletri. *Crescita* mostra una specie dalla nascita alla vecchiaia; il cursore sceglie un'età e la mostra per maschio e femmina. Il grafico dice quanti fra i viventi sono in ritardo perché hanno mangiato poco.

![Areali e sovrapposizioni](immagini/areali.png)

### Museo

| Comando | Effetto |
|---|---|
| **←** **→** | cammina fino alla vetrina accanto |
| Clic | cammina fin lì, e la esamina se è una vetrina |
| Invio | esamina la vetrina più vicina, poi torna alla sala |
| Esc | chiude la vetrina, poi il museo |

Oltre l'ultima vetrina si passa alla campata o alla sala seguente. Nella quarta sala stanno le comunità che il tuo mondo ha perduto; finché non ce ne sono, le vetrine aspettano.

![La sala dei mondi perduti](immagini/museo-mondi.png)

### Istituto

*Naturalisti* mostra le cinque misure e gli scritti di ciascuno. *Campagne* ne propone dieci: scegli coppie e giorni, poi leggi il referto. Sotto le sei coppie il verdetto resta sempre incerto. *Biblioteca* tiene fino a 160 scritti: si cercano, si segnano come preferiti, si annotano. Quando sono troppi esce il più vecchio; quelli preferiti o annotati escono per ultimi.

### Agenda

![Il modulo di un programma, la cartina, il calendario](immagini/agenda.png)

Un programma è un intervento con un luogo e una data. A sinistra c'è l'elenco, al centro che cosa e quando, a destra dove, sotto che cosa è successo.

1. Scegli **che cosa** e quanto. Dove serve compaiono altre scelte: la specie, l'età, la pianta, il gene, la calamità, la legge.
2. Scegli **quando**: il primo giorno, oppure l'inizio della prossima stagione con quel nome, la durata, le ripetizioni. *Su misura* lascia fissare intervallo e numero di volte; *Senza fine* continua finché non lo togli.
3. Scegli **dove**. Un clic sulla cartina mette il centro, trascinando si allarga l'area, la rotella la ritocca. Con *Solo*, *Quota* e *Celle* la restringi. In basso leggi quante celle, quanti animali e quanti villaggi colpirebbe oggi.
4. **Metti in agenda.** Fino a quel momento è una bozza e il mondo non cambia.

Modificare un programma funziona allo stesso modo: le novità valgono da quando premi *Applica le modifiche*. Il simbolo della pausa nell'elenco lo sospende senza cancellarlo; *Rimetti* riporta l'ultimo tolto.

Nel riquadro in basso, *Calendario* mostra i giorni attivi per uno, tre o dieci anni. *Prima e dopo* segue sei misure dell'area, con i giorni attivi in evidenza. *Diario* elenca ogni atto, con le celle e gli animali toccati. I due elenchi si esportano in CSV.

*Mostra sul mondo* disegna l'area sulla mappa. Dalla scheda di un animale, di un villaggio o di una cella l'icona dell'agenda apre un programma già centrato lì.

*Metti alla prova* apre il laboratorio: due copie del tuo mondo, una con il programma e una senza.

#### Protocolli

![Gli otto protocolli già pronti](immagini/agenda-protocolli.png)

Un'agenda intera si scrive in un file di testo e si rilegge in un altro mondo, anche di misura diversa: i luoghi sono in centesimi della mappa e le date in giorni da oggi. I file stanno nella cartella `protocolli`, accanto alle partite. Otto sono già pronti. Se un file ha un errore, il gioco dice in quale riga.

### Medaglie e registro

Sono due schede della pagina **K**. Un clic su una categoria la apre da vicino, un altro clic torna a tutte. Fermando il puntatore su un'icona si legge che cosa chiede e a che punto sei; se l'hai già presa, quando e in quale mondo. L'avviso di una medaglia nuova compare in basso: un clic porta alla bacheca.

Il registro conta soltanto ciò che accade mentre giochi. Se carichi una partita, il passato di quel mondo non entra nei conti.

## Fare un esperimento

1. Porta il mondo al momento che ti interessa. Per le società conviene il secondo o il terzo anno.
2. Apri il laboratorio (**L**) e scegli che cosa cambia: una delle ventisette leggi, uno dei sette interventi, oppure l'agenda.
3. Fissa controllo, trattamento, durata e coppie. Servono almeno dieci coppie perché un effetto possa superare la correzione.
4. Scegli se replicare questo mondo o usarne uno diverso per ogni coppia. Nel primo caso la risposta vale per il tuo mondo, nel secondo per quel tipo di mondi.
5. Leggi l'intervallo prima del p: dice quanto è grande l'effetto, non solo se c'è.

La stessa prova si può fare senza finestra:

```bash
engine/build/banco lab comuni 1 0 misura 0 100 240 14 nuovi
```

Gli argomenti sono scenario, seme, giorni di attesa, fattore, controllo, trattamento, durata, coppie; `nuovi` usa un mondo diverso per ogni coppia. Dopo lo scenario si può scrivere la misura, per esempio `comuni@grande`.

Per provare un protocollo il fattore è `agenda:` seguito da un numero da 1 a 8 o da un file. Il controllo è sempre senza; al posto del trattamento va il numero del programma in esame, oppure 0 per provarli tutti insieme:

```bash
engine/build/banco lab riserva 1 0 agenda:2 0 0 240 12 nuovi
```

`banco agenda` segue invece un protocollo in un mondo solo, e `banco misure riserva 8 720` mette a confronto le quattro misure della mappa.

## Partite, foto, schermo

![I mondi, i semi e le partite salvate](immagini/mondi.png)

Prima di cominciare si sceglie anche la **misura** della mappa: piccola, media, grande o vasta. Con lo stesso seme la geografia si somiglia, ma ogni misura ha la sua storia. Nella piccola le popolazioni sono ridotte e il caso pesa di più; nella vasta i giorni si calcolano più lentamente, quindi la quinta velocità rende meno. Ogni partita salvata ricorda la sua misura.

**F5** salva nella prima casella e **F9** la ricarica. Le altre sono nella pagina dei mondi. A ogni capodanno il gioco salva in una casella a parte. **F12** scatta una foto, **F10** sceglie fra pixel interi e schermo pieno, **F11** lo schermo intero, **X** il suono.

I file stanno nella cartella dati dell'utente (`~/.local/share/ecotono` su Linux, `%APPDATA%\ecotono` su Windows), o in quella indicata con `--cartella`. Medaglie e conti sono in `registro.txt`, un testo leggibile: copialo se vuoi portarli su un altro computer. Anche le partite si possono copiare, pure da Linux a Windows e viceversa. Se il gioco non riesce a leggerlo, lo mette da parte come `registro.txt.illeggibile` e ne comincia uno nuovo.
