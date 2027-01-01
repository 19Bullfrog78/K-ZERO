// K-Zero - prove dei preavvisi (K-048, punto 3): delle corse che potrebbero non farsi. Non cambiano niente, si vedono, e nessuno si perde in silenzio. Dati inventati.
#include "annullate_prove.hpp"
#include "preavvisi.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;

namespace {

std::string no(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const Righe& r = {}) {
    return errore([&] { passo_preavviso(m, comando, f, r); });
}
// La giornata in JSON senza i campi dei preavvisi: quello che resta deve essere identico a prima.
JsonDati senza_preavvisi(JsonDati j) {
    if (j.is_object()) {
        j.erase("preavvisi");
        for (auto& [k, v] : j.items()) v = senza_preavvisi(v);
    } else if (j.is_array()) {
        for (JsonDati& x : j) x = senza_preavvisi(x);
    }
    return j;
}
std::string corse_prese(const Passo& p) {
    std::string t;
    for (const TripNotice& n : lettura(p.m).pacchetto.notices.notices) {
        const Lettura l = lettura(p.m);
        const Index idx(l.pacchetto);
        for (const Trip* c : TripNotices(l.pacchetto, idx).trips_of(n)) t += c->code + " ";
    }
    return t;
}

}  // namespace

// Accanto alla corsa e in testa al turno, per ogni ruolo; "presentarsi comunque". E non cambia nessun numero: ne' ore, ne' km, ne' orari, ne' controlli.
TEST(Preavvisi, SiVedeENonCambiaNiente) {
    const PacchettoInMemoria& prima = mattina();
    const Passo p = preavviso(prima, "CL-000001", kG, kG1);
    const std::string t = giornata_testo(p.m, kG, "T-PROVA");
    C_E(t, "\n   POTREBBE NON FARSI: corsa delle 06:03 (C-CL-000001). Motivo: Domani neve. Presentarsi comunque.\n");
    C_E(t, "corsa C-CL-000001 \"Delle 6.03\"; POTREBBE NON FARSI (Domani neve): presentarsi comunque");
    NON_C_E(t, "NON SI FA");
    C_E(giornata_testo(p.m, kG, "T-ASSISTE"), "POTREBBE NON FARSI");
    NON_C_E(giornata_testo(p.m, kG2, "T-PROVA"), "POTREBBE");
    for (const char* d : {kG, kG1, kG2})
        EXPECT_EQ(senza_preavvisi(JsonDati::parse(giornata(p.m, d, true).uscita)), senza_preavvisi(JsonDati::parse(giornata(prima, d, true).uscita))) << d;
    const auto ore = [](auto& q) { q.persona = "P-X"; q.dal = giorno(kG); q.al = giorno(kG2); };
    EXPECT_EQ(leggi(p.m, "ore", ore, true).uscita, leggi(prima, "ore", ore, true).uscita);
    EXPECT_EQ(controlla(p.m).testo(), controlla(prima).testo());
    // kzero turni, con e senza --data.
    C_E(elenco_turni(p.m, [](auto& q) { q.turno = "T-PROVA"; }).uscita, "POTREBBE NON FARSI (Domani neve): presentarsi comunque, 2 giornate (dal 2027-02-03 al 2027-02-04)");
    C_E(elenco_turni(p.m, [](auto& q) { q.turno = "T-PROVA"; q.data = giorno(kG); }).uscita, "    POTREBBE NON FARSI: corsa delle 06:03 (C-CL-000001). Motivo: Domani neve. Presentarsi comunque.");
}

// Annullata: vale NON SI FA; tolta l'interruzione, il preavviso torna.
TEST(Preavvisi, NonSiFaVince) {
    const PacchettoInMemoria p = preavviso(mattina(), "CL-000001", kG, kG).m, ferma = ferma_corse(p, "CL-000001", kG, kG).m;
    const std::string t = giornata_testo(ferma, kG, "T-PROVA");
    C_E(t, "NON SI FA");
    NON_C_E(t, "POTREBBE");
    NON_C_E(giornata(ferma, kG, true).uscita, "preavvisi");
    NON_C_E(elenco_turni(ferma, [](auto& q) { q.turno = "T-PROVA"; q.data = giorno(kG); }).uscita, "POTREBBE");
    EXPECT_EQ(giornata(rimetti(ferma, "CL-000001", kG).m, kG, true).uscita, giornata(p, kG, true).uscita);
}

// Una corsa con un preavviso e' vera: "non viene" non vale (l'autista si presenta).
TEST(Preavvisi, ChiHaUnPreavvisoSiPresenta) {
    const PacchettoInMemoria base = preavviso(azienda(mattina(), {{"senza_corse", "non_viene"}, {"orario_autista", "dopo"}}), "CL-000002", kG, kG).m;
    const PacchettoInMemoria m = ferma_corse(base, "CL-000001", kG, kG).m;
    const JsonDati x = nella_giornata(m, kG, "T-PROVA");
    EXPECT_EQ(x.at("inizio"), "07:00");
    EXPECT_TRUE(x.at("annullate").at("senza_corse").is_null());
    EXPECT_EQ(nella_giornata(preavviso(base, "CL-000003", kG, kG).m, kG, "T-SOLO").at("inizio"), "09:00");
}

// Segue le versioni e le deviazioni scritte dopo (codice CL), e le corse nuove di una linea, di un lotto, di un'azienda.
TEST(Preavvisi, SegueQuelloCheSiScriveDopo) {
    PacchettoInMemoria m = preavviso(mattina(), "CL-000001", kG, kG2).m;
    m = passo(m, "nuova-deviazione", dev(kG1, kG1), {"motivo: Lavori", "orario: F-STAZIONE 06:01"}).m;
    m = passo(m, "cambia-corsa-linea", [](auto& p) { p.corsa = "CL-000001"; p.dal = giorno(kG2); }, {"orario: F-STAZIONE 06:02"}).m;
    const Lettura l = lettura(m);
    const Index idx(l.pacchetto);
    const TripNotices n(l.pacchetto, idx);
    for (const auto& [corsa, d] : std::vector<std::pair<const char*, const char*>>{{"C-CL-000001", kG}, {"C-CL-000001-D1", kG1}, {"C-CL-000001-V2", kG2}}) EXPECT_EQ(n.on(corsa, giorno(d)).size(), 1u) << corsa;
    // La linea: una corsa di linea scritta dopo.
    PacchettoInMemoria linea_ = passo_preavviso(mattina(), "nuovo-preavviso", prende("linee", "LN-000001", kG, kG), {"motivo: Neve"}).m;
    linea_ = passo(linea_, "nuova-corsa-linea", {}, {"corsa: Un'altra", "linea: LN-000001", "dal: 2027-01-01", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: mercoledi", "fermata: 11:00 / F-STAZIONE",
                                                     "fermata: 11:20 / F-PRADELLO / km 13"}, "2027-02-01").m;
    const Lettura ll = lettura(linea_);
    const Index il(ll.pacchetto);
    EXPECT_EQ(TripNotices(ll.pacchetto, il).on("C-CL-000005", giorno(kG)).size(), 1u);
}

// Tutte le corse: di linea, di scuola, di un lotto, di un'azienda ("domani neve"). L'uscita dice quali e in quanti giorni.
TEST(Preavvisi, LeQuattroScelte) {
    const Passo a = passo_preavviso(mattina(), "nuovo-preavviso", prende("azienda", "ALFA", kG, kG), {"motivo: Domani neve"});
    C_E(a.uscita, "Preavviso 1 scritto, il 2027-02-03, tutte le corse dell'azienda ALFA. Motivo: Domani neve.");
    C_E(a.uscita, "  - C-AM-1 delle 06:55");
    C_E(a.uscita, "  - C-CL-000001 delle 06:03 (Delle 6.03): il 2027-02-03");
    C_E(giornata_testo(a.m, kG, "T-SCUOLA-1"), "POTREBBE NON FARSI");
    NON_C_E(a.uscita, "BETA");
    const Passo s = preavviso(mattina(), "C-AM-1;CL-000004", kG, kG2);
    EXPECT_EQ(corse_prese(s), "C-AM-1 C-CL-000004 ");
    C_E(s.uscita, "corse C-AM-1, CL-000004");
    C_E(s.uscita, "dal 2027-02-03 al 2027-02-05 (3 giornate)");
    const std::string lotto = documento(mattina(), "gruppi_servizi.json").at("gruppi_servizi").at(0).at("codice").get<std::string>();
    const Passo l = passo_preavviso(mattina(), "nuovo-preavviso", prende("lotto", lotto, "2026-10-01", "2026-10-31"), {"motivo: Sciopero"});
    EXPECT_NE(corse_prese(l), "");
    const JsonDati j = JsonDati::parse(passo_preavviso(mattina(), "nuovo-preavviso", json(prende("corse", "CL-000001", kG, kG)), {"motivo: Neve"}).uscita);
    EXPECT_EQ(j.at("schema"), "preavviso");
    EXPECT_EQ(j.at("preavvisi").at(0).at("prende").at(0).at("corsa"), "C-CL-000001");
    EXPECT_EQ(j.at("preavvisi").at(0).at("lotto"), nullptr);
}

// Una corsa di linea si indica con CL, una fatta da una scheda con la scheda: con il codice della corsa il preavviso si perderebbe alla prima versione nuova.
TEST(Preavvisi, IlCodiceGiusto) {
    const std::string e = no(mattina(), "nuovo-preavviso", prende("corse", "C-CL-000001;C-CL-000002", kG, kG), {"motivo: Neve"});
    C_E(e, "K-ERR-081");
    C_E(e, "C-CL-000001 e' fatta dalla corsa di linea CL-000001, e il suo codice cambia a ogni versione: usare --corse CL-000001");
    C_E(e, "usare --corse CL-000002");
    C_E(no(mattina(), "nuovo-preavviso", prende("corse", "C-NESSUNA", kG, kG), {"motivo: Neve"}), "la corsa C-NESSUNA non c'e'");
    // Una scheda in memoria: due versioni, due corse; il preavviso sulla scheda le segue tutte e due.
    Lettura l = lettura(mattina());
    ServiceCard s;
    s.code = "SCH-1";
    s.id = "1";
    CardVersion v;
    v.trip = "C-AM-1";
    s.versions = {v, v};
    s.versions[1].number = 2;
    s.versions[1].trip = "C-AM-2";
    l.pacchetto.service_cards.push_back(s);
    TripNotice n;
    n.number = 1;
    n.trips = {Ref{"SCH-1", {}}};
    n.valid = {giorno(kG), giorno(kG)};
    l.pacchetto.notices.notices.push_back(n);
    l.pacchetto.notices.last = 1;
    const Index idx(l.pacchetto);
    const TripNotices t(l.pacchetto, idx);
    EXPECT_EQ(t.on("C-AM-1", giorno(kG)).size() + t.on("C-AM-2", giorno(kG)).size(), 2u);
    EXPECT_EQ(trip_owner(l.pacchetto, "C-AM-2"), "SCH-1");
    EXPECT_EQ(trip_owner(l.pacchetto, "C-AM-3"), "");
    // Scritta a mano con il codice della corsa: K-CTR-010.
    std::vector<Problem> pr;
    check_notices(l.pacchetto, idx, pr);
    EXPECT_EQ(pr.size(), 0u);
    l.pacchetto.notices.notices[0].trips = {Ref{"C-AM-2", {}}};
    check_notices(l.pacchetto, idx, pr);
    ASSERT_EQ(pr.size(), 1u);
    EXPECT_EQ(pr[0].check, Check::UnknownReference);
}

// I rifiuti: senza motivo, al prima di dal, nessuna corsa in quei giorni, nessuna o due scelte.
TEST(Preavvisi, Rifiuti) {
    C_E(no(mattina(), "nuovo-preavviso", prende("corse", "CL-000001", kG, kG)), "serve anche \"motivo: ...\"");
    C_E(no(mattina(), "nuovo-preavviso", prende("corse", "CL-000001", kG1, kG), {"motivo: Neve"}), "prima di cominciare");
    C_E(no(mattina(), "nuovo-preavviso", prende("corse", "CL-000001", "2027-02-06", "2027-02-07"), {"motivo: Neve"}), "non gira nessuna di queste corse");
    C_E(no(mattina(), "nuovo-preavviso", [](auto& p) { p.dal = p.al = giorno(kG); }, {"motivo: Neve"}), "Serve uno solo tra --corse");
    C_E(no(mattina(), "nuovo-preavviso", prende("linee", "LN-000099", kG, kG), {"motivo: Neve"}), "la linea LN-000099 non c'e'");
    C_E(no(mattina(), "nuovo-preavviso", prende("lotto", "LOTTO-99", kG, kG), {"motivo: Neve"}), "il lotto LOTTO-99 non c'e'");
    C_E(no(mattina(), "nuovo-preavviso", prende("azienda", "GAMMA", kG, kG), {"motivo: Neve"}), "l'azienda GAMMA non c'e'");
    C_E(no(mattina(), "nuovo-preavviso", prende("corse", "CL-000001", kG, kG), {"motivo: Neve", "tipo: linea"}), "K-ERR-050");
    C_E(no(mattina(), "togli-preavviso", numero("3")), "K-ERR-082: Il preavviso 3 non c'e'");
    C_E(no(mattina(), "correggi-preavviso", numero("1"), {"al: 2027-02-05"}), "K-ERR-082");
    C_E(no(mattina(), "togli-preavviso", numero("tre")), "--numeri e' un elenco di numeri");
}

// Correggere, togliere (anche piu' d'uno), elencare. I numeri non si riusano; ogni correzione resta scritta.
TEST(Preavvisi, CorreggereTogliereElencare) {
    PacchettoInMemoria m = preavviso(preavviso(mattina(), "CL-000001", kG, kG).m, "CL-000002", kG, kG1, "Sciopero").m;
    const Passo c = passo_preavviso(m, "correggi-preavviso", numero("1"), {"al: 2027-02-05", "motivo: Frana"});
    C_E(c.uscita, "Preavviso 1 corretto, dal 2027-02-03 al 2027-02-05, corsa CL-000001. Motivo: Frana.");
    C_E(c.uscita, "Cosa cambia: al, motivo.");
    const JsonDati x = documento(c.m, "preavvisi.json").at("preavvisi").at(0);
    EXPECT_EQ(x.at("correzioni").at(0).at("cosa"), JsonDati({"al", "motivo"}));
    C_E(errore([&] { passo_preavviso(c.m, "correggi-preavviso", numero("1"), {"motivo: Frana"}); }), "nessun valore cambia");
    C_E(elenco_preavvisi(c.m), "Preavviso 2, dal 2027-02-03 al 2027-02-04, corsa CL-000002. Motivo: Sciopero.");
    NON_C_E(elenco_preavvisi(c.m, kG2), "Preavviso 2");
    EXPECT_EQ(JsonDati::parse(elenco_preavvisi(c.m, kG2, true)).at("preavvisi").size(), 1u);
    C_E(giornata_testo(preavviso(c.m, "CL-000001", kG, kG, "Sciopero").m, kG, "T-PROVA"), "POTREBBE NON FARSI: corsa delle 06:03 (C-CL-000001). Motivo: Frana; Sciopero. Presentarsi comunque.");
    const Passo t = passo_preavviso(c.m, "togli-preavviso", numero("1;2"));
    C_E(t.uscita, "Preavvisi tolti: 1, 2.");
    C_E(elenco_preavvisi(t.m), "Nessun preavviso.");
    EXPECT_EQ(documento(t.m, "preavvisi.json").at("tolti").size(), 2u);
    EXPECT_EQ(documento(preavviso(t.m, "CL-000001", kG, kG).m, "preavvisi.json").at("preavvisi").at(0).at("numero"), 3);
    EXPECT_EQ(giornata(t.m, kG, true).uscita, giornata(mattina(), kG, true).uscita);
    // Riletto e riscritto e' identico.
    EXPECT_EQ(documento(passo_preavviso(c.m, "togli-preavviso", numero("2")).m, "preavvisi.json").at("preavvisi").at(0), x);
}

// P9: una corsa, una linea o un lotto nominati da un preavviso non si tolgono: un comando solo, pronto, e poi si puo'.
TEST(Preavvisi, NominataNonSiToglie) {
    PacchettoInMemoria m = nel_turno(mattina(), "T-SOLO", [](JsonDati& t) { versione(t, 1)["elementi"][0]["corsa"] = "C-LIN-533"; });
    m = preavviso(m, "CL-000003", kG, kG).m;
    m = passo_preavviso(m, "nuovo-preavviso", prende("linee", "LN-000003", kG, kG), {"motivo: Neve"}).m;
    const auto linea_ = [](auto& p) { p.linea = "LN-000003"; };
    const auto corsa_ = [](auto& p) { p.corsa = "CL-000003"; };
    C_E(errore(m, "togli-corsa-linea", corsa_), "CL-000003 e' nel preavviso 1 (corse che potrebbero non farsi): prima kzero togli-preavviso --numeri \"1\"");
    C_E(errore(m, "togli-linea", linea_), "CL-000003, LN-000003 sono nei preavvisi 1, 2 (corse che potrebbero non farsi): prima kzero togli-preavviso --numeri \"1;2\"");
    const PacchettoInMemoria tolti = passo_preavviso(m, "togli-preavviso", numero("1;2")).m;
    EXPECT_EQ(errore(tolti, "togli-linea", linea_), "");
}

// Scritti a mano sbagliati: errori; e un pacchetto senza preavvisi.json resta senza.
TEST(Preavvisi, SbagliatiAMano) {
    const PacchettoInMemoria m = preavviso(preavviso(mattina(), "CL-000001", kG, kG).m, "CL-000002", kG, kG).m;
    const auto male = [&](const std::function<void(JsonDati&)>& f) {
        PacchettoInMemoria x = m;
        cambia(x, "preavvisi.json", f);
        return controlla(x);
    };
    EXPECT_EQ(controlla(m).errori_nei_dati, 0) << problemi(controlla(m));
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][0]["corse"] = {"CL-000099"}; }).quanti("K-CTR-010"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][0]["corse"] = {"C-CL-000001"}; }).quanti("K-CTR-010"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][0].erase("corse"); d["preavvisi"][0]["linee"] = {"LN-000099"}; }).quanti("K-CTR-010"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][0].erase("corse"); d["preavvisi"][0]["lotto"] = "LOTTO-99"; }).quanti("K-CTR-010"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][0].erase("corse"); d["preavvisi"][0]["azienda"] = "GAMMA"; }).quanti("K-CTR-010"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][0]["al"] = "2027-02-01"; }).quanti("K-CTR-012"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["preavvisi"][1]["numero"] = 1; }).quanti("K-CTR-009"), 1);
    EXPECT_EQ(male([](JsonDati& d) { d["ultimo_numero"] = 1; }).quanti("K-CTR-009"), 1);
    EXPECT_FALSE(mattina().file.count("preavvisi.json"));
}

// K-017: due servizi che cambiano solo per il tipo danno la stessa uscita, a chi non puo' leggere il tipo; e il preavviso non dice mai tipo ne' servizi.
TEST(Preavvisi, NonDiceIlTipo) {
    PacchettoInMemoria altro = mattina();
    const std::string servizio = [&] {
        JsonDati d = documento(altro, "corse.json");
        return per_codice_json(d["corse"], "C-AM-1").at("servizi").at(0).get<std::string>();
    }();
    std::string tipo;
    cambia(altro, "servizi.json", [&](JsonDati& d) { tipo = per_codice_json(d["servizi"], servizio).at("tipo").get<std::string>(); });
    const std::string a = preavviso(mattina(), "C-AM-1", kG, kG).uscita;
    NON_C_E(a, servizio);
    NON_C_E(a, tipo);
    const std::string g = giornata(preavviso(mattina(), "C-AM-1", kG, kG).m, kG, true, {false, false}).uscita, senza = giornata(mattina(), kG, true, {false, false}).uscita;
    EXPECT_EQ(senza_preavvisi(JsonDati::parse(g)), senza_preavvisi(JsonDati::parse(senza)));
    // La stessa riga, parola per parola, per una corsa di scuola e per una di linea.
    for (const auto& [corsa, quale] : std::vector<std::pair<const char*, const char*>>{{"C-AM-1", "corsa delle 06:55 (C-AM-1)"}, {"CL-000001", "corsa delle 06:03 (C-CL-000001)"}})
        C_E(giornata(preavviso(mattina(), corsa, kG, kG).m, kG, false, {false, false}).uscita, std::string("\n   POTREBBE NON FARSI: ") + quale + ". Motivo: Domani neve. Presentarsi comunque.\n");
}

// Il motivo e il riferimento passano dall'avviso sui nomi liberi (K-018).
TEST(Preavvisi, INomiNelMotivo) {
    const std::string nome = documento(mattina(), "persone.json").at("persone").at(0).at("nome").get<std::string>();
    const auto liberi = [](const PacchettoInMemoria& m) {
        const Controllo c = controlla(m);
        return std::count_if(c.messaggi.begin(), c.messaggi.end(), [](const std::string& x) { return x.rfind("K-CTR-136", 0) == 0 || x.rfind("K-CTR-138", 0) == 0; });
    };
    EXPECT_EQ(liberi(preavviso(mattina(), "CL-000001", kG, kG, "Lo ha detto " + nome).m), liberi(mattina()) + 1);
}
