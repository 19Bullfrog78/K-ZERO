# Formato dei dati di K-Zero

Questo documento spiega come si scrivono i dati che K-Zero legge. Parte 1 (K-007): luoghi e fermate,
regolamenti, calendari, scuole e centri, committenti e contratti, servizi con la loro domanda, corse, mezzi e
rimesse. Parte 2 (K-008): elenchi e impostazioni delle aziende, norme del paese, festivita', persone, assenze,
fermi, turni del giorno, rotazioni, servizi fissi, assegnazioni del singolo giorno, blocchi.

Il formato vale per qualunque azienda, consorzio o ente, di qualunque dimensione e di qualunque paese:
nel programma non c'e' nulla di specifico di un'azienda o di un territorio. Le regole di un territorio
stanno in un **regolamento**, che e' un dato; le parole di un'azienda (es. "primo", "lotto 2") sono solo
nomi nei dati.

Per controllare un pacchetto: `kzero controlla <cartella>` (problemi spiegati in [controlli.md](controlli.md)).
Esempi completi: `esempi/demo` (livello "completo") ed `esempi/demo-numeri` (livello "solo numeri"),
con dati inventati. Dal K-008 il demo ha anche persone e turni: in Alfa la rotazione di 14 giorni della forma di
quella di ALP, un servizio fisso solo il mercoledi', sostituzioni, un mezzo in revisione sostituito dal mezzo di
scorta, un autobus di linea con la distrazione al noleggio usato per una gita, il cambio dell'autista a meta' corsa,
turni notturni, spezzati, di riserva e di reperibilita'; in Beta una linea 7 su 7 con orario feriale e festivo e un
ciclo di 3 giorni. Dal K-012 la gita della Pro Loco e' un servizio NCC e ci sono due committenti privati: il matrimonio di
CP-01 (sabato 2027-07-10) e il noleggio di CP-02 verso il centro diurno (mercoledi' 2027-07-07). Dal K-018 i nomi e i codici del
demo non dicono piu' la salute (il servizio del centro diurno e' `S-VAL-3` "Servizio Valfonda 3"), tranne la nota del blocco
`B-VAL-3`, lasciata apposta con il suo avviso; un falso allarme spegne il nome alternativo del parcheggio dei pullman. La giornata di un giorno si
vede con `kzero giornata esempi/demo --data 2026-10-22`.

## Il pacchetto dati

Un **pacchetto** e' una cartella con un **manifesto** (`pacchetto.json`) e un file JSON per ogni tipo di dato.
Solo il manifesto e' obbligatorio; un file che manca vuol dire "nessun elemento di quel tipo".

| File | Obbligatorio | Contenuto |
|---|---|---|
| `pacchetto.json` | si' | Manifesto: aziende, periodo, origine, livello, fuso orario, valuta, impostazioni |
| `aziende.json` | no | Elenchi e impostazioni di ogni azienda: tipi di attivita', di assenza, di fermo, competenze, norme, ricovero, abbinamento autista-mezzo |
| `norme.json` | no | Norme di un paese: abilitazioni per guidare, usi dei mezzi, requisiti di guida, usi per tipo di servizio, con la fonte |
| `luoghi.json` | no | Luoghi pubblici (fermate, scuole, centri, rimesse...) e luoghi privati (case) |
| `tratti.json` | no | Tratti di strada tra due luoghi con i loro limiti |
| `regolamenti.json` | no | Regolamenti: i parametri di un territorio o di un committente, con la fonte |
| `festivita.json` | no | Calendari delle festivita' di un paese o di un territorio, con la fonte |
| `calendari.json` | no | Calendari: giorni della settimana, date aggiunte e tolte, sospensioni, altri calendari e festivita' aggiunti o tolti |
| `scuole.json` | no | Scuole e centri: grado o tipo di centro, orari, attese concordate |
| `committenti.json` | no | Committenti |
| `contratti.json` | no | Contratti: committente, azienda, regolamento, regole del committente sul mezzo |
| `gruppi_servizi.json` | no | Gruppi di servizi affidati insieme (es. un "lotto") |
| `servizi.json` | no | Servizi con la loro domanda (gruppi di passeggeri) |
| `corse.json` | no | Corse con i passaggi, i trasbordi, le coincidenze, i km |
| `mezzi.json` | no | Mezzi: posti, attrezzature, costi, uso della carta di circolazione, distrazioni, vincolo di destinazione, scorta, prestiti |
| `rimesse.json` | no | Rimesse e ricoveri dei mezzi |
| `tempi_sosta.json` | no | Tempi di sosta alle fermate (facoltativi finche' non confermati) |
| `persone.json` | no | Persone delle aziende: autisti e assistenti, ruoli, rapporto, ore, disponibilita', abilitazioni, competenze, preferenze |
| `assenze.json` | no | Assenze programmate delle persone: periodo e tipo, mai la causa |
| `fermi.json` | no | Fermi programmati dei mezzi (es. revisione) |
| `turni.json` | no | Turni del giorno, con la loro storia (dalla versione 2): corse intere o a pezzi e attivita' in ordine, mezzo, luoghi di inizio e fine, calendario |
| `rotazioni.json` | no | Rotazioni: cicli di passi (giorni o mesi) con i turni di ogni persona |
| `servizi_fissi.json` | no | Turni assegnati sempre alla stessa persona nei giorni di un calendario |
| `assegnazioni.json` | no | Assegnazioni del singolo giorno: sostituzioni, scambi, un mezzo al posto di un altro, lavori occasionali |
| `blocchi.json` | no | Blocchi: corse fissate su un mezzo, per il calcolo futuro |
| `profili_elenchi.json` | no | (K-019) Profili di lettura dell'elenco utenti di un committente: come e' fatto il suo file |
| `elenco_utenti.json` | no | (K-019) Elenco utenti dei committenti come lo mandano: casa, scuola, stato, fermata indicata, ditta e orari di ogni tratta, sblocchi; dal K-020 le modifiche a mano non ancora confermate dal file; dal K-027 gli sblocchi per giorni e periodo, i punti degli utenti (scheda e passaggio, da quando) e i periodi in cui non frequentano. Solo nel livello completo |
| `profili_schede.json` | no | (K-021) Profili di lettura delle schede dei servizi di un committente: com'e' fatto il modello Excel in cui si copiano |
| `schede_servizi.json` | no | (K-021) Registro delle schede dei servizi lette: le versioni di ogni scheda, con la copia letta e gli elementi fatti dalla scheda |
| `stradari.json` | no | (K-027) Stradari delle aziende: per ogni via il punto di raccolta degli utenti che abitano li', per tutti, per un grado o per una scuola |
| `giri.json` | no | (K-028) Decisioni dell'azienda sui giri delle schede: i limiti dei posti (per mezzo, per servizio del committente, per giro) e le scelte per i giri oltre il limite (secondo giro, mezzo piu' grande, per ora salgono tutti) |
| `schede_ditta.json` | no | (K-029) Schede della ditta: le schede che la ditta scrive a mano (da zero o copiando una scheda), dentro un contratto, con gli stati di ogni versione, i legami con le schede del committente di cui prendono il posto e le scelte tra due schede legate |
| `linee.json` | no | (K-045) Registro delle linee: i lotti, le linee affidate dal committente (con la loro fine) e le corse di linea con le loro versioni nel tempo (linee fatte e pezzi, giorni, fermate, orari, km, coincidenze) |
| `profili_schede_persona.json` | no | (K-031) Profili di lettura delle schede persona di un committente: com'e' fatto il suo file (foglio, titoli su una o due righe, colonne, giorni, forme, parole, chi fa i viaggi) |
| `schede_persona.json` | no | (K-031) Schede persona: la domanda di trasporto di una persona (di solito con disabilita'), una scheda per verso, con le versioni, le persone, le scelte della ditta, le sospensioni e le eccezioni alla consegna |

Un file con un nome diverso da questi non viene letto (avviso K-CTR-008): di solito e' un nome scritto male.

### Regole comuni a tutti i file

- **Codifica UTF-8.** Ogni file si salva in UTF-8, la codifica dei file JSON (con o senza il segno iniziale
  che aggiungono alcuni programmi di Windows). Un file salvato come "ANSI" o come "Unicode" (UTF-16) dal Blocco
  note o da un programma vecchio non viene letto (errore K-CTR-048, con riga e colonna del primo carattere
  sbagliato): basta salvarlo di nuovo scegliendo UTF-8.
- **Schema e versione.** Ogni file comincia con `"schema"` (es. `"luoghi"`) e `"schema_versione"` (oggi 1).
  La forma di ogni file e' descritta da uno schema JSON (draft-07) in `docs/schema/<schema>.v<versione>.schema.json`:
  e' l'unica fonte delle regole di forma, e il programma controlla i file proprio con quegli schemi
  (incorporati nel programma). Una versione che il programma non conosce = file rifiutato con il codice
  K-CTR-006, mai letto a meta'. Se la forma di un file cambia, cambia la versione.
- **Un file con un errore di forma non viene usato per niente**, e i controlli sul contenuto non si fanno
  finche' la forma non e' a posto (darebbero risultati falsati).
- **Codici.** Ogni elemento ha un codice K-Zero scelto da chi scrive i dati, stabile, unico per tipo di
  elemento (due fermate non possono avere lo stesso codice; una fermata e una corsa si'). Lettere senza
  accenti, cifre, `-`, `_` e `.`, al massimo 64 caratteri; inizia con una lettera o una cifra. I codici
  dei gruppi di passeggeri e dei passeggeri sono unici in tutto il pacchetto.
- **Codici esterni.** Luoghi, calendari, scuole, committenti, contratti, servizi, corse e mezzi possono avere
  un elenco `codici_esterni`: lo stesso elemento in un altro sistema, scritto come **sistema + tipo + codice**
  (es. sistema "Trasporti Provinciali", tipo "fermata", codice "6220PF"; sistema "Consorzio", tipo "servizio",
  codice "1234567/1"). Cosi' il formato vale per qualunque committente senza campi dedicati.
- **Orari** `"HH:MM"`, ora locale del fuso del pacchetto. Dopo mezzanotte si continua a contare, come in GTFS:
  una corsa che parte alle 23:40 e arriva alle 00:12 del giorno dopo si scrive `"23:40"` ... `"24:12"`.
  Ammessi fino a `"47:59"`. Anche nelle uscite del programma un orario oltre le 24:00 resta tale.
- **Date** `"AAAA-MM-GG"`, solo date che esistono (il 29 febbraio solo negli anni bisestili).
- **Coordinate** WGS84 in gradi decimali: `{"lat": 46.4421, "lon": 11.0712}`.
- **Distanze** in km (nei regolamenti, dove il nome del campo lo dice, in metri: `_m`); **misure** in metri,
  **masse** in tonnellate; **costi** nella valuta del manifesto.
- **Testi**: una riga non vuota fino a 300 caratteri; le note (`nota`) fino a 2000 caratteri.
- **Dimensione**: un file piu' grande di 256 MB non viene letto (errore K-CTR-053): e' certamente un errore, e
  leggerlo potrebbe esaurire la memoria del PC. La lettura si ferma appena passa il massimo, anche quando il sistema
  non dice la dimensione o il file cresce mentre lo si legge.
- **File normali dentro la cartella**: ogni file del pacchetto e' un file normale. Un dispositivo (es. `/dev/zero`),
  una "pipe" o una cartella con il nome di un file del pacchetto non vengono letti (errori K-CTR-088 e K-CTR-090). Un
  collegamento (link simbolico) si segue solo se porta a un file normale dentro la cartella del pacchetto, anche in una
  sottocartella (altrimenti errore K-CTR-089); la cartella del pacchetto puo' essere a sua volta un collegamento (es.
  una cartella sincronizzata).
- **Numeri**: ogni numero ha un minimo e un massimo di buon senso (es. 1.000 posti per mezzo, 10.000 persone a
  una fermata, 1.440 minuti, 3.600 secondi, 100 m per una misura, 1.000.000 per i valori di un regolamento):
  un valore piu' grande e' certamente un errore di scrittura e il file viene rifiutato (K-CTR-007).
- **Elenchi aperti.** Dove un valore dipende dal paese o dal committente (tipo di servizio, tipo di gruppo,
  tipo di centro, alimentazione...) c'e' il valore `"altro"` con una descrizione. Le categorie dei mezzi
  M1, M2, M3 sono europee e restano fisse.
- **Campi non previsti** dallo schema sono un errore (K-CTR-007): cosi' un campo scritto male non viene
  ignorato in silenzio.

### Fuso orario, ora legale, valuta

Il manifesto dichiara il **fuso orario** (nome IANA, es. `"Europe/Rome"`) e la **valuta** (codice ISO 4217,
es. `"EUR"`). Tutti gli orari del pacchetto sono **orari locali**, cioe' l'ora dell'orologio in quel fuso,
come su un orario stampato. K-Zero non converte mai gli orari e non usa l'orologio del computer.

Giorni del cambio dell'ora legale (in Europa l'ultima domenica di marzo e di ottobre): l'orario resta
quello scritto e una durata si calcola come differenza tra due orari scritti. Una corsa che attraversa
l'ora del cambio (tra le 02:00 e le 03:00) dura quindi nella realta' un'ora in piu' o in meno di quanto
risulta dai dati. E' un limite noto e voluto: i servizi di questo formato quasi mai viaggiano in quell'ora,
e le corse notturne di quei due giorni vanno controllate a mano. Dal K-011 le date del cambio sono un dato del paese,
con la fonte (`norme.json`, `cambi_ora`; in Europa la direttiva 2000/84/CE), mai il fuso orario del computer: un turno
che attraversa l'ora del cambio ha l'avviso K-CTR-103 "da controllare a mano".

### Classi dei dati

Ogni campo e' marcato nello schema con la sua **classe** (`"x-kzero-classe"`). Il filtro delle uscite
parte da quella marcatura ed e' uguale per testo e JSON.

| Classe | Cosa comprende | Nelle uscite, di base | Per vederli |
|---|---|---|---|
| comune | fermate pubbliche (nome, posizione, codici), scuole e centri, grado, orari, calendari, conteggi senza esigenze, mezzi (targa compresa), aziende, committenti, contratti, regolamenti, tutti i codici | sempre visibili | - |
| personale | nomi e cognomi, indirizzi, case, punti porta a porta (sono la casa del passeggero), ricoveri presso la casa di una persona, motivi scritti a mano; delle persone (autisti e assistenti): ruoli, nome, casa, rapporto di lavoro, contratto collettivo, ore, disponibilita', costo orario, abilitazioni, autorizzazioni, competenze, preferenze, note; le assenze; le note dei file che parlano di persone | sostituiti dal **codice** dell'elemento (o da `"riservato"`, se non c'e' un codice da mostrare) | `--includi-dati-personali` |
| particolare | dati sulla salute: esigenze di una persona o di un gruppo (carrozzina, ausili piegati, assistente necessario), tipo di servizio e di gruppo ("disabili"), conteggi di carrozzine e di ausili piegati, pedana obbligatoria per un servizio, competenze richieste da un servizio o da un turno, categoria ricavata della corsa | sostituiti da `"riservato"` | `--includi-dati-particolari` |

Perche' i dati particolari sono nascosti anche quando al posto del nome c'e' un codice: sono dati sulla
salute, e restano dati personali anche senza nome (GDPR, considerando 26); in un paese piccolo
"1 carrozzina alla fermata X" basta a riconoscere una persona. L'uscita grezza del programma spesso la
legge un assistente AI su server esterni: per questo di base non li mostra. L'interfaccia per persone
(futura) li mostrera' a chi pianifica.

Un campo senza marcatura vale, per prudenza, come particolare: una prova controlla che tutti i campi
abbiano la loro classe, che i dati personali stiano solo nei luoghi privati e nei passeggeri, e quali sono
i dati particolari.

**Cassaforte** (K-010, [cassaforte.md](cassaforte.md)). In un pacchetto chiuso tutti i valori personali e particolari,
scelti con queste stesse classi, stanno nella cassaforte cifrata (`cassaforte.kzc`); i file normali hanno solo i dati
comuni e, da soli, non rispettano lo schema (mancano i campi obbligatori personali): lo schema si controlla sui dati
uniti. Ogni valore e' legato al suo elemento con il codice; un elemento senza codice con la **chiave** dichiarata nello
schema (`"x-kzero-chiave"`: turno e data di un'assegnazione del giorno, luogo di una fermata di un gruppo). Un elemento
che ha valori nella cassaforte non va tolto ne' cambiato nei file normali: si corregge con un'uscita in chiaro e una
richiusura (`kzero esporta`, `kzero richiudi`). Un pacchetto senza cassaforte con dati personali o particolari e senza
`"dati_inventati": true` ha l'avviso K-CTR-096 a ogni lettura: i dati veri stanno solo nella cassaforte.

Dal K-009 le stesse classi decidono anche le **posizioni** dei problemi (di base non entrano mai in un dato personale
o particolare), quali problemi si contano soltanto (quelli sui dati sulla salute) e quanti dati personali e
particolari ci sono in un pacchetto: docs/controlli.md e docs/sicurezza.md. Una marcatura puo' stare anche su un elemento
intero o su un file intero (es. un'assenza): vale per tutto quello che contiene, tranne i campi marcati diversamente
(es. il codice della persona). Un luogo pubblico puo' essere **sensibile** (luoghi.json, versione 2).

### Due livelli di pacchetto

Il manifesto dichiara il **livello**:
- **`solo_numeri`** (consigliato): conteggi per fermata; nessun nome, indirizzo, punto porta a porta o
  motivo scritto. Niente luoghi privati e niente passeggeri uno per uno (errore K-CTR-019);
- **`completo`**: anche i passeggeri uno per uno e le loro case.

I conteggi di carrozzine e di ausili piegati (dati particolari aggregati) sono ammessi in entrambi i livelli,
sempre filtrati nelle uscite.

**Persone (autisti e assistenti) nei due livelli.** Anche un pacchetto "solo numeri" ha le persone: senza di loro
non si possono controllare ne' pianificare i turni. Restano i dati che servono al calcolo (codice, azienda, ruolo,
abilitazioni, competenze, disponibilita', ore, preferenze, mezzo abituale), che sono comunque nascosti nelle uscite
di base; non ci sono invece il nome, la casa e le note scritte a mano (errore K-CTR-019), che per controllare e
pianificare non servono. Le assenze restano: dicono solo quando una persona manca e il tipo, mai la causa.

**Minimizzazione:** il formato non ha campi per codice fiscale, telefoni, mail delle famiglie, data di
nascita; per le persone delle aziende nemmeno idoneita' medica e cause delle assenze (una malattia e' un dato sulla
salute e per pianificare non serve). K-Zero non li conserva mai. Un campo cosi' aggiunto a mano e' un errore
("campo non previsto").

### Orari di lavoro: categorie di tempo, regimi, tipi di regola (K-011)

I tempi di ogni persona si ricavano dai turni (chi fa il turno come in `kzero giornata`): la **giornata** della persona
sono tutti i turni che comincia in quel giorno di calendario, anche di aziende diverse (prestiti: la legge somma le ore,
D.Lgs. 234/2007 art. 4 c. 4); un turno oltre la mezzanotte resta del giorno in cui comincia. Il tempo tra due giornate e'
**riposo**.

**Categorie di tempo.** Ogni minuto della giornata ha una categoria, come nel Reg. (CE) 561/2006 (art. 4 e 16) e nel
D.Lgs. 234/2007 (art. 3): `guida`, `altre_mansioni`, `disponibilita` (sul posto: pronto a partire, attesa con il mezzo),
`reperibilita` (fuori dal posto di lavoro, a chiamata), `interruzione` (pausa, libero da ogni servizio). La categoria la
da':
- la **corsa**: guida per chi guida, disponibilita' per il secondo autista (D.Lgs. 234/2007 art. 3 b n. 2), altre
  mansioni per l'assistente a bordo;
- il **tipo di attivita'**, con il campo `tempo` dell'elenco dell'azienda (aziende.json versione 2); un'attivita' di guida
  (es. un trasferimento a vuoto) vale come la corsa per chi non guida;
- i **minuti non scritti** tra due elementi della giornata, con l'impostazione `soste_non_scritte` dell'azienda
  (obbligatoria nella versione 2): una categoria, e se serve un'altra oltre N minuti (es. fino a 30 minuti
  disponibilita', oltre interruzione).

Un file aziende.json della versione 1 si legge ancora: un tipo senza categoria conta per prudenza come altre mansioni (mai
come interruzione o riposo) e le soste non scritte come disponibilita'; le violazioni che vengono solo da questa prudenza
sono avvisi, e l'azienda ha un avviso con l'elenco dei tipi (K-CTR-101).

**Regimi.** Le leggi sugli orari e i contratti collettivi sono **dati** (norme.json versione 2, `regimi`): un regime e' un
insieme di regole di una fonte, con dove si applica. Il programma conosce solo i **tipi di regola** (come si conta); i
numeri e le fonti stanno nei dati. Un regime si applica a una persona in un giorno secondo:
- i **ruoli** del turno (`autista`, `secondo_autista`, `assistente`), i **rapporti** della persona e i suoi **contratti
  collettivi** (dati personali);
- le **corse** del giorno: tipi di servizio (dato particolare), mezzo (persone trasportabili compreso il conducente:
  posti + posti in piedi + 1; con i soli posti a sedere la condizione e' certa, solo con i posti in piedi e' da
  confermare), percorso della corsa (km dal primo all'ultimo passaggio, pieni e vuoti, oppure i `km_totali`) ed
  esclusioni (es. servizi regolari di linea fino a 50 km). Basta una corsa; ogni condizione puo' essere certa o da
  confermare. Senza km il regime e' "non determinabile" (avviso K-CTR-102) e si controlla per prudenza come se valesse;
  una giornata senza corse vale da confermare;
- l'**estensione**: una sola corsa che fa scattare il regime vale per tutta la settimana (lunedi' 00:00 - domenica 24:00)
  della persona, per alcune famiglie di regole (nota INL 61/2021: guida e riposi), e puo' **escludere** un altro regime
  per quelle famiglie (o lasciarlo solo da confermare). Un regime che prende le condizioni sulla corsa da un altro
  (`come_regime`, es. il D.Lgs. 234 dal Reg. 561) nei giorni in cui l'altro vale solo per l'estensione vale come dice
  `estensione_come_regime`: `da_confermare` (di base: che la segua non e' scritto nella legge, REGOLE.md) oppure `vale`.
  Con "da confermare" le sue violazioni in quei giorni sono avvisi con il motivo (K-011 aggiunta 1);
- le **esclusioni** delle corse: una voce esclude una corsa se ogni tipo di servizio della corsa e' tra i suoi tipi.
  Con `insieme_a` (K-011 aggiunta 1) la voce vale per i suoi tipi solo se la corsa ha anche uno di quei tipi (es. i
  disabili sulla stessa corsa dello scolastico: chi sale in piu' non cambia il tipo di servizio); le voci si sommano
  (es. "scolastico fino a 50 km" certa, "disabili insieme allo scolastico" certa, "disabili" da sola da confermare).

**Guida delle corse escluse** (`guida_delle_corse_escluse` del regime, K-011 aggiunta 1). Per le regole di guida e di
interruzione di un regime (guida di fila, guida massima) i minuti di guida delle corse che il regime esclude possono
contare come altre mansioni invece che come guida: nel Reg. 561/2006 la guida fuori dal suo campo e' "altre mansioni"
(art. 6 c. 5; guida TRACE II della Commissione; chiarimento n. 5 ad ANAV). `conta_come` e' la lettura certa,
`prudente` quella prudente (nel demo: altre mansioni nella certa, guida nella prudente, con un avviso); le corse escluse
solo "da confermare" nella lettura prudente sono sempre guida. Per il conteggio del lavoro restano lavoro. Un
trasferimento a vuoto segue la corsa a cui serve: quella dopo se arriva dove la corsa comincia, altrimenti quella prima se
parte da dove la corsa finisce; se non si capisce, conta da confermare (guida nella lettura prudente). Senza il campo la
guida e' guida per tutte le regole.

I regimi si **sommano**: una persona in un giorno puo' averne piu' di uno (es. il 561 per guida e riposi e il 234 per
l'orario di lavoro) e deve rispettarli tutti. Un giorno senza nessun regime non e' mai "regolare": `kzero ore` lo dice e,
per un dipendente, `kzero controlla` da' un avviso (K-CTR-107). I contratti collettivi sono regimi di tipo
`contratto_collettivo` nelle stesse norme, con la condizione `contratti_collettivi` (i codici scritti nelle persone):
stessi tipi di regola, una sola lettura, un solo posto da tenere aggiornato.

**Tipi di regola** (elenco chiuso, scritto nel programma; il "giorno" di ogni regola lo dice la regola, campo `periodo`):

| Tipo | Cosa conta | Campi (minuti, giorni) |
|---|---|---|
| `conteggio_lavoro` | Come il regime conta il lavoro: categorie contate, soste fino a N minuti contate per intero, quota del tempo inoperoso fuori residenza (fuori dal comune della presa servizio) o in residenza | `nome_misura`, `categorie`, `soste_fino_a_minuti`, `inoperoso_fuori_residenza`, `inoperoso_in_residenza` |
| `lavoro_massimo` | Lavoro nella giornata, nelle 24 ore dall'inizio, nella settimana, nel mese, o in media alla settimana su un periodo mobile; oltre il normale lo straordinario (avviso con l'obbligo scritto nei dati) | `periodo`, `massimo_minuti`, `normale_minuti`, `media`, `straordinario` |
| `guida_continua` | Guida massima prima di un'interruzione che azzera il conto (anche in parti nell'ordine, es. 15 + 30; alcune solo per i servizi occasionali); interruzioni brevi contate nella guida; eccezione per le soste ai capolinea | `massimo_minuti`, `azzera_con`, `interrompono`, `interruzioni_brevi_contate`, `eccezione_soste_capolinea_oltre_minuti` |
| `guida_massima` | Guida tra due riposi giornalieri (con l'estensione ammessa N volte a settimana), nella giornata, nella settimana, in due settimane, nel mese | `periodo`, `massimo_minuti`, `estensione` |
| `lavoro_continuo` | Lavoro di fila senza pausa e pause minime secondo il lavoro della giornata, in parti di almeno N minuti | `massimo_minuti`, `pause`, `frazione_minima_minuti` |
| `riposo_giornaliero` | Nelle 24 ore dall'inizio della giornata, entro 24 ore dalla fine del riposo precedente (regolare, frazionato nell'ordine, ridotto al massimo N volte tra due riposi settimanali), oppure tra due giornate; media su un periodo | `misura`, `minimo_minuti`, `frazionato`, `ridotto`, `media_riposo`, `reperibilita_interrompe` |
| `riposo_settimanale` | Riposo in ogni settimana (un riposo a cavallo di due settimane conta in una sola), ridotto, regolari in due settimane, entro N periodi di 24 ore, cumulo con la settimana accanto, compensazione entro N settimane attaccata a un riposo | `minimo_minuti`, `ridotto`, `regolari_in_due_settimane`, `entro_periodi_di_24_ore`, `cumulo_settimane`, `compensazione` |
| `lavoro_notturno` | Minuti di lavoro in una fascia (anche a cavallo della mezzanotte) e lavoro massimo nelle 24 ore con lavoro notturno | `fascia`, `massimo_minuti` |
| `giornate_massime` | Giornate di lavoro in un periodo mobile di anni, a ritroso dal giorno (con le giornate prima del pacchetto della persona) | `massimo_giornate`, `anni` |
| `ampiezza_massima` | Dalla prima all'ultima attivita' della giornata | `massimo_minuti` |
| `giorni_consecutivi` | Giorni di lavoro di fila | `massimo_giorni` |

**Letture certe e prudenti.** Una regola ha la sua lettura certa (i campi della regola) e, se la legge e' incerta, una
lettura **prudente** piu' severa (`prudente`: gli stessi campi, che cambiano solo dove serve, e la `nota` che spiega
perche'). Violare la lettura certa, con un regime che vale con certezza, e' un **errore**; violare solo la prudente, o
solo con un regime, un rapporto, un tipo di servizio, un mezzo o i km da confermare, un **avviso "da confermare"** con i
motivi. Una regola o un regime `da_confermare` senza lettura certa da' solo avvisi. Il programma non sceglie mai la
lettura piu' comoda per dire "regolare", e una finestra che esce dal periodo del pacchetto si conta con i dati che ci
sono: "verifica parziale" (K-CTR-104).

**Che cosa conta come "ora" per il contratto della persona** (`persone[].ore[]`): il lavoro contato dal regime che vale
quel giorno per la persona (es. il lavoro effettivo della L. 138, l'orario di lavoro del D.Lgs. 234); senza regime guida,
altre mansioni e disponibilita' sul posto. I conteggi possibili (K-011 aggiunta 1) sono quelli dei regimi che valgono con
certezza, quelli dei regimi da confermare e, se nessun regime vale con certezza, quello senza regime: nella lettura certa
conta il **piu' basso**, in quella prudente il **piu' alto**. Le ore `massime` sono limiti rigidi: errore K-CTR-119 solo
se tutti i conteggi superano il limite, altrimenti un avviso con il motivo (K-CTR-120). Le `previste` si mostrano in
`kzero ore` con la differenza. Le scelte sul lavoro massimo dell'azienda e della persona si contano allo stesso modo.

**Scelte dell'azienda e della persona** (aziende.json e persone.json versione 2, `scelte_orari`): facoltative, con la
forza `preferenza` (avviso) oppure `limite` (rigido: errore su un turno ricorrente, avviso su un'assegnazione del singolo
giorno, perche' la scelta dell'utente vince). Tipi: `lavoro_massimo` (giornata, settimana, mese), `guida_massima`
(giornata, settimana), `ampiezza_massima`, `riposo_giornaliero` (riposo minimo tra due giornate), `giorni_consecutivi`.
Una scelta della persona vince su quella dell'azienda dello stesso tipo e periodo. La legge resta sempre sopra: una
scelta piu' larga della legge si accetta con un avviso (K-CTR-106).

**Persona in prestito** (un turno di un'altra azienda, K-011 aggiunta 1). Le scelte sugli orari (`scelte_orari`) sono
quelle dell'azienda della persona (e le sue), anche nei turni che fa per un'altra azienda: sono un patto tra la persona e
chi la impiega. Le soste non scritte e la chiave del rientro sono invece quelle dell'azienda del turno: dicono come
quell'azienda organizza il suo turno. Le leggi si sommano su tutta la giornata, di qualunque azienda (D.Lgs. 234/2007 art.
4 c. 4). Le preferenze del K-008 (`fascia_oraria`,
`giorni_liberi`, `evita_turni`, `pausa_massima`) restano dove sono: le scelte nuove non le ripetono.

**Modo delle corse: OUT o tachigrafo** (aziende.json versione 2, `modo_corse`; decisione del supervisore del 28/10, K-011
aggiunta 1). Dove la legge lo permette (es. linee e scolastico fino a 50 km, fuori dal Reg. 561/2006) un'azienda puo'
lavorare **OUT** (con le regole nazionali, es. la L. 138) oppure registrare le corse con il **tachigrafo** e seguire per
scelta il regime (`regime`, es. R-561, e chi ne prende le condizioni con `come_regime`, es. il D.Lgs. 234). La scelta
si scrive per tipo di servizio (`per_tipo_servizio`), per servizio (`servizi`) o per corsa (`corse`): vince la piu'
precisa (corsa, poi servizio, poi tipo). Senza scelta decide la legge.
- **Tachigrafo**: il regime vale "per scelta dell'azienda" anche dove la legge lo esclude, con la sua `forza`
  (`preferenza`, di base: avvisi; `limite`: errore su un turno ricorrente, avviso su un'assegnazione del singolo giorno),
  anche con l'estensione alla settimana. Le violazioni hanno codici loro (K-CTR-127 e 128), separati da quelli della
  legge; dove vale la legge, vale la legge. La L. 138 resta sopra comunque (non la toglie una scelta).
- **OUT dove la legge vuole il regime** (es. una linea di 50,1 km): la scelta non vale, vale la legge, con un avviso
  (K-CTR-132) che suggerisce la forzatura se l'azienda e' sicura.
- **Scelte diverse sulla stessa corsa** (servizi o tipi diversi, il tachigrafo da una parte sola): decide l'impostazione
  `tipi_diversi` (`piu_prudente`, di base: il tachigrafo; oppure `out`, `tachigrafo`), con un avviso che suggerisce di
  scrivere la scelta per la corsa (K-CTR-133).
- **Dichiarazione** (`dichiarazione`, solo con `out`, per un servizio o una corsa): dove l'esclusione e' da confermare
  (es. un servizio solo per disabili che per l'azienda e' un servizio scolastico speciale), l'azienda lo dichiara
  escluso; da li' l'esclusione e' certa, con una sola nota (K-CTR-131) invece degli avvisi da confermare su ogni corsa.
  Se nel periodo del pacchetto non cambia niente (l'esclusione non e' da confermare, o nessun giorno con una persona), un
  avviso: K-CTR-135 (K-011 aggiunta 2).
- **Forzatura cosciente** (`forzatura`, solo con `out`, per un servizio o una corsa): dove con i dati scritti vale il
  regime (es. i km scritti sono sbagliati), l'azienda sceglie comunque OUT. Il programma pianifica come ha scelto
  l'azienda (nella lettura certa il regime non vale), ma la forzatura si vede sempre (`kzero controlla` K-CTR-129, il
  modo della corsa in `kzero giornata` e `kzero ore`) e il rischio e' un avviso: le violazioni che ci sarebbero con la
  legge come la calcolano i dati sono avvisi con il motivo "forzatura dell'azienda" e K-CTR-130 le riassume per corsa o
  servizio. Se nel periodo del pacchetto non cambia niente (con i dati scritti il regime non vale con certezza, o nessun
  giorno con una persona), un avviso: K-CTR-134 (K-011 aggiunta 2).
Dichiarazione e forzatura hanno `motivo` e `chi` (dati personali), `quando` e, per la forzatura, `fino_al` (facoltativo:
dopo quel giorno non vale piu').

**Riservatezza del modo delle corse** (K-011 aggiunta 2, decisioni dell'arbitro):
- la **forzatura** e' un dato comune, sempre visibile; motivo e chi sono personali;
- la **dichiarazione** e' un **dato particolare** (c'e' solo dove l'esclusione e' da confermare, quindi dice il tipo di
  servizio), nella cassaforte; motivo e chi, personali dentro un dato particolare, stanno tra i **legati** (servono tutti e
  due i permessi). Senza i dati particolari la riga del modo non la nomina (JSON `"dichiarazione": "riservato"` su ogni
  corsa) e K-CTR-131 si conta soltanto;
- tutto quello che dipende dalle **scelte per tipo di servizio** (che ci siano, che manchino, cosa dicono) e' un dato
  particolare: senza i dati particolari ogni corsa senza una scelta propria o del suo servizio ha la stessa riga, "modo:
  per un dato particolare" (JSON `"riservato"`), se l'azienda ha almeno una scelta per tipo; con i dati particolari si vede
  tutto, anche "nessuna scelta, decide la legge";
- i **regimi seguiti per scelta** (tachigrafo) di una persona che lavora per un'azienda con una scelta del tachigrafo per
  tipo di servizio (la sua o quella di un suo turno): senza i dati particolari sono riservati tutti (riga del regime, guida
  contata, tipo del riposo, K-CTR-127 e 128 solo contati), con una riga fissa per la persona, sempre: "Regimi seguiti per
  scelta dell'azienda: riservati".

**Chiave della pausa fuori dal posto (rientro)** (decisa dal supervisore il 20/10). Rientro = tra due corse della giornata la
persona (con o senza il mezzo) va in una rimessa (`rimesse.json`) o nel suo luogo di presa servizio, resta li' e torna;
una pausa dove finisce la corsa prima e' "sul posto" e la chiave non la riguarda. La chiave (`rientro` dell'azienda, e
della persona campo per campo) ha il **fermo minimo** in minuti, il **fattore della guida** a vuoto in piu', i **km a
vuoto in piu' al massimo** (facoltativo) e la **forza**. Il rientro e' giustificato se il tempo fermo li' (dall'arrivo
alla partenza) e' almeno il fermo minimo, se e' almeno il fattore per i minuti di guida a vuoto in piu' e, con il
massimo, se i km a vuoto in piu' non lo superano. "In piu'" = i trasferimenti con il mezzo verso il luogo e indietro meno
il trasferimento diretto che servirebbe comunque: zero se la corsa dopo comincia dove finisce quella prima. Altrimenti,
senza distanze, il diretto non si conosce ma non e' mai negativo: giustificato con certezza se basta anche contando
tutti i trasferimenti come in piu'; non giustificato con certezza se manca il fermo minimo; negli altri casi "non
giudicato: servono le distanze" (K-CTR-125), mai "giustificato". Lo stesso per i km (`km_vuoti` delle attivita').

### Come si legge la tabella dei campi

Per ogni file c'e' una tabella: **campo** (con il percorso: `luoghi[].nome` = il nome di ogni luogo
dell'elenco `luoghi`), **obbligatorio** (si'/no), **classe** (comune, personale, particolare) e
**significato**. I campi `schema` e `schema_versione`, presenti in ogni file, non sono ripetuti.

## I file, uno per uno

### pacchetto.json

Il manifesto: chi, quando, da dove vengono i dati, che livello di dati contiene, se ha una cassaforte. Schemi:
[docs/schema/pacchetto.v3.schema.json](schema/pacchetto.v3.schema.json) (versione attuale, K-018: i falsi allarmi),
[docs/schema/pacchetto.v2.schema.json](schema/pacchetto.v2.schema.json) (versione 2, K-010, ancora letta: e' la versione 3 senza
`falsi_allarmi`; per passare alla 3 si cambia solo `"schema_versione"`) e
[docs/schema/pacchetto.v1.schema.json](schema/pacchetto.v1.schema.json) (versione 1, ancora letta: e' la versione 2 senza
`cassaforte` e `porta_a_porta_sensibile`, e il fuso orario senza lunghezza massima; un manifesto 1 vale come "nessuna
cassaforte" e "il porta a porta non e' sensibile"). Per passare alla 2 si scrive `"schema_versione": 2`, si aggiunge
`"cassaforte": false` e si sceglie `porta_a_porta_sensibile`.

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `codice` | si' | comune | Codice del pacchetto (serve a dire da quale pacchetto ne deriva un altro; la cassaforte lo ripete per non finire in un altro pacchetto) |
| `nome` | no | comune | Nome del pacchetto |
| `dati_inventati` | no | comune | `true` = dati inventati (esempi, prove): non usarli come dati reali |
| `aziende[]` | si' | comune | Aziende presenti nel pacchetto (una o piu'): `codice`, `nome` |
| `periodo` | si' | comune | Periodo di validita' dei dati: `dal`, `al` (compresi) |
| `origine.tipo` | si' | comune | `rilevato_a_mano`, `calcolato`, `importato` oppure `scenario` |
| `origine.deriva_da` | no | comune | Codice del pacchetto da cui deriva |
| `origine.nota` | no | comune | Note sull'origine dei dati |
| `livello` | si' | comune | `solo_numeri` (consigliato) oppure `completo` |
| `fuso_orario` | si' | comune | Nome IANA del fuso (es. `Europe/Rome`), al massimo 64 caratteri (versione 2): gli orari sono orari locali di questo fuso |
| `valuta` | si' | comune | Codice ISO 4217 (es. `EUR`): i costi sono in questa valuta |
| `impostazioni.margine_trasbordo_minuti` | si' | comune | Scelta di chi pianifica: la corsa che riceve un trasbordo deve arrivare almeno tanti minuti prima della corsa che consegna |
| `impostazioni.porta_a_porta_sensibile` | si' (v2) | comune | `true` = chi viaggia porta a porta lascia capire un dato sulla salute (es. in Trentino il porta a porta e' di regola un servizio per persone con disabilita'): nome e casa di ogni passeggero porta a porta valgono come dati particolari, come quelli di chi va in un luogo sensibile (vedi "Luoghi sensibili"). `false` = il porta a porta non dice nulla sulla salute (es. trasporto scolastico in campagna) |
| `cassaforte` | si' (v2) | comune | `false` = nessuna cassaforte; altrimenti `id` (codice della cassaforte, 32 cifre esadecimali) e `generazione` (cresce a ogni richiusura). Lo scrive il programma (`kzero chiudi`, `kzero richiudi`): vedi [cassaforte.md](cassaforte.md) |
| `falsi_allarmi[]` | no (v3) | comune | Avvisi sui testi comuni spenti da chi scrive i dati (K-018, sotto): `controllo` (`K-CTR-136`, `K-CTR-137` o `K-CTR-138`), `file`, `campo`, `elemento` (facoltativo), `testo`, `motivo`, `quando` |

**Falsi allarmi** (K-018, versione 3). Gli avvisi sui nomi e sulle parole sulla salute nei testi comuni (docs/controlli.md, "Testi
comuni") possono sbagliare: una via che si chiama come un passeggero, un parcheggio che ha il nome del centro vicino. Chi scrive
i dati spegne l'avviso per quel testo, con il motivo: il controllo, il file, il campo come nella tabella dei campi di
docs/controlli.md (es. `servizi[].nome`, `luoghi[].nomi_alternativi[]`), il codice dell'elemento piu' vicino che ha un codice
(`elemento`, come nel messaggio dell'avviso) e il testo, uguale carattere per carattere. Vale solo per quel controllo, quel campo,
quell'elemento e quel testo: se il testo cambia l'avviso torna, e un falso allarme che non spegne piu' niente ha a sua volta un
avviso. Niente dati personali (come la forzatura del K-011 ma senza "chi"): solo `motivo` (testo comune, che entra anche lui nei
controlli) e `quando`. Sta nel manifesto perche' vale per qualunque file, anche per i testi che non sono di un'azienda (luoghi,
calendari), e perche' lo scrive chi prepara il pacchetto, come le altre impostazioni del manifesto. Il testo spento non e' un
testo libero (ha una sua definizione nello schema): non entra nei controlli, altrimenti si segnalerebbe da solo.

```json
"falsi_allarmi": [
  {
    "controllo": "K-CTR-138",
    "file": "luoghi.json",
    "campo": "luoghi[].nomi_alternativi[]",
    "elemento": "L-SOSTA-VALFONDA",
    "testo": "Valfonda, parcheggio del centro diurno",
    "motivo": "E' il parcheggio dove i pullman aspettano, accanto al centro: nessun passeggero sale o scende qui, quindi non e' un luogo sensibile.",
    "quando": "2026-11-12"
  }
]
```

```json
{
  "schema": "pacchetto",
  "schema_versione": 3,
  "codice": "DEMO-2026",
  "nome": "Pacchetto dimostrativo K-Zero",
  "dati_inventati": true,
  "aziende": [{ "codice": "ALFA", "nome": "Autoservizi Alfa" }, { "codice": "BETA", "nome": "Trasporti Beta" }],
  "periodo": { "dal": "2026-09-01", "al": "2027-08-31" },
  "origine": { "tipo": "scenario", "nota": "Dati inventati per la dimostrazione e le prove." },
  "livello": "completo",
  "fuso_orario": "Europe/Rome",
  "valuta": "EUR",
  "impostazioni": { "margine_trasbordo_minuti": 3, "porta_a_porta_sensibile": true },
  "cassaforte": false
}
```

### aziende.json

L'organizzazione la sceglie ogni azienda: qui stanno i suoi elenchi, con i suoi nomi, e le sue impostazioni.
In un consorzio ogni azienda del manifesto ha la sua riga. Le `impostazioni` del manifesto sono un'altra cosa:
scelte di chi pianifica, valide per tutto il pacchetto. Schemi: versione 3 (K-012: il tipo di servizio `ncc` nel modo delle
corse) [docs/schema/aziende.v3.schema.json](schema/aziende.v3.schema.json), che si legge ancora; versione 4 (K-018: le
parole sulla salute dell'azienda) [docs/schema/aziende.v4.schema.json](schema/aziende.v4.schema.json); versione 2 (K-011, orari
di lavoro), che si legge ancora, [docs/schema/aziende.v2.schema.json](schema/aziende.v2.schema.json); versione 1, che si legge
ancora (senza le categorie di tempo: avviso K-CTR-101), [docs/schema/aziende.v1.schema.json](schema/aziende.v1.schema.json);
versione 5 (K-032: il bordo della ditta sulle finestre dei centri, `finestre_centri`)
[docs/schema/aziende.v5.schema.json](schema/aziende.v5.schema.json), che si legge ancora; versione 6 (K-041: l'attesa massima della
ditta al trasbordo, `attesa_massima_trasbordo_minuti`) [docs/schema/aziende.v6.schema.json](schema/aziende.v6.schema.json), che si legge ancora; versione 7
(K-047: i metri sotto cui due luoghi sono lo stesso posto per il mezzo, `stesso_posto_metri`) [docs/schema/aziende.v7.schema.json](schema/aziende.v7.schema.json), che si legge
ancora; versione 8 (K-048: come si trattano le corse annullate, `corse_annullate`) [docs/schema/aziende.v8.schema.json](schema/aziende.v8.schema.json), che si legge ancora;
versione 9 (K-049: gli orari attorno a una corsa di linea che cambia, `minuti_prima_della_partenza`, `giorni_segno_cambio`, `attivita[].si_adatta_alla_corsa`)
[docs/schema/aziende.v9.schema.json](schema/aziende.v9.schema.json). Per passare a una versione dalla 3 alla 9 si scrive `"schema_versione"`: nient'altro cambia (dalla 4 in poi aggiungono solo campi
facoltativi; nelle versioni di prima il campo nuovo e' fermato dallo schema).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `aziende[].azienda` | si' | comune | Codice dell'azienda (dal manifesto); una riga per azienda (errore K-CTR-009 se ripetuta) |
| `aziende[].norme` | no | comune | Norme del paese che valgono per l'azienda (`norme.json`); senza, usi dei mezzi e abilitazioni non si controllano (avviso K-CTR-052) |
| `aziende[].impostazioni.ricovero_vicino_a_casa` | si' | comune | Il mezzo puo' dormire in un ricovero vicino a casa dell'autista: `preferito`, `ammesso`, `mai` (= sempre in rimessa) |
| `aziende[].impostazioni.abbinamento_autista_mezzo` | si' | comune | `nessuno`, `preferito`, `fisso` (ogni autista ha il suo mezzo, il mezzo abituale, e guida solo quello) |
| `aziende[].attivita[]` | no | comune | Tipi di attivita' senza passeggeri dei turni: `codice`, `nome`, `usa_il_mezzo` (true = impegna il mezzo del turno), `tempo` (versione 2, obbligatorio: la categoria di tempo), `nota`; `si_adatta_alla_corsa` (versione 9, K-049): true = quando la corsa di linea a cui e' attaccata cambia orario si accorcia o si allunga da sola (es. l'attesa in fermata); mai una pausa o una reperibilita' (lo ferma lo schema) |
| `aziende[].impostazioni.soste_non_scritte` | si' (v2) | comune | Versione 2: `categoria` dei minuti non scritti tra due elementi della giornata; con `oltre_minuti` e `categoria_oltre` le soste piu' lunghe hanno un'altra categoria |
| `aziende[].impostazioni.margine_giornate_massime` | no | comune | Versione 2: avviso quando mancano tante giornate al limite delle giornate massime (es. lavoro a chiamata, K-CTR-109) |
| `aziende[].scelte_orari[]` | no | comune | Versione 2: scelte dell'azienda sugli orari (`tipo`, `periodo`, `massimo_minuti`, `minimo_minuti` o `massimo_giorni`, `forza`, `nota`), vedi sopra |
| `aziende[].modo_corse` | no | comune | Versione 2 (K-011 aggiunta 1): OUT o tachigrafo (sopra, "Modo delle corse"): `regime`, `forza`, `tipi_diversi`, `per_tipo_servizio[]` (`tipo_servizio`, `modo`, `forza`, `nota`), `servizi[]` (`servizio`, ...) e `corse[]` (`corsa`, ...) con `modo` (`out`, `tachigrafo`), `forza`, `forzatura` o `dichiarazione` (solo con `out`), `nota`; `nota` |
| `modo_corse.*.forzatura` | no | personale (`motivo`, `chi`), comune (`quando`, `fino_al`) | Chi l'ha scritta, quando e perche'; `fino_al` facoltativo |
| `modo_corse.*.dichiarazione` | no | particolare (K-011 aggiunta 2); `motivo` e `chi` personali dentro un dato particolare (legati: tutti e due i permessi) | Chi l'ha scritta, quando e perche' |
| `aziende[].rientro` | no | comune | Versione 2: chiave del rientro: `fermo_minimo_minuti`, `fattore_guida`, `km_vuoti_massimi` (facoltativo), `forza` |
| `aziende[].speciali_esigenze[]` | no | comune | Versione 2: speciali esigenze dell'azienda per una regola di legge (`regola`, `riferimento`, `nota`), es. per lo straordinario non saltuario della L. 138 |
| `aziende[].tipi_assenza[]` | no | comune | Tipi di assenza delle persone (es. ferie, permesso, formazione): `codice`, `nome`, `nota`. Mai la causa |
| `aziende[].tipi_fermo[]` | no | comune | Tipi di fermo dei mezzi (es. revisione, manutenzione): `codice`, `nome`, `nota` |
| `aziende[].competenze[]` | no | comune | Competenze che un turno o un servizio puo' richiedere (es. conosce la linea B610, formato per la pedana): `codice`, `nome`, `nota` |
| `aziende[].parole_sulla_salute[]` | no (v4) | comune | K-018: parole ed espressioni in piu' di quelle delle norme del paese che per l'azienda lasciano capire un dato sulla salute (es. il nome di un centro, una sigla usata in azienda): per l'avviso K-CTR-137 sui testi dell'azienda e su quelli che non sono di un'azienda (docs/controlli.md, "Testi comuni") |
| `aziende[].finestre_centri[]` | no (v5) | comune | K-032: il **bordo della ditta**, per centro (`scuola`, un centro di `scuole.json`): `andata_minuti` e `ritorno_minuti` (con la finestra del regolamento: arrivo dall'apertura a tanti minuti dopo, partenza da tanti minuti prima della chiusura alla chiusura) oppure `anticipo_minuti` (con l'orario fisso: arrivo almeno tanti minuti prima dell'appuntamento), `nota`. Solo piu' stretto della regola: piu' largo, con l'altra forma, su una scuola o due volte e' un errore (K-CTR-223). Sotto, "Finestre dei centri" |
| `aziende[].attesa_massima_trasbordo_minuti` | no (v6) | comune | K-041: l'**attesa massima della ditta al trasbordo** della catena, in minuti (un numero intero da 0 a 1440): quanto la persona puo' aspettare la scheda B (all'andata dall'arrivo della scheda A alla partenza della B, al ritorno dall'arrivo della B alla partenza della A), un numero solo per l'andata e il ritorno, 0 ammesso. Vale per le schede utente dei contratti dell'azienda; con il limite del regolamento vale il piu' stretto (un limite della ditta piu' largo non allarga niente e non e' un errore). Oltre il limite solo un avviso (K-CTR-248). Il perche' si scrive nella `nota` dell'azienda. Sotto, "Legami persona -> scheda servizio" (la catena) |
| `aziende[].stesso_posto_metri` | no (v7) | comune | K-047: sotto questi metri, in linea d'aria, per il mezzo due luoghi sono **lo stesso posto** (le due fermate di fronte, la piazza e la scuola accanto): l'avviso K-CTR-256 tace. Un numero intero da 1 a 500. Spegne solo l'avviso: i km non cambiano. In un passaggio del mezzo tra due aziende serve il numero di tutte e due, e vale il piu' piccolo. Senza il numero l'avviso c'e' |
| `aziende[].minuti_prima_della_partenza` | no (v9) | comune | K-049: i minuti che un turno deve avere prima della partenza di una corsa, da 0 a 60 (sotto linee.json, "Gli orari attorno alla corsa"). Chi non lo scrive non si ferma per i minuti: l'uscita li dice lo stesso |
| `aziende[].giorni_segno_cambio` | no (v9) | comune | K-049: per quanti giorni di calendario `kzero giornata` segna in cima al turno un orario o un percorso nuovo, da 0 (mai) a 90. Chi non lo scrive: 14 |
| `aziende[].corse_annullate` | no (v8) | comune | K-048: tre scelte separate per le corse annullate dei suoi turni (sotto turni.json, "La corsa annullata nel turno"), ognuna facoltativa: `come_si_vede` (`resta`, `tolta`), `orario_autista` (`solito`, `dopo`), `senza_corse` (`viene`, `non_viene`). Chi non ha scelto: `resta`, `solito`, `viene`. Una singola interruzione puo' dire altro (linee.json) |
| `aziende[].nota` | no | comune | Note |

Le impostazioni sono solo dati: il costo delle scelte lo mostrera' il calcolo. Nel codice non c'e' nessun tipo di
attivita', assenza, fermo o competenza: sono nomi nei dati. Nel demo (K-011) le categorie dubbie sono scelte per
prudenza: `ATTESA` (attesa con il mezzo) e `SOSTA` (sosta al capolinea di Beta) sono disponibilita' e non interruzione,
perche' il conducente resta con il mezzo e non e' libero da ogni servizio (per il 561 la disponibilita' non e' una
interruzione, art. 4 d; per la L. 138 e' lavoro effettivo, art. 6; per il 234 non e' orario di lavoro, art. 3); `RICARICA`
e `RISERVA` disponibilita'; `A-PIEDI` altre mansioni (spostarsi per il servizio e' lavoro). I codici delle competenze si confrontano come testi: in un
consorzio le aziende che si scambiano persone usano gli stessi codici per le stesse competenze.

### norme.json

Le norme di un paese che servono a controllare chi guida cosa e quale mezzo fa quale servizio e, dalla versione 2
(K-011), le leggi e i contratti collettivi sugli orari di lavoro. **Nessuna patente, nessun uso e nessun limite di
orario e' scritto nel programma**: tutto e' un dato con la fonte, e cio' che non e' certo si segna `da_confermare`.
Schemi: versione 4 (K-018) [docs/schema/norme.v4.schema.json](schema/norme.v4.schema.json): le parole sulla salute del paese
(`parole_sulla_salute`); versione 3 (K-012), che si legge ancora (senza l'elenco: nessun avviso sulle parole sulla salute da
queste norme), [docs/schema/norme.v3.schema.json](schema/norme.v3.schema.json): il tipo di servizio `ncc` e i
servizi occasionali di un regime tipo per tipo; versione 2, che si legge ancora (un solo `da_confermare` per tutti i
servizi occasionali: vale per ogni tipo dell'elenco, e `altro` resta `altro`),
[docs/schema/norme.v2.schema.json](schema/norme.v2.schema.json); versione 1, che si legge ancora (nessun regime: per i
dipendenti l'avviso K-CTR-107), [docs/schema/norme.v1.schema.json](schema/norme.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `norme[].codice` | si' | comune | Codice delle norme (es. `N-IT`) |
| `norme[].nome` | si' | comune | Nome |
| `norme[].paese` | si' | comune | Paese, codice ISO 3166-1 di due lettere |
| `norme[].abilitazioni[]` | no | comune | Elenco delle abilitazioni del paese: `codice`, `nome`, `fonte`, `nota` (in Italia patenti B, D1, D, DE, CQC persone, KB, carta del conducente; in Germania anche il "P-Schein") |
| `norme[].usi[]` | no | comune | Elenco degli usi dei mezzi come li scrive la carta di circolazione: `codice`, `nome`, `fonte`, `nota` (in Italia servizio di linea, noleggio con conducente, uso proprio) |
| `norme[].requisiti_guida[]` | no | comune | Requisiti per guidare: `categorie` (M1, M2, M3), `posti_da`, `posti_fino_a`, `rimorchio`, `usi` (facoltativi) e le `alternative`; `fonte`, `da_confermare`, `nota` |
| `requisiti_guida[].alternative[]` | si' | comune | Modi di soddisfare il requisito (ne basta uno): `abilitazioni[]` da avere tutte insieme; facoltativi `posti_fino_a` e `lunghezza_fino_a_m` (es. la patente D1 fino a 16 posti e 8 m) |
| `norme[].usi_per_servizio[]` | no | comune | Usi dei mezzi ammessi per tipo di servizio: `tipi_servizio`, `usi` (ne basta uno), `fonte`, `da_confermare`, `nota` |
| `norme[].regimi[]` | no | comune | Versione 2: leggi e contratti collettivi sugli orari (sopra, "Orari di lavoro"): `codice`, `nome`, `tipo` (`legge`, `contratto_collettivo`), `fonte`, `valido_dal`, `valido_al`, `da_confermare`, `nota`, `si_applica`, `esclusioni`, `servizi_occasionali`, `estensione`, `esclude`, `casi_non_trattati`, `regole` |
| `regimi[].si_applica` | no | comune | `ruoli`, `rapporti`, `contratti_collettivi`, `tipi_servizio` (ognuno con i valori `certi` e quelli `da_confermare`), `mezzi` (`persone_trasportabili_oltre`), `percorso` (`fino_a_km`, `oltre_km`), `come_regime` (le condizioni sulla corsa di un altro regime) con `estensione_come_regime` (`vale` o `da_confermare`, di base); senza una condizione vale per tutti |
| `regimi[].servizi_occasionali` | no | comune | Tipi di servizio che sono servizi occasionali per le regole che valgono solo per loro (es. l'interruzione di 15 + 15 minuti del Reg. 561/2006, art. 7). Versione 3 (K-012): `tipi_servizio` con i `certi` e quelli `da_confermare`, come in `si_applica`, e la `fonte`; un servizio occasionale da confermare da' avvisi con il motivo, mai un errore. Versione 2: `tipi_servizio` (elenco) e un solo `da_confermare` per tutti |
| `regimi[].esclusioni[]` | no | comune | Corse escluse: `tipi_servizio` (ogni tipo della corsa deve essere escluso), `insieme_a` (la voce vale solo se la corsa ha anche uno di questi tipi), `percorso_fino_a_km`, `da_confermare`, `fonte`, `nota` |
| `regimi[].guida_delle_corse_escluse` | no | comune | Versione 2 (K-011 aggiunta 1): come contano per le regole di guida del regime i minuti di guida delle corse escluse: `conta_come` (lettura certa) e `prudente` (`guida`, `altre_mansioni`), `fonte`, `nota` |
| `regimi[].estensione` | no | comune | `ambito` `settimana` e le `famiglie` di regole (`guida`, `riposi`, `lavoro`, `notturno`, `giornate`) per cui una corsa vale tutta la settimana |
| `regimi[].esclude[]` | no | comune | Altri regimi esclusi (o lasciati da confermare) per alcune famiglie nei giorni o nelle settimane in cui questo vale con certezza: `regime`, `famiglie`, `effetto` (`esclude`, `da_confermare`) |
| `regimi[].regole[]` | si' | comune | Regole: `codice` (unico nelle norme), `tipo`, `famiglia`, `fonte`, `periodo`, `misura`, i campi del tipo, `prudente`, `da_confermare`, `nota` |
| `norme[].cambi_ora` | no | comune | Versione 2: `fonte` e `date` (`data`, `da`, `a`) dei cambi dell'ora del paese |
| `norme[].parole_sulla_salute[]` | no (v4) | comune | K-018: parole ed espressioni che nel paese lasciano capire un dato sulla salute (sotto), per gli avvisi K-CTR-137 e K-CTR-138 |
| `norme[].nota` | no | comune | Note |

Come si usano:
- **requisiti di guida**: per il mezzo di un turno valgono tutti i requisiti che gli corrispondono (categoria, posti
  per i passeggeri, rimorchio e, se il requisito ha degli usi, l'uso della carta di circolazione o un uso autorizzato
  del mezzo). Per ognuno l'autista deve avere tutte le abilitazioni di almeno un'alternativa i cui limiti valgono per
  quel mezzo (un mezzo senza la lunghezza non rispetta un limite di lunghezza: prudenza). Valgono le norme
  dell'azienda del turno;
- **usi per tipo di servizio**: per una corsa vale prima il regolamento del contratto del servizio (parametro
  `usi_dei_mezzi`), poi le norme dell'azienda del contratto. Senza regola, nessun uso e' richiesto. Il mezzo va bene
  se il suo `uso` e' tra quelli ammessi, oppure se ha un'autorizzazione a un uso ammesso valida quel giorno (la
  distrazione, vedi `mezzi.json`).

**Parole sulla salute** (K-018, versione 4). Le parole e le espressioni che, scritte in un testo comune (un nome, un codice, una
nota), lasciano capire un dato sulla salute: si confrontano per parole intere, senza maiuscole ne' accenti (una voce di due parole,
es. "centro diurno", le cerca una dopo l'altra). Sono un dato, come le regole: il programma non ne conosce nessuna. Valgono per i
testi delle aziende che seguono queste norme e per i testi che non sono di un'azienda; un'azienda ne aggiunge altre in
`aziende.json` (versione 4). I testi delle norme e dei regolamenti non si controllano: sono regole pubbliche con la fonte
(marcatura `x-kzero-regole-pubbliche` dei loro schemi). Nel demo (N-IT): disabili, disabile, handicap, centro diurno, terapia,
riabilitazione, GSH, individualizzato.

Nel demo le norme italiane (`N-IT`): patenti e usi dal Codice della strada (artt. 82 e 116), la CQC dal D.Lgs.
286/2005; il certificato KB per le autovetture a noleggio e la patente DE sono segnati "da confermare". Dalla versione 2
anche i regimi sugli orari R-L138 (L. 138/1958), R-561 (Reg. CE 561/2006), R-234 (D.Lgs. 234/2007), R-CHIAMATA (D.Lgs.
81/2015 art. 13) e il contratto collettivo inventato ESEMPIO-01, con le fonti e le letture da confermare (REGOLE.md,
"Orari di lavoro").

### luoghi.json

Tutti i luoghi: `luoghi` (pubblici) e `luoghi_privati` (case di persone, dati personali). Schema:
[docs/schema/luoghi.v4.schema.json](schema/luoghi.v4.schema.json) (versione attuale, K-044: i limiti di accesso anche sui luoghi privati, la
causa e i periodi: sotto, "I limiti di accesso"); la versione 3 ([docs/schema/luoghi.v3.schema.json](schema/luoghi.v3.schema.json), K-033:
l'indirizzo dei luoghi privati a campi, `via`, `civico`, `frazione`, `cap`), la versione 2
([docs/schema/luoghi.v2.schema.json](schema/luoghi.v2.schema.json)) e la versione 1
([docs/schema/luoghi.v1.schema.json](schema/luoghi.v1.schema.json), senza `sensibile`) si leggono ancora: per passare alla
2 si scrive `"schema_versione": 2` e si segnano i luoghi sensibili; per passare alla 3 o alla 4 si cambia solo `"schema_versione"`. I comandi del
K-033 (`kzero casa-persona`, `kzero indirizzo-casa`, `kzero punto-persona` con un luogo nuovo) portano il file alla versione 3 solo quando un
luogo privato ha l'indirizzo a campi; altrimenti lo lasciano alla sua versione. Nessun comando e nessuna lettura delle schede abbassa la
versione o tocca i limiti degli altri luoghi.

Tipi dei luoghi pubblici: `fermata` (fermata pubblica), `scuola`, `centro` (diurno, terapie, socio-educativo...),
`rimessa`, `ricovero_esterno`, `punto_sosta` (dove il mezzo aspetta), `punto_trasbordo` (punto di trasbordo
autorizzato). Tipi dei luoghi privati: `porta_a_porta` (la casa del passeggero, dove sale e scende) e
`ricovero_esterno` (es. il garage presso la casa di un autista).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `luoghi[].codice` | si' | comune | Codice del luogo |
| `luoghi[].tipo` | si' | comune | Tipo di luogo pubblico (elenco sopra) |
| `luoghi[].nome` | si' | comune | Nome ufficiale |
| `luoghi[].nomi_alternativi[]` | no | comune | Altri nomi con cui il luogo compare (schede dei committenti, orari...) |
| `luoghi[].comune` | si' | comune | Comune: servira' a dividere il lavoro per zone |
| `luoghi[].coordinate` | no | comune | Posizione (senza coordinate: avviso K-CTR-035) |
| `luoghi[].codici_esterni[]` | no | comune | Codici del luogo in altri sistemi |
| `luoghi[].limiti_accesso` | no | comune | I limiti che valgono sempre: misure e massa massime (`lunghezza_massima_m`, `larghezza_massima_m`, `altezza_massima_m`, `massa_massima_t`: la massa a pieno carico) e `divieti[]`. Dalla versione 4 la causa di ogni misura: `lunghezza_massima_causa`, `larghezza_massima_causa`, `altezza_massima_causa`, `massa_massima_causa`, facoltative e mai senza la loro misura |
| `luoghi[].limiti_accesso.divieti[]` | no | comune | Divieto per un `mezzo` (codice) oppure per una `categoria` (M1, M2, M3; M2 vale anche per M3, sotto), con il `motivo` (`cartello`, `esperienza` dell'autista, `altro`), dalla versione 4 la `causa` (facoltativa) e una `nota` (obbligatoria con la causa `altro`) |
| `luoghi[].limiti_a_periodo[]` | no | comune | Versione 4 (K-044): limiti che valgono solo nei loro `periodi[]`, con le stesse misure, cause e divieti di `limiti_accesso` (sotto, "I limiti di accesso") |
| `luoghi[].trasbordo` | no | comune | Presente = punto di trasbordo autorizzato: `autorizzato_da` (es. "il consorzio, sentita la Provincia"), `data`, `documento` oppure `a_voce: true` (avviso K-CTR-043), `nota` |
| `luoghi[].sensibile` | no | comune | Versione 2: `true` = luogo sensibile, cioe' dire che una persona ci va lascia capire un dato sulla salute (es. un centro diurno, un centro di terapia). Lo sceglie chi scrive i dati: un doposcuola, anch'esso di tipo `centro`, di solito non lo e' (sotto) |
| `luoghi[].nota` | no | comune | Note |
| `luoghi_privati[].codice` | si' | comune | Codice del luogo (resta visibile: e' quello che compare al posto dei dati personali) |
| `luoghi_privati[].tipo` | si' | comune | `porta_a_porta` oppure `ricovero_esterno` |
| `luoghi_privati[].nome` | no | personale | Nome (es. "Casa Bianchi") |
| `luoghi_privati[].indirizzo` | no | personale | Indirizzo in un testo solo (il vecchio modo: dalla versione 3 si scrive a campi; il programma non lo divide mai da solo, avviso K-CTR-231 variante 1 sulle case delle schede persona). Non va insieme a `via` o `civico` (i comandi lo rifiutano: togliere la riga "indirizzo:") |
| `luoghi_privati[].via`, `civico`, `frazione`, `cap` | no | personale | Versione 3 (K-033): l'indirizzo a campi. La via senza civico ne' coordinate di una casa o di un punto delle schede persona: avviso K-CTR-231 |
| `luoghi_privati[].comune` | no | personale | Comune |
| `luoghi_privati[].coordinate` | no | personale | Posizione |
| `luoghi_privati[].codici_esterni[]` | no | personale | Codici in altri sistemi |
| `luoghi_privati[].limiti_accesso`, `luoghi_privati[].limiti_a_periodo[]` | no | comune | Versione 4 (K-044): come per i luoghi pubblici, ma **senza note** (lo schema le rifiuta): la spiegazione va nella `nota` del luogo, che e' personale |
| `luoghi_privati[].nota` | no | personale | Note |

**I limiti di accesso** (K-044, versione 4). Valgono per il luogo, non per la persona: chi ci abita non conta.
- Il **motivo** di un divieto dice come lo si sa (`cartello`, `esperienza`, `altro`); la **causa** dice che cosa c'e'. L'elenco delle cause e'
  fisso: `strada_stretta` (strada stretta), `curva_stretta` (curva o tornante stretto), `niente_spazio_per_girarsi`, `limite_di_peso` (ponte,
  strada), `altezza_limitata` (sottopasso, tetto, rami), `strada_sterrata_o_ripida`, `strada_dissestata` (dissestata, impraticabile o
  pericolosa), `altro`. Una causa per ogni divieto e una per ogni misura.
- I limiti di `limiti_accesso` valgono sempre; quelli di un blocco di `limiti_a_periodo` solo nei suoi `periodi` (basta che uno comprenda il
  giorno; il primo e l'ultimo giorno sono compresi). Un periodo e' in uno solo dei due modi: con date precise (`dal`, `al`; se `al` viene prima di
  `dal`: errore K-CTR-012), oppure ripetuto ogni anno (`ogni_anno_dal`, `ogni_anno_al`, con `giorno` e `mese`), anche a cavallo di capodanno (dal
  15/11 al 15/4). Un giorno che non esiste (31 aprile) lo rifiuta lo schema; il 29 febbraio e' ammesso: negli anni non bisestili un periodo che
  finisce il 29/2 finisce il 28/2, uno che comincia il 29/2 comincia l'1/3.
- In un giorno valgono insieme i limiti "sempre" e quelli dei periodi che lo comprendono: per ogni misura la massima **piu' bassa**, con la sua
  causa (altezza 3,0 sempre e 2,5 d'inverno: d'inverno 2,5); i divieti si uniscono, e lo stesso divieto scritto due volte conta una volta.
- **Un divieto per la categoria M2 vale anche per i mezzi M3**, piu' grandi: non serve scriverli tutti e due. Un divieto M1 vale solo per M1 (es. una
  strada riservata agli autobus), un divieto M3 solo per M3. Con i divieti M2 e M3 insieme (es. per due cause diverse) un M3 ha una riga sola, con
  tutte le cause. Per vietare un M2 ma non gli M3: un divieto per ogni `mezzo`.
- Sui luoghi privati tutti i limiti sono **dati comuni**: non dicono dove sta la casa ne' chi ci abita. Restano nel file normale di un pacchetto
  chiuso (docs/sicurezza.md, "Rischi che restano").
- I limiti si scrivono **a mano nel JSON**: nessun comando li scrive. In un pacchetto chiuso: `kzero esporta`, la modifica, `kzero richiudi`, con un
  utente che ha i dati personali e particolari.
- **Togliere un luogo toglie i suoi limiti**: il luogo privato di un punto che nessuno usa piu' (`kzero punto-persona --togli`) se ne va da
  luoghi.json con tutto quello che c'e' scritto.
- Il mezzo di un divieto che non e' in mezzi.json: K-CTR-010, come sempre, anche nei luoghi privati e nei limiti a periodo.
- **Chi li guarda**: `kzero controlla` (K-CTR-250, docs/controlli.md), per il mezzo di ogni versione di scheda servizio nei giorni in cui gira; sulle
  righe di un giro con la scelta "mezzo piu' grande" (giri.json) il mezzo della scelta, e se la scelta non lo scrive nessun controllo su quel
  giro. Per una misura limitata serve la misura del mezzo (`mezzi[].misure`): senza, l'avviso dice "non verificabile". Le corse, i turni e i
  tratti di strada non sono controllati.

```json
{
  "codice": "PAP-900",
  "tipo": "porta_a_porta",
  "limiti_accesso": { "altezza_massima_m": 3.0, "altezza_massima_causa": "altezza_limitata" },
  "limiti_a_periodo": [
    {
      "periodi": [
        { "ogni_anno_dal": { "giorno": 15, "mese": 11 }, "ogni_anno_al": { "giorno": 15, "mese": 4 } },
        { "dal": "2027-05-03", "al": "2027-05-14" }
      ],
      "altezza_massima_m": 2.5,
      "altezza_massima_causa": "strada_dissestata",
      "divieti": [{ "categoria": "M2", "motivo": "esperienza", "causa": "niente_spazio_per_girarsi" }]
    }
  ]
}
```

Un punto di trasbordo e' un luogo di tipo `punto_trasbordo`, oppure un altro luogo pubblico (es. un punto di
sosta) con il blocco `trasbordo`. Una casa non e' mai un punto di trasbordo.

**Le case e i punti delle schede persona** (K-033, P14 e P15 dell'arbitro). Un **codice nuovo** scritto con `kzero casa-persona` o con `kzero
punto-persona` crea **solo un luogo privato porta a porta** (mai un luogo pubblico, mai un ricovero): con le righe dell'indirizzo sull'ingresso.
Il codice e' un **dato comune** (si vede senza permessi, al posto dell'indirizzo): non deve contenere una parola del nome della persona o
dell'indirizzo (K-ERR-072 o K-ERR-073; es. `CASA-0007`, `PP-05`). L'**indirizzo** (nome, via, civico, frazione, comune, cap, coordinate, nota)
di una casa o di un punto privato di una persona delle schede persona e' sempre **legato** (sezione dei legati della cassaforte: si vede solo
con i dati personali e particolari insieme), anche senza luoghi sensibili e senza `porta_a_porta_sensibile`: la persona e' gia' legata (la
scheda dice la disabilita') e la sua casa direbbe dove abita. Restano **comuni** i codici (la casa di un giorno, il luogo di un punto, i giorni
e il periodo); il **documento della famiglia**, chi l'ha autorizzato e le **eccezioni alla consegna** sono dati particolari (chi ha autorizzato:
personale dentro un dato particolare, tra i legati).

**Luoghi sensibili** (K-009; regola nuova dal K-010). Il nome e la posizione di un centro diurno sono dati comuni (e' un
luogo pubblico), ma "Bianchi Luca scende al centro diurno", o "la corsa passa da Casa Bianchi e arriva al centro diurno",
e' un dato sulla salute di chi ci va. Dal K-010 la regola vale **per la persona, non per il luogo**: il nome, la casa e
gli altri dati personali di un passeggero **legato** a un luogo sensibile, e i dati della sua casa, valgono come **dati
particolari**, in **tutte le uscite** (non solo dove compare il centro); il centro si vede sempre. Si vedono solo
insieme ai dati particolari (`--includi-dati-particolari`, e con la cassaforte i permessi dei dati personali e
particolari); altrimenti al loro posto c'e' il codice, che nessuna uscita lega mai al nome. Cosi' la regola regge tra
uscite diverse: chi ha i soli dati personali non puo' leggere il nome in un'uscita e il centro accanto al codice della
casa in un'altra. Nella cassaforte quei dati stanno in una sezione a parte, quella dei legati, che si decifra solo con
tutti e due i permessi: chi ne ha uno solo (i personali o i particolari) non li puo' decifrare.

Chi e' legato (calcolato sul pacchetto, dai dati comuni; una regola sola nel codice, `LegameSensibile`):
- i passeggeri di un gruppo che va (o parte) da una scuola o un centro in un luogo sensibile, o che ha una fermata in un
  luogo sensibile; i passeggeri che salgono o scendono in un luogo sensibile;
- le case (punti porta a porta) dei passeggeri legati e quelle tra le fermate di un gruppo legato; le case toccate da
  una corsa che, da sola o con i suoi trasbordi, passa da un luogo sensibile; e i passeggeri che salgono o scendono in
  una casa legata;
- con `porta_a_porta_sensibile: true` nel manifesto (versione 2): tutte le case porta a porta e i loro passeggeri;
- (K-012) i committenti privati con un servizio legato: gruppi, fermate o passeggeri in un luogo sensibile, una corsa che
  passa da un luogo sensibile (da sola o con i trasbordi) o, con `porta_a_porta_sensibile`, case porta a porta (vedi
  committenti.json).

Non riguarda il personale (lavorare in un centro, o il garage presso la casa di un autista, non e' un dato sulla salute
di nessuno) ne' i conteggi. Nel demo il centro diurno `L-CENTRO` e' sensibile e il porta a porta e' sensibile. I nomi e
i codici liberi (servizi, gruppi, corse, turni, calendari, note) restano responsabilita' di chi scrive i dati: un nome
come "Trasporto al centro diurno" accanto all'elenco dei passeggeri dice lo stesso (docs/sicurezza.md). Dal K-018 un avviso
aiuta: una parola sulla salute in un testo comune (K-CTR-137) e un luogo pubblico non segnato sensibile con una di quelle parole
nel nome (K-CTR-138, "forse e' un luogo sensibile"); un luogo segnato sensibile puo' averle nel nome (docs/controlli.md).

```json
{
  "codice": "F-PRADELLO",
  "tipo": "fermata",
  "nome": "Pradello, Piazza",
  "nomi_alternativi": ["Pradello P.zza", "Pradello Chiesa"],
  "comune": "Pradello",
  "coordinate": { "lat": 46.4421, "lon": 11.0712 },
  "codici_esterni": [{ "sistema": "Trasporti Provinciali Valfonda", "tipo": "fermata", "codice": "5101" }]
}
```

### tratti.json

Tratti di strada tra due luoghi con i loro limiti (es. un sottopasso, una strada stretta). Schema:
[docs/schema/tratti.v1.schema.json](schema/tratti.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `tratti[].codice` | si' | comune | Codice del tratto |
| `tratti[].nome` | no | comune | Nome (es. "Sottopasso ferroviario di Montebrino") |
| `tratti[].da`, `tratti[].a` | si' | comune | Luoghi alle due estremita' |
| `tratti[].entrambi_i_sensi` | si' | comune | `true` = i limiti valgono nei due sensi |
| `tratti[].limiti` | si' | comune | Come i limiti di accesso dei luoghi: misure, massa, divieti |
| `tratti[].nota` | no | comune | Note |

```json
{
  "codice": "T-SOTTOPASSO-MONTEBRINO",
  "nome": "Sottopasso ferroviario di Montebrino",
  "da": "F-CASTELROVO",
  "a": "F-MONTEBRINO",
  "entrambi_i_sensi": true,
  "limiti": { "altezza_massima_m": 3.2, "divieti": [{ "categoria": "M3", "motivo": "cartello" }] }
}
```

### regolamenti.json

Un regolamento e' l'insieme dei parametri di un territorio o di un committente (es. il testo unico di una
Provincia). **Il programma non conosce nessun valore: li legge da qui.** Ogni contratto indica il
regolamento che vale per i suoi servizi. Schemi: [docs/schema/regolamenti.v7.schema.json](schema/regolamenti.v7.schema.json)
(versione attuale, K-041: l'attesa massima al trasbordo, `attesa_massima_trasbordo_minuti`; per passare alla 7 si cambia solo
`"schema_versione"`; nelle versioni di prima il parametro e' fermato dallo schema),
[docs/schema/regolamenti.v6.schema.json](schema/regolamenti.v6.schema.json)
(versione 6, ancora letta, K-033: il documento per salire fuori casa, `salita_fuori_casa`; per passare alla 6 si cambia solo `"schema_versione"`),
[docs/schema/regolamenti.v5.schema.json](schema/regolamenti.v5.schema.json)
(versione 5, ancora letta, K-032: la finestra oraria dei centri, `finestra_centri`; per passare alla 5 si cambia solo `"schema_versione"`),
[docs/schema/regolamenti.v4.schema.json](schema/regolamenti.v4.schema.json)
(versione 4, ancora letta, K-028: gli usi dei mezzi per i passeggeri in piedi, `passeggeri_in_piedi.usi_dei_mezzi`; per passare alla 4 si cambia
solo `"schema_versione"`), [docs/schema/regolamenti.v3.schema.json](schema/regolamenti.v3.schema.json)
(versione 3, ancora letta, K-012: il tipo di servizio `ncc` negli elenchi dei tipi; per passare alla 3 si cambia solo
`"schema_versione"`), [docs/schema/regolamenti.v2.schema.json](schema/regolamenti.v2.schema.json) (versione 2, ancora
letta) e [docs/schema/regolamenti.v1.schema.json](schema/regolamenti.v1.schema.json) (versione 1, ancora
letta: e' la versione 2 senza `usi_dei_mezzi` e `autorizzazione_del_committente`).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `regolamenti[].codice` | si' | comune | Codice del regolamento |
| `regolamenti[].ente` | si' | comune | Ente che lo ha scritto |
| `regolamenti[].titolo` | si' | comune | Titolo |
| `regolamenti[].documento` | si' | comune | Documento ufficiale (es. "Delibera della Giunta provinciale n. 2 del 10/01/2025") |
| `regolamenti[].valido_dal`, `valido_al` | no | comune | Date di validita' (un contratto scoperto per una parte del periodo: avviso K-CTR-046) |
| `regolamenti[].parametri` | si' | comune | I parametri, tutti facoltativi (tabella sotto) |
| `regolamenti[].nota` | no | comune | Note |

Ogni parametro ha la sua **fonte**: `fonte.punto` (obbligatorio, es. "1.B.1"), `fonte.documento` (se diverso
da quello del regolamento) e `fonte.riferimenti` (altre norme citate), piu' una `nota` facoltativa.

| Parametro | Forma | Significato |
|---|---|---|
| `attesa_massima_prima_minuti` | `valore` | Attesa massima a scuola prima dell'inizio delle lezioni |
| `attesa_massima_dopo_minuti` | `valore` | Attesa massima dopo la fine delle lezioni |
| `attesa_massima_trasbordo_minuti` | `valore` | Versione 7 (K-041). L'attesa massima della persona al **trasbordo** della catena (quanto aspetta la scheda B: all'andata dall'arrivo della scheda A alla partenza della B, al ritorno dall'arrivo della B alla partenza della A), un numero solo per l'andata e il ritorno, 0 ammesso. Vale il regolamento del contratto della scheda utente, mai quello della scheda A o della B. Oltre il limite solo un avviso (K-CTR-248). Senza il parametro: nessun limite del committente. Sotto, "Legami persona -> scheda servizio" (la catena) |
| `distanza_massima_casa_fermata_m` | `valore` | Distanza massima casa-fermata (metri) |
| `distanza_massima_fermata_scuola_m` | `valore` | Distanza massima fermata-scuola (metri) |
| `distanza_minima_tra_fermate_m` | `valore` | Distanza minima tra due fermate (metri) |
| `distanza_minima_casa_scuola_m` | `valori[]` per grado | Distanza minima casa-scuola per avere il trasporto |
| `alunni_minimi_per_servizio` | `valori[]` per grado | Alunni minimi per attivare un servizio |
| `durata_massima_a_bordo_minuti` | `valori[]` per grado | Durata massima a bordo |
| `assistente_a_bordo` | `condizioni[]` | Quando serve l'assistente a bordo |
| `adulto_alla_discesa` | `condizioni[]` | Quando serve un adulto alla fermata di discesa |
| `discesa_senza_adulto_con_autorizzazione` | `gradi[]` | Gradi per cui la discesa senza adulto e' ammessa con l'autorizzazione dei genitori |
| `passeggeri_in_piedi` | `non_ammessi_per_gradi[]`, `durata_massima_minuti`, `km_massimi`, `usi_dei_mezzi[]` | Passeggeri in piedi. Dal K-028 contano nei posti liberi di un giro solo se valgono tutte: nessuno a bordo nel giro ha un grado escluso; il tratto in piedi (dal primo all'ultimo tratto del giro con piu' persone dei posti a sedere) non supera la durata e i km (km non noti: non ammessi); con `usi_dei_mezzi` (versione 4) il mezzo ha uno di quegli usi, sulla carta di circolazione o con un'autorizzazione all'uso valida quel giorno (es. l'uso di linea: l'esercente di linea); il mezzo ha `posti_in_piedi`. Senza il parametro: solo seduti |
| `combinazioni_vietate` | `combinazioni[]` di `primo` e `secondo` | Passeggeri che non possono viaggiare insieme (per grado o tipo di gruppo) |
| `usi_dei_mezzi` | `valori[]` di `tipi_servizio` e `usi` | Versione 2. Usi dei mezzi ammessi per tipo di servizio, se il territorio decide diversamente dalle norme del paese (codici degli usi di `norme.json`) |
| `autorizzazione_del_committente` | `tipi_servizio[]` | Versione 2. Per questi tipi di servizio l'autista deve avere un'autorizzazione del committente del contratto (es. un cartellino di riconoscimento) |
| `finestra_centri` | `valori[]` di `tipi_centro` con `andata_minuti` e `ritorno_minuti`, oppure `orario_fisso: true` | Versione 5 (K-032). La finestra oraria dei centri per le schede persona, per tipo di centro: con i minuti, l'arrivo all'andata dall'apertura a `andata_minuti` dopo, la partenza al ritorno da `ritorno_minuti` prima della chiusura alla chiusura; con l'orario fisso (es. le terapie) l'orario della scheda e' l'appuntamento. Un tipo che non c'e': nessuna regola (avviso K-CTR-224); lo stesso tipo in due valori: errore K-CTR-229. Sotto, "Finestre dei centri" |
| `salita_fuori_casa` | `documento` (`obbligatorio` o `consigliato`), `fonte`, `nota` | Versione 6 (K-033). Il documento della famiglia per **salire** fuori casa (un punto all'andata delle schede persona): `obbligatorio` = il punto non si scrive senza (K-ERR-073; se la regola arriva dopo, avviso K-CTR-234); `consigliato` = il punto si scrive, con l'avviso K-CTR-233 finche' manca. Senza il parametro: come `consigliato`, con l'avviso K-CTR-235. Per **scendere** fuori casa il documento serve sempre, qualunque cosa dica il regolamento. Sotto, "Casa e punto della persona" |

`valori[]` per grado: elenco di `{ "gradi": [...], "valore": n }`. Gradi: `infanzia`, `primaria`,
`secondaria_primo_grado`, `secondaria_secondo_grado`.
`condizioni[]`: basta che ne valga una; una condizione vale se a bordo c'e' almeno uno dei `gradi`, dei
`tipi_gruppo`, delle `esigenze`, dei `tipi_servizio` e dei `tipi_centro` elencati (un elenco che manca non
pone condizioni) e, se c'e' `posti_passeggeri_oltre`, il mezzo ha piu' posti per i passeggeri di quel numero
(conducente escluso).

```json
"assistente_a_bordo": {
  "condizioni": [{ "gradi": ["infanzia"], "posti_passeggeri_oltre": 8 }],
  "fonte": { "punto": "1.C1.9", "riferimenti": "DM 31/01/1997" },
  "nota": "Il testo dice 'mezzi con piu' di 9 posti': letto come 9 posti compreso il conducente. Da confermare."
}
```

Il pacchetto demo ha due regolamenti: `R-TN` con i valori pubblici del testo unico della Provincia di Trento
(vedi REGOLE.md, parte 2) e `R-INV` con valori inventati e diversi, usato da un altro contratto: lo stesso
controllo con i due regolamenti da' esiti diversi (prova `due_regolamenti_*`).

### festivita.json

Le festivita' di un paese o di un territorio (le feste nazionali, il santo patrono di un comune), con la fonte.
**Nessuna festivita' e' scritta nel programma, nemmeno quelle mobili come Pasqua**: le date sono dati, e un
calendario le aggiunge o le toglie (sotto). Cosi' le feste si scrivono una volta sola e valgono per tutti i
calendari che le usano. Schema: [docs/schema/festivita.v1.schema.json](schema/festivita.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `festivita[].codice` | si' | comune | Codice del calendario delle festivita' |
| `festivita[].nome` | si' | comune | Nome (es. "Festivita' nazionali in Italia, 2026/27") |
| `festivita[].paese` | si' | comune | Paese, codice ISO 3166-1 di due lettere (`IT`, `DE`, `CH`...) |
| `festivita[].territorio` | no | comune | Territorio a cui vale (es. un comune); assente = tutto il paese |
| `festivita[].fonte` | si' | comune | `documento` (obbligatorio), `punto`, `riferimenti`: da dove vengono le date |
| `festivita[].date[]` | si' | comune | Le feste: `data`, `nome`, `da_confermare` (facoltativo), `nota` |
| `festivita[].nota` | no | comune | Note |

```json
{
  "codice": "FEST-VALFONDA",
  "nome": "Santo patrono di Valfonda (San Martino)",
  "paese": "IT",
  "territorio": "Comune di Valfonda (inventato)",
  "fonte": { "documento": "Statuto del Comune di Valfonda (inventato)", "punto": "art. 3" },
  "date": [{ "data": "2026-11-11", "nome": "San Martino, patrono di Valfonda" }]
}
```

### calendari.json

Quando vale un servizio, una corsa o un turno. Schemi: [docs/schema/calendari.v2.schema.json](schema/calendari.v2.schema.json)
(versione attuale) e [docs/schema/calendari.v1.schema.json](schema/calendari.v1.schema.json) (versione 1, ancora letta:
e' la versione 2 senza `aggiunge` e `toglie`).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `calendari[].codice` | si' | comune | Codice del calendario |
| `calendari[].nome` | no | comune | Nome |
| `calendari[].codici_esterni[]` | no | comune | Codici in altri sistemi (es. i periodi "o", "f1"... di un committente) |
| `calendari[].base` | no | comune | Calendario di base: questo calendario vale solo nei giorni in cui vale anche la base |
| `calendari[].dal`, `calendari[].al` | si' | comune | Primo e ultimo giorno |
| `calendari[].giorni[]` | si' | comune | Giorni della settimana: `lunedi` ... `domenica` (anche nessuno, se si usano solo date aggiunte) |
| `calendari[].date_aggiunte[]` | no | comune | Date in cui vale anche se non e' uno dei giorni indicati |
| `calendari[].date_tolte[]` | no | comune | Date in cui non vale |
| `calendari[].sospensioni[]` | no | comune | Periodi in cui non vale: `dal`, `al`, `motivo` (es. "chiusura del centro") |
| `calendari[].aggiunge` | no | comune | Versione 2. Giorni di altri calendari (`calendari[]`) o di calendari delle festivita' (`festivita[]`) in cui questo calendario vale, dentro il suo periodo |
| `calendari[].toglie` | no | comune | Versione 2. Giorni di altri calendari (`calendari[]`) o di calendari delle festivita' (`festivita[]`) in cui questo calendario non vale |
| `calendari[].nota` | no | comune | Note |

Come si decide se un calendario vale in un giorno (il primo punto che decide vince):
1. le date tolte e le sospensioni prevalgono su tutto: il calendario non vale;
2. le date aggiunte: vale (sono una scelta precisa dell'utente, quindi valgono anche contro un calendario tolto);
3. fuori dal periodo (`dal`, `al`) non vale;
4. un giorno di un calendario tolto (`toglie`): non vale;
5. un giorno di un calendario aggiunto (`aggiunge`): vale, anche se non e' uno dei giorni della settimana;
6. altrimenti il giorno deve essere uno dei giorni della settimana e, se c'e' una base, valere anche per la base.

Con questi elementi si scrivono una volta sola: i periodi di un committente; "feriali" (da lunedi' a sabato,
`toglie` le festivita'); "festivi" (`giorni` = domenica, `aggiunge` le festivita'); "scolastici" (base = giorni di
scuola); "estivo" e "invernale" (periodi); "solo nei giorni scolastici escluso il sabato" (base = giorni di scuola,
giorni = da lunedi' a venerdi'); l'attivazione o la disattivazione di un servizio (periodo o sospensione); i giorni
sparsi (lunedi', mercoledi', giovedi'). Un calendario che si basa su se stesso (K-CTR-016) o che si combina con se
stesso (K-CTR-049), direttamente o attraverso altri, e' un errore.

```json
{
  "codice": "CAL-FERIALI",
  "nome": "Giorni feriali (da lunedi' a sabato, festivi esclusi)",
  "dal": "2026-09-01",
  "al": "2027-08-31",
  "giorni": ["lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato"],
  "toglie": { "festivita": ["FEST-IT"] }
}
```

```json
{
  "codice": "CAL-LMG",
  "nome": "Lunedi', mercoledi' e giovedi'",
  "dal": "2026-09-01",
  "al": "2027-07-30",
  "giorni": ["lunedi", "mercoledi", "giovedi"],
  "date_aggiunte": ["2026-12-22"],
  "date_tolte": ["2027-06-02"],
  "sospensioni": [{ "dal": "2026-12-24", "al": "2026-12-31", "motivo": "Chiusura per le feste" }]
}
```

### scuole.json

Scuole e centri (prima "destinazioni"). Schemi: [docs/schema/scuole.v2.schema.json](schema/scuole.v2.schema.json) (versione
attuale, K-032: il `calendario` e, solo per i centri di terapie, gli orari facoltativi; per passare alla 2 si cambia solo
`"schema_versione"`) e [docs/schema/scuole.v1.schema.json](schema/scuole.v1.schema.json) (versione 1, ancora letta).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `scuole[].codice` | si' | comune | Codice della scuola o del centro |
| `scuole[].nome` | si' | comune | Nome |
| `scuole[].luogo` | si' | comune | Luogo (di tipo `scuola` o `centro`) |
| `scuole[].codici_esterni[]` | no | comune | Codici in altri sistemi |
| `scuole[].tipo` | si' | comune | `scuola` oppure `centro` |
| `scuole[].grado` | per le scuole | comune | `infanzia`, `primaria`, `secondaria_primo_grado`, `secondaria_secondo_grado` |
| `scuole[].tipo_centro` | per i centri | comune | `valore`: `diurno`, `terapie`, `socio_educativo` oppure `altro` con `descrizione` |
| `scuole[].orari[]` | si' (v2: no per i centri di terapie) | comune | Orari per periodo e giorni della settimana (sotto). Un centro di terapie senza orari (versione 2): il bordo duro non si controlla, la regola dell'appuntamento si' (K-CTR-225 variante 3) |
| `scuole[].calendario` | no (v2) | comune | K-032: il calendario (`calendari.json`) dei giorni in cui la scuola o il centro e' aperto, per le schede persona che arrivano li' all'andata o partono da li' al ritorno: un giorno chiuso, niente viaggio. Senza, o fuori dal suo periodo, i viaggi si contano come senza calendario (avviso K-CTR-226) |
| `scuole[].durata_massima_a_bordo_minuti` | no | comune | Durata massima a bordo per chi va in questa scuola |
| `scuole[].salita_non_prima_di` | no | comune | Ora piu' presto di salita |
| `scuole[].nota` | no | comune | Note |
| `orari[].dal`, `orari[].al`, `orari[].giorni[]` | si' | comune | Periodo e giorni a cui vale l'orario |
| `orari[].inizio`, `orari[].fine` | si' | comune | Inizio e fine delle lezioni, o apertura e chiusura |
| `orari[].arrivo_entro` | no | comune | Ora di arrivo richiesta (es. centro: arrivo entro le 09:00) |
| `orari[].attesa_concordata` | no | comune | `prima_minuti`, `dopo_minuti` accettati dalla scuola, con il riferimento dell'`accordo`; devono stare dentro i limiti del regolamento del contratto (errore K-CTR-021). Per un centro (K-032) sono dentro l'orario: arrivo entro `prima_minuti` dall'apertura, partenza da `dopo_minuti` prima della chiusura, mai piu' larghi della finestra del regolamento (K-CTR-021 varianti 2 e 3) |
| `orari[].orari_autorizzati[]` | no | comune | Orari di `arrivo` o di `ripresa` autorizzati, con il riferimento dell'`accordo`. Per un centro dentro l'orario del centro (fuori: errore K-CTR-228, non vale) |

### committenti.json

Chi affida i servizi: un **ente** (un consorzio, una Provincia, un Comune, una scuola, un'associazione, un'agenzia) oppure,
dalla versione 2 (K-012), un **privato** (una persona, es. chi prenota un noleggio per un matrimonio). Schemi:
[docs/schema/committenti.v2.schema.json](schema/committenti.v2.schema.json) (versione attuale) e
[docs/schema/committenti.v1.schema.json](schema/committenti.v1.schema.json) (versione 1, ancora letta: e' la versione 2 senza
`committenti_privati`; per passare alla 2 si cambia solo `"schema_versione"`).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `committenti[].codice` | si' | comune | Codice del committente (un ente) |
| `committenti[].nome` | si' | comune | Nome (es. un consorzio, una Provincia, un Comune, un'associazione) |
| `committenti[].codici_esterni[]` | no | comune | Codici in altri sistemi |
| `committenti[].nota` | no | comune | Note |
| `committenti_privati[].codice` | si' | comune | Versione 2. Codice del committente privato: resta visibile al posto del nome (unico con i codici degli enti) |
| `committenti_privati[].nome` | no | personale | Nome e cognome della persona |
| `committenti_privati[].codici_esterni[]` | no | comune | Codici in altri sistemi |
| `committenti_privati[].nota` | no | personale | Note |

**Committenti privati** (K-012). Per un privato il nome e la nota sono **dati personali**: nella cassaforte, di base sostituiti
dal codice nelle uscite (`kzero giornata` e `kzero dimostrazione` mostrano il nome del committente dal K-012), mai nel pacchetto
"solo numeri" (lo dice K-CTR-019: il committente resta, con il solo codice). Per un ente restano comuni, come prima. Il formato
non ha campi per telefono, mail o codice fiscale e non li avra'. Il nome **non si perde mai**: chi ha il permesso dei dati
personali lo vede sempre (se il privato e' legato a un luogo sensibile, chi ha i permessi dei dati personali e particolari);
gli altri vedono il codice. Le classi restano campo per campo, ricavate dagli schemi: i privati stanno in un **elenco a parte**,
come i luoghi privati, invece di un campo che cambia classe secondo un altro valore (DECISIONI.md, K-012).

**Il legame con la salute**: il nome di un privato segue la stessa regola dei passeggeri (sotto, "Luoghi sensibili" in
luoghi.json): se un servizio di un suo contratto ha gruppi, fermate o passeggeri in un luogo sensibile, ha una corsa che passa
da un luogo sensibile (anche con i trasbordi) o, con `porta_a_porta_sensibile`, ha case porta a porta, i suoi dati personali
sono **legati**: si vedono solo con i dati personali e particolari insieme (nella cassaforte, la sezione dei legati).
Altrimenti sono solo personali, come il nome di un passeggero di un servizio per disabili diretto a una scuola (il tipo del
servizio resta un dato particolare).

**Restano dati comuni, scelti dall'utente**: il codice del committente e i suoi codici esterni, il codice e il nome dei suoi
servizi e dei suoi contratti. **Non devono contenere il nome del privato** (es. non "Matrimonio Rossi", ma "Noleggio per un
matrimonio"; non il codice "ROSSI"): sono dati comuni e si vedono in tutte le uscite. Dal K-018 lo dice un avviso (K-CTR-136,
docs/controlli.md "Testi comuni"): il nome intero del privato in qualunque testo comune, una parola del suo nome nel suo codice e
nei suoi codici esterni, nei suoi contratti e nei loro servizi e gruppi.

### contratti.json

Il contratto lega un committente e un'azienda e dice le regole che valgono per i suoi servizi.
Senza importi: i soldi saranno un mandato a parte. Schema: [docs/schema/contratti.v1.schema.json](schema/contratti.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `contratti[].codice` | si' | comune | Codice del contratto |
| `contratti[].nome` | no | comune | Nome |
| `contratti[].codici_esterni[]` | no | comune | Codici in altri sistemi |
| `contratti[].committente` | si' | comune | Committente |
| `contratti[].azienda` | si' | comune | Azienda che svolge i servizi |
| `contratti[].regolamento` | si' | comune | Regolamento che vale per i servizi del contratto |
| `contratti[].valido_dal`, `valido_al` | no | comune | Date di validita' |
| `contratti[].assistente_fornito_da` | si' | comune | `committente` (per l'azienda l'assistente occupa solo un posto) oppure `azienda` (va pianificato e pagato come l'autista) |
| `contratti[].regole.posti_minimi` | no | comune | Mezzo minimo: posti per i passeggeri |
| `contratti[].regole.posti_massimi` | no | comune | Mezzo massimo ammesso (piu' piccolo del minimo: errore K-CTR-022) |
| `contratti[].regole.pedana_obbligatoria` | no | comune | Pedana obbligatoria su tutti i servizi del contratto |
| `contratti[].regole.durata_massima_a_bordo_minuti` | no | comune | Durata massima a bordo |
| `contratti[].regole.categoria_riconosciuta` | no | comune | Categoria richiesta dal committente: un mezzo piu' grande non da' diritto a una categoria piu' alta |
| `contratti[].nota` | no | comune | Note |

### gruppi_servizi.json

Servizi affidati insieme con lo stesso contratto (es. un "lotto"): di solito un servizio si perde o si
scambia una corsa alla volta, a volte un intero lotto. Schema:
[docs/schema/gruppi_servizi.v1.schema.json](schema/gruppi_servizi.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `gruppi_servizi[].codice` | si' | comune | Codice del gruppo |
| `gruppi_servizi[].nome` | no | comune | Nome (es. "Lotto 2 Valle Alta") |
| `gruppi_servizi[].contratto` | si' | comune | Contratto: tutti i suoi servizi devono avere questo contratto (errore K-CTR-032) |
| `gruppi_servizi[].servizi[]` | si' | comune | Servizi del gruppo (un servizio sta in un solo gruppo: errore K-CTR-033) |
| `gruppi_servizi[].nota` | no | comune | Note |

### servizi.json

Il **servizio** e' il lavoro che un committente affida con un contratto: si paga, si perde, si rinuncia,
si scambia. La sua **domanda** dice chi deve andare da dove a dove ed entro quando, indipendente dalle corse
di oggi: cosi' un calcolo futuro potra' rifare i giri con mezzi diversi. Schema:
[docs/schema/servizi.v4.schema.json](schema/servizi.v4.schema.json) (versione attuale, K-021: `individualizzato`; per passare
alla 4 si cambia solo `"schema_versione"`; `kzero leggi-schede` scrive la 4),
[docs/schema/servizi.v3.schema.json](schema/servizi.v3.schema.json) (versione 3, ancora letta: K-012, il tipo `ncc`),
[docs/schema/servizi.v2.schema.json](schema/servizi.v2.schema.json) (versione 2,
ancora letta: un servizio `altro` resta `altro`, mai `ncc` da solo) e
[docs/schema/servizi.v1.schema.json](schema/servizi.v1.schema.json) (versione 1, ancora letta: e' la versione 2 senza
`competenze_richieste`).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `servizi[].codice` | si' | comune | Codice del servizio |
| `servizi[].nome` | no | comune | Nome |
| `servizi[].codici_esterni[]` | no | comune | Es. sistema "Consorzio", tipo "servizio", codice "1234567/1"; scheda handicap "12345" |
| `servizi[].tipo` | si' | particolare | Tipo dichiarato dal committente: `linea`, `scolastico`, `disabili`, `ncc` (versione 3, sotto), `altro` (con `tipo_descrizione`). "Promiscuo" non si dichiara: lo ricava il programma sulla corsa |
| `servizi[].tipo_descrizione` | con `altro` | particolare | Descrizione del tipo |
| `servizi[].contratto` | si' | comune | Contratto |
| `servizi[].calendario` | si' | comune | Calendario |
| `servizi[].liberta_oraria.tipo` | si' | comune | `fissa` (orari del committente, es. l'orario pubblico di una linea) oppure `libera` (liberi dentro il regolamento) |
| `servizi[].liberta_oraria.soglia_da_concordare_minuti` | con `libera` | comune | Scelta dall'utente: oltre questo spostamento un cambio d'orario va segnalato come "da concordare" |
| `servizi[].regole` | no | comune | Regole proprie del servizio, se diverse dal contratto: `posti_minimi`, `posti_massimi`, `durata_massima_a_bordo_minuti`, `categoria_riconosciuta` |
| `servizi[].regole.pedana_obbligatoria` | no | particolare | Pedana obbligatoria per questo servizio: dice che a bordo viaggia una carrozzina |
| `servizi[].domanda.gruppi[]` | si' | | Gruppi di passeggeri (sotto) |
| `servizi[].competenze_richieste[]` | no | particolare | Versione 2. Competenze richieste a chi fa il servizio (codici dell'elenco dell'azienda del contratto). Dato particolare: una competenza come "formato per la pedana" fa capire che a bordo viaggia una carrozzina |
| `servizi[].individualizzato` | no | particolare | Versione 4 (K-021). `true` = servizio individualizzato: il committente lo fa per un solo utente (la casella "Servizio Individualizzato" della scheda). Dato particolare: di solito dice un bisogno di salute; il calcolo dei giri dovra' sapere che non si unisce ad altri |
| `servizi[].nota` | no | comune | Note |

**Il tipo `ncc`** (versione 3, K-012). Noleggio con conducente: servizi per **gruppi formati su iniziativa del cliente o
dell'azienda** (gite, turismo, eventi, matrimoni), anche se si ripetono. Il tipo dice la **natura del servizio, non la
licenza del mezzo**: un trasporto con tragitto e frequenza fissi per una categoria di persone (es. gli operai casa-lavoro)
e' un servizio regolare specializzato anche se si fa con un mezzo da noleggio, e non e' `ncc` (va `altro`, o il tipo giusto)
[Probabile: Reg. (CE) n. 1073/2009 art. 2, stesse definizioni del Reg. (CE) n. 12/98 art. 2]. La differenza conta per le
leggi sugli orari: per il Reg. 561/2006 un servizio NCC e' un servizio occasionale, mai escluso (norme del demo), mentre una
navetta di operai scritta `ncc` diventerebbe un servizio occasionale certo. Una gita scolastica e' NCC anche se porta
studenti: chi sale non cambia il tipo (categoria della corsa, sotto "Corsa"). Nelle versioni 1 e 2 il tipo non c'e': un
servizio `altro` resta `altro`, mai trasformato in `ncc` dal programma.

**Categoria della corsa** (ricavata, mai dichiarata; dato particolare). `linea`, `disabili` (handicap), `scolastico`, `ncc`,
`promiscuo` (fino al K-011 "ibrido") o `altro`:
- piu' servizi sulla stessa corsa: promiscuo, anche se uno e' NCC;
- un solo servizio NCC: NCC, qualunque siano i gruppi (studenti, disabili, verso una scuola o un centro);
- altrimenti dai gruppi che salgono e scendono (o da quelli del servizio, o dal tipo dichiarato): gruppi di tipi diversi
  o studenti verso un centro = promiscuo; un tipo solo = linea, disabili, scolastico o altro.
Una corsa senza servizi (un errore, K-CTR-034) prende i servizi dei suoi gruppi solo per riconoscere l'NCC: i gruppi di un
solo servizio NCC = NCC, di piu' servizi con un NCC = promiscuo.

Gruppo di passeggeri (`servizi[].domanda.gruppi[]`):

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `codice` | si' | comune | Codice del gruppo (unico in tutto il pacchetto) |
| `nome` | no | comune | Nome (es. "Medie, andata") |
| `tipo` | si' | particolare | `studenti`, `disabili`, `utenti_linea`, `adulti_autorizzati`, `altro` (con `tipo_descrizione`) |
| `tipo_descrizione` | con `altro` | particolare | Descrizione del tipo |
| `verso` | si' | comune | `andata` (verso la scuola o il centro) oppure `ritorno` |
| `scuola` | no | comune | Scuola o centro di arrivo (andata) o di partenza (ritorno): da qui il grado |
| `finestra` | no | comune | `dalle`, `alle`: finestra oraria di arrivo (andata) o di partenza (ritorno) |
| `conteggi` | si' | comune | `esatti`, `stimati` oppure `non_noti` (es. gli utenti di una linea): con `non_noti` le fermate non hanno numeri |
| `fermate[]` | si' | comune | Fermate di salita e di discesa: `luogo`, `salgono`, `scendono`. Un luogo una volta sola, con tutte le persone che salgono e scendono li' (K-022: due voci con lo stesso luogo danno l'avviso di pulizia K-CTR-175; i controlli le sommano) |
| `fermate[].carrozzine` | no | particolare | Persone che salgono a questa fermata e viaggiano **sedute sulla carrozzina** (servono pedana e posto carrozzina). Chi viaggia su un posto normale con la carrozzina piegata non conta qui, ma tra gli ausili piegati |
| `fermate[].ausili_piegati` | no | particolare | Ausili piegati da caricare a questa fermata per chi sale qui: carrozzine piegate, deambulatori e altri ausili dichiarati |
| `assistente_richiesto` | no | particolare | Il gruppo chiede l'assistente a bordo (obbligatorio se un passeggero del gruppo ne ha bisogno: errore K-CTR-047) |
| `passeggeri[]` | no | | Passeggeri uno per uno, solo nel livello `completo` (sotto) |

Passeggero (`passeggeri[]`):

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `codice` | si' | comune | Codice del passeggero (unico in tutto il pacchetto) |
| `nome` | no | personale | Nome e cognome |
| `casa` | no | personale | `indirizzo`, `comune`, `coordinate` |
| `stato.tipo` | si' | comune | `attivo`, `sospeso` (posto libero: non viaggia) oppure `sbloccato` dal committente |
| `stato.riferimento` | con `sbloccato` | comune | Riferimento dello sblocco (es. la mail del committente) |
| `salita`, `discesa` | no | comune | `luogo` e `assegnazione`: `proposta` dal programma oppure `bloccata` (scelta a mano: un calcolo futuro non la cambia finche' qualcuno non toglie il blocco) |
| `motivo` | no | personale | Motivo scritto a mano (es. perche' e' stato spostato di fermata) |
| `esigenze.carrozzina` | no | particolare | `sulla_carrozzina` (viaggia seduto sulla carrozzina: servono pedana e posto carrozzina) oppure `piegata` (viaggia su un posto normale; la carrozzina piegata e' un ausilio da caricare) |
| `esigenze.ausili_piegati` | no | particolare | Quanti altri ausili dichiarati viaggiano piegati (es. un deambulatore), oltre alla carrozzina piegata |
| `esigenze.assistente` | no | particolare | `true` = ha bisogno dell'assistente a bordo |
| `esigenze.altro` | no | particolare | Altre esigenze (testo) |

I conteggi del gruppo e i passeggeri uno per uno devono coincidere (errore K-CTR-031): le carrozzine di una
fermata sono i passeggeri che salgono li' con `carrozzina: sulla_carrozzina`; gli ausili piegati sono le
carrozzine `piegata` piu' gli `ausili_piegati` dei passeggeri che salgono li'. La domanda e le persone
caricate dalle corse possono differire (avviso K-CTR-042: le corse dello stesso calendario e le voci della domanda si sommano per
luogo, e si confrontano le somme; un luogo scritto due volte nella domanda ha l'avviso di pulizia K-CTR-175). Anche i conteggi e i
passeggeri uno per uno (K-CTR-031) si confrontano per luogo, con le voci sommate. Un passeggino non si dichiara e non si pianifica.

```json
{
  "codice": "G-AM-MEDIE",
  "nome": "Medie, andata",
  "tipo": "studenti",
  "verso": "andata",
  "scuola": "SC-MEDIE",
  "finestra": { "dalle": "07:30", "alle": "07:55" },
  "conteggi": "esatti",
  "fermate": [
    { "luogo": "F-PRADELLO", "salgono": 9 },
    { "luogo": "F-CASTELROVO", "salgono": 8 },
    { "luogo": "F-MONTEBRINO", "salgono": 7 },
    { "luogo": "L-MEDIE", "scendono": 24 }
  ]
}
```

### corse.json

La **corsa** e' il viaggio vero di un mezzo. Puo' soddisfare piu' servizi, anche di contratti diversi:
allora e' una corsa promiscua (es. medie del consorzio + superiori a supporto di una linea). Schema:
[docs/schema/corse.v1.schema.json](schema/corse.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `corse[].codice` | si' | comune | Codice della corsa |
| `corse[].nome` | no | comune | Nome |
| `corse[].codici_esterni[]` | no | comune | Es. sistema "Trasporti Provinciali": linea "B634", corsa "533"; turno "1234" |
| `corse[].servizi[]` | si' | comune | Servizi che la corsa soddisfa (piu' di uno = promiscua; nessuno: avviso K-CTR-040) |
| `corse[].calendario` | si' | comune | Calendario |
| `corse[].passaggi[]` | si' | comune | Sequenza dei passaggi (sotto) |
| `corse[].km_totali` | no | comune | `pieni`, `vuoti`: totali come li scrive il committente sulla sua scheda (un dato, non un calcolo) |
| `corse[].coincidenze[]` | no | comune | `luogo`, `servizio_esterno` (es. "treno FTM n. 3"), `orario`, `tipo`: `aspettare_arrivo` (la corsa parte dopo l'arrivo indicato) oppure `garantire_partenza` (la corsa arriva prima della partenza indicata) |
| `corse[].testo_esposto` | no | comune | Testo da esporre sul mezzo |
| `corse[].nota` | no | comune | Note |
| `passaggi[].luogo` | si' | comune | Luogo |
| `passaggi[].orario` | si' | comune | Arrivo nel luogo |
| `passaggi[].partenza` | no | comune | Partenza, se il mezzo aspetta |
| `passaggi[].transito` | no | comune | `true` = passa senza fermarsi (allora niente persone, assistente, trasbordi) |
| `passaggi[].persone[]` | no | comune | Persone di ogni `gruppo` che `salgono` e `scendono` (come "St. Car." e "St. Scar." sulle schede) |
| `passaggi[].assistente` | no | comune | `sale` oppure `scende`: movimento dell'assistente (persona del personale, non un passeggero) |
| `passaggi[].trasbordi[]` | no | comune | Meta' di un trasbordo: `codice` (uguale sulle due meta'), `azione` (`consegna` o `ricezione`), `gruppo`, `persone`, `passeggero` (facoltativo; con il passeggero, `persone` vale 1) |
| `passaggi[].km` | no | comune | `pieni`, `vuoti`: km dal passaggio precedente, come li scrive il committente; in una corsa fatta da una scheda (K-021) dal passaggio prima che ha dei km (schede_servizi.json) |
| `passaggi[].nota` | no | comune | Note |

**Trasbordo**: una consegna su una corsa e una ricezione su un'altra corsa, nello stesso punto di
trasbordo autorizzato, per lo stesso gruppo o passeggero. La corsa che riceve deve essere sul posto prima
di quella che consegna, con il margine del manifesto: l'attesa del passeggero non si pianifica. Il trasbordo
tra corse di aziende diverse e' ammesso. Controlli: K-CTR-023 ... K-CTR-027.

```json
{
  "codice": "C-RM-1",
  "nome": "Ritorno mezzogiorno superiori e medie",
  "servizi": ["S-SUP-RM", "S-SCU-RM"],
  "calendario": "CAL-SCUOLA-LV",
  "passaggi": [
    { "luogo": "L-SUP", "orario": "11:58", "persone": [{ "gruppo": "G-RM-SUP", "salgono": 5 }] },
    { "luogo": "L-MEDIE", "orario": "12:05", "persone": [{ "gruppo": "G-RM-MEDIE", "salgono": 11 }], "km": { "pieni": 0.6 } },
    { "luogo": "F-VALFONDA-PIAZZA", "orario": "12:07", "transito": true, "km": { "pieni": 0.5 } },
    { "luogo": "F-CASTELROVO", "orario": "12:19",
      "persone": [{ "gruppo": "G-RM-MEDIE", "scendono": 4 }, { "gruppo": "G-RM-SUP", "scendono": 2 }],
      "km": { "pieni": 7.6 } }
  ]
}
```

### mezzi.json

Schemi: [docs/schema/mezzi.v3.schema.json](schema/mezzi.v3.schema.json) (versione attuale, K-012: il tipo di servizio `ncc`
nel vincolo di destinazione; per passare alla 3 si cambia solo `"schema_versione"`),
[docs/schema/mezzi.v2.schema.json](schema/mezzi.v2.schema.json) (versione 2, ancora letta) e
[docs/schema/mezzi.v1.schema.json](schema/mezzi.v1.schema.json) (versione 1, ancora letta: e' la versione 2 senza
`uso`, `autorizzazioni_uso`, `vincolo_destinazione`, `scorta` e `prestiti`). I posti non cambiano con l'eta' dei
passeggeri.

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `mezzi[].codice` | si' | comune | Codice del mezzo |
| `mezzi[].azienda` | si' | comune | Azienda |
| `mezzi[].targa` | si' | comune | Targa |
| `mezzi[].codici_esterni[]` | no | comune | Codici in altri sistemi |
| `mezzi[].categoria` | si' | comune | `M1`, `M2`, `M3` |
| `mezzi[].posti` | si' | comune | Posti per i passeggeri, **conducente escluso** (sulla carta di circolazione il campo S.1 lo comprende) |
| `mezzi[].posti_in_piedi` | no | comune | Solo se previsti dal libretto (campo S.2) |
| `mezzi[].carrozzine` | no | comune | Carrozzine trasportabili al massimo |
| `mezzi[].posti_persi_per_carrozzina` | no | comune | Posti a sedere persi per ogni carrozzina caricata |
| `mezzi[].pedana`, `tempo_pedana_secondi` | no | comune | Pedana o sollevatore e il tempo per azionarla a ogni fermata |
| `mezzi[].ausili_bagagliaio` | no | comune | Quanti ausili piegati entrano nel bagagliaio o nel baule (0 o assente = niente bagagliaio) |
| `mezzi[].ausili_tra_i_sedili.posti_occupati` | no | comune | Presente = l'azienda ammette un ausilio piegato tra i sedili, legato e bloccato con cinghie o ancoraggi; ogni ausilio occupa questi posti (es. 2). Assente = non ammesso |
| `mezzi[].rimorchio` | no | comune | Rimorchio |
| `mezzi[].misure` | no | comune | `lunghezza_m`, `larghezza_m`, `altezza_m`, `massa_t` (massa complessiva a pieno carico: libretto, F.2), `sbalzo_posteriore_m` |
| `mezzi[].alimentazione` | no | comune | `tipo` (`gasolio`, `benzina`, `metano`, `gpl`, `ibrido`, `elettrico`, `idrogeno`, `altro` con `descrizione`); per gli elettrici `batteria_kwh`, `consumo_kwh_km`, `carica_minima_percento` |
| `mezzi[].costo_fisso_giornaliero` | no | comune | Assicurazione, bollo, ammortamento... per giorno (senza: avviso K-CTR-044) |
| `mezzi[].costo_al_km` | no | comune | Costo per km |
| `mezzi[].ipotetico` | no | comune | `true` = mezzo non ancora in flotta (scenari) |
| `mezzi[].uso` | no | comune | Versione 2. Uso scritto sulla carta di circolazione: codice dell'elenco `usi` delle norme dell'azienda (senza: avviso K-CTR-051 se le norme lo usano) |
| `mezzi[].autorizzazioni_uso[]` | no | comune | Versione 2. Autorizzazioni a un uso in piu' (la "distrazione"): `uso`, `ente`, `riferimento`, `dal`, `al`, `prescrizioni`. Per singolo mezzo e con le date; chi la rilascia e' un dato (cambia con il verso e il territorio) |
| `mezzi[].vincolo_destinazione` | no | comune | Versione 2. Il mezzo fa solo certi servizi: `ammessi` (`tipi_servizio` e/o `contratti`), `fino_al`, `fonte`, `nota` (es. comprato con contributi per le linee: niente noleggio) |
| `mezzi[].scorta` | no | comune | Versione 2. `true` = mezzo di scorta: se nessun turno lo usa non e' un avviso |
| `mezzi[].prestiti[]` | no | comune | Versione 2. Prestiti ad altre aziende (subaffidamento, consorzio, noleggio): `azienda`, `accordo`, `dal`, `al`. Senza prestito il mezzo non entra nei turni di un'altra azienda |
| `mezzi[].nota` | no | comune | Note |

**Uso del mezzo e distrazione.** La carta di circolazione dice l'uso del mezzo (in Italia Codice della strada
art. 82: uso proprio oppure uso di terzi, che comprende noleggio con conducente e servizio di linea). Un mezzo fa solo
i servizi per cui e' omologato; per un altro uso serve un'autorizzazione da tenere a bordo (art. 87, comma 4;
circolare del Ministero dei trasporti n. 27690 del 27/11/2013): e' la distrazione, per singolo mezzo e con le date.
Quali usi servono per ogni tipo di servizio lo dicono le norme del paese e il regolamento del territorio, mai il
programma.

**Carrozzine e ausili piegati.** Chi viaggia **seduto sulla carrozzina** ha bisogno della pedana e di un posto
carrozzina, e ogni carrozzina toglie i posti a sedere indicati. Chi viaggia su un posto normale con la
carrozzina **piegata** non ha bisogno della pedana: la carrozzina piegata e' un **ausilio piegato**, come un
deambulatore. Un ausilio piegato va prima nel bagagliaio (`ausili_bagagliaio`); se il bagagliaio non c'e' o
e' pieno, va tra i sedili, legato e bloccato, solo se il mezzo lo ammette (`ausili_tra_i_sedili`) e se i posti
che occupa sono liberi; altrimenti il passeggero con quell'ausilio non e' ammesso su quel mezzo.
"Tra i sedili" e' una **scelta facoltativa dell'azienda**, che ne risponde: senza il campo il programma non
la propone mai. Semplificazione: **si contano gli ausili, non il loro volume** (un deambulatore conta come una
carrozzina piegata).

### rimesse.json

Rimesse e ricoveri dove i mezzi passano la notte. Schema: [docs/schema/rimesse.v1.schema.json](schema/rimesse.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `rimesse[].codice` | si' | comune | Codice |
| `rimesse[].luogo` | si' | comune | Luogo (di tipo `rimessa` o `ricovero_esterno`, anche privato) |
| `rimesse[].azienda` | si' | comune | Azienda |
| `rimesse[].ricarica` | si' | comune | Ricarica per i mezzi elettrici |
| `rimesse[].posti_mezzi` | no | comune | Quanti mezzi ci stanno |
| `rimesse[].nota` | no | comune | Note |

### tempi_sosta.json

Tempi di sosta alle fermate, facoltativi finche' non confermati (senza: avviso K-CTR-036). Il tempo della
pedana resta sul mezzo. Schema: [docs/schema/tempi_sosta.v1.schema.json](schema/tempi_sosta.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `tempi.fissa_per_fermata_secondi` | no | comune | Parte fissa per ogni fermata |
| `tempi.per_passeggero[]` | no | comune | Per `tipo` (`studente`, `infanzia`, `disabile`): `salita_secondi` e `discesa_secondi` per passeggero |
| `tempi.scarico_a_scuola_secondi` | no | comune | Tempo di scarico a scuola |
| `tempi.nota` | no | comune | Note |

### persone.json

Le persone delle aziende: autisti, assistenti a bordo o tutti e due. Schemi: versione 2 (K-011)
[docs/schema/persone.v2.schema.json](schema/persone.v2.schema.json); versione 1, che si legge ancora,
[docs/schema/persone.v1.schema.json](schema/persone.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `persone[].codice` | si' | comune | Codice della persona: compare al posto del nome nelle uscite di base |
| `persone[].azienda` | si' | comune | Azienda della persona |
| `persone[].ruoli[]` | si' | personale | `autista`, `assistente` (o tutti e due) |
| `persone[].nome` | no | personale | Nome e cognome (non nel livello "solo numeri") |
| `persone[].casa` | no | personale | `indirizzo`, `comune`, `coordinate` (non nel livello "solo numeri"): servira' per i ricoveri vicini a casa e per le pause |
| `persone[].presa_servizio` | no | comune | Rimessa o luogo abituale di presa servizio (codice di un luogo) |
| `persone[].mezzo_abituale` | no | comune | Mezzo abituale (abbinamento autista-mezzo, turni con il "mezzo abituale") |
| `persone[].ipotetica` | no | comune | `true` = persona non ancora assunta (scenari) |
| `persone[].rapporto` | si' | personale | `tipo`: `titolare`, `collaboratore_familiare`, `socio`, `dipendente_tempo_pieno`, `dipendente_part_time`, `a_chiamata`, `tempo_determinato`, `stagionale`, `autonomo`, `volontario` (es. accompagnatori autorizzati dal committente), `altro` con `descrizione` |
| `persone[].contratto_collettivo` | no | personale | `codice` (es. il codice CNEL) e `nome` |
| `persone[].ore[]` | no | personale | Ore `previste` e `massime` per `giorno`, `settimana`, `mese` (ore con decimali), con `dal` e `al` facoltativi |
| `persone[].disponibilita[]` | no | personale | Giorni e fasce di disponibilita' (rigida): `giorni`, `dalle`, `alle`, con `dal` e `al` facoltativi |
| `persone[].costo_orario[]` | no | personale | `valore` nella valuta del pacchetto, con `dal` e `al` facoltativi |
| `persone[].abilitazioni[]` | no | personale | `tipo` (codice delle norme dell'azienda), `scadenza`, `riferimento` |
| `persone[].autorizzazioni[]` | no | personale | Autorizzazioni del committente: `committente`, `riferimento`, `scadenza` (es. il cartellino per i servizi speciali) |
| `persone[].competenze[]` | no | personale | Competenze (codici dell'elenco dell'azienda della persona) |
| `persone[].preferenze[]` | no | personale | Preferenze (dati morbidi, sotto), con `dal` e `al` facoltativi |
| `persone[].prestiti[]` | no | comune | Prestiti ad altre aziende: `azienda`, `accordo`, `dal`, `al` |
| `persone[].scelte_orari[]` | no | personale | Versione 2: scelte sugli orari della persona, come quelle dell'azienda: vincono su quelle dello stesso tipo e periodo |
| `persone[].rientro` | no | personale | Versione 2: chiave del rientro della persona; ogni campo scritto vince su quello dell'azienda |
| `persone[].giornate_a_chiamata` | no | personale | Versione 2: `giornate` di lavoro con lo stesso datore prima del periodo del pacchetto, `contate_dal` un giorno (rapporto a chiamata) |
| `persone[].nota` | no | personale | Note (non nel livello "solo numeri"; mai cause di assenza o dati sulla salute) |

**Disponibilita' e preferenze.** La disponibilita' e' rigida: se per un giorno vale almeno una riga (per le date),
la persona e' disponibile solo dentro le fasce di quel giorno della settimana; un turno fuori e' un fatto che la
rende non disponibile. Senza righe per quel giorno, nessun limite. Le preferenze sono morbide: un turno che non le
rispetta e' un avviso, mai un errore. Tipi: `giorni_liberi` (`giorni`), `fascia_oraria` (`dalle`, `alle`),
`evita_turni` (`turni`), `pausa_massima` (`minuti`: nessuna pausa piu' lunga dentro un turno, es. "niente turni
spezzati" con la soglia scelta dall'utente), `altro` (`descrizione`: mostrata, non controllata).

**Ore e contratto collettivo** (K-011): le ore `massime` sono limiti rigidi, le `previste` si mostrano con la
differenza; che cosa conta come "ora" lo dice il regime che vale quel giorno (sopra, "Orari di lavoro"). Il contratto
collettivo si collega ai regimi delle norme con il suo `codice`. Il costo orario resta solo un dato (servira' al calcolo).

Una persona nel livello "completo" (nel livello "solo numeri" mancano `nome`, `casa` e `nota`):

```json
{
  "codice": "P-C",
  "azienda": "ALFA",
  "ruoli": ["autista"],
  "nome": "Verdi Carlo",
  "presa_servizio": "L-RIMESSA-ALFA",
  "rapporto": { "tipo": "titolare" },
  "abilitazioni": [{ "tipo": "B" }, { "tipo": "D", "scadenza": "2030-01-15" }, { "tipo": "CQC-P", "scadenza": "2027-06-30" }],
  "autorizzazioni": [{ "committente": "CVA", "riferimento": "Cartellino n. 9 (inventato)", "scadenza": "2027-08-31" }],
  "competenze": ["PEDANA", "LINEA-B610", "ELETTRICO"],
  "prestiti": [{ "azienda": "BETA", "accordo": "Accordo consortile n. 2/2026 (inventato)", "dal": "2026-09-01", "al": "2027-08-31" }]
}
```

### assenze.json

Assenze programmate delle persone. **Solo il tipo, mai la causa**: il formato non ha un campo per scriverla. Schema:
[docs/schema/assenze.v1.schema.json](schema/assenze.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `assenze[].persona` | si' | comune | Codice della persona |
| `assenze[].tipo` | si' | personale | Tipo dall'elenco dell'azienda della persona (es. ferie, permesso, formazione) |
| `assenze[].dal`, `al` | si' | personale | Primo e ultimo giorno |
| `assenze[].dalle`, `alle` | no | personale | Solo una parte di ogni giorno del periodo (vanno scritti insieme) |

```json
{ "persona": "P-A", "tipo": "FERIE", "dal": "2026-10-22", "al": "2026-10-23" }
```

Che una persona abbia un'assenza e' gia' un dato personale: nello schema il file intero e ogni assenza sono marcati
personali, e ogni assenza indica la persona a cui appartiene (`x-kzero-titolare`). Per questo, di base, la posizione di
un problema su un'assenza e' la persona in `persone.json`, non `assenze.json` (docs/controlli.md).

### fermi.json

Fermi programmati dei mezzi. Schema: [docs/schema/fermi.v1.schema.json](schema/fermi.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `fermi[].mezzo` | si' | comune | Codice del mezzo |
| `fermi[].tipo` | si' | comune | Tipo dall'elenco dell'azienda del mezzo (es. revisione, manutenzione) |
| `fermi[].dal`, `al` | si' | comune | Primo e ultimo giorno |
| `fermi[].dalle`, `alle` | no | comune | Solo una parte di ogni giorno del periodo (vanno scritti insieme) |
| `fermi[].nota` | no | comune | Note |

```json
{ "mezzo": "ALFA-01", "tipo": "REVISIONE", "dal": "2026-10-19", "al": "2026-10-20", "nota": "Revisione annuale in officina." }
```

### turni.json

Il **turno del giorno** e' l'unita' di base del lavoro di una persona in un giorno: un elenco ordinato di corse
(intere o a pezzi) e di attivita' senza passeggeri, con il mezzo, il luogo di inizio e di fine e il calendario dei
giorni in cui vale. Il turno non dice chi lo fa: lo dicono le rotazioni, i servizi fissi e le assegnazioni del
singolo giorno (sotto). La **giornata della persona** (i turni che fa in un giorno) e la **giornata del mezzo** (i
turni che lo usano) sono due viste degli stessi turni: non si scrivono due volte. Schema:
[docs/schema/turni.v3.schema.json](schema/turni.v3.schema.json) (dal K-049); la [docs/schema/turni.v1.schema.json](schema/turni.v1.schema.json), senza storia, e la
[docs/schema/turni.v2.schema.json](schema/turni.v2.schema.json), senza le condizioni `vale_con` e `non_vale_con`, si leggono ancora, e un comando scrive sempre la 3.

**Il turno e le sue versioni** (versione 2, K-047). Il codice, il nome, l'azienda e il ruolo sono del **turno**, per tutta la sua vita: rotazioni, servizi fissi, assegnazioni ed
`evita_turni` puntano al codice e non cambiano. Quello che il turno e' in certi giorni (mezzo, luoghi, corse, attivita', competenze) sta in una **versione**:

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `turni[].codice` | si' | comune | Codice del turno: mai riusato, nemmeno quello di un turno tolto |
| `turni[].nome` | no | comune | Nome dato dall'azienda (es. "Primo", "Festivo 3"): solo un nome |
| `turni[].azienda` | si' | comune | Azienda del turno. Non si cambia: si chiude il turno e se ne fa uno nuovo |
| `turni[].ruolo` | si' | comune | `autista`, `assistente` (a bordo) o `secondo_autista` (viaggi lunghi, affiancamento di un autista nuovo). Non si cambia |
| `turni[].chiusura` | no | comune | `dal`: il primo giorno **senza** il turno. Le versioni restano come sono: togliere la chiusura rimette tutto com'era |
| `turni[].scritta`, `correzioni[]` | no | comune | Quando, con quale riferimento e da chi, come nelle linee. Senza `scritta`: scritto a mano nel file |
| `...versioni[].correzioni[].ore_di_prima[]` | no | comune | (Versione 3, K-049) Quando la correzione di una corsa di linea ha spostato l'inizio o la fine del turno: `corsa`, le ore del turno `adesso` e `prima` (`dalle`, `alle`), e `ha_girato` (falso: con quelle di prima il turno non ha mai girato). Una voce per ogni coppia di ore diversa. Lo scrive il programma: da qui il foglio dice "TURNO CAMBIATO dal ..." |
| `turni[].versioni[]` | si' | comune | Almeno una. In piu' dei campi della tabella sotto: |
| `versioni[].numero` | si' | comune | Mai riusato nel turno. Riconosce la versione anche nella cassaforte: le competenze si legano al numero, mai alla posizione |
| `versioni[].nata_da` | no | comune | La versione da cui ha preso i giorni: togliendo questa, tornano a lei. Manca se non li ha presi a nessuna |
| `versioni[].quando[]` | no | comune | I periodi in cui vale, uno dopo l'altro: `dal`, `al`, `giorni` (della settimana), tutti facoltativi. Senza `quando`: sempre |
| `tolti[]` | no | comune | Quello che i comandi hanno tolto: `elemento` (il turno), `versioni` (senza: tutto il turno), data, riferimento, utente |
| `codici_visti[]` | no | comune | I codici di tutti i turni che un comando ha trovato, anche di quelli poi tolti a mano dal file: non si danno piu' |

Il turno c'e' in un giorno se il giorno e' in un periodo della versione, il suo calendario vale e il turno non e' chiuso. **Un giorno e' di una versione sola**; un giorno senza versione il
turno non c'e' (non e' scoperto). Due versioni possono avere le stesse date: "il martedi' un altro mezzo, dal 1 febbraio" sono due versioni, e la 1 tiene gli altri giorni:

```json
"versioni": [
  { "numero": 1, "quando": [ { "al": "2027-01-31" },
                             { "dal": "2027-02-01", "giorni": ["lunedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"] } ], "...": "..." },
  { "numero": 2, "nata_da": 1, "quando": [ { "dal": "2027-02-01", "giorni": ["martedi"] } ], "...": "..." }
]
```

Chi legge un turno usa la versione di quel giorno (piano, ore, giornata, controlli di un giorno, quello che i comandi delle linee dicono dei turni). Guardano **tutte** le versioni i controlli
senza date (ognuna da sola), i testi liberi, e ogni "questa corsa la usa un turno?": una corsa usata solo in una versione vecchia non si toglie, perche' serve ai giorni gia' fatti.

Nella versione 1 questi campi stanno in `turni[]`, dalla 2 in `turni[].versioni[]`:

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `turni[].calendario` | si' | comune | Giorni in cui vale il turno (calendari.json) |
| `turni[].mezzo` | si' | comune | `modo`: `preciso` (con il `codice` del mezzo), `abituale` (il mezzo abituale di chi fa il turno), `da_assegnare`, `nessuno` (riserva, officina, ufficio; turni da assistente e da secondo autista) |
| `turni[].inizio`, `fine` | si' | comune | Luogo di inizio e di fine (rimessa, ricovero esterno o punto di sosta) |
| `turni[].elementi[]` | si' | comune | Corse e attivita' in ordine di orario (sotto) |
| `turni[].competenze_richieste[]` | no | particolare | Competenze richieste a chi fa il turno (elenco dell'azienda): possono far capire chi viaggia |
| `turni[].nota` | no | comune | Note |

Un **elemento** e' una corsa oppure un'attivita':

| Campo | Obbl. | Significato |
|---|---|---|
| `corsa` | si' (corsa) | Codice della corsa |
| `da`, `a` | no | Solo un pezzo della corsa (cambio dell'autista lungo la corsa): `luogo` di un passaggio e, se la corsa ci passa piu' volte, `orario`. Senza `da`: dall'inizio della corsa; senza `a`: fino alla fine |
| `assistente` | no | Per le corse con l'assistente a bordo, chi lo fornisce: `azienda` (una persona con il suo turno da assistente) o `committente` (senza nome). Assente = come dice il contratto |
| `attivita` | si' (attivita') | Tipo di attivita' dall'elenco dell'azienda del turno (es. presa servizio, pulizia, rifornimento, ricarica, attesa, pausa, trasferimento a vuoto, riserva, reperibilita') |
| `luogo`, `verso` | si' / no | Luogo dell'attivita'; `verso` = luogo di arrivo per le attivita' che spostano il mezzo o la persona |
| `dalle`, `alle` | si' | Orari dell'attivita' (anche oltre le 24:00) |
| `km_vuoti` | no | Km a vuoto dell'attivita', come li scrive chi pianifica (un dato, non un calcolo) |
| `calendario` | no | Giorni in cui c'e' l'attivita' (dentro quelli del turno); assente = tutti i giorni del turno |
| `giorni` | no | Versione 2: i giorni della settimana in cui c'e' l'attivita', oltre al calendario (senza creare un calendario nuovo) |
| `serve_a` | no | Versione 2: le corse a cui serve l'attivita', tutte nella stessa versione del turno. L'attivita' c'e' solo nei giorni in cui gira **almeno una** di loro, oltre al suo calendario e ai suoi giorni |
| `vale_con` | no | Versione 3 (K-049): corse di linea. L'attivita' c'e' solo nei giorni di **tutte** queste corse (sotto, "Di quale corsa e' il giorno") |
| `non_vale_con` | no | Versione 3 (K-049): corse di linea. L'attivita' non c'e' nei giorni di **nessuna** di queste corse |
| `nota` | no | Note |

**Di quale corsa e' il giorno** (K-049). Una corsa di linea ha piu' corse in `corse.json`: le versioni e le deviazioni. Ogni giorno e' di una sola. Le condizioni `vale_con` e `non_vale_con` servono a
un'attivita' che solo in certi giorni ha un altro orario: con l'orario nuovo dal 1 marzo la presa e' alle 05:38 "vale con" la corsa nuova, e quella di sempre alle 05:40 "non vale con" lei. Le date le
tiene solo la linea: accorciata, riaperta o tolta la deviazione, il turno torna giusto da solo. La regola (src/nucleo/giorni_corse.hpp), nell'ordine:
1. il giorno e' della corsa che quel giorno **gira nel file**, anche se un calendario e' scritto a mano (K-CTR-251): corsa, `serve_a` e condizioni dicono sempre la stessa cosa;
2. se non ne gira nessuna, e' di quella che **girerebbe** per il registro senza guardare le interruzioni: annullata la corsa un giorno della deviazione, la presa resta quella della deviazione;
3. un giorno in cui la corsa non e' prevista (un sabato, una festa) non e' di nessuna: il turno che quel giorno fa altro lavora con l'orario di sempre.

Una condizione che non prende nessun giorno non e' un errore. Una condizione su una corsa che non e' di una linea, o di una corsa di linea che in quella versione del turno non c'e' per niente, si':
K-CTR-261. Il turno puo' invece nominare una corsa che non fa, se fa un'altra versione o deviazione della stessa corsa di linea.

**Inizio e fine del turno** non si scrivono: si ricavano dalla prima e dall'ultima corsa o attivita' di ogni giorno
(in un giorno valgono solo le corse e le attivita' il cui calendario vale quel giorno). Un turno che finisce dopo
la mezzanotte resta del giorno in cui comincia ("24:12"). **Turno spezzato**: due parti con una pausa in mezzo
(l'attivita' "pausa" e' facoltativa). **Turno notturno**: orari oltre le 24:00. **Cambio di mezzo** a meta'
giornata: due turni (uno per mezzo), fatti dalla stessa persona. **Cambio dell'autista a meta' corsa**: la corsa
compare in due turni, ognuno con il suo pezzo; il luogo del cambio e' il **punto di cambio**. Se l'attivita' del
turno impegna il mezzo lo dice l'elenco dell'azienda (`usa_il_mezzo` in aziende.json): una pausa o una riserva non lo
impegnano.

**Turni da assistente e da secondo autista** elencano le corse in cui la persona e' a bordo; il mezzo e' quello del
turno dell'autista che fa quelle corse.

Il secondo turno del demo: va a piedi al punto di cambio, prende l'autobus a meta' della corsa C-LIN-549 e finisce in
rimessa (alcune attivita' tolte per brevita'):

```json
{
  "codice": "T-SECONDO",
  "nome": "Secondo",
  "azienda": "ALFA",
  "ruolo": "autista",
  "calendario": "CAL-LV-FER",
  "mezzo": { "modo": "preciso", "codice": "ALFA-05" },
  "inizio": "L-RIMESSA-ALFA",
  "fine": "L-RIMESSA-ALFA",
  "elementi": [
    { "attivita": "A-PIEDI", "luogo": "L-RIMESSA-ALFA", "verso": "F-VALFONDA-PIAZZA", "dalle": "16:50", "alle": "17:00" },
    { "corsa": "C-LIN-549", "da": { "luogo": "F-VALFONDA-PIAZZA" } },
    { "attivita": "VUOTO", "luogo": "F-STAZIONE", "verso": "L-RIMESSA-ALFA", "dalle": "17:13", "alle": "17:21", "km_vuoti": 1.0 },
    { "corsa": "C-LIN-553" },
    { "attivita": "FINE", "luogo": "L-RIMESSA-ALFA", "dalle": "20:22", "alle": "20:30" }
  ]
}
```

**I comandi dei turni** (K-047). Scrivono solo in un pacchetto chiuso, con i permessi dei dati personali e particolari, come quelli delle linee: `--riferimento`, `--data` (oggi: il programma non
usa l'orologio), `--utente`, i valori sull'ingresso standard dopo la password (una riga per valore, al massimo 200; scritti male K-ERR-050) e l'anteprima senza `--scrivi`. Il **quando** sta nei
parametri, il **cosa** sull'ingresso. Valgono per tutti i turni, anche quelli scritti a mano: un file della versione 1 passa alla 2 da solo.

| Comando | Cosa fa |
|---|---|
| `nuovo-turno` | un turno nuovo, da capo o dalla copia di un altro. Il codice lo sceglie chi scrive |
| `cambia-turno` | da `--dal`, fino a `--al`, solo in `--giorni`: una versione nuova, dal contenuto di quella che vale quei giorni. I giorni prima non cambiano mai |
| `correggi-turno` | con `--versione`: era scritta male (contenuto, `dal`, `al`, `giorni`); senza: il nome del turno |
| `fine-turno` | da quel giorno il turno non c'e' piu'; `--togli` lo rimette com'era |
| `togli-turno` | un turno scritto per errore, o una sua versione |
| `turni` | l'elenco: legge soltanto, anche un pacchetto in chiaro |

Le righe:

```
nome: Primo                      (nuovo-turno, e correggi-turno senza --versione)
calendario: CAL-LV-FER
mezzo: ALFA-05                   (oppure: abituale, da assegnare, nessuno)
inizio: L-RIMESSA-ALFA
fine: L-RIMESSA-ALFA
competenze: PEDANA, ELETTRICO    (o: nessuna)
nota: ...                        (o: nessuna)
corsa: C-LIN-549 / da F-PRADELLO / a F-VALFONDA-PIAZZA 17:04 / assistente azienda
attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1 / calendario CAL-SCUOLA-LV / giorni martedi / serve a C-LIN-533 / vale con C-CL-000001-V2 / non vale con C-CL-000001-D1 / nota ...
```

Le righe `corsa` e `attivita` mettono gli elementi da capo. Per cambiarne solo alcuni (mai insieme alle prime): `aggiungi corsa: ...`, `aggiungi attivita: ...`, `togli: VUOTO 07:35`, `sostituisci
VUOTO 07:35: attivita: ...`, `orario: VUOTO 07:35 / 07:40-07:50`. Tutte le righe parlano del turno **com'era**. Un'attivita' si indica con il tipo e l'ora d'inizio, una corsa con il codice; se
non basta, con quello che la distingue (`luogo`, `verso`, `calendario` o `senza calendario`, `giorni` o `senza giorni`, `vale con` o `senza vale con`, `non vale con`, `fine`, `numero`): il messaggio da' le scelte gia' pronte, e `kzero turni`
dice per ogni elemento come si indica. L'**ordine** lo mette il programma: ora d'inizio, poi di fine. Una corsa a cui serve un'attivita' non si toglie se la stessa scrittura non toglie o cambia
anche l'attivita': il messaggio da' le due righe intere, da copiare. Lo stesso per le attivita' che valgono, o non valgono, solo nei giorni di quella corsa (K-049): il messaggio da' tutte le righe.

**Di chi sono i giorni.**
1. `cambia-turno` prende giorni solo dalla versione da cui parte, che diventa la sua `nata_da`. Se nel periodo ne valgono piu' d'una si ferma, con il comando pronto per ognuna. Se `--al` va oltre la
   fine di quella versione si rifiuta, e dice come fare.
2. Un cambio, o una correzione delle date, che lascerebbe un'altra versione senza giorni si rifiuta.
3. In un periodo senza turno (l'estate) `cambia-turno` copia l'ultima versione di prima, senza `nata_da`: togliendola, quei giorni tornano senza turno.
4. Togliendo una versione, i suoi giorni tornano alla sua `nata_da`, e le versioni nate da lei passano a quella. Se non c'e', i giorni restano senza turno: l'uscita li conta.
5. Correggendo le date, i giorni lasciati tornano allo stesso modo; quelli in piu' si prendono solo dalla `nata_da`, o dai giorni senza turno.
6. I giorni **dopo la fine del turno** (`chiusura`) non si vedono, ma restano di chi li ha, e nessun comando li da' a due versioni: annullare la fine si puo' sempre. Un cambio in un periodo senza
   turno appena prima della fine (es. le vacanze di Natale) prende i giorni fino alla fine; se prima della fine non ne resta nessuno si rifiuta.
7. Un comando che darebbe **un giorno a due versioni** (es. un calendario con i sabati, quando i sabati sono gia' di un'altra) si rifiuta, dice di chi sono quei giorni e come fare: i giorni della
   settimana da scrivere, o la versione da togliere prima.

Una versione che in nessuno dei suoi giorni ha una corsa o un'attivita' si scrive, ma quei giorni il turno non c'e': l'uscita lo dice, con il calendario da controllare.

**Gli errori.** Un errore **dentro** il turno, e un'assegnazione del singolo giorno in un giorno che resterebbe senza turno, si rifiutano sempre (K-ERR-079). Un errore **tra** i turni (la stessa
corsa, persona o mezzo in due posti, un pezzo di corsa che manca) o un altro errore nuovo nei dati si rifiuta di base (K-ERR-078), con la strada:

| Caso | Senza errori | Se no |
|---|---|---|
| una corsa da un turno a un altro | prima toglierla dal primo, poi metterla nel secondo | - |
| scambiare due mezzi | in tre comandi: uno dei due passa a `da assegnare`, poi l'altro, poi il primo | con `--accetta-errori`, in due |
| il mezzo di uno dei due turni viene da un'assegnazione del singolo giorno | si cambia l'assegnazione (`assegnazioni.json`): cambiare il turno non basta. Il messaggio dice le date | - |
| spostare il punto di cambio di una corsa divisa | non c'e' un ordine | `--accetta-errori`, poi l'altro turno |

Con `--accetta-errori` l'uscita mette in evidenza gli errori rimasti aperti, come si chiudono e quale altro turno scrivere: fino ad allora `kzero giornata` resta ferma. Un errore che c'era gia' non
ferma. Gli errori sugli orari di lavoro si dicono, non fermano.

**L'uscita** ([docs/schema/turno.v2.schema.json](schema/turno.v2.schema.json); la [1](schema/turno.v1.schema.json) non si produce piu') dice le versioni che cambiano, le giornate vere che cambiano e quelle gia' passate, per ogni gruppo di giornate uguali
inizio, fine, durata, km e mezzo prima e dopo, i giorni che restano senza turno, le corse che restano senza turno e i problemi nuovi. Le giornate si contano nel periodo del pacchetto. I km non
scritti non sono mai 0: si conta quanti elementi non li hanno. L'elenco ha la sua uscita ([docs/schema/elenco_turni.v3.schema.json](schema/elenco_turni.v3.schema.json); la [1](schema/elenco_turni.v1.schema.json) e la
[2](schema/elenco_turni.v2.schema.json) non si producono piu').

**La corsa annullata nel turno** (K-048). Una corsa di linea che un giorno girerebbe ma ha un'interruzione (linee.json) resta nei turni di quel giorno e **si vede sempre**: in ogni turno che la contiene, anche solo un
pezzo, e per ogni ruolo. Il turno quel giorno c'e', anche se era la sua sola corsa. Nel turno non si scrive niente: e' un calcolo del giorno.
- *Quale corsa.* Di una corsa di linea si vede una volta sola l'elemento che quel giorno girerebbe (la deviazione, se prende il giorno; se no la versione). Se un calendario scritto a mano fa girare lo stesso
  anche una sola versione o deviazione, la corsa **si fa**: nel dubbio si parte.
- *Le attivita' con `serve_a`.* Se gira almeno una delle sue corse resta com'e'; se non ne gira nessuna e almeno una e' annullata, e' annullata anche lei; se nessuna girerebbe, non c'e'. Un'attivita' senza `serve_a`
  resta: `kzero interrompi-corse` dice i viaggi a vuoto e le attese attaccati alla corsa annullata, con la riga pronta per legarli.
- *Con la conferma scritta*: "NON SI FA", il motivo e chi l'ha confermata. *Senza* (nel registro, o fermata a mano nel calendario): "SENZA CONFERMA ... Presentarsi comunque", con il comando per scriverla, e valgono
  sempre `resta`, `solito` e `viene`. Un giorno tolto dal calendario **di base** e' un giorno in cui la corsa non e' prevista: non e' annullata.
- *Le tre scelte* dell'azienda del turno (aziende.json) o della singola interruzione, separate:

| Scelta | Valore | Cosa succede |
|---|---|---|
| `come_si_vede` | `resta` | la corsa e' al suo posto nell'elenco, con scritto NON SI FA |
| | `tolta` | non e' nell'elenco, ma in testa al turno c'e' la riga "NON SI FA: corsa delle 06:03 ..." |
| `orario_autista` | `solito` | chi fa il turno comincia e finisce come sempre |
| | `dopo` | con le corse annullate all'inizio del turno, le attivita' vere che le precedono (la presa del mezzo) si spostano in blocco, con la loro durata, attaccate alla prima cosa che si fa davvero; alla fine, al contrario; in mezzo non cambia niente. Una pausa tra le corse annullate e il resto si salta |
| `senza_corse` | `viene` | se quel giorno nel turno non resta nessuna corsa vera, chi lo fa viene lo stesso, all'ora solita, a disposizione |
| | `non_viene` | il turno c'e', con in testa "NESSUNA CORSA: non serve presentarsi" e le righe NON SI FA; ore e km zero, persona e mezzo liberi; le altre attivita' (presa, pulizia) quel giorno non si fanno, e si elencano |

- *Quando `dopo` non vale* (e l'uscita dice perche'): il luogo non torna (dove finisce il blocco, o comincia il turno, non e' dove comincia quello che resta: si scrive il viaggio a vuoto che manca, e
  `kzero interrompi-corse` da' il comando con le ore e i km da riempire); tra quello che si sposterebbe c'e' una riserva o una reperibilita' (disponibilita' o reperibilita' senza mezzo, anche con il tempo non
  scritto): ha il suo orario, e il turno comincia o finisce comunque con lei (l'altro capo segue la sua regola); alla nuova ora la persona o il mezzo sono in un altro turno, assenti, non disponibili o in fermo, o chi legge non puo' aprire i dati personali (non si sa delle assenze); nel turno non resta nessuna corsa vera. Allora
  vale l'ora solita. Lo stesso `non_viene` se nel turno resta una riserva o una reperibilita' (senza mezzo, tempo `disponibilita` o `reperibilita`, o non scritto), o se due interruzioni dicono cose diverse.
- *I conti*: i km delle cose annullate sono **zero**, detto "annullata", diverso da "non noti"; il loro tempo, con l'ora solita, e' disponibilita' e mai guida, per tutti i ruoli (una pausa, una disponibilita' e una
  reperibilita' restano quello che sono). Dove si accavalla con una cosa vera, il minuto e' della cosa vera. Se e' tempo pagato non lo dice il programma. Una corsa annullata non fa valere nessuna legge sugli orari.
- *Una cosa annullata non ne blocca una vera*: K-CTR-259 (docs/controlli.md, "Le corse annullate").

**Cosa ristampare e chi avvisare** (K-048). Un foglio stampato e' fermo a quando e' stato stampato. Ogni comando che cambia i turni di un giorno (linee, interruzioni, date aggiunte, turni, preavvisi) dice in fondo
"DA RISTAMPARE", con i turni e i giorni da `--data` in poi in cui il turno e' diverso, e "DA AVVISARE (K-Zero non lo fa)", con chi fa quei turni: il nome solo con `--includi-dati-personali`, se no "chi fa il turno T-...".
Un turno e' diverso se cambia qualcosa che `kzero giornata` ne mostra, tranne chi lo fa, il calendario e quante giornate ha. Quando una corsa annullata torna lo dicono le prime righe, con l'ora e con quello che dice il
foglio di prima ("l'autista ha un foglio che dice di cominciare alle 07:00"). Il testo taglia un elenco lungo e dice quanti ne mancano; il JSON (`torna`, `da_ristampare`, `da_avvisare`) ha tutto.

**Quando la corsa torna** (K-048): `kzero togli-interruzione`, `chiudi-interruzione --al`, `correggi-interruzione`. Una regola sola (src/api/ritorni.hpp):
- ogni corsa e ogni giorno **libero** torna subito;
- un giorno in cui rimetterla farebbe nascere un errore nei dati (chi la fa, o il suo mezzo, sono occupati; il turno quel giorno e' cambiato) resta annullato, scritto nel registro con `da_riorganizzare`: come
  l'interruzione di prima (motivo, decisione, conferma), piu' d'una se in mezzo la corsa torna. Le prime righe del comando sono "ATTENZIONE: la corsa ... SI DEVE FARE e nessuno la fa", una per corsa, con tutti i
  suoi giorni e chi la tiene ferma (e l'ora e il codice, se in quei giorni cambiano). Il comando riesce (uscita 0);
- poi **"COME FARE, in ordine"**: una lista di passi sola per tutto il comando, dove ogni azione c'e' una volta, con i comandi pronti. Prima si libera il posto; "oppure" si da' la corsa a un altro turno; per ultimi i
  comandi che la rimettono, uno per interruzione rimasta. Dove dare via la corsa non si puo' (il turno resterebbe vuoto) o non basta (senza di lei il turno tiene il mezzo o la persona dalla prima all'ultima cosa, e
  si accavalla ancora), al suo posto c'e' un altro mezzo o un'altra persona per quel turno. Fatti i passi come sono scritti, la corsa gira in tutti i giorni. In JSON: `si_deve_fare_e_nessuno_la_fa` e `passi`;
- un giorno **gia' passato** (prima di `--data`) che non puo' tornare resta annullato com'era (motivo, conferma, scelte), senza allarme: quel giorno la corsa era davvero annullata. L'uscita lo dice, con chi teneva
  il posto (`restano_annullate`). Un allarme gia' scritto invece resta anche quando il suo giorno passa. I giorni passati e liberi tornano, come se la corsa si fosse fatta: l'anteprima di
  `kzero togli-interruzione` da' il comando per lasciarli annullati;
- finche' c'e' l'allarme: K-CTR-260, "DA RIORGANIZZARE" al posto di NON SI FA, in testa a `kzero giornata` qualunque sia il filtro, in `kzero turni` e in `kzero linee`; valgono `resta`, `solito` e `viene`. **Non torna mai da
  sola**: un comando dei turni che libera il posto lo dice, con il comando per rimetterla. Se il committente la annulla di nuovo, `correggi-interruzione` con una conferma nuova toglie l'allarme;
- se due corse che tornano si tolgono il posto tra loro, torna la prima per giorno, ora e codice. Gli errori sugli orari di lavoro non trattengono niente. Fuori dal periodo del pacchetto i giorni tornano;
- **libera non vuol dire coperta**: se la corsa torna ma il turno e' scoperto, senza mezzo, o nessun turno la fa, le prime righe lo dicono allo stesso modo, con il perche'. Il motivo di un turno che non si puo' fare
  segue la regola di `kzero giornata` (K-014, docs/sicurezza.md): senza `--includi-dati-particolari` si vede il fatto, non il perche'.

**Il segno sul turno** (K-049, src/nucleo/segni_corse.hpp, src/api/segni_testi.hpp). Quando una corsa di linea e' deviata, o ha un orario o un percorso nuovo, `kzero giornata` e `kzero turni --data` lo
scrivono in cima al turno e accanto alla corsa (in JSON `cambi` e `cambio`, solo quando c'e' qualcosa da dire), per ogni ruolo:

| Riga | Quando |
|---|---|
| `TURNO CAMBIATO: comincia alle 05:38, di solito alle 05:40` | Con una deviazione o una versione nuova: il turno comincia o finisce a un'altra ora rispetto a quella che avrebbe quel giorno con la corsa di prima. Se nel turno la corsa di prima non c'e' la riga non si scrive |
| `TURNO CAMBIATO dal 2027-01-20: comincia alle 05:38, prima alle 05:40` | Con una correzione (`kzero correggi-corsa-linea`) che ha spostato le attivita' del turno: negli stessi giorni di ORARIO NUOVO, finche' le ore del turno sono ancora quelle. Se il turno comincia (o finisce) con la corsa stessa basta ORARIO NUOVO. Se l'ora di prima non si sa (non ha mai girato, o in giorni diversi era diversa) c'e' solo quella nuova |
| `DEVIATA fino al 2027-02-19 (Lavori): non passa da ...; passa da ...` | In tutti i giorni della deviazione, mai dopo, su ogni pezzo. Aperta: `DEVIATA, fine non ancora decisa` |
| `ORARIO NUOVO dal 2027-03-01: 05:59, prima 06:03`, `PERCORSO NUOVO dal ...: non passa da ...; passa da ...` | Una versione nuova, o una versione corretta, per i giorni scritti dall'azienda (`giorni_segno_cambio`, di base 14, 0 = mai), solo sul pezzo che cambia |

- I giorni sono di calendario, contati dal primo giorno, dalla data scritta in poi, in cui la corsa gira davvero con quel contenuto: se era annullata o deviata si conta da dopo, e un cambio scritto tardi si segna
  da quando e' scritto.
- "Prima" e' quello che la corsa faceva l'ultimo giorno in cui ha girato. Per una correzione sta nel registro (linee.json, `fermate_di_prima`): corretta due volte a giorni di distanza, si dice due volte. Con
  un orario che non ha mai girato, o se per chi guida non cambia niente (km, note, codici, coincidenze, giorni), nessun segno.
- Le ore del turno prima di una correzione stanno nella sua traccia (turni.json, `ore_di_prima`): sono quelle che ha fatto davvero. In JSON `turno_cambiato` ha `di_solito`, oppure `prima` e `dal`.
- Le corse annullate vengono prima: una che non si fa (con la conferma) porta il segno solo accanto a lei, dopo NON SI FA; "SENZA CONFERMA" e "DA RIORGANIZZARE" stanno sopra il segno. "POTREBBE NON FARSI" insieme.
- Il segno non fa ristampare un foglio da solo: quando cambia la corsa di quel giorno lo dice gia' DA RISTAMPARE. E non vuol dire che qualcuno e' stato avvisato.

### rotazioni.json

Una **rotazione** e' un ciclo di passi che si ripete: per ogni passo e ogni persona, i turni che fa oppure
"riposo". Ogni azienda fa la sua: nessuna lunghezza e nessuna forma e' fissa nel programma (cicli di 3, 8, 14
giorni; passi di un mese per le aziende che cambiano a mesi). Piu' rotazioni possono valere nello stesso anno (es.
invernale ed estiva) e nello stesso periodo per gruppi diversi di persone. Schema:
[docs/schema/rotazioni.v1.schema.json](schema/rotazioni.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `rotazioni[].codice` | si' | comune | Codice della rotazione |
| `rotazioni[].nome` | no | comune | Nome (es. "Rotazione invernale") |
| `rotazioni[].passo` | si' | comune | `giorno` oppure `mese` (mese di calendario) |
| `rotazioni[].lunghezza` | si' | comune | Quanti passi ha il ciclo (da 1 a 1000) |
| `rotazioni[].partenza` | si' | comune | Giorno del primo passo (con i passi mensili: il primo giorno di un mese) |
| `rotazioni[].dal`, `al` | no | comune | Date in cui vale la rotazione; assenti = dalla partenza alla fine del periodo del pacchetto |
| `rotazioni[].righe[]` | si' | comune | Una riga per persona: `persona` e `passi` (uno per ogni passo del ciclo) |
| `rotazioni[].nota` | no | personale | Note (possono parlare delle persone) |

Un **passo** e' `"riposo"` oppure l'elenco dei turni della persona in quel passo, es. `["T-PRIMO", "T-SABATO"]`:
in un giorno valgono quelli il cui calendario vale quel giorno (cosi' un passo puo' avere il turno del lunedi'-venerdi'
e quello del sabato insieme).

**Come si conta.** Il passo di un giorno si conta dalla `partenza`: passo = (giorni dalla partenza) diviso la
lunghezza, resto. Il ciclo **non si ferma** nelle vacanze ne' nei giorni senza turni: un giorno in cui il turno del
passo non vale (festa, vacanza della scuola) quella persona semplicemente non lavora, e il giorno dopo il ciclo va
avanti. Si conta anche prima della partenza (con `dal` precedente). Con i passi mensili, il passo e' il numero di mesi
di calendario dalla partenza. La regola dell'azienda ALP, con la tabella di 14 giorni, e' scritta in REGOLE.md.

La linea 7 su 7 del demo: tre autisti, ciclo di 3 giorni, il riposo scorre; il passo con due turni vale nei giorni
feriali per il primo e nei festivi per l'altro, secondo i loro calendari:

```json
{
  "codice": "ROT-BETA",
  "nome": "Linea 7 su 7, ciclo di 3 giorni",
  "passo": "giorno",
  "lunghezza": 3,
  "partenza": "2026-09-01",
  "righe": [
    { "persona": "P-B1", "passi": [["T-B-PRIMO", "T-B-FESTIVO"], "riposo", ["T-B-ASILO", "T-B-SERA"]] },
    { "persona": "P-B2", "passi": [["T-B-ASILO", "T-B-SERA"], ["T-B-PRIMO", "T-B-FESTIVO"], "riposo"] },
    { "persona": "P-B3", "passi": ["riposo", ["T-B-ASILO", "T-B-SERA"], ["T-B-PRIMO", "T-B-FESTIVO"]] }
  ]
}
```

### servizi_fissi.json

Un **servizio fisso** e' un turno assegnato sempre alla stessa persona nei giorni di un calendario (es. il
mercoledi'). Vale piu' della rotazione e meno di un'assegnazione del singolo giorno. Se un'azienda tiene fisse solo
alcune corse, le mette in un turno a parte. Schema:
[docs/schema/servizi_fissi.v1.schema.json](schema/servizi_fissi.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `servizi_fissi[].codice` | si' | comune | Codice |
| `servizi_fissi[].turno` | si' | comune | Turno |
| `servizi_fissi[].persona` | si' | comune | Persona |
| `servizi_fissi[].calendario` | si' | comune | Giorni in cui il turno e' di questa persona; gli altri giorni il turno segue la rotazione |
| `servizi_fissi[].nota` | no | personale | Note |

```json
{ "codice": "SF-MER", "turno": "T-SECONDO", "persona": "P-C", "calendario": "CAL-MER-FER" }
```

### assegnazioni.json

Un'**assegnazione del singolo giorno** dice chi fa un turno in una data, con quale mezzo, o tutti e due:
sostituzioni, scambi tra colleghi, un mezzo al posto di quello in revisione, lavori occasionali (una gita, un
noleggio). Vale piu' dei servizi fissi e delle rotazioni. Il programma non le inventa: le registra se le scrive
l'utente. Schema: [docs/schema/assegnazioni.v1.schema.json](schema/assegnazioni.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `assegnazioni[].data` | si' | comune | Il giorno |
| `assegnazioni[].turno` | si' | comune | Il turno |
| `assegnazioni[].persona` | no | comune | Chi fa il turno quel giorno |
| `assegnazioni[].mezzo` | no | comune | Con quale mezzo quel giorno (almeno uno tra `persona` e `mezzo`) |
| `assegnazioni[].nota` | no | personale | Note (mai la causa di un'assenza) |

Una sostituzione e un mezzo al posto di quello in revisione:

```json
[
  { "data": "2026-10-22", "turno": "T-SECONDO", "persona": "P-C" },
  { "data": "2026-10-19", "turno": "T-SCUOLA-1", "mezzo": "ALFA-07" }
]
```

**Chi fa il turno in un giorno**: l'assegnazione del singolo giorno, se c'e'; altrimenti il servizio fisso, se il
suo calendario vale quel giorno; altrimenti la rotazione. Vince il modo piu' preciso, turno per turno. Se nessun
modo da' una persona, il turno quel giorno e' **scoperto** (K-CTR-077): il programma non inventa assegnazioni.
Il **mezzo** in un giorno: quello dell'assegnazione del singolo giorno, se c'e'; altrimenti quello del turno
(preciso, oppure il mezzo abituale di chi fa il turno). Se la persona prevista quel giorno non puo' (assente, fuori
dalla disponibilita', abilitazione scaduta, prestito non valido), il turno e' scoperto; se il mezzo non puo' (fermo,
autorizzazione all'uso scaduta, prestito non valido), il turno e' senza mezzo. Il rimedio e' un'assegnazione del
singolo giorno (controlli.md, "Controlli sui turni").

### blocchi.json

Un **blocco** fissa delle corse su un mezzo, con le date e la forza: e' un vincolo per il calcolo futuro. Oggi si
controlla che le corse bloccate siano fatte con il loro mezzo (K-CTR-074) e che due blocchi non si contraddicano
(K-CTR-075). Per le persone l'equivalente e' il servizio fisso. Schema:
[docs/schema/blocchi.v1.schema.json](schema/blocchi.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `blocchi[].codice` | si' | comune | Codice |
| `blocchi[].mezzo` | si' | comune | Mezzo |
| `blocchi[].corse[]` | si' | comune | Corse del blocco (scelte per servizio, per fascia oraria o una per una: alla fine sono sempre corse) |
| `blocchi[].dal`, `al` | no | comune | Date del blocco; assenti = tutto il periodo |
| `blocchi[].forza` | si' | comune | `mezzo_fisso` (le corse restano a questo mezzo; un calcolo futuro potra' riorganizzare i giri con quel mezzo) oppure `tutto_fisso` (mezzo, corse e orari restano come sono) |
| `blocchi[].nota` | no | comune | Note |

```json
{ "codice": "B-LINEA", "mezzo": "ALFA-05", "corse": ["C-LIN-533", "C-LIN-560"], "forza": "tutto_fisso" }
```

### profili_elenchi.json

(K-019) Il committente manda l'elenco degli utenti trasportati in un suo file (oggi Excel, una riga per utente). Il **profilo
di lettura** dice com'e' fatto quel file: titoli delle colonne, parole dello stato, sigle delle tratte, dei giorni e dei periodi,
separatori, mese d'inizio dell'anno scolastico, e come si collegano scuole, fermate e ditte del file agli elementi del
pacchetto. E' un dato: il programma conosce solo le **forme** (es. orari "per tratta" o "per giorno"), mai le parole di un
committente; un altro committente con un altro file = un altro profilo, non un altro lettore. Tutti dati comuni. Schema:
[docs/schema/profili_elenchi.v1.schema.json](schema/profili_elenchi.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `profili[].codice` | si' | comune | Codice del profilo (si usa con `kzero leggi-elenco --profilo`) |
| `profili[].nome` | no | comune | Nome |
| `profili[].committente` | si' | comune | Il committente che manda l'elenco |
| `profili[].foglio` | no | comune | Nome del foglio da leggere; senza, il primo della cartella di lavoro |
| `profili[].mese_inizio_anno` | si' | comune | Mese d'inizio dell'anno scolastico (es. 9): le date senza anno dal mese d'inizio a dicembre sono del primo anno, le altre del secondo |
| `profili[].codici_esterni` | si' | comune | `sistema`, `tipo_scuola`, `tipo_fermata`: le scuole e le fermate del file si cercano tra i codici esterni del pacchetto con questo sistema e questo tipo; il codice e' il testo del file |
| `profili[].colonne` | si' | comune | Titoli delle colonne (prima riga del foglio): `nome`, `scuola`, `stato`, `percorsi` obbligatori; `fermata`, `comune`, `frazione`, `via`, `civico`, `classe`, `sezione` se il file li ha |
| `profili[].stato` | si' | comune | `attivo` e `sospeso`: le parole dello stato; `separatore_nota`: dopo, la nota del committente |
| `profili[].tratte[]` | si' | comune | `sigla` (es. AM), `verso` in K-Zero (`andata` o `ritorno`), `nome` |
| `profili[].giorni[]` | si' | comune | `sigla` (es. LU) e `giorno` (`lunedi` ... `domenica`) |
| `profili[].periodi[]` | no | comune | `sigla` dei periodi delle voci per giorno (es. o, f1, rm), la `tratta` che vogliono dire, `nome` |
| `profili[].percorsi.separatore_ditta` | si' | comune | Tra la sigla della tratta e la ditta (es. "/" in "AM/ALP") |
| `profili[].orari[]` | no | comune | Le colonne degli orari, ognuna con la sua `forma` (sotto) e i suoi separatori |
| `profili[].ditte[]` | no | comune | `testo` della ditta nel file e `azienda` del pacchetto che e'; le altre ditte restano "altra ditta" con il nome com'e' |
| `profili[].nota` | no | comune | Note |

Titoli, parole dello stato e ditte si confrontano senza maiuscole, accenti, punteggiatura e spazi doppi (come i nomi dei luoghi,
sotto "Ricerca dei luoghi"); le sigle e i separatori dentro le celle senza maiuscole, per il resto come sono scritti. Non sono
testi liberi sulle persone: hanno una definizione loro nello schema (`parola`, `separatore`) e non entrano nell'avviso sui nomi
liberi (K-018); il nome e la nota del profilo si'. Le ditte non hanno codici esterni (le aziende non li hanno): stanno nel
profilo, perche' e' il committente che le scrive cosi'.

**Forme degli orari.**
- `per_tratta`: voci separate da `separatore_voci`; ogni voce e' la sigla della tratta, `separatore_tratta`, l'ora (ore,
  `separatore_ora`, minuti) e i giorni (sigle separate da `separatore_giorni`). Vale tutto l'anno scolastico. Es. con `|`, `:`,
  `-`, `:`: `AM: 08:00 LU-MA-ME-GI-VE | RM: 12:00 LU-MA-ME-GI-VE`.
- `per_giorno`: un blocco per giorno che comincia con `inizio_giorno` e la sigla del giorno; poi le voci, separate da
  `separatore_voci` oppure attaccate (l'ora seguita subito dalla sigla del periodo dopo, un caso vero: `12.00f2`): la sigla del
  periodo, l'ora e, se c'e', il periodo tra `date.apertura` e `date.chiusura` (giorno, `separatore_giorno_mese`, mese,
  `date.separatore`, giorno, `separatore_giorno_mese`, mese: senza anno). Senza date la voce vale tutto l'anno scolastico. Es.
  con `//`, `-`, `.`, `[`, `]`, `-`, `/`: `//LU o 15.50 [15/09-09/06] //ME f1 15.50 [17/09-23/01] - f2 15.50 [28/01-05/06] //VE rm 12.00`.

L'**anno scolastico** si da' al comando (`--anno-scolastico 2026-2027`): "tutto l'anno" e' dal primo giorno del mese d'inizio
del primo anno al giorno prima dello stesso mese del secondo.

### elenco_utenti.json

(K-019) L'elenco degli utenti come lo manda il committente, uno per committente: chi ha diritto al servizio, dove abita, quale
scuola, lo stato, la fermata indicata e, per ogni tratta, la ditta e gli orari. **Non sono i gruppi dei servizi**: il file del
committente quasi mai dice la fermata e mai il servizio o il giro (le schede dei servizi arrivano a parte, con un altro
mandato). Lo scrive `kzero leggi-elenco`, gli sblocchi `kzero sblocco`, le modifiche a mano (K-020) i comandi sotto "Modifiche a
mano dell'elenco"; solo in un pacchetto chiuso (i nomi e le case stanno solo nella cassaforte) e solo nel livello **completo** (nel
livello "solo numeri" e' un errore, K-CTR-019). Schema: [docs/schema/elenco_utenti.v3.schema.json](schema/elenco_utenti.v3.schema.json)
(versione 3, K-027: gli sblocchi per giorni e periodo, anche a voce; i punti degli utenti; i periodi "non frequenta"); la versione 2
([docs/schema/elenco_utenti.v2.schema.json](schema/elenco_utenti.v2.schema.json), K-020: la colonna di ogni orario e le modifiche a mano) e la 1
([docs/schema/elenco_utenti.v1.schema.json](schema/elenco_utenti.v1.schema.json)) si leggono ancora, e i comandi scrivono la 3 (le 1 e 2 sono la 3
senza i campi nuovi: gli sblocchi di prima valgono "sempre").

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `ultimo_numero` | si' | comune | Numero dell'ultimo codice dato (U-000001 = 1): i codici non si riusano mai |
| `elenchi[].committente` | si' | comune | Il committente (un elenco per committente) |
| `elenchi[].profilo` | si' | comune | Il profilo dell'ultima lettura |
| `elenchi[].anno_scolastico` | si' | comune | Anno scolastico dell'ultima lettura, es. `2026-2027` |
| `elenchi[].ultima_lettura` | no | comune | `impronta` (BLAKE2b-256) del file letto, mai il suo nome; `elenco`: `completo` o `parziale` |
| `elenchi[].utenti[].codice` | si' | comune | Codice dato dal programma (`U-000001` ...), in ordine, mai ricavato dal nome, mai riusato, unico in tutto il pacchetto (anche rispetto ai passeggeri e agli altri elementi, K-CTR-141) |
| `elenchi[].utenti[].nome` | si' | personale | Nome e cognome come nel file (spazi in fondo e doppi tolti) |
| `elenchi[].utenti[].casa` | no | personale | `comune`, `frazione`, `via`, `civico` (es. "21/C"), separati come nel file |
| `elenchi[].utenti[].scuola` | si' | comune | La scuola (scuole.json) |
| `elenchi[].utenti[].classe` | no | personale | Classe (numero) |
| `elenchi[].utenti[].sezione` | no | personale | Sezione |
| `elenchi[].utenti[].stato.tipo` | si' | comune | `attivo` (ha diritto al servizio) o `sospeso` ("passivo": viaggia solo se sbloccato) |
| `elenchi[].utenti[].stato.nota` | no | personale | Nota del committente dopo lo stato (es. "da attivare solo per ritorno su fermata via Roma") |
| `elenchi[].utenti[].fermata` | no | comune | La fermata indicata: `luogo` e come e' stata `riconosciuta` (`codice_esterno` oppure `nome`), oppure `testo` (personale) se non e' un luogo del pacchetto |
| `elenchi[].utenti[].tratte[]` | no | comune | Per ogni tratta del file (`sigla` del profilo) la ditta: `azienda` del pacchetto oppure `altra_ditta` con il nome com'e' |
| `elenchi[].utenti[].orari[]` | no | comune | `tratta`, `giorno`, `ora`, `periodo` (la sigla, se c'e'), `dal` e `al` (date intere); dalla versione 2 `colonna`, la colonna del profilo da cui viene (manca solo negli orari letti con la versione 1, fino alla lettura dopo) |
| `elenchi[].utenti[].sblocchi[]` | no | comune | `tratta`, `riferimento` (es. la mail del committente), `data` scritta dall'utente di K-Zero; dalla versione 3 (K-027) `giorni` (i giorni della settimana; manca = tutti), `dal` e `al` (manca = da sempre, senza fine), `a_voce` (detto a voce dal committente) |
| `...sblocchi[].chi` | no | personale | (versione 3) Sblocco a voce: chi l'ha detto (spesso il nome di una persona: nella cassaforte) |
| `elenchi[].utenti[].punti[]` | no | comune | (versione 3, K-027) Per ogni `tratta` della nostra azienda la `storia` dei punti (sotto, "Punti degli utenti") |
| `...punti[].storia[]` | si' | comune | Le voci, in ordine di `dal`: `dal`, `data` (scritta dall'utente di K-Zero), `riferimento`, `origine` (`proposta` confermata o `a_mano`), `fonte` (con la proposta: `fermata_indicata` o `stradario`), `consenso` (doppia tratta), `regole[]` (vuoto = da quel giorno nessun punto), `sostituita` (`data` e `riferimento` della voce che l'ha sostituita) |
| `...storia[].regole[]` | si' | comune | `scheda` (l'ID della scheda, mai il Nr; dal K-029 anche il codice di una scheda della ditta), `luogo` e `volta` (il passaggio), `versione` (quella su cui si e' confermato), `giorni` (manca = sempre) |
| `elenchi[].utenti[].non_frequenta[]` | no | comune | (versione 3, K-027) I periodi in cui l'utente non usa il servizio: `dal`, `al` (manca = senza fine), `tratte` (manca = tutte quelle della nostra azienda), `motivo` (`famiglia`, `altro_mezzo`, `assente`, `altro`), `riferimento` (chi l'ha detto), `data` |
| `...non_frequenta[].nota` | no | personale | Una nota facoltativa |
| `elenchi[].utenti[].fuori_elenco` | no | comune | `true` = non e' piu' nell'elenco del committente, resta solo per uno sblocco |
| `elenchi[].utenti[].a_mano.aggiunto` | no | comune | (versione 2) Aggiunto a mano: `riferimento` e `data`, finche' un file lo porta |
| `elenchi[].utenti[].a_mano.tolto` | no | comune | (versione 2) Tolto a mano: `riferimento` e `data`; mai nel piano, se ne va alla prima lettura completa senza di lui |
| `elenchi[].utenti[].a_mano.campi` | no | comune | (versione 2) I campi cambiati a mano non ancora confermati dal file: `nome`, `casa`, `scuola`, `classe`, `sezione`, `stato`, `fermata`, `tratte`, `fuori_elenco` (rimesso nell'elenco) e `orari[]` (una voce per `colonna`), ognuno con `riferimento` e `data` dell'ultima modifica e `prima`, il valore di prima |
| `...a_mano.campi.*.prima` | si'/no | come il campo | Il valore di prima ha la classe del suo campo: personale per nome, casa, classe, sezione, nota dello stato e testo della fermata (nella cassaforte); comune per scuola, tipo dello stato, luogo della fermata, tratte e orari. Manca solo se prima il campo era vuoto (casa, classe, sezione, fermata) |

**Classi** (decisione dell'arbitro, D1): **classe e sezione sono dati personali**, a differenza della regola del 12/10 ("la
classe non e' un dato personale"): con la scuola e gli orari (comuni) fanno riconoscere un bambino in una scuola piccola, e la
classe dice l'eta' di un minore; per pianificare non servono. Nome, casa, nota del committente e testo di una fermata non
riconosciuta sono personali; tutto il resto comune, come per i passeggeri. Se la scuola o la fermata indicata di un utente sta
in un **luogo sensibile**, nome e casa valgono come dati particolari e nella cassaforte stanno tra i **legati** (la regola dei
passeggeri, `LegameSensibile`). La nota del committente puo' parlare di salute (es. "per terapia"): resta personale, ed e' un
rischio scritto in docs/sicurezza.md. I nomi entrano nell'avviso sui nomi liberi (K-CTR-136) come quelli dei passeggeri; le
cose dell'utente (dove basta una parola del nome) sono il suo elemento (codice, ditte, riferimenti degli sblocchi).

**Come si legge il file** (`kzero leggi-elenco <file.xlsx> <pacchetto chiuso> --profilo P --anno-scolastico 2026-2027 --elenco
completo|parziale --utente U [--scrivi <pacchetto>]`):
- la prima riga del foglio sono i titoli; le colonne che il profilo non nomina si ignorano e non si salvano mai (il formato non
  ha posto per codice fiscale, telefoni, mail); colori e formattazione non sono dati;
- ogni riga e' un utente. **Scuola**: dal codice esterno del profilo (una scuola del file senza la sua scuola nel pacchetto e'
  un errore della riga). **Fermata**: prima dal codice esterno del profilo fra tutti i luoghi pubblici, poi dal nome o da un
  nome alternativo, ma solo fra i luoghi dello stesso comune della casa (con 500 mezzi "Piazza" o "Chiesa" stanno in molti
  comuni), e solo se il risultato e' uno; altrimenti resta il testo (K-CTR-152). **Ditte**: dalla tabella del profilo;
- lo **stesso utente** tra due letture si riconosce da nome e scuola, normalizzati come i nomi dei luoghi. Due righe con lo
  stesso nome nella stessa scuola si fermano (K-CTR-149): il programma non indovina;
- **confronto**: nuovi (codice nuovo), cambiati (quali campi), invariati, usciti; la prima volta tutti nuovi. Con `--elenco
  parziale` (es. una sola zona) nessuno esce; con `completo` escono solo se tutte le righe si leggono (K-CTR-151). Un utente di
  una riga illeggibile gia' nell'elenco resta com'e';
- un **uscito con uno sblocco** non si toglie: resta con `fuori_elenco: true` (K-CTR-147) e non entra mai nel piano; quando
  l'utente di K-Zero toglie l'ultimo sblocco, se ne va alla lettura completa successiva (mai per effetto di `kzero sblocco`);
- **forse lo stesso**: un uscito e un nuovo con la stessa casa nella stessa scuola, o con lo stesso nome e la stessa casa in
  scuole diverse (es. dalla primaria alle medie), hanno un avviso (K-CTR-150), mai un'unione automatica;
- senza `--scrivi` e' un'anteprima: niente cambia, solo la voce del registro. Con `--scrivi` (la cartella del pacchetto) le
  novita' vanno nella cassaforte (docs/cassaforte.md).

**Sblocco** (`kzero sblocco <pacchetto> --utente-elenco U-000012 --tratta RP --riferimento "..." --data AAAA-MM-GG --utente U
--scrivi <pacchetto>`, o `--togli`): lo scrive l'utente di K-Zero (nel file del committente non c'e'), per tratta del file, con
il riferimento e la data scritta da lui, come lo "sbloccato" dei passeggeri. Si aggiunge solo a un utente sospeso, per una
tratta che il committente gli da' (i percorsi); errore K-ERR-049 altrimenti. Una lettura non lo cancella mai; uno sblocco di un
utente diventato attivo o di una tratta che non ha piu' ha un avviso (K-CTR-146). **Dal K-027** uno sblocco puo' valere solo in alcuni giorni
della settimana (`--giorni "mercoledi"`; i passivi a volte valgono solo il pomeriggio o in certi giorni) e in un periodo (`--dal`, `--al`);
senza, vale sempre (come gli sblocchi di prima). Puo' essere detto **a voce** dal committente (`--a-voce`): `--riferimento` e `--data`
restano obbligatori, e chi l'ha detto si scrive sull'ingresso standard (`chi: ...`, dato personale, nella cassaforte). Piu' sblocchi della
stessa tratta non hanno mai giorni in comune (un giorno vale per uno solo). `--fino-al AAAA-MM-GG` chiude lo sblocco che vale quel giorno
(i giorni prima non cambiano); `--togli` toglie uno sblocco scritto per errore (con piu' sblocchi della tratta, `--dal` dice quale).
Uscita: [sblocco versione 2](schema/sblocco.v2.schema.json) (la 1 tra le non piu' prodotte).

**Modifiche a mano dell'elenco** (K-020). Le novita' che il committente manda per mail, una alla volta, senza tirare fuori i dati in
chiaro (stessa scrittura, stessi permessi e stessa `--scrivi` di `kzero leggi-elenco`; senza `--scrivi` un'anteprima):
- `kzero aggiungi-in-elenco <pacchetto> --profilo P [--anno-scolastico 2026-2027] --riferimento "..." --data AAAA-MM-GG --utente U
  [--scrivi <pacchetto>]`: un utente nuovo, con un codice nuovo come nella lettura (mai dal nome, unico in tutto il pacchetto, mai
  riusato); servono nome, scuola e stato; stesso nome nella stessa scuola di un altro utente: errore K-ERR-051. `--anno-scolastico`
  solo per il primo utente di un committente che non ha ancora un elenco;
- `kzero cambia-in-elenco <pacchetto> --utente-elenco U-000003 --riferimento "..." --data ... --utente U [--scrivi ...]`: uno o piu'
  campi; un campo si sostituisce intero, quelli non scritti restano come sono;
- `kzero togli-da-elenco` (esce subito dal piano; se ne va davvero, con i suoi sblocchi, alla prima lettura completa senza di lui),
  `kzero rimetti-in-elenco` (annulla il togliere, oppure rimette nell'elenco un utente fuori elenco) e `kzero cancella-da-elenco`
  (subito, da tutto il pacchetto, con gli sblocchi; il codice non torna mai), con `--utente-elenco`, `--riferimento` e `--data`.

Il riferimento (es. "mail del committente del 12/11") e' un dato comune: entra nell'avviso sui nomi liberi (K-CTR-136). La data la
scrive l'utente (niente orologio): una modifica con una data prima di quella dell'ultima modifica a mano dello stesso campo (o
dell'aggiunta) e' un errore (K-ERR-051), lo stesso giorno va bene.

I **valori dei campi** non si scrivono mai come argomenti (resterebbero nella storia dei comandi e nell'elenco dei processi del
computer): si scrivono sull'ingresso standard, come la password, una riga per campo `campo: valore`, fino alla fine o a una riga
vuota (con `--password-da-ingresso` la password e' la prima riga). Campi: `nome`, `scuola`, `stato`, `percorsi`, `fermata`,
`comune`, `frazione`, `via`, `civico`, `classe`, `sezione` e, per gli orari, `orari <titolo della colonna del profilo>` (es. `orari
ORARI MATTINA: AM: 08:00 LU-MA-ME-GI-VE`): i nomi senza maiuscole, solo quelli che il profilo ha. Il valore e' il testo del file
del committente, letto con il profilo dell'elenco come nella lettura (scuola e fermata dai codici esterni, la fermata anche dal
nome tra i luoghi del comune della casa; stato, percorsi e orari con le loro notazioni): nessuna sintassi nuova. La **casa** e' un
campo solo: chi la cambia scrive tutte le sue parti che il profilo ha (una parte mancante e' un errore; vuota solo se scritta
vuota). Gli **orari** si cambiano una colonna alla volta: una colonna non scritta resta com'e'. Un campo non obbligatorio scritto
vuoto si svuota. Limiti: una riga al massimo 8.192 byte, al massimo 64 righe, solo UTF-8 valido, nessun carattere di controllo
(K-ERR-050).

**Mai disfare in silenzio una modifica a mano.** Il programma non sa se il file del committente che arriva dopo e' piu' vecchio o
piu' nuovo delle mail: vince l'informazione piu' nuova, e quando non si puo' sapere resta la modifica a mano, con un avviso.
- Campo cambiato a mano: si ricorda il valore di prima (l'ultimo venuto dal file, anche dopo piu' modifiche a mano). Alla
  lettura: file uguale al valore a mano = confermato (la modifica diventa normale, il valore di prima si cancella); file uguale al
  valore di prima = il file non e' ancora aggiornato, resta il valore a mano (K-CTR-156); un terzo valore = il committente l'ha
  cambiato dopo, vince il file (K-CTR-157). Gli orari colonna per colonna; una colonna cambiata a mano che il profilo non ha piu':
  vince il file. Una modifica a mano che rimette il valore di prima toglie la modifica. Si confronta come la lettura dice
  "cambiato": testo pulito carattere per carattere, la fermata per il luogo (o per il testo, se non riconosciuta).
- Nome e scuola sono anche la chiave con cui la lettura ritrova l'utente: dopo una correzione a mano la lettura lo ritrova anche
  con il nome e la scuola di prima (mai "uscito + nuovo" per una correzione). Due righe che ritrovano lo stesso utente, una con il
  nome di oggi e una con quello di prima, si fermano tutte e due (K-CTR-149 variante 1: contano come illeggibili).
- Utente aggiunto a mano: resta anche se una lettura completa non lo ha (K-CTR-154), finche' il file lo porta: da li' vale il file
  (K-CTR-158 per ogni campo diverso), tranne i campi cambiati a mano dopo l'aggiunta, che seguono i tre casi sopra con il valore
  scritto all'aggiunta come valore di prima (si sa che il file e' piu' nuovo dell'aggiunta, non che sia piu' nuovo del cambio).
- Utente tolto a mano: esce subito dal piano; se il file lo ha ancora, resta fuori e nessun campo si aggiorna (K-CTR-159); alla
  prima lettura completa senza di lui e senza righe illeggibili se ne va davvero, con i suoi sblocchi (una scelta dell'utente, non
  della lettura).
- Utente fuori elenco rimesso a mano nell'elenco: e' un cambio a mano del suo "fuori elenco" (valore di prima: fuori); una
  lettura completa senza di lui vuol dire che il file non e' ancora aggiornato: resta nell'elenco, con i suoi sblocchi (K-CTR-156
  variante 1), finche' un file lo riporta.
- Elenco parziale: come nel K-019, nessuna uscita; le regole valgono per gli utenti che il file porta.
- Il valore di prima si cancella appena non serve (confermato, vinto dal file, rimesso a mano, utente uscito davvero o cancellato).
- Limite: se dopo una correzione a mano del nome il file porta un terzo nome ancora diverso, la lettura non lo puo' ritrovare: e'
  "uscito + nuovo" come nel K-019, con l'avviso "forse lo stesso" (K-CTR-150) se la casa e' la stessa.

Uscita: schema [modifica_elenco versione 1](schema/modifica_elenco.v1.schema.json); i valori personali solo con
`--includi-dati-personali` (di chi e' legato a un luogo sensibile anche con `--includi-dati-particolari`), ed entro i permessi.
L'uscita di `kzero leggi-elenco` e' dalla versione 2 ([elenco.v2](schema/elenco.v2.schema.json)): i casi nuovi (tolti a mano ancora
nel file o che se ne vanno davvero, aggiunti o rimessi a mano non nel file) e le modifiche confermate.

**Punti degli utenti** (K-027). Il committente manda l'elenco senza la fermata e le schede con i numeri per fermata, senza nomi: chi sale
dove lo decide l'azienda insieme al committente. Per ogni utente e ogni **tratta della nostra azienda** (una tratta dei percorsi con la
ditta che e' un'azienda del pacchetto) la **storia dei punti** dice su quale scheda (per **ID**, mai per Nr) e a quale **passaggio** sale
(andata) o scende (ritorno), da quando e chi l'ha deciso:
- **il passaggio, non il luogo**: il luogo e la **volta** (1 = la prima volta che la scheda passa da quel luogo, nell'ordine delle righe):
  una scheda a due giri puo' passare due volte dallo stesso luogo. Con la **versione** su cui la persona ha confermato: in un'altra versione
  e' lo stesso passaggio solo se il luogo c'e' lo stesso numero di volte; altrimenti un avviso (K-CTR-185) e il punto non conta, **mai
  riagganciato** (D2 dell'arbitro);
- una voce nuova dal giorno D **chiude** quella di prima al giorno D-1; le voci da D in poi restano scritte, segnate **sostituite** (con la
  data e il riferimento della voce nuova), e non contano piu'. **I giorni prima di D non cambiano mai**. Una voce senza regole = "da quel
  giorno nessun punto";
- una voce ha una o piu' **regole**, per tutti i giorni o per alcuni giorni della settimana (es. il mercoledi' un'altra scheda di ritorno:
  lo stesso luogo, non e' una doppia). Regole con **luoghi diversi** sono una **doppia tratta** (es. genitori separati, anche "sempre", a
  settimane alterne) e vogliono il **consenso** del committente (D7): l'utente conta su tutti e due i passaggi, segnato "doppio" (e "doppio
  sulla stessa scheda" se sono sulla stessa versione: a bordo occupa un posto solo, i posti li conta il K-028), e quindi alla scuola scende
  (o sale) una volta per ogni passaggio contato, come lo conta il committente; nell'uscita il suo nome compare una volta sola;
- **K-Zero propone, una persona conferma**: mai un punto senza conferma. `kzero proponi-punti` non scrive niente; `kzero conferma-punti`
  scrive le righe pronte della proposta (origine `proposta`, con la fonte), `kzero assegna-punto` un punto scritto a mano (origine `a_mano`);
- una lettura dell'elenco non cambia mai i punti; un utente che esce dall'elenco se ne va con i suoi punti.

**Non frequenta** (K-027). Un utente iscritto e attivo che al momento non usa il mezzo si segna con `kzero non-frequenta` (dal, al
facoltativo, le tratte o tutte, il motivo, chi l'ha detto nel riferimento) **senza toglierlo dall'elenco**: non conta nei numeri del
confronto, e l'uscita del confronto lo mostra; il punto resta (quando riprende, sale li'). Chi **non c'e' piu' e non tornera'** (es.
trasferito) non ha un periodo "non frequenta": si toglie dall'elenco (`kzero togli-da-elenco`, K-020). Il motivo e' una **scelta fissa** (D8
dell'arbitro, corretta: `famiglia` = lo porta la famiglia, `altro_mezzo`, `assente`, `altro`), con una nota facoltativa (personale):
per pianificare basta sapere che non frequenta, e un testo libero attirerebbe i motivi di salute. `--fino-al` chiude il periodo aperto,
`--togli --dal` toglie un periodo scritto per errore.

**La proposta** (`kzero proponi-punti <pacchetto> --dal AAAA-MM-GG [--utente-elenco U] [--tratta T] [--tutti] --utente U`). Per ogni utente nel
piano con diritto al servizio (attivo, o sospeso con uno sblocco della tratta) e una tratta della nostra azienda senza punto il giorno
`--dal` (con `--tutti` anche con):
1. **le fonti, in ordine**: la fermata indicata nell'elenco (se riconosciuta), lo stradario dell'azienda della tratta (`stradari.json`);
   si usa la prima che da' almeno un candidato. Lo stradario non ha anno: il pacchetto dell'anno dopo parte dallo stesso file;
2. **i candidati**, per ogni giorno della settimana in cui l'utente viaggia (dai suoi orari): le schede del committente dell'elenco, con il
   contratto dell'azienda della tratta, del verso della tratta, con una versione in vigore il giorno `--dal`, che girano in quel giorno della
   settimana, che passano dal luogo e poi dalla sua scuola (andata) o prima dalla scuola e poi dal luogo (ritorno); con l'**orario
   compatibile** (D6: l'ora del file e' l'ora delle lezioni): all'andata la scheda arriva alla scuola tra l'ora meno l'attesa massima prima e
   l'ora, al ritorno ne parte tra l'ora e l'ora piu' l'attesa massima dopo; le attese sono quella concordata con la scuola quel giorno, se no
   quelle del regolamento del contratto; senza attese nei dati solo "non dopo" (andata) e "non prima" (ritorno). Nessun valore nel programma;
3. un candidato solo per tutti i giorni = una regola "sempre"; candidati unici diversi per giorno = regole con i giorni; **piu' candidati:
   elencati, nessuna scelta** (la riga pronta copre solo i giorni chiari).
`kzero conferma-punti <pacchetto> --dal ... --riferimento ... --data ... --utente U [--scrivi ...]` legge sull'ingresso standard una riga per
punto, `U-000003 AM: SCH-4000123-3 / F-PRADELLO / 1 [/ lunedi, martedi]` (le righe pronte): ognuna deve essere ancora un candidato della
proposta di quel giorno (altrimenti K-ERR-057, niente scritto); nessuna conferma "di tutto" (D10). `kzero assegna-punto <pacchetto>
--utente-elenco U --tratta T --dal ... --riferimento ... --data ... --utente U [--scrivi ...]` legge `punto: <scheda> / <luogo> [/ <volta>] [/
<giorni>]` (una riga per regola; con il luogo piu' volte la volta va scritta), `consenso: ...` per una doppia tratta, oppure `nessuno`.
Uscite: [proposte_punti versione 1](schema/proposte_punti.v1.schema.json) e [punti versione 1](schema/punti.v1.schema.json) (anche di `kzero
non-frequenta`).

**Il confronto con le schede** (in `kzero controlla` e, giorno per giorno, `kzero confronta-schede <pacchetto> [--scheda S] [--dal --al]`, uscita
[confronto_schede versione 1](schema/confronto_schede.v1.schema.json)). Per ogni versione di scheda e ogni giorno in cui gira (dentro il periodo
e l'anno scolastico dell'elenco del committente) si contano gli utenti nel piano con una regola valida quel giorno che punta alla scheda, la cui
tratta e' della ditta del contratto, che quel giorno viaggiano la tratta, attivi o sospesi con uno sblocco valido quel giorno, e non "non
viaggia". **Andata**: sale al passaggio, scende alla prima riga dopo nel luogo della sua scuola (nella coincidenza del K-023, al punto di
trasbordo); **ritorno**: scende al passaggio, sale all'ultima riga prima nel luogo della sua scuola. Si confronta con St. Car. e St. Scar. di
ogni riga **senza l'accompagnatore** (dove lo dice la sua colonna): le discese a ogni scuola si confrontano con chi va in quella scuola
(scuola di scarico), **mai dividendo i St. Car. tra le scuole**. I giorni con lo stesso risultato si raggruppano per giorno della settimana e
periodo. I **giorni in cui un utente viaggia** una tratta vengono dai suoi orari, solo nei **giorni di scuola**: i giorni in cui vale almeno
uno dei calendari di base delle schede della sua scuola (D4). Senza orari i giorni non si sanno (K-CTR-189): conta in tutti i giorni in cui
gira la scheda del suo punto. Gli avvisi in controlli.md ("Punti degli utenti e confronto con le schede", K-CTR-181 ... 190). **Il programma
non corregge mai ne' la scheda ne' l'elenco**.

**Classi** (K-027). I punti sono dati comuni (codici, luoghi, date, riferimenti), come la fermata indicata; chi ha detto uno sblocco a voce e la
nota di un periodo "non frequenta" sono personali. **Legame con la salute** (`LegameSensibile`, D3 dell'arbitro): nome e casa di un utente vanno
tra i legati (particolari) anche se un suo punto, in tutta la storia, e' in un luogo sensibile o in una casa legata, oppure su una **scheda per
disabili o individualizzata** (il tipo o la casella in una versione della copia, o il suo servizio): il nome con la scheda direbbe la salute a
chi ha i soli dati personali. La regola e' per persona: gli altri utenti della stessa scheda no.

### profili_schede.json

(K-021) Il committente manda una **scheda per ogni giro** (un servizio, un verso e un momento, un periodo), oggi in PDF. Chi la
riceve la copia una volta in un **modello Excel di K-Zero**; il **profilo delle schede** dice com'e' fatto quel modello: nomi dei
fogli, titoli delle colonne, colonne dei giorni, il segno delle caselle, i testi di verso e momento, le cadenze, la parola
dell'accompagnatore, i separatori, e come si collegano scuole, punti di raccolta e calendari agli elementi del pacchetto. E' un
dato: il programma conosce solo le **forme** (cadenza a giorni segnati o a date elencate), mai le parole; il modello di K-Zero e'
il primo profilo, e se il committente mandera' le schede in Excel sara' un altro profilo. Dati comuni, tranne il **tipo** dalla
versione 3. Schemi: [docs/schema/profili_schede.v4.schema.json](schema/profili_schede.v4.schema.json) (versione attuale, K-026: la
colonna del mezzo della scheda; per passare alla 4 si cambia solo `"schema_versione"`),
[docs/schema/profili_schede.v3.schema.json](schema/profili_schede.v3.schema.json) (versione 3, ancora letta, K-024: le
regole del tipo, la colonna dei disabili, il tipo tra i dati particolari),
[docs/schema/profili_schede.v2.schema.json](schema/profili_schede.v2.schema.json) (versione 2, ancora letta, K-023: il foglio delle
interruzioni) e [docs/schema/profili_schede.v1.schema.json](schema/profili_schede.v1.schema.json) (versione 1, ancora letta: e' la 2
senza il foglio delle interruzioni; un profilo alla 1, o alla 2 senza il foglio, legge le schede come prima del K-023). Le versioni 1 e
2 si leggono come prima del K-024, ma il loro tipo e' un **dato comune**: `kzero controlla` da' per ogni loro profilo l'avviso K-CTR-178
(passare alla 3: basta cambiare `"schema_versione"`; con un pacchetto chiuso, `kzero esporta` e `kzero richiudi`).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `profili[].codice` | si' | comune | Codice del profilo (si usa con `kzero leggi-schede --profilo`) |
| `profili[].nome` | no | comune | Nome |
| `profili[].committente` | si' | comune | Il committente delle schede |
| `profili[].fogli` | si' | comune | Nomi dei fogli: `schede`, `fermate`, `date` e, dalla versione 2, `interruzioni` (facoltativo, insieme ai suoi titoli) |
| `profili[].codici_esterni` | si' | comune | `sistema` e i tipi: `tipo_scheda` (l'ID), `tipo_nr` (il Nr), `tipo_servizio` (il numero prima della barra), scritti sul servizio; `tipo_scuola`, `tipo_fermata`, `tipo_calendario`, con cui si cercano scuole, punti di raccolta e calendari |
| `profili[].colonne.schede` | si' | comune | Titoli delle colonne del foglio delle schede: `nr`, `id`, `servizio` (verso e momento), `scuole`, `attivazione`, `disattivazione`, `totali_alunni`, `individualizzato`, `attrezzato`, `tot_giorni`, `tot_km_carico`, `tot_km_vuoto`, `calendario`, `cadenza`, `nuova_modifica` |
| `profili[].colonne.schede.disabili` | no | comune | Versione 3 (K-024): il titolo della colonna con il **numero dei disabili** a bordo (sotto). Un profilo che non lo nomina legge le schede come prima |
| `profili[].colonne.schede.mezzo` | no | comune | Versione 4 (K-026): il titolo della colonna con il **mezzo della scheda**, la targa (sotto). Un profilo che non lo nomina legge le schede come prima |
| `profili[].colonne.fermate` | si' | comune | Titoli del foglio delle fermate: `nr`, `orario`, `punto` (punto di raccolta), `casa`, `salgono` (St. Car.), `scendono` (St. Scar.), `km_pieni`, `km_vuoti`, `accompagnatore` |
| `profili[].colonne.date` | si' | comune | Titoli del foglio delle date: `nr`, `data` |
| `profili[].colonne.interruzioni` | no | comune | Versione 2, solo insieme a `fogli.interruzioni`: titoli del foglio delle interruzioni: `nr`, `dal`, `al` |
| `profili[].giorni[]` | si' | comune | `colonna` (es. "Lu") e `giorno` (`lunedi` ... `domenica`) |
| `profili[].segno[]` | si' | comune | Le parole che segnano una casella (es. "X") |
| `profili[].servizi[]` | si' | comune | `testo` di verso e momento (es. "Andata Mattino") e `verso` in K-Zero |
| `profili[].separatore_scuole`, `separatore_nr`, `separatore_data`, `separatore_ora` | si' | comune | Tra le scuole; nel Nr tra il numero del servizio e quello della scheda (es. "/"); nelle date e negli orari scritti come testo |
| `profili[].cadenze[]` | si' | comune | `parola` (es. "Sempre") e `forma`: `giorni_segnati` o `date_elencate` |
| `profili[].accompagnatore` | si' | comune | `parola` (es. "ACCOMPAGNATORE"), `sale[]` e `scende[]`: le parole della colonna dell'accompagnatore |
| `profili[].nuova[]`, `modifica[]` | si' | comune | Le parole della colonna "Scheda nuova" / "Modifica" |
| `profili[].servizio` | si' | comune | Come diventano i servizi quando nessuna regola del tipo scatta: `tipo` (es. `scolastico`, con `tipo_descrizione` per `altro`), `tipo_gruppo` (es. `studenti`), `liberta_oraria` come in servizi.json. Scelte dell'utente, non parole del file |
| `profili[].servizio.tipo`, `tipo_descrizione`, `tipo_gruppo`, `tipo_gruppo_descrizione` | si' (i due tipi) | particolare (dalla versione 3) | Il tipo del servizio e del gruppo: dato particolare dalla versione 3 (K-024, D1); nelle versioni 1 e 2 comune (K-CTR-178). La liberta' oraria resta comune |
| `profili[].regole_tipo[]` | no | comune | Versione 3 (K-024): le **regole del tipo**, nell'ordine: `codice` (unico nel profilo: K-CTR-009), `colonna` (`servizio`, `scuole`, `calendario` o `cadenza`), `valori` (parole del committente) e `servizio` (sotto) |
| `profili[].regole_tipo[].servizio` | si' | particolare | Il tipo che la regola da': `tipo`, `tipo_descrizione`, `tipo_gruppo`, `tipo_gruppo_descrizione` (la liberta' oraria resta quella del profilo: D9) |
| `profili[].nota` | no | comune | Note |

Titoli e parole si confrontano come quelli dei profili degli elenchi (senza maiuscole, accenti, punteggiatura e spazi doppi); hanno
la definizione `parola` e non entrano nell'avviso sui nomi liberi (K-018).

**Il tipo per scheda** (K-024, profilo alla versione 3). Un committente puo' mandare in un file solo schede di tipi diversi, e
riconoscerle da un valore di una colonna (es. un calendario che c'e' solo sulle schede per disabili). Le **regole del tipo** del
profilo dicono quale: una regola guarda una colonna del foglio delle schede (solo i testi: verso e momento, scuole, calendario,
cadenza; mai il foglio delle fermate) e **scatta** se la cella, tutta (mai un pezzo: "H" non scatta su "HANDICAP"), e' uno dei suoi
valori, confrontati come le altre parole del profilo; per le scuole, se una delle scuole della cella (divise con il separatore delle
scuole) e' uno dei valori. Le regole si guardano dopo che la scheda e' stata letta tutta senza fermarsi:
- nessuna regola scatta: vale il tipo del profilo (`servizio`), come prima del K-024;
- scattano una o piu' regole con lo stesso tipo (tipo, gruppo e le due descrizioni): vale quel tipo; come origine si scrive la prima
  regola nell'ordine del profilo;
- scattano due regole con tipi diversi: **la scheda si ferma** (K-CTR-160 variante 48); il programma non sceglie.
La stessa parola in due regole che guardano la stessa colonna e' un profilo ambiguo (K-CTR-173 variante 6). Il tipo scelto, e da dove
viene (profilo o regola, con il codice), sta nella copia della scheda nel registro (dati particolari) e fa parte della versione: la stessa
scheda con un altro tipo e' una versione nuova (sotto, "Versioni"). Il programma non conosce nessuna parola di un committente: le regole
sono dati. **Con le regole basta un profilo solo per committente**: un profilo a parte "per i disabili" direbbe il tipo con il suo nome
o il suo codice (docs/sicurezza.md).

**Il numero dei disabili** (K-024, colonna facoltativa `colonne.schede.disabili`). Sulla scheda del committente c'e' la voce con le
persone disabili a bordo; nel modello si copia solo il **numero**, mai nomi o codici: **il numero** quando la scheda ha la voce dei
disabili (**0** se la voce c'e' ma e' vuota), **cella vuota** se la scheda non ha la voce. La cella vuota vuol dire "non scritto"
(nessun controllo, mai 0). Il numero sta solo nella copia della scheda nel registro (dato particolare): servizio, gruppo e corsa non
cambiano, perche' la scheda non dice dove salgono i disabili e il programma non divide mai un numero indovinando. Un numero scritto male
(non intero, negativo, un testo, una cella illeggibile) ferma la scheda (K-CTR-160 variante 49); piu' disabili delle persone a bordo
(Totali alunni, che comprende l'accompagnatore, meno 1 se la scheda ha l'accompagnatore) anche (variante 50). Con il tipo, l'avviso
K-CTR-177: tipo disabili con 0 (variante 0); disabili a bordo di un servizio scolastico, di linea o NCC, cioe' una corsa di fatto
promiscua (variante 1); tipo disabili con a bordo anche persone che non sono disabili (variante 2). Niente con il tipo `altro`. Le
varianti 48-50 e K-CTR-177 rivelano un dato particolare: senza il permesso si contano soltanto.

**Il mezzo della scheda** (K-026, colonna facoltativa `colonne.schede.mezzo`). Sulla scheda del committente la riga "Mezzo" ha la targa e
una descrizione (es. inventato: "XY 123 ZW - MARCA 00"); nel modello si copia **solo la targa** (D3 dell'arbitro), la descrizione no.
**Cella vuota** = "non scritto" (nessun avviso); una cella senza lettere ne' cifre (es. "-") vale come vuota; una cella illeggibile (errore
di Excel, troppo lunga) ferma la scheda con la variante 0 di K-CTR-160, come ogni colonna. La targa si confronta con `mezzi[].targa`
**senza badare a spazi, trattini, punteggiatura e maiuscole** (restano le lettere e le cifre, confrontate come le parole del profilo: D4),
e si riconosce **solo tra i mezzi dell'azienda del contratto** (`contratti[].azienda`) **e quelli di altre aziende in prestito a lei**
(`mezzi[].prestiti[]`) nei **giorni di servizio della versione** (il calendario della scheda nel periodo della versione, interruzioni
comprese: un prestito che finisce con le lezioni non e' un problema; D5). Mai i mezzi ipotetici (`ipotetico`, non ancora in flotta). Mai
indovinato: una targa che e' su piu' mezzi del pacchetto non si riconosce (una targa vera e' unica: uno dei due dati e' sbagliato, D6). Il
mezzo riconosciuto (il suo codice) va nella copia della scheda nel registro, insieme al testo scritto; non trovato, di un'altra azienda
senza prestito, su piu' mezzi, o una cella che comincia con una targa e ha altro dopo: l'avviso K-CTR-180 e la scheda si legge con il mezzo
"non riconosciuto". Un prestito che copre solo una parte dei giorni di servizio: il mezzo si riconosce, con l'avviso (variante 3). Il mezzo
non ferma mai una scheda. **Non e' il mezzo del turno**: servizio, gruppo, corsa e calendario non cambiano, e nemmeno i turni; lo usa
K-CTR-171 (le condizioni con i posti, sotto e in controlli.md) e lo useranno i posti liberi (K-028). Dato comune, come la targa in
mezzi.json.

**Il modello** (scelta A dell'arbitro): tre fogli (dal K-023 un quarto, facoltativo), la prima riga di ognuno sono i titoli.
- **Schede**: una riga per scheda, con tutti i campi dell'intestazione e del piede: Nr (es. "4000123 / 3"), ID (es. un uuid), verso
  e momento, scuole (piu' di una con il separatore delle scuole: codici esterni delle scuole), attivazione e disattivazione, una X
  sotto ogni giorno, Totali alunni, le caselle "Servizio Individualizzato" e "Attrezzato" (X o vuote), Tot Giorni, Tot Km Carico,
  Tot Km Vuoto, Calendario (es. SCOLASTICO, MATERNA), Cadenza (es. Sempre), Scheda nuova / Modifica e, con un profilo alla versione 3
  che la nomina, Disabili (il numero, sopra); con un profilo alla versione 4 che la nomina, Mezzo (solo la targa, sopra). La dichiarazione firmata in fondo alla scheda non si copia: sono dati personali del
  titolare.
- **Fermate**: una riga per riga della scheda, nell'ordine: Nr (quello della scheda), orario, punto di raccolta, casa, St. Car.,
  St. Scar., km pieno, km vuoto, accompagnatore.
- **Date**: solo per le cadenze a date elencate, una riga per data: Nr, data.
- **Interruzioni** (K-023, solo con un profilo alla versione 2 che nomina il foglio): una riga per periodo in cui il servizio non si fa
  (in fondo alla scheda, "Interruzioni:"): Nr, Dal, Al, i due giorni compresi (un giorno solo: Dal uguale ad Al), scritti come le
  altre date. Il foglio puo' mancare (nessuna interruzione), come quello delle date. Un'interruzione deve stare dentro il periodo della
  scheda (attivazione, disattivazione), non sovrapporsi a un'altra e non contenere una data elencata: altrimenti la scheda si ferma
  (K-CTR-160, varianti 43 ... 46); il programma non ne corregge nessuna.
Il Nr lega le righe dei fogli; si confronta senza badare agli spazi intorno alla barra ("4000123/3" = "4000123 / 3"). Le
celle vuote di St. Car. e St. Scar. valgono 0 (sulle schede ci sono righe con la sola salita); una cella dei km vuota vuol dire
"non scritto", **mai 0** (0,0 scritto e' zero). Date e orari si scrivono come sulla scheda: un testo (con i separatori del profilo)
oppure come Excel li trasforma da solo (numeri di data e di orario di Excel, nel sistema del file: 1900, o 1904 se la cartella di
lavoro lo dice). Il modello vuoto non sta nel deposito (nessun file .xlsx): questa pagina basta per prepararlo.

**Punto di raccolta.** Si cerca, in quest'ordine: tra le scuole (codice esterno `tipo_scuola` del profilo: e' il luogo della
scuola), tra i codici esterni dei luoghi pubblici (`tipo_fermata`), per nome o nome alternativo tra tutti i luoghi pubblici
(ricerca dei luoghi, sotto). Sconosciuto o ambiguo: la scheda si ferma. **La casa di un utente** (es. un servizio
individualizzato) non si scrive mai con l'indirizzo: nella colonna "casa", al posto del punto di raccolta, si scrive un **codice di
luogo privato porta a porta** scelto da chi copia, che non contiene mai nomi o indirizzi (es. `PAP-001`). Se il codice c'e' gia'
nel pacchetto ed e' una casa porta a porta si usa quella (andata e ritorno della stessa persona = la stessa casa); se non c'e' il
programma crea il luogo privato senza nome, indirizzo e posizione (li attacchera' il mandato del legame con le persone); un codice
che e' un luogo pubblico o un ricovero ferma la scheda. Mai una casa come luogo comune; un punto di raccolta non si cerca mai tra
le case.

**L'accompagnatore** (l'assistente a bordo, D2): sulla scheda la parola ACCOMPAGNATORE e' scritta dentro il punto di raccolta
della riga dove sale (di solito la scuola dell'infanzia, con St. Car. 1) e di quella dove scende ("... + ACCOMPAGNATORE", con
St. Scar. = i bambini + l'accompagnatore); i Totali alunni lo contano. Nel modello il punto di raccolta si scrive **senza** la
parola, e nella colonna "accompagnatore" una parola del profilo per "sale" o "scende"; i numeri si copiano come sulla scheda.

### schede_servizi.json

(K-021) Il **registro delle schede** lette con `kzero leggi-schede`: per ogni scheda (riconosciuta dall'**ID** del committente,
mai dal Nr) le **versioni**, ognuna con la copia della scheda letta, da quando a quando vale, la presa in carico, il riferimento,
come e' stata scelta la data, e i codici degli elementi del pacchetto fatti da quella versione. Lo scrivono solo `kzero
leggi-schede` e `kzero togli-scheda`, sempre all'ultima versione (contiene le altre). Schemi:
[docs/schema/schede_servizi.v4.schema.json](schema/schede_servizi.v4.schema.json) (versione attuale, K-026: il mezzo della scheda nella
copia, dato comune),
[docs/schema/schede_servizi.v3.schema.json](schema/schede_servizi.v3.schema.json) (versione 3, ancora letta, K-024: il tipo scelto e il
numero dei disabili nella copia della scheda, dati particolari),
[docs/schema/schede_servizi.v2.schema.json](schema/schede_servizi.v2.schema.json) (versione 2, ancora letta, K-023: le interruzioni
nella copia della scheda) e [docs/schema/schede_servizi.v1.schema.json](schema/schede_servizi.v1.schema.json) (versione 1, ancora
letta: nessuna interruzione). I registri alla 1 e alla 2 si leggono come prima (le versioni non hanno il tipo ne' il numero); quelli
fino alla 3 non hanno il mezzo (non scritto).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `schede[].codice` | si' | comune | Codice K-Zero della scheda, dal Nr della prima versione (es. `SCH-4000123-3`) |
| `schede[].id` | si' | comune | L'ID della scheda del committente: due schede con ID diversi non si uniscono mai |
| `schede[].committente`, `profilo`, `contratto` | si' | comune | Il committente, il profilo della prima lettura (K-025: non cambia con le versioni dopo), il contratto dei servizi |
| `schede[].versioni[].numero` | si' | comune | 1, 2, ... (riconosce la versione anche nella cassaforte) |
| `schede[].versioni[].dal`, `al` | si' | comune | Dove la versione vale in K-Zero: dalla data scelta alla disattivazione, o al giorno prima della versione dopo |
| `schede[].versioni[].al_prima` | no | comune | Se questa versione ha accorciato quella di prima: la fine che aveva (per `kzero togli-scheda`) |
| `schede[].versioni[].tolte[]` | no | comune | Le versioni che questa ha tolto (cominciavano dalla sua data in poi) |
| `schede[].versioni[].presa_in_carico`, `riferimento` | si' | comune | La data `--data` e il `--riferimento` della lettura |
| `schede[].versioni[].scelta` | si' | comune | `modo` (`attivazione`, `presa_in_carico`, `data`) e `da` (`nessuna`, `file` = `--validita`, `scheda` = `--validita-scheda`) |
| `schede[].versioni[].elementi` | si' | comune | Codici di `servizio`, `gruppo`, `corsa`, `calendario` fatti dalla versione |
| `schede[].versioni[].scheda` | si' | comune | La copia letta: `nr`, `servizio` (verso e momento) e `verso`, `scuole[]`, `attivazione`, `disattivazione`, `giorni[]`, `totali_alunni`, `tot_giorni`, `tot_km_carico`, `tot_km_vuoto`, `calendario` (la parola) e `calendario_base` (il calendario del pacchetto), `cadenza` e `forma_cadenza`, `nuova_modifica`, `fermate[]` (`orario`, `luogo`, `riconosciuto`, `salgono`, `scendono`, `km_pieni`, `km_vuoti`, `accompagnatore`), `date[]` e, dalla versione 2, `interruzioni[]` (`dal`, `al`, in ordine) |
| `...scheda.individualizzato`, `...scheda.attrezzato` | no | particolare | Le due caselle della scheda (come la pedana obbligatoria e `individualizzato` del servizio) |
| `...scheda.disabili` | no | particolare | Versione 3 (K-024): il numero dei disabili a bordo, se la scheda lo scrive (manca = non scritto) |
| `...scheda.tipo` | no | particolare | Versione 3 (K-024): il tipo scelto per la scheda, quello che la versione ha dato al servizio e al gruppo: `tipo`, `tipo_descrizione`, `tipo_gruppo`, `tipo_gruppo_descrizione`, `da` (`profilo` o `regola`) e `regola` (il codice). Manca nelle versioni scritte prima del K-024 |
| `...scheda.mezzo` | no | comune | Versione 4 (K-026): il mezzo della scheda: `scritto` (la cella come sul file, la targa), `codice` (il mezzo riconosciuto; manca = non riconosciuto) e `aggiunte[]` (le letture che l'hanno aggiunto alla copia di una scheda uguale: `data`, `riferimento`, `cosa` = `testo`, `codice` o `testo_e_codice`, e `codice_prima`, il mezzo di prima che non c'era piu' nel pacchetto). Manca = non scritto |
| `tolte[]` | no | comune | Le versioni tolte con `kzero togli-scheda`: `scheda`, `id`, `versioni[]`, `riferimento`, `data`; i loro numeri non si danno piu' |

**Come una scheda diventa servizio, gruppo, corsa e calendario** (una versione = un servizio, un gruppo, una corsa, un calendario):
- **servizio**: tipo scelto per la scheda (dal profilo o da una sua regola, K-024) e liberta' oraria dal profilo, contratto da
  `--contratto`, il calendario della versione,
  `regole.pedana_obbligatoria: true` se Attrezzato, `individualizzato: true` se la casella e' segnata (versione 4 di
  servizi.json), nome = Nr e verso e momento; codici esterni (sistema del profilo): l'ID (tipo scheda), il Nr (tipo nr) e il
  numero prima della barra (tipo servizio);
- **gruppo** (uno solo, D3): tipo del gruppo scelto per la scheda (come il servizio), verso dal testo di verso e momento, `conteggi: esatti`, le fermate con salgono e
  scendono come sulla scheda **meno l'accompagnatore** sulle righe dove sale o scende (lo dice la colonna, mai indovinato),
  `assistente_richiesto` se c'e' l'accompagnatore. **Un luogo una volta sola** (K-022): una scheda con due giri passa due volte dallo
  stesso luogo (es. la scuola dell'infanzia a meta', con le discese del primo giro, e alla fine); nella domanda le persone dei due
  passaggi si sommano in una voce sola (nell'ordine del primo passaggio), mentre la corsa tiene i due passaggi. Con una scuola sola il gruppo ha la sua `scuola`; con piu' scuole il gruppo
  **non ha scuola**: le salite non sono divise per scuola sulla scheda e il programma non le divide mai indovinando; le discese a
  ogni scuola (o le salite, al ritorno) restano vere, ognuna al luogo della sua scuola;
- **corsa**: un passaggio per riga, nell'ordine, con l'orario, le persone del gruppo, l'assistente (`sale` / `scende`) e i km
  scritti su quella riga; `km_totali` = Tot Km Carico e Tot Km Vuoto del piede. **In una corsa fatta da una scheda i km di un
  passaggio coprono il tratto dal passaggio prima che ha dei km** (sulle schede i km sono scritti solo su alcune righe), non
  solo dal passaggio subito prima: per questo i totali della corsa sono sempre quelli del piede, e nessun calcolo legge i km dei
  passaggi come km di un tratto. Un pezzo della corsa in un turno sa i suoi km solo se i suoi capi hanno dei km (o sono i capi della
  corsa); altrimenti (K-022) in `kzero giornata` i km del pezzo e dei suoi passaggi sono "non noti" (null nel JSON, versione 6), mai 0,
  e i totali del turno e della giornata sono la somma dei km noti, "almeno", con quanti pezzi non sono contati (avviso K-CTR-172);
- **calendario**: base = il calendario del pacchetto con il codice esterno della parola della scheda (es. SCOLASTICO, MATERNA;
  `tipo_calendario` del profilo), periodo = da quando vale la versione alla sua fine, giorni = quelli con la X (cadenza a giorni
  segnati), oppure nessun giorno e le date una per una (`date_aggiunte`, cadenza a date elencate: il programma non ricava mai un
  ritmo); dal K-023 le **interruzioni** della scheda sono **sospensioni** (motivo "Interruzione della scheda"), **tagliate al periodo
  della versione**: un'interruzione a cavallo di due versioni va per meta' in ognuna, una tutta fuori dal periodo non c'e' (resta nella
  copia della scheda). Tot Giorni (K-CTR-163) si confronta con i giorni del calendario con le interruzioni, contati come insieme di
  giorni (un giorno di interruzione che non e' gia' un giorno di servizio non si toglie due volte);
- codici (D9): `S-`, `G-`, `C-`, `CAL-` seguiti dal Nr con i caratteri non ammessi nei codici cambiati in "-" (es. `S-4000123-3`),
  dalla seconda versione `-V2`, `-V3`...; un codice gia' usato da un altro elemento si salta al numero dopo, mai sovrascritto.

**Coincidenze** (K-023, punto di trasbordo). Un servizio per un disabile puo' andare con il mezzo A dalla casa al punto Y, dove la
persona scende e sale sul mezzo B, che la porta alla scuola o al centro. La scheda di A ha nell'intestazione la scuola (il centro) di
arrivo, ma la sua ultima riga e' Y. Una scuola dell'intestazione senza la sua riga ferma la scheda (K-CTR-160 variante 32), **tranne**
quando tutte e tre queste cose sono vere: a. la scheda ha **una scuola sola** nell'intestazione; b. la corsa **finisce** (andata) o
**comincia** (ritorno) in un **punto di trasbordo autorizzato** (un luogo pubblico con il blocco `trasbordo`, come per i trasbordi
scritti: un luogo `punto_trasbordo` lo ha sempre; anche autorizzato solo a voce), non solo in mezzo alla corsa; c. li' **scende**
(andata) o **sale** (ritorno) almeno una persona, accompagnatore escluso. Allora la scheda si legge con l'avviso K-CTR-176 (scuola e
punto di trasbordo; varianti 2 e 3 se il punto e' autorizzato solo a voce) e il **gruppo tiene la sua scuola**: e' la meta della
persona, ed e' quello che lega la casa a un luogo sensibile (la corsa A non passa dal centro). Domanda e corsa sono quelle delle righe;
la corsa non ha `trasbordi` (la meta' di B non si sa). La scheda di B (Y come riga in mezzo, la persona sale li') si legge come ogni
altra. **Il legame A -> B** (stessa persona; B passa da Y dopo A) **non c'e' ancora**: lo fara' il confronto tra l'elenco e le schede;
fino ad allora va visto a mano (DECISIONI.md, K-023).

**Validita'** (regola di ALP): attivazione uguale o dopo `--data` (la presa in carico) = vale dall'attivazione; attivazione prima di
`--data` = il programma non sceglie: senza una scelta la scheda si ferma e l'uscita elenca le scelte (`attivazione`,
`presa-in-carico`, o una data). La scelta si scrive nei parametri, non nel file: `--validita` per tutte le schede del file che ne
hanno bisogno (la prima volta, con le schede da settembre, `--validita attivazione` una volta sola) e `--validita-scheda
"NR=valore"` per una scheda (vince su `--validita`). Una data scritta prima dell'attivazione ferma la scheda. La scelta resta nel
registro. Dal K-025 una voce di `--validita-scheda` con un Nr che non e' nel foglio delle schede del file e' un errore (K-ERR-056, prima
della password: niente letto), perche' una scelta con il Nr scritto male non si perda in silenzio; per una scheda uguale all'ultima
versione la scelta non serve (sotto, "Versioni"), e l'uscita lo dice.

**Rileggere il file intero** (K-025). Il committente manda ogni volta il file intero, con le schede cambiate e quelle uguali: rileggerlo
e' normale. Per ogni scheda, nell'ordine: 1. gli errori della riga (la scheda si ferma, come sempre: anche una scheda uguale, se oggi non
si legge piu', es. un punto di trasbordo che non e' piu' autorizzato); 2. lo stesso ID con un altro contratto o committente (si ferma); 3.
**lo stesso ID con il contenuto uguale all'ultima versione** (come sotto: la parola nuova/modifica non conta, il tipo e il numero dei
disabili si', K-024; il mezzo si', K-026) = **uguale, prima di tutto quello che dipende dalla data**: nessuna scelta della data serve
(niente K-CTR-162, mai ferma perche' gia' finita o per la data scelta), nessun avviso della lettura (K-CTR-163, 164, 165, 166, 176, 177,
180: quelli che descrivono il pacchetto li da' `kzero controlla`, su ogni versione), niente scritto, tranne il mezzo della scheda che
manca alla copia (sotto); una scelta `--validita-scheda` per lei non serve e l'uscita lo dice;
4. solo per le schede nuove e per quelle cambiate, tutto il resto (scelta della data, avvisi, versione nuova). Il riepilogo dice quante
sono le uguali e dove guardare i loro avvisi. Una scheda uguale a una **versione di prima, non all'ultima**, non e' uguale: tornare
com'era e' un cambio vero (versione nuova), con l'avviso K-CTR-179 (forse il file e' vecchio: rileggere quello giusto prima di scrivere).

**Il mezzo aggiunto a una scheda uguale** (K-026, D1 dell'arbitro). Senza questa regola il mezzo non entrerebbe mai nelle schede gia'
lette: chi aggiunge la colonna al profilo e rilegge lo stesso file avrebbe solo schede "uguali" (il mezzo "non scritto" da una parte non si
confronta), e lo stesso con un mezzo aggiunto al pacchetto dopo la lettura. Per questo una scheda uguale all'ultima versione la cui copia
**non ha il mezzo** (non scritto) **o lo ha senza un mezzo riconosciuto** (o con un mezzo che non c'e' piu' nel pacchetto), e che nel file
ha una targa, resta "uguale" (niente versione nuova, niente scelta della data, nessun elemento rifatto), ma con `--scrivi` la copia
dell'**ultima versione** (solo quella: il file descrive solo l'ultima) prende **quello che le manca**: il testo scritto, se non lo aveva, e
il codice del mezzo, se ora si riconosce (con il periodo di quella versione). **Mai un testo scritto diverso** da quello della copia:
quello non e' uguale, e' una versione nuova. Il completamento resta scritto nella copia (`mezzo.aggiunte[]`: la data `--data` e il
`--riferimento` della lettura, e cosa ha aggiunto). L'uscita lo dice (la scheda "uguale" con il mezzo aggiunto, e quante sono), e per
queste schede da' gli avvisi del mezzo (K-CTR-180) e K-CTR-171 (il mezzo nuovo puo' cambiarlo). Lo stesso file riletto una seconda volta
con lo stesso pacchetto non aggiunge piu' niente.

**Versioni.** Lo stesso ID gia' nel registro = **versione nuova** della stessa scheda: vale dalla data scelta; la versione che vale il
giorno prima finisce il giorno prima, quelle che cominciano dalla data scelta in poi si tolgono; **i giorni prima della data scelta
non cambiano mai**. La data scelta puo' essere anche prima della presa in carico (D4, scelta B: il committente puo' dire che una
modifica arrivata il 15/11 vale dal 10/11), mai di base: l'uscita dice quante giornate prima della presa in carico cambiano e quali
versioni si tolgono. Contenuto uguale all'ultima versione (la parola nuova/modifica non conta): niente da fare, prima di ogni scelta
della data (K-025, sopra). Dal K-024 **il tipo scelto
fa parte della versione** (D4): la stessa scheda che con le regole del profilo prende un altro tipo e' una versione nuova, con le stesse
regole (la data la sceglie l'utente, i giorni prima non cambiano); per una versione scritta prima del K-024, che non ha il tipo nel
registro, il tipo e' quello del suo servizio nel pacchetto, e senza il servizio non si confronta. Un profilo di oggi e lo stesso file
danno "uguale" come prima. **Il numero dei disabili** (D6) fa una versione nuova solo se cambia tra due numeri scritti: "non scritto" da
una parte (una versione di prima senza la colonna, o la cella vuota) non si confronta, cosi' chi aggiunge la colonna al profilo e rilegge
lo stesso file non rifa' tutte le schede. **Il mezzo della scheda** (K-026, D2) fa una versione nuova solo se cambia il testo
normalizzato (la targa senza spazi, trattini, punteggiatura e maiuscole) tra due celle scritte: "non scritto" da una parte non si confronta
(chi aggiunge la colonna e rilegge lo stesso file non rifa' le schede: il mezzo si aggiunge alla copia, sopra), e un mezzo aggiunto al
pacchetto dopo non fa una versione nuova. Una cella svuotata dopo non toglie il mezzo dalla copia; una versione nuova fatta per altro con la
cella vuota ha la copia senza il mezzo (come il numero dei disabili). **Una versione senza
giorni non si scrive** (K-023): se la versione nuova non avrebbe nessun giorno di servizio dalla data scelta (calendario della scheda,
interruzioni comprese), o se la versione di prima, accorciata al giorno prima, resterebbe senza giorni, la scheda si ferma (K-CTR-160
variante 47) e l'utente sceglie un'altra data o toglie prima la versione di prima; il programma non toglie niente da solo. L'uscita dice cosa
cambia: Nr, verso e momento, scuole, fermate (luoghi e ordine), orari, numeri, km, totali, date e giorni, interruzioni (K-023),
calendario, cadenza, il mezzo (K-026: il testo scritto, con il mezzo riconosciuto) e le caselle, il tipo e il numero dei disabili (K-024;
solo con i dati particolari). Mai unire schede con ID diversi.

**Togliere una scheda scritta per errore**: `kzero togli-scheda <pacchetto> --scheda <codice o ID> --riferimento "..." --data
AAAA-MM-GG --utente U [--tutte] [--scrivi <pacchetto>]` toglie l'ultima versione (servizio, gruppo, corsa, calendario) e rida' alla
versione di prima la fine che aveva; se era l'unica, la scheda sparisce dal registro; con `--tutte`, tutte le versioni. Non si
toglie (errore) una versione che ha tolto altre versioni (solo con `--tutte`), ne' una corsa usata da un turno o da un blocco.

### stradari.json

(K-027) Lo **stradario** di un'azienda: per ogni via il punto di raccolta degli utenti che abitano li'. E' una delle fonti della proposta
dei punti (sopra, "Punti degli utenti", in elenco_utenti.json). Tutti dati comuni: vie e luoghi pubblici, nessun nome di persona. Non ha
anno: il pacchetto dell'anno dopo parte dallo stesso file (lo stradario dell'anno prima e' questo; ricavarlo dai punti dell'anno prima vorrebbe
le case degli utenti di allora). Si scrive a mano, come gli altri file comuni. Schema:
[docs/schema/stradari.v1.schema.json](schema/stradari.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `stradari[].azienda` | si' | comune | L'azienda dello stradario (uno per azienda: K-CTR-190) |
| `stradari[].righe[].comune`, `frazione`, `via` | si' (la frazione no) | comune | La via, come nella casa degli utenti dell'elenco; la frazione conta solo se la casa la scrive |
| `stradari[].righe[].civici` | no | comune | `dal`, `al` e `lato` (`pari`, `dispari`, `tutti`): i numeri civici della riga (il numero iniziale del civico: "21/C" = 21) |
| `stradari[].righe[].scuola` o `grado` | no | comune | Solo per gli utenti di quella scuola, o di una scuola di quel grado (es. l'infanzia ha punti in piu'); mai tutti e due (K-CTR-190) |
| `stradari[].righe[].punto` | si' | comune | Il punto di raccolta: un luogo pubblico |
| `stradari[].righe[].nota` | no | comune | Note |

La casa si confronta come i nomi dei luoghi (senza maiuscole, accenti, punteggiatura): nessuna abbreviazione si indovina ("V. Roma" non e' "Via
Roma"). **Vince la riga piu' precisa**: prima la scuola, poi il grado, poi tutte; a pari livello con i civici prima che senza. Piu' righe al
livello che vince = piu' candidati (nessuna scelta).

### giri.json

(K-028) Le **decisioni dell'azienda sui giri** delle schede del committente: i **limiti dei posti** e le **scelte** per i giri oltre il
limite o oltre i posti del mezzo. Le scrivono `kzero limite-posti` e `kzero scelta-giro`, lanciati da una persona: **mai una scelta
automatica**; la scheda e il registro delle schede non cambiano mai. Tutti dati comuni. Facoltativo: senza, valgono i posti del mezzo della
scheda e nessun giro e' deciso. Schema: [docs/schema/giri.v1.schema.json](schema/giri.v1.schema.json).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `limiti[].mezzo`, `servizio`, `giro` | uno solo | comune | Per chi vale il limite: un mezzo (il valore di partenza per ogni scheda con quel mezzo della scheda); un servizio del committente (`committente` e `numero`, il Nr prima della barra: tutte le sue schede, anche quelle del periodo dopo con un altro ID, tutti i giri: D1); un giro (sotto) |
| `limiti[].posti` | si' | comune | I posti occupati al massimo (da 1 a 999), accompagnatore e altre schede compresi; mai sopra i posti del mezzo, a sedere e in piedi (K-CTR-197) |
| `limiti[].dal`, `al` | si' (`al` no) | comune | Il periodo; per la stessa cosa i periodi non si sovrappongono (K-CTR-197) |
| `limiti[].riferimento`, `data`, `nota` | si' (la nota no) | comune | Il riferimento della decisione, la data scritta dall'utente di K-Zero, il perche' |
| `scelte[].giro` | si' | comune | Il giro (sotto) |
| `scelte[].strada` | si' | comune | `secondo_giro`, `mezzo_piu_grande` (con `mezzo` facoltativo: un mezzo dell'azienda o in prestito a lei, non ipotetico, con abbastanza posti), `salgono_tutti` (per ora salgono tutti: mai oltre i posti del mezzo) |
| `scelte[].dal`, `al`, `riferimento`, `data`, `utente` | si' (`al` no) | comune | Il periodo, il riferimento, la data scritta e l'utente di K-Zero che l'ha scritta (il codice: D4) |
| `...giro` | | comune | `scheda` (l'ID del committente, mai il Nr; dal K-029 anche il codice di una scheda della ditta), `giro` (da 1), `versione` (quella su cui e' stato scritto) e `giri` (quanti giri aveva): in un'altra versione e' lo stesso giro solo con lo stesso numero di giri, altrimenti un avviso (K-CTR-198) e **mai riagganciato** (come il passaggio dei punti del K-027) |

**Chi vince**: giorno per giorno il limite piu' preciso, giro, poi servizio, poi mezzo (come chi fa un turno); a pari livello il piu' basso.
Senza limite valgono i posti del mezzo. La capienza di un giro e' il limite, mai oltre i posti ammessi quel giro (a sedere, piu' in piedi
solo se ammessi).

**Posti liberi per giro** (K-028). Per ogni scheda, versione, giro, giorno della settimana e periodo (`kzero controlla`, e il resoconto
`kzero posti-liberi`, uscita [posti_liberi versione 1](schema/posti_liberi.v1.schema.json); i due comandi che scrivono: [decisione_giro
versione 1](schema/decisione_giro.v1.schema.json)):
1. **il giro** (P1). Una riga di scuola e' una riga in una scuola dell'intestazione; alunni = St. Car. e St. Scar. senza l'accompagnatore.
   All'andata un giro finisce alla riga di scuola dove scendono alunni, se dopo salgono altri alunni (con piu' righe di scuola di fila senza
   salite in mezzo, all'ultima; se nella stessa riga salgono anche alunni, sono del giro dopo); al ritorno un giro comincia alla riga di scuola
   dove salgono alunni, se prima ne sono scesi (con piu' righe di fila, alla prima). Il giro e' il tempo tra due confini: il tratto che parte
   dalla scuola e' gia' del giro dopo, e **chi resta a bordo** (l'accompagnatore, chi va piu' avanti, chi viene da altre schede) **occupa posti
   anche li'**: mai "a bordo 0 = giro finito". Le discese in luoghi che non sono righe di scuola non chiudono il giro. Numerati per versione.
   Numeri che non tornano: un giro solo, a bordo i Totali alunni (K-CTR-191);
2. **a bordo** = il massimo sui tratti del giro, accompagnatore compreso: **secondo la scheda** (i suoi numeri) e **secondo i punti** (gli
   utenti contati dal K-027 quel giorno, dal loro passaggio alla riga della loro scuola o al contrario; le persone diverse su ogni tratto: una
   doppia sullo stesso giro e' un posto, su giri diversi conta in ognuno; senza la riga della scuola fino alla fine o dall'inizio), piu' **da
   altre schede**: le schede con lo stesso mezzo riconosciuto che girano lo stesso giorno con tratti che si sovrappongono nel tempo, e la
   **coincidenza** del K-023 non contata dalla scheda che prosegue (correzione dell'arbitro a P4, K-CTR-200; dal K-042 senza le persone della
   catena, contate sulla scheda B dal loro legame: la regola contro il doppio, in "La catena A -> B"). Separati: attivi, sospesi
   sbloccati, doppie, accompagnatore, da altre schede. Le schede della stessa azienda sovrapposte senza mezzo riconosciuto: "a bordo forse
   incompleto" (K-CTR-193);
3. **i posti** del mezzo della scheda (riconosciuto nella copia e ancora nel pacchetto, come K-CTR-171), con `fits()`; senza: "non
   calcolabili" (K-CTR-192), mai un numero inventato. Le carrozzine non sono contate (K-CTR-199);
4. **liberi** = capienza - a bordo (sotto 0 come sono), secondo la scheda e secondo i punti; **per la Provincia il piu' prudente** (meno
   liberi), con il perche'; "di cui in piedi" separati (D3);
5. **lo stato**: `grave` (chi ha diritto - il piu' prudente senza sbloccati e doppie - e' oltre i posti del mezzo, K-CTR-195),
   `da_decidere` (oltre il limite, K-CTR-194; o, con gli sbloccati e le doppie, K-CTR-196: salgono solo sugli avanzi), `deciso` (c'e' una
   scelta), `dentro`, `non_calcolabili`. "Per ora salgono tutti" non vale oltre i posti del mezzo.
I giorni della settimana con lo stesso risultato e le stesse settimane stanno in una riga sola (D9).

**I problemi sui dati particolari** (K-043, punto 0 b). I problemi del resoconto dei posti, di `kzero limite-posti`, di `kzero
scelta-giro` e delle scritture delle schede della ditta si mostrano con la regola di `kzero controlla` (src/api/problemi_mostrati.hpp):
senza `--includi-dati-particolari` quelli che rivelano dati particolari (K-CTR-199, le varianti particolari di K-CTR-171, K-CTR-249) si
contano soltanto (`problemi_riservati`); quelli che richiedono un permesso che l'utente non ha non si calcolano e il comando lo dice nella
riga "Non verificato" (`non_verificato`), fissa per comando: i controlli che il comando dichiara, mai ricavati dai problemi trovati.
Uscite: [posti_liberi versione 4](schema/posti_liberi.v4.schema.json) (anche il numero dei disabili e le persone delle schede utente
legate, sotto), [decisione_giro versione 2](schema/decisione_giro.v2.schema.json) e [scheda_ditta versione
2](schema/scheda_ditta.v2.schema.json); la versione 3 di posti_liberi e le versioni 1 delle altre due tra quelle non piu' prodotte.

**Il numero dei disabili contro le schede utente legate** (K-043, K-CTR-249). Per ogni versione di scheda servizio (del committente, o della
ditta quando conta) il numero della voce "Disabili:" (N, dato particolare; non scritto = nessun confronto, mai 0) si confronta con le persone
delle schede utente legate alla versione, la fonte vera. I giorni che contano sono quelli in cui la versione gira (con i conti delle schede
della ditta) **e** in cui e' in vigore almeno una versione di scheda utente dello stesso committente e della stessa azienda del contratto (il
primo anno d'uso: prima delle schede utente nessun conto). Due misure, sempre di tutto il periodo del pacchetto, mai del periodo chiesto, e
mai da N o dall'utente (dati comuni):
- **TUTTE** (`persone_schede_utente`): le persone diverse legate alla versione in almeno un giorno (una persona con due schede o unita a
  un'altra conta una volta; i giorni "da decidere" e quelli bloccati contano; sulla B della catena quando la parte B vale; sulla A anche con
  un'altra ditta dopo il trasbordo);
- **INSIEME** (`persone_schede_utente_insieme`): per ogni persona il periodo dal primo all'ultimo giorno in cui e' legata alla versione;
  INSIEME e' il massimo, giorno per giorno, dei periodi che si sovrappongono.
Esempi (inventati): P il lunedi' e Q il giovedi' tutto l'anno: TUTTE 2, INSIEME 2 (la scheda che scrive 2 ha ragione); P fino a mercoledi'
16/09 e Q da giovedi' 17/09: TUTTE 2, INSIEME 1 (la scheda che scrive 1 ha ragione). Variante 0: N piu' di TUTTE (forse manca un legame o una
scheda utente); variante 1: N meno di INSIEME, anche 0, dal primo giorno in cui INSIEME e' raggiunto (forse la scheda e' vecchia o un legame
e' sbagliato). Un avviso per versione, mai i codici delle persone; solo in `kzero controlla` e nei problemi di `kzero posti-liberi`. Nel
resoconto di `kzero posti-liberi` una riga per versione, sotto l'intestazione: con `--includi-dati-particolari` "Disabili sulla scheda: N."
(o "non scritto") e le persone ("Persone delle schede utente legate: X (insieme al massimo Y)."; "nessuna" con le schede utente e nessun
legame; "Nessuna scheda utente di questo committente nei giorni della scheda: nessun confronto." senza conti); senza, solo le persone, e solo
se ce n'e' almeno una (la parola "disabili" mai). In JSON (versione 4) `disabili_scritti` (null se non scritto, "riservato" senza
`--includi-dati-particolari`), `persone_schede_utente` e `persone_schede_utente_insieme` (null senza conti).

### schede_ditta.json

(K-029) Le **schede della ditta**: la ditta scrive a mano le sue schede, per proporle al committente o perche' il committente (un privato, un
comune, una scuola) non manda schede. Ogni committente lavora in modo diverso (firme, mail, telefono, moduli, niente): K-Zero non suppone
nessuno di questi modi, e **decide sempre l'utente, a mano, con la data, il riferimento e il suo codice**. Lo scrivono solo i comandi
(`kzero nuova-scheda-ditta`, `cambia-scheda-ditta`, `stato-scheda-ditta`, `lega-scheda-ditta`, `quale-vale`, `togli-scheda-ditta`, sotto);
facoltativo. Schema: [docs/schema/schede_ditta.v1.schema.json](schema/schede_ditta.v1.schema.json). Il registro del committente
(`schede_servizi.json`) non lo scrive mai nessun comando della ditta, e la lettura delle schede del committente non tocca mai le schede della
ditta.

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `ultimo_numero` | si' | comune | Il numero dell'ultimo codice dato (`SD-000001` = 1): i codici non si riusano mai |
| `schede[].codice` | si' | comune | `SD-000001`, dato dal programma in ordine. Fa anche da **ID** della scheda nei punti degli utenti (`regole[].scheda`) e nei giri (`giri.json`): una scheda del committente con l'ID uguale si ferma nella lettura (K-CTR-160 variante 51), e in `kzero controlla` e' un errore (K-CTR-202) |
| `schede[].nome` | no | comune | Un nome scelto dall'utente (testo comune, senza nomi di persone: entra nell'avviso sui nomi liberi) |
| `schede[].contratto` | si' | comune | Il contratto, come per ogni servizio: il committente (un ente o un privato) e l'azienda vengono da li'. Il modello dei servizi e dei contratti non cambia |
| `schede[].origine` | no | comune | Copiata da: `da` (`committente` o `ditta`), `scheda`, `id` (del committente), `versione`, la data, il riferimento e l'utente. **Un fatto, non un legame** |
| `schede[].legami[]` | no | comune | Le schede del committente di cui prende il posto (sotto): `scheda` (l'ID), `dal` e `al` (scritto o tolto su una scheda gia' accettata), `versione_nota`, la data, il riferimento, l'utente |
| `schede[].scelte[]` | no | comune | Quale vale tra due schede legate negli stessi giorni (sotto): `scheda` (l'ID), `dal`, `vale` (`ditta` o `committente`), `versione_nota`, la data, il riferimento, l'utente |
| `schede[].versioni[].numero`, `da_versione` | si' (`da_versione` no) | comune | Il numero (mai ridato, anche dopo un togli) e, per una versione aperta dopo un'altra, di quale e' la copia |
| `...versioni[].stati[]` | si' | comune | La storia degli stati, in ordine (la prima e' la bozza): `stato`, `data` (scritta dall'utente di K-Zero), `riferimento`, `utente`, `come` (mandata, accettata, respinta: testo libero, es. "mail", "documento firmato", "a voce"), `vale_dal` (accettata) |
| `...stati[].a_chi` | no | personale | Mandata: a chi (spesso il nome di una persona, D8 dell'arbitro): nella cassaforte |
| `...versioni[].modifiche[]` | no | comune | Le modifiche fatte in bozza: la data, il riferimento, l'utente e **quali** cose sono cambiate (mai i valori; "dati_particolari" per il tipo e le caselle) |
| `...versioni[].dal`, `al`, `al_prima`, `tolte[]`, `sostituita_da` | no | comune | Solo da accettata: i giorni in cui conta (dal giorno da cui vale alla fine, accorciata da una versione accettata dopo), la fine di prima, le versioni accettate che ha tolto dai conti, o da quale versione e' stata tolta |
| `...versioni[].elementi` | no | comune | Solo da accettata: servizio, gruppo, corsa e calendario fatti dalla versione (`S-SD-000001`, `G-`, `C-`, `CAL-`, poi `-V2`...) |
| `...versioni[].scheda` | si' | comune | Il contenuto, con la stessa forma della copia di una scheda del committente (sotto) |
| `...scheda.tipo`, `individualizzato`, `attrezzato`, `disabili` | no | particolare | Come nel registro del committente (K-024) |
| `tolte[]` | no | comune | Le versioni tolte con `kzero togli-scheda-ditta`: `scheda`, `versioni[]`, `riferimento`, `data` |

**La forma della scheda** e' quella della copia di una scheda del committente, senza Nr e senza le parole del profilo: `verso` (andata,
ritorno), `momento` (facoltativo), `scuole` (almeno una scuola o centro, D10), `attivazione` e `disattivazione` (il periodo), `giorni`,
`calendario_base` (il codice del calendario), `forma_cadenza` (`giorni_segnati` o `date_elencate`, con le `date`), `interruzioni`, il
`mezzo` (facoltativo: un mezzo dell'azienda del contratto o in prestito a lei in tutti i giorni del periodo, mai ipotetico; senza mezzo i
posti sono "non calcolabili", K-CTR-192, mai inventati), la `liberta_oraria` del servizio, le `fermate` in ordine (orario, luogo, `riconosciuto`
= `scuola`, `casa` o `luogo`, salgono e scendono con l'accompagnatore compreso, km pieni e vuoti scritti sulla riga, accompagnatore). **I
totali li calcola il programma** (Totali alunni = somma delle salite, km = somma dei km scritti, Tot Giorni = i giorni del calendario). Una
scheda della ditta che non torna **non si scrive**: le stesse regole della lettura delle schede del committente, in una regola sola
(`card_content_fault`): almeno due righe, la riga di ogni scuola (tranne la coincidenza del K-023), orari che non tornano indietro,
l'accompagnatore, nessuno scende se non e' a bordo, alla fine nessuno a bordo, interruzioni e date dentro il periodo, i disabili non piu' delle
persone.

**Come si crea.** `kzero nuova-scheda-ditta <pacchetto> --contratto CT [--copia SCHEDA [--versione N]] --riferimento ... --data ... --utente U
[--scrivi <pacchetto>]`: da zero (tutti i valori sull'ingresso standard), oppure copiando una versione di una scheda del committente o di
un'altra scheda della ditta. La copia e' **indipendente** (cambiarla non tocca mai l'originale) e scrive da dove viene; l'uscita **suggerisce**
il legame con la scheda del committente copiata, ma non lo scrive mai. La versione 1 nasce in **bozza**.

**I valori sull'ingresso standard** (come il K-020: mai come argomenti; una riga per valore, `campo: valore`, al massimo 64 righe di 8.192 byte;
scritti male: K-ERR-050). I codici sono quelli del pacchetto, nessuna parola di un committente: `nome`, `verso: andata|ritorno`, `momento`,
`scuole: SC-A, SC-B`, `periodo: AAAA-MM-GG AAAA-MM-GG`, `cadenza: giorni_segnati|date_elencate`, `giorni: lunedi, martedi`, `date:
AAAA-MM-GG, ...`, `interruzioni: AAAA-MM-GG AAAA-MM-GG; ...` (o `nessuna`), `calendario: CODICE`, `mezzo: CODICE|nessuno`, `liberta:
libera|fissa [minuti]`, `tipo: scolastico / studenti` (con `altro: descrizione`), `individualizzato: si|no`, `attrezzato: si|no`, `disabili:
N|non scritto`, e le fermate intere `fermata: HH:MM / LUOGO [/ sale N] [/ scende N] [/ km N] [/ km vuoti N] [/ accompagnatore sale|scende]`
(il luogo e' un luogo o una scuola). **A pezzi** (`kzero cambia-scheda-ditta`), le fermate indicate come il passaggio dei punti, LUOGO[/VOLTA]
(la volta solo se il luogo c'e' piu' volte), sempre com'erano **prima** del comando: `togli fermata: RIF`, `aggiungi fermata dopo RIF:
<fermata>` (o `prima`), `sposta fermata: RIF dopo|prima RIF`, `orario: RIF HH:MM`, `salgono: RIF N`, `scendono: RIF N`, `km: RIF pieni|vuoti
N|-`, `accompagnatore: RIF sale|scende|nessuno`. Le fermate intere non vanno insieme alle modifiche a pezzi; due righe sulla stessa fermata che si
contraddicono sono un errore (K-ERR-061).

**Gli stati** (`kzero stato-scheda-ditta --stato ...`; ogni passaggio con `--data`, mai prima della data dello stato di prima, `--riferimento`
e l'utente):

| da \ a | mandata | accettata | respinta | ritirata |
|---|---|---|---|---|
| bozza | si' | si' (accordo a voce, committente che non manda schede) | no | si' |
| mandata | no | si' | si' | si' |
| accettata, respinta, ritirata | no | no | no | no |

Mandata: `come: ...` e `a chi: ...` sull'ingresso; accettata: `--dal` (da quando vale, dentro il periodo della scheda; anche prima della data
della decisione, mai di base: l'anteprima dice quante giornate cambiano, D1) e `come: ...`. **Respinta e ritirata sono finali per la
versione, non per la scheda**: dopo si apre una versione nuova della stessa scheda (stesso codice) con `kzero cambia-scheda-ditta`, copia
dell'ultima versione (anche respinta o ritirata) o, con `--versione N`, di un'altra; una copia nuova (un codice nuovo) solo per una scheda
diversa. **Una versione aperta alla volta** (in bozza o mandata). Una versione in **bozza** si cambia; una **mandata** no (e' quello che il
committente ha visto, D2): `kzero cambia-scheda-ditta` la rifiuta e dice i due passi (ritirata, poi una versione nuova). Una scheda
**accettata** cambia o finisce solo con una versione nuova (accettata da un giorno: la versione accettata che vale il giorno prima finisce il
giorno prima, quelle da quel giorno in poi escono dai conti, **i giorni prima non cambiano mai**) o con `kzero togli-scheda-ditta` (scritta per
errore). I passaggi impossibili sono errori (K-ERR-062), mai corretti da soli; `--togli` toglie l'ultimo stato scritto per errore. **Nessuno
stato cambia da solo**: nemmeno quando il committente manda una scheda uguale alla proposta.

**I conti delle schede** (una regola sola, `CardCounting` nel nucleo): per ogni versione di ogni scheda, del committente e della ditta, i
giorni in cui conta. Una versione della ditta conta **solo da accettata**, dal giorno da cui vale alla sua fine; bozza, mandata, respinta,
ritirata **mai** (sono visibili in `kzero schede-ditta` con lo stato). Una versione del committente conta nei giorni in cui vale nel registro,
**meno** quelli in cui una scheda della ditta accettata e legata ne prende il posto. La usano tutti: i punti degli utenti (K-027), i posti (K-028),
i controlli, gli elementi, il riepilogo. Gli **elementi** (servizio, gruppo, corsa, calendario) di una versione della ditta ci sono solo da
accettata; la scheda del committente sostituita tiene i suoi, e nel calendario prende una **sospensione** con il motivo fisso "Sostituita dalla
scheda della ditta SD-..." nei giorni sostituiti (la scheda della ditta fuori per una scelta: "Fuori dai conti: vale la scheda del committente
..."); solo queste sospensioni si riscrivono quando cambiano i conti (K-CTR-170 le confronta). **I turni non cambiano da soli**: la corsa della
ditta e' "corsa senza turno" (K-CTR-080) finche' una persona non la mette in un turno.

**Il legame** (`kzero lega-scheda-ditta --scheda SD --committente SCHEDA [--dal] [--togli]`): "questa scheda della ditta prende il posto di
quella scheda del committente", sempre scritto a mano, **mai indovinato** (ne' dal Nr, ne' dagli orari, ne' dal mezzo): solo con una scheda del
committente dello stesso committente, della stessa azienda e dello stesso verso (D11). **Senza legame la scheda della ditta e' un giro in piu'**
(contano tutte e due; copiata e negli stessi giorni del suo originale: l'avviso K-CTR-203). Uno a piu' (un giro diviso in due schede della ditta):
due schede con il legame alla stessa scheda del committente; piu' a uno (giri uniti): una scheda con piu' legami. Su una scheda in bozza o
mandata il legame vale da quando sara' accettata: **accettarla e' la scelta esplicita** che dal giorno da cui vale prende il posto della scheda
del committente, che **non cambia mai** ed esce dai conti in quei giorni (l'anteprima lo dice, con gli utenti che hanno il punto sulla scheda
che esce: il programma non li sposta). Su una scheda gia' accettata il legame vuole `--dal`. L'uscita mostra le differenze tra le due schede
(fermata per fermata).

**Due schede legate negli stessi giorni** (`kzero quale-vale --scheda SD --committente SCHEDA --dal ...`, `vale: ditta|committente`
sull'ingresso). Ogni scelta esplicita (accettare, legare una scheda accettata, scegliere) ricorda l'ultima versione della scheda del committente
che si conosceva (`versione_nota`). Una versione **nuova** della scheda del committente, letta dopo, che vale in giorni in cui la scheda della
ditta conta: **mai contate tutte e due, mai una scelta automatica**; fino alla scelta resta nei conti quella gia' in vigore, la scheda della
ditta, e l'avviso K-CTR-201 lo dice (anche nell'uscita di `kzero leggi-schede`). "Vale il committente" dal giorno Z toglie dai conti tutta la
scheda della ditta (e tornano le schede del committente di cui prendeva il posto); "vale la ditta" conferma. I giorni prima di Z non cambiano.

**Punti e posti.** I punti degli utenti (K-027) valgono tra l'elenco di un committente e le schede **dello stesso committente** con il contratto
della ditta della tratta: anche quelle della ditta accettate (nessuna regola "solo schede del committente" c'era da togliere: cambia solo che
conta la versione nei conti). Un punto su una scheda non accettata non si scrive (D4: un punto nuovo chiuderebbe quello di prima). I posti (K-028)
con le stesse regole: il limite per servizio del committente vale per una scheda della ditta **attraverso il legame** (le schede di cui prende il
posto sono di quel servizio, D5), e l'uscita lo dice sempre.

**Il riepilogo da copiare** (`kzero riepilogo-scheda <pacchetto> --scheda SCHEDA [--versione N] [--confronta SCHEDA [--versione-confronto N]]
[--dal --al]`, uscita [riepilogo_scheda versione 1](schema/riepilogo_scheda.v1.schema.json)), per una scheda della ditta o del committente:
verso, giorni, periodo, mezzo; le fermate con orario, salgono e scendono; per giro a bordo e posti liberi; stato e legame; con `--confronta` solo
cosa cambia (le fermate allineate per luogo, in ordine: aggiunte, tolte, spostate, orari, numeri, km). Con `--includi-dati-personali` sotto ogni
fermata gli utenti con il punto li' (nome, via, scuola, tratta); per una versione non accettata e legata quelli con il punto nello stesso luogo
sulle schede del committente legate, "ora su ...: non spostato" (D4: solo calcolato, niente scritto). Per una versione non accettata i giri e i
posti "come se fosse accettata" dal primo giorno del suo periodo (D6), **mai** nel resoconto dei posti liberi ne' in `kzero controlla`. Un
testo semplice, da incollare in una mail: **nessun invio, nessun modulo, nessun testo di mail scritto dal programma**.

Uscite: [scheda_ditta versione 1](schema/scheda_ditta.v1.schema.json) (i comandi che scrivono), [elenco_schede_ditta versione
1](schema/elenco_schede_ditta.v1.schema.json) (`kzero schede-ditta`), riepilogo_scheda versione 1; dal K-029 [posti_liberi versione
2](schema/posti_liberi.v2.schema.json) e [confronto_schede versione 2](schema/confronto_schede.v2.schema.json) (l'origine della scheda e il Nr
vuoto per la ditta; le versioni 1 tra quelle non piu' prodotte).

### linee.json

(K-045) Il **registro delle linee**: quello che il committente affida (una linea alla volta, o piu' insieme in un lotto) e come si fa, con la sua
storia. Facoltativo. Lo scrivono solo i comandi (`kzero nuova-linea`, `nuova-corsa-linea`, `cambia-corsa-linea`, `correggi-corsa-linea`,
`correggi-linea`, `fine-linee`, `togli-linea`, `togli-corsa-linea`, `lotto-linee`, sotto), che da qui fanno servizi, gruppi, corse, calendari e
gruppi di servizi. Schema: [docs/schema/linee.v4.schema.json](schema/linee.v4.schema.json); la versione 1
([docs/schema/linee.v1.schema.json](schema/linee.v1.schema.json)), senza i cambi temporanei, la 2 ([docs/schema/linee.v2.schema.json](schema/linee.v2.schema.json)), senza la conferma delle
interruzioni, e la 3 ([docs/schema/linee.v3.schema.json](schema/linee.v3.schema.json)), senza le fermate di prima, si leggono ancora, e un comando scrive sempre la 4. Tutto comune (docs/sicurezza.md).

**Due cose, due parole.** La parola "linea" ha due sensi (REGOLE.md): qui sono due elementi distinti.

| Come lo chiama l'azienda | Come lo chiama il committente | Nel registro |
|---|---|---|
| "la linea delle 6.03" (di solito una corsa sola) | la linea B12, o una sua corsa: quello che affida e paga | **linea affidata** (`linee[]`, `LN-000001`): si perde, si aggiunge, finisce da sola o con il suo lotto; resta la stessa quando cambia orario |
| "il giro delle 6.03" | la corsa n. 533 | **corsa di linea** (`corse[]`, `CL-000001`): il viaggio del mezzo, con le sue versioni nel tempo |
| "il sabato si parte da A" | due linee: A-B aggiunta dopo, B-C del lotto | una corsa di linea che fa **due linee**, ognuna con il suo **pezzo** |

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `ultimo_numero_linea`, `ultimo_numero_corsa` | si' | comune | I numeri degli ultimi codici dati (`LN-000001`, `CL-000001` = 1): i codici non si riusano mai |
| `lotti[].codice`, `nome`, `contratto`, `nota` | si' (`nome` e `nota` no) | comune | Il lotto: la fonte del nome e della nota, anche quando nessuna sua linea ha una corsa. Il codice e' quello del gruppo in `gruppi_servizi.json`; il contratto non si cambia |
| `linee[].codice`, `nome` | si' | comune | Il codice lo da' il programma; il nome e' un testo comune |
| `linee[].contratto` | si' | comune | Il contratto (non si cambia: si toglie la linea e si rifa') |
| `linee[].lotto` | no | comune | Il lotto, con lo stesso contratto. Una linea finita resta nel suo lotto |
| `linee[].codici_esterni[]` | no | comune | I codici del committente (`sistema`, `tipo`, `codice`): linea, corsa, turno |
| `linee[].fine` | no | comune | `dal` (il primo giorno in cui la linea non si fa piu'), `decisa_da` (`committente` o `azienda`: qui e' solo scritto, servira' ai compensi), la data, il riferimento, l'utente |
| `linee[].elementi` | no | comune | `servizio`, `gruppo`, `calendario`: ci sono solo se almeno una versione di corsa fa la linea |
| `corse[].codice`, `nome`, `codici_esterni[]` | si' (`codici_esterni` no) | comune | La corsa di linea: il nome vale per tutte le sue versioni; i codici del committente per quella corsa vanno in `corse.json` |
| `corse[].versioni[].numero`, `dal`, `al` | si' | comune | Il numero (mai ridato) e il periodo, scritto dall'utente: il programma non inventa una fine. Le versioni non si sovrappongono; un buco e' ammesso (la corsa non gira); si ordinano per `dal`, non per numero |
| `...versioni[].linee[]` | si' | comune | Le linee che la versione fa: `linea` e il pezzo `da` / `a` (`luogo` e, se la corsa ci passa piu' volte, `volta`), tutti e due o nessuno. Senza pezzo = tutta la corsa. **Ogni tratto della corsa sta in un pezzo, e in uno solo**; i confini sono fermate, mai transiti; la stessa linea una volta sola |
| `...versioni[].calendario_base`, `giorni[]` | si' | comune | Il calendario di base (mai uno del registro) e i giorni della settimana |
| `...versioni[].fermate[]` | si' | comune | In ordine: `orario` (arrivo), `luogo` (**solo luoghi pubblici**: una casa non entra in un file tutto comune), `partenza` se il mezzo aspetta, `transito`, `km_pieni` e `km_vuoti` dalla fermata prima (la prima non ne ha) |
| `...versioni[].km_totali` | no | comune | `pieni`, `vuoti`, come li scrive il committente (sotto, "I km") |
| `...versioni[].coincidenze[]`, `testo_esposto`, `nota` | no | comune | Come in `corse.json`; quanto aspettare una coincidenza e' solo una nota |
| `...versioni[].accorcia` | no | comune | La versione che questa ha accorciato nascendo (`versione`, `al_prima`, `al`): togliendo questa, quella riprende la sua fine. `fine_annullabile`: se la sua fine era gia' tagliata dalla fine di una linea, la fine ancora prima |
| `...versioni[].al_prima_della_fine` | no | comune | La versione e' stata accorciata dalla fine di una linea: la fine che aveva, che `kzero fine-linee --togli` le ridara'. Vale solo finche' la versione fa la linea che l'ha tagliata (quella che finisce il giorno dopo): se con "cambia" o "correggi" non la fa piu', se ne va |
| `...versioni[].elementi` | si' | comune | `corsa` e `calendario` fatti dalla versione |
| `...versioni[].correzioni[].fermate_di_prima` | no | comune | (Versione 4, K-049) Le fermate (luogo, ore, transito) che la versione faceva l'ultimo giorno in cui la corsa ha girato prima di quella correzione; solo se per chi guida cambia qualcosa. Da qui `kzero giornata` scrive "prima 06:03" |
| `corse[].deviazioni[]` | no | comune | (Versione 2, K-046) Un cambio temporaneo di **una** versione: `numero` (mai ridato dentro la corsa), `versione`, `dal`, `al` (se manca e' **aperta**), `giorni` (se mancano, quelli della versione), `motivo`, il contenuto (`linee` con i pezzi, `fermate`, `km_totali`, `coincidenze`, `testo_esposto`, `nota`) e i suoi `elementi` |
| `corse[].interruzioni[]` | no | comune | (Versione 2) I giorni in cui la corsa non si fa: `dal` (la riconosce), `al` (se manca e' **aperta**), `decisa_da` (`committente`, `azienda`, `causa_esterna`), `motivo` |
| `corse[].interruzioni[].conferma` | no | comune | (Versione 3, K-048) Chi ha confermato che la corsa non si fa: `da` (es. "mail del committente", senza nomi di persone), `data`, `ora`. I comandi la vogliono sempre; se manca (scritta prima, o a mano) l'interruzione vale, ma chi fa la corsa si presenta comunque (K-CTR-258) |
| `...interruzioni[].come_si_vede`, `orario_autista`, `senza_corse` | no | comune | (Versione 3) Le tre scelte dell'azienda (aziende.json, `corse_annullate`), solo per questa interruzione |
| `...interruzioni[].da_riorganizzare` | no | comune | (Versione 3) `data`, `riferimento`: la corsa si deve fare, ma in questi giorni il suo posto e' occupato e nessuno la fa (K-CTR-260; turni.json, "Quando la corsa torna"). Lo scrive solo un comando che rida' giorni alla corsa |
| `...interruzioni[].correzioni[].conferma_di_prima` | no | comune | (Versione 3) La conferma che c'era, quando un comando ne scrive una nuova |
| `corse[].date_aggiunte[]` | no | comune | (Versione 2) I giorni in cui la corsa si fa anche se non sarebbe uno dei suoi: `data`, `motivo` |
| `...scritta`, `...correzioni[]` | si' (`correzioni` no) | comune | Di ogni lotto, linea, corsa, versione, deviazione e interruzione (le date aggiunte non si correggono: si tolgono): la data, il riferimento e l'utente; e ogni correzione, con **quali** cose sono cambiate (mai i valori) |
| `tolte[]` | no | comune | Quello che e' stato tolto perche' scritto per errore: linee, lotti e, di una corsa, le `versioni`, le `deviazioni` (i numeri), le `interruzioni` (il primo giorno) e le `date_aggiunte` |

**I cambi temporanei** (K-046). Tre cose diverse, tutte della corsa di linea:

- la **deviazione**: per un po' la corsa fa un altro percorso, altri orari o altri km (lavori, una strada chiusa, il mercato del giovedi'). E' di una
  versione sola: la versione non si taglia e il codice della sua corsa non cambia. Le **linee** e il **calendario di base** sono sempre quelli
  della versione; i pezzi delle linee possono cambiare. Una deviazione aperta vale fino alla fine della sua versione. I giorni veri sono sempre
  `dal` - `al` dentro il periodo della versione: si ricavano, non si riscrivono, quindi la fine di una linea taglia anche la deviazione e,
  annullata, la deviazione torna da sola. Due deviazioni della stessa corsa non **prendono** mai lo stesso giorno: una deviazione prende un giorno se e'
  nel suo periodo e, se ha i giorni scritti, e' uno di quelli, anche quando quel giorno la corsa non gira;
- l'**interruzione**: la corsa non si fa (neve, sciopero). E' della corsa, non della versione: vale per tutte le versioni e le deviazioni, anche per
  quelle scritte dopo. Due interruzioni della stessa corsa non si sovrappongono;
- la **data aggiunta**: un giorno in cui la corsa si fa anche se non sarebbe uno dei suoi.

**Cosa fa la corsa un giorno.** Una regola sola, usata da tutti i conti (`LineDays`, src/nucleo/linee.hpp), nell'ordine: (1) nessuna versione quel
giorno: non gira; (2) un'interruzione: non gira; (3) una data aggiunta: gira; (4) uno dei giorni della settimana della versione, in cui vale il calendario
di base: gira; se no, no. Se gira, fa la deviazione che prende quel giorno; se non c'e', la versione. Una data aggiunta dentro una deviazione senza
giorni scritti fa quindi la deviazione (la strada e' chiusa anche di domenica); dentro una con i giorni scritti, solo se e' uno di quelli.

Le date aggiunte e le interruzioni di giorni senza nessuna versione (es. dopo la fine di una linea) non sono un errore: restano scritte, non danno
niente quei giorni e tornano a valere da sole se la versione torna.

**Gli elementi.** Ogni **versione** di corsa fa una corsa in `corse.json` (`C-CL-000001`, poi `-V2`...) e il suo calendario (`CAL-CL-000001`...): la
base, i giorni e il periodo della versione. Con piu' linee, `corse[].servizi` le elenca tutte, nell'ordine dei pezzi. Ogni **linea** con almeno
una versione ha **un** servizio (`S-LN-000001`), **un** gruppo (`G-`) e **un** calendario del servizio (`CAL-LN-000001`), gli stessi per tutta la
sua vita: una linea che cambia orario e' la stessa linea. Il calendario del servizio non ha giorni suoi: `aggiunge` i calendari di tutte le
versioni che la fanno (per questo `calendari.json` passa alla versione 2), con un periodo che le copre. Il servizio e' di tipo `linea`, con
liberta' oraria `fissa`; il gruppo e' `utenti_linea` con conteggi `non_noti` (quante persone salgono non si sa), `verso` sempre `andata` (**per
una linea non significa niente**) e come fermate i luoghi dei suoi pezzi, senza i transiti, ognuno una volta sola. Una linea senza corse non ha
elementi. Ogni **deviazione** (K-046) fa una corsa (`C-CL-000001-D1`, con lo stesso nome) e un calendario (`CAL-CL-000001-D1`): il calendario della
versione la toglie con `toglie`, quello del servizio la aggiunge, e le sue fermate entrano nella domanda. Le **interruzioni** sono `sospensioni` in ogni
calendario della corsa, tagliate sul suo periodo, con un motivo fisso ("Interruzione della corsa di linea": quello vero, e chi l'ha deciso, stanno solo
qui); una **data aggiunta** e' in un calendario solo, quello del contenuto che vale quel giorno. La corsa non gira mai due volte lo stesso giorno. Un codice
gia' usato si salta, mai sovrascritto. In `gruppi_servizi.json` il lotto c'e' solo quando una sua linea ha il servizio; i
servizi del gruppo che non sono linee non si toccano mai. Quello che il registro non conosce (es. `regole.posti_minimi` o le competenze scritte a
mano sul servizio di una linea) resta quando i comandi cambiano l'elemento, e se ne va solo con l'elemento. Le linee scritte a mano nei file,
senza registro (es. nel demo), restano come sono: il registro non le adotta e non le controlla.

**Quello che e' scritto a mano in un calendario del registro** (K-046). Un comando che deve riscrivere quel calendario guarda, giorno per giorno, se si
perderebbe qualcosa: un giorno in cui il file, com'e', dice una cosa diversa dalla regola del registro, e in cui dopo il comando la corsa farebbe altro da quello
che dice il file oggi. In quel caso si ferma (K-ERR-076) e dice il calendario, i giorni e i comandi per scriverli nel registro (`kzero
interrompi-corse`, `kzero aggiungi-date-corsa`). Dal K-047 (src/api/linee_a_mano.hpp) ci si ferma solo se serve, e i messaggi dicono sempre se quel giorno la corsa gira o no:

| Il giorno scritto a mano | Cosa succede |
|---|---|
| `interrompi-corse` o `aggiungi-date-corsa`, e il giorno non riguarda il comando | resta nel file com'era, con il suo motivo; l'uscita lo dice, con il comando per scriverlo. K-CTR-251 resta finche' non sono stati portati tutti nel registro |
| ogni comando, e quel giorno la corsa non aveva nessuna versione (una data aggiunta dopo la fine) | resta nel file com'era; l'uscita dice di allungare la versione o di scriverne una |
| il comando ha deciso che quel giorno la corsa non gira: non ha piu' nessuna versione (accorciata), e' dentro l'interruzione che si scrive, non e' piu' uno dei suoi giorni | non e' un giorno perso: si dice, e ci si va avanti |
| una scritta che non cambiava niente, e che dopo il comando cambierebbe un giorno | non resta: quel giorno fa quello che dice il registro |
| ogni altro giorno | il comando si ferma, con i passi |

Se in un giorno nel file la corsa fa un **altro percorso** (la versione al posto della deviazione, o al
contrario), il messaggio dice i passi con le date, nell'ordine in cui riescono, e ogni giorno resta com'era nel file:

| Nel file | Nel registro | I passi |
|---|---|---|
| la versione, in mezzo alla deviazione (il 10 marzo di una dal 1 al 19) | la deviazione | `correggi-deviazione` con `al:` il giorno prima (il 9), poi `nuova-deviazione` dal giorno dopo (dall'11 al 19) con lo stesso motivo e le stesse modifiche |
| la versione, il primo o l'ultimo giorno | la deviazione | `correggi-deviazione` con `dal:` il giorno dopo, o `al:` il giorno prima; se era l'unico giorno, `togli-deviazione` |
| la versione, sempre negli stessi giorni della settimana | la deviazione | `correggi-deviazione` con `giorni:` (quelli che restano) |
| la deviazione, in un giorno attaccato al suo periodo | la versione | `correggi-deviazione` con `al:` (o `dal:`) quel giorno |
| la versione, in un giorno in cui il registro non la fa girare (una domenica dentro la deviazione) | nessuno | `aggiungi-date-corsa` (per adesso quel giorno risulta due volte: la data la prende la deviazione), poi la deviazione divisa come nella prima riga |
| la deviazione, in un giorno staccato | la versione | `nuova-deviazione` di quel giorno, con lo stesso motivo e le stesse modifiche. Finche' il calendario scritto a mano non si riscrive, quel giorno la corsa risulta due volte |

Le interruzioni e le date vengono sempre prima, le deviazioni dopo. Poi si ripete il comando; se e' proprio lui a correggere quella deviazione, i passi hanno gia' il periodo che chiedeva e non serve ripeterlo.

Quello che non cambia nessun giorno (una sospensione di domenica) si toglie, e l'uscita lo dice. Dice anche i giorni in cui nel file la corsa **girava due
volte**, e cosa fa adesso, e quelli in cui il file diceva gia' quello che il comando scrive (era gia' ferma, girava gia'): le giornate contate seguono il
registro, ma per chi viaggia in quei giorni non cambia niente. I comandi che non riscrivono quel calendario non lo toccano.

**I km.** I km di una riga vanno dalla fermata prima. **Un tratto con i soli km pieni e' tutto a pieno**: i suoi vuoti sono 0, e la somma delle
righe li conta cosi' (`route_km`, il conto dei 50 km degli orari di lavoro). Un **totale** che il committente non ha scritto e' invece "non
scritto", mai 0: in `corse.json` i `km_totali` ci sono solo se ci sono tutti e due; con uno solo il conto dei 50 km guarda le righe, e se non
bastano dice "km non noti" (K-CTR-102). L'elenco (`kzero linee`) mostra il totale scritto; se manca, la somma delle righe quando ogni tratto ha i
suoi km, detta cosi'; se no "non scritti". La somma non entra mai nel registro.

**Fuori dal periodo del pacchetto.** Il registro tiene la storia: gli anni passati, le linee estive, quelle che riprendono dopo. K-CTR-015
(calendario senza giorni, un errore che ferma `kzero giornata`) non guarda mai i calendari del registro; al suo posto l'avviso K-CTR-252, solo per
una versione tutta dentro il periodo del pacchetto.

**I comandi delle linee.** Scrivono solo in un pacchetto chiuso, con i permessi dei dati personali e particolari, come i comandi delle schede
della ditta: `--riferimento "..."` (la mail, la lettera, la telefonata: senza nomi di persone), `--data AAAA-MM-GG` (oggi: il programma non usa
l'orologio) e `--utente` obbligatori, i valori sull'ingresso standard dopo la password (`campo: valore`, una riga per valore, al massimo 200;
scritti male K-ERR-050) e l'anteprima senza `--scrivi`. Uscita JSON: [linea versione 4](schema/linea.v4.schema.json) (le versioni
[1](schema/linea.v1.schema.json), [2](schema/linea.v2.schema.json) e [3](schema/linea.v3.schema.json) non si producono piu').

| Comando | Cosa fa |
|---|---|
| `kzero lotto-linee <pacchetto> --lotto CODICE [--contratto CT]` | Un lotto nuovo (il contratto e' obbligatorio e non si cambia), o copiato da `gruppi_servizi.json` se il codice c'e' gia' (nome, contratto e nota), o il suo nome e la sua nota corretti, anche in `gruppi_servizi.json` (`nome:`, `nota:`). Con `--togli` lo toglie dal registro, se non ha linee; un gruppo con servizi che non sono linee resta com'e' |
| `kzero nuova-linea <pacchetto> --contratto CT` | Una linea (`nome:`, `lotto:`, `codice esterno:`) e, con le righe della corsa, anche la sua corsa di linea. Un lotto che non c'e' ferma il comando: non si crea da solo |
| `kzero nuova-corsa-linea <pacchetto>` | Una corsa di linea su una o piu' linee (`linea: LN-000002 / da F-LAGOBELLO / a F-STAZIONE`, una riga per linea) |
| `kzero cambia-corsa-linea <pacchetto> --corsa CL --dal X` | Dal giorno X una versione nuova, dal contenuto di quella che vale X (o, in un buco, dell'ultima prima: allora serve `al:`), con solo le cose che cambiano. Quella di prima finisce il giorno prima; una che comincia dopo resta dov'e' |
| `kzero correggi-corsa-linea <pacchetto> --corsa CL [--versione N]` | Corregge una versione scritta male, con lo stesso codice della corsa, anche nei giorni passati; senza `--versione` il nome (`corsa:`) e i codici (`codice esterno corsa:`) della corsa |
| `kzero correggi-linea <pacchetto> --linea LN` | Il nome, i codici del committente, il lotto (`lotto: nessuno`). Il contratto non si cambia |
| `kzero fine-linee <pacchetto> (--linee "LN;LN" \| --lotto L) --dal X --decisa-da committente\|azienda` | X e' il primo giorno in cui le linee non si fanno piu'. Si rifiuta, con l'elenco, se dal giorno X una corsa fa anche una linea che non finisce, o se una versione comincia da X in poi. Con `--togli` (senza `--dal` e `--decisa-da`) la annulla |
| `kzero togli-linea <pacchetto> --linea LN` | Una linea scritta per errore, con le sue corse (una linea persa ha una fine) |
| `kzero togli-corsa-linea <pacchetto> --corsa CL [--versione N]` | Una versione, o tutta la corsa, scritta per errore. Con `--versione` si rifiuta se la versione ha delle deviazioni e, se e' l'unica (con lei se ne va la corsa), anche se la corsa ha interruzioni o date aggiunte: dice quali e le due strade, toglierle prima oppure togliere la corsa intera, senza `--versione` |
| `kzero linee <pacchetto> [--contratto CT] [--lotto L] [--linea LN]` | L'elenco, lotto per lotto. Legge soltanto (anche un pacchetto in chiaro). Sotto ogni versione le sue deviazioni, sotto la corsa le interruzioni e le date aggiunte; dice cosa e' aperto e fin dove vale adesso; le giornate sono quelle in cui la corsa gira davvero, con a parte quelle interrotte. Uscita JSON: [elenco_linee versione 3](schema/elenco_linee.v3.schema.json) (la [versione 1](schema/elenco_linee.v1.schema.json) e la [versione 2](schema/elenco_linee.v2.schema.json) non si producono piu'). Di ogni interruzione la conferma, le scelte e l'allarme "da riorganizzare" (K-048) |

*I cambi temporanei* (K-046; cosa sono: sopra, "I cambi temporanei"):

| Comando | Cosa fa |
|---|---|
| `kzero nuova-deviazione <pacchetto> --corsa CL --dal X [--al Y]` | Una deviazione, dal contenuto della versione che vale X, con `motivo:`, se serve `giorni:`, e le modifiche a pezzi. Senza `--al` e' aperta. Si rifiuta se esce dalla versione, se non ha nessun giorno in cui la corsa gira, se un giorno e' gia' di un'altra deviazione, se non cambia niente |
| `kzero correggi-deviazione <pacchetto> --corsa CL --deviazione N` | `dal:`, `al:` (o `al: aperta`), `giorni:` (o `giorni: della versione`), `motivo:` e il contenuto, con lo stesso codice della corsa |
| `kzero chiudi-deviazione <pacchetto> --corsa CL --deviazione N (--al Y \| --riapri)` | L'ultimo giorno di una deviazione aperta, o di nuovo aperta. Dal giorno dopo la corsa torna da sola al percorso della versione |
| `kzero togli-deviazione <pacchetto> --corsa CL --deviazione N` | Una deviazione scritta per errore. La sua corsa se ne va anche dai turni, che tornano a quella di sempre (K-049); si rifiuta se un blocco o il modo delle corse usa la sua corsa |
| `kzero interrompi-corse <pacchetto> (--corse "CL;CL" \| --linee "LN;LN" \| --lotto L) --dal X [--al Y] --decisa-da committente\|azienda\|causa_esterna` | I giorni in cui le corse non si fanno, con `motivo:` e la **conferma** (K-048): `confermata da:` e `confermata il: AAAA-MM-GG HH:MM`, non dopo `--data`. Senza, si rifiuta e propone il preavviso. Facoltative: `come si vede:`, `orario autista:`, `senza corse:` (con `dell'azienda` si toglie la scelta). O tutte o nessuna. Le corse che in quei giorni non girano, o sono gia' ferme, si saltano e si dicono |
| `kzero correggi-interruzione <pacchetto> (...) --dal X` | Le interruzioni che cominciano il giorno X: `dal:`, `al:` (o `al: aperta`), `decisa da:`, `motivo:`, le tre scelte e la conferma. Un `dal` prima, un `al` piu' lontano o `aperta` annullano altri giorni: vogliono una **conferma nuova** |
| `kzero chiudi-interruzione <pacchetto> (...) --dal X (--al Y \| --riapri)` | L'ultimo giorno di quelle aperte che cominciano il giorno X (chi finiva gia' prima resta com'era), o di nuovo aperte: `--riapri` vuole una conferma nuova |
| `kzero togli-interruzione <pacchetto> (...) --dal X` | Quelle che cominciano il giorno X: la corsa si fa di nuovo. Non chiede niente |
| `kzero aggiungi-date-corsa <pacchetto> --corsa CL --date "G;G"` | Uno o piu' giorni in cui la corsa si fa anche se non sarebbero suoi, con `motivo:`. Dice con quale contenuto gira. Si rifiuta se quel giorno gira gia', se non c'e' nessuna versione o se c'e' un'interruzione |
| `kzero togli-date-corsa <pacchetto> --corsa CL --date "G;G"` | Date aggiunte. Si rifiuta se una deviazione resterebbe senza nessun giorno |

Con `--linee` o `--lotto` un'interruzione si rifiuta, con l'elenco, se in quei giorni una corsa fa anche una linea che non e' tra quelle: si indicano le corse.
Una corsa gia' ferma in tutti quei giorni non riceve la seconda interruzione: l'uscita dice quale la ferma e che, se quella finisce prima, la nuova va scritta
anche per lei; se e' ferma solo in alcuni di quei giorni il comando si rifiuta per tutte. Correggere, chiudere o togliere vale per le interruzioni del gruppo che
cominciano lo stesso giorno; se non sono tutte uguali correggere e riaprire si rifiutano, con l'elenco. Toglierle o chiuderle si puo' anche se sono diverse (K-048): ridare giorni alla corsa e' la
strada prudente, e deve essere la piu' facile. Quando la corsa torna e il suo posto e' occupato: turni.json, "Quando la corsa torna".

*Le righe della corsa* (nuova-linea, nuova-corsa-linea; per cambiare e correggere solo quelle che cambiano):

| Riga | Valore |
|---|---|
| `corsa` | Il nome della corsa di linea |
| `dal`, `al` | Il primo e l'ultimo giorno, obbligatori in una corsa nuova (in cambia-corsa-linea il primo giorno e' `--dal`) |
| `calendario`, `giorni` | Il calendario di base e i giorni (`lunedi, martedi`..., o `tutti`) |
| `fermata` | `HH:MM / LUOGO`, poi, se servono, `/ parte HH:MM`, `/ transito`, `/ km N` (pieni), `/ km vuoti N`. Una riga per fermata, in ordine. Oltre le 24:00 si scrive `24:12` |
| `km totali` | `pieni N`, `vuoti N`, tutti e due separati da `/`, o `non scritti`. Quello che non si scrive resta "non scritto" |
| `coincidenza` | `LUOGO / aspettare_arrivo HH:MM / treno n. 533`, o `garantire_partenza`; `nessuna` le toglie |
| `linea` | `LN-000001`, e con piu' linee il pezzo `/ da LUOGO / a LUOGO`; la volta dopo il luogo (`F-STAZIONE/2`) se la corsa ci passa piu' volte |
| `testo esposto`, `nota` | Come in `corse.json`; vuoti, si tolgono |
| `codice esterno corsa` | `SISTEMA / TIPO / CODICE`, una riga per codice; `nessuno` li toglie |

*Le modifiche a pezzi* (cambia-corsa-linea, correggi-corsa-linea `--versione`, nuova-deviazione, correggi-deviazione), sempre sulle fermate com'erano prima del comando e mai insieme alle
righe `fermata`: `togli fermata: LUOGO`, `aggiungi fermata dopo LUOGO: HH:MM / LUOGO ...` (o `prima`), `sposta fermata: LUOGO dopo LUOGO`, `orario:
LUOGO HH:MM`, `parte: LUOGO HH:MM` (`-` la toglie), `transito: LUOGO si|no`, `km: LUOGO pieni N` (o `vuoti`; `-` li toglie). Il confine tra i pezzi di
due linee segue la sua fermata; se la fermata non c'e' piu' il comando si ferma e chiede i pezzi nuovi. Se il contenuto non torna, il messaggio
nomina la fermata delle fermate **nuove** (numero, ora e luogo).

*Le regole di tutti.* I giorni prima della data di un cambio non cambiano mai. Niente va sopra un'altra versione, niente continua oltre la fine
di una linea, e nessun comando accorcia, sposta o corregge altro da solo. Il giorno puo' essere gia' passato rispetto a `--data` (la lettera
arriva tardi): l'uscita dice quante giornate passate cambiano. Se con la versione nuova dei giorni restano scoperti, l'uscita li dice. **Una regola
sola rida' le fini**: togliendo una versione, quella che aveva accorciato riprende la sua fine, e annullando la fine di una linea la riprendono le
versioni tagliate; mai oltre la fine di una linea, mai sopra un'altra versione, mai se nel frattempo qualcuno l'ha cambiata (allora il comando si
ferma e lo dice). Una versione che non fa piu' la linea che l'aveva tagliata non riprende niente: la sua fine e' quella scritta.

**I turni seguono le linee** (K-049, src/api/turni_seguono.hpp). Quando `cambia-corsa-linea`, `correggi-corsa-linea --versione`, `togli-corsa-linea --versione`, `nuova-deviazione`, `correggi-deviazione`,
`chiudi-deviazione` o `togli-deviazione` cambiano quello che la corsa fa in certi giorni, **ogni turno che la faceva la fa ancora**, con la stessa persona e lo stesso mezzo di quel giorno: linea e turni
insieme, o niente. L'anteprima mostra tutti e due ("I TURNI CHE SEGUONO", in JSON `turni_che_seguono`); si scrive solo con `--scrivi`. Le regole:
- vale per ogni ruolo e per ogni versione del turno, anche nei giorni gia' passati (che non si ristampano) e in quelli annullati: NON SI FA resta nel turno, e quando la corsa torna il turno la fa;
- la corsa nuova si aggiunge nella **stessa versione** del turno, senza togliere quella di prima, e il suo codice in `serve_a` e nelle condizioni dove c'era l'altra. Le date le tiene solo la linea:
  accorciata, riaperta o tolta la deviazione, il turno torna giusto da solo. Tolta una corsa, se ne vanno dal turno lei, le attivita' che servivano solo a lei o valevano solo con lei;
- si guarda chi faceva la corsa **quel giorno, prima del comando**: un turno che non la faceva non la prende. Dopo un periodo fermo la segue il turno che la faceva l'ultima volta, se la sua versione di
  quei giorni ha ancora la corsa;
- un turno scritto a mano che ha solo la corsa deviata, accorciando o togliendo la deviazione riceve quella di sempre, a meno che quel giorno l'abbia gia' un altro turno dello stesso ruolo. La corsa entra
  in tutta la versione del turno: se cosi' finirebbe anche in giorni di un altro turno, o in cui quel turno non la faceva, il comando si ferma e da' la strada (`kzero cambia-turno` solo per i giorni che
  restano senza nessuno, o una deviazione nuova per i giorni in piu');
- una corsa divisa: ogni turno segue il suo pezzo. Il primo passaggio resta il primo e l'ultimo l'ultimo; gli altri si riconoscono solo se sono certi (gli stessi luoghi nello stesso ordine, o il luogo una
  volta sola prima e dopo); l'ora scritta nel pezzo segue. Se il punto di cambio non c'e' piu' il comando si ferma (K-ERR-083).

*Le righe dei turni*, insieme a quelle della corsa:

| Riga | Cosa fa |
|---|---|
| `turno T-SOLO: non la fa` | La corsa nuova non entra in quel turno (`turno T-SOLO versione 2: ...` per una versione sola). La corsa di sempre resta per gli altri giorni, quindi anche un turno che ha solo lei non resta vuoto. Le attivita' senza `serve_a` si fanno lo stesso, e l'uscita le dice, lette dal turno finito (una tolta o spostata da un'altra riga non si dice com'era). Le prime righe dicono che la corsa si deve fare e nessuno la fa, con il comando per darla a un altro turno. Un comando dopo non gliela rida'. In una correzione della corsa di sempre non si puo': varrebbe anche per i giorni gia' fatti |
| `turno T-UNO: pezzo: da F-STAZIONE / a F-NUOVA` | Chi fa quale pezzo, quando il punto di cambio non c'e' piu'. `pezzo: intera`: la corsa intera |

*Gli orari attorno alla corsa* (src/api/orari_attorno.hpp). Con altri orari, quello che nel turno sta attorno alla corsa puo' non tornare. Il comando **si ferma** (K-ERR-083) se nei giorni della corsa nuova:
- la corsa si accavalla con una cosa vera del turno (con una annullata resta l'avviso K-CTR-259);
- il mezzo prima era dove comincia (o finisce) la corsa, e adesso no (la regola di K-CTR-256, solo per l'autista);
- prima della partenza restano meno minuti di quelli scritti dall'azienda (`minuti_prima_della_partenza`) **e** meno di prima. I minuti si contano dalla fine di quello che c'e' prima (le attese che si
  adattano non contano: sono minuti che restano) alla partenza dal primo passaggio del pezzo di quel turno.

Quello che era gia' cosi' non ferma. Un'attesa attaccata alla corsa (`si_adatta_alla_corsa`) arriva da sola fino alla corsa nuova, piu' corta o piu' lunga; se non resta niente quei giorni non c'e'.
"Attaccata" = finisce nel minuto esatto in cui comincia quella dopo.

Il rifiuto porta la **proposta**, quando si puo' fare senza inventare niente: prima della corsa si conta all'indietro con le durate gia' scritte, fino al minimo dell'azienda (senza minimo, ai minuti di
prima); dopo la corsa in avanti, da quando finisce. Quello che e' attaccato segue con la sua durata; il resto si sposta solo se viene toccato, e solo di quanto serve. **Niente proposta**, con il perche', se
andrebbe spostata un'altra corsa, una riserva o una reperibilita'; se una pausa si accorcerebbe; se si tocca un altro turno della stessa persona o dello stesso mezzo; se il luogo non e' quello di prima (la
riga da completare c'e', le ore e i km li scrive chi conosce la strada); se il turno comincerebbe il giorno prima; se la stessa attivita' dovrebbe avere ore diverse in giorni diversi; se quelle ore
varrebbero anche in giorni che il comando non cambia. Le righe:

| Riga | Cosa fa |
|---|---|
| `turni: come proposto` | Scrive tutte le proposte. Per un turno che ha righe sue valgono quelle |
| `turno T-MATT: orario: VUOTO 05:50 / 05:45-05:53` | L'attivita' si indica come in `kzero correggi-turno`; quelle attaccate la seguono, con la stessa durata |
| `turno T-MATT: togli: PRESA 05:40`, `turno T-MATT: sostituisci VUOTO 05:50: attivita: ...`, `turno T-MATT: aggiungi attivita: ...` | Le attivita' di quei giorni (la corsa no). Anche insieme a `non la fa` |
| `margine: accettato` | Lascia le ore di prima con meno minuti del minimo. Non copre mai un accavallamento o un luogo |

Tutto vale **solo nei giorni della corsa nuova**: l'attivita' di sempre prende `non_vale_con`, la copia con le ore nuove `vale_con`; se l'attivita' c'e' solo in quei giorni si cambia li'. Tolta la versione o
la deviazione, il turno torna com'era. Una riga che non serve si rifiuta. L'uscita dice per ogni turno quando comincia e finisce (e com'era), i minuti prima della partenza (e com'erano, anche zero), quello che
si sposta, e in evidenza `ASPETTA 17 MINUTI ... prima 5` se la corsa parte dopo (o arriva prima) senza toccare niente: si scrive, il turno comincia alla solita ora, e ci sono le righe pronte per
cominciare dopo (nell'anteprima per lo stesso comando, dopo `--scrivi` per `kzero correggi-turno`).

`chiudi-deviazione`, `togli-deviazione` e `togli-corsa-linea` leggono le righe dei turni solo con `--righe`; senza, non leggono niente.

*Quando un errore nasce dai turni* (D4, supervisore, 1/1/2027) il comando si ferma (K-ERR-078), con il perche' e la strada: lo sono tutti quelli dei controlli sui turni (K-CTR-054 ... 087 e dal 256), es.
un accavallamento, la stessa persona o lo stesso mezzo in due posti, un'assegnazione del singolo giorno che non torna piu' (il messaggio dice quale, e in che file). L'orario del committente si riesce
sempre a scrivere, con "non la fa". Un turno che alla nuova ora resta **scoperto** o senza mezzo non e' un errore: si scrive, e le prime righe dicono "SI DEVE FARE e nessuno la fa", con i giorni, il
perche' (con le regole di `kzero giornata` sui dati personali) e i passi. Non si dice per i giorni in cui anche prima non la faceva nessuno.

*Quello che resta da guardare a mano*: i blocchi, il modo delle corse e le assegnazioni del singolo giorno; l'uscita dice quali. Per la **fine di una linea** i turni non cambiano: la corsa resta scritta,
serve ai giorni prima. Un'**interruzione** non tocca i turni: la corsa annullata ci resta, e l'uscita dice che cosa succede in ognuno (turni.json, "La corsa annullata nel turno"). Per una **data aggiunta**
dice se il turno che ha la corsa quel giorno non c'e'.

*Con dei cambi temporanei* gli altri comandi si comportano cosi'. "Cambia" da X si rifiuta se una deviazione della versione vale ancora da X in poi: il
messaggio dice come chiuderla o toglierla. "Correggi" una versione si rifiuta se una deviazione resterebbe fuori dal periodo, senza giorni, con un giorno
che la versione non ha piu' o con altre linee; se cambia il contenuto dice quali deviazioni ne hanno uno loro, che non cambia. "Togli" una versione
(`--versione`) con delle deviazioni si rifiuta sempre, anche se e' l'unica della corsa; se e' l'unica si rifiuta anche con delle interruzioni o delle date
aggiunte, che sparirebbero con la corsa. Solo togliere la corsa intera (senza `--versione`) o la linea intera le toglie tutte, e lo dice. La fine di una linea si rifiuta se una deviazione comincia da quel giorno
in poi; se no taglia la deviazione con la versione, e annullata la rida'. Ogni comando che sposta la fine vera di una deviazione che non sta scrivendo lui (la
versione corretta, una versione tolta che allunga quella di prima, la fine di una linea scritta o annullata) dice quale, fino a quando valeva e fino a quando
vale adesso. Tutte le giornate che i comandi contano sono quelle vere.

*Gli errori nuovi.* Prima di scrivere ogni comando confronta gli errori di `kzero controlla` prima e dopo. Un errore nuovo **nei dati** ferma
`kzero giornata`: i comandi che correggono e tolgono si fermano (K-ERR-078), gli altri lo dicono in evidenza, tranne quelli nati dai turni che seguono la corsa (K-049, sopra), che fermano sempre. Un errore nuovo **del piano** (gli
orari di lavoro, `piano` nel catalogo dei controlli) si dice in evidenza e non ferma mai: l'orario lo decide il committente.

*Che cosa si vede.* Gli errori nuovi e gli avvisi si mostrano con la regola di `kzero controlla` (src/api/problemi_mostrati.hpp): senza
`--includi-dati-personali` una persona e' il suo codice, senza il motivo (es. un'assenza); senza `--includi-dati-particolari` quelli che dipendono da
un dato particolare (es. il tipo del servizio) si contano soltanto, con la riga di `kzero controlla` (JSON `problemi_riservati`; `non_verificato` e'
sempre vuoto, perche' i comandi vogliono i due permessi). Un errore riservato conta come gli altri per `giornata_ferma` e per K-ERR-078. **Un rifiuto**
(K-ERR-076, K-ERR-078) segue la stessa regola (K-046): con le opzioni dice quale errore e' e i nomi, senza opzioni solo codici, in anteprima e con
`--scrivi`. La voce del registro degli accessi, di un comando riuscito o rifiutato, dice le classi mostrate.

### preavvisi.json

(K-048) Le corse che **potrebbero non farsi**: "domani neve", uno sciopero annunciato, un servizio privato in attesa di conferma. Facoltativo, per tutte le corse (linee, scuola, handicap). Un
preavviso **non cambia niente**: ne' corse, ne' orari, ne' km, ne' ore, ne' controlli. Aggiunge soltanto, accanto alla corsa e in testa al turno, "POTREBBE NON FARSI", il motivo e
"presentarsi comunque". Per annullare davvero una corsa di linea serve la conferma (linee.json, `kzero interrompi-corse`): allora vale NON SI FA; tolta l'interruzione, il preavviso torna.
Schema: [docs/schema/preavvisi.v1.schema.json](schema/preavvisi.v1.schema.json). Tutto comune: la forma e' la stessa per ogni corsa e non dice mai il tipo di servizio (K-017).

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `ultimo_numero` | si' | comune | L'ultimo numero dato: un numero non si riusa mai |
| `preavvisi[].numero` | si' | comune | Il numero, per correggerlo e toglierlo |
| `preavvisi[].corse[]` | uno solo di questi quattro | comune | Le corse una per una: quelle di linea con il codice `CL-000001` (vale per tutte le versioni e le deviazioni), quelle fatte da una scheda del committente o della ditta con il codice della **scheda** (il codice della corsa cambia a ogni versione, e il preavviso si perderebbe), le altre con il codice della corsa |
| `preavvisi[].linee[]` | | comune | Tutte le corse che fanno una di queste linee |
| `preavvisi[].lotto` | | comune | Tutte le corse con un servizio del lotto (`gruppi_servizi.json`) |
| `preavvisi[].azienda` | | comune | Tutte le corse con almeno un servizio di un contratto dell'azienda |
| `preavvisi[].dal`, `al` | si' | comune | Il primo e l'ultimo giorno: la fine c'e' sempre |
| `preavvisi[].motivo` | si' | comune | Perche' potrebbe non farsi. Senza nomi di persone e senza motivi di salute: passa dall'avviso sui testi liberi (K-018) |
| `preavvisi[].scritta`, `correzioni[]` | si' (`correzioni` no) | comune | La data, il riferimento e l'utente; e ogni correzione, con quali cose sono cambiate (mai i valori) |
| `tolti[]` | no | comune | I preavvisi tolti: il numero, la data, il riferimento, l'utente |

Resta scritta la scelta com'e' stata fatta, e ogni giorno si guarda quali corse comprende: vale anche per le versioni, le deviazioni e le corse scritte dopo. Piu' preavvisi sulla stessa corsa sono
ammessi: si vedono tutti i motivi.

| Comando | Cosa fa |
|---|---|
| `kzero nuovo-preavviso <pacchetto> (--corse "..." \| --linee "..." \| --lotto L \| --azienda A) --dal X --al Y` | Un preavviso, con `motivo:` sull'ingresso. Dice quali corse prende e in quanti giorni; se nessuna, si rifiuta. Il codice di una corsa fatta da una corsa di linea o da una scheda si rifiuta, e dice quale usare |
| `kzero correggi-preavviso <pacchetto> --numero N` | `dal:`, `al:`, `motivo:`. Per altre corse si toglie e se ne scrive un altro |
| `kzero togli-preavviso <pacchetto> --numeri "3;5"` | Uno o piu' preavvisi |
| `kzero preavvisi <pacchetto> [--data G]` | L'elenco, con le corse che prendono. Legge soltanto |

Come i comandi delle linee: `--riferimento`, `--data`, `--utente` obbligatori, anteprima senza `--scrivi`. Uscite JSON: [preavviso versione 1](schema/preavviso.v1.schema.json),
[elenco_preavvisi versione 1](schema/elenco_preavvisi.v1.schema.json). Una corsa di linea, una scheda, una linea o un lotto nominati da un preavviso non si tolgono finche' c'e' (il rifiuto da' il comando).
I preavvisi scritti male a mano sono errori: una corsa, una linea, un lotto o un'azienda che non c'e' (K-CTR-010), `dal` dopo `al` (K-CTR-012), un numero ripetuto o oltre l'ultimo dato (K-CTR-009).

### profili_schede_persona.json

(K-031) Come e' fatto il file delle **schede persona** di un committente: la domanda di trasporto di una persona, di solito con disabilita',
una riga per scheda e verso. Facoltativo; lo scrive l'utente (dati comuni, tranne il tipo). Schema:
[docs/schema/profili_schede_persona.v1.schema.json](schema/profili_schede_persona.v1.schema.json). **Le parole sono tutte del profilo**: il
programma conosce solo le forme (le colonne, i giorni, le ore, i si/no), mai i titoli di un committente.

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `profili[].codice`, `nome` | si' (`nome` no) | comune | Il codice del profilo (`--profilo`) e un nome |
| `profili[].committente` | si' | comune | Il committente che manda il file (committenti.json): il contratto di `--contratto` deve essere suo (K-ERR-052) |
| `profili[].foglio` | si' | comune | Il nome del foglio del file .xlsx |
| `profili[].righe_titoli` | si' | comune | 1 o 2. Con due righe: sopra il titolo della colonna (o il giorno), sotto niente o lo stesso, oppure "Arrivo" e "Partenza" sotto il giorno. **Le caselle unite** valgono per tutte le caselle della loro zona (un titolo unito sulle due righe, un giorno unito sopra le sue due colonne), come le vede chi guarda il foglio |
| `profili[].codici_esterni` | no | comune | `sistema`, `tipo_scuola`, `tipo_luogo`: partenza e arrivo si cercano prima tra i codici esterni delle scuole e dei centri, poi dei luoghi pubblici, poi per nome (luoghi.json, "Ricerca dei luoghi"); un risultato solo, altrimenti resta il testo del file (K-CTR-213) |
| `profili[].colonne` | si' | comune | I titoli delle colonne semplici: `numero`, `anno`, `dal`, `al`, `persona`, `partenza`, `arrivo` (obbligatorie); `attrezzato`, `accompagnatore`, `rinnovo`, `ditte` (facoltative). **Le Note non si leggono mai** |
| `profili[].indirizzo_partenza`, `indirizzo_arrivo` | no | comune | I titoli delle colonne dell'indirizzo di quel lato (`via`, `via2`, `citta`, `valle`): l'indirizzo della casa quando la casa e' quel lato, o del luogo non riconosciuto |
| `profili[].giorni[]` | si' | comune | `titolo` (la parola del file) e `giorno` (`lunedi` ... `domenica`); lo stesso giorno due volte e' un errore (K-CTR-218) |
| `profili[].ora_arrivo`, `ora_partenza` | no | comune | Con due righe dei titoli: i titoli sotto il giorno delle due ore. L'ora di riferimento e' l'arrivo all'andata, la partenza al ritorno |
| `profili[].separatore_ora`, `data_finta` | no | comune | Le ore scritte come testo (`H<separatore>MM`) e, per le ore scritte come data e ora di Excel (es. 01/01/2000 09:00), la data che devono avere: un'altra data ferma la riga (K-CTR-205 variante 9); senza `data_finta` la data si ignora (D12). Le ore come numero di Excel si leggono sempre |
| `profili[].separatore_data` | no | comune | Dal e Al scritti come testo (`GG<separatore>MM<separatore>AAAA`); le date di Excel si leggono sempre |
| `profili[].anno` | no | comune | `forma`: `due_anni` (es. 20262027, o con il `separatore` 2026/2027: il secondo e' il primo + 1) o `un_anno` (2026) |
| `profili[].parole_vero[]`, `parole_falso[]` | no | comune | Le parole dei si/no scritti come testo; le caselle vero/falso di Excel si leggono sempre. **Una cella vuota, anche un testo vuoto (""), e' "non scritto"**, mai "no" |
| `profili[].parole_casa[]` | no | comune | Le parole che dicono "casa" in partenza o in arrivo; anche la cella vuota e' la casa |
| `profili[].accompagnatore_di` | no | comune | Chi mette l'accompagnatore della colonna `accompagnatore` (`committente`, `famiglia`, `centro`, `azienda`, `altro`): lo dice il profilo, non il file |
| `profili[].separatore_ditte`, `ditte[]` | no | comune | Le ditte scritte dal committente (noleggiatori), separate dal separatore; la tabella `ditte[]` lega il `testo` del file a un'`azienda` del pacchetto |
| `profili[].senza_ditte` | si' | comune | Nessuna ditta scritta: chi fa i viaggi (`nostra` o `da_decidere`). **La regola non e' nel programma**: la scrive l'utente |
| `profili[].tipo` | no | particolare | Il tipo delle schede lette con il profilo (`tipo`, `tipo_gruppo`, con la descrizione per `altro`) |

**Chi fa i viaggi** (la regola del profilo, D7 dell'arbitro): una sola ditta scritta, ed e' l'azienda del contratto: la nostra ditta; una sola
ditta scritta, ed e' un'altra azienda del pacchetto o un nome che la tabella non conosce: un'altra ditta; piu' ditte: da decidere; nessuna:
`senza_ditte`. Una scelta a mano (`kzero chi-fa-viaggio`) vince sulla regola.

### schede_persona.json

(K-031) Le **schede persona**: la domanda di trasporto di una persona, **una scheda per verso** (l'andata e il ritorno hanno Numeri diversi), con
le sue **versioni**; le **persone**; le **scelte della ditta** (l'orario e chi fa il viaggio), fuori dalle versioni; le **sospensioni**; le
**eccezioni alla consegna**. Lo scrivono solo i comandi (`kzero leggi-schede-persona` e i comandi a mano, sotto); facoltativo; solo nel livello
"completo" (K-CTR-019 variante 11). Schemi: [docs/schema/schede_persona.v7.schema.json](schema/schede_persona.v7.schema.json) (versione
attuale, K-040: i `luoghi_ricordati`), [docs/schema/schede_persona.v6.schema.json](schema/schede_persona.v6.schema.json) (versione 6, ancora
letta, K-038: nelle regole dei `legami` il completamento della catena, `scheda_b` o `altra_ditta`; senza i luoghi ricordati: lo schema la
ferma), [docs/schema/schede_persona.v5.schema.json](schema/schede_persona.v5.schema.json) (versione 5, ancora letta, K-037: i `visti_ora` di ogni
scheda; senza catena: lo schema la ferma), [docs/schema/schede_persona.v4.schema.json](schema/schede_persona.v4.schema.json) (versione 4,
ancora letta, K-034: i `legami` delle schede persona con le schede servizio),
[docs/schema/schede_persona.v3.schema.json](schema/schede_persona.v3.schema.json) (versione 3, ancora letta, K-033: le `case`, i `punti` fuori
casa, gli `indirizzi_scritti` e gli `indirizzi_visti`; nelle `consegne` i `giorni`, il `punto` e gli `accorciamenti`),
[docs/schema/schede_persona.v2.schema.json](schema/schede_persona.v2.schema.json) (versione 2, ancora letta, K-032: le
`deroghe` alla finestra oraria del centro) e [docs/schema/schede_persona.v1.schema.json](schema/schede_persona.v1.schema.json) (versione 1,
ancora letta); il primo comando che scrive le schede persona scrive il file alla versione 7.

**Riservatezza (D3 dell'arbitro).** Una scheda persona dice che quella persona ha bisogno di un trasporto speciale, quindi **ogni persona e
ogni scheda sono legate** (come chi va in un luogo sensibile): il nome, i testi e gli indirizzi dei lati stanno nella sezione dei legati della
cassaforte e si vedono solo con i dati personali e particolari insieme; `attrezzato`, `accompagnatore`, `accompagnatore_di`, il tipo e le
eccezioni alla consegna sono dati particolari. Scrivere le schede persona vuole tutti e due i permessi. Nei messaggi dei controlli solo i
codici.

**I luoghi privati delle schede utente** (K-040). Un luogo privato porta a porta (`luoghi_privati` di tipo `porta_a_porta`; mai un luogo
pubblico, mai un ricovero) che e' la partenza o l'arrivo (tipo `luogo`) di una versione presente di una scheda utente (ogni versione di ogni
scheda, non solo l'ultima) e' **legato** come le case e i punti delle persone: il suo indirizzo si vede solo con i dati personali e
particolari insieme, anche senza luoghi sensibili e con `porta_a_porta_sensibile` falso, e i passeggeri e gli utenti dell'elenco che vi
salgono o scendono diventano legati anche loro (con `porta_a_porta_sensibile` falso chi ha i soli dati personali vede quindi meno nomi: e'
voluto). Quando una scheda utente smette di usarlo il luogo **resta legato per sempre** (decisione del supervisore del 12/12):
`luoghi_ricordati` (versione 7) e' l'elenco dei luoghi privati porta a porta dei lati delle versioni andate (sostituite da una lettura o da
`kzero cambia-scheda-persona`, tolte da `kzero togli-scheda-persona`, con o senza `--tutte`) e dei luoghi dei legami (A e parte B, sale e
scende, tutta la storia) cancellati quando la scheda se ne va (`--tutte`, oppure l'ultima versione rimasta). K-Zero lo scrive in ordine e
senza doppioni, solo se non e' vuoto, e lo **allunga soltanto**: non toglie mai un codice (nemmeno quando il luogo torna in una versione
presente) e non cancella mai il luogo da luoghi.json (l'elenco e' un uso del luogo: `kzero punto-persona --togli` lo lascia). Se e quando
cancellarlo lo decide la ditta, a mano, quando nessun altro dato lo usa. **Un codice dell'elenco che non c'e' (piu') in luoghi.json, di un
luogo pubblico o di un ricovero** (un file scritto a mano) non lega niente e non e' un errore: nessun problema, nessun rifiuto (D3
dell'arbitro). La lettura del file del committente e i comandi non si fermano mai per i luoghi ricordati. Le uscite lo dicono **solo con il
codice**, con qualunque permesso (mai l'indirizzo, mai il nome del luogo): `luoghi_ricordati` (i luoghi ricordati da quel comando o da quella
lettura, anche se gia' ricordati prima) nella [scheda_persona versione 8](schema/scheda_persona.v8.schema.json) e nella
[lettura_schede_persona versione 2](schema/lettura_schede_persona.v2.schema.json) (la versione 1 tra quelle non piu' prodotte) e, nel testo,
una riga per luogo: "Il luogo privato X resta in luoghi.json, legato (...): una scheda utente l'ha usato. Si cancella solo a mano, se nessun
altro dato lo usa."; dopo `kzero punto-persona --togli` `luogo.ricordato` e la riga "E' tra i luoghi ricordati delle schede utente: resta
nascosto per sempre; si cancella solo a mano.".

| Campo | Obbl. | Classe | Significato |
|---|---|---|---|
| `persone_ultimo_numero`, `schede_ultimo_numero` | si' | comune | L'ultimo codice dato (`PT-000001`, `SP-000001` = 1): i codici non si riusano mai |
| `persone[].codice` | si' | comune | `PT-000001`, dato dal programma |
| `persone[].nome` | si' | personale (legato) | "Cognome, Nome" come nel file |
| `persone[].unita_a` | no | comune | La stessa persona di un'altra, **confermata da una persona** (`kzero stessa-persona` o `--stessa-persona`): le schede sono passate a lei, il codice resta e non torna |
| `persone[].nata` | si' | comune | `da` (`file` o `a_mano`), la data, il riferimento, l'utente |
| `decisioni[]` | no | comune | `persona`, `altra`, `stessa` (si' = unite; no = persone diverse: l'avviso K-CTR-210 non torna per la coppia), la data, il riferimento, l'utente |
| `schede[].codice`, `committente`, `contratto`, `profilo` | si' (`profilo` no) | comune | `SP-000001`; il committente e il contratto; il profilo con cui si e' letta (manca: scritta a mano) |
| `schede[].numero`, `anno` | no | comune | Il Numero del committente e il primo anno: **con il committente riconoscono la scheda** nelle letture dopo |
| `schede[].persona` | si' | comune | La persona (`PT-000001`) |
| `schede[].versioni[]` | si' | comune | `numero`, `dal` e `al` (i giorni in cui vale in K-Zero), `al_prima` e `tolte[]` (come le schede del committente, K-025), `origine` (`file` o `a_mano`), `scelta` e `scelta_da` (da quando vale: attivazione, presa in carico o una data, e chi l'ha scelto), la data, il riferimento, l'utente |
| `...versioni[].scheda` | si' | comune | La scheda come la scrive il committente: `dal`, `al`, `rinnovo` (manca = non scritto), `verso`, `partenza` e `arrivo`, `giorni[]` (il giorno con l'`arrivo` e/o la `partenza` del committente), `ditte[]` (il `testo` del file e l'`azienda` riconosciuta), `chi` (`fa`: `nostra`, `altra` con l'`azienda` o il `nome`, `da_decidere`) |
| `...scheda.partenza`, `arrivo` | si' | comune (`testo`, `indirizzo`: personale, legato) | `tipo`: `casa`, `luogo` (con `luogo` e `riconosciuto`: `scuola`, `codice_esterno`, `nome`, `codice` scritto a mano) o `testo` (il testo del file, non riconosciuto); `indirizzo` (`via`, `via2`, `citta`, `valle`) come nel file |
| `...scheda.attrezzato`, `accompagnatore`, `accompagnatore_di`, `tipo` | no | particolare | Scheda attrezzata, con l'accompagnatore (e di chi, dal profilo), il tipo; manca = non scritto |
| `schede[].orari[]` | no | comune | Le scelte della ditta sull'orario, per giorno della settimana, da `dal`: `stato` (`provvisorio`, `confermato`, `cambiato` con l'`orario` della ditta) e l'`orario_committente` di quel momento (per l'avviso K-CTR-209) |
| `schede[].visti_ora[]` | no (v5) | comune (`motivo`: particolare) | K-037: i **visti sull'ora** (`kzero orario-visto`): `giorno` (della settimana), `dal`, `scheda_servizio` (l'ID, come nei legami), `luogo` e `volta` (il passaggio), `ora_scheda` e `orario_ditta` (le due ore viste), la data, il riferimento, l'utente, `motivo` (perche' va bene cosi': particolare, puo' dire la salute). Chiave: `giorno` e `dal`. Sotto, "Il visto sull'ora" |
| `schede[].chi_fa[]` | no | comune | Le scelte su chi fa il viaggio, per giorno, da `dal`: `fa`, `azienda` o `nome`, e le `ditte_committente` di quel momento |
| `sospensioni[]` | no | comune | `per` (`scheda`, `persona`, `luogo`), `codice`, `dal`, `al`, `motivo` (`chiusura`, `assenza`, `altro`): quei giorni il viaggio non si fa; la scheda resta com'e' |
| `consegne[]` | no | particolare (`autorizzata_da`: personale) | Le eccezioni alla consegna di base (a un responsabile): `persona`, `verso`, `casa` o `luogo`, `documento`, `autorizzata_da`, `dal`, `al`. Senza documento e chi l'ha autorizzata non si scrive. Dalla versione 3 (K-033): `giorni[]` (della settimana; mancano = tutti), `punto` (l'eccezione scritta con un punto, "consegna: nessuno": si toglie prima di togliere il punto), `accorciamenti[]` (`al_prima`, la data, il riferimento, l'utente: un'eccezione si accorcia soltanto, `kzero consegna-persona --fino-al`) |
| `tolte[]` | no | comune | Le versioni tolte con `kzero togli-scheda-persona`: `scheda`, `versioni[]`, `riferimento`, `data` |
| `luoghi_ricordati[]` | no (v7) | comune | K-040: i **luoghi ricordati** delle schede utente: i codici dei luoghi privati porta a porta che una scheda utente ha usato e non usa piu' (il lato di una versione andata, un luogo di un legame cancellato con la scheda). Restano legati per sempre. Solo codici, in ordine e senza doppioni; si allunga soltanto. Sopra, "I luoghi privati delle schede utente" |
| `deroghe[]` | no (v2) | particolare (`autorizzata_da`: personale, legato) | K-032: le **deroghe alla finestra oraria** del centro: `scheda`, `giorni[]` (della settimana), `dal`, `al`, `dalle` e `alle` (la finestra ammessa, mai oltre l'orario del centro), `motivo`, `autorizzata_da`, la data, il riferimento, l'utente. Senza il motivo e chi l'ha autorizzata non si scrive. Sotto, "Finestre dei centri" |
| `case[]` | no (v3) | comune | K-033: la **storia delle case** di una persona: `persona`, `dal`, `casa` (il codice di un luogo privato porta a porta) oppure `nessuna: true` (da quel giorno la casa non e' nota), `anche_per[]` (le persone unite alla persona quel giorno: la voce vale anche per loro), `sostituita` (la data e il riferimento della voce che l'ha sostituita: resta scritta e non conta piu'), la data, il riferimento, l'utente. Solo codici: l'indirizzo sta in luoghi.json |
| `punti[]`, `punti_ultimo_numero` | no (v3) | comune (`documento`: particolare; `documento.autorizzata_da`: personale, legato) | K-033: i **punti fuori casa**: `codice` (`PU-000001`, dato dal programma, mai riusato), `persona`, `verso`, `giorni[]` (mancano = tutti), `dal`, `al`, `luogo` (il codice), `documento` (`testo` e `autorizzata_da`, oppure `nessuno: true`, solo per salire dove il regolamento lo ammette), `accorciamenti[]`, la data, il riferimento, l'utente |
| `indirizzi_scritti[]` | no (v3) | comune | K-033: le correzioni dell'indirizzo di una casa (`kzero indirizzo-casa`): `casa`, `campi[]` (i nomi dei campi cambiati, **mai i valori**), la data, il riferimento, l'utente |
| `indirizzi_visti[]` | no (v3) | comune | K-033: il "visto, va bene" sull'indirizzo che una versione di una scheda scrive diverso da quello della casa (`kzero indirizzo-visto`): `scheda`, `versione`, `casa`, la data, il riferimento, l'utente. L'avviso K-CTR-232 non torna per quella versione e quella casa |
| `legami[]` | no (v4) | comune | K-034: per ogni scheda persona (`scheda`) la **storia dei legami** (`storia[]`) con la scheda servizio su cui la persona viaggia: `dal`, `al` (l'accorciamento di `--fino-al`), `origine` (`proposta` confermata da una persona o `a_mano`), `regole[]` (`scheda_servizio`: l'ID della scheda del committente, mai il Nr, o il codice di una scheda della ditta; `versione` su cui e' confermato; `sale` e `scende`, ognuno `luogo` e `volta`; `giorni[]`, mancano = tutti) o `nessuno: true`, la data, il riferimento, l'utente; `sostituita` (la data e il riferimento della voce nuova), `tolta` (data, riferimento, utente), `accorciamenti[]` (`al_prima`, data, riferimento, utente). Sotto, "Legami persona -> scheda servizio" |

**Per il calcolo di dopo** (K-032 e seguenti, scritto qui come regola): una discesa si pianifica **sempre con la consegna a un responsabile**
(alla porta di casa o al centro), tranne nei giorni di un'eccezione alla consegna valida (dal-al compresi), solo per la persona, il verso e il
luogo dell'eccezione (la casa, o il luogo scritto), e solo se e' il luogo dove la persona scende quel giorno: l'arrivo della versione, cioe'
all'andata il centro o la scuola (un'eccezione con quel luogo) e al ritorno la casa (un'eccezione "a casa") o, dal K-033, il punto fuori casa
del giorno (un'eccezione con il luogo del punto). Un'eccezione scritta per un altro luogo (es. "a casa" all'andata) non vale mai (K-033, punto
0; avviso K-CTR-236); fuori da quei giorni torna la consegna a un responsabile. Nei giorni di una sospensione
(della scheda, della persona o di un suo luogo) il viaggio non si fa. L'orario da usare e' quello della ditta quando c'e' una scelta
(confermato o cambiato), altrimenti quello del committente, provvisorio; chi fa il viaggio e' la scelta a mano, altrimenti la regola scritta
nella versione; solo i viaggi della nostra ditta entrano nei nostri conti.

**La lettura** (`kzero leggi-schede-persona <file.xlsx> <pacchetto chiuso> --profilo P --contratto CT --data AAAA-MM-GG --riferimento ...
--utente U [--validita ...] [--validita-scheda "Numero=valore;..."] [--stessa-persona "Numero=Numero;Numero=PT-000001"] [--scrivi
<pacchetto>]`; `--data` e' la presa in carico). Una riga per scheda e verso; le righe con soli testi vuoti non contano. **Il verso** viene dai
lati: la casa (cella vuota o una parola di `parole_casa`) in partenza = andata, in arrivo = ritorno; **l'ora di riferimento** e' quella
dell'arrivo all'andata, della partenza al ritorno (l'altra si tiene se c'e'). **La scheda si riconosce** dal committente, dal Numero e
dall'anno: nuova = versione 1 (e una persona nuova, a meno di `--stessa-persona`); uguale all'ultima versione = niente; diversa = versione
nuova dalla data scelta (**i giorni prima non cambiano mai**; come il K-025, senza scelta e con il Dal prima della presa in carico la riga si
ferma, K-CTR-205 variante 16). **Una riga che non torna si ferma, le altre vanno avanti; un file con meno righe non toglie niente.**
`--stessa-persona` lega una riga a un'altra riga dello stesso file (es. il ritorno all'andata), a una scheda del pacchetto o a una persona
(`PT-000001`): la persona e' la stessa, confermata da chi scrive il comando; senza, lo stesso nome o un nome simile sono solo un avviso
(K-CTR-210) e il nome diverso di una scheda gia' nota un altro (K-CTR-215). Del file si tiene solo l'impronta, mai il nome.

**I comandi a mano** (i valori sull'ingresso standard, dopo la password, una riga per valore `campo: valore`; scritti male: K-ERR-050), tutti
con `--riferimento ... --data ... --utente U [--scrivi <pacchetto>]`:
- `kzero nuova-scheda-persona --contratto CT [--persona PT] [--dal ...]`: `nome`, `numero`, `anno`, `dal`, `al`, `partenza` e `arrivo`
  (`casa` o il codice di un luogo), `via`, `via2`, `citta`, `valle` (la casa), i giorni con l'ora (`lunedi: 08:30`), `ditte` (separate da
  ";"), `fa` (`nostra`, `ditta AZ-0002`, `altra Nome`, `da decidere`), `rinnovo`, `attrezzato`, `accompagnatore` (`si`, `no` o vuoto),
  `accompagnatore di`, `tipo` (`disabili / disabili`, con `altro: descrizione`);
- `kzero cambia-scheda-persona --scheda SP --dal ...`: una versione nuova dal `--dal`, copia di quella che vale quel giorno con i valori
  scritti (`lunedi: no` toglie un giorno); nome, Numero e anno no. Una lettura dopo, con il file uguale a prima, la lascia (K-CTR-216);
- `kzero togli-scheda-persona --scheda SP [--tutte]`;
- `kzero stessa-persona --persona PT --come PT [--no]`; `kzero cambia-persona --persona PT` (`nome: ...`);
- `kzero orario-persona --scheda SP --dal ... [--togli]` (`lunedi: confermato`, `martedi: 08:10`, `tutti: provvisorio`) e `kzero
  chi-fa-viaggio --scheda SP --dal ... [--togli]` (`lunedi: nostra`, `tutti: da decidere`): una lettura nuova non cancella mai le scelte;
- `kzero sospendi-schede-persona (--scheda SP | --persona PT | --luogo L) --dal ... --al ... [--togli]` (`motivo: chiusura`);
- `kzero consegna-persona --persona PT --dal ... --al ... [--togli]` (`verso`, `luogo: casa` o il codice, `documento`, `autorizzata da`; dal
  K-033 `giorni: lunedi, venerdi` o `tutti`) e `kzero consegna-persona --persona PT --dal ... --fino-al ...` (`verso`, `luogo`): accorcia
  l'eccezione che comincia quel giorno (la revoca dell'autonomia), solo prima della sua fine e non prima del suo primo giorno (per toglierla
  tutta, `--togli`); i giorni prima non cambiano;
- (K-032) `kzero deroga-persona --scheda SP --dal ... --al ...` (`giorni: lunedi, mercoledi` o `giorni: tutti`, `dalle: 09:00`, `alle: 09:45`,
  `motivo: ...`, `autorizzata da: ...`, tutte obbligatorie) e `kzero deroga-persona --scheda SP --dal ... --togli` (toglie la deroga che
  comincia quel giorno). Sotto, "Finestre dei centri";
- (K-033) `kzero casa-persona --persona PT --dal ...` (`casa: CODICE` con le righe dell'indirizzo per un codice nuovo, o `casa: nessuna`),
  `kzero indirizzo-casa --casa CODICE` (le righe dell'indirizzo, a pezzi), `kzero indirizzo-visto --scheda SP [--versione N]` e `kzero
  punto-persona --persona PT --dal ... --al ...` (`verso`, `luogo`, `giorni`, `documento`, `autorizzata da`, `consegna: nessuno`) oppure
  `--punto PU [--togli | --fino-al ...]`. Sotto, "Casa e punto della persona";
- (K-034) `kzero conferma-legami --dal ...` (le righe pronte di `kzero proponi-legami`) e `kzero lega-persona --scheda SP --dal ...` (`regola:
  ...` o `nessuno`; `--togli`, `--fino-al ...`). Sotto, "Legami persona -> scheda servizio".
Legge soltanto: `kzero schede-persona <cartella> [--contratto CT] [--persona PT] [--scheda SP] [--data AAAA-MM-GG]` (con `--data` il viaggio di
quel giorno: l'orario, chi lo fa, la sospensione, la consegna; dal K-032 anche il calendario del luogo e il giudizio dell'orario sulla
finestra). Dal K-032 per ogni versione il luogo che conta e la finestra di ogni giorno (a tratti, quando cambia nel periodo), e le deroghe:
"riservate" senza i dati particolari, sempre, anche quando non ce n'e' nessuna. Dal K-033 con `--data` anche il lato della casa di quel
giorno (sale o scende a casa o al punto; "casa non scritta", "nessuna casa" o "da decidere"), e per la persona la storia delle case, i punti e, con tutti e due i
permessi, gli indirizzi.

### Finestre dei centri (K-032)

Il programma conosce solo le **forme** della finestra; minuti, orari, accordi e deroghe sono dati (regolamenti.json, aziende.json, scuole.json,
schede_persona.json). Vale per le schede persona.

**Il luogo che conta** e' l'arrivo all'andata e la partenza al ritorno (lo stesso dell'ora di riferimento della scheda). La finestra si
controlla se quel luogo e' riconosciuto, ha **una sola** scuola o un solo centro e quella scuola o quel centro ha **un solo** orario quel
giorno; altrimenti "non controllabile" (K-CTR-225), mai una scelta a caso.

**I centri.**
- **Il bordo duro** e' l'orario del giorno del centro, dall'apertura alla chiusura, per i due versi. Nessuna deroga lo supera; un orario fuori
  e' un avviso (K-CTR-219) e il calcolo non lo usa mai.
- **La regola** e' quella del regolamento del contratto della scheda (`finestra_centri`, per il tipo del centro):
  - con la **finestra** (`andata_minuti`, `ritorno_minuti`): all'andata l'arrivo dall'apertura a `andata_minuti` dopo; al ritorno la partenza
    da `ritorno_minuti` prima della chiusura alla chiusura. Gli **accordi** del centro la stringono (`arrivo_entro`; `attesa_concordata`,
    dentro l'orario: arrivo entro `prima_minuti` dall'apertura, partenza da `dopo_minuti` prima della chiusura; piu' larga della regola e'
    l'errore K-CTR-021 varianti 2 e 3); gli **orari autorizzati** del verso la allargano, mai oltre il bordo duro;
  - con l'**orario fisso** (es. le terapie): l'orario della scheda e' l'appuntamento. Andata: arrivo **non dopo** l'appuntamento; ritorno:
    partenza **non prima** della fine della seduta; nessun margine, nessun accordo, nessun orario autorizzato. Che il mezzo sia sul posto
    non dopo la fine della seduta e' una regola scritta qui, che il programma **non controlla** (manca ancora il legame ai giri). Un centro di
    terapie puo' non avere orari (scuole.json versione 2): il bordo duro allora "non si controlla" (K-CTR-225 variante 3), ma la regola vale;
  - senza la regola per il tipo del centro (o senza il regolamento, o senza `finestra_centri`) vale **solo il bordo duro** (avviso K-CTR-224);
    per gli orari della ditta vale anche il suo bordo, se c'e'.
- **Il bordo della ditta** (`aziende.json`, `finestre_centri`, dell'azienda del contratto) stringe la regola, orari autorizzati compresi:
  con la finestra `andata_minuti` e `ritorno_minuti` contati come quelli della regola; con l'orario fisso `anticipo_minuti`, l'arrivo almeno
  tanti minuti prima dell'appuntamento (all'andata si controlla; al ritorno l'anticipo si scrive soltanto, per quando ci sara' il legame ai
  giri). **Solo piu' stretto della regola**: piu' largo, con l'altra forma, su una scuola o due volte e' l'errore K-CTR-223, e con la forma
  sbagliata o su una scuola non vale. Vale solo per gli orari della ditta, mai per quello del committente.

**Le scuole.** Nessun bordo duro e nessun bordo della ditta. La regola sono le **attese**: quella concordata (`attesa_concordata`), se no
quella del regolamento (`attesa_massima_prima_minuti`, `attesa_massima_dopo_minuti`): all'andata l'arrivo da tanti minuti prima dell'inizio
all'inizio (stretto da `arrivo_entro`), al ritorno la partenza dalla fine a tanti minuti dopo; in piu' gli orari autorizzati. Senza attese:
nessuna regola (K-CTR-224 variante 1).

**Le deroghe** (`schede_persona.json` versione 2, `kzero deroga-persona`) sono dati particolari: dicono che una persona ha bisogno di un orario
diverso. Una deroga vale per **la sua scheda**, **i suoi giorni della settimana** e **il suo periodo** (dal-al compresi), con la sua finestra
(dalle-alle), **mai oltre il bordo duro**: il comando la rifiuta se esce dall'orario del centro in un giorno del periodo, se non serve (la
regola ammette gia' tutta la finestra, o non ci sono viaggi nei suoi giorni), se si sovrappone a un'altra deroga della stessa scheda nello
stesso giorno, o se un giorno non e' della scheda in quel periodo (K-ERR-070). Fuori dal suo periodo non conta: dopo la fine l'orario torna
"fuori dalla regola" (K-CTR-220 variante 1, deroga scaduta). Le deroghe si vedono solo con i dati particolari; senza, "riservato" sempre,
anche quando non ce ne sono. "Coperto da deroga" e' un dato particolare; "fuori dalla regola" e' comune.

**L'ora della scheda servizio del legame (K-035).** Una persona legata (K-034) viaggia all'ora della scheda servizio, che puo' essere diversa
dall'orario della persona. Quell'ora si controlla con le stesse regole (il luogo che conta, il bordo duro, la regola con gli accordi e gli
orari autorizzati, le deroghe, il calendario), con queste differenze:
- **quale ora**: all'andata l'ora della riga dove la persona scende, al ritorno quella della riga dove sale; la riga dev'essere nel luogo che
  conta della scheda persona;
- **quali giorni**: solo quelli in cui il legame vale e il viaggio e' della nostra ditta o da decidere; con due legami validi lo stesso giorno
  (K-CTR-244) ognuno con la sua ora;
- **quando**: solo se l'ora della scheda e' **diversa** dall'orario della persona (quello della ditta, se confermato o cambiato; se no quello
  provvisorio del committente). Se e' uguale lo controlla gia' l'orario della persona: niente in piu', mai un avviso doppio;
- **nessun bordo della ditta**: il bordo della ditta vale solo per gli orari che sceglie la ditta, l'ora della scheda la scrive il committente
  (DECISIONI.md).

L'**esito**, per giorno, e' il primo che vale in quest'ordine (D4 dell'arbitro):
1. **da completare**: il legame finisce (andata) o comincia (ritorno) a un punto di trasbordo e l'ora al centro non e' su una nostra scheda:
   nessun completamento, un'altra ditta o la parte B della catena che non vale quel giorno (con la scheda B che vale l'ora e' sulla B: sotto,
   "Sulla scheda B della catena");
2. **luogo diverso**: la riga del legame non e' nel luogo che conta della scheda persona;
3. **uguale** all'orario della persona;
4. **ritorno con l'orario fisso** (es. le terapie): l'ora della riga e' quando arriva il mezzo, non quando la persona esce (la regola "il
   mezzo sul posto non dopo la fine della seduta" non si controlla ancora);
5. **finestra non controllabile**: i casi di K-CTR-225 (luogo non riconosciuto, piu' scuole o centri, piu' orari, nessun orario), con l'avviso
   che c'e' gia';
6. **fuori dal bordo duro**: avviso K-CTR-219 variante 2 (3 sulla scheda B della catena), comune; nessuna deroga lo ammette;
7. **dentro la regola**;
8. **coperto da una deroga** valida quel giorno;
9. **fuori dalla regola**: senza deroga (K-CTR-220 variante 2; 4 sulla scheda B) o dopo la fine della deroga che lo copriva (variante 3; 5
   sulla scheda B; con la data della fine).

I casi 1, 2, 4 e 5 sono "**non controllabile**" con il perche': mai "dentro", mai un avviso falso. Gli avvisi sono uno per scheda persona e
scheda servizio (con la catena: scheda A e scheda B), con il numero dei viaggi, il primo e i giorni della settimana; il posto e' la regola del
legame.

**Sulla scheda B della catena (K-039).** Nei giorni con la catena sulla scheda B che vale (la persona con la nostra ditta o "da decidere")
l'ora al centro e' quella della **riga della scheda B nel luogo che conta**: all'andata dove la persona **scende dalla B**, al ritorno dove
**sale sulla B** (mai la riga della B al trasbordo, mai l'ora della A). Le regole e l'ordine degli esiti sono gli stessi (bordo duro, regola,
deroghe, ritorno con l'orario fisso; "luogo diverso" se la riga della B non e' nel luogo che conta, come per la A), con una sola strada per la scheda e il passaggio dell'ora
(`link_time_card` nel nucleo: la usano le finestre, l'ora diversa, il visto, `kzero orario-visto` e `kzero legami-persona`). Gli avvisi hanno
varianti loro, con la scheda B nei parametri e nel messaggio: K-CTR-219 variante 3, K-CTR-220 varianti 4 e 5, K-CTR-245 varianti 2 e 3; senza
catena non cambiano. Sono uno per **scheda A e scheda B** (come K-CTR-246): la stessa A con due B in giorni diversi da' due avvisi, anche con
le stesse ore. Restano "non controllabile" l'**altra ditta** (l'ora al centro non e' sulle nostre schede) e la **parte B che non vale** quel
giorno. K-CTR-225, 246 e 247 non cambiano; nei giorni con K-CTR-246 (la B passa dal trasbordo prima della A) le finestre sulla B si
controllano lo stesso.

**L'ora mancante** (D1 dell'arbitro): oggi ogni riga di una scheda servizio ha la sua ora (la lettura la vuole), quindi il caso non esiste. Se
un mandato rendera' facoltativa l'ora della riga, il controllo dira' "non controllabile: ora mancante", mai "dentro" e mai un avviso.

**Chi vede cosa.** "Fuori dalla regola" e "fuori dall'orario del centro" sono comuni; "coperto da una deroga", "dopo la fine della deroga",
"senza deroga" e le date della deroga sono **particolari**. Senza i dati particolari (permesso o parametro) l'esito e' "fuori dalla regola" con
la deroga "riservata", sempre nella stessa forma, i periodi di `kzero legami-persona` **non si spezzano mai** all'inizio o alla fine di una
deroga e K-CTR-220 varianti 2 e 3 si contano soltanto. Una prova per differenza lo controlla (docs/sicurezza.md).

**L'ora diversa (K-037).** Nei giorni in cui il legame vale (nostra ditta o da decidere; con due legami validi lo stesso giorno ognuno con la
sua ora) l'ora della scheda servizio (la stessa di sopra) si confronta con l'**orario della ditta** sulla scheda persona, cioe' l'orario
confermato o cambiato dalla ditta quel giorno. **Nessuna tolleranza**: un minuto e' diverso. L'esito "ora", per giorno, e' il primo che vale in
quest'ordine (D3 dell'arbitro, DECISIONI.md):
1. **da completare** (non controllabile): il legame finisce o comincia a un punto di trasbordo e l'ora al centro non e' su una nostra scheda
   (nessun completamento, un'altra ditta, la parte B che non vale quel giorno; con la scheda B che vale l'ora e' quella della B, K-039);
2. **luogo diverso** (non controllabile): la riga non e' nel luogo che conta, o quel luogo non e' riconosciuto;
3. **orario provvisorio**: quel giorno l'orario della persona e' quello provvisorio del committente; nessun confronto, anche con le ore uguali;
4. **uguale**: l'ora della scheda e' l'orario della ditta;
5. **ritorno con l'orario fisso** (non controllabile): l'ora della riga e' quando arriva il mezzo, non quando la persona esce;
6. **diversa**: avviso K-CTR-245 (comune; variante 0 all'andata, 1 al ritorno; 2 e 3 sulla scheda B della catena).

L'esito viene **soltanto dalle due ore** e dai casi non controllabili qui sopra: mai dalle deroghe, dal bordo duro o dalla regola. Nei casi
di K-CTR-225 (la finestra non si controlla) le due ore si confrontano lo stesso; un'ora prima dell'apertura da' K-CTR-245 e K-CTR-219
variante 2 insieme. K-CTR-245 e' uno per scheda persona, scheda servizio (con la catena: scheda A e scheda B), passaggio (luogo e volta: con
la catena quello della B al centro) e coppia di ore, con i viaggi contati, il primo giorno e i giorni della settimana; il posto e' la regola
del legame. Esce (verificato nel K-041, con la scheda A e con la B) in `kzero controlla` e nei problemi dei comandi che scrivono su quella
scheda persona o persona, mai in `kzero confronta-schede`, come le finestre sull'ora della scheda. Il visto sull'ora (sotto) la spegne.

**Il visto sull'ora (K-037).** Una persona ha guardato la differenza e va bene cosi': `kzero orario-visto <cartella> --scheda SP --giorno
lunedi --dal AAAA-MM-GG --riferimento "..." --data AAAA-MM-GG --utente CODICE [--scrivi <cartella>]`, con il **motivo** dall'ingresso
standard ("motivo: ...", obbligatorio). Il visto e' per **un giorno della settimana**, da `dal`, e scrive quello che la persona ha visto: la
scheda servizio del legame (l'ID, mai la versione), il passaggio (luogo e volta), l'ora della scheda e l'orario della ditta, presi dal
**primo giorno valido** da `--dal` (di quel giorno della settimana, in cui il legame vale: nostra ditta o da decidere). Con la catena sulla
scheda B che vale (K-039) scrive la **scheda B** e il suo passaggio al centro, con le ore della B: la stessa strada dell'avviso. Il comando
rifiuta (K-ERR-075): nessun giorno valido; il primo giorno valido senza l'ora diversa (il messaggio dice il primo giorno che ce l'ha, se
c'e'; con la catena anche l'altra ditta e la parte B che non vale quel giorno); il motivo vuoto; un altro visto con lo stesso giorno e lo
stesso `dal`. Un'ora fuori dal bordo duro non si rifiuta: il messaggio dice che K-CTR-219 resta. Le regole (una sola, `time_seen_states` nel
nucleo):
- **spegne soltanto K-CTR-245**, nei giorni in cui vale e solo per gli stessi valori (scheda servizio, passaggio, le due ore); K-CTR-219,
  K-CTR-220 e gli altri controlli restano;
- vale **fino al primo cambio**: il primo giorno valido di quel giorno della settimana, da `dal` in poi, con un esito diverso da "diversa" con
  gli stessi valori (un'altra scheda servizio, un altro passaggio, un'altra ora della scheda o un altro orario della ditta, l'orario tornato
  provvisorio, uguale, non controllabile) lo **finisce**. Il primo cambio si cerca **anche prima del periodo del pacchetto**. Un visto finito
  **non rivive**, anche se i valori tornano: serve un visto nuovo;
- i **giorni senza legame valido si saltano** (P5 dell'arbitro): un giorno fatto da un'altra ditta, sospeso o in cui la scheda servizio non
  gira non chiude il visto e non e' coperto. Dal K-039 (D2 dell'arbitro) si salta anche un giorno in cui la **parte B** della catena non vale
  (non chiude e non copre); la catena con un'**altra ditta** al trasbordo invece e' un cambio che lo finisce;
- con la catena il visto e' **agganciato alla scheda B** e al suo passaggio al centro (K-039): finisce se cambia la scheda B, la volta o il
  luogo, anche con le stesse ore; un visto con le ore della scheda A non vale per la B (finisce il primo giorno della catena). Il limite
  accettato (D4 dell'arbitro, DECISIONI.md): il visto parla dell'ora al centro sulla scheda di quell'ora; un cambio della sola scheda A non
  lo chiude, e la stessa scheda allo stesso passaggio con le stesse ore e' lo stesso visto, che sia A o B;
- un visto con un `dal` piu' recente dello stesso giorno della settimana **chiude** quello di prima dal suo `dal`; tolto con `--togli`, quello
  di prima torna, se non era gia' finito;
- se la scheda servizio non e' piu' nel registro (il pacchetto intero), il visto e' **finito, senza data** ("la scheda servizio non e' piu'
  nel registro"), non e' un errore (D1 dell'arbitro). Il limite: rimessa la stessa scheda (lo stesso ID), il visto torna (DECISIONI.md);
- `--togli` (con `--giorno` e `--dal`) toglie il visto **e il suo motivo**, anche dalla cassaforte: non resta scritto (DECISIONI.md).
Problemi (K-CTR-214): variante 16 (comune) un altro visto con lo stesso giorno e lo stesso `dal`, la volta 0, l'ora della scheda uguale
all'orario della ditta; variante 17 (particolare) il motivo che manca o e' vuoto, solo per chi puo' leggere il motivo (senza i dati
particolari il motivo e' "non noto", mai "mancante"). Forma sbagliata e campi mancanti li ferma lo schema. Il motivo si vede solo con i dati
particolari; senza, "motivo riservato" sempre nella stessa forma, anche quando nel file manca (P8). I periodi di `kzero legami-persona` si
spezzano al `dal` del visto e alla sua fine (dati comuni), **mai sul motivo ne' sulle deroghe** (P9). Il registro degli accessi scrive
l'azione, mai il motivo.

**La regola per il calcolo** (scritta qui per il calcolo dei giri; oggi la seguono i controlli e i comandi):
- il calcolo usa un orario **solo se e' dentro la regola** (accordi, orari autorizzati e bordo della ditta compresi) **o dentro una deroga
  valida** quel giorno;
- **fuori dal bordo duro mai**, nemmeno con una deroga;
- un orario **provvisorio del committente fuori dalla regola** e senza deroga **non si usa**: e' un **"orario da confermare"** (K-CTR-221),
  finche' la ditta non sceglie un orario (`kzero orario-persona`) o non c'e' una deroga;
- **senza regola** basta il bordo duro;
- una finestra **non controllabile** da' un risultato "non verificato", mai "dentro";
- l'**ora della scheda servizio** di un legame (K-035) **fuori dal bordo duro non si usa mai**, nemmeno con una deroga; un esito non
  controllabile e' "non verificato", mai "dentro".

**I comandi.** `kzero orario-persona` controlla gli orari della ditta (confermati o cambiati) dal `--dal` alla fine della versione che vale
quel giorno: un orario fuori dal bordo duro, o fuori dalla regola senza una deroga che lo ammetta, ferma il comando (K-ERR-071, niente
cambia: prima la deroga, poi l'orario); `--togli` non controlla nulla. **La lettura del file del committente non rifiuta mai** per la
finestra: un orario del committente fuori dall'orario del centro o dalla regola e' solo un avviso (K-CTR-219 variante 1, K-CTR-221).

**Il calendario.** Il calendario della scuola o del centro del luogo che conta (`scuole.json` versione 2, `calendario`) dice i giorni di
apertura: in un giorno chiuso la scheda non ha viaggio (come una sospensione, ma la scheda resta com'e'); fuori dal periodo del calendario, o
senza, il viaggio si conta come senza calendario (avviso K-CTR-226). Una sospensione per luogo (`kzero sospendi-schede-persona --luogo`)
resta valida anche con il calendario; se non toglie nessun giorno in piu' del calendario e' un avviso (K-CTR-227): si puo' togliere, non
smette mai di valere da sola.

### Casa e punto della persona (K-033)

Il programma conosce solo le **forme**: la casa di un giorno, il punto fuori casa, il documento della famiglia, la consegna. Gli indirizzi, i
documenti e le regole dei committenti sono dati (luoghi.json, schede_persona.json, regolamenti.json). Vale per le schede persona.

**La casa** e' un luogo privato porta a porta di luoghi.json (sopra, "Le case e i punti delle schede persona"). La **storia delle case** di una
persona (`case[]`) e' come quella dei punti degli utenti dell'elenco (K-027): una voce dal giorno D vale da D fino alla voce dopo; una voce
nuova dal giorno D **sostituisce** le voci che cominciavano da D in poi (restano scritte, `sostituita`) e **non cambia mai i giorni prima di
D** (un trasloco e' una casa nuova da un giorno). `casa: nessuna` dice che da quel giorno la casa non e' nota. Due persone possono avere la
stessa casa (es. fratelli): il comando lo dice. La lettura del file del committente **non scrive mai la casa**: l'indirizzo della scheda resta
quello del file (nel lato della casa della versione) e, se e' diverso da quello della casa, e' l'avviso K-CTR-232 (per le versioni che la
lettura scrive e in `kzero controlla`). Uguale vuol dire la stessa via, senza civico o con il civico della casa (con uno qualunque se la casa
non lo ha ancora), e la citta' uguale al comune o alla frazione; maiuscole, accenti, punteggiatura e spazi non contano (la normalizzazione
della ricerca dei luoghi, sotto). La casa non cambia mai da sola: un
trasloco (`kzero casa-persona`), una casa sbagliata (`kzero indirizzo-casa`, che corregge l'indirizzo per tutti i giorni) o va bene cosi'
(`kzero indirizzo-visto`, per quella versione: con una versione nuova o un'altra casa l'avviso torna).

**Le persone unite** (`kzero stessa-persona`): ogni persona tiene la sua storia; se nello stesso giorno le case del gruppo sono diverse la
casa e' **"da decidere"** (avviso K-CTR-237), mai una scelta del programma. Una voce scritta dopo sulla persona che resta vale anche per le
persone unite (`anche_per`), dal suo giorno in poi.

**Il punto fuori casa** (`punti[]`, `kzero punto-persona`) e' il luogo dove la persona **sale** (andata) o **scende** (ritorno) **invece che a
casa**, per la persona e il verso, **nei suoi giorni della settimana e nel suo periodo** (dal-al compresi); fuori da li' vale la casa. Il luogo
e' una fermata, un altro luogo pubblico o un luogo privato porta a porta (un codice nuovo, con le righe dell'indirizzo, crea un luogo privato:
P14), mai la casa della persona in tutti i giorni del punto, mai un ricovero. Il comando rifiuta un punto che non servirebbe (nessun viaggio
della persona in quel verso, giorni e periodo parte o arriva a casa) e un punto che si sovrappone a un altro dello stesso verso. Due punti del
gruppo nello stesso giorno e verso (persone unite) sono "da decidere" (K-CTR-237). Un punto **si accorcia soltanto** (`--fino-al`, prima della
sua fine e non prima del suo primo giorno: per toglierlo tutto `--togli`), resta scritto l'accorciamento, i giorni prima non cambiano; per un
documento nuovo si accorcia e se ne scrive uno nuovo dal giorno dopo.

**Il luogo privato del punto tolto** (K-034, punto 0, difetto E1). Un luogo privato porta a porta e' legato solo finche' e' la casa o il
punto di una persona: dopo `--togli` il suo indirizzo si vedrebbe con i soli dati personali. Per questo `--togli` guarda il luogo privato del
punto, cercando il suo codice in **tutti** i file del pacchetto (ogni valore uguale al codice, voci sostituite o accorciate comprese: case,
punti, consegne, sospensioni, punti degli utenti, passeggeri e fermate dei servizi, schede, codici esterni, legami):
- **nessuno lo usa piu'**: il luogo se ne va con il punto, da `luoghi.json` e con il suo indirizzo dalla cassaforte; l'uscita lo dice
  (`luogo.tolto`, dal K-034 nella [scheda_persona versione 4](schema/scheda_persona.v4.schema.json), oggi nella
  [versione 8](schema/scheda_persona.v8.schema.json));
- **qualcuno lo usa** e il luogo resta legato grazie a un altro dato (la casa o il punto di un'altra persona, o il porta a porta sensibile;
  dal K-040 anche il lato di una versione di una scheda utente o l'elenco dei luoghi ricordati, e allora l'uscita lo dice: `luogo.ricordato`):
  il luogo resta;
- **qualcuno lo usa** e il luogo resterebbe senza legame (es. una consegna o la riga di un servizio): il comando rifiuta (K-ERR-073) e dice
  chi lo usa ancora; niente cambia. Prima si cambia o si toglie chi lo usa, poi si toglie il punto.
Un luogo pubblico non si tocca mai.

**Il documento della famiglia** (dato particolare; chi l'ha autorizzato: personale, legato):
- per **scendere** fuori casa serve **sempre** (K-ERR-073 senza): e' chi lascia la persona fuori casa che deve poterlo mostrare;
- per **salire** fuori casa lo dice il regolamento del contratto della scheda, `salita_fuori_casa` (regolamenti.json versione 6): `obbligatorio`
  = il punto non si scrive senza (K-ERR-073; se il regolamento cambia dopo, avviso K-CTR-234); `consigliato` = si scrive, con l'avviso K-CTR-233
  finche' manca; senza la regola, come `consigliato` e l'avviso K-CTR-235. Contano i contratti delle schede i cui viaggi passano dal punto;
  **con piu' schede vince la regola piu' severa**, mai quella di un altro contratto;
- con `--punto PU` si scrive il documento che mancava (una volta: un documento c'e' gia' = rifiuto).

**La consegna** (eccezioni alla consegna, K-031 e punto 0 del K-033). Di base la consegna e' **a un responsabile**. Un'eccezione vale solo
**dove la persona scende quel giorno**: all'andata il centro o la scuola, al ritorno il punto del giorno o, senza punto, la casa; un'eccezione
scritta per un luogo dove la persona non scende mai nei suoi giorni non vale (avviso K-CTR-236 variante 0). Un punto al ritorno con
`consegna: nessuno` scrive anche l'eccezione **legata al punto** (l'autonomia: la persona scende da sola), con lo stesso documento; prima di
togliere il punto si toglie l'eccezione. **L'eccezione "a casa"** vale per la casa del suo primo giorno che ne ha una; dal primo giorno con una
casa diversa (un trasloco, `nessuna`, "da decidere") e' **finita** per il resto del suo periodo, anche se la casa torna quella di prima (avviso
K-CTR-236 variante 1: va riscritta con il documento della famiglia); prima della prima casa vale come prima del K-033. Un'eccezione **si
accorcia soltanto** (`kzero consegna-persona --fino-al`, la revoca: dal giorno dopo torna la consegna a un responsabile), con
l'accorciamento scritto; i giorni prima non cambiano.

**Un limite noto** (P13 dell'arbitro): quando la persona scende in autonomia K-Zero non sa se a casa o alla fermata c'e' un adulto; "adulto
alla discesa" non e' un dato del formato (DIARIO.md, limiti noti del K-033).

**Chi vede cosa** (P15): i codici (la casa del giorno, il luogo del punto, giorni e periodo) sono comuni; gli indirizzi sono legati (tutti e
due i permessi; dal K-040 anche quelli dei luoghi privati delle versioni delle schede utente e dei luoghi ricordati, sopra in
"schede_persona.json"); il documento, chi l'ha autorizzato e le eccezioni sono particolari. Nei messaggi dei controlli solo codici; i controlli che
leggono gli indirizzi (K-CTR-231, 232) senza tutti e due i permessi non sono verificati, quelli sul documento e sulle eccezioni (K-CTR-233,
234, 236) senza i dati particolari si contano soltanto.

### Legami persona -> scheda servizio (K-034)

**Il legame** dice su quale scheda servizio viaggia la persona di una scheda persona: la scheda (del committente, con l'ID, o della ditta), dove
sale e dove scende (il **passaggio**: luogo e volta, perche' una scheda puo' passare piu' volte dallo stesso luogo), in quali giorni della
settimana, da quando. E' un dato **comune** (solo codici, giorni, date, riferimenti) in `schede_persona.json` (`legami`, versione 4); in
`kzero legami-persona` solo la finestra sull'ora della scheda (K-035) ha un pezzo particolare, la deroga (in "Finestre dei centri"). Come i punti degli utenti dell'elenco (K-027): **K-Zero propone, una persona conferma**; il programma non lega, non
sposta e non riaggancia mai da solo.

**La storia.** Una voce dal giorno D vale da D fino alla voce dopo (o fino al suo `al`); una voce nuova dal giorno D **sostituisce** le voci che
cominciavano da D in poi (restano scritte, `sostituita`) e **non cambia mai i giorni prima di D**. `nessuno` dice che da quel giorno la persona
non e' legata. `--fino-al` **accorcia soltanto** la voce in vigore quel giorno (resta scritto l'accorciamento: l'`al` di prima, la data, il
riferimento, l'utente). `--togli` toglie la voce scritta per errore: **resta scritta, segnata "tolta"** (data, riferimento, utente), non conta
piu' e **non si ripristina** (si scrive una voce nuova; D3 dell'arbitro). `kzero legami-persona` mostra anche le voci tolte e sostituite. Una
scheda persona tolta del tutto (`kzero togli-scheda-persona --tutte`) porta via anche i suoi legami, e l'uscita lo dice: mai legami di una
scheda persona che non c'e'.

**Quando un legame vale** (un giorno in cui la persona viaggia con la nostra ditta): la regola del giorno c'e'; la scheda servizio e' nel
registro, dello **stesso committente e della stessa azienda** del contratto della scheda persona (controllato ogni giorno); non e' sostituita da
una scheda della ditta accettata ne' fuori dai conti (`CardCounting`, K-029); ha una versione in vigore e quel giorno **gira** (calendario e
interruzioni, come i punti del K-027, nello stesso ordine: prima sostituita o fuori dai conti, poi "non gira"); la versione passa dai due
luoghi lo stesso numero di volte della versione confermata e la salita viene prima della discesa; il luogo dove sale (andata) o scende
(ritorno) e' ancora la **casa o il punto del giorno** della persona (K-033), l'altro e' ancora il luogo della scheda persona, oppure un **punto
di trasbordo autorizzato** (il legame e' "da completare": si completa con la catena, sotto; senza il completamento K-CTR-241). Se no, il
legame quel giorno **non conta** (K-CTR-238, 239) e resta com'e'. Senza nessuna regola quel giorno: K-CTR-240, solo li'.

**La proposta** (`kzero proponi-legami <cartella> --dal AAAA-MM-GG [--scheda SP | --persona PT] [--tutti]`, legge soltanto): per ogni scheda
persona con viaggi della nostra ditta e senza legame il `--dal` (con `--tutti` anche con il legame), sulla **versione in vigore il --dal e sui
suoi giorni della settimana** (mai un solo giorno di calendario: un `--dal` in vacanza non da' una proposta vuota falsa), le schede servizio
dello stesso committente e della stessa azienda che passano dal luogo dove la persona sale e poi da quello dove scende, ordinate per vicinanza
all'orario della persona, **nessuna esclusa**. Le righe pronte solo per i giorni con un candidato solo. Senza candidati, se una scheda passa da
un luogo privato che non e' la casa ne' il punto di nessuno (persone delle schede persona, punti fuori casa compresi, e utenti dell'elenco) e
poi dal luogo della persona (all'andata), o dal luogo della persona e poi da quel luogo privato (al ritorno, dove la casa viene dopo): forse la
stessa casa con due codici (K-CTR-243, una variante per verso), mai unita da sola.

**La conferma** (`kzero conferma-legami <pacchetto chiuso> --dal AAAA-MM-GG`, le righe pronte sull'ingresso standard, una per riga: `SP-000001:
<scheda> / <luogo> / <volta> -> <luogo> / <volta> [/ giorni]`): ogni riga dev'essere ancora un candidato il `--dal`, se no niente e' scritto;
nessuna conferma "di tutto". **A mano** (`kzero lega-persona <pacchetto chiuso> --scheda SP --dal AAAA-MM-GG`, righe `regola: <scheda> / <luogo
dove sale> [/ volta] -> <luogo dove scende> [/ volta] [/ lunedi, martedi]` oppure `nessuno`; `--togli`, `--fino-al AAAA-MM-GG`): rifiuta una
regola senza nessun giorno valido (altro committente o azienda, passaggi che non ci sono o al contrario, un luogo che non e' quello della
persona ne' un trasbordo autorizzato). Tutti con `--riferimento ... --data ... --utente U [--scrivi <pacchetto>]`; scritti male: K-ERR-050.

**Nel confronto e nei posti** (`kzero confronta-schede`, `kzero posti-liberi`, `kzero controlla`): una persona legata con un legame valido
**ha diritto al servizio** e si conta come chi ha il punto: sale e scende ai passaggi del legame (fino al trasbordo all'andata, dal trasbordo al
ritorno; dal K-042 con la catena sulla scheda B che vale anche sulla B, dal trasbordo al centro e al ritorno dal centro al trasbordo),
**una volta per persona** (il codice della persona che resta dopo un'unione), sui tratti di tutti i suoi legami validi, in un elenco
suo (`persone_legate`), mai tra gli utenti dell'elenco, mai tra sbloccati o doppie. Due legami validi diversi della stessa persona nello
stesso giorno e verso: K-CTR-244, "da decidere". Nei giorni in cui chi fa il viaggio e' da decidere il legame valido conta (il lato prudente).
**Senza utenti dell'elenco** sulla scheda quel giorno, ma con l'elenco del committente: il conto "secondo i punti" e' completo con le sole
persone legate (`nessun_utente_elenco`). **Senza l'elenco del committente** quel giorno (anche fuori dal suo anno scolastico): il conto non e'
completo, "almeno N" (le sole persone legate), e nel JSON i liberi secondo i punti sono `null` con `elenco_mancante: true` (un numero vuol dire
sempre un conto completo); il confronto in quei giorni non si fa, come prima. Il numero piu' prudente resta il massimo tra la scheda e i punti.

**Chi vede cosa.** Il legame e' comune, ma i **luoghi privati porta a porta usati da un legame** (anche nelle voci tolte e sostituite) sono
**legati** come le case e i punti delle persone (`LegameSensibile`, cambio 10 dell'arbitro): il loro indirizzo si vede solo con i dati
personali e particolari insieme, per sempre (docs/sicurezza.md): dal K-040 anche quando la scheda persona se ne va con i suoi legami
(`kzero togli-scheda-persona`), perche' prima di cancellarli i loro luoghi passano nei `luoghi_ricordati`. Per questo `kzero punto-persona
--punto PU --togli` di un punto usato da un legame e' accettato: il luogo resta, legato. K-CTR-242 (l'accompagnatore della scheda persona) e' un dato particolare: senza i dati
particolari si conta soltanto.

Legge soltanto: `kzero legami-persona <cartella> [--scheda SP | --persona PT] [--dal ... --al ...]`: la storia com'e' scritta e, nel periodo
(senza `--dal`, quello del pacchetto), per giorno della settimana e periodo, la scheda servizio e i due passaggi con le loro ore, o perche' il
legame non vale, o che manca; dal K-035, per ogni periodo in cui il legame vale, la **finestra sull'ora della scheda** (l'esito e perche',
in "Finestre dei centri"; la deroga solo con i dati particolari); dal K-037 l'esito **"ora"** (diversa con l'avviso K-CTR-245 o con il visto
che lo spegne, uguale, provvisorio, non controllabile) e, per ogni scheda persona, i **visti sull'ora** con il loro stato (vale, finito con il
giorno e il perche', chiuso dal visto dopo, scheda servizio tolta; il motivo solo con i dati particolari).

**La catena A -> B** (K-038). Un legame da completare (la scheda A finisce all'andata, o comincia al ritorno, a un punto di trasbordo
autorizzato) si completa **nella sua regola**, mai in una voce a parte:
- con la **scheda B** (`scheda_b`: la scheda, la versione confermata, dove sale e dove scende, come la A): all'andata sale al punto di
  trasbordo dove la A finisce e scende al luogo della scheda persona; al ritorno sale al luogo della scheda persona e scende al trasbordo
  dove la A comincia. **Stesse regole della A**: nel registro, dello stesso committente e della stessa azienda del contratto della scheda
  persona, con una versione in vigore che gira quel giorno, non sostituita ne' fuori dai conti, i passaggi che ci sono lo stesso numero di
  volte e la salita prima della discesa; mai riagganciata da sola. Una B uguale alla A nell'ora (ore uguali al trasbordo) va bene: nessun
  margine (D1 dell'arbitro; una riga ha un'ora sola, non e' il tempo vero a terra);
- con un'**altra ditta** (`altra_ditta`, l'azienda facoltativa: da `aziende.json`, mai quella del contratto della scheda persona, anche se e'
  un'altra ditta dello stesso pacchetto): all'andata la persona e' consegnata al trasbordo, al ritorno e' ricevuta li'.
Le due cose mai insieme. Nelle righe di `kzero lega-persona` e `kzero conferma-legami` il completamento e' una **coda** dopo i giorni:
`/ scheda b: <scheda> / <luogo> [/ volta] -> <luogo> [/ volta]` oppure `/ altra ditta` o `/ altra ditta: <azienda>`. La coda si riconosce
dalla parola chiave dopo "/" (P2 dell'arbitro: il ";" puo' stare nell'ID di una scheda). La proposta (`kzero proponi-legami`) cerca le schede
B anche senza `--tutti` per ogni legame da completare il `--dal`, in ordine di attesa al trasbordo (la piu' corta), poi di vicinanza
all'orario della persona al centro, poi di codice e righe; mai una B che passa dal trasbordo prima della A, mai una B di un altro committente
o di un'altra azienda; le righe pronte con la coda solo nei giorni con una B sola. `kzero conferma-legami` completa le regole della voce in
vigore il `--dal` e tiene il resto com'era (anche l'`al`, P12); una voce che conta dopo il `--dal` ferma tutto (K-ERR-074). Rifiuti di
`kzero lega-persona` (K-ERR-074): una B senza nessun giorno valido (di un altro committente o azienda, al contrario, su un altro trasbordo),
l'altra ditta uguale alla nostra azienda o che non c'e', un completamento su una regola che non finisce (o comincia) a un trasbordo.

Nei giorni in cui il legame vale e la persona viaggia con la nostra ditta (o da decidere) la parte B si controlla giorno per giorno: se non
vale (K-CTR-238 varianti 8 ... 14, K-CTR-239 varianti 3 ... 5, con la scheda B nel messaggio) la persona resta contata sulla A fino al (o dal)
trasbordo. Una B che passa dal trasbordo prima della A: K-CTR-246. Un'attesa al trasbordo oltre un massimo: K-CTR-248 (sotto, "L'attesa
massima al trasbordo"). Una catena su un trasbordo autorizzato solo a voce: K-CTR-247 (K-CTR-241 solo senza il completamento). Dal K-039, con la scheda B che vale, le finestre (K-035), l'ora diversa e il visto sull'ora (K-037) sono **sulla
scheda B** (sopra, "Sulla scheda B della catena"); con l'altra ditta o la parte B che non vale restano "non controllabile" (perche':
`altra_ditta`, `parte_b_non_vale`) e `kzero orario-visto` rifiuta (K-ERR-075). I **luoghi privati della parte B** (in tutta la storia) sono
legati come quelli della A. `kzero legami-persona` mostra la catena per giorno e periodo: la A con la sua ora al trasbordo; la B con le
ore al trasbordo e al centro e
l'**attesa** in minuti (andata: la B meno la A; ritorno: la A meno la B; negativa quando la B passa prima della A) e, dal K-041, accanto
all'attesa i **due massimi** (del committente, con il regolamento e la fonte; della ditta, con l'azienda; "nessuno" senza massimo) e
l'avviso K-CTR-248 quando l'attesa li supera, oppure "consegnata a" (andata) o "ricevuta da" (ritorno) un'altra ditta, oppure perche' la
parte B non vale quel giorno (con l'altra ditta e con la parte B che non vale nessuna attesa e nessun massimo); stati `catena` e
`altra_ditta` accanto a `vale`, `da_completare`, `non_vale`, `nessun_legame`.

**Posti e confronto con la catena** (K-042). Nei giorni in cui la parte B vale (anche quelli da decidere e quelli bloccati, anche con
K-CTR-246) la persona e' a bordo anche della scheda B, dalla riga dove sale a quella dove scende: all'andata dal trasbordo al centro, al ritorno
dal centro al trasbordo; mai prima del trasbordo, mai dopo il centro; una volta per persona e per tratto, tra le persone legate
(`persone_legate` di `kzero posti-liberi`). Mai con l'altra ditta (dopo il trasbordo non e' su nessuna scheda, nemmeno di un'altra ditta), mai
con la parte B che non vale o con il legame da completare (la persona resta sulla A fino al, o dal, trasbordo). In `kzero confronta-schede
--scheda <la B>` sale al trasbordo e scende al centro (al ritorno il contrario): dove la B la scrive al trasbordo K-CTR-182 non esce per lei,
dove scrive 0 esce K-CTR-181 variante 0 (la variante 1 solo dove scendono utenti dell'elenco per quella scuola). La carrozzina della persona
(K-CTR-199 variante 1) esce anche sulla B. **La regola contro il doppio**: la coincidenza del K-028 (K-CTR-200) non conta una seconda volta chi
e' gia' sulla B dal suo legame.
- **Per ogni scheda A**: da chi arriva (St. Scar. dell'ultima riga all'andata, St. Car. della prima al ritorno) si tolgono le **persone** (non
  le schede persona) con la catena completa che scendono (al ritorno salgono) da quella A proprio alla riga che la coincidenza conta (non a
  un'altra riga dello stesso ultimo passaggio), anche nei giorni bloccati; **mai sotto zero per ogni A** (non sulla somma delle A). La catena e'
  completa per la coincidenza con l'altra ditta o con la parte B che vale e l'attesa non negativa; con la B prima della A (K-CTR-246) no, salvo
  quando la coincidenza sceglie per quella A proprio la B della persona.
- **Su ogni scheda B scelta**, alla riga della coincidenza: dai St. Car. (al ritorno St. Scar.) si tolgono **tutte** le persone che salgono (al
  ritorno scendono) su quella versione a quella riga dal loro legame quel giorno, da qualunque A, anche con la B prima della A; mai sotto
  zero. Non a un'altra volta della stessa B, non su un'altra B.
- Chi manca (arrivano meno contati) e' a bordo della B dal trasbordo alla fine (al ritorno dall'inizio al trasbordo), tra le altre schede, diviso
  tra le A che ne portano (una A ridotta a 0 non ne porta). K-CTR-200 varianti 0 e 1 dicono i numeri come sono scritti e "di cui N contate dal
  loro legame" sugli arrivi e sui contati (quello dei contati comprende anche persone arrivate da A che il messaggio non nomina); la variante 2
  (nessuna B) il numero gia' ridotto, e a 0 non esce.
Posti e confronto sono uguali per ogni utente (il legame e la catena sono dati comuni). I casi dell'arbitro, uno per uno, sono nelle prove
(tests/test_posti_catena.cpp); le scelte in DECISIONI.md, i limiti in DIARIO.md.

**L'attesa massima al trasbordo** (K-041). Quanto la persona puo' aspettare la scheda B al trasbordo lo dicono due massimi, tutti e due
facoltativi e comuni, presi sempre dal **contratto della scheda persona**, mai da quello della scheda A o della B:
- del **committente**: il parametro `attesa_massima_trasbordo_minuti` (forma `valore`, con la fonte) del regolamento del contratto
  (regolamenti.json versione 7; nelle versioni di prima il parametro non c'e' e lo schema lo ferma);
- della **ditta**: il campo `attesa_massima_trasbordo_minuti` dell'azienda del contratto (aziende.json versione 6, un numero intero da 0 a
  1440, accanto al bordo della ditta sulle finestre e non dentro `impostazioni`); il perche' nella `nota` dell'azienda.
Senza il parametro o il campo, o se il contratto o il regolamento non si trovano: "nessuno". Un numero solo per l'andata e il ritorno, 0
ammesso; **nessun minimo** (scelta del K-041: le ore uguali vanno bene, D1 del K-038). L'attesa e' **oltre** il massimo solo quando e'
strettamente maggiore (uguale va bene). Avviso K-CTR-248, negli stessi giorni e con le stesse regole di K-CTR-246 (la parte B che vale quel
giorno; mai con l'altra ditta, mai con la parte B che non vale, mai con l'attesa negativa, che e' solo K-CTR-246): oltre il massimo del
committente varianti 0 (andata) e 1 (ritorno), con il regolamento e la fonte, e questa vince quando l'attesa supera tutti e due; oltre il
solo massimo della ditta varianti 2 (andata) e 3 (ritorno), con l'azienda (es. committente 12, ditta 10, attesa 11: la ditta). Un massimo
della ditta piu' largo di quello del committente non allarga niente (committente 10, ditta 15, attesa 12: il committente). Esce in `kzero
controlla`, nei problemi dei comandi che scrivono e in `kzero confronta-schede --scheda <scheda A>` (non con la scheda B, come K-CTR-246);
`kzero legami-persona` mostra i due massimi accanto all'attesa (`limite_committente` con i minuti, il regolamento e la fonte;
`limite_ditta` con i minuti e l'azienda; minuti `null` = nessuno; i due oggetti `null` solo con l'altra ditta e con la parte B che non vale)
e in `catena.avviso` K-CTR-246 o K-CTR-248. Restano fuori (DIARIO.md, limiti): `kzero proponi-legami` non segna le B oltre il massimo e
`kzero lega-persona` non dice in quanti giorni l'attesa e' oltre.

**Un limite noto** (DIARIO.md): un alunno dell'elenco che e' anche una persona legata si conta due volte, finche' un mandato non dira' come
riconoscere la stessa persona tra l'elenco e le schede persona (anche sulla scheda B della catena, dove dal K-042 la persona e' contata:
"Posti e confronto con la catena").

Uscite: [proposte_legami versione 2](schema/proposte_legami.v2.schema.json) (`kzero proponi-legami`; dal K-038 le schede B dei legami da
completare; la versione 1 tra quelle non piu' prodotte), [legami_persona versione 6](schema/legami_persona.v6.schema.json) (`kzero
legami-persona`; dal K-041 i due massimi dell'attesa al trasbordo, `limite_committente` e `limite_ditta`, e K-CTR-248 in `catena.avviso`; dal
K-039 la finestra e l'ora sulla scheda B, con `sulla_scheda_b`, e il perche' `catena` non c'e' piu'; dal K-038 la catena; dal K-037 l'esito
"ora" e i visti sull'ora; le versioni 5, 4, 3, 2 e 1 tra quelle non piu' prodotte, con `catena` ancora ammesso nella 4),
[scheda_persona versione 8](schema/scheda_persona.v8.schema.json) (i comandi che scrivono, anche `kzero conferma-legami`, `kzero lega-persona`
con la catena e, dal K-037, `kzero orario-visto` con il visto scritto o tolto e il suo stato; dal K-039 `sulla_scheda_b` nel visto; dal K-040
i `luoghi_ricordati` e `luogo.ricordato`; le versioni 7, 6, 5 e 4 tra quelle non piu' prodotte, con `catena` ancora ammesso nella 6); dal K-034 [posti_liberi versione 3](schema/posti_liberi.v3.schema.json) e
[confronto_schede versione 3](schema/confronto_schede.v3.schema.json) (le persone legate; le versioni 2 tra quelle non piu' prodotte).

## Ricerca dei luoghi per nome o codice esterno

Una fermata si trova per **nome ufficiale**, **nome alternativo** oppure **codice esterno**
(sistema + tipo + codice). Prima del confronto i testi passano per una **normalizzazione fissa**:

1. le lettere latine con segni (accenti, dieresi, cediglie, barre...) diventano lettere semplici maiuscole,
   secondo la tabella qui sotto (es. "ò" diventa "O", "ß" diventa "SS", "ł" diventa "L", "æ" diventa "AE");
2. le lettere a-z diventano maiuscole; i segni staccati (accento scritto come carattere a parte, da U+0300
   a U+036F) si tolgono;
3. punteggiatura, simboli e spazi di ogni tipo diventano uno spazio; gli spazi doppi si riducono a uno,
   quelli all'inizio e alla fine si tolgono. Sono punteggiatura e simboli: tutti i caratteri ASCII che non
   sono lettere o cifre; i segni di Latin-1 da U+0080 a U+00BF (es. «, », °, ª, º, µ) tranne ², ³ e ¹
   (che diventano cifre, vedi tabella); × e ÷; la punteggiatura generale da U+2000 a U+206F (trattini,
   virgolette e apostrofi tipografici, spazi speciali); il segno invisibile U+FEFF;
4. tutto il resto resta com'e': cifre, lettere di altri alfabeti (greco, cirillico...) con le loro maiuscole
   e minuscole, byte che non sono UTF-8.

Esempi: "Pradello, Piazza", "pradello piazza" e "PRADELLO - piazza." diventano tutti `PRADELLO PIAZZA`;
"Cagnò" e "Cagno'" diventano `CAGNO`; "Straße" e "Strasse" diventano `STRASSE`; "Łódź" diventa `LODZ`.
"Pradello P.zza" diventa `PRADELLO P ZZA`: un'abbreviazione resta un nome diverso (va scritta tra i nomi
alternativi).

Esiti della ricerca: **trovato** (un solo luogo), **sconosciuto** (nessuno) oppure **ambiguo** (piu' luoghi:
tutti elencati). Nessuna somiglianza "a occhio": il nome coincide, oppure no. Due fermate con lo stesso nome
o lo stesso codice esterno dopo la normalizzazione sono un errore (K-CTR-018). I luoghi privati (case) non
si cercano per nome.

Nessuna lettera fa fallire la ricerca e due nomi diversi diventano uguali solo come scritto in questa
pagina. Limite noto: le lettere di altri alfabeti non vengono ricondotte all'alfabeto latino ("Αθήνα" e
"Athina" restano diversi) e per loro maiuscole e minuscole contano.

Tabella completa delle lettere trasformate al passo 1 (una prova controlla che coincida con il programma,
riga per riga):

| Lettera | Codice | Diventa |
|---|---|---|
| ² | U+00B2 | 2 |
| ³ | U+00B3 | 3 |
| ¹ | U+00B9 | 1 |
| À | U+00C0 | A |
| Á | U+00C1 | A |
| Â | U+00C2 | A |
| Ã | U+00C3 | A |
| Ä | U+00C4 | A |
| Å | U+00C5 | A |
| Æ | U+00C6 | AE |
| Ç | U+00C7 | C |
| È | U+00C8 | E |
| É | U+00C9 | E |
| Ê | U+00CA | E |
| Ë | U+00CB | E |
| Ì | U+00CC | I |
| Í | U+00CD | I |
| Î | U+00CE | I |
| Ï | U+00CF | I |
| Ð | U+00D0 | D |
| Ñ | U+00D1 | N |
| Ò | U+00D2 | O |
| Ó | U+00D3 | O |
| Ô | U+00D4 | O |
| Õ | U+00D5 | O |
| Ö | U+00D6 | O |
| Ø | U+00D8 | O |
| Ù | U+00D9 | U |
| Ú | U+00DA | U |
| Û | U+00DB | U |
| Ü | U+00DC | U |
| Ý | U+00DD | Y |
| Þ | U+00DE | TH |
| ß | U+00DF | SS |
| à | U+00E0 | A |
| á | U+00E1 | A |
| â | U+00E2 | A |
| ã | U+00E3 | A |
| ä | U+00E4 | A |
| å | U+00E5 | A |
| æ | U+00E6 | AE |
| ç | U+00E7 | C |
| è | U+00E8 | E |
| é | U+00E9 | E |
| ê | U+00EA | E |
| ë | U+00EB | E |
| ì | U+00EC | I |
| í | U+00ED | I |
| î | U+00EE | I |
| ï | U+00EF | I |
| ð | U+00F0 | D |
| ñ | U+00F1 | N |
| ò | U+00F2 | O |
| ó | U+00F3 | O |
| ô | U+00F4 | O |
| õ | U+00F5 | O |
| ö | U+00F6 | O |
| ø | U+00F8 | O |
| ù | U+00F9 | U |
| ú | U+00FA | U |
| û | U+00FB | U |
| ü | U+00FC | U |
| ý | U+00FD | Y |
| þ | U+00FE | TH |
| ÿ | U+00FF | Y |
| Ā | U+0100 | A |
| ā | U+0101 | A |
| Ă | U+0102 | A |
| ă | U+0103 | A |
| Ą | U+0104 | A |
| ą | U+0105 | A |
| Ć | U+0106 | C |
| ć | U+0107 | C |
| Ĉ | U+0108 | C |
| ĉ | U+0109 | C |
| Ċ | U+010A | C |
| ċ | U+010B | C |
| Č | U+010C | C |
| č | U+010D | C |
| Ď | U+010E | D |
| ď | U+010F | D |
| Đ | U+0110 | D |
| đ | U+0111 | D |
| Ē | U+0112 | E |
| ē | U+0113 | E |
| Ĕ | U+0114 | E |
| ĕ | U+0115 | E |
| Ė | U+0116 | E |
| ė | U+0117 | E |
| Ę | U+0118 | E |
| ę | U+0119 | E |
| Ě | U+011A | E |
| ě | U+011B | E |
| Ĝ | U+011C | G |
| ĝ | U+011D | G |
| Ğ | U+011E | G |
| ğ | U+011F | G |
| Ġ | U+0120 | G |
| ġ | U+0121 | G |
| Ģ | U+0122 | G |
| ģ | U+0123 | G |
| Ĥ | U+0124 | H |
| ĥ | U+0125 | H |
| Ħ | U+0126 | H |
| ħ | U+0127 | H |
| Ĩ | U+0128 | I |
| ĩ | U+0129 | I |
| Ī | U+012A | I |
| ī | U+012B | I |
| Ĭ | U+012C | I |
| ĭ | U+012D | I |
| Į | U+012E | I |
| į | U+012F | I |
| İ | U+0130 | I |
| ı | U+0131 | I |
| Ĳ | U+0132 | IJ |
| ĳ | U+0133 | IJ |
| Ĵ | U+0134 | J |
| ĵ | U+0135 | J |
| Ķ | U+0136 | K |
| ķ | U+0137 | K |
| ĸ | U+0138 | K |
| Ĺ | U+0139 | L |
| ĺ | U+013A | L |
| Ļ | U+013B | L |
| ļ | U+013C | L |
| Ľ | U+013D | L |
| ľ | U+013E | L |
| Ŀ | U+013F | L |
| ŀ | U+0140 | L |
| Ł | U+0141 | L |
| ł | U+0142 | L |
| Ń | U+0143 | N |
| ń | U+0144 | N |
| Ņ | U+0145 | N |
| ņ | U+0146 | N |
| Ň | U+0147 | N |
| ň | U+0148 | N |
| ŉ | U+0149 | N |
| Ŋ | U+014A | N |
| ŋ | U+014B | N |
| Ō | U+014C | O |
| ō | U+014D | O |
| Ŏ | U+014E | O |
| ŏ | U+014F | O |
| Ő | U+0150 | O |
| ő | U+0151 | O |
| Œ | U+0152 | OE |
| œ | U+0153 | OE |
| Ŕ | U+0154 | R |
| ŕ | U+0155 | R |
| Ŗ | U+0156 | R |
| ŗ | U+0157 | R |
| Ř | U+0158 | R |
| ř | U+0159 | R |
| Ś | U+015A | S |
| ś | U+015B | S |
| Ŝ | U+015C | S |
| ŝ | U+015D | S |
| Ş | U+015E | S |
| ş | U+015F | S |
| Š | U+0160 | S |
| š | U+0161 | S |
| Ţ | U+0162 | T |
| ţ | U+0163 | T |
| Ť | U+0164 | T |
| ť | U+0165 | T |
| Ŧ | U+0166 | T |
| ŧ | U+0167 | T |
| Ũ | U+0168 | U |
| ũ | U+0169 | U |
| Ū | U+016A | U |
| ū | U+016B | U |
| Ŭ | U+016C | U |
| ŭ | U+016D | U |
| Ů | U+016E | U |
| ů | U+016F | U |
| Ű | U+0170 | U |
| ű | U+0171 | U |
| Ų | U+0172 | U |
| ų | U+0173 | U |
| Ŵ | U+0174 | W |
| ŵ | U+0175 | W |
| Ŷ | U+0176 | Y |
| ŷ | U+0177 | Y |
| Ÿ | U+0178 | Y |
| Ź | U+0179 | Z |
| ź | U+017A | Z |
| Ż | U+017B | Z |
| ż | U+017C | Z |
| Ž | U+017D | Z |
| ž | U+017E | Z |
| ſ | U+017F | S |
| Ș | U+0218 | S |
| ș | U+0219 | S |
| Ț | U+021A | T |
| ț | U+021B | T |
| ẞ | U+1E9E | SS |

## Corrispondenza con GTFS

GTFS e' il formato aperto degli orari del trasporto pubblico (lo pubblicano l'azienda del trasporto pubblico provinciale e molti altri).
Dove un concetto esiste in GTFS, K-Zero lo segue: cosi' un lettore futuro potra' trasformare i dati aperti
nel formato K-Zero senza riscrivere nulla. Il codice GTFS di un elemento va tra i codici esterni
(sistema = chi pubblica i dati, tipo = il nome del campo GTFS).

| K-Zero | GTFS | Note |
|---|---|---|
| manifesto: `aziende[]` | `agency.txt` (`agency_id`, `agency_name`) | |
| manifesto: `fuso_orario` | `agency.txt` `agency_timezone` | Stesso significato: orari locali di quel fuso |
| manifesto: `periodo` | `feed_info.txt` `feed_start_date`, `feed_end_date` | Date AAAA-MM-GG invece di AAAAMMGG |
| luogo di tipo `fermata` | `stops.txt` (`stop_id`, `stop_name`, `stop_lat`, `stop_lon`) | `stop_id` e `stop_code` vanno tra i codici esterni |
| `luoghi[].nomi_alternativi` | nessuno | GTFS ha un solo nome (le traduzioni stanno in `translations.txt`) |
| codice esterno di tipo "linea" (es. B610) | `routes.txt` (`route_id`, `route_short_name`) | La "linea" del committente: contiene piu' corse |
| `corse.json` (una corsa) | `trips.txt` (`trip_id`) | `trip_short_name` (es. "533") tra i codici esterni |
| `corse[].testo_esposto` | `trips.txt` `trip_headsign` | |
| `corse[].passaggi[]` | `stop_times.txt` | Una riga per passaggio, nell'ordine (`stop_sequence`) |
| `passaggi[].orario`, `partenza` | `stop_times.txt` `arrival_time`, `departure_time` | Anche oltre le 24:00, come in GTFS; in K-Zero senza secondi |
| `passaggi[].transito` | `stop_times.txt` `pickup_type` = 1 e `drop_off_type` = 1 | |
| `passaggi[].km` | `stop_times.txt` `shape_dist_traveled` (in parte) | GTFS conta la distanza dall'inizio; K-Zero i km dal passaggio precedente, divisi in pieni e vuoti |
| `calendari.json`: `giorni`, `dal`, `al` | `calendar.txt` (`monday` ... `sunday`, `start_date`, `end_date`) | |
| `date_aggiunte`, `date_tolte` | `calendar_dates.txt` `exception_type` 1 e 2 | |
| `sospensioni` | `calendar_dates.txt` (una riga con `exception_type` 2 per ogni giorno) | GTFS non ha periodi con motivo |
| `calendari[].base`, `aggiunge`, `toglie` | nessuno | In GTFS il calendario va scritto per intero |
| `festivita.json` | nessuno | In GTFS le feste sono date tolte (`calendar_dates.txt`) in ogni calendario |
| `corse[].coincidenze[]` | `transfers.txt` (in parte) | GTFS descrive coincidenze tra le proprie corse; K-Zero con un servizio esterno (es. un treno) |
| servizi, domanda, gruppi, passeggeri | nessuno | GTFS descrive l'offerta pubblica, non il lavoro affidato a un'azienda ne' chi deve viaggiare |
| trasbordi | nessuno | |
| regolamenti, contratti, committenti, gruppi di servizi | nessuno | |
| `aziende.json`, `norme.json`, `persone.json`, `assenze.json`, `fermi.json` | nessuno | GTFS non descrive il personale ne' i mezzi |
| giornata del mezzo (i turni da autista dello stesso mezzo in un giorno) | `trips.txt` `block_id` | In GTFS un `block_id` raggruppa le corse fatte di seguito dallo stesso mezzo; K-Zero lo ricava dai turni |
| `turni.json`, rotazioni, servizi fissi, assegnazioni | nessuno | GTFS non descrive chi guida |
| mezzi, rimesse, tratti con i limiti, tempi di sosta | nessuno | |

## Corrispondenza con Transmodel

Transmodel e' il modello europeo dei dati del trasporto pubblico (norma EN 12896; NeTEx ne e' il formato di
scambio). I nomi di K-Zero sono italiani semplici, ma i concetti dei turni corrispondono:

| K-Zero | Transmodel | Note |
|---|---|---|
| corsa | Vehicle Journey (Service Journey) | |
| giornata del mezzo | Block (Vehicle Block) | Le corse di un mezzo in un giorno, dall'uscita al rientro in rimessa |
| turno del giorno (ruolo autista) | Duty | Il lavoro di un autista in un giorno |
| pezzo di corsa (`da`, `a`) | Run / Stretch | Parte di un Block fatta da un autista |
| luogo del cambio dell'autista | Relief Point (Relief Opportunity) | |
| attivita' senza passeggeri | Dead Run, Layover, Break... | In K-Zero l'elenco e' dell'azienda (aziende.json) |
| rotazione | Rostering (Roster) | Transmodel non fissa la forma del ciclo |
| calendario | Day Type / Operating Day | |

## Glossario

- **Linea** - parola con due sensi. Per il **committente** una linea (es. B634) e' un percorso con un nome,
  che contiene **piu' corse** durante il giorno. Per l'**azienda**, spesso, "la linea delle 7:52" e' una
  sola corsa del committente. In K-Zero: la linea del committente e' un codice esterno di tipo "linea";
  ogni viaggio e' una corsa.
- **Servizio** - il lavoro che un committente affida a un'azienda con un contratto: si paga, si perde,
  si rinuncia, si scambia (di solito una corsa alla volta, a volte un intero lotto). Ha un tipo dichiarato
  dal committente e una domanda.
- **Domanda** - chi deve andare da dove a dove ed entro quando, indipendente dalle corse di oggi: uno o
  piu' gruppi di passeggeri con le fermate e i conteggi.
- **Gruppo di passeggeri** - una parte della domanda con lo stesso tipo (studenti, disabili, utenti di
  linea, adulti autorizzati), la stessa scuola o centro e la stessa finestra oraria. Puo' essere anonimo
  (solo numeri); per le linee il numero puo' essere stimato o non noto.
- **Corsa** - il viaggio vero di un mezzo, con i suoi passaggi. Soddisfa uno o piu' servizi.
- **Corsa promiscua** (fino al K-011 "ibrida") - corsa che soddisfa piu' servizi (anche se uno e' NCC), o che porta
  gruppi di tipi diversi, o studenti verso un centro; non per un servizio NCC, i cui gruppi non cambiano la categoria. Non
  si dichiara: la ricava il programma.
- **NCC** - noleggio con conducente: servizi per gruppi formati su iniziativa del cliente o dell'azienda (gite, turismo,
  eventi, matrimoni), anche se si ripetono (`servizi[].tipo` = `ncc`, sotto).
- **Giro** - nel linguaggio dell'azienda, una delle corse con cui si porta la domanda di un servizio
  (es. "tre giri" per 38 ragazzi con un 16 posti).
- **Passaggio** - un punto della corsa: luogo, orario, persone che salgono e scendono.
- **St. Car. / St. Scar.** - sulle schede del committente: studenti caricati e scaricati a una fermata.
- **Km pieni / km vuoti** - km con passeggeri a bordo / senza (es. dalla rimessa alla prima fermata).
- **Trasbordo** - passaggio di una persona da una corsa (consegna) a un'altra (ricezione) in un punto
  autorizzato dal committente.
- **Coincidenza** - legame con un servizio esterno (es. un treno): aspettare il suo arrivo o garantire
  la sua partenza.
- **Committente** - chi affida i servizi (consorzio, Provincia, Comune, associazione, azienda di linea).
- **Contratto** - l'accordo tra committente e azienda: regolamento, chi fornisce l'assistente, regole sul
  mezzo.
- **Gruppo di servizi / lotto** - servizi affidati insieme con lo stesso contratto.
- **Regolamento** - i parametri di un territorio o di un committente (attese, distanze, minimi,
  assistente...), ognuno con la sua fonte. E' un dato: il programma non ne conosce nessuno.
- **Calendario / periodo** - i giorni in cui vale un servizio o una corsa (es. i periodi "o", "f1"... di
  un committente sono codici esterni dei calendari).
- **Porta a porta** - servizio in cui il passeggero sale e scende a casa sua: il luogo e' privato.
- **Punto di sosta** - dove il mezzo aspetta tra un servizio e l'altro.
- **Rimessa / ricovero esterno** - dove il mezzo passa la notte (anche presso la casa di un autista).
- **Mezzo ipotetico** - mezzo non ancora in flotta, usato negli scenari.
- **Livello del pacchetto** - "solo numeri" oppure "completo" (vedi sopra).
- **Classe di un dato** - comune, personale o particolare (vedi sopra).
- **Pacchetto** - la cartella con il manifesto e i file dei dati.
- **Turno del giorno** - il lavoro di una persona in un giorno: corse (intere o a pezzi) e attivita' in ordine, con
  il mezzo. Chi lo fa lo dicono rotazione, servizio fisso o assegnazione del singolo giorno.
- **Giornata della persona / del mezzo** - i turni di una persona, o quelli che usano un mezzo, in un giorno: due
  viste degli stessi turni.
- **Rotazione** - ciclo di passi (giorni o mesi) che si ripete, con i turni di ogni persona.
- **Servizio fisso** - un turno sempre alla stessa persona nei giorni di un calendario.
- **Assegnazione del singolo giorno** - chi fa un turno, o con quale mezzo, in una data precisa.
- **Turno scoperto** - un turno che in un giorno non ha nessuna persona.
- **Punto di cambio** - il luogo dove un autista lascia la corsa a un altro.
- **Blocco** - corse fissate su un mezzo, per il calcolo futuro.
- **Distrazione** - autorizzazione di un mezzo a un uso diverso da quello della carta di circolazione (es. un bus
  di linea usato per una gita), con l'autorita', il riferimento, le date e le prescrizioni.
