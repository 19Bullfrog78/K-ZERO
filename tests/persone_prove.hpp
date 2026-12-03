#pragma once
// K-Zero - strumenti delle prove delle schede persona (K-031): il pacchetto di prova (il demo con i codici esterni del K-019, il contratto
// CT-PERSONE e il profilo PSP-CVA di tests/esempi/k031-persone, nella forma del file vero: due righe dei titoli, caselle unite, caselle
// vero/falso, testi vuoti, ore come data e ora del 01/01/2000), il file Excel costruito dal testo (nessun .xlsx nel deposito) e i comandi
// sul pacchetto in memoria (leggi_schede_persona_su e scheda_persona_su, senza cassaforte). Dati inventati.
//
// Le righe di schede.tsv (presa in carico delle prove: 2026-09-10): 1001 andata e 1002 ritorno di "Rossi, Anna" al Centro diurno Il Faro
// (SC-CENTRO, dal codice esterno della scuola), dal lunedi' al venerdi' (la 1001 della nostra ditta, la 1002 con due ditte: da decidere);
// 1003 andata di "Bianchi, Luca" al "Laboratorio Arcobaleno" (non riconosciuto: resta il testo) martedi' e giovedi', senza ditte (da
// decidere); 1004 ritorno di "Bianchi, Lucca" (forse la stessa persona) da Valfonda, Piazza Grande (dal nome) con un'altra ditta; 1005
// andata di "Verdi, Marta" alla Scuola media Valfonda con il Dal (2026-09-01) prima della presa in carico (serve una scelta); in fondo
// una riga di soli testi vuoti.
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "elenco_a_mano_prove.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "lettore.hpp"
#include "schede_prove.hpp"
#include "xlsx_prove.hpp"

namespace kzero::prove::persone {

using kzero::api::ErroreKZero;
using kzero::api::JsonDati;
using kzero::api::Lettura;
using kzero::api::PacchettoInMemoria;
using kzero::api::Parametri;
using kzero::api::trova_comando;
namespace chiusura = kzero::api::chiusura;

inline const std::string kCartella31 = KZERO_CARTELLA_PROVE "/esempi/k031-persone";
using Righe = schede::Righe;

inline Righe righe_k031() { return schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella31 + "/schede.tsv")); }
inline std::vector<std::string> unioni_k031() {
    std::vector<std::string> out;
    std::istringstream in(elenco_a_mano::leggi_testo(kCartella31 + "/unioni.txt"));
    for (std::string r; std::getline(in, r);)
        if (!r.empty()) out.push_back(r);
    return out;
}
// Il file Excel: il foglio "Sheet1" con le righe e le caselle unite (senza "unioni": il foglio senza le caselle unite).
inline std::string file_k031(const Righe& righe, bool unioni = true, bool in_linea = false) {
    xlsx::Foglio f{"Sheet1", righe, in_linea, unioni ? unioni_k031() : std::vector<std::string>{}};
    return xlsx::file_xlsx(std::vector<xlsx::Foglio>{f});
}

inline PacchettoInMemoria da_lettura(const Lettura& l) {
    PacchettoInMemoria m;
    for (const auto& [f, d] : l.documenti) m.file[f] = chiusura::testo_file(d);
    return m;
}

// Il pacchetto di prova: il demo con i codici esterni del K-019, il contratto CT-PERSONE (CVA, ALFA) e il profilo PSP-CVA.
inline PacchettoInMemoria base() {
    PacchettoInMemoria m = elenco_a_mano::pacchetto_di_prova();
    JsonDati d = JsonDati::parse(m.file.at("contratti.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella31 + "/contratti_in_piu.json"));
    for (const JsonDati& y : in_piu.at("contratti")) d.at("contratti").push_back(y);
    m.file["contratti.json"] = d.dump(2);
    m.file["profili_schede_persona.json"] = elenco_a_mano::leggi_testo(kCartella31 + "/profili_schede_persona.json");
    return m;
}

inline Lettura lettura(const PacchettoInMemoria& m) {
    Lettura l = kzero::api::leggi_pacchetto(m);
    if (!l.forma_valida()) {
        std::string t;
        for (const auto& p : l.problemi) t += p.where.file + " " + p.where.pointer + "\n";
        throw std::logic_error("pacchetto di prova non valido:\n" + t);
    }
    return l;
}

inline Parametri par(const std::string& riferimento, const char* data) {
    Parametri p;
    p.riferimento = riferimento;
    p.data_sblocco = day_from_text(data);
    p.utente = "TITOLARE";
    p.includi_dati_personali = p.includi_dati_particolari = true;
    return p;
}

struct Passo {
    PacchettoInMemoria m;
    std::string uscita;
};
// kzero leggi-schede-persona sul pacchetto in memoria (profilo PSP-CVA, contratto CT-PERSONE, presa in carico "data").
inline Passo leggi(const PacchettoInMemoria& m, const std::string& file, const char* data = "2026-09-10",
                   const std::function<void(Parametri&)>& cambia = {}) {
    Parametri p = par("mail del committente (prova)", data);
    p.profilo = "PSP-CVA";
    p.contratto = "CT-PERSONE";
    if (cambia) cambia(p);
    const kzero::api::SchedePersonaLette x = kzero::api::leggi_schede_persona_su(*trova_comando("leggi-schede-persona"), p, lettura(m), file);
    return {da_lettura(x.nuova), x.uscita.uscita};
}
// Un comando a mano sul pacchetto in memoria; righe: i valori dell'ingresso standard.
inline Passo passo(const PacchettoInMemoria& m, const std::string& comando, const Parametri& p, const std::vector<std::string>& righe = {}) {
    const kzero::api::SchedaPersonaSu x = kzero::api::scheda_persona_su(*trova_comando(comando), p, lettura(m), righe);
    return {da_lettura(x.nuova), x.uscita.uscita};
}
// Il pacchetto dopo la prima lettura del file di prova, con la scelta per la 1005 e la stessa persona per la 1002 (quello delle prove dei
// comandi a mano).
inline PacchettoInMemoria letto() {
    return leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) {
               p.validita_schede = "1005=presa-in-carico";
               p.stessa_persona = "1002=1001";
           }).m;
}
// Il codice e il messaggio dell'errore (vuoto se nessun errore).
inline std::string errore(const std::function<void()>& f) {
    try {
        f();
    } catch (const ErroreKZero& e) {
        return e.definizione().codice + ": " + e.messaggio();
    }
    return std::string();
}

}  // namespace kzero::prove::persone
