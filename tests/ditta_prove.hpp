#pragma once
// K-Zero - strumenti delle prove delle schede della ditta (K-029): il pacchetto della dimostrazione del K-028 (posti_prove.hpp) con il comune
// inventato di tests/esempi/k029-ditta, e i comandi che scrivono le schede della ditta sul pacchetto in memoria (scheda_ditta_su, senza
// cassaforte). Dati inventati.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "errori.hpp"
#include "esecutori.hpp"
#include "posti_prove.hpp"

namespace kzero::prove::ditta {

using kzero::api::JsonDati;
using kzero::api::Lettura;
using kzero::api::Parametri;
using kzero::api::PacchettoInMemoria;
namespace chiusura = kzero::api::chiusura;
using kzero::api::ErroreKZero;
using kzero::api::SchedaDittaSu;
using kzero::api::scheda_ditta_su;
using kzero::api::trova_comando;
using kzero::prove::posti::pacchetto_dimostrazione;

inline const std::string kCartella29 = KZERO_CARTELLA_PROVE "/esempi/k029-ditta";

inline PacchettoInMemoria da_lettura(const Lettura& l) {
    PacchettoInMemoria m;
    for (const auto& [f, d] : l.documenti) m.file[f] = chiusura::testo_file(d);
    return m;
}

// Il pacchetto della dimostrazione del K-028 con il comune inventato e il suo contratto (CT-COMUNE).
inline PacchettoInMemoria base() {
    PacchettoInMemoria m = pacchetto_dimostrazione();
    for (const char* x : {"committenti", "contratti"}) {
        JsonDati d = JsonDati::parse(m.file.at(std::string(x) + ".json"));
        const JsonDati in_piu = JsonDati::parse(kzero::prove::elenco_a_mano::leggi_testo(kCartella29 + "/" + x + "_in_piu.json"));
        for (const JsonDati& y : in_piu.at(x)) d.at(x).push_back(y);
        m.file[std::string(x) + ".json"] = d.dump(2);
    }
    return m;
}

// Un comando che scrive le schede della ditta, sul pacchetto in memoria; l'uscita in testo.
struct Passo {
    PacchettoInMemoria m;
    std::string uscita;
};
inline Parametri par(const std::string& riferimento, const char* data) {
    Parametri p;
    p.riferimento = riferimento;
    p.data_sblocco = day_from_text(data);
    p.utente = "TITOLARE";
    p.includi_dati_personali = p.includi_dati_particolari = true;
    return p;
}
inline Passo passo(const PacchettoInMemoria& m, const std::string& comando, const Parametri& p, const std::vector<std::string>& righe = {}) {
    const Lettura l = punti::lettura(m);
    const SchedaDittaSu x = scheda_ditta_su(*trova_comando(comando), p, l, righe);
    return {da_lettura(x.nuova), x.uscita.uscita};
}
// Il codice e il messaggio dell'errore di un passo (vuoto se nessun errore).
inline std::string errore(const std::function<void()>& f) {
    try {
        f();
    } catch (const ErroreKZero& e) {
        return e.definizione().codice + ": " + e.messaggio();
    }
    return std::string();
}

// La proposta della dimostrazione: la copia della 4000911/1 con il 2o giro diviso in due (una riga di scuola dopo Lagobello) e Castelrovo
// spostato prima di Pradello.
inline const std::vector<std::string> kGiroDiviso = {"nome: Pradello, giro diviso",
                                              "sposta fermata: F-CASTELROVO prima F-PRADELLO/1",
                                              "orario: F-CASTELROVO 07:00",
                                              "orario: F-PRADELLO/1 07:08",
                                              "aggiungi fermata dopo F-LAGOBELLO: 07:30 / SC-PRIM / scende 10 / km 4,0",
                                              "orario: F-MONTEBRINO 07:38",
                                              "orario: L-PRIM/2 07:45",
                                              "scendono: L-PRIM/2 6",
                                              "orario: F-PRADELLO/2 07:52",
                                              "orario: L-PRIM/3 08:00"};

inline PacchettoInMemoria con_la_copia(const PacchettoInMemoria& m, bool legata) {
    Parametri p = par("proposta del 20/11 (prova)", "2026-11-20");
    p.contratto = "CT-SCU";
    p.copia = "SCH-4000911-1";
    PacchettoInMemoria x = passo(m, "nuova-scheda-ditta", p, kGiroDiviso).m;
    if (legata) {
        Parametri q = par("proposta del 20/11 (prova)", "2026-11-20");
        q.scheda = "SD-000001";
        q.committente = "SCH-4000911-1";
        x = passo(x, "lega-scheda-ditta", q).m;
    }
    return x;
}
inline PacchettoInMemoria stato(const PacchettoInMemoria& m, const std::string& scheda, const std::string& st, const char* data,
                         std::optional<const char*> dal = std::nullopt, const std::vector<std::string>& righe = {}) {
    Parametri p = par("decisione (prova)", data);
    p.scheda = scheda;
    p.stato = st;
    if (dal) p.dal = day_from_text(*dal);
    return passo(m, "stato-scheda-ditta", p, righe).m;
}


}  // namespace kzero::prove::ditta
