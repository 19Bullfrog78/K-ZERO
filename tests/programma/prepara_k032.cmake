# K-Zero - prepara le prove sul programma delle finestre dei centri e del calendario delle schede persona (K-032): il pacchetto di prova
# del K-031 (demo, codici esterni e profili di tests/esempi/k019-elenco, contratto CT-PERSONE e profilo PSP-CVA di tests/esempi/k031-persone)
# con le aggiunte di tests/esempi/k032-finestre/aggiunte.json (il centro socio-educativo SC-SOCIO con il calendario CAL-SOCIO, il centro di
# terapie SC-TERAPIE, il calendario della scuola media, il bordo della ditta ALFA; scuole.json alla versione 2, aziende.json alla 5),
# chiuso con kzero chiudi dall'utente TITOLARE (tutti e due i permessi), con l'utente PERSONALI (solo i dati personali); il file Excel
# delle schede (k032-finestre.xlsx, con le caselle unite del K-031) costruito dal testo. Le copie, ognuna fatta con il programma:
# - "letto": le schede lette (la 2002 della persona della 2001, la 2005 della 2004);
# - "derogato": in piu' la deroga della SP-000001 (il lunedi', dal 2026-09-14 al 2026-12-21, 09:30-09:45);
# - "spostato": in piu' l'orario della ditta della SP-000001 il lunedi': confermato dal 2027-01-11, 09:40 dal 2026-09-14;
# - "scaduto": in piu' tolta la scelta dal 2027-01-11 (le 09:40 valgono dopo la fine della deroga: K-CTR-220 variante 1);
# - "largo": "letto" con il bordo della ditta sul SC-SOCIO piu' largo della regola (45 minuti all'andata: K-CTR-223).
# Le prove lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DPREPARA=<prepara_k019> -DCREA=<crea_xlsx> -DELENCO=<tests/esempi/k019-elenco>
#            -DPERSONE=<tests/esempi/k031-persone> -DFINESTRE=<tests/esempi/k032-finestre> -DUSCITA=<cartella> -P prepara_k032.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
execute_process(COMMAND "${PREPARA}" "${ELENCO}" "${USCITA}/chiaro" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "prepara_k019: ${r}")
endif()
set(CHIARO "${USCITA}/chiaro")

# Aggiunge in coda all'elenco "chiave" del file gli elementi dell'elenco "da" del testo JSON "fonte".
function(in_coda file chiave fonte da)
  file(READ "${file}" dati)
  string(JSON quanti LENGTH "${fonte}" ${da})
  math(EXPR ultimo "${quanti} - 1")
  foreach(i RANGE ${ultimo})
    string(JSON nuovo GET "${fonte}" ${da} ${i})
    string(JSON n LENGTH "${dati}" ${chiave})
    string(JSON dati SET "${dati}" ${chiave} ${n} "${nuovo}")
  endforeach()
  file(WRITE "${file}" "${dati}\n")
endfunction()
# Il numero dell'elemento dell'elenco "chiave" con il campo "campo" uguale a "valore" (in "out"; -1 se non c'e').
function(trova dati chiave campo valore out)
  set(trovato -1)
  string(JSON quanti LENGTH "${dati}" ${chiave})
  math(EXPR ultimo "${quanti} - 1")
  foreach(i RANGE ${ultimo})
    string(JSON x GET "${dati}" ${chiave} ${i} ${campo})
    if(x STREQUAL "${valore}")
      set(trovato ${i})
    endif()
  endforeach()
  set(${out} ${trovato} PARENT_SCOPE)
endfunction()

# Il contratto CT-PERSONE e il profilo delle schede persona (K-031).
file(READ "${PERSONE}/contratti_in_piu.json" in_piu)
in_coda("${CHIARO}/contratti.json" contratti "${in_piu}" contratti)
file(COPY "${PERSONE}/profili_schede_persona.json" DESTINATION "${CHIARO}")

# Le aggiunte del K-032 (come tests/finestre_prove.hpp).
file(READ "${FINESTRE}/aggiunte.json" aggiunte)
in_coda("${CHIARO}/luoghi.json" luoghi "${aggiunte}" luoghi)
in_coda("${CHIARO}/calendari.json" calendari "${aggiunte}" calendari)
in_coda("${CHIARO}/scuole.json" scuole "${aggiunte}" scuole)
file(READ "${CHIARO}/scuole.json" dati)
string(JSON dati SET "${dati}" schema_versione 2)
string(JSON quante LENGTH "${aggiunte}" calendari_scuole)
math(EXPR ultima "${quante} - 1")
foreach(i RANGE ${ultima})
  string(JSON scuola MEMBER "${aggiunte}" calendari_scuole ${i})
  string(JSON calendario GET "${aggiunte}" calendari_scuole ${scuola})
  trova("${dati}" scuole codice "${scuola}" n)
  if(n LESS 0)
    message(FATAL_ERROR "scuola ${scuola} che non c'e'")
  endif()
  string(JSON dati SET "${dati}" scuole ${n} calendario "\"${calendario}\"")
endforeach()
file(WRITE "${CHIARO}/scuole.json" "${dati}\n")
file(READ "${CHIARO}/aziende.json" dati)
string(JSON dati SET "${dati}" schema_versione 5)
string(JSON quante LENGTH "${aggiunte}" finestre_centri)
math(EXPR ultima "${quante} - 1")
foreach(i RANGE ${ultima})
  string(JSON azienda MEMBER "${aggiunte}" finestre_centri ${i})
  string(JSON bordi GET "${aggiunte}" finestre_centri ${azienda})
  trova("${dati}" aziende azienda "${azienda}" n)
  if(n LESS 0)
    message(FATAL_ERROR "azienda ${azienda} che non c'e'")
  endif()
  string(JSON dati SET "${dati}" aziende ${n} finestre_centri "${bordi}")
endforeach()
file(WRITE "${CHIARO}/aziende.json" "${dati}\n")

# Chiusura e secondo utente (come il K-031).
set(PW "una frase lunga per le schede persona di prova")
file(WRITE "${USCITA}/pw" "${PW}\n")
execute_process(COMMAND "${KZERO}" chiudi "${CHIARO}" --scrivi "${USCITA}/chiuso" --utente TITOLARE --conservazione 2099-12-31
                        --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero chiudi: ${r} ${o} ${e}")
endif()
file(WRITE "${USCITA}/pw2" "${PW}\nun'altra frase lunga per chi vede solo i dati personali\n")
execute_process(COMMAND "${KZERO}" aggiungi-utente --scrivi "${USCITA}/chiuso" --utente TITOLARE --nuovo-utente PERSONALI --permessi personali
                        --password-da-ingresso
                INPUT_FILE "${USCITA}/pw2" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero aggiungi-utente: ${r}")
endif()
file(REMOVE_RECURSE "${CHIARO}")
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k032-finestre.xlsx" "Sheet1=${FINESTRE}/schede.tsv@${PERSONE}/unioni.txt" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx: ${r}")
endif()

# Un comando del programma su una cartella, con la password e le righe sull'ingresso standard; "atteso" nell'uscita.
function(passo cartella atteso righe)
  string(REPLACE ";" "\n" testo "${righe}")
  file(WRITE "${USCITA}/ingresso" "${PW}\n${testo}\n")
  execute_process(COMMAND "${KZERO}" ${ARGN} --scrivi "${USCITA}/${cartella}" --utente TITOLARE --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
  if(NOT r EQUAL 0 OR NOT o MATCHES "${atteso}")
    message(FATAL_ERROR "kzero ${ARGN}: ${r} ${o} ${e}")
  endif()
endfunction()
set(RIF --riferimento "telefonata del 12/9" --data 2026-09-12)

file(COPY "${USCITA}/chiuso/" DESTINATION "${USCITA}/letto")
execute_process(COMMAND "${KZERO}" leggi-schede-persona "${USCITA}/k032-finestre.xlsx" "${USCITA}/letto" --profilo PSP-CVA --contratto CT-PERSONE
                        --data 2026-09-10 --riferimento "mail del committente" --stessa-persona "2002=2001;2005=2004"
                        --scrivi "${USCITA}/letto" --utente TITOLARE --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT r EQUAL 0 OR NOT o MATCHES "Nuove 7")
  message(FATAL_ERROR "kzero leggi-schede-persona: ${r} ${o} ${e}")
endif()

file(COPY "${USCITA}/letto/" DESTINATION "${USCITA}/derogato")
passo(derogato "Deroga scritta" "giorni: lunedi;dalle: 09:30;alle: 09:45;motivo: terapia del mattino (inventato);autorizzata da: responsabile del centro (inventato)"
      deroga-persona "${USCITA}/derogato" --scheda SP-000001 --dal 2026-09-14 --al 2026-12-21 ${RIF})

file(COPY "${USCITA}/derogato/" DESTINATION "${USCITA}/spostato")
passo(spostato "confermato 09:00" "lunedi: confermato"
      orario-persona "${USCITA}/spostato" --scheda SP-000001 --dal 2027-01-11 ${RIF})
passo(spostato "cambiato 09:40" "lunedi: 09:40"
      orario-persona "${USCITA}/spostato" --scheda SP-000001 --dal 2026-09-14 ${RIF})

file(COPY "${USCITA}/spostato/" DESTINATION "${USCITA}/scaduto")
passo(scaduto "tolte le scelte" ""
      orario-persona "${USCITA}/scaduto" --scheda SP-000001 --dal 2027-01-11 --togli ${RIF})

# Il bordo della ditta piu' largo della regola: aziende.json e' un file comune, in chiaro anche nel pacchetto chiuso.
file(COPY "${USCITA}/letto/" DESTINATION "${USCITA}/largo")
file(READ "${USCITA}/largo/aziende.json" dati)
trova("${dati}" aziende azienda ALFA n)
string(JSON dati SET "${dati}" aziende ${n} finestre_centri 0 andata_minuti 45)
file(WRITE "${USCITA}/largo/aziende.json" "${dati}\n")
