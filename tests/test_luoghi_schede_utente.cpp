// K-Zero - prove della riservatezza dei luoghi privati delle schede utente (K-040): un luogo privato porta a porta che e' la partenza o l'arrivo
// (di tipo luogo) di una versione di una scheda utente (scheda persona) e' legato: l'indirizzo si vede solo con i dati personali e particolari
// insieme. Dati inventati: la base delle prove del legame (tests/legami_prove.hpp) con porta_a_porta_sensibile falso e nessun luogo sensibile,
// cosi' si vede solo cio' che lega la regola provata. I comandi girano sul pacchetto in memoria (senza cassaforte). Ogni prova dice il
// sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <functional>
#include <string>
#include <vector>

#include "chiusura.hpp"
#include "legami_prove.hpp"
#include "riservatezza.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;

namespace {

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// Cambia un file del pacchetto in memoria (un file scritto a mano, fuori dai comandi).
PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}
// porta_a_porta_sensibile falso e nessun luogo sensibile; gli indirizzi (inventati) dei luoghi privati delle prove: PAP-343 (la casa di
// nessuno, fermata della scheda servizio 4000933), PP-01 (dove sale il passeggero P-D1) e il ricovero privato PR-01.
PacchettoInMemoria spento(const PacchettoInMemoria& m) {
    const PacchettoInMemoria n = cambia(m, "pacchetto.json", [](JsonDati& d) { d["impostazioni"]["porta_a_porta_sensibile"] = false; });
    return cambia(n, "luoghi.json", [](JsonDati& d) {
        d["schema_versione"] = 3;   // l'indirizzo a campi (le schede servizio da sole scrivono la versione 2)
        for (JsonDati& l : d.at("luoghi")) l.erase("sensibile");
        for (JsonDati& l : d.at("luoghi_privati")) {
            const std::string c = l.at("codice").get<std::string>();
            const char* via = c == "PAP-343" ? "Via dei Tigli (inventata)" : c == "PP-01" ? "Via delle Rose (inventata)" : c == "PR-01" ? "Via dei Salici (inventata)" : nullptr;
            if (!via) continue;
            l.erase("indirizzo");
            l["via"] = via;
        }
    });
}
const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = spento(le::base());
    return m;
}
Package pacchetto(const PacchettoInMemoria& m) { return le::lettura(m).pacchetto; }

// Chi e' legato nel pacchetto (LegameSensibile, la regola di tutte le uscite e della cassaforte).
struct Legati {
    bool casa, passeggero, utente;
};
Legati legati(const PacchettoInMemoria& m, const char* luogo, const char* passeggero = "", const char* utente = "") {
    const Lettura l = le::lettura(m);
    const Index idx(l.pacchetto);
    const LegameSensibile ls(&idx);
    return {ls.casa(luogo), ls.passeggero(passeggero), ls.utente(utente)};
}
bool legato(const PacchettoInMemoria& m, const char* luogo) { return legati(m, luogo).casa; }
// Dove va l'indirizzo del luogo nella cassaforte: "legati" (solo con tutti e due i permessi), "personali" o "" (non c'e').
std::string sezione_dell_indirizzo(const PacchettoInMemoria& m, const char* testo) {
    const chiusura::Separazione s = chiusura::separa(le::lettura(m));
    for (const Voce& v : s.contenuto.legati)
        if (contiene(v.valore.dump(), testo)) return "legati";
    for (const Voce& v : s.contenuto.personali)
        if (contiene(v.valore.dump(), testo)) return "personali";
    return "";
}

// Una scheda utente nuova di una persona nuova (CT-SCU, "fa: nostra", dal 2026-09-14): SP-000010 sulla base.
PacchettoInMemoria con_la_scheda(const PacchettoInMemoria& m, const char* verso, const char* partenza, const char* arrivo) {
    return le::scheda_nuova(m, "", "Neri, Pia (inventato)", verso, partenza, arrivo, std::string(verso) == "andata" ? "08:00" : "16:00");
}
// Il lato di una versione della scheda utente nel pacchetto letto: tipo e luogo.
const PersonCard* scheda(const Package& p, const char* codice) {
    for (const PersonCard& c : p.person_cards)
        if (c.code == codice) return &c;
    return nullptr;
}

}  // namespace

// --- Punto 1: la regola ----------------------------------------------------------------------------------------------------------------

// L'arrivo di una scheda utente all'andata in un luogo privato porta a porta (PAP-343, usato prima solo come fermata di una scheda servizio):
// il luogo e' legato e il suo indirizzo va nella sezione dei legati della cassaforte. Prima della scheda no. Sabotaggio: l'arrivo non guardato.
TEST(LuoghiSchedeUtente, ArrivoDellaVersioneLegato) {
    EXPECT_FALSE(legato(base(), "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(base(), "Via dei Tigli"), "personali");
    const PacchettoInMemoria m = con_la_scheda(base(), "andata", "casa", "PAP-343");
    const Package p = pacchetto(m);
    const PersonCard* c = scheda(p, "SP-000010");
    ASSERT_NE(c, nullptr);
    ASSERT_EQ(c->versions.size(), 1u);
    EXPECT_EQ(c->versions.at(0).content.arrival.kind, PersonSideKind::Place);
    EXPECT_EQ(c->versions.at(0).content.arrival.place, "PAP-343");
    EXPECT_TRUE(legato(m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Tigli"), "legati");
}

// La partenza di una scheda utente al ritorno da un luogo privato porta a porta: legato. Sabotaggio: la partenza non guardata.
TEST(LuoghiSchedeUtente, PartenzaDellaVersioneLegata) {
    const PacchettoInMemoria m = con_la_scheda(base(), "ritorno", "PAP-343", "casa");
    const Package p = pacchetto(m);
    const PersonCard* c = scheda(p, "SP-000010");
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->versions.at(0).content.departure.place, "PAP-343");
    EXPECT_TRUE(legato(m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Tigli"), "legati");
}

// Ogni versione presente conta, non solo l'ultima: la versione 1 arriva a PAP-343, la 2 (dal 2027-02-01, a mano) a L-CENTRO; la 1 resta,
// accorciata, e il luogo resta legato. Sabotaggio: solo l'ultima versione di ogni scheda.
TEST(LuoghiSchedeUtente, UnaVersioneCheNonELUltima) {
    const PacchettoInMemoria m1 = con_la_scheda(base(), "andata", "casa", "PAP-343");
    Parametri pc = le::par();
    pc.scheda = "SP-000010";
    pc.dal = g("2027-02-01");
    const PacchettoInMemoria m = le::passo(m1, "cambia-scheda-persona", pc, {"arrivo: L-CENTRO"}).m;
    const Package p = pacchetto(m);
    const PersonCard* c = scheda(p, "SP-000010");
    ASSERT_NE(c, nullptr);
    ASSERT_EQ(c->versions.size(), 2u);
    EXPECT_EQ(c->versions.at(0).content.arrival.place, "PAP-343");
    EXPECT_EQ(c->versions.at(0).valid.to, g("2027-01-31"));
    EXPECT_EQ(c->versions.at(1).content.arrival.place, "L-CENTRO");
    EXPECT_TRUE(legato(m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Tigli"), "legati");
    EXPECT_FALSE(legato(m, "L-CENTRO"));   // un luogo pubblico resta comune
}

// Il giro finale: il passeggero P-D1 e l'utente dell'elenco U-000001 (il suo punto portato a mano su PP-01) salgono a PP-01. Quando PP-01
// diventa l'arrivo di una scheda utente, il luogo e' legato e con lui, come per le case del K-033, chi ci sale. Prima no. Sabotaggio: i luoghi
// delle versioni aggiunti dopo il giro finale.
TEST(LuoghiSchedeUtente, ChiSaleNelLuogoDellaVersioneLegato) {
    const PacchettoInMemoria con_utente = cambia(base(), "elenco_utenti.json", [](JsonDati& d) {
        for (JsonDati& l : d.at("elenchi"))
            for (JsonDati& u : l.at("utenti"))
                if (u.at("codice") == "U-000001") u.at("punti").at(0).at("storia").at(0).at("regole").at(0)["luogo"] = "PP-01";
    });
    const Legati prima = legati(con_utente, "PP-01", "P-D1", "U-000001");
    EXPECT_FALSE(prima.casa);
    EXPECT_FALSE(prima.passeggero);
    EXPECT_FALSE(prima.utente);
    const Legati dopo = legati(con_la_scheda(con_utente, "andata", "casa", "PP-01"), "PP-01", "P-D1", "U-000001");
    EXPECT_TRUE(dopo.casa);
    EXPECT_TRUE(dopo.passeggero);
    EXPECT_TRUE(dopo.utente);
}

// Un pacchetto senza case, punti, legami ne' luoghi sensibili (le schede servizio della base, nessuna scheda utente prima), con il solo luogo
// della versione: legato. Sabotaggio: i luoghi delle versioni aggiunti dopo l'uscita anticipata di LegameSensibile.
TEST(LuoghiSchedeUtente, IlSoloLuogoDellaVersione) {
    const PacchettoInMemoria vuoto = spento(le::con_le_schede());
    const PacchettoInMemoria m = con_la_scheda(vuoto, "andata", "casa", "PAP-343");
    const Package p = pacchetto(m);
    EXPECT_EQ(p.person_cards.size(), 1u);
    EXPECT_TRUE(p.person_homes.empty());
    EXPECT_TRUE(p.person_points.empty());
    EXPECT_TRUE(p.person_links.empty());
    EXPECT_FALSE(p.manifest.door_to_door_sensitive);
    for (const Place& l : p.places) EXPECT_FALSE(l.sensitive) << l.code;
    EXPECT_FALSE(legato(vuoto, "PAP-343"));
    EXPECT_TRUE(legato(m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Tigli"), "legati");
}

// Solo i luoghi privati porta a porta: un ricovero privato (PR-01) e un luogo pubblico (L-CENTRO) come lato di una versione restano come sono
// (l'indirizzo del ricovero nei personali). Sabotaggio: anche i luoghi pubblici o i ricoveri legati.
TEST(LuoghiSchedeUtente, NeLuoghiPubbliciNeRicoveri) {
    const PacchettoInMemoria m = con_la_scheda(base(), "andata", "casa", "PR-01");
    const Package p = pacchetto(m);
    const PersonCard* c = scheda(p, "SP-000010");
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->versions.at(0).content.arrival.place, "PR-01");
    EXPECT_FALSE(legato(m, "PR-01"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Salici"), "personali");
    EXPECT_FALSE(legato(m, "L-CENTRO"));   // l'arrivo di SP-000001
}

// kzero punto-persona --togli di un punto in un luogo che e' anche il lato di una versione: il togli e' accettato (il luogo resta legato per la
// versione) e il luogo resta, legato. Senza la versione lo stesso togli e' rifiutato (K-ERR-073, come nelle prove del K-034). Il codice del togli
// non cambia. Sabotaggio: il lato della versione non guardato (il togli rifiutato).
TEST(LuoghiSchedeUtente, PuntoToltoNelLuogoDellaVersione) {
    Parametri pp = le::par();
    pp.persona = "PT-000001";
    pp.dal = g("2026-09-14");
    pp.al = g("2027-06-12");
    const auto col_punto = le::passo(base(), "punto-persona", pp, {"verso: andata", "luogo: PAP-343", "giorni: giovedi"});
    ASSERT_TRUE(contiene(col_punto.uscita, "PU-000002")) << col_punto.uscita;
    Parametri togli = le::par("2026-10-06", "il punto non serve piu' (prova)");
    togli.punto = "PU-000002";
    togli.togli = true;
    EXPECT_TRUE(contiene(le::errore(col_punto.m, "punto-persona", togli), "K-ERR-073: Il luogo privato PAP-343 del punto PU-000002"));
    const PacchettoInMemoria con_versione = con_la_scheda(col_punto.m, "andata", "casa", "PAP-343");
    const auto tolto = le::passo(con_versione, "punto-persona", togli);
    EXPECT_TRUE(contiene(tolto.uscita, "Il luogo privato PAP-343 resta in luoghi.json: lo usano altri dati, e resta legato")) << tolto.uscita;
    const Package p = pacchetto(tolto.m);
    for (const PersonPoint& x : p.person_points) EXPECT_NE(x.code, "PU-000002");
    bool c_e = false;
    for (const Place& l : p.places) c_e = c_e || l.code == "PAP-343";
    EXPECT_TRUE(c_e);
    EXPECT_TRUE(legato(tolto.m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(tolto.m, "Via dei Tigli"), "legati");
}
