#!/usr/bin/env bash
# K-Zero - fuzzing (prove con dati casuali e deformati) di tutti i bersagli, per un tempo fisso ciascuno.
# Bersagli: un file del pacchetto alla volta (tutti i tipi di file, partendo dai file del demo, del demo "solo numeri", della
# copia del demo del K-007 per le versioni vecchie, del pacchetto di prova degli orari del K-011 (versioni 2), di quello dei
# servizi del K-012 (versioni nuove) e di tests/fuzz/semi;
# dal K-011 anche il resoconto degli orari di kzero ore), la riga di comando, date e orari; dal K-010 la
# cassaforte (il file, il testo decifrato delle sezioni), il registro (il file, il testo decifrato) e le password; dal K-019
# l'elenco utenti del committente (il file .xlsx intero, l'XML di un foglio, le righe con i due profili di prova), con i semi
# costruiti a ogni giro dai testi di tests/esempi/k019-elenco (nessun file binario nel deposito); dal K-021 le righe delle schede dei
# servizi (dal K-023 con il quarto foglio, le interruzioni, e i due profili alla versione 2 di tests/esempi/k023-schede; dal K-024 alla
# versione 3, con il profilo di tests/esempi/k024-schede e uno con regole del tipo su tutte e quattro le colonne, e le quattro schede del
# tipo per scheda con la colonna dei disabili; dal K-025 ogni scheda scritta si rilegge, subito e un mese dopo senza scelta, e deve
# risultare uguale e senza avvisi, con il seme delle quattro schede di tests/esempi/k025-schede; dal K-026 alla versione 4, con la
# colonna del mezzo della scheda, i semi delle tre schede di tests/esempi/k026-schede e delle stesse con le targhe scritte in altri modi:
# un mezzo riconosciuto e' sempre il solo con quella targa, dell'azienda del contratto o in prestito a lei, e lo stesso file riletto con
# lo stesso pacchetto non aggiunge mai il mezzo); dal K-027 i file elenco_utenti.json (alla versione 3, con i punti, chi non frequenta e
# gli sblocchi per giorni: seme in tests/fuzz/semi) e stradari.json tra i bersagli del pacchetto, e le righe dei punti scritte
# sull'ingresso (punti-campi: assegna-punto, conferma-punti, non-frequenta, lo sblocco a voce), scritte poi in una storia di prova (mai un
# giorno prima della voce nuova cambiato); dal K-028 il file giri.json (limiti dei posti e scelte sui giri: seme in tests/fuzz/semi) tra i
# bersagli del pacchetto, e le righe di kzero limite-posti e scelta-giro scritte sull'ingresso (giri-campi); dal K-029 le righe delle schede
# della ditta (ditta-campi) e il file schede_ditta.json; dal K-031 il foglio delle schede persona (persone-righe), le righe dei loro comandi a
# mano (persone-campi), i file profili_schede_persona.json e schede_persona.json, e le caselle unite nel bersaglio elenco-foglio; dal K-033
# le righe della casa, della correzione dell'indirizzo e del punto (persone-campi) e i file luoghi.json e schede_persona.json alla versione 3
# (semi in tests/fuzz/semi); dal K-034 le righe del legame (persone-campi: kzero lega-persona e conferma-legami) e il file schede_persona.json
# alla versione 4, con i legami (seme in tests/fuzz/semi); dal K-041 i file aziende.json alla versione 6 e regolamenti.json alla versione 7,
# con l'attesa massima al trasbordo (semi in tests/fuzz/semi); dal K-044 il file luoghi.json alla versione 4, con i limiti dei luoghi privati, le
# cause e i periodi (seme in tests/fuzz/semi); dal K-045 il file linee.json (seme in tests/fuzz/semi) e le righe dei comandi delle linee
# (linee-campi); dal K-046 linee.json alla versione 2, con i cambi temporanei (seme in tests/fuzz/semi), e le righe di deviazioni, interruzioni e
# date aggiunte (stesso bersaglio); dal K-047 i file turni.json alla versione 2 e aziende.json alla versione 7 (semi in tests/fuzz/semi) e le righe dei comandi dei
# turni (turni-campi); dal K-048 i file linee.json alla versione 3 (la conferma, le scelte, da_riorganizzare), aziende.json alla versione 8 e preavvisi.json (semi in tests/fuzz/semi), le righe della
# conferma e delle scelte (linee-campi) e quelle dei preavvisi (preavvisi-campi); dal K-049 linee.json alla versione 4, aziende.json alla versione 9 e turni.json alla versione 3, con le condizioni
# delle attivita' e le ore del turno prima di una correzione (semi in tests/fuzz/semi): si riscrivono uguali, e il segno sul turno si calcola per un mese.
# Un guasto (memoria, comportamento non definito, risultato incoerente, attesa oltre 10 secondi) ferma il bersaglio:
# il file che lo provoca resta in <lavoro>/guasti/<bersaglio>/ e lo script esce con 1. Il file va corretto e messo in
# tests/fuzz/casi/<bersaglio>/ (diventa una prova normale, fuzz.casi.<bersaglio>).
#
# Uso: tests/fuzz/fuzz.sh <cartella della build con -DKZERO_FUZZ=ON> <secondi per bersaglio> [cartella di lavoro] [bersagli...]
#   es. controllo GitHub:   tests/fuzz/fuzz.sh build-fuzz 20
#       in locale, a lungo: tests/fuzz/fuzz.sh build-fuzz 3600 ~/kzero-fuzz
#       un solo bersaglio:  tests/fuzz/fuzz.sh build-fuzz 600 ~/kzero-fuzz pacchetto-corse.json
# I casi interessanti trovati restano in <lavoro>/corpus/<bersaglio>/: un giro successivo riparte da li'.
# KZERO_FUZZ_PARALLELI=<n>: n bersagli alla volta (es. il numero di processori).
set -u
radice="$(cd "$(dirname "$0")/../.." && pwd)"
build="$(cd "$1" && pwd)"
secondi="$2"
lavoro="${3:-$build/fuzz-lavoro}"
shift 2
[ $# -gt 0 ] && shift
mkdir -p "$lavoro"
lavoro="$(cd "$lavoro" && pwd)"

file_formato=(pacchetto.json aziende.json norme.json luoghi.json tratti.json regolamenti.json festivita.json
  calendari.json scuole.json committenti.json contratti.json gruppi_servizi.json servizi.json corse.json mezzi.json
  rimesse.json tempi_sosta.json persone.json assenze.json fermi.json turni.json rotazioni.json servizi_fissi.json
  assegnazioni.json blocchi.json profili_schede.json schede_servizi.json elenco_utenti.json stradari.json schede_ditta.json giri.json
  profili_schede_persona.json schede_persona.json linee.json preavvisi.json)
if [ $# -gt 0 ]; then
  bersagli=("$@")
else
  bersagli=()
  for f in "${file_formato[@]}"; do bersagli+=("pacchetto-$f"); done
  bersagli+=(parametri date-e-orari cassaforte cassaforte-voci registro registro-voci password elenco-archivio elenco-foglio elenco-righe elenco-campi schede-righe punti-campi giri-campi ditta-campi persone-righe persone-campi linee-campi turni-campi preavvisi-campi)
fi
# Semi dei bersagli della cassaforte (K-010, chiavi casuali) e dell'elenco (K-019, file .xlsx costruiti dai testi): preparati a
# ogni giro da rigioca_fuzz.
semi_cassaforte="$lavoro/semi-cassaforte"
rm -rf "$semi_cassaforte"
if [ ! -x "$build/tests/rigioca_fuzz" ]; then
  echo "manca $build/tests/rigioca_fuzz, che prepara i semi della cassaforte: compilarlo con --target rigioca_fuzz" >&2
  exit 1
fi
"$build/tests/rigioca_fuzz" --scrivi-semi "$semi_cassaforte" || { echo "semi della cassaforte non scritti" >&2; exit 1; }

# Parole dei file di dati (nomi dei campi e valori fissi degli schemi): aiutano libFuzzer a scrivere JSON plausibile.
dizionario="$lavoro/k-zero.dict"
python3 - "$radice/docs/schema" > "$dizionario" <<'PY'
import glob, json, sys
parole = {'"schema"', '"schema_versione"', 'true', 'false', 'null', '{', '}', '[', ']', ':', ','}
def visita(n):
    if isinstance(n, dict):
        for k, v in n.items():
            if k == "properties" and isinstance(v, dict):
                parole.update('"%s"' % c for c in v)
            if k in ("enum", "const"):
                for x in (v if isinstance(v, list) else [v]):
                    parole.add(json.dumps(x))
            visita(v)
    elif isinstance(n, list):
        for x in n: visita(x)
for f in glob.glob(sys.argv[1] + "/*.schema.json"):
    visita(json.load(open(f)))
for p in sorted(parole):
    print('"%s"' % p.replace('\\', '\\\\').replace('"', '\\"'))
PY

riassunto="$lavoro/riassunto.txt"
touch "$riassunto"
paralleli="${KZERO_FUZZ_PARALLELI:-1}"

# Un bersaglio: prepara il corpus, lancia libFuzzer, scrive l'esito in <lavoro>/esito-<bersaglio>.txt.
prova_bersaglio() {
  local b="$1" corpus="$lavoro/corpus/$1" guasti="$lavoro/guasti/$1" programma f semi extra registro codice casi copertura
  local ambiente=()
  mkdir -p "$corpus" "$guasti"
  case "$b" in
    pacchetto-*)
      f="${b#pacchetto-}"
      programma="$build/tests/fuzz_pacchetto"
      ambiente=(KZERO_FILE="$f")
      for semi in "$radice/esempi/demo" "$radice/esempi/demo-numeri" "$radice/tests/esempi/k007-demo" "$radice/tests/esempi/k011-orari" \
                  "$radice/tests/esempi/k012-servizi" "$radice/tests/esempi/k021-schede" "$radice/tests/esempi/k023-schede" \
                  "$radice/tests/esempi/k024-schede" "$radice/tests/esempi/k026-schede" "$radice/tests/esempi/k020-elenco" \
                  "$radice/tests/esempi/k027-punti" "$radice/tests/esempi/k028-posti" "$radice/tests/esempi/k031-persone"; do
        [ -f "$semi/$f" ] && cp "$semi/$f" "$corpus/seme-$(basename "$semi")-$f"
      done
      ;;
    parametri) programma="$build/tests/fuzz_parametri"; cp "$radice/tests/fuzz/semi/parametri/"* "$corpus/" ;;
    date-e-orari) programma="$build/tests/fuzz_date_e_orari"; cp "$radice/tests/fuzz/semi/date-e-orari/"* "$corpus/" ;;
    elenco-archivio|elenco-foglio|elenco-righe|elenco-campi|schede-righe|punti-campi|giri-campi|ditta-campi|persone-righe|persone-campi|linee-campi|turni-campi|preavvisi-campi)
      programma="$build/tests/fuzz_elenco"
      ambiente=(KZERO_BERSAGLIO="$b")
      cp "$semi_cassaforte/$b/"* "$corpus/" ;;
    cassaforte|cassaforte-voci|registro|registro-voci|password)
      programma="$build/tests/fuzz_cassaforte"
      ambiente=(KZERO_BERSAGLIO="$b")
      cp "$semi_cassaforte/$b/"* "$corpus/" ;;
    *) echo "GUASTO $b: bersaglio sconosciuto" > "$lavoro/esito-$b.txt"; return 2 ;;
  esac
  # Semi in piu' (es. tempi_sosta.json, che il demo non ha) e casi gia' trovati.
  for extra in "$radice/tests/fuzz/semi/$b" "$radice/tests/fuzz/casi/$b"; do
    [ -d "$extra" ] && cp "$extra/"* "$corpus/" 2>/dev/null
  done
  [ -n "$(ls -A "$corpus")" ] || printf '{"schema": "%s", "schema_versione": 1}' "${f%.json}" > "$corpus/seme-minimo"
  registro="$lavoro/$b.log"
  # -timeout=10: un caso che impiega piu' di 10 secondi e' un guasto (il programma deve finire subito).
  # -rss_limit_mb=2048: un caso che chiede piu' di 2 GB di memoria e' un guasto.
  env "${ambiente[@]}" ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
    "$programma" "$corpus" -max_total_time="$secondi" -timeout=10 -rss_limit_mb=2048 -max_len=262144 \
    -dict="$dizionario" -artifact_prefix="$guasti/" -print_final_stats=1 > "$registro" 2>&1
  codice=$?
  casi=$(grep -o 'stat::number_of_executed_units: *[0-9]*' "$registro" | grep -o '[0-9]*$' | tail -1)
  copertura=$(grep -o 'cov: [0-9]*' "$registro" | tail -1 | grep -o '[0-9]*')
  if [ $codice -ne 0 ]; then
    { echo "GUASTO $b (uscita $codice): casi in $guasti"
      grep -E "ERROR|GUASTO|runtime error|SUMMARY" "$registro" | head -5; } > "$lavoro/esito-$b.txt"
    return 1
  fi
  echo "ok $b: ${casi:-?} casi in ${secondi} s, copertura ${copertura:-?}" > "$lavoro/esito-$b.txt"
}

# I bersagli, KZERO_FUZZ_PARALLELI alla volta (di base uno).
for b in "${bersagli[@]}"; do
  while [ "$(jobs -rp | wc -l)" -ge "$paralleli" ]; do wait -n; done
  prova_bersaglio "$b" &
done
wait
esito=0
for b in "${bersagli[@]}"; do
  cat "$lavoro/esito-$b.txt" | tee -a "$riassunto"
  grep -q '^ok ' "$lavoro/esito-$b.txt" || esito=1
done
exit $esito
