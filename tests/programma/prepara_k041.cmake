# K-Zero - prepara le prove sul programma dell'attesa massima al trasbordo (K-041): parte dalla copia "base" delle prove della catena
# (tests/programma/prepara_k038.cmake, gia' preparata nella sua cartella), legge con il programma le schede B di tests/esempi/k041-attesa
# (sette schede del committente CVA con il contratto CT-SCU) e scrive con il programma (TITOLARE) le copie su cui lavorano le prove:
# - "ditta": aziende.json alla versione 6 con l'attesa massima di ALFA, 10 minuti (a mano: un dato comune, in chiaro); il regolamento del
#   contratto CT-SCU (R-TN) senza massimo. La scheda A al Ponte alle 08:21; all'andata SP-000010 il lunedi' con la B delle 08:25 (attesa 4),
#   il mercoledi' con quella delle 08:31 (10, uguale al massimo) e il giovedi' con quella delle 08:35 (14: K-CTR-248 variante 2); al ritorno
#   (la A riparte alle 16:40) SP-000011 il lunedi' con la B al Ponte alle 16:36 (4), il mercoledi' alle 16:30 (10), il giovedi' alle 16:26 (14:
#   variante 3); SP-000012 consegnata a un'altra ditta (BETA) al trasbordo di Croce (nessuna attesa, nessun avviso);
# - "regolamento": "ditta" con regolamenti.json alla versione 7 e il regolamento inventato R-ATT (una copia di R-TN con l'attesa massima di 12
#   minuti, art. 7, comma 2) nel contratto CT-SCU; SP-000010 il lunedi' con la B delle 08:32 (11: oltre la sola ditta, variante 2) e il
#   mercoledi' e il giovedi' con quella delle 08:35 (14: oltre tutti e due, solo la variante 0 del committente).
# I file Excel si costruiscono dai testi (nessun .xlsx nel deposito). Le prove lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK038=<cartella preparata dal K-038> -DATTESA=<tests/esempi/k041-attesa> -DUSCITA=<cartella>
#            -P prepara_k041.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K038}/base/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-038 (${K038}/base)")
endif()
file(COPY "${K038}/base/" DESTINATION "${USCITA}/ditta")
set(PW "una frase lunga per i posti di prova")

execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k041-schede.xlsx" "Schede=${ATTESA}/schede.tsv" "Fermate=${ATTESA}/fermate.tsv"
                        "Date=${ATTESA}/date.tsv"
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

# Un elemento di un elenco JSON per il suo codice: l'indice in "indice".
function(indice_di j elenco campo codice)
  string(JSON n LENGTH "${j}" ${elenco})
  math(EXPR ultimo "${n} - 1")
  foreach(i RANGE ${ultimo})
    string(JSON c GET "${j}" ${elenco} ${i} ${campo})
    if(c STREQUAL "${codice}")
      set(indice ${i} PARENT_SCOPE)
      return()
    endif()
  endforeach()
  message(FATAL_ERROR "manca ${codice} in ${elenco}")
endfunction()

set(D "${USCITA}/ditta")
set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
passo(ditta "Schede: 7 nuove" ""
      leggi-schede "${USCITA}/k041-schede.xlsx" "${D}" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10 --riferimento "mail del committente"
      --validita attivazione)

# aziende.json alla versione 6 con l'attesa massima di ALFA.
file(READ "${D}/aziende.json" j)
string(JSON j SET "${j}" schema_versione 6)
indice_di("${j}" aziende azienda ALFA)
string(JSON j SET "${j}" aziende ${indice} attesa_massima_trasbordo_minuti 10)
file(WRITE "${D}/aziende.json" "${j}")

set(A "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE")
set(AR "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352")
passo(ditta "Catena: poi la scheda B SCH-4000980-1"
      "${A} / lunedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE -> L-CENTRO;${A} / mercoledi / scheda b: SCH-4000978-1 / L-TRASB-PONTE -> L-CENTRO;${A} / giovedi / scheda b: SCH-4000980-1 / L-TRASB-PONTE -> L-CENTRO"
      lega-persona "${D}" --scheda SP-000010 --dal 2026-09-14 ${RIF})
passo(ditta "Catena: poi la scheda B SCH-4000983-1"
      "${AR} / lunedi / scheda b: SCH-4000984-1 / L-CENTRO -> L-TRASB-PONTE;${AR} / mercoledi / scheda b: SCH-4000968-1 / L-CENTRO -> L-TRASB-PONTE;${AR} / giovedi / scheda b: SCH-4000983-1 / L-CENTRO -> L-TRASB-PONTE"
      lega-persona "${D}" --scheda SP-000011 --dal 2026-09-14 ${RIF})
passo(ditta "Catena: un'altra ditta [(]BETA[)]" "regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / altra ditta: BETA"
      lega-persona "${D}" --scheda SP-000012 --dal 2026-09-14 ${RIF})

# La copia "regolamento": R-ATT (12 minuti) nel contratto CT-SCU.
file(COPY "${D}/" DESTINATION "${USCITA}/regolamento")
set(R "${USCITA}/regolamento")
file(READ "${R}/regolamenti.json" j)
string(JSON j SET "${j}" schema_versione 7)
indice_di("${j}" regolamenti codice R-TN)
string(JSON nuovo GET "${j}" regolamenti ${indice})
string(JSON nuovo SET "${nuovo}" codice "\"R-ATT\"")
string(JSON nuovo SET "${nuovo}" ente "\"Consorzio di prova (inventato)\"")
string(JSON nuovo SET "${nuovo}" titolo "\"Regolamento di prova con l'attesa al trasbordo (inventato)\"")
string(JSON nuovo SET "${nuovo}" documento "\"Regolamento di prova n. 41/2026 (inventato)\"")
string(JSON nuovo SET "${nuovo}" parametri attesa_massima_trasbordo_minuti "{\"valore\": 12, \"fonte\": {\"punto\": \"art. 7, comma 2\"}}")
string(JSON n LENGTH "${j}" regolamenti)
string(JSON j SET "${j}" regolamenti ${n} "${nuovo}")
file(WRITE "${R}/regolamenti.json" "${j}")
file(READ "${R}/contratti.json" j)
indice_di("${j}" contratti codice CT-SCU)
string(JSON j SET "${j}" contratti ${indice} regolamento "\"R-ATT\"")
file(WRITE "${R}/contratti.json" "${j}")
passo(regolamento "Catena: poi la scheda B SCH-4000979-1"
      "${A} / lunedi / scheda b: SCH-4000979-1 / L-TRASB-PONTE -> L-CENTRO;${A} / mercoledi, giovedi / scheda b: SCH-4000980-1 / L-TRASB-PONTE -> L-CENTRO"
      lega-persona "${R}" --scheda SP-000010 --dal 2026-09-14 ${RIF})
file(REMOVE "${USCITA}/ingresso" "${USCITA}/k041-schede.xlsx")
