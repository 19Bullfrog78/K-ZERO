// K-Zero - prove dei turni che seguono le linee (K-049, punto 1): chi faceva la corsa la fa ancora, con lo stesso comando. Dati inventati (seguono_prove.hpp).
#include "seguono_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::seguono;

namespace {

const std::string kCoda = "; VUOTO 06:30-06:42; C-CL-000002 07:25-07:49; VUOTO 07:52-08:04";
std::string giornata_con(const std::string& corsa) { return "PRESA 05:40-05:50; VUOTO 05:50-05:58; " + corsa + kCoda; }
const std::string kSolita = giornata_con("C-CL-000001 06:03-06:27"), kDeviata = giornata_con("C-CL-000001-D1 06:03-06:27");
const std::vector<const char*> kGiorni = {"2027-02-09", "2027-02-10", "2027-02-12", "2027-02-15", "2027-02-19", "2027-02-22"};

PacchettoInMemoria deviata(const PacchettoInMemoria& m = mandato(), const Righe& altre = {}) { return comando(m, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), con(kSalta, altre)).m; }
// Il turno scritto a mano del caso b): dal 10 al 19 una versione sua, con la sola corsa deviata.
PacchettoInMemoria a_mano() {
    return del_turno(deviata(mandato(), {"turno T-PROVA: non la fa"}), "cambia-turno", "--turno T-PROVA --dal 2027-02-10 --al 2027-02-19",
                     {"sostituisci C-CL-000001: corsa: C-CL-000001-D1", "sostituisci VUOTO 05:50: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:50-05:58 / km vuoti 1 / serve a C-CL-000001-D1"})
        .m;
}
// T-AIUTO ha solo la corsa deviata di CL-000003 (che di solito e' di T-SOLO), dal 10 fino ad "al".
PacchettoInMemoria con_aiuto(const char* al = "2027-02-19", const char* fine_di_solo = "") {
    PacchettoInMemoria m = mandato();
    if (*fine_di_solo) m = del_turno(m, "fine-turno", std::string("--turno T-SOLO --dal ") + fine_di_solo).m;
    m = comando(m, "nuova-deviazione", di_linea("CL-000003", "2027-02-10", al), {"motivo: Lavori", "orario: F-PRADELLO 09:30", "turno T-SOLO: non la fa"}).m;
    m = del_turno(m, "nuovo-turno", std::string("--turno T-AIUTO --azienda ALFA --ruolo autista --dal 2027-02-10 --al ") + al,
                  {"calendario: CAL-FERIALI", "mezzo: ALFA-10", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000003-D1"}).m;
    cambia(m, "servizi_fissi.json", [](JsonDati& d) { d["servizi_fissi"].push_back({{"codice", "SF-T-AIUTO"}, {"turno", "T-AIUTO"}, {"persona", "P-Z"}, {"calendario", "CAL-FERIALI"}}); });
    return m;
}

}  // namespace

// Caso a): un cambio per sempre. Sabotaggio: il turno non segue con cambia-corsa-linea.
TEST(Seguono, UnCambioPerSempre) {
    const Passo p = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:01"});
    EXPECT_EQ(cosa_fa(p.m, "2027-02-26", "T-PROVA"), kSolita);
    EXPECT_EQ(cosa_fa(p.m, "2027-03-01", "T-PROVA"), giornata_con("C-CL-000001-V2 06:01-06:27"));
    EXPECT_EQ(cosa_fa(p.m, "2027-03-02", "T-ASSISTE"), "C-CL-000001-V2 06:01-06:27");   // ogni ruolo. Sabotaggio: solo gli autisti
    C_E(p.uscita, "I TURNI CHE SEGUONO (con lo stesso comando):\n  - turno T-PROVA, dal 2027-03-01 al 2027-06-10 (72 giornate): fa la corsa C-CL-000001-V2 al posto di C-CL-000001.\n");
    C_E(p.uscita, "  - turno T-ASSISTE, dal 2027-03-01 al 2027-06-10 (72 giornate): fa la corsa C-CL-000001-V2");
    for (const char* x : {"Da fare a mano", "SI DEVE FARE", "il foglio va tolto"}) NON_C_E(p.uscita, x);
    C_E(p.uscita, "DA RISTAMPARE");
    // La stessa versione del turno, con la corsa di prima ancora scritta: serve ai giorni prima. Una correzione sola, con il riferimento del comando.
    EXPECT_EQ(elementi(p.m, "T-PROVA").size(), elementi(mandato(), "T-PROVA").size() + 1);
    JsonDati t = documento(p.m, "turni.json");
    const JsonDati v = versione(per_codice_json(t["turni"], "T-PROVA"), 1);
    EXPECT_EQ(per_codice_json(t["turni"], "T-PROVA").at("versioni").size(), 1u);
    EXPECT_EQ(v.at("correzioni").size(), 2u);
    EXPECT_EQ(v.at("correzioni")[1], JsonDati({{"data", "2027-02-01"}, {"riferimento", "mail di prova"}, {"utente", "TITOLARE"}, {"cosa", {"elementi"}}}));
    senza_errori(p.m, "cambia");
    EXPECT_FALSE(contiene(controlla(p.m).testo(), "K-CTR-080: La corsa C-CL"));
    // Il turno che ha solo lei (T-SOLO): prima "il foglio va tolto", adesso il turno c'e'. Sabotaggio: "il foglio va tolto" per una corsa che si fa.
    const Passo s = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), {"orario: F-STAZIONE 08:55"});
    EXPECT_EQ(cosa_fa(s.m, "2027-03-02", "T-SOLO"), "C-CL-000003-V2 08:55-09:25");
    C_E(s.uscita, "DA RISTAMPARE (un foglio gia' stampato non vale piu'):\n  - turno T-SOLO, dal 2027-03-01 al 2027-06-10 (72 giornate).");
    // Un cambio dopo l'altro, e poi tolto: tutto torna.
    const PacchettoInMemoria due = comando(p.m, "cambia-corsa-linea", di_linea("CL-000001", "2027-04-01"), {"orario: F-STAZIONE 06:02"}).m;
    EXPECT_EQ(cosa_fa(due, "2027-03-31", "T-PROVA"), giornata_con("C-CL-000001-V2 06:01-06:27"));
    EXPECT_EQ(cosa_fa(due, "2027-04-01", "T-PROVA"), giornata_con("C-CL-000001-V3 06:02-06:27"));
    const PacchettoInMemoria via = comando(comando(due, "togli-corsa-linea", di_linea("CL-000001", "", "", 0, 3)).m, "togli-corsa-linea", di_linea("CL-000001", "", "", 0, 2)).m;
    EXPECT_EQ(elementi(via, "T-PROVA"), elementi(mandato(), "T-PROVA"));
    EXPECT_EQ(uscite(via, {"2027-02-26", "2027-03-02", "2027-04-02"}), uscite(mandato(), {"2027-02-26", "2027-03-02", "2027-04-02"}));
}

// Corretta una corsa (stesso codice, altra ora), gli elementi del turno restano in ordine anche quando nel turno non cambia altro. Trovato con la prova a caso.
TEST(Seguono, LOrdineDopoUnaCorrezione) {
    const PacchettoInMemoria d = comando(mandato(), "nuova-deviazione", di_linea("CL-000002", "2027-02-10", "2027-02-19"), {"motivo: Lavori", "orario: F-STAZIONE 07:20"}).m;
    const PacchettoInMemoria c = comando(d, "correggi-deviazione", di_linea("CL-000002", "", "", 1), {"orario: F-STAZIONE 07:29"}).m;
    senza_errori(c, "corretta");
    C_E(cosa_fa(c, "2027-02-10", "T-PROVA"), "C-CL-000002-D1 07:29-07:49");
}

// Una deviazione, accorciata, riaperta, chiusa, tolta: le date le tiene solo la linea. Sabotaggi: il turno non segue con una deviazione; riaperta o tolta, non torna.
TEST(Seguono, UnaDeviazione) {
    const Passo p = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), kSalta);
    const auto come = [&](const PacchettoInMemoria& m, const std::string& dove, const std::vector<std::string>& attese) {
        for (std::size_t k = 0; k < kGiorni.size(); ++k) EXPECT_EQ(cosa_fa(m, kGiorni[k], "T-PROVA"), attese[k]) << dove << ", " << kGiorni[k];
        senza_errori(m, dove);
    };
    const std::string &s = kSolita, &d = kDeviata;
    come(p.m, "nuova", {s, d, d, d, d, s});
    C_E(p.uscita, "turno T-PROVA, dal 2027-02-10 al 2027-02-19 (8 giornate): fa la corsa C-CL-000001-D1 al posto di C-CL-000001.");
    const Passo corta = comando(p.m, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-12"});
    come(corta.m, "accorciata", {s, d, d, s, s, s});
    C_E(corta.uscita, "turno T-PROVA, dal 2027-02-15 al 2027-02-19 (5 giornate): fa la corsa C-CL-000001 al posto di C-CL-000001-D1.");
    EXPECT_EQ(documento(corta.m, "turni.json"), documento(p.m, "turni.json")) << "il turno non si riscrive: aveva gia' tutte e due le corse";   // P8: nessuna traccia
    const PacchettoInMemoria aperta = comando(corta.m, "chiudi-deviazione", di_linea("CL-000001", "", "", 1, 0, true)).m;
    come(aperta, "riaperta", {s, d, d, d, d, d});
    come(comando(aperta, "chiudi-deviazione", di_linea("CL-000001", "", "2027-02-15", 1)).m, "chiusa", {s, d, d, d, s, s});
    const PacchettoInMemoria via = comando(aperta, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m;
    come(via, "tolta", {s, s, s, s, s, s});
    EXPECT_EQ(elementi(via, "T-PROVA"), elementi(mandato(), "T-PROVA"));
    EXPECT_EQ(uscite(via, kGiorni), uscite(mandato(), kGiorni));
    // Un'attivita' scritta a mano che serve solo alla corsa deviata se ne va con lei: lasciata senza "serve a" ci sarebbe tutti i giorni (S5).
    const PacchettoInMemoria in_piu = del_turno(p.m, "correggi-turno", "--turno T-PROVA --versione 1", {"aggiungi attivita: PULIZIA / F-PRADELLO / 06:27-06:30 / serve a C-CL-000001-D1"}).m;
    C_E(cosa_fa(in_piu, "2027-02-10", "T-PROVA"), "PULIZIA 06:27-06:30");
    EXPECT_EQ(elementi(comando(in_piu, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m, "T-PROVA"), elementi(mandato(), "T-PROVA"));
    // Un blocco che usa la corsa deviata: quello il comando non lo tocca, e si ferma.
    PacchettoInMemoria blocco = p.m;
    cambia(blocco, "blocchi.json", [](JsonDati& d) { d["blocchi"][0]["corse"].push_back("C-CL-000001-D1"); });
    C_E(no(blocco, "togli-deviazione", di_linea("CL-000001", "", "", 1)), "dal blocco");
    // Due corse deviate, in giorni che si incrociano, accorciate e tolte una alla volta. Sabotaggio: la seconda deviazione cambia i giorni della prima.
    PacchettoInMemoria due = comando(p.m, "nuova-deviazione", di_linea("CL-000002", "2027-02-15", "2027-02-26"), {"motivo: Fiera", "orario: F-STAZIONE 07:26"}).m;
    const auto corse = [&](const char* quando) {
        std::string t;
        for (const JsonDati& e : nella_giornata_di(due, quando, "T-PROVA"))
            if (e.contains("corsa")) t += e.at("corsa").get<std::string>().substr(5) + " ";
        return t;
    };
    EXPECT_EQ(corse("2027-02-12"), "000001-D1 000002 ");
    EXPECT_EQ(corse("2027-02-16"), "000001-D1 000002-D1 ");
    EXPECT_EQ(corse("2027-02-22"), "000001 000002-D1 ");
    due = comando(due, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-15"}).m;
    EXPECT_EQ(corse("2027-02-16"), "000001 000002-D1 ");
    due = comando(due, "togli-deviazione", di_linea("CL-000002", "", "", 1)).m;
    EXPECT_EQ(corse("2027-02-16"), "000001 000002 ");
    EXPECT_EQ(corse("2027-02-15"), "000001-D1 000002 ");
}

// Ogni versione del turno (1f): una deviazione su due versioni, e una allungata su una versione che la corsa deviata non l'aveva. Sabotaggi: segue solo la prima versione; allungata, la
// seconda resta senza.
TEST(Seguono, OgniVersioneDelTurno) {
    const PacchettoInMemoria m = del_turno(mandato(), "cambia-turno", "--turno T-PROVA --dal 2027-02-15 --al 2027-02-26", {"mezzo: ALFA-10"}).m;
    const PacchettoInMemoria insieme = deviata(m);
    for (const char* d : {"2027-02-10", "2027-02-16"}) EXPECT_EQ(cosa_fa(insieme, d, "T-PROVA"), kDeviata) << d;
    EXPECT_EQ(cosa_fa(insieme, "2027-02-22", "T-PROVA"), kSolita);
    const PacchettoInMemoria corta = comando(m, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-12"), kSalta).m;
    for (const JsonDati& e : elementi(corta, "T-PROVA", 2)) EXPECT_NE(e.value("corsa", ""), "C-CL-000001-D1") << "quella versione non ha giorni della deviazione";
    const Passo lunga = comando(corta, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-19"});
    EXPECT_EQ(cosa_fa(lunga.m, "2027-02-16", "T-PROVA"), kDeviata);
    C_E(lunga.uscita, "turno T-PROVA (versione 2), dal 2027-02-15 al 2027-02-19 (5 giornate): fa la corsa C-CL-000001-D1");
    senza_errori(lunga.m, "allungata");
    // Lo stesso riaprendola: la versione 2 non aveva la corsa deviata.
    EXPECT_EQ(cosa_fa(comando(corta, "chiudi-deviazione", di_linea("CL-000001", "", "", 1, 0, true)).m, "2027-02-16", "T-PROVA"), kDeviata);
    // I giorni dopo la fine del turno non si vedono, ma annullando la fine il turno ha la corsa giusta.
    const PacchettoInMemoria chiuso = del_turno(mandato(), "fine-turno", "--turno T-PROVA --dal 2027-03-15").m;
    const PacchettoInMemoria dopo = comando(chiuso, "cambia-corsa-linea", di_linea("CL-000001", "2027-04-01"), {"orario: F-STAZIONE 06:01"}).m;
    EXPECT_EQ(cosa_fa(del_turno(dopo, "fine-turno", "--turno T-PROVA --togli").m, "2027-04-01", "T-PROVA"), giornata_con("C-CL-000001-V2 06:01-06:27"));
}

// Caso h): annullata, poi deviata negli stessi giorni. NON SI FA resta nel turno, e quando la corsa torna il turno la fa. Sabotaggio: i giorni annullati saltati.
TEST(Seguono, IGiorniAnnullatiContanoComeGliAltri) {
    const PacchettoInMemoria ferma = ferma_corse(mandato(), "CL-000001", "2027-02-10", "2027-02-12").m;
    const Passo p = comando(ferma, "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-12"), kSalta);
    EXPECT_EQ(cosa_fa(p.m, "2027-02-10", "T-PROVA"), "PRESA 05:40-05:50; VUOTO 05:50-05:58 annullata; C-CL-000001-D1 06:03-06:27 annullata" + kCoda);
    C_E(giornata_testo(p.m, "2027-02-10", "T-PROVA"), "NON SI FA: corsa C-CL-000001-D1");
    C_E(p.uscita, "turno T-PROVA, dal 2027-02-10 al 2027-02-12 (3 giornate): fa la corsa C-CL-000001-D1");
    const Passo torna = rimetti(p.m, "CL-000001", "2027-02-10");
    EXPECT_EQ(cosa_fa(torna.m, "2027-02-10", "T-PROVA"), kDeviata);
    NON_C_E(torna.uscita, "nessuno la fa");
}

// Caso b): un turno scritto a mano con la sola corsa deviata riceve quella di sempre, con il suo "serve a". Sabotaggi: resta senza; "serve a" tolto prima di aggiungere (il vuoto se ne va).
TEST(Seguono, IlTurnoScrittoAMano) {
    const PacchettoInMemoria m = a_mano();
    ASSERT_EQ(cosa_fa(m, "2027-02-15", "T-PROVA"), kDeviata);
    const Passo corta = comando(m, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-12"}, "2027-02-12");
    for (const auto& [quando, cosa] : std::map<const char*, std::string>{{"2027-02-10", kDeviata}, {"2027-02-15", kSolita}, {"2027-02-22", kSolita}}) EXPECT_EQ(cosa_fa(corta.m, quando, "T-PROVA"), cosa) << quando;
    C_E(corta.uscita, "turno T-PROVA (versione 2), dal 2027-02-15 al 2027-02-19 (5 giornate): fa la corsa C-CL-000001 al posto di C-CL-000001-D1");
    senza_errori(corta.m, "accorciata");
    const PacchettoInMemoria via = comando(m, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m;
    for (const char* d : {"2027-02-10", "2027-02-15"}) EXPECT_EQ(cosa_fa(via, d, "T-PROVA"), kSolita) << d;
    EXPECT_EQ(elementi(via, "T-PROVA", 2)[1].at("serve_a"), JsonDati({"C-CL-000001"}));
}

// D3: la deviazione data a un altro turno. La corsa di sempre non finisce in due turni, e non resta scoperta; ogni strada va in fondo.
// Sabotaggi: la corsa di sempre data a tutti e due; lasciata scoperta quando l'altro turno ce l'ha solo in una parte dei giorni.
TEST(Seguono, LaDeviazioneDiUnAltroTurno) {
    const PacchettoInMemoria m = con_aiuto();
    ASSERT_EQ(cosa_fa(m, "2027-02-15", "T-AIUTO"), "C-CL-000003-D1 09:00-09:30");
    ASSERT_EQ(cosa_fa(m, "2027-02-15", "T-SOLO"), "il turno non c'e'");
    // Accorciata: T-SOLO ha ancora la corsa di sempre, e la rifa' lui.
    const PacchettoInMemoria corta = comando(m, "correggi-deviazione", di_linea("CL-000003", "", "", 1), {"al: 2027-02-12"}).m;
    EXPECT_EQ(cosa_fa(corta, "2027-02-15", "T-SOLO"), "C-CL-000003 09:00-09:25");
    EXPECT_EQ(cosa_fa(corta, "2027-02-15", "T-AIUTO"), "il turno non c'e'");
    EXPECT_EQ(cosa_fa(corta, "2027-02-12", "T-AIUTO"), "C-CL-000003-D1 09:00-09:30");
    senza_errori(corta, "accorciata");
    // Allungata: il 22 la faceva T-SOLO. La stessa corsa deviata non puo' essere di due turni: una deviazione nuova per i giorni in piu'.
    const std::string lunga = no(m, "correggi-deviazione", di_linea("CL-000003", "", "", 1), {"al: 2027-02-26"});
    C_E(lunga, "K-ERR-076");
    C_E(lunga, "dal 2027-02-10 al 2027-02-19 (8 giornate) la fa il turno T-AIUTO, e dal 2027-02-22 al 2027-02-26 (5 giornate) tocca al turno T-SOLO");
    C_E(lunga, "kzero nuova-deviazione --corsa CL-000003 --dal 2027-02-22 --al 2027-02-26");
    const PacchettoInMemoria nuova = comando(m, "nuova-deviazione", di_linea("CL-000003", "2027-02-22", "2027-02-26"), {"motivo: Lavori", "orario: F-PRADELLO 09:30"}).m;
    EXPECT_EQ(cosa_fa(nuova, "2027-02-22", "T-SOLO"), "C-CL-000003-D2 09:00-09:30");
    EXPECT_EQ(cosa_fa(nuova, "2027-02-15", "T-AIUTO"), "C-CL-000003-D1 09:00-09:30");
    senza_errori(nuova, "una deviazione in piu'");
    // Tolta: T-AIUTO resterebbe vuoto. Prima si toglie il turno, poi lo stesso comando.
    const std::string tolta = no(m, "togli-deviazione", di_linea("CL-000003", "", "", 1));
    C_E(tolta, "K-ERR-076");
    C_E(tolta, "che ha solo lei, e in quei giorni la corsa la fa gia' un altro turno: prima togliere il turno (kzero togli-turno --turno T-AIUTO), poi ripetere questo comando");
    PacchettoInMemoria senza = m;
    cambia(senza, "servizi_fissi.json", [](JsonDati& d) { d["servizi_fissi"].erase(d["servizi_fissi"].size() - 1); });
    senza = comando(del_turno(senza, "togli-turno", "--turno T-AIUTO").m, "togli-deviazione", di_linea("CL-000003", "", "", 1)).m;
    EXPECT_EQ(cosa_fa(senza, "2027-02-15", "T-SOLO"), "C-CL-000003 09:00-09:25");
    // T-SOLO finisce il 20, T-AIUTO ha la deviata fino al 26, accorciata al 12: dal 15 al 19 la rifa' T-SOLO, dal 22 nessuno. Ci si ferma, e la strada va in fondo.
    const PacchettoInMemoria parte = con_aiuto("2027-02-26", "2027-02-20");
    const std::string a_meta = no(parte, "correggi-deviazione", di_linea("CL-000003", "", "", 1), {"al: 2027-02-12"});
    C_E(a_meta, "dal 2027-02-15 al 2027-02-19 (5 giornate) la fa il turno T-SOLO, e dal 2027-02-22 al 2027-02-26 (5 giornate) tocca al turno T-AIUTO");
    const std::regex passo_("\\(kzero cambia-turno --turno T-AIUTO (--dal [0-9-]+ --al [0-9-]+), con \"([^\"]*)\"\\)");
    std::smatch x;
    ASSERT_TRUE(std::regex_search(a_meta, x, passo_)) << a_meta;
    PacchettoInMemoria fatto = del_turno(parte, "cambia-turno", "--turno T-AIUTO " + x[1].str(), {x[2].str()}).m;
    fatto = comando(fatto, "correggi-deviazione", di_linea("CL-000003", "", "", 1), {"al: 2027-02-12"}).m;
    EXPECT_EQ(cosa_fa(fatto, "2027-02-16", "T-SOLO"), "C-CL-000003 09:00-09:25");
    EXPECT_EQ(cosa_fa(fatto, "2027-02-16", "T-AIUTO"), "il turno non c'e'");
    EXPECT_EQ(cosa_fa(fatto, "2027-02-23", "T-AIUTO"), "C-CL-000003 09:00-09:25");
    senza_errori(fatto, "fino in fondo");
}

// 1g e D5: una corsa divisa. Ogni turno segue il suo pezzo; il punto di cambio sparito ferma, e chi fa quale pezzo lo scrive una persona.
// Sabotaggi: il secondo pezzo non segue; il punto di cambio sparito scritto lo stesso.
TEST(Seguono, LaCorsaDivisa) {
    const auto dev4 = [](const Righe& r) { return comando(mandato(), "nuova-deviazione", di_linea("CL-000004", "2027-02-10", "2027-02-19"), con({"motivo: Lavori"}, r)); };
    const Passo p = dev4({"orario: F-CASTELROVO-ALTO 10:22"});
    EXPECT_EQ(cosa_fa(p.m, "2027-02-10", "T-UNO"), "C-CL-000004-D1 10:00-10:22");
    EXPECT_EQ(cosa_fa(p.m, "2027-02-10", "T-DUE"), "C-CL-000004-D1 10:22-10:27");
    C_E(p.uscita, "turno T-DUE, dal 2027-02-10 al 2027-02-19 (8 giornate): fa la corsa C-CL-000004-D1 al posto di C-CL-000004, da F-CASTELROVO-ALTO a F-PRADELLO.");
    senza_errori(p.m, "due pezzi");
    // La prima fermata cambia: il pezzo di chi comincia resta quello di chi comincia.
    EXPECT_EQ(cosa_fa(dev4({"aggiungi fermata prima F-STAZIONE: 09:55 / F-LAGOBELLO", "turno T-UNO: aggiungi attivita: VUOTO / F-STAZIONE / verso F-LAGOBELLO / 09:45-09:55 / km vuoti 3"}).m, "2027-02-10", "T-UNO"), "VUOTO 09:45-09:55; C-CL-000004-D1 09:55-10:20");
    const Cambia quella = di_linea("CL-000004", "2027-02-10", "2027-02-19");
    C_E(no(mandato(), "nuova-deviazione", quella, {"motivo: Lavori", "aggiungi fermata prima F-STAZIONE: 09:55 / F-LAGOBELLO"}), "(\"turno T-UNO: aggiungi attivita: TIPO / F-STAZIONE / verso F-LAGOBELLO / HH:MM-HH:MM / km vuoti KM\")");
    const std::string e = no(mandato(), "nuova-deviazione", quella, kSalta);
    C_E(e, "K-ERR-083: Linee e turni non scritti: ");
    C_E(e, "\"turno T-UNO: pezzo: da LUOGO / a LUOGO\"; \"turno T-DUE: pezzo: da LUOGO / a LUOGO\". I passaggi sono: F-STAZIONE 10:00, F-PRADELLO 10:27.");
    C_E(e, "Niente e' cambiato.");
    const Righe altra = {"togli fermata: F-CASTELROVO-ALTO", "aggiungi fermata dopo F-STAZIONE: 10:18 / F-CASTELROVO"};
    // Con due mezzi diversi il punto di cambio nuovo vuole anche il viaggio di ognuno: il mezzo di T-DUE aspetta a Castelrovo alto. Con un mezzo solo cambia solo chi guida, e basta il pezzo.
    const Righe pezzi = {"turno T-UNO: pezzo: da F-STAZIONE / a F-CASTELROVO", "turno T-DUE: pezzo: da F-CASTELROVO / a F-PRADELLO"};
    C_E(no(mandato(), "nuova-deviazione", quella, con({"motivo: Lavori"}, con(altra, pezzi))), "\"turno T-DUE: aggiungi attivita: TIPO / F-CASTELROVO-ALTO / verso F-CASTELROVO / HH:MM-HH:MM / km vuoti KM\"");
    const PacchettoInMemoria un_mezzo = del_turno(mandato(), "correggi-turno", "--turno T-DUE --versione 1", {"mezzo: ALFA-10"}).m;
    EXPECT_EQ(no(un_mezzo, "nuova-deviazione", quella, con({"motivo: Lavori"}, con(altra, pezzi))), "");
    const Passo nuovo = dev4(con(altra, con(pezzi, {"turno T-UNO: aggiungi attivita: VUOTO / F-CASTELROVO / verso F-CASTELROVO-ALTO / 10:18-10:21 / km vuoti 1",
                                                    "turno T-DUE: aggiungi attivita: VUOTO / F-CASTELROVO-ALTO / verso F-CASTELROVO / 10:14-10:17 / km vuoti 1"})));
    EXPECT_EQ(cosa_fa(nuovo.m, "2027-02-10", "T-UNO"), "C-CL-000004-D1 10:00-10:18; VUOTO 10:18-10:21");
    EXPECT_EQ(cosa_fa(nuovo.m, "2027-02-10", "T-DUE"), "VUOTO 10:14-10:17; C-CL-000004-D1 10:18-10:27");
    EXPECT_EQ(cosa_fa(nuovo.m, "2027-02-22", "T-UNO"), "C-CL-000004 10:00-10:20");
    const Passo uno = dev4(con(altra, {"turno T-UNO: pezzo: intera", "turno T-DUE: non la fa", "turno T-UNO: aggiungi attivita: VUOTO / F-PRADELLO / verso F-CASTELROVO-ALTO / 10:27-10:37 / km vuoti 5"}));
    EXPECT_EQ(cosa_fa(uno.m, "2027-02-10", "T-UNO"), "C-CL-000004-D1 10:00-10:27; VUOTO 10:27-10:37");
    EXPECT_EQ(cosa_fa(uno.m, "2027-02-10", "T-DUE"), "il turno non c'e'");
    NON_C_E(uno.uscita, "SI DEVE FARE");
    // P8: corretta la deviazione in un punto che al pezzo non importa, nel turno non si scrive niente.
    const PacchettoInMemoria corretta = comando(nuovo.m, "correggi-deviazione", di_linea("CL-000004", "", "", 1), {"orario: F-CASTELROVO 10:17"}).m;
    EXPECT_EQ(cosa_fa(corretta, "2027-02-10", "T-DUE"), "VUOTO 10:14-10:17; C-CL-000004-D1 10:17-10:27");
    EXPECT_EQ(documento(corretta, "turni.json"), documento(nuovo.m, "turni.json"));
    // S7: un pezzo scritto con l'ora prende l'ora nuova.
    const PacchettoInMemoria con_ora = del_turno(del_turno(mandato(), "correggi-turno", "--turno T-DUE --versione 1", {"mezzo: ALFA-10"}).m, "correggi-turno", "--turno T-UNO --versione 1",
                                                 {"sostituisci C-CL-000004: corsa: C-CL-000004 / da F-STAZIONE / a F-CASTELROVO-ALTO 10:20"}).m;
    const JsonDati sua = elementi(comando(con_ora, "nuova-deviazione", quella, {"motivo: Lavori", "orario: F-CASTELROVO-ALTO 10:22"}).m, "T-UNO");
    EXPECT_TRUE(std::any_of(sua.begin(), sua.end(), [](const JsonDati& e) { return e.value("corsa", "") == "C-CL-000004-D1" && e.at("a") == JsonDati({{"luogo", "F-CASTELROVO-ALTO"}, {"orario", "10:22"}}); })) << sua;
    // Un tratto senza nessuno, o di due: un errore nato dai turni ferma.
    for (const auto& [due, codice] : std::map<std::string, std::string>{{"turno T-DUE: non la fa", "K-CTR-061"}, {"turno T-DUE: pezzo: intera", "K-CTR-062"}}) {
        const std::string x = no(mandato(), "nuova-deviazione", quella, con({"motivo: Lavori"}, con(altra, {"turno T-UNO: pezzo: da F-STAZIONE / a F-CASTELROVO", due})));
        C_E(x, "K-ERR-078: Linee e turni non scritti");
        C_E(x, codice);
    }
}

// D5: "non la fa". Il turno resta com'era senza la corsa, le prime righe dicono che nessuno la fa, e un comando dopo non gliela rimette.
// Sabotaggi: le prime righe non lo dicono; l'attivita' che resta non detta; la riprende con il comando dopo.
TEST(Seguono, NonLaFa) {
    const Passo p = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), con(kSalta, {"turno T-PROVA: non la fa"}));
    EXPECT_EQ(p.uscita.rfind("ATTENZIONE: la corsa CL-000001 \"Delle 6.03\" delle 06:03 SI DEVE FARE e nessuno la fa, dal 2027-02-10 al 2027-02-19 (8 giornate).\n  Perche': nessun turno la fa.\n", 0), 0u) << p.uscita;
    C_E(p.uscita, "con \"aggiungi corsa: C-CL-000001-D1\"");
    C_E(p.uscita, "turno T-PROVA, dal 2027-02-10 al 2027-02-19 (8 giornate): NON FA la corsa C-CL-000001-D1, come scritto. In quei giorni si fanno lo stesso: l'attivita' PRESA delle 05:40, l'attivita' VUOTO "
                  "delle 06:30, l'attivita' VUOTO delle 07:52.");
    EXPECT_EQ(cosa_fa(p.m, "2027-02-10", "T-PROVA"), "PRESA 05:40-05:50" + kCoda);
    EXPECT_EQ(cosa_fa(p.m, "2027-02-22", "T-PROVA"), kSolita);
    EXPECT_EQ(cosa_fa(p.m, "2027-02-10", "T-ASSISTE"), "C-CL-000001-D1 06:03-06:27");
    senza_errori(p.m, "non la fa");
    // Il comando dopo guarda chi la faceva quel giorno: T-PROVA no, e non la riprende.
    const Passo dopo = comando(p.m, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"orario: F-PRADELLO 06:26"});
    EXPECT_EQ(cosa_fa(dopo.m, "2027-02-10", "T-PROVA"), "PRESA 05:40-05:50" + kCoda);
    NON_C_E(dopo.uscita, "turno T-PROVA");
    NON_C_E(dopo.uscita, "SI DEVE FARE");   // era cosi' anche prima del comando
    const PacchettoInMemoria v2 = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:01", "turno T-PROVA versione 1: non la fa"}).m;
    EXPECT_EQ(cosa_fa(comando(v2, "cambia-corsa-linea", di_linea("CL-000001", "2027-04-01"), {"orario: F-STAZIONE 06:02"}).m, "2027-04-01", "T-PROVA"), "PRESA 05:40-05:50" + kCoda);
    // Il turno che ha solo lei (la strada di prima si rifiutava, K-ERR-079): non resta vuoto, perche' la corsa di sempre c'e'.
    const Passo solo_lei = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), {"orario: F-STAZIONE 08:55", "turno T-SOLO: non la fa"});
    EXPECT_EQ(cosa_fa(solo_lei.m, "2027-02-26", "T-SOLO"), "C-CL-000003 09:00-09:25");
    EXPECT_EQ(cosa_fa(solo_lei.m, "2027-03-02", "T-SOLO"), "il turno non c'e'");
    C_E(solo_lei.uscita, "SI DEVE FARE e nessuno la fa, dal 2027-03-01");
    // S14: quel turno non c'e', e il foglio va tolto davvero; ma la corsa si fa.
    C_E(solo_lei.uscita, "in quei giorni il turno non c'e' piu', il foglio va tolto (la corsa CL-000003 si fa, ma non in questo turno).");
    // Una correzione della corsa di sempre vale anche per i giorni gia' fatti: li' non si puo', e si dice.
    const std::string e = no(mandato(), "correggi-corsa-linea", di_linea("CL-000003", "", "", 0, 1), {"orario: F-STAZIONE 08:55", "turno T-SOLO: non la fa"});
    C_E(e, "K-ERR-076");
    C_E(e, "si scrive con kzero cambia-corsa-linea");
    // Corretta una deviazione, invece si'.
    EXPECT_EQ(cosa_fa(comando(deviata(), "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"orario: F-PRADELLO 06:26", "turno T-PROVA: non la fa"}).m, "2027-02-10", "T-PROVA"), "PRESA 05:40-05:50" + kCoda);
}

// Le righe dei turni: scritte male, di un turno che non c'entra, due volte.
TEST(Seguono, LeRighe) {
    const auto e = [&](const Righe& r) { return no(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), con(kSalta, r)); };
    for (const char* x : {"turno T-PROVA: la fa lui", "turno: non la fa", "turno T-PROVA versione due: non la fa", "turno T-PROVA 2: non la fa", "turno T-PROVA: pezzo: F-STAZIONE", "turno T-PROVA: pezzo: da F-STAZIONE / nota x"}) {
        C_E(e({x}), "K-ERR-050");
        C_E(e({x}), "riga 4");
    }
    C_E(e({"turno T-PROVA: non la fa", "turno T-PROVA: pezzo: intera"}), "K-ERR-050");
    C_E(e({"turno T-SOLO: non la fa"}), "K-ERR-076: Linee non scritte: riga 4: il turno T-SOLO in quei giorni non segue questa corsa");
    C_E(e({"turno T-NIENTE: non la fa"}), "il turno T-NIENTE non c'e'");
    C_E(e({"turno T-PROVA: non la fa", "orario: F-NIENTE 06:00"}), "(riga 5 dell'ingresso)");   // le altre righe tengono il loro numero
    C_E(e({"turno T-PROVA: non la fa", "orari: F-STAZIONE 06:00"}), "riga 5");
    // Un comando che non fa seguire i turni non le legge.
    C_E(no(mandato(), "interrompi-corse", corse("CL-000001", "2027-02-10", "2027-02-12", "committente"), confermata({"turno T-PROVA: non la fa"})), "K-ERR-050");
}

// D4 (supervisore): un errore nato dai turni che seguono ferma il comando, con la strada; ogni altro errore nuovo segue la regola di prima. E niente resta scritto a meta'.
// Sabotaggi: l'errore nato dal turno scritto lo stesso; uno non nato dal turno che adesso ferma.
TEST(Seguono, GliErroriNatiDaiTurni) {
    // La corsa finisce dentro il viaggio a vuoto dopo.
    const Cambia da_marzo = di_linea("CL-000002", "2027-03-01");
    std::string e = no(mandato(), "cambia-corsa-linea", da_marzo, {"orario: F-PRADELLO 08:00"});
    C_E(e, "K-ERR-083: Linee e turni non scritti");   // gli orari attorno alla corsa: test_orari_attorno.cpp
    C_E(e, "Se il turno non puo' farla: \"turno T-PROVA: non la fa\".");
    EXPECT_EQ(no(mandato(), "cambia-corsa-linea", da_marzo, {"orario: F-PRADELLO 08:00", "turno T-PROVA: non la fa"}), "") << "l'orario si riesce sempre a scrivere";
    // Un'assegnazione del singolo giorno a una persona che a quell'ora non c'e': quale, e in che file.
    PacchettoInMemoria m = mandato();
    cambia(m, "persone.json", [](JsonDati& d) { per_codice_json(d["persone"], "P-Z")["disponibilita"] = JsonDati::parse(R"([{"giorni":["lunedi","martedi","mercoledi","giovedi","venerdi"],"dalle":"08:58","alle":"20:00"}])"); });
    m = assegna(m, "2027-03-02", "T-SOLO", "P-Z");
    const Cambia da_marzo_3 = di_linea("CL-000003", "2027-03-01");
    e = no(m, "cambia-corsa-linea", da_marzo_3, {"orario: F-STAZIONE 08:55"});
    C_E(e, "K-ERR-078: Linee e turni non scritti: con questo cambio nei turni nascerebbe un errore, e kzero giornata si fermerebbe. K-CTR-067");
    C_E(e, "lo stesso comando con in piu' la riga \"turno T-SOLO: non la fa\"");
    C_E(e, "il turno T-SOLO ha un'assegnazione del singolo giorno, il 2027-03-02: prima cambiarla o toglierla (assegnazioni.json: kzero esporta, la modifica, kzero richiudi), poi ripetere questo comando");
    // Con "non la fa" quel giorno il turno non c'e', e l'assegnazione resta appesa (K-CTR-058): lo stesso rifiuto, con quale e dove. Tolta, si scrive.
    e = no(m, "cambia-corsa-linea", da_marzo_3, {"orario: F-STAZIONE 08:55", "turno T-SOLO: non la fa"});
    C_E(e, "K-CTR-058");
    C_E(e, "un'assegnazione del singolo giorno, il 2027-03-02: prima cambiarla o toglierla (assegnazioni.json");
    cambia(m, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].erase(d["assegnazioni"].size() - 1); });
    EXPECT_EQ(no(m, "cambia-corsa-linea", da_marzo_3, {"orario: F-STAZIONE 08:55", "turno T-SOLO: non la fa"}), "");
}

// K-014: un errore che dipende dal tipo di servizio (il mezzo che non puo' fare le linee) si conta soltanto, e la strada non dice di quale turno e'.
// Sabotaggio: la strada nomina solo quel turno.
TEST(Seguono, LaStradaNonDiceUnDatoRiservato) {
    PacchettoInMemoria m = del_turno(mandato(), "nuovo-turno", "--turno T-ACCANTO --azienda ALFA --ruolo assistente --dal 2026-09-14 --al 2027-06-10",
                                     {"calendario: CAL-FERIALI", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000003"}).m;
    m = comando(m, "correggi-corsa-linea", di_linea("CL-000003", "", "", 0, 1), {"al: 2027-01-15"}).m;
    cambia(m, "mezzi.json", [](JsonDati& d) {   // un mezzo libero che non puo' fare le linee
        JsonDati x = per_codice_json(d["mezzi"], "ALFA-01");
        x["codice"] = "ALFA-20";
        x["targa"] = "ZZ020ZZ";
        d["mezzi"].push_back(x);
    });
    m = nel_turno(m, "T-SOLO", [](JsonDati& t) { versione(t, 1)["mezzo"]["codice"] = "ALFA-20"; });   // un errore che c'e' gia', e che la corsa riporterebbe in altri giorni
    const auto e = [&](bool particolari) {
        return no(m, "cambia-corsa-linea", [&](auto& p) { di_linea("CL-000003", "2027-03-01")(p); p.includi_dati_particolari = particolari; }, {"al: 2027-06-10", "orario: F-STAZIONE 08:55"});
    };
    C_E(e(true), "K-CTR-069");
    C_E(e(true), "se il turno T-SOLO non puo' farla");
    NON_C_E(e(true), "T-ACCANTO");
    for (const char* x : {"1 errore sui dati particolari (salute)", "se il turno T-SOLO non puo' farla", "se il turno T-ACCANTO non puo' farla"}) C_E(e(false), x);
    NON_C_E(e(false), "K-CTR-069");
}

// 1k: alla nuova ora chi fa il turno non c'e'. Si scrive, e le prime righe dicono che la corsa si deve fare e nessuno la fa, con i giorni e il perche'.
// Sabotaggi: lo dice solo l'avviso in fondo; lo dice anche di una corsa che era gia' scoperta.
TEST(Seguono, IlTurnoScopertoAllaNuovaOra) {
    PacchettoInMemoria m = mandato();
    const auto fascia = [&](const char* chi, const char* dalle) {
        cambia(m, "persone.json", [&](JsonDati& d) {
            per_codice_json(d["persone"], chi)["disponibilita"] = JsonDati::parse(R"([{"giorni":["lunedi","martedi","mercoledi","giovedi","venerdi"],"alle":"20:00"}])");
            per_codice_json(d["persone"], chi)["disponibilita"][0]["dalle"] = dalle;
        });
    };
    fascia("P-Y", "09:00");
    const Righe prima = {"orario: F-STAZIONE 08:55"};
    const Passo p = comando(m, "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), prima);
    EXPECT_EQ(p.uscita.rfind("ATTENZIONE: la corsa CL-000003 \"Delle 9\" delle 08:55 SI DEVE FARE e nessuno la fa, dal 2027-03-01 al 2027-06-10 (72 giornate).\n  Perche': il turno T-SOLO e' scoperto: ", 0), 0u) << p.uscita;
    C_E(p.uscita, "COME FARE, in ordine:\n  1. ");
    EXPECT_EQ(cosa_fa(p.m, "2027-03-02", "T-SOLO"), "C-CL-000003-V2 08:55-09:25");
    for (const char* x : {"non e' disponibile", "Inventato"}) NON_C_E(p.uscita, x);   // il perche' e' personale: solo con l'opzione
    const Passo vista = comando(m, "cambia-corsa-linea", [&](auto& q) { di_linea("CL-000003", "2027-03-01")(q); q.includi_dati_personali = q.includi_dati_particolari = true; }, prima);
    C_E(vista.uscita.substr(0, vista.uscita.find("COME FARE")), "la persona prevista P-Y (Inventato P-Y) non e' disponibile in quegli orari");
    // Da --data in poi.
    C_E(comando(m, "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), prima, "2027-06-07").uscita, "nessuno la fa, dal 2027-06-07 al 2027-06-10 (4 giornate)");
    // Gia' scoperto prima: non l'ha fatto questo comando.
    fascia("P-Y", "19:00");
    NON_C_E(comando(m, "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), prima).uscita, "SI DEVE FARE");
}

// 1h e D6: dopo un periodo fermo. La segue il turno che la faceva, se la sua versione di quei giorni ha ancora la corsa; se no nessuno, e le prime righe lo dicono.
// Sabotaggi: dopo un periodo fermo non segue nessuno, in silenzio; segue anche una versione riscritta senza la corsa.
TEST(Seguono, DopoUnPeriodoFermo) {
    const PacchettoInMemoria ferma = comando(mandato(), "correggi-corsa-linea", di_linea("CL-000003", "", "", 0, 1), {"al: 2027-01-15"}).m;
    const Righe riparte = {"al: 2027-06-10", "orario: F-STAZIONE 08:55"};
    const Passo p = comando(ferma, "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), riparte);
    EXPECT_EQ(cosa_fa(p.m, "2027-03-02", "T-SOLO"), "C-CL-000003-V2 08:55-09:25");
    EXPECT_EQ(cosa_fa(p.m, "2027-02-02", "T-SOLO"), "il turno non c'e'");
    NON_C_E(p.uscita, "SI DEVE FARE");
    C_E(p.uscita, "turno T-SOLO, dal 2027-03-01 al 2027-06-10 (72 giornate): fa la corsa C-CL-000003-V2.");
    // Da marzo il turno e' stato riscritto senza di lei.
    const PacchettoInMemoria riscritto = del_turno(ferma, "cambia-turno", "--turno T-SOLO --dal 2027-02-15", {"attivita: RISERVA / L-RIMESSA-ALFA / 09:00-10:00"}).m;
    const Passo q = comando(riscritto, "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), riparte);
    EXPECT_EQ(cosa_fa(q.m, "2027-03-02", "T-SOLO"), "RISERVA 09:00-10:00");
    EXPECT_EQ(q.uscita.rfind("ATTENZIONE: la corsa CL-000003 \"Delle 9\" delle 08:55 SI DEVE FARE e nessuno la fa, dal 2027-03-01", 0), 0u) << q.uscita;
    // Chi l'ultima volta non la faceva non la prende nemmeno dopo.
    PacchettoInMemoria non_piu = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000003", "2027-01-11"), {"al: 2027-01-15", "orario: F-STAZIONE 08:55", "turno T-SOLO: non la fa"}).m;
    EXPECT_EQ(cosa_fa(comando(non_piu, "cambia-corsa-linea", di_linea("CL-000003", "2027-03-01"), riparte).m, "2027-03-02", "T-SOLO"), "il turno non c'e'");
}

// Il calendario del turno non arriva ancora ai giorni nuovi (l'anno prossimo): il turno di sempre prende la corsa adesso, e quando il calendario si allunga c'e' gia'.
TEST(Seguono, IlCalendarioChenonArrivaAncora) {
    PacchettoInMemoria m = mandato();
    cambia(m, "calendari.json", [](JsonDati& d) {
        JsonDati k = per_codice_json(d["calendari"], "CAL-LV-FER");
        k["codice"] = "CAL-CORTO";
        k["al"] = "2027-04-30";
        d["calendari"].push_back(k);
    });
    m = nel_turno(m, "T-SOLO", [](JsonDati& t) {
        versione(t, 1)["calendario"] = "CAL-CORTO";
        versione(t, 1).erase("quando");
    });
    const PacchettoInMemoria dopo = comando(m, "cambia-corsa-linea", di_linea("CL-000003", "2027-05-10"), {"orario: F-STAZIONE 08:55"}).m;
    EXPECT_EQ(elementi(dopo, "T-SOLO").size(), 2u);
    PacchettoInMemoria lungo = dopo;
    cambia(lungo, "calendari.json", [](JsonDati& d) { per_codice_json(d["calendari"], "CAL-CORTO")["al"] = "2027-06-10"; });
    EXPECT_EQ(cosa_fa(lungo, "2027-05-11", "T-SOLO"), "C-CL-000003-V2 08:55-09:25");
}

// 1i: i giorni gia' passati seguono anche loro, e non si ristampano.
TEST(Seguono, IGiorniPassati) {
    const Passo p = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), kSalta, "2027-02-16");
    EXPECT_EQ(cosa_fa(p.m, "2027-02-10", "T-PROVA"), kDeviata);
    C_E(p.uscita, "  - turno T-PROVA, dal 2027-02-16 al 2027-02-19 (4 giornate).\n");
    C_E(p.uscita, "cambiano anche giorni gia' passati");
}

// Le condizioni seguono: un'attivita' che valeva con la corsa di prima vale anche con quella nuova, e tolta la nuova torna tutto.
TEST(Seguono, LeCondizioniSeguono) {
    const std::string presa = "attivita: PRESA / L-RIMESSA-ALFA / ", v2 = "C-CL-000001-V2";
    PacchettoInMemoria m = comando(mandato(), "cambia-corsa-linea", di_linea("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:01"}).m;
    m = del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1", {"sostituisci PRESA 05:40: " + presa + "05:40-05:50 / non vale con " + v2, "aggiungi " + presa + "05:38-05:48 / vale con " + v2}).m;
    const std::string spostata = "PRESA 05:38-05:48; ";
    ASSERT_EQ(cosa_fa(m, "2027-03-02", "T-PROVA").substr(0, 19), spostata);
    const PacchettoInMemoria d = comando(m, "nuova-deviazione", di_linea("CL-000001", "2027-04-05", "2027-04-09"), kSalta).m;
    EXPECT_EQ(cosa_fa(d, "2027-04-06", "T-PROVA"), spostata + giornata_con("C-CL-000001-D1 06:01-06:27").substr(19));
    EXPECT_EQ(cosa_fa(d, "2027-04-12", "T-PROVA"), spostata + giornata_con(v2 + " 06:01-06:27").substr(19));
    EXPECT_EQ(cosa_fa(d, "2027-02-26", "T-PROVA"), kSolita);
    EXPECT_EQ(elementi(comando(d, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m, "T-PROVA"), elementi(m, "T-PROVA"));
}

// JSON: il campo nuovo, e lo schema 4.
TEST(Seguono, Json) {
    const auto j = [&](const Righe& r) {
        return JsonDati::parse(comando(mandato(), "nuova-deviazione", [](auto& p) { di_linea("CL-000004", "2027-02-10", "2027-02-19")(p); p.formato = kzero::api::Formato::Json; }, con({"motivo: Lavori", "orario: F-CASTELROVO-ALTO 10:22"}, r)).uscita);
    };
    const JsonDati a = j({});
    EXPECT_EQ(a.at("schema_versione"), 4);
    const JsonDati& t = a.at("turni_che_seguono");
    ASSERT_EQ(t.size(), 2u);
    EXPECT_EQ(t[0].at("turno"), "T-UNO");
    EXPECT_EQ(t[0].at("corsa"), "C-CL-000004-D1");
    EXPECT_EQ(t[0].at("al_posto_di"), "C-CL-000004");
    EXPECT_EQ(t[0].at("pezzi"), JsonDati({"da F-STAZIONE a F-CASTELROVO-ALTO"}));
    EXPECT_EQ(t[0].at("giornate"), JsonDati::parse(R"({"quante":8,"periodi":[{"dal":"2027-02-10","al":"2027-02-19"}]})"));
    EXPECT_EQ(a.at("da_aggiornare_a_mano"), JsonDati::array());
    EXPECT_EQ(a.at("si_deve_fare_e_nessuno_la_fa"), JsonDati::array());
}
