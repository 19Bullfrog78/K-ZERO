// K-Zero - prove di quello che e' scritto a mano nei calendari del registro delle linee (K-047, punto 0; src/api/linee_a_mano.cpp): i giorni che il comando non
// riguarda restano nel file com'erano (interrompi-corse e aggiungi-date-corsa), quelli che il comando ha deciso si dicono, gli altri lo fermano con dei passi che
// arrivano in fondo. In fondo una prova con scritte a caso (seme fisso): si seguono sempre i consigli dei messaggi. Dati inventati.
#include <gtest/gtest.h>

#include <random>

#include "linee_consigli.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

const char* kV = "CAL-CL-000001";
const char* kD1 = "CAL-CL-000001-D1";

// Il mercoledi' 10 marzo tolto e la domenica 14 aggiunta, a mano, nello stesso calendario.
PacchettoInMemoria tolto_e_aggiunto() {
    return a_mano(due(), kV, [](JsonDati& c) {
        c["date_tolte"] = {"2027-03-10"};
        c["date_aggiunte"] = {"2027-03-14"};
    });
}
int quante_251(const PacchettoInMemoria& m) { return controlla(m).quanti("K-CTR-251"); }

// I comandi di un messaggio, tutti: i passi con le deviazioni, se ci sono; se no quelli detti giorno per giorno.
std::vector<std::string> tutti_i_comandi(const std::string& t) {
    std::smatch x;
    if (std::regex_search(t, x, std::regex("Per scrivere (?:quei giorni nel registro|nel registro quei giorni della corsa \\S+): (.*?)\\.(?: (?:Poi ripetere|Non serve)|\\n|$)"))) {
        std::vector<std::string> v;
        std::string passi = x[1];
        for (std::size_t i; (i = passi.find("; poi ")) != std::string::npos; passi = passi.substr(i + 6)) v.push_back(passi.substr(0, i));
        v.push_back(passi);
        return v;
    }
    std::set<std::string> v;
    const auto ogni = [&](const char* forma, const std::function<void(const std::smatch&)>& f) {
        const std::regex r(forma);
        for (std::sregex_iterator i(t.begin(), t.end(), r), fine; i != fine; ++i) f(*i);
    };
    ogni("kzero interrompi-corse --corse (\\S+) ((?:--dal [0-9-]+ --al [0-9-]+(?:, poi )?)+)", [&](const std::smatch& m) {
        const std::string periodi = m[2];
        const std::regex uno("--dal ([0-9-]+) --al ([0-9-]+)");
        for (std::sregex_iterator i(periodi.begin(), periodi.end(), uno), fine; i != fine; ++i) v.insert("kzero interrompi-corse --corse " + m.str(1) + " " + i->str(0));
    });
    ogni("gira anche il ([0-9-]+(?:, [0-9-]+)*)[^:]*: scriverlo come data aggiunta \\(kzero aggiungi-date-corsa --corsa (\\S+)\\)", [&](const std::smatch& m) {
        v.insert("kzero aggiungi-date-corsa --corsa " + m.str(2) + " --date \"" + std::regex_replace(m.str(1), std::regex(", "), ";") + "\"");
    });
    ogni("(kzero aggiungi-date-corsa --corsa \\S+ --date \"[^\"]+\")", [&](const std::smatch& m) { v.insert(m[1]); });
    return {v.begin(), v.end()};
}

}  // namespace

// --- a) un giorno tolto e uno aggiunto a mano nello stesso calendario -------------------------------------------------------------------------------

TEST(LineeAMano, UnoToltoEUnoAggiuntoNeiDueOrdini) {
    const PacchettoInMemoria m = tolto_e_aggiunto();
    const std::map<Day, std::string> nel_file = percorsi(m);
    const auto neve = [](const PacchettoInMemoria& x) { return passo(x, "interrompi-corse", ferma("CL-000001", "2027-03-10", "2027-03-10"), con_conferma("Neve")); };
    const auto fiera = [](const PacchettoInMemoria& x) { return passo(x, "aggiungi-date-corsa", date("2027-03-14"), {"motivo: Fiera"}); };
    const Passo prima_neve = neve(m), prima_fiera = fiera(m);
    // Quello che non riguarda il comando resta com'era, con il motivo se c'era, e lo dice: gira o no, e il comando per scriverlo.
    C_E(prima_neve.uscita, "Nel calendario CAL-CL-000001 resta com'era quello che e' scritto a mano: date aggiunte 2027-03-14. Nel file la corsa CL-000001 gira anche il 2027-03-14, nel registro no: per "
                           "scriverlo li', kzero aggiungi-date-corsa --corsa CL-000001 --date \"2027-03-14\".");
    C_E(prima_fiera.uscita, "Nel calendario CAL-CL-000001 resta com'era quello che e' scritto a mano: date tolte 2027-03-10. Nel file la corsa CL-000001 non gira il 2027-03-10, nel registro si': per "
                            "scriverlo li', kzero interrompi-corse --corse CL-000001 --dal 2027-03-10 --al 2027-03-10.");
    for (const Passo* p : {&prima_neve, &prima_fiera}) {
        EXPECT_EQ(percorsi(p->m), nel_file);
        EXPECT_EQ(quante_251(p->m), 1) << "resta finche' non sono state portate tutte";
    }
    for (const PacchettoInMemoria& fine : {fiera(prima_neve.m).m, neve(prima_fiera.m).m}) {
        EXPECT_EQ(percorsi(fine), nel_file);
        a_posto(fine, "tutte e due nel registro");
    }
}

// Una sospensione a mano piu' lunga dell'interruzione: i giorni che restano sono ancora fermi, con il loro motivo.
TEST(LineeAMano, UnaSospensioneSiPortaUnPezzoAllaVolta) {
    const PacchettoInMemoria m = a_mano(due(), kV, campo("sospensioni", JsonDati::array({{{"dal", "2027-03-08"}, {"al", "2027-03-19"}, {"motivo", "Frana sul passo"}}})));
    const std::map<Day, std::string> nel_file = percorsi(m);
    const Passo p = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-10", "2027-03-12"), con_conferma("Frana"));
    EXPECT_EQ(percorsi(p.m), nel_file);
    JsonDati calendari = documento(p.m, "calendari.json");
    const JsonDati sospensioni = per_codice_json(calendari["calendari"], kV).at("sospensioni");
    ASSERT_EQ(sospensioni.size(), 3u) << sospensioni.dump();
    EXPECT_EQ(sospensioni[0], (JsonDati{{"dal", "2027-03-08"}, {"al", "2027-03-09"}, {"motivo", "Frana sul passo"}}));
    EXPECT_EQ(sospensioni[2], (JsonDati{{"dal", "2027-03-13"}, {"al", "2027-03-19"}, {"motivo", "Frana sul passo"}}));
    PacchettoInMemoria x = passo(p.m, "interrompi-corse", ferma("CL-000001", "2027-03-08", "2027-03-09"), con_conferma("Frana")).m;
    x = passo(x, "interrompi-corse", ferma("CL-000001", "2027-03-13", "2027-03-19"), con_conferma("Frana")).m;
    EXPECT_EQ(percorsi(x), nel_file);
    a_posto(x, "tutta nel registro");
}

// Anche quello che e' cambiato a mano in altro modo resta: la fine del calendario anticipata, un giorno della settimana in piu'.
TEST(LineeAMano, RestaAncheIlPeriodoCambiatoAMano) {
    for (const auto& [nome, valore] : {std::pair<const char*, JsonDati>{"al", "2027-06-04"}, {"giorni", {"lunedi", "martedi", "giovedi", "venerdi"}}}) {
        const PacchettoInMemoria m = a_mano(due(), kV, campo(nome, valore));
        std::map<Day, std::string> atteso = percorsi(m);
        const Passo p = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-08", "2027-03-08"), con_conferma("Neve"));
        atteso.erase(giorno("2027-03-08"));
        EXPECT_EQ(percorsi(p.m), atteso) << nome;
        C_E(p.uscita, std::string("resta com'era quello che e' scritto a mano: \"") + nome + "\"");
        JsonDati calendari = documento(p.m, "calendari.json");
        EXPECT_EQ(per_codice_json(calendari["calendari"], kV).at(nome), valore);
    }
}

// Gli altri comandi non cambiano: si fermano, e adesso i passi che dicono riescono tutti (due scritte nello stesso calendario).
TEST(LineeAMano, GliAltriComandiSiFermanoEIPassiArrivanoInFondo) {
    const PacchettoInMemoria m = con_gemello(tolto_e_aggiunto());
    const std::map<Day, std::string> nel_file = percorsi(m);
    const std::string e = errore(m, "correggi-corsa-linea", versione_uno(), kGemello);
    C_E(e, "nel file la corsa CL-000001 non gira il 2027-03-10");
    C_E(e, "nel file la corsa CL-000001 gira anche il 2027-03-14");
    const std::vector<std::string> comandi = tutti_i_comandi(e);
    ASSERT_EQ(comandi.size(), 2u) << e;
    PacchettoInMemoria x = m;
    for (const std::string& c : comandi) x = esegui(x, c, kPiuPresto);
    x = passo(x, "correggi-corsa-linea", versione_uno(), kGemello).m;
    EXPECT_EQ(percorsi(x), nel_file);
    a_posto(x, "in fondo");
}

// --- b) il comando lascia quel giorno senza nessuna versione ---------------------------------------------------------------------------------------

TEST(LineeAMano, UnGiornoSenzaPiuVersioneLHaDecisoChiScrive) {
    // La deviazione aperta, il 9 giugno tolto a mano dal suo calendario (nel file quel giorno fa il percorso della versione), la versione accorciata al 4.
    const PacchettoInMemoria m = a_mano(con_deviazione("2027-05-31", ""), kD1, campo("date_tolte", {"2027-06-09"}));
    EXPECT_EQ(gira(m, "2027-06-09"), "C-CL-000001");
    const Passo p = passo(m, "correggi-corsa-linea", versione_uno(), {"al: 2027-06-04"});
    C_E(p.uscita, "Nel file la corsa CL-000001 girava il 2027-06-09: adesso non gira, perche' quel giorno non ha piu' nessuna versione. L'ha deciso chi scrive: non e' un giorno perso.");
    NON_C_E(p.uscita, "aggiungi-date-corsa");
    EXPECT_EQ(gira(p.m, "2027-06-09"), "");
    EXPECT_EQ(gira(p.m, "2027-06-04"), "C-CL-000001-D1");
    a_posto(p.m, "accorciata");
    // Un giorno a mano che la versione ha ancora ferma lo stesso il comando.
    const PacchettoInMemoria due_giorni = a_mano(con_deviazione("2027-05-31", ""), kD1, campo("date_tolte", {"2027-06-03", "2027-06-09"}));
    const std::string e = errore(due_giorni, "correggi-corsa-linea", versione_uno(), {"al: 2027-06-04"});
    C_E(e, "nel file il 2027-06-03 la corsa CL-000001 fa il percorso della versione, dopo farebbe la deviazione 1");
    NON_C_E(e, "gira anche il 2027-06-09");
}

// --- c) una domenica nel calendario della versione, dentro una deviazione ------------------------------------------------------------------------------

TEST(LineeAMano, UnaDomenicaDellaVersioneDentroUnaDeviazione) {
    const PacchettoInMemoria m = con_gemello(a_mano(marzo(), kV, campo("date_aggiunte", {"2027-03-14"})));
    EXPECT_EQ(gira(m, "2027-03-14"), "C-CL-000001");
    const std::string e = errore(m, "correggi-corsa-linea", versione_uno(), kGemello);
    C_E(e, "nel file la corsa CL-000001 gira anche il 2027-03-14, e fa il percorso della versione: scriverlo come data aggiunta");
    segui_il_consiglio(a_mano(marzo(), kV, campo("date_aggiunte", {"2027-03-14"})),
                       {"kzero aggiungi-date-corsa --corsa CL-000001 --date \"2027-03-14\"", kCorreggi1 + "\"al: 2027-03-13\"", kNuova + "2027-03-15 --al 2027-03-19" + kStesse}, "la domenica");
    // Lo stesso consiglio lo da' chi la lascia nel file, e chi la porta nel registro dice che per adesso risulta due volte.
    const std::vector<std::string> passi = tutti_i_comandi(passo(m, "interrompi-corse", ferma("CL-000001", "2027-04-05", "2027-04-05"), con_conferma("Neve")).uscita);
    ASSERT_EQ(passi.size(), 3u);
    PacchettoInMemoria x = passo(m, "interrompi-corse", ferma("CL-000001", "2027-04-05", "2027-04-05"), con_conferma("Neve")).m;
    const std::map<Day, std::string> atteso = percorsi(x);
    const Passo data = passo(x, "aggiungi-date-corsa", date("2027-03-14"), {"motivo: Fiera"});
    C_E(data.uscita, "La corsa CL-000001 gira il 2027-03-14, ma per adesso risulta due volte: con il percorso scritto a mano (il percorso della versione) e con quello del registro.");
    EXPECT_EQ(tutti_i_comandi(data.uscita), (std::vector<std::string>{passi[1], passi[2]}));
    for (const std::string& c : passi) x = esegui(x, c, kPiuPresto);
    EXPECT_EQ(percorsi(x), atteso);
    a_posto(x, "la domenica nel registro");
}
// Al contrario: una domenica della deviazione, fuori dal suo periodo.
TEST(LineeAMano, UnaDomenicaDellaDeviazioneFuoriDalSuoPeriodo) {
    segui_il_consiglio(a_mano(marzo(), kD1, campo("date_aggiunte", {"2027-03-28"})),
                       {"kzero aggiungi-date-corsa --corsa CL-000001 --date \"2027-03-28\"", kNuova + "2027-03-28 --al 2027-03-28" + kPresi}, "la domenica della deviazione");
}

// --- d) la corsa che gira due volte ----------------------------------------------------------------------------------------------------------------------

TEST(LineeAMano, LaCorsaCheGiraDueVolteSiDiceConIGiorni) {
    const PacchettoInMemoria m = a_mano(marzo(), kD1, campo("date_aggiunte", {"2027-03-28"}));
    const PacchettoInMemoria due_volte = a_mano(m, kV, campo("date_aggiunte", {"2027-03-28"}));
    EXPECT_EQ(controlla(m).quanti("K-CTR-251 v4"), 0) << "una volta sola";
    Controllo c = controlla(due_volte);
    EXPECT_EQ(c.quanti("K-CTR-251 v4"), 1) << "un avviso per corsa";
    C_E(c.testo(), "K-CTR-251: Corsa di linea CL-000001: gira due volte il 2027-03-28, per quello che e' scritto a mano nei calendari CAL-CL-000001, CAL-CL-000001-D1.");
    c = controlla(a_mano(marzo(), kV, [](JsonDati& k) { k.erase("toglie"); }));
    C_E(c.testo(), "K-CTR-251: Corsa di linea CL-000001: gira due volte in 15 giorni (dal 2027-03-01 al 2027-03-05, dal 2027-03-08 al 2027-03-12, dal 2027-03-15 al 2027-03-19)");
    EXPECT_EQ(controlla(marzo()).quanti("K-CTR-251"), 0);
}

// --- e) una data in un giorno in cui la corsa non ha nessuna versione ------------------------------------------------------------------------------------

TEST(LineeAMano, UnaDataFuoriDaOgniVersioneResta) {
    const PacchettoInMemoria m = a_mano(due(), kV, campo("date_aggiunte", {"2027-06-20"}));   // la versione finisce il 10 giugno
    EXPECT_EQ(gira(m, "2027-06-20"), "C-CL-000001");
    const std::string come = "Nel file la corsa CL-000001 gira anche il 2027-06-20, ma nel registro quel giorno non ha nessuna versione: per scriverlo li' prima allungare la versione (kzero "
                             "correggi-corsa-linea --corsa CL-000001 --versione 1, \"al: 2027-06-20\") o scriverne una (kzero cambia-corsa-linea --corsa CL-000001 --dal 2027-06-20, \"al: "
                             "2027-06-20\"), poi, se non e' uno dei suoi giorni, kzero aggiungi-date-corsa --corsa CL-000001.";
    // Ogni comando la lascia nel file, non solo i due.
    const Passo neve = passo(m, "interrompi-corse", ferma("CL-000001", "2027-04-05", "2027-04-05"), con_conferma("Neve"));
    const Passo lunga = passo(m, "correggi-corsa-linea", versione_uno(), {"al: 2027-06-20"});
    const Passo gemello = passo(con_gemello(m), "correggi-corsa-linea", versione_uno(), kGemello);
    for (const Passo* p : {&neve, &lunga, &gemello}) EXPECT_EQ(gira(p->m, "2027-06-20"), "C-CL-000001");
    C_E(neve.uscita, come);
    C_E(gemello.uscita, come);
    // Il consiglio fino in fondo: la versione allungata, poi la data.
    C_E(lunga.uscita, "kzero aggiungi-date-corsa --corsa CL-000001 --date \"2027-06-20\"");
    const PacchettoInMemoria x = passo(lunga.m, "aggiungi-date-corsa", date("2027-06-20"), {"motivo: Sagra"}).m;
    EXPECT_EQ(percorsi(x), percorsi(lunga.m));
    a_posto(x, "allungata");
    // L'altra strada: una versione nuova solo per quel giorno e dintorni; la data passa a lei, e la corsa non gira mai due volte.
    PacchettoInMemoria y = passo(m, "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-06-14"); }, {"al: 2027-06-20"}).m;
    EXPECT_EQ(gira(y, "2027-06-20"), "C-CL-000001") << "la domenica non e' un giorno della versione 2: resta quello che e' scritto a mano";
    y = passo(y, "aggiungi-date-corsa", date("2027-06-20"), {"motivo: Sagra"}).m;
    EXPECT_EQ(gira(y, "2027-06-20"), "C-CL-000001-V2");
    a_posto(y, "la versione nuova");
    // Un giorno che la versione nuova fa da sola (un lunedi').
    const PacchettoInMemoria lunedi = a_mano(due(), kV, campo("date_aggiunte", {"2027-06-21"}));
    const Passo z = passo(lunedi, "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno("2027-06-14"); }, {"al: 2027-06-30", "orario: F-STAZIONE 06:01"});
    EXPECT_EQ(gira(z.m, "2027-06-21"), "C-CL-000001-V2");
    C_E(z.uscita, "il 2027-06-21");
    a_posto(z.m, "la versione nuova la fa lei");
}

// --- f) una domenica dentro il periodo che si ferma ------------------------------------------------------------------------------------------------------

TEST(LineeAMano, UnaDomenicaDentroLInterruzioneLHaDecisoChiScrive) {
    const PacchettoInMemoria m = a_mano(due(), kV, campo("date_aggiunte", {"2027-03-14"}));
    const Passo p = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-08", "2027-03-14"), con_conferma("Neve"));
    C_E(p.uscita, "Nel file la corsa CL-000001 girava il 2027-03-14: adesso non gira, perche' e' dentro l'interruzione scritta adesso.");
    EXPECT_EQ(gira(p.m, "2027-03-14"), "");
    a_posto(p.m, "ferma");
    // Lo stesso allungando un'interruzione che c'e' gia'.
    const Passo prima = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-08", "2027-03-12"), con_conferma("Neve"));
    EXPECT_EQ(gira(prima.m, "2027-03-14"), "C-CL-000001");
    const Passo q = passo(prima.m, "correggi-interruzione", ferma("CL-000001", "2027-03-08"), {"al: 2027-03-14", "confermata da: mail", "confermata il: 2026-09-03 09:00"});
    C_E(q.uscita, "adesso non gira, perche' e' dentro l'interruzione scritta adesso");
    a_posto(q.m, "allungata");
}

// Una scritta che non cambiava niente (il 18 marzo tolto alla versione, quando lo fa la deviazione) non fa niente neanche dopo: accorciando la deviazione quel giorno torna
// alla versione, e la corsa gira. Trovato dalla prova a caso qui sotto.
TEST(LineeAMano, UnaScrittaSenzaEffettoNonNePrendeUnoDopo) {
    const PacchettoInMemoria m = a_mano(marzo(), kV, campo("date_tolte", {"2027-03-18"}));
    EXPECT_EQ(gira(m, "2027-03-18"), "C-CL-000001-D1");
    const Passo p = passo(m, "correggi-deviazione", quale(1), {"al: 2027-03-12"});
    EXPECT_EQ(gira(p.m, "2027-03-18"), "C-CL-000001");
    C_E(p.uscita, "nel calendario CAL-CL-000001 c'era scritto a mano: date tolte 2027-03-18. Adesso vale quello del registro delle linee");
    a_posto(p.m, "accorciata");
    // Un comando che non tocca quel giorno non tocca neanche quel calendario.
    const Passo q = passo(m, "correggi-deviazione", quale(1), {"dal: 2027-03-02"});
    EXPECT_EQ(quante_251(q.m), 1);
}

// --- A caso, con un seme fisso ------------------------------------------------------------------------------------------------------------------------------

// Scritte a mano a caso nei calendari della versione e della deviazione. Il comando che si ferma: si eseguono i comandi del messaggio finche' riesce, e alla fine ogni
// giorno e' quello del file. Il comando che le lascia: i giorni che non riguarda sono quelli di prima.
void consigli_a_caso(unsigned seme) {
    std::mt19937 caso(seme);
    const auto tra = [&](int a, int b) { return a + static_cast<int>(caso() % static_cast<unsigned>(b - a + 1)); };
    static const PacchettoInMemoria base = con_gemello(marzo());   // la versione fino al 10 giugno, la deviazione 1 dal 1 al 19 marzo
    int fermati = 0, tenuti = 0;
    for (int giro = 0; giro < 14; ++giro) {
        SCOPED_TRACE(giro);
        PacchettoInMemoria m = base;
        std::set<Day> usati;
        const auto giorno_libero = [&] {
            for (;;) {
                const Day d = giorno("2027-02-22") + tra(0, 34);
                if (usati.insert(d).second) return d;
            }
        };
        for (int k = tra(1, 4); k > 0; --k) {
            const Day d = giorno_libero();
            const char* calendario = tra(0, 1) ? kV : kD1;
            const bool aggiunta = tra(0, 1);
            const Lettura l = lettura(m);
            const Calendar& c = *Index(l.pacchetto).calendar(calendario);
            if (d < c.range.from || d > c.range.to) continue;   // fuori dal periodo sarebbe K-CTR-013: il caso e), sopra
            m = a_mano(m, calendario, [&](JsonDati& x) { x[aggiunta ? "date_aggiunte" : "date_tolte"].push_back(text_from_day(d)); });
        }
        std::map<Day, std::string> nel_file;
        try {
            nel_file = percorsi(m);
        } catch (const std::logic_error&) {
            continue;   // due volte lo stesso giorno: un errore, non una scelta
        }
        // Il comando che si ferma: un messaggio solo basta.
        PacchettoInMemoria x = m;
        if (const std::string e = errore(m, "correggi-corsa-linea", versione_uno(), kGemello); !e.empty()) {
            ++fermati;
            ASSERT_TRUE(contiene(e, "K-ERR-076")) << e;
            const std::vector<std::string> comandi = tutti_i_comandi(e);
            ASSERT_FALSE(comandi.empty()) << e;
            for (const std::string& c : comandi) ASSERT_NO_THROW(x = esegui(x, c, kPiuPresto)) << c << "\nda:\n" << e;
        }
        ASSERT_NO_THROW(x = passo(x, "correggi-corsa-linea", versione_uno(), kGemello).m);
        EXPECT_EQ(percorsi(x), nel_file);
        a_posto(x, "in fondo");
        // Il comando che le lascia.
        const Passo p = passo(m, "interrompi-corse", ferma("CL-000001", "2027-03-24", "2027-04-06"), con_conferma("Neve"));
        std::map<Day, std::string> atteso = nel_file;
        for (Day d = giorno("2027-03-24"); d <= giorno("2027-04-06"); ++d) atteso.erase(d);
        EXPECT_EQ(percorsi(p.m), atteso) << p.uscita;
        tenuti += contiene(p.uscita, "resta com'era");
    }
    EXPECT_GE(fermati, 3) << "la prova deve trovare dei casi in cui ci si ferma";
    EXPECT_GE(tenuti, 1);
}
TEST(LineeAMano, IConsigliArrivanoSempreInFondo1) { consigli_a_caso(47); }
TEST(LineeAMano, IConsigliArrivanoSempreInFondo2) { consigli_a_caso(48); }
TEST(LineeAMano, IConsigliArrivanoSempreInFondo3) { consigli_a_caso(49); }
TEST(LineeAMano, IConsigliArrivanoSempreInFondo4) { consigli_a_caso(50); }
