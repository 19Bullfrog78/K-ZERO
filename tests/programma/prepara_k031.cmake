# K-Zero - prepara le prove sul programma delle schede persona (K-031): il pacchetto di prova (demo, codici esterni e profili di
# tests/esempi/k019-elenco, con il contratto CT-PERSONE e il profilo PSP-CVA di tests/esempi/k031-persone) chiuso con kzero chiudi
# dall'utente TITOLARE (tutti e due i permessi), con l'utente PERSONALI (solo i dati personali); i file Excel delle schede persona
# (k031-persone.xlsx, foglio "Sheet1" con le caselle unite, e k031-senza-unioni.xlsx, senza) costruiti dal testo (nessun .xlsx nel
# deposito). Sulla copia "letto" le schede lette con il programma (la scelta per la 1005, la 1002 della persona della 1001). Le prove
# lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DPREPARA=<prepara_k019> -DCREA=<crea_xlsx> -DELENCO=<tests/esempi/k019-elenco>
#            -DPERSONE=<tests/esempi/k031-persone> -DUSCITA=<cartella> -P prepara_k031.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
execute_process(COMMAND "${PREPARA}" "${ELENCO}" "${USCITA}/chiaro" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "prepara_k019: ${r}")
endif()
# Il contratto CT-PERSONE in coda ai contratti; il profilo delle schede persona.
file(READ "${USCITA}/chiaro/contratti.json" dati)
file(READ "${PERSONE}/contratti_in_piu.json" in_piu)
string(JSON quanti LENGTH "${in_piu}" contratti)
math(EXPR ultimo "${quanti} - 1")
foreach(i RANGE ${ultimo})
  string(JSON nuovo GET "${in_piu}" contratti ${i})
  string(JSON n LENGTH "${dati}" contratti)
  string(JSON dati SET "${dati}" contratti ${n} "${nuovo}")
endforeach()
file(WRITE "${USCITA}/chiaro/contratti.json" "${dati}\n")
file(COPY "${PERSONE}/profili_schede_persona.json" DESTINATION "${USCITA}/chiaro")
set(PW "una frase lunga per le schede persona di prova")
file(WRITE "${USCITA}/pw" "${PW}\n")
execute_process(COMMAND "${KZERO}" chiudi "${USCITA}/chiaro" --scrivi "${USCITA}/chiuso" --utente TITOLARE --conservazione 2099-12-31
                        --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero chiudi: ${r}")
endif()
file(WRITE "${USCITA}/pw2" "${PW}\nun'altra frase lunga per chi vede solo i dati personali\n")
execute_process(COMMAND "${KZERO}" aggiungi-utente --scrivi "${USCITA}/chiuso" --utente TITOLARE --nuovo-utente PERSONALI --permessi personali
                        --password-da-ingresso
                INPUT_FILE "${USCITA}/pw2" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero aggiungi-utente: ${r}")
endif()
file(REMOVE_RECURSE "${USCITA}/chiaro")
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k031-persone.xlsx" "Sheet1=${PERSONE}/schede.tsv@${PERSONE}/unioni.txt" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx: ${r}")
endif()
# Lo stesso foglio senza le caselle unite (K-ERR-044).
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k031-senza-unioni.xlsx" "Sheet1=${PERSONE}/schede.tsv" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx senza unioni: ${r}")
endif()
file(COPY "${USCITA}/chiuso/" DESTINATION "${USCITA}/letto")
execute_process(COMMAND "${KZERO}" leggi-schede-persona "${USCITA}/k031-persone.xlsx" "${USCITA}/letto" --profilo PSP-CVA --contratto CT-PERSONE
                        --data 2026-09-10 --riferimento "mail del committente" --validita-scheda "1005=presa-in-carico"
                        --stessa-persona "1002=1001" --scrivi "${USCITA}/letto" --utente TITOLARE --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT r EQUAL 0 OR NOT o MATCHES "Nuove 5")
  message(FATAL_ERROR "kzero leggi-schede-persona: ${r} ${o} ${e}")
endif()
