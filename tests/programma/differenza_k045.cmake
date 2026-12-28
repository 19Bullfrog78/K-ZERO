# K-Zero - prova per differenza del K-045: le uscite delle schede, dei posti, dei punti e dei legami sono identiche con e senza le linee. Dalla
# copia "legato" del pacchetto di prova del K-034 (schede del committente e delle persone, elenco, punti, limiti, legami) si fa la copia "linee",
# con un lotto, due linee e due corse scritte con i comandi del programma. Ogni comando qui sotto, in testo e in JSON, con tutti i dati, deve dare
# la stessa uscita sulle due copie. Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DK034=<cartella preparata dal K-034> -DUSCITA=<cartella di lavoro> -P differenza_k045.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
set(PW "una frase lunga per i posti di prova")
file(WRITE "${USCITA}/pw" "${PW}\n")
file(COPY "${K034}/legato/" DESTINATION "${USCITA}/linee")
function(passo nome)
  cmake_parse_arguments(A "" "" "RIGHE;ARGOMENTI" ${ARGN})
  set(testo "${PW}\n")
  foreach(r IN LISTS A_RIGHE)
    string(APPEND testo "${r}\n")
  endforeach()
  file(WRITE "${USCITA}/ingresso-${nome}" "${testo}")
  execute_process(COMMAND "${KZERO}" ${A_ARGOMENTI} --riferimento "mail di prova" --data 2026-09-12 --utente TITOLARE --password-da-ingresso --scrivi "${USCITA}/linee"
                  INPUT_FILE "${USCITA}/ingresso-${nome}" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "passo ${nome}: ${r} ${e}")
  endif()
endfunction()
passo(lotto RIGHE "nome: Lotto A" ARGOMENTI lotto-linee "${USCITA}/linee" --lotto LOTTO-A --contratto CT-LIN)
# Anche una linea con lo stesso contratto delle schede (CT-SCU), nel lotto che ha gia' i servizi scolastici.
passo(linea-bc RIGHE "nome: La linea delle 7.03" "lotto: LOTTO-2" "corsa: B-C delle 7.03" "dal: 2026-09-14" "al: 2027-06-10" "calendario: CAL-FERIALI"
                     "giorni: lunedi, martedi, mercoledi, giovedi, venerdi" "fermata: 07:03 / F-STAZIONE" "fermata: 07:27 / F-PRADELLO / km 13,5"
      ARGOMENTI nuova-linea "${USCITA}/linee" --contratto CT-SCU)
passo(linea-ab RIGHE "nome: Il pezzo del sabato" "lotto: LOTTO-A" "corsa: A-B del sabato" "dal: 2026-09-19" "al: 2027-06-05" "calendario: CAL-FERIALI" "giorni: sabato"
                     "fermata: 05:50 / F-LAGOBELLO" "fermata: 06:05 / F-STAZIONE / km 7"
      ARGOMENTI nuova-linea "${USCITA}/linee" --contratto CT-LIN)
set(comandi "posti-liberi" "confronta-schede" "legami-persona" "schede-persona" "schede-ditta" "proponi-punti --dal 2026-09-14" "proponi-legami --dal 2026-09-14"
            "riepilogo-scheda --scheda SCH-4000911-1")
set(errori "")
foreach(comando IN LISTS comandi)
  separate_arguments(parti UNIX_COMMAND "${comando}")
  list(POP_FRONT parti nome)
  foreach(formato testo json)
    foreach(copia "${K034}/legato" "${USCITA}/linee")
      file(REMOVE_RECURSE "${USCITA}/lavoro")   # sempre una copia: aprire la cassaforte scrive il registro degli accessi
      file(COPY "${copia}/" DESTINATION "${USCITA}/lavoro")
      execute_process(COMMAND "${KZERO}" ${nome} "${USCITA}/lavoro" ${parti} --formato ${formato} --includi-dati-personali --includi-dati-particolari
                              --utente TITOLARE --password-da-ingresso
                      INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
      if(NOT r EQUAL 0 OR "${o}" STREQUAL "")
        message(FATAL_ERROR "kzero ${comando} (${formato}) su ${copia}: uscita ${r}\n${e}")
      endif()
      if(copia STREQUAL "${USCITA}/linee")
        if(NOT "${o}" STREQUAL "${prima}")
          file(WRITE "${USCITA}/${nome}.${formato}.senza" "${prima}")
          file(WRITE "${USCITA}/${nome}.${formato}.con" "${o}")
          string(APPEND errori "- kzero ${comando} (${formato}): diverso con le linee (${USCITA}/${nome}.${formato}.senza e .con)\n")
        endif()
      else()
        set(prima "${o}")
      endif()
    endforeach()
  endforeach()
endforeach()
if(NOT errori STREQUAL "")
  message(FATAL_ERROR "Le linee cambiano altre uscite:\n${errori}")
endif()
