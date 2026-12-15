// K-Zero - prove del legame persona -> scheda servizio (K-034). Dati inventati: il pacchetto della dimostrazione del K-029 con le schede di
// tests/esempi/k034-legami e le schede persona scritte con i comandi a mano (tests/legami_prove.hpp). I comandi girano sul pacchetto in memoria
// (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "legami_prove.hpp"
#include "riservatezza.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;

namespace {

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// La base si costruisce una volta sola (i comandi non la cambiano: ogni passo fa un pacchetto nuovo).
const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = le::base();
    return m;
}

// I problemi del pacchetto di quei controlli (nessuno: tutti), raggruppati per giorni, con il messaggio (visibilita' piena).
std::vector<std::string> problemi(const PacchettoInMemoria& m, std::initializer_list<Check> solo) {
    const Lettura l = le::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto)))
        if (solo.size() == 0 || std::find(solo.begin(), solo.end(), p.check) != solo.end())
            out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
const std::initializer_list<Check> kDelLegame = {Check::LinkNotValid, Check::LinkPassageChanged, Check::LinkMissing,  Check::LinkToComplete,
                                                 Check::LinkEscortMissing, Check::LinkMaybeSameHome, Check::LinkTwoLinks};
// I codici dei problemi del legame (senza messaggio) della scheda persona (vuota: di tutte).
[[maybe_unused]] std::vector<std::string> codici(const PacchettoInMemoria& m, const std::string& scheda = "") {
    std::vector<std::string> out;
    for (const std::string& x : problemi(m, kDelLegame))
        if (scheda.empty() || contiene(x, "Scheda persona " + scheda + " ") || contiene(x, "schede persona " + scheda))
            out.push_back(x.substr(0, x.find(':')));
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}
bool uno_con(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return contiene(y, x); });
}
[[maybe_unused]] std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}
std::string proposta(const PacchettoInMemoria& m, const char* dal, bool tutte = false, const std::string& scheda = "") {
    return le::leggi(m, "proponi-legami", [&](Parametri& p) {
        p.dal = day_from_text(dal);
        p.tutti = tutte;
        p.scheda = scheda;
    });
}
// Il legame di un giorno della scheda persona (il nucleo).
[[maybe_unused]] LinkDay giorno(const Package& p, const char* scheda, const char* d) {
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    for (const PersonCard& c : p.person_cards)
        if (c.code == scheda) return person_link_day(p, idx, cal, c, g(d));
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}
[[maybe_unused]] Package pacchetto(const PacchettoInMemoria& m) { return le::lettura(m).pacchetto; }
// Cambia un file del pacchetto in memoria (un file scritto a mano, fuori dai comandi).
[[maybe_unused]] PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}

// I legami usati in molte prove (tutti scritti con kzero lega-persona).
[[maybe_unused]] PacchettoInMemoria lega(const PacchettoInMemoria& m, const char* scheda, const char* dal, const std::vector<std::string>& righe) {
    return le::lega(m, scheda, dal, righe);
}
const std::vector<std::string> kCasaCentro = {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO"};
const std::vector<std::string> kCentroCasa = {"regola: SCH-4000932-1 / L-CENTRO -> PAP-341"};

}  // namespace

// --- La proposta e la conferma ------------------------------------------------------------------------------------------------------

// La proposta: per ogni scheda persona con viaggi nostri e senza legame, i candidati per giorno della settimana (stesso committente e stessa
// azienda: mai la 4000935/1 della ditta BETA), ordinati per vicinanza all'orario; le righe pronte solo con un candidato solo; niente e' scritto.
// Sabotaggi: candidati di un'altra azienda; riga pronta con due candidati; la proposta che scrive.
TEST(Legami, ProposteECandidati) {
    const std::string t = proposta(base(), "2026-09-21");
    EXPECT_TRUE(contiene(t, "SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi, mercoledi, giovedi")) << t;
    EXPECT_TRUE(contiene(t, "SP-000002: SCH-4000932-1 / L-CENTRO / 1 -> PAP-341 / 1 / lunedi, mercoledi, giovedi")) << t;
    EXPECT_FALSE(contiene(t, "SCH-4000935-1")) << t;   // la ditta BETA
    // SP-000009 dal punto fuori casa (Castelrovo, Alto): due candidati, il piu' vicino all'orario per primo; nessuna riga pronta.
    const std::size_t a = t.find("1. SCH-4000914-1 (versione 1): F-CASTELROVO-ALTO / 1 -> L-CENTRO / 1, ora 08:00 (0 minuti");
    const std::size_t b = t.find("2. SCH-4000913-1 (versione 1): F-CASTELROVO-ALTO / 1 -> L-CENTRO / 1, ora 08:20 (20 minuti");
    EXPECT_NE(a, std::string::npos) << t;
    EXPECT_NE(b, std::string::npos) << t;
    EXPECT_LT(a, b);
    EXPECT_FALSE(contiene(t, "SP-000009: ")) << t;
    // Il ritorno: sale al centro, scende a casa.
    EXPECT_TRUE(contiene(t, "lunedi (dal 2026-09-21): sale a L-CENTRO, scende a casa PAP-341, orario della persona 16:00.")) << t;
    // Nessun legame scritto.
    EXPECT_FALSE(JsonDati::parse(base().file.at("schede_persona.json")).contains("legami") &&
                 !JsonDati::parse(base().file.at("schede_persona.json")).at("legami").empty());
}

// P9 (cambio 7): la proposta guarda la versione e i suoi giorni della settimana, mai un solo giorno di calendario: con il --dal in vacanza
// (23/12, la scuola e il centro dell'infanzia chiusi) i candidati ci sono lo stesso. Sabotaggio: la proposta sul solo giorno del --dal.
TEST(Legami, PropostaConIlDalInVacanza) {
    const std::string t = proposta(base(), "2026-12-23", false, "SP-000001");
    EXPECT_TRUE(contiene(t, "mercoledi (dal 2026-12-23): sale a casa PAP-341, scende a L-CENTRO")) << t;
    EXPECT_TRUE(contiene(t, "1. SCH-4000931-1 (versione 1): PAP-341 / 1 -> L-CENTRO / 1")) << t;
    EXPECT_TRUE(contiene(t, "SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi, mercoledi, giovedi")) << t;
}

// kzero conferma-legami: le righe pronte diventano voci "proposta"; con il legame la scheda non ha piu' K-CTR-240 e la proposta non la
// ripropone (con --tutti si'). Una riga che non e' piu' un candidato (i dati sono cambiati) o un giorno senza viaggio: K-ERR-074, niente
// scritto. Sabotaggi: conferma di una riga che non e' un candidato; voce con l'origine sbagliata; 240 con il legame.
TEST(Legami, ConfermaDelleRighePronte) {
    Parametri p = le::par();
    p.dal = g("2026-09-14");
    const PacchettoInMemoria m =
        le::passo(base(), "conferma-legami", p,
                  {"SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi, mercoledi, giovedi",
                   "SP-000002: SCH-4000932-1 / L-CENTRO / 1 -> PAP-341 / 1 / lunedi, mercoledi, giovedi"})
            .m;
    const JsonDati l = JsonDati::parse(m.file.at("schede_persona.json")).at("legami");
    ASSERT_EQ(l.size(), 2u);
    EXPECT_EQ(l[0].at("storia")[0].at("origine"), "proposta");
    EXPECT_FALSE(uno_con(problemi(m, {Check::LinkMissing}), "SP-000001 "));
    EXPECT_FALSE(uno_con(problemi(m, {Check::LinkMissing}), "SP-000002 "));
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkMissing}), "SP-000003 "));
    EXPECT_FALSE(contiene(proposta(m, "2026-09-14"), "Scheda persona SP-000001 "));
    EXPECT_TRUE(contiene(proposta(m, "2026-09-14", true), "Scheda persona SP-000001 (persona PT-000001), versione 1, andata (ha gia' un legame)"));
    // Una riga che non e' un candidato (la casa di un'altra persona) e un giorno in cui la persona non viaggia.
    std::string e = le::errore(base(), "conferma-legami", p, {"SP-000001: SCH-4000933-1 / PAP-342 / 1 -> L-CENTRO / 1 / lunedi"});
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    EXPECT_TRUE(contiene(e, "non e' piu' un candidato")) << e;
    e = le::errore(base(), "conferma-legami", p, {"SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / martedi"});
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    EXPECT_TRUE(contiene(e, "il martedi la persona non viaggia con la nostra ditta")) << e;
    // Si scrive solo quello che una persona conferma, mai la proposta: confermato il solo lunedi', il mercoledi' e il giovedi' restano senza
    // legame (sabotaggio: le righe pronte della proposta scritte al posto della riga confermata).
    const PacchettoInMemoria solo_lunedi =
        le::passo(base(), "conferma-legami", p, {"SP-000001: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi"}).m;
    EXPECT_TRUE(giorno(pacchetto(solo_lunedi), "SP-000001", "2026-09-14").valid);
    for (const char* d : {"2026-09-16", "2026-09-17"}) EXPECT_TRUE(giorno(pacchetto(solo_lunedi), "SP-000001", d).rule == nullptr) << d;
    EXPECT_TRUE(uno_con(problemi(solo_lunedi, {Check::LinkMissing}), "SP-000001 "));
}

// --- kzero lega-persona -------------------------------------------------------------------------------------------------------------

// Il legame a mano: la voce con le regole (la scheda per ID, la versione in vigore il primo giorno della regola), i giorni validi e da
// completare; la volta serve solo se il luogo c'e' piu' volte. Sabotaggi: scheda scritta per codice e non per ID; versione sbagliata.
TEST(Legami, LegameAMano) {
    const auto x = le::passo(base(), "lega-persona", le::par_legame("SP-000001", "2026-09-14"), kCasaCentro);
    EXPECT_TRUE(contiene(x.uscita, "Legame della scheda persona SP-000001 dal 2026-09-14 (a mano):")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "tutti i giorni: scheda SCH-4000931-1 (versione 1), sale a PAP-341 (1a volta), scende a L-CENTRO (1a volta). "
                                   "Vale 105 giorni (il primo il 2026-09-14).")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "Non vale in 12 giorni in cui la persona viaggia con noi (il primo il 2026-11-11: la scheda servizio non gira"))
        << x.uscita;
    const JsonDati v = JsonDati::parse(x.m.file.at("schede_persona.json")).at("legami")[0].at("storia")[0];
    EXPECT_EQ(v.at("regole")[0].at("scheda_servizio"), "8e3b1d20-28bb-4c5f-9d00-000000000931");
    EXPECT_EQ(v.at("regole")[0].at("versione"), 1);
    EXPECT_EQ(v.at("origine"), "a_mano");
    EXPECT_EQ(v.at("riferimento"), "telefonata del 12/9 (prova)");
    EXPECT_EQ(v.at("utente"), "TITOLARE");
    // Senza --scrivi la stessa uscita: le prove in memoria scrivono sempre; la regola con i giorni.
    const std::string t = le::passo(base(), "lega-persona", le::par_legame("SP-000001", "2026-09-14"),
                                    {"regola: SCH-4000931-1 / PAP-341 / 1 -> L-CENTRO / 1 / lunedi, giovedi"})
                              .uscita;
    EXPECT_TRUE(contiene(t, "lunedi, giovedi: scheda SCH-4000931-1 (versione 1)")) << t;
}

// I rifiuti di kzero lega-persona (K-ERR-074), uno per causa; niente e' scritto. Sabotaggio: ognuno accettato.
TEST(Legami, LegaPersonaRifiuta) {
    const auto rifiuto = [&](const char* scheda, const std::vector<std::string>& righe, const std::string& atteso) {
        const std::string e = le::errore(base(), "lega-persona", le::par_legame(scheda, "2026-09-14"), righe);
        EXPECT_TRUE(contiene(e, "K-ERR-074")) << righe.front() << "\n" << e;
        EXPECT_TRUE(contiene(e, atteso)) << righe.front() << "\n" << e;
    };
    // Un'altra azienda (la 4000935/1 e' della ditta BETA, CT-ASILO).
    rifiuto("SP-000001", {"regola: SCH-4000935-1 / PAP-341 -> L-CENTRO"}, "e' di un altro committente o di un'altra azienda");
    // La scheda che non c'e'.
    rifiuto("SP-000001", {"regola: SCH-4999999-1 / PAP-341 -> L-CENTRO"}, "non c'e' nel registro delle schede");
    // Un luogo che non c'e' nella versione; un luogo che c'e' due volte senza la volta; una volta che non c'e'.
    rifiuto("SP-000001", {"regola: SCH-4000931-1 / PAP-342 -> L-CENTRO"}, "il luogo di salita PAP-342 non c'e' nella versione 1");
    rifiuto("SP-000009", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-INFANZIA"}, "scrivi la volta");
    rifiuto("SP-000009", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-INFANZIA / 4"}, "c'e' 3 volte nella versione 1 della scheda SCH-4000914-1, non 4");
    // La salita dopo la discesa (conta l'ordine dei passaggi).
    rifiuto("SP-000001", {"regola: SCH-4000931-1 / L-CENTRO -> PAP-341"}, "il passaggio di salita");
    // Nessun giorno valido: la casa della regola non e' quella della persona (il messaggio dice il primo giorno e perche').
    rifiuto("SP-000001", {"regola: SCH-4000933-1 / PAP-342 -> L-CENTRO"}, "il 2026-09-14 (il primo giorno in cui SP-000001 viaggia con la nostra ditta)");
    // Due regole con un giorno in comune.
    rifiuto("SP-000001", {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi", "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / mercoledi"},
            "valgono tutte e due il mercoledi");
    // Nessuna versione della scheda servizio in vigore dal --dal nei giorni della regola (la 4000931/1 finisce il 12/06/2027).
    const std::string e = le::errore(base(), "lega-persona", le::par_legame("SP-000001", "2027-06-14"), kCasaCentro);
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    EXPECT_TRUE(contiene(e, "la scheda SCH-4000931-1 non ha una versione in vigore dal 2027-06-14 nei giorni della regola")) << e;
}


// --- K-CTR-238: il legame non vale quel giorno ---------------------------------------------------------------------------------------

// Cambio 2 dell'arbitro: la scheda dell'infanzia ferma (vacanze di Natale del suo calendario) mentre il centro e' aperto: K-CTR-238 variante 0
// in quei giorni; prima dell'attivazione (21/09) la variante 1; negli altri giorni il legame vale (dal punto fuori casa di Castelrovo, Alto).
// L'accompagnatore che manca sui tratti della persona: K-CTR-242. Sabotaggi: "gira" senza il calendario della versione; la variante 1 data come
// 0; K-CTR-242 senza guardare i tratti della persona.
TEST(Legami, SchedaDellInfanziaFermaColCentroAperto) {
    const PacchettoInMemoria m = lega(base(), "SP-000009", "2026-09-14", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-CENTRO"});
    const Package p = pacchetto(m);
    for (const char* d : {"2026-12-23", "2026-12-24", "2026-12-28", "2027-01-04"}) {
        const LinkDay x = giorno(p, "SP-000009", d);
        EXPECT_TRUE(x.ours) << d;
        EXPECT_FALSE(x.valid) << d;
        EXPECT_EQ(x.fault, LinkFault::NotRunning) << d;
    }
    EXPECT_EQ(giorno(p, "SP-000009", "2026-09-16").fault, LinkFault::NoVersion);
    const LinkDay ok = giorno(p, "SP-000009", "2026-09-21");
    EXPECT_TRUE(ok.valid);
    EXPECT_FALSE(ok.transfer);
    const std::vector<std::string> v = problemi(m, kDelLegame);
    EXPECT_TRUE(uno_con(v, "K-CTR-238 v0: Scheda persona SP-000009 (persona PT-000006): la scheda SCH-4000914-1 del legame (versione 1) non gira in "
                           "12 giorni tra il 2026-11-11 e il 2027-06-02 (i primi: 2026-11-11, dal 2026-12-23 al 2026-12-24, 2026-12-28"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-238 v1: Scheda persona SP-000009 (persona PT-000006): la scheda SCH-4000914-1 del legame non ha una versione in "
                           "vigore in 3 giorni (2026-09-14, dal 2026-09-16 al 2026-09-17)"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-242 v0: Scheda persona SP-000009 (persona PT-000006): la scheda persona vuole l'accompagnatore, e la scheda "
                           "SCH-4000914-1 del legame non ha l'accompagnatore a bordo su tutti i tratti della persona in 102 giorni"))
        << tutti(v);
    // La 4000913/1 (nessun accompagnatore) da' K-CTR-242; con l'accompagnatore "no" nella scheda persona nessun K-CTR-242.
    EXPECT_FALSE(uno_con(problemi(lega(base(), "SP-000001", "2026-09-14", kCasaCentro), {Check::LinkEscortMissing}), "SP-000001"));
}

// K-CTR-238 variante 2: la scheda del legame non e' nel registro (un file scritto a mano, o una scheda tolta). Sabotaggio: legame su una scheda
// che non c'e' contato come valido.
TEST(Legami, SchedaCheNonCeNelRegistro) {
    const PacchettoInMemoria m = cambia(lega(base(), "SP-000001", "2026-09-14", kCasaCentro), "schede_persona.json", [](JsonDati& d) {
        d["legami"][0]["storia"][0]["regole"][0]["scheda_servizio"] = "8e3b1d20-28bb-4c5f-9d00-000000009999";
    });
    EXPECT_EQ(giorno(pacchetto(m), "SP-000001", "2026-09-14").fault, LinkFault::NotInRegister);
    const std::vector<std::string> v = problemi(m, kDelLegame);
    EXPECT_TRUE(uno_con(v, "K-CTR-238 v2: Scheda persona SP-000001 (persona PT-000001): il legame e' su una scheda con l'ID "
                           "\"8e3b1d20-28bb-4c5f-9d00-000000009999\", che non e' nel registro delle schede (forse tolta): il legame non conta in 117 "
                           "giorni"))
        << tutti(v);
}

// La scheda della ditta (K-029): dal giorno da cui vale (25/11) la 4000911/1 e' sostituita da SD-000001 (K-CTR-238 variante 3), anche nei giorni
// in cui non girerebbe comunque (Natale: prima "sostituita", poi "non gira", come nel K-027, cambio 2); sulla scheda della ditta, i giorni in
// cui vale la scheda del committente (kzero quale-vale) sono K-CTR-238 variante 6. Sabotaggi: l'ordine "non gira" prima di "sostituita"; la
// scheda della ditta contata anche dove vale il committente.
TEST(Legami, SchedaDellaDittaSostituitaOFuoriDaiConti) {
    // La persona PT-000007 (casa PAP-352, il punto fuori casa a Pradello) va alla scuola primaria (L-PRIM).
    PacchettoInMemoria m = le::scheda_nuova(base(), "", "Monti, Pia (inventato)", "andata", "casa", "L-PRIM", "07:15");   // SP-000010
    Parametri p = le::par();
    p.persona = "PT-000007";
    p.dal = g("2026-09-14");
    m = le::passo(m, "casa-persona", p, {"casa: PAP-352", "via: Via dei Gelsi", "civico: 4", "comune: Pradello"}).m;
    p.al = g("2027-06-12");
    m = le::passo(m, "punto-persona", p, {"verso: andata", "luogo: F-PRADELLO"}).m;
    m = lega(m, "SP-000010", "2026-09-14", {"regola: SCH-4000911-1 / F-PRADELLO / 1 -> L-PRIM / 1"});
    m = kzero::prove::ditta::con_la_copia(m, true);
    m = kzero::prove::ditta::stato(m, "SD-000001", "mandata", "2026-11-21");
    m = kzero::prove::ditta::stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    Package q = pacchetto(m);
    EXPECT_TRUE(giorno(q, "SP-000010", "2026-11-23").valid);
    for (const char* d : {"2026-11-25", "2026-12-23", "2027-01-11"}) {
        const LinkDay x = giorno(q, "SP-000010", d);
        EXPECT_EQ(x.fault, LinkFault::Replaced) << d;
        ASSERT_NE(x.replaced_by, nullptr) << d;
        EXPECT_EQ(x.replaced_by->code, "SD-000001") << d;
    }
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkNotValid}), "K-CTR-238 v3: Scheda persona SP-000010 (persona PT-000007): la scheda SCH-4000911-1 del legame e' "
                                                                 "sostituita dalla scheda della ditta SD-000001 in 86 giorni tra il 2026-11-25"))
        << tutti(problemi(m, {Check::LinkNotValid}));
    // Il legame sulla scheda della ditta dal 25/11; dal 11/01 vale la scheda del committente (kzero quale-vale).
    m = lega(m, "SP-000010", "2026-11-25", {"regola: SD-000001 / F-PRADELLO / 1 -> L-PRIM / 1"});
    m = le::con_la_versione_nuova_911(m, "2027-01-08", "2027-01-11");
    Parametri qv = kzero::prove::ditta::par("telefonata del consorzio (prova)", "2027-01-08");
    qv.scheda = "SD-000001";
    qv.committente = "SCH-4000911-1";
    qv.dal = g("2027-01-11");
    m = kzero::prove::ditta::passo(m, "quale-vale", qv, {"vale: committente"}).m;
    q = pacchetto(m);
    EXPECT_TRUE(giorno(q, "SP-000010", "2026-11-25").valid);
    const LinkDay fuori = giorno(q, "SP-000010", "2027-01-11");
    EXPECT_EQ(fuori.fault, LinkFault::CompanyCardOut);
    EXPECT_EQ(fuori.client_card, "SCH-4000911-1");
    const std::vector<std::string> v = problemi(m, {Check::LinkNotValid});
    EXPECT_TRUE(uno_con(v, "K-CTR-238 v6: Scheda persona SP-000010 (persona PT-000007)")) << tutti(v);
    EXPECT_FALSE(uno_con(v, "K-CTR-238 v3: Scheda persona SP-000010")) << tutti(v);   // la voce sulla 4000911/1 e' finita il 24/11
}

// K-CTR-238 variante 4: dal trasloco (11/01) e nei giorni del punto fuori casa la salita della regola non e' piu' la casa o il punto del giorno;
// variante 5: dal 01/02 la scheda persona va all'infanzia (il luogo della scheda persona non e' piu' quello della regola). Sabotaggi: la casa
// del giorno non guardata (o guardata prima del suo dal); il luogo del centro non guardato.
TEST(Legami, CasaOLuogoCambiati) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = le::passo(m, "casa-persona", [] {
            Parametri p = le::par();
            p.persona = "PT-000001";
            p.dal = g("2027-01-11");
            return p;
        }(), {"casa: PAP-348", "via: Via dei Mulini", "civico: 9", "comune: Valfonda"}).m;
    Parametri pp = le::par();
    pp.persona = "PT-000001";
    pp.dal = g("2026-10-01");
    pp.al = g("2026-10-31");
    m = le::passo(m, "punto-persona", pp, {"verso: andata", "luogo: F-PRADELLO", "giorni: mercoledi"}).m;
    Parametri pc = le::par();
    pc.scheda = "SP-000001";
    pc.dal = g("2027-02-01");
    m = le::passo(m, "cambia-scheda-persona", pc, {"arrivo: L-INFANZIA"}).m;
    const Package p = pacchetto(m);
    EXPECT_TRUE(giorno(p, "SP-000001", "2026-10-05").valid);                         // lunedi': casa
    EXPECT_EQ(giorno(p, "SP-000001", "2026-10-07").fault, LinkFault::HomeChanged);   // mercoledi': il punto F-PRADELLO
    EXPECT_TRUE(giorno(p, "SP-000001", "2027-01-07").valid);
    EXPECT_EQ(giorno(p, "SP-000001", "2027-01-11").fault, LinkFault::HomeChanged);   // la casa nuova
    EXPECT_EQ(giorno(p, "SP-000001", "2027-02-01").fault, LinkFault::HomeChanged);   // prima la casa, poi il centro
    const std::vector<std::string> v = problemi(m, {Check::LinkNotValid});
    EXPECT_TRUE(uno_con(v, "K-CTR-238 v4: Scheda persona SP-000001 (persona PT-000001)")) << tutti(v);
    // Il centro cambiato (con la casa della regola): la persona torna a PAP-341 dal 01/03.
    Parametri ritorno = le::par();
    ritorno.persona = "PT-000001";
    ritorno.dal = g("2027-03-01");
    const PacchettoInMemoria n = le::passo(m, "casa-persona", ritorno, {"casa: PAP-341"}).m;
    const LinkDay x = giorno(pacchetto(n), "SP-000001", "2027-03-01");
    EXPECT_EQ(x.fault, LinkFault::PlaceChanged);
    EXPECT_EQ(x.place, "L-CENTRO");
    EXPECT_TRUE(uno_con(problemi(n, {Check::LinkNotValid}), "K-CTR-238 v5: Scheda persona SP-000001 (persona PT-000001)"))
        << tutti(problemi(n, {Check::LinkNotValid}));
}

// Cambio 3: K-CTR-238 variante 7, ogni giorno: la scheda del legame e' (ora) di un'altra azienda o di un altro committente (il registro riletto
// con un altro contratto). Sabotaggi: il controllo fatto solo quando si scrive il legame; solo il committente (o solo l'azienda) guardato.
TEST(Legami, AltroCommittenteOAltraAzienda) {
    const PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    const auto con = [&](const char* committente, const char* contratto) {
        return cambia(m, "schede_servizi.json", [&](JsonDati& d) {
            for (JsonDati& s : d.at("schede"))
                if (s.at("codice") == "SCH-4000931-1") {
                    s["committente"] = committente;
                    s["contratto"] = contratto;
                }
        });
    };
    for (const auto& [committente, contratto] : {std::pair<const char*, const char*>{"CVA", "CT-ASILO"}, {"COM-VF", "CT-COMUNE"}}) {
        const PacchettoInMemoria n = con(committente, contratto);
        // Anche quando la scheda non gira (il 23/12, vacanza del calendario della scuola): la variante 7 prima della 0.
        for (const char* d : {"2026-09-14", "2026-12-23", "2027-06-10"}) EXPECT_EQ(giorno(pacchetto(n), "SP-000001", d).fault, LinkFault::OtherClientOrCompany) << contratto;
        EXPECT_TRUE(uno_con(problemi(n, {Check::LinkNotValid}), "K-CTR-238 v7: Scheda persona SP-000001 (persona PT-000001)")) << contratto;
    }
}

// --- K-CTR-239: i passaggi non si riconoscono ---------------------------------------------------------------------------------------

// Dalla versione 2 (16/11) la 4000933 passa due volte da PAP-342 (variante 0: mai riagganciato) e la 4000932 e' diventata un'andata (variante
// 2: la salita al centro viene dopo la discesa a casa); la versione confermata che non c'e' piu' (un file a mano): variante 1. Sabotaggi: il
// passaggio riagganciato alla prima volta; la salita dopo la discesa contata; la versione confermata non guardata.
TEST(Legami, PassaggiCambiati) {
    PacchettoInMemoria m = lega(base(), "SP-000003", "2026-09-14", {"regola: SCH-4000933-1 / PAP-342 -> L-CENTRO"});
    m = lega(m, "SP-000002", "2026-09-14", kCentroCasa);
    m = le::con_le_modifiche(m);
    const Package p = pacchetto(m);
    EXPECT_TRUE(giorno(p, "SP-000003", "2026-11-12").valid);
    const LinkDay a = giorno(p, "SP-000003", "2026-11-16");
    EXPECT_EQ(a.fault, LinkFault::PassageCount);
    EXPECT_EQ(a.place, "PAP-342");
    EXPECT_EQ(a.count_confirmed, 1);
    EXPECT_EQ(a.count_now, 2);
    EXPECT_TRUE(giorno(p, "SP-000002", "2026-11-12").valid);
    EXPECT_EQ(giorno(p, "SP-000002", "2026-11-16").fault, LinkFault::BoardAfterAlight);
    const std::vector<std::string> v = problemi(m, {Check::LinkPassageChanged});
    EXPECT_TRUE(uno_con(v, "K-CTR-239 v0: Scheda persona SP-000003 (persona PT-000002)")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-239 v2: Scheda persona SP-000002 (persona PT-000001)")) << tutti(v);
    const PacchettoInMemoria n = cambia(m, "schede_persona.json", [](JsonDati& d) {
        for (JsonDati& l : d["legami"])
            if (l.at("scheda") == "SP-000003") l["storia"][0]["regole"][0]["versione"] = 7;
    });
    EXPECT_EQ(giorno(pacchetto(n), "SP-000003", "2026-09-14").fault, LinkFault::ConfirmedGone);
    EXPECT_TRUE(uno_con(problemi(n, {Check::LinkPassageChanged}), "K-CTR-239 v1: Scheda persona SP-000003 (persona PT-000002)"))
        << tutti(problemi(n, {Check::LinkPassageChanged}));
}

// --- K-CTR-240: il legame che manca (cambio 1), i giorni da decidere (cambio 4) e quelli che non si possono verificare -------------------

// K-CTR-240 solo nei giorni senza nessuna regola: con la regola del solo lunedi' il mercoledi' e il giovedi'. Sabotaggio: K-CTR-240 anche nei
// giorni con la regola (o mai).
TEST(Legami, MancanteSoloNeiGiorniSenzaRegola) {
    const PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi"});
    std::vector<std::string> v;
    for (const std::string& x : problemi(m, {Check::LinkMissing}))
        if (contiene(x, "SP-000001 ")) v.push_back(x);
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "in 78 giorni tra il 2026-09-16 e il 2027-06-10 (i primi: dal 2026-09-16 al 2026-09-17, dal 2026-09-23 al 2026-09-24"))
        << v[0];
    EXPECT_EQ(codici(lega(base(), "SP-000001", "2026-09-14", kCasaCentro), "SP-000001"), (std::vector<std::string>{"K-CTR-238 v0"}));
}

// Mai K-CTR-240 nei giorni da decidere (chi fa il viaggio, K-CTR-207) ne' in quelli in cui il luogo della persona non si puo' verificare:
// senza casa (K-CTR-230), casa da decidere (persone unite con case diverse, K-CTR-237), luogo non riconosciuto (K-CTR-213); in quei giorni
// nemmeno K-CTR-238 varianti 4 e 5 (le altre si'), e il legame conta (il lato prudente). Nei giorni da decidere tacciono anche le varianti di giorno di
// K-CTR-238 (0, 1, 3, 4, 5, 6). Sabotaggi: K-CTR-240 in uno di quei giorni; la variante 4 o 5 nei giorni bloccati; il legame che non conta nei
// giorni bloccati o da decidere; la variante 0 nei giorni da decidere.
TEST(Legami, GiorniDaDecidereEBloccati) {
    PacchettoInMemoria m = lega(base(), "SP-000003", "2026-09-14", {"regola: SCH-4000933-1 / PAP-342 -> L-CENTRO"});
    m = lega(m, "SP-000009", "2026-09-14", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-CENTRO"});
    m = lega(m, "SP-000006", "2026-09-14", {"regola: SCH-4000938-1 / L-TRASB-CROCE -> PAP-346"});
    // Senza casa: PT-000001 (SP-000001 e SP-000002).
    Parametri pc = le::par();
    pc.persona = "PT-000001";
    pc.dal = g("2026-09-14");
    m = le::passo(m, "casa-persona", pc, {"casa: nessuna"}).m;
    // Casa da decidere: PT-000002 (casa PAP-342, legata) unita a PT-000003 (casa PAP-345).
    Parametri ps = le::par();
    ps.persona = "PT-000003";
    ps.come = "PT-000002";
    m = le::passo(m, "stessa-persona", ps).m;
    // Luogo non riconosciuto: la partenza della SP-000006 (ritorno di PT-000004) scritta come testo.
    m = cambia(m, "schede_persona.json", [](JsonDati& d) {
        for (JsonDati& s : d.at("schede"))
            if (s.at("codice") == "SP-000006") s["versioni"][0]["scheda"]["partenza"] = JsonDati{{"tipo", "testo"}, {"testo", "Laboratorio (inventato)"}};
    });
    // Da decidere: la SP-000009 (legata alla scheda dell'infanzia, che a Natale non gira) e la SP-000007.
    for (const char* s : {"SP-000009", "SP-000007"}) {
        Parametri pd = le::par();
        pd.scheda = s;
        pd.dal = g("2026-09-14");
        m = le::passo(m, "cambia-scheda-persona", pd, {"fa: da decidere"}).m;
    }
    const std::vector<std::string> tutti_i_problemi = problemi(m, {});
    EXPECT_TRUE(uno_con(tutti_i_problemi, "K-CTR-230")) << tutti(tutti_i_problemi);
    EXPECT_TRUE(uno_con(tutti_i_problemi, "K-CTR-237")) << tutti(tutti_i_problemi);
    EXPECT_TRUE(uno_con(tutti_i_problemi, "K-CTR-207")) << tutti(tutti_i_problemi);
    for (const char* s : {"SP-000001", "SP-000002", "SP-000003", "SP-000004", "SP-000006", "SP-000007", "SP-000009"})
        for (const std::string& c : codici(m, s)) EXPECT_TRUE(c != "K-CTR-240 v0" && c != "K-CTR-243 v0") << s << " " << c;
    // Casa da decidere: il legame conta, niente 238 v4 (la casa PAP-342 non si controlla); i giorni in cui la scheda non gira restano (variante 0).
    EXPECT_EQ(codici(m, "SP-000003"), (std::vector<std::string>{"K-CTR-238 v0"}));
    EXPECT_EQ(codici(m, "SP-000009"), (std::vector<std::string>{"K-CTR-242 v0"}));   // da decidere: niente 238 v0 ne' v1
    const Package p = pacchetto(m);
    const LinkDay b = giorno(p, "SP-000003", "2026-09-14");
    EXPECT_TRUE(b.blocked);
    EXPECT_TRUE(b.valid);
    EXPECT_TRUE(giorno(p, "SP-000006", "2026-09-14").blocked);   // il luogo scritto come testo (K-CTR-213 nella lettura)
    EXPECT_TRUE(giorno(p, "SP-000006", "2026-09-14").valid);     // il legame conta; niente 238 v5 per la partenza che non si riconosce
    EXPECT_EQ(codici(m, "SP-000006"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-241 v3"}));
    EXPECT_TRUE(giorno(p, "SP-000001", "2026-09-14").blocked);   // senza casa
    const LinkDay d = giorno(p, "SP-000009", "2026-09-21");
    EXPECT_TRUE(d.undecided);
    EXPECT_TRUE(d.valid);
    EXPECT_EQ(giorno(p, "SP-000009", "2026-12-23").fault, LinkFault::NotRunning);   // calcolato, non detto
    // La 240 resta dove non c'e' niente di tutto questo: SP-000005 (casa PAP-346, viaggio nostro).
    EXPECT_EQ(codici(m, "SP-000005"), (std::vector<std::string>{"K-CTR-240 v0"}));
}

// --- K-CTR-241, 243, 244 --------------------------------------------------------------------------------------------------------------

// K-CTR-241: il legame fino a (o da) un punto di trasbordo autorizzato conta ed e' da completare: variante 0 all'andata, 1 al ritorno, +2 se
// autorizzato solo a voce (cambio 9: lo stesso avviso). Sabotaggi: il trasbordo a voce senza la sua variante; il trasbordo che non conta; un
// luogo qualunque accettato come trasbordo.
TEST(Legami, DaCompletareAlTrasbordo) {
    PacchettoInMemoria m = lega(base(), "SP-000007", "2026-09-14", {"regola: SCH-4000936-1 / PAP-349 -> L-TRASB-PONTE"});
    m = lega(m, "SP-000008", "2026-09-14", {"regola: SCH-4000937-1 / L-TRASB-PONTE -> PAP-349"});
    m = lega(m, "SP-000005", "2026-09-14", {"regola: SCH-4000934-1 / PAP-346 -> L-TRASB-CROCE"});
    m = lega(m, "SP-000006", "2026-09-14", {"regola: SCH-4000938-1 / L-TRASB-CROCE -> PAP-346"});
    const Package p = pacchetto(m);
    for (const char* s : {"SP-000005", "SP-000006", "SP-000007", "SP-000008"}) {
        const LinkDay x = giorno(p, s, "2026-09-14");
        EXPECT_TRUE(x.valid) << s;
        EXPECT_TRUE(x.transfer) << s;
        EXPECT_EQ(x.verbal, std::string(s) == "SP-000005" || std::string(s) == "SP-000006") << s;
    }
    EXPECT_EQ(codici(m, "SP-000007"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-241 v0"}));
    EXPECT_EQ(codici(m, "SP-000008"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-241 v1"}));
    EXPECT_EQ(codici(m, "SP-000005"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-241 v2"}));
    EXPECT_EQ(codici(m, "SP-000006"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-241 v3"}));
    const std::vector<std::string> v = problemi(m, {Check::LinkToComplete});
    EXPECT_TRUE(uno_con(v, "K-CTR-241 v2: Scheda persona SP-000005 (persona PT-000004): all'andata il legame sulla scheda SCH-4000934-1 finisce al "
                           "punto di trasbordo L-TRASB-CROCE, non al centro: da completare in 105 giorni"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "Il trasbordo e' autorizzato solo a voce: manca il documento."))
        << tutti(v);
    // Un luogo che non e' un trasbordo: rifiutato (nessun giorno valido).
    const std::string e = le::errore(base(), "lega-persona", le::par_legame("SP-000005", "2026-09-14"), {"regola: SCH-4000933-1 / PAP-343 -> L-CENTRO"});
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    // Il trasbordo vale solo all'ultimo passaggio (al ritorno al primo): una fermata con il blocco "trasbordo" a meta' scheda non lo e', perche'
    // la scheda prosegue verso la scuola di scarico e la persona si conta al passaggio, mai oltre. Sabotaggio: il trasbordo a meta' scheda.
    const PacchettoInMemoria con_blocco = cambia(base(), "luoghi.json", [](JsonDati& d) {
        for (JsonDati& l : d.at("luoghi"))
            if (l.at("codice") == "F-PRADELLO")
                l["trasbordo"] = {{"autorizzato_da", "Consorzio Valle Alta"}, {"data", "2026-09-02"}, {"documento", "Prot. 2026/0999 (inventato)"}};
    });
    const std::string meta = le::errore(con_blocco, "lega-persona", le::par_legame("SP-000009", "2026-09-21"),
                                        {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> F-PRADELLO"});
    EXPECT_TRUE(contiene(meta, "K-ERR-074")) << meta;
    // P8: conta solo il blocco "trasbordo" su un luogo pubblico, mai il tipo del luogo: la scuola dell'infanzia (un asilo) senza il blocco non
    // e' un punto di trasbordo, con il blocco si'. Sabotaggio: una scuola con il blocco non vale come trasbordo.
    const Package senza = pacchetto(base());
    EXPECT_FALSE(link_transfer_place(Index(senza), "L-INFANZIA").has_value());
    const Package asilo = pacchetto(cambia(base(), "luoghi.json", [](JsonDati& d) {
        for (JsonDati& l : d.at("luoghi"))
            if (l.at("codice") == "L-INFANZIA")
                l["trasbordo"] = {{"autorizzato_da", "Consorzio Valle Alta"}, {"data", "2026-09-02"}, {"documento", "Prot. 2026/0998 (inventato)"}};
    }));
    const std::optional<LinkTransferPlace> t = link_transfer_place(Index(asilo), "L-INFANZIA");
    ASSERT_TRUE(t.has_value());
    EXPECT_FALSE(t->verbal);
}

// K-CTR-243: nessun candidato, e una scheda passa da un luogo porta a porta che non e' la casa ne' il punto di nessuno (PAP-343) e poi dal luogo
// della persona: forse la stessa casa con due codici. P10 (cambio 8): un luogo che e' la casa o il punto fuori casa di qualcuno non conta.
// Scritta la casa con il codice della scheda, il candidato c'e'. Sabotaggi: K-CTR-243 anche per la casa o il punto di qualcuno; mai.
TEST(Legami, ForseLaStessaCasa) {
    EXPECT_EQ(codici(base(), "SP-000004"), (std::vector<std::string>{"K-CTR-240 v0", "K-CTR-243 v0"}));
    // PAP-343 diventa il punto fuori casa (andata) di PT-000006: non e' piu' "di nessuno".
    Parametri pp = le::par();
    pp.persona = "PT-000001";
    pp.dal = g("2026-09-14");
    pp.al = g("2027-06-12");
    const PacchettoInMemoria con_punto = le::passo(base(), "punto-persona", pp, {"verso: andata", "luogo: PAP-343", "giorni: giovedi"}).m;
    const std::vector<std::string> v = problemi(con_punto, {Check::LinkMaybeSameHome});
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "in 78 giorni")) << v[0];   // il lunedi' e il mercoledi' (il giovedi' PAP-343 e' il punto di PT-000001)
    // La casa con il codice della scheda: il candidato c'e', niente K-CTR-243.
    Parametri pc = le::par();
    pc.persona = "PT-000003";
    pc.dal = g("2026-09-14");
    const PacchettoInMemoria stessa = le::passo(base(), "casa-persona", pc, {"casa: PAP-343"}).m;
    EXPECT_EQ(codici(stessa, "SP-000004"), (std::vector<std::string>{"K-CTR-240 v0"}));
    EXPECT_TRUE(contiene(proposta(stessa, "2026-09-14", false, "SP-000004"), "SP-000004: SCH-4000933-1 / PAP-343 / 1 -> L-CENTRO / 1"));
}

// P10 (cambio 8), l'altra meta': PAP-343 diventa il punto di un utente dell'elenco del committente (dati inventati: AMBRA LUCA, sulla 4000933):
// non e' piu' "di nessuno", niente K-CTR-243. Sabotaggio: i punti degli utenti dell'elenco non guardati.
TEST(Legami, ForseLaStessaCasaNoColPuntoDiUnUtenteDellElenco) {
    namespace pu = kzero::prove::punti;
    const PacchettoInMemoria m = pu::con_elenco(base(), [](ClientList& l, const Package& p) {
        pu::punto(pu::utente(l, "AMBRA LUCA"), "AM", "2026-09-14",
                  {pu::regola(p, "SCH-4000911-1", "F-PRADELLO", 2), pu::regola(p, "SCH-4000933-1", "PAP-343", 1)});
    });
    EXPECT_EQ(codici(m, "SP-000004"), (std::vector<std::string>{"K-CTR-240 v0"}));
}

// K-CTR-244: la stessa persona con due legami validi diversi lo stesso giorno e nello stesso verso (due schede persona di PT-000001 per
// l'andata, una su ogni scheda). Sabotaggi: K-CTR-244 con due legami uguali; mai.
TEST(Legami, DueLegamiDellaStessaPersona) {
    PacchettoInMemoria m = le::scheda_nuova(base(), "PT-000001", "", "andata", "casa", "L-CENTRO", "08:00");   // SP-000010
    m = le::con_le_modifiche(m);   // dal 16/11 la 4000932 e' un'andata da PAP-341 al centro
    m = lega(m, "SP-000001", "2026-09-14", kCasaCentro);
    m = lega(m, "SP-000010", "2026-09-14", kCasaCentro);
    EXPECT_FALSE(uno_con(problemi(m, {Check::LinkTwoLinks}), "PT-000001"));   // due legami uguali
    m = lega(m, "SP-000010", "2026-11-16", {"regola: SCH-4000932-1 / PAP-341 -> L-CENTRO"});
    const std::vector<std::string> v = problemi(m, {Check::LinkTwoLinks});
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "K-CTR-244 v0")) << v[0];
    EXPECT_TRUE(contiene(v[0], "SP-000001, SP-000010")) << v[0];
    EXPECT_TRUE(contiene(v[0], "tra il 2026-11-16")) << v[0];
}

// --- K-CTR-214 variante 15: i legami scritti a mano che non tornano (cambio 5: ogni causa con la sua prova) ------------------------------

// Ogni causa (a-l di docs/controlli.md) su un file scritto a mano. Sabotaggio: ognuna delle cause non guardata.
TEST(Legami, LegamiScrittiAManoCheNonTornano) {
    // La storia: [0] dal 14/09; [1] dal 05/10 il lunedi', sostituita; [2] dal 05/10 il lunedi' e il mercoledi' (conta).
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = lega(m, "SP-000001", "2026-10-05", {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi"});
    m = lega(m, "SP-000001", "2026-10-05", {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi"});
    // Nessuna causa: la storia scritta dai comandi (la voce sostituita compresa).
    EXPECT_FALSE(uno_con(problemi(m, {Check::PersonCardsInvalid}), "v15")) << tutti(problemi(m, {Check::PersonCardsInvalid}));
    const auto causa = [&](const char* nome, const std::function<void(JsonDati&)>& f) {
        const PacchettoInMemoria n = cambia(m, "schede_persona.json", [&](JsonDati& d) { f(d.at("legami")); });
        const std::vector<std::string> v = problemi(n, {Check::PersonCardsInvalid});
        EXPECT_TRUE(uno_con(v, "K-CTR-214 v15")) << nome << "\n" << tutti(v);
    };
    const auto voce = [](JsonDati& l, int i) -> JsonDati& { return l[0]["storia"][i]; };
    causa("a. la scheda persona che non c'e'", [](JsonDati& l) { l[0]["scheda"] = "SP-000099"; });
    causa("b. due elenchi per la stessa scheda", [](JsonDati& l) { l.push_back(l[0]); });
    causa("c. due voci che contano con lo stesso dal", [&](JsonDati& l) { voce(l, 1).erase("sostituita"); });
    causa("d. al prima del dal", [&](JsonDati& l) { voce(l, 2)["al"] = "2026-10-01"; });
    causa("e. sostituita e tolta insieme", [&](JsonDati& l) {
        voce(l, 1)["tolta"] = JsonDati{{"data", "2026-10-06"}, {"riferimento", "errore (prova)"}, {"utente", "TITOLARE"}};
    });
    causa("f. sostituita senza riferimento", [&](JsonDati& l) { voce(l, 1)["sostituita"].erase("riferimento"); });
    causa("f. sostituita senza data", [&](JsonDati& l) { voce(l, 1)["sostituita"].erase("data"); });
    // L'utente di una voce tolta o di un accorciamento lo chiede gia' lo schema (K-CTR-001): qui la data e il riferimento.
    causa("g. tolta senza riferimento", [&](JsonDati& l) { voce(l, 2)["tolta"] = JsonDati{{"data", "2026-10-06"}, {"utente", "TITOLARE"}}; });
    causa("g. tolta senza data", [&](JsonDati& l) { voce(l, 2)["tolta"] = JsonDati{{"riferimento", "errore (prova)"}, {"utente", "TITOLARE"}}; });
    const JsonDati accorciata{{"data", "2026-10-06"}, {"riferimento", "accorciata (prova)"}, {"utente", "TITOLARE"}};
    causa("h. accorciata senza al", [&](JsonDati& l) { voce(l, 2)["accorciamenti"] = JsonDati::array({accorciata}); });
    causa("h. accorciata senza riferimento", [&](JsonDati& l) {
        JsonDati a = accorciata;
        a.erase("riferimento");
        voce(l, 2)["al"] = "2027-05-31";
        voce(l, 2)["accorciamenti"] = JsonDati::array({a});
    });
    causa("h. accorciata ma allungata", [&](JsonDati& l) {
        JsonDati a = accorciata;
        a["al_prima"] = "2027-05-31";
        voce(l, 2)["al"] = "2027-06-10";
        voce(l, 2)["accorciamenti"] = JsonDati::array({a});
    });
    causa("i. l'elenco dei giorni vuoto", [&](JsonDati& l) { voce(l, 2)["regole"][0]["giorni"] = JsonDati::array(); });
    causa("j. la volta 0", [&](JsonDati& l) { voce(l, 2)["regole"][0]["sale"]["volta"] = 0; });
    causa("k. un luogo che non c'e'", [&](JsonDati& l) { voce(l, 2)["regole"][0]["scende"]["luogo"] = "L-NESSUNO"; });
    causa("l. due regole con un giorno in comune", [&](JsonDati& l) {
        JsonDati r = voce(l, 2)["regole"][0];
        r["giorni"] = JsonDati::array({"lunedi", "venerdi"});
        voce(l, 2)["regole"].push_back(r);
    });
}

// --- La voce tolta (D3 = A), l'accorciamento (cambio 6), la scheda persona tolta (cambio 11) ---------------------------------------------

// D3 = A: kzero lega-persona --togli --dal D segna "tolta" la voce del D (data, riferimento, utente): resta scritta, non conta piu', non si
// ripristina; la voce di prima torna a valere dal suo dal. Sabotaggi: una voce tolta che conta ancora; una voce tolta che sparisce dalla storia;
// una voce tolta due volte.
TEST(Legami, VoceTolta) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = lega(m, "SP-000001", "2026-10-05", {"nessuno"});
    EXPECT_FALSE(giorno(pacchetto(m), "SP-000001", "2026-10-05").entry != nullptr &&
                 !giorno(pacchetto(m), "SP-000001", "2026-10-05").entry->rules.empty());
    EXPECT_EQ(codici(m, "SP-000001"), (std::vector<std::string>{"K-CTR-240 v0"}));   // dal 05/10 nessun legame (Natale senza legame: niente 238)
    Parametri p = le::par_legame("SP-000001", "2026-10-05", "2026-10-06");
    p.riferimento = "scritta per errore (prova)";
    p.togli = true;
    const auto t = le::passo(m, "lega-persona", p);
    EXPECT_TRUE(contiene(t.uscita, "tolta la voce del 2026-10-05 (resta scritta, segnata \"tolta\", e non conta piu'; non si ripristina: si scrive "
                                   "una voce nuova).\nDal 2026-10-05 vale la voce del 2026-09-14."))
        << t.uscita;
    // La voce del 14/09 torna a valere: nessun K-CTR-240, il 05/10 il legame vale.
    EXPECT_EQ(codici(t.m, "SP-000001"), (std::vector<std::string>{"K-CTR-238 v0"}));
    EXPECT_TRUE(giorno(pacchetto(t.m), "SP-000001", "2026-10-05").valid);
    EXPECT_FALSE(uno_con(problemi(t.m, {Check::PersonCardsInvalid}), "v15"));
    // La storia: la voce tolta resta, con data, riferimento e utente (legami-persona, testo e JSON).
    const std::string s = le::leggi(t.m, "legami-persona", [](Parametri& q) { q.scheda = "SP-000001"; });
    EXPECT_TRUE(contiene(s, "dal 2026-10-05 (a mano, scritta il 2026-09-12, riferimento \"telefonata del 12/9 (prova)\", utente TITOLARE): nessun "
                           "legame. Tolta (il 2026-10-06, riferimento \"scritta per errore (prova)\", utente TITOLARE).")) << s;
    const JsonDati j = JsonDati::parse(le::leggi(t.m, "legami-persona", [](Parametri& q) { q.scheda = "SP-000001"; }, {true, true}, true));
    const JsonDati& storia = j.at("schede").at(0).at("storia");
    ASSERT_EQ(storia.size(), 2u);
    EXPECT_EQ(storia[1].at("dal"), "2026-10-05");
    EXPECT_EQ(storia[1].at("tolta"), (JsonDati{{"data", "2026-10-06"}, {"riferimento", "scritta per errore (prova)"}, {"utente", "TITOLARE"}}));
    EXPECT_FALSE(storia[0].contains("tolta"));
    // Non si toglie due volte, e non si ripristina: si scrive una voce nuova (la tolta non diventa "sostituita").
    const std::string e = le::errore(t.m, "lega-persona", p);
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    EXPECT_TRUE(contiene(e, "non ha una voce del legame che comincia il 2026-10-05 e che conta (le voci che contano cominciano: 2026-09-14)")) << e;
    const PacchettoInMemoria di_nuovo = lega(t.m, "SP-000001", "2026-10-05", {"nessuno"});
    EXPECT_EQ(codici(di_nuovo, "SP-000001"), (std::vector<std::string>{"K-CTR-240 v0"}));
    EXPECT_FALSE(uno_con(problemi(di_nuovo, {Check::PersonCardsInvalid}), "v15"));
    // Tolta l'unica voce: da li' nessun legame.
    Parametri p2 = le::par_legame("SP-000002", "2026-09-14");
    p2.togli = true;
    const auto t2 = le::passo(lega(base(), "SP-000002", "2026-09-14", kCentroCasa), "lega-persona", p2);
    EXPECT_TRUE(contiene(t2.uscita, "Dal 2026-09-14 nessun legame.")) << t2.uscita;
    EXPECT_EQ(codici(t2.m, "SP-000002"), (std::vector<std::string>{"K-CTR-240 v0"}));
    // Senza --scrivi niente e' scritto (il pacchetto in memoria non cambia, la prova lo fa con passo); senza --dal: errore nei parametri.
    Parametri p3 = p;
    p3.dal.reset();
    EXPECT_TRUE(contiene(le::errore(t.m, "lega-persona", p3), "Serve --dal"));
}

// Cambio 6: --fino-al accorcia la voce in vigore quel giorno, con la fine di prima, la data, il riferimento e l'utente; si accorcia soltanto.
// Sabotaggi: l'accorciamento senza la fine di prima; un "accorciamento" che allunga; i giorni dopo la fine ancora legati.
TEST(Legami, VoceAccorciata) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = lega(m, "SP-000001", "2027-03-01", kCasaCentro);
    Parametri p = le::par("2027-01-07", "il centro chiude il servizio (prova)");
    p.scheda = "SP-000001";
    p.fino_al = day_from_text("2027-01-29");
    const auto a = le::passo(m, "lega-persona", p);
    EXPECT_TRUE(contiene(a.uscita, "la voce del 2026-09-14 vale fino al 2027-01-29 (prima fino al 2027-02-28). Dal giorno dopo nessun legame fino alla "
                                   "voce del 2027-03-01. I giorni prima non cambiano."))
        << a.uscita;
    EXPECT_TRUE(giorno(pacchetto(a.m), "SP-000001", "2027-01-28").valid);
    EXPECT_FALSE(giorno(pacchetto(a.m), "SP-000001", "2027-02-01").valid);
    EXPECT_TRUE(giorno(pacchetto(a.m), "SP-000001", "2027-03-01").valid);
    const std::vector<std::string> v = problemi(a.m, {Check::LinkMissing});
    EXPECT_TRUE(uno_con(v, "K-CTR-240 v0: Scheda persona SP-000001 (persona PT-000001): la persona viaggia con la nostra ditta in 12 giorni tra il "
                           "2027-02-01 e il 2027-02-25"))
        << tutti(v);
    EXPECT_FALSE(uno_con(problemi(a.m, {Check::PersonCardsInvalid}), "v15"));
    const JsonDati j = JsonDati::parse(le::leggi(a.m, "legami-persona", [](Parametri& q) { q.scheda = "SP-000001"; }, {true, true}, true));
    const JsonDati& voce = j.at("schede").at(0).at("storia").at(0);
    EXPECT_EQ(voce.at("al"), "2027-01-29");
    // La voce non aveva un "al" suo (finiva per la voce del 01/03): nessuna fine di prima scritta.
    const JsonDati primo{{"data", "2027-01-07"}, {"riferimento", "il centro chiude il servizio (prova)"}, {"utente", "TITOLARE"}};
    EXPECT_EQ(voce.at("accorciamenti"), JsonDati::array({primo})) << voce.dump();
    // Di nuovo, prima: la fine di prima e' quella scritta.
    p.fino_al = day_from_text("2027-01-15");
    const auto b = le::passo(a.m, "lega-persona", p);
    EXPECT_TRUE(contiene(b.uscita, "vale fino al 2027-01-15 (prima fino al 2027-01-29)")) << b.uscita;
    JsonDati secondo = primo;
    secondo["al_prima"] = "2027-01-29";
    EXPECT_EQ(JsonDati::parse(le::leggi(b.m, "legami-persona", [](Parametri& q) { q.scheda = "SP-000001"; }, {true, true}, true))
                  .at("schede").at(0).at("storia").at(0).at("accorciamenti"),
              JsonDati::array({primo, secondo}));
    // Si accorcia soltanto: il 22/01 (dopo la fine) non c'e' un legame in vigore; il 29/01 e' l'ultimo giorno.
    p.fino_al = day_from_text("2027-01-22");
    EXPECT_TRUE(contiene(le::errore(b.m, "lega-persona", p), "non ha un legame in vigore: non c'e' niente da accorciare"));
    p.fino_al = day_from_text("2027-01-29");
    EXPECT_TRUE(contiene(le::errore(a.m, "lega-persona", p), "Un legame si accorcia soltanto: --fino-al deve essere prima dell'ultimo giorno della voce "
                                                             "del 2026-09-14 (2027-01-29)"));
    // Una voce "nessuno" non si accorcia.
    PacchettoInMemoria n = lega(base(), "SP-000001", "2026-09-14", {"nessuno"});
    p.fino_al = day_from_text("2026-10-01");
    EXPECT_TRUE(contiene(le::errore(n, "lega-persona", p), "senza legame (\"nessuno\"): non c'e' niente da accorciare"));
}

// Cambio 11: kzero togli-scheda-persona --tutte toglie anche i legami della scheda e lo dice. Sabotaggio: i legami di una scheda che non c'e'
// (K-CTR-214 v15, causa a).
TEST(Legami, SchedaPersonaToltaConISuoiLegami) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = lega(m, "SP-000001", "2026-10-05", {"nessuno"});
    Parametri p = le::par("2026-10-06", "scheda scritta per errore (prova)");
    p.scheda = "SP-000001";
    p.tutte = true;
    const auto t = le::passo(m, "togli-scheda-persona", p);
    EXPECT_TRUE(contiene(t.uscita, "Tolti anche i suoi legami: 2 voci.")) << t.uscita;
    EXPECT_FALSE(uno_con(problemi(t.m, {Check::PersonCardsInvalid}), "v15"));
    EXPECT_FALSE(contiene(le::leggi(t.m, "legami-persona"), "SP-000001"));
    // Senza legami niente riga.
    p.scheda = "SP-000003";
    EXPECT_FALSE(contiene(le::passo(m, "togli-scheda-persona", p).uscita, "Tolti anche"));
}

// --- LegameSensibile (cambio 10) ---------------------------------------------------------------------------------------------------------

namespace {
// porta_a_porta_sensibile come chiesto e nessun luogo sensibile (il centro diurno di prova lo e': le case di chi ci va sono gia' legate per lui,
// e la prova non direbbe niente sul legame).
PacchettoInMemoria porta_a_porta(const PacchettoInMemoria& m, bool sensibile) {
    const PacchettoInMemoria n = cambia(m, "pacchetto.json", [&](JsonDati& d) { d["impostazioni"]["porta_a_porta_sensibile"] = sensibile; });
    return cambia(n, "luoghi.json", [](JsonDati& d) {
        for (JsonDati& l : d.at("luoghi")) l.erase("sensibile");
    });
}
bool legato(const PacchettoInMemoria& m, const char* codice) {
    const Lettura l = le::lettura(m);
    const Index idx(l.pacchetto);
    return LegameSensibile(&idx).casa(codice);
}
// Il punto del giovedi' di PT-000001 a PAP-343 (un luogo privato porta a porta, fermata della scheda 4000933): PU-000002.
PacchettoInMemoria con_il_punto_del_giovedi(const PacchettoInMemoria& m) {
    Parametri p = le::par();
    p.persona = "PT-000001";
    p.dal = day_from_text("2026-09-14");
    p.al = day_from_text("2027-06-12");
    const auto x = le::passo(m, "punto-persona", p, {"verso: andata", "luogo: PAP-343", "giorni: giovedi"});
    EXPECT_TRUE(contiene(x.uscita, "PU-000002")) << x.uscita;
    return x.m;
}
Parametri togli_il_punto() {
    Parametri p = le::par("2026-10-06", "il punto non serve piu' (prova)");
    p.punto = "PU-000002";
    p.togli = true;
    return p;
}
}  // namespace

// Cambio 10: un luogo privato porta a porta usato da un legame (tutta la storia) e' legato, anche con porta_a_porta_sensibile falso; cosi' il
// punto della persona usato da un legame si toglie e il luogo resta, legato. Una fermata pubblica del legame resta comune. Sabotaggi: i luoghi
// dei legami non legati (il punto non si toglie piu'); le voci sostituite non guardate; anche i luoghi pubblici legati.
TEST(Legami, LuogoPortaAPortaDelLegameLegato) {
    const PacchettoInMemoria spento = porta_a_porta(base(), false);
    EXPECT_FALSE(legato(spento, "PAP-343"));   // solo la fermata della scheda 4000933: non e' di nessuno
    const PacchettoInMemoria col_punto = con_il_punto_del_giovedi(spento);
    EXPECT_TRUE(legato(col_punto, "PAP-343"));   // il punto di una persona (K-033)
    // Senza legame il punto non si toglie: il luogo, usato dalla scheda servizio, non sarebbe piu' legato.
    const std::string rifiuto = le::errore(col_punto, "punto-persona", togli_il_punto());
    EXPECT_TRUE(contiene(rifiuto, "K-ERR-073: Il luogo privato PAP-343 del punto PU-000002 e' usato ancora da: ")) << rifiuto;
    EXPECT_TRUE(contiene(rifiuto, "schede_servizi.json /schede/11/versioni/0/scheda/fermate/1/luogo (in SCH-4000933-1)")) << rifiuto;
    // Con il legame del giovedi' su quel punto, il punto si toglie e il luogo resta, legato.
    const PacchettoInMemoria legata =
        lega(col_punto, "SP-000001", "2026-09-14",
             {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi", "regola: SCH-4000933-1 / PAP-343 -> L-CENTRO / giovedi"});
    EXPECT_TRUE(giorno(pacchetto(legata), "SP-000001", "2026-09-17").valid);
    const auto tolto = le::passo(legata, "punto-persona", togli_il_punto());
    EXPECT_TRUE(contiene(tolto.uscita, "Il luogo privato PAP-343 resta in luoghi.json: lo usano altri dati, e resta legato")) << tolto.uscita;
    EXPECT_TRUE(legato(tolto.m, "PAP-343"));
    EXPECT_FALSE(legato(tolto.m, "L-CENTRO"));
    // Il giovedi' il legame non vale piu': PAP-343 non e' piu' il punto della persona (K-CTR-238 variante 4).
    EXPECT_TRUE(uno_con(problemi(tolto.m, {Check::LinkNotValid}), "K-CTR-238 v4: Scheda persona SP-000001")) << tutti(problemi(tolto.m, {Check::LinkNotValid}));
    // La voce che usava PAP-343 sostituita da una che non lo usa: il luogo resta legato (la storia non sparisce mai).
    const PacchettoInMemoria sostituita = lega(legata, "SP-000001", "2026-09-14", kCasaCentro);
    EXPECT_TRUE(contiene(le::passo(sostituita, "punto-persona", togli_il_punto()).uscita, "resta legato"));
    // Il giro del cambio 10: il legame confermato su quel punto e poi tolto (la voce resta scritta, segnata "tolta"), poi --togli del punto:
    // accettato, e il luogo resta legato (anche una voce tolta lo usa).
    Parametri pt = le::par_legame("SP-000001", "2026-09-14", "2026-09-15");
    pt.riferimento = "scritta per errore (prova)";
    pt.togli = true;
    const auto legame_tolto = le::passo(legata, "lega-persona", pt);
    EXPECT_TRUE(contiene(legame_tolto.uscita, "tolta la voce del 2026-09-14")) << legame_tolto.uscita;
    EXPECT_TRUE(legato(legame_tolto.m, "PAP-343"));
    const auto punto_dopo = le::passo(legame_tolto.m, "punto-persona", togli_il_punto());
    EXPECT_TRUE(contiene(punto_dopo.uscita, "Il luogo privato PAP-343 resta in luoghi.json: lo usano altri dati, e resta legato")) << punto_dopo.uscita;
    EXPECT_TRUE(legato(punto_dopo.m, "PAP-343"));
    // Con porta_a_porta_sensibile vero tutte le case porta a porta sono legate: il punto si toglie anche senza legame.
    const PacchettoInMemoria acceso = con_il_punto_del_giovedi(porta_a_porta(base(), true));
    EXPECT_TRUE(contiene(le::passo(acceso, "punto-persona", togli_il_punto()).uscita, "resta legato"));
}
// --- Posti e confronto con le persone legate (D5) --------------------------------------------------------------------------------------

namespace {
// kzero posti-liberi o confronta-schede su una scheda, dal 14 al 18 settembre 2026 (o "al").
std::string resoconto(const PacchettoInMemoria& m, const char* comando, const char* scheda, bool json = false, const char* al = "2026-09-18") {
    return le::leggi(
        m, comando,
        [&](Parametri& q) {
            q.scheda = scheda;
            q.dal = day_from_text("2026-09-14");
            q.al = day_from_text(al);
        },
        {true, true}, json);
}
// Il primo periodo del primo giro della prima versione di kzero posti-liberi --formato json.
JsonDati primo_periodo(const PacchettoInMemoria& m, const char* scheda) {
    return JsonDati::parse(resoconto(m, "posti-liberi", scheda, true)).at("versioni").at(0).at("giri").at(0).at("periodi").at(0);
}
}  // namespace

// D5 a), c), d): sulla scheda nessun utente dell'elenco, solo persone legate: "secondo i punti" sono le persone legate (piu' le altre schede),
// detto in chiaro; la persona legata conta con gli attivi, nella sua lista, una volta sola anche con due schede persona; il confronto dice
// "con il punto o legate". Sabotaggi: le persone legate non contate; contate due volte; il testo che non dice "nessun utente dell'elenco".
TEST(Legami, PostiEConfrontoConLePersoneLegate) {
    const PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    const std::string t = resoconto(m, "posti-liberi", "SCH-4000931-1");
    EXPECT_TRUE(contiene(t, "lunedi, mercoledi, giovedi dal 2026-09-14 al 2026-09-17 (3 giorni): a bordo 3 secondo la scheda, 3 secondo i punti (1 "
                            "persona legata, 2 da altre schede; nessun utente dell'elenco su questa scheda)."))
        << t;
    EXPECT_TRUE(contiene(t, "      Persone legate: PT-000001.\n")) << t;
    EXPECT_TRUE(contiene(t, "martedi, venerdi dal 2026-09-15 al 2026-09-18 (2 giorni): a bordo 3 secondo la scheda, 2 secondo i punti (2 da altre "
                            "schede; nessun utente dell'elenco su questa scheda)."))
        << t;
    const JsonDati a = primo_periodo(m, "SCH-4000931-1").at("a_bordo");
    EXPECT_EQ(a.at("punti"), 3);
    EXPECT_EQ(a.at("persone_legate"), 1);
    EXPECT_EQ(a.at("nessun_utente_elenco"), true);
    EXPECT_EQ(a.at("elenco_mancante"), false);
    // Con diritto al servizio (il giro "grave"), mai tra gli attivi dell'elenco ne' tra gli sbloccati (sabotaggio: contata come sbloccata).
    EXPECT_EQ(a.at("con_diritto"), 3);
    EXPECT_EQ(a.at("attivi"), 0);
    EXPECT_EQ(a.at("sbloccati"), 0);
    EXPECT_TRUE(primo_periodo(m, "SCH-4000931-1").at("utenti").at("sbloccati").empty());
    EXPECT_TRUE(primo_periodo(m, "SCH-4000931-1").at("utenti").at("attivi").empty());
    EXPECT_EQ(primo_periodo(m, "SCH-4000931-1").at("persone_legate").size(), 1u);
    const std::string c = resoconto(m, "confronta-schede", "SCH-4000931-1");
    EXPECT_TRUE(contiene(c, "  lunedi 2026-09-14: numeri uguali.\n    07:30 PAP-341 (1a volta): salgono 1 sulla scheda, 1 con il punto o legate; scendono "
                            "0 sulla scheda, 0 con il punto o legate. Persone legate che salgono: PT-000001 (SP-000001)."))
        << c;
    EXPECT_TRUE(contiene(c, "  martedi 2026-09-15: numeri diversi.")) << c;   // il martedi' la persona non viaggia
    // Una persona sola anche con due schede persona legate alla stessa scheda (stessi passaggi: niente K-CTR-244).
    PacchettoInMemoria due = le::scheda_nuova(m, "PT-000001", "", "andata", "casa", "L-CENTRO", "08:00");   // SP-000010
    due = lega(due, "SP-000010", "2026-09-14", kCasaCentro);
    EXPECT_EQ(primo_periodo(due, "SCH-4000931-1").at("a_bordo").at("persone_legate"), 1);
    EXPECT_FALSE(uno_con(problemi(due, {Check::LinkTwoLinks}), "K-CTR-244"));
    // Il numero prudente e' il piu' grande: una seconda persona legata a PAP-341 (dove la scheda scrive 1): 4 secondo i punti, 3 la scheda.
    PacchettoInMemoria piu = le::scheda_nuova(m, "", "Moro, Lia (inventato)", "andata", "casa", "L-CENTRO", "08:00");   // SP-000010, PT-000007
    piu = le::casa(piu, "PT-000007", "PAP-341");
    piu = lega(piu, "SP-000010", "2026-09-14", kCasaCentro);
    const JsonDati pp = primo_periodo(piu, "SCH-4000931-1");
    EXPECT_EQ(pp.at("a_bordo").at("persone_legate"), 2);
    EXPECT_EQ(pp.at("a_bordo").at("prudente"), 4);
    EXPECT_EQ(pp.at("a_bordo").at("prudente_da"), "punti");
    EXPECT_EQ(pp.at("liberi").at("prudente"), 0);
}

// D5 d), nel nucleo: due schede persona della stessa persona legate agli stessi passaggi danno una corsa sola (con la prima scheda persona in
// ordine di codice), giorno per giorno. Il posti e il confronto ricontano per persona, quindi questa regola si vede solo qui. Sabotaggio: le due
// corse tenute tutte e due.
TEST(Legami, UnaCorsaSolaConDueSchedePersonaUguali) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = le::scheda_nuova(m, "PT-000001", "", "andata", "casa", "L-CENTRO", "08:00");   // SP-000010
    m = lega(m, "SP-000010", "2026-09-14", kCasaCentro);
    const Package p = pacchetto(m);
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    const LinkedRides r = linked_rides(p, idx, cal, DateRange{g("2026-09-14"), g("2026-09-18")});
    std::vector<Day> giorni;
    for (const auto& [k, v] : r) {
        giorni.push_back(k.second);
        ASSERT_EQ(v.size(), 1u) << text_from_day(k.second);
        EXPECT_EQ(v[0].person, "PT-000001");
        EXPECT_EQ(v[0].card, "SP-000001");
    }
    EXPECT_EQ(giorni, (std::vector<Day>{g("2026-09-14"), g("2026-09-16"), g("2026-09-17")}));
}

// D5 d), la stessa persona con due legami diversi sulla stessa versione lo stesso giorno (due schede persona di PT-000006 per l'andata: una fino
// al centro, una fino all'infanzia): K-CTR-244, e la persona si conta una volta sui tratti in comune. I tratti del secondo legame stanno dentro
// quelli del primo: i posti sono gli stessi che con il primo legame solo. Sabotaggio: la persona contata due volte sullo stesso tratto.
TEST(Legami, DueLegamiDiversiSullaStessaScheda) {
    const PacchettoInMemoria uno = lega(base(), "SP-000009", "2026-09-21", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-CENTRO"});
    PacchettoInMemoria due = le::scheda_nuova(uno, "PT-000006", "", "andata", "casa", "L-INFANZIA", "08:00");   // SP-000010
    due = lega(due, "SP-000010", "2026-09-21", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-INFANZIA / 2"});
    EXPECT_TRUE(giorno(pacchetto(due), "SP-000010", "2026-09-21").valid);
    EXPECT_TRUE(uno_con(problemi(due, {Check::LinkTwoLinks}), "SP-000009, SP-000010")) << tutti(problemi(due, {Check::LinkTwoLinks}));
    const JsonDati a = JsonDati::parse(resoconto(uno, "posti-liberi", "SCH-4000914-1", true, "2026-09-27")).at("versioni");
    const JsonDati b = JsonDati::parse(resoconto(due, "posti-liberi", "SCH-4000914-1", true, "2026-09-27")).at("versioni");
    ASSERT_EQ(a.size(), b.size());
    int con_legate = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        ASSERT_EQ(a[i].at("giri").size(), b[i].at("giri").size());
        for (std::size_t j = 0; j < a[i].at("giri").size(); ++j) {
            const JsonDati& pa = a[i].at("giri")[j].at("periodi");
            const JsonDati& pb = b[i].at("giri")[j].at("periodi");
            ASSERT_EQ(pa.size(), pb.size());
            for (std::size_t k = 0; k < pa.size(); ++k) {
                EXPECT_EQ(pa[k].at("a_bordo"), pb[k].at("a_bordo")) << pb[k].dump();
                EXPECT_EQ(pa[k].at("liberi"), pb[k].at("liberi")) << pb[k].dump();
                EXPECT_EQ(pa[k].at("persone_legate"), pb[k].at("persone_legate")) << pb[k].dump();
                if (pb[k].at("a_bordo").at("persone_legate") == 1) ++con_legate;
            }
        }
    }
    EXPECT_GT(con_legate, 0);
}

// D5 b): manca l'elenco del committente: "almeno N" (solo le persone legate), in JSON i punti null e "elenco_mancante"; nessun confronto in
// quei giorni (niente K-CTR-181 e 182). Sabotaggi: un numero dei punti senza "almeno"; il confronto fatto lo stesso.
TEST(Legami, PostiSenzaLElencoDelCommittente) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m.file.erase("elenco_utenti.json");
    const std::string t = resoconto(m, "posti-liberi", "SCH-4000931-1", false, "2026-09-15");
    EXPECT_TRUE(contiene(t, "lunedi 2026-09-14: a bordo 3 secondo la scheda, almeno 3 secondo i punti (manca l'elenco del committente: contate solo "
                            "le persone legate; 1 persona legata, 2 da altre schede)."))
        << t;
    EXPECT_TRUE(contiene(t, "martedi 2026-09-15: a bordo 3 secondo la scheda (senza l'elenco del committente: niente punti).")) << t;
    const JsonDati a = primo_periodo(m, "SCH-4000931-1").at("a_bordo");
    EXPECT_TRUE(a.at("punti").is_null());
    EXPECT_EQ(a.at("punti_almeno"), 3);
    EXPECT_EQ(a.at("elenco_mancante"), true);
    const JsonDati c = JsonDati::parse(resoconto(m, "confronta-schede", "SCH-4000931-1", true, "2026-09-15"));
    EXPECT_TRUE(c.at("versioni").empty()) << c.dump();
    EXPECT_TRUE(c.at("problemi").empty()) << c.dump();
}

// Cambio 4: nei giorni "da decidere" il legame conta (dalla parte prudente) anche nei posti. Sabotaggio: i giorni da decidere non contati.
TEST(Legami, PostiNeiGiorniDaDecidere) {
    PacchettoInMemoria m = lega(base(), "SP-000007", "2026-09-14", {"regola: SCH-4000936-1 / PAP-349 -> L-TRASB-PONTE"});
    Parametri pd = le::par();
    pd.scheda = "SP-000007";
    pd.dal = g("2026-09-14");
    m = le::passo(m, "cambia-scheda-persona", pd, {"fa: da decidere"}).m;
    EXPECT_TRUE(giorno(pacchetto(m), "SP-000007", "2026-09-14").undecided);
    const JsonDati pp = primo_periodo(m, "SCH-4000936-1");
    EXPECT_EQ(pp.at("a_bordo").at("persone_legate"), 1) << pp.dump();
    EXPECT_TRUE(contiene(resoconto(m, "posti-liberi", "SCH-4000936-1"), "Persone legate: PT-000005.")) << resoconto(m, "posti-liberi", "SCH-4000936-1");
}
// Un giorno fatto da un'altra ditta (kzero chi-fa-viaggio): la persona quel giorno non viaggia con noi, il legame non conta e non dice niente.
// Sabotaggio: il legame valido anche nei giorni di un'altra ditta.
TEST(Legami, GiornoDiUnAltraDitta) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    Parametri pd = le::par();
    pd.scheda = "SP-000001";
    pd.dal = g("2026-09-14");
    m = le::passo(m, "chi-fa-viaggio", pd, {"mercoledi: ditta BETA"}).m;
    const Package p = pacchetto(m);
    EXPECT_TRUE(giorno(p, "SP-000001", "2026-09-14").valid);   // lunedi: la nostra ditta
    const LinkDay me = giorno(p, "SP-000001", "2026-09-16");   // mercoledi: la ditta BETA
    EXPECT_FALSE(me.ours);
    EXPECT_FALSE(me.valid);
    EXPECT_TRUE(primo_periodo(m, "SCH-4000931-1").at("persone_legate").size() == 1u);
    const JsonDati j = JsonDati::parse(resoconto(m, "posti-liberi", "SCH-4000931-1", true));
    bool mercoledi = false;
    for (const JsonDati& pe : j.at("versioni").at(0).at("giri").at(0).at("periodi"))
        for (const JsonDati& d : pe.at("giorni"))
            if (d == "2026-09-16") {
                mercoledi = true;
                EXPECT_EQ(pe.at("a_bordo").at("persone_legate"), 0) << pe.dump();
            }
    EXPECT_TRUE(mercoledi) << j.dump();
}

// Il legame e' un dato comune: posti e confronto uguali per ogni utente (tutti i dati, i soli personali, nessuno), anche per la persona che vuole
// l'accompagnatore (SP-000009, dato particolare), contata una volta sola: l'accompagnatore e' quello della scheda, mai un posto in piu' della
// persona. Dal K-043 anche le persone delle schede utente legate di ogni versione in posti-liberi (TUTTE e INSIEME), contate davvero (1 sulle
// due schede). Sabotaggi: le persone legate contate solo da chi vede i dati particolari; l'accompagnatore della scheda persona contato due
// volte; (K-043) i conti delle schede utente solo per chi vede i dati particolari.
TEST(Legami, PostiEConfrontoUgualiPerOgniUtente) {
    const PacchettoInMemoria m = lega(lega(base(), "SP-000009", "2026-09-21", {"regola: SCH-4000914-1 / F-CASTELROVO-ALTO -> L-CENTRO"}),
                                      "SP-000001", "2026-09-14", kCasaCentro);
    const auto conti = [&](const std::string& comando, const char* scheda, kzero::api::Visibilita v) {
        const JsonDati j = JsonDati::parse(le::leggi(
            m, comando,
            [&](Parametri& q) {
                q.scheda = scheda;
                q.dal = day_from_text("2026-09-14");
                q.al = day_from_text("2026-09-27");
            },
            v, true));
        JsonDati out = JsonDati::array();
        for (const JsonDati& ver : j.at("versioni")) {
            if (comando == "posti-liberi") {
                // K-043: le persone delle schede utente legate (TUTTE e INSIEME) sono dati comuni, uguali per ogni utente.
                out.push_back(JsonDati::array({"conti", ver.at("persone_schede_utente"), ver.at("persone_schede_utente_insieme")}));
                for (const JsonDati& gi : ver.at("giri"))
                    for (const JsonDati& pe : gi.at("periodi"))
                        out.push_back(JsonDati::array({pe.at("giorni"), pe.at("a_bordo"), pe.at("liberi"), pe.at("persone_legate"), pe.at("stato")}));
            } else {
                for (const JsonDati& pe : ver.at("periodi"))
                    for (const JsonDati& pa : pe.at("passaggi"))
                        out.push_back(JsonDati::array({pe.at("giorni"), pe.at("diverso"), pa.at("riga"), pa.at("salgono"), pa.at("scendono"),
                                                       pa.at("legate_salgono"), pa.at("legate_scendono")}));
            }
        }
        return out;
    };
    for (const char* comando : {"posti-liberi", "confronta-schede"})
        for (const char* scheda : {"SCH-4000914-1", "SCH-4000931-1"}) {
            const JsonDati tutti_i_dati = conti(comando, scheda, {true, true});
            EXPECT_FALSE(tutti_i_dati.empty()) << comando << " " << scheda;
            EXPECT_EQ(conti(comando, scheda, {true, false}), tutti_i_dati) << comando << " " << scheda;
            EXPECT_EQ(conti(comando, scheda, {false, false}), tutti_i_dati) << comando << " " << scheda;
        }
    // K-043: i conti delle schede utente ci sono (una persona su ognuna delle due schede), per ogni utente.
    for (const char* scheda : {"SCH-4000914-1", "SCH-4000931-1"})
        for (const kzero::api::Visibilita v : {kzero::api::Visibilita{true, true}, kzero::api::Visibilita{false, false}}) {
            const JsonDati x = conti("posti-liberi", scheda, v).at(0);
            ASSERT_EQ(x.at(0), "conti") << scheda << " " << x.dump();
            EXPECT_EQ(x.at(1), 1) << scheda << " " << x.dump();
            EXPECT_EQ(x.at(2), 1) << scheda << " " << x.dump();
        }
    // SP-000009 (con l'accompagnatore) una persona sola nei posti della scheda dell'infanzia, nei giorni in cui viaggia.
    int con_la_persona = 0;
    for (const JsonDati& x : conti("posti-liberi", "SCH-4000914-1", {true, true})) {
        if (x.at(0) == "conti") continue;
        EXPECT_LE(x.at(1).at("persone_legate").get<int>(), 1) << x.dump();
        if (x.at(1).at("persone_legate") == 1) {
            ++con_la_persona;
            EXPECT_EQ(x.at(3).size(), 1u) << x.dump();
        }
    }
    EXPECT_GT(con_la_persona, 0);
}
// --- kzero legami-persona ----------------------------------------------------------------------------------------------------------------

// La storia (anche le voci sostituite) e i periodi per giorno della settimana: vale, da completare (a voce), non vale (con il controllo), nessun
// legame (con o senza K-CTR-240), chi fa da decidere, luogo che non si puo' verificare. Solo codici. Sabotaggi: una voce sostituita che non si
// vede; un giorno da decidere detto "K-CTR-240"; un periodo che unisce stati diversi.
TEST(Legami, LegamiPersonaStoriaEPeriodi) {
    PacchettoInMemoria m = lega(base(), "SP-000005", "2026-09-14", {"regola: SCH-4000934-1 / PAP-346 -> L-TRASB-CROCE"});
    m = lega(m, "SP-000007", "2026-09-14", {"regola: SCH-4000936-1 / PAP-349 -> L-TRASB-PONTE"});
    m = lega(m, "SP-000003", "2026-09-14", {"regola: SCH-4000933-1 / PAP-342 -> L-CENTRO"});
    m = lega(m, "SP-000003", "2026-09-14", {"regola: SCH-4000933-1 / PAP-342 -> L-CENTRO / lunedi, mercoledi"});   // sostituisce
    Parametri pd = le::par();
    pd.scheda = "SP-000007";
    pd.dal = g("2026-09-14");
    m = le::passo(m, "cambia-scheda-persona", pd, {"fa: da decidere"}).m;
    const auto periodo = [](const char* persona, const char* scheda) {
        return [=](Parametri& q) {
            if (persona) q.persona = persona;
            if (scheda) q.scheda = scheda;
            q.dal = day_from_text("2026-12-21");
            q.al = day_from_text("2027-01-13");
        };
    };
    const std::string t = le::leggi(m, "legami-persona", periodo("PT-000004", nullptr));
    EXPECT_TRUE(contiene(t, "Legami delle schede persona dal 2026-12-21 al 2027-01-13 (solo codici; legge soltanto).\n"
                            "Scheda persona SP-000005 (persona PT-000004):\n  Storia (anche le voci sostituite e tolte, che non contano):\n    dal "
                            "2026-09-14 (a mano, scritta il 2026-09-12, riferimento \"telefonata del 12/9 (prova)\", utente TITOLARE): tutti i giorni: "
                            "SCH-4000934-1 versione 1, sale a PAP-346 (1a volta), scende a L-TRASB-CROCE (1a volta).\n"))
        << t;
    // K-035: nei giorni in cui il legame vale anche la finestra sull'ora della scheda (da completare: non controllabile, senza avvisi); dal
    // K-037 anche l'ora della scheda confrontata con l'orario della ditta (qui non si confrontano).
    EXPECT_TRUE(contiene(t, "    lunedi 2026-12-21: da completare (trasbordo, avviso K-CTR-241), SCH-4000934-1 versione 1, sale 07:00 PAP-346 (1a "
                            "volta), scende 07:12 L-TRASB-CROCE (1a volta), trasbordo autorizzato a voce.\n      finestra sull'ora della scheda "
                            "(orario della persona 08:20, provvisorio): non controllabile: il legame e' da completare (trasbordo): l'ora al centro non "
                            "e' sulla scheda.\n      ora della scheda e orario della ditta: non si confrontano (legame da completare).\n    lunedi dal 2026-12-28 al 2027-01-04 (2 giorni): il legame non vale: la scheda servizio non gira (il "
                            "calendario della versione o un'interruzione) (K-CTR-238).\n"))
        << t;
    EXPECT_TRUE(contiene(t, "Scheda persona SP-000006 (persona PT-000004):\n  Nessuna voce del legame.\n")) << t;
    EXPECT_TRUE(contiene(t, "    lunedi dal 2026-12-21 al 2027-01-11 (4 giorni): nessun legame (avviso K-CTR-240).\n")) << t;
    EXPECT_FALSE(contiene(t, "SP-000007")) << t;   // solo le schede della persona
    // Da decidere: il legame c'e' e lo si dice; nessun K-CTR-240.
    const std::string d = le::leggi(m, "legami-persona", periodo(nullptr, "SP-000007"));
    EXPECT_TRUE(contiene(d, "    lunedi 2026-12-21: da completare (trasbordo, avviso K-CTR-241), SCH-4000936-1 versione 1, sale 06:55 PAP-349 (1a "
                            "volta), scende 07:10 L-TRASB-PONTE (1a volta); chi fa il viaggio e' da decidere.\n"))
        << d;
    // La voce sostituita resta, segnata (data e riferimento della voce nuova, che ha il suo utente); il giovedi' nessun legame.
    const std::string s3 = le::leggi(m, "legami-persona", periodo(nullptr, "SP-000003"));
    EXPECT_TRUE(contiene(s3, "tutti i giorni: SCH-4000933-1 versione 1, sale a PAP-342 (1a volta), scende a L-CENTRO (1a volta). Sostituita (il "
                             "2026-09-12, riferimento \"telefonata del 12/9 (prova)\").\n    dal 2026-09-14 (a mano"))
        << s3;
    EXPECT_TRUE(contiene(s3, "    giovedi dal 2026-12-24 al 2027-01-07 (3 giorni): nessun legame (avviso K-CTR-240).\n")) << s3;
    // JSON: gli stati, il motivo con il controllo e la variante, la volta e l'orario dei passaggi.
    const JsonDati j = JsonDati::parse(le::leggi(m, "legami-persona", periodo(nullptr, "SP-000005"), {true, true}, true));
    EXPECT_EQ(j.at("schema"), "legami_persona");
    const JsonDati& per = j.at("schede").at(0).at("periodi");
    const JsonDati& primo = per.at(0);
    EXPECT_EQ(primo.at("stato"), "da_completare");
    EXPECT_EQ(primo.at("a_voce"), true);
    EXPECT_EQ(primo.at("sale"), (JsonDati{{"luogo", "PAP-346"}, {"volta", 1}, {"riga", 1}, {"orario", "07:00"}}));
    EXPECT_TRUE(primo.at("motivo").is_null());
    const JsonDati& fermo = per.at(1);
    EXPECT_EQ(fermo.at("stato"), "non_vale");
    EXPECT_EQ(fermo.at("motivo"), (JsonDati{{"controllo", "K-CTR-238"}, {"variante", 0},
                                            {"testo", "la scheda servizio non gira (il calendario della versione o un'interruzione)"}}));
    EXPECT_TRUE(fermo.at("versione").is_null());
    EXPECT_TRUE(fermo.at("sale").at("orario").is_null());
    // Il luogo della persona che non si puo' verificare (senza casa): il legame conta, e lo si dice.
    Parametri pc = le::par();
    pc.persona = "PT-000002";
    pc.dal = g("2026-09-14");
    const PacchettoInMemoria senza_casa = le::passo(m, "casa-persona", pc, {"casa: nessuna"}).m;
    const std::string n = le::leggi(senza_casa, "legami-persona", periodo(nullptr, "SP-000003"));
    EXPECT_TRUE(contiene(n, "; il luogo della persona non si puo' verificare (vedi i suoi avvisi).\n")) << n;
    EXPECT_TRUE(contiene(n, "    giovedi dal 2026-12-24 al 2027-01-07 (3 giorni): nessun legame; il luogo della persona non si puo' verificare")) << n;
    const JsonDati jn = JsonDati::parse(le::leggi(senza_casa, "legami-persona", periodo(nullptr, "SP-000003"), {true, true}, true));
    EXPECT_EQ(jn.at("schede").at(0).at("periodi").at(0).at("luogo_non_verificabile"), true);
}

// --- K-035, punto 0: le prove che mancavano al K-034 ------------------------------------------------------------------------------------

namespace {
// Il pacchetto con una scheda servizio in piu' (contratto CT-SCU, presa in carico 2026-09-10): le righe dei fogli "schede" e "fermate" (con le
// colonne del K-034, separate da tabulazioni) sotto i titoli di tests/esempi/k034-legami.
PacchettoInMemoria con_una_scheda(const PacchettoInMemoria& m, const std::string& schede, const std::string& fermate) {
    namespace sk = kzero::prove::schede;
    sk::Fogli f = le::fogli_k034("");
    f.schede.resize(1);
    f.fermate.resize(1);
    for (const auto& r : sk::righe_tsv(schede)) f.schede.push_back(r);
    for (const auto& r : sk::righe_tsv(fermate)) f.fermate.push_back(r);
    return kzero::prove::posti::con_tutte_le_schede(m, f, "2026-09-10");
}
// Ritorno 4000939/1 sul mezzo ALFA-06 (AA 106 AA: nessun'altra scheda lo usa, quindi nessuno a bordo da altre schede): dal centro alle 16:00
// (sale PT-000001), PAP-341 alle 16:20 (scende PT-000001, a meta' scheda), Pradello, Piazza alle 16:30 (sale PT-000002), PAP-342 alle 16:45.
PacchettoInMemoria con_il_ritorno_a_meta(const PacchettoInMemoria& m) {
    return con_una_scheda(m,
                          "4000939 / 1\t8e3b1d20-28bb-4c5f-9d00-000000000939\tRitorno Pomeriggio\tCentro diurno Il Faro\t14/09/2026\t12/06/2027\tX\tX\t"
                          "X\tX\tX\t\t\t#2\tX\t\t#170\t9,0\t5,0\tSCOLASTICO\tSempre\tScheda nuova\t\tAA 106 AA\n",
                          "4000939 / 1\t16:00\tCentro diurno Il Faro\t\t#1\t\t\t5,0\t\n"
                          "4000939 / 1\t16:20\t\tPAP-341\t\t#1\t4,0\t\t\n"
                          "4000939 / 1\t16:30\tPradello, Piazza\t\t#1\t\t2,0\t\t\n"
                          "4000939 / 1\t16:45\t\tPAP-342\t\t#1\t3,0\t\t\n");
}
}  // namespace

// Punto 0 a): una persona legata al ritorno che scende a meta' scheda non e' contata sui tratti dopo la sua discesa. PT-000001 sale al centro e
// scende a PAP-341; PT-000002 sale dopo, a Pradello, Piazza (la sua scheda persona di ritorno parte da li'). Mai tutte e due a bordo insieme:
// a bordo al massimo 1 persona legata. Sabotaggio: la persona legata contata dalla salita alla fine della scheda (a bordo 2).
TEST(Legami, RitornoConLaDiscesaAMetaScheda) {
    PacchettoInMemoria m = con_il_ritorno_a_meta(base());
    m = le::scheda_nuova(m, "PT-000002", "", "ritorno", "F-PRADELLO", "casa", "16:30");   // SP-000010
    m = lega(m, "SP-000002", "2026-09-14", {"regola: SCH-4000939-1 / L-CENTRO -> PAP-341"});
    m = lega(m, "SP-000010", "2026-09-14", {"regola: SCH-4000939-1 / F-PRADELLO -> PAP-342"});
    EXPECT_TRUE(giorno(pacchetto(m), "SP-000002", "2026-09-14").valid);
    EXPECT_TRUE(giorno(pacchetto(m), "SP-000010", "2026-09-14").valid);
    const JsonDati pp = primo_periodo(m, "SCH-4000939-1");
    EXPECT_EQ(pp.at("persone_legate").size(), 2u) << pp.dump();
    EXPECT_EQ(pp.at("a_bordo").at("persone_legate"), 1) << pp.dump();
    EXPECT_EQ(pp.at("a_bordo").at("altre_schede"), 0) << pp.dump();
    EXPECT_EQ(pp.at("a_bordo").at("punti"), 1) << pp.dump();
    EXPECT_EQ(pp.at("a_bordo").at("scheda"), 1) << pp.dump();   // anche la scheda: scende 1 a PAP-341 prima che ne salga 1 a Pradello
    const std::string t = resoconto(m, "posti-liberi", "SCH-4000939-1");
    EXPECT_TRUE(contiene(t, "1 secondo i punti (1 persona legata; nessun utente dell'elenco su questa scheda)")) << t;
    EXPECT_TRUE(contiene(t, "      Persone legate: PT-000001, PT-000002.\n")) << t;
}

// Punto 0 a): un giro oltre i posti del mezzo solo per le persone legate e' "grave" (D5 d del K-034). Sulla 4000931/1 (ALFA-04, 4 posti) la
// scheda scrive 3 a bordo (ci stanno); con 2 persone legate a bordo 4 (dentro, liberi 0), con 3 a bordo 5: grave, oltre i posti del mezzo, e
// K-CTR-195. Sabotaggio: le persone legate non contate tra chi ha diritto (con_diritto): il giro solo "da decidere".
TEST(Legami, GiroGraveSoloPerLePersoneLegate) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    m = le::scheda_nuova(m, "", "Moro, Lia (inventato)", "andata", "casa", "L-CENTRO", "08:00");   // SP-000010, PT-000007
    m = le::casa(m, "PT-000007", "PAP-341");
    m = lega(m, "SP-000010", "2026-09-14", kCasaCentro);
    const JsonDati due = primo_periodo(m, "SCH-4000931-1");
    EXPECT_EQ(due.at("a_bordo").at("scheda"), 3) << due.dump();
    EXPECT_EQ(due.at("a_bordo").at("con_diritto"), 4) << due.dump();
    EXPECT_EQ(due.at("stato"), "dentro") << due.dump();
    m = le::scheda_nuova(m, "", "Neri, Tea (inventato)", "andata", "casa", "L-CENTRO", "08:00");   // SP-000011, PT-000008
    m = le::casa(m, "PT-000008", "PAP-341");
    m = lega(m, "SP-000011", "2026-09-14", kCasaCentro);
    const JsonDati tre = primo_periodo(m, "SCH-4000931-1");
    EXPECT_EQ(tre.at("a_bordo").at("scheda"), 3) << tre.dump();
    EXPECT_EQ(tre.at("a_bordo").at("persone_legate"), 3) << tre.dump();
    EXPECT_EQ(tre.at("a_bordo").at("con_diritto"), 5) << tre.dump();
    EXPECT_EQ(tre.at("stato"), "grave") << tre.dump();
    EXPECT_EQ(tre.at("motivo"), "oltre_i_posti_del_mezzo") << tre.dump();
    const std::string t = resoconto(m, "posti-liberi", "SCH-4000931-1");
    EXPECT_TRUE(contiene(t, "Avviso K-CTR-195: Scheda SCH-4000931-1 (versione 1), 1o giro (07:30-08:00): grave: a bordo 5 con diritto")) << t;
    EXPECT_TRUE(uno_con(problemi(m, {Check::SeatsSerious}), "K-CTR-195 v0: Scheda SCH-4000931-1 (versione 1), 1o giro (07:30-08:00): grave"));
}

// Punto 0 a): K-CTR-199 variante 1: una persona legata con la scheda persona attrezzata (carrozzina) vale un posto e la carrozzina non e' contata.
// La variante 0 resta quella della scheda servizio attrezzata (la 4000913/1). Sabotaggi: la scheda persona attrezzata non guardata; la
// variante 1 data come 0.
TEST(Legami, PersonaLegataConLaSchedaAttrezzata) {
    PacchettoInMemoria m = lega(base(), "SP-000001", "2026-09-14", kCasaCentro);
    EXPECT_FALSE(uno_con(problemi(m, {Check::SeatsWheelchairs}), "K-CTR-199 v1"));
    m = le::scheda_nuova(m, "", "Moro, Lia (inventato)", "andata", "casa", "L-CENTRO", "08:00", {"attrezzato: si"});   // SP-000010, PT-000007
    m = le::casa(m, "PT-000007", "PAP-341");
    m = lega(m, "SP-000010", "2026-09-14", kCasaCentro);
    const std::vector<std::string> v = problemi(m, {Check::SeatsWheelchairs});
    EXPECT_TRUE(uno_con(v, "K-CTR-199 v1: Scheda SCH-4000931-1 (versione 1): la persona legata PT-000007 (scheda persona SP-000010) ha la scheda "
                           "attrezzata (carrozzina): e' contata come un posto"))
        << tutti(v);
    EXPECT_FALSE(uno_con(v, "PT-000001")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-199 v0: Scheda SCH-4000913-1 (versione 1): e' attrezzata")) << tutti(v);
    // Contata come un posto (non due).
    EXPECT_EQ(primo_periodo(m, "SCH-4000931-1").at("a_bordo").at("persone_legate"), 2);
    EXPECT_EQ(primo_periodo(m, "SCH-4000931-1").at("a_bordo").at("punti"), 4);
}

// Punto 0 b): kzero conferma-legami con la discesa che non e' quella del candidato: un luogo diverso (PAP-343, la casa di nessuno, che sulla
// 4000933/1 viene dopo la salita) o una volta diversa (la scuola dell'infanzia della 4000914/1 c'e' tre volte: i candidati di SP-000010 sono la
// 2a e la 3a volta, dopo la salita a Castelrovo, Alto; la 1a no): rifiutata con K-ERR-074, niente scritto. Le righe giuste passano. Sabotaggi:
// la discesa non confrontata; la volta della discesa non confrontata.
TEST(Legami, ConfermaConLaDiscesaSbagliata) {
    Parametri p = le::par();
    p.dal = g("2026-09-14");
    std::string e = le::errore(base(), "conferma-legami", p, {"SP-000003: SCH-4000933-1 / PAP-342 / 1 -> PAP-343 / 1 / lunedi"});
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    EXPECT_TRUE(contiene(e, "SCH-4000933-1 PAP-342 / 1 -> PAP-343 / 1 non e' piu' un candidato")) << e;
    EXPECT_TRUE(contiene(e, "Niente e' cambiato.")) << e;
    EXPECT_FALSE(le::passo(base(), "conferma-legami", p, {"SP-000003: SCH-4000933-1 / PAP-342 / 1 -> L-CENTRO / 1 / lunedi"}).m.file.empty());
    // La volta.
    const PacchettoInMemoria m = le::scheda_nuova(base(), "PT-000006", "", "andata", "casa", "L-INFANZIA", "08:00");   // SP-000010
    p.dal = g("2026-09-21");
    e = le::errore(m, "conferma-legami", p, {"SP-000010: SCH-4000914-1 / F-CASTELROVO-ALTO / 1 -> L-INFANZIA / 1 / lunedi"});
    EXPECT_TRUE(contiene(e, "K-ERR-074")) << e;
    EXPECT_TRUE(contiene(e, "SCH-4000914-1 F-CASTELROVO-ALTO / 1 -> L-INFANZIA / 1 non e' piu' un candidato")) << e;
    const PacchettoInMemoria ok =
        le::passo(m, "conferma-legami", p, {"SP-000010: SCH-4000914-1 / F-CASTELROVO-ALTO / 1 -> L-INFANZIA / 2 / lunedi"}).m;
    const JsonDati r = JsonDati::parse(ok.file.at("schede_persona.json")).at("legami")[0].at("storia")[0].at("regole")[0];
    EXPECT_EQ(r.at("scende").at("volta"), 2) << r.dump();
}

// Punto 0 b): K-CTR-243 al ritorno (variante 1): PT-000003 (casa PAP-345, da nessuna scheda) con una scheda persona di ritorno; la 4000940/1
// passa dal centro e poi da PAP-343 (la casa di nessuno). Il testo dice "al ritorno" e l'ordine giusto (il luogo della persona, poi il luogo
// privato); all'andata (SP-000004) la variante 0 con "all'andata". Sabotaggio: sempre la variante 0 (il testo dell'andata al ritorno).
TEST(Legami, ForseLaStessaCasaAlRitorno) {
    PacchettoInMemoria m = con_una_scheda(base(),
                                          "4000940 / 1\t8e3b1d20-28bb-4c5f-9d00-000000000940\tRitorno Pomeriggio\tCentro diurno Il Faro\t14/09/2026\t"
                                          "12/06/2027\tX\tX\tX\tX\tX\t\t\t#1\tX\t\t#170\t6,0\t5,0\tSCOLASTICO\tSempre\tScheda nuova\t\tAA 106 AA\n",
                                          "4000940 / 1\t16:00\tCentro diurno Il Faro\t\t#1\t\t\t5,0\t\n"
                                          "4000940 / 1\t16:25\t\tPAP-343\t\t#1\t6,0\t\t\n");
    m = le::scheda_nuova(m, "PT-000003", "", "ritorno", "L-CENTRO", "casa", "16:00");   // SP-000010
    EXPECT_EQ(codici(m, "SP-000010"), (std::vector<std::string>{"K-CTR-240 v0", "K-CTR-243 v1"}));
    EXPECT_EQ(codici(m, "SP-000004"), (std::vector<std::string>{"K-CTR-240 v0", "K-CTR-243 v0"}));
    const std::vector<std::string> v = problemi(m, {Check::LinkMaybeSameHome});
    ASSERT_EQ(v.size(), 2u) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-243 v1: Scheda persona SP-000010 (persona PT-000003): al ritorno nessuna scheda passa dal luogo della persona e "
                           "poi dalla casa PAP-345, ma la scheda SCH-4000940-1 passa dal luogo della persona e poi dal luogo privato PAP-343 (1a "
                           "volta) in 117 giorni"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-243 v0: Scheda persona SP-000004 (persona PT-000003): all'andata nessuna scheda passa dalla casa PAP-345 e poi "
                           "dal luogo della persona, ma la scheda SCH-4000933-1 passa dal luogo privato PAP-343 (1a volta)"))
        << tutti(v);
    // La casa con il codice della scheda: tutti e due i versi hanno il candidato, niente K-CTR-243.
    Parametri pc = le::par();
    pc.persona = "PT-000003";
    pc.dal = g("2026-09-14");
    const PacchettoInMemoria stessa = le::passo(m, "casa-persona", pc, {"casa: PAP-343"}).m;
    EXPECT_TRUE(problemi(stessa, {Check::LinkMaybeSameHome}).empty()) << tutti(problemi(stessa, {Check::LinkMaybeSameHome}));
    EXPECT_TRUE(contiene(proposta(stessa, "2026-09-14", false, "SP-000010"), "SP-000010: SCH-4000940-1 / L-CENTRO / 1 -> PAP-343 / 1"));
}
