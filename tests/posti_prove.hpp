#pragma once
// K-Zero - strumenti delle prove dei posti liberi per giro (K-028): il pacchetto di prova costruito in memoria con le letture del programma
// (il pacchetto delle schede del K-026, il mezzo da 17 posti, le nove schede e gli utenti di tests/esempi/k028-posti: dati inventati), e i
// limiti e le scelte scritti in giri.json come li scrivono i comandi.
//
// Le schede (contratto CT-SCU, committente CVA, ditta ALFA):
// - 4000911/1 andata della primaria a tre giri, mezzo ALFA-17 (17 posti): 1o giro 07:00-07:15 (14), 2o 07:15-07:35 (16), 3o 07:35-07:50 (5,
//   Pradello la 2a volta);
// - 4000912/1 infanzia a due giri (ALFA-01, 16 posti), l'accompagnatore sale all'asilo e scende alla fine; passa dal punto di trasbordo Croce
//   di Pradello alle 07:15 (nessuna salita sulla scheda), dove arriva il disabile della 4000919/1 (coincidenza);
// - 4000913/1 individualizzata e attrezzata (un disabile, ALFA-01, 07:05-08:20): sullo stesso mezzo della 4000912/1 in tutti e due i giri;
// - 4000914/1 infanzia a due giri (ALFA-02) con due persone senza punto che scendono al centro diurno dopo l'asilo;
// - 4000915/1 ritorno della primaria a due giri (ALFA-03, 12 posti);
// - 4000916/1 con una targa che non c'e' (posti non calcolabili);
// - 4000917/1 media con ALFA-05 (35 posti e 20 in piedi): 38 a bordo per 4 minuti e 1,5 km (in piedi ammessi);
// - 4000918/1 infanzia con ALFA-05: 37 a bordo (in piedi mai per l'infanzia: grave);
// - 4000919/1 individualizzata (un disabile) che finisce al punto di trasbordo Croce di Pradello alle 07:12 (coincidenza, K-023).
// Gli utenti: AMBRA, CELESTE, CORALLO, FUCSIA, INDACO (primaria, attivi), OCRA (sospeso), LILLA e PERLA (doppie), ORO (anche il ritorno),
// ROSA, SABBIA, SALVIA, SMERALDO, TURCHESE, AVORIO, CORVO (infanzia).
#include <string>
#include <vector>

#include "posti.hpp"
#include "punti_prove.hpp"

namespace kzero::prove::posti {

using kzero::api::JsonDati;
using kzero::api::Lettura;
using kzero::api::PacchettoInMemoria;

inline const std::string kCartella28 = KZERO_CARTELLA_PROVE "/esempi/k028-posti";

inline schede::Righe righe_k028(const std::string& file) {
    return schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella28 + "/" + file));
}
inline schede::Fogli fogli_k028() { return {righe_k028("schede.tsv"), righe_k028("fermate.tsv"), righe_k028("date.tsv"), {}}; }

// La lettura delle schede con la scelta "attivazione"; ogni scheda del file deve leggersi (una scheda ferma e' un errore della prova).
inline PacchettoInMemoria con_tutte_le_schede(const PacchettoInMemoria& m, const schede::Fogli& f, const std::string& presa,
                                              const std::string& contratto = "CT-SCU") {
    const Lettura l = kzero::api::leggi_pacchetto(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{schede::tabella(f.schede), schede::tabella(f.fermate), schede::tabella(f.date), {}}, *pr, idx, false);
    for (const CardRead& c : r.cards)
        if (c.fault)
            throw std::logic_error("scheda di prova che non si legge: " + c.nr + " (variante " + std::to_string(static_cast<int>(*c.fault)) + ", " +
                                   c.fault_sheet + " riga " + std::to_string(c.fault_row) + ", " + c.fault_column + ")");
    return schede::con_schede(m, f, presa, contratto);
}

// Il pacchetto delle schede del K-026 con i mezzi in piu' del K-028 (senza schede ne' elenco: per le prove che cambiano le schede).
inline PacchettoInMemoria base_k028() {
    PacchettoInMemoria m = schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(m.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    m.file["mezzi.json"] = mezzi.dump(2);
    return m;
}

// Il pacchetto di prova: il mezzo da 17 posti, le schede lette, gli utenti letti dal testo dell'elenco (lettura completa).
inline PacchettoInMemoria pacchetto_k028() {
    PacchettoInMemoria m = schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(m.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    m.file["mezzi.json"] = mezzi.dump(2);
    m = con_tutte_le_schede(m, fogli_k028(), "2026-09-10");
    const Lettura l = kzero::api::leggi_pacchetto(m);
    const Index idx(l.pacchetto);
    const ReadingProfile* profilo = idx.reading_profile("PR-CVA");
    const ListRead r = read_list(schede::tabella(righe_k028("elenco.tsv")), *profilo, idx, 2026, nullptr);
    const ListMerge x = merge_list(l.pacchetto, *profilo, 2026, r, true, std::string(64, 'd'));
    m.file["elenco_utenti.json"] = kzero::api::chiusura::testo_file(kzero::api::elenco::documento_con(l, x.list, x.last_number));
    return m;
}

// Il riferimento a un giro della versione in vigore quel giorno (come lo scrivono i comandi).
inline GiroRef giro_ref(const Package& p, const std::string& scheda, int giro, const std::string& giorno = "2026-11-23") {
    for (const ServiceCard& s : p.service_cards)
        if (s.code == scheda) {
            const CardVersion* v = card_version_on(s, *day_from_text(giorno));
            if (!v) throw std::logic_error("scheda senza versione quel giorno: " + scheda);
            GiroRef r;
            r.card_id = s.id;
            r.giro = giro;
            r.version = v->number;
            r.giri = static_cast<int>(card_giri(v->card, Index(p)).giri.size());
            return r;
        }
    throw std::logic_error("scheda che non c'e': " + scheda);
}

// giri.json con queste voci (JSON come lo scrivono i comandi: tests/test_posti.cpp lo rilegge con la lettura del programma).
inline JsonDati giro_json(const GiroRef& r) {
    return JsonDati{{"scheda", r.card_id}, {"giro", r.giro}, {"versione", r.version}, {"giri", r.giri}};
}
inline PacchettoInMemoria con_giri(const PacchettoInMemoria& m, const JsonDati& limiti, const JsonDati& scelte = JsonDati::array()) {
    PacchettoInMemoria out = m;
    out.file["giri.json"] = JsonDati{{"schema", "giri"}, {"schema_versione", 1}, {"limiti", limiti}, {"scelte", scelte}}.dump(2);
    return out;
}
inline JsonDati limite_servizio(const std::string& numero, int posti, const std::string& dal = "2026-09-14") {
    return JsonDati{{"servizio", {{"committente", "CVA"}, {"numero", numero}}}, {"posti", posti}, {"dal", dal}, {"riferimento", "decisione del titolare (prova)"},
                    {"data", "2026-09-10"}};
}
inline JsonDati limite_giro(const GiroRef& g, int posti, const std::string& dal = "2026-09-14") {
    return JsonDati{{"giro", giro_json(g)}, {"posti", posti}, {"dal", dal}, {"riferimento", "decisione del titolare (prova)"}, {"data", "2026-09-10"}};
}
inline JsonDati limite_mezzo(const std::string& mezzo, int posti, const std::string& dal = "2026-09-14") {
    return JsonDati{{"mezzo", mezzo}, {"posti", posti}, {"dal", dal}, {"riferimento", "decisione del titolare (prova)"}, {"data", "2026-09-10"}};
}
inline JsonDati scelta(const GiroRef& g, const std::string& strada, const std::string& dal = "2026-09-14") {
    return JsonDati{{"giro", giro_json(g)}, {"strada", strada}, {"dal", dal}, {"riferimento", "riunione del 10/9 (prova)"}, {"data", "2026-09-10"},
                    {"utente", "TITOLARE"}};
}

// I punti della dimostrazione (dati inventati): il 3o giro della 4000911/1 (cinque attivi e il sospeso sbloccato solo il mercoledi'), le due
// doppie, il ritorno, i sette bambini della 4000914/1.
inline PacchettoInMemoria con_i_punti(const PacchettoInMemoria& m) {
    using punti::punto;
    using punti::regola;
    using punti::utente;
    return punti::con_elenco(m, [](ClientList& l, const Package& p) {
        for (const char* n : {"AMBRA LUCA", "CELESTE PIA", "CORALLO ADA", "FUCSIA LEO", "INDACO RITA"})
            punto(utente(l, n), "AM", "2026-09-14", {regola(p, "SCH-4000911-1", "F-PRADELLO", 2)});
        ListUser& o = utente(l, "OCRA DINO");
        ListUserUnlock s("AM", "mail del committente del 10/9", *day_from_text("2026-09-10"), {});
        s.all_days = false;
        s.days.add(Weekday::Wednesday);
        o.unlocks.push_back(s);
        punto(o, "AM", "2026-09-14", {regola(p, "SCH-4000911-1", "F-PRADELLO", 2)});
        punto(utente(l, "LILLA NINO"), "AM", "2026-09-14", {regola(p, "SCH-4000911-1", "F-PRADELLO", 1), regola(p, "SCH-4000911-1", "F-CASTELROVO", 1)},
              PointOrigin::Manual, "mail del committente del 8/9");
        punto(utente(l, "PERLA GINO"), "AM", "2026-09-14", {regola(p, "SCH-4000911-1", "F-CASTELROVO", 1), regola(p, "SCH-4000911-1", "F-LAGOBELLO", 1)},
              PointOrigin::Manual, "mail del committente del 8/9");
        punto(utente(l, "ORO MARA"), "RM", "2026-09-14", {regola(p, "SCH-4000915-1", "F-PRADELLO", 1)});
        for (const char* n : {"ROSA ELI", "SABBIA TEO", "SALVIA ANNA"})
            punto(utente(l, n), "AM", "2026-09-21", {regola(p, "SCH-4000914-1", "F-LAGOBELLO", 1)});
        for (const char* n : {"SMERALDO PIO", "TURCHESE GAIA", "AVORIO LIA", "CORVO BEA"})
            punto(utente(l, n), "AM", "2026-09-21", {regola(p, "SCH-4000914-1", "F-PRADELLO", 1)});
    });
}

// Il pacchetto della dimostrazione: i punti, il limite 15 per il servizio 4000911 e il limite 5 per il suo 3o giro.
inline PacchettoInMemoria pacchetto_dimostrazione() {
    const PacchettoInMemoria m = con_i_punti(pacchetto_k028());
    const Package p = punti::lettura(m).pacchetto;
    return con_giri(m, JsonDati::array({limite_servizio("4000911", 15), limite_giro(giro_ref(p, "SCH-4000911-1", 3), 5)}));
}

}  // namespace kzero::prove::posti
