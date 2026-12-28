# K-Zero - prepara le prove sul programma delle linee (K-045): il pacchetto demo chiuso con kzero chiudi dall'utente TITOLARE (tutti e due i
# permessi) e, scritte con i comandi del programma: la copia "due" (il lotto LOTTO-A con la linea B-C e, fuori dal lotto, la linea A-B; la corsa
# B-C dal lunedi' al venerdi' e la corsa del sabato A-B-C, che fa tutte e due). La copia "vuoto" e' il demo chiuso senza linee. Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DDEMO=<esempi/demo> -DUSCITA=<cartella> -P prepara_k045.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
set(PW "una frase lunga per le linee di prova")
file(WRITE "${USCITA}/pw" "${PW}\n")
execute_process(COMMAND "${KZERO}" chiudi "${DEMO}" --scrivi "${USCITA}/vuoto" --utente TITOLARE --conservazione 2099-12-31 --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero chiudi: ${r}")
endif()
file(COPY "${USCITA}/vuoto/" DESTINATION "${USCITA}/due")
set(P "${USCITA}/due")
set(RIF --riferimento "mail del committente del 1/9" --data 2026-09-03)
function(passo nome)
  cmake_parse_arguments(A "" "" "RIGHE;ARGOMENTI" ${ARGN})
  set(testo "${PW}\n")
  foreach(r IN LISTS A_RIGHE)
    string(APPEND testo "${r}\n")
  endforeach()
  file(WRITE "${USCITA}/ingresso-${nome}" "${testo}")
  execute_process(COMMAND "${KZERO}" ${A_ARGOMENTI} ${RIF} --utente TITOLARE --password-da-ingresso --scrivi "${P}"
                  INPUT_FILE "${USCITA}/ingresso-${nome}" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "passo ${nome}: ${r} ${e}")
  endif()
endfunction()
passo(lotto RIGHE "nome: Lotto A" "nota: Affidato a settembre." ARGOMENTI lotto-linee "${P}" --lotto LOTTO-A --contratto CT-LIN)
passo(linea-bc RIGHE "nome: La linea delle 6.03" "lotto: LOTTO-A" "codice esterno: Trasporti di prova / linea / B12" "corsa: B-C delle 6.03"
                     "dal: 2026-09-14" "al: 2027-06-10" "calendario: CAL-FERIALI" "giorni: lunedi, martedi, mercoledi, giovedi, venerdi"
                     "fermata: 06:03 / F-STAZIONE" "fermata: 06:08 / F-VALFONDA-PIAZZA / transito" "fermata: 06:20 / F-CASTELROVO-ALTO / km 8,4"
                     "fermata: 06:27 / F-PRADELLO / km 5,1" "km totali: pieni 13,5 / vuoti 0"
      ARGOMENTI nuova-linea "${P}" --contratto CT-LIN)
passo(linea-ab RIGHE "nome: Pezzo Lagobello - Stazione del sabato" ARGOMENTI nuova-linea "${P}" --contratto CT-LIN)
passo(corsa-abc RIGHE "corsa: A-B-C del sabato" "linea: LN-000002 / da F-LAGOBELLO / a F-STAZIONE" "linea: LN-000001 / da F-STAZIONE / a F-PRADELLO"
                      "dal: 2026-09-19" "al: 2027-06-05" "calendario: CAL-FERIALI" "giorni: sabato" "fermata: 05:50 / F-LAGOBELLO"
                      "fermata: 06:05 / F-STAZIONE / km 7" "fermata: 06:22 / F-CASTELROVO-ALTO / km 8,4" "fermata: 06:29 / F-PRADELLO / km 5,1"
      ARGOMENTI nuova-corsa-linea "${P}")
