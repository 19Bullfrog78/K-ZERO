// K-Zero - prove del visto sull'ora (K-037, punto 2: kzero orario-visto). Il visto dice che una persona ha guardato la differenza tra l'ora
// della scheda servizio del legame e l'orario della ditta (K-CTR-245) per un giorno della settimana, e va bene cosi': spegne soltanto
// K-CTR-245, finisce al primo cambio e non rivive. Dati inventati: il pacchetto del K-035 (tests/finestre_scheda_prove.hpp), in memoria e
// senza cassaforte ("in chiaro"); la cassaforte nelle prove Unione.VistiNellaCassaforte e nelle prove sul programma (prepara_k037.cmake).
// Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <set>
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
namespace sk = kzero::prove::schede;
namespace pe = kzero::prove::persone;

namespace {

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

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

PacchettoInMemoria orario(const PacchettoInMemoria& m, const char* scheda, const char* dal, const std::vector<std::string>& righe) {
    Parametri p = le::par();
    p.scheda = scheda;
    p.dal = day_from_text(dal);
    return le::passo(m, "orario-persona", p, righe).m;
}
PacchettoInMemoria confermato(const PacchettoInMemoria& m, const char* scheda, const char* dal = "2026-09-14") {
    return orario(m, scheda, dal, {"tutti: confermato"});
}
// SP-000010 confermato alle 09:00 (la 4000951 arriva alle 09:05): K-CTR-245 all'andata, 105 viaggi (lunedi', mercoledi' e giovedi').
const PacchettoInMemoria& diversa() {
    static const PacchettoInMemoria m = confermato(legato(), "SP-000010");
    return m;
}

const char* kMotivo = "motivo: la famiglia preferisce arrivare cinque minuti dopo (inventato)";
Parametri par_visto(const char* scheda, const char* giorno, const char* dal, bool togli = false) {
    Parametri p = le::par();
    p.scheda = scheda;
    p.giorno = giorno;
    p.dal = day_from_text(dal);
    p.togli = togli;
    return p;
}
pe::Passo passo_visto(const PacchettoInMemoria& m, const char* scheda, const char* giorno, const char* dal,
                               const std::vector<std::string>& righe = {kMotivo}) {
    return le::passo(m, "orario-visto", par_visto(scheda, giorno, dal), righe);
}
PacchettoInMemoria visto(const PacchettoInMemoria& m, const char* scheda, const char* giorno, const char* dal) {
    return passo_visto(m, scheda, giorno, dal).m;
}
PacchettoInMemoria togli(const PacchettoInMemoria& m, const char* scheda, const char* giorno, const char* dal) {
    return le::passo(m, "orario-visto", par_visto(scheda, giorno, dal, true)).m;
}
std::string errore_visto(const PacchettoInMemoria& m, const char* scheda, const char* giorno, const char* dal,
                         const std::vector<std::string>& righe = {kMotivo}, bool togliere = false) {
    return le::errore(m, "orario-visto", par_visto(scheda, giorno, dal, togliere), righe);
}

// I problemi del pacchetto di quei controlli, raggruppati per giorni, con il messaggio (visibilita' piena).
std::vector<std::string> problemi(const PacchettoInMemoria& m, std::initializer_list<Check> solo, const std::string& scheda = std::string()) {
    const Lettura l = le::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto))) {
        if (std::find(solo.begin(), solo.end(), p.check) == solo.end()) continue;
        const std::string t = definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + " " + p.where.file + " " + p.where.pointer +
                              ": " + pr.messaggio(p);
        if (scheda.empty() || contiene(t, scheda + ":") || contiene(t, scheda + " ")) out.push_back(t);
    }
    return out;
}
const std::initializer_list<Check> kOra = {Check::LinkTimeDifferent};
const std::initializer_list<Check> kFinestre = {Check::WindowOutsideHard, Check::WindowCompanyOutsideRule};
const std::initializer_list<Check> k214 = {Check::PersonCardsInvalid};
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}

// Quanti problemi di "o" contengono tutti i testi "x" (l'ordine dei problemi non conta).
std::size_t con(const std::vector<std::string>& o, std::initializer_list<const char*> x) {
    return static_cast<std::size_t>(std::count_if(o.begin(), o.end(), [&](const std::string& t) {
        return std::all_of(x.begin(), x.end(), [&](const char* y) { return contiene(t, y); });
    }));
}

// Gli stati dei visti della scheda persona (nucleo: time_seen_states, la regola sola).
std::vector<TimeSeenState> stati(const Package& p, const char* scheda) {
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    for (const PersonCard& c : p.person_cards)
        if (c.code == scheda) return time_seen_states(p, idx, cal, c);
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}
// Lo stato in una riga: "lunedi 2026-09-14: vale", "finito 2026-11-02 (uguale)", "chiuso 2026-11-02", "scheda tolta".
std::string stato(const Package& p, const char* scheda, std::size_t i = 0) {
    // Gli stati puntano dentro il pacchetto: si leggono qui, con il pacchetto vivo.
    const std::vector<TimeSeenState> v = stati(p, scheda);
    if (i >= v.size()) return "(nessun visto)";
    const TimeSeenState& x = v[i];
    std::string t = std::string(person_weekday_name(x.seen->day)) + " " + text_from_day(x.seen->from) + ": ";
    if (x.end == TimeSeenEnd::CardGone) return t + "scheda tolta";
    if (x.end_day) return t + "finito " + text_from_day(*x.end_day) + " (esito " + std::to_string(static_cast<int>(x.end_outcome)) + ")";
    if (x.closed_from) return t + "chiuso " + text_from_day(*x.closed_from);
    return t + "vale";
}
std::string esito_n(LinkTimeOutcome o) { return "(esito " + std::to_string(static_cast<int>(o)) + ")"; }

// Una lettura nuova del file del committente "f" (le schede del K-035, cambiate dalla prova), presa in carico il giorno "presa": le schede "nr"
// (cambiate o nuove) valgono dal giorno "dal", le altre sono uguali.
PacchettoInMemoria rileggi(const PacchettoInMemoria& m, const sk::Fogli& f, const char* presa, const char* dal,
                           const std::vector<std::string>& nr = {"4000951 / 1"}) {
    const Lettura l = le::lettura(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{sk::tabella(f.schede), sk::tabella(f.fermate), sk::tabella(f.date), {}}, *pr, idx, false);
    for (const CardRead& c : r.cards)
        if (c.fault) throw std::logic_error("scheda di prova che non si legge: " + c.nr + " (variante " + std::to_string(static_cast<int>(*c.fault)) + ")");
    DateChoices scelte;
    for (const std::string& x : nr) scelte.by_nr[card_nr_key(x, *pr)] = DateChoice{DateChoice::Kind::Date, *day_from_text(dal)};
    const CardsMerge x = merge_cards(l.pacchetto, *pr, "CT-SCU", *day_from_text(presa), "schede di dopo (prova)", scelte, r);
    namespace sc = kzero::api::schede;
    return kzero::prove::ditta::da_lettura(
        sc::con_conti(sc::con_documenti(l, sc::documenti_dopo(l, x.cards, l.pacchetto.removed_cards, x.added, x.removed, x.cuts, x.new_homes))));
}

// Una versione nuova della 4000951 del committente con l'arrivo a La Quercia all'ora "ora", che vale dal giorno "dal" (presa in carico
// "presa"): il passaggio resta lo stesso (L-QUERCIA, 1a volta), cambia l'ora della scheda.
PacchettoInMemoria scheda_alle(const PacchettoInMemoria& m, const char* ora, const char* presa, const char* dal) {
    sk::Fogli f = fs35::fogli_k035();
    for (auto& x : f.fermate)
        if (x.at(0) == "4000951 / 1" && x.at(1) == "09:05") x.at(1) = ora;
    return rileggi(m, f, presa, dal);
}

// Le righe della 4000951 nei fogli "f" sostituite: la riga della scheda cambiata da "scheda" e le fermate "fermate" (al posto delle sue).
void cambia_4000951(sk::Fogli& f, const std::function<void(std::vector<std::string>&)>& scheda, const std::vector<std::vector<std::string>>& fermate) {
    for (auto& x : f.schede)
        if (x.at(0) == "4000951 / 1") scheda(x);
    sk::Righe altre;
    for (const auto& x : f.fermate)
        if (x.at(0) != "4000951 / 1") altre.push_back(x);
    for (const auto& x : fermate) altre.push_back(x);
    f.fermate = altre;
}

// L'elenco visti_ora della scheda persona nel file (vuoto se non c'e').
JsonDati visti_nel_file(const PacchettoInMemoria& m, const char* scheda) {
    const JsonDati d = JsonDati::parse(m.file.at("schede_persona.json"));
    for (const JsonDati& c : d.at("schede"))
        if (c.at("codice") == scheda) return c.contains("visti_ora") ? c.at("visti_ora") : JsonDati::array();
    return JsonDati::array();
}
// Cambia a mano l'elenco visti_ora della scheda persona nel file (un file scritto a mano: le varianti 16 e 17 di K-CTR-214).
PacchettoInMemoria visti_a_mano(const PacchettoInMemoria& m, const char* scheda, const std::function<void(JsonDati&)>& f) {
    return cambia(m, "schede_persona.json", [&](JsonDati& d) {
        for (JsonDati& c : d.at("schede"))
            if (c.at("codice") == scheda) f(c.at("visti_ora"));
    });
}

std::string legami(const PacchettoInMemoria& m, const char* scheda, Visibilita v, bool json = false) {
    return le::leggi(m, "legami-persona", [&](Parametri& p) { p.scheda = scheda; }, v, json);
}

}  // namespace

// --- Il visto spegne soltanto K-CTR-245, nel suo giorno della settimana --------------------------------------------------------------

// Il visto del lunedi' di SP-000010 spegne K-CTR-245 il lunedi' soltanto: restano il mercoledi' e il giovedi' (un avviso, i giorni senza il
// lunedi'). Le ore vengono dal primo giorno valido (il 2026-09-14): la 4000951 dice 09:05, la ditta 09:00, al passaggio L-QUERCIA (1a volta).
// Sabotaggi: il visto di un altro giorno della settimana che spegne questo; il visto che spegne tutta la scheda persona.
TEST(VistoOra, SpegneSoloIlSuoGiorno) {
    const pe::Passo x = passo_visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    const JsonDati v = visti_nel_file(x.m, "SP-000010");
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].at("giorno"), "lunedi");
    EXPECT_EQ(v[0].at("dal"), "2026-09-14");
    EXPECT_EQ(v[0].at("luogo"), "L-QUERCIA");
    EXPECT_EQ(v[0].at("volta"), 1);
    EXPECT_EQ(v[0].at("ora_scheda"), "09:05");
    EXPECT_EQ(v[0].at("orario_ditta"), "09:00");
    EXPECT_EQ(v[0].at("motivo"), "la famiglia preferisce arrivare cinque minuti dopo (inventato)");
    EXPECT_FALSE(v[0].contains("versione"));   // nella chiave niente versione della scheda servizio
    EXPECT_TRUE(contiene(x.uscita, "Visto sull'ora scritto per la scheda persona SP-000010, lunedi dal 2026-09-14")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "(dal primo giorno valido, il 2026-09-14)")) << x.uscita;
    std::vector<std::string> o = problemi(x.m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: mercoledi, giovedi)")) << o[0];
    EXPECT_TRUE(contiene(o[0], "il primo il 2026-09-16")) << o[0];
    // Il visto del mercoledi' spegne il mercoledi': resta il giovedi'.
    const PacchettoInMemoria m2 = visto(x.m, "SP-000010", "mercoledi", "2026-09-14");
    o = problemi(m2, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: giovedi)")) << o[0];
    EXPECT_EQ(stato(pacchetto(m2), "SP-000010", 0), "lunedi 2026-09-14: vale");
    EXPECT_EQ(stato(pacchetto(m2), "SP-000010", 1), "mercoledi 2026-09-14: vale");
}

// Il visto spegne soltanto K-CTR-245: con un'ora prima dell'apertura (SP-000012, la 4000952 alle 08:50, confermato alle 09:00) K-CTR-219
// variante 2 resta, e il comando lo dice; con un'ora fuori dalla regola (SP-000014, la 4000953 alle 09:40) K-CTR-220 resta, prima (variante
// 2) e dopo la deroga (variante 3). Sabotaggio: il visto che spegne 219 o 220.
TEST(VistoOra, SpegneSoltanto245) {
    PacchettoInMemoria m = confermato(legato(), "SP-000012");
    const std::vector<std::string> prima = problemi(m, kFinestre, "SP-000012");
    ASSERT_EQ(prima.size(), 1u) << tutti(prima);
    for (const char* giorno : {"lunedi", "mercoledi", "giovedi"}) {
        const pe::Passo x = passo_visto(m, "SP-000012", giorno, "2026-09-14");
        EXPECT_TRUE(contiene(x.uscita, "L'ora della scheda e' fuori dall'orario del centro: l'avviso K-CTR-219 resta")) << x.uscita;
        m = x.m;
    }
    EXPECT_TRUE(problemi(m, kOra, "SP-000012").empty()) << tutti(problemi(m, kOra, "SP-000012"));
    EXPECT_EQ(problemi(m, kFinestre, "SP-000012"), prima);
    // 220: senza deroga (variante 2) e con la deroga finita (variante 3).
    for (const bool con_deroga : {false, true}) {
        PacchettoInMemoria d = confermato(con_deroga ? fs35::derogato(legato()) : legato(), "SP-000014");
        const std::vector<std::string> f = problemi(d, kFinestre, "SP-000014");
        ASSERT_FALSE(f.empty());
        for (const char* giorno : {"lunedi", "mercoledi", "giovedi"}) {
            const pe::Passo x = passo_visto(d, "SP-000014", giorno, "2026-09-14");
            EXPECT_FALSE(contiene(x.uscita, "K-CTR-219 resta")) << x.uscita;
            d = x.m;
        }
        EXPECT_TRUE(problemi(d, kOra, "SP-000014").empty());
        EXPECT_EQ(problemi(d, kFinestre, "SP-000014"), f) << con_deroga;
    }
}

// --- Finisce al primo cambio e non rivive --------------------------------------------------------------------------------------------

// La scheda passa alle 09:10 dal 2026-11-02 (una versione nuova della 4000951): il visto del lunedi' finisce il 2026-11-02 (primo cambio:
// l'ora diversa con altri valori) e l'avviso torna, con la coppia 09:10/09:00, dal 2026-11-02. La scheda torna alle 09:05 dal 2027-01-11: il
// visto resta finito (non rivive), l'avviso con la coppia 09:05/09:00 torna anche il lunedi'. Sabotaggi: il visto che vale ancora dopo il
// primo cambio; il visto che rivive quando i valori tornano.
TEST(VistoOra, FinisceAlPrimoCambioENonRivive) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    m = scheda_alle(m, "09:10", "2026-10-30", "2026-11-02");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "la scheda dice 09:05") && contiene(o[0], "giorni: mercoledi, giovedi)") && contiene(o[0], "il primo il 2026-09-16"))
        << tutti(o);
    EXPECT_TRUE(contiene(o[1], "la scheda dice 09:10") && contiene(o[1], "giorni: lunedi, mercoledi, giovedi)") &&
                contiene(o[1], "il primo il 2026-11-02"))
        << tutti(o);
    m = scheda_alle(m, "09:05", "2027-01-08", "2027-01-11");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    // La coppia 09:05/09:00 conta di nuovo il lunedi' dal 2027-01-11 (il visto non rivive).
    EXPECT_TRUE(contiene(o[0], "la scheda dice 09:05") && contiene(o[0], "giorni: lunedi, mercoledi, giovedi)")) << tutti(o);
}

// L'orario tornato provvisorio e' un cambio: il visto finisce il primo lunedi' provvisorio (2026-10-05) e non torna con la conferma di nuovo
// (dal 2026-10-19). Sabotaggio: un giorno con l'orario tornato provvisorio saltato.
TEST(VistoOra, LOrarioTornatoProvvisorioLoFinisce) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    m = orario(m, "SP-000010", "2026-10-05", {"tutti: provvisorio"});
    m = confermato(m, "SP-000010", "2026-10-19");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-10-05 " + esito_n(LinkTimeOutcome::Provisional));
    const std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: lunedi, mercoledi, giovedi)")) << o[0];
}

// Il primo cambio si cerca anche prima del periodo del pacchetto: il pacchetto comincia il 2026-11-02, il visto del lunedi' dal 2026-09-14;
// l'orario della ditta cambia alle 09:10 il 2026-10-05 e torna confermato (09:00) dal 2026-10-19. Il visto e' finito il 2026-10-05, fuori dal
// periodo: nel periodo l'avviso c'e' anche il lunedi'. Sabotaggio: il primo cambio cercato solo dentro il periodo del pacchetto.
TEST(VistoOra, IlPrimoCambioAnchePrimaDelPeriodo) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    m = orario(m, "SP-000010", "2026-10-05", {"tutti: 09:10"});
    m = confermato(m, "SP-000010", "2026-10-19");
    m = cambia(m, "pacchetto.json", [](JsonDati& d) { d.at("periodo").at("dal") = "2026-11-02"; });
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-10-05 " + esito_n(LinkTimeOutcome::Different));
    const std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: lunedi, mercoledi, giovedi)") && contiene(o[0], "il primo il 2026-11-02")) << o[0];
}

// I giorni senza legame valido si saltano (P5 dell'arbitro): il lunedi' fatto da un'altra ditta dal 2026-10-05 al 2026-10-18 non chiude il
// visto e non e' coperto; dal 2026-10-19 (di nuovo nostro) il visto vale ancora. Sabotaggio: un giorno senza legame valido che chiude il visto.
TEST(VistoOra, IGiorniSenzaLegameSiSaltano) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-10-05");
    m = le::passo(m, "chi-fa-viaggio", p, {"lunedi: altra Autolinee Esterne (inventata)"}).m;
    p.dal = g("2026-10-19");
    m = le::passo(m, "chi-fa-viaggio", p, {"lunedi: nostra"}).m;
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: vale");
    const std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: mercoledi, giovedi)")) << o[0];
}

// Un visto con un dal piu' recente chiude quello di prima dal suo dal; togliendolo, quello di prima torna (non era finito). Se quello di prima
// era gia' finito, togliendo il nuovo non torna (non rivive). Sabotaggio: il visto che rivive.
TEST(VistoOra, IlVistoDopoChiudeETogliendoloTornaQuelloDiPrima) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    m = visto(m, "SP-000010", "lunedi", "2026-11-02");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010", 0), "lunedi 2026-09-14: chiuso 2026-11-02");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010", 1), "lunedi 2026-11-02: vale");
    m = togli(m, "SP-000010", "lunedi", "2026-11-02");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010", 0), "lunedi 2026-09-14: vale");
    EXPECT_EQ(visti_nel_file(m, "SP-000010").size(), 1u);
    // Quello di prima finito (l'orario della ditta alle 09:10 dal 2026-10-05, poi confermato di nuovo dal 2026-10-19): il visto dal 2026-11-02 e'
    // un visto nuovo; togliendolo, quello di prima resta finito e l'avviso del lunedi' torna.
    PacchettoInMemoria f = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    f = orario(f, "SP-000010", "2026-10-05", {"tutti: 09:10"});
    f = confermato(f, "SP-000010", "2026-10-19");
    f = visto(f, "SP-000010", "lunedi", "2026-11-02");
    const pe::Passo t = le::passo(f, "orario-visto", par_visto("SP-000010", "lunedi", "2026-11-02", true));
    EXPECT_TRUE(contiene(t.uscita, "Il visto di prima del lunedi, dal 2026-09-14: finito il 2026-10-05")) << t.uscita;
    EXPECT_EQ(stato(pacchetto(t.m), "SP-000010", 0), "lunedi 2026-09-14: finito 2026-10-05 " + esito_n(LinkTimeOutcome::Different));
    const std::vector<std::string> o = problemi(t.m, kOra, "SP-000010");
    bool lunedi = false;
    for (const std::string& x : o) lunedi = lunedi || (contiene(x, "09:05") && contiene(x, "giorni: lunedi, mercoledi, giovedi)"));
    EXPECT_TRUE(lunedi) << tutti(o);
}

// --- K-038, punto 0: il visto finisce se cambia la scheda o il passaggio, e il visto piu' recente vale dal suo dal ---------------------

// a) Il legame passa dal 2026-11-02 a un'altra scheda servizio, la 4000958 (nuova, le stesse ore della 4000951: PAP-361 08:40 -> La Quercia
// 09:05), con lo stesso passaggio (L-QUERCIA, 1a volta): il visto del lunedi' finisce il 2026-11-02 e K-CTR-245 torna il lunedi' da li', sulla
// scheda nuova. Sabotaggio: il confronto del visto senza la scheda servizio (time_seen_matches).
TEST(VistoOra, FinisceSeIlLegameCambiaScheda) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    sk::Fogli f = fs35::fogli_k035();
    const auto riga = [](const sk::Righe& r) {
        for (const auto& x : r)
            if (x.at(0) == "4000951 / 1") return x;
        throw std::logic_error("4000951 che non c'e'");
    };
    std::vector<std::string> nuova = riga(f.schede);
    nuova.at(0) = "4000958 / 1";
    nuova.at(1) = "8e3b1d20-28bb-4c5f-9d00-000000000958";
    f.schede.push_back(nuova);
    for (const auto& x : sk::Righe(f.fermate))
        if (x.at(0) == "4000951 / 1") {
            std::vector<std::string> y = x;
            y.at(0) = "4000958 / 1";
            f.fermate.push_back(y);
        }
    m = rileggi(m, f, "2026-10-30", "2026-11-02", {"4000958 / 1"});
    m = le::lega(m, "SP-000010", "2026-11-02", {"regola: SCH-4000958-1 / PAP-361 -> L-QUERCIA"});
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    const std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"SCH-4000951-1", "giorni: mercoledi, giovedi)", "il primo il 2026-09-16"}), 1u) << tutti(o);
    EXPECT_EQ(con(o, {"SCH-4000958-1", "giorni: lunedi, mercoledi, giovedi)", "il primo il 2026-11-02"}), 1u) << tutti(o);
}

// b) La stessa scheda servizio (4000951) e le stesse ore (09:05 e 09:00), ma un altro passaggio dal 2026-11-02: il visto del lunedi' finisce
// il 2026-11-02. (b1) Un'altra volta: la versione nuova passa due volte da La Quercia (08:35 e 09:05), il legame nuovo scende alla 2a volta.
// (b2) Un altro luogo: la scheda persona va al Centro diurno Il Faro (L-CENTRO) e la versione nuova della 4000951 pure, alle 09:05.
// Sabotaggi: il confronto del visto senza la volta; senza il luogo (time_seen_matches).
TEST(VistoOra, FinisceSeCambiaLaVoltaDelPassaggio) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    sk::Fogli f = fs35::fogli_k035();
    cambia_4000951(f,
                   [](std::vector<std::string>& x) {
                       x.at(13) = "#2";
                       x.at(17) = "9,0";
                       x.at(18) = "5,0";
                   },
                   {{"4000951 / 1", "08:20", "", "PAP-365", "#1", "", "", "4,0", ""},
                    {"4000951 / 1", "08:35", "Centro diurno La Quercia", "", "", "#1", "3,0", "", ""},
                    {"4000951 / 1", "08:40", "", "PAP-361", "#1", "", "", "1,0", ""},
                    {"4000951 / 1", "09:05", "Centro diurno La Quercia", "", "", "#1", "6,0", "", ""}});
    m = rileggi(m, f, "2026-10-30", "2026-11-02");
    m = le::lega(m, "SP-000010", "2026-11-02", {"regola: SCH-4000951-1 / PAP-361 / 1 -> L-QUERCIA / 2"});
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    const std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"L-QUERCIA (1a volta)", "giorni: mercoledi, giovedi)", "il primo il 2026-09-16"}), 1u) << tutti(o);
    EXPECT_EQ(con(o, {"L-QUERCIA (2a volta)", "giorni: lunedi, mercoledi, giovedi)", "il primo il 2026-11-02"}), 1u) << tutti(o);
}
TEST(VistoOra, FinisceSeCambiaIlLuogoDelPassaggio) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-11-02");
    m = le::passo(m, "cambia-scheda-persona", p, {"arrivo: L-CENTRO"}).m;
    sk::Fogli f = fs35::fogli_k035();
    cambia_4000951(f, [](std::vector<std::string>& x) { x.at(3) = "Centro diurno Il Faro"; },
                   {{"4000951 / 1", "08:40", "", "PAP-361", "#1", "", "", "4,0", ""},
                    {"4000951 / 1", "09:05", "Centro diurno Il Faro", "", "", "#1", "6,0", "", ""}});
    m = rileggi(m, f, "2026-10-30", "2026-11-02");
    m = le::lega(m, "SP-000010", "2026-11-02", {"regola: SCH-4000951-1 / PAP-361 -> L-CENTRO"});
    EXPECT_EQ(stato(pacchetto(m), "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    const std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"L-QUERCIA (1a volta)", "giorni: mercoledi, giovedi)", "il primo il 2026-09-16"}), 1u) << tutti(o);
    EXPECT_EQ(con(o, {"L-CENTRO (1a volta)", "giorni: lunedi, mercoledi, giovedi)", "il primo il 2026-11-02"}), 1u) << tutti(o);
}

// c) Due visti dello stesso giorno della settimana: dal dal del piu' recente K-CTR-245 tace grazie a quello. Con gli stessi valori (visti dal
// 2026-09-14 e dal 2026-11-02: il primo e' chiuso dal secondo) il lunedi' non ha mai l'avviso; con valori diversi (la 4000951 alle 09:10 dal
// 2026-11-02: il primo visto e' chiuso dal secondo, dal 2026-11-02, sulla coppia 09:10/09:00) il lunedi' non ha l'avviso ne' prima ne'
// dopo. Sabotaggio: il visto del giorno scelto tra i due prendendo il piu' vecchio (time_seen_on).
TEST(VistoOra, DueVistiDelloStessoGiornoValeIlPiuRecente) {
    PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    m = visto(m, "SP-000010", "lunedi", "2026-11-02");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010", 0), "lunedi 2026-09-14: chiuso 2026-11-02");
    EXPECT_EQ(stato(pacchetto(m), "SP-000010", 1), "lunedi 2026-11-02: vale");
    std::vector<std::string> o = problemi(m, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: mercoledi, giovedi)")) << o[0];
    // Valori diversi.
    PacchettoInMemoria d = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    d = scheda_alle(d, "09:10", "2026-10-30", "2026-11-02");
    d = visto(d, "SP-000010", "lunedi", "2026-11-02");
    EXPECT_EQ(stato(pacchetto(d), "SP-000010", 0), "lunedi 2026-09-14: chiuso 2026-11-02");   // il primo cambio cade dal dal del secondo
    EXPECT_EQ(stato(pacchetto(d), "SP-000010", 1), "lunedi 2026-11-02: vale");
    EXPECT_EQ(visti_nel_file(d, "SP-000010")[1].at("ora_scheda"), "09:10");
    o = problemi(d, kOra, "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"la scheda dice 09:05", "giorni: mercoledi, giovedi)", "il primo il 2026-09-16"}), 1u) << tutti(o);
    EXPECT_EQ(con(o, {"la scheda dice 09:10", "giorni: mercoledi, giovedi)", "il primo il 2026-11-04"}), 1u) << tutti(o);
}

// D1 dell'arbitro: un visto la cui scheda servizio non e' piu' nel registro e' finito, senza data; non e' K-CTR-214. Il limite: rimessa la
// scheda uguale (lo stesso ID), il visto torna (DECISIONI.md). Sabotaggio: una scheda servizio tolta che da' K-CTR-214 invece di chiudere il
// visto.
TEST(VistoOra, LaSchedaServizioTolta) {
    const PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    const std::string id = visti_nel_file(m, "SP-000010")[0].at("scheda_servizio").get<std::string>();
    const PacchettoInMemoria via = visti_a_mano(m, "SP-000010", [](JsonDati& v) { v[0]["scheda_servizio"] = "9999999"; });
    EXPECT_EQ(stato(pacchetto(via), "SP-000010"), "lunedi 2026-09-14: scheda tolta");
    EXPECT_TRUE(problemi(via, k214).empty()) << tutti(problemi(via, k214));
    const std::string t = legami(via, "SP-000010", Visibilita{true, true});
    EXPECT_TRUE(contiene(t, "finito: la scheda servizio non e' piu' nel registro")) << t;
    const PacchettoInMemoria rimessa = visti_a_mano(via, "SP-000010", [&](JsonDati& v) { v[0]["scheda_servizio"] = id; });
    EXPECT_EQ(stato(pacchetto(rimessa), "SP-000010"), "lunedi 2026-09-14: vale");
}

// --- K-CTR-214 varianti 16 e 17 (un file scritto a mano) ---------------------------------------------------------------------------

// Variante 16 (comune): un altro visto con lo stesso giorno e lo stesso dal, la volta 0, l'ora della scheda uguale all'orario della ditta.
// Variante 17 (particolare): il motivo che manca o e' vuoto. Una scheda servizio sparita non e' un errore (D1). Sabotaggi: il doppione
// accettato (anche dal comando); la variante 17 per un motivo che c'e'.
TEST(VistoOra, Controllo214Varianti16E17) {
    const PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    EXPECT_TRUE(problemi(m, k214).empty()) << tutti(problemi(m, k214));
    const auto con = [&](const std::function<void(JsonDati&)>& f) { return problemi(visti_a_mano(m, "SP-000010", f), k214); };
    const auto v16 = [](const std::string& x, const char* j) {
        return x.rfind("K-CTR-214 v16 schede_persona.json /schede/", 0) == 0 && contiene(x, std::string("/visti_ora/") + j + ": ");
    };
    std::vector<std::string> o = con([](JsonDati& v) { v.push_back(v[0]); });
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(v16(o[0], "1")) << o[0];
    EXPECT_TRUE(contiene(o[0], "Il visto sull'ora della scheda persona SP-000010 (lunedi, dal 2026-09-14) non torna")) << o[0];
    o = con([](JsonDati& v) { v[0]["volta"] = 0; });
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(v16(o[0], "0")) << o[0];
    o = con([](JsonDati& v) { v[0]["orario_ditta"] = v[0]["ora_scheda"]; });
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(v16(o[0], "0")) << o[0];
    for (const char* motivo : std::vector<const char*>{"", "   ", nullptr}) {
        o = con([&](JsonDati& v) {
            if (motivo) v[0]["motivo"] = motivo;
            else v[0].erase("motivo");
        });
        ASSERT_EQ(o.size(), 1u) << tutti(o);
        EXPECT_TRUE(o[0].rfind("K-CTR-214 v17 schede_persona.json /schede/", 0) == 0 && contiene(o[0], "/visti_ora/0: ")) << o[0];
        EXPECT_TRUE(contiene(o[0], ": manca il motivo, o e' vuoto.")) << o[0];
    }
    // Il motivo non leggibile (chi non puo' leggere i dati particolari: reason_known falso) non e' la variante 17.
    Package p = pacchetto(visti_a_mano(m, "SP-000010", [](JsonDati& v) { v[0].erase("motivo"); }));
    for (PersonCard& c : p.person_cards)
        for (PersonTimeSeen& s : c.times_seen) s.reason_known = false;
    std::vector<Problem> pr;
    check_person_links(p, Index(p), pr);
    for (const Problem& x : pr) EXPECT_FALSE(x.check == Check::PersonCardsInvalid && x.variant == 17);
    // La variante 17 e' particolare (si conta soltanto senza i dati particolari), la 16 comune.
    const DefinizioneControllo& d = definizione_controllo(Check::PersonCardsInvalid);
    EXPECT_EQ(d.rivela_variante(17), Classe::Particolare);
    EXPECT_EQ(d.rivela_variante(16), Classe::Comune);
}

// --- Il comando ------------------------------------------------------------------------------------------------------------------------

// I rifiuti (K-ERR-075): il motivo vuoto o mancante; il doppione; nessun giorno valido; il primo giorno valido senza l'ora diversa (il messaggio
// dice il primo giorno che ce l'ha, se c'e'); --togli di un visto che non c'e'. La scheda che non c'e': K-ERR-064. Sabotaggi: il comando che
// accetta un visto senza "ora diversa" il primo giorno valido; il doppione accettato.
TEST(VistoOra, IRifiutiDelComando) {
    const std::string k75 = "K-ERR-075: ";
    EXPECT_EQ(errore_visto(diversa(), "SP-000010", "lunedi", "2026-09-14", {"motivo: "}).substr(0, 14), k75 + "Man");
    EXPECT_EQ(errore_visto(diversa(), "SP-000010", "lunedi", "2026-09-14", {}).substr(0, 14), k75 + "Man");
    const PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    std::string e = errore_visto(m, "SP-000010", "lunedi", "2026-09-14");
    EXPECT_TRUE(contiene(e, k75 + "La scheda SP-000010 ha gia' un visto sull'ora il lunedi dal 2026-09-14")) << e;
    e = errore_visto(diversa(), "SP-000010", "martedi", "2026-09-14");
    EXPECT_TRUE(contiene(e, k75 + "Dal 2026-09-14 nessun martedi della scheda SP-000010 ha il legame che vale")) << e;
    e = errore_visto(diversa(), "SP-000010", "lunedi", "2027-06-14");
    EXPECT_TRUE(contiene(e, k75 + "Dal 2027-06-14 nessun lunedi")) << e;
    // Provvisorio il primo giorno; confermato dal 2026-10-05: il messaggio dice di scrivere --dal 2026-10-05.
    e = errore_visto(legato(), "SP-000010", "lunedi", "2026-09-14");
    EXPECT_TRUE(contiene(e, k75 + "Il primo giorno valido da --dal, il 2026-09-14, non ha l'ora diversa: l'orario della persona e' quello "
                              "provvisorio del committente")) << e;
    EXPECT_TRUE(contiene(e, "Da li' in poi nessun lunedi della scheda ha l'ora diversa.")) << e;
    e = errore_visto(confermato(legato(), "SP-000010", "2026-10-05"), "SP-000010", "lunedi", "2026-09-14");
    EXPECT_TRUE(contiene(e, "Il primo lunedi con l'ora diversa e' il 2026-10-05: si scrive --dal 2026-10-05.")) << e;
    // Uguale (SP-000015: la ditta 09:20 come la scheda) e non controllabile (SP-000017, ritorno con l'orario fisso).
    e = errore_visto(legato(), "SP-000015", "lunedi", "2026-09-14");
    EXPECT_TRUE(contiene(e, "non ha l'ora diversa: l'ora della scheda (09:20) e' uguale all'orario della ditta")) << e;
    e = errore_visto(confermato(legato(), "SP-000017"), "SP-000017", "lunedi", "2026-09-14");
    EXPECT_TRUE(contiene(e, "non ha l'ora diversa: ritorno con l'orario fisso")) << e;
    e = errore_visto(diversa(), "SP-000010", "lunedi", "2026-09-14", {}, true);
    EXPECT_TRUE(contiene(e, k75 + "La scheda SP-000010 non ha un visto sull'ora il lunedi dal 2026-09-14")) << e;
    e = errore_visto(diversa(), "SP-000099", "lunedi", "2026-09-14");
    EXPECT_EQ(e.substr(0, 10), "K-ERR-064:") << e;
    // Un'altra riga sull'ingresso: K-ERR dei campi scritti male (solo il motivo).
    e = errore_visto(diversa(), "SP-000010", "lunedi", "2026-09-14", {kMotivo, "giorni: lunedi"});
    EXPECT_TRUE(contiene(e, "\"giorni\" non e' tra i valori che il comando legge")) << e;
}

// Le ore vengono dal primo giorno valido da --dal, di quel giorno della settimana: con --dal un mercoledi' (2026-09-16) e il lunedi' alle
// 09:10, il mercoledi' confermato (09:00), il visto del lunedi' prende le 09:10 del 2026-09-21; i lunedi' fatti da un'altra ditta (dal
// 2026-09-14 al 2026-10-04) si saltano: le ore vengono dal 2026-10-05. Sabotaggi: il comando che prende le ore da un giorno senza viaggio o di
// un altro giorno della settimana.
TEST(VistoOra, LeOreDalPrimoGiornoValido) {
    PacchettoInMemoria m = orario(legato(), "SP-000010", "2026-09-14", {"lunedi: 09:10", "mercoledi: confermato", "giovedi: confermato"});
    pe::Passo x = passo_visto(m, "SP-000010", "lunedi", "2026-09-16");
    JsonDati v = visti_nel_file(x.m, "SP-000010");
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].at("orario_ditta"), "09:10");
    EXPECT_EQ(v[0].at("dal"), "2026-09-16");
    EXPECT_TRUE(contiene(x.uscita, "(dal primo giorno valido, il 2026-09-21)")) << x.uscita;
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-09-14");
    PacchettoInMemoria a = le::passo(diversa(), "chi-fa-viaggio", p, {"lunedi: altra Autolinee Esterne (inventata)"}).m;
    p.dal = g("2026-10-05");
    a = le::passo(a, "chi-fa-viaggio", p, {"lunedi: nostra"}).m;
    a = orario(a, "SP-000010", "2026-10-05", {"lunedi: 09:15"});
    x = passo_visto(a, "SP-000010", "lunedi", "2026-09-14");
    v = visti_nel_file(x.m, "SP-000010");
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].at("orario_ditta"), "09:15");
    EXPECT_TRUE(contiene(x.uscita, "(dal primo giorno valido, il 2026-10-05)")) << x.uscita;
}

// --togli toglie il visto e il suo motivo: nel file non resta niente (nessun elenco visti_ora, nessun motivo); l'avviso torna. Sabotaggio:
// --togli che lascia il motivo.
TEST(VistoOra, TogliToglieAncheIlMotivo) {
    const PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-09-14");
    const pe::Passo t = le::passo(m, "orario-visto", par_visto("SP-000010", "lunedi", "2026-09-14", true));
    EXPECT_TRUE(contiene(t.uscita, "Visto sull'ora tolto per la scheda persona SP-000010, lunedi dal 2026-09-14")) << t.uscita;
    EXPECT_TRUE(contiene(t.uscita, "Se ne va anche il motivo, anche dalla cassaforte.")) << t.uscita;
    EXPECT_FALSE(contiene(t.m.file.at("schede_persona.json"), "cinque minuti dopo"));
    EXPECT_FALSE(contiene(t.m.file.at("schede_persona.json"), "visti_ora"));
    EXPECT_EQ(problemi(t.m, kOra, "SP-000010"), problemi(diversa(), kOra, "SP-000010"));
}

// --- Le uscite: il motivo solo con i dati particolari ----------------------------------------------------------------------------------

// kzero legami-persona (versione 3): nei periodi l'esito "ora" (diversa con l'avviso, o con il visto che lo spegne); per la scheda persona la
// storia dei visti con lo stato. Il motivo solo con i dati particolari; senza, "riservato" sempre nella stessa forma, anche quando nel file il
// motivo manca (P8) o e' un altro testo. I periodi si spezzano al dal del visto e alla sua fine (dati comuni), mai sul motivo (P9).
// Sabotaggi: il motivo visibile senza i dati particolari; "motivo riservato" diverso quando il motivo manca.
TEST(VistoOra, LegamiPersonaIlMotivoSoloConIParticolari) {
    const PacchettoInMemoria m = visto(diversa(), "SP-000010", "lunedi", "2026-10-05");
    const std::string con = legami(m, "SP-000010", Visibilita{true, true});
    EXPECT_TRUE(contiene(con, "lunedi dal 2026-10-05: scheda servizio SCH-4000951-1, passaggio L-QUERCIA (1a volta), la scheda 09:05, la ditta "
                              "09:00")) << con;
    EXPECT_TRUE(contiene(con, "motivo \"la famiglia preferisce arrivare cinque minuti dopo (inventato)\"; vale")) << con;
    EXPECT_TRUE(contiene(con, "con il visto sull'ora del 2026-10-05 (l'avviso K-CTR-245 tace)")) << con;
    EXPECT_TRUE(contiene(con, "diversi, la scheda dice 09:05, la ditta 09:00 (avviso K-CTR-245)")) << con;   // prima del visto e gli altri giorni
    const JsonDati j = JsonDati::parse(legami(m, "SP-000010", Visibilita{true, true}, true));
    EXPECT_EQ(j.at("schema_versione"), 6);   // dal K-038 la versione 4 (la catena), dal K-039 la 5 (finestre e ora sulla scheda B), dal K-041 la 6
    const JsonDati& sj = j.at("schede").at(0);
    EXPECT_EQ(sj.at("visti_ora").at(0).at("motivo"), "la famiglia preferisce arrivare cinque minuti dopo (inventato)");
    EXPECT_EQ(sj.at("visti_ora").at(0).at("motivo_riservato"), false);
    EXPECT_EQ(sj.at("visti_ora").at(0).at("stato").at("stato"), "vale");
    // Il visto tace l'avviso il lunedi' dal 2026-10-05 (in ogni periodo: le vacanze spezzano i periodi); prima, il mercoledi' e il giovedi'
    // l'avviso (variante 0, andata).
    std::set<std::string> con_visto, con_avviso;
    for (const JsonDati& x : sj.at("periodi")) {
        const JsonDati& o = x.at("ora");
        if (o.is_null()) continue;
        const std::string chi = x.at("giorno").get<std::string>() + (x.at("dal").get<std::string>() < "2026-10-05" ? " prima" : " dopo");
        EXPECT_EQ(o.at("esito"), "diversa") << chi;
        if (!o.at("visto_dal").is_null()) {
            EXPECT_EQ(o.at("visto_dal"), "2026-10-05");
            EXPECT_TRUE(o.at("avviso").is_null());
            con_visto.insert(chi);
        } else {
            EXPECT_EQ(o.at("avviso"), (JsonDati{{"controllo", "K-CTR-245"}, {"variante", 0}})) << chi;
            con_avviso.insert(chi);
        }
    }
    EXPECT_EQ(con_visto, (std::set<std::string>{"lunedi dopo"}));
    EXPECT_EQ(con_avviso, (std::set<std::string>{"lunedi prima", "mercoledi prima", "mercoledi dopo", "giovedi prima", "giovedi dopo"}));
    // Senza i dati particolari: la stessa uscita con il motivo diverso o mancante, e nessun motivo.
    const PacchettoInMemoria altro = visti_a_mano(m, "SP-000010", [](JsonDati& v) { v[0]["motivo"] = "un altro motivo (inventato)"; });
    const PacchettoInMemoria senza = visti_a_mano(m, "SP-000010", [](JsonDati& v) { v[0].erase("motivo"); });
    for (const bool json : {false, true}) {
        const std::string a = legami(m, "SP-000010", Visibilita{true, false}, json);
        EXPECT_EQ(a, legami(altro, "SP-000010", Visibilita{true, false}, json)) << json;
        EXPECT_EQ(a, legami(senza, "SP-000010", Visibilita{true, false}, json)) << json;
        EXPECT_FALSE(contiene(a, "cinque minuti")) << a;
        EXPECT_EQ(a, legami(m, "SP-000010", Visibilita{false, false}, json)) << json;
    }
    EXPECT_TRUE(contiene(legami(m, "SP-000010", Visibilita{true, false}), "motivo riservato (--includi-dati-particolari)"));
    EXPECT_NE(legami(m, "SP-000010", Visibilita{true, true}), legami(altro, "SP-000010", Visibilita{true, true}));
}

// L'uscita del comando (scheda_persona versione 5): il visto con lo stato; il motivo solo con --includi-dati-particolari, senza sempre
// "riservato". Sabotaggio: il motivo visibile senza i dati particolari.
TEST(VistoOra, LUscitaDelComando) {
    Parametri p = par_visto("SP-000010", "lunedi", "2026-09-14");
    p.formato = Formato::Json;
    JsonDati j = JsonDati::parse(le::passo(diversa(), "orario-visto", p, {kMotivo}).uscita);
    EXPECT_EQ(j.at("schema_versione"), 8);   // dal K-040: i luoghi ricordati
    EXPECT_EQ(j.at("azione"), "orario_visto");
    const JsonDati& v = j.at("visto_ora");
    EXPECT_EQ(v.at("ora_scheda"), "09:05");
    EXPECT_EQ(v.at("orario_ditta"), "09:00");
    EXPECT_EQ(v.at("primo_giorno"), "2026-09-14");
    EXPECT_EQ(v.at("fuori_orario_centro"), false);
    EXPECT_EQ(v.at("sulla_scheda_b"), false);   // senza catena: la scheda del legame
    EXPECT_EQ(v.at("motivo"), "la famiglia preferisce arrivare cinque minuti dopo (inventato)");
    EXPECT_EQ(v.at("stato").at("stato"), "vale");
    p.includi_dati_particolari = false;
    j = JsonDati::parse(le::passo(diversa(), "orario-visto", p, {kMotivo}).uscita);
    EXPECT_TRUE(j.at("visto_ora").at("motivo").is_null());
    EXPECT_EQ(j.at("visto_ora").at("motivo_riservato"), true);
    p.formato = Formato::Testo;
    const std::string t = le::passo(diversa(), "orario-visto", p, {kMotivo}).uscita;
    EXPECT_FALSE(contiene(t, "cinque minuti")) << t;
    EXPECT_TRUE(contiene(t, "Il motivo e' un dato particolare: --includi-dati-particolari.")) << t;
}
