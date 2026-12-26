// K-Zero - prove della regola sola per i problemi nelle uscite (K-043, punto 0 b, src/api/problemi_mostrati.hpp): kzero posti-liberi mostra,
// conta soltanto o non verifica i problemi come kzero controlla. Dati inventati: il pacchetto di prova dei posti del K-028 in memoria
// (tests/posti_prove.hpp), con la scheda attrezzata 4000913/1 (K-CTR-199, e K-CTR-171 con il tipo di centro: va al centro diurno) e la
// 4000914/1 dell'infanzia (K-CTR-171 con il solo grado), e la regola "assistente a bordo" di R-TN cambiata dalla prova. Un utente senza un
// permesso si fa come nelle prove dell'unione: il pacchetto chiuso in memoria e i soli valori che quell'utente apre. Ogni prova dice il
// sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "chiusura.hpp"
#include "comandi.hpp"
#include "controlli_catalogo.hpp"
#include "esecutori.hpp"
#include "legami_prove.hpp"
#include "limiti_luoghi.hpp"
#include "posti_prove.hpp"
#include "problemi_mostrati.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;
namespace po = kzero::prove::posti;

namespace {

bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// Il pacchetto chiuso in memoria (come in tests/test_unione.cpp): i file normali e i valori, come li darebbe la cassaforte aperta.
const std::string kId = "00112233445566778899aabbccddeeff";
struct Chiuso {
    PacchettoInMemoria normali;
    std::vector<Voce> voci;
};
Chiuso chiudi(const PacchettoInMemoria& chiaro) {
    const Lettura l = leggi_pacchetto(chiaro);
    if (!l.forma_valida()) throw std::logic_error("pacchetto con errori di forma");
    chiusura::Separazione s = chiusura::separa(l);
    Chiuso c;
    for (auto& [file, doc] : s.normali) {
        const JsonDati d = file == "pacchetto.json" ? chiusura::manifesto_chiuso(doc, kId, 1) : doc;
        c.normali.file[file] = chiusura::testo_file(d);
    }
    c.normali.file["cassaforte.kzc"] = "finta";
    for (Voce& v : s.contenuto.personali) c.voci.push_back(std::move(v));
    for (Voce& v : s.contenuto.particolari) c.voci.push_back(std::move(v));
    for (Voce& v : s.contenuto.legati) c.voci.push_back(std::move(v));
    return c;
}
// La lettura di un utente con quei permessi (i valori legati a un luogo sensibile solo con tutti e due).
Lettura lettura_con(const PacchettoInMemoria& m, Visibilita permessi) {
    if (permessi.personali && permessi.particolari) return leggi_pacchetto(m);
    const Chiuso c = chiudi(m);
    ValoriCassaforte v;
    v.leggibili = permessi;
    v.id = kId;
    v.generazione = 1;
    for (const Voce& x : c.voci) {
        const bool apre = x.legato ? permessi.personali && permessi.particolari
                          : x.classe == Classe::Particolare ? permessi.particolari
                                                            : permessi.personali;
        if (apre) v.voci.push_back(&x);
    }
    Lettura l = leggi_pacchetto(c.normali, &v);
    if (!l.forma_valida()) throw std::logic_error("pacchetto chiuso con errori di forma");
    return l;
}

// kzero posti-liberi sulla settimana del 23/11 (testo o JSON), per un utente con quei permessi, con quella visibilita'.
std::string posti_liberi(const PacchettoInMemoria& m, Visibilita permessi, Visibilita v, bool json = false) {
    Parametri p = le::par();
    p.argomenti = {"(in memoria)"};
    p.includi_dati_personali = v.personali;
    p.includi_dati_particolari = v.particolari;
    p.dal = day_from_text("2026-11-23");
    p.al = day_from_text("2026-11-27");
    if (json) p.formato = Formato::Json;
    accesso::LetturaPerComando lc;
    lc.lettura = lettura_con(m, permessi);
    lc.visibilita = v;
    return posti_liberi_su(*trova_comando("posti-liberi"), p, std::move(lc)).uscita;
}

// R-TN con una sola condizione per l'assistente a bordo.
PacchettoInMemoria assistente(PacchettoInMemoria m, const JsonDati& condizione) {
    JsonDati r = JsonDati::parse(m.file.at("regolamenti.json"));
    for (JsonDati& x : r.at("regolamenti"))
        if (x.at("codice") == "R-TN") x.at("parametri").at("assistente_a_bordo")["condizioni"] = JsonDati::array({condizione});
    m.file["regolamenti.json"] = r.dump(2);
    return m;
}

const PacchettoInMemoria& k028() {
    static const PacchettoInMemoria m = po::pacchetto_k028();
    return m;
}

const std::string kRiservati1 = "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 1 avviso. Per vederli: "
                                "--includi-dati-particolari.";
const std::string kNonVerificato = "Non verificato (servono i dati particolari, che l'utente non puo' aprire): i controlli sui dati particolari "
                                   "stessi e quelli che li usano (K-CTR-171, K-CTR-199, K-CTR-249). I loro risultati non sono tra i problemi.";

}  // namespace

// K-CTR-199 (la scheda attrezzata, dato particolare) in posti-liberi: senza --includi-dati-particolari si conta soltanto, come in kzero
// controlla; con l'opzione si vede. Il JSON con la forma di controlla. Sabotaggio: il problema particolare mostrato (prima del K-043).
TEST(ProblemiMostrati, PostiLiberiK199SoloContatoSenzaOpzione) {
    const std::string senza = posti_liberi(k028(), {true, true}, {true, false});
    EXPECT_FALSE(contiene(senza, "K-CTR-199")) << senza;
    EXPECT_TRUE(contiene(senza, kRiservati1)) << senza;
    EXPECT_FALSE(contiene(senza, "Non verificato")) << senza;
    const std::string con = posti_liberi(k028(), {true, true}, {true, true});
    EXPECT_TRUE(contiene(con, "Avviso K-CTR-199: Scheda SCH-4000913-1 (versione 1): e' attrezzata (serve la pedana)")) << con;
    EXPECT_FALSE(contiene(con, "Problemi sui dati particolari")) << con;
    const JsonDati js = JsonDati::parse(posti_liberi(k028(), {true, true}, {true, false}, true));
    EXPECT_EQ(js.at("schema_versione"), 4);
    EXPECT_EQ(js.at("problemi_riservati"), JsonDati::parse(R"({"errori": 0, "avvisi": 1})"));
    EXPECT_EQ(js.at("non_verificato"), JsonDati::array());
    for (const JsonDati& p : js.at("problemi")) EXPECT_NE(p.at("codice"), "K-CTR-199") << p.dump();
    const JsonDati jc = JsonDati::parse(posti_liberi(k028(), {true, true}, {true, true}, true));
    EXPECT_EQ(jc.at("problemi_riservati"), JsonDati::parse(R"({"errori": 0, "avvisi": 0})"));
    EXPECT_TRUE(std::any_of(jc.at("problemi").begin(), jc.at("problemi").end(), [](const JsonDati& p) { return p.at("codice") == "K-CTR-199"; }));
}

// K-CTR-171 in una variante particolare (2: la condizione di R-TN con il tipo di centro, regolamento inventato dalla prova): con il permesso e
// senza l'opzione si conta soltanto, con l'opzione si vede; senza il permesso dei dati particolari non si calcola e la riga "non verificato"
// lo dice (con K-CTR-199 e, dal punto 2 del K-043, K-CTR-249). Sabotaggi: la variante particolare mostrata senza l'opzione; il problema non verificabile mostrato.
TEST(ProblemiMostrati, PostiLiberiK171Particolare) {
    const PacchettoInMemoria m = assistente(k028(), JsonDati::parse(R"({"tipi_centro": ["diurno"]})"));
    const std::string con = posti_liberi(m, {true, true}, {true, true});
    EXPECT_TRUE(contiene(con, "Avviso K-CTR-171: Corsa C-4000913-1")) << con;
    const std::string senza = posti_liberi(m, {true, true}, {true, false});
    EXPECT_FALSE(contiene(senza, "K-CTR-171")) << senza;
    EXPECT_TRUE(contiene(senza, "Problemi sui dati particolari (salute), non elencati uno per uno: nessun errore e 2 avvisi.")) << senza;
    const std::string senza_permesso = posti_liberi(m, {true, false}, {true, false});
    EXPECT_FALSE(contiene(senza_permesso, "K-CTR-171:")) << senza_permesso;
    EXPECT_FALSE(contiene(senza_permesso, "Problemi sui dati particolari")) << senza_permesso;
    EXPECT_TRUE(contiene(senza_permesso, kNonVerificato)) << senza_permesso;
}

// K-CTR-171 nella variante 0 (non particolare: la condizione con il solo grado): chi ha il permesso dei dati particolari la vede anche senza
// l'opzione; chi non ce l'ha non la vede piu' (prima del K-043 si', in posti-liberi): il controllo richiede i dati particolari, come in kzero
// controlla, e va nella riga "non verificato", in testo e in JSON. Senza nessun permesso la riga e' la stessa: nessun controllo di posti-liberi
// richiede i dati personali, e la loro riga non si scrive. Sabotaggio: il problema non verificabile mostrato (la regola di prima).
TEST(ProblemiMostrati, PostiLiberiK171Variante0SenzaPermesso) {
    const PacchettoInMemoria m = assistente(k028(), JsonDati::parse(R"({"gradi": ["infanzia"]})"));
    const std::string con = posti_liberi(m, {true, true}, {true, false});
    EXPECT_TRUE(contiene(con, "Avviso K-CTR-171: Corsa C-4000914-1")) << con;
    for (const Visibilita permessi : {Visibilita{true, false}, Visibilita{false, false}}) {
        const Visibilita v{permessi.personali, false};
        const std::string t = posti_liberi(m, permessi, v);
        EXPECT_FALSE(contiene(t, "K-CTR-171:")) << t;
        EXPECT_TRUE(contiene(t, kNonVerificato)) << t;
        EXPECT_FALSE(contiene(t, "servono i dati personali")) << t;
        const JsonDati j = JsonDati::parse(posti_liberi(m, permessi, v, true));
        EXPECT_EQ(j.at("non_verificato"), JsonDati::parse(R"([{"servono": "particolari", "controlli": ["K-CTR-171", "K-CTR-199", "K-CTR-249"]}])"));
        EXPECT_EQ(j.at("problemi_riservati"), JsonDati::parse(R"({"errori": 0, "avvisi": 0})"));
        for (const JsonDati& p : j.at("problemi")) EXPECT_NE(p.at("codice"), "K-CTR-171") << p.dump();
    }
}

// La riga "non verificato" e' fissa per comando: la stessa con e senza problemi di quei controlli (mai ricavata dai problemi trovati). Senza
// K-CTR-171 nei dati (nessuna condizione), con la scheda attrezzata non leggibile e senza schede utente (nessun K-CTR-249 possibile), la riga
// dice lo stesso K-CTR-171, K-CTR-199 e K-CTR-249. Sabotaggio: la riga fatta dai controlli dei problemi trovati (vuota).
TEST(ProblemiMostrati, NonVerificatoFissoPerComando) {
    JsonDati r = JsonDati::parse(k028().file.at("regolamenti.json"));
    for (JsonDati& x : r.at("regolamenti")) x.at("parametri").erase("assistente_a_bordo");
    PacchettoInMemoria m = k028();
    m.file["regolamenti.json"] = r.dump(2);
    EXPECT_TRUE(contiene(posti_liberi(m, {true, false}, {true, false}), kNonVerificato));
    EXPECT_FALSE(contiene(posti_liberi(m, {true, true}, {true, true}), "K-CTR-171"));
}

// K-044 (D1): K-CTR-250 e' comune. Con il pacchetto chiuso e nessuna classe leggibile (un utente cosi' oggi non esiste: la regola nel codice
// tiene lo stesso) l'avviso sulla casa di una persona legata c'e', con la posizione sulla versione della scheda (un dato comune), tra i mostrati e
// non tra i contati; lo stesso con i soli personali e con i soli particolari. Il nome della casa (legato) solo con tutti e due. Sabotaggi:
// l'avviso nascosto a chi non ha permessi; il nome della casa mostrato con i soli personali o i soli particolari.
TEST(ProblemiMostrati, AccessoAiLuoghiPerOgniUtente) {
    PacchettoInMemoria m = le::base();
    JsonDati d = JsonDati::parse(m.file.at("luoghi.json"));
    d["schema_versione"] = 4;
    bool scritto = false;
    for (JsonDati& x : d.at("luoghi_privati"))
        if (x.at("codice") == "PAP-341") {
            x["nome"] = "Casa Inventata";
            x["nota"] = "Cortile stretto (inventato).";
            x["limiti_accesso"] = JsonDati::parse(R"({"divieti": [{"categoria": "M1", "motivo": "esperienza"}, {"categoria": "M2", "motivo": "esperienza"},
                                                                  {"categoria": "M3", "motivo": "esperienza"}]})");
            scritto = true;
        }
    ASSERT_TRUE(scritto);
    m.file["luoghi.json"] = d.dump(2);
    std::size_t con_tutto = 0;
    for (const Visibilita& u : {Visibilita{true, true}, Visibilita{true, false}, Visibilita{false, true}, Visibilita{false, false}}) {
        const std::string chi = std::string(u.personali ? "personali " : "") + (u.particolari ? "particolari" : "");
        const Lettura l = lettura_con(m, u);
        const std::vector<Problem> v = check_package(l.pacchetto);
        const ProblemiMostrati x = problemi_mostrati(v, tutti_i_controlli(), l, u);
        for (const NonVerificati& n : x.non_verificati) EXPECT_EQ(std::count(n.controlli.begin(), n.controlli.end(), "K-CTR-250"), 0) << chi;
        const Presentatore pr(&l.pacchetto, &l.versioni, u);
        std::size_t quanti = 0, tutti = 0, casa = 0;   // con quelli di F-MONTEBRINO, che ha gia' un limite nel pacchetto di prova
        for (const Problem& p : v) tutti += p.check == Check::VehicleOverPlaceLimits;
        for (const std::size_t i : x.mostrati) {
            if (v[i].check != Check::VehicleOverPlaceLimits) continue;
            ++quanti;
            EXPECT_EQ(v[i].where.file, "schede_servizi.json");
            const std::string t = pr.messaggio(v[i]);
            EXPECT_FALSE(contiene(t, "Cortile")) << t;
            if (!contiene(t, "PAP-341")) continue;
            ++casa;
            EXPECT_EQ(contiene(t, "Casa Inventata"), u.personali && u.particolari) << chi << t;
        }
        EXPECT_EQ(casa, 2u) << chi << ": SCH-4000931-1 (andata) e SCH-4000932-1 (ritorno), le schede che passano da PAP-341";
        EXPECT_EQ(quanti, tutti) << chi;
        if (!con_tutto) con_tutto = quanti;
        EXPECT_EQ(quanti, con_tutto) << chi;
    }
    // Chi apre tutto ma non lo chiede (--includi-dati-...): il nome della casa solo chiedendo tutti e due i dati.
    const Lettura l = lettura_con(m, {true, true});
    for (const Visibilita& u : {Visibilita{true, true}, Visibilita{true, false}, Visibilita{false, true}, Visibilita{false, false}}) {
        const Presentatore pr(&l.pacchetto, &l.versioni, u);
        std::size_t casa = 0;
        for (const Problem& p : check_package(l.pacchetto)) {
            const std::string t = p.check == Check::VehicleOverPlaceLimits ? pr.messaggio(p) : "";
            if (!contiene(t, "PAP-341")) continue;
            ++casa;
            EXPECT_EQ(contiene(t, "Casa Inventata"), u.personali && u.particolari) << u.personali << u.particolari << t;
        }
        EXPECT_EQ(casa, 2u);
    }
}

// I controlli dichiarati per comando, accanto alle funzioni che li producono (la prova vera e' alla compilazione, has_check nei punti dove
// nascono i problemi): quelli di compute_seats non comprendono i dati di giri.json, quelli delle schede della ditta sono i loro quattro.
TEST(ProblemiMostrati, ControlliDichiarati) {
    for (const Check c : kSeatsReportChecks) EXPECT_FALSE(has_check(kGiriDataChecks, c));
    EXPECT_TRUE(has_check(kSeatsReportChecks, Check::SeatsWheelchairs));
    EXPECT_FALSE(has_check(kSeatsReportChecks, Check::CardEscortMissing));
    EXPECT_EQ(controlli_di(kSeatsReportChecks, kGiriDataChecks, kCompanyCardChecks).size(), 8u + 4u + 4u);
    for (const Check c : controlli_di(kSeatsReportChecks, kGiriDataChecks, kCompanyCardChecks)) EXPECT_FALSE(has_check(kAccessChecks, c));   // K-044
    EXPECT_EQ(tutti_i_controlli().size(), catalogo_controlli().size());
}
