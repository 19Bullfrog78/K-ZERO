# Sicurezza e protezione dei dati in K-Zero

K-Zero trattera' dati di minori e dati sulla salute (persone con disabilita'), cioe' dati "particolari" (GDPR art. 9).
Il supervisore, 12/10 e 18/10: "il software dev'essere blindato"; "creare un software fallace dal punto di vista privacy e
sicurezza, trattando dati sensibili, e' un suicidio". Questo documento dice cosa protegge K-Zero, da chi, con quali
misure, quali rischi restano e cosa fare se qualcosa va storto.

**Non e' un parere legale.** Le conclusioni legali (chi e' titolare, chi responsabile, se serve la valutazione
d'impatto, i tempi di una notifica) le conferma il responsabile della protezione dei dati (RPD, in inglese DPO) del
titolare dei dati: per la Provincia autonoma di Trento **idprivacy@provincia.tn.it**. Riferimenti: GDPR artt. 5
(principi), 9 (dati particolari), 25 (protezione fin dalla progettazione e per impostazione predefinita), 28
(responsabile del trattamento), 32 (sicurezza), 33 (violazioni; c. 2: il responsabile informa il titolare senza
ingiustificato ritardo), 35 (valutazione d'impatto); Linee guida EDPB 4/2019 sulla protezione dei dati fin dalla
progettazione e per impostazione predefinita.

**Il caso piu' stretto.** Il titolare dei dati degli alunni e' con ogni probabilita' la Provincia; le aziende li
ricevono dal consorzio senza un accordo scritto noto. K-Zero quindi si progetta per il caso piu' stretto: **nessun dato
personale esce dal PC** di chi pianifica. Il programma lo potra' usare chiunque, anche in aziende con piu' persone.

## 1. Cosa tratta K-Zero, dove e perche' (base per la valutazione d'impatto, art. 35)

La valutazione d'impatto la fa il titolare; questa sezione gli da' i fatti sul programma.

| Domanda | Risposta |
|---|---|
| Perche' (finalita') | Pianificare il trasporto: servizi di linea, scolastici, per disabili, NCC (noleggio con conducente), promiscui; turni di autisti e assistenti; mezzi. |
| Quali dati | Comuni: fermate pubbliche, scuole e centri, orari, calendari, mezzi, contratti, regolamenti, conteggi. Personali: dei passeggeri nome, casa, punto porta a porta, motivi scritti a mano (solo nel livello "completo"); di autisti e assistenti nome, casa, ruoli, rapporto e ore, disponibilita', abilitazioni, autorizzazioni, competenze, preferenze, assenze (tipo e giorni, mai la causa); dal K-011 anche contratto collettivo, ore previste e massime, scelte sugli orari e chiave del rientro della persona, giornate a chiamata, e quale legge sugli orari vale per la persona quando dipende dal rapporto o dal contratto collettivo. Particolari (salute): esigenze dei passeggeri (carrozzina, ausili piegati, assistente necessario), tipo "disabili" di servizi e gruppi, conteggi di carrozzine e ausili, competenze richieste da un servizio o da un turno; dal K-011 anche il tipo di servizio come motivo di un avviso sugli orari ("c'e' un motivo riservato"). Elenco completo, campo per campo: [formato-dati.md](formato-dati.md). |
| Di chi | Alunni (minori), persone con disabilita' e loro accompagnatori, autisti e assistenti delle aziende. |
| Quali dati mai | Codice fiscale, telefoni, mail, data di nascita, idoneita' medica, cause delle assenze: il formato non ha campi per scriverli (un campo cosi' aggiunto a mano e' un errore). |
| Quanto | Il minimo: il livello "solo numeri" (consigliato) ha solo conteggi per fermata, niente nomi, case, porta a porta, motivi. |
| Dove | Solo nella cartella del pacchetto, sul PC di chi pianifica. Dal K-010 i dati veri stanno cosi': i **file normali** hanno solo i dati comuni; tutti i valori personali e particolari stanno nella **cassaforte** (`cassaforte.kzc`), cifrata; accanto c'e' il **registro degli accessi** (`registro.kzr`), cifrato. Il programma non usa la rete e non scrive file senza `--scrivi` (sola eccezione: la voce del registro a ogni apertura). |
| Chi li vede | Solo gli **utenti della cassaforte**, ognuno con la sua password e i suoi permessi (dati personali, dati particolari, o tutti e due); ognuno decifra solo le classi dei suoi permessi. Le uscite di base non contengono dati personali ne' particolari (sezione 3). |
| Per quanto | Fino alla **data di conservazione** scelta da chi chiude il pacchetto (si puo' cambiare): passata, ogni apertura lo ricorda; `kzero cancella` distrugge la cassaforte e il registro. Il registro dura quanto la cassaforte. |
| Chi decide | Titolare dei dati degli alunni: con ogni probabilita' la Provincia (da confermare con il suo RPD). L'azienda che pianifica per conto del committente e' responsabile del trattamento (art. 28) per quei dati, e titolare dei dati dei propri dipendenti. |
| Chi ha aperto | Il registro degli accessi: ogni apertura e ogni azione (utente, data e ora, comando, classi aperte e mostrate, mai i dati); lo legge ogni utente con `kzero registro`. |

`kzero controlla <cartella>` dice in ogni momento quali dati contiene un pacchetto: il livello e quanti valori
personali e particolari ci sono (file per file con `--includi-dati-personali`); `kzero cassaforte <cartella>` dice quanti
valori ci sono nella cassaforte, chi sono gli utenti e con quali permessi, fino a quando si conservano i dati.

## 2. Da cosa protegge, e da chi

| Chi o cosa | Cosa fa K-Zero oggi | Cosa resta |
|---|---|---|
| **Chi usa lo stesso PC** (un collega, un familiare) | Senza una password della cassaforte vede solo i file normali, con i dati comuni; ogni apertura chiede utente e password e va nel registro. | I file normali (dati comuni, nomi liberi: sezione 4); il PC acceso con il programma aperto; un programma malevolo che legge la tastiera o la memoria. |
| **Un PC o una chiavetta persi o rubati** | La cassaforte e' cifrata (XChaCha20-Poly1305) con chiavi chiuse dalle password (Argon2id, 256 MiB e 3 passaggi: ogni tentativo costa tempo e memoria). | Una password debole si puo' indovinare provando su una copia; le copie in chiaro (la cartella prima della chiusura, le uscite in chiaro) se non sono state cancellate: serve anche la cifratura del disco (sezione 5). |
| **Un utente con meno permessi** (es. solo i dati personali) | Non riceve mai la chiave dei dati particolari, nemmeno quando le chiavi si rifanno; non puo' dare a se' o ad altri permessi che non ha, neanche cambiando il file con un altro programma (sezione 3); i parametri `--includi-dati-*` oltre i permessi sono un errore. | Puo' copiare fuori i dati che legge: e' il suo permesso. |
| **Un utente tolto** | Le chiavi dei dati che aveva si rifanno e i dati si ricifrano: non apre la versione nuova, e il registro si ricifra. | Le copie vecchie che ha tenuto restano leggibili con la sua password di allora; una copia vecchia rimessa al posto di quella nuova non si scopre (sezione 4). |
| **Chi cambia i file della cassaforte con un altro programma** | Intestazione autenticata con una chiave che hanno solo gli utenti, elenchi dei permessi autenticati con le chiavi dei dati: un utente aggiunto da fuori, una chiave pubblica sostituita, un permesso alzato, un parametro abbassato si scoprono e niente si apre (K-ERR-028). Il registro e' a catena e legato alla cassaforte. | Chi ha le chiavi e sa programmare puo' riscrivere il registro (sezione 4). |
| **Un file di dati preparato apposta**, o rovinato | Lettura blindata, limiti di buon senso, controllo con gli schemi, file malformati rifiutati senza blocchi; cassaforte e registro con limiti su ogni lunghezza, parametri assurdi rifiutati prima di calcolare; provato con i sanitizer e con il fuzzing a ogni proposta; protezioni del compilatore (sezione 3). | Rischi residui in sezione 4. |
| **Un assistente AI che legge le uscite** (spesso su server esterni) | Di base le uscite non contengono dati personali (al loro posto il codice) ne' particolari ("riservato"), nemmeno nei messaggi, nelle posizioni o nel solo fatto che ci sia un problema sulla salute (sezione 3). Un assistente AI e' solo un aiuto facoltativo. | Con `--includi-dati-personali` o `--includi-dati-particolari` l'uscita contiene quei dati: non va data a un assistente AI. |
| **Uno sbaglio di chi scrive i dati** | I controlli K-CTR (docs/controlli.md): es. un pacchetto "solo numeri" con dei nomi e' un errore (K-CTR-019); dati personali in chiaro in un pacchetto che non dice "dati inventati" sono un avviso a ogni lettura (K-CTR-096). | I nomi liberi (servizi, corse, turni, note, codici) possono rivelare un dato sulla salute: sezione 5. |
| **La rete** | Nessun comando usa la rete; due prove lo controllano (sezione 3). | Il futuro adattatore delle distanze (es. Google Maps) sara' l'unica eccezione: un programma separato, acceso con un parametro esplicito, che manda fuori solo coordinate (mai nomi o altri dati delle persone), con un suo mandato. |
| **Chi legge il deposito pubblico** (chiunque, dal 5/11/2026) | Nel deposito solo codice, documenti e dati inventati o pubblici: nessun dato vero, nemmeno cifrato (CLAUDE.md, Confini); reti: .gitignore, la prova `deposito`, il controllo GitHub di titolo, descrizione e commit delle proposte e, dal K-016, le proposte obbligatorie anche per i documenti (sezione 3). | La storia prima del 5/11 contiene i nomi tolti dal K-015; le reti non riconoscono un pacchetto vero (sezione 4). |
| **Un componente esterno compromesso** | Poche librerie, con versione e impronta fissate (libsodium anche con la firma dell'autore verificata); elenco dei componenti in un formato standard (sezione 3). | Le librerie del sistema (libreria C e C++ del compilatore) non sono nell'elenco. |

## 3. Le misure di oggi

**Classi dei dati e livelli** ([formato-dati.md](formato-dati.md)). Ogni campo dei file e' marcato nel suo schema come
comune, personale o particolare; il pacchetto dichiara il livello "solo numeri" o "completo". Un campo senza marcatura
vale come particolare, per prudenza; una prova controlla che tutti i campi siano marcati.

**Filtri delle uscite**, uguali per testo e JSON e per tutti i comandi: di base un dato personale diventa il codice
dell'elemento, un dato particolare diventa "riservato"; si vedono solo con `--includi-dati-personali` e
`--includi-dati-particolari`. Dal K-009 ([controlli.md](controlli.md), "Dati personali e particolari nei problemi"):
- ogni controllo dichiara cosa rivela in se'; un problema che rivela un dato sulla salute di base non si elenca (niente
  codice ne' posizione): una riga sola dice quanti errori e avvisi sono, e contano lo stesso;
- la posizione di un problema non entra mai in un dato personale o particolare: si ferma all'elemento comune piu'
  vicino; un problema su un'assenza indica la persona, non il file delle assenze. Regola ricavata dagli schemi;
- **luoghi sensibili** (es. un centro diurno, segnato da chi scrive i dati): dal K-010 la regola vale per la persona, non
  per il luogo. Il nome, la casa e gli altri dati personali di chi e' legato a un luogo sensibile (chi ci va, chi sale o
  scende li', le case porta a porta toccate da quei giri) valgono come dati particolari **in tutte le uscite**, non solo
  dove compare il centro; il centro si vede sempre. Cosi' la regola regge tra uscite diverse: nessuna lega mai il codice
  della casa al nome senza i dati particolari ([formato-dati.md](formato-dati.md), "Luoghi sensibili"). Nella cassaforte
  quei dati stanno in una sezione a parte che si decifra solo con tutti e due i permessi (personali e particolari): chi
  ne ha uno solo non li puo' decifrare, nemmeno lavorando sul file (aggiunta 1 del K-010). Una regola sola nel codice
  (`LegameSensibile`, src/api/riservatezza.hpp);
- **tipo di servizio** (K-013, K-014): il tipo di un servizio e' un dato particolare, perche' dice chi viaggia (il servizio
  per disabili). Senza i dati particolari non lo lasciano capire ne' le leggi sugli orari che dipendono dal tipo (K-013) ne'
  i requisiti dei turni che dipendono dal tipo (usi dei mezzi, autorizzazione del committente, vincolo di destinazione,
  K-014): i loro problemi si contano soltanto, e di un turno scoperto o senza mezzo si vede il fatto ma non il perche'
  (rischio che resta: sezione 4). Lo controlla una prova per differenza su pacchetti uguali tranne il tipo di un servizio;
- **tipo non noto** (K-017): a chi non puo' aprire i dati particolari il tipo dei servizi e dei gruppi non arriva, e il
  programma non lo inventa (prima diventava "altro", e il piano dei turni applicava i requisiti di "altro": turni senza mezzo
  che non esistevano). Un fatto del piano che dipende dal tipo si valuta per ogni tipo possibile dello schema: uguale per
  tutti = certo, diverso = "non verificato". Il calcolo non legge il tipo in nessun altro modo (ne' dai codici esterni dei
  servizi, ne' dai nomi, ne' dai gruppi, il cui tipo e' anch'esso particolare): cosi' che un turno sia certo o non
  verificato dipende solo dai dati comuni e personali, e non dice niente del tipo. Nella giornata e nei controlli dei turni
  quell'utente vede i risultati certi (con i testi del K-014: il fatto, non il perche') e quanti non sono verificati, mai
  un risultato calcolato su un tipo che non conosce. Il tipo non noto e' un valore che il compilatore obbliga a trattare
  (MaybeKnown): leggerlo come noto e' un errore del programma, mai un risultato. Lo controllano le prove per differenza del
  K-017 (tests/test_unione.cpp);
- gli errori del programma (K-ERR) non nominano mai un file di soli dati personali.

**Cassaforte dei dati personali** (K-010, [cassaforte.md](cassaforte.md)). I dati veri stanno solo nella cassaforte:
- **tutti i valori personali e particolari** del pacchetto, scelti con le classi degli schemi (la stessa regola con cui
  `kzero controlla` li conta), legati al loro elemento con il codice, mai con la posizione: un elemento tolto o cambiato
  dopo la chiusura e' un errore (K-CTR-094), mai un nome sulla persona sbagliata. I file normali restano leggibili, con
  i soli dati comuni; all'apertura i dati si uniscono in memoria;
- **cifratura** con libsodium (XChaCha20-Poly1305, usata come prescrive la sua documentazione: niente cifratura fatta in
  casa); chiavi dalle password con **Argon2id** (256 MiB, 3 passaggi; parametri scritti nel file, rifiutati se abbassati
  o assurdi, prima di calcolare);
- **piu' utenti con permessi**: dati personali, dati particolari o tutti e due; due chiavi dei dati separate e una
  "fessura" per utente con le sole chiavi dei suoi permessi; i dati di chi e' legato a un luogo sensibile con una chiave
  ricavata da tutte e due. Si danno al massimo i permessi che si hanno; togliere un utente rifa' le chiavi e ricifra i
  dati (lo fa chi ha tutti e due i permessi); non si toglie l'ultimo che legge una classe, ne' l'ultimo con tutti i
  permessi;
- **intestazione autenticata**: utenti, chiavi pubbliche, permessi, parametri e versione sono autenticati con una chiave
  che hanno solo gli utenti (rifatta quando si toglie un utente); chi ha i dati particolari e' autenticato anche con la
  chiave dei particolari, chi ha i personali con quella dei personali: un permesso alzato a mano, anche da un utente
  vero, si scopre prima di consegnare una chiave;
- **password**: mai come parametro ne' in una variabile d'ambiente, dal terminale senza eco (la nuova due volte) o
  dall'ingresso standard con `--password-da-ingresso`; regole di NIST SP 800-63B-4 (almeno 15 caratteri, fino a 256,
  qualunque carattere, rifiutate le password comuni e quelle prevedibili); normalizzazione Unicode NFC (stessa password
  su Linux e su Windows). Nessun recupero: un altro utente con i permessi della persona puo' darle una password nuova;
- **permessi nelle uscite**: `--includi-dati-personali` e `--includi-dati-particolari` valgono solo entro i permessi
  (altrimenti errore K-ERR-023). Per chi non puo' aprire una classe, un controllo o un calcolo che ne ha bisogno e'
  **"non verificato"** e il risultato lo dice: mai un risultato fatto su dati mancanti come se fossero completi (una
  prova confronta i risultati dei tre tipi di utente su 375 pacchetti);
- **memoria protetta**: chiavi, password e testo decifrato in memoria bloccata, con pagine di guardia, esclusa dai core
  dump e azzerata appena finito; mentre la cassaforte e' aperta il programma non scrive "core dump" (Linux). Dati
  decifrati mai su disco ne' in file temporanei: l'uscita in chiaro (`kzero esporta`) e' l'unica eccezione, esplicita;
- **cancellazione e conservazione**: data di conservazione scelta alla chiusura (si puo' cambiare); passata, ogni
  apertura lo ricorda (K-CTR-097); `kzero cancella` distrugge prima le fessure con le chiavi, poi i file, e stampa un
  resoconto da conservare.

**Registro degli accessi** (K-010). Ogni apertura e ogni azione scrive una voce (utente, data e ora UTC dall'orologio del
PC, comando, classi aperte e mostrate, una nota senza dati personali); se la voce non si scrive i dati non si aprono. Dal K-046
anche un comando rifiutato dopo l'apertura lascia la sua voce (solo il codice dell'errore), prima di dire il messaggio: chi prova a
indovinare un dato con dei comandi che si fermano lascia traccia. **Rischio che resta**: chi ha i due permessi puo' capire qualcosa dal solo
fatto che il comando e' rifiutato (es. "niente cambia" conferma il valore scritto), anche senza le opzioni; la voce dice che ci ha provato, non
che cosa. Voci
a catena (ognuna contiene l'impronta di quella prima) e la cassaforte ricorda l'ultima voce scritta insieme a lei: una
voce tolta, cambiata o spostata si scopre. Cifrato con una chiave che hanno tutti gli utenti; in un file accanto alla
cassaforte, cosi' un comando che legge non riscrive i dati. Scritture atomiche (file temporaneo, poi sostituzione) e
cartella bloccata durante ogni scrittura: due comandi insieme, anche da due PC su una cartella condivisa che lo permette,
non perdono voci e non rovinano i file (provato).

**Minimizzazione.** Nessun campo per codice fiscale, telefoni, mail, data di nascita, cause delle assenze, idoneita'
medica. Il livello "solo numeri" e' quello consigliato.

**Niente rete, provato.** Una prova legge il programma compilato (Linux) e controlla che non importi nessuna funzione di
rete (socket, connect, getaddrinfo e simili) e non sia collegato a librerie di rete; un'altra controlla che nessun file
del codice includa intestazioni di rete o si colleghi a librerie di rete.

**Niente scritture senza `--scrivi`.** Il risultato va sull'uscita standard; nessun comando scrive file senza
`--scrivi <cartella>`, che dice proprio quale cartella si scrive o si cambia (chiusura, uscita in chiaro, utenti,
password, conservazione, cancellazione). Le uniche eccezioni, documentate: la voce del registro a ogni apertura, l'ora
del registro e la data di conservazione dall'orologio del PC, chiavi, sali e nonce dal caso (le uscite restano uguali, i
byte della cassaforte no).

**Limiti di buon senso.** Ogni numero e testo dei file ha un massimo nello schema (una prova lo controlla); un file oltre
256 MB non si legge.

**Lettura blindata dei file** (K-009). Si legge solo un file normale: non un dispositivo (es. `/dev/zero`, che non
finisce mai), una "pipe", una cartella (errori K-CTR-088 e K-CTR-090). Un collegamento (link) si segue solo se porta a un
file normale dentro la cartella del pacchetto (altrimenti K-CTR-089): cosi' un pacchetto preparato apposta non fa
leggere al programma un file qualsiasi del PC. La cartella del pacchetto puo' essere a sua volta un collegamento (es.
una cartella sincronizzata). Mai piu' del massimo di byte, anche quando il sistema non dice la dimensione o il file
cresce mentre lo si legge: si legge fino al massimo piu' uno e ci si ferma. I messaggi non riportano mai il contenuto
del file.

**Dati personali mai come argomenti della riga di comando** (K-020). Quello che si scrive come argomento di un comando resta
nella storia dei comandi del terminale (su Linux in un file della cartella dell'utente, es. `~/.bash_history`; su Windows nella
storia di PowerShell) e, mentre il comando gira, si vede nell'elenco dei processi del computer (`ps`, Gestione attivita'), anche
da altri utenti dello stesso PC. Per questo le password non si scrivono mai come parametri (K-010), e dal K-020 nemmeno i
valori dei campi di una modifica a mano dell'elenco (nomi, case, note): `kzero aggiungi-in-elenco` e `kzero cambia-in-elenco` li
leggono dall'ingresso standard, una riga per campo, dopo la password (con `--password-da-ingresso`, la prima riga). Sugli
argomenti restano solo dati comuni: codici, il riferimento (es. "mail del committente del 12/11", un testo comune che entra
nell'avviso sui nomi liberi) e la data. La lettura dell'ingresso ha i limiti di buon senso delle altre letture, nel programma e
mai nei dati: una riga al massimo 8.192 byte (una cella del file ha al massimo 2.000 caratteri, fino a 4 byte l'uno), al massimo
64 righe (i campi sono meno di 20, piu' le colonne degli orari), solo UTF-8 valido (niente forme troppo lunghe, ne' meta' di
coppie), nessun carattere di controllo (es. le sequenze che cambiano i colori del terminale); si legge un byte alla volta e non
oltre la riga vuota che chiude i campi; una riga fuori dai limiti ferma tutto (K-ERR-050) e niente cambia. Il messaggio dice la
riga e il campo, mai il valore. Un bersaglio di fuzzing (`elenco-campi`) prova la lettura e la modifica con dati casuali. Dal K-027
allo stesso modo i punti degli utenti (`kzero assegna-punto`, le righe pronte di `kzero conferma-punti`), il motivo e la nota di
`kzero non-frequenta` e chi ha detto uno sblocco a voce (`kzero sblocco --a-voce`), con la stessa lettura e gli stessi limiti (K-ERR-050) e
il loro bersaglio di fuzzing (`punti-campi`); dal K-028 i posti e la nota di `kzero limite-posti`, la strada e il mezzo di `kzero
scelta-giro` (bersaglio `giri-campi`); dal K-029 i valori delle schede della ditta (`kzero nuova-scheda-ditta`, `cambia-scheda-ditta`,
`stato-scheda-ditta`, `quale-vale`: bersaglio `ditta-campi`); dal K-031 i valori dei comandi delle schede persona (`kzero
nuova-scheda-persona`, `cambia-scheda-persona`, `cambia-persona`, `orario-persona`, `chi-fa-viaggio`, `sospendi-schede-persona`,
`consegna-persona`: bersaglio `persone-campi`); dal K-032 i valori di `kzero deroga-persona` (giorni, dalle, alle, motivo, chi l'ha
autorizzata: stesso bersaglio `persone-campi`); dal K-033 i valori di `kzero casa-persona`, `indirizzo-casa` e `punto-persona` (la casa,
le righe dell'indirizzo, il verso, il luogo, i giorni, il documento, chi l'ha autorizzato, la consegna: stesso bersaglio `persone-campi`,
mai la casa, l'indirizzo, i giorni o "consegna:" fuori dal loro comando); dal K-034 le righe di `kzero lega-persona` e le righe pronte di
`kzero conferma-legami` (la scheda, i luoghi, le volte, i giorni: stesso bersaglio `persone-campi`); dal K-045 le righe dei comandi delle
linee (`kzero nuova-linea`, `nuova-corsa-linea`, `cambia-corsa-linea`, `correggi-corsa-linea`, `correggi-linea`, `lotto-linee`: bersaglio
`linee-campi`), fino a 200 righe invece di 64, perche' una fermata e' una riga; dal K-046 anche quelle di deviazioni, interruzioni e date aggiunte (stesso
bersaglio); dal K-047 le righe dei comandi dei turni (`kzero nuovo-turno`, `cambia-turno`, `correggi-turno`: bersaglio `turni-campi`), fino a 200; dal K-048 la conferma e le scelte di un'interruzione (`linee-campi`) e le righe dei
preavvisi (`preavvisi-campi`). Resta
che i valori scritti a mano possono finire altrove sul PC se chi li scrive li copia da un file in chiaro o da una mail: e' fuori
dal controllo del programma (consigli, sotto).

**File Excel del committente** (K-019, `kzero leggi-elenco`; dal K-021 anche `kzero leggi-schede`, con i tre fogli del modello delle
schede, ognuno letto con le stesse regole e gli stessi limiti). L'elenco utenti arriva da fuori in un file .xlsx: e' del
committente, puo' essere rovinato o preparato apposta, e non si modifica mai. Come si legge (src/api/excel.hpp):
- **lettura blindata** come per i file del pacchetto (solo un file normale, aperto senza attese, mai oltre il massimo di
  byte, anche se il sistema non dice la dimensione o il file cresce), senza il vincolo della cartella: il file lo nomina
  l'utente, non arriva dentro un pacchetto preparato da altri; un collegamento si segue solo se porta a un file normale.
  Del file si tiene solo l'impronta (BLAKE2b-256), mai il nome;
- **archivio** (un .xlsx e' un archivio ZIP con dentro file XML; libreria miniz 3.1.2, compilata senza file su disco,
  senza orologio, senza scrittura ne' compressione): tutto in memoria, mai estratto sul disco; si decomprimono solo le parti
  che servono; archivi cifrati, su piu' dischi, con due parti con lo stesso nome (senza distinguere maiuscole, come vuole il
  formato) o con metodi di compressione diversi da "nessuna" e "deflate" rifiutati; i limiti si controllano sui **byte veri
  decompressi**, un pezzo alla volta, mai sulle dimensioni scritte nell'archivio (che possono mentire; la libreria inoltre
  si ferma dove finiscono quelle dichiarate e controlla l'impronta CRC di ogni parte);
- **XML** (libreria Expat 2.8.5, compilata senza DTD ne' entita'): un DOCTYPE si rifiuta appena compare (un foglio Excel
  non ne ha: niente "bomba delle entita'", niente entita' esterne); profondita' massima; nessun testo tenuto in memoria
  oltre il massimo di una cella;
- **formule**: solo il valore salvato nel file, mai calcolate; colori e formattazione si ignorano; le colonne che il
  profilo non nomina non si leggono e non si salvano mai; un vecchio .xls e' un errore chiaro (K-ERR-043);
- **limiti** (nel programma, mai nei dati: un file preparato non deve poterli alzare; si cambiano solo nel codice,
  `excel::Limiti` in src/api/excel.hpp, con un mandato): file 20 MB; decompresso 200 MB in tutto e 100 MB per parte;
  rapporto di compressione 200 a 1 oltre 1 MB vero (una "bomba" di compressione arriva a circa 1.000 a 1; un foglio vero sta
  sotto 20 a 1; sotto 1 MB il rapporto non conta: piccole parti molto ripetitive sono normali); 200 parti; 100.000 righe;
  200 colonne; 2.000 caratteri per cella (una cella piu' lunga rende illeggibile la riga, se la colonna serve); un milione
  di testi condivisi; 64 livelli di XML. Da dove vengono: un elenco vero ha poche migliaia di righe e una ventina di
  colonne (la prova di scala con 5.000 utenti fa un file di circa 5 MB decompressi); i limiti stanno larghi di dieci volte
  sopra, e bassi abbastanza da non esaurire la memoria di un PC d'ufficio;
- i messaggi degli errori non riportano mai il contenuto delle celle; un problema di una riga dice riga e colonna, mai il
  valore di una cella personale (il nome della scuola si', e' pubblico);
- **fuzzing**: tre bersagli nuovi (il file .xlsx intero, l'XML di un foglio, le righe lette con i profili), con semi
  costruiti a ogni giro dai testi delle prove (nessun file binario nel deposito); le due librerie sono nel fuzzing continuo
  OSS-Fuzz dei loro autori.

**Prove di sicurezza nel controllo GitHub** (GDPR art. 32 c. 1 lett. d: provare regolarmente l'efficacia delle misure).
A ogni proposta, oltre alle prove normali:
- **sanitizer**: il programma e tutte le prove compilati con AddressSanitizer (errori di memoria: letture e scritture
  fuori posto, memoria usata dopo averla liberata, perdite) e UndefinedBehaviorSanitizer (operazioni dal risultato non
  definito); il primo problema ferma la prova;
- **fuzzing** (prove con dati casuali e deformati, libFuzzer): 55 bersagli (docs/comandi.md), cioe' ogni tipo di file del pacchetto (il demo
  con quel file sostituito: lettura, controlli, messaggi), la riga di comando, date e orari e, dal K-010, il file della
  cassaforte, il testo decifrato delle sue sezioni, il file e il testo del registro, le password (per non calcolare
  Argon2id a ogni caso questi bersagli usano parametri leggeri che il programma kzero non accetta); partono dai file del demo e
  controllano anche la coerenza dei risultati (posizioni mostrate solo su dati comuni, JSON sempre valido, stessa regola
  delle date nel programma e negli schemi). **20 secondi per bersaglio**, piu' bersagli insieme: circa 5 minuti in tutto,
  come le prove normali, per non rallentare ogni proposta; bastano a provare migliaia di file deformati per ogni tipo e a
  fermare un errore nuovo vicino ai dati di ogni giorno. Le ricerche profonde si fanno in locale, per ore (docs/comandi.md);
  ogni guasto trovato si corregge e il file che lo provoca diventa una prova normale (`tests/fuzz/casi`).

**Stessi controlli, meno attesa (K-036).** Dal K-036 il controllo GitHub fa gli stessi controlli di prima, con gli stessi
nomi obbligatori (compila-e-prova, sanitizer, fuzzing, titolo-descrizione-e-commit), le stesse opzioni (sanitizer
AddressSanitizer e UndefinedBehaviorSanitizer con clang su tutte le prove, fuzzing 20 secondi su tutti i bersagli,
avvisi come errori, schemi obbligatori) e nessuna prova in meno; cambia solo come gira:
- **il sanitizer in parti** (6, dal K-047 8) che girano insieme: ognuna costruisce lo stesso commit con le stesse opzioni ed esegue un
  gruppo di prove (le prove legate da una preparazione stanno nella stessa parte). Il lavoro finale, che si chiama ancora
  "sanitizer", gira sempre ed e' rosso se una parte e' rossa, annullata o non partita, se le parti non hanno lo stesso
  elenco completo delle prove, o se l'unione delle prove eseguite e passate non e' esattamente l'elenco completo (`ctest
  -N`): una prova che non gira in nessuna parte rende rosso il controllo (tests/strumenti/parti_delle_prove.py). Un controllo
  annullato e' rosso, mai "saltato" (che per GitHub conterebbe come passato). Le tre prove piu' lunghe del "non verificato"
  sono divise in pezzi che coprono gli stessi pacchetti, con una prova che controlla la divisione (ogni pacchetto in un
  pezzo solo, nessun pezzo vuoto);
- **la memoria della compilazione** (ccache, conservata con actions/cache; solo azioni ufficiali). Non puo' cambiare il
  risultato: ccache riusa un file compilato solo se sono identici il contenuto del compilatore, tutta la riga di comando e il
  contenuto del file e di ogni file che include; se anche uno solo cambia, compila di nuovo; gli avvisi del compilatore si
  ripetono come la prima volta, quindi gli avvisi come errori restano. Le librerie esterne si scaricano a ogni giro con il
  controllo dell'impronta fissata, e libsodium si costruisce e passa le sue prove a ogni giro, come prima. **Una proposta non
  puo' scrivere nella memoria di main**: GitHub tiene la memoria salvata durante una proposta nello spazio di quella
  proposta, che main e le altre proposte non vedono; main legge solo la memoria salvata dai giri di main stesso (commit gia'
  approvati e uniti). Chiavi separate per tipo di costruzione (normale, sanitizer, fuzzing, nomi), che cambiano con il
  compilatore, le opzioni e le versioni delle librerie;
- **le prove in parallelo** (tante alla volta quanti sono i processori), come il sanitizer faceva gia' dal K-010;
- **sulle proposte un invio nuovo annulla i lavori ancora in corso** dell'invio vecchio dello stesso ramo (il commit vecchio
  resta con i controlli rossi o annullati, mai verdi); su main mai.
La prova che i controlli prendono ancora gli errori (una prova rossa apposta, a memoria piena) e' nel DIARIO del K-036.

Il DIARIO riporta quanto ha girato il fuzzing in locale e i guasti trovati.

**Protezioni del compilatore** (versioni di rilascio per Linux, DECISIONI.md): controllo dello stack, controlli delle
funzioni della libreria C (`_FORTIFY_SOURCE`) e C++, eseguibile rilocabile (PIE), tabelle in sola lettura (RELRO
completo), stack non eseguibile. Rendono piu' difficile sfruttare un errore di memoria; una prova le ritrova nel
programma compilato.

**Componenti esterni fissati ed elencati.** CLI11, nlohmann/json, valijson, libsodium (cifratura), utf8proc
(normalizzazione Unicode delle password), l'elenco delle password comuni (SecLists), dal K-019 miniz (archivi ZIP) ed Expat
(XML) per i file Excel, e (solo per le prove) GoogleTest e
check-jsonschema, con versione e impronta fissate. L'elenco completo, leggibile da un programma, e' in
[componenti.cdx.json](componenti.cdx.json) (formato standard CycloneDX 1.5): nome, versione, provenienza, impronta,
licenza, se serve al programma o solo alle prove. Una prova controlla che coincida con quello che si scarica davvero.
Serve a chi comprera' K-Zero e al regolamento europeo sulla cibersicurezza dei prodotti (Cyber Resilience Act), se
K-Zero sara' venduto.

**Deposito pubblico (K-015).** Il deposito su GitHub e' pubblico dal 5/11/2026: chiunque legge il codice, i documenti,
gli schemi, i pacchetti di esempio e di prova e tutta la storia dei salvataggi. La regola (CLAUDE.md, Confini): nessun
dato vero che non sia gia' pubblico entra nel deposito, nemmeno cifrato in una cassaforte (una password di prova e'
pubblica, e una cassaforte vera nel deposito sarebbe esposta per sempre a chi prova le password); i dati veri restano
solo sul PC del supervisore, fuori dalla cartella del deposito. Vanno bene i dati pubblici (luoghi, linee e fermate del
trasporto pubblico, leggi e regolamenti con la fonte) e quelli inventati. Quattro nomi (dell'azienda, del supervisore,
del consorzio e dell'azienda del trasporto pubblico provinciale) non si scrivono piu' da nessuna parte: al loro posto
ALP e le descrizioni. Le reti, che aiutano ma non bastano:

- **.gitignore**: i file dei formati dei dati (fogli di calcolo, CSV, PDF, documenti di Word, cassaforte `.kzc` e
  registro `.kzr`), con maiuscole e minuscole, non entrano nel deposito fuori da tests/ ed esempi/.
- **La prova `deposito`** (`ctest -L deposito`, in locale e nel controllo GitHub): in nessun file del deposito (anche
  quelli non ancora salvati; fuori da .git e, dal K-016, fuori dalle sole cartelle che .gitignore ignora, `build/` e
  `build-*/` a ogni livello: una prova confronta le due cose) compare uno dei quattro nomi, parola intera, con maiuscole
  e minuscole, quello di due parole anche a capo o con un segno di commento in mezzo, anche nei nomi dei file; dal K-016
  lettere e cifre sono parole diverse, quindi un nome attaccato a un numero, prima o dopo, si vede. Fuori da tests/ ed
  esempi/ nessun file di quei formati e nessun manifesto di un pacchetto (`pacchetto.json`). Dal K-016 ogni file e'
  testo UTF-8 valido, tranne i binari ammessi da un elenco nello strumento (oggi i file `.kzc` e `.kzr` dentro tests/ ed
  esempi/; l'elenco si allarga solo con un mandato), di cui si controlla solo il percorso; ogni altro file (un testo
  UTF-16, UTF-32 o Latin-1, un binario sconosciuto, un'immagine) e' un problema, e di un testo con il BOM di UTF-16 o
  UTF-32 si cercano anche i nomi. Un byte zero in un testo e' ammesso solo sotto le cartelle di un secondo elenco (oggi
  tests/fuzz/, i semi e i casi del fuzzing; si allarga solo con un mandato): fuori di li' e' un problema, perche' un testo
  UTF-16 o UTF-32 senza BOM di lettere semplici e' anche UTF-8 valido; e in ogni testo con byte zero i nomi si cercano
  anche con i byte zero tolti (K-016 aggiunta 1). I nomi non sono scritti nel controllo: ne conosce solo le impronte SHA-256, e i
  messaggi dicono file, riga e quale nome (a-d), mai il nome.
- **Il controllo GitHub delle proposte** (`Nomi della proposta`): lo stesso controllo sul titolo della proposta, sulla
  sua descrizione (dal K-016: e' pubblica e puo' entrare nel messaggio dell'unione) e sui messaggi dei suoi commit nuovi,
  anche quando il titolo o la descrizione cambiano.
- **Proposte obbligatorie** (K-016): ogni modifica, anche di soli documenti, passa da una proposta (CLAUDE.md, "Come si
  salvano le modifiche"), cosi' anche i messaggi dei documenti passano dal controllo dei nomi. Il supervisore rende
  obbligatori su GitHub, per main, la proposta e i quattro controlli verdi; da allora un salvataggio diretto su main
  viene rifiutato.

## 4. I rischi che restano, e chi li chiudera'

La cassaforte protegge i dati quando i file sono fermi sul disco, in una copia di sicurezza o su un PC rubato, e da chi
non ha una password; non protegge da tutto. Detto onestamente:

- **Chi conosce una password** apre i dati dei permessi di quell'utente. Una password debole si puo' indovinare provando
  su una copia del file, senza limiti di tentativi: Argon2id rende ogni prova lenta e costosa (circa mezzo secondo e
  256 MiB su un PC normale), non impossibile. Per questo le regole delle password nuove e i consigli della sezione 5.
- **Un PC acceso con il programma aperto.** Mentre un comando lavora, i dati uniti stanno nella memoria del programma:
  chiavi, password e testo decifrato in memoria protetta, azzerati appena finito; ma i dati uniti (nomi, case...) stanno
  nelle strutture normali del programma fino alla fine del comando, e il sistema li puo' mettere nel file di scambio
  (swap). Un programma malevolo sul PC, o un amministratore del PC, puo' leggere la tastiera e la memoria. Non promettiamo
  di piu': per questo la cifratura del disco e un utente per persona (sezione 5).
- **Copie vecchie.** La cartella in chiaro da cui si e' chiuso il pacchetto, le uscite in chiaro (`kzero esporta`) e le
  stampe restano dove sono finche' non si cancellano, e anche dopo la cancellazione i dati possono restare sul disco o
  nelle copie di sicurezza. Le copie vecchie della cassaforte restano cifrate con le password di allora: anche dopo
  `kzero cancella`, e anche presso un utente tolto che ne ha tenuta una copia. Su dischi a stato solido la cancellazione
  sul posto delle fessure non garantisce che i byte vecchi spariscano dal disco.
- **Una copia vecchia rimessa al posto di quella nuova** (cassaforte, registro e file normali di una copia di prima, es.
  da un utente tolto che torna con la sua copia) non si scopre senza un riferimento fuori dalla cartella: i file sono
  autentici, solo vecchi. Il registro e l'ancora della cassaforte scoprono le voci tolte o cambiate, non una copia
  intera di prima.
- **Un utente tolto che aveva ancora accesso alla cartella** e gli stessi permessi di chi lo toglie puo', in teoria,
  preparare il file in modo che gli utenti che non hanno piu' aperto la cassaforte con una password nuova accettino
  chiavi che lui conosce (docs/cassaforte.md, "Cosa non si scopre"). Chi lo ha tolto se ne accorgerebbe aprendo.
- **Un utente tolto che conosceva la password di un collega** (scritta, detta, uguale a un'altra) apre la fessura del
  collega e poi la busta con le chiavi nuove: per la cassaforte e' il collega. Rimedio, ricordato dal programma: dopo
  `kzero togli-utente` chi l'ha tolto cambia subito la sua password (K-CTR-099), e a ogni altro utente ogni apertura lo
  ricorda finche' non la cambia (K-CTR-098). Cambiare la password da' anche una coppia di chiavi nuova, cosi' la
  password vecchia non serve nemmeno per i cambi delle chiavi che verranno. Allo stesso modo una password scritta da
  un altro (utente aggiunto, password persa) va cambiata al primo uso (K-CTR-100). Il programma non obbliga: avvisa.
- **Il registro** lo puo' riscrivere tutto chi ha le chiavi e sa programmare (ogni utente le ha, per poterlo scrivere);
  le voci scritte dopo l'ultima modifica della cassaforte (le sole letture) si possono togliere senza che si veda. L'ora e'
  quella dell'orologio del PC, che chi usa il PC puo' cambiare. Un comando su una cartella in sola lettura non apre
  niente, perche' la voce non si puo' scrivere. I tentativi con una password sbagliata non entrano nel registro (senza la
  password non c'e' la chiave per scrivere la voce): il registro dice chi ha aperto, non chi ha provato.
- **Un utente puo' dare ad altri i suoi permessi** (aggiungendo un utente), o copiare fuori i dati che legge: e' quello
  che il permesso gli consente. Il registro lo mostra.
- **I file normali** restano in chiaro: dati comuni (fermate, orari, mezzi, codici, conteggi senza esigenze) e i nomi
  liberi (punto sotto).
- **Nomi liberi** (dal K-018 con un avviso). Nomi di servizi, gruppi, corse, turni, calendari, note e codici sono dati comuni
  scelti da chi scrive i dati: il programma li mostra sempre e stanno nei file normali, in chiaro. Un nome come "Trasporto al
  centro diurno" accanto all'elenco dei passeggeri dice lo stesso di un luogo sensibile, e un servizio "Matrimonio Rossi" dice il
  nome del cliente a chi non ha il permesso di leggerlo. Resta responsabilita' di chi scrive i dati (sezione 5), ma dal K-018
  `kzero controlla` lo segnala con tre avvisi (docs/controlli.md, "Testi comuni"), solo avvisi:
  - **cosa copre:** in tutti i testi comuni ricavati dagli schemi (nomi, codici scelti dall'utente, codici esterni, note,
    motivi), il nome intero di una persona dei dati (personale, passeggeri, committenti privati) o di una casa, anche con le
    parole in un altro ordine o attaccate, senza maiuscole ne' accenti; una parola del nome di una persona nei testi delle sue
    cose (es. "Matrimonio Rossi" per il servizio del cliente Rossi Marta); le parole sulla salute degli elenchi del paese e
    dell'azienda (dati, non nel programma); un luogo pubblico con una di quelle parole nel nome ma non segnato sensibile. Il
    controllo dei nomi richiede tutti e due i permessi (per chi ne ha uno solo e' "non verificato") e il messaggio non ripete
    mai il nome come sta nei dati;
  - **cosa non copre:** un nome scritto male o abbreviato ("Rosi", "M. Rossi" trova solo "Rossi" e solo nelle cose della
    persona), un soprannome, un nome di battesimo da solo fuori dalle cose della persona, le sigle e le iniziali ("MR", "S-DIS"
    per "disabili"), una parola sulla salute che non e' negli elenchi (es. "carrozzina", "dialisi", se nessuno la aggiunge: gli
    elenchi del demo sono brevi), le parole di un'altra lingua non elencate, un nome dentro una parola piu' lunga ("Rossini"
    non e' "Rossi"), e i numeri: un codice esterno del committente (es. il numero di una pratica o di un fascicolo) puo' dire
    chi e' la persona a chi ha accesso a quel sistema, e il programma non lo puo' sapere (scelta del supervisore del 12/11:
    niente controllo sui numeri dei codici esterni). Norme e regolamenti non si controllano per le parole sulla salute
    (testi di legge pubblici); i nomi si'. Un falso allarme spento con un motivo sbagliato spegne anche un avviso vero: il
    motivo resta scritto e si vede nel manifesto;
  - **falsi allarmi:** un nome uguale a una via, a un paese o a una parola comune (es. una persona di nome "Bruno" e una "via
    Bruno") da' un avviso; si spegne con un falso allarme scritto (testo preciso e motivo, nel manifesto), che torna a
    suonare se il testo cambia. Il demo, rifatto nel K-018, non ha piu' nomi o codici che dicono la salute, tranne una nota
    lasciata apposta con il suo avviso (blocco `B-VAL-3`), e nessun nome di persona nei testi comuni.
- **Collegamenti tra i codici.** Chi ha i soli dati personali non legge mai nome e casa di chi e' legato a un luogo
  sensibile (sono dati particolari in tutte le uscite), e nemmeno chi ha i soli dati particolari (nella cassaforte si
  decifrano solo con tutti e due i permessi). Restano gli orari e i km, per chi conosce la zona, e i nomi liberi.
- **Turni scoperti o senza mezzo** (K-014). Un turno puo' restare scoperto o senza mezzo per un requisito che dipende dal
  tipo di servizio: un'autorizzazione del committente scaduta (nel demo il regolamento la chiede per i servizi per
  disabili), un uso del mezzo autorizzato solo per una parte del periodo (es. la distrazione di un autobus di linea per
  l'NCC). Senza i dati particolari si vede che il turno e' scoperto o senza mezzo, in quali giorni e con quale persona o
  mezzo previsti, e quello che ne segue nel piano (chi fa i turni, con quale mezzo, i tempi e i km; per esempio senza il
  mezzo non si controlla la patente per quel mezzo, e un turno puo' non essere piu' scoperto); il perche' no, con lo stesso
  testo e la stessa posizione per ogni causa, anche per un'assenza o un fermo. Chi conosce bene gli altri dati puo' a volte
  intuire che il motivo e' un requisito del tipo di servizio: per esempio se la persona prevista quel giorno non ha assenze
  (la giornata della persona le mostra, senza il tipo), se il mezzo non ha fermi (la giornata del mezzo li mostra) o se la
  distrazione del mezzo scade proprio il giorno prima (l'avviso K-CTR-050 si vede sempre). Scelta del supervisore (5/11): nascondere
  il perche' e lasciare visibile il fatto, perche' chi pianifica deve sapere quali turni vanno coperti e quando, anche senza
  i dati sulla salute; nascondere anche il fatto renderebbe il piano inutilizzabile, e un testo a parte solo per le cause del
  tipo direbbe proprio quello. Chi deve vedere il perche' usa `--includi-dati-particolari`, con il permesso di quei dati.
- **Turni non verificati** (K-017). Chi ha i soli dati personali vede quali turni non sono verificati (la persona, il mezzo)
  e quanti problemi possibili hanno i controlli dei turni. Non lo dice il tipo: lo dicono i dati comuni (i regolamenti e le norme che
  chiedono usi o autorizzazioni per tipo, le autorizzazioni dei mezzi con le loro date) e personali (abilitazioni e
  autorizzazioni delle persone), che quell'utente vede comunque; la stessa cosa vale per tutti i tipi. Un turno non
  verificato dice solo che, per qualche tipo possibile, il piano cambierebbe; un problema possibile dei turni non e' un problema
  dei dati (con i tipi veri puo' non esserci), e il loro numero non e' un massimo. Il titolare, con i dati particolari, vede il
  piano intero (scelta A del supervisore, K-014: il fatto si', il perche' no senza il parametro).
- **Deposito pubblico** (K-015). La storia del deposito prima del 5/11/2026 contiene i quattro nomi tolti dai file di
  oggi (nei documenti, nei commenti e nei messaggi dei salvataggi di allora) e alcuni codici di esempio sostituiti: la
  storia non si riscrive (scelta del supervisore), quindi restano leggibili. Le reti sono solo reti: un pacchetto vero
  e' una cartella di file JSON come il demo, che il .gitignore non riconosce, e la prova `deposito` riconosce solo dal
  manifesto `pacchetto.json` e solo fuori da tests/ ed esempi/; un file vero copiato dentro tests/ o esempi/, un nome
  scritto in un altro modo (spezzato, abbreviato, con lettere simili), un dato vero che non e' un nome (una targa, un
  orario interno) non si riconoscono; anche un nome attaccato ad altre lettere (parola intera) non si vede. Il controllo
  dei messaggi vale solo per le proposte: un salvataggio diretto su main non passa da nessun controllo prima di essere
  pubblicato, e dal K-016 e' vietato (CLAUDE.md), ma GitHub lo rifiuta solo da quando il supervisore accende la regola
  su main; fino ad allora resta possibile. Il controllo scopre un nome solo dopo che la proposta e' aperta: un messaggio di
  commit gia' pubblicato resta nella storia, e GitHub mostra a tutti i titoli di prima nella cronologia della proposta e
  le versioni di prima della descrizione (finche' non si cancellano a mano): per questo il controllo locale va fatto
  prima di aprire la proposta. Il messaggio dell'unione lo scrive a mano il supervisore al momento del Merge e non passa
  da nessun controllo prima di essere pubblicato. Testi: del contenuto dei binari ammessi (cassaforte e registro in tests/
  ed esempi/) non si controlla niente; in un testo con byte zero (ammesso solo in tests/fuzz/) i nomi si cercano anche
  senza gli zeri, ma un nome in UTF-16 o UTF-32 senza BOM fatto di lettere non semplici (accenti, altri alfabeti) non si
  vede, perche' i byte che restano non sono quelli della lettera in UTF-8 (fuori da tests/fuzz/ il file e' comunque un
  problema per il byte zero). Le impronte dei
  nomi non sono un segreto: provando le parole (una sigla di tre lettere in un istante) si ritrovano; servono solo a non
  scrivere i nomi in chiaro. La difesa vera e' tenere i dati veri fuori dalla cartella del deposito.
- **"Non verificato".** Chi non puo' aprire una classe vede meno controlli e una giornata "non verificata" in alcune
  parti: e' voluto (mai un risultato su dati mancanti come se fossero completi), ma chi ha tutti i permessi deve guardare
  anche lui il pacchetto.
- **Uscite copiate altrove.** Quello che l'utente salva, stampa o incolla (es. in un assistente AI) esce dal controllo
  del programma.
- **Memoria.** Un file vicino al massimo di 256 MB, preparato apposta, puo' occupare in memoria diversi GB mentre lo si
  legge. Il limite ferma gli errori e i file sbagliati, non un attacco fatto per esaurire la memoria di un PC piccolo.
  Anche un'uscita grande si prepara tutta in memoria prima di scriverla (con un errore non resta mai a meta'): `kzero ore`
  di un anno intero per oltre 1.000 persone chiede 1,4 GB in testo e 3,4 GB in JSON (DIARIO.md); su un PC piccolo
  conviene chiedere un mese alla volta.
- **Chi ha gia' accesso al PC** puo' cambiare i file mentre il programma li legge, o usare un collegamento fisso ("hard
  link", che il sistema non distingue da un file normale): sono fuori da cio' che il programma puo' controllare.
- **Cartelle condivise in rete.** Il blocco della cartella dipende dal sistema: se non si puo' bloccare, il comando si
  ferma (K-ERR-030) e nessun dato si apre.
- **Windows.** Il programma per Windows non c'e' ancora (mandato a parte): le prove della lettura blindata, delle
  password dal terminale, del blocco dei file, della memoria protetta e dei core dump, e le protezioni del compilatore
  equivalenti (`/GS`, `/guard:cf`, `/DYNAMICBASE`, `/HIGHENTROPYVA`, `/NXCOMPAT`) le fara' quel mandato. Oggi tutto e'
  provato solo su Linux.
- **L'elenco utenti del committente** (K-019) porta in K-Zero i primi dati veri, di minori. Restano: la **nota del
  committente** dopo lo stato e' un testo libero e puo' parlare di salute (es. "per terapia"): e' un dato personale, non
  particolare, quindi la vede chi ha i soli dati personali (decisione del mandato, risposta 9 dell'arbitro); il **file
  Excel** resta sul PC dove e' arrivato (posta, cartella dei download) in chiaro, fuori dal controllo del programma: va
  cancellato dopo la lettura; **scuola, orari e ditte** di ogni utente restano dati comuni (servono a pianificare): con
  classe e sezione personali (D1) un bambino non si riconosce dalla sola classe, ma in una scuola piccola gli orari
  particolari di un utente possono bastare a chi lo conosce.
- **Le modifiche a mano dell'elenco** (K-020): il valore di prima di un campo cambiato a mano resta nell'elenco finche' il file
  del committente non lo conferma o lo cambia (si cancella appena non serve): per quel tempo la cassaforte tiene due case o due
  nomi dello stesso bambino, protetti allo stesso modo. Se dopo una correzione a mano del nome il file porta un terzo nome
  ancora diverso, la lettura non puo' ritrovare l'utente: e' "uscito + nuovo" come nel K-019, con l'avviso "forse lo stesso"
  (K-CTR-150) se la casa e' la stessa. Il riferimento di una modifica e' un testo comune scritto a mano: se contiene un nome,
  l'avviso sui nomi liberi (K-CTR-136) lo dice, ma un soprannome o un nome scritto male no (come per gli altri testi comuni).
- **Le schede dei servizi** (K-021): il modello Excel in cui si copiano le schede non ha posto per indirizzi ne' nomi (la casa di un
  utente si scrive con un codice di luogo privato, es. PAP-001, che non deve contenerli: e' un dato comune, l'avviso sui nomi
  liberi lo controlla), ma resta un file in chiaro sul PC con i giri, gli orari e le caselle "Servizio Individualizzato" e
  "Attrezzato" (dati sulla salute): va tenuto con le regole dei dati veri (fuori dalla cartella del deposito, sul disco cifrato) e
  cancellato dopo la lettura, come il PDF del committente. Il file si legge con la stessa lettura blindata e gli stessi limiti
  dei file Excel del K-019 (sotto "File Excel del committente"); nessun messaggio riporta il valore di una cella. La scheda PDF
  ha in fondo la dichiarazione firmata del titolare: non si copia (dati personali che per pianificare non servono). Il numero
  "Totali alunni" e i conteggi restano dati comuni (come i conteggi dei gruppi); con un servizio individualizzato un conteggio di
  1 e una casa porta a porta dicono che il giro e' per una persona: la casella e' particolare, il conteggio no (caso C9, accettato
  dall'arbitro).
- **Il tipo delle schede** (K-024). Fino al K-023 il tipo dei servizi fatti dalle schede si leggeva dai dati comuni: il registro delle
  schede dice con quale profilo e' stata letta ogni scheda, e il profilo (tutto comune nelle versioni 1 e 2) dice il tipo. Dal profilo alla
  versione 3 il tipo del profilo e quello di ogni regola del tipo sono dati particolari (nella cassaforte); nel registro il tipo scelto, la
  regola che lo ha dato e il numero dei disabili sono particolari. I profili alla versione 1 e 2 si leggono ancora, con il tipo comune:
  `kzero controlla` da' l'avviso K-CTR-178 per ognuno (passare alla 3). **Rischio che resta**: la regola (colonna e valori) e le parole
  copiate nel registro restano comuni, e il calendario (o la scuola, o il verso e momento) di ogni servizio deve restare comune per chi
  pianifica. Chi conosce da fuori le parole del committente (es. sa che il calendario SPECIALE-A c'e' solo sulle schede per disabili) capisce
  il tipo dal calendario del servizio, come nel caso C9 del K-021: il programma non lo puo' nascondere senza togliere i calendari a chi
  pianifica. Una parola sulla salute nel testo copiato (es. un calendario chiamato con una parola degli elenchi) ha l'avviso K-CTR-137.
  **Un profilo solo per committente**: con le regole del tipo basta un profilo per tutte le schede del committente; un profilo a parte "per
  i disabili" dice il tipo con il suo nome o il suo codice (K-CTR-137 lo vede solo se il nome ha una parola degli elenchi): e'
  sconsigliato.
- **Il mezzo della scheda** (K-026). La targa scritta dal committente e il mezzo riconosciuto sono dati comuni, come la targa in mezzi.json
  e il mezzo di un turno: nessun dato nuovo da proteggere. **Rischio che resta**: un mezzo con la pedana (o con i posti carrozzina) su una
  scheda puo' far pensare a un servizio per disabili, come oggi un mezzo con la pedana su un turno; non e' certo (un mezzo con la pedana fa
  anche i giri scolastici), e il programma non lo nasconde, perche' chi pianifica deve sapere quale mezzo fa il giro. Il testo della cella
  entra nell'avviso sui nomi liberi (K-018), come il Nr e l'ID: se chi copia scrive un nome di persona invece della targa, K-CTR-136 lo dice.
  Nel deposito pubblico solo targhe inventate (anche nei mandati e negli esempi).
- **I punti degli utenti** (K-027). Il punto di un utente (scheda e passaggio) e' un dato comune, come la fermata indicata: serve a
  pianificare e a confrontare i numeri delle schede. **Rischi che restano**: (1) il punto dice dove sale ogni giorno un bambino; nel file
  normale c'e' solo il codice dell'utente (U-000001), il nome e la casa restano nella cassaforte, ma chi ha il file normale e conosce gia'
  il bambino puo' ricavare la fermata e l'ora; e' lo stesso rischio, gia' accettato, della fermata indicata dal committente. (2) Il
  legame con la salute: nome e casa di chi ha un punto su una scheda per disabili o individualizzata, o in un luogo sensibile o in una casa
  legata, vanno tra i legati (D3 dell'arbitro); il codice dell'utente con la scheda resta comune e, con il tipo della scheda particolare
  (K-024), chi ha il file normale non sa che la scheda e' per disabili; chi conosce da fuori le parole del committente (es. il calendario)
  lo puo' capire, come nel caso C9 del K-021. (3) Lo stradario e' comune (vie e luoghi pubblici, mai nomi): una riga per una via con una
  sola casa direbbe dove sale chi abita li'; il programma non lo puo' sapere: righe per vie con piu' case, o per tratti di civici. (4) Chi
  ha detto uno sblocco a voce e la nota di "non frequenta" sono personali (nella cassaforte); il riferimento resta comune ed entra
  nell'avviso sui nomi liberi (K-CTR-136): "telefonata della mamma" va bene, il nome della mamma no.
- **I posti liberi per giro** (K-028). Limiti e scelte (`giri.json`) sono dati comuni dell'azienda, senza persone; il resoconto conta, non
  nomina. **Rischi che restano**: (1) il codice dell'utente di K-Zero che scrive una scelta resta nel file (D4): se il codice e' un nome di
  persona, l'avviso sui nomi liberi non lo dice (e' un codice dell'elemento della cassaforte, non un testo del pacchetto): scegliere codici
  senza nomi (es. TITOLARE). (2) Nel resoconto chi viene da un'altra scheda e' detto con il codice della scheda e il numero: con una scheda
  individualizzata (un disabile) chi ha il file normale vede che sul mezzo dell'asilo c'e' una persona di un'altra scheda, non il tipo
  (particolare, K-024); come per i punti, chi conosce da fuori le parole del committente puo' capirlo. (3) L'avviso sulle schede attrezzate
  (K-CTR-199) rivela un dato particolare: senza il permesso si conta soltanto. (4) I posti liberi detti alla Provincia sono quelli del
  mezzo scritto sulla scheda, non del mezzo dei turni, e senza le carrozzine: il numero puo' essere piu' alto del vero (lo dicono il testo
  del resoconto e K-CTR-199).
- **Le linee** (K-045). `linee.json` e' tutto comune, e dice che i servizi delle sue linee sono di linea. E' un'**eccezione decisa e scritta** alla
  regola del K-024 (il tipo di un servizio non si deve leggere dai dati comuni): che un servizio sia una linea e' pubblico (gli orari sono
  esposti alle fermate) e non dice niente sulla salute di nessuno. Il tipo in `servizi.json` resta particolare, nella cassaforte, e il programma
  **non usa mai** il registro per rendere noto un tipo che l'utente non puo' leggere (K-017: i calcoli e i controlli lo trattano come non noto;
  una prova lo controlla). **Rischio che resta**, per esclusione: un servizio che non e' nel registro forse non e' una linea, quindi forse e'
  scolastico, per disabili o altro. Con le linee scritte nel registro e quelle scritte a mano (che il registro non adotta) l'esclusione non e'
  certa, ma chi conosce l'azienda ci puo' arrivare; e' lo stesso ordine di rischio del calendario del servizio (caso C9 del K-021). Una casa non
  entra mai nel registro: una fermata in un luogo privato e' rifiutata dai comandi ed e' un errore in `kzero controlla` (K-CTR-254). Nomi, note e
  riferimenti entrano nell'avviso sui nomi liberi (K-018); dal K-046 anche i motivi di deviazioni, interruzioni e date aggiunte ("senza nomi di persone": "neve"
  va bene, chi l'ha chiesto no). Nei calendari il motivo di un'interruzione e' un testo fisso: un nome scritto per sbaglio sta in un posto solo e da' un avviso solo.
- **I turni** (K-047). I comandi dei turni vogliono i due permessi e scrivono solo in un pacchetto chiuso. Le competenze richieste (particolari) stanno nella versione del turno e si legano al
  suo numero. Chi evita un turno e' un dato personale: il rifiuto di `kzero togli-turno` senza l'opzione dice solo quante persone sono. K-CTR-256 usa la persona e il mezzo **previsti**: un mezzo
  abituale che sparisse perche' la persona non e' autorizzata per quel tipo di servizio direbbe il tipo (K-014). La **distanza** da un luogo privato non si dice, e un luogo privato non e' mai "lo
  stesso posto" di un altro: un avviso che si spegne direbbe che la casa e' a meno di quei metri. **Rischio che resta**: che un turno cominci o finisca in un luogo privato si vede dal suo codice,
  com'era prima (K-008). Nomi, note e riferimenti entrano nell'avviso sui nomi liberi (K-018), in ogni versione, anche quelle finite.
- **Le corse annullate e i preavvisi** (K-048). Tutto comune: chi ha confermato si scrive senza nomi di persone ("mail del committente"), e `conferma.da`, i motivi e i riferimenti entrano nell'avviso sui nomi
  liberi (K-018). Un preavviso ha la stessa forma per ogni corsa e non dice mai il tipo di servizio (K-017). Il motivo di un'assenza in K-CTR-259 (variante 3: solo assenze e
  indisponibilita', mai una causa che dipende dal tipo) e chi fa un turno da avvisare si dicono solo con `--includi-dati-personali`: se no "chi fa il turno T-...", nemmeno il codice della persona. Quando una corsa
  torna e il suo turno e' scoperto, senza mezzo, o non si puo' fare (K-CTR-067, 068, 069, 071, 072), vale la regola della scelta A (K-014) e i dati personali **non bastano**: senza `--includi-dati-particolari` si
  vede il fatto e non il perche', con lo stesso testo e lo stesso passo per ogni causa, anche un fermo o un'assenza; se il motivo fosse detto solo per quelle, il silenzio sulle altre direbbe il tipo di servizio. I
  testi sono quelli di `kzero giornata` (src/api/motivi_turni.hpp); per tutti gli altri problemi decide la regola di `kzero controlla` (src/api/problemi_mostrati.hpp). **Rischio che resta**: che un preavviso sia su tutte le corse di un lotto o di
  un'azienda si vede, com'e' giusto; non dice niente di chi viaggia.
- **Le schede della ditta e il riepilogo** (K-029). La scheda della ditta (`schede_ditta.json`) ha la stessa forma della copia di una
  scheda del committente: il tipo, "individualizzato", "attrezzato" e il numero dei disabili sono particolari (nella cassaforte, legati per
  codice della scheda e numero della versione), "a chi" dello stato mandata e' personale (D8: spesso e' il nome di una persona); il resto e'
  comune, e il nome, il riferimento e il "come" entrano nell'avviso sui nomi liberi (K-018). **Rischi che restano**: (1) il riepilogo con
  `--includi-dati-personali` mette i nomi e le vie dei bambini sotto ogni fermata, in chiaro, per copiarlo in una mail: da li' in poi e'
  fuori dalla cassaforte (come `kzero esporta`); il programma lo stampa solo con il parametro e i permessi, e chi lo manda deve mandarlo a
  chi ne ha diritto (il committente) e non conservarlo altrove. Senza il parametro solo i numeri. (2) "A chi" e' nella cassaforte, ma chi
  lo scrive in un altro campo comune (es. il riferimento: "mail a Rossi") lo lascia nel file normale: l'avviso sui nomi liberi (K-CTR-136)
  lo dice. (3) Il codice dell'utente di K-Zero che scrive stati, legami e scelte resta nel file, come per il K-028: codici senza nomi.
- **Le schede persona** (K-031). Una scheda persona dice che quella persona ha bisogno di un trasporto speciale (di solito una disabilita'):
  per questo **ogni persona e ogni scheda sono legate** (D3): il nome, i testi e gli indirizzi dei lati stanno nella sezione dei legati
  della cassaforte e si vedono solo con i dati personali e particolari insieme (permessi e parametri); attrezzato, accompagnatore, di chi,
  il tipo e le eccezioni alla consegna sono particolari. Scrivere vuole tutti e due i permessi. Nei messaggi dei controlli solo i codici.
  Le Note del file non si leggono mai. **Rischi che restano**: (1) chi ha il file normale e conosce gia' la persona puo' ricavare dal codice
  giorni, ore e centro (codici e orari sono comuni), lo stesso rischio, accettato, dei punti del K-027; (2) l'eccezione alla consegna dice
  che una persona (spesso un minore o una persona con disabilita') puo' scendere da sola in un luogo: e' particolare, mai nelle uscite di
  base, e vale solo con il documento e fino alla sua fine; (3) il file Excel del committente resta in chiaro sul PC dove e' arrivato: va
  cancellato dopo la lettura (del file il programma tiene solo l'impronta, mai il nome); (4) il riferimento e' un testo comune: "mail della
  mamma" va bene, il nome no (l'avviso sui nomi liberi, K-CTR-136, lo vede).
- **Le deroghe alla finestra dei centri** (K-032). Una deroga dice che per una persona il centro ha autorizzato un orario diverso (di solito
  per una terapia o un bisogno di salute): per questo **tutte le deroghe sono dati particolari** (D9) e chi l'ha autorizzata e' personale
  dentro un dato particolare, quindi tra i **legati**. Senza i dati particolari le deroghe sono "riservato" nell'elenco `kzero schede-persona`
  e non si vedono mai; "coperto da deroga" e' particolare, "fuori dalla regola" e' comune (P9). Gli avvisi che rivelano una deroga (K-CTR-220,
  orario della ditta fuori regola senza deroga o dopo la sua fine; K-CTR-222, deroga che non serve o che esce dall'orario del centro) sono
  particolari: senza i dati particolari si contano soltanto, perche' anche la loro assenza su un orario fuori regola direbbe che c'e' una
  deroga. Orari dei centri, regole dei regolamenti, bordi della ditta e calendari sono comuni. **Rischi che restano**: (1) `kzero
  orario-persona` rifiuta un orario fuori dalla regola senza una deroga valida (K-ERR-071) e, a comando riuscito, dice quanti viaggi sono
  coperti da una deroga: il rifiuto e il conto rivelano se una deroga c'e'. Il comando pero' vuole gia' i dati personali e particolari (come
  tutti i comandi a mano delle schede persona), quindi lo legge solo chi puo' gia' vedere le deroghe; (2) chi ha il file normale vede gli
  orari scelti dalla ditta e la regola del centro: un orario fuori regola che il programma usa fa capire che c'e' una deroga, lo stesso rischio,
  accettato, dei giorni e delle ore delle schede persona (K-031, punto 1 sopra); (3) il motivo e chi ha autorizzato sono testi scritti a
  mano: "terapia del mattino" va bene, una diagnosi no; il nome di chi autorizza sta tra i legati, ma nel riferimento (testo comune) non va
  scritto (K-CTR-136 lo vede).
- **La casa e il punto della persona** (K-033). La casa di una persona delle schede persona dice dove abita qualcuno che ha bisogno di un
  trasporto speciale: per questo **l'indirizzo delle case e dei punti privati e' sempre legato** (P9 e P15 dell'arbitro), anche dove le altre
  case porta a porta non lo sono, e si vede solo con i dati personali e particolari insieme. Il **documento della famiglia** e le **eccezioni
  alla consegna** sono particolari (dicono che la persona puo', o non puo', restare da sola). I **codici** (la casa di un giorno, il luogo del
  punto, i giorni, il periodo) sono comuni: servono al calcolo senza permessi. Le correzioni dell'indirizzo tengono solo i nomi dei campi
  cambiati, mai i valori. Gli avvisi che leggono un indirizzo (K-CTR-231, 232) senza tutti e due i permessi non sono verificati; quelli sul
  documento e sulle eccezioni (K-CTR-233, 234, 236) senza i dati particolari si contano soltanto. **Rischi che restano**: (1) il codice di
  una casa o di un punto nuovo lo sceglie chi scrive ed e' comune: il programma rifiuta un codice con una parola (almeno tre lettere) del nome
  della persona o dell'indirizzo (D2), non un soprannome o una parola che non sta in quei testi; si consiglia un codice senza significato
  (es. `CASA-0007`); (2) chi ha il file normale vede che la persona `PT-000001` sale a una fermata pubblica il lunedi': non chi e', ne'
  perche', lo stesso rischio accettato dei giorni e delle ore delle schede persona (K-031); (3) il riferimento e' un testo comune: "telefonata
  della madre" va bene, il nome no (K-CTR-136 lo vede); (4) quando la persona scende in autonomia K-Zero non sa se c'e' un adulto alla discesa
  (limite noto del K-033): la responsabilita' resta di chi firma il documento e di chi lo registra.
- **Il legame persona -> scheda servizio** (K-034). Il legame e' un dato **comune** (codici, giorni, date, riferimenti): serve perche' il
  confronto e i posti siano uguali per ogni utente. **I luoghi privati porta a porta usati da un legame sono legati** (cambio 10 dell'arbitro),
  come le case e i punti delle persone, **per sempre**: anche le voci tolte e sostituite restano scritte e "usano" il luogo, quindi il luogo
  resta legato anche dopo che il legame e il punto sono stati tolti, e con lui chi ci abita o ci ha il punto (il suo indirizzo si vede solo con
  i dati personali e particolari insieme). E' una protezione in piu': un luogo che una volta e' stato il punto di salita di una persona delle
  schede persona non torna mai visibile con i soli dati personali. Per questo `kzero punto-persona --togli` di un punto usato da un legame e'
  accettato: il luogo resta, legato (la regola e' una sola, `LegameSensibile`). **Rischi che restano** (D4 dell'arbitro, decisione tenuta): (1)
  quando la persona sale a un **luogo pubblico** (un punto fuori casa a una fermata), prima del legame niente di comune la collegava alla scheda
  servizio; con il legame chi ha i soli dati comuni sa che "su quella scheda viaggia la persona di una scheda persona", e questo fa intuire che
  la scheda e' mista o per disabili (il tipo della scheda e' un dato particolare, K-024). Non e' certo (una scheda persona e' di solito, non
  sempre, per una disabilita') ed e' la stessa intuizione gia' accettata per la casa (la riga della scheda con il codice della casa); (2) il
  riferimento del legame e' un testo comune: "mail del committente" va bene, il nome di una persona no (K-CTR-136 lo vede); (3)
  l'accompagnatore che la scheda persona vuole e' un dato particolare: K-CTR-242 senza i dati particolari si conta soltanto.
- **La finestra sull'ora della scheda legata** (K-035). `kzero legami-persona` e `kzero controlla` controllano anche l'ora della scheda servizio
  su cui la persona e' legata, con le regole del K-032. Per questo l'uscita di `kzero legami-persona`, che nel K-034 era uguale per ogni
  utente, **ora dipende dai permessi** in un punto solo: la deroga. "Fuori dalla regola" e "fuori dall'orario del centro" (K-CTR-219 variante
  2) sono comuni; "coperto da una deroga", "dopo la fine della deroga", "senza deroga" e le date sono particolari (come nel K-032), e
  K-CTR-220 varianti 2 e 3 senza i dati particolari si contano soltanto. Senza i dati particolari (permesso o parametro) la deroga e'
  "riservata" sempre nella stessa forma e **i periodi non si spezzano mai** all'inizio o alla fine di una deroga, se no l'inizio di un periodo
  nuovo direbbe la data della deroga. Una **prova per differenza sul programma** (tests/programma/differenza_k035.cmake, obbligatoria) legge due
  pacchetti chiusi uguali tranne una deroga a meta' dei periodi, con ogni utente della cassaforte: senza i dati particolari `kzero
  legami-persona` e' identico per tutti, in testo e JSON; `kzero controlla` e' identico per chi non ha il permesso dei dati particolari, tranne
  la riga dei dati personali e particolari nel pacchetto. **Rischi che restano**: (1) l'ora della scheda, la regola del centro e l'orario
  della persona sono comuni: chi ha i soli dati comuni vede "fuori dalla regola" e, quando ci sara' il calcolo dei giri, potra' capire dalla
  scelta del calcolo se c'e' una deroga (lo stesso rischio, accettato, del K-032 punto 2); (2) **D2 dell'arbitro**, come il K-013 e il K-014:
  chi ha il permesso dei dati particolari ma non usa `--includi-dati-particolari` (il titolare, o il pacchetto in chiaro senza il parametro)
  vede in `kzero controlla` il **numero** dei problemi riservati e i totali, che cambiano con la deroga (con la deroga a meta' periodo
  K-CTR-220 diventa due problemi, la variante 2 prima e la 3 dopo). E' accettato: quell'utente puo' gia' vedere la deroga con il parametro.
  Per l'utente della cassaforte **senza** il permesso la prova resta stretta (gli stessi numeri con e senza deroga).
- **L'ora diversa** (K-037). K-CTR-245 (l'ora della scheda servizio del legame diversa dall'orario della ditta) e' **comune**: dice la scheda
  persona, la scheda servizio, il passaggio (codici del luogo e volta), le due ore e i giorni, tutti dati comuni gia' visibili nel K-035. Viene
  **solo dalle due ore** e dai casi non controllabili, mai dalle deroghe, dal bordo duro o dalla regola: e' uguale per ogni utente, con e
  senza deroghe (prova OraDiversa.LaDerogaNonCambiaLAvviso). **Rischio che resta**: come K-CTR-239 e 241 del K-034, il messaggio mette il
  luogo della scheda persona (di solito il centro) accanto al codice della scheda persona; il luogo della scheda persona e' gia' un codice
  comune nei dati.
- **Il visto sull'ora** (K-037, `kzero orario-visto`). Il visto e' **comune** (giorno della settimana, dal, scheda servizio, passaggio, le due
  ore, data, riferimento, utente) tranne il **motivo**, **particolare** (puo' dire la salute: "terapia", "inserimento"): sta nella sezione dei
  particolari della cassaforte, mai nel file normale (prova Unione.VistiNellaCassaforte), si vede solo con i dati particolari e, senza, e'
  "motivo riservato" **sempre nella stessa forma**, anche quando nel file manca (P8 dell'arbitro). K-CTR-214 variante 17 (il motivo che manca)
  e' particolare e nasce solo per chi puo' leggere il motivo: per chi non puo', il motivo e' "non noto", mai "mancante". Il visto spegne
  soltanto K-CTR-245 e dipende solo da dati comuni (le due ore, i legami, i giorni): mai dalle deroghe; i periodi di `kzero legami-persona`
  si spezzano solo su dati comuni (il dal del visto e la sua fine), mai sul motivo ne' sulle deroghe (P9). `--togli` cancella il visto e il
  motivo, anche dalla cassaforte: un motivo tolto non resta scritto (DECISIONI.md). Il registro degli accessi scrive l'azione, mai il motivo.
  Due **prove per differenza sul programma** (tests/programma/differenza_k037.cmake, obbligatorie) leggono con ogni utente della cassaforte
  pacchetti chiusi uguali tranne (a) il testo del motivo, o il motivo mancante, e (b) una deroga nei giorni di un visto: senza i dati
  particolari `kzero legami-persona` e l'anteprima di `kzero orario-visto --togli` sono identici, e `kzero controlla` e' identico per chi non
  ha il permesso (per chi ha il permesso ma non il parametro cambiano solo il conto dei problemi riservati e i totali, D2 come nel K-035).
  **Rischi che restano**: (1) il `dal` del visto e' comune e spezza i periodi di `kzero legami-persona`: un `--dal` scelto uguale
  all'inizio di una deroga ne mostra la data a chi non ha i dati particolari. Il programma non lo impedisce (non sceglie lui il `dal` e non
  confronta il visto con le deroghe, che non devono contare); il consiglio e' scrivere come `dal` il primo giorno con l'ora diversa (quello
  che il comando dice quando rifiuta un `--dal` senza l'ora diversa); (2) chi scrive il motivo puo' metterci un dato sulla salute: e' per questo che il motivo e' particolare.
- **La catena A -> B** (K-038). Il completamento del legame (la scheda B, o un'altra ditta con l'azienda) e' **comune** come il legame:
  codici, versioni, passaggi, ore e l'attesa in minuti; K-CTR-246 e 247 sono comuni; K-CTR-242 variante 1 (l'accompagnatore sulla scheda B)
  resta particolare e senza i dati particolari si conta soltanto. **I luoghi privati della parte B sono legati** come quelli della A (in tutta
  la storia, voci tolte e sostituite comprese, per sempre: la stessa regola `LegameSensibile`): es. un centro privato porta a porta dove la
  scheda B porta la persona si vede solo con i dati personali e particolari insieme; con i soli dati personali e' riservato (prova
  Catena.CentroPrivatoDellaParteBLegato). **Rischio che resta** (come D4 del K-034, accettato): con il legame chi ha i soli dati comuni sa che
  la persona di una scheda persona viaggia anche sulla scheda B, quindi intuisce che anche quella scheda porta una persona con bisogni
  speciali; non e' certo ed e' la stessa intuizione gia' accettata per la scheda A. Il nome dell'altra ditta non c'e': solo il codice
  dell'azienda, e soltanto se scritto.
- **Gli orari sulla scheda B** (K-039). Con la catena sulla scheda B che vale, le finestre del centro, l'ora diversa e il visto sull'ora
  guardano la riga della scheda B al centro: **le uscite con le deroghe ora ci sono anche con la catena** (prima erano "non controllabile"),
  con le stesse regole del K-035 e del K-037, nello stesso codice delle uscite dei legami. "Fuori dalla regola", "fuori
  dall'orario del centro" (K-CTR-219 variante 3) e l'ora diversa (K-CTR-245 varianti 2 e 3) sono comuni; la deroga, le sue date e K-CTR-220
  varianti 4 e 5 sono particolari e senza i dati particolari si contano soltanto; la deroga e' "riservata" sempre nella stessa forma e i
  periodi non si spezzano mai alla deroga. Una **prova per differenza sul programma** (`programma.orari_b_differenza`, lo stesso
  tests/programma/differenza_k035.cmake, obbligatoria) legge due pacchetti chiusi uguali tranne una deroga sulle ore della scheda B, con
  ogni utente della cassaforte. **Rischi che restano**: quelli del K-035 (la scelta del calcolo e, per chi ha il permesso ma non il
  parametro, il conto dei problemi riservati), nessuno nuovo; la scheda B nei messaggi e' un codice comune, come la A.
- **I luoghi privati delle schede utente** (K-040). Un luogo privato porta a porta che e' la partenza o l'arrivo (di tipo luogo) di una
  versione di una scheda utente e' **legato** come le case e i punti delle persone: il nome della persona con il luogo dove va (la casa dei
  nonni, un centro privato) direbbe dove si trova una persona disabile. L'indirizzo si vede solo con i dati personali e particolari insieme,
  anche senza luoghi sensibili e con `porta_a_porta_sensibile` falso; chi vi sale o scende diventa legato anche lui: **con
  porta_a_porta_sensibile falso, chi ha i soli dati personali vede meno nomi** (voluto, risposta dell'arbitro). Mai un luogo pubblico, mai un
  ricovero (una funzione sola del nucleo, `private_door_to_door`). **Per sempre** (decisione del supervisore del 12/12): quando la versione se
  ne va (sostituita da una lettura o da `kzero cambia-scheda-persona`, tolta da `kzero togli-scheda-persona`) e quando la scheda se ne va con
  i suoi legami, i luoghi passano nell'elenco comune `luoghi_ricordati` di schede_persona.json (solo codici) e restano legati; K-Zero non
  toglie mai un codice dall'elenco e non cancella mai il luogo: lo decide la ditta, a mano. Le uscite dicono il luogo solo con il codice, con
  qualunque permesso. **Rischi che restano** (limiti noti nel DIARIO): (1) le versioni andate e i legami cancellati con la scheda **prima del
  K-040** non si recuperano: il loro luogo, se nessun altro dato lo lega, resta visibile con i soli dati personali; (2) in un pacchetto gia'
  chiuso il luogo passa tra i legati alla prossima scrittura della cassaforte (qualunque comando con `--scrivi`), non prima; (3) le versioni
  tolte scrivendo il file a mano (fuori dai comandi) non si ricordano; (4) una sospensione per luogo di un luogo privato che nessuna versione
  usa non lo lega; (5) un codice dell'elenco riusato dopo una cancellazione a mano da luoghi.json lega il luogo nuovo (piu' prudente, non meno);
  (6) l'elenco e' comune: chi ha i soli dati comuni sa che quei codici sono stati luoghi di una scheda utente (solo codici, nessun indirizzo).
- **L'attesa massima al trasbordo** (K-041). I due massimi (il parametro del regolamento, con la fonte, e il campo dell'azienda) sono dati
  **comuni**, come l'attesa: minuti, codici e la fonte di un regolamento, mai un dato della persona. K-CTR-248 e i massimi in `kzero
  legami-persona` sono comuni e si vedono con qualunque permesso; non dipendono dal tipo del servizio ne' da un dato personale o particolare
  (la scheda persona, il suo contratto e le ore delle schede sono comuni), quindi non dicono niente di riservato e nessuna prova per
  differenza nuova serve. I due file cambiano versione (regolamenti.json 7, aziende.json 6): le versioni di prima si leggono come prima e il
  campo nuovo in una versione di prima e' fermato dallo schema; nuovi semi del fuzzing con il campo (tests/fuzz/semi). **Rischi che
  restano**: nessuno nuovo.
- **I limiti di accesso dei luoghi** (K-044). I limiti di un luogo privato (misure, divieti, cause, periodi) sono dati **comuni** e restano nel file
  normale di un pacchetto chiuso: dicono com'e' la strada, non dove sta la casa ne' chi ci abita. Lo schema rifiuta una nota nei limiti di un
  luogo privato: la spiegazione va nella `nota` del luogo, personale e legata. K-CTR-250 e' comune: porta i codici della scheda, del luogo e dei
  mezzi, le misure, le cause e i giorni, mai le note, l'indirizzo o il codice di una persona; il nome della casa legata solo con i dati personali e i
  particolari insieme; il consiglio del punto di salita e' lo stesso per ogni luogo privato porta a porta, cosi' non dice se ci abita una persona
  delle schede utente. **Rischi che restano**: i limiti comuni accanto al codice della casa, letti con le righe della scheda servizio (gli orari, i
  luoghi pubblici prima e dopo), possono far riconoscere la strada a chi conosce la zona ("una strada stretta senza spazio per girarsi, cinque minuti
  dopo la tale fermata"), e da li' la casa. Scrivere solo i limiti che servono al mezzo, e il codice della casa senza parole che la descrivono.
- **Le librerie del sistema** (libreria C e C++ del compilatore) non sono nell'elenco dei componenti: le aggiorna il
  sistema operativo.

## 5. Consigli per chi usa K-Zero

- **I dati veri fuori dalla cartella del deposito** (K-015): mai dentro la cartella in cui si scarica il deposito di
  K-Zero, nemmeno per una prova veloce e nemmeno chiusi nella cassaforte; una cartella a parte sul PC, con la cifratura
  del disco. Il deposito e' pubblico.
- **I dati veri solo nella cassaforte.** Chiudere il pacchetto (`kzero chiudi`) prima di scriverci dati veri di persone,
  e subito dopo **cancellare la cartella in chiaro**; lo stesso per un'uscita in chiaro, appena richiusa.
- **Password**: una frase lunga (es. quattro o cinque parole che non stanno insieme), diversa da ogni altra password,
  mai scritta nei file del PC. Nessun recupero: tenere **almeno due utenti con tutti i permessi** (es. il titolare e un
  sostituto), cosi' una password persa si sostituisce (`kzero password --per-utente`).
- **Le novita' dell'elenco per mail** (K-020): scrivere i campi direttamente nel terminale (o incollarli), mai in un file di testo
  da passare al programma, e mai come argomenti; la mail del committente resta nella posta in chiaro: seguire le regole
  dell'azienda per la posta.
- **Un utente della cassaforte per persona**, con i soli permessi che servono (es. l'ufficio i soli dati personali).
  Chi lascia l'azienda si toglie subito (`kzero togli-utente`), e poi tutti cambiano la password (il programma lo
  ricorda: K-CTR-098, K-CTR-099). Chi riceve un utente nuovo o una password nuova scritta da un altro la cambia al primo
  uso (K-CTR-100).
- **Un utente per persona** anche sul PC, con la sua password, e il blocco dello schermo quando ci si allontana.
- **Cifratura del disco** del sistema operativo, che **resta necessaria** anche con la cassaforte (copie in chiaro, file
  normali, file di scambio): su Windows BitLocker (Pro) o "Crittografia dispositivo" (Home); su Mac FileVault; su Linux la
  cifratura del disco all'installazione.
- **Copie di sicurezza** regolari, su un supporto separato e cifrato, e ogni tanto la prova di rimetterle a posto. Ora
  contengono la cassaforte cifrata: copiare sempre insieme cassaforte, registro e file normali; una copia si apre con le
  password di quando e' stata fatta.
- **Data di conservazione** realistica alla chiusura; quando i dati non servono piu', `kzero cancella` e cancellare anche
  le copie.
- **Guardare il registro** ogni tanto (`kzero registro`): aperture che non si riconoscono vanno capite.
- **Livello "solo numeri" quando basta**: per i turni, i mezzi, i giri bastano i conteggi per fermata. I nomi e le case
  solo quando servono davvero.
- **Nomi liberi senza dati sulla salute.** Da evitare: "Trasporto al centro diurno", "Disabili Pradello", "Corsa
  carrozzina Rossi", "Turno terapie", una nota "Mario deve andare in dialisi", un codice `S-DIS`. Meglio: "Servizio Valfonda
  3", "Andata Il Faro" (se il luogo non e' sensibile), "Turno 4"; il tipo "disabili" va nel campo apposta, che e' gia'
  riservato. Guardare gli avvisi K-CTR-136, 137 e 138 di `kzero controlla` (K-018) e aggiungere alle parole sulla salute
  dell'azienda (aziende.json versione 4) quelle usate in azienda (nomi di centri, sigle). Un falso allarme si spegne solo con un
  motivo vero.
- **Luoghi sensibili segnati**: un centro diurno, di terapia o di riabilitazione con `"sensibile": true` (luoghi.json,
  versione 2). Un doposcuola di solito no. Il porta a porta: la scelta `porta_a_porta_sensibile` del manifesto (versione
  2) e' dell'azienda ([formato-dati.md](formato-dati.md)).
- **Non mandare pacchetti** per mail o su chiavette se non chiusi; se serve, un pacchetto chiuso (la password detta a voce,
  mai nello stesso messaggio) o un pacchetto "solo numeri".
- **Assistenti AI**: dare solo le uscite di base (senza `--includi-dati-personali` e `--includi-dati-particolari`), mai i
  file di un pacchetto in chiaro ne' le password.
- **Programma**: scaricarlo solo dalla fonte ufficiale e tenerlo aggiornato.

## 6. Cosa fare in caso di violazione

Una violazione e' per esempio: un PC o una chiavetta con un pacchetto rubati o persi, un pacchetto o un'uscita con i nomi
mandati alla persona sbagliata, un'uscita con i dati personali incollata in un servizio esterno, una password della
cassaforte scoperta, aperture nel registro che nessuno riconosce.

1. **Fermare il danno**: cambiare le password (del PC e della cassaforte, `kzero password`), togliere l'utente
   coinvolto (`kzero togli-utente`), chiedere a chi ha ricevuto per sbaglio di cancellare, bloccare il PC a distanza se
   si puo'.
2. **Capire cosa e' coinvolto**: `kzero cassaforte <cartella> --utente ...` dice quanti valori personali e particolari
   ci sono nella cassaforte e chi sono gli utenti; `kzero controlla` (su un pacchetto in chiaro, file per file con
   `--includi-dati-personali`) dice il livello e quanti dati ci sono; `kzero registro` dice chi ha aperto la cassaforte e
   quando. Capire anche se sul supporto perso c'erano **copie in chiaro** (la cartella prima della chiusura, uscite in
   chiaro, stampe) e se una **password** puo' essere stata scoperta. Annotare data, ora, cosa e' successo, chi e'
   coinvolto.
   - **Con i dati nella cassaforte** (e nessuna copia in chiaro, password non scoperte e conformi alle regole) i dati
     persi sono cifrati, cioe' incomprensibili per chi non ha una password: e' il caso dell'art. 34 c. 3 lett. a, in cui
     non serve avvisare le persone. **Lo decide il titolare**, che resta tenuto a documentare la violazione e valuta lui
     la notifica al Garante (art. 33). Se una password puo' essere stata scoperta, cambiarla subito su una copia buona e
     trattare la violazione come se i dati fossero in chiaro.
3. **Avvisare**:
   - l'azienda che tratta i dati **per conto di altri** (es. i dati degli alunni per conto della Provincia) informa
     **subito il titolare**, senza ingiustificato ritardo (art. 33 c. 2): e' il titolare che decide se e come notificare
     al Garante, entro 72 ore da quando lo sa (art. 33 c. 1), e se avvisare le persone (art. 34);
   - per i dati di cui l'azienda e' titolare (es. i propri dipendenti) l'azienda valuta lei e, se serve, notifica al
     Garante entro 72 ore e avvisa le persone.
4. **Documentare** la violazione anche quando non va notificata: il titolare documenta ogni violazione (art. 33 c. 5), e
   l'azienda che tratta per conto di altri gli da' i fatti che servono.

I tempi e i modi esatti li conferma il RPD del titolare.
