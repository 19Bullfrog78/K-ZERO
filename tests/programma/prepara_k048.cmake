# K-Zero - prepara le prove sul programma delle corse annullate (K-048): dalla copia "due" di tests/programma/prepara_k045.cmake, con i comandi del programma, la copia "ferme" di
# questa cartella. Il turno T-PRIMO in novembre e dicembre fa anche la corsa delle 06:03. Dati inventati:
# - dal 9 al 13 novembre la corsa e' annullata, con la conferma e l'orario "dopo"; il 16 novembre tutte le corse dell'azienda hanno un preavviso;
# - dall'1 al 4 dicembre era annullata, il 2 un altro turno ha preso il mezzo, e la corsa e' stata rimessa: il 2 resta da riorganizzare.
# Uso: cmake -DKZERO=<kzero> -DK045=<cartella preparata dal K-045> -DUSCITA=<cartella> -P prepara_k048.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
file(READ "${K045}/pw" PW)
file(WRITE "${USCITA}/pw" "${PW}")
file(COPY "${K045}/due/" DESTINATION "${USCITA}/ferme")
set(P "${USCITA}/ferme")
function(passo nome atteso)
  cmake_parse_arguments(A "" "" "RIGHE;ARGOMENTI" ${ARGN})
  set(testo "${PW}")
  foreach(r IN LISTS A_RIGHE)
    string(APPEND testo "${r}\n")
  endforeach()
  file(WRITE "${USCITA}/ingresso-${nome}" "${testo}")
  execute_process(COMMAND "${KZERO}" ${A_ARGOMENTI} --riferimento "mail del committente" --data 2026-11-02 --utente TITOLARE --password-da-ingresso --scrivi "${P}"
                  INPUT_FILE "${USCITA}/ingresso-${nome}" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "passo ${nome}: ${r} ${e}")
  endif()
  string(FIND "${o}" "${atteso}" dove)
  if(dove EQUAL -1)
    message(FATAL_ERROR "passo ${nome}: manca \"${atteso}\" in:\n${o}")
  endif()
endfunction()
set(conferma "confermata da: mail del committente" "confermata il: 2026-11-01 18:30")
passo(turno "DA RISTAMPARE" RIGHE "aggiungi corsa: C-CL-000001"
      ARGOMENTI cambia-turno "${P}" --turno T-PRIMO --dal 2026-11-01 --al 2026-12-31)
passo(ferma "comincia alle 07:15 invece delle 06:03" RIGHE "motivo: Neve" ${conferma} "orario autista: dopo" ARGOMENTI interrompi-corse "${P}" --corse CL-000001 --dal 2026-11-09 --al 2026-11-13 --decisa-da committente)
passo(preavviso "Preavviso 1 scritto" RIGHE "motivo: Domani neve" ARGOMENTI nuovo-preavviso "${P}" --azienda ALFA --dal 2026-11-16 --al 2026-11-16)
passo(dicembre "NON SI FA" RIGHE "motivo: Sciopero" ${conferma} ARGOMENTI interrompi-corse "${P}" --corse CL-000001 --dal 2026-12-01 --al 2026-12-04 --decisa-da causa_esterna)
passo(occupa "K-CTR-259" RIGHE "calendario: CAL-FERIALI" "mezzo: ALFA-05" "inizio: F-STAZIONE" "fine: F-STAZIONE" "attivita: PULIZIA / F-STAZIONE / 06:05-06:25"
      ARGOMENTI nuovo-turno "${P}" --turno T-OCCUPA --azienda ALFA --ruolo autista --dal 2026-12-02 --al 2026-12-02)
# Un utente che non puo' aprire i dati personali (le assenze).
file(WRITE "${USCITA}/ingresso-parti" "${PW}una frase lunga per chi legge meno\nuna frase lunga per chi legge meno\n")
execute_process(COMMAND "${KZERO}" aggiungi-utente --utente TITOLARE --nuovo-utente PARTI --permessi particolari --scrivi "${P}" --password-da-ingresso
                INPUT_FILE "${USCITA}/ingresso-parti" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "aggiungi-utente: ${r} ${e}")
endif()
passo(torna "SI DEVE FARE e nessuno la fa, il 2026-12-02" ARGOMENTI togli-interruzione "${P}" --corse CL-000001 --dal 2026-12-01)
