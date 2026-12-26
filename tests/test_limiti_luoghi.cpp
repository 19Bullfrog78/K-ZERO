// K-Zero - prove dell'accesso ai luoghi (K-044): i dati (luoghi.json versione 4: i limiti anche sui luoghi privati, la causa, i periodi) e,
// piu' sotto, il confronto con i mezzi delle schede servizio (K-CTR-250). Dati inventati: il file tests/esempi/luoghi_v4_limiti.json (i luoghi
// del pacchetto dimostrativo con i limiti), il pacchetto delle schede utente in memoria (tests/finestre_prove.hpp) e quello delle schede
// servizio (tests/schede_prove.hpp). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "chiusura.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "ditta_prove.hpp"
#include "finestre_prove.hpp"
#include "formato_dati.hpp"
#include "limiti_luoghi.hpp"
#include "pacchetto_demo.hpp"
#include "posti_prove.hpp"
#include "schede_prove.hpp"

using namespace kzero;
using namespace kzero::api;
namespace fi = kzero::prove::finestre;
namespace pe = kzero::prove::persone;
namespace sc = kzero::prove::schede;
namespace po = kzero::prove::posti;
namespace di_ = kzero::prove::ditta;
using kzero::prove::per_codice;

namespace {

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// Il pacchetto dimostrativo con i luoghi di tests/esempi/luoghi_v4_limiti.json, cambiati dalla prova.
JsonDati luoghi_v4() { return JsonDati::parse(kzero::prove::elenco_a_mano::leggi_testo(KZERO_CARTELLA_PROVE "/esempi/luoghi_v4_limiti.json")); }
PacchettoInMemoria con_luoghi(const JsonDati& luoghi) {
    static const PacchettoInMemoria base = pe::base();
    PacchettoInMemoria m = base;
    m.file["luoghi.json"] = luoghi.dump(2);
    return m;
}
JsonDati& luogo(JsonDati& d, const std::string& codice) {
    for (const char* elenco : {"luoghi", "luoghi_privati"})
        for (JsonDati& x : d.at(elenco))
            if (x.at("codice") == codice) return x;
    throw std::logic_error(std::string("luogo che non c'e': ") + codice);
}
// Il file dei luoghi con quel cambio rispetta lo schema?
bool ammesso(const std::function<void(JsonDati&)>& cambia) {
    JsonDati d = luoghi_v4();
    cambia(d);
    return leggi_pacchetto(con_luoghi(d)).forma_valida();
}
JsonDati j(const char* testo) { return JsonDati::parse(testo); }
// Un blocco a periodo con quel periodo.
JsonDati blocco(const char* periodo) { return JsonDati{{"periodi", JsonDati::array({j(periodo)})}, {"altezza_massima_m", 2.5}}; }
bool periodo_ammesso(const char* periodo) {
    return ammesso([&](JsonDati& d) { luogo(d, "PP-02")["limiti_a_periodo"] = JsonDati::array({blocco(periodo)}); });
}
const Place& luogo(const Package& p, const char* codice) {
    for (const Place& x : p.places)
        if (x.code == codice) return x;
    throw std::logic_error(std::string("luogo che non c'e': ") + codice);
}
AccessPeriod ogni_anno(int g1, int m1, int g2, int m2) {
    AccessPeriod x;
    x.yearly = true;
    x.yearly_from = {m1, g1};
    x.yearly_to = {m2, g2};
    return x;
}
std::vector<const Problem*> di(const std::vector<Problem>& v, Check c, const std::string& punto = "") {
    std::vector<const Problem*> out;
    for (const Problem& p : v)
        if (p.check == c && (punto.empty() || p.where.pointer == punto)) out.push_back(&p);
    return out;
}

}  // namespace

// --- I dati (punto 1) ----------------------------------------------------------------------------------------------------

// Lo schema (P1): una nota nei limiti di un luogo privato no, sempre e a periodo (la spiegazione va nella nota del luogo); sui luoghi pubblici
// si'. Una causa fuori dall'elenco, o senza la sua misura, no. Un divieto pubblico con la causa "altro" vuole la nota; uno privato no (la nota
// del luogo e' nella cassaforte), le misure nemmeno. Sabotaggi: la nota ammessa nei limiti privati; la regola di "altro" tolta.
TEST(LimitiLuoghi, SchemaNoteECause) {
    EXPECT_TRUE(ammesso([](JsonDati&) {}));
    const auto divieti = [](const char* codice, const char* dove, const char* v) {
        return ammesso([&](JsonDati& d) {
            JsonDati& x = luogo(d, codice);
            if (std::string(dove) == "sempre") x["limiti_accesso"] = JsonDati{{"divieti", JsonDati::array({j(v)})}};
            else x["limiti_a_periodo"] = JsonDati::array({JsonDati{{"periodi", j(R"([{"dal": "2027-01-10", "al": "2027-01-20"}])")},
                                                                   {"divieti", JsonDati::array({j(v)})}}});
        });
    };
    for (const char* dove : {"sempre", "periodo"}) {
        for (const char* privato : {"PP-02", "PR-01"}) {
            EXPECT_TRUE(divieti(privato, dove, R"({"categoria": "M2", "motivo": "esperienza"})")) << dove << privato;
            EXPECT_TRUE(divieti(privato, dove, R"({"categoria": "M2", "motivo": "esperienza", "causa": "altro"})")) << dove << privato;
            EXPECT_FALSE(divieti(privato, dove, R"({"categoria": "M2", "motivo": "esperienza", "nota": "x"})")) << dove << privato;
        }
        EXPECT_TRUE(divieti("F-CASTELROVO", dove, R"({"categoria": "M2", "motivo": "esperienza", "nota": "x"})")) << dove;
        EXPECT_TRUE(divieti("F-CASTELROVO", dove, R"({"categoria": "M2", "motivo": "altro", "causa": "strada_stretta"})")) << dove;
        EXPECT_FALSE(divieti("F-CASTELROVO", dove, R"({"categoria": "M2", "motivo": "cartello", "causa": "altro"})")) << dove;
        EXPECT_TRUE(divieti("F-CASTELROVO", dove, R"({"categoria": "M2", "motivo": "cartello", "causa": "altro", "nota": "x"})")) << dove;
        EXPECT_FALSE(divieti("F-CASTELROVO", dove, R"({"categoria": "M2", "motivo": "cartello", "causa": "neve"})")) << dove;
        EXPECT_FALSE(divieti("F-CASTELROVO", dove, R"({"categoria": "M2", "mezzo": "ALFA-01", "motivo": "cartello"})")) << dove;
    }
    const auto misure = [](const char* v) { return ammesso([&](JsonDati& d) { luogo(d, "F-CASTELROVO")["limiti_accesso"] = j(v); }); };
    EXPECT_TRUE(misure(R"({"altezza_massima_m": 3, "altezza_massima_causa": "altro"})"));
    EXPECT_FALSE(misure(R"({"altezza_massima_m": 3, "larghezza_massima_causa": "strada_stretta"})"));
    EXPECT_FALSE(misure(R"({"altezza_massima_causa": "altezza_limitata"})"));
    EXPECT_FALSE(misure(R"({"nota": "x", "altezza_massima_m": 3})"));
}

// I periodi (P2, P3): i due modi, mai mescolati; le date e i giorni di ogni anno che non esistono li rifiuta lo schema (31 aprile, 30 febbraio),
// il 29 febbraio no; un blocco vuole almeno un periodo e almeno un limite. Sabotaggio: giorno e mese senza il controllo insieme.
TEST(LimitiLuoghi, SchemaPeriodi) {
    EXPECT_TRUE(periodo_ammesso(R"({"dal": "2027-01-10", "al": "2027-01-20"})"));
    EXPECT_TRUE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 15, "mese": 11}, "ogni_anno_al": {"giorno": 15, "mese": 4}})"));
    EXPECT_TRUE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 1, "mese": 12}, "ogni_anno_al": {"giorno": 29, "mese": 2}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 1, "mese": 12}, "ogni_anno_al": {"giorno": 30, "mese": 2}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 1, "mese": 12}, "ogni_anno_al": {"giorno": 31, "mese": 4}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 1, "mese": 13}, "ogni_anno_al": {"giorno": 30, "mese": 4}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 0, "mese": 1}, "ogni_anno_al": {"giorno": 30, "mese": 4}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"dal": "2027-04-31", "al": "2027-05-20"})"));
    EXPECT_FALSE(periodo_ammesso(R"({"dal": "2027-01-10"})"));
    EXPECT_FALSE(periodo_ammesso(R"({"ogni_anno_dal": {"giorno": 15, "mese": 11}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"dal": "2027-01-10", "ogni_anno_al": {"giorno": 15, "mese": 4}})"));
    EXPECT_FALSE(periodo_ammesso(R"({"dal": "2027-01-10", "al": "2027-01-20", "ogni_anno_dal": {"giorno": 15, "mese": 11}, "ogni_anno_al": {"giorno": 15, "mese": 4}})"));
    const auto blocchi = [](const char* v) { return ammesso([&](JsonDati& d) { luogo(d, "F-CASTELROVO")["limiti_a_periodo"] = j(v); }); };
    EXPECT_FALSE(blocchi("[]"));
    EXPECT_FALSE(blocchi(R"([{"periodi": [], "altezza_massima_m": 3}])"));
    EXPECT_FALSE(blocchi(R"([{"altezza_massima_m": 3}])"));
    EXPECT_FALSE(blocchi(R"([{"periodi": [{"dal": "2027-01-10", "al": "2027-01-20"}]}])"));
}

// Le versioni di prima: si leggono ancora, e non conoscono i campi nuovi (un limite su un luogo privato, una causa, un periodo).
TEST(LimitiLuoghi, VersioniDiPrima) {
    const JsonDati demo = JsonDati::parse(pe::base().file.at("luoghi.json"));
    for (int v : {2, 3, 4}) {
        JsonDati d = demo;
        d["schema_versione"] = v;
        EXPECT_TRUE(leggi_pacchetto(con_luoghi(d)).forma_valida()) << v;
        JsonDati a = d, b = d, c = d;
        luogo(a, "PP-01")["limiti_accesso"] = j(R"({"altezza_massima_m": 3})");
        luogo(b, "F-MONTEBRINO")["limiti_accesso"]["altezza_massima_causa"] = "altezza_limitata";
        luogo(c, "F-MONTEBRINO")["limiti_a_periodo"] = JsonDati::array({blocco(R"({"dal": "2027-01-10", "al": "2027-01-20"})")});
        for (const JsonDati& x : {a, b, c}) EXPECT_EQ(leggi_pacchetto(con_luoghi(x)).forma_valida(), v == 4) << v;
    }
    const FileDati* f = file_dati_per_nome("luoghi.json");
    ASSERT_NE(f, nullptr);
    EXPECT_EQ(f->versioni, (std::vector<int>{1, 2, 3, 4}));
}

// La lettura: ogni misura con la sua causa, i divieti con la causa, i due modi dei periodi, sui luoghi pubblici e privati. Sabotaggi: la causa
// di una misura attaccata a un'altra; i limiti dei luoghi privati non letti.
TEST(LimitiLuoghi, Lettura) {
    const Lettura l = leggi_pacchetto(con_luoghi(luoghi_v4()));
    ASSERT_TRUE(l.forma_valida());
    const Place& c = luogo(l.pacchetto, "PP-01");
    ASSERT_TRUE(c.is_private && c.limits);
    EXPECT_EQ(c.limits->max_length_m, 7.5);
    EXPECT_EQ(c.limits->max_width_m, 2.1);
    EXPECT_EQ(c.limits->max_height_m, 3.0);
    EXPECT_EQ(c.limits->max_mass_t, 3.5);
    EXPECT_EQ(c.limits->length_cause, AccessCause::TightBend);
    EXPECT_EQ(c.limits->width_cause, AccessCause::NarrowRoad);
    EXPECT_EQ(c.limits->height_cause, AccessCause::LowHeight);
    EXPECT_EQ(c.limits->mass_cause, AccessCause::WeightLimit);
    ASSERT_EQ(c.period_limits.size(), 1u);
    const PeriodLimits& b = c.period_limits[0];
    EXPECT_EQ(b.limits.max_height_m, 2.5);
    EXPECT_EQ(b.limits.height_cause, AccessCause::BadRoad);
    EXPECT_FALSE(b.limits.max_length_m || b.limits.length_cause);
    ASSERT_EQ(b.limits.bans.size(), 1u);
    EXPECT_EQ(b.limits.bans[0].category, VehicleCategory::M2);
    EXPECT_EQ(b.limits.bans[0].reason, BanReason::Experience);
    EXPECT_EQ(b.limits.bans[0].cause, AccessCause::NoTurningSpace);
    ASSERT_EQ(b.periods.size(), 2u);
    EXPECT_TRUE(b.periods[0].yearly);
    EXPECT_EQ(b.periods[0].yearly_from.month, 11);
    EXPECT_EQ(b.periods[0].yearly_from.day, 15);
    EXPECT_EQ(b.periods[0].yearly_to.month, 4);
    EXPECT_FALSE(b.periods[1].yearly);
    EXPECT_EQ(b.periods[1].from, g("2027-05-03"));
    EXPECT_EQ(b.periods[1].to, g("2027-05-14"));
    EXPECT_EQ(b.periods[1].src.pointer, c.src.pointer + "/limiti_a_periodo/0/periodi/1");
    // I due periodi del blocco: basta che uno comprenda il giorno.
    EXPECT_TRUE(b.covers(g("2027-01-10")) && b.covers(g("2027-05-03")));
    EXPECT_FALSE(b.covers(g("2027-04-20")));
    const Place& f = luogo(l.pacchetto, "F-PRADELLO");
    ASSERT_TRUE(f.limits && f.limits->bans.size() == 1u && f.period_limits.size() == 1u);
    EXPECT_EQ(f.limits->bans[0].cause, AccessCause::Other);
    EXPECT_EQ(f.period_limits[0].limits.mass_cause, AccessCause::UnpavedOrSteep);
    EXPECT_FALSE(luogo(l.pacchetto, "F-MONTEBRINO").limits->height_cause) << "senza causa: nessun valore";
}

// I giorni di un periodo: il primo e l'ultimo compresi; ogni anno, anche a cavallo di capodanno; il 29 febbraio negli anni non bisestili (P3);
// con date precise solo quelle, non un altro anno. Sabotaggi: il primo o l'ultimo giorno escluso; 15/11 -> 15/04 letto come vuoto; un periodo
// con date precise che vale ogni anno; un periodo che vale sempre.
TEST(LimitiLuoghi, GiorniDelPeriodo) {
    const AccessPeriod inverno = ogni_anno(15, 11, 15, 4);
    for (const char* d : {"2026-11-15", "2026-12-31", "2027-01-01", "2027-04-15", "2028-11-15"}) EXPECT_TRUE(inverno.covers(g(d))) << d;
    for (const char* d : {"2026-11-14", "2027-04-16", "2027-07-01"}) EXPECT_FALSE(inverno.covers(g(d))) << d;
    const AccessPeriod estate = ogni_anno(1, 6, 31, 8);
    for (const char* d : {"2026-06-01", "2027-08-31"}) EXPECT_TRUE(estate.covers(g(d))) << d;
    for (const char* d : {"2026-05-31", "2027-09-01", "2027-01-01"}) EXPECT_FALSE(estate.covers(g(d))) << d;
    const AccessPeriod un_giorno = ogni_anno(24, 12, 24, 12);
    EXPECT_TRUE(un_giorno.covers(g("2026-12-24")));
    EXPECT_FALSE(un_giorno.covers(g("2026-12-23")) || un_giorno.covers(g("2026-12-25")));
    const AccessPeriod fino = ogni_anno(1, 2, 29, 2), da = ogni_anno(29, 2, 31, 3);
    EXPECT_TRUE(fino.covers(g("2027-02-28")) && fino.covers(g("2028-02-29")));
    EXPECT_FALSE(fino.covers(g("2027-03-01")) || fino.covers(g("2028-03-01")));
    EXPECT_TRUE(da.covers(g("2027-03-01")) && da.covers(g("2028-02-29")));
    EXPECT_FALSE(da.covers(g("2027-02-28")) || da.covers(g("2028-02-28")));
    AccessPeriod date;
    date.from = g("2027-05-03");
    date.to = g("2027-05-14");
    EXPECT_TRUE(date.covers(g("2027-05-03")) && date.covers(g("2027-05-14")));
    for (const char* d : {"2027-05-02", "2027-05-15", "2026-05-05", "2028-05-05"}) EXPECT_FALSE(date.covers(g(d))) << d;
}

// I riferimenti (K-CTR-010): il mezzo di un divieto che non c'e', nei limiti che valgono sempre e in quelli a periodo, di un luogo pubblico e di
// uno privato. Il periodo con date precise rovesciato: K-CTR-012 (P4); uno ripetuto a cavallo di capodanno no. Sabotaggi: i divieti a periodo o
// quelli dei luoghi privati non controllati; il periodo rovesciato non segnalato.
TEST(LimitiLuoghi, RiferimentiEPeriodiRovesciati) {
    JsonDati d = luoghi_v4();
    const JsonDati divieto = j(R"([{"mezzo": "NON-CE", "motivo": "cartello"}])");
    for (const char* codice : {"PP-02", "F-CASTELROVO"}) {
        luogo(d, codice)["limiti_accesso"] = JsonDati{{"divieti", divieto}};
        luogo(d, codice)["limiti_a_periodo"] =
            JsonDati::array({JsonDati{{"periodi", j(R"([{"dal": "2027-05-14", "al": "2027-05-03"},
                                                        {"ogni_anno_dal": {"giorno": 15, "mese": 11}, "ogni_anno_al": {"giorno": 15, "mese": 4}}])")},
                                      {"divieti", divieto}}});
    }
    const Lettura l = leggi_pacchetto(con_luoghi(d));
    ASSERT_TRUE(l.forma_valida());
    const std::vector<Problem> prob = check_package(l.pacchetto);
    for (const char* codice : {"PP-02", "F-CASTELROVO"}) {
        const std::string p = luogo(l.pacchetto, codice).src.pointer;
        EXPECT_EQ(di(prob, Check::UnknownReference, p + "/limiti_accesso/divieti/0/mezzo").size(), 1u) << codice;
        EXPECT_EQ(di(prob, Check::UnknownReference, p + "/limiti_a_periodo/0/divieti/0/mezzo").size(), 1u) << codice;
        EXPECT_EQ(di(prob, Check::InvertedPeriod, p + "/limiti_a_periodo/0/periodi/0").size(), 1u) << codice;
        EXPECT_EQ(di(prob, Check::InvertedPeriod, p + "/limiti_a_periodo/0/periodi/1").size(), 0u) << codice;
    }
    EXPECT_EQ(di(prob, Check::InvertedPeriod).size(), 2u);
}

// La classe: tutti i limiti di un luogo privato sono dati comuni, e restano nel file normale di un pacchetto chiuso; il nome, l'indirizzo e la
// nota del luogo no. Sabotaggio: i limiti dei luoghi privati nella cassaforte.
TEST(LimitiLuoghi, LimitiComuniNelPacchettoChiuso) {
    JsonDati d = luoghi_v4();
    luogo(d, "PP-01")["nota"] = "Cortile chiuso da un cancello (inventato).";
    const Lettura l = leggi_pacchetto(con_luoghi(d));
    ASSERT_TRUE(l.forma_valida());
    const chiusura::Separazione s = chiusura::separa(l);
    for (const auto& [file, doc] : s.normali)
        if (file == "luoghi.json") {
            JsonDati chiuso = JsonDati::parse(chiusura::testo_file(doc));
            JsonDati& x = luogo(chiuso, "PP-01");
            EXPECT_EQ(x.at("limiti_accesso"), luogo(d, "PP-01").at("limiti_accesso"));
            EXPECT_EQ(x.at("limiti_a_periodo"), luogo(d, "PP-01").at("limiti_a_periodo"));
            const std::string t = chiusura::testo_file(doc);
            for (const char* segreto : {"Cortile chiuso", "Casa Bianchi", "Via dei Larici"}) EXPECT_FALSE(contiene(t, segreto)) << segreto;
            return;
        }
    FAIL() << "luoghi.json non c'e' tra i file normali";
}

// Chi riscrive luoghi.json non abbassa la versione 4 e conserva i limiti dei luoghi che non tocca (F5). I comandi del K-033: la casa nuova di una
// persona e un punto nuovo; il luogo di un punto tolto se ne va con i suoi limiti, gli altri restano. Sabotaggi: la versione riportata a 3; i
// limiti persi.
TEST(LimitiLuoghi, ComandiDellaCasaConservanoVersioneELimiti) {
    const JsonDati limiti = j(R"({"altezza_massima_m": 2.5, "altezza_massima_causa": "altezza_limitata",
                                  "divieti": [{"categoria": "M2", "motivo": "esperienza", "causa": "niente_spazio_per_girarsi"}]})");
    const JsonDati periodo = JsonDati::array({blocco(R"({"ogni_anno_dal": {"giorno": 15, "mese": 11}, "ogni_anno_al": {"giorno": 15, "mese": 4}})")});
    const PacchettoInMemoria prima = fi::cambia(fi::letto(), "luoghi.json", [&](JsonDati& d) {
        d["schema_versione"] = 4;
        luogo(d, "PP-01")["limiti_accesso"] = limiti;
        luogo(d, "PP-01")["limiti_a_periodo"] = periodo;
        luogo(d, "F-CASTELROVO")["limiti_a_periodo"] = periodo;
    });
    const auto verifica = [&](const PacchettoInMemoria& m, const char* quando) {
        JsonDati d = JsonDati::parse(m.file.at("luoghi.json"));
        EXPECT_EQ(d.at("schema_versione"), 4) << quando;
        EXPECT_EQ(luogo(d, "PP-01").value("limiti_accesso", JsonDati()), limiti) << quando;
        EXPECT_EQ(luogo(d, "PP-01").value("limiti_a_periodo", JsonDati()), periodo) << quando;
        EXPECT_EQ(luogo(d, "F-CASTELROVO").value("limiti_a_periodo", JsonDati()), periodo) << quando;
        EXPECT_TRUE(luogo(d, "F-MONTEBRINO").contains("limiti_accesso")) << quando;
    };
    const auto per = [](const char* dal, const char* al) {
        Parametri p = pe::par("telefonata del 12/9 (prova)", "2026-09-12");
        p.persona = "PT-000001";
        p.dal = day_from_text(dal);
        if (al) p.al = day_from_text(al);
        return p;
    };
    const PacchettoInMemoria casa =
        pe::passo(prima, "casa-persona", per("2026-09-14", nullptr), {"casa: CASA-0001", "via: Via dei Castagni", "civico: 7", "comune: Pradello"}).m;
    EXPECT_TRUE(contiene(casa.file.at("luoghi.json"), "Via dei Castagni")) << "la casa nuova e' scritta";
    verifica(casa, "casa-persona");
    PacchettoInMemoria punto = pe::passo(casa, "punto-persona", per("2026-09-14", "2027-06-30"),
                                         {"verso: andata", "luogo: PP-05", "giorni: lunedi", "via: Via dei Tigli", "civico: 3", "comune: Pradello"}).m;
    verifica(punto, "punto-persona");
    // I limiti scritti anche sul luogo del punto: tolto il punto, il luogo se ne va con i suoi limiti.
    punto = fi::cambia(punto, "luoghi.json", [&](JsonDati& d) { luogo(d, "PP-05")["limiti_accesso"] = limiti; });
    Parametri togli = pe::par("telefonata del 12/9 (prova)", "2026-09-12");
    togli.punto = "PU-000001";
    togli.togli = true;
    const PacchettoInMemoria tolto = pe::passo(punto, "punto-persona", togli).m;
    EXPECT_FALSE(contiene(tolto.file.at("luoghi.json"), "PP-05"));
    verifica(tolto, "togli il punto");
}

// La lettura delle schede servizio crea le case nuove in luoghi.json: la versione resta 4 e i limiti restano. Sabotaggio: la versione riportata a
// quella di prima, o i limiti persi.
TEST(LimitiLuoghi, LetturaDelleSchedeConservaVersioneELimiti) {
    const JsonDati limiti = j(R"({"larghezza_massima_m": 2.1, "larghezza_massima_causa": "strada_stretta"})");
    const JsonDati periodo = JsonDati::array({blocco(R"({"dal": "2027-01-10", "al": "2027-01-20"})")});
    const PacchettoInMemoria prima = fi::cambia(sc::pacchetto_di_prova(), "luoghi.json", [&](JsonDati& d) {
        d["schema_versione"] = 4;
        luogo(d, "PP-01")["limiti_accesso"] = limiti;
        luogo(d, "PP-01")["limiti_a_periodo"] = periodo;
    });
    sc::Fogli f = sc::fogli_di_prova();
    f.fermate[1][2] = "";   // la prima riga della prima scheda parte da una casa che non c'e': la lettura la crea
    f.fermate[1][3] = "PAP-001";
    const PacchettoInMemoria dopo = sc::con_schede(prima, f);
    JsonDati a = JsonDati::parse(prima.file.at("luoghi.json")), b = JsonDati::parse(dopo.file.at("luoghi.json"));
    EXPECT_GT(b.at("luoghi_privati").size(), a.at("luoghi_privati").size()) << "la lettura crea le case nuove";
    EXPECT_EQ(b.at("schema_versione"), 4);
    EXPECT_EQ(luogo(b, "PP-01"), luogo(a, "PP-01"));
    EXPECT_EQ(b.at("luoghi"), a.at("luoghi"));
}

// --- Il controllo (punto 2) ------------------------------------------------------------------------------------------------

namespace {

// Il pacchetto del K-028 (tests/posti_prove.hpp) senza nessun limite nei luoghi: ogni prova scrive i suoi. Le schede usate:
// - 4000911/1, andata a tre giri con ALFA-17 (M2): F-PRADELLO (1o e 3o giro), F-CASTELROVO (1o), F-LAGOBELLO e F-MONTEBRINO (2o), la scuola
//   L-PRIM alla fine di ogni giro (le righe di confine), dal 14/09/2026 al 12/06/2027;
// - 4000915/1, ritorno a due giri con ALFA-03 (M2): la scuola L-PRIM all'inizio di ogni giro;
// - 4000916/1, un giro con un mezzo non riconosciuto.
Package k028_senza_limiti() {
    static const Package base = [] {
        Package p = pe::lettura(po::pacchetto_k028()).pacchetto;
        for (Place& l : p.places) {
            l.limits.reset();
            l.period_limits.clear();
        }
        return p;
    }();
    return base;
}
AccessLimits vieta(VehicleCategory c, std::optional<AccessCause> causa = std::nullopt) {
    AccessLimits a;
    AccessBan b;
    b.category = c;
    b.cause = causa;
    a.bans.push_back(b);
    return a;
}
AccessLimits vieta(const char* mezzo, std::optional<AccessCause> causa = std::nullopt) {
    AccessLimits a;
    AccessBan b;
    b.vehicle = Ref{mezzo, {}};
    b.cause = causa;
    a.bans.push_back(b);
    return a;
}
AccessLimits alto(double m, std::optional<AccessCause> causa = std::nullopt) {
    AccessLimits a;
    a.max_height_m = m;
    a.height_cause = causa;
    return a;
}
AccessPeriod dal_al(const char* dal, const char* al) {
    AccessPeriod x;
    x.from = g(dal);
    x.to = g(al);
    return x;
}
void sempre(Package& p, const char* codice, const AccessLimits& a) { per_codice(p.places, codice).limits = a; }
void a_periodo(Package& p, const char* codice, const AccessPeriod& x, const AccessLimits& a) {
    PeriodLimits b;
    b.periods = {x};
    b.limits = a;
    per_codice(p.places, codice).period_limits.push_back(b);
}
void scelta(Package& p, const char* scheda, int giro, GiroWay strada, const char* mezzo = nullptr, const char* dal = "2026-09-14", const char* al = nullptr) {
    GiroChoice c;
    c.giro = po::giro_ref(p, scheda, giro);
    c.way = strada;
    if (mezzo) c.vehicle = Ref{mezzo, {}};
    c.from = g(dal);
    if (al) c.to = g(al);
    p.giro_choices.push_back(c);
}
void alto_il_mezzo(Package& p, const char* mezzo, double m) { per_codice(p.vehicles, mezzo).dims.height_m = m; }

struct Avviso {
    std::string scheda, luogo, mezzo, limiti, passano;
    int variante = 0;
    long long scelto = 0, altri = 0;
    std::vector<Day> giorni;
};
std::vector<Avviso> letti(const std::vector<Problem>& v, const std::string& scheda) {
    std::vector<Avviso> out;
    for (const Problem& p : v) {
        if (p.check != Check::VehicleOverPlaceLimits) continue;
        Avviso a;
        a.variante = p.variant;
        for (const Param& x : p.params) {
            if (x.name == "scheda") a.scheda = x.text;
            if (x.name == "luogo") a.luogo = x.text;
            if (x.name == "mezzo") a.mezzo = x.text;
            if (x.name == "limiti") a.limiti = x.text;
            if (x.name == "mezzi") a.passano = x.text;
            if (x.name == "scelto") a.scelto = x.number;
            if (x.name == "altri") a.altri = x.number;
            if (x.name == "giorni") a.giorni = x.days;
        }
        if (scheda.empty() || a.scheda == scheda) out.push_back(a);
    }
    return out;
}
std::vector<Avviso> avvisi(const Package& p, const char* scheda) {
    const Index idx(p);
    std::vector<Problem> v;
    check_access_limits(p, idx, v);
    return letti(v, scheda);
}
// "luogo/mezzo" di ogni avviso, in ordine alfabetico.
std::string coppie(const std::vector<Avviso>& v) {
    std::vector<std::string> t;
    for (const Avviso& a : v) t.push_back(a.luogo + "/" + a.mezzo);
    std::sort(t.begin(), t.end());
    std::string out;
    for (const std::string& x : t) out += (out.empty() ? "" : " ") + x;
    return out;
}
const char* const k911 = "SCH-4000911-1";
const char* const k915 = "SCH-4000915-1";
const char* const k916 = "SCH-4000916-1";

}  // namespace

// I divieti (2e): per la categoria del mezzo e per il suo codice; un divieto per un'altra categoria o un altro mezzo no; tutti e due insieme:
// due limiti nell'elenco, lo stesso divieto scritto due volte (sempre e a periodo) uno, con tutte le cause nell'ordine fisso (D3). Sabotaggi: il
// divieto per categoria ignorato; quello per mezzo ignorato; il divieto uguale contato due volte.
TEST(MezziNeiLuoghi, Divieti) {
    Package p = k028_senza_limiti();
    EXPECT_TRUE(avvisi(p, "").empty());
    sempre(p, "F-CASTELROVO", vieta(VehicleCategory::M2, AccessCause::NoTurningSpace));
    std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(coppie(v), "F-CASTELROVO/ALFA-17");
    EXPECT_EQ(v[0].limiti, "categoria:M2::2");
    EXPECT_EQ(v[0].variante, 0);
    EXPECT_EQ(v[0].scelto, 0);
    sempre(p, "F-CASTELROVO", vieta(VehicleCategory::M3));
    EXPECT_TRUE(avvisi(p, k911).empty());
    sempre(p, "F-CASTELROVO", vieta("ALFA-02"));
    EXPECT_TRUE(avvisi(p, k911).empty());
    sempre(p, "F-CASTELROVO", vieta("ALFA-17", AccessCause::TightBend));
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].limiti, "mezzo:::1");
    AccessLimits due = vieta(VehicleCategory::M2, AccessCause::Other);
    due.bans.push_back(vieta("ALFA-17").bans[0]);
    sempre(p, "F-CASTELROVO", due);
    a_periodo(p, "F-CASTELROVO", dal_al("2026-09-01", "2027-08-31"), vieta(VehicleCategory::M2, AccessCause::NarrowRoad));
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].limiti, "mezzo:::;categoria:M2::0,7");
}

// La regola del supervisore: un divieto M2 vale anche per i mezzi M3, piu' grandi; un divieto M1 solo per M1 (una strada riservata agli autobus), un
// divieto M3 solo per M3. Tutte le coppie; poi le schede: SCH-4000917-1 con ALFA-05 (M3) non passa da un luogo con il solo divieto M2 (il caso
// trovato dall'arbitro) e nessun M3 e' tra i mezzi che passano; SCH-4000911-1 con ALFA-17 (M2) passa con un divieto M3 o M1. Sabotaggi: la regola
// tolta; il divieto M1 valido per i mezzi piu' grandi; il divieto M3 valido per un M2.
TEST(MezziNeiLuoghi, CategoriaPiuGrande) {
    const VehicleCategory tutte[] = {VehicleCategory::M1, VehicleCategory::M2, VehicleCategory::M3};
    const bool vale[3][3] = {{true, false, false}, {false, true, true}, {false, false, true}};   // [divieto][mezzo]
    for (std::size_t d = 0; d < 3; ++d)
        for (std::size_t m = 0; m < 3; ++m) EXPECT_EQ(category_ban_covers(tutte[d], tutte[m]), vale[d][m]) << "divieto M" << d + 1 << ", mezzo M" << m + 1;
    // M3 con il solo divieto M2: non passa, il testo sa che vale perche' il mezzo e' piu' grande; proposti solo gli M1.
    Package p = k028_senza_limiti();
    sempre(p, "F-VALFONDA-PIAZZA", vieta(VehicleCategory::M2, AccessCause::NarrowRoad));
    std::vector<Avviso> v = avvisi(p, "");
    ASSERT_EQ(coppie(v), "F-VALFONDA-PIAZZA/ALFA-05");
    EXPECT_EQ(v[0].scheda, "SCH-4000917-1");
    EXPECT_EQ(v[0].limiti, "categoria:M2:M3:0");
    EXPECT_EQ(v[0].variante, 0);
    EXPECT_EQ(v[0].passano, "ALFA-04");
    EXPECT_EQ(v[0].altri, 0);
    // M2 con il divieto M2: anche qui nessun M3 tra i mezzi che passano.
    p = k028_senza_limiti();
    sempre(p, "F-CASTELROVO", vieta(VehicleCategory::M2));
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].limiti, "categoria:M2::");
    EXPECT_EQ(v[0].passano, "ALFA-04");
    // M2 con il divieto M3: passa; M3: non passa, e tra i mezzi che passano ci sono gli M2.
    p = k028_senza_limiti();
    for (const char* l : {"F-CASTELROVO", "F-VALFONDA-PIAZZA"}) sempre(p, l, vieta(VehicleCategory::M3));
    v = avvisi(p, "");
    ASSERT_EQ(coppie(v), "F-VALFONDA-PIAZZA/ALFA-05");
    EXPECT_EQ(v[0].limiti, "categoria:M3::");
    EXPECT_EQ(v[0].passano, "ALFA-17, ALFA-01, ALFA-02, ALFA-07, ALFA-06");
    EXPECT_EQ(v[0].altri, 2);
    // M2 e M3 con il divieto M1: passano tutti e due.
    p = k028_senza_limiti();
    for (const char* l : {"F-CASTELROVO", "F-VALFONDA-PIAZZA"}) sempre(p, l, vieta(VehicleCategory::M1));
    EXPECT_TRUE(avvisi(p, "").empty());
}

// I divieti M2 e M3 insieme, in qualunque ordine: per un M3 una riga sola con le due categorie e tutte le cause, nell'ordine fisso; per un M2 solo la
// sua. Il divieto M3 sempre e M2 d'inverno: due gruppi, perche' d'estate gli M2 passano e d'inverno no. Sabotaggi: due righe per l'M3; le cause di
// un divieto perse.
TEST(MezziNeiLuoghi, DivietiM2EM3Insieme) {
    AccessLimits m2 = vieta(VehicleCategory::M2, AccessCause::NoTurningSpace), m3 = vieta(VehicleCategory::M3, AccessCause::NarrowRoad);
    for (const bool prima_m3 : {false, true}) {
        Package p = k028_senza_limiti();
        AccessLimits a = prima_m3 ? m3 : m2;
        a.bans.push_back((prima_m3 ? m2 : m3).bans[0]);
        for (const char* l : {"F-CASTELROVO", "F-VALFONDA-PIAZZA"}) sempre(p, l, a);
        std::vector<Avviso> v = avvisi(p, "SCH-4000917-1");
        ASSERT_EQ(v.size(), 1u);
        EXPECT_EQ(v[0].limiti, "categoria:M2+M3::0,2");
        EXPECT_EQ(v[0].passano, "ALFA-04");
        v = avvisi(p, k911);
        ASSERT_EQ(v.size(), 1u);
        EXPECT_EQ(v[0].limiti, "categoria:M2::2");
    }
    Package p = k028_senza_limiti();
    sempre(p, "F-VALFONDA-PIAZZA", m3);
    a_periodo(p, "F-VALFONDA-PIAZZA", ogni_anno(15, 11, 15, 4), m2);
    const std::vector<Avviso> v = letti(check_package(p), "SCH-4000917-1");
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].limiti, "categoria:M3::0");
    EXPECT_TRUE(contiene(v[0].passano, "ALFA-17"));
    EXPECT_EQ(v[1].limiti, "categoria:M2+M3::0,2");
    EXPECT_EQ(v[1].passano, "ALFA-04");
}

// Le misure (2e): ognuna con la sua (quattro valori tutti diversi), uguale alla massima passa, appena sopra no. Sabotaggi: una misura
// confrontata con quella di un'altra; >= al posto di >; la causa di una misura attaccata a un'altra.
TEST(MezziNeiLuoghi, OgniMisura) {
    struct Misura {
        const char* nome;
        double valore;
        std::optional<double> AccessLimits::*max;
        std::optional<AccessCause> AccessLimits::*causa;
        AccessCause c;
        const char* sopra;
    };
    const Misura misure[] = {
        {"lunghezza", 7.0, &AccessLimits::max_length_m, &AccessLimits::length_cause, AccessCause::TightBend, "lunghezza:6990:7000:1"},
        {"larghezza", 2.1, &AccessLimits::max_width_m, &AccessLimits::width_cause, AccessCause::NarrowRoad, "larghezza:2090:2100:0"},
        {"altezza", 2.7, &AccessLimits::max_height_m, &AccessLimits::height_cause, AccessCause::LowHeight, "altezza:2690:2700:4"},
        {"massa", 5.0, &AccessLimits::max_mass_t, &AccessLimits::mass_cause, AccessCause::WeightLimit, "massa:4990:5000:3"}};
    Package p = k028_senza_limiti();
    Dimensions& d = per_codice(p.vehicles, "ALFA-17").dims;
    d.length_m = 7.0;
    d.width_m = 2.1;
    d.height_m = 2.7;
    d.mass_t = 5.0;
    AccessLimits giusti, stretti;
    for (const Misura& m : misure) {
        AccessLimits a;
        a.*m.max = m.valore;
        sempre(p, "F-CASTELROVO", a);
        EXPECT_TRUE(avvisi(p, k911).empty()) << m.nome << ": uguale passa";
        a.*m.max = m.valore - 0.01;
        a.*m.causa = m.c;
        sempre(p, "F-CASTELROVO", a);
        const std::vector<Avviso> v = avvisi(p, k911);
        ASSERT_EQ(v.size(), 1u) << m.nome;
        EXPECT_EQ(v[0].limiti, m.sopra);
        EXPECT_EQ(v[0].variante, 0);
        giusti.*m.max = m.valore;
        stretti.*m.max = m.valore - 0.01;
        stretti.*m.causa = m.c;
    }
    sempre(p, "F-CASTELROVO", giusti);
    EXPECT_TRUE(avvisi(p, k911).empty());
    sempre(p, "F-CASTELROVO", stretti);
    const std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u) << "un avviso solo, con l'elenco";
    EXPECT_EQ(v[0].limiti, "lunghezza:6990:7000:1;larghezza:2090:2100:0;altezza:2690:2700:4;massa:4990:5000:3");
}

// "Non verificabile" (2e): la misura che il luogo limita non e' scritta sul mezzo: variante 2; con una violazione certa insieme: variante 0, con
// tutte e due nell'elenco. Sabotaggio: il mezzo senza la misura trattato come se passasse.
TEST(MezziNeiLuoghi, MisuraMancante) {
    Package p = k028_senza_limiti();
    per_codice(p.vehicles, "ALFA-17").dims = Dimensions{};
    sempre(p, "F-CASTELROVO", alto(3.0, AccessCause::LowHeight));
    std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].variante, 2);
    EXPECT_EQ(v[0].limiti, "altezza:3000::4");
    AccessLimits a = alto(3.0);
    a.bans = vieta(VehicleCategory::M2).bans;
    sempre(p, "F-CASTELROVO", a);
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].variante, 0);
    EXPECT_EQ(v[0].limiti, "altezza:3000::;categoria:M2::");
}

// I limiti a periodo (2d, 2f): ogni anno a cavallo di capodanno, il primo e l'ultimo giorno compresi (lunedi' 16/11 e giovedi' 15/04 di scuola);
// con date precise solo quei giorni, non quelli di un altro anno. Un limite che vale sempre e uno d'inverno: due gruppi di giorni. Sabotaggi: un
// limite a periodo che vale tutto l'anno; 15/11 -> 15/04 letto come vuoto; il primo o l'ultimo giorno escluso.
TEST(MezziNeiLuoghi, Periodi) {
    Package p = k028_senza_limiti();
    a_periodo(p, "F-CASTELROVO", ogni_anno(16, 11, 15, 4), vieta(VehicleCategory::M2));
    std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].giorni.front(), g("2026-11-16"));
    EXPECT_EQ(v[0].giorni.back(), g("2027-04-15"));
    Package q = k028_senza_limiti();
    a_periodo(q, "F-CASTELROVO", dal_al("2027-05-03", "2027-05-14"), vieta(VehicleCategory::M2));
    a_periodo(q, "F-CASTELROVO", dal_al("2025-10-01", "2025-10-31"), vieta("ALFA-17"));
    v = avvisi(q, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].limiti, "categoria:M2::");
    EXPECT_EQ(v[0].giorni.size(), 10u);
    EXPECT_EQ(v[0].giorni.front(), g("2027-05-03"));
    EXPECT_EQ(v[0].giorni.back(), g("2027-05-14"));
    // Sempre l'altezza, d'inverno anche il divieto: d'inverno l'elenco li ha tutti e due.
    alto_il_mezzo(p, "ALFA-17", 2.9);
    sempre(p, "F-CASTELROVO", alto(2.5));
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].limiti, "altezza:2500:2900:");
    EXPECT_EQ(v[1].limiti, "altezza:2500:2900:;categoria:M2::");
    EXPECT_EQ(v[0].giorni.front(), g("2026-09-14"));
    EXPECT_EQ(v[0].giorni.back(), g("2027-06-11"));
    for (Day d : v[0].giorni) EXPECT_TRUE(d < g("2026-11-16") || d > g("2027-04-15"));
    for (Day d : v[1].giorni) EXPECT_TRUE(d >= g("2026-11-16") && d <= g("2027-04-15"));
}

// La stessa misura sempre e d'inverno: vale la piu' bassa di quel giorno, con la sua causa; due gruppi anche se il mezzo non passa mai, perche'
// il limite e' diverso (P6). La stessa misura uguale: tutte e due le cause. Un limite d'inverno piu' largo non toglie quello che vale sempre.
// Sabotaggi: la misura piu' alta invece della piu' bassa; la causa dell'altra.
TEST(MezziNeiLuoghi, StessaMisuraSempreEAPeriodo) {
    Package p = k028_senza_limiti();
    alto_il_mezzo(p, "ALFA-17", 3.1);
    sempre(p, "F-CASTELROVO", alto(3.0, AccessCause::LowHeight));
    a_periodo(p, "F-CASTELROVO", ogni_anno(15, 11, 15, 4), alto(2.5, AccessCause::BadRoad));
    std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].limiti, "altezza:3000:3100:4");
    EXPECT_EQ(v[1].limiti, "altezza:2500:3100:6");
    // Un mezzo da 2,8: passa d'estate, non d'inverno.
    alto_il_mezzo(p, "ALFA-17", 2.8);
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].limiti, "altezza:2500:2800:6");
    Package q = k028_senza_limiti();
    alto_il_mezzo(q, "ALFA-17", 3.1);
    sempre(q, "F-CASTELROVO", alto(3.0, AccessCause::BadRoad));
    a_periodo(q, "F-CASTELROVO", dal_al("2026-09-01", "2027-08-31"), alto(3.0, AccessCause::LowHeight));
    a_periodo(q, "F-CASTELROVO", dal_al("2026-09-01", "2027-08-31"), alto(4.0, AccessCause::Other));
    v = avvisi(q, k911);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].limiti, "altezza:3000:3100:4,6");
}

// I gruppi attraverso check_package (il raggruppamento finale di group_by_days): estate e inverno restano due avvisi, e un gruppo con i giorni non
// di fila e' uno solo. Sabotaggio: il raggruppamento che non guarda l'elenco dei limiti.
TEST(MezziNeiLuoghi, GruppiDopoIlRaggruppamentoFinale) {
    Package p = k028_senza_limiti();
    alto_il_mezzo(p, "ALFA-17", 2.9);
    sempre(p, "F-CASTELROVO", alto(2.5));
    a_periodo(p, "F-CASTELROVO", ogni_anno(15, 11, 15, 4), vieta(VehicleCategory::M2));
    const std::vector<Avviso> v = letti(check_package(p), k911);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].limiti, "altezza:2500:2900:");
    EXPECT_EQ(v[0].giorni.front(), g("2026-09-14"));
    EXPECT_EQ(v[0].giorni.back(), g("2027-06-11"));
    EXPECT_EQ(v[1].limiti, "altezza:2500:2900:;categoria:M2::");
}

// La scelta "mezzo piu' grande" (2b, 2f): il suo mezzo vale solo sulle righe del suo giro. F-PRADELLO e' nel 1o e nel 3o giro: senza scelte un
// avviso solo (lo stesso mezzo due volte), con la scelta sul 3o giro uno per mezzo, e quello della scelta lo dice (P7). Se la scelta scrive il
// mezzo della scheda, vale come mezzo della scheda. Sabotaggi: due avvisi per lo stesso luogo due volte con lo stesso mezzo; uno solo con due
// mezzi; il mezzo della scelta ignorato; applicato a tutti i giri.
TEST(MezziNeiLuoghi, SceltaSulSuoGiro) {
    Package p = k028_senza_limiti();
    AccessLimits a = vieta(VehicleCategory::M2);
    a.bans.push_back(vieta(VehicleCategory::M3).bans[0]);
    for (const char* l : {"F-PRADELLO", "F-CASTELROVO", "F-LAGOBELLO"}) sempre(p, l, a);
    EXPECT_EQ(coppie(avvisi(p, k911)), "F-CASTELROVO/ALFA-17 F-LAGOBELLO/ALFA-17 F-PRADELLO/ALFA-17");
    Package q = p;
    scelta(q, k911, 3, GiroWay::BiggerVehicle, "ALFA-05");
    const std::vector<Avviso> v = avvisi(q, k911);
    EXPECT_EQ(coppie(v), "F-CASTELROVO/ALFA-17 F-LAGOBELLO/ALFA-17 F-PRADELLO/ALFA-05 F-PRADELLO/ALFA-17");
    for (const Avviso& x : v) {
        EXPECT_EQ(x.scelto, x.mezzo == "ALFA-05" ? 1 : 0);
        EXPECT_EQ(x.limiti, x.mezzo == "ALFA-05" ? "categoria:M2+M3::" : "categoria:M2::");
    }
    Package u = p;
    scelta(u, k911, 3, GiroWay::BiggerVehicle, "ALFA-17");
    EXPECT_EQ(coppie(avvisi(u, k911)), coppie(avvisi(p, k911)));
    for (const Avviso& x : avvisi(u, k911)) EXPECT_EQ(x.scelto, 0);
    // Un mezzo ipotetico o di un'altra azienda scritto nella scelta si controlla lo stesso (che non va bene lo dice il K-028).
    for (const char* mezzo : {"ALFA-X30", "BETA-02"}) {
        Package w = p;
        scelta(w, k911, 3, GiroWay::BiggerVehicle, mezzo);
        EXPECT_EQ(coppie(avvisi(w, k911)), std::string("F-CASTELROVO/ALFA-17 F-LAGOBELLO/ALFA-17 F-PRADELLO/ALFA-17 F-PRADELLO/") + mezzo) << mezzo;
    }
}

// La scelta senza mezzo, o con un mezzo che non c'e' nel pacchetto: nessun controllo sulle righe di quel giro (il mezzo non e' deciso). Secondo
// giro e "per ora salgono tutti": il mezzo resta quello della scheda. Sabotaggio: la scelta senza mezzo controllata con il mezzo della scheda.
TEST(MezziNeiLuoghi, SceltaSenzaMezzo) {
    Package p = k028_senza_limiti();
    for (const char* l : {"F-PRADELLO", "F-LAGOBELLO"}) sempre(p, l, vieta(VehicleCategory::M2));
    for (const char* mezzo : {static_cast<const char*>(nullptr), "NON-CE"}) {
        Package q = p;
        scelta(q, k911, 2, GiroWay::BiggerVehicle, mezzo);
        EXPECT_EQ(coppie(avvisi(q, k911)), "F-PRADELLO/ALFA-17") << (mezzo ? mezzo : "senza mezzo");
    }
    for (const GiroWay strada : {GiroWay::SecondGiro, GiroWay::AllBoard}) {
        Package q = p;
        scelta(q, k911, 2, strada);
        EXPECT_EQ(coppie(avvisi(q, k911)), "F-LAGOBELLO/ALFA-17 F-PRADELLO/ALFA-17");
    }
}

// La riga di confine (l'ultima di un giro e la prima del giro dopo, sempre una scuola) si controlla con il mezzo di ogni giro che ne ha uno
// deciso. Andata: la scuola e' in fondo a ogni giro; ritorno: in testa. Sabotaggi: la riga di confine con un mezzo solo (l'ultima riga di un
// giro esclusa, o la prima).
TEST(MezziNeiLuoghi, RigaDiConfine) {
    Package p = k028_senza_limiti();
    AccessLimits a = vieta(VehicleCategory::M2);
    a.bans.push_back(vieta(VehicleCategory::M3).bans[0]);
    sempre(p, "L-PRIM", a);
    Package q = p;
    scelta(q, k911, 1, GiroWay::BiggerVehicle, "ALFA-05");
    EXPECT_EQ(coppie(avvisi(q, k911)), "L-PRIM/ALFA-05 L-PRIM/ALFA-17");
    q = p;
    scelta(q, k911, 1, GiroWay::BiggerVehicle, "ALFA-05");
    scelta(q, k911, 2, GiroWay::BiggerVehicle);
    scelta(q, k911, 3, GiroWay::BiggerVehicle);
    EXPECT_EQ(coppie(avvisi(q, k911)), "L-PRIM/ALFA-05") << "la riga di confine con il solo giro deciso";
    q = p;
    scelta(q, k915, 1, GiroWay::BiggerVehicle);
    scelta(q, k915, 2, GiroWay::BiggerVehicle, "ALFA-05");
    EXPECT_EQ(coppie(avvisi(q, k915)), "L-PRIM/ALFA-05") << "ritorno: la scuola e' la prima riga del 2o giro";
    q = p;
    scelta(q, k915, 2, GiroWay::BiggerVehicle, "ALFA-05");
    EXPECT_EQ(coppie(avvisi(q, k915)), "L-PRIM/ALFA-03 L-PRIM/ALFA-05");
}

// Una scelta vale solo nei suoi giorni: prima e dopo c'e' il mezzo della scheda. Sabotaggio: una scelta che non vale quel giorno applicata lo
// stesso.
TEST(MezziNeiLuoghi, SceltaNeiSuoiGiorni) {
    Package p = k028_senza_limiti();
    AccessLimits a = vieta(VehicleCategory::M2);
    a.bans.push_back(vieta(VehicleCategory::M3).bans[0]);
    sempre(p, "F-CASTELROVO", a);
    scelta(p, k911, 1, GiroWay::BiggerVehicle, "ALFA-05", "2026-10-05", "2026-10-16");
    const std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].mezzo, "ALFA-17");
    EXPECT_EQ(v[1].mezzo, "ALFA-05");
    EXPECT_EQ(v[1].giorni.size(), 10u);
    EXPECT_EQ(v[1].giorni.front(), g("2026-10-05"));
    EXPECT_EQ(v[1].giorni.back(), g("2026-10-16"));
    for (Day d : v[0].giorni) EXPECT_TRUE(d < g("2026-10-05") || d > g("2026-10-16"));
}

// Gli altri casi decisi (2b). Il mezzo della scheda non scritto, non riconosciuto o non piu' nel pacchetto: nessun controllo, ma il giro con una
// scelta che scrive un mezzo si controlla con quello. Una scelta scritta per un altro numero di giri non vale. Con i numeri che non tornano (un
// giro solo) vale solo una scelta scritta per 1 giro, su tutte le righe. Sabotaggi: il mezzo della scelta usato solo se la scheda ha il suo;
// una scelta per piu' giri applicata con i numeri che non tornano.
TEST(MezziNeiLuoghi, StatiDelMezzoENumeroDeiGiri) {
    AccessLimits a = vieta(VehicleCategory::M2);
    a.bans.push_back(vieta(VehicleCategory::M3).bans[0]);
    Package p = k028_senza_limiti();
    for (const char* l : {"F-PRADELLO", "F-LAGOBELLO", "L-PRIM"}) sempre(p, l, a);
    EXPECT_TRUE(avvisi(p, k916).empty()) << "non riconosciuto";
    Package q = p;
    scelta(q, k916, 1, GiroWay::BiggerVehicle, "ALFA-05");
    EXPECT_EQ(coppie(avvisi(q, k916)), "L-PRIM/ALFA-05");
    const auto versione = [](Package& x) -> CardVersion& { return per_codice(x.service_cards, "SCH-4000911-1").versions.at(0); };
    for (const bool scritto : {false, true}) {
        q = p;
        if (scritto) versione(q).card.vehicle->code = "NON-PIU";
        else versione(q).card.vehicle.reset();
        EXPECT_TRUE(avvisi(q, k911).empty()) << scritto;
        scelta(q, k911, 3, GiroWay::BiggerVehicle, "ALFA-05");
        const std::vector<Avviso> v = avvisi(q, k911);
        EXPECT_EQ(coppie(v), "F-PRADELLO/ALFA-05 L-PRIM/ALFA-05") << scritto;
        for (const Avviso& x : v) EXPECT_EQ(x.scelto, 1);
    }
    q = p;
    scelta(q, k911, 3, GiroWay::BiggerVehicle, "ALFA-05");
    q.giro_choices[0].giro.giri = 4;
    EXPECT_EQ(coppie(avvisi(q, k911)), "F-LAGOBELLO/ALFA-17 F-PRADELLO/ALFA-17 L-PRIM/ALFA-17") << "scelta per quattro giri: non vale";
    // I numeri che non tornano: uno scende in meno.
    Package r = p;
    scelta(r, k911, 1, GiroWay::BiggerVehicle, "ALFA-05");
    versione(r).card.stops.back().alighting -= 1;
    ASSERT_EQ(card_giri(versione(r).card, Index(r)).giri.size(), 1u);
    EXPECT_EQ(coppie(avvisi(r, k911)), "F-LAGOBELLO/ALFA-17 F-PRADELLO/ALFA-17 L-PRIM/ALFA-17") << "la scelta per il 1o di 3 giri non vale";
    r.giro_choices[0].giro.giri = 1;
    EXPECT_EQ(coppie(avvisi(r, k911)), "F-LAGOBELLO/ALFA-05 F-PRADELLO/ALFA-05 L-PRIM/ALFA-05") << "una scelta per 1 giro vale su tutte le righe";
}

// Solo i giorni in cui la versione gira e conta: la scheda del committente fino a quando la sostituisce la scheda della ditta accettata, e la
// scheda della ditta da quel giorno. Sabotaggio: i giorni in cui la versione non conta contati lo stesso.
TEST(MezziNeiLuoghi, SchedaDellaDitta) {
    PacchettoInMemoria m = di_::con_la_copia(di_::base(), true);
    m = di_::stato(m, "SD-000001", "mandata", "2026-11-21");
    m = di_::stato(m, "SD-000001", "accettata", "2026-11-25", "2026-11-30");
    Package p = pe::lettura(m).pacchetto;
    for (Place& l : p.places) l.limits.reset();
    sempre(p, "F-CASTELROVO", vieta(VehicleCategory::M2));
    const std::vector<Avviso> c = avvisi(p, k911), d = avvisi(p, "SD-000001");
    ASSERT_EQ(c.size(), 1u);
    ASSERT_EQ(d.size(), 1u);
    EXPECT_EQ(c[0].giorni.front(), g("2026-09-14"));
    EXPECT_EQ(c[0].giorni.back(), g("2026-11-27"));
    EXPECT_EQ(d[0].giorni.front(), g("2026-11-30"));
    EXPECT_EQ(d[0].mezzo, "ALFA-17");
}

// I mezzi che passano (2f): dell'azienda del contratto, diversi da quello dell'avviso, con tutti i limiti rispettati in tutti i giorni del
// gruppo e tutte le misure scritte; dal piu' grande (posti, poi codice); al massimo 5 codici, degli altri il numero. Sabotaggi: un mezzo che non
// rispetta un limite, o senza la misura, o ipotetico, o in prestito solo in una parte dei giorni, proposto; piu' di 5 codici; l'ordine per codice.
TEST(MezziNeiLuoghi, MezziChePassano) {
    Package p = k028_senza_limiti();
    for (Vehicle& m : p.vehicles) {
        m.dims = Dimensions{};
        m.loans.clear();
        if (m.company.code == "ALFA") m.dims.height_m = 2.6;
    }
    alto_il_mezzo(p, "ALFA-17", 2.9);
    alto_il_mezzo(p, "ALFA-02", 2.75);                      // troppo alto
    per_codice(p.vehicles, "ALFA-03").dims.height_m.reset();   // senza la misura
    alto_il_mezzo(p, "BETA-01", 2.0);
    alto_il_mezzo(p, "BETA-02", 2.0);
    sempre(p, "F-CASTELROVO", alto(2.7));
    a_periodo(p, "F-CASTELROVO", ogni_anno(15, 11, 15, 4), alto(2.65));
    // In prestito ad ALFA: BETA-01 tutto l'anno, BETA-02 solo fino a gennaio.
    per_codice(p.vehicles, "BETA-01").loans.push_back(Loan{Ref{"ALFA", {}}, "accordo", g("2026-09-01"), g("2027-08-31"), {}});
    per_codice(p.vehicles, "BETA-02").loans.push_back(Loan{Ref{"ALFA", {}}, "accordo", g("2026-09-01"), g("2027-01-31"), {}});
    std::vector<Avviso> v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 2u);
    for (const Avviso& a : v) {
        EXPECT_EQ(a.passano, "ALFA-05, BETA-01, ALFA-01, ALFA-07, ALFA-06") << "posti 35, 19, 16, 15, 14";
        EXPECT_EQ(a.altri, 1) << "ALFA-04, 4 posti";
    }
    // BETA-02 (41 posti) in prestito in tutti i giorni dei due gruppi: il primo dell'elenco.
    per_codice(p.vehicles, "BETA-02").loans[0].to = g("2027-08-31");
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].passano, "BETA-02, ALFA-05, BETA-01, ALFA-01, ALFA-07");
    EXPECT_EQ(v[0].altri, 2);
    // Un mezzo che passa solo nei giorni di un gruppo e' solo in quello.
    alto_il_mezzo(p, "ALFA-05", 2.68);
    v = avvisi(p, k911);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_TRUE(contiene(v[0].passano, "ALFA-05"));
    EXPECT_FALSE(contiene(v[1].passano, "ALFA-05"));
    // Nessuno passa.
    sempre(p, "F-CASTELROVO", alto(1.5));
    v = avvisi(p, k911);
    ASSERT_FALSE(v.empty());
    EXPECT_EQ(v[0].passano, "");
    EXPECT_EQ(v[0].altri, 0);
}

// I luoghi privati (2c, 2f): si controllano come i pubblici; il consiglio del punto di salita c'e' per ogni luogo privato porta a porta (1 e 3), che
// ci abiti qualcuno delle schede utente o no, e mai per un ricovero o un luogo pubblico (0 e 2). Il testo: mai la nota, l'indirizzo; il nome come
// ogni riferimento. Sabotaggi: i limiti dei luoghi privati ignorati; il consiglio solo per le case delle schede utente; la nota o l'indirizzo
// nel testo.
TEST(MezziNeiLuoghi, LuoghiPrivatiETesti) {
    const Lettura l = pe::lettura(po::pacchetto_k028());
    Package p = k028_senza_limiti();
    Place& c = per_codice(p.places, "F-CASTELROVO");
    c.is_private = true;
    c.type = PlaceType::DoorToDoor;
    c.name = "Casa Inventata";
    c.address = "Via Segreta 9";
    c.note = "Nota segreta";
    AccessLimits a = vieta(VehicleCategory::M2, AccessCause::NoTurningSpace);
    a.bans[0].note = "Nota del divieto";
    a.max_height_m = 2.5;
    a.height_cause = AccessCause::BadRoad;
    sempre(p, "F-CASTELROVO", a);
    ASSERT_TRUE(p.person_cards.empty()) << "nessuna scheda utente: il consiglio c'e' lo stesso";
    const auto testi = [&](const Package& x) {
        const Index idx(x);
        std::vector<Problem> v;
        check_access_limits(x, idx, v);
        std::vector<std::string> out;
        const Presentatore pr(&x, &l.versioni, Visibilita{true, true});
        for (const Problem& y : v)
            if (letti({y}, k911).size() == 1u) out.push_back(pr.messaggio(y));
        return out;
    };
    alto_il_mezzo(p, "ALFA-17", 2.7);
    alto_il_mezzo(p, "ALFA-04", 1.5);   // M1: passa
    std::vector<std::string> t = testi(p);
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(contiene(t[0], "Scheda SCH-4000911-1 (versione 1): il mezzo ALFA-17")) << t[0];
    EXPECT_TRUE(contiene(t[0], " non passa nel luogo F-CASTELROVO")) << t[0];
    EXPECT_TRUE(contiene(t[0], ": altezza massima 2,5 m, il mezzo e' alto 2,7 m (strada dissestata, impraticabile o pericolosa); divieto per la "
                               "categoria M2 (niente spazio per girarsi). Serve un mezzo adatto, o un punto di salita diverso (kzero assegna-punto o "
                               "kzero punto-persona). Mezzi dell'azienda che passano: ALFA-04 (i posti, la pedana e i turni non sono guardati).")) << t[0];
    for (const char* segreto : {"Nota segreta", "Nota del divieto", "Via Segreta"}) EXPECT_FALSE(contiene(t[0], segreto)) << t[0];
    // Un ricovero privato: senza il punto di salita.
    per_codice(p.places, "F-CASTELROVO").type = PlaceType::ExternalShelter;
    t = testi(p);
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(contiene(t[0], "Serve un mezzo adatto. Mezzi dell'azienda che passano: ALFA-04 (")) << t[0];
    // Non verificabile, porta a porta e no.
    per_codice(p.vehicles, "ALFA-17").dims = Dimensions{};
    sempre(p, "F-CASTELROVO", alto(3.0, AccessCause::LowHeight));
    for (Vehicle& m : p.vehicles) m.dims.height_m.reset();
    t = testi(p);
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(contiene(t[0], "non si sa se il mezzo ALFA-17")) << t[0];
    EXPECT_TRUE(contiene(t[0], ": altezza massima 3 m (altezza limitata), l'altezza del mezzo non e' scritta: non verificabile. Scrivere la misura in "
                               "mezzi.json, oppure un mezzo adatto. Nessun mezzo dell'azienda con le misure scritte passa.")) << t[0];
    per_codice(p.places, "F-CASTELROVO").type = PlaceType::DoorToDoor;
    t = testi(p);
    ASSERT_EQ(t.size(), 1u);
    EXPECT_TRUE(contiene(t[0], "oppure un mezzo adatto, o un punto di salita diverso (kzero assegna-punto o kzero punto-persona). Nessun mezzo")) << t[0];
}

// Le parole di ogni limite e di ogni causa, il mezzo della scelta, gli altri mezzi (il testo nel catalogo).
TEST(MezziNeiLuoghi, ParoleDelCatalogo) {
    const auto testo = [](const std::string& limiti, long long scelto, const std::string& mezzi, long long altri) {
        Param x = text_param("limiti", limiti);
        x.kind = Param::Kind::AccessLimits;
        Param giorni = days_param("giorni", g("2026-11-16"));
        const Problem p{Check::VehicleOverPlaceLimits, 0, {},
                        {ref_param("scheda", Element::ServiceCard, "SCH-1"), number_param("versione", 1), ref_param("mezzo", Element::Vehicle, "ALFA-01"),
                         number_param("scelto", scelto), ref_param("luogo", Element::Place, "PAP-900"), giorni, x,
                         number_param("passano", mezzi.empty() ? 0 : 1), text_param("mezzi", mezzi), number_param("altri", altri)}};
        return Presentatore(nullptr, nullptr, Visibilita{}).messaggio(p);
    };
    const std::string t = testo("lunghezza:7500:9500:0;larghezza:2100:2550:1;altezza:3000:3125:4,5;massa:3500:12500:3;mezzo:::2;categoria:M3::6,7", 1,
                                "ALFA-04, ALFA-05", 3);
    EXPECT_TRUE(contiene(t, "il mezzo ALFA-01, scelto per il giro, non passa nel luogo PAP-900,")) << t;
    EXPECT_TRUE(contiene(t, "lunghezza massima 7,5 m, il mezzo e' lungo 9,5 m (strada stretta); larghezza massima 2,1 m, il mezzo e' largo 2,55 m (curva "
                            "o tornante stretto); altezza massima 3 m, il mezzo e' alto 3,125 m (altezza limitata; strada sterrata o ripida); massa "
                            "massima 3,5 t, il mezzo a pieno carico pesa 12,5 t (limite di peso); divieto per questo mezzo (niente spazio per "
                            "girarsi); divieto per la categoria M3 (strada dissestata, impraticabile o pericolosa; altro).")) << t;
    EXPECT_TRUE(contiene(t, "Mezzi dell'azienda che passano: ALFA-04, ALFA-05 e altri 3 (i posti, la pedana e i turni non sono guardati).")) << t;
    EXPECT_TRUE(contiene(testo("mezzo:::", 0, "ALFA-04", 1), "ALFA-04 e un altro (i posti")) << testo("mezzo:::", 0, "ALFA-04", 1);
    // Un divieto M2 per un mezzo M3, e i divieti M2 e M3 insieme: la categoria scritta nel luogo, e che vale anche per i mezzi piu' grandi.
    const std::string m3 = testo("categoria:M2:M3:2", 0, "ALFA-04", 0);
    EXPECT_TRUE(contiene(m3, ": divieto per la categoria M2, che vale anche per i mezzi piu' grandi, M3 (niente spazio per girarsi). Serve")) << m3;
    const std::string insieme = testo("categoria:M2+M3::0,2", 0, "ALFA-04", 0);
    EXPECT_TRUE(contiene(insieme, ": divieto per le categorie M2 e M3 (strada stretta; niente spazio per girarsi). Serve")) << insieme;
    const std::string n = testo("lunghezza:7500::;larghezza:2100::;altezza:3000::;massa:3500::", 0, "", 0);
    EXPECT_TRUE(contiene(n, "la lunghezza del mezzo non e' scritta: non verificabile; larghezza massima 2,1 m, la larghezza del mezzo non e' scritta: non "
                            "verificabile; altezza massima 3 m, l'altezza del mezzo non e' scritta: non verificabile; massa massima 3,5 t, la massa a "
                            "pieno carico del mezzo non e' scritta: non verificabile.")) << n;
}
