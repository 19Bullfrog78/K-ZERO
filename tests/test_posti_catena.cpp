// K-Zero - prove della persona della catena sulla scheda B nei posti e nel confronto (K-042): con la parte B che vale la persona e' a bordo della
// B dal trasbordo al centro (al ritorno dal centro al trasbordo), una volta per persona e per tratto, e la coincidenza del K-028 non la conta una
// seconda volta (la regola contro il doppio, DECISIONI.md K-042, con la tabella dei casi dell'arbitro). Dati inventati: la base delle prove della
// catena (tests/catena_prove.hpp) con le schede di tests/esempi/k042-posti, scelte e con i numeri di ogni caso. I comandi girano sul pacchetto in
// memoria (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
//
// Le schede (contratto CT-SCU, presa in carico 2026-09-10, dal 14/09/2026, calendario SCOLASTICO, da lunedi' a venerdi'); i numeri sono quelli del
// file, se il caso non li cambia (a: le discese della A al trasbordo; b: le salite della B al trasbordo):
// - 4000985/1 A (AA 104 AA): casa PAP-352 06:05 -> Ponte di Sorgenta (L-TRASB-PONTE) 06:21, a = 1;
// - 4000986/1 B (AA 106 AA): L-TRASB-PONTE 06:25 -> Centro diurno Il Faro (L-CENTRO) 06:50, b = 0;
// - 4000987/1 B' dell'infanzia (AA 107 AA): L-TRASB-PONTE 06:28 (1) -> Scuola infanzia Lagobello 06:45;
// - 4000988/1 A dell'infanzia (AA 103 AA): casa PAP-352 06:05 -> L-TRASB-PONTE 06:21 (2);
// - 4000989/1 A2 (AA 102 AA): casa PAP-360 06:00 -> L-TRASB-PONTE 06:10 (1, la persona X);
// - 4000990/1 (AA 105 AA): L-TRASB-PONTE 06:15 (1) -> L-CENTRO 06:40 (prima della A delle 06:21: K-CTR-246);
// - 4000991/1 (AA 101 AA): L-TRASB-PONTE 06:15 -> Croce di Pradello 06:18 -> L-TRASB-PONTE 06:24 -> L-CENTRO 06:45 (dal Ponte prima e dopo la A);
// - 4000992/1 (AA 117 AA): L-TRASB-PONTE 06:22 (1) -> Croce di Pradello 06:26 -> L-TRASB-PONTE 06:30 (0) -> L-CENTRO 06:50 (due volte dopo la A);
// - 4000993/1 A (AA 104 AA): casa PAP-352 06:05 (2) -> L-TRASB-PONTE 06:21 (1) -> L-TRASB-PONTE 06:21 (1): l'ultimo passaggio su due righe;
// - 4000998/1 (AA 107 AA): L-TRASB-PONTE 06:25 (1) -> L-CENTRO 06:50 (1) -> casa PAP-361 07:00 (1) -> Lagobello, Lago 07:10 (1): due giri;
// - 4001001/1 A senza coincidenza (AA 103 AA): casa PAP-352 06:05 (2) -> Scuola infanzia Lagobello 06:12 (1) -> L-TRASB-PONTE 06:21 (1): la
//   scuola dell'intestazione ha la sua riga (una A con 0 discese al trasbordo e la scuola senza la sua riga non si legge: K-023);
// al ritorno:
// - 4000994/1 A (AA 104 AA): L-TRASB-PONTE 18:40 -> casa PAP-352 18:55, a = 1 (le salite al trasbordo);
// - 4000995/1 B (AA 106 AA): L-CENTRO 18:05 -> L-TRASB-PONTE 18:30, b = 0 (le discese al trasbordo);
// - 4000996/1 A2 (AA 102 AA): L-TRASB-PONTE 18:50 (1, la persona X) -> casa PAP-360 19:00;
// - 4000997/1 (AA 107 AA): Lagobello, Lago 17:50 (1) -> casa PAP-361 18:00 (1) -> L-CENTRO 18:10 (1) -> L-TRASB-PONTE 18:30 (1): due giri;
// - 4001002/1 A senza coincidenza (AA 103 AA): L-TRASB-PONTE 18:40 (1) -> Scuola infanzia Lagobello 18:45 (1) -> casa PAP-352 18:55 (2).
// Le schede 4000999/1 e 4001000/1 (il caso del supervisore: la B dell'infanzia, con l'accompagnatore, al Ponte alle 08:25 e al ritorno alle
// 16:30) e 4001003/1, 4001004/1, 4001005/1 (il caso 4 e l'altra ditta) sono per le prove sul programma (tests/programma/prepara_k042.cmake).
// La persona P e' PT-000007 (casa PAP-352): SP-000010 all'andata, SP-000011 al ritorno (lunedi', mercoledi', giovedi'). Il giorno: lunedi'
// 2026-09-14.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "catena_prove.hpp"
#include "chiusura.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "posti.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;
namespace ca = kzero::prove::catena;

namespace {

const char* const kLunedi = "2026-09-14";
const std::string kCartella42 = KZERO_CARTELLA_PROVE "/esempi/k042-posti";

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}
bool uno_con(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return contiene(y, x); });
}

// I numeri di una riga di una scheda in un caso (la riga conta da 0; -1: come nel file), e l'ora se il caso la cambia (K-043: nullptr, come nel
// file).
struct Numeri {
    const char* nr;
    std::size_t riga;
    int car = -1, scar = -1;
    const char* ora = nullptr;
};

// Le schede di tests/esempi/k042-posti che servono al caso, con i numeri del caso (i Totali alunni sono le salite).
kzero::prove::schede::Fogli fogli(std::initializer_list<const char*> quali, std::initializer_list<Numeri> numeri) {
    const auto righe = [](const std::string& file) { return kzero::prove::schede::righe_tsv(kzero::prove::elenco_a_mano::leggi_testo(kCartella42 + "/" + file)); };
    const auto scelta = [&](const std::string& nr) {
        return std::any_of(quali.begin(), quali.end(), [&](const char* q) { return nr == std::string(q) + " / 1"; });
    };
    kzero::prove::schede::Fogli f{{}, {}, righe("date.tsv"), {}};
    for (const auto& x : righe("schede.tsv"))
        if (x.at(0) == "Nr" || scelta(x.at(0))) f.schede.push_back(x);
    std::map<std::string, std::size_t> riga;
    std::map<std::string, int> salite;
    for (auto x : righe("fermate.tsv")) {
        if (x.at(0) != "Nr" && !scelta(x.at(0))) continue;
        if (x.at(0) != "Nr") {
            const std::size_t r = riga[x.at(0)]++;
            for (const Numeri& n : numeri)
                if (x.at(0) == std::string(n.nr) + " / 1" && n.riga == r) {
                    if (n.car >= 0) x.at(4) = n.car > 0 ? "#" + std::to_string(n.car) : "";
                    if (n.scar >= 0) x.at(5) = n.scar > 0 ? "#" + std::to_string(n.scar) : "";
                    if (n.ora) x.at(1) = n.ora;
                }
            salite[x.at(0)] += x.at(4).empty() ? 0 : std::stoi(x.at(4).substr(1));
        }
        f.fermate.push_back(x);
    }
    for (auto& x : f.schede)
        if (x.at(0) != "Nr") x.at(13) = "#" + std::to_string(salite[x.at(0)]);
    return f;
}

// La base delle prove del legame (tests/legami_prove.hpp: senza le schede del K-038, che alle 08:xx sarebbero candidate della coincidenza), poi
// le schede del caso e le schede persona di P (dopo le schede: la casa PAP-352 nasce dalla lettura).
const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = le::base();
    return m;
}
PacchettoInMemoria con(std::initializer_list<const char*> quali, std::initializer_list<Numeri> numeri = {}) {
    PacchettoInMemoria m = kzero::prove::posti::con_tutte_le_schede(base(), fogli(quali, numeri), "2026-09-10");
    m = le::scheda_nuova(m, "", "Moro, Lia (inventato)", "andata", "casa", "L-CENTRO", "08:45");   // SP-000010, PT-000007
    m = le::scheda_nuova(m, "PT-000007", "", "ritorno", "L-CENTRO", "casa", "16:00");              // SP-000011
    return le::casa(m, "PT-000007", "PAP-352");
}
PacchettoInMemoria lega(const PacchettoInMemoria& m, const char* scheda, const std::vector<std::string>& righe) {
    return le::lega(m, scheda, "2026-09-14", righe);
}

// Le regole dei legami di P (andata: SP-000010; ritorno: SP-000011).
std::string a_andata(const std::string& a, const std::string& volta = "") {
    return "regola: SCH-" + a + "-1 / PAP-352 -> L-TRASB-PONTE" + (volta.empty() ? "" : " / " + volta);
}
std::string andata(const std::string& a, const std::string& b, const std::string& volta_b = "") {
    return a_andata(a) + " / scheda b: SCH-" + b + "-1 / L-TRASB-PONTE" + (volta_b.empty() ? "" : " / " + volta_b) + " -> L-CENTRO";
}
std::string ritorno(const std::string& a, const std::string& b) {
    return "regola: SCH-" + a + "-1 / L-TRASB-PONTE -> PAP-352 / scheda b: SCH-" + b + "-1 / L-CENTRO -> L-TRASB-PONTE";
}

Package pacchetto(const PacchettoInMemoria& m) { return le::lettura(m).pacchetto; }

// Il conto di un giro di una scheda quel giorno (kzero posti-liberi nel nucleo).
struct Conto {
    int scheda = -1;
    std::optional<int> punti;   // secondo i punti (con l'elenco) o il loro "almeno"
    int prudente = -1;
    std::vector<Code> legate;
    std::vector<OtherOnBoard> altre;
};
Conto conto(const PacchettoInMemoria& m, const char* scheda, int giro = 1, const char* d = kLunedi) {
    const Package p = pacchetto(m);
    const Index idx(p);
    const SeatsReport r = compute_seats(p, idx, DateRange{g(d), g(d)}, scheda);
    for (const SeatsVersion& v : r.versions) {
        if (v.card->code != scheda) continue;
        for (const SeatsPeriod& pe : v.per_giro.at(static_cast<std::size_t>(giro - 1)).periods)
            if (std::find(pe.days.begin(), pe.days.end(), g(d)) != pe.days.end()) {
                Conto c;
                c.scheda = pe.seats.card;
                c.punti = pe.seats.points ? pe.seats.points : pe.seats.points_at_least;
                c.prudente = pe.seats.prudent;
                c.legate = pe.seats.linked_persons;
                c.altre = pe.seats.others_from;
                return c;
            }
    }
    ADD_FAILURE() << "giro che non c'e': " << scheda << " " << giro << " " << d;
    return {};
}
std::string testo(const Conto& c) {
    std::string t = std::to_string(c.scheda) + "|" + (c.punti ? std::to_string(*c.punti) : "-") + "|" + std::to_string(c.prudente) + "|";
    for (const Code& x : c.legate) t += x + ",";
    return t;
}

// Un problema su una scheda di tests/esempi/k042-posti (la base ha i suoi: K-CTR-200 variante 2 sulle schede del K-034 al ritorno).
bool nostra(const Problem& p) {
    for (const Param& x : p.params)
        if (x.name == "scheda") return x.text >= "SCH-4000985-1" && x.text <= "SCH-4001002-1";
    return false;
}
// I problemi dei posti di quel controllo quel giorno, con il messaggio (visibilita' piena).
std::vector<std::string> problemi_posti(const PacchettoInMemoria& m, Check solo, const char* d = kLunedi) {
    const Lettura l = le::lettura(m);
    const Index idx(l.pacchetto);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : compute_seats(l.pacchetto, idx, DateRange{g(d), g(d)}).problems)
        if (p.check == solo && nostra(p)) out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
std::vector<std::string> coincidenze(const PacchettoInMemoria& m, const char* d = kLunedi) { return problemi_posti(m, Check::SeatsCoincidence, d); }

// Il confronto di un giorno su una scheda (kzero confronta-schede --scheda, testo), con visibilita' piena.
std::string confronto(const PacchettoInMemoria& m, const char* scheda, const char* d = kLunedi) {
    return le::leggi(m, "confronta-schede", [&](Parametri& q) {
        q.scheda = scheda;
        q.dal = day_from_text(d);
        q.al = day_from_text(d);
    });
}

// Le corse legate di P quel giorno sulla versione in vigore di una scheda (righe), dal nucleo.
std::vector<std::pair<std::size_t, std::size_t>> corse(const PacchettoInMemoria& m, const char* scheda, const char* d = kLunedi) {
    const Package p = pacchetto(m);
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    std::vector<std::pair<std::size_t, std::size_t>> out;
    for (const auto& [k, v] : linked_rides(p, idx, cal, DateRange{g(d), g(d)}))
        for (const ServiceCard& s : p.service_cards)
            if (s.code == scheda && card_version_on(s, g(d)) == k.first)
                for (const LinkedRide& r : v)
                    if (r.person == "PT-000007") out.push_back({r.from_row, r.to_row});
    return out;
}

// Un file del pacchetto in memoria cambiato a mano.
PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}
PacchettoInMemoria cambia_la_b(const PacchettoInMemoria& m, const std::function<void(JsonDati&)>& f) {
    return cambia(m, "schede_persona.json", [&](JsonDati& d) {
        for (JsonDati& l : d.at("legami"))
            if (l.at("scheda") == "SP-000010") f(l["storia"].back()["regole"][0]["scheda_b"]);
    });
}

const std::string kNessuna = "K-CTR-200";

}  // namespace

// --- La persona sulla scheda B (punto 1 a) -------------------------------------------------------------------------------------------

// Caso 1 (a = 1: P; b = 0): la persona e' sulla B dal trasbordo al centro, una volta; la coincidenza non la conta (0 | 1 | 1, nessun K-CTR-200);
// sulla A come prima. Sabotaggi: la parte B che non entra (il prudente 0); la persona non tolta dalla coincidenza (K-CTR-200 e la scheda 1).
TEST(PostiCatena, Caso1LaPersonaSullaB) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "0|1|1|PT-000007,");
    EXPECT_EQ(corse(m, "SCH-4000986-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{0, 1}}));
    EXPECT_EQ(testo(conto(m, "SCH-4000985-1")), "1|1|1|PT-000007,");
    EXPECT_TRUE(coincidenze(m).empty()) << tutti(coincidenze(m));
    // Oggi (senza la catena, solo la A): la coincidenza la porta sulla B con i numeri.
    const PacchettoInMemoria solo_a = lega(con({"4000985", "4000986"}), "SP-000010", {a_andata("4000985")});
    EXPECT_EQ(testo(conto(solo_a, "SCH-4000986-1")), "1|1|1|");
    EXPECT_EQ(coincidenze(solo_a).size(), 1u);
}

// Mai prima del trasbordo, mai dopo il centro: sulla 4000998 (andata: Ponte -> centro -> PAP-361 -> Lago, due giri) la persona e' solo nel
// primo giro; sulla 4000997 (ritorno: Lago -> PAP-361 -> centro -> Ponte, due giri) solo nel secondo. Il confronto: sale al trasbordo e scende
// al centro (al ritorno il contrario). Sabotaggi: la B fino alla fine della scheda all'andata (la persona nel secondo giro); dall'inizio della
// scheda al ritorno (la persona nel primo giro).
TEST(PostiCatena, MaiDopoIlCentroNePrimaDelTrasbordo) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000998"}), "SP-000010", {andata("4000985", "4000998")});
    EXPECT_EQ(corse(m, "SCH-4000998-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{0, 1}}));
    EXPECT_EQ(testo(conto(m, "SCH-4000998-1", 1)), "1|1|1|PT-000007,");
    EXPECT_EQ(testo(conto(m, "SCH-4000998-1", 2)), "1|0|1|");
    const std::string c = confronto(m, "SCH-4000998-1");
    EXPECT_TRUE(contiene(c, "06:25 L-TRASB-PONTE (1a volta): salgono 1 sulla scheda, 1 con il punto o legate; scendono 0 sulla scheda, 0 con il "
                            "punto o legate. Persone legate che salgono: PT-000007 (SP-000010)."))
        << c;
    EXPECT_TRUE(contiene(c, "06:50 L-CENTRO (1a volta): salgono 0 sulla scheda, 0 con il punto o legate; scendono 1 sulla scheda, 1 con il punto o "
                            "legate. Persone legate che scendono: PT-000007 (SP-000010)."))
        << c;
    const PacchettoInMemoria r = lega(con({"4000994", "4000997"}), "SP-000011", {ritorno("4000994", "4000997")});
    EXPECT_EQ(corse(r, "SCH-4000997-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{2, 3}}));
    EXPECT_EQ(testo(conto(r, "SCH-4000997-1", 1)), "1|0|1|");
    EXPECT_EQ(testo(conto(r, "SCH-4000997-1", 2)), "1|1|1|PT-000007,");
    const std::string cr = confronto(r, "SCH-4000997-1");
    EXPECT_TRUE(contiene(cr, "Persone legate che salgono: PT-000007 (SP-000011).")) << cr;
    EXPECT_TRUE(contiene(cr, "18:30 L-TRASB-PONTE (1a volta): salgono 0 sulla scheda, 0 con il punto o legate; scendono 1 sulla scheda, 1 con il "
                             "punto o legate. Persone legate che scendono: PT-000007 (SP-000011)."))
        << cr;
}

// Caso 7 (a = 2: P e X; b = 0), con la B che gira ma la parte B che non vale, per le tre cause (il luogo della scheda persona cambiato, le volte
// diverse, la versione confermata sparita): la persona non e' sulla B e la coincidenza e' quella di oggi (2 | - | 2, K-CTR-200 variante 0 con 2
// che mancano, senza "di cui"). Sabotaggi: la persona sulla B anche quando la parte B non vale; tolta dalla coincidenza con la catena che non e'
// completa.
TEST(PostiCatena, Caso7LaParteBCheNonVale) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000986"}, {{"4000985", 0, 2, -1}, {"4000985", 1, -1, 2}}), "SP-000010",
                                      {andata("4000985", "4000986")});
    // Il luogo cambiato: dal 21/9 la persona va all'infanzia (la B scende ancora al centro).
    Parametri pc = le::par();
    pc.scheda = "SP-000010";
    pc.dal = g("2026-09-21");
    const PacchettoInMemoria luogo = le::passo(m, "cambia-scheda-persona", pc, {"arrivo: L-INFANZIA"}).m;
    const PacchettoInMemoria volte = cambia_la_b(m, [](JsonDati& b) { b["sale"]["volta"] = 2; });
    const PacchettoInMemoria sparita = cambia_la_b(m, [](JsonDati& b) { b["versione"] = 7; });
    const std::string oggi =
        "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arrivano 2 persone dalle schede "
        "SCH-4000985-1 (coincidenza), e sulla scheda li' ne salgono 0: le 2 che mancano sono contate a bordo dal trasbordo alla fine della scheda";
    for (const auto& [n, d, perche] : std::vector<std::tuple<PacchettoInMemoria, const char*, const char*>>{
             {luogo, "2026-09-21", "luogo"}, {volte, kLunedi, "volte"}, {sparita, kLunedi, "versione"}}) {
        EXPECT_EQ(testo(conto(n, "SCH-4000986-1", 1, d)), "2|2|2|") << perche;
        EXPECT_TRUE(corse(n, "SCH-4000986-1", d).empty()) << perche;
        const std::vector<std::string> v = coincidenze(n, d);
        EXPECT_TRUE(uno_con(v, oggi)) << perche << "\n" << tutti(v);
        EXPECT_FALSE(uno_con(v, "di cui")) << perche << "\n" << tutti(v);
    }
    // La stessa cosa con la parte B che vale: la persona sulla B e tolta dalla coincidenza (caso 3).
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "1|2|2|PT-000007,");
}

// Nei giorni da decidere e in quelli bloccati (senza casa) la persona e' sulla B e tolta dalla coincidenza, come nei giorni nostri. Sabotaggio:
// la persona sulla B solo nei giorni nostri e non bloccati.
TEST(PostiCatena, NeiGiorniDaDecidereEBloccati) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    Parametri pd = le::par();
    pd.scheda = "SP-000010";
    pd.dal = g("2026-09-14");
    const PacchettoInMemoria da_decidere = le::passo(m, "cambia-scheda-persona", pd, {"fa: da decidere"}).m;
    Parametri pc = le::par();
    pc.persona = "PT-000007";
    pc.dal = g("2026-09-14");
    const PacchettoInMemoria bloccato = le::passo(m, "casa-persona", pc, {"casa: nessuna"}).m;
    for (const PacchettoInMemoria* n : {&da_decidere, &bloccato}) {
        EXPECT_EQ(testo(conto(*n, "SCH-4000986-1")), "0|1|1|PT-000007,");
        EXPECT_TRUE(coincidenze(*n).empty()) << tutti(coincidenze(*n));
    }
}

// La carrozzina (K-CTR-199 variante 1) anche sulla B: una persona nuova con la scheda persona attrezzata e la catena. Sabotaggio: la carrozzina
// segnata solo sulla A.
TEST(PostiCatena, LaCarrozzinaAncheSullaB) {
    PacchettoInMemoria m = le::scheda_nuova(con({"4000985", "4000986"}), "", "Riva, Ugo (inventato)", "andata", "casa", "L-CENTRO", "08:45",
                                            {"attrezzato: si"});   // SP-000012, PT-000008
    m = le::casa(m, "PT-000008", "PAP-352");
    m = lega(m, "SP-000012", {andata("4000985", "4000986")});
    const std::vector<std::string> v = problemi_posti(m, Check::SeatsWheelchairs);
    EXPECT_TRUE(uno_con(v, "K-CTR-199 v1: Scheda SCH-4000986-1 (versione 1): la persona legata PT-000008 (scheda persona SP-000012) ha la scheda "
                           "attrezzata"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-199 v1: Scheda SCH-4000985-1 (versione 1): la persona legata PT-000008")) << tutti(v);
}

// --- La regola contro il doppio: la tabella dell'arbitro (punto 1 b) ------------------------------------------------------------------

// Casi 2 ... 5 (P sale sulla B con la catena): 2) a = 1, b = 1: 1 | 1 | 1; 3) a = 2, b = 0: 1 | 2 | 2, manca 1; 4) a = 2, b = 1: 2 | 2 | 2,
// manca 1; 5) a = 1, b = 3: 3 | 1 | 3. Sabotaggi: i contati non ridotti (caso 4: niente K-CTR-200 e la scheda 1); la persona non tolta dalla
// coincidenza (casi 2 e 3).
TEST(PostiCatena, Casi2345) {
    const auto caso = [](int a, int b) {
        return lega(con({"4000985", "4000986"}, {{"4000985", 0, a, -1}, {"4000985", 1, -1, a}, {"4000986", 0, b, -1}, {"4000986", 1, -1, b}}),
                    "SP-000010", {andata("4000985", "4000986")});
    };
    const PacchettoInMemoria c2 = caso(1, 1), c3 = caso(2, 0), c4 = caso(2, 1), c5 = caso(1, 3);
    EXPECT_EQ(testo(conto(c2, "SCH-4000986-1")), "1|1|1|PT-000007,");
    EXPECT_TRUE(coincidenze(c2).empty()) << tutti(coincidenze(c2));
    EXPECT_EQ(testo(conto(c3, "SCH-4000986-1")), "1|2|2|PT-000007,");
    EXPECT_EQ(coincidenze(c3), std::vector<std::string>{
                                   "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arrivano 2 persone "
                                   "dalle schede SCH-4000985-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' ne salgono 0: quella "
                                   "che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, il 2026-09-14. Il programma "
                                   "non corregge la scheda."});
    EXPECT_EQ(testo(conto(c4, "SCH-4000986-1")), "2|2|2|PT-000007,");
    EXPECT_EQ(coincidenze(c4), std::vector<std::string>{
                                   "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arrivano 2 persone "
                                   "dalle schede SCH-4000985-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' ne salgono 1, di cui 1 "
                                   "contata dal suo legame: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre "
                                   "schede, il 2026-09-14. Il programma non corregge la scheda."});
    EXPECT_EQ(testo(conto(c5, "SCH-4000986-1")), "3|1|3|PT-000007,");
    EXPECT_TRUE(coincidenze(c5).empty()) << tutti(coincidenze(c5));
}

// Caso 6: "altra ditta" (la persona prosegue con un'altra ditta), una B' dopo la A con b' = 0: nessuno arriva, la persona non e' su nessuna
// scheda dopo il trasbordo (B': 0, oggi 1), nessun K-CTR-200; senza la B' nemmeno la variante 2. Sabotaggi: l'altra ditta non tolta (K-CTR-200 e
// la B' a 1); la variante 2 con il numero non ridotto.
TEST(PostiCatena, Caso6AltraDitta) {
    const std::string altra = a_andata("4000985") + " / altra ditta: BETA";
    const PacchettoInMemoria m = lega(con({"4000985", "4000986"}), "SP-000010", {altra});
    EXPECT_EQ(conto(m, "SCH-4000986-1").scheda, 0);
    EXPECT_EQ(conto(m, "SCH-4000986-1").prudente, 0);
    EXPECT_TRUE(conto(m, "SCH-4000986-1").legate.empty());
    EXPECT_TRUE(corse(m, "SCH-4000986-1").empty());
    EXPECT_TRUE(coincidenze(m).empty()) << tutti(coincidenze(m));
    const PacchettoInMemoria senza_b = lega(con({"4000985"}), "SP-000010", {altra});
    EXPECT_TRUE(coincidenze(senza_b).empty()) << tutti(coincidenze(senza_b));
    // Oggi senza la catena: la variante 2 con 1 persona.
    const PacchettoInMemoria solo_a = lega(con({"4000985"}), "SP-000010", {a_andata("4000985")});
    EXPECT_EQ(coincidenze(solo_a),
              std::vector<std::string>{"K-CTR-200 v2: Scheda SCH-4000985-1 (versione 1): 1 persona prosegue al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle "
                                       "06:21) verso la scuola SC-CENTRO (Centro diurno Il Faro), ma nessun'altra scheda passa da li' dopo quel giorno: a bordo di chi prosegue "
                                       "forse mancano, il 2026-09-14. Va visto a mano."});
}

// Caso 8 (a = 2: P e X; P con la catena sulla B, b = 0; la coincidenza preferisce la B' che va alla scuola della A, b' = 1): B 0 | 1 | 1, B'
// 1 | - | 1, nessun K-CTR-200. Sabotaggio: i contati ridotti anche sulla B' (K-CTR-200 e la B' a 2).
TEST(PostiCatena, Caso8LaCoincidenzaSceglieUnAltraB) {
    const PacchettoInMemoria m = lega(con({"4000988", "4000986", "4000987"}), "SP-000010",
                                      {"regola: SCH-4000988-1 / PAP-352 -> L-TRASB-PONTE / scheda b: SCH-4000986-1 / L-TRASB-PONTE -> L-CENTRO"});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "0|1|1|PT-000007,");
    EXPECT_EQ(conto(m, "SCH-4000987-1").scheda, 1);
    EXPECT_EQ(conto(m, "SCH-4000987-1").prudente, 1);
    EXPECT_TRUE(conto(m, "SCH-4000987-1").legate.empty());
    EXPECT_TRUE(coincidenze(m).empty()) << tutti(coincidenze(m));
}

// X5 (K-043, il caso che mancava al K-042): l'attesa 0. La B della persona passa dal trasbordo alla stessa ora in cui la A arriva (06:21); la
// coincidenza del K-028 sceglie un'altra B', che va alla scuola della A (l'infanzia; la B della persona va al centro). a = 1 (solo P, con la
// catena completa), b' = 0 a quella riga: B 0 | 1 | 1, B' 0 | 0 | 0 senza persone in piu', nessun K-CTR-200. Sabotaggio: l'attesa 0 come catena
// non completa ("wait > 0" in LinkedChain::complete_for_coincidence): P resta nella coincidenza, K-CTR-200 sulla B' con 1 persona e la B' a 1.
TEST(PostiCatena, X5AttesaZero) {
    const PacchettoInMemoria m = lega(con({"4000988", "4000986", "4000987"}, {{"4000988", 0, 1, -1},
                                                                              {"4000988", 1, -1, 1},
                                                                              {"4000986", 0, -1, -1, "06:21"},
                                                                              {"4000987", 0, 0, -1},
                                                                              {"4000987", 1, -1, 0}}),
                                      "SP-000010", {andata("4000988", "4000986")});
    {   // davvero l'attesa 0, con la parte B che vale
        const Package p = pacchetto(m);
        const Index idx(p);
        const PointsCalendar cal(p, idx);
        const LinkedOnBoard l = linked_on_board(p, idx, cal, DateRange{g(kLunedi), g(kLunedi)});
        ASSERT_EQ(l.chains.count(g(kLunedi)), 1u);
        ASSERT_EQ(l.chains.at(g(kLunedi)).size(), 1u);
        EXPECT_NE(l.chains.at(g(kLunedi))[0].b, nullptr);
        EXPECT_EQ(l.chains.at(g(kLunedi))[0].wait, 0);
    }
    EXPECT_EQ(corse(m, "SCH-4000986-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{0, 1}}));
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "0|1|1|PT-000007,");
    const Conto b1 = conto(m, "SCH-4000987-1");
    EXPECT_EQ(testo(b1), "0|0|0|");
    EXPECT_TRUE(b1.altre.empty());
    EXPECT_TRUE(coincidenze(m).empty()) << tutti(coincidenze(m));
}

// Caso 9 (la A1 4001001 porta P senza coincidenza: la sua scuola ha la sua riga; la A2 porta X, a2 = 1; b = 1, il numero di P): 2 | 2 | 2, manca 1: X non e' "coperto" dal
// numero di P. Il "di cui" dei contati comprende le persone arrivate da qualunque A (il messaggio nomina solo la A2). Sabotaggio: i contati ridotti
// solo per chi arriva da quella A (niente K-CTR-200, la scheda 1).
TEST(PostiCatena, Caso9ContatiDaQualunqueA) {
    const PacchettoInMemoria m = lega(con({"4001001", "4000989", "4000986"}, {{"4000986", 0, 1, -1}, {"4000986", 1, -1, 1}}), "SP-000010",
                                      {andata("4001001", "4000986")});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "2|2|2|PT-000007,");
    EXPECT_EQ(coincidenze(m), std::vector<std::string>{
                                  "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arriva 1 persona "
                                  "dalle schede SCH-4000989-1 (coincidenza), e sulla scheda li' ne salgono 1, di cui 1 contata dal suo legame: quella "
                                  "che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, il 2026-09-14. Il programma "
                                  "non corregge la scheda."});
}

// Una A ridotta a 0 prima, nell'ordine dei codici, di una A con un numero (la A1 porta P con la catena, a1 = 1; la A2 porta X, a2 = 1; b = 0):
// manca 1, che viene dalla A2, e la A2 resta tra le altre schede. Sabotaggio (dell'arbitro): il ciclo delle fonti che si ferma alla A ridotta a 0
// ("break"): la A2 sparisce dalle altre schede.
TEST(PostiCatena, UnaARidottaAZeroNonFermaLeAltre) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000989", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    const Conto c = conto(m, "SCH-4000986-1");
    EXPECT_EQ(testo(c), "1|2|2|PT-000007,");
    ASSERT_EQ(c.altre.size(), 1u);
    EXPECT_EQ(c.altre[0].card, "SCH-4000989-1");
    EXPECT_EQ(c.altre[0].count, 1);
    EXPECT_TRUE(c.altre[0].coincidence);
    EXPECT_EQ(coincidenze(m), std::vector<std::string>{
                                  "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arrivano 2 persone "
                                  "dalle schede SCH-4000985-1, SCH-4000989-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' ne "
                                  "salgono 0: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, il "
                                  "2026-09-14. Il programma non corregge la scheda."});
}

// Caso 10 (la A 4001001 senza coincidenza: la sua scuola, l'infanzia, ha la sua riga; P con la catena; b = 0): 0 | 1 | 1, nessun K-CTR-200.
TEST(PostiCatena, Caso10SenzaCoincidenza) {
    const PacchettoInMemoria m = lega(con({"4001001", "4000986"}), "SP-000010", {andata("4001001", "4000986")});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "0|1|1|PT-000007,");
    EXPECT_TRUE(coincidenze(m).empty()) << tutti(coincidenze(m));
}

// Casi 11, 11b, 11c (la B prima della A, K-CTR-246): la persona e' contata sulla sua B; la coincidenza e' quella di oggi, salvo quando sceglie
// proprio la sua B. 11) nessun'altra B dopo la A: B 0 | 1 | 1 e K-CTR-200 variante 2 (come oggi); 11b) con una B'' dopo la A (b'' = 0): B''
// 1 | - | 1 con K-CTR-200 variante 0; 11c) la B passa dal Ponte prima e dopo la A, la persona legata alla 1a volta, b2 = 0: dopo la 2a 0 | 1 | 1,
// non 2. Sabotaggi: con K-CTR-246 la persona tolta dalla B (11); tolta dalla coincidenza (11b: la B'' perde il suo 1); non tolta quando la
// coincidenza sceglie la sua B (11c: K-CTR-200 e la scheda 1).
TEST(PostiCatena, Casi11LaBPrimaDellaA) {
    const PacchettoInMemoria c11 =
        lega(con({"4000985", "4000990"}, {{"4000990", 0, 0, -1}, {"4000990", 1, -1, 0}}), "SP-000010", {andata("4000985", "4000990")});
    EXPECT_EQ(testo(conto(c11, "SCH-4000990-1")), "0|1|1|PT-000007,");
    EXPECT_EQ(coincidenze(c11),
              std::vector<std::string>{"K-CTR-200 v2: Scheda SCH-4000985-1 (versione 1): 1 persona prosegue al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle "
                                       "06:21) verso la scuola SC-CENTRO (Centro diurno Il Faro), ma nessun'altra scheda passa da li' dopo quel giorno: a bordo di chi prosegue "
                                       "forse mancano, il 2026-09-14. Va visto a mano."});
    const PacchettoInMemoria c11b = lega(con({"4000985", "4000990", "4000986"}, {{"4000990", 0, 0, -1}, {"4000990", 1, -1, 0}}), "SP-000010",
                                         {andata("4000985", "4000990")});
    EXPECT_EQ(testo(conto(c11b, "SCH-4000990-1")), "0|1|1|PT-000007,");
    EXPECT_EQ(conto(c11b, "SCH-4000986-1").scheda, 1);
    EXPECT_EQ(conto(c11b, "SCH-4000986-1").prudente, 1);
    EXPECT_TRUE(conto(c11b, "SCH-4000986-1").legate.empty());
    EXPECT_EQ(coincidenze(c11b), std::vector<std::string>{
                                     "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arriva 1 persona "
                                     "dalle schede SCH-4000985-1 (coincidenza), e sulla scheda li' ne salgono 0: quella che manca e' contata a bordo dal "
                                     "trasbordo alla fine della scheda, tra le altre schede, il 2026-09-14. Il programma non corregge la scheda."});
    const PacchettoInMemoria c11c = lega(con({"4000985", "4000991"}), "SP-000010", {andata("4000985", "4000991", "1")});
    EXPECT_EQ(corse(c11c, "SCH-4000991-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{0, 3}}));
    EXPECT_EQ(testo(conto(c11c, "SCH-4000991-1")), "0|1|1|PT-000007,");
    EXPECT_TRUE(coincidenze(c11c).empty()) << tutti(coincidenze(c11c));
}

// Casi 12 e 12b (P con due schede persona uguali, tutte e due con la catena): persone, non schede persona. 12) a = 2 (P e X), b = 0:
// 1 | 2 | 2, manca 1; 12b) a = 3 (P, X, Y), b = 2: 3 | 2 | 3, manca 1. Sabotaggi: arrivano ridotti per scheda persona (12: niente K-CTR-200);
// contati ridotti per scheda persona (12b: mancano 2).
TEST(PostiCatena, Casi12PersoneNonSchedePersona) {
    const auto due_schede = [](const PacchettoInMemoria& m) {
        PacchettoInMemoria n = lega(m, "SP-000010", {andata("4000985", "4000986")});
        n = le::scheda_nuova(n, "PT-000007", "", "andata", "casa", "L-CENTRO", "08:45");   // SP-000012
        return lega(n, "SP-000012", {andata("4000985", "4000986")});
    };
    const PacchettoInMemoria c12 = due_schede(con({"4000985", "4000986"}, {{"4000985", 0, 2, -1}, {"4000985", 1, -1, 2}}));
    EXPECT_EQ(testo(conto(c12, "SCH-4000986-1")), "1|2|2|PT-000007,");
    EXPECT_TRUE(uno_con(coincidenze(c12), "arrivano 2 persone dalle schede SCH-4000985-1 (coincidenza), di cui 1 contata dal suo legame, e sulla "
                                          "scheda li' ne salgono 0: quella che manca"))
        << tutti(coincidenze(c12));
    const PacchettoInMemoria c12b = due_schede(
        con({"4000985", "4000986"}, {{"4000985", 0, 3, -1}, {"4000985", 1, -1, 3}, {"4000986", 0, 2, -1}, {"4000986", 1, -1, 2}}));
    EXPECT_EQ(testo(conto(c12b, "SCH-4000986-1")), "3|2|3|PT-000007,");
    EXPECT_TRUE(uno_con(coincidenze(c12b), "arrivano 3 persone dalle schede SCH-4000985-1 (coincidenza), di cui 1 contata dal suo legame, e sulla "
                                           "scheda li' ne salgono 2, di cui 1 contata dal suo legame: quella che manca"))
        << tutti(coincidenze(c12b));
}

// Caso 13 (la A1 porta P e Q con la catena, a1 = 1; la A2 porta X, a2 = 1; b = 0): mai sotto zero per ogni A, non sulla somma: 1 | 3 | 3, manca
// 1. Sabotaggio: "mai sotto zero" sulla somma (niente K-CTR-200, la scheda 0).
TEST(PostiCatena, Caso13MaiSottoZeroPerOgniA) {
    PacchettoInMemoria m = lega(con({"4000985", "4000989", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    m = le::scheda_nuova(m, "", "Sole, Ivo (inventato)", "andata", "casa", "L-CENTRO", "08:45");   // SP-000012, PT-000008
    m = le::casa(m, "PT-000008", "PAP-352");
    m = lega(m, "SP-000012", {andata("4000985", "4000986")});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "1|3|3|PT-000007,PT-000008,");
    EXPECT_EQ(coincidenze(m), std::vector<std::string>{
                                  "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arrivano 2 persone "
                                  "dalle schede SCH-4000985-1, SCH-4000989-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' ne "
                                  "salgono 0: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, il "
                                  "2026-09-14. Il programma non corregge la scheda."});
}

// Il plurale del "di cui" (D1): la A porta P, Q e X (a = 3); P e Q, con la catena, salgono sulla B, che li scrive (b = 2): arrivano 3, di cui 2
// contate dal loro legame; contati 2, di cui 2: 3 | 3 | 3, manca 1 (X). Sabotaggio: il plurale scritto come il singolare nel catalogo.
TEST(PostiCatena, IlPluraleDelDiCui) {
    PacchettoInMemoria m = lega(con({"4000985", "4000986"}, {{"4000985", 0, 3, -1}, {"4000985", 1, -1, 3}, {"4000986", 0, 2, -1}, {"4000986", 1, -1, 2}}),
                                "SP-000010", {andata("4000985", "4000986")});
    m = le::scheda_nuova(m, "", "Sole, Ivo (inventato)", "andata", "casa", "L-CENTRO", "08:45");   // SP-000012, PT-000008
    m = le::casa(m, "PT-000008", "PAP-352");
    m = lega(m, "SP-000012", {andata("4000985", "4000986")});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "3|3|3|PT-000007,PT-000008,");
    EXPECT_EQ(coincidenze(m), std::vector<std::string>{
                                  "K-CTR-200 v0: Scheda SCH-4000986-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:25) arrivano 3 persone "
                                  "dalle schede SCH-4000985-1 (coincidenza), di cui 2 contate dal loro legame, e sulla scheda li' ne salgono 2, di cui 2 "
                                  "contate dal loro legame: quella che manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre "
                                  "schede, il 2026-09-14. Il programma non corregge la scheda."});
}

// Caso 14 (P scende alla penultima riga dello stesso ultimo passaggio, X all'ultima: St. Scar. 1; b = 0): la coincidenza conta l'ultima riga,
// P non si toglie: 1 | 2 | 2, manca 1. Sabotaggio: arrivano ridotti anche per l'altra riga dell'ultimo passaggio (niente K-CTR-200).
TEST(PostiCatena, Caso14LaRigaCheLaCoincidenzaConta) {
    const PacchettoInMemoria m = lega(con({"4000993", "4000986"}), "SP-000010",
                                      {a_andata("4000993", "1") + " / scheda b: SCH-4000986-1 / L-TRASB-PONTE -> L-CENTRO"});
    EXPECT_EQ(testo(conto(m, "SCH-4000986-1")), "1|2|2|PT-000007,");
    EXPECT_TRUE(uno_con(coincidenze(m), "arriva 1 persona dalle schede SCH-4000993-1 (coincidenza), e sulla scheda li' ne salgono 0: quella che "
                                        "manca"))
        << tutti(coincidenze(m));
}

// Caso 15 (a = 2: P e X; la B passa dal Ponte due volte dopo la A: alla 1a b1 = 1, X; P sale alla 2a, b2 = 0): i contati si riducono solo alla
// riga della coincidenza: nessun K-CTR-200, il giro 1 | 1 | 1 (dopo la 2a riga il vero e' 2: il limite del prudente, il massimo e non la somma,
// nel DIARIO). Sabotaggio: i contati ridotti alla stessa B a un'altra volta (K-CTR-200 e la scheda 2).
TEST(PostiCatena, Caso15UnAltraVoltaDellaStessaB) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000992"}, {{"4000985", 0, 2, -1}, {"4000985", 1, -1, 2}}), "SP-000010",
                                      {andata("4000985", "4000992", "2")});
    EXPECT_EQ(corse(m, "SCH-4000992-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{2, 3}}));
    EXPECT_EQ(testo(conto(m, "SCH-4000992-1")), "1|1|1|PT-000007,");
    EXPECT_TRUE(coincidenze(m).empty()) << tutti(coincidenze(m));
}

// Caso 16 (D2: A2 al Ponte alle 06:10 con X, St. Scar. 1; la B alle 06:15 con St. Car. 1, il numero di P; la A di P alle 06:21, K-CTR-246): i
// contati della B si riducono anche per P (attesa negativa): 2 | 2 | 2, manca 1 (X), "di cui 1 contata dal suo legame"; per la A di P la
// coincidenza come oggi (nessuna B dopo: variante 2). Sabotaggio: le persone con K-CTR-246 non tolte dai contati (X perso: 1 | 1 | 1).
TEST(PostiCatena, Caso16ContatiAncheConLaBPrimaDellaA) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000989", "4000990"}), "SP-000010", {andata("4000985", "4000990")});
    EXPECT_EQ(testo(conto(m, "SCH-4000990-1")), "2|2|2|PT-000007,");
    const std::vector<std::string> v = coincidenze(m);
    EXPECT_TRUE(uno_con(v, "K-CTR-200 v0: Scheda SCH-4000990-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 06:15) arriva 1 persona "
                           "dalle schede SCH-4000989-1 (coincidenza), e sulla scheda li' ne salgono 1, di cui 1 contata dal suo legame: quella che "
                           "manca"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-200 v2: Scheda SCH-4000985-1 (versione 1): 1 persona prosegue")) << tutti(v);
    EXPECT_EQ(v.size(), 2u) << tutti(v);
}

// Il limite (DIARIO): la scheda A non scrive P nei suoi St. Scar. (a = 1 e' X; P con la catena; b = 0). Il programma non lo puo' sapere: e'
// il caso 1 (la persona tolta, X perso): 0 | 1 | 1, il vero 2 (oggi 1).
TEST(PostiCatena, LimiteLaSchedaANonScrivePersona) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    EXPECT_EQ(conto(m, "SCH-4000986-1").prudente, 1);
    EXPECT_TRUE(coincidenze(m).empty());
}

// Il ritorno (casi 1, 4, 6, 9): la A riparte dal Ponte alle 18:40 (a: le salite), la B arriva al Ponte alle 18:30 (b: le discese). 1) a = 1,
// b = 0: 0 | 1 | 1; 4) a = 2, b = 1: 2 | 2 | 2, manca 1 (variante 1); 6) altra ditta: nessuno, nessun avviso; 9) la A senza coincidenza (4001002: la sua scuola
// ha la sua riga) porta P, la A2 delle 18:50 porta X, b = 1: 2 | 2 | 2, manca 1. Sabotaggio: il ritorno calcolato come l'andata (la riga della A dove la persona
// scende, quella della B dove sale).
TEST(PostiCatena, IlRitorno) {
    const auto caso = [](int a, int b, const std::string& regola, std::initializer_list<const char*> schede) {
        return lega(con(schede, {{"4000994", 0, a, -1}, {"4000994", 1, -1, a}, {"4000995", 0, b, -1}, {"4000995", 1, -1, b}}), "SP-000011", {regola});
    };
    const std::string catena = ritorno("4000994", "4000995");
    const PacchettoInMemoria c1 = caso(1, 0, catena, {"4000994", "4000995"});
    EXPECT_EQ(corse(c1, "SCH-4000995-1"), (std::vector<std::pair<std::size_t, std::size_t>>{{0, 1}}));
    EXPECT_EQ(testo(conto(c1, "SCH-4000995-1")), "0|1|1|PT-000007,");
    EXPECT_TRUE(coincidenze(c1).empty()) << tutti(coincidenze(c1));
    const PacchettoInMemoria c4 = caso(2, 1, catena, {"4000994", "4000995"});
    EXPECT_EQ(testo(conto(c4, "SCH-4000995-1")), "2|2|2|PT-000007,");
    EXPECT_EQ(coincidenze(c4), std::vector<std::string>{
                                   "K-CTR-200 v1: Scheda SCH-4000995-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 18:30) proseguono 2 "
                                   "persone con le schede SCH-4000994-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' ne scendono "
                                   "1, di cui 1 contata dal suo legame: quella che manca e' contata a bordo dall'inizio della scheda al trasbordo, tra "
                                   "le altre schede, il 2026-09-14. Il programma non corregge la scheda."});
    const PacchettoInMemoria c6 = caso(1, 0, "regola: SCH-4000994-1 / L-TRASB-PONTE -> PAP-352 / altra ditta: BETA", {"4000994", "4000995"});
    EXPECT_EQ(conto(c6, "SCH-4000995-1").scheda, 0);
    EXPECT_TRUE(conto(c6, "SCH-4000995-1").legate.empty());
    EXPECT_TRUE(coincidenze(c6).empty()) << tutti(coincidenze(c6));
    const PacchettoInMemoria c9 = lega(con({"4001002", "4000995", "4000996"}, {{"4000995", 0, 1, -1}, {"4000995", 1, -1, 1}}), "SP-000011",
                                       {ritorno("4001002", "4000995")});
    EXPECT_EQ(testo(conto(c9, "SCH-4000995-1")), "2|2|2|PT-000007,");
    EXPECT_EQ(coincidenze(c9), std::vector<std::string>{
                                   "K-CTR-200 v1: Scheda SCH-4000995-1 (versione 1): al punto di trasbordo L-TRASB-PONTE (Ponte di Sorgenta, piazzale) (alle 18:30) prosegue 1 persona "
                                   "con le schede SCH-4000996-1 (coincidenza), e sulla scheda li' ne scendono 1, di cui 1 contata dal suo legame: quella "
                                   "che manca e' contata a bordo dall'inizio della scheda al trasbordo, tra le altre schede, il 2026-09-14. Il programma "
                                   "non corregge la scheda."});
}

// kzero controlla (i posti nel periodo del pacchetto, check_seats) passa dalla stessa regola: il caso 4 con il "di cui" e il caso 1 senza
// avviso nei giorni di P. Sabotaggio: una seconda strada per i problemi dei posti che non toglie la persona.
TEST(PostiCatena, KzeroControllaConLaStessaRegola) {
    const PacchettoInMemoria c1 = lega(con({"4000985", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    const PacchettoInMemoria c4 = lega(con({"4000985", "4000986"}, {{"4000985", 0, 2, -1}, {"4000985", 1, -1, 2}, {"4000986", 0, 1, -1}, {"4000986", 1, -1, 1}}),
                                       "SP-000010", {andata("4000985", "4000986")});
    const auto avvisi = [](const PacchettoInMemoria& m) {
        const Lettura l = le::lettura(m);
        const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
        std::vector<std::string> out;
        for (const Problem& p : group_by_days(check_package(l.pacchetto)))
            if (p.check == Check::SeatsCoincidence && contiene(pr.messaggio(p), "SCH-40009"))
                if (contiene(pr.messaggio(p), "SCH-4000985-1") || contiene(pr.messaggio(p), "SCH-4000986-1")) out.push_back(pr.messaggio(p));
        return out;
    };
    // La scheda persona di P vale il lunedi', il mercoledi' e il giovedi' (105 giorni): il martedi' e il venerdi' (70 giorni) la A porta una
    // persona che non e' P e la coincidenza la conta come oggi.
    const std::vector<std::string> v1 = avvisi(c1);
    ASSERT_EQ(v1.size(), 1u) << tutti(v1);
    EXPECT_TRUE(contiene(v1[0], "arriva 1 persona dalle schede SCH-4000985-1 (coincidenza), e sulla scheda li' ne salgono 0: quella che manca e' "
                                "contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, in 70 giorni tra il 2026-09-15 e il "
                                "2027-06-11"))
        << v1[0];
    const std::vector<std::string> v = avvisi(c4);
    ASSERT_EQ(v.size(), 2u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "arrivano 2 persone dalle schede SCH-4000985-1 (coincidenza), di cui 1 contata dal suo legame, e sulla scheda li' "
                               "ne salgono 1, di cui 1 contata dal suo legame: quella che manca e' contata a bordo dal trasbordo alla fine della "
                               "scheda, tra le altre schede, in 105 giorni tra il 2026-09-14 e il 2027-06-10"))
        << v[0];
    EXPECT_TRUE(contiene(v[1], "arrivano 2 persone dalle schede SCH-4000985-1 (coincidenza), e sulla scheda li' ne salgono 1: quella che manca "
                               "e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede, in 70 giorni"))
        << v[1];
}

// --- Il confronto (punto 1 d) --------------------------------------------------------------------------------------------------------

// kzero confronta-schede --scheda <la B>: la persona sale al trasbordo e scende al centro. Dove la B scrive St. Car. 1 (caso 2) K-CTR-182 al
// trasbordo non c'e' piu'; dove scrive 0 (caso 1) K-CTR-181 variante 0, una per versione, con due passaggi diversi: il trasbordo e il centro
// (D3: la variante 1, la scuola di scarico, solo con utenti dell'elenco che scendono li' per quella scuola). Sabotaggi: la parte B che non entra (K-CTR-182 torna con b = 1); --scheda B senza la persona.
TEST(PostiCatena, IlConfrontoSullaB) {
    const PacchettoInMemoria c2 = lega(con({"4000985", "4000986"}, {{"4000986", 0, 1, -1}, {"4000986", 1, -1, 1}}), "SP-000010",
                                       {andata("4000985", "4000986")});
    const std::string t2 = confronto(c2, "SCH-4000986-1");
    EXPECT_FALSE(contiene(t2, "K-CTR-182")) << t2;
    EXPECT_FALSE(contiene(t2, "K-CTR-181")) << t2;
    EXPECT_TRUE(contiene(t2, "lunedi 2026-09-14: numeri uguali.")) << t2;
    EXPECT_TRUE(contiene(t2, "Persone legate che salgono: PT-000007 (SP-000010).")) << t2;
    // Oggi (la persona solo sulla A): K-CTR-182 al trasbordo della B.
    const PacchettoInMemoria solo_a =
        lega(con({"4000985", "4000986"}, {{"4000986", 0, 1, -1}, {"4000986", 1, -1, 1}}), "SP-000010", {a_andata("4000985")});
    EXPECT_TRUE(contiene(confronto(solo_a, "SCH-4000986-1"), "K-CTR-182")) << confronto(solo_a, "SCH-4000986-1");
    const PacchettoInMemoria c1 = lega(con({"4000985", "4000986"}), "SP-000010", {andata("4000985", "4000986")});
    const std::string t1 = confronto(c1, "SCH-4000986-1");
    EXPECT_FALSE(contiene(t1, "K-CTR-182")) << t1;
    EXPECT_TRUE(contiene(t1, "lunedi 2026-09-14: numeri diversi.")) << t1;
    const Lettura l = le::lettura(c1);
    const Index idx(l.pacchetto);
    std::vector<std::pair<int, std::string>> varianti;
    for (const Problem& p : compare_points(l.pacchetto, idx, DateRange{g(kLunedi), g(kLunedi)}, "SCH-4000986-1").problems)
        if (p.check == Check::PointsCountsDiffer || p.check == Check::PointsPassageEmpty) {
            std::string luogo;
            long long passaggi = 0;
            for (const Param& x : p.params) {
                if (x.name == "luogo") luogo = x.text;
                if (x.name == "passaggi") passaggi = x.number;
            }
            varianti.push_back({p.variant, definizione_controllo(p.check).codice + " " + luogo + " " + std::to_string(passaggi)});
        }
    std::sort(varianti.begin(), varianti.end());
    EXPECT_EQ(varianti, (std::vector<std::pair<int, std::string>>{{0, "K-CTR-181 L-TRASB-PONTE 2"}}));
}

// I posti e il confronto sulla B sono uguali per ogni utente (tutti i dati, i soli personali, nessuno): il legame e la catena sono dati comuni
// (la gemella di Legami.PostiEConfrontoUgualiPerOgniUtente, sulla B del caso 4). Sabotaggio: la persona sulla B solo per chi vede i dati
// personali (o particolari).
TEST(PostiCatena, PostiEConfrontoUgualiPerOgniUtenteSullaB) {
    const PacchettoInMemoria m = lega(con({"4000985", "4000986"}, {{"4000985", 0, 2, -1}, {"4000985", 1, -1, 2}, {"4000986", 0, 1, -1}, {"4000986", 1, -1, 1}}),
                                      "SP-000010", {andata("4000985", "4000986")});
    const auto conti = [&](const std::string& comando, kzero::api::Visibilita v) {
        const JsonDati j = JsonDati::parse(le::leggi(
            m, comando,
            [&](Parametri& q) {
                q.scheda = "SCH-4000986-1";
                q.dal = day_from_text("2026-09-14");
                q.al = day_from_text("2026-09-18");
            },
            v, true));
        JsonDati out = JsonDati::array();
        for (const JsonDati& ver : j.at("versioni")) {
            if (comando == "posti-liberi") {
                for (const JsonDati& gi : ver.at("giri"))
                    for (const JsonDati& pe : gi.at("periodi"))
                        out.push_back(JsonDati::array({pe.at("giorni"), pe.at("a_bordo"), pe.at("liberi"), pe.at("persone_legate"), pe.at("stato")}));
            } else {
                for (const JsonDati& pe : ver.at("periodi"))
                    for (const JsonDati& pa : pe.at("passaggi"))
                        out.push_back(JsonDati::array({pe.at("giorni"), pe.at("diverso"), pa.at("riga"), pa.at("salgono"), pa.at("scendono"),
                                                       pa.at("legate_salgono"), pa.at("legate_scendono")}));
            }
        }
        out.push_back(j.at("problemi").size());
        return out;
    };
    for (const char* comando : {"posti-liberi", "confronta-schede"}) {
        const JsonDati tutti_i_dati = conti(comando, {true, true});
        EXPECT_TRUE(contiene(tutti_i_dati.dump(), "PT-000007")) << comando << " " << tutti_i_dati.dump();
        EXPECT_EQ(conti(comando, {true, false}), tutti_i_dati) << comando;
        EXPECT_EQ(conti(comando, {false, false}), tutti_i_dati) << comando;
    }
}
