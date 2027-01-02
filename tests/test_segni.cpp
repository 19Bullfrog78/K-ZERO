// K-Zero - prove del segno sul turno (K-049, punto 3): una corsa deviata, o con un orario o un percorso nuovo, si vede in cima al turno e accanto alla corsa. Dati inventati (seguono_prove.hpp).
#include "segni_corse.hpp"
#include "seguono_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::seguono;

namespace {

const Cambia kDaMarzo = di_linea("CL-000001", "2027-03-01"), kDieci = di_linea("CL-000001", "2027-02-10", "2027-02-19");
const std::string kAlto = "Castelrovo, Alto (F-CASTELROVO-ALTO)";

PacchettoInMemoria con_scelte(const PacchettoInMemoria& m, const std::map<std::string, int>& scelte) {
    PacchettoInMemoria x = m;
    cambia(x, "aziende.json", [&](JsonDati& d) {
        d["schema_versione"] = 9;
        for (const auto& [campo, n] : scelte) d["aziende"][0][campo] = n;
    });
    return x;
}
// Le righe del turno nella giornata, e quella della corsa.
struct Visto {
    std::string turno, in_cima, corsa;
    JsonDati json, elemento;
};
Visto visto(const PacchettoInMemoria& m, const char* data, const std::string& turno = "T-PROVA", const std::string& corsa = "C-CL-000001") {
    Visto v;
    v.turno = giornata_testo(m, data, turno);
    v.in_cima = v.turno.substr(0, v.turno.find("   Persona:"));
    for (std::size_t i = 0, j; (j = v.turno.find('\n', i)) != std::string::npos; i = j + 1)
        if (const std::string r = v.turno.substr(i, j - i); contiene(r, "  corsa " + corsa) || contiene(r, ": corsa " + corsa)) v.corsa += r + "\n";
    const JsonDati t = nella_giornata(m, data, turno);
    if (t.is_null()) return v;
    v.json = t.value("cambi", JsonDati());
    for (const JsonDati& e : t.at("elementi"))
        if (e.contains("corsa") && e.at("corsa").get<std::string>().rfind(corsa, 0) == 0) v.elemento = e.value("cambio", JsonDati());
    // kzero turni --data dice le stesse cose.
    const std::string elenco = elenco_turni(m, [&](auto& p) { p.turno = turno; p.data = giorno(data); }).uscita;
    const JsonDati j = JsonDati::parse(elenco_turni(m, [&](auto& p) { p.turno = turno; p.data = giorno(data); }, true).uscita).at("turni")[0].at("versioni")[0];
    EXPECT_EQ(j.value("cambi", JsonDati()), v.json) << data;
    for (const char* x : {"TURNO CAMBIATO", "DEVIATA", "ORARIO NUOVO", "PERCORSO NUOVO"}) EXPECT_EQ(contiene(elenco, x), contiene(v.turno, x)) << data << " " << x << "\n" << elenco;
    return v;
}
void senza_segno(const PacchettoInMemoria& m, const char* data, const std::string& turno = "T-PROVA") {
    const Visto v = visto(m, data, turno);
    EXPECT_TRUE(v.json.is_null()) << data << v.json;
    for (const char* x : {"TURNO CAMBIATO", "DEVIATA", "ORARIO NUOVO", "PERCORSO NUOVO"}) NON_C_E(v.turno, x);
}

}  // namespace

// Una deviazione: in tutti i suoi giorni, in cima e accanto alla corsa, mai dopo. Sabotaggi: manca in cima; manca alla corsa; resta dopo la deviazione.
TEST(Segni, UnaDeviazione) {
    const PacchettoInMemoria d = comando(con_scelte(mandato(), {{"minuti_prima_della_partenza", 3}}), "nuova-deviazione", kDieci,
                                         {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    const std::string segno = "DEVIATA fino al 2027-02-19 (Lavori): non passa da " + kAlto + "; parte alle 05:59, di solito 06:03";
    for (const char* g : {"2027-02-10", "2027-02-15", "2027-02-19"}) {
        const Visto v = visto(d, g);
        C_E(v.in_cima, "   TURNO CAMBIATO: comincia alle 05:38, di solito alle 05:40.\n   " + segno + ". Corsa delle 05:59 (C-CL-000001-D1).\n");
        C_E(v.corsa, "; " + segno);
    }
    for (const char* g : {"2027-02-09", "2027-02-22"}) senza_segno(d, g);
    // Ogni ruolo; chi non ha la corsa di prima (S11), o chi comincia alla solita ora, non ha "TURNO CAMBIATO".
    const Visto a = visto(d, "2027-02-10", "T-ASSISTE");
    C_E(a.in_cima, "TURNO CAMBIATO: comincia alle 05:59, di solito alle 06:03.\n   " + segno);
    senza_segno(d, "2027-02-10", "T-SOLO");
    // Chiusa prima, finisce prima.
    const PacchettoInMemoria corta = comando(d, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-12"}).m;
    C_E(visto(corta, "2027-02-10").in_cima, "DEVIATA fino al 2027-02-12 (Lavori)");
    senza_segno(corta, "2027-02-15");
    // Aperta: la fine non e' ancora decisa.
    const PacchettoInMemoria aperta = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10"), {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO", "aggiungi fermata dopo F-STAZIONE: 06:18 / F-CASTELROVO"}).m;
    const Visto p = visto(aperta, "2027-04-07");
    C_E(p.in_cima, "   DEVIATA, fine non ancora decisa (Lavori): non passa da " + kAlto + "; passa da ");
    C_E(p.corsa, "F-CASTELROVO)");
    NON_C_E(p.in_cima, "TURNO CAMBIATO");
    EXPECT_EQ(p.json.at("turno_cambiato"), JsonDati());
    EXPECT_EQ(p.elemento.at("al"), JsonDati());
    // JSON.
    const Visto j = visto(d, "2027-02-10");
    EXPECT_EQ(j.json.at("turno_cambiato"), JsonDati::parse(R"({"comincia":{"adesso":"05:38","di_solito":"05:40","prima":null,"dal":null},"finisce":null})"));
    JsonDati corsa = j.elemento;
    corsa["corsa"] = "C-CL-000001-D1";
    corsa["ora"] = "05:59";
    EXPECT_EQ(j.json.at("corse"), JsonDati::array({corsa}));
    EXPECT_EQ(corsa.at("tipo"), "deviata");
    EXPECT_EQ(corsa.at("motivo"), "Lavori");
    EXPECT_EQ(corsa.at("non_passa_da")[0].at("codice"), "F-CASTELROVO-ALTO");
}

// Un orario o un percorso nuovo: 14 giorni di calendario se l'azienda non scrive altro, 0 = mai. Sabotaggi: un giorno di troppo; un giorno di meno.
TEST(Segni, UnOrarioNuovoPerNGiorni) {
    const Righe ora = {"orario: F-STAZIONE 05:59"};
    const PacchettoInMemoria m = comando(mandato(), "cambia-corsa-linea", kDaMarzo, ora).m;
    const std::string segno = "ORARIO NUOVO dal 2027-03-01: 05:59, prima 06:03";
    for (const char* g : {"2027-03-01", "2027-03-12"}) {
        const Visto v = visto(m, g);
        C_E(v.in_cima, "   " + segno + ". Corsa delle 05:59 (C-CL-000001-V2).\n");
        C_E(v.corsa, "; " + segno);
    }
    for (const char* g : {"2027-02-26", "2027-03-15", "2027-03-16"}) senza_segno(m, g);   // il 14 e' l'ultimo: una domenica
    const auto per = [&](int n) { return comando(con_scelte(mandato(), {{"giorni_segno_cambio", n}}), "cambia-corsa-linea", kDaMarzo, ora).m; };
    C_E(visto(per(5), "2027-03-05").in_cima, segno);
    senza_segno(per(4), "2027-03-05");
    senza_segno(per(0), "2027-03-01");
    C_E(visto(per(90), "2027-05-28").in_cima, segno);   // l'89esimo giorno
    senza_segno(per(90), "2027-05-31");
    // Il percorso.
    const Visto p = visto(comando(mandato(), "cambia-corsa-linea", kDaMarzo, {"togli fermata: F-CASTELROVO-ALTO"}).m, "2027-03-02");
    C_E(p.in_cima, "PERCORSO NUOVO dal 2027-03-01: non passa da " + kAlto + ". Corsa delle 06:03");
    EXPECT_EQ(p.elemento.at("tipo"), "percorso_nuovo");
    // La partenza resta: la prima fermata che cambia.
    C_E(visto(comando(mandato(), "cambia-corsa-linea", kDaMarzo, {"orario: F-PRADELLO 06:29"}).m, "2027-03-02").in_cima, "ORARIO NUOVO dal 2027-03-01: ");
    C_E(visto(comando(mandato(), "cambia-corsa-linea", kDaMarzo, {"orario: F-CASTELROVO-ALTO 06:17", "orario: F-PRADELLO 06:29"}).m, "2027-03-02").in_cima, kAlto + " 06:17, prima 06:18, e un'altra fermata");
}

// Conta solo quello che cambia per chi guida. Sabotaggio: il segno su un cambio di soli km.
TEST(Segni, NonContaQuelloCheNonCambiaPerChiGuida) {
    for (const Righe& r : std::vector<Righe>{{"km: F-PRADELLO pieni 6,2"}, {"nota: Una nota"}, {"giorni: lunedi, martedi, mercoledi, giovedi"}}) {
        senza_segno(comando(mandato(), "cambia-corsa-linea", kDaMarzo, r).m, "2027-03-02");
        senza_segno(comando(mandato(), "correggi-corsa-linea", di_linea("CL-000001", "", "", 0, 1), r, "2027-02-10").m, "2027-02-11");
    }
}

// S12: il pezzo. L'orario nuovo lo vede solo chi fa il pezzo che cambia; la deviazione tutti e due.
TEST(Segni, IlPezzo) {
    const Righe fine = {"orario: F-PRADELLO 10:29"};
    const PacchettoInMemoria v = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000004", "2027-03-01"), fine).m;
    senza_segno(v, "2027-03-02", "T-UNO");
    C_E(visto(v, "2027-03-02", "T-DUE", "C-CL-000004").in_cima, "ORARIO NUOVO dal 2027-03-01: ");
    const PacchettoInMemoria d = comando(mandato(), "nuova-deviazione", di_linea("CL-000004", "2027-02-10", "2027-02-19"), con({"motivo: Lavori"}, fine)).m;
    C_E(visto(d, "2027-02-10", "T-UNO", "C-CL-000004").in_cima, "   DEVIATA fino al 2027-02-19 (Lavori). Corsa delle 10:00 (C-CL-000004-D1).\n");
    C_E(visto(d, "2027-02-10", "T-DUE", "C-CL-000004").in_cima, "DEVIATA fino al 2027-02-19 (Lavori): ");
}

// Il punto di cambio spostato: ognuno legge solo le fermate del suo pezzo, di prima e di adesso. Sabotaggio: il pezzo di prima cercato solo per luogo (T-UNO leggerebbe "non passa da Pradello").
TEST(Segni, IlPezzoConUnAltroPuntoDiCambio) {
    const PacchettoInMemoria m = del_turno(mandato(), "correggi-turno", "--turno T-DUE --versione 1", {"mezzo: ALFA-10"}).m;
    const PacchettoInMemoria d = comando(m, "nuova-deviazione", di_linea("CL-000004", "2027-02-10", "2027-02-19"),
                                         {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO", "aggiungi fermata dopo F-STAZIONE: 10:18 / F-CASTELROVO", "turno T-UNO: pezzo: da F-STAZIONE / a F-CASTELROVO",
                                          "turno T-DUE: pezzo: da F-CASTELROVO / a F-PRADELLO"}).m;
    for (const char* t : {"T-UNO", "T-DUE"}) {
        const Visto v = visto(d, "2027-02-10", t, "C-CL-000004");
        C_E(v.in_cima, "DEVIATA fino al 2027-02-19 (Lavori): non passa da " + kAlto + "; passa da ");
        for (const char* x : {"F-PRADELLO", "F-STAZIONE"}) NON_C_E(v.in_cima, x);
    }
}

// D7: si conta dal primo giorno, dalla data scritta in poi, in cui la corsa gira davvero con quell'orario. Sabotaggi: contato dalla data della versione quando la lettera e' arrivata tardi;
// contato dal primo giorno anche se era deviata o annullata.
TEST(Segni, DaQuandoSiConta) {
    const Righe ora = {"orario: F-STAZIONE 05:59"};
    // Scritta il 22 marzo per il 1 marzo: 14 giorni dal 22 (il 22-24 gira, poi le vacanze di Pasqua).
    const PacchettoInMemoria tardi = comando(mandato(), "cambia-corsa-linea", kDaMarzo, ora, "2027-03-22").m;
    senza_segno(tardi, "2027-03-19");
    C_E(visto(tardi, "2027-03-22").in_cima, "ORARIO NUOVO dal 2027-03-01: 05:59, prima 06:03");
    C_E(visto(tardi, "2027-04-02").in_cima, "ORARIO NUOVO dal 2027-03-01");
    senza_segno(tardi, "2027-04-05");
    // Le prime due settimane annullata, o deviata: si conta dal 15.
    const PacchettoInMemoria ferma = comando(ferma_corse(mandato(), "CL-000001", "2027-03-01", "2027-03-12").m, "cambia-corsa-linea", kDaMarzo, ora).m;
    const PacchettoInMemoria deviata = comando(comando(mandato(), "cambia-corsa-linea", kDaMarzo, ora).m, "nuova-deviazione", di_linea("CL-000001", "2027-03-01", "2027-03-12"), kSalta).m;
    for (const PacchettoInMemoria* m : {&ferma, &deviata}) {
        C_E(visto(*m, "2027-03-15").in_cima, "ORARIO NUOVO dal 2027-03-01: 05:59, prima 06:03");
        C_E(visto(*m, "2027-03-24").in_cima, "ORARIO NUOVO");
        senza_segno(*m, "2027-03-31");
    }
    const Visto d = visto(deviata, "2027-03-02");
    C_E(d.in_cima, "DEVIATA fino al 2027-03-12");
    NON_C_E(d.in_cima, "ORARIO NUOVO");
}

// D8: una correzione. "Prima" e' quello che la corsa faceva l'ultimo giorno in cui ha girato. Sabotaggio: corretta due volte a giorni di distanza, senza segno.
TEST(Segni, UnaCorrezione) {
    const Cambia la_prima = di_linea("CL-000001", "", "", 0, 1);
    const auto corretta = [&](const PacchettoInMemoria& m, const char* ora, const char* data) { return comando(m, "correggi-corsa-linea", la_prima, {std::string("orario: F-STAZIONE ") + ora}, data).m; };
    const PacchettoInMemoria a = corretta(mandato(), "05:59", "2027-02-10");
    senza_segno(a, "2027-02-09");
    C_E(visto(a, "2027-02-10").in_cima, "ORARIO NUOVO dal 2027-02-10: 05:59, prima 06:03");
    NON_C_E(visto(a, "2027-02-10").in_cima, "TURNO CAMBIATO");   // senza un minimo le attivita' non si spostano, e il turno comincia alla solita ora
    C_E(visto(a, "2027-02-23").in_cima, "ORARIO NUOVO");
    senza_segno(a, "2027-02-24");
    // Ricorretta dopo cinque giorni, com'era.
    const PacchettoInMemoria b = corretta(a, "06:03", "2027-02-15");
    C_E(visto(b, "2027-02-16").in_cima, "ORARIO NUOVO dal 2027-02-15: 06:03, prima 05:59");
    senza_segno(b, "2027-02-10");   // in quei giorni i dati dicono 06:03, come prima della correzione del 10
    // Ricorretta lo stesso giorno: con le 05:59 non si e' mai girato, e per chi guida non cambia niente.
    senza_segno(corretta(a, "06:03", "2027-02-10"), "2027-02-11");
    C_E(visto(corretta(a, "06:01", "2027-02-10"), "2027-02-11").in_cima, "ORARIO NUOVO dal 2027-02-10: 06:01, prima 06:03");
    // Corretta prima di cominciare: conta solo la versione di prima.
    const PacchettoInMemoria v2 = comando(comando(mandato(), "cambia-corsa-linea", kDaMarzo, {"orario: F-STAZIONE 05:59"}).m, "correggi-corsa-linea", di_linea("CL-000001", "", "", 0, 2), {"orario: F-STAZIONE 06:00"}, "2027-02-10").m;
    C_E(visto(v2, "2027-03-02").in_cima, "ORARIO NUOVO dal 2027-03-01: 06:00, prima 06:03");
    // La prima versione non ha un prima. Le fermate di prima stanno solo dove servono.
    senza_segno(mandato(), "2026-09-14");
    JsonDati l = documento(a, "linee.json");
    EXPECT_EQ(l.at("schema_versione"), 4);
    const JsonDati c = corsa_json(a).at("versioni")[0].at("correzioni").back();
    EXPECT_EQ(c.at("fermate_di_prima"), JsonDati::parse(R"([{"orario":"06:03","luogo":"F-STAZIONE"},{"orario":"06:18","luogo":"F-CASTELROVO-ALTO"},{"orario":"06:27","luogo":"F-PRADELLO"}])"));
    EXPECT_FALSE(corsa_json(comando(mandato(), "correggi-corsa-linea", la_prima, {"km: F-PRADELLO pieni 6,2"}, "2027-02-10").m).at("versioni")[0].at("correzioni").back().contains("fermate_di_prima"));
}

// 3d: le corse annullate vengono prima; i preavvisi insieme. Sabotaggio: il segno davanti a NON SI FA. Mai niente che faccia credere che qualcuno e' stato avvisato.
TEST(Segni, LOrdine) {
    PacchettoInMemoria m = comando(con_scelte(mandato(), {{"minuti_prima_della_partenza", 3}}), "nuova-deviazione", kDieci, {"motivo: Lavori", "orario: F-STAZIONE 05:59", "turni: come proposto"}).m;
    m = ferma_corse(m, "CL-000001", "2027-02-11", "2027-02-11").m;
    const Visto v = visto(m, "2027-02-11");
    // Annullata con la conferma: accanto alla corsa prima NON SI FA, poi DEVIATA; in cima solo l'ora, che e' ancora quella di quei giorni.
    ASSERT_NE(v.corsa.find("NON SI FA"), std::string::npos) << v.turno;
    EXPECT_LT(v.corsa.find("NON SI FA"), v.corsa.find("DEVIATA"));
    C_E(v.in_cima, "TURNO CAMBIATO: comincia alle 05:38, di solito alle 05:40.");
    NON_C_E(v.in_cima, "DEVIATA");
    EXPECT_EQ(v.json.at("corse"), JsonDati::array());
    // Senza la conferma l'autista si presenta: in cima tutte e due, prima SENZA CONFERMA.
    PacchettoInMemoria senza = m;
    cambia(senza, "linee.json", [](JsonDati& d) { per_codice_json(d["corse"], "CL-000001")["interruzioni"][0].erase("conferma"); });
    const Visto s = visto(senza, "2027-02-11");
    ASSERT_NE(s.in_cima.find("SENZA CONFERMA"), std::string::npos) << s.turno;
    EXPECT_LT(s.in_cima.find("SENZA CONFERMA"), s.in_cima.find("DEVIATA"));
    for (const char* x : {"avvisat", "sapere"}) NON_C_E(s.in_cima, x);
    // Una corsa annullata tolta dall'elenco non ha un segno: lo dice la riga NON SI FA. L'ora del turno resta detta (sabotaggio: con la corsa tolta sparisce anche TURNO CAMBIATO).
    PacchettoInMemoria tolta = m;
    cambia(tolta, "aziende.json", [](JsonDati& d) { d["schema_versione"] = 9; d["aziende"][0]["corse_annullate"] = {{"come_si_vede", "tolta"}}; });
    const Visto via = visto(tolta, "2027-02-11");
    NON_C_E(via.turno, "DEVIATA");
    C_E(via.in_cima, "TURNO CAMBIATO: comincia alle 05:38, di solito alle 05:40.");
}

// Un pacchetto con le linee ma senza cambi: nessun campo nuovo. Un file della versione 3 si legge ancora, e "fermate_di_prima" li' non c'e'.
TEST(Segni, SenzaCambiNienteDiNuovo) {
    for (const char* g : {"2027-02-10", "2027-03-02"}) {
        const std::string j = giornata(mandato(), g, true).uscita;
        NON_C_E(j, "\"cambi\"");
        NON_C_E(j, "\"cambio\"");
    }
    PacchettoInMemoria m = mandato();
    cambia(m, "linee.json", [](JsonDati& d) { d["schema_versione"] = 3; });
    EXPECT_EQ(uscite(m, {"2027-02-10"}), uscite(mandato(), {"2027-02-10"}));
    PacchettoInMemoria a = comando(mandato(), "correggi-corsa-linea", di_linea("CL-000001", "", "", 0, 1), {"orario: F-STAZIONE 05:59"}, "2027-02-10").m;
    cambia(a, "linee.json", [](JsonDati& d) { d["schema_versione"] = 3; });
    EXPECT_THROW(lettura(a), std::logic_error);
}

// La regola da sola: un anello, un capolinea spostato, una fermata senza fermarsi, l'ordine.
TEST(Segni, LeFermate) {
    const auto f = [](std::vector<std::tuple<const char*, int, bool>> v) {
        std::vector<LineStop> s;
        for (const auto& [l, m, t] : v) {
            LineStop x;
            x.place = l;
            x.time = m;
            x.transit = t;
            s.push_back(x);
        }
        return s;
    };
    const auto base = f({{"A", 10, false}, {"B", 20, false}, {"C", 30, false}});
    EXPECT_FALSE(stops_change(base, base, 0, 2).any());
    EXPECT_TRUE(same_stops(base, base));
    const StopsChange capo = stops_change(base, f({{"D", 10, false}, {"B", 20, false}, {"C", 30, false}}), 0, 2);
    EXPECT_EQ(capo.skipped, std::vector<Code>{"A"});
    EXPECT_EQ(capo.added, std::vector<Code>{"D"});
    EXPECT_FALSE(stops_change(base, f({{"D", 10, false}, {"B", 20, false}, {"C", 30, false}}), 1, 2).any());
    EXPECT_EQ(stops_change(base, f({{"A", 10, false}, {"B", 20, true}, {"C", 30, false}}), 0, 2).no_longer_stops, std::vector<Code>{"B"});
    EXPECT_TRUE(stops_change(base, f({{"A", 10, false}, {"C", 20, false}, {"B", 30, false}}), 0, 2).order);
    const auto anello = f({{"A", 10, false}, {"B", 20, false}, {"A", 30, false}, {"C", 40, false}});
    EXPECT_FALSE(stops_change(anello, anello, 2, 3).any());
    const StopsChange ultima = stops_change(anello, f({{"A", 10, false}, {"B", 20, false}, {"A", 30, false}, {"C", 41, false}}), 2, 3);
    ASSERT_EQ(ultima.times.size(), 1u);
    EXPECT_EQ(ultima.times[0].place, "C");
    EXPECT_FALSE(ultima.first_time);
}

// C3: la correzione ha spostato la presa, e il turno comincia prima. In cima si dice anche quello, negli stessi giorni di ORARIO NUOVO, finche' le ore del turno sono ancora quelle.
// Sabotaggi: il segno manca; dura un giorno di troppo; resta dopo che il turno e' stato cambiato ancora.
TEST(Segni, IlTurnoCominciaPrimaDopoUnaCorrezione) {
    const Cambia la_prima = di_linea("CL-000001", "", "", 0, 1);
    const PacchettoInMemoria m = azienda(mandato(), 3), a = comando(m, "correggi-corsa-linea", la_prima, {"orario: F-STAZIONE 05:59", "turni: come proposto"}, "2027-01-20").m;
    const std::string riga = "   TURNO CAMBIATO dal 2027-01-20: comincia alle 05:38, prima alle 05:40.\n", orario = "   ORARIO NUOVO dal 2027-01-20: 05:59, prima 06:03. Corsa delle 05:59 (C-CL-000001).\n";
    for (const char* g : {"2027-01-20", "2027-01-21", "2027-02-02"}) C_E(visto(a, g).in_cima, riga + orario);
    EXPECT_EQ(visto(a, "2027-01-21").json.at("turno_cambiato"), JsonDati::parse(R"({"comincia":{"adesso":"05:38","di_solito":null,"prima":"05:40","dal":"2027-01-20"},"finisce":null})"));
    senza_segno(a, "2027-01-19");
    senza_segno(a, "2027-02-03");
    EXPECT_EQ(turno_json(a, "T-PROVA").at("versioni")[0].at("correzioni").back().at("ore_di_prima"),
              JsonDati::parse(R"([{"corsa":"C-CL-000001","adesso":{"dalle":"05:38","alle":"08:04"},"prima":{"dalle":"05:40","alle":"08:04"},"ha_girato":true}])"));
    // Chi comincia con la corsa stessa: basta ORARIO NUOVO.
    const PacchettoInMemoria con_assistente = del_turno(m, "nuovo-turno", "--turno T-ACCANTO --azienda ALFA --ruolo assistente --dal 2026-09-14 --al 2027-06-10",
                                                        {"calendario: CAL-FERIALI", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000001"}).m;
    const Visto accanto = visto(comando(con_assistente, "correggi-corsa-linea", la_prima, {"orario: F-STAZIONE 05:59", "turni: come proposto"}, "2027-01-20").m, "2027-01-21", "T-ACCANTO");
    C_E(accanto.in_cima, "ORARIO NUOVO dal 2027-01-20");
    NON_C_E(accanto.in_cima, "TURNO CAMBIATO");
    // Il turno cambiato ancora: le ore non sono piu' quelle. Cambiato in altro, da una versione nuova: le ore sono le stesse, e il segno resta.
    NON_C_E(visto(del_turno(a, "correggi-turno", "--turno T-PROVA --versione 1", {"orario: PRESA 05:38 / 05:36-05:46"}).m, "2027-01-21").in_cima, "TURNO CAMBIATO");
    const PacchettoInMemoria nota = del_turno(a, "cambia-turno", "--turno T-PROVA --dal 2027-01-25", {"nota: Chiavi in ufficio"}).m;
    C_E(visto(nota, "2027-01-26").in_cima, riga);
    // Un giorno deviato dice la deviazione: di solito, adesso, il turno comincia alle 05:38.
    const PacchettoInMemoria deviata = comando(a, "nuova-deviazione", di_linea("CL-000001", "2027-01-27", "2027-01-28"), {"motivo: Lavori", "orario: F-STAZIONE 05:55", "turni: come proposto"}, "2027-01-20").m;
    C_E(visto(deviata, "2027-01-27").in_cima, "TURNO CAMBIATO: comincia alle 05:34, di solito alle 05:38.\n   DEVIATA fino al 2027-01-28");
    C_E(visto(deviata, "2027-01-29").in_cima, riga);
    // Deviata senza toccare le ore: anche li' parla solo la deviazione, come per ORARIO NUOVO. Sabotaggio: nel giorno deviato resta il segno della correzione.
    const Visto salta = visto(comando(a, "nuova-deviazione", di_linea("CL-000001", "2027-01-27", "2027-01-28"), {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO"}, "2027-01-20").m, "2027-01-27");
    C_E(salta.in_cima, "DEVIATA fino al 2027-01-28");
    NON_C_E(salta.in_cima, "TURNO CAMBIATO");
}

// "Prima" e' quello che il turno ha fatto davvero (D8). Sabotaggio: "prima" preso da ore che non hanno mai girato.
TEST(Segni, LeOreDiPrimaDelTurno) {
    const Cambia la_prima = di_linea("CL-000001", "", "", 0, 1);
    const auto corretta = [&](const PacchettoInMemoria& m, const char* ora, const char* data) { return comando(m, "correggi-corsa-linea", la_prima, {std::string("orario: F-STAZIONE ") + ora, "turni: come proposto"}, data).m; };
    const PacchettoInMemoria m = azienda(mandato(), 3), a = corretta(m, "05:59", "2027-01-20");
    // Ricorretta lo stesso giorno: con le 05:38 non si e' mai cominciato.
    C_E(visto(corretta(a, "05:57", "2027-01-20"), "2027-01-21").in_cima, "TURNO CAMBIATO dal 2027-01-20: comincia alle 05:36, prima alle 05:40.");
    // Dopo cinque giorni: si cominciava alle 05:38.
    const PacchettoInMemoria c = corretta(a, "05:57", "2027-01-25");
    C_E(visto(c, "2027-01-26").in_cima, "TURNO CAMBIATO dal 2027-01-25: comincia alle 05:36, prima alle 05:38.");
    // Una versione del turno che comincia dopo, con altre ore: non ha mai girato, e "prima" non si dice.
    const PacchettoInMemoria dopo = corretta(del_turno(m, "cambia-turno", "--turno T-PROVA --dal 2027-01-25", {"orario: PRESA 05:40 / 05:35-05:50"}).m, "05:59", "2027-01-20");
    C_E(visto(dopo, "2027-01-21").in_cima, "TURNO CAMBIATO dal 2027-01-20: comincia alle 05:38, prima alle 05:40.");
    C_E(visto(dopo, "2027-01-26").in_cima, "TURNO CAMBIATO dal 2027-01-20: comincia alle 05:33.\n");
    EXPECT_TRUE(visto(dopo, "2027-01-26").json.at("turno_cambiato").at("comincia").at("prima").is_null());
    // In giorni diversi le ore di prima erano diverse, e quelle di adesso sono uguali: l'ora nuova senza "prima".
    const PacchettoInMemoria lunedi = corretta(del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1", {"sostituisci PRESA 05:40: attivita: PRESA / L-RIMESSA-ALFA / 05:40-05:50 / giorni martedi, mercoledi, giovedi, venerdi, sabato",
                                                                                                               "aggiungi attivita: PRESA / L-RIMESSA-ALFA / 05:38-05:47 / giorni lunedi"}).m, "05:59", "2027-02-10");
    C_E(visto(lunedi, "2027-02-11").in_cima, "TURNO CAMBIATO dal 2027-02-10: comincia alle 05:38.\n");
}

// La fine del turno, due corse corrette lo stesso giorno, e una corsa annullata. Sabotaggi: la fine non si dice; con due correzioni se ne dice una sola; il turno comincia con la corsa, e si segna lo stesso.
TEST(Segni, LaFineDelTurnoDopoUnaCorrezione) {
    const auto corretta = [](const PacchettoInMemoria& m, const char* corsa, const char* ora) { return comando(m, "correggi-corsa-linea", di_linea(corsa, "", "", 0, 1), {std::string("orario: ") + ora, "turni: come proposto"}, "2027-01-20").m; };
    const PacchettoInMemoria m = azienda(mandato(), 3), fine = corretta(m, "CL-000002", "F-PRADELLO 07:55");
    C_E(visto(fine, "2027-01-21", "T-PROVA", "C-CL-000002").in_cima, "   TURNO CAMBIATO dal 2027-01-20: finisce alle 08:07, prima alle 08:04.\n   ORARIO NUOVO dal 2027-01-20: ");
    for (const PacchettoInMemoria& due : {corretta(fine, "CL-000001", "F-STAZIONE 05:59"), corretta(corretta(m, "CL-000001", "F-STAZIONE 05:59"), "CL-000002", "F-PRADELLO 07:55")}) {
        C_E(visto(due, "2027-01-21").in_cima, "   TURNO CAMBIATO dal 2027-01-20: comincia alle 05:38, prima alle 05:40; finisce alle 08:07, prima alle 08:04.\n");
        // Annullata la prima corsa, con la conferma: l'ora del turno resta detta, il segno della corsa no.
        const Visto a = visto(ferma_corse(due, "CL-000001", "2027-02-01", "2027-02-01").m, "2027-02-01");
        C_E(a.in_cima, "TURNO CAMBIATO dal 2027-01-20: comincia alle 05:38, prima alle 05:40; finisce alle 08:07, prima alle 08:04.");
        NON_C_E(a.in_cima, "05:59, prima 06:03");
    }
    // Comincia con la corsa corretta (lo dice ORARIO NUOVO) e finisce con una pulizia spostata: solo la fine.
    const PacchettoInMemoria pulisce = del_turno(m, "nuovo-turno", "--turno T-PULISCE --azienda ALFA --ruolo assistente --dal 2026-09-14 --al 2027-06-10",
                                                 {"calendario: CAL-FERIALI", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000001", "attivita: PULIZIA / F-PRADELLO / 06:28-06:38"}).m;
    const Visto v = visto(comando(pulisce, "correggi-corsa-linea", di_linea("CL-000001", "", "", 0, 1), {"orario: F-STAZIONE 05:59", "orario: F-PRADELLO 06:30", "turni: come proposto"}, "2027-01-20").m, "2027-01-21", "T-PULISCE");
    C_E(v.in_cima, "   TURNO CAMBIATO dal 2027-01-20: finisce alle 06:40, prima alle 06:38.\n   ORARIO NUOVO dal 2027-01-20: ");
}
