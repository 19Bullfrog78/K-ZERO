# K-Zero - prepara le prove sul programma del numero dei disabili della scheda servizio contro le schede utente legate (K-043, K-CTR-249):
# legge con il programma alcune schede di tests/esempi/k043-disabili (del committente CVA con il contratto CT-SCU, la voce "Disabili:" scritta o
# no) e scrive con il programma (TITOLARE) le copie su cui lavorano le prove:
# - "casi", sulla base del K-034 (le nove schede persona, nessun legame): SCH-4001101-1 "Disabili: 1" con SP-000001 legata (nessun avviso),
#   SCH-4001102-1 "Disabili: 1" senza legami (variante 0; SP-000003 senza legame: K-CTR-240), SCH-4001103-1 "Disabili: 0" con SP-000005 legata
#   (variante 1), SCH-4001104-1 senza la voce con SP-000007 legata (nessun avviso); con l'utente PERSONALI (solo i dati personali);
# - "mista": SCH-4001109-1 "Disabili: 1", una scheda dell'infanzia (MATERNA) che porta anche una persona al centro, con SP-000009 legata da
#   Castelrovo, Alto al centro (nessun avviso K-CTR-249);
# - "giorni": SCH-4001105-1 "Disabili: 2" con SP-000001 il lunedi' e SP-000003 il giovedi' (nessun avviso);
# - "settimana": SCH-4001106-1 "Disabili: 1" con SP-000001 fino a mercoledi' 16/09 e SP-000003 da giovedi' 17/09 (nessun avviso);
# - "catena", sulla base del K-038: la B SCH-4001107-1 "Disabili: 1" (dal Ponte alle 08:30 al centro), con SP-000010 nella catena dalla A
#   SCH-4000961-1 (nessun avviso);
# - "altra_ditta", sulla base del K-038: la A SCH-4001108-1 "Disabili: 1" (da casa PAP-352 al Ponte, 08:05-08:21), con SP-000010 consegnata al
#   trasbordo a un'altra ditta (BETA): la persona conta sulla A (nessun avviso);
# - "ditta", su "casi": la copia della ditta SD-000001 della SCH-4001102-1 (il numero copiato), legata alla scheda del committente e accettata
#   dal 14/09, senza legami di persone: la variante 0 sulla copia, nessun conto e nessun avviso sulla SCH-4001102-1 (prima del 14/09 nessuna
#   scheda utente e' in vigore); "ditta_mandata" e' la stessa copia prima dell'accettazione (per la prova di una scrittura della ditta);
# - "senza", sulla base del K-029 (nessuna scheda persona): SCH-4001101-1 "Disabili: 1" (nessun confronto, nessun avviso).
# I file Excel si costruiscono dai testi (nessun .xlsx nel deposito), con le sole righe delle schede di ogni copia. Le prove lavorano sempre
# su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK029=<cartella del K-029> -DK034=<cartella del K-034> -DK038=<cartella del K-038>
#            -DDISABILI=<tests/esempi/k043-disabili> -DUSCITA=<cartella> -P prepara_k043.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
foreach(x "${K029}/posti/schede_servizi.json" "${K034}/base/schede_persona.json" "${K038}/base/schede_persona.json")
  if(NOT EXISTS "${x}")
    message(FATAL_ERROR "manca ${x}")
  endif()
endforeach()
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

# Una copia della base "da" con le sole schede "numeri" (i Nr senza " / 1") lette con il programma.
function(copia cartella da atteso)
  file(COPY "${da}/" DESTINATION "${USCITA}/${cartella}")
  foreach(foglio schede fermate)
    file(STRINGS "${DISABILI}/${foglio}.tsv" righe)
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
                          "Fermate=${USCITA}/${cartella}-fermate.tsv" "Date=${DISABILI}/date.tsv"
                  RESULT_VARIABLE r)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "crea_xlsx ${cartella}: ${r}")
  endif()
  passo(${cartella} "${atteso}" "" leggi-schede "${USCITA}/${cartella}.xlsx" "${USCITA}/${cartella}" --profilo PS-CVA --contratto CT-SCU
        --data 2026-09-10 --riferimento "mail del committente" --validita attivazione)
  file(REMOVE "${USCITA}/${cartella}.xlsx" "${USCITA}/${cartella}-schede.tsv" "${USCITA}/${cartella}-fermate.tsv")
endfunction()

set(RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
function(lega cartella scheda dal regola)
  passo(${cartella} "." "${regola}" lega-persona "${USCITA}/${cartella}" --scheda ${scheda} --dal ${dal} ${RIF})
endfunction()

copia(casi "${K034}/base" "Schede: 4 nuove" 4001101 4001102 4001103 4001104)
lega(casi SP-000001 2026-09-14 "regola: SCH-4001101-1 / PAP-341 -> L-CENTRO")
lega(casi SP-000005 2026-09-14 "regola: SCH-4001103-1 / PAP-346 -> L-CENTRO")
lega(casi SP-000007 2026-09-14 "regola: SCH-4001104-1 / PAP-349 -> L-CENTRO")
# L'utente PERSONALI (solo i dati personali), per il controllo che non si puo' fare senza i dati particolari ("non verificato").
file(WRITE "${USCITA}/ingresso" "${PW}\nun'altra frase lunga per chi vede solo i dati personali\n")
execute_process(COMMAND "${KZERO}" aggiungi-utente --scrivi "${USCITA}/casi" --utente TITOLARE --nuovo-utente PERSONALI --permessi personali
                        --password-da-ingresso
                INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_QUIET)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "kzero aggiungi-utente: ${r}")
endif()

copia(mista "${K034}/base" "Schede: 1 nuova" 4001109)
lega(mista SP-000009 2026-09-14 "regola: SCH-4001109-1 / F-CASTELROVO-ALTO -> L-CENTRO")

copia(giorni "${K034}/base" "Schede: 1 nuova" 4001105)
lega(giorni SP-000001 2026-09-14 "regola: SCH-4001105-1 / PAP-341 -> L-CENTRO / lunedi")
lega(giorni SP-000003 2026-09-14 "regola: SCH-4001105-1 / PAP-342 -> L-CENTRO / giovedi")

copia(settimana "${K034}/base" "Schede: 1 nuova" 4001106)
lega(settimana SP-000001 2026-09-14 "regola: SCH-4001106-1 / PAP-341 -> L-CENTRO")
lega(settimana SP-000001 2026-09-17 "nessuno")
lega(settimana SP-000003 2026-09-17 "regola: SCH-4001106-1 / PAP-342 -> L-CENTRO")

copia(catena "${K038}/base" "Schede: 1 nuova" 4001107)
lega(catena SP-000010 2026-09-14
     "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE / scheda b: SCH-4001107-1 / L-TRASB-PONTE -> L-CENTRO")

copia(altra_ditta "${K038}/base" "Schede: 1 nuova" 4001108)
passo(altra_ditta "Catena: un'altra ditta [(]BETA[)]" "regola: SCH-4001108-1 / PAP-352 -> L-TRASB-PONTE / altra ditta: BETA"
      lega-persona "${USCITA}/altra_ditta" --scheda SP-000010 --dal 2026-09-14 ${RIF})

file(COPY "${USCITA}/casi/" DESTINATION "${USCITA}/ditta")
passo(ditta "SD-000001" "" nuova-scheda-ditta "${USCITA}/ditta" --contratto CT-SCU --copia SCH-4001102-1 ${RIF})
passo(ditta "." "" lega-scheda-ditta "${USCITA}/ditta" --scheda SD-000001 --committente SCH-4001102-1 ${RIF})
passo(ditta "mandata" "" stato-scheda-ditta "${USCITA}/ditta" --scheda SD-000001 --stato mandata --riferimento "mail del 12/9"
      --data 2026-09-12)
file(COPY "${USCITA}/ditta/" DESTINATION "${USCITA}/ditta_mandata")
passo(ditta "accettata" "" stato-scheda-ditta "${USCITA}/ditta" --scheda SD-000001 --stato accettata --dal 2026-09-14
      --riferimento "mail del consorzio del 12/9" --data 2026-09-12)

copia(senza "${K029}/posti" "Schede: 1 nuova" 4001101)
file(REMOVE "${USCITA}/ingresso")
