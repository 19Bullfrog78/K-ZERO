# Decisioni di fondo

Formato: data - decisione - perche'.

- 2026-10-11 - Si parte dall'azienda ALP come banco di prova - dati noti, risultati controllabili a occhio.
- 2026-10-11 - Si calcola una giornata tipo, non l'anno intero - l'anno e' la giornata tipo piu' le variazioni.
- 2026-10-11 - Studenti raggruppati in fermate - meno punti da calcolare e meno dati personali di minori.
- 2026-10-11 - "Ibrido" calcolato in automatico dai passeggeri e dalle destinazioni - evita errori di inserimento.
- 2026-10-11 - Chi fornisce l'assistente si decide nel contratto, non sulla persona - la stessa assistente puo' essere pagata da enti diversi.
- 2026-10-11 - Costo fisso giornaliero oltre al costo al km - senza, il confronto 16 vs 30 posti sarebbe falso.
- 2026-10-11 - Fonte delle distanze intercambiabile - Google Maps gratis per ALP, troppo caro per la provincia (OSRM).
- 2026-10-11 - Per pochi mezzi un unico calcolo; divisione in due fasi (corse poi concatenazione) solo quando si cresce.
- 2026-10-11 - Prove automatiche con GoogleTest 1.15.2, scaricato da CMake con versione e impronta fissate - standard del settore; ogni prova si registra da sola senza elenchi da tenere allineati; la compilazione resta uguale nel tempo.
- 2026-10-11 - K-006 - Architettura in tre piani: nucleo (modello, regole, calcolo; niente stampa ne' riga di comando), API documentata come contratto ufficiale (oggi riga di comando con JSON e schemi, domani HTTP con OpenAPI), adattatori sopra l'API senza logica (interfaccia per persone, eventuale MCP per le AI) - due utenti, persona e AI, con un solo contratto; il calcolo si prova da solo; una nuova interfaccia non tocca il calcolo. Dettagli in docs/architettura.md.
- 2026-10-11 - K-006 - Un solo eseguibile kzero con comandi; il comando e' sempre il primo argomento; niente --help, la descrizione completa e' kzero descrivi, generata dalla tabella dei comandi - un solo modo di chiamare il programma e una sola descrizione, in italiano, che non puo' restare indietro rispetto al codice.
- 2026-10-11 - K-006 - JSON con "schema" e "schema_versione"; schemi JSON Schema draft-07 in docs/schema, uno per versione; ogni cambio della forma = nuova versione - chi legge sa sempre cosa aspettarsi; draft-07 e' letto sia dagli strumenti standard sia dalle librerie C++ che controlleranno i dati in ingresso.
- 2026-10-11 - K-006 - Errori con codice fisso K-ERR-nnn numerato in ordine (mai riusato), messaggio italiano, posizione quando esiste; risultato sull'uscita standard, errori sull'uscita di errore; codici di uscita 0/1/2/3 - una persona legge il messaggio, un programma il codice; un errore non lascia mai un risultato a meta'.
- 2026-10-11 - K-006 - Nel JSON solo codici e conteggi; nomi, indirizzi e luoghi delle fermate in un blocco separato "dati_personali", solo con --includi-dati-personali - meno dati personali (anche di minori) verso programmi e assistenti AI; un solo punto da controllare. Nel porta a porta la fermata e' la casa del passeggero.
- 2026-10-11 - K-006 - CLI11 2.7.2 (un solo file, versione e impronta fissate) per leggere i parametri - libreria diffusa, senza dipendenze; i controlli e i messaggi in italiano li fa K-Zero, perche' quelli di CLI11 sono in inglese.
- 2026-10-11 - K-006 - nlohmann/json 3.12.0 (versione e impronta fissate; firma dell'autore verificata) per il JSON - la libreria JSON piu' usata in C++; su di essa si appoggiano i principali controllori draft-07 in C++, utili per K-007.
- 2026-10-11 - K-006 - Controllo degli schemi con check-jsonschema 0.38.2 (versioni e impronte di tutte le dipendenze fissate in tests/strumenti) nel controllo GitHub - strumento standard e indipendente dal nostro codice: se il programma e gli schemi non coincidono, il controllo diventa rosso.
- 2026-10-11 - K-006 - Nel JSON i valori calcolati sono arrotondati (km al metro, euro al centesimo); controllo GitHub su ubuntu-24.04 fisso invece di "ubuntu-latest" - uscite leggibili e stabili; il controllo non cambia da solo quando GitHub aggiorna il sistema.
- 2026-10-13 - K-007 - K-Zero e' universale: aziende, consorzi ed enti di ogni dimensione e di ogni paese. Il manifesto del pacchetto dichiara fuso orario (nome IANA) e valuta (ISO 4217); gli orari sono orari locali dell'orologio (nei giorni del cambio dell'ora una durata e' la differenza tra due orari scritti); gli elenchi che dipendono dal paese o dal committente hanno "altro" con descrizione; i messaggi stanno in cataloghi unici, traducibili senza toccare i controlli; M1, M2, M3 restano fissi perche' europei - il formato deve andare bene in Sicilia come in Germania, con ALP come primo caso di prova.
- 2026-10-13 - K-007 - Il regolamento e' un dato: i valori di un territorio o di un committente (attese, distanze, alunni minimi, assistente, adulto alla fermata, passeggeri in piedi, combinazioni vietate, durata a bordo) stanno in un file di regolamenti, ognuno con la sua fonte (documento e punto); ogni contratto indica il suo regolamento. Nel codice nessun valore di regola e nessun nome di committente - le regole cambiano da un territorio all'altro e nel tempo; il programma sa come si applica una regola, non quanto vale. Il demo ha due regolamenti (Trento e uno inventato) e le prove controllano che diano esiti diversi.
- 2026-10-13 - K-007 - Servizio, domanda, corsa e persone a bordo sono concetti distinti: il servizio e' il lavoro affidato con un contratto (si paga, si perde, si scambia); la domanda dice chi deve andare da dove a dove ed entro quando, indipendente dalle corse di oggi; la corsa e' il viaggio vero di un mezzo e puo' soddisfare piu' servizi, anche di contratti diversi (ibrida); le persone a bordo si contano dai passaggi. Route, StopVisit, Passenger e Destination sono stati riallineati (corsa, passaggio, passeggero della domanda, scuola o centro), non affiancati - un calcolo futuro potra' rifare i giri con mezzi diversi partendo dalla domanda; "ibrido" si ricava sempre dai dati.
- 2026-10-13 - K-007 - Codici K-Zero testuali scelti da chi scrive i dati, unici per tipo; per ogni elemento che ne ha bisogno un elenco di codici esterni "sistema + tipo + codice" - lo stesso formato descrive le schede del consorzio, gli orari dell'azienda del trasporto pubblico provinciale o i dati di qualunque altro committente, senza campi dedicati a nessuno.
- 2026-10-13 - K-007 - Tre classi di dati (comuni, personali, particolari) marcate campo per campo negli schemi; il filtro delle uscite parte dalla marcatura ed e' uguale per testo e JSON: di base i personali sono sostituiti dal codice dell'elemento, i particolari diventano "riservato"; si vedono con --includi-dati-personali e --includi-dati-particolari, anche nei messaggi. Sostituisce la regola del K-006 (solo il JSON protetto, dati personali in un blocco "dati_personali") - i dati sulla salute restano dati personali anche senza nome (GDPR, considerando 26) e in un paese piccolo un conteggio di carrozzine identifica una persona; l'uscita grezza la legge spesso un assistente AI su server esterni. Un campo senza marcatura vale come particolare, per prudenza.
- 2026-10-13 - K-007 - Due livelli di pacchetto, dichiarati nel manifesto: "solo numeri" (consigliato: conteggi per fermata, niente nomi, case, porta a porta, motivi) e "completo"; un pacchetto "solo numeri" con dati personali e' un errore. Minimizzazione: il formato non ha campi per codice fiscale, telefoni, mail - per pianificare non servono, quindi K-Zero non li conserva mai.
- 2026-10-13 - K-007 - Lo schema e' l'unica fonte delle regole di forma: i file si controllano con la libreria valijson 1.1.3 (draft-07, solo file di intestazione), non con regole riscritte a mano. Scartata pboettch/json-schema-validator 2.4.0: richiede le conversioni implicite di nlohmann/json, che il K-006 ha spento per sicurezza. valijson e' fissata con l'impronta del suo commit git (git controlla l'impronta di ogni file), perche' non pubblica archivi di rilascio con impronta stabile; le date si controllano con un'espressione completa (anni bisestili compresi) invece di "format": "date", che le librerie trattano in modo diverso - stesso controllo nel programma e nello strumento standard check-jsonschema.
- 2026-10-13 - K-007 - Un file con un errore di forma non si usa per niente (mai letto a meta') e i controlli sul contenuto partono solo con la forma a posto; una versione di schema non supportata e' rifiutata con un codice chiaro - risultati falsati sarebbero peggio di nessun risultato.
- 2026-10-13 - K-007 - Problemi nei dati con un catalogo separato dagli errori del programma: codici K-CTR-nnn (mai riusati), livello errore o avviso, posizione file + percorso JSON standard (RFC 6901), elenco in docs/controlli.md provato contro il programma. Il resoconto di kzero controlla va sull'uscita standard anche con errori nei dati (codice di uscita 1); i controlli del nucleo non contengono testi, i messaggi stanno in un unico catalogo dell'API - un errore nei dati non e' un guasto del programma; i messaggi si potranno tradurre senza toccare i controlli.
- 2026-10-13 - K-007 - Il pacchetto dimostrativo esempi/demo e gli schemi di docs/schema entrano nel programma quando si compila (cmake/incorpora.cmake): kzero dimostrazione e le prove usano esempi/demo, nessun dato inventato resta nel codice. Scartata la lettura dal disco accanto al programma - fragile dopo un'installazione; cosi' il programma controlla sempre con gli schemi con cui e' stato compilato e funziona da qualunque cartella.
- 2026-10-13 - K-007 - Le uscite JSON di dimostrazione e descrivi cambiano forma: nuove versioni (dimostrazione 2, descrivi 2). I file delle versioni 1 restano in docs/schema e kzero descrivi li elenca come "non piu' prodotti" - chi ha salvato vecchie uscite puo' ancora controllarle; un codice di schema non si riusa.
- 2026-10-13 - K-007 - Orari oltre le 24:00 come GTFS, anche nelle uscite ("24:12" non diventa "00:12"); concetti allineati a GTFS dove esistono, con una tabella di corrispondenza in docs/formato-dati.md - per leggere in futuro i dati aperti senza riscrivere nulla.
- 2026-10-13 - K-007 - Ricerca dei luoghi con una normalizzazione fissa e documentata (maiuscole, accenti con una tabella di lettere provata contro la documentazione, punteggiatura, spazi); esiti trovato, sconosciuto o ambiguo, mai somiglianze "a occhio" - un nome scritto in modo diverso non deve finire sulla fermata sbagliata.
- 2026-10-13 - K-007 - Prove sui dati: ogni pacchetto rotto nasce dal demo cambiando un solo valore durante la prova (tests/programma/pacchetto.cmake), senza copie dei file nel repository; prova di scala con un generatore a seme fisso (600 mezzi, 5.000 fermate, 10.000 corse); tempo e memoria si annotano nel DIARIO e non sono una soglia - le macchine del controllo GitHub variano.
- 2026-10-13 - K-007 aggiunta 1 - Carrozzina in due modi: "sulla_carrozzina" (pedana, posto carrozzina, posti persi) oppure "piegata" (posto normale; la carrozzina diventa un ausilio piegato come il deambulatore). Gli ausili piegati vanno prima nel bagagliaio del mezzo, poi tra i sedili solo se l'azienda lo ammette per quel mezzo e i posti sono liberi, altrimenti "non ammesso"; si contano gli ausili, non il volume. Una sola regola nel nucleo (fits) per posti, carrozzine, ausili e assistente - dati veri di ALP (auto con la carrozzina nel baule) e nessun numero nel codice: bagagliaio e posti tra i sedili sono dati del mezzo. Le versioni degli schemi restano le stesse (servizi 1, mezzi 1, dimostrazione 2): la proposta K-007 non e' ancora unita, nessun dato reale le usa.
- 2026-10-13 - K-007 aggiunta 1 - I file dei dati devono essere in UTF-8: un file in un'altra codifica ("ANSI", UTF-16) e' un errore proprio (K-CTR-048) con riga, colonna e rimedio, controllato prima del JSON - altrimenti una lettera accentata salvata dal Blocco note sembrerebbe una virgola mancante. Il messaggio non riporta il testo del file, che potrebbe contenere dati personali.
- 2026-10-18 - K-008 - Principio guida (supervisore, 13/10): K-Zero non si calibra su un'azienda ed e' personalizzabile dall'azienda il piu' possibile. L'organizzazione (rotazioni, giorni, chi fa cosa, nomi e tipi) la scrive e la cambia l'utente nei dati; il programma la registra e la controlla, non decide niente da solo, e ogni scelta dell'utente vince (es. un'assegnazione del singolo giorno contro l'abbinamento "fisso" o contro una preferenza e' solo un avviso). ALP e' un esempio nei dati - quello che va bene per un'azienda puo' non andare bene per un'altra; il formato deve bastare per aziende urbane, servizi 7 su 7, linee festive, servizi notturni, turni spezzati, cambio dell'autista lungo la linea, consorzi.
- 2026-10-18 - K-008 - Principio di sicurezza (supervisore, 18/10): oggi nessun comando usa la rete; quando servira' (distanze) lo fara' un adattatore separato, acceso con un parametro esplicito, che manda fuori solo coordinate, con un suo mandato. Nessun file scritto senza --scrivi; ogni dato in ingresso con limiti di buon senso (una prova controlla che ogni numero e testo degli schemi dei dati abbia un massimo) e file malformati rifiutati senza blocchi (una prova costruisce file apposta per rompere il programma); minimo dei dati personali; il mandato "privacy e sicurezza di base" prima di qualunque dato vero - i dati veri sono di minori e di persone con disabilita'.
- 2026-10-18 - K-008 - Elenchi e impostazioni dell'azienda in un file proprio (aziende.json), una riga per azienda: tipi di attivita' dei turni (con "usa il mezzo"), tipi di assenza, tipi di fermo, competenze, norme del paese, ricovero vicino a casa (preferito, ammesso, mai), abbinamento autista-mezzo (nessuno, preferito, fisso). Separati dalle impostazioni del manifesto, che sono scelte di chi pianifica per tutto il pacchetto. Nel codice resta un solo tipo di base, "riposo" nella rotazione - in un consorzio ogni azienda ha la sua organizzazione; il mandato "orari di lavoro" aggiungera' qui la filosofia aziendale.
- 2026-10-18 - K-008 - Festivita' come dati (festivita.json: calendari delle feste di un paese o di un territorio, con la fonte, date "da confermare") e calendari che si combinano (calendari versione 2: un calendario aggiunge o toglie i giorni di altri calendari e delle festivita'). Ordine fisso: date tolte e sospensioni, date aggiunte, periodo, giorni tolti, giorni aggiunti, giorni della settimana e calendario di base. Un calendario che si combina con se stesso e' un errore (K-CTR-049), come il giro delle basi (K-CTR-016), e chi lo usa non e' segnalato anche "senza giorni" - "festivi" = domeniche piu' festivita'; il patrono vale per un comune e non per un altro; le date delle feste si scrivono una volta sola.
- 2026-10-18 - K-008 - Il turno del giorno e' l'unita' di base: un mezzo (preciso, il mezzo abituale, da assegnare, nessuno), corse intere o a pezzi (cambio dell'autista in un punto di cambio) e attivita' in ordine, luogo di inizio e fine, calendario; in un giorno valgono solo corse e attivita' il cui calendario vale. Inizio e fine si ricavano. Un turno ha un solo mezzo: cambio di mezzo e cambio dell'autista sono turni diversi. "Giornata della persona" e "giornata del mezzo" sono due viste degli stessi turni, mai scritte due volte. Riallineati Schedule, Driver ed Escort (tolti, non affiancati) - un dato solo per due modi di guardare la giornata (per il supervisore la "giornata macchina" e' quella dell'autista, per altre aziende quella del mezzo); concetti allineati a Transmodel (Duty, Block, Relief Point) e a GTFS block_id.
- 2026-10-18 - K-008 - Chi fa il turno: tre modi, vince il piu' preciso, turno per turno: assegnazione del singolo giorno, poi servizio fisso (con il suo calendario), poi rotazione. Se la persona prevista quel giorno non puo' (assenza, disponibilita', abilitazione o autorizzazione scaduta, prestito non valido) il turno e' scoperto: non si ripiega sul modo meno preciso e non si inventa nessuno. Lo stesso per il mezzo (fermo, distrazione scaduta, prestito non valido): turno senza mezzo - il programma registra e controlla le scelte dell'utente, la proposta di un sostituto e' un lavoro del calcolo futuro.
- 2026-10-18 - K-008 - Errori e avvisi sui turni: un dato che contraddice un altro o che e' sempre sbagliato (autista senza l'abilitazione per quel mezzo, mezzo senza l'uso e senza distrazione, persona in due turni insieme) e' un errore; un fatto con le date su un turno ricorrente e' un avviso (turno scoperto o senza mezzo, rimedio: un'assegnazione del singolo giorno); lo stesso fatto su un'assegnazione del singolo giorno e' un errore; un piano incompleto e' un avviso - un errore blocca kzero giornata, quindi una normale assenza non puo' essere un errore. I problemi uguali di molti giorni si scrivono una volta, con i giorni raggruppati in periodi (posizione stabile: riga della rotazione, servizio fisso, fatto, turno): con 500 persone l'elenco resta leggibile.
- 2026-10-18 - K-008 - La rotazione la sceglie ogni azienda: passi di un giorno o di un mese di calendario, lunghezza libera (1-1000), partenza, date di validita', una riga per persona con i turni di ogni passo o "riposo"; piu' rotazioni nello stesso anno e per gruppi diversi. Il ciclo si conta dalla partenza (anche prima) e non si ferma nelle vacanze ne' nei giorni senza turni; un passo con piu' turni vale per quelli il cui calendario vale quel giorno - cosi' si scrivono la tabella di 14 giorni di ALP, un 6+2, un ciclo di 3 giorni con il riposo che scorre o una rotazione mensile senza codice dedicato.
- 2026-10-18 - K-008 - Persone, abilitazioni, competenze e requisiti di guida come dati: persone.json (ruoli, rapporto con "altro", contratto collettivo, ore, disponibilita' rigida e preferenze morbide, costo orario, abilitazioni con scadenza, autorizzazioni del committente, competenze, prestiti con l'accordo); norme.json con le abilitazioni del paese e i requisiti per guidare (categoria, posti, rimorchio, uso; alternative come la D1 fino a 16 posti e 8 m), ognuno con la fonte e "da confermare" se incerto. Le norme valgono per l'azienda (aziende.json) - nessuna patente nel codice: in Germania ci sono altre abilitazioni (es. il P-Schein); un mezzo senza lunghezza non soddisfa un limite di lunghezza, per prudenza.
- 2026-10-18 - K-008 - Uso dei mezzi, distrazioni e vincoli di destinazione come dati: il mezzo ha l'uso della carta di circolazione, le autorizzazioni a un uso in piu' (la distrazione: ente, riferimento, date, prescrizioni) e l'eventuale vincolo di destinazione; gli usi ammessi per tipo di servizio li dice prima il regolamento del contratto, poi le norme dell'azienda del contratto, senza regola nessun uso richiesto. Mezzo senza nessuna autorizzazione a un uso ammesso = errore; distrazione scaduta quel giorno = fatto con la data - chi rilascia la distrazione cambia con il verso e il territorio; per il supervisore si rinnova ogni anno.
- 2026-10-18 - K-008 - Minimizzazione delle persone: nel livello "solo numeri" niente nomi, case, note delle persone ne' note scritte a mano di rotazioni, servizi fissi e assegnazioni (possono dire il motivo di un cambio); delle assenze solo il tipo e i giorni, mai la causa (il formato non ha un campo per scriverla); niente codice fiscale, telefoni, mail. Abilitazioni, disponibilita', ruoli e tipi di assenza sono dati personali: di base i messaggi e le uscite non li dicono; le competenze richieste sono dati particolari (possono far capire chi viaggia) - per pianificare servono i codici e le date, non le storie delle persone.
- 2026-10-18 - K-008 - Versioni dei file: un dato nuovo che sta meglio da solo va in un file nuovo (festivita, norme, aziende, persone, assenze, fermi, turni, rotazioni, servizi_fissi, assegnazioni, blocchi, tutti in versione 1); un file gia' su main che cambia prende una versione nuova con un file di schema nuovo (calendari 2, regolamenti 2, mezzi 2, servizi 2) e il programma continua a leggere la versione 1, provato con una copia congelata del demo del K-007 (tests/esempi/k007-demo). Lo stesso per le uscite che cambiano forma: controlla 2 (giorni dei problemi, riepilogo con mezzi, persone e turni), descrivi 3 (parametri di tipo valore, obbligatori, incompatibili); le versioni vecchie restano in docs/schema come "non piu' prodotte"; dimostrazione resta alla 2 perche' la forma non cambia. Per passare alla versione nuova di un file si scrive il nuovo numero in "schema_versione" e si aggiungono i campi nuovi: nient'altro cambia - i pacchetti gia' scritti restano validi e chi legge sa sempre cosa aspettarsi.
- 2026-10-18 - K-008 - kzero giornata non mostra nulla se il pacchetto ha errori nei dati (errore K-ERR-018 che rimanda a kzero controlla); gli avvisi non bloccano. Una data fuori dal periodo del pacchetto e un codice di persona o di mezzo che non c'e' sono errori dei parametri (K-ERR-016, K-ERR-017) - risultati falsati sono peggio di nessun risultato; la giornata rifa' i controlli ogni volta, anche se richiede qualche secondo con 500 mezzi.
- 2026-10-18 - K-008 - Pause a casa: tolti dal codice i valori fissi (5 km, 60 minuti, 10 km); la funzione riceve la regola come dato e senza regola (o senza le coordinate di casa) non giudica. La regola entrera' nei dati con il mandato "orari di lavoro"; ObjectiveWeights resta com'e' - nessun valore di regola nel codice, e una pausa giudicata con un numero inventato sarebbe un risultato falsato.
- 2026-10-19 - K-009 - Lettura blindata dei file: si legge solo un file normale (non un dispositivo, una "pipe", una cartella); un collegamento si segue solo se porta a un file normale dentro la cartella del pacchetto, confrontando i percorsi risolti (cosi' una cartella sincronizzata, o la cartella del pacchetto stessa come collegamento, funzionano); mai piu' di 256 MB: si legge fino al massimo piu' uno e ci si ferma, senza fidarsi della dimensione detta dal sistema; su Linux l'apertura non resta in attesa di una pipe (O_NONBLOCK) e si controlla il file davvero aperto. Una cartella con il nome di un file del pacchetto e' un errore proprio e il file conta come presente ma non letto (niente errori a catena). Nuovi codici K-CTR-088, 089, 090 e una variante di K-CTR-002 - un collegamento a /dev/zero faceva leggere il programma senza fine; un pacchetto preparato apposta non deve poter far leggere un file qualsiasi del PC.
- 2026-10-19 - K-009 - Riservatezza dei problemi: ogni controllo dichiara nel catalogo cosa rivela in se' (nessun dato, un dato personale, un dato particolare; variante per variante se serve) e conta il piu' riservato tra questo e la classe del dato in cui sta la posizione (la piu' riservata marcata lungo il percorso). Di base i problemi che rivelano un dato particolare non si elencano: una riga sola, senza codice ne' posizione, con quanti errori e avvisi sono e il rimedio; contano lo stesso (codice di uscita, giornata bloccata). Scartato l'elenco con il solo messaggio filtrato del K-007: il codice K-CTR-047 diceva da solo che un passeggero ha bisogno dell'assistente.
- 2026-10-19 - K-009 - Regola delle posizioni ricavata dagli schemi, non da un elenco di casi: di base una posizione si ferma prima del primo livello del percorso marcato personale o particolare (l'elemento comune piu' vicino); un elemento con tutti i dati personali (l'assenza, marcata tutta personale con il suo file) lascia il posto all'elemento comune a cui appartiene, indicato nello schema da "x-kzero-titolare" (la persona in persone.json); se non si trova, nessuna posizione. Un campo non previsto dallo schema prende la classe del suo contenitore (il nome di un campo scritto male non e' un dato e serve a correggerlo). La posizione completa si vede con il parametro della classe; il testo e il JSON (campo posizione_completa_con) dicono quale. Gli errori K-ERR, che non sanno quali parametri sono stati scritti, non nominano mai un file di soli dati personali. Uscita controlla 3 (la 2 resta come "non piu' prodotta"); le marcature nuove dello schema delle assenze non cambiano la sua forma, quindi la versione resta la 1 - "assenze.json /assenze/2" diceva che la persona e' assente, "/persone/2/abilitazioni/2" che e' scaduta una patente.
- 2026-10-19 - K-009 - kzero controlla dice quanti valori personali e particolari contiene il pacchetto (contati con le classi degli schemi, mai mostrati): di base i totali, file per file con --includi-dati-personali (il nome di un file di soli dati personali dice gia' qualcosa) - in caso di violazione bisogna sapere quali dati sono coinvolti per avvisare il titolare (GDPR art. 33).
- 2026-10-19 - K-009 - Luoghi sensibili: un luogo pubblico puo' essere segnato "sensibile" (dato comune, scelta di chi scrive i dati: un centro diurno si', un doposcuola di solito no; luoghi versione 2, la 1 si legge ancora). Quando un'uscita mostra il nome di un passeggero e non i dati particolari, il legame tra il passeggero e un luogo sensibile (salita, discesa, destinazione del suo gruppo, un luogo nominato nello stesso messaggio) diventa "riservato"; non riguarda autisti, assistenti e conteggi. I nomi liberi restano responsabilita' di chi scrive i dati (docs/sicurezza.md con esempi); il demo li tiene com'erano perche' i dati sono inventati e le prove li usano - il nome di un centro e' un dato pubblico, il legame con una persona e' un dato sulla salute di quella persona.
- 2026-10-19 - K-009 aggiunta 1 - Luoghi sensibili e case dei passeggeri: anche la casa di un passeggero (punto porta a porta con il nome o l'indirizzo) lo fa riconoscere, come il suo nome; con i dati personali e senza quelli particolari i luoghi sensibili diventano "riservato" in tutto l'"insieme" che li mostra con lui. Fin dove arriva l'insieme: tutto quello che l'uscita lega con i codici che mostra, perche' guardare un'altra riga o un altro turno non deve bastare. In kzero giornata e' l'intera giornata mostrata, in ogni vista: i turni sono legati dal mezzo (il turno dopo dello stesso mezzo), dai trasbordi (nel demo T-AUTO prende Casa Neri e consegna il trasbordo T-01 che T-DIS porta al centro), dall'assistente a bordo e dalla presa servizio della persona; un turno da solo lascerebbe leggere il centro nel turno vicino. In kzero dimostrazione sono servizi e corse insieme (legati dai codici dei servizi e dei trasbordi), non l'elenco dei luoghi, che non lega nessuno a un luogo. In kzero controlla e' il messaggio: ogni problema e' un fatto a se' e i messaggi non mostrano chi viaggia su quale corsa. Costo accettato: con i dati personali un luogo sensibile e' riservato anche in un turno della stessa giornata che non porta nessuno a casa; chi deve vederlo usa --includi-dati-particolari. Una regola sola nel codice (LegameSensibile, src/api/riservatezza.hpp) per tutte le uscite; "riservato" al posto di un codice non cambia la forma del JSON, per questo gli schemi delle uscite restano alla stessa versione.
- 2026-10-19 - K-009 - Prove di sicurezza nel controllo GitHub (GDPR art. 32 c. 1 lett. d): un lavoro compila tutto con AddressSanitizer e UndefinedBehaviorSanitizer (clang 18: gcc 13 da' un falso avviso "maybe-uninitialized" dentro <regex> con i sanitizer, e non si spengono avvisi) ed esegue tutte le prove fermandosi al primo problema; un lavoro fa il fuzzing con libFuzzer su 27 bersagli (ogni tipo di file del pacchetto, la riga di comando, date e orari), 20 secondi per bersaglio e piu' bersagli insieme (circa 5 minuti, come le prove normali: migliaia di file deformati per tipo a ogni proposta), partendo dai file del demo e con controlli di coerenza dei risultati. Il bersaglio di un file rilegge solo quel file (leggi_file) sul demo gia' letto: rileggere tutti i 25 file costava 40 ms a prova. Le ricerche lunghe si fanno in locale; ogni guasto diventa una prova normale (tests/fuzz/casi, rigiocato anche con i sanitizer) - un controllo che non si prova regolarmente non si sa se funziona.
- 2026-10-19 - K-009 - Protezioni del compilatore nelle versioni di rilascio per Linux (gcc o clang, senza sanitizer): -fstack-protector-strong, -fstack-clash-protection, -fcf-protection, _FORTIFY_SOURCE=3 (tolto e rimesso, perche' Ubuntu lo definisce gia'), _GLIBCXX_ASSERTIONS (controlli dei limiti nella libreria C++), PIE, -z relro -z now, -z noexecstack; ognuna solo se il compilatore la conosce (opzione KZERO_PROTEZIONI, attiva di base); una prova le ritrova nel programma compilato. Sono le opzioni raccomandate dalla guida OpenSSF per C e C++: costano poco e trasformano molti errori di memoria in un arresto invece che in un buco sfruttabile. Le equivalenti per Windows (/GS, /guard:cf, /DYNAMICBASE, /HIGHENTROPYVA, /NXCOMPAT) arriveranno con il programma per Windows.
- 2026-10-19 - K-009 - Elenco dei componenti in CycloneDX 1.5 JSON (docs/componenti.cdx.json), con tutte le dipendenze anche solo delle prove (GoogleTest, check-jsonschema e i suoi pacchetti con tutte le impronte); scope "required" per quello che entra nel programma, "excluded" per le prove. Scelto CycloneDX invece di SPDX (le guide tecniche per il Cyber Resilience Act, es. BSI TR-03183, accettano tutti e due): nato per la sicurezza dei componenti e letto dagli strumenti che cercano vulnerabilita' note; la 1.5 e' una versione stabile e diffusa (controllato in locale con lo schema ufficiale). Una prova controlla che coincida con le versioni e le impronte di CMakeLists.txt e di tests/strumenti/check-jsonschema.txt - chi compra K-Zero deve sapere cosa contiene; un elenco scritto a mano che non si controlla invecchia subito.
- 2026-10-19 - K-009 - Niente rete, provato: una prova legge i simboli importati dal programma compilato (Linux: nessuna funzione di rete, nessuna libreria di rete), una i sorgenti (nessuna intestazione o libreria di rete). Non sul programma compilato con i sanitizer, le cui librerie intercettano le funzioni di rete del sistema - "oggi nessun comando usa la rete" deve restare vero anche quando il codice cresce.
- 2026-10-20 - K-010 - Libreria di cifratura: libsodium 1.0.22 (ultima stabile; impronta SHA-256 dell'archivio fissata, firma dell'autore verificata sia con minisign sia con GPG) - criteri: revisione di sicurezza indipendente pubblicata, diffusissima (es. dentro PHP dalla 7.2), mantenuta dallo stesso autore da oltre dieci anni, licenza ISC (compatibile con la vendita), si compila su Linux (configure/make, con le sue prove "make check" a ogni compilazione) e su Windows (progetti per Visual Studio dentro l'archivio: li usera' il mandato del programma per Windows; oggi CMake si ferma con un messaggio chiaro su un sistema non POSIX), funziona con sanitizer e fuzzing (la libreria si compila senza strumenti, il codice di K-Zero che la usa si). Primitive usate come prescrive la documentazione e nient'altro: XChaCha20-Poly1305 (crypto_aead_xchacha20poly1305_ietf, nonce casuali di 24 byte), Argon2id (crypto_pwhash), X25519 sealed box (crypto_box_seal), HMAC-SHA-512-256 (crypto_auth), BLAKE2b (crypto_generichash), crypto_kdf, sodium_malloc. Niente schemi propri (risposta 1 dell'arbitro, punto a).
- 2026-10-20 - K-010 - Argon2id con 256 MiB e 3 passaggi per ogni fessura nuova (crypto_pwhash, un filo di calcolo) - RFC 9106 raccomanda 2 GiB e 1 passaggio, oppure, con meno memoria, 64 MiB e 3 passaggi: si sta sopra la seconda (quattro volte la memoria) senza chiedere 2 GiB a un PC d'ufficio; OWASP chiede almeno 19 MiB e 2 passaggi. Tempo misurato: circa mezzo secondo per apertura (0,47-0,53 secondi su un processore Xeon a 2,1 GHz, riga del DIARIO del K-010). Si accettano fessure da quei valori fino a 2 GiB e 10 passaggi (cosi' si possono alzare in futuro); sotto e' una fessura abbassata da fuori, sopra un tentativo di bloccare il PC: rifiutate prima di calcolare. Parametri scritti nel file per ogni utente. Solo le prove interne e il fuzzing usano parametri leggeri, con una politica che e' un argomento delle funzioni interne: il programma kzero non ha nessun parametro o variabile per cambiarla.
- 2026-10-20 - K-010 - Password come NIST SP 800-63B-4 (agosto 2025, sez. 3.1.1.2) per una password usata da sola: almeno 15 caratteri, fino a 256 (NIST: almeno 64), qualunque carattere (spazi e lettere accentate comprese), nessun obbligo di maiuscole, numeri o simboli, rifiuto delle password comuni (elenco di SecLists, licenza MIT, nell'elenco dei componenti; si tengono quelle di almeno 15 caratteri) e di quelle fatte solo di parole del contesto (programma, cassaforte, codici dell'utente e del pacchetto) o di ripetizioni e sequenze; normalizzazione NFC prima di calcolare la chiave (confermata dall'arbitro), cosi' la stessa password vale su Linux e su Windows (prova con la "e" accentata composta e scomposta). Mai come parametro ne' in una variabile d'ambiente: dal terminale senza eco (la nuova due volte) o, con --password-da-ingresso, dall'ingresso standard (una per riga, nell'ordine in cui il comando le chiede, senza conferma: la conferma serve contro gli errori di battitura). Nessun recupero e nessuna chiave di ripristino (tra le idee del DIARIO): un altro utente con tutti i permessi della persona le da' una password nuova.
- 2026-10-20 - K-010 - Valori della cassaforte legati per codice, mai per posizione - "un nome non deve mai finire sulla persona sbagliata". Un elemento con codice obbligatorio si riconosce dal codice; senza codice dalla chiave dichiarata nello schema ("x-kzero-chiave": turno e data di un'assegnazione del giorno, luogo di una fermata di un gruppo; le marcature non cambiano la forma dei file, quindi le versioni restano); solo se lo schema non dice niente (oggi nessun caso, una prova lo controlla sul demo) dall'impronta dei dati comuni e dall'ordine tra elementi identici. Codici o chiavi ripetuti sono ambigui (K-CTR-094), mai un numero d'ordine: la chiusura li rifiuta (riaperta, non torna identica: K-ERR-035). Un valore senza elemento, o anche in chiaro, ferma il file (errore di forma): con dati uniti a meta' i controlli sarebbero falsati.
- 2026-10-20 - K-010 - Permessi e chiavi (risposta 1 dell'arbitro): tre chiavi di livello (base, personali, particolari) con versione; per utente una coppia X25519 e una fessura con le sole chiavi dei suoi livelli, chiusa dalla chiave della sua password; quando si toglie un utente le chiavi dei livelli che aveva si rifanno, le vecchie vanno nella "storia" cifrata con la nuova e la nuova si consegna in una busta (crypto_box_seal) agli altri che hanno quel livello, senza conoscere le loro password. Punto b: intestazione autenticata con crypto_auth e una chiave derivata dalla chiave base (solo chi apre la cassaforte la conosce; rifatta quando si toglie un utente), non con una firma, la cui chiave pubblica starebbe nello stesso file. Punto e: l'elenco di chi ha i dati particolari (codici e chiavi pubbliche) e' autenticato anche con la chiave dei particolari, quello dei personali con la chiave dei personali: un utente con i soli dati personali conosce base e personali ma non puo' rifare l'autenticazione dei particolari, quindi chi ha i particolari scopre ogni permesso alzato o chiave pubblica cambiata prima di usare il file e prima di consegnare chiavi (punto c). Punto d: un cambio delle chiavi rifa' solo i livelli dell'utente tolto, e solo chi ha tutti i suoi permessi lo puo' togliere: chi ha i soli personali non tocca mai la chiave dei particolari. In piu': una busta vale solo se la storia del livello contiene la chiave che l'utente ha gia' nella fessura (preparata da chi aveva la chiave vecchia, non da chiunque conosca la chiave pubblica), e mai per un livello che l'utente non ha nella fessura: i permessi non si alzano con le buste. Resta (docs/sicurezza.md): un utente tolto che conosceva le chiavi vecchie e puo' ancora scrivere nella cartella puo' ingannare chi non ha piu' cambiato password dopo la sua uscita; non una copia vecchia rimessa al suo posto (punto g).
- 2026-10-20 - K-010 - Chi chiude diventa il primo utente con i permessi di tutte e due le classi, e le due chiavi dei dati esistono sempre (anche con una classe vuota) - le classi presenti in un pacchetto sono quasi sempre tutte e due (anche il "solo numeri" ha i conteggi delle carrozzine), e una classe vuota alla chiusura deve poter ricevere dati alla prossima richiusura. Non si toglie l'ultimo utente, l'ultimo che legge una classe (i dati si perderebbero: per togliere tutto c'e' kzero cancella), ne' l'ultimo con tutti e due i permessi: senza di lui nessuno potrebbe richiudere, cambiare la conservazione o cancellare.
- 2026-10-20 - K-010 - Uscita in chiaro (kzero esporta), richiusura, conservazione e cancellazione solo per chi ha tutti e due i permessi - l'uscita in chiaro serve a correggere e richiudere tutti i dati (una richiusura con una classe mancante la cancellerebbe), la conservazione e la cancellazione valgono per tutti i dati. Chi ha un solo permesso legge e controlla quello che puo', e gli altri controlli sono "non verificati".
- 2026-10-20 - K-010 - Ogni comando che scrive o cambia lo dichiara con --scrivi <cartella>, la stessa regola di sempre - "nessun comando scrive senza --scrivi" resta vera, e chi scrive il comando nomina proprio la cartella che cambia (una cartella nuova per chiudere e per l'uscita in chiaro, la cartella del pacchetto chiuso per utenti, password, conservazione, richiusura, cancellazione). I comandi che leggono (controlla, giornata, cassaforte, registro) prendono la cartella come argomento e scrivono soltanto la voce del registro, l'unica eccezione insieme all'orologio e al caso.
- 2026-10-20 - K-010 - Chiudere scrive sempre in una cartella nuova e non tocca l'originale - si scrive tutto in una cartella temporanea accanto (nome che comincia con "."), si riapre con la password e si confrontano i dati uniti con l'originale, solo allora la si rinomina con un'operazione sola: un'interruzione non lascia mai una cartella a meta' ne' file in chiaro e chiusi mescolati. L'originale lo cancella l'utente (il programma lo ricorda): le copie vecchie possono restare sul disco, per questo serve anche la cifratura del disco. La richiusura invece aggiorna la cartella chiusa (stessi utenti e registro): controllata in memoria prima di scrivere, poi cassaforte, file normali e per ultimo il manifesto con il numero della chiusura, cosi' un'interruzione si vede (K-CTR-093) e si ripara rifacendola.
- 2026-10-20 - K-010 - Registro degli accessi in un file accanto alla cassaforte (registro.kzr), non dentro - un comando che legge non deve riscrivere i dati; la cassaforte, quando si riscrive, ricorda l'ultima voce (ancora). Lo scrive e lo legge ogni utente (kzero registro), anche con un solo permesso: dentro ci sono solo codici degli utenti, ore, comandi e classi, mai i dati delle persone trasportate, e chi apre deve poter vedere chi altro ha aperto. Cifrato con una chiave derivata dalla chiave base, a catena con BLAKE2b. Prima la voce, poi i dati: se la voce non si scrive, nessun dato. Durata: quella della cassaforte, senza una durata piu' corta per le voci vecchie (EDPB 4/2019, punto 82): il registro e' la prova di chi ha visto dati che esistono ancora (GDPR art. 5 c. 2), e contiene solo i codici degli operatori; se servira' accorciarlo, una "voce di taglio" con quante voci sono state tolte e l'impronta dell'ultima tolta lo fara' senza rompere la catena.
- 2026-10-20 - K-010 - Blocco della cartella con flock sulla cartella stessa, scritture atomiche (file temporaneo, fsync, rename, fsync della cartella) - nessun file di blocco in piu' da gestire o da dimenticare; se il blocco non si puo' prendere (es. un disco di rete che non lo permette) il comando si ferma: mai scritture senza blocco. Windows (LockFileEx, ReplaceFile) con il suo mandato.
- 2026-10-20 - K-010 - Luoghi sensibili, punto 5 (a) del mandato (approvato dall'arbitro): si nasconde la persona, non il luogo. Regola precisa: il nome, la casa e gli altri dati personali di un passeggero legato a un luogo sensibile (e della sua casa) valgono come dati particolari per quella persona in tutte le uscite, non solo dove compare il centro; il centro si vede sempre. Con i soli dati personali al loro posto c'e' il codice, che nessuna uscita lega mai al nome; nella cassaforte stanno con i particolari, quindi chi non ne ha il permesso non li decifra. (Cambiato dall'aggiunta 1 del 26/10: nella cassaforte stanno in una sezione a parte che si decifra solo con tutti e due i permessi.) Un luogo "riservato" diceva comunque che la destinazione era sensibile, e non reggeva tra uscite diverse.
- 2026-10-20 - K-010 - Punto 5 (b) del mandato: il punto porta a porta in se' lascia capire un servizio per disabili dove il porta a porta e' di regola dei servizi speciali (es. Trentino), non dappertutto (es. scuolabus in campagna). K-Zero e' universale: e' una scelta dell'azienda nei dati, il campo obbligatorio "porta_a_porta_sensibile" del manifesto versione 2 (senza valore predefinito: chi passa alla versione 2 sceglie). Con true tutte le case porta a porta e i loro passeggeri valgono come legati a un luogo sensibile; il demo dice true.
- 2026-10-20 - K-010 - Permessi nelle uscite e "non verificato": --includi-dati-* oltre i permessi e' un errore (K-ERR-023), controllato prima di chiedere la password e di nuovo dopo l'apertura. Ogni controllo dichiara nel catalogo le classi che usa per giudicare altro; per chi non apre una classe sono "non verificati" quei controlli e i problemi che stanno (o rivelano) in dati di quella classe: non si mostrano e non si contano, e il resoconto li elenca. Tutti i controlli fatti sul piano del giorno (chi fa i turni e con quali mezzi) richiedono le due classi, perche' il piano dipende da assenze e abilitazioni (personali) e dagli usi richiesti per tipo di servizio (particolare). Una prova confronta, su 375 pacchetti (demo, modifiche delle prove sul programma, modifiche mirate ai dati riservati), i problemi verificabili di ogni tipo di utente con quelli di chi ha tutti i permessi: devono essere identici.
- 2026-10-20 - K-010 - Eccezioni a "stesso input = stesso output", le sole: l'orologio del PC (ora del registro, data di conservazione passata), il caso (chiavi, sali, nonce, codice di una cassaforte nuova: le uscite restano uguali, i byte della cassaforte no) e le scritture del registro. Le prove sul programma vero controllano forma e ordine delle voci (ora e codice nuovo sostituiti prima del confronto); un'ora fissa, Argon2id leggero e password date solo nelle prove interne, attraverso un "ambiente delle prove" dell'API che nessun parametro del programma raggiunge: si prova lo stesso programma che si consegna.
- 2026-10-20 - K-010 - Memoria: chiavi, password e testi decifrati in memoria di libsodium (sodium_malloc: pagine di guardia, bloccata dove il sistema lo permette, azzerata alla fine); quando si apre una cassaforte il processo non scrive core dump (limite a 0 e non "dumpable", Linux; non con AddressSanitizer, che ne ha bisogno per le sue prove). I dati uniti restano nelle strutture normali del programma fino alla fine del comando: scritto tra i rischi, senza promettere di piu'.
- 2026-10-26 - K-010 aggiunta 1 - Dati legati a un luogo sensibile (nome, casa, indirizzo, coordinate di chi ci va) decifrabili solo con i permessi dei dati personali e particolari insieme (richiesta dell'arbitro, 26/10): prima stavano con i particolari, e chi aveva i soli particolari li decifrava. Metodo: una terza sezione della cassaforte, "dei legati", cifrata (XChaCha20-Poly1305) con una chiave ricavata dalle due chiavi di classe con HKDF-SHA256 di libsodium (crypto_kdf_hkdf_sha256_extract ed expand, RFC 5869): materiale = la chiave derivata 5 di ciascuna, una dopo l'altra; sale = l'inizio del file con il codice della cassaforte; contesto "KZ-CASSA dati legati"; dati associati con le versioni di tutte e due le chiavi. Perche' questo: servono davvero tutte e due le chiavi (senza una delle due, 256 bit del materiale sono sconosciuti e l'altra da sola non ricava niente); solo primitive di libsodium, usate come le documenta (HKDF serve proprio a ricavare una chiave da piu' segreti); nessuna chiave in piu' da custodire, consegnare o rifare: la chiave segue da sola le chiavi di classe. Scartati: cifrare due volte, una con ogni chiave (stessa sicurezza, ma due passaggi, due nonce e un ordine da documentare); una quarta chiave di livello "legati" per chi ha tutti e due i permessi (un'altra chiave con versioni, buste e storia, e un utente con i due permessi ma senza quella chiave sarebbe uno stato in piu' da controllare); lo XOR delle due chiavi (non e' una funzione di derivazione). Formato ancora nella versione 1 (non e' su main): copia congelata rifatta.
- 2026-10-26 - K-010 aggiunta 1 - Togliere un utente richiede ora i permessi dei dati personali e particolari, anche per togliere chi ne aveva uno solo - conseguenza della richiesta dell'arbitro di ricifrare i legati a ogni cambio di una delle due chiavi: per ricifrarli servono tutte e due. Scartata la ricifratura rimandata (i legati restano con le chiavi vecchie finche' non li riapre chi ha tutti e due i permessi): non scoprirebbe i dati a chi e' stato tolto, perche' gli mancava l'altra chiave, ma lascerebbe la sezione legata a versioni vecchie delle chiavi (uno stato in piu' da tenere e da provare) e non rispetta la richiesta. Costo: chi ha un solo permesso non toglie piu' nessuno; lo fa chi ha tutti e due i permessi, che c'e' sempre (non si toglie l'ultimo).
- 2026-10-26 - K-010 aggiunta 1 - Avvisi sulle password nel catalogo dei controlli: K-CTR-098 (chiavi nuove ricevute in una busta: ogni apertura lo ricorda finche' l'utente non cambia la password), K-CTR-099 (dopo togli-utente), K-CTR-100 (password scritta da un altro: dopo aggiungi-utente e password --per-utente) - i testi stanno in un posto solo, con un codice fisso che programmi e AI riconoscono, e sono gli stessi in testo e in JSON. Non sono problemi dei dati del pacchetto ma della cassaforte, come K-CTR-097 (data di conservazione passata): il catalogo dei controlli e' l'unico catalogo di avvisi con codice e testo. In kzero controlla stanno tra i problemi, come K-CTR-097; nelle altre uscite in un elenco di avvisi {codice, messaggio} (le indicazioni del comando, fuori dal catalogo, con codice null). Per coerenza anche la data di conservazione passata usa ora in tutte le uscite il testo del catalogo (prima i testi erano tre). Il programma avvisa, non obbliga: una password da cambiare non blocca nessun comando. K-CTR-100 compare solo nell'uscita del comando, a chi ha scritto la password: il file non dice chi ha scritto una fessura, e ricordarlo al nuovo utente alla sua prima apertura chiederebbe un dato in piu' nel formato (proposta per un mandato futuro).
- 2026-10-26 - K-010 aggiunta 1 - Cambio della password, anche per se': coppia X25519 nuova (prima restava la stessa) - senza, l'avviso darebbe una sicurezza falsa: chi conosceva la password vecchia (es. un utente tolto) e con quella ha aperto la fessura conosce la chiave segreta X25519 di allora, e con la stessa coppia aprirebbe le buste dei prossimi cambi delle chiavi anche dopo il cambio di password. La chiave pubblica sta negli elenchi autenticati dei livelli: chi cambia la propria password ha le chiavi dei suoi livelli e li rifa'.
- 2026-10-27 - K-011 - Categorie di tempo: ogni minuto di un turno e' guida, altre mansioni, disponibilita', reperibilita', interruzione o riposo (il tempo fuori dai turni). Le corse sono guida; ogni tipo di attivita' ha la sua categoria (`attivita[].tempo`, obbligatoria in aziende.json versione 2) e le soste non scritte tra due elementi quella scelta dall'azienda (`impostazioni.soste_non_scritte`, obbligatoria nella versione 2: fino a N minuti una categoria, oltre un'altra). Ogni legge dice poi quali categorie conta come lavoro (`conteggio_lavoro`) - le leggi contano lo stesso tempo in modi diversi (la L. 138 conta la disponibilita', il D.Lgs. 234 no): solo con le categorie scritte una volta nei dati dell'azienda il programma puo' contarlo come vuole ogni legge, senza sapere niente delle leggi. Versione 1 leggibile: le categorie mancano e il programma le presume con prudenza, la piu' favorevole nella lettura certa (nessun errore inventato) e la meno favorevole in quella prudente (solo avvisi), con un avviso per azienda (K-CTR-101).
- 2026-10-27 - K-011 - Tipi di regola: un elenco chiuso nel nucleo (conteggio del lavoro, lavoro massimo, guida di fila, guida massima, riposo giornaliero, riposo settimanale, lavoro continuo e pause, lavoro notturno, giornate massime, ampiezza massima, giorni di fila); ogni regola nei dati ha il tipo, la famiglia (guida, riposi, lavoro, notturno, giornate), i numeri e la fonte; quanti giorni guarda e' un campo della regola (giornata, tra due riposi, settimana, due settimane, mese, media su N settimane o mesi). Perche' un elenco chiuso: il programma deve sapere come si conta (cosa azzera la guida di fila, come si riconosce un riposo frazionato); una formula libera nei dati sarebbe un linguaggio da inventare, da provare e da far scrivere al supervisore. Un tipo nuovo arriva con un mandato, come i controlli K-CTR. Una regola scritta in modo che il programma non puo' contare (es. due conteggi del lavoro nello stesso regime) e' un errore nei dati (K-CTR-126).
- 2026-10-27 - K-011 - Lettura certa e prudente: ogni regola ha i suoi numeri ("lettura certa") e, se la legge si puo' leggere in modo piu' severo, una lettura prudente (`prudente`). Il programma valuta ogni persona in due mondi: certo (letture certe, solo i regimi che valgono con certezza, categorie presunte favorevoli) e prudente (letture prudenti, anche i regimi da confermare, categorie sfavorevoli). Violazione nel mondo certo = errore; solo nel prudente = avviso, con i motivi (il rapporto, il tipo di servizio, i km, la lettura...). Un terzo mondo (letture certe con l'applicazione prudente) serve solo a dire se un avviso viene dalla lettura o dall'applicazione. Perche': "la legge certa e' un errore, quella da confermare un avviso" diventa una regola sola per tutti i tipi di regola; e un avviso dice sempre cosa va chiesto al consulente.
- 2026-10-27 - K-011 - Regimi e loro somma: un regime (una legge o un contratto collettivo) vale per una persona in un giorno secondo i dati (`si_applica`: ruoli, rapporti, contratti collettivi, tipi di servizio, persone trasportabili, km del percorso, ciascuno con i valori certi e quelli da confermare; `esclusioni` delle corse). Tutti i regimi che valgono si controllano insieme, ognuno con le sue regole: la persona deve rispettarli tutti. Un regime puo' escluderne un altro per alcune famiglie (`esclude`: nelle settimane del Reg. 561 la L. 138 non vale per guida e riposi; per il lavoro resta da confermare). Estensione: una corsa che fa valere il regime lo porta su tutta la settimana per le famiglie dette (nota INL 61/2021); la fa scattare solo una corsa, non una giornata senza corse (che per un regime con condizioni sulla corsa vale da confermare, mai "nessuna legge" ne' certa). Persone trasportabili = posti + posti in piedi + il conducente: se il limite si supera solo contando i posti in piedi, da confermare. Perche': le leggi italiane si sovrappongono (L. 138, 561, 234) e decidere a mano quale prevale sarebbe una scelta del programma, non dei dati.
- 2026-10-27 - K-011 - Percorso della corsa: i km dal primo all'ultimo passaggio (pieni e vuoti dentro la corsa) oppure i km totali della scheda. Se manca un tratto il percorso non e' noto: una condizione sui km (es. linea fino a 50 km) diventa "non determinabile", si controlla con prudenza (avviso K-CTR-102 e avvisi delle regole) e il regime non diventa mai "non vale" per un dato mancante. Perche': i km mancanti non devono mai togliere una legge.
- 2026-10-27 - K-011 - Errori del piano ed errori nei dati (punto 8 del mandato): ogni controllo del catalogo dice se e' un problema "del piano" (una violazione delle regole sugli orari, K-CTR-110 ... 125) o "nei dati". Solo gli errori nei dati bloccano kzero giornata e kzero ore (K-ERR-018); gli errori del piano si contano a parte, tengono l'uscita 1 di kzero controlla e compaiono in testa alle due uscite ("15 errori, 15 del piano, che non bloccano"). Perche': servono proprio a correggere quegli errori; un piano con una violazione e' falsato solo nel punto della violazione, non nei suoi calcoli. Proposta per un mandato futuro (non cambiata ora): anche alcuni errori del K-008 sono del piano e non dei dati (es. una corsa in due turni, K-CTR-062; un mezzo in due turni che si sovrappongono, K-CTR-064; una persona in due turni che si sovrappongono, K-CTR-063): si potrebbero mostrare nella giornata segnati, invece di bloccarla. Va deciso caso per caso, perche' alcuni rendono davvero falsa la giornata (es. un mezzo in due luoghi).
- 2026-10-27 - K-011 - Tolti HomeBreakRule, check_home_breaks e il peso della pausa in ObjectiveWeights: la pausa a casa con il raggio da casa e' superata dalla chiave del rientro (supervisore, 20/10), che sta nei dati dell'azienda e della persona e si giudica con fermo minimo, fattore della guida e km. Due modi di dire la stessa cosa sarebbero valori e concetti doppi; i pesi delle preferenze arriveranno con il calcolo, senza nessun peso che premi km o fretta (art. 10 del Reg. 561).
- 2026-10-27 - K-011 - Contratti collettivi nelle norme, come regimi del tipo "contratto collettivo" che valgono per chi ha quel contratto (`si_applica.contratti_collettivi`); la persona dice il suo (`contratto_collettivo`, dato personale). Si scrivono con gli stessi tipi di regola della legge e si sommano alla legge. Perche': un contratto collettivo e' come una legge piu' stretta per un gruppo di persone; un formato a parte duplicherebbe tutto. Il contratto della persona (ore previste e massime) resta in persone.json: ore massime limite rigido, ore contate come le conta il regime che vale quel giorno (il piu' basso tra quelli certi nella lettura certa, il piu' alto nella prudente); senza nessun regime guida, altre mansioni e disponibilita' sul posto (mandato, punto 4).
- 2026-10-27 - K-011 - Le scelte dell'azienda e della persona (`scelte_orari`) usano i tipi di regola che hanno senso per un'azienda (lavoro massimo, guida massima, ampiezza, riposo tra due giornate, giorni di fila) con la forza (preferenza o limite); la persona vince sulla stessa voce dell'azienda. Non c'e' una voce nuova per la pausa massima o la fascia oraria: restano le preferenze del K-008 (`pausa_massima`, `fascia_oraria`), per non avere due modi di dire la stessa cosa. Un'assegnazione del singolo giorno oltre un limite e' un avviso (la scelta dell'utente vince), come nel K-008.
- 2026-10-27 - K-011 - Riposo settimanale: ogni riposo conta in una sola settimana (561 art. 8 c. 9) e una settimana con un riposo regolare non ha bisogno di altri; un riposo ridotto va compensato solo se e' davvero un riposo settimanale (quello della sua settimana, oppure quello senza il quale il successivo comincerebbe oltre i 6 periodi di 24 ore). Tra le scelte possibili il programma prende quella con meno violazioni, poi meno cumuli, poi meno riposi ridotti. Perche': un riposo di 40 ore a meta' settimana, in una settimana che ha gia' il riposo regolare del fine settimana, e' solo un riposo lungo; contarlo come ridotto dava avvisi falsi (6 nel demo, 84 nella prova di scala).
- 2026-10-27 - K-011 - Parametri di kzero ore: --data per un giorno, oppure --dal e --al insieme. --data con --dal o --al e' il conflitto dei parametri gia' esistente (K-ERR-015, dalla tabella dei comandi, come --persona con --mezzo); nuovi K-ERR-039 (periodo che finisce prima di cominciare) e K-ERR-040 (periodo non scritto o scritto a meta'). Le date fuori dal periodo del pacchetto restano K-ERR-016. La settimana degli orari va da lunedi' 00:00 a domenica 24:00 per tutte le leggi del demo (per la L. 138 da confermare).
- 2026-10-27 - K-011 - Riservatezza degli orari: rapporto, contratto collettivo, ore e limiti della persona, scelte e chiave del rientro della persona, giornate a chiamata sono dati personali; "quale legge vale per la persona" e' personale quando il regime dipende dal rapporto o dal contratto collettivo (di base "un regime riservato"); il tipo di servizio della corsa e l'essere un servizio occasionale sono particolari (anche come motivi di un avviso: "c'e' un motivo riservato"). I giorni del piano (quando una persona lavora) sono dati comuni, come nel K-008. Per chi non puo' aprire i dati personali o quelli particolari, leggi, lavoro contato, rientri e problemi degli orari sono "non verificati": servono tutte e due le classi.
- 2026-10-27 - K-011 - kzero ore costruisce il documento una persona alla volta (testo e JSON uguali: il testo si scrive dal JSON della persona) e il resoconto del nucleo tiene i dati di ogni corsa una volta sola al giorno: un anno di 1.320 persone resta sotto 1,5 GB in testo. L'uscita resta pronta in memoria prima di essere scritta (con un errore il risultato resta vuoto): per un anno intero di tutte le persone in JSON servono circa 3,4 GB, quindi si consiglia di chiedere un mese o una persona alla volta (DIARIO.md).
- 2026-10-28 - K-011 aggiunta 1 - Lavoro per il contratto della persona e scelte sul lavoro massimo: i conteggi possibili sono quelli dei regimi che valgono con certezza, quelli dei regimi da confermare e, se nessun regime vale con certezza, quello senza regime; nella lettura certa conta il piu' basso, in quella prudente il piu' alto. Errore solo se tutti superano il limite, altrimenti avviso con il motivo. Perche' (caso dell'arbitro): un regime da confermare puo' contare meno di quello certo o del lavoro senza regime, e un errore deve essere certo con ogni lettura possibile.
- 2026-10-28 - K-011 aggiunta 1 - Un regime che prende le condizioni sulla corsa da un altro (`come_regime`, il D.Lgs. 234 dal Reg. 561) nei giorni in cui l'altro vale solo per l'estensione alla settimana vale come dice il dato `estensione_come_regime` (`da_confermare` di base, oppure `vale`), con il motivo nell'uscita. Perche': la nota INL 61/2021 parla del 561; che il 234 la segua non e' scritto, quindi e' una domanda per il consulente (REGOLE.md) e nel frattempo un avviso, mai un "non vale" muto ne' un errore.
- 2026-10-28 - K-011 aggiunta 1 - Guida delle corse escluse: per le regole di guida di un regime, la guida delle corse che il regime esclude conta come dice il dato `guida_delle_corse_escluse` (lettura certa e prudente); nel demo per il Reg. 561 altre mansioni nella certa (art. 6 c. 5; guida TRACE II; chiarimento n. 5 ad ANAV) e guida nella prudente, con un avviso. Per il conteggio del lavoro resta lavoro. Un trasferimento a vuoto segue la corsa a cui serve (quella dopo se arriva dove comincia, altrimenti quella prima se parte da dove finisce; se non si capisce, da confermare). Perche': e' una lettura della legge, quindi un dato con la fonte; il legame dei trasferimenti con i luoghi evita di indovinare.
- 2026-10-28 - K-011 aggiunta 1 - Esclusioni con `insieme_a`: una voce di esclusione vale per i suoi tipi solo se la corsa ha anche uno di quei tipi. Demo, dal consulente (supervisore 28/10): scolastico fino a 50 km escluso con certezza; disabili insieme allo scolastico esclusi con certezza; solo disabili ancora da confermare. Perche': chi sale in piu' su una corsa scolastica non cambia il tipo di servizio, ma un servizio solo per disabili resta un dubbio; con una voce sola per tipo non si potevano dire le due cose.
- 2026-10-28 - K-011 aggiunta 1 - Persona in prestito (turno di un'altra azienda): valgono le scelte sugli orari della sua azienda e le sue; soste non scritte e chiave del rientro sono dell'azienda del turno; le leggi si sommano su tutta la giornata. Perche': le scelte sugli orari sono un patto tra la persona e chi la impiega; soste e rientro dicono come l'azienda del turno organizza il suo turno. Il supervisore potra' cambiarlo con un "modo consorzio" (prova Orari.persona_in_prestito_scelte_della_sua_azienda).
- 2026-10-28 - K-011 aggiunta 1 - OUT o tachigrafo (supervisore 28/10): la scelta sta in aziende.json versione 2 (`modo_corse`), non in un file nuovo, perche' e' un'impostazione dell'azienda come le altre; per tipo di servizio, servizio o corsa, vince la piu' precisa. Il tachigrafo fa valere il regime "per scelta dell'azienda" con la forza di una scelta (preferenza o limite, come `scelte_orari`), anche con l'estensione alla settimana: le sue violazioni hanno codici loro (K-CTR-127 e 128) e non sono mai errori di legge, perche' la legge non le chiede; dove vale la legge, vale la legge e la stessa violazione non si ripete. La L. 138 resta sopra (una scelta non toglie una legge). OUT dove la legge vuole il regime non vale (avviso K-CTR-132). Corse con scelte diverse: impostazione `tipi_diversi` (di base la piu' prudente, il tachigrafo) con l'avviso K-CTR-133.
- 2026-10-28 - K-011 aggiunta 1 - Dichiarazione e forzatura dell'azienda: la dichiarazione (solo dove l'esclusione e' da confermare) rende l'esclusione certa, con una nota sola (K-CTR-131); la forzatura cosciente (dove con i dati scritti vale la legge) fa pianificare come ha scelto l'azienda: nella lettura certa il regime non vale, in quella prudente si', quindi il rischio sono avvisi con il motivo "forzatura dell'azienda" e un riassunto per corsa o servizio (K-CTR-130); la forzatura stessa e' sempre un avviso visibile (K-CTR-129) e si vede nel modo della corsa in kzero giornata e kzero ore. Motivo e chi l'ha scritta sono dati personali; la data no; `fino_al` facoltativo. Perche': "ogni scelta dell'utente vince" (13/10), ma il programma non dice mai "regolare" su una scelta contro i dati scritti.
- 2026-10-28 - K-011 aggiunta 1 - Riservatezza del modo delle corse: il modo (OUT o tachigrafo) e la forza sono dati comuni; "da dove viene" e' un dato particolare quando viene dal tipo di servizio (rivela il tipo); l'avviso della scelta OUT che non vale per tipo (K-CTR-132) e quello delle scelte diverse tra tipi (K-CTR-133) sono particolari. Perche': il tipo di servizio di una corsa e' particolare dal K-011; la scelta per servizio o per corsa non lo rivela.
- 2026-11-03 - K-011 aggiunta 2 - La dichiarazione dell'azienda (modo delle corse) e' un dato particolare (decisione dell'arbitro): c'e' solo dove l'esclusione dal regime e' da confermare (oggi il servizio solo per disabili), quindi dice il tipo di servizio. Va nella cassaforte; di base K-CTR-131 si conta soltanto e la riga del modo non la nomina (JSON "riservato" su ogni corsa, che ci sia o no). La forzatura resta comune e sempre visibile (decisione del supervisore): non dice il tipo.
- 2026-11-03 - K-011 aggiunta 2 - Regola della separazione, ricavata dagli schemi: un campo personale dentro un dato particolare va tra i legati (tutti e due i permessi), come nome e casa di chi va in un luogo sensibile (K-010 aggiunta 1). Perche': un permesso solo non deve dare insieme chi e il dato particolare. Oggi l'unico caso sono motivo e chi della dichiarazione; cassaforti esistenti e copia congelata k010 non cambiano. Un elemento marcato intero non puo' contenere campi dell'altra classe riservata: una prova lo controlla sugli schemi, perche' l'elemento andrebbe intero a chi non ha quel permesso.
- 2026-11-03 - K-011 aggiunta 2 - Modo delle corse e tipo di servizio (arbitro): tutto quello che dipende dalle scelte per tipo di servizio (che ci siano, che manchino, cosa dicono) e' un dato particolare. Senza i dati particolari ogni corsa senza una scelta propria o del suo servizio ha la stessa riga ("per un dato particolare"), se l'azienda ha almeno una scelta per tipo, anche quando per il suo tipo non c'e' nessuna scelta: cosi' la corsa senza riga non dice "e' quella per disabili". Con i dati particolari si vede tutto, anche "nessuna scelta, decide la legge". K-CTR-132 variante 4 (scelte diverse tra i tipi) e' particolare. Le righe dei regimi di legge che dipendono dal tipo di servizio (allora "da confermare (per un dato particolare)") sono riservate dal K-013 (sotto).
- 2026-11-03 - K-011 aggiunta 2 - Regimi seguiti per scelta (tachigrafo) e tipo di servizio (decisione dell'arbitro, due condizioni): (1) mai sparire in silenzio: per ogni persona che lavora per un'azienda con una scelta del tachigrafo per tipo di servizio (la sua, o quella di un suo turno nel periodo del pacchetto), senza i dati particolari una riga fissa "Regimi seguiti per scelta dell'azienda: riservati (dato particolare; --includi-dati-particolari)", sempre, che quei regimi valgano o no nel periodo (la sua presenza non dice niente); (2) niente casi a meta': in quelle aziende, senza i dati particolari, il regime per scelta e' riservato tutto (riga, guida contata, tipo del riposo, "per legge"; K-CTR-127 e 128 si contano soltanto), anche la parte che viene da scelte per servizio o per corsa; la riga del modo di quelle scelte resta visibile. Nelle aziende senza scelte del tachigrafo per tipo si vede tutto come prima. Il regime per scelta non entra nel lavoro contato ne' nel contratto, quindi nient'altro lo rivela.
- 2026-11-03 - K-011 aggiunta 2 - Testi veri: i messaggi di K-CTR-129 e 131 dicono solo cose vere in ogni caso ("si fa OUT per scelta cosciente dell'azienda, qualunque cosa dicano i dati scritti"; "Se con i dati scritti vale il regime...", "Se l'esclusione e' da confermare..."). Quando, calcolando gli orari, una forzatura o una dichiarazione non cambia niente nel periodo del pacchetto, il programma lo dice (K-CTR-134 e 135; il supervisore: il programma deve dire all'azienda quando sbaglia). La forzatura cambia qualcosa solo dove con i dati scritti la legge vuole il regime con certezza: dove e' da confermare resta da confermare, e lo strumento giusto e' la dichiarazione (l'avviso lo dice).
- 2026-11-03 - K-011 aggiunta 2 - kzero controlla, giornata e ore divisi in lettura della cartella e lavoro su un pacchetto gia' letto (controlla_su, giornata_su, ore_su), cosi' le prove interne lanciano i comandi su un pacchetto in memoria, come lo riceve un utente con permessi parziali, per tutti i pacchetti delle prove. Una prova controlla che ogni campo personale o particolare degli schemi compaia in almeno uno di quei pacchetti: un campo nuovo senza dati di prova la fa diventare rossa.
- 2026-11-04 - K-012 - Tipo di servizio `ncc` (noleggio con conducente: gite, turismo, eventi, matrimoni) in ogni elenco dei tipi dei file e delle uscite: servizi 3, norme 3, regolamenti 3, mezzi 3, aziende 3; uscite dimostrazione 3 e ore 2 (giornata ha il tipo come testo libero). Il tipo dice la natura del servizio, non la licenza del mezzo: gruppi formati su iniziativa del cliente o dell'azienda, anche se si ripetono; un trasporto con tragitto e frequenza fissi per una categoria di persone (es. operai casa-lavoro) e' un servizio regolare specializzato anche con un mezzo da noleggio, e non e' `ncc` [Probabile: Reg. (CE) 1073/2009 art. 2, come il Reg. (CE) 12/98 art. 2]. Le versioni vecchie si leggono ancora e `altro` resta `altro`, mai `ncc` da solo - senza la riga sulla natura una navetta di operai scritta `ncc` diventerebbe un servizio occasionale certo per il Reg. 561; senza versioni nuove un file vecchio cambierebbe significato.
- 2026-11-04 - K-012 - La categoria ricavata "ibrido" si chiama "promiscuo" (supervisore, 3/11), in tutte le uscite, nei messaggi e nei documenti; le righe vecchie di DECISIONI.md e DIARIO.md restano come sono (storia). Valore JSON cambiato = dimostrazione versione 3. L'alimentazione "ibrido" dei mezzi resta: e' un'altra cosa - la stessa parola per due cose diverse confondeva.
- 2026-11-04 - K-012 - Categoria della corsa per l'NCC: un solo servizio NCC = NCC, qualunque siano i gruppi (una gita scolastica porta studenti ma e' NCC: il supervisore mette le gite nell'NCC; chi sale non cambia il tipo); piu' servizi sulla stessa corsa = promiscuo anche se uno e' NCC; una corsa senza servizi (errore K-CTR-034) prende i servizi dei suoi gruppi solo per riconoscere l'NCC (un servizio NCC = NCC, piu' servizi con un NCC = promiscuo), altrimenti come prima - per gli altri tipi nulla cambia (gruppi misti = promiscuo). Le leggi sugli orari guardano sempre i tipi dei servizi della corsa, non la categoria.
- 2026-11-04 - K-012 - Servizi occasionali tipo per tipo (norme versione 3, `servizi_occasionali.tipi_servizio` con `certi` e `da_confermare`, come `si_applica`, e la `fonte`): nel demo l'NCC certo, `altro` da confermare [Probabile: Reg. (CE) 1073/2009 art. 2, occasionali = non regolari]. La versione 2, con un solo `da_confermare` per tutto l'elenco, si legge mettendo tutti i tipi tra i certi o tutti tra quelli da confermare - "altro" non e' piu' per forza una gita: il confine con il servizio regolare specializzato resta una domanda per il consulente (REGOLE.md, domanda 11), mentre l'NCC no.
- 2026-11-04 - K-012 - Un trasferimento a vuoto segue la corsa a cui serve anche per le regole dei servizi occasionali (l'interruzione di 15 + 15 minuti del Reg. 561 art. 7), con la stessa regola della guida delle corse escluse (K-011 aggiunta 1: quella dopo se arriva dove comincia, altrimenti quella prima se parte da dove finisce; se non si capisce, da confermare). Trovato strada facendo nel pacchetto di prova: un turno NCC che comincia con il trasferimento dalla rimessa non poteva mai usare il 15 + 15, e il programma dava un errore falso - un errore deve essere certo con ogni lettura.
- 2026-11-04 - K-012 - Committenti privati in un elenco a parte di committenti.json versione 2 (`committenti_privati`: codice e codici esterni comuni, nome e nota personali), come i luoghi privati accanto ai luoghi pubblici. Scartati un campo del nome per gli enti e uno per i privati nello stesso elenco (due campi per la stessa cosa e un elemento che puo' averli tutti e due) e un campo che cambia classe secondo un altro valore (es. `privato: true`): le classi restano ricavate dagli schemi, campo per campo, per le uscite, i messaggi, le posizioni e la cassaforte. I codici sono unici tra i due elenchi (un contratto nomina il committente per codice); nel "solo numeri" il privato resta con il solo codice (K-CTR-019, due varianti nuove). Mai telefono, mail o codice fiscale: il formato non li ha.
- 2026-11-04 - K-012 - Il nome di un committente privato segue la regola dei passeggeri (K-010 aggiunta 1), estesa in `LegameSensibile` e non scritta una seconda volta: e' legato (nella cassaforte tra i legati, nelle uscite solo con i dati personali e particolari insieme) se un servizio di un suo contratto ha gruppi, fermate o passeggeri in un luogo sensibile, una corsa che ci passa (anche con i trasbordi) o, con `porta_a_porta_sensibile`, case porta a porta; altrimenti e' personale, come il nome di un passeggero di un servizio per disabili diretto a una scuola (il tipo resta particolare). Gli enti mai - noleggiare per andare a un centro diurno dice la salute di chi noleggia (o di un suo familiare) come salirci; il marcatore degli schemi e' lo stesso (`x-kzero-trasportato`, valore `committente`), cosi' la separazione della cassaforte non cambia.
- 2026-11-04 - K-012 - Il nome del committente nelle uscite: giornata versione 4 e dimostrazione 3 hanno `nome_committente` per ogni servizio, filtrato (ente sempre; privato: di base il codice, il nome con il permesso dei dati personali, se legato solo con tutti e due); in testo "committente CODICE \"nome\"" (decisione chiesta prima di scrivere il codice: risposta "nome nelle uscite"). Il nome non si perde mai (supervisore): il titolare e i delegati con i permessi vedono sempre nome e cognome, gli altri il codice - prima nessuna uscita mostrava il nome di un committente, e con la cassaforte i tre tipi di utente non avrebbero visto il cliente privato da nessuna parte tranne l'uscita in chiaro.
- 2026-11-04 - K-012 - Pacchetti di prova: tests/esempi/k011-orari resta quello del K-011 (versioni 2), non si rigenera piu': e' la prova che le versioni 2 si leggono con lo stesso esito (11 errori, 107 avvisi, tutte le prove del K-011 invariate) e che `altro` resta `altro`. Il nuovo tests/esempi/k012-servizi si fa con tests/strumenti/genera_k012.py: il generatore del K-011 sul demo di oggi (cosi' ogni campo riservato degli schemi delle ultime versioni compare in un pacchetto di prova) piu' i casi del K-012 (gita scolastica NCC, NCC con l'auto da 8 posti e con il pullman, navetta "altro", i turni dei committenti privati del demo). Scartato rigenerare il pacchetto del K-011: nessuna prova avrebbe piu' letto le norme e le aziende della versione 2.
- 2026-11-04 - K-012 - Prova di scala mista (tests/genera_scala.cpp, seme fisso): per azienda 4 autobus di linea (linee fino a 50 km e linee di 52-65 km in due fasce), 2 auto NCC da 8 posti (NCC e piccoli servizi scolastici alternati), 4 minibus attrezzati (disabili verso 20 centri diurni sensibili e corse promiscue scolastico + disabili con due servizi), 4 pullman NCC, 46 mezzi dello scolastico, un mezzo di scorta prestato all'azienda dopo per una revisione; modo delle corse per tipo (aziende pari OUT per linee e scolastico, dispari tachigrafo per le linee come preferenza; tutte il tachigrafo per l'NCC) e per servizio (le linee lunghe); 20 assenze coperte da persone in prestito. Restano 1.200 turni e 1.320 persone; le corse sono 9.800 (prima 10.000: le linee lunghe occupano due fasce) e i mezzi 610. I turni rispettano le leggi anche nella lettura prudente: 0 errori, 1 avviso (la media di 4 mesi del D.Lgs. 234 che esce dal periodo) - prima la scala aveva solo servizi scolastici esclusi dal Reg. 561 e non misurava le sue regole su 600 mezzi.
- 2026-11-04 - K-013 - Orari senza i dati particolari (decisione dell'arbitro): senza i dati particolari, per permesso o per parametro, tutto cio' che dipende dal tipo di servizio delle corse nelle leggi sugli orari e' riservato, come gia' per chi non ha il permesso: per quali corse e giorni un regime vale e perche', l'elenco "Non valgono", le estensioni alla settimana, il lavoro contato per quei regimi, il tipo dei riposi secondo quei regimi, il notturno, le verifiche parziali e i problemi di quei regimi, che si contano soltanto (riga "Problemi sui dati particolari"). Anche il lavoro per il contratto della persona e le scelte dell'azienda sul lavoro massimo, quando almeno uno di quei regimi conta il lavoro (K-011 aggiunta 1: il contratto conta come i regimi che valgono), e "nessuna legge vale" (K-CTR-107), quando uno di loro e' una legge sugli orari. Quali regimi dipendono dal tipo lo dicono i dati, mai il nome (`kind_dependence`, nucleo): `si_applica.tipi_servizio`, `esclusioni`, `servizi_occasionali`, `come_regime` verso uno di questi, e (aggiunto perche' segue dalla regola) un regime che uno di questi esclude per alcune famiglie (`esclude`: quando vale dipende da quando vale l'altro); il regime per scelta dell'azienda (tachigrafo) se ne dipende quello di legge o se la scelta viene anche dal tipo di servizio (K-011 aggiunta 2). Niente casi a meta': per ogni persona con quelle norme, senza i dati particolari, la stessa riga fissa in kzero ore ("Regimi che dipendono dal tipo di servizio delle corse: riservati ..."; JSON `regimi_dal_tipo_di_servizio`, schema ore 3), ogni giorno, che il tipo conti o no; il lavoro "senza regime" (c'e' solo quando nessun regime conta il lavoro) e' riservato anche lui, con una voce riservata sempre al suo posto. La riga non scrive i codici di quei regimi: senza i dati personali anche quale legge puo' valere per la persona e' riservato (K-011). Gli altri regimi (es. un contratto collettivo, il lavoro a chiamata) restano visibili come prima, entro i dati personali. Sostituisce la nota del K-011 aggiunta 2 ("le righe dei regimi di legge ... restano come sono"): `kzero ore esempi/demo --data 2026-11-11 --persona P-A` diceva "Regime R-561 ...: vale da confermare per la corsa C-DIS-1 (per un dato particolare)", e nel demo l'unica esclusione dal 561 da confermare per tipo e' il servizio solo per disabili.
- 2026-11-04 - K-013 - Problemi che dipendono dal tipo di servizio: un segno nel problema (`Problem::by_service_kind`, messo dal nucleo) e una dichiarazione nel catalogo per controllo (`dal_tipo`: per quali controlli puo' succedere), con la riga "particolare, alcuni casi" in docs/controlli.md; una prova controlla che il nucleo metta il segno solo nei controlli che lo dichiarano. Le varianti doppie di K-CTR-127 e 128 (+30, K-011 aggiunta 2) sono tolte: le sostituisce lo stesso segno. Scartato raddoppiare le varianti di tutti i controlli degli orari: il nucleo avrebbe dovuto sapere quanti messaggi ha il catalogo (lo faceva gia' il +30), e i messaggi sono gli stessi.
- 2026-11-04 - K-013 - Senza i dati particolari kzero ore non scrive piu' "Problemi degli orari: nessuno in questo periodo" (sarebbe falso con un problema riservato), ma "nessuno da mostrare ...; quelli che rivelano un dato particolare non si elencano", la stessa frase per tutti, che ce ne siano o no; con problemi da mostrare, una riga dopo l'elenco che dice lo stesso.
- 2026-11-04 - K-013 - Cassaforte (domanda prima di scrivere il codice, risposta "uguali sul tipo"): il mandato chiedeva che i regimi senza condizioni sul tipo restassero visibili come prima e che il titolare senza --includi-dati-particolari e l'utente con i soli dati personali vedessero le stesse cose degli orari; le due cose insieme non si potevano fare, perche' per chi ha i soli dati personali leggi, lavoro e rientri sono "non verificati" (anche il suo piano dei turni: nel demo il 2027-07-07 T-PRIMO, T-SECONDO e T-NOTTE sono per lui senza mezzo, per il titolare con ALFA-05). Scelta: tutto quello che dipende dal tipo di servizio manca a tutti e due allo stesso modo, con parole diverse: "riservato" per il titolare (i dati li ha, il programma li ha calcolati e i problemi contano nel riepilogo; li vede con il parametro), "non verificato" per l'altro (non sono calcolati); il resto resta come prima (il titolare lo vede, per l'altro e' non verificato). Per coerenza anche la riga dei regimi seguiti per scelta dell'azienda dice "non verificati" a chi non ha il permesso (prima "riservati"). Il titolare senza il parametro vede esattamente come il pacchetto in chiaro senza il parametro (una prova), quindi la prova per differenza vale anche per lui.
- 2026-11-04 - K-013 - Prova per differenza (criterio di accettazione dell'arbitro, tests/test_unione.cpp): due pacchetti uguali tranne il tipo dichiarato di un servizio (k012-servizi in memoria; per poter dare ogni tipo senza errori nei dati il servizio ha una descrizione del tipo e i mezzi delle sue corse un'autorizzazione all'uso che non hanno), per le 10 coppie di tipi, su tre servizi: l'escursione NCC con il pullman (140, 25 e 100 km), il servizio per disabili del centro diurno (corse fino a 50 km) e il noleggio con l'auto da 9 persone (fuori dal 561: come NCC nessuna legge vale, come linea la L. 138). Senza i dati particolari, di base e con i dati personali, kzero controlla, kzero ore (tutto il periodo) e kzero giornata (il primo e l'ultimo giorno delle corse del servizio), in testo e JSON, devono essere identici tranne i totali dell'intero pacchetto; con i dati particolari ogni coppia deve cambiare l'esito delle leggi (regimi o problemi) in almeno uno dei due servizi. Il programma di main dava uscite diverse in 28 coppie su 30 (le altre due, NCC e "altro" nel centro diurno e con l'auto, hanno lo stesso esito delle leggi).
- 2026-11-04 - K-013 - chosen_by_kind resta: dopo il punto 1 decide ancora la riga dei regimi seguiti per scelta e se il regime per scelta dipende dal tipo quando quello di legge non ne dipende (es. un regime con condizioni solo sul mezzo e una scelta del tachigrafo per l'NCC). La prova della persona in prestito (sabotaggio M4 del K-011) e' nel pacchetto dei servizi: Gamma (inventata) non ha scelte del tachigrafo per tipo, P-GAMMA-PRESTITO e' in prestito a Beta (linee con il tachigrafo, scelta per tipo), P-GAMMA no. Scelto k012-servizi (dal generatore) e non un pacchetto nuovo: ha gia' le due aziende con le scelte per tipo e tutte le prove della riservatezza (unione, fuzzing, schemi) lo leggono gia'.
- 2026-11-04 - K-013 - Una funzione sola nel nucleo per "a quale corsa serve un elemento senza passeggeri" (`served_trip`, orari_interno.hpp: quella dopo se arriva dove comincia, altrimenti quella prima se parte da dove finisce, altrimenti non si sa), usata dalla guida delle corse escluse e dai servizi occasionali; nessun cambio di comportamento (uscite identiche byte per byte su demo, k011-orari e k012-servizi).
- 2026-11-05 - K-014 - Requisiti che dipendono dal tipo di servizio, fuori dagli orari (punto 1 del mandato): li dicono i dati, mai il nome (`kind_requirements`, src/nucleo/turni.hpp, come `kind_dependence` del K-013 per gli orari): gli usi dei mezzi per tipo di servizio (regolamenti `usi_dei_mezzi`, norme `usi_per_servizio`: `allowed_uses`), l'autorizzazione del committente per tipo (regolamenti `autorizzazione_del_committente`: `required_authorizations`), il vincolo di destinazione di un mezzo con `ammessi.tipi_servizio`, le condizioni dei regolamenti con `tipi_servizio` (assistente a bordo, adulto alla fermata). Le ultime oggi non le usa nessuna uscita: `kzero dimostrazione` guarda solo le condizioni sul grado e sui posti (il mandato diceva che le usa; nel codice le esclude gia'), quindi non c'era niente da nascondere; restano nell'elenco per la verifica delle regole che verra'. Trovati cercando chi legge il tipo di un servizio fuori dagli orari, oltre a questi: la categoria della corsa (`derive_service`: un servizio NCC fa la categoria NCC), che `kzero dimostrazione` mostra gia' come dato particolare; lo schema dei servizi, che chiede la descrizione del tipo solo per "altro" (servizi e gruppi): l'errore di forma che dice che manca la lasciava capire (sotto); gli orari, gia' trattati dal K-013. Nessun altro punto del nucleo o dell'API legge il tipo.
- 2026-11-05 - K-014 - Problemi dei requisiti del tipo contati soltanto: senza i dati particolari (per permesso o per parametro), come nel K-013, con lo stesso segno nel problema (`Problem::by_service_kind`, messo dal nucleo) e la stessa dichiarazione nel catalogo (`dal_tipo`): K-CTR-068 quando manca l'autorizzazione del committente (non quando manca la patente per il mezzo), K-CTR-069, K-CTR-072 quando il vincolo nomina tipi di servizio (un vincolo solo per contratto resta visibile), K-CTR-067 varianti 4 e 6 (su un'assegnazione del singolo giorno l'autorizzazione del committente scaduta, l'autorizzazione all'uso che non vale: trovati al punto 1). Il criterio e' quello dei dati, non del caso: un requisito scelto per tipo di servizio dipende dal tipo anche se nei dati elenca tutti i tipi (come `si_applica.tipi_servizio` nel K-013). Chiude la fuga trovata dalla prova del K-013 (DIARIO, "Bug e limiti noti").
- 2026-11-05 - K-014 - Turni scoperti o senza mezzo, scelta A del supervisore (5/11): senza i dati particolari, se il pacchetto ha almeno un requisito che dipende dal tipo di servizio (`kind_requirements(...).any()`, letto dai dati comuni), il perche' di un turno ricorrente scoperto o senza mezzo per un fatto con le date non si dice, per ogni causa (assenza, disponibilita', patente o autorizzazione scaduta, fermo, uso del mezzo, prestito): K-CTR-078 variante 5 e K-CTR-079 variante 3, stesso testo ("non puo' farlo; il motivo e' riservato, perche' puo' dipendere dal tipo di servizio"), posizione la persona o il mezzo previsto ("il punto preciso con --includi-dati-particolari"), poi raggruppati di nuovo per giorni (lo stesso turno scoperto per cause diverse e' un problema solo; anche il riepilogo li conta cosi', perche' contarli prima del raggruppamento direbbe quante cause diverse ci sono); lo stesso in `kzero giornata` (motivo del turno scoperto o senza mezzo) e in `kzero ore` (che mostra i problemi di `kzero controlla`). Resta visibile che il turno e' scoperto o senza mezzo, in quali giorni e con quale persona o mezzo previsti, e quello che ne segue nel piano. Una regola sola (`motivo_dei_turni_riservato` e `turni_senza_motivo`, src/api/riservatezza.hpp). Perche' anche le cause che non dipendono dal tipo: un testo a parte solo per quelle del tipo direbbe proprio quello (niente casi a meta', K-011 aggiunta 2 e K-013). Perche' "almeno un requisito" e non solo quelli che possono togliere persona o mezzo (autorizzazione del committente e usi): e' la regola del mandato; quella piu' stretta sarebbe ugualmente sicura (un vincolo di destinazione o una condizione non tolgono mai la persona o il mezzo) e nasconderebbe meno, da decidere se servira'. K-CTR-077 (nessun modo da' una persona) e K-CTR-083 (mezzo da assegnare) restano come sono: dipendono solo da dati comuni (turni, rotazioni, servizi fissi, assegnazioni), e lo stesso i loro testi nella giornata. Per chi non ha il permesso dei dati particolari la giornata dice "il motivo non e' verificato" (il suo piano non e' verificato; prima mostrava una causa calcolata con il tipo che non poteva leggere); K-CTR-078 e 079 restano per lui non verificati. Con i dati particolari tutto come prima. Il rischio che resta (chi conosce assenze, fermi e scadenze puo' a volte intuire che il motivo e' un requisito del tipo) e' scritto in docs/sicurezza.md.
- 2026-11-05 - K-014 - K-CTR-007 per un campo obbligatorio particolare che manca: lo schema chiede `tipo_descrizione` solo ai servizi e ai gruppi "altro", quindi "manca il campo obbligatorio 'tipo_descrizione'" diceva di base il tipo. Regola generale ricavata dagli schemi, come per un valore sbagliato (K-009): conta la classe del campo che manca; se e' particolare il problema e' la variante 1 di K-CTR-007 (stesso messaggio), che rivela un dato particolare e di base si conta soltanto. Scartato riconoscere solo i campi chiesti da un `if` dello schema: una regola sullo schema costa meno di un elenco di casi e un campo particolare che manca resta comunque un fatto su un dato sulla salute. Per un campo personale che manca nulla cambia (non rivela un valore).
- 2026-11-05 - K-014 - Prova per differenza estesa (criterio di accettazione, tests/test_unione.cpp): il demo con i requisiti veri (mezzi e autisti come sono), tre servizi dove il tipo cambia un requisito: S-SCU-AM (come disabili chiede l'autorizzazione del committente CVA, che P-F e P-G non hanno; come linea l'uso LINEA), S-DIS sul minibus ALFA-03 (vincolo di destinazione per i servizi per disabili; come linea anche l'uso LINEA), S-LIN-B610 sull'autobus ALFA-05 (come NCC o "altro" l'uso NCC, che ha solo fino al 2027-06-30). Le 10 coppie di tipi di ognuno; le coppie della prova sono le 20 in cui, con i dati particolari, cambiano i requisiti o il piano (elenco scritto nella prova, cosi' un requisito non riconosciuto si vede); le altre 10 girano lo stesso. Senza i dati particolari, di base e con `--includi-dati-personali`, testo e JSON, `kzero controlla`, `kzero ore` (tutto il periodo) e `kzero giornata` (il primo e l'ultimo giorno delle corse del servizio, il primo e l'ultimo giorno in cui il piano cambia) devono essere uguali tranne: i totali dell'intero pacchetto (in controlla `riepilogo` e la riga dei problemi contati soltanto; in giornata e ore `controllo`; se giornata e ore si fermano per gli errori nei dati, K-ERR-018); per la scelta A, il piano e quello che ne segue, ricavato dal piano dei due pacchetti giorno per giorno (chi fa ogni turno, chi era previsto e se un fatto glielo impedisce, il mezzo, quello previsto e se un fatto glielo impedisce, il mezzo su cui e' a bordo): in giornata, per i turni il cui piano cambia quel giorno, `persona`, `assegnazione`, `persona_prevista`, `scoperto`, `motivo_scoperto`, `mezzo`, `mezzo_da`, `mezzo_del_turno`, `posizione_mezzo`, `mezzo_previsto`, `senza_mezzo`, `motivo_senza_mezzo`, `a_bordo_di` (in testo le righe "Persona", "Prevista", "Mezzo", "A bordo del mezzo") e `totali` del giorno; in ore le persone il cui piano cambia e `media_tra_le_persone`; in controlla i problemi dei controlli fatti sul piano del giorno (quelli che il catalogo dichiara bisognosi di tutte e due le classi) che nominano un turno, una persona o un mezzo il cui piano cambia. In piu' la prova cerca nelle uscite senza i dati particolari, in testo e JSON, i testi delle cause (autorizzazione del committente, uso o distrazione del mezzo, vincolo di destinazione, fermo, assenza, disponibilita', scadenza, prestito, K-CTR-069 e 072) e controlla che le posizioni di K-CTR-078 e 079 siano la persona o il mezzo previsto; un'altra prova controlla che con i dati particolari quelle cause si vedano. Con il programma di main la prova trova fughe in tutte le 20 coppie. La prova del K-013 resta com'e'.
- 2026-11-05 - K-014 - Prova mancante del K-013 (sabotaggio B2): le norme del demo con una sola legge che dipende dal tipo, il Reg. 561, con regole solo su guida e riposi (senza L. 138 e D.Lgs. 234): "nessuna legge vale" dipende dal tipo (`KindDependence::law` guarda lavoro, guida e riposi), quindi senza i dati particolari K-CTR-107 si conta soltanto e in `kzero ore` e' "riservato".
- 2026-11-10 - K-015 - Deposito pubblico (dal 5/11/2026; scelte del supervisore del 5/11 e dell'8/11): la storia resta com'e', si sistemano i file di oggi, i luoghi restano. Nei file di oggi quattro nomi non si scrivono piu': l'azienda diventa ALP, il supervisore "il supervisore", il consorzio "il consorzio" (nei codici esterni il sistema "Consorzio"), l'azienda del trasporto pubblico provinciale la sua descrizione (nei codici esterni il sistema "Trasporti Provinciali"); restano "Trentino" da solo, "Provincia", gli altri enti (es. GSH) e il percorso della cartella dei resoconti. Esempi di codici esterni sostituiti con codici inventati; linee, corse e fermate del trasporto pubblico restano (dati pubblici, come i luoghi). Negli schemi, anche delle versioni vecchie, cambia solo il testo delle descrizioni: non e' forma, quindi le versioni restano. Cambiano anche le righe vecchie di DECISIONI.md e DIARIO.md (eccezione alla regola del K-012 "le righe vecchie restano come sono"), con lo stesso significato - riscrivere la storia cambierebbe il codice di ogni salvataggio e di ogni proposta unita (citati nel DIARIO, nei resoconti e sulle pagine delle proposte) e le copie gia' scaricate resterebbero comunque; i file di oggi invece li legge chiunque apra il deposito.
- 2026-11-10 - K-015 - La regola (CLAUDE.md, Confini): nessun dato vero che non sia gia' pubblico entra nel deposito, nemmeno cifrato in una cassaforte; i dati veri restano solo sul PC del supervisore, fuori dalla cartella del deposito; pacchetti e casi di prova solo con dati inventati, piu' i dati pubblici (es. il regolamento R-TN con la fonte) - una cassaforte nel deposito resta esposta per sempre a chi prova le password su una copia, e quella della copia congelata k010-cassaforte ha le password di prova scritte nelle prove: la nota della rotazione del demo, che conteneva il nome dell'azienda, stava anche li', leggibile da chiunque. La copia e' rifatta con il programma del K-010 dal demo del K-010 con la sola nota cambiata e la stessa sequenza del suo registro (chiusura e due utenti aggiunti, stesse password e conservazione): i JSON in chiaro sono identici byte per byte tranne il codice casuale della cassaforte e nessuna prova cambia.
- 2026-11-10 - K-015 - Tre reti, che non sostituiscono la regola: .gitignore (i formati dei dati, con maiuscole e minuscole, fuori da tests/ ed esempi/); la prova `deposito` (ctest, in locale e nel controllo GitHub) su tutti i file della cartella del deposito tranne .git e le cartelle build*/ in cima, anche quelli non ancora salvati (un file vero copiato per sbaglio nella cartella si vede prima di salvarlo); il controllo GitHub delle proposte (titolo e messaggi dei commit nuovi). Come si cercano i nomi: il controllo non li contiene, ne conosce solo l'impronta SHA-256 in minuscolo; ogni parola dei testi (fila di lettere, segni e cifre Unicode: "U-NOME" e "(nome)" si', "nomex" no) si porta in minuscolo e se ne calcola l'impronta; il nome di due parole si cerca sulle parole vicine separate solo da spazi, a capo e segni di commento o di citazione (/ * # - > e virgolette), e anche attaccate (es. in un indirizzo); si controllano anche i percorsi. Un file con un byte zero che non e' UTF-8 (cassaforte, registro, immagini) e' binario: se ne controlla solo il percorso, perche' i byte casuali di un file cifrato possono contenere per caso una sigla di tre lettere. I messaggi dicono file, riga e quale nome (a-d) o quale regola dei file, mai il nome. Strumento in C++ nelle prove (non nel programma kzero), con libsodium (SHA-256) e utf8proc (lettere Unicode), gia' nel progetto: nessuna libreria nuova e la prova gira dove girano le altre, senza Python. Il controllo delle proposte sta in un controllo GitHub a parte (nomi.yml) perche' deve ripartire anche quando cambia solo il titolo: far ripartire il Controllo saltando le altre prove le mostrerebbe sulla proposta come riuscite. Il titolo arriva in una variabile d'ambiente, mai dentro il comando: un titolo scritto apposta non deve diventare un comando.
- 2026-11-10 - K-015 - Limiti delle reti, scritti in docs/sicurezza.md: un pacchetto vero e' una cartella di JSON come il demo, che il .gitignore non riconosce e la prova riconosce solo dal manifesto e solo fuori da tests/ ed esempi/; un nome scritto in un altro modo e un dato vero che non e' un nome (una targa, un orario interno) non si riconoscono; un nome uguale per caso (es. un luogo con lo stesso nome) viene segnalato e va scritto in un altro modo; le impronte non sono un segreto (provando le parole si ritrovano, una sigla di tre lettere subito), servono solo a non scrivere i nomi in chiaro; il controllo dei messaggi vale per le proposte e non per i documenti salvati direttamente su main (proposta per un mandato futuro: lo stesso controllo sui salvataggi su main, che pero' puo' solo avvisare dopo la pubblicazione); la storia prima del 5/11 contiene i nomi. La difesa vera e' tenere i dati veri fuori dalla cartella del deposito.
- 2026-11-10 - K-016 - Reti del deposito (scelte del supervisore del 10/11: storia com'e', controlli obbligatori con i documenti che passano da una proposta). **Cartelle saltate = quelle di .gitignore**: lo strumento salta esattamente `build` e `build-*` a ogni livello (piu' .git e --escludi), non piu' ogni cartella in cima che comincia con "build" (una "buildx/" sarebbe stata salvata senza controllo); una prova legge .gitignore (basta l'albero dei file, anche senza .git) e fallisce se le sue righe sulle cartelle (le righe attive che non sono eccezioni ne' formati di file) non sono quelle saltate: chi cambia una delle due cambia l'altra. **Lettere e cifre separate, senza eccezioni**: il passaggio tra una lettera e una cifra, nei due versi, separa due parole (un nome attaccato a un numero si vede), il resto della regola resta; un falso allarme su un dato di prova si toglie cambiando il dato, mai con un'eccezione per file o righe (sul main di oggi nessuno). **Testi UTF-8, binari da un elenco**: ogni file e' testo UTF-8 valido, tranne i binari ammessi da un elenco nello strumento (estensione esatta + cartelle in cima: oggi .kzc e .kzr in tests/ ed esempi/), di cui si controlla solo il percorso; un binario ammesso che e' UTF-8 valido si legge come testo; ogni altro file non UTF-8 e' un problema, e un testo con il BOM di UTF-16 o UTF-32 si decodifica e se ne cercano anche i nomi; l'elenco si allarga solo con un mandato. Un byte zero in un testo solo sotto le cartelle di un secondo elenco nello strumento (conta l'inizio del percorso: oggi solo tests/fuzz/, dove stanno i semi e i casi del fuzzing con argomenti separati da byte zero); fuori di li' un testo con byte zero e' un problema, perche' un testo UTF-16 o UTF-32 senza BOM di lettere semplici e' anche UTF-8 valido; in ogni testo con byte zero (anche in tests/fuzz/) i nomi si cercano nel testo com'e' e anche senza i byte zero, con le righe del file e una volta sola se trovati nei due modi; anche questo elenco si allarga solo con un mandato. **Descrizione controllata**: il controllo "Nomi della proposta" guarda anche la descrizione (pubblica, puo' entrare nel messaggio dell'unione), passata come variabile; lo script vuole tutte e due le variabili, anche vuote, perche' in locale non si dimentichi; il lavoro si chiama titolo-descrizione-e-commit. **Documenti con proposta**: niente piu' salvataggi diretti su main, ogni modifica va in una proposta; quella di soli documenti la unisce il supervisore con i quattro controlli verdi; cosi' anche i messaggi dei documenti passano dal controllo dei nomi, e la regola di GitHub su main (proposta e controlli obbligatori) la accende il supervisore dopo l'unione.
- 2026-11-11 - K-017 - Il piano di chi non apre i dati particolari (scelta A del supervisore dell'11/11; difetto trovato dall'arbitro nel controllo del K-014, c'era dal K-010). Il tipo di un servizio e quello di un gruppo sono dati particolari obbligatori: mancano solo a chi non puo' leggerli. Il lettore li faceva diventare "altro" e il piano applicava i requisiti di "altro" (demo chiuso, 2027-07-07, utente con i soli dati personali: tre turni "senza mezzo" su ALFA-05 che non esistono, perche' "altro" chiede l'uso NCC, scaduto il 2027-06-30). **Tipo non noto**: `MaybeKnown<T>` (domain_models.hpp), senza confronto ne' conversione verso il tipo: il compilatore rifiuta ogni uso che non lo tratta (il cambio del tipo ha fermato la compilazione in ogni punto che lo leggeva, anche nelle prove); `value()` su un valore non noto e' un errore del programma (uscita 3), mai un risultato. Un tipo non noto non diventa mai un altro tipo. Dove si usa il tipo dei gruppi senza i particolari: solo nella categoria della corsa (`derive_service`), che `kzero dimostrazione` mostra come dato particolare e che ora, se un tipo che serve non e' noto, non e' nota ("riservato"); nessun calcolo del piano o degli orari lo usa.
- 2026-11-11 - K-017 - **Regola: certo solo se vale per ogni tipo.** Un requisito che dipende dal tipo (`kind_requirements`: usi dei mezzi per tipo da regolamenti e norme, autorizzazione del committente, vincolo di destinazione, condizioni dei regolamenti), con il tipo non noto, si valuta per ogni tipo dello schema (`possible_kinds`, `kServiceKinds`, che una prova confronta con lo schema dei servizi): stesso esito per tutti = certo, esiti diversi = non verificato (`Outcome`). Mai un tipo ricavato da altri dati (codici esterni, nomi, gruppi): cosi' certo o non verificato dipendono solo dai dati comuni e personali e non dicono niente del tipo (una prova cambia codici esterni e nomi e non cambia nulla). Piu' servizi sulla stessa corsa: "almeno uno non va" e' certo se uno non va con certezza, non verificato se nessuno e' certo ma uno non va per qualche tipo. **Un fatto certo che dipende da un risultato non verificato** (punto 2 del mandato, es. la persona controllata sul mezzo che forse non puo' fare il turno): l'abilitazione per il mezzo e l'autorizzazione del committente si controllano solo se il mezzo c'e' (come prima); con il mezzo non verificato il fatto, se c'e', non e' verificato, e se non c'e' (abilitazione valida) la persona e' certa in ogni caso. Lo stesso a catena: il mezzo abituale segue chi fa il turno, il mezzo a bordo segue il mezzo del turno dell'autista (si raccolgono i mezzi possibili fino al primo certo; tutti uguali = certo), l'abilitazione del secondo autista si guarda su ogni mezzo possibile. Un risultato non verificato tiene il valore previsto (la persona o il mezzo, come se il fatto non ci fosse) e lo dice (`ShiftDay::person_verified`, `vehicle_verified`, `aboard_verified`). Perche' il criterio del punto 5 vale: un esito dato per certo e' lo stesso per ogni tipo possibile, quindi anche per quello vero del titolare (prova b); e il calcolo non legge il tipo, quindi chi ha i soli dati personali vede lo stesso in ogni variante (prova a). La regola e' prudente: quando due fatti dipendono dallo stesso tipo in modo opposto puo' dire "non verificato" dove con tutte le combinazioni sarebbe certo; mai il contrario.
- 2026-11-11 - K-017 - **Giornata**, persona e mezzo separati (domanda prima del codice, risposta del supervisore: "persona e mezzo separati"): la parte certa del turno si vede come prima, con i testi del K-014 (il fatto, non il perche'), quella non verificata con la persona o il mezzo previsti ("NON VERIFICATO: il mezzo dipende dal tipo di servizio (dato particolare)"). Totali, uno per uno: turni = tutti (che un turno ci sia non dipende dal tipo); scoperti e senza mezzo = solo quelli certi; non verificati = i turni con almeno un risultato non verificato; persone = chi fa con certezza almeno un turno mostrato; mezzi = quelli usati con certezza; km dei mezzi guidati = di tutti i turni da autista nella vista di tutti i turni (non dipendono dal piano, come prima), della persona solo nei turni che fa con certezza, del mezzo solo dove e' usato con certezza; fermi = dei turni mostrati (non dipendono dal piano: i turni mostrati si scelgono per la persona o il mezzo previsti). La riga in cima dice quanti turni non sono verificati e perche'. Giornata versione 5. Scartato: tutto il turno non verificato con persona e mezzo previsti, piu' semplice ma nasconde fatti certi (nel demo, che P-B fa T-PRIMO il 2027-07-07) e non va con controlla, che mostra i problemi certi della persona.
- 2026-11-11 - K-017 - **Controlli dei turni**, una regola sola con la giornata: i controlli sul piano del giorno (K-CTR-056, 063, 064, 067, 068, 069, 070, 072, 073, 074, 076, 078, 079, 081 ... 087; `DefinizioneControllo::turni`) chiedono i dati personali, non piu' quelli particolari. Per chi apre i personali ma non i particolari i problemi certi si mostrano; quelli nati da un risultato del piano non verificato (`Problem::unverified`, messo dal nucleo) o da un requisito del tipo (`by_service_kind`, anche se l'esito e' lo stesso per tutti i tipi: per il criterio dei dati del K-014 dipendono dal tipo, e per il titolare senza il parametro si contano soltanto, K-013 "manca a tutti e due allo stesso modo") si contano soltanto, in una riga sempre presente (controlla versione 6). K-CTR-078 variante 6 e K-CTR-079 variante 4: il motivo "non verificato" (il testo della giornata; la variante del K-014 rimandava a un parametro che per lui e' un errore). Sovrapposizioni (K-CTR-063, 064): un turno non verificato puo' cambiare il turno "piu' lungo" con cui si confrontano i successivi; un problema e' certo solo se viene uguale con tutti i turni e con i soli turni certi (allora e' uguale con qualunque parte di quelli non verificati). Persone e mezzi mai usati (K-CTR-084, 085): non verificati se sono solo in turni non verificati. K-CTR-071 resta non verificato (le competenze sono dati particolari), come i controlli degli orari. Un problema certo puo' coprire solo una parte dei giorni: la prova dei 375 pacchetti confronta ora giorno per giorno. Altre uscite che usano il piano: `kzero ore` (le giornate delle persone; per chi non apre i particolari tutto il piano e' gia' dichiarato non verificato, K-013, e un turno non verificato tiene la persona prevista: le uscite di tutto il periodo restano identiche, tranne il totale del controllo del pacchetto, che ora conta anche i problemi certi dei turni); `kzero dimostrazione` (solo il demo incorporato, in chiaro: nessun tipo non noto). Gli orari trattano il tipo non noto in modo esplicito con la stessa regola (il livello di un regime per ogni insieme possibile dei tipi della corsa, uguale per tutti o da confermare; i servizi occasionali allo stesso modo; il modo delle corse decide sulle voci di tutti i tipi possibili, come per una corsa con tipi diversi), ma i loro risultati per quell'utente restano non verificati come prima.
- 2026-11-11 - K-017 aggiunta 1 - **Problemi possibili dei turni** (controllo dell'arbitro della proposta n. 16): per chi ha i soli dati personali i problemi dei controlli dei turni che dipendono dal tipo di servizio si contavano come "N errori e M avvisi" non verificati, e chi lavora leggeva "ci sono N errori" (nel demo 20, mentre il titolare con tutti i dati ne ha 0: ci sarebbero solo con qualche tipo). Ora sono **problemi possibili**: la riga, sempre presente per quell'utente, dice che dipendono dal tipo di servizio e possono esserci o no, con i tipi veri anche nessuno ("Ci sono anche problemi possibili (20 errori possibili e 5 avvisi possibili): ..."); con zero "nessun problema possibile (nessun loro risultato dipende dal tipo di servizio, dato particolare)"; mai "fino a N", perche' la somma su tutti i tipi puo' contare insieme problemi che con un tipo solo non ci sono insieme. Con solo problemi possibili e nessun problema certo (ne' contato soltanto) il resoconto scrive "Nessun problema certo." al posto di "Nessun problema.", che resta quando non c'e' niente. JSON: il campo `problemi_possibili_dei_turni` (prima `problemi_dei_turni_non_verificati`), nella stessa versione 6 di controlla, non ancora uscita. Caso che oggi nessun pacchetto ha: un requisito per tipo che elenca tutti i tipi da' un problema con ogni tipo; per la regola del K-014 (approvata nel K-017) resta tra questi, e allora "con i tipi veri anche nessuno" non vale: da decidere se servira'.
- 2026-11-11 - K-017 aggiunta 1 - **Sanitizer: una parte delle varianti** (scelta dell'arbitro): con le varianti del K-017 il lavoro del sanitizer su GitHub era arrivato a 95 minuti (prima 30-47 per tutto il controllo). Nella costruzione con il sanitizer la prova per differenza del piano fa, per ogni servizio, il suo tipo e il tipo dopo il suo nell'elenco (linea, scolastico, disabili, ncc, altro, poi di nuovo linea): una regola fissa, scritta una volta sola (`tipi_del_servizio` in tests/test_unione.cpp), non una scelta a mano; S-LIN-B610 e i casi mirati (mezzo abituale, sovrapposizione, mezzo a bordo, secondo autista) fanno tutti i tipi. Basta, perche' chi ha i soli dati personali fa lo stesso calcolo in ogni variante (il tipo non gli arriva) e il titolare usa il codice normale con il tipo noto, provato da tutte le altre prove; sotto il sanitizer conta trovare errori di memoria e comportamenti non definiti, la logica la provano tutte le varianti nella costruzione normale. Con alcuni servizi il tipo dopo da' errori nei dati al titolare (es. S-SCU-AM "disabili"): il criterio (b) salta quella variante, il criterio (a) e i calcoli restano. La prova lo sa dalla costruzione (KZERO_SANITIZER accende KZERO_PROVE_COL_SANITIZER in tests/CMakeLists.txt), mai da una variabile d'ambiente, cosi' la stessa costruzione fa sempre le stesse prove; scrive quali varianti ha fatto, e una prova (`PianoSenzaParticolariVariantiDelSanitizer`) controlla la regola.
- 2026-11-12 - K-018 - **Scelte del supervisore del 12/11** (approvate dopo il controllo dell'arbitro): un K-018 piccolo, un controllo semplice e utile e non altra complessita' (solo avvisi, niente blocchi); niente controllo sui numeri dei codici esterni (un numero di pratica del committente puo' dire chi e' la persona a chi ha quel sistema, ma il programma non lo puo' sapere: resta scritto tra i limiti di docs/sicurezza.md); dopo il K-018 niente nuova privacy se non serve davvero.
- 2026-11-12 - K-018 - **Quali testi**: tutti i testi liberi di classe comune, ricavati dalle marcature degli schemi e non da un elenco scritto a mano (`testi_comuni` in src/api/classi.cpp, accanto alla regola delle classi): un campo che rimanda alla definizione `testo` o `nota` del suo schema e il codice di un elemento dove l'elemento e' definito (il campo `codice` obbligatorio degli elementi di un elenco); la classe e' la marcatura piu' vicina, come per la cassaforte. Esclusi enumerazioni, date, orari, numeri, riferimenti e i dati personali e particolari (li protegge gia' la cassaforte). La tabella dei campi in docs/controlli.md e' confrontata con il programma da una prova. Si controlla nell'API (src/api/testi_liberi.cpp), perche' servono le classi degli schemi che il nucleo non conosce; i problemi passano dallo stesso filtro di tutti gli altri (catalogo, riservatezza, non verificato).
- 2026-11-12 - K-018 - **Parole sulla salute**: un dato, mai nel programma (CLAUDE.md, Principi). Un elenco per paese nelle norme (`norme.json` versione 4, `parole_sulla_salute`; nel demo N-IT le otto parole del mandato) e le parole in piu' di ogni azienda (`aziende.json` versione 4): versioni nuove dei due file che gia' portano i dati del paese e le scelte dell'azienda; le versioni vecchie si leggono ancora e senza elenco non danno questo avviso. Un testo di un'azienda (ricavata dai riferimenti dell'elemento: tabella in docs/controlli.md) si confronta con le parole delle sue norme e con le sue, gli altri con tutti gli elenchi del pacchetto. **Norme e regolamenti esclusi** (domanda prima del codice, scelta del supervisore "Escluse"): sono regole pubbliche con la fonte, non parlano delle persone del pacchetto, e ogni pacchetto che copia le norme avrebbe gli stessi avvisi (nel demo 3: due note delle norme N-IT e una del regolamento R-TN, "Servizi di terapia", testo pubblico). Lo dice una marcatura alla radice dei loro schemi (`x-kzero-regole-pubbliche`, aggiunta anche alle versioni vecchie: e' una nota, non la forma, come le descrizioni cambiate nel K-015), non un elenco nel programma; i nomi delle persone si cercano anche li'. Non si controllano nemmeno i testi di un luogo segnato sensibile e della scuola o del centro che sta li': il loro nome pubblico si vede comunque (K-010: si nasconde la persona, non il luogo).
- 2026-11-12 - K-018 - **Luogo forse sensibile** (K-CTR-138): un luogo pubblico non segnato sensibile con una parola degli elenchi nel nome o in un nome alternativo, al posto di K-CTR-137 per quei campi. Con `luoghi.json` della versione 1 (senza `sensibile`) l'avviso c'e' lo stesso, con una variante che dice di passare alla versione 2: il rischio e' lo stesso, e tacere perche' il formato e' vecchio sarebbe un "regolare" senza dati.
- 2026-11-12 - K-018 - **Nomi di persone** (K-CTR-136): personale, passeggeri, committenti privati e case. Il nome intero (tutte le parole, una dopo l'altra in qualsiasi ordine, o attaccate in una parola sola) in ogni testo comune; una parola sola (almeno 3 lettere) solo nei testi delle cose della persona (elenco esatto in docs/controlli.md; in piu' del mandato il codice del passeggero e della persona del personale e i servizi fissi della persona). Parole intere con la normalizzazione della ricerca dei luoghi, divise anche tra lettere e cifre (come il controllo del deposito, K-016: "ROSSI2" contiene "ROSSI"). **Permessi** (domanda prima del codice, scelta del supervisore "Due permessi"): il controllo richiede tutti e due i permessi per ogni nome, non i soli personali per chi non e' legato come chiedeva il mandato. Perche': un falso allarme sui nomi che "non spegne piu' niente", visto da chi ha i soli personali insieme al conteggio dei problemi riservati, poteva far capire che un nome nel testo e' di una persona legata al centro (salute); e con un permesso solo i dati non si possono correggere (esporta e richiudi vogliono tutti e due). Per chi ne ha uno solo il controllo e' "non verificato". Cosa rivela: varianti 0, 1 e 4 personale (di base al posto del codice "una persona o una casa dei dati"), 2 e 3 particolare (legati: dicono anche il legame, di base si contano soltanto). Il messaggio non ripete mai il nome come sta nei dati: il testo (comune), dove sta e il codice.
- 2026-11-12 - K-018 - **Falsi allarmi nel manifesto** (`pacchetto.json` versione 3, `falsi_allarmi`): controllo, file, campo (come nella tabella), elemento (il codice piu' vicino) e testo uguale carattere per carattere, con motivo e data, senza dati personali (come la forzatura del K-011 senza "chi"). Nel manifesto perche' vale per ogni file, anche per i testi che non sono di un'azienda (luoghi, calendari), e lo scrive chi prepara il pacchetto; scartati `aziende.json` (un falso allarme su un luogo pubblico avrebbe dovuto scegliere un'azienda) e un file nuovo (un file e un bersaglio di fuzzing in piu' per pochi dati). Il testo spento ha una sua definizione nello schema, non `testo`: altrimenti si segnalerebbe da solo; il motivo e' `nota` ed entra nei controlli. Un falso allarme che non spegne piu' niente e' la variante "falso allarme" del suo controllo, non un codice a parte: cosi' ha la stessa riservatezza del controllo che spegne (per i nomi tutti e due i permessi).
- 2026-11-12 - K-018 - **Demo ripulito**: tolti i codici e i nomi che dicevano la salute (S-DIS, S-DIS-GIO, G-DIS, G-DIS-GIO, T-DIS, T-DIS-GIO, CAL-CENTRO, CAL-CENTRO-GIO, C-DIS-1, C-DIS-R, C-DIS-GIO e, trovati, SF-DIS-GIO, B-DIS, i sei codici `*-PRIVATO-CENTRO`, il contratto "Trasporto scolastico e disabili", il calendario "senza i giorni del centro diurno", la sospensione "Chiusura del centro"), con nomi neutri ("Servizio Valfonda 3"), anche nel demo "solo numeri". Resta apposta la nota del blocco B-VAL-3 ("Il centro diurno vuole sempre il mezzo con la pedana.") con il suo avviso; un falso allarme spegne il nome alternativo del parcheggio dei pullman ("Valfonda, parcheggio del centro diurno"). Nessun nome di persona nei testi comuni del demo (il controllo non ne trova). Le copie congelate k007, k010, k011 e k012 non cambiano: cambiano i conteggi (k011 e k012 hanno persone di prova con nomi che sono parole dei loro testi, es. "Linea Lunga"). La prova di scala ha le parole del demo (norme 4): il generatore chiamava "(disabili)" il secondo servizio delle corse promiscue (80 avvisi veri), ora "(2)".
- 2026-11-12 - K-019 - **Risposte dell'arbitro alle domande prima del codice** (D1-D4, scelta A per tutte): **classe e sezione
  dell'elenco utenti sono dati personali** (D1). Per l'elenco cambia la regola del 12/10 ("la classe non e' un dato personale"):
  con la scuola e gli orari (dati comuni) classe e sezione fanno riconoscere un bambino in una scuola piccola (una classe con la
  sua sezione ha 10-20 bambini, e chi usa il trasporto da una zona sono 1-3), e la classe dice l'eta' di un minore; per
  pianificare non servono. **Lo sblocco ha il suo comando** in questo mandato (D2, `kzero sblocco`): senza, ogni sblocco (ne
  arrivano spesso, una mail alla volta) chiederebbe esporta, correggi, richiudi, cioe' tutti i dati dei bambini in chiaro sul
  disco. Un utente attivo, una tratta che il committente non gli da' (percorsi), una tratta che il profilo non ha, uno sblocco
  che c'e' gia' o un utente fuori elenco: errore K-ERR-049, mai uno sblocco senza senso scritto nei dati (scelta lasciata a me;
  gli sblocchi diventati inutili dopo una lettura sono avvisi, K-CTR-146). **Un uscito con uno sblocco resta** "fuori elenco"
  (D3, K-CTR-147), non entra mai nel piano; tolto l'ultimo sblocco se ne va alla lettura completa successiva, mai per effetto di
  `kzero sblocco` (nessuna cancellazione nascosta). **Forse lo stesso anche con un'altra scuola** (D4): un uscito e un nuovo
  con lo stesso nome e la stessa casa in scuole diverse (es. dalla primaria alle medie) hanno l'avviso K-CTR-150, mai
  un'unione automatica.
- 2026-11-12 - K-019 - **Profilo di lettura in un file nuovo**, `profili_elenchi.json` (uno o piu' profili per committente): e'
  un dato nuovo che sta meglio da solo (regola del K-008) e non cambia la versione di nessun file. Il programma conosce solo le
  **forme** (orari "per tratta" e "per giorno", percorsi "sigla, separatore, ditta", stato "parola, separatore, nota"); titoli,
  parole, sigle e separatori sono del profilo, mai nel programma (una prova cerca le parole dei due profili di prova tra i testi
  del codice). Scuole e fermate del file si collegano con i **codici esterni** che il formato ha gia' (sistema e tipo nel
  profilo, codice = il testo del file); le **ditte** con una tabella nel profilo, perche' le aziende non hanno codici esterni e
  aggiungerli vorrebbe una versione nuova del manifesto e di aziende.json. Titoli e sigle hanno una definizione loro nello
  schema (`parola`, `separatore`): non sono testi liberi sulle persone e non entrano nell'avviso del K-018.
- 2026-11-12 - K-019 - **L'elenco in un file nuovo**, `elenco_utenti.json`, uno per committente (non i gruppi dei servizi: il
  file non dice ne' la fermata ne' il giro). Un elenco si riconosce nella cassaforte dalla chiave dichiarata (il committente,
  `x-kzero-chiave`), un utente dal codice. **Codici** "U-000001"... dati in ordine dal programma, mai ricavati dal nome, mai
  riusati (il numero dell'ultimo sta nel file), **unici in tutto il pacchetto**: un codice usato da qualunque altro elemento si
  salta (correzione 2 dell'arbitro), e il controllo K-CTR-141 lo dice se succede scrivendo a mano. **Fermate dal nome solo nel
  comune della casa** (correzione 3): con 500 mezzi "Piazza" o "Chiesa" stanno in molti comuni; nell'elenco e nell'uscita
  "riconosciuta dal nome" e' diverso da "dal codice esterno". **Luoghi sensibili** (correzione 4): se la scuola o la fermata
  indicata sta in un luogo sensibile, nome e casa stanno tra i legati (la regola dei passeggeri, `LegameSensibile`, che riceve
  un tipo in piu', "utente"). Il **giorno dell'anno**: date senza anno dal mese d'inizio del profilo a dicembre nel primo anno,
  le altre nel secondo; "tutto l'anno" dal primo del mese d'inizio al giorno prima dello stesso mese dell'anno dopo.
- 2026-11-12 - K-019 - **Il comando**: `kzero leggi-elenco <file.xlsx> <pacchetto chiuso> --profilo --anno-scolastico --elenco
  completo|parziale --utente [--scrivi <pacchetto>]`. Senza `--scrivi` e' un'anteprima (solo la voce del registro); con
  `--scrivi` la cartella deve essere quella del pacchetto (K-ERR-046, correzione 1): chi scrive nomina la cartella che cambia,
  come per gli altri comandi della cassaforte, e per passare dall'anteprima alla scrittura si aggiunge solo `--scrivi`.
  `--elenco` non ha valore di base: un elenco completo fa uscire chi non c'e'. La scrittura e' quella di `kzero richiudi`, ora
  in un posto solo (`riscrittura.hpp`): pacchetto nuovo in memoria, riaperto con la password, poi cassaforte e file normali.
  **Permessi**: per ora tutti e due (come richiudi), con il controllo in un punto solo (`permessi_per_l_elenco`): domani la
  scrittura con i soli personali riscrivera' solo la sezione dei personali e copiera' le altre (docs/cassaforte.md). Nuove
  forme dei parametri `testo` (es. `--riferimento`) e `anno_scolastico`: descrivi versione 6 (la 5 resta come "non piu'
  prodotta"). Uscite nuove: schemi `elenco` 1 e `sblocco` 1.
- 2026-11-12 - K-019 - **Librerie per l'Excel**: **miniz 3.1.2** (archivi ZIP; licenza MIT; versione del 1/7/2026 verificata
  perche' l'arbitro non la trovava: c'e', con l'etichetta del commit 77d0dce e l'archivio di rilascio, e proprio questa versione
  aggiunge i bersagli di fuzzing della convalida degli archivi; nel fuzzing continuo OSS-Fuzz) ed **Expat 2.8.5** (XML; licenza
  MIT; del 22/09/2026 con l'avviso di sicurezza dello stesso giorno; firma GPG dell'autore verificata; nel fuzzing continuo
  OSS-Fuzz). Criteri: licenza permissiva, mantenute, provate con il fuzzing dai loro autori, piccole (un file C e tre file C),
  si compilano con i flag di K-Zero (sanitizer e fuzzing). miniz si compila **senza file su disco, orologio, scrittura e
  compressione** (un archivio si legge solo in memoria, per costruzione); Expat **senza DTD ne' entita'** e il DOCTYPE si
  rifiuta appena compare. Scartate: libzip e minizip-ng (piu' grandi, con zlib a parte), libarchive (molti formati che non
  servono), libxml2 (grande, molti avvisi di sicurezza negli anni), pugixml (tiene tutto il documento in memoria; Expat legge a
  flusso). Le prove costruiscono i file .xlsx da testo con un piccolo scrittore ZIP solo delle prove (tests/xlsx_prove.hpp),
  che sa anche rovinarli apposta e fare una "bomba" con un blocco deflate scritto a mano (circa 1.000 byte veri per byte
  compresso): nessun file binario nel deposito, e il programma non contiene codice per scrivere archivi.
- 2026-11-12 - K-019 - **Limiti della lettura dell'Excel nel programma, mai nei dati** (correzione 7): un file preparato non deve
  poterli alzare. Valori in docs/sicurezza.md ("File Excel"), con da dove vengono. Si controllano sui byte veri decompressi
  (correzione 5): i limiti contano i byte che arrivano un pezzo alla volta, e miniz si ferma anche dove finiscono i byte
  dichiarati e controlla l'impronta CRC. Il rapporto di compressione vale oltre 1 MB vero (sotto, piccole parti ripetitive sono
  normali). Una cella troppo lunga non ferma il file: rende illeggibile la riga, se la colonna serve.
- 2026-11-12 - K-019 - **Righe illeggibili, omonimi, uscite**: una riga illeggibile dice riga, colonna e motivo (K-CTR-148, 16
  varianti), mai il valore di una cella personale; le altre righe si applicano; un utente gia' nell'elenco con la riga
  illeggibile resta com'e' (si riconosce se nome e scuola si leggono). Righe con lo stesso nome nella stessa scuola si fermano
  tutte (K-CTR-149), anche se una e' illeggibile per un altro motivo: mai indovinare. Elenco parziale: mai uscite; completo:
  uscite solo senza righe illeggibili (K-CTR-151). Avvisi sul contenuto scelti (K-CTR-143 ... 147): andata senza ritorno in un
  giorno in tutto o in parte dell'anno, orari dello stesso giorno e tratta con date sovrapposte e ore diverse, date del file
  fuori dagli orari della scuola (il pacchetto ha gia' gli orari delle scuole: piu' preciso dell'anno scolastico, che per
  costruzione contiene tutte le date senza anno), sblocco che forse non serve piu', utente fuori elenco; in piu' la fermata non
  riconosciuta (K-CTR-152). Nessun dato del file prima della password: un file rovinato si rifiuta prima di aprire la
  cassaforte (il profilo, dato comune, si legge dai file normali).
- 2026-11-12 - K-019 - **Lettura dalla memoria di miniz con una funzione nostra** (fuzzing del K-019, primi due minuti): la
  funzione di miniz per gli archivi in memoria (`mz_zip_reader_init_mem`) calcola l'indirizzo dei byte anche oltre la fine del
  file, prima di leggerne zero; e' un comportamento non definito che il sanitizer ferma (innocuo in pratica, ma K-Zero non
  accetta comportamenti non definiti). Si usa l'altra strada prevista dall'API di miniz, una sorgente dell'utente
  (`mz_zip_reader_init` con una funzione di lettura): la posizione si controlla prima di calcolare l'indirizzo. Nessuna modifica
  alla libreria (versione e impronta restano quelle dell'autore); una prova costruisce il caso (Excel.ParteOltreLaFineDelFile).
  Da segnalare all'autore di miniz. Lo stesso giro ha trovato un trabocco nella lettura della classe (una cella con molte cifre),
  corretto: il caso sta in tests/fuzz/casi/elenco-righe.
- 2026-11-15 - K-020 - **Risposte dell'arbitro alle domande prima del codice** (D1-D4 e proposte P1-P4): **gli orari una colonna
  alla volta** (D1, scelta B: un campo solo avrebbe fatto perdere, con un "terzo valore" su tutta la lista, un pomeriggio cambiato
  a mano quando il file cambia solo la mattina, e una colonna non ricopiata si sarebbe svuotata): ogni orario ricorda la sua
  colonna del profilo (elenco versione 2), il campo e' "orari <titolo della colonna>", una colonna non scritta resta com'e', i tre
  casi colonna per colonna; una colonna cambiata a mano che il profilo non ha piu': vince il file, con l'avviso; un utente con
  orari della versione 1 (senza colonna) non cambia una colonna sola fino alla prossima lettura (errore che lo dice). **Utente
  aggiunto a mano** (D2, scelta B): il valore scritto all'aggiunta e' il "valore di prima" dei campi cambiati dopo; che il file sia
  piu' nuovo dell'aggiunta si sa (l'utente c'e'), che sia piu' nuovo del cambio no. **Fuori elenco rimesso a mano** (D3, scelta A):
  e' un cambio a mano del suo "fuori elenco", con i tre casi; gli sblocchi restano; l'avviso resta anche in kzero controlla finche'
  un file lo riporta. **Due righe che ritrovano lo stesso utente** (D4, scelta A), una con il nome di oggi e una con quello di prima:
  si fermano tutte e due e contano come illeggibili (in una lettura completa nessuna uscita). Correzioni dell'arbitro: nessun
  valore si svuota perche' non e' stato scritto (la casa si scrive con tutte le parti che il profilo ha; una parte mancante e' un
  errore; vuoto solo scritto apposta); la lettura dei campi con i limiti delle altre letture e un bersaglio di fuzzing; il valore
  di prima si cancella appena non serve (confermato, vinto dal file, rimesso a mano, utente uscito davvero o cancellato); una
  modifica con la data prima dell'ultima modifica a mano dello stesso campo (o dell'aggiunta) e' un errore, lo stesso giorno va
  bene; cancella-da-elenco porta via gli sblocchi e il codice non torna mai.
- 2026-11-15 - K-020 - **miniz con KZERO_WERROR** (punto 0, indicazione dell'arbitro): con KZERO_WERROR un avviso nella
  costruzione di miniz ferma la costruzione (prima l'avviso della macro scritta due volte passava inosservato). Se un compilatore
  nuovo dara' un avviso dentro miniz, la strada e' aggiornare miniz o spegnere **solo quell'avviso**, con il motivo scritto accanto;
  mai togliere il controllo.
- 2026-11-15 - K-020 - **I comandi** (P1): `aggiungi-in-elenco`, `cambia-in-elenco`, `togli-da-elenco`, `rimetti-in-elenco`,
  `cancella-da-elenco`: il verbo per primo come `leggi-elenco`, e mai "utente" da solo, che nei comandi e' l'utente della
  cassaforte (`--utente`, `aggiungi-utente`, `togli-utente`); l'utente dell'elenco resta `--utente-elenco`, come in `sblocco`.
  Comandi separati (non un comando con un'azione), perche' ognuno ha i suoi parametri e la sua descrizione in `kzero descrivi`.
  Stessa scrittura, stessi permessi, stessa `--scrivi` di `leggi-elenco`, ora in un posto solo (src/api/elenco_scrittura.hpp).
  `--riferimento` e `--data` obbligatori (dalla tabella dei comandi: senza, K-ERR-013). L'aggiunta vuole `--profilo` (dice il
  committente e le notazioni: deve essere quello dell'elenco) e `--anno-scolastico` solo per il primo utente di un committente
  che non ha ancora un elenco.
- 2026-11-15 - K-020 - **I valori dei campi dall'ingresso standard, mai come argomenti** (P2): un argomento resta nella storia dei
  comandi del terminale (su disco) e si vede nell'elenco dei processi del computer mentre il comando gira, anche da altri utenti
  dello stesso PC. Come la password: una riga per campo, `campo: valore`, fino alla fine o a una riga vuota; con
  `--password-da-ingresso` la password e' la prima riga. Letta un byte alla volta (mai oltre la riga vuota), con limiti fissi nel
  programma (8.192 byte per riga, 64 righe, UTF-8 valido, nessun carattere di controllo: docs/sicurezza.md), un bersaglio di
  fuzzing (`elenco-campi`). Scartati: un file con i valori (dati in chiaro sul disco, che restano dopo); i valori come parametri
  (storia e processi); le domande una alla volta in un ordine fisso (una riga in piu' o in meno sposterebbe i valori nei campi
  sbagliati senza accorgersene: `campo: valore` si controlla da solo). I nomi dei campi sono di K-Zero (nome, via...), tranne gli
  orari, che hanno il titolo della colonna del profilo dopo la parola "orari" (un titolo puo' coincidere con il nome di un altro
  campo); i valori sono il testo del file letto con il profilo (parse_routes, parse_times, parse_status; scuola e fermata come
  nella lettura): nessuna sintassi nuova.
- 2026-11-15 - K-020 - **Dove si ricorda la modifica a mano** (P3): nell'elenco (`elenco_utenti.json` versione 2, la 1 si legge
  ancora e i comandi scrivono la 2), per ogni utente `a_mano` con `aggiunto`, `tolto` e `campi` (riferimento e data dell'ultima
  modifica, valore di prima). Il valore di prima ha la classe del suo campo, ricavata dagli schemi come per tutti gli altri dati:
  personale (nella cassaforte) per nome, casa, classe, sezione, nota dello stato e testo della fermata. Se la scuola o la fermata
  di prima e' in un luogo sensibile, i dati personali dell'utente stanno tra i legati anche quando quella di oggi non lo e'
  (`LegameSensibile`): nome + "scuola di prima: il centro diurno" direbbero la salute a chi ha i soli dati personali.
- 2026-11-15 - K-020 - **Confronti e chiavi** (P4): valore a mano, valore di prima e valore del file si confrontano come la
  lettura dice "cambiato" (testo pulito carattere per carattere; la fermata per il luogo, o per il testo se non riconosciuta; gli
  orari senza badare all'ordine e alla colonna). La lettura ritrova un utente con ogni combinazione del nome e della scuola di oggi
  e di prima (`list_keys`); una chiave di due utenti ferma le righe con quella chiave (come gli omonimi), e lo stesso vale per il
  controllo K-CTR-142 (variante 1) e per l'aggiunta o il cambio a mano (K-ERR-051). Un cambio a mano che rimette il valore di prima
  toglie la modifica; un cambio che non cambia niente e' un errore. Un utente tolto a mano che il file ha ancora resta com'e':
  nessun campo si aggiorna (si tengono meno dati possibile). La conferma del file non e' un avviso (e' la cosa che si aspetta):
  l'uscita la dice accanto all'utente (`confermati`).
- 2026-11-15 - K-020 - **Uscite**: `modifica_elenco` versione 1 (i valori personali null con `riservato`, di base e oltre i
  permessi; di chi e' legato, prima o dopo, solo con tutti e due i parametri); `elenco` versione 2 (i tre esiti nuovi, i loro
  conteggi e i campi confermati; la versione 1 resta come "non piu' prodotta"). Le uscite della lettura di oggi cambiano solo per i
  casi nuovi: un utente senza modifiche a mano ha gli stessi esiti e gli stessi campi (la colonna degli orari non conta come un
  cambio).
- 2026-11-15 - K-020 - **Codici delle aggiunte a mano anche contro l'elenco che cambia** (fuzzing del K-020, primo giro dei semi):
  l'aggiunta saltava i codici usati nel pacchetto, ma non quelli dell'elenco che sta cambiando se quell'elenco non e' ancora nel
  pacchetto; nei comandi l'elenco viene sempre dal pacchetto (nessun guasto vero), ma la regola deve valere da sola: ora salta
  anche quelli.
- 2026-11-15 - K-021 - **Risposte dell'arbitro alle domande prima del codice** (D1-D9, P1-P14, C1-C9, con un'aggiunta del
  supervisore): **il modello ha tre fogli** (D1 A: Schede, Fermate, Date), legati dal Nr confrontato senza badare agli spazi intorno
  alla barra. **L'accompagnatore** (D2, ne' A ne' B, dai fatti di una scheda vera dell'infanzia): sulla scheda la parola sta dentro il
  punto di raccolta della prima e dell'ultima riga, e i numeri lo comprendono; nel modello una colonna "Accompagnatore" (parole del
  profilo per sale e scende) e il punto senza la parola; il programma toglie l'accompagnatore dai numeri del gruppo solo dove lo dice
  la colonna, scrive `assistente: sale/scende` sulla corsa e `assistente_richiesto` sul gruppo, ferma la scheda se sale dove St.
  Car. e' 0 (scende dove St. Scar. e' 0), scende prima di salire, resta a bordo o la parola e' dentro il punto; piu' coppie in ordine
  ammesse. **Due scuole** (D3 A): un gruppo solo, senza scuola. **Data prima della presa in carico per una versione nuova** (D4 B,
  regola di ALP): ammessa, mai di base; l'uscita dice quante giornate prima della presa in carico cambiano e quali versioni si
  tolgono; "i giorni passati non cambiano mai" vuol dire i giorni prima della data **scelta**. **Individualizzato** (D5 B):
  servizi.json versione 4 (`individualizzato`, particolare; la 3 si legge ancora, il demo resta alla sua versione); nel registro
  resta come copia della scheda. D6 A (il registro tiene la copia della scheda), D7 A (togliere l'ultima versione; `--tutte`), D8 A
  (la casa con un codice di luogo privato che non contiene mai nomi o indirizzi), D9 A (codici dal Nr). P1-P14 accettate; C1-C9
  accettati.
- 2026-11-15 - K-021 - **Km scritti solo su alcune righe** (K1, dalle schede vere): i km di una riga coprono il tratto dalla riga prima
  che ha dei km; una cella vuota e' "non scritto", mai 0; in una corsa fatta da una scheda `passaggi[].km` sono i km della riga e
  `km_totali` il piede (route_km usa gia' i totali). Il solo calcolo che leggeva i km dei passaggi come km di un tratto era il pezzo di
  corsa di un turno (turni.cpp): per una corsa di una scheda i km di un pezzo si sanno solo se i suoi capi hanno dei km (o sono i capi
  della corsa); altrimenti contano 0 con l'avviso K-CTR-172, mai una somma sbagliata in silenzio.
- 2026-11-15 - K-021 - **Avviso dell'accompagnatore con la regola dei dati** (aggiunta del supervisore): K-CTR-171 usa il parametro
  `assistente_a_bordo` del regolamento del contratto (nessun valore nel programma: senza il parametro nessun avviso), solo sulle corse
  fatte da una scheda (le uscite di oggi non cambiano; lo stesso controllo su tutte le corse, con il mezzo del turno, verra' con la
  fotografia dei giri). Con piu' scuole valgono i gradi di tutte (prudente); una condizione con i posti non si decide senza il mezzo:
  una variante lo dice. Il controllo richiede i dati particolari (le condizioni possono usare il tipo del servizio o del gruppo) e
  rivela un dato particolare quando la condizione che vale e' su un tipo, un'esigenza o un centro.
- 2026-11-15 - K-021 - **Le versioni e i loro elementi**: una versione = un servizio, un gruppo, una corsa, un calendario, con i codici
  dal Nr (`S-`, `G-`, `C-`, `CAL-`, poi `-V2`...); un codice gia' usato si salta al numero dopo; i numeri delle versioni tolte con
  `kzero togli-scheda` non si ridanno mai (restano nel registro, con riferimento e data). Una versione nuova accorcia quella che vale
  il giorno prima della data scelta e toglie quelle che cominciano da quella data in poi; il calendario accorciato si rifa' dalla
  versione (anche le date una per una dopo la fine se ne vanno: una data aggiunta varrebbe anche fuori dal periodo). Gli elementi delle
  versioni che restano non si rifanno mai (un profilo cambiato dopo non cambia i giorni passati). Il confronto con il pacchetto
  (K-CTR-170, kzero controlla) guarda solo i dati comuni che vengono dalla scheda: niente tipo, pedana, nome, liberta' oraria, codici
  esterni (dipendono dal profilo o sono riservati).
- 2026-11-15 - K-021 - **Le uscite delle schede senza i dati particolari** (trovato dalla prova dei comandi): tra le cose che cambiano
  tra due versioni non si dice quale casella particolare cambia (lo direbbe); una voce sola, "dati_particolari", riservata. Uscite
  nuove `schede` 1 e `togli_scheda` 1; descrivi resta alla versione 6 (i parametri nuovi usano forme che c'erano: `--validita-scheda`
  e' una riga sola con le voci separate da ";", non un parametro ripetuto).
- 2026-11-15 - K-021 - **Le date e gli orari che Excel trasforma in numeri**: in una colonna di date un numero e' una data di Excel,
  nel sistema della cartella di lavoro (1900, o 1904 se la cartella lo dice: il lettore Excel legge ora quel segno); in una colonna di
  orari un numero e' una frazione del giorno (fino a 47:59). Una data fuori dal 1900-2100 o un orario oltre 47:59 fermano la scheda.
- 2026-11-16 - K-021 - **Testi delle celle copiati nel registro** (fuzzing del K-021, primi minuti): un testo non UTF-8, o piu' lungo dei
  300 byte dei testi del formato, nel Nr o nell'ID rompeva la scrittura dei documenti (eccezione della libreria JSON). Nel programma il
  lettore Excel da' sempre UTF-8 valido, ma la regola deve reggere da sola: una cella cosi' non si legge (la scheda si ferma, variante
  0); per verso e momento, cadenza e calendario il registro tiene la parola del profilo (o il codice esterno normalizzato), mai il
  testo grezzo della cella. Il caso del fuzzing non puo' stare in tests/fuzz/casi (il deposito ammette solo testi UTF-8, K-016): e'
  una prova normale (Schede.CelleNonUtf8OTroppoLunghe) con il byte scritto nel codice.
- 2026-11-16 - **Controllo del modello**: decisione del supervisore, in questo progetto vale la regola "Controllo del modello" (REGOLE.md, Parte 3). Parole del supervisore, verbatim: «Se il modello dichiarato nel mandato non è quello in esecuzioni avvertimi prima di partire. Così posso modificare.» (dette il 12/11/2026 per l'altro progetto, estese a questo il 16/11/2026) - un mandato pensato per un modello e fatto da un altro costa crediti e qualita' senza che nessuno se ne accorga.
- 2026-11-16 - K-022 - **Un luogo una volta sola nella domanda di un gruppo**: una scheda con due giri passa due volte dallo stesso
  luogo con delle persone (l'infanzia: la scuola a meta' con le discese del primo giro e alla fine). Nella domanda del gruppo fatto da una
  scheda il luogo e' una volta sola, con salgono e scendono sommati, nell'ordine del primo passaggio; la corsa tiene i passaggi uno per
  uno. Perche': K-CTR-042 somma le corse per luogo e confronta la somma con ogni voce, e con due voci dava avvisi falsi. K-CTR-042 non
  cambia; il formato non vieta due voci con lo stesso luogo (un pacchetto scritto a mano potrebbe averle): avviso nuovo K-CTR-175, sulla
  seconda voce, una volta per luogo. Gli elementi gia' scritti dal K-021 non si rifanno da soli (le versioni che restano non si rifanno
  mai): K-CTR-170 li indica.
- 2026-11-16 - K-022 - **Numeri al singolare nei messaggi**: un messaggio del catalogo puo' scrivere un numero con la forma
  `{numero:uno|altri}` (il testo per 1, quello per gli altri numeri, 0 compreso; "#" al posto del numero). Con piu' di uno i testi del
  K-021 restano quelli di prima.
- 2026-11-16 - K-022 - **Confronti della domanda per luogo** (risposta B dell'arbitro, sostituisce "K-CTR-042 non cambia"): K-CTR-031
  (conteggi del gruppo contro i passeggeri uno per uno) e K-CTR-042 (domanda contro le corse) sommano le voci della domanda con lo stesso
  luogo e confrontano le somme; il problema sta sulla prima voce del luogo. Perche': una domanda con lo stesso luogo due volte non deve
  mai dare errori o avvisi falsi. K-CTR-175 resta come avviso di pulizia ("unire le voci").
- 2026-11-16 - K-022 - **Km non noti dei pezzi di corsa da scheda** (risposta A dell'arbitro, sostituisce "contano 0 con l'avviso" del
  K-021): in `kzero giornata` i km di un pezzo i cui capi non hanno km sono "non noti" (null nel JSON), anche nei passaggi del pezzo
  (sulla scheda i km di una riga possono venire da prima del pezzo); i totali del turno e della giornata sono la somma dei km noti,
  "almeno" nel testo, con `pezzi_km_non_noti`. Perche': i km che si fatturano vengono dal piede della scheda, sempre noto; i totali del
  turno servono a contare i km fatti, e "almeno N" e' meglio di niente, mentre 0 sembra un valore vero. Giornata versione 6 per tutte le
  uscite (forma nuova = versione nuova): i valori di oggi restano uguali, cambiano la versione e il campo nuovo a 0.
- 2026-11-16 - K-022 - **Pacchetti scritti con la lettura del K-021** (risposta C dell'arbitro, nessun codice: nessun pacchetto vero ha
  schede): una scheda a due giri letta con il K-021 ha il gruppo con lo stesso luogo due volte; dopo il K-022 ha gli avvisi K-CTR-175 e
  K-CTR-170 e nessun problema falso. Rimedio: `kzero togli-scheda` e una nuova lettura della scheda, oppure la versione dopo della
  scheda, che rifa' gli elementi.
- 2026-11-18 - K-023 - **Risposte dell'arbitro alle domande prima del codice** (D1-D6, P1-P10, tutte le prime scelte): coincidenza solo
  con una scuola nell'intestazione (D1 A); interruzioni che si sovrappongono = la scheda si ferma (D2 A); uscita `schede` versione 2 con
  le interruzioni lette (D3 A); K-CTR-176 dice anche "autorizzato solo a voce" (D4 A); una frase al condizionale nel messaggio della
  variante 32 (D5 A); una versione senza giorni ferma la scheda, dentro il K-023 (D6 A). P1-P10 accettate come proposte.
- 2026-11-18 - K-023 - **Interruzioni della scheda**: un quarto foglio facoltativo (Nr, Dal, Al, date comprese), nominato da un profilo alla
  versione 2 (`fogli.interruzioni` e `colonne.interruzioni`, insieme); i profili alla versione 1 si leggono ancora e non hanno il foglio.
  Nel calendario della versione ogni interruzione e' una sospensione (motivo "Interruzione della scheda") **tagliata al periodo della
  versione**: una sospensione fuori dal periodo sarebbe un errore (K-CTR-013) e un'interruzione a cavallo di due versioni va per meta' in
  ognuna. Tot Giorni si confronta con i giorni del calendario contati come insieme (mai una sottrazione: un giorno gia' fuori dal
  calendario di base non si toglie due volte). Le interruzioni che non tornano fermano la scheda (K-CTR-160: 43 rovesciata, 44 fuori dal
  periodo della scheda, 45 sovrapposte, 46 con dentro una data elencata, perche' nel calendario la sospensione vincerebbe sulla data e
  sarebbe K-CTR-014); il programma non ne corregge nessuna. Il registro `schede_servizi` si scrive sempre alla versione 2 (contiene la
  1, come `servizi.json` 4 nel K-021); la copia della scheda ha le interruzioni, che contano in "cosa cambia" e nel confronto K-CTR-170
  (anche le sospensioni del calendario).
- 2026-11-18 - K-023 - **Uscita di leggi-schede alla versione 2 per tutti** (D3, accettato dall'arbitro): il JSON (`schede` 2) ha
  `righe.interruzioni` e, per ogni scheda, `interruzioni`, anche con i profili di oggi (campi vuoti: 0 e []); il **testo resta uguale**
  con i profili di oggi (la riga "Righe" dice le interruzioni solo se il profilo ha il foglio; la riga dei periodi solo per le schede che
  ne hanno). Perche': forma nuova = versione nuova (come `giornata` 6 nel K-022); la versione 1 resta tra quelle non piu' prodotte.
  K-CTR-163 ha una variante per le schede con interruzioni (il messaggio di oggi non cambia).
- 2026-11-18 - K-023 - **Una versione senza giorni non si scrive** (D6): una versione nuova senza nessun giorno di servizio dalla data
  scelta, o una versione di prima che accorciata resterebbe senza giorni, ferma la scheda (K-CTR-160 variante 47): niente scritto, gli
  avvisi della lettura di quella scheda tolti. Perche': prima si scriveva, e `kzero controlla` trovava poi K-CTR-015 (errore) che ferma la
  giornata. Il programma non sceglie un'altra data e non toglie la versione di prima: lo fa l'utente. Si guarda il periodo della versione
  (non quello del pacchetto: una scheda fuori dal periodo del pacchetto resta un avviso del pacchetto, K-CTR-015). Effetto su una prova del
  K-022 (S11): le stesse cifre lette come date del 1900 cadono fuori dal calendario, e la scheda ora si ferma.
- 2026-11-18 - K-023 - **Coincidenze (punto di trasbordo)**: una scuola dell'intestazione senza la sua riga non ferma la scheda solo se a.
  la scheda ha una scuola sola, b. la corsa finisce (andata) o comincia (ritorno) in un punto di trasbordo autorizzato (un luogo pubblico
  con il blocco `trasbordo`, lo stesso criterio di K-CTR-023; anche a voce), c. li' scende (o sale) almeno una persona, accompagnatore
  escluso. Avviso K-CTR-176 (solo nella lettura; varianti 1 ritorno, 2 e 3 a voce). Il gruppo **tiene la sua scuola**: e' la meta della
  persona, ed e' cio' che lega la casa a un luogo sensibile (`LegameSensibile`: la corsa A non passa dal centro e le schede non scrivono
  trasbordi; senza la scuola sul gruppo la casa di chi va in un centro diurno resterebbe un dato personale normale). Per questo, con due
  scuole (il gruppo senza scuola, D3 del K-021) mai la coincidenza (D1). La corsa non ha `trasbordi` (la meta' di B non si sa: K-CTR-024
  sarebbe un errore). Nessun controllo di oggi cambia: K-CTR-021 (attesa concordata, dato della scuola), K-CTR-037 (durata massima
  definita, non misurata), K-CTR-171 (grado delle scuole della scheda), K-CTR-023 ... 027 (trasbordi scritti, che le schede non scrivono),
  K-CTR-043 (sul luogo, in `kzero controlla`).
- 2026-11-18 - K-023 - **Controlli d'arrivo futuri** (regola per quando arriveranno; oggi nessun controllo confronta una corsa con l'orario
  delle lezioni, l'attesa per corsa, la finestra del gruppo o la durata a bordo fino alla scuola): l'arrivo a scuola di un gruppo si
  controlla sulla corsa che passa dalla sua scuola. Se la corsa del gruppo finisce (o comincia) in un punto di trasbordo senza passare
  dalla scuola, arrivo, attesa, finestra e durata fino alla scuola si contano sulla catena A -> B quando il legame ci sara'; finche' non
  c'e', "non verificato" (regola del K-017), mai un avviso falso e mai "regolare".
- 2026-11-18 - K-023 - **Limite: il legame A -> B della coincidenza non c'e'**. K-Zero non controlla che la persona che scende da A al punto
  di trasbordo sia quella che sale su B, ne' che B passi da li' dopo A (e con il margine del manifesto). Va nel mandato del confronto tra
  l'elenco e le schede; fino ad allora K-CTR-176 dice di vederlo a mano.
- 2026-11-18 - K-023 - **Codici doppi nel registro e nei profili delle schede** (fuzzing del K-023, file schede_servizi.json, dopo 10
  minuti con il seme nuovo del registro alla versione 2): due schede del registro, o due profili delle schede, con lo stesso codice davano
  K-CTR-009 senza il punto in cui il codice compare la prima volta, e il messaggio non si poteva scrivere (errore interno in `kzero
  controlla`). Il difetto c'era dal K-021: il bersaglio del registro non aveva un seme vero. Ora come tutti gli altri codici doppi; il caso
  sta in tests/fuzz/casi/pacchetto-schede_servizi.json.
- 2026-11-22 - K-024 - **Risposte dell'arbitro alle domande prima del codice** (D1-D9, P1-P9): D1 A (il tipo del profilo e quello di ogni
  regola particolari, profilo alla versione 3; colonna e valori delle regole comuni; nel registro alla versione 3 tipo, origine e regola
  nella copia della scheda, particolari); D2 A (due regole con tipi diversi fermano la scheda; la stessa parola in due regole della stessa
  colonna e' un profilo ambiguo, comune); D3 A (solo servizio, scuole, calendario, cadenza; solo il foglio Schede); D4 A; D5 A; D6 A; D7
  come la tabella, con la variante 2 di K-CTR-177 e il controllo anche in `kzero controlla`; D8 B (non A); D9 A. P1-P9 accettate; K-CTR-137
  sui valori delle regole resta come oggi (la definizione `parola`); nel testo senza il permesso la riga del tipo resta quella di oggi.
- 2026-11-22 - K-024 - **Limite chiuso: il tipo delle schede si leggeva dai dati comuni** (dal K-021, trovato prima del codice del K-024 e
  verificato dall'arbitro su main): il registro delle schede (comune) dice con quale profilo e' stata letta ogni scheda, e il profilo (tutto
  comune nelle versioni 1 e 2) dice il tipo; chi vedeva solo i dati comuni sapeva il tipo di ogni servizio fatto da una scheda (per il K-017
  deve restare "non noto"). Chiuso dal profilo alla versione 3: il tipo (del profilo e di ogni regola) e' particolare e va nella cassaforte;
  chi vede solo i comuni vede la regola (colonna e valori) ma non il tipo che da'. Nascondere la parola che fa scattare la regola non sarebbe
  bastato: la stessa informazione sta nel calendario del servizio (o nella scuola del gruppo, o nel nome del servizio), che resta comune per
  chi pianifica. I profili alla versione 1 e 2 si leggono come prima, con il tipo comune: `kzero controlla` da' l'avviso K-CTR-178 per ognuno,
  di qualsiasi tipo, con un testo che non dice il tipo (D8 B: i pacchetti di oggi sono solo di prova, e chi usera' un profilo vecchio con dati
  veri deve saperlo). Il rischio che resta (chi conosce da fuori il calendario del committente) e' in docs/sicurezza.md.
- 2026-11-22 - K-024 - **Tipo del servizio scelto per scheda**: le regole del tipo del profilo (versione 3) guardano una colonna del foglio
  delle schede (solo i testi: verso e momento, scuole, calendario, cadenza) e scattano se la cella, tutta, e' uno dei valori (per le scuole,
  una delle scuole della cella), confrontati come le parole del profilo e i codici esterni (senza maiuscole, accenti, punteggiatura e spazi
  doppi). Si guardano dopo che la scheda e' stata letta tutta. Nessuna regola: il tipo del profilo, come prima. Regole con lo stesso tipo
  (tipo, gruppo e le due descrizioni): quel tipo, origine la prima nell'ordine del profilo. Tipi diversi (o non noti con piu' regole): la
  scheda si ferma (K-CTR-160 variante 48, con i codici delle regole, mai i tipi; particolare). La stessa parola in due regole che guardano la
  stessa colonna: K-CTR-173 variante 6 (comune: non servono i tipi); il codice di una regola due volte nel profilo: K-CTR-009. La regola da'
  solo il tipo (servizio e gruppo, con le descrizioni): la liberta' oraria resta quella del profilo, perche' e' un dato comune del servizio e
  direbbe quali schede hanno fatto scattare la regola (D9). Il programma non conosce nessuna parola di un committente.
- 2026-11-22 - K-024 - **Il tipo fa parte della versione** (D4): la stessa scheda con un altro tipo e' una versione nuova, con le regole di
  sempre (la data la sceglie l'utente, i giorni prima non cambiano); "tipo" e' tra le cose che cambiano, particolare. Per una versione scritta
  prima del K-024 (senza il tipo nel registro) il tipo e' quello del suo servizio e del suo gruppo nel pacchetto (`leggi-schede` ha sempre
  tutti e due i permessi); senza il servizio, o con un tipo non noto, il tipo non si confronta. Il registro non riscrive le versioni che
  restano: quelle di prima del K-024 restano senza il tipo. Gli elementi di una versione si fanno con il suo tipo; quelli delle versioni di
  prima del K-024 (solo per il confronto K-CTR-170, che non guarda il tipo) con il tipo del profilo, e senza tipo se non e' noto.
- 2026-11-22 - K-024 - **Il numero dei disabili** (D5, D6, D7): colonna facoltativa del profilo alla versione 3; solo il numero, mai nomi o
  codici; sta solo nella copia della scheda nel registro (particolare): servizio, gruppo e corsa non cambiano, perche' la scheda non dice dove
  salgono i disabili e un numero non si divide mai indovinando. Cella vuota = "non scritto" (nessun controllo, mai 0); il numero quando la
  scheda ha la voce, 0 se la voce c'e' ma e' vuota (il foglio Istruzioni del modello lo aggiorna l'arbitro: non e' nel deposito). Scritto male
  (anche una cella illeggibile: la variante 0, comune, direbbe che nella colonna c'e' qualcosa) ferma la scheda (K-CTR-160 variante 49);
  piu' delle persone a bordo (Totali alunni comprende l'accompagnatore: meno 1 se la scheda lo ha) anche (variante 50); tutte e due
  particolari. Avviso K-CTR-177 (particolare; richiede i dati particolari): variante 0 tipo disabili con 0; 1 disabili a bordo di un servizio
  scolastico, di linea o NCC (promiscuo di fatto); 2 tipo disabili con a bordo anche persone che non sono disabili; niente con `altro`.
  Nella lettura con il tipo scelto (tolto con la variante 47, come gli altri avvisi della lettura); in `kzero controlla` per ogni versione del
  registro con il tipo del suo servizio nel pacchetto (nella domanda D7 avevo scritto "l'ultima copia": ogni versione ha il suo servizio, e
  guardarle tutte non dice di piu' a nessuno). Versioni: due numeri scritti diversi fanno una versione nuova; "non scritto" da una parte non
  si confronta (chi aggiunge la colonna al profilo e rilegge lo stesso file non rifa' tutte le schede).
- 2026-11-22 - K-024 - **Uscite**: registro `schede_servizi` sempre alla versione 3 (contiene la 1 e la 2); uscita di `leggi-schede` alla
  versione 3 (`schede` 3, la 2 tra le non piu' prodotte): nel blocco `particolari` anche `tipo_gruppo`, `da`, `regola`, `disabili`. Nel testo,
  con i profili di oggi (senza regole e senza la colonna), la riga del tipo resta quella di prima; con le regole dice il gruppo e da dove
  viene il tipo, con la colonna il numero. Senza `--includi-dati-particolari` nessun segno della regola: la riga del tipo non c'e' (come
  prima), gli avvisi particolari si contano soltanto, e una scheda ferma per un motivo particolare (varianti 48-50) dice "il motivo
  riguarda i dati particolari" invece di rimandare a un problema che non e' elencato.
- 2026-11-23 - K-025 - **Risposte dell'arbitro alle domande prima del codice** (D1-D9): ordine nuovo della lettura approvato (errori della
  riga, altro contratto, uguale all'ultima versione, poi tutto il resto solo per le nuove e le cambiate) con la riga nuova del riepilogo;
  D1 A (la scelta per una scheda uguale non fa niente e l'uscita lo dice); D1-bis A (K-ERR-056 prima della password); D2 B (K-CTR-179 solo
  nella lettura, "rileggere quello giusto prima di scrivere"); D3 A; D4 come proposto; D5 B con D5-bis (anche K-CTR-177); D6 come
  proposto; D7 solo `scelta_scheda_non_usata` (niente oggetto con valori fissi: il conto e' gia' in `conteggi.uguali`); D8 A; D9 A.
- 2026-11-23 - K-025 - **Rileggere il file intero e' normale: la scheda uguale prima della data**. Il committente manda ogni volta il file
  intero; la prova dell'arbitro su un pacchetto vero (29 schede rilette subito dopo la prima lettura) dava 25 schede ferme per K-CTR-162
  senza `--validita`, e con `--validita presa-in-carico` 5 ferme (data scelta dopo la disattivazione) e 24 K-CTR-165, perche' la scelta
  della data e gli avvisi della lettura venivano prima del confronto con l'ultima versione. Ora, per ogni scheda: 1. gli errori della riga
  (anche su una scheda uguale: una scheda che oggi non si legge si ferma, es. un punto di trasbordo non piu' autorizzato, variante 32); 2.
  lo stesso ID con un altro contratto o committente (variante 40); 3. contenuto uguale all'ultima versione (`same_card` del K-024, tipo e
  disabili compresi) = uguale, senza scelta della data, senza avvisi della lettura (K-CTR-163, 164, 165, 166, 176, 177), niente scritto;
  4. solo per le nuove e le cambiate, tutto come prima. Le schede cambiate si leggono come prima (una scheda cambiata e gia' finita, con
  `--validita presa-in-carico`, si ferma ancora con la variante 39: una versione nuova non avrebbe giorni). K-CTR-165 solo quando la scheda
  diventa davvero nuova o una versione nuova. Nell'uscita della lettura anche K-CTR-169 e 171 solo per le schede scritte (D3).
- 2026-11-23 - K-025 - **Una scelta che non serve o che non trova la sua scheda**: una voce di `--validita-scheda` per una scheda uguale non
  fa niente e l'uscita lo dice (testo; JSON `scelta_scheda_non_usata`, uscita `schede` 4, la 3 tra le non piu' prodotte); una voce con un
  Nr che non e' nel foglio delle schede e' l'errore K-ERR-056, prima della password (si confrontano i Nr del file come le chiavi del Nr,
  senza aprire la cassaforte): prima si perdeva in silenzio, e una scheda che non aveva bisogno della scelta valeva dall'attivazione.
- 2026-11-23 - K-025 - **Uguale a una versione di prima** (D2 B): non e' uguale (tornare com'era e' un cambio vero: versione nuova, con le
  regole di sempre), con l'avviso K-CTR-179 solo nella lettura (la versione di prima piu' recente con lo stesso contenuto): forse il file
  e' vecchio, e chi rilegge ogni mese con `--validita presa-in-carico` scriverebbe in silenzio una versione "all'indietro" per ogni scheda
  cambiata nel frattempo. Comune: dice solo che il contenuto e' uguale a quello di un'altra versione.
- 2026-11-23 - K-025 - **Gli avvisi che descrivono il pacchetto anche in `kzero controlla`**: K-CTR-163, 164 e 176, come K-CTR-177, su ogni
  versione di ogni scheda del registro, con varianti proprie (il testo della lettura parla del file: "la scheda va avanti"; `{scheda}` e'
  il Nr nella lettura, il codice nel registro) e la versione nel messaggio. K-CTR-163 conta nel periodo della scheda (attivazione,
  disattivazione), come nella lettura: Tot Giorni e' il conto del committente per tutta la scheda, e con il periodo di una versione
  accorciata sarebbe sempre falso; con il calendario di base del pacchetto di oggi (un calendario cambiato a mano dopo la lettura da' l'avviso,
  o lo toglie: e' un'informazione vera sul pacchetto). Niente 163 e 164 senza il calendario di base, niente 176 senza la scuola o il punto
  (c'e' K-CTR-010; sarebbero falsi). Una regola sola per la lettura e per controlla (`card_listed_dates_outside`, `card_days`,
  `card_end_without_school`).
- 2026-11-23 - K-025 - **Un avviso per scheda quando piu' versioni danno lo stesso risultato** (D5 B, anche K-CTR-177): una versione nata
  per un orario cambiato copia Tot Giorni, calendario, date e trasbordo, e con un avviso per versione ogni cambio aggiungerebbe un doppione
  dello stesso fatto. Stesso controllo, stessa variante e stessi numeri = un avviso, sulla piu' recente di quelle versioni, con le versioni
  nel messaggio ("versioni 1, 2"); risultati diversi restano separati. Cambia il testo di K-CTR-177 in `controlla` (varianti 3-5), non nella
  lettura.
- 2026-11-23 - K-025 - **La coincidenza che non vale piu'** (D8 A): se dopo la lettura un punto di trasbordo perde l'autorizzazione (il blocco
  `trasbordo` tolto), la rilettura del file ferma la scheda (variante 32: gli errori della riga vengono prima dell'"uguale"), e `kzero
  controlla` lo dice con K-CTR-176 varianti 8 e 9 (la corsa finisce o comincia in un luogo pubblico che non e' un punto di trasbordo
  autorizzato, senza passare dalla scuola: la coincidenza non vale). Mai su una scuola o una casa (sarebbe un altro caso, non una
  coincidenza).
- 2026-11-23 - K-025 - **Il profilo nel registro** (D9 A, trovato prima del codice): `schede[].profilo` e' il profilo della prima lettura e
  non cambia con le versioni dopo (il documento diceva "dell'ultima lettura"); il programma non cambia. Effetto quasi nullo: K-CTR-170 non
  guarda i campi che dipendono dal profilo, e il profilo conta solo per il separatore del Nr in K-CTR-169.
- 2026-11-24 - K-026 - **Risposte dell'arbitro alle domande prima del codice** (D1-D9, P1-P10): D1 A con due condizioni (si completa solo
  cio' che manca, mai un testo scritto diverso, che e' una versione nuova; il completamento resta tracciato nella copia dell'ultima versione
  con la data e il riferimento della lettura); D2 A, D3 A, D4 A, D5 A (i giorni di servizio della versione), D6 A (e i mezzi ipotetici
  esclusi), D7 A, D8 A, D9 tutte le varianti (0-9). P1-P10 accettate; di P10 niente in questo mandato (Totali alunni contro i posti: K-028;
  Attrezzato contro la pedana, targhe doppie in mezzi.json, mezzo della scheda contro mezzo del turno: mandati futuri). Nei mandati solo
  targhe inventate.
- 2026-11-24 - K-026 - **Il mezzo della scheda**: la riga "Mezzo" della scheda del committente; nel modello una colonna facoltativa del
  profilo alla versione 4 (`colonne.schede.mezzo`) con **solo la targa** (D3: la descrizione accanto non si copia; una cella con la targa e
  altro dopo non si riconosce, con un avviso che lo dice). Cella vuota, o senza lettere ne' cifre, = non scritto (D7); illeggibile ferma la
  scheda (variante 0, come ogni colonna). La targa si confronta con `mezzi[].targa` tenendo solo lettere e cifre, come le parole del profilo
  (D4: spazi, anche quelli speciali dei PDF, trattini di ogni tipo, punteggiatura e maiuscole non contano). Si riconosce solo tra i mezzi
  dell'azienda del contratto e quelli di altre aziende in prestito a lei nei **giorni di servizio** della versione (D5: il calendario della
  scheda nel periodo, interruzioni comprese; un prestito che copre una parte dei giorni: riconosciuto con l'avviso; nessun giorno: non
  riconosciuto); mai i mezzi ipotetici; mai una targa che e' su piu' mezzi del pacchetto (D6: una targa vera e' unica). Il riconoscimento
  si fa nel confronto con il registro (serve il periodo della versione), una regola sola per la lettura, `kzero controlla` e K-CTR-171
  (`match_card_vehicle` nel nucleo). Il mezzo non ferma mai una scheda. Il codice del mezzo riconosciuto e il testo scritto vanno nella copia
  della scheda (registro alla versione 4), dato comune. **Non e' il mezzo del turno**: servizio, gruppo, corsa, calendario e turni non
  cambiano.
- 2026-11-24 - K-026 - **Il mezzo aggiunto a una scheda uguale** (D1, errore del mandato trovato prima del codice): "non scritto non si
  confronta" (K-024 D6) e "uguale = niente scritto" (K-025) insieme facevano si' che il mezzo non entrasse mai nelle schede gia' lette (la
  colonna aggiunta dopo, o un mezzo aggiunto al pacchetto dopo la lettura): K-CTR-171 e il K-028 non lo avrebbero visto finche' il
  committente non cambiava la scheda per altro. Ora una scheda uguale all'ultima versione, la cui copia non ha il mezzo o lo ha senza un
  mezzo riconosciuto (o con un mezzo che non c'e' piu'), resta "uguale" (niente versione nuova, niente scelta della data, nessun elemento
  rifatto), ma la copia dell'**ultima versione** prende quello che le manca (il testo, e il codice se ora si riconosce), con la data
  (`--data`) e il riferimento della lettura (`mezzo.aggiunte[]`); mai un testo scritto diverso (non e' uguale: e' una versione nuova); solo
  l'ultima versione (il file descrive solo quella). Cambia la regola del K-025: "uguale = niente di nuovo nel pacchetto, al massimo il mezzo
  nella copia". Lo stesso file con lo stesso pacchetto non aggiunge niente la seconda volta (anche nel fuzzing). Per le schede completate la
  lettura da' gli avvisi del mezzo (K-CTR-180) e K-CTR-171, come per le scritte; servizio, corsa e calendario non cambiano.
- 2026-11-24 - K-026 - **Il mezzo nelle versioni** (D2): una versione nuova solo se il testo normalizzato cambia tra due celle scritte (non il
  mezzo riconosciuto: un testo cambiato e non riconosciuto ne' prima ne' dopo deve fare una versione nuova); "non scritto" da una parte non
  si confronta, come il numero dei disabili. Conseguenze accettate: una cella svuotata dopo non toglie il mezzo dalla copia; una versione
  nuova fatta per altro con la cella vuota ha la copia senza il mezzo (il file non lo dice). "Mezzo" e' tra le cose che cambiano (comune).
- 2026-11-24 - K-026 - **K-CTR-171 con i posti del mezzo** (D8): con il mezzo della scheda riconosciuto e ancora nel pacchetto, una
  condizione con i posti si decide con i suoi posti (varianti 4 e 5: l'avviso dice il mezzo e i posti; con i posti uguali o meno della
  soglia la condizione non vale); con il mezzo scritto e non riconosciuto (o non piu' nel pacchetto) varianti 6 e 7 ("dipende dal mezzo, e
  quello della scheda non e' riconosciuto"); senza il mezzo scritto come prima (1 e 3). Una condizione senza i posti vince su quelle con i
  posti. Il controllo con il mezzo del turno resta per la fotografia dei giri.
- 2026-11-24 - K-026 - **K-CTR-180** (D9, avviso comune): nella lettura (schede scritte o completate) 0 targa che non c'e', 1 mezzo di
  un'altra azienda senza prestito, 2 targa su piu' mezzi, 3 prestito per una parte dei giorni (riconosciuto), 4 la cella comincia con una
  targa e ha altro dopo (solo un aiuto, mai un riconoscimento); in `kzero controlla` su ogni versione, con il pacchetto di oggi e il periodo
  di oggi della versione (dopo i tagli), un avviso per scheda quando piu' versioni danno lo stesso risultato: 5 non riconosciuto alla
  lettura, 6 come 5 sull'ultima versione ma oggi si riconoscerebbe (rileggere il file), 7 non piu' nel pacchetto, 8 oggi senza prestito, 9
  oggi con un prestito per una parte dei giorni. Il testo scritto e' nel messaggio: e' un dato comune del registro (l'uscita `schede` dice
  "nessun valore di una cella nei messaggi, tranne il mezzo scritto").
- 2026-11-24 - K-026 - **Uscite**: profilo `profili_schede` alla versione 4 (le 1-3 si leggono ancora; un profilo che non nomina la colonna
  legge come prima); registro `schede_servizi` sempre alla versione 4 (`scheda.mezzo`: `scritto`, `codice`, `aggiunte[]`; il testo con la
  definizione `testo`, quindi nell'avviso sui nomi liberi del K-018, come il Nr e l'ID); uscita di `leggi-schede` alla versione 5 (`schede`
  5, la 4 tra le non piu' prodotte): `mezzo` per scheda (`scritto`, `codice`, `riconosciuto`, `aggiunto`), "mezzo" tra le cose che
  cambiano, `conteggi.mezzi_aggiunti`. Nel testo una riga "Mezzo della scheda" per le schede scritte e completate solo se il profilo ha la
  colonna (o la versione ha il mezzo): con i profili di oggi il testo non cambia, anche la riga del riepilogo delle uguali.
- 2026-11-24 - K-027 - **Dove stanno i punti degli utenti** (D1): in `elenco_utenti.json` alla **versione 3**, dentro ogni utente (`punti`,
  per tratta, con la storia; `non_frequenta`), insieme agli sblocchi per giorni e per periodo. Le versioni 1 e 2 si leggono ancora (gli sblocchi
  di allora valgono sempre); i comandi scrivono la 3. Il nome e' "punto" (non "assegnazione": `assegnazioni.json` e' un'altra cosa). Una
  lettura del file del committente porta avanti punti e periodi come gli sblocchi (`merge_list`): non li cambia mai; un utente che esce o si
  cancella porta via i suoi.
- 2026-11-24 - K-027 - **Il punto punta al passaggio** (D2): scheda (l'ID del committente) + luogo + **volta** (1a, 2a... volta che la scheda
  passa da quel luogo, nell'ordine delle righe) + la versione su cui si e' confermato. In un'altra versione e' lo stesso passaggio solo se il
  luogo c'e' lo stesso numero di volte (se no avviso K-CTR-185, **mai riagganciato**); una volta che non c'e' piu' non si conta (K-CTR-184).
  Con un luogo piu' volte nella scheda la volta va scritta (K-ERR-057): mai un passaggio scelto dal programma.
- 2026-11-24 - K-027 - **La storia**: una voce nuova dal giorno D chiude quella di prima al giorno D-1; le voci con un dal uguale o dopo
  diventano "sostituite" (restano nella storia, con la data e il riferimento della nuova); **i giorni prima non cambiano mai**. Una voce
  senza regole ("nessuno") dice che da quel giorno l'utente non ha un punto. Ogni voce ha il riferimento e la data scritti dall'utente di
  K-Zero, l'origine (proposta confermata o a mano) e, con la proposta, la fonte (fermata indicata o stradario).
- 2026-11-24 - K-027 - **K-Zero propone, una persona conferma** (D10, P3, P4): `kzero proponi-punti` legge soltanto e stampa i candidati (la
  fermata indicata dal committente, poi lo stradario dell'azienda per la scuola o il grado) e le righe pronte; con piu' candidati li elenca
  tutti e non sceglie. `kzero conferma-punti` scrive solo le righe ricevute sull'ingresso standard, ognuna ancora candidata della proposta di
  quel giorno (altrimenti K-ERR-057 e niente scritto); nessun "conferma tutto". `kzero assegna-punto` scrive a mano. `--riferimento` e
  `--data` obbligatori; senza `--scrivi` anteprima.
- 2026-11-24 - K-027 - **Legame con la salute attraverso la scheda** (D3): nome e casa di un utente vanno tra i legati (particolari) anche se un
  suo punto, in tutta la storia, e' in un luogo sensibile o in una casa legata, oppure su una scheda per disabili o individualizzata (il tipo
  o la casella in una versione della copia, o il suo servizio). La regola e' per persona, in `LegameSensibile`: gli altri utenti della stessa
  scheda non cambiano. I punti restano dati comuni (come la fermata indicata); chi ha detto uno sblocco a voce e la nota di "non frequenta"
  sono personali.
- 2026-11-24 - K-027 - **In quali giorni viaggia un utente** (D4, D6): dai suoi orari (giorno, ora e date), solo nei **giorni di scuola**: i
  giorni in cui vale almeno uno dei calendari di base delle schede della sua scuola. L'ora del file e' l'ora delle lezioni (entrata o
  uscita), non quella di salita: nella proposta una scheda e' candidata se alla scuola arriva (andata) tra l'ora meno l'attesa e l'ora, o
  parte (ritorno) tra l'ora e l'ora piu' l'attesa (l'attesa concordata della scuola, se no quella del regolamento; senza attese solo "non
  dopo" e "non prima"). Senza orari i giorni "non si sanno" (K-CTR-189): nel confronto conta in tutti i giorni della scheda del suo punto;
  mai giorni inventati.
- 2026-11-24 - K-027 - **Il confronto con le schede** (P6): per ogni versione, giorno della settimana e periodo, gli utenti con il punto
  contro St. Car. (andata) e St. Scar. (ritorno) di ogni passaggio, **senza l'accompagnatore** dove lo dice la sua colonna; le discese (o
  salite) alla scuola si confrontano con chi va in quella scuola (scuola di scarico), mai dividendo i St. Car. tra le scuole. Contano gli
  attivi e i sospesi sbloccati quel giorno, mai chi "non frequenta". Solo avvisi (K-CTR-181 ... 189), in `kzero controlla` e in `kzero
  confronta-schede`; **la scheda e l'elenco non si correggono mai da soli**.
- 2026-11-24 - K-027 - **"Senza punto" e' un avviso** (D5, D12): uno per utente e tratta con i giorni, in testa agli avvisi del confronto
  (K-CTR-183); un errore fermerebbe `kzero giornata` a inizio anno per un lavoro non ancora fatto. Per tutti gli elenchi del pacchetto.
- 2026-11-24 - K-027 - **Doppia tratta** (D7): una voce puo' avere piu' regole (con giorni o "sempre"); e' doppia solo con **luoghi diversi**
  (es. due case) e vuole il consenso del committente (assegna-punto la rifiuta senza, K-CTR-187 lo dice dopo una correzione a mano); lo stesso
  luogo su schede diverse in giorni diversi non e' una doppia. Il committente conta la doppia su tutte e due le fermate: nel confronto conta
  in tutti e due i passaggi, segnato "doppio", e alla scuola una volta per ogni passaggio contato (le discese della scheda sono la somma
  delle salite); con i due passaggi sulla stessa versione di scheda l'uscita dice "doppio sulla stessa scheda" (a bordo e' un posto solo: i
  posti li conta il K-028).
- 2026-11-24 - K-027 - **Non frequenta** (D8, corretta dall'arbitro il 25/11): l'utente iscritto e attivo che al momento non usa il mezzo.
  Un periodo (dal, al facoltativo), per tutte le tratte della nostra azienda o per alcune, con un motivo a scelta fissa (comune: `famiglia`,
  `altro_mezzo`, `assente`, `altro`) e una nota facoltativa (personale). Periodi che non si sovrappongono; `--fino-al` chiude, `--togli`
  toglie. Chi non c'e' piu' e non tornera' (es. trasferito) non e' un periodo: si toglie dall'elenco (`kzero togli-da-elenco`, K-020); per
  questo "ritirato" non e' tra i motivi. Fino alla correzione il periodo si chiamava "non viaggia" (comando `non-viaggia`, campo
  `non_viaggia`), con "ritirato" tra i motivi: mai unito a main.
- 2026-11-24 - K-027 - **Sblocchi per giorni, per periodo e a voce** (D9): `kzero sblocco` con `--giorni`, `--dal`, `--al` e `--a-voce`
  (chi l'ha detto sull'ingresso standard, personale); `--riferimento` e `--data` restano obbligatori. Piu' sblocchi della stessa tratta senza
  giorni in comune; quelli delle versioni 1 e 2 valgono sempre. Senza anteprima, come prima (P4).
- 2026-11-24 - K-027 - **La coincidenza** (D11): chi ha il punto su una scheda che finisce (o comincia) in un punto di trasbordo per la sua
  scuola si conta li'; il proseguimento con l'altra scheda (legame A -> B) non e' controllato: un mandato suo.
- 2026-11-24 - K-027 - **Lo stradario** (P5): file nuovo `stradari.json` (versione 1, tutto comune), uno per azienda: per comune, frazione,
  via, civici (dal, al, lato) e, se serve, scuola o grado, il punto di raccolta (un luogo pubblico). La casa si confronta come i nomi dei
  luoghi; nessuna abbreviazione si indovina. Non ha anno; lo stradario da Excel e quello ricavato dai punti dell'anno prima: non in questo
  mandato. Errori nello stradario: K-CTR-190.
- 2026-11-24 - K-027 - **Uscite e codici**: elenco `elenco_utenti` 3, `stradari` 1, `sblocco` 2 (giorni, dal, al, a voce), `punti` 1 (uscita di
  assegna-punto, conferma-punti e non-frequenta), `proposte_punti` 1, `confronto_schede` 1. Errori K-ERR-057 (punto non ammesso) e 058 ("non
  viaggia" non ammesso); controlli K-CTR-181 ... 190 e K-CTR-140 varianti 5-10. K-CTR-151 al singolare con una riga (punto 5).
- 2026-11-30 - K-028 - **Risposte dell'arbitro alle domande prima del codice** (K-028-domande-per-l-arbitro.md): D1-D13 tutte A; P1-P3 e P5-P13
  accettate come proposte; P4 con una correzione (dati veri, non un'ipotesi): chi arriva in coincidenza non e' sempre gia' nei St. Car. della
  scheda dopo (un disabile arriva con la sua scheda individuale al punto di trasbordo vicino all'asilo e resta sul mezzo dell'asilo per i giri;
  la scheda dell'asilo conta solo i bambini e l'accompagnatore). Punto 0 (le prove mancanti del K-027) accettato.
- 2026-11-30 - K-028 - **Il giro** (P1): una riga di scuola e' una riga in una scuola dell'intestazione (`CardStopMatch::School`); alunni = St.
  Car. e St. Scar. senza l'accompagnatore. All'andata un giro finisce alla riga di scuola con discese di alunni se dopo salgono altri alunni
  (piu' righe di scuola di fila senza salite in mezzo: all'ultima; salite nella stessa riga: del giro dopo); al ritorno comincia alla riga di
  scuola con salite di alunni se prima ne sono scesi (piu' righe di fila: alla prima). Il giro e' il tempo tra due confini: il tratto che parte
  dalla scuola e' del giro dopo, e chi resta a bordo (l'accompagnatore, chi va piu' avanti, chi viene da altre schede) occupa posti anche li':
  **mai "a bordo 0 = giro finito"**. Le discese in luoghi che non sono righe di scuola non chiudono il giro. Numeri che non tornano (a bordo
  sotto 0, qualcuno a bordo alla fine: solo un registro scritto a mano) = un giro solo con a bordo i Totali alunni (K-CTR-191 v0); un giro di
  andata con salite e nessuno scarico a scuola, fuori dalla coincidenza del K-023, e' segnato (v1). Ora di partenza e di arrivo = la prima e
  l'ultima riga del giro: i giri sono di seguito. Una regola sola, `card_giri` (src/nucleo/posti.cpp).
- 2026-11-30 - K-028 - **A bordo** (P2, P3): il massimo sui tratti del giro, accompagnatore compreso. Secondo la scheda: i suoi numeri.
  Secondo i punti: gli utenti contati dal K-027 quel giorno (il confronto registra ora, per ogni utente contato, da quale riga a quale riga e'
  a bordo: `ComparedRide`, dal passaggio alla riga della sua scuola o al contrario; senza la riga della scuola fino alla fine o dall'inizio),
  le persone diverse su ogni tratto (una doppia sullo stesso giro e' un posto, su giri diversi conta in ognuno), piu' l'accompagnatore come lo
  scrive la sua colonna (D7) e chi viene da altre schede. Separati nel tratto piu' carico: attivi, sbloccati, doppie (D10: tutte e due le
  fermate di una doppia tratta sono "doppie", il programma non sa quale e' la casa vera), accompagnatore, da altre schede. Senza l'elenco del
  committente quel giorno: solo la scheda. I "nuovi iscritti" non sono un dato nuovo (D11): senza diritto sono sospesi e salgono solo se
  sbloccati.
- 2026-11-30 - K-028 - **Chi viene da altre schede** (P4 con la correzione dell'arbitro). (1) Un'altra scheda con lo stesso mezzo riconosciuto
  (il codice nella copia), che gira lo stesso giorno, con un tratto che si sovrappone nel tempo (durata in comune; un tratto di 0 minuti se cade
  dentro): sul tratto si aggiunge il massimo a bordo di quella scheda nei tratti sovrapposti (il piu' prudente tra la sua scheda e i suoi
  punti, con le sue coincidenze). (2) **La coincidenza A -> B** (K-023): alla riga del trasbordo chi scende da A (St. Scar. di A li', al netto
  dell'accompagnatore: chi li' finisce davvero) si confronta con i St. Car. di B in quella riga; se B ne ha gia' abbastanza niente da aggiungere
  (mai contato due volte); se no la differenza e' a bordo di B dal trasbordo alla fine (tutti i giri dopo: il conto prudente), tra le altre
  schede, con l'avviso K-CTR-200 v0; anche con mezzi diversi. B: un'altra scheda che gira quel giorno, nello stesso verso, con una riga nel
  punto di trasbordo all'ora di A o dopo; prima quelle che dopo passano dalla scuola della coincidenza, poi la piu' vicina nel tempo; alla
  pari, tutte (non si sa su quale: il conto prudente); nessuna: K-CTR-200 v2 ("va visto a mano"). **Il ritorno** e' una mia aggiunta, lo
  stesso caso del pomeriggio (A comincia al punto di trasbordo; B passa da li' prima, venendo dalla scuola): se B non conta tra le discese li'
  chi prosegue con A, la differenza e' a bordo di B dall'inizio al trasbordo (K-CTR-200 v1). Limite che resta: se B ha li' salite sue (altri
  bambini), le conta come se fossero chi arriva da A (la regola confronta i numeri delle schede, non le persone). (3) "A bordo forse
  incompleto" (D6): un'altra scheda della stessa azienda (contratto), lo stesso giorno, con orari sovrapposti al giro e il mezzo non
  riconosciuto (K-CTR-193). Le corse fatte a mano (non da una scheda) con lo stesso mezzo nei turni non si guardano (il mezzo della scheda non
  e' quello del turno).
- 2026-11-30 - K-028 - **I posti** (P5, D2): dal mezzo della scheda riconosciuto nella copia e ancora nel pacchetto, la regola di K-CTR-171
  (D8 del K-026); mezzo non scritto, non riconosciuto o non piu' nel pacchetto: "non calcolabili" (K-CTR-192, una per versione), anche con un
  limite scritto (non si puo' controllare contro i posti, ne' dire "grave"); a bordo si vede lo stesso. Il conto usa `fits()`: un campo nuovo
  `Load::standing_ok` (falso di base: le chiamate di prima non cambiano) e in `Fit` i posti in piedi usati e liberi. Le carrozzine non sono
  contate (fuori dal mandato): sulle schede attrezzate l'avviso particolare K-CTR-199 (D8).
- 2026-11-30 - K-028 - **Posti in piedi** (P6, D13): contano solo se il regolamento del contratto della scheda (e di ogni altra scheda a bordo
  nel giro) ha `passeggeri_in_piedi` e valgono tutte: il mezzo ha posti in piedi; nessuno a bordo nel giro ha un grado escluso (le scuole
  dell'intestazione delle schede a bordo; una scuola senza grado non esclude); il tratto in piedi (dal primo all'ultimo tratto del giro con
  piu' persone dei posti a sedere) non supera la durata e i km, con i km della scheda tra i capi del tratto come `part_km` del K-022 (km non
  noti: non ammessi, mai "regolare"); dalla versione 4 di `regolamenti.json` (`passeggeri_in_piedi.usi_dei_mezzi`, l'"esercente di linea") il
  mezzo ha uno di quegli usi, sulla carta di circolazione o con un'autorizzazione all'uso valida quel giorno. Nessuna dipendenza dal tipo del
  servizio: niente K-017. Il demo resta alla versione 3 di `regolamenti.json`; se R-TN abbia la condizione dell'uso va visto sul testo.
- 2026-11-30 - K-028 - **Il limite dell'azienda** (P7, D1): `giri.json`, facoltativo; per un mezzo (il valore di partenza), per un servizio del
  committente (committente e numero prima della barra del Nr: tutte le sue schede, anche quella del periodo dopo con un altro ID: con l'ID
  il limite sparirebbe in silenzio al cambio di periodo) o per un giro (ID della scheda, numero del giro, la versione su cui e' scritto e
  quanti giri aveva: in un'altra versione vale solo con lo stesso numero di giri, altrimenti K-CTR-198 e mai riagganciato). Vince il piu'
  preciso giorno per giorno (giro, servizio, mezzo); a pari livello il piu' basso. L'accompagnatore e le altre schede sono dentro il limite.
  Mai sopra i posti del mezzo, a sedere e in piedi (errore K-CTR-197, varianti 0 e 5); dove in un giro i posti in piedi non sono ammessi la
  capienza e' il piu' basso tra il limite e i posti a sedere.
- 2026-11-30 - K-028 - **Liberi e numero prudente** (P8, D3): liberi = capienza - a bordo, sotto 0 come sono; si mostrano tutti e due (scheda
  e punti) e, per la Provincia, il piu' prudente (meno liberi) con il perche'; "di cui in piedi" separati.
- 2026-11-30 - K-028 - **Stati e avvisi** (D5): "grave" e' un avviso (K-CTR-195), non un errore: la scheda e' del committente e un errore
  fermerebbe `kzero giornata` e `kzero ore`. Lo stato usa "chi ha diritto" = il piu' prudente tra la scheda e i punti senza sbloccati e doppie
  (la scheda non dice chi e' sbloccato: i suoi numeri contano come attivi): grave oltre i posti del mezzo (due strade); da decidere oltre il
  limite (K-CTR-194, tre strade; i mezzi piu' grandi sono quelli dell'azienda, o in prestito a lei in quei giorni, mai gli ipotetici, con
  capienza - il loro limite di mezzo o i posti a sedere - per tutti quelli a bordo: disponibilita' nei turni, pedana, usi e vincoli non
  controllati, e il testo lo dice); con gli sbloccati e le doppie oltre il limite K-CTR-196, con i codici (il programma non sceglie chi).
  Con una scelta valida l'avviso resta, con il testo "deciso: ..." (variante); "per ora salgono tutti" su un giro grave resta scritta ma non
  vale (K-CTR-195 v2).
- 2026-11-30 - K-028 - **Le scelte** (P9, P10, D4, D12): mai automatiche; le scrive `kzero scelta-giro` (una strada per scheda, giro e
  periodo), con il riferimento, la data e il codice dell'utente di K-Zero che la scrive (D4, dato comune). Rifiutate (K-ERR-060): "per ora
  salgono tutti" oltre i posti del mezzo in uno dei giorni, o senza il mezzo riconosciuto (non si puo' verificare); un mezzo piu' grande (D12,
  facoltativo) che non e' dell'azienda o in prestito a lei in tutti quei giorni, ipotetico, quello della scheda o senza abbastanza posti;
  periodi sovrapposti per lo stesso giro. I limiti con `kzero limite-posti` (K-ERR-059). Tutti e due con i valori sull'ingresso standard,
  `--riferimento` e `--data` obbligatori per una voce nuova, `--fino-al` per chiudere e `--togli --dal` per togliere, l'anteprima senza
  `--scrivi`, solo su un pacchetto chiuso con i permessi dei punti; l'uscita dice gli stati dei giri toccati prima e dopo.
- 2026-11-30 - K-028 - **Il resoconto** (P11, D9): `kzero posti-liberi [--scheda] [--dal --al]`, uscita `posti_liberi` 1; i giorni della settimana
  con lo stesso risultato e le stesse settimane in una riga sola; gli avvisi dei posti di quelle schede e K-CTR-171 (D7: l'accompagnatore che il
  regolamento chiede e la scheda non scrive non si conta, perche' la condizione puo' dipendere dal tipo del servizio, e i posti cambierebbero
  con i permessi di chi guarda; l'avviso lo ricorda). Niente nomi senza `--includi-dati-personali`.
- 2026-11-30 - K-028 - **Una forma nuova nei messaggi del catalogo**: `{numero:=zero|uno|due...}` sceglie il testo dal numero (0 il primo, un
  numero piu' grande l'ultimo, "#" al posto del numero). Il nucleo da' il livello del limite, la strada scelta, quanti mezzi ci sono: le parole
  restano nel catalogo.
- 2026-11-30 - K-028 - **Uscite e codici**: dati `giri` 1 (nuovo) e `regolamenti` 4 (le 1-3 ancora lette); uscite `posti_liberi` 1 e
  `decisione_giro` 1. Controlli K-CTR-191 ... 200 (197 errore, 199 particolare, gli altri avvisi comuni), errori K-ERR-059 e 060. In `kzero
  controlla` il periodo del pacchetto: con le schede di oggi senza mezzo riconosciuto compaiono gli avvisi K-CTR-192 (es. nei pacchetti di
  prova del K-024), e tra i controlli "non verificati" senza i dati particolari anche K-CTR-199.
- 2026-12-01 - K-029 - **Le schede della ditta** (P1, P2, P3; risposte dell'arbitro): un file nuovo e facoltativo, `schede_ditta.json`
  (versione 1); il registro del committente (`schede_servizi.json`) resta "quello che il committente ha mandato" e nessun comando della ditta
  lo scrive. In memoria sono schede come quelle del committente, con l'origine "ditta", nello stesso elenco: punti (K-027), posti (K-028) e
  `kzero controlla` le trattano con le stesse regole. Codice `SD-000001`, dato dal programma in ordine, mai riusato (`ultimo_numero`), che fa
  da ID nei punti e nei giri (`elenco_utenti.json` e `giri.json` non cambiano forma); una scheda del committente con l'ID uguale a un codice
  della ditta si ferma nella lettura (K-CTR-160 v51) ed e' un errore in `kzero controlla` (K-CTR-202). La copia ha la forma della copia del
  registro senza Nr ne' parole del profilo; codici del pacchetto; i totali li calcola il programma; il contenuto passa dalle stesse regole
  della lettura del committente (una funzione sola, `card_content_fault`): una scheda che non torna non si scrive (K-ERR-061). La copia
  (`--copia`, da una scheda del committente o della ditta) e' indipendente e scrive da dove viene: un fatto, mai un legame.
- 2026-12-01 - K-029 - **Il mezzo** (correzione 1 dell'arbitro): `mezzo: nessuno` e' ammesso, anche su una scheda accettata; senza mezzo i
  posti sono "non calcolabili" con l'avviso del K-028 (K-CTR-192), mai un numero inventato. Un mezzo scritto e' un mezzo dell'azienda del
  contratto o in prestito a lei nei giorni di servizio, mai ipotetico (regola del K-026).
- 2026-12-01 - K-029 - **Gli stati** (P6, D2 A): bozza, mandata, accettata, respinta, ritirata, sempre scritti da una persona (`kzero
  stato-scheda-ditta`) con data, riferimento e utente; passaggi ammessi: bozza -> mandata, accettata, ritirata; mandata -> accettata,
  respinta, ritirata; gli altri sono rifiutati (K-ERR-062) e, scritti a mano nel file, un errore (K-CTR-202 v1). Nessuno stato cambia da
  solo, nemmeno se il committente manda una scheda uguale. Una versione mandata non si cambia: `cambia-scheda-ditta` la rifiuta (niente
  scritto) e dice i due passi (ritirata, poi una versione nuova). `--togli` toglie solo l'ultimo stato scritto. "A chi" dello stato mandata
  e' un dato personale (D8 A).
- 2026-12-01 - K-029 - **Le versioni** (P7, correzione 2 dell'arbitro, D3 A): respinta e ritirata sono finali per la VERSIONE, non per la
  scheda. Dopo, `cambia-scheda-ditta` apre una versione nuova della STESSA scheda (stesso codice), anche se non e' mai stata accettata:
  copia dell'ultima versione (anche respinta o ritirata) o di `--versione N`, e l'uscita dice di quale. Una copia nuova (un codice nuovo)
  solo per una scheda diversa. Sempre una versione aperta alla volta (bozza o mandata). Accettata dal giorno Y: la versione accettata di prima
  finisce il giorno prima, i giorni prima di Y non cambiano mai; una versione (o quella di prima accorciata) senza giorni non si accetta.
  Finire una scheda: solo con una versione nuova o con il togli (D12 A).
- 2026-12-01 - K-029 - **"Vale dal" prima della decisione** (D1 A): ammesso, mai di base: `--dal` e' obbligatorio e l'anteprima dice quante
  giornate prima della data della decisione cambiano.
- 2026-12-01 - K-029 - **I conti delle schede** (P8): una regola sola nel nucleo, `CardCounting` (src/nucleo/schede_ditta.hpp). Una versione
  del committente conta nei giorni in cui vale nel registro, meno quelli in cui una scheda della ditta accettata e legata ne prende il posto;
  una versione della ditta solo da accettata, dal suo "vale dal" alla sua fine, meno i giorni di una scelta "vale il committente". La usano i
  punti (`PointsCalendar`), i posti, i controlli, gli elementi e il riepilogo.
- 2026-12-01 - K-029 - **Gli elementi** (P9): servizio, gruppo, corsa e calendario solo per le versioni della ditta accettate; la scheda del
  committente sostituita tiene i suoi elementi e nel calendario prende una sospensione con un motivo fisso ("Sostituita dalla scheda della
  ditta SD-..." o "Fuori dai conti: vale la scheda del committente ..."): solo queste sospensioni si riscrivono a ogni cambio dei conti
  (anche dopo `leggi-schede` e `togli-scheda`), il resto degli elementi mai (regola del K-021). K-CTR-170 le confronta. I turni non cambiano
  da soli. K-CTR-015 ("calendario senza giorni") guarda il calendario della scheda senza le sospensioni dei conti: una versione del
  committente tutta sostituita non e' un calendario sbagliato (scoperto con la prova sul programma "da decidere").
- 2026-12-01 - K-029 - **Il legame** (P10, D11 A): "questa scheda della ditta prende il posto di quella del committente", sempre scritto a
  mano (`kzero lega-scheda-ditta`), mai dallo stesso Nr, dagli orari o dal mezzo; solo con una scheda dello stesso committente, della stessa
  azienda e dello stesso verso (K-ERR-063). Su una bozza o mandata senza `--dal` (vale da quando sara' accettata: accettare e' la scelta);
  su una accettata con `--dal`. Ogni scelta ricorda l'ultima versione conosciuta della scheda del committente.
- 2026-12-01 - K-029 - **Da decidere** (P11, D13): una versione nuova della scheda del committente letta dopo, che vale in giorni in cui la
  scheda della ditta conta: mai contate tutte e due, mai una scelta automatica; resta nei conti quella in vigore (la ditta) e l'avviso
  K-CTR-201 v0 lo dice (anche nell'uscita di `leggi-schede`). La scelta con `kzero quale-vale` (`vale: ditta` o `vale: committente`, dal
  giorno Z; i giorni prima di Z non cambiano). "Vale il committente" toglie dai conti tutta la scheda della ditta; se la scheda del
  committente resta fuori per un'altra scheda della ditta: K-CTR-201 v1.
- 2026-12-01 - K-029 - **Suggerimento del legame** (P12, D7 B): l'arbitro ha corretto il mandato (P12: lo stesso mezzo negli stessi orari
  da' un avviso del K-028 solo oltre il limite o i posti). Solo la variante 0 di K-CTR-203: una scheda della ditta accettata, copiata da una
  scheda del committente, senza legame, che conta negli stessi giorni del suo originale. Mai un legame.
- 2026-12-01 - K-029 - **Punti** (P13, D4 A): punti solo su una scheda della ditta in conti quel giorno (non in bozza). Un punto su una
  scheda sostituita in quei giorni: K-CTR-184 v4 (v5 se la scheda della ditta e' fuori per una scelta); mai spostato da solo. Nel riepilogo
  di una versione NON accettata e legata, con `--includi-dati-personali`, sotto ogni fermata gli utenti con il punto in quel luogo sulle
  schede del committente legate, nei giorni del riepilogo, scritti "ora su <scheda>: non spostato": solo calcolato, niente scritto.
- 2026-12-01 - K-029 - **Limite per servizio attraverso il legame** (P14, D5 A): vale per la scheda della ditta se tutte le schede del
  committente di cui prende il posto sono di quel servizio; l'uscita dice sempre da dove viene ("dal servizio ... di ..., attraverso il
  legame"), anche nelle anteprime.
- 2026-12-01 - K-029 - **Il riepilogo** (P15, D6 A, D10 A): `kzero riepilogo-scheda`, per una scheda della ditta o del committente, legge
  soltanto; solo i dati, nessun testo di mail. Per una versione non accettata i giri e i posti "come se fosse accettata" dal primo giorno del
  periodo, con le schede legate fuori, scritti cosi'; mai nel resoconto `posti-liberi` ne' in `kzero controlla`. Almeno una scuola (o
  centro) su ogni scheda. Schede da un file Excel della ditta: non in questo mandato (D9 A).
- 2026-12-01 - K-029 - **Codici e schemi** (P17, P18): K-CTR-201 ... 204, K-CTR-160 v51, K-CTR-184 v4 e v5; K-ERR-061 ... 063. Dati
  `schede_ditta` 1; uscite `scheda_ditta` 1, `elenco_schede_ditta` 1 (non "schede_ditta" come in P18: e' gia' il nome dello schema dei dati),
  `riepilogo_scheda` 1, `posti_liberi` 2 e `confronto_schede` 2 (con `origine` e `nr` null per la ditta; le versioni 1 non piu' prodotte).
- 2026-12-02 - K-030 - **Gli avvisi "da decidere" con il loro periodo** (arbitro, guasto trovato dalla prova Z2): in `CardCounting::conflicts` un
  giorno si unisce all'avviso K-CTR-201 con la stessa chiave (variante, scheda della ditta, scheda del committente, versione, altra scheda) il
  cui periodo finisce il giorno prima, anche se non e' l'ultimo scritto; prima si univa solo all'ultimo, e con le varianti 0 e 1 negli stessi
  giorni (due schede della ditta legate alla stessa scheda del committente, "vale il committente" per una sola) `kzero controlla` dava un
  avviso per giorno. L'ordine degli avvisi resta quello in cui ognuno compare la prima volta (lo stesso di prima con una variante sola). I
  conti non cambiano.
- 2026-12-03 - K-031 - **Le schede persona** (P1, P2, D1 A, D2 A, risposte dell'arbitro sul file vero): la domanda di trasporto di una persona
  (di solito con disabilita'), **una scheda per verso** (una riga del file per scheda e verso; andata e ritorno hanno Numeri diversi), con le sue
  versioni; la persona e' un'entita' sua (`PT-000001`), senza legame con l'elenco utenti in questo mandato; la scheda `SP-000001`. Due file nuovi
  e facoltativi: `profili_schede_persona.json` e `schede_persona.json` (schemi 1), solo nel livello "completo" (K-CTR-019 v11). Nessun
  elemento del piano (servizi, corse, calendari): e' la domanda; il legame con i giri e' del K-032. Il demo non cambia.
- 2026-12-03 - K-031 - **Il file vero** (arbitro): foglio "Sheet1", titoli su due righe (sopra il titolo o il giorno, sotto niente,
  "Arrivo" o "Partenza"), le colonne semplici unite in verticale e i giorni in orizzontale. **Le caselle unite** si leggono con una funzione
  nuova, `excel::leggi_foglio_con_unioni` (il valore della prima casella vale per tutta la zona, come lo vede chi guarda il foglio); la
  lettura dell'elenco e delle schede dei giri resta `leggi_foglio`, che non le guarda (le loro uscite non cambiano; una prova lo controlla).
  Le colonne senza titolo non si leggono; le Note mai (P3). Vero/falso dalle caselle di Excel o dalle parole del profilo; **una cella
  vuota, anche il testo vuoto "", e' "non scritto"**, mai "no" (P4). Le ore come data e ora: con la data finta del profilo un'altra data
  ferma la riga (D12).
- 2026-12-03 - K-031 - **Il verso e l'ora di riferimento**: il verso viene dai lati (la casa, cella vuota o parola del profilo, in partenza =
  andata, in arrivo = ritorno; da una parte sola, altrimenti la riga si ferma); l'ora di riferimento e' l'arrivo all'andata, la partenza al
  ritorno. Le scelte sull'orario e su chi fa sono quindi **per giorno della settimana** (il verso e' della scheda), non per giorno e verso come
  in P17.
- 2026-12-03 - K-031 - **Riservatezza** (D3 A, P25): ogni persona e ogni scheda sono **legate** (la scheda stessa dice la disabilita'): il
  nome, i testi e gli indirizzi dei lati si vedono solo con i dati personali e particolari insieme (parametri e permessi) e stanno nella
  sezione dei legati della cassaforte; attrezzato, accompagnatore, di chi, il tipo e le eccezioni alla consegna sono particolari. **Scrivere**
  le schede persona vuole tutti e due i permessi (come l'elenco). Nei messaggi dei controlli **mai un nome**, solo i codici PT e SP: K-CTR-210 e
  K-CTR-215 rivelano un dato personale (i codici), non i nomi nemmeno con i parametri (P23 li mostrava con i parametri: scelta piu' prudente,
  i nomi si leggono nell'elenco `kzero schede-persona`). K-CTR-210 richiede i dati personali e particolari (senza, non verificato).
- 2026-12-03 - K-031 - **Riconoscere la scheda e la persona** (D4 A, P12, P13, P15, D10 A): la scheda dal committente, dal Numero e
  dall'anno; uguale all'ultima versione = niente (prima di ogni scelta di data, come il K-025); diversa = versione nuova dalla data scelta,
  i giorni prima non cambiano; il Dal prima della presa in carico senza scelta ferma la riga. Mai togliere per lettura. Una scheda nuova fa
  nascere una persona nuova; **mai unite per nome**: lo stesso nome o un nome simile sono un avviso (K-CTR-210), la persona si conferma con
  `--stessa-persona` nella lettura (anche **tra due righe dello stesso file**, `"1002=1001"`) o dopo con `kzero stessa-persona` (`--no`: persone
  diverse, l'avviso non torna). Unire: le schede passano, il codice non torna mai. Il nome diverso su una scheda gia' nota: avviso K-CTR-215,
  si corregge con `kzero cambia-persona`, **solo il nome** (P16 diceva "nome e casa": con D1 A la casa sta nei lati di ogni scheda e si cambia
  con `kzero cambia-scheda-persona`).
- 2026-12-03 - K-031 - **Chi fa i viaggi** (P18, D5 A, D7): la regola del profilo, scritta nella versione: una ditta sola ed e' la nostra =
  nostra; una sola e non e' la nostra = un'altra ditta (K-CTR-212); piu' ditte = da decidere, anche se una e' la nostra; nessuna = `senza_ditte`
  del profilo (obbligatorio: la regola non e' nel programma). A mano `kzero chi-fa-viaggio`, che vince sulla regola; se il committente cambia
  le ditte dopo la scelta, la scelta resta con l'avviso K-CTR-209 v1. Lo stesso per l'orario (`kzero orario-persona`, P17, K-CTR-209 v0).
- 2026-12-03 - K-031 - **Sospensioni e consegna** (P19, D8 A, D11 A): sospensione per scheda, persona o luogo (una voce sola, vale anche per
  le schede lette dopo), motivo a scelta fissa. La consegna di base e' sempre a un responsabile; un'eccezione solo a mano, con documento, chi
  l'ha autorizzata e la fine (`al` obbligatorio), dato particolare.
- 2026-12-03 - K-031 - **Modifica a mano e file** (D9 A): il file uguale a quello di prima della modifica a mano la lascia (K-CTR-216 v0); un
  file diverso da tutti e due vince (v1), la modifica resta nella storia.
- 2026-12-03 - K-031 - **Codici e schemi** (P22-P24): K-CTR-205 ... 218 (218: il profilo che non torna, non previsto in P23), K-CTR-019 v11;
  K-ERR-064 ... 069. Dati `profili_schede_persona` 1 e `schede_persona` 1; uscite `lettura_schede_persona` 1, `scheda_persona` 1,
  `elenco_schede_persona` 1. Un pacchetto "solo numeri" non prende schede persona: K-ERR-065.
- 2026-12-06 - K-032 - **La finestra di un viaggio** (P1-P5, D2-D4, D6): conta l'arrivo all'andata e la partenza al ritorno. Tre livelli:
  il **bordo duro** (per un centro l'orario del giorno, dall'apertura alla chiusura, per i due versi: nessuna deroga lo supera), la **regola**
  (nel regolamento del contratto, parametro `finestra_centri` per tipo di centro: i minuti dopo l'apertura e prima della chiusura, oppure
  l'orario fisso; `arrivo_entro` e l'attesa concordata del centro la stringono, gli orari autorizzati la allargano dentro il bordo duro) e il
  **bordo della ditta** (`aziende.json`, per azienda e centro: puo' solo stringere la regola; vale per gli orari della ditta, non per quelli
  del committente). Le scuole: la regola sono le attese di oggi (concordata, se no del regolamento), con deroghe e orari autorizzati, senza
  bordo duro (un mandato dopo) e senza bordo della ditta (K-CTR-223 v2). Senza regola vale solo il bordo duro (K-CTR-224). I numeri sono dati:
  nel programma solo i tipi di regola.
- 2026-12-06 - K-032 - **Terapie, orario fisso** (D1 precisata): l'orario della scheda e' l'appuntamento all'andata e la fine della seduta al
  ritorno. Andata: arrivo non dopo l'appuntamento; ritorno: partenza non prima della fine; nessun margine. L'anticipo della ditta (N minuti)
  all'andata si controlla (arrivo almeno N minuti prima), al ritorno si scrive soltanto ("mezzo sul posto almeno N minuti prima", con un
  mandato dopo); "mezzo sul posto non dopo la fine della seduta" e' nella regola per il calcolo, non controllato. Senza l'orario del centro il bordo
  duro e' "non controllabile" (K-CTR-225 v3), ma la regola dell'appuntamento vale.
- 2026-12-06 - K-032 - **Deroghe** (P6, D5, D9, P9): per scheda, giorni della settimana, dal-al, con la sua finestra (dalle-alle) dentro il
  bordo duro, il motivo e chi l'ha autorizzata; tutte **particolari** (chi autorizza tra i legati). `kzero deroga-persona` rifiuta una deroga
  che non serve o che esce dall'orario del centro (K-ERR-070). "Coperto da deroga" e' particolare, "fuori dalla regola" e' comune; senza i
  dati particolari le deroghe sono "riservato" e K-CTR-220 e 222 non sono verificati. Nell'elenco di una scheda si vedono solo le deroghe
  delle schede mostrate.
- 2026-12-06 - K-032 - **`kzero orario-persona` e' rigido** (P7, D10, D11, D14): dal `--dal` alla fine della versione in vigore, nei giorni
  con un viaggio (calendario e sospensioni contano), un orario fuori dal bordo duro o fuori dalla regola senza una deroga **valida quel
  giorno** si rifiuta (K-ERR-071); una deroga finita prima non basta, anche nei giorni dopo la sua fine. Per questo la "deroga scaduta"
  (K-CTR-220 v1) nasce solo dopo: togliendo una scelta successiva (`--togli`, che non controlla nulla) o con una versione nuova della
  scheda che allunga il periodo; togliere la deroga (`kzero deroga-persona --togli`, che non controlla nulla) lascia l'orario fuori regola
  senza deroga (K-CTR-220 v0). `kzero controlla` li trova. Finestra non controllabile: si accetta e l'uscita lo dice. La lettura del file
  del committente non rifiuta mai: avvisi K-CTR-219 v1 e 221.
- 2026-12-06 - K-032 - **La regola per il calcolo** (P10, D12): il calcolo usa un orario solo dentro la regola o dentro una deroga valida
  quel giorno; fuori dal bordo duro mai; un orario provvisorio del committente fuori dalla regola senza deroga e' un **"orario da
  confermare"** e non si usa finche' la ditta non sceglie o non c'e' una deroga; senza regola basta il bordo duro; finestra non
  controllabile = "non verificato" (formato-dati.md, "Finestre dei centri").
- 2026-12-06 - K-032 - **Calendario** (P8, D8, D13): sulla scuola o sul centro (`scuole.json` versione 2, campo `calendario`), uguale per
  tutte le persone; un giorno chiuso non ha viaggio. Senza calendario, o nei giorni che non copre, i viaggi si contano come senza (K-CTR-226).
  Le sospensioni per luogo valgono anche con il calendario; una che non toglie niente in piu' e' K-CTR-227, mai tolta da sola. `kzero
  controlla` guarda i nostri viaggi e quelli da decidere, non quelli di un'altra ditta.
- 2026-12-06 - K-032 - **Codici e schemi**: K-CTR-219 ... 229, K-CTR-021 varianti 2 e 3, K-CTR-214 variante 10; K-ERR-070 e 071. Dati
  `regolamenti` 5, `scuole` 2, `aziende` 5, `schede_persona` 2; uscite `scheda_persona` 2, `elenco_schede_persona` 2 (le versioni di prima
  si leggono ancora). R-TN (demo) alla versione 5 con la regola dei centri (Carta della mobilita' 2013, punto 5); k007 resta alla 1, k010,
  k011 e k012 non cambiano. K-CTR-223 variante 1 e' "forma diversa dalla regola" (la variante 1 proposta prima, un bordo su un centro con
  l'orario fisso, non si fa: li' si scrive l'anticipo).
- 2026-12-07 - K-033 - **La casa della persona** (P1-P5, D1, D2): la casa e' un luogo privato porta a porta di luoghi.json, con
  l'indirizzo a campi (versione 3: via, civico, frazione, cap; il vecchio `indirizzo` in un testo si legge ancora, mai insieme a via o
  civico, e il programma non lo divide mai). La storia delle case (`schede_persona.json` versione 3, `case[]`) segue la regola dei punti del
  K-027: una voce dal giorno D sostituisce quelle da D in poi e non cambia mai i giorni prima; un trasloco e' una casa nuova da un giorno;
  "nessuna" = casa non nota. La correzione dell'indirizzo vale per tutti i giorni e tiene solo i nomi dei campi cambiati, mai il valore di
  prima (D1 = A, minimo dei dati). Il codice di una casa o di un punto nuovo lo sceglie chi scrive, con il controllo che non contenga una
  parola del nome o dell'indirizzo (D2 = A); un codice nuovo crea solo un luogo privato porta a porta (P14).
- 2026-12-07 - K-033 - **Il file del committente resta una fonte** (P6-P8, D7): la lettura non scrive mai la casa; un indirizzo del file
  diverso da quello della casa e' l'avviso K-CTR-232 (alla lettura, per le versioni scritte, e in `kzero controlla`). Uguale: la stessa via,
  senza civico o con il civico della casa (con uno qualunque se la casa non lo ha: l'indirizzo e' solo piu' preciso), e la citta' uguale al
  comune o alla frazione, dopo la normalizzazione dei nomi. Il falso allarme si silenzia con `kzero indirizzo-visto` per una versione e le
  sue case (D7 = B): con una versione nuova o un'altra casa l'avviso torna.
- 2026-12-07 - K-033 - **Il punto fuori casa** (P9-P12, D3, D4): per persona e verso (D3 = A), nei suoi giorni della settimana e nel suo
  periodo (`--al` obbligatorio); niente "chi riceve" (D4 = A: e' scritto nel documento, se serve). Per **scendere** fuori casa il documento
  della famiglia serve sempre (regola di base); per **salire** lo dice il regolamento del contratto (`salita_fuori_casa`, regolamenti.json
  versione 6): `obbligatorio` = rifiuto senza (K-ERR-073; dopo un cambio del regolamento avviso K-CTR-234, scelta dell'arbitro),
  `consigliato` = avviso K-CTR-233, nessuna regola = come consigliato con K-CTR-235. Con piu' schede vince la regola piu' severa, mai quella
  di un altro contratto. R-TN (demo) alla versione 6: `consigliato` (punto 2.A.6). All'andata "consegna: nessuno" e' un errore (K-ERR-073).
- 2026-12-07 - K-033 - **La consegna e la casa** (punto 0, cambio 1 dell'arbitro): un'eccezione alla consegna vale solo dove la persona
  scende quel giorno (al ritorno il punto del giorno o la casa); un'eccezione "a casa" vale per la casa del suo primo giorno che ne ha una e,
  dal primo giorno con una casa diversa ("nessuna" e "da decidere" comprese), e' finita per il resto del suo periodo, anche se la casa torna
  (nel dubbio vale la protezione: K-CTR-236 variante 1); prima della prima casa vale come prima. Il programma non cambia nessun dato da solo
  e non blocca nessun comando per questo.
- 2026-12-07 - K-033 - **Accorciare** (aggiunta 4 dell'arbitro): un punto (`kzero punto-persona --punto PU --fino-al`) e un'eccezione alla
  consegna (`kzero consegna-persona --fino-al`) si accorciano soltanto, in un passo, con l'accorciamento scritto (`accorciamenti[]`: la fine
  di prima, la data, il riferimento, l'utente); mai allungare, mai prima del primo giorno (per togliere tutto `--togli`); accorciare un punto
  accorcia anche l'eccezione legata. Togliere e riscrivere resta per gli errori di scrittura.
- 2026-12-07 - K-033 - **Persone unite** (D5 = A): ogni persona tiene la sua storia di case e i suoi punti; case diverse nello stesso giorno, o
  due punti nello stesso giorno e verso, sono "da decidere" (K-CTR-237), mai una scelta del programma. Una voce sulla persona che resta vale
  anche per le persone unite (`anche_per`) finche' sono unite.
- 2026-12-07 - K-033 - **Chi vede cosa** (P15): gli indirizzi delle case e dei punti privati delle persone delle schede persona sono sempre
  legati (anche senza luoghi sensibili: `LegameSensibile`); i codici (casa, luogo del punto, giorni, periodo) comuni; il documento, chi l'ha
  autorizzato e le eccezioni particolari (chi ha autorizzato tra i legati).
- 2026-12-07 - K-033 - **Codici e schemi**: K-CTR-230 ... 237, K-CTR-214 varianti 11-14; K-ERR-072 (casa e indirizzo) e 073 (punto); K-ERR-069
  anche per `--fino-al`. Dati `luoghi` 3, `regolamenti` 6, `schede_persona` 3; uscite `scheda_persona` 3, `elenco_schede_persona` 3 (le
  versioni di prima si leggono ancora). Limite noto rinviato (P13): l'adulto alla discesa.
- 2026-12-08 - K-034 - **Il luogo privato del punto tolto** (punto 0, difetto E1 trovato dall'arbitro): `kzero punto-persona --punto PU
  --togli` toglie anche il luogo privato porta a porta del punto se nel pacchetto nessun dato usa piu' il suo codice (cercato in tutti i file,
  ogni valore uguale al codice, voci sostituite o accorciate comprese: cosi' contano da soli anche i dati dei mandati dopo); se qualcuno lo
  usa il luogo resta solo se resta legato grazie a un altro dato (`LegameSensibile` sul pacchetto dopo il togli); se resterebbe senza legame
  il comando rifiuta (K-ERR-073) e dice chi lo usa (al massimo cinque, poi quanti altri): niente cambia. Un luogo pubblico non si tocca mai.
  Uscita `scheda_persona` 4 (`luogo.tolto`). Perche': il luogo senza legame mostrerebbe l'indirizzo a chi ha i soli dati personali.
- 2026-12-09 - K-034 - **Il legame persona -> scheda servizio** (punti 1 e 2 del mandato): per ogni scheda persona una storia di voci
  (`schede_persona.json` versione 4, `legami`), come i punti degli utenti dell'elenco del K-027: una voce dal giorno D vale fino alla voce dopo
  o al suo `al`, sostituisce le voci da D in poi (restano scritte) e non cambia mai i giorni prima; ogni regola dice la scheda servizio (l'ID
  del committente, mai il Nr, o la scheda della ditta), la versione su cui una persona l'ha confermata, il passaggio dove la persona sale e
  quello dove scende (luogo e volta) e i giorni della settimana. **K-Zero propone, una persona conferma** (`kzero proponi-legami`, `kzero
  conferma-legami`, a mano `kzero lega-persona`); il programma non lega, non sposta e non riaggancia mai da solo. Il legame e' un dato
  **comune** (solo codici): confronto e posti sono uguali per ogni utente. Perche': come per i punti, il passaggio e' l'unica cosa che lega
  una persona a una riga della scheda; un legame indovinato direbbe un conto sbagliato senza che nessuno lo veda.
- 2026-12-09 - K-034 - **Quando il legame vale, giorno per giorno** (P4 e cambi 1-4 dell'arbitro): la regola del giorno; la scheda nel
  registro, dello stesso committente e della stessa azienda (ogni giorno: K-CTR-238 variante 7); non sostituita ne' fuori dai conti
  (`CardCounting`), poi "gira" (calendario e interruzioni, lo stesso del K-027, nello stesso ordine); lo stesso numero di passaggi della
  versione confermata e la salita prima della discesa (K-CTR-239); la casa o il punto del giorno e il luogo della scheda persona ancora
  quelli (K-CTR-238 varianti 4 e 5), oppure un trasbordo autorizzato (da completare, K-CTR-241; a voce lo stesso avviso delle schede). Un
  avviso solo per giorno: K-CTR-240 solo senza nessuna regola, mai nei giorni con K-CTR-230, 237 o 213 (e li' nemmeno 238 varianti 4 e 5);
  nei giorni in cui chi fa il viaggio e' da decidere il legame valido conta (lato prudente) e tacciono 240 e le varianti di giorno di 238.
- 2026-12-09 - K-034 - **Togliere e accorciare** (D3 = A, cambio 6): `--togli` segna la voce "tolta" (data, riferimento, utente), che resta
  scritta e non si ripristina; `--fino-al` accorcia soltanto, con l'accorciamento scritto come nel K-033. Una scheda persona tolta del tutto
  porta via i suoi legami (cambio 11): mai legami di una scheda persona che non c'e'.
- 2026-12-09 - K-034 - **Confronto e posti** (D5): una persona legata con un legame valido ha diritto al servizio e conta come chi ha il punto,
  una volta per persona (dopo le unioni), sui tratti di tutti i suoi legami validi, in un elenco suo (`persone_legate`), mai tra gli utenti
  dell'elenco, gli sbloccati o le doppie; due legami validi diversi della stessa persona nello stesso giorno e verso: K-CTR-244, da decidere.
  Con l'elenco e nessun suo utente sulla scheda il conto e' completo (`nessun_utente_elenco`); senza l'elenco quel giorno il conto e'
  "almeno N" e nel JSON i liberi secondo i punti sono null con `elenco_mancante` (un numero vuol dire sempre un conto completo); il confronto
  senza elenco non si fa, come prima. Il numero piu' prudente resta il massimo. Uscite `posti_liberi` 3 e `confronto_schede` 3.
- 2026-12-09 - K-034 - **Luoghi privati usati da un legame** (cambio 10): sono legati per sempre (anche nelle voci tolte e sostituite), come le
  case e i punti delle persone, con la regola in `LegameSensibile` (l'unico cambio di quella regola); `kzero punto-persona --togli` di un
  punto usato da un legame e' accettato e il luogo resta, legato. Rischio che resta, decisione tenuta (D4): con il legame a un luogo pubblico
  chi ha i soli dati comuni sa che su quella scheda viaggia la persona di una scheda persona (docs/sicurezza.md).
- 2026-12-09 - K-034 - **Codici e schemi**: K-CTR-238 ... 244, K-CTR-214 variante 15 (cause a-l in docs/controlli.md); K-ERR-074. Dati
  `schede_persona` 4; uscite `proposte_legami` 1, `legami_persona` 1, `posti_liberi` 3, `confronto_schede` 3 (`scheda_persona` resta alla 4
  del punto 0). **Rinviato al K-035** (D1 dell'arbitro): orari del legame, "visto" e finestre sull'ora della scheda servizio (il punto 3 del
  mandato); per questo niente K-CTR-214 variante 16 e niente K-ERR-075.
- 2026-12-10 - K-035 - **La finestra del centro sull'ora della scheda legata** (punto 1 del mandato): una persona legata viaggia all'ora
  della scheda servizio (all'andata la riga dove scende, al ritorno quella dove sale, nel luogo che conta della scheda persona); quell'ora si
  controlla con le regole del K-032 (bordo duro, regola con accordi e orari autorizzati, deroghe, calendario) in una regola sola nel nucleo
  (`link_window_on`, `judge_card_time`), solo nei giorni in cui il legame vale e il viaggio e' della nostra ditta o da decidere, ogni legame
  valido con la sua ora (anche con due legami lo stesso giorno, K-CTR-244). Perche': il mezzo arriva all'ora della scheda, non all'orario
  della persona; se quell'ora e' fuori dall'orario del centro la persona arriva quando il centro e' chiuso.
- 2026-12-10 - K-035 - **Il controllo solo quando l'ora e' diversa** (P12): se l'ora della scheda e' uguale all'orario della persona (quello
  della ditta se confermato o cambiato, se no il provvisorio del committente) l'esito e' "uguale" e non c'e' nessun avviso in piu'. Perche':
  quell'ora la controlla gia' il K-032 sull'orario della persona; un secondo avviso sulla stessa ora sarebbe un doppione.
- 2026-12-10 - K-035 - **Nessun bordo della ditta sull'ora della scheda** (P12): sull'ora della scheda valgono il bordo duro e la regola del
  centro (con accordi, orari autorizzati e deroghe), mai il bordo della ditta. Perche': il bordo della ditta stringe gli orari che sceglie la
  ditta (K-032); l'ora della scheda la scrive il committente, come l'orario provvisorio, su cui il bordo della ditta non vale.
- 2026-12-10 - K-035 - **L'ordine degli esiti** (D4 dell'arbitro), il primo che vale: da completare (trasbordo); luogo diverso; uguale; ritorno
  con l'orario fisso; finestra non controllabile (i casi K-CTR-225); fuori dal bordo duro (K-CTR-219 variante 2, comune); dentro la regola;
  coperto da una deroga; fuori dalla regola, senza deroga (K-CTR-220 variante 2) o dopo la sua fine (variante 3), particolari. "Luogo diverso"
  viene prima di "uguale": un'ora uguale in un altro luogo non e' l'ora al centro. Ogni esito non controllabile dice il perche' e non da' mai
  un avviso falso ne' "dentro". Nessuna deroga ammette un'ora fuori dal bordo duro (il bordo duro si guarda prima della deroga, e la deroga
  stessa non vale fuori dal bordo duro). L'ora mancante non c'e' oggi (D1 = A): se un mandato rendera' l'ora della riga facoltativa sara'
  "non controllabile: ora mancante".
- 2026-12-10 - K-035 - **Chi vede la deroga** (D2 = A, P8, P9): "fuori dalla regola" e il bordo duro sono comuni; "coperto da deroga",
  "deroga scaduta", "senza deroga" e le date sono particolari. Senza i dati particolari la deroga e' "riservata" sempre nella stessa forma e i
  periodi di `kzero legami-persona` si formano sulla chiave che l'utente vede: mai spezzati all'inizio o alla fine di una deroga. La prova per
  differenza sul programma (obbligatoria) lo controlla per ogni utente della cassaforte; per chi ha il permesso ma non il parametro esclude,
  come il K-013 e il K-014, il numero dei problemi riservati e i totali (rischio in docs/sicurezza.md). Gli avvisi solo in `kzero controlla`
  (D3): `kzero confronta-schede` e `kzero posti-liberi` non cambiano.
- 2026-12-10 - K-035 - **Codici e schemi**: K-CTR-219 variante 2 (comune) e K-CTR-220 varianti 2 e 3 (particolari; titolo "Orario della
  ditta o della scheda legata fuori dalla regola, senza deroga"); uscita `legami_persona` 2 (la 1 tra quelle non piu' prodotte). Nessun
  nuovo K-ERR, nessun file di dati cambia forma. Rinviati al K-037: l'avviso "ora diversa" tra la scheda e la persona e il "visto".
- 2026-12-10 - K-036 - **Memoria della compilazione nel controllo GitHub** (D1, D5 e D7 dell'arbitro): ogni lavoro (anche quello dei nomi)
  usa ccache, conservata con actions/cache (solo azioni ufficiali; i passi comuni in .github/actions/memoria-compilazione). Una chiave per
  tipo di costruzione (normale, sanitizer, fuzzing, nomi), che cambia con il sistema della macchina, la versione del compilatore, le opzioni di
  cmake e il contenuto di CMakeLists.txt e cmake/; ccache controlla il compilatore per contenuto. Del sanitizer salva la memoria una sola
  parte. Gli scarichi delle librerie non si conservano (D1 = A) e libsodium si ricostruisce e si riprova a ogni giro. Perche': la
  costruzione passa da 6-12 minuti a 1-3; la memoria non puo' cambiare il risultato (ccache riusa un file solo con compilatore, comando e
  sorgenti identici), una proposta non scrive mai nella memoria di main, e un download conservato non ricontrollerebbe piu' l'impronta.
- 2026-12-10 - K-036 - **Sanitizer diviso in 6 parti** (D2, D3, D4 dell'arbitro): lavoro "sanitizer, parte k di 6", ogni parte costruisce lo
  stesso commit con le stesse opzioni (ASAN_OPTIONS e UBSAN_OPTIONS di prima) ed esegue il suo gruppo; i gruppi li fa
  tests/strumenti/parti_delle_prove.py (prove legate da una preparazione insieme, gruppi alle parti a giro nell'ordine dell'elenco). Il
  lavoro finale si chiama ancora "sanitizer" (il nome che la protezione di main richiede): gira sempre ed e' rosso se una parte non e' verde,
  se gli elenchi completi delle parti non sono uguali o se l'unione delle prove eseguite e passate non e' l'elenco completo. Perche': con i
  sanitizer le prove costano circa 309 minuti-processore; su una macchina da 4 processori erano 75-78 minuti, divise in 6 circa 13-16. La
  riduzione delle varianti del K-017 resta com'e'.
- 2026-12-10 - K-036 - **Le prove del "non verificato" in pezzi** (D6 dell'arbitro, con le sue condizioni): le tre
  Unione.NonVerificatiDichiarati* (375 pacchetti, con il sanitizer fino a 47 minuti l'una) sono 8 pezzi ciascuna; la divisione e' una
  funzione sola (`nel_pezzo`, pacchetto -> pezzo), usata dai pezzi e dalla prova Unione.NonVerificatiCorpoDiviso, che sul corpo intero
  controlla: ogni pacchetto in un solo pezzo, piu' di 300 usati in tutto (la verifica che prima stava in ognuna delle tre prove: non dipende
  dai permessi), almeno 30 usati per pezzo; ogni pezzo controlla da solo di averne usati almeno 30 (oggi 53-56). Nessun pezzo legge tutto il
  corpo. OrariSenzaDatiParticolariProvaPerDifferenza resta intera (somma i tre servizi).
- 2026-12-10 - K-036 - **Cosa si prova in locale e cosa su GitHub**: in locale mai una costruzione da zero senza motivo (ccache se c'e'),
  durante il lavoro le prove dell'area, sempre in parallelo; prima dell'ultimo invio tutte le prove normali e, con il sanitizer, le prove
  dell'area costruite con clang. Il sanitizer su tutte le prove lo fa GitHub ed e' obbligatorio prima di unire. Perche': in locale tutte le
  prove in parallelo durano 9-10 minuti, il sanitizer completo con 4 processori oltre un'ora; GitHub lo fa in parallelo su 6 macchine.
- 2026-12-10 - K-036 - **Annullare i giri vecchi solo sulle proposte**: nel Controllo un invio nuovo sulla stessa proposta annulla i lavori in
  corso dell'invio vecchio; su main ogni giro ha un gruppo suo e non si annulla mai; il controllo dei nomi non si annulla (riparte anche al
  cambio del titolo e deve dare l'esito su ogni testo). Il lavoro finale "sanitizer" di un giro annullato e' rosso, mai saltato.
- 2026-12-11 - K-037 - **L'ora diversa** (punto 1 del mandato, P1): nei giorni in cui il legame vale (nostra ditta o da decidere) l'ora della
  scheda servizio (la stessa del K-035: all'andata la riga dove la persona scende, al ritorno quella dove sale) si confronta con l'orario della
  ditta sulla scheda persona (confermato o cambiato), senza tolleranza. Una regola sola nel nucleo (`link_time_outcome`), che legge del
  K-035 soltanto l'ora della scheda, l'orario della persona, se e' della ditta e tre esiti (da completare, luogo diverso, ritorno con l'orario
  fisso); la usano `kzero controlla` e, dal punto 2, `kzero legami-persona` e il visto sull'ora. Perche': la ditta ha scelto un orario e il
  mezzo arriva a un'altra ora; chi organizza deve saperlo anche quando tutte e due le ore sono dentro la finestra del centro.
- 2026-12-11 - K-037 - **L'ordine degli esiti "ora"** (D3 = A), il primo che vale: da completare; luogo diverso; orario provvisorio; uguale;
  ritorno con l'orario fisso; diversa (K-CTR-245). Con l'orario provvisorio non si confronta niente, nemmeno se le ore sono uguali: l'orario
  della ditta non c'e', e l'ora provvisoria e quella della scheda le scrive lo stesso committente (il K-035 la controlla gia' con la finestra).
  "Luogo diverso" viene prima di tutto come nel K-035: un'ora in un altro luogo non e' l'ora al centro. Il ritorno con l'orario fisso viene
  dopo "uguale" come nel K-035 (F2).
- 2026-12-11 - K-037 - **Mai dalle deroghe, dal bordo duro o dalla regola** (mandato, P1): l'esito "ora" non legge gli esiti del K-035 che
  dipendono dalle deroghe (coperto, scaduta) ne' il bordo duro o la regola; nei casi di K-CTR-225 (finestra non controllabile) le due ore si
  confrontano lo stesso. Un'ora prima dell'apertura da' insieme K-CTR-245 e K-CTR-219 variante 2: sono due fatti diversi e nessuno spegne
  l'altro. Perche': K-CTR-245 e' comune e deve essere uguale per chi vede le deroghe e per chi non le vede; una deroga dice che un orario e'
  ammesso, non che la scheda e la ditta dicono la stessa ora.
- 2026-12-11 - K-037 - **Un avviso per coppia di ore** (D4 = A): K-CTR-245 e' uno per scheda persona, scheda servizio, passaggio (luogo e
  volta) e coppia di ore (l'ora della scheda, l'orario della ditta), con i viaggi contati, il primo giorno e i giorni della settimana; la
  posizione e' la regola del legame, come K-CTR-219 variante 2. Il messaggio dice il passaggio con i codici, come K-CTR-239 e 241 (il luogo
  della scheda persona e' un codice comune). Solo in `kzero controlla`: `kzero confronta-schede` e i posti non cambiano. Perche': se una delle
  due ore cambia nel periodo, un avviso solo direbbe un'ora sbagliata per una parte dei viaggi.
- 2026-12-11 - K-037 - **Il visto sull'ora** (punto 2 del mandato, P2): una persona ha guardato la differenza tra l'ora della scheda servizio
  del legame e l'orario della ditta e va bene cosi'. Il visto e' per un giorno della settimana, da un `dal`, e scrive quello che la persona ha
  visto (scheda servizio con l'ID, mai la versione; passaggio; le due ore), preso dal primo giorno valido da `--dal`. Spegne soltanto K-CTR-245
  e solo per gli stessi valori. Una regola sola nel nucleo (`time_seen_states`), usata da `kzero controlla`, `kzero legami-persona` e dal
  comando. Perche': un visto che spegne anche K-CTR-219 o 220 nasconderebbe un'ora fuori dall'orario del centro o fuori dalla regola, che
  sono altri fatti (la finestra), e un visto senza i valori visti varrebbe anche per una differenza che nessuno ha guardato.
- 2026-12-11 - K-037 - **Finisce al primo cambio e non rivive** (mandato, P2): il visto finisce il primo giorno valido (da `dal` in poi, anche
  prima del periodo del pacchetto) con un esito diverso da "diversa con gli stessi valori": un'altra scheda servizio, passaggio, ora della
  scheda o orario della ditta, l'orario tornato provvisorio, ore uguali, non controllabile. Un visto finito non torna se i valori tornano: ci
  vuole un visto nuovo. I giorni senza legame valido (un'altra ditta, sospensione, la scheda servizio che non gira) si saltano: non chiudono e
  non coprono (P5). Un visto con un `dal` piu' recente dello stesso giorno della settimana chiude quello di prima; tolto con `--togli`, quello
  di prima torna se non era finito. Perche': la persona ha visto una differenza precisa; una differenza nuova (anche uguale a una vecchia dopo
  un cambio) deve tornare davanti a qualcuno, e cercare solo nel periodo del pacchetto farebbe dipendere la fine dal periodo scelto.
- 2026-12-11 - K-037 - **La scheda servizio tolta** (D1 = A): un visto la cui scheda servizio non e' piu' nel registro (il pacchetto intero) e'
  finito, senza data ("la scheda servizio non e' piu' nel registro"); non e' K-CTR-214. Il limite, accettato: se la stessa scheda (lo stesso
  ID) viene rimessa nel registro, il visto torna, perche' il programma non tiene una storia delle schede tolte e rimesse. Perche': togliere una
  scheda servizio e' un'operazione normale e non deve rendere il pacchetto "incoerente".
- 2026-12-11 - K-037 - **`--togli` cancella il visto e il motivo** (mandato): il visto tolto non resta scritto (a differenza delle voci dei
  legami, che restano con "tolta"), e il suo motivo se ne va anche dalla cassaforte. Perche': il motivo e' un dato particolare (puo' dire la
  salute) e un visto tolto non serve piu' a niente: conservare il minimo dei dati personali (CLAUDE.md, sicurezza). Il registro degli accessi
  dice comunque che un visto e' stato scritto e tolto (l'azione, mai il motivo).
- 2026-12-11 - K-037 - **K-CTR-214 varianti 16 e 17** (D2 = A): la 16 (comune) per un altro visto con lo stesso giorno e lo stesso `dal`, la
  volta 0, l'ora della scheda uguale all'orario della ditta; forma sbagliata e campi mancanti li ferma lo schema. La 17 (particolare) per il
  motivo che manca o e' vuoto (anche solo spazi), soltanto per chi puo' leggere il motivo: senza i dati particolari il motivo e' "non noto" e
  la 17 non nasce, cosi' da fuori non si vede (P8). Lo schema lascia il motivo facoltativo e senza lunghezza minima proprio per dare la 17
  invece di fermare tutto il file. Con un pacchetto in chiaro senza `--includi-dati-particolari` la 17 si conta soltanto, come la 13.
- 2026-12-11 - K-037 - **Le uscite del visto**: `kzero legami-persona` (versione 3) dice per ogni periodo l'esito "ora" e se un visto lo tace,
  e per ogni scheda persona i visti con lo stato; `kzero orario-visto` (scheda_persona versione 5) il visto scritto o tolto, il suo stato e
  quello del visto di prima. Il motivo solo con i dati particolari; senza, "motivo riservato" sempre nella stessa forma. I periodi si
  spezzano solo su dati comuni (P9). Codici: K-CTR-214 varianti 16 e 17, K-ERR-075; schede_persona versione 5 (le versioni 1 ... 4 si
  leggono ancora), scheda_persona 5 e legami_persona 3 (le 4 e 2 tra quelle non piu' prodotte).
- 2026-12-11 - K-038 - **La catena A -> B nella regola del legame** (mandato, D1-D8 dell'arbitro): un legame da completare (la scheda A finisce
  all'andata, o comincia al ritorno, a un punto di trasbordo autorizzato) si completa nella sua regola, con la scheda B oppure con un'altra
  ditta, mai in una voce a parte. La voce resta quella che c'era: storia, sostituzioni, `--togli` e `--fino-al` valgono per la catena come per
  la A. Perche': la catena e' un pezzo dello stesso viaggio, non un legame in piu'; una voce a parte potrebbe cambiare da sola e lasciare una
  meta' di viaggio senza l'altra.
- 2026-12-11 - K-038 - **La scheda B ha le stesse regole della A** (mandato): nel registro, dello stesso committente e della stessa azienda del
  contratto della scheda persona, versione in vigore, gira quel giorno, non sostituita ne' fuori dai conti, gli stessi passaggi della versione
  confermata, la salita prima della discesa, mai riagganciata da sola. Una scheda di un'altra azienda (anche di un'altra ditta dello stesso
  pacchetto) non e' mai una scheda B: e' "altra ditta". Perche': la persona e' nostra fino al trasbordo; quello che fa un'altra azienda non lo
  controlliamo e non lo contiamo, e un controllo diverso per la B renderebbe la catena meno sicura della A.
- 2026-12-11 - K-038 - **"Altra ditta" anche per una ditta dello stesso pacchetto** (mandato): l'azienda e' facoltativa, si sceglie solo tra
  quelle di aziende.json e mai quella del contratto della scheda persona. Perche': chi riceve la persona al trasbordo spesso non si sa, e il
  programma non deve inventarlo; quando si sa, e' un codice controllato.
- 2026-12-11 - K-038 - **La B alla stessa ora della A va bene** (D1 = A): all'andata la B che parte alla stessa ora in cui arriva la A (al
  ritorno la A che parte quando arriva la B) non da' K-CTR-246; nessun margine nel programma. Il rischio accettato: una riga della scheda ha
  un'ora sola, non e' il tempo vero a terra, quindi A alle 08:21 e B alle 08:21 non danno nessun avviso; `kzero legami-persona` mostra
  "attesa 0 minuti". Un limite all'attesa (minimo e massimo) e' un dato dell'azienda e verra' con il K-039.
- 2026-12-11 - K-038 - **La voce resta** (mandato): con il completamento K-CTR-241 non esce piu'; se il trasbordo e' autorizzato solo a voce
  lo dice K-CTR-247, in tutti i giorni in cui il legame vale al trasbordo (anche quelli in cui la parte B non vale), mai insieme a K-CTR-241 e
  mai persa. Perche': il documento del trasbordo manca comunque, catena o no.
- 2026-12-11 - K-038 - **I luoghi privati della parte B sono legati** (mandato): come quelli della A, in tutta la storia (voci tolte e
  sostituite comprese), per sempre. Perche': un luogo privato porta a porta usato da un legame dice dove va una persona con bisogni speciali.
- 2026-12-11 - K-038 - **Le corse dei turni non cambiano** (mandato): la catena dice su quali schede viaggia la persona; i turni e le corse
  della ditta restano come sono, e posti e confronto contano la persona sulla A fino al (o dal) trasbordo, non sulla B (K-040). Le finestre e
  l'ora diversa con la catena sono "non controllabile" (K-039: finestre, ora e attesa sulla B).
- 2026-12-11 - K-038 - **K-CTR-244 guarda anche la catena**: due legami validi della stessa persona nello stesso giorno e verso, con la stessa
  A ma con un'altra B, la B e l'altra ditta, due altre ditte diverse (anche una con l'azienda e una senza), o una catena scritta e una no,
  sono diversi. Perche': dicono due viaggi diversi dopo il trasbordo, e il programma non sceglie quale vale.
- 2026-12-11 - K-038 - **La coda delle righe** (P2 dell'arbitro): nelle righe di `kzero lega-persona` e `kzero conferma-legami` il
  completamento e' una coda dopo i giorni che comincia con "/" e una parola chiave ("scheda b:" o "altra ditta"), non con ";", perche' il ";"
  puo' stare nell'ID di una scheda del committente.
- 2026-12-12 - K-039 - **Finestre e ora sulla scheda B** (mandato, punto 1): con la catena sulla scheda B che vale quel giorno (la persona con
  la nostra ditta o da decidere) le finestre del centro (K-035), l'ora diversa e il visto sull'ora (K-037) guardano la riga della scheda B nel
  luogo che conta: all'andata dove la persona scende dalla B, al ritorno dove sale sulla B; mai la riga della B al trasbordo, mai l'ora della
  A. La scheda e il passaggio dell'ora vengono da una sola strada (`link_time_card` nel nucleo, P1 dell'arbitro: ha preso il posto di tutti
  gli usi di `link_time_passage`), usata dalle finestre, dall'ora diversa, dal visto, da `kzero orario-visto` e da `kzero legami-persona`.
  Regole e ordine degli esiti sono quelli della A, anche "luogo diverso" se la riga della B non e' nel luogo che conta (P2). Restano "non
  controllabile" l'altra ditta (l'ora al centro non e' sulle nostre schede) e i giorni in cui la parte B non vale. Perche': l'ora che conta per
  il centro e' quella del mezzo che ci arriva (o che ne parte); due strade per A e B potrebbero dividersi e dare a un controllo una scheda e a
  un altro un'altra.
- 2026-12-12 - K-039 - **Varianti nuove per la scheda B** (D1 = A): K-CTR-219 variante 3 (comune), K-CTR-220 varianti 4 e 5 (particolari),
  K-CTR-245 varianti 2 e 3, con la scheda B nei parametri (`scheda_b`) e nel messaggio; gli avvisi senza catena non cambiano. I messaggi dicono
  "l'ora della scheda B ... della catena con la scheda A ...", non "dopo la scheda A" (la proposta P4 del piano): al ritorno la persona sale
  prima sulla B e poi sulla A, e "dopo" sarebbe falso. Perche': chi legge l'avviso deve sapere su quale scheda cambiare l'ora, e chi ha gia'
  regole o filtri sulle varianti di prima non le vede cambiare di significato.
- 2026-12-12 - K-039 - **Un avviso per scheda A e scheda B** (mandato): K-CTR-219, 220 e 245 con la catena sono uno per scheda persona, scheda A
  e scheda B (come K-CTR-246); la stessa A con due B in giorni diversi da' due avvisi, anche con le stesse ore. Perche': sono due schede da
  correggere, forse con due committenti da sentire; contarle insieme nasconderebbe quale.
- 2026-12-12 - K-039 - **Il visto sulla scheda B** (mandato): con la catena sulla B che vale, `kzero orario-visto` scrive la scheda B, il suo
  passaggio al centro e le ore della B (la stessa strada dell'avviso) e rifiuta (K-ERR-075) l'altra ditta e la parte B che non vale. Il visto
  e' agganciato a quello che scrive: finisce se cambia la scheda B, la volta o il luogo, anche con le stesse ore; un visto scritto con le ore
  della A non vale per la B. Un visto scritto prima del K-039 che arriva a un giorno con la catena finiva li' come "non controllabile";
  ora finisce lo stesso giorno, ma con il motivo del cambio sulla B (altri valori, o le ore uguali), salvo il caso del limite qui sotto
  (DIARIO.md). Perche': il visto dice che una persona ha guardato quell'ora su quella scheda; su un'altra scheda non l'ha
  guardata.
- 2026-12-12 - K-039 - **Il giorno della parte B che non vale si salta** (D2 = A): un giorno in cui la parte B non vale non chiude il visto e
  non e' coperto, come un giorno in cui il legame non vale; "altra ditta" resta un cambio che lo chiude. Perche': la parte B che non vale e'
  un buco di un giorno (un'interruzione, una versione che manca) che ha gia' il suo avviso; l'altra ditta e' un viaggio diverso, e un visto
  che sopravvive a un viaggio diverso direbbe una cosa non vista.
- 2026-12-12 - K-039 - **Il limite del visto** (D4 = A, accettato): il visto parla dell'ora al centro sulla scheda di quell'ora. Un cambio
  della sola scheda A (con la B uguale) non lo chiude, e la stessa scheda allo stesso passaggio con le stesse ore e' lo stesso visto, che sia
  A o B (es. una persona prima legata direttamente a una scheda e poi in catena con la stessa scheda come B). Il rischio accettato: chi ha dato
  il visto non ha guardato la nuova A; ma l'ora che il visto copre e' la stessa, e la A ha i suoi controlli (K-CTR-246 e 247).
- 2026-12-12 - K-039 - **Le uscite** (D3 = A): `kzero legami-persona` passa alla versione 5 di legami_persona e i comandi che scrivono alla
  versione 7 di scheda_persona, con `sulla_scheda_b` nell'esito e nel visto; il perche' `catena` non c'e' piu'. Le versioni 4 e 6 tra quelle
  non piu' prodotte, con `catena` ancora ammesso. Posti e confronto con la persona sulla B restano per il K-042 (prima detto K-040), i luoghi
  delle schede utente nella cassaforte per il K-040, l'attesa massima al trasbordo per il K-041 (prima detto K-039).
- 2026-12-12 - K-040 - **I luoghi privati delle schede utente sono legati** (mandato, punto 1): un luogo privato porta a porta che e' la
  partenza o l'arrivo (di tipo luogo) di una versione presente di una scheda utente (ogni versione di ogni scheda, non solo l'ultima) e'
  legato come le case e i punti delle persone (K-033): l'indirizzo si vede solo con i dati personali e particolari insieme, anche senza luoghi
  sensibili e con `porta_a_porta_sensibile` falso, e il giro finale lega i passeggeri e gli utenti dell'elenco che vi salgono. Mai un luogo
  pubblico, mai un ricovero: "luogo privato porta a porta" e' una funzione sola del nucleo (`private_door_to_door`), la stessa dei luoghi dei
  legami (K-034). Perche': il nome della persona con il luogo dove va direbbe dove si trova una persona disabile (la casa dei nonni, un centro
  privato) a chi ha i soli dati personali. Con `porta_a_porta_sensibile` falso chi ha i soli dati personali vede quindi meno nomi (quelli di
  chi sale in quei luoghi): e' voluto, la stessa regola delle case dal K-033 (risposta dell'arbitro).
- 2026-12-12 - K-040 - **Per sempre** (deciso dal supervisore il 12/12): quando una scheda utente smette di usare un luogo privato (una versione
  sostituita da una lettura o da `kzero cambia-scheda-persona`, tolta da `kzero togli-scheda-persona`, con o senza `--tutte`), il luogo NON si
  cancella e resta legato per sempre; se e quando cancellarlo lo decide la ditta, a mano. Perche': chi ha visto il nome con quel luogo una
  volta puo' averlo ancora scritto; nascondere l'indirizzo solo finche' la versione c'e' lascerebbe scoperto il passato.
- 2026-12-12 - K-040 - **Un elenco solo** (P2 e D2 dell'arbitro): `luoghi_ricordati` in schede_persona.json (versione 7), solo codici
  (dati comuni), in ordine e senza doppioni (uniqueItems nello schema), scritto solo se non e' vuoto; si allunga soltanto: K-Zero non toglie
  mai un codice, nemmeno quando il luogo torna in una versione presente. Ci entrano tutti i luoghi privati porta a porta di cio' che un comando
  toglie o sostituisce, anche se gia' ricordati o ancora usati (D6). Un codice che non c'e' (piu') in luoghi.json, di un luogo pubblico o di un
  ricovero non lega niente e non e' un errore (D3: nessuna variante nuova; K-CTR-214 non cambia). Perche': un elenco unico in un posto solo
  si porta da una scrittura all'altra senza dipendere dalla storia delle versioni (che sparisce), e una regola senza casi non si sbaglia.
- 2026-12-12 - K-040 - **Nessun rifiuto** (mandato): la lettura del file del committente e i comandi non si bloccano per i luoghi ricordati;
  `kzero punto-persona --togli` di un punto in un luogo che e' anche il lato di una versione, o che e' ricordato, e' accettato e il luogo
  resta (il codice del togli non cambia: l'elenco e' un uso del luogo). Perche': la riservatezza non deve fermare il lavoro di tutti i giorni.
- 2026-12-12 - K-040 - **La scheda tolta porta via i legami, non la protezione dei loro luoghi** (mandato, P3): quando
  `kzero togli-scheda-persona` toglie la scheda (con `--tutte`, o l'ultima versione rimasta) i suoi legami si cancellano (K-034, cambio 11),
  ma prima i loro luoghi privati porta a porta (A e parte B, sale e scende, tutta la storia) vanno nei luoghi ricordati: un ordine fisso.
- 2026-12-12 - K-040 - **Le uscite** (D1 = A, D4 = A, P5): i comandi che scrivono le schede utente passano alla versione 8 di scheda_persona,
  la lettura alla versione 2 di lettura_schede_persona, con `luoghi_ricordati` (i luoghi ricordati da quel comando o da quella lettura, anche
  se gia' ricordati prima) e una riga nel testo per luogo; `kzero punto-persona --togli` dice `ricordato` nel luogo e una riga in piu'. Solo il
  codice, con qualunque permesso. Le versioni 7 e 1 tra quelle non piu' prodotte.
- 2026-12-13 - K-041 - **L'attesa massima al trasbordo: due massimi, dal contratto della scheda utente** (mandato, D1 = A): il committente
  con il parametro `attesa_massima_trasbordo_minuti` del regolamento del contratto della scheda persona (regolamenti.json versione 7, forma
  `valore` con la fonte), la ditta con il campo `attesa_massima_trasbordo_minuti` dell'azienda dello stesso contratto (aziende.json versione
  6: un numero intero semplice da 0 a 1440, allo stesso livello del bordo della ditta, non dentro `impostazioni`; il perche' nella nota
  dell'azienda). Mai il contratto della scheda A o della B (possono essere altri contratti dello stesso committente e della stessa azienda).
  Contratto o regolamento che non si trovano: "nessuno". Un numero solo per i due versi, 0 ammesso, tutto comune. Perche': chi ha diritto al
  viaggio e le regole che lo proteggono sono quelli della scheda persona; le schede servizio sono solo il mezzo.
- 2026-12-13 - K-041 - **Oltre e' strettamente maggiore; vince il committente; la ditta stringe soltanto** (mandato, P1): uguale al massimo
  va bene; oltre tutti e due esce solo la variante del committente (0, 1); oltre il solo massimo della ditta la variante della ditta (2, 3);
  un massimo della ditta piu' largo non allarga quello del committente. Una funzione sola del nucleo (`transfer_wait_over`). **Nessun minimo**
  (scelta del mandato: le ore uguali vanno bene, D1 del K-038).
- 2026-12-13 - K-041 - **K-CTR-248 negli stessi giorni di K-CTR-246** (mandato, P5, P6): solo nei giorni in cui la parte B vale; mai con
  l'altra ditta, mai con la parte B che non vale, mai con l'attesa negativa (che resta K-CTR-246 da sola, con i massimi mostrati in `kzero
  legami-persona`). Raggruppato come K-CTR-246 e in piu' per il massimo superato. Esce dove esce K-CTR-246.
- 2026-12-13 - K-041 - **Le uscite** (D2 = A): `kzero legami-persona` versione 6 con due oggetti accanto all'attesa, `limite_committente`
  (minuti, regolamento, fonte) e `limite_ditta` (minuti, azienda); minuti `null` = nessuno; l'oggetto intero `null` solo con l'altra ditta e
  con la parte B che non vale (come l'attesa); `catena.avviso` K-CTR-246 o K-CTR-248. La versione 5 tra quelle non piu' prodotte (con il
  titolo sbagliato "versione 4", lasciato com'e' perche' i file delle versioni ritirate non si cambiano; la 6 ha il titolo giusto).
- 2026-12-13 - K-041 - **Dove escono gli avvisi sull'ora della scheda legata** (D3 = A, solo documenti): verificato sul programma con la
  scheda A e con la scheda B. K-CTR-219 varianti 2 e 3, K-CTR-220 varianti 2 ... 5 e K-CTR-245 escono in `kzero controlla` e nei problemi
  dei comandi che scrivono sulla scheda persona o sulla persona, mai in `kzero confronta-schede`; K-CTR-246 e K-CTR-248 anche in `kzero
  confronta-schede --scheda <scheda A>`, mai con la scheda B. Le frasi "Solo in `kzero controlla`" (docs/controlli.md, docs/formato-dati.md)
  erano sbagliate e sono corrette.
- 2026-12-14 - K-042 - **La persona della catena e' anche sulla scheda B** (mandato, punto 1 a; P1): nei giorni in cui la parte B vale (anche
  quelli da decidere e quelli bloccati, anche con K-CTR-246) la persona e' a bordo della versione B dalla riga dove sale a quella dove scende:
  all'andata dal trasbordo al centro, al ritorno dal centro al trasbordo; mai prima del trasbordo, mai dopo il centro. Una volta per persona e
  per tratto, tra le persone legate. Mai con l'altra ditta (dopo il trasbordo la persona non e' su nessuna scheda, nemmeno di un'altra ditta),
  mai con la parte B che non vale, mai con il legame da completare. Una sola strada nel nucleo (`linked_on_board`): le corse delle persone
  legate e le catene del giorno nascono insieme, e posti e confronto le leggono da li'. Perche': sulla B la persona c'e' davvero, e prima del
  K-042 i posti la contavano solo con i numeri della scheda o con la coincidenza.
- 2026-12-14 - K-042 - **La regola contro il doppio** (mandato, punto 1 b, la regola dell'arbitro; P2, P3): la coincidenza del K-028 non conta
  una seconda volta chi e' gia' contato sulla B dal suo legame. Per ogni scheda A, da chi arriva (St. Scar. dell'ultima riga all'andata, St.
  Car. della prima al ritorno) si tolgono le **persone** (non le schede persona) con la catena completa che scendono (salgono) da quella A
  proprio alla riga che la coincidenza conta, anche nei giorni bloccati; mai sotto zero **per ogni A** (mai sulla somma). Su ogni B scelta, alla
  riga della coincidenza, dai St. Car. (al ritorno St. Scar.) si tolgono **tutte** le persone che salgono (scendono) su quella versione a quella
  riga dal loro legame quel giorno, da qualunque A e con l'attesa positiva o negativa (D2 = A, caso 16: mai due volte sullo stesso mezzo e
  nessuno perso); mai sotto zero. La catena e' completa per la coincidenza con l'altra ditta o con la parte B che vale e l'attesa non negativa;
  con K-CTR-246 non lo e', tranne quando la coincidenza sceglie per quella A proprio la B della persona (caso 11c; con piu' B alla pari, su
  tutte: un limite). Il ciclo che divide chi manca tra le A salta una A ridotta a 0 e non si ferma (aggiunta dell'arbitro a P3). I casi
  dell'arbitro (1 ... 16, 11b, 11c, 12b) sono uno per uno nelle prove (tests/test_posti_catena.cpp), con i numeri "scheda | punti | prudente".
- 2026-12-14 - K-042 - **K-CTR-200 dice quanti sono contati dal legame** (D1 = A): nelle varianti 0 e 1 i numeri come sono scritti sulle schede
  e, sugli arrivi e sui contati, ", di cui 1 contata dal suo legame" / ", di cui N contate dal loro legame" (la scelta a tre del catalogo: con
  0 la frase di prima, identica). Il "di cui" dei contati comprende le persone arrivate da qualunque A, anche quando il messaggio nomina solo
  le A della coincidenza (caso 16). La variante 2 (nessuna B) dice il numero gia' ridotto, e a 0 non esce. Perche': chi legge ritrova i
  numeri della scheda del committente e vede da dove viene la differenza.
- 2026-12-14 - K-042 - **Il confronto sulla B** (mandato, punto 1 d; D3 = A): `kzero confronta-schede --scheda <la B>` conta la persona che
  sale al trasbordo e scende al centro (al ritorno il contrario). Dove la B scrive almeno 1 al trasbordo K-CTR-182 non esce piu' per lei; dove
  scrive 0 esce K-CTR-181 variante 0 (una per versione, i passaggi). La variante 1 (la scuola di scarico) solo dove scendono (al ritorno
  salgono) utenti dell'elenco per quella scuola: una persona legata che scende al centro conta nella variante 0, sulla A come sulla B. La frase
  del mandato ("variante 1 se e' una riga di scuola") era imprecisa: vale questa lettura (arbitro).
- 2026-12-14 - K-042 - **Uguale per ogni utente** (mandato, punto 1 e): la persona sulla B e la regola contro il doppio usano solo dati comuni
  (il legame, la catena, i numeri delle schede): posti e confronto sono uguali con tutti i dati, con i soli personali e senza. La carrozzina
  della persona (K-CTR-199 variante 1, dato particolare) esce anche sulla B. Nessuno schema cambia: le uscite hanno la stessa forma.
- 2026-12-14 - K-043 - **Le uscite dei posti e delle schede della ditta mostrano i problemi con la regola di `kzero controlla`** (mandato,
  punto 0 b; D1 ... D6 = A, P1 con il cambio dell'arbitro): kzero posti-liberi, limite-posti, scelta-giro e le scritture delle schede della
  ditta passano i loro problemi da una funzione sola, `problemi_mostrati` (src/api/problemi_mostrati.hpp), la stessa di kzero controlla (e
  quindi di giornata, ore e dimostrazione). Un problema che l'utente non puo' verificare con i suoi permessi non si mostra e non si conta; un
  problema che rivela dati particolari (dal catalogo: cosa rivela e la classe della posizione) senza --includi-dati-particolari si conta
  soltanto, nella riga "Problemi sui dati particolari (salute), non elencati uno per uno: ..." (JSON `problemi_riservati`); la riga "Non
  verificato" (JSON `non_verificato`) e' fissa per comando: i controlli che il comando dichiara e che richiedono una classe che l'utente non
  apre, mai ricavati dai problemi trovati, e non si scrive se non ce n'e'. I controlli dichiarati stanno accanto alle funzioni che li
  producono: `kSeatsReportChecks` (compute_seats) e `kGiriDataChecks` in src/nucleo/posti.hpp, `kCompanyCardChecks` in
  src/nucleo/schede_ditta.hpp; posti-liberi dichiara quelli di compute_seats e K-CTR-171 (dal punto 2 anche K-CTR-249), limite-posti e
  scelta-giro quelli di check_seats, le scritture della ditta quelli di check_company_cards e di check_seats, kzero controlla tutto il
  catalogo. Un problema di un controllo non dichiarato non ferma il comando (chi lavora deve poter lavorare): il filtro usa comunque le regole
  del catalogo; la dichiarazione serve solo alla riga fissa. Dove nascono i problemi (`Posti::add`, `ControlliGiri::add` in posti.cpp, `add`
  in schede_ditta.cpp) il controllo e' un parametro del modello e un `static_assert` vuole che sia nell'elenco dichiarato: un controllo nuovo
  fuori dall'elenco non compila. Perche': prima del K-043 queste uscite mostravano K-CTR-199 (e K-CTR-171 nella variante particolare) anche
  senza --includi-dati-particolari, mentre kzero controlla li contava soltanto; una regola sola non si puo' dimenticare in un comando nuovo.
  **Cosa cambia per chi non ha il permesso dei dati particolari** (accettato dall'arbitro: e' la regola di kzero controlla): in posti-liberi
  K-CTR-171 e K-CTR-199 passano tutti nella riga "non verificato", anche la variante 0 di K-CTR-171, che prima si vedeva. Nuove versioni delle
  uscite: posti_liberi 4, decisione_giro 2, scheda_ditta 2 (i due campi nuovi).
- 2026-12-15 - K-043 - **Il numero dei disabili della scheda servizio si confronta con le schede utente legate** (mandato, punto 1; P2-P4
  dell'arbitro): la fonte vera delle persone a bordo sono le schede utente legate alla scheda servizio, non il numero della voce "Disabili:"
  che il committente scrive. Il controllo K-CTR-249 (avviso, particolare: rivela il numero, che e' un dato particolare, e richiede i dati
  particolari, come K-CTR-177) confronta il numero N di ogni versione (del committente, o della ditta se conta) con le persone delle schede
  utente legate a quella versione. **Una voce non scritta e' nessun confronto** (mai 0); il confronto c'e' solo dove l'azienda tiene le schede
  utente: i giorni che contano sono quelli in cui la versione gira (`PointsCalendar::runs`, che comprende gia' i conti delle schede della
  ditta) e in cui e' in vigore almeno una versione di scheda utente dello stesso committente e della stessa azienda del contratto
  (`PersonCardVersion::valid`: il primo anno d'uso, scelta dell'arbitro); una versione senza nessun giorno cosi' non ha conti e nessun confronto.
  **Due misure, entrambe indipendenti da N e dall'utente**: TUTTE, le persone diverse legate alla versione in almeno un giorno; INSIEME, per
  ogni persona il periodo dal primo all'ultimo giorno in cui e' legata alla versione, e il massimo, giorno per giorno, dei periodi che si
  sovrappongono. Le persone si prendono come nei posti (`linked_on_board`: i giorni "da decidere" e quelli bloccati compresi, sulla B della
  catena quando la parte B vale, sulla A anche con un'altra ditta), una volta sola anche con due schede o unite. Variante 0 se N e' piu' di
  TUTTE (manca un legame o una scheda utente: N persone non le trova mai); variante 1 se N e' meno di INSIEME, anche N = 0, con la data del
  primo giorno in cui INSIEME e' raggiunto (la scheda e' vecchia o un legame e' sbagliato). Perche' due misure: un solo conto giorno per
  giorno sbaglia con le persone che vanno in giorni diversi (P il lunedi', Q il giovedi': la scheda scrive 2 e ha ragione, ma ogni giorno ne
  trova 1), un solo conto di tutte sbaglia con chi lascia il posto a un altro (P fino a mercoledi', Q da giovedi': la scheda scrive 1 e ha
  ragione, ma in tutto sono 2); i periodi [primo, ultimo] dicono chi occupa il posto anche nei giorni in cui non viaggia. Un avviso per
  versione (anche delle schede della ditta), con scheda, versione, N, il conto e la data: mai i codici delle persone. Nessun "visto" e nessun
  confronto giorno per giorno; solo il numero, mai i nomi della voce "Disabili:" (non si leggono). Il controllo e' una funzione del nucleo a
  parte (`check_disabled_count`, src/nucleo/numero_disabili.hpp), chiamata da check_package accanto a check_seats e non dentro, mai dentro
  compute_seats o check_seats: K-CTR-249 esce solo in kzero controlla (e nei problemi di kzero posti-liberi, punto 2), mai in limite-posti,
  scelta-giro, riepilogo-scheda e nelle scritture della ditta; nelle uscite passa da `problemi_mostrati` (punto 0 b), la funzione unica per i
  dati particolari.
- 2026-12-15 - K-043 - **kzero posti-liberi mostra il numero dei disabili della scheda e le persone delle schede utente legate** (mandato,
  punto 2; P5 dell'arbitro): per ogni versione, accanto ai numeri che non tornano, il numero N della voce "Disabili:" (dato particolare:
  senza --includi-dati-particolari "riservato", nel JSON sempre "riservato", anche quando non e' scritto, cosi' la forma non dice se c'e') e
  le persone delle schede utente legate, TUTTE e, tra parentesi, INSIEME (dati comuni: uguali per ogni utente, come i posti, perche' il
  legame e' un dato comune dal K-034). Sono gli stessi conti di kzero controlla, dalla stessa funzione del nucleo (`disabled_counts`), sempre
  sul periodo del pacchetto e mai sui giorni chiesti: un conto sui soli giorni chiesti direbbe 1 un lunedi' in cui la scheda ha ragione a
  scrivere 2 (P il lunedi', Q il giovedi'). Senza l'opzione la riga c'e' solo se c'e' almeno una persona e non dice mai "disabili": c'e' o no
  per TUTTE, mai per N (altrimenti la riga stessa direbbe qualcosa del numero). Con il numero scritto e nessun conto la riga dice il perche':
  "Nessuna scheda utente di questo committente nei giorni della scheda: nessun confronto." Scostamento previsto dalla tabella P5, da spiegare
  all'arbitro: "nei giorni della scheda" e' aggiunto per P3, perche' i conti ci sono solo nei giorni in cui e' in vigore una scheda utente
  dello stesso committente e della stessa azienda: un pacchetto che ha schede utente, ma solo in altri giorni, non ha confronto, e senza
  quelle parole la riga direbbe il falso. K-CTR-249 entra nei problemi di posti-liberi con la regola di kzero controlla (`problemi_mostrati`):
  contato soltanto senza l'opzione, nella riga fissa "non verificato" (con K-CTR-171 e K-CTR-199) per chi non ha il permesso dei dati
  particolari. Lo schema resta posti_liberi 4 (nato in questo mandato, al punto 0 b, non ancora su main): i tre campi nuovi sono obbligatori.
- 2026-12-25 - K-044 - **I limiti di accesso valgono per il luogo, non per la persona, e sui luoghi privati sono dati comuni senza note**
  (mandato, punto 1 a): un luogo privato ha gli stessi limiti di un luogo pubblico (misure e divieti), chiunque ci abiti. Senza note, e lo
  schema le rifiuta: una nota libera su una casa ("la signora non puo' camminare") direbbe chi ci abita, e avrebbe bisogno della cassaforte; la
  spiegazione va nella `nota` del luogo, gia' personale e legata. Cosi' i limiti restano nel file normale di un pacchetto chiuso, la
  cassaforte non ha valori nuovi, e l'avviso si vede con qualunque permesso. Sui luoghi pubblici la nota dei divieti resta, comune. Il rischio
  che resta e' in docs/sicurezza.md (sezione 4, F2 dell'arbitro).
- 2026-12-25 - K-044 - **La causa dice che cosa c'e', il motivo come lo si sa** (mandato, punto 1 b; D2, P1-P3 dell'arbitro): ogni divieto e
  ogni misura massima possono avere **una** causa, da un elenco fisso di otto; una per misura e non una lista per il blocco, perche' non si
  saprebbe di quale misura e'. La forma: un campo accanto alla misura (`altezza_massima_causa`), cosi' la misura resta il numero di prima. Il
  `motivo` (cartello, esperienza, altro) non cambia. Su un luogo pubblico un divieto con causa "altro" vuole la nota.
- 2026-12-25 - K-044 - **I limiti a periodo, nei due modi** (mandato, punto 1 c; D2, P4): una lista di blocchi, ognuno con i suoi periodi; un
  periodo e' ripetuto ogni anno (giorno e mese separati, anche a cavallo di capodanno) oppure con date precise; il primo e l'ultimo giorno
  compresi. Un periodo con date precise rovesciato e' K-CTR-012, un errore, come gli altri periodi; uno ripetuto non e' mai rovesciato (passa da
  capodanno). Il 29 febbraio e' ammesso (negli anni non bisestili: il 28/2 come fine, l'1/3 come inizio). In un giorno valgono insieme i limiti
  "sempre" e quelli dei periodi che lo comprendono; per ogni misura la massima **piu' bassa**, con la sua causa; se la stessa massima e' scritta
  piu' volte con cause diverse, o lo stesso divieto, vale una volta con tutte le cause diverse, nell'ordine fisso dell'elenco (D3).
- 2026-12-25 - K-044 - **K-CTR-250: il mezzo di ogni versione di scheda servizio contro i limiti dei luoghi delle sue righe** (mandato, punto 2):
  solo le schede servizio (del committente e della ditta) e solo nei giorni in cui la versione gira e conta (`PointsCalendar::runs`); non le
  corse, i turni e i tratti di strada (mandati dopo). La casa o il punto di una persona legata e' gia' una riga della scheda.
  **Il mezzo**: quello della versione, se riconosciuto (negli altri stati ci sono gia' altri avvisi); sulle righe di un giro con la scelta "mezzo
  piu' grande" che vale quel giorno, il mezzo della scelta, anche ipotetico o di un'altra azienda (lo dicono gli avvisi del K-028), e anche se il
  mezzo della versione non e' riconosciuto. Se la scelta non scrive il mezzo, o il mezzo non c'e', quel giro **non si controlla**: il mezzo non e'
  deciso, e controllare quello della scheda darebbe un avviso su un mezzo che non ci andra'. Una scelta scritta per un altro numero di giri non vale
  (`giro_ref_matches`); con i numeri che non tornano c'e' un giro solo, e vale solo una scelta scritta per 1 giro. **La riga di confine** tra due giri
  si controlla con il mezzo di ogni giro che ne ha uno deciso: ci passano tutti e due.
  **Non passa** con un divieto per il suo codice o che vale per la sua categoria (la regola e' nella decisione del 2026-12-26, qui sotto), o con una
  misura oltre la massima (uguale passa). Una misura che il luogo
  limita e il mezzo non ha e' **"non verificabile"**: ne' passa ne' non passa; da sola ha un testo suo ("non si sa se il mezzo ... passa"), con il
  consiglio di scrivere la misura in mezzi.json (D5); insieme a un limite certo, l'avviso e' "non passa" con tutti e due nell'elenco.
  **Un avviso per versione, luogo e mezzo**, per ogni gruppo di giorni con lo stesso elenco di limiti, anche nei valori e nelle cause (P6). L'elenco
  e' un parametro di solo testo (`Param::Kind::AccessLimits`: codici e numeri, le parole nel catalogo), cosi' il raggruppamento finale di
  `check_package`, che confronta gia' il testo, non riunisce estate e inverno (P8).
- 2026-12-25 - K-044 - **I mezzi che passano, il consiglio e la riservatezza di K-CTR-250** (mandato, punto 2 f e g; D1, D4): i mezzi
  dell'azienda del contratto (o in prestito a lei in tutti quei giorni; mai gli ipotetici, mai quello dell'avviso) che rispettano **tutti** i
  limiti del luogo in **tutti** i giorni del gruppo, con le misure scritte: un mezzo senza la misura limitata non e' tra quelli che passano, perche'
  non si sa. Dal piu' grande al piu' piccolo (posti, poi codice), al massimo 5 e poi il numero degli altri. I posti, la pedana e i turni non sono
  guardati, e il testo lo dice: K-Zero avvisa, non decide. **Il consiglio e' fisso**: "un mezzo adatto", e per ogni luogo privato porta a porta
  sempre anche "un punto di salita diverso (kzero assegna-punto o kzero punto-persona)", chiunque ci abiti: se comparisse solo per le case delle schede
  utente, il testo direbbe che li' abita una persona di una scheda utente. **L'avviso e' comune** (codici, misure, cause, giorni): lo vede ogni utente;
  mai le note, l'indirizzo o i codici delle persone; il nome del luogo solo con i permessi che servono (per una casa legata, i personali e i
  particolari insieme). Esce **solo in `kzero controlla`**: una funzione a parte del nucleo (`check_access_limits`,
  src/nucleo/limiti_luoghi.hpp) chiamata da `check_package`, mai dentro `check_seats`, con i suoi controlli dichiarati in `kAccessChecks` (la regola
  del K-043); non in posti-liberi, limite-posti, scelta-giro, riepilogo-scheda e nelle scritture della ditta.
- 2026-12-26 - K-044 - **Un divieto M2 vale anche per i mezzi M3** (regola del supervisore, dopo un difetto trovato dall'arbitro): dove non passa
  un minibus non passa un autobus piu' grande. Un divieto M1 vale solo per M1 (es. una strada riservata agli autobus) e un divieto M3 solo per
  M3. La regola e' una sola, `category_ban_covers` (src/nucleo/limiti_luoghi.hpp), usata sia per l'avviso K-CTR-250 sia per i mezzi che passano:
  prima i due confrontavano la categoria uguale, e a una casa con il divieto M2 veniva proposto un M3. Il testo dice la categoria **scritta nel
  luogo** e, se il mezzo e' di una categoria piu' grande, che il divieto vale anche per quella. Con i divieti M2 e M3 insieme un M3 ha **una riga
  sola**, con le due categorie e tutte le cause. I dati non cambiano: chi vuole vietare solo gli M2 non puo' scriverlo con la categoria, scrive i
  divieti per mezzo. I limiti dei tratti di strada (tratti.json) non sono ancora controllati: questa regola e' decisa per i luoghi.
- 2026-12-27 - K-045 - **La linea affidata e la corsa di linea sono due cose** (mandato, punto 1): il committente affida e paga una linea, il mezzo
  fa una corsa. Le linee che una corsa fa, ognuna con il suo pezzo, stanno nella **versione** della corsa: cosi' un pezzo aggiunto dopo (A-B il
  sabato) non tocca i mesi prima. Una linea che cambia orario resta la stessa linea, con lo stesso servizio; ogni versione e' una corsa in
  corse.json con un codice suo, perche' turni e blocchi puntano alle corse. Perche' non una versione per giorno o un orario "dal": i dati di
  corse.json non hanno un periodo, e cambiarli riscriverebbe il passato.
- 2026-12-27 - K-045 - **Il registro e' la fonte, i file ne sono fatti** (mandato, punto 1): servizi, gruppi, corse, calendari e lotti delle
  linee nascono da linee.json. I comandi scrivono solo gli elementi che cambiano e lasciano quello che il registro non conosce (posti minimi,
  competenze); una modifica a mano e' un avviso (K-CTR-251), un registro che non torna un errore (K-CTR-254) che ferma anche i comandi.
- 2026-12-27 - K-045 - **K-CTR-015 non guarda i calendari del registro** (mandato; P4 dell'arbitro): il registro tiene gli anni passati e le
  linee che riprendono, e un calendario senza giorni nel periodo fermerebbe kzero giornata. Per una versione tutta dentro il periodo c'e'
  l'avviso K-CTR-252. Per ogni altro calendario K-CTR-015 resta un errore.
- 2026-12-27 - K-045 - **Gli errori nuovi: quelli nei dati fermano "correggi" e "togli", quelli del piano no** (D1, decisa dal supervisore): i
  comandi confrontano kzero controlla prima e dopo. La distinzione e' quella che c'e' gia' nel catalogo (`piano`), non una lista nuova: l'orario
  lo decide il committente, e un turno troppo lungo si dice in evidenza, non impedisce di scrivere l'orario vero.
- 2026-12-27 - K-045 - **Una data gia' passata e' ammessa** (D2), per "cambia" e per "fine": la lettera del committente arriva tardi. I giorni prima
  di quella data non cambiano mai, e l'uscita dice quante giornate passate rispetto a --data cambiano.
- 2026-12-27 - K-045 - **I lotti** (D3): il codice lo sceglie l'utente ed e' lo stesso del gruppo in gruppi_servizi.json; il contratto non si cambia;
  un lotto che non c'e' non si crea da solo (un codice scritto male farebbe un lotto in piu'); un gruppo scritto a mano si copia, e i suoi servizi che
  non sono linee non si toccano mai.
- 2026-12-27 - K-045 - **I km: un totale che manca e' "non scritto", una riga con i soli pieni e' tutta a pieno** (D5): in corse.json i totali ci sono
  solo se ci sono tutti e due, se no `route_km` conterebbe 0 quello che manca. Per la riga i vuoti a 0 sono voluti.
- 2026-12-27 - K-045 - **Una regola sola per ridare una fine tagliata** (mandato; P12): vale per la versione tolta e per la fine annullata; mai oltre la
  fine di una linea, mai sopra un'altra versione, mai se qualcuno l'ha cambiata dopo (il comando si ferma: il programma non sa quale fine e' giusta).
  La traccia della fine di una linea sta sulla versione tagliata, non in un elenco sulla linea (diverso dalla proposta P2): la segue da sola la
  versione nuova che eredita quella fine, e torna a quella di prima se la nuova si toglie.
- 2026-12-28 - K-045 - **La traccia della fine vale solo insieme alla linea che l'ha messa** (correzioni dell'arbitro, punto 2; la traccia resta sulla
  versione, P2 e' superata): se con "cambia" o "correggi" la versione non fa piu' una linea che finisce il giorno dopo la fine tagliata, la traccia
  se ne va, e la versione finisce dove finisce. Perche': annullando poi la fine di un'altra linea la corsa si allungava fino a una fine che non era la
  sua. Con piu' linee conta quella che finisce per prima, che e' quella che ha tagliato la versione. La traccia che una versione nuova ridarebbe a
  quella di prima segue la stessa regola, se quella di prima si corregge; se no torna a lei come prima.
- 2026-12-28 - K-045 - **Le uscite delle linee mostrano i problemi con la regola di `kzero controlla`, i rifiuti solo codici** (correzioni
  dell'arbitro, punto 1): gli errori nuovi e gli avvisi passano da `problemi_mostrati` (K-043) con le opzioni del comando; un errore che rivela un
  dato particolare senza l'opzione si conta soltanto (`problemi_riservati`), ma ferma "correggi" e "togli" e la giornata come gli altri: cambia solo
  quello che si legge. Nei messaggi di K-ERR-076 e K-ERR-078 mai un dato personale o particolare e nessun nome, neanche con le opzioni: un rifiuto con
  `--scrivi` non lascia nessuna voce nel registro degli accessi, e quello che si vede deve stare nel registro. Per lo stesso motivo la voce di una
  scrittura delle linee dice le classi mostrate, come quella dell'anteprima (prima diceva sempre "nessuna"): `elenco::scrivi` e `accesso::cambia` le
  ricevono dal comando. (La parte sui rifiuti e' superata dal K-046, qui sotto: un rifiuto lascia la sua voce e segue le opzioni.)
- 2026-12-27 - K-045 - **I turni non cambiano da soli, e il consiglio e' "aggiungi", mai "sostituisci"** (mandato; P9): la corsa di prima serve ai
  giorni prima del cambio. L'uscita dice in quale turno, e prima o dopo quale corsa, perche' gli elementi di un turno vanno in ordine di orario. Se il
  turno fa un pezzo, l'ora e' quella del suo passaggio nella corsa nuova, mai del primo passaggio nello stesso luogo; se non si riconosce con certezza
  (le fermate non sono piu' le stesse e il luogo c'e' piu' volte, o non c'e' piu') l'uscita lo dice, senza un'ora (correzioni dell'arbitro, punto 3).
- 2026-12-27 - K-045 - **Il tipo del servizio non si ricava mai dal registro** (mandato; K-017): che un servizio di linee.json sia di linea lo capisce
  chiunque legga il file (docs/sicurezza.md), ma il programma lo tratta come non noto per chi non ha il permesso, come per ogni altro servizio.
- 2026-12-28 - K-046 - **La voce del registro degli accessi dice le classi mostrate in tutti i comandi che scrivono** (mandato, punto 0a): le classi non
  hanno piu' un valore di base in `elenco::scrivi` e `accesso::cambia`, quindi un comando che non le dice non si compila. La voce dice le classi chieste
  con `--includi-dati-*` (`accesso::classi_chieste`), le stesse in anteprima e con `--scrivi`: puo' dirne una che in quel caso non c'era, mai meno di
  quello che si e' visto. Chi non mostra mai niente (i comandi della cassaforte, `sblocco`, `togli-scheda`) scrive `accesso::kNessunaClasse`. Una prova
  per comando (tests/test_registro_comandi.cpp), e una che si ferma se un comando nuovo con `--scrivi` non ha la sua.
- 2026-12-28 - K-046 - **Un rifiuto lascia la sua voce** (risposta dell'arbitro, D1 = C; cambia la regola del K-045 e quella del mandato, punto 0b): un
  comando con `--scrivi` che si ferma dopo aver aperto la cassaforte scrive prima la voce nel registro degli accessi, poi dice l'errore. Perche': i
  documenti dicono che ogni apertura scrive una voce, e un rifiuto apriva, decifrava e non scriveva niente; un elenco dei messaggi da correggere si
  puo' sbagliare, la voce no; e chi prova a indovinare un dato con dei rifiuti ("niente cambia") adesso lascia traccia. Un punto solo,
  `accesso::cambia`, per tutti i comandi, la cassaforte e le linee comprese, e per un errore di qualunque tipo (`kzero cancella` rifiutato passa di li'
  anche lui). La nota ha solo il codice dell'errore, mai il messaggio: il registro lo legge ogni utente. La voce si cifra con la chiave di prima, presa
  prima del cambiamento: la cassaforte in memoria puo' essere rimasta a meta'.
- 2026-12-28 - K-046 - **Una regola sola per i messaggi dei rifiuti** (D1 b e c; src/api/rifiuti.hpp): un dato protetto della cassaforte si dice solo con
  l'opzione della sua classe, in anteprima e con `--scrivi`, linee comprese; se no la frase senza il dato, con l'opzione e il comando per vederlo.
  Undici messaggi (eccezioni alla consegna, deroghe, documento di un punto, accompagnatore, numero dei disabili, omonimo dell'elenco). Quello che
  l'utente ha scritto nell'ingresso di quel comando si puo' dire.
- 2026-12-28 - K-046 - **`togli-scheda` e `nuova-scheda-ditta` senza `--includi-dati-*`** (D2 = A): non mostrano mai dati protetti, e un'opzione che non
  fa niente promette il falso. Se un giorno ne mostreranno, l'opzione torna con quel mandato.
- 2026-12-28 - K-046 - **I cambi temporanei stanno nella corsa di linea, non in una versione nuova** (mandato, punto 1; proposte P1-P4): deviazioni (di una
  versione), interruzioni e date aggiunte (della corsa) in linee.json versione 2. La versione non si taglia e il codice della sua corsa non cambia: i turni
  restano com'erano, e finito il cambio si torna da soli al percorso normale. I giorni veri di una deviazione si ricavano dal periodo della versione e non si
  riscrivono: cosi' annullare la fine di una linea la rimette com'era senza nessuna traccia.
- 2026-12-28 - K-046 - **Una regola sola per il giorno** (P3): cosa fa la corsa un giorno lo dice `LineDays` nel nucleo; i conti dei comandi, l'elenco, i
  rifiuti e gli elementi passano da li'. Una prova confronta la regola con i calendari scritti nei file, ogni giorno, su 60 registri. Interruzioni in tutti i
  calendari della corsa (scritta solo in quello della deviazione farebbe tornare la corsa di prima proprio quel giorno); una data aggiunta in uno solo (vince su
  `toglie`: nel calendario sbagliato la corsa girerebbe due volte).
- 2026-12-28 - K-046 - **Due deviazioni non prendono mai lo stesso giorno, anche se la corsa quel giorno non gira** (D4 = A): una data aggiunta non e' mai
  ambigua e un cambio del calendario di base non crea doppi. Il prezzo: per il mercato del giovedi' durante dei lavori, i giorni si scrivono anche nella
  deviazione dei lavori. Il confronto e' fino alla fine che la versione riavrebbe, se l'ha tagliata la fine di una linea.
- 2026-12-28 - K-046 - **Quello che e' scritto a mano in un calendario del registro non si perde in silenzio** (D3 = A; difetto del K-045: una sospensione per neve
  scritta a mano spariva con "cambia", e quella di prima restava fuori periodo). Si guarda giorno per giorno: ci si ferma solo se in un giorno la corsa farebbe altro
  da quello che dice il file oggi. Due corse lo stesso giorno, scritte a mano, sono un errore, non una scelta: togliendone una non ci si ferma.
- 2026-12-28 - K-046 - **Un cambio temporaneo si aggiunge nel turno, mai al posto della corsa della versione** (mandato, punto 2): quella serve agli altri giorni.
  Un'interruzione non tocca i turni: quei giorni la corsa non c'e'. Il programma dice cosa fare, non lo fa (il comando per i turni e' il K-047).
- 2026-12-28 - K-046 - **Un'interruzione si riconosce dal suo primo giorno** e un comando su un gruppo (corse, linee, lotto) scrive tutte le corse o nessuna. Una corsa gia'
  ferma in tutti quei giorni si salta e si dice (S5): non riceve la seconda interruzione, e se la prima finisce la seconda va scritta. Correggere, chiudere o togliere
  un gruppo di interruzioni diverse si rifiuta (P5): il programma non sceglie quale.
- 2026-12-28 - K-046 - **Le uscite `linea` ed `elenco_linee` alla versione 2** (P6, P7): `giornate_cambiate` accanto alle tolte e alle passate; nell'elenco le giornate
  sono quelle in cui la corsa gira davvero, con a parte quelle interrotte. Un'idea non fatta: alla correzione delle linee di una versione con una linea sola, sistemare da
  solo i pezzi delle deviazioni (D6).
- 2026-12-28 - K-046 - **Quello che e' aperto si dice con un avviso finche' non lo si chiude** (K-CTR-255, mandato, punto 3): il programma non usa l'orologio, quindi non sa se una
  deviazione o un'interruzione senza la fine e' finita davvero. Dice da quando e fin dove vale adesso; chiuderla la chiude una persona.
- 2026-12-28 - K-046 - **K-CTR-254 dice solo quello che nessun comando puo' scrivere** (mandato, punto 3; D5 = A): cosi' dopo un comando riuscito `kzero controlla` non ha mai un
  errore nuovo del registro. Quello che nasce da solo (l'`al` di una deviazione dopo la fine di una linea, una data rimasta senza versione) non e' un errore.
- 2026-12-29 - K-046 - **"Togli" una versione non porta mai via un cambio temporaneo** (correzioni dell'arbitro, E1): con `--versione` si rifiuta se la versione ha
  delle deviazioni, anche se e' l'unica della corsa; se e' l'unica anche con le interruzioni e le date aggiunte, che sparirebbero con la corsa. Li toglie tutti solo
  chi toglie la corsa o la linea intera, e lo chiede apposta. Prima, con l'unica versione, il comando toglieva tutto e lo diceva soltanto.
- 2026-12-29 - K-046 - **Il consiglio di un rifiuto e' una strada che arriva in fondo** (correzioni dell'arbitro, M2): per i giorni in cui nel file la corsa fa un altro
  percorso i passi li calcola il nucleo (`line_deviation_steps`), con le date e nell'ordine in cui i comandi riescono, guardando il registro com'e' dopo il comando
  rifiutato; le prove leggono i comandi dal messaggio, li eseguono e confrontano ogni giorno con il file. Il programma continua a non correggere niente da solo.
- 2026-12-29 - K-046 - **Un giorno scritto nel registro con lo stesso percorso che ha nel file non e' perso** (correzioni, M2; accettata dall'arbitro: e' la regola di D3): se il comando
  mette una deviazione in un giorno in cui il file, a mano, fa gia' quel percorso, non ci si ferma, anche se fino alla riscrittura dell'altro calendario la corsa risulta due volte. Se
  no, con tutti e due i calendari scritti a mano, il consiglio del rifiuto si sarebbe rifiutato da solo. Il caso vicino, lo stesso giorno con un percorso **diverso**, si ferma come prima
  (`LineeTemporaneiComandi.UnGiornoAManoSiScriveSoloConIlSuoPercorso`, con il suo sabotaggio).
- 2026-12-29 - K-046 - **Le giornate contate seguono il registro, e quando il file diceva gia' un'altra cosa lo si dice** (correzioni dell'arbitro, E2): la corsa che nel file girava
  due volte, quella gia' ferma, quella che girava gia'. "Fa lo stesso di prima" solo quando e' vero.
- 2026-12-29 - K-046 - **La fine vera di una deviazione che si sposta si dice in un punto solo** (`fine_spostata`; correzioni dell'arbitro, E3): si confrontano i giorni veri prima e dopo,
  per tutti i comandi; la deviazione che il comando sta scrivendo ha gia' la sua riga.
- 2026-12-29 - K-047 - **Un comando chiede conto solo dei giorni a mano che lo riguardano** (mandato, punto 0; D5 = A): `interrompi-corse` e `aggiungi-date-corsa` servono proprio a
  portare nel registro una scritta alla volta, quindi le altre restano nel file com'erano, e lo si dice: prima, con un giorno tolto e uno aggiunto nello stesso calendario, si
  rifiutavano a vicenda. "Lo riguarda" lo dice il registro (`LineDays` prima e dopo), non un elenco di casi. Gli altri comandi si fermano come prima. Un giorno che il comando
  stesso decide (la versione che non arriva piu' li', l'interruzione che lo copre) non e' perso. Una data fuori da ogni versione resta per ogni comando: era un vicolo cieco.
- 2026-12-29 - K-047 - **Una scritta senza effetto non ne prende uno dopo** (trovato dalla prova a caso): un giorno tolto alla versione mentre lo faceva la deviazione fermava la corsa
  quando la deviazione si accorciava, in silenzio. Dove il file e il registro dicevano la stessa cosa, la dicono anche dopo il comando.
- 2026-12-29 - K-047 - **I passi: prima le interruzioni e le date, poi le deviazioni** (nel K-046 era il contrario): adesso le prime due lasciano nel file il resto, quindi vanno sempre bene.
  La prova a caso (`LineeAMano.IConsigliArrivanoSempreInFondo1`...) scrive a mano dei giorni a caso, esegue i comandi del messaggio e confronta ogni giorno con il file.
- 2026-12-29 - K-047 - **Un turno e' un codice per tutta la vita, con delle versioni; una versione ha un contenuto e un elenco di periodi** (D1 = A). Con un periodo solo, "il martedi' un altro
  mezzo fino a marzo" faceva tre copie dello stesso contenuto, e una correzione ne sistemava una sola. Le versioni stanno in turni.json, senza un registro a parte: un turno, a differenza di
  una linea, non fa elementi in altri file.
- 2026-12-29 - K-047 - **La chiusura di un turno non taglia le versioni** (P1): si ricava ogni volta, e toglierla rimette tutto com'era senza ricordare niente. Si chiama `chiusura` perche'
  `fine` e' gia' il luogo dove il turno finisce.
- 2026-12-29 - K-047 - **Un turno di turni.json versione 1 da' le stesse uscite di prima** (punto 1d): anche nei consigli delle linee, che per un turno con una versione sola senza date
  non guardano il calendario, come prima. La giornata non dice il numero della versione: lo dice `kzero turni --data` (P8).
- 2026-12-29 - K-047 - **"Cambia" prende giorni a una versione sola, e se ne valgono piu' d'una si ferma** (D2 = A, P4): con le versioni di un giorno solo della settimana e' facile cambiarne una
  per sbaglio. Il rifiuto da' il comando pronto per ognuna.
- 2026-12-29 - K-047 - **Gli errori tra turni si possono scrivere, ma solo chiedendolo** (P5): `--accetta-errori`. Spostare il punto di cambio di una corsa divisa non ha un ordine senza errori, e
  un'opzione che vale anche per gli errori dentro il turno sarebbe un modo di scrivere un turno sbagliato: per quelli non vale mai, ne' per un'assegnazione che resterebbe senza turno.
- 2026-12-29 - K-047 - **Il codice del turno lo sceglie chi scrive, e non si riusa mai** (D3 = A): e' quello che si scrive a mano nelle rotazioni. `codici_visti` ricorda anche i turni tolti a mano dal
  file. Limite: un turno scritto e tolto a mano tra due comandi non si vede.
- 2026-12-29 - K-047 - **I km che non si sanno si contano, non si sommano**: un viaggio a vuoto senza km scritti non e' 0. La giornata (K-008) lo conta ancora 0, come prima: cambiarlo e' un'altra
  uscita (P8).
- 2026-12-29 - K-047 - **K-CTR-256 segue il mezzo, non la persona** (decisione del supervisore: avviso sempre). A piedi il mezzo resta dov'e'. Con il mezzo in piu' turni la catena passa dall'uno
  all'altro: se no ogni cambio dell'autista lungo la corsa darebbe due avvisi falsi. Si usano la persona e il mezzo previsti: chi fa davvero il turno puo' dipendere dal tipo di servizio (K-014).
- 2026-12-29 - K-047 - **"Lo stesso posto" e' un numero dell'azienda, mai del programma** (D4 = A), al massimo 500 metri, e spegne solo l'avviso. Un luogo privato non e' mai lo stesso posto di un
  altro, e la distanza non si dice: tutte e due le cose direbbero dov'e' la casa.
- 2026-12-30 - K-047 - **Il sanitizer in otto parti invece di sei** (correzioni dell'arbitro, S1): la parte piu' lunga era arrivata a 75 minuti e a 90 il lavoro si ferma, con main bloccato.
  Cambia solo dove gira una prova: stessa divisione (tests/strumenti/parti_delle_prove.py), stesse opzioni, stesso lavoro finale "sanitizer" che controlla che le parti insieme abbiano fatto tutte
  le prove. Il limite di 90 minuti non si alza: e' il segnale che le prove sono cresciute.
- 2026-12-30 - K-047 - **Annullare la fine di un turno si puo' sempre** (correzioni dell'arbitro, E1): i giorni dopo la fine sono ancora di qualcuno, anche se non si vedono. "Cambia" in un periodo senza
  turno toglie dai suoi giorni solo quelli dalla fine in poi (prima toglieva il periodo intero dell'altra versione, e poteva non restare niente: un errore interno). E nessun comando scrive un giorno
  di due versioni, nemmeno nascosto dalla fine: se no il rifiuto arriverebbe a chi la annulla, che non c'entra.
- 2026-12-30 - K-047 - **Il consiglio per il mezzo in due posti guarda da dove il mezzo arriva, giorno per giorno** (E2): un'assegnazione del singolo giorno vince sul turno, quindi cambiare il turno non
  serve; il mezzo abituale si dice, senza dire di chi; con la stessa corsa nei due turni vale solo il consiglio di K-CTR-062. Una prova per caso segue il consiglio fino in fondo.
- 2026-12-30 - K-047 - **Un giorno di due versioni: il comando dice di chi e', e propone solo strade provate** (M1). "Il file e' stato cambiato a mano" resta in `kzero controlla`: nessun comando lo scrive.
  Le strade (i giorni della settimana, la versione da togliere prima) si provano sul turno prima di scriverle nel messaggio: una che non va in fondo non si propone.
- 2026-12-31 - K-048 - **La corsa annullata e' del nucleo, non del registro** (P7): `CancelledTrips` confronta giorno per giorno la regola del registro (`LineDays`) con i calendari del file. Se nel file gira anche
  una sola versione o deviazione, la corsa si fa: nel dubbio si parte. Se nel file non gira nessuna e il registro direbbe di si', e' "fermata a mano" e si vede come le altre (D4).
- 2026-12-31 - K-048 - **Una cosa annullata non fa mai nascere un errore e non toglie mai al turno la persona o il mezzo** (D3 = A): una regola sola, al posto di quattro controlli trattati uno per uno. I controlli
  guardano le cose vere; quello che succederebbe se la corsa tornasse e' un avviso (K-CTR-259).
- 2026-12-31 - K-048 - **Un turno occupa la persona e il mezzo per pezzi** (D1 = A): prima contava dal primo all'ultimo elemento, e una corsa annullata in mezzo al turno continuava a bloccare le cose vere. Il buco
  va dalla fine della cosa vera prima all'inizio di quella dopo. Un turno senza corse annullate resta un pezzo solo: uscite identiche a prima.
- 2026-12-31 - K-048 - **L'orario "dopo" e' un calcolo del giorno, e vale solo se e' certo**: il luogo torna, la persona e il mezzo ci sono (guardando gli altri turni sia all'ora solita sia a quella spostata, cosi'
  due turni con "dopo" non dipendono dall'ordine). Se no vale l'ora solita, e si dice perche'. Il controllo del luogo vale anche quando prima delle corse annullate non resta niente di vero: se no il turno
  comincerebbe alla stazione con il mezzo in rimessa.
- 2026-12-31 - K-048 - **Una lista di passi sola per tutto il comando** (correzione C4 dell'arbitro): gli allarmi sono uno per corsa, i passi stanno insieme e ognuno c'e' una volta. Due allarmi con lo stesso
  passo, o due comandi di fila sullo stesso turno e gli stessi giorni, si rifiutavano (K-ERR-079): `turno_giorni::cambia` riceve le righe giorno per giorno e sa quando un comando prenderebbe tutti i giorni che
  restano a una versione. **Dare la corsa a un altro turno non sempre si puo'**: un turno che ha solo lei non puo' restare vuoto (kzero lo rifiuta), e uno che ha altro prima e dopo terrebbe ancora il mezzo o la
  persona per tutto il tempo (un turno senza corse annullate li occupa dalla prima all'ultima cosa). Li' il passo e' un altro mezzo, o un'altra persona, per quel turno. Le prove eseguono i passi come sono scritti,
  anche su casi fatti a caso (tests/test_passi.cpp).
- 2026-12-31 - K-048 - **Un giorno passato non prende l'allarme** (C2): prima di `--data` la corsa era davvero annullata, e nessuno la deve piu' fare. Un allarme gia' scritto invece resta: quella si doveva fare.
- 2026-12-31 - K-048 - **Il motivo di un turno che non si puo' fare lo decide una regola sola** (C3; K-014): i testi di `kzero giornata` stanno in src/api/motivi_turni.hpp e li usa anche la corsa che torna; gli altri
  problemi passano dal catalogo e da `problemi_mostrati`. Dire "assente" con i soli dati personali direbbe, quando tace, che la causa e' il tipo di servizio.
- 2026-12-31 - K-048 - **"Dopo" non sposta una riserva o una reperibilita'** (C1): la stessa regola di "viene lo stesso" (`Planner::on_reserve`). Spostata, nessuno risponderebbe alla sua ora.
- 2026-12-31 - K-048 - **Da ristampare: conta quello che si legge, non la scelta scritta** (M3): il confronto usa le righe del foglio com'e' scritto da `kzero giornata`.
- 2026-12-31 - K-048 - **Un comando pronto vale per tutti i giorni di cui parla** (`turno_giorni::cambia`): un comando per periodo, una versione alla volta; se sono tutti i giorni della versione e' una
  correzione. Un giorno in cui il turno non fa niente non spezza il periodo, tranne quando il comando aggiunge un'attivita'.
- 2026-12-31 - K-048 - **Senza i dati personali l'orario non si sposta** (trovato rileggendo le uscite): chi non puo' aprire le assenze leggerebbe "comincia alle 07:00" anche quando un'assenza lo impedisce. Nel
  dubbio vale l'ora solita (`Package::personal_known`).
- 2026-12-31 - K-048 - **"Senza corse" e' una terza scelta** (supervisore), separata dalle altre due: con una corsa sola "dopo" farebbe venire l'autista per dieci minuti. Una riserva o una reperibilita' che resta, o
  due interruzioni diverse, lo fanno venire comunque: nel dubbio si presenta.
- 2026-12-31 - K-048 - **Senza una conferma scritta non si dice mai NON SI FA** (D4, supervisore): la corsa conta come annullata (km zero, nessun posto bloccato), ma chi la fa si presenta comunque, qualunque sia la
  scelta dell'azienda.
- 2026-12-31 - K-048 - **La conferma nuova si chiede guardando il periodo scritto** (P3), non i giorni in cui la corsa gira: un `dal` prima, un `al` piu' lontano, aperta. Ridare giorni non chiede niente.
- 2026-12-31 - K-048 - **Una corsa che torna non si rifiuta piu' tutta per un giorno occupato** (risposte, sezione 3): torna quello che e' libero, il resto resta annullato con l'allarme scritto nel registro. L'allarme
  sta nei dati, non solo nell'uscita del comando: se no si perderebbe, e il foglio direbbe ancora NON SI FA. Quale giorno trattenere si decide provando: si rimette una corsa alla volta (giorno, ora, codice) e si
  guardano gli errori nei dati dei turni di quel giorno, di quello prima e di quello dopo. Cosi' il giorno trattenuto e' quello della corsa, non quello dell'errore.
- 2026-12-31 - K-048 - **Gli errori sugli orari di lavoro non trattengono una corsa**: non fermano niente nemmeno negli altri comandi, e una corsa da fare si fa.
- 2026-12-31 - K-048 - **"Preavviso", non "avviso"** (P1): "avviso" nel programma sono gia' i problemi K-CTR. Resta scritta la scelta com'e' stata fatta (D6 = A), non l'elenco delle corse di quel momento: una versione
  o una corsa scritta dopo e' compresa. Per questo una corsa fatta da una scheda si indica con la scheda.
- 2026-12-31 - K-048 - **Una funzione sola dice che cosa ristampare** (src/api/ristampa.hpp; D7 = A): confronta quello che `kzero giornata` mostrerebbe del turno prima e dopo, tranne chi lo fa, il calendario e
  quante giornate ha. Guarda per intero solo i giorni in cui un turno toccato cambia: su 1.200 turni non aggiunge tempo misurabile.
- 2026-12-31 - K-048 - **I codici K-ERR-081 e 082 per i preavvisi; per quelli scritti male a mano i controlli che ci sono** (K-CTR-009, 010, 012; P10).
- 2027-01-01 - K-049 - **I turni seguono le linee** (supervisore): chi fa una corsa la fa ancora quando la corsa cambia, con la stessa conferma. Al posto della decisione del K-045 "i turni non cambiano da soli, e il consiglio e' aggiungi"; resta il suo
  principio: si vede prima, si scrive solo con `--scrivi`, e ogni scelta scritta da una persona vince.
- 2027-01-01 - K-049 - **Nella stessa versione del turno, con le condizioni, e non una versione nuova**: le date le tiene solo la linea. Con una versione del turno per ogni deviazione, accorciarla o toglierla lascerebbe il
  turno sbagliato. Il prezzo: un turno accumula una corsa per ogni versione o deviazione (DIARIO.md, limiti).
- 2027-01-01 - K-049 - **Di quale corsa e' il giorno** (D1, D2 = A): quella che gira nel file; se non ne gira nessuna, quella che girerebbe per il registro. Un giorno annullato resta della sua corsa (il turno la riprende quando
  torna), un sabato non e' di nessuna (la presa non si sposta). Corsa, `serve_a` e condizioni leggono la stessa regola.
- 2027-01-01 - K-049 - **Come si riconosce un errore nato dai turni** (D4, supervisore; cambia in parte la D1 del K-045, che fermava solo "correggi" e "togli"): dal codice del controllo, non dal confronto. Lo sono i controlli sui turni (K-CTR-054 ... 087 e dal 256 in poi) esclusi quelli sugli
  orari di lavoro: un comando delle linee non scrive turni con quegli errori, e dice la strada ("non la fa" c'e' sempre, tranne in una correzione della corsa di sempre). Ogni altro errore nuovo segue la regola del K-045.
  Nel dubbio ci si ferma. Un turno scoperto non e' un errore: la linea si scrive, e le prime righe dicono che la corsa si deve fare e nessuno la fa.
- 2027-01-01 - K-049 - **Una corsa di sempre non finisce in due turni, e non resta scoperta** (D3 = A): se l'altro turno ce l'ha solo in una parte dei giorni ci si ferma, con il comando per i giorni che restano.
- 2027-01-01 - K-049 - **Ci si ferma e si propone, non si sposta da soli** (supervisore): la proposta usa solo durate gia' scritte e si scrive con "turni: come proposto". Prima di proporla il programma la prova con tutti i
  controlli: una proposta che farebbe nascere un errore (un altro turno della stessa persona) non si fa, e si dice perche'.
- 2027-01-01 - K-049 - **Il luogo ai capi del turno lo guarda solo K-CTR-256**: dove il mezzo e' all'inizio e alla fine dipende dagli altri turni che lo usano quel giorno. Dentro il turno lo guarda anche il comando, per dare la
  riga con il viaggio da completare.
- 2027-01-01 - K-049 - **"Prima" e' quello che la corsa ha fatto davvero** (D8): una correzione lascia nel registro le fermate dell'ultimo giorno in cui ha girato. Dalle versioni da sole, dopo una correzione, non si saprebbe piu'.
- 2027-01-01 - K-049 - **In cima al turno una corsa che non si fa non porta il segno**: "DEVIATA" da solo farebbe credere che si fa. Accanto a lei c'e', dopo NON SI FA (S13).
- 2027-01-02 - K-049 - **Dopo una correzione il foglio dice anche "TURNO CAMBIATO dal"** (arbitro, C3; prima diceva solo ORARIO NUOVO, S11). Chi arriva alla solita ora arriverebbe tardi. Le ore di prima stanno nella traccia della
  correzione del turno, perche' nel turno non ci sono piu'; sono quelle che ha fatto davvero. `kzero correggi-turno` invece vuol dire "era scritto male": le ore corrette cosi' sono quelle vere anche per i giorni passati.
- 2027-01-02 - K-049 - **Una strada si da' solo se arriva in fondo** (arbitro, C1): ogni rifiuto dei turni che seguono da' il comando o la riga intera, e una prova la esegue come e' scritta.
- 2027-01-01 - K-049 - **Il segno non fa ristampare**: cambia da solo con i giorni che passano. Il foglio si rifa' quando cambia quello che il turno fa quel giorno.
