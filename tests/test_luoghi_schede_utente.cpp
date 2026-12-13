// K-Zero - prove della riservatezza dei luoghi privati delle schede utente (K-040): un luogo privato porta a porta che e' la partenza o l'arrivo
// (di tipo luogo) di una versione di una scheda utente (scheda persona) e' legato: l'indirizzo si vede solo con i dati personali e particolari
// insieme. Dati inventati: la base delle prove del legame (tests/legami_prove.hpp) con porta_a_porta_sensibile falso e nessun luogo sensibile,
// cosi' si vede solo cio' che lega la regola provata. I comandi girano sul pacchetto in memoria (senza cassaforte). Ogni prova dice il
// sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "chiusura.hpp"
#include "controlli.hpp"
#include "legami_prove.hpp"
#include "riservatezza.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;
namespace pe = kzero::prove::persone;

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


// --- Punto 2: il "per sempre" (schede_persona.json versione 7, luoghi_ricordati) ------------------------------------------------------

namespace {
// L'elenco dei luoghi ricordati nel pacchetto (come nel file).
std::vector<std::string> ricordati(const PacchettoInMemoria& m) {
    const Package p = pacchetto(m);
    return {p.remembered_places.begin(), p.remembered_places.end()};
}
using Lista = std::vector<std::string>;
// Il file schede_persona.json com'e' scritto (versione e elenco).
JsonDati file_schede(const PacchettoInMemoria& m) { return JsonDati::parse(m.file.at("schede_persona.json")); }
// Un comando a mano sulla scheda (CT-SCU), "dal" e righe; restituisce il passo (pacchetto e uscita in testo).
pe::Passo cambia_scheda(const PacchettoInMemoria& m, const char* scheda, const char* dal, const std::vector<std::string>& righe) {
    Parametri p = le::par();
    p.scheda = scheda;
    p.dal = g(dal);
    return le::passo(m, "cambia-scheda-persona", p, righe);
}
pe::Passo togli_scheda(const PacchettoInMemoria& m, const char* scheda, bool tutte) {
    Parametri p = le::par("2026-10-06", "scheda scritta per errore (prova)");
    p.scheda = scheda;
    p.tutte = tutte;
    return le::passo(m, "togli-scheda-persona", p);
}
std::string riga_ricordato(const std::string& codice) {
    return "Il luogo privato " + codice + " resta in luoghi.json, legato (l'indirizzo si vede solo con i dati personali e particolari insieme): "
           "una scheda utente l'ha usato. Si cancella solo a mano, se nessun altro dato lo usa.";
}
// SP-000010 con due versioni: la 1 arriva a PAP-343 dal 2026-09-14, la 2 (a mano) a PP-01 dal 2027-02-01 (la 1 resta, accorciata).
PacchettoInMemoria due_versioni() {
    return cambia_scheda(con_la_scheda(base(), "andata", "casa", "PAP-343"), "SP-000010", "2027-02-01", {"arrivo: PP-01"}).m;
}
}  // namespace

// La versione 1 di SP-000010 (arrivo PAP-343) sostituita a mano da cambia-scheda-persona dallo stesso giorno (arrivo L-CENTRO): la versione
// se ne va e PAP-343 resta legato per sempre (nei luoghi ricordati, file versione 7). L'uscita lo dice, solo con il codice. Sabotaggi: i
// luoghi delle versioni tolte da add_person_version non ricordati; cambia-scheda-persona che non scrive l'elenco; l'elenco scritto ma non
// letto da LegameSensibile; l'uscita con l'indirizzo.
TEST(LuoghiSchedeUtente, VersioneAndataConCambia) {
    const PacchettoInMemoria m1 = con_la_scheda(base(), "andata", "casa", "PAP-343");
    EXPECT_TRUE(ricordati(m1).empty());
    EXPECT_FALSE(file_schede(m1).contains("luoghi_ricordati"));
    const auto x = cambia_scheda(m1, "SP-000010", "2026-09-14", {"arrivo: L-CENTRO"});
    EXPECT_TRUE(contiene(x.uscita, "Versioni tolte (cominciavano da quel giorno in poi): 1.")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-343"))) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "Via dei Tigli")) << x.uscita;
    const Package p = pacchetto(x.m);
    ASSERT_EQ(scheda(p, "SP-000010")->versions.size(), 1u);
    EXPECT_EQ(scheda(p, "SP-000010")->versions.at(0).content.arrival.place, "L-CENTRO");
    EXPECT_EQ(ricordati(x.m), Lista{"PAP-343"});
    EXPECT_EQ(file_schede(x.m).at("schema_versione"), 7);
    EXPECT_EQ(file_schede(x.m).at("luoghi_ricordati"), JsonDati({"PAP-343"}));
    EXPECT_TRUE(legato(x.m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Tigli"), "legati");
}

// togli-scheda-persona senza --tutte toglie l'ultima versione (la 2, arrivo PP-01): PP-01 resta legato per sempre; la versione 1 riprende la
// sua fine. Sabotaggi: i luoghi dell'ultima versione tolta da remove_person_card non ricordati; togli-scheda-persona che non scrive l'elenco.
TEST(LuoghiSchedeUtente, VersioneAndataConTogli) {
    const PacchettoInMemoria m = due_versioni();
    EXPECT_TRUE(legato(m, "PP-01"));   // per la versione 2
    const auto x = togli_scheda(m, "SP-000010", false);
    EXPECT_TRUE(contiene(x.uscita, "tolta la versione 2")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PP-01"))) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, riga_ricordato("PAP-343"))) << x.uscita;
    const Package p = pacchetto(x.m);
    ASSERT_EQ(scheda(p, "SP-000010")->versions.size(), 1u);
    EXPECT_EQ(ricordati(x.m), Lista{"PP-01"});
    EXPECT_TRUE(legato(x.m, "PP-01"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via delle Rose"), "legati");
    EXPECT_TRUE(legato(x.m, "PAP-343"));   // la versione 1, presente
}

// togli-scheda-persona --tutte: tutte e due le versioni se ne vanno, PAP-343 e PP-01 restano legati per sempre. Sabotaggio: i luoghi delle
// versioni tolte con --tutte non ricordati.
TEST(LuoghiSchedeUtente, VersioniAndateConTogliTutte) {
    const auto x = togli_scheda(due_versioni(), "SP-000010", true);
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-343"))) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PP-01"))) << x.uscita;
    EXPECT_EQ(scheda(pacchetto(x.m), "SP-000010"), nullptr);
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-343", "PP-01"}));
    EXPECT_TRUE(legato(x.m, "PAP-343"));
    EXPECT_TRUE(legato(x.m, "PP-01"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Tigli"), "legati");
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via delle Rose"), "legati");
}

// Sostituita tre volte (PAP-343, poi PP-01, poi L-CENTRO, poi di nuovo PAP-343, sempre dallo stesso giorno): l'elenco si allunga, in ordine;
// il luogo pubblico L-CENTRO non entra. Sabotaggi: l'elenco riscritto con i soli luoghi dell'ultimo comando; anche i luoghi pubblici ricordati.
TEST(LuoghiSchedeUtente, SostituitaDueVolte) {
    const auto a = cambia_scheda(con_la_scheda(base(), "andata", "casa", "PAP-343"), "SP-000010", "2026-09-14", {"arrivo: PP-01"});
    EXPECT_EQ(ricordati(a.m), Lista{"PAP-343"});
    const auto b = cambia_scheda(a.m, "SP-000010", "2026-09-14", {"arrivo: L-CENTRO"});
    EXPECT_TRUE(contiene(b.uscita, riga_ricordato("PP-01"))) << b.uscita;
    EXPECT_FALSE(contiene(b.uscita, riga_ricordato("PAP-343"))) << b.uscita;   // non e' andato via con questo comando
    EXPECT_EQ(ricordati(b.m), (Lista{"PAP-343", "PP-01"}));
    EXPECT_TRUE(legato(b.m, "PAP-343"));
    EXPECT_TRUE(legato(b.m, "PP-01"));
    // La versione con L-CENTRO (un luogo pubblico) che se ne va: L-CENTRO non si ricorda (mai un luogo pubblico).
    const auto c = cambia_scheda(b.m, "SP-000010", "2026-09-14", {"arrivo: PAP-343"});
    EXPECT_FALSE(contiene(c.uscita, riga_ricordato("L-CENTRO"))) << c.uscita;
    EXPECT_EQ(ricordati(c.m), (Lista{"PAP-343", "PP-01"}));
    EXPECT_FALSE(legato(c.m, "L-CENTRO"));
}

// Sostituita (PAP-343 -> PP-01) e poi la scheda tolta (--tutte: l'ultima versione ne ha tolte altre): restano tutti e due.
TEST(LuoghiSchedeUtente, SostituitaEPoiTolta) {
    const auto a = cambia_scheda(con_la_scheda(base(), "andata", "casa", "PAP-343"), "SP-000010", "2026-09-14", {"arrivo: PP-01"});
    EXPECT_TRUE(contiene(le::errore(a.m, "togli-scheda-persona", [] {
                             Parametri p = le::par("2026-10-06", "prova");
                             p.scheda = "SP-000010";
                             return p;
                         }()),
                         "ha tolto altre versioni"));
    const auto x = togli_scheda(a.m, "SP-000010", true);
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-343", "PP-01"}));
    EXPECT_TRUE(legato(x.m, "PAP-343"));
    EXPECT_TRUE(legato(x.m, "PP-01"));
}

namespace {
// PT-000001 (SP-000001, andata casa PAP-341 -> L-CENTRO) con il punto del giovedi' a PAP-343 (PU-000002) e il legame del giovedi' su quel
// punto (scheda servizio 4000933); poi il punto tolto: PAP-343 resta usato soltanto dal legame (e dalla fermata della scheda servizio).
PacchettoInMemoria legame_sul_luogo(bool voce_dopo = false) {
    Parametri pp = le::par();
    pp.persona = "PT-000001";
    pp.dal = g("2026-09-14");
    pp.al = g("2027-06-12");
    const PacchettoInMemoria col_punto = le::passo(base(), "punto-persona", pp, {"verso: andata", "luogo: PAP-343", "giorni: giovedi"}).m;
    PacchettoInMemoria legata = le::lega(col_punto, "SP-000001", "2026-09-14",
                                         {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi",
                                          "regola: SCH-4000933-1 / PAP-343 -> L-CENTRO / giovedi"});
    // voce_dopo: dal 2026-10-05 una voce nuova senza la regola del giovedi' (PAP-343 resta solo nella voce di prima, nella storia).
    if (voce_dopo) legata = le::lega(legata, "SP-000001", "2026-10-05", {"regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / lunedi, mercoledi"});
    Parametri togli = le::par("2026-10-06", "il punto non serve piu' (prova)");
    togli.punto = "PU-000002";
    togli.togli = true;
    return le::passo(legata, "punto-persona", togli).m;
}
}  // namespace

// La scheda SP-000001 tolta con --tutte: i suoi legami se ne vanno (K-034, cambio 11) ma i loro luoghi privati restano legati per sempre
// (PAP-343, usato soltanto dal legame; anche la casa PAP-341, per D6 dell'arbitro). Sabotaggio: remember_link_places non chiamata.
TEST(LuoghiSchedeUtente, LegameCancellatoConTutte) {
    const PacchettoInMemoria m = legame_sul_luogo();
    EXPECT_TRUE(legato(m, "PAP-343"));   // per il legame
    const auto x = togli_scheda(m, "SP-000001", true);
    EXPECT_TRUE(contiene(x.uscita, "Tolti anche i suoi legami: 1 voce.")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-343"))) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-341"))) << x.uscita;
    const Package p = pacchetto(x.m);
    EXPECT_TRUE(p.person_links.empty());
    for (const PersonPoint& pt : p.person_points) EXPECT_NE(pt.place, "PAP-343");
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-341", "PAP-343"}));
    EXPECT_TRUE(legato(x.m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Tigli"), "legati");
}

// Lo stesso con togli-scheda-persona SENZA --tutte dell'unica versione rimasta: la scheda se ne va con i suoi legami, i luoghi restano.
// Sabotaggio: i luoghi dei legami ricordati solo con --tutte.
TEST(LuoghiSchedeUtente, LegameCancellatoConLUltimaVersione) {
    const auto x = togli_scheda(legame_sul_luogo(), "SP-000001", false);
    EXPECT_TRUE(contiene(x.uscita, "(la scheda non c'e' piu'; il codice non si da' piu')")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "Tolti anche i suoi legami: 1 voce.")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-343"))) << x.uscita;
    EXPECT_TRUE(pacchetto(x.m).person_links.empty());
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-341", "PAP-343"}));
    EXPECT_TRUE(legato(x.m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Tigli"), "legati");
}

// Tutta la storia del legame: la voce dal 2026-09-14 (con la regola del giovedi' a PAP-343) sostituita dal 2026-10-05 da una voce senza; la
// scheda tolta con --tutte: PAP-343, che era soltanto nella voce di prima, resta legato per sempre. Sabotaggio: i luoghi della sola ultima voce.
TEST(LuoghiSchedeUtente, LegameCancellatoConTuttaLaStoria) {
    const PacchettoInMemoria m = legame_sul_luogo(true);
    {
        const Package p = pacchetto(m);
        ASSERT_EQ(p.person_links.size(), 1u);
        ASSERT_EQ(p.person_links.at(0).history.size(), 2u);
        for (const PersonLinkRule& r : p.person_links.at(0).history.at(1).rules) EXPECT_NE(r.board.place, "PAP-343");
    }
    EXPECT_TRUE(legato(m, "PAP-343"));   // per la storia del legame
    const auto x = togli_scheda(m, "SP-000001", true);
    EXPECT_TRUE(contiene(x.uscita, "Tolti anche i suoi legami: 2 voci.")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-343"))) << x.uscita;
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-341", "PAP-343"}));
    EXPECT_TRUE(legato(x.m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Tigli"), "legati");
}

// Dopo una versione andata, gli altri comandi che riscrivono il file (orario-persona sulla scheda, cambia-persona su un'altra persona)
// lasciano l'elenco intero. Sabotaggio: stato_di che non porta l'elenco.
TEST(LuoghiSchedeUtente, UnAltroComandoLasciaLElenco) {
    const auto a = cambia_scheda(due_versioni(), "SP-000010", "2026-09-14", {"arrivo: L-CENTRO"});
    EXPECT_EQ(ricordati(a.m), (Lista{"PAP-343", "PP-01"}));
    // orario-persona (il comando che chiede il mandato): l'orario della ditta di SP-000010, dentro la finestra del centro Il Faro (accordi
    // del centro 09:00-09:00).
    Parametri o = le::par();
    o.scheda = "SP-000010";
    o.dal = g("2026-09-14");
    const auto b = le::passo(a.m, "orario-persona", o, {"lunedi: 09:00"});
    EXPECT_TRUE(contiene(b.uscita, "SP-000010")) << b.uscita;
    EXPECT_FALSE(contiene(b.uscita, "resta in luoghi.json")) << b.uscita;
    EXPECT_EQ(ricordati(b.m), (Lista{"PAP-343", "PP-01"}));
    EXPECT_TRUE(legato(b.m, "PAP-343"));
    EXPECT_TRUE(legato(b.m, "PP-01"));
    // E un comando sulle persone (cambia-persona su un'altra persona).
    Parametri p = le::par();
    p.persona = "PT-000002";
    const auto c = le::passo(b.m, "cambia-persona", p, {"nome: Verdi, Lia (inventato)"});
    EXPECT_FALSE(contiene(c.uscita, "resta in luoghi.json")) << c.uscita;
    EXPECT_EQ(ricordati(c.m), (Lista{"PAP-343", "PP-01"}));
    EXPECT_TRUE(legato(c.m, "PAP-343"));
    EXPECT_TRUE(legato(c.m, "PP-01"));
}

// Un luogo dell'elenco che torna in una versione presente resta nell'elenco; e quando quella versione se ne va, il luogo (gia' ricordato)
// compare di nuovo nell'uscita (D6 dell'arbitro). Sabotaggi: il codice tolto dall'elenco quando il luogo torna in una versione presente; i
// luoghi gia' ricordati non detti nell'uscita.
TEST(LuoghiSchedeUtente, UnLuogoRicordatoCheTorna) {
    const auto a = cambia_scheda(con_la_scheda(base(), "andata", "casa", "PAP-343"), "SP-000010", "2026-09-14", {"arrivo: L-CENTRO"});
    EXPECT_EQ(ricordati(a.m), Lista{"PAP-343"});
    const auto b = cambia_scheda(a.m, "SP-000010", "2027-02-01", {"arrivo: PAP-343"});
    EXPECT_FALSE(contiene(b.uscita, "resta in luoghi.json")) << b.uscita;
    EXPECT_EQ(ricordati(b.m), Lista{"PAP-343"});
    EXPECT_EQ(file_schede(b.m).at("luoghi_ricordati"), JsonDati({"PAP-343"}));
    const auto c = cambia_scheda(b.m, "SP-000010", "2027-02-01", {"arrivo: L-CENTRO"});
    EXPECT_TRUE(contiene(c.uscita, "Versioni tolte (cominciavano da quel giorno in poi): 3.")) << c.uscita;
    EXPECT_TRUE(contiene(c.uscita, riga_ricordato("PAP-343"))) << c.uscita;
    EXPECT_EQ(ricordati(c.m), Lista{"PAP-343"});
}

// Codici strani nell'elenco (un file scritto a mano): un luogo cancellato a mano da luoghi.json, un luogo pubblico (L-CENTRO) e un ricovero
// privato (PR-01) non legano niente e non danno problemi (D3 dell'arbitro, P4). Sabotaggi: un codice di un luogo cancellato che fa fallire
// la lettura o il controllo; un luogo pubblico o un ricovero dell'elenco legati.
TEST(LuoghiSchedeUtente, CodiciStraniNellElenco) {
    const PacchettoInMemoria con_nuovo = cambia(base(), "luoghi.json", [](JsonDati& d) {
        d.at("luoghi_privati").push_back({{"codice", "PAP-901"}, {"tipo", "porta_a_porta"}, {"via", "Via dei Faggi (inventata)"}});
    });
    const PacchettoInMemoria andata = cambia_scheda(con_la_scheda(con_nuovo, "andata", "casa", "PAP-901"), "SP-000010", "2026-09-14",
                                                    {"arrivo: L-CENTRO"}).m;
    EXPECT_EQ(ricordati(andata), Lista{"PAP-901"});
    EXPECT_TRUE(legato(andata, "PAP-901"));
    // PAP-901 cancellato a mano da luoghi.json; L-CENTRO e PR-01 scritti a mano nell'elenco.
    const PacchettoInMemoria senza = cambia(andata, "luoghi.json", [](JsonDati& d) {
        JsonDati& v = d.at("luoghi_privati");
        for (auto it = v.begin(); it != v.end();)
            it = it->at("codice") == "PAP-901" ? v.erase(it) : it + 1;
    });
    const PacchettoInMemoria strani = cambia(senza, "schede_persona.json", [](JsonDati& d) {
        d["luoghi_ricordati"] = {"L-CENTRO", "PAP-901", "PR-01"};
    });
    const Lettura l = le::lettura(strani);
    EXPECT_TRUE(l.forma_valida());
    EXPECT_EQ(l.pacchetto.remembered_places, (std::vector<Code>{"L-CENTRO", "PAP-901", "PR-01"}));
    for (const Problem& x : check_package(l.pacchetto)) {
        EXPECT_FALSE(contiene(x.where.pointer, "luoghi_ricordati")) << x.where.file << " " << x.where.pointer;
        for (const Param& q : x.params) EXPECT_NE(q.text, "PAP-901");
    }
    const Index idx(l.pacchetto);
    const LegameSensibile ls(&idx);
    EXPECT_FALSE(ls.casa("PAP-901"));
    EXPECT_FALSE(ls.casa("L-CENTRO"));
    EXPECT_FALSE(ls.casa("PR-01"));
    EXPECT_EQ(sezione_dell_indirizzo(strani, "Via dei Salici"), "personali");   // l'indirizzo del ricovero
    // Il prossimo comando che riscrive il file tiene l'elenco com'e' (in ordine), il codice cancellato compreso.
    Parametri p = le::par();
    p.persona = "PT-000002";
    EXPECT_EQ(ricordati(le::passo(strani, "cambia-persona", p, {"nome: Verdi, Lia (inventato)"}).m), (Lista{"L-CENTRO", "PAP-901", "PR-01"}));
}

// D4 dell'arbitro: kzero punto-persona --togli di un punto in un luogo ricordato (PAP-901, usato soltanto da una versione andata e dal punto):
// il luogo resta in luoghi.json (l'elenco e' un uso del luogo), legato; l'uscita lo dice, solo con il codice (testo: la riga; JSON:
// luogo.ricordato vero). Sabotaggi: luogo.ricordato sempre falso; la riga persa; l'elenco non contato tra gli usi del luogo (il luogo
// cancellato con il punto).
TEST(LuoghiSchedeUtente, PuntoToltoInUnLuogoRicordato) {
    const PacchettoInMemoria con_nuovo = cambia(base(), "luoghi.json", [](JsonDati& d) {
        d.at("luoghi_privati").push_back({{"codice", "PAP-901"}, {"tipo", "porta_a_porta"}, {"via", "Via dei Faggi (inventata)"}});
    });
    const PacchettoInMemoria andata = cambia_scheda(con_la_scheda(con_nuovo, "andata", "casa", "PAP-901"), "SP-000010", "2026-09-14",
                                                    {"arrivo: L-CENTRO"}).m;
    ASSERT_EQ(ricordati(andata), Lista{"PAP-901"});
    Parametri pp = le::par();
    pp.persona = "PT-000001";
    pp.dal = g("2026-09-14");
    pp.al = g("2027-06-12");
    const auto col_punto = le::passo(andata, "punto-persona", pp, {"verso: andata", "luogo: PAP-901", "giorni: giovedi"});
    ASSERT_TRUE(contiene(col_punto.uscita, "PU-000002")) << col_punto.uscita;
    Parametri togli = le::par("2026-10-06", "il punto non serve piu' (prova)");
    togli.punto = "PU-000002";
    togli.togli = true;
    const auto x = le::passo(col_punto.m, "punto-persona", togli);
    EXPECT_TRUE(contiene(x.uscita, "Il luogo privato PAP-901 resta in luoghi.json: lo usano altri dati, e resta legato")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "E' tra i luoghi ricordati delle schede utente: resta nascosto per sempre; si cancella solo a mano.")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "Via dei Faggi")) << x.uscita;
    const Package p = pacchetto(x.m);
    for (const PersonPoint& pt : p.person_points) EXPECT_NE(pt.code, "PU-000002");
    bool c_e = false;
    for (const Place& l : p.places) c_e = c_e || l.code == "PAP-901";
    EXPECT_TRUE(c_e);
    EXPECT_EQ(ricordati(x.m), Lista{"PAP-901"});
    EXPECT_TRUE(legato(x.m, "PAP-901"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Faggi"), "legati");
    togli.formato = Formato::Json;
    const JsonDati j = JsonDati::parse(le::passo(col_punto.m, "punto-persona", togli).uscita);
    EXPECT_EQ(j.at("luogo").at("codice"), "PAP-901");
    EXPECT_EQ(j.at("luogo").at("ricordato"), true);
    EXPECT_EQ(j.at("luogo").at("tolto"), false);
    EXPECT_EQ(j.at("luoghi_ricordati"), JsonDati::array());   // nessuna versione ne' legame tolti da questo comando
}

// Un file schede_persona versione 6 con l'elenco: la forma non torna (l'elenco e' della versione 7), il pacchetto non si legge. Senza
// l'elenco la versione 6 si legge ancora. Sabotaggio: il file della versione 6 letto con l'elenco.
TEST(LuoghiSchedeUtente, FileDellaVersione6ConLElenco) {
    const PacchettoInMemoria m = cambia_scheda(con_la_scheda(base(), "andata", "casa", "PAP-343"), "SP-000010", "2026-09-14", {"arrivo: L-CENTRO"}).m;
    const PacchettoInMemoria v6 = cambia(m, "schede_persona.json", [](JsonDati& d) { d["schema_versione"] = 6; });
    const Lettura l6 = kzero::api::leggi_pacchetto(v6);
    EXPECT_FALSE(l6.forma_valida());
    EXPECT_TRUE(std::any_of(l6.problemi.begin(), l6.problemi.end(), [](const auto& x) { return contiene(x.where.pointer, "luoghi_ricordati"); }));
    const PacchettoInMemoria senza = cambia(v6, "schede_persona.json", [](JsonDati& d) { d.erase("luoghi_ricordati"); });
    EXPECT_TRUE(kzero::api::leggi_pacchetto(senza).forma_valida());
}

namespace {
// La 1001 del file di prova (tests/esempi/k031-persone) con l'orario del lunedi' cambiato (08:45): un file DIVERSO da quello letto prima.
pe::Righe con_il_lunedi_cambiato() {
    pe::Righe r = pe::righe_k031();
    r.at(2).at(24) = "#36526.364583333336";   // riga della 1001, Lunedi' Arrivo
    return r;
}
// Il pacchetto delle prove della lettura (pe::letto(): SP-000001 e' la 1001, andata di "Rossi, Anna" al centro SC-CENTRO dal 2026-09-14,
// letta dal file), spento come la base, con la casa dei nonni PAP-901 (un luogo privato porta a porta, indirizzo inventato).
PacchettoInMemoria letto_con_i_nonni() {
    return cambia(spento(pe::letto()), "luoghi.json", [](JsonDati& d) {
        if (!d.contains("luoghi_privati")) d["luoghi_privati"] = JsonDati::array();
        d.at("luoghi_privati").push_back({{"codice", "PAP-901"}, {"tipo", "porta_a_porta"}, {"via", "Via dei Nonni (inventata)"}});
    });
}
}  // namespace

// D5 dell'arbitro: la versione dei nonni scritta a mano (cambia-scheda-persona dal 2026-10-05, arrivo PAP-901), poi il file del committente
// riletto, DIVERSO da quello letto prima (l'orario del lunedi'), con la presa in carico prima del Dal: la versione nuova del file vale dal Dal
// (2026-09-14) e toglie davvero la versione a mano (non accorciata, non tenuta) e quella del file di prima. PAP-901 resta legato per sempre;
// l'uscita della lettura (testo e JSON) dice la versione tolta e il luogo, solo con il codice. Sabotaggi: i luoghi delle versioni tolte dalla
// lettura non ricordati (merge_person_cards); calcola_lettura che non copia l'elenco.
TEST(LuoghiSchedeUtente, VersioneAndataConLaLettura) {
    const PacchettoInMemoria m = letto_con_i_nonni();
    Parametri pc = pe::par("telefonata della famiglia (prova)", "2026-10-01");
    pc.scheda = "SP-000001";
    pc.dal = g("2026-10-05");
    const auto a = pe::passo(m, "cambia-scheda-persona", pc, {"arrivo: PAP-901"});
    {
        const Package p = pacchetto(a.m);
        const PersonCard* c = scheda(p, "SP-000001");
        ASSERT_NE(c, nullptr);
        ASSERT_EQ(c->versions.size(), 2u);
        EXPECT_EQ(c->versions.at(1).origin, PersonVersionOrigin::Manual);
        EXPECT_EQ(c->versions.at(1).content.arrival.place, "PAP-901");
        EXPECT_TRUE(legato(a.m, "PAP-901"));   // per la versione presente
        EXPECT_TRUE(p.remembered_places.empty());
    }
    const auto x = pe::leggi(a.m, pe::file_k031(con_il_lunedi_cambiato()), "2026-09-13");
    EXPECT_TRUE(contiene(x.uscita, "versione nuova di SP-000001 versione 3, dal 2026-09-14 al 2027-06-30")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "Versioni tolte: 1, 2")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-901"))) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "Via dei Nonni")) << x.uscita;
    const Package p = pacchetto(x.m);
    const PersonCard* c = scheda(p, "SP-000001");
    ASSERT_NE(c, nullptr);
    ASSERT_EQ(c->versions.size(), 1u);   // la versione a mano e' tolta, non accorciata ne' tenuta
    EXPECT_EQ(c->versions.at(0).number, 3);
    EXPECT_EQ(c->versions.at(0).origin, PersonVersionOrigin::File);
    EXPECT_EQ(c->versions.at(0).removed, (std::vector<int>{1, 2}));
    EXPECT_NE(c->versions.at(0).content.arrival.place, "PAP-901");
    EXPECT_EQ(ricordati(x.m), Lista{"PAP-901"});
    EXPECT_TRUE(legato(x.m, "PAP-901"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Nonni"), "legati");
    // In JSON (lettura_schede_persona versione 2): luoghi_ricordati, solo il codice.
    const auto j = pe::leggi(a.m, pe::file_k031(con_il_lunedi_cambiato()), "2026-09-13", [](Parametri& q) { q.formato = Formato::Json; });
    const JsonDati jj = JsonDati::parse(j.uscita);
    EXPECT_EQ(jj.at("schema_versione"), 2);
    EXPECT_EQ(jj.at("luoghi_ricordati"), JsonDati({"PAP-901"}));
    EXPECT_FALSE(contiene(j.uscita, "Via dei Nonni"));
}

// --- K-041, punto 0: l'elenco gia' scritto e i comandi dopo (le prove che mancavano al K-040) ------------------------------------------

namespace {
// letto_con_i_nonni() con la casa degli zii PAP-902 (un altro luogo privato porta a porta, indirizzo inventato) e l'elenco gia' scritto:
// SP-000001 con la versione degli zii scritta a mano dal 2026-10-05 (arrivo PAP-902), poi sostituita dallo stesso giorno con quella dei nonni
// (arrivo PAP-901). PAP-902 e' nei luoghi ricordati (da cambia-scheda-persona), PAP-901 nella versione presente.
pe::Passo con_gli_zii_ricordati() {
    const PacchettoInMemoria m = cambia(letto_con_i_nonni(), "luoghi.json", [](JsonDati& d) {
        d.at("luoghi_privati").push_back({{"codice", "PAP-902"}, {"tipo", "porta_a_porta"}, {"via", "Via degli Zii (inventata)"}});
    });
    Parametri pc = pe::par("telefonata della famiglia (prova)", "2026-10-01");
    pc.scheda = "SP-000001";
    pc.dal = g("2026-10-05");
    const auto zii = pe::passo(m, "cambia-scheda-persona", pc, {"arrivo: PAP-902"});
    return pe::passo(zii.m, "cambia-scheda-persona", pc, {"arrivo: PAP-901"});
}
}  // namespace

// Punto 0a. Con l'elenco gia' scritto (PAP-902, ricordato da cambia-scheda-persona) la rilettura del file del committente (diverso, presa in
// carico prima del Dal) toglie la versione dei nonni (PAP-901): dopo la lettura l'elenco ha tutti e due i codici (in ordine di codice) e tutti e due i
// luoghi sono legati (l'indirizzo solo nella sezione dei legati della cassaforte: con i soli dati personali non si vede). Una lettura che non
// toglie niente (lo stesso file un'altra volta) lascia l'elenco intero. Sabotaggio: la lettura che salva solo i luoghi ricordati da lei
// (calcola_lettura con remembered_now al posto di remembered_places).
TEST(LuoghiSchedeUtente, LetturaConLElencoGiaScritto) {
    const pe::Passo a = con_gli_zii_ricordati();
    EXPECT_TRUE(contiene(a.uscita, riga_ricordato("PAP-902"))) << a.uscita;
    ASSERT_EQ(ricordati(a.m), Lista{"PAP-902"});
    EXPECT_TRUE(legato(a.m, "PAP-901"));   // la versione presente
    const auto x = pe::leggi(a.m, pe::file_k031(con_il_lunedi_cambiato()), "2026-09-13");
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-901"))) << x.uscita;
    const Package p = pacchetto(x.m);
    const PersonCard* c = scheda(p, "SP-000001");
    ASSERT_NE(c, nullptr);
    ASSERT_EQ(c->versions.size(), 1u);
    EXPECT_EQ(c->versions.at(0).origin, PersonVersionOrigin::File);
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-901", "PAP-902"}));
    EXPECT_EQ(file_schede(x.m).at("luoghi_ricordati"), JsonDati({"PAP-901", "PAP-902"}));
    EXPECT_TRUE(legato(x.m, "PAP-901"));
    EXPECT_TRUE(legato(x.m, "PAP-902"));
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via dei Nonni"), "legati");
    EXPECT_EQ(sezione_dell_indirizzo(x.m, "Via degli Zii"), "legati");
    // Lo stesso file un'altra volta: nessuna versione tolta, l'elenco resta com'e'.
    const auto y = pe::leggi(x.m, pe::file_k031(con_il_lunedi_cambiato()), "2026-09-13");
    EXPECT_FALSE(contiene(y.uscita, "Versioni tolte")) << y.uscita;
    EXPECT_FALSE(contiene(y.uscita, "resta in luoghi.json")) << y.uscita;
    EXPECT_EQ(ricordati(y.m), (Lista{"PAP-901", "PAP-902"}));
    EXPECT_EQ(file_schede(y.m).at("luoghi_ricordati"), JsonDati({"PAP-901", "PAP-902"}));
    EXPECT_TRUE(legato(y.m, "PAP-901"));
    EXPECT_TRUE(legato(y.m, "PAP-902"));
}

// Punto 0b. Con l'elenco gia' scritto le uscite dicono solo i luoghi ricordati da quel comando, non tutto l'elenco: togli-scheda-persona
// (scheda_persona, testo e JSON) con PAP-343 gia' nell'elenco toglie la versione con PP-01 e dice solo PP-01; la lettura del file
// (lettura_schede_persona, testo e JSON) con PAP-902 gia' nell'elenco toglie la versione dei nonni e dice solo PAP-901. L'elenco nel file ha
// tutti i codici. Sabotaggi: togli-scheda-persona con tutto l'elenco nell'uscita; il JSON della lettura con tutto l'elenco; il testo della
// lettura con tutto l'elenco.
TEST(LuoghiSchedeUtente, LeUsciteDiconoSoloILuoghiDelComando) {
    // togli-scheda-persona: PAP-343 ricordato (versione sostituita dallo stesso giorno), poi la versione con PP-01 dal 2027-02-01, tolta.
    const auto a = cambia_scheda(con_la_scheda(base(), "andata", "casa", "PAP-343"), "SP-000010", "2026-09-14", {"arrivo: L-CENTRO"});
    ASSERT_EQ(ricordati(a.m), Lista{"PAP-343"});
    const auto b = cambia_scheda(a.m, "SP-000010", "2027-02-01", {"arrivo: PP-01"});
    ASSERT_EQ(ricordati(b.m), Lista{"PAP-343"});
    const auto t = togli_scheda(b.m, "SP-000010", false);
    EXPECT_TRUE(contiene(t.uscita, riga_ricordato("PP-01"))) << t.uscita;
    EXPECT_FALSE(contiene(t.uscita, riga_ricordato("PAP-343"))) << t.uscita;
    EXPECT_EQ(ricordati(t.m), (Lista{"PAP-343", "PP-01"}));
    Parametri pj = le::par("2026-10-06", "scheda scritta per errore (prova)");
    pj.scheda = "SP-000010";
    pj.formato = Formato::Json;
    const JsonDati tj = JsonDati::parse(le::passo(b.m, "togli-scheda-persona", pj).uscita);
    EXPECT_EQ(tj.at("schema"), "scheda_persona");
    EXPECT_EQ(tj.at("luoghi_ricordati"), JsonDati({"PP-01"}));
    // La lettura del file: PAP-902 gia' nell'elenco, la lettura toglie la versione dei nonni (PAP-901).
    const pe::Passo z = con_gli_zii_ricordati();
    const auto x = pe::leggi(z.m, pe::file_k031(con_il_lunedi_cambiato()), "2026-09-13");
    EXPECT_TRUE(contiene(x.uscita, riga_ricordato("PAP-901"))) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, riga_ricordato("PAP-902"))) << x.uscita;
    EXPECT_EQ(ricordati(x.m), (Lista{"PAP-901", "PAP-902"}));
    const auto j = pe::leggi(z.m, pe::file_k031(con_il_lunedi_cambiato()), "2026-09-13", [](Parametri& q) { q.formato = Formato::Json; });
    const JsonDati jj = JsonDati::parse(j.uscita);
    EXPECT_EQ(jj.at("schema"), "lettura_schede_persona");
    EXPECT_EQ(jj.at("luoghi_ricordati"), JsonDati({"PAP-901"}));
    EXPECT_FALSE(contiene(j.uscita, "Via dei Nonni"));
    EXPECT_FALSE(contiene(j.uscita, "Via degli Zii"));
}

// --- Punto 3: ogni regola da sola (regola -> prova) ---------------------------------------------------------------------------------------
// Sulla stessa base (porta_a_porta_sensibile falso, nessun luogo sensibile) PAP-343 e' usato prima soltanto come fermata della scheda servizio
// 4000933: non e' legato. Ogni prova qui sotto lo fa legare da UNA regola sola e guarda la sezione della cassaforte del suo indirizzo. Le
// altre regole hanno la loro prova da sola: il legame A (Legami.LuogoPortaAPortaDelLegameLegato e LegameCancellato... prima del togli), la
// parte B che scende e che sale (Catena.CentroPrivatoDellaParteBLegato, Catena.LuogoPrivatoDoveSaleLaParteBLegato, con il lato della versione
// portato su L-CENTRO), la versione presente (ArrivoDellaVersioneLegato, PartenzaDellaVersioneLegata), la versione andata
// (VersioneAndataConCambia, ...), il legame cancellato con la scheda (LegameCancellatoConTutte, LegameCancellatoConLUltimaVersione).

// La casa di una persona delle schede utente (K-033), da sola: una persona nuova con la casa PAP-343 (nessuna scheda la usa come lato).
// Sabotaggio: le case delle persone non legate.
TEST(LuoghiSchedeUtente, SoloLaCasaDellaPersona) {
    EXPECT_FALSE(legato(base(), "PAP-343"));
    const PacchettoInMemoria m = le::casa(con_la_scheda(base(), "andata", "casa", "L-CENTRO"), "PT-000007", "PAP-343");
    const Package p = pacchetto(m);
    ASSERT_EQ(scheda(p, "SP-000010")->person, "PT-000007");
    EXPECT_TRUE(ricordati(m).empty());
    EXPECT_TRUE(legato(m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Tigli"), "legati");
}

// Il punto fuori casa di una persona (K-033), da solo (nessun legame ne' versione su PAP-343). Sabotaggio: i punti delle persone non legati.
TEST(LuoghiSchedeUtente, SoloIlPuntoDellaPersona) {
    Parametri pp = le::par();
    pp.persona = "PT-000001";
    pp.dal = g("2026-09-14");
    pp.al = g("2027-06-12");
    const PacchettoInMemoria m = le::passo(base(), "punto-persona", pp, {"verso: andata", "luogo: PAP-343", "giorni: giovedi"}).m;
    EXPECT_TRUE(pacchetto(m).person_links.empty());
    EXPECT_TRUE(ricordati(m).empty());
    EXPECT_TRUE(legato(m, "PAP-343"));
    EXPECT_EQ(sezione_dell_indirizzo(m, "Via dei Tigli"), "legati");
}
