# Manuale

Tutto si fa col mouse; i tasti accorciano la strada. Dentro il gioco **H** mostra lo stesso elenco.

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

**P** popolazioni · **E** specie · **I** editor · **O** società · **L** laboratorio · **C** cronaca · **K** scoperte · **R** leggi · **H** aiuto

## Fare un esperimento

1. Porta il mondo al momento che ti interessa. Per le società conviene il secondo o il terzo anno.
2. Apri il laboratorio (**L**) e scegli che cosa cambia: una delle ventuno leggi oppure uno dei sette interventi.
3. Fissa controllo, trattamento, durata e coppie. Servono almeno dieci coppie perché un effetto possa superare la correzione.
4. Scegli se replicare questo mondo o usarne uno diverso per ogni coppia. Nel primo caso la risposta vale per il tuo mondo, nel secondo per quel tipo di mondi.
5. Leggi l'intervallo prima del p: dice quanto è grande l'effetto, non solo se c'è.

La stessa prova si può fare senza finestra:

```bash
engine/build/banco lab comuni 1 0 misura 0 100 240 14 nuovi
```

Gli argomenti sono scenario, seme, giorni di attesa, fattore, controllo, trattamento, durata, coppie; `nuovi` usa un mondo diverso per ogni coppia.

## Partite, foto, schermo

**F5** salva nella prima casella e **F9** la ricarica. Le altre sono nella pagina dei mondi. A ogni capodanno il gioco salva in una casella a parte. **F12** scatta una foto, **F10** sceglie fra pixel interi e schermo pieno, **F11** lo schermo intero, **X** il suono.

I file stanno nella cartella dati dell'utente (`~/.local/share/ecotono`), o in quella indicata con `--cartella`.
