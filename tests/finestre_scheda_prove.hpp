#pragma once
// K-Zero - strumenti delle prove delle finestre dei centri sull'ora della scheda legata (K-035): la base del K-034 (legami_prove.hpp, nessun
// legame) con le aggiunte di tests/esempi/k035-finestre/aggiunte.json (il centro diurno SC-QUERCIA 09:00-16:30 senza "arrivo entro": per il
// regolamento R-TN del contratto CT-SCU arrivo dalle 09:00 alle 09:30, partenza dalle 16:00 alle 16:30; il centro di terapie SC-TERAPIE
// 08:00-18:00, con l'orario fisso), le schede servizio di tests/esempi/k035-finestre (contratto CT-SCU, presa in carico 2026-09-10, dal
// 14/09/2026 al 12/06/2027, calendario SCOLASTICO, mezzo AA 106 AA) e le schede persona scritte con i comandi a mano. Lo stesso pacchetto sul
// disco lo prepara tests/programma/prepara_k035.cmake. Dati inventati.
//
// Le schede servizio: 4000951 andata PAP-361 08:40 -> La Quercia 09:05; 4000952 andata PAP-362 08:20, PAP-365 08:30 -> La Quercia 08:50
// (prima dell'apertura); 4000953 andata PAP-363 09:15 -> La Quercia 09:40 (fuori dalla regola, dentro l'orario del centro); 4000954 andata
// PAP-364 09:00 -> La Quercia 09:20; 4000955 ritorno La Quercia 16:00 -> PAP-361 16:25; 4000956 ritorno La Quercia 16:45 (dopo la chiusura) ->
// PAP-362 17:10; 4000957 ritorno Centro terapie Il Ponte 10:50 -> PAP-366 11:15.
//
// Le schede persona (CT-SCU, "fa: nostra", dal 2026-09-14 al 2027-06-12, lunedi', mercoledi' e giovedi', orario provvisorio del committente):
// - SP-000010 andata (09:00) e SP-000011 ritorno (16:15) di PT-000007, casa PAP-361: legate alla 4000951 (09:05, dentro) e alla 4000955
//   (16:00, dentro);
// - SP-000012 andata (09:00) e SP-000013 ritorno (16:15) di PT-000008, casa PAP-362: legate alla 4000952 (08:50) e alla 4000956 (16:45),
//   fuori dall'orario del centro (K-CTR-219 variante 2);
// - SP-000014 andata (09:00) di PT-000009, casa PAP-363: legata alla 4000953 (09:40, fuori dalla regola: K-CTR-220 variante 2; nel pacchetto
//   "derogato" coperta da una deroga dal 2026-10-05 al 2026-11-30: prima K-CTR-220 variante 2, dopo la fine variante 3);
// - SP-000015 andata di PT-000010, casa PAP-364: orario della ditta cambiato alle 09:20, legata alla 4000954 (09:20: uguale);
// - SP-000016 andata (08:50, prima dell'apertura: K-CTR-219 variante 1 del K-032) di PT-000011, casa PAP-365: legata alla 4000952 (08:50:
//   uguale, nessun avviso in piu');
// - SP-000017 ritorno (11:00, la fine della seduta) di PT-000012 dal centro di terapie, casa PAP-366: legata alla 4000957 (ritorno con
//   l'orario fisso: non controllabile).
#include <string>
#include <vector>

#include "legami_prove.hpp"

namespace kzero::prove::finestre_scheda {

using kzero::api::JsonDati;
using kzero::api::PacchettoInMemoria;
using kzero::api::Parametri;
namespace le = kzero::prove::legami;

inline const std::string kCartella35 = KZERO_CARTELLA_PROVE "/esempi/k035-finestre";

// Le aggiunte del K-035 (luoghi e scuole) a un pacchetto in memoria.
inline PacchettoInMemoria con_le_aggiunte(PacchettoInMemoria m) {
    const JsonDati a = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella35 + "/aggiunte.json"));
    for (const char* file : {"luoghi", "scuole"}) {
        JsonDati d = JsonDati::parse(m.file.at(std::string(file) + ".json"));
        for (const JsonDati& x : a.at(file)) d.at(file).push_back(x);
        m.file[std::string(file) + ".json"] = d.dump(2);
    }
    return m;
}

inline schede::Fogli fogli_k035() {
    return {schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella35 + "/schede.tsv")),
            schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella35 + "/fermate.tsv")), le::righe_k034("date.tsv"), {}};
}

// Le righe della deroga di SP-000014 nel pacchetto "derogato" (dalle 09:30 alle 09:45: copre le 09:40 della 4000953).
inline const std::vector<std::string> kDeroga = {"giorni: lunedi, mercoledi, giovedi", "dalle: 09:30", "alle: 09:45",
                                                 "motivo: inserimento graduale (inventato)", "autorizzata da: responsabile del centro (inventato)"};
inline const char* kDerogaDal = "2026-10-05";
inline const char* kDerogaAl = "2026-11-30";

// La base: le schede servizio e le schede persona con le case, nessun legame.
inline PacchettoInMemoria base() {
    PacchettoInMemoria m = con_le_aggiunte(le::base());
    m = posti::con_tutte_le_schede(m, fogli_k035(), "2026-09-10");
    m = le::scheda_nuova(m, "", "Alberti, Nina (inventato)", "andata", "casa", "L-QUERCIA", "09:00");    // SP-000010, PT-000007
    m = le::scheda_nuova(m, "PT-000007", "", "ritorno", "L-QUERCIA", "casa", "16:15");                   // SP-000011
    m = le::scheda_nuova(m, "", "Bassi, Teo (inventato)", "andata", "casa", "L-QUERCIA", "09:00");       // SP-000012, PT-000008
    m = le::scheda_nuova(m, "PT-000008", "", "ritorno", "L-QUERCIA", "casa", "16:15");                   // SP-000013
    m = le::scheda_nuova(m, "", "Corsi, Lia (inventato)", "andata", "casa", "L-QUERCIA", "09:00");       // SP-000014, PT-000009
    m = le::scheda_nuova(m, "", "Donati, Pia (inventato)", "andata", "casa", "L-QUERCIA", "09:00");      // SP-000015, PT-000010
    m = le::scheda_nuova(m, "", "Esposti, Ivo (inventato)", "andata", "casa", "L-QUERCIA", "08:50");     // SP-000016, PT-000011
    m = le::scheda_nuova(m, "", "Fabbri, Ada (inventato)", "ritorno", "L-TERAPIE", "casa", "11:00");     // SP-000017, PT-000012
    m = le::casa(m, "PT-000007", "PAP-361");
    m = le::casa(m, "PT-000008", "PAP-362");
    m = le::casa(m, "PT-000009", "PAP-363");
    m = le::casa(m, "PT-000010", "PAP-364");
    m = le::casa(m, "PT-000011", "PAP-365");
    m = le::casa(m, "PT-000012", "PAP-366");
    // L'orario della ditta di SP-000015: cambiato alle 09:20 (dentro la regola).
    Parametri p = le::par();
    p.scheda = "SP-000015";
    p.dal = day_from_text("2026-09-14");
    return le::passo(m, "orario-persona", p, {"lunedi: 09:20", "mercoledi: 09:20", "giovedi: 09:20"}).m;
}

// I legami (scritti con kzero lega-persona, dal 2026-09-14).
inline PacchettoInMemoria legato(const PacchettoInMemoria& b) {
    PacchettoInMemoria m = b;
    m = le::lega(m, "SP-000010", "2026-09-14", {"regola: SCH-4000951-1 / PAP-361 -> L-QUERCIA"});
    m = le::lega(m, "SP-000011", "2026-09-14", {"regola: SCH-4000955-1 / L-QUERCIA -> PAP-361"});
    m = le::lega(m, "SP-000012", "2026-09-14", {"regola: SCH-4000952-1 / PAP-362 -> L-QUERCIA"});
    m = le::lega(m, "SP-000013", "2026-09-14", {"regola: SCH-4000956-1 / L-QUERCIA -> PAP-362"});
    m = le::lega(m, "SP-000014", "2026-09-14", {"regola: SCH-4000953-1 / PAP-363 -> L-QUERCIA"});
    m = le::lega(m, "SP-000015", "2026-09-14", {"regola: SCH-4000954-1 / PAP-364 -> L-QUERCIA"});
    m = le::lega(m, "SP-000016", "2026-09-14", {"regola: SCH-4000952-1 / PAP-365 -> L-QUERCIA"});
    return le::lega(m, "SP-000017", "2026-09-14", {"regola: SCH-4000957-1 / L-TERAPIE -> PAP-366"});
}
inline PacchettoInMemoria legato() { return legato(base()); }

// Lo stesso pacchetto con la deroga di SP-000014 (dal 2026-10-05 al 2026-11-30, 09:30-09:45, a meta' dei periodi): l'unica differenza.
inline PacchettoInMemoria derogato(const PacchettoInMemoria& m) {
    Parametri p = le::par();
    p.scheda = "SP-000014";
    p.dal = day_from_text(kDerogaDal);
    p.al = day_from_text(kDerogaAl);
    return le::passo(m, "deroga-persona", p, kDeroga).m;
}

}  // namespace kzero::prove::finestre_scheda
