# K-Zero - prepara le prove sul programma della catena A -> B dei legami (K-038): parte dalla copia "base" delle prove del legame
# (tests/programma/prepara_k034.cmake, gia' preparata nella sua cartella), legge con il programma le schede di tests/esempi/k038-catena (dieci
# schede del committente CVA con il contratto CT-SCU, la 4000966 con il contratto CT-ASILO) e scrive con il programma (TITOLARE) le copie su cui
# lavorano le prove, uguali al pacchetto in memoria di tests/catena_prove.hpp:
# - "base": le schede persona SP-000010 (andata) e SP-000011 (ritorno) di PT-000007 (casa PAP-352) e SP-000012 (andata al luogo privato PAP-354)
#   di PT-000008 (casa PAP-353); nessun legame nuovo;
# - "da_completare": su "base" i legami fino al trasbordo (da completare) di SP-000010 (SCH-4000961-1 fino al Ponte), SP-000011 (SCH-4000967-1
#   dal Ponte) e SP-000012 (SCH-4000970-1 fino a Croce, autorizzato a voce);
# - "catena": su "da_completare" le catene: SP-000010 con la B SCH-4000962-1 il lunedi' e il giovedi' e la SCH-4000964-1 il mercoledi' (prima
#   della A: K-CTR-246), SP-000011 con un'altra ditta (BETA), SP-000012 con la B SCH-4000971-1 fino al luogo privato PAP-354.
# I file Excel si costruiscono dai testi (nessun .xlsx nel deposito). Le prove lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK034=<cartella preparata dal K-034> -DCATENA=<tests/esempi/k038-catena> -DUSCITA=<cartella>
#            -P prepara_k038.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K034}/base/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-034 (${K034}/base)")
endif()
file(COPY "${K034}/base/" DESTINATION "${USCITA}/base")
set(PW "una frase lunga per i posti di prova")

# I file Excel dai testi.
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k038-schede.xlsx" "Schede=${CATENA}/schede.tsv" "Fermate=${CATENA}/fermate.tsv"
                        "Date=${CATENA}/date.tsv"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx schede: ${r}")
endif()
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k038-altra-ditta.xlsx" "Schede=${CATENA}/altra-ditta-schede.tsv"
                        "Fermate=${CATENA}/altra-ditta-fermate.tsv" "Date=${CATENA}/date.tsv"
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
passo(base "Schede: 10 nuove" ""
      leggi-schede "${USCITA}/k038-schede.xlsx" "${B}" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10 --riferimento "mail del committente"
      --validita attivazione)
passo(base "Schede: 1 nuova" ""
      leggi-schede "${USCITA}/k038-altra-ditta.xlsx" "${B}" --profilo PS-CVA --contratto CT-ASILO --data 2026-09-10
      --riferimento "mail del committente" --validita attivazione)

# Le schede persona (CT-SCU, "fa: nostra", il lunedi', il mercoledi' e il giovedi'), come scheda_nuova di tests/legami_prove.hpp.
set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
function(scheda codice persona nome verso partenza arrivo ora)
  set(righe "dal: 2026-09-14;al: 2027-06-12;verso: ${verso};partenza: ${partenza};arrivo: ${arrivo};fa: nostra;lunedi: ${ora};mercoledi: ${ora}")
  string(APPEND righe ";giovedi: ${ora}")
  if(persona STREQUAL "")
    passo(base "${codice}" "nome: ${nome};${righe}" nuova-scheda-persona "${B}" --contratto CT-SCU ${RIF})
  else()
    passo(base "${codice}" "${righe}" nuova-scheda-persona "${B}" --contratto CT-SCU --persona ${persona} ${RIF})
  endif()
endfunction()
scheda(SP-000010 "" "Moro, Lia (inventato)" andata casa L-CENTRO 08:45)
scheda(SP-000011 PT-000007 "" ritorno L-CENTRO casa 16:00)
scheda(SP-000012 "" "Neri, Teo (inventato)" andata casa PAP-354 08:00)
passo(base "PAP-352" "casa: PAP-352" casa-persona "${B}" --persona PT-000007 --dal 2026-09-14 ${RIF})
passo(base "PAP-353" "casa: PAP-353" casa-persona "${B}" --persona PT-000008 --dal 2026-09-14 ${RIF})

# La copia "da_completare": i legami fino al trasbordo.
file(COPY "${USCITA}/base/" DESTINATION "${USCITA}/da_completare")
set(L "${USCITA}/da_completare")
passo(da_completare "Legame della scheda persona SP-000010" "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE"
      lega-persona "${L}" --scheda SP-000010 --dal 2026-09-14 ${RIF})
passo(da_completare "Legame della scheda persona SP-000011" "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352"
      lega-persona "${L}" --scheda SP-000011 --dal 2026-09-14 ${RIF})
passo(da_completare "Legame della scheda persona SP-000012" "regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"
      lega-persona "${L}" --scheda SP-000012 --dal 2026-09-14 ${RIF})

# La copia "catena": le catene.
file(COPY "${USCITA}/da_completare/" DESTINATION "${USCITA}/catena")
set(C "${USCITA}/catena")
set(A10 "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE")
passo(catena "Catena: poi la scheda B SCH-4000962-1"
      "${A10} / lunedi, giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE -> L-CENTRO;${A10} / mercoledi / scheda b: SCH-4000964-1 / L-TRASB-PONTE -> L-CENTRO"
      lega-persona "${C}" --scheda SP-000010 --dal 2026-09-14 ${RIF})
passo(catena "Catena: un'altra ditta [(]BETA[)]" "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352 / altra ditta: BETA"
      lega-persona "${C}" --scheda SP-000011 --dal 2026-09-14 ${RIF})
passo(catena "Catena: poi la scheda B SCH-4000971-1"
      "regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / scheda b: SCH-4000971-1 / L-TRASB-CROCE -> PAP-354"
      lega-persona "${C}" --scheda SP-000012 --dal 2026-09-14 ${RIF})
file(REMOVE "${USCITA}/ingresso")
