// K-Zero - prove dei turni con la loro storia (K-047, punto 1): turni.json versione 2, la versione 1 che si legge ancora con le stesse uscite, e ogni posto che legge un turno
// con la versione di quel giorno, o con tutte. Dati inventati (il demo).
#include <cmath>
#include <set>
#include <sstream>

#include "cassaforte_prove.hpp"
#include "chiusura.hpp"
#include "ditta_prove.hpp"
#include "elenco.hpp"
#include "orari.hpp"
#include "schede_prove.hpp"
#include "testi_liberi.hpp"
#include "turni_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::turni;
using kzero::api::Visibilita;

namespace {

const JsonDati kSempre = nullptr;
JsonDati fino(const char* al) { return {{{"al", al}}}; }
JsonDati da(const char* dal) { return {{{"dal", dal}}}; }

PacchettoInMemoria da_cartella(const std::string& c) {
    const Lettura l = kzero::api::leggi_pacchetto(kzero::api::CartellaSuDisco(std::string(KZERO_SORGENTI) + "/" + c));
    return da_lettura(l);
}
// T-SCUOLA-1 (il pulmino ALFA-01, C-AM-1 dal lunedi' al venerdi' di scuola): dal 1 febbraio con ALFA-07.
PacchettoInMemoria scuola_cambia(const std::function<void(JsonDati&)>& f = {}) {
    return due_versioni(pacchetto_demo(), "T-SCUOLA-1", fino("2027-01-31"), da("2027-02-01"), [&](JsonDati& v) {
        v["mezzo"]["codice"] = "ALFA-07";
        if (f) f(v);
    });
}
std::string sostituisci(std::string t, const std::string& a, const std::string& b) {
    for (std::size_t i = 0; (i = t.find(a, i)) != std::string::npos; i += b.size()) t.replace(i, a.size(), b);
    return t;
}
std::vector<std::string> corse_di(const JsonDati& turno) {
    std::vector<std::string> v;
    if (turno.is_null()) return v;
    for (const JsonDati& e : turno.at("elementi")) v.push_back(e.at("tipo") == "corsa" ? e.at("corsa").get<std::string>() : e.at("attivita").get<std::string>());
    return v;
}
bool c_e(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

}  // namespace

// --- La versione 1 --------------------------------------------------------------------------------------------------------------------------------------------

// Niente si perde nel passaggio: ogni turno della versione 2 e' quello di prima, con le cose del giorno nella sua versione 1. Sabotaggio: un campo non scritto.
TEST(TurniVersioni, DallaVersione1Alla2NonSiPerdeNiente) {
    for (const char* cartella : {"esempi/demo", "esempi/demo-numeri", "tests/esempi/k011-orari", "tests/esempi/k012-servizi"}) {
        PacchettoInMemoria m = da_cartella(cartella);
        cambia(m, "turni.json", [](JsonDati& d) {   // quello che il demo non ha
            JsonDati& t = d["turni"][0];
            t["nome"] = "Primo";
            t["competenze_richieste"] = {"ELETTRICO"};
            for (JsonDati& e : t["elementi"]) e["nota"] = "Una nota";
            for (JsonDati& e : t["elementi"])
                if (e.contains("corsa")) e["assistente"] = "committente";
        });
        const JsonDati prima = documento(m, "turni.json"), dopo = documento(alla_2(m), "turni.json");
        ASSERT_EQ(prima.at("schema_versione"), 1);
        ASSERT_EQ(dopo.at("schema_versione"), 2);
        ASSERT_EQ(prima.at("turni").size(), dopo.at("turni").size());
        for (std::size_t i = 0; i < prima.at("turni").size(); ++i) {
            JsonDati t = dopo.at("turni")[i];
            ASSERT_EQ(t.at("versioni").size(), 1u);
            JsonDati v = t.at("versioni")[0];
            EXPECT_EQ(v.at("numero"), 1);
            v.erase("numero");
            t.erase("versioni");
            t.update(v);
            EXPECT_EQ(t, prima.at("turni")[i]) << cartella;
        }
        EXPECT_EQ(documento(alla_2(alla_2(m)), "turni.json"), dopo);
    }
}

namespace {
std::string in_ordine(const std::string& uscita, bool json) {
    if (json) {
        JsonDati d = JsonDati::parse(uscita);
        std::sort(d["problemi"].begin(), d["problemi"].end());
        return d.dump(1);
    }
    std::multiset<std::string> righe;
    std::istringstream in(uscita);
    for (std::string r; std::getline(in, r);) righe.insert(r);
    std::string t;
    for (const std::string& r : righe) t += r + "\n";
    return t;
}
}  // namespace

// Le uscite sono le stesse con il file della versione 1 e con quello della 2 (le posizioni nei file, a parte). Sabotaggio: un campo letto in un altro posto.
TEST(TurniVersioni, LeUsciteSonoLeStesse) {
    for (const char* cartella : {"esempi/demo", "tests/esempi/k011-orari"}) {
        const PacchettoInMemoria uno = da_cartella(cartella), due = alla_2(uno);
        const auto pulita = [](std::string t) { return sostituisci(std::move(t), "/versioni/0", ""); };
        for (const Visibilita mostra : {Visibilita{false, false}, Visibilita{true, true}})
            for (const bool json : {false, true}) {
                for (const char* d : {"2026-10-15", "2026-11-05", "2026-12-08", "2027-05-01", "2027-06-20"})
                    EXPECT_EQ(giornata(uno, d, json, mostra).uscita, giornata(due, d, json, mostra).uscita) << cartella << " " << d;
                const Cambia mese = [](auto& p) { p.dal = giorno("2026-10-05"); p.al = giorno("2026-11-08"); };
                EXPECT_EQ(leggi(uno, "ore", mese, json, mostra).uscita, leggi(due, "ore", mese, json, mostra).uscita) << cartella;
                // Gli stessi problemi; l'ordine segue la posizione nel file, che qui cambia.
                EXPECT_EQ(in_ordine(leggi(uno, "controlla", {}, json, mostra).uscita, json), in_ordine(pulita(leggi(due, "controlla", {}, json, mostra).uscita), json)) << cartella;
            }
    }
}

// --- La versione di quel giorno ----------------------------------------------------------------------------------------------------------------------------------

// Il piano, la giornata e le ore usano la versione di quel giorno. Sabotaggio: la prima versione per tutti i giorni.
TEST(TurniVersioni, LaVersioneDiQuelGiorno) {
    const PacchettoInMemoria m = due_versioni(pacchetto_demo(), "T-SCUOLA-1", fino("2027-01-31"), da("2027-02-01"), [](JsonDati& v) {
        v["mezzo"]["codice"] = "ALFA-07";
        v["nota"] = "Dal primo febbraio.";
        v["fine"] = "L-MEDIE";
        v["competenze_richieste"] = {"PEDANA"};
        v["elementi"].erase(v["elementi"].begin() + 2);   // senza il rientro
    });
    const JsonDati prima = nella_giornata(m, "2027-01-29", "T-SCUOLA-1"), dopo = nella_giornata(m, "2027-02-01", "T-SCUOLA-1");
    EXPECT_EQ(prima, nella_giornata(pacchetto_demo(), "2027-01-29", "T-SCUOLA-1"));
    EXPECT_EQ(prima.at("mezzo").at("codice"), "ALFA-01");
    EXPECT_EQ(dopo.at("mezzo").at("codice"), "ALFA-07");
    EXPECT_EQ(dopo.at("nota"), "Dal primo febbraio.");
    EXPECT_EQ(dopo.at("luogo_fine").at("codice"), "L-MEDIE");
    EXPECT_EQ(dopo.at("competenze_richieste"), JsonDati({"PEDANA"}));
    EXPECT_EQ(prima.at("elementi").size(), 3u);
    EXPECT_EQ(dopo.at("elementi").size(), 2u);
    EXPECT_EQ(prima.at("giorni_nel_periodo"), dopo.at("giorni_nel_periodo"));   // tutti i giorni del turno, con tutte e due le versioni
    // Con --mezzo, quello di quel giorno.
    const auto con_mezzo = [&](const char* d, const char* mezzo) {
        return JsonDati::parse(leggi(m, "giornata", [&](auto& p) { p.data = giorno(d); p.mezzo = mezzo; }, true).uscita).at("turni").size();
    };
    EXPECT_EQ(con_mezzo("2027-01-29", "ALFA-01"), con_mezzo("2027-01-22", "ALFA-01"));
    EXPECT_EQ(con_mezzo("2027-01-29", "ALFA-01"), con_mezzo("2027-02-05", "ALFA-01") + 1);
    // Anche il mezzo scritto nel turno, quando un'assegnazione del giorno ne mette un altro (il 19 ottobre ALFA-07): quello della versione di quel giorno.
    const PacchettoInMemoria assegnato = due_versioni(pacchetto_demo(), "T-SCUOLA-1", {{{"al", "2026-10-18"}}, {{"dal", "2026-10-21"}}}, {{{"dal", "2026-10-19"}, {"al", "2026-10-20"}}},
                                                      [](JsonDati& v) { v["mezzo"]["codice"] = "ALFA-X30"; });
    const auto c_e_con = [&](const char* mezzo) {
        const JsonDati d = JsonDati::parse(leggi(assegnato, "giornata", [&](auto& p) { p.data = giorno("2026-10-19"); p.mezzo = mezzo; }, true).uscita);
        return std::any_of(d.at("turni").begin(), d.at("turni").end(), [](const JsonDati& t) { return t.at("codice") == "T-SCUOLA-1"; });
    };
    EXPECT_TRUE(c_e_con("ALFA-X30"));
    EXPECT_FALSE(c_e_con("ALFA-01"));
    EXPECT_TRUE(c_e_con("ALFA-07"));
    // Le ore: il rientro dura 13 minuti, e c'e' solo fino a gennaio.
    const Lettura l = lettura(m);
    const Planner piano(l.pacchetto);
    const auto fine = [&](const char* d) {
        for (const ShiftDay& s : piano.day(giorno(d)))
            if (s.shift->code == "T-SCUOLA-1") return s.items.back().end;
        return Minutes(0);
    };
    EXPECT_GT(fine("2027-01-29"), fine("2027-02-01"));
}

// "Solo il martedi'": i giorni della settimana di un periodo, e quelli di un'attivita', senza un calendario nuovo. Sabotaggi: i giorni ignorati, sulla versione e
// sull'attivita'.
TEST(TurniVersioni, SoloIlMartedi) {
    const JsonDati altri = {{{"al", "2027-01-31"}}, {{"dal", "2027-02-01"}, {"giorni", {"lunedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"}}}};
    const JsonDati martedi = {{{"dal", "2027-02-01"}, {"giorni", {"martedi"}}}};
    PacchettoInMemoria m = due_versioni(pacchetto_demo(), "T-SCUOLA-1", altri, martedi, [](JsonDati& v) { v["mezzo"]["codice"] = "ALFA-07"; });
    m = nel_turno(m, "T-SCUOLA-1", [](JsonDati& t) { versione(t, 1)["elementi"][2]["giorni"] = {"mercoledi"}; });
    const auto mezzo = [&](const char* d) { return nella_giornata(m, d, "T-SCUOLA-1").at("mezzo").at("codice").get<std::string>(); };
    EXPECT_EQ(mezzo("2027-01-26"), "ALFA-01");   // martedi' prima
    EXPECT_EQ(mezzo("2027-02-01"), "ALFA-01");   // lunedi'
    EXPECT_EQ(mezzo("2027-02-02"), "ALFA-07");   // martedi'
    EXPECT_EQ(mezzo("2027-02-03"), "ALFA-01");
    EXPECT_FALSE(c_e(corse_di(nella_giornata(m, "2027-02-01", "T-SCUOLA-1")), "VUOTO"));
    EXPECT_TRUE(c_e(corse_di(nella_giornata(m, "2027-02-02", "T-SCUOLA-1")), "VUOTO"));   // la versione 2 non ha i giorni sull'attivita'
    EXPECT_TRUE(c_e(corse_di(nella_giornata(m, "2027-02-03", "T-SCUOLA-1")), "VUOTO"));
}

// serve_a: l'attivita' c'e' solo se gira almeno una delle corse a cui serve, oltre al suo calendario e ai suoi giorni. T-PRIMO: C-LIN-545 gira nei feriali, C-RM-1 solo nei
// giorni di scuola. Sabotaggi: serve_a ignorato; tutte le corse e non almeno una.
TEST(TurniVersioni, ServeA) {
    const auto con = [](const std::vector<std::string>& corse, const char* calendario = "") {
        return nel_turno(pacchetto_demo(), "T-PRIMO", [&](JsonDati& t) {
            for (JsonDati& e : versione(t, 1)["elementi"])
                if (e.value("dalle", "") == "11:40") {
                    e.erase("calendario");
                    e["serve_a"] = corse;
                    if (*calendario) e["calendario"] = calendario;
                }
        });
    };
    const auto c_e_il_vuoto = [](const PacchettoInMemoria& m, const char* d) {
        const JsonDati t = nella_giornata(m, d, "T-PRIMO");
        for (const JsonDati& e : t.at("elementi"))
            if (e.at("inizio") == "11:40") return true;
        return false;
    };
    const char *scuola = "2026-10-15", *vacanza = "2026-12-28";
    EXPECT_TRUE(c_e_il_vuoto(con({"C-RM-1"}), scuola));
    EXPECT_FALSE(c_e_il_vuoto(con({"C-RM-1"}), vacanza));
    EXPECT_TRUE(c_e_il_vuoto(con({"C-RM-1", "C-LIN-545"}), vacanza));   // ne basta una
    EXPECT_FALSE(c_e_il_vuoto(con({"C-RM-1", "C-LIN-545"}, "CAL-SCUOLA-LV"), vacanza));   // il suo calendario vale lo stesso
    EXPECT_EQ(controlla(con({"C-RM-1"})).errori_nei_dati, 0);
}

// Un giorno senza versione il turno non c'e', e dalla chiusura in poi nemmeno: non e' un turno scoperto. Sabotaggi: la chiusura ignorata; un giorno in piu' o in meno.
TEST(TurniVersioni, SenzaVersioneIlTurnoNonCE) {
    PacchettoInMemoria m = nel_turno(pacchetto_demo(), "T-SCUOLA-1", [](JsonDati& t) {
        versione(t, 1)["quando"] = {{{"al", "2026-11-12"}}, {{"dal", "2026-11-17"}}};
        t["chiusura"] = {{"dal", "2027-02-01"}};
    });
    for (const auto& [d, quello] : std::map<std::string, bool>{{"2026-11-12", true}, {"2026-11-13", false}, {"2026-11-16", false}, {"2026-11-17", true}, {"2027-01-29", true}, {"2027-02-01", false}, {"2027-03-01", false}})
        EXPECT_EQ(!nella_giornata(m, d.c_str(), "T-SCUOLA-1").is_null(), quello) << d;
    const Lettura a = lettura(pacchetto_demo()), b = lettura(m);
    const Planner pa(a.pacchetto), pb(b.pacchetto);
    const auto quale = [](const Package& p) -> const Shift& { return *Index(p).shift("T-SCUOLA-1"); };
    int attesi = 0;
    for (Day d = a.pacchetto.manifest.period.from; d <= a.pacchetto.manifest.period.to; ++d)
        attesi += pa.shift_on(quale(a.pacchetto), d) && d < giorno("2027-02-01") && d != giorno("2026-11-13") && d != giorno("2026-11-16");
    EXPECT_EQ(pb.shift_days(quale(b.pacchetto)), attesi);
    EXPECT_LT(attesi, pa.shift_days(quale(a.pacchetto)));
}

// --- Tutte le versioni --------------------------------------------------------------------------------------------------------------------------------------------

// I controlli senza date guardano ogni versione da sola, e dicono quale. Sabotaggio: solo la prima.
TEST(TurniVersioni, IControlliSenzaDateGuardanoOgniVersione) {
    const auto quanti = [](const std::function<void(JsonDati&)>& f, const char* codice) { return controlla(scuola_cambia(f)).quanti(codice); };
    EXPECT_EQ(quanti({}, "K-CTR-054") + quanti({}, "K-CTR-055") + quanti({}, "K-CTR-056") + quanti({}, "K-CTR-059") + quanti({}, "K-CTR-010"), 0);
    EXPECT_EQ(quanti([](JsonDati& v) { v["elementi"][1]["a"] = {{"luogo", "F-STAZIONE"}}; }, "K-CTR-054"), 1);
    EXPECT_EQ(quanti([](JsonDati& v) { std::swap(v["elementi"][0], v["elementi"][1]); }, "K-CTR-055"), 1);
    EXPECT_EQ(quanti([](JsonDati& v) { v["mezzo"] = {{"modo", "nessuno"}}; }, "K-CTR-056"), 1);
    EXPECT_EQ(quanti([](JsonDati& v) { v["elementi"][1]["corsa"] = "C-CHE-NON-C-E"; }, "K-CTR-010"), 1);
    EXPECT_EQ(quanti([](JsonDati& v) { v["calendario"] = "CAL-CHE-NON-C-E"; }, "K-CTR-010"), 1);
    EXPECT_EQ(quanti([](JsonDati& v) { v["elementi"][2]["serve_a"] = {"C-CHE-NON-C-E"}; }, "K-CTR-010"), 1);
    EXPECT_EQ(quanti([](JsonDati& v) { v["competenze_richieste"] = {"CHE-NON-C-E"}; }, "K-CTR-010"), 1);
    // Un orario che finisce prima di cominciare (K-CTR-017 o quello delle attivita').
    EXPECT_GT(controlla(scuola_cambia([](JsonDati& v) { v["elementi"][2]["alle"] = "07:00"; })).errori_nei_dati, controlla(scuola_cambia()).errori_nei_dati);
    // I controlli di un giorno: la versione di quel giorno. Il mezzo da assegnare solo dalla versione 2: l'avviso solo da febbraio.
    const Lettura l = lettura(scuola_cambia([](JsonDati& v) { v["mezzo"] = {{"modo", "da_assegnare"}}; }));
    int uno = 0;
    for (const Problem& p : check_package(l.pacchetto))
        for (const Param& x : p.params)
            if (p.check == Check::ShiftVehicleToAssign && x.kind == Param::Kind::Days) {
                ++uno;
                ASSERT_FALSE(x.days.empty());
                EXPECT_EQ(x.days.front(), giorno("2027-02-01"));
            }
    EXPECT_EQ(uno, 1);
}

// "Questa corsa la usa un turno?" guarda tutte le versioni: una corsa usata solo in una versione vecchia non si toglie (linee, schede del committente, schede della ditta).
// Sabotaggi: solo l'ultima versione, solo la prima.
TEST(TurniVersioni, UnaCorsaUsataSoloInUnaVersioneNonSiToglie) {
    static const PacchettoInMemoria base = con_turno(con_una_linea(pacchetto_demo()), "T-LN", {"C-CL-000001"});
    const auto togli = [](const PacchettoInMemoria& m) { return errore(m, "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; }); };
    const auto altra = [](JsonDati& v) { v["elementi"][0]["corsa"] = "C-LIN-533"; };
    const PacchettoInMemoria vecchia = due_versioni(base, "T-LN", fino("2026-12-31"), da("2027-01-01"), altra);
    C_E(togli(vecchia), "la corsa C-CL-000001 e' usata dal turno T-LN (versione 1)");
    const PacchettoInMemoria nuova = nel_turno(vecchia, "T-LN", [&](JsonDati& t) {
        altra(versione(t, 1));
        versione(t, 2)["elementi"][0]["corsa"] = "C-CL-000001";
    });
    C_E(togli(nuova), "la corsa C-CL-000001 e' usata dal turno T-LN (versione 2)");
    C_E(togli(nel_turno(base, "T-LN", [](JsonDati& t) { versione(t, 1)["calendario"] = "CAL-CL-000001"; })), "il calendario CAL-CL-000001 e' usato dal turno T-LN");
    // Le schede.
    using kzero::prove::schede::pacchetto_con_schede;
    for (const int quale : {1, 2}) {
        const PacchettoInMemoria m = nel_turno(due_versioni(pacchetto_con_schede(), "T-SCUOLA-1", fino("2027-01-31"), da("2027-02-01"), [](JsonDati&) {}), "T-SCUOLA-1",
                                               [&](JsonDati& t) { versione(t, quale)["elementi"].push_back({{"corsa", "C-4000124-1"}, {"a", {{"luogo", "F-CASTELROVO-ALTO"}}}}); });
        Lettura l = lettura(m);
        std::vector<ServiceCard> schede = l.pacchetto.service_cards;
        std::vector<RemovedCardVersions> tolte;
        const CardRemoval r = remove_card(schede, tolte, "SCH-4000124-1", false, "prova", giorno("2026-10-01"), l.pacchetto);
        EXPECT_EQ(r.refusal, CardRemovalRefusal::TripInUse) << quale;
        EXPECT_EQ(r.user, "T-SCUOLA-1");
        EXPECT_EQ(controlla(l).quanti("K-CTR-172"), 1) << quale;   // il pezzo con i km non noti
    }
}

TEST(TurniVersioni, UnaSchedaDellaDittaUsataSoloInUnaVersioneNonSiToglie) {
    namespace ditta = kzero::prove::ditta;
    PacchettoInMemoria m = ditta::con_la_copia(ditta::base(), true);
    m = ditta::stato(ditta::stato(m, "SD-000001", "mandata", "2026-11-21"), "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    const Lettura l = lettura(m);
    Code corsa;
    for (const ServiceCard& s : l.pacchetto.service_cards)
        for (const CardVersion& v : s.versions)
            if (s.code == "SD-000001") corsa = v.trip;
    ASSERT_FALSE(corsa.empty());
    kzero::api::Parametri p = ditta::par("prova", "2026-11-26");
    p.scheda = "SD-000001";
    p.tutte = true;
    const auto togli = [&](const PacchettoInMemoria& x) { return ditta::errore([&] { ditta::passo(x, "togli-scheda-ditta", p); }); };
    const PacchettoInMemoria due = due_versioni(m, "T-RISERVA", fino("2027-01-31"), da("2027-02-01"), [](JsonDati&) {});
    EXPECT_EQ(togli(due), "");
    // K-048 (P9): nominata da un preavviso, nemmeno.
    kzero::api::Parametri q = par("2026-11-26");
    q.corse = "SD-000001";
    q.dal = giorno("2026-11-30");
    q.al = giorno("2026-12-04");
    const PacchettoInMemoria nominata = da_lettura(kzero::api::preavviso_su(*kzero::api::trova_comando("nuovo-preavviso"), q, lettura(due), {"motivo: Neve"}).nuova);
    C_E(togli(nominata), "la scheda SD-000001 e' nel preavviso 1 (corse che potrebbero non farsi): prima kzero togli-preavviso --numeri \"1\"");
    for (const int quale : {1, 2})
        C_E(togli(nel_turno(due, "T-RISERVA", [&](JsonDati& t) { versione(t, quale)["elementi"].push_back({{"corsa", corsa}}); })), "la corsa " + corsa);
}

// Le aziende senza norme (K-CTR-052) guardano ogni versione; le corse senza km (K-CTR-102) solo quelle con le date dentro il periodo del pacchetto.
TEST(TurniVersioni, MezzoEKmDiOgniVersione) {
    const auto riserva = [](const JsonDati& quando) {
        return due_versioni(pacchetto_demo(), "T-RISERVA", fino("2026-12-31"), quando, [](JsonDati& v) { v["mezzo"] = {{"modo", "preciso"}, {"codice", "ALFA-01"}}; });
    };
    PacchettoInMemoria m = riserva(da("2027-01-01"));
    cambia(m, "turni.json", [](JsonDati& d) {   // resta solo T-RISERVA: la versione 1 senza mezzo, la 2 con
        const JsonDati r = per_codice_json(d["turni"], "T-RISERVA");
        d["turni"] = JsonDati::array({r});
    });
    Lettura l = lettura(m);
    Package& p = l.pacchetto;
    for (CompanySettings& s : p.company_settings) s.norms.reset();
    for (Vehicle& v : p.vehicles) {
        v.use.reset();
        v.use_authorizations.clear();
    }
    for (Person& x : p.persons) x.licences.clear();
    const auto senza_norme = [&] {
        int n = 0;
        for (const Problem& x : check_package(p)) n += x.check == Check::CompanyWithoutNorms;
        return n;
    };
    EXPECT_EQ(senza_norme(), 1);
    p.shifts[0].versions.pop_back();
    EXPECT_EQ(senza_norme(), 0);

    const auto senza_km = [](const JsonDati& quando) {
        PacchettoInMemoria x = due_versioni(pacchetto_demo(), "T-RISERVA", JsonDati::array({{{"dal", "2026-09-01"}, {"al", "2027-08-31"}}}), quando, [](JsonDati& v) {
            v["mezzo"] = {{"modo", "preciso"}, {"codice", "ALFA-01"}};
            v["elementi"] = JsonDati::array({{{"corsa", "C-SENZA-KM"}}});
        });
        cambia(x, "corse.json", [](JsonDati& d) {
            JsonDati c = per_codice_json(d["corse"], "C-PRIVATO");
            c["codice"] = "C-SENZA-KM";
            c.erase("km_totali");
            for (JsonDati& y : c["passaggi"]) y.erase("km");
            d["corse"].push_back(c);
        });
        return controlla(x).quanti("K-CTR-102");
    };
    EXPECT_EQ(senza_km(da("2027-09-01")), senza_km(da("2028-01-01")));
    EXPECT_EQ(senza_km(da("2027-08-31")), senza_km(da("2027-09-01")) + 1);
}

// K-CTR-257: quello che nessun comando puo' scrivere, una variante alla volta, e un problema solo per lo stesso fatto. Sabotaggi: ogni variante.
TEST(TurniVersioni, LaStoriaCambiataAMano) {
    const auto dice = [](const std::function<void(JsonDati&)>& f) {
        const PacchettoInMemoria m = nel_turno(scuola_cambia(), "T-SCUOLA-1", f);
        std::string t;
        const kzero::prove::linee::Controllo c = controlla(m);
        for (const std::string& x : c.messaggi)
            if (contiene(x, "K-CTR-257")) t += x + "\n";
        std::string quali;
        for (const auto& [k, n] : c.codici)
            if (contiene(k, "K-CTR-257") || contiene(k, "K-CTR-010")) quali += k + " x" + std::to_string(n) + "\n";
        return quali + t;
    };
    EXPECT_EQ(dice([](JsonDati&) {}), "");
    std::string t = dice([](JsonDati& t) { versione(t, 2)["quando"] = da("2027-01-25"); });
    C_E(t, "K-CTR-257 v0 x1");
    C_E(t, "Turno T-SCUOLA-1 (Scuola 1): le versioni 1 e 2 valgono tutte e due dal 2027-01-25 al 2027-01-29 (5 giorni)");
    // Due calendari che non si toccano: le stesse date non sono un errore.
    EXPECT_EQ(dice([](JsonDati& t) {
        versione(t, 1).erase("quando");
        versione(t, 2).erase("quando");
        versione(t, 2)["calendario"] = "CAL-SAB-FER";
        versione(t, 2)["elementi"].erase(versione(t, 2)["elementi"].begin() + 1);
    }), "");
    t = dice([](JsonDati& t) { versione(t, 2)["quando"] = {{{"dal", "2027-05-01"}, {"al", "2027-04-01"}}, {{"dal", "2027-02-01"}, {"al", "2027-02-28"}}}; });
    C_E(t, "K-CTR-257 v1 x1");
    C_E(t, "un periodo comincia il 2027-05-01 e finisce il 2027-04-01");
    EXPECT_FALSE(contiene(t, "v4"));
    t = dice([](JsonDati& t) {
        versione(t, 2)["numero"] = 1;
        t["versioni"][1].erase("nata_da");
    });
    C_E(t, "K-CTR-257 v2 x1");
    C_E(t, "il numero 1 e' di due versioni");
    t = dice([](JsonDati& t) { versione(t, 2)["elementi"][2]["serve_a"] = {"C-LIN-533"}; });
    C_E(t, "K-CTR-257 v3 x1");
    C_E(t, "un'attivita' serve alla corsa C-LIN-533");
    t = dice([](JsonDati& t) { versione(t, 2)["elementi"][2]["serve_a"] = {"C-CHE-NON-C-E"}; });   // la dice K-CTR-010
    EXPECT_FALSE(contiene(t, "K-CTR-257"));
    C_E(t, "K-CTR-010 v0 x1");
    t = dice([](JsonDati& t) { versione(t, 2)["quando"] = {{{"dal", "2027-02-01"}, {"al", "2027-03-31"}}, {{"dal", "2027-03-15"}}}; });
    C_E(t, "K-CTR-257 v4 x1");
    EXPECT_EQ(dice([](JsonDati& t) {   // gli stessi giorni, ma mai lo stesso giorno della settimana
        versione(t, 2)["quando"] = {{{"dal", "2027-02-01"}, {"giorni", {"martedi"}}}, {{"dal", "2027-02-01"}, {"giorni", {"giovedi"}}}};
    }), "");
    for (const int madre : {2, 3, 7}) {
        t = dice([&](JsonDati& t) { versione(t, 2)["nata_da"] = madre; });
        C_E(t, "K-CTR-257 v5 x1");
        C_E(t, "e' nata dalla versione " + std::to_string(madre));
    }
    // I comandi su un turno con un errore nella storia si fermano, e dicono quale; gli altri turni si cambiano lo stesso.
    const PacchettoInMemoria rotto = nel_turno(scuola_cambia(), "T-SCUOLA-1", [](JsonDati& t) { versione(t, 2)["nata_da"] = 7; });
    C_E(errore_turno(rotto, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-03-01"), {"nota: X"}), "il turno ha gia' un errore nella sua storia (K-CTR-257");
    EXPECT_NO_THROW(passo_turno(rotto, "cambia-turno", riga("--turno T-RISERVA --dal 2027-03-01"), {"nota: X"}));
}

// --- Quello che le linee dicono dei turni ---------------------------------------------------------------------------------------------------------------------------

// Il consiglio guarda le versioni che valgono nei giorni della corsa, e dice quale. Sabotaggi: tutte le versioni, o solo la prima.
TEST(TurniVersioni, IlConsiglioDelleLineeGuardaLaVersioneGiusta) {
    static const PacchettoInMemoria base = con_turno(con_una_linea(pacchetto_demo()), "T-LN", {"C-CL-000001"});
    const PacchettoInMemoria m = due_versioni(base, "T-LN", fino("2026-12-31"), da("2027-01-01"), [](JsonDati& v) { v["nota"] = "Da gennaio"; });
    const auto cambia_corsa = [](const char* dal) { return [=](auto& p) { p.corsa = "CL-000001"; p.dal = giorno(dal); }; };
    const std::vector<std::string> prima = {"orario: F-STAZIONE 06:01"};
    std::string u = passo(m, "cambia-corsa-linea", cambia_corsa("2027-02-01"), prima).uscita;
    C_E(u, "nel turno T-LN (versione 2) aggiungi la corsa C-CL-000001-V2");
    NON_C_E(u, "T-LN (versione 1)");
    u = passo(m, "cambia-corsa-linea", cambia_corsa("2026-11-02"), prima).uscita;
    C_E(u, "nel turno T-LN (versione 1) aggiungi");
    C_E(u, "nel turno T-LN (versione 2) aggiungi");
    // Con una versione sola i testi restano quelli di sempre.
    u = passo(alla_2(base), "cambia-corsa-linea", cambia_corsa("2027-02-01"), prima).uscita;
    EXPECT_EQ(u, passo(base, "cambia-corsa-linea", cambia_corsa("2027-02-01"), prima).uscita);
    C_E(u, "nel turno T-LN aggiungi");
    // Una deviazione, un'interruzione, una data aggiunta di marzo: la versione 2, che adesso non ha la corsa.
    const PacchettoInMemoria senza = nel_turno(m, "T-LN", [](JsonDati& t) { versione(t, 2)["elementi"][0]["corsa"] = "C-LIN-533"; });
    const auto deviazione = [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-03-01"); p.al = giorno("2027-03-05"); };
    const auto ferma = [](auto& p) { p.corse = "CL-000001"; p.dal = giorno("2027-03-01"); p.al = giorno("2027-03-05"); p.decisa_da = "causa_esterna"; };
    const std::vector<std::string> righe = {"motivo: Lavori", "orario: F-STAZIONE 05:58"}, neve = con_conferma("Neve");
    C_E(passo(m, "nuova-deviazione", deviazione, righe).uscita, "nel turno T-LN (versione 2) aggiungi la corsa C-CL-000001-D1");
    NON_C_E(passo(senza, "nuova-deviazione", deviazione, righe).uscita, "T-LN");
    C_E(passo(m, "interrompi-corse", ferma, neve).uscita, "nel turno T-LN la corsa C-CL-000001 delle 06:03 NON SI FA");
    NON_C_E(passo(senza, "interrompi-corse", ferma, neve).uscita, "T-LN");
    // Una domenica in piu': il turno quel giorno non c'e', o fa una versione che non ha la corsa.
    const auto data_in_piu = [](auto& p) { p.corsa = "CL-000001"; p.date = "2027-03-07"; };
    const std::vector<std::string> fiera = {"motivo: Fiera"};
    C_E(passo(m, "aggiungi-date-corsa", data_in_piu, fiera).uscita, "il 2027-03-07 il turno T-LN, che ha la corsa C-CL-000001 nella versione 2, non c'e'");
    C_E(passo(senza, "aggiungi-date-corsa", data_in_piu, fiera).uscita, "Nessun turno ha la corsa C-CL-000001");
    C_E(passo(base, "aggiungi-date-corsa", data_in_piu, fiera).uscita, "non c'e' (calendario CAL-FERIALI): aggiungere quel giorno al suo calendario");
    // T3: il turno finisce proprio quel giorno: non c'e' gia' piu', e la corsa non la fa nessuno. Se finisce il giorno dopo, invece, lo si dice. Sabotaggio: il giorno della fine contato.
    const auto finisce = [&](const char* dal) {
        return passo(passo_turno(m, "fine-turno", riga(std::string("--turno T-LN --dal ") + dal)).m, "aggiungi-date-corsa", data_in_piu, fiera).uscita;
    };
    C_E(finisce("2027-03-07"), "Nessun turno ha la corsa C-CL-000001: il 2027-03-07 non la fa nessuno");
    NON_C_E(finisce("2027-03-07"), "T-LN");
    C_E(finisce("2027-03-08"), "il 2027-03-07 il turno T-LN, che ha la corsa C-CL-000001 nella versione 2, non c'e'");
}

// M2: il viaggio a vuoto che serve solo alla corsa di prima, nei giorni della deviazione (o della versione nuova) non c'e' piu': il consiglio lo dice, con la corsa da scrivere. Le due strade
// si seguono fino in fondo. Sabotaggi: non detto per la deviazione; per la versione nuova; detto anche se l'attivita' resta per un'altra corsa.
TEST(TurniVersioni, IlConsiglioDelleLineeDiceChiServeALei) {
    const auto con_vuoto = [](const std::vector<std::string>& serve) {
        PacchettoInMemoria x = con_una_linea(pacchetto_demo());
        cambia(x, "corse.json", [](JsonDati& d) {   // una corsa che nessun turno fa
            JsonDati c = per_codice_json(d["corse"], "C-LIN-537");
            c["codice"] = "C-ALTRA";
            d["corse"].push_back(c);
        });
        return nel_turno(con_turno(x, "T-LN", {"C-CL-000001", "C-ALTRA"}), "T-LN", [&](JsonDati& t) {
            JsonDati& e = versione(t, 1)["elementi"];
            e.insert(e.begin(), JsonDati({{"attivita", "VUOTO"}, {"luogo", "L-RIMESSA-ALFA"}, {"verso", "F-STAZIONE"}, {"dalle", "05:50"}, {"alle", "05:58"}, {"km_vuoti", 1}, {"serve_a", serve}}));
            versione(t, 1)["inizio"] = "L-RIMESSA-ALFA";
        });
    };
    const PacchettoInMemoria m = con_vuoto({"C-CL-000001"});
    const auto deviazione = [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-03-01"); p.al = giorno("2027-03-05"); };
    const auto nuova = [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-02-01"); };
    const std::vector<std::string> righe = {"motivo: Lavori", "orario: F-STAZIONE 06:01"}, prima = {"orario: F-STAZIONE 06:01"};
    const Passo d = passo(m, "nuova-deviazione", deviazione, righe), v = passo(m, "cambia-corsa-linea", nuova, prima);
    C_E(d.uscita, "serve agli altri giorni. L'attivita' VUOTO 05:50 serve solo a C-CL-000001: in quei giorni non c'e'; scriverne una per C-CL-000001-D1, o aggiungerla a \"serve a\"");
    C_E(v.uscita, "serve ai giorni prima del 2027-02-01. L'attivita' VUOTO 05:50 serve solo a C-CL-000001: dal 2027-02-01 non c'e'; scriverne una per C-CL-000001-V2, o aggiungerla a \"serve a\"");
    const auto vuoti = [](const PacchettoInMemoria& x, const char* quando) {
        int n = 0;
        const JsonDati del_giorno = nella_giornata(x, quando, "T-LN");
        for (const JsonDati& e : del_giorno.at("elementi")) n += e.value("attivita", "") == "VUOTO";
        return n;
    };
    for (const auto& [p, corsa, quando] : {std::make_tuple(d, "C-CL-000001-D1", "2027-03-02"), std::make_tuple(v, "C-CL-000001-V2", "2027-02-02")}) {
        const std::string aggiungi = std::string("aggiungi corsa: ") + corsa, com_e = "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:50-05:58 / km vuoti 1 / serve a ";
        const auto scrivi = [&, &p = p](const std::vector<std::string>& r) { return passo_turno(p.m, "correggi-turno", riga("--turno T-LN --versione 1"), r).m; };
        EXPECT_EQ(vuoti(scrivi({aggiungi}), quando), 0) << corsa;   // senza seguirlo, il viaggio a vuoto sparisce
        EXPECT_EQ(vuoti(scrivi({aggiungi, "aggiungi " + com_e + corsa}), quando), 1) << corsa;
        EXPECT_EQ(vuoti(scrivi({aggiungi, "sostituisci VUOTO 05:50: " + com_e + "C-CL-000001, " + corsa}), quando), 1) << corsa;
        EXPECT_EQ(vuoti(scrivi({aggiungi, "sostituisci VUOTO 05:50: " + com_e + "C-CL-000001, " + corsa}), "2027-01-12"), 1) << corsa;   // e i giorni di prima resta
    }
    // Serve anche a una corsa che quei giorni gira: l'attivita' resta, e non si dice niente. A una che non gira: si dice.
    NON_C_E(passo(con_vuoto({"C-CL-000001", "C-ALTRA"}), "nuova-deviazione", deviazione, righe).uscita, "VUOTO");
    NON_C_E(passo(con_vuoto({"C-CL-000001", "C-ALTRA"}), "cambia-corsa-linea", nuova, prima).uscita, "VUOTO");
    PacchettoInMemoria sabato = con_vuoto({"C-CL-000001", "C-ALTRA"});
    cambia(sabato, "corse.json", [](JsonDati& x) { per_codice_json(x["corse"], "C-ALTRA")["calendario"] = "CAL-SAB-FER"; });
    C_E(passo(sabato, "nuova-deviazione", deviazione, righe).uscita, "L'attivita' VUOTO 05:50 serve a C-CL-000001, C-ALTRA: in quei giorni, se non gira nessuna di loro, non c'e'; scriverne una per C-CL-000001-D1");
}

// --- Testi, codici, cassaforte -----------------------------------------------------------------------------------------------------------------------------------------

// Un nome di persona in una nota si trova in ogni versione; un falso allarme scritto per turni[].nota vale anche per la nota della versione, e al contrario (P10).
TEST(TurniVersioni, ITestiLiberiDiOgniVersione) {
    PacchettoInMemoria m = scuola_cambia([](JsonDati& v) { v["nota"] = "Chiedere a Rossi Anna"; });
    cambia(m, "persone.json", [](JsonDati& d) { per_codice_json(d["persone"], "P-A")["nome"] = "Rossi Anna"; });
    const auto avvisi = [](const PacchettoInMemoria& x) {
        std::vector<std::string> dove;
        for (const Problem& p : kzero::api::controlla_testi_liberi(lettura(x)))
            if (p.where.file == "turni.json" || p.where.file == "pacchetto.json") dove.push_back(p.where.file + " " + p.where.pointer);
        return dove;
    };
    ASSERT_EQ(avvisi(m).size(), 1u);
    EXPECT_TRUE(contiene(avvisi(m)[0], "/versioni/1/nota")) << avvisi(m)[0];
    const auto spento = [](PacchettoInMemoria x, const char* campo) {
        cambia(x, "pacchetto.json", [&](JsonDati& d) {
            d["falsi_allarmi"].push_back({{"controllo", "K-CTR-136"}, {"file", "turni.json"}, {"campo", campo}, {"elemento", "T-SCUOLA-1"}, {"testo", "Chiedere a Rossi Anna"},
                                          {"motivo", "E' un'altra persona"}, {"quando", "2026-09-01"}});
        });
        return x;
    };
    EXPECT_TRUE(avvisi(spento(m, "turni[].nota")).empty());
    EXPECT_TRUE(avvisi(spento(m, "turni[].versioni[].nota")).empty());
    PacchettoInMemoria uno = pacchetto_demo();   // la versione 1 del file, con il campo della 2
    uno.file["persone.json"] = m.file["persone.json"];
    cambia(uno, "turni.json", [](JsonDati& d) { per_codice_json(d["turni"], "T-SCUOLA-1")["nota"] = "Chiedere a Rossi Anna"; });
    EXPECT_EQ(avvisi(uno).size(), 1u);
    EXPECT_TRUE(avvisi(spento(uno, "turni[].versioni[].nota")).empty());
}

// I codici tolti, e quelli visti e poi tolti a mano, restano occupati. Sabotaggio: codici_visti non letto.
TEST(TurniVersioni, ICodiciChePrimaCErano) {
    PacchettoInMemoria m = alla_2(pacchetto_demo());
    cambia(m, "turni.json", [](JsonDati& d) {
        d["tolti"] = JsonDati::array({{{"elemento", "T-TOLTO"}, {"data", "2026-10-01"}, {"riferimento", "prova"}, {"utente", "TITOLARE"}}});
        d["codici_visti"] = {"T-PRIMO", "T-TOLTO-A-MANO"};
    });
    const Lettura l = lettura(m);
    const std::set<Code> tutti = all_codes(l.pacchetto, true);
    for (const char* c : {"T-PRIMO", "T-TOLTO", "T-TOLTO-A-MANO"}) EXPECT_TRUE(tutti.count(c)) << c;
    EXPECT_EQ(kzero::api::turni::documento(l.pacchetto), documento(m, "turni.json"));
}

// Le competenze di due versioni (dato particolare) si legano al numero, mai alla posizione: chiuso, con le versioni scambiate di posto e cambiate nel file, e riaperto, ognuna ha
// le sue. Sabotaggio: la chiave tolta dallo schema.
TEST(TurniVersioni, LeCompetenzeDiDueVersioniNonSiScambiano) {
    namespace fs = std::filesystem;
    using kzero::prove::AmbienteDiProva;
    using kzero::prove::CartellaDiLavoro;
    const auto comando = [](const std::vector<std::string>& a) { return kzero::prove::comando(a); };
    const PacchettoInMemoria m = nel_turno(scuola_cambia([](JsonDati& v) { v["competenze_richieste"] = {"PEDANA"}; }), "T-SCUOLA-1",
                                           [](JsonDati& t) { versione(t, 1)["competenze_richieste"] = {"ELETTRICO"}; });
    CartellaDiLavoro lavoro;
    AmbienteDiProva amb;
    fs::create_directories(lavoro / "chiaro");
    const auto scrivi = [](const fs::path& f, const std::string& t) {
        std::FILE* out = std::fopen(f.c_str(), "wb");
        std::fwrite(t.data(), 1, t.size(), out);
        std::fclose(out);
    };
    const auto leggi_file = [](const fs::path& f) { return kzero::api::leggi_file_esterno(f, 1u << 24).testo; };
    for (const auto& [f, t] : m.file) scrivi(lavoro / "chiaro" / f, t);
    const std::string pw = "una password di prova lunga";
    amb.password = {pw};
    comando({"chiudi", (lavoro / "chiaro").string(), "--scrivi", (lavoro / "chiuso").string(), "--utente", "A", "--conservazione", "2099-12-31"});
    const fs::path turni = lavoro / "chiuso" / "turni.json";
    EXPECT_FALSE(contiene(leggi_file(turni), "PEDANA"));
    JsonDati d = JsonDati::parse(leggi_file(turni));
    JsonDati& vv = per_codice_json(d["turni"], "T-SCUOLA-1")["versioni"];
    std::swap(vv[0], vv[1]);
    for (JsonDati& v : vv) v["nota"] = "Cambiata a mano nel file";   // si legano al numero, non al resto del contenuto
    scrivi(turni, kzero::api::chiusura::testo_file(d));
    const auto esportate = [&](const char* dove) {
        amb.password = {pw};
        comando({"esporta", (lavoro / "chiuso").string(), "--scrivi", (lavoro / dove).string(), "--utente", "A"});
        JsonDati e = JsonDati::parse(leggi_file(lavoro / dove / "turni.json"));
        JsonDati t = per_codice_json(e["turni"], "T-SCUOLA-1");
        EXPECT_EQ(versione(t, 1).at("competenze_richieste"), JsonDati({"ELETTRICO"})) << dove;
        EXPECT_EQ(versione(t, 2).at("competenze_richieste"), JsonDati({"PEDANA"})) << dove;
    };
    esportate("uscita");
    amb.password = {pw};
    comando({"richiudi", (lavoro / "uscita").string(), "--scrivi", (lavoro / "chiuso").string(), "--utente", "A"});
    esportate("uscita2");
}
