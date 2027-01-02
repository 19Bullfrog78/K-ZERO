// K-Zero - prove dei comandi delle linee (K-045), sul pacchetto in memoria (linea_su): scrivere, cambiare da una data, correggere, finire,
// togliere, vedere. Ogni prova dice i sabotaggi che prende. Dati inventati.
#include <gtest/gtest.h>

#include "linee_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

const PacchettoInMemoria& demo_m() {
    static const PacchettoInMemoria m = pacchetto_demo();
    return m;
}
const PacchettoInMemoria& una() {
    static const PacchettoInMemoria m = con_una_linea(demo_m());
    return m;
}
const PacchettoInMemoria& due() {
    static const PacchettoInMemoria m = con_due_linee(demo_m());
    return m;
}
const LineTripVersion& versione_di(const Lettura& l, const char* corsa, int n) {
    for (const LineTripVersion& v : l.pacchetto.line_register.trip(corsa)->versions)
        if (v.number == n) return v;
    throw std::logic_error("versione che non c'e'");
}
Cambia corsa(const char* c, const char* dal = nullptr, int versione = 0) {
    return [=](kzero::api::Parametri& p) {
        p.corsa = c;
        if (dal) p.dal = giorno(dal);
        p.versione = versione;
    };
}
Cambia fine(const char* linee, const char* dal, const char* chi = "committente") {
    return [=](kzero::api::Parametri& p) {
        p.linee = linee;
        p.dal = giorno(dal);
        p.decisa_da = chi;
    };
}
Cambia annulla(const char* linee) {
    return [=](kzero::api::Parametri& p) {
        p.linee = linee;
        p.togli = true;
    };
}
Cambia lotto_fine(const char* lotto, const char* dal) {
    return [=](kzero::api::Parametri& p) {
        p.lotto = lotto;
        p.dal = giorno(dal);
        p.decisa_da = "committente";
    };
}
JsonDati registro_senza_segni(const Lettura& l) { return kzero::api::linee::registro(l.pacchetto.line_register); }
#define ERRORE_CON(testo, codice, parte)                                              \
    do {                                                                              \
        const std::string e_ = (testo);                                               \
        EXPECT_EQ(e_.substr(0, 9), codice) << e_;                                     \
        EXPECT_TRUE(contiene(e_, parte)) << "atteso: " << (parte) << "\ntrovato: " << e_; \
    } while (false)

// --- Scrivere ---------------------------------------------------------------------------------------------------------------------------

TEST(LineeComandi, UnaLineaConLaSuaCorsaInUnComandoSolo) {
    const Lettura l = lettura(una());
    const LineRegister& r = l.pacchetto.line_register;
    ASSERT_EQ(r.lines.size(), 1u);
    EXPECT_EQ(r.lines[0].code, "LN-000001");
    EXPECT_EQ(r.lines[0].lot->code, "LOTTO-A");
    EXPECT_EQ(r.lines[0].service, "S-LN-000001");
    EXPECT_EQ(r.lines[0].mark.user, "TITOLARE");
    EXPECT_EQ(r.lines[0].mark.mark.reference, "mail di prova");
    ASSERT_EQ(r.trips.size(), 1u);
    EXPECT_EQ(r.trips[0].versions[0].trip, "C-CL-000001");
    EXPECT_EQ(controlla(l).errori_nei_dati, 0) << controlla(l).testo();
    EXPECT_EQ(controlla(l).quanti("K-CTR-251"), 0) << controlla(l).testo();
    // Una linea da sola: nel registro, senza elementi. Senza --scrivi l'uscita dice lo stesso, ma qui interessa il registro.
    const PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Ancora da preparare"}).m;
    const Lettura l2 = lettura(m);
    EXPECT_TRUE(l2.pacchetto.line_register.line("LN-000002")->service.empty());
    EXPECT_TRUE(contiene(elenco(m), "Linea LN-000002 (Ancora da preparare), contratto CT-LIN: senza corse."));
}

TEST(LineeComandi, CosaMancaECosaNonCEe) {
    const auto nuova = [](const std::vector<std::string>& righe, const char* contratto = "CT-LIN") {
        return errore(una(), "nuova-linea", [=](auto& p) { p.contratto = contratto; }, righe);
    };
    const auto senza = [](const std::string& campo) {
        std::vector<std::string> v;
        for (const std::string& r : kRigheBC)
            if (r.rfind(campo + ":", 0) != 0) v.push_back(r);
        return v;
    };
    ERRORE_CON(nuova(kRigheBC, "CT-CHE-NON-CE"), "K-ERR-076", "il contratto 'CT-CHE-NON-CE' non c'e'");
    ERRORE_CON(nuova(senza("nome")), "K-ERR-076", "nome: ...");
    for (const char* c : {"corsa", "dal", "al", "calendario", "giorni", "fermata"}) ERRORE_CON(nuova(senza(c)), "K-ERR-076", std::string("\"") + c + ": ...\"");
    // Sabotaggio: un lotto scritto male creato da solo da nuova-linea.
    std::vector<std::string> righe = kRigheBC;
    righe[1] = "lotto: LOTTO-SBAGLIATO";
    ERRORE_CON(nuova(righe), "K-ERR-076", "il lotto 'LOTTO-SBAGLIATO' non c'e'");
    // Lotto con un altro contratto (sabotaggio: accettato).
    righe[1] = "lotto: LOTTO-A";
    ERRORE_CON(nuova(righe, "CT-SCU"), "K-ERR-076", "il lotto LOTTO-A e' del contratto CT-LIN, la linea e' del contratto CT-SCU");
    ERRORE_CON(errore(una(), "nuova-corsa-linea", {}, kRigheABC), "K-ERR-076", "la linea 'LN-000002' non c'e'");
    // I rifiuti del contenuto, mai corretti da soli.
    const auto con = [&](std::size_t i, const char* riga) {
        std::vector<std::string> v = kRigheBC;
        v[i] = riga;
        return nuova(v);
    };
    ERRORE_CON(con(8, "fermata: 06:30 / F-STAZIONE"), "K-ERR-076", "l'orario torna indietro (fermata 2, 06:08 F-VALFONDA-PIAZZA)");
    ERRORE_CON(con(10, "fermata: 06:20 / F-CHE-NON-CE"), "K-ERR-076", "il luogo 'F-CHE-NON-CE' non c'e'");
    ERRORE_CON(con(10, "fermata: 06:20 / PP-01"), "K-ERR-076", "e' privato");
    ERRORE_CON(con(6, "calendario: CAL-LN-000001"), "K-ERR-076", "e' fatto dal registro delle linee");
    ERRORE_CON(con(12, "coincidenza: F-PRADELLO / garantire_partenza 06:20 / treno n. 3"), "K-ERR-076", "dopo la partenza della coincidenza");
    std::vector<std::string> corta(kRigheBC.begin(), kRigheBC.begin() + 9);
    ERRORE_CON(nuova(corta), "K-ERR-076", "servono almeno due fermate");
    // Tutta dentro il periodo del pacchetto e senza nessun giorno.
    righe = kRigheBC;
    righe[4] = "dal: 2026-10-03";
    righe[5] = "al: 2026-10-04";
    ERRORE_CON(nuova(righe), "K-ERR-076", "non girerebbe in nessun giorno");
    // Oltre le 24:00 si puo', e la stessa corsa puo' passare due volte dallo stesso luogo.
    const std::vector<std::string> notte = {"nome: Notturna", "corsa: Anello di notte", "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: sabato",
                                            "fermata: 23:50 / F-STAZIONE", "fermata: 24:10 / F-PRADELLO", "fermata: 24:35 / F-STAZIONE"};
    EXPECT_EQ(nuova(notte), "");
}

TEST(LineeComandi, LeRigheScritteMale) {
    const auto con = [](const std::string& riga) { return errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {riga}); };
    for (const char* r : {"orario: F-STAZIONE", "orario: F-STAZIONE 25:61", "orario: F-STAZIONE 48:00", "km: F-PRADELLO pieni -1", "km: F-PRADELLO 5", "giorni: lunedi, lunedi",
                          "giorni: lunedì", "fermata: 06:03", "fermata: 06:03 / F-STAZIONE / salgono 3", "sposta fermata: F-PRADELLO accanto F-STAZIONE", "transito: F-PRADELLO forse",
                          "km totali: pieni 3 / pieni 4", "coincidenza: F-PRADELLO / aspettare 06:20 / treno", "linea: LN-000001 / verso F-PRADELLO", "al: 2027-02-30",
                          "parte: F-PRADELLO tardi", "togli fermata: F-PRADELLO/0"})
        ERRORE_CON(con(r), "K-ERR-050", "e' scritto male");
    for (const char* r : {"nome: Un nome", "lotto: LOTTO-A", "dal: 2027-02-01", "salgono: F-PRADELLO 3", "aggiungi fermata F-PRADELLO: 06:30 / F-LAGOBELLO", "una riga senza due punti"})
        ERRORE_CON(con(r), "K-ERR-050", "non e' tra i valori");
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"nota: a", "nota: b"}), "K-ERR-050", "scritto due volte");
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"fermata: 06:03 / F-STAZIONE", "fermata: 06:27 / F-PRADELLO", "orario: F-STAZIONE 06:01"}),
               "K-ERR-050", "non vanno insieme alle modifiche a pezzi");
}

// --- Cambiare da una data ---------------------------------------------------------------------------------------------------------------------

// Sabotaggi: la versione nuova cambia i giorni prima della sua data; il giorno del cambio contato in due versioni, o in nessuna; un servizio nuovo a
// ogni cambio di orario; il calendario del servizio perde una versione.
TEST(LineeComandi, CambiaDaUnaDataNonToccaIGiorniPrima) {
    const Lettura prima = lettura(due());
    const Passo x = passo(due(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-02"), {"orario: F-STAZIONE 06:01"});
    const Lettura dopo = lettura(x.m);
    const auto a = giorni_della_corsa(prima, "CL-000001"), b = giorni_della_corsa(dopo, "CL-000001");
    ASSERT_EQ(a.size(), b.size()) << "ogni giorno in una versione, e in una sola";
    for (const auto& [d, c] : b) {
        ASSERT_EQ(a.count(d), 1u) << text_from_day(d);
        EXPECT_EQ(c, d < giorno("2027-02-02") ? "C-CL-000001" : "C-CL-000001-V2") << text_from_day(d);
        EXPECT_EQ(ora_di_partenza(dopo, "CL-000001", d), d < giorno("2027-02-02") ? "06:03" : "06:01") << text_from_day(d);
    }
    EXPECT_EQ(b.count(giorno("2027-02-02")), 1u);
    // La linea e' la stessa: stesso servizio, gruppo e calendario; il calendario del servizio aggiunge tutte e tre le versioni.
    EXPECT_EQ(prima.pacchetto.services.size(), dopo.pacchetto.services.size());
    ASSERT_EQ(dopo.pacchetto.line_register.lines[0].service, "S-LN-000001");
    ASSERT_NE(Index(dopo.pacchetto).calendar("CAL-LN-000001"), nullptr);
    EXPECT_EQ(Index(dopo.pacchetto).calendar("CAL-LN-000001")->adds.size(), 3u);
    EXPECT_EQ(controlla(dopo).errori_nei_dati, 0) << controlla(dopo).testo();
    EXPECT_EQ(controlla(dopo).quanti("K-CTR-251"), 0) << controlla(dopo).testo();
    EXPECT_TRUE(contiene(x.uscita, "CL-000001 versione 1: accorciata, dal 2026-09-14 al 2027-02-01 (prima dal 2026-09-14 al 2027-06-10)")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "Giorni scoperti")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "gia' passati")) << x.uscita;
}

// Sabotaggio: una versione gia' scritta per dopo cancellata o coperta dalla nuova.
TEST(LineeComandi, UnaVersioneCheCominciaDopoRestaDovE) {
    const PacchettoInMemoria estate = passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-06-14"), {"al: 2027-08-27", "orario: F-STAZIONE 05:55"}).m;   // un buco dal 11 al 13/6
    const Lettura l = lettura(estate);
    EXPECT_FALSE(versione_di(l, "CL-000001", 2).shortens) << "dopo un buco non accorcia nessuno";
    const Lettura l2 = lettura(passo(estate, "cambia-corsa-linea", corsa("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:00"}).m);
    EXPECT_EQ(versione_di(l2, "CL-000001", 3).valid.to, giorno("2027-06-10")) << "la fine di quella che valeva quel giorno";
    EXPECT_EQ(versione_di(l2, "CL-000001", 2).valid.from, giorno("2027-06-14"));
    EXPECT_EQ(ora_di_partenza(l2, "CL-000001", giorno("2027-07-01")), "05:55");
    ERRORE_CON(errore(estate, "cambia-corsa-linea", corsa("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:00", "al: 2027-06-14"}), "K-ERR-076",
               "va sopra la versione 2 della corsa CL-000001 (dal 2027-06-14 al 2027-08-27)");
}

// Sabotaggi: "cambia" dal primo giorno di un buco con la fine prima dell'inizio; i giorni scoperti non detti.
TEST(LineeComandi, CambiaIlPrimoGiornoIBuchiEIGiorniScoperti) {
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2026-09-14"), {"orario: F-STAZIONE 06:01"}), "K-ERR-076", "correggi-corsa-linea --versione 1");
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2026-09-07"), {"orario: F-STAZIONE 06:01"}), "K-ERR-076", "non ha nessuna versione");
    // L'11 giugno e' il primo giorno del buco dopo la versione 1.
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-06-11"), {"orario: F-STAZIONE 06:01"}), "K-ERR-076", "serve \"al: ...\"");
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-06-11"), {"al: 2027-06-09"}), "K-ERR-076", "e' prima del 2027-06-11");
    // Dopo un buco il contenuto e' quello dell'ultima versione prima, anche senza cambiare niente (la corsa riprende uguale).
    const Lettura l = lettura(passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-07-01"), {"al: 2027-07-30"}).m);
    EXPECT_EQ(ora_di_partenza(l, "CL-000001", giorno("2027-07-01")), "06:03");
    EXPECT_EQ(versione_di(l, "CL-000001", 1).valid.to, giorno("2027-06-10"));
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {}), "K-ERR-076", "nessun valore cambia");
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"al: 2027-05-31"}), "K-ERR-076", "kzero correggi-corsa-linea");
    // Una fine piu' corta: i giorni scoperti si dicono (dal martedi' 1/6 al giovedi' 10/6, senza sabato, domenica e il 2 giugno).
    const Passo x = passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01", "al: 2027-05-31"});
    EXPECT_TRUE(contiene(x.uscita, "Giorni scoperti: la corsa girava e adesso no, 7 giornate, dal 2027-06-01 al 2027-06-10.")) << x.uscita;
    ERRORE_CON(errore(una(), "cambia-corsa-linea", corsa("CL-000009", "2027-02-01"), {}), "K-ERR-077", "La corsa di linea 'CL-000009' non c'e'");
}

// Anche quella di prima, accorciata, deve girare almeno un giorno se e' tutta dentro il periodo del pacchetto.
TEST(LineeComandi, QuellaDiPrimaAccorciataSenzaGiorni) {
    // Dal sabato 12/6/2027, dal lunedi' al venerdi': accorciata al 13/6 non girerebbe mai.
    const std::vector<std::string> righe = {"nome: Estiva", "corsa: Estiva", "dal: 2027-06-12", "al: 2027-08-27", "calendario: CAL-FERIALI", "giorni: lunedi, martedi",
                                            "fermata: 09:00 / F-STAZIONE", "fermata: 09:35 / F-LAGOBELLO"};
    const PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe).m;
    ERRORE_CON(errore(m, "cambia-corsa-linea", corsa("CL-000002", "2027-06-14"), {"orario: F-STAZIONE 08:58"}), "K-ERR-076",
               "la versione 1 della corsa CL-000002 (dal 2027-06-12 al 2027-06-13) non girerebbe in nessun giorno");
    EXPECT_EQ(errore(m, "cambia-corsa-linea", corsa("CL-000002", "2027-06-15"), {"orario: F-STAZIONE 08:58"}), "");
    ERRORE_CON(errore(m, "fine-linee", fine("LN-000002", "2027-06-14")), "K-ERR-076", "non girerebbe in nessun giorno");
}

// Un codice gia' usato da un altro elemento non si sovrascrive mai: si salta.
TEST(LineeComandi, UnCodiceGiaUsatoDaAltriSiSalta) {
    PacchettoInMemoria m = pacchetto_demo();
    cambia(m, "servizi.json", [](JsonDati& d) {
        JsonDati s = per_codice_json(d["servizi"], "S-LIN-B610");
        s["codice"] = "S-LN-000001";   // scritto a mano, non del registro
        s["domanda"]["gruppi"][0]["codice"] = "G-SCRITTO-A-MANO";
        d["servizi"].push_back(s);
    });
    cambia(m, "corse.json", [](JsonDati& d) {
        JsonDati c = per_codice_json(d["corse"], "C-LIN-533");
        c["codice"] = "C-CL-000001";
        c["servizi"] = {"S-LN-000001"};
        c.erase("codici_esterni");
        d["corse"].push_back(c);
    });
    const Lettura prima = lettura(m), dopo = lettura(con_una_linea(m));
    const LineRegister& r = dopo.pacchetto.line_register;
    EXPECT_EQ(r.lines[0].service, "S-LN-000001-2");
    EXPECT_EQ(r.trips[0].versions[0].trip, "C-CL-000001-2");
    const auto elemento = [](const Lettura& l, const char* file, const char* elenco, const char* codice) {
        JsonDati d = l.documenti.at(file);
        return per_codice_json(d[elenco], codice);
    };
    EXPECT_EQ(elemento(prima, "servizi.json", "servizi", "S-LN-000001"), elemento(dopo, "servizi.json", "servizi", "S-LN-000001"));
    EXPECT_EQ(elemento(prima, "corse.json", "corse", "C-CL-000001"), elemento(dopo, "corse.json", "corse", "C-CL-000001"));
    EXPECT_EQ(controlla(dopo).quanti("K-CTR-251"), 0) << controlla(dopo).testo();
}

// D2: il giorno del cambio prima di --data (la lettera arriva tardi). Sabotaggio: "cambia" con X passato che tocca un giorno prima di X.
TEST(LineeComandi, CambiaDaUnGiornoGiaPassato) {
    const Passo x = passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-01-04"), {"orario: F-STAZIONE 06:01"}, "2027-01-11");
    EXPECT_TRUE(contiene(x.uscita, "Attenzione: cambiano anche giorni gia' passati alla data del comando (2027-01-11): 4 giornate, dal 2027-01-04 al 2027-01-08.")) << x.uscita;
    const Lettura prima = lettura(una()), dopo = lettura(x.m);
    for (Day d = giorno("2026-09-01"); d < giorno("2027-01-04"); ++d)
        EXPECT_EQ(ora_di_partenza(prima, "CL-000001", d), ora_di_partenza(dopo, "CL-000001", d)) << text_from_day(d);
    EXPECT_EQ(ora_di_partenza(dopo, "CL-000001", giorno("2027-01-04")), "06:01");
}

TEST(LineeComandi, LeFermateAPezziEIPezziDelleLinee) {
    // Le modifiche a pezzi, tutte insieme, sulle fermate com'erano prima.
    Lettura l = lettura(passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"),
                              {"aggiungi fermata dopo F-STAZIONE: 06:05 / F-CASTELROVO / km 1", "togli fermata: F-VALFONDA-PIAZZA", "orario: F-CASTELROVO-ALTO 06:19",
                               "parte: F-CASTELROVO-ALTO 06:20", "km: F-CASTELROVO-ALTO pieni 7,4", "km: F-PRADELLO vuoti 0,5", "km totali: pieni 13,5", "giorni: tutti",
                               "testo esposto: PRADELLO", "nota: Aspettare il treno."})
                             .m);
    const LineTripVersion& v = versione_di(l, "CL-000001", 2);
    ASSERT_EQ(v.stops.size(), 4u);
    EXPECT_EQ(v.stops[1].place, "F-CASTELROVO");
    EXPECT_EQ(v.stops[2].departure, ora("06:20"));
    EXPECT_DOUBLE_EQ(*v.stops[2].loaded_km, 7.4);
    EXPECT_DOUBLE_EQ(*v.stops[3].empty_km, 0.5);
    EXPECT_FALSE(v.total_empty_km) << "\"km totali: pieni 13,5\": i vuoti non sono scritti";
    EXPECT_EQ(v.note, "Aspettare il treno.");
    // Con due linee il confine segue la sua fermata: spostare la fermata prima non lo cambia, toglierla ferma il comando.
    ERRORE_CON(errore(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"), {"togli fermata: F-STAZIONE", "orario: F-CASTELROVO-ALTO 06:22"}), "K-ERR-076",
               "la fermata F-STAZIONE era il confine tra i pezzi di due linee");
    ERRORE_CON(errore(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"), {"aggiungi fermata prima F-LAGOBELLO: 05:40 / F-SORGENTA", "km: F-LAGOBELLO pieni 3"}),
               "K-ERR-076", "il tratto che parte da F-SORGENTA non e' nel pezzo di nessuna linea");
    // Una seconda volta da F-STAZIONE, in fondo: il confine resta la prima volta, e adesso la volta e' scritta.
    l = lettura(passo(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"),
                      {"aggiungi fermata dopo F-PRADELLO: 06:50 / F-STAZIONE / km 13", "linea: LN-000002 / da F-LAGOBELLO / a F-STAZIONE / 1", "linea: LN-000001 / da F-STAZIONE/1 / a F-STAZIONE/2"})
                    .m);
    const LineTripVersion& w = versione_di(l, "CL-000002", 2);
    ASSERT_EQ(w.lines.size(), 2u);
    EXPECT_EQ(w.lines[1].from->occurrence, 1);
    EXPECT_EQ(w.lines[1].to->occurrence, 2);
    // Fermate riscritte tutte con piu' linee: servono i pezzi.
    ERRORE_CON(errore(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"), {"fermata: 05:50 / F-LAGOBELLO", "fermata: 06:29 / F-PRADELLO"}), "K-ERR-076",
               "scrivere anche i pezzi");
    // Due pezzi che si sovrappongono, o un tratto senza pezzo.
    ERRORE_CON(errore(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"), {"linea: LN-000002 / da F-LAGOBELLO / a F-CASTELROVO-ALTO", "linea: LN-000001 / da F-STAZIONE / a F-PRADELLO"}),
               "K-ERR-076", "due pezzi hanno lo stesso tratto");
    ERRORE_CON(errore(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"), {"linea: LN-000002 / da F-LAGOBELLO / a F-STAZIONE", "linea: LN-000001 / da F-CASTELROVO-ALTO / a F-PRADELLO"}),
               "K-ERR-076", "non e' nel pezzo di nessuna linea");
}

// Nei rifiuti il numero, l'ora e il luogo sono quelli delle fermate nuove (correzioni dell'arbitro, punto 4). Sabotaggio: ora e luogo da quelle di prima.
TEST(LineeComandi, NeiRifiutiLaFermataEQuellaNuova) {
    const auto con = [](const std::vector<std::string>& righe) { return errore(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), righe); };
    ERRORE_CON(con({"togli fermata: F-STAZIONE"}), "K-ERR-076", "non possono essere un transito (fermata 1, 06:08 F-VALFONDA-PIAZZA)");
    ERRORE_CON(con({"togli fermata: F-STAZIONE", "togli fermata: F-VALFONDA-PIAZZA"}), "K-ERR-076", "la prima non ne ha (fermata 1, 06:20 F-CASTELROVO-ALTO)");
    ERRORE_CON(con({"orario: F-PRADELLO 06:10"}), "K-ERR-076", "l'orario torna indietro (fermata 4, 06:10 F-PRADELLO)");
    ERRORE_CON(con({"aggiungi fermata prima F-STAZIONE: 05:50 / F-LAGOBELLO / km 3"}), "K-ERR-076", "la prima non ne ha (fermata 1, 05:50 F-LAGOBELLO)");
    ERRORE_CON(con({"aggiungi fermata prima F-STAZIONE: 06:30 / F-LAGOBELLO"}), "K-ERR-076", "l'orario torna indietro (fermata 2, 06:03 F-STAZIONE)");
    ERRORE_CON(con({"fermata: 06:03 / F-STAZIONE", "fermata: 06:01 / F-PRADELLO"}), "K-ERR-076", "l'orario torna indietro (fermata 2, 06:01 F-PRADELLO)");
    ERRORE_CON(errore(una(), "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-PRADELLO 06:10"}), "K-ERR-076", "(fermata 4, 06:10 F-PRADELLO)");
}

// In una corsa con due linee si aggiunge una fermata che ripete il luogo di confine: i pezzi restano gli stessi tratti, con la volta giusta (correzioni
// dell'arbitro, punto 5). Sabotaggi: il confine senza la volta; con la volta che aveva prima.
TEST(LineeComandi, IlConfineCheSiRipeteHaLaVoltaGiusta) {
    const auto pezzi = [](const std::vector<std::string>& righe) {
        const Lettura l = lettura(passo(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-02-06"), righe).m);
        EXPECT_EQ(controlla(l).quanti("K-CTR-251"), 0) << controlla(l).testo();
        EXPECT_EQ(controlla(l).errori_nei_dati, 0) << controlla(l).testo();
        std::string t;
        for (const LinePart& p : versione_di(l, "CL-000002", 2).lines)
            t += p.line.code + " " + p.from->place + "/" + std::to_string(p.from->occurrence) + " " + p.to->place + "/" + std::to_string(p.to->occurrence) + "; ";
        return t;
    };
    // Dopo il confine: il confine resta la prima volta.
    EXPECT_EQ(pezzi({"aggiungi fermata dopo F-CASTELROVO-ALTO: 06:25 / F-STAZIONE"}), "LN-000002 F-LAGOBELLO/0 F-STAZIONE/1; LN-000001 F-STAZIONE/1 F-PRADELLO/0; ");
    // Prima del confine: il confine diventa la seconda volta, e anche l'ultima fermata.
    EXPECT_EQ(pezzi({"aggiungi fermata dopo F-LAGOBELLO: 05:54 / F-STAZIONE", "aggiungi fermata dopo F-LAGOBELLO: 05:58 / F-PRADELLO"}),
              "LN-000002 F-LAGOBELLO/0 F-STAZIONE/2; LN-000001 F-STAZIONE/2 F-PRADELLO/2; ");
}

// --- Correggere -----------------------------------------------------------------------------------------------------------------------------------

// Sabotaggi: correggi senza traccia; che cambia il codice della corsa; che mette una versione sopra un'altra.
TEST(LineeComandi, CorreggereUnaVersione) {
    const PacchettoInMemoria base = passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01"}).m;
    const Passo x = passo(base, "correggi-corsa-linea", corsa("CL-000001", nullptr, 2), {"al: 2027-06-03", "orario: F-PRADELLO 06:28"}, "2027-02-10");
    const Lettura l = lettura(x.m);
    const LineTripVersion& v = versione_di(l, "CL-000001", 2);
    EXPECT_EQ(l.pacchetto.line_register.trips[0].versions.size(), 2u) << "nessuna versione in piu'";
    EXPECT_EQ(v.trip, "C-CL-000001-V2");
    EXPECT_EQ(v.valid.to, giorno("2027-06-03"));
    ASSERT_EQ(v.edits.size(), 1u);
    EXPECT_EQ(v.edits[0].what, (std::vector<std::string>{"al", "orari"}));
    EXPECT_EQ(v.edits[0].mark.mark.date, giorno("2027-02-10"));
    EXPECT_EQ(v.edits[0].mark.user, "TITOLARE");
    EXPECT_TRUE(contiene(x.uscita, "gia' passati alla data del comando (2027-02-10): 7 giornate, dal 2027-02-01 al 2027-02-09")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "Giorni scoperti: la corsa girava e adesso no, 5 giornate, dal 2027-06-04 al 2027-06-10")) << x.uscita;
    ERRORE_CON(errore(base, "correggi-corsa-linea", corsa("CL-000001", nullptr, 2), {"dal: 2027-01-25"}), "K-ERR-076", "va sopra la versione 1");
    ERRORE_CON(errore(base, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"al: 2027-02-01"}), "K-ERR-076", "va sopra la versione 2");
    ERRORE_CON(errore(base, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"al: 2026-09-01"}), "K-ERR-076", "prima di cominciare");
    ERRORE_CON(errore(base, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-STAZIONE 06:03"}), "K-ERR-076", "nessun valore cambia");
    ERRORE_CON(errore(base, "correggi-corsa-linea", corsa("CL-000001", nullptr, 7), {"al: 2027-01-01"}), "K-ERR-077", "non ha la versione 7");
}

// Le correzioni di una versione sono sue: la versione nuova comincia senza (correzioni dell'arbitro, punto 5). Sabotaggio: ereditate da "cambia".
TEST(LineeComandi, LaVersioneNuovaNonEreditaLeCorrezioni) {
    PacchettoInMemoria m = passo(una(), "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-PRADELLO 06:28"}).m;
    m = passo(m, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01"}).m;
    const Lettura l = lettura(m);
    EXPECT_EQ(versione_di(l, "CL-000001", 1).edits.size(), 1u);
    EXPECT_TRUE(versione_di(l, "CL-000001", 2).edits.empty());
    EXPECT_EQ(versione_di(l, "CL-000001", 2).stops.back().time, ora("06:28")) << "il contenuto corretto invece si'";
}

TEST(LineeComandi, CorreggereIlNomeICodiciEIlLotto) {
    PacchettoInMemoria m = passo(due(), "correggi-corsa-linea", corsa("CL-000001"), {"corsa: B-C delle 6.01", "codice esterno corsa: Trasporti di prova / corsa / 533"}).m;
    m = passo(m, "correggi-linea", [](auto& p) { p.linea = "LN-000001"; }, {"nome: La linea delle 6.01", "codice esterno: nessuno"}).m;
    m = passo(m, "correggi-linea", [](auto& p) { p.linea = "LN-000002"; }, {"lotto: LOTTO-A"}).m;
    const Lettura l = lettura(m);
    const Index idx(l.pacchetto);
    EXPECT_EQ(idx.trip("C-CL-000001")->name, "B-C delle 6.01");
    ASSERT_EQ(idx.trip("C-CL-000001")->external.size(), 1u);   // D4: i codici della corsa vanno sulla corsa, non sulla linea
    EXPECT_EQ(idx.trip("C-CL-000001")->external[0].code, "533");
    EXPECT_EQ(idx.service("S-LN-000001")->name, "La linea delle 6.01");
    EXPECT_TRUE(idx.service("S-LN-000001")->external.empty());
    EXPECT_EQ(idx.lot("LOTTO-A")->services.size(), 2u);
    EXPECT_EQ(l.pacchetto.line_register.lines[0].edits.size(), 1u);
    EXPECT_EQ(l.pacchetto.line_register.trips[0].edits.size(), 1u);
    EXPECT_EQ(controlla(l).quanti("K-CTR-251"), 0) << controlla(l).testo();
    m = passo(m, "correggi-linea", [](auto& p) { p.linea = "LN-000001"; }, {"lotto: nessuno"}).m;
    EXPECT_EQ(Index(lettura(m).pacchetto).lot("LOTTO-A")->services.size(), 1u);
    ERRORE_CON(errore(m, "correggi-linea", [](auto& p) { p.linea = "LN-000001"; }, {"lotto: nessuno"}), "K-ERR-076", "nessun valore cambia");
    ERRORE_CON(errore(m, "correggi-linea", [](auto& p) { p.linea = "LN-000001"; }, {"dal: 2027-01-01"}), "K-ERR-050", "non e' tra i valori");
}

// Un errore nuovo nei dati ferma "correggi" (sabotaggio: rompe il pezzo di un turno).
TEST(LineeComandi, CorreggereSiFermaSeRompeIlPezzoDiUnTurno) {
    PacchettoInMemoria m = con_turno(una(), "T-LN", {"C-CL-000001"});
    const auto comincia = [&](const char* luogo, const char* ora) {
        PacchettoInMemoria x = m;
        cambia(x, "turni.json", [&](JsonDati& d) { per_codice_json(d["turni"], "T-LN")["elementi"][0]["da"] = {{"luogo", luogo}, {"orario", ora}}; });
        return x;
    };
    const PacchettoInMemoria inizio = comincia("F-STAZIONE", "06:03");
    ASSERT_EQ(controlla(inizio).errori_nei_dati, 0) << controlla(inizio).testo();
    // K-049: l'ora scritta nel pezzo segue quella della corsa (prima il comando si rifiutava, K-CTR-054).
    const Passo p = passo(inizio, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-STAZIONE 06:02"});
    EXPECT_EQ(per_codice_json(documento(p.m, "turni.json")["turni"], "T-LN").at("versioni")[0].at("elementi")[0].at("da"), JsonDati({{"luogo", "F-STAZIONE"}, {"orario", "06:02"}}));
    EXPECT_EQ(controlla(p.m).errori_nei_dati, 0) << controlla(p.m).testo();
    EXPECT_EQ(errore(inizio, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-PRADELLO 06:28"}), "");
    // Un passaggio che non c'e' piu' ferma il comando, e chi fa quale pezzo lo dice chi scrive.
    const std::string e = errore(comincia("F-CASTELROVO-ALTO", "06:20"), "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"togli fermata: F-CASTELROVO-ALTO"});
    ERRORE_CON(e, "K-ERR-083", "\"turno T-LN: pezzo: da LUOGO / a LUOGO\"");
    EXPECT_TRUE(contiene(e, "Niente e' cambiato"));
}

// D1: un errore nuovo del piano (gli orari di lavoro) si dice in evidenza e non ferma. Sabotaggio: un errore del piano che ferma "correggi".
TEST(LineeComandi, UnErroreDelPianoNonFermaCorreggi) {
    // Una corsa di 4 ore e 50, da sola in un turno: la guida di fila e' entro le 5 ore. Corretta a 5 ore e 10 le supera (L. 138, art. 5).
    std::vector<std::string> righe = kRigheBC;
    righe[8] = "fermata: 06:00 / F-STAZIONE";
    righe[11] = "fermata: 10:50 / F-PRADELLO / km 5,1";
    PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe).m;
    m = con_turno(m, "T-LUNGO", {"C-CL-000002"}, "CAL-LV-FER");
    ASSERT_EQ(controlla(m).errori_nei_dati, 0) << controlla(m).testo();
    // Quella legge vale per le linee: l'errore dipende dal tipo del servizio e si legge con i dati particolari; senza, si conta (e non ferma lo stesso).
    const Passo senza = passo(m, "correggi-corsa-linea", corsa("CL-000002", nullptr, 1), {"orario: F-PRADELLO 11:10"});
    EXPECT_TRUE(contiene(senza.uscita, "ERRORI NUOVI sugli orari di lavoro (non fermano niente, ma vanno guardati):\n  Problemi sui dati particolari (salute)")) << senza.uscita;
    const Passo x = passo(m, "correggi-corsa-linea", [](auto& p) {
        p.corsa = "CL-000002";
        p.versione = 1;
        p.includi_dati_particolari = true;
    }, {"orario: F-PRADELLO 11:10"});
    EXPECT_TRUE(contiene(x.uscita, "ERRORI NUOVI sugli orari di lavoro (non fermano niente, ma vanno guardati):\n  Errore K-CTR-1")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "kzero giornata resta ferma")) << x.uscita;
    EXPECT_EQ(controlla(x.m).errori_nei_dati, 0);
}

// --- La fine ------------------------------------------------------------------------------------------------------------------------------------------

// Sabotaggi: fine che lascia girare la corsa quel giorno; fine annullata che non rida' la fine di prima.
TEST(LineeComandi, FineDiUnaLineaEIlSuoAnnullamento) {
    const PacchettoInMemoria senza_sabato = passo(due(), "togli-corsa-linea", corsa("CL-000002")).m;
    const Passo x = passo(senza_sabato, "fine-linee", fine("LN-000001", "2027-05-03"));
    const Lettura l = lettura(x.m);
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-05-03")), "");
    EXPECT_EQ(gira(l, "CL-000001", giorno("2027-04-30")), "C-CL-000001");
    EXPECT_EQ(versione_di(l, "CL-000001", 1).valid.to, giorno("2027-05-02"));
    const ServiceLine& s = *l.pacchetto.line_register.line("LN-000001");
    ASSERT_TRUE(s.end);
    EXPECT_EQ(s.end->by, LineEndBy::Client);
    ASSERT_EQ(s.lot->code, "LOTTO-A") << "una linea finita resta nel lotto";
    ASSERT_NE(Index(l.pacchetto).lot("LOTTO-A"), nullptr);
    EXPECT_EQ(Index(l.pacchetto).lot("LOTTO-A")->services.size(), 1u);
    EXPECT_TRUE(contiene(elenco(x.m), "finisce dal 2027-05-03, decisa dal committente"));
    EXPECT_EQ(controlla(l).errori_nei_dati, 0) << controlla(l).testo();
    const Passo y = passo(x.m, "fine-linee", annulla("LN-000001"));
    EXPECT_TRUE(contiene(y.uscita, "Le corse riprendono la fine che avevano.")) << y.uscita;
    const Lettura a = lettura(y.m);
    EXPECT_FALSE(a.pacchetto.line_register.line("LN-000001")->end);
    EXPECT_EQ(versione_di(a, "CL-000001", 1).valid.to, giorno("2027-06-10"));
    EXPECT_FALSE(versione_di(a, "CL-000001", 1).before_line_end);
    EXPECT_EQ(giorni_della_corsa(a, "CL-000001"), giorni_della_corsa(lettura(senza_sabato), "CL-000001"));
    ERRORE_CON(errore(senza_sabato, "fine-linee", annulla("LN-000001")), "K-ERR-076", "non ha una fine da annullare");
    ERRORE_CON(errore(x.m, "fine-linee", fine("LN-000001", "2027-04-01")), "K-ERR-076", "ha gia' una fine");
    ERRORE_CON(errore(senza_sabato, "fine-linee", fine("LN-000001", "2027-05-03", "sindaco")), "K-ERR-006", "--decisa-da");
}

// Sabotaggi: fine di una linea che taglia una corsa fatta anche per un'altra; fine rifiutata per una versione che comincia da X ma non fa piu'
// quella linea.
TEST(LineeComandi, FineDiUnaLineaCheUnaCorsaFaInsiemeAUnAltra) {
    ERRORE_CON(errore(due(), "fine-linee", fine("LN-000002", "2027-05-08")), "K-ERR-076", "la versione 1 della corsa CL-000002 (dal 2026-09-19 al 2027-06-05) fa anche LN-000001");
    // La corsa cambia da quel giorno, senza la linea che finisce: la fine passa, e la versione nuova resta.
    PacchettoInMemoria m = passo(due(), "cambia-corsa-linea", corsa("CL-000002", "2027-05-08"), {"togli fermata: F-LAGOBELLO", "km: F-STAZIONE pieni -", "linea: LN-000001"}).m;
    m = passo(m, "fine-linee", fine("LN-000002", "2027-05-08", "azienda")).m;
    const Lettura l = lettura(m);
    EXPECT_EQ(gira(l, "CL-000002", giorno("2027-05-08")), "C-CL-000002-V2");
    EXPECT_EQ(gira(l, "CL-000002", giorno("2027-04-24")), "C-CL-000002");
    EXPECT_EQ(controlla(l).errori_nei_dati, 0) << controlla(l).testo();
    // Una versione che fa la linea che finisce e comincia da X in poi: prima si toglie.
    ERRORE_CON(errore(m, "fine-linee", fine("LN-000001", "2027-05-08")), "K-ERR-076", "la versione 2 della corsa CL-000002 (dal 2027-05-08 al 2027-06-05): comincia dal 2027-05-08 in poi");
    ERRORE_CON(errore(m, "fine-linee", fine("LN-000001", "2027-05-01")), "K-ERR-076", "fa anche LN-000002, che non e' tra le linee che finiscono");
}

// Sabotaggio: fine di un lotto intero rifiutata perche' due sue linee fanno la stessa corsa.
TEST(LineeComandi, FineDiUnLottoIntero) {
    const PacchettoInMemoria insieme = passo(due(), "correggi-linea", [](auto& p) { p.linea = "LN-000002"; }, {"lotto: LOTTO-A"}).m;
    const Passo x = passo(insieme, "fine-linee", lotto_fine("LOTTO-A", "2027-05-01"));
    const Lettura l = lettura(x.m);
    for (const char* c : {"CL-000001", "CL-000002"}) EXPECT_EQ(versione_di(l, c, 1).valid.to, giorno("2027-04-30")) << c;
    EXPECT_EQ(registro_senza_segni(l), registro_senza_segni(lettura(passo(insieme, "fine-linee", fine("LN-000001; LN-000002", "2027-05-01")).m))) << "lo stesso con --linee";
    EXPECT_EQ(Index(l.pacchetto).lot("LOTTO-A")->services.size(), 2u);
    // Annullare la fine di una sola delle due: la corsa del sabato fa anche l'altra. Tutte e due insieme si'.
    ERRORE_CON(errore(x.m, "fine-linee", annulla("LN-000002")), "K-ERR-076", "fa anche la linea LN-000001, finita insieme");
    const Lettura a = lettura(passo(x.m, "fine-linee", [](auto& p) { p.lotto = "LOTTO-A"; p.togli = true; }).m);
    EXPECT_EQ(versione_di(a, "CL-000002", 1).valid.to, giorno("2027-06-05"));
    // Una linea finita prima resta com'e' e l'uscita lo dice; una con la fine dopo ferma il comando (P11).
    PacchettoInMemoria m = passo(insieme, "togli-corsa-linea", corsa("CL-000002")).m;
    m = passo(m, "fine-linee", fine("LN-000002", "2027-01-01")).m;
    const Passo y = passo(m, "fine-linee", lotto_fine("LOTTO-A", "2027-05-01"));
    EXPECT_TRUE(contiene(y.uscita, "La linea LN-000002 finisce gia' il 2027-01-01, prima del 2027-05-01: resta com'e'.")) << y.uscita;
    EXPECT_EQ(lettura(y.m).pacchetto.line_register.line("LN-000002")->end->from, giorno("2027-01-01"));
    ERRORE_CON(errore(m, "fine-linee", lotto_fine("LOTTO-A", "2026-12-01")), "K-ERR-076", "LN-000002 ha gia' una fine, il 2027-01-01");
    ERRORE_CON(errore(y.m, "fine-linee", [](auto& p) { p.lotto = "LOTTO-A"; p.togli = true; }), "K-ERR-076", "finiscono in giorni diversi");
}

// Sabotaggio: una versione aggiunta (o allungata) dopo la fine della linea.
TEST(LineeComandi, DopoLaFineNienteSiAggiunge) {
    const PacchettoInMemoria m = passo(una(), "fine-linee", fine("LN-000001", "2027-05-03")).m;
    ERRORE_CON(errore(m, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"al: 2027-05-03"}), "K-ERR-076", "fa la linea LN-000001, che finisce il 2027-05-03");
    ERRORE_CON(errore(m, "cambia-corsa-linea", corsa("CL-000001", "2027-06-01"), {"al: 2027-06-30"}), "K-ERR-076", "che finisce il 2027-05-03");
    const std::vector<std::string> altra = {"corsa: Un'altra", "linea: LN-000001", "dal: 2027-04-01", "al: 2027-05-10", "calendario: CAL-FERIALI", "giorni: sabato",
                                            "fermata: 09:00 / F-STAZIONE", "fermata: 09:20 / F-PRADELLO"};
    ERRORE_CON(errore(m, "nuova-corsa-linea", {}, altra), "K-ERR-076", "che finisce il 2027-05-03");
    std::vector<std::string> prima = altra;
    prima[3] = "al: 2027-05-02";
    EXPECT_EQ(errore(m, "nuova-corsa-linea", {}, prima), "") << "tutta prima della fine si puo'";
}

// P12: dopo la fine la corsa cambia: la versione nuova eredita la fine tagliata e la sua traccia, e --togli la rida' a lei; tolta la versione nuova, la
// traccia torna a quella di prima. Sabotaggio: la traccia persa quando si toglie la versione che l'ha ereditata.
TEST(LineeComandi, LaTracciaDellaFineTagliata) {
    const PacchettoInMemoria finita = passo(una(), "fine-linee", fine("LN-000001", "2027-05-03")).m;
    const PacchettoInMemoria cambiata = passo(finita, "cambia-corsa-linea", corsa("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:01"}).m;
    Lettura l = lettura(cambiata);
    EXPECT_EQ(versione_di(l, "CL-000001", 2).before_line_end, giorno("2027-06-10"));
    EXPECT_FALSE(versione_di(l, "CL-000001", 1).before_line_end);
    l = lettura(passo(cambiata, "fine-linee", annulla("LN-000001")).m);
    EXPECT_EQ(versione_di(l, "CL-000001", 2).valid.to, giorno("2027-06-10"));
    EXPECT_EQ(versione_di(l, "CL-000001", 1).valid.to, giorno("2027-02-28"));
    // Annullata la fine e poi tolta la versione 2: la 1 riprende la fine vera, non quella tagliata.
    l = lettura(passo(da_lettura(l), "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m);
    EXPECT_EQ(versione_di(l, "CL-000001", 1).valid.to, giorno("2027-06-10"));
    // Tolta prima la versione 2: la 1 riprende la fine tagliata e la traccia; poi l'annullamento la rida' a lei.
    const PacchettoInMemoria tolta = passo(cambiata, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m;
    l = lettura(tolta);
    EXPECT_EQ(versione_di(l, "CL-000001", 1).valid.to, giorno("2027-05-02"));
    EXPECT_EQ(versione_di(l, "CL-000001", 1).before_line_end, giorno("2027-06-10"));
    l = lettura(passo(tolta, "fine-linee", annulla("LN-000001")).m);
    EXPECT_EQ(versione_di(l, "CL-000001", 1).valid.to, giorno("2027-06-10"));
}

// La traccia vale solo insieme alla linea la cui fine l'ha messa (correzioni dell'arbitro, punto 2). La linea 1 finisce il 1/5 e la corsa passa alla
// linea 2: la versione finisce il 30/4 e basta, e nessun comando sulla linea 2 la allunga. Sabotaggi: "cambia" o "correggi" che tengono la traccia
// quando la linea che l'ha messa non c'e' piu'.
TEST(LineeComandi, LaTracciaSeNeVaConLaSuaLinea) {
    const PacchettoInMemoria con_la_2 = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Un'altra linea"}).m;
    const PacchettoInMemoria la_2_finisce = passo(con_la_2, "fine-linee", fine("LN-000002", "2027-06-01")).m;
    for (const bool con_una_fine : {false, true}) {   // la linea 2 senza fine, o con una fine in un altro giorno
        const PacchettoInMemoria finita = passo(con_una_fine ? la_2_finisce : con_la_2, "fine-linee", fine("LN-000001", "2027-05-01")).m;
        ASSERT_EQ(versione_di(lettura(finita), "CL-000001", 1).before_line_end, giorno("2027-06-10"));
        const PacchettoInMemoria cambiata = passo(finita, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"linea: LN-000002"}).m;
        const PacchettoInMemoria corretta = passo(finita, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"linea: LN-000002"}).m;
        for (const auto& [m, n] : {std::pair<PacchettoInMemoria, int>{cambiata, 2}, {corretta, 1}}) {
            SCOPED_TRACE((n == 2 ? std::string("cambia") : std::string("correggi")) + (con_una_fine ? ", la linea 2 finisce il 1/6" : ""));
            EXPECT_FALSE(versione_di(lettura(m), "CL-000001", n).before_line_end);
            PacchettoInMemoria x = passo(m, "fine-linee", annulla("LN-000001")).m;
            if (!con_una_fine) x = passo(x, "fine-linee", fine("LN-000002", "2027-05-15")).m;
            ASSERT_EQ(errore(x, "fine-linee", annulla("LN-000002")), "");
            const Passo annullata = passo(x, "fine-linee", annulla("LN-000002"));
            EXPECT_TRUE(contiene(annullata.uscita, "Fine annullata: LN-000002. Nessuna corsa cambia.")) << annullata.uscita;
            const Lettura l = lettura(annullata.m);
            EXPECT_EQ(versione_di(l, "CL-000001", n).valid.to, giorno("2027-04-30"));
            EXPECT_EQ(controlla(l).errori_nei_dati, 0) << controlla(l).testo();
        }
        // Tolta la versione nuova, quella di prima riprende la sua fine e la sua traccia, e l'annullamento le rida' la fine vera.
        const PacchettoInMemoria tolta = passo(cambiata, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m;
        EXPECT_EQ(versione_di(lettura(tolta), "CL-000001", 1).valid.to, giorno("2027-04-30"));
        EXPECT_EQ(versione_di(lettura(tolta), "CL-000001", 1).before_line_end, giorno("2027-06-10"));
        EXPECT_EQ(versione_di(lettura(passo(tolta, "fine-linee", annulla("LN-000001")).m), "CL-000001", 1).valid.to, giorno("2027-06-10"));
        const PacchettoInMemoria annullata = passo(cambiata, "fine-linee", annulla("LN-000001")).m;
        EXPECT_EQ(versione_di(lettura(passo(annullata, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m), "CL-000001", 1).valid.to, giorno("2027-06-10"));
        // Corretta la versione di prima mentre la sua traccia sta nella nuova: anche quella se ne va.
        PacchettoInMemoria y = passo(finita, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01"}).m;
        y = passo(y, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"linea: LN-000002"}).m;
        EXPECT_EQ(versione_di(lettura(y), "CL-000001", 2).before_line_end, giorno("2027-06-10")) << "la nuova fa ancora la linea 1";
        y = passo(y, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m;
        EXPECT_EQ(versione_di(lettura(y), "CL-000001", 1).valid.to, giorno("2027-04-30"));
        EXPECT_FALSE(versione_di(lettura(y), "CL-000001", 1).before_line_end);
    }
}

// Una versione nuova che finisce prima ("al" piu' corto) non eredita la traccia: la sua fine l'ha scritta l'utente. Sabotaggio: la traccia ereditata
// anche cosi' (annullare la fine della linea si rifiuterebbe).
TEST(LineeComandi, LaTracciaNonPassaAUnaVersioneCheFiniscePrima) {
    const PacchettoInMemoria finita = passo(una(), "fine-linee", fine("LN-000001", "2027-05-03")).m;
    const PacchettoInMemoria corta = passo(finita, "cambia-corsa-linea", corsa("CL-000001", "2027-03-01"), {"orario: F-STAZIONE 06:01", "al: 2027-04-16"}).m;
    EXPECT_FALSE(versione_di(lettura(corta), "CL-000001", 2).before_line_end);
    ASSERT_EQ(errore(corta, "fine-linee", annulla("LN-000001")), "");
    const PacchettoInMemoria annullata = passo(corta, "fine-linee", annulla("LN-000001")).m;
    EXPECT_EQ(versione_di(lettura(annullata), "CL-000001", 2).valid.to, giorno("2027-04-16"));
    EXPECT_EQ(versione_di(lettura(passo(annullata, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m), "CL-000001", 1).valid.to, giorno("2027-06-10"));
}

// Una versione che fa anche una linea con una fine piu' lontana: la traccia e' della linea che finisce per prima, quella che l'ha tagliata. Sabotaggi: il
// giorno dell'ultima linea al posto della prima; la traccia tenuta da una linea qualunque che ha una fine; una linea che finisce ancora prima.
TEST(LineeComandi, LaTracciaConDueLineeCheFinisconoInGiorniDiversi) {
    const std::vector<std::string> insieme = {"linea: LN-000001 / da F-STAZIONE / a F-CASTELROVO-ALTO", "linea: LN-000002 / da F-CASTELROVO-ALTO / a F-PRADELLO"};
    PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Un'altra linea"}).m;
    const PacchettoInMemoria la_1_finita = passo(m, "fine-linee", fine("LN-000001", "2027-05-01")).m;
    m = passo(la_1_finita, "fine-linee", fine("LN-000002", "2027-06-01")).m;
    const PacchettoInMemoria due_fini = passo(m, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), insieme).m;
    EXPECT_EQ(versione_di(lettura(due_fini), "CL-000001", 1).before_line_end, giorno("2027-06-10"));
    ASSERT_EQ(errore(due_fini, "fine-linee", annulla("LN-000001;LN-000002")), "");
    EXPECT_EQ(versione_di(lettura(passo(due_fini, "fine-linee", annulla("LN-000001;LN-000002")).m), "CL-000001", 1).valid.to, giorno("2027-06-10"));
    // La versione nuova fa solo la linea 1: annullata la sua fine, la 1 non riprende piu' la fine tagliata, ma quella vera (che la linea 2 non ammette).
    m = passo(due_fini, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"linea: LN-000001"}).m;
    m = passo(m, "fine-linee", annulla("LN-000001")).m;
    EXPECT_EQ(versione_di(lettura(m), "CL-000001", 2).valid.to, giorno("2027-06-10"));
    ERRORE_CON(errore(m, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)), "K-ERR-076", "dovrebbe riprendere la sua fine (2027-06-10), ma la linea LN-000002 finisce il 2027-06-01");
    // La fine riscritta a mano, e poi una linea che finisce prima di quella che aveva messo la traccia: la traccia non e' piu' la sua.
    std::vector<std::string> righe = insieme;
    righe.push_back("al: 2027-04-20");
    m = passo(la_1_finita, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), righe).m;
    EXPECT_EQ(versione_di(lettura(m), "CL-000001", 1).before_line_end, giorno("2027-06-10"));
    m = passo(m, "fine-linee", fine("LN-000002", "2027-04-21")).m;
    m = passo(m, "fine-linee", annulla("LN-000001;LN-000002")).m;
    EXPECT_EQ(versione_di(lettura(m), "CL-000001", 1).valid.to, giorno("2027-04-20")) << "la fine scritta a mano resta";
}

// Una regola sola per ridare le fini. Sabotaggi: una fine ridata oltre la fine della linea, o sopra un'altra versione, o cambiata dopo.
TEST(LineeComandi, UnaFineSiRidaSoloSeTorna) {
    // Cambia a febbraio, poi fine a maggio: tolta la versione 2, la 1 riprenderebbe il 10 giugno, oltre la fine della linea.
    const PacchettoInMemoria cambiata = passo(una(), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01"}).m;
    const PacchettoInMemoria finita = passo(cambiata, "fine-linee", fine("LN-000001", "2027-05-03")).m;
    ERRORE_CON(errore(finita, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)), "K-ERR-076", "ma la linea LN-000001 finisce il 2027-05-03");
    // Un altro cambio ad aprile: tolta la 2, la 1 andrebbe sopra la 3.
    const PacchettoInMemoria tre = passo(cambiata, "cambia-corsa-linea", corsa("CL-000001", "2027-04-01"), {"orario: F-STAZIONE 05:59"}).m;
    ERRORE_CON(errore(tre, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)), "K-ERR-076", "andrebbe sopra la versione 3");
    // La fine della 1 corretta a mano dopo il cambio.
    const PacchettoInMemoria corta = passo(cambiata, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"al: 2027-01-22"}).m;
    ERRORE_CON(errore(corta, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)), "K-ERR-076", "la sua fine e' stata cambiata dopo");
    // La fine della linea annullata dopo aver corretto la versione tagliata.
    const PacchettoInMemoria corretta = passo(finita, "correggi-corsa-linea", corsa("CL-000001", nullptr, 2), {"al: 2027-04-23"}).m;
    ERRORE_CON(errore(corretta, "fine-linee", annulla("LN-000001")), "K-ERR-076", "non finisce piu' il 2027-05-02");
    // Quando torna, torna tutto: la versione 1 riprende la sua fine e il numero 2 non si rida'.
    const Lettura l = lettura(passo(cambiata, "togli-corsa-linea", corsa("CL-000001", nullptr, 2)).m);
    EXPECT_EQ(giorni_della_corsa(l, "CL-000001"), giorni_della_corsa(lettura(una()), "CL-000001"));
    const Lettura l3 = lettura(passo(da_lettura(l), "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:02"}).m);
    EXPECT_EQ(l3.pacchetto.line_register.trips[0].versions.back().number, 3);
}

// --- Togliere ------------------------------------------------------------------------------------------------------------------------------------------

// Sabotaggi: togli di una corsa usata da un turno, o di un calendario usato da altri, accettato; codice di una linea tolta ridato a un'altra.
TEST(LineeComandi, TogliereEChiUsaGliElementi) {
    const auto togli_corsa = [](const PacchettoInMemoria& m) { return errore(m, "togli-corsa-linea", corsa("CL-000001")); };
    ASSERT_EQ(togli_corsa(una()), "");
    ERRORE_CON(togli_corsa(con_turno(una(), "T-LN", {"C-CL-000001"})), "K-ERR-076", "la corsa C-CL-000001 e' usata dal turno T-LN");
    const auto con = [&](const char* file, const std::function<void(JsonDati&)>& f) {
        PacchettoInMemoria m = una();
        cambia(m, file, f);
        return togli_corsa(m);
    };
    ERRORE_CON(con("blocchi.json", [](JsonDati& d) { d["blocchi"].push_back({{"codice", "B-LN"}, {"mezzo", "ALFA-05"}, {"corse", {"C-CL-000001"}}, {"forza", "mezzo_fisso"}}); }),
               "K-ERR-076", "dal blocco B-LN");
    ERRORE_CON(con("aziende.json", [](JsonDati& d) { d["aziende"][0]["modo_corse"]["corse"] = JsonDati::array({{{"corsa", "C-CL-000001"}, {"modo", "out"}}}); }), "K-ERR-076",
               "dal modo delle corse dell'azienda ALFA");
    ERRORE_CON(con("aziende.json", [](JsonDati& d) { d["aziende"][0]["modo_corse"]["servizi"] = JsonDati::array({{{"servizio", "S-LN-000001"}, {"modo", "out"}}}); }), "K-ERR-076",
               "il servizio S-LN-000001 e' usato dal modo");
    ERRORE_CON(con("turni.json", [](JsonDati& d) { per_codice_json(d["turni"], "T-RISERVA")["calendario"] = "CAL-LN-000001"; }), "K-ERR-076", "il calendario CAL-LN-000001 e' usato dal turno");
    ERRORE_CON(con("turni.json", [](JsonDati& d) { per_codice_json(d["turni"], "T-PRIMO")["elementi"][0]["calendario"] = "CAL-CL-000001"; }), "K-ERR-076", "da un'attivita' del turno T-PRIMO");
    ERRORE_CON(con("calendari.json", [](JsonDati& d) { per_codice_json(d["calendari"], "CAL-LV-FER")["aggiunge"] = {{"calendari", {"CAL-LN-000001"}}}; }), "K-ERR-076",
               "il calendario CAL-LN-000001 e' usato dal calendario CAL-LV-FER");
    ERRORE_CON(con("servizi_fissi.json", [](JsonDati& d) { d["servizi_fissi"][0]["calendario"] = "CAL-CL-000001"; }), "K-ERR-076", "dal servizio fisso SF-MER");
    ERRORE_CON(con("calendari.json", [](JsonDati& d) { per_codice_json(d["calendari"], "CAL-LV-FER")["base"] = "CAL-CL-000001"; }), "K-ERR-076", "dal calendario CAL-LV-FER");
    ERRORE_CON(con("corse.json", [](JsonDati& d) { per_codice_json(d["corse"], "C-LIN-533")["servizi"].push_back("S-LN-000001"); }), "K-ERR-076", "dalla corsa C-LIN-533");
    ERRORE_CON(con("corse.json", [](JsonDati& d) { per_codice_json(d["corse"], "C-LIN-533")["calendario"] = "CAL-CL-000001"; }), "K-ERR-076", "dalla corsa C-LIN-533");
    ERRORE_CON(con("scuole.json", [](JsonDati& d) {
                   d["schema_versione"] = 2;
                   d["scuole"][0]["calendario"] = "CAL-CL-000001";
               }),
               "K-ERR-076", "dalla scuola");
    // Una correzione che lascia una linea senza versioni: gli stessi rifiuti.
    PacchettoInMemoria m = due();
    cambia(m, "aziende.json", [](JsonDati& d) { d["aziende"][0]["modo_corse"]["servizi"] = JsonDati::array({{{"servizio", "S-LN-000002"}, {"modo", "out"}}}); });
    ERRORE_CON(errore(m, "correggi-corsa-linea", corsa("CL-000002", nullptr, 1), {"linea: LN-000001"}), "K-ERR-076", "il servizio S-LN-000002 e' usato");
    // Una linea fatta insieme a un'altra non si toglie; da sola si', e il suo codice non torna.
    ERRORE_CON(errore(due(), "togli-linea", [](auto& p) { p.linea = "LN-000002"; }), "K-ERR-076", "la fa insieme a un'altra linea");
    m = passo(una(), "togli-linea", [](auto& p) { p.linea = "LN-000001"; }).m;
    Lettura l = lettura(m);
    EXPECT_TRUE(l.pacchetto.line_register.lines.empty());
    EXPECT_TRUE(l.pacchetto.line_register.trips.empty());
    EXPECT_EQ(Index(l.pacchetto).service("S-LN-000001"), nullptr);
    EXPECT_EQ(Index(l.pacchetto).lot("LOTTO-A"), nullptr) << "senza servizi il gruppo se ne va";
    EXPECT_EQ(l.pacchetto.line_register.lot("LOTTO-A")->note, "Affidato a settembre.") << "nome e nota restano nel registro";
    l = lettura(passo(m, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, kRigheBC).m);
    EXPECT_EQ(l.pacchetto.line_register.lines[0].code, "LN-000002");
    EXPECT_EQ(l.pacchetto.line_register.trips[0].code, "CL-000002");
    ERRORE_CON(errore(una(), "togli-linea", [](auto& p) { p.linea = "LN-000009"; }), "K-ERR-077", "La linea 'LN-000009' non c'e'");
}

// --- I turni e gli errori nuovi --------------------------------------------------------------------------------------------------------------------------

// Sabotaggi: turni cambiati da soli da un comando; il consiglio "sostituisci" al posto di "aggiungi".
TEST(LineeComandi, ITurniSeguonoEIlRestoSiDice) {
    PacchettoInMemoria m = con_turno(una(), "T-LN", {"C-CL-000001"});
    cambia(m, "blocchi.json", [](JsonDati& d) { d["blocchi"].push_back({{"codice", "B-LN"}, {"mezzo", "ALFA-05"}, {"corse", {"C-CL-000001"}}, {"forza", "mezzo_fisso"}}); });
    cambia(m, "aziende.json", [](JsonDati& d) { d["aziende"][0]["modo_corse"]["corse"] = JsonDati::array({{{"corsa", "C-CL-000001"}, {"modo", "out"}}}); });
    const auto altri = [](const PacchettoInMemoria& x) {
        std::map<std::string, JsonDati> v;
        for (const char* f : {"blocchi.json", "aziende.json", "servizi_fissi.json", "assegnazioni.json", "rotazioni.json"}) v[f] = documento(x, f);
        return v;
    };
    const auto nel_turno = [](const PacchettoInMemoria& x) {
        std::vector<std::string> v;
        const JsonDati t = documento(x, "turni.json");
        for (const JsonDati& y : t.at("turni"))
            if (y.at("codice") == "T-LN")
                for (const JsonDati& e : (y.contains("versioni") ? y.at("versioni")[0] : y).at("elementi")) v.push_back(e.at("corsa").get<std::string>());
        return v;
    };
    using Corse = std::vector<std::string>;
    // Due minuti prima: la corsa nuova e' nel turno, prima della vecchia (in ordine di orario), che resta per i giorni prima. Il resto non cambia da solo, e si dice.
    const Passo x = passo(m, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01"});
    EXPECT_EQ(altri(m), altri(x.m));
    EXPECT_EQ(nel_turno(x.m), (Corse{"C-CL-000001-V2", "C-CL-000001"}));
    EXPECT_TRUE(contiene(x.uscita, "I TURNI CHE SEGUONO (con lo stesso comando):\n  - turno T-LN, dal 2027-02-01 al 2027-06-10")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "fa la corsa C-CL-000001-V2 al posto di C-CL-000001")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "aggiungi la corsa")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "Da fare a mano (il programma non li cambia):")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "nel blocco B-LN aggiungi anche la corsa C-CL-000001-V2, senza togliere C-CL-000001")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "la scelta \"out\" scritta per la corsa C-CL-000001 (aziende.json, modo_corse, azienda ALFA) non vale per C-CL-000001-V2")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "SI DEVE FARE")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "il foglio va tolto")) << x.uscita;
    // Il pacchetto torna: nessun errore e nessun giorno senza turno.
    EXPECT_EQ(controlla(x.m).errori_nei_dati, 0) << controlla(x.m).testo();
    EXPECT_FALSE(contiene(controlla(x.m).testo(), "K-CTR-080: La corsa C-CL")) << controlla(x.m).testo();
    // Due minuti dopo: la corsa nuova va dopo.
    EXPECT_EQ(nel_turno(passo(m, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:05"}).m), (Corse{"C-CL-000001", "C-CL-000001-V2"}));
    // La fine: il turno resta scritto, e non cambia.
    const Passo f = passo(m, "fine-linee", fine("LN-000001", "2027-05-03"));
    EXPECT_EQ(altri(m), altri(f.m));
    EXPECT_EQ(documento(f.m, "turni.json"), documento(m, "turni.json"));
    EXPECT_TRUE(contiene(f.uscita, "nel turno T-LN la corsa C-CL-000001 dal 2027-05-03 non gira piu': lasciarla scritta, serve ai giorni prima")) << f.uscita;
}

// In un anello il consiglio segue il passaggio del turno, non il primo con quel luogo (correzioni dell'arbitro, punto 3). Sabotaggi: la prima volta; un'ora
// detta anche quando il passaggio non si riconosce.
TEST(LineeComandi, IlPezzoDelTurnoSegueIlPassaggio) {
    const std::vector<std::string> anello = {"nome: Anello", "corsa: Anello", "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi, martedi",
                                             "fermata: 06:00 / F-STAZIONE", "fermata: 06:20 / F-PRADELLO", "fermata: 06:40 / F-STAZIONE", "fermata: 07:00 / F-LAGOBELLO"};
    PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, anello).m;
    m = con_turno(con_turno(m, "T-LN", {"C-CL-000002"}), "T-PRIMA", {"C-CL-000002"});
    const auto pezzi = [&](const JsonDati& cambio) {
        cambia(m, "turni.json", [&](JsonDati& d) {
            per_codice_json(d["turni"], "T-LN")["elementi"][0]["da"] = cambio;
            per_codice_json(d["turni"], "T-PRIMA")["elementi"][0]["a"] = cambio;
        });
    };
    pezzi({{"luogo", "F-STAZIONE"}, {"orario", "06:40"}});
    const auto di = [](const PacchettoInMemoria& x, const char* turno, const char* capo) {
        JsonDati d = documento(x, "turni.json");
        const JsonDati elementi = per_codice_json(d["turni"], turno).at("versioni")[0].at("elementi");
        for (const JsonDati& e : elementi)
            if (e.at("corsa") == "C-CL-000002-V2") return e.contains(capo) ? e.at(capo) : JsonDati("intera");
        return JsonDati("non c'e'");
    };
    // Cambiano gli orari: lo stesso passaggio (il secondo in stazione), con la sua ora nuova.
    for (const char* ora : {"06:42", "06:38"}) {
        const Passo p = passo(m, "cambia-corsa-linea", corsa("CL-000002", "2027-02-01"), {std::string("orario: F-STAZIONE/2 ") + ora});
        EXPECT_EQ(di(p.m, "T-LN", "da"), JsonDati({{"luogo", "F-STAZIONE"}, {"orario", ora}}));
        EXPECT_EQ(di(p.m, "T-PRIMA", "a"), JsonDati({{"luogo", "F-STAZIONE"}, {"orario", ora}}));
        EXPECT_TRUE(contiene(p.uscita, std::string("al posto di C-CL-000002, da F-STAZIONE ") + ora + " alla fine")) << p.uscita;
        EXPECT_TRUE(contiene(p.uscita, std::string("al posto di C-CL-000002, dall'inizio a F-STAZIONE ") + ora)) << p.uscita;
    }
    // Una fermata in piu' altrove: il luogo c'e' ancora due volte, ma le fermate non sono piu' le stesse. Non si indovina: ci si ferma.
    for (const std::vector<std::string>& righe : {std::vector<std::string>{"togli fermata: F-STAZIONE/1", "aggiungi fermata dopo F-LAGOBELLO: 07:20 / F-STAZIONE"},
                                                  {"togli fermata: F-STAZIONE/2"}, {"fermata: 06:05 / F-PRADELLO", "fermata: 06:30 / F-LAGOBELLO"}}) {
        const std::string e = errore(m, "cambia-corsa-linea", corsa("CL-000002", "2027-02-01"), righe);
        ERRORE_CON(e, "K-ERR-083", "non si riconosce");
        for (const char* t : {"\"turno T-LN: pezzo: da LUOGO / a LUOGO\"", "\"turno T-PRIMA: pezzo: da LUOGO / a LUOGO\""}) EXPECT_TRUE(contiene(e, t)) << e;
    }
    // Un luogo che la corsa tocca una volta sola, prima e dopo, si riconosce anche se le altre fermate cambiano.
    pezzi({{"luogo", "F-PRADELLO"}});
    const Passo p = passo(m, "cambia-corsa-linea", corsa("CL-000002", "2027-02-01"), {"aggiungi fermata prima F-PRADELLO: 06:10 / F-CASTELROVO-ALTO", "orario: F-PRADELLO 06:24"});
    EXPECT_EQ(di(p.m, "T-LN", "da"), JsonDati({{"luogo", "F-PRADELLO"}}));
    EXPECT_EQ(controlla(p.m).errori_nei_dati, 0) << controlla(p.m).testo();
}

// Sabotaggio: un errore nuovo di kzero controlla non detto dal comando.
TEST(LineeComandi, GliErroriNuoviSiDicono) {
    PacchettoInMemoria m = con_turno(una(), "T-LN", {"C-CL-000001"});
    cambia(m, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].push_back({{"data", "2027-03-03"}, {"turno", "T-LN"}, {"mezzo", "ALFA-05"}}); });
    ASSERT_EQ(controlla(m).errori_nei_dati, 0) << controlla(m).testo();
    const Passo x = passo(m, "fine-linee", fine("LN-000001", "2027-02-01"));
    EXPECT_TRUE(contiene(x.uscita, "ERRORI NUOVI nei dati: kzero giornata resta ferma finche' non si sistemano.\n  Errore K-CTR-058: L'assegnazione del turno T-LN")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "il turno T-LN ha assegnazioni del singolo giorno in cui la corsa C-CL-000001 non gira piu' (2027-03-03)")) << x.uscita;
    EXPECT_EQ(controlla(x.m).quanti("K-CTR-058"), 1);
    // K-049: con un cambio il turno segue, e l'assegnazione vale ancora.
    const Passo segue = passo(m, "cambia-corsa-linea", corsa("CL-000001", "2027-02-01"), {"orario: F-STAZIONE 06:01"});
    EXPECT_EQ(controlla(segue.m).errori_nei_dati, 0) << controlla(segue.m).testo();
    EXPECT_TRUE(contiene(segue.uscita, "il turno T-LN ha assegnazioni del singolo giorno in cui la corsa C-CL-000001 non gira piu' (2027-03-03): controllare persona e mezzo")) << segue.uscita;
    // Un errore che c'era gia' non e' nuovo, nemmeno se la sua posizione cambia; "correggi" non si ferma per lui.
    PacchettoInMemoria rotto = una();
    cambia(rotto, "corse.json", [](JsonDati& d) { d["corse"].push_back({{"codice", "C-ROTTA"}, {"servizi", {"S-LIN-B610"}}, {"calendario", "CAL-CHE-NON-CE"},
                                                                       {"passaggi", {{{"luogo", "F-STAZIONE"}, {"orario", "08:00"}}, {{"luogo", "F-PRADELLO"}, {"orario", "08:20"}}}}}); });
    EXPECT_EQ(errore(rotto, "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-PRADELLO 06:28"}), "");
    EXPECT_EQ(errore(rotto, "togli-corsa-linea", corsa("CL-000001")), "") << "togliendo la corsa la posizione dell'altra scorre";
    // Un errore che c'era gia' in altri giorni e' nuovo per i giorni in piu': P-LN fa T-LN e T-ALTRO (dalle 06:30), che fino al 31/12 si sovrappongono
    // (la versione 1 arriva alle 06:35) e poi no (la 2 alle 06:27). Corretta la 2 alle 06:35, si sovrappongono anche dopo.
    PacchettoInMemoria doppio = passo(una(), "correggi-corsa-linea", corsa("CL-000001", nullptr, 1), {"orario: F-PRADELLO 06:35"}).m;
    doppio = passo(doppio, "cambia-corsa-linea", corsa("CL-000001", "2027-01-01"), {"orario: F-PRADELLO 06:27"}).m;
    doppio = passo(doppio, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; },
                   {"nome: Dopo", "corsa: C-B delle 6.30", "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi, martedi, mercoledi, giovedi, venerdi",
                    "fermata: 06:30 / F-PRADELLO", "fermata: 06:55 / F-STAZIONE / km 13"}).m;
    doppio = con_turno(con_turno(doppio, "T-LN", {"C-CL-000001", "C-CL-000001-V2"}), "T-ALTRO", {"C-CL-000002"});
    ASSERT_EQ(controlla(doppio).quanti("K-CTR-063"), 1) << controlla(doppio).testo();
    const std::string e = errore(doppio, "correggi-corsa-linea", corsa("CL-000001", nullptr, 2), {"orario: F-PRADELLO 06:35"});
    ERRORE_CON(e, "K-ERR-078", "K-CTR-063");
    EXPECT_FALSE(contiene(e, "2026-")) << "solo i giorni in piu': " << e;
}

// --- Informazioni ----------------------------------------------------------------------------------------------------------------------------------------------

// P13: il calendario di base finisce prima della versione, o comincia dopo.
TEST(LineeComandi, IlCalendarioDiBasePiuCorto) {
    std::vector<std::string> righe = kRigheBC;
    righe[5] = "al: 2028-06-09";
    std::string u = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe).uscita;
    EXPECT_TRUE(contiene(u, "il calendario di base CAL-FERIALI finisce il 2027-08-31: dopo quel giorno la corsa non gira.")) << u;
    EXPECT_TRUE(contiene(u, "Avviso K-CTR-253")) << u;
    righe = kRigheBC;
    righe[4] = "dal: 2026-06-15";
    u = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe).uscita;
    EXPECT_TRUE(contiene(u, "il calendario di base CAL-FERIALI comincia il 2026-09-01: prima di quel giorno la corsa non gira.")) << u;
    u = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, kRigheBC).uscita;
    EXPECT_FALSE(contiene(u, "il calendario di base")) << u;
}

// D5: i km totali. Sabotaggi: km non scritti mostrati come 0 nell'elenco; il totale mancante scritto 0.
TEST(LineeComandi, IKmNellElenco) {
    const auto con = [](const char* km) {
        std::vector<std::string> righe = kRigheBC;
        if (km) righe[12] = km;
        else righe.pop_back();
        return passo(demo_m(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, [&] {
                   righe.erase(righe.begin() + 1);
                   return righe;
               }()).m;
    };
    PacchettoInMemoria m = con("km totali: pieni 49");
    EXPECT_TRUE(contiene(elenco(m), "km pieni 49, km vuoti non scritti.")) << elenco(m);
    EXPECT_FALSE(per_codice_json(*std::make_unique<JsonDati>(documento(m, "corse.json").at("corse")), "C-CL-000001").contains("km_totali"));
    m = con(nullptr);
    EXPECT_TRUE(contiene(elenco(m), "km pieni non scritti, km vuoti non scritti.")) << elenco(m);
    const JsonDati j = JsonDati::parse(elenco(m, {}, true));
    EXPECT_EQ(j.at("linee").at(0).at("corse").at(0).at("km_pieni"), JsonDati::parse(R"({"km":null,"da":"non_scritti"})"));
    EXPECT_TRUE(contiene(elenco(due()), "km pieni 20,5 (somma delle righe, totale non scritto), km vuoti 0 (somma delle righe, totale non scritto)")) << elenco(due());
    EXPECT_TRUE(contiene(elenco(due()), "km pieni 13,5, km vuoti 0.")) << elenco(due());
}

TEST(LineeComandi, LElenco) {
    const std::string t = elenco(due());
    EXPECT_TRUE(contiene(t, "Lotto LOTTO-A (Lotto A), contratto CT-LIN:\nLinea LN-000001 (La linea delle 6.03), contratto CT-LIN: gira nel periodo del pacchetto.\n")) << t;
    EXPECT_TRUE(contiene(t, "Fuori dai lotti:\nLinea LN-000002")) << t;
    EXPECT_TRUE(contiene(t, "05:50 F-LAGOBELLO - 06:29 F-PRADELLO; il suo pezzo e' da F-LAGOBELLO a F-STAZIONE, il resto e' di LN-000001")) << t;
    const std::string solo = elenco(due(), [](auto& p) { p.lotto = "LOTTO-A"; });
    EXPECT_FALSE(contiene(solo, "Linea LN-000002")) << solo;
    // Una linea estiva dell'anno scorso: non gira nel periodo, e non e' un problema.
    std::vector<std::string> righe = kRigheBC;
    righe[4] = "dal: 2026-06-15";
    righe[5] = "al: 2026-08-28";
    const PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe).m;
    EXPECT_TRUE(contiene(elenco(m), "Linea LN-000002 (La linea delle 6.03), contratto CT-LIN: non gira nel periodo del pacchetto.")) << elenco(m);
    ERRORE_CON(errore([&] { elenco(m, [](auto& p) { p.linea = "LN-000009"; }); }), "K-ERR-077", "LN-000009");
    EXPECT_TRUE(contiene(elenco(demo_m()), "Il registro delle linee e' vuoto"));
}

// --- I lotti (D3) -----------------------------------------------------------------------------------------------------------------------------------------------

TEST(LineeComandi, ILotti) {
    const auto lotto = [](const char* codice, const char* contratto = "", bool togli = false) {
        return [=](kzero::api::Parametri& p) {
            p.lotto = codice;
            p.contratto = contratto;
            p.togli = togli;
        };
    };
    ERRORE_CON(errore(una(), "lotto-linee", lotto("LOTTO-B"), {"nome: Lotto B"}), "K-ERR-013", "--contratto");
    ERRORE_CON(errore(una(), "lotto-linee", lotto("LOTTO-A", "CT-SCU"), {"nome: Altro"}), "K-ERR-076", "il contratto di un lotto non si cambia");
    ERRORE_CON(errore(una(), "lotto-linee", lotto("CAL-FERIALI", "CT-LIN")), "K-ERR-076", "e' gia' di un altro elemento");
    // Un nome corretto arriva anche in gruppi_servizi.json.
    PacchettoInMemoria m = passo(una(), "lotto-linee", lotto("LOTTO-A"), {"nome: Lotto A della valle"}).m;
    EXPECT_EQ(Index(lettura(m).pacchetto).lot("LOTTO-A")->name, "Lotto A della valle");
    EXPECT_EQ(controlla(m).quanti("K-CTR-251"), 0) << controlla(m).testo();
    ERRORE_CON(errore(m, "lotto-linee", lotto("LOTTO-A", "", true)), "K-ERR-076", "ha ancora delle linee (LN-000001)");
    // LOTTO-2 c'e' gia' in gruppi_servizi.json, con servizi che non sono linee e il contratto CT-SCU: si copia, e il gruppo non cambia.
    const Passo x = passo(una(), "lotto-linee", lotto("LOTTO-2"));
    EXPECT_TRUE(contiene(x.uscita, "copiato nel registro (nome, contratto e nota)")) << x.uscita;
    EXPECT_EQ(lettura(x.m).pacchetto.line_register.lot("LOTTO-2")->name, "Lotto 2 Valle Alta");
    EXPECT_EQ(lettura(x.m).pacchetto.line_register.lot("LOTTO-2")->contract.code, "CT-SCU");
    EXPECT_EQ(documento(x.m, "gruppi_servizi.json"), documento(una(), "gruppi_servizi.json"));
    // Lo stesso da nuova-linea: il lotto scritto a mano si copia alla prima linea che ci entra, e i suoi servizi restano.
    std::vector<std::string> righe = kRigheBC;
    righe[1] = "lotto: LOTTO-2";
    m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-SCU"; }, righe).m;
    EXPECT_EQ(Index(lettura(m).pacchetto).lot("LOTTO-2")->services.size(), 4u);
    ERRORE_CON(errore(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe), "K-ERR-076", "il lotto LOTTO-2 e' del contratto CT-SCU");
    // Tolto dal registro, il gruppo con i servizi che non sono linee resta com'era.
    const Passo y = passo(x.m, "lotto-linee", lotto("LOTTO-2", "", true));
    EXPECT_EQ(lettura(y.m).pacchetto.line_register.lot("LOTTO-2"), nullptr);
    EXPECT_EQ(documento(y.m, "gruppi_servizi.json"), documento(una(), "gruppi_servizi.json"));
    EXPECT_TRUE(contiene(y.uscita, "resta: ha servizi che non sono linee")) << y.uscita;
    // La fine di un lotto con anche servizi che non sono linee: non cambiano, e si dicono.
    EXPECT_TRUE(contiene(passo(m, "fine-linee", lotto_fine("LOTTO-2", "2027-05-03")).uscita, "non cambiano (S-SCU-AM, S-SCU-RM, S-VAL-3)"));
}

// Un registro cambiato a mano che non torna ferma tutti i comandi: prima va rimesso com'era.
TEST(LineeComandi, UnRegistroIncoerenteFermaIComandi) {
    PacchettoInMemoria m = una();
    cambia(m, "linee.json", [](JsonDati& d) { d["linee"][0]["lotto"] = "LOTTO-CHE-NON-CE"; });
    ERRORE_CON(errore(m, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Un'altra"}), "K-ERR-076", "il registro delle linee ha un errore (K-CTR-254");
}

}  // namespace
