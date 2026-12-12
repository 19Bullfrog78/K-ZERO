# K-Zero - prepara le prove sul programma delle finestre, dell'ora diversa e del visto sulla scheda B della catena (K-039): parte dalla copia
# "base" delle prove della catena (tests/programma/prepara_k038.cmake, gia' preparata nella sua cartella), legge con il programma le schede di
# tests/esempi/k039-orari-b (sei schede del committente CVA con il contratto CT-SCU), cambia l'orario del centro Il Faro (SC-CENTRO, solo in
# questa copia: dalle 08:30 alle 16:15, senza "arrivo entro") e scrive con il programma (TITOLARE) le copie su cui lavorano le prove, uguali al
# pacchetto in memoria di tests/test_catena.cpp (le prove del K-039), con i tre utenti in piu' del K-035 (PERSONALI, PARTICOLARI, ENTRAMBI):
# - "ora": le catene sulla B tutti i giorni (SP-000010 con la SCH-4000962-1, al centro alle 08:50; SP-000011 con la SCH-4000968-1, dal centro
#   alle 16:10) e l'orario della ditta confermato (08:45 e 16:00): K-CTR-245 varianti 2 e 3 sulla scheda B;
# - "visto": su "ora" il visto sull'ora del lunedi' di SP-000010 (kzero orario-visto, sulla scheda B);
# - "legato": "ora" con il centro che vuole l'arrivo entro le 08:45 (la B alle 08:50 e' fuori dalla regola: K-CTR-220 variante 4);
# - "derogato": su "legato" una deroga del lunedi' di SP-000010 dalle 08:46 alle 08:55, dal 2026-10-05 al 2026-11-30, poi scaduta (K-CTR-220
#   variante 5). "legato" e "derogato" sono le due copie della prova per differenza (tests/programma/differenza_k035.cmake).
# I file Excel si costruiscono dai testi (nessun .xlsx nel deposito). Le prove lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK038=<cartella preparata dal K-038> -DORARI=<tests/esempi/k039-orari-b> -DUSCITA=<cartella>
#            -P prepara_k039.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K038}/base/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-038 (${K038}/base)")
endif()
file(COPY "${K038}/base/" DESTINATION "${USCITA}/ora")
set(PW "una frase lunga per i posti di prova")

execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k039-schede.xlsx" "Schede=${ORARI}/schede.tsv" "Fermate=${ORARI}/fermate.tsv"
                        "Date=${ORARI}/date.tsv"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx schede: ${r}")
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

# L'orario del centro Il Faro (SC-CENTRO) nel file scuole.json di una cartella (un dato comune, in chiaro): "entro" vuoto = senza "arrivo entro".
function(centro cartella inizio fine entro)
  set(f "${USCITA}/${cartella}/scuole.json")
  file(READ "${f}" j)
  string(JSON n LENGTH "${j}" scuole)
  math(EXPR ultimo "${n} - 1")
  set(trovato FALSE)
  foreach(i RANGE ${ultimo})
    string(JSON codice GET "${j}" scuole ${i} codice)
    if(codice STREQUAL "SC-CENTRO")
      string(JSON j SET "${j}" scuole ${i} orari 0 inizio "\"${inizio}\"")
      string(JSON j SET "${j}" scuole ${i} orari 0 fine "\"${fine}\"")
      if(entro STREQUAL "")
        string(JSON j REMOVE "${j}" scuole ${i} orari 0 arrivo_entro)
      else()
        string(JSON j SET "${j}" scuole ${i} orari 0 arrivo_entro "\"${entro}\"")
      endif()
      set(trovato TRUE)
    endif()
  endforeach()
  if(NOT trovato)
    message(FATAL_ERROR "manca il centro SC-CENTRO in ${f}")
  endif()
  file(WRITE "${f}" "${j}")
endfunction()

set(O "${USCITA}/ora")
set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
passo(ora "Schede: 6 nuove" ""
      leggi-schede "${USCITA}/k039-schede.xlsx" "${O}" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10 --riferimento "mail del committente"
      --validita attivazione)
centro(ora "08:30" "16:15" "")
passo(ora "Catena: poi la scheda B SCH-4000962-1"
      "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE / scheda b: SCH-4000962-1 / L-TRASB-PONTE -> L-CENTRO"
      lega-persona "${O}" --scheda SP-000010 --dal 2026-09-14 ${RIF})
passo(ora "Catena: poi la scheda B SCH-4000968-1"
      "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352 / scheda b: SCH-4000968-1 / L-CENTRO -> L-TRASB-PONTE"
      lega-persona "${O}" --scheda SP-000011 --dal 2026-09-14 ${RIF})
passo(ora "SP-000010" "tutti: confermato" orario-persona "${O}" --scheda SP-000010 --dal 2026-09-14 ${RIF})
passo(ora "SP-000011" "tutti: confermato" orario-persona "${O}" --scheda SP-000011 --dal 2026-09-14 ${RIF})

# Gli utenti in piu' (la prova per differenza), come nel K-035 (tests/programma/prepara_k035.cmake).
foreach(u "PERSONALI=personali=un'altra frase lunga per chi vede solo i dati personali"
          "PARTICOLARI=particolari=un'altra frase lunga per chi vede solo i dati particolari"
          "ENTRAMBI=tutti=un'altra frase lunga per chi vede tutti e due")
  string(REPLACE "=" ";" c "${u}")
  list(GET c 0 codice)
  list(GET c 1 permessi)
  list(GET c 2 password)
  file(WRITE "${USCITA}/ingresso" "${PW}\n${password}\n")
  execute_process(COMMAND "${KZERO}" aggiungi-utente --scrivi "${O}" --utente TITOLARE --nuovo-utente ${codice} --permessi ${permessi}
                          --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "kzero aggiungi-utente ${codice}: ${r} ${e}")
  endif()
endforeach()

# La copia "visto": il visto del lunedi' di SP-000010, sulla scheda B.
file(COPY "${USCITA}/ora/" DESTINATION "${USCITA}/visto")
passo(visto "la scheda B della catena" "motivo: la famiglia preferisce cosi' (inventato)"
      orario-visto "${USCITA}/visto" --scheda SP-000010 --giorno lunedi --dal 2026-09-14 ${RIF})

# Le copie "legato" (arrivo entro le 08:45) e "derogato" (con la deroga, poi scaduta).
file(COPY "${USCITA}/ora/" DESTINATION "${USCITA}/legato")
centro(legato "08:30" "16:15" "08:45")
file(COPY "${USCITA}/legato/" DESTINATION "${USCITA}/derogato")
passo(derogato "SP-000010"
      "giorni: lunedi;dalle: 08:46;alle: 08:55;motivo: terapia del mattino (inventato);autorizzata da: responsabile del centro (inventato)"
      deroga-persona "${USCITA}/derogato" --scheda SP-000010 --dal 2026-10-05 --al 2026-11-30 ${RIF})
file(REMOVE "${USCITA}/ingresso" "${USCITA}/k039-schede.xlsx")
