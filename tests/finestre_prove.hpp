#pragma once
// K-Zero - strumenti delle prove delle finestre dei centri e del calendario delle schede persona (K-032): il pacchetto di prova del K-031
// (persone_prove.hpp) con le aggiunte di tests/esempi/k032-finestre/aggiunte.json (il centro socio-educativo SC-SOCIO 09:00-16:30 con il
// calendario CAL-SOCIO, chiuso a Natale e aperto a Carnevale; il centro di terapie SC-TERAPIE senza orari; il calendario CAL-SCUOLA della
// scuola media; il bordo della ditta ALFA: 20 e 20 minuti sul SC-SOCIO, anticipo 5 sul SC-TERAPIE), scuole.json alla versione 2 e
// aziende.json alla 9 (il bordo della ditta c'e' dalla 5), e le schede di tests/esempi/k032-finestre/schede.tsv (presa in carico 2026-09-10, dal 2026-09-14 al 2027-06-30).
// Lo stesso pacchetto sul disco lo prepara tests/programma/prepara_k032.cmake. Dati inventati.
//
// Le schede (in ordine, SP-000001 ... SP-000007): 2001 andata e 2002 ritorno di "Neri, Paolo" (PT-000001) al SC-SOCIO dal lunedi' al
// venerdi' (andata 09:00; ritorno 16:15, il venerdi' 15:45: fuori dalla regola, un orario da confermare); 2003 andata di "Gialli, Sara"
// (PT-000002) al SC-SOCIO il mercoledi' alle 08:45 (prima dell'apertura); 2004 andata e 2005 ritorno di "Viola, Marco" (PT-000003) al
// SC-TERAPIE il martedi' (appuntamento 10:00, fine della seduta 11:00); 2006 andata di "Blu, Elena" (PT-000004) alla "Palestra comunale di
// Pradello" (non riconosciuta) il giovedi' alle 14:00; 2007 andata di "Rosa, Luca" (PT-000005) alla scuola media alle 07:45. Tutte della
// nostra ditta (ALFA).
#include <string>

#include "persone_prove.hpp"

namespace kzero::prove::finestre {

using kzero::api::JsonDati;
using kzero::api::PacchettoInMemoria;

inline const std::string kCartella32 = KZERO_CARTELLA_PROVE "/esempi/k032-finestre";

// Le aggiunte del K-032 a un pacchetto del K-031 (in memoria).
inline PacchettoInMemoria con_le_aggiunte(PacchettoInMemoria m) {
    const JsonDati a = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella32 + "/aggiunte.json"));
    JsonDati luoghi = JsonDati::parse(m.file.at("luoghi.json"));
    for (const JsonDati& x : a.at("luoghi")) luoghi.at("luoghi").push_back(x);
    m.file["luoghi.json"] = luoghi.dump(2);
    JsonDati scuole = JsonDati::parse(m.file.at("scuole.json"));
    scuole["schema_versione"] = 2;
    for (JsonDati& s : scuole.at("scuole")) {
        const std::string c = s.at("codice").get<std::string>();
        if (a.at("calendari_scuole").contains(c)) s["calendario"] = a.at("calendari_scuole").at(c);
    }
    for (const JsonDati& x : a.at("scuole")) scuole.at("scuole").push_back(x);
    m.file["scuole.json"] = scuole.dump(2);
    JsonDati calendari = JsonDati::parse(m.file.at("calendari.json"));
    for (const JsonDati& x : a.at("calendari")) calendari.at("calendari").push_back(x);
    m.file["calendari.json"] = calendari.dump(2);
    JsonDati aziende = JsonDati::parse(m.file.at("aziende.json"));
    aziende["schema_versione"] = 9;
    for (JsonDati& z : aziende.at("aziende")) {
        const std::string c = z.at("azienda").get<std::string>();
        if (a.at("finestre_centri").contains(c)) z["finestre_centri"] = a.at("finestre_centri").at(c);
    }
    m.file["aziende.json"] = aziende.dump(2);
    return m;
}

// Il pacchetto di prova senza le schede persona.
inline PacchettoInMemoria base() { return con_le_aggiunte(persone::base()); }

inline persone::Righe righe_k032() { return schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella32 + "/schede.tsv")); }
// Il file Excel delle schede, nella forma del K-031 (le stesse caselle unite).
inline std::string file_k032() { return persone::file_k031(righe_k032()); }

// Il pacchetto con le schede lette (presa in carico 2026-09-10; la 2002 della persona della 2001, la 2005 della 2004).
inline PacchettoInMemoria letto() {
    return persone::leggi(base(), file_k032(), "2026-09-10", [](kzero::api::Parametri& p) { p.stessa_persona = "2002=2001;2005=2004"; }).m;
}

// Cambia un file JSON del pacchetto in memoria.
template <typename F>
inline PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, F&& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}

}  // namespace kzero::prove::finestre
