#pragma once
// K-Zero - strumenti delle prove del legame persona -> scheda servizio (K-034): il pacchetto della dimostrazione del K-029 (ditta_prove.hpp:
// le nove schede del K-028 sul contratto CT-SCU, l'elenco del committente con i punti, i limiti dei posti, il comune inventato) con le schede
// in piu' di tests/esempi/k034-legami e le schede persona scritte con i comandi a mano (contratto CT-SCU: committente CVA, ditta ALFA). I
// comandi girano sul pacchetto in memoria (senza cassaforte). Dati inventati.
//
// Le schede in piu' (contratto CT-SCU, presa in carico 2026-09-10, dal 14/09/2026, da lunedi' a venerdi', calendario SCOLASTICO):
// - 4000931/1 andata: casa PAP-341 07:30 -> Centro diurno Il Faro (L-CENTRO) 08:00;
// - 4000932/1 ritorno: L-CENTRO 16:00 -> casa PAP-341 16:30 (dal 16/11, nella versione 2, un'andata: PAP-341 07:30 -> L-CENTRO 08:00);
// - 4000933/1 andata: casa PAP-342 07:15, casa PAP-343 07:30 (la casa di nessuno) -> L-CENTRO 08:05 (dal 16/11, nella versione 2, a due giri:
//   PAP-342 due volte);
// - 4000934/1 andata: casa PAP-346 07:00 -> Croce di Pradello, parcheggio (L-TRASB-CROCE, trasbordo autorizzato solo a voce) 07:12;
// - 4000936/1 andata: casa PAP-349 06:55 -> Ponte di Sorgenta, piazzale (L-TRASB-PONTE, trasbordo con il documento) 07:10;
// - 4000937/1 ritorno: L-TRASB-PONTE 16:20 -> casa PAP-349 16:40;
// - 4000938/1 ritorno: L-TRASB-CROCE 16:15 -> casa PAP-346 16:30;
// e, sul contratto CT-ASILO (ditta BETA), 4000935/1 andata: casa PAP-341 07:40 -> L-CENTRO 08:10.
//
// Le schede persona della base (tutte CT-SCU, "fa: nostra", dal 2026-09-14 al 2027-06-12, lunedi', mercoledi' e giovedi'):
// - SP-000001 andata e SP-000002 ritorno di PT-000001 (casa PAP-341, L-CENTRO, 08:00 e 16:00);
// - SP-000003 andata di PT-000002 (casa PAP-342);
// - SP-000004 andata di PT-000003 (casa PAP-345: nessuna scheda passa da li'; la 4000933 passa dalla casa di nessuno PAP-343);
// - SP-000005 andata e SP-000006 ritorno di PT-000004 (casa PAP-346: trasbordo a Croce di Pradello);
// - SP-000007 andata e SP-000008 ritorno di PT-000005 (casa PAP-349: trasbordo al Ponte di Sorgenta);
// - SP-000009 andata di PT-000006 (casa PAP-350, con il punto fuori casa a Castelrovo, Alto: F-CASTELROVO-ALTO, tutti i giorni) a L-CENTRO,
//   con l'accompagnatore.
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "ditta_prove.hpp"
#include "esecutori.hpp"
#include "legami_persona.hpp"
#include "persone_prove.hpp"

namespace kzero::prove::legami {

using kzero::api::JsonDati;
using kzero::api::Lettura;
using kzero::api::PacchettoInMemoria;
using kzero::api::Parametri;

inline const std::string kCartella34 = KZERO_CARTELLA_PROVE "/esempi/k034-legami";

inline schede::Righe righe_k034(const std::string& file) {
    return schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella34 + "/" + file));
}
// I fogli di una lettura: prefisso "" (le schede in piu'), "altra-ditta-" (CT-ASILO), "modifiche-" (le versioni 2).
inline schede::Fogli fogli_k034(const std::string& prefisso) {
    return {righe_k034(prefisso + "schede.tsv"), righe_k034(prefisso + "fermate.tsv"), righe_k034("date.tsv"), {}};
}

// Il pacchetto della dimostrazione del K-029 con le schede in piu' (nessuna scheda persona).
inline PacchettoInMemoria con_le_schede() {
    PacchettoInMemoria m = ditta::base();
    m = posti::con_tutte_le_schede(m, fogli_k034(""), "2026-09-10");
    return posti::con_tutte_le_schede(m, fogli_k034("altra-ditta-"), "2026-09-10", "CT-ASILO");
}
// Le versioni 2 della 4000932 e della 4000933 (presa in carico 2026-11-12).
inline PacchettoInMemoria con_le_modifiche(const PacchettoInMemoria& m) {
    return posti::con_tutte_le_schede(m, fogli_k034("modifiche-"), "2026-11-12");
}

// Come nelle prove del K-029 (tests/test_schede_ditta.cpp): una versione nuova della 4000911/1 del committente (nove a Lagobello) che vale dal
// giorno "dal", letta il giorno "presa": dopo di lei si sceglie quale scheda vale (kzero quale-vale).
inline PacchettoInMemoria con_la_versione_nuova_911(const PacchettoInMemoria& m, const char* presa, const char* dal) {
    schede::Fogli f = posti::fogli_k028();
    for (auto& x : f.schede)
        if (x.at(0) == "4000911 / 1") x.at(13) = "#34";
    for (auto& x : f.fermate) {
        if (x.at(0) == "4000911 / 1" && x.at(1) == "07:22") x.at(4) = "#9";
        if (x.at(0) == "4000911 / 1" && x.at(1) == "07:35") x.at(5) = "#15";
    }
    const Lettura l = persone::lettura(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{schede::tabella(f.schede), schede::tabella(f.fermate), schede::tabella(f.date), {}}, *pr, idx, false);
    DateChoices scelte;
    scelte.by_nr[card_nr_key("4000911 / 1", *pr)] = DateChoice{DateChoice::Kind::Date, *day_from_text(dal)};
    const CardsMerge x = merge_cards(l.pacchetto, *pr, "CT-SCU", *day_from_text(presa), "schede di dopo (prova)", scelte, r);
    namespace sc = kzero::api::schede;
    return ditta::da_lettura(
        sc::con_conti(sc::con_documenti(l, sc::documenti_dopo(l, x.cards, l.pacchetto.removed_cards, x.added, x.removed, x.cuts, x.new_homes))));
}

inline Parametri par(const char* data = "2026-09-12", const std::string& riferimento = "telefonata del 12/9 (prova)") {
    return persone::par(riferimento, data);
}
inline persone::Passo passo(const PacchettoInMemoria& m, const std::string& comando, const Parametri& p,
                            const std::vector<std::string>& righe = {}) {
    return persone::passo(m, comando, p, righe);
}
inline std::string errore(const PacchettoInMemoria& m, const std::string& comando, const Parametri& p, const std::vector<std::string>& righe = {}) {
    return persone::errore([&] { persone::passo(m, comando, p, righe); });
}

// Una scheda persona nuova (CT-SCU, "fa: nostra"): persona vuota = una persona nuova.
inline PacchettoInMemoria scheda_nuova(const PacchettoInMemoria& m, const std::string& persona, const std::string& nome, const std::string& verso,
                                       const std::string& partenza, const std::string& arrivo, const std::string& ora,
                                       const std::vector<std::string>& altre = {}) {
    Parametri p = par();
    p.contratto = "CT-SCU";
    p.persona = persona;
    std::vector<std::string> righe = {"dal: 2026-09-14", "al: 2027-06-12", "verso: " + verso, "partenza: " + partenza, "arrivo: " + arrivo,
                                      "fa: nostra", "lunedi: " + ora, "mercoledi: " + ora, "giovedi: " + ora};
    if (persona.empty()) righe.insert(righe.begin(), "nome: " + nome);
    for (const std::string& x : altre) righe.push_back(x);
    return passo(m, "nuova-scheda-persona", p, righe).m;
}
inline PacchettoInMemoria casa(const PacchettoInMemoria& m, const std::string& persona, const std::string& codice, const char* dal = "2026-09-14") {
    Parametri p = par();
    p.persona = persona;
    p.dal = day_from_text(dal);
    return passo(m, "casa-persona", p, {"casa: " + codice}).m;
}

// La base: le schede in piu' e le schede persona con le case (nessun legame).
inline PacchettoInMemoria base() {
    PacchettoInMemoria m = con_le_schede();
    m = scheda_nuova(m, "", "Bruno, Ada (inventato)", "andata", "casa", "L-CENTRO", "08:00");                    // SP-000001, PT-000001
    m = scheda_nuova(m, "PT-000001", "", "ritorno", "L-CENTRO", "casa", "16:00");                                // SP-000002
    m = scheda_nuova(m, "", "Conti, Elio (inventato)", "andata", "casa", "L-CENTRO", "08:05");                   // SP-000003, PT-000002
    m = scheda_nuova(m, "", "Dalla, Ivo (inventato)", "andata", "casa", "L-CENTRO", "08:05");                    // SP-000004, PT-000003
    m = scheda_nuova(m, "", "Ferri, Olga (inventato)", "andata", "casa", "L-CENTRO", "08:20");                   // SP-000005, PT-000004
    m = scheda_nuova(m, "PT-000004", "", "ritorno", "L-CENTRO", "casa", "16:00");                                // SP-000006
    m = scheda_nuova(m, "", "Galli, Ugo (inventato)", "andata", "casa", "L-CENTRO", "08:20");                    // SP-000007, PT-000005
    m = scheda_nuova(m, "PT-000005", "", "ritorno", "L-CENTRO", "casa", "16:00");                                // SP-000008
    m = scheda_nuova(m, "", "Lenti, Rea (inventato)", "andata", "casa", "L-CENTRO", "08:00", {"accompagnatore: si"});   // SP-000009, PT-000006
    m = casa(m, "PT-000001", "PAP-341");
    m = casa(m, "PT-000002", "PAP-342");
    m = casa(m, "PT-000003", "PAP-345");
    m = casa(m, "PT-000004", "PAP-346");
    m = casa(m, "PT-000005", "PAP-349");
    Parametri p = par();
    p.persona = "PT-000006";
    p.dal = day_from_text("2026-09-14");
    m = passo(m, "casa-persona", p, {"casa: PAP-350", "via: Via dei Pini", "civico: 2", "comune: Castelrovo"}).m;
    p.al = day_from_text("2027-06-12");
    return passo(m, "punto-persona", p, {"verso: andata", "luogo: F-CASTELROVO-ALTO"}).m;
}

// kzero lega-persona sul pacchetto in memoria: la scheda persona, il --dal, le righe.
inline Parametri par_legame(const std::string& scheda, const char* dal, const char* data = "2026-09-12") {
    Parametri p = par(data);
    p.scheda = scheda;
    p.dal = day_from_text(dal);
    return p;
}
inline PacchettoInMemoria lega(const PacchettoInMemoria& m, const std::string& scheda, const char* dal, const std::vector<std::string>& righe) {
    return passo(m, "lega-persona", par_legame(scheda, dal), righe).m;
}

inline Lettura lettura(const PacchettoInMemoria& m) { return persone::lettura(m); }

// Un comando che legge soltanto (kzero proponi-legami, legami-persona, posti-liberi, confronta-schede, controlla) sul pacchetto in memoria,
// con quella visibilita'; "cambia" aggiunge i parametri del comando.
inline std::string leggi(const PacchettoInMemoria& m, const std::string& comando, const std::function<void(Parametri&)>& cambia = {},
                         kzero::api::Visibilita v = kzero::api::Visibilita{true, true}, bool json = false) {
    Parametri p = par();
    p.argomenti = {"(in memoria)"};
    p.includi_dati_personali = v.personali;
    p.includi_dati_particolari = v.particolari;
    if (json) p.formato = kzero::api::Formato::Json;
    if (cambia) cambia(p);
    kzero::api::accesso::LetturaPerComando lc;
    lc.lettura = lettura(m);
    lc.visibilita = v;
    const kzero::api::DefinizioneComando& c = *kzero::api::trova_comando(comando);
    if (comando == "proponi-legami") return kzero::api::proponi_legami_su(c, p, std::move(lc)).uscita;
    if (comando == "legami-persona") return kzero::api::legami_persona_su(c, p, std::move(lc)).uscita;
    if (comando == "posti-liberi") return kzero::api::posti_liberi_su(c, p, std::move(lc)).uscita;
    if (comando == "confronta-schede") return kzero::api::confronta_schede_su(c, p, std::move(lc)).uscita;
    if (comando == "controlla") return kzero::api::controlla_su(c, p, std::move(lc)).uscita;
    throw std::logic_error("comando che non legge soltanto: " + comando);
}

// I problemi del legame di kzero controlla (K-CTR-214 variante 15 e K-CTR-238 ... 244) come "K-CTR-nnn vN" per ogni giorno.
struct Visto {
    std::string codice;   // "K-CTR-238 v0"
    std::string scheda;   // la scheda persona (parametro "scheda"), se c'e'
    std::vector<std::string> giorni;
};

}  // namespace kzero::prove::legami
