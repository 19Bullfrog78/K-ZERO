// K-Zero - prove della riservatezza dei comandi delle linee (K-045, correzioni dell'arbitro, punto 1): nelle uscite i problemi passano dalla regola
// di kzero controlla (problemi_mostrati.hpp), con le opzioni del comando; nei rifiuti solo codici, anche con le opzioni. Sul pacchetto in memoria
// (linea_su); il registro degli accessi e gli utenti con meno permessi li provano le prove sul programma (tests/programma/riservatezza_k045.cmake).
// Dati inventati.
#include <gtest/gtest.h>

#include "linee_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::linee;

namespace {

const PacchettoInMemoria& una() {
    static const PacchettoInMemoria m = con_una_linea(pacchetto_demo());
    return m;
}
// Il lunedi' 10/5/2027 il turno T-LN e' di P-LN (Verdi Lino), in ferie quel giorno (K-CTR-067: un'assenza, dato personale), con ALFA-01, un mezzo da
// noleggio che non puo' fare le linee (K-CTR-069: dipende dal tipo di servizio, dato particolare).
PacchettoInMemoria con_assegnazione(PacchettoInMemoria m, bool assente, bool mezzo_sbagliato) {
    if (assente) cambia(m, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-LN"}, {"tipo", "FERIE"}, {"dal", "2027-05-10"}, {"al", "2027-05-10"}}); });
    cambia(m, "assegnazioni.json", [&](JsonDati& d) {
        d["assegnazioni"].push_back({{"data", "2027-05-10"}, {"turno", "T-LN"}, {"persona", "P-LN"}, {"mezzo", mezzo_sbagliato ? "ALFA-01" : "ALFA-05"}});
    });
    return m;
}
// La linea finisce il 3/5: il 10/5 la corsa non gira e quei due errori non ci sono. Annullata la fine, ci sono.
PacchettoInMemoria finita(bool assente, bool mezzo_sbagliato) {
    const PacchettoInMemoria m = passo(con_turno(una(), "T-LN", {"C-CL-000001"}), "fine-linee", [](auto& p) {
                                     p.linee = "LN-000001";
                                     p.dal = giorno("2027-05-03");
                                     p.decisa_da = "committente";
                                 }).m;
    return con_assegnazione(m, assente, mezzo_sbagliato);
}
// Lo stesso con la versione corretta al 30/4: rimessa la sua fine, "correggi" si ferma per quegli errori.
PacchettoInMemoria accorciata(bool assente, bool mezzo_sbagliato) {
    const PacchettoInMemoria m = passo(con_turno(una(), "T-LN", {"C-CL-000001"}), "correggi-corsa-linea", [](auto& p) {
                                     p.corsa = "CL-000001";
                                     p.versione = 1;
                                 }, {"al: 2027-04-30"}).m;
    return con_assegnazione(m, assente, mezzo_sbagliato);
}
std::string annulla(const PacchettoInMemoria& m, bool personali, bool particolari, bool json = false) {
    return passo(m, "fine-linee", [=](auto& p) {
               p.linee = "LN-000001";
               p.togli = true;
               p.includi_dati_personali = personali;
               p.includi_dati_particolari = particolari;
               if (json) p.formato = kzero::api::Formato::Json;
           }).uscita;
}
std::string rifiuto(const PacchettoInMemoria& m, bool personali, bool particolari, bool anteprima = false) {
    return errore(m, "correggi-corsa-linea", [=](auto& p) {
        p.corsa = "CL-000001";
        p.versione = 1;
        p.includi_dati_personali = personali;
        p.includi_dati_particolari = particolari;
    }, {"al: 2027-06-10"}, "2026-09-03", anteprima);
}
const char* const kFerma = "ERRORI NUOVI nei dati: kzero giornata resta ferma finche' non si sistemano.\n";
const char* const kUnoRiservato =
    "Problemi sui dati particolari (salute), non elencati uno per uno: 1 errore e nessun avviso. Per vederli: --includi-dati-particolari.\n";
#define C_E(testo, parte) EXPECT_TRUE(contiene(testo, parte)) << "manca: " << (parte) << "\nin: " << (testo)
#define NON_C_E(testo, parte) EXPECT_FALSE(contiene(testo, parte)) << "c'e' e non deve: " << (parte) << "\nin: " << (testo)

}  // namespace

// Sabotaggi: gli errori nuovi con tutte le classi accese; un errore riservato mostrato, o non detto.
TEST(LineeRiservatezza, GliErroriNuoviSeguonoLeOpzioni) {
    const PacchettoInMemoria m = finita(true, true);
    // Senza opzioni: la persona con il codice, senza il nome e senza l'assenza; quello che dipende dal tipo si conta soltanto.
    std::string t = annulla(m, false, false);
    C_E(t, std::string(kFerma) + "  Errore K-CTR-067: L'assegnazione del 2027-05-10 da' il turno T-LN a P-LN, che quel giorno non puo' farlo (dati personali: riservati).\n  " +
               kUnoRiservato);
    for (const char* x : {"Verdi Lino", "assente", "FERIE", "K-CTR-069", "ALFA-01"}) NON_C_E(t, x);
    // Solo i dati personali.
    t = annulla(m, true, false);
    C_E(t, "Errore K-CTR-067: L'assegnazione del 2027-05-10 da' il turno T-LN a P-LN (Verdi Lino), che quel giorno e' assente (FERIE).");
    C_E(t, kUnoRiservato);
    for (const char* x : {"K-CTR-069", "ALFA-01"}) NON_C_E(t, x);
    // Solo i particolari: il mezzo si vede, il nome e l'assenza no.
    t = annulla(m, false, true);
    C_E(t, "Errore K-CTR-069: Nel turno T-LN il mezzo ALFA-01");
    C_E(t, "a P-LN, che quel giorno non puo' farlo (dati personali: riservati).");
    for (const char* x : {"Verdi Lino", "FERIE", "non elencati uno per uno"}) NON_C_E(t, x);
    // Tutti e due.
    t = annulla(m, true, true);
    C_E(t, "P-LN (Verdi Lino), che quel giorno e' assente (FERIE).");
    C_E(t, "Errore K-CTR-069: Nel turno T-LN il mezzo ALFA-01");
    NON_C_E(t, "non elencati uno per uno");
}

TEST(LineeRiservatezza, GliErroriNuoviInJson) {
    const PacchettoInMemoria m = finita(true, true);
    const auto codici = [](const JsonDati& j) {
        std::vector<std::string> v;
        for (const JsonDati& e : j.at("errori_nuovi")) v.push_back(e.at("codice").get<std::string>());
        return v;
    };
    std::string t = annulla(m, false, false, true);
    JsonDati j = JsonDati::parse(t);
    EXPECT_EQ(codici(j), (std::vector<std::string>{"K-CTR-067"}));
    EXPECT_EQ(j.at("problemi_riservati"), JsonDati::parse(R"({"errori": 1, "avvisi": 0})"));
    EXPECT_EQ(j.at("non_verificato"), JsonDati::array());
    EXPECT_EQ(j.at("giornata_ferma"), true);
    for (const char* x : {"Verdi Lino", "assente", "FERIE", "K-CTR-069", "ALFA-01"}) NON_C_E(t, x);
    j = JsonDati::parse(annulla(m, true, false, true));
    EXPECT_EQ(codici(j), (std::vector<std::string>{"K-CTR-067"}));
    C_E(j.at("errori_nuovi").at(0).at("messaggio").get<std::string>(), "P-LN (Verdi Lino), che quel giorno e' assente (FERIE)");
    EXPECT_EQ(j.at("problemi_riservati").at("errori"), 1);
    j = JsonDati::parse(annulla(m, true, true, true));
    EXPECT_EQ(codici(j).size(), 2u);
    EXPECT_EQ(j.at("problemi_riservati").at("errori"), 0);
}

// Un errore riservato, da solo, ferma la giornata come gli altri: si dice che c'e'. Sabotaggio: riservato = non ferma niente.
TEST(LineeRiservatezza, UnErroreRiservatoDaSoloFermaLaGiornata) {
    const PacchettoInMemoria m = finita(false, true);
    const std::string t = annulla(m, false, false);
    C_E(t, std::string(kFerma) + "  " + kUnoRiservato);
    NON_C_E(t, "Errore K-CTR");
    NON_C_E(t, "orari di lavoro");
    const JsonDati j = JsonDati::parse(annulla(m, false, false, true));
    EXPECT_EQ(j.at("giornata_ferma"), true);
    EXPECT_EQ(j.at("errori_nuovi"), JsonDati::array());
    EXPECT_EQ(j.at("problemi_riservati").at("errori"), 1);
}

// Gli errori del piano (gli orari di lavoro di una persona), senza e con le opzioni: la stessa regola, e non fermano la giornata.
TEST(LineeRiservatezza, GliErroriDelPianoSeguonoLeOpzioni) {
    std::vector<std::string> righe = kRigheBC;
    righe[8] = "fermata: 06:00 / F-STAZIONE";
    righe[11] = "fermata: 11:10 / F-PRADELLO / km 5,1";   // 5 ore e 10 di guida di fila: oltre le 5 ore (L. 138, art. 5)
    PacchettoInMemoria m = passo(una(), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, righe).m;
    m = passo(m, "fine-linee", [](auto& p) {
            p.linee = "LN-000002";
            p.dal = giorno("2026-09-21");
            p.decisa_da = "committente";
        }).m;
    // Con il turno scritto dopo la fine, nei giorni che restano l'errore c'e' gia': i giorni nuovi sono quelli dal 21/9.
    m = con_turno(m, "T-LUNGO", {"C-CL-000002"}, "CAL-LV-FER");
    const auto riapri = [&](bool personali, bool particolari, bool json) {
        return passo(m, "fine-linee", [=](auto& p) {
                   p.linee = "LN-000002";
                   p.togli = true;
                   p.includi_dati_personali = personali;
                   p.includi_dati_particolari = particolari;
                   if (json) p.formato = kzero::api::Formato::Json;
               }).uscita;
    };
    const std::string senza = riapri(false, false, false), con = riapri(true, true, false);
    C_E(con, "ERRORI NUOVI sugli orari di lavoro (non fermano niente, ma vanno guardati):\n  Errore K-CTR-1");
    C_E(con, "P-LN (Verdi Lino)");
    C_E(senza, "ERRORI NUOVI sugli orari di lavoro (non fermano niente, ma vanno guardati):\n  ");
    NON_C_E(senza, "Verdi Lino");
    NON_C_E(senza, "kzero giornata resta ferma");
    // Le stesse uscite di kzero controlla, problema per problema: chi ha le stesse opzioni vede lo stesso.
    const Lettura dopo = lettura(passo(m, "fine-linee", [](auto& p) {
                                     p.linee = "LN-000002";
                                     p.togli = true;
                                 }).m);
    for (const kzero::api::Visibilita v : {kzero::api::Visibilita{false, false}, {true, false}, {false, true}, {true, true}}) {
        std::set<std::string> controlla;
        const kzero::api::Resoconto r = kzero::api::controlla_lettura(dopo, v);
        for (const kzero::api::ProblemaPresentato& p : r.problemi)
            if (p.livello == kzero::api::Livello::Errore) controlla.insert(p.codice);
        const JsonDati j = JsonDati::parse(riapri(v.personali, v.particolari, true));
        std::set<std::string> comando;
        for (const JsonDati& e : j.at("errori_nuovi")) {
            EXPECT_EQ(e.at("piano"), true);
            comando.insert(e.at("codice").get<std::string>());
        }
        EXPECT_EQ(comando, controlla) << v.personali << v.particolari;
        EXPECT_EQ(j.at("problemi_riservati").at("errori"), r.errori_riservati) << v.personali << v.particolari;
        EXPECT_EQ(j.at("giornata_ferma"), false);
    }
}

// I rifiuti con --scrivi: solo codici, anche con le opzioni (non lasciano nessuna voce nel registro degli accessi). Un errore riservato ferma
// come gli altri, e si dice solo che c'e'. Sabotaggi: il rifiuto con le classi delle opzioni, o tutte; un errore riservato che non ferma.
TEST(LineeRiservatezza, IRifiutiDiconoSoloCodici) {
    for (const auto& [personali, particolari] : {std::pair<bool, bool>{false, false}, {true, false}, {false, true}, {true, true}}) {
        std::string e = rifiuto(accorciata(true, false), personali, particolari);
        EXPECT_EQ(e.substr(0, 9), "K-ERR-078") << e;
        C_E(e, "K-CTR-067: L'assegnazione del 2027-05-10 da' il turno T-LN a P-LN, che quel giorno non puo' farlo (dati personali: riservati).");
        for (const char* x : {"Verdi Lino", "assente", "FERIE", "(salute)"}) NON_C_E(e, x);
        e = rifiuto(accorciata(false, true), personali, particolari);
        EXPECT_EQ(e.substr(0, 9), "K-ERR-078") << e;
        C_E(e, "un errore nuovo");
        C_E(e, "1 errore sui dati particolari (salute)");
        C_E(e, "Niente e' cambiato.");
        for (const char* x : {"K-CTR-069", "ALFA-01", "LINEA", "Per vederli"}) NON_C_E(e, x);
        // Il registro che non torna (K-ERR-076): i codici, senza nessun nome.
        PacchettoInMemoria m = una();
        cambia(m, "linee.json", [](JsonDati& d) { d["lotti"][0]["contratto"] = "CT-SCU"; });
        e = rifiuto(m, personali, particolari);
        EXPECT_EQ(e.substr(0, 9), "K-ERR-076") << e;
        C_E(e, "K-CTR-254");
        C_E(e, "CT-SCU");
        for (const char* x : {"Lotto A", "La linea delle 6.03", "Linee e supporto"}) NON_C_E(e, x);
    }
}

// K-046 (punto 0b): in anteprima la voce del registro c'e', con le classi delle opzioni: li' il rifiuto le segue, e dice quale errore e' e i nomi. Senza
// opzioni e' quello di --scrivi, parola per parola. Sabotaggi: in anteprima il rifiuto dice i nomi senza opzioni; con --scrivi li dice con le opzioni.
TEST(LineeRiservatezza, UnRifiutoInAnteprimaSegueLeOpzioni) {
    const PacchettoInMemoria assente = accorciata(true, false), mezzo = accorciata(false, true);
    for (const PacchettoInMemoria* m : {&assente, &mezzo}) EXPECT_EQ(rifiuto(*m, false, false, true), rifiuto(*m, false, false, false));
    // L'errore personale (l'assenza): i nomi solo con --includi-dati-personali.
    for (const bool particolari : {false, true}) {
        const std::string e = rifiuto(assente, true, particolari, true);
        EXPECT_EQ(e.substr(0, 9), "K-ERR-078") << e;
        C_E(e, "K-CTR-067: L'assegnazione del 2027-05-10 da' il turno T-LN a P-LN (Verdi Lino), che quel giorno e' assente (FERIE).");
        C_E(e, "Niente e' cambiato.");
    }
    std::string e = rifiuto(assente, false, true, true);
    C_E(e, "a P-LN, che quel giorno non puo' farlo (dati personali: riservati).");
    for (const char* x : {"Verdi Lino", "assente", "FERIE"}) NON_C_E(e, x);
    // L'errore riservato (il mezzo che non puo' fare le linee): quale, solo con --includi-dati-particolari.
    for (const bool personali : {false, true}) {
        e = rifiuto(mezzo, personali, true, true);
        EXPECT_EQ(e.substr(0, 9), "K-ERR-078") << e;
        C_E(e, "K-CTR-069: Nel turno T-LN il mezzo ALFA-01");
        NON_C_E(e, "sui dati particolari (salute)");
        e = rifiuto(mezzo, personali, false, true);
        C_E(e, "1 errore sui dati particolari (salute): qui si dice solo quanti sono; quali, in anteprima con --includi-dati-particolari.");
        for (const char* x : {"K-CTR-069", "ALFA-01"}) NON_C_E(e, x);
    }
    // Il registro che non torna (K-ERR-076): la stessa regola, con i nomi degli elementi.
    PacchettoInMemoria m = una();
    cambia(m, "linee.json", [](JsonDati& d) { d["lotti"][0]["contratto"] = "CT-SCU"; });
    e = rifiuto(m, true, false, true);
    EXPECT_EQ(e.substr(0, 9), "K-ERR-076") << e;
    C_E(e, "La linea delle 6.03");
    NON_C_E(rifiuto(m, false, false, true), "La linea delle 6.03");
}
