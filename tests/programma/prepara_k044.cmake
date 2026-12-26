# K-Zero - prepara le prove sul programma dell'accesso ai luoghi (K-044, K-CTR-250): dalla base del K-034 (le schede del K-028 e del K-034, le
# schede utente con le case) legge la scheda di tests/esempi/k044-accesso, scrive i limiti di limiti.json come li scrive una persona (kzero
# esporta, la modifica di luoghi.json, kzero richiudi, con TITOLARE) e due scelte sui giri, e aggiunge gli utenti PERSONALI (solo i dati
# personali) e SALUTE (solo i particolari). La copia "casi":
# - SCH-4001201-1 (minibus ALFA-01, M2) passa da PAP-341 (la casa di una persona delle schede utente) e da PAP-343 (di nessuno): divieto M2,
#   "niente spazio per girarsi" (variante 1 su tutte e due); SCH-4000931-1 passa da PAP-341 con l'auto ALFA-04 (M1): nessun avviso;
# - F-CASTELROVO, altezza 2,5: SCH-4000912-1 con ALFA-01 (2,7 m) non passa, SCH-4000911-1 con ALFA-17 (senza misure) non verificabile;
# - F-LAGOBELLO, altezza 2,6 sempre e il divieto M2 dal 15/11 al 15/04: due gruppi di giorni;
# - F-CASTELROVO-ALTO, divieto M2 dal 3 al 14 maggio 2027: SCH-4000913-1 con ALFA-01;
# - F-VALFONDA-PIAZZA, altezza 3,1 sempre e 3,0 d'inverno: SCH-4000917-1 con ALFA-05 (3,2 m), due avvisi;
# - F-PRADELLO, divieto M3: la scelta "mezzo piu' grande" con ALFA-05 (M3) sul 3o giro di SCH-4000911-1 non passa; la scelta senza mezzo sul 2o
#   giro di SCH-4000915-1 (F-PRADELLO e F-MONTEBRINO): nessun avviso su quel giro.
# La copia "categorie", sulla base del K-034, con i limiti di limiti-categorie.json (solo divieti per categoria; un divieto M2 vale anche per M3):
# - F-VALFONDA-PIAZZA, solo il divieto M2: SCH-4000917-1 con ALFA-05 (M3) non passa;
# - F-LAGOBELLO, i divieti M2 e M3 insieme: SCH-4000918-1 con ALFA-05 una riga sola, SCH-4000912-1 con ALFA-01 (M2) solo la sua;
# - F-PRADELLO, il divieto M3, e F-CASTELROVO, il divieto M1: le schede ci passano solo con mezzi M2, nessun avviso.
# La copia "ditta_mandata", su "casi": SD-000001, copia di SCH-4001201-1, legata e mandata (per la prova di una scrittura della ditta).
# Le prove lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK034=<cartella del K-034> -DACCESSO=<tests/esempi/k044-accesso> -DUSCITA=<cartella>
#            -P prepara_k044.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K034}/base/schede_persona.json")
  message(FATAL_ERROR "manca ${K034}/base/schede_persona.json")
endif()
set(PW "una frase lunga per i posti di prova")
set(PW_PERSONALI "un'altra frase lunga per chi vede solo i dati personali")
set(PW_SALUTE "una terza frase lunga per chi vede solo i dati particolari")

# Un comando del programma con TITOLARE, la password e le righe sull'ingresso standard; "atteso" nell'uscita.
function(passo atteso righe)
  string(REPLACE ";" "\n" testo "${righe}")
  file(WRITE "${USCITA}/ingresso" "${PW}\n${testo}\n")
  execute_process(COMMAND "${KZERO}" ${ARGN} --utente TITOLARE --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
  file(REMOVE "${USCITA}/ingresso")
  if(NOT r EQUAL 0 OR NOT o MATCHES "${atteso}")
    message(FATAL_ERROR "kzero ${ARGN}: ${r} ${o} ${e}")
  endif()
endfunction()

set(CASI "${USCITA}/casi")
file(COPY "${K034}/base/" DESTINATION "${CASI}")
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k044.xlsx" "Schede=${ACCESSO}/schede.tsv" "Fermate=${ACCESSO}/fermate.tsv"
                        "Date=${ACCESSO}/date.tsv" RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx: ${r}")
endif()
passo("Schede: 1 nuova" "" leggi-schede "${USCITA}/k044.xlsx" "${CASI}" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10
      --riferimento "mail del committente" --validita attivazione --scrivi "${CASI}")
file(REMOVE "${USCITA}/k044.xlsx")

# I limiti a mano, come li scrive una persona: esporta, la modifica di luoghi.json con i campi di un file di ACCESSO, richiudi.
function(scrivi_limiti cartella file)
  passo("Uscita in chiaro" "" esporta "${cartella}" --scrivi "${USCITA}/chiaro")
  file(READ "${ACCESSO}/${file}" limiti)
  file(READ "${USCITA}/chiaro/luoghi.json" luoghi)
  string(JSON luoghi SET "${luoghi}" schema_versione 4)
  foreach(elenco luoghi luoghi_privati)
    string(JSON quanti LENGTH "${limiti}" ${elenco})
    if(quanti EQUAL 0)
      continue()
    endif()
    math(EXPR ultimo "${quanti} - 1")
    string(JSON n LENGTH "${luoghi}" ${elenco})
    math(EXPR fine "${n} - 1")
    foreach(k RANGE ${ultimo})
      string(JSON codice MEMBER "${limiti}" ${elenco} ${k})
      set(trovato FALSE)
      foreach(i RANGE ${fine})
        string(JSON c GET "${luoghi}" ${elenco} ${i} codice)
        if(NOT c STREQUAL codice)
          continue()
        endif()
        set(trovato TRUE)
        string(JSON campi LENGTH "${limiti}" ${elenco} ${codice})
        math(EXPR ultimo_campo "${campi} - 1")
        foreach(q RANGE ${ultimo_campo})
          string(JSON campo MEMBER "${limiti}" ${elenco} ${codice} ${q})
          string(JSON tipo TYPE "${limiti}" ${elenco} ${codice} ${campo})
          string(JSON valore GET "${limiti}" ${elenco} ${codice} ${campo})
          if(tipo STREQUAL "STRING")
            set(valore "\"${valore}\"")
          endif()
          string(JSON luoghi SET "${luoghi}" ${elenco} ${i} ${campo} "${valore}")
        endforeach()
      endforeach()
      if(NOT trovato)
        message(FATAL_ERROR "manca il luogo ${codice}")
      endif()
    endforeach()
  endforeach()
  file(WRITE "${USCITA}/chiaro/luoghi.json" "${luoghi}")
  passo("richiuso" "" richiudi "${USCITA}/chiaro" --scrivi "${cartella}")
  file(REMOVE_RECURSE "${USCITA}/chiaro")
endfunction()
scrivi_limiti("${CASI}" limiti.json)

# I divieti per categoria.
file(COPY "${K034}/base/" DESTINATION "${USCITA}/categorie")
scrivi_limiti("${USCITA}/categorie" limiti-categorie.json)

# Le due scelte sui giri.
set(RIF --riferimento "riunione del 2/10" --data 2026-10-02)
passo("ALFA-05" "strada: mezzo_piu_grande;mezzo: ALFA-05" scelta-giro "${CASI}" --scheda SCH-4000911-1 --giro 3 --dal 2026-10-05 ${RIF}
      --scrivi "${CASI}")
passo("000000000915" "strada: mezzo_piu_grande" scelta-giro "${CASI}" --scheda SCH-4000915-1 --giro 2 --dal 2026-09-14 ${RIF}
      --scrivi "${CASI}")

# Gli utenti con un permesso solo.
passo("." "${PW_PERSONALI}" aggiungi-utente --scrivi "${CASI}" --nuovo-utente PERSONALI --permessi personali)
passo("." "${PW_SALUTE}" aggiungi-utente --scrivi "${CASI}" --nuovo-utente SALUTE --permessi particolari)

# La scheda della ditta mandata.
set(RIF_DITTA --riferimento "decisione del 10/9" --data 2026-09-10)
file(COPY "${CASI}/" DESTINATION "${USCITA}/ditta_mandata")
passo("SD-000001" "" nuova-scheda-ditta "${USCITA}/ditta_mandata" --contratto CT-SCU --copia SCH-4001201-1 ${RIF_DITTA} --scrivi "${USCITA}/ditta_mandata")
passo("." "" lega-scheda-ditta "${USCITA}/ditta_mandata" --scheda SD-000001 --committente SCH-4001201-1 ${RIF_DITTA} --scrivi "${USCITA}/ditta_mandata")
passo("mandata" "" stato-scheda-ditta "${USCITA}/ditta_mandata" --scheda SD-000001 --stato mandata --riferimento "mail del 12/9" --data 2026-09-12
      --scrivi "${USCITA}/ditta_mandata")
