// K-Zero - prove della conferma (K-048, punto 2): per annullare serve sempre, scritta; per ogni giorno annullato in piu' una nuova; per ridare giorni mai. E linee.json versione 3.
// Dati inventati (annullate_prove.hpp).
#include "annullate_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;

namespace {

const char* kOggi = "2027-02-01";
std::string no(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const Righe& r) { return errore(m, comando, f, r, kOggi); }
JsonDati interruzione_scritta(const PacchettoInMemoria& m, const char* corsa = "CL-000001") { return corsa_json(m, corsa).at("interruzioni").at(0); }
Cambia periodo(const char* corsa, const char* dal, const char* al = "", bool riapri = false) {
    return [=](auto& p) {
        corse(corsa, dal, al)(p);
        p.riapri = riapri;
    };
}
const Righe kConfermaNuova = {"confermata da: telefonata del committente", "confermata il: 2027-02-01 18:00"};

}  // namespace

// Senza una delle due righe non si annulla niente, e il rifiuto propone il preavviso pronto; una conferma dopo la data del comando non vale.
TEST(Conferma, SenzaNonSiAnnulla) {
    const auto f = corse("CL-000001", kG, kG, "committente");
    for (const Righe& r : std::vector<Righe>{{"motivo: Neve"}, {"motivo: Neve", "confermata da: mail del committente"}, {"motivo: Neve", "confermata il: 2027-02-01 08:00"}}) {
        const std::string e = no(mattina(), "interrompi-corse", f, r);
        C_E(e, "K-ERR-076");
        C_E(e, "per annullare una corsa serve la conferma scritta");
        C_E(e, "Senza conferma la corsa si fa. Se potrebbe non farsi: kzero nuovo-preavviso --corse \"CL-000001\" --dal 2027-02-03 --al 2027-02-03, con \"motivo: ...\"");
    }
    C_E(no(mattina(), "interrompi-corse", f, {"motivo: Neve", "confermata da: mail", "confermata il: 2027-02-02 08:00"}), "la conferma e' del 2027-02-02, dopo la data del comando (2027-02-01)");
    EXPECT_EQ(no(mattina(), "interrompi-corse", f, confermata()), "");
    for (const char* male : {"2027-02-01", "2027-02-01 24:00", "2027-02-01 8", "ieri 08:00", "2027-02-30 08:00"})
        C_E(no(mattina(), "interrompi-corse", f, {"motivo: Neve", "confermata da: mail", std::string("confermata il: ") + male}), "K-ERR-050") << male;
    C_E(no(mattina(), "interrompi-corse", f, {"motivo: Neve", "confermata da:", "confermata il: 2027-02-01 08:00"}), "K-ERR-050");
    // Nel registro, dentro l'interruzione, con la decisione e il riferimento di sempre.
    const JsonDati i = interruzione_scritta(ferma_corse(mattina(), "CL-000001", kG, kG).m);
    EXPECT_EQ(i.at("conferma"), JsonDati::parse(R"({"da":"mail del committente","data":"2027-02-01","ora":"17:40"})"));
    EXPECT_EQ(i.at("decisa_da"), "committente");
    EXPECT_EQ(documento(ferma_corse(mattina(), "CL-000001", kG, kG).m, "linee.json").at("schema_versione"), 3);
}

// Ogni giorno annullato in piu' vuole una conferma nuova (un "al" piu' lontano, un "dal" prima, "aperta", --riapri); quella di prima resta tra le correzioni.
TEST(Conferma, AllungareNeVuoleUnaNuova) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001", kG, kG1).m;
    for (const char* riga : {"al: 2027-02-05", "dal: 2027-02-02", "al: aperta"}) {
        const std::string e = no(m, "correggi-interruzione", periodo("CL-000001", kG), {riga});
        C_E(e, "per annullare altri giorni serve la conferma scritta") << riga;
        Righe con = {riga};
        con.insert(con.end(), kConfermaNuova.begin(), kConfermaNuova.end());
        const JsonDati i = interruzione_scritta(passo(m, "correggi-interruzione", periodo("CL-000001", kG), con, kOggi).m);
        EXPECT_EQ(i.at("conferma").at("da"), "telefonata del committente") << riga;
        EXPECT_EQ(i.at("correzioni").back().at("conferma_di_prima").at("da"), "mail del committente") << riga;
    }
    // Spostata: finisce prima, ma comincia prima anche lei.
    C_E(no(m, "correggi-interruzione", periodo("CL-000001", kG), {"dal: 2027-02-02", "al: 2027-02-03"}), "serve la conferma scritta");
    C_E(no(m, "chiudi-interruzione", periodo("CL-000001", kG, "", true), {}), "per riaprirla, cioe' annullare altri giorni, serve la conferma scritta");
    const JsonDati r = interruzione_scritta(passo(m, "chiudi-interruzione", periodo("CL-000001", kG, "", true), kConfermaNuova, kOggi).m);
    EXPECT_FALSE(r.contains("al"));
    EXPECT_EQ(r.at("conferma").at("ora"), "18:00");
    EXPECT_EQ(r.at("correzioni").back().at("conferma_di_prima").at("ora"), "17:40");
    C_E(no(m, "correggi-interruzione", periodo("CL-000001", kG), {"al: 2027-02-05", "confermata da: x", "confermata il: 2027-02-02 08:00"}), "dopo la data del comando");
}

// Ridare giorni alla corsa non chiede niente: accorciare, chiudere, togliere. Anche cambiare il motivo o le scelte.
TEST(Conferma, RidareGiorniNonLaChiede) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001", kG, kG2).m, aperta = ferma_corse(mattina(), "CL-000001", kG).m;
    EXPECT_EQ(no(m, "correggi-interruzione", periodo("CL-000001", kG), {"al: 2027-02-04"}), "");
    EXPECT_EQ(no(m, "correggi-interruzione", periodo("CL-000001", kG), {"dal: 2027-02-04"}), "");
    EXPECT_EQ(no(m, "correggi-interruzione", periodo("CL-000001", kG), {"motivo: Frana", "come si vede: tolta", "decisa da: azienda"}), "");
    EXPECT_EQ(no(aperta, "chiudi-interruzione", periodo("CL-000001", kG, kG2), {}), "");
    EXPECT_EQ(no(aperta, "togli-interruzione", periodo("CL-000001", kG), {}), "");
    const JsonDati i = interruzione_scritta(passo(m, "correggi-interruzione", periodo("CL-000001", kG), {"al: 2027-02-04"}, kOggi).m);
    EXPECT_EQ(i.at("conferma").at("da"), "mail del committente");   // resta la sua
    EXPECT_FALSE(i.at("correzioni").back().contains("conferma_di_prima"));
}

// La conferma si corregge anche da sola; il motivo e chi ha confermato passano dall'avviso sui nomi liberi (K-018).
TEST(Conferma, DaSolaEINomi) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    const Passo p = passo(m, "correggi-interruzione", periodo("CL-000001", kG), kConfermaNuova, kOggi);
    C_E(p.uscita, "Cosa cambia: conferma.");
    EXPECT_EQ(interruzione_scritta(p.m).at("conferma").at("da"), "telefonata del committente");
    const std::string nome = documento(mattina(), "persone.json").at("persone").at(0).at("nome").get<std::string>();
    const auto liberi = [](const Controllo& c) {
        return std::count_if(c.messaggi.begin(), c.messaggi.end(), [](const std::string& x) { return x.rfind("K-CTR-136", 0) == 0 || x.rfind("K-CTR-137", 0) == 0 || x.rfind("K-CTR-138", 0) == 0; });
    };
    const PacchettoInMemoria con_nome = passo(m, "correggi-interruzione", periodo("CL-000001", kG), {"confermata da: mail di " + nome, "confermata il: 2027-02-01 18:00"}, kOggi).m;
    EXPECT_GT(liberi(controlla(con_nome)), liberi(controlla(m)));
}

// Le versioni 1 e 2 si leggono ancora; un'interruzione senza conferma vale, con l'avviso K-CTR-258 e il comando per scriverla; il primo comando scrive la 3.
TEST(Conferma, LeVersioniDiPrima) {
    PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001", kG, kG1).m;
    cambia(m, "linee.json", [](JsonDati& d) {
        d["schema_versione"] = 2;
        for (JsonDati& c : d["corse"])
            if (c.contains("interruzioni")) c["interruzioni"][0].erase("conferma");
    });
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << problemi(c);
    EXPECT_EQ(c.quanti("K-CTR-258"), 1) << problemi(c);
    C_E(problemi(c), "Corsa di linea CL-000001 (Delle 6.03): l'interruzione che comincia il 2027-02-03 (Neve) non dice chi l'ha confermata.");
    C_E(problemi(c), "kzero correggi-interruzione --corse CL-000001 --dal 2027-02-03, con le righe");
    C_E(elenco(m), "SENZA CONFERMA scritta: chi la fa si presenta comunque");
    const PacchettoInMemoria scritta = passo(m, "correggi-interruzione", periodo("CL-000001", kG), kConfermaNuova, kOggi).m;
    EXPECT_EQ(documento(scritta, "linee.json").at("schema_versione"), 3);
    EXPECT_EQ(controlla(scritta).quanti("K-CTR-258"), 0);
    C_E(elenco(scritta), "confermata da: telefonata del committente, il 2027-02-01 alle 18:00");
    PacchettoInMemoria uno = mattina();
    cambia(uno, "linee.json", [](JsonDati& d) { d["schema_versione"] = 1; });
    EXPECT_EQ(controlla(uno).errori_nei_dati, 0) << problemi(controlla(uno));
    // I campi della versione 3 in un file alla 2 li ferma lo schema.
    PacchettoInMemoria male = ferma_corse(mattina(), "CL-000001", kG, kG1).m;
    cambia(male, "linee.json", [](JsonDati& d) { d["schema_versione"] = 2; });
    EXPECT_FALSE(kzero::api::leggi_pacchetto(male).forma_valida());
}

// Un gruppo: la stessa conferma per tutte; con conferme diverse correggi-interruzione le vuole una alla volta, chi rida' giorni no.
TEST(Conferma, UnGruppo) {
    PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001;CL-000002", kG, kG2).m;
    EXPECT_EQ(interruzione_scritta(m, "CL-000002").at("conferma"), interruzione_scritta(m).at("conferma"));
    m = passo(m, "correggi-interruzione", periodo("CL-000002", kG), kConfermaNuova, kOggi).m;
    C_E(no(m, "correggi-interruzione", periodo("CL-000001;CL-000002", kG), {"motivo: Frana"}), "non sono tutte uguali");
    EXPECT_EQ(no(m, "togli-interruzione", periodo("CL-000001;CL-000002", kG), {}), "");
}

// kzero linee in JSON: la conferma e le scelte, solo quando ci sono.
TEST(Conferma, NelJsonDelleLinee) {
    const auto corsa_del_json = [](const PacchettoInMemoria& m) {
        const JsonDati j = JsonDati::parse(elenco(m, {}, true));
        EXPECT_EQ(j.at("schema_versione"), 3);
        return j.dump();
    };
    const std::string con = corsa_del_json(ferma_corse(mattina(), "CL-000001", kG, kG, {"orario autista: dopo"}).m), senza = corsa_del_json(mattina());
    C_E(con, R"("conferma":{"da":"mail del committente","data":"2027-02-01","ora":"17:40"})");
    C_E(con, R"("orario_autista":"dopo")");
    NON_C_E(con, "come_si_vede");
    NON_C_E(senza, "conferma");
}
