# K-Zero - prepara le prove sul programma dell'ora diversa e del visto sull'ora (K-037): parte dalla copia "legato" del K-035
# (tests/programma/prepara_k035.cmake, gia' preparata nella sua cartella, con gli utenti TITOLARE, PERSONALI, PARTICOLARI ed ENTRAMBI) e
# scrive con il programma (TITOLARE) l'orario della ditta e i visti. Le copie:
# - "confermato": "legato" con l'orario confermato (09:00) di SP-000010 (la 4000951 alle 09:05: K-CTR-245), SP-000012 (la 4000952 alle 08:50,
#   prima dell'apertura: K-CTR-219 e 245) e SP-000014 (la 4000953 alle 09:40, fuori dalla regola: K-CTR-220 e 245), dal 2026-09-14;
# - "visto": "confermato" con i visti sull'ora del lunedi' di SP-000010, SP-000012 e SP-000014 (dal 2026-09-14), con un motivo;
# - "visto-altro": lo stesso con un altro motivo, l'unica differenza (la prova per differenza (a), tests/programma/differenza_k037.cmake);
# - "visto-senza": "visto" senza il motivo del visto di SP-000010, come in un file scritto a mano (kzero esporta, il motivo tolto, kzero
#   richiudi: stessi utenti, stesso registro): K-CTR-214 variante 17 (P8 dell'arbitro: da fuori non si deve vedere). Anche "visto" e
#   "visto-altro" fanno lo stesso giro (senza togliere niente): le tre copie hanno lo stesso numero di chiusure e di voci del registro;
# - "visto-derogato": "visto" con la deroga di SP-000014 (lunedi', mercoledi' e giovedi', dal 2026-10-05 al 2026-11-30, 09:30-09:45) nei
#   giorni del suo visto, l'unica differenza (la prova per differenza (b)).
# Le prove lavorano sempre su una copia. Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DK035=<cartella preparata dal K-035> -DUSCITA=<cartella> -P prepara_k037.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K035}/legato/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-035 (${K035}/legato)")
endif()
set(PW "una frase lunga per i posti di prova")
set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)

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

# La copia "confermato".
file(COPY "${K035}/legato/" DESTINATION "${USCITA}/confermato")
foreach(scheda SP-000010 SP-000012 SP-000014)
  passo(confermato "${scheda}" "tutti: confermato" orario-persona "${USCITA}/confermato" --scheda ${scheda} --dal 2026-09-14 ${RIF})
endforeach()

# Le copie con i visti del lunedi', uguali tranne il motivo.
function(visti copia motivo)
  file(COPY "${USCITA}/confermato/" DESTINATION "${USCITA}/${copia}")
  foreach(scheda SP-000010 SP-000012 SP-000014)
    passo(${copia} "Visto sull'ora scritto per la scheda persona ${scheda}, lunedi dal 2026-09-14" "motivo: ${motivo}"
          orario-visto "${USCITA}/${copia}" --scheda ${scheda} --giorno lunedi --dal 2026-09-14 ${RIF})
  endforeach()
endfunction()
visti(visto "la famiglia preferisce arrivare dopo (inventato)")
visti(visto-altro "il centro apre la porta alle 09:05 (inventato)")

# Il giro "kzero esporta, poi kzero richiudi nella stessa cassaforte" per "visto", "visto-altro" e "visto-senza", cosi' le tre copie hanno lo
# stesso numero di chiusure e di voci del registro; in "visto-senza" (copiata da "visto" prima del giro) il motivo del visto di SP-000010 e'
# tolto a mano, come in un file scritto a mano.
file(COPY "${USCITA}/visto/" DESTINATION "${USCITA}/visto-senza")
file(WRITE "${USCITA}/ingresso" "${PW}\n")
function(giro copia togli_motivo)
  file(REMOVE_RECURSE "${USCITA}/chiaro")
  execute_process(COMMAND "${KZERO}" esporta "${USCITA}/${copia}" --scrivi "${USCITA}/chiaro" --utente TITOLARE --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "kzero esporta ${copia}: ${r} ${e}")
  endif()
  if(togli_motivo)
    file(READ "${USCITA}/chiaro/schede_persona.json" dati)
    string(JSON quante LENGTH "${dati}" schede)
    math(EXPR ultima "${quante} - 1")
    set(tolto FALSE)
    foreach(i RANGE ${ultima})
      string(JSON codice GET "${dati}" schede ${i} codice)
      if(codice STREQUAL "SP-000010")
        string(JSON motivo GET "${dati}" schede ${i} visti_ora 0 motivo)
        if(NOT motivo STREQUAL "la famiglia preferisce arrivare dopo (inventato)")
          message(FATAL_ERROR "il visto di SP-000010 nell'uscita in chiaro: ${motivo}")
        endif()
        string(JSON dati REMOVE "${dati}" schede ${i} visti_ora 0 motivo)
        set(tolto TRUE)
      endif()
    endforeach()
    if(NOT tolto)
      message(FATAL_ERROR "SP-000010 non e' nell'uscita in chiaro")
    endif()
    file(WRITE "${USCITA}/chiaro/schede_persona.json" "${dati}\n")
  endif()
  execute_process(COMMAND "${KZERO}" richiudi "${USCITA}/chiaro" --scrivi "${USCITA}/${copia}" --utente TITOLARE --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "kzero richiudi ${copia}: ${r} ${e}")
  endif()
  file(REMOVE_RECURSE "${USCITA}/chiaro")
endfunction()
giro(visto FALSE)
giro(visto-altro FALSE)
giro(visto-senza TRUE)

# La copia "visto-derogato": "visto" con la deroga di SP-000014, l'unica differenza.
file(COPY "${USCITA}/visto/" DESTINATION "${USCITA}/visto-derogato")
passo(visto-derogato "Deroga scritta per la scheda persona SP-000014"
      "giorni: lunedi, mercoledi, giovedi;dalle: 09:30;alle: 09:45;motivo: inserimento graduale (inventato);autorizzata da: responsabile del centro (inventato)"
      deroga-persona "${USCITA}/visto-derogato" --scheda SP-000014 --dal 2026-10-05 --al 2026-11-30 ${RIF})
file(REMOVE "${USCITA}/ingresso")
