# K-Zero - prepara le prove sul programma delle schede persona (K-031): il pacchetto di prova (demo, codici esterni e profili di
# tests/esempi/k019-elenco, con il contratto CT-PERSONE e il profilo PSP-CVA di tests/esempi/k031-persone) chiuso con kzero chiudi
# dall'utente TITOLARE (tutti e due i permessi), con l'utente PERSONALI (solo i dati personali); i file Excel delle schede persona
# (k031-persone.xlsx, foglio "Sheet1" con le caselle unite, e k031-senza-unioni.xlsx, senza) costruiti dal testo (nessun .xlsx nel
# deposito). Sulla copia "letto" le schede lette con il programma (la scelta per la 1005, la 1002 della persona della 1001); sulla copia
# "nonni" (K-040) in piu' la versione a mano di SP-000001 con l'arrivo a PP-01 e il file Excel con l'orario del lunedi' della 1001 cambiato
# (k031-lunedi-cambiato.xlsx). Le prove lavorano sempre su una copia (BASE). Dati inventati.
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

# K-040: la copia "nonni": su "letto" la versione a mano di SP-000001 dal 2026-10-05 con l'arrivo a PP-01 (un luogo privato porta a porta, la
# casa dei nonni), e il file Excel con l'orario del lunedi' della 1001 cambiato (08:45 invece di 09:00): un file DIVERSO da quello letto
# prima. Rileggendolo con la presa in carico prima del Dal la versione nuova vale dal Dal e toglie la versione a mano (le prove dei luoghi
# ricordati delle schede utente).
file(COPY "${USCITA}/letto/" DESTINATION "${USCITA}/nonni")
file(WRITE "${USCITA}/ingresso-nonni" "${PW}\narrivo: PP-01\n")
execute_process(COMMAND "${KZERO}" cambia-scheda-persona "${USCITA}/nonni" --scheda SP-000001 --dal 2026-10-05 --riferimento "telefonata della famiglia"
                        --data 2026-10-01 --scrivi "${USCITA}/nonni" --utente TITOLARE --password-da-ingresso
                INPUT_FILE "${USCITA}/ingresso-nonni" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT r EQUAL 0 OR NOT o MATCHES "versione nuova 2")
  message(FATAL_ERROR "kzero cambia-scheda-persona: ${r} ${o} ${e}")
endif()
file(READ "${PERSONE}/schede.tsv" tsv)
string(FIND "${tsv}" "\t#1001\t" p1)
string(SUBSTRING "${tsv}" 0 ${p1} prima)
string(SUBSTRING "${tsv}" ${p1} -1 dopo)
string(FIND "${dopo}" "#36526.375" p2)   # la prima ora della riga della 1001: Lunedi', Arrivo
if(p1 LESS 0 OR p2 LESS 0)
  message(FATAL_ERROR "schede.tsv: la riga della 1001 o la sua ora del lunedi' non c'e'")
endif()
string(SUBSTRING "${dopo}" 0 ${p2} a)
math(EXPR p3 "${p2} + 10")
string(SUBSTRING "${dopo}" ${p3} -1 b)
file(WRITE "${USCITA}/schede-lunedi-cambiato.tsv" "${prima}${a}#36526.364583333336${b}")
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k031-lunedi-cambiato.xlsx" "Sheet1=${USCITA}/schede-lunedi-cambiato.tsv@${PERSONE}/unioni.txt"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx lunedi' cambiato: ${r}")
endif()
