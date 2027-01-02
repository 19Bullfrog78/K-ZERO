# Comandi di K-Zero

Elenco completo dei comandi di lavoro (K-036: spostato qui da CLAUDE.md, che tiene le regole, i comandi di ogni giorno e il
rimando a questo file). La descrizione completa di ogni comando del programma, con parametri, schemi ed errori, la da' il
programma stesso: `./build/kzero descrivi` (`--formato json` per i programmi e le AI). Le regole del progetto restano in
CLAUDE.md; dove una riga qui sotto ripete una regola (es. le password mai come parametro), la regola vale da CLAUDE.md.

## Costruire e provare in fretta (K-036)
- Costruzione con la memoria della compilazione (ccache, se installata): `cmake -S . -B build
  -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache && cmake --build build -j "$(nproc)"`; poi solo
  `cmake --build build -j "$(nproc)"` (mai cancellare la cartella build senza motivo: ricompila solo cio' che e' cambiato).
- Prove in parallelo: `ctest --test-dir build -j "$(nproc)" --output-on-failure`; solo un'area: `-L <etichetta>` (es. `-L
  deposito`, `-L schemi`, `-L sicurezza`) oppure `-R <nome>` (es. `-R 'Legami|legami_'`).
- Le parti del sanitizer del controllo GitHub (tests/strumenti/parti_delle_prove.py): `ctest --test-dir build-san
  --show-only=json-v1 > elenco.json`, `python3 tests/strumenti/parti_delle_prove.py parte elenco.json 8 <k> > prove.txt`,
  `ctest --test-dir build-san -j "$(nproc)" -I prove.txt`.

## Tutti i comandi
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
  Dal K-043 i problemi delle uscite dei posti e delle schede della ditta passano dalla regola di `kzero controlla` (src/api/problemi_mostrati.hpp):
  i problemi sui dati particolari senza `--includi-dati-particolari` si contano soltanto ("Problemi sui dati particolari (salute), non
  elencati uno per uno: ..."; JSON `problemi_riservati`); in `kzero posti-liberi`, senza il permesso dei dati particolari, i controlli che li
  richiedono (K-CTR-171, K-CTR-199, K-CTR-249) stanno nella riga fissa "Non verificato" (JSON `non_verificato`). Per ogni versione il
  resoconto dice il numero dei disabili della scheda (con `--includi-dati-particolari`) e le persone delle schede utente legate (TUTTE e,
  tra parentesi, INSIEME), con l'avviso K-CTR-249 quando non tornano (docs/formato-dati.md, "Il numero dei disabili contro le schede utente
  legate"). Prove: tests/test_numero_disabili.cpp, tests/test_problemi_mostrati.cpp e le prove `numero_disabili_*` sul programma
  (tests/programma/prepara_k043.cmake, schede inventate in tests/esempi/k043-disabili).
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
- Linee (K-045, docs/formato-dati.md `linee.json`, "I comandi delle linee"): `./build/kzero lotto-linee <pacchetto chiuso> --lotto CODICE
  [--contratto CODICE | --togli]`, `nuova-linea ... --contratto CODICE`, `nuova-corsa-linea ...`, `cambia-corsa-linea ... --corsa CL-000001 --dal
  AAAA-MM-GG`, `correggi-corsa-linea ... --corsa CL-000001 [--versione N]`, `correggi-linea ... --linea LN-000001`, `fine-linee ... (--linee
  "LN-000001;LN-000002" | --lotto CODICE) (--dal AAAA-MM-GG --decisa-da committente|azienda | --togli)`, `togli-linea ... --linea LN-000001`,
  `togli-corsa-linea ... --corsa CL-000001 [--versione N]`, sempre con `--riferimento "..." --data AAAA-MM-GG --utente CODICE [--scrivi <pacchetto
  chiuso>]` e i valori sull'ingresso standard dopo la password; legge soltanto: `./build/kzero linee <cartella> [--contratto CODICE] [--lotto
  CODICE] [--linea LN-000001]`. Prove con dati inventati: tests/test_linee.cpp, tests/test_linee_comandi.cpp, tests/test_linee_riservatezza.cpp e le
  prove `linee_*` sul programma (tests/programma/prepara_k045.cmake e riservatezza_k045.cmake); solo quest'area: `ctest --test-dir build -L linee`.
- Turni (K-047, docs/formato-dati.md "I comandi dei turni"): `./build/kzero nuovo-turno <pacchetto chiuso> --turno CODICE (--azienda CODICE --ruolo autista|assistente|secondo-autista |
  --copia CODICE [--versione N]) [--dal AAAA-MM-GG] [--al AAAA-MM-GG] [--giorni "martedi, giovedi"]`, `cambia-turno ... --turno CODICE --dal AAAA-MM-GG [--al AAAA-MM-GG] [--giorni ...]
  [--versione N]`, `correggi-turno ... --turno CODICE [--versione N]`, `fine-turno ... --turno CODICE (--dal AAAA-MM-GG | --togli)`, `togli-turno ... --turno CODICE [--versione N]`; tutti con
  `--riferimento "..." --data AAAA-MM-GG --utente CODICE [--accetta-errori] [--scrivi <pacchetto chiuso>]` e i valori sull'ingresso standard dopo la password; legge soltanto: `./build/kzero turni
  <cartella> [--turno CODICE] [--azienda CODICE] [--data AAAA-MM-GG]`. Prove con dati inventati: tests/test_turni_versioni.cpp (i dati), tests/test_turni_comandi.cpp (i comandi) e le prove `turni_*`
  sul programma; solo quest'area: `ctest --test-dir build -L turni`.
- I cambi temporanei delle linee (K-046, stesso posto): `./build/kzero nuova-deviazione <pacchetto chiuso> --corsa CL-000001 --dal AAAA-MM-GG [--al
  AAAA-MM-GG]`, `correggi-deviazione ... --corsa CL-000001 --deviazione N`, `chiudi-deviazione ... --corsa CL-000001 --deviazione N (--al AAAA-MM-GG |
  --riapri)`, `togli-deviazione ... --corsa CL-000001 --deviazione N` (K-049: con `--righe` leggono le righe dei turni che seguono, es. `turni: come proposto`; anche `togli-corsa-linea`), `interrompi-corse ... (--corse "CL-000001;CL-000002" | --linee "LN-000001;LN-000002" |
  --lotto CODICE) --dal AAAA-MM-GG [--al AAAA-MM-GG] --decisa-da committente|azienda|causa_esterna`, `correggi-interruzione ... (--corse ... | --linee ... |
  --lotto ...) --dal AAAA-MM-GG`, `chiudi-interruzione ... --dal AAAA-MM-GG (--al AAAA-MM-GG | --riapri)`, `togli-interruzione ... --dal AAAA-MM-GG`,
  `aggiungi-date-corsa ... --corsa CL-000001 --date "AAAA-MM-GG;AAAA-MM-GG"`, `togli-date-corsa ...`, sempre con `--riferimento`, `--data`, `--utente`,
  `[--scrivi <pacchetto chiuso>]` e i valori sull'ingresso standard. Prove con dati inventati: tests/test_linee_temporanei.cpp (i dati),
  tests/test_linee_temporanei_comandi.cpp (i comandi), tests/test_linee_temporanei_controlli.cpp (i controlli) e le prove `temporanei_*` sul programma (tests/programma/prepara_k046.cmake).
  Dal K-048 `interrompi-corse`, e ogni comando che annulla altri giorni, vuole sull'ingresso `confermata da: ...` e `confermata il: AAAA-MM-GG HH:MM`.
- Le corse annullate e i preavvisi (K-048, docs/formato-dati.md `turni.json`, "La corsa annullata nel turno" e "Quando la corsa torna", e `preavvisi.json`): `./build/kzero nuovo-preavviso <pacchetto chiuso>
  (--corse "CL-000001;SCH-1;C-AM-1" | --linee "LN-000001" | --lotto CODICE | --azienda CODICE) --dal AAAA-MM-GG --al AAAA-MM-GG`, `correggi-preavviso ... --numero N`, `togli-preavviso ... --numeri "3;5"`, sempre
  con `--riferimento`, `--data`, `--utente`, `[--scrivi <pacchetto chiuso>]`; legge soltanto: `./build/kzero preavvisi <cartella> [--data AAAA-MM-GG]`. Prove con dati inventati: tests/test_annullate.cpp (nel
  turno), test_ritorni.cpp (la corsa che torna), test_conferma.cpp, test_preavvisi.cpp, test_ristampa.cpp (cosa ristampare), test_annullate_caso.cpp (a caso, semi fissi) e le prove `annullate_*` sul programma
  (tests/programma/prepara_k048.cmake); solo quest'area: `ctest --test-dir build -L annullate`.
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
- Ora diversa e visto sull'ora (K-037, docs/formato-dati.md "L'ora diversa" e "Il visto sull'ora"): `kzero controlla` da' l'avviso K-CTR-245
  quando l'ora della scheda servizio del legame e' diversa dall'orario della ditta; `./build/kzero orario-visto <pacchetto chiuso> --scheda
  SP-000001 --giorno lunedi --dal AAAA-MM-GG` (riga `motivo: ...` sull'ingresso standard, dopo la password; `--togli` toglie il visto e il suo
  motivo), sempre con `--riferimento "..." --data AAAA-MM-GG --utente CODICE [--scrivi <pacchetto chiuso>]`: spegne soltanto K-CTR-245, fino al
  primo cambio; `kzero legami-persona` mostra l'esito "ora" e i visti (il motivo solo con i dati particolari). Prove con dati inventati:
  tests/test_ora_diversa.cpp, tests/test_visto_ora.cpp, Unione.VistiNellaCassaforte, le prove `visto_ora_*` sul programma
  (tests/programma/prepara_k037.cmake, sopra la copia "legato" del K-035) e le prove per differenza obbligatorie con ogni utente della cassaforte
  (tests/programma/differenza_k037.cmake).
- La catena A -> B (K-038, docs/formato-dati.md "La catena A -> B"): un legame da completare si completa con la scheda B o con un'altra ditta.
  `kzero proponi-legami` cerca le schede B dei legami da completare anche senza `--tutti` (in ordine di attesa al trasbordo, con le righe
  pronte con la coda); `kzero lega-persona` e `kzero conferma-legami` leggono la coda dopo i giorni: `regola: <scheda A> / <luogo> -> <luogo>
  [/ giorni] / scheda b: <scheda B> / <luogo> [/ volta] -> <luogo> [/ volta]` oppure `... / altra ditta` o `... / altra ditta: <azienda>`.
  `kzero legami-persona` mostra la catena per giorno (le ore della A e della B al trasbordo, della B al centro, l'attesa; o "consegnata a" /
  "ricevuta da" un'altra ditta; o perche' la parte B non vale); `kzero controlla` da' K-CTR-238 varianti 8 ... 14, K-CTR-239 varianti 3 ... 5,
  K-CTR-242 variante 1, K-CTR-246 (la B prima della A) e K-CTR-247 (catena su un trasbordo a voce). Prove con dati inventati:
  tests/esempi/k038-catena (sopra la base del K-034), tests/catena_prove.hpp, tests/test_catena.cpp e le prove `catena_*` sul programma
  (tests/programma/prepara_k038.cmake).
- Orari sulla scheda B (K-039, docs/formato-dati.md "Sulla scheda B della catena"): con la catena sulla scheda B che vale, `kzero controlla`
  controlla le finestre del centro e l'ora diversa sulla riga della scheda B al centro (K-CTR-219 variante 3, K-CTR-220 varianti 4 e 5,
  K-CTR-245 varianti 2 e 3, con la scheda B nei parametri); `kzero orario-visto` scrive il visto sulla scheda B (rifiuta l'altra ditta e la
  parte B che non vale) e `kzero legami-persona` mostra l'esito con `sulla_scheda_b`. Prove con dati inventati: tests/esempi/k039-orari-b
  (schede B in piu' sopra il pacchetto del K-038), tests/test_catena.cpp, le prove `orari_b_*` sul programma
  (tests/programma/prepara_k039.cmake) e la prova per differenza obbligatoria con ogni utente della cassaforte
  (tests/programma/differenza_k035.cmake con il nome K-039).
- Luoghi privati delle schede utente (K-040, docs/formato-dati.md "I luoghi privati delle schede utente"): nessun comando nuovo e nessun
  rifiuto nuovo. `kzero leggi-schede-persona`, `cambia-scheda-persona` e `togli-scheda-persona` (con e senza `--tutte`) scrivono nei
  `luoghi_ricordati` i luoghi privati porta a porta delle versioni e dei legami che tolgono o sostituiscono, e lo dicono solo con il codice
  (testo: "Il luogo privato X resta in luoghi.json, legato ... Si cancella solo a mano, se nessun altro dato lo usa."; JSON:
  `luoghi_ricordati` nella scheda_persona versione 8 e nella lettura_schede_persona versione 2); `kzero punto-persona --punto PU --togli` di
  un punto in un luogo ricordato lo lascia e lo dice (`luogo.ricordato`). Prove con dati inventati: tests/test_luoghi_schede_utente.cpp,
  tests/test_catena.cpp (la parte B), tests/test_unione.cpp (la cassaforte) e le prove `ricordati_*` sul programma (la copia "nonni" di
  tests/programma/prepara_k031.cmake).
- Attesa massima al trasbordo (K-041, docs/formato-dati.md "L'attesa massima al trasbordo"): nessun comando nuovo. I due massimi si scrivono
  nei dati: `attesa_massima_trasbordo_minuti` nei parametri del regolamento (regolamenti.json versione 7, forma `valore` con la fonte) e
  nell'azienda (aziende.json versione 6, un numero da 0 a 1440). `kzero controlla`, i problemi dei comandi che scrivono e `kzero
  confronta-schede --scheda <scheda A>` danno K-CTR-248 (oltre il massimo del committente: varianti 0 e 1; della sola ditta: 2 e 3); `kzero
  legami-persona` (versione 6) mostra i due massimi accanto all'attesa (`limite_committente`, `limite_ditta`). Prove con dati inventati:
  tests/esempi/k041-attesa (schede B in piu' sopra il pacchetto del K-038), tests/test_attesa_trasbordo.cpp e le prove `attesa_*` sul
  programma (tests/programma/prepara_k041.cmake).
- Persona della catena nei posti (K-042, docs/formato-dati.md "Posti e confronto con la catena"): nessun comando nuovo e nessuna uscita nuova.
  Con la parte B che vale, `kzero posti-liberi`, `kzero confronta-schede` e `kzero controlla` contano la persona della catena anche sulla
  scheda B (dal trasbordo al centro, al ritorno dal centro al trasbordo) tra le persone legate; la coincidenza dei posti non la conta una
  seconda volta e K-CTR-200 dice "di cui N contate dal loro legame". Prove con dati inventati: tests/esempi/k042-posti,
  tests/test_posti_catena.cpp (sopra la base di tests/legami_prove.hpp) e le prove `posti_catena_*` sul programma
  (tests/programma/prepara_k042.cmake, sopra il pacchetto del K-038).
- Accesso ai luoghi (K-044, docs/formato-dati.md "I limiti di accesso"): nessun comando nuovo. I limiti (misure massime, divieti, cause, periodi) si
  scrivono a mano in luoghi.json versione 4, anche sui luoghi privati (in un pacchetto chiuso `kzero esporta`, la modifica, `kzero richiudi`).
  `kzero controlla` da' K-CTR-250 quando il mezzo di una scheda servizio non passa in un luogo delle sue righe, o non si sa perche' manca una sua
  misura, con i mezzi dell'azienda che passano; solo li' (non in posti-liberi, limite-posti, scelta-giro, riepilogo-scheda e nelle scritture della
  ditta). Prove con dati inventati: tests/esempi/k044-accesso, tests/test_limiti_luoghi.cpp, le prove `accesso_*` sul programma
  (tests/programma/prepara_k044.cmake) e tests/programma/limiti_cassaforte.cmake.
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
  `tests/fuzz/fuzz.sh build-fuzz <secondi per bersaglio> [cartella di lavoro] [bersagli]` (55 bersagli: `pacchetto-<file>`,
  `parametri`, `date-e-orari` e, dal K-010, `cassaforte`, `cassaforte-voci`, `registro`, `registro-voci`, `password`; dal K-019
  `elenco-archivio`, `elenco-foglio`, `elenco-righe`; dal K-020 `elenco-campi`; dal K-021 `schede-righe` e i file `profili_schede.json` e `schede_servizi.json`;
  dal K-027 `punti-campi` e i file `elenco_utenti.json` e `stradari.json`; dal K-028 `giri-campi` e il file `giri.json`; dal K-029
  `ditta-campi` e il file `schede_ditta.json`; dal K-031 `persone-righe`, `persone-campi` e i file `profili_schede_persona.json` e
  `schede_persona.json`, e le caselle unite in `elenco-foglio`; dal K-032 le righe di `kzero deroga-persona` in `persone-campi`; dal K-033 le
  righe della casa, dell'indirizzo e del punto in `persone-campi` e i file `luoghi.json` e `schede_persona.json` alla versione 3; dal K-034 le
  righe dei legami in `persone-campi` e il file `schede_persona.json` alla versione 4; dal K-037 la riga del visto sull'ora in `persone-campi`
  e il file `schede_persona.json` alla versione 5; dal K-044 il file `luoghi.json` alla versione 4; dal K-045
  `linee-campi` e il file `linee.json` (dal K-046 le righe dei cambi temporanei e la versione 2); dal K-047 `turni-campi` e i file `turni.json` alla versione 2 e
  `aziende.json` alla versione 7; dal K-048 `preavvisi-campi`, il file `preavvisi.json`, `linee.json` alla versione 3 e `aziende.json` alla versione 8; nel
  controllo GitHub 20 secondi; in locale a lungo, es. `KZERO_FUZZ_PARALLELI=4
  tests/fuzz/fuzz.sh build-fuzz 3600 ~/kzero-fuzz`). Un guasto lascia il file che lo provoca in
  `<lavoro>/guasti/<bersaglio>/`: si corregge e il file va in `tests/fuzz/casi/<bersaglio>/` (diventa una prova normale).
- Sicurezza (cosa protegge K-Zero, rischi, consigli, violazioni): docs/sicurezza.md; elenco dei componenti esterni:
  docs/componenti.cdx.json (CycloneDX), da aggiornare a ogni libreria nuova o cambiata (una prova lo controlla).
