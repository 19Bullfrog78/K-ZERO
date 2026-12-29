// K-Zero - prove dei cambi temporanei delle linee nei dati (K-046, punto 1): deviazioni, interruzioni e date aggiunte di linee.json versione 2, la
// regola del giorno (LineDays) contro i calendari scritti nei file, e gli altri comandi delle linee con dei cambi temporanei. I comandi che li scrivono
// sono in test_linee_temporanei_comandi.cpp. Dati inventati.
//
// CAL-FERIALI: lunedi' - sabato senza le feste; la corsa CL-000001 gira dal lunedi' al venerdi', la CL-000002 il sabato.
#include <gtest/gtest.h>

#include "linee_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

#define C_E(testo, x) EXPECT_TRUE(contiene(testo, x)) << "manca \"" << (x) << "\" in:\n" << (testo)
#define NON_C_E(testo, x) EXPECT_FALSE(contiene(testo, x)) << "c'e' \"" << (x) << "\" in:\n" << (testo)

const PacchettoInMemoria& due() {
    static const PacchettoInMemoria m = con_registro(pacchetto_demo(), due_linee());
    return m;
}
// Cosa dice la regola: la corsa (corse.json) che gira quel giorno, o niente.
std::string regola(const LineDays& g, Day d) {
    const LineDay x = g.on(d);
    return !x.runs() ? std::string() : x.deviation ? x.deviation->trip : x.version->trip;
}
// La regola del nucleo e i calendari dei file dicono la stessa cosa ogni giorno, per le corse e per il servizio di ogni linea; mai due corse insieme.
void uguali_ogni_giorno(const PacchettoInMemoria& m, const std::string& quale) {
    const Lettura l = lettura(m);
    const Index idx(l.pacchetto);
    const LineRegister& r = l.pacchetto.line_register;
    std::map<Code, std::set<Day>> linee;
    for (const LineTrip& t : r.trips) {
        const LineDays g(t, idx);
        for (Day d = giorno("2026-08-15"); d <= giorno("2027-09-15"); ++d) {
            const std::string atteso = regola(g, d);
            ASSERT_EQ(gira(l, t.code, d), atteso) << quale << ", " << t.code << " il " << text_from_day(d);
            if (atteso.empty()) continue;
            const LineDay x = g.on(d);
            for (const LinePart& p : x.deviation ? x.deviation->lines : x.version->lines) linee[p.line.code].insert(d);
        }
    }
    for (const ServiceLine& x : r.lines) {
        const Calendar* k = idx.calendar(x.calendar);
        if (!k) continue;
        for (Day d = giorno("2026-08-15"); d <= giorno("2027-09-15"); ++d)
            ASSERT_EQ(calendar_active(*k, d, idx), linee[x.code].count(d) > 0) << quale << ", linea " << x.code << " il " << text_from_day(d);
    }
}
void nessun_errore(const PacchettoInMemoria& m, const std::string& quale) {
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << quale << "\n" << c.testo();
    for (const char* x : {"K-CTR-013", "K-CTR-014", "K-CTR-015", "K-CTR-251", "K-CTR-254"}) EXPECT_EQ(c.quanti(x), 0) << quale << "\n" << c.testo();
}
JsonDati calendario(const PacchettoInMemoria& m, const std::string& codice) {
    JsonDati d = documento(m, "calendari.json");
    return per_codice_json(d["calendari"], codice);
}

}  // namespace

// Un caso scritto a mano, con dentro tutto: ogni giorno detto nel commento.
TEST(LineeTemporanei, LaRegolaDelGiorno) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-18"),                                                       // due settimane
                        deviazione(t, 2, 1, "2027-02-01", "2027-03-31", [](LineDeviation& d) {
                            d.days = giorni({Weekday::Thursday});                                                              // solo il giovedi'
                            d.stops[2].time = ora("06:25");
                        }),
                        deviazione(t, 3, 1, "2027-05-03", "")};                                                                // aperta
        t.interruptions = {interruzione("2026-10-14", "2026-10-15"), interruzione("2027-06-01", "2027-06-30")};
        t.extra_days = {data_aggiunta("2026-10-11"), data_aggiunta("2026-09-27"), data_aggiunta("2027-03-07"), data_aggiunta("2026-10-07"), data_aggiunta("2026-12-08"),
                        data_aggiunta("2027-07-04")};
    });
    const Lettura l = lettura(m);
    const auto e = [&](const char* d) { return gira(l, "CL-000001", giorno(d)); };
    EXPECT_EQ(e("2026-10-02"), "C-CL-000001");      // l'ultimo giorno prima della deviazione
    EXPECT_EQ(e("2026-10-05"), "C-CL-000001-D1");   // il primo
    EXPECT_EQ(e("2026-10-16"), "C-CL-000001-D1");   // l'ultimo in cui gira (il 18 e' domenica)
    EXPECT_EQ(e("2026-10-19"), "C-CL-000001");      // il primo dopo
    EXPECT_EQ(e("2026-10-11"), "C-CL-000001-D1");   // una domenica aggiunta durante la deviazione: la strada e' chiusa anche quel giorno
    EXPECT_EQ(e("2026-10-10"), "");                 // il sabato no
    EXPECT_EQ(e("2026-09-27"), "C-CL-000001");      // una domenica aggiunta senza deviazione
    EXPECT_EQ(e("2026-10-07"), "C-CL-000001-D1");   // aggiunta dove girava gia': non cambia niente
    EXPECT_EQ(e("2026-12-08"), "C-CL-000001");      // aggiunta in un festivo
    EXPECT_EQ(e("2026-10-14"), "");                 // interrotta, anche nella deviazione
    EXPECT_EQ(e("2026-10-15"), "");
    EXPECT_EQ(e("2027-02-03"), "C-CL-000001");      // un mercoledi': la deviazione e' del solo giovedi'
    EXPECT_EQ(e("2027-02-04"), "C-CL-000001-D2");
    EXPECT_EQ(e("2027-04-01"), "C-CL-000001");      // giovedi', dopo la fine della deviazione
    EXPECT_EQ(e("2027-03-07"), "C-CL-000001");      // domenica aggiunta dentro una deviazione del solo giovedi': il percorso normale
    EXPECT_EQ(e("2027-05-31"), "C-CL-000001-D3");
    EXPECT_EQ(e("2027-06-01"), "");                 // un'interruzione che finisce dopo la versione
    EXPECT_EQ(e("2027-07-04"), "");                 // nessuna versione
    uguali_ogni_giorno(m, "tutto insieme");
    nessun_errore(m, "tutto insieme");
}

// Gli elementi: i codici, le sospensioni e le date tagliate sul periodo di ogni calendario, la data in un calendario solo, la versione che non cambia.
TEST(LineeTemporanei, GliElementi) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-18", [](LineDeviation& d) { d.stops[2] = fermata("06:24", "F-SORGENTA", 9.0); })};
        t.interruptions = {interruzione("2026-09-01", "2026-09-15"), interruzione("2026-10-16", "2026-10-20")};
        t.extra_days = {data_aggiunta("2026-10-11"), data_aggiunta("2026-09-27")};
    });
    const JsonDati v = calendario(m, "CAL-CL-000001"), d = calendario(m, "CAL-CL-000001-D1");
    EXPECT_EQ(v, JsonDati::parse(R"j({"codice":"CAL-CL-000001","nome":"Corsa di linea CL-000001","base":"CAL-FERIALI","dal":"2026-09-14","al":"2027-06-10",
        "giorni":["lunedi","martedi","mercoledi","giovedi","venerdi"],"date_aggiunte":["2026-09-27"],"toglie":{"calendari":["CAL-CL-000001-D1"]},
        "sospensioni":[{"dal":"2026-09-14","al":"2026-09-15","motivo":"Interruzione della corsa di linea"},
                       {"dal":"2026-10-16","al":"2026-10-20","motivo":"Interruzione della corsa di linea"}]})j"));
    EXPECT_EQ(d, JsonDati::parse(R"j({"codice":"CAL-CL-000001-D1","nome":"Corsa di linea CL-000001 (deviazione 1)","base":"CAL-FERIALI","dal":"2026-10-05","al":"2026-10-18",
        "giorni":["lunedi","martedi","mercoledi","giovedi","venerdi"],"date_aggiunte":["2026-10-11"],
        "sospensioni":[{"dal":"2026-10-16","al":"2026-10-18","motivo":"Interruzione della corsa di linea"}]})j"));
    EXPECT_EQ(calendario(m, "CAL-LN-000001").at("aggiunge").at("calendari"), JsonDati({"CAL-CL-000001", "CAL-CL-000001-D1", "CAL-CL-000002"}));
    // La corsa della deviazione: lo stesso nome e gli stessi servizi, le sue fermate. Quella della versione e' identica a prima.
    JsonDati prima = documento(due(), "corse.json"), dopo = documento(m, "corse.json");
    const JsonDati x = per_codice_json(dopo["corse"], "C-CL-000001-D1");
    EXPECT_EQ(x.at("nome"), "B-C delle 6.03");
    EXPECT_EQ(x.at("servizi"), JsonDati({"S-LN-000001"}));
    EXPECT_EQ(x.at("calendario"), "CAL-CL-000001-D1");
    EXPECT_EQ(x.at("passaggi").at(2).at("luogo"), "F-SORGENTA");
    EXPECT_EQ(per_codice_json(prima["corse"], "C-CL-000001"), per_codice_json(dopo["corse"], "C-CL-000001"));
    // La domanda comprende le fermate della deviazione, una volta sola.
    JsonDati servizi = documento(m, "servizi.json");
    std::multiset<std::string> luoghi;
    for (const JsonDati& f : per_codice_json(servizi["servizi"], "S-LN-000001").at("domanda").at("gruppi").at(0).at("fermate")) luoghi.insert(f.at("luogo").get<std::string>());
    EXPECT_EQ(luoghi, (std::multiset<std::string>{"F-CASTELROVO-ALTO", "F-PRADELLO", "F-SORGENTA", "F-STAZIONE"}));
    nessun_errore(m, "gli elementi");
    uguali_ogni_giorno(m, "gli elementi");
}

// La regola e i calendari, su 60 registri fatti con un generatore fisso (stesso seme, stessi casi): due versioni con un buco, deviazioni di tutte e due,
// aperte e chiuse, con i giorni e senza, interruzioni e date aggiunte ovunque.
TEST(LineeTemporanei, LaRegolaEICalendariDiconoLoStesso) {
    std::uint32_t seme = 46;
    const auto caso = [&](int n) {   // 0 ... n-1
        seme = seme * 1664525u + 1013904223u;
        return static_cast<int>((seme >> 16) % static_cast<std::uint32_t>(n));
    };
    int deviazioni = 0, interruzioni = 0, date = 0;
    for (int giro = 0; giro < 60; ++giro) {
        LineRegister r = due_linee();
        LineTrip& t = corsa_del(r, "CL-000001");
        t.versions.front().valid.to = giorno("2027-01-31");
        LineTripVersion due_v = t.versions.front();
        due_v.number = 2;
        due_v.valid = {giorno("2027-02-10") + caso(10), giorno("2027-06-10")};
        due_v.trip = "C-CL-000001-V2";
        due_v.calendar = "CAL-CL-000001-V2";
        due_v.stops[0].time = ora("06:00");
        t.versions.push_back(due_v);
        int numero = 0;
        for (const int quale : {1, 2}) {
            const LineTripVersion v = *line_version(t, quale);
            for (Day dal = v.valid.from + caso(40); dal <= v.valid.to && caso(5);) {
                const Day al = std::min(v.valid.to, dal + caso(45));
                LineDeviation d = deviazione(t, ++numero, quale, text_from_day(dal).c_str(), text_from_day(al).c_str());
                if (al == v.valid.to && caso(2)) d.to.reset();
                if (caso(3) == 0) d.days = giorni({static_cast<Weekday>(caso(5)), static_cast<Weekday>(caso(5))});
                t.deviations.push_back(d);
                ++deviazioni;
                dal = al + 1 + caso(20);
            }
        }
        for (Day dal = giorno("2026-09-01") + caso(60); dal < giorno("2027-08-01") && caso(6); dal += 1 + caso(60)) {
            const Day al = dal + caso(12);
            t.interruptions.push_back(interruzione(text_from_day(dal).c_str(), text_from_day(al).c_str()));
            if (caso(12) == 0) {
                t.interruptions.back().to.reset();
                ++interruzioni;
                break;
            }
            ++interruzioni;
            dal = al;
        }
        for (int k = caso(14); k > 0; --k) {
            const Day d = giorno("2026-09-01") + caso(360);
            if (std::any_of(t.interruptions.begin(), t.interruptions.end(), [&](const LineInterruption& i) { return i.covers(d); }) ||
                std::any_of(t.extra_days.begin(), t.extra_days.end(), [&](const LineExtraDay& e) { return e.date == d; }))
                continue;
            t.extra_days.push_back(data_aggiunta(text_from_day(d).c_str()));
            ++date;
        }
        const PacchettoInMemoria m = con_registro(pacchetto_demo(), r);
        uguali_ogni_giorno(m, "giro " + std::to_string(giro));
        if (HasFatalFailure()) return;
        nessun_errore(m, "giro " + std::to_string(giro));
    }
    EXPECT_GT(deviazioni, 60);
    EXPECT_GT(interruzioni, 60);
    EXPECT_GT(date, 100);
}

// Il registro nella versione 1 si legge e si cambia: un comando lo scrive nella 2 senza perdere niente. Riletto e riscritto, e' identico.
TEST(LineeTemporanei, VersioneUnoEDue) {
    PacchettoInMemoria uno = due();
    cambia(uno, "linee.json", [](JsonDati& d) { d["schema_versione"] = 1; });
    nessun_errore(uno, "la versione 1");
    const Passo p = passo(uno, "correggi-linea", [](auto& q) { q.linea = "LN-000002"; }, {"nome: Un altro nome"});
    JsonDati prima = documento(uno, "linee.json"), dopo = documento(p.m, "linee.json");
    EXPECT_EQ(dopo.at("schema_versione"), 2);
    dopo["schema_versione"] = 1;
    dopo["linee"][1].erase("correzioni");
    dopo["linee"][1]["nome"] = prima["linee"][1]["nome"];
    EXPECT_EQ(prima, dopo);
    // I campi nuovi nella versione 1 non ci sono: lo schema li rifiuta.
    const PacchettoInMemoria pieno = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 4, 1, "2026-10-05", "", [](LineDeviation& d) {
            d.days = giorni({Weekday::Monday});
            d.total_loaded_km = 14.2;
            d.connections = {Connection{Ref{"F-STAZIONE", {}}, "treno n. 3", ora("06:01"), ConnectionKind::WaitArrival, {}}};
            d.display_text = "DEVIATA";
            d.note = "Passa dalla circonvallazione.";
            d.edits = {{segno(), {"al", "motivo"}}};
        })};
        t.interruptions = {interruzione("2026-11-02", "", LineStopBy::Company, "Sciopero"), interruzione("2026-10-20", "2026-10-21", LineStopBy::Client, "Chiusura")};
        t.interruptions[0].edits = {{segno(), {"decisa_da"}}};
        t.extra_days = {data_aggiunta("2026-09-27")};
        RemovedLine x;
        x.code = "CL-000001";
        x.mark = segno();
        x.deviations = {1, 3};
        x.interruptions = {giorno("2026-12-01")};
        x.extra_days = {giorno("2026-12-13")};
        r.removed = {x};
    });
    const JsonDati d = documento(pieno, "linee.json");
    EXPECT_EQ(scrittura::registro(lettura(pieno).pacchetto.line_register), d);
    const JsonDati& corsa = d.at("corse").at(0);
    EXPECT_FALSE(corsa.at("deviazioni").at(0).contains("al"));
    EXPECT_EQ(corsa.at("interruzioni").at(0).at("dal"), "2026-10-20");   // in ordine di giorno
    EXPECT_EQ(corsa.at("interruzioni").at(1).at("decisa_da"), "azienda");
    EXPECT_EQ(d.at("tolte").at(0).at("deviazioni"), JsonDati({1, 3}));
    PacchettoInMemoria sbagliato = pieno;
    cambia(sbagliato, "linee.json", [](JsonDati& x) { x["schema_versione"] = 1; });
    EXPECT_FALSE(kzero::api::leggi_pacchetto(sbagliato).forma_valida());
}

// "cambia" da X: rifiutato se una deviazione della versione vale ancora da X in poi; il messaggio dice cosa fare. Le altre non danno fastidio.
TEST(LineeTemporanei, CambiaConUnaDeviazione) {
    const auto con = [](const char* dal, const char* al) {
        return con_cambi(due(), [&](LineRegister& r) {
            LineTrip& t = corsa_del(r, "CL-000001");
            t.deviations = {deviazione(t, 1, 1, dal, al)};
        });
    };
    const auto dal = [](const char* d) { return [d](auto& p) { p.corsa = "CL-000001"; p.dal = giorno(d); }; };
    const std::vector<std::string> righe = {"orario: F-STAZIONE 06:01"};
    std::string e = errore(con("2026-10-05", ""), "cambia-corsa-linea", dal("2027-02-01"), righe);
    C_E(e, "K-ERR-076");
    C_E(e, "la deviazione 1 (dal 2026-10-05, aperta)");
    C_E(e, "kzero chiudi-deviazione --corsa CL-000001 --deviazione 1 --al 2027-01-31");
    C_E(e, "kzero nuova-deviazione --corsa CL-000001 --dal 2027-02-01");
    e = errore(con("2026-10-05", "2027-02-01"), "cambia-corsa-linea", dal("2027-02-01"), righe);
    C_E(e, "kzero correggi-deviazione --corsa CL-000001 --deviazione 1, \"al: 2027-01-31\"");
    e = errore(con("2027-02-01", "2027-02-12"), "cambia-corsa-linea", dal("2027-02-01"), righe);
    C_E(e, "prima toglierla (kzero togli-deviazione --corsa CL-000001 --deviazione 1)");
    // Finita il giorno prima: si puo'. La deviazione resta della versione 1.
    const Passo p = passo(con("2026-10-05", "2027-01-31"), "cambia-corsa-linea", dal("2027-02-01"), righe);
    uguali_ogni_giorno(p.m, "dopo il cambio");
    nessun_errore(p.m, "dopo il cambio");
    EXPECT_EQ(gira(lettura(p.m), "CL-000001", giorno("2027-01-29")), "C-CL-000001-D1");
    EXPECT_EQ(gira(lettura(p.m), "CL-000001", giorno("2027-02-01")), "C-CL-000001-V2");
    // In un buco, dopo la fine della versione: la deviazione aperta non ci arriva.
    const Passo b = passo(con("2026-10-05", ""), "cambia-corsa-linea", dal("2027-07-01"), {"al: 2027-07-31", "orario: F-STAZIONE 06:01"});
    uguali_ogni_giorno(b.m, "un cambio nel buco");
    EXPECT_EQ(gira(lettura(b.m), "CL-000001", giorno("2027-06-10")), "C-CL-000001-D1");
    EXPECT_EQ(gira(lettura(b.m), "CL-000001", giorno("2027-07-01")), "C-CL-000001-V2");
}

// Un'interruzione e le date aggiunte sono della corsa: valgono anche per la versione scritta dopo.
TEST(LineeTemporanei, UnaVersioneNuovaLiHaDaSola) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.interruptions = {interruzione("2027-01-28", "2027-02-03"), interruzione("2027-05-31", "")};
        t.extra_days = {data_aggiunta("2027-03-07")};
    });
    const Passo p = passo(m, "cambia-corsa-linea", [](auto& q) { q.corsa = "CL-000001"; q.dal = giorno("2027-02-01"); }, {"orario: F-STAZIONE 06:01"});
    const Lettura l = lettura(p.m);
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-01-29")), "");
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-02-03")), "");
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-02-04")), "C-CL-000001-V2");
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-03-07")), "C-CL-000001-V2");
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-05-31")), "");
    EXPECT_EQ(calendario(p.m, "CAL-CL-000001").at("sospensioni").size(), 1u);
    EXPECT_EQ(calendario(p.m, "CAL-CL-000001").at("sospensioni").at(0).at("al"), "2027-01-31");   // tagliata sul periodo della versione 1
    EXPECT_FALSE(calendario(p.m, "CAL-CL-000001").contains("date_aggiunte"));
    uguali_ogni_giorno(p.m, "la versione nuova");
    nessun_errore(p.m, "la versione nuova");
}

// "correggi" una versione con delle deviazioni: fuori periodo, giorni che non ci sono piu', nessun giorno, linee diverse; il contenuto suo si dice.
TEST(LineeTemporanei, CorreggiConUnaDeviazione) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16", [](LineDeviation& d) {
            d.days = giorni({Weekday::Thursday});
            d.stops[0].time = ora("06:00");
        })};
        LineTrip& s = corsa_del(r, "CL-000002");
        s.deviations = {deviazione(s, 1, 1, "2026-10-05", "", [](LineDeviation& d) { d.stops[1].time = ora("06:07"); })};
    });
    const auto v1 = [](const char* corsa) { return [corsa](auto& p) { p.corsa = corsa; p.versione = 1; }; };
    std::string e = errore(m, "correggi-corsa-linea", v1("CL-000001"), {"dal: 2026-10-06"});
    C_E(e, "la deviazione 1 (dal 2026-10-05 al 2026-10-16) della corsa CL-000001 resterebbe fuori dal periodo della versione 1");
    C_E(errore(m, "correggi-corsa-linea", v1("CL-000001"), {"al: 2026-10-15"}), "resterebbe fuori dal periodo");
    C_E(errore(m, "correggi-corsa-linea", v1("CL-000001"), {"giorni: lunedi"}), "ha scritto il giorno giovedi, che la versione 1 non ha (lunedi)");
    // La base nuova vale solo il martedi' e il venerdi': la versione gira ancora, la deviazione del giovedi' no.
    C_E(errore(m, "correggi-corsa-linea", v1("CL-000001"), {"calendario: CAL-MAR-VEN"}), "non avrebbe nessun giorno in cui la corsa gira (giovedi, calendario di base CAL-MAR-VEN)");
    // D6: le linee diverse.
    e = errore(m, "correggi-corsa-linea", v1("CL-000002"), {"linea: LN-000001"});
    C_E(e, "le linee della versione 1 cambiano, e una deviazione fa sempre le linee della sua versione: la deviazione 1 (dal 2026-10-05, aperta)");
    C_E(e, "kzero togli-deviazione --corsa CL-000002 --deviazione N");
    // I soli confini dei pezzi: si puo', e si dice che quelli della deviazione restano.
    const Passo c = passo(m, "correggi-corsa-linea", v1("CL-000002"), {"linea: LN-000002 / da F-LAGOBELLO / a F-CASTELROVO-ALTO", "linea: LN-000001 / da F-CASTELROVO-ALTO / a F-PRADELLO"});
    C_E(c.uscita, "ha un contenuto suo, che non cambia, la deviazione 1 (dal 2026-10-05, aperta)");
    EXPECT_EQ(documento(c.m, "linee.json")["corse"][1]["deviazioni"], documento(m, "linee.json")["corse"][1]["deviazioni"]);
    const Passo o = passo(m, "correggi-corsa-linea", v1("CL-000001"), {"orario: F-PRADELLO 06:30"});
    C_E(o.uscita, "ha un contenuto suo, che non cambia, la deviazione 1");
    const Passo g = passo(m, "correggi-corsa-linea", v1("CL-000001"), {"giorni: lunedi, giovedi"});
    NON_C_E(g.uscita, "un contenuto suo");   // i giorni non sono contenuto della deviazione
    for (const Passo* x : {&c, &o, &g}) uguali_ogni_giorno(x->m, "corretta");
}

// La fine di una linea taglia da sola anche la deviazione, aperta o con la fine scritta dopo; annullata, tutto torna com'era, senza nessuna traccia.
TEST(LineeTemporanei, LaFineEIlSuoAnnullamento) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16"), deviazione(t, 2, 1, "2027-03-01", "2027-05-07"), deviazione(t, 3, 1, "2027-05-10", "")};
        t.interruptions = {interruzione("2027-06-07", "2027-06-08")};
        t.extra_days = {data_aggiunta("2027-04-18"), data_aggiunta("2027-06-06")};
        LineTrip& s = corsa_del(r, "CL-000002");
        s.versions.front().valid.to = giorno("2027-02-27");
    });
    const auto fine = [](const char* dal) { return [dal](auto& p) { p.linee = "LN-000001"; p.dal = giorno(dal); p.decisa_da = "committente"; }; };
    const auto annulla = [](auto& p) { p.linee = "LN-000001"; p.togli = true; };
    // Una deviazione che comincia da quel giorno in poi: prima si toglie.
    std::string e = errore(m, "fine-linee", fine("2027-04-05"));
    C_E(e, "la deviazione 3 (dal 2027-05-10, aperta) della corsa CL-000001: comincia dal 2027-04-05 in poi");
    NON_C_E(e, "la deviazione 2");
    const PacchettoInMemoria senza = con_cambi(m, [](LineRegister& r) { corsa_del(r, "CL-000001").deviations.pop_back(); });
    const Passo f = passo(senza, "fine-linee", fine("2027-04-05"));
    C_E(f.uscita, "la deviazione 2 (dal 2027-03-01 al 2027-05-07) adesso vale fino al 2027-04-04");
    C_E(f.uscita, "restano scritte nel registro, e valgono di nuovo da sole se la versione torna: la data aggiunta del 2027-04-18, la data aggiunta del 2027-06-06, l'interruzione dal "
                  "2027-06-07 al 2027-06-08");
    EXPECT_EQ(gira(lettura(f.m), "CL-000001", giorno("2027-04-02")), "C-CL-000001-D2");
    EXPECT_EQ(gira(lettura(f.m), "CL-000001", giorno("2027-04-06")), "");
    EXPECT_EQ(calendario(f.m, "CAL-CL-000001-D2").at("al"), "2027-04-04");
    uguali_ogni_giorno(f.m, "dopo la fine");
    nessun_errore(f.m, "dopo la fine");   // l'al della deviazione dopo la fine, e le date senza versione, non sono errori
    const Passo a = passo(f.m, "fine-linee", annulla);
    C_E(a.uscita, "con la versione tornano a valere la data aggiunta del 2027-04-18");
    EXPECT_EQ(documento(a.m, "linee.json"), documento(senza, "linee.json"));
    EXPECT_EQ(documento(a.m, "calendari.json"), documento(senza, "calendari.json"));
    EXPECT_EQ(documento(a.m, "corse.json"), documento(senza, "corse.json"));
    // Anche la deviazione aperta torna da sola.
    const Passo f3 = passo(m, "fine-linee", fine("2027-05-24"));
    EXPECT_EQ(gira(lettura(f3.m), "CL-000001", giorno("2027-05-21")), "C-CL-000001-D3");
    EXPECT_EQ(gira(lettura(f3.m), "CL-000001", giorno("2027-05-24")), "");
    EXPECT_EQ(documento(passo(f3.m, "fine-linee", annulla).m, "linee.json"), documento(m, "linee.json"));
    // Una versione gia' tagliata si puo' correggere: l'al della deviazione dopo il taglio non e' "fuori" (S2).
    const Passo c = passo(f.m, "correggi-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; }, {"nota: aspettare il treno"});
    nessun_errore(c.m, "corretta dopo la fine");
}

// Correzioni del K-046, E3: un comando che sposta la fine vera di una deviazione che non sta scrivendo lui lo dice: quale, fino a quando valeva e fino a quando
// vale adesso. Un punto solo per tutti i comandi, lo stesso di fine-linee.
TEST(LineeTemporanei, CorreggiLaVersioneSpostaLaFineDellaDeviazione) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16"), deviazione(t, 2, 1, "2027-03-01", "")};
    });
    const auto v1 = [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; };
    const Passo prima = passo(m, "correggi-corsa-linea", v1, {"al: 2027-05-28"});
    C_E(prima.uscita, "Corsa CL-000001: la deviazione 2 (dal 2027-03-01, aperta) adesso vale fino al 2027-05-28, l'ultimo giorno della versione; prima valeva fino al 2027-06-10.");
    NON_C_E(prima.uscita, "la deviazione 1");   // la sua fine non si sposta
    const Passo dopo = passo(m, "correggi-corsa-linea", v1, {"al: 2027-06-18"});
    C_E(dopo.uscita, "la deviazione 2 (dal 2027-03-01, aperta) adesso vale fino al 2027-06-18, l'ultimo giorno della versione; prima valeva fino al 2027-06-10.");
}
TEST(LineeTemporanei, TogliUnaVersioneSpostaLaFineDellaDeviazione) {
    const PacchettoInMemoria due_versioni = passo(due(), "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-02-01"); }, {"orario: F-STAZIONE 06:01"}).m;
    const PacchettoInMemoria m = con_cambi(due_versioni, [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2027-01-11", "")};
    });
    const Passo p = passo(m, "togli-corsa-linea", [](auto& q) { q.corsa = "CL-000001"; q.versione = 2; });
    C_E(p.uscita, "Corsa CL-000001: la deviazione 1 (dal 2027-01-11, aperta) adesso vale fino al 2027-06-10, l'ultimo giorno della versione; prima valeva fino al 2027-01-31.");
}
TEST(LineeTemporanei, LaFineAnnullataSpostaLaFineDellaDeviazione) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2027-03-01", "2027-05-07")};
        corsa_del(r, "CL-000002").versions.front().valid.to = giorno("2027-02-27");
    });
    const Passo f = passo(m, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2027-04-05"); p.decisa_da = "committente"; });
    C_E(f.uscita, "Corsa CL-000001: la deviazione 1 (dal 2027-03-01 al 2027-05-07) adesso vale fino al 2027-04-04, l'ultimo giorno della versione; prima valeva fino al 2027-05-07. Nel registro "
                  "resta com'era: annullata la fine, torna da sola.");
    const Passo a = passo(f.m, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.togli = true; });
    C_E(a.uscita, "Corsa CL-000001: la deviazione 1 (dal 2027-03-01 al 2027-05-07) adesso vale fino al 2027-05-07; prima valeva fino al 2027-04-04.");
}
TEST(LineeTemporanei, SeLaFineDellaDeviazioneNonSiSpostaNonSiDice) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16"), deviazione(t, 2, 1, "2027-03-01", "")};
    });
    const auto v1 = [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; };
    NON_C_E(passo(m, "correggi-corsa-linea", v1, {"nota: aspettare il treno"}).uscita, "valeva fino al");
    NON_C_E(passo(m, "correggi-corsa-linea", v1, {"dal: 2026-09-15"}).uscita, "valeva fino al");
    NON_C_E(passo(m, "togli-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.deviazione = 1; }).uscita, "valeva fino al");
    // Quella che scrive il comando la dice la sua riga ("prima ..."), non anche questa.
    const Passo c = passo(m, "chiudi-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.deviazione = 2; p.al = giorno("2027-03-19"); });
    C_E(c.uscita, "chiusa, dal 2027-03-01 al 2027-03-19 (prima dal 2027-03-01, aperta)");
    NON_C_E(c.uscita, "valeva fino al");
}

// S3: cominciata il sabato (la corsa gira dal lunedi' al venerdi'), con la linea che finisce il lunedi': la fine si scrive, e lo dice.
TEST(LineeTemporanei, UnaFineCheLasciaLaDeviazioneSenzaGiorni) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2027-04-10", "")};
        corsa_del(r, "CL-000002").versions.front().valid.to = giorno("2027-02-27");
    });
    const Passo f = passo(m, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2027-04-12"); p.decisa_da = "azienda"; });
    C_E(f.uscita, "Con questa fine la deviazione 1 (dal 2027-04-10, aperta) della corsa CL-000001 non avrebbe nessun giorno in cui la corsa gira");
    nessun_errore(f.m, "senza giorni");
    uguali_ogni_giorno(f.m, "senza giorni");
    const Passo a = passo(f.m, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.togli = true; });
    EXPECT_EQ(documento(a.m, "linee.json"), documento(m, "linee.json"));
}

// "togli" una versione con delle deviazioni: rifiutato. La corsa o la linea intera le toglie tutte, lo dice e se ne ricorda.
TEST(LineeTemporanei, TogliConUnaDeviazione) {
    const PacchettoInMemoria due_versioni = passo(due(), "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-02-01"); }, {"orario: F-STAZIONE 06:01"}).m;
    const PacchettoInMemoria m = con_cambi(due_versioni, [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 2, 1, "2026-10-05", "2026-10-16"), deviazione(t, 3, 2, "2027-03-01", "")};
        t.interruptions = {interruzione("2026-11-02", "2026-11-03")};
        t.extra_days = {data_aggiunta("2026-09-27"), data_aggiunta("2026-10-11")};
    });
    const std::string e = errore(m, "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.versione = 2; });
    C_E(e, "K-ERR-076");
    C_E(e, "la versione 2 della corsa CL-000001 ha una deviazione");
    C_E(e, "la deviazione 3 (dal 2027-03-01, aperta)");
    const Passo p = passo(m, "togli-corsa-linea", [](auto& q) { q.corsa = "CL-000001"; });
    C_E(p.uscita, "Con la corsa CL-000001 se ne vanno anche i suoi cambi temporanei: 2 deviazioni, 1 interruzione, 2 date aggiunte.");
    const JsonDati via = documento(p.m, "linee.json").at("tolte").at(0);
    EXPECT_EQ(via.at("versioni"), JsonDati({1, 2}));
    EXPECT_EQ(via.at("deviazioni"), JsonDati({2, 3}));
    EXPECT_EQ(via.at("interruzioni"), JsonDati({"2026-11-02"}));
    EXPECT_EQ(via.at("date_aggiunte"), JsonDati({"2026-09-27", "2026-10-11"}));
    NON_C_E(p.m.file.at("corse.json"), "C-CL-000001");
    NON_C_E(p.m.file.at("calendari.json"), "CAL-CL-000001");
    nessun_errore(p.m, "corsa tolta");
    // La linea intera: le versioni che la fanno se ne vanno con le loro deviazioni, la corsa resta con le altre.
    const PacchettoInMemoria l = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000002");
        t.versions = {versione(1, "2026-09-19", "2027-01-30", {pezzo("LN-000002")}, sabato(), fermate_abc()), versione(2, "2027-02-06", "2027-06-05", {pezzo("LN-000001")}, sabato(), fermate_abc())};
        for (LineTripVersion& v : t.versions) {
            v.trip = v.number == 1 ? "C-CL-000002" : "C-CL-000002-V2";
            v.calendar = "CAL-" + v.trip.substr(2);
        }
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-31"), deviazione(t, 2, 2, "2027-03-01", "2027-03-31")};
    });
    const Passo q = passo(l, "togli-linea", [](auto& x) { x.linea = "LN-000002"; });
    C_E(q.uscita, "Con quelle versioni della corsa CL-000002 se ne vanno anche i suoi cambi temporanei: 1 deviazione.");
    EXPECT_EQ(lettura(q.m).pacchetto.line_register.trip("CL-000002")->deviations.size(), 1u);
    nessun_errore(q.m, "linea tolta");
    uguali_ogni_giorno(q.m, "linea tolta");
}

// Correzioni del K-046, E1: "togli" una versione non porta mai via dei cambi temporanei, nemmeno se e' l'unica e con lei se ne va la corsa.
const Cambia kTogliVersione1 = [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; };
const Cambia kTogliCorsa = [](auto& p) { p.corsa = "CL-000001"; };

TEST(LineeTemporanei, TogliLUnicaVersioneConUnaDeviazione) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16")};
    });
    const std::string e = errore(m, "togli-corsa-linea", kTogliVersione1);
    C_E(e, "K-ERR-076");
    C_E(e, "la versione 1 e' l'unica della corsa CL-000001, e con lei se ne andrebbero anche i cambi temporanei della corsa: la deviazione 1 (dal 2026-10-05 al 2026-10-16)");
    C_E(e, "Niente e' cambiato.");
}

// Anche le interruzioni da sole, e le date aggiunte da sole: sparirebbero con la corsa.
TEST(LineeTemporanei, TogliLUnicaVersioneConInterruzioniODate) {
    const PacchettoInMemoria ferma = con_cambi(due(), [](LineRegister& r) { corsa_del(r, "CL-000001").interruptions = {interruzione("2026-11-02", "2026-11-03")}; });
    std::string e = errore(ferma, "togli-corsa-linea", kTogliVersione1);
    C_E(e, "K-ERR-076");
    C_E(e, "se ne andrebbero anche i cambi temporanei della corsa: l'interruzione dal 2026-11-02 al 2026-11-03 (decisa da una causa esterna, Neve). Due strade");
    const PacchettoInMemoria date = con_cambi(due(), [](LineRegister& r) { corsa_del(r, "CL-000001").extra_days = {data_aggiunta("2026-10-11")}; });
    e = errore(date, "togli-corsa-linea", kTogliVersione1);
    C_E(e, "K-ERR-076");
    C_E(e, "se ne andrebbero anche i cambi temporanei della corsa: la data aggiunta del 2026-10-11. Due strade");
    // Se la corsa ha un'altra versione, le interruzioni e le date restano con lei: niente rifiuto.
    const PacchettoInMemoria con_due = passo(con_cambi(ferma, [](LineRegister& r) { corsa_del(r, "CL-000001").extra_days = {data_aggiunta("2026-10-11")}; }), "cambia-corsa-linea",
                                             [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-02-01"); }, {"orario: F-STAZIONE 06:01"}).m;
    const Passo p = passo(con_due, "togli-corsa-linea", [](auto& q) { q.corsa = "CL-000001"; q.versione = 2; });
    const LineTrip resta = *lettura(p.m).pacchetto.line_register.trip("CL-000001");
    EXPECT_EQ(resta.interruptions.size(), 1u);
    EXPECT_EQ(resta.extra_days.size(), 1u);
}

// Il messaggio dice quali sono e le due strade; tutte e due portano fino in fondo.
TEST(LineeTemporanei, TogliUnaVersioneDiceLeDueStrade) {
    const PacchettoInMemoria m = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16"), deviazione(t, 2, 1, "2027-03-01", "")};
        t.interruptions = {interruzione("2026-11-02", "2026-11-03"), interruzione("2027-05-31", "", LineStopBy::Company, "Sciopero")};
        t.extra_days = {data_aggiunta("2026-09-27"), data_aggiunta("2026-10-11")};
    });
    const std::string e = errore(m, "togli-corsa-linea", kTogliVersione1);
    C_E(e, "la deviazione 1 (dal 2026-10-05 al 2026-10-16), la deviazione 2 (dal 2027-03-01, aperta), l'interruzione dal 2026-11-02 al 2026-11-03 (decisa da una causa esterna, Neve), "
           "l'interruzione dal 2027-05-31, aperta (decisa dall'azienda, Sciopero), la data aggiunta del 2026-09-27, la data aggiunta del 2026-10-11");
    C_E(e, "Due strade: toglierli prima (kzero togli-deviazione --corsa CL-000001 --deviazione 1; kzero togli-deviazione --corsa CL-000001 --deviazione 2; kzero togli-interruzione --corse "
           "CL-000001 --dal 2026-11-02; kzero togli-interruzione --corse CL-000001 --dal 2027-05-31; kzero togli-date-corsa --corsa CL-000001 --date \"2026-09-27;2026-10-11\") e ripetere il "
           "comando");
    C_E(e, "oppure togliere la corsa intera, con tutti i suoi cambi temporanei (kzero togli-corsa-linea --corsa CL-000001, senza --versione)");
    // La prima strada, nell'ordine del messaggio.
    PacchettoInMemoria x = m;
    for (const int n : {1, 2}) x = passo(x, "togli-deviazione", [n](auto& p) { p.corsa = "CL-000001"; p.deviazione = n; }).m;
    for (const char* dal : {"2026-11-02", "2027-05-31"}) x = passo(x, "togli-interruzione", [dal](auto& p) { p.corse = "CL-000001"; p.dal = giorno(dal); }).m;
    x = passo(x, "togli-date-corsa", [](auto& p) { p.corsa = "CL-000001"; p.date = "2026-09-27;2026-10-11"; }).m;
    x = passo(x, "togli-corsa-linea", kTogliVersione1).m;
    EXPECT_FALSE(lettura(x).pacchetto.line_register.trip("CL-000001"));
    nessun_errore(x, "la prima strada");
    // La seconda.
    const PacchettoInMemoria y = passo(m, "togli-corsa-linea", kTogliCorsa).m;
    EXPECT_FALSE(lettura(y).pacchetto.line_register.trip("CL-000001"));
    nessun_errore(y, "la seconda strada");
    // Con due versioni: la deviazione della versione, il comando per toglierla e la corsa intera, che toglie anche le altre versioni.
    const PacchettoInMemoria due_versioni = con_cambi(passo(due(), "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-02-01"); }, {"orario: F-STAZIONE 06:01"}).m,
                                                      [](LineRegister& r) {
                                                          LineTrip& t = corsa_del(r, "CL-000001");
                                                          t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16"), deviazione(t, 2, 2, "2027-03-01", "")};
                                                          t.interruptions = {interruzione("2026-11-02", "2026-11-03")};
                                                      });
    const std::string d = errore(due_versioni, "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.versione = 2; });
    C_E(d, "la versione 2 della corsa CL-000001 ha una deviazione, che senza di lei non direbbe piu' niente: la deviazione 2 (dal 2027-03-01, aperta). Due strade: toglierla prima (kzero "
           "togli-deviazione --corsa CL-000001 --deviazione 2) e ripetere il comando");
    C_E(d, "oppure togliere la corsa intera, con le altre versioni e tutti i suoi cambi temporanei (kzero togli-corsa-linea --corsa CL-000001, senza --versione)");
    NON_C_E(d, "interruzione");   // resta con l'altra versione
}

// Senza --versione, e con togli-linea, com'era: se ne va tutto, e lo dice.
TEST(LineeTemporanei, TogliLaCorsaOLaLineaInteraResta) {
    const PacchettoInMemoria una = con_registro(pacchetto_demo(), registro({linea(1, "La linea delle 6.03")}, {corsa(1, "B-C delle 6.03", {versione(1, "2026-09-14", "2027-06-10", {pezzo("LN-000001")},
                                                                                                                                                   lun_ven(), fermate_bc())})}));
    const PacchettoInMemoria m = con_cambi(una, [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2026-10-05", "2026-10-16")};
        t.interruptions = {interruzione("2026-11-02", "2026-11-03")};
        t.extra_days = {data_aggiunta("2026-10-11")};
    });
    for (const auto& [comando, f] : std::vector<std::pair<std::string, Cambia>>{{"togli-corsa-linea", kTogliCorsa}, {"togli-linea", [](auto& p) { p.linea = "LN-000001"; }}}) {
        const Passo p = passo(m, comando, f);
        C_E(p.uscita, "Con la corsa CL-000001 se ne vanno anche i suoi cambi temporanei: 1 deviazione, 1 interruzione, 1 data aggiunta.");
        EXPECT_FALSE(lettura(p.m).pacchetto.line_register.trip("CL-000001")) << comando;
        nessun_errore(p.m, comando);
    }
}

// L'unica versione di una corsa senza cambi temporanei: com'era, se ne va la corsa e lo dice.
TEST(LineeTemporanei, TogliLUnicaVersioneSenzaCambi) {
    const Passo p = passo(due(), "togli-corsa-linea", kTogliVersione1);
    C_E(p.uscita, "tolta la versione 1 (la corsa non c'e' piu'; il codice non si da' piu').");
    NON_C_E(p.uscita, "cambi temporanei");
    EXPECT_FALSE(lettura(p.m).pacchetto.line_register.trip("CL-000001"));
    nessun_errore(p.m, "l'unica versione");
}

// Un turno che usa la corsa di una deviazione ferma "togli"; le giornate tolte e quelle passate sono quelle vere.
TEST(LineeTemporanei, ChiLaUsaEGliConteggi) {
    const PacchettoInMemoria base = con_cambi(due(), [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000001");
        t.deviations = {deviazione(t, 1, 1, "2027-05-03", "")};
        t.interruptions = {interruzione("2027-05-10", "2027-05-14")};
        t.extra_days = {data_aggiunta("2027-05-16")};
        corsa_del(r, "CL-000002").versions.front().valid.to = giorno("2027-02-27");
    });
    const std::string e = errore(con_turno(base, "T-LN", {"C-CL-000001-D1"}), "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; });
    C_E(e, "la corsa C-CL-000001-D1 e' usata dal turno T-LN");
    // Dal 5/5: 27 giorni dal lunedi' al venerdi' fino al 10/6, meno i 5 interrotti, meno il 2 giugno (festa), piu' la domenica aggiunta.
    const auto fine = [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2027-05-05"); p.decisa_da = "committente"; };
    const Passo f = passo(con_turno(base, "T-LN", {"C-CL-000001", "C-CL-000001-D1"}), "fine-linee", fine, {}, "2027-05-20");
    C_E(f.uscita, "Non gira piu': 22 giornate");
    C_E(f.uscita, "cambiano anche giorni gia' passati alla data del comando (2027-05-20): 7 giornate");   // 5, 6, 7, 16, 17, 18, 19 maggio
    C_E(f.uscita, "nel turno T-LN la corsa C-CL-000001-D1 dal 2027-05-05 non gira piu'");
}

// D3. Quello che qualcuno ha scritto a mano in un calendario del registro. F6: la sospensione per neve dal 10 al 12 marzo e "cambia" dall'11.
TEST(LineeTemporanei, UnaSospensioneScrittaAManoNonSiPerde) {
    PacchettoInMemoria m = due();
    cambia(m, "calendari.json", [](JsonDati& d) {
        per_codice_json(d["calendari"], "CAL-CL-000001")["sospensioni"] = JsonDati::array({{{"dal", "2027-03-10"}, {"al", "2027-03-12"}, {"motivo", "Neve sul passo"}}});
    });
    const auto dal = [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-03-11"); };
    const std::vector<std::string> righe = {"orario: F-STAZIONE 06:01"};
    const std::string e = errore(m, "cambia-corsa-linea", dal, righe);
    C_E(e, "K-ERR-076");
    C_E(e, "nel calendario CAL-CL-000001 c'era scritto a mano: sospensione dal 2027-03-10 al 2027-03-12 (motivo: Neve sul passo)");
    C_E(e, "la corsa CL-000001 non gira il 2027-03-10, 2027-03-11, 2027-03-12");
    C_E(e, "kzero interrompi-corse --corse CL-000001 --dal 2027-03-10 --al 2027-03-12");
    // Scritta come interruzione nel registro (qui senza il comando), il calendario a mano si puo' riscrivere: nessun giorno cambia.
    const PacchettoInMemoria scritta = con_cambi(m, [](LineRegister& r) { corsa_del(r, "CL-000001").interruptions = {interruzione("2027-03-10", "2027-03-12")}; });
    const Passo p = passo(scritta, "cambia-corsa-linea", dal, righe);
    for (const char* g : {"2027-03-10", "2027-03-11", "2027-03-12"}) EXPECT_EQ(gira(lettura(p.m), "CL-000001", giorno(g)), "") << g;
    EXPECT_EQ(gira(lettura(p.m), "CL-000001", giorno("2027-03-15")), "C-CL-000001-V2");
    nessun_errore(p.m, "F6");
    uguali_ogni_giorno(p.m, "F6");
    // Un comando che non riscrive quel calendario non si ferma, e quello che c'e' scritto a mano resta.
    const Passo altro = passo(m, "cambia-corsa-linea", [](auto& q) { q.corsa = "CL-000002"; q.dal = giorno("2027-02-01"); }, {"orario: F-LAGOBELLO 05:45"});
    EXPECT_EQ(calendario(altro.m, "CAL-CL-000001").at("sospensioni").size(), 1u);
}

// D3, gli altri casi: due periodi, date aggiunte e tolte, collegamenti, una scritta che non cambia nessun giorno, il calendario di una linea, la corsa tolta.
TEST(LineeTemporanei, LeAltreCoseScritteAMano) {
    const auto a_mano = [](const PacchettoInMemoria& m, const char* calendario, const std::function<void(JsonDati&)>& f) {
        PacchettoInMemoria x = m;
        cambia(x, "calendari.json", [&](JsonDati& d) { f(per_codice_json(d["calendari"], calendario)); });
        return x;
    };
    const auto corregge = [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; };
    const std::vector<std::string> al = {"al: 2027-06-09"};
    // Due periodi con dei giorni in cui gira in mezzo: due interruzioni, mai una che copre tutto.
    std::string e = errore(a_mano(due(), "CAL-CL-000001", [](JsonDati& c) { c["date_tolte"] = {"2026-11-05", "2026-11-06", "2026-11-09", "2027-01-20"}; }), "correggi-corsa-linea", corregge, al);
    C_E(e, "date tolte 2026-11-05, 2026-11-06, 2026-11-09, 2027-01-20");
    C_E(e, "--dal 2026-11-05 --al 2026-11-09, poi --dal 2027-01-20 --al 2027-01-20");
    // Un giorno in piu', con una data o con un calendario aggiunto.
    e = errore(a_mano(due(), "CAL-CL-000001", [](JsonDati& c) { c["date_aggiunte"] = {"2026-11-08"}; }), "correggi-corsa-linea", corregge, al);
    C_E(e, "la corsa CL-000001 gira anche il 2026-11-08: scriverlo come data aggiunta (kzero aggiungi-date-corsa --corsa CL-000001)");
    e = errore(a_mano(due(), "CAL-CL-000001", [](JsonDati& c) { c["aggiunge"] = {{"calendari", {"CAL-CL-000002"}}}; }), "correggi-corsa-linea", corregge, al);
    C_E(e, "i collegamenti di \"aggiunge\"");
    C_E(e, "gira anche il 2026-09-19");
    // Una sospensione di domenica non cambia nessun giorno: si toglie, e si dice.
    const Passo p = passo(a_mano(due(), "CAL-CL-000001", [](JsonDati& c) { c["sospensioni"] = JsonDati::array({{{"dal", "2026-11-08"}, {"al", "2026-11-08"}, {"motivo", "Gara"}}}); }),
                          "correggi-corsa-linea", corregge, al);
    C_E(p.uscita, "Attenzione: nel calendario CAL-CL-000001 c'era scritto a mano: sospensione dal 2026-11-08 al 2026-11-08 (motivo: Gara). Adesso vale quello del registro");
    EXPECT_FALSE(calendario(p.m, "CAL-CL-000001").contains("sospensioni"));
    // Il calendario del servizio della linea: una data tolta li' si perderebbe quando una corsa nuova lo riscrive.
    const PacchettoInMemoria linea = a_mano(due(), "CAL-LN-000001", [](JsonDati& c) { c["date_tolte"] = {"2026-11-05"}; });
    e = errore(linea, "nuova-corsa-linea", {}, {"corsa: Un'altra", "linea: LN-000001", "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi", "fermata: 07:03 / F-STAZIONE",
                                                "fermata: 07:27 / F-PRADELLO"});
    C_E(e, "nel calendario CAL-LN-000001");
    C_E(e, "la linea LN-000001 non gira il 2026-11-05");
    // Un giorno a mano che passa a una deviazione: la versione oggi non gira, la deviazione girerebbe.
    const PacchettoInMemoria fermo = a_mano(due(), "CAL-CL-000001", [](JsonDati& c) { c["date_tolte"] = {"2026-10-07"}; });
    const Lettura prima = lettura(fermo);
    EXPECT_EQ(gira(prima, "CL-000001", giorno("2026-10-07")), "");
    // La corsa intera tolta: non si ferma, lo dice.
    const Passo t = passo(fermo, "togli-corsa-linea", [](auto& q) { q.corsa = "CL-000001"; });
    C_E(t.uscita, "Se ne va con la corsa CL-000001 anche quello che nel calendario CAL-CL-000001 c'era scritto a mano: date tolte 2026-10-07.");
}
