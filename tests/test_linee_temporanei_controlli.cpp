// K-Zero - prove dei controlli sui cambi temporanei delle linee (K-046, punto 3): K-CTR-255 (una deviazione o un'interruzione aperta), le varianti nuove di
// K-CTR-254 (il registro cambiato a mano), K-CTR-251 sugli elementi nuovi, K-CTR-252, e gli altri comandi, che non cambiano. Dati inventati.
#include <gtest/gtest.h>

#include "ditta_prove.hpp"
#include "legami_prove.hpp"
#include "linee_prove.hpp"
#include "posti_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

#define C_E(testo, x) EXPECT_TRUE(contiene(testo, x)) << "manca \"" << (x) << "\" in:\n" << (testo)

using Righe = std::vector<std::string>;
// La deviazione 1 dal 5 al 16 ottobre e la 2 del solo giovedi' in primavera, un'interruzione a gennaio, una domenica aggiunta.
const PacchettoInMemoria& pieno() {
    static const PacchettoInMemoria m = [] {
        const auto dev = [](const char* dal, const char* al) { return [=](auto& p) { p.corsa = "CL-000001"; p.dal = giorno(dal); p.al = giorno(al); }; };
        PacchettoInMemoria x = passo(con_due_linee(pacchetto_demo()), "nuova-deviazione", dev("2026-10-05", "2026-10-16"), {"motivo: Lavori", "togli fermata: F-CASTELROVO-ALTO"}).m;
        x = passo(x, "nuova-deviazione", dev("2027-02-01", "2027-03-31"), {"motivo: Mercato", "giorni: giovedi", "orario: F-STAZIONE 05:55"}).m;
        x = passo(x, "interrompi-corse", [](auto& p) { p.corse = "CL-000001"; p.dal = giorno("2027-01-11"); p.al = giorno("2027-01-15"); p.decisa_da = "causa_esterna"; }, con_conferma("Neve")).m;
        return passo(x, "aggiungi-date-corsa", [](auto& p) { p.corsa = "CL-000001"; p.date = "2026-10-11"; }, {"motivo: Fiera"}).m;
    }();
    return m;
}
PacchettoInMemoria con(const std::string& file, const std::function<void(JsonDati&)>& f) {
    PacchettoInMemoria m = pieno();
    cambia(m, file, f);
    return m;
}
std::string delle_linee(const Controllo& c) {
    std::string t;
    for (const auto& [k, n] : c.codici)
        if (k >= "K-CTR-251" && k < "K-CTR-256") t += (t.empty() ? "" : ", ") + k + " x" + std::to_string(n);
    return t;
}
JsonDati& corsa_json(JsonDati& d) { return d["corse"][0]; }

}  // namespace

TEST(LineeTemporaneiControlli, IlPacchettoDiPartenzaEAPosto) {
    const Controllo c = controlla(pieno());
    EXPECT_EQ(delle_linee(c), "") << c.testo();
    EXPECT_EQ(c.errori_nei_dati, 0) << c.testo();
}

// K-CTR-255: un avviso per ognuna, con da quando e fin dove vale adesso; chiusa, l'avviso non c'e' piu'. Sabotaggi: un'aperta non detta; l'avviso che resta.
TEST(LineeTemporaneiControlli, QuelloCheEApertoSiDice) {
    PacchettoInMemoria m = passo(pieno(), "nuova-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-05-03"); }, {"motivo: Ponte", "orario: F-STAZIONE 05:50"}).m;
    Controllo c = controlla(m);
    EXPECT_EQ(delle_linee(c), "K-CTR-255 v0 x1") << c.testo();
    C_E(c.testo(), "K-CTR-255: Corsa di linea CL-000001 (B-C delle 6.03): la deviazione 3 (versione 1) e' aperta: comincia il 2027-05-03 e adesso vale fino al 2027-06-10, la fine della versione. Il "
                   "programma non usa l'orologio: resta finche' non la si chiude (kzero chiudi-deviazione).");
    EXPECT_EQ(c.errori_nei_dati, 0);
    const auto neve = [](const char* dal) { return [dal](auto& p) { p.corse = "CL-000001"; p.dal = giorno(dal); p.decisa_da = "azienda"; }; };
    m = passo(m, "interrompi-corse", neve("2027-06-07"), con_conferma("Neve")).m;
    c = controlla(m);
    EXPECT_EQ(delle_linee(c), "K-CTR-255 v0 x1, K-CTR-255 v1 x1") << c.testo();
    C_E(c.testo(), "l'interruzione che comincia il 2027-06-07 e' aperta: adesso ferma la corsa fino al 2027-06-10");
    // Chiuse tutte e due: nessun avviso.
    PacchettoInMemoria chiuse = passo(m, "chiudi-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.deviazione = 3; p.al = giorno("2027-05-14"); }).m;
    chiuse = passo(chiuse, "chiudi-interruzione", [](auto& p) { p.corse = "CL-000001"; p.dal = giorno("2027-06-07"); p.al = giorno("2027-06-08"); }).m;
    EXPECT_EQ(delle_linee(controlla(chiuse)), "") << controlla(chiuse).testo();
    // Variante 2: la linea finisce prima; l'interruzione aperta adesso non ferma nessun giorno, e la deviazione aperta di un sabato non ha giorni (S3).
    PacchettoInMemoria f = passo(pieno(), "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000002"; }).m;
    f = passo(f, "nuova-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-05-08"); }, {"motivo: Ponte", "orario: F-STAZIONE 05:50"}).m;
    f = passo(f, "interrompi-corse", neve("2027-06-07"), con_conferma("Neve")).m;
    f = passo(f, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2027-05-10"); p.decisa_da = "committente"; }).m;
    c = controlla(f);
    EXPECT_EQ(delle_linee(c), "K-CTR-255 v0 x1, K-CTR-255 v2 x1") << c.testo();
    C_E(c.testo(), "adesso vale fino al 2027-05-09, la fine della versione, ma adesso in quei giorni la corsa non gira mai.");
    C_E(c.testo(), "l'interruzione che comincia il 2027-06-07 e' aperta, ma adesso non ferma nessun giorno");
    // Il comando lo dice gia' con il comando per chiuderla: l'avviso non si ripete nella sua uscita.
    const std::string uscita = passo(pieno(), "nuova-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-05-03"); }, {"motivo: Ponte", "orario: F-STAZIONE 05:50"}).uscita;
    C_E(uscita, "La deviazione e' APERTA");
    EXPECT_FALSE(contiene(uscita, "K-CTR-255")) << uscita;
}

// K-CTR-254: ogni variante nuova da' un errore solo, che ferma la giornata, e nessun avviso in piu'.
TEST(LineeTemporaneiControlli, OgniErroreDelRegistroCambiatoAMano) {
    const auto prova = [](int variante, const char* messaggio, const std::function<void(JsonDati&)>& f) {
        const PacchettoInMemoria m = con("linee.json", [&](JsonDati& d) { f(corsa_json(d)); });
        const Controllo c = controlla(m);
        EXPECT_EQ(delle_linee(c), "K-CTR-254 v" + std::to_string(variante) + " x1") << messaggio << "\n" << c.testo();
        C_E(c.testo(), messaggio);
        EXPECT_EQ(c.errori_nei_dati, 1) << c.testo();
        C_E(errore(m, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Un'altra"}), "il registro delle linee ha un errore (K-CTR-254");
    };
    prova(10, "la deviazione 1 e' della versione 7, che la corsa non ha", [](JsonDati& c) { c["deviazioni"][0]["versione"] = 7; });
    prova(11, "una deviazione comincia il 2026-10-05 e finisce il 2026-10-01, prima di cominciare", [](JsonDati& c) { c["deviazioni"][0]["al"] = "2026-10-01"; });
    prova(11, "un'interruzione comincia il 2027-01-11 e finisce il 2027-01-10", [](JsonDati& c) { c["interruzioni"][0]["al"] = "2027-01-10"; });
    prova(12, "la deviazione 2 e la deviazione 1 prendono tutte e due il 2026-10-08", [](JsonDati& c) { c["deviazioni"][1]["dal"] = "2026-10-05"; });
    prova(13, "la deviazione 2 ha scritto un giorno della settimana che la sua versione 1 non ha", [](JsonDati& c) { c["deviazioni"][1]["giorni"].push_back("sabato"); });
    prova(14, "la deviazione 1 non fa le stesse linee della sua versione 1", [](JsonDati& c) { c["deviazioni"][0]["linee"][0]["linea"] = "LN-000002"; });
    prova(15, "la deviazione 1: i pezzi delle linee non tornano: la corsa non passa da li' (F-SORGENTA)", [](JsonDati& c) {
        c["deviazioni"][0]["linee"][0]["da"] = {{"luogo", "F-SORGENTA"}};
        c["deviazioni"][0]["linee"][0]["a"] = {{"luogo", "F-PRADELLO"}};
    });
    prova(16, "la deviazione 1: il contenuto non torna: un orario torna indietro (F-PRADELLO)", [](JsonDati& c) { c["deviazioni"][0]["fermate"][2]["orario"] = "06:00"; });
    prova(16, "la deviazione 1: il contenuto non torna: una fermata e' in un luogo privato (PP-01)", [](JsonDati& c) { c["deviazioni"][0]["fermate"][2]["luogo"] = "PP-01"; });
    prova(17, "la deviazione 1: c'e' un'altra deviazione con lo stesso numero", [](JsonDati& c) { c["deviazioni"][1]["numero"] = 1; });
    prova(18, "le interruzioni che cominciano il 2027-01-11 e il 2027-01-15 si sovrappongono", [](JsonDati& c) {
        JsonDati i = c["interruzioni"][0];
        i["dal"] = "2027-01-15";
        i["al"] = "2027-01-20";
        c["interruzioni"].push_back(i);
    });
    prova(19, "la data aggiunta del 2027-01-14 e' dentro l'interruzione che comincia il 2027-01-11", [](JsonDati& c) { c["date_aggiunte"][0]["data"] = "2027-01-14"; });
    prova(20, "la deviazione 1 comincia il 2026-09-07, fuori dal periodo della sua versione 1 (dal 2026-09-14 al 2027-06-10)", [](JsonDati& c) { c["deviazioni"][0]["dal"] = "2026-09-07"; });
    prova(21, "la data aggiunta del 2026-10-11 e' scritta due volte", [](JsonDati& c) { c["date_aggiunte"].push_back(c["date_aggiunte"][0]); });
}
// Un orario che torna indietro anche in corse.json lo dice K-CTR-017 sulla corsa della deviazione: un problema solo.
TEST(LineeTemporaneiControlli, UnProblemaSoloPerLoStessoFatto) {
    PacchettoInMemoria m = con("linee.json", [](JsonDati& d) { corsa_json(d)["deviazioni"][0]["fermate"][2]["orario"] = "06:00"; });
    cambia(m, "corse.json", [](JsonDati& d) { per_codice_json(d["corse"], "C-CL-000001-D1")["passaggi"][2]["orario"] = "06:00"; });
    const Controllo c = controlla(m);
    EXPECT_EQ(delle_linee(c), "") << c.testo();
    EXPECT_EQ(c.quanti("K-CTR-017"), 1) << c.testo();
    // Se la versione e' gia' detta, della sua deviazione non si dice altro.
    const Controllo v = controlla(con("linee.json", [](JsonDati& d) { corsa_json(d)["versioni"][0]["al"] = "2026-09-01"; }));
    EXPECT_EQ(delle_linee(v), "K-CTR-254 v1 x1") << v.testo();
}

// NON sono errori: l'al di una deviazione dopo la fine della versione, una data o un'interruzione senza versione quel giorno, una data dove la corsa gira gia'.
TEST(LineeTemporaneiControlli, QuelloCheNonEUnErrore) {
    PacchettoInMemoria f = passo(pieno(), "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000002"; }).m;
    f = passo(f, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2027-03-15"); p.decisa_da = "azienda"; }).m;
    EXPECT_EQ(delle_linee(controlla(f)), "") << controlla(f).testo();
    f = passo(pieno(), "togli-corsa-linea", [](auto& p) { p.corsa = "CL-000002"; }).m;
    f = passo(f, "togli-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.deviazione = 2; }).m;
    f = passo(f, "fine-linee", [](auto& p) { p.linee = "LN-000001"; p.dal = giorno("2026-11-02"); p.decisa_da = "azienda"; }).m;   // l'interruzione resta senza versione
    EXPECT_EQ(delle_linee(controlla(f)), "") << controlla(f).testo();
    const PacchettoInMemoria gia = passo(pieno(), "correggi-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; }, {"giorni: tutti", "calendario: CAL-SEMPRE"}).m;
    EXPECT_EQ(delle_linee(controlla(gia)), "") << controlla(gia).testo();
    // K-CTR-252 guarda i giorni scritti nella versione: tutta interrotta, non e' una versione senza giorni.
    const PacchettoInMemoria ferma = passo(con_due_linee(pacchetto_demo()), "interrompi-corse",
                                           [](auto& p) { p.corse = "CL-000001"; p.dal = giorno("2026-09-14"); p.al = giorno("2027-06-10"); p.decisa_da = "azienda"; }, con_conferma("Frana")).m;
    EXPECT_EQ(delle_linee(controlla(ferma)), "") << controlla(ferma).testo();
    EXPECT_EQ(controlla(ferma).errori_nei_dati, 0) << controlla(ferma).testo();   // K-CTR-015 non guarda i calendari del registro
}

// K-CTR-251 anche sugli elementi nuovi: la corsa e il calendario della deviazione, le sospensioni, le date, "toglie".
TEST(LineeTemporaneiControlli, GliElementiCambiatiAMano) {
    const auto prova = [](const char* file, const char* elenco, const char* codice, const char* campo, const std::function<void(JsonDati&)>& f, const char* attesi = "K-CTR-251 v0 x1") {
        const Controllo c = controlla(con(file, [&](JsonDati& d) { f(per_codice_json(d[elenco], codice)); }));
        EXPECT_EQ(delle_linee(c), attesi) << codice << " " << campo << "\n" << c.testo();
        C_E(c.testo(), codice);
        C_E(c.testo(), std::string("non e' piu' come nel registro delle linee: e' diverso il campo \"") + campo + "\"");
    };
    prova("corse.json", "corse", "C-CL-000001-D1", "passaggi", [](JsonDati& x) { x["passaggi"][0]["orario"] = "06:04"; });
    prova("calendari.json", "calendari", "CAL-CL-000001-D1", "date_aggiunte", [](JsonDati& x) { x.erase("date_aggiunte"); });
    prova("calendari.json", "calendari", "CAL-CL-000001", "sospensioni", [](JsonDati& x) { x.erase("sospensioni"); });
    prova("calendari.json", "calendari", "CAL-CL-000001", "toglie", [](JsonDati& x) { x["toglie"]["calendari"].erase(1); },
          "K-CTR-251 v0 x1, K-CTR-251 v4 x1");   // K-047: senza "toglie" quei giorni la corsa gira due volte, e lo dice
    const Controllo c = controlla(con("corse.json", [](JsonDati& d) {
        for (std::size_t i = 0; i < d["corse"].size(); ++i)
            if (d["corse"][i]["codice"] == "C-CL-000001-D2") return d["corse"].erase(i);
    }));
    EXPECT_EQ(delle_linee(c), "K-CTR-251 v1 x1") << c.testo();
    C_E(c.testo(), "Corsa di linea CL-000001 (deviazione 2): la corsa C-CL-000001-D2 non c'e' nel pacchetto.");
}

// I motivi sono testi comuni: un nome scritto per sbaglio da' un avviso solo (nel calendario il motivo e' fisso).
TEST(LineeTemporaneiControlli, IMotiviSonoTestiComuni) {
    const auto quanti = [](const PacchettoInMemoria& m) {
        const Controllo c = controlla(m);
        return std::count_if(c.messaggi.begin(), c.messaggi.end(), [](const std::string& x) { return x.rfind("K-CTR-136", 0) == 0; });
    };
    const std::string nome = documento(pieno(), "persone.json").at("persone").at(0).at("nome").get<std::string>();
    const auto prima = quanti(pieno());
    PacchettoInMemoria m = passo(pieno(), "correggi-interruzione", [](auto& p) { p.corse = "CL-000001"; p.dal = giorno("2027-01-11"); }, {"motivo: Lo ha chiesto " + nome}).m;
    EXPECT_EQ(quanti(m), prima + 1) << controlla(m).testo();
    m = passo(pieno(), "aggiungi-date-corsa", [](auto& p) { p.corsa = "CL-000001"; p.date = "2026-11-08"; }, {"motivo: Festa di " + nome}).m;
    EXPECT_EQ(quanti(m), prima + 1) << controlla(m).testo();
    m = passo(pieno(), "correggi-deviazione", [](auto& p) { p.corsa = "CL-000001"; p.deviazione = 1; }, {"motivo: Lavori davanti a casa di " + nome}).m;
    EXPECT_EQ(quanti(m), prima + 1) << controlla(m).testo();
}

// Dopo ogni comando riuscito kzero controlla non ha errori nuovi del registro: una passeggiata con un generatore fisso sui dieci comandi e su quelli del K-045.
// Nessun comando produce una variante di K-CTR-254 (D5), un K-CTR-013/014 o un K-CTR-251, e la corsa non gira mai due volte.
TEST(LineeTemporaneiControlli, NessunComandoRovinaIlRegistro) {
    std::uint32_t seme = 255;
    const auto caso = [&](int n) {
        seme = seme * 1664525u + 1013904223u;
        return static_cast<int>((seme >> 16) % static_cast<std::uint32_t>(n));
    };
    const auto un_giorno = [&] { return giorno("2026-09-10") + caso(280); };
    int riusciti = 0, rifiutati = 0;
    std::map<std::string, int> per_comando;
    for (int giro = 0; giro < 6; ++giro) {
        PacchettoInMemoria m = con_due_linee(pacchetto_demo());
        for (int k = 0; k < 40; ++k) {
            const std::string corsa = caso(3) ? "CL-000001" : "CL-000002";
            const Day dal = un_giorno(), al = dal + caso(40);
            const int numero = 1 + caso(4);
            const std::string ora_nuova = "orario: F-PRADELLO 06:" + std::to_string(30 + caso(20));
            std::string comando;
            Cambia f;
            Righe righe;
            switch (caso(14)) {
                case 0:
                case 1:
                    comando = "nuova-deviazione";
                    f = [&](auto& p) { p.corsa = corsa; p.dal = dal; if (caso(3)) p.al = al; };
                    righe = {"motivo: Lavori", ora_nuova};
                    if (caso(3) == 0) righe.push_back("giorni: giovedi");
                    break;
                case 2: comando = "correggi-deviazione"; f = [&](auto& p) { p.corsa = corsa; p.deviazione = numero; }; righe = {"al: " + text_from_day(al), ora_nuova}; break;
                case 3: comando = "chiudi-deviazione"; f = [&](auto& p) { p.corsa = corsa; p.deviazione = numero; if (caso(2)) p.al = al; else p.riapri = true; }; break;
                case 4: comando = "togli-deviazione"; f = [&](auto& p) { p.corsa = corsa; p.deviazione = numero; }; break;
                case 5:
                case 6: comando = "interrompi-corse"; f = [&](auto& p) { p.corse = caso(2) ? corsa : "CL-000001;CL-000002"; p.dal = dal; if (caso(5)) p.al = dal + caso(8); p.decisa_da = "azienda"; }; righe = con_conferma("Neve"); break;
                case 7:
                case 8: {
                    const JsonDati d = documento(m, "linee.json");
                    std::string c0 = corsa, quando = text_from_day(dal);
                    for (const JsonDati& x : d.at("corse"))
                        if (x.contains("interruzioni")) {
                            c0 = x.at("codice").get<std::string>();
                            quando = x.at("interruzioni").at(static_cast<std::size_t>(caso(static_cast<int>(x.at("interruzioni").size())))).at("dal").get<std::string>();
                        }
                    const int quale = caso(3);
                    comando = quale == 0 ? "togli-interruzione" : quale == 1 ? "chiudi-interruzione" : "correggi-interruzione";
                    f = [=, &caso](auto& p) { p.corse = c0; p.dal = giorno(quando.c_str()); if (quale == 1) { if (caso(2)) p.al = giorno(quando.c_str()) + caso(10); else p.riapri = true; } };
                    if (quale == 2) righe = {"al: " + text_from_day(giorno(quando.c_str()) + caso(20))};
                    break;
                }
                case 9:
                case 10: comando = "aggiungi-date-corsa"; f = [&](auto& p) { p.corsa = corsa; p.date = text_from_day(dal) + ";" + text_from_day(al); }; righe = {"motivo: Fiera"}; break;
                case 11: comando = "cambia-corsa-linea"; f = [&](auto& p) { p.corsa = corsa; p.dal = dal; }; righe = {ora_nuova}; break;
                case 12: comando = "correggi-corsa-linea"; f = [&](auto& p) { p.corsa = corsa; p.versione = 1 + caso(2); }; righe = {caso(2) ? "al: " + text_from_day(al) : ora_nuova}; break;
                default: comando = "fine-linee"; f = [&](auto& p) { p.linee = "LN-000001;LN-000002"; if (caso(2)) p.togli = true; else { p.dal = dal + 100; p.decisa_da = "azienda"; } }; break;
            }
            PacchettoInMemoria dopo;
            try {
                dopo = passo(m, comando, f, righe).m;
            } catch (const kzero::api::ErroreKZero& e) {
                const std::string codice = e.definizione().codice;
                EXPECT_TRUE(codice == "K-ERR-076" || codice == "K-ERR-077" || codice == "K-ERR-078") << comando << ": " << codice << " " << e.messaggio();
                ++rifiutati;
                continue;
            }
            ++riusciti;
            ++per_comando[comando];
            const Lettura l = lettura(dopo);
            for (const LineTrip& t : l.pacchetto.line_register.trips) giorni_della_corsa(l, t.code);   // lancia se due volte lo stesso giorno
            std::vector<Problem> v = check_package(l.pacchetto);
            const std::vector<Problem> e = scrittura::controlla_elementi(l);
            v.insert(v.end(), e.begin(), e.end());
            for (const Problem& p : v) {
                const auto& def = kzero::api::definizione_controllo(p.check);
                const bool male = def.codice == "K-CTR-251" || def.codice == "K-CTR-254" || def.codice == "K-CTR-013" || def.codice == "K-CTR-014" || def.codice == "K-CTR-012";
                ASSERT_FALSE(male) << "giro " << giro << ", passo " << k << ", " << comando << ": " << def.codice << " v" << p.variant << " in " << p.where.file << " " << p.where.pointer;
            }
            m = std::move(dopo);
        }
    }
    EXPECT_GT(riusciti, 60);
    EXPECT_GT(rifiutati, 40);
    for (const char* c : {"nuova-deviazione", "interrompi-corse", "aggiungi-date-corsa", "fine-linee"}) EXPECT_GT(per_comando[c], 0) << c;
}
