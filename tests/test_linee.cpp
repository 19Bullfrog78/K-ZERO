// K-Zero - prove delle linee (K-045): il registro (linee.json), gli elementi, i pezzi, i calendari fuori dal periodo, i controlli. Dati inventati.
#include <gtest/gtest.h>

#include "linee_prove.hpp"
#include "orari.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = pacchetto_demo();
    return m;
}
JsonDati elemento(const PacchettoInMemoria& m, const std::string& file, const char* elenco, const std::string& codice) {
    JsonDati d = documento(m, file);
    return per_codice_json(d.at(elenco), codice);
}
bool c_e(const PacchettoInMemoria& m, const std::string& file, const char* elenco, const std::string& codice) {
    const JsonDati d = documento(m, file);   // con un nome: in un for il documento provvisorio sarebbe gia' liberato
    for (const JsonDati& x : d.at(elenco))
        if (x.at("codice") == codice) return true;
    return false;
}

// --- Il registro e gli elementi ------------------------------------------------------------------------------------------------

TEST(Linee, IlRegistroSiRileggeUguale) {
    LineRegister r = due_linee();
    r.lots.push_back(lotto("LOTTO-A", "Lotto A"));
    r.lots.back().note = "Una nota del lotto.";
    r.lines[0].lot = Ref{"LOTTO-A", {}};
    r.lines[0].external = {{"Trasporti di prova", "linea", "B12"}};
    r.lines[0].edits.push_back({segno(), {"nome"}});
    r.lines[1].end = LineEnd{giorno("2027-06-06"), LineEndBy::Company, segno()};
    LineTripVersion& v = r.trips[1].versions[0];
    v.stops[1].departure = ora("06:07");
    v.stops[2].empty_km = 0.5;
    v.total_loaded_km = 20.5;
    v.shortens = LineShortened{7, giorno("2027-01-10"), giorno("2026-12-10"), giorno("2027-02-10")};
    v.before_line_end = giorno("2027-08-10");
    v.connections.push_back(Connection{Ref{"F-PRADELLO", {}}, "treno n. 3 / binario 2", ora("06:29"), ConnectionKind::GuaranteeDeparture, {}});
    v.display_text = "PRADELLO";
    v.note = "Aspettare il treno al massimo 5 minuti.";
    r.trips[1].external = {{"Trasporti di prova", "corsa", "533"}};
    r.removed.push_back({"CL-000001", {2, 3}, segno()});
    const JsonDati d = scrittura::registro(r);
    const Lettura l = lettura(con_registro(base(), r));
    EXPECT_EQ(d, l.documenti.at("linee.json"));
    EXPECT_EQ(d, scrittura::registro(l.pacchetto.line_register));
}

// Ogni versione fa la sua corsa e il suo calendario; ogni linea UN servizio, UN gruppo e UN calendario, che aggiunge quelli di tutte le versioni.
// Sabotaggi: con due corse della stessa linea il calendario del servizio ne perde una; la corsa con due linee ne elenca solo la prima.
TEST(Linee, GliElementiDiDueLineeConUnaCorsaInComune) {
    const PacchettoInMemoria m = con_registro(base(), due_linee());
    const JsonDati sab = elemento(m, "corse.json", "corse", "C-CL-000002");
    EXPECT_EQ(sab.at("servizi"), JsonDati::parse(R"(["S-LN-000002","S-LN-000001"])"));
    EXPECT_FALSE(sab.contains("km_totali"));
    const JsonDati cal = elemento(m, "calendari.json", "calendari", "CAL-LN-000001");
    EXPECT_EQ(cal.at("aggiunge").at("calendari"), JsonDati::parse(R"(["CAL-CL-000001","CAL-CL-000002"])"));
    EXPECT_EQ(cal.at("giorni"), JsonDati::array());
    EXPECT_EQ(cal.at("dal"), "2026-09-14");
    EXPECT_EQ(cal.at("al"), "2027-06-10");
    // Le fermate della domanda: i luoghi del suo pezzo, senza il transito (F-VALFONDA-PIAZZA) e una volta sola.
    const JsonDati s1 = elemento(m, "servizi.json", "servizi", "S-LN-000001"), s2 = elemento(m, "servizi.json", "servizi", "S-LN-000002");
    EXPECT_EQ(s1.at("domanda").at("gruppi").at(0).at("fermate"),
              JsonDati::parse(R"([{"luogo":"F-STAZIONE"},{"luogo":"F-CASTELROVO-ALTO"},{"luogo":"F-PRADELLO"}])"));
    EXPECT_EQ(s2.at("domanda").at("gruppi").at(0).at("fermate"), JsonDati::parse(R"([{"luogo":"F-LAGOBELLO"},{"luogo":"F-STAZIONE"}])"));
    EXPECT_EQ(s1.at("tipo"), "linea");
    EXPECT_EQ(s1.at("liberta_oraria"), JsonDati::parse(R"({"tipo":"fissa"})"));
    EXPECT_EQ(s1.at("domanda").at("gruppi").at(0).at("conteggi"), "non_noti");
    EXPECT_EQ(s1.at("domanda").at("gruppi").at(0).at("verso"), "andata");
    // I giorni del servizio: lunedi' - venerdi' dalla prima corsa e il sabato dalla seconda, mai la domenica.
    const Lettura l = lettura(m);
    const Index idx(l.pacchetto);
    const Calendar& k = *idx.calendar("CAL-LN-000001");
    EXPECT_TRUE(calendar_active(k, giorno("2026-10-16"), idx));
    EXPECT_TRUE(calendar_active(k, giorno("2026-10-17"), idx));
    EXPECT_FALSE(calendar_active(k, giorno("2026-10-18"), idx));
    const Controllo c = controlla(l);
    EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
    for (const char* x : {"K-CTR-175", "K-CTR-251", "K-CTR-252", "K-CTR-253", "K-CTR-254"}) EXPECT_EQ(c.quanti(x), 0) << x << "\n" << c.testo();
}

// Una linea senza corse non ha elementi; i file delle altre cose non cambiano.
TEST(Linee, UnaLineaSenzaCorseNonHaElementi) {
    const LineRegister r = registro({linea(1, "Ancora da preparare")}, {});
    const PacchettoInMemoria m = con_registro(base(), r);
    for (const char* f : {"servizi.json", "corse.json", "calendari.json", "gruppi_servizi.json"}) EXPECT_EQ(m.file.at(f), base().file.at(f)) << f;
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0);
    EXPECT_EQ(c.quanti("K-CTR-251"), 0) << c.testo();
}

// calendari.json alla versione 1 passa alla 2 (serve "aggiunge"); servizi, corse e gruppi_servizi non cambiano versione.
TEST(Linee, CalendariAllaVersioneDueQuandoServe) {
    PacchettoInMemoria m = base();
    const auto versioni = [](const PacchettoInMemoria& x) {
        std::map<std::string, int> v;
        for (const char* f : {"servizi.json", "corse.json", "calendari.json", "gruppi_servizi.json"}) v[f] = documento(x, f).at("schema_versione").get<int>();
        return v;
    };
    // Il demo ha gia' calendari alla 2: qui una copia senza i calendari che usano "aggiunge" e "toglie", con chi li usa.
    cambia(m, "calendari.json", [](JsonDati& d) {
        d["schema_versione"] = 1;
        for (JsonDati& c : d["calendari"]) {
            c.erase("aggiunge");
            c.erase("toglie");
        }
    });
    const auto prima = versioni(m);
    LineRegister r = due_linee();
    r.lots.push_back(lotto("LOTTO-A", "Lotto A"));
    r.lines[0].lot = Ref{"LOTTO-A", {}};
    const auto dopo = versioni(con_registro(m, r));
    EXPECT_EQ(prima.at("calendari.json"), 1);
    EXPECT_EQ(dopo.at("calendari.json"), 2);
    for (const char* f : {"servizi.json", "corse.json", "gruppi_servizi.json"}) EXPECT_EQ(prima.at(f), dopo.at(f)) << f;
}

// D5: i km totali vanno in corse.json solo se ci sono tutti e due; quello che manca non diventa mai 0. Un tratto con i soli pieni e' tutto a pieno.
// Sabotaggio: il totale mancante scritto 0 in corse.json.
TEST(Linee, IKmTotaliScrittiAMetaNonDiventanoZero) {
    LineRegister r = due_linee();
    LineTripVersion& v = r.trips[0].versions[0];
    v.total_loaded_km = 49.0;
    PacchettoInMemoria m = con_registro(base(), r);
    EXPECT_FALSE(elemento(m, "corse.json", "corse", "C-CL-000001").contains("km_totali"));
    // Una riga (il transito) non ha km: gli orari di lavoro non sanno i km della corsa, mai "49 piu' 0".
    const Lettura letta = lettura(m);
    EXPECT_FALSE(route_km(*Index(letta.pacchetto).trip("C-CL-000001")).known);
    EXPECT_EQ(line_loaded_km(v).from, LineKm::From::Total);
    EXPECT_EQ(line_empty_km(v).from, LineKm::From::NotWritten);
    v.total_empty_km = 0.0;
    m = con_registro(base(), r);
    EXPECT_EQ(elemento(m, "corse.json", "corse", "C-CL-000001").at("km_totali"), JsonDati::parse(R"({"pieni":49.0,"vuoti":0.0})"));
    // La corsa del sabato ha i pieni su tutti i tratti: la somma delle righe, e i vuoti sono 0.
    const LineTripVersion& s = r.trips[1].versions[0];
    EXPECT_EQ(line_loaded_km(s).from, LineKm::From::Rows);
    EXPECT_DOUBLE_EQ(line_loaded_km(s).km, 20.5);
    EXPECT_EQ(line_empty_km(s).from, LineKm::From::Rows);
    EXPECT_DOUBLE_EQ(line_empty_km(s).km, 0.0);
}

// P6: quello che il registro non conosce (i posti minimi) resta quando gli elementi cambiano. Dal K-046 (D3) le sospensioni di un calendario sono del
// registro: una scritta a mano resta finche' il calendario non si riscrive, poi non piu'; un comando si ferma prima, se un giorno si perderebbe
// (LineeTemporanei.UnaSospensioneScrittaAManoNonSiPerde).
TEST(Linee, ICampiScrittiAManoRestano) {
    LineRegister r = due_linee();
    PacchettoInMemoria m = con_registro(base(), r);
    cambia(m, "servizi.json", [](JsonDati& d) { per_codice_json(d["servizi"], "S-LN-000001")["regole"] = {{"posti_minimi", 30}}; });
    cambia(m, "calendari.json", [](JsonDati& d) {
        per_codice_json(d["calendari"], "CAL-CL-000001")["sospensioni"] = JsonDati::array({{{"dal", "2026-11-02"}, {"al", "2026-11-03"}, {"motivo", "strada chiusa"}}});
    });
    EXPECT_EQ(controlla(m).quanti("K-CTR-251"), 1) << "solo il calendario: i posti minimi non danno avvisi";
    LineRegister r2 = lettura(m).pacchetto.line_register;
    r2.lines[0].name = "Un altro nome";
    m = con_registro(m, r2);
    EXPECT_EQ(elemento(m, "calendari.json", "calendari", "CAL-CL-000001").at("sospensioni").size(), 1u);
    r2.trips[0].versions[0].valid.to = giorno("2027-06-03");
    m = con_registro(m, r2);
    const JsonDati s = elemento(m, "servizi.json", "servizi", "S-LN-000001");
    EXPECT_EQ(s.at("nome"), "Un altro nome");
    EXPECT_EQ(s.at("regole").at("posti_minimi"), 30);
    const JsonDati k = elemento(m, "calendari.json", "calendari", "CAL-CL-000001");
    EXPECT_EQ(k.at("al"), "2027-06-03");
    EXPECT_FALSE(k.contains("sospensioni"));
}

// --- I lotti ---------------------------------------------------------------------------------------------------------------------

// Il gruppo di servizi c'e' solo quando una linea del lotto ha il servizio; nome e nota restano nel registro. I servizi che non sono linee e
// il gruppo che li ha non si toccano mai. Una linea finita resta nel lotto. Sabotaggi: un servizio non di linea tolto dal lotto; una linea
// finita tolta dal lotto; il nome di un lotto senza corse perso.
TEST(Linee, ILottiEIlGruppoDiServizi) {
    LineRegister r = due_linee();
    r.lots.push_back(lotto("LOTTO-A", "Lotto A"));
    LineRegister senza = registro({linea(1, "Senza corse", "CT-LIN", "LOTTO-A")}, {}, {lotto("LOTTO-A", "Lotto A")});
    PacchettoInMemoria m = con_registro(base(), senza);
    EXPECT_FALSE(c_e(m, "gruppi_servizi.json", "gruppi_servizi", "LOTTO-A"));
    EXPECT_EQ(lettura(m).pacchetto.line_register.lot("LOTTO-A")->name, "Lotto A");
    r.lines[0].lot = r.lines[1].lot = Ref{"LOTTO-A", {}};
    r.lines[1].end = LineEnd{giorno("2027-06-06"), LineEndBy::Client, segno()};
    m = con_registro(m, r);
    EXPECT_EQ(elemento(m, "gruppi_servizi.json", "gruppi_servizi", "LOTTO-A").at("servizi"), JsonDati::parse(R"(["S-LN-000001","S-LN-000002"])"));
    EXPECT_EQ(elemento(m, "gruppi_servizi.json", "gruppi_servizi", "LOTTO-A").at("nome"), "Lotto A");
    EXPECT_EQ(controlla(m).quanti("K-CTR-251"), 0) << controlla(m).testo();
    // Tolte le corse, il gruppo sparisce e il lotto resta nel registro.
    m = con_registro(m, senza);
    EXPECT_FALSE(c_e(m, "gruppi_servizi.json", "gruppi_servizi", "LOTTO-A"));
    EXPECT_FALSE(c_e(m, "servizi.json", "servizi", "S-LN-000001"));
    // Un gruppo scritto a mano con un servizio che non e' una linea (S-LIN-B610): si aggiunge solo la linea, e tolta la linea il gruppo resta.
    m = base();
    cambia(m, "gruppi_servizi.json", [](JsonDati& d) {
        d["gruppi_servizi"].push_back({{"codice", "LOTTO-A"}, {"nome", "Lotto A"}, {"contratto", "CT-LIN"}, {"servizi", {"S-LIN-B610"}}});
    });
    m = con_registro(m, r);
    EXPECT_EQ(elemento(m, "gruppi_servizi.json", "gruppi_servizi", "LOTTO-A").at("servizi"), JsonDati::parse(R"(["S-LIN-B610","S-LN-000001","S-LN-000002"])"));
    m = con_registro(m, senza);
    EXPECT_EQ(elemento(m, "gruppi_servizi.json", "gruppi_servizi", "LOTTO-A").at("servizi"), JsonDati::parse(R"(["S-LIN-B610"])"));
}

// --- K-CTR-015 e il periodo del pacchetto ----------------------------------------------------------------------------------------------

LineRegister una_linea(const char* dal, const char* al, Weekdays quando) {
    return registro({linea(1, "La linea delle 6.03")}, {corsa(1, "B-C", {versione(1, dal, al, {pezzo("LN-000001")}, quando, fermate_bc())})});
}

// Caso 1: una versione dell'anno scorso. Prima del K-045 due errori K-CTR-015 (il suo calendario e quello del servizio) fermavano la giornata.
TEST(Linee, UnaVersioneDellAnnoScorsoNonFermaNiente) {
    const Controllo c = controlla(con_registro(base(), una_linea("2025-09-15", "2026-06-10", lun_ven())));
    EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
    EXPECT_EQ(c.quanti("K-CTR-015") + c.quanti("K-CTR-252"), 0) << c.testo();
}
// Caso 2: estiva, finisce il 2 settembre e gira solo il sabato: a cavallo dell'inizio del pacchetto (1 settembre), senza giorni dentro.
TEST(Linee, UnaVersioneACavalloDellInizioNonFermaNiente) {
    const Controllo c = controlla(con_registro(base(), una_linea("2026-06-13", "2026-09-02", sabato())));
    EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
    EXPECT_EQ(c.quanti("K-CTR-015") + c.quanti("K-CTR-252"), 0) << c.testo();
}
// Caso 3: una linea dell'anno scorso che riprende l'anno prossimo: il calendario del servizio copre anche quest'anno, senza giorni.
TEST(Linee, UnaLineaCheRiprendeLAnnoProssimoNonFermaNiente) {
    const LineRegister r = registro({linea(1, "Riprende dopo")}, {corsa(1, "B-C", {versione(1, "2025-09-15", "2026-06-10", {pezzo("LN-000001")}, lun_ven(), fermate_bc()),
                                                                                    versione(2, "2027-09-13", "2028-06-09", {pezzo("LN-000001")}, lun_ven(), fermate_bc())})});
    const PacchettoInMemoria m = con_registro(base(), r);
    const JsonDati k = elemento(m, "calendari.json", "calendari", "CAL-LN-000001");
    EXPECT_EQ(k.at("dal"), "2025-09-15");
    EXPECT_EQ(k.at("al"), "2028-06-09");
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
    EXPECT_EQ(c.quanti("K-CTR-015") + c.quanti("K-CTR-252"), 0) << c.testo();
}
// Caso 4: tutta dentro il periodo e senza giorni (martedi' e mercoledi', solo sabato): un avviso, non un errore.
TEST(Linee, UnaVersioneTuttaDentroSenzaGiorniEUnAvviso) {
    const Controllo c = controlla(con_registro(base(), una_linea("2026-10-06", "2026-10-07", sabato())));
    EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
    EXPECT_EQ(c.quanti("K-CTR-252"), 1) << c.testo();
    EXPECT_EQ(c.quanti("K-CTR-015"), 0) << c.testo();
}
// Per ogni altro calendario K-CTR-015 resta: anche se e' basato su quello di una linea, e anche se si chiama come se fosse di una linea.
TEST(Linee, KCtr015RestaPerGliAltriCalendari) {
    PacchettoInMemoria m = con_registro(base(), una_linea("2025-09-15", "2026-06-10", lun_ven()));
    cambia(m, "calendari.json", [](JsonDati& d) {
        d["calendari"].push_back({{"codice", "CAL-CL-000009"}, {"dal", "2025-01-01"}, {"al", "2025-12-31"}, {"giorni", {"lunedi"}}});
        d["calendari"].push_back({{"codice", "CAL-DAL-REGISTRO"}, {"base", "CAL-CL-000001"}, {"dal", "2026-09-01"}, {"al", "2027-08-31"}, {"giorni", {"lunedi"}}});
    });
    EXPECT_EQ(controlla(m).quanti("K-CTR-015"), 2);
}

// --- I pezzi ---------------------------------------------------------------------------------------------------------------------------

LineTripVersion anello() {   // B - C - B - A: due volte da B
    return versione(1, "2026-09-14", "2027-06-10", {}, lun_ven(),
                    {fermata("06:00", "F-STAZIONE"), fermata("06:20", "F-PRADELLO"), fermata("06:40", "F-STAZIONE"), fermata("06:55", "F-LAGOBELLO")});
}
LinePartFault difetto(LineTripVersion v, std::vector<LinePart> linee) {
    v.lines = std::move(linee);
    return resolve_line_parts(v).fault;
}
// Sabotaggi: due pezzi che si sovrappongono accettati; un tratto senza pezzo accettato; il pezzo cercato per luogo e non per volta.
TEST(Linee, IPezziCopronoOgniTrattoUnaVoltaSola) {
    LineTripVersion v = versione(1, "2026-09-19", "2027-06-05", {}, sabato(), fermate_abc());
    const auto due = [](const char* a, const char* b, const char* c, const char* d) {
        return std::vector<LinePart>{pezzo("LN-000002", {a, 0}, {b, 0}), pezzo("LN-000001", {c, 0}, {d, 0})};
    };
    EXPECT_EQ(difetto(v, due("F-LAGOBELLO", "F-STAZIONE", "F-STAZIONE", "F-PRADELLO")), LinePartFault::None);
    EXPECT_EQ(difetto(v, due("F-LAGOBELLO", "F-CASTELROVO-ALTO", "F-STAZIONE", "F-PRADELLO")), LinePartFault::Overlap);
    EXPECT_EQ(difetto(v, due("F-LAGOBELLO", "F-STAZIONE", "F-CASTELROVO-ALTO", "F-PRADELLO")), LinePartFault::Gap);
    EXPECT_EQ(difetto(v, due("F-LAGOBELLO", "F-STAZIONE", "F-STAZIONE", "F-CASTELROVO-ALTO")), LinePartFault::Gap);
    EXPECT_EQ(difetto(v, due("F-STAZIONE", "F-LAGOBELLO", "F-STAZIONE", "F-PRADELLO")), LinePartFault::Reversed);
    EXPECT_EQ(difetto(v, due("F-LAGOBELLO", "F-STAZIONE", "F-STAZIONE", "F-SORGENTA")), LinePartFault::PlaceNotOnTrip);
    EXPECT_EQ(difetto(v, {pezzo("LN-000001")}), LinePartFault::None);
    EXPECT_EQ(difetto(v, {pezzo("LN-000001"), pezzo("LN-000002", {"F-LAGOBELLO", 0}, {"F-STAZIONE", 0})}), LinePartFault::Missing);
    EXPECT_EQ(difetto(v, {pezzo("LN-000001", {"F-LAGOBELLO", 0}, {"F-STAZIONE", 0}), pezzo("LN-000001", {"F-STAZIONE", 0}, {"F-PRADELLO", 0})}),
              LinePartFault::LineTwice);
    EXPECT_EQ(difetto(v, {LinePart{Ref{"LN-000001", {}}, LinePoint{"F-LAGOBELLO", 0}, std::nullopt, {}}}), LinePartFault::OneSided);
    v.stops[1].transit = true;
    EXPECT_EQ(difetto(v, due("F-LAGOBELLO", "F-STAZIONE", "F-STAZIONE", "F-PRADELLO")), LinePartFault::AtTransit);
}
TEST(Linee, InUnAnelloServeLaVolta) {
    LineTripVersion v = anello();
    EXPECT_EQ(difetto(v, {pezzo("LN-000001", {"F-STAZIONE", 0}, {"F-PRADELLO", 0}), pezzo("LN-000002", {"F-PRADELLO", 0}, {"F-LAGOBELLO", 0})}),
              LinePartFault::NeedsOccurrence);
    EXPECT_EQ(difetto(v, {pezzo("LN-000001", {"F-STAZIONE", 3}, {"F-PRADELLO", 0})}), LinePartFault::PlaceNotOnTrip);
    v.lines = {pezzo("LN-000001", {"F-STAZIONE", 1}, {"F-STAZIONE", 2}), pezzo("LN-000002", {"F-STAZIONE", 2}, {"F-LAGOBELLO", 0})};
    const LinePartsResolved p = resolve_line_parts(v);
    ASSERT_EQ(p.fault, LinePartFault::None);
    EXPECT_EQ(p.range[0], (std::pair<std::size_t, std::size_t>{0, 2}));
    EXPECT_EQ(p.range[1], (std::pair<std::size_t, std::size_t>{2, 3}));
    EXPECT_EQ(line_point_at(v.stops, 2).occurrence, 2);
    EXPECT_EQ(line_point_at(v.stops, 1).occurrence, 0);
}

// --- Il contenuto che torna -------------------------------------------------------------------------------------------------------------

TEST(Linee, IlContenutoCheNonTorna) {
    const Lettura l = lettura(base());
    const Index idx(l.pacchetto);
    LineRegister r = due_linee();
    const auto con = [&](const std::function<void(LineTripVersion&)>& f, int quale = 0) {
        LineTripVersion v = r.trips[static_cast<std::size_t>(quale)].versions[0];
        f(v);
        return line_content_fault(v, r, idx).fault;
    };
    using F = LineContentFault;
    EXPECT_EQ(con([](LineTripVersion&) {}), F::None);
    EXPECT_EQ(con([](LineTripVersion& v) { v.valid.to = v.valid.from - 1; }), F::PeriodReversed);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops.resize(1); }), F::TooFewStops);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[2].time = ora("06:02"); }), F::TimeBackwards);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[2].departure = ora("06:28"); }), F::TimeBackwards) << "la partenza dopo l'arrivo alla fermata dopo";
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[2].departure = ora("06:10"); }), F::DepartureBefore);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[0].transit = true; }), F::TransitAtEnds);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[1].departure = ora("06:09"); }), F::TransitDeparture);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[1] = fermata("06:08", "F-STAZIONE"); }), F::SamePlaceTwice);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[0].empty_km = 3.0; }), F::KmOnFirstStop);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[2].place = "F-CHE-NON-C-E"; }), F::PlaceUnknown);
    EXPECT_EQ(con([](LineTripVersion& v) { v.stops[2].place = "PP-01"; }), F::PlacePrivate);
    EXPECT_EQ(con([](LineTripVersion& v) { v.base = "CAL-CHE-NON-C-E"; }), F::BaseUnknown);
    EXPECT_EQ(con([](LineTripVersion& v) { v.base = "CAL-CL-000002"; }), F::BaseFromLines);
    EXPECT_EQ(con([](LineTripVersion& v) { v.days = Weekdays(); }), F::NoWeekdays);
    EXPECT_EQ(con([](LineTripVersion& v) { v.lines = {pezzo("LN-000009")}; }), F::LineUnknown);
    EXPECT_EQ(con([](LineTripVersion& v) { v.lines.pop_back(); }, 1), F::Parts);
    const auto coincidenza = [](const char* luogo, const char* quando, ConnectionKind k) { return Connection{Ref{luogo, {}}, "treno n. 3", ora(quando), k, {}}; };
    EXPECT_EQ(con([&](LineTripVersion& v) { v.connections = {coincidenza("F-SORGENTA", "06:00", ConnectionKind::WaitArrival)}; }), F::ConnectionNotOnTrip);
    EXPECT_EQ(con([&](LineTripVersion& v) { v.connections = {coincidenza("F-STAZIONE", "06:04", ConnectionKind::WaitArrival)}; }), F::ConnectionWait);
    EXPECT_EQ(con([&](LineTripVersion& v) { v.connections = {coincidenza("F-STAZIONE", "06:03", ConnectionKind::WaitArrival)}; }), F::None);
    EXPECT_EQ(con([&](LineTripVersion& v) { v.connections = {coincidenza("F-PRADELLO", "06:26", ConnectionKind::GuaranteeDeparture)}; }), F::ConnectionGuarantee);
    // P5: contratti diversi della stessa azienda si', di aziende diverse no.
    r.lines[1].contract = Ref{"CT-SCU", {}};
    EXPECT_EQ(con([](LineTripVersion&) {}, 1), F::None);
    r.lines[1].contract = Ref{"CT-LIN-BETA", {}};
    EXPECT_EQ(con([](LineTripVersion&) {}, 1), F::DifferentCompanies);
}

// P13: la base che arriva a un calendario del registro passando da un altro calendario.
TEST(Linee, LaBaseCheArrivaAlRegistroPassandoDaUnAltroCalendario) {
    PacchettoInMemoria m = con_registro(base(), due_linee());
    cambia(m, "calendari.json", [](JsonDati& d) {
        d["calendari"].push_back({{"codice", "CAL-GIRO"}, {"dal", "2026-09-01"}, {"al", "2027-08-31"}, {"giorni", {"lunedi"}}, {"aggiunge", {{"calendari", {"CAL-LN-000001"}}}}});
    });
    const Lettura l = lettura(m);
    LineTripVersion v = l.pacchetto.line_register.trips[0].versions[0];
    v.base = "CAL-GIRO";
    EXPECT_EQ(line_content_fault(v, l.pacchetto.line_register, Index(l.pacchetto)).fault, LineContentFault::BaseFromLines);
}

}  // namespace
