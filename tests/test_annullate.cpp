// K-Zero - prove della corsa annullata nel turno (K-048, punto 1): si vede sempre, i conti, le scelte dell'azienda, gli accavallamenti. Dati inventati (annullate_prove.hpp).
#include "annullate_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;

namespace {

JsonDati elemento(const JsonDati& turno, const std::string& codice, int volta = 0) {
    for (const JsonDati& e : turno.at("elementi"))
        if (e.value("corsa", e.value("codice", std::string())) == codice || (e.contains("attivita") && e.at("attivita") == codice))
            if (volta-- == 0) return e;
    return nullptr;
}
int minuti(const PacchettoInMemoria& m, const char* data, const std::string& persona, const std::string& categoria) {
    const JsonDati d = JsonDati::parse(leggi(m, "ore", [&](auto& p) { p.persona = persona; p.dal = giorno(data); p.al = giorno(data); }, true).uscita);
    const JsonDati g = d.at("persone").at(0).at("giornate").at(0);
    return g.at("minuti").at(categoria).get<int>();
}

}  // namespace

// Senza niente di annullato, il piano e' quello di sempre: nessun campo nuovo, in nessuna uscita.
TEST(Annullate, SenzaInterruzioniNienteDiNuovo) {
    const PacchettoInMemoria& m = mattina();
    EXPECT_EQ(controlla(m).errori_nei_dati, 0) << problemi(controlla(m));
    const DelGiorno g(m, kG);
    for (const ShiftDay& sd : g.turni) {
        EXPECT_FALSE(sd.has_cancelled) << sd.shift->code;
        for (const PlannedItem& i : sd.items) EXPECT_TRUE(i.real() && !i.moved() && !i.outside);
    }
    const std::string j = giornata(m, kG, true).uscita;
    for (const char* x : {"annullat", "da_riorganizzare", "ora_solita", "preavvisi"}) NON_C_E(j, x);
}

// Resta e solito (chi non ha scelto): la corsa e' al suo posto con NON SI FA, il motivo e chi l'ha confermata; km zero, detto "annullata".
TEST(Annullate, RestaESolito) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    EXPECT_EQ(cosa_fa(m, kG, "T-PROVA"),
              "PRESA 05:40-05:50; VUOTO 05:50-05:58 annullata; C-CL-000001 06:03-06:27 annullata; VUOTO 06:30-06:42 annullata; VUOTO 07:10-07:18; C-CL-000002 07:25-07:49; VUOTO 07:52-08:04");
    EXPECT_EQ(cosa_fa(m, kG1, "T-PROVA"), cosa_fa(mattina(), kG1, "T-PROVA"));
    const std::string t = giornata_testo(m, kG, "T-PROVA");
    C_E(t, "T-PROVA  05:40-08:04");
    C_E(t, "NON SI FA: corsa C-CL-000001");
    C_E(t, "Neve");
    C_E(t, "mail del committente, il 2027-02-01 alle 17:40");
    C_E(t, "km 0 (annullata)");
    NON_C_E(t, "non noti");
    const JsonDati x = nella_giornata(m, kG, "T-PROVA");
    EXPECT_EQ(x.at("inizio"), "05:40");
    EXPECT_EQ(x.at("totali").at("km_pieni"), 13.5);
    EXPECT_EQ(x.at("totali").at("km_vuoti"), 7.4);
    EXPECT_EQ(x.at("annullate").at("corse").size(), 1u);
    const JsonDati c = elemento(x, "C-CL-000001");
    EXPECT_EQ(c.at("annullata"), "non_si_fa");
    EXPECT_EQ(c.at("km_pieni"), 0.0);
    // Un giorno annullato conta tra le giornate del turno (S1).
    EXPECT_EQ(nella_giornata(ferma_corse(mattina(), "CL-000003", kG, kG).m, kG, "T-SOLO").at("giorni_nel_periodo"), nella_giornata(mattina(), kG, "T-SOLO").at("giorni_nel_periodo"));
    // L'assistente della stessa corsa la vede anche lui, e il suo turno c'e'.
    C_E(giornata_testo(m, kG, "T-ASSISTE"), "NON SI FA: corsa C-CL-000001");
    EXPECT_EQ(controlla(m).errori_nei_dati, 0) << problemi(controlla(m));
}

// Tolta: non e' nell'elenco, ma la riga in testa c'e' sempre; i conti sono quelli di "resta".
TEST(Annullate, ToltaMaDetta) {
    const PacchettoInMemoria resta = ferma_corse(mattina(), "CL-000001", kG, kG).m, tolta = ferma_corse(azienda(mattina(), {{"come_si_vede", "tolta"}}), "CL-000001", kG, kG).m;
    const std::string t = giornata_testo(tolta, kG, "T-PROVA");
    C_E(t, "\n   NON SI FA: corsa delle 06:03 (C-CL-000001, Delle 6.03). Motivo: Neve. Confermata da: mail del committente, il 2027-02-01 alle 17:40.");
    const JsonDati x = nella_giornata(tolta, kG, "T-PROVA"), y = nella_giornata(resta, kG, "T-PROVA");
    EXPECT_EQ(elemento(x, "C-CL-000001"), nullptr);
    EXPECT_EQ(x.at("annullate").at("corse").at(0).at("come_si_vede"), "tolta");
    EXPECT_EQ(x.at("inizio"), y.at("inizio"));
    EXPECT_EQ(x.at("totali"), y.at("totali"));
    for (const char* k : {"guida", "altre_mansioni", "disponibilita"}) EXPECT_EQ(minuti(tolta, kG, "P-X", k), minuti(resta, kG, "P-X", k)) << k;
}

// Le due scelte sono separate, e la singola interruzione vince sull'azienda; "dell'azienda" la toglie.
TEST(Annullate, LeSceltePerInterruzione) {
    const auto inizio = [](const PacchettoInMemoria& m) { return nella_giornata(m, kG, "T-PROVA").at("inizio").get<std::string>(); };
    const auto nell_elenco = [](const PacchettoInMemoria& m) { return !elemento(nella_giornata(m, kG, "T-PROVA"), "C-CL-000001").is_null(); };
    const PacchettoInMemoria base = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    EXPECT_TRUE(nell_elenco(base) && inizio(base) == "05:40");
    const PacchettoInMemoria solo_tolta = ferma_corse(mattina(), "CL-000001", kG, kG, {"come si vede: tolta"}).m, solo_dopo = ferma_corse(mattina(), "CL-000001", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_TRUE(!nell_elenco(solo_tolta) && inizio(solo_tolta) == "05:40");
    EXPECT_TRUE(nell_elenco(solo_dopo));
    EXPECT_EQ(inizio(solo_dopo), "07:00");
    const PacchettoInMemoria a = azienda(mattina(), {{"come_si_vede", "tolta"}, {"orario_autista", "dopo"}});
    const PacchettoInMemoria due_scelte = ferma_corse(a, "CL-000001", kG, kG).m, vince_lei = ferma_corse(a, "CL-000001", kG, kG, {"come si vede: resta", "orario autista: solito"}).m;
    EXPECT_TRUE(!nell_elenco(due_scelte) && inizio(due_scelte) == "07:00");
    EXPECT_TRUE(nell_elenco(vince_lei) && inizio(vince_lei) == "05:40");
    const PacchettoInMemoria di_nuovo = passo(vince_lei, "correggi-interruzione", corse("CL-000001", kG), {"come si vede: dell'azienda", "orario autista: dell'azienda"}, "2027-02-01").m;
    EXPECT_TRUE(!nell_elenco(di_nuovo) && inizio(di_nuovo) == "07:00");
    EXPECT_EQ(corsa_json(di_nuovo).at("interruzioni").at(0).contains("come_si_vede"), false);
}

// "Dopo" all'inizio: la presa si sposta in blocco con la sua durata, attaccata a quello che resta; niente si scrive nel turno; si dice il rischio.
TEST(Annullate, DopoAllInizio) {
    const PacchettoInMemoria prima = mattina(), m = ferma_corse(prima, "CL-000001", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_EQ(documento(m, "turni.json"), documento(prima, "turni.json"));
    EXPECT_EQ(cosa_fa(m, kG, "T-PROVA"),
              "VUOTO 05:50-05:58 annullata fuori; C-CL-000001 06:03-06:27 annullata fuori; VUOTO 06:30-06:42 annullata fuori; PRESA 07:00-07:10; VUOTO 07:10-07:18; C-CL-000002 07:25-07:49; VUOTO 07:52-08:04");
    const std::string t = giornata_testo(m, kG, "T-PROVA");
    C_E(t, "T-PROVA  07:00-08:04");
    C_E(t, "ORARIO SPOSTATO: comincia alle 07:00 invece delle 05:40. Se la corsa torna, l'autista non c'e'.");
    C_E(ferma_corse(prima, "CL-000001", kG, kG, {"orario autista: dopo"}).uscita,
        "chi fa il turno T-PROVA comincia alle 07:00 invece delle 05:40: se la corsa torna, l'autista non c'e'");
    EXPECT_EQ(minuti(m, kG, "P-X", "altre_mansioni"), 10);
    EXPECT_EQ(minuti(m, kG, "P-X", "guida"), minuti(ferma_corse(prima, "CL-000001", kG, kG).m, kG, "P-X", "guida"));
}

// Alla fine: chi fa il turno finisce prima. In mezzo non si sposta niente.
TEST(Annullate, DopoAllaFineEInMezzo) {
    const PacchettoInMemoria fine = ferma_corse(mattina(), "CL-000002", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_EQ(nella_giornata(fine, kG, "T-PROVA").at("inizio"), "05:40");
    EXPECT_EQ(nella_giornata(fine, kG, "T-PROVA").at("fine"), "06:42");
    C_E(giornata_testo(fine, kG, "T-PROVA"), "finisce alle 06:42 invece delle 08:04. Se la corsa torna, l'autista non c'e'.");
    // Tre corse, si annulla quella in mezzo.
    PacchettoInMemoria tre = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.push_back({{"attivita", "VUOTO"}, {"luogo", "L-RIMESSA-ALFA"}, {"verso", "F-STAZIONE"}, {"dalle", "08:50"}, {"alle", "08:58"}, {"km_vuoti", 1.0}});
        e.push_back({{"corsa", "C-CL-000003"}});
        versione(t, 1)["fine"] = "F-PRADELLO";
    });
    tre = nel_turno(tre, "T-SOLO", [](JsonDati& t) { versione(t, 1)["elementi"][0]["corsa"] = "C-LIN-533"; });
    const PacchettoInMemoria mezzo = ferma_corse(tre, "CL-000002", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_EQ(cosa_fa(mezzo, kG, "T-PROVA"), "PRESA 05:40-05:50; VUOTO 05:50-05:58; C-CL-000001 06:03-06:27; VUOTO 06:30-06:42; VUOTO 07:10-07:18 annullata; C-CL-000002 07:25-07:49 annullata; VUOTO "
                                             "07:52-08:04 annullata; VUOTO 08:50-08:58; C-CL-000003 09:00-09:25");
}

// "Dopo" con una pausa tra le corse annullate e quello che resta: la pausa si salta (D5).
TEST(Annullate, DopoSaltaLaPausa) {
    const PacchettoInMemoria con_pausa = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.insert(e.begin() + 4, JsonDati{{"attivita", "PAUSA"}, {"luogo", "L-RIMESSA-ALFA"}, {"dalle", "06:42"}, {"alle", "07:05"}});
    });
    const PacchettoInMemoria m = ferma_corse(con_pausa, "CL-000001", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_EQ(nella_giornata(m, kG, "T-PROVA").at("inizio"), "07:00");
    C_E(cosa_fa(m, kG, "T-PROVA"), "PAUSA 06:42-07:05 saltata");
    C_E(giornata_testo(m, kG, "T-PROVA"), "Pausa che quel giorno si salta: l'attivita' PAUSA delle 06:42.");
    // Con l'ora solita la pausa resta pausa, mai disponibilita'.
    const PacchettoInMemoria solito = ferma_corse(con_pausa, "CL-000001", kG, kG).m;
    EXPECT_GE(minuti(solito, kG, "P-X", "interruzione"), minuti(con_pausa, kG, "P-X", "interruzione"));
}

// "Dopo" e il luogo non torna: ora solita, si dice perche', e interrompi-corse da' il comando pronto, che riesce.
TEST(Annullate, DopoIlLuogoNonTorna) {
    const PacchettoInMemoria base = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.erase(e.begin() + 4);   // senza il viaggio a vuoto delle 07:10: la corsa delle 07:25 parte dalla stazione, la presa e' in rimessa
    });
    const Passo p = ferma_corse(base, "CL-000001", kG, kG, {"orario autista: dopo"});
    EXPECT_EQ(nella_giornata(p.m, kG, "T-PROVA").at("inizio"), "05:40");
    C_E(giornata_testo(p.m, kG, "T-PROVA"), "Comincia all'ora solita, non piu' tardi: il luogo non torna: quello che c'e' prima finisce a L-RIMESSA-ALFA, quello che resta comincia a F-STAZIONE.");
    C_E(p.uscita, "kzero cambia-turno --turno T-PROVA --dal 2027-02-03 --al 2027-02-03, con \"orario: PRESA 05:40 / HH:MM-HH:MM\" e \"aggiungi attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / HH:MM-HH:MM / km "
                  "vuoti N\"");
    const PacchettoInMemoria fatto = passo_turno(p.m, "cambia-turno", riga("--turno T-PROVA --dal 2027-02-03 --al 2027-02-03"),
                                                 {"orario: PRESA 05:40 / 07:00-07:10", "aggiungi attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:10-07:18 / km vuoti 1"}, "2027-02-01").m;
    EXPECT_EQ(controlla(fatto).errori_nei_dati, 0) << problemi(controlla(fatto));
    EXPECT_EQ(nella_giornata(fatto, kG, "T-PROVA").at("inizio"), "07:00") << giornata_testo(fatto, kG, "T-PROVA");
    // Per tre settimane: una riga sola, con un comando solo, che vale per tutti i giorni.
    const Passo a_lungo = ferma_corse(base, "CL-000001", kG, "2027-02-24", {"orario autista: dopo"});
    const std::string comando = "kzero cambia-turno --turno T-PROVA --dal 2027-02-03 --al 2027-02-24, con \"orario: PRESA 05:40 / HH:MM-HH:MM\"";
    const std::size_t dove = a_lungo.uscita.find(comando);
    ASSERT_NE(dove, std::string::npos) << a_lungo.uscita;
    EXPECT_EQ(a_lungo.uscita.find("kzero cambia-turno --turno T-PROVA", dove + 1), std::string::npos) << a_lungo.uscita;
    const PacchettoInMemoria sempre = esegui_passo(a_lungo.m, a_lungo.uscita.substr(dove, a_lungo.uscita.find('\n', dove) - dove),
                                                   {{"orario: PRESA 05:40 / HH:MM-HH:MM", "orario: PRESA 05:40 / 07:00-07:10"},
                                                    {"aggiungi attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / HH:MM-HH:MM / km vuoti N", "aggiungi attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:10-07:18 / km vuoti 1"}});
    for (const char* d : {"2027-02-03", "2027-02-15", "2027-02-24"}) EXPECT_EQ(nella_giornata(sempre, d, "T-PROVA").at("inizio"), "07:00") << d;
    EXPECT_EQ(nella_giornata(sempre, "2027-02-25", "T-PROVA").at("inizio"), "05:40");
    // Il sabato il turno ha la sua versione ma non fa niente: il comando aggiunge un viaggio, e li' farebbe nascere un turno. Quindi un periodo per settimana, in un comando solo.
    const PacchettoInMemoria sabato = nel_turno(base, "T-PROVA", [](JsonDati& t) {
        versione(t, 1)["calendario"] = "CAL-FERIALI";
        for (JsonDati& e : versione(t, 1)["elementi"])
            if (!e.contains("corsa")) e["calendario"] = "CAL-LV-FER";
    });
    const std::string due = ferma_corse(sabato, "CL-000001", kG, "2027-02-10", {"orario autista: dopo"}).uscita;
    C_E(due, "kzero cambia-turno --turno T-PROVA --dal 2027-02-03 --al 2027-02-05, con \"orario: PRESA 05:40 / HH:MM-HH:MM\"");
    C_E(due, "/ km vuoti N\"; poi lo stesso con --dal 2027-02-08 --al 2027-02-10.");
}

// "Dopo" vale solo se alla nuova ora la persona e il mezzo ci sono: un altro turno (all'ora solita, o spostato anche lui), un'assenza, un fermo. E non nasce mai un errore.
TEST(Annullate, DopoSoloSeCiSono) {
    const PacchettoInMemoria& base = mattina();
    // Il mezzo ALFA-08 e' in un altro turno proprio prima delle 07:10.
    const PacchettoInMemoria occupato = turno_nuovo(base, "--turno T-LAVA --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03",
                                                    {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PULIZIA / L-RIMESSA-ALFA / 08:10-08:20"});
    const auto lava = [&](const char* dalle, const char* alle) {
        return nel_turno(occupato, "T-LAVA", [&](JsonDati& t) {
            JsonDati& e = versione(t, 1)["elementi"][0];
            e["dalle"] = dalle;
            e["alle"] = alle;
        });
    };
    struct Caso {
        const char* quale;
        PacchettoInMemoria m;
        const char* perche;
    };
    std::vector<Caso> casi;
    casi.push_back({"mezzo", lava("06:45", "07:05"), "a quell'ora il mezzo e' nel turno T-LAVA"});
    casi.push_back({"persona", assegna(lava("06:45", "07:05"), kG, "T-LAVA", "P-X", "ALFA-05"), "chi lo fa a quell'ora e' nel turno T-LAVA"});
    PacchettoInMemoria assente = base;
    cambia(assente, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-X"}, {"tipo", "PERMESSO"}, {"dal", kG}, {"al", kG}, {"dalle", "06:50"}, {"alle", "07:05"}}); });
    casi.push_back({"assente", assente, "chi lo fa a quell'ora e' assente"});
    PacchettoInMemoria fermo = base;
    cambia(fermo, "fermi.json", [](JsonDati& d) { d["fermi"].push_back({{"mezzo", "ALFA-08"}, {"tipo", "REVISIONE"}, {"dal", kG}, {"al", kG}, {"dalle", "06:50"}, {"alle", "07:05"}}); });
    casi.push_back({"fermo", fermo, "a quell'ora il mezzo e' in fermo"});
    for (const Caso& c : casi) {
        const PacchettoInMemoria solito = ferma_corse(c.m, "CL-000001", kG, kG).m, dopo = ferma_corse(c.m, "CL-000001", kG, kG, {"orario autista: dopo"}).m;
        EXPECT_EQ(controlla(dopo).errori_nei_dati, controlla(solito).errori_nei_dati) << c.quale << problemi(controlla(dopo));
        EXPECT_EQ(nella_giornata(dopo, kG, "T-PROVA").at("inizio"), "05:40") << c.quale;
        C_E(giornata_testo(dopo, kG, "T-PROVA"), c.perche) << c.quale;
    }
    // Senza i dati personali non si dice che e' un'assenza.
    const std::string senza = giornata_testo(ferma_corse(assente, "CL-000001", kG, kG, {"orario autista: dopo"}).m, kG, "T-PROVA", {false, true});
    C_E(senza, "chi lo fa a quell'ora non c'e'");
    NON_C_E(senza, "assente");
}

// Una riserva o una reperibilita' ha il suo orario: "dopo" non la sposta. Quel capo del turno resta all'ora solita, e si dice perche'; l'altro segue la sua regola (C1).
TEST(Annullate, DopoNonSpostaLaRiserva) {
    const auto con = [](const char* tipo, const char* luogo, const char* dalle, const char* alle, bool prima) {
        return nel_turno(mattina(), "T-PROVA", [&](JsonDati& t) {
            JsonDati& e = versione(t, 1)["elementi"];
            const JsonDati a = {{"attivita", tipo}, {"luogo", luogo}, {"dalle", dalle}, {"alle", alle}};
            e.insert(prima ? e.begin() : e.end(), a);
        });
    };
    const std::string perche = "c'e' una riserva o una reperibilita', che ha il suo orario e non si sposta";
    const Righe dopo = {"orario autista: dopo"};
    // All'inizio: riserva, presa, la 06:03 annullata.
    const Passo inizio = ferma_corse(con("RISERVA", "L-RIMESSA-ALFA", "04:30", "05:30", true), "CL-000001", kG, kG, dopo);
    const std::string a = giornata_testo(inizio.m, kG, "T-PROVA");
    C_E(a, "T-PROVA  04:30-08:04");
    C_E(a, "04:30-05:30  ");
    C_E(a, "05:40-05:50  ");
    C_E(a, "Comincia all'ora solita, non piu' tardi: " + perche + ".");
    NON_C_E(a, "ORARIO SPOSTATO");
    EXPECT_EQ(nella_giornata(inizio.m, kG, "T-PROVA").at("inizio"), "04:30");
    C_E(inizio.uscita, "chi fa il turno T-PROVA comincia all'ora solita: " + perche);
    // Alla fine: la 07:25 annullata, poi la reperibilita'.
    const PacchettoInMemoria reperibile = con("REPERIBILE", "L-RIMESSA-ALFA", "08:10", "12:00", false);
    const Passo fine = ferma_corse(reperibile, "CL-000002", kG, kG, dopo);
    const std::string b = giornata_testo(fine.m, kG, "T-PROVA");
    C_E(b, "08:10-12:00  ");
    C_E(b, "Finisce all'ora solita, non prima: " + perche + ".");
    NON_C_E(b, "ORARIO SPOSTATO");
    EXPECT_EQ(nella_giornata(fine.m, kG, "T-PROVA").at("fine"), "12:00");
    // Un capo si' e uno no: reperibilita' alla fine, presa all'inizio. Serve una corsa vera in mezzo.
    PacchettoInMemoria tre = passo(reperibile, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; },
                                   {"nome: Di mezzo", "corsa: Delle 7", "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi, martedi, mercoledi, giovedi, venerdi", "fermata: 07:00 / F-STAZIONE",
                                    "fermata: 07:08 / F-PRADELLO / km 13,5"}, "2026-09-04").m;
    tre = nel_turno(tre, "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e[4]["dalle"] = "06:48";   // il viaggio a vuoto verso la stazione, prima della corsa delle 07:00
        e[4]["alle"] = "06:56";
        e[4].erase("serve_a");
        e.insert(e.begin() + 5, JsonDati{{"corsa", "C-CL-000005"}});
    });
    const PacchettoInMemoria due = ferma_corse(tre, "CL-000001;CL-000002", kG, kG, dopo).m;
    const JsonDati x = nella_giornata(due, kG, "T-PROVA");
    EXPECT_EQ(x.at("inizio"), "06:38") << giornata_testo(due, kG, "T-PROVA");
    EXPECT_EQ(x.at("fine"), "12:00");
    EXPECT_EQ(x.at("annullate").at("inizio").at("spostato"), true);
    EXPECT_EQ(x.at("annullate").at("fine").at("spostato"), false);
    EXPECT_EQ(x.at("annullate").at("fine").at("perche_solito"), perche);
    // La regola e' quella di "viene lo stesso": anche un'attivita' senza mezzo e senza il tempo scritto resta ferma; una con il tempo scritto (altre mansioni) si sposta.
    Lettura l = lettura(ferma_corse(con("A-PIEDI", "L-RIMESSA-ALFA", "05:20", "05:30", true), "CL-000001", kG, kG, dopo).m);
    const auto comincia = [&] {
        const Planner piano(l.pacchetto);
        for (const ShiftDay& sd : piano.day(giorno(kG)))
            if (sd.shift->code == "T-PROVA") return std::make_pair(text_from_minutes(sd.start), sd.later_start.why);
        throw std::logic_error("il turno non c'e'");
    };
    EXPECT_EQ(comincia(), std::make_pair(std::string("06:40"), WhyUsual::None));
    for (CompanySettings& s : l.pacchetto.company_settings)
        for (ActivityType& y : s.activities)
            if (y.code == "A-PIEDI") y.time.reset();
    EXPECT_EQ(comincia(), std::make_pair(std::string("05:20"), WhyUsual::Reserve));
}

// Due turni con "dopo", con lo stesso mezzo o la stessa persona, che si toccano solo alle ore nuove (06:49-07:04 e 07:00-07:10): tutti e due all'ora solita, e nessun errore. Con un altro mezzo
// e un'altra persona si spostano tutti e due (T1).
TEST(Annullate, DueTurniConDopo) {
    PacchettoInMemoria base = ferma_corse(mattina(), "CL-000001", kG, kG, {"orario autista: dopo"}).m;
    for (const auto& [ora_, arrivo] : {std::pair{"06:25", "06:49"}, std::pair{"09:10", "09:34"}})
        base = passo(base, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; },
                     {std::string("nome: Linea ") + ora_, std::string("corsa: Delle ") + ora_, "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi, martedi, mercoledi, giovedi, venerdi",
                      std::string("fermata: ") + ora_ + " / F-STAZIONE", std::string("fermata: ") + arrivo + " / F-PRADELLO / km 13,5"}, "2026-09-04").m;
    base = ferma_corse(base, "CL-000006", kG, kG, {"orario autista: dopo"}).m;
    const auto con = [&](const char* mezzo, const char* persona) {
        const PacchettoInMemoria m = turno_nuovo(base, std::string("--turno T-INC --azienda ALFA --ruolo autista --dal ") + kG + " --al " + kG,
                                                 {"calendario: CAL-FERIALI", std::string("mezzo: ") + mezzo, "inizio: F-STAZIONE", "fine: F-PRADELLO", "corsa: C-CL-000005", "corsa: C-CL-000006",
                                                  "attivita: FINE / F-PRADELLO / 09:45-10:00"});
        return assegna(m, kG, "T-INC", persona);
    };
    struct Caso {
        const char *mezzo, *persona, *inizio, *fine, *perche;
    };
    for (const Caso& c : {Caso{"ALFA-08", "P-Z", "05:40", "10:00", "a quell'ora il mezzo e' nel turno "}, Caso{"ALFA-10", "P-X", "05:40", "10:00", "chi lo fa a quell'ora e' nel turno "}, Caso{"ALFA-10", "P-Z", "07:00", "07:04", ""}}) {
        const PacchettoInMemoria m = con(c.mezzo, c.persona);
        const std::string quale = std::string(c.mezzo) + " " + c.persona, matt = giornata_testo(m, kG, "T-PROVA"), inc = giornata_testo(m, kG, "T-INC");
        EXPECT_EQ(controlla(m).errori_nei_dati, 0) << quale << problemi(controlla(m));
        EXPECT_EQ(nella_giornata(m, kG, "T-PROVA").at("inizio"), c.inizio) << quale << "\n" << matt;
        EXPECT_EQ(nella_giornata(m, kG, "T-INC").at("fine"), c.fine) << quale << "\n" << inc;
        if (*c.perche) {
            C_E(matt, std::string("Comincia all'ora solita, non piu' tardi: ") + c.perche + "T-INC.") << quale;
            C_E(inc, std::string("Finisce all'ora solita, non prima: ") + c.perche + "T-PROVA.") << quale;
        }
    }
}

// "Dopo" guarda anche il turno del giorno prima e quello del giorno dopo, a cavallo della mezzanotte (T2).
TEST(Annullate, DopoEIlGiornoPrimaEDopo) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000001", kG, kG, {"orario autista: dopo"}).m;
    ASSERT_EQ(nella_giornata(ferma, kG, "T-PROVA").at("inizio"), "07:00");
    // Il 2 febbraio un turno di notte con lo stesso mezzo, fino alle 31:05: le 07:05 del 3.
    const PacchettoInMemoria notte = turno_nuovo(ferma, "--turno T-NOTTURNO --azienda ALFA --ruolo autista --dal 2027-02-02 --al 2027-02-02",
                                                 {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PULIZIA / L-RIMESSA-ALFA / 30:43-31:05"});
    EXPECT_EQ(controlla(notte).errori_nei_dati, 0) << problemi(controlla(notte));
    EXPECT_EQ(nella_giornata(notte, kG, "T-PROVA").at("inizio"), "05:40");
    C_E(giornata_testo(notte, kG, "T-PROVA"), "Comincia all'ora solita, non piu' tardi: a quell'ora il mezzo e' nel turno T-NOTTURNO.");
    // Il giorno dopo: la presa delle 22:00 andrebbe alle 25:20 (l'01:20 del 4), quando il mezzo e' gia' nel turno del 4.
    PacchettoInMemoria sera = mattina();
    for (const auto& [ora_, arrivo] : {std::pair{"23:00", "23:24"}, std::pair{"25:30", "25:54"}})
        sera = passo(sera, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; },
                     {std::string("nome: Linea ") + ora_, std::string("corsa: Delle ") + ora_, "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi, martedi, mercoledi, giovedi, venerdi",
                      std::string("fermata: ") + ora_ + " / F-STAZIONE", std::string("fermata: ") + arrivo + " / F-PRADELLO / km 13,5"}, "2026-09-04").m;
    sera = turno_nuovo(sera, "--turno T-SERA --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03",
                       {"calendario: CAL-FERIALI", "mezzo: ALFA-10", "inizio: F-STAZIONE", "fine: F-PRADELLO", "attivita: PRESA / F-STAZIONE / 22:00-22:10", "corsa: C-CL-000005", "corsa: C-CL-000006"});
    sera = ferma_corse(sera, "CL-000005", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_EQ(nella_giornata(sera, kG, "T-SERA").at("inizio"), "25:20");
    const PacchettoInMemoria presto = turno_nuovo(sera, "--turno T-PRESTO --azienda ALFA --ruolo autista --dal 2027-02-04 --al 2027-02-04",
                                                  {"calendario: CAL-FERIALI", "mezzo: ALFA-10", "inizio: F-STAZIONE", "fine: F-STAZIONE", "attivita: PULIZIA / F-STAZIONE / 01:10-01:25"});
    EXPECT_EQ(controlla(presto).errori_nei_dati, 0) << problemi(controlla(presto));
    EXPECT_EQ(nella_giornata(presto, kG, "T-SERA").at("inizio"), "22:00") << giornata_testo(presto, kG, "T-SERA");
    C_E(giornata_testo(presto, kG, "T-SERA"), "a quell'ora il mezzo e' nel turno T-PRESTO.");
}

// Chi non puo' aprire i dati personali non vede le assenze: per lui vale l'ora solita, e si dice perche'. Se no leggerebbe un inizio piu' tardi che per chi le vede non c'e'.
TEST(Annullate, DopoSenzaIDatiPersonaliNonVale) {
    Lettura l = lettura(ferma_corse(mattina(), "CL-000001", kG, kG, {"orario autista: dopo"}).m);
    const auto turno_ = [&] {
        const Planner piano(l.pacchetto);
        for (const ShiftDay& sd : piano.day(giorno(kG)))
            if (sd.shift->code == "T-PROVA") return sd;
        throw std::logic_error("il turno non c'e'");
    };
    EXPECT_EQ(turno_().start, ora("07:00"));
    l.pacchetto.personal_known = false;
    EXPECT_EQ(turno_().start, ora("05:40"));
    EXPECT_EQ(turno_().later_start.why, WhyUsual::NotVerified);
}

// "Dopo" senza nessuna corsa vera: non sposta niente, vale "senza corse" (qui: viene, all'ora solita).
TEST(Annullate, DopoSenzaCorseNonVale) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001;CL-000002", kG, kG, {"orario autista: dopo"}).m;
    EXPECT_EQ(nella_giornata(m, kG, "T-PROVA").at("inizio"), "05:40");
    EXPECT_EQ(nella_giornata(m, kG, "T-PROVA").at("fine"), "08:04");
    EXPECT_EQ(nella_giornata(m, kG, "T-PROVA").at("annullate").at("senza_corse").at("scelta"), "viene");
}

// La sola corsa del turno, con un'assegnazione: il turno c'e', niente K-CTR-058, kzero giornata funziona. Chi non ha scelto: viene.
TEST(Annullate, UnaCorsaSolaViene) {
    const PacchettoInMemoria m = ferma_corse(assegna(mattina(), kG, "T-SOLO", "P-Y"), "CL-000003", kG, kG).m;
    const Controllo c = controlla(m);
    EXPECT_EQ(c.quanti("K-CTR-058"), 0) << problemi(c);
    EXPECT_EQ(c.errori_nei_dati, 0) << problemi(c);
    const std::string t = giornata_testo(m, kG, "T-SOLO");
    C_E(t, "T-SOLO  09:00-09:25");
    C_E(t, "NON SI FA");
    NON_C_E(t, "non serve presentarsi");
    EXPECT_EQ(minuti(m, kG, "P-Y", "guida"), 0);
    EXPECT_EQ(minuti(m, kG, "P-Y", "disponibilita"), 25);
}

// Non viene: il turno c'e', "non serve presentarsi", ore e km zero, persona e mezzo liberi, le altre attivita' dette, e come farlo venire.
TEST(Annullate, NonViene) {
    const PacchettoInMemoria base = azienda(mattina(), {{"senza_corse", "non_viene"}});
    const Passo p = ferma_corse(assegna(base, kG, "T-PROVA", "P-X"), "CL-000001;CL-000002", kG, kG);
    EXPECT_EQ(controlla(p.m).errori_nei_dati, 0) << problemi(controlla(p.m));
    const std::string t = giornata_testo(p.m, kG, "T-PROVA");
    C_E(t, "T-PROVA  non si fa");
    C_E(t, "\n   NESSUNA CORSA: non serve presentarsi. Se la corsa torna, l'autista non c'e'.\n   NON SI FA: corsa delle 06:03");
    C_E(t, "NON SI FA: corsa delle 07:25");
    C_E(t, "Quel giorno non si fanno: l'attivita' PRESA delle 05:40. Per farlo venire lo stesso: kzero correggi-interruzione --corse CL-000001 --dal 2027-02-03, con la riga \"senza corse: viene\".");
    C_E(p.uscita, "nel turno T-PROVA non resta nessuna corsa: chi lo fa non viene, e se la corsa torna l'autista non c'e'. Quel giorno non si fanno: l'attivita' PRESA delle 05:40.");
    const JsonDati x = nella_giornata(p.m, kG, "T-PROVA");
    EXPECT_TRUE(x.at("inizio").is_null());
    EXPECT_EQ(x.at("durata_minuti"), 0);
    EXPECT_EQ(x.at("totali").at("km_vuoti"), 0.0);
    // Le ore sono quelle di un giorno senza quel turno; un altro turno alla stessa ora non da' nessun errore, e nessun avviso di posto occupato e' un errore.
    const JsonDati ore = JsonDati::parse(leggi(p.m, "ore", [&](auto& q) { q.persona = "P-X"; q.dal = giorno(kG); q.al = giorno(kG); }, true).uscita);
    EXPECT_FALSE(contiene(ore.dump(), "T-PROVA")) << ore.dump(1);
    const PacchettoInMemoria altro = assegna(p.m, kG, "T-ALTRO", "P-X", "ALFA-08");
    const PacchettoInMemoria con_altro = turno_nuovo(p.m, "--turno T-ALTRO --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03",
                                                     {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PULIZIA / L-RIMESSA-ALFA / 05:30-08:30"});
    EXPECT_EQ(controlla(con_altro).errori_nei_dati, 0) << problemi(controlla(con_altro));
    EXPECT_GT(controlla(con_altro).quanti("K-CTR-259"), 0);
    // "senza corse: viene" sulla singola interruzione lo fa venire.
    const PacchettoInMemoria viene = passo(p.m, "correggi-interruzione", corse("CL-000001;CL-000002", kG), {"senza corse: viene"}, "2027-02-01").m;
    EXPECT_EQ(nella_giornata(viene, kG, "T-PROVA").at("inizio"), "05:40");
}

// Non viene, ma viene lo stesso: un'altra corsa vera; due interruzioni diverse; una riserva o una reperibilita' (anche con il tempo non scritto).
TEST(Annullate, NonVieneMaVieneLoStesso) {
    const PacchettoInMemoria base = azienda(mattina(), {{"senza_corse", "non_viene"}});
    const auto a_casa = [](const PacchettoInMemoria& m, const char* turno) { return DelGiorno(m, kG).turno(turno)->stays_home; };
    EXPECT_FALSE(a_casa(ferma_corse(base, "CL-000001", kG, kG).m, "T-PROVA"));
    const PacchettoInMemoria diverse = ferma_corse(ferma_corse(base, "CL-000001", kG, kG).m, "CL-000002", kG, kG, {"senza corse: viene"}).m;
    EXPECT_FALSE(a_casa(diverse, "T-PROVA"));
    C_E(giornata_testo(diverse, kG, "T-PROVA"), "Nessuna corsa, ma chi fa il turno viene lo stesso, all'ora solita: le interruzioni delle sue corse dicono cose diverse.");
    for (const char* tipo : {"RISERVA", "REPERIBILE"}) {
        const PacchettoInMemoria x = nel_turno(base, "T-SOLO", [&](JsonDati& t) {
            versione(t, 1)["elementi"].push_back({{"attivita", tipo}, {"luogo", "F-PRADELLO"}, {"dalle", "09:30"}, {"alle", "12:00"}});
        });
        const Passo p = ferma_corse(x, "CL-000003", kG, kG);
        EXPECT_FALSE(a_casa(p.m, "T-SOLO")) << tipo;
        C_E(giornata_testo(p.m, kG, "T-SOLO"), "viene lo stesso, all'ora solita: nel turno resta una riserva o una reperibilita'.") << tipo;
        C_E(p.uscita, "ma chi lo fa viene lo stesso: nel turno resta una riserva o una reperibilita'") << tipo;
    }
    // Un'attivita' senza mezzo e senza il tempo scritto (aziende.json alla versione 1): nel dubbio e' una riserva.
    {
        Lettura l = lettura(ferma_corse(nel_turno(base, "T-SOLO", [&](JsonDati& t) {
                                            versione(t, 1)["elementi"].push_back({{"attivita", "A-PIEDI"}, {"luogo", "F-PRADELLO"}, {"dalle", "09:30"}, {"alle", "09:40"}});
                                        }), "CL-000003", kG, kG).m);
        const auto a_casa_adesso = [&] {
            const Planner piano(l.pacchetto);
            for (const ShiftDay& sd : piano.day(giorno(kG)))
                if (sd.shift->code == "T-SOLO") return sd.stays_home;
            return false;
        };
        EXPECT_TRUE(a_casa_adesso());
        for (CompanySettings& s : l.pacchetto.company_settings)
            for (ActivityType& a : s.activities)
                if (a.code == "A-PIEDI") a.time.reset();
        EXPECT_FALSE(a_casa_adesso());
    }
    // Una pulizia non e' una riserva.
    const PacchettoInMemoria pulizia = nel_turno(base, "T-SOLO", [&](JsonDati& t) {
        versione(t, 1)["elementi"].push_back({{"attivita", "PULIZIA"}, {"luogo", "F-PRADELLO"}, {"dalle", "09:30"}, {"alle", "10:00"}});
    });
    EXPECT_TRUE(a_casa(ferma_corse(pulizia, "CL-000003", kG, kG).m, "T-SOLO"));
}

// Non viene, con un viaggio a vuoto che non serve a nessuna corsa: non si fa, e i suoi km non contano.
TEST(Annullate, NonVieneIKmAVuoto) {
    const PacchettoInMemoria base = nel_turno(azienda(mattina(), {{"senza_corse", "non_viene"}}), "T-PROVA", [](JsonDati& t) {
        for (JsonDati& e : versione(t, 1)["elementi"]) e.erase("serve_a");
    });
    const JsonDati x = nella_giornata(ferma_corse(base, "CL-000001;CL-000002", kG, kG).m, kG, "T-PROVA");
    EXPECT_EQ(x.at("totali").at("km_vuoti"), 0.0);
    EXPECT_EQ(x.at("annullate").at("attivita_saltate").size(), 5u);
}

// "Dopo" con la sola pulizia dopo la corsa annullata: nessuna corsa vera, quindi non sposta (l'autista verrebbe solo per quella; decide "senza corse").
TEST(Annullate, DopoSenzaCorseSolaPulizia) {
    const PacchettoInMemoria base = nel_turno(mattina(), "T-SOLO", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.insert(e.begin(), JsonDati{{"attivita", "PRESA"}, {"luogo", "F-PRADELLO"}, {"dalle", "08:40"}, {"alle", "08:50"}});
        e.push_back({{"attivita", "PULIZIA"}, {"luogo", "F-PRADELLO"}, {"dalle", "11:00"}, {"alle", "11:30"}});
        versione(t, 1)["inizio"] = "F-PRADELLO";
    });
    const JsonDati x = nella_giornata(ferma_corse(base, "CL-000003", kG, kG, {"orario autista: dopo"}).m, kG, "T-SOLO");
    EXPECT_EQ(x.at("inizio"), "08:40");
    EXPECT_EQ(x.at("fine"), "11:30");
}

// Una pausa legata alla corsa annullata resta pausa: per la L. 138 la disponibilita' e' lavoro e la pausa no (P5).
TEST(Annullate, UnaPausaAnnullataRestaPausa) {
    const PacchettoInMemoria base = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.insert(e.begin() + 4, JsonDati{{"attivita", "PAUSA"}, {"luogo", "L-RIMESSA-ALFA"}, {"dalle", "06:42"}, {"alle", "07:05"}, {"serve_a", {"C-CL-000001"}}});
    });
    const PacchettoInMemoria m = ferma_corse(base, "CL-000001", kG, kG).m;
    C_E(cosa_fa(m, kG, "T-PROVA"), "PAUSA 06:42-07:05 annullata");
    EXPECT_EQ(minuti(m, kG, "P-X", "disponibilita") + minuti(m, kG, "P-X", "interruzione"),
              minuti(base, kG, "P-X", "disponibilita") + minuti(base, kG, "P-X", "interruzione") + 8 + 24 + 12);
    EXPECT_GE(minuti(m, kG, "P-X", "interruzione"), 23);
}

// `serve_a`: annullata solo se nessuna delle sue corse gira. Una corsa divisa tra due autisti e' annullata in tutti e due i turni.
TEST(Annullate, ServeAEPezzi) {
    const PacchettoInMemoria due_corse = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) { versione(t, 1)["elementi"][0]["serve_a"] = {"C-CL-000001", "C-CL-000002"}; });
    C_E(cosa_fa(ferma_corse(due_corse, "CL-000001", kG, kG).m, kG, "T-PROVA"), "PRESA 05:40-05:50; VUOTO");
    C_E(cosa_fa(ferma_corse(due_corse, "CL-000001;CL-000002", kG, kG).m, kG, "T-PROVA"), "PRESA 05:40-05:50 annullata; VUOTO");
    const PacchettoInMemoria pezzi = ferma_corse(mattina(), "CL-000004", kG, kG).m;
    for (const char* t : {"T-UNO", "T-DUE"}) C_E(giornata_testo(pezzi, kG, t), "NON SI FA: corsa C-CL-000004");
    EXPECT_EQ(controlla(pezzi).quanti("K-CTR-080"), controlla(mattina()).quanti("K-CTR-080")) << problemi(controlla(pezzi));
    EXPECT_EQ(controlla(pezzi).errori_nei_dati, 0) << problemi(controlla(pezzi));
}

// Un viaggio a vuoto attaccato alla corsa annullata e senza "serve a" si farebbe per niente: interrompi-corse lo dice con la riga pronta, che riesce.
TEST(Annullate, IlViaggioAVuotoNonLegato) {
    const PacchettoInMemoria senza = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) {
        for (JsonDati& e : versione(t, 1)["elementi"]) e.erase("serve_a");
    });
    const Passo p = ferma_corse(senza, "CL-000001", kG, kG);
    C_E(cosa_fa(p.m, kG, "T-PROVA"), "VUOTO 05:50-05:58; C-CL-000001 06:03-06:27 annullata; VUOTO 06:30-06:42; ");
    C_E(p.uscita, "l'attivita' VUOTO delle 05:50 del turno T-PROVA si fa prima la corsa C-CL-000001 annullata, e resta: l'autista la fa per niente.");
    std::smatch x;
    const std::regex quale("kzero correggi-turno --turno T-PROVA --versione 1, con \"(sostituisci [^\"]*)\"");
    int quanti = 0;
    PacchettoInMemoria fatto = p.m;
    for (std::sregex_iterator i(p.uscita.begin(), p.uscita.end(), quale), fine; i != fine; ++i, ++quanti)
        fatto = passo_turno(fatto, "correggi-turno", riga("--turno T-PROVA --versione 1"), {(*i)[1]}, "2027-02-01").m;
    EXPECT_EQ(quanti, 2) << p.uscita;
    C_E(cosa_fa(fatto, kG, "T-PROVA"), "VUOTO 05:50-05:58 annullata; C-CL-000001 06:03-06:27 annullata; VUOTO 06:30-06:42 annullata; ");
    NON_C_E(ferma_corse(mattina(), "CL-000001", kG, kG).uscita, "per niente");
}

// P5: con l'ora solita guida e altre mansioni non aumentano mai, la pausa non diminuisce mai; il tempo annullato e' a disposizione.
TEST(Annullate, IlTempoDelleCorseAnnullate) {
    const PacchettoInMemoria& base = mattina();
    for (const char* c : {"CL-000001", "CL-000002", "CL-000001;CL-000002"}) {
        const PacchettoInMemoria m = ferma_corse(base, c, kG, kG).m;
        for (const char* k : {"guida", "altre_mansioni"}) EXPECT_LE(minuti(m, kG, "P-X", k), minuti(base, kG, "P-X", k)) << c << " " << k;
        EXPECT_GE(minuti(m, kG, "P-X", "interruzione"), minuti(base, kG, "P-X", "interruzione")) << c;
    }
    const PacchettoInMemoria m = ferma_corse(base, "CL-000001", kG, kG).m;
    EXPECT_EQ(minuti(base, kG, "P-X", "guida"), 8 + 24 + 12 + 8 + 24 + 12);
    EXPECT_EQ(minuti(m, kG, "P-X", "guida"), 8 + 24 + 12);
    EXPECT_EQ(minuti(m, kG, "P-X", "altre_mansioni"), 10);
    // L'assistente: anche per lui e' tempo a disposizione.
    EXPECT_EQ(minuti(m, kG, "P-V", "disponibilita"), 24);
    EXPECT_EQ(minuti(m, kG, "P-V", "altre_mansioni"), 0);
    C_E(leggi(m, "ore", [&](auto& p) { p.persona = "P-X"; p.dal = giorno(kG); p.al = giorno(kG); }).uscita, "Corse annullate: C-CL-000001 (06:03-06:27, turno T-PROVA). Tempo a disposizione, non di guida.");
}

// Una cosa annullata non ne blocca una vera: stesso turno, stessa persona, stesso mezzo, un'assenza, un fermo. Un avviso, mai un errore; tra due cose vere l'errore resta.
TEST(Annullate, UnaCosaAnnullataNonBlocca) {
    const Righe lava = {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: F-PRADELLO", "fine: F-PRADELLO", "attivita: PULIZIA / F-PRADELLO / 06:05-06:25"};
    const std::string turno = "--turno T-LAVA --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03 --accetta-errori";
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    struct Caso {
        const char* quale;
        std::function<PacchettoInMemoria(const PacchettoInMemoria&)> fai;
        const char* errore;
        int variante;
        const char* messaggio;
    };
    const std::vector<Caso> casi = {
        {"mezzo", [&](const PacchettoInMemoria& m) { return turno_nuovo(m, turno, lava); }, "K-CTR-064", 2, "se la corsa torna, il mezzo e' occupato"},
        {"persona", [&](const PacchettoInMemoria& m) { return assegna(turno_nuovo(m, turno, lava), kG, "T-LAVA", "P-X", "ALFA-05"); }, "K-CTR-063", 1, "e' occupato"},
        {"stesso turno", [&](const PacchettoInMemoria& m) {
             return nel_turno(m, "T-PROVA", [](JsonDati& t) {
                 JsonDati v = versione(t, 1);
                 v["numero"] = 2;
                 v["nata_da"] = 1;
                 v["quando"] = {{{"dal", kG}, {"al", kG}}};
                 JsonDati& e = v["elementi"];
                 e.insert(e.begin() + 3, JsonDati{{"attivita", "RISERVA"}, {"luogo", "F-STAZIONE"}, {"dalle", "06:10"}, {"alle", "06:20"}});
                 versione(t, 1)["quando"] = {{{"dal", "2026-09-14"}, {"al", "2027-02-02"}}, {{"dal", "2027-02-04"}, {"al", "2027-06-10"}}};
                 t["versioni"].push_back(v);
             });
         }, "K-CTR-055", 0, "se la corsa torna"},
        {"assenza", [&](PacchettoInMemoria m) {
             cambia(m, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-X"}, {"tipo", "PERMESSO"}, {"dal", kG}, {"al", kG}, {"dalle", "06:00"}, {"alle", "06:20"}}); });
             return assegna(m, kG, "T-PROVA", "P-X");
         }, "K-CTR-067", 3, "se la corsa torna"},
        {"fermo", [&](PacchettoInMemoria m) {
             cambia(m, "fermi.json", [](JsonDati& d) { d["fermi"].push_back({{"mezzo", "ALFA-08"}, {"tipo", "REVISIONE"}, {"dal", kG}, {"al", kG}, {"dalle", "06:00"}, {"alle", "06:20"}}); });
             return assegna(m, kG, "T-PROVA", "P-X", "ALFA-08");
         }, "K-CTR-067", 4, "se la corsa torna"}};
    for (const Caso& c : casi) {
        const Controllo vera = controlla(c.fai(mattina())), annullata = controlla(c.fai(ferma));
        EXPECT_GT(vera.quanti(c.errore), 0) << c.quale << "\n" << problemi(vera);
        EXPECT_EQ(vera.quanti("K-CTR-259"), 0) << c.quale;
        EXPECT_EQ(annullata.quanti(c.errore), 0) << c.quale << "\n" << problemi(annullata);
        EXPECT_EQ(annullata.errori_nei_dati, 0) << c.quale << "\n" << problemi(annullata);
        EXPECT_EQ(annullata.codici.count("K-CTR-259 v" + std::to_string(c.variante)), 1u) << c.quale << "\n" << problemi(annullata);
        C_E(annullata.testo(), c.messaggio) << c.quale;
    }
    // I minuti accavallati contano una volta sola, come la cosa vera: 06:10-06:20 e' riserva dentro la corsa annullata (disponibilita' tutte e due).
    const PacchettoInMemoria stesso = casi[2].fai(ferma);
    EXPECT_EQ(minuti(stesso, kG, "P-X", "disponibilita"), minuti(ferma, kG, "P-X", "disponibilita"));
    // Con una pulizia al posto della riserva quei minuti sono altre mansioni, e non piu' disponibilita'.
    const PacchettoInMemoria pulizia = casi[1].fai(ferma);
    EXPECT_EQ(minuti(pulizia, kG, "P-X", "altre_mansioni"), minuti(ferma, kG, "P-X", "altre_mansioni") + 20);
    EXPECT_EQ(minuti(pulizia, kG, "P-X", "disponibilita"), minuti(ferma, kG, "P-X", "disponibilita") - 20);
}

// Quello che funzionava gia': annullata la corsa, lo stesso mezzo e lo stesso autista vanno a farne un'altra a quell'ora. E due turni restano in errore se si accavallano davvero.
TEST(Annullate, LoStessoAutistaNeFaUnAltra) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    const Righe altra = {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: RIFORNIMENTO / L-RIMESSA-ALFA / 05:55-06:40"};
    const PacchettoInMemoria m = assegna(turno_nuovo(ferma, "--turno T-ALTRO --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03", altra), kG, "T-ALTRO", "P-X", "ALFA-08");
    const Controllo c = controlla(m);
    EXPECT_EQ(c.errori_nei_dati, 0) << problemi(c);
    EXPECT_EQ(giornata(m, kG).codice, 0);
    const PacchettoInMemoria davvero = nel_turno(m, "T-ALTRO", [](JsonDati& t) { versione(t, 1)["elementi"][0]["alle"] = "07:12"; });   // tocca il viaggio a vuoto delle 07:10, che si fa
    EXPECT_GT(controlla(davvero).quanti("K-CTR-063"), 0);
    EXPECT_GT(controlla(davvero).quanti("K-CTR-064"), 0);
}

// K-CTR-256: una corsa annullata non sposta il mezzo; il mezzo mandato altrove nel buco si segue pezzo per pezzo.
TEST(Annullate, IlMezzoNonSiMuove) {
    // Senza il rientro legato: con la corsa vera la catena torna; annullata, il rientro da Pradello non parte da dove e' il mezzo.
    const PacchettoInMemoria base = nel_turno(mattina(), "T-PROVA", [](JsonDati& t) { versione(t, 1)["elementi"][3].erase("serve_a"); });
    EXPECT_EQ(controlla(base).quanti("K-CTR-256"), 0) << problemi(controlla(base));
    EXPECT_GT(controlla(ferma_corse(base, "CL-000001", kG, kG).m).quanti("K-CTR-256"), 0);
    EXPECT_EQ(controlla(ferma_corse(mattina(), "CL-000001", kG, kG).m).quanti("K-CTR-256"), 0);
    // Nel buco il mezzo va alla stazione e resta li': alle 07:10 il viaggio a vuoto parte dalla rimessa.
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    const PacchettoInMemoria via = turno_nuovo(ferma, "--turno T-VIA --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03",
                                               {"calendario: CAL-FERIALI", "mezzo: ALFA-08", "inizio: L-RIMESSA-ALFA", "fine: F-STAZIONE", "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 06:00-06:08 / km vuoti 1"});
    EXPECT_EQ(controlla(via).errori_nei_dati, 0) << problemi(controlla(via));
    EXPECT_GT(controlla(via).quanti("K-CTR-256"), 0) << problemi(controlla(via));
}

// Una deviazione annullata si vede una volta sola, l'elemento che quel giorno girerebbe (P7); ogni versione e deviazione segue l'interruzione.
TEST(Annullate, LaDeviazioneAnnullata) {
    PacchettoInMemoria m = passo(mattina(), "nuova-deviazione", dev(kG, kG1), {"motivo: Lavori", "orario: F-STAZIONE 06:01"}).m;
    m = nel_turno(m, "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.insert(e.begin() + 2, JsonDati{{"corsa", "C-CL-000001-D1"}});
    });
    const PacchettoInMemoria ferma = ferma_corse(m, "CL-000001", kG, kG2).m;
    const std::string d = cosa_fa(ferma, kG, "T-PROVA"), v = cosa_fa(ferma, kG2, "T-PROVA");
    C_E(d, "C-CL-000001-D1 06:01-06:27 annullata");
    NON_C_E(d, "C-CL-000001 ");
    C_E(v, "C-CL-000001 06:03-06:27 annullata");
    NON_C_E(v, "-D1");
}

// D4: senza una conferma scritta (nel registro, o fermata a mano nel calendario) si vede ma non si dice NON SI FA; sempre resta, solito, viene; km zero lo stesso.
TEST(Annullate, SenzaConferma) {
    const PacchettoInMemoria base = azienda(mattina(), {{"come_si_vede", "tolta"}, {"orario_autista", "dopo"}, {"senza_corse", "non_viene"}});
    PacchettoInMemoria registro = ferma_corse(base, "CL-000001;CL-000003", kG, kG).m;
    cambia(registro, "linee.json", [](JsonDati& d) {
        for (JsonDati& c : d["corse"])
            if (c.contains("interruzioni")) c["interruzioni"][0].erase("conferma");
    });
    PacchettoInMemoria a_mano_ = base;
    for (const char* c : {"CAL-CL-000001", "CAL-CL-000003"}) a_mano_ = a_mano(a_mano_, c, [](JsonDati& k) { k["sospensioni"].push_back({{"dal", kG}, {"al", kG}, {"motivo", "Neve"}}); });
    for (const auto& [quale, m] : std::vector<std::pair<std::string, PacchettoInMemoria>>{{"nel registro, motivo: Neve", registro}, {"nel calendario scritto a mano", a_mano_}}) {
        EXPECT_EQ(controlla(m).errori_nei_dati, 0) << problemi(controlla(m));
        const std::string t = giornata_testo(m, kG, "T-PROVA");
        C_E(t, "SENZA CONFERMA: la corsa delle 06:03 (C-CL-000001, Delle 6.03) risulta annullata (" + quale + "), ma non e' scritto chi l'ha confermata. Presentarsi comunque.");
        NON_C_E(t, "NON SI FA");
        NON_C_E(t, "ORARIO SPOSTATO");
        const JsonDati x = nella_giornata(m, kG, "T-PROVA");
        EXPECT_EQ(x.at("inizio"), "05:40");
        EXPECT_EQ(x.at("totali").at("km_pieni"), 13.5);
        EXPECT_EQ(elemento(x, "C-CL-000001").at("km_pieni"), 0.0);
        const std::string solo = giornata_testo(m, kG, "T-SOLO");
        C_E(solo, "Presentarsi comunque.");
        NON_C_E(solo, "non serve presentarsi");
        EXPECT_EQ(controlla(m).quanti("K-CTR-258"), quale[4] == 'r' ? 2 : 0) << problemi(controlla(m));
    }
    // Il comando scritto li' funziona: nel registro si aggiunge solo la conferma; a mano si scrive l'interruzione.
    const PacchettoInMemoria con_conferma = passo(registro, "correggi-interruzione", corse("CL-000001", kG), {"confermata da: mail del committente", "confermata il: 2027-02-01 17:40"}, "2027-02-01").m;
    C_E(giornata_testo(con_conferma, kG, "T-PROVA"), "NON SI FA");
    const PacchettoInMemoria scritta = ferma_corse(a_mano_, "CL-000001", kG, kG).m;
    C_E(giornata_testo(scritta, kG, "T-PROVA"), "NON SI FA");
}

// Se un calendario scritto a mano fa girare lo stesso la corsa interrotta, la corsa si fa (1a).
TEST(Annullate, NelDubbioLaCorsaSiFa) {
    const PacchettoInMemoria ferma = ferma_corse(mattina(), "CL-000001", kG, kG).m;
    const PacchettoInMemoria gira_lo_stesso = a_mano(ferma, "CAL-CL-000001", [](JsonDati& k) { k.erase("sospensioni"); });
    EXPECT_EQ(cosa_fa(gira_lo_stesso, kG, "T-PROVA"), cosa_fa(mattina(), kG, "T-PROVA"));
    NON_C_E(cosa_fa(gira_lo_stesso, kG, "T-PROVA"), "annullata");
}

// kzero turni: la corsa annullata resta nell'elenco, con e senza --data (S1).
TEST(Annullate, KzeroTurni) {
    const PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001;CL-000003", kG, kG1).m;
    const auto uno = [](const char* turno, const char* data = "") { return [=](auto& p) { p.turno = turno; if (*data) p.data = giorno(data); }; };
    C_E(elenco_turni(m, uno("T-PROVA")).uscita, "NON SI FA: 2 giornate (dal 2027-02-03 al 2027-02-04)");
    C_E(elenco_turni(m, uno("T-PROVA", kG)).uscita, "NON SI FA");
    C_E(elenco_turni(m, uno("T-SOLO", kG)).uscita, "C-CL-000003");
    NON_C_E(elenco_turni(m, uno("T-PROVA", kG2)).uscita, "NON SI FA");
    const JsonDati j = JsonDati::parse(elenco_turni(m, uno("T-SOLO"), true).uscita);
    EXPECT_EQ(j.at("turni").at(0).at("versioni").at(0).at("elementi").at(0).at("annullata"), JsonDati::parse(R"([{"stato":"non_si_fa","giorni":["2027-02-03","2027-02-04"]}])"));
    const PacchettoInMemoria tolta = ferma_corse(mattina(), "CL-000003", kG, kG, {"come si vede: tolta"}).m;
    C_E(elenco_turni(tolta, uno("T-SOLO", kG)).uscita, "NON SI FA: corsa delle 09:00 (C-CL-000003, Delle 9)");
}

// Tolta l'interruzione, ogni uscita e' identica a prima, in testo e in JSON.
TEST(Annullate, TolteTuttoComePrima) {
    const PacchettoInMemoria m = ferma_corse(azienda(mattina(), {{"come_si_vede", "tolta"}, {"orario_autista", "dopo"}, {"senza_corse", "non_viene"}}), "CL-000001;CL-000002;CL-000003;CL-000004", kG).m;
    const PacchettoInMemoria di_nuovo = azienda(rimetti(m, "CL-000001;CL-000002;CL-000003;CL-000004", kG).m, {{"come_si_vede", "tolta"}, {"orario_autista", "dopo"}, {"senza_corse", "non_viene"}});
    const PacchettoInMemoria prima = azienda(mattina(), {{"come_si_vede", "tolta"}, {"orario_autista", "dopo"}, {"senza_corse", "non_viene"}});
    for (const bool json : {false, true}) {
        for (const char* d : {kG, kG1, "2027-06-10"}) EXPECT_EQ(giornata(di_nuovo, d, json).uscita, giornata(prima, d, json).uscita);
        EXPECT_EQ(elenco_turni(di_nuovo, {}, json).uscita, elenco_turni(prima, {}, json).uscita);
        EXPECT_EQ(leggi(di_nuovo, "controlla", {}, json).uscita, leggi(prima, "controlla", {}, json).uscita);
        const auto ore = [](auto& p) { p.persona = "P-X"; p.dal = giorno(kG); p.al = giorno(kG2); };
        EXPECT_EQ(leggi(di_nuovo, "ore", ore, json).uscita, leggi(prima, "ore", ore, json).uscita);
    }
}

// Nel turno di un assistente non si dice "l'autista": e' "chi fa il turno" (M1). Nei turni degli autisti resta com'e'.
TEST(Annullate, IlTurnoDellAssistente) {
    const Passo p = ferma_corse(mattina(), "CL-000001", kG, kG, {"senza corse: non viene"});
    const std::string t = giornata_testo(p.m, kG, "T-ASSISTE");
    C_E(t, "NESSUNA CORSA: non serve presentarsi. Se la corsa torna, chi fa il turno non c'e'.");
    NON_C_E(t, "autista non");
    C_E(p.uscita, "nel turno T-ASSISTE non resta nessuna corsa: chi lo fa non viene, e se la corsa torna chi fa il turno non c'e'");
    C_E(rimetti(p.m, "CL-000001", kG).uscita, "  turno T-ASSISTE: chi fa il turno ha un foglio che dice di non presentarsi.\n");
    C_E(rimetti(ferma_corse(mattina(), "CL-000001", kG, kG).m, "CL-000001", kG).uscita,
        "  turno T-ASSISTE: chi fa il turno ha un foglio che dice NON SI FA.\n  turno T-PROVA: l'autista ha un foglio che dice NON SI FA.\n");
    C_E(elenco_turni(p.m, [](auto& q) { q.turno = "T-ASSISTE"; q.data = giorno(kG); }).uscita, "Se la corsa torna, chi fa il turno non c'e'.");
    // Un autista, con l'orario spostato.
    const Passo dopo = ferma_corse(mattina(), "CL-000001", kG, kG, {"orario autista: dopo"});
    C_E(giornata_testo(dopo.m, kG, "T-PROVA"), "ORARIO SPOSTATO: comincia alle 07:00 invece delle 05:40. Se la corsa torna, l'autista non c'e'.");
}
