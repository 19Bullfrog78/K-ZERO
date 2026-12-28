// K-Zero - la voce del registro degli accessi dice il vero in tutti i comandi che scrivono nella cassaforte (K-046, punto 0a). Una prova per comando,
// con le quattro combinazioni di --includi-dati-personali e --includi-dati-particolari, in anteprima e con --scrivi: le classi "mostrate" della voce
// sono quelle chieste (quello che l'uscita ha potuto mostrare), e senza opzioni nessuna. Con le due opzioni l'uscita e' diversa da quella senza:
// il caso mostra davvero dei dati, se no la prova non direbbe niente. I comandi che non mostrano mai una classe scrivono sempre "nessuna".
// Le linee le prova tests/programma/riservatezza_k045.cmake. Sabotaggio: per ognuno, la voce che dice "nessuna". Dati inventati.
#include <gtest/gtest.h>

#include <fstream>
#include <functional>
#include <regex>

#include "cassaforte_prove.hpp"
#include "finestre_scheda_prove.hpp"
#include "legami_prove.hpp"
#include "linee_prove.hpp"
#include "xlsx_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using kzero::api::JsonDati;
using kzero::api::PacchettoInMemoria;
using kzero::api::Risultato;
namespace fs = std::filesystem;

namespace {

const std::string kPw = "cavallo pesca lampione verde", kPwNuova = "un'altra frase lunga per chi legge";
using Righe = std::vector<std::string>;

struct Caso {
    std::string comando;
    std::function<PacchettoInMemoria()> base;
    Righe argomenti;                       // @P: la cartella del pacchetto chiuso; @F: il file da leggere
    Righe righe;                           // i valori dell'ingresso standard
    std::function<std::string()> file;     // il file da leggere
    enum class Mostra { Si, NonQui, Mai } mostra = Mostra::Si;   // NonQui: l'uscita puo' mostrare dei dati, ma in questo comando non ce ne sono mai;
                                                                 // Mai: il comando non guarda nemmeno le opzioni, e la voce dice sempre "nessuna"
    bool opzioni = true;                   // falso: il comando non ha le opzioni --includi-dati-*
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
    // L'elenco utenti (K-019, K-020) e i punti (K-027).
    v.push_back({"leggi-elenco", [] { return elenco_a_mano::pacchetto_di_prova(); },
                 {"@F", "@P", "--profilo", "PR-CVA", "--anno-scolastico", "2026-2027", "--elenco", "completo"}, {}, file_elenco});
    v.push_back({"sblocco", [] { return punti::pacchetto_k027(); }, con_rif({"@P", "--utente-elenco", "U-000003", "--tratta", "AM"}), {}, {}, Caso::Mostra::Mai, false});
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
    v.push_back({"togli-scheda", [] { return schede::pacchetto_con_schede(); }, con_rif({"@P", "--scheda", "SCH-4000123-3", "--tutte"}, "2026-11-17"), {}, {}, Caso::Mostra::Mai});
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
                 Caso::Mostra::NonQui});   // una scheda nuova e' in bozza: non conta nei posti, e non ha ancora un legame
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

struct Prova {
    CartellaDiLavoro lavoro;
    AmbienteDiProva amb;
    std::string valori;
    std::size_t letti = 0;
    fs::path base;

    explicit Prova(const PacchettoInMemoria& m) : base(lavoro / "base") {
        fs::create_directories(lavoro / "chiaro");
        for (const auto& [f, t] : m.file) std::ofstream(lavoro / "chiaro" / f, std::ios::binary) << t;
        const_cast<kzero::api::accesso::Ambiente&>(amb.ambiente()).valori = [this]() -> int {
            return letti < valori.size() ? static_cast<unsigned char>(valori[letti++]) : -1;
        };
        lancia({"chiudi", (lavoro / "chiaro").string(), "--scrivi", base.string(), "--utente", "A", "--conservazione", "2099-12-31"});
    }
    Risultato lancia(const Righe& a, const Righe& righe = {}, const Righe& password = {kPw}) {
        amb.password = password;
        valori.clear();
        for (const std::string& r : righe) valori += r + "\n";
        letti = 0;
        return comando(a);
    }
    fs::path copia(const std::string& nome) {
        const fs::path p = lavoro / nome;
        fs::remove_all(p);
        fs::copy(base, p, fs::copy_options::recursive);
        return p;
    }
    // L'ultima voce del registro prima di quella che scrive kzero registro: il comando e le classi mostrate.
    JsonDati voce(const fs::path& p) {
        const JsonDati j = JsonDati::parse(lancia({"registro", p.string(), "--utente", "A", "--formato", "json"}).uscita);
        return j.at("voci").at(j.at("voci").size() - 2);
    }
};
std::string senza_cassaforte(const std::string& t) { return std::regex_replace(t, std::regex("Cassaforte [0-9a-f]{32}, chiusura numero [0-9]+; registro degli accessi: [0-9]+ voc[ei]\\."), ""); }

class RegistroDeiComandi : public ::testing::TestWithParam<Caso> {};

}  // namespace

TEST_P(RegistroDeiComandi, LaVoceDiceQuelloCheSiEVisto) {
    const Caso& c = GetParam();
    Prova p(c.base());
    if (c.file) std::ofstream(p.lavoro / "file.xlsx", std::ios::binary) << c.file();
    const Righe tutte = {"personali", "particolari"};
    for (const bool scrivi : {false, true}) {
        if (!scrivi && !c.opzioni) continue;   // sblocco scrive sempre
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
INSTANTIATE_TEST_SUITE_P(Comandi, RegistroDeiComandi, ::testing::ValuesIn(casi()), [](const ::testing::TestParamInfo<Caso>& i) {
    std::string n = i.param.comando;
    std::replace(n.begin(), n.end(), '-', '_');
    return n;
});

// Ogni comando che scrive con --scrivi e' nella tabella qui sopra, tra le linee o tra quelli della cassaforte: uno nuovo non si dimentica.
TEST(RegistroDeiComandiTutti, OgniComandoCheScriveHaLaSuaProva) {
    std::set<std::string> provati = {"chiudi", "richiudi", "esporta", "aggiungi-utente", "togli-utente", "password", "conservazione", "cancella"};
    for (const Caso& c : casi()) provati.insert(c.comando);
    for (const kzero::api::DefinizioneComando& c : kzero::api::comandi()) {
        const bool scrive = std::any_of(c.parametri.begin(), c.parametri.end(), [](const auto& x) { return x.nome == "--scrivi"; });
        const bool linee = c.esegui == kzero::api::esegui_linea;
        if (scrive && !linee) {
            EXPECT_TRUE(provati.count(c.nome)) << c.nome << ": manca la prova della voce del registro";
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
