// K-Zero - prove delle schede della ditta (K-029). Dati inventati: il pacchetto della dimostrazione del K-028 (tests/esempi/k028-posti, i punti,
// il limite 15 del servizio 4000911 e il limite 5 del suo 3o giro) con il comune inventato di tests/esempi/k029-ditta. I comandi che scrivono
// girano sul pacchetto in memoria (scheda_ditta_su, senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <functional>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "controlli_catalogo.hpp"
#include "esecutori.hpp"
#include "ditta_prove.hpp"
#include "schede_ditta.hpp"

using namespace kzero;
using namespace kzero::api;
using namespace kzero::prove;
using namespace kzero::prove::posti;
using namespace kzero::prove::ditta;

namespace {

Day g(const char* t) { return *day_from_text(t); }
const DateRange kSettimana{*day_from_text("2026-11-23"), *day_from_text("2026-11-27")};   // da lunedi' a venerdi'
// (const char*: con una std::string temporanea il compilatore teme un riferimento a un temporaneo)
const ServiceCard& scheda(const Package& p, const char* codice) {
    for (const ServiceCard& s : p.service_cards)
        if (s.code == codice) return s;
    throw std::logic_error(std::string("scheda che non c'e': ") + codice);
}
const CardVersion& versione(const Package& p, const char* codice, int numero) {
    for (const CardVersion& v : scheda(p, codice).versions)
        if (v.number == numero) return v;
    throw std::logic_error("versione che non c'e'");
}
// Le schede che contano quel giorno (codice e versione), dai conti delle schede.
bool conta(const Package& p, const char* codice, int numero, const char* giorno) {
    return CardCounting(p).counts(versione(p, codice, numero), g(giorno));
}
// Le versioni nel resoconto dei posti della settimana (codice, giorni).
std::vector<std::string> nei_posti(const Package& p, DateRange r = kSettimana) {
    std::vector<std::string> out;
    for (const SeatsVersion& v : compute_seats(p, Index(p), r).versions) {
        std::vector<Day> giorni;
        for (const SeatsGiro& sg : v.per_giro)
            for (const SeatsPeriod& pe : sg.periods) giorni.insert(giorni.end(), pe.days.begin(), pe.days.end());
        std::sort(giorni.begin(), giorni.end());
        giorni.erase(std::unique(giorni.begin(), giorni.end()), giorni.end());
        std::string t = v.card->code + " v" + std::to_string(v.version->number) + ":";
        for (Day d : giorni) t += " " + text_from_day(d).substr(8);
        out.push_back(t);
    }
    return out;
}
bool contiene(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return y.find(x) != std::string::npos; });
}
std::vector<std::string> messaggi(const Lettura& l, std::vector<Problem> v, Check solo) {
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(std::move(v)))
        if (p.check == solo) out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
std::vector<std::string> controlla(const PacchettoInMemoria& m, Check solo) {
    const Lettura l = punti::lettura(m);
    return messaggi(l, check_package(l.pacchetto), solo);
}

// Una versione nuova della 4000911/1 letta dopo (Lagobello 9 invece di 10, o il numero "lagobello"), che vale dal giorno "dal", come kzero
// leggi-schede (con le sospensioni dei conti rifatte). Il totale e chi scende alla 2a scuola seguono Lagobello.
PacchettoInMemoria con_la_versione_nuova(const PacchettoInMemoria& m, const char* presa, const char* dal, int lagobello = 9) {
    prove::schede::Fogli f = fogli_k028();
    for (auto& x : f.schede)
        if (x.at(0) == "4000911 / 1") x.at(13) = "#" + std::to_string(25 + lagobello);
    for (auto& x : f.fermate) {
        if (x.at(0) == "4000911 / 1" && x.at(1) == "07:22") x.at(4) = "#" + std::to_string(lagobello);
        if (x.at(0) == "4000911 / 1" && x.at(1) == "07:35") x.at(5) = "#" + std::to_string(6 + lagobello);
    }
    const Lettura l = punti::lettura(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{prove::schede::tabella(f.schede), prove::schede::tabella(f.fermate), prove::schede::tabella(f.date), {}},
                                   *pr, idx, false);
    DateChoices scelte;
    scelte.by_nr[card_nr_key("4000911 / 1", *pr)] = DateChoice{DateChoice::Kind::Date, g(dal)};
    const CardsMerge x = merge_cards(l.pacchetto, *pr, "CT-SCU", g(presa), "schede di dopo (prova)", scelte, r);
    const Lettura nuova = api::schede::con_conti(
        api::schede::con_documenti(l, api::schede::documenti_dopo(l, x.cards, l.pacchetto.removed_cards, x.added, x.removed, x.cuts, x.new_homes)));
    return da_lettura(nuova);
}

}  // namespace

// --- Gli stati e i conti ---------------------------------------------------------------------------------------------------------

// K-029 (P6): la copia nasce in bozza, con il codice SD-000001, il contenuto della proposta (il giro diviso e la fermata spostata) e da dove
// viene; il legame non si scrive mai da solo.
TEST(SchedeDitta, LaCopiaNasceInBozza) {
    const PacchettoInMemoria m = con_la_copia(base(), false);
    const Package p = punti::lettura(m).pacchetto;
    const ServiceCard& s = scheda(p, "SD-000001");
    EXPECT_TRUE(s.company());
    EXPECT_EQ(s.id, "SD-000001");
    EXPECT_EQ(s.client.code, "CVA");
    ASSERT_TRUE(s.copied);
    EXPECT_EQ(s.copied->card, "SCH-4000911-1");
    EXPECT_TRUE(s.links.empty());
    const CardVersion& v = versione(p, "SD-000001", 1);
    EXPECT_EQ(v.company->state(), CompanyCardState::Draft);
    std::vector<std::string> luoghi;
    for (const CardStop& f : v.card.stops) luoghi.push_back(f.place + "@" + text_from_minutes(f.time));
    EXPECT_EQ(luoghi, (std::vector<std::string>{"F-CASTELROVO@07:00", "F-PRADELLO@07:08", "L-PRIM@07:15", "F-LAGOBELLO@07:22", "L-PRIM@07:30",
                                                "F-MONTEBRINO@07:38", "L-PRIM@07:45", "F-PRADELLO@07:52", "L-PRIM@08:00"}));
    EXPECT_EQ(v.card.pupils, 35);
    EXPECT_EQ(card_giri(v.card, Index(p)).giri.size(), 4u);
}

// K-029 (P8): bozza e mandata non contano mai: la scheda del committente conta tutti i giorni, la scheda della ditta in nessuno (ne' nei
// conti ne' nei posti). Sabotaggi: bozza contata nei posti; mandata contata nei posti (il periodo della versione dato anche a una versione
// non accettata).
TEST(SchedeDitta, BozzaEMandataNonContano) {
    PacchettoInMemoria m = con_la_copia(base(), true);
    for (int passo_ = 0; passo_ < 2; ++passo_) {
        const Package p = punti::lettura(m).pacchetto;
        for (const char* d : {"2026-11-23", "2026-11-25", "2026-11-27"}) {
            EXPECT_FALSE(conta(p, "SD-000001", 1, d)) << d;
            EXPECT_TRUE(conta(p, "SCH-4000911-1", 1, d)) << d;
        }
        const std::vector<std::string> v = nei_posti(p);
        EXPECT_FALSE(contiene(v, "SD-000001")) << passo_;
        EXPECT_TRUE(contiene(v, "SCH-4000911-1 v1: 23 24 25 26 27")) << passo_;
        if (passo_ == 0) m = stato(m, "SD-000001", "mandata", "2026-11-21", std::nullopt, {"come: mail", "a chi: ufficio trasporti (prova)"});
    }
}

// K-029 (P8, P10): accettata e legata, dal giorno da cui vale (25/11) prende il posto della scheda del committente: prima del 25 conta la
// scheda del committente, dal 25 la scheda della ditta; mai tutte e due. Il calendario della scheda del committente ha la sospensione
// "Sostituita dalla scheda della ditta". Sabotaggi: accettata contata prima della data da cui vale; scheda legata e accettata che non toglie
// dai conti quella del committente.
TEST(SchedeDitta, AccettataLegataPrendeIlPostoDalGiornoDaCuiVale) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25", {"come: mail di risposta"});
    const Package p = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-23", "2026-11-24"}) {
        EXPECT_TRUE(conta(p, "SCH-4000911-1", 1, d)) << d;
        EXPECT_FALSE(conta(p, "SD-000001", 1, d)) << d;
    }
    for (const char* d : {"2026-11-25", "2026-11-26", "2026-11-27"}) {
        EXPECT_FALSE(conta(p, "SCH-4000911-1", 1, d)) << d;
        EXPECT_TRUE(conta(p, "SD-000001", 1, d)) << d;
    }
    const std::vector<std::string> v = nei_posti(p);
    EXPECT_TRUE(contiene(v, "SCH-4000911-1 v1: 23 24")) << v.front();
    EXPECT_TRUE(contiene(v, "SD-000001 v1: 25 26 27"));
    const JsonDati cal = JsonDati::parse(m.file.at("calendari.json"));
    bool sospensione = false;
    for (const JsonDati& c : cal.at("calendari"))
        if (c.at("codice") == "CAL-4000911-1" && c.contains("sospensioni"))
            for (const JsonDati& x : c.at("sospensioni"))
                sospensione = sospensione || (x.at("dal") == "2026-11-25" && x.at("motivo") == "Sostituita dalla scheda della ditta SD-000001");
    EXPECT_TRUE(sospensione);
    EXPECT_TRUE(controlla(m, Check::CardElementChanged).empty());
}

// K-029 (P6): respinta (e ritirata) non contano mai e sono finali per la versione: accettare una respinta e' un errore (K-ERR-062). Sabotaggio:
// respinta che resta nei conti.
TEST(SchedeDitta, RespintaERitirataMaiNeiConti) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "respinta", "2026-11-22", std::nullopt, {"come: mail"});
    const Package p = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-23", "2026-11-27"}) {
        EXPECT_FALSE(conta(p, "SD-000001", 1, d)) << d;
        EXPECT_TRUE(conta(p, "SCH-4000911-1", 1, d)) << d;
    }
    EXPECT_FALSE(contiene(nei_posti(p), "SD-000001"));
    const std::string e = errore([&] { stato(m, "SD-000001", "accettata", "2026-11-23", "2026-11-25"); });
    EXPECT_EQ(e.rfind("K-ERR-062", 0), 0u) << e;
    // Ritirata da bozza: lo stesso.
    PacchettoInMemoria r = stato(con_la_copia(base(), false), "SD-000001", "ritirata", "2026-11-21");
    EXPECT_FALSE(contiene(nei_posti(punti::lettura(r).pacchetto), "SD-000001"));
}

// K-029 (P8): un periodo scritto a mano in una versione in bozza ("dal" e "al" nel file) non la fa contare: e' un errore (K-CTR-202 v2) e i
// conti guardano anche lo stato. Sabotaggio: la regola dei conti senza lo stato.
TEST(SchedeDitta, PeriodoScrittoAManoInUnaBozzaNonConta) {
    PacchettoInMemoria m = con_la_copia(base(), true);
    JsonDati d = JsonDati::parse(m.file.at("schede_ditta.json"));
    d.at("schede").at(0).at("versioni").at(0)["dal"] = "2026-11-23";
    d.at("schede").at(0).at("versioni").at(0)["al"] = "2027-06-12";
    m.file["schede_ditta.json"] = d.dump(2);
    const Package p = punti::lettura(m).pacchetto;
    for (const char* x : {"2026-11-23", "2026-11-27"}) {
        EXPECT_FALSE(conta(p, "SD-000001", 1, x)) << x;
        EXPECT_TRUE(conta(p, "SCH-4000911-1", 1, x)) << x;
    }
    EXPECT_FALSE(contiene(nei_posti(p), "SD-000001"));
    EXPECT_TRUE(contiene(controlla(m, Check::CompanyCardsInvalid), "K-CTR-202 v2: Scheda della ditta SD-000001 (versione 1)"));
}

// K-029 (P6): la tabella dei passaggi; un passaggio impossibile scritto a mano nel file (respinta -> accettata) e' K-CTR-202 v0, mai corretto.
// Sabotaggio: respinta -> accettata accettato.
TEST(SchedeDitta, PassaggiDiStato) {
    using S = CompanyCardState;
    const std::vector<S> tutti = {S::Draft, S::Sent, S::Accepted, S::Rejected, S::Withdrawn};
    std::vector<std::string> ammessi;
    for (S a : tutti)
        for (S b : tutti)
            if (company_transition_allowed(a, b)) ammessi.push_back(std::to_string(static_cast<int>(a)) + ">" + std::to_string(static_cast<int>(b)));
    EXPECT_EQ(ammessi, (std::vector<std::string>{"0>1", "0>2", "0>4", "1>2", "1>3", "1>4"}));
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "respinta", "2026-11-22");
    JsonDati d = JsonDati::parse(m.file.at("schede_ditta.json"));
    d.at("schede").at(0).at("versioni").at(0).at("stati").push_back(
        {{"stato", "accettata"}, {"data", "2026-11-23"}, {"riferimento", "a mano"}, {"utente", "TITOLARE"}, {"vale_dal", "2026-11-25"}});
    m.file["schede_ditta.json"] = d.dump(2);
    EXPECT_TRUE(contiene(controlla(m, Check::CompanyCardsInvalid), "K-CTR-202 v0: Scheda della ditta SD-000001 (versione 1)"));
}

// K-029 (P3): la copia e' indipendente: copiarla e cambiarla non tocca mai la scheda del committente (il registro, gli elementi). Sabotaggio:
// copia che cambia anche l'originale del committente.
TEST(SchedeDitta, LaCopiaNonCambiaLOriginale) {
    const PacchettoInMemoria prima = base();
    PacchettoInMemoria m = con_la_copia(prima, true);
    Parametri p = par("ancora una modifica (prova)", "2026-11-21");
    p.scheda = "SD-000001";
    m = passo(m, "cambia-scheda-ditta", p, {"salgono: F-LAGOBELLO 9", "scendono: L-PRIM/2 9"}).m;
    for (const char* f : {"schede_servizi.json", "servizi.json", "corse.json", "calendari.json"}) EXPECT_EQ(m.file.at(f), prima.file.at(f)) << f;
    const Package q = punti::lettura(m).pacchetto;
    EXPECT_EQ(versione(q, "SCH-4000911-1", 1).card.stops.at(3).boarding, 10);
    EXPECT_EQ(versione(q, "SD-000001", 1).card.stops.at(3).boarding, 9);
}

// K-029 (P6): nessuno stato cambia da solo: ne' la lettura di una versione nuova del committente ne' la scelta "vale il committente" toccano gli
// stati della scheda della ditta. Sabotaggio: stato cambiato da solo.
TEST(SchedeDitta, NessunoStatoCambiaDaSolo) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-26");
    Parametri p = par("telefonata del consorzio (prova)", "2026-11-25");
    p.scheda = "SD-000001";
    p.committente = "SCH-4000911-1";
    p.dal = g("2026-11-26");
    m = passo(m, "quale-vale", p, {"vale: committente"}).m;
    const Package q = punti::lettura(m).pacchetto;
    const CompanyVersion& cv = *versione(q, "SD-000001", 1).company;
    std::vector<CompanyCardState> st;
    for (const CompanyCardStateEntry& e : cv.states) st.push_back(e.state);
    EXPECT_EQ(st, (std::vector<CompanyCardState>{CompanyCardState::Draft, CompanyCardState::Sent, CompanyCardState::Accepted}));
}

// K-029 (P10, P12): senza legame la scheda della ditta e' un giro in piu': contano tutte e due, e c'e' solo il suggerimento K-CTR-203 (mai un
// legame dalla copia, dallo stesso Nr o dagli stessi orari). Sullo stesso mezzo ognuna conta l'altra tra le altre schede. Sabotaggi: legame
// fatto da solo con lo stesso Nr (la copia); scheda senza legame che toglie dai conti quella del committente.
TEST(SchedeDitta, SenzaLegameUnGiroInPiu) {
    const PacchettoInMemoria m = stato(con_la_copia(base(), false), "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    const Package p = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-25", "2026-11-27"}) {
        EXPECT_TRUE(conta(p, "SCH-4000911-1", 1, d)) << d;
        EXPECT_TRUE(conta(p, "SD-000001", 1, d)) << d;
    }
    const std::vector<std::string> v = controlla(m, Check::CompanyCardMaybeLink);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_NE(v[0].find("K-CTR-203 v0: La scheda della ditta SD-000001 e' copiata dalla scheda del committente SCH-4000911-1"), std::string::npos) << v[0];
    // Lo stesso mezzo ALFA-17 negli stessi orari: a bordo da altre schede.
    const SeatsReport r = compute_seats(p, Index(p), DateRange{g("2026-11-25"), g("2026-11-25")}, "SCH-4000911-1");
    bool altra = false;
    for (const SeatsVersion& x : r.versions)
        for (const SeatsGiro& sg : x.per_giro)
            for (const SeatsPeriod& pe : sg.periods)
                for (const OtherOnBoard& o : pe.seats.others_from) altra = altra || o.card == "SD-000001";
    EXPECT_TRUE(altra);
}

// K-029 (P11): due schede legate negli stessi giorni, mai contate due volte e mai una scelta automatica: la versione 2 della scheda del
// committente, letta dopo, vale dal 26; fino alla scelta conta la scheda della ditta (gia' in vigore) e la versione 2 resta fuori, con
// K-CTR-201 v0. Sabotaggio: due schede legate contate tutte e due negli stessi giorni.
TEST(SchedeDitta, VersioneNuovaDelCommittenteDaDecidere) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-26");
    const Package p = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-26", "2026-11-27"}) {
        EXPECT_TRUE(conta(p, "SD-000001", 1, d)) << d;
        EXPECT_FALSE(conta(p, "SCH-4000911-1", 2, d)) << d;
    }
    const std::vector<std::string> v = controlla(m, Check::CompanyCardsToDecide);
    ASSERT_FALSE(v.empty());
    EXPECT_NE(v[0].find("K-CTR-201 v0: La scheda della ditta SD-000001 prende il posto della scheda del committente SCH-4000911-1, ma la "
                        "versione 2"),
              std::string::npos)
        << v[0];
    EXPECT_NE(v[0].find("conta SD-000001, gia' in vigore"), std::string::npos) << v[0];
    EXPECT_TRUE(controlla(m, Check::CardElementChanged).empty());
}

// K-029 (P11): la scelta "vale il committente" dal 26: dal 26 conta la versione 2 della scheda del committente e la scheda della ditta esce
// dai conti (i giorni prima non cambiano); l'avviso K-CTR-201 sparisce. Sabotaggio: scelta "quale vale" ignorata.
TEST(SchedeDitta, LaSceltaQualeValeSiRispetta) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-26");
    Parametri p = par("telefonata del consorzio (prova)", "2026-11-25");
    p.scheda = "SD-000001";
    p.committente = "SCH-4000911-1";
    p.dal = g("2026-11-26");
    m = passo(m, "quale-vale", p, {"vale: committente"}).m;
    const Package q = punti::lettura(m).pacchetto;
    EXPECT_TRUE(conta(q, "SD-000001", 1, "2026-11-25"));
    for (const char* d : {"2026-11-26", "2026-11-27"}) {
        EXPECT_FALSE(conta(q, "SD-000001", 1, d)) << d;
        EXPECT_TRUE(conta(q, "SCH-4000911-1", 2, d)) << d;
    }
    EXPECT_TRUE(controlla(m, Check::CompanyCardsToDecide).empty());
    EXPECT_TRUE(controlla(m, Check::CardElementChanged).empty());
    // Una scelta dove non c'e' niente da decidere: K-ERR-063.
    const std::string e = errore([&] { passo(m, "quale-vale", p, {"vale: ditta"}); });
    EXPECT_EQ(e.rfind("K-ERR-063", 0), 0u) << e;
}

// K-029 (P7): una scheda accettata cambia solo con una versione nuova: la versione 2 accettata dal 26 accorcia la 1 al 25; i giorni prima del
// 26 restano della versione 1. Sabotaggio: giorni prima della data cambiati da una versione nuova (la versione di prima non accorciata).
TEST(SchedeDitta, VersioneNuovaNonCambiaIGiorniPrima) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "accettata", "2026-11-20", "2026-11-23");
    Parametri p = par("modifica del 24/11 (prova)", "2026-11-24");
    p.scheda = "SD-000001";
    const Passo x = passo(m, "cambia-scheda-ditta", p, {"salgono: F-LAGOBELLO 9", "scendono: L-PRIM/2 9"});
    EXPECT_NE(x.uscita.find("versione 2: versione nuova, in bozza, copia della versione 1"), std::string::npos) << x.uscita;
    m = stato(x.m, "SD-000001", "accettata", "2026-11-24", "2026-11-26");
    const Package q = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-23", "2026-11-25"}) {
        EXPECT_TRUE(conta(q, "SD-000001", 1, d)) << d;
        EXPECT_FALSE(conta(q, "SD-000001", 2, d)) << d;
    }
    for (const char* d : {"2026-11-26", "2026-11-27"}) {
        EXPECT_FALSE(conta(q, "SD-000001", 1, d)) << d;
        EXPECT_TRUE(conta(q, "SD-000001", 2, d)) << d;
    }
    EXPECT_EQ(versione(q, "SD-000001", 1).valid.to, g("2026-11-25"));
    EXPECT_TRUE(controlla(m, Check::CardElementChanged).empty());
}

// --- Correzioni e risposte dell'arbitro ---------------------------------------------------------------------------------------

// Correzione 2: respinta e ritirata sono finali per la versione: dopo si apre una versione nuova della stessa scheda (stesso codice), copia
// dell'ultima o di --versione; D2: una mandata non si cambia (rifiuto con i due passi).
TEST(SchedeDitta, VersioneNuovaDopoRespinta) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    Parametri c = par("prova", "2026-11-22");
    c.scheda = "SD-000001";
    const std::string e = errore([&] { passo(m, "cambia-scheda-ditta", c, {"orario: F-CASTELROVO 07:01"}); });
    EXPECT_EQ(e.rfind("K-ERR-061", 0), 0u) << e;
    EXPECT_NE(e.find("--stato ritirata, poi kzero cambia-scheda-ditta"), std::string::npos) << e;
    m = stato(m, "SD-000001", "respinta", "2026-11-22");
    const Passo x = passo(m, "cambia-scheda-ditta", c);
    const Package p = punti::lettura(x.m).pacchetto;
    EXPECT_EQ(scheda(p, "SD-000001").versions.size(), 2u);
    const CardVersion& v2 = versione(p, "SD-000001", 2);
    EXPECT_EQ(v2.company->state(), CompanyCardState::Draft);
    EXPECT_EQ(v2.company->from_version, 1);
    EXPECT_EQ(v2.card.stops.size(), versione(p, "SD-000001", 1).card.stops.size());
}

// Correzione 1: una scheda della ditta senza mezzo e' ammessa anche accettata: i posti sono "non calcolabili" (K-CTR-192 v0), mai inventati. Il
// comune che non manda schede: una scheda da zero, accettata direttamente.
TEST(SchedeDitta, SenzaMezzoPostiNonCalcolabili) {
    Parametri p = par("delibera del comune (prova)", "2026-11-18");
    p.contratto = "CT-COMUNE";
    PacchettoInMemoria m = passo(base(), "nuova-scheda-ditta", p,
                                 {"verso: andata", "scuole: SC-INFANZIA", "periodo: 2026-11-23 2027-06-12", "cadenza: giorni_segnati",
                                  "giorni: lunedi, martedi, mercoledi, giovedi, venerdi", "calendario: CAL-INFANZIA", "mezzo: nessuno", "liberta: fissa",
                                  "tipo: scolastico / studenti", "fermata: 07:30 / F-PRADELLO / sale 4 / km vuoti 5,0",
                                  "fermata: 07:50 / SC-INFANZIA / scende 4 / km 6,5"})
                             .m;
    m = stato(m, "SD-000001", "accettata", "2026-11-18", "2026-11-23", {"come: documento firmato"});
    const Lettura l = punti::lettura(m);
    const SeatsReport r = compute_seats(l.pacchetto, Index(l.pacchetto), kSettimana, "SD-000001");
    ASSERT_EQ(r.versions.size(), 1u);
    EXPECT_EQ(r.versions[0].vehicle_state, SeatsVehicle::NotWritten);
    EXPECT_EQ(r.versions[0].per_giro.at(0).periods.at(0).seats.state, SeatsState::NotComputable);
    EXPECT_TRUE(contiene(messaggi(l, r.problems, Check::SeatsNotComputable), "K-CTR-192 v0: Scheda SD-000001"));
    EXPECT_EQ(scheda(l.pacchetto, "SD-000001").client.code, "COM-VF");
}

// K-029 (P13): i punti del K-027 valgono anche sulle schede della ditta accettate; sulla scheda del committente sostituita il punto non conta
// (K-CTR-184 v4, mai spostato). Sabotaggio: punti del K-027 non visti su una scheda della ditta.
TEST(SchedeDitta, PuntiSullaSchedaDellaDitta) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "accettata", "2026-11-20", "2026-11-25");
    m = punti::con_elenco(m, [](ClientList& l, const Package& p) {
        punti::punto(punti::utente(l, "AMBRA LUCA"), "AM", "2026-11-25", {punti::regola(p, "SD-000001", "F-PRADELLO", 2)});
    });
    const Lettura l = punti::lettura(m);
    const Code ambra = punti::utente(l.pacchetto, "AMBRA LUCA").code;
    const PointsComparison pc = compare_points(l.pacchetto, Index(l.pacchetto), kSettimana, "SD-000001");
    bool contata = false;
    for (const ComparedVersion& v : pc.versions)
        for (const ComparedPeriod& pe : v.periods)
            for (const ComparedPassage& q : pe.passages) contata = contata || std::count(q.boarding.begin(), q.boarding.end(), ambra);
    EXPECT_TRUE(contata);
    const PointsComparison tutto = compare_points(l.pacchetto, Index(l.pacchetto), kSettimana);
    EXPECT_TRUE(contiene(messaggi(l, tutto.problems, Check::PointsNotValid), "e' sostituita dalla scheda della ditta SD-000001"));
}

// K-029 (P13, D4): la proposta dei punti (K-027) vede le schede della ditta in conti il giorno --dal e non vede quella del committente che
// sostituiscono: dal 23/11 (la scheda della ditta non conta ancora) i candidati sono sulla scheda del committente, dal 25/11 (accettata e
// legata) sulla scheda della ditta. Una scheda non accettata non da' mai candidati. Sabotaggio: la proposta che guarda il registro senza i conti.
TEST(SchedeDitta, LaPropostaDeiPuntiVedeLaSchedaInConti) {
    PacchettoInMemoria m = con_la_copia(base(), true);
    m = punti::con_elenco(m, [](ClientList& l, const Package&) { punti::utente(l, "AMBRA LUCA").stop = Ref{"F-PRADELLO", {}}; });
    const auto schede = [](const PacchettoInMemoria& x, const char* dal) {
        const Lettura l = punti::lettura(x);
        const Index idx(l.pacchetto);
        const Code ambra = punti::utente(l.pacchetto, "AMBRA LUCA").code;
        std::set<std::string> out;
        for (const PointProposal& p : propose_points(l.pacchetto, idx, g(dal), ambra, "AM", true))
            for (const PointDayProposal& d : p.days)
                for (const PointCandidate& c : d.candidates) out.insert(c.card->code);
        return out;
    };
    EXPECT_EQ(schede(m, "2026-11-25"), (std::set<std::string>{"SCH-4000911-1"}));   // in bozza: mai candidata
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    EXPECT_EQ(schede(m, "2026-11-23"), (std::set<std::string>{"SCH-4000911-1"}));
    EXPECT_EQ(schede(m, "2026-11-25"), (std::set<std::string>{"SD-000001"}));
}

// K-029 (P14, D5): i limiti e le scelte del K-028 valgono anche sulle schede della ditta: il limite di un giro con il codice della scheda della
// ditta, la scelta "per ora salgono tutti"; il limite del servizio 4000911 attraverso il legame (l'uscita lo dice). Sabotaggio: limite o scelta
// del K-028 non vista su una scheda della ditta.
TEST(SchedeDitta, LimitiESceltePerLaSchedaDellaDitta) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "accettata", "2026-11-20", "2026-11-23");
    const Package p0 = punti::lettura(m).pacchetto;
    GiroRef r;
    r.card_id = "SD-000001";
    r.giro = 2;
    r.version = 1;
    r.giri = 4;
    const JsonDati limiti = JsonDati::parse(m.file.at("giri.json")).at("limiti");
    JsonDati l2 = limiti;
    l2.push_back(limite_giro(r, 8));
    m = con_giri(m, l2, JsonDati::array({scelta(r, "salgono_tutti")}));
    const Lettura l = punti::lettura(m);
    const SeatsReport x = compute_seats(l.pacchetto, Index(l.pacchetto), kSettimana, "SD-000001");
    ASSERT_EQ(x.versions.size(), 1u);
    const GiroSeats& g1 = x.versions[0].per_giro.at(0).periods.at(0).seats;
    const GiroSeats& g2 = x.versions[0].per_giro.at(1).periods.at(0).seats;
    ASSERT_TRUE(g1.limit);
    EXPECT_EQ(g1.limit->level, SeatLimitLevel::Service);
    EXPECT_TRUE(g1.limit_via_link);
    ASSERT_TRUE(g2.limit);
    EXPECT_EQ(g2.limit->level, SeatLimitLevel::Giro);
    EXPECT_EQ(g2.capacity, 8);
    EXPECT_EQ(g2.state, SeatsState::Decided);
    ASSERT_TRUE(g2.choice);
    (void)p0;
}

// K-029 (P15, D4): il riepilogo di una versione non accettata e legata mostra, con i dati personali, gli utenti con il punto nello stesso luogo
// sulla scheda del committente, "ora su ...: non spostato" (solo calcolato); senza --includi-dati-personali nessun nome. Accettare non sposta
// nessun punto. Sabotaggi: nomi nel riepilogo senza --includi-dati-personali; utenti spostati davvero.
TEST(SchedeDitta, RiepilogoConINomiSoloConIlParametro) {
    PacchettoInMemoria m = con_la_copia(base(), true);
    const auto riepilogo = [&](const PacchettoInMemoria& x, bool personali) {
        Parametri p;
        p.scheda = "SD-000001";
        p.dal = g("2026-11-23");
        p.al = g("2026-11-27");
        p.includi_dati_personali = personali;
        accesso::LetturaPerComando lc;
        lc.lettura = punti::lettura(x);
        lc.visibilita = Visibilita{personali, false};
        return riepilogo_scheda_su(*trova_comando("riepilogo-scheda"), p, lc).uscita;
    };
    const std::string con = riepilogo(m, true), senza = riepilogo(m, false);
    EXPECT_NE(con.find("AMBRA LUCA"), std::string::npos) << con;
    EXPECT_NE(con.find("(ora su SCH-4000911-1: non spostato)"), std::string::npos) << con;
    EXPECT_EQ(senza.find("AMBRA LUCA"), std::string::npos) << senza;
    EXPECT_NE(senza.find("Nomi non mostrati"), std::string::npos);
    EXPECT_NE(con.find("come se fosse accettata"), std::string::npos) << con;
    // Accettare non sposta nessun punto (l'uscita li elenca: il programma non li sposta).
    const std::string elenco_prima = m.file.at("elenco_utenti.json");
    Parametri p = par("decisione (prova)", "2026-11-24");
    p.scheda = "SD-000001";
    p.stato = "accettata";
    p.dal = g("2026-11-25");
    const Passo x = passo(m, "stato-scheda-ditta", p);
    EXPECT_EQ(x.m.file.at("elenco_utenti.json"), elenco_prima);
    EXPECT_NE(x.uscita.find("Il programma non li sposta"), std::string::npos) << x.uscita;
}

// K-029 (P3, P5): una scheda che non torna non si scrive (K-ERR-061): l'orario che torna indietro, un valore che manca da zero, una fermata
// indicata che non c'e'; le righe scritte male sono K-ERR-050.
TEST(SchedeDitta, SchedaCheNonTornaNonSiScrive) {
    const PacchettoInMemoria m = con_la_copia(base(), false);
    Parametri p = par("prova", "2026-11-21");
    p.scheda = "SD-000001";
    EXPECT_EQ(errore([&] { passo(m, "cambia-scheda-ditta", p, {"orario: F-CASTELROVO 07:20"}); }).rfind("K-ERR-061: Scheda della ditta non scritta: la "
                                                                                                    "scheda non torna: l'orario torna indietro", 0),
              0u);
    EXPECT_EQ(errore([&] { passo(m, "cambia-scheda-ditta", p, {"togli fermata: F-SORGENTA"}); }).rfind("K-ERR-061", 0), 0u);
    EXPECT_NE(errore([&] { passo(m, "cambia-scheda-ditta", p, {"togli fermata: L-PRIM"}); }).find("scrivere la volta"), std::string::npos);
    EXPECT_EQ(errore([&] { passo(m, "cambia-scheda-ditta", p, {"colore: rosso"}); }).rfind("K-ERR-050", 0), 0u);
    Parametri n = par("prova", "2026-11-21");
    n.contratto = "CT-COMUNE";
    EXPECT_NE(errore([&] { passo(base(), "nuova-scheda-ditta", n, {"verso: andata"}); }).find("da zero serve anche"), std::string::npos);
}

// K-046 (punto 0c): un orario oltre le 47:59 (il massimo del formato) e' una riga scritta male, non un errore interno (K-ERR-009): nelle righe
// delle fermate intere e aggiunte, e nella riga "orario". Sabotaggio, uno per punto: l'orario letto senza il limite.
TEST(SchedeDitta, OrarioOltreLe4759RigheIntere) {
    const PacchettoInMemoria m = con_la_copia(base(), false);
    Parametri p = par("prova", "2026-11-20");
    p.scheda = "SD-000001";
    const auto righe = [](const std::string& ora) { return std::vector<std::string>{"fermata: 07:00 / F-PRADELLO / sale 8", "fermata: " + ora + " / SC-PRIM / scende 8"}; };
    EXPECT_EQ(errore([&] { passo(m, "cambia-scheda-ditta", p, righe("47:59")); }), "");
    for (const char* ora : {"48:00", "99:59", "100:00"}) {
        const std::string e = errore([&] { passo(m, "cambia-scheda-ditta", p, righe(ora)); });
        EXPECT_EQ(e.rfind("K-ERR-050", 0), 0u) << ora << ": " << e;
        EXPECT_NE(e.find("riga 2"), std::string::npos) << e;
    }
    const std::string e = errore([&] { passo(m, "cambia-scheda-ditta", p, {"aggiungi fermata dopo L-PRIM/3: 48:00 / F-PRADELLO"}); });
    EXPECT_EQ(e.rfind("K-ERR-050", 0), 0u) << e;
}
TEST(SchedeDitta, OrarioOltreLe4759APezzi) {
    const PacchettoInMemoria m = con_la_copia(base(), false);
    Parametri p = par("prova", "2026-11-20");
    p.scheda = "SD-000001";
    EXPECT_EQ(errore([&] { passo(m, "cambia-scheda-ditta", p, {"orario: L-PRIM/4 47:59"}); }), "");
    for (const char* ora : {"48:00", "99:59"}) {
        const std::string e = errore([&] { passo(m, "cambia-scheda-ditta", p, {std::string("orario: L-PRIM/4 ") + ora}); });
        EXPECT_EQ(e.rfind("K-ERR-050", 0), 0u) << ora << ": " << e;
        EXPECT_NE(e.find("riga 1"), std::string::npos) << e;
    }
}

// K-029 (P2): una scheda del committente con l'ID uguale al codice di una scheda della ditta si ferma nella lettura (K-CTR-160 v51).
TEST(SchedeDitta, IdUgualeAlCodiceDiUnaSchedaDellaDitta) {
    const PacchettoInMemoria m = con_la_copia(base(), false);
    prove::schede::Fogli f = fogli_k028();
    f.schede.resize(2);
    f.schede[1][0] = "4000999 / 1";
    f.schede[1][1] = "SD-000001";
    std::vector<std::vector<std::string>> fermate{f.fermate.at(0)};
    for (const auto& x : f.fermate)
        if (x.at(0) == "4000911 / 1") {
            fermate.push_back(x);
            fermate.back().at(0) = "4000999 / 1";
        }
    f.fermate = fermate;
    const Lettura l = punti::lettura(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{prove::schede::tabella(f.schede), prove::schede::tabella(f.fermate), prove::schede::tabella(f.date), {}},
                                   *pr, idx, false);
    DateChoices scelte;
    scelte.file.kind = DateChoice::Kind::Activation;
    const CardsMerge x = merge_cards(l.pacchetto, *pr, "CT-SCU", g("2026-09-10"), "prova", scelte, r);
    ASSERT_EQ(x.outcomes.size(), 1u);
    EXPECT_EQ(x.outcomes[0].kind, CardOutcome::Kind::Stopped);
    EXPECT_EQ(x.outcomes[0].fault, CardFault::IdIsCompanyCode);
}

// --- Prove mancanti del K-029 (K-030) ------------------------------------------------------------------------------------------
// Sette punti in cui il programma era giusto ma nessuna prova se ne sarebbe accorta se si rompeva; ognuna dice il suo sabotaggio.

namespace {

// Lega una scheda della ditta a una scheda del committente (con --dal se la scheda della ditta e' gia' accettata).
PacchettoInMemoria legata(const PacchettoInMemoria& m, const char* ditta, const char* committente, std::optional<const char*> dal = std::nullopt) {
    Parametri q = par("legame (prova)", "2026-11-22");
    q.scheda = ditta;
    q.committente = committente;
    if (dal) q.dal = g(*dal);
    return passo(m, "lega-scheda-ditta", q).m;
}
// Una seconda copia della 4000911/1 (la stessa proposta): SD-000002.
PacchettoInMemoria con_la_seconda_copia(const PacchettoInMemoria& m) {
    Parametri p = par("seconda proposta (prova)", "2026-11-20");
    p.contratto = "CT-SCU";
    p.copia = "SCH-4000911-1";
    return passo(m, "nuova-scheda-ditta", p, kGiroDiviso).m;
}
PacchettoInMemoria con_la_scelta(const PacchettoInMemoria& m, const char* ditta, const char* dal, const char* vale) {
    Parametri p = par("telefonata del consorzio (prova)", "2026-11-25");
    p.scheda = ditta;
    p.committente = "SCH-4000911-1";
    p.dal = g(dal);
    return passo(m, "quale-vale", p, {std::string("vale: ") + vale}).m;
}
// Il riepilogo in testo di una scheda (con o senza i dati personali).
std::string riepilogo_di(const PacchettoInMemoria& m, const char* codice, bool personali, DateRange r = kSettimana) {
    Parametri p;
    p.scheda = codice;
    p.dal = r.from;
    p.al = r.to;
    p.includi_dati_personali = personali;
    accesso::LetturaPerComando lc;
    lc.lettura = punti::lettura(m);
    lc.visibilita = Visibilita{personali, false};
    return riepilogo_scheda_su(*trova_comando("riepilogo-scheda"), p, lc).uscita;
}
// Le righe delle fermate del riepilogo sotto cui c'e' quel nome (il numero della riga della fermata).
std::vector<int> fermate_con(const std::string& testo, const std::string& nome) {
    std::vector<int> out;
    std::istringstream in(testo);
    std::string riga;
    int fermata = 0;
    bool fermate = false;
    while (std::getline(in, riga)) {
        if (riga == "Fermate:") {
            fermate = true;
            continue;
        }
        if (!fermate) continue;
        if (riga.rfind("  ", 0) != 0) break;   // fine delle fermate
        if (riga.size() > 2 && std::isdigit(static_cast<unsigned char>(riga[2]))) fermata = std::stoi(riga.substr(2));
        else if (riga.find(nome) != std::string::npos) out.push_back(fermata);
    }
    return out;
}

}  // namespace

// Z2 (K-CTR-201 v1): la scheda del committente presa da due schede della ditta; per una sola (SD-000001) la scelta "vale il committente" dal 26:
// SD-000001 esce dai conti, ma la versione 2 della scheda del committente resta fuori perche' ne prende ancora il posto SD-000002; l'avviso
// K-CTR-201 v1 lo dice; in piu' K-CTR-201 v0 per SD-000002 (la sua scelta manca). Due avvisi, ognuno con il suo periodo (guasto trovato dal
// K-030: i due si alternavano e uscivano un giorno per volta). Sabotaggi: in CardCounting::conflicts la variante 1 mai aggiunta; un giorno unito
// solo all'ultimo avviso scritto.
TEST(SchedeDitta, SceltaCheNonBastaConDueSchedeDellaDitta) {
    PacchettoInMemoria m = con_la_seconda_copia(con_la_copia(base(), true));
    m = legata(m, "SD-000002", "SCH-4000911-1");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = stato(m, "SD-000002", "accettata", "2026-11-24", "2026-11-25");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-26");
    m = con_la_scelta(m, "SD-000001", "2026-11-26", "committente");
    const Package p = punti::lettura(m).pacchetto;
    EXPECT_TRUE(conta(p, "SD-000001", 1, "2026-11-25"));
    for (const char* d : {"2026-11-26", "2026-11-27"}) {
        EXPECT_FALSE(conta(p, "SD-000001", 1, d)) << d;
        EXPECT_TRUE(conta(p, "SD-000002", 1, d)) << d;
        EXPECT_FALSE(conta(p, "SCH-4000911-1", 2, d)) << d;
    }
    // Due avvisi, ognuno con il suo periodo (mai uno per giorno): v0 per SD-000002 (nessuna scelta conosce la versione 2), v1 per SD-000001.
    const std::vector<std::string> v = controlla(m, Check::CompanyCardsToDecide);
    ASSERT_EQ(v.size(), 2u) << ::testing::PrintToString(std::vector<std::string>(v.begin(), v.begin() + std::min<std::size_t>(v.size(), 4)));
    EXPECT_EQ(v[0].rfind("K-CTR-201 v0: La scheda della ditta SD-000002 prende il posto della scheda del committente SCH-4000911-1, ma la versione 2 "
                         "di SCH-4000911-1, che nessuna scelta conosceva (letta dopo), vale anche dal 2026-11-26 al 2027-06-12: conta SD-000002",
                         0),
              0u)
        << v[0];
    EXPECT_EQ(v[1].rfind("K-CTR-201 v1: Per la scheda della ditta SD-000001 e' stato scelto che valga la scheda del committente SCH-4000911-1, ma "
                         "dal 2026-11-26 al 2027-06-12 SCH-4000911-1 resta fuori dai conti: ne prende ancora il posto la scheda della ditta "
                         "SD-000002.",
                         0),
              0u)
        << v[1];
}

// Z4 (D5): una scheda della ditta legata a due schede del committente di servizi diversi (4000911 e 4000912, tutti e due con un limite) non
// eredita il limite di nessun servizio: il 1o giro senza limite (i posti del mezzo), il 2o con il limite del giro; mai "attraverso il legame"
// (il testo di kzero posti-liberi: la prova sul programma ditta_due_servizi_posti). Con il solo legame alla 4000911/1 il limite del servizio
// arriva attraverso il legame (il controllo della prova). Sabotaggio: in card_service_number_of tolto il controllo "servizi diversi".
TEST(SchedeDitta, DueServiziDiversiNessunLimiteAttraversoIlLegame) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "accettata", "2026-11-20", "2026-11-23");
    GiroRef r;
    r.card_id = "SD-000001";
    r.giro = 2;
    r.version = 1;
    r.giri = 4;
    JsonDati limiti = JsonDati::parse(m.file.at("giri.json")).at("limiti");
    limiti.push_back(limite_servizio("4000912", 12));
    limiti.push_back(limite_giro(r, 8));
    m = con_giri(m, limiti);
    // I primi due giri della scheda della ditta (la lettura resta viva: il limite punta nei suoi dati).
    {
        // Il controllo: un legame solo, il limite 15 del servizio 4000911 attraverso il legame.
        const Lettura l = punti::lettura(m);
        const SeatsReport s = compute_seats(l.pacchetto, Index(l.pacchetto), kSettimana, "SD-000001");
        ASSERT_EQ(s.versions.size(), 1u);
        const GiroSeats& g1 = s.versions[0].per_giro.at(0).periods.at(0).seats;
        ASSERT_TRUE(g1.limit);
        EXPECT_EQ(g1.limit->level, SeatLimitLevel::Service);
        EXPECT_EQ(g1.limit->seats, 15);
        EXPECT_TRUE(g1.limit_via_link);
    }
    m = legata(m, "SD-000001", "SCH-4000912-1", "2026-11-23");
    const Lettura l = punti::lettura(m);
    const Package& p = l.pacchetto;
    EXPECT_TRUE(card_service_number_of(p, scheda(p, "SD-000001"), versione(p, "SD-000001", 1), Index(p)).number.empty());
    const SeatsReport s = compute_seats(p, Index(p), kSettimana, "SD-000001");
    ASSERT_EQ(s.versions.size(), 1u);
    for (const SeatsGiro& sg : s.versions[0].per_giro)
        for (const SeatsPeriod& pe : sg.periods) {
            EXPECT_FALSE(pe.seats.limit_via_link);
            if (pe.seats.limit) {
                EXPECT_NE(pe.seats.limit->level, SeatLimitLevel::Service);
            }
        }
    const GiroSeats& g1 = s.versions[0].per_giro.at(0).periods.at(0).seats;
    const GiroSeats& g2 = s.versions[0].per_giro.at(1).periods.at(0).seats;
    EXPECT_FALSE(g1.limit) << "limite inatteso sul 1o giro";
    EXPECT_EQ(g1.capacity, 17);   // i posti del mezzo ALFA-17
    ASSERT_TRUE(g2.limit);
    EXPECT_EQ(g2.limit->level, SeatLimitLevel::Giro);
    EXPECT_EQ(g2.capacity, 8);
}

// Z5 (P11): dopo "vale: ditta" scritto (la scelta conosce la versione 2 della scheda del committente) l'avviso K-CTR-201 sparisce e conta la
// scheda della ditta; la versione 2 della scheda del committente resta fuori. Sabotaggio: CardCounting::known ignora la versione conosciuta
// dalla scelta (solo quella del legame).
TEST(SchedeDitta, ValeLaDittaTogliIlDaDecidere) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-26");
    ASSERT_FALSE(controlla(m, Check::CompanyCardsToDecide).empty());   // prima della scelta: da decidere
    m = con_la_scelta(m, "SD-000001", "2026-11-26", "ditta");
    const Package p = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-26", "2026-11-27"}) {
        EXPECT_TRUE(conta(p, "SD-000001", 1, d)) << d;
        EXPECT_FALSE(conta(p, "SCH-4000911-1", 2, d)) << d;
    }
    const std::vector<std::string> v = controlla(m, Check::CompanyCardsToDecide);
    EXPECT_TRUE(v.empty()) << ::testing::PrintToString(v);
    EXPECT_TRUE(controlla(m, Check::CardElementChanged).empty());
    const std::vector<std::string> np = nei_posti(p);
    EXPECT_TRUE(contiene(np, "SD-000001 v1: 25 26 27")) << ::testing::PrintToString(np);
    EXPECT_FALSE(contiene(np, "SCH-4000911-1 v2")) << ::testing::PrintToString(np);
}

// Z6 (P10): il legame tolto con --togli --dal 25 su una scheda accettata dal 23: il 23 e il 24 la scheda del committente e' ancora fuori dai
// conti (sostituita), dal 25 ci torna (e la scheda della ditta resta, come giro in piu'); la sospensione del calendario copre solo il 23 e il 24
// e i punti sulla scheda del committente sono "sostituita" solo in quei giorni. Sabotaggio: in CardCounting::replaced_by tolto
// legame->covers(d).
TEST(SchedeDitta, LegameToltoDalGiornoX) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "accettata", "2026-11-20", "2026-11-23");
    Parametri q = par("fine del legame (prova)", "2026-11-24");
    q.scheda = "SD-000001";
    q.committente = "SCH-4000911-1";
    q.togli = true;
    q.dal = g("2026-11-25");
    m = passo(m, "lega-scheda-ditta", q).m;
    const Lettura l = punti::lettura(m);
    const Package& p = l.pacchetto;
    for (const char* d : {"2026-11-23", "2026-11-24"}) EXPECT_FALSE(conta(p, "SCH-4000911-1", 1, d)) << d;
    for (const char* d : {"2026-11-25", "2026-11-26", "2026-11-27"}) EXPECT_TRUE(conta(p, "SCH-4000911-1", 1, d)) << d;
    for (const char* d : {"2026-11-23", "2026-11-27"}) EXPECT_TRUE(conta(p, "SD-000001", 1, d)) << d;
    const std::vector<std::string> np = nei_posti(p);
    EXPECT_TRUE(contiene(np, "SCH-4000911-1 v1: 25 26 27")) << ::testing::PrintToString(np);
    EXPECT_TRUE(contiene(np, "SD-000001 v1: 23 24 25 26 27")) << ::testing::PrintToString(np);
    // Il calendario della scheda del committente: la sospensione dei conti solo il 23 e il 24.
    std::vector<std::string> sospensioni;
    const JsonDati cal = JsonDati::parse(m.file.at("calendari.json"));
    for (const JsonDati& c : cal.at("calendari"))
        if (c.at("codice") == "CAL-4000911-1" && c.contains("sospensioni"))
            for (const JsonDati& x : c.at("sospensioni"))
                if (x.at("motivo").get<std::string>().rfind("Sostituita", 0) == 0)
                    sospensioni.push_back(x.at("dal").get<std::string>() + " " + x.at("al").get<std::string>());
    EXPECT_EQ(sospensioni, (std::vector<std::string>{"2026-11-23 2026-11-24"}));
    EXPECT_TRUE(controlla(m, Check::CardElementChanged).empty());
    // I punti sulla scheda del committente: sostituita solo il 23 e il 24.
    const std::vector<std::string> pv = messaggi(l, compare_points(p, Index(p), kSettimana).problems, Check::PointsNotValid);
    std::vector<std::string> sostituita;
    for (const std::string& x : pv)
        if (x.find("e' sostituita dalla scheda della ditta SD-000001") != std::string::npos) sostituita.push_back(x);
    ASSERT_FALSE(sostituita.empty());
    for (const std::string& x : sostituita) {
        EXPECT_EQ(x.find("2026-11-25"), std::string::npos) << x;
        EXPECT_EQ(x.find("2026-11-27"), std::string::npos) << x;
    }
}

// Z7 (D11): il legame con una scheda del committente dell'altro verso (la 4000915/1, ritorno, dello stesso committente e della stessa azienda) e'
// rifiutato (K-ERR-063) e niente si scrive; con una scheda dello stesso verso (4000912/1) il legame si scrive. Sabotaggio: tolto il controllo
// del verso in lega-scheda-ditta.
TEST(SchedeDitta, LegameDellAltroVersoRifiutato) {
    const PacchettoInMemoria m = con_la_copia(base(), false);
    Parametri q = par("legame (prova)", "2026-11-22");
    q.scheda = "SD-000001";
    q.committente = "SCH-4000915-1";
    std::optional<Passo> x;
    const std::string e = errore([&] { x = passo(m, "lega-scheda-ditta", q); });
    EXPECT_EQ(e.rfind("K-ERR-063", 0), 0u) << e;
    EXPECT_NE(e.find("e' dell'altro verso"), std::string::npos) << e;
    EXPECT_FALSE(x.has_value());   // niente scritto: nessun pacchetto nuovo
    EXPECT_TRUE(scheda(punti::lettura(m).pacchetto, "SD-000001").links.empty());
    // Lo stesso verso: il legame si scrive (la prova rifiuta per il verso, non per altro).
    q.committente = "SCH-4000912-1";
    const Package p = punti::lettura(passo(m, "lega-scheda-ditta", q).m).pacchetto;
    ASSERT_EQ(scheda(p, "SD-000001").links.size(), 1u);
}

// Z8 (D10): una scheda della ditta senza scuole non si scrive mai. Dal programma non ci si arriva: da zero senza "scuole:" e' un valore che manca
// (K-ERR-061, "da zero serve anche"), "scuole:" vuoto e' una riga scritta male (K-ERR-050) e il file ha "minItems": 1. Il controllo del nucleo
// (CompanyCardFault::NoSchools, che il programma traduce in K-ERR-061) si prova direttamente sulle righe. Sabotaggio: tolto il controllo
// NoSchools in company_card_prepare.
TEST(SchedeDitta, SchedaSenzaScuoleNonSiScrive) {
    Parametri n = par("delibera del comune (prova)", "2026-11-18");
    n.contratto = "CT-COMUNE";
    const std::vector<std::string> senza = {"verso: andata", "periodo: 2026-11-23 2027-06-12", "cadenza: giorni_segnati",
                                            "giorni: lunedi, martedi, mercoledi, giovedi, venerdi", "calendario: CAL-INFANZIA", "mezzo: nessuno",
                                            "liberta: fissa", "tipo: scolastico / studenti", "fermata: 07:30 / F-PRADELLO / sale 4 / km vuoti 5,0",
                                            "fermata: 07:50 / F-LAGOBELLO / scende 4 / km 6,5"};
    const std::string e1 = errore([&] { passo(base(), "nuova-scheda-ditta", n, senza); });
    EXPECT_EQ(e1.rfind("K-ERR-061", 0), 0u) << e1;
    EXPECT_NE(e1.find("da zero serve anche \"scuole: ...\""), std::string::npos) << e1;
    const PacchettoInMemoria m = con_la_copia(base(), false);
    Parametri c = par("prova", "2026-11-21");
    c.scheda = "SD-000001";
    const std::string e2 = errore([&] { passo(m, "cambia-scheda-ditta", c, {"scuole:"}); });
    EXPECT_EQ(e2.rfind("K-ERR-050", 0), 0u) << e2;
    // Il nucleo: le righe con le scuole vuote, sulla bozza (da zero e no), e la scheda preparata senza scuole.
    const Package p = punti::lettura(m).pacchetto;
    const Index idx(p);
    const CardVersion& v = versione(p, "SD-000001", 1);
    for (const bool da_zero : {false, true}) {
        CompanyCardLines in = parse_company_card_lines(da_zero ? senza : std::vector<std::string>{}, CompanyLinesMode::Card);
        ASSERT_EQ(in.fault, CompanyLinesFault::None);
        in.schools = std::vector<Code>{};
        Card k = da_zero ? Card{} : v.card;
        CompanyVersion cv = *v.company;
        std::string nome = "prova";
        const Card prima = k;
        const CompanyCardApply a = apply_company_card_lines(k, cv, nome, in, da_zero, "ALFA", idx);
        EXPECT_EQ(a.refusal, CompanyCardApply::Refusal::Content) << da_zero;
        EXPECT_EQ(a.fault.kind, CompanyCardFault::Kind::NoSchools) << da_zero;
        EXPECT_EQ(k.schools, prima.schools) << da_zero;   // niente cambia
        EXPECT_EQ(k.stops.size(), prima.stops.size()) << da_zero;
    }
    Card k = v.card;
    k.schools.clear();
    EXPECT_EQ(company_card_prepare(k, idx).kind, CompanyCardFault::Kind::NoSchools);
}

// Z9 (D4): il riepilogo di una versione non accettata e legata, con --includi-dati-personali: AMBRA LUCA (punto sulla 4000911/1 a Pradello, la
// 2a volta) sta sotto la SUA fermata, Pradello la 2a volta (riga 8), non sotto la prima fermata (Castelrovo) ne' sotto Pradello la 1a volta;
// LILLA NINO (Castelrovo e Pradello la 1a volta) sotto le righe 1 e 2, PERLA GINO (Castelrovo e Lagobello) sotto le righe 1 e 4. Sabotaggio:
// gli utenti messi sotto la prima fermata.
TEST(SchedeDitta, RiepilogoUtentiSottoLaLoroFermata) {
    const PacchettoInMemoria m = con_la_copia(base(), true);
    const std::string t = riepilogo_di(m, "SD-000001", true);
    EXPECT_NE(t.find("  1  07:00  "), std::string::npos) << t;
    EXPECT_NE(t.find("(F-CASTELROVO)"), std::string::npos) << t;
    EXPECT_EQ(fermate_con(t, "AMBRA LUCA,"), (std::vector<int>{8})) << t;
    EXPECT_NE(t.find("AMBRA LUCA, via dei Tigli 1, Pradello, Scuola primaria di Valfonda, tratta AM (ora su SCH-4000911-1: non spostato)"),
              std::string::npos)
        << t;
    EXPECT_EQ(fermate_con(t, "LILLA NINO,"), (std::vector<int>{1, 2})) << t;
    EXPECT_EQ(fermate_con(t, "PERLA GINO,"), (std::vector<int>{1, 4})) << t;
}

// --- Prove mancanti del K-030 (K-034, punto 0c) ----------------------------------------------------------------------------------
// L'unione dei giorni degli avvisi K-CTR-201 (CardCounting::conflicts): un giorno si unisce all'avviso con la stessa chiave (variante, scheda
// della ditta, scheda del committente, versione, altra scheda) il cui periodo finisce il giorno prima; la mappa tiene, per ogni chiave, l'avviso
// piu' recente. Il programma era giusto, ma nessuna prova se ne sarebbe accorta se si rompeva: ognuna dice il suo sabotaggio.

namespace {

// Il legame tolto da un giorno (la scheda della ditta e' accettata: --dal).
PacchettoInMemoria legame_tolto(const PacchettoInMemoria& m, const char* ditta, const char* dal) {
    Parametri q = par("fine del legame (prova)", "2026-11-22");
    q.scheda = ditta;
    q.committente = "SCH-4000911-1";
    q.togli = true;
    q.dal = g(dal);
    return passo(m, "lega-scheda-ditta", q).m;
}
// I periodi degli avvisi K-CTR-201 come li dice conflicts(): variante, scheda della ditta, versione del committente, dal e al.
std::vector<std::string> periodi_da_decidere(const PacchettoInMemoria& m) {
    const Package p = punti::lettura(m).pacchetto;
    std::vector<std::string> out;
    for (const CardConflict& c : CardCounting(p).conflicts())
        out.push_back("v" + std::to_string(c.variant) + " " + c.company->code + " versione " + std::to_string(c.client_version->number) + " " +
                      text_from_day(c.range.from) + " " + text_from_day(c.range.to));
    return out;
}

}  // namespace

// W1: due versioni nuove della scheda del committente, una dopo l'altra (la 2 dal 26, la 3 dal 30), che nessuna scelta conosceva: due avvisi
// K-CTR-201 v0, uno per versione, anche se i periodi sono attaccati; mai uno solo con la versione 2 fino alla fine. Sabotaggio: in
// CardCounting::conflicts la versione del committente tolta dalla chiave.
TEST(SchedeDitta, W1DueVersioniNuoveUnaDopoLAltraDueAvvisi) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "mandata", "2026-11-21");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-26");
    m = con_la_versione_nuova(m, "2026-11-27", "2026-11-30", 8);
    const Package p = punti::lettura(m).pacchetto;
    ASSERT_EQ(scheda(p, "SCH-4000911-1").versions.size(), 3u);
    EXPECT_EQ(versione(p, "SCH-4000911-1", 2).valid.to, g("2026-11-29"));
    EXPECT_EQ(periodi_da_decidere(m), (std::vector<std::string>{"v0 SD-000001 versione 2 2026-11-26 2026-11-29",
                                                                "v0 SD-000001 versione 3 2026-11-30 2027-06-12"}));
    const std::vector<std::string> v = controlla(m, Check::CompanyCardsToDecide);
    ASSERT_EQ(v.size(), 2u) << ::testing::PrintToString(v);
    EXPECT_NE(v[0].find("ma la versione 2 di SCH-4000911-1, che nessuna scelta conosceva (letta dopo), vale anche dal 2026-11-26 al 2026-11-29"),
              std::string::npos)
        << v[0];
    EXPECT_NE(v[1].find("ma la versione 3 di SCH-4000911-1, che nessuna scelta conosceva (letta dopo), vale anche dal 2026-11-30 al 2027-06-12"),
              std::string::npos)
        << v[1];
}

// W2: i giorni dell'avviso, un buco, poi tanti giorni di fila: il legame tolto dal 25 e scritto di nuovo dal 27 (quando la versione 2 non
// c'era ancora), poi la versione 2 dal 23: K-CTR-201 v0 il 23 e il 24, niente il 25 e il 26 (nessun legame), di nuovo dal 27. Due avvisi in
// tutto, mai tre o piu'. Sabotaggio: in CardCounting::conflicts la mappa dell'ultimo avviso non aggiornata quando nasce un avviso nuovo con una
// chiave gia' vista (ultimo.emplace al posto di ultimo[k] =).
TEST(SchedeDitta, W2UnBucoPoiGiorniDiFilaDueAvvisi) {
    PacchettoInMemoria m = stato(con_la_copia(base(), true), "SD-000001", "accettata", "2026-11-20", "2026-11-23");
    m = legame_tolto(m, "SD-000001", "2026-11-25");
    m = legata(m, "SD-000001", "SCH-4000911-1", "2026-11-27");
    m = con_la_versione_nuova(m, "2026-11-22", "2026-11-23");
    const Package p = punti::lettura(m).pacchetto;
    for (const char* d : {"2026-11-23", "2026-11-24", "2026-11-27", "2026-11-30"}) EXPECT_FALSE(conta(p, "SCH-4000911-1", 2, d)) << d;
    for (const char* d : {"2026-11-25", "2026-11-26"}) EXPECT_TRUE(conta(p, "SCH-4000911-1", 2, d)) << d;
    EXPECT_EQ(periodi_da_decidere(m), (std::vector<std::string>{"v0 SD-000001 versione 2 2026-11-23 2026-11-24",
                                                                "v0 SD-000001 versione 2 2026-11-27 2027-06-12"}));
    const std::vector<std::string> v = controlla(m, Check::CompanyCardsToDecide);
    ASSERT_EQ(v.size(), 2u) << ::testing::PrintToString(std::vector<std::string>(v.begin(), v.begin() + std::min<std::size_t>(v.size(), 4)));
    EXPECT_NE(v[0].find("vale anche dal 2026-11-23 al 2026-11-24: conta SD-000001"), std::string::npos) << v[0];
    EXPECT_NE(v[1].find("vale anche dal 2026-11-27 al 2027-06-12: conta SD-000001"), std::string::npos) << v[1];
}

// W3: due schede della ditta sulla stessa scheda del committente, con la stessa variante, in periodi attaccati: SD-000001 ne prende il posto
// fino al 26 (legame tolto dal 27), SD-000002 dal 27; la versione 2 dal 25, che nessuna scelta conosceva: K-CTR-201 v0 per SD-000001 il 25 e il
// 26 e per SD-000002 dal 27. Due avvisi, mai uno solo con SD-000001 fino alla fine. Sabotaggio: in CardCounting::conflicts la scheda della ditta
// tolta dalla chiave.
TEST(SchedeDitta, W3DueSchedeDellaDittaAttaccateDueAvvisi) {
    PacchettoInMemoria m = con_la_seconda_copia(con_la_copia(base(), true));
    m = legata(m, "SD-000002", "SCH-4000911-1");
    m = stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    m = stato(m, "SD-000002", "accettata", "2026-11-24", "2026-11-25");
    m = legame_tolto(m, "SD-000001", "2026-11-27");
    m = con_la_versione_nuova(m, "2026-11-24", "2026-11-25");
    EXPECT_EQ(periodi_da_decidere(m), (std::vector<std::string>{"v0 SD-000001 versione 2 2026-11-25 2026-11-26",
                                                                "v0 SD-000002 versione 2 2026-11-27 2027-06-12"}));
    const std::vector<std::string> v = controlla(m, Check::CompanyCardsToDecide);
    ASSERT_EQ(v.size(), 2u) << ::testing::PrintToString(v);
    EXPECT_EQ(v[0].rfind("K-CTR-201 v0: La scheda della ditta SD-000001 prende il posto della scheda del committente SCH-4000911-1", 0), 0u) << v[0];
    EXPECT_NE(v[0].find("vale anche dal 2026-11-25 al 2026-11-26: conta SD-000001"), std::string::npos) << v[0];
    EXPECT_EQ(v[1].rfind("K-CTR-201 v0: La scheda della ditta SD-000002 prende il posto della scheda del committente SCH-4000911-1", 0), 0u) << v[1];
    EXPECT_NE(v[1].find("vale anche dal 2026-11-27 al 2027-06-12: conta SD-000002"), std::string::npos) << v[1];
}
