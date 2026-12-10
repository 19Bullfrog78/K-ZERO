# K-Zero - prepara le prove sul programma delle finestre dei centri sull'ora della scheda legata (K-035): parte dalla copia "base" del
# pacchetto di prova del K-034 (tests/programma/prepara_k034.cmake, gia' preparata nella sua cartella), aggiunge i luoghi e le scuole di
# tests/esempi/k035-finestre/aggiunte.json (il centro diurno SC-QUERCIA 09:00-16:30 senza "arrivo entro", il centro di terapie SC-TERAPIE),
# legge con il programma le schede servizio di tests/esempi/k035-finestre (contratto CT-SCU) e scrive con il programma (TITOLARE) le schede
# persona, le case, l'orario della ditta e tre utenti in piu' (PERSONALI: solo i dati personali; PARTICOLARI: solo i dati particolari;
# ENTRAMBI: tutti e due), uguali al pacchetto in memoria di tests/finestre_scheda_prove.hpp. Le copie:
# - "base": nessun legame;
# - "legato": gli otto legami (SP-000010 ... SP-000017);
# - "derogato": "legato" con la deroga di SP-000014 (lunedi', mercoledi' e giovedi', dal 2026-10-05 al 2026-11-30, 09:30-09:45), l'unica
#   differenza (la prova per differenza, tests/programma/differenza_k035.cmake).
# Il file Excel k035-schede.xlsx si costruisce dai testi (nessun .xlsx nel deposito). Le prove lavorano sempre su una copia. Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK034=<cartella preparata dal K-034> -DLEGAMI=<tests/esempi/k034-legami>
#            -DFINESTRE=<tests/esempi/k035-finestre> -DUSCITA=<cartella> -P prepara_k035.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K034}/base/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-034 (${K034}/base)")
endif()
file(COPY "${K034}/base/" DESTINATION "${USCITA}/base")
set(B "${USCITA}/base")
set(PW "una frase lunga per i posti di prova")

# Aggiunge in coda all'elenco "chiave" del file gli elementi dell'elenco "chiave" del testo JSON "fonte" (come tests/programma/prepara_k032.cmake).
function(in_coda file chiave fonte)
  file(READ "${file}" dati)
  string(JSON quanti LENGTH "${fonte}" ${chiave})
  math(EXPR ultimo "${quanti} - 1")
  foreach(i RANGE ${ultimo})
    string(JSON nuovo GET "${fonte}" ${chiave} ${i})
    string(JSON n LENGTH "${dati}" ${chiave})
    string(JSON dati SET "${dati}" ${chiave} ${n} "${nuovo}")
  endforeach()
  file(WRITE "${file}" "${dati}\n")
endfunction()
file(READ "${FINESTRE}/aggiunte.json" aggiunte)
in_coda("${B}/luoghi.json" luoghi "${aggiunte}")
in_coda("${B}/scuole.json" scuole "${aggiunte}")

# Il file Excel dai testi.
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k035-schede.xlsx" "Schede=${FINESTRE}/schede.tsv" "Fermate=${FINESTRE}/fermate.tsv"
                        "Date=${LEGAMI}/date.tsv"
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

passo(base "Schede: 7 nuove" ""
      leggi-schede "${USCITA}/k035-schede.xlsx" "${B}" --profilo PS-CVA --contratto CT-SCU --data 2026-09-10 --riferimento "mail del committente"
      --validita attivazione)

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
scheda(SP-000010 "" "Alberti, Nina (inventato)" andata casa L-QUERCIA 09:00)
scheda(SP-000011 PT-000007 "" ritorno L-QUERCIA casa 16:15)
scheda(SP-000012 "" "Bassi, Teo (inventato)" andata casa L-QUERCIA 09:00)
scheda(SP-000013 PT-000008 "" ritorno L-QUERCIA casa 16:15)
scheda(SP-000014 "" "Corsi, Lia (inventato)" andata casa L-QUERCIA 09:00)
scheda(SP-000015 "" "Donati, Pia (inventato)" andata casa L-QUERCIA 09:00)
scheda(SP-000016 "" "Esposti, Ivo (inventato)" andata casa L-QUERCIA 08:50)
scheda(SP-000017 "" "Fabbri, Ada (inventato)" ritorno L-TERAPIE casa 11:00)
foreach(coppia "PT-000007=PAP-361" "PT-000008=PAP-362" "PT-000009=PAP-363" "PT-000010=PAP-364" "PT-000011=PAP-365" "PT-000012=PAP-366")
  string(REPLACE "=" ";" c "${coppia}")
  list(GET c 0 persona)
  list(GET c 1 casa)
  passo(base "${casa}" "casa: ${casa}" casa-persona "${B}" --persona ${persona} --dal 2026-09-14 ${RIF})
endforeach()
passo(base "SP-000015" "lunedi: 09:20;mercoledi: 09:20;giovedi: 09:20" orario-persona "${B}" --scheda SP-000015 --dal 2026-09-14 ${RIF})

# Gli utenti in piu' (la prova per differenza).
foreach(u "PERSONALI=personali=un'altra frase lunga per chi vede solo i dati personali"
          "PARTICOLARI=particolari=un'altra frase lunga per chi vede solo i dati particolari"
          "ENTRAMBI=tutti=un'altra frase lunga per chi vede tutti e due")
  string(REPLACE "=" ";" c "${u}")
  list(GET c 0 codice)
  list(GET c 1 permessi)
  list(GET c 2 password)
  file(WRITE "${USCITA}/ingresso" "${PW}\n${password}\n")
  execute_process(COMMAND "${KZERO}" aggiungi-utente --scrivi "${B}" --utente TITOLARE --nuovo-utente ${codice} --permessi ${permessi}
                          --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_QUIET ERROR_VARIABLE e)
  if(NOT r EQUAL 0)
    message(FATAL_ERROR "kzero aggiungi-utente ${codice}: ${r} ${e}")
  endif()
endforeach()

# La copia "legato": gli otto legami.
file(COPY "${USCITA}/base/" DESTINATION "${USCITA}/legato")
set(L "${USCITA}/legato")
foreach(legame "SP-000010=SCH-4000951-1 / PAP-361 -> L-QUERCIA" "SP-000011=SCH-4000955-1 / L-QUERCIA -> PAP-361"
               "SP-000012=SCH-4000952-1 / PAP-362 -> L-QUERCIA" "SP-000013=SCH-4000956-1 / L-QUERCIA -> PAP-362"
               "SP-000014=SCH-4000953-1 / PAP-363 -> L-QUERCIA" "SP-000015=SCH-4000954-1 / PAP-364 -> L-QUERCIA"
               "SP-000016=SCH-4000952-1 / PAP-365 -> L-QUERCIA" "SP-000017=SCH-4000957-1 / L-TERAPIE -> PAP-366")
  string(FIND "${legame}" "=" i)
  string(SUBSTRING "${legame}" 0 ${i} scheda)
  math(EXPR i "${i} + 1")
  string(SUBSTRING "${legame}" ${i} -1 regola)
  passo(legato "Legame della scheda persona ${scheda}" "regola: ${regola}" lega-persona "${L}" --scheda ${scheda} --dal 2026-09-14 ${RIF})
endforeach()

# La copia "derogato": "legato" con la deroga di SP-000014, l'unica differenza.
file(COPY "${USCITA}/legato/" DESTINATION "${USCITA}/derogato")
passo(derogato "Deroga scritta per la scheda persona SP-000014"
      "giorni: lunedi, mercoledi, giovedi;dalle: 09:30;alle: 09:45;motivo: inserimento graduale (inventato);autorizzata da: responsabile del centro (inventato)"
      deroga-persona "${USCITA}/derogato" --scheda SP-000014 --dal 2026-10-05 --al 2026-11-30 ${RIF})
file(REMOVE "${USCITA}/ingresso")
