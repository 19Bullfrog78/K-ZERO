// K-Zero - prove delle finestre dei centri sull'ora della scheda servizio legata (K-035). Dati inventati: il pacchetto di
// tests/finestre_scheda_prove.hpp (la base del K-034 con il centro diurno SC-QUERCIA, il centro di terapie SC-TERAPIE, le schede servizio e
// le schede persona di tests/esempi/k035-finestre). I comandi girano sul pacchetto in memoria (senza cassaforte: "in chiaro"). Ogni prova dice
// il sabotaggio che la fa fallire; la prova per differenza con gli utenti della cassaforte e' sul programma (tests/programma/differenza_k035.cmake).
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <sstream>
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
const PacchettoInMemoria& derogato() {
    static const PacchettoInMemoria m = fs35::derogato(legato());
    return m;
}

Package pacchetto(const PacchettoInMemoria& m) { return le::lettura(m).pacchetto; }
PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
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
const std::initializer_list<Check> kFinestre = {Check::WindowOutsideHard, Check::WindowCompanyOutsideRule};
// Solo quelli di una scheda persona.
std::vector<std::string> della(const std::vector<std::string>& v, const std::string& scheda) {
    std::vector<std::string> out;
    for (const std::string& x : v)
        if (contiene(x, "Scheda persona " + scheda + ":") || contiene(x, "Scheda persona " + scheda + " ")) out.push_back(x);
    return out;
}
bool uno_con_testo(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return contiene(y, x); });
}
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}

// L'esito del nucleo per una scheda persona in un giorno (kzero::link_window_on, la regola sola di kzero controlla e di kzero legami-persona).
LinkWindow esito(const Package& p, const char* scheda, const char* d) {
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    for (const PersonCard& c : p.person_cards)
        if (c.code == scheda) return link_window_on(p, idx, c, person_link_day(p, idx, cal, c, g(d)), g(d));
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}

// kzero legami-persona di una scheda persona, nel periodo, con quella visibilita'.
std::string legami(const PacchettoInMemoria& m, const char* scheda, const char* dal, const char* al, Visibilita v = Visibilita{true, true},
                   bool json = false) {
    return le::leggi(
        m, "legami-persona",
        [&](Parametri& p) {
            if (scheda) p.scheda = scheda;
            p.dal = day_from_text(dal);
            p.al = day_from_text(al);
        },
        v, json);
}
// La finestra del periodo che contiene il giorno d (JSON di kzero legami-persona).
JsonDati finestra(const PacchettoInMemoria& m, const char* scheda, const char* d, Visibilita v = Visibilita{true, true}) {
    const JsonDati j = JsonDati::parse(legami(m, scheda, "2026-09-14", "2027-06-12", v, true));
    for (const JsonDati& x : j.at("schede").at(0).at("periodi"))
        for (const JsonDati& y : x.at("giorni"))
            if (y == d) return x.at("finestra");
    throw std::logic_error(std::string("giorno senza periodo: ") + d);
}

}  // namespace

// --- Gli esiti ----------------------------------------------------------------------------------------------------------------------

// Per ogni scheda persona l'ora della riga giusta (andata: dove la persona scende; ritorno: dove sale) e l'esito, il lunedi' 14/09/2026:
// dentro (09:05 e 16:00), fuori dall'orario del centro (08:50 prima dell'apertura, 16:45 dopo la chiusura), fuori dalla regola (09:40, senza
// deroga), uguale all'orario della persona (della ditta alle 09:20; provvisorio alle 08:50), ritorno a orario fisso (terapie). Sabotaggi:
// la riga dove la persona sale anche all'andata (le 08:40 della 4000951: fuori dall'orario del centro); il bordo duro non guardato (le 08:50
// fuori dalla regola, non dal bordo duro).
TEST(FinestreScheda, EsitiSullOraDellaScheda) {
    const Package p = pacchetto(legato());
    const auto uno = [&](const char* scheda, LinkWindowOutcome o, const char* scheda_ora, const char* persona_ora, bool ditta) {
        const LinkWindow w = esito(p, scheda, "2026-09-14");
        EXPECT_EQ(w.outcome, o) << scheda;
        ASSERT_TRUE(w.card_time) << scheda;
        EXPECT_EQ(*w.card_time, ore(scheda_ora)) << scheda;
        ASSERT_TRUE(w.person_time) << scheda;
        EXPECT_EQ(*w.person_time, ore(persona_ora)) << scheda;
        EXPECT_EQ(w.company_time, ditta) << scheda;
        EXPECT_EQ(w.derogation, nullptr) << scheda;
    };
    uno("SP-000010", LinkWindowOutcome::Inside, "09:05", "09:00", false);
    uno("SP-000011", LinkWindowOutcome::Inside, "16:00", "16:15", false);
    uno("SP-000012", LinkWindowOutcome::OutsideHard, "08:50", "09:00", false);
    uno("SP-000013", LinkWindowOutcome::OutsideHard, "16:45", "16:15", false);
    uno("SP-000014", LinkWindowOutcome::OutsideRule, "09:40", "09:00", false);
    uno("SP-000015", LinkWindowOutcome::Same, "09:20", "09:20", true);
    uno("SP-000016", LinkWindowOutcome::Same, "08:50", "08:50", false);
    uno("SP-000017", LinkWindowOutcome::FixedReturn, "10:50", "11:00", false);
    // Un giorno in cui la scheda servizio non gira (Natale): nessun esito.
    EXPECT_EQ(esito(p, "SP-000010", "2026-12-23").outcome, LinkWindowOutcome::None);
}

// kzero controlla: K-CTR-219 variante 2 (fuori dall'orario del centro, all'andata e al ritorno) e K-CTR-220 variante 2 (fuori dalla regola,
// senza deroga), per scheda persona e scheda servizio, con i viaggi (105: i 117 lunedi', mercoledi' e giovedi' della scheda persona meno i 12
// in cui la scheda servizio non gira), il primo giorno, i giorni della settimana e la posizione della regola del legame. Nessun avviso dove
// l'ora e' dentro, uguale all'orario della persona (che si controlla gia': SP-000016 ha il suo K-CTR-219 variante 1 e basta) o al ritorno a
// orario fisso. Sabotaggi: K-CTR-219 variante 2 mai; il doppio avviso con l'ora uguale; il ritorno a orario fisso controllato (le 10:50 prima
// della fine della seduta: K-CTR-220 falso).
TEST(FinestreScheda, AvvisiSullOraDellaScheda) {
    const std::vector<std::string> v = problemi(legato(), kFinestre);
    const std::vector<std::string> b = della(v, "SP-000012");
    ASSERT_EQ(b.size(), 1u) << tutti(v);
    EXPECT_EQ(b[0],
              "K-CTR-219 v2 schede_persona.json /legami/2/storia/0/regole/0: Scheda persona SP-000012: 105 viaggi con l'ora della scheda servizio "
              "SCH-4000952-1 del legame fuori dall'orario del centro (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): il mezzo arriva "
              "(andata) o parte (ritorno) prima dell'apertura o dopo la chiusura. Nessuna deroga lo ammette e il calcolo non usa mai quell'ora: "
              "chiedere al committente o legare la persona a un'altra scheda (kzero proponi-legami).");
    const std::vector<std::string> r = della(v, "SP-000013");
    ASSERT_EQ(r.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(r[0], "K-CTR-219 v2 schede_persona.json /legami/3/storia/0/regole/0: Scheda persona SP-000013: 105 viaggi con l'ora della "
                               "scheda servizio SCH-4000956-1")) << r[0];
    const std::vector<std::string> c = della(v, "SP-000014");
    ASSERT_EQ(c.size(), 1u) << tutti(v);
    EXPECT_EQ(c[0],
              "K-CTR-220 v2 schede_persona.json /legami/4/storia/0/regole/0: Scheda persona SP-000014: 105 viaggi con l'ora della scheda servizio "
              "SCH-4000953-1 del legame fuori dalla regola del centro e senza una deroga (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): "
              "serve una deroga (kzero deroga-persona), un'altra ora del committente o un'altra scheda.");
    for (const char* s : {"SP-000010", "SP-000011", "SP-000015", "SP-000017"}) EXPECT_TRUE(della(v, s).empty()) << s << "\n" << tutti(v);
    // SP-000016: solo il K-CTR-219 variante 1 del K-032 (l'orario provvisorio 08:50), niente variante 2 per la stessa ora sulla scheda.
    const std::vector<std::string> e = della(v, "SP-000016");
    ASSERT_EQ(e.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(e[0], "K-CTR-219 v1 ")) << e[0];
    // In tutto il pacchetto tre avvisi sull'ora della scheda (gli altri sono le varianti 0 e 1 del K-032 sugli orari delle persone).
    EXPECT_EQ(std::count_if(v.begin(), v.end(), [](const std::string& x) { return contiene(x, " v2 ") || contiene(x, " v3 "); }), 3) << tutti(v);
}

// --- Le deroghe ---------------------------------------------------------------------------------------------------------------------

// La deroga di SP-000014 (09:30-09:45 dal 5/10 al 30/11, a meta' dei periodi) copre le 09:40: prima del suo inizio K-CTR-220 variante 2 (la
// deroga non c'e' ancora: 9 viaggi dal 2026-09-14), niente avviso finche' vale, dopo la fine K-CTR-220 variante 3 con la data della fine (72
// viaggi, il primo il 2026-12-02). In kzero legami-persona, con i dati particolari: "senza", "copre" e "scaduta" con le date, i periodi
// spezzati all'inizio e alla fine della deroga. Sabotaggi: la deroga scaduta che vale ancora; la variante 2 al posto della 3; la deroga che
// vale anche in un giorno della settimana che non e' il suo.
TEST(FinestreScheda, DerogaCopreEPoiScade) {
    const Package p = pacchetto(derogato());
    EXPECT_EQ(esito(p, "SP-000014", "2026-10-01").outcome, LinkWindowOutcome::OutsideRule);
    EXPECT_EQ(esito(p, "SP-000014", "2026-10-01").derogation, nullptr);   // prima dell'inizio: nessuna deroga, variante 2
    const LinkWindow coperto = esito(p, "SP-000014", "2026-11-30");
    EXPECT_EQ(coperto.outcome, LinkWindowOutcome::Derogated);
    ASSERT_NE(coperto.derogation, nullptr);
    EXPECT_EQ(coperto.derogation->range.to, g("2026-11-30"));
    const LinkWindow scaduto = esito(p, "SP-000014", "2026-12-02");
    EXPECT_EQ(scaduto.outcome, LinkWindowOutcome::OutsideRule);
    ASSERT_NE(scaduto.derogation, nullptr);   // la deroga finita prima: variante 3
    const std::vector<std::string> v = della(problemi(derogato(), kFinestre), "SP-000014");
    ASSERT_EQ(v.size(), 2u) << tutti(v);
    EXPECT_EQ(v[0],
              "K-CTR-220 v2 schede_persona.json /legami/4/storia/0/regole/0: Scheda persona SP-000014: 9 viaggi con l'ora della scheda servizio "
              "SCH-4000953-1 del legame fuori dalla regola del centro e senza una deroga (il primo il 2026-09-14; giorni: lunedi, mercoledi, "
              "giovedi): serve una deroga (kzero deroga-persona), un'altra ora del committente o un'altra scheda.");
    EXPECT_EQ(v[1],
              "K-CTR-220 v3 schede_persona.json /legami/4/storia/0/regole/0: Scheda persona SP-000014: 72 viaggi con l'ora della scheda servizio "
              "SCH-4000953-1 del legame fuori dalla regola del centro dopo la fine della sua deroga, scaduta il 2026-11-30 (il primo il 2026-12-02; "
              "giorni: lunedi, mercoledi, giovedi): rinnovare la deroga (kzero deroga-persona) o chiedere un'altra ora.");
    // kzero legami-persona con i dati particolari.
    const JsonDati f = finestra(derogato(), "SP-000014", "2026-11-30");
    EXPECT_EQ(f.at("esito"), "fuori_regola");
    EXPECT_EQ(f.at("deroga"), "copre");
    EXPECT_EQ(f.at("deroga_dal"), "2026-10-05");
    EXPECT_EQ(f.at("deroga_al"), "2026-11-30");
    EXPECT_TRUE(f.at("avviso").is_null());
    const JsonDati s = finestra(derogato(), "SP-000014", "2026-12-07");
    EXPECT_EQ(s.at("deroga"), "scaduta");
    EXPECT_EQ(s.at("avviso"), (JsonDati{{"controllo", "K-CTR-220"}, {"variante", 3}}));
    EXPECT_EQ(finestra(derogato(), "SP-000014", "2026-09-28").at("deroga"), "nessuna");
    const std::string t = legami(derogato(), "SP-000014", "2026-09-21", "2026-12-14");
    const std::string riga = "vale, SCH-4000953-1 versione 1, sale 09:15 PAP-363 (1a volta), scende 09:40 L-QUERCIA (1a volta).\n      finestra "
                             "sull'ora della scheda 09:40 (orario della persona 09:00, provvisorio): fuori dalla regola, ";
    EXPECT_TRUE(contiene(t, "    lunedi dal 2026-09-21 al 2026-09-28 (2 giorni): " + riga + "senza una deroga (avviso K-CTR-220).\n")) << t;
    EXPECT_TRUE(contiene(t, "    lunedi dal 2026-10-05 al 2026-11-30 (9 giorni): " + riga + "coperto da una deroga (dal 2026-10-05 al 2026-11-30).\n"))
        << t;
    EXPECT_TRUE(contiene(t, "    lunedi dal 2026-12-07 al 2026-12-14 (2 giorni): " + riga +
                                "dopo la fine della sua deroga (dal 2026-10-05 al 2026-11-30) (avviso K-CTR-220).\n"))
        << t;
    // Senza deroga, con i dati particolari: "nessuna" e la variante 2.
    const JsonDati n = finestra(legato(), "SP-000014", "2026-12-21");
    EXPECT_EQ(n.at("deroga"), "nessuna");
    EXPECT_EQ(n.at("avviso"), (JsonDati{{"controllo", "K-CTR-220"}, {"variante", 2}}));
    EXPECT_TRUE(n.at("deroga_dal").is_null());
    // La deroga solo il lunedi': il mercoledi' e il giovedi' l'ora resta fuori dalla regola, senza deroga (variante 2), anche mentre vale.
    PacchettoInMemoria lunedi = fs35::legato();
    {
        Parametri q = le::par();
        q.scheda = "SP-000014";
        q.dal = g(fs35::kDerogaDal);
        q.al = g(fs35::kDerogaAl);
        std::vector<std::string> righe = fs35::kDeroga;
        righe[0] = "giorni: lunedi";
        lunedi = le::passo(lunedi, "deroga-persona", q, righe).m;
    }
    EXPECT_EQ(esito(pacchetto(lunedi), "SP-000014", "2026-11-18").outcome, LinkWindowOutcome::OutsideRule);
    EXPECT_EQ(esito(pacchetto(lunedi), "SP-000014", "2026-11-18").derogation, nullptr);
    EXPECT_EQ(esito(pacchetto(lunedi), "SP-000014", "2026-11-16").outcome, LinkWindowOutcome::Derogated);
    const std::vector<std::string> w = della(problemi(lunedi, kFinestre), "SP-000014");
    EXPECT_TRUE(uno_con_testo(w, "K-CTR-220 v2 ") && uno_con_testo(w, "K-CTR-220 v3 ")) << tutti(w);
}

// Nessuna deroga ammette un'ora fuori dall'orario del centro, nemmeno una scritta a mano nei dati che lo supera (dalle 08:30, per SP-000012
// e le 08:50 della 4000952): resta K-CTR-219 variante 2, mai "coperto". Sabotaggio: la deroga guardata prima del bordo duro, senza il bordo
// duro nella deroga.
TEST(FinestreScheda, NessunaDerogaAmmetteLOrarioFuoriDalCentro) {
    PacchettoInMemoria m = legato();
    {
        Parametri q = le::par();
        q.scheda = "SP-000012";
        q.dal = g("2026-09-14");
        q.al = g("2026-12-21");
        std::vector<std::string> righe = fs35::kDeroga;
        righe[1] = "dalle: 09:00";
        m = le::passo(m, "deroga-persona", q, righe).m;
    }
    m = cambia(m, "schede_persona.json", [](JsonDati& d) {
        for (JsonDati& x : d.at("deroghe"))
            if (x.at("scheda") == "SP-000012") x["dalle"] = "08:30";
    });
    const Package p = pacchetto(m);
    EXPECT_EQ(esito(p, "SP-000012", "2026-09-14").outcome, LinkWindowOutcome::OutsideHard);
    const std::vector<std::string> v = della(problemi(m, kFinestre), "SP-000012");
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "K-CTR-219 v2 ") && contiene(v[0], "105 viaggi")) << v[0];
    EXPECT_EQ(finestra(m, "SP-000012", "2026-09-14").at("esito"), "fuori_orario_centro");
}

// Il bordo della ditta (piu' stretto della regola) vale solo per gli orari della ditta, mai sull'ora della scheda: con il bordo di 3 minuti
// all'andata sul SC-QUERCIA (arrivo entro le 09:03) le 09:05 della 4000951 restano dentro, senza avvisi; lo stesso orario scelto dalla ditta
// sarebbe fuori. Sabotaggio: il bordo della ditta sull'ora della scheda.
TEST(FinestreScheda, IlBordoDellaDittaNonValeSullOraDellaScheda) {
    const PacchettoInMemoria m = cambia(legato(), "aziende.json", [](JsonDati& d) {
        d["schema_versione"] = 5;
        for (JsonDati& z : d.at("aziende"))
            if (z.at("azienda") == "ALFA")
                z["finestre_centri"] = JsonDati::array(
                    {{{"scuola", "SC-QUERCIA"}, {"andata_minuti", 3}, {"ritorno_minuti", 30}, {"nota", "Bordo della ditta (inventato)."}}});
    });
    const Package p = pacchetto(m);
    EXPECT_EQ(esito(p, "SP-000010", "2026-09-14").outcome, LinkWindowOutcome::Inside);
    EXPECT_TRUE(della(problemi(m, kFinestre), "SP-000010").empty()) << tutti(problemi(m, kFinestre));
    EXPECT_EQ(finestra(m, "SP-000010", "2026-09-14").at("esito"), "dentro");
    // Lo stesso orario come orario della ditta: fuori dal bordo della ditta (il K-032 lo rifiuta).
    const Index idx(p);
    const PersonCard* c = nullptr;
    for (const PersonCard& x : p.person_cards)
        if (x.code == "SP-000010") c = &x;
    ASSERT_NE(c, nullptr);
    const TripWindow w = trip_window(idx, *c, c->versions.at(0), g("2026-09-14"));
    EXPECT_EQ(judge_company_time(p, *c, w, g("2026-09-14"), ore("09:05")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(judge_card_time(p, *c, w, g("2026-09-14"), ore("09:05")).verdict, TimeVerdict::Inside);
}

// --- Non controllabile --------------------------------------------------------------------------------------------------------------

// "Non controllabile", con il perche' e senza avvisi: il legame da completare (fino al trasbordo: l'ora al centro non e' sulla scheda), la
// riga che non e' nel luogo che conta (qui il luogo della scheda persona scritto come testo: giorno bloccato, il legame conta), il ritorno a
// orario fisso, la finestra che non si controlla (il SC-QUERCIA senza l'orario del giovedi': K-CTR-225 variante 2). L'ordine conta: il luogo
// diverso prima di "uguale" (le 08:50 della scheda sono anche l'orario della persona, ma non sono l'ora al centro). Sabotaggi: il legame da
// completare controllato; "uguale" valutato prima di "luogo diverso"; il ritorno a orario fisso controllato; la finestra non controllabile
// detta "dentro".
TEST(FinestreScheda, NonControllabileConIlPerche) {
    // Da completare: SP-000005 (K-034) fino al trasbordo di Croce di Pradello.
    const PacchettoInMemoria t = le::lega(legato(), "SP-000005", "2026-09-14", {"regola: SCH-4000934-1 / PAP-346 -> L-TRASB-CROCE"});
    const JsonDati a = finestra(t, "SP-000005", "2026-09-14");
    EXPECT_EQ(a.at("esito"), "non_controllabile");
    EXPECT_EQ(a.at("perche"), "da_completare");
    EXPECT_TRUE(a.at("ora_scheda").is_null());
    EXPECT_EQ(a.at("ora_persona"), "08:20");
    EXPECT_TRUE(della(problemi(t, kFinestre), "SP-000005").size() == 1u);   // solo il K-CTR-219 variante 1 del K-032 (08:20 provvisorio)
    // Luogo diverso: l'arrivo di SP-000016 scritto come testo; le 08:50 della scheda sono anche l'orario della persona.
    const PacchettoInMemoria d = cambia(legato(), "schede_persona.json", [](JsonDati& x) {
        for (JsonDati& s : x.at("schede"))
            if (s.at("codice") == "SP-000016") s["versioni"][0]["scheda"]["arrivo"] = JsonDati{{"tipo", "testo"}, {"testo", "Laboratorio (inventato)"}};
    });
    EXPECT_EQ(esito(pacchetto(d), "SP-000016", "2026-09-14").outcome, LinkWindowOutcome::OtherPlace);
    const JsonDati l = finestra(d, "SP-000016", "2026-09-14");
    EXPECT_EQ(l.at("esito"), "non_controllabile");
    EXPECT_EQ(l.at("perche"), "luogo_diverso");
    EXPECT_EQ(l.at("ora_scheda"), "08:50");
    EXPECT_EQ(l.at("ora_persona"), "08:50");
    // Ritorno a orario fisso: le 10:50 della 4000957 sono quando arriva il mezzo (la seduta finisce alle 11:00).
    const JsonDati r = finestra(legato(), "SP-000017", "2026-09-14");
    EXPECT_EQ(r.at("esito"), "non_controllabile");
    EXPECT_EQ(r.at("perche"), "ritorno_orario_fisso");
    EXPECT_TRUE(r.at("avviso").is_null());
    EXPECT_TRUE(contiene(legami(legato(), "SP-000017", "2026-09-14", "2026-09-14"),
                         "      finestra sull'ora della scheda 10:50 (orario della persona 11:00, provvisorio): non controllabile: ritorno con "
                         "l'orario fisso: l'ora della riga e' quando arriva il mezzo, non quando la persona esce.\n"));
    // La finestra non controllabile: il SC-QUERCIA senza l'orario del giovedi'.
    const PacchettoInMemoria q = cambia(legato(), "scuole.json", [](JsonDati& x) {
        for (JsonDati& s : x.at("scuole"))
            if (s.at("codice") == "SC-QUERCIA") s["orari"][0]["giorni"] = JsonDati::array({"lunedi", "martedi", "mercoledi", "venerdi"});
    });
    const JsonDati f = finestra(q, "SP-000012", "2026-09-17");
    EXPECT_EQ(f.at("esito"), "non_controllabile");
    EXPECT_EQ(f.at("perche"), "finestra");
    EXPECT_EQ(f.at("avviso"), (JsonDati{{"controllo", "K-CTR-225"}, {"variante", 2}}));
    EXPECT_TRUE(contiene(legami(q, "SP-000012", "2026-09-17", "2026-09-17"),
                         "non controllabile: la scuola o il centro non ha un orario per quel giorno (o ne ha due) (avviso K-CTR-225).\n"));
    // Il lunedi' e il mercoledi' si': 69 viaggi (105 meno i 36 giovedi' in cui la scheda servizio gira).
    const std::vector<std::string> v = della(problemi(q, kFinestre), "SP-000012");
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "K-CTR-219 v2 ") && contiene(v[0], ": 69 viaggi") && contiene(v[0], "giorni: lunedi, mercoledi)")) << v[0];
}

// --- I giorni -----------------------------------------------------------------------------------------------------------------------

// Solo i giorni in cui il legame conta: mai quelli in cui la scheda servizio non gira (i 12 di Natale e delle feste: 105 viaggi, non 117),
// mai quelli fatti da un'altra ditta (dal 2027-01-11 il lunedi' di SP-000012 e' di un'altra ditta: 105 - 20 = 85); si' quelli in cui chi fa
// il viaggio e' da decidere (il mercoledi' dal 2027-01-11: contati). Sabotaggi: un giorno in cui il legame non conta controllato; i giorni
// da decidere saltati.
TEST(FinestreScheda, SoloNeiGiorniInCuiIlLegameConta) {
    Parametri p = le::par();
    p.scheda = "SP-000012";
    p.dal = g("2027-01-11");
    const PacchettoInMemoria m =
        le::passo(legato(), "chi-fa-viaggio", p, {"lunedi: altra Autolinee Esterne (inventata)", "mercoledi: da decidere"}).m;
    const Package pk = pacchetto(m);
    EXPECT_EQ(esito(pk, "SP-000012", "2027-01-11").outcome, LinkWindowOutcome::None);          // un'altra ditta
    EXPECT_EQ(esito(pk, "SP-000012", "2027-01-13").outcome, LinkWindowOutcome::OutsideHard);   // da decidere: contato
    const std::vector<std::string> v = della(problemi(m, kFinestre), "SP-000012");
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    const int lunedi_dopo = [&] {
        int n = 0;
        for (Day d = g("2027-01-11"); d <= g("2027-06-12"); d += 7)
            if (esito(pacchetto(legato()), "SP-000012", text_from_day(d).c_str()).outcome != LinkWindowOutcome::None) ++n;
        return n;
    }();
    EXPECT_EQ(lunedi_dopo, 20);
    EXPECT_TRUE(contiene(v[0], "K-CTR-219 v2 ") && contiene(v[0], ": 85 viaggi")) << v[0];
    // Nel K-034: nessun legame che vale in un giorno senza viaggio della persona; qui i 12 giorni senza la scheda servizio non contano.
    EXPECT_EQ(esito(pacchetto(legato()), "SP-000012", "2026-12-23").outcome, LinkWindowOutcome::None);
}

// Due legami validi lo stesso giorno per la stessa persona (due schede persona di PT-000008 all'andata: K-CTR-244): ognuno si controlla con la
// sua ora (08:50 della 4000952: fuori dall'orario del centro; 09:40 della 4000958: fuori dalla regola). Sabotaggio: un legame solo per persona
// e giorno.
TEST(FinestreScheda, DueLegamiLoStessoGiorno) {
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
    const std::vector<std::string> due = problemi(m, {Check::LinkTwoLinks});
    ASSERT_EQ(due.size(), 1u) << tutti(due);
    EXPECT_TRUE(contiene(due[0], "SP-000012, SP-000018")) << due[0];
    const std::vector<std::string> v = problemi(m, kFinestre);
    const std::vector<std::string> a = della(v, "SP-000012"), b = della(v, "SP-000018");
    ASSERT_EQ(a.size(), 1u) << tutti(v);
    ASSERT_EQ(b.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(a[0], "K-CTR-219 v2 ") && contiene(a[0], "105 viaggi")) << a[0];
    EXPECT_TRUE(contiene(b[0], "K-CTR-220 v2 ") && contiene(b[0], "105 viaggi") && contiene(b[0], "SCH-4000958-1")) << b[0];
}

// --- Senza i dati particolari ---------------------------------------------------------------------------------------------------------

// Il pacchetto in chiaro senza --includi-dati-particolari (con e senza i dati personali): kzero legami-persona, in testo e JSON, e' identico
// con e senza la deroga (ogni periodo, nessuna data della deroga, nessun periodo spezzato all'inizio o alla fine della deroga); la deroga e'
// "riservata", sempre nella stessa forma, e senza avviso; "fuori dalla regola" e il bordo duro si vedono. kzero controlla e' identico
// tranne i totali, i problemi riservati contati soltanto e la riga dei dati personali e particolari (D2 dell'arbitro, come il K-013 e il
// K-014). Sabotaggi: "coperto da deroga" senza i dati particolari; i periodi spezzati alla deroga senza i dati particolari; K-CTR-220
// variante 2 o 3 visibile senza i dati particolari.
TEST(FinestreScheda, SenzaDatiParticolariLaDerogaNonSiVede) {
    for (const Visibilita v : {Visibilita{false, false}, Visibilita{true, false}}) {
        for (const bool json : {false, true}) {
            const std::string a = legami(legato(), nullptr, "2026-09-01", "2027-08-31", v, json);
            const std::string b = legami(derogato(), nullptr, "2026-09-01", "2027-08-31", v, json);
            EXPECT_EQ(a, b) << "personali " << v.personali << " json " << json;
        }
        const JsonDati f = finestra(derogato(), "SP-000014", "2026-11-30", v);
        EXPECT_EQ(f.at("esito"), "fuori_regola");
        EXPECT_EQ(f.at("deroga"), "riservata");
        EXPECT_TRUE(f.at("deroga_dal").is_null());
        EXPECT_TRUE(f.at("avviso").is_null());
        EXPECT_EQ(finestra(derogato(), "SP-000012", "2026-12-21", v).at("avviso"), (JsonDati{{"controllo", "K-CTR-219"}, {"variante", 2}}));
        const std::string t = legami(derogato(), "SP-000014", "2026-09-14", "2027-06-12", v);
        EXPECT_TRUE(contiene(t, "fuori dalla regola (se una deroga lo ammette: dati particolari, --includi-dati-particolari)")) << t;
        EXPECT_FALSE(contiene(t, "coperto") || contiene(t, "deroga (dal") || contiene(t, "scaduta")) << t;
        // kzero controlla: uguale tranne i totali e la riga dei dati personali e particolari.
        for (const Formato fo : {Formato::Testo, Formato::Json}) {
            const auto controlla = [&](const PacchettoInMemoria& m) {
                std::string u = le::leggi(m, "controlla", [&](Parametri& p) { p.formato = fo; }, v, fo == Formato::Json);
                if (fo == Formato::Json) {
                    JsonDati j = JsonDati::parse(u);
                    for (const char* k : {"riepilogo", "problemi_riservati", "controllo", "dati_riservati_presenti"}) j.erase(k);
                    return j.dump(1);
                }
                std::istringstream in(u);
                std::string out;
                for (std::string r; std::getline(in, r);)
                    if (r.rfind("Riepilogo:", 0) != 0 && r.rfind("Problemi sui dati particolari (salute), non elencati", 0) != 0 &&
                        r.rfind("Controllo del pacchetto:", 0) != 0 && r.rfind("Dati personali e particolari nel pacchetto", 0) != 0)
                        out += r + "\n";
                return out;
            };
            const std::string a = controlla(legato()), b = controlla(derogato());
            EXPECT_EQ(a, b) << "personali " << v.personali;
            EXPECT_FALSE(contiene(a, "K-CTR-220 (")) << a.substr(0, 2000);
        }
    }
    // Con i dati particolari le due uscite sono diverse (la prova vede la deroga).
    EXPECT_NE(legami(legato(), nullptr, "2026-09-01", "2027-08-31"), legami(derogato(), nullptr, "2026-09-01", "2027-08-31"));
}
