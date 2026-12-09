# K-Zero - prepara le prove sul programma della casa e del punto della persona (K-033): parte dalla copia "letto" del pacchetto di prova del
# K-032 (tests/programma/prepara_k032.cmake, gia' preparata nella sua cartella), aggiunge il regolamento inventato R-OBB e il contratto CT-OBB
# di tests/esempi/k033-casa e scrive con il programma (TITOLARE) le copie su cui lavorano le prove:
# - "base": la scheda SP-000008 della persona nuova PT-000006 (contratto CT-OBB, andata il lunedi' da casa al centro L-SOCIO);
# - "casa": le case (PT-000001 CASA-0001 completa, PT-000002 CASA-0003 con un civico diverso dal file, PT-000004 "nessuna", PT-000006
#   CASA-0002 senza civico ne' coordinate; PT-000003 e PT-000005 senza casa);
# - "punti": su "casa" i punti di PT-000001: PU-000001 (andata, lunedi', fermata F-PRADELLO, senza documento: R-TN "consigliato"),
#   PU-000002 (ritorno, mercoledi', dai nonni PP-05, con il documento), PU-000003 (ritorno, venerdi', fermata F-PRADELLO, con il
#   documento e "consegna: nessuno": l'autonomia, con la sua eccezione legata);
# - "trasloco": su "casa" l'eccezione "a casa" del lunedi' (ritorno) di PT-000001 e il trasloco a CASA-0004 dal 2027-01-11;
# - "unite": su "punti" il punto PU-000004 di PT-000002 (andata, mercoledi', fermata F-PRADELLO), scritto prima che una prova la unisca a
#   PT-000001;
# - "e1" (K-034, punto 0): "punti" con porta_a_porta_sensibile falso;
# - k033-indirizzo.xlsx: il file delle schede del K-032 con l'indirizzo di "Neri, Paolo" cambiato (Via dei Faggi 3): la lettura scrive le
#   versioni nuove e da' l'avviso K-CTR-232, la casa non cambia.
# Le prove lavorano sempre su una copia (BASE). Dati inventati.
# Uso: cmake -DKZERO=<kzero> -DCREA=<crea_xlsx> -DK032=<cartella preparata dal K-032> -DFINESTRE=<tests/esempi/k032-finestre>
#            -DPERSONE=<tests/esempi/k031-persone> -DCASA=<tests/esempi/k033-casa> -DUSCITA=<cartella> -P prepara_k033.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${USCITA}")
file(MAKE_DIRECTORY "${USCITA}")
if(NOT EXISTS "${K032}/letto/schede_persona.json")
  message(FATAL_ERROR "manca il pacchetto del K-032 (${K032}/letto)")
endif()
file(COPY "${K032}/letto/" DESTINATION "${USCITA}/base")
file(COPY "${K032}/pw" "${K032}/pw2" DESTINATION "${USCITA}")

# In coda a un elenco di un file del pacchetto gli elementi di "chiave" delle aggiunte (dati comuni, in chiaro anche nel pacchetto chiuso).
file(READ "${CASA}/aggiunte.json" aggiunte)
function(in_coda file chiave)
  file(READ "${file}" dati)
  string(JSON quanti LENGTH "${aggiunte}" ${chiave})
  math(EXPR ultimo "${quanti} - 1")
  foreach(i RANGE ${ultimo})
    string(JSON nuovo GET "${aggiunte}" ${chiave} ${i})
    string(JSON n LENGTH "${dati}" ${chiave})
    string(JSON dati SET "${dati}" ${chiave} ${n} "${nuovo}")
  endforeach()
  file(WRITE "${file}" "${dati}\n")
endfunction()
in_coda("${USCITA}/base/regolamenti.json" regolamenti)
in_coda("${USCITA}/base/contratti.json" contratti)

# Un comando del programma su una cartella, con la password e le righe sull'ingresso standard; "atteso" nell'uscita.
set(PW "una frase lunga per le schede persona di prova")
function(passo cartella atteso righe)
  string(REPLACE ";" "\n" testo "${righe}")
  file(WRITE "${USCITA}/ingresso" "${PW}\n${testo}\n")
  execute_process(COMMAND "${KZERO}" ${ARGN} --scrivi "${USCITA}/${cartella}" --utente TITOLARE --password-da-ingresso
                  INPUT_FILE "${USCITA}/ingresso" RESULT_VARIABLE r OUTPUT_VARIABLE o ERROR_VARIABLE e)
  if(NOT r EQUAL 0 OR NOT o MATCHES "${atteso}")
    message(FATAL_ERROR "kzero ${ARGN}: ${r} ${o} ${e}")
  endif()
endfunction()
set(RIF --riferimento "telefonata del 12/9" --data 2026-09-12)

passo(base "Scheda persona nuova SP-000008"
      "nome: Verdi, Anna;dal: 2026-09-14;al: 2027-06-30;partenza: casa;via: Via delle Rose 4;citta: Montebrino;arrivo: L-SOCIO;lunedi: 09:00"
      nuova-scheda-persona "${USCITA}/base" --contratto CT-OBB ${RIF})

file(COPY "${USCITA}/base/" DESTINATION "${USCITA}/casa")
passo(casa "CASA-0001"
      "casa: CASA-0001;via: Via dei Castagni;civico: 7;frazione: Borgo di sopra;comune: Pradello;cap: 38099;coordinate: 46.4102, 11.0598"
      casa-persona "${USCITA}/casa" --persona PT-000001 --dal 2026-09-14 ${RIF})
passo(casa "CASA-0002" "casa: CASA-0002;via: Via delle Rose;comune: Montebrino"
      casa-persona "${USCITA}/casa" --persona PT-000006 --dal 2026-09-14 ${RIF})
passo(casa "CASA-0003" "casa: CASA-0003;via: Via del Lago;civico: 5;comune: Lagobello;coordinate: 46.3851, 11.0717"
      casa-persona "${USCITA}/casa" --persona PT-000002 --dal 2026-09-14 ${RIF})
passo(casa "nessuna" "casa: nessuna"
      casa-persona "${USCITA}/casa" --persona PT-000004 --dal 2026-09-14 ${RIF})

file(COPY "${USCITA}/casa/" DESTINATION "${USCITA}/punti")
passo(punti "PU-000001" "verso: andata;luogo: F-PRADELLO;giorni: lunedi"
      punto-persona "${USCITA}/punti" --persona PT-000001 --dal 2026-09-14 --al 2027-06-30 ${RIF})
passo(punti "PU-000002"
      "verso: ritorno;luogo: PP-05;nome: casa dei nonni;via: Via dei Tigli;civico: 12;comune: Pradello;giorni: mercoledi;documento: modulo firmato dai genitori il 10/9, la nonna lo riceve (inventato);autorizzata da: la madre (inventato)"
      punto-persona "${USCITA}/punti" --persona PT-000001 --dal 2026-09-14 --al 2027-06-30 ${RIF})
passo(punti "PU-000003"
      "verso: ritorno;luogo: F-PRADELLO;giorni: venerdi;documento: modulo di autonomia firmato il 10/9 (inventato);autorizzata da: il padre (inventato);consegna: nessuno"
      punto-persona "${USCITA}/punti" --persona PT-000001 --dal 2026-09-14 --al 2027-06-30 ${RIF})

file(COPY "${USCITA}/casa/" DESTINATION "${USCITA}/trasloco")
passo(trasloco "Eccezione alla consegna"
      "verso: ritorno;luogo: casa;giorni: lunedi;documento: modulo firmato il 10/9 (inventato);autorizzata da: la madre (inventato)"
      consegna-persona "${USCITA}/trasloco" --persona PT-000001 --dal 2026-09-14 --al 2027-06-30 ${RIF})
passo(trasloco "CASA-0004" "casa: CASA-0004;via: Via dei Mulini;civico: 2;comune: Valfonda;coordinate: 46.3990, 11.0488"
      casa-persona "${USCITA}/trasloco" --persona PT-000001 --dal 2027-01-11 ${RIF})

file(COPY "${USCITA}/punti/" DESTINATION "${USCITA}/unite")
passo(unite "PU-000004" "verso: andata;luogo: F-PRADELLO;giorni: mercoledi"
      punto-persona "${USCITA}/unite" --persona PT-000002 --dal 2026-09-14 --al 2027-06-30 ${RIF})

# K-034, punto 0 (E1): "e1" = "punti" con porta_a_porta_sensibile falso (le case porta a porta legate solo da un dato: la casa o il punto di
# una persona). Un dato comune del manifesto, in chiaro anche nel pacchetto chiuso.
file(COPY "${USCITA}/punti/" DESTINATION "${USCITA}/e1")
file(READ "${USCITA}/e1/pacchetto.json" manifesto)
string(JSON manifesto SET "${manifesto}" impostazioni porta_a_porta_sensibile false)
file(WRITE "${USCITA}/e1/pacchetto.json" "${manifesto}\n")

# Il file del committente con l'indirizzo cambiato (nessun .xlsx nel deposito: lo costruisce crea_xlsx dal testo).
file(READ "${FINESTRE}/schede.tsv" righe)
string(REPLACE "Via dei Castagni 7" "Via dei Faggi 3" righe "${righe}")
file(WRITE "${USCITA}/k033-indirizzo.tsv" "${righe}")
execute_process(COMMAND "${CREA}" --fogli "${USCITA}/k033-indirizzo.xlsx" "Sheet1=${USCITA}/k033-indirizzo.tsv@${PERSONE}/unioni.txt"
                RESULT_VARIABLE r)
if(NOT r EQUAL 0)
  message(FATAL_ERROR "crea_xlsx: ${r}")
endif()
