#pragma once
// K-Zero - strumenti delle prove della catena A -> B dei legami (K-038): la base delle prove del legame (tests/legami_prove.hpp: il pacchetto
// del K-029 con le schede di tests/esempi/k034-legami e le nove schede persona) con le schede in piu' di tests/esempi/k038-catena e tre schede
// persona nuove. I comandi girano sul pacchetto in memoria (senza cassaforte). Dati inventati.
//
// Le schede in piu' (contratto CT-SCU, presa in carico 2026-09-10, dal 14/09/2026, calendario SCOLASTICO, da lunedi' a venerdi' tranne la
// 4000963):
// - 4000961/1 andata (la scheda A del caso del supervisore): casa PAP-352 08:05 -> Ponte di Sorgenta, piazzale (L-TRASB-PONTE) 08:21;
// - 4000962/1: L-TRASB-PONTE 08:25 -> Centro diurno Il Faro (L-CENTRO) 08:50 (attesa 4 minuti);
// - 4000963/1 (solo lunedi', martedi' e mercoledi'): L-TRASB-PONTE 08:30 -> L-CENTRO 08:45 (attesa 9 minuti, al centro all'ora della persona);
// - 4000964/1: L-TRASB-PONTE 08:15 -> L-CENTRO 08:35 (passa dal trasbordo prima della A);
// - 4000965/1: L-CENTRO 17:00 -> L-TRASB-PONTE 17:20 (passa dal centro prima del trasbordo; al ritorno, dopo la A);
// - 4000967/1 ritorno (la scheda A del ritorno): L-TRASB-PONTE 16:40 -> casa PAP-352 16:55;
// - 4000968/1: L-CENTRO 16:10 -> L-TRASB-PONTE 16:30 (attesa 10 minuti);
// - 4000969/1: L-CENTRO 16:20 -> L-TRASB-PONTE 16:45 (al trasbordo dopo la A);
// - 4000970/1 andata: casa PAP-353 07:30 -> Croce di Pradello, parcheggio (L-TRASB-CROCE, autorizzato solo a voce) 07:45;
// - 4000971/1: L-TRASB-CROCE 07:50 -> il luogo privato porta a porta PAP-354 08:00 -> L-CENTRO 08:10;
// e, sul contratto CT-ASILO (ditta BETA), 4000966/1: L-TRASB-PONTE 08:24 -> L-CENTRO 08:44.
//
// Le schede persona nuove (CT-SCU, "fa: nostra", dal 2026-09-14 al 2027-06-12, lunedi', mercoledi' e giovedi'):
// - SP-000010 andata (casa -> L-CENTRO, 08:45) e SP-000011 ritorno (L-CENTRO -> casa, 16:00) di PT-000007 (casa PAP-352);
// - SP-000012 andata di PT-000008 (casa PAP-353) al centro privato PAP-354, 08:00.
#include <string>
#include <vector>

#include "legami_prove.hpp"

namespace kzero::prove::catena {

namespace le = kzero::prove::legami;
using kzero::api::PacchettoInMemoria;

inline const std::string kCartella38 = KZERO_CARTELLA_PROVE "/esempi/k038-catena";

inline schede::Fogli fogli_k038(const std::string& prefisso) {
    const auto righe = [](const std::string& file) { return schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella38 + "/" + file)); };
    return {righe(prefisso + "schede.tsv"), righe(prefisso + "fermate.tsv"), righe("date.tsv"), {}};
}

// La base delle prove del legame con le schede in piu' (nessuna scheda persona nuova).
inline PacchettoInMemoria con_le_schede() {
    PacchettoInMemoria m = le::base();
    m = posti::con_tutte_le_schede(m, fogli_k038(""), "2026-09-10");
    return posti::con_tutte_le_schede(m, fogli_k038("altra-ditta-"), "2026-09-10", "CT-ASILO");
}

// La base: le schede in piu' e le tre schede persona nuove con le case (nessun legame).
inline PacchettoInMemoria base() {
    PacchettoInMemoria m = con_le_schede();
    m = le::scheda_nuova(m, "", "Moro, Lia (inventato)", "andata", "casa", "L-CENTRO", "08:45");   // SP-000010, PT-000007
    m = le::scheda_nuova(m, "PT-000007", "", "ritorno", "L-CENTRO", "casa", "16:00");              // SP-000011
    m = le::scheda_nuova(m, "", "Neri, Teo (inventato)", "andata", "casa", "PAP-354", "08:00");    // SP-000012, PT-000008
    m = le::casa(m, "PT-000007", "PAP-352");
    return le::casa(m, "PT-000008", "PAP-353");
}

// Le schede del K-039 (tests/esempi/k039-orari-b; contratto CT-SCU, presa in carico 2026-09-10, dal 14/09/2026, calendario SCOLASTICO, da
// lunedi' a venerdi'):
// - 4000972/1: L-TRASB-PONTE 08:25 -> L-CENTRO 08:50 (le ore della 4000962, un'altra scheda);
// - 4000973/1: L-TRASB-PONTE 08:21 -> L-CENTRO 08:48 (al trasbordo alla stessa ora della A 4000961: attesa 0);
// - 4000974/1: L-CENTRO 16:15 -> L-TRASB-PONTE 16:40 (al trasbordo alla stessa ora della A del ritorno 4000967: attesa 0);
// - 4000975/1: L-TRASB-PONTE 08:10 -> L-TRASB-CROCE 08:15 -> L-TRASB-PONTE 08:30 -> L-CENTRO 08:55 (passa due volte dal Ponte: la 1a prima
//   della A, la 2a dopo);
// - 4000976/1 ritorno: L-CENTRO 15:50 -> il luogo privato porta a porta PAP-354 16:00 -> L-TRASB-CROCE 16:10;
// - 4000977/1 ritorno: L-TRASB-CROCE 16:15 -> casa PAP-353 16:30.
inline const std::string kCartella39 = KZERO_CARTELLA_PROVE "/esempi/k039-orari-b";

inline PacchettoInMemoria con_le_schede_k039(const PacchettoInMemoria& m) {
    const auto righe = [](const std::string& file) { return schede::righe_tsv(elenco_a_mano::leggi_testo(kCartella39 + "/" + file)); };
    return posti::con_tutte_le_schede(m, {righe("schede.tsv"), righe("fermate.tsv"), righe("date.tsv"), {}}, "2026-09-10");
}

// Una versione nuova della 4000962 (due alunni salgono al Ponte), letta il "presa" e scelta dal "dal" (K-029: per kzero quale-vale).
inline PacchettoInMemoria con_la_versione_nuova_962(const PacchettoInMemoria& m, const char* presa, const char* dal) {
    schede::Fogli f = fogli_k038("");
    for (auto& x : f.schede)
        if (x.at(0) == "4000962 / 1") x.at(13) = "#2";
    for (auto& x : f.fermate)
        if (x.at(0) == "4000962 / 1" && x.at(1) == "08:25") x.at(4) = "#2";
    for (auto& x : f.fermate)
        if (x.at(0) == "4000962 / 1" && x.at(1) == "08:50") x.at(5) = "#2";
    const kzero::api::Lettura l = persone::lettura(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{schede::tabella(f.schede), schede::tabella(f.fermate), schede::tabella(f.date), {}}, *pr, idx, false);
    DateChoices scelte;
    scelte.by_nr[card_nr_key("4000962 / 1", *pr)] = DateChoice{DateChoice::Kind::Date, *day_from_text(dal)};
    const CardsMerge x = merge_cards(l.pacchetto, *pr, "CT-SCU", *day_from_text(presa), "schede di dopo (prova)", scelte, r);
    namespace sc = kzero::api::schede;
    return ditta::da_lettura(
        sc::con_conti(sc::con_documenti(l, sc::documenti_dopo(l, x.cards, l.pacchetto.removed_cards, x.added, x.removed, x.cuts, x.new_homes))));
}

// Le righe dei legami del caso del supervisore (andata e ritorno di PT-000007).
inline const std::string kA = "regola: SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE";
inline const std::string kAR = "regola: SCH-4000967-1 / L-TRASB-PONTE -> PAP-352";
inline std::string con_b(const std::string& a, const std::string& giorni, const std::string& b) {
    return a + (giorni.empty() ? std::string() : " / " + giorni) + " / scheda b: " + b;
}

}  // namespace kzero::prove::catena
