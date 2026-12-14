# K-Zero - prepara le prove sul programma della persona della catena sulla scheda B nei posti e nel confronto (K-042): parte dalla copia
# "base" delle prove della catena (tests/programma/prepara_k038.cmake, gia' preparata nella sua cartella), legge con il programma alcune schede
# di tests/esempi/k042-posti (del committente CVA con il contratto CT-SCU) e scrive con il programma (TITOLARE) le copie su cui lavorano le prove:
# - "supervisore" (il caso del supervisore): le schede B dell'infanzia SCH-4000999-1 (andata: L-TRASB-PONTE 08:25 St. Car. 0 -> L-CENTRO 08:35
#   -> Lagobello, Lago 08:40 St. Car. 3 -> scuola dell'infanzia 08:50) e SCH-4001000-1 (ritorno: la scuola 16:00 -> Lago 16:10 -> L-CENTRO 16:15
#   -> L-TRASB-PONTE 16:30 St. Scar. 0); SP-000010 con la catena A SCH-4000961-1 (al Ponte alle 08:21, St. Scar. 1) -> B SCH-4000999-1,
#   SP-000011 con la catena A SCH-4000967-1 (dal Ponte alle 16:40) <- B SCH-4001000-1;
# - "caso4" (il caso 4 della tabella dell'arbitro): la A SCH-4001003-1 (casa PAP-352 06:30 -> L-TRASB-PONTE 06:41, St. Scar. 2: la persona e
#   un'altra) e la B SCH-4001004-1 (L-TRASB-PONTE 06:45, St. Car. 1 -> L-CENTRO 07:05); SP-000010 con la catena A -> B;
# - "altra_ditta": la A SCH-4001005-1 (casa PAP-352 08:05 -> L-TRASB-PONTE 08:21, St. Scar. 1, intestata alla scuola dell'infanzia: la
#   coincidenza va sulla SCH-4000999-1, che li' scrive 0) e la SCH-4000999-1; SP-000010 consegnata al trasbordo a un'altra ditta (BETA).
# Il caso 2 (la A scrive 1, la B 1) e' gia' la copia "catena" del K-038 (SP-000010 con la B SCH-4000962-1 il lunedi' e il giovedi').
# I file Excel si costruiscono dai testi (nessun .xlsx nel deposito), con le sole righe delle schede di ogni copia. Le prove lavorano sempre
# su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK038=<cartella preparata dal K-038> -DPOSTI=<tests/esempi/k042-posti> -DUSCITA=<cartella>
#            -P prepara_k042.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K038}/base/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-038 (${K038}/base)")
endif()
set(PW "una frase lunga per i posti di prova")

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

# Una copia della base con le sole schede "numeri" (i Nr senza " / 1") lette con il programma.
function(copia cartella atteso)
  file(COPY "${K038}/base/" DESTINATION "${USCITA}/${cartella}")
  foreach(foglio schede fermate)
    file(STRINGS "${POSTI}/${foglio}.tsv" righe)
    list(GET righe 0 testo)
    foreach(riga IN LISTS righe)
      foreach(numero IN LISTS ARGN)
        if(riga MATCHES "^${numero} / ")
          string(APPEND testo "\n${riga}")
        endif()
      endforeach()
    endforeach()
    file(WRITE "${USCITA}/${cartella}-${foglio}.tsv" "${testo}\n")
  endforeach()
  execute_process(COMMAND "${CREA}" --fogli "${USCITA}/${cartella}.xlsx" "Schede=${USCITA}/${cartella}-schede.tsv"
                          "Fermate=${USCITA}/${cartella}-fermate.tsv" "Date=${POSTI}/date.tsv"
                  RESULT_VARIABLE r)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "crea_xlsx ${cartella}: ${r}")
  endif()
  passo(${cartella} "${atteso}" "" leggi-schede "${USCITA}/${cartella}.xlsx" "${USCITA}/${cartella}" --profilo PS-CVA --contratto CT-SCU
        --data 2026-09-10 --riferimento "mail del committente" --validita attivazione)
  file(REMOVE "${USCITA}/${cartella}.xlsx" "${USCITA}/${cartella}-schede.tsv" "${USCITA}/${cartella}-fermate.tsv")
endfunction()

set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)

copia(supervisore "Schede: 2 nuove" 4000999 4001000)
passo(supervisore "Catena: poi la scheda B SCH-4000999-1"
      "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE / scheda b: SCH-4000999-1 / L-TRASB-PONTE -> L-CENTRO"
      lega-persona "${USCITA}/supervisore" --scheda SP-000010 --dal 2026-09-14 ${RIF})
passo(supervisore "Catena: poi la scheda B SCH-4001000-1"
      "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352 / scheda b: SCH-4001000-1 / L-CENTRO -> L-TRASB-PONTE"
      lega-persona "${USCITA}/supervisore" --scheda SP-000011 --dal 2026-09-14 ${RIF})

copia(caso4 "Schede: 2 nuove" 4001003 4001004)
passo(caso4 "Catena: poi la scheda B SCH-4001004-1"
      "regola: SCH-4001003-1 / PAP-352 -> L-TRASB-PONTE / scheda b: SCH-4001004-1 / L-TRASB-PONTE -> L-CENTRO"
      lega-persona "${USCITA}/caso4" --scheda SP-000010 --dal 2026-09-14 ${RIF})

copia(altra_ditta "Schede: 2 nuove" 4000999 4001005)
passo(altra_ditta "Catena: un'altra ditta [(]BETA[)]" "regola: SCH-4001005-1 / PAP-352 -> L-TRASB-PONTE / altra ditta: BETA"
      lega-persona "${USCITA}/altra_ditta" --scheda SP-000010 --dal 2026-09-14 ${RIF})
file(REMOVE "${USCITA}/ingresso")
