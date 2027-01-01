# K-Zero - prepara le prove sul programma dei cambi temporanei delle linee (K-046): dalla copia "due" di tests/programma/prepara_k045.cmake, con i comandi
# del programma, la copia "due" di questa cartella: una deviazione di due settimane, una del solo giovedi', un'interruzione di uno sciopero su tutte
# le corse, una aperta e due domeniche aggiunte (una durante la deviazione). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DK045=<cartella preparata dal K-045> -DUSCITA=<cartella> -P prepara_k046.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
file(READ "${K045}/pw" PW)
file(WRITE "${USCITA}/pw" "${PW}")
file(COPY "${K045}/due/" DESTINATION "${USCITA}/due")
set(P "${USCITA}/due")
function(passo nome)
  cmake_parse_arguments(A "" "" "RIGHE;ARGOMENTI" ${ARGN})
  set(testo "${PW}")
  foreach(r IN LISTS A_RIGHE)
    string(APPEND testo "${r}\n")
  endforeach()
  file(WRITE "${USCITA}/ingresso-${nome}" "${testo}")
  string(REPLACE "__E__" "\\;" A_ARGOMENTI "${A_ARGOMENTI}")   # il ";" degli elenchi si scrive __E__, se no CMake lo divide
  execute_process(COMMAND "${KZERO}" ${A_ARGOMENTI} --riferimento "mail del committente del 2/9" --data 2026-09-04 --utente TITOLARE --password-da-ingresso
                          --scrivi "${P}"
                  INPUT_FILE "${USCITA}/ingresso-${nome}" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "passo ${nome}: ${r} ${e}")
  endif()
endfunction()
passo(lavori RIGHE "motivo: Lavori a Castelrovo" "togli fermata: F-CASTELROVO-ALTO" "km: F-PRADELLO pieni 12,0"
      ARGOMENTI nuova-deviazione "${P}" --corsa CL-000001 --dal 2026-10-05 --al 2026-10-16)
passo(mercato RIGHE "motivo: Mercato" "giorni: giovedi" "orario: F-STAZIONE 05:55"
      ARGOMENTI nuova-deviazione "${P}" --corsa CL-000001 --dal 2027-02-01 --al 2027-03-31)
passo(ponte RIGHE "motivo: Ponte chiuso" "testo esposto: DEVIATA" "orario: F-STAZIONE 05:50"
      ARGOMENTI nuova-deviazione "${P}" --corsa CL-000001 --dal 2027-05-03)
passo(sciopero RIGHE "motivo: Sciopero" "confermata da: mail del committente" "confermata il: 2026-09-03 08:00" ARGOMENTI interrompi-corse "${P}" --corse CL-000001__E__CL-000002 --dal 2026-11-13 --al 2026-11-14 --decisa-da causa_esterna)
passo(frana RIGHE "motivo: Frana" "confermata da: mail del committente" "confermata il: 2026-09-03 08:00" ARGOMENTI interrompi-corse "${P}" --corse CL-000002 --dal 2027-05-24 --decisa-da azienda)
passo(fiera RIGHE "motivo: Fiera" ARGOMENTI aggiungi-date-corsa "${P}" --corsa CL-000001 --date 2026-10-11__E__2026-09-27)
