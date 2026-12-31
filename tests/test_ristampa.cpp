// K-Zero - prove di cosa ristampare e chi avvisare (K-048, punto 4): una funzione sola per i comandi delle linee, dei turni e dei preavvisi. Un foglio stampato e' fermo a quando e'
// stato stampato; il programma non avvisa nessuno. Dati inventati.
#include "annullate_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;

namespace {

// I turni da ristampare con i giorni, dal JSON: "T-PROVA 2027-02-03/2027-02-05; ...".
std::string fogli(const JsonDati& j) {
    std::string t;
    for (const JsonDati& f : j.at("da_ristampare")) {
        t += (t.empty() ? "" : "; ") + f.at("turno").get<std::string>();
        for (const JsonDati& p : f.at("giornate").at("periodi")) t += " " + p.at("dal").get<std::string>() + (p.at("dal") == p.at("al") ? "" : "/" + p.at("al").get<std::string>());
        if (f.at("non_c_e_piu") == true) t += " via";
    }
    return t;
}
JsonDati linee_json(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const Righe& r, const char* data = "2027-02-01") {
    return JsonDati::parse(passo(m, comando, json(f), r, data).uscita);
}
Cambia con_i_nomi(const Cambia& f) {
    return [f](auto& p) {
        f(p);
        p.includi_dati_personali = true;
    };
}

}  // namespace

// Un'interruzione: i turni che contengono la corsa, solo dal giorno del comando in poi; un turno che non cambia non c'e'.
TEST(Ristampa, SoloIFogliCheCambiano) {
    const auto f = corse("CL-000001", kG, kG2, "committente");
    EXPECT_EQ(fogli(linee_json(mattina(), "interrompi-corse", f, confermata())), "T-ASSISTE 2027-02-03/2027-02-05; T-PROVA 2027-02-03/2027-02-05");
    EXPECT_EQ(fogli(linee_json(mattina(), "interrompi-corse", f, confermata(), kG1)), "T-ASSISTE 2027-02-04/2027-02-05; T-PROVA 2027-02-04/2027-02-05");
    EXPECT_EQ(fogli(linee_json(mattina(), "interrompi-corse", f, confermata(), "2027-02-06")), "");
    const std::string u = ferma_corse(mattina(), "CL-000001", kG, kG2).uscita;
    C_E(u, "DA RISTAMPARE (un foglio gia' stampato non vale piu'):\n  - turno T-ASSISTE, dal 2027-02-03 al 2027-02-05 (3 giornate).\n  - turno T-PROVA, dal 2027-02-03 al 2027-02-05 (3 giornate).\n"
           "DA AVVISARE (K-Zero non lo fa):\n  - chi fa il turno T-ASSISTE, dal 2027-02-03 al 2027-02-05 (3 giornate).\n");
    // Il nome della linea non sta sul foglio.
    C_E(passo(mattina(), "correggi-linea", [](auto& p) { p.linea = "LN-000001"; }, {"nome: Un altro nome"}).uscita, "DA RISTAMPARE: niente.\n");
}

// Il nome solo con i dati personali; se no nemmeno il codice della persona. E nessun testo fa credere che qualcuno e' stato avvisato.
TEST(Ristampa, ChiAvvisare) {
    const auto f = corse("CL-000001", kG, kG, "committente");
    const std::string senza = passo(mattina(), "interrompi-corse", f, confermata(), "2027-02-01").uscita, con = passo(mattina(), "interrompi-corse", con_i_nomi(f), confermata(), "2027-02-01").uscita;
    NON_C_E(senza, "P-X");
    NON_C_E(senza, "Inventato");
    C_E(con, "  - P-X (Inventato P-X), turno T-PROVA, il 2027-02-03.");
    for (const std::string& u : {senza, con}) {
        NON_C_E(u, "avvisat");
        C_E(u, "DA AVVISARE (K-Zero non lo fa)");
    }
    const JsonDati j = linee_json(mattina(), "interrompi-corse", f, confermata()), k = linee_json(mattina(), "interrompi-corse", con_i_nomi(f), confermata());
    EXPECT_EQ(j.at("da_avvisare").at(1).at("chi"), "chi fa il turno T-PROVA");
    EXPECT_TRUE(j.at("da_avvisare").at(1).at("persona").is_null() && j.at("da_avvisare").at(1).at("nome").is_null());
    NON_C_E(j.dump(), "P-X");
    EXPECT_EQ(k.at("da_avvisare").at(1).at("persona"), "P-X");
    // Un turno scoperto.
    PacchettoInMemoria assente = mattina();
    cambia(assente, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-X"}, {"tipo", "PERMESSO"}, {"dal", kG}, {"al", kG}}); });
    C_E(passo(assente, "interrompi-corse", con_i_nomi(f), confermata(), "2027-02-01").uscita, "nessuno: il turno T-PROVA e' scoperto, il 2027-02-03.");
}

// La corsa che torna: per prima cosa, con l'ora, e quello che dice il foglio gia' stampato. Mai tagliato.
TEST(Ristampa, LaCorsaCheTorna) {
    const auto torna = [](const Righe& scelte, const char* corse_ = "CL-000001") {
        const PacchettoInMemoria m = ferma_corse(mattina(), corse_, kG, kG1, scelte).m;
        return rimetti(m, corse_, kG).uscita;
    };
    const std::string solito = torna({});
    EXPECT_EQ(solito.rfind("LA CORSA TORNA: la corsa C-CL-000001 delle 06:03 si fa di nuovo, dal 2027-02-03 al 2027-02-04 (2 giornate).\n", 0), 0u) << solito;
    C_E(solito, "  turno T-PROVA: l'autista ha un foglio che dice NON SI FA.\n");
    C_E(torna({"orario autista: dopo"}), "  turno T-PROVA: l'autista ha un foglio che dice di cominciare alle 07:00 invece delle 05:40.\n");
    C_E(torna({"orario autista: dopo"}, "CL-000002"), "  turno T-PROVA: l'autista ha un foglio che dice di finire alle 06:42 invece delle 08:04.\n");
    C_E(torna({"senza corse: non viene"}, "CL-000003"), "  turno T-SOLO: l'autista ha un foglio che dice di non presentarsi.\n");
    // Prima l'allarme, poi le corse tornate; e tutti i giorni, anche se sono tanti.
    const std::string lunga = rimetti(ferma_corse(mattina(), "CL-000001", kG).m, "CL-000001", kG).uscita;
    C_E(lunga, "si fa di nuovo, dal 2027-02-03 al 2027-06-10 (");
    NON_C_E(lunga.substr(0, lunga.find("DA RISTAMPARE")), "e altri");
    const JsonDati j = JsonDati::parse(passo(ferma_corse(mattina(), "CL-000001", kG, kG).m, "togli-interruzione", json(corse("CL-000001", kG)), {}, "2027-02-01").uscita);
    EXPECT_EQ(j.at("torna").at(0).at("elemento"), "C-CL-000001");
    EXPECT_EQ(j.at("torna").at(0).at("ora"), "06:03");
    EXPECT_EQ(j.at("torna").at(0).at("giornate").at("quante"), 1);
    // I giorni prima di --data non si dicono: quel foglio e' gia' passato.
    NON_C_E(passo(ferma_corse(mattina(), "CL-000001", kG, kG).m, "togli-interruzione", corse("CL-000001", kG), {}, kG1).uscita, "LA CORSA TORNA");
}

// Gli altri comandi delle linee (D7): un orario corretto, una data aggiunta, una deviazione nel turno; e i preavvisi.
TEST(Ristampa, GliAltriComandi) {
    const JsonDati orario = linee_json(mattina(), "correggi-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; }, {"orario: F-STAZIONE 06:01"}, "2027-06-09");
    EXPECT_EQ(fogli(orario), "T-ASSISTE 2027-06-09/2027-06-10; T-PROVA 2027-06-09/2027-06-10");
    // Anche se cambiano solo i km o una fermata in mezzo: le ore di partenza e di arrivo sono le stesse, il foglio no.
    EXPECT_EQ(fogli(linee_json(mattina(), "correggi-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.versione = 1; }, {"km: F-PRADELLO pieni 14"}, "2027-06-10")), "T-ASSISTE 2027-06-10; T-PROVA 2027-06-10");
    const JsonDati data = linee_json(mattina(), "aggiungi-date-corsa", [](auto& p) { p.corsa = "CL-000003"; p.date = "2027-02-06"; }, {"motivo: Fiera"});   // un sabato: il turno T-SOLO quel giorno non c'era
    EXPECT_EQ(fogli(data), "T-SOLO 2027-02-06");
    const JsonDati p = JsonDati::parse(passo_preavviso(mattina(), "nuovo-preavviso", json(prende("corse", "CL-000001", kG, kG)), {"motivo: Neve"}).uscita);
    EXPECT_EQ(fogli(p), "T-ASSISTE 2027-02-03; T-PROVA 2027-02-03");
    // Su una corsa gia' annullata il foglio non cambia: dice NON SI FA.
    EXPECT_EQ(fogli(JsonDati::parse(passo_preavviso(ferma_corse(mattina(), "CL-000001", kG, kG).m, "nuovo-preavviso", json(prende("corse", "CL-000001", kG, kG)), {"motivo: Neve"}).uscita)), "");
}

// I comandi dei turni: nuovo, cambiato, chiuso (il foglio va tolto), tolto.
TEST(Ristampa, ITurni) {
    const auto turno_json_ = [](const std::string& comando, const std::string& opzioni, const Righe& r) { return uscita_json(mattina(), comando, riga(opzioni), r, "2027-06-09"); };
    EXPECT_EQ(fogli(turno_json_("correggi-turno", "--turno T-SOLO --versione 1", {"mezzo: ALFA-11"})), "T-SOLO 2027-06-09/2027-06-10");
    EXPECT_EQ(fogli(turno_json_("fine-turno", "--turno T-SOLO --dal 2027-06-10", {})), "T-SOLO 2027-06-10 via");
    EXPECT_EQ(fogli(turno_json_("nuovo-turno", "--turno T-NUOVO --azienda ALFA --ruolo autista --dal 2027-06-10 --al 2027-06-10",
                                {"calendario: CAL-FERIALI", "mezzo: ALFA-11", "inizio: F-STAZIONE", "fine: F-STAZIONE", "attivita: PULIZIA / F-STAZIONE / 04:00-04:10"})),
              "T-NUOVO 2027-06-10");
    // Il mezzo dell'autista cambia: cambia anche il foglio dell'assistente, che dice su quale mezzo sale.
    EXPECT_EQ(fogli(turno_json_("correggi-turno", "--turno T-PROVA --versione 1", {"mezzo: ALFA-11"})), "T-ASSISTE 2027-06-09/2027-06-10; T-PROVA 2027-06-09/2027-06-10");
    C_E(passo_turno(mattina(), "fine-turno", riga("--turno T-SOLO --dal 2027-06-10"), {}, "2027-06-09").uscita, "  - turno T-SOLO, il 2027-06-10: in quei giorni il turno non c'e' piu', il foglio va tolto.\n");
}

// Il testo taglia i periodi e lo dice; il JSON ha tutto.
TEST(Ristampa, IlTestoTagliaEDiceQuanti) {
    const PacchettoInMemoria m = nel_turno(mattina(), "T-SOLO", [](JsonDati& t) { versione(t, 1)["calendario"] = "CAL-FERIALI"; });
    const auto f = [](auto& p) { p.corsa = "CL-000003"; p.date = "2027-02-06;2027-02-13;2027-02-20;2027-02-27;2027-03-06;2027-03-13;2027-03-20"; };
    // Sette sabati: tra uno e l'altro il turno c'e' (gli altri giorni) e non cambia.
    const std::string u = passo(m, "aggiungi-date-corsa", f, {"motivo: Fiera"}, "2027-02-01").uscita;
    C_E(u, "e altri 2 periodi, in tutto 7 giornate fino al 2027-03-20 (tutti con --formato json)");
    EXPECT_EQ(linee_json(m, "aggiungi-date-corsa", f, {"motivo: Fiera"}).at("da_ristampare").at(0).at("giornate").at("periodi").size(), 7u);
}

// Conta quello che si legge sul foglio, non la scelta scritta (M3): in un turno senza corse vere "dopo" e "solito" fanno lo stesso foglio; dove c'e' una corsa vera no. E se la riga e' tolta
// dall'elenco, il foglio cambia.
TEST(Ristampa, UnaSceltaCheNonSiVede) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001;CL-000003", kG, kG, {"orario autista: dopo"}).m;
    const auto correggi = [&](const char* corsa, const char* riga_) { return passo(m, "correggi-interruzione", corse(corsa, kG), {riga_}, "2027-02-01").uscita; };
    C_E(correggi("CL-000003", "orario autista: solito"), "DA RISTAMPARE: niente.");
    const std::string con_una_vera = correggi("CL-000001", "orario autista: solito");
    C_E(con_una_vera, "  - turno T-PROVA, il 2027-02-03.");
    NON_C_E(con_una_vera, "  - turno T-ASSISTE");   // ha solo quella corsa: l'orario era gia' il solito
    C_E(correggi("CL-000003", "come si vede: tolta"), "  - turno T-SOLO, il 2027-02-03.");
    C_E(correggi("CL-000003", "senza corse: non viene"), "  - turno T-SOLO, il 2027-02-03.");
    C_E(correggi("CL-000003", "motivo: Sciopero"), "  - turno T-SOLO, il 2027-02-03.");
    NON_C_E(correggi("CL-000003", "decisa da: azienda"), "  - turno T-SOLO");   // sul foglio non c'e'
}
