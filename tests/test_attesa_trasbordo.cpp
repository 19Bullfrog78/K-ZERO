// K-Zero - prove dell'attesa massima al trasbordo della catena (K-041): il limite del committente (il parametro del regolamento,
// regolamenti.json versione 7) e quello della ditta (aziende.json versione 6). Dati inventati: la base delle prove della catena
// (tests/catena_prove.hpp); il regolamento R-ATT e' una copia inventata di R-TN con il limite (R-TN, le regole pubbliche, non ha nessun
// limite dell'attesa al trasbordo e non si cambia). I comandi girano sul pacchetto in memoria (senza cassaforte). Ogni prova dice il
// sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "catena_prove.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "legami_persona.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;
namespace ca = kzero::prove::catena;

namespace {

bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = ca::base();
    return m;
}
// Cambia un file del pacchetto in memoria (un file scritto a mano, fuori dai comandi).
PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}
JsonDati& per_codice(JsonDati& elenco, const char* campo, const std::string& codice) {
    for (JsonDati& x : elenco)
        if (x.at(campo) == codice) return x;
    throw std::logic_error("elemento che non c'e': " + codice);
}

// regolamenti.json alla versione 7 con il regolamento inventato "codice" (una copia di R-TN, con un altro ente, titolo e documento) e, se c'e',
// il suo limite dell'attesa al trasbordo (con la fonte).
PacchettoInMemoria con_regolamento(const PacchettoInMemoria& m, const std::string& codice, std::optional<int> minuti) {
    return cambia(m, "regolamenti.json", [&](JsonDati& d) {
        d["schema_versione"] = 7;
        JsonDati r = per_codice(d.at("regolamenti"), "codice", "R-TN");
        r["codice"] = codice;
        r["ente"] = "Consorzio di prova (inventato)";
        r["titolo"] = "Regolamento di prova con l'attesa al trasbordo (inventato)";
        r["documento"] = "Regolamento di prova n. 41/2026 (inventato)";
        if (minuti) r["parametri"]["attesa_massima_trasbordo_minuti"] = {{"valore", *minuti}, {"fonte", {{"punto", "art. 7, comma 2"}}}};
        d.at("regolamenti").push_back(r);
    });
}
// aziende.json alla versione 6, BETA prima di ALFA (l'azienda dei contratti CT-SCU non e' la prima), con i due limiti della ditta (nullopt:
// senza il campo).
// Una versione di prima della 9 (K-049): senza le attivita' che si adattano alla corsa, che il pacchetto demo ha.
void alla_versione(JsonDati& d, int n) {
    d["schema_versione"] = n;
    for (JsonDati& a : d.at("aziende"))
        if (a.contains("attivita"))
            for (JsonDati& t : a["attivita"]) t.erase("si_adatta_alla_corsa");
}
PacchettoInMemoria limiti_della_ditta(const PacchettoInMemoria& m, std::optional<int> alfa, std::optional<int> beta) {
    return cambia(m, "aziende.json", [&](JsonDati& d) {
        alla_versione(d, 6);
        JsonDati& v = d.at("aziende");
        std::stable_sort(v.begin(), v.end(), [](const JsonDati& a, const JsonDati& b) { return a.at("azienda") == "BETA" && b.at("azienda") != "BETA"; });
        for (JsonDati& a : v) {
            const std::optional<int>& x = a.at("azienda") == "ALFA" ? alfa : beta;
            if (x) a["attesa_massima_trasbordo_minuti"] = *x;
        }
    });
}
const Regulation* regolamento(const Package& p, const char* codice) {
    for (const Regulation& r : p.regulations)
        if (r.code == codice) return &r;
    return nullptr;
}
const CompanySettings* azienda(const Package& p, const char* codice) {
    for (const CompanySettings& s : p.company_settings)
        if (s.company.code == codice) return &s;
    return nullptr;
}
// La lettura senza fermarsi sui problemi di forma (le::lettura ferma la prova con un pacchetto che non si legge).
Lettura lettura(const PacchettoInMemoria& m) { return kzero::api::leggi_pacchetto(m); }
// Il primo problema di forma che tocca il campo (vuoto se nessuno).
std::string problema_sul_campo(const Lettura& l, const char* campo) {
    for (const Problem& x : l.problemi)
        if (contiene(x.where.pointer, campo)) return x.where.file + " " + x.where.pointer;
    return "";
}

// --- Punto 2 ---

// La base con le schede del K-039 e del K-041 (nessun legame).
const PacchettoInMemoria& con_le_schede() {
    static const PacchettoInMemoria m = [] {
        const std::string cartella = KZERO_CARTELLA_PROVE "/esempi/k041-attesa/";
        const auto righe = [&](const char* file) {
            return kzero::prove::schede::righe_tsv(kzero::prove::elenco_a_mano::leggi_testo(cartella + file));
        };
        return kzero::prove::posti::con_tutte_le_schede(ca::con_le_schede_k039(base()),
                                                       {righe("schede.tsv"), righe("fermate.tsv"), righe("date.tsv"), {}}, "2026-09-10");
    }();
    return m;
}
std::string b_andata(const char* nr) { return std::string("SCH-") + nr + "-1 / L-TRASB-PONTE -> L-CENTRO"; }
std::string b_ritorno(const char* nr) { return std::string("SCH-") + nr + "-1 / L-CENTRO -> L-TRASB-PONTE"; }
// La catena di PT-000007 (dal 14 settembre, tutti i giorni della scheda persona): all'andata SP-000010 con la scheda B "andata", al ritorno
// SP-000011 con la scheda B "ritorno" (nullptr: nessun legame).
PacchettoInMemoria catena(const PacchettoInMemoria& m, const char* andata, const char* ritorno) {
    PacchettoInMemoria x = m;
    if (andata) x = le::lega(x, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", b_andata(andata))});
    if (ritorno) x = le::lega(x, "SP-000011", "2026-09-14", {ca::con_b(ca::kAR, "", b_ritorno(ritorno))});
    return x;
}
// I due limiti della scheda utente (contratto CT-SCU, azienda ALFA): il committente con il regolamento inventato R-ATT al posto di R-TN nel
// contratto (nullopt: R-TN, senza limite); la ditta nel campo di ALFA (BETA, prima di ALFA, con "beta").
PacchettoInMemoria limiti(const PacchettoInMemoria& m, std::optional<int> committente, std::optional<int> ditta,
                          std::optional<int> beta = std::nullopt) {
    PacchettoInMemoria x = limiti_della_ditta(m, ditta, beta);
    if (!committente) return x;
    x = con_regolamento(x, "R-ATT", committente);
    return cambia(x, "contratti.json", [](JsonDati& d) { per_codice(d.at("contratti"), "codice", "CT-SCU")["regolamento"] = "R-ATT"; });
}
// Un contratto in piu', CT-SCU-2 (una copia di CT-SCU: stesso committente e stessa azienda) con il regolamento "regolamento", e la scheda servizio
// "scheda" passata a quel contratto.
PacchettoInMemoria scheda_sul_contratto_2(const PacchettoInMemoria& m, const char* regolamento, const char* scheda) {
    PacchettoInMemoria x = cambia(m, "contratti.json", [&](JsonDati& d) {
        JsonDati c = per_codice(d.at("contratti"), "codice", "CT-SCU");
        c["codice"] = "CT-SCU-2";
        c["regolamento"] = regolamento;
        d.at("contratti").push_back(c);
    });
    return cambia(x, "schede_servizi.json", [&](JsonDati& d) { per_codice(d.at("schede"), "codice", scheda)["contratto"] = "CT-SCU-2"; });
}
// I problemi del pacchetto di quei controlli, raggruppati per giorni, con il messaggio (visibilita' piena): "K-CTR-nnn vN: messaggio".
std::vector<std::string> problemi(const PacchettoInMemoria& m, std::initializer_list<Check> solo = {Check::LinkChainWaitOver}) {
    const Lettura l = le::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto)))
        if (std::find(solo.begin(), solo.end(), p.check) != solo.end())
            out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
// Soltanto codice e variante.
std::vector<std::string> codici(const std::vector<std::string>& v) {
    std::vector<std::string> out;
    for (const std::string& x : v) out.push_back(x.substr(0, x.find(':')));
    return out;
}
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}
// kzero legami-persona di una scheda persona, la prima settimana (dal 14 al 20 settembre: lunedi', mercoledi' e giovedi').
std::string legami_persona(const PacchettoInMemoria& m, const char* scheda, bool json = false) {
    return le::leggi(
        m, "legami-persona",
        [&](Parametri& p) {
            p.scheda = scheda;
            p.dal = day_from_text("2026-09-14");
            p.al = day_from_text("2026-09-20");
        },
        {true, true}, json);
}
// La catena del primo periodo di kzero legami-persona --formato json.
JsonDati catena_json(const PacchettoInMemoria& m, const char* scheda) {
    return JsonDati::parse(legami_persona(m, scheda, true)).at("schede").at(0).at("periodi").at(0).at("catena");
}

}  // namespace

// --- Punto 1: i dati -------------------------------------------------------------------------------------------------------------------

// Il limite del committente: il parametro attesa_massima_trasbordo_minuti del regolamento (regolamenti.json versione 7), con il valore e la
// fonte; 0 ammesso; un regolamento senza il parametro non ha limite. Sabotaggi: il parametro non letto; la versione 7 non ammessa.
TEST(AttesaTrasbordo, IlLimiteDelCommittenteNelRegolamento) {
    const PacchettoInMemoria m = con_regolamento(con_regolamento(base(), "R-ATT", 12), "R-ATT0", 0);
    const Lettura l = lettura(m);
    ASSERT_TRUE(l.forma_valida()) << problema_sul_campo(l, "");
    EXPECT_EQ(l.versioni.at("regolamenti.json"), 7);
    const Regulation* r = regolamento(l.pacchetto, "R-ATT");
    ASSERT_NE(r, nullptr);
    ASSERT_TRUE(r->max_transfer_wait_min.has_value());
    EXPECT_EQ(r->max_transfer_wait_min->value, 12);
    EXPECT_EQ(r->max_transfer_wait_min->source.point, "art. 7, comma 2");
    EXPECT_EQ(r->max_transfer_wait_min->src.pointer, "/regolamenti/2/parametri/attesa_massima_trasbordo_minuti");
    ASSERT_NE(regolamento(l.pacchetto, "R-ATT0"), nullptr);
    ASSERT_TRUE(regolamento(l.pacchetto, "R-ATT0")->max_transfer_wait_min.has_value());
    EXPECT_EQ(regolamento(l.pacchetto, "R-ATT0")->max_transfer_wait_min->value, 0);
    ASSERT_NE(regolamento(l.pacchetto, "R-TN"), nullptr);
    EXPECT_FALSE(regolamento(l.pacchetto, "R-TN")->max_transfer_wait_min.has_value());   // le regole pubbliche: nessun limite
    // La versione 7 senza il parametro si legge come la 6.
    const Lettura senza = lettura(con_regolamento(base(), "R-ATT", std::nullopt));
    EXPECT_TRUE(senza.forma_valida());
    EXPECT_FALSE(regolamento(senza.pacchetto, "R-ATT")->max_transfer_wait_min.has_value());
}

// Il parametro nelle versioni di prima (la 6) non c'e': lo schema lo ferma (il pacchetto non si legge); la versione 6 senza il parametro si
// legge come oggi. Un valore negativo o un parametro senza la fonte sono fermati anche alla versione 7. Sabotaggio: lo schema della versione 6
// con il parametro (provato a mano: il pacchetto si leggerebbe).
TEST(AttesaTrasbordo, IlLimiteDelCommittenteSoloDallaVersione7) {
    const PacchettoInMemoria v6 = cambia(con_regolamento(base(), "R-ATT", 12), "regolamenti.json", [](JsonDati& d) { d["schema_versione"] = 6; });
    const Lettura l6 = lettura(v6);
    EXPECT_FALSE(l6.forma_valida());
    EXPECT_FALSE(problema_sul_campo(l6, "/regolamenti/2/parametri").empty());
    EXPECT_TRUE(lettura(base()).forma_valida());
    EXPECT_EQ(lettura(base()).versioni.at("regolamenti.json"), 6);
    const auto con = [](const JsonDati& valore) {
        return cambia(con_regolamento(base(), "R-ATT", 12), "regolamenti.json", [&](JsonDati& d) {
            per_codice(d.at("regolamenti"), "codice", "R-ATT")["parametri"]["attesa_massima_trasbordo_minuti"] = valore;
        });
    };
    EXPECT_FALSE(lettura(con({{"valore", -1}, {"fonte", {{"punto", "art. 7"}}}})).forma_valida());
    EXPECT_FALSE(lettura(con({{"valore", 12}})).forma_valida());
    EXPECT_FALSE(lettura(con(12)).forma_valida());
}

// Il limite della ditta: il campo attesa_massima_trasbordo_minuti dell'azienda (aziende.json versione 6, allo stesso livello del bordo della
// ditta sulle finestre), un numero intero da 0 a 1440; ogni azienda il suo (BETA prima di ALFA). Fuori dai limiti o in una versione di prima:
// lo schema lo ferma. Sabotaggi: il campo non letto; la versione 6 non ammessa; il campo della prima azienda dato a tutte.
TEST(AttesaTrasbordo, IlLimiteDellaDittaInAziende) {
    const Lettura l = lettura(limiti_della_ditta(base(), 10, 30));
    ASSERT_TRUE(l.forma_valida()) << problema_sul_campo(l, "");
    EXPECT_EQ(l.versioni.at("aziende.json"), 6);
    ASSERT_NE(azienda(l.pacchetto, "ALFA"), nullptr);
    EXPECT_EQ(azienda(l.pacchetto, "ALFA")->max_transfer_wait_min, 10);
    EXPECT_EQ(azienda(l.pacchetto, "BETA")->max_transfer_wait_min, 30);
    EXPECT_EQ(l.pacchetto.company_settings.front().company.code, "BETA");
    const Lettura z = lettura(limiti_della_ditta(base(), 0, std::nullopt));
    ASSERT_TRUE(z.forma_valida());
    EXPECT_EQ(azienda(z.pacchetto, "ALFA")->max_transfer_wait_min, 0);
    EXPECT_FALSE(azienda(z.pacchetto, "BETA")->max_transfer_wait_min.has_value());
    // Fuori dai limiti.
    EXPECT_FALSE(lettura(limiti_della_ditta(base(), 1441, std::nullopt)).forma_valida());
    EXPECT_FALSE(lettura(limiti_della_ditta(base(), -1, std::nullopt)).forma_valida());
    EXPECT_TRUE(lettura(limiti_della_ditta(base(), 1440, std::nullopt)).forma_valida());
    // In una versione di prima (la 5): fermato; senza il campo la 5 si legge come oggi.
    const PacchettoInMemoria v5 = cambia(limiti_della_ditta(base(), 10, std::nullopt), "aziende.json", [](JsonDati& d) { alla_versione(d, 5); });
    const Lettura l5 = lettura(v5);
    EXPECT_FALSE(l5.forma_valida());
    EXPECT_FALSE(problema_sul_campo(l5, "/aziende/1").empty());
    EXPECT_TRUE(lettura(cambia(base(), "aziende.json", [](JsonDati& d) { alla_versione(d, 5); })).forma_valida());
}

// I semi nuovi del fuzzing (tests/fuzz/semi/pacchetto-regolamenti.json/seme-regolamenti-v7.json e
// pacchetto-aziende.json/seme-aziende-v6.json) sono file buoni con il limite: al posto di quelli della base si leggono e danno il limite.
// Sabotaggio: un seme che non si legge (es. la versione sbagliata).
TEST(AttesaTrasbordo, ISemiDelFuzzingSiLeggono) {
    const std::string cartella = KZERO_CARTELLA_PROVE "/fuzz/semi/";
    PacchettoInMemoria m = base();
    m.file["regolamenti.json"] = kzero::prove::elenco_a_mano::leggi_testo(cartella + "pacchetto-regolamenti.json/seme-regolamenti-v7.json");
    m.file["aziende.json"] = kzero::prove::elenco_a_mano::leggi_testo(cartella + "pacchetto-aziende.json/seme-aziende-v6.json");
    const Lettura l = lettura(m);
    ASSERT_TRUE(l.forma_valida()) << problema_sul_campo(l, "");
    EXPECT_EQ(l.versioni.at("regolamenti.json"), 7);
    EXPECT_EQ(l.versioni.at("aziende.json"), 6);
    bool committente = false, ditta = false;
    for (const Regulation& r : l.pacchetto.regulations) committente = committente || r.max_transfer_wait_min.has_value();
    for (const CompanySettings& s : l.pacchetto.company_settings) ditta = ditta || s.max_transfer_wait_min.has_value();
    EXPECT_TRUE(committente);
    EXPECT_TRUE(ditta);
}

// --- Punto 2: l'avviso K-CTR-248 ----------------------------------------------------------------------------------------------------------

// Quale massimo e' superato (P1): oltre = strettamente maggiore; prima il committente, poi la ditta; un massimo piu' largo della ditta non
// allarga quello del committente; l'attesa negativa (la scheda B prima della A, K-CTR-246) non supera nessun massimo, nemmeno 0; i due
// massimi uguali e superati: il committente. Sabotaggi: uguale al massimo segnalato (committente; ditta); il confronto al contrario; il
// committente ignorato; la ditta ignorata; la ditta guardata solo senza il massimo del committente; la ditta prima del committente; il
// massimo piu' largo della ditta che allarga.
TEST(AttesaTrasbordo, QualeMassimoESuperato) {
    const auto oltre = [](std::optional<int> committente, std::optional<int> ditta, int attesa) {
        ValueRule r;
        TransferWaitLimits l;
        if (committente) {
            r.value = *committente;
            l.client = &r;
        }
        l.company = ditta;
        return static_cast<int>(transfer_wait_over(l, attesa));
    };
    const int nessuno = static_cast<int>(TransferWaitOver::None), committente = static_cast<int>(TransferWaitOver::Client),
              ditta = static_cast<int>(TransferWaitOver::Company);
    const std::optional<int> no = std::nullopt;
    EXPECT_EQ(oltre(0, 0, 0), nessuno);   // uguale al massimo: dentro
    EXPECT_EQ(oltre(10, no, 10), nessuno);
    EXPECT_EQ(oltre(no, 10, 10), nessuno);
    EXPECT_EQ(oltre(10, no, 11), committente);
    EXPECT_EQ(oltre(no, 10, 11), ditta);
    EXPECT_EQ(oltre(10, no, 9), nessuno);
    EXPECT_EQ(oltre(12, 10, 11), ditta);         // solo il massimo della ditta
    EXPECT_EQ(oltre(12, 10, 14), committente);   // tutti e due: il committente
    EXPECT_EQ(oltre(10, 15, 12), committente);   // la ditta piu' larga non allarga
    EXPECT_EQ(oltre(10, 10, 11), committente);   // uguali e superati
    EXPECT_EQ(oltre(0, no, 1), committente);
    EXPECT_EQ(oltre(no, 0, 1), ditta);
    EXPECT_EQ(oltre(no, no, 1440), nessuno);
    EXPECT_EQ(oltre(0, 0, -6), nessuno);         // attesa negativa
    EXPECT_EQ(oltre(0, 0, -1), nessuno);
}

// Il caso del mandato: la ditta ALFA con 10 minuti, il regolamento del contratto (R-TN) senza massimo, la scheda A al Ponte alle 08:21. La B
// delle 08:25 (attesa 4) e delle 08:31 (10, uguale al massimo) nessun avviso; delle 08:35 (14) K-CTR-248 variante 2, con l'azienda; al
// ritorno (la A riparte alle 16:40) la B alle 16:36 (4) e alle 16:30 (10) nessun avviso, alle 16:26 (14) la variante 3. Sabotaggi: uguale al
// massimo segnalato (ditta); la ditta ignorata; il confronto al contrario; il ritorno calcolato come l'andata (l'attesa del messaggio).
TEST(AttesaTrasbordo, OltreIlMassimoDellaDitta) {
    const PacchettoInMemoria m = limiti(con_le_schede(), std::nullopt, 10);
    for (const char* b : {"4000962", "4000978"}) EXPECT_EQ(tutti(problemi(catena(m, b, nullptr))), "") << b;
    for (const char* b : {"4000984", "4000968"}) EXPECT_EQ(tutti(problemi(catena(m, nullptr, b))), "") << b;
    const std::vector<std::string> a = problemi(catena(m, "4000980", nullptr));
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_EQ(a.at(0),
              "K-CTR-248 v2: Scheda persona SP-000010: 105 viaggi all'andata con l'attesa al trasbordo oltre il massimo della ditta ALFA, sulla "
              "catena con la scheda A SCH-4000961-1 e la scheda B SCH-4000980-1 (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): "
              "al passaggio L-TRASB-PONTE (1a volta) la scheda A arriva alle 08:21, la scheda B parte alle 08:35: la persona aspetta 14 minuti, "
              "il massimo e' 10 minuti. La persona aspetta troppo al cambio di mezzo: completare il legame con un'altra scheda B (kzero "
              "proponi-legami, poi kzero lega-persona) o chiedere un'altra ora al committente.");
    const std::vector<std::string> r = problemi(catena(m, nullptr, "4000983"));
    ASSERT_EQ(r.size(), 1u) << tutti(r);
    EXPECT_EQ(r.at(0),
              "K-CTR-248 v3: Scheda persona SP-000011: 105 viaggi al ritorno con l'attesa al trasbordo oltre il massimo della ditta ALFA, sulla "
              "catena con la scheda A SCH-4000967-1 e la scheda B SCH-4000983-1 (il primo il 2026-09-14; giorni: lunedi, mercoledi, giovedi): "
              "al passaggio L-TRASB-PONTE (1a volta) la scheda B arriva alle 16:26, la scheda A parte alle 16:40: la persona aspetta 14 minuti, "
              "il massimo e' 10 minuti. La persona aspetta troppo al cambio di mezzo: completare il legame con un'altra scheda B (kzero "
              "proponi-legami, poi kzero lega-persona) o chiedere un'altra ora al committente.");
}

// Il committente 12 e la ditta 10: con l'attesa 11 solo il massimo della ditta e' superato (variante 2 all'andata, 3 al ritorno); con 14 tutti
// e due, e l'avviso e' solo quello del committente (variante 0, 1), con il regolamento e la fonte. Il committente 10 e la ditta 15 con
// l'attesa 12: la variante del committente (la ditta piu' larga non allarga). Sabotaggi: il committente ignorato; la ditta guardata solo
// senza il massimo del committente; la variante della ditta al posto di quella del committente con tutti e due superati; il massimo piu'
// largo della ditta che allarga; il confronto al contrario; il ritorno come l'andata (la variante).
TEST(AttesaTrasbordo, OltreIlMassimoDelCommittente) {
    const PacchettoInMemoria m = limiti(con_le_schede(), 12, 10);
    EXPECT_EQ(codici(problemi(catena(m, "4000979", "4000982"))), (std::vector<std::string>{"K-CTR-248 v2", "K-CTR-248 v3"}));
    const std::vector<std::string> v = problemi(catena(m, "4000980", "4000983"));
    EXPECT_EQ(codici(v), (std::vector<std::string>{"K-CTR-248 v0", "K-CTR-248 v1"})) << tutti(v);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_TRUE(contiene(v.at(0), "Scheda persona SP-000010: 105 viaggi all'andata con l'attesa al trasbordo oltre il massimo del regolamento "
                                  "R-ATT (Regolamento di prova n. 41/2026 (inventato), art. 7, comma 2), sulla catena con la scheda A "
                                  "SCH-4000961-1 e la scheda B SCH-4000980-1"))
        << v.at(0);
    EXPECT_TRUE(contiene(v.at(0), "la persona aspetta 14 minuti, il massimo e' 12 minuti.")) << v.at(0);
    EXPECT_TRUE(contiene(v.at(1), "la scheda B arriva alle 16:26, la scheda A parte alle 16:40: la persona aspetta 14 minuti, il massimo e' 12 "
                                  "minuti."))
        << v.at(1);
    // La ditta piu' larga.
    EXPECT_EQ(codici(problemi(catena(limiti(con_le_schede(), 10, 15), "4000981", nullptr))), (std::vector<std::string>{"K-CTR-248 v0"}));
    // I due massimi uguali e superati.
    EXPECT_EQ(codici(problemi(catena(limiti(con_le_schede(), 10, 10), "4000979", nullptr))), (std::vector<std::string>{"K-CTR-248 v0"}));
}

// Uguale al massimo non e' oltre: l'attesa 10 con il committente 10 o con la ditta 10, all'andata e al ritorno; l'attesa 0 con i due massimi
// a 0 (la B al Ponte alla stessa ora della A). Sabotaggi: uguale al massimo segnalato (committente; ditta).
TEST(AttesaTrasbordo, UgualeAlMassimoNessunAvviso) {
    EXPECT_EQ(tutti(problemi(catena(limiti(con_le_schede(), 10, std::nullopt), "4000978", "4000968"))), "");
    EXPECT_EQ(tutti(problemi(catena(limiti(con_le_schede(), std::nullopt, 10), "4000978", "4000968"))), "");
    EXPECT_EQ(tutti(problemi(catena(limiti(con_le_schede(), 0, 0), "4000973", "4000974"))), "");
    // Un minuto in piu' si', con il massimo 0 (la B delle 08:25: 4 minuti).
    EXPECT_EQ(codici(problemi(catena(limiti(con_le_schede(), 0, 0), "4000962", nullptr))), (std::vector<std::string>{"K-CTR-248 v0"}));
}

// L'attesa negativa (la B al Ponte 6 minuti prima della A; al ritorno 5 minuti dopo la sua partenza) e' solo K-CTR-246, anche con i massimi
// a 5 minuti (P5). Sabotaggio: l'attesa presa senza il segno (abs).
TEST(AttesaTrasbordo, AttesaNegativaSoloK246) {
    const PacchettoInMemoria m = catena(limiti(con_le_schede(), 5, 5), "4000964", "4000969");
    const std::vector<std::string> v = problemi(m, {Check::LinkChainBBeforeA, Check::LinkChainWaitOver});
    EXPECT_EQ(codici(v), (std::vector<std::string>{"K-CTR-246 v0", "K-CTR-246 v1"})) << tutti(v);
}

// Il massimo della ditta e' quello dell'azienda del contratto della scheda utente (ALFA), anche quando nel file c'e' prima un'altra azienda
// (BETA) con un altro massimo. Sabotaggio: il massimo di un'altra azienda (BETA).
TEST(AttesaTrasbordo, IlMassimoDellAziendaDelContratto) {
    const std::vector<std::string> v = problemi(catena(limiti(con_le_schede(), std::nullopt, 10, 30), "4000980", nullptr));
    EXPECT_EQ(codici(v), (std::vector<std::string>{"K-CTR-248 v2"})) << tutti(v);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_TRUE(contiene(v.at(0), "oltre il massimo della ditta ALFA")) << v.at(0);
    EXPECT_EQ(tutti(problemi(catena(limiti(con_le_schede(), std::nullopt, std::nullopt, 1), "4000962", nullptr))), "");
}

// Il massimo del committente e' quello del regolamento del contratto della scheda utente (CT-SCU, R-TN: nessun massimo), mai quello del
// contratto della scheda A o della B (CT-SCU-2, stesso committente e stessa azienda, regolamento R-ATT con 5 minuti). La prova al contrario:
// con R-ATT nel contratto della scheda utente l'attesa 10 e' oltre. Sabotaggi: il regolamento del contratto della scheda A; della scheda B.
TEST(AttesaTrasbordo, IlRegolamentoDelContrattoDellaSchedaUtente) {
    const PacchettoInMemoria r = con_regolamento(con_le_schede(), "R-ATT", 5);
    EXPECT_EQ(tutti(problemi(catena(scheda_sul_contratto_2(r, "R-ATT", "SCH-4000961-1"), "4000978", nullptr))), "");
    EXPECT_EQ(tutti(problemi(catena(scheda_sul_contratto_2(r, "R-ATT", "SCH-4000978-1"), "4000978", nullptr))), "");
    EXPECT_EQ(codici(problemi(catena(limiti(con_le_schede(), 5, std::nullopt), "4000978", nullptr))), (std::vector<std::string>{"K-CTR-248 v0"}));
}

// Con l'altra ditta (la persona consegnata al Ponte) e nei giorni in cui la parte B non vale (la 4000963 non gira il giovedi') nessun avviso,
// anche con i massimi a 0 (nessuna attesa). Gli altri giorni la 4000963 vale (attesa 9) e l'avviso c'e', solo per il lunedi' e il mercoledi'.
// Senza sabotaggio possibile: nessuna attesa in quei giorni (il controllo guarda solo i giorni con la parte B che vale).
TEST(AttesaTrasbordo, NessunAvvisoConLAltraDittaOLaParteBCheNonVale) {
    const PacchettoInMemoria z = limiti(con_le_schede(), 0, 0);
    EXPECT_EQ(tutti(problemi(le::lega(z, "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}))), "");
    EXPECT_EQ(tutti(problemi(le::lega(z, "SP-000011", "2026-09-14", {ca::kAR + " / altra ditta"}))), "");
    const std::vector<std::string> v = problemi(catena(z, "4000963", nullptr));
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v.at(0), "K-CTR-248 v0: Scheda persona SP-000010: ")) << v.at(0);
    EXPECT_TRUE(contiene(v.at(0), "giorni: lunedi, mercoledi)")) << v.at(0);
}

// L'avviso esce in kzero controlla, in kzero confronta-schede sulla scheda A (non sulla B: un limite del K-038, come K-CTR-246) e nei
// problemi di kzero lega-persona. Sabotaggi: K-CTR-248 perso in confronta-schede; perso nei problemi dei comandi che scrivono.
TEST(AttesaTrasbordo, DoveEsceLAvviso) {
    const PacchettoInMemoria m = catena(limiti(con_le_schede(), std::nullopt, 10), "4000980", nullptr);
    const std::string c = le::leggi(m, "controlla");
    EXPECT_TRUE(contiene(c, "K-CTR-248")) << c;
    EXPECT_TRUE(contiene(c, "oltre il massimo della ditta ALFA")) << c;
    const auto confronto = [&](const char* scheda) {
        return le::leggi(m, "confronta-schede", [&](Parametri& p) {
            p.scheda = scheda;
            p.dal = day_from_text("2026-09-14");
            p.al = day_from_text("2026-09-20");
        });
    };
    const std::string a = confronto("SCH-4000961-1");
    EXPECT_TRUE(contiene(a, "K-CTR-248")) << a;
    EXPECT_TRUE(contiene(a, "la persona aspetta 14 minuti, il massimo e' 10 minuti")) << a;
    EXPECT_FALSE(contiene(confronto("SCH-4000980-1"), "K-CTR-248"));
    const std::string l =
        le::passo(limiti(con_le_schede(), std::nullopt, 10), "lega-persona", le::par_legame("SP-000010", "2026-09-14"),
                  {ca::con_b(ca::kA, "", b_andata("4000980"))})
            .uscita;
    EXPECT_TRUE(contiene(l, "K-CTR-248")) << l;
    EXPECT_TRUE(contiene(l, "la persona aspetta 14 minuti, il massimo e' 10 minuti")) << l;
}

// kzero legami-persona (versione 6): accanto all'attesa i due massimi (D2), testo e JSON. La ditta 10 e R-TN senza massimo: l'attesa 14 oltre il
// massimo della ditta (K-CTR-248 variante 2); il committente R-ATT 12 con la fonte: 14 oltre il suo (variante 0; al ritorno 1), 11 oltre la
// sola ditta al ritorno (3); 4 nessun avviso; con l'attesa negativa i massimi si vedono e l'avviso resta K-CTR-246; con l'altra ditta e con la
// parte B che non vale i due oggetti sono null. Sabotaggi: il JSON senza il massimo del committente; senza quello della ditta; i massimi non
// null con l'altra ditta o con la parte B che non vale; la variante del ritorno come l'andata.
TEST(AttesaTrasbordo, LegamiPersonaConIMassimi) {
    const PacchettoInMemoria d = catena(limiti(con_le_schede(), std::nullopt, 10), "4000980", nullptr);
    const std::string t = legami_persona(d, "SP-000010");
    EXPECT_TRUE(contiene(t, "al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:35, al centro la scheda B arriva alle 08:58: "
                            "attesa al trasbordo 14 minuti, oltre il massimo della ditta (avviso K-CTR-248); massimo del committente: nessuno "
                            "(regolamento R-TN); massimo della ditta ALFA: 10 minuti.\n"))
        << t;
    EXPECT_EQ(catena_json(d, "SP-000010").at("limite_committente"), JsonDati::parse(R"({"minuti": null, "regolamento": "R-TN", "fonte": null})"));
    EXPECT_EQ(catena_json(d, "SP-000010").at("limite_ditta"), JsonDati::parse(R"({"minuti": 10, "azienda": "ALFA"})"));
    EXPECT_EQ(catena_json(d, "SP-000010").at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-248", "variante": 2})"));
    const PacchettoInMemoria c = limiti(con_le_schede(), 12, 10);
    const PacchettoInMemoria c14 = catena(c, "4000980", "4000983");
    const std::string tc = legami_persona(c14, "SP-000010");
    EXPECT_TRUE(contiene(tc, "attesa al trasbordo 14 minuti, oltre il massimo del committente (avviso K-CTR-248); massimo del committente: 12 "
                             "minuti (regolamento R-ATT, Regolamento di prova n. 41/2026 (inventato), art. 7, comma 2); massimo della ditta "
                             "ALFA: 10 minuti.\n"))
        << tc;
    const JsonDati j = catena_json(c14, "SP-000010");
    EXPECT_EQ(j.at("attesa"), 14);
    EXPECT_EQ(j.at("limite_committente"), JsonDati::parse(R"j({"minuti": 12, "regolamento": "R-ATT", "fonte": {"documento":
        "Regolamento di prova n. 41/2026 (inventato)", "punto": "art. 7, comma 2", "riferimenti": null}})j"));
    EXPECT_EQ(j.at("limite_ditta"), JsonDati::parse(R"({"minuti": 10, "azienda": "ALFA"})"));
    EXPECT_EQ(j.at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-248", "variante": 0})"));
    EXPECT_EQ(catena_json(c14, "SP-000011").at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-248", "variante": 1})"));
    const std::string tr = legami_persona(c14, "SP-000011");
    EXPECT_TRUE(contiene(tr, "al trasbordo la scheda B arriva alle 16:26 e la scheda A parte alle 16:40: attesa al trasbordo 14 minuti, oltre il "
                             "massimo del committente (avviso K-CTR-248)"))
        << tr;
    EXPECT_EQ(catena_json(catena(c, nullptr, "4000982"), "SP-000011").at("avviso"),
              JsonDati::parse(R"({"controllo": "K-CTR-248", "variante": 3})"));
    const JsonDati q = catena_json(catena(c, "4000962", nullptr), "SP-000010");
    EXPECT_EQ(q.at("attesa"), 4);
    EXPECT_EQ(q.at("avviso"), nullptr);
    EXPECT_EQ(q.at("limite_committente").at("minuti"), 12);
    EXPECT_EQ(q.at("limite_ditta").at("minuti"), 10);
    // L'attesa negativa: i massimi si vedono, l'avviso resta K-CTR-246.
    const PacchettoInMemoria n = catena(c, "4000964", nullptr);
    const JsonDati jn = JsonDati::parse(legami_persona(n, "SP-000010", true)).at("schede").at(0).at("periodi").at(0).at("catena");
    EXPECT_EQ(jn.at("attesa"), -6);
    EXPECT_EQ(jn.at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-246", "variante": 0})"));
    EXPECT_EQ(jn.at("limite_committente").at("minuti"), 12);
    EXPECT_EQ(jn.at("limite_ditta").at("minuti"), 10);
    EXPECT_TRUE(contiene(legami_persona(n, "SP-000010"), "la scheda B passa dal trasbordo 6 minuti prima della scheda A (avviso K-CTR-246); "
                                                         "massimo del committente: 12 minuti (regolamento R-ATT, Regolamento di prova n. 41/2026 "
                                                         "(inventato), art. 7, comma 2); massimo della ditta ALFA: 10 minuti.\n"));
    // L'altra ditta e la parte B che non vale (il giovedi' la 4000963 non gira): null.
    const JsonDati ja = catena_json(le::lega(c, "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}), "SP-000010");
    EXPECT_EQ(ja.at("limite_committente"), nullptr);
    EXPECT_EQ(ja.at("limite_ditta"), nullptr);
    const JsonDati jb = JsonDati::parse(legami_persona(catena(c, "4000963", nullptr), "SP-000010", true)).at("schede").at(0).at("periodi");
    bool giovedi = false;
    for (const JsonDati& p : jb) {
        if (p.at("giorno") != "giovedi") {
            EXPECT_EQ(p.at("catena").at("limite_committente").at("minuti"), 12) << p.dump(2);
            continue;
        }
        giovedi = true;
        EXPECT_EQ(p.at("catena").at("scheda_b").at("vale"), false) << p.dump(2);
        EXPECT_EQ(p.at("catena").at("limite_committente"), nullptr) << p.dump(2);
        EXPECT_EQ(p.at("catena").at("limite_ditta"), nullptr) << p.dump(2);
    }
    EXPECT_TRUE(giovedi) << jb.dump(2);
}
