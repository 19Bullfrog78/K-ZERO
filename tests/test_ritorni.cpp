// K-Zero - prove della corsa annullata che torna (K-048, sezione 3 delle risposte): torna tutto quello che e' libero; un giorno occupato resta fermo, "da riorganizzare", finche' una
// persona non libera il posto. Dati inventati (annullate_prove.hpp).
#include "ritorni_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;
using namespace kzero::prove::ritorni;

// Tre corse che tornano insieme, una occupata un giorno: tutto il resto torna, l'allarme per prima cosa, i passi con i comandi pronti; fatti i passi, la corsa si rimette.
TEST(Ritorni, TornaTuttoTranneIlGiornoOccupato) {
    const PacchettoInMemoria ferme = ferma_corse(mattina(), "CL-000001;CL-000002;CL-000003", kG).m, occupato = occupa(ferme, kG1);
    const Passo p = rimetti(occupato, "CL-000001;CL-000002;CL-000003", kG);
    EXPECT_EQ(p.uscita.rfind(kAttenzione3 + "il 2027-02-04.\n", 0), 0u) << p.uscita;
    C_E(p.uscita, "  Resta ferma, DA RIORGANIZZARE: il mezzo ALFA-09 del turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), il 2027-02-04.\n"
                  "COME FARE, in ordine:\n"
                  "  1. liberare il mezzo ALFA-09 dal turno T-ALTRO: kzero correggi-turno --turno T-ALTRO --versione 1, con \"mezzo: da assegnare\".\n"
                  "  2. oppure dare un altro mezzo al turno T-SOLO, che quel giorno ha solo la corsa CL-000003: kzero cambia-turno --turno T-SOLO --dal 2027-02-04 --al 2027-02-04, con \"mezzo: ...\".\n"
                  "  3. poi rimettere la corsa CL-000003: kzero togli-interruzione --corse CL-000003 --dal 2027-02-04.\n");
    C_E(p.uscita, "Tornano i giorni liberi; quelli occupati restano da riorganizzare (vedi sopra).");
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-04");
    EXPECT_TRUE(giorni_fermi(p.m, "CL-000001").empty() && giorni_fermi(p.m, "CL-000002").empty());
    EXPECT_EQ(giorni_fermi(p.m, "CL-000003"), std::set<std::string>{"2027-02-04"});
    torna_bene(occupato, p, "tre corse");
    // Nel registro: come l'interruzione di prima, con l'allarme.
    const JsonDati i = corsa_json(p.m, "CL-000003").at("interruzioni").at(0);
    EXPECT_EQ(i.at("motivo"), "Neve");
    EXPECT_EQ(i.at("conferma").at("da"), "mail del committente");
    EXPECT_EQ(i.at("da_riorganizzare"), JsonDati::parse(R"({"data":"2027-02-01","riferimento":"mail di prova"})"));
    // Il controllo, la giornata (in testa, anche con un filtro), i turni e le linee lo dicono.
    const Controllo c = controlla(p.m);
    EXPECT_EQ(c.quanti("K-CTR-260"), 1) << problemi(c);
    EXPECT_EQ(c.quanti("K-CTR-259"), 0) << problemi(c);
    for (const char* filtro : {"", "T-PROVA"}) {
        const std::string g = leggi(p.m, "giornata", [&](auto& q) { q.data = giorno(kG1); if (*filtro) q.turno = filtro; }).uscita;
        const std::size_t dove = g.find("DA RIORGANIZZARE: la corsa delle 09:00 (C-CL-000003, Delle 9) si deve fare, nessuno la fa.");
        ASSERT_NE(dove, std::string::npos) << filtro << "\n" << g;
        EXPECT_LT(dove, g.find("\nT-"));
    }
    const std::string t = giornata_testo(p.m, kG1, "T-SOLO");
    C_E(t, "DA RIORGANIZZARE: corsa C-CL-000003");
    NON_C_E(t, "NON SI FA");
    C_E(elenco_turni(p.m, [](auto& q) { q.turno = "T-SOLO"; }).uscita, "DA RIORGANIZZARE: 1 giornata (il 2027-02-04)");
    C_E(elenco(p.m), "DA RIORGANIZZARE dal 2027-02-01 (mail di prova): in quei giorni la corsa si deve fare, e nessuno la fa. Per rimetterla: kzero togli-interruzione --corse CL-000003 --dal 2027-02-04.");
    // Il passo 1, che dice che adesso si puo' rimettere; ma non torna da sola. Poi l'ultimo passo.
    const Passo libera = passo_turno(p.m, "correggi-turno", riga("--turno T-ALTRO --versione 1"), {"mezzo: da assegnare"}, "2027-02-01");
    C_E(libera.uscita, "La corsa CL-000003, che era da riorganizzare, adesso si puo' rimettere il 2027-02-04: kzero togli-interruzione --corse CL-000003 --dal 2027-02-04. Finche' non lo si fa resta ferma, e "
                       "nessuno la fa.");
    EXPECT_EQ(allarmi(libera.m), "CL-000003 2027-02-04/2027-02-04");
    const Passo fine = rimetti(libera.m, "CL-000003", kG1);
    NON_C_E(fine.uscita, "ATTENZIONE");
    C_E(fine.uscita, "  turno T-SOLO: l'autista puo' avere un foglio che dice NON SI FA, quello di quando era annullata.\n");
    EXPECT_EQ(allarmi(fine.m), "");
    EXPECT_TRUE(giorni_fermi(fine.m, "CL-000003").empty());
    EXPECT_EQ(controlla(fine.m).quanti("K-CTR-260"), 0);
    // Il passo 2 al posto del passo 1: la corsa a un altro turno.
    const PacchettoInMemoria tolta = passo_turno(p.m, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-04 --al 2027-02-04"),
                                                 {"togli: C-CL-000003", "aggiungi attivita: RISERVA / F-STAZIONE / 09:00-09:05"}, "2027-02-01").m;
    const PacchettoInMemoria data_ = passo_turno(tolta, "cambia-turno", riga("--turno T-PROVA --dal 2027-02-04 --al 2027-02-04"), {"aggiungi corsa: C-CL-000003", "fine: F-PRADELLO"}, "2027-02-01").m;
    const Passo altra = rimetti(data_, "CL-000003", kG1);
    EXPECT_EQ(allarmi(altra.m), "") << altra.uscita;
    torna_bene(data_, altra, "a un altro turno");
}

// L'anteprima dice le stesse cose; il JSON ha tutto.
TEST(Ritorni, IlJson) {
    const PacchettoInMemoria m = occupa(ferma_corse(mattina(), "CL-000003", kG).m, kG1);
    const JsonDati j = JsonDati::parse(passo(m, "togli-interruzione", json(corse("CL-000003", kG)), {}, "2027-02-01").uscita);
    EXPECT_EQ(j.at("si_deve_fare_e_nessuno_la_fa"), JsonDati::parse(R"([{"corsa":"CL-000003","nome":"Delle 9","giorni":["2027-02-04"],"elementi":[{"elemento":"C-CL-000003","ora":"09:00","giorni":["2027-02-04"]}],
        "da_riorganizzare":{"giorni":["2027-02-04"],"perche":["il mezzo ALFA-09 del turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), il 2027-02-04"]},"tornata_senza_nessuno":null}])")) << j.dump(1);
    EXPECT_EQ(j.at("passi").size(), 3u);
    EXPECT_EQ(j.at("restano_annullate"), JsonDati::array());
    EXPECT_EQ(j.at("interruzioni").back().at("stato"), "da_riorganizzare");
}

// La stessa regola per chiudi-interruzione --al e per correggi-interruzione; un gruppo diverso si chiude senza allungare niente (D8).
TEST(Ritorni, ChiudereECorreggere) {
    const PacchettoInMemoria m = occupa(ferma_corse(mattina(), "CL-000001;CL-000003", kG).m, "2027-02-10");
    const Passo chiusa = passo(m, "chiudi-interruzione", corse("CL-000001;CL-000003", kG, kG2), {}, "2027-02-01");
    EXPECT_EQ(chiusa.uscita.rfind(kAttenzione3 + "il 2027-02-10.\n", 0), 0u) << chiusa.uscita;
    EXPECT_EQ(allarmi(chiusa.m), "CL-000003 2027-02-10/2027-02-10");
    EXPECT_EQ(giorni_fermi(chiusa.m, "CL-000001"), (std::set<std::string>{"2027-02-03", "2027-02-04", "2027-02-05"}));
    EXPECT_EQ(giorni_fermi(chiusa.m, "CL-000003"), (std::set<std::string>{"2027-02-03", "2027-02-04", "2027-02-05", "2027-02-10"}));
    const Passo corretta = passo(m, "correggi-interruzione", corse("CL-000001;CL-000003", kG), {"al: 2027-02-05"}, "2027-02-01");
    EXPECT_EQ(giorni_fermi(corretta.m, "CL-000003"), giorni_fermi(chiusa.m, "CL-000003"));
    EXPECT_EQ(allarmi(corretta.m), allarmi(chiusa.m));
    torna_bene(m, chiusa, "chiusa");
    // D8.
    PacchettoInMemoria diverse = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    diverse = ferma_corse(diverse, "CL-000003", kG).m;
    const Passo d = passo(diverse, "chiudi-interruzione", corse("CL-000001;CL-000003", kG, kG2), {}, "2027-02-01");
    EXPECT_EQ(giorni_fermi(d.m, "CL-000001"), std::set<std::string>{"2027-02-03"});
    EXPECT_EQ(giorni_fermi(d.m, "CL-000003").size(), 3u);
    C_E(d.uscita, "Finivano gia' prima, e restano com'erano: CL-000001 (fino al 2027-02-03).");
}

// Giorni occupati staccati: in mezzo la corsa torna. Nel registro le interruzioni sono due, l'allarme uno solo, con tutti i giorni.
TEST(Ritorni, PiuGiorniOccupati) {
    PacchettoInMemoria m = ferma_corse(mattina(), "CL-000003", kG).m;
    m = occupa(occupa(occupa(m, "2027-02-04", "T-A1"), "2027-02-05", "T-A2"), "2027-02-09", "T-A3");
    const Passo p = rimetti(m, "CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-05; CL-000003 2027-02-09/2027-02-09");
    EXPECT_EQ(giorni_fermi(p.m, "CL-000003"), (std::set<std::string>{"2027-02-04", "2027-02-05", "2027-02-09"}));
    C_E(p.uscita, kAttenzione3 + "dal 2027-02-04 al 2027-02-05 (2 giornate), il 2027-02-09.");
    EXPECT_EQ(p.uscita.find("ATTENZIONE", 5), std::string::npos) << p.uscita;
    C_E(p.uscita, "T-A1");
    C_E(p.uscita, "T-A2");
    torna_bene(m, p, "staccati");
    // Venerdi' e lunedi': in mezzo la corsa non girerebbe, quindi e' un'interruzione sola.
    PacchettoInMemoria v = occupa(occupa(ferma_corse(mattina(), "CL-000003", kG).m, "2027-02-05", "T-A1"), "2027-02-08", "T-A2");
    EXPECT_EQ(allarmi(rimetti(v, "CL-000003", kG).m), "CL-000003 2027-02-05/2027-02-08");
}

// Il posto occupato, o il turno che nessuno fa, per piu' giorni: i passi si dicono una volta sola, con tutti i giorni; fatti come sono scritti, la corsa gira in tutti.
TEST(Ritorni, PiuGiorniUnPassoSolo) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000003", kG).m;
    const PacchettoInMemoria tre_settimane = occupa_a_lungo(ferma, "2027-02-04", "2027-02-24");
    struct Caso {
        const char* quale;
        PacchettoInMemoria m;
        const char* perche;
        std::vector<const char*> comandi;   // nel primo passo
    };
    // Due versioni del turno che occupa.
    const PacchettoInMemoria due_versioni_ = passo_turno(tre_settimane, "cambia-turno", riga("--turno T-ALTRO --dal 2027-02-15 --al 2027-02-24"), {"orario: PULIZIA 09:10 / 09:12-09:42"}, "2027-02-01").m;
    const std::vector<Caso> casi = {
        {"tutti i suoi giorni", tre_settimane, "e' nel turno T-ALTRO (09:10-09:40), dal 2027-02-04 al 2027-02-24 (15 giornate)", {"kzero correggi-turno --turno T-ALTRO --versione 1, con \"mezzo: da assegnare\""}},
        {"due versioni", due_versioni_, "e' nel turno T-ALTRO (09:12-09:42), dal 2027-02-15 al 2027-02-24 (8 giornate)", {"--versione 1, con", "; e kzero correggi-turno --turno T-ALTRO --versione 2, con"}},
    };
    for (const Caso& c : casi) {
        const JsonDati a = uscita_del_ritorno(c.m, "CL-000003");
        ASSERT_EQ(a.at("si_deve_fare_e_nessuno_la_fa").size(), 1u) << c.quale;
        EXPECT_EQ(a.at("si_deve_fare_e_nessuno_la_fa").at(0).at("giorni").size(), 15u) << c.quale;
        const Righe passi = a.at("passi").get<Righe>();
        ASSERT_EQ(passi.size(), 3u) << c.quale << "\n" << a.dump(1);
        const Passo p = rimetti(c.m, "CL-000003", kG);
        C_E(p.uscita, c.perche);
        for (const char* x : c.comandi) C_E(passi[0], x);
        EXPECT_EQ(giorni_fermi(p.m, "CL-000003").size(), 15u) << c.quale;
        // Il primo passo, e poi la corsa si rimette in tutti i giorni.
        const PacchettoInMemoria libero = esegui_passo(p.m, passi[0]);
        const Passo fine = rimetti(libero, "CL-000003", kG1);
        EXPECT_EQ(allarmi(fine.m), "") << c.quale << "\n" << fine.uscita;
        EXPECT_TRUE(giorni_fermi(fine.m, "CL-000003").empty()) << c.quale;
        torna_bene(libero, fine, c.quale);
        // Oppure il secondo: un altro mezzo al suo turno, che ha solo quella corsa, negli stessi giorni.
        C_E(passi[1], "oppure dare un altro mezzo al turno T-SOLO, che in quei giorni ha solo la corsa CL-000003: kzero cambia-turno --turno T-SOLO --dal 2027-02-04 --al 2027-02-24, con \"mezzo: ...\"");
    }
    // Solo una parte dei giorni del turno che occupa (la corsa resta annullata fino al 15): il comando tocca quelli, gli altri no.
    const JsonDati j = JsonDati::parse(passo(tre_settimane, "correggi-interruzione", json(corse("CL-000003", kG)), {"al: 2027-02-15"}, "2027-02-01").uscita);
    ASSERT_EQ(j.at("si_deve_fare_e_nessuno_la_fa").size(), 1u);
    const std::string primo = j.at("passi").at(0).get<std::string>();
    C_E(primo, "kzero cambia-turno --turno T-ALTRO --dal 2027-02-16 --al 2027-02-24, con \"mezzo: da assegnare\"");
    const PacchettoInMemoria una_parte = esegui_passo(passo(tre_settimane, "correggi-interruzione", corse("CL-000003", kG), {"al: 2027-02-15"}, "2027-02-01").m, primo);
    const Passo fine = rimetti(una_parte, "CL-000003", "2027-02-16");
    EXPECT_EQ(allarmi(fine.m), "") << fine.uscita;
    EXPECT_EQ(giorni_fermi(fine.m, "CL-000003").size(), 9u);
    EXPECT_FALSE(nella_giornata(fine.m, "2027-02-15", "T-ALTRO").at("mezzo").is_null());
}

// Tornata, ma per piu' giorni nessuno la fa: il passo li ha tutti, anche se sono staccati.
TEST(Ritorni, ScopertaPerPiuGiorni) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000003", kG).m;
    const auto senza_mezzo = [](const PacchettoInMemoria& m) {
        std::set<std::string> v;
        const Lettura l = lettura(m);
        const Planner piano(l.pacchetto);
        for (Day d = giorno(kG); d <= giorno("2027-03-05"); ++d)
            for (const ShiftDay& sd : piano.day(d))
                if (sd.shift->code == "T-SOLO" && !sd.vehicle) v.insert(text_from_day(d));
        return v;
    };
    // Il mezzo in officina due volte.
    PacchettoInMemoria officina = ferma;
    cambia(officina, "fermi.json", [](JsonDati& d) {
        for (const auto& [dal, al] : {std::pair{"2027-02-08", "2027-02-12"}, std::pair{"2027-02-22", "2027-02-26"}}) d["fermi"].push_back({{"mezzo", "ALFA-09"}, {"tipo", "OFFICINA"}, {"dal", dal}, {"al", al}});
    });
    const Passo p = rimetti(officina, "CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "");
    EXPECT_EQ(senza_mezzo(p.m).size(), 10u);
    const Righe passi = passi_del_ritorno(officina, "CL-000003");
    ASSERT_EQ(passi.size(), 1u) << JsonDati(passi).dump(1);
    const std::string mezzo = passi[0];
    C_E(mezzo, "dare un mezzo al turno T-SOLO: kzero cambia-turno --turno T-SOLO --dal 2027-02-08 --al 2027-02-12, con \"mezzo: ...\"; poi lo stesso con --dal 2027-02-22 --al 2027-02-26; oppure scrivere un'assegnazione "
               "per ogni giorno, dal 2027-02-08 al 2027-02-12 (5 giornate), dal 2027-02-22 al 2027-02-26 (5 giornate), per il turno T-SOLO (assegnazioni.json");
    EXPECT_TRUE(senza_mezzo(esegui_passo(p.m, mezzo, {{"mezzo: ...", "mezzo: ALFA-11"}})).empty());
    // Chi lo fa e' assente, e un giorno c'e' gia' un'assegnazione (il mezzo).
    PacchettoInMemoria assente = ferma;
    cambia(assente, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-Y"}, {"tipo", "FERIE"}, {"dal", "2027-02-04"}, {"al", "2027-02-24"}}); });
    cambia(assente, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].push_back({{"data", "2027-02-10"}, {"turno", "T-SOLO"}, {"mezzo", "ALFA-11"}}); });
    C_E(rimetti(assente, "CL-000003", kG).uscita, "  1. cambiare l'assegnazione del 2027-02-10 e scrivere un'assegnazione per ogni giorno, dal 2027-02-04 al 2027-02-09 (");
    // Tolta dal turno mentre era ferma.
    const PacchettoInMemoria tolta = passo_turno(ferma, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-04 --al 2027-02-24"),
                                                 {"togli: C-CL-000003", "aggiungi attivita: RISERVA / F-STAZIONE / 09:00-09:05"}, "2027-02-01").m;
    C_E(rimetti(tolta, "CL-000003", kG).uscita, "  1. mettere in un turno la corsa CL-000003: kzero cambia-turno --turno ... --dal 2027-02-04 --al 2027-02-24, con \"aggiungi corsa: C-CL-000003\".\n");
}

// L'autista occupato per piu' giorni, e il turno cambiato per piu' giorni mentre la corsa era ferma.
TEST(Ritorni, PiuGiorniLAutistaEIlTurnoCambiato) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000003", kG).m;
    PacchettoInMemoria autista = occupa_a_lungo(ferma, "2027-02-04", "2027-02-12", "ALFA-11");
    cambia(autista, "servizi_fissi.json", [](JsonDati& d) { d["servizi_fissi"].push_back({{"codice", "SF-ALTRO"}, {"turno", "T-ALTRO"}, {"persona", "P-Y"}, {"calendario", "CAL-LV-FER"}}); });
    const JsonDati a = uscita_del_ritorno(autista, "CL-000003");
    EXPECT_EQ(a.at("si_deve_fare_e_nessuno_la_fa").at(0).at("da_riorganizzare").at("perche"), JsonDati({"chi fa il turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), dal 2027-02-04 al 2027-02-12 (7 giornate)"}));
    ASSERT_EQ(a.at("passi").size(), 3u) << a.dump(1);
    EXPECT_EQ(a.at("passi").at(0), "liberare la persona dal turno T-ALTRO: scrivere un'assegnazione per ogni giorno, dal 2027-02-04 al 2027-02-12 (7 giornate), per il turno T-ALTRO (assegnazioni.json: "
                                         "kzero esporta, la modifica, kzero richiudi), con un'altra persona");
    PacchettoInMemoria fatto = rimetti(autista, "CL-000003", kG).m;
    for (const char* d : {"2027-02-04", "2027-02-05", "2027-02-08", "2027-02-09", "2027-02-10", "2027-02-11", "2027-02-12"}) fatto = assegna(fatto, d, "T-ALTRO", "P-Z");
    EXPECT_EQ(allarmi(rimetti(fatto, "CL-000003", kG1).m), "");
    // Il turno cambiato, per una settimana: si toglie la versione. Per piu' settimane: il sabato la pulizia si fa davvero (la corsa no), e resta.
    for (const auto& [dal, al, passo_] : {std::tuple{"2027-02-08", "2027-02-12", "togliere la versione 2 del turno T-SOLO, scritta per quei giorni: kzero togli-turno --turno T-SOLO --versione 2"},
                                          std::tuple{"2027-02-04", "2027-02-12", "togliere l'altra cosa dal turno: kzero cambia-turno --turno T-SOLO --dal 2027-02-04 --al 2027-02-05, con \"togli: PULIZIA 09:05\"; poi "
                                                                                 "lo stesso con --dal 2027-02-08 --al 2027-02-12"}}) {
        const PacchettoInMemoria cambiato = passo_turno(ferma, "cambia-turno", riga(std::string("--turno T-SOLO --dal ") + dal + " --al " + al), {"aggiungi attivita: PULIZIA / F-STAZIONE / 09:05-09:20"}, "2027-02-01").m;
        const Righe b = passi_del_ritorno(cambiato, "CL-000003");
        ASSERT_EQ(b.size(), 3u) << JsonDati(b).dump(1);   // toglierla, oppure dare la corsa a un altro turno; poi rimetterla
        EXPECT_EQ(b[0], passo_);
        const PacchettoInMemoria libero = esegui_passo(rimetti(cambiato, "CL-000003", kG).m, b[0]);
        EXPECT_EQ(allarmi(rimetti(libero, "CL-000003", dal).m), "") << dal;
        if (std::string(dal) == "2027-02-04") {
            C_E(giornata_testo(libero, "2027-02-06", "T-SOLO"), "PULIZIA");
        }
    }
}

// L'autista occupato: il file da cambiare (l'assegnazione), con il turno e le ore giuste.
TEST(Ritorni, LAutistaOccupato) {
    PacchettoInMemoria m = occupa(ferma_corse(mattina(), "CL-000003", kG, kG2).m, kG1, "T-ALTRO", "ALFA-11");
    m = assegna(m, kG1, "T-ALTRO", "P-Y");
    const Passo p = rimetti(m, "CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-04");
    C_E(p.uscita, "chi fa il turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), il 2027-02-04");
    C_E(p.uscita, "1. liberare la persona dal turno T-ALTRO: cambiare l'assegnazione del 2027-02-04 per il turno T-ALTRO (assegnazioni.json: kzero esporta, la modifica, kzero richiudi), con un'altra persona.");
    PacchettoInMemoria fatto = p.m;
    cambia(fatto, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].back()["persona"] = "P-Z"; });
    EXPECT_EQ(allarmi(rimetti(fatto, "CL-000003", kG1).m), "");
}

// g) Il turno cambiato per un giorno solo mentre la corsa era ferma: togliere quella versione, poi torna.
TEST(Ritorni, IlTurnoCambiatoPerUnGiorno) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000003", kG).m;
    const PacchettoInMemoria m = passo_turno(ferma, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-04 --al 2027-02-04"), {"aggiungi attivita: PULIZIA / F-STAZIONE / 09:05-09:20"}, "2027-02-01").m;
    const Passo p = rimetti(m, "CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-04");
    C_E(p.uscita, "1. togliere la versione 2 del turno T-SOLO, scritta per quel giorno: kzero togli-turno --turno T-SOLO --versione 2.");
    const PacchettoInMemoria tolta = passo_turno(p.m, "togli-turno", riga("--turno T-SOLO --versione 2"), {}, "2027-02-01").m;
    const Passo fine = rimetti(tolta, "CL-000003", kG1);
    EXPECT_EQ(allarmi(fine.m), "");
    torna_bene(tolta, fine, "versione tolta");
}

// f) A cavallo della mezzanotte: il giorno trattenuto e' quello della corsa, non quello dell'errore. Una corsa delle 23:50 (fino alle 24:40), il suo mezzo la mattina dopo in un altro turno.
TEST(Ritorni, ACavalloDellaMezzanotte) {
    PacchettoInMemoria m = mattina();
    m = con_cambi(m, [](LineRegister& r) {
        LineTrip& t = corsa_del(r, "CL-000003");
        t.versions[0].stops = {fermata("23:50", "F-STAZIONE"), fermata("24:40", "F-PRADELLO", 13.5)};
    });
    const PacchettoInMemoria ferma = ferma_corse(m, "CL-000003", kG).m;
    const PacchettoInMemoria occupato = turno_nuovo(ferma, "--turno T-NOTTE-DOPO --azienda ALFA --ruolo autista --dal 2027-02-05 --al 2027-02-05",
                                                    {"calendario: CAL-FERIALI", "mezzo: ALFA-09", "inizio: F-PRADELLO", "fine: F-PRADELLO", "attivita: PULIZIA / F-PRADELLO / 00:10-00:30"});
    const Passo p = rimetti(occupato, "CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-04") << p.uscita;
    C_E(p.uscita, "e' nel turno T-NOTTE-DOPO (00:10-00:30), il 2027-02-05");
    C_E(p.uscita, "kzero correggi-turno --turno T-NOTTE-DOPO --versione 1, con \"mezzo: da assegnare\"");
    torna_bene(occupato, p, "mezzanotte");
    const PacchettoInMemoria libero = passo_turno(p.m, "correggi-turno", riga("--turno T-NOTTE-DOPO --versione 1"), {"mezzo: da assegnare"}, "2027-02-01").m;
    EXPECT_EQ(allarmi(rimetti(libero, "CL-000003", kG1).m), "");
}

// f) Un'assegnazione contro un fatto (K-CTR-067, una data sola): trattenuto quel giorno, e gli altri tornano.
TEST(Ritorni, AssegnazioneControUnFatto) {
    PacchettoInMemoria m = assegna(ferma_corse(mattina(), "CL-000003", kG).m, kG1, "T-SOLO", "P-Y");
    cambia(m, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-Y"}, {"tipo", "PERMESSO"}, {"dal", kG1}, {"al", kG1}, {"dalle", "08:00"}, {"alle", "10:00"}}); });
    ASSERT_EQ(controlla(m).errori_nei_dati, 0) << problemi(controlla(m));
    const Passo p = rimetti(m, "CL-000003", kG);
    EXPECT_EQ(giorni_fermi(p.m, "CL-000003"), std::set<std::string>{"2027-02-04"});
    C_E(p.uscita, "nel turno T-SOLO chi lo fa o il suo mezzo non puo' farlo, il 2027-02-04");
    torna_bene(m, p, "assegnazione");
}

// f) Due corse che tornano e si tolgono il posto tra loro: ordine fisso (giorno, ora, codice), la prima torna.
TEST(Ritorni, DueCheSiToglionoIlPosto) {
    PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001;CL-000003", kG, kG).m;
    m = passo_turno(m, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-03 --al 2027-02-03"), {"togli: C-CL-000003", "aggiungi attivita: RISERVA / F-STAZIONE / 12:00-12:10"}, "2027-02-01").m;
    // La stessa corsa (le 06:03) in un altro turno con lo stesso mezzo, e quella delle 09:00 spostata nel registro alla stessa ora.
    m = con_cambi(m, [](LineRegister& r) { corsa_del(r, "CL-000003").versions[0].stops = {fermata("06:10", "F-STAZIONE"), fermata("06:35", "F-PRADELLO", 13.5)}; });
    m = turno_nuovo(m, "--turno T-PRIMA --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03", {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000003"});
    const Passo p = rimetti(m, "CL-000001;CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-03/2027-02-03") << p.uscita;
    torna_bene(m, p, "si tolgono il posto");
}

// h) Libera non vuol dire coperta: la corsa torna, ma se nessuno la fa la prima riga lo dice, con il perche'.
TEST(Ritorni, LiberaNonVuolDireCoperta) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000003", kG, kG1).m;
    // Chi fa il turno e' assente.
    PacchettoInMemoria assente = ferma;
    cambia(assente, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-Y"}, {"tipo", "PERMESSO"}, {"dal", kG1}, {"al", kG1}}); });
    const std::string t = rimetti(assente, "CL-000003", kG).uscita;
    EXPECT_EQ(t.rfind(kAttenzione3 + "il 2027-02-04.\n  E' tornata, ma il turno T-SOLO e' scoperto", 0), 0u) << t;
    NON_C_E(t, "assente");
    C_E(t, "il motivo e' riservato");   // chi lo vede: test_passi.cpp
    // La corsa tolta dal turno mentre era ferma.
    const PacchettoInMemoria tolta = passo_turno(ferma, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-04 --al 2027-02-04"),
                                                 {"togli: C-CL-000003", "aggiungi attivita: RISERVA / F-STAZIONE / 09:00-09:05"}, "2027-02-01").m;
    const Passo p = rimetti(tolta, "CL-000003", kG);
    EXPECT_EQ(p.uscita.rfind(kAttenzione3 + "il 2027-02-04.\n  E' tornata, ma nessun turno la fa.\n", 0), 0u) << p.uscita;
    EXPECT_EQ(allarmi(p.m), "");
    // Il mezzo.
    const PacchettoInMemoria senza_mezzo = passo_turno(ferma, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-04 --al 2027-02-04"), {"mezzo: da assegnare"}, "2027-02-01").m;
    C_E(rimetti(senza_mezzo, "CL-000003", kG).uscita, "E' tornata, ma il turno T-SOLO e' senza mezzo");
    // Un pezzo che nessuno fa, e' un errore nei dati (un pezzo solo): resta ferma. Prima di --data non si dice niente.
    NON_C_E(rimetti(assente, "CL-000003", kG, "2027-02-05").uscita, "ATTENZIONE");
    // Un pacchetto senza turni non dice niente, come K-CTR-080.
    PacchettoInMemoria senza_turni = ferma;
    for (const char* f : {"turni.json", "rotazioni.json", "servizi_fissi.json", "assegnazioni.json"}) senza_turni.file.erase(f);
    NON_C_E(rimetti(senza_turni, "CL-000003", kG).uscita, "ATTENZIONE");
}

// K-CTR-260 parla di quando si e' provato a rimetterla: se il posto e' stato liberato a mano (assegnazioni.json) non dice il falso, e il comando la rimette (M2).
TEST(Ritorni, IlPostoLiberatoAMano) {
    PacchettoInMemoria m = assegna(occupa(ferma_corse(mattina(), "CL-000003", kG, kG2).m, kG1, "T-ALTRO", "ALFA-11"), kG1, "T-ALTRO", "P-Y");
    m = rimetti(m, "CL-000003", kG).m;
    ASSERT_EQ(allarmi(m), "CL-000003 2027-02-04/2027-02-04");
    cambia(m, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].back()["persona"] = "P-Z"; });
    const Controllo c = controlla(m);
    ASSERT_EQ(c.quanti("K-CTR-260"), 1) << problemi(c);
    C_E(problemi(c), "Era annullata (Neve); quando si e' provato a rimetterla, in quei giorni il suo posto era occupato. Per rimetterla: kzero togli-interruzione --corse CL-000003 --dal 2027-02-04. Se adesso il posto "
                     "e' libero il comando la rimette; se no dice i passi.");
    EXPECT_EQ(allarmi(rimetti(m, "CL-000003", kG1).m), "");
}

// h) Ne manca un pezzo: rimetterla darebbe K-CTR-061, quindi quel giorno resta ferma, e il passo dice di mettere il pezzo in un turno. Fatto, si rimette.
TEST(Ritorni, NeMancaUnPezzo) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000004", kG, kG1).m;
    const PacchettoInMemoria senza = passo_turno(ferma, "cambia-turno", riga("--turno T-DUE --dal 2027-02-04 --al 2027-02-04"),
                                                 {"togli: C-CL-000004", "aggiungi attivita: RISERVA / F-CASTELROVO-ALTO / 10:00-10:05"}, "2027-02-01").m;
    const Passo p = rimetti(senza, "CL-000004", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000004 2027-02-04/2027-02-04") << p.uscita;
    C_E(p.uscita, "un pezzo della corsa non e' in nessun turno, il 2027-02-04");
    C_E(p.uscita, "mettere in un turno la corsa CL-000004: kzero cambia-turno --turno ... --dal 2027-02-04 --al 2027-02-04, con \"aggiungi corsa: C-CL-000004 / da F-CASTELROVO-ALTO / a F-PRADELLO\"");
    torna_bene(senza, p, "un pezzo");
    const PacchettoInMemoria fatto = passo_turno(p.m, "togli-turno", riga("--turno T-DUE --versione 2"), {}, "2027-02-01").m;
    EXPECT_EQ(allarmi(rimetti(fatto, "CL-000004", kG1).m), "");
}

// e) Il committente annulla di nuovo: interrompi-corse dice il comando, correggi-interruzione con una conferma nuova toglie l'allarme.
TEST(Ritorni, AnnullataDiNuovo) {
    const PacchettoInMemoria m = rimetti(occupa(ferma_corse(mattina(), "CL-000003", kG).m, kG1), "CL-000003", kG).m;
    ASSERT_EQ(allarmi(m), "CL-000003 2027-02-04/2027-02-04");
    const std::string e = errore(m, "interrompi-corse", corse("CL-000003", kG1, kG1, "committente"), confermata(), "2027-02-02");
    C_E(e, "e' da riorganizzare: si deve fare, e nessuno la fa. Per annullarla di nuovo: kzero correggi-interruzione --corse CL-000003 --dal 2027-02-04, con una conferma nuova");
    // Un periodo piu' largo del giorno trattenuto: le due si sovrappongono, e il rifiuto dice la stessa cosa.
    const std::string largo = errore(m, "interrompi-corse", corse("CL-000003", kG, kG2, "committente"), confermata(), "2027-02-02");
    C_E(largo, "che si sovrappone. In quei giorni e' da riorganizzare: si deve fare, e nessuno la fa. Per annullarla di nuovo: kzero correggi-interruzione --corse CL-000003 --dal 2027-02-04");
    const std::string gruppo = passo(m, "interrompi-corse", corse("CL-000001;CL-000003", kG1, kG1, "committente"), confermata(), "2027-02-02").uscita;
    C_E(gruppo, "Per annullarla di nuovo: kzero correggi-interruzione --corse CL-000003 --dal 2027-02-04");
    const PacchettoInMemoria di_nuovo = passo(m, "correggi-interruzione", corse("CL-000003", kG1), {"confermata da: telefonata del committente", "confermata il: 2027-02-02 09:00"}, "2027-02-02").m;
    EXPECT_EQ(allarmi(di_nuovo), "");
    C_E(giornata_testo(di_nuovo, kG1, "T-SOLO"), "NON SI FA");
    const JsonDati i = corsa_json(di_nuovo, "CL-000003").at("interruzioni").at(0);
    EXPECT_EQ(i.at("correzioni").back().at("conferma_di_prima").at("da"), "mail del committente");
}

// L'allarme resta finche' non e' risolto: correggere il motivo o le scelte non lo toglie; un ritorno ripetuto con il posto ancora occupato lo lascia com'era, con la data di prima.
TEST(Ritorni, UnaCorrezioneNonToglieLAllarme) {
    const PacchettoInMemoria m = rimetti(occupa(ferma_corse(mattina(), "CL-000003", kG).m, kG1), "CL-000003", kG).m;
    const PacchettoInMemoria corretta = passo(m, "correggi-interruzione", corse("CL-000003", kG1), {"motivo: Frana"}, "2027-02-02").m;
    EXPECT_EQ(allarmi(corretta), "CL-000003 2027-02-04/2027-02-04");
    const Passo di_nuovo = rimetti(corretta, "CL-000003", kG1, "2027-02-02");
    EXPECT_EQ(di_nuovo.uscita.rfind(kAttenzione3 + "il 2027-02-04.\n", 0), 0u) << di_nuovo.uscita;
    C_E(di_nuovo.uscita, "Interruzione dal 2027-02-04 tolta: CL-000003. Ma nessun giorno puo' tornare: restano da riorganizzare (vedi sopra).");
    const JsonDati i = corsa_json(di_nuovo.m, "CL-000003").at("interruzioni");
    ASSERT_EQ(i.size(), 1u);
    EXPECT_EQ(i.at(0).at("da_riorganizzare").at("data"), "2027-02-01");
}

// d) Con l'allarme valgono sempre resta, solito e viene, qualunque sia la scelta dell'azienda.
TEST(Ritorni, ConLAllarmeSiViene) {
    const PacchettoInMemoria base = azienda(mattina(), {{"come_si_vede", "tolta"}, {"orario_autista", "dopo"}, {"senza_corse", "non_viene"}});
    const PacchettoInMemoria m = rimetti(occupa(ferma_corse(base, "CL-000003", kG).m, kG1), "CL-000003", kG).m;
    const std::string t = giornata_testo(m, kG1, "T-SOLO");
    C_E(t, "T-SOLO  09:00-09:25");
    C_E(t, "DA RIORGANIZZARE");
    NON_C_E(t, "non serve presentarsi");
    // L'orario: con la conferma comincia alle 07:00; con l'allarme alle 05:40, anche quando il posto si e' liberato e nessuno ha ancora rimesso la corsa. E la corsa e' al suo posto.
    const PacchettoInMemoria ferma = ferma_corse(base, "CL-000001", kG).m;
    EXPECT_EQ(nella_giornata(ferma, kG1, "T-PROVA").at("inizio"), "07:00");
    const PacchettoInMemoria occupato = turno_nuovo(ferma, std::string("--turno T-ALTRO --azienda ALFA --ruolo autista --dal ") + kG1 + " --al " + kG1,
                                                    {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: F-STAZIONE", "fine: F-STAZIONE", "attivita: PULIZIA / F-STAZIONE / 06:10-06:20"});
    const PacchettoInMemoria allarme = rimetti(occupato, "CL-000001", kG).m;
    EXPECT_EQ(allarmi(allarme), "CL-000001 2027-02-04/2027-02-04");
    const PacchettoInMemoria libero = passo_turno(allarme, "togli-turno", riga("--turno T-ALTRO"), {}, "2027-02-01").m;
    EXPECT_EQ(allarmi(libero), "CL-000001 2027-02-04/2027-02-04");
    for (const PacchettoInMemoria& x : {allarme, libero}) {
        const JsonDati g = nella_giornata(x, kG1, "T-PROVA");
        EXPECT_EQ(g.at("inizio"), "05:40");
        const std::string testo = giornata_testo(x, kG1, "T-PROVA");
        C_E(testo, "06:03-06:27  DA RIORGANIZZARE");
        NON_C_E(testo, "ORARIO SPOSTATO");
    }
}

// f) Fuori dal periodo del pacchetto non ci sono turni da guardare: quei giorni tornano, anche con un giorno occupato dentro.
TEST(Ritorni, FuoriDalPeriodo) {
    const PacchettoInMemoria intero = occupa(ferma_corse(mattina(), "CL-000003", kG).m, kG1);
    PacchettoInMemoria corto = intero;
    cambia(corto, "pacchetto.json", [](JsonDati& d) { d["periodo"]["al"] = "2027-03-31"; });
    const Passo p = rimetti(corto, "CL-000003", kG);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-04") << p.uscita;
    EXPECT_EQ(corsa_json(p.m, "CL-000003").at("interruzioni").size(), 1u);
}
