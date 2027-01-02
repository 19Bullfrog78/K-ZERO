// K-Zero - la voce del registro degli accessi dice il vero in tutti i comandi che scrivono nella cassaforte (K-046, punto 0a). Una prova per comando,
// con le quattro combinazioni di --includi-dati-personali e --includi-dati-particolari, in anteprima e con --scrivi: le classi "mostrate" della voce
// sono quelle chieste (quello che l'uscita ha potuto mostrare), e senza opzioni nessuna. Con le due opzioni l'uscita e' diversa da quella senza:
// il caso mostra davvero dei dati, se no la prova non direbbe niente. I comandi che non mostrano mai una classe scrivono sempre "nessuna".
// Le linee le prova tests/programma/riservatezza_k045.cmake. Sabotaggio: per ognuno, la voce che dice "nessuna". Dati inventati.
#include <gtest/gtest.h>

#include <fstream>
#include <functional>
#include <map>
#include <regex>
#include <set>

#include "comandi_prove.hpp"
#include "disco.hpp"
#include "finestre_scheda_prove.hpp"
#include "legami_prove.hpp"
#include "turni_prove.hpp"
#include "xlsx_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using kzero::api::JsonDati;
using kzero::api::PacchettoInMemoria;
using kzero::api::Risultato;

namespace {

const std::string kPwNuova = "un'altra frase lunga per chi legge";

struct Caso {
    std::string comando;
    std::function<PacchettoInMemoria()> base;
    Righe argomenti;                       // @P: la cartella del pacchetto chiuso; @F: il file da leggere
    Righe righe;                           // i valori dell'ingresso standard
    std::function<std::string()> file;     // il file da leggere
    enum class Mostra { Si, Mai } mostra = Mostra::Si;   // Mai: il comando non mostra mai niente di protetto, e la voce dice sempre "nessuna"
    bool opzioni = true;                   // falso: il comando non ha le opzioni --includi-dati-*
    bool anteprima = true;                 // falso: il comando scrive sempre
};
void PrintTo(const Caso& c, std::ostream* o) { *o << c.comando; }

std::string file_elenco() {
    const std::string s = "Scuola primaria Valfonda";
    return xlsx::file_righe({{"SCUOLA", "FERMATA", "COMUNE", "FRAZIONE", "VIA", "CIVICO", "UTENTE", "CLASSE", "SEZ.", "STATO", "PERCORSI", "ORARI MATTINA", "ORARI POMERIGGIO"},
                             {s, "", "Pradello", "Croce", "via dei Larici", "4", "ROSSI ANNA", "#3", "A", "ATTIVO", "AM/ALFA RM/ALFA", "AM: 08:00 LU-MA-ME-GI-VE", ""}});
}
Righe con_rif(Righe a, const char* data = "2026-09-12") {
    a.insert(a.end(), {"--riferimento", "mail di prova", "--data", data});
    return a;
}
// I pacchetti di partenza, fatti una volta per prova.
PacchettoInMemoria con_una_casa_da_vedere() {   // la scheda SP-000003 scrive un indirizzo diverso dalla casa della persona (K-CTR-232)
    PacchettoInMemoria m = persone::letto();
    kzero::api::Parametri p = persone::par("telefonata del 12/9 (prova)", "2026-09-12");
    p.persona = "PT-000002";
    p.dal = day_from_text("2026-09-14");
    return persone::passo(m, "casa-persona", p, {"casa: CASA-0002", "via: Via dei Tigli", "civico: 9", "comune: Pradello"}).m;
}
PacchettoInMemoria da_decidere() {   // la scheda della ditta e' attrezzata (K-CTR-199)
    kzero::api::Parametri p = ditta::par("proposta (prova)", "2026-11-20");
    p.contratto = "CT-SCU";
    p.copia = "SCH-4000911-1";
    Righe righe = ditta::kGiroDiviso;
    righe.push_back("attrezzato: si");
    PacchettoInMemoria m = ditta::passo(ditta::base(), "nuova-scheda-ditta", p, righe).m;
    p = ditta::par("proposta (prova)", "2026-11-20");
    p.scheda = "SD-000001";
    p.committente = "SCH-4000911-1";
    m = ditta::stato(ditta::passo(m, "lega-scheda-ditta", p).m, "SD-000001", "mandata", "2026-11-21");
    m = ditta::stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    return legami::con_la_versione_nuova_911(m, "2026-11-26", "2026-11-26");
}
PacchettoInMemoria ora_confermata() {   // SP-000012: l'orario confermato dalla ditta, diverso dall'ora della scheda legata (K-CTR-245)
    kzero::api::Parametri p = legami::par();
    p.scheda = "SP-000012";
    p.dal = day_from_text("2026-09-14");
    return legami::passo(finestre_scheda::legato(), "orario-persona", p, {"lunedi: confermato"}).m;
}

std::vector<Caso> casi() {
    std::vector<Caso> v;
    const auto elenco = [&](const char* comando, Righe in_piu, Righe righe = {}) {
        Righe a = con_rif({"@P"});
        a.insert(a.end(), in_piu.begin(), in_piu.end());
        v.push_back({comando, [] { return punti::pacchetto_k027(); }, a, std::move(righe), {}});
    };
    // I turni (K-047): il mezzo che la persona non puo' guidare (K-CTR-068, l'abilitazione e' un dato personale) e quello non adatto al servizio (K-CTR-069, particolare).
    const auto mattina = [] {
        PacchettoInMemoria m = linee::pacchetto_demo();
        linee::cambia(m, "corse.json", [](kzero::api::JsonDati& d) {
            kzero::api::JsonDati c = linee::per_codice_json(d["corse"], "C-LIN-533");
            c["codice"] = "C-X-1";
            d["corse"].push_back(c);
        });
        return turni::passo_turno(m, "nuovo-turno", turni::riga("--turno T-MATTINA --azienda ALFA --ruolo autista"),
                                  {"calendario: CAL-LV-FER", "mezzo: ALFA-X30", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "corsa: C-X-1"}).m;
    };
    v.push_back({"nuovo-turno", mattina, con_rif({"@P", "--turno", "T-ALTRO", "--copia", "T-MATTINA", "--accetta-errori"}), {"mezzo: ALFA-07"}, {}});
    v.push_back({"cambia-turno", mattina, con_rif({"@P", "--turno", "T-MATTINA", "--dal", "2027-02-01", "--accetta-errori"}), {"mezzo: ALFA-07"}, {}});
    v.push_back({"correggi-turno", mattina, con_rif({"@P", "--turno", "T-MATTINA", "--versione", "1", "--accetta-errori"}), {"mezzo: ALFA-07"}, {}});
    // Togliendo una versione, o annullando la fine, tornano i giorni con quel mezzo.
    const auto con_errore = [mattina] { return turni::passo_turno(mattina(), "correggi-turno", turni::riga("--turno T-MATTINA --versione 1 --accetta-errori"), {"mezzo: ALFA-07"}).m; };
    v.push_back({"togli-turno", [con_errore] { return turni::passo_turno(con_errore(), "cambia-turno", turni::riga("--turno T-MATTINA --dal 2027-02-01"), {"mezzo: ALFA-X30"}).m; },
                 con_rif({"@P", "--turno", "T-MATTINA", "--versione", "2", "--accetta-errori"}), {}, {}});
    v.push_back({"fine-turno", [con_errore] { return turni::passo_turno(con_errore(), "fine-turno", turni::riga("--turno T-MATTINA --dal 2027-02-01")).m; },
                 con_rif({"@P", "--turno", "T-MATTINA", "--togli", "--accetta-errori"}), {}, {}});
    // I preavvisi (K-048): "da avvisare" dice il nome di chi fa il turno solo con i dati personali.
    const Righe quale = {"@P", "--corse", "C-LIN-533", "--dal", "2027-02-01", "--al", "2027-02-05"};
    const auto uno = [] {
        kzero::api::Parametri p = linee::par("2027-01-20");
        p.corse = "C-LIN-533";
        p.dal = day_from_text("2027-02-01");
        p.al = day_from_text("2027-02-05");
        return linee::da_lettura(kzero::api::preavviso_su(*kzero::api::trova_comando("nuovo-preavviso"), p, linee::lettura(linee::pacchetto_demo()), {"motivo: Neve"}).nuova);
    };
    v.push_back({"nuovo-preavviso", [] { return linee::pacchetto_demo(); }, con_rif(quale), {"motivo: Neve"}, {}});
    v.push_back({"correggi-preavviso", uno, con_rif({"@P", "--numero", "1"}), {"motivo: Sciopero"}, {}});
    v.push_back({"togli-preavviso", uno, con_rif({"@P", "--numeri", "1"}), {}, {}});
    // L'elenco utenti (K-019, K-020) e i punti (K-027).
    v.push_back({"leggi-elenco", [] { return elenco_a_mano::pacchetto_di_prova(); },
                 {"@F", "@P", "--profilo", "PR-CVA", "--anno-scolastico", "2026-2027", "--elenco", "completo"}, {}, file_elenco});
    v.push_back({"sblocco", [] { return punti::pacchetto_k027(); }, con_rif({"@P", "--utente-elenco", "U-000003", "--tratta", "AM"}), {}, {}, Caso::Mostra::Mai, false, false});
    elenco("aggiungi-in-elenco", {"--profilo", "PR-CVA"}, {"nome: GRIGI TINO", "scuola: Scuola primaria Valfonda", "stato: ATTIVO", "percorsi: AM/ALFA"});
    elenco("cambia-in-elenco", {"--utente-elenco", "U-000004"}, {"classe: 5"});
    elenco("togli-da-elenco", {"--utente-elenco", "U-000004"});
    v.push_back({"rimetti-in-elenco", [] {
                     return punti::con_elenco(punti::pacchetto_k027(), [](ClientList& l, const Package&) { punti::utente(l, "NERI MARCO").out_of_list = true; });
                 }, con_rif({"@P", "--utente-elenco", "U-000004"}), {}, {}});
    elenco("cancella-da-elenco", {"--utente-elenco", "U-000004"});
    elenco("assegna-punto", {"--utente-elenco", "U-000005", "--tratta", "AM", "--dal", "2026-09-21"}, {"punto: SCH-4000903-1 / F-CASTELROVO"});
    elenco("conferma-punti", {"--dal", "2026-09-21"}, {"U-000002 AM: SCH-4000901-1 / F-PRADELLO / 1"});
    elenco("non-frequenta", {"--utente-elenco", "U-000005", "--dal", "2026-11-02"}, {"motivo: famiglia", "nota: la famiglia lo accompagna"});
    // Le schede del committente (K-021) e i giri (K-028).
    v.push_back({"leggi-schede", [] { return schede::pacchetto_di_prova(); },
                 {"@F", "@P", "--profilo", "PS-CVA", "--contratto", "CT-SCU", "--data", "2026-11-16", "--riferimento", "mail di prova", "--validita", "attivazione"}, {},
                 [] { return schede::file_schede(schede::fogli_di_prova()); }});
    v.push_back({"togli-scheda", [] { return schede::pacchetto_con_schede(); }, con_rif({"@P", "--scheda", "SCH-4000123-3", "--tutte"}, "2026-11-17"), {}, {}, Caso::Mostra::Mai, false});
    v.push_back({"limite-posti", [] { return posti::pacchetto_dimostrazione(); },
                 con_rif({"@P", "--scheda", "SCH-4000913-1", "--giro", "1", "--dal", "2026-09-14"}), {"posti: 4"}, {}});
    v.push_back({"scelta-giro", [] { return posti::pacchetto_dimostrazione(); },
                 con_rif({"@P", "--scheda", "SCH-4000913-1", "--giro", "1", "--dal", "2026-10-05"}), {"strada: secondo_giro"}, {}});
    // Le schede della ditta (K-029): la 4000913/1 e' attrezzata (K-CTR-199, dati particolari).
    const auto copia_913 = [] {
        kzero::api::Parametri p = ditta::par("proposta (prova)", "2026-11-20");
        p.contratto = "CT-SCU";
        p.copia = "SCH-4000913-1";
        return ditta::passo(ditta::base(), "nuova-scheda-ditta", p, {"nome: Attrezzata, prova"}).m;
    };
    const auto legata_913 = [copia_913] {
        kzero::api::Parametri p = ditta::par("proposta (prova)", "2026-11-20");
        p.scheda = "SD-000001";
        p.committente = "SCH-4000913-1";
        return ditta::passo(copia_913(), "lega-scheda-ditta", p).m;
    };
    const auto mandata_913 = [legata_913] { return ditta::stato(legata_913(), "SD-000001", "mandata", "2026-11-21"); };
    const auto accettata_913 = [mandata_913] { return ditta::stato(mandata_913(), "SD-000001", "accettata", "2026-11-24", "2026-11-25"); };
    v.push_back({"nuova-scheda-ditta", [] { return ditta::base(); }, con_rif({"@P", "--contratto", "CT-SCU", "--copia", "SCH-4000913-1"}, "2026-11-20"), {"nome: Attrezzata, prova"}, {},
                 Caso::Mostra::Mai, false});   // una scheda nuova e' in bozza: non conta nei posti, e non ha ancora un legame
    v.push_back({"cambia-scheda-ditta", accettata_913, con_rif({"@P", "--scheda", "SD-000001"}, "2026-11-25"), {"nome: Attrezzata, corretta"}, {}});
    v.push_back({"lega-scheda-ditta", copia_913, con_rif({"@P", "--scheda", "SD-000001", "--committente", "SCH-4000913-1"}, "2026-11-20"), {}, {}});
    v.push_back({"stato-scheda-ditta", mandata_913, con_rif({"@P", "--scheda", "SD-000001", "--stato", "accettata", "--dal", "2026-11-25"}, "2026-11-24"), {}, {}});
    v.push_back({"quale-vale", da_decidere, con_rif({"@P", "--scheda", "SD-000001", "--committente", "SCH-4000911-1", "--dal", "2026-11-26"}, "2026-11-27"), {"vale: ditta"}, {}});
    v.push_back({"togli-scheda-ditta", accettata_913, con_rif({"@P", "--scheda", "SD-000001", "--tutte"}, "2026-11-25"), {}, {}});
    // Le schede persona (K-031 ... K-037).
    const auto persona = [&](const char* comando, std::function<PacchettoInMemoria()> base, Righe in_piu, Righe righe = {}) {
        Righe a = con_rif({"@P"});
        a.insert(a.end(), in_piu.begin(), in_piu.end());
        v.push_back({comando, std::move(base), a, std::move(righe), {}});
    };
    v.push_back({"leggi-schede-persona", [] { return persone::base(); },
                 {"@F", "@P", "--profilo", "PSP-CVA", "--contratto", "CT-PERSONE", "--data", "2026-09-10", "--riferimento", "mail di prova", "--validita-scheda",
                  "1005=presa-in-carico", "--stessa-persona", "1002=1001"},
                 {}, [] { return persone::file_k031(persone::righe_k031()); }});
    persona("nuova-scheda-persona", persone::letto, {"--contratto", "CT-PERSONE"},
            {"nome: Gialli, Paolo (inventato)", "dal: 2026-10-01", "al: 2027-06-30", "partenza: casa", "arrivo: L-CENTRO", "lunedi: 09:00", "fa: nostra", "attrezzato: si"});
    persona("cambia-scheda-persona", persone::letto, {"--scheda", "SP-000001", "--dal", "2026-11-02"}, {"lunedi: no"});
    persona("togli-scheda-persona", persone::letto, {"--scheda", "SP-000005", "--tutte"});
    persona("stessa-persona", persone::letto, {"--persona", "PT-000003", "--come", "PT-000002"});
    persona("cambia-persona", persone::letto, {"--persona", "PT-000003"}, {"nome: Bianchi, Luca"});
    persona("orario-persona", persone::letto, {"--scheda", "SP-000002", "--dal", "2026-09-21"}, {"lunedi: confermato"});
    persona("chi-fa-viaggio", persone::letto, {"--scheda", "SP-000002", "--dal", "2026-09-21"}, {"tutti: nostra"});
    persona("sospendi-schede-persona", [] { return finestre_scheda::legato(); }, {"--scheda", "SP-000014", "--dal", "2026-12-23", "--al", "2027-01-06"}, {"motivo: assenza"});
    persona("consegna-persona", persone::letto, {"--persona", "PT-000001", "--dal", "2026-09-14", "--al", "2026-12-22"},
            {"verso: ritorno", "luogo: casa", "documento: modulo di prova", "autorizzata da: genitore di prova"});
    persona("deroga-persona", [] { return finestre_scheda::legato(); }, {"--scheda", "SP-000014", "--dal", finestre_scheda::kDerogaDal, "--al", finestre_scheda::kDerogaAl}, finestre_scheda::kDeroga);
    persona("casa-persona", persone::letto, {"--persona", "PT-000001", "--dal", "2026-09-14"}, {"casa: CASA-0001", "via: Via dei Castagni", "civico: 7", "comune: Pradello"});
    persona("indirizzo-casa", con_una_casa_da_vedere, {"--casa", "CASA-0002"}, {"civico: 11"});
    persona("indirizzo-visto", con_una_casa_da_vedere, {"--scheda", "SP-000003"});
    persona("punto-persona", legami::base, {"--persona", "PT-000001", "--dal", "2026-09-14", "--al", "2027-06-12"},
            {"verso: ritorno", "luogo: F-CASTELROVO-ALTO", "giorni: mercoledi", "documento: modulo (inventato)", "autorizzata da: genitore di prova"});
    persona("lega-persona", legami::base, {"--scheda", "SP-000001", "--dal", "2026-09-14"}, {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO"});
    persona("conferma-legami", finestre_scheda::base, {"--dal", "2026-09-14"}, {"SP-000014: SCH-4000953-1 / PAP-363 / 1 -> L-QUERCIA / 1 / lunedi, mercoledi, giovedi"});
    persona("orario-visto", ora_confermata, {"--scheda", "SP-000012", "--giorno", "lunedi", "--dal", "2026-09-14"}, {"motivo: la famiglia preferisce cosi' (inventato)"});
    return v;
}

std::string senza_cassaforte(const std::string& t) { return std::regex_replace(t, std::regex("Cassaforte [0-9a-f]{32}, chiusura numero [0-9]+; registro degli accessi: [0-9]+ voc[ei]\\."), ""); }

// Un rifiuto dopo l'apertura della cassaforte, per ogni comando che scrive (anche le linee): gli argomenti e le righe che lo provocano, e il codice.
struct Rifiuto {
    std::string comando;
    std::function<PacchettoInMemoria()> base;
    Righe argomenti, righe;
    std::string codice;
    std::function<std::string()> file;
    bool opzioni = true;
};
void PrintTo(const Rifiuto& c, std::ostream* o) { *o << c.comando; }

std::vector<Rifiuto> rifiuti() {
    const auto k027 = [] { return punti::pacchetto_k027(); };
    const auto linee_due = [] { return linee::con_due_linee(linee::pacchetto_demo()); };
    const auto con = [](Righe in_piu, const char* data = "2026-11-27") {
        Righe a = con_rif({"@P"}, data);
        a.insert(a.end(), in_piu.begin(), in_piu.end());
        return a;
    };
    std::vector<Rifiuto> v = {
        {"leggi-elenco", [] { return elenco_a_mano::pacchetto_di_prova(); }, {"@F", "@P", "--profilo", "PR-CVA", "--anno-scolastico", "2026-2027", "--elenco", "completo"}, {},
         "K-ERR-044", [] { return xlsx::file_righe({{"SCUOLA", "UTENTE"}, {"Scuola primaria Valfonda", "ROSSI ANNA"}}); }},
        {"sblocco", k027, con({"--utente-elenco", "U-000099", "--tratta", "AM"}), {}, "K-ERR-048", {}, false},
        {"aggiungi-in-elenco", k027, con({"--profilo", "PR-CVA"}), {"nome: NERI MARCO", "scuola: Scuola primaria Valfonda", "stato: ATTIVO", "percorsi: AM/ALFA"}, "K-ERR-051", {}},
        {"cambia-in-elenco", k027, con({"--utente-elenco", "U-000004"}), {"classe: 4"}, "K-ERR-051", {}},
        {"togli-da-elenco", k027, con({"--utente-elenco", "U-000099"}), {}, "K-ERR-048", {}},
        {"rimetti-in-elenco", k027, con({"--utente-elenco", "U-000004"}), {}, "K-ERR-051", {}},
        {"cancella-da-elenco", k027, con({"--utente-elenco", "U-000099"}), {}, "K-ERR-048", {}},
        {"assegna-punto", k027, con({"--utente-elenco", "U-000005", "--tratta", "AM", "--dal", "2026-09-21"}), {"punto: SCH-4000999-1 / F-CASTELROVO"}, "K-ERR-057", {}},
        {"conferma-punti", k027, con({"--dal", "2026-09-21"}), {"U-000002 AM: SCH-4000901-1 / F-LAGOBELLO / 1"}, "K-ERR-057", {}},
        {"non-frequenta", k027, con({"--utente-elenco", "U-000099", "--dal", "2026-11-02"}), {"motivo: famiglia"}, "K-ERR-048", {}},
        {"leggi-schede", [] { return schede::pacchetto_di_prova(); },
         {"@F", "@P", "--profilo", "PS-CVA", "--contratto", "CT-NESSUNO", "--data", "2026-11-16", "--riferimento", "mail di prova", "--validita", "attivazione"}, {}, "K-ERR-052",
         [] { return schede::file_schede(schede::fogli_di_prova()); }},
        {"togli-scheda", [] { return schede::pacchetto_con_schede(); }, con({"--scheda", "SCH-4000999-1"}), {}, "K-ERR-054", {}, false},
        {"limite-posti", [] { return posti::pacchetto_dimostrazione(); }, con({"--mezzo", "ALFA-99", "--dal", "2026-09-14"}), {"posti: 4"}, "K-ERR-059", {}},
        {"scelta-giro", [] { return posti::pacchetto_dimostrazione(); }, con({"--scheda", "SCH-4000999-1", "--giro", "1", "--dal", "2026-10-05"}), {"strada: secondo_giro"}, "K-ERR-060", {}},
        {"nuova-scheda-ditta", [] { return ditta::base(); }, con({"--contratto", "CT-SCU", "--copia", "SCH-4000999-1"}), {"nome: Prova"}, "K-ERR-061", {}, false},
        {"cambia-scheda-ditta", [] { return ditta::con_la_copia(ditta::base(), true); }, con({"--scheda", "SD-000001"}), {"togli fermata: F-SORGENTA"}, "K-ERR-061", {}},
        {"stato-scheda-ditta", [] { return ditta::con_la_copia(ditta::base(), true); }, con({"--scheda", "SD-000001", "--stato", "respinta"}), {}, "K-ERR-062", {}},
        {"lega-scheda-ditta", [] { return ditta::con_la_copia(ditta::base(), true); }, con({"--scheda", "SD-000001", "--committente", "SCH-4000911-1"}), {}, "K-ERR-063", {}},
        {"quale-vale", [] { return ditta::con_la_copia(ditta::base(), true); }, con({"--scheda", "SD-000001", "--committente", "SCH-4000911-1", "--dal", "2026-11-26"}), {"vale: ditta"},
         "K-ERR-063", {}},
        {"togli-scheda-ditta", [] { return ditta::base(); }, con({"--scheda", "SD-000099"}), {}, "K-ERR-054", {}},
        {"leggi-schede-persona", [] { return persone::letto(); },
         {"@F", "@P", "--profilo", "PSP-CVA", "--contratto", "CT-PERSONE", "--data", "2026-09-10", "--riferimento", "mail di prova", "--stessa-persona", "1002=1001"}, {}, "K-ERR-066",
         [] { return persone::file_k031(persone::righe_k031()); }},
        {"nuova-scheda-persona", [] { return persone::letto(); }, con({"--contratto", "CT-PERSONE", "--persona", "PT-000099"}), {"dal: 2026-10-01", "al: 2027-06-30", "partenza: casa", "arrivo: L-CENTRO", "lunedi: 09:00"}, "K-ERR-064", {}},
        {"cambia-scheda-persona", [] { return persone::letto(); }, con({"--scheda", "SP-000001", "--dal", "2026-11-02"}), {"attrezzato: si"}, "K-ERR-065", {}},
        {"togli-scheda-persona", [] { return persone::letto(); }, con({"--scheda", "SP-000099"}), {}, "K-ERR-064", {}},
        {"stessa-persona", [] { return persone::letto(); }, con({"--persona", "PT-000001", "--come", "PT-000001"}), {}, "K-ERR-066", {}},
        {"cambia-persona", [] { return persone::letto(); }, con({"--persona", "PT-000099"}), {"nome: Verdi, Ugo (inventato)"}, "K-ERR-064", {}},
        {"orario-persona", [] { return persone::letto(); }, con({"--scheda", "SP-000099", "--dal", "2026-09-21"}), {"lunedi: confermato"}, "K-ERR-064", {}},
        {"chi-fa-viaggio", [] { return persone::letto(); }, con({"--scheda", "SP-000002", "--dal", "2026-09-21"}), {"lunedi: ditta ALFA"}, "K-ERR-067", {}},
        {"sospendi-schede-persona", [] { return persone::letto(); }, con({"--persona", "PT-000001", "--dal", "2026-12-23", "--al", "2026-12-01"}), {"motivo: assenza"}, "K-ERR-068", {}},
        {"consegna-persona", [] { return persone::letto(); }, con({"--persona", "PT-000001", "--dal", "2026-09-14", "--togli"}), {"verso: ritorno"}, "K-ERR-069", {}},
        {"deroga-persona", [] { return persone::letto(); }, con({"--scheda", "SP-000001", "--dal", "2026-09-14", "--togli"}), {}, "K-ERR-070", {}},
        {"casa-persona", [] { return persone::letto(); }, con({"--persona", "PT-000001", "--dal", "2026-09-14"}), {"casa: F-PRADELLO"}, "K-ERR-072", {}},
        {"indirizzo-casa", [] { return persone::letto(); }, con({"--casa", "CASA-0099"}), {"civico: 11"}, "K-ERR-072", {}},
        {"indirizzo-visto", [] { return persone::letto(); }, con({"--scheda", "SP-000001"}), {}, "K-ERR-072", {}},
        {"punto-persona", [] { return persone::letto(); }, con({"--punto", "PU-000099", "--togli"}), {}, "K-ERR-073", {}},
        {"lega-persona", [] { return legami::base(); }, con({"--scheda", "SP-000001", "--dal", "2026-09-14"}), {"regola: SCH-4000999-1 / PAP-341 -> L-CENTRO"}, "K-ERR-074", {}},
        {"conferma-legami", [] { return legami::base(); }, con({"--dal", "2026-09-14"}), {"SP-000001: SCH-4000999-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi"}, "K-ERR-074", {}},
        {"orario-visto", [] { return legami::base(); }, con({"--scheda", "SP-000001", "--giorno", "lunedi", "--dal", "2026-09-14"}), {"motivo: prova"}, "K-ERR-075", {}},
        {"lotto-linee", linee_due, con({"--lotto", "LOTTO-A", "--contratto", "CT-SCU"}), {"nome: Altro"}, "K-ERR-076", {}},
        {"nuova-linea", linee_due, con({"--contratto", "CT-NESSUNO"}), {"nome: Una linea"}, "K-ERR-076", {}},
        {"nuova-corsa-linea", linee_due, con({}), {"corsa: Una corsa"}, "K-ERR-076", {}},
        {"cambia-corsa-linea", linee_due, con({"--corsa", "CL-000001", "--dal", "2027-02-01"}), {"orario: F-NESSUNA 06:00"}, "K-ERR-076", {}},
        {"correggi-corsa-linea", linee_due, con({"--corsa", "CL-000099"}), {"corsa: Altro nome"}, "K-ERR-077", {}},
        {"correggi-linea", linee_due, con({"--linea", "LN-000099"}), {"nome: Altro nome"}, "K-ERR-077", {}},
        {"fine-linee", linee_due, con({"--linee", "LN-000002", "--dal", "2027-05-01", "--decisa-da", "committente"}), {}, "K-ERR-076", {}},
        {"togli-linea", linee_due, con({"--linea", "LN-000002"}), {}, "K-ERR-076", {}},
        {"togli-corsa-linea", linee_due, con({"--corsa", "CL-000099"}), {}, "K-ERR-077", {}},
        {"nuova-deviazione", linee_due, con({"--corsa", "CL-000001", "--dal", "2027-02-01"}), {"motivo: Lavori"}, "K-ERR-076", {}},
        {"correggi-deviazione", linee_due, con({"--corsa", "CL-000001", "--deviazione", "1"}), {"motivo: Lavori"}, "K-ERR-077", {}},
        // K-049: i turni che seguono chiedono una scelta (il punto di cambio non c'e' piu').
        {"nuova-deviazione", [=] {
             PacchettoInMemoria m = linee::con_turno(linee_due(), "T-LN", {"C-CL-000001"});
             linee::cambia(m, "turni.json", [](JsonDati& d) { linee::per_codice_json(d["turni"], "T-LN")["elementi"][0]["da"] = {{"luogo", "F-CASTELROVO-ALTO"}}; });
             return m;
         }, con({"--corsa", "CL-000001", "--dal", "2027-02-01"}), {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO"}, "K-ERR-083", {}},
        // Con --righe anche un comando che non leggeva niente legge le righe dei turni.
        {"togli-deviazione", [=] { return linee::passo(linee_due(), "nuova-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.dal = kzero::day_from_text("2027-02-01"); }, {"motivo: Lavori", "orario: F-STAZIONE 06:01"}).m; },
         con({"--corsa", "CL-000001", "--deviazione", "1", "--righe"}), {"turno T-NESSUNO: non la fa"}, "K-ERR-076", {}},
        {"chiudi-deviazione", linee_due, con({"--corsa", "CL-000001", "--deviazione", "1", "--al", "2027-02-01"}), {}, "K-ERR-077", {}},
        {"togli-deviazione", linee_due, con({"--corsa", "CL-000001", "--deviazione", "1"}), {}, "K-ERR-077", {}},
        {"interrompi-corse", linee_due, con({"--corse", "CL-000001", "--dal", "2027-02-01", "--decisa-da", "committente"}), {"motivo: Neve"}, "K-ERR-076", {}},   // K-048: senza la conferma
        {"correggi-interruzione", linee_due, con({"--corse", "CL-000001", "--dal", "2027-02-01"}), {"motivo: Neve"}, "K-ERR-077", {}},
        {"chiudi-interruzione", linee_due, con({"--corse", "CL-000001", "--dal", "2027-02-01", "--riapri"}), {}, "K-ERR-077", {}},
        {"togli-interruzione", linee_due, con({"--corse", "CL-000001", "--dal", "2027-02-01"}), {}, "K-ERR-077", {}},
        {"aggiungi-date-corsa", linee_due, con({"--corsa", "CL-000001", "--date", "2027-02-01"}), {"motivo: Fiera"}, "K-ERR-076", {}},
        {"togli-date-corsa", linee_due, con({"--corsa", "CL-000001", "--date", "2027-02-07"}), {}, "K-ERR-077", {}},
        {"nuovo-turno", linee_due, con({"--turno", "T-PRIMO", "--azienda", "ALFA", "--ruolo", "autista"}), {"nome: Primo"}, "K-ERR-079", {}},
        {"cambia-turno", linee_due, con({"--turno", "T-SCUOLA-1", "--dal", "2027-02-01"}), {"mezzo: ALFA-02"}, "K-ERR-078", {}},
        {"correggi-turno", linee_due, con({"--turno", "T-NESSUNO"}), {"nome: Primo"}, "K-ERR-080", {}},
        {"fine-turno", linee_due, con({"--turno", "T-SCUOLA-1", "--dal", "2026-10-20"}), {}, "K-ERR-079", {}},
        {"togli-turno", linee_due, con({"--turno", "T-PRIMO"}), {}, "K-ERR-079", {}},
        {"nuovo-preavviso", linee_due, con({"--corse", "C-CL-000001", "--dal", "2027-02-01", "--al", "2027-02-01"}), {"motivo: Neve"}, "K-ERR-081", {}},
        {"correggi-preavviso", linee_due, con({"--numero", "1"}), {"motivo: Neve"}, "K-ERR-082", {}},
        {"togli-preavviso", linee_due, con({"--numeri", "1"}), {}, "K-ERR-082", {}},
    };
    return v;
}
class RegistroDeiComandi : public ::testing::TestWithParam<Caso> {};

}  // namespace

TEST_P(RegistroDeiComandi, LaVoceDiceQuelloCheSiEVisto) {
    const Caso& c = GetParam();
    Prova p(c.base());
    if (c.file) std::ofstream(p.lavoro / "file.xlsx", std::ios::binary) << c.file();
    const Righe tutte = {"personali", "particolari"};
    for (const bool scrivi : {false, true}) {
        if (!scrivi && !c.anteprima) continue;
        std::string senza;
        for (const Righe& chieste : {Righe{}, Righe{"personali"}, Righe{"particolari"}, tutte}) {
            if (!c.opzioni && !chieste.empty()) continue;
            const fs::path chiuso = p.copia("lavoro");
            Righe a = {c.comando};
            for (const std::string& x : c.argomenti) a.push_back(x == "@P" ? chiuso.string() : x == "@F" ? (p.lavoro / "file.xlsx").string() : x);
            a.insert(a.end(), {"--utente", "A"});
            for (const std::string& x : chieste) a.push_back("--includi-dati-" + x);
            if (scrivi) a.insert(a.end(), {"--scrivi", chiuso.string()});
            const std::string uscita = senza_cassaforte(p.lancia(a, c.righe).uscita);
            const JsonDati v = p.voce(chiuso);
            const std::string dove = c.comando + (scrivi ? ", --scrivi" : ", anteprima") + ", opzioni " + JsonDati(chieste).dump();
            EXPECT_EQ(v.at("comando"), c.comando) << dove;
            EXPECT_EQ(v.at("classi_mostrate"), JsonDati(c.mostra == Caso::Mostra::Mai ? Righe{} : chieste)) << dove;
            if (chieste.empty()) senza = uscita;
            if (c.mostra != Caso::Mostra::Si) {
                EXPECT_EQ(uscita, senza) << dove << ": il comando mostra qualcosa";
            } else if (chieste == tutte) {
                EXPECT_NE(uscita, senza) << dove << ": il caso non mostra niente di protetto\n" << uscita;
            }
        }
    }
}
namespace {
class RifiutoDeiComandi : public ::testing::TestWithParam<Rifiuto> {};
}  // namespace
// K-046 (D1): un rifiuto con --scrivi dopo l'apertura della cassaforte lascia una voce in piu', con il comando, le classi chieste e il solo codice
// dell'errore; nient'altro cambia nella cartella, e la cassaforte si riapre (la voce si legge con kzero registro). Sabotaggi: la voce tolta; con il
// messaggio nella nota; con le classi "nessuna".
TEST_P(RifiutoDeiComandi, LasciaUnaVoceENientAltro) {
    const Rifiuto& c = GetParam();
    Prova p(c.base());
    if (c.file) std::ofstream(p.lavoro / "file.xlsx", std::ios::binary) << c.file();
    std::size_t voci = 1;   // la chiusura
    for (const Righe& chieste : {Righe{}, Righe{"personali"}, Righe{"particolari"}, Righe{"personali", "particolari"}}) {
        if (!c.opzioni && !chieste.empty()) continue;
        Righe a = {c.comando};
        for (const std::string& x : c.argomenti) a.push_back(x == "@P" ? p.base.string() : x == "@F" ? (p.lavoro / "file.xlsx").string() : x);
        a.insert(a.end(), {"--utente", "A", "--scrivi", p.base.string()});
        for (const std::string& x : chieste) a.push_back("--includi-dati-" + x);
        auto prima = contenuto(p.base);
        EXPECT_EQ(codice_dell_errore([&] { p.lancia(a, c.righe); }), c.codice) << c.comando;
        auto dopo = contenuto(p.base);
        EXPECT_NE(prima["registro.kzr"], dopo["registro.kzr"]) << c.comando;
        prima.erase("registro.kzr");
        dopo.erase("registro.kzr");
        EXPECT_TRUE(prima == dopo) << c.comando << ": il rifiuto ha cambiato qualcosa oltre al registro";
        const JsonDati j = JsonDati::parse(p.lancia({"registro", p.base.string(), "--utente", "A", "--formato", "json"}).uscita).at("voci");
        voci += 2;   // il rifiuto e kzero registro
        ASSERT_EQ(j.size(), voci) << c.comando;
        const JsonDati& v = j.at(voci - 2);
        EXPECT_EQ(v.at("comando"), c.comando);
        EXPECT_EQ(v.at("nota"), "rifiutato: " + c.codice) << c.comando;
        EXPECT_EQ(v.at("classi_mostrate"), JsonDati(chieste)) << c.comando;
        EXPECT_EQ(v.at("classi_aperte"), JsonDati(Righe{"personali", "particolari"})) << c.comando;
    }
}
INSTANTIATE_TEST_SUITE_P(Comandi, RifiutoDeiComandi, ::testing::ValuesIn(rifiuti()), [](const ::testing::TestParamInfo<Rifiuto>& i) {
    std::string n = i.param.comando + (i.param.codice == "K-ERR-083" ? "_i_turni" : "") + (std::count(i.param.argomenti.begin(), i.param.argomenti.end(), "--righe") ? "_con_le_righe" : "");
    std::replace(n.begin(), n.end(), '-', '_');
    return n;
});

INSTANTIATE_TEST_SUITE_P(Comandi, RegistroDeiComandi, ::testing::ValuesIn(casi()), [](const ::testing::TestParamInfo<Caso>& i) {
    std::string n = i.param.comando;
    std::replace(n.begin(), n.end(), '-', '_');
    return n;
});

// Ogni comando che scrive con --scrivi e' nella tabella qui sopra, tra le linee o tra quelli della cassaforte: uno nuovo non si dimentica.
TEST(RegistroDeiComandiTutti, OgniComandoCheScriveHaLaSuaProva) {
    const std::set<std::string> della_cassaforte = {"chiudi", "richiudi", "esporta", "aggiungi-utente", "togli-utente", "password", "conservazione", "cancella"};
    std::set<std::string> provati = della_cassaforte, rifiutati;
    for (const Rifiuto& c : rifiuti()) rifiutati.insert(c.comando);
    for (const Caso& c : casi()) provati.insert(c.comando);
    for (const kzero::api::DefinizioneComando& c : kzero::api::comandi()) {
        const bool scrive = std::any_of(c.parametri.begin(), c.parametri.end(), [](const auto& x) { return x.nome == "--scrivi"; });
        const bool linee = c.esegui == kzero::api::esegui_linea;
        if (scrive && !linee) {
            EXPECT_TRUE(provati.count(c.nome)) << c.nome << ": manca la prova della voce del registro";
        }
        if (scrive && !della_cassaforte.count(c.nome)) {
            EXPECT_TRUE(rifiutati.count(c.nome)) << c.nome << ": manca la prova della voce di un rifiuto";
        }
    }
}

// I comandi della cassaforte non mostrano nessun dato: la voce dice "nessuna".
TEST(RegistroDeiComandiTutti, ICambiDellaCassaforteNonMostranoNiente) {
    Prova p(linee::pacchetto_demo());
    const std::string s = p.base.string(), chiaro = (p.lavoro / "chiaro").string();
    const auto prova = [&](const Righe& a, const Righe& password) {
        p.lancia(a, {}, password);
        const JsonDati v = p.voce(p.base);
        EXPECT_EQ(v.at("comando"), a.front());
        EXPECT_EQ(v.at("classi_mostrate"), JsonDati::array()) << a.front();
    };
    prova({"richiudi", chiaro, "--scrivi", s, "--utente", "A"}, {kPw});
    prova({"aggiungi-utente", "--scrivi", s, "--utente", "A", "--nuovo-utente", "B", "--permessi", "personali"}, {kPw, kPwNuova});
    prova({"password", "--scrivi", s, "--utente", "A", "--per-utente", "B"}, {kPw, kPwNuova + " di nuovo"});
    prova({"conservazione", "--scrivi", s, "--utente", "A", "--conservazione", "2098-12-31"}, {kPw});
    prova({"togli-utente", "--scrivi", s, "--utente", "A", "--utente-da-togliere", "B"}, {kPw});
}

// I cambi della cassaforte rifiutati dopo l'apertura: la voce c'e', la cassaforte resta quella di prima e si riapre, e il cambio giusto dopo va a
// segno. Chi ha un permesso solo ha nella voce le sue classi.
TEST(RegistroDeiComandiTutti, UnCambioDellaCassaforteRifiutatoLasciaLaVoce) {
    Prova p(linee::pacchetto_demo());
    const std::string s = p.base.string(), chiaro = (p.lavoro / "chiaro").string();
    p.lancia({"aggiungi-utente", "--scrivi", s, "--utente", "A", "--nuovo-utente", "B", "--permessi", "personali"}, {}, {kPw, kPwNuova});
    const auto rifiutato = [&](const Righe& a, const Righe& password, const std::string& codice, const Righe& aperte) {
        auto prima = contenuto(p.base);
        EXPECT_EQ(codice_dell_errore([&] { p.lancia(a, {}, password); }), codice) << a.front();
        auto dopo = contenuto(p.base);
        prima.erase("registro.kzr");
        dopo.erase("registro.kzr");
        EXPECT_TRUE(prima == dopo) << a.front();
        const JsonDati v = p.voce(p.base);
        EXPECT_EQ(v.at("comando"), a.front());
        EXPECT_EQ(v.at("nota"), "rifiutato: " + codice) << a.front();
        EXPECT_EQ(v.at("classi_mostrate"), JsonDati::array()) << a.front();
        EXPECT_EQ(v.at("classi_aperte"), JsonDati(aperte)) << a.front();
    };
    const Righe tutte = {"personali", "particolari"}, solo = {"personali"};
    rifiutato({"aggiungi-utente", "--scrivi", s, "--utente", "A", "--nuovo-utente", "B", "--permessi", "personali"}, {kPw, kPwNuova}, "K-ERR-036", tutte);
    rifiutato({"togli-utente", "--scrivi", s, "--utente", "A", "--utente-da-togliere", "A"}, {kPw}, "K-ERR-036", tutte);
    rifiutato({"password", "--scrivi", s, "--utente", "A", "--per-utente", "C"}, {kPw, kPwNuova}, "K-ERR-021", tutte);
    rifiutato({"password", "--scrivi", s, "--utente", "B", "--per-utente", "A"}, {kPwNuova, kPw + " nuova"}, "K-ERR-023", solo);
    rifiutato({"conservazione", "--scrivi", s, "--utente", "B", "--conservazione", "2098-12-31"}, {kPwNuova}, "K-ERR-023", solo);
    rifiutato({"richiudi", chiaro, "--scrivi", s, "--utente", "B"}, {kPwNuova}, "K-ERR-023", solo);
    rifiutato({"cancella", "--scrivi", s, "--utente", "B"}, {kPwNuova}, "K-ERR-023", solo);
    // Dopo i rifiuti i cambi giusti vanno, e il registro torna con le chiavi nuove.
    p.lancia({"password", "--scrivi", s, "--utente", "A"}, {}, {kPw, kPw + " cambiata"});
    p.lancia({"togli-utente", "--scrivi", s, "--utente", "A", "--utente-da-togliere", "B"}, {}, {kPw + " cambiata"});
    const JsonDati j = JsonDati::parse(p.lancia({"registro", s, "--utente", "A", "--formato", "json"}, {}, {kPw + " cambiata"}).uscita).at("voci");
    EXPECT_EQ(j.at(j.size() - 2).at("comando"), "togli-utente");
}

// D2: un'opzione che non fa niente promette il falso. Un comando che non mostra mai dati protetti (togli-scheda, nuova-scheda-ditta, sblocco) non ha
// --includi-dati-*, gli altri le hanno tutte e due. Sabotaggio: le opzioni rimesse a togli-scheda o a nuova-scheda-ditta.
TEST(RegistroDeiComandiTutti, ChiNonMostraMaiNonHaLeOpzioni) {
    int mai = 0;
    for (const Caso& c : casi()) {
        const kzero::api::DefinizioneComando* d = kzero::api::trova_comando(c.comando);
        ASSERT_NE(d, nullptr) << c.comando;
        for (const char* opzione : {"--includi-dati-personali", "--includi-dati-particolari"}) {
            const bool c_e = std::any_of(d->parametri.begin(), d->parametri.end(), [&](const kzero::api::DefinizioneParametro& p) { return p.nome == opzione; });
            EXPECT_EQ(c_e, c.mostra == Caso::Mostra::Si) << c.comando << " " << opzione;
        }
        mai += c.mostra == Caso::Mostra::Mai ? 1 : 0;
    }
    EXPECT_EQ(mai, 3);
}

// Prima dell'apertura non cambia niente: un parametro o una password sbagliati non lasciano voci.
TEST(RegistroDeiComandiTutti, PrimaDellAperturaNessunaVoce) {
    Prova p(linee::pacchetto_demo());
    const auto prima = contenuto(p.base);
    Righe a = con_rif({"nuova-linea", p.base.string(), "--contratto", "CT-LIN", "--utente", "A"});
    a.insert(a.end(), {"--scrivi", p.base.string()});
    EXPECT_EQ(codice_dell_errore([&] { p.lancia(a, {"nome: Una linea"}, {"una password sbagliata ma lunga"}); }), "K-ERR-022");
    Righe b = a;
    b.back() = (p.lavoro / "chiaro").string();
    EXPECT_EQ(codice_dell_errore([&] { p.lancia(b, {"nome: Una linea"}); }), "K-ERR-046");
    EXPECT_TRUE(prima == contenuto(p.base));
}

// accesso::cambia, da solo: un errore di qualunque tipo; la cassaforte in memoria rimasta a meta' con le chiavi gia' cambiate; le classi oltre i
// permessi; la voce che non si scrive.
TEST(RegistroDeiComandiTutti, OgniTipoDiErroreDopoLApertura) {
    namespace acc = kzero::api::accesso;
    Prova p(linee::pacchetto_demo());
    const std::string s = p.base.string();
    p.lancia({"aggiungi-utente", "--scrivi", s, "--utente", "A", "--nuovo-utente", "B", "--permessi", "personali"}, {}, {kPw, kPwNuova});
    const auto segreto = [](const std::string& t) { return kzero::api::cripto::Segreto(reinterpret_cast<const unsigned char*>(t.data()), t.size()); };
    const auto cambia = [&](const char* utente, const std::string& password, const std::function<std::string(kzero::api::cassaforte::Cassaforte&)>& f) {
        acc::cambia(p.base, acc::manifesto_con_cassaforte(p.base), utente, segreto(password), "prova", f, p.amb.ambiente(), kzero::api::Visibilita{true, true});
    };
    const auto resto = [&] {
        auto m = contenuto(p.base);
        m.erase("registro.kzr");
        return m;
    };
    const auto prima = resto();
    // Un'eccezione qualunque: esce com'e', la voce dice errore interno.
    EXPECT_THROW(cambia("A", kPw, [](auto&) -> std::string { throw std::runtime_error("un guasto con il nome Verdi Lino"); }), std::runtime_error);
    EXPECT_EQ(p.voce(p.base).at("nota"), "rifiutato: K-ERR-009");
    EXPECT_THROW(cambia("A", kPw, [](auto&) -> std::string { throw 7; }), int);
    EXPECT_EQ(p.voce(p.base).at("nota"), "rifiutato: K-ERR-009");
    // Le chiavi gia' cambiate in memoria, poi un rifiuto: la voce e' cifrata con quella di prima, e tutto si riapre.
    EXPECT_EQ(codice_dell_errore([&] {
                  cambia("A", kPw, [](kzero::api::cassaforte::Cassaforte& c) -> std::string {
                      c.togli_utente("B");
                      throw kzero::api::ErroreKZero(kzero::api::Errore::LineaNonAmmessa, "no");
                  });
              }), "K-ERR-076");
    EXPECT_EQ(p.voce(p.base).at("nota"), "rifiutato: K-ERR-076");
    // Chi ha un permesso solo, con le due classi chieste: resta il suo errore, e la voce ha solo la classe che apre.
    EXPECT_EQ(codice_dell_errore([&] {
                  cambia("B", kPwNuova, [](auto&) -> std::string { throw kzero::api::ErroreKZero(kzero::api::Errore::PermessoMancante, "no"); });
              }), "K-ERR-023");
    const JsonDati v = p.voce(p.base);
    EXPECT_EQ(v.at("nota"), "rifiutato: K-ERR-023");
    EXPECT_EQ(v.at("classi_mostrate"), JsonDati(Righe{"personali"}));
    EXPECT_TRUE(prima == resto());
    // Se la voce non si scrive, il messaggio del rifiuto non esce: K-ERR-030.
    std::string messaggio;
    kzero::api::disco::per_le_prove_a_ogni_passo([](const char* passo, const std::string&) {
        if (std::string(passo) == "temporaneo scritto") throw kzero::api::disco::ErroreDisco("disco pieno (prova)");
    });
    try {
        cambia("A", kPw, [](auto&) -> std::string { throw kzero::api::ErroreKZero(kzero::api::Errore::LineaNonAmmessa, "il motivo del rifiuto"); });
    } catch (const kzero::api::ErroreKZero& e) {
        messaggio = e.definizione().codice + ": " + e.messaggio();
    }
    kzero::api::disco::per_le_prove_a_ogni_passo(nullptr);
    EXPECT_EQ(messaggio.substr(0, 9), "K-ERR-030") << messaggio;
    EXPECT_EQ(messaggio.find("il motivo del rifiuto"), std::string::npos) << messaggio;
}
