// K-Zero - prove dell'ora della scheda servizio legata diversa dall'orario della ditta (K-037, K-CTR-245). Dati inventati: il pacchetto del
// K-035 (tests/finestre_scheda_prove.hpp: il centro diurno SC-QUERCIA, il centro di terapie SC-TERAPIE, le schede servizio e le schede persona
// di tests/esempi/k035-finestre, sopra la base del K-034). Gli orari della ditta li scrive kzero orario-persona. I comandi girano sul
// pacchetto in memoria (senza cassaforte: "in chiaro"). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "finestre_scheda_prove.hpp"
#include "riservatezza.hpp"

using namespace kzero;
using namespace kzero::api;
namespace fs35 = kzero::prove::finestre_scheda;
namespace le = kzero::prove::legami;

namespace {

Day g(const char* t) { return *day_from_text(t); }
Minutes ore(const char* t) { return *minutes_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// I pacchetti si costruiscono una volta sola (i comandi non li cambiano: ogni passo fa un pacchetto nuovo).
const PacchettoInMemoria& legato() {
    static const PacchettoInMemoria m = fs35::legato();
    return m;
}

Package pacchetto(const PacchettoInMemoria& m) { return le::lettura(m).pacchetto; }
PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}

// L'orario della ditta di una scheda persona dal giorno "dal" (righe di kzero orario-persona, es. "tutti: confermato", "lunedi: 09:10").
PacchettoInMemoria orario(const PacchettoInMemoria& m, const char* scheda, const char* dal, const std::vector<std::string>& righe) {
    Parametri p = le::par();
    p.scheda = scheda;
    p.dal = day_from_text(dal);
    return le::passo(m, "orario-persona", p, righe).m;
}
PacchettoInMemoria confermato(const PacchettoInMemoria& m, const char* scheda, const char* dal = "2026-09-14") {
    return orario(m, scheda, dal, {"tutti: confermato"});
}

// I problemi del pacchetto di quei controlli, raggruppati per giorni, con il messaggio (visibilita' piena).
std::vector<std::string> problemi(const PacchettoInMemoria& m, std::initializer_list<Check> solo) {
    const Lettura l = le::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto)))
        if (std::find(solo.begin(), solo.end(), p.check) != solo.end())
            out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + " " + p.where.file + " " + p.where.pointer +
                          ": " + pr.messaggio(p));
    return out;
}
const std::initializer_list<Check> kOra = {Check::LinkTimeDifferent};
const std::initializer_list<Check> kFinestre = {Check::WindowOutsideHard, Check::WindowCompanyOutsideRule};
// Solo quelli di una scheda persona.
std::vector<std::string> della(const std::vector<std::string>& v, const std::string& scheda) {
    std::vector<std::string> out;
    for (const std::string& x : v)
        if (contiene(x, "Scheda persona " + scheda + ":") || contiene(x, "Scheda persona " + scheda + " ")) out.push_back(x);
    return out;
}
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}

// L'esito "ora" del nucleo per una scheda persona in un giorno (kzero::link_time_outcome sull'esito di kzero::link_window_on: la regola sola).
LinkWindow finestra(const Package& p, const char* scheda, const char* d) {
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    for (const PersonCard& c : p.person_cards)
        if (c.code == scheda) return link_window_on(p, idx, c, person_link_day(p, idx, cal, c, g(d)), g(d));
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}
LinkTimeOutcome esito(const Package& p, const char* scheda, const char* d) { return link_time_outcome(finestra(p, scheda, d)); }

}  // namespace

// --- La regola sola -------------------------------------------------------------------------------------------------------------------

// link_time_outcome legge soltanto l'esito (per da completare, luogo diverso e ritorno con l'orario fisso), le due ore e se l'orario e' della
// ditta, nell'ordine di DECISIONI.md (K-037): da completare, luogo diverso, orario provvisorio (D3 dell'arbitro: prima di "uguale"), uguale,
// ritorno con l'orario fisso, diversa. Ogni esito del K-035 che dipende dalle deroghe, dal bordo duro o dalla regola da' "diversa" con le ore
// diverse e "uguale" con le ore uguali. Sabotaggi: "uguale" prima di "provvisorio"; un esito delle deroghe che decide; la tolleranza di un minuto.
TEST(OraDiversa, LaRegolaSoloDalleDueOre) {
    const auto w = [](LinkWindowOutcome o, std::optional<Minutes> scheda, std::optional<Minutes> persona, bool ditta) {
        LinkWindow x;
        x.outcome = o;
        x.card_time = scheda;
        x.person_time = persona;
        x.company_time = ditta;
        return link_time_outcome(x);
    };
    const Minutes h905 = ore("09:05"), h900 = ore("09:00"), h904 = ore("09:04");
    EXPECT_EQ(w(LinkWindowOutcome::None, h905, h900, true), LinkTimeOutcome::None);
    EXPECT_EQ(w(LinkWindowOutcome::ToComplete, std::nullopt, h900, true), LinkTimeOutcome::ToComplete);
    EXPECT_EQ(w(LinkWindowOutcome::OtherPlace, h900, h900, true), LinkTimeOutcome::OtherPlace);     // prima di "uguale"
    EXPECT_EQ(w(LinkWindowOutcome::OtherPlace, h905, h900, false), LinkTimeOutcome::OtherPlace);    // prima di "provvisorio"
    EXPECT_EQ(w(LinkWindowOutcome::Same, h900, h900, false), LinkTimeOutcome::Provisional);         // D3: provvisorio prima di uguale
    EXPECT_EQ(w(LinkWindowOutcome::Inside, h905, h900, false), LinkTimeOutcome::Provisional);
    EXPECT_EQ(w(LinkWindowOutcome::Same, h900, h900, true), LinkTimeOutcome::Same);
    EXPECT_EQ(w(LinkWindowOutcome::FixedReturn, h905, h900, true), LinkTimeOutcome::FixedReturn);
    EXPECT_EQ(w(LinkWindowOutcome::FixedReturn, h905, h900, false), LinkTimeOutcome::Provisional);
    for (const LinkWindowOutcome o : {LinkWindowOutcome::Uncheckable, LinkWindowOutcome::OutsideHard, LinkWindowOutcome::Inside,
                                      LinkWindowOutcome::Derogated, LinkWindowOutcome::OutsideRule}) {
        EXPECT_EQ(w(o, h905, h900, true), LinkTimeOutcome::Different) << static_cast<int>(o);
        EXPECT_EQ(w(o, h905, h904, true), LinkTimeOutcome::Different) << static_cast<int>(o);   // un minuto: nessuna tolleranza
        EXPECT_EQ(w(o, h905, h905, true), LinkTimeOutcome::Same) << static_cast<int>(o);
    }
    // La scheda e il passaggio da cui viene l'ora (K-039: kzero::link_time_card, una sola strada): all'andata dove la persona scende, al
    // ritorno dove sale (la scheda B della catena: tests/test_catena.cpp, Catena.LaSchedaDellOra).
    const Package p = pacchetto(legato());
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    const auto scheda_dell_ora = [&](const char* scheda) {
        for (const PersonCard& c : p.person_cards)
            if (c.code == scheda) return link_time_card(person_link_day(p, idx, cal, c, g("2026-09-14")));
        return std::optional<LinkTimeCard>();
    };
    const std::optional<LinkTimeCard> a = scheda_dell_ora("SP-000010");   // andata: SCH-4000951-1 da PAP-361 a L-QUERCIA
    ASSERT_TRUE(a.has_value());
    EXPECT_EQ(a->card->code, "SCH-4000951-1");
    EXPECT_EQ(a->passage.place, "L-QUERCIA");
    EXPECT_EQ(a->passage.occurrence, 1);
    EXPECT_EQ(a->card_version->card.stops[a->row].place, "L-QUERCIA");
    EXPECT_FALSE(a->part_b);
    const std::optional<LinkTimeCard> r = scheda_dell_ora("SP-000011");   // ritorno: SCH-4000955-1 da L-QUERCIA a PAP-361
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(r->passage.place, "L-QUERCIA");
    EXPECT_EQ(r->card_version->card.stops[r->row].place, "L-QUERCIA");
}

// --- L'avviso -------------------------------------------------------------------------------------------------------------------------

// L'orario provvisorio del committente non si confronta: SP-000010 (09:00 provvisorio, la scheda 09:05) senza avviso; SP-000016 (08:50
// provvisorio, la scheda 08:50) "provvisorio", non "uguale". Confermato dalla ditta (09:00) l'avviso c'e', all'andata (variante 0), con il
// testo intero. Sabotaggio: l'avviso con l'orario provvisorio.
TEST(OraDiversa, ConLOrarioProvvisorioNessunAvviso) {
    const Package p = pacchetto(legato());
    EXPECT_EQ(esito(p, "SP-000010", "2026-09-14"), LinkTimeOutcome::Provisional);
    EXPECT_EQ(esito(p, "SP-000016", "2026-09-14"), LinkTimeOutcome::Provisional);
    EXPECT_TRUE(problemi(legato(), kOra).empty()) << tutti(problemi(legato(), kOra));
    const PacchettoInMemoria c = confermato(legato(), "SP-000010");
    EXPECT_EQ(esito(pacchetto(c), "SP-000010", "2026-09-14"), LinkTimeOutcome::Different);
    const std::vector<std::string> v = problemi(c, kOra);
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_EQ(v[0],
              "K-CTR-245 v0 schede_persona.json /legami/0/storia/0/regole/0: Scheda persona SP-000010: 105 viaggi all'andata con l'ora della "
              "scheda servizio SCH-4000951-1 del legame diversa dall'orario della ditta (il primo il 2026-09-14; giorni: lunedi, mercoledi, "
              "giovedi): al passaggio L-QUERCIA (1a volta), dove la persona scende, la scheda dice 09:05, l'orario della ditta e' 09:00. "
              "Scegliere l'orario della ditta (kzero orario-persona), chiedere un'altra ora al committente, legare un'altra scheda (kzero "
              "proponi-legami) o, se va bene cosi', dare il visto sull'ora (kzero orario-visto: vale fino al primo cambio).");
}

// L'orario cambiato dalla ditta e' della ditta come quello confermato: SP-000010 cambiato alle 09:10 (la scheda 09:05) da' l'avviso; un minuto
// basta (09:04). SP-000015 cambiato alle 09:20 come la scheda: "uguale", nessun avviso. Sabotaggi: nessun avviso con l'orario cambiato; un
// minuto di differenza ignorato.
TEST(OraDiversa, OrarioCambiatoEUnMinuto) {
    const PacchettoInMemoria c = orario(legato(), "SP-000010", "2026-09-14", {"tutti: 09:10"});
    const LinkWindow w = finestra(pacchetto(c), "SP-000010", "2026-09-14");
    EXPECT_TRUE(w.company_time);
    EXPECT_EQ(link_time_outcome(w), LinkTimeOutcome::Different);
    std::vector<std::string> v = problemi(c, kOra);
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "la scheda dice 09:05, l'orario della ditta e' 09:10.")) << v[0];
    const PacchettoInMemoria u = orario(legato(), "SP-000010", "2026-09-14", {"tutti: 09:04"});
    v = problemi(u, kOra);
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "la scheda dice 09:05, l'orario della ditta e' 09:04.")) << v[0];
    EXPECT_EQ(esito(pacchetto(legato()), "SP-000015", "2026-09-14"), LinkTimeOutcome::Same);
    EXPECT_TRUE(della(problemi(legato(), kOra), "SP-000015").empty());
}

// Al ritorno (variante 1) l'ora e' quella della riga dove la persona sale: SP-000011 confermato alle 16:15, la 4000955 parte dal centro alle
// 16:00. Sabotaggio: al ritorno la riga dove la persona scende (le 16:25 a PAP-361).
TEST(OraDiversa, AlRitornoLaRigaDoveLaPersonaSale) {
    const PacchettoInMemoria c = confermato(legato(), "SP-000011");
    const std::vector<std::string> v = problemi(c, kOra);
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_EQ(v[0],
              "K-CTR-245 v1 schede_persona.json /legami/1/storia/0/regole/0: Scheda persona SP-000011: 105 viaggi al ritorno con l'ora della "
              "scheda servizio SCH-4000955-1 del legame diversa dall'orario della ditta (il primo il 2026-09-14; giorni: lunedi, mercoledi, "
              "giovedi): al passaggio L-QUERCIA (1a volta), dove la persona sale, la scheda dice 16:00, l'orario della ditta e' 16:15. "
              "Scegliere l'orario della ditta (kzero orario-persona), chiedere un'altra ora al committente, legare un'altra scheda (kzero "
              "proponi-legami) o, se va bene cosi', dare il visto sull'ora (kzero orario-visto: vale fino al primo cambio).");
}

// Un avviso per coppia di ore (D4 dell'arbitro): SP-000010 alle 09:10 dal 2026-09-14 e alle 09:15 dal 2027-01-11 (stessa scheda servizio,
// stesso passaggio): due avvisi, ognuno con i suoi viaggi (43 e 62: i 105 del periodo). Sabotaggio: un avviso solo per scheda servizio (le ore del primo giorno).
TEST(OraDiversa, UnAvvisoPerCoppiaDiOre) {
    PacchettoInMemoria c = orario(legato(), "SP-000010", "2026-09-14", {"tutti: 09:10"});
    c = orario(c, "SP-000010", "2027-01-11", {"tutti: 09:15"});
    const std::vector<std::string> v = problemi(c, kOra);
    ASSERT_EQ(v.size(), 2u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "l'orario della ditta e' 09:10.") && contiene(v[0], ": 43 viaggi")) << tutti(v);
    EXPECT_TRUE(contiene(v[1], "l'orario della ditta e' 09:15.") && contiene(v[1], ": 62 viaggi") && contiene(v[1], "il primo il 2027-01-11"))
        << tutti(v);
}

// Un'ora prima dell'apertura (SP-000012, la 4000952 arriva alle 08:50; confermato alle 09:00) e una dopo la chiusura (SP-000013, la 4000956
// parte alle 16:45; confermato alle 16:15): K-CTR-245 e K-CTR-219 variante 2 insieme, nessuno spegne l'altro. Sabotaggio: K-CTR-245 taciuto
// quando c'e' gia' K-CTR-219.
TEST(OraDiversa, PrimaDellAperturaConKCTR219) {
    const PacchettoInMemoria c = confermato(confermato(legato(), "SP-000012"), "SP-000013");
    for (const char* s : {"SP-000012", "SP-000013"}) {
        const std::vector<std::string> o = della(problemi(c, kOra), s), f = della(problemi(c, kFinestre), s);
        ASSERT_EQ(o.size(), 1u) << s << "\n" << tutti(o);
        EXPECT_TRUE(contiene(o[0], ": 105 viaggi")) << o[0];
        ASSERT_EQ(f.size(), 1u) << s << "\n" << tutti(f);
        EXPECT_TRUE(contiene(f[0], "K-CTR-219 v2 ") && contiene(f[0], ": 105 viaggi")) << f[0];
    }
    EXPECT_TRUE(contiene(della(problemi(c, kOra), "SP-000012")[0], "la scheda dice 08:50, l'orario della ditta e' 09:00."));
    EXPECT_TRUE(contiene(della(problemi(c, kOra), "SP-000013")[0], "K-CTR-245 v1 "));
}

// L'avviso non cambia con una deroga: SP-000014 (la 4000953 alle 09:40, confermato alle 09:00), con e senza la deroga dal 2026-10-05 al
// 2026-11-30 che copre le 09:40: lo stesso K-CTR-245 (105 viaggi, un avviso solo), mentre K-CTR-220 cambia. Sabotaggio: K-CTR-245 che cambia con
// una deroga (taciuto nei giorni coperti).
TEST(OraDiversa, LaDerogaNonCambiaLAvviso) {
    const PacchettoInMemoria senza = confermato(legato(), "SP-000014");
    const PacchettoInMemoria con = fs35::derogato(senza);
    EXPECT_EQ(finestra(pacchetto(con), "SP-000014", "2026-10-05").outcome, LinkWindowOutcome::Derogated);
    EXPECT_EQ(esito(pacchetto(con), "SP-000014", "2026-10-05"), LinkTimeOutcome::Different);
    const std::vector<std::string> a = problemi(senza, kOra), b = problemi(con, kOra);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_TRUE(contiene(a[0], ": 105 viaggi")) << a[0];
    EXPECT_EQ(a, b);
    EXPECT_NE(problemi(senza, kFinestre), problemi(con, kFinestre));
}

// --- Non controllabile -------------------------------------------------------------------------------------------------------------------

// Non controllabile e senza avviso, con l'orario della ditta: il legame da completare (SP-000005 del K-034 fino al trasbordo di Croce di
// Pradello, con l'orario della ditta 09:00: l'ora al centro non e' sulla scheda), la riga in un altro luogo (l'arrivo di SP-000016 scritto come testo: il luogo non e'
// riconosciuto; le 08:50 della scheda sono anche l'orario della ditta, ma non sono l'ora al centro), il ritorno a orario fisso (SP-000017: la
// 4000957 arriva alle 10:50, la seduta finisce alle 11:00). Sabotaggi: il legame da completare controllato; il ritorno a orario fisso
// controllato; "uguale" prima di "luogo diverso".
TEST(OraDiversa, NonControllabileSenzaAvviso) {
    PacchettoInMemoria t = le::lega(legato(), "SP-000005", "2026-09-14", {"regola: SCH-4000934-1 / PAP-346 -> L-TRASB-CROCE"});
    t = orario(t, "SP-000005", "2026-09-14", {"tutti: 09:00"});
    const LinkWindow wt = finestra(pacchetto(t), "SP-000005", "2026-09-14");
    EXPECT_TRUE(wt.company_time);
    EXPECT_EQ(link_time_outcome(wt), LinkTimeOutcome::ToComplete);
    EXPECT_TRUE(della(problemi(t, kOra), "SP-000005").empty()) << tutti(problemi(t, kOra));
    PacchettoInMemoria d = cambia(legato(), "schede_persona.json", [](JsonDati& x) {
        for (JsonDati& s : x.at("schede"))
            if (s.at("codice") == "SP-000016") s["versioni"][0]["scheda"]["arrivo"] = JsonDati{{"tipo", "testo"}, {"testo", "Laboratorio (inventato)"}};
    });
    d = confermato(d, "SP-000016");
    const LinkWindow wd = finestra(pacchetto(d), "SP-000016", "2026-09-14");
    EXPECT_TRUE(wd.company_time);
    EXPECT_EQ(link_time_outcome(wd), LinkTimeOutcome::OtherPlace);
    EXPECT_TRUE(della(problemi(d, kOra), "SP-000016").empty()) << tutti(problemi(d, kOra));
    const PacchettoInMemoria r = confermato(legato(), "SP-000017");
    const LinkWindow wr = finestra(pacchetto(r), "SP-000017", "2026-09-14");
    EXPECT_TRUE(wr.company_time);
    EXPECT_EQ(link_time_outcome(wr), LinkTimeOutcome::FixedReturn);
    EXPECT_TRUE(problemi(r, kOra).empty()) << tutti(problemi(r, kOra));
}

// Nei casi di K-CTR-225 (la finestra non si controlla: il SC-QUERCIA senza l'orario del giovedi') le due ore si confrontano lo stesso:
// SP-000012 confermato alle 09:00 (la scheda 08:50) ha K-CTR-245 su tutti i 105 viaggi, K-CTR-219 variante 2 solo sui 69 del lunedi' e del
// mercoledi'. Sabotaggio: un caso di K-CTR-225 non confrontato.
TEST(OraDiversa, ConLaFinestraNonControllabileSiConfronta) {
    PacchettoInMemoria q = confermato(legato(), "SP-000012");
    q = cambia(q, "scuole.json", [](JsonDati& x) {
        for (JsonDati& s : x.at("scuole"))
            if (s.at("codice") == "SC-QUERCIA") s["orari"][0]["giorni"] = JsonDati::array({"lunedi", "martedi", "mercoledi", "venerdi"});
    });
    EXPECT_EQ(finestra(pacchetto(q), "SP-000012", "2026-09-17").outcome, LinkWindowOutcome::Uncheckable);
    EXPECT_EQ(esito(pacchetto(q), "SP-000012", "2026-09-17"), LinkTimeOutcome::Different);
    const std::vector<std::string> o = della(problemi(q, kOra), "SP-000012"), f = della(problemi(q, kFinestre), "SP-000012");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], ": 105 viaggi") && contiene(o[0], "giorni: lunedi, mercoledi, giovedi)")) << o[0];
    ASSERT_EQ(f.size(), 1u) << tutti(f);
    EXPECT_TRUE(contiene(f[0], ": 69 viaggi")) << f[0];
}

// --- I giorni -----------------------------------------------------------------------------------------------------------------------------

// Solo i giorni in cui il legame conta: mai quelli in cui la scheda servizio non gira (Natale e le feste: 105 viaggi, non 117), mai quelli
// fatti da un'altra ditta (dal 2027-01-11 il lunedi' di SP-000012 e' di un'altra ditta: 105 - 20 = 85); si' quelli in cui chi fa il viaggio e'
// da decidere (il mercoledi' dal 2027-01-11). Sabotaggi: un giorno in cui il legame non vale controllato; i giorni da decidere saltati.
TEST(OraDiversa, SoloNeiGiorniInCuiIlLegameConta) {
    Parametri p = le::par();
    p.scheda = "SP-000012";
    p.dal = g("2027-01-11");
    PacchettoInMemoria m = le::passo(legato(), "chi-fa-viaggio", p, {"lunedi: altra Autolinee Esterne (inventata)", "mercoledi: da decidere"}).m;
    m = confermato(m, "SP-000012");
    const Package pk = pacchetto(m);
    EXPECT_EQ(esito(pk, "SP-000012", "2027-01-11"), LinkTimeOutcome::None);        // un'altra ditta
    EXPECT_EQ(esito(pk, "SP-000012", "2027-01-13"), LinkTimeOutcome::Different);   // da decidere: contato
    EXPECT_EQ(esito(pk, "SP-000012", "2026-12-23"), LinkTimeOutcome::None);        // la scheda servizio non gira
    const std::vector<std::string> v = della(problemi(m, kOra), "SP-000012");
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], ": 85 viaggi")) << v[0];
}

// Due legami validi lo stesso giorno per la stessa persona (due schede persona di PT-000008 all'andata: K-CTR-244): ognuna si confronta con la
// sua ora (le 08:50 della 4000952 per SP-000012, le 09:40 della 4000958 per SP-000018, tutte e due confermate alle 09:00). Sabotaggio: una
// scheda persona sola controllata per persona e giorno.
TEST(OraDiversa, DueSchedePersonaLegateLoStessoGiorno) {
    namespace sk = kzero::prove::schede;
    sk::Fogli f = fs35::fogli_k035();
    f.schede.resize(1);
    f.fermate.resize(1);
    for (const auto& x : sk::righe_tsv("4000958 / 1\t8e3b1d20-28bb-4c5f-9d00-000000000958\tAndata Mattino\tCentro diurno La Quercia\t14/09/2026\t"
                                       "12/06/2027\tX\tX\tX\tX\tX\t\t\t#1\tX\t\t#170\t7,0\t4,0\tSCOLASTICO\tSempre\tScheda nuova\t\tAA 106 AA\n"))
        f.schede.push_back(x);
    for (const auto& x : sk::righe_tsv("4000958 / 1\t09:15\t\tPAP-362\t#1\t\t\t4,0\t\n4000958 / 1\t09:40\tCentro diurno La Quercia\t\t\t#1\t7,0\t\t\n"))
        f.fermate.push_back(x);
    PacchettoInMemoria m = kzero::prove::posti::con_tutte_le_schede(legato(), f, "2026-09-10");
    m = le::scheda_nuova(m, "PT-000008", "", "andata", "casa", "L-QUERCIA", "09:00");   // SP-000018
    m = le::lega(m, "SP-000018", "2026-09-14", {"regola: SCH-4000958-1 / PAP-362 -> L-QUERCIA"});
    m = confermato(confermato(m, "SP-000012"), "SP-000018");
    ASSERT_EQ(problemi(m, {Check::LinkTwoLinks}).size(), 1u);
    const std::vector<std::string> v = problemi(m, kOra);
    const std::vector<std::string> a = della(v, "SP-000012"), b = della(v, "SP-000018");
    ASSERT_EQ(a.size(), 1u) << tutti(v);
    ASSERT_EQ(b.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(a[0], "la scheda dice 08:50") && contiene(a[0], "105 viaggi")) << a[0];
    EXPECT_TRUE(contiene(b[0], "la scheda dice 09:40") && contiene(b[0], "105 viaggi") && contiene(b[0], "SCH-4000958-1")) << b[0];
}
