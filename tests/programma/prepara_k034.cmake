# K-Zero - prepara le prove sul programma del legame persona -> scheda servizio (K-034): parte dalla copia "posti" del pacchetto di prova del
# K-029 (tests/programma/prepara_k028.cmake con -DDITTA, gia' preparata nella sua cartella), legge con il programma le schede di
# tests/esempi/k034-legami (sette schede del committente CVA con il contratto CT-SCU, la 4000935 con il contratto CT-ASILO) e scrive con il
# programma (TITOLARE) le copie su cui lavorano le prove, uguali al pacchetto in memoria di tests/legami_prove.hpp:
# - "base": le nove schede persona (SP-000001 ... SP-000009 di PT-000001 ... PT-000006), le case PAP-341, PAP-342, PAP-345, PAP-346, PAP-349
#   e PAP-350 (con l'indirizzo) e il punto dell'andata di PT-000006 alla fermata F-CASTELROVO-ALTO; nessun legame;
# - "legato": su "base" i legami di SP-000001 (SCH-4000931-1, da casa al centro), SP-000002 (SCH-4000932-1, dal centro a casa), SP-000005
#   (SCH-4000934-1, fino al trasbordo L-TRASB-CROCE, autorizzato a voce: K-CTR-241 variante 2) e SP-000009 (SCH-4000914-1, la scheda
#   dell'infanzia: ferma a Natale e fino al 20/09 con il centro aperto, K-CTR-238; senza accompagnatore, K-CTR-242).
# I file Excel k034-schede.xlsx e k034-altra-ditta.xlsx si costruiscono dai testi (nessun .xlsx nel deposito). Le prove lavorano sempre su
# una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK029=<cartella preparata dal K-029> -DLEGAMI=<tests/esempi/k034-legami> -DUSCITA=<cartella>
#            -P prepara_k034.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K029}/posti/schede_servizi.json")
  message(FATAL_ERROR "manca il pacchetto del K-029 (${K029}/posti)")
endif()
file(COPY "${K029}/posti/" DESTINATION "${USCITA}/base")
set(PW "una frase lunga per i posti di prova")

# I file Excel dai testi.
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k034-schede.xlsx" "Schede=${LEGAMI}/schede.tsv" "Fermate=${LEGAMI}/fermate.tsv"
                        "Date=${LEGAMI}/date.tsv"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx schede: ${r}")
endif()
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k034-altra-ditta.xlsx" "Schede=${LEGAMI}/altra-ditta-schede.tsv"
                        "Fermate=${LEGAMI}/altra-ditta-fermate.tsv" "Date=${LEGAMI}/date.tsv"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx altra ditta: ${r}")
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

set(B "${USCITA}/base")
passo(base "Schede: 7 nuove" ""
      leggi-schede "${USCITA}/k034-schede.xlsx" "${B}" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10 --riferimento "mail del committente"
      --validita attivazione)
passo(base "Schede: 1 nuova" ""
      leggi-schede "${USCITA}/k034-altra-ditta.xlsx" "${B}" --profilo PS-CVA --contratto CT-ASILO --data 2026-09-10
      --riferimento "mail del committente" --validita attivazione)

# Le schede persona (CT-SCU, "fa: nostra", il lunedi', il mercoledi' e il giovedi'), come scheda_nuova di tests/legami_prove.hpp.
set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
function(scheda codice persona nome verso partenza arrivo ora)
  set(righe "dal: 2026-09-14;al: 2027-06-12;verso: ${verso};partenza: ${partenza};arrivo: ${arrivo};fa: nostra;lunedi: ${ora};mercoledi: ${ora}")
  string(APPEND righe ";giovedi: ${ora}")
  foreach(x IN LISTS ARGN)
    string(APPEND righe ";${x}")
  endforeach()
  if(persona STREQUAL "")
    passo(base "${codice}" "nome: ${nome};${righe}" nuova-scheda-persona "${B}" --contratto CT-SCU ${RIF})
  else()
    passo(base "${codice}" "${righe}" nuova-scheda-persona "${B}" --contratto CT-SCU --persona ${persona} ${RIF})
  endif()
endfunction()
scheda(SP-000001 "" "Bruno, Ada (inventato)" andata casa L-CENTRO 08:00)
scheda(SP-000002 PT-000001 "" ritorno L-CENTRO casa 16:00)
scheda(SP-000003 "" "Conti, Elio (inventato)" andata casa L-CENTRO 08:05)
scheda(SP-000004 "" "Dalla, Ivo (inventato)" andata casa L-CENTRO 08:05)
scheda(SP-000005 "" "Ferri, Olga (inventato)" andata casa L-CENTRO 08:20)
scheda(SP-000006 PT-000004 "" ritorno L-CENTRO casa 16:00)
scheda(SP-000007 "" "Galli, Ugo (inventato)" andata casa L-CENTRO 08:20)
scheda(SP-000008 PT-000005 "" ritorno L-CENTRO casa 16:00)
scheda(SP-000009 "" "Lenti, Rea (inventato)" andata casa L-CENTRO 08:00 "accompagnatore: si")
foreach(coppia "PT-000001=PAP-341" "PT-000002=PAP-342" "PT-000003=PAP-345" "PT-000004=PAP-346" "PT-000005=PAP-349")
  string(REPLACE "=" ";" c "${coppia}")
  list(GET c 0 persona)
  list(GET c 1 casa)
  passo(base "${casa}" "casa: ${casa}" casa-persona "${B}" --persona ${persona} --dal 2026-09-14 ${RIF})
endforeach()
passo(base "PAP-350" "casa: PAP-350;via: Via dei Pini;civico: 2;comune: Castelrovo"
      casa-persona "${B}" --persona PT-000006 --dal 2026-09-14 ${RIF})
passo(base "PU-000001" "verso: andata;luogo: F-CASTELROVO-ALTO"
      punto-persona "${B}" --persona PT-000006 --dal 2026-09-14 --al 2027-06-12 ${RIF})

# La copia "legato": i quattro legami.
file(COPY "${USCITA}/base/" DESTINATION "${USCITA}/legato")
set(L "${USCITA}/legato")
passo(legato "Legame della scheda persona SP-000001" "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO"
      lega-persona "${L}" --scheda SP-000001 --dal 2026-09-14 ${RIF})
passo(legato "Legame della scheda persona SP-000002" "regola: SCH-4000932-1 / L-CENTRO -> PAP-341"
      lega-persona "${L}" --scheda SP-000002 --dal 2026-09-14 ${RIF})
passo(legato "Legame della scheda persona SP-000005" "regola: SCH-4000934-1 / PAP-346 -> L-TRASB-CROCE"
      lega-persona "${L}" --scheda SP-000005 --dal 2026-09-14 ${RIF})
passo(legato "Legame della scheda persona SP-000009" "regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-CENTRO"
      lega-persona "${L}" --scheda SP-000009 --dal 2026-09-14 ${RIF})
file(REMOVE "${USCITA}/ingresso")
