# Il modello

Che cosa calcola Ecotono, da dove vengono le regole e dove finiscono le sue pretese. I nomi fra parentesi sono i file in `engine/nucleo/src`.

## Tempo e spazio

Il mondo ha 160 × 90 celle. Un tick è un giorno, diviso in quattro passi di movimento. L'anno dura 120 giorni, con quattro stagioni di 30. L'ordine del giorno è fisso: clima, suolo, fuoco, alberi, fiori, bombi, arvicole, mattino dei villaggi, animali, sera dei villaggi, misure (`misure.cpp`).

## Caso ripetibile

Non esiste un generatore globale. Ogni estrazione dipende da seme, giorno, uso e individuo. Due mondi uguali restano uguali bit per bit, e un intervento cambia solo ciò che tocca. È la condizione che rende possibili gli esperimenti a coppie.

## Ambiente (`ambiente.cpp`, `genera.cpp`)

- **Acque.** Le quote decidono dove scorre l'acqua, con un'espansione a priorità dagli sbocchi. Le conche piccole diventano laghi. Una conca chiusa oltre 420 celle evapora e tiene un lago salato nel punto più basso. Alzare o abbassare il terreno ricalcola i fiumi.
- **Nutrienti.** Una sola grandezza passa fra minerale, erba, alberi, corpi, lettiera e humus. Ciò che un intervento aggiunge o toglie è contato a parte. In dieci anni l'errore di arrotondamento resta sotto un centesimo di unità, su totali fra dodicimila e ventunomila secondo lo scenario.
- **Piante.** Quattro alberi (quercia, pino, betulla, salice) con ambienti preferiti, germogli che gli erbivori possono fermare, fiori diploidi che vivono dell'impollinazione dei bombi.
- **Castori.** Le dighe alzano l'acqua a monte e cambiano la valle.

## Animali e geni (`animali.cpp`, `genetica.cpp`)

Trentadue loci in doppia copia su quattro cromosomi. Ventiquattro sono caratteri con effetto (forma, vita, comportamento), otto sono marcatori neutri, utili per misurare la deriva. Il gamete nasce con scambi fra cromosomi omologhi e mutazioni.

Ogni animale sceglie il passo pesando fame, sete, pericolo, compagni, tracce e territorio. Mangia, viene mangiato, si ammala, corteggia, alleva.

**Specie.** La regola viene da SimLife 1.03, ricostruita dal codice DOS:

1. due animali si incrociano se la distanza fra i genomi, misurata su 192 bit, è minore della soglia (31);
2. se non possono, il più lontano dal prototipo della specie diventa candidato;
3. il candidato entra in una specie esistente abbastanza vicina, oppure ne fonda una;
4. gli individui abbastanza vicini a lui lo seguono.

Tre aggiunte sono nostre:

- chi lo segue deve anche somigliare più a lui che al vecchio prototipo, altrimenti una soglia alta svuotava la specie madre;
- per fondare una specie servono almeno quattro individui;
- una volta l'anno il più lontano di ogni specie si confronta comunque con il prototipo, perché popolazioni isolate non provano mai a incrociarsi.

**Malattie.** Ogni ceppo ha un antigene, una virulenza e una contagiosità. La difesa dipende da due geni immunitari e usa il migliore dei quattro alleli, quindi gli eterozigoti sono avvantaggiati. Si passa da esposto a malato, poi a guarito, con un'immunità che svanisce in circa due anni.

## Società (`societa.cpp`)

Solo le specie «civili» fondano villaggi. Ogni abitante ha:

- **sei costumi** (Dono, Misura, Ospitalità, Onore, Rito, Ornamento) con cinque varianti;
- **sei parole**, una per significato;
- le **tecniche** che conosce, l'esperienza in otto mestieri, i beni propri, i legami, la fama.

| Meccanismo | Regola | Riferimento |
|---|---|---|
| Diffusione dei costumi | più due individui si somigliano, più è probabile che si copino | Axelrod, 1997 |
| Conformismo e prestigio | si imita la maggioranza e chi ha fama | Boyd e Richerson, 1985 |
| Lingue | gioco dei nomi fra parlanti che si incontrano | Steels, 1995 |
| Tecniche | si insegnano, si combinano, si dimenticano se il villaggio si svuota | Henrich, 2004 |
| Beni comuni | il costume della Misura decide quanta erba lasciare | Hardin, 1968; Ostrom, 1990 |
| Dono e alleanze | gli scambi ripetuti creano fiducia, la fiducia diventa patto | Mauss, 1925; Trivers, 1971 |
| Disuguaglianza | beni, eredità e tributo; misurata con l'indice di Gini | Gini, 1912; Merton, 1968 |

Le istituzioni non sono decise dall'alto: ogni dieci giorni il villaggio le ricava dai costumi di chi vi abita, con un peso maggiore per la guida. Le leggi del mondo possono però imporle, ed è così che si studiano.

## Venti scoperte (`scoperte.cpp`)

Ogni dieci giorni il programma cerca nei dati venti fenomeni noti, dalla cascata trofica al collasso di un villaggio. Una scoperta riporta la misura che l'ha fatta scattare e la fonte. Le soglie sono nostre: servono a riconoscere un andamento, non a dimostrare una teoria.

## Laboratorio (`laboratorio.cpp`)

Per ogni coppia si copia il mondo, si cambia una cosa sola in una delle due copie e si va avanti. Con «repliche di questo mondo» le coppie differiscono solo per il caso: il risultato vale per quel mondo. Con «un mondo diverso per ogni coppia» cambia anche il seme: il risultato vale per quel tipo di mondi.

| Passo | Metodo |
|---|---|
| Effetto | media delle differenze dentro le coppie |
| Intervallo | bootstrap percentile al 95% |
| p | permutazione dei segni, bilaterale (esatta quando le coppie sono poche) |
| Confronti multipli | Holm su diciotto esiti |

## Limiti

- È un modello, non una previsione. Le grandezze non hanno unità reali.
- Le celle sono grandi: un branco sta in una cella, una valle in poche decine.
- Molti parametri sono scelti perché il mondo resti vivo e leggibile, non stimati da dati.
- Le società delle lepri usano schemi ricavati da studi su persone, molto semplificati. Non dicono nulla su popoli reali.
- Nel primo anno la popolazione dei villaggi di solito esplode, esaurisce l'erba e crolla. È un effetto dell'avvio, con mondi pieni di risorse e senza campi. Per gli esperimenti sulle società conviene partire dal secondo o terzo anno.
- Le specie possono estinguersi. Dove gli «arrivi dai margini» sono attivi piccoli gruppi le reintroducono; il laboratorio li spegne.
