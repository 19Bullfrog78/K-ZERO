// K-Zero - prove delle schede persona (K-031). Dati inventati: il pacchetto di prova di tests/persone_prove.hpp (il demo con i codici
// esterni del K-019, il contratto CT-PERSONE e il profilo PSP-CVA di tests/esempi/k031-persone, nella forma del file vero: due righe dei
// titoli, caselle unite, caselle vero/falso, testi vuoti, ore come data e ora del 01/01/2000). I comandi girano sul pacchetto in memoria
// (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "accesso.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "excel.hpp"
#include "persone_prove.hpp"
#include "schede_persona.hpp"

using namespace kzero;
using namespace kzero::api;
using namespace kzero::prove::persone;

namespace {

Day g(const char* t) { return *day_from_text(t); }
Minutes ore(const char* t) { return *minutes_from_text(t); }
Package pacchetto(const PacchettoInMemoria& m) { return lettura(m).pacchetto; }

// (const char*: con una std::string temporanea il compilatore teme un riferimento a un temporaneo)
const PersonCard& scheda(const Package& p, const char* codice) {
    for (const PersonCard& c : p.person_cards)
        if (c.code == codice) return c;
    throw std::logic_error(std::string("scheda persona che non c'e': ") + codice);
}
const TransportedPerson& persona(const Package& p, const char* codice) {
    for (const TransportedPerson& t : p.transported)
        if (t.code == codice) return t;
    throw std::logic_error(std::string("persona che non c'e': ") + codice);
}
const PersonCardContent& contenuto(const Package& p, const char* codice, int versione = 1) {
    for (const PersonCardVersion& v : scheda(p, codice).versions)
        if (v.number == versione) return v.content;
    throw std::logic_error("versione che non c'e'");
}
std::vector<std::string> numeri(const Package& p) {
    std::vector<std::string> out;
    for (const PersonCard& c : p.person_cards) out.push_back(c.code + "=" + c.number + "/" + c.person);
    return out;
}
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// Le colonne del file di prova (da 0): A Anno, B Numero, D Dal, G Att., H Acc. PAT, I Perpetuo, J Partenza, L Part. Via, Q Arrivo,
// X ... AK i giorni (Partenza e Arrivo), AM Noleggiatori. Le righe: 0 e 1 i titoli, 2 la 1001 ... 6 la 1005, 7 la riga dei testi vuoti.
// (Nelle prove sul programma i testi attesi non hanno il ";", che in CMake separa due testi.)
constexpr int kDal = 3, kAl = 4, kAtt = 6, kLunPartenza = 23, kLunArrivo = 24, kNoleggiatori = 38;
constexpr int r1001 = 2, r1002 = 3;
Righe con(Righe r, int riga, int colonna, const std::string& valore) {
    r.at(static_cast<std::size_t>(riga)).at(static_cast<std::size_t>(colonna)) = valore;
    return r;
}
const std::function<void(Parametri&)> la_1005 = [](Parametri& p) { p.validita_schede = "1005=presa-in-carico"; };

// I problemi del pacchetto di un controllo, con il messaggio (visibilita' piena).
std::vector<std::string> problemi(const PacchettoInMemoria& m, Check solo) {
    const Lettura l = lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto)))
        if (p.check == solo) out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
bool uno_con(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return contiene(y, x); });
}

Parametri su_scheda(const char* codice, const char* dal) {
    Parametri p = par("prova", "2026-09-12");
    p.scheda = codice;
    p.dal = day_from_text(dal);
    return p;
}

}  // namespace

// --- La lettura del file --------------------------------------------------------------------------------------------------------

// P8: il file nella forma vera (titoli su due righe, caselle unite in verticale e sopra i due orari di ogni giorno) si legge riga per
// riga: periodo, verso dai lati, casa con l'indirizzo, centro riconosciuto dal codice esterno, ore di riferimento come data e ora del
// 01/01/2000, caselle vero/falso; le Note mai; "forse la stessa" persona mai unita. Sabotaggi: le celle della zona unita senza il valore della
// prima (cella_vista come la cella sola); i titoli su due righe letti come una; le Note copiate; "forse la stessa" che unisce.
TEST(SchedePersona, IlFileVeroConLeCaselleUniteSiLegge) {
    const Package p = pacchetto(letto());
    ASSERT_EQ(p.person_cards.size(), 5u);
    EXPECT_EQ(p.transported.size(), 4u);   // la 1002 e' della persona della 1001 (--stessa-persona)
    const PersonCard& a = scheda(p, "SP-000001");
    EXPECT_EQ(a.number, "1001");
    EXPECT_EQ(a.year, 2026);
    EXPECT_EQ(a.person, "PT-000001");
    EXPECT_EQ(a.contract.code, "CT-PERSONE");
    ASSERT_EQ(a.versions.size(), 1u);
    EXPECT_EQ(a.versions[0].valid.from, g("2026-09-14"));
    EXPECT_EQ(a.versions[0].valid.to, g("2027-06-30"));
    const PersonCardContent& k = a.versions[0].content;
    EXPECT_EQ(k.direction, Direction::Outbound);
    EXPECT_EQ(k.departure.kind, PersonSideKind::Home);
    ASSERT_TRUE(k.departure.address);
    EXPECT_EQ(k.departure.address->street, "Via dei Tigli 4");
    EXPECT_EQ(k.departure.address->town, "Pradello");
    EXPECT_EQ(k.departure.address->valley, "Valle Alta");
    EXPECT_EQ(k.arrival.kind, PersonSideKind::Place);
    EXPECT_EQ(k.arrival.place, "L-CENTRO");
    EXPECT_EQ(k.arrival.match, PersonPlaceMatch::School);
    ASSERT_EQ(k.days.size(), 5u);
    for (const PersonDayTimes& d : k.days) {
        EXPECT_EQ(d.arrival, ore("09:00"));
        EXPECT_FALSE(d.departure);
    }
    EXPECT_EQ(k.renew, true);
    EXPECT_EQ(k.equipped, true);
    EXPECT_EQ(k.escort, false);
    EXPECT_FALSE(k.escort_by);   // "di chi" solo con l'accompagnatore
    ASSERT_EQ(k.companies.size(), 1u);
    EXPECT_EQ(k.companies[0].text, "Autoservizi Alfa");
    EXPECT_EQ(k.companies[0].company, std::optional<Code>("ALFA"));
    ASSERT_TRUE(k.kind);
    EXPECT_EQ(k.kind->kind, ServiceKind::Disability);
    // Il ritorno: la casa in arrivo, il centro in partenza, l'ora di riferimento e' la partenza.
    const PersonCardContent& r = contenuto(p, "SP-000002");
    EXPECT_EQ(r.direction, Direction::Return);
    EXPECT_EQ(r.departure.place, "L-CENTRO");
    EXPECT_EQ(r.arrival.kind, PersonSideKind::Home);
    EXPECT_EQ(r.reference(Weekday::Monday), ore("16:00"));
    EXPECT_EQ(scheda(p, "SP-000002").person, "PT-000001");
    // L'arrivo che non si riconosce resta il testo; quello riconosciuto per nome lo dice.
    EXPECT_EQ(contenuto(p, "SP-000003").arrival.kind, PersonSideKind::Text);
    EXPECT_EQ(contenuto(p, "SP-000003").arrival.text, "Laboratorio Arcobaleno");
    EXPECT_EQ(contenuto(p, "SP-000003").escort, true);
    EXPECT_EQ(contenuto(p, "SP-000003").escort_by, std::optional<EscortBy>(EscortBy::Client));   // dal profilo, non dal file
    EXPECT_EQ(contenuto(p, "SP-000004").departure.place, "F-VALFONDA-PIAZZA");
    EXPECT_EQ(contenuto(p, "SP-000004").departure.match, PersonPlaceMatch::Name);
    std::vector<Weekday> giorni;
    for (const PersonDayTimes& d : contenuto(p, "SP-000003").days) giorni.push_back(d.day);
    EXPECT_EQ(giorni, (std::vector<Weekday>{Weekday::Tuesday, Weekday::Thursday}));
    // La riga dei soli testi vuoti non e' una scheda.
    EXPECT_EQ(p.person_cards_last_number, 5);
    // "Bianchi, Lucca" (forse la stessa di "Bianchi, Luca") resta un'altra persona: mai unite da sole.
    EXPECT_EQ(scheda(p, "SP-000004").person, "PT-000003");
    // P3: le Note non si leggono mai (in nessun file del pacchetto).
    for (const auto& [f, t] : letto().file) EXPECT_EQ(t.find("Suonare"), std::string::npos) << f;
}

// P8: senza le caselle unite il foglio non ha i titoli del profilo sopra ogni colonna (il giorno manca sopra "Arrivo"): niente si legge.
// Sabotaggio: un titolo cercato solo sulla seconda riga.
TEST(SchedePersona, SenzaLeCaselleUniteIlFileNonSiLegge) {
    const std::string e = errore([] { leggi(base(), file_k031(righe_k031(), false), "2026-09-10", la_1005); });
    EXPECT_TRUE(contiene(e, "K-ERR-044")) << e;
}

// Non regressione: la lettura dell'elenco e delle schede dei giri (leggi_foglio) non vede le caselle unite; solo quella delle schede
// persona (leggi_foglio_con_unioni). Sabotaggio: leggi_foglio che legge anche <mergeCells>.
TEST(SchedePersona, LeAltreLettureNonVedonoLeCaselleUnite) {
    const std::string f = file_k031(righe_k031());
    const excel::Foglio senza = excel::leggi_foglio(f, "Sheet1");
    EXPECT_TRUE(senza.unioni.empty());
    EXPECT_EQ(excel::cella_vista(senza, 1, 25), nullptr);   // Y1: dentro la zona di "Lunedì"
    const excel::Foglio con = excel::leggi_foglio_con_unioni(f, "Sheet1");
    EXPECT_EQ(con.unioni.size(), unioni_k031().size());
    ASSERT_NE(excel::cella_vista(con, 1, 25), nullptr);
    EXPECT_EQ(excel::cella_vista(con, 1, 25)->testo, "Lunedì");
    ASSERT_NE(excel::cella_vista(con, 2, 1), nullptr);   // A2: dentro la zona di "Anno"
    EXPECT_EQ(excel::cella_vista(con, 2, 1)->testo, "Anno");
}

// P4: una cella vuota, anche un testo vuoto ("") o di soli spazi, e' "non scritto", mai "no". Sabotaggio: la cella vuota (o il testo vuoto)
// letta come falso.
TEST(SchedePersona, IlTestoVuotoNonEUnNo) {
    const Package p = pacchetto(letto());
    const PersonCardContent& k = contenuto(p, "SP-000005");
    EXPECT_FALSE(k.renew);
    EXPECT_FALSE(k.equipped);
    EXPECT_FALSE(k.escort);
    const Package q = pacchetto(leggi(base(), file_k031(con(righe_k031(), r1001, kAtt, "\"\"")), "2026-09-10", la_1005).m);
    EXPECT_FALSE(contenuto(q, "SP-000001").equipped);
    EXPECT_EQ(contenuto(q, "SP-000001").escort, false);   // ?0 resta falso
    // Un testo di soli spazi e' vuoto anche lui.
    const Package s = pacchetto(leggi(base(), file_k031(con(righe_k031(), r1001, kAtt, "   ")), "2026-09-10", la_1005).m);
    EXPECT_FALSE(contenuto(s, "SP-000001").equipped);
}

// D12: un'ora scritta come data e ora con una data diversa da quella finta del profilo ferma la riga (le altre vanno avanti).
// Sabotaggio: la data dell'ora non confrontata con la data finta.
TEST(SchedePersona, UnOraConUnAltraDataFermaLaRiga) {
    const Passo x = leggi(base(), file_k031(con(righe_k031(), r1001, kLunArrivo, "#36527.354166666664")), "2026-09-10", la_1005);
    EXPECT_TRUE(contiene(x.uscita, "K-CTR-205")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "data diversa dalla data finta")) << x.uscita;
    const Package p = pacchetto(x.m);
    EXPECT_EQ(p.person_cards.size(), 4u);
    for (const PersonCard& c : p.person_cards) EXPECT_NE(c.number, "1001");
}

// D12: senza la data finta nel profilo la data dentro un'ora si ignora (si prende l'ora). Sabotaggio: la data guardata anche senza la data
// finta.
TEST(SchedePersona, SenzaDataFintaLaDataDelleOreSiIgnora) {
    PacchettoInMemoria m = base();
    JsonDati pr = JsonDati::parse(m.file.at("profili_schede_persona.json"));
    pr.at("profili").at(0).erase("data_finta");
    m.file["profili_schede_persona.json"] = pr.dump(2);
    const Passo x = leggi(m, file_k031(con(righe_k031(), r1001, kLunArrivo, "#36527.354166666664")), "2026-09-10", la_1005);
    EXPECT_FALSE(contiene(x.uscita, "K-CTR-205")) << x.uscita;
    EXPECT_EQ(contenuto(pacchetto(x.m), "SP-000001").reference(Weekday::Monday), ore("08:30"));
}

// Lo stesso Numero con lo stesso anno su due righe: tutte e due si fermano (non si sa quale sia). Sabotaggio: la seconda riga vince.
TEST(SchedePersona, LoStessoNumeroDueVolteFermaLeDueRighe) {
    Righe r = righe_k031();
    r.insert(r.begin() + 3, r.at(r1001));
    const Passo x = leggi(base(), file_k031(r), "2026-09-10", la_1005);
    EXPECT_TRUE(contiene(x.uscita, "lo stesso Numero, con lo stesso anno, e' su piu' righe")) << x.uscita;
    for (const PersonCard& c : pacchetto(x.m).person_cards) EXPECT_NE(c.number, "1001");
}

// K-032, punto 0 (A11 dell'arbitro): una riga di andata con un'ora di partenza ma senza l'ora di arrivo di quel giorno (o di ritorno con
// l'arrivo ma senza la partenza) si ferma: manca l'ora di riferimento (K-CTR-205 variante 10); le altre righe vanno avanti. Un giorno senza
// nessuna ora e' solo un giorno senza viaggio. Sabotaggio: il giorno senza l'ora di riferimento tenuto (o saltato) invece di fermare la riga.
TEST(SchedePersona, SenzaLOraDiRiferimentoLaRigaSiFerma) {
    const std::string manca = "un giorno ha un'ora, ma non quella di riferimento";
    // L'andata (1001): il lunedi' con la partenza e senza l'arrivo.
    const Passo a = leggi(base(), file_k031(con(con(righe_k031(), r1001, kLunArrivo, "\"\""), r1001, kLunPartenza, "#36526.34375")), "2026-09-10", la_1005);
    EXPECT_TRUE(contiene(a.uscita, "Riga 3 del file (scheda 1001): " + manca)) << a.uscita;
    const Package pa = pacchetto(a.m);
    EXPECT_EQ(pa.person_cards.size(), 4u);
    for (const PersonCard& c : pa.person_cards) EXPECT_NE(c.number, "1001");
    // Il ritorno (1002): il lunedi' con l'arrivo e senza la partenza.
    const Passo r = leggi(base(), file_k031(con(con(righe_k031(), r1002, kLunPartenza, "\"\""), r1002, kLunArrivo, "#36526.6875")), "2026-09-10", la_1005);
    EXPECT_TRUE(contiene(r.uscita, "Riga 4 del file (scheda 1002): " + manca)) << r.uscita;
    const Package pr = pacchetto(r.m);
    EXPECT_EQ(pr.person_cards.size(), 4u);
    for (const PersonCard& c : pr.person_cards) EXPECT_NE(c.number, "1002");
    // Il lunedi' della 1001 senza nessuna ora: la riga si legge, senza il lunedi'.
    const Passo v = leggi(base(), file_k031(con(righe_k031(), r1001, kLunArrivo, "\"\"")), "2026-09-10", la_1005);
    EXPECT_FALSE(contiene(v.uscita, "K-CTR-205")) << v.uscita;
    EXPECT_FALSE(contenuto(pacchetto(v.m), "SP-000001").has_day(Weekday::Monday));
    EXPECT_TRUE(contenuto(pacchetto(v.m), "SP-000001").has_day(Weekday::Tuesday));
}

// K-032, punto 0 (A12 dell'arbitro): un periodo che esce dagli anni della scheda (prima del 1 gennaio del primo anno o dopo il 31 dicembre
// del secondo) ferma la riga (K-CTR-205 variante 6); al bordo si legge. Lo stesso per una scheda scritta a mano (K-ERR-065). Sabotaggio: il
// controllo del periodo sugli anni tolto (la riga, o la scheda a mano, entrano).
TEST(SchedePersona, IlPeriodoFuoriDagliAnniFermaLaRiga) {
    const std::string fuori = "il periodo esce dagli anni della scheda";
    // Il Dal il 2025-12-31 (prima del 2026) e l'Al il 2028-01-01 (dopo il 2027), su due righe diverse.
    Righe r = con(righe_k031(), r1001, kDal, "#46022");
    r = con(r, r1002, kAl, "#46753");
    const Passo x = leggi(base(), file_k031(r), "2026-09-10", la_1005);
    EXPECT_TRUE(contiene(x.uscita, "Riga 3 del file (scheda 1001): " + fuori)) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "Riga 4 del file (scheda 1002): " + fuori)) << x.uscita;
    const Package p = pacchetto(x.m);
    EXPECT_EQ(p.person_cards.size(), 3u);
    for (const PersonCard& c : p.person_cards) EXPECT_TRUE(c.number != "1001" && c.number != "1002") << c.number;
    // Al bordo (l'Al il 2027-12-31): si legge.
    const Passo b = leggi(base(), file_k031(con(righe_k031(), r1002, kAl, "#46752")), "2026-09-10", la_1005);
    EXPECT_FALSE(contiene(b.uscita, fuori)) << b.uscita;
    EXPECT_EQ(contenuto(pacchetto(b.m), "SP-000002").period.to, g("2027-12-31"));
    // A mano: anno 2026 (due anni: 2026 e 2027) e il Dal nel 2025.
    Parametri n = par("telefonata (prova)", "2026-09-25");
    n.contratto = "CT-PERSONE";
    const std::vector<std::string> righe = {"nome: Gialli, Paolo", "numero: 2001", "anno: 2026", "dal: 2025-12-31", "al: 2027-06-30",
                                            "partenza: casa", "arrivo: L-CENTRO", "lunedi: 09:00"};
    const std::string e = errore([&] { passo(letto(), "nuova-scheda-persona", n, righe); });
    EXPECT_TRUE(contiene(e, "K-ERR-065")) << e;
}

// D7: chi fa i viaggi, dalla regola del profilo: una ditta che e' la nostra = nostra; due ditte = da decidere; nessuna = la regola
// "senza_ditte" del profilo (da decidere); un'altra azienda del pacchetto = altra. Gli avvisi: i viaggi da decidere (K-CTR-207) e la scheda
// senza viaggi nostri (K-CTR-212). Sabotaggio: con due ditte vince la prima.
TEST(SchedePersona, ChiFaIViaggiDallaRegolaDelProfilo) {
    const PacchettoInMemoria m = letto();
    const Package p = pacchetto(m);
    EXPECT_EQ(contenuto(p, "SP-000001").who.who, TripWho::Ours);
    EXPECT_EQ(contenuto(p, "SP-000002").who.who, TripWho::Undecided);
    EXPECT_EQ(contenuto(p, "SP-000003").who.who, TripWho::Undecided);
    EXPECT_EQ(contenuto(p, "SP-000004").who.who, TripWho::Other);
    EXPECT_EQ(contenuto(p, "SP-000004").who.company, "BETA");
    const std::optional<PersonTripDay> t = person_trip(p, Index(p), scheda(p, "SP-000002"), g("2026-09-14"));
    ASSERT_TRUE(t);
    EXPECT_EQ(t->who.who, TripWho::Undecided);
    EXPECT_EQ(t->state, PersonTimeState::Provisional);
    EXPECT_FALSE(person_trip(p, Index(p), scheda(p, "SP-000002"), g("2026-09-13")));   // domenica: nessun viaggio
    const std::vector<std::string> dd = problemi(m, Check::PersonTripsUndecided);
    EXPECT_EQ(dd.size(), 2u);
    EXPECT_TRUE(uno_con(dd, "SP-000002")) << dd.size();
    EXPECT_TRUE(uno_con(dd, "SP-000003"));
    const std::vector<std::string> altri = problemi(m, Check::PersonCardNoOurs);
    ASSERT_EQ(altri.size(), 1u);
    EXPECT_TRUE(contiene(altri[0], "SP-000004"));
    // Una sola ditta scritta che non e' nella tabella: un'altra ditta, con il nome com'e'.
    const Package q = pacchetto(leggi(base(), file_k031(con(righe_k031(), r1001, kNoleggiatori, "Noleggi Gamma")), "2026-09-10", la_1005).m);
    EXPECT_EQ(contenuto(q, "SP-000001").who.who, TripWho::Other);
    EXPECT_EQ(contenuto(q, "SP-000001").who.other, "Noleggi Gamma");
}

// P15, D10: due persone nuove con lo stesso nome (la 1001 e la 1002) sono due persone con l'avviso "stessa persona?" (K-CTR-210), mai unite
// da sole; --stessa-persona le unisce tra due righe dello stesso file. Sabotaggio: --stessa-persona ignorato.
TEST(SchedePersona, StessaPersonaTraDueRigheDelloStessoFile) {
    const Passo senza = leggi(base(), file_k031(righe_k031()), "2026-09-10", la_1005);
    const Package a = pacchetto(senza.m);
    EXPECT_EQ(a.transported.size(), 5u);
    EXPECT_NE(scheda(a, "SP-000001").person, scheda(a, "SP-000002").person);
    EXPECT_TRUE(contiene(senza.uscita, "Avviso K-CTR-210: Le persone PT-000001 e PT-000002 hanno lo stesso nome")) << senza.uscita;
    EXPECT_TRUE(contiene(senza.uscita, "PT-000003 e PT-000004 hanno nomi molto simili")) << senza.uscita;

    const Passo con_una = leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) {
        p.validita_schede = "1005=presa-in-carico";
        p.stessa_persona = "1002=1001;1004=1003";
    });
    const Package b = pacchetto(con_una.m);
    EXPECT_EQ(b.transported.size(), 3u);
    EXPECT_EQ(scheda(b, "SP-000002").person, scheda(b, "SP-000001").person);
    EXPECT_EQ(scheda(b, "SP-000004").person, scheda(b, "SP-000003").person);
    EXPECT_FALSE(contiene(con_una.uscita, "K-CTR-210")) << con_una.uscita;
    // Il nome diverso (Lucca) resta quello della persona (Luca): un avviso, la persona non cambia da sola.
    EXPECT_EQ(persona(b, scheda(b, "SP-000004").person.c_str()).name, "Bianchi, Luca");
    EXPECT_TRUE(contiene(con_una.uscita, "K-CTR-215")) << con_una.uscita;

    // Una riga che non c'e', un giro: errori, niente letto.
    EXPECT_TRUE(contiene(errore([] {
                             leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) { p.stessa_persona = "1009=1001"; });
                         }),
                         "K-ERR-066"));
    EXPECT_TRUE(contiene(errore([] {
                             leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) { p.stessa_persona = "1001=1002;1002=1001"; });
                         }),
                         "K-ERR-066"));
    EXPECT_TRUE(contiene(errore([] {
                             leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) { p.stessa_persona = "1002"; });
                         }),
                         "K-ERR-014"));
}

// K-025 anche qui: il Dal prima della presa in carico vuole una scelta (la riga si ferma, le altre no); --validita-scheda per Numero; un
// Numero che non e' nel file e' un errore. Sabotaggio: senza scelta la scheda vale dal Dal.
TEST(SchedePersona, LaDataDaCuiValeLaScegliePersona) {
    const Passo senza = leggi(base(), file_k031(righe_k031()));
    EXPECT_TRUE(contiene(senza.uscita, "Riga 7 del file (scheda 1005): il Dal (2026-09-01) e' prima della presa in carico")) << senza.uscita;
    EXPECT_EQ(pacchetto(senza.m).person_cards.size(), 4u);

    const Package p = pacchetto(leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& x) { x.validita_schede = "1005=2026-09-21"; }).m);
    const PersonCard* c = nullptr;
    for (const PersonCard& x : p.person_cards)
        if (x.number == "1005") c = &x;
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->versions.at(0).valid.from, g("2026-09-21"));
    EXPECT_EQ(c->versions.at(0).mode, ChoiceMode::Date);
    EXPECT_EQ(c->versions.at(0).from, ChoiceFrom::Card);

    const Package q = pacchetto(leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& x) { x.validita = "attivazione"; }).m);
    for (const PersonCard& x : q.person_cards)
        if (x.number == "1005") {
            EXPECT_EQ(x.versions.at(0).valid.from, g("2026-09-01"));
        }

    EXPECT_TRUE(contiene(errore([] {
                             leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& x) { x.validita_schede = "1099=presa-in-carico"; });
                         }),
                         "K-ERR-056"));
}

// --- Le riletture -------------------------------------------------------------------------------------------------------------------

// Rileggere lo stesso file non cambia niente (le schede sono "uguali", senza bisogno di scelte); un file con meno righe non toglie le
// altre. Sabotaggio: il confronto delle schede che vede sempre una differenza (versioni nuove a ogni lettura).
TEST(SchedePersona, RileggereLoStessoFileNonCambiaNiente) {
    const PacchettoInMemoria m = letto();
    const Passo x = leggi(m, file_k031(righe_k031()), "2026-10-01");
    EXPECT_TRUE(contiene(x.uscita, "Nuove 0, versioni nuove 0, uguali 5")) << x.uscita;
    EXPECT_EQ(x.m.file.at("schede_persona.json"), m.file.at("schede_persona.json"));

    Righe poche = righe_k031();
    poche.erase(poche.begin() + 3, poche.end());   // solo i titoli e la 1001
    const Passo y = leggi(m, file_k031(poche), "2026-10-01");
    EXPECT_TRUE(contiene(y.uscita, "uguali 1")) << y.uscita;
    EXPECT_EQ(numeri(pacchetto(y.m)), numeri(pacchetto(m)));
    EXPECT_EQ(y.m.file.at("schede_persona.json"), m.file.at("schede_persona.json"));
}

// Il file cambiato: la stessa scheda (committente, Numero, anno) prende una versione nuova dalla data scelta; i giorni prima non cambiano.
// Sabotaggio: la versione nuova dal Dal del file (cambierebbe i giorni gia' passati).
TEST(SchedePersona, IlFileCambiatoFaUnaVersioneNuova) {
    const PacchettoInMemoria m = letto();
    const Righe r = con(righe_k031(), r1001, kLunArrivo, "#36526.364583333336");   // lunedi' 08:45
    // Senza scelta (il Dal e' prima della presa in carico): la riga si ferma.
    const Passo ferma = leggi(m, file_k031(r), "2026-10-01");
    EXPECT_TRUE(contiene(ferma.uscita, "(scheda 1001): il Dal (2026-09-14) e' prima della presa in carico")) << ferma.uscita;
    EXPECT_EQ(scheda(pacchetto(ferma.m), "SP-000001").versions.size(), 1u);

    const Package p = pacchetto(leggi(m, file_k031(r), "2026-10-01", [](Parametri& x) { x.validita = "2026-10-05"; }).m);
    const PersonCard& c = scheda(p, "SP-000001");
    ASSERT_EQ(c.versions.size(), 2u);
    EXPECT_EQ(c.versions[0].valid.to, g("2026-10-04"));
    EXPECT_EQ(c.versions[1].valid.from, g("2026-10-05"));
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-28"))->client_time, ore("09:00"));
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-10-05"))->client_time, ore("08:45"));
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-10-06"))->client_time, ore("09:00"));   // il martedi' non e' cambiato
    EXPECT_EQ(scheda(p, "SP-000002").versions.size(), 1u);
}

// P17: una lettura nuova con l'orario del committente cambiato non cancella mai la scelta della ditta; l'avviso K-CTR-209 v0 lo dice e
// l'orario del committente si mostra accanto. Sabotaggio: la versione nuova letta dal file che toglie le scelte sull'orario.
TEST(SchedePersona, UnaLetturaNuovaNonCancellaLeScelte) {
    const PacchettoInMemoria a = passo(letto(), "orario-persona", su_scheda("SP-000001", "2026-09-21"), {"lunedi: confermato"}).m;
    const Righe r = con(righe_k031(), r1001, kLunArrivo, "#36526.364583333336");   // lunedi' 08:45
    const PacchettoInMemoria b = leggi(a, file_k031(r), "2026-10-01", [](Parametri& x) { x.validita = "2026-10-05"; }).m;
    const Package p = pacchetto(b);
    const PersonCard& c = scheda(p, "SP-000001");
    ASSERT_EQ(c.versions.size(), 2u);
    ASSERT_EQ(c.times.size(), 1u);
    const std::optional<PersonTripDay> t = person_trip(p, Index(p), c, g("2026-10-05"));
    ASSERT_TRUE(t);
    EXPECT_EQ(t->state, PersonTimeState::Confirmed);
    EXPECT_EQ(t->client_time, ore("08:45"));
    EXPECT_EQ(t->company_time, ore("09:00"));
    EXPECT_TRUE(t->client_changed);
    EXPECT_TRUE(uno_con(problemi(b, Check::PersonClientChanged), "SP-000001"));
}

// --- I comandi a mano -------------------------------------------------------------------------------------------------------------

// Una scheda scritta a mano (con una persona nuova), cambiata da un giorno (la versione di prima finisce il giorno prima) e tolta (la
// versione di prima riprende la sua fine). Sabotaggio: la modifica a mano che non accorcia la versione di prima.
TEST(SchedePersona, SchedaScrittaAManoCambiataETolta) {
    Parametri n = par("telefonata (prova)", "2026-09-25");
    n.contratto = "CT-PERSONE";
    const Passo a = passo(letto(), "nuova-scheda-persona", n,
                          {"nome: Gialli, Paolo", "numero: 2001", "anno: 2026", "dal: 2026-10-01", "al: 2027-06-30", "partenza: casa",
                           "via: Via dei Pini 3", "citta: Pradello", "arrivo: L-CENTRO", "lunedi: 09:00", "mercoledi: 09:00", "fa: nostra",
                           "attrezzato: si", "accompagnatore: no", "tipo: disabili / disabili"});
    const Package p = pacchetto(a.m);
    const PersonCard& c = scheda(p, "SP-000006");
    EXPECT_EQ(c.person, "PT-000005");
    EXPECT_EQ(persona(p, "PT-000005").name, "Gialli, Paolo");
    EXPECT_TRUE(c.profile.code.empty());
    ASSERT_EQ(c.versions.size(), 1u);
    EXPECT_EQ(c.versions[0].origin, PersonVersionOrigin::Manual);
    EXPECT_EQ(c.versions[0].content.direction, Direction::Outbound);
    EXPECT_EQ(c.versions[0].content.equipped, true);
    EXPECT_EQ(c.versions[0].content.days.size(), 2u);
    // Lo stesso committente, Numero e anno: no.
    EXPECT_TRUE(contiene(errore([&] { passo(a.m, "nuova-scheda-persona", n, {"nome: Gialli, Paolo", "numero: 2001", "anno: 2026", "dal: 2026-10-01",
                                                                              "al: 2027-06-30", "partenza: casa", "arrivo: L-CENTRO", "lunedi: 09:00"}); }),
                         "K-ERR-065"));

    const Passo b = passo(a.m, "cambia-scheda-persona", su_scheda("SP-000006", "2026-11-02"), {"lunedi: no", "venerdi: 09:15"});
    const Package pb = pacchetto(b.m);
    const PersonCard& d = scheda(pb, "SP-000006");
    ASSERT_EQ(d.versions.size(), 2u);
    EXPECT_EQ(d.versions[0].valid.to, g("2026-11-01"));
    EXPECT_EQ(d.versions[1].valid.from, g("2026-11-02"));
    std::vector<Weekday> giorni;
    for (const PersonDayTimes& x : d.versions[1].content.days) giorni.push_back(x.day);
    EXPECT_EQ(giorni, (std::vector<Weekday>{Weekday::Wednesday, Weekday::Friday}));
    // Il nome non si cambia qui.
    EXPECT_TRUE(contiene(errore([&] { passo(b.m, "cambia-scheda-persona", su_scheda("SP-000006", "2026-11-09"), {"nome: Gialli, Piero"}); }), "K-ERR-065"));

    Parametri t = par("errore di battitura (prova)", "2026-11-03");
    t.scheda = "SP-000006";
    const Package pt = pacchetto(passo(b.m, "togli-scheda-persona", t).m);
    const PersonCard& e = scheda(pt, "SP-000006");
    ASSERT_EQ(e.versions.size(), 1u);
    EXPECT_EQ(e.versions[0].valid.to, g("2027-06-30"));
}

// L'orario della ditta e chi fa il viaggio, per giorno della settimana da un giorno; i giorni prima restano. Dal K-033 (punto 0) l'orario
// cambiato e' dentro la regola del centro in un giorno con l'orario (il ritorno del mercoledi', 15:45 nella regola 15:30-16:00): la prova non
// dipende piu' da un giorno senza l'orario del centro del demo. Sabotaggio: la scelta che vale anche prima del suo dal.
TEST(SchedePersona, OrarioEChiFaSceltiAMano) {
    const PacchettoInMemoria m = letto();
    const PacchettoInMemoria a = passo(m, "orario-persona", su_scheda("SP-000002", "2026-09-21"), {"lunedi: confermato", "mercoledi: 15:45"}).m;
    const Package p = pacchetto(a);
    const PersonCard& c = scheda(p, "SP-000002");
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-14"))->state, PersonTimeState::Provisional);
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-16"))->state, PersonTimeState::Provisional);   // il mercoledi' prima del dal
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-21"))->state, PersonTimeState::Confirmed);
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-22"))->state, PersonTimeState::Provisional);   // martedi': nessuna scelta
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-23"))->state, PersonTimeState::Changed);
    EXPECT_EQ(person_trip(p, Index(p), c, g("2026-09-23"))->company_time, ore("15:45"));
    // Un giorno senza viaggi, la nostra ditta scritta come "ditta": errori, niente cambia.
    EXPECT_TRUE(contiene(errore([&] { passo(m, "orario-persona", su_scheda("SP-000001", "2026-09-21"), {"sabato: confermato"}); }), "K-ERR-067"));
    EXPECT_TRUE(contiene(errore([&] { passo(m, "chi-fa-viaggio", su_scheda("SP-000002", "2026-09-21"), {"lunedi: ditta ALFA"}); }), "K-ERR-067"));

    const Package q = pacchetto(passo(m, "chi-fa-viaggio", su_scheda("SP-000002", "2026-09-21"), {"lunedi: nostra", "martedi: ditta BETA"}).m);
    const PersonCard& d = scheda(q, "SP-000002");
    EXPECT_EQ(person_trip(q, Index(q), d, g("2026-09-14"))->who.who, TripWho::Undecided);
    EXPECT_EQ(person_trip(q, Index(q), d, g("2026-09-21"))->who.who, TripWho::Ours);
    EXPECT_EQ(person_trip(q, Index(q), d, g("2026-09-22"))->who.who, TripWho::Other);
    EXPECT_EQ(person_trip(q, Index(q), d, g("2026-09-23"))->who.who, TripWho::Undecided);
}

// Le sospensioni (un luogo chiuso: tutte le sue schede) e le eccezioni alla consegna, solo nel loro periodo e con il documento.
// Sabotaggi: la sospensione che vale anche il giorno dopo l'al; la sospensione del centro che non tocca una scheda con il centro all'arrivo;
// l'eccezione che vale fuori dal suo periodo; l'eccezione senza documento accettata.
TEST(SchedePersona, SospensioniEConsegne) {
    Parametri s = par("chiusura del centro (prova)", "2026-12-01");
    s.luogo = "L-CENTRO";
    s.dal = day_from_text("2026-12-23");
    s.al = day_from_text("2027-01-06");
    const PacchettoInMemoria a = passo(letto(), "sospendi-schede-persona", s, {"motivo: chiusura"}).m;
    const Package p = pacchetto(a);
    EXPECT_NE(person_trip(p, Index(p), scheda(p, "SP-000001"), g("2026-12-23"))->suspension, nullptr);
    EXPECT_NE(person_trip(p, Index(p), scheda(p, "SP-000002"), g("2027-01-06"))->suspension, nullptr);
    EXPECT_EQ(person_trip(p, Index(p), scheda(p, "SP-000001"), g("2027-01-07"))->suspension, nullptr);
    EXPECT_EQ(person_trip(p, Index(p), scheda(p, "SP-000005"), g("2026-12-23"))->suspension, nullptr);   // un'altra scuola
    EXPECT_TRUE(contiene(errore([&] { passo(a, "sospendi-schede-persona", s, {"motivo: altro"}); }), "K-ERR-068"));   // si sovrappone

    Parametri c = par("modulo firmato (prova)", "2026-09-12");
    c.persona = "PT-000001";
    c.dal = day_from_text("2026-09-14");
    c.al = day_from_text("2026-12-22");
    const Package q = pacchetto(
        passo(a, "consegna-persona", c, {"verso: ritorno", "luogo: casa", "documento: modulo di prova", "autorizzata da: genitore di prova"}).m);
    const PersonCardVersion& ritorno = scheda(q, "SP-000002").versions.at(0);
    const PersonCardVersion& andata = scheda(q, "SP-000001").versions.at(0);
    EXPECT_NE(person_delivery_on(q, "PT-000001", ritorno, g("2026-12-22")), nullptr);
    EXPECT_EQ(person_delivery_on(q, "PT-000001", ritorno, g("2026-12-23")), nullptr);
    EXPECT_EQ(person_delivery_on(q, "PT-000001", andata, g("2026-12-22")), nullptr);
    // Senza documento, o senza chi l'ha autorizzata: no.
    EXPECT_TRUE(contiene(errore([&] { passo(a, "consegna-persona", c, {"verso: ritorno", "luogo: casa", "autorizzata da: genitore di prova"}); }),
                         "K-ERR-069"));
    EXPECT_TRUE(contiene(errore([&] { passo(a, "consegna-persona", c, {"verso: ritorno", "luogo: casa", "documento: modulo di prova"}); }),
                         "K-ERR-069"));
}

// K-033, punto 0 (un guasto del K-031): l'eccezione alla consegna vale solo nel luogo dove la persona scende quel giorno, cioe' l'arrivo della
// versione: all'andata il centro (un'eccezione con quel luogo), al ritorno la casa (un'eccezione "a casa"). Un'eccezione al centro scritta per
// il ritorno, o "a casa" per l'andata, non vale mai, e nell'elenco con --data la consegna resta "a un responsabile". Sabotaggio: l'eccezione
// confrontata senza il luogo (valeva su ogni viaggio del suo verso).
TEST(SchedePersona, LEccezioneValeSoloDoveLaPersonaScende) {
    const PacchettoInMemoria m = letto();
    Parametri c = par("modulo firmato (prova)", "2026-09-12");
    c.persona = "PT-000001";
    c.dal = day_from_text("2026-09-14");
    c.al = day_from_text("2026-12-22");
    const auto con = [&](const char* verso, const char* luogo) {
        return passo(m, "consegna-persona", c,
                     {std::string("verso: ") + verso, std::string("luogo: ") + luogo, "documento: modulo di prova", "autorizzata da: genitore di prova"})
            .m;
    };
    const Day mercoledi = g("2026-09-16");
    const auto vale = [&](const PacchettoInMemoria& x, const char* codice) {
        const Package p = pacchetto(x);
        const PersonCard& s = scheda(p, codice);
        const PersonCardVersion* v = person_version_on(s, mercoledi);
        if (!v) throw std::logic_error("nessuna versione quel giorno");
        return person_delivery_on(p, s.person, *v, mercoledi) != nullptr;
    };
    const auto consegna = [&](const PacchettoInMemoria& x, const char* codice) {
        Parametri p = par("", "2026-09-12");
        p.argomenti = {"(in memoria)"};
        p.scheda = codice;
        p.data = mercoledi;
        p.includi_dati_personali = true;
        p.includi_dati_particolari = true;
        accesso::LetturaPerComando lc;
        lc.lettura = lettura(x);
        lc.visibilita = Visibilita{true, true};
        return schede_persona_su(*trova_comando("schede-persona"), p, std::move(lc)).uscita;
    };
    // Al ritorno la persona scende a casa (SP-000002): vale "a casa", non il centro.
    const PacchettoInMemoria casa = con("ritorno", "casa"), centro_al_ritorno = con("ritorno", "L-CENTRO");
    EXPECT_TRUE(vale(casa, "SP-000002"));
    EXPECT_FALSE(vale(casa, "SP-000001"));   // un altro verso
    EXPECT_FALSE(vale(centro_al_ritorno, "SP-000002"));
    // All'andata la persona scende al centro (SP-000001): vale il centro, non "a casa".
    const PacchettoInMemoria centro = con("andata", "L-CENTRO"), casa_all_andata = con("andata", "casa");
    EXPECT_TRUE(vale(centro, "SP-000001"));
    EXPECT_FALSE(vale(casa_all_andata, "SP-000001"));
    EXPECT_FALSE(vale(con("andata", "L-MEDIE"), "SP-000001"));   // un altro luogo, dove la persona non scende
    // L'elenco con --data: l'eccezione solo sul viaggio dove vale.
    EXPECT_TRUE(contiene(consegna(centro, "SP-000001"), "consegna con l'eccezione scritta")) << consegna(centro, "SP-000001");
    EXPECT_TRUE(contiene(consegna(centro_al_ritorno, "SP-000002"), "consegna a un responsabile")) << consegna(centro_al_ritorno, "SP-000002");
    EXPECT_FALSE(contiene(consegna(centro_al_ritorno, "SP-000002"), "eccezione scritta")) << consegna(centro_al_ritorno, "SP-000002");
    EXPECT_TRUE(contiene(consegna(casa_all_andata, "SP-000001"), "consegna a un responsabile")) << consegna(casa_all_andata, "SP-000001");
    EXPECT_TRUE(contiene(consegna(casa, "SP-000002"), "consegna con l'eccezione scritta")) << consegna(casa, "SP-000002");
}

// Stessa persona solo quando una persona lo dice: unite (le schede passano, il codice resta) o diverse (l'avviso non torna). Sabotaggio:
// l'unione che non sposta le schede.
TEST(SchedePersona, StessaPersonaODiverseAMano) {
    const PacchettoInMemoria m = letto();
    EXPECT_EQ(problemi(m, Check::PersonMaybeSame).size(), 1u);   // PT-000002 e PT-000003 (Luca e Lucca)
    Parametri s = par("verificato con il committente (prova)", "2026-09-15");
    s.persona = "PT-000003";
    s.come = "PT-000002";
    const PacchettoInMemoria a = passo(m, "stessa-persona", s).m;
    const Package p = pacchetto(a);
    EXPECT_EQ(scheda(p, "SP-000004").person, "PT-000002");
    EXPECT_EQ(persona(p, "PT-000003").merged_into, std::optional<Code>("PT-000002"));
    EXPECT_TRUE(problemi(a, Check::PersonMaybeSame).empty());
    EXPECT_TRUE(contiene(errore([&] { passo(a, "stessa-persona", s); }), "K-ERR-066"));   // gia' unita

    s.no = true;
    const PacchettoInMemoria b = passo(m, "stessa-persona", s).m;
    EXPECT_TRUE(problemi(b, Check::PersonMaybeSame).empty());
    EXPECT_EQ(scheda(pacchetto(b), "SP-000004").person, "PT-000003");
}

// K-032, punto 0 (A09 dell'arbitro): una sospensione per persona scritta PRIMA di "stessa persona" vale anche sulle schede spostate dopo
// l'unione, in tutti e due i modi: sospesa la persona che resta (PT-000002: vale anche sulla SP-000004, che le arriva dall'unione) o quella
// unita (PT-000003: segue la sua persona, vale sulla SP-000004 spostata e sulla SP-000003). Solo nel periodo della sospensione. Sabotaggio: la
// sospensione per persona confrontata con la persona scritta sulla scheda, senza seguire l'unione (person_now).
TEST(SchedePersona, LaSospensionePerPersonaSegueLUnione) {
    const PacchettoInMemoria m = letto();
    const auto sospesa = [&](const char* chi) {
        Parametri s = par("ricovero (prova)", "2026-09-15");
        s.persona = chi;
        s.dal = day_from_text("2026-10-05");
        s.al = day_from_text("2026-10-16");
        return passo(m, "sospendi-schede-persona", s, {"motivo: assenza"}).m;
    };
    const auto unite = [&](const PacchettoInMemoria& x) {
        Parametri s = par("verificato con il committente (prova)", "2026-09-20");
        s.persona = "PT-000003";
        s.come = "PT-000002";
        return pacchetto(passo(x, "stessa-persona", s).m);
    };
    // 2026-10-06 martedi', 2026-10-08 giovedi': i giorni della SP-000003 (andata) e della SP-000004 (ritorno); 2026-10-20 dopo l'al.
    for (const char* chi : {"PT-000002", "PT-000003"}) {
        const Package p = unite(sospesa(chi));
        EXPECT_EQ(scheda(p, "SP-000004").person, "PT-000002") << chi;
        for (const char* sp : {"SP-000003", "SP-000004"}) {
            const std::optional<PersonTripDay> t = person_trip(p, Index(p), scheda(p, sp), g("2026-10-06"));
            ASSERT_TRUE(t) << chi << " " << sp;
            EXPECT_NE(t->suspension, nullptr) << chi << " " << sp;
            EXPECT_NE(person_trip(p, Index(p), scheda(p, sp), g("2026-10-08"))->suspension, nullptr) << chi << " " << sp;
            EXPECT_EQ(person_trip(p, Index(p), scheda(p, sp), g("2026-10-20"))->suspension, nullptr) << chi << " " << sp;
        }
        // Le schede di un'altra persona no.
        EXPECT_EQ(person_trip(p, Index(p), scheda(p, "SP-000001"), g("2026-10-06"))->suspension, nullptr) << chi;
    }
}

// --- La riservatezza --------------------------------------------------------------------------------------------------------------

// D3: i nomi e le case solo con i dati personali e particolari insieme; nei messaggi dei controlli mai un nome. Sabotaggio: i nomi visibili
// con i soli dati personali.
TEST(SchedePersona, NomiECaseSoloConTuttiEDueIPermessi) {
    const PacchettoInMemoria m = letto();
    Parametri p = par("", "2026-09-12");
    p.argomenti = {"(in memoria)"};
    const auto elenco = [&](bool personali, bool particolari) {
        accesso::LetturaPerComando lc;
        lc.lettura = lettura(m);
        lc.visibilita = Visibilita{personali, particolari};
        return schede_persona_su(*trova_comando("schede-persona"), p, std::move(lc)).uscita;
    };
    const std::string tutti = elenco(true, true);
    EXPECT_TRUE(contiene(tutti, "Rossi, Anna")) << tutti;
    EXPECT_TRUE(contiene(tutti, "Via dei Tigli 4")) << tutti;
    for (const std::string& t : {elenco(true, false), elenco(false, true), elenco(false, false)}) {
        EXPECT_FALSE(contiene(t, "Rossi")) << t;
        EXPECT_FALSE(contiene(t, "Tigli")) << t;
        EXPECT_FALSE(contiene(t, "Laboratorio Arcobaleno")) << t;
        EXPECT_TRUE(contiene(t, "SP-000001")) << t;
    }
    const Passo x = leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& q) {
        q.validita_schede = "1005=presa-in-carico";
        q.includi_dati_particolari = false;
    });
    EXPECT_FALSE(contiene(x.uscita, "Rossi")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "Bianchi")) << x.uscita;
    for (const std::string& t : problemi(m, Check::PersonMaybeSame)) EXPECT_FALSE(contiene(t, "Bianchi")) << t;
}

// --- Il profilo e il contratto ------------------------------------------------------------------------------------------------------

// Il profilo che non c'e', il contratto che non c'e' o di un altro committente. Sabotaggio: un contratto qualunque accettato senza
// controllare il committente del profilo.
TEST(SchedePersona, ProfiloEContrattoDevonoTornare) {
    EXPECT_TRUE(contiene(errore([] { leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) { p.profilo = "PSP-NESSUNO"; }); }),
                         "K-ERR-045"));
    EXPECT_TRUE(contiene(errore([] { leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) { p.contratto = "CT-NESSUNO"; }); }),
                         "K-ERR-052"));
    // Un contratto che c'e', ma di un altro committente (TPV): no.
    const std::string e = errore([] { leggi(base(), file_k031(righe_k031()), "2026-09-10", [](Parametri& p) { p.contratto = "CT-LIN"; }); });
    EXPECT_TRUE(contiene(e, "K-ERR-052")) << e;
    EXPECT_TRUE(contiene(e, "del committente TPV")) << e;
}
