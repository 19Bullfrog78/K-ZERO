# Controlli sui pacchetti dati (kzero controlla)

`kzero controlla <cartella>` controlla un pacchetto dati (spiegato in [formato-dati.md](formato-dati.md))
e scrive un resoconto in testo o in JSON (schema `controlla`, file
[schema/controlla.v6.schema.json](schema/controlla.v6.schema.json); le versioni 1, del K-007, 2, del K-008, 3, del K-009,
4, del K-010, e 5, del K-011 (la `natura` di ogni problema e gli errori del piano), non sono piu' prodotte; la 6, del K-017,
aggiunge `problemi_possibili_dei_turni`).

Ogni problema ha:
- un **livello**: **errore** (il dato e' sbagliato e va corretto) oppure **avviso** (il dato e' accettabile,
  ma manca qualcosa che servira' o c'e' qualcosa da guardare);
- un **codice fisso** `K-CTR-nnn`: non cambia mai e non viene mai riusato per un altro controllo;
- un **messaggio in italiano** sul caso preciso;
- la **posizione**: il file e il percorso JSON standard nel file (es. `/corse/3/passaggi/4` = il quinto
  passaggio della quarta corsa: si conta da 0). Per un file che non e' JSON valido, riga e colonna.
  Alcuni problemi riguardano tutto il pacchetto e non hanno posizione.

Come si legge il resoconto:
- prima gli errori, poi gli avvisi; ciascuno in ordine di file (nell'ordine del formato) e di posizione;
  stesso pacchetto = stesso resoconto, byte per byte;
- in fondo un **riepilogo**: aziende, luoghi, servizi, corse, mezzi, persone, turni, errori (quanti del piano degli
  orari, K-011), avvisi;
- prima del riepilogo, **quali dati personali e particolari contiene il pacchetto** (K-009): quanti valori di ogni
  classe, contati con le classi degli schemi, mai i valori stessi (es. "248 valori personali e 37 particolari"); file per
  file con `--includi-dati-personali`. Serve a sapere cosa e' coinvolto se il pacchetto va perso o finisce alla persona
  sbagliata (docs/sicurezza.md). In JSON e' il campo `dati_riservati_presenti`;
- **codice di uscita 0** se non ci sono errori (gli avvisi non bloccano), **1** se c'e' almeno un errore;
- prima si controlla la **forma** dei file (K-CTR-001 ... K-CTR-008, K-CTR-048, K-CTR-053, K-CTR-088 ... K-CTR-090 e, per la
  cassaforte, K-CTR-091 ... K-CTR-095): un
  file con un errore di forma non viene usato, e finche' c'e' un errore di forma i controlli sul **contenuto** (gli altri codici)
  non si fanno, perche' darebbero risultati falsati. Il resoconto lo dice;
- i messaggi seguono le **classi dei dati**: di base, al posto di un dato personale (es. il nome di una casa)
  c'e' il codice dell'elemento e i dati particolari non compaiono; si vedono con `--includi-dati-personali`
  e `--includi-dati-particolari`. Dal K-009 anche le posizioni, e i problemi sui dati sulla salute non si elencano uno
  per uno (sezione "Dati personali e particolari nei problemi", qui sotto);
- il programma non usa l'orologio: le date sono quelle del pacchetto. L'unica eccezione e' K-CTR-097 (data di
  conservazione della cassaforte passata, K-010);
- con un pacchetto chiuso nella cassaforte (K-010, docs/cassaforte.md) si controllano i dati che l'utente puo' aprire,
  uniti in memoria. Un controllo che ha bisogno di una classe che l'utente non puo' aprire (es. le persone a bordo senza i
  dati particolari, o i turni senza i dati personali delle assenze) non si fa: il resoconto lo elenca tra i **non
  verificati**, con la classe che serve (in JSON `non_verificato`), e non e' mai un risultato fatto su dati mancanti come se
  fossero completi. Il resoconto dice anche chi ha aperto la cassaforte e cosa ha potuto aprire (in JSON `cassaforte`).
  I parametri `--includi-dati-*` valgono solo entro i permessi dell'utente.

I testi dei messaggi stanno tutti in un unico catalogo (`src/api/controlli_catalogo.cpp`), separato dai
controlli: per tradurli in un'altra lingua basta tradurre il catalogo.

Esempio in testo (pacchetto demo con l'orario `16:08` scritto al posto di `12:07`, codice di uscita 1):

```
Controllo del pacchetto DEMO-2026 "Pacchetto dimostrativo K-Zero" (livello completo)
Errore K-CTR-017 (corse.json, /corse/3/passaggi/2): Nella corsa C-RM-1 (Ritorno mezzogiorno superiori e medie) l'orario 16:08 non sta tra quello del passaggio precedente (12:05) e quello del successivo (12:19): l'orario torna indietro.
Avviso K-CTR-035 (luoghi.json, /luoghi/5): Il luogo F-CASTELROVO-ALTO (Castelrovo, Alto) non ha le coordinate: serviranno al calcolo delle distanze.
Avviso K-CTR-043 (luoghi.json, /luoghi/17/trasbordo): Il punto di trasbordo L-TRASB-CROCE (Croce di Pradello, parcheggio) e' autorizzato solo a voce: manca il documento.
Avviso K-CTR-050 (mezzi.json, /mezzi/6/autorizzazioni_uso/0): L'autorizzazione del mezzo ALFA-05 (AA 105 AA) all'uso NCC (distrazione) scade il 2027-06-30, dentro il periodo del pacchetto: dopo quella data il mezzo non puo' fare i servizi che chiedono quell'uso.
Avviso K-CTR-078 (persone.json, /persone/1; il punto preciso con --includi-dati-particolari): Il turno T-PRIMO (Primo) e' scoperto il 2026-11-20: la persona prevista P-B non puo' farlo; il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari). Rimedio: un'assegnazione del singolo giorno.
Avviso K-CTR-050 (persone.json, /persone/2; il punto preciso con --includi-dati-personali): Un'abilitazione o un'autorizzazione della persona P-C scade dentro il periodo del pacchetto (dati personali: riservati).
Avviso K-CTR-078 (persone.json, /persone/2; il punto preciso con --includi-dati-particolari): Il turno T-SECONDO (Secondo) e' scoperto in 8 giorni tra il 2027-07-07 e il 2027-08-25 (i primi: 2027-07-07, 2027-07-14, 2027-07-21, 2027-07-28, 2027-08-04, 2027-08-11...): la persona prevista P-C non puo' farlo; il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari). Rimedio: un'assegnazione del singolo giorno.
Avviso K-CTR-082 (servizi_fissi.json, /servizi_fissi/2): Nel turno T-SCUOLA-1 (Scuola 1) la persona P-E guida il mezzo ALFA-07 (AA 107 AA), non il suo mezzo abituale (abbinamento preferito), dal 2026-10-19 al 2026-10-20 (2 giorni).
Avviso K-CTR-036: Il pacchetto non ha i tempi di sosta (file tempi_sosta.json): serviranno al calcolo.
Dati personali e particolari nel pacchetto: 248 valori personali e 37 particolari (file per file: --includi-dati-personali).
Riepilogo: 2 aziende, 23 luoghi, 9 servizi, 26 corse, 10 mezzi, 12 persone, 18 turni; 1 errore, 8 avvisi.
```

## Dati personali e particolari nei problemi (K-009)

Un problema puo' far capire un dato anche quando il suo messaggio e' filtrato: il codice K-CTR-047 dice da solo che
un passeggero ha bisogno dell'assistente, la posizione `/persone/2/abilitazioni/2` dice che si parla di una patente,
`assenze.json /assenze/2` dice che la persona e' assente. Per questo la regola vale per il problema intero, non solo
per il testo, ed e' uguale in testo e in JSON.

**Cosa rivela un problema.** Ogni controllo del catalogo dichiara cosa rivela in se' (che ci sia, il suo codice, il
messaggio di base): nessun dato personale ne' particolare, un dato **personale**, oppure un dato **particolare**
(salute); se serve, variante per variante del messaggio. Una prova controlla che tutti lo dichiarino e che la tabella
qui sotto coincida con il programma. Conta poi anche il dato in cui sta la posizione: un problema rivela il piu'
riservato tra cio' che dichiara il controllo e la **classe del dato in cui sta la sua posizione** (la piu' riservata
marcata lungo il percorso JSON, dagli schemi). Es. un codice inesistente (K-CTR-010) scritto tra le competenze richieste
da un servizio, che sono un dato particolare, rivela un dato particolare.

**Problemi sui dati particolari.** Di base non si elencano uno per uno: una riga sola, senza codice ne' posizione, con
quanti errori e quanti avvisi sono e il rimedio:

```
Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e nessun avviso. Per vederli: --includi-dati-particolari.
```

In JSON e' il campo `problemi_riservati` (`errori`, `avvisi`). Contano lo stesso: sono nel riepilogo, il codice di
uscita non cambia e `kzero giornata` resta bloccata se sono errori (K-ERR-018). Con `--includi-dati-particolari` si
elencano come gli altri.

**Posizioni.** Di base la posizione di un problema non entra mai in un dato personale o particolare: si ferma
all'**elemento comune piu' vicino** (es. la persona in persone.json, non la sua abilitazione; il gruppo o la fermata in
servizi.json, non le sue carrozzine). Un file di soli dati personali (oggi `assenze.json`, marcato tutto intero come
personale nel suo schema) non compare mai: un problema su un'assenza ha la posizione della persona assente in
persone.json (marcatura `x-kzero-titolare` dello schema); se la persona non si trova, la posizione non si mostra. La
regola si ricava dalle classi degli schemi (`x-kzero-classe`), non da un elenco di casi scritto a mano. Quando la
posizione e' ridotta, il testo lo dice ("il punto preciso con --includi-dati-personali") e in JSON c'e' il campo
`posizione_completa_con`; con quel parametro (o `--includi-dati-particolari`, secondo il dato) si vede la posizione
completa. Un campo non previsto dallo schema (es. un nome scritto male) prende la classe dell'elemento che lo contiene:
il nome di un campo non e' un dato. La stessa regola vale per le posizioni mostrate da `kzero giornata`; gli errori del
programma (K-ERR), che non hanno percorsi JSON, non nominano mai un file di soli dati personali.

Controlli che rivelano un dato personale o particolare (gli altri non ne rivelano nessuno; la loro posizione segue
comunque la regola qui sopra):

| Codice | Rivela | Quando | Cosa |
|---|---|---|---|
| K-CTR-007 | particolare | alcuni casi | che manchi un campo obbligatorio particolare, che puo' essere obbligatorio solo per alcuni valori di un altro dato particolare (es. la descrizione del tipo di un servizio "altro", che dice il tipo di servizio; K-014) |
| K-CTR-019 | personale | alcuni casi | il nome, la casa o una nota scritta a mano di una persona; il nome o la nota di un committente privato (K-012) |
| K-CTR-031 | particolare | alcuni casi | carrozzine e ausili piegati che non corrispondono ai passeggeri |
| K-CTR-047 | particolare | tutti i casi | l'assistente di cui ha bisogno un passeggero |
| K-CTR-050 | personale | alcuni casi | la scadenza di un'abilitazione o di un'autorizzazione di una persona |
| K-CTR-067 | personale | alcuni casi | assenza, disponibilita', abilitazione o autorizzazione scaduta di una persona |
| K-CTR-067 | particolare | alcuni casi | che il servizio chieda l'autorizzazione del committente o un uso del mezzo: li chiedono i dati per tipo di servizio (K-014) |
| K-CTR-068 | personale | tutti i casi | l'abilitazione o l'autorizzazione che una persona non ha |
| K-CTR-068 | particolare | alcuni casi | che il servizio chieda l'autorizzazione del committente: la chiede il regolamento per tipo di servizio (K-014) |
| K-CTR-069 | particolare | alcuni casi | gli usi del mezzo che il servizio chiede: li dicono i dati per tipo di servizio (K-014; succede sempre) |
| K-CTR-071 | particolare | tutti i casi | la competenza richiesta da un turno o da un servizio (puo' far capire chi viaggia) |
| K-CTR-072 | particolare | alcuni casi | che il vincolo di destinazione non ammetta il servizio, quando il vincolo nomina tipi di servizio (K-014) |
| K-CTR-076 | personale | tutti i casi | i ruoli di una persona |
| K-CTR-078 | personale | alcuni casi | assenza, disponibilita', abilitazione o autorizzazione scaduta di una persona |
| K-CTR-081 | personale | tutti i casi | le preferenze di una persona |
| K-CTR-094 | particolare | alcuni casi | che un elemento aveva dati particolari nella cassaforte |
| K-CTR-095 | particolare | alcuni casi | che un elemento ha un dato particolare nella cassaforte |
| K-CTR-104 | particolare | alcuni casi | per quante persone e in quali giorni si verifica in parte una regola di un regime che dipende dal tipo di servizio delle corse (K-013) |
| K-CTR-105 | personale | alcuni casi | la chiave del rientro di una persona |
| K-CTR-106 | personale | alcuni casi | una scelta sugli orari di una persona |
| K-CTR-107 | personale | tutti i casi | che una persona e' dipendente e nessuna legge sugli orari vale per lei |
| K-CTR-107 | particolare | alcuni casi | che nessuna legge sugli orari vale per la persona, quando una legge sugli orari dei dati dipende dal tipo di servizio delle corse (K-013) |
| K-CTR-108 | personale | tutti i casi | quale legge sugli orari vale per la persona (puo' dipendere dal suo rapporto) |
| K-CTR-108 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-109 | personale | tutti i casi | le giornate di lavoro di una persona (lavoro a chiamata) |
| K-CTR-109 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-110 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-110 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-111 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-111 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-112 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-112 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-113 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-113 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-114 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-114 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-115 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-115 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-116 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-116 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-117 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-117 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-118 | personale | tutti i casi | quale legge sugli orari vale per la persona e i suoi orari |
| K-CTR-118 | particolare | alcuni casi | che il regime valga (e come) per la persona, quando il regime dipende dal tipo di servizio delle corse (K-013): allora il problema si conta soltanto |
| K-CTR-119 | personale | tutti i casi | le ore massime del contratto della persona |
| K-CTR-119 | particolare | alcuni casi | il lavoro contato, quando lo contano regimi che dipendono dal tipo di servizio delle corse (K-013) |
| K-CTR-120 | personale | tutti i casi | le ore massime del contratto della persona |
| K-CTR-120 | particolare | alcuni casi | il lavoro contato, quando lo contano regimi che dipendono dal tipo di servizio delle corse (K-013) |
| K-CTR-121 | personale | tutti i casi | una scelta sugli orari dell'azienda o della persona e gli orari della persona |
| K-CTR-121 | particolare | alcuni casi | il lavoro contato per le scelte sul lavoro massimo, quando lo contano regimi che dipendono dal tipo di servizio delle corse (K-013) |
| K-CTR-122 | personale | tutti i casi | una scelta sugli orari dell'azienda o della persona e gli orari della persona |
| K-CTR-122 | particolare | alcuni casi | il lavoro contato per le scelte sul lavoro massimo, quando lo contano regimi che dipendono dal tipo di servizio delle corse (K-013) |
| K-CTR-123 | personale | tutti i casi | la chiave del rientro (anche della persona) e la giornata della persona |
| K-CTR-124 | personale | tutti i casi | la chiave del rientro (anche della persona) e la giornata della persona |
| K-CTR-125 | personale | tutti i casi | la chiave del rientro (anche della persona) e la giornata della persona |
| K-CTR-127 | personale | tutti i casi | quale regola sugli orari vale per la persona e i suoi orari |
| K-CTR-127 | particolare | alcuni casi | che il regime per scelta dipenda dal tipo di servizio: quello di legge ne dipende (K-013), oppure la scelta del tachigrafo viene anche dal tipo di servizio (la sua azienda o quella di un suo turno ne ha una; K-011 aggiunta 2): allora e' riservato tutto |
| K-CTR-128 | personale | tutti i casi | quale regola sugli orari vale per la persona e i suoi orari |
| K-CTR-128 | particolare | alcuni casi | che il regime per scelta dipenda dal tipo di servizio: quello di legge ne dipende (K-013), oppure la scelta del tachigrafo viene anche dal tipo di servizio (la sua azienda o quella di un suo turno ne ha una; K-011 aggiunta 2): allora e' riservato tutto |
| K-CTR-130 | personale | tutti i casi | quali regole varrebbero e per quante persone (dipende anche dal loro rapporto) |
| K-CTR-130 | particolare | alcuni casi | dove la legge varrebbe, quando il regime dipende dal tipo di servizio delle corse (K-013) |
| K-CTR-131 | particolare | tutti i casi | che la dichiarazione ci sia (c'e' solo dove l'esclusione e' da confermare: dice il tipo di servizio; K-011 aggiunta 2); il motivo e chi l'ha scritta solo con tutti e due i permessi |
| K-CTR-132 | particolare | alcuni casi | la scelta per il tipo di servizio della corsa; le scelte diverse tra i tipi di servizio della corsa (K-011 aggiunta 2); che la legge voglia il regime, quando il regime dipende dal tipo di servizio delle corse (K-013) |
| K-CTR-133 | particolare | alcuni casi | i tipi di servizio della corsa |
| K-CTR-134 | particolare | alcuni casi | dove la legge vale con certezza (la forzatura vale ma non cambia niente), quando il regime dipende dal tipo di servizio delle corse (K-013) |
| K-CTR-135 | particolare | tutti i casi | che la dichiarazione ci sia, come K-CTR-131 (K-011 aggiunta 2) |
| K-CTR-136 | personale | alcuni casi | che un testo comune contenga il nome (o una parola del nome) di una persona o di una casa, e quale (il codice); che un falso allarme sui nomi non spenga piu' niente (K-018) |
| K-CTR-136 | particolare | alcuni casi | lo stesso per una persona o una casa legata a un luogo sensibile (varianti 2 e 3): dice anche il legame con il luogo sensibile (K-018) |
| K-CTR-142 | personale | tutti i casi | che due utenti dell'elenco abbiano lo stesso nome nella stessa scuola, e quali (i codici, di base nascosti) (K-019) |
| K-CTR-150 | personale | tutti i casi | che un utente nuovo e uno uscito abbiano la stessa casa (e lo stesso nome o la stessa scuola), e quale sia l'uscito (K-019) |
| K-CTR-160 | particolare | alcuni casi | che una scheda si ferma per il tipo per scheda o per il numero dei disabili (K-024: varianti 48 due regole con tipi diversi, 49 numero dei disabili scritto male, 50 piu' disabili delle persone a bordo) |
| K-CTR-171 | particolare | alcuni casi | che su una corsa di una scheda manchi l'accompagnatore che il regolamento chiede per un tipo di servizio, di gruppo, di centro o un'esigenza (K-021; varianti 2, 3, 5 e 7; per un grado di scuola o per i posti resta comune) |
| K-CTR-177 | particolare | tutti i casi | che il numero dei disabili di una scheda non torna con il tipo del servizio (K-024: dice il tipo e il numero) |
| K-CTR-199 | particolare | tutti i casi | che una scheda sia attrezzata (serve la pedana: dice che a bordo c'e' qualcuno in carrozzina; K-028) |
| K-CTR-249 | particolare | tutti i casi | il numero dei disabili scritto sulla scheda servizio (K-043: lo confronta con le persone delle schede utente legate) |
| K-CTR-259 | personale | alcuni casi | che una persona, all'ora di una corsa annullata, sia assente o non disponibile, e perche' (variante 3; di base "chi fa il turno non c'e'"; K-048) |
| K-CTR-210 | personale | tutti i casi | che due persone delle schede persona abbiano lo stesso nome o nomi molto simili, e quali (i codici PT, di base nascosti; K-031). Il nome no: si legge solo con tutti e due i permessi |
| K-CTR-211 | particolare | tutti i casi | che una persona delle schede persona abbia un'eccezione alla consegna (dice che non puo' scendere da sola; K-031) |
| K-CTR-214 | particolare | alcuni casi | che una scheda persona abbia una deroga alla finestra del centro (variante 10: la deroga cambiata a mano non torna; K-032); che un punto per scendere fuori casa non abbia il documento, o che un'eccezione alla consegna rimandi a un punto (variante 13; K-033); che il motivo di un visto sull'ora manchi o sia vuoto (variante 17; K-037) |
| K-CTR-215 | personale | tutti i casi | che il nome scritto nel file del committente sia diverso da quello della persona, e quale persona (il codice PT; K-031) |
| K-CTR-220 | particolare | tutti i casi | che un orario della ditta, o l'ora della scheda servizio del legame (K-035; con la catena, della scheda B: K-039), fuori dalla regola del centro non abbia una deroga, o l'abbia avuta (deroga scaduta): la sua assenza direbbe che c'e' una deroga (K-032) |
| K-CTR-222 | particolare | tutti i casi | che una scheda persona abbia una deroga alla finestra del centro, con il suo periodo (K-032) |
| K-CTR-232 | personale | tutti i casi | che l'indirizzo scritto sulla scheda sia diverso da quello della casa della persona, e quale casa (il codice; K-033) |
| K-CTR-233 | particolare | tutti i casi | che una persona salga fuori casa senza il documento della famiglia (la sua assenza direbbe che c'e'; K-033) |
| K-CTR-234 | particolare | tutti i casi | che una persona salga fuori casa senza il documento che il regolamento chiede (K-033) |
| K-CTR-236 | particolare | tutti i casi | che una persona abbia un'eccezione alla consegna, con il suo periodo (K-033) |
| K-CTR-242 | particolare | tutti i casi | che una scheda persona voglia l'accompagnatore (K-034; dal K-038 anche sulla scheda B della catena, variante 1) |

Nei problemi degli orari (K-CTR-107 ... K-CTR-125) quale legge vale per la persona e' un dato personale quando la legge
dipende dal suo rapporto o dal suo contratto collettivo (es. la L. 138 vale per i dipendenti): allora la regola, la fonte
e i valori si vedono solo con `--includi-dati-personali`, e di base il messaggio dice "una regola sugli orari (dati
personali: riservati)". Per una legge che vale per tutti (es. il Reg. 561/2006, per chiunque guidi) la regola e i valori
si vedono sempre. Nei motivi di un avviso "da confermare" il rapporto e il contratto collettivo sono personali, il tipo
di servizio della corsa (e se la corsa e' un servizio occasionale) particolari: senza il loro parametro diventano "c'e' un motivo
riservato".

**Orari e tipo di servizio (K-013).** Il tipo di servizio di una corsa e' un dato particolare (rivela il servizio per
disabili), e una legge sugli orari che dipende dal tipo lo lascia capire: per quali corse e giorni vale, le sue violazioni, il
lavoro che conta. Quali regimi dipendono dal tipo lo dicono i dati, mai il nome: un regime con condizioni sul tipo di servizio
(`si_applica.tipi_servizio`), con `esclusioni`, con `servizi_occasionali`, che prende le condizioni sulla corsa da uno di
questi (`come_regime`) o che uno di questi esclude per alcune famiglie (`esclude`); il regime seguito per scelta dell'azienda
(tachigrafo) se ne dipende quello di legge o se la scelta viene anche dal tipo di servizio. Senza i dati particolari (per
permesso o per parametro) i problemi di quei regimi si contano soltanto, nella riga "Problemi sui dati particolari": K-CTR-104,
107 (nessuna legge vale, se una legge sugli orari dipende dal tipo), 108 ... 118, 127, 128, 130, 132 (OUT che non vale), 134
("vale ma non cambia niente"); e anche il contratto della persona e le scelte sul lavoro massimo (K-CTR-119 ... 122), se uno
di quei regimi conta il lavoro (il lavoro per il contratto e' il conteggio di quei regimi). Lo dice il nucleo problema per
problema, il catalogo dichiara per quali controlli puo' succedere e una prova controlla che coincidano. Gli altri regimi (es.
un contratto collettivo, il lavoro a chiamata) e le loro violazioni restano visibili come prima, entro i dati personali. La
prova per differenza (tests/test_unione.cpp) lo controlla su due pacchetti uguali tranne il tipo di un servizio, per ogni
coppia di tipi.

**Requisiti per tipo di servizio (K-014).** Fuori dagli orari il tipo di servizio decide alcuni requisiti dei turni, e un
problema che nasce da uno di questi lo lascia capire (es. "chiede l'autorizzazione del committente", che nel regolamento R-TN
vuol dire servizio per disabili). Quali requisiti dipendono dal tipo lo dicono i dati, mai il nome: gli usi dei mezzi per tipo
di servizio (regolamenti, `usi_dei_mezzi`; norme, `usi_per_servizio`), l'autorizzazione del committente per tipo (regolamenti,
`autorizzazione_del_committente`), il vincolo di destinazione di un mezzo che nomina tipi di servizio (`ammessi.tipi_servizio`)
e le condizioni dei regolamenti con tipi di servizio (oggi nessuna uscita le usa). Senza i dati particolari (per permesso o per
parametro) i problemi che nascono da questi requisiti si contano soltanto, nella riga "Problemi sui dati particolari":
K-CTR-068 quando manca l'autorizzazione del committente (non quando manca la patente per il mezzo), K-CTR-069, K-CTR-072 quando
il vincolo nomina tipi di servizio, K-CTR-067 quando su un'assegnazione del singolo giorno l'autorizzazione del committente e'
scaduta o l'autorizzazione all'uso del mezzo non vale. Lo dice il nucleo problema per problema, con lo stesso segno del K-013.

Un turno ricorrente puo' restare scoperto o senza mezzo per uno di questi requisiti (un'autorizzazione del committente scaduta,
un uso del mezzo autorizzato solo per una parte del periodo: K-CTR-078 e K-CTR-079). Scelta del supervisore (5/11): resta visibile che
il turno e' scoperto o senza mezzo, in quali giorni e con quale persona o mezzo previsti, perche' serve per lavorare; il perche'
no. Se il pacchetto ha almeno un requisito che dipende dal tipo, senza i dati particolari ogni K-CTR-078 e K-CTR-079 ha lo stesso
testo, senza il motivo, e la stessa posizione (la persona o il mezzo previsto, "il punto preciso con
--includi-dati-particolari"), anche per le cause che non dipendono dal tipo (assenza, disponibilita', patente scaduta, fermo,
prestito): un testo a parte solo per le cause del tipo direbbe proprio quello. Lo stesso turno scoperto per cause diverse
diventa un problema solo, con tutti i giorni. Esempio (il demo con S-LIN-B610 come servizio NCC: ALFA-05 ha l'uso NCC solo fino
al 2027-06-30):

```
Avviso K-CTR-079 (mezzi.json, /mezzi/6; il punto preciso con --includi-dati-particolari): Il turno T-PRIMO (Primo) e' senza mezzo in 44 giorni tra il 2027-07-01 e il 2027-08-31 (i primi: ...): il mezzo previsto ALFA-05 (AA 105 AA) non puo' farlo; il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari). Rimedio: un'assegnazione del singolo giorno con un altro mezzo.
```

Lo stesso testo in `kzero giornata` (motivo del turno scoperto o senza mezzo) e in `kzero ore` (i problemi della persona); per
chi non puo' aprire i dati particolari "il motivo non e' verificato". K-CTR-077 (nessun modo assegna il turno) e K-CTR-083
(mezzo da assegnare) restano come sono: dipendono solo da dati comuni (turni, rotazioni, servizi fissi, assegnazioni). Con i dati
particolari si vede tutto come prima. Anche un errore di forma lasciava capire il tipo: lo schema chiede la descrizione del tipo
solo ai servizi e ai gruppi "altro", quindi "manca il campo obbligatorio 'tipo_descrizione'" diceva "altro". Come per un valore
sbagliato conta la classe del campo, ricavata dallo schema: un campo obbligatorio particolare che manca e' la variante di
K-CTR-007 che rivela un dato particolare. La prova per differenza del K-014 (tests/test_unione.cpp) controlla tutto questo con i
requisiti veri del demo; il rischio che resta e' in docs/sicurezza.md. Un campo obbligatorio personale che manca (es. i ruoli
di una persona, l'inizio di un'assenza) non rivela un valore: resta la variante di base, con il suo messaggio (prova C9, K-017).

**Il piano senza i dati particolari (K-017).** Per chi apre i dati personali ma non quelli particolari il tipo dei servizi non e'
noto (mai "altro"): il piano dei turni dice cosa e' certo e cosa no (un fatto che dipende dal tipo si valuta per ogni tipo
possibile: uguale per tutti = certo, diverso = non verificato). I controlli dei turni sul piano del giorno (K-CTR-056, 063,
064, 067, 068, 069, 070, 072, 073, 074, 076, 078, 079, 081 ... 087) per lui si fanno: chiedono i dati personali, non piu'
quelli particolari. I problemi certi si vedono come per gli altri, con i testi del K-014 (di un turno scoperto o senza mezzo
il fatto, non il perche': K-CTR-078 variante 6 e K-CTR-079 variante 4, "il motivo non e' verificato"); un problema certo
puo' coprire solo una parte dei giorni (negli altri e' non verificato). Quelli che dipendono dal tipo (nati da un risultato del
piano non verificato, o da un requisito per tipo di servizio come nel K-014) sono **problemi possibili** (aggiunta 1): possono
esserci o no, e con i tipi veri anche nessuno; non sono problemi certi dei dati. Non si elencano e non sono nel riepilogo: si
contano soltanto, in una riga che c'e' sempre per quell'utente (anche con zero), e in JSON in `problemi_possibili_dei_turni`. Il
numero non e' un massimo: la somma su tutti i tipi puo' contare insieme problemi che con un tipo solo non ci sono insieme. Con
solo problemi possibili e nessuno certo il resoconto scrive "Nessun problema certo.". K-CTR-071 resta non verificato (le
competenze sono dati particolari), come i controlli degli orari. Esempio (il demo chiuso, utente con i soli dati personali):

```
Avviso K-CTR-078 (persone.json, /persone/1): Il turno T-PRIMO (Primo) e' scoperto il 2026-11-20: la persona prevista P-B non puo' farlo; il motivo non e' verificato (servono i dati particolari, che l'utente non puo' aprire). Rimedio: un'assegnazione del singolo giorno.
Controlli dei turni: si vedono i problemi certi. Ci sono anche problemi possibili (20 errori possibili e 5 avvisi possibili): dipendono dal tipo di servizio (dato particolare, che l'utente non puo' aprire) e possono esserci o no; con i tipi veri anche nessuno. Non sono problemi certi: non sono ne' tra i problemi ne' nel riepilogo.
```

Senza nessun problema possibile (es. un pacchetto senza requisiti per tipo di servizio):

```
Controlli dei turni: si vedono i problemi certi; nessun problema possibile (nessun loro risultato dipende dal tipo di servizio, dato particolare).
```

Una prova (tests/test_unione.cpp) confronta, su 375 pacchetti, i problemi di quell'utente con quelli di chi ha tutti i
permessi, giorno per giorno: ogni giorno di un problema mostrato e' un problema anche per chi ha tutti i permessi, e ognuno dei
suoi e' mostrato o contato tra i problemi possibili.

Non sono in questo catalogo (arriveranno con la verifica delle regole e con il calcolo): posti a bordo, attese massime
sulle corse, tempi per andare da un luogo all'altro tra due turni, km calcolati. I limiti di accesso dei luoghi confrontati con
i mezzi ci sono dal K-044 per le **schede servizio** (K-CTR-250); non ancora per le corse, i turni e i tratti di strada.

## Orari di lavoro (K-011)

I controlli sugli orari (K-CTR-101 ... K-CTR-126) guardano tutto il periodo del pacchetto, persona per persona: i turni
che fa ogni giorno (come in `kzero giornata`), le categorie di tempo di ogni minuto, le leggi e i contratti collettivi
che valgono (i regimi delle norme, docs/formato-dati.md), il contratto della persona, le scelte dell'azienda e della
persona, la chiave del rientro. Seguono il principio dell'arbitro:
- dove la legge e' **certa** vale come **errore** (es. lavoro effettivo oltre le 10 ore della L. 138 per un dipendente su
  una linea, K-CTR-110);
- dove una lettura della legge e' **incerta**, o non si sa se la legge vale (un rapporto, un tipo di servizio, un mezzo
  o un regime "da confermare", i km che mancano, le categorie presunte di aziende.json versione 1), il programma lo dice
  e non decide: un **avviso** "da confermare" (es. K-CTR-111) con i **motivi** ("E' un avviso perche' ..."). Ogni regola
  si valuta due volte: con le letture certe e i soli regimi certi, poi con le letture prudenti e anche i regimi da
  confermare. Violare la prima e' un errore; violare solo la seconda un avviso;
- dove mancano i dati il programma non dice mai "regolare": una regola che guarda fuori dal periodo del pacchetto (la
  prima e l'ultima settimana, le medie su 4 settimane o 4 mesi, il triennio delle giornate a chiamata) si verifica solo
  in parte (K-CTR-104); un dipendente senza nessuna legge sugli orari nei dati ha un avviso (K-CTR-107); un rientro senza
  le distanze si giudica solo quando e' certo (K-CTR-125).

Le scelte dell'azienda e della persona seguono i livelli del K-008: un limite rigido su un turno ricorrente e' un errore
(K-CTR-121), su un'assegnazione del singolo giorno un avviso (la scelta dell'utente vince), una preferenza un avviso
(K-CTR-122). La legge resta sempre sopra: una scelta piu' larga della legge si accetta con un avviso (K-CTR-106) e la
legge si controlla lo stesso. Lo stesso per la chiave del rientro (K-CTR-123, K-CTR-124).

**Errori del piano.** Le violazioni delle regole sugli orari (K-CTR-110, 113, 115, 117, 119, 121, 123) sono errori **del
piano**, non **dei dati**: in JSON il campo `natura` del problema e' `piano` e il riepilogo conta `errori_del_piano`. Come
ogni errore danno il codice di uscita 1, ma non bloccano `kzero giornata` e `kzero ore` (K-ERR-018 vale solo per gli
errori nei dati): servono proprio a vedere il piano per correggerlo (DECISIONI.md). Gli errori del piano del K-008 (es.
una persona in due turni insieme) restano errori nei dati.

Per un utente della cassaforte che non puo' aprire i dati personali o quelli particolari, i controlli sugli orari del
piano sono "non verificati" (le leggi che valgono dipendono dal rapporto e dal tipo di servizio, chi fa i turni dalle
assenze); senza i dati personali anche gli altri controlli sul piano del giorno, senza i soli dati particolari no (K-017, qui
sopra). Chi puo' aprire i dati particolari ma non li chiede
(`--includi-dati-particolari`) vede i problemi dei regimi che dipendono dal tipo di servizio solo contati (K-013, qui sopra).

## Controlli sui turni, giorno per giorno

I controlli sui turni (K-CTR-054 ... K-CTR-087) guardano ogni giorno del periodo del pacchetto: chi fa ogni
turno (assegnazione del singolo giorno, poi servizio fisso, poi rotazione: vince il piu' preciso), con quale
mezzo, con quali corse e attivita'. Seguono un principio unico:
- un dato che **contraddice** un altro dato, o che e' **sempre sbagliato** (un autista senza la patente per quel
  mezzo, un mezzo senza l'uso richiesto, una persona in due turni insieme) e' un **errore**;
- un **fatto con le date** (assenza, fuori dalla disponibilita', scadenza, fermo, distrazione o prestito non
  validi) che colpisce un turno **ricorrente** (rotazione, servizio fisso, mezzo scritto nel turno) e' un
  **avviso**: quel giorno il turno e' scoperto o senza mezzo, e il rimedio e' un'assegnazione del singolo giorno.
  Lo stesso fatto su un'**assegnazione del singolo giorno** e' un **errore** (K-CTR-067): l'utente ha scelto
  quel giorno preciso e i due dati si contraddicono;
- un turno che va contro un'**impostazione** o una **preferenza** e' un avviso; contro l'impostazione "fisso" o
  "mai" dell'azienda, su un turno ricorrente, e' un errore (la scelta dell'azienda vince); su un'assegnazione del
  singolo giorno torna un avviso (la scelta dell'utente vince);
- un piano **incompleto** (turno scoperto, corsa senza turno, mezzo da assegnare) e' un avviso.

**Problemi uguali in molti giorni.** Lo stesso problema nello stesso punto dei dati (stesso codice, stessa
posizione, stesso messaggio a parte i giorni) si scrive una volta sola, con i giorni raggruppati in periodi
di giorni consecutivi: "il 2026-10-22", "dal 2026-10-19 al 2026-10-23 (5 giorni)", "in 3 giorni (2026-10-12,
dal 2026-10-19 al 2026-10-20)"; se i periodi sono piu' di sei: "in N giorni tra il X e il Y (i primi: ...)".
In JSON il problema ha anche il campo `giorni`, con tutti i periodi (`dal`, `al`). La posizione e' scelta perche' resti la stessa nei
giorni diversi: la riga della rotazione, il servizio fisso, l'assegnazione, il fatto (assenza, fermo), oppure
il turno. Un turno scoperto tutti i giorni feriali di un anno e' quindi un solo avviso, non 261.

## Testi comuni: nomi e parole sulla salute (K-018)

I nomi, i codici e le note scritti da chi prepara i dati sono **dati comuni**: li vede chiunque, anche senza permessi e senza la
cassaforte (stanno nei file normali, in chiaro). Se dentro c'e' il nome di un passeggero o di un cliente privato (es. un servizio
"Matrimonio Rossi") o una parola che fa capire la salute (es. "Trasporto disabile scuola X", un calendario "HANDICAP"), la
cassaforte e i permessi non servono piu'. Tre avvisi lo dicono (solo avvisi: non bloccano niente):

- **K-CTR-136, nome di una persona o di una casa.** Le persone dei dati (personale, passeggeri, committenti privati) e le case
  (luoghi privati). Nome e cognome stanno in un campo solo: il programma non sa quale parola e' il cognome. Il **nome intero**
  (tutte le sue parole, una dopo l'altra in qualsiasi ordine, oppure attaccate in una parola sola, es. `ROSSIMARIO`; almeno 3
  lettere in tutto) in qualsiasi testo comune. **Una sola parola** del nome di una persona (almeno 3 lettere) solo nei testi
  delle cose di quella persona (sotto). Il messaggio dice il testo, dove sta (il campo e il codice dell'elemento) e il codice
  della persona o della casa; mai il nome come sta nei suoi dati.
- **K-CTR-137, parola sulla salute.** Un testo comune che contiene una parola o un'espressione degli elenchi delle parole sulla
  salute (parole intere, una dopo l'altra). Il messaggio dice quale parola e di quale elenco (la parola e' gia' nel testo, che e'
  comune). Gli elenchi sono dati, non stanno nel programma: uno per paese nelle norme (`norme.json` versione 4,
  `parole_sulla_salute`; nel demo N-IT: disabili, disabile, handicap, centro diurno, terapia, riabilitazione, GSH,
  individualizzato) e le parole in piu' di ogni azienda (`aziende.json` versione 4). Un testo di un'azienda si confronta con le
  parole delle norme che l'azienda segue e con le sue; un testo che non e' di un'azienda (es. un luogo pubblico, un calendario)
  con tutti gli elenchi del pacchetto. Senza elenchi (versioni vecchie) nessun avviso di questo tipo. Non si controllano: i
  file di regole pubbliche di un paese o di un territorio, con la fonte (norme e regolamenti, marcatura
  `x-kzero-regole-pubbliche` dei loro schemi; scelta del supervisore del 12/11: sono testi di legge e non parlano delle persone
  del pacchetto), e i testi di un luogo segnato sensibile e della scuola o del centro che sta li' (il loro nome pubblico si vede
  comunque).
- **K-CTR-138, luogo forse sensibile.** Un luogo pubblico non segnato sensibile con una parola degli elenchi nel nome (`nome` o
  `nomi_alternativi`, al posto di K-CTR-137 per quei campi): forse e' un luogo sensibile, da segnare con `"sensibile": true`. Un
  luogo segnato sensibile puo' avere quelle parole nel nome. Con `luoghi.json` della versione 1 (che non ha `sensibile`) l'avviso
  c'e' lo stesso, con la variante che dice di passare alla versione 2 per poterlo segnare: il rischio e' lo stesso.

**Quali testi.** Tutti i testi liberi di classe comune, ricavati dalle marcature degli schemi (`x-kzero-classe`, la stessa regola
delle classi di src/api/classi.hpp), non da un elenco scritto a mano: un campo che rimanda alla definizione `testo` o `nota` del
suo schema (nomi, codici esterni, note, motivi, descrizioni) e il codice di un elemento dove l'elemento e' definito (il campo
`codice` obbligatorio degli elementi di un elenco), non in ogni riferimento. Esclusi i valori a scelta fissa (enumerazioni), le
date, gli orari, i numeri, i codici di riferimento e ogni dato personale o particolare (quelli li protegge la cassaforte). I
campi controllati, ultima versione di ogni file (una prova li confronta con il programma):

<!-- campi dei testi comuni: inizio -->
| File | Campi |
|---|---|
| `pacchetto.json` | `aziende[].codice`, `aziende[].nome`, `falsi_allarmi[].motivo`, `nome`, `origine.nota` |
| `aziende.json` | `aziende[].attivita[].codice`, `aziende[].attivita[].nome`, `aziende[].attivita[].nota`, `aziende[].competenze[].codice`, `aziende[].competenze[].nome`, `aziende[].competenze[].nota`, `aziende[].finestre_centri[].nota`, `aziende[].modo_corse.corse[].nota`, `aziende[].modo_corse.nota`, `aziende[].modo_corse.per_tipo_servizio[].nota`, `aziende[].modo_corse.servizi[].nota`, `aziende[].nota`, `aziende[].scelte_orari[].nota`, `aziende[].speciali_esigenze[].nota`, `aziende[].speciali_esigenze[].riferimento`, `aziende[].tipi_assenza[].codice`, `aziende[].tipi_assenza[].nome`, `aziende[].tipi_assenza[].nota`, `aziende[].tipi_fermo[].codice`, `aziende[].tipi_fermo[].nome`, `aziende[].tipi_fermo[].nota` |
| `norme.json` | `norme[].abilitazioni[].codice`, `norme[].abilitazioni[].fonte.documento`, `norme[].abilitazioni[].fonte.punto`, `norme[].abilitazioni[].fonte.riferimenti`, `norme[].abilitazioni[].nome`, `norme[].abilitazioni[].nota`, `norme[].cambi_ora.fonte.documento`, `norme[].cambi_ora.fonte.punto`, `norme[].cambi_ora.fonte.riferimenti`, `norme[].codice`, `norme[].nome`, `norme[].nota`, `norme[].regimi[].casi_non_trattati[].fonte.documento`, `norme[].regimi[].casi_non_trattati[].fonte.punto`, `norme[].regimi[].casi_non_trattati[].fonte.riferimenti`, `norme[].regimi[].casi_non_trattati[].nota`, `norme[].regimi[].codice`, `norme[].regimi[].esclusioni[].fonte.documento`, `norme[].regimi[].esclusioni[].fonte.punto`, `norme[].regimi[].esclusioni[].fonte.riferimenti`, `norme[].regimi[].esclusioni[].nota`, `norme[].regimi[].estensione.fonte.documento`, `norme[].regimi[].estensione.fonte.punto`, `norme[].regimi[].estensione.fonte.riferimenti`, `norme[].regimi[].estensione.nota`, `norme[].regimi[].fonte.documento`, `norme[].regimi[].fonte.punto`, `norme[].regimi[].fonte.riferimenti`, `norme[].regimi[].guida_delle_corse_escluse.fonte.documento`, `norme[].regimi[].guida_delle_corse_escluse.fonte.punto`, `norme[].regimi[].guida_delle_corse_escluse.fonte.riferimenti`, `norme[].regimi[].guida_delle_corse_escluse.nota`, `norme[].regimi[].nome`, `norme[].regimi[].nota`, `norme[].regimi[].regole[].codice`, `norme[].regimi[].regole[].fonte.documento`, `norme[].regimi[].regole[].fonte.punto`, `norme[].regimi[].regole[].fonte.riferimenti`, `norme[].regimi[].regole[].nome_misura`, `norme[].regimi[].regole[].nota`, `norme[].regimi[].regole[].prudente.nome_misura`, `norme[].regimi[].regole[].prudente.nota`, `norme[].regimi[].regole[].straordinario.denuncia`, `norme[].regimi[].regole[].straordinario.ricorrente`, `norme[].regimi[].servizi_occasionali.fonte.documento`, `norme[].regimi[].servizi_occasionali.fonte.punto`, `norme[].regimi[].servizi_occasionali.fonte.riferimenti`, `norme[].regimi[].servizi_occasionali.nota`, `norme[].regimi[].si_applica.contratti_collettivi.certi[]`, `norme[].regimi[].si_applica.contratti_collettivi.da_confermare[]`, `norme[].requisiti_guida[].fonte.documento`, `norme[].requisiti_guida[].fonte.punto`, `norme[].requisiti_guida[].fonte.riferimenti`, `norme[].requisiti_guida[].nota`, `norme[].usi[].codice`, `norme[].usi[].fonte.documento`, `norme[].usi[].fonte.punto`, `norme[].usi[].fonte.riferimenti`, `norme[].usi[].nome`, `norme[].usi[].nota`, `norme[].usi_per_servizio[].fonte.documento`, `norme[].usi_per_servizio[].fonte.punto`, `norme[].usi_per_servizio[].fonte.riferimenti`, `norme[].usi_per_servizio[].nota` |
| `luoghi.json` | `luoghi[].codice`, `luoghi[].codici_esterni[].codice`, `luoghi[].codici_esterni[].sistema`, `luoghi[].codici_esterni[].tipo`, `luoghi[].comune`, `luoghi[].limiti_a_periodo[].divieti[].nota`, `luoghi[].limiti_accesso.divieti[].nota`, `luoghi[].nome`, `luoghi[].nomi_alternativi[]`, `luoghi[].nota`, `luoghi[].trasbordo.autorizzato_da`, `luoghi[].trasbordo.documento`, `luoghi[].trasbordo.nota`, `luoghi_privati[].codice` |
| `tratti.json` | `tratti[].codice`, `tratti[].limiti.divieti[].nota`, `tratti[].nome`, `tratti[].nota` |
| `regolamenti.json` | `regolamenti[].codice`, `regolamenti[].documento`, `regolamenti[].ente`, `regolamenti[].nota`, `regolamenti[].parametri.adulto_alla_discesa.fonte.documento`, `regolamenti[].parametri.adulto_alla_discesa.fonte.punto`, `regolamenti[].parametri.adulto_alla_discesa.fonte.riferimenti`, `regolamenti[].parametri.adulto_alla_discesa.nota`, `regolamenti[].parametri.alunni_minimi_per_servizio.fonte.documento`, `regolamenti[].parametri.alunni_minimi_per_servizio.fonte.punto`, `regolamenti[].parametri.alunni_minimi_per_servizio.fonte.riferimenti`, `regolamenti[].parametri.alunni_minimi_per_servizio.nota`, `regolamenti[].parametri.assistente_a_bordo.fonte.documento`, `regolamenti[].parametri.assistente_a_bordo.fonte.punto`, `regolamenti[].parametri.assistente_a_bordo.fonte.riferimenti`, `regolamenti[].parametri.assistente_a_bordo.nota`, `regolamenti[].parametri.attesa_massima_dopo_minuti.fonte.documento`, `regolamenti[].parametri.attesa_massima_dopo_minuti.fonte.punto`, `regolamenti[].parametri.attesa_massima_dopo_minuti.fonte.riferimenti`, `regolamenti[].parametri.attesa_massima_dopo_minuti.nota`, `regolamenti[].parametri.attesa_massima_prima_minuti.fonte.documento`, `regolamenti[].parametri.attesa_massima_prima_minuti.fonte.punto`, `regolamenti[].parametri.attesa_massima_prima_minuti.fonte.riferimenti`, `regolamenti[].parametri.attesa_massima_prima_minuti.nota`, `regolamenti[].parametri.attesa_massima_trasbordo_minuti.fonte.documento`, `regolamenti[].parametri.attesa_massima_trasbordo_minuti.fonte.punto`, `regolamenti[].parametri.attesa_massima_trasbordo_minuti.fonte.riferimenti`, `regolamenti[].parametri.attesa_massima_trasbordo_minuti.nota`, `regolamenti[].parametri.autorizzazione_del_committente.fonte.documento`, `regolamenti[].parametri.autorizzazione_del_committente.fonte.punto`, `regolamenti[].parametri.autorizzazione_del_committente.fonte.riferimenti`, `regolamenti[].parametri.autorizzazione_del_committente.nota`, `regolamenti[].parametri.combinazioni_vietate.fonte.documento`, `regolamenti[].parametri.combinazioni_vietate.fonte.punto`, `regolamenti[].parametri.combinazioni_vietate.fonte.riferimenti`, `regolamenti[].parametri.combinazioni_vietate.nota`, `regolamenti[].parametri.discesa_senza_adulto_con_autorizzazione.fonte.documento`, `regolamenti[].parametri.discesa_senza_adulto_con_autorizzazione.fonte.punto`, `regolamenti[].parametri.discesa_senza_adulto_con_autorizzazione.fonte.riferimenti`, `regolamenti[].parametri.discesa_senza_adulto_con_autorizzazione.nota`, `regolamenti[].parametri.distanza_massima_casa_fermata_m.fonte.documento`, `regolamenti[].parametri.distanza_massima_casa_fermata_m.fonte.punto`, `regolamenti[].parametri.distanza_massima_casa_fermata_m.fonte.riferimenti`, `regolamenti[].parametri.distanza_massima_casa_fermata_m.nota`, `regolamenti[].parametri.distanza_massima_fermata_scuola_m.fonte.documento`, `regolamenti[].parametri.distanza_massima_fermata_scuola_m.fonte.punto`, `regolamenti[].parametri.distanza_massima_fermata_scuola_m.fonte.riferimenti`, `regolamenti[].parametri.distanza_massima_fermata_scuola_m.nota`, `regolamenti[].parametri.distanza_minima_casa_scuola_m.fonte.documento`, `regolamenti[].parametri.distanza_minima_casa_scuola_m.fonte.punto`, `regolamenti[].parametri.distanza_minima_casa_scuola_m.fonte.riferimenti`, `regolamenti[].parametri.distanza_minima_casa_scuola_m.nota`, `regolamenti[].parametri.distanza_minima_tra_fermate_m.fonte.documento`, `regolamenti[].parametri.distanza_minima_tra_fermate_m.fonte.punto`, `regolamenti[].parametri.distanza_minima_tra_fermate_m.fonte.riferimenti`, `regolamenti[].parametri.distanza_minima_tra_fermate_m.nota`, `regolamenti[].parametri.durata_massima_a_bordo_minuti.fonte.documento`, `regolamenti[].parametri.durata_massima_a_bordo_minuti.fonte.punto`, `regolamenti[].parametri.durata_massima_a_bordo_minuti.fonte.riferimenti`, `regolamenti[].parametri.durata_massima_a_bordo_minuti.nota`, `regolamenti[].parametri.finestra_centri.fonte.documento`, `regolamenti[].parametri.finestra_centri.fonte.punto`, `regolamenti[].parametri.finestra_centri.fonte.riferimenti`, `regolamenti[].parametri.finestra_centri.nota`, `regolamenti[].parametri.passeggeri_in_piedi.fonte.documento`, `regolamenti[].parametri.passeggeri_in_piedi.fonte.punto`, `regolamenti[].parametri.passeggeri_in_piedi.fonte.riferimenti`, `regolamenti[].parametri.passeggeri_in_piedi.nota`, `regolamenti[].parametri.salita_fuori_casa.fonte.documento`, `regolamenti[].parametri.salita_fuori_casa.fonte.punto`, `regolamenti[].parametri.salita_fuori_casa.fonte.riferimenti`, `regolamenti[].parametri.salita_fuori_casa.nota`, `regolamenti[].parametri.usi_dei_mezzi.fonte.documento`, `regolamenti[].parametri.usi_dei_mezzi.fonte.punto`, `regolamenti[].parametri.usi_dei_mezzi.fonte.riferimenti`, `regolamenti[].parametri.usi_dei_mezzi.nota`, `regolamenti[].titolo` |
| `festivita.json` | `festivita[].codice`, `festivita[].date[].nome`, `festivita[].date[].nota`, `festivita[].fonte.documento`, `festivita[].fonte.punto`, `festivita[].fonte.riferimenti`, `festivita[].nome`, `festivita[].nota`, `festivita[].territorio` |
| `calendari.json` | `calendari[].codice`, `calendari[].codici_esterni[].codice`, `calendari[].codici_esterni[].sistema`, `calendari[].codici_esterni[].tipo`, `calendari[].nome`, `calendari[].nota`, `calendari[].sospensioni[].motivo` |
| `scuole.json` | `scuole[].codice`, `scuole[].codici_esterni[].codice`, `scuole[].codici_esterni[].sistema`, `scuole[].codici_esterni[].tipo`, `scuole[].nome`, `scuole[].nota`, `scuole[].orari[].attesa_concordata.accordo`, `scuole[].orari[].orari_autorizzati[].accordo`, `scuole[].tipo_centro.descrizione` |
| `committenti.json` | `committenti[].codice`, `committenti[].codici_esterni[].codice`, `committenti[].codici_esterni[].sistema`, `committenti[].codici_esterni[].tipo`, `committenti[].nome`, `committenti[].nota`, `committenti_privati[].codice`, `committenti_privati[].codici_esterni[].codice`, `committenti_privati[].codici_esterni[].sistema`, `committenti_privati[].codici_esterni[].tipo` |
| `contratti.json` | `contratti[].codice`, `contratti[].codici_esterni[].codice`, `contratti[].codici_esterni[].sistema`, `contratti[].codici_esterni[].tipo`, `contratti[].nome`, `contratti[].nota`, `contratti[].regole.categoria_riconosciuta` |
| `gruppi_servizi.json` | `gruppi_servizi[].codice`, `gruppi_servizi[].nome`, `gruppi_servizi[].nota` |
| `servizi.json` | `servizi[].codice`, `servizi[].codici_esterni[].codice`, `servizi[].codici_esterni[].sistema`, `servizi[].codici_esterni[].tipo`, `servizi[].domanda.gruppi[].codice`, `servizi[].domanda.gruppi[].nome`, `servizi[].domanda.gruppi[].passeggeri[].codice`, `servizi[].domanda.gruppi[].passeggeri[].stato.riferimento`, `servizi[].nome`, `servizi[].nota`, `servizi[].regole.categoria_riconosciuta` |
| `corse.json` | `corse[].codice`, `corse[].codici_esterni[].codice`, `corse[].codici_esterni[].sistema`, `corse[].codici_esterni[].tipo`, `corse[].coincidenze[].servizio_esterno`, `corse[].nome`, `corse[].nota`, `corse[].passaggi[].nota`, `corse[].passaggi[].trasbordi[].codice`, `corse[].testo_esposto` |
| `mezzi.json` | `mezzi[].alimentazione.descrizione`, `mezzi[].autorizzazioni_uso[].ente`, `mezzi[].autorizzazioni_uso[].prescrizioni`, `mezzi[].autorizzazioni_uso[].riferimento`, `mezzi[].codice`, `mezzi[].codici_esterni[].codice`, `mezzi[].codici_esterni[].sistema`, `mezzi[].codici_esterni[].tipo`, `mezzi[].nota`, `mezzi[].prestiti[].accordo`, `mezzi[].targa`, `mezzi[].vincolo_destinazione.fonte`, `mezzi[].vincolo_destinazione.nota` |
| `rimesse.json` | `rimesse[].codice`, `rimesse[].nota` |
| `tempi_sosta.json` | `tempi.nota` |
| `persone.json` | `persone[].codice`, `persone[].prestiti[].accordo` |
| `fermi.json` | `fermi[].nota` |
| `turni.json` | `tolti[].riferimento`, `turni[].chiusura.scritta.riferimento`, `turni[].codice`, `turni[].correzioni[].riferimento`, `turni[].nome`, `turni[].scritta.riferimento`, `turni[].versioni[].correzioni[].riferimento`, `turni[].versioni[].elementi[].nota`, `turni[].versioni[].nota`, `turni[].versioni[].scritta.riferimento` |
| `rotazioni.json` | `rotazioni[].codice`, `rotazioni[].nome` |
| `servizi_fissi.json` | `servizi_fissi[].codice` |
| `blocchi.json` | `blocchi[].codice`, `blocchi[].nota` |
| `profili_elenchi.json` | `profili[].codice`, `profili[].codici_esterni.sistema`, `profili[].codici_esterni.tipo_fermata`, `profili[].codici_esterni.tipo_scuola`, `profili[].nome`, `profili[].nota`, `profili[].periodi[].nome`, `profili[].tratte[].nome` |
| `elenco_utenti.json` | `elenchi[].utenti[].a_mano.aggiunto.riferimento`, `elenchi[].utenti[].a_mano.campi.casa.riferimento`, `elenchi[].utenti[].a_mano.campi.classe.riferimento`, `elenchi[].utenti[].a_mano.campi.fermata.riferimento`, `elenchi[].utenti[].a_mano.campi.fuori_elenco.riferimento`, `elenchi[].utenti[].a_mano.campi.nome.riferimento`, `elenchi[].utenti[].a_mano.campi.orari[].riferimento`, `elenchi[].utenti[].a_mano.campi.scuola.riferimento`, `elenchi[].utenti[].a_mano.campi.sezione.riferimento`, `elenchi[].utenti[].a_mano.campi.stato.riferimento`, `elenchi[].utenti[].a_mano.campi.tratte.prima[].altra_ditta`, `elenchi[].utenti[].a_mano.campi.tratte.riferimento`, `elenchi[].utenti[].a_mano.tolto.riferimento`, `elenchi[].utenti[].codice`, `elenchi[].utenti[].non_frequenta[].riferimento`, `elenchi[].utenti[].punti[].storia[].consenso`, `elenchi[].utenti[].punti[].storia[].regole[].scheda`, `elenchi[].utenti[].punti[].storia[].riferimento`, `elenchi[].utenti[].punti[].storia[].sostituita.riferimento`, `elenchi[].utenti[].sblocchi[].riferimento`, `elenchi[].utenti[].tratte[].altra_ditta` |
| `profili_schede.json` | `profili[].codice`, `profili[].codici_esterni.sistema`, `profili[].codici_esterni.tipo_calendario`, `profili[].codici_esterni.tipo_fermata`, `profili[].codici_esterni.tipo_nr`, `profili[].codici_esterni.tipo_scheda`, `profili[].codici_esterni.tipo_scuola`, `profili[].codici_esterni.tipo_servizio`, `profili[].nome`, `profili[].nota`, `profili[].regole_tipo[].codice` |
| `schede_servizi.json` | `schede[].codice`, `schede[].id`, `schede[].versioni[].riferimento`, `schede[].versioni[].scheda.cadenza`, `schede[].versioni[].scheda.calendario`, `schede[].versioni[].scheda.mezzo.aggiunte[].riferimento`, `schede[].versioni[].scheda.mezzo.scritto`, `schede[].versioni[].scheda.nr`, `schede[].versioni[].scheda.servizio`, `tolte[].id`, `tolte[].riferimento` |
| `stradari.json` | `stradari[].righe[].comune`, `stradari[].righe[].frazione`, `stradari[].righe[].nota`, `stradari[].righe[].via` |
| `schede_ditta.json` | `schede[].codice`, `schede[].legami[].riferimento`, `schede[].legami[].scheda`, `schede[].nome`, `schede[].origine.id`, `schede[].origine.riferimento`, `schede[].scelte[].riferimento`, `schede[].scelte[].scheda`, `schede[].versioni[].modifiche[].riferimento`, `schede[].versioni[].scheda.momento`, `schede[].versioni[].stati[].come`, `schede[].versioni[].stati[].riferimento`, `tolte[].riferimento` |
| `profili_schede_persona.json` | `profili[].codice`, `profili[].codici_esterni.sistema`, `profili[].codici_esterni.tipo_luogo`, `profili[].codici_esterni.tipo_scuola`, `profili[].nome` |
| `schede_persona.json` | `case[].riferimento`, `case[].sostituita.riferimento`, `decisioni[].riferimento`, `indirizzi_scritti[].riferimento`, `indirizzi_visti[].riferimento`, `legami[].storia[].accorciamenti[].riferimento`, `legami[].storia[].regole[].scheda_b.scheda_servizio`, `legami[].storia[].regole[].scheda_servizio`, `legami[].storia[].riferimento`, `legami[].storia[].sostituita.riferimento`, `legami[].storia[].tolta.riferimento`, `persone[].codice`, `persone[].nata.riferimento`, `punti[].accorciamenti[].riferimento`, `punti[].codice`, `punti[].riferimento`, `schede[].chi_fa[].ditte_committente[]`, `schede[].chi_fa[].nome`, `schede[].chi_fa[].riferimento`, `schede[].codice`, `schede[].numero`, `schede[].orari[].riferimento`, `schede[].versioni[].riferimento`, `schede[].versioni[].scheda.chi.nome`, `schede[].versioni[].scheda.ditte[].testo`, `schede[].visti_ora[].riferimento`, `schede[].visti_ora[].scheda_servizio`, `sospensioni[].codice`, `sospensioni[].riferimento`, `tolte[].riferimento` |
| `linee.json` | `corse[].codice`, `corse[].codici_esterni[].codice`, `corse[].codici_esterni[].sistema`, `corse[].codici_esterni[].tipo`, `corse[].correzioni[].riferimento`, `corse[].date_aggiunte[].motivo`, `corse[].date_aggiunte[].scritta.riferimento`, `corse[].deviazioni[].coincidenze[].servizio_esterno`, `corse[].deviazioni[].correzioni[].riferimento`, `corse[].deviazioni[].motivo`, `corse[].deviazioni[].nota`, `corse[].deviazioni[].scritta.riferimento`, `corse[].deviazioni[].testo_esposto`, `corse[].interruzioni[].conferma.da`, `corse[].interruzioni[].correzioni[].conferma_di_prima.da`, `corse[].interruzioni[].correzioni[].riferimento`, `corse[].interruzioni[].da_riorganizzare.riferimento`, `corse[].interruzioni[].motivo`, `corse[].interruzioni[].scritta.riferimento`, `corse[].nome`, `corse[].scritta.riferimento`, `corse[].versioni[].coincidenze[].servizio_esterno`, `corse[].versioni[].correzioni[].riferimento`, `corse[].versioni[].nota`, `corse[].versioni[].scritta.riferimento`, `corse[].versioni[].testo_esposto`, `linee[].codice`, `linee[].codici_esterni[].codice`, `linee[].codici_esterni[].sistema`, `linee[].codici_esterni[].tipo`, `linee[].correzioni[].riferimento`, `linee[].fine.riferimento`, `linee[].nome`, `linee[].scritta.riferimento`, `lotti[].codice`, `lotti[].correzioni[].riferimento`, `lotti[].nome`, `lotti[].nota`, `lotti[].scritta.riferimento`, `tolte[].riferimento` |
| `preavvisi.json` | `preavvisi[].correzioni[].riferimento`, `preavvisi[].motivo`, `preavvisi[].scritta.riferimento`, `tolti[].riferimento` |
| `giri.json` | `limiti[].giro.scheda`, `limiti[].nota`, `limiti[].riferimento`, `limiti[].servizio.numero`, `scelte[].giro.scheda`, `scelte[].riferimento` |
<!-- campi dei testi comuni: fine -->

Le parole si confrontano senza maiuscole ne' accenti, con la normalizzazione della ricerca dei luoghi (formato-dati.md, "Ricerca
dei luoghi"), poi divise agli spazi e dove una lettera e una cifra si toccano (`ROSSI2` e' `ROSSI` e `2`, come nel controllo del
deposito).

**Di quale azienda e' un testo** (per gli elenchi): dall'elemento dell'elenco principale del file e dai suoi riferimenti.
`pacchetto.json` (le aziende del manifesto), `aziende.json`, `contratti.json`, `mezzi.json`, `rimesse.json`, `persone.json` e
`turni.json`: l'azienda scritta nell'elemento; `servizi.json` e `gruppi_servizi.json`: l'azienda del contratto; `corse.json`:
quelle dei contratti dei suoi servizi; `rotazioni.json`: quelle delle persone delle righe; `servizi_fissi.json` e
`assegnazioni.json`: quella del turno; `fermi.json` e `blocchi.json`: quella del mezzo. Gli altri file (luoghi, tratti,
calendari, scuole, committenti, festivita', tempi di sosta, e il resto del manifesto) non sono di un'azienda: tutti gli elenchi.
Un riferimento che non si trova: tutti gli elenchi.

**Le cose di una persona** (dove basta una parola del nome):
- committente privato: il suo codice e i suoi codici esterni (`committenti_privati[]`); i suoi contratti (`contratti[]` con
  quel committente); i servizi di quei contratti e i loro gruppi di passeggeri (`servizi[]`, `servizi[].domanda.gruppi[]`); i
  gruppi di servizi di quei contratti (`gruppi_servizi[]`);
- passeggero: il suo codice (`servizi[].domanda.gruppi[].passeggeri[]`), il suo gruppo e il servizio del gruppo;
- persona del personale: il suo codice (`persone[]`), i suoi servizi fissi (`servizi_fissi[]`), i turni dei suoi servizi fissi e
  delle rotazioni in cui sta (tutti i turni di quelle rotazioni).
Il mandato chiedeva il codice solo per il committente; e' aggiunto anche per il passeggero e il personale (un codice
`P-ROSSI` e' il caso piu' semplice) e i servizi fissi della persona (sono suoi). Testi dell'elemento stesso, non degli elementi
con codice che contiene (es. il servizio, non gli altri gruppi). Le case: solo il nome intero.

**Chi lo vede** (K-CTR-136). Il controllo legge i nomi, dati personali; quelli di chi e' legato a un luogo sensibile stanno tra i
legati e si decifrano solo con tutti e due i permessi. Scelta del supervisore (12/11): il controllo richiede **tutti e due i
permessi**, per ogni nome: per chi ne ha uno solo e' "non verificato" (con un permesso solo non si possono correggere i dati,
`kzero esporta` e `kzero richiudi` vogliono tutti e due, e cosi' nessun avviso ne' falso allarme puo' far capire che un nome e'
di una persona legata). Cosa rivela, variante per variante: 0 e 1 (nome intero, parola del nome) **personale** (che il testo
contenga il nome di quella persona: di base al posto del codice "una persona o una casa dei dati", si vede con
`--includi-dati-personali`); 2 e 3 (le stesse per chi e' legato a un luogo sensibile) **particolare** (dicono anche il legame:
di base si contano soltanto, con `--includi-dati-particolari` si elencano, il codice sempre solo con i dati personali); 4 (falso
allarme che non spegne piu' niente) **personale** (dice che nessun nome e' piu' nel testo). K-CTR-137 e K-CTR-138 non leggono
dati personali: tutte le varianti **comuni**.

**Falsi allarmi** (`pacchetto.json` versione 3, `falsi_allarmi`, formato-dati.md). Chi scrive i dati puo' spegnere un avviso di
questi tre controlli per un testo preciso, con il motivo e la data (come la forzatura del K-011, senza dati personali: niente
"chi"): `controllo`, `file`, `campo` (come nella tabella sopra), `elemento` (il codice dell'elemento piu' vicino con un codice,
come nel messaggio) e `testo`, uguale carattere per carattere. Vale solo per quel controllo, quel campo, quell'elemento e quel
testo: se il testo cambia, l'avviso torna. Un falso allarme scritto che non spegne piu' niente ha un avviso, la variante
"falso allarme" del suo controllo (K-CTR-136 variante 4, K-CTR-137 variante 1, K-CTR-138 variante 2), con la riservatezza del
suo controllo. Il motivo e' un testo comune: entra anche lui nei controlli. Nel demo: la nota del blocco B-VAL-3 resta apposta
con il suo avviso (K-CTR-137), e un falso allarme spegne il nome alternativo del parcheggio dei pullman di Valfonda (K-CTR-138).

Esempio (il demo con il servizio S-MATRIMONIO chiamato "Matrimonio Rossi" e il committente privato CP-01 chiamato Rossi Marta,
prova `TestiLiberi.MatrimonioRossi`), con `--includi-dati-personali`:

```
Avviso K-CTR-136 (servizi.json, /servizi/9/nome): Il testo "Matrimonio Rossi" (servizi[].nome di S-MATRIMONIO) e' un testo delle cose del committente privato CP-01 e contiene una parola del suo nome (ROSSI). Il testo e' un dato comune: lo vede chiunque, anche senza permessi e senza la cassaforte. Scriverlo senza il nome; se e' un caso (es. una via con lo stesso nome), scrivere un falso allarme con il motivo (pacchetto.json, falsi_allarmi).
```

Di base: "...e' un testo delle cose di una persona o di una casa dei dati (quale: dati personali, riservati) e contiene una parola
del suo nome (riservata)...". Cosa non copre (nomi scritti male, soprannomi, sigle, numeri dei codici esterni): docs/sicurezza.md.

## Elenco utenti del committente (K-019)

L'elenco degli utenti che il committente manda nel suo file (oggi Excel) si legge con `kzero leggi-elenco` e un profilo di
lettura (formato-dati.md, `profili_elenchi.json` ed `elenco_utenti.json`). Due gruppi di controlli:

- **sui dati** (`kzero controlla`, e anche nell'uscita di `kzero leggi-elenco` per l'elenco nuovo del committente letto):
  K-CTR-139 ... K-CTR-147 e, dal K-020, K-CTR-153 ... K-CTR-155, piu' i controlli di sempre sui codici doppi (K-CTR-009: profili, elenchi per committente, utenti),
  sui riferimenti (K-CTR-010: committente, profilo, scuola, fermata, aziende delle ditte), sui periodi (K-CTR-012) e sul livello
  (K-CTR-019, variante 10: l'elenco sta solo nel livello "completo");
- **sulle righe del file letto** (solo nell'uscita di `kzero leggi-elenco`, con la riga e la colonna del file, mai il valore di
  una cella personale): K-CTR-148 ... K-CTR-152 e, dal K-020, K-CTR-156 ... K-CTR-159.

Varianti di K-CTR-148 (riga illeggibile): 0 cella con un errore di Excel o troppo lunga (oltre 2.000 caratteri) in una colonna
che serve; 1 nome, scuola o stato vuoti; 2 scuola che non e' una scuola del pacchetto (codici esterni del profilo); 3 scuola che
vale per piu' scuole del pacchetto; 4 stato che non e' una delle parole del profilo; 5 percorsi in una forma che il profilo non
conosce (testo prima della prima tratta, ditta vuota); 6 percorsi con la stessa tratta due volte; 7 orari in una forma che il
profilo non conosce; 8 sigla di tratta sconosciuta; 9 sigla di giorno sconosciuta; 10 sigla di periodo sconosciuta; 11 ora
scritta male o che non esiste (oltre 23:59); 12 data che non esiste (es. 31/04, o 29/02 in un anno non bisestile); 13 periodo
che finisce prima di cominciare; 14 classe che non e' un numero da 0 a 20; 15 nome e scuola di due utenti gia' nell'elenco
(K-CTR-142, anche con il nome o la scuola di prima di una correzione a mano, K-020). Una riga si ferma al primo motivo trovato, nell'ordine dei campi: nome, scuola, stato, casa, classe, sezione,
percorsi, orari, fermata.

**Modifiche a mano (K-020).** Le novita' che il committente manda per mail si scrivono a mano (formato-dati.md, "Modifiche a mano
dell'elenco"). Lo stato che resta nell'elenco finche' un file non lo risolve si vede anche in `kzero controlla`: K-CTR-153 (campo
cambiato a mano non ancora confermato, o utente rimesso nell'elenco), K-CTR-154 (aggiunto a mano), K-CTR-155 (tolto a mano). Alla
lettura del file (solo nell'uscita di `kzero leggi-elenco`): K-CTR-156 (il file ha ancora il valore di prima: resta il valore a
mano), K-CTR-157 (un terzo valore: vince il file), K-CTR-158 (aggiunto a mano, ora nel file: vale il file), K-CTR-159 (tolto a mano
e ancora nel file); la conferma (file uguale al valore a mano) non e' un avviso: l'uscita la dice accanto all'utente. Tutti dati
comuni: il campo, il riferimento, la data, il codice dell'utente; mai il valore.

**Le colonne che il profilo non nomina** non si leggono e non si salvano mai (es. telefoni, codice fiscale, note dell'ufficio):
il formato non ha posto per loro. Colori e formattazione delle celle (righe gialle, note in rosso) non sono dati e si ignorano.

## Schede dei servizi (K-021)

Le schede dei servizi del committente, copiate nel modello di K-Zero, si leggono con `kzero leggi-schede` e un profilo
(formato-dati.md, `profili_schede.json` e `schede_servizi.json`). Due gruppi di controlli:

- **sulle schede lette** (solo nell'uscita di `kzero leggi-schede`, con il Nr della scheda, il foglio, la riga e la colonna, mai il
  valore di una cella): K-CTR-160 (la scheda non si legge e si ferma; le altre vanno avanti), K-CTR-161 (riga senza la sua
  scheda), K-CTR-162 (attivazione prima della presa in carico senza una scelta: ferma), e gli avvisi K-CTR-163 (Tot Giorni diverso
  dai giorni del calendario: la scheda va avanti), K-CTR-164 (date elencate fuori dai giorni segnati o dal calendario), K-CTR-165
  (scheda nuova con un ID gia' visto, modifica con un ID mai visto), K-CTR-166 (scheda finita prima della presa in carico),
  K-CTR-167 (stesso ID con un Nr diverso), K-CTR-168 (versione nuova da una data prima della presa in carico: quante giornate
  cambiano e quali versioni si tolgono), K-CTR-176 (K-023: la corsa finisce o comincia a un punto di trasbordo senza passare dalla
  sua scuola, coincidenza), K-CTR-177 (K-024: il numero dei disabili che non torna con il tipo scelto), K-CTR-179 (K-025: la scheda e'
  uguale a una versione di prima, non all'ultima: forse il file e' vecchio), K-CTR-180 (K-026: il mezzo della scheda non riconosciuto, o
  in prestito solo per una parte dei giorni; varianti 0-4). **Dal K-025 le schede uguali all'ultima versione** (il
  committente manda ogni volta il file intero) si riconoscono subito dopo gli errori della riga e il controllo dell'altro contratto,
  prima di tutto quello che dipende dalla data: nessuno di questi controlli le riguarda (niente K-CTR-162, niente varianti 38, 39, 47,
  nessun avviso della lettura); K-CTR-165 solo sulle schede che diventano davvero una scheda nuova o una versione nuova. Il riepilogo
  dice quante sono le uguali e che i loro avvisi stanno in `kzero controlla`. Nell'uscita della lettura anche K-CTR-169 e K-CTR-171 del
  registro, solo per le schede scritte da quella lettura (le uguali non li ripetono; una sovrapposizione con una scheda scritta si
  vede). **Dal K-026 una scheda uguale puo' avere il mezzo aggiunto alla copia dell'ultima versione** (la copia non lo aveva, o non aveva un
  mezzo riconosciuto, e il file lo da'; mai un testo diverso, che e' una versione nuova): per lei la lettura da' gli avvisi del mezzo
  (K-CTR-180) e K-CTR-171, come per le schede scritte;
- **sul registro** (anche in `kzero controlla`): K-CTR-169 (schede dello stesso servizio con periodi che si sovrappongono),
  K-CTR-170 (servizio, gruppo, corsa o calendario di una scheda non piu' quelli che la scheda da', o mancanti), K-CTR-171
  (accompagnatore che manca su una corsa di una scheda), K-CTR-172 (pezzo di una corsa di una scheda con i km non noti), K-CTR-173
  (profilo ambiguo; dal K-024 anche la stessa parola in due regole del tipo della stessa colonna, variante 6), K-CTR-174 (registro
  incoerente), K-CTR-177 (K-024: il numero dei disabili della copia di ogni versione con il tipo del suo servizio), K-CTR-178 (K-024, solo
  in `kzero controlla`: un profilo alla versione 1 o 2, il cui tipo e' un dato comune), K-CTR-180 (K-026: il mezzo della scheda su ogni
  versione, con il pacchetto di oggi e il periodo di oggi della versione: non riconosciuto alla lettura, che oggi si riconoscerebbe, non
  piu' nel pacchetto, senza prestito o con un prestito che copre solo una parte dei giorni; varianti 5-9, un avviso per scheda quando piu'
  versioni danno lo stesso risultato), piu' i controlli di sempre sui codici doppi
  (K-CTR-009, anche i codici delle regole del tipo di un profilo) e sui riferimenti (K-CTR-010). **Dal K-025 anche gli avvisi che
  descrivono il pacchetto**, su ogni versione di ogni scheda (cosi' rileggendo il file non si perde niente): K-CTR-163 (Tot Giorni nel
  periodo della scheda, attivazione-disattivazione, con il calendario di base del pacchetto di oggi: un calendario cambiato dopo la
  lettura da' l'avviso, o lo toglie), K-CTR-164 (date elencate), K-CTR-176 (coincidenza; varianti 8 e 9: il punto non e' piu' un punto
  di trasbordo autorizzato, la coincidenza non vale). Niente 163 e 164 senza il calendario di base, niente 176 senza la scuola o il punto
  (c'e' K-CTR-010: sarebbero falsi). Con le varianti di `kzero controlla` (163: 2 e 3; 164: 1; 176: 4-9; 177: 3-5), che dicono la
  versione; **un avviso per scheda quando piu' versioni danno lo stesso risultato** (stesso controllo, variante e numeri), sulla piu'
  recente, con le versioni ("versioni 1, 2"); risultati diversi restano separati.

La domanda del gruppo fatto da una scheda ha ogni luogo una volta sola (K-022): una scheda con due giri passa due volte dalla stessa
scuola, e le persone dei due passaggi si sommano in una voce. Un pacchetto scritto a mano con lo stesso luogo due volte nella domanda
di un gruppo ha l'avviso di pulizia K-CTR-175 (unire le voci); i confronti per luogo con le corse (K-CTR-042) e con i passeggeri
(K-CTR-031) sommano le voci dello stesso luogo, e non danno problemi falsi.

Varianti di K-CTR-160 (la scheda si ferma), nell'ordine in cui si controllano: 0 cella con un errore di Excel o troppo lunga; 1 cella
vuota che serve; 2 Nr ripetuto nel foglio delle schede; 3 ID ripetuto nel file; 4 verso e momento sconosciuti; 5 scuola sconosciuta;
6 scuola ambigua; 7 data scritta male; 8 disattivazione prima dell'attivazione; 9 casella con una parola che non e' un segno; 10
cadenza a giorni segnati senza X; 11 numero scritto male; 12 orario scritto male; 13 calendario sconosciuto; 14 calendario ambiguo;
15 cadenza che il profilo non conosce (mai trattata come "Sempre"); 16 parola nuova/modifica sconosciuta; 17 punto di raccolta
sconosciuto; 18 punto di raccolta ambiguo; 19 punto e casa insieme, o nessuno dei due; 20 casa che non e' una casa porta a porta;
21 la parola dell'accompagnatore dentro il punto di raccolta; 22 parola dell'accompagnatore sconosciuta; 23 accompagnatore che sale
(o scende) dove St. Car. (o St. Scar.) e' 0; 24 accompagnatore che scende prima di salire, o sale due volte; 25 accompagnatore
ancora a bordo alla fine; 26 orario che torna indietro; 27 scendono piu' persone di quelle a bordo; 28 salgono diverso da Totali
alunni; 29 scendono diverso da Totali alunni; 30 km pieni diversi da Tot Km Carico; 31 km vuoti diversi da Tot Km Vuoto; 32 scuola
della scheda senza la sua riga (tranne la coincidenza del K-023, con l'avviso K-CTR-176); 33 riga in una scuola che non e' della scheda; 34 data elencata fuori dal periodo; 35 cadenza a date
elencate senza date; 36 meno di due righe; 37 due righe di fila nello stesso luogo alla stessa ora con km sulla seconda; 38 data
scelta prima dell'attivazione; 39 data scelta dopo la disattivazione; 40 stesso ID gia' nel registro con un altro contratto o
committente; 41 accompagnatore che sale e scende nello stesso passaggio; 42 una casa in un pacchetto "solo numeri"; dal K-023, nel
foglio delle interruzioni (dopo le date elencate, prima delle fermate; una data scritta male o vuota e' la variante 7 o 1): 43
interruzione che finisce prima di cominciare; 44 interruzione che esce dal periodo della scheda (anche di un giorno); 45 interruzioni
che si sovrappongono (anche due righe uguali); 46 interruzione con dentro una data elencata; 47 (dopo la scelta della data) versione
nuova senza nessun giorno di servizio, o versione di prima che, accorciata, resterebbe senza giorni (niente e' scritto: `kzero
controlla` darebbe poi K-CTR-015); dal K-024, particolari (senza il permesso si contano soltanto): 49 numero dei disabili scritto male
(non intero, negativo, testo, cella illeggibile; nell'intestazione, dopo Totali alunni), 50 piu' disabili delle persone a bordo (Totali
alunni, accompagnatore escluso; dopo i totali e i km), 48 due regole del tipo del profilo che scattano sulla stessa scheda con tipi diversi
(per ultima: le regole si guardano sulla scheda letta tutta; il messaggio dice i codici delle regole, mai i tipi); dal K-029, 51 l'ID della
scheda e' il codice di una scheda della ditta (`SD-000001`): nei punti e nei giri l'ID dice la scheda, e due schede con lo stesso ID non
si distinguerebbero.

**K-CTR-171** usa la regola che il regolamento del contratto ha gia' nei dati (`assistente_a_bordo`, con le sue condizioni e la sua
fonte; nel demo R-TN: infanzia sui mezzi con piu' di 8 posti per i passeggeri, testo unico 1.C1.9): se in un tratto con qualcuno a
bordo vale una condizione e l'assistente non e' a bordo, un avviso con la corsa, la scheda, il primo tratto e la fonte. Con piu'
scuole valgono i gradi di tutte (prudente). Una condizione con i posti non si decide senza il mezzo: l'avviso lo dice. **Dal K-026 con il
mezzo della scheda** (la targa scritta dal committente, riconosciuta e ancora nel pacchetto) la condizione con i posti si decide con i posti
di quel mezzo: piu' posti della soglia, l'avviso con il mezzo e i suoi posti (variante 4, o 5 con una condizione sul tipo); uguali o meno,
quella condizione non vale. Con il mezzo scritto ma non riconosciuto (o non piu' nel pacchetto), l'avviso dice che dipende dal mezzo e che
quello della scheda non e' riconosciuto (variante 6, o 7). Senza il mezzo scritto come prima (variante 1, o 3). Il mezzo della scheda non e'
il mezzo del turno: il controllo con il mezzo del turno verra' con la fotografia dei giri. Senza il
parametro nel regolamento nessun avviso (nessun valore nel programma). Solo per le corse fatte da una scheda: il servizio va fatto
comunque con l'accompagnatore, e la scheda non si ferma. Richiede i dati particolari (le condizioni possono dipendere dal tipo).

## Punti degli utenti e confronto con le schede (K-027)

Per ogni utente dell'elenco e ogni tratta della nostra azienda, i **punti** dicono su quale scheda e a quale **passaggio** (il luogo e la
volta: una scheda puo' passare due volte dallo stesso luogo) sale all'andata o scende al ritorno, da quando, chi l'ha deciso
(formato-dati.md, "Punti degli utenti"). K-Zero propone (`kzero proponi-punti`), una persona conferma (`kzero conferma-punti`) o scrive a
mano (`kzero assegna-punto`); mai un punto senza conferma. Il confronto con le schede (in `kzero controlla` e, giorno per giorno, in `kzero
confronta-schede`) conta, per ogni versione di scheda e ogni giorno in cui gira, chi sale e chi scende a ogni passaggio: gli utenti nel
piano con un punto valido quel giorno, che quel giorno viaggiano la tratta (dai loro orari, nei giorni di scuola), attivi o sospesi con uno
sblocco che vale quel giorno, e non "non frequenta". All'andata scendono alla prima scuola dopo il passaggio (la loro), al ritorno salgono
all'ultima prima: cosi' le discese a ogni scuola (scuola di scarico) si confrontano con chi va in quella scuola, senza mai dividere i St.
Car. tra le scuole. I numeri della scheda sono quelli senza l'accompagnatore (dove lo dice la sua colonna). **Nessuna correzione
automatica**: ne' della scheda, ne' dell'elenco, ne' dei punti.

Gli avvisi (tutti dati comuni: codici degli utenti, schede, luoghi, giorni; mai un nome), con i giorni raggruppati come K-CTR-078:
- **K-CTR-183** (in testa: "grave", ha diritto): un utente attivo (variante 0) o sospeso sbloccato (1) senza punto nei giorni in cui viaggia;
  variante 2: senza orari e senza nessun punto per la tratta (i giorni non si sanno, D4 dell'arbitro);
- **K-CTR-181** (uno per versione): i numeri della scheda diversi dagli utenti con il punto, ai passaggi (variante 0) o alla scuola di
  scarico (1), con il primo e il rimando a `kzero confronta-schede`; **K-CTR-182**: un passaggio con salite (andata) o discese (ritorno)
  sulla scheda e nessun utente con il punto li'. Dal K-034 contano anche le persone legate e dal K-042 la persona della catena sulla scheda B
  (sale al trasbordo e scende al centro, al ritorno il contrario): dove la B la scrive al trasbordo K-CTR-182 non esce per lei, dove non la
  scrive esce K-CTR-181. La variante 1 di K-CTR-181 (la scuola di scarico) solo dove scendono (al ritorno salgono) utenti dell'elenco per
  quella scuola: le persone legate, anche della catena, contano nella variante 0 (D3 dell'arbitro, K-042);
- **K-CTR-184**: il punto non vale quel giorno: il passaggio non c'e' nella versione in vigore (0), la scheda quel giorno non gira (1), non ha
  una versione in vigore (2), non e' nel registro (3); **K-CTR-185**: il luogo del punto c'e' un numero diverso di volte rispetto alla
  versione su cui si e' confermato (0), o quella versione non c'e' piu' (1): forse un altro passaggio, **mai riagganciato** (D2), non
  contato;
- **K-CTR-186**: un sospeso con un punto e senza sblocco quel giorno (non contato); **K-CTR-187**: una doppia tratta (luoghi diversi) senza
  il consenso del committente; **K-CTR-188**: un punto incoerente (scheda di un altro committente, di un'altra azienda, del verso opposto,
  che non porta alla sua scuola; variante 4: la coincidenza del K-023, contato al punto di trasbordo, il proseguimento non e' controllato);
- **K-CTR-189**: i giorni non si sanno: senza orari per la tratta (0), nessuna scheda del committente passa dalla sua scuola (1);
- **K-CTR-190** (errore): lo stradario incoerente (riga ripetuta, scuola e grado insieme, due stradari per un'azienda, il punto in una casa,
  civici rovesciati); i riferimenti dello stradario e dei punti con K-CTR-010, i periodi rovesciati con K-CTR-012, l'elenco incoerente con
  K-CTR-140 (varianti 5-10: tratta che il profilo non ha, punti della stessa tratta due volte, storia non in ordine, sblocchi o periodi "non
  viaggia" che si sovrappongono, due regole con lo stesso passaggio negli stessi giorni).

I giorni in cui un utente viaggia una tratta vengono dai suoi orari (giorno della settimana e date), solo nei **giorni di scuola**: i giorni
in cui vale almeno uno dei calendari di base delle schede della sua scuola (la parola che il committente scrive sulla scheda, es.
SCOLASTICO; D4): cosi' le feste non danno avvisi falsi. Senza orari per la tratta i giorni non si sanno: nel confronto conta in tutti i giorni
in cui gira la scheda del suo punto, e "senza punto" dice solo se manca del tutto (mai giorni inventati).

## Posti liberi per giro (K-028)

Per ogni scheda, versione, **giro**, giorno della settimana e periodo K-Zero conta chi e' a bordo e quanti posti restano liberi
(formato-dati.md, "Posti liberi per giro"): in `kzero controlla` (il periodo del pacchetto) e nel resoconto `kzero posti-liberi`. Il giro
finisce (andata) allo scarico a scuola se dopo salgono altri alunni, e comincia (ritorno) al carico a scuola dopo delle discese; **mai "a
bordo 0 = giro finito"**: chi resta a bordo (l'accompagnatore, chi va piu' avanti, chi viene da altre schede) occupa posti anche nel giro
dopo. A bordo e' il massimo sui tratti del giro, secondo la scheda e secondo i punti degli utenti (K-027); i posti sono quelli del mezzo
della scheda (riconosciuto dalla targa), il limite dell'azienda (`giri.json`) e' un dato; per la Provincia vale il numero piu' prudente.
**Mai una scelta automatica**: le strade le sceglie una persona (`kzero scelta-giro`), e la scheda non cambia mai.

Gli avvisi (dati comuni, tranne K-CTR-199), con i giorni raggruppati come K-CTR-078:
- **K-CTR-191**: i giri della scheda: numeri che non tornano, un giro solo con i Totali alunni (0); un giro senza scarico a scuola (1);
- **K-CTR-192** (una per versione): posti non calcolabili: il mezzo della scheda non scritto (0), non riconosciuto (1), non piu' nel
  pacchetto (2); **K-CTR-193**: a bordo forse incompleto (altre schede della stessa azienda negli stessi orari senza mezzo riconosciuto);
- **K-CTR-194**: chi ha diritto e' oltre il limite ma entro i posti del mezzo: da decidere, con le tre strade (0), o deciso (1);
  **K-CTR-195** ("grave"): oltre i posti del mezzo, due strade (0), deciso (1), la scelta "per ora salgono tutti" che non vale (2);
  **K-CTR-196**: con gli sbloccati e le doppie si va oltre il limite: salgono solo sugli avanzi, con i codici (0), o deciso (1);
- **K-CTR-197** (errore): limiti e scelte incoerenti; **K-CTR-198**: limite o scelta di un giro che in una versione non vale (mai
  riagganciato); **K-CTR-199** (particolare): scheda attrezzata, le carrozzine non sono contate (dal K-042 anche quella della persona della
  catena sulla scheda B); **K-CTR-200**: la coincidenza del K-023 non contata dalla scheda che prosegue (contata tra le altre schede), o
  nessuna scheda che prosegue; dal K-042 senza le persone della catena, contate sulla scheda B dal loro legame (la regola contro il doppio,
  sotto nella tabella e in DECISIONI.md).

## Schede della ditta (K-029)

Le schede che la ditta scrive a mano (formato-dati.md, "schede_ditta.json"): conta nei conti solo una versione **accettata**, dal giorno da cui
vale; la scheda del committente legata (il legame lo scrive una persona) esce dai conti in quei giorni e non cambia mai. **Mai due schede
legate contate negli stessi giorni, mai una scelta automatica.** Gli avvisi e gli errori (dati comuni):
- **K-CTR-201** (avviso): due schede legate negli stessi giorni, da decidere. Variante 0: una versione della scheda del committente che nessuna
  scelta esplicita conosceva (letta dopo con `kzero leggi-schede`) vale in giorni in cui la scheda della ditta conta: conta la scheda della
  ditta, gia' in vigore, e la versione del committente resta fuori finche' una persona sceglie (`kzero quale-vale`); anche nell'uscita di
  `kzero leggi-schede`. Variante 1: e' stato scelto che valga la scheda del committente, ma la scheda resta fuori perche' un'altra scheda
  della ditta ne prende ancora il posto (un giro diviso in due schede della ditta, e solo una esce);
- **K-CTR-202** (errore): `schede_ditta.json` incoerente (lo scrivono i comandi: cambiato a mano). Varianti: 0 un passaggio di stato non
  ammesso (o la versione non comincia in bozza); 1 la data di uno stato prima di quella dello stato di prima; 2 una versione accettata
  senza il giorno da cui vale dentro il suo periodo, o che conta fuori dal periodo, o una non accettata che conta; 3 piu' di una versione
  aperta; 4 due versioni accettate che contano negli stessi giorni; 5 un legame non ammesso (con un'altra scheda della ditta, un altro
  committente, un'altra azienda o l'altro verso); 6 il codice uguale all'ID di una scheda del committente; 7 un codice fuori dalla forma
  `SD-000001` o oltre `ultimo_numero`; 8 una scheda che non torna (le regole della lettura delle schede);
- **K-CTR-203** (avviso, D7 dell'arbitro, solo questa variante): una scheda della ditta accettata, copiata da una scheda del committente,
  senza legame con lei, che conta negli stessi giorni del suo originale: e' un giro in piu', contano tutte e due. Un suggerimento, mai un
  legame (la variante sulla numerazione delle schede di un committente no: dipende da come un committente le numera);
- **K-CTR-204** (avviso): un legame con una scheda che non e' (piu') nel registro del committente: non toglie niente dai conti.
Nel confronto dei punti (K-027) **K-CTR-184** ha due varianti nuove: 4 la scheda del punto e' sostituita da una scheda della ditta in quei
giorni (il punto non conta, il programma non lo sposta: `kzero proponi-punti`); 5 la scheda della ditta del punto e' fuori dai conti per una
scelta "vale il committente". Una scheda della ditta **senza legame** che si sovrappone a una del committente sullo stesso mezzo passa dai
posti del K-028 (a bordo "da altre schede"): un avviso solo se si va oltre il limite o i posti (K-CTR-194 ... 196). **K-CTR-170** confronta
anche gli elementi delle versioni della ditta accettate e le sospensioni dei conti nei calendari ("Sostituita dalla scheda della ditta ...",
"Fuori dai conti: vale la scheda del committente ...").

## Linee (K-045)

Il registro delle linee (formato-dati.md, "linee.json") e' la fonte: i comandi ne fanno servizi, corse e calendari. Tutto comune; **mai il tipo di
un servizio** (K-017): se qualcuno cambia a mano il tipo del servizio di una linea, nessun avviso lo dice. **Un problema solo per lo stesso
fatto**: se K-CTR-254 parla di una versione o di una linea, gli avvisi su di lei tacciono; un orario che torna indietro o una coincidenza
impossibile scritti anche in `corse.json` li dicono K-CTR-017 e K-CTR-028 ... 030; un codice che non c'e' lo dice K-CTR-010.
- **K-CTR-015** non guarda mai i calendari fatti dal registro delle linee (quelli scritti in `elementi`): il registro tiene anche gli anni passati
  e quelli che verranno. Per ogni altro calendario resta com'era, anche se usa il calendario di una linea;
- **K-CTR-251** (avviso): un elemento di una linea non e' piu' quello del registro. Varianti: 0 un campo diverso nel servizio, nel gruppo, nella
  corsa o nei calendari; 1 l'elemento non c'e'; 2 il servizio non e' nel gruppo di servizi del suo lotto; 3 il gruppo ha un altro nome, un'altra
  nota o un altro contratto; 4 (K-047) la corsa che per una scritta a mano gira due volte lo stesso giorno: uno per corsa, con i giorni e i calendari. I campi che il
  registro non conosce sul servizio (posti minimi, competenze) non contano;
- **K-CTR-252** (avviso): una versione tutta dentro il periodo del pacchetto che non gira in nessun giorno. A cavallo dell'inizio o della fine, o
  fuori, no: una linea che nel periodo non gira non e' un problema, lo dice l'elenco (`kzero linee`);
- **K-CTR-253** (avviso): una versione che vale, in tutto o in parte, fuori dalle date del contratto di una sua linea;
- **K-CTR-254** (errore): il registro cambiato a mano. Varianti: 0 versioni sovrapposte; 1 `dal` dopo `al`; 2 pezzi sbagliati (con il motivo); 3 una
  linea che non c'e'; 4 un lotto che non c'e'; 5 lotto e linea con contratti diversi; 6 una versione oltre la fine di una sua linea; 7 un codice
  oltre l'ultimo numero dato; 8 un contenuto che non torna (con il motivo: orari, transiti ai capi, un luogo privato, la base fatta dal
  registro...); 9 due versioni con lo stesso numero. Dal K-046, solo per quello che nessun comando puo' scrivere: 10 una deviazione di una versione che non
  c'e'; 11 una deviazione o un'interruzione con `dal` dopo `al`; 12 un giorno in due deviazioni; 13 un giorno scritto che la versione non ha; 14 linee diverse da
  quelle della versione; 15 i pezzi e 16 il contenuto di una deviazione che non tornano; 17 due deviazioni con lo stesso numero; 18 due interruzioni
  sovrapposte; 19 una data aggiunta dentro un'interruzione; 20 una deviazione che comincia fuori dalla sua versione; 21 la stessa data aggiunta due volte. **Non**
  sono errori: l'`al` di una deviazione dopo la fine della versione (la fine di una linea la taglia da sola), una data o un'interruzione di giorni senza versione, una
  data in cui la corsa gira gia';
- **K-CTR-255** (avviso, K-046): una deviazione (0) o un'interruzione (1) senza la fine; 2 un'interruzione aperta che adesso non ferma nessun giorno. Il programma non
  usa l'orologio: l'avviso resta finche' una persona non scrive l'ultimo giorno. Uno per ognuna, con il giorno in cui comincia e fin dove vale adesso.

K-CTR-251 confronta anche la corsa e il calendario di ogni deviazione, le sospensioni, le date aggiunte e `toglie`. K-CTR-252 guarda i giorni scritti nella versione,
non quelli tolti da interruzioni e deviazioni. K-CTR-015 non guarda neanche i calendari delle deviazioni. Un errore su un cambio temporaneo zittisce gli avvisi su tutte
le versioni della corsa: i loro calendari dipendono da lui.

## La storia dei turni (K-047)

Un turno ha delle versioni, ognuna con i suoi periodi (formato-dati.md, "turni.json"). I controlli **senza date** (K-CTR-054, 055 variante 0, 056 varianti 0 e 1, 059) guardano ogni versione
da sola; quelli di un giorno usano la versione di quel giorno; "questa corsa la usa un turno?" le guarda tutte. K-CTR-102 (corse senza km) solo le versioni con delle date dentro il periodo del
pacchetto.
- **K-CTR-256** (avviso, decisione del supervisore: sempre, anche tra una corsa e l'altra). Sparisce quando si scrive **come il mezzo ci arriva**: un'attivita' che usa il mezzo, con i km a vuoto. Si
  segue il **mezzo**, non la persona (src/nucleo/salti_mezzo.hpp): parte dall'`inizio` del turno, ogni corsa e ogni attivita' con `usa_il_mezzo` lo porta dove finisce, e alla fine deve essere in
  `fine`. Una pausa, uno spostamento a piedi o con un'altra auto non lo muovono: l'avviso resta.
  - **Passato di mano**: se quel giorno il mezzo e' in piu' turni, la catena passa dall'uno all'altro nell'ordine in cui lo prendono. Il primo non deve riportarlo in `fine`, il secondo non lo prende in
    `inizio`: lo prende dove l'ha lasciato il primo. Se due turni si accavallano sullo stesso mezzo quel giorno tace: lo dice K-CTR-064.
  - Un mezzo da assegnare, o non noto: ogni turno si guarda da solo.
  - Solo **dentro lo stesso giorno**: dove il mezzo ha passato la notte non si guarda (DIARIO.md, limiti).
  - **Lo stesso posto** (aziende.json versione 7, `stesso_posto_metri`): sotto quei metri in linea d'aria tace. In un passaggio tra due aziende serve il numero di tutte e due, e vale il piu' piccolo.
    Senza il numero, o senza le coordinate di un luogo, l'avviso c'e'. Un luogo **privato** non e' mai "lo stesso posto" di un altro, e la distanza non si dice: direbbe dov'e' la casa.
  - Usa la persona e il mezzo **previsti**, mai un fatto che dipende dal tipo di servizio (K-014, K-017). Chiede i dati personali, perche' con il mezzo abituale conta chi fa il turno: senza il permesso
    `kzero controlla` e `kzero turni` dicono che non e' stato controllato.
- **K-CTR-257** (errore): il file cambiato a mano (un comando che darebbe un giorno a due versioni si rifiuta prima, con un messaggio suo). Un problema solo per lo stesso fatto: un periodo rovesciato non conta tra quelli che si toccano, una corsa di `serve_a` che non esiste la dice
  K-CTR-010, due versioni con lo stesso numero non si confrontano giorno per giorno.

## Le corse annullate (K-048)

Una corsa di linea che un giorno girerebbe e non gira resta nei turni di quel giorno, e si vede (formato-dati.md, "La corsa annullata nel turno"). I controlli guardano solo le cose che si fanno
davvero: una corsa annullata, un'attivita' che serve solo a corse annullate, le attivita' di un turno che quel giorno "non viene" non sono un turno scoperto (077), una corsa senza turno (080), un
mezzo con l'uso sbagliato, un'assistente che manca, una competenza che manca, una preferenza non rispettata. Per gli orari di lavoro il loro tempo e' disponibilita', mai guida.
- **Una cosa annullata non ne blocca una vera** (K-CTR-259): nello stesso turno (055), con la stessa persona (063), con lo stesso mezzo (064), con un'assenza, un'indisponibilita' o un fermo
  (067, 069 e simili) c'e' un avviso, non un errore: "se la corsa torna, ... e' occupato". Tra due cose vere gli errori restano, e l'ordine di orario nel turno pure.
- **Il posto occupato** si guarda per pezzi: un turno con una corsa annullata in mezzo occupa la persona e il mezzo prima e dopo, non nel buco. Anche K-CTR-256 segue il mezzo per pezzi veri: una corsa
  annullata non lo sposta.
- **K-CTR-258**: senza una conferma scritta la corsa conta come annullata (km zero, nessun posto bloccato), ma chi la fa si presenta comunque. Una corsa fermata a mano nel suo calendario, senza niente nel
  registro, non da' K-CTR-258: la dice gia' K-CTR-251, e kzero giornata scrive "SENZA CONFERMA".
- **K-CTR-260**: nasce solo da `kzero togli-interruzione`, `chiudi-interruzione --al` e `correggi-interruzione`, quando rimettere la corsa darebbe un errore nei dati (formato-dati.md, "Quando la corsa torna").

## Schede persona (K-031)

Le schede persona (formato-dati.md, "schede_persona.json"): la richiesta di trasporto di una persona (di solito con disabilita'), letta dal
file del committente con un profilo (`kzero leggi-schede-persona`) o scritta a mano. **Il programma non unisce mai due persone da solo, non
sceglie da quando vale una scheda, non decide chi fa un viaggio e non cambia mai la scheda del committente.** Nei messaggi **nessun nome**:
solo i codici delle persone (PT-000001) e delle schede (SP-000001) e il Numero del file; il nome di una persona con la sua scheda direbbe la
disabilita' (D3), quindi si legge solo con tutti e due i permessi (personali e particolari), nell'uscita dei comandi. Gli avvisi e gli errori:
- **K-CTR-205** (errore, nella lettura): una riga del file che si ferma (le altre vanno avanti). Varianti: 0 una cella con un errore di Excel,
  troppo lunga o che non si legge; 1 il Numero vuoto; 2 l'anno vuoto o fuori forma; 3 la persona vuota; 4 una data vuota o scritta male; 5
  l'Al prima del Dal; 6 il periodo fuori dagli anni della scheda; 7 il verso che non si capisce (la casa, cella vuota o parola del profilo,
  deve stare da una parte sola); 8 un'ora scritta male; 9 un'ora con una data diversa dalla data finta del profilo; 10 un giorno con un'ora
  ma non quella di riferimento (l'arrivo all'andata, la partenza al ritorno); 11 nessun giorno con un'ora; 12 una casella si/no che non e'
  vero/falso ne' una parola del profilo; 13 niente tra due separatori delle ditte; 14 lo stesso Numero con lo stesso anno su piu' righe; 15
  la scheda c'e' gia' con un altro contratto; 16 il Dal prima della presa in carico, senza una scelta (`--validita`, `--validita-scheda`);
  17 e 18 la data scelta fuori dal periodo della scheda; 19 la versione nuova, o quella di prima accorciata, senza giorni; 20
  `--stessa-persona` la lega a una riga del file che si e' fermata;
- **K-CTR-206** (avviso): l'ultima versione di una scheda finisce dentro il periodo del pacchetto e nessun'altra scheda della stessa persona
  continua quel verso (1: la scheda dice che si rinnova ogni anno);
- **K-CTR-207** (avviso): i viaggi da decidere (il file non dice chi li fa: nessuna ditta o piu' ditte), contati nel periodo, con il primo
  giorno e i giorni della settimana (`kzero chi-fa-viaggio`);
- **K-CTR-208** (avviso): i viaggi della nostra ditta con l'orario ancora provvisorio (`kzero orario-persona`);
- **K-CTR-209** (avviso): il committente ha cambiato l'orario di riferimento (0) o le ditte (1) dopo la scelta di una persona: la scelta
  resta finche' una persona non sceglie di nuovo;
- **K-CTR-210** (avviso, rivela un dato personale: i codici): due persone hanno lo stesso nome (0) o nomi molto simili (1: le stesse parole
  in un altro ordine, tutte le parole di un nome di almeno due parole dentro l'altro, o una parola di almeno quattro lettere con una lettera
  cambiata, in piu' o in meno). Mai unite da sole: `kzero stessa-persona` (con `--no` se sono diverse, e l'avviso non torna). Richiede i
  dati personali e quelli particolari (senza, non verificato);
- **K-CTR-211** (avviso, rivela un dato particolare): un'eccezione alla consegna che finisce dentro il periodo: dopo torna la consegna a un
  responsabile;
- **K-CTR-212** (avviso): una scheda senza viaggi nostri nel periodo (li fa un'altra ditta): non entra nei nostri conti, resta visibile;
- **K-CTR-213** (avviso, nella lettura): la partenza (0), l'arrivo (1) o tutti e due (2) non sono un luogo del pacchetto (nessuna scuola,
  centro o luogo pubblico con quel codice esterno o quel nome, o piu' di uno): resta il testo del file, dato personale. La riga non si ferma;
- **K-CTR-214** (errore): `schede_persona.json` incoerente (lo scrivono i comandi: cambiato a mano). Varianti: 0 un codice ripetuto, fuori
  forma o oltre l'ultimo numero; 1 una scheda di una persona che non c'e' o unita a un'altra; 2 una versione che non torna; 3 due scelte
  per lo stesso giorno con lo stesso inizio, o una scelta che non torna; 4 una sospensione di qualcosa che non c'e', o con il periodo
  rovesciato; 5 un'eccezione alla consegna senza persona, luogo, documento o chi l'ha autorizzata, o con il periodo rovesciato; 6 una
  decisione su una persona che non c'e' o su se stessa; 7 il contratto che non c'e' o di un altro committente; 8 due schede con lo stesso
  committente, Numero e anno; 9 una persona unita a una che non c'e', a se stessa o in un giro; 10 (K-032, rivela un dato particolare)
  una deroga alla finestra oraria con la scheda che non c'e', il periodo rovesciato, nessun giorno o "dalle" dopo "alle"; dal K-033: 11 una
  voce della storia delle case con la persona che non c'e', una casa che non e' un luogo privato porta a porta, una persona di "anche per"
  che non c'e' o due voci non sostituite della stessa persona con lo stesso giorno; 12 un punto con il codice ripetuto, fuori forma o oltre
  l'ultimo numero, la persona o il luogo che non ci sono, un ricovero, il periodo rovesciato o un altro punto della stessa persona e verso
  negli stessi giorni; 13 (rivela un dato particolare) un punto per scendere fuori casa senza il documento, o un'eccezione alla consegna
  legata a un punto che non c'e', che ha un altro luogo, che e' dell'altro verso o che ha un altro codice persona (K-034: le eccezioni dei
  comandi hanno sempre il loro punto e la stessa persona, anche dopo un'unione, che sposta solo le schede persona); 14 una correzione dell'indirizzo o un "visto" su una casa che non e' un luogo
  privato porta a porta, o su una scheda che non c'e'; dal K-034: 15 un elenco dei legami di una scheda persona (`legami`) che non torna,
  per una di queste cause (ognuna con la sua prova e il suo sabotaggio, tests/test_legami.cpp): (a) la scheda persona non c'e'; (b) due
  elenchi per la stessa scheda persona; (c) due voci che contano (non sostituite ne' tolte) con lo stesso "dal"; (d) l'"al" prima del
  "dal"; (e) una voce sostituita e tolta insieme; (f) una voce sostituita senza la data o il riferimento; (g) una voce tolta senza la data,
  il riferimento o l'utente; (h) un accorciamento senza la data, il riferimento, l'utente o il nuovo "al", o con l'"al" di prima che non
  viene dopo quello nuovo; (i) una regola con l'elenco dei giorni vuoto; (j) una salita o una discesa con la volta 0; (k) un luogo della
  regola che non c'e'; (l) due regole della stessa voce con un giorno della settimana in comune; dal K-037: 16 un visto sull'ora che non
  torna: un altro visto con lo stesso giorno della settimana e lo stesso "dal", la volta 0 o l'ora della scheda uguale all'orario della ditta
  (forma sbagliata e campi mancanti li ferma lo schema; una scheda servizio che non e' piu' nel registro non e' un errore: il visto e' finito,
  D1 dell'arbitro); 17 (rivela un dato particolare) un visto sull'ora senza il motivo o con il motivo vuoto (solo spazi), soltanto per chi
  puo' leggere il motivo: senza i dati particolari il motivo e' "non noto" e la variante 17 non nasce (da fuori non si vede, P8);
- **K-CTR-215** (avviso, nella lettura, rivela un dato personale: il codice): il nome nel file e' diverso da quello della persona della
  scheda; la persona non cambia da sola (`kzero cambia-persona`);
- **K-CTR-216** (avviso, nella lettura): una modifica a mano e il file del committente. 0: il file e' uguale a quello di prima della modifica
  a mano, che resta; 1: il committente ha cambiato la scheda dopo la modifica a mano, vale la versione nuova del file;
- **K-CTR-217** (avviso): una scelta sull'orario (0) o su chi fa (1) riguarda un viaggio che la scheda non ha piu';
- **K-CTR-218** (errore): il profilo delle schede persona non torna: c'e' due volte (0), il committente non c'e' (1), un'azienda della
  tabella delle ditte non c'e' (2), lo stesso giorno due volte o due colonne con lo stesso titolo (3).
Nel livello "solo numeri" le schede persona non sono ammesse: **K-CTR-019** variante 11.

## Finestre dei centri e calendario delle schede persona (K-032)

Le regole stanno in docs/formato-dati.md ("Finestre dei centri"). Il luogo che conta e' l'arrivo all'andata e la partenza al ritorno. I
messaggi dicono solo i codici: una scheda non sta mai accanto alla sua scuola o al suo centro; i controlli per scuola o centro non dicono le
schede. I viaggi si contano nei giorni del periodo del pacchetto, solo i nostri e quelli da decidere (non quelli di un'altra ditta), con
quanti, il primo giorno e i giorni della settimana.
- **K-CTR-219** (avviso): un orario fuori dall'orario del centro (il bordo duro, dall'apertura alla chiusura, per i due versi): della ditta
  (0) o provvisorio del committente (1, anche nella lettura delle schede); dal K-035 l'ora della scheda servizio del legame (2, per scheda
  persona e scheda servizio, sotto); dal K-039 con la catena l'ora della scheda B (3, per scheda persona, scheda A e scheda B). Nessuna
  deroga lo ammette; il calcolo non lo usa mai;
- **K-CTR-220** (avviso, rivela un dato particolare): un orario della ditta (confermato o cambiato) fuori dalla regola o dal bordo della
  ditta, senza deroga (0) o dopo la fine della sua deroga (1, deroga scaduta); dal K-035 l'ora della scheda servizio del legame fuori dalla
  regola (senza il bordo della ditta), senza deroga (2) o dopo la fine della sua deroga (3); dal K-039 con la catena l'ora della scheda B,
  senza deroga (4) o dopo la fine della sua deroga (5). Richiede i dati particolari (senza, non verificato): il fatto che manchi direbbe che
  c'e' una deroga;
- **K-CTR-221** (avviso): un orario provvisorio del committente fuori dalla regola (anche nella lettura). Non guarda le deroghe: e' un
  "orario da confermare", che il calcolo non usa finche' la ditta non sceglie un orario o non c'e' una deroga;
- **K-CTR-222** (avviso, rivela un dato particolare): una deroga che non serve, perche' nei viaggi del periodo i suoi orari sono gia'
  ammessi o non ci sono viaggi nei suoi giorni (0), o che esce dall'orario del centro in qualche giorno, per esempio perche' l'orario e'
  cambiato (1: la parte fuori non conta). Richiede i dati particolari;
- **K-CTR-223** (errore): il bordo della ditta (`aziende.json`, `finestre_centri`) non torna: piu' largo della regola di un regolamento dei
  contratti dell'azienda con schede persona per quel centro (0); con una forma diversa dalla regola, cioe' i minuti su un centro con
  l'orario fisso o l'anticipo su un centro con la finestra (1); su una scuola (2); lo stesso centro due volte (3, vale il primo). Con la
  forma sbagliata, o su una scuola, il bordo non vale;
- **K-CTR-224** (avviso): la regola manca: il regolamento del contratto non ha il tipo del centro (0), oppure il contratto non ha un
  regolamento, o il regolamento non ha la finestra dei centri (per una scuola: le attese) (1). Vale solo l'orario del centro;
- **K-CTR-225** (avviso): la finestra non si controlla: il luogo che conta non e' una scuola o un centro, o non e' riconosciuto (0, per
  scheda); piu' scuole o centri nello stesso luogo (1, per luogo); nessun orario della scuola o del centro quel giorno, o due insieme (2);
  orario fisso senza l'orario del centro: il bordo duro non si controlla, la regola dell'appuntamento si' (3);
- **K-CTR-226** (avviso): una scuola o un centro dove vanno schede persona non ha un calendario (0), o il calendario non copre alcuni giorni
  dei viaggi (1): in quei giorni i viaggi si contano come senza calendario;
- **K-CTR-227** (avviso): una sospensione per luogo che non toglie nessun giorno in piu' del calendario della scuola o del centro: si puo'
  togliere; non smette mai di valere da sola;
- **K-CTR-228** (errore, solo i centri): l'arrivo richiesto (`arrivo_entro`) prima dell'apertura (0); un orario autorizzato fuori
  dall'orario del centro (1, non vale);
- **K-CTR-229** (errore): lo stesso tipo di centro in due valori di `finestra_centri` di un regolamento;
- **K-CTR-021** varianti 2 e 3: l'attesa concordata con un centro (dentro l'orario, all'andata o al ritorno) e' piu' larga della finestra
  del regolamento. Le varianti 0 e 1 restano per le scuole.

**L'ora della scheda servizio del legame (K-035).** Nei giorni in cui il legame persona -> scheda servizio (K-034) conta, la finestra si
controlla anche sull'ora della scheda servizio: all'andata l'ora della riga dove la persona scende, al ritorno quella dove sale. Solo se
quell'ora e' diversa dall'orario della persona quel giorno (della ditta se confermato o cambiato, se no quello provvisorio del committente):
se e' uguale lo controlla gia' l'orario della persona (niente doppio avviso). Con due legami validi lo stesso giorno ognuno si controlla con
la sua ora. Le regole sono quelle sopra (luogo che conta, accordi, orari autorizzati, deroghe, calendario), mai il bordo della ditta, che
vale solo per gli orari della ditta. Non si controlla, senza avvisi nuovi, se il legame e' da completare (coincidenza, K-CTR-241), se la
riga non e' nel luogo che conta, al ritorno con l'orario fisso (terapie: l'ora della riga e' quando arriva il mezzo) e nei casi di
K-CTR-225; l'esito giorno per giorno, anche "non controllabile" con il perche', lo mostra `kzero legami-persona`. Gli avvisi (K-CTR-219
variante 2, K-CTR-220 varianti 2 e 3) sono per scheda persona e scheda servizio, con quanti viaggi, il primo giorno e i giorni della
settimana; la posizione e' la regola del legame. Dove escono (verificato sul programma nel K-041, con la scheda A e con la scheda B della
catena): tutte le finestre sull'ora della scheda legata, K-CTR-219 varianti 2 e 3 e K-CTR-220 varianti 2 ... 5, escono in `kzero controlla`
e nei problemi dei comandi che scrivono su quella scheda persona o su quella persona (es. `kzero lega-persona`); mai in `kzero
confronta-schede`, ne' con `--scheda` della scheda A ne' della B. Il confronto delle schede e i posti non cambiano.

**Sulla scheda B della catena (K-039).** Con la catena sulla scheda B che vale quel giorno (la persona con la nostra ditta o da decidere),
l'ora che si controlla e' quella della riga della scheda B nel luogo che conta: all'andata dove la persona scende dalla B, al ritorno dove
sale sulla B; mai la riga della B al trasbordo, mai l'ora della A. Le regole e l'ordine degli esiti sono quelli di sopra; la scheda e il
passaggio dell'ora vengono da una sola strada (docs/formato-dati.md, "Sulla scheda B della catena"). Gli avvisi hanno varianti loro, con
la scheda B nei parametri (`scheda_b`) e nel messaggio: K-CTR-219 variante 3, K-CTR-220 varianti 4 e 5; sono uno per scheda persona, scheda
A e scheda B (la stessa A con due B in giorni diversi: due avvisi). Senza la catena gli avvisi non cambiano. Restano non controllabili,
senza avvisi, l'altra ditta (l'ora al centro non e' sulle nostre schede) e i giorni in cui la parte B non vale. K-CTR-225 non cambia.

## Casa e punto della persona (K-033)

Le regole stanno in docs/formato-dati.md ("Casa e punto della persona"). I messaggi dicono solo i codici (persone, schede, case, punti,
contratti, regolamenti): mai un indirizzo, mai il documento della famiglia. Gli indirizzi delle case e dei punti privati sono legati: i
controlli che li leggono (K-CTR-231 e 232) senza tutti e due i permessi non sono verificati. Il documento dei punti e le eccezioni alla
consegna sono dati particolari: senza i dati particolari K-CTR-233, 234 e 236 si contano soltanto.
- **K-CTR-230** (avviso): una scheda persona con viaggi dal lato della casa e la persona senza una casa scritta in tutti i giorni (0) o in
  alcuni (1, con il primo giorno). Anche "casa: nessuna" (da quel giorno la casa non e' nota): il viaggio non sa dove partire o arrivare;
- **K-CTR-231** (avviso, richiede tutti e due i permessi): il luogo privato (casa o punto) ha la via ma non il civico ne' le coordinate (0),
  ha solo il vecchio indirizzo in un testo (1: il programma non lo divide mai da solo), non ha nessun indirizzo ne' coordinate (2);
- **K-CTR-232** (avviso, rivela un dato personale, richiede tutti e due i permessi): l'indirizzo che la versione della scheda (dal file del
  committente o scritta a mano) scrive sul lato della casa e' diverso da quello della casa della persona nei giorni della versione. Uguale:
  la stessa via, senza civico o con il civico della casa (con uno qualunque se la casa non lo ha ancora: l'indirizzo e' solo piu' preciso),
  e la citta' uguale al comune o alla frazione. La casa non cambia mai da sola: trasloco (`kzero casa-persona`), casa sbagliata (`kzero indirizzo-casa`) o va bene cosi'
  (`kzero indirizzo-visto`, per quella versione della scheda);
- **K-CTR-233** (avviso, rivela un dato particolare): un punto all'andata senza il documento della famiglia, con il regolamento che lo
  consiglia (o i regolamenti delle schede che non dicono niente);
- **K-CTR-234** (avviso, rivela un dato particolare): un punto all'andata senza il documento, con un regolamento che lo vuole
  ("obbligatorio"): il comando non lo scrive, ma il regolamento o il contratto possono cambiare dopo. Con piu' schede vince la regola piu'
  severa;
- **K-CTR-235** (avviso): un punto all'andata usato da una scheda il cui contratto non ha un regolamento con la regola della salita fuori
  casa (`salita_fuori_casa`): non si sa se il documento e' obbligatorio, il programma non rifiuta il punto;
- **K-CTR-236** (avviso, rivela un dato particolare): un'eccezione alla consegna che non vale mai, perche' nei suoi giorni la persona non
  scende mai in quel luogo (0), o un'eccezione "a casa" finita per un cambio di casa (1: vale per la casa del suo primo giorno con una casa;
  dal primo giorno con una casa diversa, "nessuna" o "da decidere" e' finita, anche se la casa torna quella di prima). Vale la consegna a un
  responsabile;
- **K-CTR-237** (avviso): persone unite con case diverse nello stesso giorno (0) o punti diversi nello stesso giorno e verso (1): la casa o
  il punto e' "da decidere", il programma non sceglie.

## Legami persona -> scheda servizio (K-034)

Le regole stanno in docs/formato-dati.md ("Legami persona -> scheda servizio"). Il legame dice su quale scheda servizio viaggia la persona di
una scheda persona, da quale passaggio a quale (luogo e volta), in quali giorni della settimana. E' un dato comune: i messaggi dicono solo i
codici (schede persona, persone, schede servizio, luoghi, case). I controlli guardano i giorni del periodo del pacchetto in cui la persona
viaggia con la nostra ditta, uno per uno (i giorni uguali si uniscono nel messaggio). Un legame che non vale un giorno non conta quel giorno
(ne' nel confronto ne' nei posti) e il programma non lo sposta mai su un'altra scheda o un altro passaggio: lo conferma di nuovo una persona.
Nei giorni in cui chi fa il viaggio e' "da decidere" (K-CTR-207) un legame valido conta nei posti e nel confronto (il lato prudente) e
tacciono K-CTR-240 e le varianti di giorno di K-CTR-238 (0, 1, 3, 4, 5, 6); K-CTR-238 variante 2 e 7 e K-CTR-239 escono come sempre, e in
quei casi il legame non conta. Nei giorni bloccati (K-CTR-230, 237, 213: la casa o il luogo della persona non si sanno) tacciono K-CTR-240 e
K-CTR-238 varianti 4 e 5.
- **K-CTR-238** (avviso): il legame non vale. L'ordine con cui si cerca il motivo e' fisso: prima la scheda che non c'e' o che e' fuori dai
  conti, poi se gira. Varianti: 0 la scheda non gira quel giorno (calendario o interruzioni della versione; anche con il centro aperto,
  es. una scheda dell'infanzia sospesa); 1 la scheda non ha una versione in vigore; 2 l'ID non e' nel registro delle schede (forse tolta);
  3 la scheda del committente e' sostituita da una scheda della ditta accettata (il legame non si sposta); 4 la salita all'andata o la
  discesa al ritorno non e' piu' la casa o il punto della persona (trasloco o punto nuovo); 5 il legame passa da un luogo che non e' piu'
  quello della scheda persona (una versione nuova della scheda persona); 6 la scheda della ditta e' fuori dai conti (vale quella del
  committente); 7 la scheda e' di un altro committente o di un contratto di un'altra azienda (ogni giorno). Dal K-038 le varianti 8 ... 14
  sono la parte B della catena (sezione "La catena A -> B"), con gli stessi motivi sulla scheda B: 8 non gira, 9 nessuna versione in
  vigore, 10 l'ID non e' nel registro, 11 sostituita da una scheda della ditta, 12 passa da un luogo che non e' il trasbordo della A o non e'
  piu' il luogo della scheda persona, 13 scheda della ditta fuori dai conti, 14 di un altro committente o di un'altra azienda;
- **K-CTR-239** (avviso): il passaggio del legame forse e' cambiato tra le versioni della scheda servizio: 0 la versione di oggi passa dal
  luogo un numero di volte diverso da quella confermata (forse e' un altro passaggio); 1 la versione confermata non c'e' piu'; 2 nella
  versione di oggi la salita non viene prima della discesa. Il programma non riaggancia mai. Dal K-038 le varianti 3, 4 e 5 sono le stesse
  sulla scheda B della catena;
- **K-CTR-240** (avviso): la persona viaggia con la nostra ditta e quel giorno nessuna regola la lega a una scheda servizio: non e' contata
  ne' nel confronto ne' nei posti. Solo nei giorni senza nessuna regola: mai nei giorni da decidere, mai con K-CTR-230, 237 o 213 (con
  quei problemi non si sa da dove parte), e li' K-CTR-238 varianti 4 e 5 tacciono;
- **K-CTR-241** (avviso): il legame finisce (andata, 0) o comincia (ritorno, 1) a un punto di trasbordo, non al centro, e nella regola non
  e' scritto come la persona prosegue: da completare con la scheda B o con un'altra ditta (dal K-038: `kzero proponi-legami`, poi `kzero
  conferma-legami`, o `kzero lega-persona` con la coda "/ scheda b: ..." o "/ altra ditta"). +2 se il trasbordo e' autorizzato solo a voce
  (manca il documento), con la stessa frase della coincidenza delle schede (K-CTR-176). La persona e' contata fino al trasbordo (andata) o dal
  trasbordo (ritorno). Con il completamento scritto non esce piu' (anche nei giorni in cui la parte B non vale: allora K-CTR-238 o 239 della
  parte B, mai insieme a K-CTR-241);
- **K-CTR-242** (avviso, rivela un dato particolare): la scheda persona vuole l'accompagnatore e la scheda servizio del legame non l'ha a
  bordo su tutti i tratti della persona (0); dal K-038 anche la scheda B della catena, sui tratti della persona su B (1). Senza i dati
  particolari si conta soltanto;
- **K-CTR-243** (avviso): un giorno senza legame e senza candidati, ma una scheda dello stesso committente passa da un luogo privato che non
  e' la casa ne' il punto di nessuno e poi dal luogo della persona (andata, 0), o dal luogo della persona e poi da quel luogo privato
  (ritorno, 1): forse la stessa casa con due codici. Il programma non unisce mai;
- **K-CTR-244** (avviso): la stessa persona (anche persone unite) con due legami validi diversi nello stesso giorno e verso: da decidere.
  Nei posti la persona e' contata una volta, sui tratti di tutti e due (il numero piu' prudente). Dal K-038 il confronto guarda anche come
  prosegue la catena: con la stessa A, un'altra scheda B, la B e l'altra ditta, due altre ditte diverse, o una catena scritta e una no, sono
  legami diversi.

**L'ora della scheda servizio del legame e l'orario della ditta (K-037).** Nei giorni in cui il legame conta (anche quelli da decidere), l'ora
della scheda servizio (all'andata l'ora della riga dove la persona scende, al ritorno quella dove sale, la stessa del K-035) si confronta con
l'orario della ditta sulla scheda persona (confermato o cambiato), senza tolleranza: un minuto e' diverso. L'esito di ogni giorno e' il primo
che vale, in quest'ordine: da completare (K-CTR-241) e riga in un altro luogo o luogo non riconosciuto (non controllabili), orario provvisorio
del committente (nessun confronto: l'orario della ditta non c'e'), ore uguali, ritorno con l'orario fisso (non controllabile: l'ora della riga
e' quando arriva il mezzo), ore diverse. I non controllabili non danno avvisi: il perche' lo mostra `kzero legami-persona`. Nei casi di
K-CTR-225 (la finestra non si controlla) le due ore si confrontano lo stesso. L'esito viene solo dalle due ore e dai non controllabili, mai
dalle deroghe, dal bordo duro o dalla regola: un'ora prima dell'apertura da' insieme K-CTR-245 e K-CTR-219 variante 2, e nessuno dei due
spegne l'altro. Con due legami validi lo stesso giorno (K-CTR-244) ogni scheda persona si confronta con la sua ora. Dal K-039, con la catena
sulla scheda B che vale, l'ora e' quella della scheda B al centro (sopra, "Sulla scheda B della catena").
- **K-CTR-245** (avviso): l'ora della scheda servizio del legame e' diversa dall'orario della ditta: andata (0) o ritorno (1); dal K-039 con
  la catena l'ora della scheda B al centro, andata (2) o ritorno (3), con la scheda B nei parametri (`scheda_b`) e il passaggio della B. Un
  avviso per scheda persona, scheda servizio (con la catena: scheda A e scheda B), passaggio (luogo e volta) e coppia di ore (l'ora della
  scheda e l'orario della ditta), con quanti viaggi, il primo giorno e i giorni della settimana; la posizione e' la regola del legame. Come
  le finestre sull'ora della scheda (verificato nel K-041, varianti della A e della B): in `kzero controlla` e nei problemi dei comandi che
  scrivono, mai in `kzero confronta-schede`. Il visto sull'ora (`kzero orario-visto`, docs/formato-dati.md "Il visto sull'ora") lo spegne nei giorni in cui vale e
  solo per gli stessi valori; non spegne nient'altro (K-CTR-219 e 220 restano) e finisce al primo cambio.

**La catena A -> B (K-038).** Un legame da completare (la scheda A finisce all'andata, o comincia al ritorno, a un punto di trasbordo
autorizzato) si completa nella sua regola con la scheda B (stesse regole della A, compresi lo stesso committente e la stessa azienda del
contratto della scheda persona) o con un'altra ditta (docs/formato-dati.md, "La catena A -> B"). I controlli guardano i giorni in cui il
legame vale e la persona viaggia con la nostra ditta (o da decidere): la parte B si controlla solo in quei giorni. La parte B che non vale un
giorno lo dice K-CTR-238 varianti 8 ... 14 o K-CTR-239 varianti 3 ... 5, con la scheda B nel messaggio; nei giorni da decidere tacciono le
varianti di giorno (come per la A) e nei giorni bloccati la 12. Quel giorno la persona resta contata sulla A fino al (o dal) trasbordo. Con la
parte B che vale, dal K-042 la persona e' contata anche sulla B nei posti e nel confronto, e la coincidenza dei posti non la conta una seconda
volta (K-CTR-181, 182, 200 sopra; docs/formato-dati.md "La catena A -> B"). Dal
K-039 le finestre del centro (K-035), l'ora diversa e il visto sull'ora (K-037) con la scheda B che vale sono sulla scheda B (sopra); con
l'altra ditta o la parte B che non vale sono "non controllabile": nessun avviso, il perche' lo mostra `kzero legami-persona`, e `kzero
orario-visto` rifiuta (K-ERR-075). L'attesa al trasbordo oltre un massimo del committente o della ditta: K-CTR-248 (K-041, sotto).
- **K-CTR-246** (avviso): la scheda B passa dal trasbordo prima della A: all'andata (0) parte prima che arrivi la A, al ritorno (1) arriva
  dopo che la A e' partita. Le ore uguali vanno bene (nessun margine: una riga della scheda ha un'ora sola, non e' il tempo vero a terra). Un
  avviso per scheda persona, scheda A, scheda B, passaggio della A al trasbordo e coppia di ore, con quanti viaggi, il primo giorno e i giorni
  della settimana (come K-CTR-245); la posizione e' la regola del legame. Esce (verificato nel K-041) in `kzero controlla`, nei problemi
  dei comandi che scrivono e in `kzero confronta-schede --scheda <scheda A>`, mai con `--scheda <scheda B>` (un limite, DIARIO.md); `kzero
  lega-persona` e `kzero conferma-legami` dicono anche in quanti giorni succede;
- **K-CTR-247** (avviso): la catena e' scritta, ma il trasbordo e' autorizzato solo a voce (manca il documento): andata (0) o ritorno (1),
  in tutti i giorni in cui il legame vale al trasbordo (anche quelli in cui la parte B non vale). Senza il completamento lo dice K-CTR-241
  varianti 2 e 3; con il completamento la voce non si perde mai e non esce due volte;
- **K-CTR-248** (avviso, K-041): la persona aspetta la scheda B al trasbordo oltre il massimo (sotto, "L'attesa massima al trasbordo"): oltre
  il massimo del committente all'andata (0) o al ritorno (1), con il regolamento e la fonte; oltre il solo massimo della ditta all'andata (2)
  o al ritorno (3), con l'azienda. Come K-CTR-246: un avviso per scheda persona, scheda A, scheda B, passaggio della A al trasbordo e coppia
  di ore, e in piu' per il massimo superato (di chi e quanti minuti), con l'attesa, il massimo, quanti viaggi, il primo giorno e i giorni
  della settimana; la posizione e' la regola del legame. Esce dove esce K-CTR-246: `kzero controlla`, i problemi dei comandi che scrivono
  e `kzero confronta-schede --scheda <scheda A>` (mai con la scheda B).

**L'attesa massima al trasbordo (K-041).** Quanto la persona puo' aspettare la scheda B al trasbordo lo dicono due massimi, tutti e due
facoltativi, comuni e presi dal **contratto della scheda persona** (mai da quello della scheda A o della B): il **committente** con il
parametro `attesa_massima_trasbordo_minuti` del regolamento del contratto (regolamenti.json versione 7, con la fonte) e la **ditta** con il
campo `attesa_massima_trasbordo_minuti` dell'azienda del contratto (aziende.json versione 6). Senza il parametro o il campo, o senza il
contratto o il regolamento: "nessuno". Un numero solo per l'andata e il ritorno, 0 ammesso; nessun minimo (le ore uguali vanno bene, D1 del
K-038). L'attesa e' quella di `kzero legami-persona` (andata: la partenza della B meno l'arrivo della A; ritorno: la partenza della A meno
l'arrivo della B) ed e' **oltre** solo quando e' strettamente maggiore del massimo (uguale va bene). Oltre tutti e due: solo la variante del
committente; oltre il solo massimo della ditta (es. committente 12, ditta 10, attesa 11): la variante della ditta. Un massimo della ditta
piu' largo di quello del committente non allarga niente. Negli stessi giorni e con le stesse regole di K-CTR-246: solo nei giorni in cui la
parte B vale (la persona con la nostra ditta o da decidere); mai con l'altra ditta, mai con la parte B che non vale, mai con l'attesa
negativa (quella e' K-CTR-246 da sola).

## Elenco completo

Questo elenco deve coincidere con `kzero descrivi`: una prova automatica
(`documentazione.errori_e_schemi`) controlla le prime tre colonne.
Un nuovo controllo prende il codice successivo all'ultimo.

| Codice | Livello | Descrizione | Quando succede | Cosa fare |
|---|---|---|---|---|
| K-CTR-001 | errore | Manca il manifesto | La cartella non contiene `pacchetto.json`. | Aggiungere il manifesto (vedi formato-dati.md). |
| K-CTR-002 | errore | File illeggibile | Un file del pacchetto c'e' ma non si riesce a leggere (permessi, disco), oppure e' un collegamento (link) che non porta a nessun file. | Controllare i permessi del file e riprovare; rifare il collegamento o mettere al suo posto il file. |
| K-CTR-003 | errore | JSON non valido | Il file non e' JSON valido: virgola o parentesi mancante, virgolette non chiuse... Riga e colonna indicano dove il programma se ne accorge: l'errore e' li' o poco prima. Anche un byte zero in qualunque punto del file (un file rovinato, es. dopo uno spegnimento improvviso: senza questo controllo un file valido seguito da zeri e da altro testo sarebbe letto a meta'), e un numero troppo grande per essere letto (es. `1e400`). Il messaggio non riporta il testo del file. | Correggere la scrittura del file alla riga indicata o subito prima; un file rovinato va ripreso da una copia. |
| K-CTR-004 | errore | Campo ripetuto | Lo stesso campo compare due volte nello stesso oggetto (il JSON lo permetterebbe, ma uno dei due valori andrebbe perso in silenzio). | Tenere un solo valore. |
| K-CTR-005 | errore | Schema del file sbagliato o mancante | Manca il campo `schema`, oppure dichiara uno schema diverso da quello del file (es. `luoghi.json` con lo schema `fermate`). | Scrivere lo schema giusto per quel file (tabella in formato-dati.md). |
| K-CTR-006 | errore | Versione dello schema non supportata | La `schema_versione` del file non e' tra quelle che questo programma sa leggere, oppure manca. Il file non viene letto, nemmeno in parte. | Usare un programma aggiornato, oppure scrivere il file nella versione indicata nel messaggio. |
| K-CTR-007 | errore | File non conforme allo schema | Il file non rispetta il suo schema: campo obbligatorio mancante, campo non previsto, valore non ammesso, forma sbagliata (es. orario `12.05`), numero fuori dai limiti. Il messaggio dice cosa e dove. Il valore sbagliato di un campo personale o particolare compare solo con il parametro che lo permette; un campo obbligatorio particolare che manca (es. la descrizione del tipo di un servizio "altro") di base si conta soltanto (K-014). | Correggere il campo indicato dal percorso JSON. |
| K-CTR-008 | avviso | File non riconosciuto | Nella cartella c'e' un file o una cartella che non fa parte del formato (spesso un nome scritto male, es. `fermate.json`). Non viene letto. | Rinominarlo con il nome giusto o toglierlo. |
| K-CTR-009 | errore | Codice doppio | Due elementi dello stesso tipo hanno lo stesso codice (i gruppi di passeggeri e i passeggeri in tutto il pacchetto). | Dare a ognuno un codice diverso. |
| K-CTR-010 | errore | Riferimento a un codice inesistente | Un dato nomina un codice che non esiste tra gli elementi di quel tipo (es. una corsa che passa da `F-PRADELO`). Per le abilitazioni e gli usi dei mezzi il codice va cercato nelle norme del paese giuste (quelle dell'azienda del mezzo o le stesse norme del requisito); per i tipi di attivita', di assenza, di fermo e le competenze nell'elenco dell'azienda giusta (ogni azienda ha il suo). | Correggere il codice o aggiungere l'elemento mancante (anche nell'elenco dell'azienda o delle norme). |
| K-CTR-011 | errore | Luogo del tipo sbagliato | Una scuola o un centro sta in un luogo che non e' di tipo `scuola` o `centro`; una rimessa in un luogo che non e' `rimessa` o `ricovero_esterno`. | Correggere il luogo o il suo tipo. |
| K-CTR-012 | errore | Fine prima dell'inizio | Un periodo (manifesto, calendario, sospensione, orario di scuola, regolamento, contratto, distrazione, prestito, limiti a periodo di un luogo con date precise, assenza, fermo, ore, disponibilita', costo, preferenza, rotazione, blocco...) finisce prima di cominciare, oppure un orario (lezioni, finestra di un gruppo, fascia, attivita' di un turno) finisce prima di cominciare. Le date di un dato personale (es. un'assenza) compaiono solo con `--includi-dati-personali`. | Scambiare o correggere le due date o i due orari. |
| K-CTR-013 | errore | Data fuori dal periodo del calendario | Una data aggiunta o tolta, o una sospensione, cade fuori dal periodo del suo calendario. | Correggere la data o allargare il periodo. |
| K-CTR-014 | errore | Data contraddittoria nel calendario | Nello stesso calendario una data e' sia aggiunta sia tolta, oppure una data aggiunta cade in una sospensione (le date tolte e le sospensioni prevalgono). | Decidere se in quel giorno il calendario vale, e scriverlo una volta sola. |
| K-CTR-015 | errore | Calendario senza nessun giorno | Il calendario non vale in nessun giorno del periodo del pacchetto. | Controllare giorni della settimana, periodo, date tolte, sospensioni e calendario di base. |
| K-CTR-016 | errore | Calendario basato su se stesso | Il calendario si basa su se stesso, direttamente o attraverso altri calendari (A ha base B, B ha base A). | Togliere la base che chiude il giro. |
| K-CTR-017 | errore | Orario che torna indietro in una corsa | Dentro una corsa un orario viene prima di quello del passaggio precedente (caso reale: `16:08` scritto tra `12:05` e `12:19`). Quando il passaggio dopo torna in ordine, il messaggio indica proprio l'orario fuori posto. Anche una partenza prima dell'arrivo nello stesso passaggio. | Correggere l'orario indicato (dopo mezzanotte si scrive 24:05, non 00:05). |
| K-CTR-018 | errore | Nome o codice esterno di fermata che vale per due fermate | Dopo la normalizzazione (maiuscole, accenti, punteggiatura, spazi) lo stesso nome, nome alternativo o codice esterno appartiene a due fermate: la ricerca non saprebbe quale scegliere. | Distinguere i nomi (es. aggiungere la via) o correggere il codice esterno. |
| K-CTR-019 | errore | Dati personali in un pacchetto "solo numeri" | Il pacchetto e' di livello `solo_numeri` ma contiene luoghi privati (case, punti porta a porta), passeggeri uno per uno, oppure il nome, la casa o una nota di una persona (autista o assistente), oppure una nota scritta a mano di una rotazione, di un servizio fisso o di un'assegnazione del singolo giorno (puo' dire il motivo di un cambio), oppure il nome o la nota di un committente privato (K-012: il committente resta, con il solo codice). Dal K-031 anche le schede persona (variante 11): stanno solo nel livello `completo`. | Togliere quei dati, oppure dichiarare il livello `completo`. |
| K-CTR-020 | errore | Persone a bordo sotto zero | In una corsa scendono piu' persone di un gruppo di quante ne sono salite (contando anche i trasbordi). | Correggere i conteggi di salita e discesa della corsa. |
| K-CTR-021 | errore | Attesa concordata fuori dai limiti del regolamento | L'attesa concordata con una scuola (prima o dopo le lezioni) supera il massimo del regolamento che vale per il contratto dei servizi (o, dal K-032, delle schede persona) che la usano; per un centro (K-032, varianti 2 e 3) l'attesa e' dentro l'orario ed e' piu' larga della finestra del regolamento. Lo stesso dato puo' andare bene con un regolamento e non con un altro. | Ridurre l'attesa concordata o controllare il regolamento del contratto. |
| K-CTR-022 | errore | Mezzo massimo piu' piccolo del mezzo minimo | Il mezzo massimo ammesso ha meno posti del mezzo minimo, nel contratto o nel servizio (che cambia una sola delle due regole del contratto). | Correggere i posti minimi o massimi. |
| K-CTR-023 | errore | Trasbordo in un luogo non autorizzato | Un trasbordo avviene in un luogo che non e' un punto di trasbordo autorizzato (blocco `trasbordo` del luogo), o in una casa. | Spostare il trasbordo in un punto autorizzato o registrare l'autorizzazione. |
| K-CTR-024 | errore | Trasbordo senza la sua meta' | Un trasbordo ha la consegna ma nessuna corsa lo riceve, o viceversa. | Scrivere l'altra meta' con lo stesso codice, o correggere il codice. |
| K-CTR-025 | errore | Corsa che riceve un trasbordo arrivando dopo la corsa che consegna | La corsa che riceve arriva dopo il limite: deve essere sul posto prima della corsa che consegna, con il margine del manifesto (`margine_trasbordo_minuti`). | Anticipare la corsa che riceve o posticipare quella che consegna. |
| K-CTR-026 | errore | Meta' del trasbordo che non corrispondono | Le due meta' di un trasbordo non corrispondono: piu' consegne o ricezioni con lo stesso codice, consegna e ricezione sulla stessa corsa, luoghi diversi, gruppo, persone o passeggero diversi. | Allineare le due meta'. |
| K-CTR-027 | errore | Corsa che riceve un trasbordo e riparte prima della consegna | La corsa che riceve riparte prima che arrivi la corsa che consegna. | Correggere la partenza della corsa che riceve. |
| K-CTR-028 | errore | Coincidenza da aspettare: partenza prima dell'arrivo | Coincidenza "aspettare l'arrivo": la corsa parte prima dell'arrivo del servizio esterno. | Posticipare la partenza o correggere l'orario della coincidenza. |
| K-CTR-029 | errore | Coincidenza da garantire: arrivo dopo la partenza | Coincidenza "garantire la partenza": la corsa arriva dopo la partenza del servizio esterno. | Anticipare la corsa o correggere l'orario della coincidenza. |
| K-CTR-030 | errore | Coincidenza in un luogo dove la corsa non passa | La coincidenza e' in un luogo dove la corsa non passa. | Correggere il luogo della coincidenza. |
| K-CTR-031 | errore | Conteggi del gruppo diversi dai passeggeri | I conteggi di una fermata del gruppo (salgono, scendono, carrozzine, ausili piegati) non corrispondono ai passeggeri uno per uno che salgono o scendono li' (i sospesi non contano), oppure un passeggero sale o scende in un luogo che non e' tra le fermate del gruppo. Le carrozzine sono le persone che viaggiano sedute sulla carrozzina; gli ausili piegati sono quelli da caricare, carrozzine piegate comprese. Senza `--includi-dati-particolari` il messaggio su carrozzine e ausili non li nomina. Il confronto si fa per luogo: le voci della domanda con lo stesso luogo si sommano (K-022). | Allineare i conteggi e i passeggeri. |
| K-CTR-032 | errore | Servizio di un altro contratto in un gruppo di servizi | Un gruppo di servizi contiene un servizio di un altro contratto. | Spostare il servizio nel gruppo giusto o correggere il contratto. |
| K-CTR-033 | errore | Servizio in due gruppi di servizi | Lo stesso servizio sta in due gruppi di servizi. | Lasciarlo in un solo gruppo. |
| K-CTR-034 | errore | Corsa che trasporta un gruppo di un servizio che non soddisfa | Una corsa fa salire o scendere un gruppo di un servizio che la corsa non soddisfa. | Aggiungere il servizio alla corsa o correggere il gruppo. |
| K-CTR-035 | avviso | Luogo senza coordinate | Un luogo senza coordinate: servono al calcolo delle distanze. | Aggiungere le coordinate quando si conoscono. |
| K-CTR-036 | avviso | Tempi di sosta non definiti | Mancano i tempi di sosta (file `tempi_sosta.json`), oppure sono incompleti. | Aggiungerli quando sono confermati. |
| K-CTR-037 | avviso | Durata massima a bordo non definita | Per un gruppo di un servizio con orari liberi nessuno fissa la durata massima a bordo: ne' la scuola, ne' il servizio, ne' il contratto, ne' il regolamento per il grado della scuola. | Aggiungere la durata massima dove e' stabilita. |
| K-CTR-038 | avviso | Fermata mai usata | Una fermata pubblica non e' usata da nessuna corsa, coincidenza o domanda. | Toglierla se non serve piu'. |
| K-CTR-039 | avviso | Servizio senza corse | Nessuna corsa soddisfa il servizio. | Aggiungere le corse, o toglierlo se il servizio e' stato perso. |
| K-CTR-040 | avviso | Corsa che non soddisfa nessun servizio | La corsa non soddisfa nessun servizio. | Indicare i servizi della corsa. |
| K-CTR-041 | avviso | Gruppo con zero passeggeri | Un gruppo con conteggi esatti non ha nessuna persona ne' passeggeri. | Completare la domanda o togliere il gruppo. |
| K-CTR-042 | avviso | Domanda diversa dalle persone delle corse | Le persone che salgono o scendono a una fermata secondo la domanda sono diverse da quelle caricate dalle corse (es. domanda 8, corse 7). Il confronto si fa calendario per calendario: corse con lo stesso calendario si sommano. Il confronto si fa per luogo: le voci della domanda con lo stesso luogo si sommano (K-022; avviso di pulizia K-CTR-175). | Controllare se la domanda o le corse sono da aggiornare. |
| K-CTR-043 | avviso | Punto di trasbordo autorizzato a voce, senza documento | Il punto di trasbordo e' autorizzato solo a voce. | Chiedere al committente il documento dell'autorizzazione. |
| K-CTR-044 | avviso | Mezzo senza costo fisso giornaliero o senza costo al km | Al mezzo manca il costo fisso giornaliero, il costo al km o entrambi: senza, il confronto dei costi sarebbe falso. | Aggiungere i costi. |
| K-CTR-045 | avviso | Azienda senza mezzi | Un'azienda del manifesto non ha mezzi nel pacchetto. | Aggiungere i mezzi o togliere l'azienda. |
| K-CTR-046 | avviso | Contratto senza regolamento valido per una parte del periodo | Il regolamento del contratto non vale per una parte del periodo del contratto (dentro il periodo del pacchetto). | Indicare il regolamento valido o correggere le date. |
| K-CTR-047 | errore | Passeggero con un'esigenza che il suo gruppo non riporta | Un passeggero che viaggia (non sospeso) ha bisogno dell'assistente a bordo, ma il suo gruppo non richiede l'assistente (`assistente_richiesto`). Senza `--includi-dati-particolari` il messaggio non nomina l'assistente. | Indicare `assistente_richiesto: true` nel gruppo, o correggere le esigenze del passeggero. |
| K-CTR-048 | errore | File non salvato in UTF-8 | Il file non e' salvato in UTF-8, la codifica dei file JSON: di solito e' stato salvato come "ANSI" (lettere accentate scritte in un'altra codifica) o come "Unicode" (UTF-16) dal Blocco note o da un programma vecchio. Riga e colonna indicano il primo carattere sbagliato; il messaggio non riporta il testo del file. Il file non viene letto. | Aprire il file e salvarlo di nuovo scegliendo la codifica UTF-8. |
| K-CTR-049 | errore | Calendario combinato con se stesso | Un calendario aggiunge o toglie i giorni di se stesso, direttamente o attraverso altri calendari (es. A aggiunge B, B ha base C, C toglie A): non si puo' sapere in quali giorni vale. Un giro fatto di sole basi e' K-CTR-016. | Togliere il collegamento (aggiunge, toglie o base) che chiude il giro. |
| K-CTR-050 | avviso | Scadenza dentro il periodo del pacchetto | Un'autorizzazione con una scadenza finisce prima dell'ultimo giorno del periodo del pacchetto: l'autorizzazione di un mezzo a un uso in piu' (distrazione); un'abilitazione o un'autorizzazione del committente di una persona. Dopo quella data cio' che la richiede non si puo' piu' fare. | Rinnovarla in tempo e scrivere la nuova scadenza. |
| K-CTR-051 | avviso | Mezzo senza l'uso della carta di circolazione | Le norme del paese dell'azienda dicono quali usi dei mezzi servono (per tipo di servizio o per i requisiti di guida), ma il mezzo non ha l'`uso`: quei controlli non si possono fare. | Scrivere l'uso della carta di circolazione del mezzo. |
| K-CTR-052 | avviso | Azienda senza le norme del paese | I dati dell'azienda usano cose che si controllano con le norme del paese (uso dei mezzi, distrazioni, abilitazioni delle persone, autisti dei turni), ma l'azienda non indica le sue norme in `aziende.json`. | Indicare le norme dell'azienda (campo `norme` in aziende.json). |
| K-CTR-053 | errore | File troppo grande | Il file e' piu' grande di 256 MB: e' certamente un errore (un file sbagliato o prodotto da un altro programma), e leggerlo potrebbe esaurire la memoria del PC. Il file non viene letto, o la lettura si ferma appena passa il massimo (anche quando il sistema non dice la dimensione o il file cresce mentre lo si legge). | Controllare il file: un pacchetto vero sta in pochi MB per file. |
| K-CTR-054 | errore | Pezzo di corsa che non si trova nella corsa | Un turno fa solo un pezzo di una corsa (cambio dell'autista a meta' corsa), ma il luogo in cui il pezzo comincia o finisce non e' tra i passaggi della corsa; oppure la corsa ci passa piu' volte e non c'e' l'orario per dire quale passaggio; oppure il pezzo finisce prima di cominciare. | Correggere il luogo, o aggiungere l'orario del passaggio (`da.orario`, `a.orario`). |
| K-CTR-055 | errore | Corse e attivita' di un turno fuori ordine o sovrapposte | Nel turno un elemento (corsa o attivita') comincia prima del precedente: vanno scritti in ordine di orario. Oppure, in un giorno, un elemento comincia prima che finisca il precedente (es. pulizia 13:00-14:30 e corsa alle 14:00). | Riordinare gli elementi o correggere gli orari. |
| K-CTR-056 | errore | Mezzo del turno che non va con il suo ruolo | Un turno da autista con delle corse ha il mezzo "nessuno"; un turno da assistente o da secondo autista ha un mezzo (il suo mezzo e' quello del turno dell'autista); un turno con il mezzo abituale e' fatto da una persona che non ha un mezzo abituale. | Correggere il mezzo del turno o il mezzo abituale della persona. |
| K-CTR-057 | errore | Rotazione scritta in modo incoerente | Nella rotazione una riga ha un numero di passi diverso dalla lunghezza del ciclo; una persona compare in piu' righe; una rotazione con i passi di un mese non parte il primo giorno di un mese. | Correggere la riga, la lunghezza o la data di partenza. |
| K-CTR-058 | errore | Assegnazione in un giorno in cui il turno non c'e' | Un'assegnazione del singolo giorno e' fuori dal periodo del pacchetto, oppure in un giorno in cui il turno non c'e' (il suo calendario non vale, o quel giorno non ha nessuna corsa e nessuna attivita'). | Correggere la data o il turno dell'assegnazione. |
| K-CTR-059 | errore | Turno in un ricovero esterno con l'impostazione "mai" | Il turno comincia o finisce in un ricovero esterno, ma l'azienda ha scritto in `aziende.json` che i mezzi tornano sempre in rimessa (ricovero vicino a casa: "mai"). La scelta dell'azienda vince. | Far cominciare e finire il turno in rimessa, o cambiare l'impostazione dell'azienda. |
| K-CTR-060 | errore | Periodo del pacchetto troppo lungo per i turni | Il pacchetto ha dei turni e il suo periodo dura piu' di tre anni (1096 giorni): e' certamente un errore di scrittura delle date, e il controllo giorno per giorno sarebbe lentissimo. I controlli sui turni giorno per giorno non si fanno. | Correggere il periodo del manifesto (di solito un anno scolastico o un anno). |
| K-CTR-061 | errore | Corsa divisa in pezzi con un buco | Una corsa e' divisa in pezzi tra piu' turni (cambio dell'autista), ma in un giorno nessun turno la fa da un luogo a un altro: per quel tratto la corsa non ha autista. | Far cominciare il pezzo seguente dove finisce il precedente. |
| K-CTR-062 | errore | Stessa corsa o pezzo di corsa in due turni nello stesso giorno | La stessa corsa, o una sua parte, e' in due turni da autista nello stesso giorno: due autisti per lo stesso tratto. (Il secondo autista ha un turno da `secondo_autista`, che non conta qui.) | Togliere la corsa da uno dei due turni, o correggere i calendari. |
| K-CTR-063 | errore | Persona in due turni che si sovrappongono | La stessa persona fa due turni i cui orari si sovrappongono, nello stesso giorno o a cavallo della mezzanotte (un turno che finisce dopo le 24:00 e uno del giorno dopo che comincia prima). Si guardano le date vere, giorno per giorno: vale anche tra la fine e l'inizio di un ciclo di rotazione e tra due rotazioni. La posizione e' il punto in cui e' scritta l'assegnazione (riga della rotazione, servizio fisso, assegnazione del giorno). | Spostare uno dei due turni a un'altra persona, o correggere gli orari. |
| K-CTR-064 | errore | Mezzo in due turni che si sovrappongono | Lo stesso mezzo e' in due turni da autista i cui orari (da quando il turno impegna il mezzo a quando lo lascia) si sovrappongono, anche a cavallo della mezzanotte. Un cambio di autista sullo stesso mezzo, con l'orario di fine dell'uno uguale a quello di inizio dell'altro, non e' una sovrapposizione. | Dare a uno dei due turni un altro mezzo, o correggere gli orari. |
| K-CTR-065 | errore | Due persone nello stesso turno nello stesso giorno | Due righe di rotazione (della stessa rotazione o di due rotazioni valide insieme) danno lo stesso turno a due persone diverse nello stesso giorno. | Correggere i passi della rotazione. |
| K-CTR-066 | errore | Due servizi fissi o due assegnazioni del giorno sullo stesso turno | Lo stesso turno ha due servizi fissi validi nello stesso giorno, oppure due assegnazioni del singolo giorno nella stessa data. | Tenerne uno solo (un'assegnazione puo' dare persona e mezzo insieme). |
| K-CTR-067 | errore | Assegnazione del singolo giorno contro un fatto | Un'assegnazione del singolo giorno da' il turno a una persona che quel giorno e' assente, non e' disponibile in quegli orari, ha il prestito all'azienda non valido, ha un'abilitazione o un'autorizzazione del committente scaduta; oppure da' un mezzo in fermo, senza l'autorizzazione all'uso (scaduta) o con il prestito non valido. L'utente ha scelto quel giorno preciso: i due dati si contraddicono. I dettagli personali (tipo di assenza, orari, abilitazione) si vedono con `--includi-dati-personali`. Dal K-014 l'autorizzazione del committente scaduta e l'autorizzazione all'uso che non vale dipendono dal tipo di servizio: senza i dati particolari si contano soltanto. | Correggere l'assegnazione o il fatto (assenza, fermo, scadenza). |
| K-CTR-068 | errore | Autista senza l'abilitazione o l'autorizzazione richiesta | Secondo le norme del paese dell'azienda (`norme.json`, requisiti di guida) per guidare quel mezzo serve un'abilitazione che la persona non ha mai avuto (non scaduta: proprio assente); oppure un servizio del turno chiede l'autorizzazione del committente (regolamento) e la persona non ce l'ha. Vale anche per il secondo autista. Dal K-014 l'autorizzazione del committente, che il regolamento chiede per tipo di servizio, senza i dati particolari si conta soltanto (la patente no). | Assegnare il turno a una persona abilitata, o aggiungere l'abilitazione se c'e'. |
| K-CTR-069 | errore | Mezzo senza l'uso richiesto dal servizio | Il servizio di una corsa chiede certi usi dei mezzi (regolamento del contratto, o norme dell'azienda del contratto, per tipo di servizio), ma l'uso della carta di circolazione del mezzo non e' tra quelli e il mezzo non ha nessuna autorizzazione a un uso ammesso (distrazione). Una distrazione che c'e' ma e' scaduta quel giorno e' un fatto con le date: K-CTR-079 o K-CTR-067. Dal K-014 gli usi richiesti dipendono dal tipo di servizio: senza i dati particolari si conta soltanto. | Usare un mezzo con l'uso giusto, o scrivere l'autorizzazione (distrazione) del mezzo. |
| K-CTR-070 | errore | Turno ricorrente contro l'abbinamento autista-mezzo fisso | L'azienda ha l'abbinamento autista-mezzo "fisso", ma un turno ricorrente (rotazione o servizio fisso) fa guidare alla persona un mezzo diverso dal suo mezzo abituale, o la persona non ha un mezzo abituale. Con un'assegnazione del singolo giorno e' un avviso (K-CTR-082): la scelta dell'utente vince. | Correggere il mezzo del turno o il mezzo abituale, o cambiare l'impostazione dell'azienda. |
| K-CTR-071 | errore | Persona senza una competenza richiesta | Il turno, o (per l'autista) il servizio di una sua corsa, richiede una competenza (es. uso della pedana) che la persona non ha. La competenza e' un dato particolare: si vede con `--includi-dati-particolari`. | Assegnare il turno a chi ha la competenza, o aggiungerla alla persona. |
| K-CTR-072 | errore | Mezzo usato contro il suo vincolo di destinazione | Il mezzo ha un vincolo di destinazione valido quel giorno (es. comprato con un contributo per un certo tipo di servizio o contratto), ma fa una corsa di un servizio che il vincolo non ammette. Dal K-014, se il vincolo nomina tipi di servizio, senza i dati particolari si conta soltanto. | Usare un altro mezzo per quella corsa. |
| K-CTR-073 | errore | Persona o mezzo di un'altra azienda senza prestito dichiarato | Il turno e' di un'azienda, ma la persona o il mezzo sono di un'altra azienda e non hanno nessun prestito verso quella azienda (`prestiti`). Un prestito che c'e' ma non vale quel giorno e' un fatto con le date (K-CTR-078, K-CTR-079 o K-CTR-067). | Dichiarare il prestito con l'accordo, o usare una persona o un mezzo dell'azienda. |
| K-CTR-074 | errore | Corsa bloccata su un mezzo e fatta con un altro | Un blocco (`blocchi.json`) fissa la corsa su un mezzo, ma in un giorno in cui il blocco vale il turno che la fa usa un altro mezzo. | Usare il mezzo del blocco, o togliere il blocco. |
| K-CTR-075 | errore | Due blocchi incompatibili sulla stessa corsa | Due blocchi fissano la stessa corsa su due mezzi diversi in periodi che si sovrappongono. | Togliere uno dei due blocchi o separarne le date. |
| K-CTR-076 | errore | Persona con un ruolo diverso da quello del turno | Un turno da autista (o da secondo autista) e' fatto da una persona che non e' autista, o un turno da assistente da una persona che non e' assistente. Il ruolo e' un dato personale: il messaggio lo nasconde senza `--includi-dati-personali`. | Assegnare il turno a una persona con il ruolo giusto, o aggiungere il ruolo. |
| K-CTR-077 | avviso | Turno scoperto | In uno o piu' giorni nessuno dei tre modi (assegnazione del singolo giorno, servizio fisso, rotazione) da' una persona al turno. Il programma non inventa assegnazioni. | Aggiungere un'assegnazione, un servizio fisso o una riga di rotazione. |
| K-CTR-078 | avviso | Turno ricorrente scoperto per un fatto con le date | La persona che la rotazione o il servizio fisso danno al turno quel giorno non puo' farlo per un fatto con le date: assenza, fuori dalla disponibilita', prestito non valido, abilitazione o autorizzazione del committente scaduta. Il turno quel giorno e' scoperto. La posizione e' il fatto (l'assenza, la scadenza). Dal K-014 (scelta A del supervisore), senza i dati particolari, se il pacchetto ha un requisito che dipende dal tipo di servizio: lo stesso testo per ogni causa, senza il motivo, e la posizione e' la persona prevista. | Un'assegnazione del singolo giorno con un'altra persona (sostituzione). |
| K-CTR-079 | avviso | Turno ricorrente senza mezzo per un fatto con le date | Il mezzo scritto nel turno (o il mezzo abituale della persona) quel giorno non puo' fare il turno: fermo (revisione, manutenzione), autorizzazione all'uso (distrazione) non valida quel giorno, prestito non valido. Il turno quel giorno e' senza mezzo. Dal K-014 (scelta A del supervisore), senza i dati particolari, se il pacchetto ha un requisito che dipende dal tipo di servizio: lo stesso testo per ogni causa, senza il motivo, e la posizione e' il mezzo previsto. | Un'assegnazione del singolo giorno con un altro mezzo. |
| K-CTR-080 | avviso | Corsa senza turno | In uno o piu' giorni in cui la corsa c'e', nessun turno da autista la fa. | Mettere la corsa in un turno, o correggere i calendari. |
| K-CTR-081 | avviso | Preferenza di una persona non rispettata | Un turno va contro una preferenza della persona (giorni liberi, fascia oraria, turni da evitare, pausa massima). Una preferenza non e' mai un obbligo; se l'assegnazione e' del singolo giorno, la scelta dell'utente vince. | Guardare se si puo' dare il turno a un altro, o lasciarlo cosi'. |
| K-CTR-082 | avviso | Abbinamento autista-mezzo non rispettato | Con l'abbinamento "preferito" la persona guida un mezzo diverso dal suo mezzo abituale; oppure, con l'abbinamento "fisso", un'assegnazione del singolo giorno mette la persona su un altro mezzo (la scelta dell'utente vince). | Guardare se si puo' usare il mezzo abituale. |
| K-CTR-083 | avviso | Turno con il mezzo da assegnare | Il turno ha il mezzo "da assegnare" e in quel giorno nessuna assegnazione del singolo giorno gli da' un mezzo. | Scegliere il mezzo con un'assegnazione o scriverlo nel turno. |
| K-CTR-084 | avviso | Persona senza turni | Una persona (non ipotetica) non fa nessun turno in tutto il periodo del pacchetto. | Controllare se manca un'assegnazione, o se la persona non lavora piu'. |
| K-CTR-085 | avviso | Mezzo mai usato che non e' di scorta | Un mezzo (non ipotetico) non e' in nessun turno nel periodo e non e' segnato come mezzo di scorta (`scorta: true`). Si controlla solo se il pacchetto ha dei turni. | Segnarlo come mezzo di scorta, o toglierlo. |
| K-CTR-086 | avviso | Corsa con l'assistente dell'azienda senza persona assegnata | Una corsa ha l'assistente a bordo fornito dall'azienda (dal turno o dal contratto), ma nessun turno da assistente con una persona copre quella corsa quel giorno. | Aggiungere il turno da assistente con la persona. |
| K-CTR-087 | avviso | Assistente fornito da chi il contratto non dice | Il turno dice che l'assistente di una corsa lo fornisce l'azienda (o il committente), ma il contratto dice l'altro; oppure c'e' un turno da assistente dell'azienda su una corsa in cui il contratto dice che l'assistente e' del committente. La scelta scritta nel turno vince, ma va guardata. | Correggere il turno o il contratto. |
| K-CTR-088 | errore | Non e' un file normale | Al posto di un file del pacchetto c'e' qualcosa che non e' un file normale: un dispositivo del sistema (es. `/dev/zero`, che non finisce mai), una "pipe", o un collegamento che porta a una di queste cose. Leggerlo potrebbe bloccare il programma o esaurire la memoria: non viene letto. | Mettere al suo posto il file di dati. |
| K-CTR-089 | errore | Collegamento a un file fuori dalla cartella del pacchetto | Il file e' un collegamento (link simbolico) a un file che sta fuori dalla cartella del pacchetto: il pacchetto deve contenere tutti i suoi dati, e un collegamento preparato apposta potrebbe far leggere al programma un file qualsiasi del PC. Non viene letto. Un collegamento a un file dentro la cartella (anche in una sottocartella) va bene, e la cartella del pacchetto puo' essere a sua volta un collegamento (es. una cartella sincronizzata). | Copiare il file dentro la cartella del pacchetto. |
| K-CTR-090 | errore | Cartella al posto di un file del pacchetto | Nella cartella del pacchetto c'e' una cartella con il nome di un file del formato (es. `persone.json`). Il file conta come presente ma non letto: i controlli sul contenuto non partono, cosi' non ci sono errori a catena sui codici che quel file avrebbe dato. | Togliere o rinominare la cartella e mettere al suo posto il file. |
| K-CTR-091 | errore | Manca la cassaforte | Il manifesto (versione 2) dice che il pacchetto ha una cassaforte (`cassaforte` con il suo codice), ma il file `cassaforte.kzc` non c'e': i dati personali e particolari mancano (es. cartella copiata a meta'). E' un errore di forma: i controlli sul contenuto non partono, perche' i dati sarebbero incompleti. | Rimettere il file della cassaforte preso dalla stessa copia del pacchetto. |
| K-CTR-092 | errore | Cassaforte non dichiarata nel manifesto | Nella cartella c'e' il file `cassaforte.kzc`, ma il manifesto dice `"cassaforte": false` o e' della versione 1: il manifesto viene da un'altra copia del pacchetto, e senza la sua dichiarazione la cassaforte non si apre. Errore di forma. | Rimettere il manifesto di questa copia del pacchetto. |
| K-CTR-093 | errore | Cassaforte e file normali di chiusure diverse | Il numero della chiusura scritto nel manifesto (`cassaforte.generazione`) non e' quello della cassaforte: i file normali e la cassaforte vengono da copie diverse (es. una copia vecchia rimessa al suo posto) o una richiusura si e' interrotta a meta'. Errore di forma. | Rimettere la copia giusta, oppure rifare la richiusura (`kzero richiudi`). |
| K-CTR-094 | errore | Valore della cassaforte senza il suo elemento | Un valore della cassaforte e' legato al suo elemento con il codice (o con la chiave dichiarata nello schema, es. turno e data di un'assegnazione del giorno), mai con la posizione in un elenco: se nei file normali l'elemento e' stato tolto o cambiato dopo la chiusura, il valore non trova piu' il suo posto, oppure ne trova piu' d'uno (codice ripetuto). Il valore non viene messo da nessuna parte e il file non viene usato (errore di forma): mai un nome sulla persona sbagliata. | Rimettere l'elemento com'era, oppure correggere i dati con un'uscita in chiaro e una richiusura (`kzero esporta`, `kzero richiudi`). |
| K-CTR-095 | errore | Valore sia nella cassaforte sia in chiaro | Lo stesso campo di un elemento ha un valore nella cassaforte e uno scritto in chiaro nel file normale: non si sa quale vale. Il file non viene usato (errore di forma). | Togliere il valore in chiaro, oppure correggere i dati con un'uscita in chiaro e una richiusura. |
| K-CTR-096 | avviso | Dati personali o particolari in chiaro | Il pacchetto ha valori personali o particolari in chiaro (contati con le classi degli schemi) e il manifesto non dice `"dati_inventati": true`; oppure, accanto alla cassaforte, ci sono valori personali o particolari scritti in chiaro nei file normali (es. aggiunti dopo la chiusura). I dati veri stanno solo nella cassaforte (docs/sicurezza.md). Si ripete ogni volta che un comando legge il pacchetto. | Chiudere il pacchetto nella cassaforte (`kzero chiudi`) e cancellare la cartella in chiaro; oppure, accanto a una cassaforte, `kzero esporta` e `kzero richiudi`. |
| K-CTR-097 | avviso | Data di conservazione dei dati passata | La data di conservazione della cassaforte, scelta da chi l'ha chiusa, e' passata (GDPR art. 5 c. 1 lett. e): ogni apertura lo ricorda. E' l'unico controllo che usa l'orologio del PC (docs/sicurezza.md). | Cancellare la cassaforte (`kzero cancella`) se i dati non servono piu', oppure scrivere una data nuova (`kzero conservazione`) se c'e' un motivo per tenerli. |
| K-CTR-098 | avviso | Password da cambiare: chiavi nuove ricevute in una busta | Quando si toglie un utente le chiavi si rifanno e arrivano agli altri utenti in una busta, che si apre con la chiave segreta custodita nella loro fessura, cioe' con la loro password. Chi e' stato tolto e conosceva la password di un collega (scritta, detta, uguale a un'altra) potrebbe aprire la fessura del collega e poi la busta. Ogni apertura lo ricorda a chi ha ancora chiavi in una busta (in `kzero controlla` tra i problemi; in `kzero giornata`, `kzero registro` e nei comandi della cassaforte tra gli avvisi), finche' non cambia la password (docs/cassaforte.md, aggiunta 1 del K-010). | Cambiare la propria password (`kzero password`): la fessura si rifa' con le chiavi di adesso e una coppia di chiavi nuova, e le buste non servono piu'. |
| K-CTR-099 | avviso | Utente tolto: password da cambiare | Lo dice `kzero togli-utente`, a chi ha tolto l'utente: chi e' stato tolto, se conosceva la password di un altro utente, potrebbe aprire anche la cassaforte nuova. A chi ha tolto l'utente la cassaforte non lo ricorda piu' (la sua fessura ha gia' le chiavi nuove); agli altri si' (K-CTR-098). | Chi ha tolto l'utente cambia subito la sua password (`kzero password`); gli altri la cambiano alla prossima apertura. |
| K-CTR-100 | avviso | Password scritta da un altro utente | Lo dicono `kzero aggiungi-utente` e `kzero password --per-utente`: la password del nuovo utente (o quella nuova di chi l'aveva persa) l'ha scritta un'altra persona, che quindi la conosce. | Al primo uso, l'utente cambia la sua password (`kzero password`), cosi' la conosce solo lui o lei. |
| K-CTR-101 | avviso | Categorie di tempo non dette (aziende.json versione 1) | Un'azienda con turni ha un file aziende.json della versione 1: i tipi di attivita' non hanno la categoria di tempo e le soste non scritte tra due elementi della giornata non dicono come contano. Per prudenza le attivita' contano come altre mansioni (mai interruzione o riposo) e le soste come disponibilita'; le violazioni che vengono solo da questa prudenza sono avvisi. Un avviso per azienda, con l'elenco dei tipi. | Portare aziende.json alla versione 2: la categoria `tempo` di ogni attivita' e `soste_non_scritte` (docs/formato-dati.md). |
| K-CTR-102 | avviso | Regime non determinabile: corsa senza i km del percorso | Una corsa fatta in un turno non ha i km del percorso (ne' sui passaggi ne' nei km totali) e le norme dell'azienda hanno un regime che dipende dal percorso (es. il Reg. 561/2006: linea fino a 50 km esclusa). Per prudenza si controlla come se il regime valesse, con avvisi da confermare. | Scrivere i km della corsa (passaggi o `km_totali`). |
| K-CTR-103 | avviso | Turno che attraversa il cambio dell'ora | Un turno comincia prima e finisce dopo l'ora del cambio (ora legale, date nelle norme: `cambi_ora`): le durate del programma sono differenze tra orari scritti e possono avere un'ora in piu' o in meno. | Controllare a mano le durate di quel turno quel giorno. |
| K-CTR-104 | avviso | Regola sugli orari verificata solo in parte | Una regola guarda giorni fuori dal periodo del pacchetto (la prima o l'ultima settimana, una media su 4 settimane o 4 mesi, il triennio delle giornate a chiamata, le 24 ore dopo l'ultimo giorno): con i dati che ci sono non e' violata, ma non si puo' dire "regolare". Una riga per regola, con le persone e i giorni. | Controllare con i turni di prima o di dopo (un pacchetto con un periodo piu' lungo, o le giornate a chiamata della persona). |
| K-CTR-105 | avviso | Fermo minimo del rientro dentro le soste contate come lavoro | Il fermo minimo della chiave del rientro (dell'azienda o della persona) non supera le soste che una regola conta per intero come lavoro (L. 138/1958 art. 6: fino a 30 minuti). Non e' vietato (supervisore, 20/10): in un rientro cosi' breve il tempo fermo resta lavoro pagato. | Alzare il fermo minimo oltre le soste contate, se si vuole che il rientro tolga lavoro. |
| K-CTR-106 | avviso | Scelta sugli orari piu' larga della legge | Una scelta dell'azienda o della persona (es. lavoro massimo 11 ore) e' piu' larga di una regola di legge delle norme: la legge resta sopra e si controlla lo stesso. | Allineare la scelta alla legge, oppure lasciarla sapendo che non allenta la legge. |
| K-CTR-107 | avviso | Dipendente senza nessuna legge sugli orari nei dati | Una persona con un rapporto da dipendente lavora in giorni in cui nessun regime delle norme sugli orari vale per lei (es. un dipendente che guida un'auto: D.Lgs. 66/2003, non nei dati). Gli orari di quei giorni non si giudicano: non vuol dire "regolare". | Scrivere nelle norme il regime che vale (docs/formato-dati.md, `regimi`). |
| K-CTR-108 | avviso | Caso di una legge sugli orari che il programma non tratta | Un turno ha un caso che il regime segna tra i `casi_non_trattati` (oggi la multipresenza del Reg. 561/2006: piu' autisti a bordo). | Controllare a mano le regole di quel caso. |
| K-CTR-109 | avviso | Giornate di lavoro vicine al limite | Le giornate di lavoro della persona in un periodo mobile (es. 400 in tre anni per il lavoro a chiamata, D.Lgs. 81/2015 art. 13) sono vicine al limite, entro il margine scelto dall'azienda (`margine_giornate_massime`). | Tenere conto del limite nel piano; per il lavoro a chiamata, oltre il limite il rapporto cambia. |
| K-CTR-110 | errore | Lavoro oltre una regola sugli orari | Con la lettura certa della legge (o del contratto collettivo) e un regime che vale con certezza, il lavoro supera il massimo: della giornata, delle 24 ore, della settimana, del mese, in media, di fila senza pausa, le pause che mancano, con il lavoro notturno, l'ampiezza della giornata, le giornate in un periodo, i giorni di fila. Il lavoro si conta come dice il regime (es. lavoro effettivo della L. 138, orario di lavoro del D.Lgs. 234). Errore del piano: non blocca `kzero giornata` e `kzero ore`. | Cambiare i turni o chi li fa (es. un'assegnazione del singolo giorno). |
| K-CTR-111 | avviso | Lavoro forse oltre una regola sugli orari (da confermare) | Come K-CTR-110, ma solo con una lettura prudente o con un regime, un rapporto, un tipo di servizio, un mezzo o i km da confermare: il messaggio dice perche'. | Far confermare il caso (REGOLE.md, elenco per il consulente del lavoro) e, se vale, cambiare i turni. |
| K-CTR-112 | avviso | Straordinario | Il lavoro supera il normale ma non il massimo di una regola con lo straordinario (es. tra 8 e 10 ore della L. 138): su un'assegnazione del singolo giorno il messaggio dice l'obbligo (es. la denuncia entro 48 ore); su un turno ricorrente cosa dice la legge dello straordinario non saltuario (da confermare), e se l'azienda ha le speciali esigenze nei dati il loro riferimento. | Fare quello che chiede la legge, oppure cambiare il turno. |
| K-CTR-113 | errore | Guida oltre una regola sugli orari | Con la lettura certa e un regime certo, la guida supera il massimo: di fila senza l'interruzione che azzera il conto, tra due riposi giornalieri (con le estensioni ammesse), nella giornata, nella settimana, in due settimane, nel mese. Errore del piano. | Cambiare i turni o aggiungere le interruzioni. |
| K-CTR-114 | avviso | Guida forse oltre una regola sugli orari (da confermare) | Come K-CTR-113, ma solo con una lettura prudente o con qualcosa da confermare: il messaggio dice perche'. | Far confermare il caso e, se vale, cambiare i turni. |
| K-CTR-115 | errore | Riposo giornaliero sotto una regola sugli orari | Con la lettura certa e un regime certo, il riposo giornaliero manca o e' troppo corto: nelle 24 ore dall'inizio della giornata, entro 24 ore dalla fine del riposo precedente (regolare, frazionato nell'ordine, ridotto), troppi riposi ridotti tra due settimanali, la media, tra due giornate. Errore del piano. | Spostare l'inizio o la fine dei turni, o cambiare chi li fa. |
| K-CTR-116 | avviso | Riposo giornaliero forse sotto una regola sugli orari (da confermare) | Come K-CTR-115, ma solo con una lettura prudente o con qualcosa da confermare: il messaggio dice perche'. | Far confermare il caso e, se vale, cambiare i turni. |
| K-CTR-117 | errore | Riposo settimanale sotto una regola sugli orari | Con la lettura certa e un regime certo, il riposo settimanale manca: una settimana senza riposo (un riposo a cavallo di due settimane conta in una sola), due settimane senza un riposo regolare, il riposo che comincia oltre i periodi di 24 ore ammessi, una riduzione non compensata in tempo. Errore del piano. | Dare il riposo settimanale nel piano (es. un'assegnazione del singolo giorno per liberare la persona). |
| K-CTR-118 | avviso | Riposo settimanale forse sotto una regola sugli orari (da confermare) | Come K-CTR-117, ma solo con una lettura prudente o con qualcosa da confermare; anche il cumulo di due riposi settimanali, che la regola ammette con un avviso. | Far confermare il caso e, se vale, cambiare i turni. |
| K-CTR-119 | errore | Ore massime del contratto della persona superate | Il lavoro della persona supera le ore massime del suo contratto (`ore[].massime`: giorno, settimana, mese), contate come dice il regime che vale quel giorno (senza regime: guida, altre mansioni e disponibilita'). Errore del piano. | Cambiare i turni o chi li fa. |
| K-CTR-120 | avviso | Ore massime del contratto della persona forse superate (da confermare) | Come K-CTR-119, ma solo con il conteggio prudente o con un regime da confermare. | Far confermare il caso e, se vale, cambiare i turni. |
| K-CTR-121 | errore | Limite rigido dell'azienda o della persona superato | Una scelta dell'azienda o della persona con la forza `limite` (lavoro massimo, guida massima, ampiezza massima, riposo minimo tra due giornate, giorni di fila) e' superata su un turno ricorrente. Errore del piano. | Cambiare i turni, oppure cambiare la scelta. |
| K-CTR-122 | avviso | Scelta dell'azienda o della persona non rispettata | Come K-CTR-121, ma per una preferenza, oppure per un limite su un'assegnazione del singolo giorno (la scelta dell'utente vince). | Valutare se cambiare il turno. |
| K-CTR-123 | errore | Rientro non giustificato (limite rigido) | Tra due corse la persona va in una rimessa o in un ricovero, resta li' e torna, ma con la chiave del rientro (fermo minimo, fattore della guida a vuoto in piu', km a vuoto in piu' al massimo) il rientro non e' giustificato; la chiave e' un limite rigido e il turno e' ricorrente. Il messaggio dice il perche' con i numeri. Errore del piano. | Fare la pausa sul posto, oppure cambiare il turno. |
| K-CTR-124 | avviso | Rientro non giustificato | Come K-CTR-123, ma la chiave e' una preferenza oppure il turno e' un'assegnazione del singolo giorno. | Valutare se fare la pausa sul posto. |
| K-CTR-125 | avviso | Rientro non giudicato: servono le distanze o i km | Il luogo dopo il rientro e' diverso da quello prima e, senza le distanze, non si sa quanta guida a vuoto e' in piu' rispetto alla corsa diretta: il rientro non e' giustificato con certezza (nemmeno contando tutti i trasferimenti come in piu') ne' non giustificato con certezza. Oppure la chiave ha i km massimi e i trasferimenti non hanno i km. Mai "giustificato". | Scrivere i km a vuoto dei trasferimenti; le distanze arriveranno con il loro adattatore. |
| K-CTR-126 | errore | Regola sugli orari scritta in modo incoerente | Un regime o una regola delle norme e' scritto in modo che il programma non puo' contare: due conteggi del lavoro, regole sul lavoro senza il conteggio, condizioni prese da un regime che le prende a sua volta da un altro, guida tra due riposi senza il riposo giornaliero "24_ore_dalla_fine_del_riposo", normale oltre il massimo, estensione che non supera il massimo, riposo ridotto oltre il minimo, normale senza lo straordinario, riposi ridotti tra due settimanali senza il riposo settimanale, fascia notturna vuota. | Correggere il regime nelle norme (docs/formato-dati.md). |
| K-CTR-127 | errore | Regola seguita per scelta (tachigrafo) superata: limite rigido | L'azienda segue per scelta un regime anche dove la legge lo esclude (modo `tachigrafo`, es. il Reg. 561/2006 sulle linee fino a 50 km) con la forza `limite`, e con la lettura certa una regola di quel regime e' superata su un turno ricorrente. La legge (es. la L. 138) resta sopra e si controlla come sempre. Errore del piano. | Cambiare i turni, oppure la scelta. |
| K-CTR-128 | avviso | Regola seguita per scelta (tachigrafo) non rispettata | Come K-CTR-127, ma la scelta e' una preferenza, oppure il turno e' un'assegnazione del singolo giorno, oppure la regola e' superata solo con la lettura prudente: il messaggio dice perche'. | Valutare se cambiare il turno. |
| K-CTR-129 | avviso | Forzatura dell'azienda: OUT per scelta cosciente | L'azienda ha scritto `out` con una forzatura su una corsa o un servizio, per i casi in cui con i dati scritti vale il regime (es. il Reg. 561/2006 per i km del percorso); se non ce n'e' nessuno, anche K-CTR-134. Sempre visibile, con chi, quando e perche': il programma pianifica come ha scelto l'azienda (nella lettura certa la corsa e' esclusa), ma non dice mai "regolare"; nella lettura prudente vale la legge e le violazioni sono avvisi con il motivo della forzatura. | Controllare che la forzatura sia giusta (es. i km del percorso) e correggere i dati, oppure toglierla. |
| K-CTR-130 | avviso | Rischio di una forzatura dell'azienda | Le violazioni che ci sarebbero se la forzatura (K-CTR-129) fosse sbagliata: quante, di quali regole, per quante persone, in quali giorni. Sono anche avvisi delle persone, con il motivo "forzatura dell'azienda". | Come K-CTR-129. |
| K-CTR-131 | avviso | Dichiarazione dell'azienda: escluso dal regime | L'azienda dichiara escluso dal regime un servizio o una corsa dove l'esclusione e' da confermare (es. un servizio solo per disabili che per l'azienda e' un servizio scolastico speciale), con chi, quando e perche'. Da li' il programma lo tratta come escluso con certezza: una sola nota, senza gli avvisi "da confermare" su ogni corsa. | Tenere la dichiarazione aggiornata. |
| K-CTR-132 | avviso | OUT dove la legge vuole il regime: vale la legge | La scelta `out` (per il tipo di servizio, il servizio, la corsa, o l'impostazione delle scelte diverse) cade su una corsa dove, con i dati scritti, vale il regime: la legge vince e si controlla come sempre. | Correggere i dati della corsa, oppure scrivere una forzatura cosciente. |
| K-CTR-133 | avviso | Corsa con servizi con scelte diverse (OUT e tachigrafo) | I servizi di una corsa (o i loro tipi) hanno scelte diverse e una e' il tachigrafo: decide l'impostazione dell'azienda (`tipi_diversi`, di base la piu' prudente, il tachigrafo). | Scrivere la scelta per quella corsa. |
| K-CTR-134 | avviso | Forzatura che non serve | Calcolando gli orari, il programma vede che una forzatura (K-CTR-129) non cambia niente nel periodo del pacchetto: dove vale, con i dati scritti il regime non vale con certezza (se e' da confermare serve la dichiarazione, non la forzatura), oppure non c'e' nessun giorno in cui valga per una corsa fatta da una persona (la corsa non c'e', non la fa nessuno, la forzatura e' finita). K-011 aggiunta 2: il programma dice all'azienda quando sbaglia. | Togliere la forzatura, oppure scrivere la dichiarazione dove l'esclusione e' da confermare. |
| K-CTR-135 | avviso | Dichiarazione che non serve | Calcolando gli orari, il programma vede che una dichiarazione (K-CTR-131) non cambia niente nel periodo del pacchetto: dove vale, l'esclusione dal regime non e' da confermare, oppure non c'e' nessun giorno in cui valga per una corsa fatta da una persona. Dato particolare, come la dichiarazione. | Togliere la dichiarazione. |
| K-CTR-136 | avviso | Nome di una persona o di una casa in un testo comune | Un testo comune (sopra, "Testi comuni") contiene il nome intero di una persona dei dati (personale, passeggero, committente privato) o di una casa, oppure, in un testo delle cose di una persona, una parola del suo nome di almeno 3 lettere. Varianti 2 e 3 per chi e' legato a un luogo sensibile; variante 4: un falso allarme di questo controllo che non spegne piu' niente. Richiede tutti e due i permessi. | Scrivere il testo senza il nome; se e' un caso, scrivere un falso allarme con il motivo (pacchetto.json, falsi_allarmi); togliere un falso allarme che non serve piu'. |
| K-CTR-137 | avviso | Parola sulla salute in un testo comune | Un testo comune contiene una parola o un'espressione degli elenchi delle parole sulla salute (norme del paese e azienda, versione 4). Non per norme e regolamenti, ne' per i testi di un luogo sensibile e della sua scuola o centro. Variante 1: un falso allarme che non spegne piu' niente. | Scrivere il testo senza quelle parole (il tipo di servizio e di gruppo va nel suo campo, riservato); se non parla di salute, un falso allarme con il motivo. |
| K-CTR-138 | avviso | Luogo con una parola sulla salute nel nome, non segnato sensibile | Un luogo pubblico non segnato sensibile ha una parola degli elenchi nel nome o in un nome alternativo: forse e' un luogo sensibile. Variante 1: luoghi.json della versione 1, che non puo' segnarlo. Variante 2: un falso allarme che non spegne piu' niente. | Segnare il luogo sensibile (luoghi.json versione 2); se non lo e', un falso allarme con il motivo. |
| K-CTR-139 | errore | Profilo di lettura ambiguo o incoerente | Nel profilo di lettura di un elenco utenti (`profili_elenchi.json`, K-019): una sigla di tratta, di giorno o di periodo, un titolo di colonna o una ditta ripetuti (anche scritti con maiuscole o accenti diversi), un giorno con due sigle, un periodo che rimanda a una tratta che il profilo non ha, una parola che vuol dire sia attivo sia sospeso, una sigla che e' sia di un periodo sia di un giorno. Il file del committente non si saprebbe leggere senza indovinare. | Correggere il profilo. |
| K-CTR-140 | errore | Elenco utenti incoerente con il suo profilo | L'elenco di un committente (`elenco_utenti.json`) dice un profilo di un altro committente, oppure un utente ha una tratta (nelle tratte, negli orari o negli sblocchi) o un periodo che il profilo non ha, o la stessa tratta due volte, o due modifiche a mano della stessa colonna degli orari (K-020); dal K-027 un punto o un periodo "non frequenta" di una tratta che il profilo non ha, i punti della stessa tratta due volte, la storia dei punti non in ordine, sblocchi della stessa tratta o periodi "non frequenta" che si sovrappongono, due regole con lo stesso passaggio negli stessi giorni. Di solito l'elenco e' stato scritto a mano, o il profilo e' cambiato dopo la lettura. | Rileggere il file con il profilo giusto (`kzero leggi-elenco`), o correggere il profilo. |
| K-CTR-141 | errore | Codice di un utente dell'elenco usato da un altro elemento | Il codice di un utente dell'elenco (U-000001...) e' anche il codice di un altro elemento del pacchetto: i codici dell'elenco sono unici in tutto il pacchetto (il programma li da' saltando quelli usati). | Cambiare il codice dell'altro elemento. |
| K-CTR-142 | errore | Due utenti con lo stesso nome nella stessa scuola | Due utenti dello stesso elenco hanno lo stesso nome (normalizzato come i nomi dei luoghi) nella stessa scuola: una lettura del file non saprebbe quale dei due e' quello di una riga, e quelle righe si fermerebbero (K-CTR-148). Variante 1 (K-020): contando il nome o la scuola di prima di una correzione a mano, con cui la lettura ritrova l'utente. Richiede tutti e due i permessi. | Correggere l'elenco (es. il nome com'e' nel file del committente: `kzero cambia-in-elenco`). |
| K-CTR-143 | avviso | Andata senza ritorno in un giorno | Un utente dell'elenco ha l'andata (una tratta con il verso andata nel profilo) ma nessun ritorno in un giorno della settimana, in tutto o in una parte dell'anno (es. il ritorno del pomeriggio solo in due periodi, e niente in mezzo). | Controllare gli orari del file con il committente; se e' giusto cosi', non serve fare niente. |
| K-CTR-144 | avviso | Due orari dello stesso giorno con date che si sovrappongono | Un utente ha nello stesso giorno della settimana due orari della stessa tratta con date che si sovrappongono e ore diverse (es. il ritorno di mezzogiorno alle 13:00 tutti i giorni e alle 12:00 il mercoledi'). | Controllare gli orari del file con il committente. |
| K-CTR-145 | avviso | Date di un orario fuori dall'anno della scuola | Le date scritte nel file per un orario (non "tutto l'anno") escono dai periodi degli orari della scuola dell'utente (scuole.json): forse una data scritta male, o un anno scolastico sbagliato nel comando. | Controllare il file, o rileggerlo con l'anno scolastico giusto (`--anno-scolastico`). |
| K-CTR-146 | avviso | Sblocco che forse non serve piu' | Uno sblocco di un utente ora attivo (ha gia' diritto al servizio), oppure di una tratta che il committente non gli da' piu' (non e' nei percorsi). | Togliere lo sblocco (`kzero sblocco --togli`) se non serve. |
| K-CTR-147 | avviso | Utente non piu' nell'elenco del committente | Un utente che il committente non manda piu' (lettura completa) resta nell'elenco "fuori elenco" perche' ha uno sblocco (una lettura non cancella mai uno sblocco); non entra mai nel piano. Variante 1: non ha piu' sblocchi e se ne andra' alla prossima lettura completa. | Togliere gli sblocchi che non servono piu' (`kzero sblocco --togli`). |
| K-CTR-148 | errore | Riga illeggibile del file del committente | Solo in `kzero leggi-elenco`: una riga del file non si legge (varianti in "Elenco utenti del committente"). Riga e colonna, mai il valore (tranne il nome della scuola, che e' pubblico). La riga non si applica, le altre si'; un utente gia' nell'elenco resta com'e'; con un elenco completo le uscite non si applicano (K-CTR-151). | Correggere il file (o chiedere al committente), oppure il profilo o i codici esterni delle scuole. |
| K-CTR-149 | errore | Righe con lo stesso nome nella stessa scuola | Solo in `kzero leggi-elenco`: due o piu' righe hanno lo stesso nome nella stessa scuola; oppure (variante 1, K-020) due o piu' righe ritrovano lo stesso utente, una con il nome o la scuola di oggi e una con quelli di prima di una correzione a mano. Il programma non indovina: quelle righe si fermano (contano come illeggibili: in una lettura completa nessuna uscita, K-CTR-151) e gli utenti gia' nell'elenco restano come sono. | Distinguere gli utenti a mano nell'elenco (`kzero cambia-in-elenco`, o aggiungere quello che manca con `kzero aggiungi-in-elenco`), oppure chiedere al committente il file giusto, poi rileggere. |
| K-CTR-150 | avviso | Forse lo stesso utente, scritto diverso | Solo in `kzero leggi-elenco`: un utente nuovo e un utente che il file non ha piu' hanno la stessa casa (comune, frazione, via e civico) e la stessa scuola (variante 0), oppure lo stesso nome e la stessa casa in scuole diverse (variante 1, es. il passaggio dalla primaria alle medie). Nessuna unione automatica. | Controllare: se e' lo stesso, correggere a mano. |
| K-CTR-151 | avviso | Elenco completo con righe illeggibili: uscite non applicate | Solo in `kzero leggi-elenco`: l'elenco e' completo ma alcune righe non si leggono, quindi chi non e' nel file non esce (potrebbe essere in una riga illeggibile). | Correggere le righe e rileggere il file. |
| K-CTR-152 | avviso | Fermata indicata non riconosciuta | Solo in `kzero leggi-elenco`: la fermata scritta nel file non e' un luogo del pacchetto, ne' per il codice esterno del profilo ne' per il nome (o un nome alternativo) tra i luoghi del comune della casa dell'utente, oppure ce n'e' piu' d'uno: resta il testo, dato personale. | Aggiungere il codice esterno o il nome alternativo al luogo (`luoghi.json`). |
| K-CTR-153 | avviso | Modifica a mano non ancora confermata dal file | Un campo di un utente dell'elenco e' stato cambiato a mano (K-020: es. una mail del committente) e nessun file del committente lo ha ancora confermato: dice il campo, la data e il riferimento. Alla prossima lettura: file uguale al valore a mano = confermato; file uguale al valore di prima = il file non e' ancora aggiornato, resta il valore a mano (K-CTR-156); un terzo valore = vince il file (K-CTR-157). Variante 1: un utente fuori elenco rimesso a mano nell'elenco, che nessun file ha ancora riportato (resta nell'elenco, con i suoi sblocchi). | Niente: si risolve da solo con il file del committente. Se il file non arriva, chiederlo. |
| K-CTR-154 | avviso | Utente aggiunto a mano, non ancora nel file | Un utente aggiunto a mano (K-020) non e' ancora in un file del committente: resta anche se una lettura completa non lo ha, finche' il file lo porta (da li' vale il file, tranne i campi cambiati a mano dopo l'aggiunta) o finche' lo si toglie a mano. | Niente; se non doveva esserci, `kzero togli-da-elenco` o `kzero cancella-da-elenco`. |
| K-CTR-155 | avviso | Utente tolto a mano | Un utente tolto a mano (K-020): non entra piu' nel piano e se ne va davvero, con i suoi sblocchi (variante 1), alla prima lettura completa del file senza di lui e senza righe illeggibili. | Niente; per annullare, `kzero rimetti-in-elenco`. |
| K-CTR-156 | avviso | Il file ha ancora il valore di prima: resta il valore a mano | Solo in `kzero leggi-elenco`: per un campo cambiato a mano il file ha ancora il valore di prima, quindi non e' ancora aggiornato: resta il valore a mano (e la modifica resta da confermare). Variante 1: un utente rimesso a mano nell'elenco che il file completo non ha (per il file e' ancora fuori): resta nell'elenco. | Niente; se il file dovrebbe essere aggiornato, chiedere al committente. |
| K-CTR-157 | avviso | Il file ha un valore nuovo: vince sulla modifica a mano | Solo in `kzero leggi-elenco`: per un campo cambiato a mano il file ha un terzo valore, diverso sia da quello a mano sia da quello di prima: il committente l'ha cambiato dopo, vince il file (la modifica a mano e il valore di prima si cancellano). Variante 1: una colonna degli orari cambiata a mano che il profilo non ha piu'. | Controllare il valore; se non e' giusto, cambiarlo di nuovo a mano. |
| K-CTR-158 | avviso | Utente aggiunto a mano, ora nel file: vale il file | Solo in `kzero leggi-elenco`: un utente aggiunto a mano ora e' nel file, con un campo diverso da quello scritto all'aggiunta (e non cambiato a mano dopo): vale il file. | Controllare il campo; se non e' giusto, cambiarlo a mano. |
| K-CTR-159 | avviso | Utente tolto a mano che il file ha ancora | Solo in `kzero leggi-elenco`: un utente tolto a mano e' ancora nel file: resta fuori (nessun suo campo si aggiorna) e se ne andra' alla prima lettura completa senza di lui. | Niente; se deve restare, `kzero rimetti-in-elenco`. |
| K-CTR-160 | errore | Scheda dei servizi che non si legge | Solo in `kzero leggi-schede`: una scheda del file non si legge (varianti sopra, "Schede dei servizi"): si ferma, con il Nr, il foglio, la riga e la colonna, mai il valore. Le altre schede vanno avanti. Le varianti 48-50 (K-024: tipo per scheda, numero dei disabili) rivelano un dato particolare. | Correggere la copia nel modello (o il pacchetto: codici esterni, profilo) e rileggere il file. |
| K-CTR-161 | errore | Riga senza la sua scheda | Solo in `kzero leggi-schede`: una riga del foglio delle fermate, delle date o (K-023) delle interruzioni ha il Nr vuoto o di una scheda che non c'e'. | Scrivere il Nr giusto. |
| K-CTR-162 | errore | Scheda con l'attivazione prima della presa in carico, senza una scelta | Solo in `kzero leggi-schede`: l'attivazione e' prima di `--data` e il programma non sceglie da quando vale la scheda: si ferma, e il messaggio elenca le scelte. | `--validita attivazione`, `presa-in-carico` o una data (per tutto il file), oppure `--validita-scheda` per una scheda. |
| K-CTR-163 | avviso | Tot Giorni diverso dai giorni del calendario | In `kzero leggi-schede` (schede scritte) e, dal K-025, in `kzero controlla` (ogni versione del registro, varianti 2 e 3, con la versione; il calendario di base del pacchetto di oggi): Tot Giorni della scheda e' diverso dai giorni del calendario della scheda (base, periodo, giorni segnati e, dal K-023, interruzioni, contate come insieme di giorni: un giorno gia' fuori dal calendario di base non si toglie due volte) nel periodo: uno dei due calendari e' diverso. La scheda va avanti. | Controllare il calendario del pacchetto (o la copia). |
| K-CTR-164 | avviso | Date della scheda fuori dai giorni segnati o dal calendario | In `kzero leggi-schede` (schede scritte) e, dal K-025, in `kzero controlla` (ogni versione del registro, variante 1): con la cadenza a date elencate, una o piu' date non cadono in un giorno con la X o non sono giorni del calendario di base. Valgono le date. | Controllare la copia. |
| K-CTR-165 | avviso | Scheda nuova o modifica che non torna con il registro | Solo in `kzero leggi-schede`: "scheda nuova" con un ID gia' nel registro (si legge come versione nuova), o "modifica" con un ID mai visto (si legge come scheda nuova). Dal K-025 solo quando la scheda diventa davvero una scheda nuova o una versione nuova: mai su una scheda uguale all'ultima versione. | Controllare che non manchi una scheda. |
| K-CTR-166 | avviso | Scheda gia' finita prima della presa in carico | Solo in `kzero leggi-schede`: la disattivazione e' prima di `--data`: la scheda ha solo giorni passati. | Niente, se e' voluto. |
| K-CTR-167 | avviso | Stesso ID con un Nr diverso | Solo in `kzero leggi-schede`: una scheda ha l'ID di una scheda del registro ma un altro Nr: si legge come versione nuova. | Controllare l'ID. |
| K-CTR-168 | avviso | Versione nuova da una data prima della presa in carico | Solo in `kzero leggi-schede`: la data scelta per una versione nuova e' prima di `--data`: quante giornate prima della presa in carico cambiano e (variante 1) quali versioni si tolgono. | Niente, se la scelta e' giusta. |
| K-CTR-169 | avviso | Schede dello stesso servizio con periodi che si sovrappongono | Due schede del registro (ID diversi) dello stesso servizio (il numero prima della barra) valgono negli stessi giorni. Mai unite. | Controllare: forse una va tolta (`kzero togli-scheda`). |
| K-CTR-170 | avviso | Elemento di una scheda diverso dalla scheda | Il servizio, il gruppo, la corsa o il calendario di una versione di una scheda non sono piu' quelli che la scheda da' (i dati comuni che vengono dalla scheda: cambiati a mano), oppure (variante 1) non ci sono. | Niente, se la modifica e' voluta: la versione dopo della scheda li rifara' dalla scheda. |
| K-CTR-171 | avviso | Accompagnatore che manca su una corsa di una scheda | Su una corsa fatta da una scheda, in un tratto con qualcuno a bordo, vale una condizione della regola `assistente_a_bordo` del regolamento del contratto e l'accompagnatore non e' a bordo (variante 1: la condizione dipende dai posti del mezzo, che la scheda non dice; 2 e 3 come 0 e 1, con una condizione sul tipo). Dal K-026, con il mezzo della scheda: variante 4 (5 con una condizione sul tipo), la condizione con i posti vale con i posti del mezzo della scheda riconosciuto (con i posti uguali o meno della soglia quella condizione non vale); 6 (7), la condizione dipende dai posti e il mezzo scritto sulla scheda non e' riconosciuto o non c'e' piu' nel pacchetto (K-CTR-180). Una condizione senza i posti vince su quelle con i posti. | Controllare la scheda: il servizio va fatto con l'accompagnatore. |
| K-CTR-172 | avviso | Pezzo di una corsa di una scheda con i km non noti | Un turno ha un pezzo di una corsa fatta da una scheda e un capo del pezzo (variante 0) o tutti e due (variante 1) non hanno km (i km di una riga coprono il tratto dalla riga prima che ha dei km): i km del pezzo non si sanno. Nella giornata (K-022, versione 6) sono "non noti" (null), anche nei passaggi del pezzo, e i totali sono la somma dei km noti, "almeno", con quanti pezzi non sono contati. | Usare la corsa intera, o spezzarla in un punto con i km. |
| K-CTR-173 | errore | Profilo delle schede ambiguo | Nel profilo delle schede una parola vuol dire due cose (es. "sale" e "scende") o c'e' due volte, o un giorno ha due colonne; dal K-024 (variante 6) la stessa parola in due regole del tipo che guardano la stessa colonna, o due volte in una regola (non servono i tipi: e' un controllo comune). | Correggere il profilo (profili_schede.json). |
| K-CTR-174 | errore | Registro delle schede incoerente | Due schede del registro con lo stesso ID, o una versione che finisce prima di cominciare o non viene dopo quella di prima. | Il registro lo scrivono i comandi: rifare la lettura; se e' stato cambiato a mano, rimetterlo com'era. |
| K-CTR-175 | avviso | Stesso luogo due volte nella domanda di un gruppo | (K-022) Nella domanda di un gruppo lo stesso luogo c'e' in due voci (il formato non lo vieta). Avviso di pulizia: i confronti per luogo (K-CTR-031 con i passeggeri, K-CTR-042 con le corse) sommano gia' le voci dello stesso luogo e non danno problemi falsi. Un avviso per luogo, sulla seconda voce. La lettura delle schede scrive un luogo una volta sola. | Unire le voci in una sola, con salgono e scendono (e carrozzine e ausili piegati) sommati. |
| K-CTR-176 | avviso | Scheda che finisce o comincia a un punto di trasbordo, senza la sua scuola | (K-023) In `kzero leggi-schede` (schede scritte) e, dal K-025, in `kzero controlla` (ogni versione del registro, varianti 4-7 come 0-3; 8 e 9, andata e ritorno: il luogo non e' piu' un punto di trasbordo autorizzato, la coincidenza non vale e rileggendo il file la scheda si fermerebbe): una scheda con una scuola sola nell'intestazione non ha la riga della scuola, e la corsa finisce (andata, variante 0) o comincia (ritorno, variante 1) in un punto di trasbordo autorizzato dove scende (o sale) almeno una persona, accompagnatore escluso: chi viaggia prosegue su un'altra corsa (coincidenza). La scheda si legge e il gruppo tiene la sua scuola; il legame con l'altra corsa non e' ancora controllato. Varianti 2 e 3 come 0 e 1, con il punto autorizzato solo a voce. In ogni altro caso la scuola senza la sua riga ferma la scheda (K-CTR-160 variante 32). | Controllare a mano che l'altra corsa (es. la scheda che passa dal punto di trasbordo e arriva alla scuola) prenda la persona dopo. |
| K-CTR-177 | avviso | Numero dei disabili di una scheda che non torna con il tipo | (K-024) Nella lettura di una scheda (con il tipo scelto) e in `kzero controlla` (la copia di ogni versione con il tipo del suo servizio): variante 0, tipo disabili con 0 disabili; 1, disabili a bordo di un servizio scolastico, di linea o NCC (promiscuo di fatto: il gruppo non si divide); 2, tipo disabili con a bordo anche persone che non sono disabili (accompagnatore escluso). Niente con il tipo `altro` o con il numero non scritto. Rivela un dato particolare: senza il permesso si conta soltanto; richiede i dati particolari (senza, non verificato). | Controllare il tipo (e la regola del profilo che lo da') e il numero sulla scheda. |
| K-CTR-178 | avviso | Profilo delle schede alla versione 1 o 2 | (K-024) In `kzero controlla`, per ogni profilo di `profili_schede.json` alla versione 1 o 2, di qualsiasi tipo: il tipo che il profilo da' ai servizi e' un dato comune, e insieme al registro delle schede dice il tipo di ogni scheda a chi non puo' leggere i dati particolari. Il messaggio non dice il tipo. | Passare alla versione 3 (cambiare `"schema_versione"`; con un pacchetto chiuso, `kzero esporta` e `kzero richiudi`). |
| K-CTR-179 | avviso | Scheda uguale a una versione di prima, non all'ultima | (K-025) Solo in `kzero leggi-schede`: una scheda con un ID del registro e' uguale a una versione di prima (la piu' recente con lo stesso contenuto), non all'ultima: si legge come versione nuova (tornare com'era e' un cambio vero), ma forse il file e' vecchio (es. il file del mese prima preso per sbaglio). | Controllare il file: se e' vecchio, rileggere quello giusto prima di scrivere; se il committente ha davvero rimesso la scheda com'era, niente. |
| K-CTR-180 | avviso | Mezzo della scheda non riconosciuto, o in prestito solo per una parte dei giorni | (K-026) Il mezzo della scheda (la targa scritta dal committente, colonna del profilo alla versione 4) si riconosce solo tra i mezzi dell'azienda del contratto e quelli di altre aziende in prestito a lei nei giorni di servizio della versione; mai i mezzi ipotetici; mai indovinato. In `kzero leggi-schede` (schede scritte, o uguali a cui la lettura aggiunge il mezzo): variante 0, nessun mezzo con quella targa; 1, la targa e' di un mezzo di un'altra azienda senza prestito all'azienda del contratto nei giorni di servizio della versione; 2, la targa e' su piu' mezzi del pacchetto (il programma non sceglie); 3, mezzo riconosciuto, ma il prestito non copre tutti i giorni di servizio della versione (quanti e il primo); 4, la cella comincia con la targa di un mezzo e ha altro dopo (nel modello va solo la targa). Nelle varianti 0, 1, 2 e 4 il mezzo non e' riconosciuto. In `kzero controlla`, su ogni versione del registro, con il pacchetto di oggi e il periodo di oggi della versione (un avviso per scheda quando piu' versioni danno lo stesso risultato): 5, mezzo scritto e non riconosciuto alla lettura; 6, come 5 sull'ultima versione, ma oggi la targa si riconosce (rileggendo il file il mezzo si aggiunge alla copia); 7, mezzo riconosciuto alla lettura e non piu' nel pacchetto; 8, mezzo di un'altra azienda oggi senza prestito all'azienda del contratto nei giorni di servizio della versione; 9, con un prestito che oggi ne copre solo una parte. Il mezzo scritto e' nel messaggio (dato comune del registro). | Controllare la targa sulla scheda e i mezzi del pacchetto (mezzi.json: targa, azienda, prestiti), poi rileggere il file: il mezzo si aggiunge alla copia dell'ultima versione, senza una versione nuova. |
| K-CTR-181 | avviso | Numeri della scheda diversi dagli utenti con il punto | (K-027) In `kzero controlla` e `kzero confronta-schede`, una per versione di scheda: in uno o piu' passaggi St. Car. o St. Scar. della scheda (l'accompagnatore tolto) sono diversi da quanti utenti con il punto li' salgono o scendono, nei giorni detti; variante 1: alla scuola (scuola di scarico), contando chi va in quella scuola. Il primo passaggio e il rimando a `kzero confronta-schede`. Dal K-034 contano anche le persone legate, dal K-042 anche la persona della catena sulla scheda B (sale al trasbordo, scende al centro; al ritorno il contrario). La variante 1 solo dove scendono (al ritorno salgono) utenti dell'elenco per quella scuola: una persona legata che scende al centro conta nella variante 0 (D3 dell'arbitro). | Guardare il dettaglio (`kzero confronta-schede`): manca un punto, la scheda e' vecchia o l'elenco non e' aggiornato. Il programma non corregge niente. |
| K-CTR-182 | avviso | Passaggio con persone sulla scheda e nessun utente con il punto | (K-027) Un passaggio dove la scheda ha delle salite (andata) o delle discese (ritorno), l'accompagnatore escluso, e nessun utente ha il punto li', nei giorni detti. Dal K-042 la persona della catena sulla scheda B conta al trasbordo: dove la B la scrive l'avviso non esce per lei. | Forse manca un punto: `kzero proponi-punti`. |
| K-CTR-183 | avviso | Utente con diritto al servizio senza un punto | (K-027, D5 dell'arbitro: "grave", ha diritto; in testa agli avvisi del confronto) Un utente attivo (variante 0) o sospeso sbloccato (1) con una tratta della nostra azienda non ha un punto nei giorni in cui viaggia (dai suoi orari, nei giorni di scuola); variante 2: senza orari per la tratta e senza nessun punto. | `kzero proponi-punti`, poi `kzero conferma-punti` o `kzero assegna-punto`. |
| K-CTR-184 | avviso | Punto che non vale | (K-027) Il punto non vale nei giorni detti: la versione in vigore della scheda non ha quella volta del luogo (0), la scheda quel giorno non gira e l'utente viaggia (1), non ha una versione in vigore (2), non e' nel registro (3); dal K-029 la scheda e' sostituita da una scheda della ditta (4), la scheda della ditta e' fuori dai conti per una scelta (5). Non contato. | Scrivere il punto giusto (`kzero assegna-punto`). |
| K-CTR-185 | avviso | Passaggio del punto forse cambiato tra le versioni della scheda | (K-027, D2) Il luogo del punto c'e' un numero diverso di volte nella versione in vigore rispetto alla versione su cui si e' confermato (0), o quella versione non c'e' piu' (1): forse e' un altro passaggio. Mai riagganciato: non contato. | Confermare di nuovo il punto sulla versione nuova (`kzero assegna-punto`). |
| K-CTR-186 | avviso | Utente sospeso con un punto, senza sblocco | (K-027) Un utente sospeso ha un punto, ma nei giorni detti non e' sbloccato per la tratta (uno sblocco puo' valere solo in alcuni giorni o in un periodo): non contato. | Se il committente lo sblocca: `kzero sblocco`. |
| K-CTR-187 | avviso | Doppia tratta senza il consenso del committente | (K-027, D7) Una voce dei punti ha luoghi diversi (doppia tratta, es. due case) senza il consenso del committente. | Riscrivere il punto con il consenso (`kzero assegna-punto`, riga "consenso:"). |
| K-CTR-188 | avviso | Punto incoerente con l'utente o con la tratta | (K-027) La scheda del punto e' di un altro committente (0), di un contratto di un'altra azienda o la tratta non e' piu' nei percorsi (1), del verso opposto (2): non contato; non porta alla sua scuola dopo il passaggio (3): contato solo dove sale (o scende); variante 4: la coincidenza (K-023), contato al punto di trasbordo, il proseguimento non e' controllato. | Scrivere il punto giusto; la coincidenza va vista a mano. |
| K-CTR-189 | avviso | Giorni in cui l'utente viaggia non noti | (K-027, D4) Senza orari per la tratta (0) i giorni in cui l'utente viaggia non si sanno: nel confronto conta in tutti i giorni della scheda del suo punto; con gli orari ma senza nessuna scheda del committente che passa dalla sua scuola (1) non si sanno i giorni di scuola. Mai giorni inventati. | Chiedere gli orari al committente; o controllare le schede della scuola. |
| K-CTR-190 | errore | Stradario incoerente | (K-027) Nello stradario di un'azienda (`stradari.json`) una riga c'e' due volte (0), una riga ha la scuola e il grado insieme (1), l'azienda ha due stradari (2), il punto e' un luogo privato (3), i civici finiscono prima di cominciare (4). | Correggere lo stradario. |
| K-CTR-191 | avviso | Giri della scheda che non si riconoscono | (K-028) I giri di una versione di scheda: variante 0, i numeri della scheda non tornano (a bordo andrebbe sotto 0, o alla fine resterebbe qualcuno a bordo: il registro scritto a mano, la lettura lo impedisce): per i posti la scheda e' un giro solo, a bordo i Totali alunni; 1, all'andata un giro con salite di alunni e nessuno scarico a una scuola della scheda (fuori dalla coincidenza del K-023). | Controllare la scheda: il programma non inventa giri. |
| K-CTR-192 | avviso | Posti del giro non calcolabili | (K-028, una per versione) Il mezzo della scheda non e' scritto (0), non e' riconosciuto (1, vedi K-CTR-180) o non c'e' piu' nel pacchetto (2): i posti liberi dei suoi giri non si calcolano (mai un numero inventato, anche con un limite scritto: D2), chi e' a bordo si vede lo stesso. | Scrivere o correggere la targa e rileggere il file (K-026), o rimettere il mezzo. |
| K-CTR-193 | avviso | A bordo forse incompleto | (K-028, D6) Altre schede della stessa azienda (contratto) girano lo stesso giorno in orari che si sovrappongono a un giro, con il mezzo non riconosciuto: non si sa se sono sullo stesso mezzo. | Scrivere o correggere la targa di quelle schede. |
| K-CTR-194 | avviso | Attivi oltre il limite dei posti: da decidere | (K-028) In un giro chi ha diritto (il piu' prudente tra la scheda e i punti senza sbloccati e doppie, con l'accompagnatore e le altre schede) e' oltre il limite dell'azienda ma entro i posti del mezzo. Variante 0: da decidere, con le tre strade (secondo giro; mezzo piu' grande, con i mezzi dell'azienda che hanno abbastanza posti: disponibilita' nei turni, pedana, usi e vincoli non controllati; per ora salgono tutti); 1: deciso, con la scelta. | Scegliere una strada: `kzero scelta-giro`. Il programma non sceglie. |
| K-CTR-195 | avviso | Oltre i posti del mezzo: grave | (K-028, D5) In un giro chi ha diritto e' oltre i posti del mezzo della scheda (a sedere, piu' in piedi solo se ammessi): grave. Variante 0: le due strade (secondo giro, mezzo piu' grande); 1: deciso; 2: la scelta "per ora salgono tutti" c'e' ma non vale oltre i posti del mezzo. Copre anche i Totali alunni contro i posti (K-026). | Scegliere un secondo giro o un mezzo piu' grande (`kzero scelta-giro`). |
| K-CTR-196 | avviso | Sbloccati o doppie oltre il limite: salgono solo sugli avanzi | (K-028) Chi ha diritto sta nel limite, ma con i sospesi sbloccati e le doppie tratte a bordo si va oltre: salgono solo sugli avanzi; i loro codici (il programma non sceglie chi) e di quanti si e' oltre. Variante 0: da decidere; 1: deciso. | Scegliere una strada (`kzero scelta-giro`), oppure il committente toglie uno sblocco. |
| K-CTR-197 | errore | Limiti e scelte dei giri incoerenti | (K-028, `giri.json`) Variante 0: il limite di un mezzo sopra i suoi posti (a sedere e in piedi); 1: due limiti per la stessa cosa (mezzo, servizio o giro), o due scelte per lo stesso giro, con periodi che si sovrappongono; 2: un giro oltre i giri della versione scritta; 3: il mezzo in una scelta che non e' "mezzo piu' grande"; 4: il mezzo della scelta non e' dell'azienda del contratto ne' in prestito a lei; 5: il limite di un servizio o di un giro sopra i posti del mezzo della scheda di una versione che lo usa; 6: il mezzo della scelta e' ipotetico. I riferimenti che non ci sono con K-CTR-010, i periodi rovesciati con K-CTR-012. | Correggere `giri.json` (`kzero limite-posti`, `kzero scelta-giro`: `--fino-al`, `--togli`). |
| K-CTR-198 | avviso | Limite o scelta di un giro che in una versione non vale | (K-028) Un limite o una scelta per un giro e' stato scritto su una versione con un numero di giri, e una versione della scheda nel suo periodo ne ha un altro (0): forse e' un altro giro, **mai riagganciato**, in quella versione non vale; 1: la scheda non c'e' nel registro (forse tolta). | Riscriverlo per la versione nuova. |
| K-CTR-199 | avviso | Scheda attrezzata: le carrozzine non sono contate nei posti | (K-028, D8) Una versione di scheda e' attrezzata (serve la pedana): i posti a sedere persi per le carrozzine non sono contati nei posti liberi (arriveranno con le schede persona), quindi i liberi veri possono essere meno. Rivela un dato particolare: senza il permesso si conta soltanto; richiede i dati particolari (senza, non verificato). | Tenerne conto nel numero detto alla Provincia. |
| K-CTR-200 | avviso | Coincidenza non contata sulla scheda che prosegue | (K-028, correzione dell'arbitro a P4) Nella coincidenza del K-023 chi scende dalla scheda A al punto di trasbordo (l'accompagnatore escluso) si confronta con i St. Car. della scheda B che passa da li' dopo (al ritorno: con i St. Scar. di quella che passa prima): se B ne ha meno, la differenza e' a bordo di B dal trasbordo alla fine (al ritorno: dall'inizio al trasbordo), tra le altre schede (0 andata, 1 ritorno); anche con mezzi diversi; 2: nessuna scheda passa da li' quel giorno. B: una scheda dello stesso verso che passa dal punto di trasbordo, prima quelle che portano alla scuola della coincidenza (al ritorno: che ne vengono), poi la piu' vicina nel tempo; alla pari, tutte. Dal K-042 (la regola contro il doppio, DECISIONI.md) da chi arriva da ogni A si tolgono le persone (non le schede persona) con la catena completa (l'altra ditta, o la parte B che vale con l'attesa non negativa) che scendono (al ritorno salgono) da quella A alla riga che la coincidenza conta, mai sotto zero per ogni A; con K-CTR-246 solo se la coincidenza sceglie proprio la sua B. Dai St. Car. (al ritorno St. Scar.) di B si tolgono tutte le persone che salgono (scendono) li' dal loro legame quel giorno, da qualunque A e con qualunque attesa, mai sotto zero. Varianti 0 e 1 con i numeri come sono scritti e "di cui N contate dal loro legame" sugli arrivi e sui contati (D1 dell'arbitro; quello dei contati comprende anche persone arrivate da A che il messaggio non nomina); variante 2 con il numero gia' ridotto, a 0 nessun avviso. | Vedere a mano; la scheda del committente non si corregge. |
| K-CTR-201 | avviso | Schede legate negli stessi giorni: da decidere | (K-029) Una scheda della ditta accettata prende il posto di una scheda del committente, ma una versione del committente che nessuna scelta esplicita conosceva (letta dopo) vale negli stessi giorni (0): conta la scheda della ditta, gia' in vigore, e la versione del committente resta fuori dai conti finche' una persona sceglie; mai contate tutte e due. Variante 1: e' stato scelto che valga il committente, ma la sua scheda resta fuori perche' un'altra scheda della ditta ne prende ancora il posto. | `kzero quale-vale` (vale: ditta, o vale: committente). |
| K-CTR-202 | errore | Schede della ditta incoerenti | (K-029) `schede_ditta.json` cambiato a mano: passaggio di stato non ammesso (0), date degli stati all'indietro (1), giorni in cui conta che non tornano con lo stato o il periodo (2), piu' versioni aperte (3), versioni accettate negli stessi giorni (4), legame non ammesso (5), codice uguale all'ID di una scheda del committente (6), codice fuori forma o oltre l'ultimo numero (7), scheda che non torna (8). | Il file lo scrivono i comandi: rimetterlo com'era. |
| K-CTR-203 | avviso | Forse da legare | (K-029, D7) Una scheda della ditta accettata, copiata da una scheda del committente, senza legame con lei, conta negli stessi giorni del suo originale: e' un giro in piu', contano tutte e due. Mai un legame indovinato. | Se deve prenderne il posto: `kzero lega-scheda-ditta`. |
| K-CTR-204 | avviso | Legame che non toglie niente | (K-029) Il legame di una scheda della ditta nomina una scheda che non e' (piu') nel registro del committente: non toglie niente dai conti. | Controllare il legame (`kzero lega-scheda-ditta --togli`). |
| K-CTR-205 | errore | Riga della scheda persona che non si legge | (K-031) Una riga del file delle schede persona si ferma (varianti 0 ... 20 nella sezione "Schede persona"): una cella che non si legge, un valore che manca o e' scritto male, il verso che non si capisce, nessun giorno con un'ora, lo stesso Numero su piu' righe, la scheda gia' presente con un altro contratto, il Dal prima della presa in carico senza una scelta, la data scelta fuori dal periodo, una versione senza giorni, `--stessa-persona` verso una riga ferma. Le altre righe vanno avanti. | Correggere il file, o il comando, e rileggere. |
| K-CTR-206 | avviso | Scheda persona che finisce prima del periodo | (K-031) L'ultima versione di una scheda persona finisce prima della fine del periodo del pacchetto e nessun'altra scheda della stessa persona continua quel verso (1: la scheda si rinnova ogni anno). | Chiedere la scheda nuova al committente e rileggere il file. |
| K-CTR-207 | avviso | Viaggi da decidere | (K-031) Il file non dice chi fa i viaggi di una scheda (nessuna ditta o piu' ditte): quanti nel periodo, il primo giorno e i giorni della settimana. | `kzero chi-fa-viaggio`. |
| K-CTR-208 | avviso | Orari provvisori dei nostri viaggi | (K-031) Viaggi della nostra ditta con l'orario ancora provvisorio. | `kzero orario-persona` (confermato o un'ora). |
| K-CTR-209 | avviso | Il committente ha cambiato dopo la scelta della ditta | (K-031) Dopo una scelta della ditta il committente ha cambiato l'orario di riferimento (0) o le ditte (1): la scelta resta. | Scegliere di nuovo, se serve (`kzero orario-persona`, `kzero chi-fa-viaggio`). |
| K-CTR-210 | avviso | Stessa persona? | (K-031) Due persone hanno lo stesso nome (0) o nomi molto simili (1). Il programma non le unisce mai da solo. Rivela un dato personale (i codici); richiede i dati personali e particolari (senza, non verificato). | `kzero stessa-persona` (con `--no` se sono persone diverse). |
| K-CTR-211 | avviso | Eccezione alla consegna che finisce prima del periodo | (K-031) Un'eccezione alla consegna finisce dentro il periodo: dopo torna la consegna a un responsabile. Rivela un dato particolare. | Rinnovarla con il documento (`kzero consegna-persona`), se vale ancora. |
| K-CTR-212 | avviso | Scheda persona senza viaggi nostri | (K-031) Nel periodo nessun viaggio della scheda e' della nostra ditta: non entra nei nostri conti. | Niente, se e' giusto; altrimenti `kzero chi-fa-viaggio`. |
| K-CTR-213 | avviso | Partenza o arrivo non riconosciuti | (K-031) La partenza, l'arrivo o tutti e due non sono un luogo del pacchetto: resta il testo del file (dato personale). | Aggiungere il luogo al pacchetto (con il codice esterno del committente) e rileggere, se serve. |
| K-CTR-214 | errore | Schede persona incoerenti | (K-031) `schede_persona.json` cambiato a mano (varianti 0 ... 9 nella sezione "Schede persona"; dal K-032 la 10, le deroghe, che rivela un dato particolare; dal K-033 le 11 ... 14, case, punti e indirizzi, la 13 rivela un dato particolare; dal K-034 la 15, i legami con le schede servizio, cause a ... l; dal K-037 la 16, i visti sull'ora, e la 17, il loro motivo, che rivela un dato particolare). | Il file lo scrivono i comandi: rimetterlo com'era. |
| K-CTR-215 | avviso | Nome diverso da quello della persona | (K-031) Il nome scritto nel file e' diverso da quello della persona della scheda. Rivela un dato personale (il codice). | Se va corretto: `kzero cambia-persona`. |
| K-CTR-216 | avviso | Modifica a mano e file del committente | (K-031) Il file e' uguale a quello di prima di una modifica a mano, che resta (0), oppure il committente ha cambiato la scheda dopo la modifica a mano e vale il file (1). | Controllare la scheda. |
| K-CTR-217 | avviso | Scelta su un viaggio che la scheda non ha piu' | (K-031) Una scelta sull'orario (0) o su chi fa (1) riguarda un giorno che la versione in vigore non ha piu'. | Togliere la scelta (`--togli`) o scegliere di nuovo. |
| K-CTR-218 | errore | Profilo delle schede persona che non torna | (K-031) Un profilo di `profili_schede_persona.json` c'e' due volte, il committente o un'azienda della tabella delle ditte non c'e', lo stesso giorno e' scritto due volte o due colonne hanno lo stesso titolo. | Correggere il profilo. |
| K-CTR-219 | avviso | Orario fuori dall'orario del centro | (K-032) Un orario della ditta, o uno provvisorio del committente, e' fuori dall'orario della scuola o del centro (il bordo duro); dal K-035 anche l'ora della scheda servizio del legame (2); dal K-039 con la catena l'ora della scheda B (3). | Scegliere un altro orario (`kzero orario-persona`), chiedere al committente o legare la persona a un'altra scheda: nessuna deroga lo ammette. |
| K-CTR-220 | avviso | Orario della ditta o della scheda legata fuori dalla regola, senza deroga | (K-032) Un orario della ditta e' fuori dalla regola del centro (o dal bordo della ditta) senza una deroga, o dopo la fine della deroga; dal K-035 anche l'ora della scheda servizio del legame (2 e 3, senza il bordo della ditta); dal K-039 con la catena l'ora della scheda B (4 e 5). Dato particolare. | Scrivere o rinnovare la deroga (`kzero deroga-persona`), scegliere un altro orario o chiedere un'altra ora al committente. |
| K-CTR-221 | avviso | Orario provvisorio del committente fuori dalla regola | (K-032) L'orario del committente, ancora provvisorio, e' fuori dalla regola: e' un orario da confermare. | Scegliere un orario (`kzero orario-persona`) o scrivere una deroga. |
| K-CTR-222 | avviso | Deroga che non serve o che esce dall'orario del centro | (K-032) Una deroga non serve in nessun viaggio del periodo, o esce dall'orario del centro in qualche giorno. Dato particolare. | Togliere la deroga (`kzero deroga-persona --togli`) o scriverne una nuova. |
| K-CTR-223 | errore | Bordo della ditta che non torna | (K-032) Il bordo della ditta e' piu' largo della regola, non ha la sua forma, e' su una scuola o e' scritto due volte. | Correggere `aziende.json`. |
| K-CTR-224 | avviso | Regola della finestra mancante | (K-032) Il regolamento del contratto non ha la regola per quella scuola o quel centro: vale solo l'orario del centro. | Completare il regolamento, se la regola c'e'. |
| K-CTR-225 | avviso | Finestra non controllabile | (K-032) Il luogo non e' una scuola o un centro, ce ne sono piu' di uno, o manca l'orario del giorno. | Completare i luoghi, le scuole o gli orari. |
| K-CTR-226 | avviso | Calendario della scuola o del centro | (K-032) La scuola o il centro non ha un calendario, o non copre alcuni giorni: i viaggi si contano come senza. | Scrivere il calendario (`scuole.json`, campo `calendario`). |
| K-CTR-227 | avviso | Sospensione per luogo doppione del calendario | (K-032) Una sospensione per luogo non toglie nessun giorno in piu' del calendario. | Si puo' togliere (`kzero sospendi-schede-persona --togli`). |
| K-CTR-228 | errore | Orari del centro fuori dall'orario di apertura | (K-032) L'arrivo richiesto e' prima dell'apertura, o un orario autorizzato e' fuori dall'orario del centro. | Correggere `scuole.json`. |
| K-CTR-229 | errore | Tipo di centro ripetuto nella finestra dei centri | (K-032) Lo stesso tipo di centro in due valori di `finestra_centri`. | Correggere il regolamento. |
| K-CTR-230 | avviso | Persona senza casa | (K-033) La persona di una scheda con viaggi dal lato della casa non ha una casa scritta in tutti o in alcuni giorni. | `kzero casa-persona` (anche "casa: nessuna"). |
| K-CTR-231 | avviso | Casa da completare | (K-033) Il luogo privato di una casa o di un punto ha la via senza civico ne' coordinate, solo il vecchio testo dell'indirizzo o nessun indirizzo. Richiede tutti e due i permessi. | `kzero indirizzo-casa`. |
| K-CTR-232 | avviso | Indirizzo della scheda diverso da quello della casa | (K-033) L'indirizzo scritto sulla scheda (nel file del committente o a mano) e' diverso da quello della casa della persona. Rivela un dato personale (il codice della casa); richiede tutti e due i permessi. | `kzero casa-persona` (trasloco), `kzero indirizzo-casa` (casa sbagliata) o `kzero indirizzo-visto` (va bene cosi'). |
| K-CTR-233 | avviso | Salita fuori casa senza l'ok della famiglia | (K-033) Un punto all'andata senza il documento della famiglia; il regolamento lo consiglia. Dato particolare. | `kzero punto-persona --punto ...` con il documento. |
| K-CTR-234 | avviso | Salita fuori casa senza il documento obbligatorio | (K-033) Un punto all'andata senza il documento che il regolamento del contratto chiede (cambiato dopo). Dato particolare. | Scrivere il documento o togliere il punto. |
| K-CTR-235 | avviso | Regola della salita fuori casa mancante | (K-033) Il contratto di una scheda che usa un punto all'andata non ha un regolamento con `salita_fuori_casa`. | Completare il regolamento, se la regola c'e'. |
| K-CTR-236 | avviso | Eccezione alla consegna che non vale | (K-033) Un'eccezione alla consegna non vale mai (la persona non scende li' nei suoi giorni) o e' "a casa" e finita per un cambio di casa. Dato particolare. | Toglierla o riscriverla con il documento (`kzero consegna-persona`). |
| K-CTR-237 | avviso | Persone unite con case o punti diversi | (K-033) Persone unite con case diverse nello stesso giorno, o punti diversi nello stesso giorno e verso: da decidere. | Scrivere la casa sulla persona che resta, o togliere un punto. |
| K-CTR-238 | avviso | Legame che non vale | (K-034) Il legame di una scheda persona non vale un giorno in cui la persona viaggia con la nostra ditta: la scheda non gira, non ha una versione, non c'e', e' sostituita o fuori dai conti, e' di un altro committente o azienda, o la casa, il punto o il luogo della persona sono cambiati (varianti 0 ... 7); (K-038) la parte B della catena non vale, per gli stessi motivi sulla scheda B (varianti 8 ... 14). | Confermare di nuovo il legame (`kzero proponi-legami`, poi `kzero conferma-legami` o `kzero lega-persona`). |
| K-CTR-239 | avviso | Passaggio del legame forse cambiato tra le versioni della scheda | (K-034) La versione di oggi della scheda servizio passa dal luogo del legame un numero di volte diverso, la versione confermata non c'e' piu', o la salita non viene prima della discesa; (K-038) lo stesso sulla scheda B della catena (varianti 3 ... 5). | Confermare di nuovo il legame. |
| K-CTR-240 | avviso | Persona che viaggia con la nostra ditta senza legame | (K-034) Nessuna regola lega la persona a una scheda servizio in un giorno in cui viaggia con la nostra ditta (mai nei giorni da decidere o bloccati). | `kzero proponi-legami`, poi `kzero conferma-legami` o `kzero lega-persona`. |
| K-CTR-241 | avviso | Legame da completare (coincidenza) | (K-034) Il legame finisce o comincia a un punto di trasbordo, non al centro (+2 autorizzato solo a voce); dal K-038 solo senza il completamento scritto. | Completarlo con la scheda B o con un'altra ditta (`kzero proponi-legami`, poi `kzero conferma-legami`, o `kzero lega-persona` con la coda "/ scheda b" o "/ altra ditta"); per la voce, il documento. |
| K-CTR-242 | avviso | Accompagnatore mancante sulla scheda del legame | (K-034) La scheda persona vuole l'accompagnatore e la scheda servizio non l'ha su tutti i tratti della persona (+1 la scheda B della catena, K-038). Dato particolare. | Chiedere al committente l'accompagnatore, o legare la persona a un'altra scheda. |
| K-CTR-243 | avviso | Forse la stessa casa con due codici | (K-034) Nessun candidato, ma una scheda passa da un luogo privato di nessuno e poi dal luogo della persona (andata), o dal luogo della persona e poi da quel luogo privato (ritorno). | Se e' la stessa casa, `kzero casa-persona` con il codice della scheda, poi `kzero proponi-legami`. |
| K-CTR-244 | avviso | Due legami diversi per la stessa persona | (K-034) La stessa persona (anche unita) ha due legami validi diversi nello stesso giorno e verso. | Togliere il legame sbagliato (`kzero lega-persona --togli`). |
| K-CTR-245 | avviso | Ora della scheda servizio diversa dall'orario della ditta | (K-037) Nei giorni in cui il legame conta, l'ora della scheda servizio (andata: dove la persona scende; ritorno: dove sale) e' diversa dall'orario della ditta (confermato o cambiato) sulla scheda persona (+1 ritorno); dal K-039 con la catena l'ora della scheda B al centro (2 e 3). | Scegliere l'orario della ditta (`kzero orario-persona`), chiedere un'altra ora al committente, legare un'altra scheda (`kzero proponi-legami`) o, se va bene cosi', dare il visto sull'ora (`kzero orario-visto`: vale fino al primo cambio). |
| K-CTR-246 | avviso | Scheda B della catena prima della scheda A | (K-038) La scheda B passa dal trasbordo prima della A: all'andata parte prima che arrivi la A, al ritorno (+1) arriva dopo che la A e' partita. Le ore uguali vanno bene. | Completare il legame con un'altra scheda B (`kzero proponi-legami`, poi `kzero lega-persona`) o chiedere un'altra ora al committente. |
| K-CTR-247 | avviso | Catena su un trasbordo autorizzato solo a voce | (K-038) La catena e' scritta, ma il trasbordo e' autorizzato solo a voce (+1 ritorno). | Farsi dare il documento del trasbordo. |
| K-CTR-248 | avviso | Attesa al trasbordo oltre il massimo | (K-041) La persona aspetta la scheda B al trasbordo oltre il massimo del committente (il regolamento del contratto della scheda persona; +1 ritorno) oppure oltre il solo massimo della ditta (l'azienda del contratto; 2 andata, 3 ritorno). Uguale al massimo va bene. | Completare il legame con un'altra scheda B (`kzero proponi-legami`, poi `kzero lega-persona`) o chiedere un'altra ora al committente. |
| K-CTR-249 | avviso | Numero dei disabili della scheda che non torna con le schede utente legate | (K-043) In `kzero controlla` e tra i problemi di `kzero posti-liberi` (mai in limite-posti, scelta-giro, riepilogo-scheda ne' nelle scritture delle schede della ditta), per ogni versione di scheda servizio (del committente o della ditta che conta) con la voce "Disabili:" scritta. I giorni: quelli in cui la versione conta e gira e c'e' in vigore almeno una versione di scheda persona dello stesso committente e della stessa azienda del contratto (senza nessun giorno cosi': nessun confronto). Le persone: quelle legate alla versione (anche nei giorni da decidere e in quelli bloccati, sulla scheda B della catena quando la parte B vale, sulla A anche con l'altra ditta), una volta sola. Variante 0: il numero e' piu' delle persone diverse legate in almeno uno di quei giorni (TUTTE); 1: e' meno del massimo, giorno per giorno, delle persone il cui periodo (dal primo all'ultimo giorno legata) comprende il giorno (INSIEME), anche 0, con il primo giorno in cui e' raggiunto. Un avviso per versione, mai i codici delle persone; i conti non dipendono dal numero, dal periodo del comando ne' dall'utente. Rivela un dato particolare: senza il permesso si conta soltanto; richiede i dati particolari (senza, non verificato). | Legare la persona (`kzero proponi-legami`), scrivere la sua scheda utente, o chiedere al committente la scheda aggiornata. |
| K-CTR-250 | avviso | Mezzo della scheda che non passa in un luogo | (K-044) Solo in `kzero controlla` (mai in posti-liberi, limite-posti, scelta-giro, riepilogo-scheda ne' nelle scritture). Il mezzo di una versione di scheda servizio (del committente o della ditta), nei giorni in cui gira e conta, contro i limiti di accesso (luoghi.json, `limiti_accesso` e `limiti_a_periodo`) del luogo di ogni sua riga, pubblico o privato. Non passa con un divieto per il suo codice o per la sua categoria (un divieto M2 vale anche per i mezzi M3, piu' grandi; un divieto M1 solo per M1, un divieto M3 solo per M3), o con una misura oltre la massima (uguale passa); una misura che il luogo limita e il mezzo non ha scritta e' "non verificabile". Varianti: 0 non passa; 1 non passa, in un luogo privato porta a porta (con il consiglio del punto di salita, sempre lo stesso); 2 mancano solo misure del mezzo; 3 come la 2, in un luogo privato porta a porta. Sulle righe di un giro con la scelta "mezzo piu' grande" vale il mezzo della scelta; se la scelta non lo scrive quel giro non si controlla. Un avviso per versione, luogo e mezzo, per ogni gruppo di giorni con lo stesso elenco di limiti, con i mezzi dell'azienda che passano (al massimo 5 codici; posti, pedana e turni non guardati). Mai le note, l'indirizzo o i codici delle persone (docs/formato-dati.md, "I limiti di accesso"). | Mettere un mezzo adatto, o un punto di salita diverso (`kzero assegna-punto`, `kzero punto-persona`); se non e' verificabile, scrivere la misura in mezzi.json. |
| K-CTR-251 | avviso | Elemento di una linea diverso dal registro | (K-045) Il servizio, il gruppo, la corsa o un calendario fatto dal registro delle linee non e' piu' quello del registro (0), non c'e' (1), il servizio non e' nel gruppo del suo lotto (2), o il gruppo ha un altro nome, nota o contratto (3); dal K-047 la corsa che per quello che e' scritto a mano nei suoi calendari gira due volte lo stesso giorno, con i giorni (4). Solo dati comuni, mai il tipo. | Cambiare la linea con i comandi (`kzero cambia-corsa-linea`, `correggi-corsa-linea`, `correggi-linea`) e rimettere l'elemento com'era. |
| K-CTR-252 | avviso | Versione di una corsa di linea senza nessun giorno | (K-045) La versione vale tutta dentro il periodo del pacchetto, ma con i suoi giorni e il calendario di base non gira mai (al posto di K-CTR-015, che non guarda i calendari delle linee). | Correggere i giorni, il calendario di base o il periodo (`kzero correggi-corsa-linea`), o togliere la versione. |
| K-CTR-253 | avviso | Corsa di linea fuori dalle date del contratto | (K-045) La versione vale, in tutto o in parte, prima dell'inizio o dopo la fine del contratto di una delle sue linee (contratti.json, `valido_dal` e `valido_al`). | Controllare le date del contratto o il periodo della versione. |
| K-CTR-254 | errore | Registro delle linee incoerente | (K-045) `linee.json` cambiato a mano: versioni sovrapposte (0), `dal` dopo `al` (1), pezzi sbagliati (2), linea che non c'e' (3), lotto che non c'e' (4), lotto e linea con contratti diversi (5), versione oltre la fine della linea (6), codice oltre l'ultimo numero (7), contenuto che non torna (8), numero di versione ripetuto (9); dal K-046 i cambi temporanei: deviazione di una versione che non c'e' (10), `dal` dopo `al` (11), un giorno in due deviazioni (12), un giorno che la versione non ha (13), linee diverse da quelle della versione (14), pezzi (15) o contenuto (16) che non tornano, numero ripetuto (17), interruzioni sovrapposte (18), data aggiunta dentro un'interruzione (19), deviazione che comincia fuori dalla versione (20), data aggiunta scritta due volte (21). | Il file lo scrivono i comandi: rimetterlo com'era. |
| K-CTR-255 | avviso | Cambio temporaneo di una corsa di linea ancora aperto | (K-046) Una deviazione (0) o un'interruzione (1) di `linee.json` senza `al`: resta finche' una persona non la chiude, perche' il programma non usa l'orologio. Dice il giorno in cui comincia e fin dove vale adesso (la fine della versione, o dell'ultima versione della corsa). 2: l'interruzione aperta adesso non ferma nessun giorno. | Quando finisce: `kzero chiudi-deviazione` o `kzero chiudi-interruzione` con `--al`. |
| K-CTR-256 | avviso | Il mezzo non e' dove comincia la corsa o l'attivita' dopo | (K-047) Dentro una giornata, un elemento del turno da autista che usa il mezzo comincia in un luogo diverso da dove il mezzo si trova: all'inizio o in mezzo al turno (0), alla fine, quando il mezzo non e' dove il turno finisce (1), nel passaggio dello stesso mezzo da un turno a un altro (2). Dice da dove a dove, tra quali elementi, i metri in linea d'aria e come rimediare. Un avviso per salto, con tutti i giorni. |
| K-CTR-257 | errore | La storia di un turno non torna | (K-047) `turni.json` versione 2 cambiato a mano: due versioni valgono lo stesso giorno, con i giorni (0); un periodo con `dal` dopo `al` (1); lo stesso numero a due versioni (2); un'attivita' con in `serve_a` una corsa che in quella versione non c'e' (3); due periodi della stessa versione con dei giorni in comune (4); `nata_da` di una versione che non c'e' o venuta dopo (5). Nessun comando puo' scriverli. Solo dati comuni. |
| K-CTR-258 | avviso | Corsa di linea annullata senza la conferma scritta | (K-048) Un'interruzione di `linee.json` senza `conferma` (scritta prima del K-048, o a mano): vale, la corsa e' annullata, ma nessuna uscita dice "NON SI FA": chi la fa si presenta comunque. Uno per interruzione, con i giorni del periodo del pacchetto, l'ora e il comando per scrivere la conferma. |
| K-CTR-259 | avviso | Se la corsa annullata torna, il suo posto e' occupato | (K-048) Una cosa annullata non ne blocca una vera: al posto degli errori K-CTR-055, 063, 064 e 067 c'e' questo avviso. Varianti: 0 un'altra cosa alla stessa ora nello stesso turno; 1 la persona e' in un altro turno; 2 il mezzo e' in un altro turno; 3 la persona a quell'ora e' assente o non disponibile; 4 il mezzo a quell'ora e' in fermo. Uno per corsa annullata e per causa, con i giorni. Mai nei giorni di K-CTR-260. |
| K-CTR-260 | avviso | Corsa di linea da riorganizzare: si deve fare e nessuno la fa | (K-048) Un'interruzione con `da_riorganizzare`: quando si e' provato a rimetterla, in quei giorni il suo posto era occupato, e nessuno la fa. Resta finche' una persona non ripete `kzero togli-interruzione`: se il posto adesso e' libero la rimette, se no dice i passi. Un giorno che era gia' passato (prima di `--data`) non prende l'allarme; un allarme gia' scritto resta anche quando il suo giorno passa. `kzero giornata` lo dice in testa al giorno, qualunque sia il filtro. |
| K-CTR-261 | errore | Un'attivita' del turno vale con una corsa che non c'entra | (K-049) `vale_con` o `non_vale_con` di un'attivita' (turni.json versione 3) nomina una corsa di linea che in quella versione del turno non c'e', ne' lei ne' un'altra versione o deviazione della stessa corsa di linea (0), o una corsa che non e' di una linea (1). I comandi lo rifiutano (K-ERR-079): nasce solo da un file scritto a mano. Una corsa che non esiste la dice K-CTR-010. Solo dati comuni. |
