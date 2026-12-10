# K-Zero

Prima di tutto: controllo del modello (REGOLE.md, "Controllo del modello"). Se il modello o l'effort del mandato non e' quello in esecuzione, fermati e dillo prima di usare qualunque strumento.

K-Zero e' universale: aziende, consorzi ed enti di ogni dimensione e di ogni paese; ALP e' il primo caso di prova.

Software di pianificazione flotta: servizi di linea, handicap, scolastici, NCC, promiscui.
Si parte da ALP (3 minibus + 1 auto) e si deve poter crescere fino a 500 mezzi e oltre.

## Confini
- IMPORTANTE: questo repository riguarda SOLO K-Zero. Sullo stesso account GitHub esiste un
  progetto musicale separato: non leggerlo, non modificarlo, non citarlo, non mescolare file.
- IMPORTANTE (supervisore, 5/11 e 8/11), deposito pubblico: il deposito e' pubblico dal 5/11/2026. Nessun dato vero che
  non sia gia' pubblico (di ALP o di altri: persone, passeggeri, mezzi e targhe, codici interni, orari interni, file del
  consorzio) entra nel deposito, nemmeno cifrato in una cassaforte: i dati veri restano solo sul PC del supervisore, fuori
  dalla cartella del deposito. I dati pubblici vanno bene (luoghi, linee e fermate del trasporto pubblico, leggi e
  regolamenti con la loro fonte). Pacchetti e casi di prova solo con dati inventati (piu' i dati pubblici, come R-TN).
  Nei testi nuovi, nei messaggi dei commit, nei titoli delle proposte, nei resoconti e nei messaggi all'arbitro mai i
  quattro nomi che il K-015 ha tolto (nell'ordine a-d dei messaggi del controllo): si scrivono "ALP", "il supervisore",
  "il consorzio" (nei codici esterni il sistema "Consorzio"), "l'azienda del trasporto pubblico provinciale" (nei codici
  esterni il sistema "Trasporti Provinciali"). La storia prima del 5/11 resta com'e'. Reti, che non sostituiscono la
  regola (docs/sicurezza.md): .gitignore, la prova `deposito` e il controllo GitHub di titolo, descrizione e commit delle
  proposte.
- IMPORTANTE (K-016): nel deposito i testi sono UTF-8; i binari solo dall'elenco dei binari ammessi (oggi i file .kzc e
  .kzr dentro tests/ ed esempi/; l'elenco sta in tests/strumenti/deposito.cpp), che si allarga solo con un mandato. Un
  testo scritto in un'altra codifica (es. UTF-16 da un programma di Windows) si salva di nuovo in UTF-8. Un byte zero in
  un testo solo nelle cartelle dell'elenco dei byte zero ammessi (oggi tests/fuzz/; stesso file), che si allarga solo con
  un mandato.

## Ruoli
- Il supervisore: decide le regole del mestiere e approva i risultati.
- Claude Code: programmatore, unico che scrive nel repository GitHub.
- Claude in chat (progetto K-Zero): arbitro. Rivede piani e modifiche, non scrive codice nel repository.

## Come si salvano le modifiche
- IMPORTANTE (K-016): niente salvataggi diretti su main. Ogni modifica, anche di soli documenti (DIARIO.md, REGOLE.md,
  DECISIONI.md, altre note), va su un ramo di lavoro e in una proposta (pull request), e si annota nel diario.
- Programma (codice, CMakeLists.txt, prove) e CLAUDE.md: proposta, poi controllo dell'arbitro, poi il supervisore approva
  con Merge.
- Solo documenti: la proposta ha un titolo che lo dice (es. "Documenti: ...") o il codice del mandato; la unisce il
  supervisore quando i quattro controlli sono verdi (compila-e-prova, sanitizer e fuzzing del "Controllo",
  titolo-descrizione-e-commit dei "Nomi della proposta"); l'arbitro la guarda quando il supervisore lo chiede.
- Non unire mai una proposta da solo.
- Perche': il supervisore rende obbligatori su main la proposta e i controlli verdi, quindi un salvataggio diretto verrebbe
  rifiutato, e cosi' anche i messaggi dei documenti passano dal controllo dei nomi.
- IMPORTANTE (supervisore, 5/11): ogni resoconto per l'arbitro (es. K-013-resoconto-per-l-arbitro.md) e ogni documento utile al
  progetto si consegna al supervisore sempre come file da scaricare (non solo come testo nel messaggio), con il suo nome: il
  supervisore lo mette nella cartella giusta del suo PC (i resoconti in `C:\Users\BULLFROG\Desktop\LAVORO\K-ZERO\K-ZERO CC`).
  Una sessione nel cloud non raggiunge il PC del supervisore: mai dire "salvato sul PC" se non lo e'. Solo se la sessione gira
  sul PC del supervisore (o la cartella e' collegata) il file si scrive anche direttamente li'.

## Comandi
- Compilare: `cmake -S . -B build && cmake --build build`
- Descrizione completa del programma (comandi, parametri, schemi, errori): `./build/kzero descrivi`
  (per i programmi e le AI: `./build/kzero descrivi --formato json`)
- Versione: `./build/kzero versione`
- Controllo di un pacchetto dati (formato in docs/formato-dati.md, problemi K-CTR in docs/controlli.md):
  `./build/kzero controlla <cartella>` (es. `./build/kzero controlla esempi/demo`; `--formato json`;
  uscita 1 se ci sono errori nei dati, gli avvisi non bloccano)
- Stampa di prova con il pacchetto dimostrativo esempi/demo (dati inventati): `./build/kzero dimostrazione`
  (`--formato json`; `--includi-dati-personali` e `--includi-dati-particolari` per vedere i dati nascosti)
- Giornata di un giorno (turni, chi li fa, mezzi, corse e attivita', turni scoperti o senza mezzo):
  `./build/kzero giornata <cartella> --data AAAA-MM-GG [--persona CODICE | --mezzo CODICE]`
  (es. `./build/kzero giornata esempi/demo --data 2026-10-22 --persona P-C`; `--formato json`; con errori nei dati
  non mostra nulla e rimanda a kzero controlla, errore K-ERR-018; gli errori del piano degli orari non bloccano)
- Orari di lavoro (K-011) di un giorno o di un periodo (tempi per categoria, lavoro per regime, riposi, leggi che valgono e
  perche', rientri, problemi): `./build/kzero ore <cartella> (--data AAAA-MM-GG | --dal AAAA-MM-GG --al AAAA-MM-GG)
  [--persona CODICE]` (es. `./build/kzero ore esempi/demo --dal 2026-11-09 --al 2026-11-15 --persona P-A`; `--formato
  json`; pacchetto di prova degli orari: tests/esempi/k011-orari, che resta alle versioni 2 del K-011; dal K-012 pacchetto
  di prova dei servizi, rifatto sul demo di oggi: tests/esempi/k012-servizi, con tests/strumenti/genera_k012.py)
- Cassaforte dei dati personali (K-010, docs/cassaforte.md): `./build/kzero chiudi <cartella in chiaro> --scrivi <cartella
  nuova> --utente CODICE --conservazione AAAA-MM-GG`; poi ogni comando su un pacchetto chiuso vuole `--utente CODICE` e la
  password (dal terminale senza eco, oppure dall'ingresso standard con `--password-da-ingresso`; mai come parametro ne' in
  una variabile d'ambiente). Altri comandi: `cassaforte`, `registro`, `esporta` e `richiudi` (correggere i dati),
  `aggiungi-utente`, `togli-utente`, `password`, `conservazione`, `cancella`; quelli che cambiano la cassaforte vogliono
  `--scrivi <cartella del pacchetto>`. Copia congelata della versione 1 con le password di prova: tests/esempi/k010-cassaforte.
- Elenco utenti del committente (K-019, docs/formato-dati.md `profili_elenchi.json` ed `elenco_utenti.json`): `./build/kzero
  leggi-elenco <file.xlsx> <pacchetto chiuso> --profilo CODICE --anno-scolastico 2026-2027 --elenco completo|parziale --utente
  CODICE [--scrivi <pacchetto chiuso>]` (senza `--scrivi` anteprima; `--scrivi` = la stessa cartella); `./build/kzero sblocco
  <pacchetto chiuso> --utente-elenco U-000001 --tratta SIGLA (--riferimento "..." --data AAAA-MM-GG | --togli) --utente CODICE
  --scrivi <pacchetto chiuso>`. Prove con dati inventati: tests/esempi/k019-elenco (profili, testi da cui le prove costruiscono i
  file .xlsx con tests/xlsx_prove.hpp e build/tests/crea_xlsx; nessun .xlsx nel deposito).
- Modifiche a mano dell'elenco (K-020, docs/formato-dati.md "Modifiche a mano dell'elenco"): `./build/kzero aggiungi-in-elenco
  <pacchetto chiuso> --profilo CODICE [--anno-scolastico 2026-2027]`, `cambia-in-elenco`, `togli-da-elenco`, `rimetti-in-elenco`,
  `cancella-da-elenco` (questi con `--utente-elenco U-000001`), sempre con `--riferimento "..." --data AAAA-MM-GG --utente CODICE
  [--scrivi <pacchetto chiuso>]`; i valori dei campi sull'ingresso standard (`campo: valore`, una riga per campo, dopo la password),
  mai come argomenti. Prove: tests/test_elenco_a_mano.cpp; elenco della versione 2 di prova: tests/esempi/k020-elenco.
- Schede dei servizi del committente (K-021, docs/formato-dati.md `profili_schede.json` e `schede_servizi.json`): `./build/kzero
  leggi-schede <file.xlsx> <pacchetto chiuso> --profilo CODICE --contratto CODICE --data AAAA-MM-GG --riferimento "..." --utente CODICE
  [--validita attivazione|presa-in-carico|AAAA-MM-GG] [--validita-scheda "NR=valore;NR=valore"] [--scrivi <pacchetto chiuso>]` (senza
  `--scrivi` anteprima); `./build/kzero togli-scheda <pacchetto chiuso> --scheda CODICE-o-ID --riferimento "..." --data AAAA-MM-GG
  --utente CODICE [--tutte] [--scrivi <pacchetto chiuso>]`. Prove con dati inventati: tests/esempi/k021-schede (profilo e testi dei
  tre fogli, da cui le prove costruiscono il file .xlsx; `build/tests/crea_xlsx --fogli`). Dal K-024 il tipo per scheda (regole del
  profilo alla versione 3) e il numero dei disabili: prove con dati inventati in tests/esempi/k024-schede. Dal K-026 il mezzo della scheda
  (colonna "Mezzo" del profilo alla versione 4, la targa): prove con dati inventati in tests/esempi/k026-schede.
- Punti degli utenti dell'elenco (K-027, docs/formato-dati.md "Punti degli utenti", `stradari.json`): `./build/kzero proponi-punti <pacchetto
  chiuso> --dal AAAA-MM-GG [--utente-elenco U-000001] [--tratta SIGLA] [--tutti] --utente CODICE` (legge soltanto: candidati e righe pronte);
  `./build/kzero conferma-punti <pacchetto chiuso> --dal AAAA-MM-GG` (le righe pronte sull'ingresso standard, dopo la password) e
  `./build/kzero assegna-punto <pacchetto chiuso> --utente-elenco U-000001 --tratta SIGLA --dal AAAA-MM-GG` (righe `punto: <scheda> / <luogo>
  [/ <volta>] [/ <giorni>]`, `consenso: ...` o `nessuno`), `./build/kzero non-frequenta ... --utente-elenco U-000001 --dal AAAA-MM-GG [--al
  ...] [--tratta SIGLA] [--fino-al ... | --togli]` (`motivo: ...`, `nota: ...`), sempre con `--riferimento "..." --data AAAA-MM-GG --utente
  CODICE [--scrivi <pacchetto chiuso>]`; `kzero sblocco` anche con `--giorni lunedi,mercoledi`, `--dal`, `--al`, `--fino-al` e `--a-voce`
  (`chi: ...` sull'ingresso); `./build/kzero confronta-schede <cartella> [--scheda CODICE-o-ID] [--dal ... --al ...]` (il confronto, che fa
  anche kzero controlla). Prove con dati inventati: tests/esempi/k027-punti (quattro schede, otto alunni, lo stradario),
  tests/test_punti.cpp e le prove `punti_*` sul programma (tests/programma/prepara_k027.cmake).
- Posti liberi per giro (K-028, docs/formato-dati.md `giri.json` e "Posti liberi per giro"): `./build/kzero posti-liberi <cartella> [--scheda
  CODICE-o-ID] [--dal ... --al ...]` (il resoconto per la Provincia, legge soltanto; `--formato json`); `./build/kzero limite-posti <pacchetto
  chiuso> (--mezzo CODICE | --servizio NUMERO --committente CODICE | --scheda CODICE-o-ID --giro N) --dal AAAA-MM-GG [--al ...]` (riga `posti:
  15` e `nota: ...` sull'ingresso standard, dopo la password) e `./build/kzero scelta-giro <pacchetto chiuso> --scheda CODICE-o-ID --giro N --dal
  AAAA-MM-GG [--al ...]` (righe `strada: secondo_giro|mezzo_piu_grande|salgono_tutti` e `mezzo: CODICE`), sempre con `--riferimento "..." --data
  AAAA-MM-GG --utente CODICE [--scrivi <pacchetto chiuso>]`, oppure `--fino-al` (chiude) o `--togli --dal` (toglie). Prove con dati inventati:
  tests/esempi/k028-posti (nove schede, sedici utenti, un mezzo da 17 posti), tests/test_posti.cpp e le prove `posti_*` sul programma
  (tests/programma/prepara_k028.cmake).
- Schede della ditta e proposte (K-029, docs/formato-dati.md `schede_ditta.json`): `./build/kzero nuova-scheda-ditta <pacchetto chiuso>
  --contratto CODICE [--copia SCHEDA [--versione N]]` (da zero i valori sull'ingresso standard, `campo: valore`, dopo la password),
  `./build/kzero cambia-scheda-ditta ... --scheda SD-000001 [--versione N]` (a pezzi; su una versione accettata, respinta o ritirata apre una
  versione nuova), `./build/kzero stato-scheda-ditta ... --scheda SD-000001 (--stato mandata|accettata|respinta|ritirata [--dal AAAA-MM-GG] |
  --togli)`, `./build/kzero lega-scheda-ditta ... --scheda SD-000001 --committente SCHEDA [--dal ...] [--togli]`, `./build/kzero quale-vale ...
  --scheda SD-000001 --committente SCHEDA --dal ...` (`vale: ditta|committente`), `./build/kzero togli-scheda-ditta ... --scheda SD-000001
  [--tutte]`, sempre con `--riferimento "..." --data AAAA-MM-GG --utente CODICE [--scrivi <pacchetto chiuso>]`; legge soltanto: `./build/kzero
  schede-ditta <cartella>` e `./build/kzero riepilogo-scheda <cartella> --scheda SCHEDA [--versione N] [--confronta SCHEDA [--versione-confronto
  N]] [--dal ... --al ...]` (il testo da copiare; `--includi-dati-personali` per i nomi). Prove con dati inventati: tests/esempi/k029-ditta (un
  comune inventato con il suo contratto, sul pacchetto del K-028), tests/test_schede_ditta.cpp e le prove `ditta_*` sul programma.
- Schede persona (K-031, docs/formato-dati.md `profili_schede_persona.json` e `schede_persona.json`): `./build/kzero leggi-schede-persona
  <file.xlsx> <pacchetto chiuso> --profilo CODICE --contratto CODICE --data AAAA-MM-GG --riferimento "..." --utente CODICE [--validita ...]
  [--validita-scheda "Numero=valore;..."] [--stessa-persona "Numero=Numero;Numero=PT-000001"] [--scrivi <pacchetto chiuso>]` (senza
  `--scrivi` anteprima; titoli su una o due righe e caselle unite dal profilo); a mano, sempre con `--riferimento "..." --data AAAA-MM-GG
  --utente CODICE [--scrivi <pacchetto chiuso>]` e i valori sull'ingresso standard dopo la password: `./build/kzero nuova-scheda-persona ...
  --contratto CODICE [--persona PT-000001]`, `cambia-scheda-persona ... --scheda SP-000001 --dal AAAA-MM-GG`, `togli-scheda-persona ... --scheda
  SP-000001 [--tutte]`, `stessa-persona ... --persona PT --come PT [--no]`, `cambia-persona ... --persona PT` (`nome: ...`), `orario-persona` e
  `chi-fa-viaggio ... --scheda SP --dal AAAA-MM-GG [--togli]`, `sospendi-schede-persona ... (--scheda SP | --persona PT | --luogo L) --dal ... --al
  ... [--togli]` (`motivo: ...`), `consegna-persona ... --persona PT --dal ... --al ... [--togli]`; legge soltanto: `./build/kzero schede-persona
  <cartella> [--contratto ...] [--persona PT] [--scheda SP] [--data AAAA-MM-GG]`. Prove con dati inventati: tests/esempi/k031-persone (il file
  nella forma vera: due righe dei titoli, caselle unite in tests/esempi/k031-persone/unioni.txt), tests/test_schede_persona.cpp e le prove
  `persone_*` sul programma (tests/programma/prepara_k031.cmake).
- Finestre dei centri e calendario (K-032, docs/formato-dati.md "Finestre dei centri"): `./build/kzero deroga-persona <pacchetto chiuso>
  --scheda SP-000001 --dal AAAA-MM-GG --al AAAA-MM-GG` (righe `giorni: ...`, `dalle: ...`, `alle: ...`, `motivo: ...`, `autorizzata da: ...`
  sull'ingresso standard, dopo la password; `--togli --dal AAAA-MM-GG` la toglie), sempre con `--riferimento "..." --data AAAA-MM-GG --utente
  CODICE [--scrivi <pacchetto chiuso>]`; `kzero orario-persona` rifiuta un orario fuori dalla finestra (K-ERR-071); `kzero schede-persona`
  mostra il luogo che conta, le finestre e, con i dati particolari, le deroghe. Prove con dati inventati: tests/esempi/k032-finestre
  (aggiunte.json e schede.tsv sopra il pacchetto del K-031), tests/test_finestre.cpp e le prove `finestre_*` sul programma
  (tests/programma/prepara_k032.cmake).
- Casa e punto della persona (K-033, docs/formato-dati.md "Casa e punto della persona"): `./build/kzero casa-persona <pacchetto chiuso>
  --persona PT-000001 --dal AAAA-MM-GG` (righe `casa: CODICE` con `via: ...`, `civico: ...`, `frazione: ...`, `comune: ...`, `cap: ...`,
  `coordinate: lat, lon` per un codice nuovo, oppure `casa: nessuna`), `./build/kzero indirizzo-casa ... --casa CODICE` (le righe
  dell'indirizzo, a pezzi), `./build/kzero indirizzo-visto ... --scheda SP-000001 [--versione N] [--togli]`, `./build/kzero punto-persona
  ... --persona PT-000001 --dal AAAA-MM-GG --al AAAA-MM-GG` (righe `verso: andata|ritorno`, `luogo: CODICE`, `giorni: lunedi`, `documento:
  ...`, `autorizzata da: ...`, `consegna: nessuno`) oppure `--punto PU-000001 [--togli | --fino-al AAAA-MM-GG]`, e `kzero consegna-persona
  ... --dal ... --fino-al ...` (accorcia), sempre con `--riferimento "..." --data AAAA-MM-GG --utente CODICE [--scrivi <pacchetto chiuso>]`
  e le righe sull'ingresso standard dopo la password. Prove con dati inventati: tests/esempi/k033-casa (il regolamento R-OBB "obbligatorio" e
  il contratto CT-OBB sopra il pacchetto del K-032), tests/test_casa_punto.cpp e le prove `casa_*`, `punto_*`, `consegna_*` sul programma
  (tests/programma/prepara_k033.cmake).
- Legami persona -> scheda servizio (K-034, docs/formato-dati.md "Legami persona -> scheda servizio"): `./build/kzero proponi-legami <cartella>
  --dal AAAA-MM-GG [--scheda SP | --persona PT] [--tutti]` (legge soltanto: candidati e righe pronte); `./build/kzero conferma-legami <pacchetto
  chiuso> --dal AAAA-MM-GG` (le righe pronte sull'ingresso standard, dopo la password) e `./build/kzero lega-persona <pacchetto chiuso> --scheda
  SP-000001 --dal AAAA-MM-GG` (righe `regola: <scheda> / <luogo> [/ volta] -> <luogo> [/ volta] [/ lunedi, martedi]` o `nessuno`; `--togli`,
  `--fino-al AAAA-MM-GG`), sempre con `--riferimento "..." --data AAAA-MM-GG --utente CODICE [--scrivi <pacchetto chiuso>]`; legge soltanto:
  `./build/kzero legami-persona <cartella> [--scheda SP | --persona PT] [--dal ... --al ...]`. Prove con dati inventati: tests/esempi/k034-legami
  (le schede del committente sopra il pacchetto del K-029), tests/legami_prove.hpp, tests/test_legami.cpp e le prove `legami_*` sul programma
  (tests/programma/prepara_k034.cmake).
- Finestre sull'ora della scheda legata (K-035, docs/formato-dati.md "Finestre dei centri"): `kzero legami-persona` mostra per ogni periodo in
  cui il legame vale l'esito della finestra del centro sull'ora della scheda (la deroga solo con i dati particolari) e `kzero controlla` gli
  avvisi K-CTR-219 variante 2 e K-CTR-220 varianti 2 e 3. Prove con dati inventati: tests/esempi/k035-finestre (sopra la base del K-034),
  tests/finestre_scheda_prove.hpp, tests/test_finestre_scheda.cpp, le prove `finestre_scheda_*` sul programma (tests/programma/prepara_k035.cmake)
  e la prova per differenza obbligatoria con ogni utente della cassaforte (tests/programma/differenza_k035.cmake).
- Eseguire le prove: `ctest --test-dir build --output-on-failure`
- Controllo del deposito pubblico (K-015: i quattro nomi in nessun file, nessun file di dati ne' manifesto di un pacchetto
  fuori da tests/ ed esempi/; K-016: solo testi UTF-8 e binari ammessi, cartelle saltate uguali a quelle di .gitignore):
  `ctest --test-dir build -L deposito --output-on-failure`; il messaggio dice file, riga e quale nome (a-d), mai il nome.
  Prima di aprire una proposta anche il titolo, la descrizione (scritta in un file fuori dalla cartella del deposito, es.
  ../descrizione.md) e i messaggi dei commit nuovi (lo stesso controllo che fa GitHub): `TITOLO="K-xxx: ..."
  DESCRIZIONE="$(cat ../descrizione.md)" tests/strumenti/controlla_proposta.sh build/tests/controlla_deposito origin/main
  HEAD` (senza descrizione `DESCRIZIONE=""`).
- Le prove sugli schemi JSON (`schema.*`) richiedono lo strumento standard check-jsonschema (versioni e
  impronte fissate), da installare prima di configurare in un ambiente Python dedicato:
  `python3 -m venv ~/.kzero-strumenti && ~/.kzero-strumenti/bin/pip install --require-hashes -r tests/strumenti/check-jsonschema.txt`
  e poi `export PATH=~/.kzero-strumenti/bin:$PATH`. Senza lo strumento quelle prove non vengono registrate
  (CMake lo segnala); il controllo GitHub le rende obbligatorie (`-DKZERO_SCHEMI_OBBLIGATORI=ON`).
- Prove con i sanitizer (AddressSanitizer e UndefinedBehaviorSanitizer, si fermano al primo problema; clang come nel
  controllo GitHub; su Ubuntu serve il pacchetto libclang-rt-18-dev): `CC=clang CXX=clang++ cmake -S . -B build-san -DKZERO_SANITIZER=ON -DKZERO_WERROR=ON
  -DCMAKE_BUILD_TYPE=RelWithDebInfo && cmake --build build-san && ctest --test-dir build-san --output-on-failure`. Con il
  sanitizer la prova per differenza del piano del K-017 (test_unione, `PianoSenzaParticolari*`) fa solo una parte delle
  varianti: per ogni servizio il suo tipo e quello dopo nell'elenco, S-LIN-B610 e i casi mirati (mezzo abituale,
  sovrapposizione, mezzo a bordo, secondo autista) tutti i tipi; lo sa dalla costruzione (KZERO_SANITIZER), mai da una
  variabile d'ambiente, e scrive quali varianti ha fatto. Nella costruzione normale tutte le varianti.
- Fuzzing (prove con dati casuali e deformati, libFuzzer, solo clang; su Ubuntu serve il pacchetto libclang-rt-18-dev):
  `CC=clang CXX=clang++ cmake -S . -B build-fuzz -DKZERO_FUZZ=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo &&
  cmake --build build-fuzz --target fuzz_pacchetto fuzz_parametri fuzz_date_e_orari fuzz_cassaforte fuzz_elenco rigioca_fuzz`
  (rigioca_fuzz prepara i semi della cassaforte, con chiavi nuove a ogni giro, e quelli dell'elenco e delle schede dai testi delle
  prove), poi
  `tests/fuzz/fuzz.sh build-fuzz <secondi per bersaglio> [cartella di lavoro] [bersagli]` (50 bersagli: `pacchetto-<file>`,
  `parametri`, `date-e-orari` e, dal K-010, `cassaforte`, `cassaforte-voci`, `registro`, `registro-voci`, `password`; dal K-019
  `elenco-archivio`, `elenco-foglio`, `elenco-righe`; dal K-020 `elenco-campi`; dal K-021 `schede-righe` e i file `profili_schede.json` e `schede_servizi.json`;
  dal K-027 `punti-campi` e i file `elenco_utenti.json` e `stradari.json`; dal K-028 `giri-campi` e il file `giri.json`; dal K-029
  `ditta-campi` e il file `schede_ditta.json`; dal K-031 `persone-righe`, `persone-campi` e i file `profili_schede_persona.json` e
  `schede_persona.json`, e le caselle unite in `elenco-foglio`; dal K-032 le righe di `kzero deroga-persona` in `persone-campi`; dal K-033 le
  righe della casa, dell'indirizzo e del punto in `persone-campi` e i file `luoghi.json` e `schede_persona.json` alla versione 3; dal K-034 le
  righe dei legami in `persone-campi` e il file `schede_persona.json` alla versione 4; nel
  controllo GitHub 20 secondi; in locale a lungo, es. `KZERO_FUZZ_PARALLELI=4
  tests/fuzz/fuzz.sh build-fuzz 3600 ~/kzero-fuzz`). Un guasto lascia il file che lo provoca in
  `<lavoro>/guasti/<bersaglio>/`: si corregge e il file va in `tests/fuzz/casi/<bersaglio>/` (diventa una prova normale).
- Sicurezza (cosa protegge K-Zero, rischi, consigli, violazioni): docs/sicurezza.md; elenco dei componenti esterni:
  docs/componenti.cdx.json (CycloneDX), da aggiornare a ogni libreria nuova o cambiata (una prova lo controlla).

## Principi guida
- IMPORTANTE (supervisore, 13/10): K-Zero non si calibra su un'azienda ed e' personalizzabile dall'azienda il piu'
  possibile. L'organizzazione (rotazioni, giorni, chi fa cosa, nomi, tipi di attivita', assenze, fermi,
  competenze, impostazioni) la scrive e la cambia l'utente nei dati; il programma la registra, la controlla e
  piu' avanti la proporra', ma non decide niente da solo e ogni scelta dell'utente vince. ALP e' solo un
  esempio nei dati.
- IMPORTANTE (supervisore, risposta 43), domande e AI: le domande all'utente le fara' il programma stesso, a scelta multipla,
  senza AI, con le risposte salvate nei dati. Un assistente AI e' solo un aiuto facoltativo e di base non riceve ne'
  nomi ne' dati sulla salute (le uscite di base sono gia' filtrate).
- IMPORTANTE (K-011): le regole sugli orari sono dati (legge, contratto collettivo, azienda, persona); il programma conosce
  solo i tipi di regola; la legge certa e' un errore, quella da confermare un avviso; senza dati mai "regolare".
- IMPORTANTE (supervisore, 18/10), sicurezza: il programma lavora sul PC e oggi nessun comando usa la rete; quando
  servira' (es. le distanze da Google Maps) lo fara' solo un adattatore separato, acceso con un parametro
  esplicito, che manda fuori il minimo (coordinate, mai nomi o altri dati delle persone), con un suo mandato.
  Non scrive file senza --scrivi; controlla ogni dato in ingresso con limiti di buon senso e rifiuta i file
  malformati senza bloccarsi; conserva il minimo dei dati personali. I dati veri entrano solo dopo la sicurezza di base
  (K-009) e la cassaforte dei dati personali (K-010: cifratura, utenti e permessi, registro degli accessi). Dettagli e
  rischi che restano: docs/sicurezza.md e docs/cassaforte.md.

## Regole di lavoro
- IMPORTANTE: K-Zero è un software professionale: stabile, solido, preciso.
  Niente pezze né scorciatoie: solo soluzioni che durano nel tempo.
  Se una soluzione rapida e una solida divergono, scegli la solida e spiega perché.
- IMPORTANTE: Il supervisore non e' un tecnico. Spiegazioni in italiano semplice, brevi, senza gergo.
- Prima di dire "fatto": compilare senza warning, eseguire, mostrare l'output.
- Ogni modifica va annotata in DIARIO.md. Le scelte di fondo vanno in DECISIONI.md.
- Le regole del mestiere sono in REGOLE.md: leggerle prima di toccare il calcolo.
- Ogni lavoro nasce da un mandato con codice K-xxx (es. K-005).
  Il codice va nel titolo della proposta e nella riga del DIARIO.

## Scelte tecniche
- C++17, CMake 3.25 o successivo, Google OR-Tools (non ancora collegato).
- Orari in minuti dalla mezzanotte, distanze in km.
- Fonte delle distanze intercambiabile: Google Maps per ALP, OSRM per la scala provinciale.
- Un solo modello dati per 4 o 500 mezzi; cambia solo il metodo di calcolo.
- Tre piani (docs/architettura.md): nucleo in src/nucleo (modello, regole, calcolo: niente stampa, niente
  riga di comando); API in src/api (il contratto: riga di comando con uscita testo/JSON); adattatori sopra l'API.
- Librerie con versione e impronta fissate: CLI11 2.7.2 (parametri), nlohmann/json 3.12.0 (JSON),
  GoogleTest 1.15.2 (prove), valijson 1.1.3 (controllo dei dati con gli schemi; fissata con l'impronta del commit);
  dal K-019 miniz 3.1.2 (archivi ZIP dei file .xlsx, solo lettura in memoria) ed Expat 2.8.5 (XML, senza DTD ne' entita');
  dal K-010 libsodium 1.0.22 (cifratura, solo le sue primitive come le documenta), utf8proc 2.11.3 (normalizzazione delle
  password) e l'elenco delle password comuni di SecLists (fissato con il commit e l'impronta del file).
- Dati: pacchetto = cartella con manifesto e un file JSON per tipo di dato (docs/formato-dati.md); schemi in
  docs/schema, incorporati nel programma insieme al pacchetto esempi/demo.
- Nessun valore di regola e nessun nome di committente nel codice: le regole di un territorio o di un
  committente stanno nei regolamenti (dati), le parole di un'azienda sono solo nomi nei dati.

### Principi uomo + AI (valgono per ogni comando)
- Un solo eseguibile `kzero` con comandi: `kzero <comando> [parametri]`, il comando sempre per primo.
  Nessuna funzione raggiungibile solo da un menu.
- Comandi e parametri si dichiarano una volta sola, nella tabella di src/api/comandi.cpp:
  da li' nascono la lettura dei parametri e `kzero descrivi`.
- `--formato testo` (italiano chiaro, predefinito) oppure `--formato json`.
- Ogni uscita JSON contiene "schema" e "schema_versione". Schemi in docs/schema/ (JSON Schema draft-07),
  file `docs/schema/<schema>.v<schema_versione>.schema.json`. Se la forma di un'uscita cambia:
  nuova schema_versione e nuovo file di schema.
- Errori: codice fisso K-ERR-nnn, messaggio in italiano, posizione (file, riga, colonna) quando esiste.
  In modalita' json anche l'errore e' JSON. Elenco completo in docs/errori.md (una prova lo confronta
  con il programma). Un nuovo errore prende il codice successivo; un codice non si riusa mai.
- Il risultato va sull'uscita standard, gli errori sull'uscita di errore; con un errore il risultato resta vuoto.
- Codici di uscita: 0 riuscito, 1 errore nei dati, 2 errore nei parametri, 3 errore interno.
- Stesso input = stesso output: ordinamenti stabili, nessun uso dell'orologio o del caso.
  Ogni comando che dipende da una data la riceve come parametro (`--data AAAA-MM-GG`).
- Di base nessun comando scrive file; per scrivere serve `--scrivi <percorso>`.
- Eccezioni della cassaforte (K-010), le uniche: l'orologio (ora delle voci del registro, scadenza della data di
  conservazione), il caso (chiavi, sali, nonce: le uscite restano uguali, i byte della cassaforte no) e le scritture del
  registro degli accessi senza `--scrivi`. Nessun parametro cambia l'ora; un'ora fissa e Argon2id leggero solo nelle prove
  interne (accesso::Ambiente), mai nel programma kzero. I comandi che cambiano la cassaforte vogliono `--scrivi`.
- Tre classi di dati, marcate campo per campo negli schemi ("x-kzero-classe"): comuni, personali (nomi,
  indirizzi, case, punti porta a porta, motivi scritti a mano), particolari (salute: esigenze, carrozzine,
  assistente necessario, servizio per disabili); dal K-012 nome e nota di un committente privato sono personali (legati
  se un suo servizio va in un luogo sensibile, regola in LegameSensibile). Nelle uscite, testo e JSON allo stesso modo: di base i
  personali sono sostituiti dal codice e i particolari diventano "riservato"; si vedono solo con
  `--includi-dati-personali` e `--includi-dati-particolari`, e con un pacchetto chiuso solo entro i permessi dell'utente
  (oltre i permessi e' un errore K-ERR, mai un'uscita filtrata in silenzio). Vale anche nei messaggi, nelle posizioni (mai dentro un
  dato personale o particolare: si fermano all'elemento comune piu' vicino, regola ricavata dagli schemi) e nei
  problemi stessi (ogni controllo K-CTR dichiara cosa rivela; quelli sui dati sulla salute di base si contano
  soltanto). Con i nomi dei passeggeri o le loro case e senza i dati particolari, il legame con un luogo sensibile e'
  riservato in tutto l'insieme che l'uscita lega (il messaggio, servizi e corse, l'intera giornata): una regola sola,
  `LegameSensibile` in src/api/riservatezza.hpp. Dal K-010 segue i permessi, non i parametri, e nome e casa di chi va in
  un luogo sensibile sono dati particolari in tutte le uscite (DECISIONI.md). Dal K-013, senza i dati particolari (permesso o
  parametro) negli orari e' riservato tutto quello che dipende dal tipo di servizio delle corse: i regimi che ne dipendono
  (lo dicono i dati, `kind_dependence` nel nucleo), il lavoro che contano, il contratto e i loro problemi (contati soltanto,
  `Problem::by_service_kind` e `dal_tipo` nel catalogo), con una riga fissa per persona; ogni nuova uscita degli orari passa
  da li' e la prova per differenza (tests/test_unione.cpp) lo controlla. Dal K-014 vale anche per i requisiti che dipendono
  dal tipo (usi dei mezzi, autorizzazione del committente, vincolo di destinazione, condizioni dei regolamenti:
  `kind_requirements` nel nucleo): i loro problemi si contano soltanto e, se il pacchetto ne ha uno, di ogni turno scoperto o
  senza mezzo si vede il fatto ma non il perche', con lo stesso testo per ogni causa (scelta A del supervisore,
  `motivo_dei_turni_riservato` in src/api/riservatezza.hpp); ogni nuovo requisito o uscita sul piano passa da li'.
- Cassaforte (K-010): i dati personali e particolari veri stanno solo nella cassaforte del pacchetto; ogni nuovo lettore
  (es. il file del consorzio) li scrive solo li', mai in file in chiaro. Dati decifrati mai su disco ne' in file temporanei
  (l'unica eccezione e' l'uscita in chiaro esplicita di `kzero esporta --scrivi`). Ogni nuova uscita prende la visibilita'
  dai permessi e dai parametri insieme; un controllo o un calcolo che ha bisogno di una classe che l'utente non puo'
  aprire dice "non verificato", mai un risultato fatto su dati mancanti. Ogni apertura scrive prima la voce del registro:
  senza voce, nessun dato.
- IMPORTANTE (K-017): il tipo di un servizio o di un gruppo che l'utente non puo' leggere e' "non noto" (`MaybeKnown`) e non
  diventa mai un altro tipo. Ogni requisito che dipende dal tipo (oggi `kind_requirements`, e i regimi degli orari) con il tipo
  non noto si valuta per ogni tipo dello schema (`possible_kinds`): uguale per tutti = certo, diverso = non verificato; mai un
  tipo ricavato da altri dati (codici esterni, nomi, gruppi). Un fatto che dipende da un risultato non verificato non e'
  verificato. Ogni nuovo requisito del tipo e ogni nuova uscita del piano seguono questa regola (giornata e controlla:
  `ShiftDay::*_verified`, `Problem::unverified`).
- Ogni nuova uscita, messaggio, posizione o registro passa dal filtro delle classi; nessun dato personale nei registri
  del programma. La lettura dei file e' blindata (solo file normali dentro la cartella del pacchetto, mai oltre il
  massimo di byte): ogni nuovo lettore di file esterni (es. il file del consorzio) la usa.
- Testi comuni (K-018): un nuovo campo di testo libero usa le definizioni `testo` o `nota` dello schema (o e' il `codice` di un
  elemento), cosi' entra da solo nell'avviso sui nomi liberi (K-CTR-136 ... 138, src/api/testi_liberi.hpp); un testo che non
  deve entrarci (es. il testo copiato in un falso allarme) ha una definizione sua. Le parole sulla salute sono dati (norme e
  aziende, versione 4), mai nel programma.
- Due livelli di pacchetto: "solo numeri" (consigliato: conteggi, niente nomi, case, porta a porta, motivi)
  e "completo". Mai codice fiscale, telefoni, mail: il formato non ha campi per questi dati.
- Problemi nei dati: codice fisso K-CTR-nnn (catalogo separato dai K-ERR, in docs/controlli.md, provato
  contro il programma), livello errore o avviso, posizione = file + percorso JSON. Testi in un unico catalogo.

## Trappole
- "Promiscuo" (fino al K-011 "ibrido") non si inserisce a mano: lo ricava derive_service. Per un servizio NCC i gruppi non
  cambiano la categoria (una gita scolastica e' NCC); il tipo NCC dice la natura del servizio, non la licenza del mezzo
  (una navetta di operai con tragitto e orari fissi non e' NCC). L'alimentazione "ibrido" dei mezzi e' un'altra cosa.
- L'assistente occupa un posto. Solo chi viaggia seduto sulla carrozzina toglie posti a sedere e chiede la
  pedana; la carrozzina piegata e gli altri ausili piegati vanno nel bagagliaio, oppure tra i sedili (occupando
  posti liberi) solo se il mezzo lo ammette. Tutto in fits(), una sola regola.
- La chiave del rientro e' nei dati dell'azienda e della persona; senza distanze il programma giudica solo quando e' certo.
- Chi fa un turno: assegnazione del singolo giorno, poi servizio fisso, poi rotazione (vince il piu' preciso).
  Se nessuno lo da', il turno e' scoperto: il programma non inventa assegnazioni. Un fatto con le date
  (assenza, scadenza, fermo) su un turno ricorrente e' un avviso; sull'assegnazione del singolo giorno e' un errore.
- Un turno ha un solo mezzo: il cambio di mezzo e il cambio dell'autista sono turni diversi.
- I dati di esempi/demo, esempi/demo-numeri e della prova di scala sono inventati (tranne il regolamento
  R-TN, che riporta regole pubbliche con la fonte): non usarli come dati reali.
- Un orario oltre le 24:00 resta tale ("24:12"), anche in uscita: non riportarlo alla mezzanotte.
- Posti dei mezzi = posti per i passeggeri, conducente escluso (sul libretto il campo S.1 lo comprende).
- Schede dei servizi (K-021): in una corsa fatta da una scheda i km di un passaggio coprono il tratto dal passaggio prima che ha dei
  km (sulla scheda sono scritti solo su alcune righe; una cella vuota e' "non scritto", mai 0): nessun calcolo li legge come km di
  un tratto (i totali della corsa sono il piede; un pezzo di corsa li sa solo se i suoi capi hanno dei km, `part_km`; se no, K-022, sono "non noti", mai 0, e i totali "almeno"). I numeri della
  scheda comprendono l'accompagnatore: si toglie dal gruppo solo dove lo dice la sua colonna. Mai dividere i St. Car. tra piu'
  scuole; mai scegliere la data da cui vale una scheda; mai unire schede con ID diversi.
- Interruzioni delle schede (K-023): sono sospensioni del calendario della versione, tagliate al suo periodo; Tot Giorni le conta come
  insieme di giorni (mai una sottrazione); un'interruzione che non torna ferma la scheda, il programma non ne corregge nessuna.
- Coincidenza (K-023): una scuola dell'intestazione senza la sua riga solo con una scuola sola e la corsa che finisce (andata) o comincia
  (ritorno) in un punto di trasbordo autorizzato, con qualcuno che prosegue; il gruppo tiene la sua scuola (lega la casa al luogo
  sensibile); il legame A -> B non c'e' ancora.
- Tipo per scheda (K-024): lo da' una regola del profilo (tutta la cella; due regole con tipi diversi fermano la scheda) o il profilo; dal
  profilo alla versione 3 il tipo e' particolare (alla 1 e alla 2 comune: K-CTR-178); il tipo fa parte della versione; il numero dei
  disabili sta solo nella copia della scheda (vuoto = non scritto, mai 0) e non si divide mai tra le fermate.
- Rilettura delle schede (K-025): rileggere il file intero del committente e' normale. Una scheda uguale all'ultima versione e' "uguale" prima
  di tutto quello che dipende dalla data (niente scelta, niente fermata per la data, nessun avviso della lettura): gli avvisi che
  descrivono il pacchetto li da' kzero controlla, su ogni versione, uno per scheda quando piu' versioni danno lo stesso risultato.
- Mezzo della scheda (K-026): e' quello che scrive il committente, non il mezzo del turno (corse e turni non cambiano); si riconosce dalla
  targa solo tra i mezzi dell'azienda del contratto e quelli in prestito a lei nei giorni di servizio della versione, mai gli ipotetici, mai
  indovinato (una targa su piu' mezzi non si riconosce); una versione nuova solo se cambia il testo tra due celle scritte; a una scheda
  uguale la rilettura aggiunge solo il mezzo che manca alla copia dell'ultima versione, con la data e il riferimento, mai un testo diverso.
  Nel deposito solo targhe inventate.
- Punti degli utenti (K-027): l'assegnazione punta al passaggio (scheda, luogo e volta), mai al solo luogo; una voce nuova non cambia mai i
  giorni prima del suo dal; K-Zero propone, una persona conferma; la scheda e l'elenco non si correggono mai da soli.
- Giri e posti (K-028): il giro finisce allo scarico a scuola, mai "a bordo 0": chi resta a bordo (accompagnatore, chi va piu' avanti, chi
  viene da altre schede o in coincidenza) passa al giro dopo e occupa posti anche li'; il limite dei posti e' un dato dell'azienda
  (giri.json), mai nel programma; nessuna scelta automatica (le strade le scrive una persona: kzero scelta-giro); i posti sono quelli del mezzo
  della scheda (senza mezzo riconosciuto "non calcolabili", mai un numero inventato); per la Provincia il numero piu' prudente.
- Schede della ditta (K-029): una scheda della ditta conta solo da accettata, dal suo "vale dal"; nessuno stato cambia da solo; nessun
  legame indovinato (mai dallo stesso Nr, dagli orari o dal mezzo); nessuna regola presa dalle abitudini di un committente. Tutto passa da
  una regola sola, i conti delle schede (`CardCounting`): mai leggere le versioni senza passare da li'. Il registro del committente non si
  cambia mai; respinta e ritirata sono finali per la versione, non per la scheda.
- Schede persona (K-031): una scheda per verso; le Note non si leggono mai e una cella vuota (anche "") e' "non scritto"; nessuna persona unita
  per nome senza la conferma di una persona (`--stessa-persona`, `kzero stessa-persona`); ogni persona e ogni scheda sono legate (nome e casa
  solo con i dati personali e particolari insieme, mai nei messaggi dei controlli); la consegna di base e' a un responsabile, un'eccezione solo
  scritta a mano con il documento e la fine; l'orario del committente si mostra sempre, con lo stato, e una lettura nuova non cancella mai una
  scelta della ditta (orario, chi fa); un file con meno righe non toglie niente.
- Finestre dei centri (K-032): conta l'arrivo all'andata e la partenza al ritorno; nessuna deroga supera l'orario del centro; il bordo della
  ditta stringe soltanto, vale solo per gli orari della ditta e mai sulle scuole; una deroga vale solo nei suoi giorni e nel suo periodo (una
  deroga finita non basta) ed e' sempre particolare; la lettura del file non rifiuta mai, `kzero orario-persona` si'; un orario provvisorio
  fuori dalla regola senza deroga e' un "orario da confermare" che il calcolo non usa; un giorno chiuso dal calendario del centro non ha viaggio.
- Casa e punto della persona (K-033): la lettura del file non scrive mai la casa (indirizzo diverso: avviso K-CTR-232); una voce nuova non
  cambia mai i giorni prima del suo dal; l'indirizzo delle case e dei punti privati e' sempre legato, i codici comuni, il documento e le
  eccezioni particolari; per scendere fuori casa il documento serve sempre, per salire lo dice il regolamento del contratto (vince il piu'
  severo, mai un altro contratto); un'eccezione vale solo dove la persona scende quel giorno e "a casa" finisce al primo cambio di casa, anche
  se la casa torna; punti ed eccezioni si accorciano soltanto; persone unite con case o punti diversi: "da decidere", mai una scelta.
- Legame persona -> scheda servizio (K-034): punta al passaggio (scheda, luogo e volta), mai al solo luogo; K-Zero propone, una persona
  conferma sempre a mano, con i codici (i nomi dei disabili scritti sulle schede del committente non si leggono mai); mai legato, spostato o
  riagganciato da solo; una voce nuova non cambia mai i giorni prima del suo dal, una voce tolta resta scritta e non si ripristina; un avviso
  solo per giorno (K-CTR-240 solo senza nessuna regola); una persona legata si conta una volta, mai tra gli utenti dell'elenco; senza l'elenco
  del committente il conto e' "almeno", mai un numero completo; i luoghi privati usati da un legame sono legati per sempre. Orari del legame e
  finestre sull'ora della scheda: K-035.
- Finestra sull'ora della scheda legata (K-035): all'andata l'ora della riga dove la persona scende, al ritorno di quella dove sale, nel luogo
  che conta; solo nei giorni in cui il legame vale (nostra ditta o da decidere), ogni legame valido con la sua ora; solo se diversa
  dall'orario della persona (uguale: nessun avviso in piu'); mai il bordo della ditta; nessuna deroga oltre il bordo duro e un'ora fuori dal
  bordo duro non si usa mai; non controllabile sempre con il perche', mai "dentro"; l'ordine degli esiti e' in DECISIONI.md. Senza i dati
  particolari la deroga e' "riservata" sempre nella stessa forma e i periodi non si spezzano mai alla deroga.
- Cassaforte (K-010): un valore si lega al suo elemento per codice (o per la chiave dichiarata nello schema,
  `x-kzero-chiave`), mai per posizione; un valore senza il suo elemento e' un errore K-CTR, mai un'unione sbagliata.
  Chi ha solo i dati personali non riceve mai la chiave dei particolari, nemmeno durante il cambio delle chiavi.
- Cassaforte (K-010 aggiunta 1): i dati personali di chi va in un luogo sensibile stanno nella sezione dei legati, con
  una chiave ricavata da quelle dei personali e dei particolari insieme: si ricifra a ogni cambio di una delle due, e
  togliere un utente vuole tutti e due i permessi. Gli avvisi della cassaforte (password da cambiare, conservazione) hanno
  i testi nel catalogo dei controlli (K-CTR-097 ... 100), mai scritti a parte in un comando.
