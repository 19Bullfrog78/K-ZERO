// K-Zero - prove dei passi che rimettono una corsa annullata (K-048, correzioni C2, C3 e C4): si eseguono come sono scritti, tutte e due le strade, e la corsa deve girare in tutti i giorni.
// Un giorno gia' passato resta annullato com'era. Il motivo di un turno che non si puo' fare lo vede solo chi lo chiede. Dati inventati.
#include <cstdlib>
#include <iostream>
#include <random>

#include "ritorni_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::annullate;
using namespace kzero::prove::ritorni;

namespace {

// Un turno con una persona e un mezzo suoi (P-Q, ALFA-12), che puo' prendere una corsa della mattina; e un mezzo libero, ALFA-13.
PacchettoInMemoria con_un_altro_turno(PacchettoInMemoria m) {
    cambia(m, "mezzi.json", [](JsonDati& d) {
        for (const char* n : {"12", "13"}) {
            JsonDati v = per_codice_json(d["mezzi"], "ALFA-09");
            v["codice"] = std::string("ALFA-") + n;
            v["targa"] = std::string("AA 1") + n + " AA";
            d["mezzi"].push_back(v);
        }
    });
    PacchettoInMemoria x = turno_nuovo(m, "--turno T-ACCOGLIE --azienda ALFA --ruolo autista --dal 2026-09-14 --al 2027-06-10",
                                       {"calendario: CAL-LV-FER", "mezzo: ALFA-12", "inizio: F-STAZIONE", "fine: F-PRADELLO", "attivita: PULIZIA / F-STAZIONE / 05:30-05:40"});
    cambia(x, "persone.json", [](JsonDati& d) {
        JsonDati p = per_codice_json(d["persone"], "P-Y");
        p["codice"] = "P-Q";
        p["nome"] = "Inventato P-Q";
        d["persone"].push_back(p);
    });
    cambia(x, "servizi_fissi.json", [](JsonDati& d) { d["servizi_fissi"].push_back({{"codice", "SF-ACCOGLIE"}, {"turno", "T-ACCOGLIE"}, {"persona", "P-Q"}, {"calendario", "CAL-LV-FER"}}); });
    return x;
}
const std::map<std::string, std::string> kMezzo = {{"mezzo: ...", "mezzo: ALFA-13"}};

struct Caso {
    std::string quale;
    PacchettoInMemoria m;                      // con le corse ferme e il posto occupato
    std::string corse, dal;
    std::map<std::string, std::vector<std::string>> giorni;   // corsa, giorni occupati
    std::map<std::string, std::string> riempi = kMezzo;
};
// Le due strade fino in fondo. I passi sono una lista sola; ognuno c'e' una volta; mai un comando senza righe.
void fino_in_fondo(const Caso& c, const std::function<PacchettoInMemoria(PacchettoInMemoria, const std::string&)>& a_mano = {}) {
    const JsonDati j = uscita_del_ritorno(c.m, c.corse, c.dal.c_str());
    ASSERT_EQ(j.at("si_deve_fare_e_nessuno_la_fa").size(), c.giorni.size()) << c.quale << j.at("si_deve_fare_e_nessuno_la_fa").dump(1);
    for (const JsonDati& a : j.at("si_deve_fare_e_nessuno_la_fa")) EXPECT_EQ(a.at("giorni").get<Righe>(), c.giorni.at(a.at("corsa").get<std::string>())) << c.quale;
    const Righe passi = j.at("passi").get<Righe>();
    EXPECT_EQ(std::set<std::string>(passi.begin(), passi.end()).size(), passi.size()) << c.quale;
    static const std::regex senza_righe("kzero (?:cambia|correggi)-turno --turno \\S+(?: --dal \\S+ --al [0-9-]+| --versione [0-9]+)(?!, con \"|[0-9-])");
    for (const std::string& x : passi) EXPECT_FALSE(std::regex_search(x, senza_righe)) << c.quale << ": " << x;
    const Passo p = rimetti(c.m, c.corse, c.dal.c_str());
    for (const Strada s : {Strada::Libera, Strada::Oppure}) {
        const std::string quale = c.quale + (s == Strada::Libera ? ", liberando il posto" : ", l'altra strada");
        const PacchettoInMemoria fatto = segui(p.m, passi, s, c.riempi, "T-ACCOGLIE", a_mano);
        for (const auto& [corsa, giorni] : c.giorni) gira_davvero(c.m, fatto, corsa.c_str(), giorni, quale);
    }
}
Righe solo(const Righe& passi, const std::string& comincia) {
    Righe v;
    for (const std::string& x : passi)
        if (x.rfind(comincia, 0) == 0) v.push_back(x);
    return v;
}

}  // namespace

// a) Due giovedi', gli unici giorni di quel turno: un allarme solo, e l'azione li prende tutti e due. Poi due giovedi' su quattro: gli altri due non si toccano.
TEST(Passi, GiorniStaccati) {
    const PacchettoInMemoria base = con_un_altro_turno(mattina()), ferma = ferma_corse(base, "CL-000003", kG, "2027-02-12").m;
    const PacchettoInMemoria due = occupa_a_lungo(ferma, "2027-02-04", "2027-02-12", "ALFA-09", "T-ALTRO", "09:10-09:40", " --giorni giovedi");
    const Righe giorni = {"2027-02-04", "2027-02-11"};
    fino_in_fondo({"due giovedi'", due, "CL-000003", kG, {{"CL-000003", giorni}}});
    const Passo p = rimetti(due, "CL-000003", kG);
    EXPECT_EQ(p.uscita.rfind(kAttenzione3 + "il 2027-02-04, il 2027-02-11.\n  Resta ferma, DA RIORGANIZZARE: il mezzo ALFA-09 del turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), il 2027-02-04, il 2027-02-11.\n"
                                            "COME FARE, in ordine:\n  1. liberare il mezzo ALFA-09 dal turno T-ALTRO: kzero correggi-turno --turno T-ALTRO --versione 1, con \"mezzo: da assegnare\".\n", 0), 0u) << p.uscita;
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-04/2027-02-04; CL-000003 2027-02-11/2027-02-11");   // nel registro restano staccate
    // Ultimi, i comandi per rimetterla: uno per interruzione rimasta.
    EXPECT_EQ(solo(passi_del_ritorno(due, "CL-000003"), "poi "), (Righe{"poi rimettere la corsa CL-000003: kzero togli-interruzione --corse CL-000003 --dal 2027-02-04",
                                                                          "poi rimettere la corsa CL-000003: kzero togli-interruzione --corse CL-000003 --dal 2027-02-11"}));
    // Un turno di quattro giovedi', scritto mentre la corsa era ferma fino alla fine del mese; poi si ridanno solo i primi due.
    const PacchettoInMemoria mese = occupa_a_lungo(ferma_corse(base, "CL-000003", kG, "2027-02-26").m, "2027-02-04", "2027-02-26", "ALFA-09", "T-ALTRO", "09:10-09:40", " --giorni giovedi");
    const JsonDati j = JsonDati::parse(passo(mese, "correggi-interruzione", json(corse("CL-000003", kG)), {"dal: 2027-02-15"}, "2027-02-01").uscita);
    const Righe passi = j.at("passi").get<Righe>();
    ASSERT_FALSE(passi.empty()) << j.dump(1);
    EXPECT_EQ(passi[0], "liberare il mezzo ALFA-09 dal turno T-ALTRO: kzero cambia-turno --turno T-ALTRO --dal 2027-02-04 --al 2027-02-11, con \"mezzo: da assegnare\"");
    for (const Strada s : {Strada::Libera, Strada::Oppure}) {
        const PacchettoInMemoria fatto = segui(passo(mese, "correggi-interruzione", corse("CL-000003", kG), {"dal: 2027-02-15"}, "2027-02-01").m, passi, s, kMezzo);
        gira_davvero(mese, fatto, "CL-000003", giorni, "due giovedi' su quattro");
        EXPECT_FALSE(nella_giornata(fatto, "2027-02-18", "T-ALTRO").at("mezzo").is_null());
    }
}

// b) Due corse tenute dallo stesso turno la stessa mattina: due allarmi, un passo solo per liberare il posto; e se si danno a un altro turno, si tolgono insieme dal loro (il secondo comando sullo
// stesso giorno sarebbe rifiutato).
TEST(Passi, DueCorseDelloStessoTurno) {
    const PacchettoInMemoria ferme = ferma_corse(con_un_altro_turno(mattina()), "CL-000001;CL-000002", kG).m;
    const PacchettoInMemoria m = occupa_a_lungo(ferme, kG1, kG1, "ALFA-08", "T-ALTRO", "05:55-07:40");
    fino_in_fondo({"due corse", m, "CL-000001;CL-000002", kG, {{"CL-000001", {kG1}}, {"CL-000002", {kG1}}}});
    const Righe passi = passi_del_ritorno(m, "CL-000001;CL-000002");
    ASSERT_EQ(passi.size(), 4u) << JsonDati(passi).dump(1);
    EXPECT_EQ(solo(passi, "liberare").size(), 1u);
    ASSERT_EQ(solo(passi, "oppure").size(), 1u);
    C_E(passi[1], "oppure dare le corse CL-000001 e CL-000002 a un altro turno: prima toglierle dal turno T-PROVA (kzero cambia-turno --turno T-PROVA --dal 2027-02-04 --al 2027-02-04, con \"togli: VUOTO 05:50\" e ");
    C_E(passi[1], "con \"aggiungi corsa: C-CL-000001\" e \"aggiungi corsa: C-CL-000002\"");
    // In giorni diversi: ogni giorno le sue righe. La 06:03 il 4 e il 5, la 07:25 solo il 5; e quei due giorni sono tutti quelli di una versione del turno.
    PacchettoInMemoria versione_sua = passo_turno(con_un_altro_turno(mattina()), "cambia-turno", riga("--turno T-PROVA --dal 2027-02-04 --al 2027-02-05"), {"nota: due giorni"}, "2027-02-01").m;
    versione_sua = ferma_corse(versione_sua, "CL-000001;CL-000002", kG).m;
    versione_sua = occupa_a_lungo(versione_sua, kG1, kG1, "ALFA-08", "T-ALTRO", "05:55-06:30");
    versione_sua = occupa_a_lungo(versione_sua, kG2, kG2, "ALFA-08", "T-ALTRO2", "05:55-07:40");
    fino_in_fondo({"ogni giorno le sue", versione_sua, "CL-000001;CL-000002", kG, {{"CL-000001", {kG1, kG2}}, {"CL-000002", {kG2}}}});
    const Righe sue = solo(passi_del_ritorno(versione_sua, "CL-000001;CL-000002"), "oppure");
    ASSERT_EQ(sue.size(), 1u);
    // Il 5 le corse si danno via; il 4 T-PROVA ha ancora la 07:25: senza la 06:03 terrebbe il mezzo dalle 05:40 alle 08:04, e il comando sarebbe rifiutato. Quel giorno serve un altro mezzo.
    C_E(sue[0], "oppure dare le corse CL-000001 e CL-000002 a un altro turno, e dare un altro mezzo al turno T-PROVA (quel giorno non basta togliergli le corse CL-000001 e CL-000002: il mezzo gli serve anche prima "
                "e dopo): prima cambiare il turno T-PROVA (kzero cambia-turno --turno T-PROVA --dal 2027-02-04 --al 2027-02-04, con \"mezzo: ...\"; e kzero correggi-turno --turno T-PROVA --versione 2, con \"togli: "
                "VUOTO 05:50\" e ");
    C_E(sue[0], "), poi metterle nell'altro (kzero cambia-turno --turno ... --dal 2027-02-05 --al 2027-02-05, con ");
}

// c) La corsa cambia versione dentro i giorni occupati: l'allarme dice le due ore e i due codici, e ogni riga ha il codice di quel giorno.
TEST(Passi, LaCorsaCambiaVersione) {
    const auto dal_4 = [](const PacchettoInMemoria& m, const char* corsa, const char* orario) {
        return passo(m, "cambia-corsa-linea", [&](auto& p) { p.corsa = corsa; p.dal = giorno(kG1); }, {orario}, "2027-02-01").m;
    };
    // Il turno ha solo quella corsa: non puo' restare vuoto (kzero lo rifiuta), quindi l'altra strada e' un altro mezzo.
    PacchettoInMemoria m = dal_4(con_un_altro_turno(mattina()), "CL-000003", "orario: F-STAZIONE 09:05");
    m = passo_turno(m, "cambia-turno", riga("--turno T-SOLO --dal 2027-02-04"), {"togli: C-CL-000003", "aggiungi corsa: C-CL-000003-V2"}, "2027-02-01").m;
    m = occupa_a_lungo(ferma_corse(m, "CL-000003", "2027-02-02", kG2).m, "2027-02-02", kG2);
    const Righe quattro = {"2027-02-02", "2027-02-03", "2027-02-04", "2027-02-05"};
    fino_in_fondo({"solo lei", m, "CL-000003", "2027-02-02", {{"CL-000003", quattro}}});
    const Passo p = rimetti(m, "CL-000003", "2027-02-02");
    C_E(p.uscita, "ATTENZIONE: la corsa CL-000003 \"Delle 9\" delle 09:00 (C-CL-000003, dal 2027-02-02 al 2027-02-03 (2 giornate)) e delle 09:05 (C-CL-000003-V2, dal 2027-02-04 al 2027-02-05 (2 giornate)) SI DEVE "
                  "FARE e nessuno la fa, dal 2027-02-02 al 2027-02-05 (4 giornate).");
    const JsonDati a = uscita_del_ritorno(m, "CL-000003", "2027-02-02").at("si_deve_fare_e_nessuno_la_fa").at(0);
    EXPECT_EQ(a.at("elementi"), JsonDati::parse(R"([{"elemento":"C-CL-000003","ora":"09:00","giorni":["2027-02-02","2027-02-03"]},{"elemento":"C-CL-000003-V2","ora":"09:05","giorni":["2027-02-04","2027-02-05"]}])"));
    const Righe solo_lei = solo(passi_del_ritorno(m, "CL-000003", "2027-02-02"), "oppure");
    ASSERT_EQ(solo_lei.size(), 1u);
    EXPECT_EQ(solo_lei[0], "oppure dare un altro mezzo al turno T-SOLO, che in quei giorni ha solo la corsa CL-000003: kzero cambia-turno --turno T-SOLO --dal 2027-02-02 --al 2027-02-03, con \"mezzo: ...\"; e kzero "
                           "cambia-turno --turno T-SOLO --dal 2027-02-04 --al 2027-02-05, con \"mezzo: ...\"");
    // Il turno ha anche altro, e tutte e due le versioni insieme: si da' la corsa, ogni giorno con il suo codice; il viaggio a vuoto che serve a tutte e due resta agli altri giorni.
    PacchettoInMemoria n = dal_4(con_un_altro_turno(mattina()), "CL-000002", "orario: F-STAZIONE 07:26");
    n = nel_turno(n, "T-PROVA", [](JsonDati& t) {
        JsonDati& e = versione(t, 1)["elementi"];
        e.insert(e.begin() + 6, JsonDati{{"corsa", "C-CL-000002-V2"}});
        for (JsonDati& x : e)
            if (x.contains("serve_a") && x.at("serve_a") == JsonDati{"C-CL-000002"}) x["serve_a"] = {"C-CL-000002", "C-CL-000002-V2"};
    });
    n = occupa_a_lungo(ferma_corse(n, "CL-000002", "2027-02-02", kG2).m, "2027-02-02", kG2, "ALFA-08", "T-ALTRO", "07:20-07:40");
    fino_in_fondo({"con altro", n, "CL-000002", "2027-02-02", {{"CL-000002", quattro}}});
    const Righe due = solo(passi_del_ritorno(n, "CL-000002", "2027-02-02"), "oppure");
    ASSERT_EQ(due.size(), 1u);
    C_E(due[0], "(kzero cambia-turno --turno T-PROVA --dal 2027-02-02 --al 2027-02-03, con \"sostituisci VUOTO 07:10: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:10-07:18 / km vuoti 1 / serve a "
                "C-CL-000002-V2\" e \"togli: C-CL-000002\" e ");
    C_E(due[0], "; e kzero cambia-turno --turno T-PROVA --dal 2027-02-04 --al 2027-02-05, con \"sostituisci VUOTO 07:10: ");
    C_E(due[0], "(kzero cambia-turno --turno ... --dal 2027-02-02 --al 2027-02-03, con \"aggiungi corsa: C-CL-000002\"; e kzero cambia-turno --turno ... --dal 2027-02-04 --al 2027-02-05, con \"aggiungi corsa: "
                "C-CL-000002-V2\")");
}

// Due cause diverse in due giorni diversi: il mezzo un giorno, l'autista un altro. Un allarme, due cause, ogni azione con i suoi giorni; l'altra strada li prende tutti e due.
TEST(Passi, DueCauseInDueGiorni) {
    PacchettoInMemoria m = ferma_corse(con_un_altro_turno(mattina()), "CL-000002", kG).m;
    m = occupa_a_lungo(m, kG1, kG1, "ALFA-08", "T-ALTRO", "07:20-07:40");
    m = assegna(occupa_a_lungo(m, "2027-02-09", "2027-02-09", "ALFA-13", "T-ALTRO2", "07:20-07:40"), "2027-02-09", "T-ALTRO2", "P-X");
    const auto a_mano = [](PacchettoInMemoria x, const std::string& passo_) {
        EXPECT_EQ(passo_, "liberare la persona dal turno T-ALTRO2: cambiare l'assegnazione del 2027-02-09 per il turno T-ALTRO2 (assegnazioni.json: kzero esporta, la modifica, kzero richiudi), con un'altra persona");
        cambia(x, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].back()["persona"] = "P-Z"; });
        return x;
    };
    fino_in_fondo({"due cause", m, "CL-000002", kG, {{"CL-000002", {kG1, "2027-02-09"}}}}, a_mano);
    const JsonDati a = uscita_del_ritorno(m, "CL-000002").at("si_deve_fare_e_nessuno_la_fa").at(0);
    EXPECT_EQ(a.at("da_riorganizzare").at("perche"), JsonDati({"il mezzo ALFA-08 del turno T-PROVA e' nel turno T-ALTRO (07:20-07:40), il 2027-02-04", "chi fa il turno T-PROVA e' nel turno T-ALTRO2 (07:20-07:40), il 2027-02-09"}));
    // Lo stesso con un turno che ha solo quella corsa: un altro mezzo un giorno, un'altra persona l'altro.
    PacchettoInMemoria n = occupa_a_lungo(ferma_corse(con_un_altro_turno(mattina()), "CL-000003", kG).m, kG1, kG1);
    n = assegna(occupa_a_lungo(n, "2027-02-09", "2027-02-09", "ALFA-13", "T-ALTRO2"), "2027-02-09", "T-ALTRO2", "P-Y");
    const Righe oppure = solo(passi_del_ritorno(n, "CL-000003"), "oppure");
    ASSERT_EQ(oppure.size(), 1u);
    EXPECT_EQ(oppure[0], "oppure dare un altro mezzo al turno T-SOLO, che quel giorno ha solo la corsa CL-000003: kzero cambia-turno --turno T-SOLO --dal 2027-02-04 --al 2027-02-04, con \"mezzo: ...\"; e dare "
                         "un'altra persona al turno T-SOLO, che quel giorno ha solo la corsa CL-000003: scrivere un'assegnazione del 2027-02-09 per il turno T-SOLO (assegnazioni.json: kzero esporta, la modifica, "
                         "kzero richiudi)");
    const auto altra_persona = [](PacchettoInMemoria x, const std::string& passo_) {
        if (passo_.rfind("oppure", 0) == 0) return assegna(x, "2027-02-09", "T-SOLO", "P-W");
        cambia(x, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].back()["persona"] = "P-Z"; });
        return x;
    };
    fino_in_fondo({"due cause, solo lei", n, "CL-000003", kG, {{"CL-000003", {kG1, "2027-02-09"}}}}, altra_persona);
}

// Una corsa divisa tra due autisti: a un altro turno va solo il pezzo del turno occupato. E un pezzo che nessuno ha si mette in un turno, con il comando intero.
TEST(Passi, UnPezzoDellaCorsa) {
    const PacchettoInMemoria ferma = ferma_corse(con_un_altro_turno(mattina()), "CL-000004", kG).m;
    // T-DUE ha solo quel pezzo: un'attivita' in piu', cosi' si puo' dare via.
    PacchettoInMemoria m = nel_turno(ferma, "T-DUE", [](JsonDati& t) { versione(t, 1)["elementi"].push_back({{"attivita", "PULIZIA"}, {"luogo", "F-PRADELLO"}, {"dalle", "10:40"}, {"alle", "10:50"}}); });
    m = nel_turno(m, "T-DUE", [](JsonDati& t) { versione(t, 1)["mezzo"]["codice"] = "ALFA-09"; });
    m = occupa_a_lungo(m, kG1, kG1, "ALFA-09", "T-ALTRO", "10:22-10:30");
    fino_in_fondo({"il pezzo", m, "CL-000004", kG, {{"CL-000004", {kG1}}}});
    const Righe passi = passi_del_ritorno(m, "CL-000004");
    ASSERT_EQ(solo(passi, "oppure").size(), 1u) << JsonDati(passi).dump(1);
    C_E(solo(passi, "oppure")[0], "con \"aggiungi corsa: C-CL-000004 / da F-CASTELROVO-ALTO / a F-PRADELLO\"");
    // Il pezzo tolto da T-DUE mentre la corsa era ferma.
    const PacchettoInMemoria senza = passo_turno(ferma, "cambia-turno", riga("--turno T-DUE --dal 2027-02-04 --al 2027-02-05"), {"togli: C-CL-000004", "aggiungi attivita: RISERVA / F-CASTELROVO-ALTO / 10:00-10:05"},
                                                 "2027-02-01").m;
    const Righe manca = passi_del_ritorno(senza, "CL-000004");
    ASSERT_EQ(manca.size(), 2u);
    EXPECT_EQ(manca[0], "mettere in un turno la corsa CL-000004: kzero cambia-turno --turno ... --dal 2027-02-04 --al 2027-02-05, con \"aggiungi corsa: C-CL-000004 / da F-CASTELROVO-ALTO / a F-PRADELLO\"");
    gira_davvero(senza, segui(rimetti(senza, "CL-000004", kG).m, manca, Strada::Libera, {}, "T-ACCOGLIE"), "CL-000004", {kG1, kG2}, "il pezzo che manca");
}

// La corsa in due turni: si toglie da uno, quello che non resterebbe vuoto.
TEST(Passi, LaCorsaInDueTurni) {
    const PacchettoInMemoria m = passo_turno(ferma_corse(con_un_altro_turno(mattina()), "CL-000003", kG).m, "cambia-turno", riga("--turno T-ACCOGLIE --dal 2027-02-04 --al 2027-02-05"),
                                             {"aggiungi corsa: C-CL-000003"}, "2027-02-01").m;
    const Righe passi = passi_del_ritorno(m, "CL-000003");
    ASSERT_EQ(passi.size(), 2u) << JsonDati(passi).dump(1);
    C_E(passi[0], "lasciare la corsa CL-000003 solo nel turno T-SOLO: kzero correggi-turno --turno T-ACCOGLIE --versione 2, con \"togli: C-CL-000003\"");
    gira_davvero(m, segui(rimetti(m, "CL-000003", kG).m, passi, Strada::Libera), "CL-000003", {kG1, kG2}, "due turni");
}

// Due corse tenute ferme dallo stesso turno per due motivi: una perche' lui ha il suo mezzo, l'altra perche' alla sua ora lui ha un'altra cosa. Le azioni sullo stesso turno e lo stesso giorno
// stanno in un comando solo: due di fila si rifiuterebbero.
TEST(Passi, DueAzioniSulloStessoTurno) {
    PacchettoInMemoria m = ferma_corse(con_un_altro_turno(mattina()), "CL-000003;CL-000004", kG, kG).m;
    // T-NUOVO ha la corsa delle 09:00, tolta a T-SOLO e scritta anche li'; con il mezzo di T-UNO.
    m = turno_nuovo(m, "--turno T-NUOVO --azienda ALFA --ruolo autista --dal 2027-02-03 --al 2027-02-03",
                    {"calendario: CAL-FERIALI", "mezzo: ALFA-10", "inizio: F-STAZIONE", "fine: F-STAZIONE", "corsa: C-CL-000003", "attivita: PULIZIA / F-STAZIONE / 10:05-10:15"});
    const Righe passi = passi_del_ritorno(m, "CL-000003;CL-000004");
    const Righe suoi = [&] {
        Righe v;
        for (const std::string& x : passi)
            if (x.find("--turno T-NUOVO") != std::string::npos) v.push_back(x);
        return v;
    }();
    ASSERT_EQ(suoi.size(), 1u) << JsonDati(passi).dump(1);
    EXPECT_EQ(suoi[0], "lasciare la corsa CL-000003 solo nel turno T-SOLO e liberare il mezzo ALFA-10 dal turno T-NUOVO: kzero correggi-turno --turno T-NUOVO --versione 1, con \"togli: "
                       "C-CL-000003\" e \"mezzo: da assegnare\"");
    const PacchettoInMemoria fatto = segui(rimetti(m, "CL-000003;CL-000004", kG).m, passi, Strada::Libera);
    gira_davvero(m, fatto, "CL-000003", {kG}, "due azioni");
    gira_davvero(m, fatto, "CL-000004", {kG}, "due azioni");
}

// Il turno della corsa e' cambiato (ha un'altra cosa alla stessa ora) e in piu' il suo mezzo e' occupato, tra la corsa e quello che c'e' dopo. Dare via la corsa non basta: serve un altro mezzo, e
// siccome la corsa resta li' va tolta anche l'altra cosa. In un comando solo.
TEST(Passi, IlTurnoCambiatoEIlMezzoOccupato) {
    PacchettoInMemoria m = ferma_corse(con_un_altro_turno(mattina()), "CL-000001", kG).m;
    m = passo_turno(m, "cambia-turno", riga("--turno T-PROVA --dal 2027-02-04 --al 2027-02-05"), {"aggiungi attivita: PULIZIA / F-STAZIONE / 06:05-06:20"}, "2027-02-01").m;
    m = occupa_a_lungo(m, kG1, kG1, "ALFA-08", "T-ALTRO", "06:45-07:05");
    fino_in_fondo({"cambiato e occupato", m, "CL-000001", kG, {{"CL-000001", {kG1, kG2}}}});
    const Righe passi = passi_del_ritorno(m, "CL-000001");
    ASSERT_EQ(solo(passi, "oppure").size(), 1u) << JsonDati(passi).dump(1);
    C_E(solo(passi, "oppure")[0], ", e dare un altro mezzo al turno T-PROVA (quel giorno non basta togliergli la corsa CL-000001: il mezzo gli serve anche prima e dopo) e togliere l'altra cosa dal turno T-PROVA: ");
    C_E(solo(passi, "oppure")[0], "--dal 2027-02-04 --al 2027-02-04, con \"mezzo: ...\" e \"togli: PULIZIA 06:05\"");
}

// A caso, con semi fissi: corse, turni che occupano la persona o il mezzo in giorni a caso, turni cambiati mentre la corsa era ferma. Seguendo i passi come sono scritti, per tutte e due le strade,
// ogni corsa gira in tutti i giorni dell'allarme.
class PassiACaso : public ::testing::TestWithParam<int> {};
TEST_P(PassiACaso, ArrivanoInFondo) {
    std::mt19937 caso(static_cast<std::uint32_t>(480 + GetParam()));
    const auto n = [&](int quanti) { return static_cast<int>(caso() % static_cast<std::uint32_t>(quanti)); };
    // Persone e mezzi liberi, uno per ogni volta che un passo ne chiede uno; e un turno che accoglie per ogni corsa data via.
    PacchettoInMemoria base = con_un_altro_turno(mattina());
    cambia(base, "mezzi.json", [](JsonDati& d) {
        for (int k = 20; k < 32; ++k) {
            JsonDati v = per_codice_json(d["mezzi"], "ALFA-09");
            v["codice"] = "ALFA-" + std::to_string(k);
            v["targa"] = "AA 2" + std::to_string(k) + " AA";
            d["mezzi"].push_back(v);
        }
    });
    cambia(base, "persone.json", [](JsonDati& d) {
        for (int k = 20; k < 32; ++k) {
            JsonDati v = per_codice_json(d["persone"], "P-Y");
            v["codice"] = "P-L" + std::to_string(k);
            v["nome"] = "Inventato L" + std::to_string(k);
            d["persone"].push_back(v);
        }
    });
    int libero = 20;
    const auto prossimo = [&] { return std::to_string(libero++); };
    for (const char* x : {"T-ACCOGLIE-A", "T-ACCOGLIE-B", "T-ACCOGLIE-C"}) {
        const std::string k = prossimo();
        base = turno_nuovo(base, std::string("--turno ") + x + " --azienda ALFA --ruolo autista --dal 2026-09-14 --al 2027-06-10",
                           {"calendario: CAL-LV-FER", "mezzo: ALFA-" + k, "inizio: F-STAZIONE", "fine: F-PRADELLO", "attivita: PULIZIA / F-STAZIONE / 05:30-05:40"});
        cambia(base, "servizi_fissi.json", [&](JsonDati& d) { d["servizi_fissi"].push_back({{"codice", std::string("SF-") + x}, {"turno", x}, {"persona", "P-L" + k}, {"calendario", "CAL-LV-FER"}}); });
    }
    // Le corse ferme.
    std::string quali;
    for (int k = 1; k <= 4; ++k)
        if (n(3)) quali += (quali.empty() ? "CL-00000" : ";CL-00000") + std::to_string(k);
    if (quali.empty()) quali = "CL-000001;CL-000003";
    PacchettoInMemoria m = ferma_corse(base, quali, kG, n(2) ? "2027-02-19" : "").m;
    struct Turno {
        const char *codice, *mezzo, *persona;
        std::vector<const char*> ore;
    };
    const std::vector<Turno> turni = {{"T-PROVA", "ALFA-08", "P-X", {"05:55-06:30", "05:55-07:05", "05:55-07:40", "07:20-07:40"}}, {"T-SOLO", "ALFA-09", "P-Y", {"09:10-09:40", "08:50-09:05"}},
                                      {"T-UNO", "ALFA-10", "P-Z", {"09:50-10:10"}}, {"T-DUE", "ALFA-11", "P-W", {"10:22-10:30"}}};
    const auto un_giorno = [&] { return giorno(kG) + n(17); };
    int scritti = 0;
    for (int k = 0; k < 7; ++k) {
        const Turno& t = turni[static_cast<std::size_t>(n(4))];
        const Day a = un_giorno(), b = a + n(12);
        const std::string dal = text_from_day(a), al = text_from_day(b), ore_ = t.ore[static_cast<std::size_t>(n(static_cast<int>(t.ore.size())))], codice = "T-OCCUPA-" + std::to_string(k);
        const std::string giorni = std::vector<std::string>{"", "", " --giorni giovedi", " --giorni martedi,venerdi"}[static_cast<std::size_t>(n(4))];
        try {
            if (const int come = n(5); come == 0) {   // un'altra cosa nello stesso turno, alla stessa ora
                m = passo_turno(m, "cambia-turno", riga(std::string("--turno ") + t.codice + " --dal " + dal + " --al " + al + giorni), {"aggiungi attivita: PULIZIA / F-STAZIONE / " + ore_}, "2027-02-01").m;
            } else {
                const bool persona = come < 3;
                PacchettoInMemoria x = m;
                if (persona)
                    cambia(x, "servizi_fissi.json", [&](JsonDati& d) { d["servizi_fissi"].push_back({{"codice", "SF-" + codice}, {"turno", codice}, {"persona", t.persona}, {"calendario", "CAL-LV-FER"}}); });
                const std::string mezzo = persona ? "ALFA-" + std::to_string(libero) : t.mezzo;
                // Il servizio fisso vuole il turno: prima il turno, poi chi lo fa.
                PacchettoInMemoria y = occupa_a_lungo(m, dal.c_str(), al.c_str(), mezzo.c_str(), codice.c_str(), ore_, giorni);
                if (persona) {
                    y.file["servizi_fissi.json"] = x.file.at("servizi_fissi.json");
                    if (controlla(y).errori_nei_dati) continue;   // quella persona, quel giorno, ha un turno vero
                    ++libero;
                }
                m = y;
            }
            ++scritti;
        } catch (const kzero::api::ErroreKZero&) {   // il posto non e' libero, o quei giorni il turno non c'e'
        }
    }
    ASSERT_EQ(controlla(m).errori_nei_dati, 0) << problemi(controlla(m));
    const JsonDati j = uscita_del_ritorno(m, quali);
    const Righe passi = j.at("passi").get<Righe>();
    if (std::getenv("KZERO_VEDI")) std::cout << GetParam() << " scritti " << scritti << " allarmi " << j.at("si_deve_fare_e_nessuno_la_fa").size() << "\n" << JsonDati(passi).dump(1) << "\n";
    if (passi.empty()) return;
    // I passi a mano: nelle assegnazioni di quei giorni una persona libera, o un mezzo libero.
    const auto a_mano = [&](PacchettoInMemoria x, const std::string& passo_) {
        static const std::regex tratto("([^;:]*(?:assegnazione|assegnazioni)[^;]*?per il turno ([A-Z0-9-]+))"), data_("(dal )?([0-9]{4}-[0-9]{2}-[0-9]{2})(?: al ([0-9]{4}-[0-9]{2}-[0-9]{2}))?");
        for (std::sregex_iterator i(passo_.begin(), passo_.end(), tratto), fine; i != fine; ++i) {
            const std::string turno = (*i)[2], prima = passo_.substr(0, static_cast<std::size_t>(i->position()));
            const bool mezzo = prima.rfind("mezzo") != std::string::npos && (prima.rfind("persona") == std::string::npos || prima.rfind("mezzo") > prima.rfind("persona"));
            const std::string k = prossimo(), dentro = (*i)[1];
            std::set<std::string> giorni;
            for (std::sregex_iterator g(dentro.begin(), dentro.end(), data_); g != fine; ++g) {
                const Day a = giorno((*g)[2].str().c_str()), b = (*g)[3].matched ? giorno((*g)[3].str().c_str()) : a;
                for (Day d = a; d <= b; ++d)
                    if (DelGiorno(x, text_from_day(d).c_str()).turno(turno)) giorni.insert(text_from_day(d));
            }
            cambia(x, "assegnazioni.json", [&](JsonDati& d) {
                for (const std::string& g : giorni) {
                    JsonDati* sua = nullptr;
                    for (JsonDati& a : d["assegnazioni"])
                        if (a.at("data") == g && a.at("turno") == turno) sua = &a;
                    if (!sua) {
                        d["assegnazioni"].push_back({{"data", g}, {"turno", turno}});
                        sua = &d["assegnazioni"].back();
                    }
                    (*sua)[mezzo ? "mezzo" : "persona"] = (mezzo ? "ALFA-" : "P-L") + k;
                }
            });
        }
        return x;
    };
    const Passo p = rimetti(m, quali, kG);
    const int liberi_da_qui = libero;
    for (const Strada s : {Strada::Libera, Strada::Oppure}) {
        libero = liberi_da_qui;
        const std::string quale = "seme " + std::to_string(GetParam()) + (s == Strada::Libera ? ", liberando il posto" : ", l'altra strada") + "\n" + JsonDati(passi).dump(1);
        const std::map<std::string, std::string> riempi = {{"mezzo: ...", "mezzo: ALFA-13"}};
        PacchettoInMemoria fatto;
        ASSERT_NO_THROW(fatto = segui(p.m, passi, s, riempi, "T-ACCOGLIE-A;T-ACCOGLIE-B;T-ACCOGLIE-C", a_mano)) << quale;
        for (const JsonDati& a : j.at("si_deve_fare_e_nessuno_la_fa")) gira_davvero(m, fatto, a.at("corsa").get<std::string>().c_str(), a.at("giorni").get<Righe>(), quale);
        if (HasFailure()) return;
    }
}
INSTANTIATE_TEST_SUITE_P(Semi, PassiACaso, ::testing::Range(0, std::getenv("KZERO_SEMI") ? std::atoi(std::getenv("KZERO_SEMI")) : 8));

// --- C2: i giorni gia' passati -----------------------------------------------------------------------------------------------------------------

// Un giorno prima di --data che non puo' tornare resta annullato com'era, senza allarme; l'uscita dice chi teneva il posto. Lo stesso per togli, chiudi e correggi.
TEST(Passati, RestanoAnnullatiSenzaAllarme) {
    const PacchettoInMemoria m = occupa_a_lungo(ferma_corse(mattina(), "CL-000003", "2027-02-01", "2027-02-10", {"orario autista: dopo"}).m, kG, kG);
    const std::string detto = "Resta annullata, com'era, la corsa CL-000003 \"Delle 9\" delle 09:00, il 2027-02-03: e' un giorno gia' passato, e non puo' tornare. Il suo posto: il mezzo ALFA-09 del turno T-SOLO e' nel "
                              "turno T-ALTRO (09:10-09:40), il 2027-02-03.\n";
    struct Comando {
        const char* nome;
        Cambia f;
        Righe righe;
        std::size_t ferme;   // giorni che restano fermi
    };
    const std::vector<Comando> comandi = {{"togli-interruzione", corse("CL-000003", "2027-02-01"), {}, 1}, {"correggi-interruzione", corse("CL-000003", "2027-02-01"), {"dal: 2027-02-04"}, 6}};
    for (const Comando& c : comandi) {
        const Passo p = passo(m, c.nome, c.f, c.righe, "2027-02-05");
        C_E(p.uscita, detto) << c.nome;
        NON_C_E(p.uscita, "SI DEVE FARE");
        NON_C_E(p.uscita, "COME FARE");
        EXPECT_EQ(allarmi(p.m), "") << c.nome;
        EXPECT_EQ(giorni_fermi(p.m, "CL-000003").size(), c.ferme) << c.nome;
        EXPECT_EQ(controlla(p.m).quanti("K-CTR-260"), 0) << c.nome;
        EXPECT_EQ(controlla(p.m).errori_nei_dati, 0) << c.nome << problemi(controlla(p.m));
        // Com'era: il motivo, la conferma, le scelte. Cambiano solo le date, e si dice.
        const JsonDati i = corsa_json(p.m, "CL-000003").at("interruzioni").at(0), era = corsa_json(m, "CL-000003").at("interruzioni").at(0);
        EXPECT_EQ(i.at("dal"), kG) << c.nome;
        EXPECT_EQ(i.at("al"), kG) << c.nome;
        for (const char* k : {"motivo", "conferma", "decisa_da", "orario_autista", "scritta"}) EXPECT_EQ(i.at(k), era.at(k)) << c.nome << " " << k;
        EXPECT_FALSE(i.contains("da_riorganizzare")) << c.nome;
        const std::string g = giornata_testo(p.m, kG, "T-SOLO");
        C_E(g, "NON SI FA: corsa C-CL-000003");
        NON_C_E(leggi(p.m, "giornata", [](auto& q) { q.data = giorno(kG); }).uscita, "DA RIORGANIZZARE");
        const JsonDati j = JsonDati::parse(passo(m, c.nome, json(c.f), c.righe, "2027-02-05").uscita);
        EXPECT_EQ(j.at("si_deve_fare_e_nessuno_la_fa"), JsonDati::array()) << c.nome;
        EXPECT_EQ(j.at("restano_annullate"), JsonDati::parse(R"([{"corsa":"CL-000003","nome":"Delle 9","giorni":["2027-02-03"],"elementi":[{"elemento":"C-CL-000003","ora":"09:00","giorni":["2027-02-03"]}],
            "perche":["il mezzo ALFA-09 del turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), il 2027-02-03"]}])")) << c.nome;
        EXPECT_EQ(j.at("interruzioni").back().at("stato"), "resta_annullata") << c.nome;
    }
    // chiudi-interruzione vuole un'interruzione aperta.
    const PacchettoInMemoria aperta = occupa_a_lungo(ferma_corse(mattina(), "CL-000003", "2027-02-01").m, kG, kG);
    const Passo chiusa = passo(aperta, "chiudi-interruzione", corse("CL-000003", "2027-02-01", "2027-02-02"), {}, "2027-02-05");
    C_E(chiusa.uscita, detto);
    EXPECT_EQ(allarmi(chiusa.m), "");
    EXPECT_EQ(giorni_fermi(chiusa.m, "CL-000003"), (std::set<std::string>{"2027-02-01", "2027-02-02", kG}));
    C_E(chiusa.uscita, "Tornano i giorni liberi; quelli gia' passati in cui il posto era occupato restano annullati (vedi sotto).");
}

// Il giorno di --data non e' passato; un periodo occupato a cavallo si divide li'.
TEST(Passati, IlGiornoDellaDataNonEPassato) {
    const PacchettoInMemoria uno = occupa_a_lungo(ferma_corse(mattina(), "CL-000003", "2027-02-01", "2027-02-10").m, kG, kG);
    EXPECT_EQ(allarmi(rimetti(uno, "CL-000003", "2027-02-01", kG).m), "CL-000003 2027-02-03/2027-02-03");
    EXPECT_EQ(allarmi(rimetti(uno, "CL-000003", "2027-02-01", kG1).m), "");
    const PacchettoInMemoria lungo = occupa_a_lungo(ferma_corse(mattina(), "CL-000003", "2027-02-01", "2027-02-12").m, kG, "2027-02-09");
    const Passo p = rimetti(lungo, "CL-000003", "2027-02-01", kG2);
    EXPECT_EQ(allarmi(p.m), "CL-000003 2027-02-05/2027-02-09");
    EXPECT_EQ(giorni_fermi(p.m, "CL-000003"), (std::set<std::string>{kG, kG1, kG2, "2027-02-08", "2027-02-09"}));
    EXPECT_EQ(corsa_json(p.m, "CL-000003").at("interruzioni").size(), 2u);
    C_E(p.uscita, kAttenzione3 + "dal 2027-02-05 al 2027-02-09 (3 giornate).");
    C_E(p.uscita, "Resta annullata, com'era, la corsa CL-000003 \"Delle 9\" delle 09:00, dal 2027-02-03 al 2027-02-04 (2 giornate): sono giorni gia' passati, e non puo' tornare.");
    C_E(p.uscita, "Tornano i giorni liberi; quelli occupati restano da riorganizzare (vedi sopra); quelli gia' passati in cui il posto era occupato restano annullati (vedi sotto).");
    torna_bene(lungo, p, "a cavallo");
}

// Un allarme gia' scritto resta anche quando il suo giorno passa: quella corsa si doveva fare. Liberato il posto, si rimette.
TEST(Passati, UnAllarmeGiaScrittoResta) {
    const PacchettoInMemoria m = rimetti(occupa_a_lungo(ferma_corse(mattina(), "CL-000003", kG).m, kG1, kG1), "CL-000003", kG).m;
    ASSERT_EQ(allarmi(m), "CL-000003 2027-02-04/2027-02-04");
    const Passo dopo = rimetti(m, "CL-000003", kG1, "2027-02-10");
    EXPECT_EQ(allarmi(dopo.m), "CL-000003 2027-02-04/2027-02-04");
    EXPECT_EQ(controlla(dopo.m).quanti("K-CTR-260"), 1);
    C_E(dopo.uscita, kAttenzione3 + "il 2027-02-04.");
    NON_C_E(dopo.uscita, "Resta annullata");
    // La data dell'allarme e' quella di quando e' stato scritto.
    EXPECT_EQ(corsa_json(dopo.m, "CL-000003").at("interruzioni").at(0).at("da_riorganizzare").at("data"), "2027-02-01");
    const PacchettoInMemoria libero = passo_turno(m, "correggi-turno", riga("--turno T-ALTRO --versione 1"), {"mezzo: da assegnare"}, "2027-02-10").m;
    EXPECT_EQ(allarmi(rimetti(libero, "CL-000003", kG1, "2027-02-10").m), "");
}

// Solo giorni passati, e nessuno puo' tornare: il comando non farebbe niente, e lo dice.
TEST(Passati, SoloPassatiENessunoTorna) {
    const PacchettoInMemoria m = occupa_a_lungo(ferma_corse(mattina(), "CL-000003", kG, kG).m, kG, kG);
    const std::string e = errore([&] { rimetti(m, "CL-000003", kG, kG2); });
    C_E(e, "K-ERR-076: Linee non scritte: nessuno di quei giorni puo' tornare. Resta annullata, com'era, la corsa CL-000003");
    C_E(e, "il mezzo ALFA-09 del turno T-SOLO e' nel turno T-ALTRO (09:10-09:40), il 2027-02-03. Niente e' cambiato.");
}

// Togliere un'interruzione che ha giorni gia' passati e liberi: tornano come se la corsa si fosse fatta. L'anteprima dice come lasciarli annullati, con un comando per ogni insieme di
// interruzioni uguali; una gia' finita basta non toglierla.
TEST(Passati, ComeLasciarliAnnullati) {
    PacchettoInMemoria m = ferma_corse(mattina(), "CL-000001;CL-000002", "2027-02-01", "2027-02-10").m;
    m = ferma_corse(m, "CL-000003", "2027-02-01").m;                // aperta
    m = ferma_corse(m, "CL-000004", "2027-02-01", "2027-02-02").m;   // gia' finita
    const std::string quali = "CL-000001;CL-000002;CL-000003;CL-000004";
    const auto anteprima = [&](const char* data, bool in_json) {
        kzero::api::Parametri p = par(data);
        corse(quali, "2027-02-01")(p);
        if (in_json) p.formato = kzero::api::Formato::Json;
        return kzero::api::linea_su(*kzero::api::trova_comando("togli-interruzione"), p, lettura(m), {}, false).uscita.uscita;
    };
    const auto da_json = [&](const char* data) { return JsonDati::parse(anteprima(data, true)).at("per_lasciare_annullati_i_giorni_passati"); };
    C_E(anteprima(kG2, false), "Attenzione: cambiano anche giorni gia' passati alla data del comando (2027-02-05): 4 giornate, dal 2027-02-01 al 2027-02-04.\n"
                  "Quei giorni tornano come se la corsa si fosse fatta. Per lasciarli annullati, al posto di questo comando: kzero correggi-interruzione --corse \"CL-000001;CL-000002\" --dal 2027-02-01, con "
                  "\"al: 2027-02-04\"; e kzero correggi-interruzione --corse \"CL-000003\" --dal 2027-02-01, con \"al: 2027-02-04\"; e l'interruzione della corsa CL-000004 e' gia' finita: basta non toglierla.\n");
    EXPECT_EQ(da_json(kG2).size(), 3u);
    // I comandi, come sono scritti: i giorni passati restano annullati, da --data in poi la corsa gira.
    PacchettoInMemoria fatto = m;
    for (const char* c : {"CL-000001;CL-000002", "CL-000003"}) fatto = passo(fatto, "correggi-interruzione", corse(c, "2027-02-01"), {"al: 2027-02-04"}, kG2).m;
    for (const char* c : {"CL-000001", "CL-000002", "CL-000003"}) EXPECT_EQ(giorni_fermi(fatto, c), (std::set<std::string>{"2027-02-01", "2027-02-02", kG, kG1})) << c;
    EXPECT_EQ(giorni_fermi(fatto, "CL-000004"), (std::set<std::string>{"2027-02-01", "2027-02-02"}));
    // Senza giorni passati, a cose fatte, o con altri comandi, non si dice.
    NON_C_E(anteprima("2027-02-01", false), "Per lasciarli annullati");
    EXPECT_EQ(da_json("2027-02-01"), JsonDati::array());
    NON_C_E(rimetti(m, quali, "2027-02-01", kG2).uscita, "Per lasciarli annullati");   // scritto: e' tardi
    NON_C_E(passo(m, "correggi-interruzione", corse("CL-000003", "2027-02-01"), {"dal: 2027-02-03"}, kG2).uscita, "Per lasciarli annullati");
}

// --- C3: chi vede il motivo --------------------------------------------------------------------------------------------------------------------

namespace {

// Le quattro combinazioni delle opzioni: personali, particolari.
struct Vista4 {
    bool personali, particolari;
};
constexpr Vista4 kNessuna{false, false}, kPersonali{true, false}, kParticolari{false, true}, kTutte{true, true};
Cambia con(const Vista4& v, bool in_json) {
    return [=](auto& p) {
        corse("CL-000003", kG)(p);
        p.includi_dati_personali = v.personali;
        p.includi_dati_particolari = v.particolari;
        if (in_json) p.formato = kzero::api::Formato::Json;
    };
}
std::string ritorno(const PacchettoInMemoria& m, const Vista4& v, bool in_json = false) { return passo(m, "togli-interruzione", con(v, in_json), {}, "2027-02-01").uscita; }
PacchettoInMemoria assegnato(const PacchettoInMemoria& m, const JsonDati& cosa) {
    PacchettoInMemoria x = m;
    cambia(x, "assegnazioni.json", [&](JsonDati& d) {
        JsonDati a = {{"data", kG}, {"turno", "T-SOLO"}};
        a.update(cosa);
        d["assegnazioni"].push_back(a);
    });
    return x;
}
// La corsa ferma il 3, e intanto qualcosa per cui T-SOLO quel giorno non si puo' fare.
PacchettoInMemoria ferma_il_3() { return ferma_corse(mattina(), "CL-000003", kG, kG).m; }
PacchettoInMemoria uso_scaduto() {
    PacchettoInMemoria m = assegnato(ferma_il_3(), {{"mezzo", "ALFA-02"}});
    cambia(m, "mezzi.json", [](JsonDati& d) {
        per_codice_json(d["mezzi"], "ALFA-02")["autorizzazioni_uso"] = {{{"uso", "LINEA"}, {"ente", "Ente inventato"}, {"riferimento", "n. 1 (inventato)"}, {"dal", "2026-07-01"}, {"al", "2027-01-31"}}};
    });
    return m;
}
PacchettoInMemoria in_fermo() {
    PacchettoInMemoria m = assegnato(ferma_il_3(), {{"mezzo", "ALFA-02"}});   // lo stesso mezzo dell'altra causa
    cambia(m, "fermi.json", [](JsonDati& d) { d["fermi"].push_back({{"mezzo", "ALFA-02"}, {"tipo", "OFFICINA"}, {"dal", kG}, {"al", kG}}); });
    return m;
}
PacchettoInMemoria assente(bool assegnazione) {
    PacchettoInMemoria m = assegnazione ? assegnato(ferma_il_3(), {{"persona", "P-Y"}}) : ferma_il_3();
    cambia(m, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-Y"}, {"tipo", "PERMESSO"}, {"dal", kG}, {"al", kG}}); });
    return m;
}
PacchettoInMemoria autorizzazione_scaduta() {
    PacchettoInMemoria m = ferma_il_3();
    cambia(m, "regolamenti.json", [](JsonDati& d) {
        for (JsonDati& r : d["regolamenti"])
            if (r.at("codice") == "R-INV") r["parametri"]["autorizzazione_del_committente"] = {{"tipi_servizio", {"linea"}}, {"fonte", {{"punto", "art. 9"}}}};
    });
    cambia(m, "persone.json", [](JsonDati& d) {
        for (JsonDati& p : d["persone"]) p["autorizzazioni"].push_back({{"committente", "TPV"}, {"riferimento", "inventato"}, {"scadenza", p.at("codice") == "P-Y" ? "2027-01-31" : "2027-08-31"}});
    });
    return m;
}
const char* kRiservato = "; il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare; --includi-dati-particolari)";

}  // namespace

// La corsa resta ferma perche' il turno non si puo' fare: senza i dati particolari un testo solo, uguale per tutte le cause, anche per il passo; con le opzioni il motivo vero.
TEST(Riservatezza, IlMotivoDelTurnoCheNonSiPuoFare) {
    const std::string uguale = "  Resta ferma, DA RIORGANIZZARE: nel turno T-SOLO chi lo fa o il suo mezzo non puo' farlo, il 2027-02-03" + std::string(kRiservato) +
                               ".\nCOME FARE, in ordine:\n  1. cambiare chi fa il turno T-SOLO, o il suo mezzo, quel giorno: cambiare l'assegnazione del 2027-02-03 per il turno T-SOLO (assegnazioni.json: kzero esporta, la "
                               "modifica, kzero richiudi).\n  2. poi rimettere la corsa CL-000003: kzero togli-interruzione --corse CL-000003 --dal 2027-02-03.\n";
    struct Causa {
        const char* quale;
        PacchettoInMemoria m;
        const char *particolari, *tutte;   // quello che si legge
    };
    const std::vector<Causa> cause = {
        {"069, il mezzo senza l'uso", assegnato(ferma_il_3(), {{"mezzo", "ALFA-02"}}), "nel turno T-SOLO il mezzo ALFA-02 (AA 102 AA) (uso NCC) fa il servizio", "che chiede l'uso LINEA, e non ha un'autorizzazione a quell'uso (distrazione), il 2027-02-03 (K-CTR-069)"},
        {"067, un fermo", in_fermo(), "l'assegnazione del 2027-02-03 mette il mezzo ALFA-02 (AA 102 AA) nel turno T-SOLO, ma quel giorno il mezzo e' in fermo (OFFICINA) (K-CTR-067)", "e' in fermo (OFFICINA) (K-CTR-067)"},
        {"067, l'autorizzazione all'uso", uso_scaduto(), "ma quel giorno non vale la sua autorizzazione all'uso LINEA (distrazione) che i servizi del turno chiedono (K-CTR-067)", "all'uso LINEA (distrazione)"},
        {"067, un'assenza", assente(true), "l'assegnazione del 2027-02-03 da' il turno T-SOLO a P-Y, che quel giorno non puo' farlo (dati personali: riservati) (K-CTR-067)", "che quel giorno e' assente (PERMESSO) (K-CTR-067)"},
    };
    std::set<std::string> testi, json_;
    for (const Causa& c : cause) {
        for (const Vista4& v : {kNessuna, kPersonali}) {
            const std::string t = ritorno(c.m, v);
            C_E(t, uguale) << c.quale;
            for (const char* x : {"K-CTR-06", "fermo (", "assente", "OFFICINA", "PERMESSO", "l'uso", "distrazione"}) NON_C_E(t, x) << c.quale;
            const JsonDati j = JsonDati::parse(ritorno(c.m, v, true));
            testi.insert(t.substr(0, t.find("Interruzione dal")));
            json_.insert(j.at("si_deve_fare_e_nessuno_la_fa").dump() + j.at("passi").dump());
            NON_C_E(j.dump(), "K-CTR-06") << c.quale;
        }
        const std::string a = ritorno(c.m, kParticolari), b = ritorno(c.m, kTutte);
        C_E(a, c.particolari) << c.quale;
        C_E(b, c.tutte) << c.quale;
        for (const std::string& t : {a, b}) NON_C_E(t, "il motivo e' riservato") << c.quale;
        C_E(JsonDati::parse(ritorno(c.m, kTutte, true)).at("si_deve_fare_e_nessuno_la_fa").dump(), c.tutte) << c.quale;
        // Il passo e' lo stesso anche con le opzioni.
        C_E(b, uguale.substr(uguale.find("COME FARE"))) << c.quale;
    }
    EXPECT_EQ(testi.size(), 1u) << JsonDati(testi).dump(1);
    EXPECT_EQ(json_.size(), 1u) << JsonDati(json_).dump(1);
    // Due cause in due giorni: ancora un testo solo, con i due giorni.
    PacchettoInMemoria due = ferma_corse(mattina(), "CL-000003", kG, kG1).m;
    due = assegnato(due, {{"mezzo", "ALFA-02"}});
    cambia(due, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].push_back({{"data", kG1}, {"turno", "T-SOLO"}, {"mezzo", "ALFA-10"}}); });
    cambia(due, "fermi.json", [](JsonDati& d) { d["fermi"].push_back({{"mezzo", "ALFA-10"}, {"tipo", "OFFICINA"}, {"dal", kG1}, {"al", kG1}}); });
    C_E(ritorno(due, kNessuna), "DA RIORGANIZZARE: nel turno T-SOLO chi lo fa o il suo mezzo non puo' farlo, dal 2027-02-03 al 2027-02-04 (2 giornate)" + std::string(kRiservato) + ".\n");
    C_E(ritorno(due, kTutte), "(K-CTR-069); l'assegnazione del 2027-02-04 mette il mezzo ALFA-10");
}

// Senza nessun requisito che dipende dal tipo di servizio non c'e' niente da nascondere (K-014): un fermo si dice, i fatti sulle persone solo con i dati personali. Una competenza che manca e' un
// dato particolare per conto suo.
TEST(Riservatezza, SenzaRequisitiDelTipoIlMotivoSiDice) {
    const auto senza = [](PacchettoInMemoria m) {
        cambia(m, "regolamenti.json", [](JsonDati& d) {
            for (JsonDati& r : d["regolamenti"])
                for (const char* k : {"usi_dei_mezzi", "autorizzazione_del_committente"}) r["parametri"].erase(k);
        });
        cambia(m, "norme.json", [](JsonDati& d) {
            for (JsonDati& n : d["norme"]) n.erase("usi_per_servizio");
        });
        cambia(m, "mezzi.json", [](JsonDati& d) {
            for (JsonDati& v : d["mezzi"]) v.erase("vincolo_destinazione");
        });
        return m;
    };
    C_E(ritorno(senza(in_fermo()), kNessuna), "il mezzo e' in fermo (OFFICINA) (K-CTR-067)");
    C_E(ritorno(senza(assente(true)), kNessuna), "che quel giorno non puo' farlo (dati personali: riservati) (K-CTR-067)");
    C_E(ritorno(senza(assente(true)), kPersonali), "che quel giorno e' assente (PERMESSO) (K-CTR-067)");
    PacchettoInMemoria competenza = senza(ferma_il_3());
    cambia(competenza, "turni.json", [](JsonDati& d) { versione(per_codice_json(d["turni"], "T-SOLO"), 1)["competenze_richieste"] = {"PRIMO-SOCCORSO"}; });
    const std::string t = ritorno(competenza, kPersonali);
    C_E(t, "nel turno T-SOLO chi lo fa o il suo mezzo non puo' farlo, il 2027-02-03; il motivo e' riservato");
    NON_C_E(t, "PRIMO-SOCCORSO");
    C_E(ritorno(competenza, kTutte), "PRIMO-SOCCORSO");
}

// Tornata, ma il turno e' scoperto: la regola di K-CTR-078 e di kzero giornata. Con i soli dati personali un'assenza e un'autorizzazione del committente scaduta si leggono uguali.
TEST(Riservatezza, IlTurnoScopertoQuandoLaCorsaTorna) {
    const PacchettoInMemoria a = assente(false), b = autorizzazione_scaduta();
    ASSERT_EQ(controlla(b).errori_nei_dati, 0) << problemi(controlla(b));
    const auto prima_riga = [&](const PacchettoInMemoria& m, const Vista4& v) {
        const std::string t = ritorno(m, v);
        return t.substr(0, t.find("LA CORSA TORNA"));
    };
    const auto in_json = [&](const PacchettoInMemoria& m, const Vista4& v) {
        const JsonDati j = JsonDati::parse(ritorno(m, v, true));
        return j.at("si_deve_fare_e_nessuno_la_fa").dump() + j.at("passi").dump();
    };
    for (const Vista4& v : {kNessuna, kPersonali}) {
        EXPECT_EQ(prima_riga(a, v), prima_riga(b, v));
        EXPECT_EQ(in_json(a, v), in_json(b, v));
        NON_C_E(ritorno(a, v), "assente");
        C_E(prima_riga(a, v), std::string("  E' tornata, ma il turno T-SOLO e' scoperto: la persona prevista P-Y") + (v.personali ? " (Inventato P-Y)" : "") + " non puo' farlo" + kRiservato + ".\n");
        // Lo stesso testo di kzero giornata, con le stesse opzioni.
        const std::string g = giornata_testo(rimetti(a, "CL-000003", kG).m, kG, "T-SOLO", {v.personali, v.particolari});
        C_E(g, std::string("la persona prevista P-Y") + (v.personali ? " (Inventato P-Y)" : "") + " non puo' farlo" + kRiservato);
    }
    C_E(prima_riga(a, kParticolari), "e' scoperto: la persona prevista P-Y non puo' farlo (dati personali: riservati).");
    C_E(prima_riga(a, kTutte), "e' scoperto: la persona prevista P-Y (Inventato P-Y) e' assente (PERMESSO).");
    C_E(prima_riga(b, kTutte), "e' scoperto: l'autorizzazione del committente TPV della persona prevista P-Y (Inventato P-Y) e' scaduta.");
    // Il turno senza mezzo: un fermo.
    PacchettoInMemoria c = ferma_il_3();
    cambia(c, "fermi.json", [](JsonDati& d) { d["fermi"].push_back({{"mezzo", "ALFA-09"}, {"tipo", "OFFICINA"}, {"dal", kG}, {"al", kG}}); });
    C_E(prima_riga(c, kNessuna), "il turno T-SOLO e' senza mezzo: il mezzo previsto ALFA-09 (AA 109 AA) non puo' farlo" + std::string(kRiservato) + ".\n");
    C_E(prima_riga(c, kTutte), "il turno T-SOLO e' senza mezzo: il mezzo ALFA-09 (AA 109 AA) e' in fermo (OFFICINA).\n");
}
