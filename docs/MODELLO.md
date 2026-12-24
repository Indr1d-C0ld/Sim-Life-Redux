# Il modello

Che cosa calcola Ecotono, da dove vengono le regole e dove finiscono le sue pretese. I nomi fra parentesi sono i file in `engine/nucleo/src`.

## Tempo e spazio

La mappa si sceglie alla nascita del mondo e poi non cambia più. Una cella è sempre la stessa cella: cambia quanto mondo c'è, non quanto è fine.

| Misura | Celle | Rispetto alla media |
|---|---:|---:|
| Piccola | 80 × 45 | un quarto |
| Media | 160 × 90 | 1 |
| Grande | 240 × 135 | 2,25 volte |
| Vasta | 320 × 180 | 4 volte |

Lo scenario conserva la sua forma, per esempio le otto isole o la cresta fra le due valli, e si allarga con la mappa. Animali, villaggi e fiori iniziali crescono con l'area, così la densità di partenza è la stessa. Distanze di vista, passi e raggi restano in celle: su una mappa vasta due popolazioni si incontrano davvero meno. Il modello è stato tarato sulla media, e lì ogni mondo della versione 49 nasce e procede uguale bit per bit.

Un tick è un giorno, diviso in quattro passi di movimento. L'anno dura 120 giorni, con quattro stagioni di 30. L'ordine del giorno è fisso: agenda, terra e clima, suolo, fuoco, alberi, fiori, bombi, arvicole, mattino dei villaggi, animali, sera dei villaggi, misure (`misure.cpp`), misure delle aree in agenda.

## Caso ripetibile

Non esiste un generatore globale. Ogni estrazione dipende da seme, giorno, uso e individuo. Due mondi uguali restano uguali bit per bit, e un intervento cambia solo ciò che tocca. È la condizione che rende possibili gli esperimenti a coppie.

Vale anche fra computer diversi. Le funzioni matematiche di sistema non bastano: fra un processore con istruzioni FMA e uno senza, `exp` cambia l'ultima cifra circa una volta ogni 1.500, e in un mondo che si ripete una cifra può cambiare la storia. Il nucleo usa quindi le proprie copie (`eco/matematica.hpp`), le stesse su Linux e su Windows. Due prove controllano le impronte delle funzioni e di cinque mondi.

## Ambiente (`ambiente.cpp`, `genera.cpp`)

- **Acque.** Le quote decidono dove scorre l'acqua, con un'espansione a priorità dagli sbocchi. Le conche piccole diventano laghi. Una conca chiusa oltre 420 celle evapora e tiene un lago salato nel punto più basso. Alzare o abbassare il terreno ricalcola i fiumi.
- **Nutrienti.** Una sola grandezza passa fra minerale, erba, alberi, corpi, lettiera e humus. Ciò che un intervento aggiunge o toglie è contato a parte. In dieci anni l'errore di arrotondamento resta sotto un centesimo di unità, su totali fra dodicimila e ventunomila secondo lo scenario.
- **Piante.** Quattro alberi (quercia, pino, betulla, salice) con ambienti preferiti, germogli che gli erbivori possono fermare, fiori diploidi che vivono dell'impollinazione dei bombi. Un fiore brucato perde un terzo della salute e il bocciolo; muore se era già debole.
- **Castori.** Le dighe alzano l'acqua a monte e cambiano la valle.

## Animali e geni (`animali.cpp`, `genetica.cpp`)

Trentadue loci in doppia copia su quattro cromosomi. Ventiquattro sono caratteri con effetto (forma, vita, comportamento), otto sono marcatori neutri, utili per misurare la deriva. Il gamete nasce con scambi fra cromosomi omologhi e mutazioni.

**Crescita.** Con la legge «Crescita dal cibo» al 100% un animale sazio diventa adulto un poco prima, uno affamato impiega fino a quasi tre volte tanto. Chi non è ancora cresciuto ha meno taglia e meno forza. Nell'ultimo quarto della vita la forza cala, alla fine di circa un terzo, e si corteggia meno. A parità di geni i maschi sono un poco più forti. Con la legge a zero conta soltanto l'età.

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

## Voci (`voci.cpp`)

Gli animali selvatici hanno tre timbri e tre contesti: pericolo, bisogno, cibo. Nessun abbinamento è deciso dal programma. Ogni individuo ha una tabella di abitudini, ereditata dalla madre con piccole variazioni.

1. **Chi chiama.** Chi vede un predatore, chi ha poca energia, chi trova erba alta con dei compagni vicino. La probabilità cresce con il gene della socialità. Chiamare costa energia.
2. **Chi sente.** Fino a tre richiami della propria forma, entro sette celle.
3. **Che cosa ne fa.** Interpreta il timbro con la propria tabella e si muove di conseguenza. La sera l'abitudine si rinforza se il senso era giusto, si indebolisce se era sbagliato.
4. **Chi mente.** Chi trova cibo con più di un rivale vicino può gridare al pericolo. Lo fa chi ha un basso gene di cura e ha già visto un predatore vero.
5. **Chi si ricorda.** Ogni animale tiene il credito di quattro conoscenti. Una fuga inutile ne toglie 36 punti su 100, un richiamo utile ne rende 8. Sotto i 24 non si ascolta più.
6. **Chi soccorre.** A un richiamo di bisogno capito e creduto, un vicino sazio della stessa specie cede parte della sua energia.

È un gioco di segnalazione: Lewis, 1969; Skyrms, 2010. La perdita di fiducia segue le osservazioni sui cercopitechi di Cheney e Seyfarth, 1988.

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

## Terra, strati e fossili (`geologia.cpp`)

- **Placche.** Cinque, quattro in «Due zolle», con margini ondulati. Se la legge «Deriva» è attiva si muovono: dove si stringono il terreno sale, dove si allontanano scende, e ciò che si alza si consuma. Al margine può aprirsi un vulcano.
- **Clima.** Quattro fasi di due anni: mite, glaciale (−7°), disgelo, calda (+3,5°). Il passaggio è graduale. Il mare scende nella fase glaciale e sale in quella calda; il fondale emerso diventa terra, e viceversa.
- **Terre.** Ogni superficie di almeno 40 celle ha un nome. Quando due si toccano si registra un passaggio, quando si separano un distacco. Si annota la prima volta che una specie vive in una terra diversa da quella in cui è nata, e la prima volta che lì ha figli misti.
- **Strati.** La regione è divisa in 144 settori di 10 × 10 celle. Ogni dieci giorni un settore riceve sedimento oppure ne perde per erosione, più spesso sui rilievi. La colonna tiene ventiquattro strati: quando è piena si uniscono i due vicini più sottili, mai le ceneri.
- **Fossili.** Di circa una morte su quattordici resta un corpo; se la specie ha meno di dodici individui, quasi una su tre; la metà se è stato mangiato. La sepoltura è tanto meno probabile quanto più tempo passa, e dopo settanta giorni non resta nulla. Dopo almeno trenta giorni sotto terra, con uno strato più recente sopra, i resti diventano fossili. L'erosione può distruggerli. La collezione tiene 420 resti.

Con «Deriva» e «Ciclo del clima» a zero la terra si limita a scrivere questo archivio: la vita in superficie non cambia.

## Erbario (`erbario.cpp`)

Ogni pianta ha un numero, una madre e un donatore. La forma è l'insieme di colore, macchie e stagione: diciotto combinazioni. Una figlia resta nel ramo della madre finché ne ha la forma. Una forma diversa conta solo quando si ripete, cioè quando la portano sia la madre sia la figlia: allora nasce un ramo. Gli scarti isolati non fanno storia. L'erbario ricorda fino a tremila rami e cinquemila piante.

I nomi latini sono inventati. I rami non sono specie: tutti i fiori possono ancora incrociarsi.

## Istituto (`istituto.cpp`)

Ogni anno i cinque naturalisti confrontano la propria misura con quella dell'anno prima. Pubblica chi ha visto il cambiamento più grande, se supera un quarto. Lo scritto descrive un'associazione e lo dice.

Una campagna parte da una previsione su **un solo esito, dichiarato prima**. Per questo il suo p non viene corretto, a differenza di quelli del laboratorio, dove si guardano diciotto esiti insieme. I verdetti sono tre: regge, smentita, incerta.

## Agenda (`agenda.cpp`)

Un programma dice che cosa fare, dove, quando. All'inizio di ogni giorno si applicano quelli attivi, nell'ordine in cui sono stati scritti.

**Che cosa.** Diciannove azioni di due tipi. Cinque cambiano un fattore locale finché durano, e poi il luogo torna com'era: temperatura, pioggia, crescita, pressione di caccia, contagio. Se due aree si sovrappongono, i gradi si sommano e le percentuali si moltiplicano. Le altre agiscono sulle cose, ogni giorno in cui il programma è attivo: pascolo e arvicole imposti, animali liberati o rimossi, riserve d'energia, un gene spostato in chi vive lì, alberi, fiori, concime, fuoco, taglio, calamità. La barriera è un muro che cade quando il programma finisce. Una legge tenuta dall'agenda vale per tutto il mondo e alla fine torna al valore di prima; se nel frattempo la cambi tu, torna al tuo.

**Dove.** Tutto il mondo, un cerchio o un rettangolo, ristretti a prati, boschi, rive, terre dei villaggi o terre selvatiche, a una fascia di quota e a una parte delle celle. Quale parte è deciso da un numero proprio del programma, quindi le celle sono le stesse ogni giorno. I filtri invece si guardano giorno per giorno: se un bosco brucia, il giorno dopo non è più bosco.

**Quando.** Primo giorno, durata, intervallo, quante volte. Il primo giorno utile è domani: il passato non si programma.

Ogni sera si misura l'intero perimetro, filtri esclusi: erba, alberi adulti, umidità, temperatura, selvatici, abitanti. Le sei serie partono dal giorno in cui il programma è stato scritto. **Un confronto fra prima e dopo non dice che cosa ha fatto l'intervento**, perché nel frattempo passano le stagioni: per quello serve il laboratorio, che fa vivere lo stesso mondo con e senza.

Tutto ciò che un programma aggiunge o toglie entra nel conto dei nutrienti, come per gli interventi a mano. Un'agenda vuota non cambia nulla: gli stessi mondi della 49 danno la stessa impronta.

## Ventotto scoperte (`scoperte.cpp`)

Ogni dieci giorni il programma cerca nei dati ventotto fenomeni noti, dalla cascata trofica al collasso di un villaggio. Una scoperta riporta la misura che l'ha fatta scattare e la fonte. Le soglie sono nostre: servono a riconoscere un andamento, non a dimostrare una teoria.

## Laboratorio (`laboratorio.cpp`)

Per ogni coppia si copia il mondo, si cambia una cosa sola in una delle due copie e si va avanti. Con «repliche di questo mondo» le coppie differiscono solo per il caso: il risultato vale per quel mondo. Con «un mondo diverso per ogni coppia» cambia anche il seme: il risultato vale per quel tipo di mondi.

| Passo | Metodo |
|---|---|
| Effetto | media delle differenze dentro le coppie |
| Intervallo | bootstrap percentile al 95% |
| p | permutazione dei segni, bilaterale (esatta quando le coppie sono poche) |
| Confronti multipli | Holm su diciotto esiti; ventitré se si prova un solo programma dell'agenda |

Con il fattore «L'agenda» il controllo vive senza il programma in esame e il trattamento con. Gli altri programmi restano in entrambi. Quando in esame c'è un programma solo, cinque esiti in più si misurano dentro la sua area: erba, alberi, selvatici, abitanti, umidità. Con i mondi nuovi la stessa agenda viene riportata in ciascuno, alla stessa distanza dall'inizio della prova.

## Registro e medaglie (`registro.cpp`)

Il registro legge le misure del giorno e le somma. Non scrive mai nel mondo: una prova automatica confronta due mondi uguali, uno con il registro e uno senza. Le soglie delle medaglie vengono da sei anni di ogni scenario. Il bronzo arriva presto; il platino chiede molti mondi, oppure uno fuori dal comune.

## Limiti

- È un modello, non una previsione. Le grandezze non hanno unità reali.
- Le celle sono grandi: un branco sta in una cella, una valle in poche decine.
- Le misure piccola, grande e vasta non sono state tarate: usano i parametri della media. Nella piccola le popolazioni sono così ridotte che una forma può sparire per caso.
- Molti parametri sono scelti perché il mondo resti vivo e leggibile, non stimati da dati.
- Le società delle lepri usano schemi ricavati da studi su persone, molto semplificati. Non dicono nulla su popoli reali.
- Nel primo anno la popolazione dei villaggi di solito esplode, esaurisce l'erba e crolla. È un effetto dell'avvio, con mondi pieni di risorse e senza campi. Per gli esperimenti sulle società conviene partire dal secondo o terzo anno.
- Le specie possono estinguersi. Dove gli «arrivi dai margini» sono attivi piccoli gruppi le reintroducono; il laboratorio li spegne.
- Nel «Ponte di terra» gli arrivi sono spenti di proposito, altrimenti coprirebbero l'effetto del passaggio. Una fase glaciale può quindi svuotare la regione: in otto semi provati per sei anni è successo una volta.
- La geologia è accelerata moltissimo. Una catena che cresce in pochi anni serve a vedere il meccanismo, non a misurarlo.
- Togliere del tutto i richiami non cambia le popolazioni in modo misurabile ([verbale](verbali/richiami.md)). Le voci cambiano il destino di qualcuno, non i conteggi.
