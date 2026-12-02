# K-Zero - prepara le prove sul programma dei posti liberi per giro (K-028): il pacchetto di prova (demo, profili e codici esterni di
# tests/esempi/k019-elenco, i codici esterni di k021-schede, k023-schede e k024-schede, i profili delle schede alla versione 4 di k026-schede, il
# mezzo da 17 posti di tests/esempi/k028-posti) chiuso con kzero chiudi dall'utente TITOLARE (tutti e due i permessi); i file Excel delle nove
# schede (k028-schede.xlsx) e dei sedici utenti (k028-elenco.xlsx), costruiti dai testi (nessun .xlsx nel deposito). Sulla copia "letto" le
# schede e l'elenco letti con il programma; sulla copia "posti" i punti della dimostrazione, lo sblocco del mercoledi', il limite 15 del
# servizio 4000911 e il limite 5 del suo 3o giro, scritti con i comandi del programma. Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DPREPARA=<prepara_k019> -DCREA=<crea_xlsx> -DELENCO=<tests/esempi/k019-elenco> -DESEMPI=<tests/esempi>
#            -DUSCITA=<cartella> [-DDITTA=<tests/esempi/k029-ditta>] -P prepara_k028.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
execute_process(COMMAND "${PREPARA}" "${ELENCO}" "${USCITA}/chiaro" "${ESEMPI}/k021-schede" "${ESEMPI}/k023-schede" "${ESEMPI}/k024-schede"
                        "${ESEMPI}/k026-schede"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "prepara_k019: ${r}")
endif()
set(S "${ESEMPI}/k028-posti")
# Il mezzo da 17 posti in coda ai mezzi del demo.
file(READ "${USCITA}/chiaro/mezzi.json" mezzi)
file(READ "${S}/mezzi_in_piu.json" in_piu)
string(JSON quanti LENGTH "${in_piu}" mezzi)
math(EXPR ultimo "${quanti} - 1")
foreach(i RANGE ${ultimo})
  string(JSON nuovo GET "${in_piu}" mezzi ${i})
  string(JSON n LENGTH "${mezzi}" mezzi)
  string(JSON mezzi SET "${mezzi}" mezzi ${n} "${nuovo}")
endforeach()
file(WRITE "${USCITA}/chiaro/mezzi.json" "${mezzi}\n")
# K-029 (-DDITTA=<tests/esempi/k029-ditta>): il comune inventato che non manda schede e il suo contratto, in coda.
if(DEFINED DITTA)
  foreach(coppia "committenti" "contratti")
    file(READ "${USCITA}/chiaro/${coppia}.json" dati)
    file(READ "${DITTA}/${coppia}_in_piu.json" in_piu)
    string(JSON quanti LENGTH "${in_piu}" ${coppia})
    math(EXPR ultimo "${quanti} - 1")
    foreach(i RANGE ${ultimo})
      string(JSON nuovo GET "${in_piu}" ${coppia} ${i})
      string(JSON n LENGTH "${dati}" ${coppia})
      string(JSON dati SET "${dati}" ${coppia} ${n} "${nuovo}")
    endforeach()
    file(WRITE "${USCITA}/chiaro/${coppia}.json" "${dati}\n")
  endforeach()
endif()
set(PW "una frase lunga per i posti di prova")
file(WRITE "${USCITA}/pw" "${PW}\n")
execute_process(COMMAND "${KZERO}" chiudi "${USCITA}/chiaro" --scrivi "${USCITA}/chiuso" --utente TITOLARE --conservazione 2099-12-31
                        --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero chiudi: ${r}")
endif()
file(REMOVE_RECURSE "${USCITA}/chiaro")
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k028-schede.xlsx" "Schede=${S}/schede.tsv" "Fermate=${S}/fermate.tsv" "Date=${S}/date.tsv"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx schede: ${r}")
endif()
execute_process(COMMAND "${CREA}" "${S}/elenco.tsv" "${USCITA}/k028-elenco.xlsx" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx elenco: ${r}")
endif()
file(COPY "${USCITA}/chiuso/" DESTINATION "${USCITA}/letto")
execute_process(COMMAND "${KZERO}" leggi-schede "${USCITA}/k028-schede.xlsx" "${USCITA}/letto" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10
                        --riferimento "schede di settembre" --validita attivazione --scrivi "${USCITA}/letto" --utente TITOLARE --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o)
if(NOT r EQUAL 0 OR NOT o MATCHES "Schede: 9 nuove")
  message(FATAL_ERROR "kzero leggi-schede: ${r} ${o}")
endif()
execute_process(COMMAND "${KZERO}" leggi-elenco "${USCITA}/k028-elenco.xlsx" "${USCITA}/letto" --profilo PR-CVA --anno-scolastico 2026-2027
                        --elenco completo --scrivi "${USCITA}/letto" --utente TITOLARE --password-da-ingresso
                INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero leggi-elenco: ${r}")
endif()
# La copia "posti": i punti, lo sblocco e i due limiti, con i comandi del programma.
file(COPY "${USCITA}/letto/" DESTINATION "${USCITA}/posti")
function(passo nome)
  cmake_parse_arguments(A "" "" "RIGHE;ARGOMENTI" ${ARGN})
  set(testo "${PW}\n")
  foreach(r IN LISTS A_RIGHE)
    string(APPEND testo "${r}\n")
  endforeach()
  file(WRITE "${USCITA}/ingresso-${nome}" "${testo}")
  execute_process(COMMAND "${KZERO}" ${A_ARGOMENTI} --utente TITOLARE --password-da-ingresso --scrivi "${USCITA}/posti"
                  INPUT_FILE "${USCITA}/ingresso-${nome}" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "passo ${nome}: ${r} ${e}")
  endif()
endfunction()
set(P "${USCITA}/posti")
set(RIF --riferimento "mail della scuola del 12/9" --data 2026-09-12)
# I cinque attivi e il sospeso del 3o giro della 4000911/1 (Pradello, la 2a volta).
foreach(u U-000001 U-000002 U-000003 U-000004 U-000005 U-000006)
  passo(${u} RIGHE "punto: SCH-4000911-1 / F-PRADELLO / 2" ARGOMENTI assegna-punto "${P}" --utente-elenco ${u} --tratta AM --dal 2026-09-14 ${RIF})
endforeach()
passo(sblocco-ocra ARGOMENTI sblocco "${P}" --utente-elenco U-000006 --tratta AM --giorni mercoledi --riferimento "mail del committente del 10/9"
      --data 2026-09-10)
# Le due doppie: sullo stesso giro (Pradello e Castelrovo, 1o giro) e su giri diversi (Castelrovo nel 1o, Lagobello nel 2o).
passo(lilla RIGHE "punto: SCH-4000911-1 / F-PRADELLO / 1" "punto: SCH-4000911-1 / F-CASTELROVO / 1" "consenso: mail del committente del 8/9"
      ARGOMENTI assegna-punto "${P}" --utente-elenco U-000007 --tratta AM --dal 2026-09-14 ${RIF})
passo(perla RIGHE "punto: SCH-4000911-1 / F-CASTELROVO / 1" "punto: SCH-4000911-1 / F-LAGOBELLO / 1" "consenso: mail del committente del 8/9"
      ARGOMENTI assegna-punto "${P}" --utente-elenco U-000008 --tratta AM --dal 2026-09-14 ${RIF})
passo(oro RIGHE "punto: SCH-4000915-1 / F-PRADELLO / 1" ARGOMENTI assegna-punto "${P}" --utente-elenco U-000009 --tratta RM --dal 2026-09-14 ${RIF})
foreach(u U-000010 U-000011 U-000012)
  passo(${u} RIGHE "punto: SCH-4000914-1 / F-LAGOBELLO / 1" ARGOMENTI assegna-punto "${P}" --utente-elenco ${u} --tratta AM --dal 2026-09-21 ${RIF})
endforeach()
foreach(u U-000013 U-000014 U-000015 U-000016)
  passo(${u} RIGHE "punto: SCH-4000914-1 / F-PRADELLO / 1" ARGOMENTI assegna-punto "${P}" --utente-elenco ${u} --tratta AM --dal 2026-09-21 ${RIF})
endforeach()
passo(limite-servizio RIGHE "posti: 15" ARGOMENTI limite-posti "${P}" --servizio 4000911 --committente CVA --dal 2026-09-14
      --riferimento "decisione del titolare del 10/9" --data 2026-09-10)
passo(limite-giro RIGHE "posti: 5" "nota: il terzo giro passa da una strada stretta (dati inventati)"
      ARGOMENTI limite-posti "${P}" --scheda SCH-4000911-1 --giro 3 --dal 2026-09-14 --riferimento "decisione del titolare del 10/9" --data 2026-09-10)
# K-029 (-DDITTA): le schede della ditta sulla copia "posti", con i comandi del programma: la copia "bozza" (la 4000911/1 copiata con il 2o
# giro diviso e Castelrovo spostato, legata), la copia "mandata", la copia "accettata" (accettata dal 2026-11-25) e la copia "da_decidere" (in
# piu' la versione 2 della 4000911/1 letta dopo, dal 2026-11-26; il file Excel k029-schede.xlsx resta per le prove); dal K-030 la copia
# "due_ditta" (due schede della ditta legate alla 4000911/1, la versione 2 e la scelta "vale il committente" solo per una).
if(DEFINED DITTA)
  function(passo_in cartella nome)
    cmake_parse_arguments(A "" "" "RIGHE;ARGOMENTI" ${ARGN})
    set(testo "${PW}\n")
    foreach(r IN LISTS A_RIGHE)
      string(APPEND testo "${r}\n")
    endforeach()
    file(WRITE "${USCITA}/ingresso-${nome}" "${testo}")
    execute_process(COMMAND "${KZERO}" ${A_ARGOMENTI} --utente TITOLARE --password-da-ingresso --scrivi "${cartella}"
                    INPUT_FILE "${USCITA}/ingresso-${nome}" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
    if(NOT r EQUAL 0)
      message(FATAL_ERROR "passo ${nome}: ${r} ${e}")
    endif()
  endfunction()
  file(COPY "${USCITA}/posti/" DESTINATION "${USCITA}/bozza")
  set(P "${USCITA}/bozza")
  set(RIF --riferimento "proposta del 20/11" --data 2026-11-20)
  passo_in("${P}" nuova RIGHE "nome: Pradello, giro diviso" "sposta fermata: F-CASTELROVO prima F-PRADELLO/1" "orario: F-CASTELROVO 07:00"
                    "orario: F-PRADELLO/1 07:08" "aggiungi fermata dopo F-LAGOBELLO: 07:30 / SC-PRIM / scende 10 / km 4,0" "orario: F-MONTEBRINO 07:38"
                    "orario: L-PRIM/2 07:45" "scendono: L-PRIM/2 6" "orario: F-PRADELLO/2 07:52" "orario: L-PRIM/3 08:00"
        ARGOMENTI nuova-scheda-ditta "${P}" --contratto CT-SCU --copia SCH-4000911-1 ${RIF})
  passo_in("${P}" lega ARGOMENTI lega-scheda-ditta "${P}" --scheda SD-000001 --committente SCH-4000911-1 ${RIF})
  file(COPY "${USCITA}/bozza/" DESTINATION "${USCITA}/accettata")
  set(P "${USCITA}/accettata")
  passo_in("${P}" mandata RIGHE "come: mail" "a chi: ufficio trasporti (prova)"
        ARGOMENTI stato-scheda-ditta "${P}" --scheda SD-000001 --stato mandata --riferimento "mail del 21/11" --data 2026-11-21)
  file(COPY "${USCITA}/accettata/" DESTINATION "${USCITA}/mandata")
  passo_in("${P}" accettata RIGHE "come: mail di risposta"
        ARGOMENTI stato-scheda-ditta "${P}" --scheda SD-000001 --stato accettata --dal 2026-11-25 --riferimento "mail del consorzio del 24/11"
                  --data 2026-11-24)
  file(COPY "${USCITA}/accettata/" DESTINATION "${USCITA}/da_decidere")
  file(MAKE_DIRECTORY "${USCITA}/nuove")
  foreach(f schede fermate date)
    file(READ "${S}/${f}.tsv" t)
    if(f STREQUAL "schede")
      string(REGEX REPLACE "(4000911 / 1[^\n]*\t)#35(\t)" "\\1#34\\2" t "${t}")
    elseif(f STREQUAL "fermate")
      string(REPLACE "4000911 / 1\t07:22\tLagobello, Lago\t\t#10" "4000911 / 1\t07:22\tLagobello, Lago\t\t#9" t "${t}")
      string(REPLACE "4000911 / 1\t07:35\tScuola primaria Valfonda\t\t\t#16" "4000911 / 1\t07:35\tScuola primaria Valfonda\t\t\t#15" t "${t}")
    endif()
    file(WRITE "${USCITA}/nuove/${f}.tsv" "${t}")
  endforeach()
  execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k029-schede.xlsx" "Schede=${USCITA}/nuove/schede.tsv" "Fermate=${USCITA}/nuove/fermate.tsv"
                          "Date=${USCITA}/nuove/date.tsv" RESULT_VARIABLE r)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "crea_xlsx k029: ${r}")
  endif()
  execute_process(COMMAND "${KZERO}" leggi-schede "${USCITA}/k029-schede.xlsx" "${USCITA}/da_decidere" --profilo PS-CVA --contratto CT-SCU
                          --data 2026-11-24 --riferimento "schede di dopo" --validita-scheda "4000911/1=2026-11-26" --scrivi "${USCITA}/da_decidere"
                          --utente TITOLARE --password-da-ingresso
                  INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o)
  if(NOT r EQUAL 0 OR NOT o MATCHES "1 versione nuova")
    message(FATAL_ERROR "kzero leggi-schede k029: ${r} ${o}")
  endif()
  # K-030: la copia "due_ditta": una seconda copia della 4000911/1 (SD-000002), legata e accettata dal 2026-11-25 come SD-000001; poi la
  # versione 2 della 4000911/1 letta dopo (dal 2026-11-26) e, solo per SD-000001, la scelta "vale il committente" dal 2026-11-26.
  file(COPY "${USCITA}/accettata/" DESTINATION "${USCITA}/due_ditta")
  set(P "${USCITA}/due_ditta")
  passo_in("${P}" seconda RIGHE "nome: Pradello, seconda proposta"
        ARGOMENTI nuova-scheda-ditta "${P}" --contratto CT-SCU --copia SCH-4000911-1 ${RIF})
  passo_in("${P}" lega-seconda ARGOMENTI lega-scheda-ditta "${P}" --scheda SD-000002 --committente SCH-4000911-1 ${RIF})
  passo_in("${P}" accettata-seconda RIGHE "come: mail di risposta"
        ARGOMENTI stato-scheda-ditta "${P}" --scheda SD-000002 --stato accettata --dal 2026-11-25 --riferimento "mail del consorzio del 24/11"
                  --data 2026-11-24)
  execute_process(COMMAND "${KZERO}" leggi-schede "${USCITA}/k029-schede.xlsx" "${P}" --profilo PS-CVA --contratto CT-SCU --data 2026-11-24
                          --riferimento "schede di dopo" --validita-scheda "4000911/1=2026-11-26" --scrivi "${P}" --utente TITOLARE
                          --password-da-ingresso
                  INPUT_FILE "${USCITA}/pw" RESULT_VARIABLE r OUTPUT_VARIABLE o)
  if(NOT r EQUAL 0 OR NOT o MATCHES "1 versione nuova")
    message(FATAL_ERROR "kzero leggi-schede k030: ${r} ${o}")
  endif()
  passo_in("${P}" vale-committente RIGHE "vale: committente"
        ARGOMENTI quale-vale "${P}" --scheda SD-000001 --committente SCH-4000911-1 --dal 2026-11-26 --riferimento "telefonata del 25/11"
                  --data 2026-11-25)
endif()
