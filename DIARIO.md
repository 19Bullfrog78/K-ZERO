# Diario K-Zero

## Progressi
- 2026-10-11 - Creata l'ossatura: modello dati (passeggeri, destinazioni, mezzi, autisti, assistenti,
  ricoveri, contratti, corse, turni) e programma di prova. Compila senza errori ne' warning.
- 2026-10-11 - Aperto l'archivio con storico su GitHub (repository privato 19Bullfrog78/K-ZERO):
  primo salvataggio dell'ossatura su main. Compila senza errori ne' warning.
- 2026-10-11 - Tolta da CLAUDE.md la regola sulla cartella CODICE/ (l'archivio ufficiale e' solo GitHub)
  e tolto dai prossimi passi il punto "archivio con storico", perche' fatto.
- 2026-10-11 - Aggiunta in CLAUDE.md la sezione "Come si salvano le modifiche": documenti su main,
  programma e CLAUDE.md con proposta, controllo dell'arbitro e approvazione del supervisore.
- 2026-10-11 - Prove automatiche delle regole di REGOLE.md (tests/, 12 prove, eseguite con
  `ctest --test-dir build`): giri, posti, assistente, carrozzine e pedana, categorie di corsa,
  assistente per l'infanzia, pause. Controllo automatico su GitHub a ogni proposta e salvataggio
  su main: compila con i warning trattati come errori ed esegue le prove. 12 su 12 passate.
- 2026-10-11 - K-004 (chiusura): tolto dai prossimi passi il punto "prove automatiche", perche' fatto.
  In CLAUDE.md aggiunti il comando per eseguire le prove, la regola del software professionale
  e la regola dei codici mandato K-xxx.
- 2026-10-11 - K-005: prove portate su GoogleTest 1.15.2 (versione fissata), ogni prova si registra
  da sola; le 12 prove di prima sono rimaste identiche. Nuova prova: passeggero handicap che chiede
  l'accompagnatore = assistente obbligatorio; senza richiesta, da solo, no. 13 prove su 13 passate.
  Avvisi trattati come errori solo sul codice K-Zero (opzione KZERO_WERROR, usata dal controllo GitHub).
  Aperta la sezione "Bug e limiti noti".
- 2026-10-11 - K-006 (regole del mestiere, salvate direttamente su main): REGOLE.md aggiornato con
  attesa massima a scuola (arrivo non prima di 25 minuti dall'inizio, ripresa entro 20 minuti dalla fine),
  alunni attivi e sospesi (lo sblocco in un file separato, il file del consorzio non si modifica mai), orari per
  giorno della settimana e periodo, turni del giorno e rotazione degli autisti, estate, servizi fissi,
  corse con piu' committenti; nuova sezione Glossario (GSH, MITT, inserviente, AM/RM/RP).
- 2026-10-11 - K-006 (programma, proposta "K-006: fondamenta uomo + AI"): un solo programma kzero con
  i comandi descrivi, versione e dimostrazione (la stampa di prova di prima, identica byte per byte, ora
  anche in JSON). Uscita testo o JSON con "schema" e "schema_versione"; schemi JSON Schema draft-07 in
  docs/schema; errori con codice fisso K-ERR (elenco in docs/errori.md); codici di uscita 0/1/2/3; nel
  JSON nessun dato personale salvo --includi-dati-personali. Codice diviso in nucleo (src/nucleo) e API
  (src/api), vedi docs/architettura.md. Nuove librerie CLI11 2.7.2 e nlohmann/json 3.12.0, con versione
  e impronta fissate. Prove: 63 su 63 (16 nucleo, 6 API, 24 sul programma, 1 documentazione,
  1 architettura, 15 sugli schemi con lo strumento standard check-jsonschema). Sabotaggio di 4 regole:
  tutte scoperte dalle prove. Controllo GitHub su ubuntu-24.04 con la verifica degli schemi.
- 2026-10-12 - K-007 (regole del mestiere, salvate direttamente su main): REGOLE.md riorganizzato in due parti.
  Parte 1, regole generali del mestiere: servizi e corse (la parola "linea" nei due sensi; di solito un servizio
  si perde o si scambia una corsa alla volta, a volte un intero lotto), orari fissi per le linee e liberi per
  scolastico e handicap, posti del libretto, mezzi e strade, trasbordi, assistente secondo regolamento o contratto,
  corse ibride autorizzate, dati personali nel lavoro (tre classi, due livelli). Parte 2: il regolamento della
  Provincia di Trento come esempio, con la fonte di ogni valore. L'attesa massima 25/20 non e' piu' una regola
  generale: e' un valore del regolamento di Trento. Due punti "da confermare": infanzia e medie insieme;
  "mezzi con piu' di 9 posti" letto come conducente compreso.
- 2026-10-13 - K-007 (programma, proposta "K-007: formato dei dati (rete e servizi) e controllore"): prima meta'
  del formato standard dei dati (docs/formato-dati.md): pacchetto = cartella con manifesto e 13 file JSON (aziende,
  luoghi e tratti con limiti di accesso, regolamenti con la fonte di ogni valore, calendari, scuole e centri,
  committenti, contratti, gruppi di servizi, servizi con la domanda, corse con passaggi, trasbordi e coincidenze,
  mezzi, rimesse, tempi di sosta), uno schema per file in docs/schema, controllati con la libreria valijson 1.1.3;
  ogni numero ha un massimo di buon senso (un errore di battitura come 3000000000 persone viene rifiutato).
  Tre classi di dati marcate negli schemi (comuni, personali, particolari) e due livelli di pacchetto ("solo numeri",
  "completo"): di base testo e JSON mostrano il codice al posto dei dati personali e "riservato" al posto dei dati
  particolari. Nuovo comando kzero controlla (46 controlli con codice K-CTR, catalogo in docs/controlli.md).
  Modello del nucleo esteso e riallineato (corse, passaggi, servizi e domanda al posto di Route, StopVisit,
  Passenger, Destination); ricerca dei luoghi per nome o codice esterno con normalizzazione documentata.
  Pacchetti esempi/demo e esempi/demo-numeri (dati inventati, regolamento di Trento con le fonti); kzero dimostrazione
  ora legge esempi/demo, incorporato nel programma (schema dimostrazione 2; descrivi 2). Orari oltre le 24:00
  restano tali anche in uscita. Prove: 243 su 243 (77 nucleo, 21 API, 87 sul programma, di cui 49 su una copia del demo
  con un solo valore cambiato, 1 documentazione, 1 architettura, 55 sugli schemi, 1 generazione della prova di scala).
  Le 63 prove di prima ci sono ancora, con lo stesso nome; adattate perche' usano il nuovo modello e i dati del demo.
  Sabotaggio: orario che torna indietro spento, margine dei trasbordi ignorato, attesa massima scritta nel codice
  (25 minuti), dati particolari sempre visibili: tutti scoperti (prove rosse: 3, 3, 2 e 7, piu' le prove sugli schemi
  di quelle uscite, non eseguite).
  Prova di scala (600 mezzi, 5.210 luoghi di cui 5.000 fermate, 2.000 servizi, 10.000 corse, 15 MB; generatore con
  seme fisso, file identici a ogni giro): kzero controlla senza errori ne' avvisi in 1,1-1,5 secondi con 129 MB di
  memoria (macchina di prova: 4 processori Xeon a 2,1 GHz). Non e' una soglia delle prove.
- 2026-10-13 - K-007 aggiunta 1 (regole del mestiere, salvate direttamente su main): REGOLE.md, posti a bordo.
  La carrozzina toglie posti e chiede la pedana solo per chi viaggia seduto sulla carrozzina; la carrozzina piegata
  e gli altri ausili dichiarati vanno nel bagagliaio, oppure tra i sedili (legati, bloccati, se i posti sono liberi)
  solo sui mezzi per cui l'azienda lo ammette. Gli ausili si contano, non si misurano. Il passeggino non si pianifica.
- 2026-10-13 - K-007 aggiunta 1 (programma, stessa proposta K-007, correzioni dopo il controllo dell'arbitro):
  carrozzina "sulla_carrozzina" oppure "piegata"; ausili piegati dichiarati (es. deambulatore) per passeggero e per
  fermata (dati particolari); per ogni mezzo quanti ausili entrano nel bagagliaio e se l'azienda li ammette tra i
  sedili, con i posti occupati (dati comuni). La regola "ci sta sul mezzo" (fits) ora conta seduti, carrozzine,
  ausili piegati e assistente: prima il bagagliaio, poi tra i sedili se ammesso e se i posti sono liberi, altrimenti
  non ammesso. kzero dimostrazione ha la riga "Ausili piegati" (ALFA-04 auto con il baule, ALFA-02 minibus con
  l'ausilio tra i sedili). Nuovi controlli: K-CTR-047 (passeggero che ha bisogno dell'assistente in un gruppo che
  non lo richiede; di base il messaggio non nomina l'assistente) e K-CTR-048 (file non salvato in UTF-8: "ANSI" con
  riga e colonna, oppure UTF-16, con il rimedio e senza riportare il testo del file); K-CTR-031 confronta anche gli
  ausili piegati. Testo vuoto: un solo errore, senza "..". Demo: G-DIS chiede l'assistente (P-D1 ne ha bisogno),
  servizio del giovedi' con una carrozzina piegata in auto (S-DIS-GIO, corsa C-DIS-GIO); il nome della corsa non
  dice "carrozzina" (sarebbe un dato sulla salute in un campo comune). Schemi modificati nella versione attuale
  (servizi 1, mezzi 1, dimostrazione 2). Prove: 259 su 259 (83 nucleo, 24 API, 92 sul programma, di cui 54 su una
  copia del demo con un solo valore cambiato, 1 documentazione, 1 architettura, 57 sugli schemi, 1 generazione della
  prova di scala). Sabotaggio: ausilio tra i sedili che non occupa posti, ausili sempre ammessi, bagagliaio ignorato,
  messaggio di K-CTR-047 senza filtro: tutti scoperti (prove rosse: 6, 6, 6 e 1).
- 2026-10-18 - K-008 (regole del mestiere, salvate direttamente su main): REGOLE.md, "Turni del giorno e
  rotazione": ogni azienda sceglie la sua rotazione (es. 3, 8 o 14 giorni) e il suo modo di assegnare i turni;
  chi fa il turno in tre modi (rotazione, servizi fissi con i loro giorni, assegnazione del singolo giorno scritta
  dall'utente), vince il piu' preciso; turno scoperto se nessuno lo fa; la rotazione di 14 giorni di ALP
  (senza nomi) come esempio. "Autisti": la pausa a casa vale dai 30 minuti in su se il giro lo consente (risposta
  del supervisore del 13/10), il rientro dev'essere giustificato dai dati, la regola precisa la fissa il mandato "orari di
  lavoro"; il mezzo dorme preferibilmente vicino a casa dell'autista (impostazione dell'azienda: preferito,
  ammesso, mai); tolta dai "Da confermare" la domanda sulla pausa con il mezzo o con l'auto. "Mezzi e strade": un
  mezzo fa solo i servizi per cui e' omologato; per l'altro uso serve la distrazione, per singolo mezzo e con le
  date (Codice della strada artt. 82 e 87, circolare n. 27690 del 27/11/2013).
- 2026-10-18 - K-008 (programma, proposta "K-008: formato dei dati (persone e turni)"): seconda meta' del formato
  standard dei dati (docs/formato-dati.md), 10 file nuovi (norme, festivita, persone, assenze, fermi, turni, rotazioni,
  servizi_fissi, assegnazioni, blocchi) e versioni nuove di 4 file (calendari 2, regolamenti 2, mezzi 2, servizi 2); la
  versione 1 si legge ancora (provato con una copia congelata del demo del K-007). Elenchi e impostazioni di ogni azienda
  in aziende.json (tipi di attivita', di assenza, di fermo, competenze, norme del paese, ricovero vicino a casa,
  abbinamento autista-mezzo): nessun valore di un'azienda nel codice. Festivita' come dati e calendari che si combinano
  (aggiungono o tolgono altri calendari e festivita'). Persone con ruoli, disponibilita', abilitazioni con scadenza,
  autorizzazioni del committente, prestiti; requisiti di guida dalle norme del paese (nessuna patente nel codice). Turno
  del giorno come unita' di base (un mezzo, corse intere o a pezzi con il cambio dell'autista, attivita'); chi fa il turno
  in tre modi (assegnazione del singolo giorno, servizio fisso, rotazione: vince il piu' preciso; se la persona prevista
  non puo', turno scoperto); uso dei mezzi, distrazioni e vincoli di destinazione; blocchi. Pause a casa senza valori nel
  codice: senza regola nei dati la funzione non giudica. Nuovo comando kzero giornata (giornata di tutti, di una persona
  o di un mezzo in una data: turni, corse con passaggi, carichi e scarichi, km pieni e a vuoto, giorni nel periodo; vale
  come scheda scuola del committente); controlla 2 (giorni dei problemi raggruppati in periodi), descrivi 3, nuovi errori
  K-ERR-013 ... K-ERR-018, 39 controlli nuovi (K-CTR-049 ... K-CTR-087). Pacchetti esempi/demo ed esempi/demo-numeri con
  persone e turni (dati inventati). Prove: 457 su 457 (144 nucleo, 33 API, 152 sul programma, di cui 65 su una copia del
  demo con dati cambiati apposta e 3 sulla prova di scala, 1 documentazione, 1 architettura, 125 sugli schemi,
  1 generazione della prova di scala); nuove prove di robustezza (file costruiti per rompere il programma, ogni numero e
  testo degli schemi con un massimo). Le 259 prove di prima ci sono ancora; adattate quelle che contano i controlli, le
  versioni delle uscite o i dati del demo. Sabotaggio (contate anche le prove sugli schemi di quelle uscite, non
  eseguite): sovrapposizione a cavallo della mezzanotte ignorata, autista senza abilitazione mai segnalato,
  assegnazione del singolo giorno che non vince piu', calendari e festivita' tolti ignorati, mezzo senza l'uso richiesto
  sempre accettato, nome delle persone sempre visibile: tutti scoperti (prove rosse: 4, 4, 39, 70, 4 e 16; per l'uso
  dei mezzi all'inizio una sola prova, poi aggiunte due prove sul programma).
  Prova di scala (aggiunte 1.320 persone, 1.200 turni del giorno, una rotazione per azienda da 3 a 28 giorni e una a
  passi di un mese, un anno di festivita', assenze coperte): kzero controlla senza errori ne' avvisi in 9,2 secondi con
  130 MB (la parte del K-007 da sola 1,7 secondi); kzero giornata di tutti in 11,1 secondi con 247 MB, di una persona
  in 9,4 secondi con 131 MB (rifa' tutti i controlli). Macchina di prova: 4 processori Xeon a 2,8 GHz. Non e' una
  soglia delle prove.

- 2026-10-19 - K-009 (programma, proposta "K-009: sicurezza di base"): **lettura dei file blindata** (solo file normali;
  collegamenti seguiti solo se portano a un file normale dentro la cartella del pacchetto, anche se la cartella e' a sua
  volta un collegamento; mai piu' di 256 MB, leggendo fino al massimo piu' uno anche se il sistema non dice la dimensione;
  una cartella con il nome di un file e' un errore proprio; nuovi K-CTR-088, 089, 090; un byte zero o un numero
  troppo grande sono un K-CTR-003). **Messaggi e posizioni**: ogni controllo dichiara cosa rivela (nessun dato,
  personale, particolare; anche variante per variante); di base i problemi sui dati sulla salute sono una riga sola con
  quanti errori e avvisi sono; le posizioni non entrano mai in un dato personale o particolare (regola ricavata dagli
  schemi; un'assenza diventa la persona); controlla 3 con i problemi riservati, la posizione completa con il parametro
  e quanti dati personali e particolari ci sono nel pacchetto; vale anche per giornata ed errori K-ERR. **Luoghi
  sensibili** (luoghi versione 2; il centro diurno del demo): con il nome del passeggero e senza i dati particolari il
  legame con il luogo e' riservato. **Niente rete** provato sul programma compilato e sui sorgenti. **Controllo GitHub**
  con tre lavori: prove normali, sanitizer (AddressSanitizer e UndefinedBehaviorSanitizer, clang 18, tutte le prove) e
  fuzzing (libFuzzer, 27 bersagli: ogni tipo di file del pacchetto, la riga di comando, date e orari; 20 secondi
  ciascuno). **Protezioni del compilatore** nella versione di rilascio per Linux. **Elenco dei componenti**
  docs/componenti.cdx.json (CycloneDX 1.5). Nuovo docs/sicurezza.md; principi e comandi in CLAUDE.md.
  Prove: 489 su 489 (144 nucleo, 42 API, 167 sul programma, di cui 4 sulla prova di scala, 1 documentazione,
  1 architettura, 179 sugli schemi, 4 di sicurezza, 3 rigiocate dal fuzzing; alcune prove hanno due etichette); con i
  sanitizer 487 su 487 (senza le 2 prove sul programma di rilascio: protezioni e simboli di rete). Le 457 prove di prima
  ci sono ancora; adattate quelle che si aspettavano una posizione dentro un dato personale (es. /persone/2/abilitazioni/2
  diventa /persone/2) o un problema sui dati sulla salute elencato di base (ora contato nella riga riassuntiva),
  l'uscita attesa della dimostrazione con i dati personali (luogo sensibile) e il conteggio dei controlli.
  Fuzzing in locale (4 processori Xeon a 2,1 GHz): tre giri su tutti i 27 bersagli, 60, 600 e 120 secondi per
  bersaglio (l'ultimo sul codice finale), circa 5 ore e 50 minuti di fuzzing in tutto: 2.013.232 file del pacchetto
  deformati, 636.687 righe di comando, 34.376.180 date e orari. Guasti trovati e corretti:
  1. fuzzing, fermi.json: un numero oltre ogni misura (es. 1e400) faceva uscire il programma con un errore interno
     (K-ERR-009, codice 3) che ricopiava il numero letto dal file; ora e' un K-CTR-003 con riga e colonna, e il caso e'
     una prova normale (tests/fuzz/casi);
  2. preparando un sabotaggio: un file valido seguito da un byte zero e da altro testo era letto a meta' (la libreria JSON
     prende lo zero per la fine del file); ora e' un K-CTR-003, e il fuzzing controlla che non succeda piu';
  3. AddressSanitizer: nelle prove dei turni del K-008 un puntatore a un turno di un elenco gia' distrutto (uso di
     memoria liberata, prove verdi per caso); ora un elenco temporaneo e' rifiutato gia' alla compilazione;
  4. clang: una lambda che catturava una structured binding (ammesso solo da C++20) e una costante non usata nelle
     prove; gcc 13 con i sanitizer da' un falso avviso dentro <regex>, per questo i sanitizer usano clang.
  Sabotaggio (prove rosse; tra parentesi le prove sugli schemi di quelle uscite, non eseguite): lettura oltre il massimo
  2; file non normale accettato 2; problema sulla salute elencato di base con codice e posizione 5 (1); posizione dentro
  un dato personale mostrata di base 15 (3), compresi i casi rigiocati dal fuzzing; luogo sensibile mostrato con il nome
  del passeggero 3 (1); una funzione di rete aggiunta apposta (socket) 2. Tutti scoperti.
  Prova di scala: kzero controlla 4,3 secondi con 132 MB, kzero giornata di tutti 5,2 secondi con 249 MB (macchina di
  prova: 4 processori Xeon a 2,1 GHz). Non e' una soglia delle prove.
- 2026-10-19 - K-009 aggiunta 1 (programma, nella proposta "K-009: sicurezza di base"): **case dei passeggeri e luoghi
  sensibili**. L'arbitro ha trovato il buco: con --includi-dati-personali la giornata di ALFA-03 e la corsa C-DIS-1 della
  dimostrazione mostravano "PP-01 Casa Bianchi" e poi il centro diurno. Ora una regola sola (LegameSensibile, in
  src/api/riservatezza) per tutte le uscite: con i dati personali e senza quelli particolari, dove si riconosce una
  persona trasportata (il nome di un passeggero o la sua casa) i luoghi sensibili diventano "riservato". Insieme:
  l'intera giornata mostrata (giornata, tre viste), servizi e corse (dimostrazione), il messaggio (controlla); il perche'
  in DECISIONI.md (nel demo T-AUTO prende Casa Neri e consegna il trasbordo T-01 che T-DIS porta al centro: un turno da
  solo non bastava). Sostituisce le due regole del punto 3, scritte a parte. Schemi delle uscite alla stessa versione.
  Prove: 516 su 516 (27 nuove: la regola da sola, i messaggi, la giornata in tre viste in testo e JSON, inizio e fine in
  un luogo sensibile, una corsa con una casa e senza luogo sensibile, un luogo sensibile senza case, la dimostrazione);
  cambiate due righe dell'uscita attesa della dimostrazione con i dati personali (il centro nelle corse C-DIS-1 e
  C-DIS-GIO). Con i sanitizer 514 su 514. Fuzzing in locale 60 secondi per bersaglio sui 27 bersagli (i file del
  pacchetto ora anche con i soli dati personali): 115.065 file deformati, 42.216 righe di comando, 2.608.998 date e
  orari, nessun guasto. Sabotaggio (prove rosse; tra parentesi quelle sugli schemi di quelle uscite, non eseguite):
  regola spenta per le sole attivita' del turno 10 (4), 5 in testo e 5 in JSON; regola spenta del tutto 15 (5), 6 in
  testo e 9 in JSON o nell'API. Tutti scoperti.
- 2026-10-20 - K-010 (programma, proposta "K-010: cassaforte dei dati personali"): **cassaforte** (`cassaforte.kzc` nella
  cartella del pacchetto, formato byte per byte in docs/cassaforte.md, versione 1, con una copia congelata nelle prove):
  tutti i valori personali e particolari, scelti con la stessa regola delle classi che li conta, legati al loro elemento
  per codice (o per la chiave dichiarata nello schema, es. turno e data di un'assegnazione del giorno), mai per
  posizione; un valore senza il suo elemento, o con piu' elementi possibili, e' un errore (K-CTR-094), un valore anche
  in chiaro pure (K-CTR-095). Manifesto versione 2 con "cassaforte" (mancante K-CTR-091, non dichiarata K-CTR-092, di
  un'altra chiusura K-CTR-093) e fuso orario di al massimo 64 caratteri; dati in chiaro senza "dati_inventati" K-CTR-096;
  data di conservazione passata K-CTR-097. **Cifratura** con libsodium 1.0.22: XChaCha20-Poly1305; Argon2id con 256 MiB
  e 3 passaggi (circa mezzo secondo per apertura: 0,47-0,53 secondi su 5 misure, Xeon a 2,1 GHz); una coppia di chiavi
  X25519 per utente e chiavi nuove consegnate in busta (crypto_box_seal) quando si toglie un utente; tre chiavi (base,
  personali, particolari) e una fessura per utente con le sole chiavi dei suoi permessi; intestazione autenticata con la
  chiave base, elenchi di chi ha i dati personali o particolari autenticati con quelle chiavi (risposta 1 dell'arbitro).
  **Password**: mai sulla riga di comando ne' in una variabile d'ambiente; dal terminale senza eco (la nuova due volte)
  oppure dall'ingresso standard con --password-da-ingresso; almeno 15 caratteri e fino a 256, normalizzate NFC
  (utf8proc 2.11.3), rifiutate quelle comuni (elenco SecLists); nessun recupero. **Comandi nuovi**: chiudi, richiudi,
  esporta, cassaforte, registro, aggiungi-utente, togli-utente, password, conservazione, cancella; --utente per
  controlla e giornata; --includi-dati-* solo entro i permessi (K-ERR-023); i controlli che hanno bisogno di una classe
  che l'utente non puo' aprire escono come "non verificati"; nome e casa di chi va in un luogo sensibile sono dati
  particolari in tutte le uscite e il luogo si vede sempre (DECISIONI.md, punto 5 a e b). **Registro degli accessi**
  (`registro.kzr`, cifrato, voci a catena, ultima voce ricordata dalla cassaforte): prima la voce, poi i dati; scritture
  atomiche e blocco della cartella. Uscite: controlla 4, giornata 2, descrivi 4, cassaforte 1, registro 1; errori
  K-ERR-019 ... 038; controlli K-CTR-091 ... 097.
  Prove: 679 su 679 (144 nucleo, 45 API, 57 di sicurezza di cui 53 interne della cassaforte, 273 sul programma
  di cui 3 sulla prova di scala, 154 sugli schemi, 3 rigiocate dal fuzzing, 1 documentazione, 1 architettura, 1
  generazione della prova di scala); 163 nuove, tra cui: la copia congelata della cassaforte versione 1
  (tests/esempi/k010-cassaforte) aperta dai tre tipi di utente in ogni uscita, testo e JSON; ogni byte cambiato,
  troncata, vuota, di un altro pacchetto, versione sconosciuta, parametri abbassati o assurdi, password sbagliata, utente
  sconosciuto; chiave pubblica sostituita, utente aggiunto da fuori, utente tolto, permesso alzato a mano, busta finta
  (risposta 1 f dell'arbitro); unione per codice dopo riordini e cancellazioni; "non verificato" confrontato su 375
  pacchetti; interruzioni a meta' della chiusura, della richiusura e del registro (processo fermato di colpo); nove
  comandi insieme sulla stessa cartella; dati decifrati mai su disco. Le 516 prove del K-009 ci sono ancora (una sola
  rinominata, stesso caso: giornata_casa_senza_luogo_sensibile, ora giornata_casa_legata_su_una_corsa_senza_centro);
  adattate quelle dei luoghi sensibili alla regola nuova (casa e nome di chi va al centro con il codice, il centro
  visibile), il numero dei controlli (97) e la tabella dei comandi (una scelta obbligatoria non ha un valore
  predefinito). Con i sanitizer 677 su 677 (senza le 2 prove sul programma di rilascio), 13 minuti e mezzo con 4 prove
  insieme: le tre prove del "non verificato" durano circa 12 minuti l'una, per questo nel controllo GitHub le prove dei
  sanitizer ora girano in parallelo.
  Fuzzing in locale (4 processori Xeon a 2,1 GHz), due giri: i 5 bersagli nuovi 15 minuti ciascuno, poi
  tutti i 32 bersagli 2 minuti ciascuno sul codice finale, circa 2 ore e 20 minuti in tutto: 1.016.270 cassaforti
  deformate, 602.408 contenuti della cassaforte, 9.943.456 registri deformati e 6.844.219 elenchi di voci, 5.092.454
  password, piu' 67.049 file del pacchetto, 32.183 righe di comando e 5.631.188 date e orari nel giro finale. Nessun
  guasto. Il bersaglio "registro" prova solo l'intestazione e la cifratura (un registro deformato non si decifra mai):
  la lettura delle voci e la catena le prova "registro-voci", sul testo gia' decifrato. Il fuzzing del controllo GitHub
  compila anche rigioca_fuzz, che prepara i semi della cassaforte con chiavi nuove a ogni giro (al primo giro sulla
  proposta mancava e il lavoro si fermava subito).
  Sabotaggio (prove rosse): --includi-dati-* accettati senza il permesso 4; valori decifrati scritti in un
  file temporaneo 1 (prova nuova: dati decifrati mai su disco); voce del registro non scritta e dati mostrati 1;
  intestazione non controllata 3; elenchi dei permessi non controllati (chiave pubblica sostituita, permesso alzato a
  mano) 2; intestazione ed elenchi non controllati insieme (anche l'utente aggiunto da fuori) 7; catena del registro non
  controllata 1; utente tolto senza chiavi nuove 4; unione per posizione invece che per codice 3; regola dei luoghi
  sensibili tolta dalle uscite 19 (anche cosi' l'utente con i soli dati personali non legge i nomi: nella cassaforte
  stanno con i particolari); password di 8 caratteri accettata 1; blocco della cartella tolto 1. Tutti scoperti.
- 2026-10-26 - K-010 aggiunta 1 (programma, nella proposta "K-010: cassaforte dei dati personali", dopo il controllo
  dell'arbitro del 26/10). **1. Dati legati a un luogo sensibile solo con tutti e due i permessi.** Nome, casa,
  indirizzo e coordinate di chi va in un luogo sensibile stanno in una terza sezione della cassaforte, "dei legati",
  cifrata con una chiave ricavata dalle chiavi dei personali e dei particolari insieme (HKDF-SHA256 di libsodium; scelta
  e motivi in DECISIONI.md): prima stavano con i particolari, e chi aveva i soli particolari li decifrava. A ogni cambio
  di una delle due chiavi la sezione si ricifra, quindi togliere un utente ora lo fa solo chi ha tutti e due i permessi.
  Formato ancora versione 1 (non e' su main): copia congelata tests/esempi/k010-cassaforte rifatta, stessi utenti e
  password. Sulla copia del demo (prova interna Cassaforte.CopiaCongelataDelDemoVociPerUtente, solo file e campo):
  UFFICIO (soli personali) decifra 106 voci di 23 campi, SALUTE (soli particolari) 35 voci di 9 campi, nessuno dei due le
  24 voci legate (luoghi.json nome, indirizzo, comune, coordinate; servizi.json nome e casa; 4 ciascuno), nemmeno
  provando sul file tutte le chiavi che si procura; TITOLARE tutte e tre le sezioni. **2. Cassaforte finta** fatta da
  chi ha solo i file, con un registro riscritto con la chiave base finta: ogni utente la rifiuta (K-ERR-028), nessun dato
  (Accesso.CassaforteFintaFattaSenzaPassword). **3. Registro riscritto prima dell'ancora** (stesse voci, catena
  ricalcolata, una voce cambiata): K-ERR-029, nessun dato (Accesso.RegistroRiscrittoPrimaDellAncora). **4. Avvisi sulle
  password**, testi nel catalogo dei controlli, uguali in testo e JSON: K-CTR-098 (chiavi nuove ricevute in una busta:
  ogni apertura lo ricorda, in ogni comando, finche' l'utente non cambia la password), K-CTR-099 (dopo togli-utente),
  K-CTR-100 (password scritta da un altro: dopo aggiungi-utente e password --per-utente). Cambiare la password, anche per
  se', da' ora una coppia X25519 nuova (DECISIONI.md). La data di conservazione passata usa ovunque il testo del catalogo
  (K-CTR-097). Uscite: cassaforte 1 e registro 1 con "avvisi" {codice, messaggio}, giornata 2 con cassaforte.avvisi
  (schemi cambiati sul posto: non sono su main); controlli K-CTR-098 ... 100.
  Prove: 701 su 701, 22 nuove (5 interne: legati sul file anche dopo un cambio delle chiavi di ciascun livello, copia
  del demo, cassaforte finta, registro riscritto, avvisi sulle password in sequenza; 12 sul programma e 5 sugli schemi:
  ogni avviso in ogni comando, togliere un utente con un solo permesso). Cambiate: Unione.AssenzeIntereEPasseggeriLegati
  (chi ha i soli particolari non legge piu' il nome di P-D1; aggiunto chi ha tutti e due i permessi); lo strumento di
  test_unione da' i legati solo con tutti e due i permessi, come la cassaforte; Cassaforte.PermessoAlzatoAManoRifiutato
  (togliere un utente vuole tutti e due i permessi); Controlli.catalogo_coperto (100 controlli);
  programma.cassaforte_conservazione_passata_giornata (testo del catalogo); piu' testi cercati in cinque prove sul
  programma della cassaforte. Nessuna prova tolta.
  Con i sanitizer 699 su 699 (senza le 2 prove sul programma di rilascio), 16 minuti e mezzo con 3 prove insieme.
  Fuzzing in locale sul codice finale, i 32 bersagli 2 minuti ciascuno, 4 alla volta: 135.093 cassaforti deformate
  (con la sezione dei legati), 124.143 contenuti della cassaforte, 992.588 registri e 685.694 elenchi di voci, 546.974
  password, 67.538 file del pacchetto, 28.779 righe di comando, 4.274.162 date e orari. Nessun guasto.
  Sabotaggio (prove rosse), quelli dell'arbitro: valori legati cifrati con la sola chiave dei particolari 57 (le 2 prove
  interne sul file; le altre perche' la copia congelata non si apre piu': le uscite da sole non l'avrebbero scoperto,
  perche' il programma non decifra i legati per chi ha un solo permesso); variante con la stessa chiave della sezione
  dei particolari 57; controllo delle storie tolto 1 (la cassaforte finta si apriva per tutti e tre gli utenti, giornata
  con uscita 0); impronta dell'ancora non confrontata 1. In piu': legati non ricifrati al cambio delle chiavi 5; avviso
  K-CTR-098 mai mostrato 13; stessa coppia X25519 cambiando la propria password 1. Rifatti sul codice nuovo i 12 del
  K-010: --includi-dati-* senza permesso 4, valori in un file temporaneo 1, voce del registro non scritta 1,
  intestazione non controllata 3, elenchi non controllati 2, tutti e due 7, catena 1, utente tolto senza chiavi nuove
  17, unione per posizione 3, LegameSensibile tolto dalle uscite 19, password di 8 caratteri 1, blocco tolto 1. Tutti
  scoperti.
- 2026-10-27 - K-011 (programma, proposta "K-011: orari di lavoro"): **orari di lavoro degli autisti**. Tempi di ogni
  persona giorno per giorno per categoria (guida, altre mansioni, disponibilita', reperibilita', interruzione, riposo),
  dalle categorie scritte dall'azienda (aziende.json versione 2: `attivita[].tempo`, `soste_non_scritte`); versione 1
  leggibile con prudenza (K-CTR-101). **Leggi come dati** (norme.json versione 2): regimi con quando valgono (ruoli,
  rapporti, contratti collettivi, tipi di servizio, persone trasportabili con il conducente, km del percorso), esclusioni,
  estensione alla settimana (nota INL 61/2021), esclusioni tra regimi, servizi occasionali, casi non trattati, cambi
  dell'ora; 11 tipi di regola, ognuno con la lettura certa e, se serve, la prudente; legge certa = errore, da confermare
  = avviso con il motivo, senza dati mai "regolare". Demo: R-L138, R-561, R-234, R-CHIAMATA ed ESEMPIO-01 come al punto
  3 del mandato (REGOLE.md, "Orari di lavoro", con le fonti e l'elenco del "da confermare" per il consulente del lavoro).
  **Contratto della persona** (persone.json versione 2: ore previste e massime), **scelte dell'azienda e della persona**
  (`scelte_orari`, preferenza o limite), **chiave del rientro** (supervisore, 20/10: fermo minimo, fattore della guida, km in
  piu', forza; tolti HomeBreakRule, check_home_breaks e il peso della pausa). **`kzero ore`** (schema `ore` versione 1;
  K-ERR-039 e 040). **Controlli K-CTR-101 ... 126**; gli errori del piano degli orari non bloccano kzero giornata e
  kzero ore (schemi controlla 5, giornata 3, descrivi 5). Demo e demo "solo numeri" alla versione 2 (Alfa: fermo 30
  minuti, fattore 2, preferenza; Beta: 45 minuti, fattore 1,5, 15 km, limite; P-E con il suo fermo; P-D con il suo
  lavoro massimo; P-G a chiamata con 200 giornate dal 2023): 0 errori, 31 avvisi (prima 8). Per restare senza errori
  ho corretto un turno, non una regola: la gita di domenica 15 novembre porta il 561 su tutta la settimana di P-A, che
  senza il riposo regolare di 45 ore lo violava; ora venerdi' 13 il primo lo fa P-C (assegnazione del singolo giorno).
  Pacchetto di prova tests/esempi/k011-orari (dati inventati, generato dal demo): i tre esempi della pausa del supervisore, una
  violazione per tipo di regola, la corsa di 52 km con mezzi da 17, 8 e 9 posti, una corsa senza km, il titolare, il
  lavoro a chiamata, il contratto collettivo, le ore del contratto, due autisti a bordo: 15 errori (tutti del piano), 89
  avvisi. Prova di scala alla versione 2, con le leggi del demo: turni rifatti perche' le rispettino anche nella lettura
  prudente (corse piu' corte, una pausa di almeno 45 minuti a meta' turno, chi fa il pomeriggio non fa il mattino dopo):
  0 errori, 1 avviso (la media su 4 mesi del D.Lgs. 234 che esce dal periodo).
  Trovati e corretti strada facendo: un riposo di 36-41 ore a meta' settimana, in una settimana con il riposo regolare,
  veniva preso per un riposo settimanale ridotto da compensare (6 avvisi falsi nel demo, 84 nella scala); una giornata
  senza corse faceva scattare l'estensione del 561 a tutta la settimana; una scelta dell'azienda sull'ampiezza riportava i
  motivi delle leggi; uscita di kzero ore troppo grande (i dati delle corse ripetuti per ogni regime) e troppa memoria
  (il documento intero e tre copie dell'uscita): ora una persona alla volta, le corse una volta sola al giorno.
  Sabotaggio (uno alla volta, il codice rotto apposta; prove rosse), gli 11 del mandato: soste fino a 30 minuti non
  contate 1 (Orari.soste_di_30_e_di_31_minuti); estensione del 561 solo al giorno 18; persone del mezzo senza il
  conducente 4; interruzione 30 + 15 accettata 2; riposi ridotti non contati tra due settimanali 1; "da confermare"
  trattato come certo 30; come assente 18; finestra prima del periodo contata come zero (nessuna verifica parziale) 15;
  valore della persona ignorato 1; rientro con il diretto a zero tra luoghi diversi 1; limite rigido su un'assegnazione del
  singolo giorno dato come errore 1. Tutti scoperti. Con i sanitizer 796 prove su 796, 30 minuti con 3 prove insieme
  (le tre del "non verificato" sui 375 pacchetti ora sono le piu' lunghe). Fuzzing in locale sul codice finale, i 32
  bersagli 60 secondi ciascuno, 4 alla volta (ogni file deformato ora passa anche dal resoconto degli orari, quindi i
  casi al minuto sono meno di prima): 19.754 file del pacchetto, 7.313 righe di comando, 1.100.884 date e orari, 33.025
  cassaforti e 29.262 contenuti, 271.992 registri e 192.037 elenchi di voci, 166.562 password. Nessun guasto. Prove: 798
  su 798 sul programma finale (prima del K-011 701); quelle cambiate e il perche' sono elencate nella proposta. Tempi
  della prova di scala: in "Bug e limiti noti".
- 2026-10-28 - K-011 aggiunta 1 (programma, nella proposta "K-011: orari di lavoro", dopo il controllo dell'arbitro e
  la decisione del supervisore del 28/10 su OUT e tachigrafo). **Ore del contratto e scelte sul lavoro**: i conteggi
  possibili sono quelli dei regimi certi, di quelli da confermare e, se nessuno e' certo, quello senza regime; nella
  lettura certa il piu' basso, nella prudente il piu' alto: errore solo se tutti superano (caso dell'arbitro: P-A con
  2,1 ore il 14 ottobre, prima errore K-CTR-119, ora avviso K-CTR-120 con il motivo). **D.Lgs. 234 nei giorni estesi
  del 561**: da confermare, con il motivo (`estensione_come_regime`, di base "da_confermare"). **Guida delle corse
  escluse** = altre mansioni per le regole di guida del 561 nella lettura certa, guida in quella prudente con un
  avviso (`guida_delle_corse_escluse`; Reg. 561 art. 6 c. 5, TRACE II, ANAV n. 5); i trasferimenti a vuoto seguono la
  corsa a cui servono. **OUT o tachigrafo** (aziende.json versione 2, `modo_corse`): scelta per tipo di servizio,
  servizio o corsa (vince la piu' precisa); tachigrafo = il 561 (e il 234) per scelta, con la sua forza e i suoi
  codici (K-CTR-127, 128), anche per l'estensione; OUT dove la legge vuole il 561 non vale (K-CTR-132); scelte diverse
  sulla stessa corsa (K-CTR-133); dichiarazione (K-CTR-131) e forzatura cosciente (K-CTR-129, rischio K-CTR-130,
  avvisi "forzatura dell'azienda"), sempre visibili in controlla, giornata e ore. Esclusioni con `insieme_a`: dal
  consulente lo scolastico fino a 50 km e' escluso con certezza, anche con disabili a bordo; il solo disabili resta da
  confermare. **Persona in prestito**: scelte della sua azienda, soste e rientro dell'azienda del turno (documentato,
  con una prova). Demo: Alfa linee e scolastico OUT, gite con il tachigrafo; Beta linee con il tachigrafo
  (preferenza). Controllo del demo: 0 errori, 31 avvisi come prima; cambia solo il conteggio della media di 4 mesi del
  D.Lgs. 234 (K-CTR-104, persone 11 -> 5), perche' lo scolastico ora e' escluso con certezza. Pacchetto di prova: 11
  errori e 103 avvisi (prima 15 e 89): 4 errori di guida di P-561-17 diventano avvisi (guida delle corse escluse);
  avvisi nuovi per il 234 nei giorni estesi (3), forzatura, rischio e dichiarazione (3), OUT che non vale (3),
  P-DISABILI (solo disabili, da confermare) e P-FORZATA; sparisce quello di P-GUIDA (scolastico ora escluso). Prova di
  scala: 0 errori, 0 avvisi (prima 1: la media del 234, che ora non vale per nessuno: la scala ha solo servizi
  scolastici). Sabotaggi dell'arbitro che non erano scoperti, ora con le loro prove (rosse con il codice rotto): 50 km
  esatti con ">=" (programma.ore_50_km_esatti_esclusi); due settimane senza il regolare tolto
  (Orari.due_riposi_settimanali_ridotti_di_fila); soste non scritte al limite 30/31 con ">="
  (Orari.soste_non_scritte_di_30_e_di_31_minuti); due regimi certi, il piu' alto invece del piu' basso
  (Orari.contratto_con_due_regimi_certi_il_conteggio_piu_basso). Sabotaggi nuovi (prove rosse; tutti, anche quelli
  dell'arbitro, rifatti sul codice finale): ore del contratto senza i regimi da confermare 2; il piu' alto tra i
  regimi certi 1; 234 che non segue l'estensione 5; estensione del 234 sempre certa 7; guida esclusa come guida nella
  lettura certa 10; trasferimenti non legati alle corse 3; scelta del singolo servizio ignorata 5; OUT accettato dove
  la legge vuole il 561 senza forzatura 14; OUT senza forzatura trattato come forzato 13; forzatura senza avviso 6;
  dichiarazione senza nota 4; rischio della forzatura non registrato 5; forzatura come esclusione certa 5; tachigrafo
  per scelta ignorato 4. Tutti scoperti. Prove di prima cambiate: controlla_orari,
  ore/giornata_errori_del_piano_non_bloccano (numeri), ore_52_km_tutta_la_settimana ("Errore K-CTR-113" -> "Avviso
  K-CTR-114", resta "Errore K-CTR-117"), scala_controlla (1 avviso -> 0), il numero dei controlli del catalogo (126 ->
  133), tre giornate attese (solo la riga nuova "modo" delle corse). Prove: 834 su 834 (prima dell'aggiunta 798); con
  i sanitizer 832 su 832 (29 minuti, 3 prove insieme). Fuzzing in locale sul codice finale, i 32 bersagli 60 secondi
  ciascuno, uno alla volta: 22.761 file del pacchetto, 16.911 righe di comando, 2.215.593 date e orari, 77.156
  cassaforti e 74.347 contenuti, 576.836 registri e 366.716 elenchi di voci, 288.369 password. Nessun guasto.
- 2026-11-03 - K-011 aggiunta 2 (programma, ultima aggiunta, nella proposta "K-011: orari di lavoro", dopo il
  controllo dell'arbitro dell'aggiunta 1 a c8aea44). **Blocco con i soli dati particolari** (bloccante): con il
  pacchetto di prova chiuso, chi aveva solo i dati particolari (SAL) finiva kzero controlla, giornata e ore con
  K-ERR-009 ("key 'motivo' not found"): motivo e chi della forzatura e della dichiarazione ora si leggono come gli
  altri campi che possono mancare. Comandi divisi in lettura e lavoro su un pacchetto gia' letto; prova nuova che
  legge ogni pacchetto delle prove come lo ricevono chi ha solo i personali, chi ha solo i particolari e chi li ha
  tutti e lancia i tre comandi (mai un errore interno), con la copertura dei campi riservati degli schemi (il
  pacchetto di prova ora li ha tutti: forzatura su un servizio, dichiarazione su una corsa, nota di una persona,
  codici esterni e nota di un luogo privato, assenza di qualche ora); prova con la cassaforte vera (TIT, UFF, SAL).
  **Dichiarazione dato particolare** (decisione dell'arbitro), con la regola generale "campo personale dentro un dato
  particolare = legati" (motivo e chi: tutti e due i permessi). **Modo delle corse e tipo di servizio**: senza i dati
  particolari ogni corsa senza una scelta propria o del suo servizio ha la stessa riga "per un dato particolare"
  (prima la corsa per disabili del demo non aveva riga); con i dati particolari anche "nessuna scelta, decide la
  legge"; K-CTR-132 variante 4. **Regimi per scelta riservati tutti** dove ci sono scelte del tachigrafo per tipo
  (domanda fatta prima di scrivere codice; risposta dell'arbitro: riga fissa "Regimi seguiti per scelta dell'azienda:
  riservati", niente casi a meta'; K-CTR-127/128 varianti particolari). **Testi veri**: K-CTR-129 e 131 senza
  affermazioni false; K-CTR-134 e 135 quando forzatura o dichiarazione non cambiano niente. **Prova mancante** del
  tachigrafo come limite nella settimana estesa (sabotaggio dell'arbitro, chosen_weeks). Trovato strada facendo:
  K-CTR-129 era nascosto a chi aveva solo i particolari (segnato "personale" per il motivo): ora la forzatura si vede
  a tutti, con motivo e chi riservati. Semi della cassaforte per il fuzzing dal pacchetto di prova degli orari (legati
  anche dalle dichiarazioni). Demo: 0 errori, 31 avvisi (invariato). Pacchetto di prova: 11 errori, 107 avvisi (prima
  103). Prove di prima cambiate: tre giornate attese e giornata_mezzo_dati_personali (righe del modo),
  ore_tachigrafo_per_scelta_beta e ore_dichiarazione_con_una_nota (ora con --includi-dati-particolari),
  ore_forzatura_motivo_riservato, testi di K-CTR-129 in due prove, controlla_orari (K-CTR-131 non piu' di base; 129,
  134 in piu'), 103 -> 107 avvisi, catalogo 133 -> 135, Api.classi_marcate_negli_schemi,
  Orari.tachigrafo_su_una_linea_fino_a_50_km (variante 13 -> 43). Prove: 867 su 867 (prima dell'aggiunta 2: 834); con
  i sanitizer 865 su 865. Fuzzing in locale sul codice finale, i 32 bersagli 60 secondi ciascuno: 24.341 file del
  pacchetto, 16.172 righe di comando, 2.342.133 date e orari, 75.956 cassaforti e 47.036 contenuti, 578.101 registri e
  415.867 elenchi di voci, 313.458 password; nessun guasto. Sabotaggi sul codice finale (prove rosse): motivo letto di
  nuovo con at 5; dichiarazione comune 2; personale dentro un particolare non legato 5; dichiarazione nominata senza i
  dati particolari 2; forzatura nascosta a chi ha solo i particolari 2; corsa senza riga del modo quando manca la
  scelta del tipo 4; regime per scelta non riservato 3; K-CTR-127/128 senza varianti particolari 1; K-CTR-132 scelte
  diverse tra tipi comune 1; K-CTR-129 con il testo di prima 3; avvisi "non serve" mai scritti 8; forzatura da
  confermare presa per utile 1; forza del tachigrafo non estesa alla settimana 1. Tutti scoperti.
- 2026-11-04 - K-012 (programma, proposta "K-012: tipi di servizio NCC e promiscuo, clienti privati"). **1. Il tipo NCC**
  (noleggio con conducente: gite, turismo, eventi) in ogni elenco dei tipi: servizi 3, norme 3, regolamenti 3, mezzi 3,
  aziende 3; uscite dimostrazione 3 e ore 2. Il tipo dice la natura del servizio, non la licenza del mezzo (una navetta di
  operai con tragitto e orari fissi resta "altro"). Le versioni vecchie si leggono ancora e "altro" resta "altro". Categoria
  della corsa: per un servizio NCC i gruppi non la cambiano (una gita scolastica e' NCC); piu' servizi = promiscuo anche con
  un NCC. Norme 3: servizi occasionali tipo per tipo (demo: l'NCC certo, "altro" da confermare, con la fonte); usi per
  servizio: l'NCC chiede l'uso NCC con certezza, "altro" da confermare; Alfa sceglie il tachigrafo per l'NCC. Trovato strada
  facendo: il trasferimento a vuoto dalla rimessa non seguiva la corsa NCC per l'interruzione di 15 + 15 minuti dei servizi
  occasionali (errore falso): ora la segue, come per la guida delle corse escluse. **2. "Ibrido" diventa "promiscuo"** in
  uscite, messaggi, descrivi, documenti, descrizioni degli schemi in uso, prove e CLAUDE.md; le righe vecchie di DECISIONI e
  DIARIO restano (storia: fino al K-011 la categoria si chiamava "ibrido"); l'alimentazione "ibrido" dei mezzi resta.
  **3. Clienti privati**: committenti.json versione 2 con `committenti_privati` (nome e nota personali, codice e codici
  esterni comuni), mai nel "solo numeri" (K-CTR-019, varianti 8 e 9); `LegameSensibile` esteso ai privati (gruppi, fermate
  o passeggeri in un luogo sensibile, corse che ci passano anche con i trasbordi, case porta a porta con il porta a porta
  sensibile), una regola sola anche per la cassaforte. Su domanda (risposta: "nome nelle uscite") giornata versione 4 e
  dimostrazione 3 mostrano il nome del committente, filtrato; il supervisore: il nome non si perde mai, chi ha i permessi lo vede
  sempre (REGOLE.md, docs/cassaforte.md). **4. Prova di scala mista** (DECISIONI.md): 610 mezzi, 9.800 corse (40 linee oltre i
  50 km, 400 corse promiscue), NCC con pullman e auto, disabili verso 20 centri sensibili, OUT o tachigrafo per tipo e per
  servizio, 20 prestiti di persone e 10 di mezzi; 0 errori, 1 avviso (K-CTR-104: la media di 4 mesi del D.Lgs. 234 esce
  dal periodo, perche' ora il 561 vale per molte persone). Attese cambiate: scala_controlla "10000 corse, 600 mezzi ... 0
  errori, 0 avvisi" -> "9800 corse, 610 mezzi ... 0 errori, 1 avviso"; scala_giornata resta "1200 turni". Tempi sulla stessa
  macchina (4 processori, 15 GB; memoria = picco del processo), main -> K-012: controlla 10,5 -> 13,1 s (496 -> 498 MB); ore di
  una persona per l'anno 10,5 -> 13,1 s; di tutti per una settimana 11,9 -> 14,2 s; per un mese 14,8 -> 16,6 s (642 -> 663
  MB); per l'anno in testo 40,0 -> 43,9 s (1,7 -> 1,9 GB di memoria, 171 -> 243 MB di uscita), in JSON 72,1 -> 70,9 s (3,7
  -> 3,8 GB, 1,65 -> 1,81 GB di uscita); giornata di tutti 12,1 -> 14,5 s. Nessun tempo raddoppia. **5. Demo**: la gita e'
  NCC; due clienti privati inventati: CP-01 (matrimonio, sabato 2027-07-10, calendario con la data aggiunta) e CP-02
  (noleggio verso il centro diurno, mercoledi' 2027-07-07, nome legato), fatti da P-G (a chiamata) con il suo minibus
  ALFA-06 per un'assegnazione del singolo giorno; demo "solo numeri" senza i nomi. Il demo resta 0 errori, 31 avvisi
  (uguali): cambiano due conteggi, K-CTR-104 (persone 5 -> 6: P-G nei giorni dei noleggi ha il 561 e il 234) e K-CTR-109 (P-G
  375 -> 377 giornate a chiamata, 6 -> 8 giorni). Valori: 257 personali e 37 particolari -> 262 e 43 (nomi e nota dei
  privati, note delle due assegnazioni; tipi e gruppi dei servizi nuovi; tolta la descrizione del tipo "altro" della gita).
  Pacchetti di prova: tests/esempi/k011-orari resta alla versione 2 (stesso esito: 11 errori, 107 avvisi); nuovo
  tests/esempi/k012-servizi (genera_k012.py: il pacchetto degli orari rifatto sul demo di oggi piu' gita scolastica NCC,
  auto NCC da 8 posti, pullman NCC, navetta "altro", turni dei privati): 11 errori (del piano, quelli del K-011), 107 avvisi
  (due in piu' rispetto al K-011, K-CTR-107 dell'auto NCC e K-CTR-114 della navetta; due in meno, K-CTR-084 e 085, perche'
  P-G e ALFA-06 ora lavorano). **6. Documenti**: REGOLE.md (categorie, NCC, NCC e leggi sugli orari, domanda 11, clienti
  privati), docs/formato-dati.md, docs/controlli.md, docs/cassaforte.md, docs/architettura.md, docs/sicurezza.md,
  DECISIONI.md, CLAUDE.md. Nessun codice K-CTR o K-ERR nuovo (servivano solo due varianti di K-CTR-019).
  Prove: 906 su 906 (prima del K-012: 867), 39 nuove: categorie NCC e promiscuo (nucleo e pacchetto dei servizi), servizi
  occasionali tipo per tipo e nelle versioni, legame dei committenti privati (gruppo, corsa che passa dal centro, trasbordo,
  porta a porta, enti mai), privati nei messaggi e nella cassaforte, demo chiuso con TIT, UFF e SAL in giornata (testo e
  JSON), dimostrazione con i privati, pacchetto k012 (controlla, NCC con pullman e auto, navetta "altro", gita scolastica),
  scala (linea lunga, auto NCC). Prove di prima cambiate: categorie (Hybrid -> Mixed, la gita NCC), conteggi del demo (servizi, corse,
  valori, K-CTR-019 37 -> 42), versioni lette del demo, testi delle giornate e della dimostrazione con il nome del
  committente (4 uscite attese rigenerate: cambiano solo le righe dei committenti e i servizi nuovi), la prova dei 15 + 15
  minuti (ora sulla gita NCC), scala_controlla. Nessuna prova tolta.
  Con i sanitizer 904 su 904 (senza le 2 prove sul programma di rilascio), 25 minuti con 4 prove insieme (compilazione 6
  minuti).
  Fuzzing in locale sul codice finale, i 32 bersagli 60 secondi ciascuno, 4 alla volta, con i semi anche del pacchetto
  dei servizi (k012) e la cassaforte preparata da quel pacchetto (privati legati): 16.605 file del pacchetto, 15.493 righe di
  comando, 2.035.952 date e orari, 71.105 cassaforti e 27.031 contenuti, 527.280 registri e 358.362 elenchi di voci,
  291.735 password. Nessun guasto.
  Sabotaggi sul codice finale, uno alla volta, ricompilato, con tutte le prove (prove rosse): NCC che diventa scolastico
  con un gruppo di studenti 5; NCC trattato come "altro" da confermare per il 561 3; trasferimento a vuoto non legato alla
  corsa NCC 5; norme 2 con il "da confermare" dei servizi occasionali ignorato 1; "ncc" letto come "altro" 18; "ibrido"
  rimesso in uscita 4; nome del privato comune 20; privato di un servizio verso un luogo sensibile non legato 1; privato con
  una corsa che passa da un luogo sensibile non legato 1; nome del committente non filtrato 8; nome e nota del privato nel
  "solo numeri" 1; nome del privato legato a chi ha solo i dati personali nei messaggi: 0 al primo giro, quindi la prova
  nuova Api.committente_privato_nei_messaggi, poi 1; linee oltre i 50 km escluse dal 561 27 (anche la scala); committenti
  privati non letti 123; formato-dati senza il riferimento a committenti 2: 1. Tutti scoperti.
- 2026-11-04 - K-013 (programma, proposta "K-013: orari senza i dati particolari e prove mancanti"). **1. Orari senza i dati
  particolari** (decisione dell'arbitro, DECISIONI.md): senza i dati particolari, per permesso o per parametro, tutto cio' che
  negli orari dipende dal tipo di servizio delle corse e' riservato: i regimi che ne dipendono (dai dati: tipi di servizio,
  esclusioni, servizi occasionali, come_regime, esclude; il regime per scelta se ne dipende quello di legge o se la scelta e'
  per tipo), quando valgono e perche', "Non valgono", estensioni, lavoro contato, notturno, tipo dei riposi, verifiche
  parziali, il lavoro per il contratto e "senza regime" (se uno di loro conta il lavoro), "nessuna legge" (se uno di loro e'
  una legge sugli orari) e i problemi, che si contano soltanto (`Problem::by_service_kind`, `dal_tipo` nel catalogo; tolte le
  varianti +30 di K-CTR-127 e 128). Niente casi a meta': in kzero ore una riga fissa per persona (schema ore 3,
  `regimi_dal_tipo_di_servizio`), senza i codici dei regimi; mai piu' "Problemi degli orari: nessuno" senza i dati
  particolari. Domanda fatta prima di scrivere il codice (cassaforte: le due richieste del mandato non stavano insieme),
  risposta "uguali sul tipo": il titolare senza il parametro legge "riservato", chi ha i soli dati personali "non verificato"
  (anche nella riga dei regimi per scelta). **Prova per differenza** (tests/test_unione.cpp): 30 coppie (le 10 coppie di
  tipi su tre servizi: escursione NCC con il pullman, disabili del centro diurno fino a 50 km, noleggio con l'auto da 9
  persone), tutte senza errori nei dati, nessuna differenza fuori dai totali; con i dati particolari ogni coppia di tipi
  cambia l'esito delle leggi in almeno un servizio. Con il programma di main le stesse coppie avevano uscite diverse in 28
  su 30 (le due che no, NCC e "altro" nel centro diurno e con l'auto, hanno lo stesso esito delle leggi). Trovati
  fuori dagli orari e non corretti (domanda per l'arbitro): K-CTR-068 e K-CTR-069 dicono il tipo di servizio senza i dati
  particolari (in "Bug e limiti noti"). **2. Persona in prestito**: Gamma (inventata, nel pacchetto dei servizi) senza scelte
  del tachigrafo per tipo; P-GAMMA-PRESTITO in prestito a Beta ha la riga fissa e il regime per scelta riservato, P-GAMMA no;
  chosen_by_kind resta (DECISIONI.md). **3. Prove mancanti dei servizi occasionali**: corsa promiscua NCC + scolastico nei due
  ordini, trasferimento che non si sa a quale corsa serve vicino a una corsa NCC, norme 2 senza da_confermare o con false.
  **4. Una funzione sola** per la corsa a cui serve un trasferimento a vuoto (`served_trip`), uscite identiche. **5.
  Documenti**: DECISIONI.md (al posto della nota del K-011 aggiunta 2), docs/controlli.md, docs/cassaforte.md,
  docs/architettura.md, CLAUDE.md. Nessun codice K-CTR o K-ERR nuovo.
  Demo: 0 errori, 31 avvisi (uguali); di base 13 avvisi ora si contano soltanto (prima 0). k011-orari: 11 errori e 107 avvisi
  (uguali), di base 8 errori e 27 avvisi contati soltanto. k012-servizi: 11 errori, 108 avvisi (uno in piu': K-CTR-045, Gamma
  senza mezzi), di base 8 errori e 29 avvisi contati soltanto. Prove: 929 su 929 (prima del K-013: 906), 23 nuove. Prove di
  prima cambiate: le prove del calcolo delle leggi che guardavano le leggi senza i dati particolari ora le chiedono
  (--includi-dati-particolari: 52 km, 50 km, 50,1 km, senza km, guida delle corse escluse, D.Lgs. 234 nei giorni estesi,
  titolare, forzatura, forzatura che non serve, errori del piano, controlla_orari_dati_personali, k012_controlla,
  scala_controlla), con il testo delle corse che ora dice il tipo; le prove della riservatezza seguono la regola nuova
  (settimana della gita, controlla_orari, controlla_non_serve_di_base, 15 + 15 "altro", tachigrafo per tipo, riga fissa,
  rientri giustificati, i conteggi "Problemi sui dati particolari" del demo e di tre pacchetti rotti, la variante +30 di
  K-CTR-128, la tabella di docs/controlli.md); k012_controlla 107 -> 108 avvisi. Nessuna prova tolta.
  Sabotaggi sul codice finale, uno alla volta, ricompilato, con tutte le prove (prove rosse): riga di un regime che dipende
  dal tipo visibile 12; segno dei problemi ignorato nel catalogo 14; segno mai messo dal nucleo 14; lavoro per il contratto
  visibile 8; "nessuna legge" visibile: 0 al primo giro, quindi il terzo servizio della prova per differenza e due prove sul
  programma, poi 4; come_regime non seguito 11; esclude non seguito: 0 al primo giro (nel demo il regime escluso
  dipende gia' dal tipo), quindi la prova del nucleo criterio per criterio, poi 1; K-CTR-104 senza il segno 9;
  K-CTR-132 senza il segno: 0 al primo giro (nessuna scelta OUT per corsa dove vale il 561), quindi due prove, poi
  1; riga fissa solo per chi lavora 1; "nessuno in questo periodo" 2; "riservato" a chi non ha il permesso 1;
  regime per scelta che dipende dal tipo solo con le scelte per tipo 1; riga del prestito tolta (M4) 3; certezza piu' alta
  tra i servizi di una corsa 1; trasferimento che non si sa trattato come certo 1; norme 2 senza da_confermare lette da
  confermare 1; la funzione sola cambiata in un punto 14 (rosse le prove di tutte e due le regole). Tutti scoperti.
  Con i sanitizer 927 su 927 (senza le 2 prove sul programma di rilascio), 2 prove insieme; al primo giro AddressSanitizer ha trovato un uso di memoria liberata nella prova per
  differenza (le corse lette da un resoconto gia' distrutto: un errore della prova, non del programma), corretto.
  Fuzzing in locale sul codice finale, i 32 bersagli 60 secondi ciascuno, 2 alla volta, con i semi anche del pacchetto dei
  servizi rigenerato: 19.166 file del pacchetto, 15.931 righe di comando, 2.051.694 date e orari, 67.793 cassaforti e 37.265
  contenuti, 543.762 registri e 361.217 elenchi di voci, 343.263 password. Nessun guasto. Tempi della prova di scala non
  rimisurati: il calcolo non cambia, cambia solo cosa si mostra.
- 2026-11-05 - Regola del supervisore, registrata in CLAUDE.md (nella proposta del K-013, perche' CLAUDE.md passa da una proposta):
  ogni resoconto per l'arbitro e ogni documento utile al progetto si consegna sempre come file da scaricare; il supervisore lo mette
  nella cartella giusta del suo PC (i resoconti in C:\Users\BULLFROG\Desktop\LAVORO\K-ZERO\K-ZERO CC). Una sessione nel
  cloud non raggiunge il PC: il resoconto del K-013 e' stato consegnato da scaricare.
- 2026-11-05 - K-014 (programma, proposta "K-014: requisiti per tipo senza i dati particolari"). **1. Requisiti che dipendono
  dal tipo di servizio** fuori dagli orari, dai dati e mai dal nome (`kind_requirements`, src/nucleo/turni.hpp): usi dei mezzi
  per tipo (regolamenti e norme), autorizzazione del committente per tipo, vincolo di destinazione con tipi di servizio,
  condizioni dei regolamenti con tipi di servizio (oggi nessuna uscita le usa). Cercando chi legge il tipo fuori dagli orari
  trovati anche la categoria della corsa (gia' particolare in kzero dimostrazione) e lo schema dei servizi (sotto). **2. Senza i
  dati particolari** (per permesso o per parametro) si contano soltanto, con il segno del K-013 (`by_service_kind`, `dal_tipo`):
  K-CTR-068 dell'autorizzazione del committente, K-CTR-069, K-CTR-072 con un vincolo per tipo, K-CTR-067 varianti 4 e 6. Scelta A
  del supervisore (5/11): se il pacchetto ha almeno un requisito che dipende dal tipo, di ogni turno scoperto o senza mezzo per un fatto
  con le date si vedono il fatto, i giorni e la persona o il mezzo previsto, il perche' no, con lo stesso testo e la stessa
  posizione per ogni causa (K-CTR-078 variante 5, K-CTR-079 variante 3, kzero giornata, kzero ore; `motivo_dei_turni_riservato`
  in src/api/riservatezza.hpp); lo stesso turno scoperto per cause diverse e' un problema solo; per chi non ha il permesso dei
  dati particolari la giornata dice "il motivo non e' verificato". Con i dati particolari tutto come prima. Trovata e chiusa
  una fuga in piu': "manca il campo obbligatorio 'tipo_descrizione'" (K-CTR-007) diceva il tipo "altro"; ora un campo
  obbligatorio particolare che manca si conta soltanto (variante 1, dalla classe del campo nello schema). **3. Prova per
  differenza estesa** (tests/test_unione.cpp), con i requisiti veri del demo: S-SCU-AM, S-DIS, S-LIN-B610, le 10 coppie di tipi
  ciascuno; 20 coppie della prova (con i dati particolari cambiano i requisiti o il piano; elenco atteso nella prova), 10 in
  piu' come controllo; differenze ammesse in DECISIONI.md (totali; il piano e quello che ne segue), ricerca dei testi e delle
  posizioni delle cause. Nessuna fuga; con il programma di main fughe in tutte le 20 coppie (14 nel confronto, le 6 di
  S-LIN-B610 con la ricerca delle cause). **4. Prova mancante del K-013 (B2)**: norme con il solo Reg. 561 come legge che
  dipende dal tipo, con regole solo su guida e riposi: "nessuna legge vale" riservato. **5. Documenti**: DECISIONI.md,
  docs/controlli.md, docs/sicurezza.md (rischio che resta), docs/cassaforte.md, docs/architettura.md, CLAUDE.md. Nessun codice
  K-CTR o K-ERR nuovo (varianti nuove di K-CTR-007, 078, 079).
  Demo: 0 errori, 31 avvisi, di base 13 contati soltanto (uguali). k011-orari: 11 errori e 107 avvisi; k012-servizi: 11 errori e
  108 avvisi (uguali). Prove: 961 su 961 (prima del K-014: 929), 32 nuove. Prove di prima cambiate: quelle che si aspettavano
  di base K-CTR-069 (mezzo senza l'uso richiesto) o il motivo di un turno scoperto o senza mezzo (assenza, fermo, demo con i
  dati personali, giornata della persona assente), ora con la versione di base e quella con i dati particolari. Nessuna prova
  tolta.
  Con i sanitizer 959 su 959 (senza le 2 prove sul programma di rilascio); le tre prove per differenza nuove con i sanitizer
  durano da 3 a 7 minuti ciascuna (49 secondi la piu' lunga senza). Per farle girare in locale con clang serve il pacchetto
  libclang-rt-18-dev anche per i sanitizer, non solo per il fuzzing (qui mancava: AddressSanitizer non si collegava).
  Fuzzing in locale sul codice finale, i 32 bersagli 60 secondi ciascuno, 2 alla volta: 19.445 file del pacchetto, 15.457 righe
  di comando, 2.505.643 date e orari, 71.806 cassaforti e 36.169 contenuti, 555.537 registri e 370.954 elenchi di voci, 312.778
  password. Nessun guasto. Nessun file di dati nuovo o cambiato: i semi sono quelli di prima.
  Sabotaggi sul codice finale, uno alla volta, ricompilato, con tutte le prove (prove rosse): K-CTR-068 dell'autorizzazione del
  committente visibile di base 5; K-CTR-069 visibile 5; K-CTR-072 con un vincolo per tipo visibile 4; K-CTR-067 varianti 4 e 6
  visibili 1; il perche' del turno senza mezzo visibile in kzero giornata 6; la causa di K-CTR-078 visibile con i dati personali
  7; il testo senza causa solo per le cause del tipo e non per il fermo 2 (e in kzero giornata solo per l'uso del mezzo 2); un
  requisito del punto 1 non riconosciuto (l'autorizzazione del committente) 1; B2 (law solo dalle regole sul lavoro) 1, prima 0;
  K-CTR-007 del campo particolare che manca visibile 1; il testo senza motivo anche senza requisiti del tipo 1; la posizione del
  fatto tenuta nel testo senza motivo 8. Tutti scoperti.
- 2026-11-10 - K-015 (programma e documenti, proposta "K-015: deposito pubblico"). Il deposito e' pubblico dal 5/11/2026;
  scelte del supervisore del 5/11 e dell'8/11: la storia resta com'e', si sistemano i file di oggi, i luoghi restano.
  **1. Quattro nomi tolti dai file di oggi.** Sul main di oggi (a76263f) il controllo nuovo trovava 130 punti in 27 file
  (nome a 20, b 85, c 18, d 7); ora 0. Al loro posto "ALP", "il supervisore", "il consorzio" (nei codici esterni il sistema
  "Consorzio"), "l'azienda del trasporto pubblico provinciale" (nei codici esterni il sistema "Trasporti Provinciali"), in
  documenti, commenti, descrizioni degli schemi (anche delle versioni vecchie: solo il testo, nessun cambio di struttura ne'
  di versione), prove, strumenti e pacchetti di prova. La nota della rotazione del demo dice ALP: nessuna uscita la mostra
  (solo kzero esporta la riscrive nei file), quindi nessuna prova da aggiornare. Prova delle password con un altro nome
  inventato, stessa logica. Esempi di codici esterni sostituiti con codici inventati. tests/esempi/k011-orari: cambia solo
  la nota, nello script e nel pacchetto; verificato rigenerando con lo script cambiato dal demo del K-011 (git show
  9fe6cfb:esempi/demo) in una cartella temporanea: l'unica differenza con il pacchetto di prima e' la nota, e il pacchetto
  rigenerato e' identico a quello nuovo. Rigenerato anche tests/esempi/k012-servizi dal demo di oggi: identico.
  **2. Copia congelata tests/esempi/k010-cassaforte rifatta** (la stessa nota stava nella cassaforte, cifrata con la
  password di prova pubblica): programma del K-010 (main 3f09c19, parametri di rilascio), demo del K-010 con la sola nota
  cambiata, la sequenza letta con kzero registro su una copia di lavoro (chiudi da TITOLARE con conservazione 2099-12-31,
  aggiungi-utente UFFICIO con i dati personali e SALUTE con i dati particolari, stesse password). Verifiche su copie di
  lavoro: JSON in chiaro identici byte per byte tranne cassaforte.id; cambiano solo quello, cassaforte.kzc e registro.kzr
  (3 voci); la nota esportata dice ALP e l'esportazione coincide con il demo del K-010 con la sola nota cambiata;
  kzero controlla dei tre utenti, testo e JSON, uguale alla copia di prima; nessuna prova cambiata.
  **3. Nessun dato vero nel deposito: regola e reti.** Regola in CLAUDE.md (Confini). .gitignore: i formati dei dati
  (xlsx, xls, xlsm, ods, csv, pdf, docx, doc, kzc, kzr; maiuscole e minuscole) ignorati fuori da tests/ ed esempi/. Prova
  deposito.nomi_e_file (etichetta deposito): lo strumento tests/strumenti/controlla_deposito cerca i quattro nomi in tutti i
  file di testo della cartella del deposito (fuori da build*/ e .git), parola intera, maiuscole e minuscole, quello di due
  parole anche a capo o con un segno di commento in mezzo, anche nei percorsi, e fuori da tests/ ed esempi/ i file di quei
  formati e i manifesti di un pacchetto; conosce solo le impronte SHA-256 dei nomi (libsodium), i messaggi dicono file, riga
  e quale nome (a-d), mai il nome. Prova dello strumento (test_deposito) con una lista finta di nomi inventati, un caso per
  ogni regola (anche maiuscolo, a capo e nei commenti). Controllo GitHub "Nomi della proposta" (nomi.yml,
  tests/strumenti/controlla_proposta.sh): titolo della proposta e messaggi dei commit nuovi, anche quando cambia il titolo.
  **4. Rami delle proposte unite** (1-13): le teste dei 10 rami claude/* rimasti sono le teste di proposte unite; non
  cancellati, perche' questa sessione non ha il permesso di cancellare rami (rifiuto HTTP 403): li cancella il supervisore,
  elenco nel resoconto. **5. Documenti**: CLAUDE.md (regola e comando della prova), DECISIONI.md, docs/sicurezza.md (deposito
  pubblico: cosa e' pubblico, la regola, le reti e i loro limiti), docs/architettura.md (etichetta deposito). Nessun cambio
  di funzionamento di kzero: forma delle uscite, versioni degli schemi, codici K-CTR e K-ERR uguali.
  Prove: 969 su 969 (prima 961), 8 nuove (le 7 dello strumento con la lista finta, test_deposito, e
  deposito.nomi_e_file); nessuna prova di prima cambia esito (quella delle password usa un altro nome inventato con le
  stesse attese). Ogni commit della proposta compila senza avvisi e passa le prove da solo (961, 961, 969, 969). Con i
  sanitizer 967 su 967 (senza le 2 prove sul programma di rilascio), 30 minuti con 4 prove insieme. Fuzzing in locale sul
  codice finale, i 32 bersagli 20 secondi ciascuno come nel controllo GitHub, 4 alla volta: nessun guasto (nessun bersaglio
  nuovo: lo strumento del deposito legge solo i file del deposito, mai dati di un utente).
  Sabotaggi sul codice finale, uno alla volta (prove rosse): nome a in un commento C++ 1; nome b tutto maiuscolo in un
  commento CMake 1; nome c in un commento del controllo GitHub 1; nome d a capo in un commento C++ 1; un file .xlsx in
  docs/ 1; un pacchetto.json in docs/ 1; un nome in un messaggio di commit di prova (in locale, mai pubblicato, poi tolto)
  e il nome d a capo nel titolo di una proposta: lo script del controllo GitHub esce con 1; nello strumento: senza le
  minuscole 5, nome di due parole non piu' a capo 3, ogni file con un byte zero trattato come binario 1, formati vietati
  anche in tests/ ed esempi/ 2, messaggio che ripete la parola trovata 3, nome di due parole mai cercato 3, cartelle
  build*/ non escluse 2. Tutti scoperti; nessun messaggio del controllo ha scritto un nome.
- 2026-11-10 - K-016 (programma e documenti, proposta "K-016: reti del deposito e controlli obbligatori"). Scelte del
  supervisore del 10/11: la storia resta com'e', controlli obbligatori, anche i documenti passano da una proposta.
  **1. Cartelle saltate = quelle di .gitignore.** Lo strumento del deposito saltava ogni cartella in cima che comincia con
  "build" (una "buildx/" sarebbe stata salvata senza controllo); ora salta esattamente `build` e `build-*` a ogni livello,
  piu' .git e --escludi. Nessun file salvato sta in cartelle con quei nomi (git ls-files). Prova nuova
  Deposito.CartelleSaltateComeGitignore: legge .gitignore dall'albero dei file (anche senza .git) e fallisce se le righe
  sulle cartelle non sono quelle saltate; piu' due prove sulle regole (CartellaSaltata, RigheDelleCartelle).
  **2. Lettere e cifre separano le parole** (nei due versi), il resto della regola resta; nessuna eccezione. Sul main di
  oggi (611c67b) nessun falso allarme. Prova nuova LettereECifreSeparano.
  **3. Testi solo UTF-8, binari solo da un elenco**: oggi .kzc e .kzr dentro tests/ ed esempi/ (gli unici file non UTF-8
  di oggi sono la cassaforte e il registro di tests/esempi/k010-cassaforte); ogni altro file non UTF-8 e' un problema ("non
  e' testo UTF-8 ne' un binario ammesso"); un testo con il BOM di UTF-16 o UTF-32 si decodifica (anche le coppie di
  surrogati) e se ne cercano i nomi. Gli 8 file UTF-8 con un byte zero (semi e un caso del fuzzing) restano testo, come
  prima. Prove nuove TestiUtf8EBinariAmmessi e BinariAmmessi; la prova della cartella aggiornata (Latin-1 e un binario
  sconosciuto ora sono problemi, la cassaforte fuori da tests/ ha anche il problema della codifica, cartelle build
  annidate saltate). **4. Descrizione della proposta**: il controllo "Nomi della proposta" la guarda come il titolo,
  passata come variabile (vuota = nessun problema; lo script vuole tutte e due le variabili, anche vuote); il lavoro si
  chiama ora titolo-descrizione-e-commit; riparte gia' quando la proposta si modifica (edited, verificato sulla proposta).
  **5. Documenti con proposta**: CLAUDE.md, "Come si salvano le modifiche": niente piu' salvataggi diretti su main.
  **6. Documenti**: CLAUDE.md (Confini: testi UTF-8 e binari dall'elenco; reti; comando locale con la descrizione),
  DECISIONI.md, docs/sicurezza.md (reti nuove; il limite dei salvataggi diretti vale finche' il supervisore non accende la
  regola; cosa resta fuori), docs/architettura.md (etichetta deposito), commenti dei due controlli GitHub. Nessun cambio di
  kzero: uscite, schemi, codici K-CTR e K-ERR uguali.
  Strumento sul main di oggi: 374 file letti come testo, 2 binari ammessi, nessun problema; sul codice finale lo stesso.
  Prove: 975 su 975 (prima 969), 6 nuove; ogni commit compila senza avvisi e passa le prove da solo (972, 973, 975, 975,
  975). Con i sanitizer 973 su 973 (senza le 2 prove sul programma di rilascio), compilati senza avvisi. Fuzzing in locale
  sul codice finale, i 32 bersagli 20 secondi ciascuno come nel controllo GitHub: nessun guasto (nessun bersaglio nuovo:
  lo strumento del deposito legge solo i file del deposito, mai dati di un utente).
  Sabotaggi sul codice finale in una cartella temporanea, uno alla volta: un nome in un file di "buildx/" in cima 1
  problema; un nome in "docs/build/" e in "tests/x/build-prova/" 0 (saltate, come per git); "<nome>2027" e "78<nome>" in
  un commento 2; un testo UTF-16 con BOM in docs/ con un nome 2 (codifica e nome, con la riga), senza nome 1; un testo
  Latin-1 in docs/ 1; un .png in docs/ 1; la cassaforte .kzc copiata in docs/ 2 (formato e codifica); in .gitignore
  "build-*/" cambiata in "build*/", una riga "node_modules/" in piu', "build/" tolta, "build/" cambiata in "/build/": la
  prova del punto 1 fallisce ogni volta; un nome nella descrizione (anche a capo, con a capo Windows) con lo script locale:
  uscita 1, e senza la variabile della descrizione uscita 2. Nello strumento: cartelle "build*" 3 prove rosse, lettere e
  cifre di nuovo insieme 2, ogni file non UTF-8 come binario ammesso 2, binari ammessi in ogni cartella 2, estensione
  senza maiuscole e minuscole 2, cartelle saltate solo in cima 1, niente BOM UTF-16, UTF-32 letto come UTF-16, big endian
  letto come little, surrogati non uniti 1 ciascuno (quest'ultimo all'inizio non era scoperto: aggiunto il caso dei
  surrogati alla prova). Tutti scoperti; nessun messaggio ha scritto un nome.
- 2026-11-10 - K-016 aggiunta 1 (byte zero nei testi, stessa proposta). Il controllo dell'arbitro ha confermato il buco
  segnalato: un testo UTF-16 senza BOM di lettere semplici e' anche UTF-8 valido e passava (uscita 0). **1. Byte zero solo
  in un elenco di cartelle**, nello strumento come i binari ammessi: conta l'inizio del percorso, oggi solo tests/fuzz/;
  fuori di li' un testo UTF-8 con un byte zero e' un problema ("un testo con byte zero (es. UTF-16 o UTF-32 senza BOM) si
  salva di nuovo in UTF-8"). Gli 8 testi con byte zero di oggi stanno tutti sotto tests/fuzz/ (7 semi dei parametri e un
  caso del fuzzing; gli altri due file con byte zero sono la cassaforte e il registro, binari ammessi). **2. Nomi anche
  senza i byte zero**: in ogni testo con byte zero (anche in tests/fuzz/) i nomi si cercano nel testo com'e' e con i byte
  zero tolti, con le righe del file; un nome trovato nei due modi alla stessa riga si segnala una volta. Sugli 8 file di
  oggi nessun falso allarme. **3. Documenti**: CLAUDE.md (Confini), DECISIONI.md (corretta la riga K-016, che diceva un
  byte zero buono ovunque), docs/sicurezza.md (tolto il limite, scritto cosa resta: un nome senza BOM di lettere non
  semplici), commento di deposito.hpp. Prove cambiate: CartellaFileFormatiManifestiEsclusioni ("docs/argomenti", UTF-8
  con byte zero e un nome, ora anche il problema del byte zero) e TestiUtf8EBinariAmmessi (lo stesso caso senza nome
  spostato in tests/fuzz/semi/parametri/, dove resta buono); nuove ByteZero e CartelleConByteZero. Prove: 977 su 977
  (prima 975), compilate senza avvisi; con i sanitizer 975 su 975 (senza le 2 prove sul programma di rilascio); fuzzing
  in locale, 32 bersagli 20 secondi ciascuno: nessun guasto. Sabotaggi sul codice finale in una cartella temporanea: UTF-16 LE e BE senza BOM con un nome in docs/ 2
  problemi ciascuno (byte zero e nome, alla riga giusta); lo stesso in tests/fuzz/semi/ 1 (il nome); UTF-8 con un byte
  zero senza nome in docs/ 1 e in tests/ fuori da tests/fuzz/ 1; un nome attaccato a un byte zero in tests/fuzz/ 1;
  UTF-32 LE senza BOM con un nome in tests/fuzz/casi/ 1; codice finale 0. Nello strumento: nomi non cercati senza gli
  zeri 1 prova rossa, doppioni non tolti 1, byte zero ammesso ovunque 2, tutta tests/ ammessa 2, inizio del percorso
  senza la barra 2. Tutti scoperti; nessun messaggio ha scritto un nome.
- 2026-11-11 - K-017 (programma e documenti, proposta "K-017: piano senza i dati particolari"). Scelta A del supervisore
  dell'11/11; difetto trovato dall'arbitro nel controllo del K-014 (c'era dal K-010): per chi non apre i dati particolari il
  tipo dei servizi, che non gli arriva, diventava "altro" e il piano applicava i requisiti di "altro". Domanda prima del
  codice (un turno incerto solo in parte): risposta "persona e mezzo separati". **1. Tipo non noto**: `MaybeKnown<T>` per il
  tipo dei servizi e dei gruppi, senza confronto ne' conversione (il compilatore ha fermato ogni punto che lo leggeva, anche
  3 prove); il lettore non mette piu' "altro". Il tipo dei gruppi senza i particolari si usa solo nella categoria della corsa
  (kzero dimostrazione, gia' riservata): ora non nota. **2. Regola per ogni tipo** (`possible_kinds`, `Outcome`): usi dei
  mezzi, autorizzazione del committente, vincolo di destinazione; negli orari regimi, servizi occasionali e modo delle corse.
  Il piano (`ShiftDay`) dice se persona, mezzo e mezzo a bordo sono certi; un fatto che vale solo con il mezzo (abilitazione,
  autorizzazione) con il mezzo non verificato non e' verificato; un risultato non verificato tiene il valore previsto.
  **3. Giornata versione 5**: "NON VERIFICATO: ... dipende dal tipo di servizio (dato particolare)", persona e mezzo previsti,
  totali solo certi (uno per uno in DECISIONI.md), quanti turni non verificati, riga in cima precisa. **4. Controlla versione
  6**: i controlli dei turni sul piano chiedono solo i dati personali; i problemi certi si vedono (K-CTR-078 variante 6 e
  079 variante 4, "il motivo non e' verificato"), quelli che dipendono dal tipo si contano soltanto in una riga sempre
  presente; K-CTR-071 resta non verificato. Altre uscite che usano il piano: kzero ore (resta com'era, cambia solo il totale
  del controllo) e kzero dimostrazione (solo il demo in chiaro).
  Demo chiuso, utente con i soli dati personali, 2027-07-07: prima "9 turni (nessuno scoperto, 3 senza mezzo), 8 persone, 4
  mezzi" con T-PRIMO, T-SECONDO e T-NOTTE senza mezzo inventati; ora "9 turni (nessuno scoperto, nessuno senza mezzo, 3 non
  verificati), 8 persone, 4 mezzi": il mezzo ALFA-05 dei tre turni non e' verificato (come linea va, come NCC o "altro" no
  dopo il 2027-06-30) e in T-SECONDO anche la persona (la CQC-P di P-C e' scaduta: conta solo se il mezzo c'e'). Il titolare:
  "1 scoperto, nessuno senza mezzo, 8 persone, 5 mezzi", prima e dopo. 2026-11-11: nessun turno non verificato (8 su 8
  certi), giornata uguale tranne la riga in cima. Controlla dello stesso utente: prima 4 avvisi e i controlli dei turni tutti
  non verificati; ora 6 avvisi (K-CTR-078 di T-PRIMO il 2026-11-20 e K-CTR-082) e "20 errori e 5 avvisi" non verificati.
  Uscite di confronto (programma del K-016 e finale, 4.432 uscite: tutti i giorni del periodo per quattro pacchetti, testo e
  JSON, controlla e ore con e senza parametri, titolare e utente con i soli personali sul demo chiuso): per il titolare e il
  pacchetto in chiaro testo identico; in JSON cambiano solo la versione e i campi nuovi, vuoti (2.933 uscite controllate
  campo per campo); per l'utente con i soli dati personali cambiano solo giornata e controlla, e in kzero ore di tutto il
  periodo solo il totale del controllo (4 avvisi, ora 6).
  Prove: 1.002 su 1.002 (prima 977), compilate senza avvisi; 25 nuove: la prova per differenza del punto 5 per ognuno degli
  11 servizi del demo (55 varianti: (a) giornata e controlla identiche tra le varianti per chi ha i soli dati personali, (b)
  ogni risultato certo del piano uguale a quello del titolare in ogni giorno, e lo stesso per i problemi dei controlli dei
  turni, giorno per giorno; saltate per (b), come chiede il mandato, le 13 varianti (scritto 14 nel messaggio del commit e nel primo resoconto:
  sbagliato) in cui il titolare ha errori nei dati:
  S-SCU-AM linea e disabili, S-DIS linea, scolastico, NCC e altro, S-ASILO linea e disabili, S-DIS-GIO linea, S-LIN-B620 NCC e
  altro, S-MATRIMONIO linea, S-PRIVATO-CENTRO linea; provata a parte anche (b) su quelle: tutto uguale), due casi che il demo
  non ha (mezzo abituale di una persona non verificata; sovrapposizione dei mezzi con un turno non verificato), il demo del
  2027-07-07, il tipo mai "altro" e i tipi dello schema, codici esterni e nomi che non cambiano niente, C9 (testo e JSON) e le
  uscite attese del titolare per il 2027-07-07 (prese dal programma del K-016). Cambiate: il confronto dei problemi tra utenti
  sui 375 pacchetti ora giorno per giorno; le attese di UFFICIO in controlla. Ogni commit compila e passa le prove da solo
  (977, 977, 977, 1.002). Con i sanitizer 998 su 998 (senza le 2 prove sul programma di rilascio), poi, aggiunte le due prove
  mirate, le 25 prove nuove di nuovo: tutte; compilati senza avvisi. Fuzzing in locale, 32 bersagli 20 secondi ciascuno: nessun guasto. Sabotaggi sul codice finale, uno alla volta
  (prove rosse): tipo non noto letto di nuovo come "altro" 16; un requisito valutato per un solo tipo 5; un turno non
  verificato contato nei totali 12; un problema non verificato mostrato come certo in controlla 14 (al primo giro solo 1, la
  riga dei conteggi: aggiunto alla prova per differenza il confronto dei problemi e del resoconto); per il titolare cambia una
  riga della giornata 6; il calcolo guarda un codice esterno 5; C9 di nuovo contato tra i particolari 4; un fatto sul mezzo
  non verificato dato per certo 4; la persona non verificata tolta dal turno 2; il mezzo abituale che non segue la persona non
  verificata 1 e le sovrapposizioni tutte certe 1 (al primo giro 0: nel demo questi casi non c'erano, aggiunte le due prove
  mirate). Tutti scoperti.
- 2026-11-11 - K-017 aggiunta 1 (stessa proposta, commit nuovi). Controllo dell'arbitro della proposta n. 16: tre cose.
  **1. Problemi possibili dei turni**: per chi ha i soli dati personali la riga "... non sono verificati ...: 20 errori e 5
  avvisi" sembrava dire che i dati hanno 20 errori (il titolare con tutti i dati ne ha 0). Ora: "Controlli dei turni: si
  vedono i problemi certi. Ci sono anche problemi possibili (20 errori possibili e 5 avvisi possibili): dipendono dal tipo di
  servizio (dato particolare, che l'utente non puo' aprire) e possono esserci o no; con i tipi veri anche nessuno. Non sono
  problemi certi: non sono ne' tra i problemi ne' nel riepilogo."; con zero "nessun problema possibile (...)"; con solo
  problemi possibili "Nessun problema certo."; JSON `problemi_possibili_dei_turni` (controlla versione 6, non ancora uscita).
  Documenti: controlli.md, cassaforte.md, sicurezza.md, lo schema controlla v6, DECISIONI.md. Prove: nuova
  Unione.ProblemiPossibiliDeiTurni (il demo; una variante senza i problemi certi di quell'utente: "Nessun problema certo.";
  senza requisiti del tipo: zero), cambiate le attese di UFFICIO sul pacchetto congelato ("18 errori possibili e 5 avvisi
  possibili") e la sua forma JSON.
  **2. Mezzo a bordo e secondo autista non verificati** (prove che mancavano: nel demo T-B-ACCOMP e' sempre a bordo di BETA-01,
  certo, e un secondo autista non c'e'; il sabotaggio dell'arbitro in aboard(), "nessun mezzo" aggiunto solo se la lista dei
  mezzi possibili e' vuota, passava tutte le 1.002 prove). Nuove prove, sulla sonda dell'arbitro (BETA-01 con un'autorizzazione
  all'uso LINEA scaduta il 2026-10-31): Unione.PianoSenzaParticolariMezzoABordo e, con un turno da secondo autista in piu'
  (T-B-SECONDO, fatto da P-B5 con la patente D scaduta, tutto inventato), Unione.PianoSenzaParticolariSecondoAutista. Tutte e
  due con i criteri (a) e (b) sulle 5 varianti di S-ASILO e, il 2026-11-20, con S-ASILO scolastico e di linea: chi ha i soli
  dati personali vede le stesse uscite (T-B-ASILO con il mezzo non verificato, "A bordo del mezzo: non verificato - previsto
  BETA-01", per il secondo autista "Persona: non verificata - prevista P-B5"); il titolare, senza errori nei dati, con S-ASILO
  scolastico BETA-01 (e il secondo autista scoperto), di linea T-B-ASILO senza mezzo, nessun mezzo a bordo (e il secondo
  autista c'e'). Il controllo dei totali della giornata JSON guarda anche il mezzo a bordo. Sabotaggi: quello dell'arbitro e
  "abilitazione del secondo autista guardata solo sul primo mezzo possibile", tutti e due scoperti.
  **3. Sanitizer, una parte delle varianti** (scelta dell'arbitro: il lavoro del sanitizer su GitHub durava 95 minuti). Nella
  costruzione con il sanitizer (KZERO_SANITIZER accende KZERO_PROVE_COL_SANITIZER per test_unione) la prova per differenza del
  piano fa per ogni servizio il suo tipo e quello dopo nell'elenco; S-LIN-B610 e i casi mirati tutti i tipi; nella costruzione
  normale tutto come prima. Ogni prova scrive quali varianti ha fatto; nuova prova PianoSenzaParticolariVariantiDelSanitizer
  sulla regola. CLAUDE.md (Comandi) e DECISIONI.md.

- 2026-11-12 - K-018 (programma e documenti, proposta "K-018: avviso sui nomi liberi"). Scelte del supervisore del 12/11:
  K-018 piccolo, solo avvisi, niente controllo sui numeri dei codici esterni. Due domande prima del codice: norme e
  regolamenti fuori dal controllo delle parole sulla salute (risposta "Escluse") e i nomi solo con tutti e due i permessi
  (risposta "Due permessi"). **Tre avvisi nuovi** (docs/controlli.md, "Testi comuni"): K-CTR-136 nome di una persona o di una
  casa in un testo comune (nome intero ovunque, una parola del nome nei testi delle cose della persona), K-CTR-137 parola sulla
  salute, K-CTR-138 luogo pubblico non segnato sensibile con una parola sulla salute nel nome. I testi si ricavano dagli schemi
  (`testi_comuni`, src/api/classi.cpp; 25 file, tabella dei campi in docs/controlli.md confrontata da una prova); il controllo
  sta in src/api/testi_liberi.cpp e passa dal filtro di sempre. **Formato**: norme versione 4 e aziende versione 4 (parole
  sulla salute), manifesto versione 3 (falsi allarmi), marcatura `x-kzero-regole-pubbliche` sugli schemi di norme e
  regolamenti (tutte le versioni). **Demo** (e demo "solo numeri"): codici e nomi neutri al posto di quelli che dicevano la
  salute (elenco in DECISIONI.md), N-IT con le otto parole, una nota lasciata apposta (B-VAL-3, K-CTR-137) e un falso allarme
  (K-CTR-138 sul parcheggio dei pullman). `kzero controlla esempi/demo`: 31 avvisi, ora 32 (il K-CTR-137 voluto); con
  `--includi-dati-personali --includi-dati-particolari` lo stesso; nessun nome di persona trovato. **Attese cambiate**: i
  codici del demo nelle prove (test_api, test_controlli, test_dimostrazione, test_giornata, test_orari, test_pacchetto,
  test_regole, test_turni, test_unione, tests/CMakeLists.txt) e le 8 uscite attese di tests/attesi (rigenerate: solo i nomi
  nuovi e "32 avvisi"); il conteggio degli avvisi delle prove sul demo +1 (9 prove); il file "ANSI" (colonna 34, prima 37:
  il nome della corsa e' piu' corto); le versioni del demo lette (norme 4, manifesto 3); il catalogo (138 controlli);
  ProblemiPossibiliDeiTurni toglie la nota voluta per restare senza problemi certi; k012_controlla cerca "La persona
  P-GITA-SCUOLA" (il codice ora compare in un K-CTR-136). **Copie congelate** (file non toccati): k011-orari 107 -> 184
  avvisi e k012-servizi 108 -> 210 (nomi di prova come "Linea Lunga" e "Senza Km" che sono parole dei loro testi, e codici
  come P-SENZA-KM); k007 e k010 invariate. **Scala**: norme 4 con le parole del demo; il generatore chiamava "(disabili)" il
  secondo servizio delle corse promiscue (80 avvisi K-CTR-137 veri), ora "(2)": 0 avvisi nuovi (resta l'avviso del
  D.Lgs. 234). `kzero controlla` della scala 12,8 s (3 giri: 13,2, 12,8, 12,8), senza il controllo nuovo 12,3-12,6 s: il
  controllo costa circa mezzo secondo. La scala e' "solo numeri" (nessun nome): provata a parte con 1.320 nomi inventati
  (livello completo), nessun avviso e nessuna differenza misurabile. **Prove**: 1.019 su 1.019 (prima 1.006), 13 nuove in
  tests/test_testi_liberi.cpp (Matrimonio Rossi, nome intero in ogni ordine e attaccato, accenti, legati, cose del
  personale, i tre utenti della cassaforte, senza elenco nessun avviso, elenchi per azienda, regole pubbliche, luoghi forse
  sensibili e versione 1, falsi allarmi, tabella dei campi). Sabotaggi sul codice finale, tutti presi: messaggio con il nome
  della persona (3 prove), nome a chi ha i soli particolari (2), legato a chi ha i soli personali (1), una parola del nome in
  tutti i testi (9), confronto senza accenti (3), falso allarme con il testo cambiato (1), elenco delle parole nel codice (1,
  dopo aver rinforzato la prova con un testo che non e' di un'azienda: la prima versione non lo prendeva), luogo sensibile
  con l'avviso (5).
- 2026-11-12 - K-019 (programma e documenti, proposta "K-019: lettore dell'elenco utenti"). Domande prima del codice (D1-D4),
  risposte dell'arbitro (tutte A) e nove correzioni alle mie scelte: DECISIONI.md. Fatto: lettura blindata di un file esterno
  (`leggi_file_esterno`); lettore Excel (src/api/excel.cpp: archivio con miniz 3.1.2, XML con Expat 2.8.5, limiti sui byte
  veri, DOCTYPE rifiutato, formule solo come valore salvato, .xls riconosciuto); formato: `profili_elenchi.json` ed
  `elenco_utenti.json` (versione 1, classe e sezione personali, utenti legati ai luoghi sensibili); nucleo
  (src/nucleo/elenco.cpp: celle con le forme del profilo, righe, confronto, codici unici in tutto il pacchetto, controlli
  K-CTR-139 ... 147); comandi `kzero leggi-elenco` (anteprima o scrittura nella cassaforte) e `kzero sblocco`; K-CTR-148 ... 152
  sulle righe; K-ERR-041 ... 049; forme dei parametri `testo` e `anno_scolastico` (descrivi 6); uscite `elenco` 1 e `sblocco`
  1; la scrittura di richiudi in un posto solo (src/api/riscrittura.cpp); i nomi degli utenti nell'avviso sui nomi liberi
  (K-CTR-136). Prove: test_excel (14: file rotti e preparati, bomba, limiti), test_elenco (casi veri del mandato dai testi di
  tests/esempi/k019-elenco, due profili diversi, confronto, sblocchi, omonimi, parziale, righe illeggibili, i comandi con i tre
  utenti della cassaforte, scala, nessuna parola del profilo nel codice), Unione.ElencoUtentiNellaCassaforte, prove sul
  programma (elenco.*), tre bersagli di fuzzing nuovi (elenco-archivio, elenco-foglio, elenco-righe: 35 in tutto) con semi
  costruiti dai testi. Prova di scala, 5.000 utenti: file di 5 MB, lettura del foglio 81 ms, righe e confronto 92 ms (prima
  lettura, tutti nuovi) e 106 ms (seconda, tutti ritrovati) su un processore Xeon a 2,1 GHz (ElencoScala.CinquemilaUtenti
  scrive i tempi). Elenco dei componenti: miniz ed Expat; il campo "dependsOn" del programma ora elenca tutti i componenti del
  programma (prima solo CLI11, nlohmann/json e valijson). Il fuzzing dei bersagli nuovi ha trovato tre guasti: un trabocco nella
  lettura della classe (corretto, caso in tests/fuzz/casi/elenco-righe), un comportamento non definito nella lettura dalla
  memoria di miniz (aggirato con una funzione di lettura nostra, DECISIONI.md, prova Excel.ParteOltreLaFineDelFile) e una
  perdita di memoria quando l'archivio si rifiuta dopo averlo aperto (troppe parti, parte cifrata: l'archivio aperto ora si
  chiude da solo; con il sanitizer la prendono gia' le prove dei limiti). Dopo le correzioni: elenco-archivio 1.237.729 casi in
  180 s, elenco-foglio 848.437 in 120 s, elenco-righe 72.659 in 120 s, nessun guasto. Sabotaggi sul codice
  finale, tutti presi da una prova: 18 (elenco in tests/test_elenco.cpp e nel resoconto per l'arbitro).
- 2026-11-15 - K-020 (programma e documenti, proposta "K-020: modifiche a mano dell'elenco"). Punto 0, le prove mancanti trovate
  dall'arbitro (sabotaggi che nessuna prova vedeva), ognuna con il suo sabotaggio provato: TestiLiberi.NomiDegliUtentiDellElenco
  (il nome intero di un utente dell'elenco nel nome di un servizio e una parola del nome nel riferimento di un suo sblocco:
  K-CTR-136; sabotaggio: gli utenti dell'elenco tolti dai nomi in testi_liberi.cpp), ElencoComandi.LegatoPerLaSolaFermata (un
  utente con la sola fermata indicata nel centro diurno, riconosciuta dal nome, e la scuola normale: chi ha i soli dati personali
  non ne legge nome e casa; sabotaggio: la fermata tolta dal legame in riservatezza.cpp), TestiLiberi.ParolaDelPasseggeroNelSuoServizio
  (una parola del nome di un passeggero nel nome del suo servizio; sabotaggio: il servizio tolto dalle cose del passeggero).
  Pulizia: MINIZ_NO_ARCHIVE_WRITING_APIS non si scrive piu' in CMakeLists.txt (lo definisce miniz.h stesso da
  MINIZ_NO_DEFLATE_APIS: due volte dava un avviso); excel.cpp non si compila se miniz ha i file su disco, l'orologio, la
  compressione o la scrittura degli archivi (#error), e con KZERO_WERROR un avviso nella costruzione di miniz la ferma.
  Sabotaggi: la macro rimessa due volte (la costruzione di miniz si ferma), MINIZ_NO_DEFLATE_APIS tolta (excel.cpp non si
  compila).
  Punti 1-3, dopo le risposte dell'arbitro alle domande prima del codice (D1 B, D2 B, D3 A, D4 A, proposte P1-P4 con le sue
  correzioni: DECISIONI.md). Fatto: formato `elenco_utenti.json` versione 2 (la colonna di ogni orario; `a_mano` con aggiunto,
  tolto e i campi cambiati a mano con riferimento, data e valore di prima, con la classe del suo campo; la versione 1 si legge
  ancora) e un pacchetto di prova della versione 2 (tests/esempi/k020-elenco); nucleo (src/nucleo/elenco.cpp): le chiavi di
  prima per ritrovare un utente dopo una correzione a mano, i tre casi alla lettura campo per campo e gli orari colonna per
  colonna, aggiunti, tolti, rimessi (anche un fuori elenco, D3), cancellati, due righe che ritrovano lo stesso utente ferme (D4),
  i campi scritti a mano letti con il profilo (parse_manual) e le modifiche (manual_add, manual_change, manual_remove,
  manual_restore, manual_delete) con le date in ordine; controlli K-CTR-153 ... 155 (lo stato, anche in kzero controlla) e
  K-CTR-156 ... 159 (alla lettura), varianti nuove di K-CTR-140, 142 e 149; i comandi `aggiungi-in-elenco`, `cambia-in-elenco`,
  `togli-da-elenco`, `rimetti-in-elenco`, `cancella-da-elenco` (src/api/comando_elenco_a_mano.cpp) con i valori dei campi
  dall'ingresso standard e i loro limiti (src/api/campi_ingresso.cpp); quello che i comandi dell'elenco hanno in comune in un
  posto solo (src/api/elenco_scrittura.cpp); i valori di prima della scuola o della fermata in un luogo sensibile legano
  l'utente (`LegameSensibile`); K-ERR-050 e 051; uscite `modifica_elenco` 1 ed `elenco` 2; documenti (formato-dati, controlli,
  errori, cassaforte, sicurezza: i dati personali mai come argomenti). Prove: test_elenco_a_mano (15: campi, i tre casi, piu'
  modifiche e date, orari per colonna e della versione 1, nome corretto e D4, aggiunto, tolto, rimesso, cancellato, limiti
  dell'ingresso, i comandi con i tre utenti della cassaforte, le uscite del resoconto), Unione.ModificheAManoNellaCassaforte (le
  classi dei valori di prima e i legati), sei prove sul programma (uscite JSON controllate con lo schema), un bersaglio di
  fuzzing nuovo (`elenco-campi`: 36 in tutto). Il primo giro dei semi del fuzzing ha trovato che l'aggiunta a mano non saltava i
  codici dell'elenco che cambia se non era ancora nel pacchetto (corretto: DECISIONI.md).
- 2026-11-15 - K-021 (programma, proposta "K-021: schede dei servizi"). Punto 0, le prove mancanti trovate dall'arbitro nel K-020,
  ognuna con il suo sabotaggio provato: ElencoAManoComandi.NotaETestoDellaFermataRiservati (A: la nota dello stato e G: il testo di
  una fermata non riconosciuta non si vedono senza --includi-dati-personali, testo e JSON; D: togliere a mano con una data prima
  dell'aggiunta e' K-ERR-051, niente cambia; sabotaggi: la nota sempre mostrata, il testo della fermata senza il controllo, il
  controllo della data tolto da manual_remove), Unione.FermataDiPrimaInUnLuogoSensibile (C: la fermata di prima nel centro diurno
  lega l'utente come la scuola di prima; sabotaggio: la fermata tolta dal legame in riservatezza.cpp), ElencoAMano.LimitiDellIngresso
  (H: i controlli C1 U+0080 ... U+009F rifiutati, lo spazio indivisibile no; sabotaggio: il controllo C1 tolto da
  campi_ingresso.cpp) e la prova sistematica nuova UsciteElenco.NessunDatoPersonaleSenzaIParametri (tests/test_uscite_elenco.cpp:
  203 uscite di leggi-elenco, sblocco e dei cinque comandi a mano, in testo e JSON, con ogni valore personale riconoscibile, anche
  quelli di prima; senza il parametro nessuno, per gli utenti legati per la scuola o la fermata, di oggi o di prima, nessuno senza
  tutti e due i parametri; con i parametri si vedono). La prova sistematica da sola prende anche A, C, G e tre sabotaggi in piu':
  i nomi di leggi-elenco senza il parametro, i legati con i soli dati personali nei comandi a mano, la classe senza il parametro.
  Domande e proposte per l'arbitro prima del resto (K-021-domande-per-l-arbitro.md, consegnato come file).
  Punti 1-3, dopo le risposte dell'arbitro (D1 A, D2 con i fatti di una scheda vera e l'aggiunta del supervisore sull'accompagnatore
  dell'infanzia, D3 A, D4 B, D5 B, D6-D9 A, P1-P14, C1-C9, K1 sui km: DECISIONI.md). Fatto: formato (profili_schede.json e
  schede_servizi.json versione 1, servizi.json versione 4 con `individualizzato`); nucleo src/nucleo/schede.cpp (lettura dei tre fogli
  del modello con il profilo, 43 motivi di stop di una scheda, totali, accompagnatore dalla sua colonna, km scritti solo su alcune
  righe, case porta a porta con il solo codice, cadenze a giorni segnati o a date elencate, scelta della data, versioni che non
  cambiano i giorni prima della data scelta, togliere una scheda, controlli sul registro); API (src/api/schede_scrittura.cpp: come una
  versione diventa servizio, gruppo, corsa e calendario, il confronto K-CTR-170; src/api/comando_schede.cpp: `kzero leggi-schede` e
  `kzero togli-scheda`, uscite `schede` 1 e `togli_scheda` 1); il lettore Excel legge il sistema delle date del 1904; K-CTR-160 ...
  174, K-ERR-052 ... 055; il pezzo di una corsa di una scheda in un turno conta i km solo se i suoi capi ne hanno (turni.cpp,
  K-CTR-172). Prove: test_schede (16), test_schede_comandi (4), la prova sistematica allargata a leggi-schede e togli-scheda (222
  uscite), Unione con un pacchetto di prova delle schede (servizi 4, caselle del registro), 11 prove sul programma (uscite JSON con lo
  schema), bersaglio di fuzzing `schede-righe` e i due file nuovi tra i bersagli del pacchetto (39 in tutto). Trovato dalle prove: senza
  i dati particolari l'uscita diceva quale casella cambiava tra due versioni; ora dice solo che cambia un dato particolare. Trovato dal
  fuzzing: un testo non UTF-8 o troppo lungo nel Nr o nell'ID rompeva la scrittura dei documenti (DECISIONI.md); corretto.
  Sabotaggi sul codice finale, tutti presi: totali che non tornano accettati; la prima scuola data al gruppo di due scuole;
  accompagnatore contato come passeggero (salita e discesa); versione nuova che toglie la versione di prima (giorni passati cambiati);
  attivazione prima della presa in carico scelta dal programma; schede con ID diversi unite per il Nr; cadenza sconosciuta trattata
  come "Sempre"; casa scritta come luogo comune; tipo, pedana e individualizzato visibili senza il parametro (anche dalla prova
  sistematica); Tot Giorni diverso che ferma la scheda; cella dei km vuota letta come 0; infanzia senza accompagnatore senza avviso;
  avviso senza la regola nel regolamento (valore scritto nel programma); e di nuovo quelli del punto 0 (A, C, D, G, H).
- 2026-11-16 - (fuori dai mandati, solo documenti) Introdotta la regola del controllo del modello (REGOLE.md Parte 3, DECISIONI.md, richiamo in testa a CLAUDE.md).
- 2026-11-16 - K-022 (programma, proposta "K-022: correzioni delle schede"). Punto 1, difetto: una scheda con due giri passa due volte
  dallo stesso luogo con delle persone (l'infanzia: la scuola a meta' e alla fine); la lettura scriveva una voce per passaggio nella
  domanda del gruppo e K-CTR-042 (che somma le corse per luogo) dava due avvisi falsi per scheda. Ora nella domanda un luogo una volta
  sola, con salgono e scendono sommati (src/api/schede_scrittura.cpp; K-CTR-170 usa la stessa regola); avviso nuovo K-CTR-175 per lo
  stesso luogo due volte nella domanda di un gruppo scritto a mano (il demo non ne ha). Punto 2, prove nuove sui sabotaggi dell'arbitro
  che nessuna prova vedeva (S3, S5, S8, S9, S11 dal file .xlsx con date1904, S16, S17). Punto 3: i testi del K-021 con un numero al
  singolare con 1 (forma {numero:uno|altri} nei messaggi del catalogo: K-CTR-163, 164, 168, 171; "versione tolta" nelle uscite); per i
  km non noti di un pezzo di corsa da scheda solo la proposta (K-022-proposta-km-non-noti.md, consegnata come file), niente codice.
  Prove: test_schede (+9), test_schede_comandi (+1), test_controlli (+1). Sabotaggi sul codice finale, tutti presi: una voce per
  passaggio nella domanda; avviso K-CTR-175 tolto (due prove); orario che torna indietro accettato; `k.from + 1 < taken`; scelta chiesta
  anche lo stesso giorno; `>` al posto di `>=` nelle versioni tolte; soglia `a_bordo > 1`; segno 1904 ignorato dal lettore Excel e dal
  comando; capo finale del pezzo non guardato; giornate prima della presa in carico contate tutte; forma del numero ignorata.
- 2026-11-16 - K-022 (seguito, dopo le risposte dell'arbitro A-D). D: la proposta "Documenti: controllo del modello" aggiornata con main
  (conflitti di DECISIONI.md e DIARIO.md risolti tenendo tutte le righe), poi unita dal supervisore; il K-022 riallineato con main. B:
  K-CTR-031 (conteggi contro passeggeri) e K-CTR-042 (domanda contro corse) confrontano per luogo, con le voci della domanda dello stesso
  luogo sommate: un luogo scritto due volte non da' mai problemi falsi; K-CTR-175 resta come avviso di pulizia, senza "K-CTR-042 non e'
  affidabile". A: in `kzero giornata` (versione 6) i km di un pezzo di corsa da scheda con i capi senza km sono "non noti" (null),
  anche nei passaggi del pezzo; i totali del turno e della giornata sono la somma dei km noti, "almeno", con `pezzi_km_non_noti`;
  K-CTR-172 dice "un capo" o "i capi". Nessun altro comando somma i km dei pezzi (`kzero ore` e la dimostrazione usano la corsa
  intera). C: nessun codice, il rimedio per i pacchetti scritti con il K-021 in DECISIONI.md. Prove: test_controlli (+1), test_schede_comandi
  (+1). Sabotaggi, tutti presi: K-CTR-031 e K-CTR-042 sulle voci una per una (K-CTR-042 da due prove); 0 scritto come prima; km di
  tutta la corsa scritti su un passaggio del pezzo; K-CTR-172 sempre al plurale.
- 2026-11-17 - K-023 (programma, proposta "K-023: interruzioni e coincidenze delle schede"). Punto 0, le prove mancanti del K-022 (sabotaggi
  dell'arbitro che nessuna prova prendeva; il codice era gia' giusto): N1 e N2, K-CTR-031 con un luogo scritto due volte e le carrozzine o
  gli ausili piegati divisi tra le due voci, nessun errore (e una differenza vera resta, sulla prima voce); N5, `kzero giornata` con un
  turno che fa due pezzi della corsa da scheda con i km non noti, "2 pezzi" nel totale del turno e della giornata; N8, `kzero
  leggi-schede` con una versione nuova che toglie una sola versione, "Versione tolta (cominciava ...)" al singolare (e con due il
  plurale). Prove: test_controlli (+2), test_schede_comandi (+2). Sabotaggi, tutti presi e solo dalle prove nuove: carrozzine non sommate
  per luogo; ausili piegati non sommati; pezzi di un turno contati al massimo uno; "pezzi" solo da 3 in su; "versioni tolte" sempre al
  plurale; sempre al singolare. Per i punti 1 e 2 (interruzioni e coincidenze) prima le domande e le proposte per l'arbitro
  (K-023-domande-per-l-arbitro.md, consegnato come file), niente codice.
- 2026-11-18 - K-023 (seguito, dopo le risposte dell'arbitro: D1-D6 tutte A, P1-P10 accettate). Punto 1, interruzioni: profili_schede
  versione 2 con il quarto foglio facoltativo (Nr, Dal, Al), schede_servizi versione 2 (scritto sempre alla 2) con le interruzioni nella
  copia della scheda; le versioni 1 si leggono ancora. Le interruzioni sono sospensioni del calendario della versione, tagliate al suo
  periodo, e contano nel Tot Giorni come insieme di giorni (K-CTR-163 ha una variante per le schede con interruzioni), in "cosa cambia" e
  in K-CTR-170; quelle che non tornano fermano la scheda (K-CTR-160 varianti 43-46). Uscita `schede` versione 2 (le interruzioni lette;
  con i profili di oggi il testo non cambia). D6: una versione senza giorni, o una versione di prima che accorciata resterebbe senza
  giorni, ferma la scheda (variante 47; la prova S11 del K-022 ora si aspetta la scheda ferma). Punto 2, coincidenze: una scuola senza la
  sua riga e' ammessa solo con una scuola sola e la corsa che finisce (andata) o comincia (ritorno) in un punto di trasbordo autorizzato
  con qualcuno che prosegue (accompagnatore escluso): avviso K-CTR-176 (varianti per il ritorno e per il punto solo a voce), il gruppo
  tiene la sua scuola; la variante 32 dice al condizionale come si scrive una coincidenza. Regola per i controlli d'arrivo futuri e
  limite A -> B in DECISIONI.md. Dati di prova inventati in tests/esempi/k023-schede (due profili alla versione 2; tre schede per disabili:
  una con tre interruzioni, due in coincidenza al Ponte di Sorgenta); prove sul programma (lettura, JSON, controlla dopo la scrittura);
  fuzzing con il quarto foglio e i semi nuovi. Prove: test_schede (+8), test_schede_comandi (+1, una cambiata), test_controlli (catalogo).
  Sabotaggi sul codice finale, 28, tutti presi: i 7 del mandato (interruzioni ignorate; contate due volte nel Tot Giorni; Dal dopo Al;
  interruzione fuori dalla validita'; scuola senza riga senza trasbordo; con il trasbordo in mezzo; avviso della coincidenza che manca), i
  6 del punto 0 rifatti, i 3 dell'arbitro (data elencata dentro un'interruzione; interruzione a cavallo di due versioni non tagliata;
  versione senza giorni scritta) e 12 miei (sovrapposte; due scuole; nessuno che prosegue; accompagnatore contato; "a voce" non detto;
  scuola tolta dal gruppo; K-CTR-170 senza sospensioni; interruzioni non in ordine; testo di oggi cambiato; interruzioni fuori da "cosa
  cambia"; frase della variante 32 tolta; K-CTR-163 senza la sua variante).
- 2026-11-18 - K-023 (fuzzing). Dieci minuti sui tre bersagli delle schede: in `pacchetto-schede_servizi.json`, con il seme nuovo del
  registro, due schede con lo stesso codice davano K-CTR-009 senza "{prima}" e `kzero controlla` si fermava con un errore interno (difetto
  dal K-021; anche due profili con lo stesso codice). Corretto come gli altri codici doppi; prova nuova (Schede.CodiciDoppiNelRegistroENeiProfili)
  e il caso in tests/fuzz/casi/pacchetto-schede_servizi.json. Sabotaggio (la correzione tolta): presi tutti e due.
- 2026-11-22 - K-024 (programma, proposta "K-024: tipo di servizio per scheda"). Punto 0, le prove mancanti del K-023 (sabotaggi
  dell'arbitro che nessuna prova prendeva; il codice era gia' giusto): S7, con la variante 47 (scheda ferma) gli avvisi della lettura di
  quella scheda (K-CTR-163, K-CTR-165, K-CTR-176) sono tolti e quelli delle altre schede del file restano; S10, file con il segno "date
  dal 1904" e il foglio delle interruzioni: le interruzioni scritte come numeri di Excel si leggono nei giorni giusti. Prove:
  test_schede (+1), test_schede_comandi (+1). Sabotaggi, tutti presi e solo dalle prove nuove: avvisi della scheda ferma non tolti;
  tolti anche quelli delle altre schede; interruzioni lette nel sistema del 1900 (Dal; Al). Per i punti 1-3 (tipo per scheda, numero
  dei disabili, cosa resta nei dati comuni) prima le domande e le proposte per l'arbitro (K-024-domande-per-l-arbitro.md, consegnato
  come file), niente codice.
- 2026-11-22 - K-024 (seguito, dopo le risposte dell'arbitro: D1 A, D2 A, D3 A, D4 A, D5 A, D6 A, D7 come la tabella con la variante 2, D8 B,
  D9 A; P1-P9 accettate). Limite chiuso (dal K-021): il tipo dei servizi delle schede si leggeva dai dati comuni (registro + profilo).
  Profilo delle schede alla versione 3: le regole del tipo (codice, colonna tra verso e momento, scuole, calendario, cadenza; valori; tipo
  del servizio e del gruppo) e la colonna facoltativa dei disabili; il tipo del profilo e di ogni regola sono dati particolari (nella
  cassaforte). Una regola scatta se la cella, tutta (per le scuole una della cella), e' uno dei valori, confrontati come le parole del
  profilo; due regole con tipi diversi fermano la scheda (K-CTR-160 variante 48); la stessa parola in due regole della stessa colonna e'
  K-CTR-173 variante 6; codici delle regole doppi K-CTR-009. Il tipo fa parte della versione (versione nuova se cambia; per le versioni di
  prima del K-024 il tipo del loro servizio). Il numero dei disabili solo nella copia della scheda (particolare; vuoto = non scritto):
  scritto male o piu' delle persone a bordo fermano la scheda (varianti 49 e 50, particolari); K-CTR-177 (tipo disabili con 0, promiscua
  di fatto, tipo disabili con altri a bordo) nella lettura e in `kzero controlla`. Registro `schede_servizi` alla versione 3 (tipo scelto,
  origine, numero), uscita `schede` alla versione 3 (nei particolari tipo del gruppo, origine, regola, numero; con i profili di oggi il
  testo non cambia; senza il parametro nessun segno della regola). K-CTR-178: avviso in `kzero controlla` per ogni profilo alla versione 1 o
  2, con un testo che non dice il tipo. Dati di prova inventati in tests/esempi/k024-schede (un profilo solo per il committente, la regola
  RT-1 sul calendario SPECIALE-A, le quattro schede chieste); `prepara_k019` accetta piu' cartelle delle schede. Prove: test_schede (+7),
  test_schede_comandi (+4), test_controlli, test_api e test_unione (dati particolari nuovi), prove sul programma (+7, con lo schema
  dell'uscita JSON). Fuzzing: il bersaglio delle schede con tre profili alla versione 3 (anche regole su tutte e quattro le colonne, con
  tipi diversi) e i controlli nuovi su ogni scheda letta; semi del profilo e del registro alla versione 3. Documenti: formato-dati,
  controlli, sicurezza (rischio del calendario conosciuto da fuori; un profilo solo per committente), cassaforte, DECISIONI, CLAUDE.md
  (Trappole: interruzioni, coincidenza, tipo per scheda).
- 2026-11-23 - K-025 (programma, proposta "K-025: rilettura delle schede"). Punto 0, la prova mancante del K-024 (sabotaggio A8
  dell'arbitro che nessuna prova prendeva; il codice era gia' giusto): in `kzero controlla` K-CTR-177 guarda ogni versione della scheda,
  non solo l'ultima (Schede.DisabiliControllatiSuOgniVersione: prima versione con 1 disabile in un servizio scolastico, seconda con 0;
  l'avviso sta sulla prima). Sabotaggio "solo l'ultima versione": preso, solo dalla prova nuova. Per i punti 1 e 2 (la scheda uguale prima
  della data, gli avvisi che descrivono il pacchetto anche in `kzero controlla`) prima le domande e le proposte per l'arbitro
  (K-025-domande-per-l-arbitro.md, consegnato come file), niente codice.
- 2026-11-23 - K-025 (seguito, dopo le risposte dell'arbitro: ordine nuovo approvato; D1 A, D1-bis A, D2 B, D3 A, D4, D5 B con D5-bis, D6,
  D7 solo `scelta_scheda_non_usata`, D8 A, D9 A). Lettura: una scheda con l'ID nel registro e il contenuto uguale all'ultima versione e'
  "uguale" subito dopo gli errori della riga e l'altro contratto, prima della scelta della data: niente K-CTR-162, niente varianti 38, 39 e
  47, nessun avviso della lettura (163, 164, 165, 166, 176, 177), niente scritto; K-CTR-165 solo sulle schede che diventano nuove o versioni
  nuove; K-CTR-179 (uguale a una versione di prima, non all'ultima); K-ERR-056 (Nr di `--validita-scheda` che non e' nel file, prima della
  password); uscita `schede` 4 (`scelta_scheda_non_usata`) e riga nuova del riepilogo; K-CTR-169 e 171 solo per le schede scritte.
  Controlla: K-CTR-163, 164 e 176 su ogni versione di ogni scheda, come K-CTR-177, con varianti proprie e la versione nel messaggio; un
  avviso per scheda quando piu' versioni danno lo stesso risultato (anche 177); K-CTR-176 varianti 8 e 9 (punto non piu' autorizzato).
  Documento: `schede[].profilo` e' quello della prima lettura (D9). Dati di prova inventati in tests/esempi/k025-schede (quattro schede: una
  che finisce il 20/11, una in coincidenza, una con Tot Giorni sbagliato, una normale). Prove: test_schede (+8), test_schede_comandi (+3,
  tre cambiate), test_controlli, prove sul programma (+4, due cambiate). Fuzzing: nel bersaglio delle schede ogni scheda scritta, riletta
  subito e un mese dopo senza scelta, deve risultare uguale, senza avvisi e senza niente da scrivere. Documenti: formato-dati (rileggere il
  file intero, validita', profilo), controlli, errori, schema `schede` 4, DECISIONI, CLAUDE.md (Trappole). Sabotaggi sul codice finale, 23,
  tutti presi: quelli del mandato (scelta della data prima del confronto; scheda uguale gia' finita fermata; avvisi della lettura ripetuti
  sulle uguali; K-CTR-165 su una uguale; scheda cambiata letta come uguale, per il numero dei disabili, il tipo, un orario; K-CTR-163, 164 e
  176 che mancano in controlla su una versione vecchia; la variante 47 che toglie gli avvisi delle altre schede), A8 del punto 0, i sei
  dell'arbitro (K-ERR-056 che non scatta; K-CTR-179 che manca; K-CTR-169/171 ripetuti sulle uguali; due versioni con lo stesso risultato
  che danno due avvisi; risultati diversi fusi in uno; la variante D8 che manca) e cinque miei (periodo della versione per il 163; 163 e 164
  senza il calendario di base; scelta non usata non segnata; riga del riepilogo che manca; K-CTR-165 tolto anche dalle versioni nuove).
  Fuzzing: i 39 bersagli per 20 secondi e, per 20 minuti, `schede-righe` (con la rilettura) e `pacchetto-schede_servizi.json`: nessun
  guasto.
- 2026-11-24 - K-026 (programma, proposta "K-026: mezzo della scheda"). Punto 0, le prove mancanti del K-025 (sabotaggi dell'arbitro che
  nessuna prova prendeva; il codice era gia' giusto): S4, in `kzero controlla` K-CTR-163 di una scheda con le interruzioni e il Tot Giorni
  sbagliato usa la variante 3 (Schede.TotGiorniConLeInterruzioniInControlla: tre interruzioni, 165 giorni contro 175; senza interruzioni la
  variante 2); S6, K-CTR-179 dice la versione di prima piu' recente con lo stesso contenuto (Schede.UgualeAllaVersioneDiPrimaPiuRecente:
  cinque versioni, la 5 uguale alla 1 e alla 3, l'avviso dice la 3). Prove: test_schede (+2). Sabotaggi, tutti e due presi e solo dalle
  prove nuove: in controlla sempre la variante 2; la versione di prima piu' vecchia. Per i punti 1 e 2 (il mezzo della scheda, K-CTR-171 con
  i posti del mezzo) prima le domande e le proposte per l'arbitro (K-026-domande-per-l-arbitro.md, consegnato come file), niente codice.
- 2026-11-24 - K-026 (seguito, dopo le risposte dell'arbitro: D1 A con due condizioni, D2-D9 come proposto, D9 tutte le varianti 0-9, P1-P10
  accettate, di P10 niente in questo mandato). Il mezzo della scheda: profilo delle schede alla versione 4 con la colonna facoltativa
  "Mezzo" (solo la targa); la targa si confronta tenendo solo lettere e cifre e si riconosce solo tra i mezzi dell'azienda del contratto e
  quelli in prestito a lei nei giorni di servizio della versione (un prestito per una parte dei giorni: riconosciuto con l'avviso), mai gli
  ipotetici, mai una targa su piu' mezzi; il mezzo non ferma mai una scheda e non e' il mezzo del turno (corse e turni non cambiano).
  Registro `schede_servizi` alla versione 4 (nella copia: testo scritto, codice del mezzo, aggiunte); versione nuova solo se il testo
  cambia tra due celle scritte. D1 (errore del mandato): una scheda uguale prende il mezzo che manca alla copia dell'ultima versione (il
  testo, e il codice se ora si riconosce), con la data e il riferimento della lettura; mai un testo diverso, solo l'ultima versione, e lo
  stesso file riletto non aggiunge piu' niente. K-CTR-180 nuovo (varianti 0-4 nella lettura, 5-9 in `kzero controlla` su ogni versione);
  K-CTR-171 con i posti del mezzo della scheda (varianti 4-7). Uscita `schede` alla versione 5 (il mezzo per scheda, "mezzo" tra le cose
  che cambiano, `mezzi_aggiunti`); con i profili di oggi il testo non cambia. Nessun K-ERR nuovo. Dati di prova inventati in
  tests/esempi/k026-schede (due profili alla versione 4, con e senza la colonna; tre schede: "AA 101-AA", una targa che non c'e', la cella
  vuota; solo targhe inventate). Prove: test_schede (+9, una cambiata per la versione del registro), test_schede_comandi (+2, tre cambiate per le versioni), test_controlli
  (catalogo), prove sul programma (+6, due con lo schema dell'uscita 5). Fuzzing: nel bersaglio delle schede un profilo con la colonna
  del mezzo, un prestito per una parte dell'anno e una targa su due mezzi; un mezzo riconosciuto e' sempre il solo con quella targa e
  dell'azienda o in prestito a lei; lo stesso file riletto con lo stesso pacchetto non aggiunge mai il mezzo; semi delle schede del K-026 e
  del registro alla versione 4. Documenti: formato-dati, controlli (anche la tabella dei testi liberi: il mezzo scritto entra nell'avviso
  sui nomi liberi), sicurezza, schemi `profili_schede` 4, `schede_servizi` 4 e `schede` 5, DECISIONI, CLAUDE.md (Trappole). Sabotaggi sul
  codice finale, 20, tutti presi: gli 8 del mandato (targa con gli spazi non riconosciuta; targa di un'altra azienda senza prestito
  riconosciuta; mezzo in prestito valido non riconosciuto; due mezzi con la stessa targa, uno scelto; mezzo cambiato che non fa una versione
  nuova; colonna aggiunta che rifa' tutte le schede; K-CTR-171 che ignora i posti del mezzo; K-CTR-180 che manca in controlla su una
  versione vecchia), S4 e S6 del punto 0 rifatti, i 4 dell'arbitro per D1 (completamento che sovrascrive un testo diverso; senza data e
  riferimento; di una versione che non e' l'ultima; lo stesso file riletto che scrive ancora) e 6 miei (mezzo ipotetico riconosciuto;
  prestito contato su tutti i giorni del periodo; cella senza lettere ne' cifre letta come scritta; l'aiuto della cella con la descrizione
  che manca; la riga del mezzo che manca nell'uscita; K-CTR-171 non mostrato per le schede completate). Verifiche: compilazione senza avvisi
  (gcc, clang con i sanitizer, clang del fuzzing); tutte le prove 1228 su 1228; con i sanitizer 1226 su 1226 (le due in meno sono solo della
  costruzione normale); il primo commit del codice da solo compila e passa 1208 prove su 1208; fuzzing: i 39 bersagli per 20 secondi e, per
  20 minuti, `schede-righe`, `pacchetto-schede_servizi.json` e `pacchetto-profili_schede.json`: nessun guasto.
- 2026-11-24 - K-027 (programma, proposta "K-027: alunni ai punti di raccolta"). Punto 0, la prova mancante del K-026 (sabotaggio
  dell'arbitro che nessuna prova prendeva; il codice era gia' giusto): in `card_vehicle_loan` un giorno di servizio conta come coperto solo da
  un prestito all'azienda del contratto (Schede.PrestitoAUnaTerzaAziendaNonCopreIGiorni: una terza azienda, GAMMA, nel manifesto; BETA-01 in
  prestito tutto l'anno a GAMMA e ad ALFA solo fino al 31/01/2027: variante 3 nella lettura e 9 in `kzero controlla`; ad ALFA solo in estate:
  variante 1, e 8 in controlla dopo una lettura con un prestito valido). Sabotaggio "giorno coperto da un prestito a qualsiasi azienda":
  preso, solo dalla prova nuova. Per i punti 1-6 (punti di raccolta degli utenti, proposta e conferma, sblocchi per giorni, confronto con le
  schede, testo al singolare, documenti) prima le domande e le proposte per l'arbitro (K-027-domande-per-l-arbitro.md, consegnato come
  file), niente codice.
- 2026-11-24 - K-027 (seguito, dopo le risposte dell'arbitro: D1-D6 A, D7 A con "doppio sulla stessa scheda", D8 B con "ritirato", D9 come
  proposto, D10-D12 A, P1-P14 accettate, lo sblocco senza anteprima). Punti degli utenti dell'elenco: `elenco_utenti.json` alla versione 3
  (per ogni tratta della nostra azienda la storia dei punti; i periodi "non viaggia"; gli sblocchi per giorni, per periodo e a voce); il
  punto e' il passaggio (scheda, luogo, volta e versione confermata), mai il solo luogo; una voce nuova chiude quella di prima e non cambia
  mai i giorni prima; una lettura dell'elenco porta avanti punti e periodi. Comandi nuovi: `proponi-punti` (legge soltanto: fermata
  indicata, poi lo stradario; con piu' candidati non sceglie), `conferma-punti` (solo le righe ricevute, ognuna ancora candidata),
  `assegna-punto` (a mano, la doppia tratta con il consenso), `non-viaggia`, `confronta-schede`; `sblocco` con `--giorni`, `--dal`, `--al`,
  `--fino-al`, `--a-voce`. File nuovo `stradari.json` (comune). Confronto con St. Car. e St. Scar. in `kzero controlla` e
  `confronta-schede`, per versione, giorno della settimana e periodo, per scuola di scarico, senza l'accompagnatore, solo nei giorni di
  scuola (i calendari di base delle schede della scuola); la doppia tratta conta su tutti e due i passaggi e alla scuola una volta per
  passaggio; la scheda e l'elenco non si correggono mai. Legame con la salute (`LegameSensibile`): anche un punto in un luogo sensibile, in
  una casa legata o su una scheda per disabili o individualizzata, per persona. Codici: K-ERR-057, 058; K-CTR-181 ... 190, K-CTR-140
  varianti 5-10; schemi `elenco_utenti` 3, `stradari` 1, `sblocco` 2, `punti` 1, `proposte_punti` 1, `confronto_schede` 1. Dati di prova
  inventati in tests/esempi/k027-punti (quattro schede: andata dell'infanzia a due giri con Lagobello due volte, ritorno solo il
  mercoledi', andata e ritorno della primaria; otto alunni; lo stradario). Prove: test_punti (13), prove sul programma (+24: 17 comandi, 6
  schemi delle uscite e la preparazione del pacchetto chiuso), test_unione (il pacchetto del K-027 e l'elenco del K-020 alla versione 3 nella prova di copertura dei
  campi riservati), test_api e test_controlli (catalogo). Fuzzing: bersaglio nuovo `punti-campi` (le righe dei quattro comandi, poi la voce
  scritta in una storia di prova: mai un giorno prima cambiato) e i file `elenco_utenti.json` (seme alla versione 3 in tests/fuzz/semi) e
  `stradari.json` tra i bersagli del pacchetto (42 in tutto). Trovato dalle uscite da mostrare: alla scuola la doppia tratta contava una
  volta sola (l'elenco degli utenti contati toglieva i doppi), contro la regola D7 scritta nella prova; corretto (alla fermata una volta,
  alla scuola una volta per passaggio contato; nell'uscita il nome una volta sola), con la prova rafforzata e un sabotaggio in piu'. Trovato
  da clang (fuzzing e sanitizer, con gli avvisi come errori): un campo non usato nel nucleo e una costante non usata in una prova; dai
  sanitizer: due prove dei punti usavano risultati di oggetti temporanei gia' distrutti (con gcc passavano per caso), corrette. Documenti: formato-dati, controlli, errori, cassaforte, sicurezza, DECISIONI, CLAUDE.md (comandi,
  bersagli, Trappole). Sabotaggi sul codice finale, 16, tutti presi: i 9 del mandato (assegnazione al luogo invece che al passaggio; voce
  nuova che cambia i giorni prima; proposta scritta senza conferma; sospeso sbloccato solo il mercoledi' contato anche il lunedi'; chi non
  viaggia contato; attivo senza punto non segnalato; scuola di scarico ignorata; nome di un legato a un luogo sensibile fuori dai
  particolari; il punto 0), quello dell'arbitro per D7 (un doppio contato una volta sola) e 6 miei (la lettura dell'elenco che perde i
  punti; K-CTR-151 sempre al plurale; i giorni di festa contati come giorni in cui viaggia; doppia tratta senza consenso accettata; riga di
  conferma che non e' piu' un candidato accettata; il doppio contato una volta sola alla scuola). Verifiche: compilazione senza avvisi
  (gcc, clang con i sanitizer, clang del fuzzing); tutte le prove 1266 su 1266; con i sanitizer 1262 su 1264 al primo giro (le due cadute
  erano gli errori delle prove detti sopra, corretti; poi test_punti intero con i sanitizer: 13 su 13); il primo commit del codice da solo
  compila e passa 1229 prove su 1229; fuzzing: i 42 bersagli per 20 secondi e, per 10 minuti, `punti-campi` (3,6 milioni di casi),
  `pacchetto-elenco_utenti.json` e `pacchetto-stradari.json`: nessun guasto. Il demo non cambia (`kzero controlla esempi/demo`: 0 errori,
  32 avvisi, come prima).
- 2026-11-25 - K-027 (correzione dell'arbitro a D8, prima della chiusura). Per chi usa K-Zero "ritirato" vuol dire che l'utente non c'e'
  piu' e non tornera' (es. trasferito): non e' un periodo, e' il togliere dall'elenco, che c'e' gia' (`kzero togli-da-elenco`, K-020). Il
  periodo di questo mandato si chiama ora **"non frequenta"** (iscritto, al momento non usa il mezzo): comando `non-frequenta` (era
  `non-viaggia`), campo `non_frequenta` dell'elenco alla versione 3 (era `non_viaggia`), azioni `non_frequenta`, `non_frequenta_chiuso` e
  `non_frequenta_tolto` nell'uscita `punti`, `non_frequentano` nell'uscita `confronto_schede`, K-ERR-058 "Periodo \"non frequenta\" non
  ammesso", testi, avvisi e documenti con queste parole, nel nucleo `NotAttending` (era `NotTraveling`). Motivi: `famiglia`, `altro_mezzo`,
  `assente`, `altro` (piu' la nota facoltativa); "ritirato" e' rifiutato (K-ERR-050) con il rimando a `kzero togli-da-elenco` (prova nuova
  `punti_non_frequenta_ritirato`). Nessuna versione nuova degli schemi: l'elenco alla versione 3 e le uscite nuove non sono mai state unite
  a main. Nel pacchetto di prova NERI non frequenta per "famiglia"; il seme del fuzzing dell'elenco e' rifatto. Restano com'erano le frasi
  che parlano d'altro ("sospeso (posto libero: non viaggia)" del K-019, il mezzo che quel giorno non viaggia).
  Verifiche: compilazione senza avvisi (gcc, clang con i sanitizer, clang del fuzzing); tutte le prove 1267 su 1267; con i sanitizer le 61
  prove dei punti, dell'elenco e del fuzzing (il giro completo lo fa il controllo GitHub); fuzzing dei 42 bersagli per 20 secondi: nessun
  guasto; i 16 sabotaggi rifatti sul codice rinominato: tutti presi.
- 2026-11-25 - K-028 (programma, proposta "K-028: posti liberi per giro"). Punto 0, le prove mancanti del K-027 (sabotaggi dell'arbitro che
  nessuna prova prendeva; il codice era gia' giusto), in test_punti: X1 `SbloccoConIlPeriodoContaSoloNelPeriodo` (sblocco dal 16/11 al
  27/11: il sospeso conta solo nel periodo; lo stesso sblocco chiuso il 20/11 non conta piu' dal 23/11) e, sul programma,
  `punti_sblocco_fino_al` (`kzero sblocco --fino-al 2026-11-30`, poi `kzero confronta-schede`: il mercoledi' 25/11 sale, il 02/12 no); X2
  `NonFrequentaConLaFine` (dopo la fine conta di nuovo e, sulla tratta senza punto, torna K-CTR-183); X3 `NonFrequentaUnaTrattaSola`
  (l'altra tratta conta); X5 `UtenteLegatoDalTipoDellaScheda` (il tipo "disabili" solo nella copia della scheda, da una regola del profilo,
  con il servizio scolastico: l'utente e' legato); X6 `UtenteSoloAlcuniGiorni` (orari solo il lunedi' e il mercoledi' su una scheda che gira
  tutti i giorni: contato solo in quei giorni, nessun "senza punto" negli altri); X8 `PassaggioVuotoSulRitorno` (K-CTR-182 sul ritorno guarda
  le discese); X10 `VoceSostituitaNonTornaMai` (una voce dal 20/11 scritta dopo quella dal 01/12: la sostituita non torna mai). Sabotaggi,
  tutti presi, ognuno solo dalla sua prova nuova: X1 (`ListUserUnlock::covers` senza le date, preso anche da `punti_sblocco_fino_al`), X2
  (`NotAttending::covers` senza la fine), X3 (le tratte del periodo ignorate), X5 (`k.chosen` ignorato in `LegameSensibile`), X6 (tolto "non
  viaggia quel giorno -> non contato"), X8 in due forme (i numeri delle salite al posto delle discese; gli utenti che salgono al posto di quelli
  che scendono), X10 (`point_entry_on` senza "sostituita"). Per i punti 1-5 (il giro, a bordo e posti liberi, avvisi e scelte, resoconto,
  documenti) prima le domande e le proposte per l'arbitro (K-028-domande-per-l-arbitro.md, consegnato come file), niente codice.
- 2026-11-30 - K-028 (programma, proposta "K-028: posti liberi per giro"). Punti 1-5, dopo le risposte dell'arbitro (D1-D13 tutte A; P1-P3
  e P5-P13 come proposte; P4 con la correzione sulla coincidenza; DECISIONI.md). **Il giro** (`card_giri`, src/nucleo/posti.cpp): finisce
  allo scarico a scuola, mai "a bordo 0"; chi resta a bordo passa al giro dopo. **A bordo**: secondo la scheda (i suoi numeri) e secondo i
  punti (il confronto del K-027 registra ora da quale riga a quale riga e' a bordo ogni utente contato, `ComparedRide`), con l'accompagnatore
  della sua colonna e chi viene da altre schede (stesso mezzo riconosciuto e tratti sovrapposti; la coincidenza A -> B: alla riga del
  trasbordo le discese di A contro le salite di B, la differenza a bordo di B dal trasbordo alla fine, avviso K-CTR-200; il ritorno allo
  stesso modo, mia aggiunta). **Posti** dal mezzo della scheda con `fits()` (campo nuovo `Load::standing_ok`, falso di base: le chiamate di
  prima non cambiano); in piedi solo se il regolamento lo ammette (grado, durata, km della scheda, dalla versione 4 di `regolamenti.json`
  l'uso del mezzo). **Limite dell'azienda** nel file nuovo e facoltativo `giri.json` (mezzo, servizio del committente, giro; vince il piu'
  preciso; mai sopra i posti). **Stati e avvisi** K-CTR-191 ... 200 (197 errore, 199 particolare); le scelte con `kzero scelta-giro` (secondo
  giro, mezzo piu' grande, per ora salgono tutti; rifiutata oltre i posti, K-ERR-060) e i limiti con `kzero limite-posti` (K-ERR-059); il
  resoconto `kzero posti-liberi` (uscita `posti_liberi` 1; le scelte e i limiti `decisione_giro` 1). Una forma nuova nei messaggi del
  catalogo (`{numero:=a|b|c}`). Pacchetto di prova con dati inventati tests/esempi/k028-posti (nove schede, sedici utenti, un mezzo da 17
  posti), 28 prove in tests/test_posti.cpp, 14 prove sul programma (`posti_*`, preparate da tests/programma/prepara_k028.cmake; 4 uscite
  JSON controllate anche con gli schemi), il bersaglio del fuzzing `giri-campi` e il file `giri.json` (44 bersagli). Il demo non cambia (`kzero controlla esempi/demo`: 0 errori, 32 avvisi);
  nei pacchetti di prova del K-024 compare K-CTR-199 tra i controlli non verificati senza i dati particolari.
  Verifiche: ogni commit da solo, in una copia separata del deposito, con gcc e gli avvisi come errori: nessun avviso; il programma 1275
  prove su 1275, con le prove 1322 su 1322 (comprese le 220 degli schemi), con i documenti il deposito (16 su 16) e i documenti contro il
  programma. Sanitizer (clang, avvisi come errori): costruzione senza avvisi; le 1320 prove in due giri (il primo fermato dal limite di
  tempo della sessione dopo 556 prove passate, il secondo sulle altre): una sola fallita, una prova del punto 0:
  `Punti.SbloccoConIlPeriodoContaSoloNelPeriodo` teneva il puntatore a un problema dentro un elenco temporaneo, gia' liberato quando lo
  leggeva (con gcc passava per caso). Corretta in un commit a parte (l'elenco in una variabile) e rifatta con i sanitizer: le 20 prove dei
  punti passano. Le altre prove con la stessa forma usano il valore nella stessa espressione e sono giuste.
  Fuzzing: i 44 bersagli per 20 secondi, poi giri-campi, giri.json, schede_servizi.json e regolamenti.json per 5 minuti: nessun guasto.
  Sabotaggi sul codice finale: 28 (gli 8 del punto 0, X8 in due forme; i 15 del mandato e quello dell'arbitro, "disabile in coincidenza non
  contato sulla scheda dell'asilo"; 4 miei: due scuole di fila, il tratto dopo la scuola nel giro prima, km non noti presi come 0, limite per
  ID invece che per servizio), tutti presi; uno ("salgono tutti" senza scelta) all'inizio faceva cadere il programma invece di far fallire una
  prova: lo stato "deciso" senza la scelta ora non legge la scelta che non c'e'.
- 2026-11-30 - K-029 (programma, proposta "K-029: schede della ditta"). Punto 0, le prove mancanti del K-028 (sabotaggi dell'arbitro che
  nessuna prova prendeva; il codice era gia' giusto), in test_posti: Y2 `SceltaConLaFineValeSoloNelPeriodo` ("per ora salgono tutti" sul 2o
  giro della 4000911/1 fino al 24/11: lunedi' e martedi' "deciso", da mercoledi' di nuovo "da decidere" e l'avviso K-CTR-194 v0 torna); Y5
  `PostiInPiediNonOltreLaDurata` (la media 4000917/1 con l'arrivo alle 07:58: 14 minuti in piedi, oltre i 10 di R-TN: non ammessi, grave;
  alle 07:54, 10 minuti, ammessi); Y7 `CoincidenzaSenzaSchedaDelloStessoVerso` (nessuna scheda di andata passa dal punto di trasbordo dopo
  la 4000919/1; una di ritorno si': K-CTR-200 v2, mai la scheda dell'altro verso presa come scheda dopo); Y9
  `SchedaDiUnAltraAziendaNonRendeIncompleto` (la 4000916/1 sovrapposta, senza mezzo riconosciuto, letta con il contratto di un'altra
  azienda: nessun K-CTR-193). Negli strumenti delle prove: il contratto della lettura di prova delle schede come parametro (prima fisso
  CT-SCU) e `base_k028()`. Sabotaggi, tutti presi, ognuno solo dalla sua prova nuova (le altre 31 prove dei posti passavano anche sabotate):
  Y2 `giro_choice_for` senza le date della scelta, Y5 tolto il controllo della durata in `in_piedi`, Y7 il verso ignorato nella ricerca
  della scheda B, Y9 tolta la condizione "stessa azienda". Verifiche: compilazione senza avvisi (gcc, avvisi come errori); tutte le prove
  1326 su 1326 (comprese le 220 degli schemi e il deposito); con i sanitizer (clang, avvisi come errori) le prove dei posti e dei punti:
  la prima volta una prova nuova (Y5, il caso delle 07:54) teneva un riferimento dentro un resoconto temporaneo gia' liberato (con gcc
  passava per caso, lo stesso errore del punto 0 del K-028): corretta prima del commit (il resoconto in una variabile), poi 32 prove dei
  posti su 32 e 20 dei punti su 20, e il sabotaggio Y5 rifatto: preso. Per i punti 1-5 (schede della ditta, stati, legame, riepilogo,
  documenti) prima le domande e le proposte per l'arbitro (K-029-domande-per-l-arbitro.md, consegnato come file), niente codice.
- 2026-12-01 - K-029 (programma, proposta "K-029: schede della ditta"). Punti 1-5, dopo le risposte dell'arbitro (P1-P20 con due correzioni:
  "mezzo: nessuno" ammesso e posti "non calcolabili"; respinta e ritirata finali per la versione, non per la scheda; D1-D13 come in
  DECISIONI.md). **Schede della ditta** in un file nuovo e facoltativo, `schede_ditta.json` (schema 1): codice SD-000001 dato dal programma e
  mai riusato, che fa da ID nei punti e nei giri; copia indipendente di una scheda del committente o della ditta, o scheda da zero; i valori
  sull'ingresso standard (`campo: valore`, a pezzi con luogo e volta); lo stesso controllo del contenuto della lettura del committente
  (`card_content_fault`, una funzione sola). **Stati** scritti solo da `kzero stato-scheda-ditta` (tabella dei passaggi; K-ERR-062); una mandata
  non si cambia (K-ERR-061 con i due passi); dopo respinta o ritirata una versione nuova della stessa scheda. **I conti delle schede**
  (`CardCounting`, src/nucleo/schede_ditta.hpp): una regola sola per punti, posti, controlli, elementi e riepilogo; conta solo una versione
  accettata (lo stato si guarda anche nella regola, non solo nella lettura), dal suo "vale dal". **Legame** sempre a mano (`kzero
  lega-scheda-ditta`, K-ERR-063); la scheda del committente sostituita prende nel calendario una sospensione dei conti, mai cambiata nel
  registro; **da decidere** (K-CTR-201) per una versione nuova del committente letta dopo, la scelta con `kzero quale-vale`; suggerimento del
  legame solo la variante 0 (K-CTR-203); K-CTR-202 (file cambiato a mano), K-CTR-204 (legame che non toglie niente), K-CTR-160 v51, K-CTR-184
  v4 e v5. **Punti e posti** sulle schede della ditta con le stesse regole; il limite per servizio attraverso il legame, detto sempre
  nell'uscita. **Riepilogo** `kzero riepilogo-scheda` (testo da copiare, con `--confronta` fermata per fermata; con
  `--includi-dati-personali` i nomi, e per una versione non accettata e legata "ora su <scheda>: non spostato"; giri e posti "come se fosse
  accettata" solo li'). Elenco `kzero schede-ditta`. Uscite nuove `scheda_ditta` 1, `elenco_schede_ditta` 1, `riepilogo_scheda` 1; `posti_liberi`
  2 e `confronto_schede` 2 con l'origine. Trovati scrivendo le prove sul programma e corretti: un puntatore dentro l'elenco delle versioni letto
  dopo averlo allungato ("copia della versione" con un numero a caso; anche i sanitizer l'avrebbero preso); K-CTR-015 ("calendario senza
  giorni", un errore che ferma la giornata) dava errore per una versione del committente tutta sostituita: ora guarda il calendario della
  scheda senza le sospensioni dei conti. Pacchetto di prova con dati inventati tests/esempi/k029-ditta (un comune inventato con il suo
  contratto, sul pacchetto del K-028), 20 prove in tests/test_schede_ditta.cpp, 24 prove sul programma (`ditta_*`, 8 uscite JSON controllate
  anche con gli schemi), il bersaglio del fuzzing `ditta-campi` e il file `schede_ditta.json` (46 bersagli). Il demo non cambia.
  Sabotaggi sul codice finale: 27, tutti presi, ognuno ricompilato e provato da solo (i 4 del punto 0 rifatti; i 16 del mandato; quello in
  piu' dell'arbitro, utenti spostati davvero all'accettazione; 6 miei: la regola dei conti senza lo stato, una mandata cambiata, il limite
  senza "attraverso il legame", "ora su ...: non spostato" non scritto, una versione tutta sostituita presa come calendario senza giorni, la
  proposta dei punti che guarda il registro senza i conti).
  Verifiche: ogni commit da solo, con gcc e gli avvisi come errori: nessun avviso; il programma (4987c44), in una copia separata del
  deposito, 1326 prove su 1326; con le prove (eb5a673) 1379 su 1379 (comprese le 228 degli schemi e le 16 del deposito). Con clang, i
  sanitizer e gli avvisi come errori la costruzione si fermava su un campo non usato che gcc non segnala (il primo giro del controllo GitHub
  e' caduto li'): tolto in un commit a parte (9e1b81d); poi costruzione senza avvisi e, con i sanitizer, le 375 prove delle parti toccate
  (schede della ditta, schede, punti, posti, controlli, API e tutte le prove sul programma di queste parti): 375 su 375. Fuzzing: lo script
  aveva il bersaglio ditta-campi ma non il file schede_ditta.json (45 bersagli invece di 46): aggiunto in un commit a parte (b9b9ddc); i 46
  bersagli per 20 secondi, poi 5 minuti su schede_ditta.json, ditta-campi, schede_servizi.json ed elenco_utenti.json: nessun guasto. La
  dimostrazione del mandato rifatta con il programma finale (nel resoconto per l'arbitro): `kzero controlla` 0 errori; il demo come prima
  (0 errori, 32 avvisi). Nel controllo GitHub due giri sono caduti prima di cominciare, per un errore del server nello scaricare le
  librerie (libsodium, poi CLI11): non dipende dal codice.
- 2026-12-02 - K-030 (programma, proposta "K-030: prove mancanti del K-029"). Sette prove sulle schede della ditta (Z2, Z4-Z9 dell'arbitro),
  sul nucleo (tests/test_schede_ditta.cpp, 27 prove) e sul programma (11 nuove `ditta_*`, con la copia di prova `due_ditta`), ognuna con il suo
  sabotaggio. La Z2 ha trovato un guasto: con due avvisi K-CTR-201 diversi negli stessi giorni `kzero controlla` ne dava uno per giorno (398);
  corretto su indicazione dell'arbitro (DECISIONI.md, K-030). Z8: "scuole:" vuoto e' gia' K-ERR-050 e da zero senza scuole K-ERR-061, quindi il
  controllo NoSchools si prova sul nucleo. Tolta `company_open_version`, mai usata. Verifiche: gcc con gli avvisi come errori, 1396 prove su
  1396; 8 sabotaggi, ognuno con tutte le prove, tutti presi solo dalle prove nuove; clang con i sanitizer e gli avvisi come errori: nessun
  avviso, 174 prove su 174 delle parti toccate (schede della ditta, posti, punti, sul nucleo e sul programma).
- 2026-12-03 - K-031 (programma, proposta "K-031: schede persona"). Prima le domande e le proposte per l'arbitro (K-031-domande-per-l-arbitro.md,
  consegnato come file), poi il codice dopo le risposte (il file vero descritto dall'arbitro; P1-P27 accettate con tre precisazioni; D1-D12, D5
  e D6 come in DECISIONI.md). **Schede persona** in due file nuovi e facoltativi, `profili_schede_persona.json` e `schede_persona.json` (schemi
  1): la persona (PT-000001) e la scheda (SP-000001, una per verso) con le sue versioni, le scelte della ditta sull'orario e su chi fa il
  viaggio, le sospensioni (per scheda, persona o luogo) e le eccezioni alla consegna. **Il lettore Excel impara le caselle unite**
  (`excel::leggi_foglio_con_unioni`, `cella_vista`; l'elenco e le schede dei giri continuano con `leggi_foglio`, che non le guarda: le loro
  uscite non cambiano). **Lettura** `kzero leggi-schede-persona` (titoli su due righe, verso dai lati, ore come data e ora con la data finta del
  profilo, vero/falso, cella vuota e "" = non scritto, Note mai lette; versioni dalla data scelta come il K-025; mai togliere per lettura;
  `--stessa-persona` anche tra due righe dello stesso file). **Undici comandi** (lettura, elenco `kzero schede-persona`, nuova, cambia, togli,
  stessa-persona, cambia-persona, orario-persona, chi-fa-viaggio, sospendi-schede-persona, consegna-persona). **Riservatezza** (D3): ogni
  persona e ogni scheda legate (`LegameSensibile`, tipo "persona"): nomi, testi e indirizzi tra i legati della cassaforte, attrezzato,
  accompagnatore, tipo e consegne particolari; nei messaggi dei controlli solo i codici. Codici nuovi K-CTR-205 ... 218, K-CTR-019 v11,
  K-ERR-064 ... 069; uscite `lettura_schede_persona` 1, `scheda_persona` 1, `elenco_schede_persona` 1. Trovati e corretti strada facendo: il
  nucleo confrontava le parole scritte da una persona (giorni, campi, "casa", "no") in maiuscolo con le parole del programma in minuscolo, e
  non riconosceva mai un giorno (la prima prova si fermava li'): ora una chiave sola in minuscolo e senza accenti; senza data finta nel
  profilo la data dentro un'ora si fermava, mentre D12 dice di ignorarla: corretto; il messaggio dei permessi (K-ERR-023) parlava degli
  "utenti dell'elenco": ora dice le schede persona; il ";" nei testi attesi delle prove sul programma separa due testi in CMake (una prova
  controllava due pezzi sciolti): l'uscita della lettura usa ". Chi fa i viaggi:" e le attese non hanno piu' il ";". Pacchetto di prova con
  dati inventati tests/esempi/k031-persone (il file nella forma vera, le zone unite, il profilo, il contratto CT-PERSONE, i tre file delle
  uscite "Mostrami"), 19 prove in tests/test_schede_persona.cpp, una in tests/test_unione.cpp (la cassaforte), 32 prove sul programma
  (`persone_*`, 19 uscite JSON controllate anche con gli schemi), 4 bersagli nuovi del fuzzing (`persone-righe`, `persone-campi`, i file
  `profili_schede_persona.json` e `schede_persona.json`: 50 bersagli) e le caselle unite nel bersaglio `elenco-foglio`. Il demo non cambia.
  Sabotaggi sul codice finale: 34, tutti presi, ognuno ricompilato e provato da solo (i 15 del mandato e 19 miei); lo script dei sabotaggi
  aveva un difetto (rimetteva il file con la data vecchia, e la costruzione dopo teneva il pezzo guastato): trovato, corretto, rifatti tutti.
  Il fuzzing ha trovato un guasto nel codice di prova dei bersagli nuovi (un ciclo su un pezzo di un JSON temporaneo, letto dopo averlo
  liberato; gcc non lo segnala): corretto. Con clang e gli avvisi come errori la costruzione si fermava su due costanti non usate nelle prove:
  tolte. Verifiche: gcc con gli avvisi come errori, nessun avviso, 1457 prove su 1457 (comprese le 237 degli schemi e le 16 del deposito);
  clang con i sanitizer e gli avvisi come errori, nessun avviso (le prove con i sanitizer nel resoconto per l'arbitro); fuzzing: i 50
  bersagli per 20 secondi (i due guasti del codice di prova sopra), poi 5 minuti su persone-righe, persone-campi, schede_persona.json,
  profili_schede_persona.json ed elenco-foglio: nessun guasto. Le uscite "Mostrami" rifatte con il programma finale (nel resoconto).
- 2026-12-03 - K-032 punto 0 (prove, proposta "K-032: finestre dei centri e calendario"). Le tre prove mancanti del K-031, in
  tests/test_schede_persona.cpp: A09 `LaSospensionePerPersonaSegueLUnione` (una sospensione per persona scritta prima di `kzero stessa-persona`
  vale anche sulle schede spostate dall'unione; la scheda dell'altra persona no); A11 `SenzaLOraDiRiferimentoLaRigaSiFerma` (una riga di andata
  senza l'ora di arrivo, o di ritorno senza la partenza, si ferma con il suo messaggio; un giorno senza nessuna ora si salta e la riga si legge);
  A12 `IlPeriodoFuoriDagliAnniFermaLaRiga` (Dal prima dell'anno o Al dopo l'anno dopo: la riga si ferma; Al all'ultimo giorno ammesso: si legge;
  a mano K-ERR-065). Il programma non cambia: le prove passano sul codice del K-031. Sabotaggi, ognuno ricompilato e provato da solo, tutti
  presi solo dalla prova nuova: 5 (A09 la sospensione per la persona scritta sulla scheda e non sulla persona di oggi; A11 il controllo
  dell'ora di riferimento tolto, una volta tenendo il giorno e una saltandolo; A12 il periodo fuori dagli anni tolto dalla lettura e dai
  comandi a mano). Verifiche: gcc con gli avvisi come errori, nessun avviso, 1460 prove su 1460 (comprese le 237 degli schemi).
- 2026-12-07 - K-032 (programma, proposta "K-032: finestre dei centri e calendario"). Prima le domande e le proposte per l'arbitro
  (K-032-domande-per-l-arbitro.md), poi le risposte: P1-P11 accettate, D1 precisata (terapie), D6 ne' A ne' B (scuole: le attese, senza
  bordo duro), D12 con la parola "orario da confermare", le altre A. **Nucleo** (src/nucleo/finestre.*): il luogo che conta (l'arrivo
  all'andata, la partenza al ritorno), la finestra di un giorno (bordo duro = orario del centro; regola del regolamento per tipo di centro,
  stretta da `arrivo_entro` e dall'attesa concordata, allargata dagli orari autorizzati; orario fisso delle terapie; bordo della ditta), il
  giudizio degli orari della ditta e del committente, le deroghe, i controlli; `person_trip` con il calendario della scuola o del centro.
  **Dati**: `regolamenti` 5 (`finestra_centri`), `scuole` 2 (`calendario`; orari facoltativi per le terapie), `aziende` 5
  (`finestre_centri`, il bordo della ditta), `schede_persona` 2 (`deroghe`, particolari). R-TN alla versione 5 nel demo e in demo-numeri
  (Carta della mobilita' 2013, punto 5: centri 30 e 30 minuti, terapie l'orario fisso); k007 resta alla 1, k010, k011 e k012 non cambiano.
  **Comandi**: `kzero deroga-persona` (nuovo, K-ERR-070); `kzero orario-persona` controlla la finestra dal `--dal` alla fine della versione
  in vigore e rifiuta (K-ERR-071); la lettura del file non rifiuta mai (avvisi K-CTR-219 v1 e 221); `kzero schede-persona` mostra il luogo
  che conta, le finestre, il calendario e, con i dati particolari, le deroghe (uscite `scheda_persona` 2 ed `elenco_schede_persona` 2).
  Codici nuovi K-CTR-219 ... 229, K-CTR-021 varianti 2 e 3, K-CTR-214 variante 10, K-ERR-070 e 071. **D15**: nei dati di prova del K-031
  cambiano solo i numeri: la scheda 1001 arriva al Faro alle 09:00 (era 08:30, prima dell'apertura) e le prove che la confermano o la
  leggono dicono 09:00; il senso delle prove resta. La prova `persone_orario` (venerdi' alle 08:20) passa ancora perche' il Faro del demo
  non ha l'orario del venerdi': finestra non controllabile, si accetta (D10). Trovati e corretti strada facendo: la prova "senza regola"
  pensava che per gli orari della ditta bastasse il bordo duro, mentre il bordo della ditta vale anche senza regola (scritto in
  formato-dati.md); il messaggio della deroga scaduta (K-CTR-220 v1) non diceva la data di fine; con clang una lambda catturava una
  variabile legata a piu' nomi (una cosa del C++20): corretta; la tabella "cosa rivela" di docs/controlli.md non aveva K-CTR-214 v10, 220 e
  222 (la prova `controlli_dichiarano_cosa_rivelano` l'ha trovato); dopo le uscite "Mostrami" tre testi rifatti (un orario dentro la regola
  ma fuori dal bordo della ditta ora si dice "fuori dal bordo della ditta"; due parentesi una dentro l'altra o di fila); il primo giro
  completo ha trovato sette prove di prima da aggiornare, tutte per i cambi voluti: il numero dei controlli (229), le versioni del demo
  (regolamenti 5, aziende 3), i campi riservati delle deroghe negli schemi, la tabella dei testi liberi (la nota del bordo della ditta e la
  fonte della finestra), un pacchetto con una deroga nella prova dei campi riservati, una prova del K-028 che metteva i regolamenti alla
  versione 4 (ora almeno 4) e l'elenco dei controlli non verificati senza i dati particolari (in piu' K-CTR-220 e 222); con il sabotaggio 5
  (la regola ignorata per un tipo di centro) una prova interna si fermava di colpo invece di fallire, perche' leggeva la regola senza prima
  controllare che ci fosse: ora controlla prima, e il sabotaggio la fa fallire con il suo messaggio (il programma non c'entrava). Pacchetto
  di prova con dati inventati tests/esempi/k032-finestre (aggiunte.json e schede.tsv sopra il pacchetto del K-031), 15 prove in
  tests/test_finestre.cpp, una in tests/test_unione.cpp (le deroghe nella cassaforte) e un pacchetto con una deroga nella prova dei campi
  riservati, 30 prove sul programma (`finestre.prepara` e `finestre_*`: 24 sul programma e 5 sugli schemi), il modo della deroga nel
  bersaglio di fuzzing `persone-campi` e i semi delle versioni nuove (scuole 2, aziende 5, schede_persona 2). Il demo cambia solo per R-TN:
  `kzero dimostrazione` e `kzero controlla esempi/demo` uguali (0 errori, 32 avvisi). Verifiche: gcc con gli avvisi come errori, nessun
  avviso, 1506 prove su 1506 (comprese le 242 degli schemi e le 16 del deposito); clang con i sanitizer e gli avvisi come errori, nessun
  avviso, 1504 prove su 1504 (le due che mancano, niente rete e protezioni del compilatore, si fanno solo nella costruzione normale);
  sabotaggi: 14, ognuno ricompilato e provato da solo, tutti presi (i 10 del mandato; l'1, il 2, il 4 e il 6 in due modi; la tabella nel
  resoconto per l'arbitro); fuzzing: i 50 bersagli per 20 secondi, nessun guasto, poi 5 minuti ciascuno su persone-campi (1.860.220 casi),
  schede_persona.json, scuole.json, aziende.json e regolamenti.json (da 4.028 a 5.580 casi): nessun guasto. Le uscite "Mostrami" rifatte con
  il programma finale (file a parte per l'arbitro).
- 2026-12-07 - K-033 punto 0 (prove e un guasto, proposta "K-033: casa e punto della persona"). Prima del codice le domande e le
  proposte per l'arbitro sui punti 1-3 (K-033-domande-per-l-arbitro.md, consegnato come file); il codice dei punti 1-3 aspetta le
  risposte. **Le prove che mancavano al K-032**, in tests/test_finestre.cpp: (1) la deroga di una scheda non ammette l'orario di un'altra
  scheda dello stesso centro, nello stesso giorno e verso; (2) `arrivo_entro` dentro la regola e l'attesa concordata piu' stretta della
  regola: un orario tra l'accordo e la regola e' fuori dalla regola, all'andata e al ritorno, anche dentro il bordo della ditta; (3)
  l'orario autorizzato di ripresa vale solo al ritorno, quello di arrivo solo all'andata; (4) scuola: un ritorno prima della fine delle
  lezioni e' fuori dalla regola (con l'attesa concordata e con quella del regolamento); (5) il bordo della ditta piu' largo solo al ritorno
  e' K-CTR-223; (6) una sospensione per luogo che comincia in un giorno chiuso e continua in giorni aperti non da' K-CTR-227; (7) senza i
  dati particolari l'elenco con --data non dice mai "senza una deroga" (ne' "coperto"), in testo e in JSON; (8) una deroga con "alle"
  oltre la chiusura del centro si rifiuta (K-ERR-070). Il programma non cambia per queste otto: passano sul codice del K-032. (9) La prova
  `persone_orario` e la prova interna `OrarioEChiFaSceltiAMano` non dipendono piu' dal venerdi' senza orario del centro del demo: usano
  il ritorno del mercoledi' (15:45, dentro la regola 15:30-16:00). **Il guasto del K-031** (10): `person_delivery_on` non guardava il
  luogo, quindi `kzero schede-persona --data` diceva "eccezione" su ogni viaggio di quel verso. Ora l'eccezione vale solo dove la persona
  scende: all'andata il centro (un'eccezione con quel luogo), al ritorno la casa (un'eccezione "a casa"); un'eccezione al centro scritta
  per il ritorno, o "a casa" per l'andata, non vale mai e la consegna resta "a un responsabile" (il lato prudente). Prova nuova
  `LEccezioneValeSoloDoveLaPersonaScende` in tests/test_schede_persona.cpp; docs/formato-dati.md lo diceva gia' ("solo per il luogo
  dell'eccezione"), ora dice anche qual e' il luogo. Sabotaggi, ognuno ricompilato e provato da solo, tutti presi
  dalla prova giusta: 14 (l'1, il 3, il 4, il 5, il 6, l'8 e il 10 una volta; il 2 in tre modi: `arrivo_entro`, l'attesa all'andata,
  l'attesa al ritorno; il 7 in due: il testo e il JSON; il 9 in due: la scelta che vale prima del suo dal, nel nucleo, e l'orario
  cambiato registrato male, sul programma). Due sabotaggi al primo giro non si erano costruiti (un parametro rimasto senza uso, che il
  compilatore tratta come errore) e uno girava con un filtro che non trovava la prova (`persone_orario` invece di
  `programma.persone_orario`): rifatti, presi. Una prova scritta male al primo giro (gli orari autorizzati con i tipi scambiati: l'andata
  prende l'arrivo delle 15:50, non nessun orario) corretta nella prova, il programma era giusto. Verifiche: gcc con gli avvisi come errori,
  nessun avviso, 1515 prove su 1515 (comprese le 242 degli schemi e le 16 del deposito). Sanitizer e fuzzing: nel controllo GitHub
  della proposta.
- 2026-12-07 - K-033 punti 1-3 (programma, stessa proposta "K-033: casa e punto della persona"). Dopo le risposte dell'arbitro (P1-P19
  accettate; D1-D5 A, D7 B; "a casa" finita dal primo giorno con un'altra casa, anche se la casa torna; K-CTR-234 avviso; all'andata
  "consegna: nessuno" rifiutato; `--fino-al` solo per accorciare). **Dati**: `luoghi` 3 (via, civico, frazione, cap del luogo privato; il
  vecchio testo `indirizzo` mai insieme a via o civico; i comandi alzano il file alla 3 solo se usano un campo nuovo), `schede_persona` 3
  (`case`, `punti` con `punti_ultimo_numero`, `indirizzi_scritti`, `indirizzi_visti`; nelle consegne `giorni`, `punto` e gli accorciamenti),
  `regolamenti` 6 (`salita_fuori_casa`: documento obbligatorio o consigliato, con la fonte). R-TN alla versione 6 nel demo e in demo-numeri
  ("consigliato", punto 2.A.6 del Testo unico del trasporto scolastico, la delibera del regolamento): il resto del demo non cambia e le
  uscite della dimostrazione (tests/attesi/dimostrazione*) sono uguali. **Nucleo** (src/nucleo/case_persona.*): la casa del giorno (con la
  storia per persona, le persone unite e "da decidere" se le case sono diverse), il punto del giorno per verso, dove la persona sale e
  scende, la consegna del ritorno (al punto l'eccezione del punto; "a casa" vale dalla prima casa e finisce al primo cambio di casa, anche
  se la casa torna), la regola della salita fuori casa (dal regolamento del contratto di ogni scheda che usa il punto, vince il piu' severo,
  mai un altro contratto), l'indirizzo del file confrontato con quello della casa (maiuscole, accenti, punteggiatura e spazi non contano; il
  civico solo se scritto da tutte e due le parti). **Comandi**: `kzero casa-persona`, `kzero indirizzo-casa`, `kzero indirizzo-visto`,
  `kzero punto-persona` (nuovo, completare il documento, togliere, accorciare con `--fino-al`, che accorcia anche l'eccezione legata),
  `kzero consegna-persona` con `giorni:` e `--fino-al`; errori nuovi K-ERR-072 (casa) e 073 (punto), gli accorciamenti delle consegne
  K-ERR-069. La lettura del file non scrive mai la casa: un indirizzo diverso e' l'avviso K-CTR-232. `kzero schede-persona` (uscite
  `scheda_persona` 3 ed `elenco_schede_persona` 3) mostra la casa, i punti e, con `--data`, dove sale e scende e a chi e' consegnata.
  **Controlli** nuovi K-CTR-230 ... 237 (senza casa, casa da completare, indirizzo diverso, salita senza l'ok della famiglia, salita senza
  il documento obbligatorio, regola mancante, eccezione che non vale, persone unite con case o punti diversi) e K-CTR-214 dalla variante 11.
  **Chi vede cosa** (P15): l'indirizzo delle case e dei punti privati e' sempre legato (nella cassaforte nella sezione dei legati), i codici
  comuni, il documento, chi l'ha autorizzato e le eccezioni particolari; con i soli dati personali i controlli sugli indirizzi non sono
  verificati e quelli sul documento si contano. Il legame con il luogo sensibile (`LegameSensibile`) comprende tutte le case e i punti
  privati. Pacchetto di prova con dati inventati tests/esempi/k033-casa (il regolamento R-OBB "obbligatorio" e il contratto CT-OBB sopra il
  pacchetto del K-032), 13 prove in tests/test_casa_punto.cpp, una in tests/test_unione.cpp (case e punti nella cassaforte), le prove sul
  programma `casa_*`, `punto_*` e `consegna_*` (74; tests/programma/prepara_k033.cmake, che prepara cinque copie: base, casa, punti,
  trasloco, unite), i modi della casa, dell'indirizzo e del punto nel bersaglio di fuzzing `persone-campi` e i semi di `luoghi` 3 e
  `schede_persona` 3. Prove di prima cambiate, tutte per cambi voluti: i regolamenti del demo alla versione 6 (`Api.pacchetto_demo_letto`),
  i controlli non verificati con i soli dati personali (K-CTR-231 ... 236 in piu'), i campi personali e particolari delle schede persona, i
  pacchetti delle prove con i campi riservati nuovi (`luoghi` 3 e il pacchetto del K-033), la tabella dei testi comuni in docs/controlli.md;
  due erano mie dimenticanze (le incompatibilita' nuove tra parametri scritte in un verso solo, le uscite `scheda_persona` 2 ed
  `elenco_schede_persona` 2 non tra quelle ritirate) e una il testo di K-CTR-237 ("--punto CODICE"). **Sabotaggi**, ognuno ricompilato e
  provato da solo: 28, tutti presi da una prova interna; tutti anche da una prova sul programma, tranne due che dal programma non si vedono
  con le copie di prova (la casa legata solo con un luogo sensibile: le copie hanno il porta a porta sensibile acceso, che lega gia' tutto;
  la regola meno severa: serve una persona con due contratti). Al primo giro quattro non si erano costruiti (un nome rimasto senza uso, che
  il compilatore tratta come errore): rifatti, presi. Dieci non erano visti da una delle prove scelte; prove rafforzate e sabotaggi rifatti,
  presi: la prova della cassaforte (Unione.CaseEPuntiNellaCassaforte) con il porta a porta sensibile acceso e spento;
  `punto_elenco_solo_personali` non deve contenere "Indirizzo di"; nella prova interna dell'autonomia un punto del martedi' alla stessa
  fermata (l'eccezione del venerdi' fuori dai suoi giorni, l'eccezione di un altro luogo) e il punto visto dalla persona unita; il punto
  accorciato prima del suo dal nella prova interna; prove nuove sul programma `casa_lettura_non_cambia_le_altre_case`,
  `consegna_accorciata_ultimo_venerdi`, `consegna_altro_giorno`, `consegna_altro_luogo` e `punto_persone_unite` (sulla copia nuova "unite":
  il punto scritto prima dell'unione); la prova chiamata `punto_elenco_fuori_periodo` provava un martedi' (nessun punto), non un giorno
  fuori dal periodo: ora si chiama `punto_elenco_martedi`, e il giorno fuori dal periodo lo prova `punto_accorciato_nell_elenco`. Per due
  sabotaggi la prova sul programma scelta prima era quella sbagliata (il trasloco: `casa_trasloco_giorno_prima`; l'eccezione accorciata:
  anche `consegna_accorciata`). **Verifiche**: gcc con gli avvisi come errori, nessun avviso, 1610 prove su 1610 (comprese le 248 degli
  schemi e le 16 del deposito). Sanitizer (clang, AddressSanitizer e UndefinedBehaviorSanitizer, avvisi come errori): le 192 prove del
  K-031, K-032 e K-033 verdi. Fuzzing: `persone-campi`, `pacchetto-schede_persona.json`, `pacchetto-luoghi.json` e
  `pacchetto-regolamenti.json` 300 secondi ciascuno, poi i 50 bersagli 20 secondi ciascuno: nessun guasto.
- 2026-12-08 - K-034 punto 0 (programma, proposta "K-034: legame persona e scheda servizio"). **E1** (riservatezza, trovato dall'arbitro):
  `kzero punto-persona --punto PU --togli` lasciava in `luoghi.json` il luogo privato creato per il punto, non piu' legato: con il porta a
  porta sensibile spento il suo indirizzo si vedeva con i soli dati personali. Ora il comando cerca il codice del luogo in tutti i file del
  pacchetto: nessuno lo usa = il luogo se ne va (anche il suo indirizzo dalla cassaforte); qualcuno lo usa = resta solo se resta legato,
  altrimenti rifiuto K-ERR-073 con chi lo usa, niente cambia (src/api/comando_schede_persona.cpp, `usi_del_luogo` e
  `luogo_del_punto_tolto`). Uscita `scheda_persona` 4 (`luogo.tolto`; la 3 tra le ritirate). Prove con il porta a porta sensibile spento: 3
  interne (tolto, resta legato perche' e' il punto di un'altra persona, rifiuto per una consegna e per un passeggero di un servizio; con il
  porta a porta sensibile acceso lo stesso togli e' accettato), `Unione.LuogoDelPuntoToltoNellaCassaforte` (nessuna voce del luogo tolto; le
  voci legate del luogo che resta) e 3 sul programma (`punto_togli_luogo_usato`, `punto_togli_luogo_legato`, `punto_togli_json`, sulla copia
  nuova "e1" di tests/programma/prepara_k033.cmake). **Prove mancanti del K-033** (il programma era giusto), in tests/test_casa_punto.cpp:
  persone unite con case diverse e un'eccezione "a casa" (consegna a un responsabile), la casa di una voce sostituita resta legata,
  K-CTR-237 variante 1, K-CTR-214 varianti 11 ... 14 su file scritti a mano (la 13 e la 14 con le loro due cause), la stessa via in un altro
  comune (K-CTR-232), coordinate senza civico (niente K-CTR-231), un codice con il nome del luogo (rifiutato), due eccezioni nello stesso
  luogo in giorni diversi. **Prove mancanti del K-030**, in tests/test_schede_ditta.cpp: W1 (due versioni nuove del committente una dopo
  l'altra: due avvisi K-CTR-201), W2 (un buco e poi tanti giorni: due avvisi, non uno per giorno), W3 (due schede della ditta attaccate:
  due avvisi). **Sabotaggi**, ognuno ricompilato e provato da solo: 22, tutti presi, ognuno dalla sua prova: E1 (luogo non tolto; tolto anche se usato; `--togli` accettato con il
  luogo senza legame; il legame che resta non guardato: rifiuto sempre), K-033 (l'eccezione "a casa" che vale con la casa da decidere; solo
  le voci non sostituite legano la casa; K-CTR-237 variante 1 mai data; K-CTR-214 variante 11, 12, 13 per il punto, 13 per l'eccezione
  legata, 13 solo per il punto che non c'e', 14 per la correzione, 14 per il "visto", ognuna mai data; K-CTR-232 con la sola via; K-CTR-231
  variante 0 senza guardare le coordinate; il nome del luogo non guardato nel codice nuovo; la sovrapposizione delle eccezioni senza i
  giorni), K-030 (la versione del committente tolta dalla chiave di `CardCounting::conflicts`; la mappa dell'ultimo avviso non aggiornata
  quando nasce un avviso nuovo con una chiave gia' vista; la scheda della ditta tolta dalla chiave: ognuno preso solo dalla sua prova, Z2
  resta verde). Al primo giro uno non era preso: la seconda causa della variante 13 di K-CTR-214 (l'eccezione legata a un punto che non c'e'
  o che ha un altro luogo) non aveva una prova; aggiunta (la prima versione della prova usava un punto con lo stesso luogo, che la variante
  giustamente non segnala: corretta nella prova). Uno non si era costruito (una variabile rimasta senza uso, che il compilatore tratta come
  errore): rifatto, preso. **Verifiche**: gcc con gli avvisi come errori, nessun avviso, 1629 prove su 1629 (comprese le 249 degli schemi e le 16 del
  deposito). Con clang (sanitizer) la prima costruzione si e' fermata: la ricerca degli usi del luogo catturava in una funzione il nome di
  un legame strutturato, che in C++17 non si puo' (gcc lo lasciava passare): corretto con nomi veri, niente cambia nel risultato.
  Sanitizer e fuzzing: nel controllo GitHub della proposta. Le domande e le proposte per i punti 1-3 sono nel file
  K-034-domande-per-l-arbitro.md (consegnato al supervisore): nessun codice dei punti 1-3 prima delle risposte.
- 2026-12-09 - K-034 punti 1 e 2 (programma, stessa proposta "K-034: legame persona e scheda servizio"). Dopo le risposte dell'arbitro (D1: il
  punto 3 va al K-035; D2; D3 = A; D4; D5 a-d; cambi 1-11; P16). **D2**: K-CTR-214 variante 13 anche per l'eccezione del ritorno legata a un
  punto dell'andata o a un punto di un'altra persona (src/nucleo/case_persona.cpp). **Dati**: `schede_persona` 4 (`legami`: per ogni scheda
  persona la storia delle voci, ognuna con `dal`, `al`, l'origine, le regole o `nessuno`, e `sostituita`, `tolta`, gli accorciamenti; ogni
  regola dice la scheda servizio, la versione confermata, dove sale e dove scende con luogo e volta, i giorni della settimana). **Nucleo**
  (src/nucleo/legami_persona.*): il legame del giorno (nell'ordine: la scheda nel registro; dello stesso committente e della stessa azienda,
  ogni giorno; la versione; sostituita o fuori dai conti prima di "non gira", come i punti del K-027; i passaggi; la casa, il punto e il luogo
  della persona; il trasbordo autorizzato, anche a voce), la proposta (sulla versione in vigore il `--dal` e sui suoi giorni della settimana,
  nessun candidato escluso, la riga pronta solo con un candidato solo) e gli avvisi nuovi K-CTR-238 ... 244 (legame che non vale, passaggi
  cambiati, legame mancante solo nei giorni senza nessuna regola, da completare al trasbordo, accompagnatore mancante, forse la stessa casa con
  due codici, due legami della stessa persona), con K-CTR-214 variante 15 (cause a-l, ognuna con la sua prova). Nei giorni da decidere il
  legame valido conta (lato prudente) e tacciono K-CTR-240 e le varianti di giorno di K-CTR-238; nei giorni con K-CTR-230, 237 o 213 non c'e'
  K-CTR-240 (ne' K-CTR-238 varianti 4 e 5). **Comandi**: `kzero proponi-legami` (legge soltanto), `kzero conferma-legami`, `kzero lega-persona`
  (`--togli` segna la voce "tolta", che resta scritta e non si ripristina; `--fino-al` accorcia soltanto e lo scrive), `kzero legami-persona`
  (legge soltanto: la storia, anche le voci tolte e sostituite, e i giorni); errore nuovo K-ERR-074. `kzero togli-scheda-persona --tutte` porta
  via anche i legami della scheda persona e lo dice. **Confronto e posti** (D5): una persona legata con un legame valido conta come chi ha il
  punto, una volta per persona, in un elenco suo (`persone_legate`), mai tra gli utenti dell'elenco; con l'elenco e nessun suo utente sulla
  scheda il conto e' completo ("nessun utente dell'elenco", `nessun_utente_elenco`); senza l'elenco quel giorno "almeno N (manca l'elenco del
  committente)", nel JSON `null` con `elenco_mancante`, e niente confronto; il numero piu' prudente resta il massimo. Uscite nuove
  `proposte_legami` 1 e `legami_persona` 1, `posti_liberi` 3 e `confronto_schede` 3 (le 2 tra quelle non piu' prodotte); `scheda_persona` resta
  alla 4 del punto 0. **Chi vede cosa**: il legame e' un dato comune (confronto e posti uguali per ogni utente); i luoghi privati porta a porta
  usati da un legame sono legati per sempre (`LegameSensibile`, cambio 10), anche nelle voci tolte o sostituite, e `kzero punto-persona
  --togli` di un punto usato da un legame e' accettato (il luogo resta, legato); K-CTR-242 e' particolare (si conta soltanto). Il rischio che
  resta (D4) e' in docs/sicurezza.md. **Rinviato al K-035** (D1): orari del legame, "visto" e finestre sull'ora della scheda servizio; per
  questo niente K-CTR-214 variante 16 e niente K-ERR-075. **Prove**: pacchetto con dati inventati tests/esempi/k034-legami (le schede del
  committente sopra il pacchetto del K-029, una scheda di un'altra ditta, le modifiche per i passaggi cambiati), tests/legami_prove.hpp, 30
  prove in tests/test_legami.cpp, `Unione.LegamiNellaCassaforte` in tests/test_unione.cpp, le due cause di D2 in tests/test_casa_punto.cpp, 26
  prove sul programma `legami_*` (tests/programma/prepara_k034.cmake: "base", senza legami, e "legato"), le righe dei legami nel bersaglio di
  fuzzing `persone-campi` e il seme di `schede_persona` 4. **Prove di prima cambiate** (P16), tutte per cambi voluti:
  `schede24_controlla_personali` e `persone_controlla_solo_personali` (K-CTR-242 tra i controlli non verificati con i soli dati personali),
  `punti_confronta` ("con il punto o legate" nella riga dei conti), `Controlli.catalogo_coperto` (244 controlli). **Sabotaggi**, ognuno
  ricompilato e provato da solo: 65, tutti presi, ognuno da almeno una prova (l'elenco con le prove e' nel resoconto per l'arbitro): le cause
  a-l di K-CTR-214 variante 15, D2, D3, D5 a-d, i cambi 1-11 e quelli minimi del mandato per i punti 1 e 2. Al primo giro tre non erano presi
  (due legami uguali della stessa persona tenuti tutti e due nel nucleo; la persona contata due volte sullo stesso tratto; i punti degli utenti
  dell'elenco non guardati da K-CTR-243) e uno non si compilava: prove nuove `UnaCorsaSolaConDueSchedePersonaUguali`,
  `DueLegamiDiversiSullaStessaScheda`, `ForseLaStessaCasaNoColPuntoDiUnUtenteDellElenco`, e in `DaCompletareAlTrasbordo` l'asilo con il blocco
  trasbordo. **Verifiche**: compilato senza avvisi (gcc, avvisi come errori); 1698 prove su 1698 verdi, anche le 260 sugli schemi; fuzzing in
  locale, `persone-campi`, `pacchetto-schede_persona.json` e `pacchetto-luoghi.json` 300 secondi ciascuno: nessun guasto; i quattro controlli
  GitHub verdi su 1747ebf (gli stessi sorgenti del programma).
- 2026-12-10 - K-035 punto 0 (programma, proposta "K-035: finestre sull'ora della scheda"). **Prove che mancavano al K-034** (il programma
  era giusto), in tests/test_legami.cpp: una persona legata al ritorno che scende a meta' scheda non e' contata sui tratti dopo la sua discesa
  (`RitornoConLaDiscesaAMetaScheda`, una scheda di ritorno in piu' nella prova, su un mezzo che nessun'altra scheda usa, con una seconda persona
  legata che sale dopo); un giro oltre i posti del mezzo solo per le persone legate e' "grave" (`GiroGraveSoloPerLePersoneLegate`: con due
  persone legate dentro, con tre grave e K-CTR-195); K-CTR-199 variante 1 con la scheda persona attrezzata (`PersonaLegataConLaSchedaAttrezzata`);
  `kzero conferma-legami` con la discesa che non e' quella del candidato, un altro luogo o un'altra volta: rifiutata con K-ERR-074, niente
  scritto (`ConfermaConLaDiscesaSbagliata`). **K-CTR-243 al ritorno**: il testo diceva sempre "la casa, poi il luogo della persona", giusto
  solo all'andata (la ricerca era gia' giusta); ora due varianti, 0 all'andata e 1 al ritorno ("il luogo della persona, poi il luogo
  privato"), nel catalogo, in docs/controlli.md (descrizione e tabella) e in docs/formato-dati.md ("La proposta"); prova nei due versi
  `ForseLaStessaCasaAlRitorno` (una scheda di ritorno in piu' nella prova che passa dal centro e poi dalla casa di nessuno PAP-343).
  **Sabotaggi**, ognuno ricompilato e provato da solo: 7, tutti presi, ognuno dalla sua prova (la persona
  legata contata fino alla fine della scheda; le persone legate non contate tra chi ha diritto; la scheda persona attrezzata non guardata;
  K-CTR-199 variante 1 data come 0; la discesa non confrontata nella conferma; la volta della discesa non confrontata; K-CTR-243 sempre
  variante 0). Nei due della conferma la riga sbagliata resta rifiutata da un secondo controllo (la regola non ha giorni validi), quindi
  niente sarebbe scritto; la prova li prende perche' guarda il messaggio. **Verifiche**: compilato senza avvisi (gcc, avvisi come errori);
  1703 prove su 1703 verdi (5 nuove), anche le 260 sugli schemi e le 16 del deposito. Le domande e le proposte per il punto 1 sono nel
  file K-035-domande-per-l-arbitro.md (consegnato al supervisore): nessun codice del punto 1 prima delle risposte.
- 2026-12-10 - K-035 punti 1 e 2 (programma, proposta "K-035: finestre sull'ora della scheda"), con le risposte dell'arbitro D1-D5. **La
  finestra sull'ora della scheda legata**: una persona legata viaggia all'ora della scheda servizio (all'andata la riga dove scende, al
  ritorno quella dove sale, nel luogo che conta della scheda persona); quell'ora si giudica con le regole del K-032, senza il bordo della
  ditta, solo nei giorni in cui il legame vale (nostra ditta o da decidere; ogni legame valido con la sua ora) e solo se e' diversa
  dall'orario della persona. Nel nucleo `link_window_on` e `judge_card_time` (finestre.hpp, legami_persona.hpp; il conto dei viaggi del
  K-032 diventa `TripCount`, comune ai due); esiti nell'ordine di D4 (da completare, luogo diverso, uguale, ritorno con l'orario fisso,
  finestra non controllabile, fuori dal bordo duro, dentro, coperto da deroga, fuori dalla regola). **Avvisi** in `kzero controlla` (D3):
  K-CTR-219 variante 2 (comune), K-CTR-220 varianti 2 e 3 (particolari; titolo "Orario della ditta o della scheda legata fuori dalla regola,
  senza deroga"), per scheda persona e scheda servizio, con la posizione della regola del legame. **`kzero legami-persona`** uscita versione
  2 (la 1 tra quelle non piu' prodotte): per ogni periodo in cui il legame vale la riga della finestra (l'ora della scheda, l'orario della
  persona e di chi e', l'esito, il perche' se non si controlla, l'avviso); la deroga solo con i dati particolari, senza "riservata" sempre
  nella stessa forma, e i periodi si formano sulla forma vista (mai spezzati alla deroga). L'intestazione non dice piu' "uguale per ogni
  utente". **Prove**: pacchetto tests/esempi/k035-finestre (dati inventati: due centri, sette schede servizio, otto schede persona),
  tests/finestre_scheda_prove.hpp, tests/test_finestre_scheda.cpp (9 prove), 13 prove sul programma `finestre_scheda_*`
  (tests/programma/prepara_k035.cmake, tre utenti in piu' nella cassaforte) e la **prova per differenza obbligatoria**
  tests/programma/differenza_k035.cmake (64 uscite del programma, "legato" e "derogato" letti da ogni utente; la deroga a meta' dei periodi,
  dal 2026-10-05 al 2026-11-30, perche' una deroga che comincia e finisce dove i periodi si spezzano gia' non farebbe vedere i periodi
  spezzati). **Prove cambiate**: l'intestazione di `kzero legami-persona` in `programma.legami_persona` e in
  `Legami.LegamiPersonaStoriaEPeriodi`, e in questa la riga della finestra del giorno da completare. **Documenti**: docs/formato-dati.md (la
  sezione nelle "Finestre dei centri", la regola per il calcolo, l'ora mancante di D1, la frase "uguale per ogni utente" del K-034),
  docs/controlli.md, docs/sicurezza.md (il rischio di D2), DECISIONI.md, CLAUDE.md. **Errore mio, corretto**: una lambda che usava un nome
  di un legame strutturato compilava con gcc ma non con clang (estensione del C++20, avvisi come errori): due controlli GitHub rossi su
  9b54731; da qui ogni file cambiato si compila anche con clang prima di spingere. **Sabotaggi**: 14, ognuno ricompilato e provato da solo,
  tutti presi (l'elenco "sabotaggio -> prove" e' nel resoconto): l'ora della scheda fuori dal bordo duro senza K-CTR-219 variante 2; una
  deroga che ammette un'ora fuori dal bordo duro; una deroga scaduta che vale ancora; l'avviso doppio con l'ora uguale all'orario della
  persona; K-CTR-220 visibile senza i dati particolari; "coperto da deroga" visibile senza i dati particolari; i periodi spezzati alla
  deroga senza i dati particolari (presi anche dalla prova per differenza, come il precedente); il bordo della ditta sull'ora della scheda;
  il legame da completare controllato; il ritorno con l'orario fisso controllato; con due legami lo stesso giorno uno solo controllato; un
  giorno in cui il legame non conta controllato; "uguale" valutato prima di "luogo diverso"; all'andata l'ora della riga dove la persona
  sale. Tre sabotaggi erano scritti male al primo giro (due non si compilavano, uno cambiava il testo in due punti): corretti e rifatti.
  **Verifiche**: compilato senza avvisi (gcc, avvisi come errori; i file del programma cambiati anche con clang); 1728 prove su 1728 verdi
  (25 nuove), anche le 263 sugli schemi e le 16 del deposito (prova completa prima della correzione per clang, che non cambia la logica;
  dopo, le 101 prove dei legami e delle finestre); con i sanitizer in locale (clang) 1726 prove su 1726 verdi (le due `sicurezza.*` sulle
  protezioni del compilatore e sulla rete non ci sono in quella costruzione); i quattro controlli GitHub verdi su a654b31. Le uscite del
  programma sono nel file K-035-mostrami.md e il resoconto in K-035-resoconto-per-l-arbitro.md (consegnati al supervisore).
- **2026-12-10 - K-036 - Velocita': meno attesa, stessi controlli** (ramo claude/kind-johnson-qoejoe, proposta n. 37). Cambia come si
  costruisce e si prova, non cosa si controlla: nessun file in src/, nessuna prova tolta, i quattro controlli obbligatori con gli stessi nomi.
  **Misure prima** (punto 0, dai log GitHub di main da1037c e della proposta n. 36): compila-e-prova 37-54 minuti (prove una alla volta),
  sanitizer 85-90 (costruzione 11-12, prove 73-78; una prova sola, Unione.NonVerificatiDichiaratiSenzaPermessi, 47 minuti; 309
  minuti-processore in tutto), fuzzing 13-18, nomi 1,3; da un invio alle quattro spunte 85-90 minuti. In locale: 4 processori; costruzione
  da zero 5,9 minuti; tutte le prove in parallelo 9,3 minuti (prima si facevano in fila, circa 35). Risposte dell'arbitro D1-D7: tutte A,
  D6 con le condizioni. **Controllo GitHub** (.github/workflows/controllo.yml, nomi.yml, .github/actions/memoria-compilazione): memoria della
  compilazione ccache con actions/cache in tutti i lavori (una chiave per tipo di costruzione; del sanitizer salva una parte sola; gli scarichi
  delle librerie non si conservano, libsodium si ricostruisce e si riprova a ogni giro); sanitizer in 6 parti ("sanitizer, parte k di 6", stesse
  opzioni di prima) e lavoro finale "sanitizer" che gira sempre e controlla l'unione delle prove eseguite e passate contro l'elenco completo
  (tests/strumenti/parti_delle_prove.py: gruppi delle preparazioni insieme, gruppi alle parti a giro); prove in parallelo in compila-e-prova;
  sulle proposte un invio nuovo annulla i lavori in corso, su main mai. **Prove**: le tre Unione.NonVerificatiDichiarati* divise in 8 pezzi
  ciascuna (Unione/NonVerificatiDichiarati.SenzaParticolari/0..7, SenzaPersonali/0..7, SenzaPermessi/0..7) con la funzione sola `nel_pezzo`, e
  Unione.NonVerificatiCorpoDiviso (ogni pacchetto in un solo pezzo, piu' di 300 usati in tutto, oggi 436, almeno 30 per pezzo, oggi 53-56);
  ogni pezzo controlla di averne usati almeno 30. Prove da 1728 a 1750. **Sabotaggi** (ognuno ricompilato e provato da solo, tutti presi): un
  pezzo che salta i suoi pacchetti (i tre pezzi /3 rossi: 0 usati); un pacchetto in due pezzi e un pacchetto in nessun pezzo (la prova sul corpo
  rossa); in piu' la soglia a 1000 per leggere i conti dei pezzi. **Documenti**: CLAUDE.md piu' corto (da 43 a 31 KB): i comandi lunghi in
  docs/comandi.md (nuovo), in CLAUDE.md le regole (quelle che stavano tra i comandi raccolte in "Regole che vengono dai comandi"), i comandi
  di ogni giorno e le regole nuove "Lavoro in locale e controlli GitHub" e "Sessione che si ferma"; rimandi aggiornati in tests/CMakeLists.txt,
  tests/fuzz/fuzz_pacchetto.cpp, CMakeLists.txt e docs/sicurezza.md; DECISIONI.md; docs/sicurezza.md (stessi controlli, memoria che non
  cambia il risultato e che una proposta non scrive per main). **Prova che i controlli prendono gli errori** (a memoria piena): commit 468bf35
  con la prova ProvaK036.RossaApposta che fallisce apposta, poi il commit che la toglie, spinto solo a giro rosso finito. **Verifiche**:
  compilato senza avvisi (gcc, avvisi come errori; test_unione anche con clang e i sanitizer); 1750 prove su 1750 verdi in locale (9,6 minuti);
  con i sanitizer in locale l'area toccata (la prova sul corpo e il pezzo 0 di ogni tipo di utente) verde. **Giri GitHub**: il primo, a memoria vuota, su 0ba45bb tutto verde in
  36 minuti da invio a quattro spunte (costruzioni da zero 6-18 minuti; il lavoro finale "sanitizer": 1748 prove su 1748 eseguite e passate,
  le 1750 meno le due `sicurezza.*` che nella costruzione con i sanitizer non ci sono); la prova rossa su 468bf35, a memoria piena, rossa in 27
  minuti (costruzioni 1,0-1,7 minuti; compila-e-prova, la parte 5 e "sanitizer" rossi, con il messaggio "ProvaK036.RossaApposta non e'
  passata"; gli altri verdi); il commit che la toglie (0cea597) spinto solo a giro rosso finito. I tempi DOPO sull'ultimo commit sono nel
  resoconto (K-036-resoconto-per-l-arbitro.md). **Limite visto**: la divisione a giro (D3 = A) non bilancia le parti: la parte con il gruppo
  delle prove "scala" e tre pezzi grandi fa 22-25 minuti di prove, le altre 10-18; una tabella dei tempi (D3 = B) la porterebbe a circa 13.
- **2026-12-11 - K-037 - Ora diversa e visto sull'ora** (ramo claude/k037-ora-diversa-visto). **Punto 0** (minore del K-036):
  Unione.NonVerificatiCorpoDiviso controlla anche i pezzi che GoogleTest ha davvero registrato per Unione/NonVerificatiDichiarati: per
  ognuno dei tre tipi di utente (SenzaParticolari, SenzaPersonali, SenzaPermessi) esattamente i pezzi 0 ... kPezziNonVerificati - 1, una
  volta ciascuno, letti dal valore del parametro (non dal numero delle prove: i nomi /0 ... /7 contano le istanze, non dicono quale pezzo
  gira). Prima, con il Range da 0 a 6 invece che da 0 a 7, il pezzo 7 non girava e nessuna prova lo diceva (sabotaggio V6 dell'arbitro).
  **Sabotaggi** (ognuno ricompilato e provato da solo, tutti e due presi): `Range(0, kPezziNonVerificati - 1)` (il pezzo 7 manca per i tre
  tipi); `Values(0, 1, 2, 3, 4, 5, 6, 6)` (otto prove con i nomi di sempre, ma il pezzo 7 manca e il 6 gira due volte). Proposta n. 38.
  Risposte dell'arbitro alle domande (K-037-domande-per-l-arbitro.md): piano accettato (P1-P13), D1-D4 tutte A, con le precisazioni su P5,
  P8 e P9. **Punto 1, l'ora diversa (K-CTR-245)**: nel nucleo la regola sola `link_time_outcome` (legami_persona: legge del K-035 solo l'ora
  della scheda, l'orario della persona, se e' della ditta e tre esiti) e `link_time_passage` (il passaggio dell'ora: all'andata dove la persona
  scende, al ritorno dove sale); esiti nell'ordine da completare, luogo diverso, orario provvisorio, uguale, ritorno con l'orario fisso, diversa.
  K-CTR-245 (comune, avviso; 0 andata, 1 ritorno) in `check_link_windows`, uno per scheda persona, scheda servizio, passaggio e coppia di ore,
  accanto a K-CTR-219 variante 2 e 220 (nessuno spegne l'altro). Catalogo, docs/controlli.md, docs/formato-dati.md ("L'ora diversa"),
  docs/sicurezza.md, DECISIONI.md. **Prove**: tests/test_ora_diversa.cpp, 11 prove sul pacchetto del K-035 (gli orari della ditta scritti con
  kzero orario-persona), e il catalogo a 245. **Sabotaggi** (14, ognuno ricompilato e provato da solo, tutti presi; l'elenco variante -> prova
  nel resoconto): l'avviso con l'orario provvisorio; nessun avviso con l'orario cambiato; un minuto ignorato; il legame da completare
  controllato; il ritorno a orario fisso controllato; due schede persona lo stesso giorno, una sola controllata; un giorno in cui il legame non
  vale controllato; un caso di K-CTR-225 non confrontato; K-CTR-245 che cambia con una deroga; "uguale" prima di "provvisorio"; "uguale" prima
  di "luogo diverso"; K-CTR-245 taciuto quando c'e' K-CTR-219; un avviso solo per scheda servizio; al ritorno la riga dove la persona scende.
  **Punto 2, il visto sull'ora**: nel nucleo (legami_persona) `time_seen_states` (per ogni visto: chiuso dal visto dopo dello stesso giorno
  della settimana, finito senza data se la scheda servizio non e' piu' nel registro, altrimenti il primo giorno valido, da `dal` in poi e anche
  prima del periodo del pacchetto, in cui passaggio, ore o esito non tornano: fine, mai piu' valido), `time_seen_on` e `time_seen_silences`
  (spegne soltanto K-CTR-245, in `check_link_windows`); K-CTR-214 varianti 16 (comune: doppione, volta 0, ore uguali) e 17 (particolare:
  motivo mancante o vuoto, solo per chi puo' leggerlo). Lettore: schede_persona.json alla versione 5 (`schede[].visti_ora[]`, chiave
  `giorno` e `dal`, `motivo` particolare nella cassaforte); la versione 4 si legge come prima. Comando `kzero orario-visto` (il motivo solo
  dall'ingresso; le ore dal primo giorno valido; `--togli` toglie anche il motivo), K-ERR-075; uscite `scheda_persona` v5 e `legami_persona`
  v3 (l'esito "ora" e i visti; il motivo solo con i dati particolari, "riservato" sempre nella stessa forma). Il limite della D1 (la stessa
  scheda servizio rimessa: il visto torna) in DECISIONI.md e in "Bug e limiti noti". **Prove**: tests/test_visto_ora.cpp (14 prove),
  `Unione.VistiNellaCassaforte`, il pacchetto "k037-visto" in `Unione.OgniCampoRiservatoDegliSchemiCompareNeiPacchettiDelleProve`; sul
  programma tests/programma/prepara_k037.cmake (le copie confermato, visto, visto-altro, visto-senza, visto-derogato) e le prove
  `programma.visto_ora_*`, con la prova per differenza tests/programma/differenza_k037.cmake (pacchetti diversi solo nel testo del motivo, o
  senza il motivo, o con una deroga nei giorni del visto: le uscite senza i dati particolari sono uguali byte per byte); il seme del fuzzing
  alla versione 5 e la riga "motivo" del bersaglio persone-campi. **Sabotaggi** (22, ognuno ricompilato e provato da solo; l'elenco
  sabotaggio -> prova nel resoconto): il visto che spegne K-CTR-219; che spegne K-CTR-220; il visto che vale ancora dopo il primo cambio; il visto che rivive; un giorno con
  l'orario tornato provvisorio saltato; il primo cambio cercato solo nel periodo del pacchetto; il visto di un altro giorno della settimana che
  spegne questo; --togli che lascia il visto e il motivo; il motivo visibile senza i dati particolari (legami-persona in testo e JSON,
  orario-visto in testo e JSON); le ore da un giorno senza viaggio; le ore da un altro giorno della settimana; un visto senza l'ora diversa
  il primo giorno valido accettato; il doppione accettato dal comando; il doppione nel file senza K-CTR-214; la scheda servizio tolta che da'
  K-CTR-214; la variante 17 con il motivo non leggibile; la variante 17 comune nel catalogo; il motivo comune nello schema; un dal piu'
  recente che non chiude il visto di prima. Tutti presi (due rifatti perche' la prima forma non compilava). Cinque rifatti anche contro le
  prove sul programma (il motivo visibile, quattro uscite, e la variante 17 con il motivo non leggibile): i primi quattro presi anche da `programma.visto_ora_differenza` (e da
  `programma.visto_ora_legami_riservato`, `_legami_json`, `_scrivi`, `_togli`); il quinto no, perche' sul programma non si puo' vedere: per
  chi non puo' leggere i dati particolari il filtro generale delle classi (`verificabile` in src/api/controllo.cpp) toglie gia' ogni problema
  che rivela un dato particolare, come oggi le varianti 10 e 13; la guardia del nucleo (`reason_known`) resta come seconda difesa e la
  prendono le prove in memoria (`VistoOra.Controllo214Varianti16E17`, `Unione.VistiNellaCassaforte`). Prove sul programma: le copie con i
  visti fanno tutte lo stesso giro esporta/richiudi (stesso numero di chiusure e di voci del registro: l'unica differenza e' il motivo).
- **2026-12-11 - K-038 - La catena A -> B** (ramo claude/lucid-thompson-hyn4nr, proposta "K-038: catena A -> B"). Prima del codice le
  domande e le proposte per l'arbitro (K-038-domande-per-l-arbitro.md: P1-P19, D1-D8, idee I1-I4). **Punto 0** (prove mancanti del K-037, il
  programma non cambia): quattro prove nuove in tests/test_visto_ora.cpp sul pacchetto del K-035, con le schede servizio rilette dalla prova
  (`rileggi`, `cambia_4000951`): `VistoOra.FinisceSeIlLegameCambiaScheda` (dal 2026-11-02 il legame passa alla 4000958, nuova, con le stesse
  ore e lo stesso passaggio: il visto del lunedi' finisce il 2026-11-02 e K-CTR-245 torna il lunedi' sulla scheda nuova);
  `VistoOra.FinisceSeCambiaLaVoltaDelPassaggio` (la versione nuova della 4000951 passa due volte da La Quercia, il legame nuovo scende alla
  2a volta, sempre alle 09:05); `VistoOra.FinisceSeCambiaIlLuogoDelPassaggio` (la scheda persona e la 4000951 vanno al Centro diurno Il Faro,
  sempre alle 09:05); `VistoOra.DueVistiDelloStessoGiornoValeIlPiuRecente` (due visti del lunedi', dal 2026-09-14 e dal 2026-11-02: il
  lunedi' non ha mai l'avviso, con gli stessi valori e con la scheda alle 09:10 dal 2026-11-02; il primo visto e' chiuso dal secondo).
  **Sabotaggi** (ognuno ricompilato e provato da solo, poi il file rimesso com'era; tutti presi, ognuno solo dalla sua prova): il confronto
  del visto senza la scheda servizio -> FinisceSeIlLegameCambiaScheda; senza la volta -> FinisceSeCambiaLaVoltaDelPassaggio; senza il luogo
  -> FinisceSeCambiaIlLuogoDelPassaggio; la scelta del visto del giorno che prende il piu' vecchio -> DueVistiDelloStessoGiornoValeIlPiuRecente.
  Prove da 1794 a 1798.
  **Punto 1** (dati e comandi; risposte dell'arbitro D1-D8, correzione P12): il legame da completare si completa nella sua regola, con la
  scheda B (stesse regole della A, compresi lo stesso committente e la stessa azienda del contratto della scheda persona) o con un'altra ditta
  (azienda facoltativa, da aziende.json, mai quella del contratto); schede_persona versione 6 (la 5 si legge ancora, senza catena: lo schema
  la ferma), scheda_persona v6, proposte_legami v2. Le righe di lega-persona e conferma-legami hanno una coda dopo i giorni: "/ scheda b: ..."
  o "/ altra ditta[: AZ]" (P2: il ";" puo' stare nell'ID di una scheda, quindi la coda si riconosce dalla parola chiave dopo "/"; prova
  `LeRigheConLaCoda`). La proposta cerca le B anche senza --tutti, in ordine di attesa, poi vicinanza all'orario della persona al centro, poi
  codice e righe; mai una B che passa prima della A, mai una B di un altro committente o di un'altra azienda; righe pronte solo per i giorni
  con una B sola. conferma-legami (P12): la copia tiene anche l'"al" della voce in vigore, i giorni non confermati restano com'erano ("com'era",
  JSON `come_prima`), e una voce che conta dopo il --dal ferma tutto (K-ERR-074 con la sua data). K-CTR-214 cause m, n, o, p, q, r (file
  scritti a mano). I luoghi privati della parte B (tutta la storia) sono legati come quelli della A (src/api/riservatezza.cpp). Prove:
  tests/test_catena.cpp (13), il pacchetto inventato tests/esempi/k038-catena, le prove sul programma `catena_*` (tests/programma/
  prepara_k038.cmake), i semi del fuzzing alla versione 6. Un controllo in piu' (scrivi_voce): una catena riletta diversa da quella scritta
  e' un errore interno, mai un'uscita su dati sbagliati. **Sabotaggi del punto 1** (29, ognuno nella copia fuori dal deposito, ricompilato e
  provato da solo, poi il file rimesso com'era; tutti presi): ore confrontate al contrario all'andata -> IlCasoDelSupervisore,
  LegaPersonaConLaSchedaB; al ritorno -> IlCasoDelSupervisore; proposta non ordinata per attesa -> LaPropostaAllAndata; B che passa dal centro
  prima del trasbordo proposta -> LaPropostaAllAndata, LaPropostaAlRitorno, DaCompletareAncheSenzaTutti; B prima della A proposta (andata) ->
  LaPropostaAllAndata, ConfermaRifiuta; B dopo la A proposta (ritorno) -> LaPropostaAlRitorno; B di un altro committente o azienda proposta ->
  LaPropostaAllAndata; legame da completare saltato senza --tutti -> DaCompletareAncheSenzaTutti (e le due proposte); lega-persona con la B di
  un altro committente o azienda -> LegaPersonaRifiuta; con il trasbordo della B diverso -> LegaPersonaRifiuta (il messaggio esatto: senza
  quel rifiuto la regola verrebbe fermata dopo, con un altro messaggio); altra ditta con la nostra azienda -> LegaPersonaRifiuta;
  completamento di una regola non da completare -> LegaPersonaRifiuta; scheda b e altra ditta insieme -> LegaPersonaRifiuta; luogo privato
  della parte B non legato -> CentroPrivatoDellaParteBLegato; file v5 letto con la catena -> FileDellaVersione5ConLaCatena; conferma che
  sostituisce in silenzio una voce futura -> ConfermaRifiuta; giorni non confermati persi -> ConfermaCompleta; "al" perso ->
  ConfermaCompleta; B non candidata accettata in conferma -> ConfermaRifiuta; catena scritta non detta nell'uscita ->
  LegaPersonaConLaSchedaB; giorni con la B prima della A non contati -> LegaPersonaConLaSchedaB; altra ditta del file non letta ->
  AltraDitta, LegaPersonaConLaSchedaB, LegamiScrittiAManoCheNonTornano (prima la prova si interrompeva: il controllore dei sabotaggi ora
  conta anche le prove interrotte); coda letta come parte della regola A -> undici prove; K-CTR-214 cause m, n, o, p, q, r non guardate ->
  LegamiScrittiAManoCheNonTornano (una per causa).
  **Punto 2** (controlli e uscite, nei giorni in cui il legame vale e la persona viaggia con la nostra ditta o da decidere): la parte B che non
  vale un giorno da' K-CTR-238 varianti 8 ... 14 o K-CTR-239 varianti 3 ... 5 con la scheda B nel messaggio (nei giorni da decidere tacciono
  le varianti di giorno, nei giorni bloccati la 12, come per la A, D2); K-CTR-246 (nuovo, comune) per la B che passa dal trasbordo prima
  della A (0 andata, 1 ritorno; le ore uguali vanno bene), raggruppato come il K-037; K-CTR-241 solo senza il completamento (il "cosa fare"
  dice come completare); K-CTR-247 (nuovo) per la catena su un trasbordo a voce, in tutti i giorni in cui la A vale al trasbordo, mai perso e
  mai due volte; K-CTR-242 variante 1 sulla scheda B; K-CTR-244 confronta anche la catena (un'altra B, B e altra ditta, due altre ditte
  diverse, una catena scritta e una no). Finestre (K-035) e ora diversa (K-037) con la catena: "non controllabile" con il perche' (`catena`,
  `altra_ditta`, `parte_b_non_vale`); `kzero orario-visto` rifiuta (K-ERR-075) con lo stesso perche'. `kzero legami-persona` versione 4
  (testo e JSON, schema legami_persona.v4): per periodo la A con l'ora al trasbordo, la B con le ore al trasbordo e al centro e l'attesa
  (all'andata "la scheda B passa dal trasbordo N minuti prima della scheda A", al ritorno "arriva al trasbordo N minuti dopo la partenza della
  scheda A", con K-CTR-246), o "consegnata a" / "ricevuta da" un'altra ditta, o perche' la parte B non vale (controllo, variante, testo); la
  storia con il completamento; stati `catena` e `altra_ditta`. Lo schema scheda_persona v6 ha i tre codici nuovi del visto finito. Nel punto
  1 erano rimasti fuori dall'elenco degli schemi non piu' prodotti scheda_persona 5 e proposte_legami 1 (ora ci sono, con legami_persona 3).
  Posti e confronto non cambiano (K-040). Prove: tests/test_catena.cpp (da 13 a 25), le prove sul programma `catena_legami_persona*`,
  `catena_controlla`, `catena_visto_rifiuto*` sulla copia "catena"; le prove che aspettavano legami_persona 3 ora aspettano la 4.
  **Sabotaggi del punto 2** (38, ognuno nella copia fuori dal deposito, ricompilato e provato da solo, poi il file rimesso com'era; tutti
  presi): K-CTR-241 anche con la catena completa -> DaCompletareSoloSenzaCompletamento, LaBPrimaDellaA, LaParteBCheNonVale,
  LaParteBNeiGiorniDaDecidereEBloccati, LaVoceConLaCatena; 241 insieme all'avviso della B che non vale -> DaCompletareSoloSenzaCompletamento,
  LaParteBCheNonVale, LaParteBNeiGiorniDaDecidereEBloccati, LaVoceConLaCatena; la voce persa con la catena completa -> LaVoceConLaCatena; con
  la B che non vale -> LaVoceConLaCatena; la parte B che non vale senza avviso, una per motivo: non gira -> DaCompletareSoloSenzaCompletamento;
  nessuna versione -> LaParteBCheNonVale; non nel registro -> LaParteBCheNonVale, LaParteBNeiGiorniDaDecidereEBloccati; sostituita ->
  LaParteBSuUnaSchedaDellaDitta; luogo cambiato -> LaParteBCheNonVale; scheda della ditta fuori dai conti -> LaParteBSuUnaSchedaDellaDitta;
  altro committente o azienda -> LaParteBCheNonVale, LaVoceConLaCatena; volte diverse -> LaParteBCheNonVale; versione confermata tolta ->
  LaParteBCheNonVale; salita dopo la discesa -> LaParteBCheNonVale; la variante 8 nei giorni da decidere -> LaParteBNeiGiorniDaDecidereEBloccati;
  il luogo della B controllato nei giorni bloccati -> LaParteBNeiGiorniDaDecidereEBloccati; la variante 10 taciuta nei giorni da decidere ->
  LaParteBNeiGiorniDaDecidereEBloccati; K-CTR-246: la B prima della A accettata in silenzio all'andata -> LaBPrimaDellaA, al ritorno ->
  LaBPrimaDellaA; le due ore confrontate al contrario -> DaCompletareSoloSenzaCompletamento, LaBPrimaDellaA,
  LaParteBNeiGiorniDaDecidereEBloccati, LaVoceConLaCatena; le ore uguali come prima -> LaBPrimaDellaA; le ore nel messaggio scambiate ->
  LaBPrimaDellaA; K-CTR-242 che non guarda la B -> AccompagnatoreSullaB; K-CTR-244 che non vede due B diverse -> DueCateneDiverse; l'altra
  ditta letta come nessun completamento in K-CTR-244 -> DueCateneDiverse (al primo giro nessuna prova falliva: aggiunte due altre ditte
  diverse e la catena contro la A senza completamento); le uscite (kzero legami-persona e orario-visto): il perche' della finestra con la
  catena detto "da completare" -> LegamiPersonaConLaCatena; la parte B che non vale detta catena (finestra e ora) ->
  IlVistoSullOraConLaCatena, LegamiPersonaLaParteBCheNonVale; l'altra ditta con andata e ritorno scambiati nella finestra ->
  LegamiPersonaConLAltraDitta; il visto accettato con la catena -> IlVistoSullOraConLaCatena (la prova si interrompe: il codice sabotato
  legge un'ora che con la catena non c'e'); lo stato catena detto da completare -> LegamiPersonaConLaCatena,
  LegamiPersonaLaParteBCheNonVale; l'attesa negativa detta come attesa -> LegamiPersonaConLaCatena; l'avviso dell'attesa negativa perso nel
  JSON -> LegamiPersonaConLaCatena; il motivo della parte B perso nel JSON -> LegamiPersonaLaParteBCheNonVale; l'attesa negativa del ritorno
  detta come all'andata -> LegamiPersonaConLaCatena; l'altra ditta sempre consegnata -> LegamiPersonaConLAltraDitta; l'ora della B al
  trasbordo presa dal centro -> LegamiPersonaConLaCatena; la storia senza il completamento -> LegamiPersonaConLaCatena; il visto rifiutato
  con la ragione dell'andata al ritorno -> IlVistoSullOraConLaCatena. "Un giorno in cui il legame non vale controllato" non e' un sabotaggio
  a se': la parte B si cerca solo dentro il giorno in cui la A vale (`person_link_day`, dopo `valid`), quindi un giorno senza legame valido
  non ha una parte B da controllare (lo provano LaParteBNeiGiorniDaDecidereEBloccati e i giorni di vacanza della A, che danno solo K-CTR-238
  variante 0). **Punto 3** (documenti): docs/controlli.md (238 varianti 8-14, 239 varianti 3-5, 241 solo senza completamento, 242 variante
  1, 244 con la catena, 246 e 247 nuovi, il paragrafo della catena), docs/formato-dati.md (schede_persona v6, la catena A -> B, le uscite
  proposte_legami v2, legami_persona v4, scheda_persona v6), docs/comandi.md, docs/errori.md (K-ERR-074 e 075 con i casi della catena),
  DECISIONI.md, docs/sicurezza.md (la catena: cosa e' comune, cosa legato, il rischio che resta), qui sotto limiti e idee. Le prove complete
  hanno trovato un mio errore del punto 1: la tabella dei testi liberi in docs/controlli.md non aveva
  `legami[].storia[].regole[].scheda_b.scheda_servizio` (l'ID della scheda B e' un testo libero come quello della A ed entra nell'avviso sui
  nomi liberi); la prova TestiLiberi.TabellaDeiCampiNeiDocumenti, che non avevo fatto girare, lo ha visto. Aggiunto. Tutte le prove: 1838,
  verdi. Il sanitizer di GitHub ha trovato un errore in una mia prova del punto 1 (Catena.ConfermaCompleta): un puntatore alla voce del
  legame preso dentro un pacchetto temporaneo, gia' distrutto alla riga dopo (lettura di memoria liberata; il programma non c'entra).
  Corretto tenendo il pacchetto in una variabile; lo stesso in altre tre prove che oggi leggevano solo valori, perche' una modifica futura
  non inciampi nello stesso errore.
- **2026-12-12 - K-039 - Finestre, ora diversa e visto sulla scheda B** (ramo claude/modest-fermat-ufxhl5, proposta "K-039: orari sulla
  scheda B"). Prima del codice le domande e le proposte per l'arbitro (K-039-domande-per-l-arbitro.md: F1-F6, P1-P9, D1-D4, idee I1-I2).
  **Punto 0** (prove mancanti del K-038, il programma non cambia): un pacchetto inventato in piu', tests/esempi/k039-orari-b (schede 4000972
  ... 4000977, caricate da `ca::con_le_schede_k039` in tests/catena_prove.hpp: le prove del K-038 restano sui loro dati), e quattro prove nuove
  in tests/test_catena.cpp: `Catena.LuogoPrivatoDoveSaleLaParteBLegato` (al ritorno la scheda B 4000976 SALE al luogo privato porta a porta
  PAP-354, usato soltanto dalla parte B: con la catena e' legato e il suo indirizzo va nei legati della cassaforte; senza no; porta a porta
  non sensibile e nessun luogo sensibile), `Catena.LaPropostaConAttesaZero` (la 4000973 al Ponte alle 08:21 come la A dell'andata, la 4000974
  alle 16:40 come la A del ritorno: proposte per prime, con attesa 0, e confermate), `Catena.ConfermaRifiutaLAltraVoltaDelTrasbordo` (la
  4000975 passa due volte dal Ponte, alle 08:10 e alle 08:30: la proposta offre solo la 2a volta; la riga con la 1a e' rifiutata con
  K-ERR-074, quella con la 2a si conferma), `Catena.DueCateneSullaStessaBADueVolte` (K-CTR-244 con due catene sulla 4000975 che salgono alla
  1a e alla 2a volta del Ponte; con la stessa volta nessun avviso). **Sabotaggi** (ognuno ricompilato e provato da solo, poi il file rimesso
  com'era; tutti presi, ognuno solo dalla sua prova nuova, le prove del K-038 restano verdi): della parte B legato solo il luogo dove scende ->
  LuogoPrivatoDoveSaleLaParteBLegato (CentroPrivatoDellaParteBLegato verde: e' la lacuna che il mandato indicava); la B alla stessa ora della
  A scartata all'andata (confronto stretto) -> LaPropostaConAttesaZero; lo stesso al ritorno -> LaPropostaConAttesaZero; la candidata della
  conferma riconosciuta dal solo luogo, senza la volta -> ConfermaRifiutaLAltraVoltaDelTrasbordo; la volta della parte B non guardata nella
  chiave di K-CTR-244 -> DueCateneSullaStessaBADueVolte (DueCateneDiverse verde). Un mio errore preso dalla prova stessa, prima del
  sanitizer: il giorno del legame letto da un pacchetto temporaneo (lo stesso errore del K-038); corretto tenendo il pacchetto in una
  variabile. Prove da 1838 a 1842.
  **Punto 1** (risposte dell'arbitro: D1-D4 tutte A, P1, P2, P9). Nei giorni con la catena sulla scheda B che vale (e la persona con la
  nostra ditta o "da decidere") le finestre del centro (K-035), l'ora diversa e il visto sull'ora (K-037) si controllano sulla riga della
  scheda B nel luogo che conta (andata: dove la persona scende dalla B; ritorno: dove sale), con le stesse regole e lo stesso ordine degli
  esiti. Una sola strada, `kzero::link_time_card` (src/nucleo/legami_persona.cpp): la usano le finestre (`link_window_on`), K-CTR-219, 220 e
  245 (`check_link_windows`), il visto (`time_seen_matches`), `kzero orario-visto` (la scrittura del visto) e `kzero legami-persona`;
  `link_time_passage` non c'e' piu' (P1: i tre posti che la usavano passano da li'). L'esito "catena" (finestra e ora) sparisce; restano "non
  controllabile" l'altra ditta e la parte B che non vale. Varianti nuove (D1): K-CTR-219 variante 3 (comune), K-CTR-220 varianti 4 e 5
  (particolari come le altre), K-CTR-245 varianti 2 e 3, con la scheda B nei parametri e nel messaggio ("con l'ora della scheda B ... della
  catena con la scheda A ..."; il testo proposto "dopo la scheda A" non va al ritorno, dove la persona va prima sulla B: scritto neutro); gli
  avvisi senza catena non cambiano di una lettera. Raggruppamento per scheda A e scheda B (come K-CTR-246): la stessa A con due B in giorni
  diversi da' due avvisi. K-CTR-225, 246 e 247 non cambiano (nei giorni con 246 le finestre sulla B si controllano lo stesso). Il visto con
  la catena si aggancia alla scheda B e al suo passaggio al centro: finisce se cambia la scheda B, la volta o il luogo, anche con le stesse
  ore; un visto con le ore della scheda A non vale per la B (finisce il primo giorno della catena). D2: un giorno in cui la parte B non vale
  si salta (non chiude e non copre il visto), come un giorno in cui il legame non vale; "altra ditta" resta un cambio che chiude. D4 (limite
  accettato): il visto parla dell'ora al centro sulla scheda di quell'ora; un cambio della sola scheda A non lo chiude, e la stessa scheda
  allo stesso passaggio con le stesse ore e' lo stesso visto, che sia A o B. `kzero orario-visto` accetta i giorni con la catena sulla B (con
  l'ora diversa) e rifiuta (K-ERR-075) l'altra ditta e la parte B che non vale. Uscite nuove (D3): `legami_persona` versione 5
  ("sulla_scheda_b" nella finestra e nell'ora, il perche' "catena" tolto) e `scheda_persona` versione 7 ("sulla_scheda_b" nel visto); le
  versioni 4 e 6 tra quelle non piu' prodotte, con "catena" ancora ammesso nei loro schemi. **Attenzione per chi ha gia' dei visti**: un
  visto scritto a mano (o prima della catena) con le ore della scheda A in un legame che ha la catena sulla B finisce il primo giorno della
  catena, con il motivo "l'ora e' diversa con altri valori" (non piu' "catena"): va dato di nuovo, sulla B, con `kzero orario-visto`. Posti e
  confronto non cambiano (K-042), la riservatezza dei luoghi neanche (K-040). Prove nuove in tests/test_catena.cpp (LaSchedaDellOra,
  OraDiversaSullaSchedaB, DueSchedeBInGiorniDiversi, SoloNeiGiorniInCuiLaBConta, FuoriDallOrarioDelCentroSullaSchedaB,
  LOrarioDellaDittaFuoriConLaSchedaBDentro, LOrarioDellaDittaELaSchedaBFuoriDallaRegola, LuogoDiversoSullaSchedaBNeiGiorniBloccati,
  FuoriDallaRegolaSullaSchedaB, RitornoConLOrarioFissoSullaSchedaB, IlVistoSullaSchedaB, IlVistoFinisceSeCambiaLaB,
  IlVistoSullaANonValePerLaB, IlGiornoDellaParteBCheNonValeSiSalta, OrarioVistoSullaSchedaB) e sul programma (tests/programma/
  prepara_k039.cmake: le copie "ora", "visto", "legato" e "derogato", con il centro Il Faro dalle 08:30 alle 16:15 solo li', P9; le prove
  `programma.orari_b_*` e la prova per differenza `programma.orari_b_differenza`, con tests/programma/differenza_k035.cmake che prende il
  nome della prova). Le prove del K-038 che aspettavano "catena" ora aspettano l'esito sulla B. **Sabotaggi** del punto 1 (ognuno ricompilato
  e provato da solo, poi il file rimesso com'era; tutti presi): 1) le finestre ancora "non controllabili" con la catena sulla B ->
  LegamiPersonaConLaCatena, IlVistoSullOraConLaCatena, OraDiversaSullaSchedaB, DueSchedeBInGiorniDiversi, SoloNeiGiorniInCuiLaBConta,
  FuoriDallOrarioDelCentroSullaSchedaB, FuoriDallaRegolaSullaSchedaB, RitornoConLOrarioFissoSullaSchedaB e le prove del visto; 2) all'andata
  la riga della B al trasbordo invece che al centro -> LaSchedaDellOra, OraDiversaSullaSchedaB, FuoriDallOrarioDelCentroSullaSchedaB,
  FuoriDallaRegolaSullaSchedaB e altre nove; 3) lo stesso al ritorno -> LaSchedaDellOra, OraDiversaSullaSchedaB,
  FuoriDallOrarioDelCentroSullaSchedaB, RitornoConLOrarioFissoSullaSchedaB, IlVistoSullaSchedaB; 4) l'ora diversa con l'ora della A ->
  OraDiversaSullaSchedaB, DueSchedeBInGiorniDiversi, SoloNeiGiorniInCuiLaBConta, IlVistoSullaSchedaB, OrarioVistoSullaSchedaB e altre due; 5)
  il visto che guarda ancora la A -> IlVistoSullaSchedaB, IlVistoFinisceSeCambiaLaB, IlGiornoDellaParteBCheNonValeSiSalta; 6) `kzero
  orario-visto` che scrive la scheda A -> IlVistoSullaSchedaB, IlVistoFinisceSeCambiaLaB, IlGiornoDellaParteBCheNonValeSiSalta,
  OrarioVistoSullaSchedaB; 7) che scrive il passaggio della A -> le stesse quattro; 8) K-CTR-245 con il passaggio della A nella chiave e nel
  messaggio -> OraDiversaSullaSchedaB, IlVistoFinisceSeCambiaLaB, OrarioVistoSullaSchedaB; 9) il raggruppamento per sola A ->
  DueSchedeBInGiorniDiversi, OraDiversaSullaSchedaB, FuoriDallOrarioDelCentroSullaSchedaB, IlVistoFinisceSeCambiaLaB; 10, 11, 12) il visto
  che non finisce quando cambia la scheda B, la volta o il luogo -> IlVistoFinisceSeCambiaLaB (ognuno da solo); 13) il visto sulla A che vale
  per la B -> IlVistoSullaANonValePerLaB; 14) le finestre controllate con l'altra ditta -> LegamiPersonaConLAltraDitta,
  SoloNeiGiorniInCuiLaBConta, IlGiornoDellaParteBCheNonValeSiSalta, OrarioVistoSullaSchedaB, IlVistoSullOraConLaCatena; 15) con la parte B
  che non vale -> LegamiPersonaLaParteBCheNonVale, SoloNeiGiorniInCuiLaBConta, OrarioVistoSullaSchedaB, IlVistoSullOraConLaCatena; 16) `kzero
  orario-visto` che rifiuta la catena sulla B -> OrarioVistoSullaSchedaB, IlVistoSullaSchedaB e altre tre; 17) che accetta l'altra ditta ->
  OrarioVistoSullaSchedaB, IlVistoSullOraConLaCatena; 18) il bordo duro ignorato sulla B -> FuoriDallOrarioDelCentroSullaSchedaB,
  LegamiPersonaConLaCatena; 19) la deroga che non copre la B -> FuoriDallaRegolaSullaSchedaB; 20) i giorni "da decidere" sulla B contati
  diversamente dalla A -> SoloNeiGiorniInCuiLaBConta; 21) (D2) il giorno della parte B che non vale che chiude il visto ->
  IlGiornoDellaParteBCheNonValeSiSalta; 22) (D2) l'altra ditta che non chiude -> IlGiornoDellaParteBCheNonValeSiSalta; 23) le varianti senza
  la scheda B (219 v2, 220 v2 e v3, 245 v0 e v1) usate anche con la catena -> OraDiversaSullaSchedaB, DueSchedeBInGiorniDiversi,
  SoloNeiGiorniInCuiLaBConta, FuoriDallOrarioDelCentroSullaSchedaB, FuoriDallaRegolaSullaSchedaB, IlVistoFinisceSeCambiaLaB; 24) K-CTR-219
  variante 0 (l'orario della ditta fuori dall'orario del centro) taciuta -> LOrarioDellaDittaFuoriConLaSchedaBDentro (la prova aggiunta
  perche' la variante 0 non aveva una prova che la facesse comparire); 25) la deroga sulla B mostrata senza i dati particolari in `kzero
  legami-persona` -> programma.orari_b_differenza ("con e senza la deroga" diversi); 26) K-CTR-220 variante 0 (l'orario della ditta fuori
  dalla regola, senza deroga) taciuta -> LOrarioDellaDittaELaSchedaBFuoriDallaRegola (aggiunta per la stessa ragione della 24); 27) il luogo
  che conta non guardato sulla scheda B (P2) -> LuogoDiversoSullaSchedaBNeiGiorniBloccati (solo lei: la lacuna era vera). Un mio errore preso
  dal controllo GitHub (compila-e-prova e sanitizer, parte 2, sui commit del punto 1): la prova
  CasaPunto.E1_luogo_tolto_quando_nessuno_lo_usa (tests/test_casa_punto.cpp) aspettava ancora scheda_persona versione 6, fuori dall'area che
  avevo fatto girare in locale; corretta (versione 7), e da li' in poi, prima di ogni invio che tocca il programma, tutte le prove in locale.
  Prove da 1842 a 1870.
  **Punto 2** (documenti): docs/formato-dati.md (gli esiti della finestra e dell'ora con la catena, il paragrafo "Sulla scheda B della
  catena", il visto con D2 e D4, la catena, le uscite legami_persona versione 5 e scheda_persona versione 7, K-042 per posti e confronto),
  docs/controlli.md (K-CTR-219 variante 3, K-CTR-220 varianti 4 e 5, K-CTR-245 varianti 2 e 3, il paragrafo "Sulla scheda B della catena",
  l'elenco completo), docs/errori.md (K-ERR-075 con la catena), docs/comandi.md ("Orari sulla scheda B"), DECISIONI.md (sette voci K-039),
  docs/sicurezza.md (le uscite con le deroghe ci sono ora anche con la catena: la prova per differenza `programma.orari_b_differenza`, nessun
  rischio nuovo) e i limiti qui sotto (chiuso: finestre e ora sulla B; restano K-040, K-041, K-042, la durata a bordo, K-CTR-214 con la B
  uguale alla A, il limite D4 del visto). I mandati dopo: i luoghi delle schede utente nella cassaforte K-040, l'attesa massima al trasbordo
  K-041 (prima detta K-039), posti e confronto con la persona sulla B K-042 (prima detto K-040).
- **2026-12-12 - K-040 - Riservatezza dei luoghi privati delle schede utente** (ramo claude/vigilant-goldberg-6qayhe, proposta "K-040:
  luoghi privati delle schede utente"). Prima del codice le domande e le proposte per l'arbitro (K-040-domande-per-l-arbitro.md: P1-P9,
  D1-D6); risposte dell'arbitro: D1-D6 tutte A (D5 con tre condizioni), P1-P9 accettate.
  **Punto 1** (la regola): in `LegameSensibile` (src/api/riservatezza.cpp) un luogo privato porta a porta che e' la partenza o l'arrivo (di
  tipo luogo) di una versione presente di una scheda utente (ogni versione di ogni scheda) e' legato, come le case e i punti delle persone:
  prima dell'uscita anticipata e del giro finale (i passeggeri e gli utenti dell'elenco che vi salgono diventano legati anche loro). "Luogo
  privato porta a porta" e' ora una funzione sola del nucleo, `kzero::private_door_to_door` (src/nucleo/pacchetto.hpp), usata anche per i
  luoghi dei legami del K-034 (un riordino, stesso comportamento). Le due prove della catena sul centro privato PAP-354
  (`Catena.CentroPrivatoDellaParteBLegato`, `Catena.LuogoPrivatoDoveSaleLaParteBLegato`) rifatte come chiede il mandato: senza la catena
  il luogo ora e' legato per la versione; il legame della parte B si prova da solo portando a mano, dopo `lega`, il lato della versione su
  L-CENTRO (anche l'andata SP-000012 della stessa persona nella seconda prova), su solo A (non legato) e sulla catena (legato); nessuna
  asserzione tolta. Prove nuove in tests/test_luoghi_schede_utente.cpp: l'arrivo, la partenza, una versione che non e' l'ultima, chi sale
  nel luogo della versione (il passeggero P-D1 e l'utente U-000001 con il punto portato a mano su PP-01), il solo luogo della versione in un
  pacchetto senza case, punti, legami ne' luoghi sensibili, ne' luoghi pubblici ne' ricoveri (PR-01, L-CENTRO), `punto-persona --togli` di
  un punto nel luogo di una versione (accettato, il luogo resta legato; senza la versione K-ERR-073). **Sabotaggi** (ognuno ricompilato e
  provato da solo, poi il file rimesso com'era; tutti presi): la partenza non guardata -> PartenzaDellaVersioneLegata; l'arrivo non
  guardato -> ArrivoDellaVersioneLegato (e CentroPrivatoDellaParteBLegato, UnaVersioneCheNonELUltima, ChiSale..., IlSoloLuogo...,
  PuntoTolto...); anche i luoghi pubblici legati -> NeLuoghiPubbliciNeRicoveri (e UnaVersioneCheNonELUltima, LuogoPortaAPortaDelLegameLegato,
  LuogoPrivatoDoveSaleLaParteBLegato); anche i ricoveri privati legati -> NeLuoghiPubbliciNeRicoveri; solo l'ultima versione ->
  UnaVersioneCheNonELUltima; i luoghi delle versioni dopo il giro finale -> ChiSaleNelLuogoDellaVersioneLegato (e IlSoloLuogo...); dopo
  l'uscita anticipata -> IlSoloLuogoDellaVersione; i luoghi della parte B non piu' legati -> le due prove della catena rifatte.
  **Punto 2** (per sempre): `luoghi_ricordati` in schede_persona.json versione 7 (docs/schema/schede_persona.v7.schema.json; le versioni 1-6
  si leggono ancora, una versione 6 con l'elenco e' fermata dallo schema): solo codici (dati comuni), in ordine e senza doppioni (uniqueItems),
  scritto solo se non e' vuoto, si allunga soltanto. Ci entrano, con la classe `kzero::RememberedPlaces` (src/nucleo/schede_persona.hpp), i
  luoghi privati porta a porta dei lati di ogni versione che se ne va (`add_person_version`: lettura e `cambia-scheda-persona`;
  `remove_person_card`: `togli-scheda-persona` con e senza `--tutte`) e, con `remember_link_places`, i luoghi dei legami (A e parte B, sale e
  scende, tutta la storia) cancellati quando la scheda se ne va (`--tutte` oppure l'ultima versione rimasta), prima di cancellarli. Anche un
  luogo gia' ricordato o ancora usato (D6). `LegameSensibile` lega i luoghi dell'elenco con la stessa condizione (mai un luogo pubblico, mai un
  ricovero; un codice che non c'e' piu' in luoghi.json non lega niente e non da' problemi, D3). L'elenco passa da `merge_person_cards`,
  `calcola_lettura`, `stato_di` e `documento_persone`; essendo un uso del luogo, `punto-persona --togli` non cancella mai un luogo ricordato.
  Uscite (D1, D4, P5): `scheda_persona` versione 8 (`luoghi_ricordati`: i luoghi ricordati da quel comando; nel luogo di `punto-persona`
  `ricordato`) e `lettura_schede_persona` versione 2 (`luoghi_ricordati`); nel testo una riga per luogo, solo con il codice, con qualunque
  permesso: "Il luogo privato X resta in luoghi.json, legato (...): una scheda utente l'ha usato. Si cancella solo a mano, se nessun altro dato
  lo usa." e, per il punto tolto, "E' tra i luoghi ricordati delle schede utente: resta nascosto per sempre; si cancella solo a mano.".
  `scheda_persona` 7 e `lettura_schede_persona` 1 tra gli schemi non piu' prodotti; le 5 prove che controllavano la versione portate alla
  nuova (test_casa_punto, test_catena, test_visto_ora e due prove sul programma del K-038 e del K-039) e test_catena sul file alla 7.
  docs/formato-dati.md e' aggiornato gia' qui (la prova documentazione.errori_e_schemi vuole il riferimento a ogni versione dello schema). Seme di
  fuzzing della versione 7 (tests/fuzz/semi/pacchetto-schede_persona.json/seme-schede-persona-v7.json: un luogo pubblico, un codice che non
  c'e' e un luogo privato). Prove nuove in tests/test_luoghi_schede_utente.cpp (versione andata con cambia, con togli, con togli `--tutte`,
  sostituita tre volte, sostituita e poi tolta, legame cancellato con `--tutte`, con l'ultima versione senza `--tutte`, con tutta la storia,
  un altro comando che lascia l'elenco (orario-persona, come chiede il mandato, e cambia-persona), un luogo ricordato che torna, codici
  strani nell'elenco, punto tolto in un luogo ricordato, file della versione 6 con l'elenco, versione andata con la lettura: D5 con le tre
  condizioni), in tests/test_catena.cpp (la parte B ricordata dove
  scende e dove sale) e sul programma (copia "nonni" di tests/programma/prepara_k031.cmake: la lettura del file cambiato e il togli
  dell'ultima versione, testo e JSON con lo schema, senza l'indirizzo anche con tutti e due i permessi).
  **Sabotaggi del punto 2** (28, ognuno ricompilato e provato da solo, poi il file rimesso com'era; tutti presi; le prove sono di
  LuoghiSchedeUtente se non detto): add_person_version non ricorda -> VersioneAndataConCambia, VersioneAndataConLaLettura, SostituitaDueVolte e
  altre 6, ricordati_lettura e ricordati_lettura_json; remove_person_card non ricorda con `--tutte` -> VersioniAndateConTogliTutte,
  SostituitaEPoiTolta; ne' l'ultima versione -> VersioneAndataConTogli, ricordati_togli e ricordati_togli_json; cambia-scheda-persona non
  scrive l'elenco -> VersioneAndataConCambia e altre 7; togli-scheda-persona non lo scrive -> VersioneAndataConTogli e altre 5; i luoghi dei
  legami ricordati solo con `--tutte` -> LegameCancellatoConLUltimaVersione; mai -> LegameCancellatoConTutte, ...ConLUltimaVersione,
  ...ConTuttaLaStoria, Catena.DoveScendeLaParteBRicordato, Catena.DoveSaleLaParteBRicordato; la parte B non ricordata -> le due della catena;
  la parte B solo dove scende -> Catena.DoveSaleLaParteBRicordato; solo l'ultima voce della storia -> LegameCancellatoConTuttaLaStoria;
  calcola_lettura non copia l'elenco -> VersioneAndataConLaLettura; merge_person_cards non lo porta -> VersioneAndataConLaLettura; stato_di
  non lo porta -> UnAltroComandoLasciaLElenco, CodiciStraniNellElenco, PuntoToltoInUnLuogoRicordato; il documento non lo scrive -> 14 prove;
  il lettore non lo legge -> 13 prove; scritto ma non letto da LegameSensibile -> 14 prove (anche le due della catena); il codice tolto
  quando il luogo torna -> UnLuogoRicordatoCheTorna, SostituitaDueVolte, CodiciStraniNellElenco; un codice cancellato da luoghi.json che fa
  fallire LegameSensibile o la lettura -> CodiciStraniNellElenco; l'uscita con l'indirizzo (testo dei comandi, testo della lettura, JSON) ->
  VersioneAndataConCambia e ricordati_togli, VersioneAndataConLaLettura e ricordati_lettura, ricordati_togli_json; D3: un luogo pubblico o un
  ricovero dell'elenco legati -> CodiciStraniNellElenco (due sabotaggi); `luogo.ricordato` sempre falso e la riga del punto persa ->
  PuntoToltoInUnLuogoRicordato; anche i luoghi pubblici ricordati -> SostituitaDueVolte, LegameCancellato... (3), VersioneAndataConLaLettura;
  la versione 6 dello schema che ammette l'elenco -> FileDellaVersione6ConLElenco.
  **Punto 3** (le prove di ogni regola da sola e i documenti). Ogni regola che lega un luogo privato porta a porta ha una prova dove lega
  SOLO lei (regola -> prova): la casa della persona -> LuoghiSchedeUtente.SoloLaCasaDellaPersona (nuova); il punto della persona ->
  LuoghiSchedeUtente.SoloIlPuntoDellaPersona (nuova); il legame A -> Legami.LuogoPortaAPortaDelLegameLegato (dopo il `--togli` del punto);
  la parte B dove scende -> Catena.CentroPrivatoDellaParteBLegato; la parte B dove sale -> Catena.LuogoPrivatoDoveSaleLaParteBLegato (tutte e
  due con il lato della versione portato su L-CENTRO); la versione presente -> LuoghiSchedeUtente.IlSoloLuogoDellaVersione (e
  ArrivoDellaVersioneLegato, PartenzaDellaVersioneLegata); la versione andata -> LuoghiSchedeUtente.VersioneAndataConCambia; il legame
  cancellato con la scheda -> LuoghiSchedeUtente.LegameCancellatoConTutte e LegameCancellatoConLUltimaVersione (la parte B:
  Catena.DoveScendeLaParteBRicordato e DoveSaleLaParteBRicordato). La cassaforte: Unione.LuoghiDelleSchedeUtenteNellaCassaforte (nuova; con
  `porta_a_porta_sensibile` falso e vero, nessun luogo sensibile): l'indirizzo di PAP-343 tra i legati con la versione presente e dopo che
  se n'e' andata (luoghi ricordati); chi apre solo i dati personali, o solo i particolari, non lo riceve; l'elenco resta nel file normale,
  uguale; il caso di controllo (senza scheda utente) tra i personali. Documenti: docs/sicurezza.md (rischi che restano), docs/cassaforte.md,
  docs/comandi.md, DECISIONI.md; docs/formato-dati.md gia' nel punto 2. **Sabotaggi del punto 3** (5, tutti presi): le case delle persone
  non legate -> SoloLaCasaDellaPersona; i punti non legati -> SoloIlPuntoDellaPersona; i luoghi delle versioni non legati ->
  LuoghiDelleSchedeUtenteNellaCassaforte e 8 prove di LuoghiSchedeUtente; i luoghi ricordati non legati -> LuoghiDelleSchedeUtenteNellaCassaforte
  e 12 prove di LuoghiSchedeUtente; l'elenco marcato personale nello schema (finirebbe nella cassaforte) ->
  LuoghiDelleSchedeUtenteNellaCassaforte.
- **2026-12-13 - K-041 - Attesa massima al trasbordo** (ramo claude/modest-hopper-yqkfzl, proposta "K-041: attesa massima al trasbordo").
  Prima del codice le domande e le proposte per l'arbitro (K-041-domande-per-l-arbitro.md: P1-P8, D1-D3).
  **Punto 0** (le prove che mancavano al K-040 e all'uscita di `kzero legami-persona`; il codice era gia' giusto, nessuna riga del programma
  cambia). In tests/test_luoghi_schede_utente.cpp, con l'elenco dei luoghi ricordati gia' scritto (la casa degli zii PAP-902, inventata,
  ricordata da `cambia-scheda-persona`): `LetturaConLElencoGiaScritto` (la rilettura del file che toglie la versione dei nonni PAP-901: dopo
  la lettura l'elenco ha tutti e due i codici, in ordine di codice, e tutti e due i luoghi sono legati, l'indirizzo solo nella sezione dei
  legati della cassaforte; lo stesso file un'altra volta non toglie niente e lascia l'elenco intero) e `LeUsciteDiconoSoloILuoghiDelComando`
  (`togli-scheda-persona`, testo e JSON scheda_persona, e la lettura, testo e JSON lettura_schede_persona, dicono solo i luoghi ricordati da
  quel comando). In tests/test_catena.cpp, nel JSON di `kzero legami-persona` con la catena: `LegamiPersonaLaVarianteDellOraSullaSchedaB`
  (K-CTR-245 variante 2 all'andata, 3 al ritorno) e `LegamiPersonaLaVarianteDellaFinestraSullaSchedaB` (K-CTR-220 variante 4 senza deroga,
  variante 5 con la deroga scaduta, solo con i dati particolari: senza, la deroga "riservata" e nessun avviso). **Sabotaggi** (ognuno
  ricompilato e provato da solo, poi il file rimesso com'era; 8, tutti presi): la lettura che salva solo i luoghi ricordati da lei ->
  LetturaConLElencoGiaScritto (e LeUscite...); `togli-scheda-persona` con tutto l'elenco nell'uscita -> LeUsciteDiconoSoloILuoghiDelComando;
  il JSON della lettura con tutto l'elenco -> LeUscite...; il testo della lettura con tutto l'elenco -> LeUscite... e LetturaConLElenco...;
  la variante dell'ora senza il +2 della scheda B -> LegamiPersonaLaVarianteDellOraSullaSchedaB; la finestra con la variante 2 al posto della
  4 e con la 3 al posto della 5 -> LegamiPersonaLaVarianteDellaFinestraSullaSchedaB; la deroga mostrata senza i dati particolari -> la stessa.
  Prove: da 1902 a 1906.
  Risposte dell'arbitro: D1, D2 e D3 tutte A; P1-P8 accettate (in piu', nelle prove della funzione di P1: attesa negativa = nessun limite
  superato; i due limiti uguali e superati = la variante del committente).
  **Punto 1** (i dati). Il limite del committente: il parametro `attesa_massima_trasbordo_minuti` del regolamento, forma `valore` con la fonte
  come gli altri, in regolamenti.json versione 7 (docs/schema/regolamenti.v7.schema.json; le versioni 1-6 si leggono come prima, il parametro
  in una versione di prima e' fermato dallo schema); nel nucleo `Regulation::max_transfer_wait_min`. Il limite della ditta: il campo
  facoltativo `attesa_massima_trasbordo_minuti` dell'azienda (intero da 0 a 1440, allo stesso livello di `finestre_centri`, il perche' nella
  `nota` dell'azienda: D1), in aziende.json versione 6 (docs/schema/aziende.v6.schema.json; le versioni 1-5 come prima); nel nucleo
  `CompanySettings::max_transfer_wait_min`. Tutti e due dati comuni. Le versioni ammesse in src/api/formato_dati.cpp; docs/formato-dati.md (le
  due tabelle). esempi/demo e esempi/demo-numeri non cambiano. Semi nuovi del fuzzing: tests/fuzz/semi/pacchetto-regolamenti.json/
  seme-regolamenti-v7.json (il regolamento del demo con il limite in R-INV) e pacchetto-aziende.json/seme-aziende-v6.json (detti nel commento
  di tests/fuzz/fuzz.sh). Prove nuove in tests/test_attesa_trasbordo.cpp (il regolamento inventato R-ATT e' una copia di R-TN con il limite:
  R-TN non ha nessun limite e non si cambia; aziende.json con BETA prima di ALFA): IlLimiteDelCommittenteNelRegolamento,
  IlLimiteDelCommittenteSoloDallaVersione7, IlLimiteDellaDittaInAziende, ISemiDelFuzzingSiLeggono. **Sabotaggi** (8, tutti presi): il
  parametro non letto -> IlLimiteDelCommittenteNelRegolamento e ISemi...; il campo della ditta non letto -> IlLimiteDellaDittaInAziende e
  ISemi...; la versione 7 dei regolamenti non ammessa -> IlLimiteDelCommittente... (e le altre); la versione 6 delle aziende non ammessa ->
  IlLimiteDellaDitta... e ISemi...; il campo della prima azienda dato a tutte -> IlLimiteDellaDittaInAziende; lo schema della ditta senza il
  massimo 1440 -> la stessa; lo schema dei regolamenti 6 con il parametro -> IlLimiteDelCommittenteSoloDallaVersione7; lo schema delle aziende
  5 con il campo -> IlLimiteDellaDittaInAziende. Prove: da 1906 a 1910.
  **Punto 2** (l'avviso K-CTR-248, comune). Nel nucleo (src/nucleo/legami_persona.cpp): `transfer_wait_limits` (i due massimi dal contratto
  della scheda utente: il regolamento del contratto e l'azienda del contratto, mai le schede A o B) e `transfer_wait_over` (oltre =
  strettamente maggiore; prima il committente, poi la ditta; l'attesa negativa non supera niente). In `check_person_link_days`, negli stessi
  giorni e con le stesse regole di K-CTR-246 (solo con la parte B che vale; mai con l'altra ditta; mai con l'attesa negativa, che resta
  K-CTR-246 da sola), raggruppato come K-CTR-246 piu' il massimo superato: variante 0 andata / 1 ritorno oltre il massimo del committente (con
  il regolamento e la fonte), 2 / 3 oltre il solo massimo della ditta (con l'azienda); tutti e due superati: solo la variante del committente.
  Il catalogo (src/api/controlli_catalogo.cpp) con il rimedio. Esce in `kzero controlla`, nei problemi dei comandi che scrivono e in `kzero
  confronta-schede --scheda <scheda A>` (mai con la B). `kzero legami-persona` passa alla versione 6 di legami_persona
  (docs/schema/legami_persona.v6.schema.json; la 5 ritirata): nella catena, dopo l'attesa, `limite_committente` {minuti, regolamento, fonte} e
  `limite_ditta` {minuti, azienda} (minuti null = nessuno; l'oggetto intero null solo con l'altra ditta e con la parte B che non vale),
  `avviso` con K-CTR-246 o K-CTR-248; nel testo, dopo l'attesa, "oltre il massimo del committente|della ditta (avviso K-CTR-248)" e i due
  massimi. Prove nuove in tests/test_attesa_trasbordo.cpp (10: QualeMassimoESuperato, OltreIlMassimoDellaDitta, OltreIlMassimoDelCommittente,
  UgualeAlMassimoNessunAvviso, AttesaNegativaSoloK246, IlMassimoDellAziendaDelContratto, IlRegolamentoDelContrattoDellaSchedaUtente,
  NessunAvvisoConLAltraDittaOLaParteBCheNonVale, DoveEsceLAvviso, LegamiPersonaConIMassimi), con sette schede B inventate in
  tests/esempi/k041-attesa (attese 10, 11, 12, 14 all'andata; 4, 11, 14 al ritorno), e 8 prove del programma (`programma.attesa_*`, sul
  pacchetto chiuso preparato da tests/programma/prepara_k041.cmake: la copia "ditta" con ALFA 10 e la copia "regolamento" con R-ATT 12); le
  uscite di legami-persona nelle prove del K-038 e del K-039 con i due massimi; K-CTR-248 in Controlli.catalogo_coperto. **Sabotaggi** (ognuno
  ricompilato e provato da solo, poi il file rimesso com'era; 21, tutti presi): uguale al massimo segnalato (committente) ->
  QualeMassimoESuperato e UgualeAlMassimoNessunAvviso; uguale al massimo segnalato (ditta) -> OltreIlMassimoDellaDitta, QualeMassimo... e
  UgualeAlMassimo...; il confronto al contrario -> 9 prove; il committente ignorato -> 6 prove tra cui OltreIlMassimoDelCommittente; la ditta
  ignorata -> 6 prove tra cui OltreIlMassimoDellaDitta; l'attesa senza il segno -> AttesaNegativaSoloK246; la ditta guardata solo senza il
  massimo del committente -> OltreIlMassimoDelCommittente, QualeMassimo... e LegamiPersonaConIMassimi; la ditta prima del committente -> 5
  prove tra cui OltreIlMassimoDelCommittente; il massimo piu' largo della ditta che allarga -> OltreIlMassimoDelCommittente e QualeMassimo...;
  il ritorno come l'andata nell'attesa del messaggio -> OltreIlMassimoDelCommittente e OltreIlMassimoDellaDitta; nella variante -> le stesse;
  nella variante del JSON di legami-persona -> LegamiPersonaConIMassimi; il massimo di un'altra azienda (BETA) ->
  IlMassimoDellAziendaDelContratto (e 4 altre); il regolamento del contratto della scheda A -> IlRegolamentoDelContrattoDellaSchedaUtente;
  della scheda B -> la stessa; K-CTR-248 perso in confronta-schede -> DoveEsceLAvviso; perso nei problemi dei comandi che scrivono ->
  DoveEsceLAvviso; il JSON senza il massimo del committente -> LegamiPersonaConIMassimi; senza quello della ditta -> la stessa; i massimi non
  null con l'altra ditta e con la parte B che non vale -> la stessa; il testo di legami-persona senza i massimi -> la stessa. Senza sabotaggio
  possibile: nessun avviso con l'altra ditta e nei giorni in cui la parte B non vale (in quei giorni non c'e' nessuna attesa:
  NessunAvvisoConLAltraDittaOLaParteBCheNonVale lo prova).
  **Punto 3** (documenti). D3: verificato sul programma, con la scheda A e con la scheda B, dove escono gli avvisi sull'ora della scheda
  legata (K-CTR-219 varianti 2-3, K-CTR-220 varianti 2-5, K-CTR-245: in `kzero controlla` e nei problemi dei comandi che scrivono, mai in
  `kzero confronta-schede`; K-CTR-246 e K-CTR-248: anche in `kzero confronta-schede --scheda <scheda A>`, mai con la B); corrette le frasi
  sbagliate ("Solo in kzero controlla") in docs/controlli.md e docs/formato-dati.md. docs/controlli.md (K-CTR-248, il paragrafo sull'attesa
  massima, i quattro testi del parametro nuovo nella tabella dei testi liberi), docs/formato-dati.md (l'attesa con i due massimi, l'uscita
  versione 6), docs/comandi.md, docs/sicurezza.md (tutto comune, nessun rischio nuovo), DECISIONI.md (cinque scelte), i limiti qui sotto.
  Prove: da 1910 a 1931.
- **2026-12-14 - K-042 - La persona della catena sulla scheda B nei posti e nel confronto** (ramo claude/loving-gauss-fccahb, proposta
  "K-042: persona della catena nei posti"). Prima del codice le domande e le proposte per l'arbitro (K-042-domande-per-l-arbitro.md: P1-P9,
  D1-D3); risposte dell'arbitro: D1, D2 e D3 tutte A, P1-P9 approvate, con le aggiunte (il ciclo delle fonti che salta l'A ridotta a 0, il
  caso 16, i limiti e le idee qui sotto).
  **Punto 1** (un solo commit: la persona sulla B e la regola contro il doppio insieme). Nel nucleo `linked_on_board` (legami_persona.cpp)
  da' insieme le corse delle persone legate e le catene di ogni giorno (`LinkedChain`: la A e la sua riga, la B e la sua riga, l'attesa,
  l'altra ditta); `linked_rides` ne prende le corse. Con la parte B che vale (anche nei giorni da decidere e bloccati, anche con K-CTR-246) la
  persona e' sulla B dalla riga dove sale a quella dove scende (all'andata dal trasbordo al centro, al ritorno dal centro al trasbordo), una
  volta per persona e per tratto; mai con l'altra ditta, mai con la parte B che non vale o con il legame da completare. Nei posti
  (posti.cpp, `coincidenze`) la regola dell'arbitro: per ogni A gli "arrivano" meno le persone (non le schede persona) con la catena completa
  che scendono da quella A alla riga che la coincidenza conta (al ritorno: salgono), mai sotto zero per ogni A; su ogni B scelta i "contati"
  meno tutte le persone che salgono (al ritorno: scendono) su quella versione a quella riga dal loro legame, da qualunque A e con qualunque
  attesa, mai sotto zero; con K-CTR-246 la catena non e' completa per la coincidenza, tranne quando la coincidenza sceglie proprio la B della
  persona (caso 11c). Il ciclo delle fonti salta un'A ridotta a 0 e non si ferma. K-CTR-200 (catalogo): nelle varianti 0 e 1 i numeri come
  scritti piu' "di cui N contate dal loro legame" (sugli arrivi e sui contati, D1); la variante 2 con il numero ridotto, e a 0 nessun avviso.
  Il confronto (`kzero confronta-schede --scheda <la B>`) conta la persona sulla B dalle stesse corse. Dati inventati nuovi:
  tests/esempi/k042-posti (schede al Ponte di Sorgenta alle 06:xx e alle 18:xx, e le due dell'infanzia del caso del supervisore alle 08:25 e
  alle 16:00, piu' il caso 4 e l'altra ditta alle 06:30 e alle 08:05). Prove: tests/test_posti_catena.cpp (23, PostiCatena.*: i casi 1-16,
  11b, 11c, 12b della tabella dell'arbitro, il plurale del "di cui", il ritorno, `kzero controlla`, il confronto, la carrozzina, uguali per
  ogni utente) e sul programma (tests/programma/prepara_k042.cmake, `programma.posti_catena_*`: il caso del supervisore andata e ritorno,
  posti e confronto; il caso 2 sulla copia "catena" del K-038; il caso 4 in testo e JSON; l'altra ditta); nessuna prova di prima cambia
  esito. Prove: da 1931 a 1964.
  Sabotaggi: 31 sulle prove del nucleo e 6 su quelle del programma, ognuno preso da almeno una prova (l'elenco nel resoconto per l'arbitro).
  Risultati che cambiano (il programma di main e quello del ramo sugli stessi 57 pacchetti delle prove): solo i 10 con una catena A -> B;
  nessun errore nuovo e nessun avviso tolto. Il mercoledi' della copia "catena" del K-038 nascono K-CTR-200 e K-CTR-195 grave sulla 4000964
  (D2 = A, il caso 16, piu' l'auto da 4 posti comune a tutte le schede delle prove del K-038); nel pacchetto "altra ditta" del K-042 un posto
  libero in piu' nei giorni della persona (prima la coincidenza la metteva per sbaglio sulla nostra B). Documenti (punto 2):
  docs/formato-dati.md ("Posti e confronto con la catena", la regola contro il doppio), docs/controlli.md (K-CTR-181, 182, 199, 200),
  docs/comandi.md, DECISIONI.md (cinque scelte, con D1-D3 dell'arbitro), i limiti e l'idea qui sotto; nessuno schema cambia.
- **2026-12-14 - K-043 - Il numero dei disabili della scheda servizio contro le schede utente legate** (ramo claude/quirky-noether-0hzr64,
  proposta "K-043: numero dei disabili"). Prima del codice le domande e le proposte per l'arbitro (K-043-domande-per-l-arbitro.md: P1-P5,
  D1-D6), con la verifica del punto 0 b fatta con il programma (K-CTR-199 senza --includi-dati-particolari in posti-liberi, limite-posti,
  scelta-giro e lega-scheda-ditta).
  **Punto 0 a** (la prova che mancava al K-042): PostiCatena.X5AttesaZero in tests/test_posti_catena.cpp, l'attesa 0 (la B della persona al
  trasbordo alla stessa ora della A, 06:21) con la coincidenza del K-028 che sceglie un'altra B' (quella che va alla scuola della A): la B
  0 | 1 | 1 con la persona, la B' 0 | 0 | 0 senza persone in piu', nessun K-CTR-200. Le righe dei casi possono cambiare anche l'ora (`Numeri`).
  Sabotaggio `wait > 0` in `LinkedChain::complete_for_coincidence`: K-CTR-200 sulla B' con 1 persona e la B' a 1 (preso). Prove: da 1964 a
  1965.
  **Punto 0 b** (i problemi sui dati particolari nelle uscite dei posti e delle schede della ditta; D1 ... D6 = A, P1 con il cambio
  dell'arbitro): una funzione sola nell'API, `problemi_mostrati` (src/api/problemi_mostrati.hpp/.cpp), con la regola di kzero controlla, che ora
  la usa anche lui (controllo.cpp: i problemi possibili dei turni del K-017 e il controllo di coerenza restano prima del filtro; gli errori del
  piano tra i riservati come prima), e con lui giornata, ore e dimostrazione; poi posti-liberi, limite-posti, scelta-giro e le scritture delle
  schede della ditta. In testo la riga "Problemi sui dati particolari (salute), non elencati uno per uno: ..." e la riga fissa "Non verificato
  (servono i dati ...): ... I loro risultati non sono tra i problemi."; in JSON `problemi_riservati` {errori, avvisi} e `non_verificato` (nuove
  versioni: posti_liberi 4, decisione_giro 2, scheda_ditta 2). I controlli dichiarati per comando stanno accanto alle funzioni che li producono
  (`kSeatsReportChecks` e `kGiriDataChecks` in src/nucleo/posti.hpp, `kCompanyCardChecks` in src/nucleo/schede_ditta.hpp; posti-liberi aggiunge
  K-CTR-171 in comando_posti.cpp). La protezione e' alla compilazione, non una prova: dove nascono i problemi (`Posti::add`, `ControlliGiri::add`
  in posti.cpp, `add` in schede_ditta.cpp) il controllo e' un parametro del modello e uno `static_assert` vuole che sia nell'elenco: un controllo
  fuori dall'elenco non compila. Copre ogni controllo del codice, non solo quelli che le prove fanno nascere (il limite della prova proposta
  dall'arbitro). Il limite che resta: K-CTR-171 entra in posti-liberi da un filtro scritto a mano (`problemi_del_resoconto`, solo
  CardEscortMissing), e un problema di un controllo non dichiarato (se un giorno qualcuno aggira il modello) si mostra lo stesso con le regole
  del catalogo, senza la riga "non verificato".
  Cambia per chi non ha il permesso dei dati particolari (accettato dall'arbitro, DECISIONI.md): in posti-liberi K-CTR-171 e K-CTR-199 vanno
  nella riga "non verificato", anche la variante 0 di K-CTR-171, che prima si vedeva.
  Prove: tests/test_problemi_mostrati.cpp (5: K-CTR-199 contato senza l'opzione e mostrato con l'opzione, anche in JSON; K-CTR-171 nella
  variante particolare, con il regolamento cambiato dalla prova; la variante 0 senza il permesso, con nessun permesso e senza i soli
  particolari; la riga fissa anche senza problemi; gli elenchi dichiarati) e sul programma posti_liberi_particolari_mostrati,
  posti_limite_particolari_contati (con lo schema), _testo e _mostrati, ditta_particolari_contati, _contati_json (con lo schema) e _mostrati.
  Cambiate (il perche': K-CTR-199 si conta soltanto): posti_liberi (la riga dei problemi contati al posto di K-CTR-199) e posti_liberi_json
  (`problemi_riservati` {0, 1}, `non_verificato` []). Nessuna prova di controlla, giornata, ore e dimostrazione cambia: le 1965 prove di prima
  tutte verdi con il codice nuovo. Prove: da 1965 a 1979.
  Sabotaggi (caso -> prove che lo prendono): posti-liberi che mostra tutti i problemi (la regola di prima) -> 3 di test_problemi_mostrati,
  posti_liberi, posti_liberi_json; un problema non verificabile mostrato -> PostiLiberiK171Particolare e PostiLiberiK171Variante0SenzaPermesso;
  la riga "non verificato" ricavata dai problemi trovati -> anche NonVerificatoFissoPerComando; limite-posti e scelta-giro (stessa uscita) che
  mostrano i problemi particolari -> posti_limite_particolari_contati e _testo; le scritture della ditta che li mostrano ->
  ditta_particolari_contati e _contati_json; la funzione che non conta i problemi particolari (K-CTR-199, K-CTR-171 variante 2) -> 8 prove
  (posti-liberi, limite-posti, ditta); un controllo fuori elenco in compute_seats, nei dati di giri.json o in check_company_cards -> non
  compila (lo static_assert, con il suo messaggio).
  **Punto 1** (K-CTR-249, il numero dei disabili della scheda servizio contro le schede utente legate; P2-P4 dell'arbitro, P3 con i due
  cambi): una funzione del nucleo a parte, src/nucleo/numero_disabili.hpp/.cpp: `disabled_counts` (per ogni versione di scheda servizio,
  del committente o della ditta, i due conti TUTTE e INSIEME con il primo giorno in cui INSIEME e' raggiunto; i giorni sono quelli di
  `PointsCalendar::runs`, che comprende i conti delle schede della ditta, in cui e' in vigore almeno una versione di scheda utente dello stesso
  committente e della stessa azienda del contratto; le persone da `linked_on_board`, come nei posti), `disabled_count_problems` (le due
  varianti, un avviso per versione) e `check_disabled_count`, chiamata da check_package dopo check_seats (non dentro). Il controllo e'
  dichiarato in `kDisabledCountChecks` e il suo `add` ha lo `static_assert` del punto 0 b. Catalogo: K-CTR-249, avviso, rivela un dato
  particolare, richiede i dati particolari; docs/controlli.md (la riga e la tabella dei dati particolari).
  Prove: tests/test_numero_disabili.cpp (12, i conti e le varianti sul nucleo: un legame, nessun legame, 0 con una persona, non scritto,
  lunedi' e giovedi', fino a mercoledi' e da giovedi', fino a dicembre e da gennaio con due versioni, schede utente solo da gennaio,
  nessuna scheda utente dello stesso committente o della stessa azienda, la stessa persona con due schede, un avviso per versione, le schede
  della ditta) e sul programma (tests/programma/prepara_k043.cmake, schede inventate in tests/esempi/k043-disabili): numero_disabili_controlla
  (testo e JSON), _senza_opzione, _senza_permesso, _mista (la scheda dell'infanzia con una persona per il centro), _giorni, _settimana, _catena, _altra_ditta,
  _ditta, _senza_schede_utente e
  _non_in_limite_posti, _non_in_scelta_giro, _non_in_riepilogo, _non_nelle_scritture_della_ditta.
  Prove cambiate (il perche': K-CTR-249 richiede i dati particolari ed e' nell'elenco fisso "non verificato" di kzero controlla):
  schede24_controlla_personali e persone_controlla_solo_personali (l'elenco finisce con "K-CTR-242, K-CTR-249)").
  Nessun'altra prova cambia: nessuna prova di controlla, giornata, ore e dimostrazione cambia numero degli avvisi (i pacchetti di prova di
  prima non hanno schede con il numero scritto e schede utente legate insieme); Controlli.catalogo_coperto conta 249 controlli. Prove: da
  1979 a 2008 (12 del nucleo, 16 sul programma con la preparazione e lo schema, la prova del catalogo resta una).
  Sabotaggi (caso -> prove che lo prendono; fatti in una cartella di costruzione a parte, build-sab): INSIEME come TUTTE ->
  FinoAMercolediEDaGiovedi, FinoADicembreEDaGennaio, numero_disabili_settimana; INSIEME giorno per giorno sui soli giorni legati ->
  LunediEGiovedi, StessaPersonaUnaVolta; INSIEME per settimane -> LunediEGiovedi, FinoAMercolediEDaGiovedi, UnAvvisoPerVersione,
  numero_disabili_settimana; TUTTE giorno per giorno -> 4 del nucleo e numero_disabili_giorni; i giorni senza schede utente in vigore (primo
  anno d'uso) -> SchedeUtenteSoloDaGennaio; le schede utente di un altro committente o di un'altra azienda ->
  SenzaSchedeUtenteDelloStessoCommittenteEAzienda; nessuna scheda utente nel pacchetto, con N = 1 -> la stessa e
  numero_disabili_senza_schede_utente; "non scritto" letto come 0 -> NonScrittoNessunAvviso, numero_disabili_controlla, _senza_opzione,
  _catena; 0 letto come non scritto -> ZeroConUnaPersonaVariante1, numero_disabili_controlla, _controlla_json, _senza_opzione, _ditta; varianti
  0 e 1 scambiate -> 7 del nucleo, numero_disabili_controlla, _controlla_json, _ditta; la stessa persona contata due volte (per scheda
  utente) -> StessaPersonaUnaVolta; la persona della catena non contata sulla B -> numero_disabili_catena; la persona consegnata a
  un'altra ditta non contata sulla A -> numero_disabili_altra_ditta; i giorni senza i conti delle schede della ditta (la scheda del
  committente sostituita contata, la scheda della ditta non accettata confrontata: in `PointsCalendar::runs`, la sola regola) ->
  SchedeDellaDitta, numero_disabili_ditta; i conti per scheda invece che per versione -> SchedeUtenteSoloDaGennaio, UnAvvisoPerVersione; due
  avvisi per versione in controlla -> 7 del nucleo, numero_disabili_controlla_senza_opzione; l'avviso che rivela un dato comune (mostrato
  senza l'opzione) -> numero_disabili_controlla_senza_opzione; il controllo fatto senza il permesso dei dati particolari ->
  schede24_controlla_personali, persone_controlla_solo_personali, numero_disabili_controlla_senza_permesso; i conti solo dove il numero e'
  scritto (dipendono da N) -> NonScrittoNessunAvviso; K-CTR-249 dentro check_seats -> numero_disabili_non_in_limite_posti,
  _non_in_scelta_giro, _non_nelle_scritture_della_ditta, _controlla_senza_opzione; il parametro "scheda" che manca -> 7 del nucleo,
  numero_disabili_controlla, _controlla_json, _ditta. Il legame che non vale contato: la protezione e' una sola, in `linked_on_board` (le
  persone si prendono solo dai giorni in cui il legame vale), la stessa dei posti e del confronto, gia' presa dalle prove del K-034
  (Legami.*); numero_disabili.cpp non ha una seconda copia della regola. riepilogo-scheda non mostra nessun problema: la prova
  numero_disabili_non_in_riepilogo lo dice, ma non c'e' un sabotaggio che la prenda (dovrebbe aggiungere un'uscita dei problemi).
  **Punto 2** (kzero posti-liberi con il numero e i conti; P5 dell'arbitro con lo scostamento previsto "nei giorni della scheda"):
  src/api/comando_posti.cpp calcola i conti una volta per comando (`disabled_counts` sul periodo del pacchetto, con il calendario dei punti
  dello stesso pacchetto), aggiunge K-CTR-249 ai problemi del resoconto (`disabled_count_problems`, poi `problemi_mostrati` come gli altri) e
  ai controlli dichiarati di posti-liberi (riga "non verificato"); per ogni versione i campi `disabili_scritti`, `persone_schede_utente` e
  `persone_schede_utente_insieme` (docs/schema/posti_liberi.v4.schema.json, obbligatori) e la riga del testo (`riga_disabili`, la tabella P5).
  Prove nuove sul programma (sulle copie del punto 1): numero_disabili_posti_liberi (le quattro righe e i due avvisi), _senza_opzione,
  _json, _json_senza_opzione, _senza_permesso, _un_lunedi, _settimana, _settimana_json, _senza_schede_utente, _ditta, _catena;
  Legami.PostiEConfrontoUgualiPerOgniUtente
  esteso: TUTTE e INSIEME uguali per ogni utente e contati davvero (1 sulle due schede). Prove cambiate (il perche': K-CTR-249 e' tra i
  controlli dichiarati di posti-liberi, quindi nella riga fissa "non verificato"): ProblemiMostrati.PostiLiberiK171Particolare,
  PostiLiberiK171Variante0SenzaPermesso e NonVerificatoFissoPerComando (la riga e il JSON `non_verificato` finiscono con K-CTR-249).
  Nessun'altra prova cambia (giro completo: 2020 prove verdi prima di _settimana_json). Prove: da 2008 a 2022.
  Sabotaggi (caso -> prove che lo prendono; in build-sab): i conti sui giorni chiesti invece che su tutto il periodo del pacchetto ->
  numero_disabili_posti_liberi_un_lunedi, _settimana; il numero mostrato senza l'opzione, in JSON -> _json_senza_opzione, in testo ->
  _senza_opzione, _senza_permesso; "non scritto" (null) al posto di "riservato" senza l'opzione -> _json_senza_opzione; la parola "disabili"
  senza l'opzione -> _senza_opzione, _senza_permesso; la riga senza l'opzione che c'e' o no secondo N -> _senza_opzione, _senza_permesso;
  K-CTR-249 che non entra in posti-liberi -> numero_disabili_posti_liberi, _senza_opzione, _json, _json_senza_opzione, _ditta; K-CTR-249 non
  dichiarato (il controllo fatto senza il permesso) -> _senza_permesso (e le tre di test_problemi_mostrati sulla riga fissa); TUTTE e INSIEME
  solo per chi vede i dati particolari -> Legami.PostiEConfrontoUgualiPerOgniUtente, _json_senza_opzione; INSIEME scritto come TUTTE nel
  testo -> _settimana, nel JSON -> _settimana_json (prima non preso: le prove JSON avevano TUTTE e INSIEME uguali; la prova e' nata per
  questo); nessuna scheda utente detta "nessuna" persona -> _senza_schede_utente; nessuna persona detta "nessuna scheda utente" ->
  numero_disabili_posti_liberi, _ditta; "non scritto" detto 0 -> numero_disabili_posti_liberi.
- **2026-12-25 - K-044 - L'accesso ai luoghi: i limiti delle case e il mezzo della scheda che non passa** (ramo claude/k-044-accesso-luoghi,
  proposta "K-044: accesso ai luoghi"). Il modello di questa sessione e' diverso da quello del mandato: lo ha deciso il supervisore. Prima
  del codice le domande e le proposte per l'arbitro (K-044-domande-per-l-arbitro.md: F1-F5, D1-D5, P1-P12, idee I1-I2), con due richieste del
  mandato provate sul programma e non fattibili com'erano scritte (un utente senza permessi non esiste; `kzero esporta` vuole tutti e due i
  permessi: al loro posto le tre prove della D1). Risposte dell'arbitro: D1-D5 tutte A, P1-P12 accettate, F1-F5 confermate.
  **Punto 0** (X7 dell'arbitro): K-CTR-249 variante 0 con 0 persone dice "K-Zero non trova nessuna persona legata" (prima "trova nessuna
  persona legata"); con 1 o piu' persone il testo e' lo stesso di prima. Sabotaggio: il testo di prima (preso da
  NumeroDisabili.SenzaLegameVariante0 e da programma.numero_disabili_controlla, _ditta e _posti_liberi).
  **Punto 1** (i dati, luoghi.json versione 4, docs/schema/luoghi.v4.schema.json): i limiti di accesso anche sui luoghi privati, senza note e
  tutti comuni (restano nel file normale di un pacchetto chiuso); la causa di ogni divieto e di ogni misura, da un elenco fisso; i limiti a
  periodo (`limiti_a_periodo`), con date precise o ripetuti ogni anno, anche a cavallo di capodanno. Nel nucleo `AccessCause`, `AccessPeriod` e
  `PeriodLimits` (src/nucleo/domain_models.hpp). I mezzi dei divieti nuovi: K-CTR-010; un periodo con date precise rovesciato: K-CTR-012. Le
  versioni 1, 2 e 3 si leggono ancora. I comandi del K-033 e la lettura delle schede non hanno avuto bisogno di codice nuovo (F5): le prove
  dicono che la versione 4 e i limiti restano. In `massa_t` ora c'e' scritto quale massa e' (a pieno carico, libretto F.2): solo la descrizione.
  `kzero descrivi`: una riga nuova tra gli schemi (luoghi versione 4), le versioni di luoghi.json (1, 2, 3, 4) e la sua descrizione. Prove:
  tests/test_limiti_luoghi.cpp, tests/programma/limiti_cassaforte.cmake, tests/esempi/luoghi_v4_limiti.json, il seme del fuzzing.
  **Punto 2** (il controllo, K-CTR-250, avviso comune, quattro varianti): il mezzo di ogni versione di scheda servizio contro i limiti dei luoghi
  delle sue righe, giorno per giorno (src/nucleo/limiti_luoghi.hpp e .cpp, `check_access_limits`, `kAccessChecks`); solo in `kzero controlla`. In
  posti.hpp `vehicle_available_to`, la regola "dell'azienda o in prestito in tutti quei giorni", ora usata anche da `bigger_vehicles` (nessun
  cambio di risultato). Prove: MezziNeiLuoghi in tests/test_limiti_luoghi.cpp, ProblemiMostrati.AccessoAiLuoghiPerOgniUtente,
  tests/programma/prepara_k044.cmake con i dati di tests/esempi/k044-accesso (i limiti scritti con esporta, modifica e richiudi) e le prove
  programma.accesso_*.
  **Sabotaggi** (in una copia a parte, un interruttore per volta), tutti presi tranne uno. Punto 1: la nota nei limiti privati, "altro" senza nota
  (SchemaNoteECause); il 31 aprile (SchemaPeriodi); i limiti privati nella cassaforte (LimitiComuniNelPacchettoChiuso e
  cassaforte.limiti_dei_luoghi_privati); il periodo a cavallo di capodanno vuoto, sempre valido, con date di un altro anno, senza il primo o
  l'ultimo giorno (GiorniDelPeriodo); i limiti privati non letti, le cause scambiate (Lettura); un divieto a periodo o privato con un mezzo che non
  c'e', un periodo rovesciato (RiferimentiEPeriodiRovesciati); la versione abbassata o i limiti persi (ComandiDellaCasaConservanoVersioneELimiti,
  LetturaDelleSchedeConservaVersioneELimiti). Punto 2: i divieti (Divieti), ogni misura e il confronto (OgniMisura), la misura che manca
  (MisuraMancante), i periodi e la piu' bassa (Periodi, StessaMisuraSempreEAPeriodo), il raggruppamento finale
  (GruppiDopoIlRaggruppamentoFinale, programma.accesso_periodi), le scelte (SceltaSulSuoGiro, SceltaSenzaMezzo, SceltaNeiSuoiGiorni,
  StatiDelMezzoENumeroDeiGiri, programma.accesso_misura_e_scelte), la riga di confine (RigaDiConfine), la scheda della ditta (SchedaDellaDitta),
  i mezzi che passano (MezziChePassano), i luoghi privati, il consiglio e le note (LuoghiPrivatiETesti), l'avviso e il nome della casa per ogni
  utente (ProblemiMostrati.AccessoAiLuoghiPerOgniUtente, programma.accesso_solo_*, accesso_nome_della_casa_*), K-CTR-250 negli altri comandi
  (programma.accesso_non_*). Non puo' cambiare il risultato (F4): il mezzo dell'avviso tra quelli che passano; in ogni giorno del gruppo ha un
  limite non rispettato o non verificabile, quindi e' gia' fuori.
  **Cosa cambia nelle uscite di oggi** (F3): il limite di F-MONTEBRINO del demo (altezza massima 3,2 m) c'era gia', e nei pacchetti di prova del
  K-028 e in quelli costruiti sopra due schede ci passano con mezzi senza misure: due avvisi "non verificabile" in piu', SCH-4000911-1 con
  ALFA-17 e SCH-4000915-1 con ALFA-03 (tre o quattro nelle copie con una scheda della ditta che conta). Il limite resta. Nessuna prova di
  oggi confrontava quel numero: ne cambia il risultato una sola, Controlli.catalogo_coperto (i controlli del catalogo sono 250, prima 249).
  `kzero giornata` e `ore` cambiano solo nel numero degli avvisi (sulla base del K-034: 251, prima 249); `kzero dimostrazione` non cambia, perche'
  il suo pacchetto e quelli di `esempi/` non hanno schede servizio; `kzero descrivi` ha in piu' K-CTR-250 nell'elenco dei controlli.
  **Punto 3**: DECISIONI.md, docs/formato-dati.md ("I limiti di accesso"), docs/controlli.md (K-CTR-250 e "Non sono in questo catalogo"),
  docs/sicurezza.md (il rischio che resta), docs/comandi.md, questo diario (limiti e idee).
  **Correzione prima dell'unione** (2026-12-26, difetto trovato dall'arbitro): il confronto era sulla categoria uguale, quindi un divieto M2 non
  fermava un M3. Con il divieto M2 su F-VALFONDA-PIAZZA, SCH-4000917-1 (ALFA-05, M3) non dava nessun avviso, e ALFA-05 era tra i mezzi che passano
  per PAP-341, PAP-343 e F-CASTELROVO-ALTO. Regola del supervisore: M2 vale anche per M3; M1 solo per M1; M3 solo per M3. Nel codice
  `category_ban_covers`, usata dall'avviso e dai mezzi che passano; in `LimitNotMet` le categorie scritte che valgono per il mezzo sono un insieme, e
  un M3 con i divieti M2 e M3 ha una riga sola. Le prove di prima non lo prendevano perche' davano per giusto ALFA-05 tra i mezzi che passano: ora
  programma.accesso_case dice "ALFA-04". Prove nuove: MezziNeiLuoghi.CategoriaPiuGrande (tutte le nove coppie di categorie, l'avviso e i mezzi
  proposti), MezziNeiLuoghi.DivietiM2EM3Insieme, programma.accesso_categorie (la copia "categorie" di prepara_k044.cmake, con i limiti di
  limiti-categorie.json); il testo in MezziNeiLuoghi.LuoghiPrivatiETesti. Cambia anche MezziNeiLuoghi.SceltaSulSuoGiro, che ha i
  due divieti insieme: la riga dell'M3 ora ha le categorie M2 e M3.
  Sabotaggi, tutti presi: la regola tolta (CategoriaPiuGrande, DivietiM2EM3Insieme, programma.accesso_categorie e accesso_case); tolta solo dai mezzi
  che passano (CategoriaPiuGrande, accesso_case) o solo dall'avviso (CategoriaPiuGrande, accesso_categorie); M1 valido per i mezzi piu' grandi e M3
  valido per un M2 (CategoriaPiuGrande, accesso_categorie); due righe per l'M3, le cause di un divieto perse (DivietiM2EM3Insieme,
  accesso_categorie); il testo senza "vale anche per i mezzi piu' grandi" o con la categoria del mezzo al posto di quella scritta
  (CategoriaPiuGrande, accesso_categorie).
- **2026-12-27 - K-045 - Le linee: il registro e i comandi di base** (ramo claude/k045-linee, proposta "K-045: le linee"). Prima del codice le
  domande e le proposte per l'arbitro (K-045-domande-per-l-arbitro.md: D1-D5, P1-P18, idee I1-I2), con quattro punti del mandato che non
  tornavano, provati sul programma. Risposte: D1-D5 tutte A, P1-P18 accettate con delle aggiunte.
  **Punto 1** (i dati, linee.json versione 1, docs/schema/linee.v1.schema.json): lotti, linee affidate e corse di linea con le loro versioni; nel
  nucleo `LineRegister` (src/nucleo/domain_models.hpp) e le regole in src/nucleo/linee.hpp e .cpp (i pezzi, il contenuto che torna, i giorni, i km, i
  controlli); nell'API gli elementi (src/api/linee_scrittura.hpp e .cpp): si scrivono solo quelli che cambiano, e quello che il registro non
  conosce resta. K-CTR-015 non guarda i calendari del registro. I pezzi delle righe "campo: valore" sono ora in comune tra le schede della ditta e
  le linee (src/nucleo/righe_campi.hpp), senza cambi di risultato.
  **Punto 2** (i comandi, src/api/comando_linee.cpp): lotto-linee, nuova-linea, nuova-corsa-linea, cambia-corsa-linea, correggi-corsa-linea,
  correggi-linea, fine-linee, togli-linea, togli-corsa-linea e l'elenco kzero linee (uscite linea ed elenco_linee, versione 1; errori K-ERR-076,
  077 e 078). Un cambio da una data non tocca mai i giorni prima; una regola sola rida' le fini tagliate; i turni non cambiano, l'uscita dice cosa
  aggiungere e dove; gli errori di kzero controlla si confrontano prima e dopo: uno nuovo nei dati ferma "correggi" e "togli", uno degli orari di
  lavoro si dice e basta. Diverso dalla proposta P2: la fine tagliata di una linea sta sulla versione (`al_prima_della_fine`), non in un elenco
  sulla linea, cosi' segue la versione che la eredita (P12). L'ingresso standard di questi comandi arriva a 200 righe (gli altri 64).
  **Punto 3** (i controlli e i documenti): K-CTR-251 (un elemento cambiato a mano, avviso), 252 (versione senza giorni), 253 (fuori dalle date del
  contratto) e 254 (registro che non torna, errore), un problema solo per fatto; cassaforte (esporta, chiudi e richiudi tengono linee.json), uscite
  delle schede, dei posti, dei punti e dei legami identiche con e senza linee, fuzzing (linee.json e le righe dei comandi, `linee-campi`),
  documenti. Prove: tests/test_linee.cpp, test_linee_comandi.cpp, test_linee_controlli.cpp e le prove `linee_*` sul programma.
  Prove: da 2068 a 2157. Di quelle di prima cambia solo Controlli.catalogo_coperto (i controlli nel catalogo da 250 a 254). Le prove hanno trovato
  due avvisi K-CTR-251 in piu' sullo stesso fatto di un K-CTR-254 (una linea sconosciuta in una versione; un lotto di un altro contratto): tolti.
  Sabotaggi su copie separate, mai sul ramo; l'elenco caso -> prova e' nel resoconto per l'arbitro.
- **2026-12-28 - K-045, correzioni dell'arbitro** (stesso ramo e stessa proposta). Ogni difetto prima con una prova rossa, poi corretto.
  **1. Riservatezza**: gli errori nuovi, gli avvisi e l'errore del registro si scrivevano con tutte le classi accese, anche senza opzioni (nome,
  assenza e regole degli orari di una persona). Adesso le uscite passano da `problemi_mostrati` con le opzioni del comando, e un errore riservato si
  conta e ferma come gli altri (uscita linea versione 1 con `problemi_riservati` e `non_verificato`); i rifiuti dicono solo codici, anche con le
  opzioni (`problemi_di_un_rifiuto`). Trovato con la prova: con `--scrivi` e le opzioni la voce del registro degli accessi diceva "mostrate:
  nessuna"; adesso dice quello che si e' visto (`elenco::scrivi` e `accesso::cambia` ricevono le classi dal comando; per gli altri comandi niente
  cambia). **2. La traccia della fine** vale solo insieme alla linea che l'ha messa (`traccia_con_la_sua_linea`, con cambia, correggi, fine e
  annullamento; con piu' linee conta quella che finisce per prima). **3. Anello**: il consiglio sul turno segue il passaggio del pezzo
  (`stesso_passaggio`); se non si riconosce con certezza lo dice, senza un'ora. **4. Rifiuti**: numero, ora e luogo della fermata sono delle fermate
  nuove. **5. Prove che mancavano** (il programma era giusto): il confine tra due linee che si ripete, le correzioni non ereditate.
  Prove: tests/test_linee_riservatezza.cpp, altre 7 in test_linee_comandi.cpp e `programma.linee_riservatezza`; quelle dei comandi girano ora senza
  opzioni, come nell'uso di ogni giorno (una, UnErroreDelPianoNonFermaCorreggi, le accende per leggere un errore che dipende dal tipo del
  servizio). Da 2157 a 2170. Decisioni dell'arbitro: P14 accettata; il difetto
  delle 47:59 va nel K-046; il comando per i turni (I1) viene subito dopo il K-046.
- **2026-12-28 - K-046 - Le linee: i cambi temporanei** (proposta "K-046: i cambi temporanei delle linee"). Prima del codice le domande e le proposte per
  l'arbitro (K-046-domande-per-l-arbitro.md, versione 2: D1-D7, P1-P9, le precisazioni S1-S8). Risposte: D1 = C, D2-D7 = A, con delle precisazioni.
  **Punto 0.** (a) Il registro degli accessi: i comandi che scrivono con `elenco::scrivi` (elenco, elenco a mano, punti, giri, schede, schede
  persona, schede della ditta) con `--scrivi` e `--includi-dati-*` mostravano quei dati ma la voce diceva "mostrate: nessuna"; adesso dice le classi
  chieste, come l'anteprima, e il valore di base non c'e' piu'. (b) **Un rifiuto dopo l'apertura lascia la sua voce** (`accesso::cambia`), prima
  dell'errore: il comando, le classi chieste entro i permessi, "rifiutato: K-ERR-nnn"; nient'altro cambia nella cartella. Passa di li' anche `kzero
  cancella` rifiutato per i permessi, che apriva la cassaforte senza lasciare la voce (trovato qui). (c) Undici messaggi di rifiuto dicevano un dato
  protetto senza le opzioni (eccezioni alla consegna, deroghe, documento di un punto, accompagnatore, numero dei disabili, omonimo dell'elenco): adesso
  passano da una regola sola (src/api/rifiuti.hpp), in anteprima e con `--scrivi`; anche i rifiuti delle linee seguono le opzioni. (d) `togli-scheda`
  e `nuova-scheda-ditta` non hanno piu' `--includi-dati-*`: non mostrano mai niente. (e) Un orario oltre le 47:59 nelle schede della ditta dava un
  errore interno (K-ERR-009): adesso K-ERR-050, nelle righe delle fermate e in "orario"; la lettura dell'orario e' una sola (`righe::ora_di`), per le
  linee, le schede della ditta e le schede persona.
  Prove: tests/test_registro_comandi.cpp (la voce di ogni comando che scrive, riuscito e rifiutato; i cambi della cassaforte rifiutati; ogni tipo di
  errore), tests/test_rifiuti.cpp (un caso per messaggio, con le quattro combinazioni delle opzioni), due in test_schede_ditta.cpp. Cambiano risultato,
  perche' provavano la regola di prima: `programma.linee_riservatezza` (un rifiuto con `--scrivi` lascia la voce e segue le opzioni) e
  `LineeRiservatezza.IRifiutiDiconoSoloCodici` (adesso `UnRifiutoSegueLeOpzioni`). La prova di test_uscite_elenco.cpp non lancia piu' `togli-scheda`
  con le opzioni, che non ha piu'. Quattro prove sul programma aspettano la frase senza il dato, perche' girano senza le opzioni:
  `programma.punto_completa_gia_scritto`, `punto_togli_con_eccezione`, `consegna_accorciata_prima_del_dal`, `consegna_allungata`.
  **Punto 1, i dati.** linee.json versione 2 (schema linee.v2; la 1 si legge ancora, un comando scrive sempre la 2): deviazioni, interruzioni e date aggiunte
  di ogni corsa di linea. Nel nucleo la regola del giorno (`LineDays`), usata da tutti i conti; gli elementi delle deviazioni (`C-CL-000001-D1`), le
  sospensioni e le date tagliate sul periodo di ogni calendario; K-CTR-251 guarda anche loro. I comandi del K-045 tengono conto dei cambi temporanei: le giornate
  tolte e passate sono quelle vere; "cambia" si ferma se una deviazione vale ancora; "correggi" se una deviazione resterebbe fuori, senza giorni o con altre
  linee; "togli" una versione con deviazioni; la fine di una linea taglia le deviazioni da sola e annullata le rida'. Quello che e' scritto a mano nei calendari
  del registro non si perde piu' in silenzio (D3). Prove: tests/test_linee_temporanei.cpp (13). Cambia risultato `Linee.ICampiScrittiAManoRestano`: una
  sospensione scritta a mano in un calendario del registro non resta piu' quando il calendario si riscrive (D3); un comando si ferma prima, se si perderebbe un
  giorno.
  **Punto 2, i comandi.** `nuova-deviazione`, `correggi-deviazione`, `chiudi-deviazione`, `togli-deviazione`, `interrompi-corse`, `correggi-interruzione`,
  `chiudi-interruzione`, `togli-interruzione`, `aggiungi-date-corsa`, `togli-date-corsa`, con le regole, i permessi, l'anteprima e la voce del registro dei comandi del
  K-045; nessun errore nuovo. Uscite `linea` ed `elenco_linee` versione 2 (schemi nuovi): deviazioni, interruzioni, date, giornate cambiate, corse saltate; `kzero linee`
  conta le giornate vere, con a parte quelle interrotte, e dice cosa e' aperto. L'uscita dice la corsa da aggiungere nel turno, i blocchi, il modo delle corse e le
  assegnazioni del singolo giorno da guardare; il turno non cambia da solo. Prove: tests/test_linee_temporanei_comandi.cpp e le prove `temporanei_*` sul programma
  (tests/programma/prepara_k046.cmake); la cassaforte e la prova per differenza del K-045 anche con i cambi temporanei.
  **Punto 3, i controlli.** K-CTR-255 (avviso: una deviazione o un'interruzione aperta, con fin dove vale adesso); K-CTR-254 con dodici varianti nuove, solo per
  quello che nessun comando puo' scrivere; un errore su un cambio temporaneo zittisce gli altri avvisi sulla corsa. I motivi sono testi comuni (tabella in
  docs/controlli.md). Fuzzing: le righe dei comandi nuovi e un registro alla versione 2. Prove: tests/test_linee_temporanei_controlli.cpp, tra cui una passeggiata di
  comandi scelti da un generatore fisso, dopo ognuno dei quali il registro torna e la corsa non gira mai due volte lo stesso giorno.
  Da 2170 a 2360 prove. I sabotaggi hanno trovato tre mancanze nelle prove, corrette: le opzioni tolte da `togli-scheda` e `nuova-scheda-ditta`
  (`RegistroDeiComandiTutti.ChiNonMostraMaiNonHaLeOpzioni`), una data scritta a mano che entra nel registro con `aggiungi-date-corsa`
  (`LineeTemporaneiComandi.LaDataAManoEntraNelRegistro`) e la prova della cassaforte, che adesso controlla che il registro di partenza abbia davvero deviazioni,
  interruzioni e date.
- **2026-12-29 - K-046, correzioni dell'arbitro** (stesso ramo e stessa proposta; due mandati: E1, M1, M2 e l'aggiunta E2, E3). Prima le prove, rosse sul programma di
  prima, poi le correzioni.
  **E1.** `togli-corsa-linea --versione` si rifiuta sempre se la versione ha delle deviazioni, anche se e' l'unica; se e' l'unica anche con le interruzioni o le date
  aggiunte. Il messaggio dice quali sono, i comandi per toglierle e l'altra strada (la corsa intera, senza `--versione`). Senza `--versione`, con `togli-linea` e per una corsa
  senza cambi temporanei niente cambia. Cambiano il messaggio con due versioni (le due strade) e l'aiuto del comando.
  **M1.** Il programma era giusto: tre prove separate per un gruppo di interruzioni diverse solo per la fine, solo per chi l'ha decisa, solo per il motivo, ognuna con i tre
  comandi.
  **M2.** Un giorno in cui nel file, a mano, la corsa fa un altro percorso: il messaggio dice i passi con le date e i comandi (accorciare, dividere, allungare, togliere la
  deviazione, scriverne un'altra, i giorni della settimana), nell'ordine in cui riescono. Li calcola il nucleo (`line_deviation_steps`, src/nucleo/linee.hpp). Le prove
  leggono i comandi dal messaggio, li eseguono e confrontano ogni giorno con il file. Il caso al contrario si puo' costruire (una data aggiunta, o `al` e `giorni` cambiati, nel
  calendario della deviazione). Un punto del comportamento cambia: un giorno che il comando scrive nel registro con lo stesso percorso che ha nel file non e' piu' "perso"
  (DECISIONI.md), se no con tutti e due i calendari scritti a mano il consiglio si rifiutava da solo.
  **E2.** Quello che e' scritto a mano e si toglie senza fermarsi: l'uscita dice i giorni in cui nel file la corsa girava due volte e cosa fa adesso, e quelli in cui era gia'
  ferma o girava gia' (le giornate contate seguono il registro, per chi viaggia non cambia niente). "Fa lo stesso di prima" solo quando e' vero.
  **E3.** `fine_spostata`, un punto solo per tutti i comandi: la fine vera di una deviazione che si sposta (versione corretta, versione tolta, fine di una linea scritta o
  annullata) si dice con il giorno di prima e quello di adesso. `fine-linee` passa di li'.
  Prove: 23 nuove (da 2360 a 2383), in test_linee_temporanei.cpp e test_linee_temporanei_comandi.cpp; nessuna prova di prima cambia risultato. Sabotaggi su copie separate, tutti
  presi; l'elenco caso -> prova e' nel resoconto per l'arbitro.

- **2026-12-29 - K-047 - I turni: crearli, cambiarli, toglierli** (proposta "K-047: i turni, crearli e cambiarli"). Prima del codice le domande e le proposte per l'arbitro
  (K-047-domande-per-l-arbitro.md: D1-D5, P1-P12). Risposte: tutte A, con delle condizioni.
  **Punto 0, le scritte a mano delle linee.** Sei casi (quattro del mandato, due trovati provando i comandi): un giorno tolto e uno aggiunto a mano nello stesso calendario; un giorno che
  il comando lascia senza versione; una domenica della versione dentro una deviazione; la corsa che gira due volte (K-CTR-251 variante 4, con i giorni); una data fuori da ogni
  versione; una domenica dentro l'interruzione che si scrive. La regola sta in un file suo (src/api/linee_a_mano.cpp): resta, l'ha deciso il comando, o ci si ferma. La prova a caso ne ha
  trovato un altro: una scritta senza effetto che ne prendeva uno dopo. Prove del K-046 che cambiano: i passi (il rifiuto adesso lo fa scattare `correggi-corsa-linea` con un
  calendario di base gemello, perche' `interrompi-corse` non si ferma piu'), l'ordine dei passi con un'interruzione, e l'avviso in piu' quando a un calendario si toglie "toglie".
  **Punto 1, i dati.** turni.json versione 2: il turno tiene il codice, il nome, l'azienda e il ruolo; il resto sta in versioni con un elenco di periodi (D1 = A). La 1 si legge ancora ed e' un
  turno con una versione sola, senza date: 318 uscite di prima e di dopo confrontate byte per byte (giornata, ore, controlla; testo e JSON; demo e pacchetti di prova), nessuna diversa.
  La nota di una corsa nel turno, ammessa dallo schema della versione 1 e mai letta, adesso si legge e si conserva: nel passaggio alla 2 si sarebbe persa. Un falso allarme scritto per
  `turni[].nota` vale anche per la nota della versione (P10).
  **Punto 2, i comandi.** nuovo-turno, cambia-turno, correggi-turno, fine-turno, togli-turno e turni. I giorni si spostano con un conto su insiemi di giorni (src/nucleo/turni_storia.cpp), non sulle
  date scritte. Quattro prove a caso (seme fisso) confrontano ogni giorno, dopo ogni comando, con un modello separato: hanno trovato che, con un turno chiuso, un cambio poteva prendere dei
  giorni nascosti dopo la fine a un'altra versione, e annullare la fine diventava impossibile. Corretto. Provati fino in fondo: spostare una corsa (due comandi, nessun errore in mezzo), scambiare
  due mezzi (tre comandi senza errori, o due con `--accetta-errori`), spostare il punto di cambio (serve l'opzione). K-CTR-257 (la storia cambiata a mano) e K-ERR-079, K-ERR-080. Il conto dei
  problemi nuovi e il testo dei rifiuti sono adesso in comune con le linee (src/api/problemi_nuovi.cpp).
  **Punto 3, il mezzo non e' dove comincia la corsa.** K-CTR-256, con la catena del mezzo dentro la giornata: sul demo, su tutti e 365 i giorni, nessun avviso; guardando ogni turno da solo ce ne
  sarebbero due falsi (T-PRIMO e T-SECONDO, il cambio a Valfonda). Sui pacchetti k011-orari e k012-servizi due avvisi veri (T-RIENTRO-BETA). I metri dell'azienda per due luoghi vicini in
  aziende.json versione 7. Il generatore della prova di scala scrive adesso anche i viaggi a vuoto tra una corsa e l'altra: resta "0 errori, 1 avviso", e togliendone uno in mezzo a 10 turni
  diversi escono esattamente 10 avvisi in piu'. Con il mezzo abituale si guarda quello della persona prevista, non di chi alla fine fa il turno: quest'ultimo puo' dipendere dal tipo di servizio.

- **2026-12-30 - K-047 - Correzioni dopo il controllo dell'arbitro** (stessa proposta, stesso ramo).
  **S1.** Il sanitizer su GitHub gira in otto parti invece di sei (la piu' lunga era a 75 minuti su un limite di 90): .github/workflows/controllo.yml, CLAUDE.md, docs/sicurezza.md,
  docs/comandi.md. Nessuna prova tolta o alleggerita.
  **E1.** `cambia-turno` in un periodo senza turno, con una fine subito dopo, andava in errore interno (K-ERR-009): si toglieva dai giorni liberi tutto il periodo delle versioni con dei giorni dopo la
  fine, anche la parte prima. Adesso solo dalla fine in poi. Se prima della fine non resta nessun giorno (es. `--giorni venerdi`) un rifiuto K-ERR-079 che dice perche'. Riguardati tutti i `periods()`,
  `first()` e `last()`: altri due casi: una versione con solo giorni dopo la fine, quando una nata da lei si allungava
  su quei giorni (diventavano di tutte e due, e la fine non si annullava piu'), e un periodo scritto a mano senza nessun giorno (errore interno in `togli-turno --versione`). La prova a caso ha adesso due calendari,
  una fine subito dopo un periodo senza turno e un cambio che comincia li'; dopo ogni comando annulla la fine; un'uscita 3 e' sempre un fallimento.
  **E2.** Il consiglio di K-CTR-064 guarda da dove arriva il mezzo: un'assegnazione del singolo giorno (dell'altro turno o di questo), con le date e il file da cambiare; il mezzo abituale; scritto nel
  turno. Nei giorni in cui i due turni hanno anche la stessa corsa vale solo K-CTR-062. Con `--accetta-errori` "l'altro turno da scrivere" non nomina piu' un turno che non c'entra.
  **M1.** Un giorno che sarebbe di due versioni: di chi e' e come fare, invece di "cambiato a mano". Tolto il doppio punto nei rifiuti con un problema. **M2.** Il consiglio delle linee dice le attivita'
  che servono solo alla corsa di prima. **M3.** Un turno che nei suoi giorni non ha niente da fare: una riga. **M4.** Le due righe intere quando si toglie una corsa a cui serve un'attivita'.
  **T1-T4.** Le quattro prove che mancavano. Tredici prove nuove (da 2483 a 2496). Sabotaggi su copie separate, tutti presi; l'elenco caso -> prova e' nel resoconto per l'arbitro.

- **2026-12-31 - K-048 - La corsa che non si fa (o che forse non si fara')** (proposta "K-048: la corsa che non si fa"). Prima del codice le domande e le proposte per l'arbitro
  (K-048-domande-per-l-arbitro.md: D1-D8, P1-P12, S1-S9, I1), poi le risposte (versione 2).
  **Punto 0, due cose del K-047.** Dal terminale i comandi dei turni mostrano l'esempio delle righe da scrivere, come gli altri (in comando_turni.cpp mancava la definizione di KZERO_ISATTY): la prova
  lancia il programma da un terminale finto (tests/test_terminale.cpp). La prova che mancava: il consiglio di K-CTR-064 a cavallo della mezzanotte, con il mezzo da un'assegnazione del giorno prima.
  **Punto 1, la corsa annullata nel turno** (src/nucleo/annullate.hpp, turni.cpp). Una corsa di linea che quel giorno girerebbe e ha un'interruzione resta in ogni turno che la contiene, e si vede; il turno c'e'
  anche se era la sua sola corsa (niente piu' K-CTR-058, e `kzero giornata` non si ferma). `serve_a`: annullata solo se nessuna delle sue corse gira. Le tre scelte dell'azienda (aziende.json versione 8:
  `come_si_vede`, `orario_autista`, `senza_corse`) e della singola interruzione. Km zero, detto "annullata"; il tempo e' disponibilita', mai guida. Una cosa annullata non ne blocca una vera: K-CTR-259 al
  posto di 055, 063, 064, 067; un turno occupa la persona e il mezzo per pezzi, e anche K-CTR-256 segue il mezzo per pezzi veri. Senza una conferma scritta (K-CTR-258), o fermata a mano nel calendario: "SENZA
  CONFERMA ... Presentarsi comunque". `kzero interrompi-corse` dice turno per turno che cosa succede, i viaggi a vuoto che si farebbero per niente e i comandi pronti.
  **Quando la corsa torna** (src/api/ritorni.hpp): togli, chiudi e correggi-interruzione rimettono subito tutto quello che e' libero; un giorno con il posto occupato resta fermo, scritto nel registro
  `da_riorganizzare` (K-CTR-260), e il comando dice per prima cosa "SI DEVE FARE e nessuno la fa", chi la tiene ferma e i passi. Lo stesso se torna ma nessuno la fa. Un comando dei turni che libera il posto lo dice.
  I passi e i comandi pronti valgono per tutti i giorni, detti per periodo (src/api/turno_giorni.hpp): all'inizio erano uno per giorno, o solo per il primo; trovato rileggendo un'uscita con piu' giorni occupati.
  **Punto 2, la conferma** (linee.json versione 3; la 1 e la 2 si leggono ancora): per annullare serve sempre, e una nuova per ogni giorno annullato in piu' (quella di prima resta tra le correzioni); per ridare
  giorni alla corsa non serve niente. `togli-interruzione` e `chiudi-interruzione --al` accettano anche interruzioni diverse, e non allungano mai.
  **Punto 3, il preavviso "potrebbe non farsi"** (preavvisi.json; `kzero nuovo-preavviso`, `correggi-preavviso`, `togli-preavviso`, `preavvisi`): per tutte le corse, per corse, linee, lotto o azienda ("domani
  neve"). Non cambia nessun numero; si vede accanto alla corsa e in testa al turno, con "presentarsi comunque". Una corsa annullata non ne ha. Una corsa, una scheda, una linea o un lotto nominati non si tolgono.
  **Punto 4, cosa ristampare e chi avvisare** (src/api/ristampa.hpp), in fondo a ogni comando che scrive linee, turni o preavvisi; la corsa che torna per prima cosa, con quello che dice il foglio di prima.
  **Punto 5**: schemi, descrivi, testi comuni, fuzzing (preavvisi.json, linee.json versione 3, aziende.json versione 8, la conferma, le scelte, `preavvisi-campi`), REGOLE.md, CLAUDE.md, DECISIONI.md.
  **Le correzioni dopo il controllo dell'arbitro** (C1-C4, T1-T2, M1-M5). "Dopo" non sposta una riserva o una reperibilita'. Un giorno gia' passato che non puo' tornare resta annullato com'era, senza allarme, e
  l'anteprima di `togli-interruzione` dice come lasciare annullati i giorni passati. Il motivo di un turno che non si puo' fare segue la regola di `kzero giornata` (src/api/motivi_turni.hpp): i soli dati personali non
  bastano. I passi sono una lista sola, e arrivano in fondo: in piu' dei casi dell'arbitro, le prove a caso hanno trovato un turno che ha solo quella corsa (toglierla si rifiuta), uno che ha altro prima e dopo
  (toglierla non basta), un pezzo di corsa, un viaggio a vuoto che serve anche a un'altra corsa, un turno cambiato che ha anche il mezzo occupato. Nel turno di un assistente si dice "chi fa il turno". K-CTR-260 parla
  di quando si e' provato a rimetterla. DA RISTAMPARE guarda quello che si legge sul foglio.
  Prove: tests/test_annullate.cpp, test_ritorni.cpp, test_conferma.cpp, test_preavvisi.cpp, test_ristampa.cpp, test_passi.cpp (i passi eseguiti come sono scritti, anche a caso), test_annullate_caso.cpp (comandi a caso, semi fissi). Per differenza con il programma di prima: 408 uscite (testo e JSON, 7 pacchetti di prova senza interruzioni) identiche, tolto il numero di
  versione dello schema.

- **2027-01-01 - K-049 - I turni seguono le linee** (proposta "K-049: i turni seguono le linee"). Prima del codice le domande per l'arbitro (K-049-domande-per-l-arbitro.md: D1-D8, P1-P10, S1-S15), poi le risposte.
  **Punto 1, il turno che segue** (src/api/turni_seguono.hpp, src/nucleo/giorni_corse.hpp). Cambia-, correggi- e togli-corsa-linea e i quattro comandi delle deviazioni scrivono linea e turni insieme, o niente. La corsa nuova si
  aggiunge nella stessa versione del turno; turni.json versione 3 ha le condizioni `vale_con` e `non_vale_con` (K-CTR-261), e le righe dei turni le leggono. "turno T: non la fa", "turno T: pezzo: ...". Gli errori nati dai turni
  fermano (K-ERR-078), il punto di cambio sparito chiede una riga (K-ERR-083). "Da aggiungere a mano" non c'e' piu'.
  **Punto 2, gli orari attorno alla corsa** (src/api/orari_attorno.hpp; aziende.json versione 9). Ci si ferma per un accavallamento, per il luogo o per i minuti minimi, con la proposta; "turni: come proposto", "turno T: orario:
  ...", `togli`, `sostituisci`, `aggiungi`, "margine: accettato"; `--righe` nei comandi che prima non leggevano niente. Le attese si adattano da sole. L'uscita dice i minuti prima e adesso e, in evidenza, quanto si aspetta.
  **Punto 3, il segno sul turno** (src/nucleo/segni_corse.hpp, src/api/segni_testi.hpp; linee.json versione 4, giornata versione 8): TURNO CAMBIATO, DEVIATA, ORARIO NUOVO, PERCORSO NUOVO.
  Il pacchetto demo ha aziende.json alla versione 9 (ATTESA e SOSTA si adattano alla corsa).
  **Punto 4.** Prove nuove: test_condizioni, test_turni_seguono, test_orari_attorno, test_segni e la prova a caso test_seguono_caso (otto semi: deviazioni, versioni, interruzioni, turni, le righe dei rifiuti eseguite come sono
  scritte, e alla fine tutto tolto e uguale a prima). Da lei un errore vero: dopo la correzione di una corsa gli elementi del turno potevano restare fuori ordine (K-CTR-055). Rileggendo il Mostrami altri due: il segno sul pezzo di
  una corsa divisa nominava le fermate dell'altro autista, e due corse sovrapposte erano dette due volte. Con sette pacchetti senza linee cambiate 350 uscite uguali a prima, tranne i numeri di versione degli schemi. Sulla
  prova di scala `kzero controlla` e `kzero giornata` hanno gli stessi tempi.
- **2027-01-02 - K-049, correzioni dopo il controllo** (stessa proposta; K-049-correzioni.md: C1-C3, M1, T1, T2). **C1, le strade dei rifiuti** (src/api/strade_turni.hpp): se il salto del mezzo e' al capo di un turno c'e' anche il
  comando pronto per il capo (`kzero cambia-turno ... con "fine: F-PRADELLO"`, o `correggi-turno`; `--versione` e niente `--al` quando serve); a chi "non la fa" e ha ancora delle attivita' le righe "togli"; una riga a mano, o
  una proposta, che cambierebbe anche gli altri giorni da' il `cambia-turno` intero, con le date e tutte le righe. **C2**: quello che resta a chi non la fa si legge dal turno finito. **C3**: dopo una correzione che sposta le
  attivita' del turno il foglio dice "TURNO CAMBIATO dal 2027-01-20: comincia alle 05:38, prima alle 05:40" (turni.json versione 3, `ore_di_prima`). **M1**: "Nel turno: ... (prima ...)". **T1, T2**: le due prove che mancavano.
  Prove nuove: test_strade, con ogni strada eseguita come e' scritta; la prova a caso ha anche turni che cominciano o finiscono al punto di cambio, e fa quello che dicono i rifiuti. Da lei una cosa in piu': se il turno lavora
  anche nei giorni in cui la corsa non gira, da tre periodi in su il comando pronto usa i giorni della settimana (`--giorni`), invece di un comando per settimana.

## Bug e limiti noti
- (K-049) I turni che seguono le linee: i limiti che restano.
  - Un turno accumula una corsa per ogni versione e per ogni deviazione che ha seguito: servono ai giorni passati. Una deviazione finita non si toglie (dice com'era), quindi in qualche anno l'elenco di un turno si allunga.
    `kzero turni --data` mostra solo quelle del giorno.
  - Gli orari attorno alla corsa si guardano nei giorni del periodo del pacchetto: un cambio che comincia dopo entra nel turno, ma gli accavallamenti li dira' il controllo quando il periodo si allunga.
  - Dopo una correzione il foglio dice "TURNO CAMBIATO dal" solo finche' le ore del turno sono quelle scritte dal comando: se poi il turno si cambia ancora, anche solo alla fine, la riga sparisce.
  - Fine di una linea, date aggiunte, blocchi, modo delle corse e assegnazioni del singolo giorno restano da guardare a mano, come prima.
- (K-048) La corsa che non si fa: i limiti che restano.
  - L'orario "dopo" non sa i tempi di strada: se la corsa che resta parte dalla stazione e la presa e' in rimessa, vale l'ora solita e `kzero interrompi-corse` da' il comando con il viaggio a vuoto da
    riempire. Quando ci saranno i tempi di strada lo calcolera' da solo (scelta del supervisore: 05:40 per la 06:03 diventa 06:45 per essere alla corsa delle 07:10).
  - Chi non puo' aprire i dati personali non vede le assenze: per lui "dopo" non vale mai, e l'uscita dice perche'. Il foglio lo stampa chi li puo' aprire.
  - Lo stesso controllo del luogo vale anche quando prima delle corse annullate non resta niente di vero: se il turno comincia in rimessa e la prima cosa vera e' alla stazione, vale l'ora solita.
  - Un giorno tolto dal calendario di **base** e' un giorno in cui la corsa non e' prevista, non una corsa annullata: non si vede.
  - Una corsa tornata senza nessun turno la dicono il comando che la rimette e `kzero controlla` (K-CTR-080), non `kzero giornata`.
  - Le corse di scuola e per disabili non si annullano: per loro c'e' solo il preavviso.
  - **Un allarme su un giorno passato** (K-CTR-260: era scritto prima, e il giorno e' passato) si chiude cosi': se qualcuno la corsa l'ha fatta, si scrive nei turni di quel giorno e si rimette
    (`kzero togli-interruzione`); se il committente conferma che non si doveva fare, `kzero correggi-interruzione` con la conferma nuova; se no resta, perche' e' vero.
  - Una rete di sicurezza senza prova: se rimettendo una corsa nascesse un errore che non si lega a una corsa e a un giorno, il comando rifiuta e non scrive niente ("ANCORA ANNULLATE", K-ERR-078). Nessun comando
    conosciuto ci arriva.
  - Due corse di turni diversi date allo stesso altro turno, negli stessi giorni, con due comandi: il secondo e' rifiutato (toglierebbe tutti i giorni alla versione appena nata) e dice il comando giusto. Il
    programma non sa quale turno si sceglie.
- (K-045) Le linee: i limiti che restano.
  - Una fermata nuova si scrive a mano in luoghi.json (`esporta`, la modifica, `richiudi`): nessun comando la crea.
  - Ogni versione e' una corsa con un codice nuovo: i turni, i blocchi e il modo delle corse si aggiornano a mano (l'uscita dice dove), e un turno che
    segue una linea per anni accumula una corsa per versione, e dal K-046 una per deviazione (idea I1, un comando per aggiornare i turni: K-047). In un anello con le
    fermate cambiate il passaggio del pezzo puo' non riconoscersi: il posto lo sceglie chi scrive il turno.
  - Nessun controllo sul mezzo: posti, porte e uso non si guardano per una linea.
  - `kzero giornata` mostra i km non scritti come 0, o una somma a meta' (un mandato dopo); `kzero linee` invece li dice.
  - Una linea non puo' avere due pezzi staccati nella stessa corsa.
  - Una corsa che fa due linee risulta "promiscuo" nella categoria della corsa, come ogni corsa con piu' servizi (un mandato dopo).
  - Il nome della corsa di linea vale per tutte le sue versioni: non si puo' avere un nome per quella di prima e uno per quella di adesso.
  - Il contratto di una linea non cambia: un rinnovo con un contratto nuovo e' una linea nuova.
  - Il tipo cambiato a mano sul servizio di una linea (servizi.json): nessun avviso, perche' il tipo e' un dato particolare e K-CTR-251 lo
    direbbe anche a chi non puo' leggerlo.
  - (K-046) Il contenuto di una deviazione non segue le correzioni della sua versione: l'uscita di "correggi" dice quali deviazioni ne hanno uno loro. Una deviazione che
    dopo un cambio del calendario di base non ha piu' nessun giorno non ha un avviso suo, se non e' aperta (idea I1 delle domande del K-046). Un rifiuto dice comunque che
    il comando non si puo' fare: chi ha i due permessi puo' capire qualcosa di un dato protetto anche senza le opzioni, ma lascia la sua voce nel registro.
  - (K-047) Chi toglie a mano dal calendario un'interruzione o una data aggiunta **del registro**: il messaggio consiglia di scrivere una data o un'interruzione, e il comando si rifiuta
    perche' nel registro c'e' gia' l'altra. Prima si toglie quella con il suo comando (`togli-interruzione`, `togli-date-corsa`).
  - (K-046) Un giorno scritto a mano nel calendario della sola deviazione, e una deviazione nuova con un percorso **diverso** su quel giorno: il comando non si ferma, perche' non riscrive
    quel calendario (com'era gia'). Alla riscrittura vale il registro, e l'uscita dice il giorno e cosa fa adesso.
  - Non ancora: spostare tutti gli orari, copiare una corsa, l'elenco di un giorno (un mandato dopo).
- (K-047) I turni: i limiti che restano.
  - K-CTR-256 si ferma alla giornata: non guarda **dove il mezzo ha passato la notte**. Un mezzo lasciato la sera in un posto e preso la mattina dopo in un altro non da' nessun avviso.
  - Un mezzo che resta fermo tra due turni e che qualcuno sposta senza un turno (es. l'officina) da' l'avviso: lo spostamento va scritto in un turno.
  - Un luogo privato non e' mai "lo stesso posto" di un altro, anche con i metri dell'azienda: spegnere l'avviso direbbe che la casa e' li' vicino.
  - Le rotazioni, i servizi fissi e le assegnazioni del giorno si scrivono ancora a mano. Lo stesso per i turni quando una linea cambia: lo dicono i comandi delle linee (un mandato dopo).
  - Un turno scritto e tolto a mano dal file tra due comandi non lascia traccia: il suo codice si potrebbe riusare.
  - Togliendo una versione, gli stessi giorni possono tornare nel file con un confine diverso ("fino al 23" e "dal 24" invece di "fino al 24" e "dal 25"): cambia solo come sono scritti.
- (K-044) I limiti di accesso dei luoghi e K-CTR-250: i limiti che restano.
  - Si guardano solo le schede servizio: le corse, i turni e i tratti di strada (i limiti di tratti.json) non sono controllati.
  - Nessun comando scrive i limiti: si scrivono a mano nel JSON (per i luoghi privati con `esporta`, la modifica e `richiudi`).
  - La scelta "mezzo piu' grande" senza mezzo non e' controllata: finche' il mezzo non e' deciso, su quel giro nessun avviso.
  - I mezzi che passano non guardano i posti, la pedana ne' se il mezzo e' libero a quell'ora (il testo lo dice).
  - La proposta dei mezzi piu' grandi del K-028 (`bigger_vehicles`, posti-liberi e controlla) non guarda i limiti dei luoghi: puo' proporre un mezzo
    che non passa; scrivendolo nella scelta, `kzero controlla` lo dice.
  - Un luogo con un limite di misura e tanti mezzi senza misure da' un avviso "non verificabile" per scheda, luogo e mezzo: finche' le misure
    non sono in mezzi.json gli avvisi possono essere molti (idea I2).
- (K-044) Chiuso: X7 (il testo di K-CTR-249 variante 0 con nessuna persona legata).
- (K-043) Il numero dei disabili contro le schede utente legate (K-CTR-249): i limiti che restano.
  - TUTTE non vede un disabile che manca solo in alcuni periodi: se la scheda scrive 2 e in tutto l'anno ci sono 2 persone diverse, ma da
    gennaio ne resta una sola (l'altra ha lasciato e nessuno ha preso il suo posto), nessun avviso: la variante 0 guarda tutto il periodo.
  - Una lunga assenza allarga il periodo: il periodo di una persona va dal primo all'ultimo giorno legato, anche se in mezzo non viaggia per
    mesi; se un'altra prende il suo posto in quei mesi, INSIEME conta tutte e due e puo' dare una variante 1 falsa.
  - I giorni "da decidere" e quelli bloccati contano (come nei posti): una persona che non viaggera' con noi in quei giorni allunga lo
    stesso il suo periodo.
  - Una persona sospesa per tutta la versione (nessun giorno legato) non si conta: con la scheda che la scrive, variante 0.
  - Ogni persona di una scheda utente legata conta come disabile: le schede utente sono del servizio per i disabili, ma il programma non lo
    controlla (il tipo della scheda utente non entra nel conto).
  - Un numero scritto dopo, nella stessa versione, non entra nella copia (la rilettura aggiunge solo il mezzo, K-026); un numero vecchio
    resta se nel file nuovo la cella e' vuota (una cella vuota e' "non scritto", la copia non cambia).
  - "Stessa persona" tra l'elenco del committente e le schede utente e' ancora aperto: una persona nell'elenco e in una scheda utente non
    si unisce, e K-CTR-249 conta solo le schede utente.
  - Il primo anno d'uso: i giorni senza nessuna scheda utente in vigore dello stesso committente e della stessa azienda non contano; una
    versione che finisce prima delle schede utente non ha conti (scelta dell'arbitro al posto di un limite).
- (K-043) Chiuso: la prova X5 del K-042 (l'attesa 0 nella catena, PostiCatena.X5AttesaZero).
- (K-043, punto 0 b) Il limite della protezione: lo `static_assert` copre ogni controllo che nasce dai punti `add` dei file dei posti, delle
  schede della ditta e del numero dei disabili; K-CTR-171 entra in posti-liberi da un filtro scritto a mano (`problemi_del_resoconto`), e un
  problema di un controllo non dichiarato (se un giorno qualcuno aggira il modello) si mostra lo stesso con le regole del catalogo, senza la
  riga "non verificato".
- (K-042) Chiuso: con la parte B che vale la persona della catena e' contata sulla scheda B nei posti e nel confronto, e la coincidenza del
  K-028 non la conta una seconda volta (la regola contro il doppio, DECISIONI.md). Sulla B, dove la scheda scrive la persona al trasbordo,
  K-CTR-182 non esce piu' per lei.
- (K-042, caso 15; idea K-042 I1) Il piu' prudente e' il massimo tra il conto della scheda e quello dei punti, non la somma: se la B passa dal
  trasbordo due volte e la persona sale alla seconda, dopo la seconda riga chi e' arrivato con la coincidenza alla prima sta solo nei numeri
  della scheda e la persona solo nei punti: il giro dice 1 dove i veri sono 2. Lo stesso quando la B scrive al trasbordo un'altra persona e
  non quella della catena.
- (K-042) La scheda A che non scrive la persona nei suoi St. Scar. (il suo 1 e' un altro): il programma non lo puo' sapere e la toglie lo
  stesso: sulla B 1 dove i veri sono 2 (prima del K-042 1 lo stesso). La prova LimiteLaSchedaANonScrivePersona lo mostra.
- (K-042, caso 11c) Con K-CTR-246 e la coincidenza che sceglie piu' B alla pari, tra cui quella della persona, la persona si toglie da chi
  arriva su tutte le B scelte (anche sulla B'' che non e' la sua): il numero piu' basso dove la coincidenza non sa su quale B si va.
- (K-042, I2 delle domande) Con K-CTR-246 la persona e' contata sulla sua B e, con la coincidenza, su una B'' dopo la A (caso 11b, scelta
  dell'arbitro). Se B e B'' hanno lo stesso mezzo riconosciuto, a ore diverse, la persona occupa un posto in tutti e due i giri: non e' "due
  volte nello stesso giro", ma e' due volte sullo stesso mezzo in due momenti (un caso che forse nei dati veri non capita).
- (K-042) Con l'altra ditta la persona, dopo il trasbordo, non e' su nessuna scheda, nemmeno su una scheda dell'altra ditta che fosse nel
  pacchetto: se il committente di quella scheda non scrive la persona, quella scheda puo' mostrare un posto libero in piu' del vero (quello
  che fa un'altra azienda non lo contiamo, K-038).
- (K-042, V7 delle domande) La coincidenza del K-028 non guarda l'azienda della scheda B: puo' scegliere una scheda di un'altra azienda dello
  stesso pacchetto (nelle prove del K-038 la 4000966 di BETA alle 08:24 vince sulla nostra 4000962 delle 08:25). Resta com'e', fuori dal
  mandato.
- (K-040) Chiuso: un luogo privato porta a porta che e' la partenza o l'arrivo di una versione di una scheda utente e' legato (anche il centro
  privato dell'osservazione del K-038, PAP-354, senza nessun legame) e, per sempre, quelli delle versioni andate e dei legami cancellati con
  la scheda (`luoghi_ricordati`). K-Zero non cancella mai questi luoghi: lo decide la ditta, a mano.
- (K-040) Le versioni andate **prima del K-040** non si recuperano: il loro luogo, se nessun altro dato lo lega, resta legato solo se una
  versione presente lo usa ancora. (P9) Lo stesso per i legami cancellati con la scheda prima del K-040.
- (K-040) Un pacchetto gia' chiuso si aggiorna alla **prossima scrittura della cassaforte** (qualunque comando con `--scrivi`): fino a li'
  l'indirizzo di un luogo di una versione resta nella sezione dei dati personali, dove la chiave dei soli dati personali lo apre (le uscite
  del programma lo filtrano gia' con la regola nuova).
- (K-040) Le versioni tolte **scrivendo il file a mano** (fuori dai comandi) non si ricordano: l'elenco lo scrivono solo i comandi e la
  lettura.
- (K-040) Le **sospensioni per luogo** (`kzero sospendi-schede-persona --luogo`) di un luogo privato che nessuna versione usa non lo legano
  (un mandato dopo).
- (K-040) Un codice dell'elenco **riusato** dopo una cancellazione a mano da luoghi.json lega il luogo nuovo (piu' prudente, non meno).
- (K-040) L'elenco e' comune: chi ha i soli dati comuni sa che quei codici sono stati luoghi di una scheda utente (solo codici, nessun
  indirizzo ne' nome).
- (K-039) Chiuso: con la catena sulla scheda B che vale, le finestre del centro, l'ora diversa e il visto sull'ora si controllano sulla
  scheda B. Restano "non controllabile" l'altra ditta e i giorni in cui la parte B non vale.
- (K-041) Chiuso: il massimo dell'attesa al trasbordo (del committente e della ditta, K-CTR-248). **Nessun minimo**, per scelta del mandato:
  le ore uguali vanno bene (D1 del K-038).
- (K-041) Con l'altra ditta l'attesa non si sa (l'ora dell'altra ditta non e' sulle nostre schede): nessun massimo si controlla.
- (K-041) `kzero confronta-schede --scheda <scheda B>` non mostra K-CTR-246 ne' K-CTR-248 (li mostra con la scheda A), come nel K-038.
- (K-041) `kzero proponi-legami` non segna le schede B oltre il massimo (le ordina per attesa, la piu' corta prima); `kzero lega-persona` e
  `kzero conferma-legami` non dicono in quanti giorni l'attesa e' oltre il massimo, come fanno per K-CTR-246 (K-CTR-248 e' nei loro problemi).
- (K-041) Le coincidenze degli utenti dell'elenco (K-CTR-176, K-CTR-200) e le corse dei turni non hanno nessun massimo dell'attesa; la
  durata a bordo di tutta la catena resta fuori (K-038, sotto).
- (K-039) Luoghi delle schede utente nella cassaforte: K-040 (chiuso dal K-040, sopra).
- (K-039) K-CTR-214 non vede una catena scritta a mano nel file con la scheda B uguale alla A (i comandi la rifiutano: K-ERR della riga).
- (K-039, D4 dell'arbitro, accettato) Il visto sull'ora parla dell'ora al centro sulla scheda di quell'ora: un cambio della sola scheda A (con
  la B uguale) non lo chiude, e la stessa scheda allo stesso passaggio con le stesse ore e' lo stesso visto, che sia A o B.
- (K-038) Rischio accettato (D1 dell'arbitro): nessun margine al trasbordo. A che arriva alle 08:21 e B che parte alle 08:21 non danno
  nessun avviso (una riga della scheda ha un'ora sola, non e' il tempo vero a terra); `kzero legami-persona` mostra "attesa 0 minuti".
- (K-038) Posti e confronto non cambiano (K-042, prima detto K-040): la persona della catena e' contata sulla scheda A fino al (o dal) trasbordo, non sulla
  scheda B; sulla B l'avviso K-CTR-182 resta al punto di trasbordo. K-CTR-176 (coincidenza a voce delle schede) e K-CTR-200 (coincidenza
  nei posti) guardano ancora gli utenti dell'elenco e i numeri delle schede, non le persone legate con la catena (idea I4). Dal K-042 posti e
  confronto contano la persona anche sulla B e K-CTR-200 non la conta due volte (chiuso); K-CTR-176 resta com'era.
- (K-038) La durata a bordo di tutta la catena (A, attesa, B) non si controlla: nessun dato dice un massimo (un mandato dopo).
- (K-038) Fuori dal mandato: una B di un'altra azienda dello stesso pacchetto non e' mai una scheda B (e' "altra ditta"); le corse dei turni
  non cambiano con la catena; "stessa persona" tra elenco e schede persona come nel K-034.
- (K-038, osservazione da portare a un mandato) Il centro di una scheda persona che e' un luogo privato porta a porta (PAP-354 nelle prove)
  diventa legato solo quando un legame lo usa (la A o la B): con il porta a porta non sensibile e un legame che non ci passa, il suo
  indirizzo sta nella cassaforte tra i dati personali (lo mostra la prova Catena.CentroPrivatoDellaParteBLegato, prima della catena).
  Nessun comando lo mostra a chi ha i soli dati personali (l'indirizzo di una casa o di un punto privato si vede solo con tutti e due,
  K-033; kzero esporta vuole tutti e due), ma la chiave dei dati personali lo apre: un rischio [Probabile] solo per chi decifra la
  cassaforte fuori dal programma, perche' il codice del luogo della scheda persona e' comune. Era cosi' anche prima del K-038; questo
  mandato non lo cambia.
- (K-037) Il visto sull'ora la cui scheda servizio non e' piu' nel registro e' finito senza data (D1 dell'arbitro); se la stessa scheda (lo
  stesso ID) torna nel registro con gli stessi valori, il visto torna a valere: il programma non ricorda che la scheda era sparita.
- (K-037) Il motivo del visto e' un dato particolare: in un pacchetto chiuso chi non puo' leggere i dati particolari non sa se il motivo
  c'e', quindi K-CTR-214 variante 17 (motivo mancante o vuoto) non si controlla per lui (nessun problema, nessun conteggio, come le varianti
  10 e 13), e K-CTR-214 non e' nella riga "Non verificato" (vale per tutto il controllo, che ha anche varianti comuni); il comando rifiuta
  sempre il motivo vuoto, quindi il caso nasce solo da un file cambiato a mano.
- (K-035) Al ritorno dalle terapie (orario fisso) l'ora della riga della scheda e' quando arriva il mezzo, non quando la persona esce: la
  finestra e' "non controllabile" (ritorno con l'orario fisso); "il mezzo sul posto non dopo la fine della seduta" resta scritta e non
  controllata, come nel K-032.
- (K-035) Coincidenze: un legame che finisce (andata) o comincia (ritorno) a un punto di trasbordo e' "da completare" e la sua finestra "non
  controllabile": l'ora al centro e' sulla scheda B, che si potra' controllare solo con il legame A -> B (un mandato dopo). Dal K-038 il legame
  A -> B c'e'; dal K-039 la finestra sulla B si controlla (chiuso).
- (K-035) L'ora mancante (D1 dell'arbitro): oggi ogni riga di una scheda servizio ha la sua ora (la lettura la vuole), quindi il caso non
  esiste e non ha una prova. Se un mandato rendera' facoltativa l'ora della riga, il controllo dira' "non controllabile: ora mancante", mai
  "dentro" e mai un avviso.
- (K-034) Un alunno dell'elenco del committente che e' anche la persona di una scheda persona legata si conta due volte nei posti e nel
  confronto (come utente dell'elenco e come persona legata), finche' un mandato non dira' come riconoscere la stessa persona tra l'elenco e
  le schede persona: il programma non la indovina mai.
- (K-034) Coincidenze: sulla scheda B (dopo il trasbordo) la persona legata alla scheda A non conta nei posti "secondo i punti" finche' non
  c'e' il legame A -> B (resta il conto della scheda), e sulla scheda B l'avviso K-CTR-182 resta al punto di trasbordo. Dal K-038 il legame
  A -> B c'e', ma posti e confronto non lo usano ancora (K-040). Dal K-042 lo usano (chiuso): la persona e' contata sulla B e, dove la B
  la scrive al trasbordo, K-CTR-182 non esce per lei.
- (K-034) Il numero dei disabili scritto sulla scheda del committente (K-024) non si confronta con le persone legate: il confronto e i posti
  usano le salite e le discese della scheda (St. Car. e St. Scar.), finche' un mandato non chiedera' quel confronto.
- (K-033 punto 0) Le eccezioni alla consegna gia' scritte per un luogo dove la persona non scende (all'andata "a casa", al ritorno il centro)
  dopo la correzione non valgono piu' (la consegna e' a un responsabile): dal K-033 lo dice l'avviso K-CTR-236 (variante 0), e
  `kzero consegna-persona` le accetta ancora (la regola del luogo e' nell'avviso, non nel comando).
- (K-033) Chi riceve la persona alla discesa: il programma sa solo se c'e' un'eccezione alla consegna (scrive "a un responsabile" o "senza un
  responsabile"); che alla discesa ci sia davvero un adulto (la nonna, un genitore) non lo sa e non lo controlla: e' scritto solo nel testo
  del documento. Il codice di una casa o di un punto nuovi lo sceglie l'utente: il programma rifiuta le parole del nome della persona e
  dell'indirizzo del luogo (almeno tre lettere, nome del luogo compreso), non le altre (es. "PP-ZIA" con il nome "casa della sorella della
  madre" passa). Il messaggio di K-CTR-211 (eccezione che finisce prima del periodo) dice
  solo la persona e la fine: due eccezioni della stessa persona che finiscono lo stesso giorno danno due righe uguali.
- (K-031) Le schede persona non hanno un calendario: i viaggi si contano in tutti i giorni della settimana della scheda dentro il suo
  periodo (meno le sospensioni scritte a mano). Gli avvisi K-CTR-207 e 208 contano quindi anche le feste e le vacanze, finche' una
  sospensione (es. la chiusura del centro) non le toglie; dal K-032 c'e' il calendario (riga sotto); dal K-034 il legame con le schede
  servizio, gli orari del legame con il K-035.
  K-CTR-208 resta su ogni viaggio della nostra ditta finche' l'orario non e' confermato o cambiato (e' voluto: l'orario del committente e'
  provvisorio). K-CTR-206 dice "finisce prima del periodo" anche per una scheda che finisce a giugno in un pacchetto che arriva ad agosto.
  Le colonne senza titolo del file vero (accanto a "Via") non si leggono: se tengono il numero civico, l'indirizzo letto resta senza (da
  chiedere all'arbitro).
- (K-032) Dal K-032 il calendario della scuola o del centro toglie i giorni chiusi (anche dagli avvisi K-CTR-207 e 208); senza calendario,
  o nei giorni che il calendario non copre, i viaggi si contano come nel K-031 (K-CTR-226).
- (K-032) Lo stesso grado scritto due volte nei valori di un regolamento (es. `distanza_minima_casa_scuola_m`) non e' controllato: vale in
  silenzio uno dei due valori. Per la finestra dei centri lo stesso caso e' un errore (K-CTR-229). Limite noto, deciso dall'arbitro: non
  ora.
- (K-032) Al ritorno delle terapie l'anticipo della ditta e "mezzo sul posto non dopo la fine della seduta" si scrivono soltanto: il
  controllo arriva con un mandato dopo. Le scuole non hanno un bordo duro (un mandato dopo).
- (K-032) `kzero orario-persona` e' rigido: un orario fuori dalla regola vuole una deroga valida in ogni giorno dal `--dal` alla fine della
  versione in vigore. Per tenere un orario solo per un periodo si scrive prima la scelta che vale dopo (es. "confermato" dal giorno dopo la
  fine della deroga), poi l'orario. Le versioni dopo quella in vigore le giudica `kzero controlla` (K-CTR-220).
- (K-032) Un centro con due orari che valgono nello stesso giorno (es. mattina e pomeriggio) e' "non controllabile" (K-CTR-225 v2): il
  programma non ne sceglie uno.
- (K-032) Il rifiuto di `kzero orario-persona` (K-ERR-071) e il conto dei viaggi fuori dalla regola dicono se una deroga c'e': il comando
  vuole gia' i dati personali e particolari, quindi lo legge solo chi puo' vedere le deroghe (docs/sicurezza.md).
- (K-018) L'avviso sui nomi liberi trova solo il nome scritto come nei dati (senza maiuscole ne' accenti, parole intere):
  non i nomi scritti male, i soprannomi, le iniziali, le sigle ("S-DIS"), un nome dentro una parola piu' lunga, le parole
  sulla salute che non sono negli elenchi, i numeri dei codici esterni (scelta del supervisore del 12/11). Un nome uguale a
  una parola comune o a una via da' un falso allarme, che si spegne con il motivo (docs/sicurezza.md).
- (K-017) Per chi non apre i dati particolari la regola "certo solo se vale per ogni tipo" e' prudente: valuta ogni requisito
  del tipo da solo e un fatto che dipende da un risultato non verificato e' non verificato. Quando due fatti dipendono dallo
  stesso tipo in modo opposto (es. il mezzo non va solo come NCC e l'autorizzazione serve solo per i disabili) puo' dire "non
  verificato" dove, guardando le combinazioni, il risultato sarebbe certo; mai il contrario. In kzero ore il piano di
  quell'utente resta dichiarato non verificato in blocco (K-013) e un turno non verificato conta con la persona prevista: il
  dettaglio turno per turno e' solo in kzero giornata.
- (K-015) Il deposito e' pubblico: la storia prima del 5/11/2026 contiene ancora i quattro nomi tolti dai file di oggi
  (anche nei messaggi dei salvataggi) e i codici di esempio sostituiti; .gitignore, la prova deposito e il controllo
  delle proposte sono solo reti (un pacchetto vero e' una cartella di JSON come il demo): la difesa vera e' tenere i dati
  veri fuori dalla cartella del deposito (docs/sicurezza.md). Dal K-016 nessun salvataggio diretto su main: ogni modifica,
  anche di soli documenti, passa da una proposta e quindi dal controllo dei nomi; GitHub rifiuta un salvataggio diretto
  solo da quando il supervisore accende la regola su main (proposta e quattro controlli verdi), e fino ad allora resta
  possibile. Il messaggio dell'unione, scritto a mano dal supervisore, non passa da nessun controllo prima di essere
  pubblicato.
- I pesi del calcolo (ObjectiveWeights) hanno ancora valori provvisori nel codice, non usati: andranno nei dati con il
  mandato del calcolo. Dal K-011 non c'e' piu' il peso della pausa (la pausa si giudica con la chiave del rientro); con
  il calcolo nessun peso dovra' premiare i km o la fretta (art. 10 del Reg. 561/2006).
- Il regolamento di esempio R-TN cita il testo unico 1.B.1 come fonte dell'attesa 25/20, ma per i servizi speciali la
  fonte e' la Carta della mobilita' 2013 (DGP 2649/2012, punto 5), che fissa anche la durata a bordo di regola entro
  40 minuti, non ancora nel regolamento di esempio: da sistemare con il mandato sulla verifica delle regole.
- Le regole dei regolamenti (attese sulle corse, posti a bordo, assistente, passeggeri in piedi, limiti di accesso
  dei mezzi) sono nei dati ma non sono ancora verificate sui giri: arriveranno con la verifica delle regole,
  dopo il K-008. (Dal K-044 i limiti di accesso dei luoghi sono verificati sulle schede servizio, K-CTR-250; non sulle
  corse, sui turni e sui tratti.)
- I nomi di scuole, centri, servizi, gruppi, corse, turni, calendari, le note e i codici sono dati comuni ma testi liberi:
  un nome come "Centro diurno" lascia intuire un dato sulla salute. Chi scrive i dati deve evitare nomi che rivelano dati
  personali o particolari (docs/sicurezza.md, con esempi). Il demo, scritto prima, ne ha (S-DIS, "Centro diurno,
  andata"): restano perche' i dati sono inventati e le prove li usano.
- Ricerca dei luoghi: le lettere di altri alfabeti (greco, cirillico...) non vengono ricondotte all'alfabeto latino.
- Ora legale: nei due giorni del cambio una corsa che attraversa le 02:00-03:00 dura un'ora in piu' o in meno di
  quanto risulta dagli orari (docs/formato-dati.md). Dal K-011 le date del cambio sono nei dati del paese
  (`norme[].cambi_ora`) e un turno che lo attraversa da' un avviso (K-CTR-103): le durate degli orari di lavoro di quel
  turno vanno controllate a mano, il programma non le corregge.
- Su Windows (mandato del programma per Windows) sono da sistemare e provare gli argomenti con lettere accentate e gli a
  capo CR LF, e da provare la lettura blindata (pipe, dispositivi, collegamenti e scorciatoie, cartelle sincronizzate come
  OneDrive con i "file su richiesta") e le protezioni del compilatore equivalenti (/GS, /guard:cf, /DYNAMICBASE,
  /HIGHENTROPYVA, /NXCOMPAT): oggi sono provate solo su Linux.
- Sicurezza (docs/sicurezza.md): restano i nomi liberi del demo (il turno "Centro diurno", il servizio "Trasporto al centro
  diurno Il Faro", che nel JSON della giornata nomina il centro): li tocca il mandato "avviso sui nomi liberi". Chiusi dal
  K-010: dati in chiaro sul disco (ora nella cassaforte), un solo utente, nessun registro degli accessi, il centro letto
  accanto al codice della casa con un'altra uscita (nome e casa di chi va al centro sono dati particolari in tutte le
  uscite). Un file vicino ai 256 MB preparato apposta puo' occupare diversi GB di memoria
  mentre lo si legge. Un collegamento fisso (hard link) non si distingue da un file normale, e chi ha gia' accesso al PC
  puo' cambiare un file mentre lo si legge. Le librerie del sistema (C e C++) non sono nell'elenco dei componenti; che
  l'elenco rispetti lo schema CycloneDX e' controllato solo in locale, non nelle prove.
- K-CTR-018 (fermata ambigua) puo' essere troppo severo con i dati veri: fermate con lo stesso nome sui due lati
  della strada, "Bahnhof" in ogni paese. Da rivedere con il lettore GTFS.
- kzero giornata rifa' tutti i controlli del pacchetto a ogni richiesta, anche per una sola persona: con la prova di
  scala servono circa 9 secondi. Accettato per ora (un risultato su dati sbagliati sarebbe peggio); da rivedere se
  l'attesa diventa scomoda nell'uso vero.
- Di base il messaggio di K-CTR-068 (autista senza l'abilitazione) non dice quale abilitazione serve: insieme al codice
  della persona direbbe quale patente non ha, che e' un dato personale. Si vede con --includi-dati-personali.
- Il fuso orario del manifesto versione 1 non ha una lunghezza massima nello schema (la versione 2 del K-010 si': 64
  caratteri): resta l'unica eccezione alla prova dei limiti di buon senso, finche' si leggono manifesti della versione 1.
- Cassaforte (K-010, docs/sicurezza.md e docs/cassaforte.md): una copia vecchia della cartella rimessa al posto di quella
  nuova (es. da un utente tolto) non si scopre senza un riferimento fuori dalla cartella, e si apre con le password di
  allora; le copie vecchie e quelle di sicurezza restano cifrate con le chiavi di allora anche dopo la cancellazione. Chi
  ha le chiavi e sa programmare puo' riscrivere il registro; l'ora del registro e' quella dell'orologio del PC. Le chiavi
  e i testi decifrati stanno in memoria protetta, ma i dati uniti restano nelle strutture normali del programma fino alla
  fine del comando. Il blocco della cartella (flock) su una cartella di rete dipende dal server.
- Windows (programma per Windows): per la cassaforte sono da fare e da provare li' la password dal terminale senza eco, il
  blocco della cartella, la sostituzione atomica dei file, la memoria protetta e il divieto dei "core dump"; oggi la
  costruzione di libsodium si ferma con un messaggio chiaro su un sistema non POSIX.
- Orari di lavoro (K-011), casi che il programma non tratta: piu' conducenti a bordo (multipresenza, Reg. 561 art. 4 o,
  7 e 8 c. 5: avviso K-CTR-108 se compare); le deroghe dei servizi occasionali lunghi (art. 8 c. 2 bis e 6 bis); l'art.
  9 (traghetti e treni, tempo per raggiungere il mezzo) e l'art. 12 (deroghe del conducente) del 561. Per i dipendenti a
  cui non vale la L. 138 (es. servizi non di linea fuori dal 561) la legge sugli orari da applicare e' da verificare:
  oggi un avviso (K-CTR-107) e quegli orari non si giudicano. Il contratto collettivo vero (es. IC35) arrivera' dal
  consulente del lavoro, come regime nei dati. Il registro di servizio (art. 16 del Reg. 561, per le linee fino a 50 km)
  arrivera' con le stampe. Le letture "da confermare" sono in REGOLE.md, da portare al consulente.
- (K-013, chiuso dal K-014) Senza i dati particolari K-CTR-068 (autorizzazione del committente) e K-CTR-069 (uso del mezzo)
  dicevano il tipo di servizio: ora si contano soltanto, con K-CTR-072 (vincolo per tipo) e K-CTR-067 varianti 4 e 6.
- (K-014) Senza i dati particolari si vede che un turno e' scoperto o senza mezzo, ma non il perche' (scelta A del supervisore): chi
  conosce bene assenze, fermi e scadenze (es. la distrazione di ALFA-05 che scade il 2027-06-30, K-CTR-050, sempre visibile)
  puo' a volte intuire che il motivo e' un requisito del tipo di servizio (docs/sicurezza.md). Il testo senza il motivo vale per
  ogni causa appena il pacchetto ha un requisito che dipende dal tipo, anche un vincolo di destinazione che non toglie mai un
  mezzo: una regola piu' stretta (solo autorizzazione del committente e usi) nasconderebbe meno, da decidere se servira'.
- (K-014) Le condizioni dei regolamenti con tipi di servizio (assistente a bordo, adulto alla fermata) sono riconosciute tra i
  requisiti del tipo, ma oggi nessuna uscita le usa: la verifica delle regole dovra' contare soltanto i loro problemi senza i
  dati particolari.
- (K-013) Senza i dati particolari i problemi degli orari dei regimi che dipendono dal tipo di servizio si contano
  soltanto: chi pianifica e non chiede --includi-dati-particolari non vede, per esempio, le violazioni del Reg. 561 (come
  per tutti i dati sulla salute dal K-009); kzero ore lo dice in una riga fissa per persona.
- kzero ore e kzero controlla rifanno tutti i controlli a ogni richiesta. Con la prova di scala mista del K-012 (1.320
  persone, un anno, 9.800 corse): kzero controlla circa 13 secondi; kzero ore di una persona per l'anno 13 secondi, di tutti
  per una settimana 14, per un mese 17; di tutti per l'anno 44 secondi in testo (243 MB di uscita, 1,9 GB di memoria) e circa
  71 secondi in JSON (1,8 GB di uscita, 3,8 GB di memoria, perche' l'uscita si prepara tutta prima di scriverla). Per periodi
  lunghi di tutte le persone conviene chiedere un mese alla volta.
- (K-012) Un contratto vuole sempre un regolamento, anche per il noleggio di un privato: nel demo i contratti dei privati
  usano il regolamento inventato R-INV. Se servira', un contratto senza regolamento (o un regolamento "nessuno") per l'NCC.
- (K-012) Nella prova di scala linee, NCC e disabili usano il calendario dei giorni di scuola, come lo scolastico: una
  semplificazione per avere turni regolari; i weekend e le linee festive sono provati nel demo.
- (K-012) Il nome di un ente committente si vede sempre (dato comune); il nome di un committente privato non deve stare nei
  nomi dei servizi e dei contratti: oggi lo dice solo il formato, l'avviso arriva con il mandato dei nomi liberi.

- (K-021) La riga ACCOMPAGNATORE e' stata decisa sui fatti di una scheda vera dell'infanzia: altre forme della scheda (un
  accompagnatore che sale a una fermata, una scheda "handicap") potranno chiedere un profilo diverso o una colonna in piu'.
- (K-021) Le uscite di `kzero giornata` mostrano i km di ogni passaggio come scritti: per una corsa fatta da una scheda vogliono dire
  "dalla riga prima che ha dei km", non dal passaggio prima (lo dice formato-dati.md); i totali della corsa sono giusti. Dal K-022, in
  un pezzo con i km non noti, i km dei passaggi non si scrivono (null).
- (K-021) Il confronto degli elementi con la scheda (K-CTR-170) guarda solo i dati comuni che vengono dalla scheda: una pedana o un tipo
  cambiati a mano nel servizio non hanno l'avviso.
- (K-022) Un pacchetto scritto con la lettura del K-021 con una scheda a due giri ha il gruppo con due voci: ora K-CTR-175 e K-CTR-170
  (il gruppo non e' quello che la scheda da'), niente problemi falsi; si rifa' con `kzero togli-scheda` e una nuova lettura, oppure
  con la versione dopo (DECISIONI.md, K-022). Nessun pacchetto vero ha schede.
- (K-021) Con piu' scuole il gruppo non ha scuola: i controlli che usano la scuola del gruppo (attesa concordata, finestra) non si
  fanno per quel gruppo (scelta D3 A).

- (K-023) Coincidenze delle schede: il legame A -> B (la persona che scende da A al punto di trasbordo e' quella che sale su B; B passa da
  li' dopo A) non e' controllato: K-CTR-176 dice di vederlo a mano. Resta fuori anche dal K-027 (D11 A): chi ha il punto su una scheda in
  coincidenza si conta al punto di trasbordo, con l'avviso K-CTR-188 variante 4; un mandato suo.
- (K-023) I controlli che confronteranno le corse con l'arrivo a scuola (lezioni, attesa, finestra, durata a bordo) non esistono ancora:
  per un gruppo in coincidenza dovranno contare la catena A -> B, e senza il legame dire "non verificato" (DECISIONI.md, K-023).
- (K-027) Lo stradario si scrive a mano (`stradari.json`): non si legge da un file Excel e non si ricava dai punti dell'anno prima (vorrebbe
  le case degli utenti di allora). La casa si confronta come i nomi dei luoghi: un'abbreviazione ("V. Roma") non trova la riga.
- (K-027) Il confronto conta le persone, non i posti: chi ha la doppia tratta sulla stessa scheda e' segnato "doppio sulla stessa scheda",
  ma a bordo occupa un posto solo; i posti li conta il K-028 (una persona una volta per giro).
- (K-027) Senza orari per una tratta i giorni in cui l'utente viaggia non si sanno (K-CTR-189): conta in tutti i giorni della scheda del
  suo punto, e "senza punto" dice solo se manca del tutto un punto per la tratta.

- (K-028) I posti liberi sono quelli del mezzo scritto dal committente sulla scheda, non del mezzo dei turni (K-026: non e' il mezzo del
  turno): se l'azienda usa un altro mezzo, il numero detto alla Provincia non e' il suo. Il confronto mezzo della scheda / mezzo del turno e'
  un mandato futuro. Le corse fatte a mano (non da una scheda) con lo stesso mezzo nei turni non entrano tra le "altre schede".
- (K-028) Le carrozzine e gli ausili non sono contati nei posti (arriveranno con le schede persona): sulle schede attrezzate l'avviso
  K-CTR-199 lo ricorda; dove c'e' una carrozzina i posti liberi veri sono meno.
- (K-028) La coincidenza A -> B confronta i numeri delle schede, non le persone: se la scheda B ha al punto di trasbordo salite sue (altri
  bambini), le conta come se fossero chi arriva da A, e la persona in coincidenza puo' mancare (dal K-042 le salite di B delle persone
  legate non contano piu' per chi arriva da A, caso 16; le altre salite di B si'). Una persona con la doppia su due schede
  sovrapposte dello stesso mezzo si conta due volte (prudente, raro).
- (K-028) "A bordo forse incompleto" (K-CTR-193): a inizio anno, con molte schede senza il mezzo riconosciuto, l'avviso compare su tutte le
  schede della stessa azienda negli stessi orari: e' vero (non si sa chi e' sullo stesso mezzo) e sparisce rileggendo il file con le targhe.
- (K-028) I mezzi piu' grandi proposti per un giro sono scelti solo per i posti (e il limite del mezzo): disponibilita' nei turni, pedana,
  usi e vincoli di destinazione non sono controllati (il testo lo dice). La durata del tratto in piedi usa gli orari delle righe della scheda.

- (K-029) I turni non cambiano da soli: dal giorno da cui vale una scheda della ditta accettata e legata, la corsa della scheda del
  committente non gira piu' in quei giorni e quella della ditta e' "corsa senza turno" (K-CTR-080) finche' una persona non la mette in un
  turno.
- (K-029) La copia prende il periodo della scheda copiata (es. dal 14/09): conta solo dal "vale dal", ma il riepilogo mostra il periodo
  della scheda; se serve si cambia con `periodo:` prima di mandarla.
- (K-029) Il confronto delle schede e' a due: un giro diviso in due schede della ditta si confronta una alla volta con la scheda del
  committente. Le schede della ditta non si leggono da un file Excel (D9: un mandato a parte, con un profilo della ditta).

## Idee
- (K-049, I2) Le righe pronte di un rifiuto (K-ERR-083) anche come campo dell'errore JSON, per una schermata che le fa scegliere.
- (K-044, I1) In K-CTR-250 mostrare anche il motivo del divieto (cartello, esperienza): dice quanto e' sicuro il divieto.
- (K-044, I2) In `kzero controlla` una riga sola "N mezzi senza le misure che i luoghi limitano" con i loro codici, al posto di un avviso "non
  verificabile" per ogni scheda e luogo.
- (K-042, I1) Il conto "secondo la scheda" corretto con le persone legate oltre i St. Car. e St. Scar. scritti: nel caso 15 (la B che passa
  due volte dal trasbordo) il giro direbbe 2 e non 1. Cambia il conto di tutte le persone legate, non solo di quelle della catena: un mandato
  a parte.
- (K-038, I1) La proposta della catena intera per chi non ha ancora un legame: quando il candidato A finisce a un trasbordo, cercare subito
  anche le B (una riga pronta A+B). Oggi servono due giri (proporre e confermare A, poi proporre e confermare B).
- (K-038, I2) Catene di tre schede (una B che finisce a un altro trasbordo).
- (K-038, I3) Per l'altra ditta un riferimento scritto (chi riceve la persona, con quale documento), come le eccezioni alla consegna.
- (K-038, I4) K-CTR-200 (coincidenza nei posti) con le persone legate: oggi confronta i numeri delle schede, non le persone (con il K-040).
  Fatto dal K-042 (la regola contro il doppio).
- (K-032) Secondo valgrind circa due terzi del tempo di `kzero controlla esempi/demo` vanno nella compilazione delle espressioni
  regolari dei campi con un formato fisso, durante il controllo con gli schemi, e sembra rifatta a ogni controllo: e' la ragione
  probabile dei pochi casi al secondo dei bersagli di fuzzing che leggono il pacchetto intero. Compilarle una volta sola accorcerebbe
  controllo, prove e fuzzing (con un mandato: tocca il modo in cui si usa la libreria degli schemi).
- Generare scenari "gonfiati" (50-500 mezzi) dai giri reali per provare il carico.
- Chiedere i giri ad altre aziende del consorzio come secondo banco di prova.
- Indicatori: % km a vuoto e minuti fermi, per turno e per flotta.
- Scenari di variazione degli orari scolastici: mezzi e km risparmiati spostando l'inizio delle lezioni, come
  materiale per la richiesta al committente (le proposte vanno presentate entro il 28 febbraio, REGOLE.md).
- Ottimizzazione per zone: dividere il lavoro per elenchi di comuni (il comune di ogni luogo e' gia' obbligatorio).
- Consorzio con scambio di servizi tra aziende: prima chiarire chi autorizza, come si divide il risparmio, la
  riservatezza dei dati di ogni azienda.
- Limiti delle strade (altezze, masse, strade strette) letti dalle mappe aperte.
- Viaggi reali dalla piattaforma GPS del committente, per confrontarli con i giri pianificati.
- Trasbordi proposti dal programma (oggi si scrivono a mano e il programma li controlla).
- (supervisore, 13/10) Ricerca del mezzo adatto per un servizio nuovo o ipotetico: dati orario ed esigenze (posti,
  carrozzine, ausili piegati, assistente), proporre i mezzi in ordine di convenienza (capienza, pedana,
  bagagliaio, dove si trova il mezzo a quell'ora, km a vuoto, regole sull'orario di lavoro degli autisti, es. oltre
  9 posti su un servizio di oltre 50 km cambiano le regole della settimana). Possibile dopo i turni (K-008), le
  distanze e la verifica delle regole.
- Distribuzione dei lavori extra (gite, noleggi) a rotazione o per anzianita', secondo la scelta dell'azienda.
- Scelta dei turni da parte degli autisti (preferenze espresse, poi il programma propone e l'azienda decide).
- Servizi a chiamata (prenotati il giorno prima o in giornata), da inserire nei turni gia' fatti.
- (K-010) Chiave di ripristino della cassaforte (oggi non c'e': persa la password, un altro utente con gli stessi permessi
  ne da' una nuova, altrimenti i dati si riprendono dal file del consorzio). Se servira': una chiave stampata su carta, data a
  chi decide l'azienda, con le stesse regole di una password.
- (K-010) Accorgersi di una copia vecchia della cassaforte rimessa al suo posto: il programma ricorda, fuori dalla
  cartella (es. nella cartella dell'utente sul PC), per ogni cassaforte il numero della chiusura e la versione delle
  chiavi piu' alti visti, e avvisa se ne trova di piu' bassi.
- (K-010 aggiunta 1) Password scritta da un altro (utente aggiunto, password persa): oggi lo dice solo l'uscita del
  comando a chi l'ha scritta (K-CTR-100). Per ricordarlo anche al nuovo utente a ogni sua apertura, finche' non la
  cambia, serve un segno nella sua fessura ("password scritta da un altro"): un dato in piu' nel formato.

## Prossimi passi
1. Lettore del file alunni del consorzio, che lo trasforma nel formato K-Zero (con la lettura blindata del K-009) e scrive i
   dati personali e particolari solo nella cassaforte, mai in file in chiaro.
2. Scadenziario: le scadenze in un posto solo (abilitazioni, autorizzazioni, revisioni, contratti, data di
   conservazione, giornate a chiamata vicine al limite).
3. Viste per zona e per ora: giornata e orari di un gruppo di comuni o di una fascia oraria.
4. Programma per Windows da scaricare (i dati veri restano sul PC del supervisore), con le prove di sicurezza su Windows (anche
   quelle della cassaforte) e la correzione dei dati senza file in chiaro.
5. Raccolta dati veri ALP (solo sul PC del supervisore, fuori dalla cartella del deposito): mezzi, autisti (paese), giri
   di una giornata tipo; le letture "da confermare" degli orari di lavoro al consulente del lavoro (REGOLE.md).
6. "Fotografia" dei giri attuali: km pieni, km a vuoto, tempi morti.
7. Lettura dei paper e proposta del metodo di calcolo con OR-Tools.
