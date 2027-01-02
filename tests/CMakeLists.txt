# Prove automatiche: ctest --test-dir build --output-on-failure
# Etichette: nucleo, api, programma, documentazione, architettura, schemi, scala, sicurezza, fuzz, deposito.
include(GoogleTest)

# --- Prove del nucleo (GoogleTest): ogni TEST si registra da solo --------------------
# I dati delle prove vengono dal pacchetto demo (esempi/demo), letto con l'API come lo legge il programma:
# per questo le prove del nucleo che usano i dati sono collegate anche a kzero_api.
add_executable(test_tempo test_tempo.cpp)
target_link_libraries(test_tempo PRIVATE kzero_nucleo GTest::gtest_main)
target_compile_options(test_tempo PRIVATE ${KZERO_WARNINGS})
gtest_discover_tests(test_tempo PROPERTIES LABELS nucleo)
foreach(prova test_regole test_dimostrazione test_ricerca test_pacchetto test_controlli test_turni test_orari)
  add_executable(${prova} ${prova}.cpp)
  target_link_libraries(${prova} PRIVATE kzero_api GTest::gtest_main)
  target_compile_options(${prova} PRIVATE ${KZERO_WARNINGS})
  target_compile_definitions(${prova} PRIVATE KZERO_SORGENTI="${PROJECT_SOURCE_DIR}")
  gtest_discover_tests(${prova} PROPERTIES LABELS nucleo)
endforeach()

# --- Prove dell'API in memoria (GoogleTest) -----------------------------------------
add_executable(test_api test_api.cpp)
target_link_libraries(test_api PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_api PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_api PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_api PROPERTIES LABELS api)
add_executable(test_giornata test_giornata.cpp)
target_link_libraries(test_giornata PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_giornata PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_giornata PRIVATE KZERO_SORGENTI="${PROJECT_SOURCE_DIR}")
gtest_discover_tests(test_giornata PROPERTIES LABELS api)
# K-010: cifratura (libsodium) e password, unione dei dati, registro, cassaforte. Una sola etichetta: gtest_discover_tests
# spezzerebbe un elenco di etichette ("api;sicurezza") in due proprieta' diverse.
add_executable(test_cripto test_cripto.cpp)
target_link_libraries(test_cripto PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_cripto PRIVATE ${KZERO_WARNINGS})
gtest_discover_tests(test_cripto PROPERTIES LABELS sicurezza)
add_executable(test_unione test_unione.cpp)
target_link_libraries(test_unione PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_unione PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_unione PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
# K-017 aggiunta 1: con il sanitizer la prova per differenza del piano fa una parte delle varianti (test_unione.cpp,
# tipi_del_servizio). La prova lo sa dalla costruzione, non da una variabile d'ambiente.
if(KZERO_SANITIZER)
  target_compile_definitions(test_unione PRIVATE KZERO_PROVE_COL_SANITIZER=1)
endif()
gtest_discover_tests(test_unione PROPERTIES LABELS sicurezza)
# K-018: l'avviso sui nomi liberi (nomi e parole sulla salute nei testi comuni), anche con i tre utenti della cassaforte.
add_executable(test_testi_liberi test_testi_liberi.cpp)
target_link_libraries(test_testi_liberi PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_testi_liberi PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_testi_liberi PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_testi_liberi PROPERTIES LABELS sicurezza)
# K-019: il lettore dei file Excel (archivio, XML, limiti, file rotti e preparati apposta).
add_executable(test_excel test_excel.cpp)
target_link_libraries(test_excel PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_excel PRIVATE ${KZERO_WARNINGS})
gtest_discover_tests(test_excel PROPERTIES LABELS sicurezza)
# K-019: strumenti delle prove dell'elenco utenti (file .xlsx da testo, pacchetto di prova dal demo).
add_executable(crea_xlsx strumenti/crea_xlsx.cpp)
target_compile_options(crea_xlsx PRIVATE ${KZERO_WARNINGS})
add_executable(prepara_k019 strumenti/prepara_k019.cpp)
target_link_libraries(prepara_k019 PRIVATE kzero_api)
target_compile_options(prepara_k019 PRIVATE ${KZERO_WARNINGS})
# K-019: elenco utenti del committente (righe, confronto, controlli, comandi con i tre utenti della cassaforte, scala).
add_executable(test_elenco test_elenco.cpp)
target_link_libraries(test_elenco PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_elenco PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_elenco PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_elenco PROPERTIES LABELS sicurezza)
# K-020: modifiche a mano dell'elenco (i campi con il profilo e le regole della lettura; i comandi con i tre utenti a parte).
add_executable(test_elenco_a_mano test_elenco_a_mano.cpp)
target_link_libraries(test_elenco_a_mano PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_elenco_a_mano PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_elenco_a_mano PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_elenco_a_mano PROPERTIES LABELS sicurezza)
add_executable(test_elenco_a_mano_comandi test_elenco_a_mano_comandi.cpp)
target_link_libraries(test_elenco_a_mano_comandi PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_elenco_a_mano_comandi PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_elenco_a_mano_comandi PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_elenco_a_mano_comandi PROPERTIES LABELS sicurezza)
# K-021: schede dei servizi (nucleo e scrittura; i comandi a parte).
add_executable(test_schede test_schede.cpp)
target_link_libraries(test_schede PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_schede PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_schede PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_schede PROPERTIES LABELS sicurezza)
# K-027: i punti degli utenti dell'elenco e il confronto con le schede.
add_executable(test_punti test_punti.cpp)
target_link_libraries(test_punti PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_punti PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_punti PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_punti PROPERTIES LABELS sicurezza)
add_executable(test_posti test_posti.cpp)
target_link_libraries(test_posti PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_posti PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_posti PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_posti PROPERTIES LABELS sicurezza)
# K-029: le schede della ditta (tests/esempi/k029-ditta, con il pacchetto della dimostrazione del K-028).
add_executable(test_schede_ditta test_schede_ditta.cpp)
target_link_libraries(test_schede_ditta PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_schede_ditta PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_schede_ditta PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_schede_ditta PROPERTIES LABELS sicurezza)
# K-045: le linee (registro, elementi, pezzi, comandi, controlli).
add_executable(test_linee test_linee.cpp test_linee_comandi.cpp test_linee_controlli.cpp test_linee_riservatezza.cpp test_linee_temporanei.cpp
               test_linee_temporanei_comandi.cpp test_linee_temporanei_controlli.cpp test_linee_a_mano.cpp)
target_link_libraries(test_linee PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_linee PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_linee PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_linee PROPERTIES LABELS "linee;sicurezza")
# K-047: i turni con la loro storia (i dati, i comandi, i controlli).
add_executable(test_turni_versioni test_turni_versioni.cpp test_turni_comandi.cpp test_salti_mezzo.cpp)
target_link_libraries(test_turni_versioni PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_turni_versioni PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_turni_versioni PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}" KZERO_SORGENTI="${PROJECT_SOURCE_DIR}")
gtest_discover_tests(test_turni_versioni PROPERTIES LABELS "turni;sicurezza")
# K-048: le corse annullate nei turni, il loro ritorno, i preavvisi, che cosa ristampare.
add_executable(test_annullate test_annullate.cpp test_ritorni.cpp test_passi.cpp test_conferma.cpp test_preavvisi.cpp test_ristampa.cpp test_annullate_caso.cpp)
target_link_libraries(test_annullate PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_annullate PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_annullate PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_annullate PROPERTIES LABELS "annullate;turni;linee")
# K-049: i turni seguono le linee (le condizioni, chi segue).
add_executable(test_seguono test_condizioni.cpp test_turni_seguono.cpp test_orari_attorno.cpp test_segni.cpp test_strade.cpp)
add_executable(test_seguono_caso test_seguono_caso.cpp)
target_link_libraries(test_seguono PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_seguono PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_seguono PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_seguono PROPERTIES LABELS "seguono;turni;linee")
target_link_libraries(test_seguono_caso PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_seguono_caso PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_seguono_caso PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_seguono_caso PROPERTIES LABELS "seguono;turni;linee")
# K-048, 0a: i comandi che leggono righe, lanciati da un terminale (finto): devono mostrare l'esempio delle righe.
if(UNIX)
  add_executable(test_terminale test_terminale.cpp)
  target_link_libraries(test_terminale PRIVATE GTest::gtest_main)
  target_compile_options(test_terminale PRIVATE ${KZERO_WARNINGS})
  target_compile_definitions(test_terminale PRIVATE KZERO_ESEGUIBILE="$<TARGET_FILE:kzero>" KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
  add_dependencies(test_terminale kzero)
  gtest_discover_tests(test_terminale PROPERTIES LABELS "turni;linee")
endif()

# K-031: le schede persona (tests/esempi/k031-persone).
add_executable(test_schede_persona test_schede_persona.cpp)
target_link_libraries(test_schede_persona PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_schede_persona PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_schede_persona PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_schede_persona PROPERTIES LABELS sicurezza)
# K-032: le finestre dei centri e il calendario delle schede persona (tests/esempi/k032-finestre).
add_executable(test_finestre test_finestre.cpp)
target_link_libraries(test_finestre PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_finestre PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_finestre PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_finestre PROPERTIES LABELS sicurezza)
# K-033: la casa e il punto della persona delle schede persona (tests/esempi/k033-casa).
add_executable(test_casa_punto test_casa_punto.cpp)
target_link_libraries(test_casa_punto PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_casa_punto PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_casa_punto PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_casa_punto PROPERTIES LABELS sicurezza)
# K-034: il legame persona -> scheda servizio (stessi dati delle prove dei posti e delle schede della ditta, con tests/esempi/k034-legami).
add_executable(test_legami test_legami.cpp)
target_link_libraries(test_legami PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_legami PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_legami PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_legami PROPERTIES LABELS sicurezza)
# K-035: le finestre dei centri sull'ora della scheda servizio legata.
add_executable(test_finestre_scheda test_finestre_scheda.cpp)
target_link_libraries(test_finestre_scheda PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_finestre_scheda PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_finestre_scheda PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_finestre_scheda PROPERTIES LABELS sicurezza)
# K-037: l'ora della scheda servizio legata diversa dall'orario della ditta (K-CTR-245) e il visto sull'ora.
add_executable(test_ora_diversa test_ora_diversa.cpp)
target_link_libraries(test_ora_diversa PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_ora_diversa PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_ora_diversa PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_ora_diversa PROPERTIES LABELS sicurezza)
add_executable(test_visto_ora test_visto_ora.cpp)
target_link_libraries(test_visto_ora PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_visto_ora PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_visto_ora PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_visto_ora PROPERTIES LABELS sicurezza)
# K-038: la catena A -> B dei legami (la scheda B o un'altra ditta al punto di trasbordo; tests/esempi/k038-catena).
add_executable(test_catena test_catena.cpp)
target_link_libraries(test_catena PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_catena PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_catena PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_catena PROPERTIES LABELS sicurezza)
# K-040: la riservatezza dei luoghi privati delle schede utente (i lati delle versioni, presenti e andate).
add_executable(test_luoghi_schede_utente test_luoghi_schede_utente.cpp)
target_link_libraries(test_luoghi_schede_utente PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_luoghi_schede_utente PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_luoghi_schede_utente PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_luoghi_schede_utente PROPERTIES LABELS sicurezza)
# K-041: l'attesa massima al trasbordo della catena (il limite del committente e quello della ditta, l'avviso K-CTR-248).
add_executable(test_attesa_trasbordo test_attesa_trasbordo.cpp)
target_link_libraries(test_attesa_trasbordo PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_attesa_trasbordo PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_attesa_trasbordo PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_attesa_trasbordo PROPERTIES LABELS sicurezza)
# K-042: la persona della catena sulla scheda B nei posti e nel confronto (la regola contro il doppio; tests/esempi/k042-posti).
add_executable(test_posti_catena test_posti_catena.cpp)
target_link_libraries(test_posti_catena PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_posti_catena PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_posti_catena PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_posti_catena PROPERTIES LABELS sicurezza)
# K-043: la regola sola per i problemi nelle uscite (punto 0 b).
add_executable(test_problemi_mostrati test_problemi_mostrati.cpp)
target_link_libraries(test_problemi_mostrati PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_problemi_mostrati PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_problemi_mostrati PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_problemi_mostrati PROPERTIES LABELS sicurezza)
# K-043: il numero dei disabili della scheda servizio contro le schede utente legate (punto 1, K-CTR-249).
add_executable(test_numero_disabili test_numero_disabili.cpp)
target_link_libraries(test_numero_disabili PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_numero_disabili PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_numero_disabili PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_numero_disabili PROPERTIES LABELS sicurezza)
# K-044: l'accesso ai luoghi (luoghi.json versione 4 e il mezzo della scheda che non passa, K-CTR-250).
add_executable(test_limiti_luoghi test_limiti_luoghi.cpp)
target_link_libraries(test_limiti_luoghi PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_limiti_luoghi PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_limiti_luoghi PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_limiti_luoghi PROPERTIES LABELS sicurezza)
add_executable(test_schede_comandi test_schede_comandi.cpp)
target_link_libraries(test_schede_comandi PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_schede_comandi PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_schede_comandi PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_schede_comandi PROPERTIES LABELS sicurezza)
# K-021: prova sistematica sulle uscite dei comandi dell'elenco (nessun dato personale senza i parametri).
add_executable(test_uscite_elenco test_uscite_elenco.cpp)
target_link_libraries(test_uscite_elenco PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_uscite_elenco PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_uscite_elenco PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_uscite_elenco PROPERTIES LABELS sicurezza)
# K-046: la voce del registro degli accessi in tutti i comandi che scrivono nella cassaforte, una prova per comando.
add_executable(test_registro_comandi test_registro_comandi.cpp)
target_link_libraries(test_registro_comandi PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_registro_comandi PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_registro_comandi PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_registro_comandi PROPERTIES LABELS sicurezza)
# K-046 (D1): i messaggi dei rifiuti che nominano un dato protetto.
add_executable(test_rifiuti test_rifiuti.cpp)
target_link_libraries(test_rifiuti PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_rifiuti PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_rifiuti PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_rifiuti PROPERTIES LABELS sicurezza)
add_executable(test_registro test_registro.cpp)
target_link_libraries(test_registro PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_registro PRIVATE ${KZERO_WARNINGS})
gtest_discover_tests(test_registro PROPERTIES LABELS sicurezza)
add_executable(test_cassaforte test_cassaforte.cpp)
target_link_libraries(test_cassaforte PRIVATE kzero_api GTest::gtest_main)
target_compile_options(test_cassaforte PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_cassaforte PRIVATE KZERO_CARTELLA_PROVE="${CMAKE_CURRENT_SOURCE_DIR}")
gtest_discover_tests(test_cassaforte PROPERTIES LABELS sicurezza)

# --- Strumento standard per confrontare le uscite JSON con gli schemi ---------------
# check-jsonschema, versioni e impronte fissate in tests/strumenti/check-jsonschema.txt.
find_program(KZERO_CHECK_JSONSCHEMA NAMES check-jsonschema)
option(KZERO_SCHEMI_OBBLIGATORI "Ferma la configurazione se manca check-jsonschema (controllo GitHub)" OFF)
if(NOT KZERO_CHECK_JSONSCHEMA)
  set(installa "come spiegato in CLAUDE.md (sezione Comandi) e in docs/comandi.md, da tests/strumenti/check-jsonschema.txt")
  if(KZERO_SCHEMI_OBBLIGATORI)
    message(FATAL_ERROR "check-jsonschema non trovato. Installarlo ${installa}.")
  endif()
  message(WARNING "check-jsonschema non trovato: le prove sugli schemi (schema.*) non vengono registrate. "
                  "Installarlo ${installa}.")
endif()

# --- Prove sul programma: lanciano kzero (tests/programma/caso.cmake) ----------------
# K-010: piccolo strumento per cambiare un byte di un file binario (cassaforte, registro) nelle prove di manomissione.
add_executable(cambia_byte strumenti/cambia_byte.cpp)
target_compile_options(cambia_byte PRIVATE ${KZERO_WARNINGS})
# kzero_prova(<nome> USCITA <codice> FORMATO testo|json [ERRORE K-ERR-nnn] [SCHEMA <nome>]
#             [ATTESO <file>] [USCITA_SU <file>] [CONTIENE <testi>] [NON_CONTIENE <testi>]
#             [RESOCONTO] [PROBLEMI <K-CTR-nnn|file|percorso JSON>...]
#             [BASE <cartella> MODIFICA <operazione> <argomenti>...]
#             [INGRESSO <righe>...] [VARIABILI] [PREPARA <argomenti>... PREPARA_INGRESSO <righe>...]
#             ARGOMENTI <argomenti>)
# RESOCONTO: il risultato va sull'uscita standard anche con l'uscita 1 (kzero controlla su dati sbagliati).
# BASE e MODIFICA: il pacchetto da controllare e' una copia di BASE con una sola modifica (vedi
# tests/programma/pacchetto.cmake); negli ARGOMENTI la sua cartella si scrive @PACCHETTO@.
# Per ogni prova in json registra anche schema.<nome>: il documento rispetta lo schema che dichiara.
# K-010: INGRESSO = righe sull'ingresso standard (password di prova con --password-da-ingresso); VARIABILI = ora del registro
# e codice di una cassaforte nuova sostituiti prima dei confronti; PREPARA = un comando lanciato prima, sulla copia; senza
# MODIFICA la BASE si copia com'e'. Con BASE ogni giro parte da una copia nuova.
set(KZERO_USCITE_PROVE ${CMAKE_CURRENT_BINARY_DIR}/uscite)

function(kzero_prova nome)
  cmake_parse_arguments(P "RESOCONTO;VARIABILI" "USCITA;FORMATO;ERRORE;SCHEMA;ATTESO;USCITA_SU;BASE"
                        "ARGOMENTI;CONTIENE;NON_CONTIENE;PROBLEMI;MODIFICA;INGRESSO;PREPARA;PREPARA_INGRESSO" ${ARGN})
  set(testo "set(NOME [==[${nome}]==])\nset(CARTELLA [==[${KZERO_USCITE_PROVE}]==])\n")
  string(APPEND testo "set(USCITA ${P_USCITA})\nset(FORMATO ${P_FORMATO})\n")
  foreach(chiave ERRORE SCHEMA ATTESO USCITA_SU)
    if(DEFINED P_${chiave})
      string(APPEND testo "set(${chiave} [==[${P_${chiave}}]==])\n")
    endif()
  endforeach()
  if(P_RESOCONTO)
    string(APPEND testo "set(RESOCONTO TRUE)\n")
  endif()
  if(P_VARIABILI)
    string(APPEND testo "set(VARIABILI TRUE)\n")
  endif()
  if(DEFINED P_BASE)
    string(APPEND testo "set(PACCHETTO_BASE [==[${P_BASE}]==])\n")
  endif()
  foreach(elenco ARGOMENTI CONTIENE NON_CONTIENE PROBLEMI MODIFICA INGRESSO PREPARA PREPARA_INGRESSO)
    string(APPEND testo "set(${elenco}")
    foreach(valore IN LISTS P_${elenco})
      string(APPEND testo " [==[${valore}]==]")
    endforeach()
    string(APPEND testo ")\n")
  endforeach()
  set(caso ${CMAKE_CURRENT_BINARY_DIR}/casi/${nome}.cmake)
  file(WRITE ${caso} "${testo}")

  add_test(NAME programma.${nome}
           COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCAMBIA_BYTE=$<TARGET_FILE:cambia_byte> -DCASO=${caso}
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/caso.cmake)
  set_tests_properties(programma.${nome} PROPERTIES LABELS programma)
  if(P_FORMATO STREQUAL "json" AND KZERO_CHECK_JSONSCHEMA)
    set_tests_properties(programma.${nome} PROPERTIES FIXTURES_SETUP uscita.${nome})
    add_test(NAME schema.${nome}
             COMMAND ${CMAKE_COMMAND} -DVALIDATORE=${KZERO_CHECK_JSONSCHEMA} -DSORGENTI=${PROJECT_SOURCE_DIR}
                     -DDOCUMENTO=${KZERO_USCITE_PROVE}/${nome}.json
                     -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/schema.cmake)
    set_tests_properties(schema.${nome} PROPERTIES FIXTURES_REQUIRED uscita.${nome} LABELS schemi)
  endif()
endfunction()

# Pacchetto rotto: copia del demo con UNA modifica; kzero controlla deve uscire con 1 e segnalare i problemi
# attesi nel punto giusto. kzero_rotto(<nome> FORMATO testo|json MODIFICA ... PROBLEMI ... [altro come kzero_prova])
set(KZERO_DEMO ${PROJECT_SOURCE_DIR}/esempi/demo)
function(kzero_rotto nome)
  cmake_parse_arguments(R "" "FORMATO" "" ${ARGN})
  set(argomenti controlla @PACCHETTO@)
  set(schema "")
  if(R_FORMATO STREQUAL "json")
    list(APPEND argomenti --formato json)
    set(schema SCHEMA controlla)
  endif()
  kzero_prova(${nome} USCITA 1 FORMATO ${R_FORMATO} ${schema} RESOCONTO BASE ${KZERO_DEMO} ${R_UNPARSED_ARGUMENTS}
              ARGOMENTI ${argomenti})
endfunction()

# Dati personali e particolari del pacchetto demo: di base non devono comparire nelle uscite.
# Dal K-010 il nome e la casa di chi va al centro diurno (luogo sensibile del demo) valgono come dati particolari: si
# vedono solo con tutti e due i parametri (DATI_PERSONALI_LEGATI); gli altri dati personali con il primo.
set(DATI_PERSONALI_LIBERI "Esposito Sara" "Gallo Pietro" "abitazione di un autista" "Spostata da Lagobello"
    "Galli Marta")   # K-012: il committente privato del matrimonio (luoghi normali)
set(DATI_PERSONALI_LEGATI "Bianchi Luca" "Casa Bianchi" "Casa Neri"
    "Ferri Bruno")   # K-012: il committente privato che noleggia per andare al centro diurno
set(DATI_PERSONALI ${DATI_PERSONALI_LIBERI} ${DATI_PERSONALI_LEGATI})
set(DATI_PARTICOLARI "Deambulatore" "\"disabili\"" "carrozzina, assistente" "carrozzina piegata" "\"promiscuo\"")
# Le fermate pubbliche si vedono sempre.
set(FERMATE_PUBBLICHE "Pradello, Piazza" "Castelrovo, Alto" "Valfonda, Stazione FVV")

# Comandi riusciti: uscita 0, in testo e in JSON.
kzero_prova(versione_testo USCITA 0 FORMATO testo CONTIENE "kzero ${PROJECT_VERSION}\n" ARGOMENTI versione)
kzero_prova(versione_json USCITA 0 FORMATO json SCHEMA versione ARGOMENTI versione --formato json)
kzero_prova(descrivi_testo USCITA 0 FORMATO testo
            CONTIENE "K-ERR-001" "docs/schema/errore.v1.schema.json" "Uso: kzero controlla <cartella> [parametri]"
                     "K-CTR-001" "pacchetto.json" "docs/schema/corse.v1.schema.json"
            ARGOMENTI descrivi)
kzero_prova(descrivi_json USCITA 0 FORMATO json SCHEMA descrivi ARGOMENTI descrivi --formato=json)

# Dimostrazione sul pacchetto demo incorporato: di base senza dati personali e particolari.
kzero_prova(dimostrazione_testo USCITA 0 FORMATO testo ATTESO ${CMAKE_CURRENT_SOURCE_DIR}/attesi/dimostrazione.txt
            CONTIENE ${FERMATE_PUBBLICHE} NON_CONTIENE ${DATI_PERSONALI} "Deambulatore"
            ARGOMENTI dimostrazione)
# Luoghi sensibili (K-010, regola nuova): con i dati personali e senza quelli particolari il nome e la casa di chi va al
# centro diurno (luogo sensibile del demo) restano codici; il centro si vede, mai "riservato" al posto di un luogo. Con
# i dati particolari si vede tutto.
kzero_prova(dimostrazione_testo_con_interruttore USCITA 0 FORMATO testo
            ATTESO ${CMAKE_CURRENT_SOURCE_DIR}/attesi/dimostrazione_dati_personali.txt
            CONTIENE ${DATI_PERSONALI_LIBERI} ${FERMATE_PUBBLICHE} "passeggero P-D1  attivo  sale a PP-01, scende a L-CENTRO"
                     "gruppo G-VAL-3  tipo: riservato  scuola SC-CENTRO"
                     "   07:52  PP-01  salgono 1" "   08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3"
                     "   08:05  PP-03  salgono 1" "PR-01  ricovero esterno  Garage presso l'abitazione di un autista"
            NON_CONTIENE ${DATI_PERSONALI_LEGATI} "Deambulatore" "scende a riservato" "scuola riservato" "  riservato  scendono"
            ARGOMENTI dimostrazione --includi-dati-personali)
kzero_prova(dimostrazione_luogo_sensibile_con_tutti_i_dati USCITA 0 FORMATO testo
            CONTIENE "Bianchi Luca  attivo  sale a PP-01, scende a L-CENTRO" "gruppo G-VAL-3  tipo: disabili  scuola SC-CENTRO"
                     "   08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3"
            NON_CONTIENE "scende a riservato" "scuola riservato" "  riservato  scendono"
            ARGOMENTI dimostrazione --includi-dati-personali --includi-dati-particolari)
kzero_prova(dimostrazione_luogo_sensibile_senza_nomi USCITA 0 FORMATO testo
            CONTIENE "passeggero P-D1  attivo  sale a PP-01, scende a L-CENTRO" "scuola SC-CENTRO"
            NON_CONTIENE "Bianchi Luca" "scende a riservato"
            ARGOMENTI dimostrazione)
kzero_prova(dimostrazione_testo_dati_particolari USCITA 0 FORMATO testo
            CONTIENE "Deambulatore" "tipo: disabili" "categoria: promiscuo" ${FERMATE_PUBBLICHE}
                     # K-012: la gita della Pro Loco e' un servizio NCC, e la sua corsa ha la categoria NCC; "ibrido" non c'e' piu'.
                     "tipo: ncc  contratto CT-GITA" "categoria: ncc  servizi S-GITA"
            NON_CONTIENE ${DATI_PERSONALI} "ibrido" "categoria: altro"
            ARGOMENTI dimostrazione --includi-dati-particolari)
kzero_prova(dimostrazione_json_categorie_k012 USCITA 0 FORMATO json SCHEMA dimostrazione
            CONTIENE "\"schema_versione\": 3" "\"categoria\": \"promiscuo\"" "\"categoria\": \"ncc\"" "\"tipo\": \"ncc\""
            NON_CONTIENE "\"ibrido\""
            ARGOMENTI dimostrazione --includi-dati-particolari --formato json)
kzero_prova(dimostrazione_json USCITA 0 FORMATO json SCHEMA dimostrazione
            CONTIENE "\"dati_personali_inclusi\": false" "\"dati_particolari_inclusi\": false" ${FERMATE_PUBBLICHE}
            NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI}
            ARGOMENTI dimostrazione --formato json)
kzero_prova(dimostrazione_json_dati_personali USCITA 0 FORMATO json SCHEMA dimostrazione
            CONTIENE "\"dati_personali_inclusi\": true" ${DATI_PERSONALI_LIBERI} ${FERMATE_PUBBLICHE} "\"discesa\": \"L-CENTRO\""
                     "\"scuola\": \"SC-CENTRO\"" "\"luogo\": \"L-CENTRO\"" "\"luogo\": \"PP-03\"" "\"nome\": \"P-D1\""
            NON_CONTIENE ${DATI_PARTICOLARI} ${DATI_PERSONALI_LEGATI} "\"discesa\": \"riservato\"" "\"luogo\": \"riservato\""
            ARGOMENTI dimostrazione --includi-dati-personali --formato json)
kzero_prova(dimostrazione_json_dati_particolari USCITA 0 FORMATO json SCHEMA dimostrazione
            CONTIENE "\"dati_particolari_inclusi\": true" ${DATI_PARTICOLARI} ${FERMATE_PUBBLICHE}
            NON_CONTIENE ${DATI_PERSONALI}
            ARGOMENTI dimostrazione --includi-dati-particolari --formato json)
kzero_prova(dimostrazione_json_tutti_i_dati USCITA 0 FORMATO json SCHEMA dimostrazione
            CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI} "\"24:12\""
            ARGOMENTI dimostrazione --includi-dati-particolari --includi-dati-personali --formato json)

# kzero controlla sui pacchetti di esempio: nessun errore (uscita 0), solo gli avvisi voluti (dal K-008 anche due
# scadenze nel periodo, due turni scoperti per un fatto con le date e il mezzo di scorta al posto di quello abituale).
# Dal K-009 di base una posizione non entra in un dato personale: l'abilitazione che scade (/persone/2/abilitazioni/2)
# diventa la persona (/persone/2), l'assenza (assenze.json /assenze/2) la persona assente (/persone/1).
set(AVVISI_DEMO "K-CTR-035|luoghi.json|/luoghi/5" "K-CTR-043|luoghi.json|/luoghi/17/trasbordo" "K-CTR-036||"
    "K-CTR-050|mezzi.json|/mezzi/6/autorizzazioni_uso/0" "K-CTR-050|persone.json|/persone/2"
    "K-CTR-078|persone.json|/persone/2" "K-CTR-078|persone.json|/persone/1"
    "K-CTR-082|servizi_fissi.json|/servizi_fissi/2")
set(AVVISI_DEMO_COMPLETI "K-CTR-050|persone.json|/persone/2/abilitazioni/2" "K-CTR-078|persone.json|/persone/2/abilitazioni/2"
    "K-CTR-078|assenze.json|/assenze/2")
set(luoghi_demo 23)          # 18 luoghi pubblici e 5 privati
set(luoghi_demo-numeri 18)   # "solo numeri": nessun luogo privato
foreach(pacchetto demo demo-numeri)
  string(REPLACE "-" "_" n ${pacchetto})
  kzero_prova(controlla_${n}_testo USCITA 0 FORMATO testo
              # Il riepilogo in due pezzi: in CMake il punto e virgola separa gli elementi di un elenco.
              CONTIENE "Riepilogo: 2 aziende, ${luoghi_${pacchetto}} luoghi, 11 servizi, 29 corse, 10 mezzi, 12 persone, 20 turni"
                       " 0 errori, 32 avvisi."
                       # K-013: gli avvisi degli orari dei regimi che dipendono dal tipo di servizio (R-L138, R-561, R-234) di
                       # base si contano soltanto.
                       "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 13 avvisi."
              PROBLEMI ${AVVISI_DEMO} NON_CONTIENE "Errore K-CTR" "abilitazioni" "assenze.json"
              ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/${pacchetto})
  kzero_prova(controlla_${n}_json USCITA 0 FORMATO json SCHEMA controlla
              CONTIENE "\"errori\": 0" "\"avvisi\": 32" "\"posizione_completa_con\": \"--includi-dati-personali\""
              PROBLEMI ${AVVISI_DEMO} NON_CONTIENE "abilitazioni" "assenze.json"
              ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/${pacchetto} --formato json)
endforeach()
# K-014: senza i dati particolari, anche con i dati personali, il perche' di un turno scoperto non si dice (il demo ha requisiti
# che dipendono dal tipo di servizio): stesso testo e stessa posizione, la persona prevista. Con tutti e due i parametri si vede.
kzero_prova(controlla_demo_dati_personali USCITA 0 FORMATO testo
            PROBLEMI "K-CTR-050|persone.json|/persone/2/abilitazioni/2" "K-CTR-078|persone.json|/persone/2" "K-CTR-078|persone.json|/persone/1"
            NON_CONTIENE "il punto preciso con --includi-dati-personali" "FORMAZIONE" "e' scaduta"
            CONTIENE "Dati personali e particolari nel pacchetto: 262 valori personali e 43 particolari: luoghi.json 25 personali"
                     "assenze.json 9 personali e 0 particolari"
                     # In CMake il punto e virgola separa gli elementi di un elenco: il messaggio in pezzi.
                     "Avviso K-CTR-078 (persone.json, /persone/1" " il punto preciso con --includi-dati-particolari): Il turno T-PRIMO (Primo) e' scoperto il 2026-11-20: la persona prevista P-B (Bianco Anna) non puo' farlo"
                     " il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare" " --includi-dati-particolari). Rimedio: un'assegnazione del singolo giorno."
            ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/demo --includi-dati-personali)
kzero_prova(controlla_demo_tutti_i_dati_testo USCITA 0 FORMATO testo PROBLEMI ${AVVISI_DEMO_COMPLETI} NON_CONTIENE "il punto preciso"
            CONTIENE "la persona prevista P-B (Bianco Anna) e' assente (FORMAZIONE)"
            ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/demo --includi-dati-personali --includi-dati-particolari)
# Quali dati personali e particolari ci sono nel pacchetto (es. se va perso): di base solo i totali.
kzero_prova(controlla_demo_dati_presenti USCITA 0 FORMATO testo
            CONTIENE "Dati personali e particolari nel pacchetto: 262 valori personali e 43 particolari (file per file: --includi-dati-personali)."
            NON_CONTIENE "assenze.json"
            ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/demo)
kzero_prova(controlla_demo_tutti_i_dati USCITA 0 FORMATO json SCHEMA controlla
            PROBLEMI ${AVVISI_DEMO_COMPLETI} NON_CONTIENE "posizione_completa_con"
            CONTIENE "\"dati_personali_inclusi\": true" "\"dati_particolari_inclusi\": true"
            ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/demo --includi-dati-personali --includi-dati-particolari
                      --formato json)

# I pacchetti scritti con le versioni precedenti dei file restano validi: copia congelata del demo del K-007
# (calendari, mezzi, servizi e regolamenti nella versione 1), con gli stessi avvisi di allora.
set(AVVISI_K007 "K-CTR-035|luoghi.json|/luoghi/5" "K-CTR-043|luoghi.json|/luoghi/17/trasbordo" "K-CTR-036||")
set(luoghi_k007_demo 23)
set(luoghi_k007_demo_numeri 18)
foreach(pacchetto demo demo-numeri)
  string(REPLACE "-" "_" n ${pacchetto})
  kzero_prova(controlla_k007_${n}_testo USCITA 0 FORMATO testo
              CONTIENE "Riepilogo: 2 aziende, ${luoghi_k007_${n}} luoghi, 7 servizi, 10 corse, 6 mezzi, 0 persone, 0 turni"
                       " 0 errori, 3 avvisi."
              PROBLEMI ${AVVISI_K007} NON_CONTIENE "Errore K-CTR"
              ARGOMENTI controlla ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k007-${pacchetto})
  kzero_prova(controlla_k007_${n}_json USCITA 0 FORMATO json SCHEMA controlla
              CONTIENE "\"errori\": 0" "\"avvisi\": 3" PROBLEMI ${AVVISI_K007}
              ARGOMENTI controlla ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k007-${pacchetto} --formato json)
endforeach()

# Errori del programma con kzero controlla: cartella mancante o inesistente.
kzero_prova(controlla_senza_cartella USCITA 2 FORMATO testo ERRORE K-ERR-011 ARGOMENTI controlla)
kzero_prova(controlla_senza_cartella_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-011
            ARGOMENTI controlla --formato json)
kzero_prova(controlla_cartella_inesistente USCITA 1 FORMATO testo ERRORE K-ERR-012
            ARGOMENTI controlla ${CMAKE_CURRENT_BINARY_DIR}/cartella-che-non-esiste)
kzero_prova(controlla_cartella_inesistente_json USCITA 1 FORMATO json SCHEMA errore ERRORE K-ERR-012
            ARGOMENTI controlla ${CMAKE_CURRENT_BINARY_DIR}/cartella-che-non-esiste --formato json)
kzero_prova(controlla_due_cartelle USCITA 2 FORMATO testo ERRORE K-ERR-004
            ARGOMENTI controlla ${PROJECT_SOURCE_DIR}/esempi/demo ${PROJECT_SOURCE_DIR}/esempi/demo-numeri)

# --- Pacchetti rotti: un errore dell'elenco per pacchetto, ottenuto cambiando un solo valore del demo ---------
# Forma dei file.
kzero_rotto(rotto_manca_manifesto FORMATO testo MODIFICA ELIMINA pacchetto.json
            PROBLEMI "K-CTR-001|pacchetto.json" CONTIENE "Controlli sul contenuto non eseguiti")
kzero_rotto(rotto_json_non_valido FORMATO testo MODIFICA SOSTITUISCI mezzi.json "\"posti\": 19," "\"posti\": 19"
            PROBLEMI "K-CTR-003|mezzi.json")
kzero_rotto(rotto_campo_ripetuto FORMATO testo
            MODIFICA SOSTITUISCI mezzi.json "\"targa\": \"AA 102 AA\"," "\"targa\": \"AA 102 AA\", \"targa\": \"AA 999 ZZ\","
            PROBLEMI "K-CTR-004|mezzi.json|/mezzi/1/targa")
kzero_rotto(rotto_schema_sbagliato FORMATO testo MODIFICA IMPOSTA luoghi.json /schema "\"fermate\""
            PROBLEMI "K-CTR-005|luoghi.json|/schema")
kzero_rotto(rotto_versione_non_supportata FORMATO testo MODIFICA IMPOSTA corse.json /schema_versione 2
            PROBLEMI "K-CTR-006|corse.json|/schema_versione")
kzero_rotto(rotto_versione_non_supportata_json FORMATO json MODIFICA IMPOSTA corse.json /schema_versione 2
            PROBLEMI "K-CTR-006|corse.json|/schema_versione" CONTIENE "\"controlli_sul_contenuto\": false")
kzero_rotto(rotto_non_conforme_allo_schema FORMATO testo MODIFICA IMPOSTA mezzi.json /mezzi/0/categoria "\"M4\""
            PROBLEMI "K-CTR-007|mezzi.json|/mezzi/0/categoria" CONTIENE "Valori ammessi: \"M1\", \"M2\", \"M3\"")
kzero_rotto(rotto_non_conforme_allo_schema_json FORMATO json MODIFICA IMPOSTA mezzi.json /mezzi/0/categoria "\"M4\""
            PROBLEMI "K-CTR-007|mezzi.json|/mezzi/0/categoria")
kzero_rotto(rotto_numero_assurdo FORMATO testo MODIFICA IMPOSTA mezzi.json /mezzi/0/posti 1600
            PROBLEMI "K-CTR-007|mezzi.json|/mezzi/0/posti" CONTIENE "valore troppo grande: al massimo 1000")
kzero_rotto(rotto_testo_vuoto FORMATO testo MODIFICA IMPOSTA corse.json /corse/9/nome "\"\""
            PROBLEMI "K-CTR-007|corse.json|/corse/9/nome" CONTIENE "Non rispetta lo schema: testo vuoto. Il file"
            NON_CONTIENE "forma non valida" "..")
# Un file salvato come "ANSI" (la "i" accentata di "giovedi" in Latin-1): errore con riga e colonna, senza il testo.
kzero_rotto(rotto_file_in_ansi FORMATO testo
            MODIFICA SOSTITUISCI corse.json "\"nome\": \"Valfonda 4, giovedi'\"" "\"nome\": \"Valfonda 4, gioved@BYTE-EC@\""
            PROBLEMI "K-CTR-048|corse.json" CONTIENE "Il file non e' salvato in UTF-8: alla riga 282, colonna 34"
            "scegliendo la codifica UTF-8" NON_CONTIENE "gioved")
kzero_rotto(rotto_file_in_ansi_json FORMATO json
            MODIFICA SOSTITUISCI corse.json "\"nome\": \"Valfonda 4, giovedi'\"" "\"nome\": \"Valfonda 4, gioved@BYTE-EC@\""
            PROBLEMI "K-CTR-048|corse.json" CONTIENE "\"riga\": 282" "\"colonna\": 34" NON_CONTIENE "gioved")
# Contenuto.
kzero_rotto(rotto_codice_doppio FORMATO testo MODIFICA IMPOSTA corse.json /corse/2/codice "\"C-AM-1\""
            PROBLEMI "K-CTR-009|corse.json|/corse/2")
kzero_rotto(rotto_riferimento_inesistente FORMATO testo MODIFICA IMPOSTA corse.json /corse/0/passaggi/1/luogo "\"F-PRADELO\""
            PROBLEMI "K-CTR-010|corse.json|/corse/0/passaggi/1/luogo")
kzero_rotto(rotto_luogo_del_tipo_sbagliato FORMATO testo MODIFICA IMPOSTA scuole.json /scuole/0/luogo "\"F-PRADELLO\""
            PROBLEMI "K-CTR-011|scuole.json|/scuole/0/luogo")
kzero_rotto(rotto_calendario_rovesciato FORMATO testo MODIFICA IMPOSTA calendari.json /calendari/3/al "\"2026-08-31\""
            PROBLEMI "K-CTR-012|calendari.json|/calendari/3")
kzero_rotto(rotto_calendario_eccezione_fuori_periodo FORMATO testo
            MODIFICA IMPOSTA calendari.json /calendari/3/date_aggiunte/0 "\"2027-08-15\""
            PROBLEMI "K-CTR-013|calendari.json|/calendari/3/date_aggiunte/0")
kzero_rotto(rotto_calendario_data_contraddittoria FORMATO testo
            MODIFICA IMPOSTA calendari.json /calendari/3/date_aggiunte/0 "\"2027-06-02\""
            PROBLEMI "K-CTR-014|calendari.json|/calendari/3/date_aggiunte/0")
kzero_rotto(rotto_calendario_senza_giorni FORMATO testo MODIFICA IMPOSTA calendari.json /calendari/4/giorni "[]"
            PROBLEMI "K-CTR-015|calendari.json|/calendari/4")
kzero_rotto(rotto_calendario_circolare FORMATO testo MODIFICA IMPOSTA calendari.json /calendari/0/base "\"CAL-INFANZIA\""
            PROBLEMI "K-CTR-016|calendari.json|/calendari/0/base")
kzero_rotto(rotto_calendario_combinato_con_se_stesso FORMATO testo
            MODIFICA IMPOSTA calendari.json /calendari/4/aggiunge "{\"calendari\": [\"CAL-FERIALI\"]}"
            PROBLEMI "K-CTR-049|calendari.json|/calendari/4/aggiunge/calendari/0")
kzero_rotto(rotto_festivita_inesistente FORMATO json
            MODIFICA IMPOSTA calendari.json /calendari/4/toglie/festivita/0 "\"FEST-XX\""
            PROBLEMI "K-CTR-010|calendari.json|/calendari/4/toglie/festivita/0")
# K-008: norme del paese, elenchi delle aziende, uso dei mezzi.
kzero_rotto(rotto_abilitazione_inesistente_nelle_norme FORMATO testo
            MODIFICA IMPOSTA norme.json /norme/0/requisiti_guida/2/alternative/1/abilitazioni/0 "\"D2\""
            PROBLEMI "K-CTR-010|norme.json|/norme/0/requisiti_guida/2/alternative/1/abilitazioni/0"
            CONTIENE "Il codice D2 non esiste tra le abilitazioni delle norme N-IT")
kzero_rotto(rotto_uso_del_mezzo_inesistente FORMATO json MODIFICA IMPOSTA mezzi.json /mezzi/0/uso "\"NOLEGGIO\""
            PROBLEMI "K-CTR-010|mezzi.json|/mezzi/0/uso")
# Le competenze richieste da un servizio sono un dato particolare (possono far capire chi viaggia): dal K-009 di base
# il problema non si elenca, si conta soltanto (con i 4 K-CTR-071 delle persone che non hanno la competenza scritta
# male); con --includi-dati-particolari si vede tutto.
kzero_rotto(rotto_competenza_inesistente FORMATO testo MODIFICA IMPOSTA servizi.json /servizi/3/competenze_richieste/0 "\"PEDANE\""
            # K-013: con i 13 avvisi degli orari che dipendono dal tipo di servizio.
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 5 errori e 13 avvisi. Per vederli: --includi-dati-particolari."
            NON_CONTIENE "PEDANE" "K-CTR-010" "K-CTR-071" "competenze_richieste")
kzero_prova(rotto_competenza_inesistente_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/competenze_richieste/0 "\"PEDANE\""
            PROBLEMI "K-CTR-010|servizi.json|/servizi/3/competenze_richieste/0"
            CONTIENE "Il codice PEDANE non esiste tra le competenze dell'azienda ALFA" NON_CONTIENE "Problemi sui dati particolari"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_rotto(rotto_impostazioni_azienda_ripetute FORMATO testo MODIFICA IMPOSTA aziende.json /aziende/1/azienda "\"ALFA\""
            PROBLEMI "K-CTR-009|aziende.json|/aziende/1")
kzero_rotto(rotto_distrazione_rovesciata FORMATO testo
            MODIFICA IMPOSTA mezzi.json /mezzi/4/autorizzazioni_uso
                     "[{\"uso\": \"NCC\", \"ente\": \"Provincia\", \"riferimento\": \"n. 1\", \"dal\": \"2027-02-28\", \"al\": \"2026-03-01\"}]"
            PROBLEMI "K-CTR-012|mezzi.json|/mezzi/4/autorizzazioni_uso/0")
# K-008: persone, assenze, fermi.
kzero_rotto(rotto_persona_doppia FORMATO testo MODIFICA IMPOSTA persone.json /persone/1/codice "\"P-A\""
            PROBLEMI "K-CTR-009|persone.json|/persone/1")
kzero_rotto(rotto_abilitazione_della_persona_inesistente FORMATO testo
            MODIFICA IMPOSTA persone.json /persone/0/abilitazioni/1/tipo "\"D2\""
            PROBLEMI "K-CTR-010|persone.json|/persone/0"
            CONTIENE "Il codice scritto in un dato personale (riservato) non esiste tra le abilitazioni delle norme N-IT"
            NON_CONTIENE "D2" "Rossi Mario")
kzero_rotto(rotto_tipo_di_assenza_inesistente FORMATO json MODIFICA IMPOSTA assenze.json /assenze/0/tipo "\"MALATTIA\""
            PROBLEMI "K-CTR-010|persone.json|/persone/0" NON_CONTIENE "MALATTIA" "assenze")
kzero_prova(rotto_tipo_di_assenza_inesistente_dati_personali USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA assenze.json /assenze/0/tipo "\"MALATTIA\""
            PROBLEMI "K-CTR-010|assenze.json|/assenze/0/tipo" CONTIENE "MALATTIA"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --formato json)
kzero_rotto(rotto_tipo_di_fermo_inesistente FORMATO testo MODIFICA IMPOSTA fermi.json /fermi/0/tipo "\"OFFICINA\""
            PROBLEMI "K-CTR-010|fermi.json|/fermi/0/tipo" CONTIENE "Il codice OFFICINA non esiste tra i tipi di fermo dell'azienda ALFA")
kzero_rotto(rotto_assenza_rovesciata FORMATO testo MODIFICA IMPOSTA assenze.json /assenze/0/al "\"2026-10-21\""
            # Dal K-011 i giorni del 21 e del 22 ottobre compaiono negli avvisi degli orari di P-C (i giorni del piano, non
            # dell'assenza): si controlla che le date dell'assenza non compaiano nel messaggio dell'errore.
            PROBLEMI "K-CTR-012|persone.json|/persone/0"
            NON_CONTIENE "finisce (2026-10-21)" "cominciare (2026-10-2" "assenze")
# Caso reale: "16.08" scritto tra 12.05 e 12.19.
kzero_rotto(rotto_orario_indietro FORMATO testo MODIFICA IMPOSTA corse.json /corse/3/passaggi/2/orario "\"16:08\""
            PROBLEMI "K-CTR-017|corse.json|/corse/3/passaggi/2"
            CONTIENE "l'orario 16:08 non sta tra quello del passaggio precedente (12:05) e quello del successivo (12:19)")
kzero_rotto(rotto_orario_indietro_json FORMATO json MODIFICA IMPOSTA corse.json /corse/3/passaggi/2/orario "\"16:08\""
            PROBLEMI "K-CTR-017|corse.json|/corse/3/passaggi/2")
kzero_rotto(rotto_fermata_ambigua_nome FORMATO testo MODIFICA IMPOSTA luoghi.json /luoghi/4/nome "\"Pradello - piazza\""
            PROBLEMI "K-CTR-018|luoghi.json|/luoghi/4" CONTIENE "\"PRADELLO PIAZZA\"")
kzero_rotto(rotto_fermata_ambigua_codice_esterno FORMATO testo
            MODIFICA IMPOSTA luoghi.json /luoghi/9/codici_esterni/0/codice "\"5101\""
            PROBLEMI "K-CTR-018|luoghi.json|/luoghi/9")
kzero_rotto(rotto_solo_numeri_con_dati_personali FORMATO testo MODIFICA IMPOSTA pacchetto.json /livello "\"solo_numeri\""
            PROBLEMI "K-CTR-019|luoghi.json|/luoghi_privati/0" "K-CTR-019|servizi.json|/servizi/3/domanda/gruppi/0/passeggeri/0"
            NON_CONTIENE ${DATI_PERSONALI})
kzero_rotto(rotto_a_bordo_sotto_zero FORMATO testo MODIFICA IMPOSTA corse.json /corse/0/passaggi/3/persone/0/scendono 17
            PROBLEMI "K-CTR-020|corse.json|/corse/0/passaggi/3")
kzero_rotto(rotto_attesa_fuori_regolamento FORMATO testo
            MODIFICA IMPOSTA scuole.json /scuole/0/orari/0/attesa_concordata/prima_minuti 30
            PROBLEMI "K-CTR-021|scuole.json|/scuole/0/orari/0/attesa_concordata")
kzero_rotto(rotto_mezzo_massimo_sotto_il_minimo FORMATO testo
            MODIFICA IMPOSTA contratti.json /contratti/2/regole/posti_massimi 20
            PROBLEMI "K-CTR-022|contratti.json|/contratti/2/regole")
# --- Lettura blindata (K-009) ------------------------------------------------------------
# Si legge solo un file normale dentro la cartella del pacchetto, mai piu' di 256 MB; una cartella con il nome di un
# file del pacchetto e' un errore proprio. Nessun errore a catena: il file c'e' ma non si usa, e i controlli sul
# contenuto non partono. TIMEOUT: se il programma restasse in attesa (una pipe, /dev/zero), la prova fallisce subito.
kzero_rotto(rotto_cartella_al_posto_del_file FORMATO testo MODIFICA CARTELLA persone.json
            PROBLEMI "K-CTR-090|persone.json" CONTIENE "Controlli sul contenuto non eseguiti" " 1 errore, 0 avvisi."
            NON_CONTIENE "K-CTR-010" "K-CTR-008")
if(NOT WIN32)
  kzero_rotto(rotto_pipe_al_posto_del_file FORMATO testo MODIFICA PIPE persone.json
              PROBLEMI "K-CTR-088|persone.json" CONTIENE "Controlli sul contenuto non eseguiti" NON_CONTIENE "K-CTR-010")
  kzero_rotto(rotto_collegamento_a_dev_zero FORMATO json MODIFICA COLLEGA persone.json /dev/zero
              PROBLEMI "K-CTR-089|persone.json" CONTIENE "\"errori\": 1,")
  kzero_rotto(rotto_collegamento_fuori_dalla_cartella FORMATO testo MODIFICA COLLEGA persone.json @FUORI@
              PROBLEMI "K-CTR-089|persone.json" NON_CONTIENE "K-CTR-010")
  kzero_rotto(rotto_collegamento_che_non_porta_a_nulla FORMATO testo MODIFICA COLLEGA persone.json archivio/non-c-e.json
              PROBLEMI "K-CTR-002|persone.json" CONTIENE "non porta a nessun file")
  # Un collegamento a un file normale dentro la cartella si segue: il pacchetto e' quello del demo (piu' l'avviso
  # sulla sottocartella "archivio", che non fa parte del formato).
  kzero_prova(collegamento_dentro_la_cartella USCITA 0 FORMATO testo BASE ${KZERO_DEMO} MODIFICA COLLEGA persone.json @DENTRO@
              PROBLEMI "K-CTR-008|archivio" CONTIENE " 0 errori, 33 avvisi."
              ARGOMENTI controlla @PACCHETTO@)
  kzero_prova(giornata_con_una_pipe USCITA 1 FORMATO testo ERRORE K-ERR-018 BASE ${KZERO_DEMO} MODIFICA PIPE turni.json
              ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22)
  # Un file di 256 MB e un byte (zeri "sparsi": non occupano il disco): non si legge, nemmeno in parte.
  kzero_rotto(rotto_file_troppo_grande FORMATO testo MODIFICA ALLUNGA persone.json 268435457
              PROBLEMI "K-CTR-053|persone.json" CONTIENE "piu' grande di 256 MB" NON_CONTIENE "K-CTR-048" "K-CTR-003")
  foreach(prova rotto_file_troppo_grande rotto_pipe_al_posto_del_file rotto_collegamento_a_dev_zero rotto_collegamento_fuori_dalla_cartella
                rotto_collegamento_che_non_porta_a_nulla collegamento_dentro_la_cartella giornata_con_una_pipe)
    set_tests_properties(programma.${prova} PROPERTIES TIMEOUT 60)
  endforeach()
endif()

# --- kzero giornata (K-008) ----------------------------------------------------------
# Le tre giornate chieste dal mandato, confrontate con le uscite attese: una persona e un mezzo in un giovedi' (il
# giorno della sostituzione di P-A) e una persona in un giorno festivo (orario festivo della linea di Beta).
set(DATI_PERSONE "Verdi Carlo" "Rossi Mario" "Bianco Anna" "Russo Elena" "Galli Sara" "Via del Mulino" "FORMAZIONE" "FERIE")
set(GIORNATA_DEMO giornata ${KZERO_DEMO})
foreach(caso "persona_giovedi;--data;2026-10-22;--persona;P-C" "mezzo_giovedi;--data;2026-10-22;--mezzo;ALFA-05"
             "persona_festivo;--data;2026-12-08;--persona;P-B3")
  list(POP_FRONT caso nome_caso)
  kzero_prova(giornata_${nome_caso} USCITA 0 FORMATO testo ATTESO ${CMAKE_CURRENT_SOURCE_DIR}/attesi/giornata_${nome_caso}.txt
              NON_CONTIENE ${DATI_PERSONE} ${DATI_PERSONALI} "PEDANA" "tipo disabili"
              ARGOMENTI ${GIORNATA_DEMO} ${caso})
  kzero_prova(giornata_${nome_caso}_json USCITA 0 FORMATO json SCHEMA giornata
              NON_CONTIENE ${DATI_PERSONE} ${DATI_PERSONALI} ${DATI_PARTICOLARI} "PEDANA"
              ARGOMENTI ${GIORNATA_DEMO} ${caso} --formato json)
endforeach()
# K-017: per il titolare (e il pacchetto in chiaro) la giornata del 2027-07-07 resta quella di prima del K-017 (uscite attese
# prese dal programma del K-016): 1 turno scoperto (T-SECONDO), nessuno senza mezzo, 5 mezzi.
kzero_prova(giornata_tutti_2027_07_07 USCITA 0 FORMATO testo ATTESO ${CMAKE_CURRENT_SOURCE_DIR}/attesi/giornata_tutti_2027-07-07.txt
            ARGOMENTI ${GIORNATA_DEMO} --data 2027-07-07)
kzero_prova(giornata_tutti_2027_07_07_dati_particolari USCITA 0 FORMATO testo
            ATTESO ${CMAKE_CURRENT_SOURCE_DIR}/attesi/giornata_tutti_2027-07-07_dati_particolari.txt
            ARGOMENTI ${GIORNATA_DEMO} --data 2027-07-07 --includi-dati-particolari)
# Tutti i turni di un giorno di scuola: di base senza nomi e senza dati sulla salute; con i due parametri si vedono.
kzero_prova(giornata_tutti USCITA 0 FORMATO testo
            CONTIENE "Tutti i turni del giorno" "T-B-ACCOMP" "A bordo del mezzo: BETA-01" "Totali: 13 turni (nessuno scoperto"
            NON_CONTIENE ${DATI_PERSONE} ${DATI_PERSONALI} "PEDANA" "tipo disabili"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22)
kzero_prova(giornata_tutti_i_dati USCITA 0 FORMATO testo
            CONTIENE "Persona: P-C Verdi Carlo" "Competenze richieste: PEDANA" "tipo disabili"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --includi-dati-personali --includi-dati-particolari)
kzero_prova(giornata_tutti_i_dati_json USCITA 0 FORMATO json SCHEMA giornata
            CONTIENE "\"dati_personali_inclusi\": true" "\"dati_particolari_inclusi\": true" "Verdi Carlo" "PEDANA"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --includi-dati-personali --includi-dati-particolari --formato json)
kzero_prova(giornata_demo_numeri USCITA 0 FORMATO json SCHEMA giornata CONTIENE "\"livello\": \"solo_numeri\""
            ARGOMENTI giornata ${PROJECT_SOURCE_DIR}/esempi/demo-numeri --data 2026-10-22 --formato json)

# Case dei passeggeri e luoghi sensibili (K-010, regola nuova). Con i dati personali e senza quelli particolari, la casa
# di chi va al centro diurno (L-CENTRO, luogo sensibile del demo) resta un codice in ogni vista e in ogni corsa; il centro
# si vede sempre (corse, attivita', inizio e fine), mai "riservato" al posto di un luogo. In testo e in JSON.
kzero_prova(giornata_mezzo_casa_e_centro USCITA 0 FORMATO testo
            ATTESO ${CMAKE_CURRENT_SOURCE_DIR}/attesi/giornata_mezzo_dati_personali.txt
            CONTIENE "07:52  PP-01  salgono 1" "08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3"
                     "Trasferimento a vuoto (VUOTO), da L-CENTRO (Valfonda, Centro diurno Il Faro) a L-RIMESSA-ALFA"
            NON_CONTIENE ${DATI_PERSONALI_LEGATI} "riservato  " "da riservato"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --mezzo ALFA-03 --includi-dati-personali)
foreach(caso "mezzo;--mezzo;ALFA-03" "persona;--persona;P-C" "tutti")
  list(POP_FRONT caso vista)
  kzero_prova(giornata_${vista}_casa_e_centro_testo USCITA 0 FORMATO testo
              CONTIENE "PP-01  salgono 1" "08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3"
                       "da L-CENTRO (Valfonda, Centro diurno Il Faro) a L-RIMESSA-ALFA"
              NON_CONTIENE ${DATI_PERSONALI_LEGATI} "riservato  " "da riservato"
              ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 ${caso} --includi-dati-personali)
  kzero_prova(giornata_${vista}_casa_e_centro_json USCITA 0 FORMATO json SCHEMA giornata
              CONTIENE "\"luogo\": \"PP-01\"" "\"luogo\": \"L-CENTRO\"" "Valfonda, Centro diurno Il Faro"
              NON_CONTIENE ${DATI_PERSONALI_LEGATI} "\"luogo\": \"riservato\"" "\"codice\": \"riservato\""
              ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 ${caso} --includi-dati-personali --formato json)
  # Con i dati particolari si vede anche la casa; di base la casa e' un codice e il centro si vede.
  kzero_prova(giornata_${vista}_casa_e_centro_tutti_i_dati USCITA 0 FORMATO testo
              CONTIENE "PP-01  Casa Bianchi" "08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3"
                       "da L-CENTRO (Valfonda, Centro diurno Il Faro) a L-RIMESSA-ALFA"
              ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 ${caso} --includi-dati-personali --includi-dati-particolari)
  kzero_prova(giornata_${vista}_casa_e_centro_di_base_json USCITA 0 FORMATO json SCHEMA giornata
              CONTIENE "\"luogo\": \"L-CENTRO\"" "\"luogo\": \"PP-01\"" NON_CONTIENE "Casa Bianchi"
              ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 ${caso} --formato json)
endforeach()
# L'auto elettrica porta Neri al trasbordo per il centro: la sua casa resta un codice anche se questa corsa non arriva
# al centro (con la regola del K-009 si leggeva "Casa Neri"). Il garage presso la casa di un autista si vede.
kzero_prova(giornata_casa_legata_su_una_corsa_senza_centro USCITA 0 FORMATO testo
            CONTIENE "08:05  PP-03  salgono 1" "08:25  L-TRASB-PONTE  Ponte di Sorgenta, piazzale  consegna il trasbordo T-01"
                     "Comincia a PR-01 (Garage presso l'abitazione di un autista)"
            NON_CONTIENE "Casa Neri" "riservato  "
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --mezzo ALFA-04 --includi-dati-personali)
# Un luogo segnato sensibile si vede sempre (qui la rimessa, solo in questa prova): non lega nessuno, perche' nessun
# passeggero ci va.
kzero_prova(giornata_inizio_e_fine_in_un_luogo_sensibile USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA luoghi.json /luoghi/0/sensibile true
            CONTIENE "presa servizio a L-RIMESSA-ALFA" "Comincia a L-RIMESSA-ALFA" "07:40  L-RIMESSA-ALFA"
            NON_CONTIENE "a riservato" "riservato  " "Casa Bianchi"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --persona P-C --includi-dati-personali)
kzero_prova(giornata_inizio_e_fine_in_un_luogo_sensibile_json USCITA 0 FORMATO json SCHEMA giornata BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA luoghi.json /luoghi/0/sensibile true
            CONTIENE "\"codice\": \"L-RIMESSA-ALFA\"" NON_CONTIENE "\"codice\": \"riservato\"" "\"luogo\": \"riservato\"" "Casa Bianchi"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --persona P-C --includi-dati-personali --formato json)
# Un luogo sensibile in una giornata senza case di passeggeri si vede (la scuola media, segnata sensibile solo qui).
kzero_prova(giornata_luogo_sensibile_senza_case USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA luoghi.json /luoghi/11/sensibile true
            CONTIENE "Persona P-F" "L-MEDIE  Valfonda, Scuola media  scendono 8" NON_CONTIENE "riservato  " "PP-0"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --persona P-F --includi-dati-personali)
# Principio del punto 12: un fatto con le date su un turno ricorrente e' un avviso in kzero controlla, e in kzero
# giornata quel giorno il turno e' scoperto o senza mezzo, con il motivo. Lo stesso fatto su un'assegnazione del
# singolo giorno e' un errore: kzero giornata non mostra nulla.
kzero_prova(avviso_assenza_senza_sostituzione USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/3
            PROBLEMI "K-CTR-078|persone.json|/persone/0" CONTIENE " 0 errori, 31 avvisi." NON_CONTIENE "assenze.json"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(giornata_assenza_senza_sostituzione USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/3
            CONTIENE "Persona: nessuna - TURNO SCOPERTO: la persona prevista P-A non puo' farlo"
                     " il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare" " --includi-dati-particolari). Rimedio: un'assegnazione del singolo giorno."
                     "Prevista: P-A, rotazione ROT-ALFA, passo 11"
            NON_CONTIENE "FERIE" "assente"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --persona P-A)
# K-014: con i dati personali ma senza quelli particolari il motivo resta riservato; con tutti e due si vede.
kzero_prova(giornata_assenza_senza_sostituzione_dati_personali USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/3
            CONTIENE "Persona: nessuna - TURNO SCOPERTO: la persona prevista P-A (Rossi Mario) non puo' farlo" " il motivo e' riservato"
            NON_CONTIENE "e' assente"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --persona P-A --includi-dati-personali)
kzero_prova(giornata_assenza_senza_sostituzione_tutti_i_dati USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/3
            CONTIENE "Persona: nessuna - TURNO SCOPERTO: la persona prevista P-A (Rossi Mario) e' assente (FERIE)."
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --persona P-A --includi-dati-personali --includi-dati-particolari)
# K-014: senza i dati particolari anche il fermo (una causa che non dipende dal tipo di servizio) ha il testo senza il motivo e
# la posizione del mezzo previsto: un testo a parte solo per le cause del tipo direbbe proprio quello. Con il parametro si vede.
kzero_prova(avviso_fermo_senza_sostituzione USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/0
            PROBLEMI "K-CTR-079|mezzi.json|/mezzi/0" CONTIENE " 0 errori, 33 avvisi."
                     "Avviso K-CTR-079 (mezzi.json, /mezzi/0" " il punto preciso con --includi-dati-particolari): Il turno T-SCUOLA-1 (Scuola 1) e' senza mezzo il 2026-10-19: il mezzo previsto ALFA-01 (AA 101 AA) non puo' farlo"
                     " il motivo e' riservato"
            NON_CONTIENE "fermi.json" "REVISIONE" "in fermo"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(avviso_fermo_senza_sostituzione_dati_particolari USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/0
            PROBLEMI "K-CTR-079|fermi.json|/fermi/0" CONTIENE "e' in fermo (REVISIONE)"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_prova(giornata_fermo_senza_sostituzione USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/0
            CONTIENE "Mezzo: nessuno - TURNO SENZA MEZZO: il mezzo previsto ALFA-01 (AA 101 AA) non puo' farlo"
                     " il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare" " --includi-dati-particolari). Rimedio: un'assegnazione del singolo giorno con un altro mezzo."
            NON_CONTIENE "in fermo"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-19 --mezzo ALFA-01)
kzero_prova(giornata_fermo_senza_sostituzione_dati_particolari USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA TOGLI assegnazioni.json /assegnazioni/0
            CONTIENE "Mezzo: nessuno - TURNO SENZA MEZZO: il mezzo ALFA-01 (AA 101 AA) e' in fermo (REVISIONE)."
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-19 --mezzo ALFA-01 --includi-dati-particolari)
kzero_rotto(rotto_assegnazione_su_persona_assente FORMATO testo MODIFICA IMPOSTA assegnazioni.json /assegnazioni/2/persona "\"P-A\""
            PROBLEMI "K-CTR-067|assegnazioni.json|/assegnazioni/2" NON_CONTIENE "FERIE")
kzero_prova(giornata_pacchetto_con_errori USCITA 1 FORMATO testo ERRORE K-ERR-018 BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA assegnazioni.json /assegnazioni/2/persona "\"P-A\""
            CONTIENE "Il pacchetto ha 1 errore nei dati" "kzero controlla"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22)
kzero_prova(giornata_pacchetto_con_errori_json USCITA 1 FORMATO json SCHEMA errore ERRORE K-ERR-018 BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA assegnazioni.json /assegnazioni/2/persona "\"P-A\""
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --formato json)
# Errori dei parametri e della data.
kzero_prova(giornata_senza_data USCITA 2 FORMATO testo ERRORE K-ERR-013 CONTIENE "Manca il parametro --data"
            ARGOMENTI ${GIORNATA_DEMO})
kzero_prova(giornata_senza_data_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-013 ARGOMENTI ${GIORNATA_DEMO} --formato json)
kzero_prova(giornata_data_senza_valore USCITA 2 FORMATO testo ERRORE K-ERR-005 ARGOMENTI ${GIORNATA_DEMO} --data)
kzero_prova(giornata_data_inesistente USCITA 2 FORMATO testo ERRORE K-ERR-014 CONTIENE "'2026-02-30'"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-02-30)
kzero_prova(giornata_data_scritta_male USCITA 2 FORMATO testo ERRORE K-ERR-014 ARGOMENTI ${GIORNATA_DEMO} --data 22/10/2026)
kzero_prova(giornata_codice_scritto_male USCITA 2 FORMATO testo ERRORE K-ERR-014
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --persona "P A")
# Un valore troppo lungo si ricopia accorciato; un byte che non e' UTF-8 non rompe il JSON dell'errore.
kzero_prova(giornata_codice_troppo_lungo USCITA 2 FORMATO testo ERRORE K-ERR-014
            CONTIENE "'PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP...'"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22
                      --persona PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP)
kzero_prova(giornata_codice_non_utf8_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-014
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --persona P@FF@ --formato json)
kzero_prova(giornata_persona_e_mezzo USCITA 2 FORMATO testo ERRORE K-ERR-015
            CONTIENE "I parametri --mezzo e --persona non si possono scrivere insieme"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --persona P-C --mezzo ALFA-05)
kzero_prova(giornata_data_fuori_periodo USCITA 2 FORMATO testo ERRORE K-ERR-016 CONTIENE "(dal 2026-09-01 al 2027-08-31)"
            ARGOMENTI ${GIORNATA_DEMO} --data 2027-09-01)
kzero_prova(giornata_data_fuori_periodo_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-016
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-08-31 --formato json)
kzero_prova(giornata_persona_inesistente USCITA 2 FORMATO testo ERRORE K-ERR-017
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --persona P-ZZ)
kzero_prova(giornata_mezzo_inesistente USCITA 2 FORMATO testo ERRORE K-ERR-017
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-10-22 --mezzo ALFA-99)
kzero_prova(giornata_cartella_inesistente USCITA 1 FORMATO testo ERRORE K-ERR-012
            ARGOMENTI giornata ${CMAKE_CURRENT_BINARY_DIR}/cartella-che-non-esiste --data 2026-10-22)

# --- Orari di lavoro (K-011): kzero ore ---------------------------------------------------------------------------
set(ORE_K011 ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k011-orari)
# Dati personali degli orari: il rapporto, il contratto collettivo, le ore del contratto, le leggi che valgono per il
# rapporto (es. la L. 138, il regime del lavoro a chiamata, il contratto collettivo inventato) e i nomi delle persone.
set(DATI_PERSONALI_ORE "Rossi Mario" "Verdi Carlo" "rapporto dipendente" "rapporto titolare" "previste 39 ore"
    "ESEMPIO-01" "R-CHIAMATA" "\"dipendente_tempo_pieno\"" "\"titolare\"")
# La L. 138 vale per il rapporto: negli orari di una persona e' riservata (in kzero controlla si vede solo dove parla
# dell'azienda, es. la chiave del rientro K-CTR-105).
set(DATI_PERSONALI_ORE_PERSONA ${DATI_PERSONALI_ORE} "R-L138")
# La settimana della gita di P-A: il Reg. 561/2006 vale per la gita della domenica e, per estensione, tutta la settimana
# (INL 61/2021); il riposo settimanale dopo la gita arriva oltre i 6 periodi di 24 ore se il 561 vale per i servizi
# scolastici (da confermare: un avviso). Di base il rapporto, il contratto, le ore e la L. 138 sono riservati.
# K-013: senza i dati particolari i regimi che dipendono dal tipo di servizio (nel demo R-L138, R-561, R-234) sono riservati
# tutti, con una riga fissa per la persona: niente righe dei regimi, estensione, lavoro contato, tipo dei riposi, problemi
# (K-CTR-118 si conta soltanto). Restano i regimi senza condizioni sul tipo (ESEMPIO-01, R-CHIAMATA: riservati per il
# rapporto), i tempi, i rientri.
kzero_prova(ore_settimana_della_gita USCITA 0 FORMATO testo
            CONTIENE "Orari di lavoro dal 2026-11-09 al 2026-11-15 - pacchetto DEMO-2026"
                     "Persona P-A, azienda ALFA, rapporto riservato, contratto collettivo riservato, ore previste riservate"
                     "Regimi che dipendono dal tipo di servizio delle corse: riservati, anche quando l'azienda li segue per scelta, con il lavoro che contano, il lavoro per il contratto, i riposi e i problemi (dato particolare; --includi-dati-particolari)."
                     "domenica 2026-11-15: T-GITA (autista, giorno), dalle 07:40 alle 17:55"
                     "2 regimi riservati: dipendono dal rapporto o dal contratto collettivo della persona (--includi-dati-personali)."
                     "Lavoro: riservato; per il contratto riservato."
                     "Rientro tra C-LIN-545 e C-LIN-549: fermo 2 ore e 13 minuti a L-RIMESSA-ALFA"
                     "Settimana dal lunedi' 2026-11-09: guida 11 ore e 2 minuti"
            NON_CONTIENE ${DATI_PERSONALI_ORE_PERSONA} ${DATI_PERSONALI} ${DATI_PARTICOLARI} "regolare\"" "R-561" "R-234" "R-L138"
                         "estensione" "K-CTR-118" "Non valgono"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-11-09 --al 2026-11-15 --persona P-A)
kzero_prova(ore_settimana_della_gita_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"schema\": \"ore\"" "\"rapporto\": \"riservato\"" "\"codice\": \"riservato\""
                     "\"regimi_dal_tipo_di_servizio\": {\n        \"esito\": \"riservato\",\n        \"lavoro_per_il_contratto\": true\n      }"
                     "\"lavoro_contratto_minuti\": \"riservato\""
            NON_CONTIENE ${DATI_PERSONALI_ORE_PERSONA} ${DATI_PERSONALI} ${DATI_PARTICOLARI} "\"tipo\": \"settimana\"" "R-561"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-11-09 --al 2026-11-15 --persona P-A --formato json)
kzero_prova(ore_settimana_della_gita_dati_particolari USCITA 0 FORMATO testo
            CONTIENE "Regime R-561 per guida e riposi: vale con certezza per tutte le corse."
                     "vale con certezza da lunedi' 2026-11-09 a domenica 2026-11-15 per guida, riposi (estensione alla settimana, per una corsa del 2026-11-15)"
                     "4 regimi riservati: dipendono dal rapporto o dal contratto collettivo della persona (--includi-dati-personali)."
                     "Rientro tra C-LIN-545 e C-LIN-549: fermo 2 ore e 13 minuti a L-RIMESSA-ALFA" "Avviso K-CTR-118"
            NON_CONTIENE ${DATI_PERSONALI_ORE_PERSONA} ${DATI_PERSONALI} "Regimi che dipendono dal tipo" "regolare\""
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-11-09 --al 2026-11-15 --persona P-A --includi-dati-particolari)
kzero_prova(ore_settimana_della_gita_dati_personali USCITA 0 FORMATO testo
            CONTIENE "Persona P-A (Rossi Mario), azienda ALFA, rapporto dipendente tempo pieno, contratto collettivo ESEMPIO-01, ore previste 39 ore a settimana"
                     "Regime ESEMPIO-01 per " "per il contratto riservato (previste 39 ore)" "Regimi che dipendono dal tipo di servizio delle corse: riservati, anche quando l'azienda li segue per scelta, con il lavoro che contano, il lavoro per il contratto, i riposi e i problemi (dato particolare; --includi-dati-particolari)."
            NON_CONTIENE ${DATI_PARTICOLARI} "regimi riservati" "Regime R-L138" "R-L138 lavoro effettivo" "differenza"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-11-09 --al 2026-11-15 --persona P-A --includi-dati-personali)
kzero_prova(ore_settimana_della_gita_tutti_i_dati USCITA 0 FORMATO testo
            CONTIENE "Regime R-L138 per " "(previste 39 ore, differenza -" "R-L138 lavoro effettivo"
            NON_CONTIENE "regimi riservati" "Regimi che dipendono dal tipo" "riservat"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-11-09 --al 2026-11-15 --persona P-A --includi-dati-personali --includi-dati-particolari)
kzero_prova(ore_settimana_della_gita_tutti_i_dati_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"scolastico\"" "\"dati_particolari_inclusi\": true" "\"rapporto\": \"dipendente_tempo_pieno\""
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-11-09 --al 2026-11-15 --persona P-A --includi-dati-personali
                      --includi-dati-particolari --formato json)
# Un giorno: il titolare P-C che sostituisce dopo la reperibilita' della notte; P-A con i due rientri giustificati.
kzero_prova(ore_giorno_dopo_la_reperibilita USCITA 0 FORMATO testo
            CONTIENE "giovedi' 2026-10-22: T-VAL-3 (autista, giorno), T-SECONDO (autista, giorno), dalle 07:25 alle 20:30"
                     "Riposo prima: 55 minuti dal 2026-10-22 06:30" "dopo la reperibilita', che qui non conta come riposo"
                     "Corse con il mezzo ALFA-03 (13 persone): C-VAL-3 (25,8 km); con il mezzo ALFA-05 (56 persone)"
                     "Rientro tra C-VAL-3 e C-LIN-549: fermo 7 ore e 45 minuti a L-RIMESSA-ALFA"
            NON_CONTIENE ${DATI_PERSONALI_ORE_PERSONA} ${DATI_PERSONALI} ${DATI_PARTICOLARI} "servizio disabili"
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-22 --persona P-C)
kzero_prova(ore_giorno_rientri_giustificati USCITA 0 FORMATO testo
            CONTIENE "martedi' 2026-10-20: T-PRIMO (autista, rotazione), dalle 07:15 alle 17:15 (ampiezza 10 ore)"
                     "Rientro tra C-LIN-537 e C-RM-1: fermo 2 ore e 34 minuti a L-RIMESSA-ALFA"
                     "27 minuti di guida a vuoto in piu' (il luogo dopo e' lo stesso), con il fattore 2 ne servono almeno 54 minuti; fermo minimo 30 minuti; 12,8 km: giustificato."
                     # K-013: senza i dati particolari i problemi che li rivelano non si elencano: mai "nessuno".
                     "Problemi degli orari: nessuno da mostrare in questo periodo; quelli che rivelano un dato particolare non si elencano (--includi-dati-particolari)."
            NON_CONTIENE "nessuno in questo periodo."
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-20 --persona P-A)
# Tutte le persone di un giorno, con la media (solo da vedere); il pacchetto "solo numeri".
kzero_prova(ore_tutti USCITA 0 FORMATO testo CONTIENE "Persona P-C," "Persona P-B1," "Media tra le "
            NON_CONTIENE ${DATI_PERSONALI_ORE_PERSONA} ${DATI_PERSONALI} ${DATI_PARTICOLARI}
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-22)
kzero_prova(ore_tutti_json USCITA 0 FORMATO json SCHEMA ore CONTIENE "\"media_tra_le_persone\": {" "\"persona\": null"
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-22 --formato json)
kzero_prova(ore_demo_numeri USCITA 0 FORMATO json SCHEMA ore CONTIENE "\"livello\": \"solo_numeri\""
            ARGOMENTI ore ${PROJECT_SOURCE_DIR}/esempi/demo-numeri --dal 2026-11-09 --al 2026-11-15 --formato json)
# Una persona che nel periodo non lavora: si mostra lo stesso, senza giornate.
kzero_prova(ore_persona_senza_turni USCITA 0 FORMATO testo
            CONTIENE "Persona P-A, azienda ALFA" "Nessuna giornata di lavoro nel periodo." "Totali del periodo: nessuna giornata"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-05 --persona P-A)
# Errori dei parametri: il periodo manca, e' a meta', e' rovesciato, ha --data insieme a --dal; date fuori dal periodo del
# pacchetto; persona che non c'e'; pacchetto con errori nei dati (K-ERR-018).
kzero_prova(ore_senza_periodo USCITA 2 FORMATO testo ERRORE K-ERR-040 CONTIENE "Manca il giorno o il periodo da mostrare"
            ARGOMENTI ore ${KZERO_DEMO})
kzero_prova(ore_senza_periodo_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-040 ARGOMENTI ore ${KZERO_DEMO} --formato json)
kzero_prova(ore_periodo_a_meta USCITA 2 FORMATO testo ERRORE K-ERR-040 CONTIENE "manca --al"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-10-19)
kzero_prova(ore_periodo_a_meta_dal USCITA 2 FORMATO testo ERRORE K-ERR-040 CONTIENE "manca --dal"
            ARGOMENTI ore ${KZERO_DEMO} --al 2026-10-25)
kzero_prova(ore_periodo_rovesciato USCITA 2 FORMATO testo ERRORE K-ERR-039
            CONTIENE "Il periodo finisce (--al 2026-10-19) prima di cominciare (--dal 2026-10-25)"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-10-25 --al 2026-10-19)
kzero_prova(ore_periodo_rovesciato_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-039
            ARGOMENTI ore ${KZERO_DEMO} --dal 2026-10-25 --al 2026-10-19 --formato json)
kzero_prova(ore_data_e_periodo USCITA 2 FORMATO testo ERRORE K-ERR-015
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-22 --dal 2026-10-19 --al 2026-10-25)
kzero_prova(ore_data_scritta_male USCITA 2 FORMATO testo ERRORE K-ERR-014 ARGOMENTI ore ${KZERO_DEMO} --dal 19/10/2026 --al 2026-10-25)
kzero_prova(ore_data_fuori_periodo USCITA 2 FORMATO testo ERRORE K-ERR-016 CONTIENE "La data 2027-09-01" "(dal 2026-09-01 al 2027-08-31)"
            ARGOMENTI ore ${KZERO_DEMO} --dal 2027-08-25 --al 2027-09-01)
kzero_prova(ore_data_fuori_periodo_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-016
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-08-31 --formato json)
kzero_prova(ore_persona_inesistente USCITA 2 FORMATO testo ERRORE K-ERR-017 CONTIENE "La persona P-ZZZ non c'e'"
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-22 --persona P-ZZZ)
kzero_prova(ore_pacchetto_con_errori USCITA 1 FORMATO testo ERRORE K-ERR-018 BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA persone.json /persone/0/azienda "\"ZETA\"" CONTIENE "nei dati: gli orari non si mostrano"
            ARGOMENTI ore @PACCHETTO@ --data 2026-10-22)
kzero_prova(ore_cartella_inesistente USCITA 1 FORMATO testo ERRORE K-ERR-012
            ARGOMENTI ore ${CMAKE_CURRENT_BINARY_DIR}/cartella-che-non-esiste --data 2026-10-22)
# Gli errori del piano (le regole sugli orari) non bloccano kzero ore ne' kzero giornata: servono proprio a correggerli.
kzero_prova(ore_errori_del_piano_non_bloccano USCITA 0 FORMATO testo
            CONTIENE "Controllo del pacchetto: 11 errori (11 del piano degli orari, che non bloccano), 186 avvisi"
                     "Errore K-CTR-110: La persona P-L138 supera una regola sugli orari (dati personali: riservati), il 2026-11-05."
            ARGOMENTI ore ${ORE_K011} --dal 2026-11-05 --al 2026-11-06 --persona P-L138 --includi-dati-particolari)
kzero_prova(giornata_errori_del_piano_non_bloccano USCITA 0 FORMATO testo
            CONTIENE "11 errori (11 del piano degli orari, che non bloccano)" "T-L138-GIO"
            ARGOMENTI giornata ${ORE_K011} --data 2026-11-05)
kzero_prova(giornata_errori_del_piano_non_bloccano_json USCITA 0 FORMATO json SCHEMA giornata CONTIENE "\"errori_del_piano\": 11"
            ARGOMENTI giornata ${ORE_K011} --data 2026-11-05 --formato json)
# Il pacchetto di prova degli orari (dati inventati): un problema per ogni tipo di regola e di controllo nuovo.
# K-013: di base i problemi dei regimi che dipendono dal tipo di servizio (R-L138, R-561, R-234) e del lavoro che contano (il
# contratto) si contano soltanto; si vedono quelli degli altri regimi (ESEMPIO-01, R-CHIAMATA), delle scelte che non contano il
# lavoro, dei rientri, della forzatura (sempre visibile). Con --includi-dati-particolari si vedono tutti.
kzero_prova(controlla_orari USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "11 errori (11 del piano degli orari), 186 avvisi."
                     "Problemi sui dati particolari (salute), non elencati uno per uno: 8 errori e 27 avvisi."
            PROBLEMI "K-CTR-102|corse.json|/corse/34" "K-CTR-105|aziende.json|/aziende/0/rientro" "K-CTR-109|persone.json|/persone/19"
                     "K-CTR-110|persone.json|/persone/20" "K-CTR-111|persone.json|/persone/19" "K-CTR-122|persone.json|/persone/13"
                     "K-CTR-123|persone.json|/persone/21" "K-CTR-124|persone.json|/persone/12"
                     "K-CTR-129|aziende.json|/aziende/0/modo_corse/corse/0/forzatura"
                     "K-CTR-129|aziende.json|/aziende/0/modo_corse/servizi/1/forzatura"
            NON_CONTIENE ${DATI_PERSONALI_ORE} "Linea Lunga" "Esempi Pausa" "K-CTR-104" "K-CTR-108" "K-CTR-112" "K-CTR-113" "K-CTR-114"
                         "K-CTR-115" "K-CTR-117" "K-CTR-119" "K-CTR-130" "K-CTR-134"
            ARGOMENTI controlla ${ORE_K011})
kzero_prova(controlla_orari_dati_particolari USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "11 errori (11 del piano degli orari), 186 avvisi."
            PROBLEMI "K-CTR-102|corse.json|/corse/34" "K-CTR-104|norme.json|/norme/0/regimi/2/regole/2"
                     "K-CTR-105|aziende.json|/aziende/0/rientro" "K-CTR-108|turni.json|/turni/31"
                     "K-CTR-109|persone.json|/persone/19" "K-CTR-110|persone.json|/persone/13" "K-CTR-110|persone.json|/persone/20"
                     "K-CTR-111|persone.json|/persone/19" "K-CTR-112|persone.json|/persone/18" "K-CTR-113|persone.json|/persone/13"
                     "K-CTR-114|persone.json|/persone/27" "K-CTR-114|persone.json|/persone/29"
                     "K-CTR-115|persone.json|/persone/13" "K-CTR-117|persone.json|/persone/14"
                     "K-CTR-119|persone.json|/persone/22" "K-CTR-122|persone.json|/persone/13" "K-CTR-123|persone.json|/persone/21"
                     "K-CTR-124|persone.json|/persone/12"
                     "K-CTR-129|aziende.json|/aziende/0/modo_corse/corse/0/forzatura"
                     "K-CTR-130|aziende.json|/aziende/0/modo_corse/corse/0/forzatura"
                     "K-CTR-129|aziende.json|/aziende/0/modo_corse/servizi/1/forzatura"
                     "K-CTR-134|aziende.json|/aziende/0/modo_corse/servizi/1/forzatura"
            NON_CONTIENE ${DATI_PERSONALI_ORE} "Linea Lunga" "Esempi Pausa" "Problemi sui dati particolari"
            ARGOMENTI controlla ${ORE_K011} --includi-dati-particolari)
kzero_prova(controlla_orari_json USCITA 1 FORMATO json SCHEMA controlla RESOCONTO
            CONTIENE "\"errori_del_piano\": 11" "\"natura\": \"piano\"" "\"natura\": \"dati\""
            ARGOMENTI controlla ${ORE_K011} --formato json)
kzero_prova(controlla_orari_dati_personali USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "La persona P-L138 (Linea Lunga) supera la regola R-L138 L138-GIORNO (L. 14 febbraio 1958, n. 138, artt. 2 e 3): lavoro effettivo della giornata 11 ore e 35 minuti, massimo 10 ore, il 2026-11-05."
                     "La persona P-ORE (Ore Contratto) supera le ore massime del suo contratto: lavoro contato nella giornata 5 ore e 35 minuti, massimo 4 ore, il 2026-12-01."
                     "Straordinario: la persona P-TITOLARE (Titolare Prova) ha 9 ore e 35 minuti di lavoro effettivo, oltre il normale di 8 ore (massimo 10 ore) della regola R-L138 L138-GIORNO"
                     "va confermato se la legge vale per il rapporto di lavoro della persona"
            ARGOMENTI controlla ${ORE_K011} --includi-dati-personali --includi-dati-particolari)
# I tre esempi della pausa del supervisore (20/10), con la chiave del rientro di Alfa (30 minuti, fattore 2, preferenza).
kzero_prova(ore_tre_esempi_della_pausa USCITA 0 FORMATO testo
            CONTIENE "Rientro tra C-PAUSA-A1 e C-PAUSA-A2: fermo 30 minuti a L-RIMESSA-ALFA; 40 minuti di guida a vuoto in piu' (il luogo dopo e' lo stesso), con il fattore 2 ne servono almeno 1 ora e 20 minuti; fermo minimo 30 minuti; 20 km: non giustificato (fermo troppo corto per la guida in piu')."
                     "Rientro tra C-PAUSA-B1 e C-PAUSA-B2: fermo 15 minuti a L-RIMESSA-ALFA; 30 minuti di guida a vuoto in piu' (il luogo dopo e' lo stesso), con il fattore 2 ne servono almeno 1 ora; fermo minimo 30 minuti; 40 km: non giustificato (fermo sotto il minimo)."
                     "Rientro tra C-PAUSA-C1 e C-PAUSA-C2: fermo 2 ore e 16 minuti a L-RIMESSA-ALFA; 36 minuti di guida a vuoto in piu' (il luogo dopo e' lo stesso), con il fattore 2 ne servono almeno 1 ora e 12 minuti; fermo minimo 30 minuti; 24 km: giustificato."
                     "Avviso K-CTR-124"
            ARGOMENTI ore ${ORE_K011} --dal 2026-11-02 --al 2026-11-04 --persona P-PAUSE)
kzero_prova(ore_tre_esempi_della_pausa_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"esito\": \"non_giustificato\"" "\"esito\": \"giustificato\"" "\"fattore_guida\": 2"
            ARGOMENTI ore ${ORE_K011} --dal 2026-11-02 --al 2026-11-04 --persona P-PAUSE --formato json)
# La regola dei 50 km del Reg. 561/2006: 52 km con il mezzo da 8 posti (9 persone con il conducente) no, da 9 posti si';
# con il mezzo da 17 posti di mercoledi' il 561 vale per tutta la settimana (estensione); senza km non si sa.
kzero_prova(ore_52_km_mezzo_da_8_posti USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-8 (9 persone): C-52KM (servizio linea, 52 km), C-52KM-R (servizio linea, 52 km)." "Non valgono: R-561."
            ARGOMENTI ore ${ORE_K011} --data 2026-11-18 --persona P-561-8 --includi-dati-particolari)
kzero_prova(ore_52_km_mezzo_da_9_posti USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-9 (10 persone): C-52KM (servizio linea, 52 km), C-52KM-R (servizio linea, 52 km)."
                     "Regime R-561 per guida e riposi: vale con certezza per tutte le corse."
            ARGOMENTI ore ${ORE_K011} --data 2026-11-25 --persona P-561-9 --includi-dati-particolari)
# K-011 aggiunta 1: la guida delle linee fino a 50 km e' altre mansioni per le regole di guida del 561 (art. 6 c. 5): gli
# errori di guida di mercoledi' e giovedi' (prima "Errore K-CTR-113") sono avvisi da confermare; il riposo settimanale resta.
kzero_prova(ore_52_km_tutta_la_settimana USCITA 0 FORMATO testo
            CONTIENE "vale con certezza da lunedi' 2026-11-09 a domenica 2026-11-15 per guida, riposi (estensione alla settimana, per una corsa del 2026-11-11)"
                     "Errore K-CTR-117" "Avviso K-CTR-114"
            NON_CONTIENE "Errore K-CTR-113"
            ARGOMENTI ore ${ORE_K011} --dal 2026-11-09 --al 2026-11-15 --persona P-561-17 --includi-dati-particolari)
# Mercoledi' 11: per le regole di guida del 561 contano solo le corse di 52 km e il trasferimento che le precede (2 ore e
# 35), non le linee fino a 50 km; con la lettura prudente tutta la guida (10 ore e 15): avvisi con il motivo. Giovedi' 12,
# solo linee fino a 50 km: 0 minuti nella lettura certa, 11 ore e 10 in quella prudente.
kzero_prova(ore_guida_delle_corse_escluse_altre_mansioni USCITA 0 FORMATO testo
            CONTIENE "Regime R-561 per guida e riposi: vale con certezza per le corse C-52KM, C-52KM-R; non vale per le corse C-ORA-07, C-ORA-08, C-ORA-09, C-ORA-10, C-ORA-11, C-ORA-12, C-ORA-13, C-ORA-14, C-ORA-15 (per il tipo di servizio e le esclusioni del regime); per le sue regole di guida conta 2 ore e 35 minuti di guida (la guida delle corse escluse conta come altre mansioni; con la lettura prudente 10 ore e 15 minuti)."
                     "per le sue regole di guida conta 0 minuti di guida (la guida delle corse escluse conta come altre mansioni; con la lettura prudente 11 ore e 10 minuti)."
                     "Avviso K-CTR-114: La persona P-561-17 (Mezzo Diciassette) potrebbe superare la regola R-561 561-GUIDA-GIORNO (Reg. (CE) n. 561/2006 (testo consolidato al 31/12/2024), art. 6 c. 1): guida tra due riposi giornalieri 11 ore e 10 minuti, oltre il massimo con l'estensione di 10 ore, il 2026-11-12. E' un avviso perche' conta come guida anche la guida delle corse che il regime esclude o forse esclude"
            NON_CONTIENE "Errore K-CTR-113"
            ARGOMENTI ore ${ORE_K011} --dal 2026-11-11 --al 2026-11-12 --persona P-561-17 --includi-dati-personali --includi-dati-particolari)
kzero_prova(ore_guida_delle_corse_escluse_altre_mansioni_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"guida_per_le_regole_minuti\": {" "\"corse_escluse_come\": \"altre_mansioni\"" "\"lettura_certa\": 155"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-11 --persona P-561-17 --formato json --includi-dati-particolari)
# K-011 aggiunta 1: il D.Lgs. 234 prende le condizioni sulla corsa dal Reg. 561 (come_regime). Nei giorni della settimana
# in cui il 561 vale per estensione (la corsa di 52 km di mercoledi') e senza corse sopra i 50 km, il 234 vale da
# confermare (che segua l'estensione non e' scritto: estensione_come_regime, di base "da_confermare"), con il motivo; una
# sua violazione in quei giorni e' un avviso. Con "vale" nei dati diventa un errore.
kzero_prova(ore_234_da_confermare_nei_giorni_estesi USCITA 0 FORMATO testo
            CONTIENE "Regime R-234 per lavoro e notturno: non vale per nessuna corsa (per il tipo di servizio e le esclusioni del regime); vale da confermare da lunedi' 2026-11-09 a domenica 2026-11-15 per lavoro, notturno (estensione alla settimana del regime R-561, per una corsa del 2026-11-11: va confermato se vale per tutta la settimana)."
            ARGOMENTI ore ${ORE_K011} --data 2026-11-09 --persona P-561-17 --includi-dati-personali --includi-dati-particolari)
kzero_prova(ore_234_violazione_nei_giorni_estesi_avviso USCITA 0 FORMATO testo
            CONTIENE "Avviso K-CTR-111: La persona P-561-17 (Mezzo Diciassette) potrebbe superare la regola R-234 234-PAUSE (D.Lgs. 19 novembre 2007, n. 234, art. 5): pause della giornata (in parti di almeno 15 minuti) 0 minuti, ma con 11 ore e 30 minuti di lavoro ne servono 45 minuti, il 2026-11-12. E' un avviso perche' va confermato se la legge vale per tutta la settimana, come il regime da cui prende le condizioni sulla corsa."
            NON_CONTIENE "Errore K-CTR-110: La persona P-561-17 (Mezzo Diciassette) supera la regola R-234"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-12 --persona P-561-17 --includi-dati-personali --includi-dati-particolari)
kzero_prova(ore_234_estensione_che_vale_errore USCITA 0 FORMATO testo BASE ${ORE_K011}
            MODIFICA IMPOSTA norme.json /norme/0/regimi/2/si_applica/estensione_come_regime "\"vale\""
            CONTIENE "Errore K-CTR-110: La persona P-561-17 (Mezzo Diciassette) supera la regola R-234 234-PAUSE (D.Lgs. 19 novembre 2007, n. 234, art. 5): pause della giornata (in parti di almeno 15 minuti) 0 minuti, ma con 11 ore e 30 minuti di lavoro ne servono 45 minuti, il 2026-11-12."
                     "vale con certezza da lunedi' 2026-11-09 a domenica 2026-11-15 per lavoro, notturno (estensione alla settimana del regime R-561, per una corsa del 2026-11-11)."
            ARGOMENTI ore @PACCHETTO@ --data 2026-11-12 --persona P-561-17 --includi-dati-personali --includi-dati-particolari)
# K-011 aggiunta 1: il limite dei 50 km (Reg. 561/2006 art. 3 a, "fino a 50 km"): una linea di esattamente 50 km con il
# mezzo da 17 posti e' esclusa, una di 50,1 km no.
kzero_prova(ore_50_km_esatti_esclusi USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-17 (18 persone): C-50KM (servizio linea, 50 km)." "Non valgono: R-561."
            NON_CONTIENE "Regime R-561"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-16 --persona P-50KM --includi-dati-particolari)
kzero_prova(ore_50_virgola_1_km_561 USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-17 (18 persone): C-50KM1 (servizio linea, 50,1 km)."
                     "Regime R-561 per guida e riposi: vale con certezza per la corsa C-50KM1."
            ARGOMENTI ore ${ORE_K011} --data 2026-11-17 --persona P-50KM1 --includi-dati-particolari)
kzero_prova(ore_senza_km USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-17 (18 persone): C-SENZA-KM (servizio linea, km non noti)" "per i km del percorso"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-19 --persona P-SENZA-KM --includi-dati-particolari)
# K-011 aggiunta 1 (caso dell'arbitro): ore massime del contratto contate con certezza solo quando sono certe. P-A con al
# massimo 2,1 ore al giorno; mercoledi' 14 ottobre fa solo T-VAL-3 (C-VAL-3): L. 138, Reg. 561 e D.Lgs. 234 valgono tutti
# da confermare, quindi i conteggi possibili sono 2 ore e 10 (senza regime e L. 138) e 2 ore e 5 (D.Lgs. 234): nella
# lettura certa il piu' basso, sotto il limite. Un avviso con il motivo, non un errore. Con 2 ore tutti superano: errore.
kzero_prova(ore_contratto_errore_solo_se_certo USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA persone.json /persone/0/ore/0/massime/giorno 2.1
            CONTIENE "Avviso K-CTR-120: La persona P-A (Rossi Mario) potrebbe superare le ore massime del suo contratto: lavoro contato nella giornata 2 ore e 10 minuti, massimo 2 ore e 6 minuti"
                     "va confermato se la legge vale per il tipo di servizio della corsa"
                     "Lavoro: R-L138 lavoro effettivo 2 ore e 10 minuti; R-234 orario di lavoro 2 ore e 5 minuti; per il contratto 2 ore e 5 minuti"
            NON_CONTIENE "K-CTR-119"
            ARGOMENTI ore @PACCHETTO@ --data 2026-10-14 --persona P-A --includi-dati-personali --includi-dati-particolari)
kzero_prova(ore_contratto_errore_se_tutti_i_conteggi_superano USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA persone.json /persone/0/ore/0/massime/giorno 2
            CONTIENE "Errore K-CTR-119: La persona P-A (Rossi Mario) supera le ore massime del suo contratto: lavoro contato nella giornata 2 ore e 5 minuti, massimo 2 ore"
            ARGOMENTI ore @PACCHETTO@ --data 2026-10-14 --persona P-A --includi-dati-personali --includi-dati-particolari)
# Il titolare oltre le 8 ore della L. 138: la legge vale da confermare per il suo rapporto, quindi avvisi, mai errori.
kzero_prova(ore_titolare USCITA 0 FORMATO testo CONTIENE "Avviso K-CTR-112" "Avviso K-CTR-114" "rapporto titolare"
            NON_CONTIENE "Errore K-CTR"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-20 --persona P-TITOLARE --includi-dati-personali --includi-dati-particolari)

# K-011 aggiunta 1, OUT o tachigrafo (supervisore 28/10). La forzatura cosciente di Alfa sulla corsa C-FORZATA (55 km, mezzo da
# 17 posti: con i dati scritti vale il Reg. 561): il programma pianifica OUT come ha scelto l'azienda (nella lettura certa
# il 561 non conta), ma la forzatura si vede sempre (modo della corsa e K-CTR-129) e il suo rischio e' un avviso (K-CTR-130,
# K-CTR-114 con il motivo), mai un errore. Motivo e chi l'ha scritta sono dati personali.
kzero_prova(ore_forzatura_con_avviso_e_rischio USCITA 0 FORMATO testo
            CONTIENE "Modo delle corse: C-FORZATA: OUT, scelta per la corsa, forzatura dell'azienda (motivo: \"Il percorso vero e' di 48 km"
                     "scritta da Ufficio turni Alfa il 2026-10-28; vale fino al 2027-06-30) (regime R-561)."
                     "Regime R-561 per guida e riposi: vale da confermare per la corsa C-FORZATA (per la forzatura dell'azienda (OUT): nella lettura prudente vale la legge come la calcolano i dati)"
                     "Avviso K-CTR-129: Forzatura dell'azienda ALFA (Autoservizi Alfa): la corsa C-FORZATA (Linea lunga, OUT forzato dall'azienda) si fa OUT per scelta cosciente dell'azienda, qualunque cosa dicano i dati scritti sul regime R-561."
                     "Avviso K-CTR-130: Rischio della forzatura dell'azienda ALFA (Autoservizi Alfa) sulla corsa C-FORZATA (Linea lunga, OUT forzato dall'azienda): se la forzatura e' sbagliata, con il regime R-561 ci sarebbe una violazione (R-561 561-GUIDA-CONTINUA; persone: 1), il 2026-11-24."
                     "Avviso K-CTR-114: La persona P-FORZATA (Forzatura Prova) potrebbe superare la regola R-561 561-GUIDA-CONTINUA"
                     "E' un avviso perche' la corsa e' OUT per una forzatura dell'azienda"
            NON_CONTIENE "Errore K-CTR"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-24 --persona P-FORZATA --includi-dati-personali --includi-dati-particolari)
kzero_prova(ore_forzatura_motivo_riservato USCITA 0 FORMATO testo
            CONTIENE "forzatura dell'azienda (motivo: riservato; scritta da riservato il 2026-10-28; vale fino al 2027-06-30)"
                     "Motivo: riservato; scritta da riservato il 2026-10-28. Vale fino al 2027-06-30."
                     "ci sarebbero violazioni della legge (quali e per chi: dati personali, riservati)"
            NON_CONTIENE "Ufficio turni Alfa" "Il percorso vero" "Forzatura Prova"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-24 --persona P-FORZATA --includi-dati-particolari)
kzero_prova(ore_forzatura_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"modo\": \"forzatura\"" "\"forzatura\": {" "\"chi\": \"riservato\"" "\"fino_al\": \"2027-06-30\""
            NON_CONTIENE "Ufficio turni Alfa"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-24 --persona P-FORZATA --formato json --includi-dati-particolari)
kzero_prova(giornata_forzatura_visibile USCITA 0 FORMATO testo
            CONTIENE "modo OUT, scelta per la corsa, forzatura dell'azienda (motivo: riservato; scritta da riservato il 2026-10-28; vale fino al 2027-06-30) (regime R-561)"
            ARGOMENTI giornata ${ORE_K011} --data 2026-11-24 --persona P-FORZATA)
kzero_prova(controlla_forzatura_visibile USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "Avviso K-CTR-129 (aziende.json, /aziende/0/modo_corse/corse/0/forzatura): Forzatura dell'azienda ALFA (Autoservizi Alfa): la corsa C-FORZATA (Linea lunga, OUT forzato dall'azienda) si fa OUT per scelta cosciente dell'azienda, qualunque cosa dicano i dati scritti sul regime R-561. Motivo: \"Il percorso vero e' di 48 km"
                     "\"; scritta da Ufficio turni Alfa il 2026-10-28. Vale fino al 2027-06-30."
            ARGOMENTI controlla ${ORE_K011} --includi-dati-personali)
# K-011 aggiunta 2: testi veri e avvisi "non serve". Caso dell'arbitro: una forzatura su C-ORA-06 (linea di 15,1 km, gia'
# esclusa dalla legge): K-CTR-129 non dice piu' che la legge vuole il regime, e K-CTR-134 dice che la forzatura non serve.
kzero_prova(controlla_forzatura_che_non_serve USCITA 1 FORMATO testo RESOCONTO BASE ${ORE_K011}
            MODIFICA IMPOSTA aziende.json /aziende/0/modo_corse/corse/2
                     "{\"corsa\": \"C-ORA-06\", \"modo\": \"out\", \"forzatura\": {\"motivo\": \"Prova\", \"chi\": \"Prova\", \"quando\": \"2026-10-28\"}}"
            CONTIENE "Avviso K-CTR-129 (aziende.json, /aziende/0/modo_corse/corse/2/forzatura): Forzatura dell'azienda ALFA (Autoservizi Alfa): la corsa C-ORA-06 (Linea delle 06) si fa OUT per scelta cosciente dell'azienda, qualunque cosa dicano i dati scritti sul regime R-561."
                     "Se con i dati scritti vale il regime, il programma pianifica comunque OUT"
                     "Avviso K-CTR-134 (aziende.json, /aziende/0/modo_corse/corse/2/forzatura): La forzatura dell'azienda ALFA (Autoservizi Alfa) sulla corsa C-ORA-06 (Linea delle 06) non cambia niente nel periodo del pacchetto: dove vale, con i dati scritti il regime R-561 non vale con certezza"
            NON_CONTIENE "si fa OUT anche dove"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# Nel pacchetto di prova: la forzatura sul servizio S-LIN-PROVA e la dichiarazione sulla corsa C-NONSERVE-2 (linee corte) non
# servono; la forzatura su C-FORZATA (55 km) e la dichiarazione su S-DIS-GIO (solo disabili) servono. La dichiarazione e' un
# dato particolare: K-CTR-135 di base si conta soltanto.
kzero_prova(controlla_non_serve_con_dati_particolari USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "Avviso K-CTR-134 (aziende.json, /aziende/0/modo_corse/servizi/1/forzatura): La forzatura dell'azienda ALFA (Autoservizi Alfa) sul servizio S-LIN-PROVA"
                     "Avviso K-CTR-135 (aziende.json, /aziende/0/modo_corse/corse/1/dichiarazione): La dichiarazione dell'azienda ALFA (Autoservizi Alfa) sulla corsa C-NONSERVE-2 (Linea, ritorno) non cambia niente nel periodo del pacchetto: dove vale, l'esclusione dal regime R-561 non e' da confermare."
                     "e' dichiarata esclusa dal regime R-561." "Se l'esclusione e' da confermare, il programma la tratta come certa"
            NON_CONTIENE "K-CTR-134 (aziende.json, /aziende/0/modo_corse/corse/0/forzatura)" "K-CTR-135 (aziende.json, /aziende/0/modo_corse/servizi/0/dichiarazione)"
            ARGOMENTI controlla ${ORE_K011} --includi-dati-particolari)
# K-013: anche K-CTR-134 "vale ma non cambia niente" dipende da dove la legge vale con certezza, quindi dal tipo di servizio
# (il regime R-561 ne dipende): di base si conta soltanto, come K-CTR-135; la forzatura stessa (K-CTR-129) resta visibile.
# K-013: "OUT dove la legge vuole il regime" (K-CTR-132) per una scelta della corsa (variante comune) dipende da dove la legge
# vale con certezza, quindi dal tipo di servizio (R-561 ne dipende): di base si conta soltanto, con i dati particolari si vede.
kzero_prova(controlla_out_della_corsa_riservato USCITA 1 FORMATO testo RESOCONTO BASE ${ORE_K011}
            MODIFICA IMPOSTA aziende.json /aziende/0/modo_corse/corse/2 "{\"corsa\": \"C-50KM1\", \"modo\": \"out\"}"
            NON_CONTIENE "/aziende/0/modo_corse/corse/2)"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(controlla_out_della_corsa_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${ORE_K011}
            MODIFICA IMPOSTA aziende.json /aziende/0/modo_corse/corse/2 "{\"corsa\": \"C-50KM1\", \"modo\": \"out\"}"
            PROBLEMI "K-CTR-132|aziende.json|/aziende/0/modo_corse/corse/2"
            CONTIENE "La scelta OUT dell'azienda ALFA (Autoservizi Alfa) per la corsa C-50KM1 (Linea di 50,1 km) non vale"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_prova(controlla_non_serve_di_base USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "Avviso K-CTR-129 (aziende.json, /aziende/0/modo_corse/servizi/1/forzatura)"
            NON_CONTIENE "K-CTR-134" "K-CTR-135" "C-NONSERVE-2 (Linea, ritorno) e' dichiarata"
            ARGOMENTI controlla ${ORE_K011})
kzero_prova(ore_forzatura_che_non_serve USCITA 0 FORMATO testo
            CONTIENE "Modo delle corse: C-NONSERVE-1: OUT, scelta per il servizio, forzatura dell'azienda"
                     "Avviso K-CTR-134: La forzatura dell'azienda ALFA (Autoservizi Alfa) sul servizio S-LIN-PROVA"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-23 --persona P-NONSERVE --includi-dati-particolari)
# La dichiarazione di Alfa sul servizio S-DIS-GIO (solo disabili, dove l'esclusione dal 561 e' da confermare): da li' il
# servizio e' escluso con certezza, con una sola nota (K-CTR-131) invece degli avvisi da confermare su ogni corsa.
# K-011 aggiunta 2: la dichiarazione e' un dato particolare (c'e' solo dove l'esclusione e' da confermare: dice il tipo di
# servizio). Di base la riga del modo non la nomina e K-CTR-131 si conta soltanto; con i dati particolari si vede, con motivo e
# chi riservati; motivo e chi solo con tutti e due i permessi.
kzero_prova(ore_dichiarazione_con_una_nota USCITA 0 FORMATO testo
            CONTIENE "OUT, scelta per il servizio, dichiarazione dell'azienda (motivo: riservato; scritta da riservato il 2026-10-28) (regime R-561)."
                     "Non valgono: R-561."
                     "Avviso K-CTR-131: Dichiarazione dell'azienda ALFA (Autoservizi Alfa): il servizio S-DIS-GIO"
            NON_CONTIENE "K-CTR-114" "K-CTR-118" "vale da confermare" "servizio scolastico speciale"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-26 --persona P-DICHIARA --includi-dati-particolari)
kzero_prova(ore_dichiarazione_riservata USCITA 0 FORMATO testo
            CONTIENE "C-DICH-LUNGA-6: OUT, scelta per il servizio (regime R-561)."
            NON_CONTIENE "dichiarazione" "K-CTR-131"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-26 --persona P-DICHIARA --includi-dati-personali)
kzero_prova(ore_dichiarazione_riservata_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"dichiarazione\": \"riservato\""
            NON_CONTIENE "servizio scolastico speciale" "K-CTR-131"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-26 --persona P-DICHIARA --includi-dati-personali --formato json)
kzero_prova(ore_dichiarazione_con_tutti_i_dati USCITA 0 FORMATO testo
            CONTIENE "dichiarazione dell'azienda (motivo: \"Il centro diurno del giovedi' e' per l'azienda un servizio scolastico speciale (prova inventata).\"; scritta da Ufficio turni Alfa il 2026-10-28)"
            ARGOMENTI ore ${ORE_K011} --data 2026-11-26 --persona P-DICHIARA --includi-dati-personali --includi-dati-particolari)
# La scelta OUT per tipo di servizio dove con i dati scritti vale la legge (la linea di 50,1 km): vale la legge, con un
# avviso. La scelta per tipo rivela il tipo di servizio: dato particolare, si vede solo con --includi-dati-particolari.
kzero_prova(controlla_out_dove_vale_la_legge USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "Avviso K-CTR-131 (aziende.json, /aziende/0/modo_corse/servizi/0/dichiarazione): Dichiarazione dell'azienda ALFA"
                     "Avviso K-CTR-131 (aziende.json, /aziende/0/modo_corse/corse/1/dichiarazione): Dichiarazione dell'azienda ALFA"
                     "Avviso K-CTR-132 (aziende.json, /aziende/0/modo_corse/per_tipo_servizio/0): La scelta OUT dell'azienda ALFA (Autoservizi Alfa) per il tipo di servizio della corsa C-50KM1 (Linea di 50,1 km) non vale: con i dati scritti vale il regime R-561"
            ARGOMENTI controlla ${ORE_K011} --includi-dati-personali --includi-dati-particolari)
kzero_prova(controlla_out_dove_vale_la_legge_riservato USCITA 1 FORMATO testo RESOCONTO
            NON_CONTIENE "K-CTR-132 (aziende.json"
            ARGOMENTI controlla ${ORE_K011})

# --- Tipi di servizio (K-012): il pacchetto di prova tests/esempi/k012-servizi (genera_k012.py) -----------------------------
# E' il pacchetto degli orari del K-011 rifatto sul demo di oggi (versioni nuove) piu' i casi del K-012. Rispetto a
# tests/esempi/k011-orari (versioni 2, stesso esito di prima: 11 errori, 107 avvisi) due avvisi in piu': l'auto NCC da 8 posti
# di Beta (nessuna legge sugli orari per il dipendente, K-CTR-107) e la navetta "altro" (15 + 15 da confermare, K-CTR-114); e
# due in meno: P-G e il suo minibus ALFA-06 fanno i turni dei committenti privati del demo (prima K-CTR-084 e 085). K-013: un
# avviso in piu', l'azienda Gamma della persona in prestito non ha mezzi (K-CTR-045). K-018: le copie congelate k011 e k012 hanno
# persone di prova con nomi che sono parole dei loro testi (es. "Linea Lunga", "Senza Km"): l'avviso sui nomi liberi (K-CTR-136)
# li trova, quindi k011 passa da 107 a 184 avvisi e k012 da 108 a 210 (dal K-047 186 e 212: i due salti del mezzo di T-RIENTRO-BETA, K-CTR-256) (le norme della versione 3 non hanno l'elenco delle parole
# sulla salute: nessun K-CTR-137); i file non cambiano.
set(K012 ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k012-servizi)
kzero_prova(k012_controlla USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "Controllo del pacchetto K012-SERVIZI" "11 errori (11 del piano degli orari), 212 avvisi."
                     "Avviso K-CTR-045 (pacchetto.json, /aziende/2): L'azienda GAMMA (Autolinee Gamma (inventata)) non ha mezzi nel pacchetto."
                     "Avviso K-CTR-107 (persone.json, /persone/32): La persona P-NCC-AUTO lavora il 2026-11-07 senza nessuna legge sugli orari dei dati"
                     "Avviso K-CTR-114 (persone.json, /persone/34): La persona P-NAVETTA potrebbe superare la regola R-561 561-GUIDA-CONTINUA"
            NON_CONTIENE "La persona P-NCC-BUS" "La persona P-GITA-SCUOLA"
            ARGOMENTI controlla ${K012} --includi-dati-particolari)
# K-013: di base K-CTR-107 (nessuna legge vale: una legge sugli orari dipende dal tipo di servizio) e K-CTR-114 (R-561) si
# contano soltanto.
kzero_prova(k012_controlla_di_base USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "11 errori (11 del piano degli orari), 212 avvisi."
                     "Problemi sui dati particolari (salute), non elencati uno per uno: 8 errori e 29 avvisi."
            NON_CONTIENE "K-CTR-107" "K-CTR-114"
            ARGOMENTI controlla ${K012})
kzero_prova(k012_controlla_json USCITA 1 FORMATO json SCHEMA controlla RESOCONTO
            CONTIENE "\"errori_del_piano\": 11"
            ARGOMENTI controlla ${K012} --formato json)
kzero_prova(k011_stesso_esito USCITA 1 FORMATO testo RESOCONTO
            CONTIENE "11 errori (11 del piano degli orari), 186 avvisi."
            ARGOMENTI controlla ${ORE_K011})
# NCC con il pullman da 50 posti: il Reg. 561 vale con certezza (servizio occasionale, mai escluso) e l'interruzione di 15 + 15
# minuti azzera la guida di fila (art. 7: servizi occasionali, l'NCC con certezza). Il trasferimento a vuoto dalla rimessa
# segue la corsa NCC che serve. Lo stesso giro come navetta "altro": avviso da confermare, mai un errore.
kzero_prova(ore_ncc_pullman_15_piu_15 USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-NCC-50 (51 persone): C-NCC-BUS-1 (servizio ncc, 140 km)"
                     "Regime R-561 per guida e riposi: vale con certezza per tutte le corse." "Problemi degli orari: nessuno in questo periodo."
            NON_CONTIENE "K-CTR-113" "K-CTR-114"
            ARGOMENTI ore ${K012} --data 2026-11-14 --persona P-NCC-BUS --includi-dati-particolari)
kzero_prova(ore_altro_15_piu_15_da_confermare USCITA 0 FORMATO testo
            CONTIENE "C-NAVETTA-1 (servizio altro, 140 km)" "Regime R-561 per guida e riposi: vale con certezza per tutte le corse."
                     "Avviso K-CTR-114: La persona P-NAVETTA potrebbe superare la regola R-561 561-GUIDA-CONTINUA"
                     "E' un avviso perche' va confermato se la corsa e' un servizio occasionale."
            NON_CONTIENE "K-CTR-113"
            ARGOMENTI ore ${K012} --data 2026-11-19 --persona P-NAVETTA --includi-dati-particolari)
# K-013: di base l'avviso stesso (del Reg. 561, che dipende dal tipo di servizio) non si elenca: niente "motivo riservato".
kzero_prova(ore_altro_15_piu_15_motivo_riservato USCITA 0 FORMATO testo
            CONTIENE "Regimi che dipendono dal tipo di servizio delle corse: riservati, anche quando l'azienda li segue per scelta, con il lavoro che contano, il lavoro per il contratto, i riposi e i problemi (dato particolare; --includi-dati-particolari)."
                     "Problemi degli orari: nessuno da mostrare in questo periodo; quelli che rivelano un dato particolare non si elencano (--includi-dati-particolari)."
            NON_CONTIENE "servizio occasionale" "servizio altro" "K-CTR-114" "motivo riservato"
            ARGOMENTI ore ${K012} --data 2026-11-19 --persona P-NAVETTA)
# NCC con l'auto da 8 posti (9 persone con il conducente): niente Reg. 561, niente L. 138 (e' per le linee). Per il
# dipendente nessuna legge sugli orari nei dati: l'avviso K-CTR-107, come per gli altri servizi fuori dalla L. 138.
kzero_prova(ore_ncc_auto_senza_561 USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-NCC-8 (9 persone): C-NCC-AUTO-A (servizio ncc, 25 km)"
                     "Nessuna legge sugli orari nei dati per questo caso" "Non valgono: R-L138, R-561, R-234"
                     "Avviso K-CTR-107: La persona P-NCC-AUTO (Noleggio Auto) e' dipendente, ma il 2026-11-07 nessuna legge sugli orari dei dati vale per lei"
            NON_CONTIENE "Regime R-561 per" "Regime R-L138 per"
            ARGOMENTI ore ${K012} --data 2026-11-07 --persona P-NCC-AUTO --includi-dati-particolari --includi-dati-personali)
# K-013: "nessuna legge vale" dipende dal tipo di servizio quando una legge sugli orari ne dipende (qui l'auto NCC da 8 posti:
# niente Reg. 561, niente L. 138; come linea varrebbe la L. 138), quindi senza i dati particolari e' riservato, e il suo avviso
# K-CTR-107 si conta soltanto.
kzero_prova(ore_nessuna_legge_riservata USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-NCC-8 (9 persone): C-NCC-AUTO-A (25 km), C-NCC-AUTO-R (25 km)."
            NON_CONTIENE "Nessuna legge sugli orari" "K-CTR-107"
            ARGOMENTI ore ${K012} --data 2026-11-07 --persona P-NCC-AUTO --includi-dati-personali)
kzero_prova(ore_nessuna_legge_riservata_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"nessuna_legge\": \"riservato\""
            ARGOMENTI ore ${K012} --data 2026-11-07 --persona P-NCC-AUTO --includi-dati-personali --formato json)
# Gita scolastica NCC con gli studenti delle medie: tipo ncc, il Reg. 561 vale con certezza (un servizio scolastico fino a 50
# km ne sarebbe escluso) e la L. 138 no.
kzero_prova(ore_gita_scolastica_ncc USCITA 0 FORMATO testo
            CONTIENE "C-GITA-SCUOLA-A (servizio ncc, 30 km)" "Regime R-561 per guida e riposi: vale con certezza per tutte le corse."
            NON_CONTIENE "servizio scolastico" "Regime R-L138 per"
            ARGOMENTI ore ${K012} --data 2026-11-20 --persona P-GITA-SCUOLA --includi-dati-particolari --includi-dati-personali)
kzero_prova(ore_gita_scolastica_ncc_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"ncc\""
            ARGOMENTI ore ${K012} --data 2026-11-20 --persona P-GITA-SCUOLA --includi-dati-particolari --formato json)
# Trasporti Beta registra le linee con il tachigrafo: per sua scelta segue il Reg. 561 (come preferenza), anche se per
# legge le linee fino a 50 km ne sono escluse. K-011 aggiunta 2 (decisione dell'arbitro): la scelta e' per tipo di servizio,
# quindi senza i dati particolari il regime per scelta e' riservato tutto, con una riga fissa per la persona (sempre, che
# valga o no): niente riga del regime, "Non valgono" senza "per legge", modo "per un dato particolare". Con i dati
# particolari si vede tutto.
kzero_prova(ore_tachigrafo_per_scelta_beta USCITA 0 FORMATO testo
            CONTIENE "Modo delle corse: C-B620-01, C-B620-02, C-B620-03, C-B620-04: tachigrafo come preferenza, scelta per il tipo di servizio (regime R-561)."
                     "Regime R-561 per scelta dell'azienda (tachigrafo, non per legge) per guida e riposi: vale per scelta dell'azienda (tachigrafo) per tutte le corse."
                     "Non valgono per legge: R-561."
            NON_CONTIENE "Regimi seguiti per scelta dell'azienda: riservati"
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-19 --persona P-B1 --includi-dati-particolari)
kzero_prova(ore_tachigrafo_per_scelta_beta_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"per_scelta\": true" "\"modo\": \"tachigrafo_per_scelta\"" "\"forza\": \"preferenza\"" "\"regimi_per_scelta\": null"
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-19 --persona P-B1 --includi-dati-particolari --formato json)
kzero_prova(ore_tachigrafo_per_tipo_riservato USCITA 0 FORMATO testo
            CONTIENE "Persona P-B1, azienda BETA, rapporto riservato\n  Regimi seguiti per scelta dell'azienda: riservati (dato particolare; --includi-dati-particolari)."
                     "Modo delle corse: C-B620-01, C-B620-02, C-B620-03, C-B620-04: per un dato particolare."
                     # K-013: R-561 dipende dal tipo di servizio, quindi non c'e' nemmeno tra i "Non valgono".
                     "Regimi che dipendono dal tipo di servizio delle corse: riservati, anche quando l'azienda li segue per scelta, con il lavoro che contano, il lavoro per il contratto, i riposi e i problemi (dato particolare; --includi-dati-particolari)."
            NON_CONTIENE "per scelta dell'azienda (tachigrafo" "Non valgono per legge" "tachigrafo come" "settimanale regolare" "R-561"
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-19 --persona P-B1)
kzero_prova(ore_tachigrafo_per_tipo_riservato_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"regimi_per_scelta\": \"riservato\"" "\"modo\": \"riservato\""
            NON_CONTIENE "\"per_scelta\": true" "tachigrafo_per_scelta" "\"tachigrafo\""
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-19 --persona P-B1 --formato json)
# K-011 aggiunta 2, caso dell'arbitro: nel demo Alfa ha scelte per linea, scolastico e altro (come il supervisore: gita, linea e
# scolastico), nessuna per i disabili. Di base la corsa per disabili C-VAL-3 ha la stessa riga del modo delle linee ("per un
# dato particolare"), cosi' la riga non dice il tipo; con i dati particolari si vede tutto, anche "nessuna scelta".
kzero_prova(giornata_modo_uguale_senza_dati_particolari USCITA 0 FORMATO testo
            CONTIENE "corsa C-VAL-3 \"Valfonda 3, giro principale\"\n                servizi S-VAL-3 (tipo riservato, contratto CT-SCU, committente CVA \"Consorzio Valle Alta (inventato)\")\n                modo per un dato particolare\n"
                     "corsa C-LIN-533 \"Linea B610, corsa delle 07:52\"\n                servizi S-LIN-B610 (tipo riservato, contratto CT-LIN, committente TPV \"Trasporti Provinciali Valfonda (inventato)\")\n                modo per un dato particolare\n"
            NON_CONTIENE "modo OUT" "modo tachigrafo" "nessuna scelta" "scelta per il tipo"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-11-11)
kzero_prova(giornata_modo_uguale_senza_dati_particolari_json USCITA 0 FORMATO json SCHEMA giornata
            CONTIENE "\"modo\": \"riservato\""
            NON_CONTIENE "\"modo\": \"out\"" "\"modo\": \"nessuna\"" "\"modo\": \"tachigrafo\""
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-11-11 --formato json)
kzero_prova(giornata_modo_con_dati_particolari USCITA 0 FORMATO testo
            CONTIENE "servizi S-VAL-3 (tipo disabili, contratto CT-SCU, committente CVA \"Consorzio Valle Alta (inventato)\")\n                modo nessuna scelta, decide la legge (regime R-561)\n"
                     "servizi S-LIN-B610 (tipo linea, contratto CT-LIN, committente TPV \"Trasporti Provinciali Valfonda (inventato)\")\n                modo OUT, scelta per il tipo di servizio (regime R-561)\n"
            ARGOMENTI ${GIORNATA_DEMO} --data 2026-11-11 --includi-dati-particolari)
# K-013, persona in prestito (sabotaggio M4 del K-011): Gamma (pacchetto dei servizi) non ha scelte del tachigrafo per tipo.
# P-GAMMA-PRESTITO e' in prestito a Beta, che registra le linee con il tachigrafo per tipo: senza i dati particolari la riga fissa
# dei regimi per scelta c'e' per lei (la scelta per tipo e' dell'azienda di un suo turno) e il regime per scelta non compare; con
# i dati particolari si vede tutto. P-GAMMA, della stessa azienda e senza prestito, non ha la riga.
kzero_prova(ore_prestito_riga_dei_regimi_per_scelta USCITA 0 FORMATO testo
            CONTIENE "Persona P-GAMMA-PRESTITO, azienda GAMMA, rapporto riservato\n  Regimi seguiti per scelta dell'azienda: riservati (dato particolare; --includi-dati-particolari).\n"
                     "Modo delle corse: C-PRESTITO-1, C-PRESTITO-2: per un dato particolare."
            NON_CONTIENE "per scelta dell'azienda (tachigrafo" "Non valgono per legge" "tachigrafo come" "R-561"
            ARGOMENTI ore ${K012} --data 2026-11-26 --persona P-GAMMA-PRESTITO)
kzero_prova(ore_prestito_riga_dei_regimi_per_scelta_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"codice\": \"P-GAMMA-PRESTITO\"" "\"regimi_per_scelta\": \"riservato\""
            NON_CONTIENE "\"per_scelta\": true" "tachigrafo_per_scelta"
            ARGOMENTI ore ${K012} --data 2026-11-26 --persona P-GAMMA-PRESTITO --formato json)
kzero_prova(ore_prestito_con_i_dati_particolari USCITA 0 FORMATO testo
            CONTIENE "Modo delle corse: C-PRESTITO-1, C-PRESTITO-2: tachigrafo come preferenza, scelta per il tipo di servizio (regime R-561)."
                     "Regime R-561 per scelta dell'azienda (tachigrafo, non per legge) per guida e riposi: vale per scelta dell'azienda (tachigrafo) per tutte le corse."
                     "Non valgono per legge: R-561."
            NON_CONTIENE "Regimi seguiti per scelta dell'azienda: riservati" "Regimi che dipendono dal tipo"
            ARGOMENTI ore ${K012} --data 2026-11-26 --persona P-GAMMA-PRESTITO --includi-dati-particolari)
kzero_prova(ore_senza_prestito_nessuna_riga USCITA 0 FORMATO testo
            CONTIENE "Persona P-GAMMA, azienda GAMMA, rapporto riservato\n  Regimi che dipendono dal tipo di servizio delle corse: riservati"
                     "T-GAMMA (autista, servizio fisso), dalle 08:00 alle 12:00"
            NON_CONTIENE "Regimi seguiti per scelta"
            ARGOMENTI ore ${K012} --data 2026-11-26 --persona P-GAMMA)
kzero_prova(ore_senza_prestito_nessuna_riga_json USCITA 0 FORMATO json SCHEMA ore
            CONTIENE "\"codice\": \"P-GAMMA\"" "\"regimi_per_scelta\": null"
            ARGOMENTI ore ${K012} --data 2026-11-26 --persona P-GAMMA --formato json)
# La riga fissa c'e' anche nei giorni senza tachigrafo e per chi non lavora (Beta ha scelte del tachigrafo per tipo).
kzero_prova(ore_tachigrafo_per_tipo_riga_fissa USCITA 0 FORMATO testo
            CONTIENE "Persona P-B4, azienda BETA, rapporto riservato\n  Regimi seguiti per scelta dell'azienda: riservati (dato particolare; --includi-dati-particolari).\n  Regimi che dipendono dal tipo di servizio delle corse: riservati"
                     "--includi-dati-particolari).\n  Nessuna giornata di lavoro nel periodo."
            ARGOMENTI ore ${KZERO_DEMO} --data 2026-10-25 --persona P-B4)

# Turni (K-008), i due pacchetti rotti chiesti dal mandato. La reperibilita' notturna di P-C del mercoledi' finisce
# alle 07:30 invece che alle 06:30: il giovedi' della sostituzione P-C comincia il centro diurno alle 07:25.
kzero_rotto(rotto_persona_in_due_turni_a_cavallo_della_mezzanotte FORMATO testo
            MODIFICA IMPOSTA turni.json /turni/17/elementi/0/alle "\"31:30\""
            PROBLEMI "K-CTR-063|assegnazioni.json|/assegnazioni/2"
            CONTIENE "La persona P-C e' nel turno T-VAL-3 (Valfonda 3), che si sovrappone al turno T-REPERIBILE (Reperibilita' notturna) del giorno prima, a cavallo della mezzanotte, il 2026-10-22."
            NON_CONTIENE "Verdi Carlo")
kzero_rotto(rotto_persona_in_due_turni_a_cavallo_della_mezzanotte_json FORMATO json
            MODIFICA IMPOSTA turni.json /turni/17/elementi/0/alle "\"31:30\""
            PROBLEMI "K-CTR-063|assegnazioni.json|/assegnazioni/2")
# P-F senza la patente D: il minibus del suo turno (16 posti, lunghezza non scritta) la chiede. Un errore solo, con i
# 175 giorni di scuola raggruppati; quale abilitazione manca e' un dato personale.
kzero_rotto(rotto_autista_senza_abilitazione FORMATO testo MODIFICA TOGLI persone.json /persone/10/abilitazioni/1
            PROBLEMI "K-CTR-068|servizi_fissi.json|/servizi_fissi/4"
            CONTIENE "Nel turno T-SCUOLA-2 (Scuola 2) la persona P-F guida il mezzo ALFA-02 (AA 102 AA) senza un'abilitazione richiesta dalle norme (dati personali: riservati), in 175 giorni tra il 2026-09-14 e il 2027-06-11"
                     "1 errore, 32 avvisi."
            NON_CONTIENE "Moretti Luca" "serve una di")
kzero_rotto(rotto_autista_senza_abilitazione_json FORMATO json MODIFICA TOGLI persone.json /persone/10/abilitazioni/1
            PROBLEMI "K-CTR-068|servizi_fissi.json|/servizi_fissi/4")
# Senza la distrazione il mezzo di linea ALFA-05 non puo' fare la gita, che chiede l'uso noleggio. Sparisce anche
# l'avviso sulla distrazione che scade. K-014: gli usi richiesti dipendono dal tipo di servizio (dato particolare): di base
# l'errore si conta soltanto, con --includi-dati-particolari si vede.
kzero_rotto(rotto_mezzo_senza_uso_richiesto FORMATO testo MODIFICA TOGLI mezzi.json /mezzi/6/autorizzazioni_uso/0
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e 13 avvisi."
                     "1 errore, 31 avvisi."
            NON_CONTIENE "K-CTR-069" "chiede l'uso" "S-GITA")
kzero_prova(rotto_mezzo_senza_uso_richiesto_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA TOGLI mezzi.json /mezzi/6/autorizzazioni_uso/0
            PROBLEMI "K-CTR-069|turni.json|/turni/11/mezzo"
            CONTIENE "Nel turno T-GITA (Gita) il mezzo ALFA-05 (AA 105 AA) (uso LINEA) fa il servizio S-GITA (Gita della Pro Loco al lago di Lagobello), che chiede l'uso NCC, e non ha un'autorizzazione a quell'uso (distrazione), il 2026-11-15."
                     "1 errore, 31 avvisi."
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_prova(rotto_mezzo_senza_uso_richiesto_json USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA TOGLI mezzi.json /mezzi/6/autorizzazioni_uso/0
            PROBLEMI "K-CTR-069|turni.json|/turni/11/mezzo"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari --formato json)
# K-014: requisiti che dipendono dal tipo di servizio (le varianti del demo viste dall'arbitro). S-SCU-AM come servizio per
# disabili: R-TN chiede l'autorizzazione del committente CVA, che P-F e P-G non hanno (K-CTR-068). S-VAL-3 come scolastico: il
# vincolo di destinazione di ALFA-03 ammette solo i servizi per disabili (K-CTR-072). S-VAL-3 come linea: le norme chiedono
# l'uso LINEA (K-CTR-069). Senza i dati particolari, anche con i dati personali, si contano soltanto; con il parametro si vedono.
kzero_rotto(tipo_scu_am_disabili FORMATO testo MODIFICA IMPOSTA servizi.json /servizi/0/tipo "\"disabili\""
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 2 errori e 13 avvisi."
            NON_CONTIENE "K-CTR-068" "autorizzazione del committente")
kzero_prova(tipo_scu_am_disabili_dati_personali USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/0/tipo "\"disabili\""
            CONTIENE "\"errori\": 2" NON_CONTIENE "K-CTR-068" "autorizzazione del committente"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --formato json)
kzero_prova(tipo_scu_am_disabili_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/0/tipo "\"disabili\""
            PROBLEMI "K-CTR-068|servizi_fissi.json|/servizi_fissi/4" "K-CTR-068|servizi_fissi.json|/servizi_fissi/5"
            CONTIENE "Nel turno T-SCUOLA-2 (Scuola 2) la persona P-F guida per il servizio S-SCU-AM (Andata mattina Pradello - Valfonda, medie e primaria) senza l'autorizzazione del committente CVA"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_rotto(tipo_dis_scolastico FORMATO testo MODIFICA IMPOSTA servizi.json /servizi/3/tipo "\"scolastico\""
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e 12 avvisi."
            NON_CONTIENE "K-CTR-072" "vincolo di destinazione")
kzero_prova(tipo_dis_scolastico_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/tipo "\"scolastico\""
            PROBLEMI "K-CTR-072|turni.json|/turni/2/mezzo"
            CONTIENE "il mezzo ALFA-03 (AA 103 AA) fa il servizio S-VAL-3 (Servizio Valfonda 3), che il suo vincolo di destinazione non ammette"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_rotto(tipo_dis_linea FORMATO testo MODIFICA IMPOSTA servizi.json /servizi/3/tipo "\"linea\""
            NON_CONTIENE "K-CTR-069" "K-CTR-072" "chiede l'uso" "vincolo di destinazione")
kzero_prova(tipo_dis_linea_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/tipo "\"linea\""
            PROBLEMI "K-CTR-069|turni.json|/turni/2/mezzo" "K-CTR-072|turni.json|/turni/2/mezzo"
            CONTIENE "fa il servizio S-VAL-3 (Servizio Valfonda 3), che chiede l'uso LINEA"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# K-014, scelta A del supervisore: S-LIN-B610 come NCC chiede l'uso NCC, che ALFA-05 ha solo fino al 2027-06-30 (distrazione). Dopo,
# i turni con ALFA-05 restano senza mezzo: si vede che lo sono e in quali giorni (serve per lavorare), il perche' no, nemmeno con
# i dati personali (stesso testo e stessa posizione, il mezzo previsto, per ogni causa). Con i dati particolari si vede.
kzero_prova(tipo_lin_ncc_controlla USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/5/tipo "\"ncc\""
            PROBLEMI "K-CTR-079|mezzi.json|/mezzi/6"
            CONTIENE "Il turno T-PRIMO (Primo) e' senza mezzo in 44 giorni tra il 2027-07-01 e il 2027-08-31"
                     "il mezzo previsto ALFA-05 (AA 105 AA) non puo' farlo" " il motivo e' riservato"
            NON_CONTIENE "non vale. Rimedio" "K-CTR-079 (mezzi.json, /mezzi/6/autorizzazioni_uso/0)"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
kzero_prova(tipo_lin_ncc_controlla_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/5/tipo "\"ncc\""
            PROBLEMI "K-CTR-079|mezzi.json|/mezzi/6/autorizzazioni_uso/0"
            CONTIENE "l'autorizzazione del mezzo ALFA-05 (AA 105 AA) all'uso NCC (distrazione) non vale. Rimedio"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_prova(tipo_lin_ncc_giornata USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/5/tipo "\"ncc\""
            CONTIENE "Totali: 9 turni (nessuno scoperto, 3 senza mezzo)"
                     "Mezzo: nessuno - TURNO SENZA MEZZO: il mezzo previsto ALFA-05 (AA 105 AA) non puo' farlo" " il motivo e' riservato"
            NON_CONTIENE "distrazione" "non vale quel giorno"
            ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --includi-dati-personali)
kzero_prova(tipo_lin_ncc_giornata_json USCITA 0 FORMATO json SCHEMA giornata BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/5/tipo "\"ncc\""
            CONTIENE "\"senza_mezzo\": 3" "il mezzo previsto ALFA-05 (AA 105 AA) non puo' farlo"
            NON_CONTIENE "distrazione" "non vale quel giorno"
            ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --formato json)
kzero_prova(tipo_lin_ncc_giornata_dati_particolari USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/5/tipo "\"ncc\""
            CONTIENE "TURNO SENZA MEZZO: l'autorizzazione del mezzo ALFA-05 (AA 105 AA) all'uso NCC (distrazione) non vale quel giorno."
            ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --includi-dati-particolari)
# K-014: un servizio "altro" deve avere la descrizione del tipo (schema): l'errore di forma che dice che manca rivela il tipo di
# servizio, quindi di base si conta soltanto (un campo obbligatorio particolare che manca, variante 1 di K-CTR-007).
kzero_rotto(tipo_altro_senza_descrizione FORMATO testo MODIFICA IMPOSTA servizi.json /servizi/3/tipo "\"altro\""
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e nessun avviso."
            NON_CONTIENE "K-CTR-007" "tipo_descrizione")
kzero_prova(tipo_altro_senza_descrizione_dati_particolari USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/tipo "\"altro\""
            PROBLEMI "K-CTR-007|servizi.json|/servizi/3" CONTIENE "manca il campo obbligatorio 'tipo_descrizione'"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari --formato json)
# K-017, prova mancante C9 (controllo del K-014): un campo obbligatorio personale che manca (i ruoli di una persona, l'inizio di
# un'assenza) non rivela un valore: da' il suo messaggio come prima e non e' contato tra i problemi sui dati particolari (solo un
# campo particolare che manca lo e', variante 1 di K-CTR-007). Un problema contato soltanto non avrebbe il messaggio.
kzero_rotto(c9_ruoli_mancanti FORMATO testo MODIFICA TOGLI persone.json /persone/0/ruoli
            PROBLEMI "K-CTR-007|persone.json|/persone/0" CONTIENE "manca il campo obbligatorio 'ruoli'"
            NON_CONTIENE "Problemi sui dati particolari")
kzero_rotto(c9_ruoli_mancanti_json FORMATO json MODIFICA TOGLI persone.json /persone/0/ruoli
            PROBLEMI "K-CTR-007|persone.json|/persone/0"
            CONTIENE "manca il campo obbligatorio 'ruoli'")
kzero_rotto(c9_inizio_assenza_mancante FORMATO testo MODIFICA TOGLI assenze.json /assenze/0/dal
            CONTIENE "Errore K-CTR-007 (il punto preciso con --includi-dati-personali): Non rispetta lo schema: manca il campo obbligatorio 'dal'."
            NON_CONTIENE "Problemi sui dati particolari")
kzero_rotto(c9_inizio_assenza_mancante_json FORMATO json MODIFICA TOGLI assenze.json /assenze/0/dal
            CONTIENE "manca il campo obbligatorio 'dal'")
kzero_rotto(rotto_trasbordo_non_autorizzato FORMATO testo MODIFICA TOGLI luoghi.json /luoghi/16/trasbordo
            PROBLEMI "K-CTR-023|corse.json|/corse/4/passaggi/2/trasbordi/0" "K-CTR-023|corse.json|/corse/5/passaggi/3/trasbordi/0")
kzero_rotto(rotto_trasbordo_senza_meta FORMATO testo MODIFICA IMPOSTA corse.json /corse/5/passaggi/3/trasbordi/0/codice "\"T-02\""
            PROBLEMI "K-CTR-024|corse.json|/corse/4/passaggi/2/trasbordi/0" "K-CTR-024|corse.json|/corse/5/passaggi/3/trasbordi/0")
# La corsa che riceve arriva alle 08:24: con il margine di 3 minuti doveva esserci entro le 08:22.
kzero_rotto(rotto_trasbordo_in_ritardo FORMATO testo MODIFICA IMPOSTA corse.json /corse/5/passaggi/3/orario "\"08:24\""
            PROBLEMI "K-CTR-025|corse.json|/corse/5/passaggi/3/trasbordi/0" CONTIENE "entro le 08:22")
kzero_rotto(rotto_trasbordo_in_ritardo_json FORMATO json MODIFICA IMPOSTA corse.json /corse/5/passaggi/3/orario "\"08:24\""
            PROBLEMI "K-CTR-025|corse.json|/corse/5/passaggi/3/trasbordi/0")
kzero_rotto(rotto_trasbordo_luoghi_diversi FORMATO testo MODIFICA IMPOSTA corse.json /corse/5/passaggi/3/luogo "\"L-TRASB-CROCE\""
            PROBLEMI "K-CTR-026|corse.json|/corse/5/passaggi/3/trasbordi/0")
kzero_rotto(rotto_trasbordo_riparte_prima FORMATO testo MODIFICA IMPOSTA corse.json /corse/5/passaggi/3/partenza "\"08:22\""
            PROBLEMI "K-CTR-027|corse.json|/corse/5/passaggi/3/trasbordi/0")
kzero_rotto(rotto_coincidenza_da_aspettare FORMATO testo MODIFICA IMPOSTA corse.json /corse/7/coincidenze/0/orario "\"07:55\""
            PROBLEMI "K-CTR-028|corse.json|/corse/7/coincidenze/0")
kzero_rotto(rotto_coincidenza_da_garantire FORMATO testo MODIFICA IMPOSTA corse.json /corse/8/coincidenze/0/orario "\"24:10\""
            PROBLEMI "K-CTR-029|corse.json|/corse/8/coincidenze/0")
kzero_rotto(rotto_coincidenza_fuori_corsa FORMATO testo MODIFICA IMPOSTA corse.json /corse/7/coincidenze/0/luogo "\"F-SORGENTA\""
            PROBLEMI "K-CTR-030|corse.json|/corse/7/coincidenze/0")
kzero_rotto(rotto_conteggi_diversi_dai_passeggeri FORMATO testo
            MODIFICA IMPOSTA servizi.json /servizi/4/domanda/gruppi/0/fermate/0/salgono 5
            PROBLEMI "K-CTR-031|servizi.json|/servizi/4/domanda/gruppi/0/fermate/0")
kzero_rotto(rotto_lotto_con_altro_contratto FORMATO testo MODIFICA IMPOSTA gruppi_servizi.json /gruppi_servizi/0/servizi/2 "\"S-ASILO\""
            PROBLEMI "K-CTR-032|gruppi_servizi.json|/gruppi_servizi/0/servizi/2")
kzero_rotto(rotto_servizio_in_due_lotti FORMATO testo
            MODIFICA IMPOSTA gruppi_servizi.json /gruppi_servizi/1
                     "{\"codice\": \"LOTTO-3\", \"nome\": \"Lotto 3\", \"contratto\": \"CT-SCU\", \"servizi\": [\"S-VAL-3\"]}"
            PROBLEMI "K-CTR-033|gruppi_servizi.json|/gruppi_servizi/1/servizi/0")
kzero_rotto(rotto_gruppo_di_altro_servizio FORMATO testo MODIFICA IMPOSTA corse.json /corse/2/servizi/0 "\"S-ASILO\""
            PROBLEMI "K-CTR-034|corse.json|/corse/2/passaggi/1/persone/0")

# Lo stesso controllo con due regolamenti diversi da' esiti diversi: l'attesa di 20 minuti della scuola media
# va bene con R-TN (massimo 25) e non con R-INV (massimo 15); senza R-INV le superiori non hanno durata massima.
kzero_rotto(due_regolamenti_medie_con_r_inv FORMATO testo MODIFICA IMPOSTA contratti.json /contratti/0/regolamento "\"R-INV\""
            PROBLEMI "K-CTR-021|scuole.json|/scuole/0/orari/0/attesa_concordata"
            CONTIENE "(minuti concordati: 20; massimo: 15)" "(minuti concordati: 15; massimo: 10)")
kzero_prova(due_regolamenti_linee_con_r_tn USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA contratti.json /contratti/2/regolamento "\"R-TN\""
            PROBLEMI "K-CTR-037|servizi.json|/servizi/2/domanda/gruppi/0" CONTIENE "0 errori, 33 avvisi."
            ARGOMENTI controlla @PACCHETTO@)

# Gli avvisi non bloccano: uscita 0. Es. domanda 8 a una fermata, corse 7.
kzero_prova(avviso_domanda_diversa_dalle_corse USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/0/domanda/gruppi/0/fermate/2/salgono 8
            PROBLEMI "K-CTR-042|servizi.json|/servizi/0/domanda/gruppi/0/fermate/2"
            CONTIENE "secondo la domanda (8) non corrispondono a quelle caricate dalle corse del calendario CAL-SCUOLA-LV"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(avviso_mezzo_senza_costi USCITA 0 FORMATO json SCHEMA controlla BASE ${KZERO_DEMO}
            MODIFICA TOGLI mezzi.json /mezzi/0/costo_al_km PROBLEMI "K-CTR-044|mezzi.json|/mezzi/0"
            ARGOMENTI controlla @PACCHETTO@ --formato json)
kzero_prova(avviso_distrazione_che_scade USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA mezzi.json /mezzi/4/autorizzazioni_uso
                     "[{\"uso\": \"NCC\", \"ente\": \"Provincia\", \"riferimento\": \"n. 1\", \"dal\": \"2026-03-01\", \"al\": \"2027-02-28\"}]"
            PROBLEMI "K-CTR-050|mezzi.json|/mezzi/4/autorizzazioni_uso/0" CONTIENE "scade il 2027-02-28"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(avviso_mezzo_senza_uso USCITA 0 FORMATO json SCHEMA controlla BASE ${KZERO_DEMO}
            MODIFICA TOGLI mezzi.json /mezzi/5/uso PROBLEMI "K-CTR-051|mezzi.json|/mezzi/5"
            ARGOMENTI controlla @PACCHETTO@ --formato json)
# Dal K-011 senza le norme non vale nessuna legge sugli orari: il lavoro di P-A si conta senza regime (guida, altre mansioni e
# disponibilita' sul posto) e la domenica della gita supera le 10 ore al giorno del suo contratto (K-CTR-119, errore del
# piano, uscita 1). Prima: uscita 0.
kzero_prova(avviso_azienda_senza_norme USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA TOGLI aziende.json /aziende/0/norme PROBLEMI "K-CTR-052|pacchetto.json|/aziende/0" "K-CTR-119|persone.json|/persone/0"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(avviso_abilitazione_che_scade USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA persone.json /persone/2/abilitazioni/2/scadenza "\"2027-03-31\""
            PROBLEMI "K-CTR-050|persone.json|/persone/2"
            CONTIENE "Un'abilitazione o un'autorizzazione della persona P-C scade dentro il periodo del pacchetto"
            # Dal K-011 il 2027-03-31 (un mercoledi') compare come ultimo giorno di lavoro di P-C negli avvisi degli orari, che
            # mostrano i giorni del piano: si controlla che la scadenza non compaia come scadenza.
            NON_CONTIENE "CQC" "scade il 2027-03-31" "Verdi Carlo"
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(avviso_abilitazione_che_scade_dati_personali USCITA 0 FORMATO json SCHEMA controlla BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA persone.json /persone/2/abilitazioni/2/scadenza "\"2027-03-31\""
            PROBLEMI "K-CTR-050|persone.json|/persone/2/abilitazioni/2"
            CONTIENE "L'abilitazione CQC-P della persona P-C (Verdi Carlo) scade il 2027-03-31"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --formato json)
kzero_prova(avviso_file_non_riconosciuto USCITA 0 FORMATO testo BASE ${KZERO_DEMO}
            MODIFICA AGGIUNGI fermate.json "{}" PROBLEMI "K-CTR-008|fermate.json"
            ARGOMENTI controlla @PACCHETTO@)

# Classi dei dati nei messaggi di kzero controlla: di base il nome di una casa e il valore di un dato particolare
# non compaiono; con il parametro giusto si'.
kzero_rotto(classi_trasbordo_in_una_casa FORMATO testo MODIFICA IMPOSTA corse.json /corse/4/passaggi/2/luogo "\"PP-01\""
            PROBLEMI "K-CTR-023|corse.json|/corse/4/passaggi/2/trasbordi/0" CONTIENE "avviene in PP-01,"
            NON_CONTIENE "Casa Bianchi")
# PP-01 e' la casa di chi va al centro diurno: dal K-010 il nome si vede solo con anche i dati particolari.
kzero_prova(classi_trasbordo_in_una_casa_dati_personali USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA corse.json /corse/4/passaggi/2/luogo "\"PP-01\""
            PROBLEMI "K-CTR-023|corse.json|/corse/4/passaggi/2/trasbordi/0" CONTIENE "avviene in PP-01," NON_CONTIENE "Casa Bianchi"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --formato json)
kzero_prova(classi_trasbordo_in_una_casa_tutti_i_dati USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA corse.json /corse/4/passaggi/2/luogo "\"PP-01\""
            PROBLEMI "K-CTR-023|corse.json|/corse/4/passaggi/2/trasbordi/0" CONTIENE "PP-01 (Casa Bianchi)"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --includi-dati-particolari --formato json)
# Dal K-009 un problema che rivela un dato particolare (carrozzine, assistente, tipo "disabili") di base non si elenca:
# una riga sola, senza codice ne' posizione, con quanti errori e avvisi sono; il codice di uscita non cambia.
kzero_rotto(classi_carrozzine FORMATO testo MODIFICA IMPOSTA servizi.json /servizi/3/domanda/gruppi/0/fermate/0/carrozzine 0
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e 13 avvisi." " 1 errore, 32 avvisi."
            NON_CONTIENE "carrozzin" "K-CTR-031" "/servizi/3/domanda")
kzero_prova(classi_carrozzine_dati_particolari USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/domanda/gruppi/0/fermate/0/carrozzine 0
            PROBLEMI "K-CTR-031|servizi.json|/servizi/3/domanda/gruppi/0/fermate/0" CONTIENE "le persone sedute sulla carrozzina non corrispondono"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_rotto(classi_assistente FORMATO testo
            MODIFICA IMPOSTA servizi.json /servizi/3/domanda/gruppi/0/assistente_richiesto false
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e 13 avvisi."
            NON_CONTIENE "assistente" "Bianchi Luca" "K-CTR-047" "P-D1" "passeggeri")
kzero_prova(classi_assistente_dati_particolari USCITA 1 FORMATO json SCHEMA controlla RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/domanda/gruppi/0/assistente_richiesto false
            PROBLEMI "K-CTR-047|servizi.json|/servizi/3/domanda/gruppi/0/passeggeri/0"
            CONTIENE "ha bisogno dell'assistente a bordo, ma il gruppo G-VAL-3" NON_CONTIENE "Bianchi Luca"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari --formato json)
kzero_rotto(classi_valore_particolare_nello_schema FORMATO json
            MODIFICA IMPOSTA servizi.json /servizi/3/domanda/gruppi/0/tipo "\"disabili_gravi\""
            CONTIENE "\"problemi_riservati\": {\n    \"errori\": 1," NON_CONTIENE "disabili_gravi" "K-CTR-007" "/servizi/3")
kzero_prova(classi_valore_particolare_nello_schema_mostrato USCITA 1 FORMATO testo RESOCONTO BASE ${KZERO_DEMO}
            MODIFICA IMPOSTA servizi.json /servizi/3/domanda/gruppi/0/tipo "\"disabili_gravi\""
            PROBLEMI "K-CTR-007|servizi.json|/servizi/3/domanda/gruppi/0/tipo" CONTIENE "\"disabili_gravi\""
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)

# Errori nei parametri: uscita 2 e codice K-ERR, in testo e in JSON.
kzero_prova(senza_comando USCITA 2 FORMATO testo ERRORE K-ERR-001 ARGOMENTI)
kzero_prova(senza_comando_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-001 ARGOMENTI --formato json)
kzero_prova(parametro_prima_del_comando_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-001
            ARGOMENTI --formato json versione)
kzero_prova(comando_sconosciuto USCITA 2 FORMATO testo ERRORE K-ERR-002 ARGOMENTI pianifica)
kzero_prova(comando_sconosciuto_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-002
            ARGOMENTI pianifica --formato json)
if(NOT WIN32)
  # Un argomento che non e' UTF-8 viene ricopiato nel messaggio: il JSON deve restare valido.
  kzero_prova(comando_non_utf8_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-002
              ARGOMENTI "pianifica@FF@" --formato json)
endif()
kzero_prova(parametro_sconosciuto USCITA 2 FORMATO testo ERRORE K-ERR-003 ARGOMENTI versione --colore)
kzero_prova(parametro_di_altro_comando_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-003
            ARGOMENTI versione --includi-dati-personali --formato json)
kzero_prova(argomento_non_previsto USCITA 2 FORMATO testo ERRORE K-ERR-004 ARGOMENTI versione extra)
kzero_prova(due_comandi_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-004
            ARGOMENTI descrivi versione --formato json)
kzero_prova(valore_mancante USCITA 2 FORMATO testo ERRORE K-ERR-005 ARGOMENTI versione --formato)
kzero_prova(valore_vuoto USCITA 2 FORMATO testo ERRORE K-ERR-005 ARGOMENTI versione --formato=)
kzero_prova(valore_non_ammesso USCITA 2 FORMATO testo ERRORE K-ERR-006 ARGOMENTI versione --formato xml)
kzero_prova(parametro_ripetuto_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-007
            ARGOMENTI versione --formato json --formato json)
kzero_prova(interruttore_con_valore_json USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-008
            ARGOMENTI dimostrazione --includi-dati-personali=no --formato json)

# Errore interno: il risultato non si puo' scrivere (uscita su un disco sempre pieno).
if(EXISTS /dev/full)
  kzero_prova(uscita_non_scrivibile_json USCITA 3 FORMATO json SCHEMA errore ERRORE K-ERR-010 USCITA_SU /dev/full
              ARGOMENTI versione --formato json)
endif()

# --- Cassaforte dei dati personali (K-010) ---------------------------------------------------------------------------
# Copia congelata della versione 1 della cassaforte: il demo chiuso con il programma del K-010 (parametri di rilascio), con
# tre utenti. Le password di prova sono scritte qui (dati inventati): TITOLARE ha i dati personali e particolari, UFFICIO i
# soli personali, SALUTE i soli particolari. Le prove lavorano sempre su una copia (BASE), mai sulla cartella del repository.
set(KZERO_CASSAFORTE ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k010-cassaforte)
set(PW_TITOLARE "congelata per sempre nelle prove")
set(PW_UFFICIO "ufficio legge solo i dati personali")
set(PW_SALUTE "salute legge solo i dati particolari")
# kzero_cassaforte(<nome> <utente> USCITA ... ARGOMENTI <comando> ... ): kzero_prova su una copia della cassaforte, con la
# password dell'utente sull'ingresso standard e --password-da-ingresso in fondo agli argomenti.
function(kzero_cassaforte nome utente)
  cmake_parse_arguments(C "" "" "ARGOMENTI;INGRESSO_IN_PIU" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_CASSAFORTE} INGRESSO "${PW_${utente}}" ${C_INGRESSO_IN_PIU} ${C_UNPARSED_ARGUMENTS}
              ARGOMENTI ${C_ARGOMENTI} --utente ${utente} --password-da-ingresso)
endfunction()

# Versione 1 leggibile, permessi in ogni uscita: controlla per i tre tipi di utente, in testo e in JSON.
kzero_cassaforte(cassaforte_controlla_titolare TITOLARE USCITA 0 FORMATO testo PROBLEMI ${AVVISI_DEMO}
                 CONTIENE "Cassaforte aperta dall'utente TITOLARE (dati personali e particolari); conservazione dei dati fino al 2099-12-31."
                          # Dal K-011 la copia congelata (aziende, norme e persone versione 1) ha anche gli avvisi degli orari: le
                          # categorie di tempo non dette (2), i dipendenti senza nessuna legge sugli orari nei dati (8) e il
                          # contratto di P-A forse superato per le categorie presunte (5). Prima: 8 avvisi.
                          "248 valori personali e 37 particolari, nella cassaforte" " 0 errori, 24 avvisi."
                 NON_CONTIENE "Non verificato" "Bianchi" "Deambulatore"
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_controlla_titolare_json TITOLARE USCITA 0 FORMATO json SCHEMA controlla PROBLEMI ${AVVISI_DEMO}
                 CONTIENE "\"utente\": \"TITOLARE\"" "\"non_verificato\": []" "\"conservazione_scaduta\": false"
                 ARGOMENTI controlla @PACCHETTO@ --formato json)
kzero_cassaforte(cassaforte_controlla_titolare_tutti_i_dati TITOLARE USCITA 0 FORMATO testo PROBLEMI ${AVVISI_DEMO_COMPLETI}
                 CONTIENE "248 valori personali e 37 particolari, nella cassaforte: luoghi.json 25 personali"
                 ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --includi-dati-particolari)
# K-017: senza i dati particolari i controlli dei turni mostrano i problemi certi (qui K-CTR-078 e K-CTR-082) e contano soltanto
# quelli che dipendono dal tipo di servizio; K-CTR-068 (l'autorizzazione del committente, per tipo) e' tra questi. Aggiunta 1: sono
# problemi possibili, non errori dei dati.
kzero_cassaforte(cassaforte_controlla_ufficio UFFICIO USCITA 0 FORMATO testo
                 CONTIENE "Cassaforte aperta dall'utente UFFICIO (dati personali)"
                          "Non verificato (servono i dati particolari, che l'utente non puo' aprire)" "K-CTR-071"
                          "Controlli dei turni: si vedono i problemi certi" "problemi possibili (18 errori possibili e 5 avvisi possibili)"
                          "possono esserci o no; con i tipi veri anche nessuno" "Avviso K-CTR-078 (persone.json, /persone/1)"
                          "Avviso K-CTR-082 (servizi_fissi.json, /servizi_fissi/2)" " 0 errori, 7 avvisi."
                 NON_CONTIENE "servono i dati personali" "K-CTR-068" ${DATI_PERSONALI} ${DATI_PARTICOLARI}
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_controlla_ufficio_json UFFICIO USCITA 0 FORMATO json SCHEMA controlla
                 CONTIENE "\"servono\": \"particolari\"" "\"utente\": \"UFFICIO\"" "\"problemi_possibili_dei_turni\": {"
                 NON_CONTIENE "\"servono\": \"personali\""
                 ARGOMENTI controlla @PACCHETTO@ --formato json)
kzero_cassaforte(cassaforte_controlla_ufficio_dati_personali UFFICIO USCITA 0 FORMATO testo
                 CONTIENE "nella cassaforte: luoghi.json" "persone.json 161 personali e 0 particolari"
                          # K-017: il turno scoperto per un fatto certo si vede, il motivo no (scelta A del 5/11, K-014).
                          "il motivo non e' verificato (servono i dati particolari"
                 PROBLEMI "K-CTR-050|persone.json|/persone/2/abilitazioni/2" "K-CTR-078|persone.json|/persone/1"
                 NON_CONTIENE ${DATI_PERSONALI_LEGATI} ${DATI_PARTICOLARI} "K-CTR-078 (assenze.json" "e' assente"
                 ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
kzero_cassaforte(cassaforte_controlla_salute SALUTE USCITA 0 FORMATO testo
                 CONTIENE "Cassaforte aperta dall'utente SALUTE (dati particolari)"
                          "Non verificato (servono i dati personali, che l'utente non puo' aprire)"
                 NON_CONTIENE "servono i dati particolari" ${DATI_PERSONALI_LIBERI}
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_controlla_salute_json SALUTE USCITA 0 FORMATO json SCHEMA controlla
                 CONTIENE "\"servono\": \"personali\"" NON_CONTIENE "\"servono\": \"particolari\""
                 ARGOMENTI controlla @PACCHETTO@ --formato json --includi-dati-particolari)
# Parametri oltre i permessi: un errore chiaro, non un'uscita filtrata in silenzio.
kzero_cassaforte(cassaforte_ufficio_dati_particolari UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 CONTIENE "--includi-dati-particolari: l'utente UFFICIO non ha il permesso dei dati particolari"
                 ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_cassaforte(cassaforte_ufficio_dati_particolari_json UFFICIO USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-023
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --includi-dati-particolari --formato json)
kzero_cassaforte(cassaforte_salute_dati_personali SALUTE USCITA 2 FORMATO testo ERRORE K-ERR-023
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --includi-dati-personali)
# giornata nelle tre viste (tutti, persona, mezzo), per i tre tipi di utente, in testo e in JSON.
foreach(utente TITOLARE UFFICIO SALUTE)
  string(TOLOWER ${utente} u)
  if(utente STREQUAL "TITOLARE")
    set(nota_verifica NON_CONTIENE "Non verificato")
  else()
    set(nota_verifica CONTIENE "Non verificato (servono i dati")
  endif()
  foreach(vista tutti persona mezzo)
    set(scelta "")
    if(vista STREQUAL "persona")
      set(scelta --persona P-C)
    elseif(vista STREQUAL "mezzo")
      set(scelta --mezzo ALFA-03)
    endif()
    kzero_cassaforte(cassaforte_giornata_${u}_${vista} ${utente} USCITA 0 FORMATO testo ${nota_verifica}
                     NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI}
                     ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 ${scelta})
    kzero_cassaforte(cassaforte_giornata_${u}_${vista}_json ${utente} USCITA 0 FORMATO json SCHEMA giornata
                     CONTIENE "\"utente\": \"${utente}\"" NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI}
                     ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 ${scelta} --formato json)
  endforeach()
endforeach()
# kzero ore (K-011) per i tre tipi di utente, sulla copia congelata (versione 1: categorie dei tempi presunte). Chi non puo'
# aprire una classe legge "non verificato" (leggi, lavoro, rientri, problemi), mai un risultato fatto su dati mancanti.
kzero_cassaforte(cassaforte_ore_titolare TITOLARE USCITA 0 FORMATO testo
                 CONTIENE "Cassaforte aperta dall'utente TITOLARE (dati personali e particolari)." "Persona P-A, azienda ALFA"
                          "categoria presunta per"
                 NON_CONTIENE "Non verificato" "non verificati" ${DATI_PERSONALI} ${DATI_PARTICOLARI} ${DATI_PERSONALI_ORE_PERSONA}
                 ARGOMENTI ore @PACCHETTO@ --dal 2026-10-19 --al 2026-10-25)
kzero_cassaforte(cassaforte_ore_titolare_tutti_i_dati TITOLARE USCITA 0 FORMATO testo
                 # Le norme della versione 1 non hanno regimi: nessuna legge sugli orari, mai "regolare".
                 CONTIENE "Persona P-A (Rossi Mario), azienda ALFA, rapporto dipendente tempo pieno"
                          "Nessuna legge sugli orari nei dati per questo caso: gli orari di questo giorno non si giudicano (non vuol dire \"regolare\")."
                 ARGOMENTI ore @PACCHETTO@ --dal 2026-10-19 --al 2026-10-25 --includi-dati-personali --includi-dati-particolari)
foreach(utente UFFICIO SALUTE)
  string(TOLOWER ${utente} u)
  if(utente STREQUAL "UFFICIO")
    set(manca particolari)
  else()
    set(manca personali)
  endif()
  kzero_cassaforte(cassaforte_ore_${u} ${utente} USCITA 0 FORMATO testo
                   CONTIENE "Non verificato (servono i dati ${manca}):"
                            "Leggi, lavoro e rientri: non verificati (servono insieme i dati personali e quelli particolari)."
                   NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI} ${DATI_PERSONALI_ORE_PERSONA} "Problemi degli orari"
                   ARGOMENTI ore @PACCHETTO@ --dal 2026-10-19 --al 2026-10-25)
  kzero_cassaforte(cassaforte_ore_${u}_json ${utente} USCITA 0 FORMATO json SCHEMA ore
                   CONTIENE "\"servono\": \"${manca}\"" "\"regimi\": null" "\"problemi\": null" "\"utente\": \"${utente}\""
                   NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI} ${DATI_PERSONALI_ORE_PERSONA}
                   ARGOMENTI ore @PACCHETTO@ --dal 2026-10-19 --al 2026-10-25 --formato json)
endforeach()
kzero_cassaforte(cassaforte_ore_ufficio_dati_personali UFFICIO USCITA 0 FORMATO testo
                 CONTIENE "Persona P-A (Rossi Mario), azienda ALFA, rapporto dipendente tempo pieno" "non verificati"
                 NON_CONTIENE ${DATI_PARTICOLARI} "Regime R-L138"
                 ARGOMENTI ore @PACCHETTO@ --dal 2026-10-19 --al 2026-10-25 --includi-dati-personali)
kzero_cassaforte(cassaforte_ore_ufficio_dati_particolari UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 ARGOMENTI ore @PACCHETTO@ --data 2026-10-22 --includi-dati-particolari)
kzero_cassaforte(cassaforte_ore_salute_dati_personali SALUTE USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-023
                 ARGOMENTI ore @PACCHETTO@ --data 2026-10-22 --includi-dati-personali --formato json)
# LegameSensibile segue i permessi: chi ha i soli dati personali non legge mai il nome o la casa di chi va al centro, ne'
# senza ne' con --includi-dati-personali; il centro si vede sempre.
kzero_cassaforte(cassaforte_giornata_mezzo_ufficio_dati_personali UFFICIO USCITA 0 FORMATO testo
                 CONTIENE "08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3" "07:52  PP-01  salgono 1"
                          "Persona: P-C Verdi Carlo"
                 NON_CONTIENE ${DATI_PERSONALI_LEGATI} ${DATI_PARTICOLARI} "riservato  scendono"
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --mezzo ALFA-03 --includi-dati-personali)
kzero_cassaforte(cassaforte_giornata_mezzo_ufficio_senza_parametri UFFICIO USCITA 0 FORMATO testo
                 CONTIENE "08:52  L-CENTRO  Valfonda, Centro diurno Il Faro  scendono 3" "07:52  PP-01  salgono 1"
                 NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI}
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --mezzo ALFA-03)
kzero_cassaforte(cassaforte_giornata_mezzo_titolare_tutti_i_dati TITOLARE USCITA 0 FORMATO testo
                 CONTIENE "07:52  PP-01  Casa Bianchi" "Valfonda, Centro diurno Il Faro"
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --mezzo ALFA-03 --includi-dati-personali --includi-dati-particolari)

# Comandi della cassaforte.
kzero_cassaforte(cassaforte_cassaforte TITOLARE USCITA 0 FORMATO testo
                 CONTIENE "Utenti: TITOLARE (dati personali e particolari), UFFICIO (dati personali), SALUTE (dati particolari)."
                          "Valori: 248 personali e 37 particolari (mai mostrati qui)." "conservazione fino al 2099-12-31"
                 ARGOMENTI cassaforte @PACCHETTO@)
kzero_cassaforte(cassaforte_cassaforte_json UFFICIO USCITA 0 FORMATO json SCHEMA cassaforte
                 CONTIENE "\"comando\": \"cassaforte\"" "\"generazione\": 1"
                 ARGOMENTI cassaforte @PACCHETTO@ --formato json)
kzero_cassaforte(cassaforte_registro TITOLARE USCITA 0 FORMATO testo VARIABILI
                 CONTIENE "1. ORA  TITOLARE  chiudi  aperte: dati personali e particolari; mostrate: nessuna; pacchetto chiuso"
                          "2. ORA  TITOLARE  aggiungi-utente" "4. ORA  TITOLARE  registro"
                 ARGOMENTI registro @PACCHETTO@)
kzero_cassaforte(cassaforte_registro_json SALUTE USCITA 0 FORMATO json SCHEMA registro VARIABILI
                 CONTIENE "\"catena_controllata\": true" "\"classi_aperte\": [\n        \"particolari\"\n      ]"
                 ARGOMENTI registro @PACCHETTO@ --formato json)
# Il registro dopo una giornata: utente, comando, classi aperte e mostrate, nessun dato.
kzero_cassaforte(cassaforte_registro_dopo_giornata UFFICIO USCITA 0 FORMATO testo VARIABILI
                 PREPARA giornata @PACCHETTO@ --data 2026-10-22 --mezzo ALFA-03 --includi-dati-personali --utente UFFICIO
                         --password-da-ingresso
                 PREPARA_INGRESSO "${PW_UFFICIO}"
                 CONTIENE "4. ORA  UFFICIO  giornata  aperte: dati personali; mostrate: dati personali; giornata del 2026-10-22, mezzo ALFA-03"
                 NON_CONTIENE ${DATI_PERSONALI} ${DATI_PARTICOLARI}
                 ARGOMENTI registro @PACCHETTO@)

# --- Elenco utenti del committente (K-019) ---------------------------------------------------------------------------
# Il pacchetto di prova chiuso e i file Excel (da testo) si preparano una volta; ogni prova lavora su una copia (BASE).
set(KZERO_K019 ${CMAKE_CURRENT_BINARY_DIR}/k019)
set(PW_K019 "una frase lunga per l'elenco di prova")
add_test(NAME elenco.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DSORGENTI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DUSCITA=${KZERO_K019}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k019.cmake)
set_tests_properties(elenco.prepara PROPERTIES FIXTURES_SETUP k019 LABELS programma)
function(kzero_elenco nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K019}/chiuso INGRESSO "${PW_K019}" ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k019)
endfunction()
set(K019_LEGGI --profilo PR-CVA --anno-scolastico 2026-2027 --elenco completo)
kzero_elenco(elenco_anteprima USCITA 0 FORMATO testo
             CONTIENE "Anteprima (niente e' stato scritto" "Utenti: 5 nuovi, 0 cambiati, 0 invariati, 0 usciti." "Avviso K-CTR-152: Riga 6"
             NON_CONTIENE "ROSSI" "VERDI" "via Roma" "000 0000" "riga gialla"
             ARGOMENTI leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI})
kzero_elenco(elenco_anteprima_json USCITA 0 FORMATO json SCHEMA elenco
             CONTIENE "\"scritto\": false" "\"nuovi\": 5" "\"nome\": null"
             NON_CONTIENE "ROSSI" "VERDI"
             ARGOMENTI leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --formato json)
kzero_elenco(elenco_seconda_lettura USCITA 0 FORMATO testo
             PREPARA leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE
                     --password-da-ingresso
             PREPARA_INGRESSO "${PW_K019}"
             CONTIENE "Utenti: 0 nuovi, 3 cambiati, 1 invariati, 1 usciti." "U-000001 \"ROSSI ANNA\" (riga 2): cambiato (casa)."
                      "U-000002 \"VERDI LUCA\" (riga 3): cambiato (stato, nota)." "U-000005 \"GIALLI PAOLO\": uscito"
             ARGOMENTI leggi-elenco ${KZERO_K019}/seconda-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --includi-dati-personali)
kzero_elenco(elenco_scrittura_json USCITA 0 FORMATO json SCHEMA elenco
             CONTIENE "\"scritto\": true" "\"generazione\": 2"
             ARGOMENTI leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --scrivi @PACCHETTO@ --formato json)
kzero_elenco(elenco_sblocco_json USCITA 0 FORMATO json SCHEMA sblocco
             PREPARA leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE
                     --password-da-ingresso
             PREPARA_INGRESSO "${PW_K019}"
             CONTIENE "\"azione\": \"aggiunto\"" "\"sblocchi_restanti\": 1"
             ARGOMENTI sblocco @PACCHETTO@ --utente-elenco U-000002 --tratta RP --riferimento "mail del consorzio del 10/11"
                       --data 2026-11-10 --scrivi @PACCHETTO@ --formato json)
kzero_elenco(elenco_scrivi_altra_cartella USCITA 2 FORMATO testo ERRORE K-ERR-046
             ARGOMENTI leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --scrivi @NUOVA@)
# Un file che non e' un .xlsx (qui il testo da cui le prove costruiscono il file Excel): niente si apre, nemmeno la password.
kzero_elenco(elenco_file_non_xlsx USCITA 1 FORMATO json SCHEMA errore ERRORE K-ERR-042
             ARGOMENTI leggi-elenco ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco/prima-lettura.tsv @PACCHETTO@ ${K019_LEGGI} --formato json)
# K-020: modifiche a mano dell'elenco. I campi sull'ingresso standard, dopo la password (RIGHE).
function(kzero_elenco_a_mano nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K019}/chiuso INGRESSO "${PW_K019}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k019)
endfunction()
set(K020_RIF --riferimento "mail del committente del 12/11" --data 2026-11-12)
set(K020_LETTO PREPARA leggi-elenco ${KZERO_K019}/prima-lettura.xlsx @PACCHETTO@ ${K019_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE
               --password-da-ingresso PREPARA_INGRESSO "${PW_K019}")
kzero_elenco_a_mano(elenco_aggiungi USCITA 0 FORMATO testo
                    RIGHE "nome: ORSA PROVA" "scuola: Scuola primaria Valfonda" "stato: ATTIVO" "percorsi: AM/ALFA"
                    CONTIENE "Anteprima (niente e' stato scritto" "Utente aggiunto a mano all'elenco: U-000001 (committente CVA)"
                             "nome: (riservato: --includi-dati-personali)." "Avviso K-CTR-154"
                    NON_CONTIENE "ORSA"
                    ARGOMENTI aggiungi-in-elenco @PACCHETTO@ --profilo PR-CVA --anno-scolastico 2026-2027 ${K020_RIF})
kzero_elenco_a_mano(elenco_aggiungi_json USCITA 0 FORMATO json SCHEMA modifica_elenco
                    RIGHE "nome: ORSA PROVA" "scuola: Scuola primaria Valfonda" "stato: ATTIVO" "percorsi: AM/ALFA"
                    CONTIENE "\"azione\": \"aggiunto\"" "\"utente_elenco\": \"U-000006\"" "\"scritto\": true" "\"nome\": null"
                    NON_CONTIENE "ORSA"
                    ${K020_LETTO}
                    ARGOMENTI aggiungi-in-elenco @PACCHETTO@ --profilo PR-CVA ${K020_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_elenco_a_mano(elenco_cambia_casa_json USCITA 0 FORMATO json SCHEMA modifica_elenco
                    RIGHE "comune: Pradello" "frazione: Croce" "via: via dei Larici" "civico: 23"
                    CONTIENE "\"azione\": \"cambiato\"" "\"campo\": \"casa\"" "\"valore_di_prima\": \"ricordato\"" "K-CTR-153"
                    NON_CONTIENE "Larici" "via Roma"
                    ${K020_LETTO}
                    ARGOMENTI cambia-in-elenco @PACCHETTO@ --utente-elenco U-000001 ${K020_RIF} --formato json)
kzero_elenco_a_mano(elenco_togli_json USCITA 0 FORMATO json SCHEMA modifica_elenco
                    CONTIENE "\"azione\": \"tolto\"" "\"sblocchi\": 0" "K-CTR-155"
                    ${K020_LETTO}
                    ARGOMENTI togli-da-elenco @PACCHETTO@ --utente-elenco U-000004 ${K020_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_elenco_a_mano(elenco_campi_scritti_male USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050
                    RIGHE "nome: ORSA PROVA" "telefono: 000 0000001"
                    NON_CONTIENE "ORSA" "0000001"
                    ARGOMENTI aggiungi-in-elenco @PACCHETTO@ --profilo PR-CVA --anno-scolastico 2026-2027 ${K020_RIF} --formato json)
kzero_elenco_a_mano(elenco_modifica_senza_riferimento USCITA 2 FORMATO testo ERRORE K-ERR-013
                    ARGOMENTI togli-da-elenco @PACCHETTO@ --utente-elenco U-000004 --data 2026-11-12)

# --- Schede dei servizi (K-021) -----------------------------------------------------------------------------------------
set(KZERO_K021 ${CMAKE_CURRENT_BINARY_DIR}/k021)
set(PW_K021 "una frase lunga per le schede di prova")
add_test(NAME schede.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DSORGENTI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k021-schede
                 -DUSCITA=${KZERO_K021} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k021.cmake)
set_tests_properties(schede.prepara PROPERTIES FIXTURES_SETUP k021 LABELS programma)
function(kzero_schede nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K021}/chiuso INGRESSO "${PW_K021}" ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k021)
endfunction()
set(K021_LEGGI --profilo PS-CVA --contratto CT-SCU --data 2026-11-16 --riferimento "mail del committente")
kzero_schede(schede_senza_scelta USCITA 0 FORMATO testo
             CONTIENE "Anteprima (niente e' stato scritto" "senza la scelta della data" "Errore K-CTR-162: Scheda 4000123/3"
                      "Errore K-CTR-160: Scheda 4000125/2"
             ARGOMENTI leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ ${K021_LEGGI})
kzero_schede(schede_scrittura_json USCITA 0 FORMATO json SCHEMA schede
             CONTIENE "\"scritto\": true" "\"nuove\": 2" "\"ferme\": 1" "\"particolari\": null"
             NON_CONTIENE "\"pedana_obbligatoria\""
             ARGOMENTI leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ ${K021_LEGGI} --validita attivazione --scrivi @PACCHETTO@
                       --formato json)
kzero_schede(schede_particolari_json USCITA 0 FORMATO json SCHEMA schede
             CONTIENE "\"pedana_obbligatoria\": false" "\"tipo\": \"scolastico\""
             ARGOMENTI leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ ${K021_LEGGI} --validita attivazione
                       --includi-dati-particolari --formato json)
kzero_schede(schede_togli_json USCITA 0 FORMATO json SCHEMA togli_scheda
             PREPARA leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ ${K021_LEGGI} --validita attivazione --scrivi @PACCHETTO@
                     --utente TITOLARE --password-da-ingresso
             PREPARA_INGRESSO "${PW_K021}"
             CONTIENE "\"scheda\": \"SCH-4000124-1\"" "\"scheda_tolta\": true" "\"scritto\": true"
             ARGOMENTI togli-scheda @PACCHETTO@ --scheda SCH-4000124-1 --riferimento "scheda copiata per errore" --data 2026-11-17
                       --scrivi @PACCHETTO@ --formato json)
kzero_schede(schede_contratto_sbagliato USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-052
             ARGOMENTI leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ --profilo PS-CVA --contratto CT-LIN --data 2026-11-16
                       --riferimento "mail" --formato json)
kzero_schede(schede_validita_sbagliata USCITA 2 FORMATO testo ERRORE K-ERR-053
             ARGOMENTI leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ ${K021_LEGGI} --validita domani)
kzero_schede(schede_controlla USCITA 0 FORMATO testo
             PREPARA leggi-schede ${KZERO_K021}/tre-schede.xlsx @PACCHETTO@ ${K021_LEGGI} --validita attivazione --scrivi @PACCHETTO@
                     --utente TITOLARE --password-da-ingresso
             PREPARA_INGRESSO "${PW_K021}"
             NON_CONTIENE "K-CTR-170" "K-CTR-174"
             ARGOMENTI controlla @PACCHETTO@)

# --- Interruzioni e coincidenze delle schede (K-023) ---------------------------------------------------------------------
set(KZERO_K023 ${CMAKE_CURRENT_BINARY_DIR}/k023)
add_test(NAME schede23.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DSORGENTI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k023-schede
                 -DUSCITA=${KZERO_K023} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k023.cmake)
set_tests_properties(schede23.prepara PROPERTIES FIXTURES_SETUP k023 LABELS programma)
function(kzero_schede23 nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K023}/chiuso INGRESSO "${PW_K021}" ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k023)
endfunction()
set(K023_LEGGI --profilo PS-CVA-H --contratto CT-SCU --data 2026-11-16 --riferimento "mail del committente" --validita attivazione)
kzero_schede23(schede_interruzioni_e_coincidenze USCITA 0 FORMATO testo
               CONTIENE "Schede: 3 nuove" "Righe: 3 schede, 7 fermate, 0 date, 3 interruzioni."
                        "Interruzioni (il servizio non si fa): dal 2026-12-23 al 2027-01-06, dal 2027-02-15 al 2027-02-19, dal 2027-03-29 al 2027-04-02."
                        "Avviso K-CTR-176: Scheda 4000502/1: la corsa finisce al punto di trasbordo L-TRASB-PONTE"
               NON_CONTIENE "K-CTR-160" "K-CTR-163" "Errore"
               ARGOMENTI leggi-schede ${KZERO_K023}/k023.xlsx @PACCHETTO@ ${K023_LEGGI} --scrivi @PACCHETTO@)
kzero_schede23(schede_interruzioni_json USCITA 0 FORMATO json SCHEMA schede
               CONTIENE "\"schema_versione\": 5" "\"scelta_scheda_non_usata\": false" "\"interruzioni\": 3" "\"dal\": \"2026-12-23\"" "K-CTR-176"
               ARGOMENTI leggi-schede ${KZERO_K023}/k023.xlsx @PACCHETTO@ ${K023_LEGGI} --formato json)
kzero_schede23(schede23_controlla USCITA 0 FORMATO testo
               PREPARA leggi-schede ${KZERO_K023}/k023.xlsx @PACCHETTO@ ${K023_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE
                       --password-da-ingresso
               PREPARA_INGRESSO "${PW_K021}"
               NON_CONTIENE "Errore" "K-CTR-170" "K-CTR-174"
               ARGOMENTI controlla @PACCHETTO@)

# --- Tipo di servizio per scheda (K-024) ---------------------------------------------------------------------------------------
set(KZERO_K024 ${CMAKE_CURRENT_BINARY_DIR}/k024)
add_test(NAME schede24.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DSCHEDE21=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k021-schede
                 -DSORGENTI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k024-schede -DSCHEDE25=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k025-schede
                 -DUSCITA=${KZERO_K024} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k024.cmake)
set_tests_properties(schede24.prepara PROPERTIES FIXTURES_SETUP k024 LABELS programma)
set(PW_K024_PERSONALI "un'altra frase lunga per chi vede i dati personali")
function(kzero_schede24 nome)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K021}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K024}/chiuso INGRESSO "${E_PW}" ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k024)
endfunction()
set(K024_LEGGI --profilo PS-CVA --contratto CT-SCU --data 2026-11-16 --riferimento "mail del committente" --validita attivazione)
kzero_schede24(schede_tipo_per_scheda USCITA 0 FORMATO testo
               CONTIENE "Schede: 4 nuove"
                        "Tipo disabili, gruppo disabili (regola RT-1 del profilo), disabili a bordo 1, pedana obbligatoria si'"
                        "Tipo scolastico, gruppo studenti (tipo del profilo), disabili a bordo 0"
                        "Avviso K-CTR-177: Scheda 4000603/1: a bordo ci sono 1 disabile su 8 persone, ma il servizio e' scolastico"
                        "Avviso K-CTR-177: Scheda 4000604/1: il servizio e' per disabili, ma la scheda scrive 0 disabili a bordo"
               NON_CONTIENE "K-CTR-160" "Errore"
               ARGOMENTI leggi-schede ${KZERO_K024}/k024.xlsx @PACCHETTO@ ${K024_LEGGI} --includi-dati-particolari --scrivi @PACCHETTO@)
kzero_schede24(schede_tipo_senza_particolari USCITA 0 FORMATO testo
               CONTIENE "Schede: 4 nuove" "2 problemi sui dati particolari (salute), non elencati"
               NON_CONTIENE "Tipo disabili" "Tipo scolastico" "RT-1" "regola" "disabili a bordo" "K-CTR-177"
               ARGOMENTI leggi-schede ${KZERO_K024}/k024.xlsx @PACCHETTO@ ${K024_LEGGI})
kzero_schede24(schede_tipo_json USCITA 0 FORMATO json SCHEMA schede
               CONTIENE "\"schema_versione\": 5" "\"regola\": \"RT-1\"" "\"da\": \"regola\"" "\"disabili\": 1" "K-CTR-177"
               ARGOMENTI leggi-schede ${KZERO_K024}/k024.xlsx @PACCHETTO@ ${K024_LEGGI} --includi-dati-particolari --formato json)
kzero_schede24(schede24_controlla_titolare USCITA 0 FORMATO testo
               PREPARA leggi-schede ${KZERO_K024}/k024.xlsx @PACCHETTO@ ${K024_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE
                       --password-da-ingresso
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "Avviso K-CTR-177 (schede_servizi.json, /schede/2/versioni/0): Scheda SCH-4000603-1"
                        "Avviso K-CTR-177 (schede_servizi.json, /schede/3/versioni/0): Scheda SCH-4000604-1"
               NON_CONTIENE "Errore" "K-CTR-170" "K-CTR-174" "K-CTR-178"
               ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_schede24(schede24_controlla_personali USCITA 0 FORMATO testo UTENTE PERSONALI PW "${PW_K024_PERSONALI}"
               PREPARA leggi-schede ${KZERO_K024}/k024.xlsx @PACCHETTO@ ${K024_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE
                       --password-da-ingresso
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "Cassaforte aperta dall'utente PERSONALI (dati personali)" "K-CTR-171, K-CTR-177, K-CTR-199, K-CTR-210, K-CTR-211, K-CTR-215, K-CTR-220, K-CTR-222, K-CTR-231, K-CTR-232, K-CTR-233, K-CTR-234, K-CTR-236, K-CTR-242, K-CTR-249)"
               NON_CONTIENE "Errore" "Avviso K-CTR-177" "RT-1" "disabile su"
               ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
# --- Rilettura delle schede (K-025): lo stesso pacchetto del K-024, il file delle quattro schede di tests/esempi/k025-schede -------------
set(K025_PRIMA leggi-schede ${KZERO_K024}/k025.xlsx @PACCHETTO@ ${K024_LEGGI} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso)
set(K025_RILEGGI leggi-schede ${KZERO_K024}/k025.xlsx @PACCHETTO@ --profilo PS-CVA --contratto CT-SCU --data 2026-12-16
                 --riferimento "file intero di dicembre")
kzero_schede24(schede25_rilettura USCITA 0 FORMATO testo
               PREPARA ${K025_PRIMA}
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "Schede: 0 nuove, 0 versioni nuove, 4 uguali (niente da fare), 0 ferme, 0 senza la scelta della data."
                        "Schede uguali all'ultima versione: 4. Niente da fare, e i loro avvisi non si ripetono a ogni lettura"
                        "4000703/1 (riga 4): uguale alla versione 1 della scheda SCH-4000703-1: niente da fare (la scelta --validita-scheda"
               NON_CONTIENE "Avviso K-CTR" "Errore" "K-CTR-162" "K-CTR-165"
               ARGOMENTI ${K025_RILEGGI} --validita-scheda "4000703/1=2027-01-11" --scrivi @PACCHETTO@)
kzero_schede24(schede25_rilettura_json USCITA 0 FORMATO json SCHEMA schede
               PREPARA ${K025_PRIMA}
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "\"schema_versione\": 5" "\"uguali\": 4" "\"scelta_scheda_non_usata\": true" "\"problemi\": []"
               ARGOMENTI ${K025_RILEGGI} --validita-scheda "4000703/1=2027-01-11" --formato json)
kzero_schede24(schede25_scelta_non_nel_file USCITA 2 FORMATO testo ERRORE K-ERR-056
               ARGOMENTI ${K025_RILEGGI} --validita-scheda "4000730/1=2027-01-11")
kzero_schede24(schede25_controlla USCITA 0 FORMATO testo
               PREPARA ${K025_PRIMA}
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "Avviso K-CTR-163 (schede_servizi.json, /schede/2/versioni/0): Scheda SCH-4000703-1 (versione 1): Tot Giorni e' 170"
                        "Avviso K-CTR-176 (schede_servizi.json, /schede/1/versioni/0): Scheda SCH-4000702-1 (versione 1): la corsa finisce al punto di trasbordo"
               NON_CONTIENE "Errore" "K-CTR-170" "K-CTR-174" "K-CTR-177"
               ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)

# --- Mezzo della scheda (K-026): il pacchetto con i profili alla versione 4 di tests/esempi/k026-schede e le tre schede di prova -------------
set(KZERO_K026 ${CMAKE_CURRENT_BINARY_DIR}/k026)
add_test(NAME schede26.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DESEMPI=${CMAKE_CURRENT_SOURCE_DIR}/esempi
                 -DUSCITA=${KZERO_K026} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k026.cmake)
set_tests_properties(schede26.prepara PROPERTIES FIXTURES_SETUP k026 LABELS programma)
function(kzero_schede26 nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K026}/chiuso INGRESSO "${PW_K021}" ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k026)
endfunction()
set(K026_LEGGI --contratto CT-SCU --data 2026-11-16 --riferimento "mail del committente")
set(K026_PRIMA leggi-schede ${KZERO_K026}/k026.xlsx @PACCHETTO@ --profilo PS-CVA ${K026_LEGGI} --validita attivazione --scrivi @PACCHETTO@
               --utente TITOLARE --password-da-ingresso)
kzero_schede26(schede26_mezzo USCITA 0 FORMATO testo
               CONTIENE "Schede: 3 nuove"
                        "     Mezzo della scheda: \"AA 101-AA\" = ALFA-01 (AA 101 AA, 16 posti)."
                        "     Mezzo della scheda: \"ZZ 999 ZZ\", non riconosciuto (K-CTR-180, sotto)."
                        "     Mezzo della scheda: non scritto."
                        "Avviso K-CTR-180: Scheda 4000802/1: il mezzo scritto \"ZZ 999 ZZ\" non e' la targa di nessun mezzo"
                        "il mezzo della scheda, ALFA-01 (AA 101 AA), ne ha 16"
               NON_CONTIENE "K-CTR-160" "Errore"
               ARGOMENTI leggi-schede ${KZERO_K026}/k026.xlsx @PACCHETTO@ --profilo PS-CVA ${K026_LEGGI} --validita attivazione
                         --scrivi @PACCHETTO@)
kzero_schede26(schede26_mezzo_json USCITA 0 FORMATO json SCHEMA schede
               CONTIENE "\"schema_versione\": 5" "\"mezzi_aggiunti\": 0" "\"scritto\": \"AA 101-AA\"" "\"codice\": \"ALFA-01\"" "K-CTR-180"
               ARGOMENTI leggi-schede ${KZERO_K026}/k026.xlsx @PACCHETTO@ --profilo PS-CVA ${K026_LEGGI} --validita attivazione
                         --formato json)
kzero_schede26(schede26_senza_colonna USCITA 0 FORMATO testo
               PREPARA ${K026_PRIMA}
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "Schede: 0 nuove, 0 versioni nuove, 3 uguali (niente da fare), 0 ferme, 0 senza la scelta della data."
               NON_CONTIENE "aggiunto" "Avviso K-CTR" "Errore" "Mezzo della scheda:"
               ARGOMENTI leggi-schede ${KZERO_K026}/k026.xlsx @PACCHETTO@ --profilo PS-CVA-SM --contratto CT-SCU --data 2026-12-16
                         --riferimento "file intero di dicembre" --scrivi @PACCHETTO@)
kzero_schede26(schede26_colonna_aggiunta_json USCITA 0 FORMATO json SCHEMA schede
               PREPARA leggi-schede ${KZERO_K026}/k026.xlsx @PACCHETTO@ --profilo PS-CVA-SM ${K026_LEGGI} --validita attivazione
                       --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "\"uguali\": 3" "\"mezzi_aggiunti\": 2" "\"aggiunto\": true" "K-CTR-180" "K-CTR-171"
               ARGOMENTI leggi-schede ${KZERO_K026}/k026.xlsx @PACCHETTO@ --profilo PS-CVA --contratto CT-SCU --data 2026-12-16
                         --riferimento "file intero di dicembre" --formato json)
kzero_schede26(schede26_mezzo_cambiato USCITA 0 FORMATO testo
               PREPARA ${K026_PRIMA}
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "4000801/1 (riga 2): versione nuova 2 della scheda SCH-4000801-1, vale dal 2026-12-01 al 2027-06-30"
                        "     Cambia mezzo: prima AA 101-AA (ALFA-01); dopo AA 104 AA (ALFA-04)."
                        "     Mezzo della scheda: \"AA 104 AA\" = ALFA-04 (AA 104 AA, 4 posti)."
                        "Avviso K-CTR-171: Corsa C-4000801-1 (4000801/1 Andata Mattino)"
               NON_CONTIENE "Corsa C-4000801-1-V2" "Errore"
               ARGOMENTI leggi-schede ${KZERO_K026}/k026-cambiato.xlsx @PACCHETTO@ --profilo PS-CVA --contratto CT-SCU --data 2026-11-30
                         --riferimento "mail del committente del 30/11" --validita-scheda "4000801/1=2026-12-01" --scrivi @PACCHETTO@)
kzero_schede26(schede26_controlla USCITA 0 FORMATO testo
               PREPARA ${K026_PRIMA}
               PREPARA_INGRESSO "${PW_K021}"
               CONTIENE "Avviso K-CTR-180 (schede_servizi.json, /schede/1/versioni/0): Scheda SCH-4000802-1 (versione 1): il mezzo scritto \"ZZ 999 ZZ\" non e' riconosciuto"
                        "il mezzo della scheda, ALFA-01 (AA 101 AA), ne ha 16"
               NON_CONTIENE "Errore" "K-CTR-170" "K-CTR-174" "K-CTR-178"
               ARGOMENTI controlla @PACCHETTO@)

# --- Punti degli utenti dell'elenco (K-027): il pacchetto di prova di tests/esempi/k027-punti, chiuso, con le schede e l'elenco letti ("letto")
# e con i punti della dimostrazione ("punti"); i valori sull'ingresso standard dopo la password (RIGHE). Dati inventati.
set(KZERO_K027 ${CMAKE_CURRENT_BINARY_DIR}/k027)
set(PW_K027 "una frase lunga per i punti di prova")
add_test(NAME punti.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DESEMPI=${CMAKE_CURRENT_SOURCE_DIR}/esempi
                 -DUSCITA=${KZERO_K027} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k027.cmake)
set_tests_properties(punti.prepara PROPERTIES FIXTURES_SETUP k027 LABELS programma)
function(kzero_punti nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K027}/${base} INGRESSO "${PW_K027}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k027)
endfunction()
set(K027_RIF --riferimento "mail del committente del 12/9" --data 2026-09-12)
kzero_punti(punti_proponi letto USCITA 0 FORMATO testo
            CONTIENE "Utente U-000001, tratta AM: dallo stradario dell'azienda (F-LAGOBELLO)."
                     "F-LAGOBELLO 2a volta alle 07:53 (scuola alle 08:00): piu' candidati, nessuna scelta."
                     "Utente U-000002, tratta AM: dalla fermata indicata nell'elenco (F-PRADELLO)."
                     "Righe pronte per kzero conferma-punti" "  U-000002 AM: SCH-4000901-1 / F-PRADELLO / 1"
            NON_CONTIENE "ROSSI" "BIANCHI" "U-000003" "SCH-4000902-1"
            ARGOMENTI proponi-punti @PACCHETTO@ --dal 2026-09-21)
kzero_punti(punti_proponi_json letto USCITA 0 FORMATO json SCHEMA proposte_punti
            CONTIENE "\"fonte\": \"stradario\"" "\"fonte\": \"fermata_indicata\"" "\"nome\": null" "\"volta\": 2"
            NON_CONTIENE "ROSSI"
            ARGOMENTI proponi-punti @PACCHETTO@ --dal 2026-09-21 --formato json)
kzero_punti(punti_conferma letto USCITA 0 FORMATO testo
            RIGHE "U-000004 AM: SCH-4000903-1 / F-PRADELLO / 1" "U-000005 AM: SCH-4000903-1 / F-CASTELROVO / 1"
            CONTIENE "Punto confermato dalla proposta: utente U-000004, tratta AM, dal 2026-09-14: SCH-4000903-1 / F-PRADELLO / 1 (sempre, versione 1). Proposto dalla fermata indicata nell'elenco."
                     "Punto confermato dalla proposta: utente U-000005, tratta AM, dal 2026-09-14: SCH-4000903-1 / F-CASTELROVO / 1 (sempre, versione 1). Proposto dallo stradario dell'azienda."
            NON_CONTIENE "Anteprima" "utente U-000006" "utente U-000008"
            ARGOMENTI conferma-punti @PACCHETTO@ --dal 2026-09-14 ${K027_RIF} --scrivi @PACCHETTO@)
kzero_punti(punti_conferma_non_candidato letto USCITA 2 FORMATO testo ERRORE K-ERR-057
            RIGHE "U-000002 AM: SCH-4000901-1 / F-LAGOBELLO / 1"
            CONTIENE "non e' un candidato della proposta"
            ARGOMENTI conferma-punti @PACCHETTO@ --dal 2026-09-21 ${K027_RIF} --scrivi @PACCHETTO@)
kzero_punti(punti_assegna_json letto USCITA 0 FORMATO json SCHEMA punti
            RIGHE "punto: SCH-4000901-1 / F-LAGOBELLO / 2"
            CONTIENE "\"azione\": \"assegnato\"" "\"volta\": 2" "\"origine\": \"a_mano\"" "\"scritto\": true"
            ARGOMENTI assegna-punto @PACCHETTO@ --utente-elenco U-000007 --tratta AM --dal 2026-09-21 ${K027_RIF} --scrivi @PACCHETTO@
                      --formato json)
kzero_punti(punti_assegna_senza_volta letto USCITA 2 FORMATO testo ERRORE K-ERR-057
            RIGHE "punto: SCH-4000901-1 / F-LAGOBELLO"
            CONTIENE "passa 2 volte dal luogo F-LAGOBELLO: scrivere quale volta" "il punto e' il passaggio, non il luogo"
            ARGOMENTI assegna-punto @PACCHETTO@ --utente-elenco U-000007 --tratta AM --dal 2026-09-21 ${K027_RIF})
kzero_punti(punti_assegna_doppia_senza_consenso letto USCITA 2 FORMATO testo ERRORE K-ERR-057
            RIGHE "punto: SCH-4000903-1 / F-PRADELLO / 1 / lunedi" "punto: SCH-4000903-1 / F-CASTELROVO / 1 / giovedi"
            CONTIENE "serve il consenso del committente"
            ARGOMENTI assegna-punto @PACCHETTO@ --utente-elenco U-000006 --tratta AM --dal 2026-09-14 ${K027_RIF})
kzero_punti(punti_assegna_anteprima letto USCITA 0 FORMATO testo
            RIGHE "punto: SCH-4000903-1 / F-CASTELROVO"
            CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)." "Punto scritto a mano: utente U-000005"
            ARGOMENTI assegna-punto @PACCHETTO@ --utente-elenco U-000005 --tratta AM --dal 2026-09-14 ${K027_RIF})
kzero_punti(punti_valori_scritti_male letto USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050
            RIGHE "punto: SCH-4000903-1 / F-CASTELROVO / 1 / domenicale"
            ARGOMENTI assegna-punto @PACCHETTO@ --utente-elenco U-000005 --tratta AM --dal 2026-09-14 ${K027_RIF} --formato json)
kzero_punti(punti_non_frequenta_json letto USCITA 0 FORMATO json SCHEMA punti
            RIGHE "motivo: famiglia" "nota: la famiglia lo accompagna"
            CONTIENE "\"azione\": \"non_frequenta\"" "\"motivo\": \"famiglia\"" "\"nota\": null" "\"nota_riservata\": true"
            NON_CONTIENE "la famiglia lo accompagna"
            ARGOMENTI non-frequenta @PACCHETTO@ --utente-elenco U-000004 --dal 2026-11-02 ${K027_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_punti(punti_non_frequenta_motivo_libero letto USCITA 2 FORMATO testo ERRORE K-ERR-050
            RIGHE "motivo: operato al ginocchio"
            NON_CONTIENE "ginocchio"
            ARGOMENTI non-frequenta @PACCHETTO@ --utente-elenco U-000004 --dal 2026-11-02 ${K027_RIF})
# Correzione D8 dell'arbitro: "ritirato" non e' un periodo (chi non c'e' piu' si toglie dall'elenco), il messaggio lo dice.
kzero_punti(punti_non_frequenta_ritirato letto USCITA 2 FORMATO testo ERRORE K-ERR-050
            RIGHE "motivo: ritirato"
            CONTIENE "famiglia, altro_mezzo, assente, altro" "kzero togli-da-elenco"
            ARGOMENTI non-frequenta @PACCHETTO@ --utente-elenco U-000004 --dal 2026-11-02 ${K027_RIF})
kzero_punti(punti_sblocco_giorni_json letto USCITA 0 FORMATO json SCHEMA sblocco
            CONTIENE "\"schema_versione\": 2" "\"mercoledi\"" "\"a_voce\": false" "\"al\": null"
            ARGOMENTI sblocco @PACCHETTO@ --utente-elenco U-000003 --tratta AM --giorni mercoledi ${K027_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_punti(punti_sblocco_a_voce letto USCITA 0 FORMATO testo
            RIGHE "chi: ufficio trasporti, signora Nera"
            CONTIENE "Sblocco aggiunto: utente U-000003 (committente CVA), tratta RP (mercoledi, sempre, a voce)"
            NON_CONTIENE "signora Nera"
            ARGOMENTI sblocco @PACCHETTO@ --utente-elenco U-000003 --tratta RP --giorni mercoledi --a-voce --riferimento "telefonata del 12/9"
                      --data 2026-09-12 --scrivi @PACCHETTO@)
# K-028, punto 0 (X1): lo sblocco del mercoledi' di U-000003 chiuso con --fino-al il 30/11: il mercoledi' 25/11 sale a Castelrovo, il
# mercoledi' 02/12 non e' piu' sbloccato (K-CTR-186 anche per quel giorno). Sabotaggio: ListUserUnlock::covers senza le date.
kzero_punti(punti_sblocco_fino_al punti USCITA 0 FORMATO testo
            PREPARA sblocco @PACCHETTO@ --utente-elenco U-000003 --tratta AM --fino-al 2026-11-30 --scrivi @PACCHETTO@ --utente TITOLARE
                    --password-da-ingresso
            PREPARA_INGRESSO "${PW_K027}"
            CONTIENE "Salgono: U-000003."
                     "non e' sbloccato in 5 giorni (dal 2026-11-26 al 2026-11-27, dal 2026-11-30 al 2026-12-02)"
            ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000903-1 --dal 2026-11-25 --al 2026-12-02)
kzero_punti(punti_confronta punti USCITA 0 FORMATO testo
            CONTIENE "Scheda SCH-4000903-1 (4000903/1, Andata Mattino), versione 1, dal 2026-09-14 al 2027-06-12:"
                     "07:40 F-CASTELROVO (1a volta): salgono 2 sulla scheda, 2 con il punto o legate; scendono 0 sulla scheda, 0 con il punto o legate. Salgono: U-000003, U-000008."
                     "Non frequentano (non contati): U-000004." "Con il punto qui ma non contati (vedi gli avvisi): U-000003."
                     "Avviso K-CTR-186: L'utente U-000003 e' sospeso"
            NON_CONTIENE "VERDI" "VIOLA"
            ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000903-1 --dal 2026-11-30 --al 2026-12-04)
kzero_punti(punti_confronta_json punti USCITA 0 FORMATO json SCHEMA confronto_schede
            CONTIENE "\"periodi_diversi\":" "K-CTR-183" "\"doppi\": []"
            ARGOMENTI confronta-schede @PACCHETTO@ --formato json)
kzero_punti(punti_confronta_scheda_che_non_c_e punti USCITA 2 FORMATO testo ERRORE K-ERR-054
            ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-9999999-1)
kzero_punti(punti_controlla punti USCITA 0 FORMATO testo
            CONTIENE "Avviso K-CTR-183 (elenco_utenti.json, /elenchi/0/utenti/4): L'utente U-000005 e' attivo e ha la tratta AM della nostra azienda, ma non ha un punto"
                     "Avviso K-CTR-186 (elenco_utenti.json, /elenchi/0/utenti/2/punti/0/storia/0/regole/0): L'utente U-000003 e' sospeso"
                     "Avviso K-CTR-182 (schede_servizi.json, /schede/0/versioni/0): Scheda SCH-4000901-1 (versione 1): al passaggio F-CASTELROVO"
            NON_CONTIENE "Errore" "K-CTR-187" "K-CTR-185" "K-CTR-184"
            ARGOMENTI controlla @PACCHETTO@)

# --- Posti liberi per giro (K-028): il pacchetto di prova di tests/esempi/k028-posti, chiuso, con le schede e l'elenco letti ("letto") e con
# i punti, lo sblocco del mercoledi' e i due limiti della dimostrazione ("posti"); i valori sull'ingresso standard dopo la password. Dati
# inventati.
set(KZERO_K028 ${CMAKE_CURRENT_BINARY_DIR}/k028)
set(PW_K028 "una frase lunga per i posti di prova")
add_test(NAME posti.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DESEMPI=${CMAKE_CURRENT_SOURCE_DIR}/esempi
                 -DUSCITA=${KZERO_K028} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k028.cmake)
set_tests_properties(posti.prepara PROPERTIES FIXTURES_SETUP k028 LABELS programma)
function(kzero_posti nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K028}/${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k028)
endfunction()
set(K028_RIF --riferimento "riunione del 2/10" --data 2026-10-02)
kzero_posti(posti_liberi posti USCITA 0 FORMATO testo
            CONTIENE "Scheda SCH-4000911-1 (4000911/1, Andata Mattino), versione 1, dal 2026-09-14 al 2027-06-12: mezzo della scheda ALFA-17 (AA 117 AA), 17 posti a sedere."
                     "  2o giro 07:15-07:35:"
                     "Capienza 15 (limite 15 (del servizio 4000911 di CVA)); liberi -1 (il numero della scheda: 15 persone in piu' dei punti, forse senza punto; secondo i punti liberi 14). Da decidere: attivi oltre il limite (K-CTR-194)."
                     "mercoledi 2026-11-25: a bordo 5 secondo la scheda, 6 secondo i punti (5 attivi, 1 sbloccato)."
                     "Capienza 5 (limite 5 (del giro)); liberi -1 (il numero dei punti: 1 persona in piu' della scheda; secondo la scheda liberi 0)."
                     "Da altre schede: SCH-4000913-1 1, SCH-4000919-1 1 (coincidenza non contata dalla scheda)."
                     "In piedi non ammessi: a bordo c'e' un grado escluso dal regolamento."
                     "In piedi ammessi: 20. Capienza 55 (i posti del mezzo); liberi 17, di cui 17 in piedi"
                     "mezzo della scheda \"ZZ 916 ZZ\" non riconosciuto: posti non calcolabili."
                     "Avviso K-CTR-200: Scheda SCH-4000912-1 (versione 1): al punto di trasbordo L-TRASB-CROCE"
                     "Avviso K-CTR-195: Scheda SCH-4000918-1 (versione 1), 1o giro (08:10-08:25): grave"
                     "Nomi non mostrati: --includi-dati-personali."
                     # K-043 (punto 0 b): la scheda attrezzata (K-CTR-199, dato particolare) si conta soltanto, come in kzero controlla
                     "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 1 avviso. Per vederli: --includi-dati-particolari."
            NON_CONTIENE "AMBRA" "OCRA" "Errore" "K-CTR-199" "Non verificato"
            ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-11-23 --al 2026-11-27)
kzero_posti(posti_liberi_json posti USCITA 0 FORMATO json SCHEMA posti_liberi
            CONTIENE "\"stato\": \"da_decidere\"" "\"stato\": \"grave\"" "\"stato\": \"non_calcolabili\"" "\"coincidenza\": true"
                     "\"livello\": \"giro\"" "\"nome\": null"
                     "\"problemi_riservati\": {\n    \"errori\": 0,\n    \"avvisi\": 1\n  }" "\"non_verificato\": []"
            NON_CONTIENE "AMBRA" "K-CTR-199"
            ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-11-23 --al 2026-11-27 --formato json)
# K-043 (punto 0 b): con --includi-dati-particolari la scheda attrezzata si vede, e nessun problema e' contato soltanto. Sabotaggio: la regola
# che conta soltanto anche con l'opzione.
kzero_posti(posti_liberi_particolari_mostrati posti USCITA 0 FORMATO testo
            CONTIENE "Avviso K-CTR-199: Scheda SCH-4000913-1 (versione 1): e' attrezzata (serve la pedana)"
            NON_CONTIENE "Problemi sui dati particolari" "Non verificato"
            ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-11-23 --al 2026-11-27 --includi-dati-particolari)
kzero_posti(posti_liberi_con_i_nomi posti USCITA 0 FORMATO testo
            CONTIENE "sbloccati U-000006 \"OCRA DINO\""
            ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4000911-1 --dal 2026-11-25 --al 2026-11-25 --includi-dati-personali)
kzero_posti(posti_liberi_scheda_che_non_c_e posti USCITA 2 FORMATO testo ERRORE K-ERR-054
            ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-9999999-1)
kzero_posti(posti_salgono_tutti posti USCITA 0 FORMATO testo
            RIGHE "strada: salgono_tutti"
            CONTIENE "Scelta scritta: per ora salgono tutti, per il giro 2 della scheda 8e3b1d20-28bb-4c5f-9d00-000000000911 (scritto sulla versione 1), dal 2026-10-05 al 2026-12-22 (riunione del 2/10, 2026-10-02, utente TITOLARE)."
                     "  Scheda SCH-4000911-1, versione 1, 2o giro 07:15-07:35: prima da decidere; dopo deciso."
                     "Deciso (riunione del 2/10, 2026-10-02): per ora salgono tutti."
            NON_CONTIENE "Anteprima" "Errore"
            ARGOMENTI scelta-giro @PACCHETTO@ --scheda SCH-4000911-1 --giro 2 --dal 2026-10-05 --al 2026-12-22 ${K028_RIF} --scrivi @PACCHETTO@)
kzero_posti(posti_salgono_tutti_oltre_i_posti posti USCITA 2 FORMATO testo ERRORE K-ERR-060
            RIGHE "strada: salgono_tutti"
            CONTIENE "\"per ora salgono tutti\" non e' ammessa oltre i posti del mezzo"
            ARGOMENTI scelta-giro @PACCHETTO@ --scheda SCH-4000918-1 --giro 1 --dal 2026-10-05 ${K028_RIF} --scrivi @PACCHETTO@)
kzero_posti(posti_scelta_json posti USCITA 0 FORMATO json SCHEMA decisione_giro
            RIGHE "strada: secondo_giro"
            CONTIENE "\"azione\": \"scelta_aggiunta\"" "\"scritto\": false" "\"stati_prima\":" "\"grave\"" "\"deciso\""
            ARGOMENTI scelta-giro @PACCHETTO@ --scheda SCH-4000918-1 --giro 1 --dal 2026-10-05 ${K028_RIF} --formato json)
kzero_posti(posti_mezzo_piu_grande_non_adatto posti USCITA 2 FORMATO testo ERRORE K-ERR-060
            RIGHE "strada: mezzo_piu_grande" "mezzo: ALFA-04"
            CONTIENE "il mezzo ALFA-04 non va bene per il giro"
            ARGOMENTI scelta-giro @PACCHETTO@ --scheda SCH-4000911-1 --giro 2 --dal 2026-10-05 ${K028_RIF})
kzero_posti(posti_limite_json posti USCITA 0 FORMATO json SCHEMA decisione_giro
            RIGHE "posti: 14"
            CONTIENE "\"azione\": \"limite_aggiunto\"" "\"mezzo\": \"ALFA-17\""
            ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-17 --dal 2026-09-14 ${K028_RIF} --formato json)
kzero_posti(posti_limite_sopra_i_posti posti USCITA 2 FORMATO testo ERRORE K-ERR-059
            RIGHE "posti: 20"
            CONTIENE "il limite 20 e' sopra i posti del mezzo ALFA-17 (17 a sedere e 0 in piedi)"
            ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-17 --dal 2026-09-14 ${K028_RIF})
kzero_posti(posti_limite_sovrapposto posti USCITA 2 FORMATO testo ERRORE K-ERR-059
            RIGHE "posti: 14"
            CONTIENE "c'e' gia' un limite per la stessa cosa"
            ARGOMENTI limite-posti @PACCHETTO@ --servizio 4000911 --committente CVA --dal 2026-11-02 ${K028_RIF})
kzero_posti(posti_limite_fino_al posti USCITA 0 FORMATO testo
            CONTIENE "Limite dei posti chiuso: 15 posti del servizio 4000911 del committente CVA, dal 2026-09-14 al 2026-11-30"
            ARGOMENTI limite-posti @PACCHETTO@ --servizio 4000911 --committente CVA --fino-al 2026-11-30 --scrivi @PACCHETTO@)
# K-043 (punto 0 b): limite-posti e scelta-giro con la regola di kzero controlla: la scheda attrezzata 4000913/1 (sul mezzo ALFA-01) si conta
# soltanto senza --includi-dati-particolari, si vede con l'opzione. Sabotaggi: K-CTR-199 mostrato senza l'opzione (prima del K-043); contato
# anche con l'opzione.
kzero_posti(posti_limite_particolari_contati posti USCITA 0 FORMATO json SCHEMA decisione_giro
            RIGHE "posti: 5"
            CONTIENE "\"problemi_riservati\": {\n    \"errori\": 0,\n    \"avvisi\": 1\n  }" "\"non_verificato\": []"
            NON_CONTIENE "K-CTR-199"
            ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-01 --dal 2026-09-14 ${K028_RIF} --formato json)
kzero_posti(posti_limite_particolari_testo posti USCITA 0 FORMATO testo
            RIGHE "posti: 5"
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 1 avviso. Per vederli: --includi-dati-particolari."
            NON_CONTIENE "K-CTR-199" "Non verificato"
            ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-01 --dal 2026-09-14 ${K028_RIF})
kzero_posti(posti_limite_particolari_mostrati posti USCITA 0 FORMATO testo
            RIGHE "posti: 5"
            CONTIENE "Avviso K-CTR-199: Scheda SCH-4000913-1 (versione 1): e' attrezzata (serve la pedana)"
            NON_CONTIENE "Problemi sui dati particolari"
            ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-01 --dal 2026-09-14 ${K028_RIF} --includi-dati-particolari)
kzero_posti(posti_righe_scritte_male posti USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050
            RIGHE "posti: quindici"
            ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-17 --dal 2026-09-14 ${K028_RIF} --formato json)
kzero_posti(posti_controlla posti USCITA 0 FORMATO testo
            CONTIENE "Avviso K-CTR-194 (schede_servizi.json, /schede/0/versioni/0): Scheda SCH-4000911-1 (versione 1), 2o giro (07:15-07:35)"
                     "Avviso K-CTR-196 (schede_servizi.json, /schede/0/versioni/0): Scheda SCH-4000911-1 (versione 1), 3o giro (07:35-07:50)"
                     "Avviso K-CTR-195 (schede_servizi.json, /schede/7/versioni/0): Scheda SCH-4000918-1 (versione 1), 1o giro (08:10-08:25): grave"
                     "Avviso K-CTR-200 (schede_servizi.json, /schede/1/versioni/0)" "Avviso K-CTR-192 (schede_servizi.json, /schede/5/versioni/0)"
                     "Avviso K-CTR-199 (schede_servizi.json, /schede/2/versioni/0)"
            NON_CONTIENE "Errore" "K-CTR-197" "K-CTR-198"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)

# --- Schede della ditta (K-029): il pacchetto di prova del K-028 con il comune inventato di tests/esempi/k029-ditta e, con i comandi del
# programma, le copie "bozza" (la 4000911/1 copiata con il 2o giro diviso e una fermata spostata, legata), "mandata", "accettata" (dal
# 2026-11-25) e "da_decidere" (la versione 2 della 4000911/1 letta dopo, dal 2026-11-26). Dati inventati.
set(KZERO_K029 ${CMAKE_CURRENT_BINARY_DIR}/k029)
add_test(NAME ditta.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DESEMPI=${CMAKE_CURRENT_SOURCE_DIR}/esempi
                 -DDITTA=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k029-ditta -DUSCITA=${KZERO_K029}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k028.cmake)
set_tests_properties(ditta.prepara PROPERTIES FIXTURES_SETUP k029 LABELS programma)
function(kzero_ditta nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K029}/${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k029)
endfunction()
set(K029_RIF --riferimento "riunione del 24/11" --data 2026-11-24)
kzero_ditta(ditta_da_zero posti USCITA 0 FORMATO testo
            RIGHE "nome: Navetta comunale" "verso: andata" "scuole: SC-INFANZIA" "periodo: 2026-11-23 2027-06-12" "cadenza: giorni_segnati"
                  "giorni: lunedi, martedi, mercoledi, giovedi, venerdi" "calendario: CAL-INFANZIA" "mezzo: ALFA-06" "liberta: fissa"
                  "tipo: scolastico / studenti" "fermata: 07:30 / F-PRADELLO / sale 4 / km vuoti 5,0" "fermata: 07:50 / SC-INFANZIA / scende 4 / km 6,5"
            CONTIENE "Scheda della ditta nuova: SD-000001, versione 1, in bozza (non conta nei conti finche' non e' accettata)."
            NON_CONTIENE "Anteprima" "Errore"
            ARGOMENTI nuova-scheda-ditta @PACCHETTO@ --contratto CT-COMUNE ${K029_RIF} --scrivi @PACCHETTO@)
kzero_ditta(ditta_copia_json posti USCITA 0 FORMATO json SCHEMA scheda_ditta
            RIGHE "nome: Lagobello, giro in piu'" "fermata: 07:12 / F-LAGOBELLO / sale 2" "fermata: 07:40 / SC-INFANZIA / scende 2"
            CONTIENE "\"azione\": \"scheda_nuova\"" "\"scheda\": \"SD-000001\"" "\"scritto\": false" "kzero lega-scheda-ditta --scheda SD-000001"
            ARGOMENTI nuova-scheda-ditta @PACCHETTO@ --contratto CT-SCU --copia SCH-4000912-1 ${K029_RIF} --formato json)
kzero_ditta(ditta_accettata_anteprima bozza USCITA 0 FORMATO testo
            RIGHE "come: a voce"
            CONTIENE "Scheda della ditta SD-000001, versione 1: da bozza a accettata."
                     "Esce dai conti la scheda del committente SCH-4000911-1 dal 2026-11-25 al 2027-06-12 (prende il suo posto SD-000001; la scheda del committente non cambia)."
                     "Il programma non li sposta"
                     "Limite dei posti: 15 posti dal 2026-09-14: dal servizio 4000911 del committente CVA, attraverso il legame."
                     "Vale da prima della data della decisione: cambiano 2 giornate prima del 2026-11-27."
            ARGOMENTI stato-scheda-ditta @PACCHETTO@ --scheda SD-000001 --stato accettata --dal 2026-11-25 --riferimento "telefonata del 27/11" --data 2026-11-27)
kzero_ditta(ditta_respinta_da_bozza bozza USCITA 2 FORMATO testo ERRORE K-ERR-062
            CONTIENE "da bozza non si passa a respinta"
            ARGOMENTI stato-scheda-ditta @PACCHETTO@ --scheda SD-000001 --stato respinta ${K029_RIF})
kzero_ditta(ditta_mandata_non_si_cambia mandata USCITA 2 FORMATO testo ERRORE K-ERR-061
            RIGHE "orario: F-CASTELROVO 07:01"
            CONTIENE "prima kzero stato-scheda-ditta --stato ritirata, poi kzero cambia-scheda-ditta"
            ARGOMENTI cambia-scheda-ditta @PACCHETTO@ --scheda SD-000001 ${K029_RIF})
kzero_ditta(ditta_legame_doppio bozza USCITA 2 FORMATO testo ERRORE K-ERR-063
            CONTIENE "ha gia' il legame con SCH-4000911-1"
            ARGOMENTI lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 ${K029_RIF})
# K-043 (punto 0 b): le scritture delle schede della ditta con la regola di kzero controlla: il legame con la scheda attrezzata 4000913/1 in
# anteprima. Senza --includi-dati-particolari K-CTR-199 si conta soltanto (anche in JSON), con l'opzione si vede. Sabotaggi: K-CTR-199 mostrato
# senza l'opzione (prima del K-043); contato anche con l'opzione.
kzero_ditta(ditta_particolari_contati bozza USCITA 0 FORMATO testo
            CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 1 avviso. Per vederli: --includi-dati-particolari."
            NON_CONTIENE "K-CTR-199" "Non verificato"
            ARGOMENTI lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000913-1 ${K029_RIF})
kzero_ditta(ditta_particolari_contati_json bozza USCITA 0 FORMATO json SCHEMA scheda_ditta
            CONTIENE "\"problemi_riservati\": {\n    \"errori\": 0,\n    \"avvisi\": 1\n  }" "\"non_verificato\": []"
            NON_CONTIENE "K-CTR-199"
            ARGOMENTI lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000913-1 ${K029_RIF} --formato json)
kzero_ditta(ditta_particolari_mostrati bozza USCITA 0 FORMATO testo
            CONTIENE "Avviso K-CTR-199: Scheda SCH-4000913-1 (versione 1): e' attrezzata (serve la pedana)"
            NON_CONTIENE "Problemi sui dati particolari"
            ARGOMENTI lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000913-1 ${K029_RIF} --includi-dati-particolari)
kzero_ditta(ditta_versione_nuova accettata USCITA 0 FORMATO testo
            RIGHE "salgono: F-LAGOBELLO 9" "scendono: L-PRIM/2 9"
            CONTIENE "Scheda della ditta SD-000001, versione 2: versione nuova, in bozza, copia della versione 1." "Cosa cambia: numeri."
            ARGOMENTI cambia-scheda-ditta @PACCHETTO@ --scheda SD-000001 ${K029_RIF} --scrivi @PACCHETTO@)
kzero_ditta(ditta_righe_scritte_male bozza USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050
            RIGHE "colore: rosso"
            ARGOMENTI cambia-scheda-ditta @PACCHETTO@ --scheda SD-000001 ${K029_RIF} --formato json)
kzero_ditta(ditta_elenco accettata USCITA 0 FORMATO testo
            CONTIENE "Scheda SD-000001 (Pradello, giro diviso), contratto CT-SCU, committente CVA, copiata da SCH-4000911-1 (versione 1)."
                     "  Prende il posto di SCH-4000911-1."
                     "  Versione 1: accettata (bozza il 2026-11-20, mandata il 2026-11-21, accettata il 2026-11-24 (vale dal 2026-11-25)); conta dal 2026-11-25 al 2027-06-12."
            ARGOMENTI schede-ditta @PACCHETTO@)
kzero_ditta(ditta_elenco_json accettata USCITA 0 FORMATO json SCHEMA elenco_schede_ditta
            CONTIENE "\"a_chi\": null" "\"stato\": \"accettata\""
            NON_CONTIENE "ufficio trasporti"
            ARGOMENTI schede-ditta @PACCHETTO@ --formato json)
kzero_ditta(ditta_elenco_json_con_dati_personali accettata USCITA 0 FORMATO json SCHEMA elenco_schede_ditta
            CONTIENE "\"a_chi\": \"ufficio trasporti (prova)\""
            ARGOMENTI schede-ditta @PACCHETTO@ --formato json --includi-dati-personali)
kzero_ditta(ditta_riepilogo accettata USCITA 0 FORMATO testo
            CONTIENE "Scheda SD-000001 (della ditta) - contratto CT-SCU - versione 1" "Legame: prende il posto di SCH-4000911-1 (Nr 4000911/1)"
                     "  5  07:30  Valfonda, Scuola primaria (L-PRIM)  scendono 10" "Nomi non mostrati: --includi-dati-personali."
            NON_CONTIENE "AMBRA" "Gentile" "Errore"
            ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SD-000001 --dal 2026-11-25 --al 2026-11-27)
kzero_ditta(ditta_riepilogo_con_i_nomi bozza USCITA 0 FORMATO testo
            CONTIENE "AMBRA LUCA" "(ora su SCH-4000911-1: non spostato)" "(proposta: come se fosse accettata dal 2026-09-14)"
            ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SD-000001 --dal 2026-11-23 --al 2026-11-27 --includi-dati-personali)
kzero_ditta(ditta_riepilogo_json bozza USCITA 0 FORMATO json SCHEMA riepilogo_scheda
            CONTIENE "\"come_se_fosse_accettata\": true" "\"nome\": null" "\"origine\": \"ditta\""
            NON_CONTIENE "AMBRA"
            ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SD-000001 --dal 2026-11-23 --al 2026-11-27 --formato json)
kzero_ditta(ditta_riepilogo_confronta accettata USCITA 0 FORMATO testo
            CONTIENE "Cosa cambia rispetto a SCH-4000911-1 (versione 1):" "fermata aggiunta L-PRIM/2: - -> 07:30 L-PRIM, scendono 10"
                     "fermata spostata F-PRADELLO/1: riga 1 -> riga 2"
            ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SD-000001 --confronta SCH-4000911-1 --dal 2026-11-25 --al 2026-11-27)
kzero_ditta(ditta_posti_liberi_json accettata USCITA 0 FORMATO json SCHEMA posti_liberi
            CONTIENE "\"origine\": \"ditta\"" "\"nr\": null" "\"attraverso_il_legame\": true"
            ARGOMENTI posti-liberi @PACCHETTO@ --scheda SD-000001 --dal 2026-11-25 --al 2026-11-27 --formato json)
kzero_ditta(ditta_posti_liberi accettata USCITA 0 FORMATO testo
            CONTIENE "Scheda SD-000001 (della ditta, Andata Mattino), versione 1, dal 2026-11-25 al 2027-06-12"
                     "(limite 15 (dal servizio 4000911 di CVA, attraverso il legame))"
            ARGOMENTI posti-liberi @PACCHETTO@ --scheda SD-000001 --dal 2026-11-25 --al 2026-11-27)
kzero_ditta(ditta_confronta_schede_json accettata USCITA 0 FORMATO json SCHEMA confronto_schede
            CONTIENE "\"origine\": \"committente\""
            ARGOMENTI confronta-schede @PACCHETTO@ --dal 2026-11-23 --al 2026-11-27 --formato json)
kzero_ditta(ditta_da_decidere da_decidere USCITA 0 FORMATO testo
            CONTIENE "Avviso K-CTR-201 (schede_servizi.json, /schede/0/versioni/1): La scheda della ditta SD-000001 prende il posto della scheda del committente SCH-4000911-1, ma la versione 2"
            NON_CONTIENE "Errore" "K-CTR-170"
            ARGOMENTI controlla @PACCHETTO@)
kzero_ditta(ditta_leggi_schede_da_decidere accettata USCITA 0 FORMATO testo
            CONTIENE "versione nuova 2 della scheda SCH-4000911-1, vale dal 2026-11-26" "Avviso K-CTR-201"
            ARGOMENTI leggi-schede ${KZERO_K029}/k029-schede.xlsx @PACCHETTO@ --profilo PS-CVA --contratto CT-SCU --data 2026-11-24
                      --riferimento "schede di dopo" --validita-scheda "4000911/1=2026-11-26" --scrivi @PACCHETTO@)
kzero_ditta(ditta_quale_vale da_decidere USCITA 0 FORMATO testo
            RIGHE "vale: committente"
            CONTIENE "Scelta scritta tra SD-000001 e SCH-4000911-1: vale il committente."
                     "Torna nei conti la scheda del committente SCH-4000911-1 dal 2026-11-26 al 2027-06-12."
            NON_CONTIENE "K-CTR-201"
            ARGOMENTI quale-vale @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 --dal 2026-11-26 ${K029_RIF} --scrivi @PACCHETTO@)
kzero_ditta(ditta_quale_vale_json da_decidere USCITA 0 FORMATO json SCHEMA scheda_ditta
            RIGHE "vale: ditta"
            CONTIENE "\"azione\": \"scelta_scritta\"" "\"stato_dopo\": \"vale la ditta\""
            ARGOMENTI quale-vale @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 --dal 2026-11-26 ${K029_RIF} --formato json)
kzero_ditta(ditta_togli accettata USCITA 0 FORMATO testo
            CONTIENE "Scheda della ditta SD-000001: tolte le versioni 1 (la scheda non c'e' piu'; il codice non si da' piu')."
                     "Torna nei conti la scheda del committente SCH-4000911-1 dal 2026-11-25 al 2027-06-12."
            ARGOMENTI togli-scheda-ditta @PACCHETTO@ --scheda SD-000001 --riferimento "scritta per errore" --data 2026-11-24 --scrivi @PACCHETTO@)
kzero_ditta(ditta_controlla accettata USCITA 0 FORMATO testo
            NON_CONTIENE "Errore" "K-CTR-170" "K-CTR-201" "K-CTR-202"
            ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# K-030: le prove mancanti del K-029 (Z2, Z4-Z9; le prove sul nucleo in tests/test_schede_ditta.cpp).
# Z2: due schede della ditta legate alla 4000911/1, "vale il committente" solo per SD-000001: due avvisi K-CTR-201, ognuno con il suo periodo.
kzero_ditta(ditta_due_schede_controlla due_ditta USCITA 0 FORMATO testo
            CONTIENE "La scheda della ditta SD-000002 prende il posto della scheda del committente SCH-4000911-1, ma la versione 2 di SCH-4000911-1, che nessuna scelta conosceva (letta dopo), vale anche dal 2026-11-26 al 2027-06-12"
                     "Per la scheda della ditta SD-000001 e' stato scelto che valga la scheda del committente SCH-4000911-1, ma dal 2026-11-26 al 2027-06-12 SCH-4000911-1 resta fuori dai conti: ne prende ancora il posto la scheda della ditta SD-000002."
            NON_CONTIENE "Errore" "K-CTR-170" "dal 2026-11-26 al 2026-11-26" "dal 2026-11-27 al 2026-11-27"
            ARGOMENTI controlla @PACCHETTO@)
# Z4: legata anche alla 4000912/1 (un altro servizio): nessun limite del servizio attraverso il legame, la capienza e' dei posti del mezzo.
kzero_ditta(ditta_due_servizi_posti accettata USCITA 0 FORMATO testo
            PREPARA lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000912-1 --dal 2026-11-25 ${K029_RIF} --utente TITOLARE
                    --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K028}"
            CONTIENE "Scheda SD-000001 (della ditta, Andata Mattino), versione 1" "Capienza 17 (i posti del mezzo)"
            NON_CONTIENE "attraverso il legame" "dal servizio" "limite 15"
            ARGOMENTI posti-liberi @PACCHETTO@ --scheda SD-000001 --dal 2026-11-25 --al 2026-11-27)
# Z5: "vale: ditta" scritto: kzero controlla senza K-CTR-201; nei posti conta SD-000001, non la versione 2 della 4000911/1.
kzero_ditta(ditta_vale_ditta_controlla da_decidere USCITA 0 FORMATO testo
            PREPARA quale-vale @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 --dal 2026-11-26 ${K029_RIF} --utente TITOLARE
                    --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K028}" "vale: ditta"
            NON_CONTIENE "Errore" "K-CTR-201" "K-CTR-170"
            ARGOMENTI controlla @PACCHETTO@)
kzero_ditta(ditta_vale_ditta_posti da_decidere USCITA 0 FORMATO testo
            PREPARA quale-vale @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 --dal 2026-11-26 ${K029_RIF} --utente TITOLARE
                    --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K028}" "vale: ditta"
            CONTIENE "Scheda SD-000001 (della ditta, Andata Mattino), versione 1, dal 2026-11-25 al 2027-06-12"
            NON_CONTIENE "Scheda SCH-4000911-1"
            ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-11-26 --al 2026-11-27)
# Z6: il legame tolto dal 2026-11-26 (accettata dal 2026-11-25): la 4000911/1 torna nei conti dal 26; il 25 resta sostituita.
kzero_ditta(ditta_legame_tolto_posti accettata USCITA 0 FORMATO testo
            PREPARA lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 --togli --dal 2026-11-26 ${K029_RIF}
                    --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K028}"
            CONTIENE "giovedi, venerdi dal 2026-11-26 al 2026-11-27 (2 giorni)"
            NON_CONTIENE "mercoledi"
            ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4000911-1 --dal 2026-11-25 --al 2026-11-27)
kzero_ditta(ditta_legame_tolto_controlla accettata USCITA 0 FORMATO testo
            PREPARA lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000911-1 --togli --dal 2026-11-26 ${K029_RIF}
                    --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K028}"
            CONTIENE "la scheda SCH-4000911-1 del suo punto e' sostituita dalla scheda della ditta SD-000001 il 2026-11-25:"
            NON_CONTIENE "Errore" "K-CTR-170" "SD-000001 dal 2026-11-25"
            ARGOMENTI controlla @PACCHETTO@)
# Z7: il legame con una scheda del committente dell'altro verso: K-ERR-063, niente scritto.
kzero_ditta(ditta_legame_altro_verso bozza USCITA 2 FORMATO testo ERRORE K-ERR-063
            CONTIENE "la scheda SCH-4000915-1 e' dell'altro verso"
            ARGOMENTI lega-scheda-ditta @PACCHETTO@ --scheda SD-000001 --committente SCH-4000915-1 ${K029_RIF} --scrivi @PACCHETTO@)
# Z8: senza scuole: da zero manca il valore (K-ERR-061); "scuole:" vuoto e' una riga scritta male (K-ERR-050).
kzero_ditta(ditta_da_zero_senza_scuole posti USCITA 2 FORMATO testo ERRORE K-ERR-061
            RIGHE "verso: andata" "periodo: 2026-11-23 2027-06-12" "cadenza: giorni_segnati" "giorni: lunedi, martedi, mercoledi, giovedi, venerdi"
                  "calendario: CAL-INFANZIA" "mezzo: nessuno" "liberta: fissa" "tipo: scolastico / studenti"
                  "fermata: 07:30 / F-PRADELLO / sale 4 / km vuoti 5,0" "fermata: 07:50 / F-LAGOBELLO / scende 4 / km 6,5"
            CONTIENE "da zero serve anche \"scuole: ...\""
            ARGOMENTI nuova-scheda-ditta @PACCHETTO@ --contratto CT-COMUNE ${K029_RIF} --scrivi @PACCHETTO@)
kzero_ditta(ditta_scuole_vuote bozza USCITA 2 FORMATO testo ERRORE K-ERR-050
            RIGHE "scuole:"
            ARGOMENTI cambia-scheda-ditta @PACCHETTO@ --scheda SD-000001 ${K029_RIF} --scrivi @PACCHETTO@)
# Z9: nel riepilogo della bozza legata AMBRA LUCA sta sotto la sua fermata (Pradello la 2a volta, riga 8), non sotto la prima.
kzero_ditta(ditta_riepilogo_fermata_giusta bozza USCITA 0 FORMATO testo
            CONTIENE "  8  07:52  Pradello, Piazza (F-PRADELLO)  salgono 5\n       AMBRA LUCA, via dei Tigli 1"
                     "  1  07:00  Castelrovo, Bivio (F-CASTELROVO)  salgono 6\n       LILLA NINO"
            ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SD-000001 --dal 2026-11-23 --al 2026-11-27 --includi-dati-personali)

# --- Schede persona (K-031): il pacchetto di prova del K-019 con il contratto CT-PERSONE e il profilo PSP-CVA di tests/esempi/k031-persone,
# chiuso ("chiuso", con l'utente PERSONALI che apre solo i dati personali) e con le schede lette ("letto": la scelta per la 1005, la 1002
# della persona della 1001; "nonni", K-040: in piu' la versione a mano di SP-000001 con l'arrivo a PP-01). I valori dei comandi a mano
# sull'ingresso standard dopo la password (RIGHE). Dati inventati.
set(KZERO_K031 ${CMAKE_CURRENT_BINARY_DIR}/k031)
add_test(NAME persone.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DPERSONE=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k031-persone
                 -DUSCITA=${KZERO_K031} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k031.cmake)
set_tests_properties(persone.prepara PROPERTIES FIXTURES_SETUP k031 LABELS programma)
set(PW_K031 "una frase lunga per le schede persona di prova")
set(PW_K031_PERSONALI "un'altra frase lunga per chi vede solo i dati personali")
function(kzero_persone nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI;RIGHE" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K031}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K031}/${base} INGRESSO "${E_PW}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k031)
endfunction()
set(K031_XLSX ${KZERO_K031}/k031-persone.xlsx)
set(K031_LEGGI --profilo PSP-CVA --contratto CT-PERSONE --data 2026-09-10 --riferimento "mail del committente")
set(K031_SCELTE --validita-scheda "1005=presa-in-carico" --stessa-persona "1002=1001")
set(K031_TUTTI --includi-dati-personali --includi-dati-particolari)
set(K031_RIF --riferimento "telefonata del 12/9" --data 2026-09-12)
# La lettura (P8, P15, D10): la 1002 della persona della 1001 con --stessa-persona tra due righe dello stesso file.
kzero_persone(persone_leggi chiuso USCITA 0 FORMATO testo
              CONTIENE "Nuove 5, versioni nuove 0, uguali 0, modifiche a mano che restano 0, ferme 0" "persone nuove 4."
                       "Riga 3, Numero 1001: nuova, SP-000001 versione 1, dal 2026-09-14 al 2027-06-30, andata, persona PT-000001 (nuova) (Rossi, Anna). Chi fa i viaggi: la nostra ditta."
                       "Riga 4, Numero 1002: nuova, SP-000002 versione 1, dal 2026-09-14 al 2027-06-30, ritorno, persona PT-000001 (Rossi, Anna). Chi fa i viaggi: da decidere."
                       "Riga 5, Numero 1003: nuova, SP-000003 versione 1, dal 2026-09-14 al 2027-06-30, andata, persona PT-000002 (nuova) (Bianchi, Luca). Chi fa i viaggi: da decidere."
                       "Riga 6, Numero 1004: nuova, SP-000004 versione 1, dal 2026-09-14 al 2027-06-30, ritorno, persona PT-000003 (nuova) (Bianchi, Lucca). Chi fa i viaggi: un'altra ditta (BETA)."
                       "Riga 7, Numero 1005: nuova, SP-000005 versione 1, dal 2026-09-10 al 2027-06-30"
                       "Avviso K-CTR-210: Le persone PT-000002 e PT-000003 hanno nomi molto simili"
              NON_CONTIENE "Anteprima" "PT-000001 e PT-000002" "Errore"
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ ${K031_LEGGI} ${K031_SCELTE} ${K031_TUTTI} --scrivi @PACCHETTO@)
kzero_persone(persone_leggi_json chiuso USCITA 0 FORMATO json SCHEMA lettura_schede_persona
              CONTIENE "\"schema\": \"lettura_schede_persona\""
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ ${K031_LEGGI} ${K031_SCELTE} --formato json)
# Senza scelta la 1005 si ferma (le altre no); senza i due parametri niente nomi; lo stesso nome e' solo un avviso.
kzero_persone(persone_leggi_anteprima chiuso USCITA 0 FORMATO testo
              CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)." "ferme 1" "persone nuove 4."
                       "Errore K-CTR-205: Riga 7 del file (scheda 1005): il Dal (2026-09-01) e' prima della presa in carico (2026-09-10)"
                       "Avviso K-CTR-210: Le persone PT-000001 e PT-000002 hanno lo stesso nome: sono la stessa persona?"
                       "I nomi delle persone non sono mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme."
              NON_CONTIENE "Rossi" "Bianchi" "Tigli" "Arcobaleno"
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ ${K031_LEGGI} --includi-dati-personali)
kzero_persone(persone_leggi_solo_personali chiuso UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 2 FORMATO testo ERRORE K-ERR-023
              CONTIENE "scrive nella cassaforte le schede persona"
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ ${K031_LEGGI} --scrivi @PACCHETTO@)
kzero_persone(persone_leggi_senza_unioni chiuso USCITA 1 FORMATO testo ERRORE K-ERR-044
              CONTIENE "manca la colonna \"Lunedì / Arrivo\" del profilo PSP-CVA"
              ARGOMENTI leggi-schede-persona ${KZERO_K031}/k031-senza-unioni.xlsx @PACCHETTO@ ${K031_LEGGI})
kzero_persone(persone_leggi_profilo chiuso USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-045
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ --profilo PSP-NESSUNO --contratto CT-PERSONE --data 2026-09-10
                        --riferimento "mail" --formato json)
kzero_persone(persone_leggi_stessa_scritta_male chiuso USCITA 2 FORMATO testo ERRORE K-ERR-014
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ ${K031_LEGGI} --stessa-persona "1002")
# Una riga che non e' nel file (il giro tra due righe, che vuole il ";", nelle prove interne: tests/test_schede_persona.cpp).
kzero_persone(persone_leggi_stessa_fuori_dal_file chiuso USCITA 2 FORMATO testo ERRORE K-ERR-066
              CONTIENE "--stessa-persona: la scheda 1009 (prima di \"=\") non e' nel file."
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ ${K031_LEGGI} --stessa-persona "1009=1001")
# La rilettura dello stesso file: uguali, nessuna scelta serve.
kzero_persone(persone_rileggi letto USCITA 0 FORMATO testo
              CONTIENE "Nuove 0, versioni nuove 0, uguali 5, modifiche a mano che restano 0, ferme 0" "persone nuove 0."
              ARGOMENTI leggi-schede-persona ${K031_XLSX} @PACCHETTO@ --profilo PSP-CVA --contratto CT-PERSONE --data 2026-10-01
                        --riferimento "mail di ottobre" --scrivi @PACCHETTO@)
# L'elenco: nomi e case solo con i due parametri e i due permessi.
kzero_persone(persone_elenco letto USCITA 0 FORMATO testo
              CONTIENE "Scheda SP-000001, Numero 1001, committente CVA, contratto CT-PERSONE, persona PT-000001 (Rossi, Anna)."
                       "andata da casa (Via dei Tigli 4, Pradello, Valle Alta) a L-CENTRO"
                       "a \"Laboratorio Arcobaleno\" (non riconosciuto)" "mezzo attrezzato si', accompagnatore no, tipo disabili / disabili."
              ARGOMENTI schede-persona @PACCHETTO@ ${K031_TUTTI})
kzero_persone(persone_elenco_json letto USCITA 0 FORMATO json SCHEMA elenco_schede_persona
              CONTIENE "Rossi, Anna"
              ARGOMENTI schede-persona @PACCHETTO@ ${K031_TUTTI} --formato json)
kzero_persone(persone_elenco_json_senza_nomi letto USCITA 0 FORMATO json SCHEMA elenco_schede_persona
              NON_CONTIENE "Rossi" "Tigli" "Arcobaleno"
              ARGOMENTI schede-persona @PACCHETTO@ --includi-dati-personali --formato json)
kzero_persone(persone_elenco_solo_personali letto UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
              CONTIENE "Scheda SP-000003, Numero 1003" "andata da casa a un luogo non riconosciuto (il testo e' riservato)"
              NON_CONTIENE "Rossi" "Tigli" "Arcobaleno" "attrezzato"
              ARGOMENTI schede-persona @PACCHETTO@ --includi-dati-personali)
kzero_persone(persone_viaggio_del_giorno letto USCITA 0 FORMATO testo
              CONTIENE "Schede persona, viaggi del 2026-09-14."
                       "Il 2026-09-14: orario del committente 16:00, della ditta provvisorio" "chi lo fa: da decidere"
              ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2026-09-14)
# I comandi a mano.
kzero_persone(persone_nuova letto USCITA 0 FORMATO testo
              RIGHE "nome: Gialli, Paolo" "numero: 2001" "anno: 2026" "dal: 2026-10-01" "al: 2027-06-30" "partenza: casa" "via: Via dei Pini 3"
                    "citta: Pradello" "arrivo: L-CENTRO" "lunedi: 09:00" "fa: nostra" "attrezzato: si"
              CONTIENE "Scheda persona nuova SP-000006, versione 1, dal 2026-10-01 al 2027-06-30" "persona PT-000005, nuova."
              ARGOMENTI nuova-scheda-persona @PACCHETTO@ --contratto CT-PERSONE ${K031_RIF} --scrivi @PACCHETTO@)
kzero_persone(persone_nuova_json letto USCITA 0 FORMATO json SCHEMA scheda_persona
              RIGHE "dal: 2026-10-01" "al: 2027-06-30" "partenza: L-CENTRO" "arrivo: casa" "martedi: 15:30"
              ARGOMENTI nuova-scheda-persona @PACCHETTO@ --contratto CT-PERSONE --persona PT-000004 ${K031_RIF} --formato json)
kzero_persone(persone_nuova_righe_male letto USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050
              RIGHE "colore: rosso"
              ARGOMENTI nuova-scheda-persona @PACCHETTO@ --contratto CT-PERSONE ${K031_RIF} --formato json)
kzero_persone(persone_cambia letto USCITA 0 FORMATO testo
              RIGHE "lunedi: no"
              CONTIENE "Scheda persona SP-000001: versione nuova 2 (a mano), dal 2026-11-02 al 2027-06-30" "cambia: orari. I giorni prima del 2026-11-02 non cambiano."
              ARGOMENTI cambia-scheda-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-11-02 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_persone(persone_togli letto USCITA 0 FORMATO testo
              CONTIENE "Scheda persona SP-000005: tolta la versione 1 (la scheda non c'e' piu'" "il codice non si da' piu')."
              ARGOMENTI togli-scheda-persona @PACCHETTO@ --scheda SP-000005 --tutte ${K031_RIF} --scrivi @PACCHETTO@)
kzero_persone(persone_stessa letto USCITA 0 FORMATO testo
              CONTIENE "Stessa persona: PT-000003 e' la persona PT-000002. Le schede passano a PT-000002: SP-000004"
              NON_CONTIENE "K-CTR-210"
              ARGOMENTI stessa-persona @PACCHETTO@ --persona PT-000003 --come PT-000002 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_persone(persone_stessa_json letto USCITA 0 FORMATO json SCHEMA scheda_persona
              ARGOMENTI stessa-persona @PACCHETTO@ --persona PT-000003 --come PT-000002 --no ${K031_RIF} --formato json)
kzero_persone(persone_cambia_persona letto USCITA 0 FORMATO testo
              RIGHE "nome: Bianchi, Luca"
              CONTIENE "Persona PT-000003 (Bianchi, Luca): nome cambiato."
                       "Avviso K-CTR-210: Le persone PT-000002 e PT-000003 hanno lo stesso nome"
              ARGOMENTI cambia-persona @PACCHETTO@ --persona PT-000003 ${K031_RIF} ${K031_TUTTI})
# K-033, punto 0: il ritorno del mercoledi' (15:45 dentro la regola del centro, 15:30-16:00), non piu' un giorno senza l'orario del centro.
kzero_persone(persone_orario letto USCITA 0 FORMATO testo
              RIGHE "lunedi: confermato" "mercoledi: 15:45"
              CONTIENE "Scheda persona SP-000002, dal 2026-09-21 (i giorni prima non cambiano):"
                       "  mercoledi: orario del committente 16:00, orario della ditta cambiato 15:45."
              ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000002 --dal 2026-09-21 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_persone(persone_chi_fa letto USCITA 0 FORMATO json SCHEMA scheda_persona
              RIGHE "tutti: nostra"
              ARGOMENTI chi-fa-viaggio @PACCHETTO@ --scheda SP-000002 --dal 2026-09-21 ${K031_RIF} --formato json)
kzero_persone(persone_chi_fa_la_nostra_come_ditta letto USCITA 2 FORMATO testo ERRORE K-ERR-067
              RIGHE "lunedi: ditta ALFA"
              ARGOMENTI chi-fa-viaggio @PACCHETTO@ --scheda SP-000002 --dal 2026-09-21 ${K031_RIF})
kzero_persone(persone_sospendi letto USCITA 0 FORMATO testo
              RIGHE "motivo: chiusura"
              CONTIENE "Sospensione scritta: luogo L-CENTRO, dal 2026-12-23 al 2027-01-06, motivo chiusura."
              ARGOMENTI sospendi-schede-persona @PACCHETTO@ --luogo L-CENTRO --dal 2026-12-23 --al 2027-01-06 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_persone(persone_consegna_json letto USCITA 0 FORMATO json SCHEMA scheda_persona
              RIGHE "verso: ritorno" "luogo: casa" "documento: modulo di prova" "autorizzata da: genitore di prova"
              ARGOMENTI consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --al 2026-12-22 ${K031_RIF} ${K031_TUTTI} --formato json)
kzero_persone(persone_consegna_senza_documento letto USCITA 2 FORMATO testo ERRORE K-ERR-069
              RIGHE "verso: ritorno" "luogo: casa" "autorizzata da: genitore di prova"
              ARGOMENTI consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --al 2026-12-22 ${K031_RIF})
kzero_persone(persone_scheda_che_non_c_e letto USCITA 2 FORMATO testo ERRORE K-ERR-064
              RIGHE "lunedi: confermato"
              ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000099 --dal 2026-09-21 ${K031_RIF})
# kzero controlla: gli avvisi delle schede persona; chi apre solo i dati personali non verifica quelli che chiedono i particolari.
kzero_persone(persone_controlla letto USCITA 0 FORMATO testo
              CONTIENE "Avviso K-CTR-210 (schede_persona.json, /persone/2): Le persone PT-000002 e PT-000003 hanno nomi molto simili"
                       "Avviso K-CTR-207 (schede_persona.json, /schede/1): Scheda persona SP-000002"
                       "Avviso K-CTR-212 (schede_persona.json, /schede/3): Scheda persona SP-000004"
              NON_CONTIENE "Errore" "K-CTR-214" "K-CTR-218" "Rossi" "Bianchi"
              ARGOMENTI controlla @PACCHETTO@)
kzero_persone(persone_controlla_solo_personali letto UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
              CONTIENE "K-CTR-199, K-CTR-210, K-CTR-211, K-CTR-215, K-CTR-220, K-CTR-222, K-CTR-231, K-CTR-232, K-CTR-233, K-CTR-234, K-CTR-236, K-CTR-242, K-CTR-249)" "Avviso K-CTR-212 (schede_persona.json, /schede/3)"
              NON_CONTIENE "Errore" "Avviso K-CTR-210" "Rossi"
              ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
# --- K-040: i luoghi ricordati delle schede utente sul programma (la copia "nonni" del K-031: SP-000001 con la versione a mano dal 2026-10-05
# che arriva alla casa PP-01, "Casa Bianchi", Via dei Larici 4; tests/programma/prepara_k031.cmake). L'uscita dice il luogo solo con il codice,
# anche con tutti e due i permessi (D1 e P5 dell'arbitro). Sabotaggi: l'uscita con l'indirizzo o il nome del luogo; la riga o l'elenco persi.
set(K040_RICORDATO "Il luogo privato PP-01 resta in luoghi.json, legato (l'indirizzo si vede solo con i dati personali e particolari insieme): una scheda utente l'ha usato. Si cancella solo a mano, se nessun altro dato lo usa.")
set(K040_LEGGI ${KZERO_K031}/k031-lunedi-cambiato.xlsx @PACCHETTO@ --profilo PSP-CVA --contratto CT-PERSONE --data 2026-09-13
               --riferimento "mail del committente")
# La lettura del file cambiato (presa in carico prima del Dal): la versione nuova vale dal Dal e toglie la versione del file di prima e quella a
# mano dei nonni (D5 dell'arbitro).
kzero_persone(ricordati_lettura nonni USCITA 0 FORMATO testo
              CONTIENE "Riga 3, Numero 1001: versione nuova di SP-000001 versione 3, dal 2026-09-14 al 2027-06-30" "Versioni tolte: 1, 2"
                       "${K040_RICORDATO}"
              NON_CONTIENE "Larici" "Casa Bianchi" "Errore"
              ARGOMENTI leggi-schede-persona ${K040_LEGGI} ${K031_TUTTI})
kzero_persone(ricordati_lettura_json nonni USCITA 0 FORMATO json SCHEMA lettura_schede_persona
              CONTIENE "\"schema_versione\": 2" "\"luoghi_ricordati\": [\n    \"PP-01\"\n  ]"
              NON_CONTIENE "Larici" "Casa Bianchi"
              ARGOMENTI leggi-schede-persona ${K040_LEGGI} ${K031_TUTTI} --formato json)
# togli-scheda-persona dell'ultima versione (la versione a mano dei nonni): la versione 1 riprende la sua fine, PP-01 resta legato per sempre.
kzero_persone(ricordati_togli nonni USCITA 0 FORMATO testo
              CONTIENE "Scheda persona SP-000001: tolta la versione 2." "${K040_RICORDATO}"
              NON_CONTIENE "Larici" "Casa Bianchi" "Errore"
              ARGOMENTI togli-scheda-persona @PACCHETTO@ --scheda SP-000001 --riferimento "scheda scritta per errore" --data 2026-10-06 ${K031_TUTTI})
kzero_persone(ricordati_togli_json nonni USCITA 0 FORMATO json SCHEMA scheda_persona
              CONTIENE "\"schema_versione\": 8" "\"luoghi_ricordati\": [\n    \"PP-01\"\n  ]"
              NON_CONTIENE "Larici" "Casa Bianchi"
              ARGOMENTI togli-scheda-persona @PACCHETTO@ --scheda SP-000001 --riferimento "scheda scritta per errore" --data 2026-10-06 ${K031_TUTTI} --formato json)

# --- Finestre dei centri e calendario delle schede persona (K-032): il pacchetto del K-031 con le aggiunte di tests/esempi/k032-finestre
# (tests/programma/prepara_k032.cmake): "chiuso", "letto", "derogato" (la deroga della SP-000001 il lunedi' 09:30-09:45 fino al
# 2026-12-21), "scaduto" (le 09:40 anche dopo la deroga) e "largo" (il bordo della ditta piu' largo della regola). Dati inventati.
set(KZERO_K032 ${CMAKE_CURRENT_BINARY_DIR}/k032)
add_test(NAME finestre.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DPREPARA=$<TARGET_FILE:prepara_k019> -DCREA=$<TARGET_FILE:crea_xlsx>
                 -DELENCO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco -DPERSONE=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k031-persone
                 -DFINESTRE=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k032-finestre -DUSCITA=${KZERO_K032}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k032.cmake)
set_tests_properties(finestre.prepara PROPERTIES FIXTURES_SETUP k032 LABELS programma)
function(kzero_finestre nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI;RIGHE" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K031}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K032}/${base} INGRESSO "${E_PW}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k032)
endfunction()
set(K032_DEROGA "giorni: lunedi" "dalle: 09:30" "alle: 09:45" "motivo: terapia del mattino (inventato)"
                "autorizzata da: responsabile del centro (inventato)")
# La lettura non rifiuta mai: l'orario del committente fuori dall'orario del centro (K-CTR-219 variante 1) o dalla regola (K-CTR-221).
kzero_finestre(finestre_leggi chiuso USCITA 0 FORMATO testo
               CONTIENE "Nuove 7, versioni nuove 0" "Avviso K-CTR-219: Scheda persona SP-000003: 39 viaggi con l'orario provvisorio del committente fuori dall'orario del centro"
                        "Avviso K-CTR-221: Scheda persona SP-000002: 39 viaggi con l'orario provvisorio del committente fuori dalla regola del centro"
               NON_CONTIENE "Errore"
               ARGOMENTI leggi-schede-persona ${KZERO_K032}/k032-finestre.xlsx @PACCHETTO@ ${K031_LEGGI})
# kzero orario-persona: prima dell'apertura, fuori dalla regola senza deroga, dopo la chiusura, prima della regola al ritorno: K-ERR-071.
kzero_finestre(finestre_orario_prima_dell_apertura letto USCITA 2 FORMATO testo ERRORE K-ERR-071
               RIGHE "lunedi: 08:55"
               CONTIENE "lunedi, 08:55: fuori dall'orario del centro (dal 2026-09-14, 39 viaggi), che nessuna deroga supera"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_finestre(finestre_orario_senza_deroga letto USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-071
               RIGHE "lunedi: 09:40"
               CONTIENE "fuori dalla regola (dal 2026-09-14, 39 viaggi), senza una deroga della scheda che lo ammetta"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K031_RIF} --formato json)
kzero_finestre(finestre_ritorno_dopo_la_chiusura letto USCITA 2 FORMATO testo ERRORE K-ERR-071
               RIGHE "lunedi: 16:35"
               CONTIENE "lunedi, 16:35: fuori dall'orario del centro"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000002 --dal 2026-09-14 ${K031_RIF})
kzero_finestre(finestre_ritorno_prima_della_regola letto USCITA 2 FORMATO testo ERRORE K-ERR-071
               RIGHE "lunedi: 15:50"
               CONTIENE "lunedi, 15:50: fuori dalla regola" "regola 16:00-16:30 (finestra_centri del regolamento R-TN)"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000002 --dal 2026-09-14 ${K031_RIF})
# La deroga: scritta (dato particolare: senza --includi-dati-particolari non si vede), oltre l'orario del centro rifiutata (K-ERR-070).
kzero_finestre(finestre_deroga letto USCITA 0 FORMATO testo
               RIGHE ${K032_DEROGA}
               CONTIENE "Deroga scritta per la scheda persona SP-000001: lunedi, dal 2026-09-14 al 2026-12-21, ammessi gli orari dalle 09:30 alle 09:45"
                        "Viaggi nei suoi giorni: 15."
               ARGOMENTI deroga-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --al 2026-12-21 ${K031_RIF} ${K031_TUTTI})
kzero_finestre(finestre_deroga_json letto USCITA 0 FORMATO json SCHEMA scheda_persona
               RIGHE ${K032_DEROGA}
               CONTIENE "\"azione\": \"deroga\"" "\"deroga\": null" "\"deroga_riservata\": true"
               NON_CONTIENE "terapia del mattino"
               ARGOMENTI deroga-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --al 2026-12-21 ${K031_RIF} --formato json)
kzero_finestre(finestre_deroga_oltre_l_orario letto USCITA 2 FORMATO testo ERRORE K-ERR-070
               RIGHE "giorni: lunedi" "dalle: 08:50" "alle: 09:45" "motivo: x" "autorizzata da: y"
               CONTIENE "esce dall'orario del centro" "nessuna deroga supera l'orario del centro"
               ARGOMENTI deroga-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --al 2026-12-21 ${K031_RIF})
# Con la deroga (e la scelta di gennaio): le 09:40 si scrivono; i viaggi coperti da una deroga solo con i dati particolari.
kzero_finestre(finestre_orario_con_deroga derogato USCITA 0 FORMATO testo
               PREPARA orario-persona @PACCHETTO@ --scheda SP-000001 --dal 2027-01-11 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                       --password-da-ingresso
               PREPARA_INGRESSO "${PW_K031}" "lunedi: confermato"
               RIGHE "lunedi: 09:40"
               CONTIENE "lunedi: orario del committente 09:00, orario della ditta cambiato 09:40."
                        "finestra: 15 viaggi (15 fuori dalla regola, coperti da una deroga)"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K031_RIF} ${K031_TUTTI})
kzero_finestre(finestre_orario_con_deroga_senza_particolari derogato USCITA 0 FORMATO json SCHEMA scheda_persona
               PREPARA orario-persona @PACCHETTO@ --scheda SP-000001 --dal 2027-01-11 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                       --password-da-ingresso
               PREPARA_INGRESSO "${PW_K031}" "lunedi: confermato"
               RIGHE "lunedi: 09:40"
               CONTIENE "\"fuori_regola\": 15" "\"coperti_da_deroga\": null"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K031_RIF} --formato json)
# Le terapie: l'anticipo della ditta all'andata (confermare le 10:00 non basta), le 09:50 si'.
kzero_finestre(finestre_terapia_anticipo letto USCITA 2 FORMATO testo ERRORE K-ERR-071
               RIGHE "martedi: confermato"
               CONTIENE "martedi, 10:00: fuori dal bordo della ditta (dal 2026-09-15, 41 viaggi)" "orario fisso: arrivo non dopo l'appuntamento delle 10:00"
                        "bordo della ditta fino alle 09:55 (anticipo 5 minuti)"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000004 --dal 2026-09-14 ${K031_RIF})
kzero_finestre(finestre_terapia letto USCITA 0 FORMATO testo
               RIGHE "martedi: 09:50"
               CONTIENE "finestra: 41 viaggi (41 dentro la regola)" "l'orario del centro non si controlla, l'appuntamento si'"
               ARGOMENTI orario-persona @PACCHETTO@ --scheda SP-000004 --dal 2026-09-14 ${K031_RIF})
# kzero controlla: gli avvisi delle finestre; la deroga scaduta (dato particolare); il bordo della ditta piu' largo (errore).
kzero_finestre(finestre_controlla letto USCITA 0 FORMATO testo
               CONTIENE "Avviso K-CTR-225 (schede_persona.json, /schede/5): Scheda persona SP-000006: per 41 viaggi"
                        "Avviso K-CTR-225 (scuole.json, /scuole/6): Il centro SC-TERAPIE"
                        "Avviso K-CTR-226 (scuole.json, /scuole/0): Il calendario di SC-MEDIE"
               NON_CONTIENE "Errore" "K-CTR-223" "K-CTR-220" "Neri"
               ARGOMENTI controlla @PACCHETTO@)
kzero_finestre(finestre_controlla_scaduto scaduto USCITA 0 FORMATO testo
               CONTIENE "Avviso K-CTR-220 (schede_persona.json, /schede/0): Scheda persona SP-000001: 24 viaggi della ditta con l'orario fuori dalla regola del centro dopo la fine della sua deroga, scaduta il 2026-12-21 (il primo il 2027-01-11"
               ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_finestre(finestre_controlla_scaduto_solo_personali scaduto UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
               CONTIENE "K-CTR-220, K-CTR-222"
               NON_CONTIENE "Avviso K-CTR-220" "2026-12-21"
               ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
kzero_finestre(finestre_controlla_largo largo USCITA 1 FORMATO testo RESOCONTO
               CONTIENE "Errore K-CTR-223 (aziende.json, /aziende/0/finestre_centri/0): Il bordo della ditta ALFA"
                        "(45 minuti all'andata, 20 al ritorno) e' piu' largo della regola del regolamento R-TN"
               ARGOMENTI controlla @PACCHETTO@)
# kzero schede-persona: il calendario (Natale chiuso, Carnevale aperto al centro e chiuso a scuola), le deroghe solo con i particolari.
kzero_finestre(finestre_elenco_natale letto USCITA 0 FORMATO testo
               CONTIENE "Luogo che conta: il centro SC-SOCIO (L-SOCIO), calendario CAL-SOCIO." "il calendario dice chiuso: nessun viaggio"
               ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2026-12-28)
kzero_finestre(finestre_elenco_carnevale letto USCITA 0 FORMATO testo
               CONTIENE "il calendario dice aperto" "Finestra: l'orario del committente (provvisorio) 09:00 e' dentro la finestra"
               ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2027-02-08)
kzero_finestre(finestre_elenco_carnevale_scuola letto USCITA 0 FORMATO testo
               CONTIENE "Luogo che conta: la scuola SC-MEDIE (L-MEDIE), calendario CAL-SCUOLA." "il calendario dice chiuso: nessun viaggio"
               ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000007 --data 2027-02-08)
kzero_finestre(finestre_elenco_senza_particolari derogato UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
               CONTIENE "Deroghe alle finestre: riservate (dati particolari: --includi-dati-particolari)."
               NON_CONTIENE "terapia del mattino" "09:45" "responsabile"
               ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --includi-dati-personali)
kzero_finestre(finestre_elenco_con_particolari derogato USCITA 0 FORMATO testo
               CONTIENE "Deroga: scheda SP-000001, lunedi, dal 2026-09-14 al 2026-12-21, orari dalle 09:30 alle 09:45, motivo \"terapia del mattino (inventato)\", chi l'ha autorizzata: responsabile del centro (inventato)."
               ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 ${K031_TUTTI})
kzero_finestre(finestre_elenco_json derogato USCITA 0 FORMATO json SCHEMA elenco_schede_persona
               CONTIENE "\"luogo_che_conta\"" "\"calendario\": \"chiuso\""
               ARGOMENTI schede-persona @PACCHETTO@ --data 2026-12-28 ${K031_TUTTI} --formato json)
kzero_finestre(finestre_elenco_json_senza_particolari derogato USCITA 0 FORMATO json SCHEMA elenco_schede_persona
               CONTIENE "\"riservate\": true"
               NON_CONTIENE "terapia del mattino"
               ARGOMENTI schede-persona @PACCHETTO@ --data 2027-02-08 --formato json)
# Una sospensione per luogo che non toglie nessun giorno in piu' del calendario: avviso K-CTR-227, la sospensione resta.
kzero_finestre(finestre_sospensione_doppione letto USCITA 0 FORMATO testo
               RIGHE "motivo: chiusura"
               CONTIENE "Sospensione scritta: luogo L-SOCIO, dal 2026-12-24 al 2027-01-06, motivo chiusura." "Avviso K-CTR-227"
               ARGOMENTI sospendi-schede-persona @PACCHETTO@ --luogo L-SOCIO --dal 2026-12-24 --al 2027-01-06 ${K031_RIF})

# --- Casa e punto della persona (K-033): la copia "letto" del K-032 con le aggiunte di tests/esempi/k033-casa
# (tests/programma/prepara_k033.cmake): "base" (in piu' il regolamento R-OBB, "obbligatorio", il contratto CT-OBB e la scheda SP-000008 della
# persona nuova PT-000006), "casa" (le case), "punti" (i tre punti di PT-000001) e "trasloco" (l'eccezione "a casa" del lunedi' e il trasloco
# dall'11/1). Dati inventati.
set(KZERO_K033 ${CMAKE_CURRENT_BINARY_DIR}/k033)
add_test(NAME casa.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK032=${KZERO_K032}
                 -DFINESTRE=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k032-finestre -DPERSONE=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k031-persone
                 -DCASA=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k033-casa -DUSCITA=${KZERO_K033}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k033.cmake)
set_tests_properties(casa.prepara PROPERTIES FIXTURES_SETUP k033 FIXTURES_REQUIRED k032 LABELS programma)
function(kzero_casa nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI;RIGHE" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K031}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K033}/${base} INGRESSO "${E_PW}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k033)
endfunction()
set(K033_CASA1 "casa: CASA-0001" "via: Via dei Castagni" "civico: 7" "frazione: Borgo di sopra" "comune: Pradello" "cap: 38099"
    "coordinate: 46.4102, 11.0598")
set(K033_NONNI "verso: ritorno" "luogo: PP-05" "nome: casa dei nonni" "via: Via dei Tigli" "civico: 12" "comune: Pradello" "giorni: mercoledi"
    "documento: modulo firmato dai genitori il 10/9, la nonna lo riceve (inventato)" "autorizzata da: la madre (inventato)")
set(K033_PERIODO --persona PT-000001 --dal 2026-09-14 --al 2027-06-30)
# I dati personali e particolari di prova delle case e dei punti: legati (indirizzi) o particolari (documento), mai visibili senza tutti e
# due i permessi.
set(K033_NASCOSTI "Castagni" "Borgo di sopra" "46.4102" "Tigli" "casa dei nonni" "la madre" "il padre" "modulo" "Neri, Paolo")

# La casa (P1-P5): nuova con l'indirizzo a campi; senza i parametri l'indirizzo non si vede. Sabotaggio: l'indirizzo visibile senza
# --includi-dati-particolari.
kzero_casa(casa_nuova base USCITA 0 FORMATO testo
           RIGHE ${K033_CASA1}
           CONTIENE "Casa della persona PT-000001 (Neri, Paolo) dal 2026-09-14 (i giorni prima non cambiano): CASA-0001 (nuova: un luogo privato porta a porta in luoghi.json)."
                    "La casa giorno per giorno: dal 2026-09-14 al 2027-08-31: CASA-0001."
                    "Indirizzo di CASA-0001: via: Via dei Castagni; civico: 7; frazione: Borgo di sopra; comune: Pradello; cap: 38099; coordinate: 46.4102, 11.0598."
           NON_CONTIENE "Errore"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(casa_nuova_senza_dati base USCITA 0 FORMATO testo
           RIGHE ${K033_CASA1}
           CONTIENE "Casa della persona PT-000001 dal 2026-09-14 (i giorni prima non cambiano): CASA-0001 (nuova"
                    "L'indirizzo e' un dato personale legato: si vede con --includi-dati-personali e --includi-dati-particolari insieme."
           NON_CONTIENE ${K033_NASCOSTI}
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@ --includi-dati-personali)
kzero_casa(casa_json casa USCITA 0 FORMATO json SCHEMA scheda_persona
           RIGHE "casa: CASA-0009" "via: Via dei Pini" "civico: 3" "comune: Pradello"
           CONTIENE "\"azione\": \"casa\"" "\"scritto\": false"
           NON_CONTIENE "Via dei Pini"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --formato json)
kzero_casa(casa_json_con_dati casa USCITA 0 FORMATO json SCHEMA scheda_persona
           RIGHE "casa: CASA-0009" "via: Via dei Pini" "civico: 3" "comune: Pradello"
           CONTIENE "\"azione\": \"casa\"" "Via dei Pini"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --formato json ${K031_TUTTI})
# I rifiuti della casa (K-ERR-072): il vecchio testo con via e civico (P4: togliere la riga), un luogo pubblico, "nessuna" con un
# indirizzo, una casa che c'e' gia' con un indirizzo, un codice con il nome della persona (D2).
kzero_casa(casa_indirizzo_e_via base USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "casa: CASA-0001" "indirizzo: Via dei Castagni 7" "via: Via dei Castagni"
           CONTIENE "togli la riga \"indirizzo:\" e scrivi l'indirizzo a campi"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_luogo_pubblico base USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "casa: F-PRADELLO"
           CONTIENE "F-PRADELLO e' un luogo pubblico: la casa e' sempre un luogo privato porta a porta"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_nessuna_con_indirizzo casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "casa: nessuna" "via: Via dei Pini"
           CONTIENE "Con \"casa: nessuna\" non si scrive un indirizzo."
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_che_esiste_con_indirizzo casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "casa: CASA-0001" "via: Via dei Pini"
           CONTIENE "La casa CASA-0001 c'e' gia': il suo indirizzo si corregge con kzero indirizzo-casa --casa CASA-0001"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000002 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_codice_con_il_nome casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "casa: CASA-NERI"
           CONTIENE "contiene una parola del nome della persona: il codice e' un dato comune"
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
# La stessa casa di un'altra persona (fratelli): ammessa, detta; la voce che cominciava lo stesso giorno sostituita.
kzero_casa(casa_sostituita casa USCITA 0 FORMATO testo
           RIGHE "casa: CASA-0003"
           CONTIENE "Casa della persona PT-000001 dal 2026-09-14 (i giorni prima non cambiano): CASA-0003."
                    "Voci della storia sostituite (cominciavano da quel giorno in poi): 1." "La stessa casa, quel giorno, anche per: PT-000002."
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 ${K031_RIF} --scrivi @PACCHETTO@)
# Il trasloco dall'11/1 (P2): i giorni prima non cambiano; l'indirizzo della scheda ora e' diverso dalla casa (K-CTR-232). Sabotaggio: un
# trasloco che cambia i giorni prima del suo dal.
kzero_casa(casa_trasloco casa USCITA 0 FORMATO testo
           RIGHE "casa: CASA-0004" "via: Via dei Mulini" "civico: 2" "comune: Valfonda" "coordinate: 46.3990, 11.0488"
           CONTIENE "Casa della persona PT-000001 (Neri, Paolo) dal 2027-01-11 (i giorni prima non cambiano): CASA-0004 (nuova"
                    "La casa giorno per giorno: dal 2027-01-11 al 2027-08-31: CASA-0004."
                    "Avviso K-CTR-232: Scheda persona SP-000001, versione 1: l'indirizzo scritto sulla scheda (nel file del committente o a mano) e' diverso da quello della casa CASA-0004."
           ARGOMENTI casa-persona @PACCHETTO@ --persona PT-000001 --dal 2027-01-11 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(casa_trasloco_giorno_prima trasloco USCITA 0 FORMATO testo
           CONTIENE "Lato della casa: sale a casa (CASA-0001)." "Casa di PT-000001 dal 2027-01-11: CASA-0004"
           NON_CONTIENE "sale a casa (CASA-0004)"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2027-01-08)
kzero_casa(casa_trasloco_giorno_dopo trasloco USCITA 0 FORMATO testo
           CONTIENE "Lato della casa: sale a casa (CASA-0004)."
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2027-01-11)
# La correzione dell'indirizzo (P3): a pezzi, per tutti i giorni; resta scritto quali campi, mai i valori. I rifiuti.
kzero_casa(casa_correzione casa USCITA 0 FORMATO testo
           RIGHE "civico: 4" "coordinate: 46.3702, 11.0911"
           CONTIENE "Casa CASA-0002: indirizzo corretto (civico, coordinate). Vale per tutti i giorni: l'indirizzo e' uno solo (per un trasloco, kzero casa-persona)."
                    "Indirizzo di CASA-0002: via: Via delle Rose; civico: 4; comune: Montebrino; coordinate: 46.3702, 11.0911."
           ARGOMENTI indirizzo-casa @PACCHETTO@ --casa CASA-0002 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(casa_correzione_nell_elenco casa USCITA 0 FORMATO testo
           PREPARA indirizzo-casa @PACCHETTO@ --casa CASA-0002 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "civico: 4"
           CONTIENE "Indirizzo di CASA-0002 corretto il 2026-09-12 (telefonata del 12/9): civico."
           NON_CONTIENE "civico: 4;"
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000006)
kzero_casa(casa_correzione_uguale casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "via: Via dei Castagni"
           CONTIENE "L'indirizzo della casa CASA-0001 e' gia' cosi': niente cambia."
           ARGOMENTI indirizzo-casa @PACCHETTO@ --casa CASA-0001 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_correzione_non_casa casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "civico: 4"
           CONTIENE "'F-PRADELLO' non e' una casa porta a porta del pacchetto"
           ARGOMENTI indirizzo-casa @PACCHETTO@ --casa F-PRADELLO ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_correzione_vecchio_testo casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           RIGHE "indirizzo: Via dei Castagni 7"
           CONTIENE "togli la riga \"indirizzo:\""
           ARGOMENTI indirizzo-casa @PACCHETTO@ --casa CASA-0001 ${K031_RIF} --scrivi @PACCHETTO@)
# La lettura del file con un indirizzo diverso (P6, P7): l'avviso K-CTR-232 per le versioni scritte, la casa non cambia. Sabotaggi: la
# lettura che cambia la casa; "indirizzo diverso" mai dato.
kzero_casa(casa_lettura_indirizzo_diverso casa USCITA 0 FORMATO testo
           CONTIENE "Nuove 0, versioni nuove 2, uguali 5"
                    "Avviso K-CTR-232: Scheda persona SP-000001, versione 2: l'indirizzo scritto sulla scheda (nel file del committente o a mano) e' diverso da quello della casa CASA-0001."
                    "Avviso K-CTR-232: Scheda persona SP-000002, versione 2:"
           NON_CONTIENE "Errore" "SP-000003, versione 1"
           ARGOMENTI leggi-schede-persona ${KZERO_K033}/k033-indirizzo.xlsx @PACCHETTO@ --profilo PSP-CVA --contratto CT-PERSONE --data 2026-10-30
                     --validita presa-in-carico --riferimento "mail del committente" --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(casa_lettura_non_cambia_la_casa casa USCITA 0 FORMATO testo
           PREPARA leggi-schede-persona ${KZERO_K033}/k033-indirizzo.xlsx @PACCHETTO@ --profilo PSP-CVA --contratto CT-PERSONE --data 2026-10-30
                   --validita presa-in-carico --riferimento "mail del committente" --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}"
           CONTIENE "andata da casa (Via dei Faggi 3" "Lato della casa: sale a casa (CASA-0001)."
                    "Indirizzo di CASA-0001: via: Via dei Castagni; civico: 7;"
           NON_CONTIENE "Indirizzo di CASA-0001: via: Via dei Faggi"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2026-11-02 ${K031_TUTTI})
# Nemmeno la casa di un'altra persona del file cambia. Sabotaggio: la lettura che cambia una casa.
kzero_casa(casa_lettura_non_cambia_le_altre_case casa USCITA 0 FORMATO testo
           PREPARA leggi-schede-persona ${KZERO_K033}/k033-indirizzo.xlsx @PACCHETTO@ --profilo PSP-CVA --contratto CT-PERSONE --data 2026-10-30
                   --validita presa-in-carico --riferimento "mail del committente" --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}"
           CONTIENE "Casa di PT-000002 dal 2026-09-14: CASA-0003" "Casa di PT-000006 dal 2026-09-14: CASA-0002"
                    "Casa di PT-000004 dal 2026-09-14: nessuna"
           ARGOMENTI schede-persona @PACCHETTO@ ${K031_TUTTI})
# "Visto, va bene" (D7): per una versione e le sue case; niente da segnare = rifiuto.
kzero_casa(casa_indirizzo_visto casa USCITA 0 FORMATO testo
           CONTIENE "Scheda persona SP-000003, versione 1: \"visto\" sull'indirizzo della scheda diverso da quello di CASA-0003."
           ARGOMENTI indirizzo-visto @PACCHETTO@ --scheda SP-000003 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(casa_indirizzo_visto_controlla casa USCITA 0 FORMATO testo
           PREPARA indirizzo-visto @PACCHETTO@ --scheda SP-000003 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}"
           NON_CONTIENE "K-CTR-232"
           ARGOMENTI controlla @PACCHETTO@ ${K031_TUTTI})
kzero_casa(casa_indirizzo_visto_json casa USCITA 0 FORMATO json SCHEMA scheda_persona
           CONTIENE "\"azione\": \"indirizzo_visto\"" "\"indirizzo_visto\": {"
           ARGOMENTI indirizzo-visto @PACCHETTO@ --scheda SP-000003 ${K031_RIF} --formato json)
kzero_casa(casa_indirizzo_visto_niente casa USCITA 2 FORMATO testo ERRORE K-ERR-072
           CONTIENE "La versione 1 della scheda SP-000001 non scrive un indirizzo diverso da quello della casa della persona (K-CTR-232)"
           ARGOMENTI indirizzo-visto @PACCHETTO@ --scheda SP-000001 ${K031_RIF} --scrivi @PACCHETTO@)
# kzero controlla (P5, P8): persona senza casa ("nessuna" compresa), casa senza civico ne' coordinate, indirizzo della scheda diverso. Con
# i soli dati personali gli avvisi sugli indirizzi non sono verificati.
kzero_casa(casa_controlla casa USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-231 (luoghi.json, /luoghi_privati/6): Il luogo privato CASA-0002 (la casa o il punto di una persona delle schede persona) ha la via ma non il civico ne' le coordinate"
                    "Avviso K-CTR-230 (schede_persona.json, /schede/3): Scheda persona SP-000004: la persona PT-000003 non ha una casa scritta per nessuno dei suoi 41 viaggi del periodo"
                    "Avviso K-CTR-230 (schede_persona.json, /schede/5): Scheda persona SP-000006: la persona PT-000004"
                    "Avviso K-CTR-232 (schede_persona.json, /schede/2/versioni/0): Scheda persona SP-000003, versione 1"
           NON_CONTIENE "K-CTR-230 (schede_persona.json, /schede/0)" "K-CTR-232 (schede_persona.json, /schede/0" "Errore"
           ARGOMENTI controlla @PACCHETTO@ ${K031_TUTTI})
kzero_casa(casa_controlla_solo_personali casa UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
           CONTIENE "K-CTR-231, K-CTR-232, K-CTR-233, K-CTR-234, K-CTR-236"
           NON_CONTIENE "Avviso K-CTR-231" "Avviso K-CTR-232" "Castagni" "Via del Lago" "Via delle Rose"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)

# Il punto fuori casa (P9-P12): la salita con R-TN "consigliato" (avviso K-CTR-233), poi il documento (l'avviso sparisce).
kzero_casa(punto_consigliato casa USCITA 0 FORMATO testo
           RIGHE "verso: andata" "luogo: F-PRADELLO" "giorni: lunedi"
           CONTIENE "Punto fuori casa PU-000001 per la persona PT-000001 (Neri, Paolo) (andata): sale in F-PRADELLO, lunedi, dal 2026-09-14 al 2027-06-30."
                    "Viaggi che passano dal punto: 39 (il primo il 2026-09-14)." "Regola del regolamento per salire fuori casa: documento consigliato."
                    "Avviso K-CTR-233: Il punto PU-000001 (andata): la persona sale fuori casa senza il documento della famiglia."
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(punto_completa punti USCITA 0 FORMATO testo
           RIGHE "documento: modulo firmato dai genitori il 10/9 (inventato)" "autorizzata da: la madre (inventato)"
           CONTIENE "Punto fuori casa PU-000001: documento scritto (per la persona PT-000001 (Neri, Paolo) (andata)"
                    "Documento della famiglia: \"modulo firmato dai genitori il 10/9 (inventato)\", chi l'ha autorizzato: la madre (inventato)."
           NON_CONTIENE "K-CTR-233"
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000001 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(punto_completa_gia_scritto punti USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "documento: un altro modulo (inventato)" "autorizzata da: il padre (inventato)"
           CONTIENE "Il documento del punto PU-000002 non si puo' completare (se c'e' gia' e' un dato particolare: si vede con --includi-dati-particolari, qui o in kzero schede-persona): per un documento nuovo, si accorcia il punto (--fino-al)"
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000002 ${K031_RIF} --scrivi @PACCHETTO@)
# R-OBB "obbligatorio" (contratto CT-OBB): senza documento rifiutato, con il documento scritto. Sabotaggi: "obbligatorio" accettato senza
# documento; la regola presa da un altro contratto.
kzero_casa(punto_obbligatorio casa USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: andata" "luogo: F-MONTEBRINO" "giorni: lunedi"
           CONTIENE "Il regolamento R-OBB (punto art. 9) del contratto CT-OBB (scheda SP-000008) chiede il documento per salire fuori casa (\"obbligatorio\")."
           ARGOMENTI punto-persona @PACCHETTO@ --persona PT-000006 --dal 2026-09-14 --al 2027-06-30 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_obbligatorio_con_documento casa USCITA 0 FORMATO testo
           RIGHE "verso: andata" "luogo: F-MONTEBRINO" "giorni: lunedi" "documento: modulo della Comunita' firmato il 11/9 (inventato)"
                 "autorizzata da: il padre (inventato)"
           CONTIENE "Punto fuori casa PU-000001 per la persona PT-000006 (Verdi, Anna) (andata): sale in F-MONTEBRINO, lunedi"
                    "Regola del regolamento per salire fuori casa: documento obbligatorio (contratto della scheda SP-000008)."
           NON_CONTIENE "K-CTR-233" "K-CTR-234"
           ARGOMENTI punto-persona @PACCHETTO@ --persona PT-000006 --dal 2026-09-14 --al 2027-06-30 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
# La discesa fuori casa vuole sempre il documento (P10); "consegna: nessuno" solo al ritorno; documento e chi l'ha autorizzato insieme.
kzero_casa(punto_discesa_senza_documento casa USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: ritorno" "luogo: F-PRADELLO" "giorni: martedi"
           CONTIENE "Per scendere fuori casa serve sempre il documento della famiglia"
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_andata_consegna_nessuno casa USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: andata" "luogo: F-PRADELLO" "giorni: lunedi" "consegna: nessuno"
           CONTIENE "\"consegna: nessuno\" vale solo al ritorno (dove la persona scende)"
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_documento_senza_chi casa USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: ritorno" "luogo: F-PRADELLO" "giorni: lunedi" "documento: modulo (inventato)"
           CONTIENE "\"documento:\" e \"autorizzata da:\" vanno insieme."
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@)
# Dai nonni il mercoledi' (P14: il codice nuovo crea un luogo privato porta a porta); in autonomia il venerdi' (l'eccezione legata).
kzero_casa(punto_nonni casa USCITA 0 FORMATO testo
           RIGHE ${K033_NONNI}
           CONTIENE "Punto fuori casa PU-000001 per la persona PT-000001 (Neri, Paolo) (ritorno): scende in PP-05 (nuovo: un luogo privato porta a porta in luoghi.json), mercoledi, dal 2026-09-14 al 2027-06-30."
                    "Indirizzo di PP-05: nome: casa dei nonni; via: Via dei Tigli; civico: 12; comune: Pradello."
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(punto_nonni_senza_dati casa USCITA 0 FORMATO testo
           RIGHE ${K033_NONNI}
           CONTIENE "Punto fuori casa PU-000001 per la persona PT-000001 (ritorno): scende in PP-05"
           NON_CONTIENE ${K033_NASCOSTI}
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_autonomia casa USCITA 0 FORMATO testo
           RIGHE "verso: ritorno" "luogo: F-PRADELLO" "giorni: venerdi" "documento: modulo di autonomia firmato il 10/9 (inventato)"
                 "autorizzata da: il padre (inventato)" "consegna: nessuno"
           CONTIENE "Punto fuori casa PU-000001 per la persona PT-000001 (Neri, Paolo) (ritorno): scende in F-PRADELLO, venerdi"
                    "Scritta anche l'eccezione alla consegna legata: scende senza un responsabile in F-PRADELLO, fino al 2027-06-30."
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
# Altri rifiuti: un punto che si sovrappone a un altro dello stesso verso; un punto che non servirebbe (nessun viaggio dal lato della casa
# quei giorni); la casa stessa come punto.
kzero_casa(punto_sovrapposto punti USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: andata" "luogo: F-MONTEBRINO" "giorni: lunedi"
           CONTIENE "C'e' gia' il punto PU-000001 (andata, dal 2026-09-14 al 2027-06-30) che vale anche il 2026-09-14: si sovrappone"
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_senza_viaggi casa USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: andata" "luogo: F-PRADELLO" "giorni: lunedi"
           CONTIENE "Nessun viaggio di PT-000002 (andata, nei giorni e nel periodo del punto) parte da casa o arriva a casa"
           ARGOMENTI punto-persona @PACCHETTO@ --persona PT-000002 --dal 2026-09-14 --al 2027-06-30 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_a_casa casa USCITA 2 FORMATO testo ERRORE K-ERR-073
           RIGHE "verso: andata" "luogo: CASA-0001" "giorni: lunedi"
           CONTIENE "CASA-0001 e' la casa di PT-000001 in tutti i giorni del punto: il punto e' fuori casa."
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@)
# Togliere: un punto senza eccezione si toglie; con l'eccezione legata prima si toglie quella.
kzero_casa(punto_togli punti USCITA 0 FORMATO testo
           CONTIENE "Punto fuori casa PU-000002 tolto (il codice non si da' piu'): era per la persona PT-000001 (ritorno): scende in PP-05, mercoledi"
                    "Tolto anche il luogo privato PP-05 da luoghi.json, con il suo indirizzo: nessun altro dato lo usava."
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000002 --togli ${K031_RIF} --scrivi @PACCHETTO@)
# K-034, punto 0 (difetto E1): con porta_a_porta_sensibile falso il luogo privato del punto tolto non resta senza legame. Lo usa ancora
# un'eccezione alla consegna (che non lega il luogo): rifiutato, dice chi lo usa; e' anche il punto di un'altra persona: resta, legato.
# Sabotaggi: --togli accettato con il luogo senza legame; il luogo tolto anche se usato.
kzero_casa(punto_togli_luogo_usato e1 USCITA 2 FORMATO testo ERRORE K-ERR-073
           PREPARA consegna-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "verso: ritorno" "luogo: PP-05" "giorni: mercoledi" "documento: modulo (inventato)"
                            "autorizzata da: la madre (inventato)"
           CONTIENE "Il luogo privato PP-05 del punto PU-000002 e' usato ancora da: schede_persona.json /consegne/"
                    "Senza il punto non sarebbe piu' legato" "Niente e' cambiato."
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000002 --togli ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_togli_luogo_legato e1 USCITA 0 FORMATO testo
           PREPARA punto-persona @PACCHETTO@ --persona PT-000002 --dal 2026-09-14 --al 2027-06-30 ${K031_RIF} --scrivi @PACCHETTO@
                   --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "verso: andata" "luogo: PP-05" "giorni: mercoledi"
           CONTIENE "Punto fuori casa PU-000002 tolto"
                    "Il luogo privato PP-05 resta in luoghi.json: lo usano altri dati, e resta legato"
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000002 --togli ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_togli_json e1 USCITA 0 FORMATO json SCHEMA scheda_persona
           CONTIENE "\"tolto\": true" "\"codice\": \"PP-05\""
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000002 --togli ${K031_RIF} --formato json)
kzero_casa(punto_togli_con_eccezione punti USCITA 2 FORMATO testo ERRORE K-ERR-073
           CONTIENE "Al punto PU-000003 e' legata un'eccezione alla consegna: prima si toglie quella (kzero consegna-persona --persona PT-000001 --dal GIORNO --togli"
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000003 --togli ${K031_RIF} --scrivi @PACCHETTO@)
# Accorciare (risposta dell'arbitro): solo prima dell'ultimo giorno e non prima del primo; i giorni prima non cambiano.
kzero_casa(punto_accorciato punti USCITA 0 FORMATO testo
           CONTIENE "Punto fuori casa PU-000001 accorciato: vale fino al 2026-12-21 (prima fino al 2027-06-30); i giorni prima non cambiano."
                    "Viaggi che passano dal punto: 15 (il primo il 2026-09-14)."
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000001 --fino-al 2026-12-21 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(punto_accorciato_nell_elenco punti USCITA 0 FORMATO testo
           PREPARA punto-persona @PACCHETTO@ --punto PU-000001 --fino-al 2026-12-21 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                   --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}"
           CONTIENE "Punto fuori casa PU-000001: PT-000001 (andata), sale in F-PRADELLO, lunedi, dal 2026-09-14 al 2026-12-21; documento della famiglia: nessuno.\n  Accorciato il 2026-09-12 (telefonata del 12/9): prima fino al 2027-06-30."
                    "Lato della casa: sale a casa (CASA-0001)."
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2026-12-28 ${K031_TUTTI})
kzero_casa(punto_accorciato_con_eccezione punti USCITA 0 FORMATO testo
           CONTIENE "Punto fuori casa PU-000003 accorciato: vale fino al 2026-11-30 (prima fino al 2027-06-30); i giorni prima non cambiano."
                    "Accorciata anche l'eccezione alla consegna legata: scende senza un responsabile in F-PRADELLO, fino al 2026-11-30."
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000003 --fino-al 2026-11-30 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(punto_accorciato_prima_del_dal punti USCITA 2 FORMATO testo ERRORE K-ERR-073
           CONTIENE "--fino-al (2026-09-13) e' prima del primo giorno del punto (2026-09-14): per toglierlo tutto, --togli."
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000001 --fino-al 2026-09-13 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_allungato punti USCITA 2 FORMATO testo ERRORE K-ERR-073
           CONTIENE "Un punto si accorcia soltanto: --fino-al deve essere prima del suo ultimo giorno (2027-06-30)."
           ARGOMENTI punto-persona @PACCHETTO@ --punto PU-000001 --fino-al 2027-07-30 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(punto_json punti USCITA 0 FORMATO json SCHEMA scheda_persona
           RIGHE "verso: andata" "luogo: F-MONTEBRINO" "giorni: martedi"
           CONTIENE "\"codice\": \"PU-000004\"" "\"regola\": \"consigliato\"" "\"documento_riservato\": true"
           ARGOMENTI punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --formato json)
# L'elenco con --data su tre giorni (P13): il lunedi' sale alla fermata, il mercoledi' scende dai nonni, il venerdi' scende alla fermata in
# autonomia. Sabotaggio: un punto che vale fuori dal suo periodo, dai suoi giorni o dal suo verso.
kzero_casa(punto_elenco_lunedi punti USCITA 0 FORMATO testo
           CONTIENE "Lato della casa: sale al punto PU-000001 (F-PRADELLO)." "Lato della casa: scende a casa (CASA-0001)."
           NON_CONTIENE "consegna con l'eccezione scritta"
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --data 2026-09-14 ${K031_TUTTI})
kzero_casa(punto_elenco_mercoledi punti USCITA 0 FORMATO testo
           CONTIENE "Lato della casa: sale a casa (CASA-0001)." "Lato della casa: scende al punto PU-000002 (PP-05)."
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --data 2026-09-16 ${K031_TUTTI})
kzero_casa(punto_elenco_venerdi punti USCITA 0 FORMATO testo
           CONTIENE "consegna con l'eccezione scritta" "Lato della casa: scende al punto PU-000003 (F-PRADELLO)."
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --data 2026-09-18 ${K031_TUTTI})
# Il martedi' nessun punto vale (i punti sono del lunedi', del mercoledi' e del venerdi'): sale e scende a casa. Fuori dal periodo
# di un punto: punto_accorciato_nell_elenco.
kzero_casa(punto_elenco_martedi punti USCITA 0 FORMATO testo
           CONTIENE "Lato della casa: sale a casa (CASA-0001)." "Lato della casa: scende a casa (CASA-0001)."
           NON_CONTIENE "Lato della casa: sale al punto" "Lato della casa: scende al punto"
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --data 2026-09-15 ${K031_TUTTI})
# Chi vede cosa (P15): senza parametri e con i soli dati personali nessun indirizzo, nessun documento; i codici si'.
kzero_casa(punto_elenco_senza_dati punti USCITA 0 FORMATO testo
           CONTIENE "Casa di PT-000001 dal 2026-09-14: CASA-0001" "scende in PP-05, mercoledi"
                    "documento della famiglia: riservato (--includi-dati-particolari)"
                    "Nomi e case non mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme."
           NON_CONTIENE ${K033_NASCOSTI}
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001)
kzero_casa(punto_elenco_solo_personali punti UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
           CONTIENE "documento della famiglia: riservato (--includi-dati-particolari)"
           NON_CONTIENE ${K033_NASCOSTI} "Indirizzo di"
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --includi-dati-personali)
kzero_casa(punto_elenco_con_dati punti USCITA 0 FORMATO testo
           CONTIENE "Punto fuori casa PU-000002: PT-000001 (ritorno), scende in PP-05, mercoledi, dal 2026-09-14 al 2027-06-30; documento della famiglia: \"modulo firmato dai genitori il 10/9, la nonna lo riceve (inventato)\", chi l'ha autorizzato: la madre (inventato)."
                    "Indirizzo di PP-05: nome: casa dei nonni; via: Via dei Tigli; civico: 12; comune: Pradello."
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 ${K031_TUTTI})
kzero_casa(punto_elenco_json punti USCITA 0 FORMATO json SCHEMA elenco_schede_persona
           CONTIENE "\"PU-000003\"" "Via dei Tigli"
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --data 2026-09-18 ${K031_TUTTI} --formato json)
kzero_casa(punto_elenco_json_senza_dati punti USCITA 0 FORMATO json SCHEMA elenco_schede_persona
           CONTIENE "\"PU-000003\""
           NON_CONTIENE ${K033_NASCOSTI}
           ARGOMENTI schede-persona @PACCHETTO@ --persona PT-000001 --data 2026-09-18 --formato json)
kzero_casa(punto_controlla punti USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-233 (schede_persona.json, /punti/0): Il punto PU-000001 (andata): la persona sale fuori casa senza il documento della famiglia."
           NON_CONTIENE "K-CTR-234" "K-CTR-235" "K-CTR-236" "K-CTR-237" "Errore"
           ARGOMENTI controlla @PACCHETTO@ ${K031_TUTTI})

# La consegna (risposta dell'arbitro): accorciare un'eccezione (la revoca dell'autonomia) e i rifiuti; un'eccezione dove la persona non
# scende (K-CTR-236).
kzero_casa(consegna_accorciata punti USCITA 0 FORMATO testo
           RIGHE "verso: ritorno" "luogo: F-PRADELLO"
           CONTIENE "Eccezione alla consegna accorciata per la persona PT-000001 (Neri, Paolo) (ritorno): scende senza un responsabile in F-PRADELLO, il venerdi, dal 2026-09-14 al 2026-11-30"
                    "prima valeva fino al 2027-06-30: dal 2026-12-01 la consegna torna a un responsabile (i giorni prima non cambiano)."
           ARGOMENTI consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --fino-al 2026-11-30 ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
kzero_casa(consegna_accorciata_nell_elenco punti USCITA 0 FORMATO testo
           PREPARA consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --fino-al 2026-11-30 ${K031_RIF} --scrivi @PACCHETTO@
                   --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "verso: ritorno" "luogo: F-PRADELLO"
           CONTIENE "consegna a un responsabile" "Lato della casa: scende al punto PU-000003 (F-PRADELLO)."
                    "  Accorciata il 2026-09-12 (telefonata del 12/9): prima fino al 2027-06-30."
           NON_CONTIENE "consegna con l'eccezione scritta"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2026-12-04 ${K031_TUTTI})
# L'ultimo venerdi' prima della nuova fine l'eccezione vale ancora: i giorni prima non cambiano.
kzero_casa(consegna_accorciata_ultimo_venerdi punti USCITA 0 FORMATO testo
           PREPARA consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --fino-al 2026-11-30 ${K031_RIF} --scrivi @PACCHETTO@
                   --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "verso: ritorno" "luogo: F-PRADELLO"
           CONTIENE "consegna con l'eccezione scritta" "Lato della casa: scende al punto PU-000003 (F-PRADELLO)."
           NON_CONTIENE "consegna a un responsabile"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2026-11-27 ${K031_TUTTI})
kzero_casa(consegna_accorciata_prima_del_dal punti USCITA 2 FORMATO testo ERRORE K-ERR-069
           RIGHE "verso: ritorno" "luogo: F-PRADELLO"
           CONTIENE "--fino-al (2026-09-10) e' prima del primo giorno dell'eccezione (quale giorno e' un dato particolare: si vede con --includi-dati-particolari, qui o in kzero schede-persona): per toglierla tutta, --togli."
           ARGOMENTI consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --fino-al 2026-09-10 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(consegna_allungata punti USCITA 2 FORMATO testo ERRORE K-ERR-069
           RIGHE "verso: ritorno" "luogo: F-PRADELLO"
           CONTIENE "Un'eccezione si accorcia soltanto: --fino-al deve essere prima del suo ultimo giorno (quale giorno e' un dato particolare: si vede con --includi-dati-particolari, qui o in kzero schede-persona)."
           ARGOMENTI consegna-persona @PACCHETTO@ --persona PT-000001 --dal 2026-09-14 --fino-al 2027-07-30 ${K031_RIF} --scrivi @PACCHETTO@)
kzero_casa(consegna_dove_non_scende punti USCITA 0 FORMATO testo
           RIGHE "verso: ritorno" "luogo: F-MONTEBRINO" "giorni: martedi" "documento: modulo firmato il 10/9 (inventato)"
                 "autorizzata da: la madre (inventato)"
           CONTIENE "Avviso K-CTR-236: L'eccezione alla consegna della persona PT-000001 (dal 2026-09-14 al 2027-06-30) non vale mai: nei suoi giorni la persona non scende mai in quel luogo"
           ARGOMENTI consegna-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ ${K031_TUTTI})
# Un'eccezione alla consegna vale solo nei suoi giorni: il martedi' la persona scende alla stessa fermata (punto nuovo PU-000004), ma
# l'eccezione del venerdi' non vale. Sabotaggio: l'eccezione fuori dai suoi giorni.
kzero_casa(consegna_altro_giorno punti USCITA 0 FORMATO testo
           PREPARA punto-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "verso: ritorno" "luogo: F-PRADELLO" "giorni: martedi"
                            "documento: modulo firmato dai genitori il 10/9 (inventato)" "autorizzata da: la madre (inventato)"
           CONTIENE "consegna a un responsabile" "Lato della casa: scende al punto PU-000004 (F-PRADELLO)."
           NON_CONTIENE "consegna con l'eccezione scritta"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2026-09-15 ${K031_TUTTI})
# Un'eccezione alla consegna vale solo nel suo luogo: il mercoledi' la persona scende dai nonni (PP-05), l'eccezione e' per F-MONTEBRINO.
# Sabotaggio: l'eccezione che vale in un altro luogo.
kzero_casa(consegna_altro_luogo punti USCITA 0 FORMATO testo
           PREPARA consegna-persona @PACCHETTO@ ${K033_PERIODO} ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "verso: ritorno" "luogo: F-MONTEBRINO" "giorni: mercoledi"
                            "documento: modulo firmato il 10/9 (inventato)" "autorizzata da: la madre (inventato)"
           CONTIENE "consegna a un responsabile" "Lato della casa: scende al punto PU-000002 (PP-05)."
           NON_CONTIENE "consegna con l'eccezione scritta"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2026-09-16 ${K031_TUTTI})
# L'eccezione "a casa" e il trasloco (risposta dell'arbitro): vale prima, finisce con il cambio di casa (K-CTR-236), non torna con la casa.
# Sabotaggi: l'eccezione che continua dopo il trasloco; l'eccezione che vale di nuovo quando torna la casa.
kzero_casa(consegna_a_casa_prima trasloco USCITA 0 FORMATO testo
           CONTIENE "Il 2026-12-21: orario del committente 16:15, della ditta provvisorio; chi lo fa: la nostra ditta; consegna con l'eccezione scritta"
                    "Lato della casa: scende a casa (CASA-0001)."
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2026-12-21 ${K031_TUTTI})
kzero_casa(consegna_a_casa_dopo trasloco USCITA 0 FORMATO testo
           CONTIENE "Il 2027-01-11: orario del committente 16:15, della ditta provvisorio; chi lo fa: la nostra ditta; consegna a un responsabile"
                    "Lato della casa: scende a casa (CASA-0004)."
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2027-01-11 ${K031_TUTTI})
kzero_casa(consegna_a_casa_casa_che_torna trasloco USCITA 0 FORMATO testo
           PREPARA casa-persona @PACCHETTO@ --persona PT-000001 --dal 2027-03-01 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                   --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}" "casa: CASA-0001"
           CONTIENE "Il 2027-03-01: orario del committente 16:15, della ditta provvisorio; chi lo fa: la nostra ditta; consegna a un responsabile"
                    "Lato della casa: scende a casa (CASA-0001)."
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000002 --data 2027-03-01 ${K031_TUTTI})
kzero_casa(consegna_a_casa_controlla trasloco USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-236 (schede_persona.json, /consegne/0): L'eccezione alla consegna \"a casa\" della persona PT-000001 e' finita il 2027-01-11 (fino al 2027-06-30) per un cambio di casa"
           ARGOMENTI controlla @PACCHETTO@ ${K031_TUTTI})
kzero_casa(consegna_a_casa_controlla_senza_particolari trasloco UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
           CONTIENE "K-CTR-236"
           NON_CONTIENE "Avviso K-CTR-236" "2027-01-11"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)

# Persone unite con case diverse (P16): da decidere, avviso K-CTR-237; casa e punti restano. Un punto scritto per una persona prima
# dell'unione vale anche per la persona che resta. Sabotaggi: una casa o un punto persi dopo l'unione.
kzero_casa(punto_persone_unite unite USCITA 0 FORMATO testo
           PREPARA stessa-persona @PACCHETTO@ --persona PT-000002 --come PT-000001 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                   --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}"
           CONTIENE "Lato della casa: sale al punto PU-000004 (F-PRADELLO)."
           NON_CONTIENE "Lato della casa: sale a casa"
           ARGOMENTI schede-persona @PACCHETTO@ --scheda SP-000001 --data 2026-09-16 ${K031_TUTTI})
kzero_casa(casa_persone_unite punti USCITA 0 FORMATO testo
           PREPARA stessa-persona @PACCHETTO@ --persona PT-000002 --come PT-000001 ${K031_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                   --password-da-ingresso
           PREPARA_INGRESSO "${PW_K031}"
           CONTIENE "Avviso K-CTR-237 (schede_persona.json" "La persona PT-000001 e le persone unite a lei hanno case diverse (dal 2026-09-14)"
                    "Avviso K-CTR-233 (schede_persona.json, /punti/0): Il punto PU-000001"
           ARGOMENTI controlla @PACCHETTO@ ${K031_TUTTI})

# --- Il legame persona -> scheda servizio (K-034): la copia "posti" del K-029 con le schede di tests/esempi/k034-legami lette con il programma
# (tests/programma/prepara_k034.cmake): "base" (le nove schede persona, le case e il punto di PT-000006; nessun legame) e "legato" (i legami di
# SP-000001, SP-000002, SP-000005 fino al trasbordo autorizzato a voce e SP-000009 sulla scheda dell'infanzia). Dati inventati.
set(KZERO_K034 ${CMAKE_CURRENT_BINARY_DIR}/k034)
add_test(NAME legami.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK029=${KZERO_K029}
                 -DLEGAMI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k034-legami -DUSCITA=${KZERO_K034}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k034.cmake)
set_tests_properties(legami.prepara PROPERTIES FIXTURES_SETUP k034 FIXTURES_REQUIRED k029 LABELS programma)
function(kzero_legami nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K034}/${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k034)
endfunction()
set(K034_RIF --riferimento "telefonata del 12/9" --data 2026-09-12)
set(K034_SP1 "SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi, mercoledi, giovedi")
set(K034_NOMI "Bruno" "Conti, Elio" "Ferri" "Lenti" "Via dei Pini")
# La proposta: candidati per giorno della settimana, le righe pronte, il trasbordo a voce, forse la stessa casa; solo codici, niente scritto.
# Sabotaggi: la scheda di un'altra azienda (4000935, ditta BETA) tra i candidati; i nomi nell'uscita.
kzero_legami(legami_proponi base USCITA 0 FORMATO testo
             CONTIENE "Proposta dei legami dal 2026-09-14 (K-Zero propone, una persona conferma: niente e' scritto"
                      "Righe pronte per kzero conferma-legami" "  ${K034_SP1}"
                      "    1. SCH-4000934-1 (versione 1): PAP-346 / 1 -> L-TRASB-CROCE / 1, senza ora confrontabile (trasbordo), fino al trasbordo: da completare (trasbordo autorizzato a voce)."
                      "Forse la stessa casa con due codici (avviso K-CTR-243)"
             NON_CONTIENE "SCH-4000935-1" "Errore" "Anteprima" ${K034_NOMI}
             ARGOMENTI proponi-legami @PACCHETTO@ --dal 2026-09-14)
kzero_legami(legami_proponi_json base USCITA 0 FORMATO json SCHEMA proposte_legami
             CONTIENE "\"comando\": \"proponi-legami\"" "\"righe_pronte\"" "\"motivo\""
             NON_CONTIENE ${K034_NOMI}
             ARGOMENTI proponi-legami @PACCHETTO@ --dal 2026-09-14 --formato json)
# La conferma delle righe pronte, scritta; una riga che non e' piu' un candidato: niente scritto.
kzero_legami(legami_conferma base USCITA 0 FORMATO testo
             RIGHE "${K034_SP1}"
             CONTIENE "Legame della scheda persona SP-000001 dal 2026-09-14 (proposta confermata):"
                      "  lunedi, mercoledi, giovedi: scheda SCH-4000931-1 (versione 1), sale a PAP-341 (1a volta), scende a L-CENTRO (1a volta). Vale 105 giorni (il primo il 2026-09-14)."
                      "  I giorni prima del 2026-09-14 non cambiano."
             NON_CONTIENE "Anteprima" "Errore" ${K034_NOMI}
             ARGOMENTI conferma-legami @PACCHETTO@ --dal 2026-09-14 ${K034_RIF} --scrivi @PACCHETTO@)
kzero_legami(legami_conferma_json base USCITA 0 FORMATO json SCHEMA scheda_persona
             RIGHE "${K034_SP1}"
             CONTIENE "\"azione\": \"legami_confermati\"" "\"giorni_validi\": 105" "\"voci_sostituite\": []"
             ARGOMENTI conferma-legami @PACCHETTO@ --dal 2026-09-14 ${K034_RIF} --formato json)
kzero_legami(legami_conferma_non_candidato base USCITA 2 FORMATO testo ERRORE K-ERR-074
             RIGHE "SP-000001: SCH-4000933-1 / PAP-342 / 1 -> L-CENTRO / 1"
             CONTIENE "non e' piu' un candidato: i dati sono cambiati dopo la proposta (kzero proponi-legami di nuovo). Niente e' cambiato."
             ARGOMENTI conferma-legami @PACCHETTO@ --dal 2026-09-14 ${K034_RIF} --scrivi @PACCHETTO@)
# Il legame a mano (anteprima), i rifiuti, le righe scritte male.
kzero_legami(legami_lega_a_mano base USCITA 0 FORMATO testo
             RIGHE "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi"
             CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)." "Legame della scheda persona SP-000001 dal 2026-09-14 (a mano):"
                      "  lunedi: scheda SCH-4000931-1 (versione 1), sale a PAP-341 (1a volta), scende a L-CENTRO (1a volta). Vale 35 giorni"
                      "Avviso K-CTR-240: Scheda persona SP-000001 (persona PT-000001): la persona viaggia con la nostra ditta in 78 giorni"
             NON_CONTIENE ${K034_NOMI}
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K034_RIF})
kzero_legami(legami_lega_json base USCITA 0 FORMATO json SCHEMA scheda_persona
             RIGHE "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO"
             CONTIENE "\"azione\": \"legame\"" "\"id\": \"8e3b1d20-28bb-4c5f-9d00-000000000931\"" "\"giorni_non_validi\": 12" "\"tolta\": null"
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K034_RIF} --formato json)
kzero_legami(legami_lega_altra_azienda base USCITA 2 FORMATO testo ERRORE K-ERR-074
             RIGHE "regola: SCH-4000935-1 / PAP-341 -> L-CENTRO"
             CONTIENE "la scheda SCH-4000935-1 e' di un altro committente o di un'altra azienda"
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K034_RIF} --scrivi @PACCHETTO@)
kzero_legami(legami_lega_scritta_male base USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050
             RIGHE "regola: SCH-4000931-1 PAP-341 L-CENTRO"
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 ${K034_RIF} --formato json)
# D3 = A: la voce tolta resta scritta; --fino-al accorcia (cambio 6); la scheda persona tolta toglie anche i suoi legami (cambio 11).
kzero_legami(legami_togli legato USCITA 0 FORMATO testo
             CONTIENE "Legame della scheda persona SP-000001: tolta la voce del 2026-09-14 (resta scritta, segnata \"tolta\", e non conta piu'"
                      "Dal 2026-09-14 nessun legame."
             NON_CONTIENE "Anteprima" "Errore"
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --togli ${K034_RIF} --scrivi @PACCHETTO@)
kzero_legami(legami_togli_json legato USCITA 0 FORMATO json SCHEMA scheda_persona
             CONTIENE "\"azione\": \"legame_tolto\"" "\"vale_nessuno\""
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --togli ${K034_RIF} --formato json)
kzero_legami(legami_togli_due_volte legato USCITA 2 FORMATO testo ERRORE K-ERR-074
             PREPARA lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --togli ${K034_RIF} --scrivi @PACCHETTO@ --utente TITOLARE
                     --password-da-ingresso
             PREPARA_INGRESSO "${PW_K028}"
             CONTIENE "non ha una voce del legame che comincia il 2026-09-14 e che conta (le voci che contano cominciano: nessuna)"
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --dal 2026-09-14 --togli ${K034_RIF} --scrivi @PACCHETTO@)
kzero_legami(legami_fino_al legato USCITA 0 FORMATO testo
             CONTIENE "Legame della scheda persona SP-000001: la voce del 2026-09-14 vale fino al 2027-01-29 (prima senza fine). Dal giorno dopo nessun legame. I giorni prima non cambiano."
             NON_CONTIENE "Anteprima" "Errore"
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --fino-al 2027-01-29 ${K034_RIF} --scrivi @PACCHETTO@)
kzero_legami(legami_fino_al_json legato USCITA 0 FORMATO json SCHEMA scheda_persona
             CONTIENE "\"azione\": \"legame_accorciato\"" "\"al\": \"2027-01-29\""
             ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000001 --fino-al 2027-01-29 ${K034_RIF} --formato json)
kzero_legami(legami_scheda_tolta legato USCITA 0 FORMATO testo
             CONTIENE "Scheda persona SP-000001: tolta la versione 1 (la scheda non c'e' piu'" "Tolti anche i suoi legami: 1 voce."
             NON_CONTIENE "Anteprima" "Errore"
             ARGOMENTI togli-scheda-persona @PACCHETTO@ --scheda SP-000001 --tutte ${K034_RIF} --scrivi @PACCHETTO@)
kzero_legami(legami_scheda_tolta_json legato USCITA 0 FORMATO json SCHEMA scheda_persona
             CONTIENE "\"legami_tolti\": 1"
             ARGOMENTI togli-scheda-persona @PACCHETTO@ --scheda SP-000001 --tutte ${K034_RIF} --formato json)
# kzero legami-persona: la storia e i periodi; solo codici.
kzero_legami(legami_persona legato USCITA 0 FORMATO testo
             CONTIENE "Legami delle schede persona dal 2026-12-21 al 2026-12-31 (solo codici; legge soltanto)."
                      "    lunedi 2026-12-21: da completare (trasbordo, avviso K-CTR-241), SCH-4000934-1 versione 1, sale 07:00 PAP-346 (1a volta), scende 07:12 L-TRASB-CROCE (1a volta), trasbordo autorizzato a voce."
                      "    mercoledi dal 2026-12-23 al 2026-12-30 (2 giorni): il legame non vale: la scheda servizio non gira (il calendario della versione o un'interruzione) (K-CTR-238)."
                      "Scheda persona SP-000006 (persona PT-000004):\n  Nessuna voce del legame."
             NON_CONTIENE ${K034_NOMI} "Errore"
             ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000004 --dal 2026-12-21 --al 2026-12-31)
kzero_legami(legami_persona_json legato USCITA 0 FORMATO json SCHEMA legami_persona
             CONTIENE "\"stato\": \"da_completare\"" "\"stato\": \"non_vale\"" "\"stato\": \"nessun_legame\"" "\"a_voce\": true"
             NON_CONTIENE ${K034_NOMI}
             ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-12-21 --al 2026-12-31 --formato json)
kzero_legami(legami_persona_due_filtri legato USCITA 2 FORMATO testo ERRORE K-ERR-015
             ARGOMENTI legami-persona @PACCHETTO@ --scheda SP-000001 --persona PT-000001)
# kzero controlla: gli avvisi del legame nel posto giusto; K-CTR-242 (particolare) solo con i dati particolari, se no contato soltanto.
kzero_legami(legami_controlla legato USCITA 0 FORMATO testo
             CONTIENE "Avviso K-CTR-238 (schede_persona.json, /legami/0/storia/0/regole/0): Scheda persona SP-000001 (persona PT-000001): la scheda SCH-4000931-1 del legame (versione 1) non gira in 12 giorni"
                      "Avviso K-CTR-241 (schede_persona.json, /legami/2/storia/0/regole/0): Scheda persona SP-000005 (persona PT-000004): all'andata il legame sulla scheda SCH-4000934-1 finisce al punto di trasbordo L-TRASB-CROCE"
                      "Avviso K-CTR-238 (schede_persona.json, /legami/3/storia/0/regole/0): Scheda persona SP-000009 (persona PT-000006): la scheda SCH-4000914-1 del legame non ha una versione in vigore in 3 giorni"
                      "Avviso K-CTR-240 (schede_persona.json, /schede/2): Scheda persona SP-000003 (persona PT-000002)"
                      "Avviso K-CTR-243 (schede_persona.json, /schede/3): Scheda persona SP-000004 (persona PT-000003)"
             NON_CONTIENE "K-CTR-242" "K-CTR-214" "K-CTR-244" "Errore" ${K034_NOMI}
             ARGOMENTI controlla @PACCHETTO@)
kzero_legami(legami_controlla_particolari legato USCITA 0 FORMATO testo
             CONTIENE "Avviso K-CTR-242 (schede_persona.json, /legami/3/storia/0/regole/0): Scheda persona SP-000009 (persona PT-000006): la scheda persona vuole l'accompagnatore, e la scheda SCH-4000914-1 del legame non ha l'accompagnatore a bordo"
             ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_legami(legami_controlla_json legato USCITA 0 FORMATO json SCHEMA controlla
             CONTIENE "\"K-CTR-241\"" "\"K-CTR-243\""
             NON_CONTIENE "\"K-CTR-242\"" ${K034_NOMI}
             ARGOMENTI controlla @PACCHETTO@ --formato json)
# Posti e confronto con le persone legate (D5): nessun utente dell'elenco sulla scheda, la persona legata contata e mostrata con il codice.
kzero_legami(legami_posti legato USCITA 0 FORMATO testo
             CONTIENE "lunedi, mercoledi, giovedi dal 2026-09-14 al 2026-09-17 (3 giorni): a bordo 3 secondo la scheda, 3 secondo i punti (1 persona legata, 2 da altre schede"
                      "nessun utente dell'elenco su questa scheda)." "      Persone legate: PT-000001."
             NON_CONTIENE ${K034_NOMI} "Errore"
             ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4000931-1 --dal 2026-09-14 --al 2026-09-18)
kzero_legami(legami_posti_json legato USCITA 0 FORMATO json SCHEMA posti_liberi
             CONTIENE "\"persone_legate\": 1" "\"nessun_utente_elenco\": true" "\"elenco_mancante\": false"
             NON_CONTIENE ${K034_NOMI}
             ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4000931-1 --dal 2026-09-14 --al 2026-09-18 --formato json)
kzero_legami(legami_confronto legato USCITA 0 FORMATO testo
             CONTIENE "    07:30 PAP-341 (1a volta): salgono 1 sulla scheda, 1 con il punto o legate"
                      "Persone legate che salgono: PT-000001 (SP-000001)."
             NON_CONTIENE ${K034_NOMI} "Errore"
             ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000931-1 --dal 2026-09-14 --al 2026-09-14)
kzero_legami(legami_confronto_json legato USCITA 0 FORMATO json SCHEMA confronto_schede
             CONTIENE "\"SP-000001\""
             NON_CONTIENE ${K034_NOMI}
             ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000931-1 --dal 2026-09-14 --al 2026-09-14 --formato json)

# --- Le finestre dei centri sull'ora della scheda legata (K-035): la base del K-034 con le aggiunte e le schede di tests/esempi/k035-finestre
# lette con il programma (tests/programma/prepara_k035.cmake): "base" (le schede persona, nessun legame), "legato" (gli otto legami) e
# "derogato" ("legato" con la deroga di SP-000014 dal 2026-10-05 al 2026-11-30, l'unica differenza); utenti PERSONALI, PARTICOLARI ed
# ENTRAMBI oltre al titolare. Dati inventati.
set(KZERO_K035 ${CMAKE_CURRENT_BINARY_DIR}/k035)
add_test(NAME finestre_scheda.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK034=${KZERO_K034}
                 -DLEGAMI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k034-legami -DFINESTRE=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k035-finestre
                 -DUSCITA=${KZERO_K035} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k035.cmake)
set_tests_properties(finestre_scheda.prepara PROPERTIES FIXTURES_SETUP k035 FIXTURES_REQUIRED k034 LABELS programma)
function(kzero_k035 nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K028}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K035}/${base} INGRESSO "${E_PW}" ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k035)
endfunction()
set(K035_NOMI "Alberti" "Bassi" "Corsi" "Donati" "Esposti" "Fabbri")
set(K035_PERSONA "orario della persona 09:00, provvisorio")
# kzero controlla: K-CTR-219 variante 2 (comune) per le due schede fuori dall'orario del centro; K-CTR-220 variante 2 (particolare) solo con i
# dati particolari, se no contato soltanto; nella copia con la deroga la variante 2 prima del suo inizio e la 3 dopo la sua fine.
# Sabotaggi: l'ora della scheda fuori dal bordo duro senza K-CTR-219 variante 2; K-CTR-220 variante 2 visibile senza i dati particolari.
kzero_k035(finestre_scheda_controlla legato USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-219 (schede_persona.json, /legami/2/storia/0/regole/0): Scheda persona SP-000012: 105 viaggi con l'ora della scheda servizio SCH-4000952-1 del legame fuori dall'orario del centro (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): il mezzo arriva (andata) o parte (ritorno) prima dell'apertura o dopo la chiusura. Nessuna deroga lo ammette e il calcolo non usa mai quell'ora"
                    "Avviso K-CTR-219 (schede_persona.json, /legami/3/storia/0/regole/0): Scheda persona SP-000013: 105 viaggi con l'ora della scheda servizio SCH-4000956-1"
           NON_CONTIENE "Avviso K-CTR-220 (schede_persona.json, /legami" "Errore" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
kzero_k035(finestre_scheda_controlla_particolari legato USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-220 (schede_persona.json, /legami/4/storia/0/regole/0): Scheda persona SP-000014: 105 viaggi con l'ora della scheda servizio SCH-4000953-1 del legame fuori dalla regola del centro e senza una deroga (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): serve una deroga (kzero deroga-persona)"
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_k035(finestre_scheda_controlla_scaduta derogato USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-220 (schede_persona.json, /legami/4/storia/0/regole/0): Scheda persona SP-000014: 9 viaggi con l'ora della scheda servizio SCH-4000953-1 del legame fuori dalla regola del centro e senza una deroga (il primo il 2026-09-14;"
                    "Avviso K-CTR-220 (schede_persona.json, /legami/4/storia/0/regole/0): Scheda persona SP-000014: 72 viaggi con l'ora della scheda servizio SCH-4000953-1 del legame fuori dalla regola del centro dopo la fine della sua deroga, scaduta il 2026-11-30 (il primo il 2026-12-02; giorni: lunedi, mercoledi, giovedi): rinnovare la deroga"
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_k035(finestre_scheda_controlla_json legato USCITA 0 FORMATO json SCHEMA controlla
           CONTIENE "Scheda persona SP-000012: 105 viaggi con l'ora della scheda servizio SCH-4000952-1 del legame fuori dall'orario del centro"
                    "\"puntatore\": \"/legami/2/storia/0/regole/0\""
           NON_CONTIENE "Scheda persona SP-000014: 105 viaggi" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@ --formato json)
# kzero legami-persona: l'esito per giorno della settimana e periodo. Con i dati particolari "senza", "coperto" e "dopo la fine" della deroga,
# con i periodi spezzati alla deroga; senza, la stessa forma per tutti e nessun periodo spezzato. Sabotaggi: "coperto da deroga" senza i
# dati particolari; i periodi spezzati alla deroga senza i dati particolari.
kzero_k035(finestre_scheda_legami derogato USCITA 0 FORMATO testo
           CONTIENE "    lunedi dal 2026-09-21 al 2026-09-28 (2 giorni): vale, SCH-4000953-1 versione 1, sale 09:15 PAP-363 (1a volta), scende 09:40 L-QUERCIA (1a volta).\n      finestra sull'ora della scheda 09:40 (${K035_PERSONA}): fuori dalla regola, senza una deroga (avviso K-CTR-220)."
                    "    lunedi dal 2026-10-05 al 2026-11-30 (9 giorni): vale, SCH-4000953-1 versione 1, sale 09:15 PAP-363 (1a volta), scende 09:40 L-QUERCIA (1a volta).\n      finestra sull'ora della scheda 09:40 (${K035_PERSONA}): fuori dalla regola, coperto da una deroga (dal 2026-10-05 al 2026-11-30)."
                    "    lunedi dal 2026-12-07 al 2026-12-14 (2 giorni): vale, SCH-4000953-1 versione 1, sale 09:15 PAP-363 (1a volta), scende 09:40 L-QUERCIA (1a volta).\n      finestra sull'ora della scheda 09:40 (${K035_PERSONA}): fuori dalla regola, dopo la fine della sua deroga (dal 2026-10-05 al 2026-11-30) (avviso K-CTR-220)."
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000009 --dal 2026-09-21 --al 2026-12-14 --includi-dati-particolari)
kzero_k035(finestre_scheda_legami_riservata derogato USCITA 0 FORMATO testo
           CONTIENE "    lunedi dal 2026-09-21 al 2026-12-14 (13 giorni): vale, SCH-4000953-1 versione 1, sale 09:15 PAP-363 (1a volta), scende 09:40 L-QUERCIA (1a volta).\n      finestra sull'ora della scheda 09:40 (${K035_PERSONA}): fuori dalla regola (se una deroga lo ammette: dati particolari, --includi-dati-particolari)."
           NON_CONTIENE "coperto" "scaduta" "dopo la fine" "senza una deroga" "2026-10-05" "2026-11-30" "Errore" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000009 --dal 2026-09-21 --al 2026-12-14 --includi-dati-personali)
# Gli esiti degli altri legami: dentro, fuori dall'orario del centro, uguale all'orario della persona (provvisorio e della ditta), il ritorno
# con l'orario fisso non controllabile. Sabotaggi: un avviso in piu' quando l'ora della scheda e' uguale; il ritorno con l'orario fisso
# controllato.
kzero_k035(finestre_scheda_esiti legato USCITA 0 FORMATO testo
           CONTIENE "finestra sull'ora della scheda 09:05 (${K035_PERSONA}): dentro la finestra."
                    "finestra sull'ora della scheda 16:00 (orario della persona 16:15, provvisorio): dentro la finestra."
                    "finestra sull'ora della scheda 08:50 (${K035_PERSONA}): fuori dall'orario del centro: nessuna deroga lo ammette e il calcolo non usa quell'ora (avviso K-CTR-219)."
                    "finestra sull'ora della scheda 09:20 (orario della persona 09:20, della ditta): uguale all'orario della persona, che si controlla gia' (kzero schede-persona --data): niente in piu'."
                    "finestra sull'ora della scheda 08:50 (orario della persona 08:50, provvisorio): uguale all'orario della persona"
                    "finestra sull'ora della scheda 10:50 (orario della persona 11:00, provvisorio): non controllabile: ritorno con l'orario fisso: l'ora della riga e' quando arriva il mezzo, non quando la persona esce."
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-14)
kzero_k035(finestre_scheda_legami_json derogato USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"schema_versione\": 6" "\"deroga\": \"copre\"" "\"deroga\": \"scaduta\"" "\"deroga\": \"nessuna\"" "\"esito\": \"fuori_orario_centro\""
                    "\"esito\": \"uguale\"" "\"esito\": \"dentro\"" "\"perche\": \"ritorno_orario_fisso\"" "\"di\": \"ditta\""
           NON_CONTIENE ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --formato json --includi-dati-particolari)
kzero_k035(finestre_scheda_legami_json_riservata derogato USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"deroga\": \"riservata\"" "\"esito\": \"fuori_regola\""
           NON_CONTIENE "\"copre\"" "\"scaduta\"" "\"nessuna\"" "\"deroga_dal\": \"" "\"deroga_al\": \"" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --formato json)
# Gli utenti della cassaforte: chi ha solo i dati particolari vede la deroga; chi ha solo i personali no, e i dati particolari oltre il
# permesso sono un errore, mai un'uscita filtrata in silenzio.
kzero_k035(finestre_scheda_legami_particolari derogato USCITA 0 FORMATO testo
           UTENTE PARTICOLARI PW "un'altra frase lunga per chi vede solo i dati particolari"
           CONTIENE "fuori dalla regola, coperto da una deroga (dal 2026-10-05 al 2026-11-30)."
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000009 --includi-dati-particolari)
kzero_k035(finestre_scheda_legami_personali derogato USCITA 0 FORMATO testo
           UTENTE PERSONALI PW "un'altra frase lunga per chi vede solo i dati personali"
           CONTIENE "fuori dalla regola (se una deroga lo ammette: dati particolari, --includi-dati-particolari)."
           NON_CONTIENE "coperto" "scaduta" "Errore" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000009 --includi-dati-personali)
# La prova per differenza obbligatoria (tests/programma/differenza_k035.cmake): "legato" e "derogato" letti da ogni utente.
add_test(NAME programma.finestre_scheda_differenza
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK035=${KZERO_K035} -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k035-differenza
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/differenza_k035.cmake)
set_tests_properties(programma.finestre_scheda_differenza PROPERTIES FIXTURES_REQUIRED k035 LABELS "programma;sicurezza")


# --- L'ora diversa e il visto sull'ora (K-037): la copia "legato" del K-035 con l'orario della ditta confermato e i visti, scritti con il
# programma (tests/programma/prepara_k037.cmake): "confermato" (SP-000010, SP-000012 e SP-000014 confermati alle 09:00), "visto" (i visti del
# lunedi'), "visto-altro" (un altro motivo), "visto-senza" (il motivo di SP-000010 tolto a mano), "visto-derogato" (una deroga nei giorni
# del visto di SP-000014). Utenti come nel K-035. Dati inventati.
set(KZERO_K037 ${CMAKE_CURRENT_BINARY_DIR}/k037)
add_test(NAME visto_ora.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK035=${KZERO_K035} -DUSCITA=${KZERO_K037}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k037.cmake)
set_tests_properties(visto_ora.prepara PROPERTIES FIXTURES_SETUP k037 FIXTURES_REQUIRED k035 LABELS programma)
function(kzero_k037 nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI;RIGHE" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K028}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K037}/${base} INGRESSO "${E_PW}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k037)
endfunction()
set(K037_RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
set(K037_MOTIVI "la famiglia preferisce" "il centro apre la porta")
# kzero controlla con l'orario confermato: K-CTR-245 accanto a K-CTR-219 variante 2 (nessuno spegne l'altro). Con i visti del lunedi': K-CTR-245
# resta il mercoledi' e il giovedi', K-CTR-219 resta tutto. Sabotaggi: il visto che spegne 219; il visto di un altro giorno che spegne questo.
kzero_k037(visto_ora_controlla confermato USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-245 (schede_persona.json, /legami/0/storia/0/regole/0): Scheda persona SP-000010: 105 viaggi all'andata con l'ora della scheda servizio SCH-4000951-1"
                    "Avviso K-CTR-219 (schede_persona.json, /legami/2/storia/0/regole/0): Scheda persona SP-000012: 105 viaggi"
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
kzero_k037(visto_ora_controlla_visto visto USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-245 (schede_persona.json, /legami/0/storia/0/regole/0): Scheda persona SP-000010: 70 viaggi all'andata con l'ora della scheda servizio SCH-4000951-1"
                    "(il primo il 2026-09-16; giorni: mercoledi, giovedi)"
                    "Avviso K-CTR-219 (schede_persona.json, /legami/2/storia/0/regole/0): Scheda persona SP-000012: 105 viaggi"
           NON_CONTIENE "Errore" "Scheda persona SP-000010: 105 viaggi all'andata" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# kzero orario-visto: scrive il visto (anteprima senza --scrivi), dice da quale giorno vengono le ore e che K-CTR-219 resta. Il motivo solo con
# i dati particolari. Sabotaggi: il motivo visibile senza i dati particolari; il visto che spegne 219.
kzero_k037(visto_ora_scrivi confermato USCITA 0 FORMATO testo
           RIGHE "motivo: la famiglia preferisce arrivare dopo (inventato)"
           CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)."
                    "Visto sull'ora scritto per la scheda persona SP-000012, lunedi dal 2026-09-14: scheda servizio SCH-4000952-1, passaggio L-QUERCIA (1a volta), la scheda dice 08:50, l'orario della ditta e' 09:00 (dal primo giorno valido, il 2026-09-14)."
                    "Il motivo e' un dato particolare: --includi-dati-particolari."
                    "L'ora della scheda e' fuori dall'orario del centro: l'avviso K-CTR-219 resta (il visto non lo spegne)."
           NON_CONTIENE "Errore" ${K037_MOTIVI} ${K035_NOMI}
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000012 --giorno lunedi --dal 2026-09-14 ${K037_RIF})
kzero_k037(visto_ora_scrivi_particolari confermato USCITA 0 FORMATO json SCHEMA scheda_persona
           RIGHE "motivo: la famiglia preferisce arrivare dopo (inventato)"
           CONTIENE "\"azione\": \"orario_visto\"" "\"motivo\": \"la famiglia preferisce arrivare dopo (inventato)\"" "\"primo_giorno\": \"2026-09-14\""
                    "\"stato\": \"vale\""
           NON_CONTIENE ${K035_NOMI}
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 ${K037_RIF} --includi-dati-particolari
                     --formato json --scrivi @PACCHETTO@)
# I rifiuti (K-ERR-075): il doppione; il primo giorno valido senza l'ora diversa (il messaggio dice il primo giorno che ce l'ha). I permessi:
# chi ha solo i dati personali non scrive (K-ERR-023). Sabotaggi: il doppione accettato; un visto senza l'ora diversa accettato.
kzero_k037(visto_ora_doppione visto USCITA 2 FORMATO testo ERRORE K-ERR-075
           RIGHE "motivo: di nuovo (inventato)"
           CONTIENE "La scheda SP-000010 ha gia' un visto sull'ora il lunedi dal 2026-09-14"
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 ${K037_RIF} --scrivi @PACCHETTO@)
kzero_k037(visto_ora_senza_ora_diversa visto USCITA 2 FORMATO testo ERRORE K-ERR-075
           RIGHE "motivo: va bene cosi' (inventato)"
           CONTIENE "Il primo giorno valido da --dal, il 2026-09-14, non ha l'ora diversa: l'ora della scheda (09:20) e' uguale all'orario della ditta"
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000015 --giorno lunedi --dal 2026-09-14 ${K037_RIF})
kzero_k037(visto_ora_permessi confermato USCITA 2 FORMATO testo ERRORE K-ERR-023
           UTENTE PERSONALI PW "un'altra frase lunga per chi vede solo i dati personali"
           RIGHE "motivo: la famiglia preferisce arrivare dopo (inventato)"
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 ${K037_RIF})
# --togli: il visto e il motivo se ne vanno; l'avviso torna il lunedi'. Il registro degli accessi dice l'azione, mai il motivo. Sabotaggio:
# --togli che lascia il visto e il motivo.
kzero_k037(visto_ora_togli visto USCITA 0 FORMATO testo
           CONTIENE "Visto sull'ora tolto per la scheda persona SP-000010, lunedi dal 2026-09-14" "Se ne va anche il motivo, anche dalla cassaforte."
           NON_CONTIENE "Errore" "Anteprima" ${K037_MOTIVI} ${K035_NOMI}
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 --togli ${K037_RIF} --scrivi @PACCHETTO@)
kzero_k037(visto_ora_registro visto USCITA 0 FORMATO testo VARIABILI
           PREPARA orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 --togli ${K037_RIF} --scrivi @PACCHETTO@
                   --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K028}"
           CONTIENE "TITOLARE  orario-visto"
           NON_CONTIENE ${K037_MOTIVI} ${K035_NOMI}
           ARGOMENTI registro @PACCHETTO@)
# kzero legami-persona: l'esito "ora" e i visti; il motivo solo con i dati particolari ("motivo riservato" sempre nella stessa forma).
# Sabotaggi: il motivo visibile senza i dati particolari (testo e JSON).
kzero_k037(visto_ora_legami visto USCITA 0 FORMATO testo
           CONTIENE "ora della scheda e orario della ditta: diversi, la scheda dice 09:05, la ditta 09:00, con il visto sull'ora del 2026-09-14 (l'avviso K-CTR-245 tace)."
                    "ora della scheda e orario della ditta: diversi, la scheda dice 09:05, la ditta 09:00 (avviso K-CTR-245)."
                    "    lunedi dal 2026-09-14: scheda servizio SCH-4000951-1, passaggio L-QUERCIA (1a volta), la scheda 09:05, la ditta 09:00"
                    "motivo \"la famiglia preferisce arrivare dopo (inventato)\"; vale"
           NON_CONTIENE "Errore" ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000007 --includi-dati-particolari)
kzero_k037(visto_ora_legami_riservato visto USCITA 0 FORMATO testo
           CONTIENE "motivo riservato (--includi-dati-particolari); vale"
           NON_CONTIENE "Errore" ${K037_MOTIVI} ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --persona PT-000007 --includi-dati-personali)
kzero_k037(visto_ora_legami_json visto USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"schema_versione\": 6" "\"visto_dal\": \"2026-09-14\"" "\"motivo_riservato\": true" "\"controllo\": \"K-CTR-245\""
           NON_CONTIENE ${K037_MOTIVI} ${K035_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --formato json)
# kzero controlla con il motivo che manca (un file scritto a mano): K-CTR-214 variante 17 solo con i dati particolari; senza, contato
# soltanto. Sabotaggio: la variante 17 comune nel catalogo.
kzero_k037(visto_ora_motivo_mancante visto-senza USCITA 1 FORMATO testo RESOCONTO
           CONTIENE "Il visto sull'ora della scheda persona SP-000010 (lunedi, dal 2026-09-14): manca il motivo, o e' vuoto."
           NON_CONTIENE ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_k037(visto_ora_motivo_mancante_riservato visto-senza USCITA 1 FORMATO testo RESOCONTO
           CONTIENE "Problemi sui dati particolari (salute), non elencati"
           NON_CONTIENE "manca il motivo" ${K035_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# Le prove per differenza obbligatorie (tests/programma/differenza_k037.cmake): le copie con i visti lette da ogni utente.
add_test(NAME programma.visto_ora_differenza
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK037=${KZERO_K037} -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k037-differenza
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/differenza_k037.cmake)
set_tests_properties(programma.visto_ora_differenza PROPERTIES FIXTURES_REQUIRED k037 LABELS "programma;sicurezza")

# --- La catena A -> B dei legami (K-038): la base del K-034 con le schede di tests/esempi/k038-catena lette con il programma
# (tests/programma/prepara_k038.cmake): "base" (le schede persona SP-000010, SP-000011 e SP-000012, nessun legame), "da_completare" (i legami fino
# al trasbordo) e "catena" (le catene: la scheda B, l'altra ditta, la B fino a un luogo privato). Dati inventati.
set(KZERO_K038 ${CMAKE_CURRENT_BINARY_DIR}/k038)
add_test(NAME catena.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK034=${KZERO_K034}
                 -DCATENA=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k038-catena -DUSCITA=${KZERO_K038}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k038.cmake)
set_tests_properties(catena.prepara PROPERTIES FIXTURES_SETUP k038 FIXTURES_REQUIRED k034 LABELS programma)
function(kzero_k038 nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K038}/${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k038)
endfunction()
set(K038_RIF --riferimento "telefonata del 12/9 (prova)" --data 2026-09-12)
set(K038_NOMI "Moro" "Neri" "Via dei Gelsi")
set(K038_A10 "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE")
# kzero proponi-legami: il legame da completare cerca le schede B anche senza --tutti, ordinate per attesa; mai la B di un'altra azienda
# (4000966, BETA) ne' quella che passa dal trasbordo prima della A (4000964); le righe pronte con la coda solo nei giorni con una B sola.
# Sabotaggi (tests/test_catena.cpp e qui): l'ordine per attesa; la B di un'altra azienda; la B prima della A; il legame da completare saltato.
kzero_k038(catena_proponi da_completare USCITA 0 FORMATO testo
           CONTIENE "Scheda persona SP-000010 (persona PT-000007), versione 1, andata (legame da completare: si cercano le schede B):"
                    "  lunedi (dal 2026-09-14): la scheda A SCH-4000961-1 arriva al trasbordo L-TRASB-PONTE alle 08:21; la persona va a L-CENTRO, orario 08:45."
                    "    1. scheda B SCH-4000962-1 (versione 1): L-TRASB-PONTE / 1 -> L-CENTRO / 1, al trasbordo 08:25 (attesa 4 minuti), al centro 08:50 (5 minuti dall'orario della persona)."
                    "    2. scheda B SCH-4000963-1 (versione 1): L-TRASB-PONTE / 1 -> L-CENTRO / 1, al trasbordo 08:30 (attesa 9 minuti), al centro 08:45 (0 minuti dall'orario della persona)."
                    "    1. scheda B SCH-4000968-1 (versione 1): L-CENTRO / 1 -> L-TRASB-PONTE / 1, al trasbordo 16:30 (attesa 10 minuti), dal centro 16:10 (10 minuti dall'orario della persona)."
                    "  SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1"
                    "  SP-000012: SCH-4000970-1 / PAP-353 / 1 -> L-TRASB-CROCE / 1 / lunedi, mercoledi, giovedi / scheda b: SCH-4000971-1 / L-TRASB-CROCE / 1 -> PAP-354 / 1"
           NON_CONTIENE "SCH-4000966-1" "SCH-4000964-1" "Errore" ${K038_NOMI}
           ARGOMENTI proponi-legami @PACCHETTO@ --dal 2026-09-14)
kzero_k038(catena_proponi_json da_completare USCITA 0 FORMATO json SCHEMA proposte_legami
           CONTIENE "\"schema_versione\": 2" "\"da_completare\": true" "\"attesa_minuti\": 4" "\"attesa_minuti\": 9" "\"attesa_minuti\": 10"
           NON_CONTIENE "SCH-4000966-1" "SCH-4000964-1" ${K038_NOMI}
           ARGOMENTI proponi-legami @PACCHETTO@ --dal 2026-09-14 --formato json)
# kzero lega-persona con la coda: la catena con la scheda B e il conto dei giorni in cui la B passa prima della A (K-CTR-246 dal punto 2);
# l'altra ditta (JSON, scheda_persona v6). Sabotaggi: le due ore confrontate al contrario; il conto della B prima della A perso.
kzero_k038(catena_lega da_completare USCITA 0 FORMATO testo
           RIGHE "${K038_A10} / lunedi, giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE -> L-CENTRO"
                 "${K038_A10} / mercoledi / scheda b: SCH-4000964-1 / L-TRASB-PONTE -> L-CENTRO"
           CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)."
                    "    Catena: poi la scheda B SCH-4000962-1 (versione 1), sale a L-TRASB-PONTE (1a volta), scende a L-CENTRO (1a volta). Vale 71 giorni."
                    "    Catena: poi la scheda B SCH-4000964-1 (versione 1), sale a L-TRASB-PONTE (1a volta), scende a L-CENTRO (1a volta). Vale 34 giorni. In 34 giorni la scheda B passa dal trasbordo prima della scheda A: avviso K-CTR-246 (kzero controlla)."
           NON_CONTIENE "Errore" ${K038_NOMI}
           ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000010 --dal 2026-09-14 ${K038_RIF})
kzero_k038(catena_altra_ditta_json da_completare USCITA 0 FORMATO json SCHEMA scheda_persona
           RIGHE "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352 / altra ditta: BETA"
           CONTIENE "\"schema_versione\": 8" "\"tipo\": \"altra_ditta\"" "\"azienda\": \"BETA\"" "\"giorni_catena\": 105"
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000011 --dal 2026-09-14 ${K038_RIF} --formato json)
# Il rifiuto (K-ERR-074): la scheda B di un'altra azienda (4000966, contratto CT-ASILO della ditta BETA); il messaggio ricorda "altra ditta".
# Sabotaggio: la B di un'altra azienda accettata.
kzero_k038(catena_lega_rifiuto da_completare USCITA 2 FORMATO testo ERRORE K-ERR-074
           RIGHE "${K038_A10} / scheda b: SCH-4000966-1 / L-TRASB-PONTE -> L-CENTRO"
           CONTIENE "la scheda B SCH-4000966-1 e' di un altro committente o di un'altra azienda" "si scrive \"altra ditta\""
           ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000010 --dal 2026-09-14 ${K038_RIF} --scrivi @PACCHETTO@)
# kzero conferma-legami con la riga pronta del giovedi': la regola completata e il resto della voce in vigore com'era (P12 dell'arbitro).
# Sabotaggio: il resto della voce perso o rifiutato.
kzero_k038(catena_conferma da_completare USCITA 0 FORMATO testo
           RIGHE "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1"
           CONTIENE "Legame della scheda persona SP-000010 dal 2026-09-14 (proposta confermata):"
                    "    Catena: poi la scheda B SCH-4000962-1 (versione 1), sale a L-TRASB-PONTE (1a volta), scende a L-CENTRO (1a volta). Vale 36 giorni."
                    "Vale 69 giorni (il primo il 2026-09-14), di cui 69 da completare (trasbordo) (com'era: la regola della voce in vigore negli altri giorni, non completata)."
           NON_CONTIENE "Errore" ${K038_NOMI}
           ARGOMENTI conferma-legami @PACCHETTO@ --dal 2026-09-14 ${K038_RIF})
# kzero legami-persona (versione 6) sulla copia "catena": la scheda A con la sua ora al trasbordo, la scheda B con le ore e l'attesa (4 minuti;
# il mercoledi' la B passa 6 minuti prima: K-CTR-246), l'altra ditta al ritorno (ricevuta), il trasbordo a voce con la catena (K-CTR-247); dal
# K-039 la finestra e l'ora sulla scheda B (al centro del K-038, che apre alle 09:00, le 08:50 sono fuori: K-CTR-219), con l'altra ditta "non
# controllabile". Sabotaggi (tests/test_catena.cpp e qui): lo stato "catena" detto "da completare"; l'attesa negativa detta come attesa; il
# perche' della finestra detto "da completare".
kzero_k038(catena_legami_persona catena USCITA 0 FORMATO testo
           CONTIENE "lunedi 2026-09-14: catena con la scheda B, scheda A SCH-4000961-1 versione 1, sale 08:05 PAP-352 (1a volta), scende 08:21 L-TRASB-PONTE (1a volta); scheda B SCH-4000962-1 versione 1, sale 08:25 L-TRASB-PONTE (1a volta), scende 08:50 L-CENTRO (1a volta); al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:25, al centro la scheda B arriva alle 08:50: attesa al trasbordo 4 minuti; massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno."
                    "la scheda B passa dal trasbordo 6 minuti prima della scheda A (avviso K-CTR-246); massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno."
                    "lunedi 2026-09-14: catena con un'altra ditta, scheda A SCH-4000967-1 versione 1, sale 16:40 L-TRASB-PONTE (1a volta), scende 16:55 PAP-352 (1a volta); al trasbordo la persona e' ricevuta da un'altra ditta (BETA) e sale sulla scheda A alle 16:40."
                    "scende 07:45 L-TRASB-CROCE (1a volta), trasbordo autorizzato a voce (avviso K-CTR-247); scheda B SCH-4000971-1 versione 1"
                    "finestra sull'ora della scheda B SCH-4000962-1 al passaggio L-CENTRO (1a volta) 08:50 (orario della persona 08:45, provvisorio): fuori dall'orario del centro: nessuna deroga lo ammette e il calcolo non usa quell'ora (avviso K-CTR-219)."
                    "non controllabile: la persona arriva da un'altra ditta: l'ora al centro non e' sulle nostre schede."
           NON_CONTIENE "Errore" "K-CTR-241" "la catena: l'ora al centro" ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-20)
kzero_k038(catena_legami_persona_json catena USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"schema_versione\": 6" "\"stato\": \"catena\"" "\"stato\": \"altra_ditta\"" "\"attesa\": 4" "\"attesa\": -6"
                    "\"controllo\": \"K-CTR-246\"" "\"verso\": \"ricevuta\"" "\"sulla_scheda_b\": true" "\"perche\": \"altra_ditta\""
           NON_CONTIENE "\"perche\": \"catena\"" ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-20 --formato json)
# kzero controlla sulla copia "catena": K-CTR-246 (la B prima della A, raggruppato come il K-037) e K-CTR-247 (il trasbordo a voce con la
# catena, come K-CTR-241); nessun K-CTR-241 (le tre catene sono scritte). Sabotaggi: 241 con la catena completa; la voce persa.
kzero_k038(catena_controlla catena USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-246 (schede_persona.json, /legami/0/storia/1/regole/1): Scheda persona SP-000010: 34 viaggi all'andata con la scheda B SCH-4000964-1 che parte dal trasbordo prima che arrivi la scheda A SCH-4000961-1 (il primo il 2026-09-16; giorni: mercoledi)"
                    "Avviso K-CTR-247 (schede_persona.json, /legami/2/storia/1/regole/0): Scheda persona SP-000012 (persona PT-000008): all'andata il legame sulla scheda SCH-4000970-1 finisce al punto di trasbordo L-TRASB-CROCE e la catena e' scritta, ma il trasbordo e' autorizzato solo a voce: manca il documento, in 105 giorni"
           NON_CONTIENE "K-CTR-241" ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# kzero orario-visto con la catena (K-ERR-075): dal K-039 l'ora e' quella della scheda B, qui con l'orario provvisorio della persona (il visto
# sulla B: le prove del K-039); al ritorno la persona arriva da un'altra ditta. Niente cambia. Sabotaggio: il visto accettato con l'altra ditta.
kzero_k038(catena_visto_rifiuto catena USCITA 2 FORMATO testo ERRORE K-ERR-075
           RIGHE "motivo: la famiglia lo sa (inventato)"
           CONTIENE "non ha l'ora diversa: l'orario della persona e' quello provvisorio del committente" "Niente e' cambiato."
           NON_CONTIENE "la catena: l'ora al centro"
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 ${K038_RIF} --scrivi @PACCHETTO@)
kzero_k038(catena_visto_rifiuto_altra_ditta catena USCITA 2 FORMATO testo ERRORE K-ERR-075
           RIGHE "motivo: la famiglia lo sa (inventato)"
           CONTIENE "non ha l'ora diversa: la persona arriva da un'altra ditta: l'ora al centro non e' sulle nostre schede."
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000011 --giorno lunedi --dal 2026-09-14 ${K038_RIF} --scrivi @PACCHETTO@)


# --- Le finestre, l'ora diversa e il visto sulla scheda B della catena (K-039): la base del K-038 con le schede di tests/esempi/k039-orari-b
# lette con il programma e il centro Il Faro dalle 08:30 alle 16:15 (solo in queste copie; tests/programma/prepara_k039.cmake): "ora" (le
# catene sulla B e l'orario della ditta confermato), "visto" (il visto del lunedi' sulla B), "legato" (arrivo entro le 08:45) e "derogato"
# (la deroga, poi scaduta). Dati inventati.
set(KZERO_K039 ${CMAKE_CURRENT_BINARY_DIR}/k039)
add_test(NAME orari_b.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK038=${KZERO_K038}
                 -DORARI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k039-orari-b -DUSCITA=${KZERO_K039}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k039.cmake)
set_tests_properties(orari_b.prepara PROPERTIES FIXTURES_SETUP k039 FIXTURES_REQUIRED k038 LABELS programma)
function(kzero_k039 nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K039}/${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k039)
endfunction()
set(K039_B972 "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE / scheda b: SCH-4000972-1 / L-TRASB-PONTE -> L-CENTRO")
# Il caso del supervisore: l'orario della ditta 08:45, la scheda B al centro alle 08:50: K-CTR-245 variante 2 sulla scheda B (con la scheda A);
# al ritorno la variante 3 (16:10 e 16:00). Dentro la regola: nessuna finestra. Sabotaggi (tests/test_catena.cpp): l'ora della A; il passaggio
# della A al trasbordo nella chiave o nel messaggio.
kzero_k039(orari_b_controlla ora USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-245 (schede_persona.json, /legami/0/storia/0/regole/0): Scheda persona SP-000010: 105 viaggi all'andata con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 diversa dall'orario della ditta (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): al passaggio L-CENTRO (1a volta) della scheda B, dove la persona scende, la scheda B dice 08:50, l'orario della ditta e' 08:45."
                    "Scheda persona SP-000011: 105 viaggi al ritorno con l'ora della scheda B SCH-4000968-1 della catena con la scheda A SCH-4000967-1 diversa dall'orario della ditta (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): al passaggio L-CENTRO (1a volta) della scheda B, dove la persona sale, la scheda B dice 16:10, l'orario della ditta e' 16:00."
           NON_CONTIENE "Scheda persona SP-000010: 105 viaggi con l'ora" "L-TRASB-PONTE (1a volta) della scheda B" ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# kzero legami-persona (versione 6) sulla copia "ora": la finestra e l'ora sulla scheda B, testo e JSON ("sulla_scheda_b"). Sabotaggio: le
# finestre ancora "non controllabili" con la catena sulla B.
kzero_k039(orari_b_legami ora USCITA 0 FORMATO testo
           CONTIENE "finestra sull'ora della scheda B SCH-4000962-1 al passaggio L-CENTRO (1a volta) 08:50 (orario della persona 08:45, della ditta): dentro la finestra."
                    "ora della scheda B SCH-4000962-1 al passaggio L-CENTRO (1a volta) e orario della ditta: diversi, la scheda dice 08:50, la ditta 08:45 (avviso K-CTR-245)."
                    "ora della scheda B SCH-4000968-1 al passaggio L-CENTRO (1a volta) e orario della ditta: diversi, la scheda dice 16:10, la ditta 16:00 (avviso K-CTR-245)."
           NON_CONTIENE "Errore" "non controllabile" ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-20)
kzero_k039(orari_b_legami_json ora USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"schema_versione\": 6" "\"sulla_scheda_b\": true" "\"esito\": \"diversa\"" "\"controllo\": \"K-CTR-245\""
           NON_CONTIENE "\"sulla_scheda_b\": false" ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-20 --formato json)
# kzero orario-visto con la catena sulla B: scrive la scheda B e il suo passaggio al centro (testo e JSON, scheda_persona versione 7). Sabotaggi:
# orario-visto che rifiuta la catena sulla B; che scrive la A o il suo passaggio.
kzero_k039(orari_b_visto ora USCITA 0 FORMATO testo
           RIGHE "motivo: la famiglia preferisce cosi' (inventato)"
           CONTIENE "Visto sull'ora scritto per la scheda persona SP-000010, lunedi dal 2026-09-14: scheda servizio SCH-4000962-1 (la scheda B della catena), passaggio L-CENTRO (1a volta), la scheda dice 08:50, l'orario della ditta e' 08:45 (dal primo giorno valido, il 2026-09-14)."
           NON_CONTIENE "Errore" "L-TRASB-PONTE (1a volta), la scheda dice" ${K038_NOMI}
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000010 --giorno lunedi --dal 2026-09-14 ${K038_RIF} --scrivi @PACCHETTO@)
kzero_k039(orari_b_visto_json ora USCITA 0 FORMATO json SCHEMA scheda_persona
           RIGHE "motivo: la famiglia preferisce cosi' (inventato)"
           CONTIENE "\"schema_versione\": 8" "\"scheda_servizio\": \"SCH-4000968-1\"" "\"sulla_scheda_b\": true" "\"luogo\": \"L-CENTRO\"" "\"ora_scheda\": \"16:10\"" "\"orario_ditta\": \"16:00\""
           ARGOMENTI orario-visto @PACCHETTO@ --scheda SP-000011 --giorno lunedi --dal 2026-09-14 ${K038_RIF} --scrivi @PACCHETTO@ --formato json)
# Il visto spegne K-CTR-245 il lunedi' (restano il mercoledi' e il giovedi'); la scheda B cambia (dal 2026-11-02 la SCH-4000972-1, le stesse
# ore): il visto finisce e l'avviso torna dal 2026-11-02. Sabotaggi: il visto che guarda ancora la A; che non finisce quando cambia la B.
kzero_k039(orari_b_visto_tace visto USCITA 0 FORMATO testo
           CONTIENE "Scheda persona SP-000010: 70 viaggi all'andata con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 diversa dall'orario della ditta (il primo il 2026-09-16; giorni: mercoledi, giovedi)"
           NON_CONTIENE "Scheda persona SP-000010: 105 viaggi all'andata" ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
kzero_k039(orari_b_visto_finisce visto USCITA 0 FORMATO testo
           PREPARA lega-persona @PACCHETTO@ --scheda SP-000010 --dal 2026-11-02 ${K038_RIF} --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
           PREPARA_INGRESSO "${PW_K028}" "${K039_B972}"
           CONTIENE "lunedi dal 2026-09-14: scheda servizio SCH-4000962-1, passaggio L-CENTRO (1a volta), la scheda 08:50, la ditta 08:45"
                    "finito il 2026-11-02 (primo cambio: l'ora e' diversa con altri valori: scheda servizio, passaggio o ore; non torna piu', anche se i valori tornano)."
           NON_CONTIENE "Errore" ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --scheda SP-000010 --dal 2026-10-26 --al 2026-11-08)
# Fuori dall'orario del centro sulla B (il centro apre alle 08:55): K-CTR-219 variante 3. Sabotaggio: il bordo duro ignorato sulla B.
kzero_k039(orari_b_fuori_orario ora USCITA 0 FORMATO testo
           MODIFICA IMPOSTA scuole.json /scuole/4/orari/0/inizio "\"08:55\""
           CONTIENE "Scheda persona SP-000010: 105 viaggi con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 fuori dall'orario del centro (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): la scheda B arriva (andata) o parte (ritorno) prima dell'apertura o dopo la chiusura."
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# Fuori dalla regola sulla B (arrivo entro le 08:45) e la deroga dal 2026-10-05 al 2026-11-30, poi scaduta: K-CTR-220 varianti 4 e 5, con i
# dati particolari. Sabotaggi: la deroga che non copre la B; la deroga scaduta detta "senza deroga".
kzero_k039(orari_b_deroga derogato USCITA 0 FORMATO testo
           CONTIENE "Scheda persona SP-000010: 73 viaggi con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 fuori dalla regola del centro e senza una deroga (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi)"
                    "Scheda persona SP-000010: 23 viaggi con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 fuori dalla regola del centro dopo la fine della sua deroga, scaduta il 2026-11-30 (il primo il 2026-12-07; giorni: lunedi)"
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# La prova per differenza (tests/programma/differenza_k035.cmake, come nel K-035): "legato" e "derogato" letti da ogni utente; la deroga copre
# l'ora della scheda B. Senza i dati particolari kzero legami-persona e' identico con e senza la deroga e la deroga non si vede.
add_test(NAME programma.orari_b_differenza
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK035=${KZERO_K039} -DNOME=K-039 -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k039-differenza
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/differenza_k035.cmake)
set_tests_properties(programma.orari_b_differenza PROPERTIES FIXTURES_REQUIRED k039 LABELS "programma;sicurezza")

# --- L'attesa massima al trasbordo (K-041): la base del K-038 con le schede B di tests/esempi/k041-attesa lette con il programma; "ditta"
# (aziende.json versione 6, ALFA 10 minuti; R-TN senza massimo) e "regolamento" (regolamenti.json versione 7, R-ATT con 12 minuti nel contratto
# CT-SCU) (tests/programma/prepara_k041.cmake). La scheda A al Ponte alle 08:21 (al ritorno riparte alle 16:40). Dati inventati.
set(KZERO_K041 ${CMAKE_CURRENT_BINARY_DIR}/k041)
add_test(NAME attesa_trasbordo.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK038=${KZERO_K038}
                 -DATTESA=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k041-attesa -DUSCITA=${KZERO_K041}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k041.cmake)
set_tests_properties(attesa_trasbordo.prepara PROPERTIES FIXTURES_SETUP k041 FIXTURES_REQUIRED k038 LABELS programma)
function(kzero_k041 nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K041}/${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k041)
endfunction()
set(K041_A "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE")
# kzero controlla sulla copia "ditta": la B delle 08:25 (attesa 4) e delle 08:31 (10, uguale al massimo) nessun avviso, delle 08:35 (14)
# K-CTR-248 variante 2 con l'azienda; al ritorno la B al Ponte alle 16:36 (4) e alle 16:30 (10) nessun avviso, alle 16:26 (14) la variante
# 3; l'altra ditta (SP-000012) nessuna attesa. Sabotaggi (tests/test_attesa_trasbordo.cpp): uguale al massimo segnalato; la ditta ignorata.
kzero_k041(attesa_controlla ditta USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-248 (schede_persona.json, /legami/0/storia/0/regole/2): Scheda persona SP-000010: 36 viaggi all'andata con l'attesa al trasbordo oltre il massimo della ditta ALFA, sulla catena con la scheda A SCH-4000961-1 e la scheda B SCH-4000980-1 (il primo il 2026-09-17; giorni: giovedi): al passaggio L-TRASB-PONTE (1a volta) la scheda A arriva alle 08:21, la scheda B parte alle 08:35: la persona aspetta 14 minuti, il massimo e' 10 minuti."
                    "Scheda persona SP-000011: 36 viaggi al ritorno con l'attesa al trasbordo oltre il massimo della ditta ALFA, sulla catena con la scheda A SCH-4000967-1 e la scheda B SCH-4000983-1 (il primo il 2026-09-17; giorni: giovedi): al passaggio L-TRASB-PONTE (1a volta) la scheda B arriva alle 16:26, la scheda A parte alle 16:40: la persona aspetta 14 minuti, il massimo e' 10 minuti."
           NON_CONTIENE "e la scheda B SCH-4000962-1 (" "e la scheda B SCH-4000978-1 (" "e la scheda B SCH-4000984-1 (" "e la scheda B SCH-4000968-1 ("
                        "con la scheda A SCH-4000970-1 e la scheda B" ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# Sulla copia "regolamento" (committente 12, ditta 10): la B delle 08:32 (11) oltre la sola ditta (variante 2); delle 08:35 (14) oltre tutti
# e due: solo la variante 0 del committente, con il regolamento e la fonte. Sabotaggi: la variante della ditta con tutti e due superati; la
# ditta guardata solo senza il massimo del committente.
kzero_k041(attesa_controlla_regolamento regolamento USCITA 0 FORMATO testo
           CONTIENE "con l'attesa al trasbordo oltre il massimo della ditta ALFA, sulla catena con la scheda A SCH-4000961-1 e la scheda B SCH-4000979-1 (il primo il 2026-09-14; giorni: lunedi): al passaggio L-TRASB-PONTE (1a volta) la scheda A arriva alle 08:21, la scheda B parte alle 08:32: la persona aspetta 11 minuti, il massimo e' 10 minuti."
                    "con l'attesa al trasbordo oltre il massimo del regolamento R-ATT (Regolamento di prova n. 41/2026 (inventato), art. 7, comma 2), sulla catena con la scheda A SCH-4000961-1 e la scheda B SCH-4000980-1 (il primo il 2026-09-16; giorni: mercoledi, giovedi): al passaggio L-TRASB-PONTE (1a volta) la scheda A arriva alle 08:21, la scheda B parte alle 08:35: la persona aspetta 14 minuti, il massimo e' 12 minuti."
           NON_CONTIENE "oltre il massimo della ditta ALFA, sulla catena con la scheda A SCH-4000961-1 e la scheda B SCH-4000980-1" ${K038_NOMI}
           ARGOMENTI controlla @PACCHETTO@)
# kzero legami-persona (versione 6) sulla copia "ditta": accanto all'attesa i due massimi, l'avviso dopo l'attesa oltre il massimo; l'altra
# ditta senza attesa ne' massimi. Testo e JSON. Sabotaggi (tests/test_attesa_trasbordo.cpp): il JSON senza un massimo; i massimi con l'altra
# ditta.
kzero_k041(attesa_legami ditta USCITA 0 FORMATO testo
           CONTIENE "al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:25, al centro la scheda B arriva alle 08:50: attesa al trasbordo 4 minuti; massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: 10 minuti."
                    "al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:31, al centro la scheda B arriva alle 08:55: attesa al trasbordo 10 minuti; massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: 10 minuti."
                    "al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:35, al centro la scheda B arriva alle 08:58: attesa al trasbordo 14 minuti, oltre il massimo della ditta (avviso K-CTR-248); massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: 10 minuti."
                    "al trasbordo la scheda B arriva alle 16:26 e la scheda A parte alle 16:40: attesa al trasbordo 14 minuti, oltre il massimo della ditta (avviso K-CTR-248); massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: 10 minuti."
                    "al trasbordo, alle 07:45, la persona e' consegnata a un'altra ditta (BETA).\n"
           NON_CONTIENE "Errore" ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-20)
kzero_k041(attesa_legami_json ditta USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"schema_versione\": 6" "\"limite_ditta\": {" "\"azienda\": \"ALFA\"" "\"minuti\": 10" "\"regolamento\": \"R-TN\""
                    "\"controllo\": \"K-CTR-248\"" "\"variante\": 2" "\"variante\": 3" "\"limite_committente\": null"
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --dal 2026-09-14 --al 2026-09-20 --formato json)
kzero_k041(attesa_legami_regolamento_json regolamento USCITA 0 FORMATO json SCHEMA legami_persona
           CONTIENE "\"regolamento\": \"R-ATT\"" "\"documento\": \"Regolamento di prova n. 41/2026 (inventato)\""
                    "\"punto\": \"art. 7, comma 2\"" "\"minuti\": 12" "\"variante\": 0"
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI legami-persona @PACCHETTO@ --scheda SP-000010 --dal 2026-09-14 --al 2026-09-20 --formato json)
# K-CTR-248 nei problemi di un comando che scrive (kzero lega-persona, senza --scrivi) e in kzero confronta-schede sulla scheda A; non sulla B
# (un limite, come K-CTR-246). Sabotaggi (tests/test_attesa_trasbordo.cpp): l'avviso perso nei problemi dei comandi che scrivono; perso in
# confronta-schede.
kzero_k041(attesa_lega_persona ditta USCITA 0 FORMATO testo
           RIGHE "${K041_A} / giovedi / scheda b: SCH-4000980-1 / L-TRASB-PONTE -> L-CENTRO"
           CONTIENE "Avviso K-CTR-248" "la scheda A arriva alle 08:21, la scheda B parte alle 08:35: la persona aspetta 14 minuti, il massimo e' 10 minuti."
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI lega-persona @PACCHETTO@ --scheda SP-000010 --dal 2026-09-14 ${K038_RIF})
kzero_k041(attesa_confronta_a ditta USCITA 0 FORMATO testo
           CONTIENE "K-CTR-248" "la persona aspetta 14 minuti, il massimo e' 10 minuti."
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000961-1 --dal 2026-09-14 --al 2026-09-20)
kzero_k041(attesa_confronta_b ditta USCITA 0 FORMATO testo
           NON_CONTIENE "K-CTR-248" ${K038_NOMI}
           ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000980-1 --dal 2026-09-14 --al 2026-09-20)

# --- La persona della catena sulla scheda B nei posti e nel confronto (K-042): la base del K-038 con alcune schede di tests/esempi/k042-posti
# lette con il programma; le copie "supervisore" (il caso del supervisore: la B dell'infanzia alle 08:25 con St. Car. 0, e il suo ritorno),
# "caso4" (la A con 2 discese al Ponte, la B con 1 salita) e "altra_ditta" (tests/programma/prepara_k042.cmake); il caso 2 e' la copia
# "catena" del K-038. Dati inventati.
set(KZERO_K042 ${CMAKE_CURRENT_BINARY_DIR}/k042)
add_test(NAME posti_catena.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK038=${KZERO_K038}
                 -DPOSTI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k042-posti -DUSCITA=${KZERO_K042}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k042.cmake)
set_tests_properties(posti_catena.prepara PROPERTIES FIXTURES_SETUP k042 FIXTURES_REQUIRED k038 LABELS programma)
function(kzero_k042 nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${base} INGRESSO "${PW_K028}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED "k042;k038")
endfunction()
# Il caso del supervisore: la A SCH-4000961-1 al Ponte alle 08:21 (St. Scar. 1), la B dell'infanzia SCH-4000999-1 alle 08:25 (St. Car. 0).
# Nei giorni di SP-000010 (lunedi', mercoledi', giovedi') la persona e' sulla B dal Ponte al centro, tra le persone legate; in confronta-schede
# sale al Ponte e scende al centro (K-CTR-181, nessun K-CTR-182 al Ponte). Nessun K-CTR-200 sulla B dell'infanzia, come prima del K-042: la
# coincidenza della A va su una B che porta al centro, la scuola della sua intestazione. Sabotaggi che queste prove prendono
# (tests/test_posti_catena.cpp): la parte B che non entra; --scheda B senza la persona (il confronto).
kzero_k042(posti_catena_supervisore_posti ${KZERO_K042}/supervisore USCITA 0 FORMATO testo
           CONTIENE "lunedi, mercoledi, giovedi dal 2026-09-14 al 2026-09-17 (3 giorni): a bordo 4 secondo la scheda, 2 secondo i punti (1 persona legata, 1 accompagnatore; nessun utente dell'elenco su questa scheda)."
                    "      Persone legate: PT-000007.\n    martedi, venerdi dal 2026-09-15 al 2026-09-18 (2 giorni): a bordo 4 secondo la scheda, 1 secondo i punti (1 accompagnatore;"
           NON_CONTIENE "K-CTR-200" ${K038_NOMI}
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4000999-1 --dal 2026-09-14 --al 2026-09-18)
kzero_k042(posti_catena_supervisore_confronto ${KZERO_K042}/supervisore USCITA 0 FORMATO testo
           CONTIENE "08:25 L-TRASB-PONTE (1a volta): salgono 0 sulla scheda, 1 con il punto o legate; scendono 0 sulla scheda, 0 con il punto o legate (diverso). Persone legate che salgono: PT-000007 (SP-000010)."
                    "08:35 L-CENTRO (1a volta): salgono 0 sulla scheda, 0 con il punto o legate; scendono 0 sulla scheda, 1 con il punto o legate (diverso). Persone legate che scendono: PT-000007 (SP-000010)."
                    "Avviso K-CTR-181: Scheda SCH-4000999-1 (versione 1): in 4 passaggi i numeri della scheda sono diversi"
           NON_CONTIENE "K-CTR-182: Scheda SCH-4000999-1 (versione 1): al passaggio L-TRASB-PONTE" ${K038_NOMI}
           ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000999-1 --dal 2026-09-14 --al 2026-09-14)
# Il ritorno del caso del supervisore: la B SCH-4001000-1 dal centro (16:15) al Ponte (16:30, St. Scar. 0), la A SCH-4000967-1 dal Ponte alle
# 16:40. Sabotaggi presi: la parte B che non entra; --scheda B senza la persona (il confronto). Qui la coincidenza della A va su una B del
# centro: il ritorno calcolato come l'andata nella coincidenza lo prende PostiCatena.IlRitorno.
kzero_k042(posti_catena_supervisore_ritorno_posti ${KZERO_K042}/supervisore USCITA 0 FORMATO testo
           CONTIENE "1o giro 16:00-16:30:\n    lunedi, mercoledi, giovedi dal 2026-09-14 al 2026-09-17 (3 giorni): a bordo 4 secondo la scheda, 2 secondo i punti (1 persona legata, 1 accompagnatore;"
                    "Persone legate: PT-000007."
           NON_CONTIENE "K-CTR-200" ${K038_NOMI}
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001000-1 --dal 2026-09-14 --al 2026-09-18)
kzero_k042(posti_catena_supervisore_ritorno_confronto ${KZERO_K042}/supervisore USCITA 0 FORMATO testo
           CONTIENE "16:15 L-CENTRO (1a volta): salgono 0 sulla scheda, 1 con il punto o legate; scendono 0 sulla scheda, 0 con il punto o legate (diverso). Persone legate che salgono: PT-000007 (SP-000011)."
                    "16:30 L-TRASB-PONTE (1a volta): salgono 0 sulla scheda, 0 con il punto o legate; scendono 0 sulla scheda, 1 con il punto o legate (diverso). Persone legate che scendono: PT-000007 (SP-000011)."
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4001000-1 --dal 2026-09-14 --al 2026-09-14)
# Il caso 2 sulla copia "catena" del K-038 (la A SCH-4000961-1 scrive 1 al Ponte, la B SCH-4000962-1 1): il lunedi' e il giovedi' (la catena con
# questa B) la persona sale al Ponte, numeri uguali e nessun K-CTR-182; resta negli altri giorni. Sabotaggi presi: la parte B che non entra;
# --scheda B senza la persona.
kzero_prova(posti_catena_caso2_confronto BASE ${KZERO_K038}/catena INGRESSO "${PW_K028}" USCITA 0 FORMATO testo
            CONTIENE "lunedi 2026-09-14: numeri uguali.\n    08:25 L-TRASB-PONTE (1a volta): salgono 1 sulla scheda, 1 con il punto o legate; scendono 0 sulla scheda, 0 con il punto o legate. Persone legate che salgono: PT-000007 (SP-000010)."
                     "giovedi 2026-09-17: numeri uguali."
                     "Avviso K-CTR-182: Scheda SCH-4000962-1 (versione 1): al passaggio L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (1a volta, alle 08:25) sulla scheda sale 1 persona, e nessun utente ha il punto li', in 3 giorni (dal 2026-09-15 al 2026-09-16, 2026-09-18)."
            NON_CONTIENE ${K038_NOMI}
            ARGOMENTI confronta-schede @PACCHETTO@ --scheda SCH-4000962-1 --dal 2026-09-14 --al 2026-09-18 --utente TITOLARE --password-da-ingresso)
set_tests_properties(programma.posti_catena_caso2_confronto PROPERTIES FIXTURES_REQUIRED k038)
# Il caso 4 (la A SCH-4001003-1 scrive 2 al Ponte, la persona e un'altra; la B SCH-4001004-1 1, la persona): K-CTR-200 con i numeri scritti e
# il "di cui" (D1); negli altri giorni (la persona non viaggia) i numeri come prima. Testo e JSON. Sabotaggi presi: la parte B che non entra;
# i contati non ridotti; la persona non tolta dalla coincidenza (nessuna delle due regole).
kzero_k042(posti_catena_caso4 ${KZERO_K042}/caso4 USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-200: Scheda SCH-4001004-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:45) arrivano 2 persone dalle schede SCH-4001003-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' ne salgono 1, di cui 1 contata dal suo legame: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, in 3 giorni (2026-09-14, dal 2026-09-16 al 2026-09-17). Il programma non corregge la scheda."
                    "Avviso K-CTR-200: Scheda SCH-4001004-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:45) arrivano 2 persone dalle schede SCH-4001003-1 (coincidenza), e sulla scheda li' ne salgono 1: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, in 2 giorni (2026-09-15, 2026-09-18)."
                    "a bordo 2 secondo la scheda, 2 secondo i punti (1 persona legata, 1 da altre schede; nessun utente dell'elenco su questa scheda). Da altre schede: SCH-4001003-1 1 (coincidenza non contata dalla scheda)."
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001004-1 --dal 2026-09-14 --al 2026-09-18)
kzero_k042(posti_catena_caso4_json ${KZERO_K042}/caso4 USCITA 0 FORMATO json SCHEMA posti_liberi
           CONTIENE "\"persone_legate\": 1" "\"persona\": \"PT-000007\"" "\"coincidenza\": true" "di cui 1 contata dal suo legame, e sulla scheda li' ne salgono 1, di cui 1 contata dal suo legame"
           NON_CONTIENE ${K038_NOMI}
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001004-1 --dal 2026-09-14 --al 2026-09-14 --formato json)
# L'altra ditta (SP-000010 consegnata a BETA al Ponte; la A SCH-4001005-1 scrive 1, la B dell'infanzia SCH-4000999-1 0): nei giorni della
# persona nessuno arriva sulla B e la persona non e' su nessuna scheda dopo il Ponte; negli altri giorni (la persona non viaggia) la
# coincidenza come prima. Sabotaggi presi: l'altra ditta non tolta; la persona non tolta dalla coincidenza (nessuna delle due regole).
kzero_k042(posti_catena_altra_ditta ${KZERO_K042}/altra_ditta USCITA 0 FORMATO testo
           CONTIENE "lunedi, mercoledi, giovedi dal 2026-09-14 al 2026-09-17 (3 giorni): a bordo 4 secondo la scheda, 1 secondo i punti (1 accompagnatore; nessun utente dell'elenco su questa scheda)."
                    "Avviso K-CTR-200: Scheda SCH-4000999-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 08:25) arriva 1 persona dalle schede SCH-4001005-1 (coincidenza), e sulla scheda li' ne salgono 0: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, in 2 giorni (2026-09-15, 2026-09-18)."
           NON_CONTIENE "PT-000007" "2026-09-14, dal 2026-09-16" ${K038_NOMI}
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4000999-1 --dal 2026-09-14 --al 2026-09-18)

# --- Il numero dei disabili della scheda servizio contro le schede utente legate (K-043, K-CTR-249): alcune schede di
# tests/esempi/k043-disabili lette con il programma sulle basi del K-029, del K-034 e del K-038; le copie "casi", "giorni", "settimana",
# "catena", "altra_ditta", "mista", "ditta", "ditta_mandata" e "senza" (tests/programma/prepara_k043.cmake). K-CTR-249 e' particolare: solo in kzero controlla (e, dal
# punto 2, nei problemi di kzero posti-liberi), con --includi-dati-particolari; senza, contato soltanto; senza il permesso, "non verificato".
# Dati inventati.
set(KZERO_K043 ${CMAKE_CURRENT_BINARY_DIR}/k043)
add_test(NAME numero_disabili.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK029=${KZERO_K029} -DK034=${KZERO_K034}
                 -DK038=${KZERO_K038} -DDISABILI=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k043-disabili -DUSCITA=${KZERO_K043}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k043.cmake)
set_tests_properties(numero_disabili.prepara PROPERTIES FIXTURES_SETUP k043 FIXTURES_REQUIRED "k029;k034;k038" LABELS programma)
function(kzero_k043 nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI;RIGHE" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K028}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K043}/${base} INGRESSO "${E_PW}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED "k043;k029;k034;k038")
endfunction()
set(K043_V0_4001102 "Avviso K-CTR-249 (schede_servizi.json, /schede/18/versioni/0): Scheda SCH-4001102-1 (versione 1): la scheda scrive 1 disabile a bordo, ma nelle schede utente K-Zero non trova nessuna persona legata a questa versione, in tutto il periodo: forse manca un legame o una scheda utente.")
set(K043_V1_4001103 "Avviso K-CTR-249 (schede_servizi.json, /schede/19/versioni/0): Scheda SCH-4001103-1 (versione 1): dal 2026-09-14 K-Zero trova 1 persona legata alla scheda nello stesso periodo, la scheda ne scrive 0: forse la scheda e' vecchia o un legame e' sbagliato.")
# I casi: 4001101 "Disabili: 1" con SP-000001 legata, nessun avviso; 4001102 "Disabili: 1" senza legami, variante 0 (e K-CTR-240 per SP-000003,
# che parte da PAP-342); 4001103 "Disabili: 0" con SP-000005 legata, variante 1; 4001104 senza la voce con SP-000007 legata, nessun avviso. Un
# avviso per versione. Sabotaggi presi (tests/test_numero_disabili.cpp per i conti): v0/v1 scambiate; "non scritto" letto come 0; 0 letto come non
# scritto; due avvisi per versione; il parametro "scheda" che manca.
kzero_k043(numero_disabili_controlla casi USCITA 0 FORMATO testo
           CONTIENE "${K043_V0_4001102}" "${K043_V1_4001103}"
                    "Avviso K-CTR-240 (schede_persona.json, /schede/2): Scheda persona SP-000003 (persona PT-000002)"
           NON_CONTIENE "K-CTR-249 (schede_servizi.json, /schede/17/" "K-CTR-249 (schede_servizi.json, /schede/20/" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_k043(numero_disabili_controlla_json casi USCITA 0 FORMATO json SCHEMA controlla
           PROBLEMI "K-CTR-249|schede_servizi.json|/schede/18/versioni/0" "K-CTR-249|schede_servizi.json|/schede/19/versioni/0"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari --formato json)
# Senza --includi-dati-particolari i due avvisi si contano soltanto (17 avvisi particolari di prima e i 2 nuovi), mai il numero o il testo;
# senza il permesso dei dati particolari K-CTR-249 e' tra i controlli "non verificati" e non si conta. Sabotaggi presi: l'avviso mostrato senza
# l'opzione; il controllo fatto senza il permesso (contato, fuori dall'elenco dei non verificati).
kzero_k043(numero_disabili_controlla_senza_opzione casi USCITA 0 FORMATO testo
           CONTIENE "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 19 avvisi."
           NON_CONTIENE "K-CTR-249" "disabile a bordo" "la scheda ne scrive"
           ARGOMENTI controlla @PACCHETTO@)
kzero_k043(numero_disabili_controlla_senza_permesso casi UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
           CONTIENE "K-CTR-236, K-CTR-242, K-CTR-249). I loro risu"
           NON_CONTIENE "Avviso K-CTR-249" "Problemi sui dati particolari"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
# La scheda mista: 4001109 dell'infanzia (MATERNA) con una persona per il centro, "Disabili: 1", SP-000009 legata da Castelrovo, Alto al centro:
# nessun K-CTR-249 (K-CTR-177 dice che la corsa e' di fatto promiscua, come prima).
kzero_k043(numero_disabili_mista mista USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-177 (schede_servizi.json, /schede/17/versioni/0): Scheda SCH-4001109-1 (versione 1): a bordo ci sono 1 disabile su 9 persone"
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# I giorni: 4001105 "Disabili: 2" con SP-000001 il lunedi' e SP-000003 il giovedi' (2 persone in tutto, 1 insieme), nessun avviso; 4001106
# "Disabili: 1" con SP-000001 fino a mercoledi' 16/09 e SP-000003 da giovedi' 17/09 (2 in tutto, 1 insieme), nessun avviso. Sabotaggi presi: TUTTE
# contata giorno per giorno (variante 0 sulla 4001105); INSIEME come TUTTE (variante 1 su tutte e due); INSIEME per settimane (variante 1 sulla
# 4001106).
kzero_k043(numero_disabili_giorni giorni USCITA 0 FORMATO testo
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
kzero_k043(numero_disabili_settimana settimana USCITA 0 FORMATO testo
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# La catena: la B SCH-4001107-1 "Disabili: 1" con SP-000010 nella catena dalla A SCH-4000961-1: la persona conta sulla B, nessun avviso.
# Sabotaggio preso: la persona della catena non contata sulla B (variante 0).
kzero_k043(numero_disabili_catena catena USCITA 0 FORMATO testo
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# L'altra ditta: la A SCH-4001108-1 "Disabili: 1" con SP-000010 consegnata al Ponte a BETA: la persona conta sulla A, nessun avviso. Sabotaggio
# preso: la persona consegnata a un'altra ditta non contata sulla A (variante 0).
kzero_k043(numero_disabili_altra_ditta altra_ditta USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-208 (schede_persona.json, /schede/9): Scheda persona SP-000010"
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# La scheda della ditta SD-000001, copia della 4001102 con il numero, legata e accettata dal 14/09: la variante 0 sulla copia; la scheda del
# committente non ha conti (prima del 14/09 nessuna scheda utente e' in vigore), nessun avviso. Sabotaggi presi: i giorni senza i conti delle
# schede della ditta (la variante 0 anche sulla scheda del committente); le schede della ditta non confrontate.
kzero_k043(numero_disabili_ditta ditta USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-249 (schede_ditta.json, /schede/0/versioni/0): Scheda SD-000001 (versione 1): la scheda scrive 1 disabile a bordo, ma nelle schede utente K-Zero non trova nessuna persona legata a questa versione, in tutto il periodo: forse manca un legame o una scheda utente."
                    "${K043_V1_4001103}"
           NON_CONTIENE "Scheda SCH-4001102-1 (versione 1): la scheda scrive" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# Nessuna scheda utente nel pacchetto (la base del K-029): nessun confronto, nessun avviso. Sabotaggio preso: il confronto senza schede utente
# (la variante 0 con "Disabili: 1").
kzero_k043(numero_disabili_senza_schede_utente senza USCITA 0 FORMATO testo
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# K-CTR-249 solo in kzero controlla (e, dal punto 2, in posti-liberi): mai in limite-posti, scelta-giro, riepilogo-scheda e nelle scritture della
# ditta, anche con --includi-dati-particolari, sulle schede con l'avviso (la 4001102 e la sua copia SD-000001 sul mezzo ALFA-07). Sabotaggio
# preso: K-CTR-249 dentro check_seats.
kzero_k043(numero_disabili_non_in_limite_posti casi USCITA 0 FORMATO testo
           RIGHE "posti: 10"
           CONTIENE "Anteprima"
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-07 --dal 2026-09-14 ${K028_RIF} --includi-dati-particolari)
kzero_k043(numero_disabili_non_in_scelta_giro casi USCITA 0 FORMATO testo
           RIGHE "strada: salgono_tutti"
           CONTIENE "Anteprima"
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI scelta-giro @PACCHETTO@ --scheda SCH-4001102-1 --giro 1 --dal 2026-09-14 ${K028_RIF} --includi-dati-particolari)
kzero_k043(numero_disabili_non_in_riepilogo casi USCITA 0 FORMATO testo
           CONTIENE "Scheda SCH-4001102-1 (del committente, Nr 4001102/1)"
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SCH-4001102-1 --dal 2026-09-14 --al 2026-09-18 --includi-dati-particolari)
kzero_k043(numero_disabili_non_nelle_scritture_della_ditta ditta_mandata USCITA 0 FORMATO testo
           CONTIENE "Scheda della ditta SD-000001, versione 1: da mandata a accettata."
           NON_CONTIENE "K-CTR-249" "Errore"
           ARGOMENTI stato-scheda-ditta @PACCHETTO@ --scheda SD-000001 --stato accettata --dal 2026-09-14 ${K028_RIF}
                     --includi-dati-particolari)

# Punto 2: kzero posti-liberi con il numero dei disabili della scheda (dato particolare) e le persone delle schede utente legate (dati comuni:
# TUTTE e, tra parentesi, INSIEME), e K-CTR-249 nei suoi problemi con la regola di kzero controlla. I conti sono sempre di tutto il periodo del
# pacchetto, mai dei giorni chiesti. Le righe (P5): con --includi-dati-particolari "Disabili sulla scheda: N." (o "non scritto") e le persone;
# senza, solo le persone e solo se ce n'e' almeno una (mai la parola "disabili"; la riga c'e' o no per le persone, mai per N).
set(K043_PL_4001101 "Scheda SCH-4001101-1 (4001101/1, Andata Mattino), versione 1, dal 2026-09-14 al 2027-06-12: mezzo della scheda ALFA-06 (AA 106 AA), 14 posti a sedere.\n")
set(K043_PL_4001102 "Scheda SCH-4001102-1 (4001102/1, Andata Mattino), versione 1, dal 2026-09-14 al 2027-06-12: mezzo della scheda ALFA-07 (AA 107 AA), 15 posti a sedere.\n")
set(K043_PL_4001103 "Scheda SCH-4001103-1 (4001103/1, Andata Mattino), versione 1, dal 2026-09-14 al 2027-06-12: mezzo della scheda ALFA-03 (AA 103 AA), 12 posti a sedere.\n")
set(K043_PL_4001104 "Scheda SCH-4001104-1 (4001104/1, Andata Mattino), versione 1, dal 2026-09-14 al 2027-06-12: mezzo della scheda ALFA-02 (AA 102 AA), 16 posti a sedere.\n")
set(K043_PL_UNA "Persone delle schede utente legate: 1 (insieme al massimo 1).\n")
# Con l'opzione: le quattro righe (1 con una persona; 1 con nessuna; 0 con una; non scritto con una) e i due avvisi. Sabotaggi presi: "non
# scritto" detto 0; la riga senza i conti; K-CTR-249 che non entra in posti-liberi.
kzero_k043(numero_disabili_posti_liberi casi USCITA 0 FORMATO testo
           CONTIENE "${K043_PL_4001101}  Disabili sulla scheda: 1. ${K043_PL_UNA}"
                    "${K043_PL_4001102}  Disabili sulla scheda: 1. Persone delle schede utente legate: nessuna.\n"
                    "${K043_PL_4001103}  Disabili sulla scheda: 0. ${K043_PL_UNA}"
                    "${K043_PL_4001104}  Disabili sulla scheda: non scritto. ${K043_PL_UNA}"
                    "Avviso K-CTR-249: Scheda SCH-4001102-1 (versione 1): la scheda scrive 1 disabile a bordo, ma nelle schede utente K-Zero non trova nessuna persona legata a questa versione, in tutto il periodo: forse manca un legame o una scheda utente."
                    "Avviso K-CTR-249: Scheda SCH-4001103-1 (versione 1): dal 2026-09-14 K-Zero trova 1 persona legata alla scheda nello stesso periodo, la scheda ne scrive 0: forse la scheda e' vecchia o un legame e' sbagliato."
           NON_CONTIENE "Errore" "Problemi sui dati particolari"
           ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-09-14 --al 2026-09-18 --includi-dati-particolari)
# Senza l'opzione: solo le persone, e niente per la 4001102 (nessuna persona legata); K-CTR-249 contato soltanto (i 2 avvisi e K-CTR-199 della
# scheda attrezzata). Sabotaggi presi: il numero mostrato senza l'opzione; "non scritto" al posto di "riservato" (la riga della 4001104 diversa
# dalle altre); la parola "disabili"; la riga che c'e' o no secondo N (la 4001102 con la riga "nessuna"); l'avviso mostrato.
kzero_k043(numero_disabili_posti_liberi_senza_opzione casi USCITA 0 FORMATO testo
           CONTIENE "${K043_PL_4001101}  ${K043_PL_UNA}" "${K043_PL_4001102}  1o giro" "${K043_PL_4001103}  ${K043_PL_UNA}"
                    "${K043_PL_4001104}  ${K043_PL_UNA}"
                    "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 3 avvisi."
           NON_CONTIENE "isabili" "K-CTR-249" "legate: nessuna" "nessun confronto"
           ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-09-14 --al 2026-09-18)
kzero_k043(numero_disabili_posti_liberi_json casi USCITA 0 FORMATO json SCHEMA posti_liberi
           CONTIENE "\"disabili_scritti\": 1" "\"disabili_scritti\": 0" "\"disabili_scritti\": null" "\"persone_schede_utente\": 0"
                    "\"persone_schede_utente\": 1" "\"persone_schede_utente_insieme\": 1" "K-CTR-249"
           ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-09-14 --al 2026-09-18 --includi-dati-particolari --formato json)
kzero_k043(numero_disabili_posti_liberi_json_senza_opzione casi USCITA 0 FORMATO json SCHEMA posti_liberi
           CONTIENE "\"disabili_scritti\": \"riservato\"" "\"persone_schede_utente\": 0" "\"persone_schede_utente_insieme\": 1"
                    "\"problemi_riservati\": {\n    \"errori\": 0,\n    \"avvisi\": 3"
           NON_CONTIENE "\"disabili_scritti\": 1" "\"disabili_scritti\": 0" "\"disabili_scritti\": null" "K-CTR-249"
           ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-09-14 --al 2026-09-18 --formato json)
# Senza il permesso dei dati particolari: le persone si vedono (dati comuni), K-CTR-249 nella riga "non verificato" con K-CTR-171 e K-CTR-199.
# Sabotaggio preso: il controllo fatto senza il permesso.
kzero_k043(numero_disabili_posti_liberi_senza_permesso casi UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
           CONTIENE "${K043_PL_4001101}  ${K043_PL_UNA}"
                    "Non verificato (servono i dati particolari, che l'utente non puo' aprire): i controlli sui dati particolari stessi e quelli che li usano (K-CTR-171, K-CTR-199, K-CTR-249)."
           NON_CONTIENE "isabili" "Avviso K-CTR-249" "Problemi sui dati particolari"
           ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-09-14 --al 2026-09-18 --includi-dati-personali)
# I conti non dipendono dai giorni chiesti: P il lunedi' e Q il giovedi', un lunedi' solo da' 2 (insieme 2), come tutta la settimana; P fino a
# mercoledi' e Q da giovedi', il lunedi' da' 2 (insieme 1). Sabotaggi presi: i conti sul periodo del comando; INSIEME giorno per giorno sui soli
# giorni legati (la 4001105 con insieme 1).
kzero_k043(numero_disabili_posti_liberi_un_lunedi giorni USCITA 0 FORMATO testo
           CONTIENE "  Disabili sulla scheda: 2. Persone delle schede utente legate: 2 (insieme al massimo 2).\n"
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001105-1 --dal 2026-09-14 --al 2026-09-14 --includi-dati-particolari)
kzero_k043(numero_disabili_posti_liberi_settimana settimana USCITA 0 FORMATO testo
           CONTIENE "  Disabili sulla scheda: 1. Persone delle schede utente legate: 2 (insieme al massimo 1).\n"
           NON_CONTIENE "K-CTR-249"
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001106-1 --dal 2026-09-14 --al 2026-09-14 --includi-dati-particolari)
# Lo stesso in JSON, con TUTTE e INSIEME diversi (2 e 1): ogni campo il suo conto. Sabotaggio preso: INSIEME scritto come TUTTE nel JSON.
kzero_k043(numero_disabili_posti_liberi_settimana_json settimana USCITA 0 FORMATO json SCHEMA posti_liberi
           CONTIENE "\"disabili_scritti\": 1" "\"persone_schede_utente\": 2" "\"persone_schede_utente_insieme\": 1"
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001106-1 --dal 2026-09-14 --al 2026-09-14 --includi-dati-particolari --formato json)
# Senza schede utente nel pacchetto: con il numero scritto, il perche' del nessun confronto (P3: nei giorni della scheda).
kzero_k043(numero_disabili_posti_liberi_senza_schede_utente senza USCITA 0 FORMATO testo
           CONTIENE "  Disabili sulla scheda: 1. Nessuna scheda utente di questo committente nei giorni della scheda: nessun confronto.\n"
           NON_CONTIENE "K-CTR-249"
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001101-1 --dal 2026-09-14 --al 2026-09-18 --includi-dati-particolari)
# La copia della ditta con il numero copiato e nessun legame: "nessuna" e la variante 0. La B della catena: la persona contata.
kzero_k043(numero_disabili_posti_liberi_ditta ditta USCITA 0 FORMATO testo
           CONTIENE "  Disabili sulla scheda: 1. Persone delle schede utente legate: nessuna.\n"
                    "Avviso K-CTR-249: Scheda SD-000001 (versione 1): la scheda scrive 1 disabile a bordo"
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SD-000001 --dal 2026-09-14 --al 2026-09-18 --includi-dati-particolari)
kzero_k043(numero_disabili_posti_liberi_catena catena USCITA 0 FORMATO testo
           CONTIENE "  Disabili sulla scheda: 1. Persone delle schede utente legate: 1 (insieme al massimo 1).\n"
           NON_CONTIENE "K-CTR-249"
           ARGOMENTI posti-liberi @PACCHETTO@ --scheda SCH-4001107-1 --dal 2026-09-14 --al 2026-09-18 --includi-dati-particolari)
kzero_schede(schede_profilo_vecchio_avviso USCITA 0 FORMATO testo
             CONTIENE "Avviso K-CTR-178 (profili_schede.json, /profili/0): Il profilo delle schede PS-CVA e' in profili_schede.json alla versione 1"
             ARGOMENTI controlla @PACCHETTO@)

kzero_prova(elenco_pacchetto_in_chiaro USCITA 2 FORMATO testo ERRORE K-ERR-031
            ARGOMENTI leggi-elenco ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k019-elenco/prima-lettura.tsv ${KZERO_DEMO} ${K019_LEGGI} --utente A)

# Chiusura del demo: identica alla riapertura; manifesto 1, cartella che c'e' gia', password corta.
kzero_prova(cassaforte_chiudi BASE ${KZERO_DEMO} USCITA 0 FORMATO testo VARIABILI INGRESSO "una frase lunga per chiudere"
            CONTIENE "riaperto e controllato, i dati sono identici all'originale" "Valori: 262 personali e 43 particolari"
                     "va cancellata a mano"
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @NUOVA@ --utente A --conservazione 2030-12-31 --password-da-ingresso)
kzero_prova(cassaforte_chiudi_json BASE ${KZERO_DEMO} USCITA 0 FORMATO json SCHEMA cassaforte VARIABILI
            INGRESSO "una frase lunga per chiudere"
            CONTIENE "\"comando\": \"chiudi\"" "\"voci_registro\": 1"
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @NUOVA@ --utente A --conservazione 2030-12-31 --password-da-ingresso --formato json)
kzero_prova(cassaforte_chiudi_manifesto_1 BASE ${CMAKE_CURRENT_SOURCE_DIR}/esempi/k007-demo USCITA 1 FORMATO testo ERRORE K-ERR-034
            INGRESSO "una frase lunga per chiudere"
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @NUOVA@ --utente A --conservazione 2030-12-31 --password-da-ingresso)
kzero_prova(cassaforte_chiudi_cartella_esistente BASE ${KZERO_DEMO} USCITA 2 FORMATO testo ERRORE K-ERR-033
            INGRESSO "una frase lunga per chiudere"
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @PACCHETTO@ --utente A --conservazione 2030-12-31 --password-da-ingresso)
kzero_prova(cassaforte_chiudi_password_corta BASE ${KZERO_DEMO} USCITA 2 FORMATO testo ERRORE K-ERR-020
            INGRESSO "corta" CONTIENE "almeno 15"
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @NUOVA@ --utente A --conservazione 2030-12-31 --password-da-ingresso)
kzero_prova(cassaforte_chiudi_password_comune BASE ${KZERO_DEMO} USCITA 2 FORMATO testo ERRORE K-ERR-020
            INGRESSO "aaaaaaaaaaaaaaaa"
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @NUOVA@ --utente A --conservazione 2030-12-31 --password-da-ingresso)
kzero_prova(cassaforte_chiudi_senza_password BASE ${KZERO_DEMO} USCITA 2 FORMATO testo ERRORE K-ERR-019
            ARGOMENTI chiudi @PACCHETTO@ --scrivi @NUOVA@ --utente A --conservazione 2030-12-31 --password-da-ingresso)
# Pacchetto con cassaforte senza --utente; --utente su un pacchetto senza cassaforte; password sbagliata; utente sconosciuto.
kzero_prova(cassaforte_serve_utente BASE ${KZERO_CASSAFORTE} USCITA 2 FORMATO testo ERRORE K-ERR-032
            ARGOMENTI controlla @PACCHETTO@)
kzero_prova(cassaforte_utente_senza_cassaforte USCITA 2 FORMATO testo ERRORE K-ERR-031
            ARGOMENTI controlla ${KZERO_DEMO} --utente A)
kzero_prova(cassaforte_password_sbagliata BASE ${KZERO_CASSAFORTE} USCITA 2 FORMATO testo ERRORE K-ERR-022
            INGRESSO "${PW_UFFICIO}" ARGOMENTI controlla @PACCHETTO@ --utente TITOLARE --password-da-ingresso)
kzero_prova(cassaforte_password_sbagliata_json BASE ${KZERO_CASSAFORTE} USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-022
            INGRESSO "${PW_UFFICIO}" ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --utente TITOLARE --password-da-ingresso --formato json)
kzero_prova(cassaforte_utente_sconosciuto BASE ${KZERO_CASSAFORTE} USCITA 2 FORMATO testo ERRORE K-ERR-021
            INGRESSO "${PW_TITOLARE}" ARGOMENTI controlla @PACCHETTO@ --utente NESSUNO --password-da-ingresso)

# Manomissioni: un byte cambiato nell'intestazione, nella fessura di un altro utente, nei dati; cassaforte troncata, vuota,
# di un altro pacchetto, di una versione sconosciuta, con parametri assurdi; registro cambiato o mancante.
foreach(caso "intestazione|100|K-ERR-028" "fessura_di_un_altro|-1|K-ERR-028" "versione|8|K-ERR-025" "parametri_assurdi|171|K-ERR-027")
  string(REPLACE "|" ";" parti "${caso}")
  list(GET parti 0 n)
  list(GET parti 1 posizione)
  list(GET parti 2 errore)
  if(n STREQUAL "fessura_di_un_altro")
    set(posizione 380)   # nella chiave pubblica di UFFICIO: TITOLARE apre la sua fessura, l'intestazione non torna
  endif()
  kzero_cassaforte(cassaforte_manomessa_${n} TITOLARE USCITA 1 FORMATO testo ERRORE ${errore}
                   NON_CONTIENE ${DATI_PERSONALI} MODIFICA BYTE cassaforte.kzc ${posizione}
                   ARGOMENTI controlla @PACCHETTO@)
endforeach()
kzero_cassaforte(cassaforte_manomessa_dati TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-028 MODIFICA BYTE cassaforte.kzc -1
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --includi-dati-personali)
kzero_cassaforte(cassaforte_troncata TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-024 MODIFICA TRONCA cassaforte.kzc 400
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_vuota TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-024 MODIFICA TRONCA cassaforte.kzc 0
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_di_un_altro_pacchetto TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-026
                 MODIFICA IMPOSTA pacchetto.json /cassaforte/id "\"0123456789abcdef0123456789abcdef\""
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_registro_cambiato TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-029 MODIFICA BYTE registro.kzr -3
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_registro_mancante TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-029 MODIFICA ELIMINA registro.kzr
                 ARGOMENTI controlla @PACCHETTO@)
kzero_prova(cassaforte_mancante BASE ${KZERO_CASSAFORTE} USCITA 1 FORMATO testo RESOCONTO MODIFICA ELIMINA cassaforte.kzc
            PROBLEMI "K-CTR-091|pacchetto.json|/cassaforte" CONTIENE "Controlli sul contenuto non eseguiti"
            ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_mancante_comando TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-038 MODIFICA ELIMINA cassaforte.kzc
                 ARGOMENTI cassaforte @PACCHETTO@)
kzero_prova(cassaforte_non_dichiarata BASE ${KZERO_CASSAFORTE} USCITA 1 FORMATO testo RESOCONTO
            MODIFICA IMPOSTA pacchetto.json /cassaforte false PROBLEMI "K-CTR-092|pacchetto.json|/cassaforte"
            ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_altra_chiusura TITOLARE USCITA 1 FORMATO testo RESOCONTO
                 MODIFICA IMPOSTA pacchetto.json /cassaforte/generazione 2
                 PROBLEMI "K-CTR-093|pacchetto.json|/cassaforte/generazione"
                 ARGOMENTI controlla @PACCHETTO@)
# Un elemento tolto nei file normali dopo la chiusura: i suoi valori non trovano posto (K-CTR-094), mai sull'elemento sbagliato.
kzero_cassaforte(cassaforte_elemento_tolto TITOLARE USCITA 1 FORMATO testo RESOCONTO MODIFICA TOGLI persone.json /persone/1
                 PROBLEMI "K-CTR-094|persone.json|/persone" NON_CONTIENE ${DATI_PERSONALI}
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_valore_doppio TITOLARE USCITA 1 FORMATO testo RESOCONTO
                 MODIFICA IMPOSTA persone.json /persone/0/nome "\"Nome in chiaro\""
                 PROBLEMI "K-CTR-095|persone.json|/persone/0" ARGOMENTI controlla @PACCHETTO@)

# Utenti e permessi. Avvisi sulle password (aggiunta 1 del K-010, testi nel catalogo dei controlli, uguali in testo e JSON):
# K-CTR-100 dopo aggiungi-utente e password --per-utente, K-CTR-099 dopo togli-utente, K-CTR-098 a ogni apertura di chi ha
# ricevuto chiavi nuove in una busta.
set(AVVISO_NUOVO "L'utente NUOVO e' stato aggiunto con una password scritta dall'utente TITOLARE: NUOVO la cambi al primo uso (kzero password), cosi' la conosce solo chi la usa.")
set(AVVISO_TOLTO "L'utente UFFICIO e' stato tolto e le chiavi sono state rifatte. Se conosceva la password di un altro utente (scritta, detta, uguale a un'altra), con quella potrebbe aprire anche la cassaforte nuova: l'utente TITOLARE cambi subito la sua (kzero password). Agli altri il programma lo ricorda a ogni apertura, finche' non la cambiano (K-CTR-098).")
set(AVVISO_BUSTA "Le chiavi della cassaforte sono state rifatte (un utente e' stato tolto) e l'utente SALUTE le ha ricevute in una busta, che si apre con la sua password: se l'utente tolto la conosceva, potrebbe aprire anche la cassaforte nuova. Cambiare la password (kzero password): finche' non si cambia, ogni apertura lo ricorda.")
kzero_cassaforte(cassaforte_aggiungi_utente TITOLARE USCITA 0 FORMATO testo INGRESSO_IN_PIU "una password nuova e lunga"
                 CONTIENE "Aggiunto l'utente NUOVO con i dati personali." "NUOVO (dati personali)" "Registro degli accessi: 4 voci."
                          "Avviso K-CTR-100: ${AVVISO_NUOVO}"
                 NON_CONTIENE "Avviso K-CTR-098"
                 ARGOMENTI aggiungi-utente --scrivi @PACCHETTO@ --nuovo-utente NUOVO --permessi personali)
kzero_cassaforte(cassaforte_aggiungi_utente_json TITOLARE USCITA 0 FORMATO json SCHEMA cassaforte
                 INGRESSO_IN_PIU "una password nuova e lunga"
                 CONTIENE "\"codice\": \"K-CTR-100\"" "\"messaggio\": \"${AVVISO_NUOVO}\""
                 ARGOMENTI aggiungi-utente --scrivi @PACCHETTO@ --nuovo-utente NUOVO --permessi personali --formato json)
kzero_cassaforte(cassaforte_aggiungi_utente_oltre_i_permessi UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 INGRESSO_IN_PIU "una password nuova e lunga"
                 ARGOMENTI aggiungi-utente --scrivi @PACCHETTO@ --nuovo-utente NUOVO --permessi tutti)
kzero_cassaforte(cassaforte_aggiungi_utente_esistente TITOLARE USCITA 2 FORMATO testo ERRORE K-ERR-036
                 INGRESSO_IN_PIU "una password nuova e lunga"
                 ARGOMENTI aggiungi-utente --scrivi @PACCHETTO@ --nuovo-utente UFFICIO --permessi personali)
kzero_cassaforte(cassaforte_togli_utente TITOLARE USCITA 0 FORMATO json SCHEMA cassaforte
                 CONTIENE "\"comando\": \"togli-utente\"" "\"codice\": \"K-CTR-099\"" "\"messaggio\": \"${AVVISO_TOLTO}\""
                 NON_CONTIENE "\"codice\": \"UFFICIO\"" "\"codice\": \"K-CTR-098\""
                 ARGOMENTI togli-utente --scrivi @PACCHETTO@ --utente-da-togliere UFFICIO --formato json)
kzero_cassaforte(cassaforte_togli_utente_testo TITOLARE USCITA 0 FORMATO testo
                 CONTIENE "Tolto l'utente UFFICIO" "Avviso K-CTR-099: ${AVVISO_TOLTO}" NON_CONTIENE "Avviso K-CTR-098"
                 ARGOMENTI togli-utente --scrivi @PACCHETTO@ --utente-da-togliere UFFICIO)
kzero_cassaforte(cassaforte_togli_utente_oltre_i_permessi UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 ARGOMENTI togli-utente --scrivi @PACCHETTO@ --utente-da-togliere SALUTE)
# Togliere un utente ricifra i dati legati a un luogo sensibile: servono tutti e due i permessi, anche per togliere chi ha i
# soli dati personali (aggiunta 1 del K-010).
kzero_cassaforte(cassaforte_togli_utente_servono_tutti_e_due_i_permessi UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 PREPARA aggiungi-utente --scrivi @PACCHETTO@ --utente UFFICIO --nuovo-utente NUOVO --permessi personali
                         --password-da-ingresso
                 PREPARA_INGRESSO "${PW_UFFICIO}" "una password nuova e lunga"
                 CONTIENE "Per togliere un utente servono i dati personali e particolari"
                 ARGOMENTI togli-utente --scrivi @PACCHETTO@ --utente-da-togliere NUOVO)
kzero_cassaforte(cassaforte_togli_ultimo_con_tutti_i_permessi TITOLARE USCITA 2 FORMATO testo ERRORE K-ERR-036
                 ARGOMENTI togli-utente --scrivi @PACCHETTO@ --utente-da-togliere TITOLARE)
# L'utente tolto non apre la versione nuova.
kzero_cassaforte(cassaforte_utente_tolto_non_apre UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-021
                 PREPARA togli-utente --scrivi @PACCHETTO@ --utente TITOLARE --utente-da-togliere UFFICIO --password-da-ingresso
                 PREPARA_INGRESSO "${PW_TITOLARE}"
                 ARGOMENTI controlla @PACCHETTO@)
# Dopo il cambio delle chiavi chi resta apre (busta e storia delle chiavi).
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi SALUTE USCITA 0 FORMATO testo
                 PREPARA togli-utente --scrivi @PACCHETTO@ --utente TITOLARE --utente-da-togliere UFFICIO --password-da-ingresso
                 PREPARA_INGRESSO "${PW_TITOLARE}"
                 CONTIENE "Cassaforte aperta dall'utente SALUTE" "Avviso K-CTR-098: ${AVVISO_BUSTA}" ARGOMENTI controlla @PACCHETTO@)
set(DOPO_IL_CAMBIO PREPARA togli-utente --scrivi @PACCHETTO@ --utente TITOLARE --utente-da-togliere UFFICIO --password-da-ingresso
                   PREPARA_INGRESSO "${PW_TITOLARE}")
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_json SALUTE USCITA 0 FORMATO json SCHEMA controlla ${DOPO_IL_CAMBIO}
                 CONTIENE "\"codice\": \"K-CTR-098\"" "\"messaggio\": \"${AVVISO_BUSTA}\""
                 ARGOMENTI controlla @PACCHETTO@ --formato json)
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_giornata SALUTE USCITA 0 FORMATO testo ${DOPO_IL_CAMBIO}
                 CONTIENE "Cassaforte aperta dall'utente SALUTE (dati particolari).\nAvviso K-CTR-098: ${AVVISO_BUSTA}\n"
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22)
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_giornata_json SALUTE USCITA 0 FORMATO json SCHEMA giornata ${DOPO_IL_CAMBIO}
                 CONTIENE "\"codice\": \"K-CTR-098\"" "\"messaggio\": \"${AVVISO_BUSTA}\""
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --formato json)
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_cassaforte SALUTE USCITA 0 FORMATO testo ${DOPO_IL_CAMBIO}
                 CONTIENE "Avviso K-CTR-098: ${AVVISO_BUSTA}" ARGOMENTI cassaforte @PACCHETTO@)
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_cassaforte_json SALUTE USCITA 0 FORMATO json SCHEMA cassaforte
                 ${DOPO_IL_CAMBIO} CONTIENE "\"codice\": \"K-CTR-098\"" "\"messaggio\": \"${AVVISO_BUSTA}\""
                 ARGOMENTI cassaforte @PACCHETTO@ --formato json)
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_registro SALUTE USCITA 0 FORMATO testo VARIABILI ${DOPO_IL_CAMBIO}
                 CONTIENE "Avviso K-CTR-098: ${AVVISO_BUSTA}" ARGOMENTI registro @PACCHETTO@)
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_registro_json SALUTE USCITA 0 FORMATO json SCHEMA registro VARIABILI
                 ${DOPO_IL_CAMBIO} CONTIENE "\"codice\": \"K-CTR-098\"" "\"messaggio\": \"${AVVISO_BUSTA}\""
                 ARGOMENTI registro @PACCHETTO@ --formato json)
# Chi ha tolto l'utente ha gia' le chiavi nuove nella sua fessura: nessun K-CTR-098.
kzero_cassaforte(cassaforte_dopo_il_cambio_delle_chiavi_chi_ha_tolto TITOLARE USCITA 0 FORMATO testo ${DOPO_IL_CAMBIO}
                 CONTIENE "Cassaforte aperta dall'utente TITOLARE" NON_CONTIENE "Avviso K-CTR-098" ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_password_cambiata TITOLARE USCITA 2 FORMATO testo ERRORE K-ERR-022
                 PREPARA password --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
                 PREPARA_INGRESSO "${PW_TITOLARE}" "la mia password nuova e lunga"
                 ARGOMENTI controlla @PACCHETTO@)
kzero_prova(cassaforte_password_nuova_apre BASE ${KZERO_CASSAFORTE} USCITA 0 FORMATO testo INGRESSO "la mia password nuova e lunga"
            PREPARA password --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso
            PREPARA_INGRESSO "${PW_TITOLARE}" "la mia password nuova e lunga"
            ARGOMENTI controlla @PACCHETTO@ --utente TITOLARE --password-da-ingresso)
kzero_cassaforte(cassaforte_password_per_un_altro_oltre_i_permessi UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 INGRESSO_IN_PIU "una password nuova e lunga"
                 ARGOMENTI password --scrivi @PACCHETTO@ --per-utente SALUTE)
kzero_prova(cassaforte_password_per_un_altro BASE ${KZERO_CASSAFORTE} USCITA 0 FORMATO testo INGRESSO "${PW_TITOLARE}" "una password nuova e lunga"
            CONTIENE "password nuova per l'utente SALUTE"
                     "Avviso K-CTR-100: La password nuova dell'utente SALUTE l'ha scritta l'utente TITOLARE: SALUTE la cambi al primo uso (kzero password), cosi' la conosce solo chi la usa."
            ARGOMENTI password --scrivi @PACCHETTO@ --utente TITOLARE --per-utente SALUTE --password-da-ingresso)
kzero_prova(cassaforte_password_per_se BASE ${KZERO_CASSAFORTE} USCITA 0 FORMATO testo
            INGRESSO "${PW_TITOLARE}" "la mia password nuova e lunga"
            CONTIENE "password cambiata dall'utente TITOLARE" NON_CONTIENE "Avviso K-CTR-100" "Avviso K-CTR-098"
            ARGOMENTI password --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso)

# Conservazione: passata, ogni apertura lo ricorda (orologio del PC).
kzero_cassaforte(cassaforte_conservazione_passata TITOLARE USCITA 0 FORMATO testo
                 PREPARA conservazione --scrivi @PACCHETTO@ --utente TITOLARE --conservazione 2020-01-01 --password-da-ingresso
                 PREPARA_INGRESSO "${PW_TITOLARE}"
                 CONTIENE "Avviso K-CTR-097: La data di conservazione dei dati personali e particolari della cassaforte (2020-01-01) e' passata"
                          "(data passata)"
                 ARGOMENTI controlla @PACCHETTO@)
kzero_cassaforte(cassaforte_conservazione_passata_giornata UFFICIO USCITA 0 FORMATO testo
                 PREPARA conservazione --scrivi @PACCHETTO@ --utente TITOLARE --conservazione 2020-01-01 --password-da-ingresso
                 PREPARA_INGRESSO "${PW_TITOLARE}"
                 CONTIENE "Avviso K-CTR-097: La data di conservazione dei dati personali e particolari della cassaforte (2020-01-01) e' passata"
                 ARGOMENTI giornata @PACCHETTO@ --data 2026-10-22 --mezzo ALFA-03)
kzero_cassaforte(cassaforte_conservazione_senza_tutti_i_permessi UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 ARGOMENTI conservazione --scrivi @PACCHETTO@ --conservazione 2030-01-01)

# Uscita in chiaro e richiusura nella stessa cassaforte.
kzero_cassaforte(cassaforte_esporta TITOLARE USCITA 0 FORMATO testo
                 CONTIENE "Uscita in chiaro del pacchetto DEMO-2026" "correggerli, richiuderli (kzero richiudi"
                 ARGOMENTI esporta @PACCHETTO@ --scrivi @NUOVA@)
kzero_cassaforte(cassaforte_esporta_senza_tutti_i_permessi UFFICIO USCITA 2 FORMATO testo ERRORE K-ERR-023
                 ARGOMENTI esporta @PACCHETTO@ --scrivi @NUOVA@)
kzero_cassaforte(cassaforte_richiudi TITOLARE USCITA 0 FORMATO testo
                 PREPARA esporta @PACCHETTO@ --scrivi @NUOVA@ --utente TITOLARE --password-da-ingresso
                 PREPARA_INGRESSO "${PW_TITOLARE}"
                 CONTIENE "richiuso: dati sostituiti nella stessa cassaforte (chiusura numero 2)"
                          "Utenti: TITOLARE (dati personali e particolari), UFFICIO (dati personali), SALUTE (dati particolari)."
                 ARGOMENTI richiudi @NUOVA@ --scrivi @PACCHETTO@)
kzero_cassaforte(cassaforte_richiudi_altro_pacchetto TITOLARE USCITA 1 FORMATO testo ERRORE K-ERR-037
                 ARGOMENTI richiudi ${PROJECT_SOURCE_DIR}/esempi/demo-numeri --scrivi @PACCHETTO@)

# Cancellazione: prima le chiavi, poi i file; resoconto da conservare.
kzero_cassaforte(cassaforte_cancella TITOLARE USCITA 0 FORMATO testo VARIABILI
                 CONTIENE "cancellata il ORA (UTC) dall'utente TITOLARE" "Conteneva 248 valori personali e 37 particolari, di 3 utenti."
                          "restano, cifrate con le password di allora"
                 ARGOMENTI cancella --scrivi @PACCHETTO@)
kzero_cassaforte(cassaforte_cancella_json TITOLARE USCITA 0 FORMATO json SCHEMA cassaforte VARIABILI
                 CONTIENE "\"cassaforte\": null" "\"voci_registro\": 3"
                 ARGOMENTI cancella --scrivi @PACCHETTO@ --formato json)
kzero_cassaforte(cassaforte_cancella_senza_tutti_i_permessi SALUTE USCITA 2 FORMATO testo ERRORE K-ERR-023
                 ARGOMENTI cancella --scrivi @PACCHETTO@)
kzero_prova(cassaforte_dopo_la_cancellazione BASE ${KZERO_CASSAFORTE} USCITA 1 FORMATO testo RESOCONTO
            PREPARA cancella --scrivi @PACCHETTO@ --utente TITOLARE --password-da-ingresso PREPARA_INGRESSO "${PW_TITOLARE}"
            PROBLEMI "K-CTR-091|pacchetto.json|/cassaforte" ARGOMENTI controlla @PACCHETTO@)
# Dati personali in chiaro senza "dati_inventati": avviso a ogni lettura.
kzero_prova(dati_in_chiaro_senza_dati_inventati BASE ${KZERO_DEMO} USCITA 0 FORMATO testo
            MODIFICA TOGLI pacchetto.json /dati_inventati
            CONTIENE "Avviso K-CTR-096: Il pacchetto contiene 262 valori personali e 43 particolari in chiaro"
            ARGOMENTI controlla @PACCHETTO@)

# K-012: i committenti privati del demo con la cassaforte vera e tre utenti (TIT tutti i permessi, UFF solo i dati personali,
# SAL solo i particolari). Il nome non si perde mai (supervisore): chi ha i permessi lo vede sempre, gli altri vedono il codice.
# CP-01 noleggia per un matrimonio (sabato 2027-07-10, luoghi normali): il nome e' personale. CP-02 noleggia per andare al
# centro diurno (mercoledi' 2027-07-07, luogo sensibile): il nome e' legato, solo con tutti e due i permessi.
set(PW_K012_TIT "titolare delle prove dei servizi")
set(PW_K012_UFF "ufficio delle prove dei servizi")
set(PW_K012_SAL "salute delle prove dei servizi")
set(DEMO_CHIUSO_K012 ${CMAKE_CURRENT_BINARY_DIR}/demo-chiuso-k012)
add_test(NAME cassaforte.k012_chiudi_demo
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DORIGINE=${KZERO_DEMO} -DDESTINAZIONE=${DEMO_CHIUSO_K012}
                 -DPW_TIT=${PW_K012_TIT} -DPW_UFF=${PW_K012_UFF} -DPW_SAL=${PW_K012_SAL}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/chiudi_k011.cmake)
set_tests_properties(cassaforte.k012_chiudi_demo PROPERTIES FIXTURES_SETUP demo_chiuso_k012 LABELS "programma;sicurezza")
# K-044: i limiti dei luoghi privati con la cassaforte vera (esporta, una modifica, richiudi).
add_test(NAME cassaforte.limiti_dei_luoghi_privati
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCHIUSO=${DEMO_CHIUSO_K012} -DLAVORO=${CMAKE_CURRENT_BINARY_DIR}/k044-cassaforte
                 -DPW=${PW_K012_TIT} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/limiti_cassaforte.cmake)
set_tests_properties(cassaforte.limiti_dei_luoghi_privati PROPERTIES FIXTURES_REQUIRED demo_chiuso_k012 LABELS "programma;sicurezza")
function(kzero_k012_chiuso nome password)
  kzero_prova(${nome} BASE ${DEMO_CHIUSO_K012} INGRESSO "${password}" ${ARGN})
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED demo_chiuso_k012 LABELS "programma;sicurezza")
endfunction()
set(K012_TIT --utente TIT --password-da-ingresso --includi-dati-personali --includi-dati-particolari)
kzero_k012_chiuso(k012_tit_matrimonio "${PW_K012_TIT}" USCITA 0 FORMATO testo
                  CONTIENE "Cassaforte aperta dall'utente TIT (dati personali e particolari)"
                           "servizi S-MATRIMONIO (tipo ncc, contratto CT-MATRIMONIO, committente CP-01 \"Galli Marta\")"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-10 ${K012_TIT})
kzero_k012_chiuso(k012_tit_privato_al_centro "${PW_K012_TIT}" USCITA 0 FORMATO testo
                  CONTIENE "servizi S-PRIVATO (tipo ncc, contratto CT-PRIVATO, committente CP-02 \"Ferri Bruno\")"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 ${K012_TIT})
kzero_k012_chiuso(k012_tit_privato_al_centro_json "${PW_K012_TIT}" USCITA 0 FORMATO json SCHEMA giornata
                  CONTIENE "\"nome_committente\": \"Ferri Bruno\""
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 ${K012_TIT} --formato json)
kzero_k012_chiuso(k012_uff_matrimonio "${PW_K012_UFF}" USCITA 0 FORMATO testo
                  CONTIENE "Cassaforte aperta dall'utente UFF (dati personali)"
                           "servizi S-MATRIMONIO (tipo riservato, contratto CT-MATRIMONIO, committente CP-01 \"Galli Marta\")"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-10 --utente UFF --password-da-ingresso --includi-dati-personali)
kzero_k012_chiuso(k012_uff_privato_al_centro "${PW_K012_UFF}" USCITA 0 FORMATO testo
                  CONTIENE "servizi S-PRIVATO (tipo riservato, contratto CT-PRIVATO, committente CP-02)"
                  NON_CONTIENE "Ferri Bruno" "tipo ncc"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --utente UFF --password-da-ingresso --includi-dati-personali)
kzero_k012_chiuso(k012_uff_privato_al_centro_json "${PW_K012_UFF}" USCITA 0 FORMATO json SCHEMA giornata
                  CONTIENE "\"nome_committente\": \"CP-02\""
                  NON_CONTIENE "Ferri Bruno"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --utente UFF --password-da-ingresso --includi-dati-personali
                            --formato json)
kzero_k012_chiuso(k012_sal_matrimonio "${PW_K012_SAL}" USCITA 0 FORMATO testo
                  CONTIENE "Cassaforte aperta dall'utente SAL (dati particolari)"
                           "servizi S-MATRIMONIO (tipo ncc, contratto CT-MATRIMONIO, committente CP-01)"
                  NON_CONTIENE "Galli Marta" "Ferri Bruno"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-10 --utente SAL --password-da-ingresso --includi-dati-particolari)
kzero_k012_chiuso(k012_sal_privato_al_centro "${PW_K012_SAL}" USCITA 0 FORMATO testo
                  CONTIENE "servizi S-PRIVATO (tipo ncc, contratto CT-PRIVATO, committente CP-02)"
                  NON_CONTIENE "Galli Marta" "Ferri Bruno"
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --utente SAL --password-da-ingresso --includi-dati-particolari)
# Oltre i permessi e' un errore (K-ERR-023), mai un'uscita filtrata in silenzio.
kzero_k012_chiuso(k012_uff_senza_permesso "${PW_K012_UFF}" USCITA 2 FORMATO testo ERRORE K-ERR-023
                  ARGOMENTI giornata @PACCHETTO@ --data 2027-07-07 --utente UFF --password-da-ingresso --includi-dati-particolari)
kzero_k012_chiuso(k012_cassaforte_conti "${PW_K012_TIT}" USCITA 0 FORMATO testo
                  CONTIENE "Valori: 262 personali e 43 particolari (mai mostrati qui)."
                  NON_CONTIENE "Galli Marta" "Ferri Bruno"
                  ARGOMENTI cassaforte @PACCHETTO@ --utente TIT --password-da-ingresso)
# La dimostrazione (il demo in chiaro, dati inventati) con gli stessi parametri: il nome del privato legato solo con tutti e due.
kzero_prova(dimostrazione_committenti_privati USCITA 0 FORMATO testo
            CONTIENE "contratto CT-MATRIMONIO (committente CP-01 \"Galli Marta\")" "contratto CT-PRIVATO (committente CP-02 \"Ferri Bruno\")"
                     "contratto CT-SCU (committente CVA \"Consorzio Valle Alta (inventato)\")"
            ARGOMENTI dimostrazione --includi-dati-personali --includi-dati-particolari)
kzero_prova(dimostrazione_committenti_privati_personali USCITA 0 FORMATO testo
            CONTIENE "contratto CT-MATRIMONIO (committente CP-01 \"Galli Marta\")" "contratto CT-PRIVATO (committente CP-02)"
            NON_CONTIENE "Ferri Bruno"
            ARGOMENTI dimostrazione --includi-dati-personali)
kzero_prova(dimostrazione_committenti_privati_base USCITA 0 FORMATO json SCHEMA dimostrazione
            CONTIENE "\"nome_committente\": \"CP-01\"" "\"nome_committente\": \"CP-02\""
                     "\"nome_committente\": \"Consorzio Valle Alta (inventato)\""
            NON_CONTIENE "Galli Marta" "Ferri Bruno"
            ARGOMENTI dimostrazione --formato json)

# K-011 aggiunta 2: il pacchetto di prova degli orari chiuso nella cassaforte vera con tre utenti (TIT tutti i permessi,
# UFF solo i dati personali, SAL solo i particolari); kzero controlla, giornata e ore per ciascuno: mai un errore interno
# (prima: K-ERR-009 per chi aveva solo i dati particolari) e niente fuori dai suoi permessi.
set(PW_K011_TIT "titolare delle prove degli orari")
set(PW_K011_UFF "ufficio delle prove degli orari")
set(PW_K011_SAL "salute delle prove degli orari")
set(K011_CHIUSO ${CMAKE_CURRENT_BINARY_DIR}/k011-chiuso)
add_test(NAME cassaforte.k011_chiudi
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DORIGINE=${ORE_K011} -DDESTINAZIONE=${K011_CHIUSO}
                 -DPW_TIT=${PW_K011_TIT} -DPW_UFF=${PW_K011_UFF} -DPW_SAL=${PW_K011_SAL}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/chiudi_k011.cmake)
set_tests_properties(cassaforte.k011_chiudi PROPERTIES FIXTURES_SETUP k011_chiuso LABELS "programma;sicurezza")
# Dati che ognuno non deve vedere: SAL (solo particolari) mai nomi, motivi e chi; UFF (solo personali) mai i tipi di servizio
# e le esigenze.
set(K011_PERSONALI "Dichiarazione Prova" "Forzatura Prova" "Ufficio turni Alfa" "servizio scolastico speciale" "Il percorso vero")
# La dichiarazione (K-011 aggiunta 2) e' un dato particolare; il suo motivo, personale, solo con tutti e due i permessi.
set(K011_PARTICOLARI "servizio disabili" "tipo disabili" "scelta per il tipo di servizio" "tipo scolastico" "dichiarazione dell'azienda"
    "servizio scolastico speciale" "K-CTR-131")
function(kzero_k011_chiuso nome utente password)
  kzero_prova(${nome} BASE ${K011_CHIUSO} INGRESSO "${password}" ${ARGN})
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k011_chiuso LABELS "programma;sicurezza")
endfunction()
kzero_k011_chiuso(k011_chiuso_tit_controlla TIT "${PW_K011_TIT}" USCITA 1 FORMATO testo RESOCONTO
                  CONTIENE "Cassaforte aperta dall'utente TIT (dati personali e particolari)"
                           "11 errori (11 del piano degli orari), 186 avvisi."
                  ARGOMENTI controlla @PACCHETTO@ --utente TIT --password-da-ingresso --includi-dati-personali --includi-dati-particolari)
kzero_k011_chiuso(k011_chiuso_tit_giornata TIT "${PW_K011_TIT}" USCITA 0 FORMATO testo
                  CONTIENE "dichiarazione dell'azienda (motivo: \"Il centro diurno del giovedi' e' per l'azienda un servizio scolastico speciale"
                           "C-DIS-LUNGA-1"
                  ARGOMENTI giornata @PACCHETTO@ --data 2026-11-26 --utente TIT --password-da-ingresso --includi-dati-personali
                            --includi-dati-particolari)
kzero_k011_chiuso(k011_chiuso_tit_ore TIT "${PW_K011_TIT}" USCITA 0 FORMATO testo
                  CONTIENE "Persona P-DICHIARA (Dichiarazione Prova)" "Avviso K-CTR-131"
                  ARGOMENTI ore @PACCHETTO@ --data 2026-11-26 --persona P-DICHIARA --utente TIT --password-da-ingresso
                            --includi-dati-personali --includi-dati-particolari)
kzero_k011_chiuso(k011_chiuso_uff_controlla UFF "${PW_K011_UFF}" USCITA 0 FORMATO testo RESOCONTO
                  CONTIENE "Cassaforte aperta dall'utente UFF (dati personali)"
                  NON_CONTIENE ${K011_PARTICOLARI} "K-ERR-009"
                  ARGOMENTI controlla @PACCHETTO@ --utente UFF --password-da-ingresso --includi-dati-personali)
kzero_k011_chiuso(k011_chiuso_uff_giornata UFF "${PW_K011_UFF}" USCITA 0 FORMATO testo
                  CONTIENE "Cassaforte aperta dall'utente UFF (dati personali)" "C-DIS-LUNGA-1"
                  NON_CONTIENE ${K011_PARTICOLARI}
                  ARGOMENTI giornata @PACCHETTO@ --data 2026-11-26 --utente UFF --password-da-ingresso --includi-dati-personali)
kzero_k011_chiuso(k011_chiuso_uff_ore UFF "${PW_K011_UFF}" USCITA 0 FORMATO testo
                  CONTIENE "Persona P-DICHIARA (Dichiarazione Prova)" "Leggi, lavoro e rientri: non verificati"
                  NON_CONTIENE ${K011_PARTICOLARI}
                  ARGOMENTI ore @PACCHETTO@ --data 2026-11-26 --persona P-DICHIARA --utente UFF --password-da-ingresso
                            --includi-dati-personali)
kzero_k011_chiuso(k011_chiuso_sal_controlla SAL "${PW_K011_SAL}" USCITA 0 FORMATO testo RESOCONTO
                  CONTIENE "Cassaforte aperta dall'utente SAL (dati particolari)"
                           "Avviso K-CTR-129 (aziende.json, /aziende/0/modo_corse/corse/0/forzatura): Forzatura dell'azienda ALFA"
                           "Motivo: riservato; scritta da riservato il 2026-10-28. Vale fino al 2027-06-30."
                  NON_CONTIENE ${K011_PERSONALI} "K-ERR-009"
                  ARGOMENTI controlla @PACCHETTO@ --utente SAL --password-da-ingresso --includi-dati-particolari)
kzero_k011_chiuso(k011_chiuso_sal_giornata SAL "${PW_K011_SAL}" USCITA 0 FORMATO testo
                  CONTIENE "Cassaforte aperta dall'utente SAL (dati particolari)" "C-DIS-LUNGA-1"
                           "dichiarazione dell'azienda (motivo: riservato; scritta da riservato il 2026-10-28)"
                  NON_CONTIENE ${K011_PERSONALI}
                  ARGOMENTI giornata @PACCHETTO@ --data 2026-11-26 --utente SAL --password-da-ingresso --includi-dati-particolari)
kzero_k011_chiuso(k011_chiuso_sal_ore SAL "${PW_K011_SAL}" USCITA 0 FORMATO testo
                  CONTIENE "Persona P-DICHIARA, azienda ALFA" "Leggi, lavoro e rientri: non verificati"
                  NON_CONTIENE ${K011_PERSONALI}
                  ARGOMENTI ore @PACCHETTO@ --data 2026-11-26 --persona P-DICHIARA --utente SAL --password-da-ingresso
                            --includi-dati-particolari)

# --- Accesso ai luoghi (K-044): i limiti dei luoghi e il mezzo della scheda che non passa (K-CTR-250) ------------------------------
# I dati: tests/programma/prepara_k044.cmake, che scrive i limiti come li scrive una persona (esporta, modifica, richiudi). K-CTR-250 e' comune:
# lo vede ogni utente, il nome della casa di una persona legata solo chi apre i dati personali e i particolari. Dati inventati.
set(KZERO_K044 ${CMAKE_CURRENT_BINARY_DIR}/k044)
set(PW_K044_SALUTE "una terza frase lunga per chi vede solo i dati particolari")
add_test(NAME accesso_luoghi.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DCREA=$<TARGET_FILE:crea_xlsx> -DK034=${KZERO_K034}
                 -DACCESSO=${CMAKE_CURRENT_SOURCE_DIR}/esempi/k044-accesso -DUSCITA=${KZERO_K044}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k044.cmake)
set_tests_properties(accesso_luoghi.prepara PROPERTIES FIXTURES_SETUP k044 FIXTURES_REQUIRED k034 LABELS programma)
function(kzero_k044 nome base)
  cmake_parse_arguments(E "" "UTENTE;PW" "ARGOMENTI;RIGHE" ${ARGN})
  if(NOT E_UTENTE)
    set(E_UTENTE TITOLARE)
    set(E_PW "${PW_K028}")
  endif()
  kzero_prova(${nome} BASE ${KZERO_K044}/${base} INGRESSO "${E_PW}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente ${E_UTENTE} --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED "k044;k034")
endfunction()
set(K044_CASA "): divieto per la categoria M2 (niente spazio per girarsi). Serve un mezzo adatto, o un punto di salita diverso (kzero assegna-punto o kzero punto-persona). Mezzi dell'azienda che passano: ALFA-04 (i posti, la pedana e i turni non sono guardati).")
# Le case: il minibus non passa da PAP-341 (la casa di una persona delle schede utente) e da PAP-343 (di nessuno), con lo stesso consiglio; l'auto
# di SCH-4000931-1 passa. Mai le note o l'indirizzo. Sabotaggi presi: i limiti dei luoghi privati ignorati; il consiglio solo per le case delle
# schede utente; la nota nel testo.
kzero_k044(accesso_case casi USCITA 0 FORMATO testo
           CONTIENE "Scheda SCH-4001201-1 (versione 1): il mezzo ALFA-01 (AA 101 AA) non passa nel luogo PAP-341 (Casa Inventata Uno), in 175 giorni"
                    "Scheda SCH-4001201-1 (versione 1): il mezzo ALFA-01 (AA 101 AA) non passa nel luogo PAP-343 (Casa Inventata Due), in 175 giorni"
                    "${K044_CASA}"
           NON_CONTIENE "Scheda SCH-4000931-1 (versione 1): il mezzo" "Scheda SCH-4000931-1 (versione 1): non si sa" "Cortile chiuso" "Salita ghiacciata"
                        "Cantiere (inventato)" "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali --includi-dati-particolari)
# D1 (prova 2): chi apre solo i dati personali, o solo i particolari, vede lo stesso avviso, senza il nome della casa della persona legata, anche
# chiedendo i dati che puo' vedere; K-CTR-250 mai tra i non verificati. Sabotaggi presi: l'avviso nascosto; il nome della casa con una classe sola.
kzero_k044(accesso_solo_personali casi UTENTE PERSONALI PW "${PW_K031_PERSONALI}" USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-250 (schede_servizi.json, /schede/17/versioni/0): Scheda SCH-4001201-1 (versione 1): il mezzo ALFA-01 (AA 101 AA) non passa nel luogo PAP-341, in 175 giorni"
                    "${K044_CASA}"
           NON_CONTIENE "Casa Inventata Uno" "Cortile chiuso" "K-CTR-250)" "K-CTR-250," "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-personali)
kzero_k044(accesso_solo_particolari casi UTENTE SALUTE PW "${PW_K044_SALUTE}" USCITA 0 FORMATO testo
           CONTIENE "Avviso K-CTR-250 (schede_servizi.json, /schede/17/versioni/0): Scheda SCH-4001201-1 (versione 1): il mezzo ALFA-01 (AA 101 AA) non passa nel luogo PAP-341, in 175 giorni"
                    "${K044_CASA}"
           NON_CONTIENE "Casa Inventata Uno" "Cortile chiuso" "K-CTR-250)" "K-CTR-250," "Errore"
           ARGOMENTI controlla @PACCHETTO@ --includi-dati-particolari)
# Chi puo' aprire tutto ma non lo chiede: il nome della casa solo con --includi-dati-personali e --includi-dati-particolari insieme. Sabotaggi
# presi: il nome del luogo sempre mostrato; mostrato con i soli particolari; il legame della casa ignorato (basta --includi-dati-personali).
foreach(opzione nessuna personali particolari)
  set(opzioni "")
  if(NOT opzione STREQUAL "nessuna")
    set(opzioni --includi-dati-${opzione})
  endif()
  kzero_k044(accesso_nome_della_casa_${opzione} casi USCITA 0 FORMATO testo
             CONTIENE "il mezzo ALFA-01 (AA 101 AA) non passa nel luogo PAP-341, in 175 giorni"
             NON_CONTIENE "Casa Inventata Uno" "Cortile chiuso" "Errore"
             ARGOMENTI controlla @PACCHETTO@ ${opzioni})
endforeach()
# Estate e inverno, attraverso il raggruppamento finale di kzero controlla: due gruppi per F-LAGOBELLO (sempre l'altezza, dal 15/11 al 15/04 anche il
# divieto) e per F-VALFONDA-PIAZZA (3,1 m sempre, 3 m d'inverno, ognuna con la sua causa); le date precise di maggio 2027. Sabotaggi presi: i due
# gruppi riuniti; il periodo che vale tutto l'anno; 15/11 -> 15/04 vuoto; la misura piu' alta invece della piu' bassa.
kzero_k044(accesso_periodi casi USCITA 0 FORMATO testo
           CONTIENE "ALFA-01 (AA 101 AA) non passa nel luogo F-LAGOBELLO (Lagobello, Lago), in 79 giorni tra il 2026-09-21 e il 2027-06-11"
                    "): altezza massima 2,6 m, il mezzo e' alto 2,7 m (altezza limitata). Serve un mezzo adatto."
                    "ALFA-01 (AA 101 AA) non passa nel luogo F-LAGOBELLO (Lagobello, Lago), in 91 giorni tra il 2026-11-16 e il 2027-04-15"
                    " divieto per la categoria M2 (strada sterrata o ripida). Serve un mezzo adatto."
                    "nel luogo F-VALFONDA-PIAZZA (Valfonda, Piazza Grande), in 84 giorni tra il 2026-09-14 e il 2027-06-11"
                    "): altezza massima 3,1 m, il mezzo e' alto 3,2 m (altezza limitata)."
                    "nel luogo F-VALFONDA-PIAZZA (Valfonda, Piazza Grande), in 91 giorni tra il 2026-11-16 e il 2027-04-15"
                    "): altezza massima 3 m, il mezzo e' alto 3,2 m (strada dissestata, impraticabile o pericolosa)."
                    "Scheda SCH-4000913-1 (versione 1): il mezzo ALFA-01 (AA 101 AA) non passa nel luogo F-CASTELROVO-ALTO (Castelrovo, Alto), in 10 giorni (dal 2027-05-03 al 2027-05-07, dal 2027-05-10 al 2027-05-14): divieto per la categoria M2 (altro)."
           NON_CONTIENE "Errore"
           ARGOMENTI controlla @PACCHETTO@)
# Un divieto M2 vale anche per i mezzi M3 (regola del supervisore), nell'avviso e tra i mezzi che passano; con i divieti M2 e M3 insieme un M3 ha una
# riga sola; un divieto M3 non vale per un M2, un divieto M1 ne' per un M2 ne' per un M3. Sabotaggi presi: la regola tolta (SCH-4000917-1 senza
# avviso, ALFA-05 tra i mezzi che passano); due righe per l'M3; il divieto M1 valido per i mezzi piu' grandi; il divieto M3 valido per un M2.
kzero_k044(accesso_categorie categorie USCITA 0 FORMATO testo
           CONTIENE "Scheda SCH-4000917-1 (versione 1): il mezzo ALFA-05 (AA 105 AA) non passa nel luogo F-VALFONDA-PIAZZA (Valfonda, Piazza Grande), in 175 giorni"
                    "): divieto per la categoria M2, che vale anche per i mezzi piu' grandi, M3 (strada stretta). Serve un mezzo adatto. Mezzi dell'azienda che passano: ALFA-04 (i posti, la pedana e i turni non sono guardati)."
                    "Scheda SCH-4000918-1 (versione 1): il mezzo ALFA-05 (AA 105 AA) non passa nel luogo F-LAGOBELLO (Lagobello, Lago), in 170 giorni"
                    "): divieto per le categorie M2 e M3 (strada stretta"
                    "Scheda SCH-4000912-1 (versione 1): il mezzo ALFA-01 (AA 101 AA) non passa nel luogo F-LAGOBELLO (Lagobello, Lago), in 170 giorni"
                    "): divieto per la categoria M2 (niente spazio per girarsi). Serve un mezzo adatto. Mezzi dell'azienda che passano: ALFA-04 (i posti, la pedana e i turni non sono guardati)."
           NON_CONTIENE "divieto per la categoria M3" "divieto per la categoria M1" "nel luogo F-PRADELLO" "nel luogo F-CASTELROVO" "passano: ALFA-05" "Errore"
           ARGOMENTI controlla @PACCHETTO@)
# La misura che manca sul mezzo ("non verificabile") e le scelte sui giri: ALFA-05 (M3) sul 3o giro di SCH-4000911-1 non passa da F-PRADELLO, e nei
# giorni della scelta soltanto; la scelta senza mezzo sul 2o giro di SCH-4000915-1: nessun avviso per F-PRADELLO e F-MONTEBRINO, che ha solo quel
# giro (sulla SCH-4000911-1 F-MONTEBRINO c'e'). Sabotaggi presi: il mezzo senza la misura che passa; la scelta ignorata, o applicata a tutti i giri; la
# scelta senza mezzo controllata con il mezzo della scheda.
kzero_k044(accesso_misura_e_scelte casi USCITA 0 FORMATO testo
           CONTIENE "Scheda SCH-4000911-1 (versione 1): non si sa se il mezzo ALFA-17 (AA 117 AA) passa nel luogo F-CASTELROVO (Castelrovo, Bivio), in 175 giorni"
                    "): altezza massima 2,5 m (altezza limitata), l'altezza del mezzo non e' scritta: non verificabile. Scrivere la misura in mezzi.json, oppure un mezzo adatto. Nessun mezzo dell'azienda con le misure scritte passa."
                    "Scheda SCH-4000911-1 (versione 1): il mezzo ALFA-05 (AA 105 AA), scelto per il giro, non passa nel luogo F-PRADELLO (Pradello, Piazza), in 160 giorni tra il 2026-10-05 e il 2027-06-11"
                    "): divieto per la categoria M3 (strada stretta). Serve un mezzo adatto. Mezzi dell'azienda che passano: ALFA-17, ALFA-01, ALFA-02, ALFA-07, ALFA-06 e altri 2 (i posti, la pedana e i turni non sono guardati)."
                    "Scheda SCH-4000911-1 (versione 1): non si sa se il mezzo ALFA-17 (AA 117 AA) passa nel luogo F-MONTEBRINO"
                    "Scheda SCH-4000915-1 (versione 1): non si sa se il mezzo ALFA-03 (AA 103 AA) passa nel luogo F-CASTELROVO"
           NON_CONTIENE "ALFA-05 (AA 105 AA), scelto per il giro, non passa nel luogo F-LAGOBELLO"
                        "ALFA-05 (AA 105 AA), scelto per il giro, non passa nel luogo F-CASTELROVO"
                        "Scheda SCH-4000915-1 (versione 1): non si sa se il mezzo ALFA-03 (AA 103 AA) passa nel luogo F-MONTEBRINO" "Errore"
           ARGOMENTI controlla @PACCHETTO@)
kzero_k044(accesso_json casi USCITA 0 FORMATO json SCHEMA controlla
           PROBLEMI "K-CTR-250|schede_servizi.json|/schede/17/versioni/0" "K-CTR-250|schede_servizi.json|/schede/6/versioni/0"
           ARGOMENTI controlla @PACCHETTO@ --formato json)
# K-CTR-250 solo in kzero controlla: sullo stesso pacchetto, per la scheda con l'avviso (SCH-4001201-1, mezzo ALFA-01), mai in posti-liberi,
# limite-posti, scelta-giro, riepilogo-scheda e in una scrittura della ditta (SD-000001, la sua copia). Sabotaggio preso: K-CTR-250 dentro
# check_seats.
kzero_k044(accesso_non_in_posti_liberi casi USCITA 0 FORMATO testo
           CONTIENE "Scheda SCH-4001201-1 (4001201/1, Andata Mattino), versione 1"
           NON_CONTIENE "K-CTR-250" "non passa nel luogo" "Errore"
           ARGOMENTI posti-liberi @PACCHETTO@ --dal 2026-09-14 --al 2026-09-18)
kzero_k044(accesso_non_in_limite_posti casi USCITA 0 FORMATO testo
           RIGHE "posti: 10"
           CONTIENE "Anteprima"
           NON_CONTIENE "K-CTR-250" "non passa nel luogo" "Errore"
           ARGOMENTI limite-posti @PACCHETTO@ --mezzo ALFA-01 --dal 2026-09-14 ${K028_RIF})
kzero_k044(accesso_non_in_scelta_giro casi USCITA 0 FORMATO testo
           RIGHE "strada: salgono_tutti"
           CONTIENE "Anteprima"
           NON_CONTIENE "K-CTR-250" "non passa nel luogo" "Errore"
           ARGOMENTI scelta-giro @PACCHETTO@ --scheda SCH-4001201-1 --giro 1 --dal 2026-09-14 ${K028_RIF})
kzero_k044(accesso_non_in_riepilogo casi USCITA 0 FORMATO testo
           CONTIENE "Scheda SCH-4001201-1 (del committente, Nr 4001201/1)"
           NON_CONTIENE "K-CTR-250" "non passa nel luogo" "Errore"
           ARGOMENTI riepilogo-scheda @PACCHETTO@ --scheda SCH-4001201-1 --dal 2026-09-14 --al 2026-09-18)
kzero_k044(accesso_non_nelle_scritture_della_ditta ditta_mandata USCITA 0 FORMATO testo
           CONTIENE "Scheda della ditta SD-000001, versione 1: da mandata a accettata."
           NON_CONTIENE "K-CTR-250" "non passa nel luogo" "Errore"
           ARGOMENTI stato-scheda-ditta @PACCHETTO@ --scheda SD-000001 --stato accettata --dal 2026-09-14 ${K028_RIF})

# --- Documentazione e architettura --------------------------------------------------
add_test(NAME documentazione.errori_e_schemi
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DSORGENTI=${PROJECT_SOURCE_DIR}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/documentazione.cmake)
set_tests_properties(documentazione.errori_e_schemi PROPERTIES LABELS documentazione)
add_test(NAME architettura.nucleo_senza_stampa
         COMMAND ${CMAKE_COMMAND} -DSORGENTI=${PROJECT_SOURCE_DIR}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/architettura.cmake)
set_tests_properties(architettura.nucleo_senza_stampa PROPERTIES LABELS architettura)

# --- Sicurezza (K-009): niente rete -----------------------------------------------------------------------------
# Il programma compilato non importa funzioni di rete (Linux: simboli ELF) e nessun sorgente include intestazioni o
# librerie di rete. Vedi docs/sicurezza.md.
add_test(NAME sicurezza.niente_rete_nei_sorgenti
         COMMAND ${CMAKE_COMMAND} -DMODO=sorgenti -DSORGENTI=${PROJECT_SOURCE_DIR}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/rete.cmake)
set_tests_properties(sicurezza.niente_rete_nei_sorgenti PROPERTIES LABELS sicurezza)
# Sul programma vero: con i sanitizer il programma contiene anche le loro librerie, che intercettano le funzioni di
# rete del sistema (e si collegano a libresolv) senza che K-Zero le usi.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_NM AND CMAKE_OBJDUMP AND NOT KZERO_SANITIZER AND NOT KZERO_FUZZ)
  add_test(NAME sicurezza.niente_rete_nel_programma
           COMMAND ${CMAKE_COMMAND} -DMODO=programma -DKZERO=$<TARGET_FILE:kzero> -DNM=${CMAKE_NM} -DOBJDUMP=${CMAKE_OBJDUMP}
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/rete.cmake)
  set_tests_properties(sicurezza.niente_rete_nel_programma PROPERTIES LABELS sicurezza)
endif()

# Protezioni del compilatore nella versione di rilascio per Linux (DECISIONI.md).
if(KZERO_PROTEZIONI_ATTIVE AND CMAKE_READELF AND CMAKE_NM)
  add_test(NAME sicurezza.protezioni_del_compilatore
           COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DREADELF=${CMAKE_READELF} -DNM=${CMAKE_NM}
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/protezioni.cmake)
  set_tests_properties(sicurezza.protezioni_del_compilatore PROPERTIES LABELS sicurezza)
endif()

# Elenco dei componenti esterni (docs/componenti.cdx.json, CycloneDX): coincide con le versioni e le impronte fissate in
# CMakeLists.txt e in tests/strumenti/check-jsonschema.txt.
add_test(NAME sicurezza.elenco_dei_componenti
         COMMAND ${CMAKE_COMMAND} -DSORGENTI=${PROJECT_SOURCE_DIR} -DVERSIONE=${PROJECT_VERSION}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/componenti.cmake)
set_tests_properties(sicurezza.elenco_dei_componenti PROPERTIES LABELS sicurezza)

# --- Deposito pubblico (K-015): nessun dato vero nel deposito (CLAUDE.md, Confini) --------------------------------------
# Una rete, non la difesa (docs/sicurezza.md): nei file del deposito nessuno dei quattro nomi (il controllo ne conosce solo
# le impronte SHA-256) e, fuori da tests/ ed esempi/, nessun file di dati ne' manifesto di un pacchetto. Lo stesso
# strumento controlla nel controllo GitHub i messaggi dei commit e il titolo delle proposte
# (tests/strumenti/controlla_proposta.sh). La prova del controllo usa una lista finta di nomi inventati.
add_library(kzero_deposito STATIC strumenti/deposito.cpp)
target_include_directories(kzero_deposito PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(kzero_deposito PUBLIC kzero_sodium kzero_utf8proc)
target_compile_options(kzero_deposito PRIVATE ${KZERO_WARNINGS})
add_executable(controlla_deposito strumenti/controlla_deposito.cpp)
target_link_libraries(controlla_deposito PRIVATE kzero_deposito)
target_compile_options(controlla_deposito PRIVATE ${KZERO_WARNINGS})
add_test(NAME deposito.nomi_e_file
         COMMAND controlla_deposito --cartella ${PROJECT_SOURCE_DIR} --escludi ${CMAKE_BINARY_DIR})
set_tests_properties(deposito.nomi_e_file PROPERTIES LABELS deposito)
add_executable(test_deposito test_deposito.cpp)
target_link_libraries(test_deposito PRIVATE kzero_deposito GTest::gtest_main)
target_compile_options(test_deposito PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(test_deposito PRIVATE KZERO_SORGENTI="${PROJECT_SOURCE_DIR}")
gtest_discover_tests(test_deposito PROPERTIES LABELS deposito)

# --- Fuzzing (K-009): prove con dati casuali e deformati (tests/fuzz, docs/sicurezza.md) -------------------------
# I bersagli stanno in una libreria comune: libFuzzer li usa per cercare guasti (KZERO_FUZZ=ON, clang), rigioca_fuzz
# per ripetere nelle prove normali ogni guasto gia' trovato (tests/fuzz/casi/<bersaglio>/<caso>) e i file del demo.
add_library(kzero_bersagli_fuzz STATIC fuzz/bersagli.cpp)
target_link_libraries(kzero_bersagli_fuzz PUBLIC kzero_api)
target_compile_options(kzero_bersagli_fuzz PRIVATE ${KZERO_WARNINGS})
target_compile_definitions(kzero_bersagli_fuzz PRIVATE KZERO_SORGENTI="${PROJECT_SOURCE_DIR}")   # semi della cassaforte
add_executable(rigioca_fuzz fuzz/rigioca_fuzz.cpp)
target_link_libraries(rigioca_fuzz PRIVATE kzero_bersagli_fuzz)
target_compile_options(rigioca_fuzz PRIVATE ${KZERO_WARNINGS})
add_test(NAME fuzz.semi COMMAND rigioca_fuzz --semi)
set_tests_properties(fuzz.semi PROPERTIES LABELS fuzz)
file(GLOB casi_fuzz LIST_DIRECTORIES true CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/casi/*)
foreach(cartella IN LISTS casi_fuzz)
  if(IS_DIRECTORY ${cartella})
    get_filename_component(bersaglio ${cartella} NAME)
    add_test(NAME fuzz.casi.${bersaglio} COMMAND rigioca_fuzz ${bersaglio} ${cartella})
    set_tests_properties(fuzz.casi.${bersaglio} PROPERTIES LABELS fuzz)
  endif()
endforeach()
if(KZERO_FUZZ)
  foreach(bersaglio pacchetto parametri date_e_orari cassaforte elenco)
    add_executable(fuzz_${bersaglio} fuzz/fuzz_${bersaglio}.cpp)
    target_link_libraries(fuzz_${bersaglio} PRIVATE kzero_bersagli_fuzz)
    target_compile_options(fuzz_${bersaglio} PRIVATE ${KZERO_WARNINGS})
    target_link_options(fuzz_${bersaglio} PRIVATE -fsanitize=fuzzer)
  endforeach()
endif()

# --- Prova di scala: un pacchetto grande, generato con un seme fisso, controllato senza errori ------------
# Il tempo e la memoria si misurano a parte (DIARIO.md): le macchine del controllo GitHub variano.
add_executable(genera_scala genera_scala.cpp)
target_link_libraries(genera_scala PRIVATE kzero_api)
target_compile_options(genera_scala PRIVATE ${KZERO_WARNINGS})
add_test(NAME scala.genera COMMAND genera_scala ${CMAKE_CURRENT_BINARY_DIR}/scala)
set_tests_properties(scala.genera PROPERTIES FIXTURES_SETUP scala LABELS scala)
# K-047 (P11): lo stesso pacchetto, con un viaggio a vuoto in meno in mezzo a 10 turni diversi.
add_test(NAME scala.genera_con_dieci_salti COMMAND genera_scala ${CMAKE_CURRENT_BINARY_DIR}/scala_salti 10)
set_tests_properties(scala.genera_con_dieci_salti PROPERTIES FIXTURES_SETUP scala_salti LABELS scala)
# Il riepilogo in due pezzi: in CMake il punto e virgola separa gli elementi di un elenco.
# Dal K-011 con le leggi sugli orari della dimostrazione: i turni le rispettano anche nella lettura prudente. Dal K-012 la
# prova e' mista (genera_scala.cpp): linee anche oltre i 50 km, scolastico, disabili verso i centri diurni (luoghi sensibili),
# corse promiscue, NCC con i pullman e con le auto, modo delle corse OUT o tachigrafo, prestiti di persone e di mezzi; prima
# solo servizi scolastici ("10000 corse, 600 mezzi", "0 errori, 0 avvisi"). Resta un avviso, perche' il Reg. 561 (e quindi il
# D.Lgs. 234) ora vale per molte persone: la media di 4 mesi del D.Lgs. 234 esce dal periodo del pacchetto (K-CTR-104, come
# prima dell'aggiunta 1 del K-011).
kzero_prova(scala_controlla USCITA 0 FORMATO testo
            CONTIENE "9800 corse, 610 mezzi, 1320 persone, 1200 turni" " 0 errori, 1 avviso."
                     "Avviso K-CTR-104 (norme.json, /norme/0/regimi/2/regole/2): La regola R-234 234-MEDIA"
            ARGOMENTI controlla ${CMAKE_CURRENT_BINARY_DIR}/scala --includi-dati-particolari)
set_tests_properties(programma.scala_controlla PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")
# K-047: K-CTR-256 alla scala. Con i viaggi a vuoto scritti nessun avviso (sopra); toltone uno in mezzo a 10 turni, esattamente 10 avvisi in piu'.
kzero_prova(scala_dieci_salti USCITA 0 FORMATO testo CONTIENE " 0 errori, 11 avvisi." "Avviso K-CTR-256 (turni.json, "
            ARGOMENTI controlla ${CMAKE_CURRENT_BINARY_DIR}/scala_salti --includi-dati-particolari)
set_tests_properties(programma.scala_dieci_salti PROPERTIES FIXTURES_REQUIRED scala_salti LABELS "programma;scala")
# K-011: gli orari di tutte le 1.320 persone in un mese, e quelli di una persona in una settimana (un anno intero si misura
# a mano, DIARIO.md).
kzero_prova(scala_ore USCITA 0 FORMATO testo CONTIENE "Persona P-10-132" "Totali del periodo"
            ARGOMENTI ore ${CMAKE_CURRENT_BINARY_DIR}/scala --dal 2026-10-01 --al 2026-10-31)
set_tests_properties(programma.scala_ore PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")
kzero_prova(scala_ore_persona USCITA 0 FORMATO json SCHEMA ore CONTIENE "\"codice\": \"P-03-007\""
            ARGOMENTI ore ${CMAKE_CURRENT_BINARY_DIR}/scala --dal 2026-10-12 --al 2026-10-18 --persona P-03-007 --formato json)
set_tests_properties(programma.scala_ore_persona PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")
# K-008: la giornata di un giovedi' di scuola (tutti i turni) e quella di una persona finiscono senza errori.
kzero_prova(scala_giornata USCITA 0 FORMATO testo CONTIENE "Totali: 1200 turni (nessuno scoperto, nessuno senza mezzo)"
            ARGOMENTI giornata ${CMAKE_CURRENT_BINARY_DIR}/scala --data 2026-10-15)
set_tests_properties(programma.scala_giornata PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")
# K-012: chi guida l'autobus di linea fa linee oltre i 50 km (561 certo, tachigrafo per servizio) e linee corte (OUT per il
# tipo); chi guida l'auto da 8 posti fa NCC e scuola: il 561 non vale per legge, solo per la scelta del tachigrafo di AZ-02.
kzero_prova(scala_ore_linea_lunga USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-01-001 (75 persone): C-00001 (servizio linea, 57,8 km)"
                     "Regime R-561 per guida e riposi: vale con certezza per le corse C-00001, C-00005, C-00009"
                     "Problemi degli orari: nessuno in questo periodo."
            ARGOMENTI ore ${CMAKE_CURRENT_BINARY_DIR}/scala --data 2026-10-15 --persona P-01-001 --includi-dati-particolari)
set_tests_properties(programma.scala_ore_linea_lunga PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")
kzero_prova(scala_ore_auto_ncc USCITA 0 FORMATO testo
            CONTIENE "Corse con il mezzo V-02-005 (9 persone): C-01026 (servizio ncc" "Non valgono per legge: R-561."
                     "Regime R-561 per scelta dell'azienda (tachigrafo, non per legge)"
            ARGOMENTI ore ${CMAKE_CURRENT_BINARY_DIR}/scala --data 2026-10-15 --persona P-02-005 --includi-dati-particolari)
set_tests_properties(programma.scala_ore_auto_ncc PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")
kzero_prova(scala_giornata_persona USCITA 0 FORMATO json SCHEMA giornata CONTIENE "\"turni\": 1,"
            ARGOMENTI giornata ${CMAKE_CURRENT_BINARY_DIR}/scala --data 2026-10-15 --persona P-03-007 --formato json)
set_tests_properties(programma.scala_giornata_persona PROPERTIES FIXTURES_REQUIRED scala LABELS "programma;scala")

# --- Le linee (K-045): il demo chiuso ("vuoto") e, con i comandi del programma, un lotto, due linee e la corsa del sabato che le fa tutte e due
# ("due"). Dati inventati.
set(KZERO_K045 ${CMAKE_CURRENT_BINARY_DIR}/k045)
set(PW_K045 "una frase lunga per le linee di prova")
add_test(NAME linee.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DDEMO=${KZERO_DEMO} -DUSCITA=${KZERO_K045}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k045.cmake)
set_tests_properties(linee.prepara PROPERTIES FIXTURES_SETUP k045 LABELS "programma;linee")
function(kzero_linee nome base)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K045}/${base} INGRESSO "${PW_K045}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k045 LABELS "programma;linee")
endfunction()
# K-047: i turni, sul demo chiuso.
function(kzero_turni nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(${nome} BASE ${KZERO_K045}/vuoto INGRESSO "${PW_K045}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.${nome} PROPERTIES FIXTURES_REQUIRED k045 LABELS "programma;turni")
endfunction()
set(K047_RIF --riferimento "riunione del 20/1" --data 2027-01-20)
kzero_turni(turni_nuovo_json USCITA 0 FORMATO json SCHEMA turno
            RIGHE "nome: Pulizie" "calendario: CAL-LV-FER" "mezzo: da assegnare" "inizio: L-RIMESSA-ALFA" "fine: L-RIMESSA-ALFA"
                  "attivita: PULIZIA / L-RIMESSA-ALFA / 10:00-11:00 / giorni martedi, giovedi" "attivita: PRESA / L-RIMESSA-ALFA / 09:45-10:00"
            CONTIENE "\"azione\": \"turno nuovo\"" "\"scritto\": true" "\"stato\": \"nuova\"" "\"inizio\": \"09:45\""
            ARGOMENTI nuovo-turno @PACCHETTO@ --turno T-PULIZIE --azienda ALFA --ruolo autista ${K047_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_turni(turni_cambia_testo USCITA 0 FORMATO testo RIGHE "mezzo: ALFA-07"
            CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)." "Turno T-SCUOLA-1: versione 2 nuova, vale dal 2027-02-01, solo martedi; parte dalla versione 1."
                     "versione 1: con meno giorni, fino al 2027-01-31; dal 2027-02-01, solo lunedi, mercoledi, giovedi, venerdi, sabato, domenica"
            ARGOMENTI cambia-turno @PACCHETTO@ --turno T-SCUOLA-1 --dal 2027-02-01 --giorni martedi ${K047_RIF})
kzero_turni(turni_cambia_con_errori_json USCITA 0 FORMATO json SCHEMA turno RIGHE "mezzo: ALFA-06"
            CONTIENE "\"giornata_ferma\": true" "\"altro_turno\": \"T-SCUOLA-3\"" "\"codice\": \"K-CTR-064\""
            ARGOMENTI cambia-turno @PACCHETTO@ --turno T-SCUOLA-1 --dal 2027-02-01 --accetta-errori ${K047_RIF} --formato json)
kzero_turni(turni_correggi_json USCITA 0 FORMATO json SCHEMA turno RIGHE "orario: VUOTO 07:37 / 07:38-07:48" "al: 2027-06-04"
            CONTIENE "\"azione\": \"correzione della versione\"" "\"giornate_prima_della_data\""
            ARGOMENTI correggi-turno @PACCHETTO@ --turno T-SCUOLA-1 --versione 1 ${K047_RIF} --formato json)
kzero_turni(turni_fine_json USCITA 0 FORMATO json SCHEMA turno CONTIENE "\"azione\": \"fine\"" "\"dopo\": null" "\"corsa\": \"C-AM-1\""
            ARGOMENTI fine-turno @PACCHETTO@ --turno T-SCUOLA-1 --dal 2027-03-01 ${K047_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_turni(turni_togli_json USCITA 0 FORMATO json SCHEMA turno CONTIENE "\"azione\": \"versione tolta\"" "\"stato\": \"tolta\""
            PREPARA cambia-turno @PACCHETTO@ --turno T-SCUOLA-1 --dal 2027-02-01 ${K047_RIF} --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K045}" "nota: Da febbraio"
            ARGOMENTI togli-turno @PACCHETTO@ --turno T-SCUOLA-1 --versione 2 ${K047_RIF} --formato json)
kzero_turni(turni_usato_non_si_toglie USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-079
            ARGOMENTI togli-turno @PACCHETTO@ --turno T-PRIMO ${K047_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_turni(turni_elenco_json USCITA 0 FORMATO json SCHEMA elenco_turni CONTIENE "\"come_si_indica\": \"VUOTO 07:35\"" "\"competenze_richieste\": \"riservato\""
            ARGOMENTI turni @PACCHETTO@ --formato json)
kzero_turni(turni_elenco_del_giorno_json USCITA 0 FORMATO json SCHEMA elenco_turni CONTIENE "\"data\": \"2026-10-22\"" "\"PEDANA\""
            ARGOMENTI turni @PACCHETTO@ --data 2026-10-22 --azienda ALFA --includi-dati-personali --includi-dati-particolari --formato json)
kzero_prova(turni_elenco_in_chiaro USCITA 0 FORMATO testo CONTIENE "T-PRIMO \"Primo\"  azienda ALFA, autista, 255 giornate" ARGOMENTI turni ${KZERO_DEMO} --turno T-PRIMO)
kzero_prova(turni_elenco_sconosciuto USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-080 ARGOMENTI turni ${KZERO_DEMO} --turno T-NIENTE --formato json)
set(K045_RIF --riferimento "mail del 20/1" --data 2027-01-20)
kzero_linee(linee_nuova_anteprima vuoto USCITA 0 FORMATO testo
            RIGHE "nome: Estiva del lago" "corsa: Estiva delle 9" "dal: 2027-06-14" "al: 2027-08-27" "calendario: CAL-FERIALI" "giorni: tutti"
                  "fermata: 09:00 / F-STAZIONE" "fermata: 09:35 / F-LAGOBELLO"
            CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)."
                     "Linea nuova: LN-000001 (Estiva del lago), contratto CT-LIN, con la corsa CL-000001."
                     "CL-000001 versione 1: nuova, dal 2027-06-14 al 2027-08-27; corsa C-CL-000001."
            NON_CONTIENE "Errore"
            ARGOMENTI nuova-linea @PACCHETTO@ --contratto CT-LIN ${K045_RIF})
kzero_linee(linee_nuova_corsa_json due USCITA 0 FORMATO json SCHEMA linea
            RIGHE "corsa: C-B delle 6.40" "linea: LN-000001" "dal: 2027-02-01" "al: 2027-06-10" "calendario: CAL-FERIALI" "giorni: sabato"
                  "fermata: 06:40 / F-PRADELLO" "fermata: 07:05 / F-STAZIONE"
            CONTIENE "\"azione\": \"corsa_nuova\"" "\"corsa\": \"CL-000003\"" "\"scritto\": true" "\"elemento\": \"C-CL-000003\""
            ARGOMENTI nuova-corsa-linea @PACCHETTO@ ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_linee(linee_cambia due USCITA 0 FORMATO testo RIGHE "orario: F-STAZIONE 06:01"
            CONTIENE "Corsa di linea CL-000001 (B-C delle 6.03) cambiata dal 2027-02-01: versione 2, dal contenuto della versione 1. I giorni prima del 2027-02-01 non cambiano."
                     "CL-000001 versione 1: accorciata, dal 2026-09-14 al 2027-01-31 (prima dal 2026-09-14 al 2027-06-10); corsa C-CL-000001."
            NON_CONTIENE "Anteprima" "ERRORI NUOVI" "gia' passati"
            ARGOMENTI cambia-corsa-linea @PACCHETTO@ --corsa CL-000001 --dal 2027-02-01 ${K045_RIF} --scrivi @PACCHETTO@)
kzero_linee(linee_cambia_json due USCITA 0 FORMATO json SCHEMA linea RIGHE "orario: F-STAZIONE 06:01" "al: 2027-05-31"
            CONTIENE "\"azione\": \"corsa_cambiata\"" "\"scritto\": false" "\"giornata_ferma\": false" "\"stato\": \"accorciata\""
            ARGOMENTI cambia-corsa-linea @PACCHETTO@ --corsa CL-000001 --dal 2027-01-04 ${K045_RIF} --formato json)
kzero_linee(linee_correggi_json due USCITA 0 FORMATO json SCHEMA linea RIGHE "orario: F-PRADELLO 06:28"
            CONTIENE "\"azione\": \"versione_corretta\"" "\"cosa_cambia\""
            ARGOMENTI correggi-corsa-linea @PACCHETTO@ --corsa CL-000001 --versione 1 ${K045_RIF} --formato json)
kzero_linee(linee_correggi_linea due USCITA 0 FORMATO testo RIGHE "lotto: LOTTO-A"
            CONTIENE "Linea LN-000002: corretta (Pezzo Lagobello - Stazione del sabato, lotto LOTTO-A)."
            ARGOMENTI correggi-linea @PACCHETTO@ --linea LN-000002 ${K045_RIF} --scrivi @PACCHETTO@)
kzero_linee(linee_fine_rifiutata due USCITA 2 FORMATO testo ERRORE K-ERR-076
            CONTIENE "la versione 1 della corsa CL-000002 (dal 2026-09-19 al 2027-06-05) fa anche LN-000001" "Niente e' cambiato."
            ARGOMENTI fine-linee @PACCHETTO@ --linee LN-000002 --dal 2027-05-01 --decisa-da committente ${K045_RIF} --scrivi @PACCHETTO@)
kzero_linee(linee_fine_json due USCITA 0 FORMATO json SCHEMA linea
            CONTIENE "\"azione\": \"fine_scritta\"" "\"LN-000001\"" "\"lotto\": \"LOTTO-A\""
            PREPARA togli-corsa-linea @PACCHETTO@ --corsa CL-000002 ${K045_RIF} --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K045}"
            ARGOMENTI fine-linee @PACCHETTO@ --lotto LOTTO-A --dal 2027-05-01 --decisa-da azienda ${K045_RIF} --formato json)
kzero_linee(linee_fine_senza_quali due USCITA 2 FORMATO testo ERRORE K-ERR-013 CONTIENE "Serve --linee"
            ARGOMENTI fine-linee @PACCHETTO@ --dal 2027-05-01 --decisa-da azienda ${K045_RIF})
kzero_linee(linee_togli_json due USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"azione\": \"corsa_tolta\"" "\"stato\": \"tolta\""
            ARGOMENTI togli-corsa-linea @PACCHETTO@ --corsa CL-000002 ${K045_RIF} --formato json)
kzero_linee(linee_togli_linea due USCITA 0 FORMATO testo CONTIENE "Linea LN-000002" "tolta; il codice non si da' piu'."
            PREPARA togli-corsa-linea @PACCHETTO@ --corsa CL-000002 ${K045_RIF} --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
            PREPARA_INGRESSO "${PW_K045}"
            ARGOMENTI togli-linea @PACCHETTO@ --linea LN-000002 ${K045_RIF} --scrivi @PACCHETTO@)
kzero_linee(linee_non_trovata due USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-077 CONTIENE "LN-000009"
            ARGOMENTI togli-linea @PACCHETTO@ --linea LN-000009 ${K045_RIF} --formato json)
kzero_linee(linee_lotto_json due USCITA 0 FORMATO json SCHEMA linea RIGHE "nome: Lotto B" CONTIENE "\"azione\": \"lotto_scritto\"" "\"lotto\": \"LOTTO-B\""
            ARGOMENTI lotto-linee @PACCHETTO@ --lotto LOTTO-B --contratto CT-LIN ${K045_RIF} --formato json)
kzero_linee(linee_elenco due USCITA 0 FORMATO testo
            CONTIENE "Lotto LOTTO-A (Lotto A), contratto CT-LIN:" "Fuori dai lotti:"
                     "km pieni 20,5 (somma delle righe, totale non scritto), km vuoti 0 (somma delle righe, totale non scritto)."
            NON_CONTIENE "Errore" "Rossi"
            ARGOMENTI linee @PACCHETTO@)
kzero_linee(linee_elenco_json due USCITA 0 FORMATO json SCHEMA elenco_linee CONTIENE "\"stato\": \"gira\"" "\"da\": \"righe\""
            ARGOMENTI linee @PACCHETTO@ --formato json)
kzero_linee(linee_righe_scritte_male due USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-050 RIGHE "orario: F-STAZIONE 25:61" CONTIENE "riga 1"
            ARGOMENTI cambia-corsa-linea @PACCHETTO@ --corsa CL-000001 --dal 2027-02-01 ${K045_RIF} --formato json)
# Le righe dell'ingresso: fino a 200 (P8; gli altri comandi 64). Una navetta con 100 fermate si scrive, 201 righe no.
set(K045_FERMATE "")
foreach(i RANGE 1 100)
  math(EXPR minuti "300 + ${i} * 5")
  math(EXPR ore "${minuti} / 60")
  math(EXPR resto "${minuti} % 60")
  if(resto LESS 10)
    set(resto "0${resto}")
  endif()
  if(ore LESS 10)
    set(ore "0${ore}")
  endif()
  math(EXPR pari "${i} % 2")
  if(pari)
    list(APPEND K045_FERMATE "fermata: ${ore}:${resto} / F-STAZIONE")
  else()
    list(APPEND K045_FERMATE "fermata: ${ore}:${resto} / F-PRADELLO")
  endif()
endforeach()
set(K045_NAVETTA "corsa: Navetta tutto il giorno" "linea: LN-000001" "dal: 2027-02-01" "al: 2027-06-10" "calendario: CAL-FERIALI" "giorni: sabato")
kzero_linee(linee_cento_fermate due USCITA 0 FORMATO testo RIGHE ${K045_NAVETTA} ${K045_FERMATE} CONTIENE "Corsa di linea nuova: CL-000003"
            ARGOMENTI nuova-corsa-linea @PACCHETTO@ ${K045_RIF})
kzero_linee(linee_troppe_righe due USCITA 2 FORMATO testo ERRORE K-ERR-050 RIGHE ${K045_NAVETTA} ${K045_FERMATE} ${K045_FERMATE}
            CONTIENE "ci sono piu' righe del massimo (200)" ARGOMENTI nuova-corsa-linea @PACCHETTO@ ${K045_RIF})
# Il pacchetto con le linee e' in ordine, e kzero giornata lo legge: la corsa del sabato fa le due linee.
kzero_linee(linee_controlla due USCITA 0 FORMATO testo CONTIENE "; 0 errori" NON_CONTIENE "K-CTR-251" "K-CTR-252" "K-CTR-015"
            ARGOMENTI controlla @PACCHETTO@)
kzero_linee(linee_giornata due USCITA 0 FORMATO testo NON_CONTIENE "Errore"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-10-03)
# Un orario cambiato a mano in corse.json: un avviso, la giornata non si ferma. Un registro che non torna: un errore, e la giornata si ferma.
kzero_linee(linee_corsa_cambiata_a_mano due USCITA 0 FORMATO testo CONTIENE "K-CTR-251" "la corsa C-CL-000001" "e' diverso il campo \"nome\"" "0 errori"
            MODIFICA SOSTITUISCI "corse.json" "B-C delle 6.03" "B-C delle 6.04"
            ARGOMENTI controlla @PACCHETTO@)
kzero_linee(linee_registro_incoerente due USCITA 1 FORMATO testo RESOCONTO CONTIENE "Errore K-CTR-254" "va rimesso com'era"
            MODIFICA SOSTITUISCI "linee.json" "\"ultimo_numero_corsa\": 2" "\"ultimo_numero_corsa\": 1"
            ARGOMENTI controlla @PACCHETTO@)
# --- K-048: le corse annullate, il preavviso e la corsa che torna, sul programma vero ---
set(KZERO_K048 ${CMAKE_CURRENT_BINARY_DIR}/k048)
add_test(NAME annullate.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK045=${KZERO_K045} -DUSCITA=${KZERO_K048}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k048.cmake)
set_tests_properties(annullate.prepara PROPERTIES FIXTURES_REQUIRED k045 FIXTURES_SETUP k048 LABELS "programma;annullate")
set(K048_RIF --riferimento "mail di prova" --data 2026-11-02)
set(K048_TUTTI --includi-dati-personali --includi-dati-particolari)
function(kzero_annullate nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(annullate_${nome} BASE ${KZERO_K048}/ferme INGRESSO "${PW_K045}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.annullate_${nome} PROPERTIES FIXTURES_REQUIRED k048 LABELS "programma;annullate")
endfunction()
kzero_annullate(giornata_json USCITA 0 FORMATO json SCHEMA giornata CONTIENE "\"annullata\": \"non_si_fa\"" "\"conferma\"" "\"come_si_vede\": \"resta\"" NON_CONTIENE "\"preavvisi\""
                ARGOMENTI giornata @PACCHETTO@ --data 2026-11-10 ${K048_TUTTI} --formato json)
kzero_annullate(giornata_testo USCITA 0 FORMATO testo CONTIENE "NON SI FA: corsa C-CL-000001" "Motivo: Neve. Confermata da: mail del committente, il 2026-11-01 alle 18:30"
                ARGOMENTI giornata @PACCHETTO@ --data 2026-11-10)
kzero_annullate(giornata_preavviso_json USCITA 0 FORMATO json SCHEMA giornata CONTIENE "\"motivo\": \"Domani neve\"" NON_CONTIENE "\"annullata\""
                ARGOMENTI giornata @PACCHETTO@ --data 2026-11-16 --formato json)
kzero_annullate(giornata_allarme_json USCITA 0 FORMATO json SCHEMA giornata CONTIENE "\"da_riorganizzare\":" "\"stato\": \"da_riorganizzare\""
                ARGOMENTI giornata @PACCHETTO@ --data 2026-12-02 --persona P-D --formato json)
kzero_annullate(turni_json USCITA 0 FORMATO json SCHEMA elenco_turni CONTIENE "\"annullata\":" "\"preavvisi\":" ARGOMENTI turni @PACCHETTO@ --turno T-PRIMO --formato json)
kzero_annullate(turni_del_giorno_json USCITA 0 FORMATO json SCHEMA elenco_turni CONTIENE "\"annullate\":" ARGOMENTI turni @PACCHETTO@ --turno T-PRIMO --data 2026-11-10 --formato json)
kzero_annullate(ore_json USCITA 0 FORMATO json SCHEMA ore CONTIENE "\"corse_annullate\":" ARGOMENTI ore @PACCHETTO@ --data 2026-12-02 ${K048_TUTTI} --formato json)
kzero_annullate(linee_json USCITA 0 FORMATO json SCHEMA elenco_linee CONTIENE "\"conferma\":" "\"da_riorganizzare\":" ARGOMENTI linee @PACCHETTO@ --formato json)
# Uscita 1: con la corsa in piu' T-PRIMO passa le ore di lavoro (errori del piano, che non fermano la giornata).
kzero_annullate(controlla_allarme USCITA 1 FORMATO testo RESOCONTO CONTIENE "K-CTR-260" "DA RIORGANIZZARE" ARGOMENTI controlla @PACCHETTO@)
kzero_annullate(torna_json USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"si_deve_fare_e_nessuno_la_fa\":" "\"torna\":" "\"da_ristampare\":" "\"chi\": \"chi fa il turno T-PRIMO\"" NON_CONTIENE "Rossi"
                ARGOMENTI togli-interruzione @PACCHETTO@ --corse CL-000001 --dal 2026-11-09 ${K048_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_annullate(torna_occupata_json USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"stato\": \"da_riorganizzare\"" "\"passi\":"
                ARGOMENTI togli-interruzione @PACCHETTO@ --corse CL-000001 --dal 2026-12-02 ${K048_RIF} --formato json)
kzero_annullate(senza_conferma USCITA 2 FORMATO testo ERRORE K-ERR-076 RIGHE "motivo: Neve" CONTIENE "serve la conferma scritta" "kzero nuovo-preavviso"
                ARGOMENTI interrompi-corse @PACCHETTO@ --corse CL-000002 --dal 2027-01-09 --al 2027-01-09 --decisa-da committente ${K048_RIF} --scrivi @PACCHETTO@)
kzero_annullate(preavviso_json USCITA 0 FORMATO json SCHEMA preavviso RIGHE "motivo: Sciopero" CONTIENE "\"numero\": 2" "\"prende\":"
                ARGOMENTI nuovo-preavviso @PACCHETTO@ --corse CL-000001 --dal 2026-11-17 --al 2026-11-18 ${K048_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_annullate(preavviso_corretto_json USCITA 0 FORMATO json SCHEMA preavviso RIGHE "al: 2026-11-17" "motivo: Frana" CONTIENE "\"azione\": \"corretto\"" "\"cosa_cambia\":"
                ARGOMENTI correggi-preavviso @PACCHETTO@ --numero 1 ${K048_RIF} --formato json)
kzero_annullate(preavviso_tolto_json USCITA 0 FORMATO json SCHEMA preavviso CONTIENE "\"azione\": \"tolto\"" "\"scritto\": false" ARGOMENTI togli-preavviso @PACCHETTO@ --numeri 1 ${K048_RIF} --formato json)
kzero_annullate(preavviso_codice_sbagliato USCITA 2 FORMATO json SCHEMA errore ERRORE K-ERR-081 RIGHE "motivo: Neve"
                ARGOMENTI nuovo-preavviso @PACCHETTO@ --corse C-CL-000001 --dal 2026-11-17 --al 2026-11-18 ${K048_RIF} --formato json)
kzero_annullate(preavviso_che_non_c_e USCITA 2 FORMATO testo ERRORE K-ERR-082 CONTIENE "Il preavviso 9 non c'e'" ARGOMENTI togli-preavviso @PACCHETTO@ --numeri 9 ${K048_RIF})
kzero_annullate(preavvisi_json USCITA 0 FORMATO json SCHEMA elenco_preavvisi CONTIENE "\"azienda\": \"ALFA\"" ARGOMENTI preavvisi @PACCHETTO@ --formato json)
# Chi non puo' aprire i dati personali non sa delle assenze: per lui l'orario non si sposta mai.
kzero_annullate(giornata_orario_spostato USCITA 0 FORMATO testo CONTIENE "ORARIO SPOSTATO: comincia alle 07:15 invece delle 06:03. Se la corsa torna, l'autista non c'e'."
                ARGOMENTI giornata @PACCHETTO@ --data 2026-11-10)
kzero_prova(annullate_giornata_senza_personali BASE ${KZERO_K048}/ferme INGRESSO "una frase lunga per chi legge meno" USCITA 0 FORMATO testo
            CONTIENE "Comincia all'ora solita, non piu' tardi: le assenze e gli orari di chi lo fa sono dati personali che l'utente non puo' aprire" NON_CONTIENE "ORARIO SPOSTATO"
            ARGOMENTI giornata @PACCHETTO@ --data 2026-11-10 --utente PARTI --password-da-ingresso)
set_tests_properties(programma.annullate_giornata_senza_personali PROPERTIES FIXTURES_REQUIRED k048 LABELS "programma;annullate")
kzero_prova(annullate_preavvisi_in_chiaro USCITA 0 FORMATO testo CONTIENE "Nessun preavviso." ARGOMENTI preavvisi ${KZERO_DEMO})
# --- K-046: i cambi temporanei delle linee (deviazioni, interruzioni, date aggiunte) sul programma vero ---
set(KZERO_K046 ${CMAKE_CURRENT_BINARY_DIR}/k046)
add_test(NAME temporanei.prepara
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK045=${KZERO_K045} -DUSCITA=${KZERO_K046}
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/prepara_k046.cmake)
set_tests_properties(temporanei.prepara PROPERTIES FIXTURES_REQUIRED k045 FIXTURES_SETUP k046 LABELS "programma;linee")
function(kzero_temporanei nome)
  cmake_parse_arguments(E "" "" "ARGOMENTI;RIGHE" ${ARGN})
  kzero_prova(temporanei_${nome} BASE ${KZERO_K046}/due INGRESSO "${PW_K045}" ${E_RIGHE} ${E_UNPARSED_ARGUMENTS}
              ARGOMENTI ${E_ARGOMENTI} --utente TITOLARE --password-da-ingresso)
  set_tests_properties(programma.temporanei_${nome} PROPERTIES FIXTURES_REQUIRED k046 LABELS "programma;linee")
endfunction()
kzero_temporanei(deviazione_json USCITA 0 FORMATO json SCHEMA linea RIGHE "motivo: Altri lavori" "togli fermata: F-CASTELROVO-ALTO"
                 CONTIENE "\"azione\": \"deviazione_nuova\"" "\"elemento\": \"C-CL-000001-D4\"" "\"giornate_cambiate\"" "\"al\": null"
                 NON_CONTIENE "\"giornata_ferma\": true"
                 PREPARA chiudi-deviazione @PACCHETTO@ --corsa CL-000001 --deviazione 3 --al 2027-05-14 ${K045_RIF} --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
                 PREPARA_INGRESSO "${PW_K045}"
                 ARGOMENTI nuova-deviazione @PACCHETTO@ --corsa CL-000001 --dal 2027-05-17 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(deviazione_anteprima USCITA 0 FORMATO testo RIGHE "motivo: Altri lavori" "orario: F-STAZIONE 06:00"
                 CONTIENE "Anteprima (niente e' stato scritto: per scrivere, --scrivi)." "Deviazione 4 della corsa CL-000001 (B-C delle 6.03), nuova: dal 2026-12-01 al 2026-12-04"
                          "Giornate che cambiano: 4 giornate, dal 2026-12-01 al 2026-12-04."
                 ARGOMENTI nuova-deviazione @PACCHETTO@ --corsa CL-000001 --dal 2026-12-01 --al 2026-12-04 ${K045_RIF})
kzero_temporanei(correggi_json USCITA 0 FORMATO json SCHEMA linea RIGHE "al: 2026-10-14" "motivo: Lavori finiti prima"
                 CONTIENE "\"azione\": \"deviazione_corretta\"" "\"stato\": \"corretta\"" "\"motivo\""
                 ARGOMENTI correggi-deviazione @PACCHETTO@ --corsa CL-000001 --deviazione 1 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(chiudi_json USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"azione\": \"deviazione_chiusa\"" "\"stato\": \"chiusa\""
                 ARGOMENTI chiudi-deviazione @PACCHETTO@ --corsa CL-000001 --deviazione 3 --al 2027-05-14 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(riapri_json USCITA 0 FORMATO json SCHEMA linea RIGHE "confermata da: mail del committente" "confermata il: 2026-09-03 08:00" CONTIENE "\"azione\": \"interruzione_riaperta\"" "\"stato\": \"riaperta\""
                 PREPARA chiudi-interruzione @PACCHETTO@ --corse CL-000002 --dal 2027-05-24 --al 2027-05-29 ${K045_RIF} --utente TITOLARE --password-da-ingresso --scrivi @PACCHETTO@
                 PREPARA_INGRESSO "${PW_K045}"
                 ARGOMENTI chiudi-interruzione @PACCHETTO@ --corse CL-000002 --dal 2027-05-24 --riapri ${K045_RIF} --formato json)
kzero_temporanei(togli_json USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"azione\": \"deviazione_tolta\"" "\"dopo\": null"
                 ARGOMENTI togli-deviazione @PACCHETTO@ --corsa CL-000001 --deviazione 2 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(interrompi_lotto_json USCITA 0 FORMATO json SCHEMA linea RIGHE "motivo: Neve" "confermata da: mail del committente" "confermata il: 2026-09-03 08:00"
                 CONTIENE "\"azione\": \"interruzione_scritta\"" "\"decisa_da\": \"committente\"" "\"perche\": \"non_gira\"" "\"lotto\": \"LOTTO-A\""
                 ARGOMENTI interrompi-corse @PACCHETTO@ --lotto LOTTO-A --dal 2027-01-18 --al 2027-01-20 --decisa-da committente ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(interrompi_altra_linea USCITA 2 FORMATO testo ERRORE K-ERR-076 RIGHE "motivo: Neve" "confermata da: mail del committente" "confermata il: 2026-09-03 08:00" CONTIENE "la corsa CL-000002 fa anche LN-000002" "Niente e' cambiato."
                 ARGOMENTI interrompi-corse @PACCHETTO@ --lotto LOTTO-A --dal 2027-01-18 --al 2027-01-23 --decisa-da committente ${K045_RIF} --scrivi @PACCHETTO@)
kzero_temporanei(interrompi_due_gruppi USCITA 2 FORMATO testo ERRORE K-ERR-015 CONTIENE "--lotto"
                 ARGOMENTI interrompi-corse @PACCHETTO@ --lotto LOTTO-A --corse CL-000001 --dal 2027-01-18 --decisa-da committente ${K045_RIF})
kzero_temporanei(correggi_interruzione_json USCITA 0 FORMATO json SCHEMA linea RIGHE "decisa da: azienda" CONTIENE "\"azione\": \"interruzione_corretta\"" "\"decisa_da\": \"azienda\""
                 ARGOMENTI correggi-interruzione @PACCHETTO@ --corse CL-000001 --dal 2026-11-13 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(togli_interruzione_json USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"azione\": \"interruzione_tolta\""
                 ARGOMENTI togli-interruzione @PACCHETTO@ --corse CL-000002 --dal 2027-05-24 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(date_json USCITA 0 FORMATO json SCHEMA linea RIGHE "motivo: Festa del paese" CONTIENE "\"azione\": \"date_aggiunte\"" "\"data\": \"2027-05-09\"" "\"deviazione\": 3"
                 ARGOMENTI aggiungi-date-corsa @PACCHETTO@ --corsa CL-000001 --date 2027-05-09 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(togli_date_json USCITA 0 FORMATO json SCHEMA linea CONTIENE "\"azione\": \"date_tolte\"" "\"stato\": \"tolta\""
                 ARGOMENTI togli-date-corsa @PACCHETTO@ --corsa CL-000001 --date 2026-10-11 ${K045_RIF} --scrivi @PACCHETTO@ --formato json)
kzero_temporanei(numero_scritto_male USCITA 2 FORMATO testo ERRORE K-ERR-014 CONTIENE "--deviazione e' un numero da 1 in su"
                 ARGOMENTI togli-deviazione @PACCHETTO@ --corsa CL-000001 --deviazione uno ${K045_RIF})
kzero_temporanei(cambia_rifiutato USCITA 2 FORMATO testo ERRORE K-ERR-076 RIGHE "orario: F-STAZIONE 06:01"
                 CONTIENE "la deviazione 3 (dal 2027-05-03, aperta)" "kzero chiudi-deviazione --corsa CL-000001 --deviazione 3 --al 2027-05-09"
                 ARGOMENTI cambia-corsa-linea @PACCHETTO@ --corsa CL-000001 --dal 2027-05-10 ${K045_RIF} --scrivi @PACCHETTO@)
kzero_temporanei(elenco USCITA 0 FORMATO testo
                 CONTIENE "Deviazione 1, dal 2026-10-05 al 2026-10-16 (Lavori a Castelrovo)" "Deviazione 3, dal 2027-05-03 APERTA, adesso vale fino al 2027-06-10 (Ponte chiuso)"
                          "Interruzione dal 2027-05-24 APERTA, adesso vale fino al 2027-06-05, decisa dall'azienda (Frana)" "Data aggiunta 2026-10-11 (Fiera): fa la deviazione 1."
                 NON_CONTIENE "Errore"
                 ARGOMENTI linee @PACCHETTO@)
kzero_temporanei(elenco_json USCITA 0 FORMATO json SCHEMA elenco_linee CONTIENE "\"giornate_interrotte\"" "\"aperta\": true" "\"come\": \"deviazione\""
                 ARGOMENTI linee @PACCHETTO@ --formato json)
kzero_temporanei(controlla USCITA 0 FORMATO testo CONTIENE "; 0 errori" NON_CONTIENE "K-CTR-251" "K-CTR-013" "K-CTR-014" "K-CTR-015"
                 ARGOMENTI controlla @PACCHETTO@)
kzero_temporanei(giornata_deviata USCITA 0 FORMATO testo NON_CONTIENE "Errore" ARGOMENTI giornata @PACCHETTO@ --data 2026-10-07)
kzero_temporanei(giornata_interrotta USCITA 0 FORMATO testo NON_CONTIENE "Errore" ARGOMENTI giornata @PACCHETTO@ --data 2026-11-13)
add_test(NAME programma.temporanei_cassaforte
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK045=${KZERO_K046} -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k046-cassaforte
                 -DATTESI=deviazioni,interruzioni,date_aggiunte
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/cassaforte_k045.cmake)
set_tests_properties(programma.temporanei_cassaforte PROPERTIES FIXTURES_REQUIRED k046 LABELS "programma;linee;sicurezza")
# linee.json e la cassaforte (esporta, chiudi, richiudi); le uscite delle schede, dei posti, dei punti e dei legami identiche con e senza linee.
add_test(NAME programma.linee_cassaforte
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK045=${KZERO_K045} -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k045-cassaforte
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/cassaforte_k045.cmake)
set_tests_properties(programma.linee_cassaforte PROPERTIES FIXTURES_REQUIRED k045 LABELS "programma;linee;sicurezza")
add_test(NAME programma.linee_differenza
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK034=${KZERO_K034} -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k045-differenza
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/differenza_k045.cmake)
set_tests_properties(programma.linee_differenza PROPERTIES FIXTURES_REQUIRED k034 LABELS "programma;linee")
# Le uscite, i rifiuti e il registro degli accessi con ogni combinazione delle opzioni; chi ha un permesso solo.
add_test(NAME programma.linee_riservatezza
         COMMAND ${CMAKE_COMMAND} -DKZERO=$<TARGET_FILE:kzero> -DK045=${KZERO_K045} -DUSCITA=${CMAKE_CURRENT_BINARY_DIR}/k045-riservatezza
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/riservatezza_k045.cmake)
set_tests_properties(programma.linee_riservatezza PROPERTIES FIXTURES_REQUIRED k045 LABELS "programma;linee;sicurezza")
# Scrivono solo in un pacchetto chiuso.
kzero_prova(linee_pacchetto_in_chiaro USCITA 2 FORMATO testo ERRORE K-ERR-031 BASE ${KZERO_DEMO} INGRESSO "nome: Una linea"
            ARGOMENTI nuova-linea @PACCHETTO@ --contratto CT-LIN --utente TITOLARE ${K045_RIF})
kzero_prova(linee_elenco_in_chiaro USCITA 0 FORMATO testo BASE ${KZERO_DEMO} CONTIENE "Il registro delle linee e' vuoto" ARGOMENTI linee @PACCHETTO@)

# --- Schemi: validi per JSON Schema draft-07; esempi e pacchetti di esempio conformi -----
if(KZERO_CHECK_JSONSCHEMA)
  file(GLOB schemi CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/docs/schema/*.json)
  add_test(NAME schema.metaschema COMMAND ${KZERO_CHECK_JSONSCHEMA} --check-metaschema ${schemi})
  set_tests_properties(schema.metaschema PROPERTIES LABELS schemi)
  file(GLOB esempi CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/esempi/*.json)
  foreach(esempio IN LISTS esempi)
    get_filename_component(nome ${esempio} NAME_WE)
    add_test(NAME schema.esempio.${nome}
             COMMAND ${CMAKE_COMMAND} -DVALIDATORE=${KZERO_CHECK_JSONSCHEMA} -DSORGENTI=${PROJECT_SOURCE_DIR}
                     -DDOCUMENTO=${esempio} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/schema.cmake)
    set_tests_properties(schema.esempio.${nome} PROPERTIES LABELS schemi)
  endforeach()
  # I file dei pacchetti di esempio, con lo strumento standard (indipendente dalla libreria del programma); anche
  # la copia congelata del demo del K-007, scritta con le versioni precedenti degli schemi.
  foreach(pacchetto demo demo-numeri tests/esempi/k007-demo tests/esempi/k007-demo-numeri)
    if(pacchetto MATCHES "^tests/")
      set(cartella ${PROJECT_SOURCE_DIR}/${pacchetto})
      get_filename_component(pacchetto ${pacchetto} NAME)
    else()
      set(cartella ${PROJECT_SOURCE_DIR}/esempi/${pacchetto})
    endif()
    file(GLOB file_dati CONFIGURE_DEPENDS ${cartella}/*.json)
    foreach(f IN LISTS file_dati)
      get_filename_component(nome ${f} NAME_WE)
      add_test(NAME schema.${pacchetto}.${nome}
               COMMAND ${CMAKE_COMMAND} -DVALIDATORE=${KZERO_CHECK_JSONSCHEMA} -DSORGENTI=${PROJECT_SOURCE_DIR}
                       -DDOCUMENTO=${f} -P ${CMAKE_CURRENT_SOURCE_DIR}/programma/schema.cmake)
      set_tests_properties(schema.${pacchetto}.${nome} PROPERTIES LABELS schemi)
    endforeach()
  endforeach()
endif()
