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
#include "finestre_prove.hpp"
#include "formato_dati.hpp"
#include "schede_prove.hpp"

using namespace kzero;
using namespace kzero::api;
namespace fi = kzero::prove::finestre;
namespace pe = kzero::prove::persone;
namespace sc = kzero::prove::schede;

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
