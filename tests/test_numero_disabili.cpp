// K-Zero - prove del numero dei disabili della scheda servizio contro le schede utente legate (K-043, K-CTR-249): le due misure (TUTTE e INSIEME),
// i giorni che contano, le due varianti e un avviso per versione. Dati inventati: le schede di tests/esempi/k034-legami sopra il pacchetto del K-029
// (tests/ditta_prove.hpp), con la voce "Disabili:" scritta dove serve, e due schede persona d'andata dello stesso committente e della stessa azienda
// (CT-SCU): P = PT-000001 (SP-000001, casa PAP-342) e Q = PT-000002 (SP-000002, casa PAP-343), dal 14/09/2026 al 12/06/2027, il lunedi', il
// mercoledi' e il giovedi'. La scheda del confronto e' la 4000933/1 (PAP-342 07:15 -> PAP-343 07:30 -> Centro diurno Il Faro 08:05). I comandi
// girano sul pacchetto in memoria (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "legami_prove.hpp"
#include "numero_disabili.hpp"
#include "posti_prove.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;
namespace di = kzero::prove::ditta;

namespace {

bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}

const char* const kP = "regola: SCH-4000933-1 / PAP-342 -> L-CENTRO";
const char* const kQ = "regola: SCH-4000933-1 / PAP-343 -> L-CENTRO";
std::string con_giorni(const char* regola, const char* giorni) { return std::string(regola) + " / " + giorni; }

// I fogli delle schede del K-034 con la voce "Disabili:" della 4000933/1 ("#1", "#0"; vuoto: non scritta).
kzero::prove::schede::Fogli fogli(const std::string& disabili, const std::string& prefisso = "") {
    kzero::prove::schede::Fogli f = le::fogli_k034(prefisso);
    for (auto& x : f.schede)
        if (x.at(0) == "4000933 / 1" || x.at(0) == "4000933 / 2") x.at(22) = disabili;
    return f;
}
// Una scheda persona d'andata (CT-SCU salvo "contratto", "fa: nostra") dal "dal" al 12/06/2027, il lunedi', il mercoledi' e il giovedi'.
PacchettoInMemoria scheda_persona(const PacchettoInMemoria& m, const std::string& nome, const char* dal, const std::string& contratto = "CT-SCU") {
    Parametri p = le::par();
    p.contratto = contratto;
    return le::passo(m, "nuova-scheda-persona", p,
                     {"nome: " + nome, std::string("dal: ") + dal, "al: 2027-06-12", "verso: andata", "partenza: casa", "arrivo: L-CENTRO",
                      "fa: nostra", "lunedi: 08:05", "mercoledi: 08:05", "giovedi: 08:05"})
        .m;
}
// Il pacchetto: le schede (con le versioni 2 se "modifiche"), poi P e Q con le case (dal "dal" delle schede persona; nessuna: nessuna scheda
// persona).
PacchettoInMemoria base(const std::string& disabili, const char* dal = "2026-09-14", bool con_schede_persona = true,
                        const std::string& contratto = "CT-SCU") {
    PacchettoInMemoria m = kzero::prove::posti::con_tutte_le_schede(di::base(), fogli(disabili), "2026-09-10");
    if (!con_schede_persona) return m;
    m = scheda_persona(m, "Pari, Ugo (inventato)", dal, contratto);     // SP-000001, PT-000001 (P)
    m = scheda_persona(m, "Quarta, Eva (inventato)", dal, contratto);   // SP-000002, PT-000002 (Q)
    m = le::casa(m, "PT-000001", "PAP-342", dal);
    return le::casa(m, "PT-000002", "PAP-343", dal);
}
PacchettoInMemoria lega(const PacchettoInMemoria& m, const char* scheda, const char* dal, const std::string& regola) {
    return le::lega(m, scheda, dal, {regola});
}

// I conti della versione della 4000933 (o di un'altra scheda) nel nucleo: "TUTTE|INSIEME|dal", "-" senza conti.
std::string conti(const PacchettoInMemoria& m, const std::string& scheda = "SCH-4000933-1", int versione = 1) {
    const Lettura l = le::lettura(m);
    const Index idx(l.pacchetto);
    const PointsCalendar cal(l.pacchetto, idx);
    const DisabledCounts c = disabled_counts(l.pacchetto, idx, cal);
    for (const ServiceCard& s : l.pacchetto.service_cards)
        for (const CardVersion& v : s.versions)
            if (s.code == scheda && v.number == versione) {
                const auto it = c.find(&v);
                if (it == c.end()) return "-";
                return std::to_string(*it->second.all) + "|" + std::to_string(*it->second.together) + "|" +
                       (it->second.together_from ? text_from_day(*it->second.together_from) : std::string("-"));
            }
    return "scheda che non c'e'";
}

// K-CTR-249 di kzero controlla (nel nucleo), come "vN: messaggio".
std::vector<std::string> avvisi(const PacchettoInMemoria& m) {
    const Lettura l = le::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : check_package(l.pacchetto))
        if (p.check == Check::DisabledCountMismatch) out.push_back("v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}

}  // namespace

// Una persona legata e "Disabili: 1": i conti 1 e 1, nessun avviso. Sabotaggio: il confronto con N >= TUTTE (variante 0 anche qui).
TEST(NumeroDisabili, UnaPersonaLegataNessunAvviso) {
    const PacchettoInMemoria m = lega(base("#1"), "SP-000001", "2026-09-14", kP);
    EXPECT_EQ(conti(m), "1|1|2026-09-14");
    EXPECT_TRUE(avvisi(m).empty()) << tutti(avvisi(m));
}

// "Disabili: 1" e nessun legame: variante 0, con il numero e le persone (nessuna). Sabotaggi: varianti scambiate; il confronto senza conti.
TEST(NumeroDisabili, SenzaLegameVariante0) {
    const PacchettoInMemoria m = base("#1");
    EXPECT_EQ(conti(m), "0|0|-");
    const std::vector<std::string> a = avvisi(m);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_EQ(a[0],
              "v0: Scheda SCH-4000933-1 (versione 1): la scheda scrive 1 disabile a bordo, ma nelle schede utente K-Zero non trova nessuna persona "
              "legata a questa versione, in tutto il periodo: forse manca un legame o una scheda utente.");
}

// "Disabili: 0" con una persona legata: variante 1 dal primo giorno. Sabotaggio: lo 0 letto come "non scritto" (nessun avviso).
TEST(NumeroDisabili, ZeroConUnaPersonaVariante1) {
    const PacchettoInMemoria m = lega(base("#0"), "SP-000001", "2026-09-14", kP);
    const std::vector<std::string> a = avvisi(m);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_EQ(a[0],
              "v1: Scheda SCH-4000933-1 (versione 1): dal 2026-09-14 K-Zero trova 1 persona legata alla scheda nello stesso periodo, la scheda ne "
              "scrive 0: forse la scheda e' vecchia o un legame e' sbagliato.");
}

// La voce non scritta: i conti ci sono, nessun avviso. Sabotaggio: "non scritto" letto come 0 (variante 1).
TEST(NumeroDisabili, NonScrittoNessunAvviso) {
    const PacchettoInMemoria m = lega(base(""), "SP-000001", "2026-09-14", kP);
    EXPECT_EQ(conti(m), "1|1|2026-09-14");
    EXPECT_TRUE(avvisi(m).empty()) << tutti(avvisi(m));
}

// P il lunedi' e Q il giovedi': i periodi si sovrappongono, INSIEME = 2 dal primo giovedi'. Con "Disabili: 2" nessun avviso, con "Disabili: 1"
// la variante 1 dal 17/09. Sabotaggi: INSIEME contato giorno per giorno sui soli giorni legati (1: nessun avviso con 1); TUTTE contata giorno per
// giorno (1: variante 0 con 2).
TEST(NumeroDisabili, LunediEGiovedi) {
    const auto con = [&](const std::string& n) {
        return lega(lega(base(n), "SP-000001", "2026-09-14", con_giorni(kP, "lunedi")), "SP-000002", "2026-09-14", con_giorni(kQ, "giovedi"));
    };
    EXPECT_EQ(conti(con("#2")), "2|2|2026-09-17");
    EXPECT_TRUE(avvisi(con("#2")).empty()) << tutti(avvisi(con("#2")));
    const std::vector<std::string> a = avvisi(con("#1"));
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_TRUE(contiene(a[0], "v1: Scheda SCH-4000933-1 (versione 1): dal 2026-09-17 K-Zero trova 2 persone legate")) << a[0];
    EXPECT_TRUE(contiene(a[0], "la scheda ne scrive 1:")) << a[0];
}

// P fino a mercoledi' 16/09, Q dal giovedi' 17/09 (la stessa settimana): mai insieme, INSIEME = 1, nessun avviso con "Disabili: 1". Sabotaggio:
// INSIEME a settimane (2: variante 1).
TEST(NumeroDisabili, FinoAMercolediEDaGiovedi) {
    PacchettoInMemoria m = lega(base("#1"), "SP-000001", "2026-09-14", kP);
    m = lega(m, "SP-000001", "2026-09-17", "nessuno");
    m = lega(m, "SP-000002", "2026-09-17", kQ);
    EXPECT_EQ(conti(m), "2|1|2026-09-14");
    EXPECT_TRUE(avvisi(m).empty()) << tutti(avvisi(m));
}

// P fino a dicembre, Q da gennaio: INSIEME = 1, nessun avviso con "Disabili: 1". Sabotaggio: INSIEME uguale a TUTTE (2: variante 1).
TEST(NumeroDisabili, FinoADicembreEDaGennaio) {
    PacchettoInMemoria m = lega(base("#1"), "SP-000001", "2026-09-14", kP);
    m = lega(m, "SP-000001", "2027-01-07", "nessuno");
    m = lega(m, "SP-000002", "2027-01-07", kQ);
    EXPECT_EQ(conti(m), "2|1|2026-09-14");
    EXPECT_TRUE(avvisi(m).empty()) << tutti(avvisi(m));
}

// Le schede utente in vigore solo da gennaio e una versione della scheda da settembre al 6/1 con "Disabili: 1": nessun conto, nessun avviso (la
// versione 2, dal 7/1, ha i conti). Sabotaggio: contare anche i giorni senza una scheda utente in vigore (variante 0 sulla versione 1).
TEST(NumeroDisabili, SchedeUtenteSoloDaGennaio) {
    kzero::prove::schede::Fogli f = fogli("#1", "modifiche-");
    for (auto& x : f.schede)
        if (x.at(0) == "4000933 / 2") x.at(4) = "07/01/2027";
    PacchettoInMemoria m = base("#1", "2027-01-07");
    m = kzero::prove::posti::con_tutte_le_schede(m, f, "2026-11-12");
    EXPECT_EQ(conti(m, "SCH-4000933-1", 1), "-");
    EXPECT_EQ(conti(m, "SCH-4000933-1", 2), "0|0|-");
    const std::vector<std::string> a = avvisi(m);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_TRUE(contiene(a[0], "v0: Scheda SCH-4000933-1 (versione 2):")) << a[0];
}

// Nessuna scheda persona, o solo di un altro committente (CT-COMUNE) o di un'altra azienda (CT-ASILO): nessun conto e nessun avviso con
// "Disabili: 1". Sabotaggio: il confronto con qualunque scheda persona (variante 0).
TEST(NumeroDisabili, SenzaSchedeUtenteDelloStessoCommittenteEAzienda) {
    for (const PacchettoInMemoria& m : {base("#1", "2026-09-14", false), base("#1", "2026-09-14", true, "CT-COMUNE"),
                                        base("#1", "2026-09-14", true, "CT-ASILO")}) {
        EXPECT_EQ(conti(m), "-");
        EXPECT_TRUE(avvisi(m).empty()) << tutti(avvisi(m));
    }
}

// P e Q unite (stessa persona): una persona sola. Con "Disabili: 2" la variante 0 con 1 persona. Sabotaggio: contare le schede persona invece
// delle persone (2: nessun avviso).
TEST(NumeroDisabili, StessaPersonaUnaVolta) {
    PacchettoInMemoria m = lega(lega(base("#2"), "SP-000001", "2026-09-14", kP), "SP-000002", "2026-09-14", kQ);
    Parametri ps = le::par();
    ps.persona = "PT-000002";
    ps.come = "PT-000001";
    m = le::passo(m, "stessa-persona", ps).m;
    EXPECT_EQ(conti(m), "1|1|2026-09-14");
    const std::vector<std::string> a = avvisi(m);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_TRUE(contiene(a[0], "v0: Scheda SCH-4000933-1 (versione 1): la scheda scrive 2 disabili a bordo, ma nelle schede utente K-Zero trova "
                               "1 persona legata")) << a[0];
}

// Due versioni: un avviso per versione, con i conti di ognuna. P legata solo nella versione 1 ("Disabili: 2"), Q solo nella 2 ("Disabili: 1"):
// la versione 1 ha la variante 0 (1 persona), la 2 nessun avviso. Sabotaggi: il conto per scheda invece che per versione (2 persone: nessun
// avviso sulla 1); due avvisi per una versione.
TEST(NumeroDisabili, UnAvvisoPerVersione) {
    kzero::prove::schede::Fogli f1 = fogli("#2");
    kzero::prove::schede::Fogli f2 = fogli("#1");
    // La versione 2: la stessa scheda, l'arrivo al centro alle 08:06, dal 7/1.
    kzero::prove::schede::Fogli f{{}, {}, f2.date, {}};
    for (auto x : f2.schede)
        if (x.at(0) == "Nr" || x.at(0) == "4000933 / 1") {
            if (x.at(0) != "Nr") {
                x.at(0) = "4000933 / 2";
                x.at(4) = "07/01/2027";
                x.at(21) = "Modifica";
            }
            f.schede.push_back(x);
        }
    for (auto x : f2.fermate)
        if (x.at(0) == "Nr" || x.at(0) == "4000933 / 1") {
            if (x.at(0) != "Nr") {
                x.at(0) = "4000933 / 2";
                if (x.at(1) == "08:05") x.at(1) = "08:06";
            }
            f.fermate.push_back(x);
        }
    PacchettoInMemoria m = kzero::prove::posti::con_tutte_le_schede(di::base(), f1, "2026-09-10");
    m = kzero::prove::posti::con_tutte_le_schede(m, f, "2026-11-12");
    m = scheda_persona(m, "Pari, Ugo (inventato)", "2026-09-14");
    m = scheda_persona(m, "Quarta, Eva (inventato)", "2026-09-14");
    m = le::casa(le::casa(m, "PT-000001", "PAP-342"), "PT-000002", "PAP-343");
    m = lega(m, "SP-000001", "2026-09-14", kP);
    m = lega(m, "SP-000001", "2027-01-07", "nessuno");
    m = lega(m, "SP-000002", "2027-01-07", kQ);
    EXPECT_EQ(conti(m, "SCH-4000933-1", 1), "1|1|2026-09-14");
    EXPECT_EQ(conti(m, "SCH-4000933-1", 2), "1|1|2027-01-07");
    const std::vector<std::string> a = avvisi(m);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_TRUE(contiene(a[0], "v0: Scheda SCH-4000933-1 (versione 1): la scheda scrive 2 disabili")) << a[0];
}

// La scheda della ditta (K-029): la copia accettata e legata prende il posto della 4000933/1 ("Disabili: 1", nessun legame) da subito: la
// versione del committente non conta mai (nessun conto, nessun avviso); la copia porta il numero e, senza legami, ha la variante 0. Una copia non
// accettata non conta mai: nessun conto e nessun avviso. Sabotaggi: i giorni senza i conti delle schede della ditta (variante 0 sulla scheda del
// committente); la scheda della ditta non accettata confrontata.
TEST(NumeroDisabili, SchedeDellaDitta) {
    const PacchettoInMemoria m = base("#1");
    Parametri p = di::par("proposta (prova)", "2026-09-12");
    p.contratto = "CT-SCU";
    p.copia = "SCH-4000933-1";
    const PacchettoInMemoria bozza = di::passo(m, "nuova-scheda-ditta", p).m;
    EXPECT_EQ(conti(bozza, "SD-000001"), "-");
    const std::vector<std::string> a0 = avvisi(bozza);
    ASSERT_EQ(a0.size(), 1u) << tutti(a0);   // solo la scheda del committente
    EXPECT_TRUE(contiene(a0[0], "Scheda SCH-4000933-1 (versione 1)")) << a0[0];
    Parametri q = di::par("proposta (prova)", "2026-09-12");
    q.scheda = "SD-000001";
    q.committente = "SCH-4000933-1";
    PacchettoInMemoria x = di::passo(bozza, "lega-scheda-ditta", q).m;
    x = di::stato(x, "SD-000001", "accettata", "2026-09-12", "2026-09-14");
    EXPECT_EQ(conti(x, "SCH-4000933-1"), "-");
    EXPECT_EQ(conti(x, "SD-000001"), "0|0|-");
    const std::vector<std::string> a = avvisi(x);
    ASSERT_EQ(a.size(), 1u) << tutti(a);
    EXPECT_TRUE(contiene(a[0], "v0: Scheda SD-000001 (versione 1): la scheda scrive 1 disabile")) << a[0];
}
