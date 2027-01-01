#pragma once
// K-Zero API - funzioni che eseguono i comandi, una per comando (vedi la tabella in comandi.cpp).

#include <string>

#include "accesso.hpp"
#include "comandi.hpp"

namespace kzero::api {

Risultato esegui_controlla(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_descrivi(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_dimostrazione(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_giornata(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_ore(const DefinizioneComando& comando, const Parametri& parametri);   // K-011: comando_ore.cpp
Risultato esegui_versione(const DefinizioneComando& comando, const Parametri& parametri);
// I comandi su un pacchetto gia' letto (K-011 aggiunta 2): esegui_* leggono la cartella (con la cassaforte) e poi chiamano
// questi; le prove interne li usano con un pacchetto in memoria, come lo riceve un utente con permessi parziali.
Risultato controlla_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
Risultato giornata_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
Risultato ore_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
// Cassaforte (K-010): comando_cassaforte.cpp
Risultato esegui_chiudi(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_richiudi(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_esporta(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_cassaforte(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_registro(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_aggiungi_utente(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_togli_utente(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_password(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_conservazione(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_cancella(const DefinizioneComando& comando, const Parametri& parametri);
// Elenco utenti del committente (K-019): comando_elenco.cpp
Risultato esegui_leggi_elenco(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_sblocco(const DefinizioneComando& comando, const Parametri& parametri);
// K-020: modifiche a mano dell'elenco (comando_elenco_a_mano.cpp).
Risultato esegui_aggiungi_in_elenco(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_cambia_in_elenco(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_togli_da_elenco(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_rimetti_in_elenco(const DefinizioneComando& comando, const Parametri& parametri);
Risultato esegui_cancella_da_elenco(const DefinizioneComando& comando, const Parametri& parametri);
// K-021: schede dei servizi (comando_schede.cpp).
Risultato esegui_leggi_schede(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_togli_scheda(const DefinizioneComando& c, const Parametri& p);
// K-027: i punti degli utenti dell'elenco e il confronto con le schede (comando_punti.cpp).
Risultato esegui_proponi_punti(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_assegna_punto(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_conferma_punti(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_non_frequenta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_confronta_schede(const DefinizioneComando& c, const Parametri& p);
// K-028: i posti liberi per giro (comando_posti.cpp).
Risultato esegui_posti_liberi(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_limite_posti(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_scelta_giro(const DefinizioneComando& c, const Parametri& p);
// K-029: le schede della ditta (comando_schede_ditta.cpp).
Risultato esegui_nuova_scheda_ditta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_cambia_scheda_ditta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_stato_scheda_ditta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_lega_scheda_ditta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_quale_vale(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_togli_scheda_ditta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_schede_ditta(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_riepilogo_scheda(const DefinizioneComando& c, const Parametri& p);
// K-029: il calcolo di un comando che scrive le schede della ditta su un pacchetto gia' letto (le prove interne: un pacchetto in memoria,
// senza cassaforte): il pacchetto nuovo e l'uscita (come senza --scrivi, ma con "scritto" vero). righe: i valori dell'ingresso standard.
struct SchedaDittaSu {
    Lettura nuova;
    Risultato uscita;
};
SchedaDittaSu scheda_ditta_su(const DefinizioneComando& comando, const Parametri& parametri, const Lettura& vecchia,
                              const std::vector<std::string>& righe);
// K-029: kzero riepilogo-scheda e kzero schede-ditta su un pacchetto gia' letto.
Risultato riepilogo_scheda_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
Risultato schede_ditta_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
// K-045: le linee (comando_linee.cpp): i comandi che scrivono linee.json, e l'elenco.
Risultato esegui_linea(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_linee(const DefinizioneComando& c, const Parametri& p);
// Gli stessi su un pacchetto gia' letto (le prove interne: un pacchetto in memoria, senza cassaforte). righe: i valori dell'ingresso standard.
struct LineaSu {
    Lettura nuova;
    Risultato uscita;
};
LineaSu linea_su(const DefinizioneComando& comando, const Parametri& parametri, const Lettura& vecchia, const std::vector<std::string>& righe, bool scritto = true);   // scritto: falso = l'anteprima
Risultato linee_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
// K-047: i turni (comando_turni.cpp): i comandi che scrivono turni.json, e l'elenco; su un pacchetto gia' letto per le prove interne.
Risultato esegui_turno(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_turni(const DefinizioneComando& c, const Parametri& p);
struct TurnoSu {
    Lettura nuova;
    Risultato uscita;
};
TurnoSu turno_su(const DefinizioneComando& comando, const Parametri& parametri, const Lettura& vecchia, const std::vector<std::string>& righe);
Risultato turni_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
// K-048: i preavvisi (comando_preavvisi.cpp): i comandi che scrivono preavvisi.json, e l'elenco; su un pacchetto gia' letto per le prove interne.
Risultato esegui_preavviso(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_preavvisi(const DefinizioneComando& c, const Parametri& p);
struct PreavvisoSu {
    Lettura nuova;
    Risultato uscita;
};
PreavvisoSu preavviso_su(const DefinizioneComando& comando, const Parametri& parametri, const Lettura& vecchia, const std::vector<std::string>& righe);
Risultato preavvisi_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
// K-031: le schede persona (comando_schede_persona.cpp).
Risultato esegui_leggi_schede_persona(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_scheda_persona(const DefinizioneComando& c, const Parametri& p);   // i comandi a mano che scrivono schede_persona.json
Risultato esegui_schede_persona(const DefinizioneComando& c, const Parametri& p);
Risultato esegui_proponi_legami(const DefinizioneComando& c, const Parametri& p);   // K-034
Risultato esegui_legami_persona(const DefinizioneComando& c, const Parametri& p);    // K-034
// K-034: i comandi che leggono soltanto, su una lettura gia' fatta (anche in memoria, per le prove).
Risultato proponi_legami_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
Risultato legami_persona_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
Risultato posti_liberi_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
Risultato confronta_schede_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);
// K-031: gli stessi calcoli su un pacchetto gia' letto (le prove interne: un pacchetto in memoria, senza cassaforte). file_xlsx: i byte del
// file del committente; righe: i valori dell'ingresso standard.
struct SchedePersonaLette {
    Lettura nuova;
    Risultato uscita;
};
SchedePersonaLette leggi_schede_persona_su(const DefinizioneComando& comando, const Parametri& parametri, const Lettura& vecchia,
                                           const std::string& file_xlsx);
struct SchedaPersonaSu {
    Lettura nuova;
    Risultato uscita;
};
SchedaPersonaSu scheda_persona_su(const DefinizioneComando& comando, const Parametri& parametri, const Lettura& vecchia,
                                  const std::vector<std::string>& righe);
Risultato schede_persona_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc);

}  // namespace kzero::api
