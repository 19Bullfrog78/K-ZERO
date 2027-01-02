// K-Zero - prove delle condizioni delle attivita' dei turni, "vale con" e "non vale con" (K-049, punto 1d): di quale corsa di linea e' il giorno. Dati inventati.
#include "giorni_corse.hpp"
#include "seguono_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::seguono;

namespace {

const char *kPresa = "attivita: PRESA / L-RIMESSA-ALFA / ", *kSempre = "05:40-05:50", *kPrima = "05:38-05:48";

// T-SETTIMANA lavora dal lunedi' al sabato: presa alle 05:40, alle 05:38 nei giorni della corsa X; la corsa di linea; il sabato una pulizia.
PacchettoInMemoria settimana(const PacchettoInMemoria& m, const std::string& x) {
    return del_turno(m, "nuovo-turno", "--turno T-SETTIMANA --azienda ALFA --ruolo assistente --dal 2026-09-14 --al 2027-06-10",
                     {"calendario: CAL-FERIALI", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", std::string(kPresa) + kSempre + " / non vale con " + x, std::string(kPresa) + kPrima + " / vale con " + x,
                      "corsa: C-CL-000001", "corsa: " + x, "attivita: PULIZIA / L-RIMESSA-ALFA / 09:00-10:00 / giorni sabato"})
        .m;
}
std::string presa(const PacchettoInMemoria& m, const char* data) { return cosa_fa(m, data, "T-SETTIMANA").substr(0, 17); }

}  // namespace

// D1: il giorno e' della corsa che quel giorno gira, o girerebbe se non fosse annullata. Un sabato o una festa dentro il periodo di una versione non sono di nessuna.
// Sabotaggi: la condizione guarda solo il periodo (il sabato la presa si sposta); guarda se la corsa gira (annullata, la presa torna alle 05:40).
TEST(Condizioni, DiChiEIlGiorno) {
    const PacchettoInMemoria v = settimana(comando(mandato(), "cambia-corsa-linea", di_linea("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:01"}).m, "C-CL-000001-V2");
    EXPECT_EQ(presa(v, "2027-02-26"), "PRESA 05:40-05:50");
    EXPECT_EQ(presa(v, "2027-03-01"), "PRESA 05:38-05:48");
    EXPECT_EQ(presa(v, "2027-03-05"), "PRESA 05:38-05:48");
    EXPECT_EQ(presa(v, "2027-03-06"), "PRESA 05:40-05:50") << "un sabato: la corsa non e' prevista";
    EXPECT_EQ(presa(v, "2027-06-10"), "PRESA 05:38-05:48");
    EXPECT_EQ(presa(v, "2027-02-27"), "PRESA 05:40-05:50");
    PacchettoInMemoria d = settimana(comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), kSalta).m, "C-CL-000001-D1");
    for (const auto& [quando, ora] : std::map<const char*, const char*>{{"2027-02-09", kSempre}, {"2027-02-10", kPrima}, {"2027-02-13", kSempre}, {"2027-02-19", kPrima}, {"2027-02-22", kSempre}})
        EXPECT_EQ(presa(d, quando), std::string("PRESA ") + ora) << quando;
    // Annullata l'11: il giorno resta della deviazione, e la presa (che non e' annullata con la corsa) resta la sua.
    d = ferma_corse(d, "CL-000001", "2027-02-11", "2027-02-11").m;
    EXPECT_EQ(cosa_fa(d, "2027-02-11", "T-SETTIMANA"), "PRESA 05:38-05:48; C-CL-000001-D1 06:03-06:27 annullata");
}

// D2: con un calendario scritto a mano conta la corsa che gira nel file; se non ne gira nessuna, quella del registro. Corsa, "serve a" e condizioni dicono la stessa cosa.
// Sabotaggio: la condizione guarda solo il registro (il 16 la corsa di sempre parte con la presa della deviazione).
TEST(Condizioni, UnCalendarioScrittoAMano) {
    PacchettoInMemoria m = settimana(comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), kSalta).m, "C-CL-000001-D1");
    m = del_turno(m, "correggi-turno", "--turno T-SETTIMANA --versione 1", {"aggiungi attivita: A-PIEDI / L-RIMESSA-ALFA / verso F-STAZIONE / 05:52-05:58 / serve a C-CL-000001-D1",
                                                                            "aggiungi attivita: A-PIEDI / L-RIMESSA-ALFA / verso F-STAZIONE / 05:53-05:59 / serve a C-CL-000001"}).m;
    cambia(m, "calendari.json", [](JsonDati& d) {
        const auto ferma = [&](const char* k, const char* quando) { per_codice_json(d["calendari"], k)["sospensioni"].push_back({{"dal", quando}, {"al", quando}, {"motivo", "A mano"}}); };
        ferma("CAL-CL-000001-D1", "2027-02-15");   // fermata a mano tutta la corsa
        ferma("CAL-CL-000001", "2027-02-15");
        ferma("CAL-CL-000001-D1", "2027-02-16");   // fermata solo la deviazione: torna la corsa di sempre
    });
    EXPECT_EQ(cosa_fa(m, "2027-02-12", "T-SETTIMANA"), "PRESA 05:38-05:48; A-PIEDI 05:52-05:58; C-CL-000001-D1 06:03-06:27");
    EXPECT_EQ(cosa_fa(m, "2027-02-15", "T-SETTIMANA"), "PRESA 05:38-05:48; A-PIEDI 05:52-05:58 annullata; C-CL-000001-D1 06:03-06:27 annullata");
    EXPECT_EQ(cosa_fa(m, "2027-02-16", "T-SETTIMANA"), "PRESA 05:40-05:50; A-PIEDI 05:53-05:59; C-CL-000001 06:03-06:27");
}

// "Vale con" = tutte quelle corse, "non vale con" = nessuna: due deviazioni sullo stesso viaggio a vuoto, in giorni che si incrociano.
// Sabotaggi: "vale con" ne basta una; "non vale con" le vuole tutte.
TEST(Condizioni, TutteENessuna) {
    PacchettoInMemoria m = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-17"), kSalta).m;
    m = comando(m, "nuova-deviazione", di_linea("CL-000002", "2027-02-15", "2027-02-19"), {"motivo: Lavori", "orario: F-STAZIONE 07:27"}).m;
    const std::string vuoto = "attivita: VUOTO / F-PRADELLO / verso F-STAZIONE / ", a = "C-CL-000001-D1", b = "C-CL-000002-D1";
    m = del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1",
                  {"sostituisci VUOTO 06:30: " + vuoto + "06:30-06:42 / non vale con " + a + ", " + b, "aggiungi " + vuoto + "06:31-06:43 / vale con " + a + " / non vale con " + b,
                   "aggiungi " + vuoto + "06:32-06:44 / vale con " + b + " / non vale con " + a, "aggiungi " + vuoto + "06:33-06:45 / vale con " + a + ", " + b})
            .m;
    const auto quale = [&](const PacchettoInMemoria& x, const char* data) {
        std::string t;
        for (const JsonDati& e : nella_giornata_di(x, data, "T-PROVA"))
            if (e.value("attivita", "") == "VUOTO" && e.at("luogo").at("codice") == "F-PRADELLO" && e.at("verso").at("codice") == "F-STAZIONE") t += e.at("inizio").get<std::string>() + " ";
        return t;
    };
    for (const auto& [quando, ora] : std::map<const char*, const char*>{{"2027-02-09", "06:30 "}, {"2027-02-12", "06:31 "}, {"2027-02-16", "06:33 "}, {"2027-02-18", "06:32 "}, {"2027-02-22", "06:30 "}})
        EXPECT_EQ(quale(m, quando), ora) << quando;
    // Accorciata la prima, torna giusto da solo; tolta, se ne vanno le attivita' che valevano con lei e le condizioni che la nominavano.
    m = comando(m, "correggi-deviazione", di_linea("CL-000001", "", "", 1), {"al: 2027-02-15"}).m;
    EXPECT_EQ(quale(m, "2027-02-16"), "06:32 ");
    EXPECT_EQ(quale(m, "2027-02-15"), "06:33 ");
    m = comando(m, "togli-deviazione", di_linea("CL-000001", "", "", 1)).m;
    for (const auto& [quando, ora] : std::map<const char*, const char*>{{"2027-02-12", "06:30 "}, {"2027-02-16", "06:32 "}}) EXPECT_EQ(quale(m, quando), ora) << quando;
    for (const JsonDati& e : elementi(m, "T-PROVA")) EXPECT_FALSE(contiene(e.dump(), a)) << e;
    senza_errori(m, "tolta la prima");
}

// K-CTR-261, scritto a mano nel file; i comandi lo rifiutano. Il turno puo' nominare una corsa che non fa, se fa un'altra versione della stessa corsa di linea.
TEST(Condizioni, UnaCorsaCheNonCEntra) {
    const PacchettoInMemoria m = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), con(kSalta, {"turno T-PROVA: non la fa"})).m;
    const auto presa_con = [&](const std::string& turno, const char* campo, const char* corsa) {
        return nel_turno(m, turno, [&](JsonDati& t) {
            JsonDati& e = versione(t, 1)["elementi"];
            e.insert(e.begin(), JsonDati{{"attivita", "PRESA"}, {"luogo", "F-STAZIONE"}, {"dalle", "05:00"}, {"alle", "05:10"}, {campo, {corsa}}});
        });
    };
    for (const char* campo : {"vale_con", "non_vale_con"}) {
        EXPECT_EQ(controlla(presa_con("T-PROVA", campo, "C-CL-000001-D1")).quanti("K-CTR-261"), 0) << "il turno fa la corsa di sempre";
        EXPECT_EQ(controlla(presa_con("T-SOLO", campo, "C-CL-000001-D1")).codici.at("K-CTR-261 v0"), 1);
        EXPECT_EQ(controlla(presa_con("T-SOLO", campo, "C-LIN-533")).codici.at("K-CTR-261 v1"), 1);
        EXPECT_EQ(controlla(presa_con("T-SOLO", campo, "C-CHE-NON-CE")).quanti("K-CTR-261"), 0);
        EXPECT_EQ(controlla(presa_con("T-SOLO", campo, "C-CHE-NON-CE")).quanti("K-CTR-010"), 1);
    }
    const Righe altra = {"aggiungi attivita: PRESA / F-STAZIONE / 05:00-05:10 / vale con C-CL-000001-D1"};
    const std::string e = errore_turno(m, "correggi-turno", riga("--turno T-SOLO --versione 1"), altra);
    C_E(e, "K-ERR-079");
    C_E(e, "K-CTR-261");
    C_E(errore_turno(m, "correggi-turno", riga("--turno T-PROVA --versione 1"), {"aggiungi attivita: PRESA / F-STAZIONE / 05:00-05:10 / vale con C-NIENTE"}), "la corsa C-NIENTE di \"vale con\" non c'e'");
    EXPECT_EQ(errore_turno(m, "correggi-turno", riga("--turno T-PROVA --versione 1"), altra), "");
}

// Le righe: si leggono, si riscrivono uguali, e servono a indicare un'attivita'. Togliendo a mano la corsa il messaggio da' tutte le righe, che eseguite arrivano in fondo.
TEST(Condizioni, LeRighe) {
    const PacchettoInMemoria m = comando(mandato(), "nuova-deviazione", di_linea("CL-000001", "2027-02-10", "2027-02-19"), kSalta).m;
    const std::string vale = "attivita: PRESA / L-RIMESSA-ALFA / 05:40-05:50 / vale con C-CL-000001, C-CL-000002 / non vale con C-CL-000001-D1", corto = "attivita: PRESA / L-RIMESSA-ALFA / 05:40-05:50";
    const PacchettoInMemoria due = del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1", {"sostituisci PRESA 05:40: " + corto + " / non vale con C-CL-000001-D1", "aggiungi " + corto + " / vale con C-CL-000001-D1"}).m;
    {
        const PacchettoInMemoria x = del_turno(m, "correggi-turno", "--turno T-PROVA --versione 1", {"sostituisci PRESA 05:40: " + vale}).m;
        const Lettura l = lettura(x);
        EXPECT_EQ(kzero::api::turni::riga_dell_attivita(Index(l.pacchetto).shift("T-PROVA")->versions.front().items.front().activity), vale);
        C_E(elenco_turni(x, [](auto& p) { p.turno = "T-PROVA"; }).uscita, "; vale con C-CL-000001, C-CL-000002; non vale con C-CL-000001-D1");
        const JsonDati j = JsonDati::parse(elenco_turni(x, [](auto& p) { p.turno = "T-PROVA"; }, true).uscita).at("turni")[0].at("versioni")[0].at("elementi");
        EXPECT_EQ(j[0].at("vale_con"), JsonDati({"C-CL-000001", "C-CL-000002"}));
        EXPECT_EQ(j[0].at("non_vale_con"), JsonDati({"C-CL-000001-D1"}));
        EXPECT_FALSE(j[1].contains("vale_con"));
    }
    // Due prese con la stessa ora: le distingue la condizione.
    C_E(errore_turno(due, "correggi-turno", riga("--turno T-PROVA --versione 1"), {"togli: PRESA 05:40"}), "\"togli: PRESA 05:40 / senza vale con\"; \"togli: PRESA 05:40 / vale con C-CL-000001-D1\"");
    EXPECT_EQ(elementi(del_turno(due, "correggi-turno", "--turno T-PROVA --versione 1", {"togli: PRESA 05:40 / vale con C-CL-000001-D1"}).m, "T-PROVA").size(), elementi(due, "T-PROVA").size() - 1);
    EXPECT_EQ(elementi(del_turno(due, "correggi-turno", "--turno T-PROVA --versione 1", {"togli: PRESA 05:40 / non vale con C-CL-000001-D1"}).m, "T-PROVA")[0].at("vale_con"), JsonDati({"C-CL-000001-D1"}));
    // La corsa deviata tolta a mano: niente resta legato a lei.
    const std::string e = errore_turno(due, "correggi-turno", riga("--turno T-PROVA --versione 1"), {"togli: C-CL-000001-D1"});
    C_E(e, "K-ERR-079");
    Righe righe = {"togli: C-CL-000001-D1"};
    static const std::regex virgolette("\"([^\"]*)\"");
    for (std::sregex_iterator i(e.begin(), e.end(), virgolette), fine; i != fine; ++i) righe.push_back((*i)[1]);
    EXPECT_EQ(righe.size(), 4u) << e;
    const PacchettoInMemoria via = del_turno(due, "correggi-turno", "--turno T-PROVA --versione 1", righe).m;
    EXPECT_EQ(elementi(via, "T-PROVA"), elementi(mandato(), "T-PROVA"));
    // Chi l'attivita' la cambia nella stessa scrittura decide lui.
    EXPECT_EQ(errore_turno(due, "correggi-turno", riga("--turno T-PROVA --versione 1"),
                           {"togli: C-CL-000001-D1", "sostituisci PRESA 05:40 / senza vale con: " + corto, "togli: PRESA 05:40 / vale con C-CL-000001-D1",
                            "sostituisci VUOTO 05:50: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 05:50-05:58 / km vuoti 1 / serve a C-CL-000001"}),
              "");
    for (const char* x : {"vale con", "non vale con C-X, C-X", "vale con C-X / vale con C-Y"})
        C_E(errore_turno(m, "correggi-turno", riga("--turno T-PROVA --versione 1"), {std::string("aggiungi ") + corto + " / " + x}), "K-ERR-050");
}

// Un file della versione 2 si legge ancora; nella 2 le condizioni non ci sono.
TEST(Condizioni, LaVersioneDelFile) {
    PacchettoInMemoria m = mandato();
    cambia(m, "turni.json", [](JsonDati& d) { d["schema_versione"] = 2; });
    EXPECT_EQ(uscite(m, {"2027-02-10"}), uscite(mandato(), {"2027-02-10"}));
    cambia(m, "turni.json", [](JsonDati& d) { versione(per_codice_json(d["turni"], "T-PROVA"), 1)["elementi"][0]["vale_con"] = {"C-CL-000001"}; });
    EXPECT_THROW(lettura(m), std::logic_error);
    cambia(m, "turni.json", [](JsonDati& d) { d["schema_versione"] = 3; });
    EXPECT_EQ(cosa_fa(m, "2027-02-10", "T-PROVA").substr(0, 17), "PRESA 05:40-05:50");
}
