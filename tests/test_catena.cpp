// K-Zero - prove della catena A -> B dei legami (K-038): un legame da completare (la scheda A finisce o comincia a un punto di trasbordo) si
// completa con la scheda B o con un'altra ditta. Dati inventati: la base delle prove del legame con le schede di tests/esempi/k038-catena
// (tests/catena_prove.hpp). I comandi girano sul pacchetto in memoria (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

#include "catena_prove.hpp"
#include "chiusura.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "riservatezza.hpp"

using namespace kzero;
using namespace kzero::api;
namespace le = kzero::prove::legami;
namespace ca = kzero::prove::catena;

namespace {

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = ca::base();
    return m;
}
Package pacchetto(const PacchettoInMemoria& m) { return le::lettura(m).pacchetto; }
LinkDay giorno(const Package& p, const char* scheda, const char* d) {
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    for (const PersonCard& c : p.person_cards)
        if (c.code == scheda) return person_link_day(p, idx, cal, c, g(d));
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}
PacchettoInMemoria lega(const PacchettoInMemoria& m, const char* scheda, const char* dal, const std::vector<std::string>& righe) {
    return le::lega(m, scheda, dal, righe);
}
std::string errore_lega(const PacchettoInMemoria& m, const char* scheda, const std::vector<std::string>& righe, const char* dal = "2026-09-14") {
    return le::errore(m, "lega-persona", le::par_legame(scheda, dal), righe);
}
// Cambia un file del pacchetto in memoria (un file scritto a mano, fuori dai comandi).
PacchettoInMemoria cambia(PacchettoInMemoria m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = JsonDati::parse(m.file.at(file));
    f(d);
    m.file[file] = d.dump(2);
    return m;
}
// Una scheda servizio passata a un altro committente e contratto (un file scritto a mano).
PacchettoInMemoria di_un_altro(const PacchettoInMemoria& m, const char* scheda, const char* committente, const char* contratto) {
    return cambia(m, "schede_servizi.json", [&](JsonDati& d) {
        for (JsonDati& s : d.at("schede"))
            if (s.at("codice") == scheda) {
                s["committente"] = committente;
                s["contratto"] = contratto;
            }
    });
}
// I problemi del pacchetto di quei controlli (nessuno: tutti), raggruppati per giorni, con il messaggio (visibilita' piena).
std::vector<std::string> problemi(const PacchettoInMemoria& m, std::initializer_list<Check> solo) {
    const Lettura l = le::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto)))
        if (solo.size() == 0 || std::find(solo.begin(), solo.end(), p.check) != solo.end())
            out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
bool uno_con(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return contiene(y, x); });
}
[[maybe_unused]] std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}
// kzero proponi-legami (testo o JSON) dal "dal", per una scheda persona (vuota: tutte).
std::string proposta(const PacchettoInMemoria& m, const char* dal, const std::string& scheda = "", bool tutte = false, bool json = false) {
    return le::leggi(
        m, "proponi-legami",
        [&](Parametri& p) {
            p.dal = day_from_text(dal);
            p.tutti = tutte;
            p.scheda = scheda;
        },
        {true, true}, json);
}
// La scheda persona nella proposta JSON (null se non c'e').
JsonDati proposta_di(const PacchettoInMemoria& m, const char* dal, const std::string& scheda, bool tutte = false) {
    const JsonDati j = JsonDati::parse(proposta(m, dal, "", tutte, true));
    EXPECT_EQ(j.at("schema_versione"), 2);
    for (const JsonDati& x : j.at("schede"))
        if (x.at("scheda_persona") == scheda) return x;
    return JsonDati(nullptr);
}
// Le schede B candidate di un giorno della settimana nella proposta JSON, in ordine.
std::vector<std::string> schede_b(const JsonDati& x, const char* giorno_settimana) {
    std::vector<std::string> out;
    for (const JsonDati& d : x.at("giorni"))
        if (d.at("giorno") == giorno_settimana && !d.at("catena").is_null())
            for (const JsonDati& b : d.at("catena").at("schede_b")) out.push_back(b.at("scheda").get<std::string>());
    return out;
}

// I legami del caso del supervisore: l'andata di PT-000007 con la scheda A 4000961 fino al Ponte.
PacchettoInMemoria con_le_a(const PacchettoInMemoria& m) {
    PacchettoInMemoria n = lega(m, "SP-000010", "2026-09-14", {ca::kA});
    return lega(n, "SP-000011", "2026-09-14", {ca::kAR});
}
const std::string kB962 = "SCH-4000962-1 / L-TRASB-PONTE -> L-CENTRO";
const std::string kB968 = "SCH-4000968-1 / L-CENTRO -> L-TRASB-PONTE";

}  // namespace

// --- Il giorno della catena (il nucleo) ----------------------------------------------------------------------------------------------

// Il caso del supervisore: la scheda A arriva al Ponte alle 08:21, la B parte alle 08:25: attesa 4 minuti. Il mercoledi' la B delle 08:15 passa
// dal trasbordo prima della A (6 minuti prima: attesa -6). Al ritorno la B arriva al Ponte alle 16:30 e la A parte alle 16:40: attesa 10; con la
// B delle 16:45, 5 minuti dopo la A (attesa -5). Sabotaggi: le due ore confrontate al contrario (all'andata e al ritorno); la B non guardata.
TEST(Catena, IlCasoDelSupervisore) {
    PacchettoInMemoria m = lega(base(), "SP-000010", "2026-09-14",
                                {ca::con_b(ca::kA, "lunedi, giovedi", kB962), ca::con_b(ca::kA, "mercoledi", "SCH-4000964-1 / L-TRASB-PONTE -> L-CENTRO")});
    m = lega(m, "SP-000011", "2026-09-14",
             {ca::con_b(ca::kAR, "lunedi, giovedi", kB968), ca::con_b(ca::kAR, "mercoledi", "SCH-4000969-1 / L-CENTRO -> L-TRASB-PONTE")});
    const Package p = pacchetto(m);
    const LinkDay lu = giorno(p, "SP-000010", "2026-09-14");
    EXPECT_TRUE(lu.valid);
    EXPECT_TRUE(lu.transfer);
    EXPECT_EQ(lu.chain, LinkChain::PartB);
    EXPECT_TRUE(lu.valid_b);
    EXPECT_TRUE(lu.chain_complete());
    EXPECT_EQ(lu.time_a, 8 * 60 + 21);
    EXPECT_EQ(lu.time_b_transfer, 8 * 60 + 25);
    EXPECT_EQ(lu.time_b_center, 8 * 60 + 50);
    EXPECT_EQ(lu.wait, 4);
    const LinkDay me = giorno(p, "SP-000010", "2026-09-16");
    EXPECT_TRUE(me.valid_b);
    EXPECT_EQ(me.time_b_transfer, 8 * 60 + 15);
    EXPECT_EQ(me.wait, -6);
    const LinkDay ri = giorno(p, "SP-000011", "2026-09-14");
    EXPECT_EQ(ri.chain, LinkChain::PartB);
    EXPECT_TRUE(ri.valid_b);
    EXPECT_EQ(ri.time_a, 16 * 60 + 40);
    EXPECT_EQ(ri.time_b_transfer, 16 * 60 + 30);
    EXPECT_EQ(ri.time_b_center, 16 * 60 + 10);
    EXPECT_EQ(ri.wait, 10);
    const LinkDay ri_me = giorno(p, "SP-000011", "2026-09-16");
    EXPECT_EQ(ri_me.time_b_transfer, 16 * 60 + 45);
    EXPECT_EQ(ri_me.wait, -5);
    // Senza il completamento: nessuna catena (da completare).
    const Package pa = pacchetto(con_le_a(base()));
    const LinkDay solo_a = giorno(pa, "SP-000010", "2026-09-14");
    EXPECT_TRUE(solo_a.transfer);
    EXPECT_EQ(solo_a.chain, LinkChain::None);
    EXPECT_FALSE(solo_a.chain_complete());
}

// Un'altra ditta al punto di trasbordo (con o senza il codice dell'azienda): la catena e' completa senza scheda B. Anche dove la B sarebbe
// prima della A. Sabotaggio: "altra ditta" letta come una scheda B (o come niente).
TEST(Catena, AltraDitta) {
    PacchettoInMemoria m = lega(base(), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"});
    m = lega(m, "SP-000011", "2026-09-14", {ca::kAR + " / Altra Ditta"});
    const Package p = pacchetto(m);
    for (const char* s : {"SP-000010", "SP-000011"}) {
        const LinkDay x = giorno(p, s, "2026-09-14");
        EXPECT_TRUE(x.valid) << s;
        EXPECT_EQ(x.chain, LinkChain::OtherCompany) << s;
        EXPECT_TRUE(x.chain_complete()) << s;
        EXPECT_FALSE(x.valid_b) << s;
    }
    const PersonLinks* l = person_links_of(p, "SP-000010");
    ASSERT_TRUE(l);
    const PersonLinkRule& r = l->history.back().rules.front();
    ASSERT_TRUE(r.other_company.has_value());
    EXPECT_EQ(r.other_company->company, std::optional<Code>("BETA"));
    EXPECT_FALSE(r.part_b.has_value());
    const PersonLinkRule& r2 = person_links_of(p, "SP-000011")->history.back().rules.front();
    ASSERT_TRUE(r2.other_company.has_value());
    EXPECT_FALSE(r2.other_company->company.has_value());
}

// --- kzero lega-persona con il completamento ---------------------------------------------------------------------------------------

// Il completamento nella coda della riga: scritto nella regola, detto nell'uscita (testo e JSON, scheda_persona versione 6): la scheda B, quanti
// giorni la catena vale, i giorni in cui la B passa prima della A (scritti lo stesso, D8: l'avviso lo da' kzero controlla). Sabotaggi: la coda
// persa; i giorni con la B prima della A non contati.
TEST(Catena, LegaPersonaConLaSchedaB) {
    Parametri p = le::par_legame("SP-000010", "2026-09-14");
    const std::vector<std::string> righe = {ca::con_b(ca::kA, "lunedi, giovedi", kB962),
                                            ca::con_b(ca::kA, "mercoledi", "SCH-4000964-1 / L-TRASB-PONTE -> L-CENTRO")};
    const auto x = le::passo(base(), "lega-persona", p, righe);
    EXPECT_TRUE(contiene(x.uscita, "    Catena: poi la scheda B SCH-4000962-1 (versione 1), sale a L-TRASB-PONTE (1a volta), scende a L-CENTRO (1a volta). "
                                   "Vale 71 giorni.\n"))
        << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "    Catena: poi la scheda B SCH-4000964-1 (versione 1), sale a L-TRASB-PONTE (1a volta), scende a L-CENTRO (1a volta). "
                                   "Vale 34 giorni. In 34 giorni la scheda B passa dal trasbordo prima della scheda A: avviso K-CTR-246 (kzero controlla).\n"))
        << x.uscita;
    p.formato = Formato::Json;
    const JsonDati j = JsonDati::parse(le::passo(base(), "lega-persona", p, righe).uscita);
    EXPECT_EQ(j.at("schema_versione"), 8);   // dal K-040 (scheda_persona: i luoghi ricordati)
    const JsonDati& regole = j.at("legame").at("voci").at(0).at("regole");
    ASSERT_EQ(regole.size(), 2u);
    const JsonDati& c = regole.at(0).at("catena");
    EXPECT_EQ(c.at("tipo"), "scheda_b");
    EXPECT_EQ(c.at("scheda_b").at("scheda_servizio"), "SCH-4000962-1");
    EXPECT_EQ(c.at("scheda_b").at("sale").at("luogo"), "L-TRASB-PONTE");
    EXPECT_EQ(c.at("scheda_b").at("scende").at("luogo"), "L-CENTRO");
    EXPECT_EQ(c.at("azienda"), nullptr);
    EXPECT_EQ(c.at("giorni_catena"), 71);
    EXPECT_EQ(c.at("giorni_b_prima_di_a"), 0);
    EXPECT_EQ(regole.at(1).at("catena").at("giorni_b_prima_di_a"), 34);
    EXPECT_EQ(regole.at(0).at("come_prima"), false);
    // Scritta nel file (schede_persona versione 7 dal K-040; la catena dalla versione 6).
    const JsonDati f = JsonDati::parse(x.m.file.at("schede_persona.json"));
    EXPECT_EQ(f.at("schema_versione"), 7);
    const JsonDati& r = f.at("legami").at(0).at("storia").at(0).at("regole").at(0);
    EXPECT_EQ(r.at("scheda_b").at("scheda_servizio"), "8e3b1d20-28bb-4c5f-9d00-000000000962");
    EXPECT_EQ(r.at("scheda_b").at("versione"), 1);
    // L'altra ditta: nell'uscita e nel file.
    const auto a = le::passo(base(), "lega-persona", le::par_legame("SP-000010", "2026-09-14"), {ca::kA + " / altra ditta: BETA"});
    EXPECT_TRUE(contiene(a.uscita, "    Catena: un'altra ditta (BETA) al punto di trasbordo. Vale 105 giorni.\n")) << a.uscita;
    EXPECT_EQ(JsonDati::parse(a.m.file.at("schede_persona.json")).at("legami").at(0).at("storia").at(0).at("regole").at(0).at("altra_ditta"),
              (JsonDati{{"azienda", "BETA"}}));
}

// I rifiuti di kzero lega-persona (K-ERR-074, niente e' cambiato): la scheda B di un altro committente o di un'altra azienda (il messaggio
// ricorda "altra ditta"), che non parte dal trasbordo della A, che passa dal centro prima del trasbordo, che non arriva al luogo della scheda
// persona, uguale alla A, che non c'e'; il completamento di una regola che non e' da completare; scheda b e altra ditta insieme; l'altra ditta
// che non c'e' in aziende.json o che e' l'azienda del contratto; nessun giorno valido. Sabotaggi: la B di un altro committente accettata; di
// un'altra azienda accettata; il trasbordo della B diverso da quello della A accettato; l'altra ditta con la nostra azienda accettata.
TEST(Catena, LegaPersonaRifiuta) {
    const auto rifiuta = [](const PacchettoInMemoria& m, const char* scheda, const std::string& riga, const std::vector<std::string>& attesi) {
        const std::string e = errore_lega(m, scheda, {riga});
        EXPECT_TRUE(contiene(e, "K-ERR-074: ")) << riga << "\n" << e;
        for (const std::string& x : attesi) EXPECT_TRUE(contiene(e, x)) << riga << "\n" << e;
        EXPECT_TRUE(contiene(e, "Niente e' cambiato.")) << e;
    };
    // Un'altra azienda (4000966, ditta BETA sul contratto CT-ASILO) e un altro committente (la 4000963 passata a COM-VF).
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "", "SCH-4000966-1 / L-TRASB-PONTE -> L-CENTRO"),
            {"la scheda B SCH-4000966-1 e' di un altro committente o di un'altra azienda", "altra ditta"});
    rifiuta(di_un_altro(base(), "SCH-4000963-1", "COM-VF", "CT-COMUNE"), "SP-000010", ca::con_b(ca::kA, "", "SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO"),
            {"la scheda B SCH-4000963-1 e' di un altro committente o di un'altra azienda", "altra ditta"});
    // Il trasbordo della B diverso da quello della A (la 4000971 parte da Croce, la A finisce al Ponte): il rifiuto del comando, con il suo
    // messaggio (senza, la regola non avrebbe nessun giorno con la catena valida e il rifiuto verrebbe dopo, con un altro messaggio).
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "", "SCH-4000971-1 / L-TRASB-CROCE -> L-CENTRO"),
            {"la scheda B sale a L-TRASB-CROCE: deve salire al punto di trasbordo dove la scheda A finisce (L-TRASB-PONTE)"});
    // La B che passa dal centro prima del trasbordo (4000965: L-CENTRO 17:00 -> L-TRASB-PONTE 17:20).
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "", "SCH-4000965-1 / L-TRASB-PONTE -> L-CENTRO"), {"SCH-4000965-1"});
    // La B che non arriva al luogo della scheda persona (SP-000012 va a PAP-354; la 4000971 scende anche a L-CENTRO).
    rifiuta(lega(base(), "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"}), "SP-000012",
            "regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / scheda b: SCH-4000971-1 / L-TRASB-CROCE -> L-CENTRO", {"PAP-354"});
    // La B uguale alla A; la B che non c'e'.
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "", "SCH-4000961-1 / PAP-352 -> L-TRASB-PONTE"), {"SCH-4000961-1"});
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "", "SCH-4009999-1 / L-TRASB-PONTE -> L-CENTRO"), {"SCH-4009999-1"});
    // Una regola che non e' da completare (dalla casa al centro).
    rifiuta(base(), "SP-000001", "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / scheda b: " + kB962, {"la regola non e' da completare"});
    rifiuta(base(), "SP-000001", "regola: SCH-4000931-1 / PAP-341 -> L-CENTRO / altra ditta", {"la regola non e' da completare"});
    // Scheda b e altra ditta insieme.
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "", kB962) + " / altra ditta", {"scheda b e altra ditta insieme"});
    // L'altra ditta che non c'e' in aziende.json, o che e' l'azienda del contratto della scheda persona (ALFA).
    rifiuta(base(), "SP-000010", ca::kA + " / altra ditta: GAMMA", {"GAMMA", "aziende.json"});
    rifiuta(base(), "SP-000010", ca::kA + " / altra ditta: ALFA", {"ALFA", "e' quella del contratto della scheda persona"});
    // Nessun giorno valido: la regola solo il martedi' (la persona viaggia il lunedi', il mercoledi' e il giovedi').
    rifiuta(base(), "SP-000010", ca::con_b(ca::kA, "martedi", kB962), {"nessun giorno valido"});
    // La stessa riga senza la coda e' accettata (la regola da completare di oggi).
    EXPECT_EQ(errore_lega(base(), "SP-000010", {ca::kA}), "");
}

// --- La proposta ---------------------------------------------------------------------------------------------------------------------

// All'andata: le schede B dello stesso committente e della stessa azienda che passano dal trasbordo all'ora della A o dopo, poi dal centro,
// nell'ordine dell'attesa (la 4000962, 4 minuti, prima della 4000963, 9 minuti, anche se la 4000963 arriva al centro piu' vicina all'orario
// della persona); il giovedi' solo la 4000962 (la 4000963 non gira): la riga pronta solo per il giovedi'. Mai la 4000964 (prima della A), la
// 4000965 (dal centro al trasbordo), la 4000966 (un'altra azienda), la 4000963 di un altro committente. Sabotaggi: l'ordine non per attesa;
// la B che passa dal centro prima del trasbordo proposta; la B prima della A proposta; la B di un'altra azienda proposta.
TEST(Catena, LaPropostaAllAndata) {
    const PacchettoInMemoria m = con_le_a(base());
    const JsonDati x = proposta_di(m, "2026-09-14", "SP-000010");
    ASSERT_FALSE(x.is_null());
    EXPECT_EQ(x.at("da_completare"), true);
    EXPECT_EQ(x.at("ha_legame"), true);
    EXPECT_EQ(schede_b(x, "lunedi"), (std::vector<std::string>{"SCH-4000962-1", "SCH-4000963-1"}));
    EXPECT_EQ(schede_b(x, "mercoledi"), (std::vector<std::string>{"SCH-4000962-1", "SCH-4000963-1"}));
    EXPECT_EQ(schede_b(x, "giovedi"), (std::vector<std::string>{"SCH-4000962-1"}));
    const JsonDati& lu = x.at("giorni").at(0).at("catena");
    EXPECT_EQ(lu.at("scheda_a"), "SCH-4000961-1");
    EXPECT_EQ(lu.at("trasbordo"), "L-TRASB-PONTE");
    EXPECT_EQ(lu.at("a_voce"), false);
    EXPECT_EQ(lu.at("ora_a"), "08:21");
    const JsonDati& b1 = lu.at("schede_b").at(0);
    EXPECT_EQ(b1.at("ora_trasbordo"), "08:25");
    EXPECT_EQ(b1.at("ora_centro"), "08:50");
    EXPECT_EQ(b1.at("attesa_minuti"), 4);
    EXPECT_EQ(b1.at("distanza_minuti"), 5);
    EXPECT_EQ(lu.at("schede_b").at(1).at("attesa_minuti"), 9);
    EXPECT_EQ(lu.at("schede_b").at(1).at("distanza_minuti"), 0);
    ASSERT_EQ(x.at("pronte").size(), 1u);
    EXPECT_EQ(x.at("pronte").at(0).at("riga"),
              "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1");
    EXPECT_EQ(x.at("pronte").at(0).at("scheda_b").at("scheda"), "SCH-4000962-1");
    const std::string t = proposta(m, "2026-09-14", "SP-000010");
    EXPECT_TRUE(contiene(t, "Scheda persona SP-000010 (persona PT-000007), versione 1, andata (legame da completare: si cercano le schede B):\n"
                            "  lunedi (dal 2026-09-14): la scheda A SCH-4000961-1 arriva al trasbordo L-TRASB-PONTE alle 08:21; la persona va a L-CENTRO, "
                            "orario 08:45.\n"
                            "    1. scheda B SCH-4000962-1 (versione 1): L-TRASB-PONTE / 1 -> L-CENTRO / 1, al trasbordo 08:25 (attesa 4 minuti), al centro "
                            "08:50 (5 minuti dall'orario della persona).\n"
                            "    2. scheda B SCH-4000963-1 (versione 1): L-TRASB-PONTE / 1 -> L-CENTRO / 1, al trasbordo 08:30 (attesa 9 minuti), al centro "
                            "08:45 (0 minuti dall'orario della persona).\n"))
        << t;
    for (const char* mai : {"SCH-4000964-1", "SCH-4000965-1", "SCH-4000966-1"}) EXPECT_FALSE(contiene(t, mai)) << mai << "\n" << t;
    // La 4000963 di un altro committente non e' piu' candidata: resta la 4000962, anche il lunedi' (la riga pronta per tutti i giorni).
    const JsonDati y = proposta_di(di_un_altro(m, "SCH-4000963-1", "COM-VF", "CT-COMUNE"), "2026-09-14", "SP-000010");
    EXPECT_EQ(schede_b(y, "lunedi"), (std::vector<std::string>{"SCH-4000962-1"}));
    ASSERT_EQ(y.at("pronte").size(), 1u);
    EXPECT_TRUE(contiene(y.at("pronte").at(0).at("riga").get<std::string>(), "/ lunedi, mercoledi, giovedi / scheda b: SCH-4000962-1"));
}

// Al ritorno: dal centro, poi al trasbordo all'ora della A o prima: solo la 4000968 (16:30, attesa 10). Mai la 4000969 (16:45, dopo la A), la
// 4000965 (17:20), ne' le schede del mattino che vanno dal trasbordo al centro. La riga pronta per tutti i giorni. Sabotaggi: la B dopo la A
// proposta; la B nel verso sbagliato proposta.
TEST(Catena, LaPropostaAlRitorno) {
    const JsonDati x = proposta_di(con_le_a(base()), "2026-09-14", "SP-000011");
    ASSERT_FALSE(x.is_null());
    for (const char* d : {"lunedi", "mercoledi", "giovedi"}) EXPECT_EQ(schede_b(x, d), (std::vector<std::string>{"SCH-4000968-1"})) << d;
    const JsonDati& b = x.at("giorni").at(0).at("catena").at("schede_b").at(0);
    EXPECT_EQ(b.at("ora_trasbordo"), "16:30");
    EXPECT_EQ(b.at("ora_centro"), "16:10");
    EXPECT_EQ(b.at("attesa_minuti"), 10);
    EXPECT_EQ(b.at("distanza_minuti"), 10);
    EXPECT_EQ(x.at("giorni").at(0).at("catena").at("ora_a"), "16:40");
    ASSERT_EQ(x.at("pronte").size(), 1u);
    EXPECT_EQ(x.at("pronte").at(0).at("riga"), "SP-000011: SCH-4000967-1 / L-TRASB-PONTE / 1 -> PAP-352 / 1 / lunedi, mercoledi, giovedi / scheda b: "
                                                "SCH-4000968-1 / L-CENTRO / 1 -> L-TRASB-PONTE / 1");
    const std::string t = proposta(con_le_a(base()), "2026-09-14", "SP-000011");
    EXPECT_TRUE(contiene(t, "  lunedi (dal 2026-09-14): la scheda A SCH-4000967-1 parte dal trasbordo L-TRASB-PONTE alle 16:40")) << t;
    EXPECT_TRUE(contiene(t, "    1. scheda B SCH-4000968-1 (versione 1): L-CENTRO / 1 -> L-TRASB-PONTE / 1, al trasbordo 16:30 (attesa 10 minuti), dal centro "
                            "16:10 (10 minuti dall'orario della persona).\n"))
        << t;
    for (const char* mai : {"SCH-4000969-1", "SCH-4000965-1", "SCH-4000962-1", "SCH-4000963-1"}) EXPECT_FALSE(contiene(t, mai)) << mai << "\n" << t;
}

// Un legame da completare si propone anche senza --tutti; uno completato no (con --tutti si'). Nessuna scheda B (il ritorno di PT-000004 da
// Croce, dove nessuna scheda arriva dal centro prima delle 16:15): lo dice, e ricorda l'altra ditta. Sabotaggi: il legame da completare
// saltato senza --tutti; il legame completato proposto ancora.
TEST(Catena, DaCompletareAncheSenzaTutti) {
    PacchettoInMemoria m = con_le_a(base());
    m = lega(m, "SP-000006", "2026-09-14", {"regola: SCH-4000938-1 / L-TRASB-CROCE -> PAP-346"});
    EXPECT_FALSE(proposta_di(m, "2026-09-14", "SP-000010").is_null());
    EXPECT_FALSE(proposta_di(m, "2026-09-14", "SP-000006").is_null());
    EXPECT_FALSE(proposta_di(m, "2026-09-14", "SP-000001").is_null());   // senza legame: proposta come oggi
    const std::string t = proposta(m, "2026-09-14", "SP-000006");
    EXPECT_TRUE(contiene(t, "Nessuna scheda B")) << t;
    EXPECT_TRUE(contiene(t, "altra ditta")) << t;
    const JsonDati x = proposta_di(m, "2026-09-14", "SP-000006");
    EXPECT_EQ(x.at("da_completare"), true);
    EXPECT_EQ(schede_b(x, "lunedi"), std::vector<std::string>{});
    EXPECT_EQ(x.at("pronte").size(), 0u);
    // Completato: senza --tutti non c'e' piu'; con --tutti si', senza catena da cercare.
    const PacchettoInMemoria c = lega(m, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", kB962)});
    EXPECT_TRUE(proposta_di(c, "2026-09-14", "SP-000010").is_null());
    const JsonDati tutte = proposta_di(c, "2026-09-14", "SP-000010", true);
    ASSERT_FALSE(tutte.is_null());
    EXPECT_EQ(tutte.at("da_completare"), false);
}

// --- kzero conferma-legami con il completamento ----------------------------------------------------------------------------------------

// La riga pronta con "/ scheda b: ..." completa la voce in vigore il --dal: una voce nuova dal --dal, copia di quella (con il suo "al"), con la
// catena nei giorni della riga e le altre regole e gli altri giorni come prima ("come_prima"). Sabotaggi: il completamento che perde i giorni
// non confermati; l'"al" della voce perso.
TEST(Catena, ConfermaCompleta) {
    const PacchettoInMemoria m = con_le_a(base());
    Parametri c = le::par_legame("", "2026-09-14");
    const std::vector<std::string> righe = {
        "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1",
        "SP-000011: SCH-4000967-1 / L-TRASB-PONTE / 1 -> PAP-352 / 1 / lunedi, mercoledi, giovedi / scheda b: SCH-4000968-1 / L-CENTRO / 1 -> "
        "L-TRASB-PONTE / 1"};
    const auto x = le::passo(m, "conferma-legami", c, righe);
    EXPECT_TRUE(contiene(x.uscita, "Legame della scheda persona SP-000010 dal 2026-09-14 (proposta confermata):\n"
                                   "  giovedi: scheda SCH-4000961-1 (versione 1)"))
        << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "  lunedi, martedi, mercoledi, venerdi, sabato, domenica: scheda SCH-4000961-1 (versione 1), sale a PAP-352 (1a volta), "
                                   "scende a L-TRASB-PONTE (1a volta). Vale 69 giorni (il primo il 2026-09-14), di cui 69 da completare (trasbordo) (com'era: "
                                   "la regola della voce in vigore negli altri giorni, non completata).\n"))
        << x.uscita;
    const Package p = pacchetto(x.m);
    EXPECT_EQ(giorno(p, "SP-000010", "2026-09-17").chain, LinkChain::PartB);   // giovedi
    EXPECT_EQ(giorno(p, "SP-000010", "2026-09-14").chain, LinkChain::None);    // lunedi: com'era
    EXPECT_EQ(giorno(p, "SP-000011", "2026-09-14").chain, LinkChain::PartB);
    c.formato = Formato::Json;
    const JsonDati j = JsonDati::parse(le::passo(m, "conferma-legami", c, righe).uscita);
    const JsonDati& r = j.at("legame").at("voci").at(0).at("regole");
    ASSERT_EQ(r.size(), 2u);
    EXPECT_EQ(r.at(0).at("come_prima"), false);
    EXPECT_EQ(r.at(1).at("come_prima"), true);
    EXPECT_EQ(r.at(1).at("catena"), nullptr);
    // L'"al" della voce in vigore resta (la voce accorciata con --fino-al).
    Parametri f = le::par("2026-10-01", "il centro chiude (prova)");
    f.scheda = "SP-000010";
    f.fino_al = day_from_text("2027-01-29");
    const PacchettoInMemoria corta = le::passo(m, "lega-persona", f).m;
    Parametri c2 = le::par_legame("", "2026-11-02", "2026-10-30");
    const auto y = le::passo(corta, "conferma-legami", c2, {righe.front()});
    const Package py = pacchetto(y.m);   // il pacchetto resta vivo finche' si usa il puntatore dentro di lui
    const PersonLinks* l = person_links_of(py, "SP-000010");
    ASSERT_TRUE(l);
    EXPECT_EQ(l->history.back().from, g("2026-11-02"));
    EXPECT_EQ(l->history.back().to, std::optional<Day>(g("2027-01-29")));
    EXPECT_TRUE(giorno(pacchetto(y.m), "SP-000010", "2027-01-28").valid);
    EXPECT_FALSE(giorno(pacchetto(y.m), "SP-000010", "2027-02-01").valid);
}

// La correzione dell'arbitro a P12: se dopo il --dal c'e' gia' una voce che conta, il completamento la sostituirebbe in silenzio: rifiutato
// (K-ERR-074), niente cambia, e il messaggio dice la data di quella voce. Gli altri rifiuti: righe con e senza la coda per la stessa scheda
// persona; la regola gia' completata; la B che non e' una candidata (la 4000964, prima della A); la parte A che non e' la regola in vigore.
// Sabotaggio: il completamento che sostituisce in silenzio una voce futura.
TEST(Catena, ConfermaRifiuta) {
    const std::string riga_gio =
        "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1";
    const PacchettoInMemoria m = con_le_a(base());
    const PacchettoInMemoria futura = lega(m, "SP-000010", "2027-01-11", {ca::kA});
    const std::string e = le::errore(futura, "conferma-legami", le::par_legame("", "2026-09-14"), {riga_gio});
    EXPECT_TRUE(contiene(e, "K-ERR-074: Riga 1 (SP-000010): dopo il --dal c'e' gia' la voce del legame del 2027-01-11: completare ora la sostituirebbe"))
        << e;
    EXPECT_TRUE(contiene(e, "--dal 2027-01-11")) << e;
    // Dal giorno della voce futura si completa quella.
    const auto ok = le::passo(futura, "conferma-legami", le::par_legame("", "2027-01-14"), {riga_gio});
    EXPECT_EQ(giorno(pacchetto(ok.m), "SP-000010", "2027-01-14").chain, LinkChain::PartB);
    EXPECT_EQ(giorno(pacchetto(ok.m), "SP-000010", "2026-09-17").chain, LinkChain::None);
    const auto rifiuta = [&](const PacchettoInMemoria& n, const std::vector<std::string>& righe, const std::string& atteso) {
        const std::string x = le::errore(n, "conferma-legami", le::par_legame("", "2026-09-14"), righe);
        EXPECT_TRUE(contiene(x, "K-ERR-074: ")) << x;
        EXPECT_TRUE(contiene(x, atteso)) << atteso << "\n" << x;
    };
    rifiuta(m, {riga_gio, "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / lunedi"}, "o tutte le righe completano un legame");
    rifiuta(lega(m, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", kB962)}), {riga_gio}, "e' gia' completata");
    rifiuta(m, {"SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000964-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1"},
            "non e' una candidata");
    rifiuta(m, {"SP-000010: SCH-4000936-1 / PAP-349 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000962-1 / L-TRASB-PONTE / 1 -> L-CENTRO / 1"},
            "non e' una regola del legame in vigore");
    rifiuta(base(), {riga_gio}, "non ha un legame da completare");
}

// --- File scritti a mano -----------------------------------------------------------------------------------------------------------

// K-CTR-214 variante 15, le cause nuove: scheda B e altra ditta insieme (m), la volta 0 nella parte B (n), un luogo della parte B che non c'e'
// (o), l'azienda dell'altra ditta che non c'e' (p) o che e' quella del contratto (q), la parte B che non tocca il trasbordo della A (r). Un
// legame giusto non ne ha. Sabotaggio: ciascuna causa non guardata.
TEST(Catena, LegamiScrittiAManoCheNonTornano) {
    const PacchettoInMemoria m = lega(base(), "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", kB962)});
    const auto con = [&](const std::function<void(JsonDati&)>& f) {
        return cambia(m, "schede_persona.json", [&](JsonDati& d) {
            for (JsonDati& l : d.at("legami"))
                if (l.at("scheda") == "SP-000010") f(l.at("storia").at(0).at("regole").at(0));
        });
    };
    const auto v15 = [](const PacchettoInMemoria& n) { return uno_con(problemi(n, {Check::PersonCardsInvalid}), "K-CTR-214 v15"); };
    EXPECT_FALSE(v15(m));
    EXPECT_TRUE(v15(con([](JsonDati& r) { r["altra_ditta"] = JsonDati::object(); })));                       // m
    EXPECT_TRUE(v15(con([](JsonDati& r) { r["scheda_b"]["sale"]["volta"] = 0; })));                          // n
    EXPECT_TRUE(v15(con([](JsonDati& r) { r["scheda_b"]["scende"]["luogo"] = "L-CHE-NON-CE"; })));         // o
    EXPECT_TRUE(v15(con([](JsonDati& r) { r["scheda_b"]["sale"]["luogo"] = "L-TRASB-CROCE"; })));          // r
    const auto altra = [&](const char* az) {
        return con([&](JsonDati& r) {
            r.erase("scheda_b");
            r["altra_ditta"] = {{"azienda", az}};
        });
    };
    EXPECT_FALSE(v15(altra("BETA")));
    EXPECT_TRUE(v15(altra("GAMMA")));   // p
    EXPECT_TRUE(v15(altra("ALFA")));    // q
}

// Un file schede_persona versione 5 con la catena: la forma non torna (la catena e' della versione 6), il pacchetto non si legge. Sabotaggio:
// il file della versione 5 letto con la catena.
TEST(Catena, FileDellaVersione5ConLaCatena) {
    const PacchettoInMemoria m = lega(base(), "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", kB962)});
    const PacchettoInMemoria v5 = cambia(m, "schede_persona.json", [](JsonDati& d) { d["schema_versione"] = 5; });
    const Lettura l5 = kzero::api::leggi_pacchetto(v5);
    EXPECT_FALSE(l5.forma_valida());
    EXPECT_TRUE(std::any_of(l5.problemi.begin(), l5.problemi.end(), [](const auto& x) { return contiene(x.where.pointer, "scheda_b"); }));
    // Senza la catena la versione 5 si legge ancora.
    const PacchettoInMemoria senza = cambia(con_le_a(base()), "schede_persona.json", [](JsonDati& d) { d["schema_versione"] = 5; });
    EXPECT_TRUE(kzero::api::leggi_pacchetto(senza).forma_valida());
}

// --- Riservatezza: i luoghi privati della parte B sono legati --------------------------------------------------------------------------

namespace {
// porta_a_porta_sensibile falso e nessun luogo sensibile: si vede solo cio' che lega un legame.
PacchettoInMemoria porta_a_porta_spento(const PacchettoInMemoria& m) {
    const PacchettoInMemoria n = cambia(m, "pacchetto.json", [](JsonDati& d) { d["impostazioni"]["porta_a_porta_sensibile"] = false; });
    const PacchettoInMemoria o = cambia(n, "luoghi.json", [](JsonDati& d) {
        for (JsonDati& l : d.at("luoghi")) l.erase("sensibile");
        for (JsonDati& l : d.at("luoghi_privati"))
            if (l.at("codice") == "PAP-354") {
                l["via"] = "Via dei Gelsi (inventata)";
                l["civico"] = "7";
            }
    });
    return o;
}
bool legato(const PacchettoInMemoria& m, const char* codice) {
    const Lettura l = le::lettura(m);
    const Index idx(l.pacchetto);
    return LegameSensibile(&idx).casa(codice);
}
// Dove va l'indirizzo del luogo nella cassaforte: "legati" (solo con tutti e due i permessi), "personali" o "" (non c'e').
std::string sezione_dell_indirizzo(const PacchettoInMemoria& m, const char* testo) {
    const chiusura::Separazione s = chiusura::separa(le::lettura(m));
    for (const Voce& v : s.contenuto.legati)
        if (contiene(v.valore.dump(), testo)) return "legati";
    for (const Voce& v : s.contenuto.personali)
        if (contiene(v.valore.dump(), testo)) return "personali";
    return "";
}
// K-040: il lato della scheda persona su PAP-354 portato a L-CENTRO (un file scritto a mano, DOPO lega: il legame resta su PAP-354). Il luogo
// di una versione presente e' legato per la versione; cosi' PAP-354 resta solo nel legame e la prova guarda il legame da solo.
PacchettoInMemoria lato_sul_centro(const PacchettoInMemoria& m, const char* scheda) {
    int cambiati = 0;
    PacchettoInMemoria n = cambia(m, "schede_persona.json", [&](JsonDati& d) {
        for (JsonDati& s : d.at("schede"))
            if (s.at("codice") == scheda)
                for (JsonDati& v : s.at("versioni"))
                    for (const char* lato : {"partenza", "arrivo"}) {
                        JsonDati& x = v.at("scheda").at(lato);
                        if (x.value("luogo", std::string()) == "PAP-354") {
                            x["luogo"] = "L-CENTRO";
                            ++cambiati;
                        }
                    }
    });
    EXPECT_EQ(cambiati, 1);
    return n;
}
// K-040: kzero togli-scheda-persona --tutte (la scheda se ne va con i suoi legami).
PacchettoInMemoria togli_tutte(const PacchettoInMemoria& m, const char* scheda) {
    Parametri p = le::par("2026-10-06", "scheda scritta per errore (prova)");
    p.scheda = scheda;
    p.tutte = true;
    return le::passo(m, "togli-scheda-persona", p).m;
}
// K-040: i luoghi ricordati nel pacchetto (schede_persona.json versione 7).
std::vector<Code> ricordati(const PacchettoInMemoria& m) { return pacchetto(m).remembered_places; }
}  // namespace

// Il centro privato della scheda persona SP-000012 (PAP-354, un luogo privato porta a porta) e' dove scende la scheda B: con la catena e' legato
// (tutta la storia, come i luoghi della A, K-034 cambio 10), e il suo indirizzo va nella sezione dei legati della cassaforte: chi ha i soli
// dati personali non lo vede. K-040: PAP-354 e' anche l'arrivo della versione di SP-000012, quindi e' legato per la versione anche senza la
// catena; il legame si prova da solo con il lato della versione portato su L-CENTRO: senza la catena (solo la A, fino a Croce) non e' legato,
// con la catena si'. Sabotaggi: il luogo privato della parte B non legato; (K-040) l'arrivo della versione non guardato.
TEST(Catena, CentroPrivatoDellaParteBLegato) {
    const PacchettoInMemoria spento = porta_a_porta_spento(base());
    const PacchettoInMemoria solo_a = lega(spento, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"});
    EXPECT_TRUE(legato(solo_a, "PAP-354"));   // K-040: legato per la versione
    EXPECT_EQ(sezione_dell_indirizzo(solo_a, "Via dei Gelsi"), "legati");
    const PacchettoInMemoria catena =
        lega(solo_a, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / scheda b: SCH-4000971-1 / L-TRASB-CROCE -> PAP-354"});
    EXPECT_TRUE(giorno(pacchetto(catena), "SP-000012", "2026-09-14").chain_complete());
    EXPECT_TRUE(legato(catena, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(catena, "Via dei Gelsi"), "legati");
    EXPECT_FALSE(legato(catena, "L-TRASB-CROCE"));   // una fermata pubblica resta comune
    // Il legame da solo: nessuna versione usa PAP-354.
    const PacchettoInMemoria solo_a_legame = lato_sul_centro(solo_a, "SP-000012");
    EXPECT_FALSE(legato(solo_a_legame, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(solo_a_legame, "Via dei Gelsi"), "personali");
    const PacchettoInMemoria catena_legame = lato_sul_centro(catena, "SP-000012");
    EXPECT_TRUE(legato(catena_legame, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(catena_legame, "Via dei Gelsi"), "legati");
    // La voce con la catena sostituita da una senza: il luogo resta legato (la storia non sparisce mai), anche dal legame da solo.
    const PacchettoInMemoria dopo = lega(catena, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"});
    EXPECT_TRUE(legato(dopo, "PAP-354"));
    EXPECT_TRUE(legato(lato_sul_centro(dopo, "SP-000012"), "PAP-354"));
}

// K-040: la scheda SP-000012 tolta con --tutte (il lato della versione portato su L-CENTRO: PAP-354 e' solo dove scende la parte B del
// legame): il legame se ne va, PAP-354 resta legato per sempre (tra i luoghi ricordati, con la casa PAP-353 dove sale la A). Sabotaggio: i
// luoghi della parte B non ricordati.
TEST(Catena, DoveScendeLaParteBRicordato) {
    const PacchettoInMemoria solo_a = lega(porta_a_porta_spento(base()), "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"});
    const PacchettoInMemoria catena = lato_sul_centro(
        lega(solo_a, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / scheda b: SCH-4000971-1 / L-TRASB-CROCE -> PAP-354"}),
        "SP-000012");
    EXPECT_TRUE(legato(catena, "PAP-354"));   // per il legame
    const PacchettoInMemoria tolta = togli_tutte(catena, "SP-000012");
    for (const PersonLinks& l : pacchetto(tolta).person_links) EXPECT_NE(l.card, "SP-000012");
    EXPECT_EQ(ricordati(tolta), (std::vector<Code>{"PAP-353", "PAP-354"}));
    EXPECT_TRUE(legato(tolta, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(tolta, "Via dei Gelsi"), "legati");
    EXPECT_FALSE(legato(tolta, "L-TRASB-CROCE"));   // una fermata pubblica non si ricorda
}

// --- Le righe ----------------------------------------------------------------------------------------------------------------------

// La coda del completamento: "scheda b:" e "altra ditta" in ogni forma di lettere; la parte B senza giorni; il codice dell'altra ditta un codice.
// Le righe che non si leggono: K-ERR-050. L'ID di una scheda servizio e' un testo libero (anche con ";"): la coda si riconosce solo da una "/"
// seguita da "scheda b:" o "altra ditta", che nessun codice di luogo, volta o giorno puo' essere. Sabotaggio: la coda letta come giorni.
TEST(Catena, LeRigheConLaCoda) {
    const LinkLines a = parse_link_lines({"regola: ID; con punto e virgola / L-A / 2 -> L-B / lunedi / SCHEDA B: ALTRO ID; x / L-B -> L-C / 3"},
                                         LinkLinesMode::Link);
    ASSERT_EQ(a.fault, LinkLinesFault::None);
    ASSERT_EQ(a.rules.size(), 1u);
    const LinkLine& r = a.rules.front();
    EXPECT_EQ(r.card, "ID; con punto e virgola");
    EXPECT_EQ(r.board.occurrence, 2);
    ASSERT_TRUE(r.days.has_value());
    EXPECT_TRUE(r.days->has(Weekday::Monday));
    ASSERT_TRUE(r.part_b.has_value());
    EXPECT_EQ(r.part_b->card, "ALTRO ID; x");
    EXPECT_EQ(r.part_b->board.place, "L-B");
    EXPECT_EQ(r.part_b->alight.place, "L-C");
    EXPECT_EQ(r.part_b->alight.occurrence, 3);
    EXPECT_FALSE(r.other_company);
    const LinkLines b = parse_link_lines({"regola: S / L-A -> L-B / Altra Ditta: AZ-1"}, LinkLinesMode::Link);
    ASSERT_EQ(b.fault, LinkLinesFault::None);
    EXPECT_TRUE(b.rules.front().other_company);
    EXPECT_EQ(b.rules.front().company, std::optional<std::string>("AZ-1"));
    EXPECT_FALSE(b.rules.front().days.has_value());
    const LinkLines c = parse_link_lines({"regola: S / L-A -> L-B / scheda b: T / L-B -> L-C / altra ditta"}, LinkLinesMode::Link);
    ASSERT_EQ(c.fault, LinkLinesFault::None);
    EXPECT_TRUE(c.rules.front().both);
    for (const char* x : {"regola: S / L-A -> L-B / scheda b: T / L-B -> L-C / lunedi",   // giorni nella parte B
                          "regola: S / L-A -> L-B / scheda b: T / L-B",                   // senza freccia
                          "regola: S / L-A -> L-B / altra ditta: due parole"})            // non e' un codice
        EXPECT_EQ(parse_link_lines({x}, LinkLinesMode::Link).fault, LinkLinesFault::Syntax) << x;
    // Le righe pronte vogliono le volte anche nella parte B.
    EXPECT_EQ(parse_link_lines({"SP-1: S / L-A / 1 -> L-B / 1 / scheda b: T / L-B -> L-C / 1"}, LinkLinesMode::Confirm).fault, LinkLinesFault::Syntax);
    EXPECT_EQ(parse_link_lines({"SP-1: S / L-A / 1 -> L-B / 1 / scheda b: T / L-B / 1 -> L-C / 1"}, LinkLinesMode::Confirm).fault, LinkLinesFault::None);
    const std::string e = errore_lega(base(), "SP-000010", {ca::kA + " / scheda b: SCH-4000962-1 / L-TRASB-PONTE"});
    EXPECT_TRUE(contiene(e, "K-ERR-050")) << e;
    EXPECT_TRUE(contiene(e, "scheda b:")) << e;
}


// =====================================================================================================================================
// Punto 2: i controlli della catena (kzero controlla), nei giorni in cui il legame vale e la persona viaggia con noi (o da decidere).
// =====================================================================================================================================

namespace {
// Il caso del supervisore: SP-000010 (andata) con la B 4000962 il lunedi' e il giovedi' (attesa 4 minuti) e la 4000964 il mercoledi' (08:15,
// prima della A, 08:21); SP-000011 (ritorno) con la 4000968 il lunedi' e il giovedi' (attesa 10) e la 4000969 il mercoledi' (arriva al
// trasbordo alle 16:45, dopo la partenza della A alle 16:40).
PacchettoInMemoria il_caso_del_supervisore() {
    PacchettoInMemoria m = lega(base(), "SP-000010", "2026-09-14",
                                {ca::con_b(ca::kA, "lunedi, giovedi", kB962), ca::con_b(ca::kA, "mercoledi", "SCH-4000964-1 / L-TRASB-PONTE -> L-CENTRO")});
    return lega(m, "SP-000011", "2026-09-14",
                {ca::con_b(ca::kAR, "lunedi, giovedi", kB968), ca::con_b(ca::kAR, "mercoledi", "SCH-4000969-1 / L-CENTRO -> L-TRASB-PONTE")});
}
// I problemi della catena di una scheda persona (codice e variante).
std::vector<std::string> codici_di(const PacchettoInMemoria& m, const std::string& scheda) {
    std::vector<std::string> out;
    for (const std::string& x : problemi(m, {Check::LinkNotValid, Check::LinkPassageChanged, Check::LinkToComplete, Check::LinkEscortMissing,
                                             Check::LinkTwoLinks, Check::LinkChainBBeforeA, Check::LinkChainVerbal}))
        if (contiene(x, "Scheda persona " + scheda + " ") || contiene(x, "Scheda persona " + scheda + ":")) out.push_back(x.substr(0, x.find(':')));
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}
// La scheda persona SP-000010 con la catena su una B sola, tutti i giorni.
PacchettoInMemoria con_la_b(const std::string& b, const PacchettoInMemoria& m = base()) { return lega(m, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", b)}); }
// Cambia la regola della catena di SP-000010 nel file (un file scritto a mano).
PacchettoInMemoria cambia_la_b(const PacchettoInMemoria& m, const std::function<void(JsonDati&)>& f) {
    return cambia(m, "schede_persona.json", [&](JsonDati& d) {
        for (JsonDati& l : d.at("legami"))
            if (l.at("scheda") == "SP-000010") f(l["storia"].back()["regole"][0]["scheda_b"]);
    });
}
}  // namespace

// K-CTR-246: la B prima della A, una per scheda persona, scheda A, scheda B, passaggio della A al trasbordo e coppia di ore, con i viaggi, il
// primo giorno e i giorni della settimana; all'andata (0) e al ritorno (1). Con la catena K-CTR-241 non c'e' piu'. Sabotaggi: la B prima della
// A accettata in silenzio (andata, ritorno); le due ore confrontate al contrario; 241 con la catena completa.
TEST(Catena, LaBPrimaDellaA) {
    const PacchettoInMemoria m = il_caso_del_supervisore();
    const std::vector<std::string> v = problemi(m, {Check::LinkChainBBeforeA});
    EXPECT_EQ(v.size(), 2u) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-246 v0: Scheda persona SP-000010: 34 viaggi all'andata con la scheda B SCH-4000964-1 che parte dal trasbordo prima "
                           "che arrivi la scheda A SCH-4000961-1 (il primo il 2026-09-16; giorni: mercoledi): al passaggio L-TRASB-PONTE (1a volta) la "
                           "scheda A arriva alle 08:21, la scheda B parte alle 08:15. La persona non fa in tempo a cambiare mezzo"))
        << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-246 v1: Scheda persona SP-000011: 34 viaggi al ritorno con la scheda B SCH-4000969-1 che arriva al trasbordo dopo "
                           "che e' partita la scheda A SCH-4000967-1 (il primo il 2026-09-16; giorni: mercoledi): al passaggio L-TRASB-PONTE (1a volta) "
                           "la scheda B arriva alle 16:45, la scheda A parte alle 16:40."))
        << tutti(v);
    for (const char* s : {"SP-000010", "SP-000011"}) EXPECT_FALSE(uno_con(problemi(m, {Check::LinkToComplete}), std::string("Scheda persona ") + s)) << s;
    // Le ore uguali vanno bene (D1: nessun margine): la 4000964 alle 08:21.
    const PacchettoInMemoria n = cambia(m, "schede_servizi.json", [](JsonDati& d) {
        for (JsonDati& s : d.at("schede"))
            if (s.at("codice") == "SCH-4000964-1") s["versioni"][0]["scheda"]["fermate"][0]["orario"] = "08:21";
    });
    EXPECT_EQ(giorno(pacchetto(n), "SP-000010", "2026-09-16").wait, 0);
    EXPECT_FALSE(uno_con(problemi(n, {Check::LinkChainBBeforeA}), "SP-000010")) << tutti(problemi(n, {Check::LinkChainBBeforeA}));
}

// K-CTR-241 solo senza il completamento scritto; con la catena completa (la B che vale o l'altra ditta) niente 241; con la B che non vale un
// giorno solo l'avviso della B (mai 241 insieme). Sabotaggi: 241 con la catena completa o con l'altra ditta; 241 insieme all'avviso della B.
TEST(Catena, DaCompletareSoloSenzaCompletamento) {
    EXPECT_TRUE(uno_con(problemi(con_le_a(base()), {Check::LinkToComplete}), "K-CTR-241 v0: Scheda persona SP-000010"));
    EXPECT_TRUE(uno_con(problemi(con_le_a(base()), {Check::LinkToComplete}),
                        "Completarlo con la scheda B o con un'altra ditta (kzero proponi-legami, poi kzero conferma-legami, o kzero lega-persona con "
                        "la coda \"/ scheda b\" o \"/ altra ditta\")"));
    // (K-CTR-238 variante 0: la scheda A non gira in qualche giorno di vacanza della scuola in cui il centro e' aperto, sempre.)
    const std::vector<std::string> solo_a = {"K-CTR-238 v0"};
    EXPECT_EQ(codici_di(con_la_b(kB962), "SP-000010"), solo_a);
    EXPECT_EQ(codici_di(lega(base(), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}), "SP-000010"), solo_a);
    // La 4000963 non gira il giovedi': il giovedi' K-CTR-238 variante 8, mai 241.
    const PacchettoInMemoria m = con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO");
    EXPECT_EQ(codici_di(m, "SP-000010"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-238 v8"}));
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkNotValid}),
                        "K-CTR-238 v8: Scheda persona SP-000010 (persona PT-000007): la scheda B SCH-4000963-1 della catena del legame sulla scheda "
                        "SCH-4000961-1 (versione 1 della scheda B) non gira in 36 giorni"))
        << tutti(problemi(m, {Check::LinkNotValid}));
    const Package pm = pacchetto(m);
    const LinkDay gi = giorno(pm, "SP-000010", "2026-09-17");
    EXPECT_TRUE(gi.valid);   // la persona e' contata sulla A fino al trasbordo
    EXPECT_FALSE(gi.valid_b);
    EXPECT_EQ(gi.b.fault, LinkFault::NotRunning);
}

// La parte B che non vale, un motivo per prova (K-CTR-238 varianti 9, 10, 12, 14; K-CTR-239 varianti 3, 4, 5). Sabotaggi: la parte B che non
// vale senza avviso (uno per motivo).
TEST(Catena, LaParteBCheNonVale) {
    const PacchettoInMemoria m = con_la_b(kB962);
    const auto una = [](const PacchettoInMemoria& n, const std::string& atteso, LinkFault f, const char* d = "2026-09-14") {
        EXPECT_EQ(giorno(pacchetto(n), "SP-000010", d).b.fault, f) << atteso;
        EXPECT_TRUE(uno_con(problemi(n, {Check::LinkNotValid, Check::LinkPassageChanged}), atteso))
            << atteso << "\n" << tutti(problemi(n, {Check::LinkNotValid, Check::LinkPassageChanged}));
        EXPECT_FALSE(uno_con(problemi(n, {Check::LinkToComplete}), "SP-000010")) << atteso;
    };
    // 9: nessuna versione in vigore (la versione della 4000962 finisce il 2026-12-31).
    una(cambia(m, "schede_servizi.json", [](JsonDati& d) {
            for (JsonDati& s : d.at("schede"))
                if (s.at("codice") == "SCH-4000962-1") s["versioni"][0]["al"] = "2026-12-31";
        }),
        "K-CTR-238 v9: Scheda persona SP-000010 (persona PT-000007): la scheda B SCH-4000962-1 della catena del legame sulla scheda SCH-4000961-1 non "
        "ha una versione in vigore in ",
        LinkFault::NoVersion, "2027-01-11");
    // 10: l'ID non e' nel registro.
    una(cambia_la_b(m, [](JsonDati& b) { b["scheda_servizio"] = "8e3b1d20-28bb-4c5f-9d00-000000009999"; }),
        "K-CTR-238 v10: Scheda persona SP-000010 (persona PT-000007): la catena del legame sulla scheda SCH-4000961-1 e' sulla scheda B con l'ID "
        "\"8e3b1d20-28bb-4c5f-9d00-000000009999\", che non e' nel registro delle schede (forse tolta), in 105 giorni",
        LinkFault::NotInRegister);
    // 12: il luogo della scheda persona cambiato (dal 2027-02-01 la persona va all'infanzia; la B scende ancora al centro).
    Parametri pc = le::par();
    pc.scheda = "SP-000010";
    pc.dal = g("2027-02-01");
    una(le::passo(m, "cambia-scheda-persona", pc, {"arrivo: L-INFANZIA"}).m,
        "K-CTR-238 v12: Scheda persona SP-000010 (persona PT-000007): la scheda B SCH-4000962-1 della catena del legame sulla scheda SCH-4000961-1 "
        "passa da L-CENTRO, che non e' il punto di trasbordo della scheda A o non e' piu' il luogo della scheda persona,",
        LinkFault::PlaceChanged, "2027-02-01");
    // 14: la B ora di un altro committente (il registro riletto con un altro contratto).
    una(di_un_altro(m, "SCH-4000962-1", "COM-VF", "CT-COMUNE"),
        "K-CTR-238 v14: Scheda persona SP-000010 (persona PT-000007): la scheda B SCH-4000962-1 della catena del legame sulla scheda SCH-4000961-1 e' "
        "di un altro committente o di un contratto di un'altra azienda rispetto alla scheda persona, in 105 giorni",
        LinkFault::OtherClientOrCompany);
    // 239 v3: la volta che non c'e' (la B passa dal Ponte una volta sola).
    una(cambia_la_b(m, [](JsonDati& b) { b["sale"]["volta"] = 2; }),
        "K-CTR-239 v3: Scheda persona SP-000010 (persona PT-000007): la scheda B SCH-4000962-1 della catena del legame sulla scheda SCH-4000961-1 "
        "passa da L-TRASB-PONTE (2a volta), confermata sulla versione 1, che passa da li' 1 volta; la versione 1 ci passa 1 volta",
        LinkFault::PassageCount);
    // 239 v4: la versione confermata che non c'e' piu'.
    una(cambia_la_b(m, [](JsonDati& b) { b["versione"] = 7; }),
        "K-CTR-239 v4: Scheda persona SP-000010 (persona PT-000007): la catena del legame sulla scheda SCH-4000961-1 e' stata confermata sulla "
        "versione 7 della scheda B SCH-4000962-1, che non c'e' piu' (tolta)",
        LinkFault::ConfirmedGone);
    // 239 v5: la salita dopo la discesa.
    una(cambia_la_b(m, [](JsonDati& b) { std::swap(b["sale"], b["scende"]); }),
        "K-CTR-239 v5: Scheda persona SP-000010 (persona PT-000007): nella versione 1 della scheda B SCH-4000962-1 della catena del legame sulla "
        "scheda SCH-4000961-1 la salita non viene prima della discesa",
        LinkFault::BoardAfterAlight);
}

// La parte B su una scheda della ditta (K-029): la 4000962 sostituita dalla sua copia accettata dal 25/11 (K-CTR-238 variante 11); la catena
// sulla copia e, dal giorno in cui vale di nuovo la scheda del committente, la variante 13. Sabotaggi: la B sostituita o fuori dai conti
// senza avviso.
TEST(Catena, LaParteBSuUnaSchedaDellaDitta) {
    namespace di = kzero::prove::ditta;
    PacchettoInMemoria m = con_la_b(kB962);
    Parametri p = di::par("proposta del 20/11 (prova)", "2026-11-20");
    p.contratto = "CT-SCU";
    p.copia = "SCH-4000962-1";
    m = di::passo(m, "nuova-scheda-ditta", p, {"nome: Ponte, copia"}).m;
    Parametri q = di::par("proposta del 20/11 (prova)", "2026-11-20");
    q.scheda = "SD-000001";
    q.committente = "SCH-4000962-1";
    m = di::passo(m, "lega-scheda-ditta", q).m;
    m = di::stato(m, "SD-000001", "mandata", "2026-11-21");
    m = di::stato(m, "SD-000001", "accettata", "2026-11-24", "2026-11-25");
    EXPECT_TRUE(giorno(pacchetto(m), "SP-000010", "2026-11-23").valid_b);
    EXPECT_EQ(giorno(pacchetto(m), "SP-000010", "2026-11-25").b.fault, LinkFault::Replaced);
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkNotValid}),
                        "K-CTR-238 v11: Scheda persona SP-000010 (persona PT-000007): la scheda B SCH-4000962-1 della catena del legame sulla scheda "
                        "SCH-4000961-1 e' sostituita dalla scheda della ditta SD-000001 in "))
        << tutti(problemi(m, {Check::LinkNotValid}));
    // La catena sulla copia dal 25/11; dal 11/01 vale di nuovo la scheda del committente (una versione nuova, kzero quale-vale).
    m = lega(m, "SP-000010", "2026-11-25", {ca::con_b(ca::kA, "", "SD-000001 / L-TRASB-PONTE -> L-CENTRO")});
    EXPECT_TRUE(giorno(pacchetto(m), "SP-000010", "2026-11-25").valid_b);
    m = ca::con_la_versione_nuova_962(m, "2027-01-08", "2027-01-11");
    Parametri qv = di::par("telefonata del consorzio (prova)", "2027-01-08");
    qv.scheda = "SD-000001";
    qv.committente = "SCH-4000962-1";
    qv.dal = g("2027-01-11");
    m = di::passo(m, "quale-vale", qv, {"vale: committente"}).m;
    EXPECT_EQ(giorno(pacchetto(m), "SP-000010", "2027-01-11").b.fault, LinkFault::CompanyCardOut);
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkNotValid}),
                        "K-CTR-238 v13: Scheda persona SP-000010 (persona PT-000007): la scheda della ditta SD-000001, scheda B della catena del legame "
                        "sulla scheda SCH-4000961-1, e' fuori dai conti in "))
        << tutti(problemi(m, {Check::LinkNotValid}));
}

// D2 dell'arbitro: nei giorni da decidere tacciono le varianti di giorno della B (8, 9, 11, 12, 13), nei giorni bloccati la 12 (il luogo non si
// controlla); le altre restano. Sabotaggi: la variante 8 nei giorni da decidere; la variante 12 nei giorni bloccati; la 10 taciuta.
TEST(Catena, LaParteBNeiGiorniDaDecidereEBloccati) {
    Parametri pd = le::par();
    pd.scheda = "SP-000010";
    pd.dal = g("2026-09-14");
    const PacchettoInMemoria m = le::passo(con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO"), "cambia-scheda-persona", pd, {"fa: da decidere"}).m;
    EXPECT_TRUE(giorno(pacchetto(m), "SP-000010", "2026-09-17").undecided);
    EXPECT_EQ(codici_di(m, "SP-000010"), std::vector<std::string>{});   // da decidere: niente 238 v0 della A ne' v8 della B
    const PacchettoInMemoria n = cambia_la_b(m, [](JsonDati& b) { b["scheda_servizio"] = "8e3b1d20-28bb-4c5f-9d00-000000009999"; });
    EXPECT_EQ(codici_di(n, "SP-000010"), std::vector<std::string>{"K-CTR-238 v10"});
    // Bloccato: senza casa (K-CTR-230); la B che scende al centro mentre la persona va all'infanzia non si controlla.
    Parametri pc = le::par();
    pc.persona = "PT-000007";
    pc.dal = g("2026-09-14");
    PacchettoInMemoria b = le::passo(con_la_b(kB962), "casa-persona", pc, {"casa: nessuna"}).m;
    Parametri pv = le::par();
    pv.scheda = "SP-000010";
    pv.dal = g("2027-02-01");
    b = le::passo(b, "cambia-scheda-persona", pv, {"arrivo: L-INFANZIA"}).m;
    const Package pb = pacchetto(b);
    const LinkDay x = giorno(pb, "SP-000010", "2027-02-01");
    EXPECT_TRUE(x.blocked);
    EXPECT_TRUE(x.valid_b);
    EXPECT_FALSE(uno_con(problemi(b, {Check::LinkNotValid}), "K-CTR-238 v12")) << tutti(problemi(b, {Check::LinkNotValid}));
}

// La voce (trasbordo autorizzato solo a voce, Croce): senza il completamento K-CTR-241 variante 2; con la catena completa K-CTR-247, in tutti i
// giorni in cui il legame vale al trasbordo, anche quando la B non vale (mai perso, mai due volte). Sabotaggi: la voce persa con la catena
// completa; la voce persa con la B che non vale; 241 e 247 insieme.
TEST(Catena, LaVoceConLaCatena) {
    const PacchettoInMemoria a = lega(base(), "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"});
    // (K-CTR-238 variante 0: la scheda A non gira in qualche giorno di vacanza della scuola in cui il centro e' aperto, sempre.)
    EXPECT_EQ(codici_di(a, "SP-000012"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-241 v2"}));
    const PacchettoInMemoria m = lega(base(), "SP-000012", "2026-09-14",
                                      {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / scheda b: SCH-4000971-1 / L-TRASB-CROCE -> PAP-354"});
    EXPECT_EQ(codici_di(m, "SP-000012"), (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-247 v0"}));
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkChainVerbal}),
                        "K-CTR-247 v0: Scheda persona SP-000012 (persona PT-000008): all'andata il legame sulla scheda SCH-4000970-1 finisce al punto "
                        "di trasbordo L-TRASB-CROCE e la catena e' scritta, ma il trasbordo e' autorizzato solo a voce: manca il documento, in 105 "
                        "giorni"))
        << tutti(problemi(m, {Check::LinkChainVerbal}));
    // La B che non vale (un altro committente): la voce resta, con l'avviso della B.
    EXPECT_EQ(codici_di(di_un_altro(m, "SCH-4000971-1", "COM-VF", "CT-COMUNE"), "SP-000012"),
              (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-238 v14", "K-CTR-247 v0"}));
    // L'altra ditta: la voce resta.
    EXPECT_EQ(codici_di(lega(base(), "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / altra ditta"}), "SP-000012"),
              (std::vector<std::string>{"K-CTR-238 v0", "K-CTR-247 v0"}));
}

// K-CTR-242 variante 1: la scheda persona vuole l'accompagnatore e la scheda B non l'ha sui tratti della persona (le schede del K-038 non hanno
// l'accompagnatore). Sabotaggio: K-CTR-242 che non guarda la B.
TEST(Catena, AccompagnatoreSullaB) {
    Parametri pc = le::par();
    pc.scheda = "SP-000010";
    pc.dal = g("2026-09-14");
    const PacchettoInMemoria m = le::passo(con_la_b(kB962), "cambia-scheda-persona", pc, {"accompagnatore: si"}).m;
    const std::vector<std::string> v = problemi(m, {Check::LinkEscortMissing});
    EXPECT_TRUE(uno_con(v, "K-CTR-242 v0: Scheda persona SP-000010")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-242 v1: Scheda persona SP-000010 (persona PT-000007): la scheda persona vuole l'accompagnatore, e la scheda B "
                           "SCH-4000962-1 della catena del legame sulla scheda SCH-4000961-1 non ha l'accompagnatore a bordo su tutti i tratti della "
                           "persona in 105 giorni"))
        << tutti(v);
}

// K-CTR-244: due catene con la stessa A e un'altra B (o B e altra ditta, o due altre ditte diverse, o la catena e la stessa A senza
// completamento) sono legami diversi; due catene uguali no. Due schede persona della stessa persona (PT-000007) per l'andata. Sabotaggi:
// K-CTR-244 che non vede due B diverse; l'altra ditta letta come nessun completamento.
TEST(Catena, DueCateneDiverse) {
    PacchettoInMemoria m = le::scheda_nuova(base(), "PT-000007", "", "andata", "casa", "L-CENTRO", "08:45");   // SP-000013
    m = lega(m, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", kB962)});
    const auto con = [&](const std::string& riga) { return problemi(lega(m, "SP-000013", "2026-09-14", {riga}), {Check::LinkTwoLinks}); };
    EXPECT_EQ(con(ca::con_b(ca::kA, "", kB962)).size(), 0u);
    EXPECT_TRUE(uno_con(con(ca::con_b(ca::kA, "", "SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO")), "schede persona SP-000010, SP-000013"));
    EXPECT_TRUE(uno_con(con(ca::kA + " / altra ditta"), "schede persona SP-000010, SP-000013"));
    // L'altra ditta conta nel confronto (sabotaggio: l'altra ditta letta come nessun completamento): due altre ditte diverse (BETA e "non
    // scritta"), e l'altra ditta contro la stessa A senza completamento, sono legami diversi; due volte la stessa altra ditta no.
    PacchettoInMemoria n = lega(m, "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"});
    const auto con_n = [&](const std::string& riga) { return problemi(lega(n, "SP-000013", "2026-09-14", {riga}), {Check::LinkTwoLinks}); };
    EXPECT_EQ(con_n(ca::kA + " / altra ditta: BETA").size(), 0u);
    EXPECT_TRUE(uno_con(con_n(ca::kA + " / altra ditta"), "schede persona SP-000010, SP-000013"));
    EXPECT_TRUE(uno_con(con_n(ca::kA), "schede persona SP-000010, SP-000013"));
}

// --- kzero legami-persona (versione 4) e il visto sull'ora con la catena ---------------------------------------------------------------

namespace {
// kzero legami-persona di una scheda persona, la prima settimana (dal 14 al 20 settembre: lunedi', mercoledi' e giovedi').
std::string legami_persona(const PacchettoInMemoria& m, const char* scheda, bool json = false, const char* dal = "2026-09-14",
                           const char* al = "2026-09-20") {
    return le::leggi(
        m, "legami-persona",
        [&](Parametri& p) {
            p.scheda = scheda;
            p.dal = day_from_text(dal);
            p.al = day_from_text(al);
        },
        {true, true}, json);
}
}  // namespace

// La catena nei periodi di kzero legami-persona (versione 4), testo e JSON: la scheda A con la sua ora al trasbordo, la scheda B con le ore al
// trasbordo e al centro, l'attesa (4 minuti il lunedi', il caso del supervisore, senza avviso; il mercoledi' la B passa 6 minuti prima: -6 e
// K-CTR-246 variante 0; al ritorno 10, e -5 con la variante 1); dal K-039 la finestra e l'ora sulla scheda B (le prove del K-039 piu' sotto).
// Sabotaggi: lo stato "catena" detto "da completare"; l'attesa negativa detta come attesa; l'avviso dell'attesa negativa perso nel JSON; il
// perche' della finestra e dell'ora detto "da completare"; i testi dell'andata e del ritorno scambiati.
TEST(Catena, LegamiPersonaConLaCatena) {
    const PacchettoInMemoria m = il_caso_del_supervisore();
    const std::string a = legami_persona(m, "SP-000010");
    EXPECT_TRUE(contiene(a, "lunedi 2026-09-14: catena con la scheda B, scheda A SCH-4000961-1 versione 1, sale 08:05 PAP-352 (1a volta), scende "
                            "08:21 L-TRASB-PONTE (1a volta); scheda B SCH-4000962-1 versione 1, sale 08:25 L-TRASB-PONTE (1a volta), scende 08:50 "
                            "L-CENTRO (1a volta); al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:25, al centro la scheda B "
                            "arriva alle 08:50: attesa al trasbordo 4 minuti; massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno.\n"))
        << a;
    EXPECT_TRUE(contiene(a, "mercoledi 2026-09-16: catena con la scheda B, scheda A SCH-4000961-1 versione 1, sale 08:05 PAP-352 (1a volta), scende "
                            "08:21 L-TRASB-PONTE (1a volta); scheda B SCH-4000964-1 versione 1, sale 08:15 L-TRASB-PONTE (1a volta), scende 08:35 "
                            "L-CENTRO (1a volta); al trasbordo la scheda A arriva alle 08:21 e la scheda B parte alle 08:15, al centro la scheda B "
                            "arriva alle 08:35: la scheda B passa dal trasbordo 6 minuti prima della scheda A (avviso K-CTR-246); massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno.\n"))
        << a;
    // Dal K-039 la finestra e l'ora sono sulla scheda B (al centro del K-038, che apre alle 09:00, le 08:50 sono fuori: K-CTR-219 variante 3).
    EXPECT_TRUE(contiene(a, "finestra sull'ora della scheda B SCH-4000962-1 al passaggio L-CENTRO (1a volta) 08:50 (orario della persona 08:45, "
                            "provvisorio): fuori dall'orario del centro: nessuna deroga lo ammette e il calcolo non usa quell'ora (avviso K-CTR-219).\n"))
        << a;
    EXPECT_TRUE(contiene(a, "ora della scheda B SCH-4000962-1 al passaggio L-CENTRO (1a volta) e orario della ditta: l'orario della persona e' "
                            "provvisorio, si confronta solo quello della ditta (kzero orario-persona).\n"))
        << a;
    EXPECT_FALSE(contiene(a, "catena: l'ora al centro")) << a;
    EXPECT_TRUE(contiene(a, "lunedi, giovedi: SCH-4000961-1 versione 1, sale a PAP-352 (1a volta), scende a L-TRASB-PONTE (1a volta), con la scheda B "
                            "SCH-4000962-1 versione 1 (sale a L-TRASB-PONTE (1a volta), scende a L-CENTRO (1a volta))"))
        << a;   // la storia
    EXPECT_FALSE(contiene(a, "K-CTR-241")) << a;
    const std::string r = legami_persona(m, "SP-000011");
    EXPECT_TRUE(contiene(r, "lunedi 2026-09-14: catena con la scheda B, scheda A SCH-4000967-1 versione 1, sale 16:40 L-TRASB-PONTE (1a volta), scende "
                            "16:55 PAP-352 (1a volta); scheda B SCH-4000968-1 versione 1, sale 16:10 L-CENTRO (1a volta), scende 16:30 L-TRASB-PONTE "
                            "(1a volta); dal centro la scheda B parte alle 16:10, al trasbordo la scheda B arriva alle 16:30 e la scheda A parte alle "
                            "16:40: attesa al trasbordo 10 minuti; massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno.\n"))
        << r;
    EXPECT_TRUE(contiene(r, "dal centro la scheda B parte alle 16:20, al trasbordo la scheda B arriva alle 16:45 e la scheda A parte alle 16:40: la "
                            "scheda B arriva al trasbordo 5 minuti dopo la partenza della scheda A (avviso K-CTR-246); massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno.\n"))
        << r;
    // JSON
    const JsonDati j = JsonDati::parse(legami_persona(m, "SP-000010", true));
    EXPECT_EQ(j.at("schema"), "legami_persona");
    EXPECT_EQ(j.at("schema_versione"), 6);   // K-041: i due massimi dell'attesa
    const JsonDati& per = j.at("schede").at(0).at("periodi");
    ASSERT_EQ(per.size(), 3u) << per.dump(2);
    const JsonDati& lu = per.at(0);
    EXPECT_EQ(lu.at("stato"), "catena");
    EXPECT_EQ(lu.at("catena"), JsonDati::parse(R"({"ora_a": "08:21", "scheda_b": {"scheda_servizio": "SCH-4000962-1", "versione": 1,
        "sale": {"luogo": "L-TRASB-PONTE", "volta": 1, "riga": 1, "orario": "08:25"}, "scende": {"luogo": "L-CENTRO", "volta": 1, "riga": 2,
        "orario": "08:50"}, "vale": true, "motivo": null, "ora_trasbordo": "08:25", "ora_centro": "08:50"}, "altra_ditta": null, "attesa": 4,
        "limite_committente": {"minuti": null, "regolamento": "R-TN", "fonte": null}, "limite_ditta": {"minuti": null, "azienda": "ALFA"},
        "avviso": null})"))
        << lu.dump(2);
    // Dal K-039 sulla scheda B (il perche' "catena" non c'e' piu').
    EXPECT_EQ(lu.at("finestra").at("esito"), "fuori_orario_centro");
    EXPECT_EQ(lu.at("finestra").at("sulla_scheda_b"), true);
    EXPECT_EQ(lu.at("finestra").at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-219", "variante": 3})"));
    EXPECT_EQ(lu.at("ora").at("esito"), "provvisorio");
    EXPECT_EQ(lu.at("ora").at("sulla_scheda_b"), true);
    const JsonDati& me = per.at(1);
    EXPECT_EQ(me.at("catena").at("attesa"), -6);
    EXPECT_EQ(me.at("catena").at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-246", "variante": 0})"));
    const JsonDati jr = JsonDati::parse(legami_persona(m, "SP-000011", true));
    const JsonDati& mr = jr.at("schede").at(0).at("periodi").at(1);
    EXPECT_EQ(mr.at("catena").at("attesa"), -5);
    EXPECT_EQ(mr.at("catena").at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-246", "variante": 1})"));
    EXPECT_EQ(jr.at("schede").at(0).at("periodi").at(0).at("catena").at("attesa"), 10);
}

// L'altra ditta: all'andata la persona e' consegnata (con l'azienda, se scritta), al ritorno ricevuta; nessuna scheda B, nessuna attesa; la
// finestra e l'ora "non controllabile" con il perche' "altra_ditta" e il testo del verso. Sabotaggi: consegnata e ricevuta scambiate; il
// perche' detto "catena".
TEST(Catena, LegamiPersonaConLAltraDitta) {
    const PacchettoInMemoria m =
        lega(lega(base(), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}), "SP-000011", "2026-09-14", {ca::kAR + " / altra ditta"});
    const std::string a = legami_persona(m, "SP-000010");
    EXPECT_TRUE(contiene(a, "lunedi 2026-09-14: catena con un'altra ditta, scheda A SCH-4000961-1 versione 1, sale 08:05 PAP-352 (1a volta), scende "
                            "08:21 L-TRASB-PONTE (1a volta); al trasbordo, alle 08:21, la persona e' consegnata a un'altra ditta (BETA).\n"))
        << a;
    EXPECT_TRUE(contiene(a, "non controllabile: la persona prosegue con un'altra ditta: l'ora al centro non e' sulle nostre schede.\n")) << a;
    EXPECT_TRUE(contiene(a, "non si confrontano (la persona prosegue con un'altra ditta).\n")) << a;
    EXPECT_TRUE(contiene(a, "tutti i giorni: SCH-4000961-1 versione 1, sale a PAP-352 (1a volta), scende a L-TRASB-PONTE (1a volta), con un'altra "
                            "ditta (BETA)."))
        << a;
    const std::string r = legami_persona(m, "SP-000011");
    EXPECT_TRUE(contiene(r, "16:55 PAP-352 (1a volta); al trasbordo la persona e' ricevuta da un'altra ditta e sale sulla scheda A alle 16:40.\n")) << r;
    EXPECT_TRUE(contiene(r, "non controllabile: la persona arriva da un'altra ditta: l'ora al centro non e' sulle nostre schede.\n")) << r;
    EXPECT_TRUE(contiene(r, "con un'altra ditta (azienda non scritta).")) << r;
    const JsonDati j = JsonDati::parse(legami_persona(m, "SP-000010", true));
    const JsonDati& p = j.at("schede").at(0).at("periodi").at(0);
    EXPECT_EQ(p.at("stato"), "altra_ditta");
    EXPECT_EQ(p.at("catena"), JsonDati::parse(R"({"ora_a": "08:21", "scheda_b": null, "altra_ditta": {"azienda": "BETA", "verso": "consegnata"},
        "attesa": null, "limite_committente": null, "limite_ditta": null, "avviso": null})"));
    EXPECT_EQ(p.at("finestra").at("perche"), "altra_ditta");
    EXPECT_EQ(p.at("ora").at("perche"), "altra_ditta");
    EXPECT_EQ(j.at("schede").at(0).at("storia").at(0).at("regole").at(0).at("altra_ditta"), JsonDati::parse(R"({"azienda": "BETA"})"));
    const JsonDati jr = JsonDati::parse(legami_persona(m, "SP-000011", true));
    EXPECT_EQ(jr.at("schede").at(0).at("periodi").at(0).at("catena").at("altra_ditta"),
              JsonDati::parse(R"({"azienda": null, "verso": "ricevuta"})"));
}

// Un giorno con la parte B che non vale (la 4000963 non gira il giovedi'): lo stato resta "catena" (la A vale fino al trasbordo), la B "vale":
// falso con il controllo, la variante e il perche', senza righe, ore ne' attesa; la finestra e l'ora "non controllabile" perche' la parte B non
// vale. Gli altri giorni la B vale (attesa 9). Sabotaggi: la parte B che non vale detta "catena" (che vale) nella finestra; il motivo perso.
TEST(Catena, LegamiPersonaLaParteBCheNonVale) {
    const PacchettoInMemoria m = con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO");
    const std::string a = legami_persona(m, "SP-000010");
    EXPECT_TRUE(contiene(a, "giovedi 2026-09-17: catena con la scheda B, scheda A SCH-4000961-1 versione 1, sale 08:05 PAP-352 (1a volta), scende "
                            "08:21 L-TRASB-PONTE (1a volta); scheda B SCH-4000963-1 (sale a L-TRASB-PONTE, scende a L-CENTRO): la parte B non vale: la "
                            "scheda B SCH-4000963-1 non gira (il calendario della versione o un'interruzione) (K-CTR-238).\n"))
        << a;
    EXPECT_TRUE(contiene(a, "non controllabile: la parte B della catena non vale: l'ora al centro non si sa.\n")) << a;
    EXPECT_TRUE(contiene(a, "non si confrontano (la parte B della catena non vale).\n")) << a;
    EXPECT_TRUE(contiene(a, ": attesa al trasbordo 9 minuti; massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: nessuno.\n")) << a;
    const JsonDati j = JsonDati::parse(legami_persona(m, "SP-000010", true));
    const JsonDati& gi = j.at("schede").at(0).at("periodi").at(2);
    EXPECT_EQ(gi.at("giorno"), "giovedi");
    EXPECT_EQ(gi.at("stato"), "catena");
    // (Il testo del motivo ha ")" seguito da virgolette: la stringa grezza con un delimitatore.)
    EXPECT_EQ(gi.at("catena"), JsonDati::parse(R"j({"ora_a": "08:21", "scheda_b": {"scheda_servizio": "SCH-4000963-1", "versione": null,
        "sale": {"luogo": "L-TRASB-PONTE", "volta": 1, "riga": null, "orario": null}, "scende": {"luogo": "L-CENTRO", "volta": 1, "riga": null,
        "orario": null}, "vale": false, "motivo": {"controllo": "K-CTR-238", "variante": 8,
        "testo": "la scheda B SCH-4000963-1 non gira (il calendario della versione o un'interruzione)"}, "ora_trasbordo": null,
        "ora_centro": null}, "altra_ditta": null, "attesa": null, "limite_committente": null, "limite_ditta": null,
        "avviso": null})j"))
        << gi.dump(2);
    EXPECT_EQ(gi.at("finestra").at("perche"), "parte_b_non_vale");
    EXPECT_EQ(gi.at("ora").at("perche"), "parte_b_non_vale");
}

// kzero orario-visto con la catena: il primo giorno valido non ha l'ora diversa perche' la persona prosegue con (arriva da) un'altra ditta, o
// la parte B non vale: K-ERR-075, niente cambia. Dal K-039 con la scheda B che vale l'ora e' quella della B (qui l'orario della persona e'
// provvisorio: K-ERR-075 per quello; il visto sulla B nelle prove del K-039). Sabotaggio: il visto accettato con l'altra ditta.
TEST(Catena, IlVistoSullOraConLaCatena) {
    const auto visto = [](const PacchettoInMemoria& m, const char* scheda, const char* giorno_settimana, const char* dal) {
        Parametri p = le::par();
        p.scheda = scheda;
        p.giorno = giorno_settimana;
        p.dal = day_from_text(dal);
        return le::errore(m, "orario-visto", p, {"motivo: la famiglia lo sa (inventato)"});
    };
    const PacchettoInMemoria m = il_caso_del_supervisore();
    EXPECT_EQ(visto(m, "SP-000010", "lunedi", "2026-09-14"),
              "K-ERR-075: Il primo giorno valido da --dal, il 2026-09-14, non ha l'ora diversa: l'orario della persona e' quello provvisorio del "
              "committente: l'ora si confronta solo con l'orario della ditta (kzero orario-persona). Da li' in poi nessun lunedi della scheda ha "
              "l'ora diversa. Niente e' cambiato.");
    const PacchettoInMemoria a =
        lega(lega(base(), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}), "SP-000011", "2026-09-14", {ca::kAR + " / altra ditta"});
    EXPECT_TRUE(contiene(visto(a, "SP-000010", "lunedi", "2026-09-14"),
                         "non ha l'ora diversa: la persona prosegue con un'altra ditta: l'ora al centro non e' sulle nostre schede."));
    EXPECT_TRUE(contiene(visto(a, "SP-000011", "lunedi", "2026-09-14"),
                         "non ha l'ora diversa: la persona arriva da un'altra ditta: l'ora al centro non e' sulle nostre schede."));
    const PacchettoInMemoria n = con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO");
    EXPECT_TRUE(contiene(visto(n, "SP-000010", "giovedi", "2026-09-14"),
                         "Il primo giorno valido da --dal, il 2026-09-17, non ha l'ora diversa: la parte B della catena non vale quel giorno: l'ora al "
                         "centro non si sa."));
}

// --- K-039: le prove che mancavano al K-038 (il codice era giusto) -------------------------------------------------------------------------

namespace {
// La base con le schede del K-039 (tests/esempi/k039-orari-b, tests/catena_prove.hpp).
const PacchettoInMemoria& base39() {
    static const PacchettoInMemoria m = ca::con_le_schede_k039(base());
    return m;
}
}  // namespace

// Al ritorno la scheda B SALE al luogo privato porta a porta PAP-354 (il centro della persona PT-000008), usato soltanto dalla parte B: con la
// catena il luogo e' legato e il suo indirizzo va nella sezione dei legati della cassaforte (porta a porta non sensibile, nessun luogo
// sensibile: si vede solo cio' che lega il legame). La prova del K-038 (CentroPrivatoDellaParteBLegato) guarda solo dove la B scende
// all'andata. K-040: PAP-354 e' anche la partenza della versione di SP-000013, quindi e' legato per la versione anche senza la catena; il
// legame si prova da solo con il lato della versione portato su L-CENTRO: senza la catena (solo la A, da Croce a casa) non e' legato, con la
// catena si'. Sabotaggi: della parte B legato solo il luogo dove scende; (K-040) la partenza della versione non guardata.
TEST(Catena, LuogoPrivatoDoveSaleLaParteBLegato) {
    const PacchettoInMemoria spento = le::scheda_nuova(porta_a_porta_spento(base39()), "PT-000008", "", "ritorno", "PAP-354", "casa", "16:00");   // SP-000013
    const PacchettoInMemoria solo_a = lega(spento, "SP-000013", "2026-09-14", {"regola: SCH-4000977-1 / L-TRASB-CROCE -> PAP-353"});
    EXPECT_TRUE(legato(solo_a, "PAP-354"));   // K-040: legato per la versione
    EXPECT_EQ(sezione_dell_indirizzo(solo_a, "Via dei Gelsi"), "legati");
    // Il legame da solo: nessuna versione usa PAP-354 (anche l'andata SP-000012 della stessa persona arriva li').
    const PacchettoInMemoria solo_a_legame = lato_sul_centro(lato_sul_centro(solo_a, "SP-000012"), "SP-000013");
    EXPECT_FALSE(legato(solo_a_legame, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(solo_a_legame, "Via dei Gelsi"), "personali");
    const PacchettoInMemoria catena = lega(
        solo_a, "SP-000013", "2026-09-14", {"regola: SCH-4000977-1 / L-TRASB-CROCE -> PAP-353 / scheda b: SCH-4000976-1 / PAP-354 -> L-TRASB-CROCE"});
    const Package pc = pacchetto(catena);   // il pacchetto resta vivo finche' si usano i puntatori del giorno
    const LinkDay ld = giorno(pc, "SP-000013", "2026-09-14");
    EXPECT_TRUE(ld.chain_complete());
    EXPECT_TRUE(ld.valid_b);
    EXPECT_EQ(ld.wait, 5);   // la B arriva a Croce alle 16:10, la A parte alle 16:15
    EXPECT_TRUE(legato(catena, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(catena, "Via dei Gelsi"), "legati");
    EXPECT_FALSE(legato(catena, "L-TRASB-CROCE"));   // una fermata pubblica resta comune
    EXPECT_FALSE(legato(catena, "L-CENTRO"));
    const PacchettoInMemoria catena_legame = lato_sul_centro(lato_sul_centro(catena, "SP-000012"), "SP-000013");
    EXPECT_TRUE(legato(catena_legame, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(catena_legame, "Via dei Gelsi"), "legati");
    EXPECT_FALSE(legato(catena_legame, "L-CENTRO"));
}

// K-040: la scheda SP-000013 tolta con --tutte (i lati delle due schede della persona portati su L-CENTRO: PAP-354 e' solo dove SALE la parte B
// del legame): PAP-354 resta legato per sempre. Sabotaggio: della parte B ricordato solo il luogo dove scende.
TEST(Catena, DoveSaleLaParteBRicordato) {
    const PacchettoInMemoria spento = le::scheda_nuova(porta_a_porta_spento(base39()), "PT-000008", "", "ritorno", "PAP-354", "casa", "16:00");   // SP-000013
    const PacchettoInMemoria solo_a = lega(spento, "SP-000013", "2026-09-14", {"regola: SCH-4000977-1 / L-TRASB-CROCE -> PAP-353"});
    const PacchettoInMemoria catena = lato_sul_centro(
        lato_sul_centro(lega(solo_a, "SP-000013", "2026-09-14",
                             {"regola: SCH-4000977-1 / L-TRASB-CROCE -> PAP-353 / scheda b: SCH-4000976-1 / PAP-354 -> L-TRASB-CROCE"}),
                        "SP-000012"),
        "SP-000013");
    EXPECT_TRUE(legato(catena, "PAP-354"));   // per il legame
    const PacchettoInMemoria tolta = togli_tutte(catena, "SP-000013");
    for (const PersonLinks& l : pacchetto(tolta).person_links) EXPECT_NE(l.card, "SP-000013");
    EXPECT_EQ(ricordati(tolta), (std::vector<Code>{"PAP-353", "PAP-354"}));
    EXPECT_TRUE(legato(tolta, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(tolta, "Via dei Gelsi"), "legati");
}

// La proposta offre la scheda B che passa dal trasbordo alla STESSA ora della A (attesa 0, nessun margine: D1 del K-038), prima delle altre
// (in ordine di attesa): all'andata la 4000973 al Ponte alle 08:21, come la A; al ritorno la 4000974 al Ponte alle 16:40, quando parte la A.
// Sabotaggi: all'andata la B alla stessa ora della A scartata (confronto stretto); lo stesso al ritorno.
TEST(Catena, LaPropostaConAttesaZero) {
    const PacchettoInMemoria m = con_le_a(base39());
    const JsonDati x = proposta_di(m, "2026-09-14", "SP-000010");
    ASSERT_FALSE(x.is_null());
    EXPECT_EQ(schede_b(x, "lunedi"), (std::vector<std::string>{"SCH-4000973-1", "SCH-4000962-1", "SCH-4000972-1", "SCH-4000963-1", "SCH-4000975-1"}));
    EXPECT_EQ(schede_b(x, "giovedi"), (std::vector<std::string>{"SCH-4000973-1", "SCH-4000962-1", "SCH-4000972-1", "SCH-4000975-1"}));
    const JsonDati& a = x.at("giorni").at(0).at("catena");
    EXPECT_EQ(a.at("ora_a"), "08:21");
    EXPECT_EQ(a.at("schede_b").at(0).at("ora_trasbordo"), "08:21");
    EXPECT_EQ(a.at("schede_b").at(0).at("ora_centro"), "08:48");
    EXPECT_EQ(a.at("schede_b").at(0).at("attesa_minuti"), 0);
    const JsonDati y = proposta_di(m, "2026-09-14", "SP-000011");
    ASSERT_FALSE(y.is_null());
    for (const char* d : {"lunedi", "mercoledi", "giovedi"})
        EXPECT_EQ(schede_b(y, d), (std::vector<std::string>{"SCH-4000974-1", "SCH-4000968-1"})) << d;
    const JsonDati& r = y.at("giorni").at(0).at("catena");
    EXPECT_EQ(r.at("ora_a"), "16:40");
    EXPECT_EQ(r.at("schede_b").at(0).at("ora_trasbordo"), "16:40");
    EXPECT_EQ(r.at("schede_b").at(0).at("ora_centro"), "16:15");
    EXPECT_EQ(r.at("schede_b").at(0).at("attesa_minuti"), 0);
    // La B con attesa 0 si conferma.
    const auto ok = le::passo(m, "conferma-legami", le::par_legame("", "2026-09-14"),
                              {"SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000973-1 / L-TRASB-PONTE / 1 -> "
                               "L-CENTRO / 1",
                               "SP-000011: SCH-4000967-1 / L-TRASB-PONTE / 1 -> PAP-352 / 1 / giovedi / scheda b: SCH-4000974-1 / L-CENTRO / 1 -> "
                               "L-TRASB-PONTE / 1"});
    const Package p = pacchetto(ok.m);
    EXPECT_EQ(giorno(p, "SP-000010", "2026-09-17").wait, 0);
    EXPECT_EQ(giorno(p, "SP-000011", "2026-09-17").wait, 0);
}

// La conferma rifiuta la riga con la scheda B che sale a un'altra volta del trasbordo: la 4000975 passa due volte dal Ponte (08:10 e 08:30);
// candidata e' solo la 2a volta (la 1a e' prima della A, 08:21). La proposta la offre con la 2a volta; la riga con la 1a volta e' rifiutata
// (K-ERR-074, niente cambia), quella con la 2a si conferma. Sabotaggio: la candidata riconosciuta dal solo luogo, senza la volta.
TEST(Catena, ConfermaRifiutaLAltraVoltaDelTrasbordo) {
    const PacchettoInMemoria m = con_le_a(base39());
    const JsonDati x = proposta_di(m, "2026-09-14", "SP-000010");
    ASSERT_FALSE(x.is_null());
    int viste = 0;
    for (const JsonDati& b : x.at("giorni").at(0).at("catena").at("schede_b"))
        if (b.at("scheda") == "SCH-4000975-1") {
            ++viste;
            EXPECT_EQ(b.at("sale").at("volta"), 2);
            EXPECT_EQ(b.at("ora_trasbordo"), "08:30");
        }
    EXPECT_EQ(viste, 1);
    const std::string riga = "SP-000010: SCH-4000961-1 / PAP-352 / 1 -> L-TRASB-PONTE / 1 / giovedi / scheda b: SCH-4000975-1 / L-TRASB-PONTE / ";
    const std::string e = le::errore(m, "conferma-legami", le::par_legame("", "2026-09-14"), {riga + "1 -> L-CENTRO / 1"});
    EXPECT_TRUE(contiene(e, "K-ERR-074: ")) << e;
    EXPECT_TRUE(contiene(e, "la scheda B SCH-4000975-1 L-TRASB-PONTE -> L-CENTRO non e' una candidata")) << e;
    const auto ok = le::passo(m, "conferma-legami", le::par_legame("", "2026-09-14"), {riga + "2 -> L-CENTRO / 1"});
    const Package p = pacchetto(ok.m);   // il pacchetto resta vivo finche' si usano i puntatori del giorno
    const LinkDay ld = giorno(p, "SP-000010", "2026-09-17");
    ASSERT_EQ(ld.chain, LinkChain::PartB);
    ASSERT_TRUE(ld.rule && ld.rule->part_b);
    EXPECT_EQ(ld.rule->part_b->board.occurrence, 2);
    EXPECT_EQ(ld.wait, 9);
}

// K-CTR-244 con due catene sulla stessa scheda B che salgono a due volte diverse del trasbordo (la 4000975 al Ponte la 1a e la 2a volta): sono
// legami diversi. Le stesse volte no. Due schede persona della stessa persona (PT-000007) per l'andata. Sabotaggio: la volta della parte B
// non guardata nel confronto.
TEST(Catena, DueCateneSullaStessaBADueVolte) {
    PacchettoInMemoria m = le::scheda_nuova(base39(), "PT-000007", "", "andata", "casa", "L-CENTRO", "08:45");   // SP-000013
    m = lega(m, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", "SCH-4000975-1 / L-TRASB-PONTE / 2 -> L-CENTRO")});
    const auto con = [&](const std::string& riga) { return problemi(lega(m, "SP-000013", "2026-09-14", {riga}), {Check::LinkTwoLinks}); };
    EXPECT_EQ(con(ca::con_b(ca::kA, "", "SCH-4000975-1 / L-TRASB-PONTE / 2 -> L-CENTRO")).size(), 0u);
    const std::vector<std::string> v = con(ca::con_b(ca::kA, "", "SCH-4000975-1 / L-TRASB-PONTE / 1 -> L-CENTRO"));
    EXPECT_TRUE(uno_con(v, "K-CTR-244")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "schede persona SP-000010, SP-000013")) << tutti(v);
}

// =====================================================================================================================================
// K-039, punto 1: le finestre del centro, l'ora diversa e il visto sull'ora sulla scheda B della catena. Nei giorni con la catena sulla
// scheda B che vale (e la persona con la nostra ditta o "da decidere") l'ora al centro e' quella della riga della scheda B nel luogo che
// conta: all'andata dove la persona scende dalla B, al ritorno dove sale. Una sola strada (kzero::link_time_card) per le finestre, l'ora
// diversa, il visto, kzero orario-visto e kzero legami-persona. I cambi d'orario del centro Il Faro solo qui (P9: le prove del K-038 restano
// sui loro dati).
// =====================================================================================================================================

namespace {

// Il centro Il Faro (SC-CENTRO) nella copia del K-039: apre alle "inizio", chiude alle "fine", "arrivo entro" (vuoto: nessuno), il tipo.
PacchettoInMemoria centro(const PacchettoInMemoria& m, const char* inizio, const char* fine, const char* entro = "", const char* tipo = "diurno") {
    return cambia(m, "scuole.json", [&](JsonDati& d) {
        for (JsonDati& s : d.at("scuole"))
            if (s.at("codice") == "SC-CENTRO") {
                JsonDati& o = s["orari"][0];
                o["inizio"] = inizio;
                o["fine"] = fine;
                if (*entro) o["arrivo_entro"] = entro;
                else o.erase("arrivo_entro");
                s["tipo_centro"]["valore"] = tipo;
            }
    });
}
// L'orario della ditta di una scheda persona, dal "dal" (kzero orario-persona).
PacchettoInMemoria orario(const PacchettoInMemoria& m, const char* scheda, const std::vector<std::string>& righe, const char* dal = "2026-09-14") {
    Parametri p = le::par();
    p.scheda = scheda;
    p.dal = day_from_text(dal);
    return le::passo(m, "orario-persona", p, righe).m;
}
// La catena sulla B tutti i giorni: SP-000010 (andata) con la 4000962 al centro alle 08:50, SP-000011 (ritorno) con la 4000968 dal centro
// alle 16:10, sulla base "m".
PacchettoInMemoria catene(const PacchettoInMemoria& m) {
    return lega(lega(m, "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", kB962)}), "SP-000011", "2026-09-14", {ca::con_b(ca::kAR, "", kB968)});
}
// Il caso del supervisore sulla copia del K-039: il centro dalle 08:30 alle 16:15 (senza "arrivo entro": all'andata la regola e' dalle 08:30
// alle 09:00, al ritorno dalle 15:45 alle 16:15), le catene e l'orario della ditta confermato (08:45 e 16:00): la B arriva alle 08:50 e parte
// alle 16:10, dentro la regola e diverse dall'orario della ditta.
const PacchettoInMemoria& orari39() {
    static const PacchettoInMemoria m = [] {
        PacchettoInMemoria x = catene(centro(base39(), "08:30", "16:15"));
        x = orario(x, "SP-000010", {"tutti: confermato"});
        return orario(x, "SP-000011", {"tutti: confermato"});
    }();
    return m;
}
const std::initializer_list<Check> kOra = {Check::LinkTimeDifferent};
const std::initializer_list<Check> kFinestre = {Check::WindowOutsideHard, Check::WindowCompanyOutsideRule};
// I problemi di quei controlli di una scheda persona.
std::vector<std::string> della(const std::vector<std::string>& v, const std::string& scheda) {
    std::vector<std::string> out;
    for (const std::string& x : v)
        if (contiene(x, "Scheda persona " + scheda + ":") || contiene(x, "Scheda persona " + scheda + " ")) out.push_back(x);
    return out;
}
// La finestra e l'ora di un giorno (nucleo).
LinkWindow finestra_del_giorno(const Package& p, const char* scheda, const char* d) {
    const Index idx(p);
    for (const PersonCard& c : p.person_cards)
        if (c.code == scheda) return link_window_on(p, idx, c, giorno(p, scheda, d), g(d));
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}
// La scheda dell'ora di un giorno (nucleo: kzero::link_time_card).
struct OraDelGiorno {
    std::string scheda, luogo, riga;
    int volta = 0;
    bool b = false;
};
std::optional<OraDelGiorno> ora_del_giorno(const PacchettoInMemoria& m, const char* scheda, const char* d) {
    const Package p = pacchetto(m);
    const std::optional<LinkTimeCard> x = link_time_card(giorno(p, scheda, d));
    if (!x) return std::nullopt;
    const CardStop& s = x->card_version->card.stops[x->row];
    return OraDelGiorno{x->card->code, x->passage.place, s.place + " " + text_from_minutes(s.time), x->passage.occurrence, x->part_b};
}
// kzero orario-visto.
Parametri par_visto(const char* scheda, const char* giorno_settimana, const char* dal, bool togliere = false) {
    Parametri p = le::par();
    p.scheda = scheda;
    p.giorno = giorno_settimana;
    p.dal = day_from_text(dal);
    p.togli = togliere;
    return p;
}
const char* kMotivo = "motivo: la famiglia preferisce cosi' (inventato)";
PacchettoInMemoria visto(const PacchettoInMemoria& m, const char* scheda, const char* giorno_settimana, const char* dal) {
    return le::passo(m, "orario-visto", par_visto(scheda, giorno_settimana, dal), {kMotivo}).m;
}
std::string errore_visto(const PacchettoInMemoria& m, const char* scheda, const char* giorno_settimana, const char* dal) {
    return le::errore(m, "orario-visto", par_visto(scheda, giorno_settimana, dal), {kMotivo});
}
// Lo stato dei visti (nucleo: time_seen_states), in una riga: "lunedi 2026-09-14: vale", "finito 2026-11-02 (esito n)", "chiuso ...".
std::string stato_visto(const PacchettoInMemoria& m, const char* scheda, std::size_t i = 0) {
    const Package p = pacchetto(m);
    const Index idx(p);
    const PointsCalendar cal(p, idx);
    for (const PersonCard& c : p.person_cards) {
        if (c.code != scheda) continue;
        const std::vector<TimeSeenState> v = time_seen_states(p, idx, cal, c);
        if (i >= v.size()) return "(nessun visto)";
        const TimeSeenState& x = v[i];
        std::string t = std::string(person_weekday_name(x.seen->day)) + " " + text_from_day(x.seen->from) + ": ";
        if (x.end == TimeSeenEnd::CardGone) return t + "scheda tolta";
        if (x.end_day) return t + "finito " + text_from_day(*x.end_day) + " (esito " + std::to_string(static_cast<int>(x.end_outcome)) + ")";
        if (x.closed_from) return t + "chiuso " + text_from_day(*x.closed_from);
        return t + "vale";
    }
    throw std::logic_error(std::string("scheda persona che non c'e': ") + scheda);
}
std::string esito_n(LinkTimeOutcome o) { return "(esito " + std::to_string(static_cast<int>(o)) + ")"; }
// L'elenco visti_ora della scheda persona nel file.
JsonDati visti_nel_file(const PacchettoInMemoria& m, const char* scheda) {
    const JsonDati d = JsonDati::parse(m.file.at("schede_persona.json"));
    for (const JsonDati& c : d.at("schede"))
        if (c.at("codice") == scheda) return c.contains("visti_ora") ? c.at("visti_ora") : JsonDati::array();
    return JsonDati::array();
}
// Quanti problemi di "o" contengono tutti i testi "x".
std::size_t con(const std::vector<std::string>& o, std::initializer_list<const char*> x) {
    return static_cast<std::size_t>(std::count_if(o.begin(), o.end(), [&](const std::string& t) {
        return std::all_of(x.begin(), x.end(), [&](const char* y) { return contiene(t, y); });
    }));
}
// Una versione nuova della 4000962 del committente con le fermate "fermate" (e la scuola dell'intestazione "scuola", se scritta), letta il
// "presa" e scelta dal "dal" (come ca::con_la_versione_nuova_962).
PacchettoInMemoria con_la_962(const PacchettoInMemoria& m, const std::vector<std::vector<std::string>>& fermate, const char* presa, const char* dal,
                              const char* scuola = "") {
    kzero::prove::schede::Fogli f = ca::fogli_k038("");
    for (auto& x : f.schede)
        if (x.at(0) == "4000962 / 1" && *scuola) x.at(3) = scuola;
    kzero::prove::schede::Righe altre;
    for (const auto& x : f.fermate)
        if (x.at(0) != "4000962 / 1") altre.push_back(x);
    for (const auto& x : fermate) altre.push_back(x);
    f.fermate = altre;
    const Lettura l = kzero::prove::persone::lettura(m);
    const Index idx(l.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead r = read_cards(CardTables{kzero::prove::schede::tabella(f.schede), kzero::prove::schede::tabella(f.fermate), kzero::prove::schede::tabella(f.date), {}}, *pr, idx, false);
    for (const CardRead& c : r.cards)
        if (c.fault) throw std::logic_error("scheda di prova che non si legge: " + c.nr + " (variante " + std::to_string(static_cast<int>(*c.fault)) + ")");
    DateChoices scelte;
    scelte.by_nr[card_nr_key("4000962 / 1", *pr)] = DateChoice{DateChoice::Kind::Date, *day_from_text(dal)};
    const CardsMerge x = merge_cards(l.pacchetto, *pr, "CT-SCU", *day_from_text(presa), "schede di dopo (prova)", scelte, r);
    namespace sc = kzero::api::schede;
    return kzero::prove::ditta::da_lettura(
        sc::con_conti(sc::con_documenti(l, sc::documenti_dopo(l, x.cards, l.pacchetto.removed_cards, x.added, x.removed, x.cuts, x.new_homes))));
}

}  // namespace

// --- La scheda dell'ora (una sola strada) -------------------------------------------------------------------------------------------------

// kzero::link_time_card: con la catena sulla B che vale, la scheda B e la sua riga nel luogo che conta (all'andata dove la persona scende dalla
// B, al ritorno dove sale); senza il completamento, con l'altra ditta o nei giorni in cui la parte B non vale nessuna scheda (l'ora al centro
// non e' su una nostra scheda). Sabotaggi: la riga di B al trasbordo (andata; ritorno); la scheda A nei giorni della catena.
TEST(Catena, LaSchedaDellOra) {
    const std::optional<OraDelGiorno> a = ora_del_giorno(orari39(), "SP-000010", "2026-09-14");
    ASSERT_TRUE(a.has_value());
    EXPECT_EQ(a->scheda, "SCH-4000962-1");
    EXPECT_EQ(a->luogo, "L-CENTRO");
    EXPECT_EQ(a->volta, 1);
    EXPECT_EQ(a->riga, "L-CENTRO 08:50");
    EXPECT_TRUE(a->b);
    const std::optional<OraDelGiorno> r = ora_del_giorno(orari39(), "SP-000011", "2026-09-14");
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(r->scheda, "SCH-4000968-1");
    EXPECT_EQ(r->luogo, "L-CENTRO");
    EXPECT_EQ(r->riga, "L-CENTRO 16:10");
    EXPECT_TRUE(r->b);
    // Nessuna scheda dell'ora: da completare, altra ditta, la parte B che non vale (la 4000963 non gira il giovedi'; il lunedi' si').
    EXPECT_FALSE(ora_del_giorno(con_le_a(base39()), "SP-000010", "2026-09-14").has_value());
    EXPECT_FALSE(ora_del_giorno(lega(base39(), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}), "SP-000010", "2026-09-14").has_value());
    const PacchettoInMemoria n = con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO", base39());
    EXPECT_FALSE(ora_del_giorno(n, "SP-000010", "2026-09-17").has_value());
    ASSERT_TRUE(ora_del_giorno(n, "SP-000010", "2026-09-14").has_value());
    EXPECT_EQ(ora_del_giorno(n, "SP-000010", "2026-09-14")->riga, "L-CENTRO 08:45");
}

// --- L'ora diversa sulla scheda B (K-CTR-245 varianti 2 e 3) ----------------------------------------------------------------------

// Il caso del supervisore: l'orario della ditta 08:45 e la B al centro alle 08:50: K-CTR-245 variante 2 (andata) sulla scheda B, con la scheda
// A e la scheda B nel messaggio; al ritorno la B parte alle 16:10, la ditta 16:00: variante 3. Dentro la regola: nessuna finestra. Senza la
// catena gli avvisi non cambiano di una lettera (le prove del K-037). Sabotaggi: l'ora confrontata con quella della A (al trasbordo); le
// finestre sulla riga di B al trasbordo (andata; ritorno); K-CTR-245 con il passaggio della A nella chiave o nel messaggio.
TEST(Catena, OraDiversaSullaSchedaB) {
    const std::vector<std::string> o = problemi(orari39(), kOra);
    const std::vector<std::string> a = della(o, "SP-000010");
    ASSERT_EQ(a.size(), 1u) << tutti(o);
    EXPECT_EQ(a[0].substr(0, a[0].find(" (il primo")),
              "K-CTR-245 v2: Scheda persona SP-000010: 105 viaggi all'andata con l'ora della scheda B SCH-4000962-1 della catena con la scheda A "
              "SCH-4000961-1 diversa dall'orario della ditta")
        << a[0];
    EXPECT_TRUE(contiene(a[0], ": al passaggio L-CENTRO (1a volta) della scheda B, dove la persona scende, la scheda B dice 08:50, l'orario della "
                               "ditta e' 08:45. Scegliere l'orario della ditta (kzero orario-persona), chiedere un'altra ora al committente, "
                               "completare il legame con un'altra scheda B (kzero proponi-legami) o, se va bene cosi', dare il visto sull'ora "
                               "(kzero orario-visto: vale fino al primo cambio)."))
        << a[0];
    EXPECT_FALSE(contiene(a[0], "L-TRASB-PONTE")) << a[0];
    const std::vector<std::string> r = della(o, "SP-000011");
    ASSERT_EQ(r.size(), 1u) << tutti(o);
    EXPECT_EQ(r[0].substr(0, r[0].find(" (il primo")),
              "K-CTR-245 v3: Scheda persona SP-000011: 105 viaggi al ritorno con l'ora della scheda B SCH-4000968-1 della catena con la scheda A "
              "SCH-4000967-1 diversa dall'orario della ditta")
        << r[0];
    EXPECT_TRUE(contiene(r[0], ": al passaggio L-CENTRO (1a volta) della scheda B, dove la persona sale, la scheda B dice 16:10, l'orario della "
                               "ditta e' 16:00."))
        << r[0];
    // Dentro la regola del centro: nessun avviso delle finestre, l'esito "dentro" sulla B.
    EXPECT_TRUE(della(problemi(orari39(), kFinestre), "SP-000010").empty()) << tutti(problemi(orari39(), kFinestre));
    EXPECT_TRUE(della(problemi(orari39(), kFinestre), "SP-000011").empty()) << tutti(problemi(orari39(), kFinestre));
    const Package p = pacchetto(orari39());
    EXPECT_EQ(finestra_del_giorno(p, "SP-000010", "2026-09-14").outcome, LinkWindowOutcome::Inside);
    EXPECT_EQ(finestra_del_giorno(p, "SP-000011", "2026-09-14").outcome, LinkWindowOutcome::Inside);
    EXPECT_EQ(link_time_outcome(finestra_del_giorno(p, "SP-000010", "2026-09-14")), LinkTimeOutcome::Different);
    // I parametri: la scheda B e il passaggio della B.
    const Lettura l = le::lettura(orari39());
    int visti = 0;
    for (const Problem& x : check_package(l.pacchetto)) {
        if (x.check != Check::LinkTimeDifferent) continue;
        bool b = false, centro_ = false, ponte = false;
        for (const Param& q : x.params) {
            if (q.name == "scheda_b") b = true;
            if (q.text.find("L-CENTRO") != std::string::npos) centro_ = true;
            if (q.text.find("L-TRASB-PONTE") != std::string::npos) ponte = true;
        }
        if (!b) continue;
        ++visti;
        EXPECT_TRUE(centro_);
        EXPECT_FALSE(ponte);
    }
    EXPECT_GT(visti, 0);
}

// La stessa scheda A con due schede B in giorni diversi: due avvisi (scheda A + scheda B nella chiave), anche con le stesse ore (la 4000962 il
// lunedi' e il mercoledi', la 4000972 il giovedi': 08:50 tutte e due); con la stessa B tutti i giorni uno solo (OraDiversaSullaSchedaB). Nei
// giorni con K-CTR-246 (la 4000964 passa dal trasbordo prima della A) le finestre e l'ora sulla B si controllano lo stesso. Sabotaggio: il
// raggruppamento per la sola scheda A.
TEST(Catena, DueSchedeBInGiorniDiversi) {
    PacchettoInMemoria m = lega(orari39(), "SP-000010", "2026-09-14",
                                {ca::con_b(ca::kA, "lunedi, mercoledi", kB962), ca::con_b(ca::kA, "giovedi", "SCH-4000972-1 / L-TRASB-PONTE -> L-CENTRO")});
    std::vector<std::string> o = della(problemi(m, kOra), "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-245 v2", "scheda B SCH-4000962-1", "giorni: lunedi, mercoledi)", "la scheda B dice 08:50"}), 1u) << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-245 v2", "scheda B SCH-4000972-1", "giorni: giovedi)", "la scheda B dice 08:50"}), 1u) << tutti(o);
    // Il mercoledi' la 4000964 (08:15 al trasbordo, prima della A; al centro alle 08:35): K-CTR-246 e l'ora sulla B.
    m = lega(orari39(), "SP-000010", "2026-09-14",
             {ca::con_b(ca::kA, "lunedi, giovedi", kB962), ca::con_b(ca::kA, "mercoledi", "SCH-4000964-1 / L-TRASB-PONTE -> L-CENTRO")});
    o = della(problemi(m, kOra), "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"scheda B SCH-4000964-1", "giorni: mercoledi)", "la scheda B dice 08:35"}), 1u) << tutti(o);
    EXPECT_TRUE(uno_con(problemi(m, {Check::LinkChainBBeforeA}), "Scheda persona SP-000010")) << tutti(problemi(m, {Check::LinkChainBBeforeA}));
}

// Nei giorni "da decidere" l'ora sulla B si conta come sulla A (si'); nei giorni di un'altra ditta e in quelli in cui la parte B non vale no
// (restano "non controllabile", con il loro perche'). Sabotaggi: l'esito della B nei giorni da decidere contato diversamente dalla A; le
// finestre controllate con l'altra ditta o con la parte B che non vale.
TEST(Catena, SoloNeiGiorniInCuiLaBConta) {
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2027-01-11");
    const PacchettoInMemoria m = le::passo(orari39(), "chi-fa-viaggio", p, {"lunedi: altra Autolinee Esterne (inventata)", "mercoledi: da decidere"}).m;
    const std::vector<std::string> o = della(problemi(m, kOra), "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    // 105 viaggi tolti i 20 lunedi' dal 2027-01-11 (un'altra ditta); i mercoledi' da decidere contati.
    EXPECT_TRUE(contiene(o[0], "K-CTR-245 v2: Scheda persona SP-000010: 85 viaggi all'andata con l'ora della scheda B SCH-4000962-1")) << o[0];
    const Package k = pacchetto(m);
    EXPECT_EQ(finestra_del_giorno(k, "SP-000010", "2027-01-11").outcome, LinkWindowOutcome::None);       // un'altra ditta fa il viaggio
    EXPECT_EQ(finestra_del_giorno(k, "SP-000010", "2027-01-13").outcome, LinkWindowOutcome::Inside);     // da decidere: contato
    EXPECT_EQ(link_time_outcome(finestra_del_giorno(k, "SP-000010", "2027-01-13")), LinkTimeOutcome::Different);
    // L'altra ditta al trasbordo e la parte B che non vale: non controllabili, nessun avviso.
    const PacchettoInMemoria x = orario(lega(centro(base39(), "08:30", "16:15", "08:45"), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}),
                                        "SP-000010", {"tutti: confermato"});
    const LinkWindow wx = finestra_del_giorno(pacchetto(x), "SP-000010", "2026-09-14");
    EXPECT_EQ(wx.outcome, LinkWindowOutcome::ToComplete);
    EXPECT_EQ(wx.chain, LinkChainReason::OtherCompany);
    EXPECT_EQ(link_time_outcome(wx), LinkTimeOutcome::OtherCompany);
    EXPECT_TRUE(della(problemi(x, kOra), "SP-000010").empty());
    EXPECT_TRUE(della(problemi(x, kFinestre), "SP-000010").empty());
    // La 4000963 il lunedi' al centro alle 08:45 (sulla B: uguale all'orario della persona); il giovedi' non gira: la parte B non vale.
    const PacchettoInMemoria n = con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO", centro(base39(), "08:30", "16:15"));
    const LinkWindow wn = finestra_del_giorno(pacchetto(n), "SP-000010", "2026-09-17");
    EXPECT_EQ(wn.outcome, LinkWindowOutcome::ToComplete);
    EXPECT_EQ(wn.chain, LinkChainReason::PartBNotValid);
    EXPECT_EQ(link_time_outcome(wn), LinkTimeOutcome::PartBNotValid);
    EXPECT_EQ(finestra_del_giorno(pacchetto(n), "SP-000010", "2026-09-14").outcome, LinkWindowOutcome::Same);
}

// --- Le finestre sulla scheda B (K-CTR-219 variante 3, K-CTR-220 varianti 4 e 5) ---------------------------------------------------

// Fuori dall'orario del centro sulla B: il centro apre alle 08:55 (la B arriva alle 08:50) e chiude alle 16:05 (la B parte alle 16:10):
// K-CTR-219 variante 3, all'andata e al ritorno, con la scheda A e la scheda B. Nessuna deroga lo ammette. Sabotaggio: il bordo duro ignorato
// sulla B; le finestre ancora "non controllabili" con la catena sulla B.
TEST(Catena, FuoriDallOrarioDelCentroSullaSchedaB) {
    const PacchettoInMemoria m = catene(centro(base39(), "08:55", "16:05"));
    const std::vector<std::string> o = problemi(m, {Check::WindowOutsideHard});
    const std::vector<std::string> a = della(o, "SP-000010");
    EXPECT_EQ(con(a, {"K-CTR-219 v3: Scheda persona SP-000010: ", " con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 "
                                                                 "fuori dall'orario del centro",
                      ": la scheda B arriva (andata) o parte (ritorno) prima dell'apertura o dopo la chiusura. Nessuna deroga lo ammette e il "
                      "calcolo non usa mai quell'ora: chiedere al committente o completare il legame con un'altra scheda B (kzero proponi-legami)."}),
              1u)
        << tutti(o);
    EXPECT_EQ(con(della(o, "SP-000011"), {"K-CTR-219 v3: Scheda persona SP-000011: ", "scheda B SCH-4000968-1 della catena con la scheda A SCH-4000967-1"}),
              1u)
        << tutti(o);
    EXPECT_EQ(finestra_del_giorno(pacchetto(m), "SP-000010", "2026-09-14").outcome, LinkWindowOutcome::OutsideHard);
    EXPECT_EQ(finestra_del_giorno(pacchetto(m), "SP-000011", "2026-09-14").outcome, LinkWindowOutcome::OutsideHard);
}

// K-CTR-219 variante 0 accanto alla catena: l'orario della ditta confermato alle 08:45, poi il centro apre alle 08:50. L'orario della ditta e'
// fuori dall'orario del centro (variante 0, l'avviso di sempre, K-032); la scheda B arriva alle 08:50, all'apertura: e' dentro, nessuna
// variante 3. Le due ore si controllano ognuna per conto suo. Sabotaggio: l'orario della ditta controllato senza il bordo duro.
TEST(Catena, LOrarioDellaDittaFuoriConLaSchedaBDentro) {
    const PacchettoInMemoria m = centro(orari39(), "08:50", "16:15");
    const std::vector<std::string> o = della(problemi(m, {Check::WindowOutsideHard}), "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-219 v0: Scheda persona SP-000010: ", " della ditta con l'orario fuori dall'orario del centro"}), 1u) << tutti(o);
    EXPECT_NE(finestra_del_giorno(pacchetto(m), "SP-000010", "2026-09-14").outcome, LinkWindowOutcome::OutsideHard);
    EXPECT_TRUE(della(problemi(m, {Check::WindowOutsideHard}), "SP-000011").empty());
}

// K-CTR-220 variante 0 accanto alla catena: l'orario della ditta confermato alle 08:45, poi il centro vuole l'arrivo entro le 08:40. Fuori
// dalla regola senza deroga sono sia l'orario della ditta (variante 0, l'avviso di sempre, K-032) sia l'ora della scheda B, le 08:50
// (variante 4): due avvisi, ognuno con la sua ora. Sabotaggio: la variante 0 taciuta.
TEST(Catena, LOrarioDellaDittaELaSchedaBFuoriDallaRegola) {
    const PacchettoInMemoria m = centro(orari39(), "08:30", "16:15", "08:40");
    const std::vector<std::string> o = della(problemi(m, {Check::WindowCompanyOutsideRule}), "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-220 v0: Scheda persona SP-000010: ", " della ditta con l'orario fuori dalla regola del centro (o dal bordo della ditta) e "
                                                                  "senza una deroga"}),
              1u)
        << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-220 v4: Scheda persona SP-000010: ", "scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 fuori dalla "
                                                                  "regola del centro e senza una deroga"}),
              1u)
        << tutti(o);
}

// P2 dell'arbitro: nei giorni bloccati (qui l'arrivo di SP-000010 scritto come testo: il luogo della persona non si controlla, il legame e la
// catena contano) la riga della scheda B non e' nel luogo che conta: "luogo diverso", non controllabile e senza avvisi, come per la A (prova
// FinestreScheda.NonControllabileConIlPerche). Sabotaggio: il luogo che conta non guardato sulla scheda B.
TEST(Catena, LuogoDiversoSullaSchedaBNeiGiorniBloccati) {
    const PacchettoInMemoria d = cambia(orari39(), "schede_persona.json", [](JsonDati& x) {
        for (JsonDati& s : x.at("schede"))
            if (s.at("codice") == "SP-000010") s["versioni"][0]["scheda"]["arrivo"] = JsonDati{{"tipo", "testo"}, {"testo", "Laboratorio (inventato)"}};
    });
    const std::optional<OraDelGiorno> o = ora_del_giorno(d, "SP-000010", "2026-09-14");
    ASSERT_TRUE(o.has_value());   // la catena sulla B vale: l'ora e' quella della riga della B al centro
    EXPECT_TRUE(o->b);
    EXPECT_EQ(o->riga, "L-CENTRO 08:50");
    const LinkWindow w = finestra_del_giorno(pacchetto(d), "SP-000010", "2026-09-14");
    EXPECT_EQ(w.outcome, LinkWindowOutcome::OtherPlace);
    EXPECT_EQ(link_time_outcome(w), LinkTimeOutcome::OtherPlace);
    EXPECT_TRUE(della(problemi(d, kOra), "SP-000010").empty()) << tutti(problemi(d, kOra));
    for (const std::string& x : della(problemi(d, kFinestre), "SP-000010")) EXPECT_FALSE(contiene(x, "scheda B")) << x;
}

// Fuori dalla regola sulla B senza deroga (arrivo entro le 08:45, la B alle 08:50): K-CTR-220 variante 4; una deroga del lunedi' dalle 08:46 alle
// 08:55 la copre (dal 2026-10-05 al 2026-11-30), poi e' scaduta: variante 5 dal 2026-12-07. Sabotaggi: la deroga che non copre la B; la
// deroga scaduta detta "senza deroga".
TEST(Catena, FuoriDallaRegolaSullaSchedaB) {
    const PacchettoInMemoria m = orario(catene(centro(base39(), "08:30", "16:15", "08:45")), "SP-000010", {"tutti: confermato"});
    std::vector<std::string> o = della(problemi(m, kFinestre), "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_EQ(o[0].substr(0, o[0].find(" (il primo")),
              "K-CTR-220 v4: Scheda persona SP-000010: 105 viaggi con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 "
              "fuori dalla regola del centro e senza una deroga")
        << o[0];
    EXPECT_TRUE(contiene(o[0], ": serve una deroga (kzero deroga-persona), un'altra ora del committente o un'altra scheda B.")) << o[0];
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-10-05");
    p.al = g("2026-11-30");
    const PacchettoInMemoria d = le::passo(m, "deroga-persona", p,
                                           {"giorni: lunedi", "dalle: 08:46", "alle: 08:55", "motivo: terapia del mattino (inventato)",
                                            "autorizzata da: responsabile del centro (inventato)"})
                                     .m;
    const Package k = pacchetto(d);
    EXPECT_EQ(finestra_del_giorno(k, "SP-000010", "2026-09-28").outcome, LinkWindowOutcome::OutsideRule);
    EXPECT_EQ(finestra_del_giorno(k, "SP-000010", "2026-10-05").outcome, LinkWindowOutcome::Derogated);
    EXPECT_EQ(finestra_del_giorno(k, "SP-000010", "2026-11-30").outcome, LinkWindowOutcome::Derogated);
    EXPECT_EQ(finestra_del_giorno(k, "SP-000010", "2026-12-07").outcome, LinkWindowOutcome::OutsideRule);
    o = della(problemi(d, kFinestre), "SP-000010");
    ASSERT_EQ(o.size(), 2u) << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-220 v4: Scheda persona SP-000010: ", "scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1",
                      "il primo il 2026-09-14"}),
              1u)
        << tutti(o);
    EXPECT_EQ(con(o, {"K-CTR-220 v5: Scheda persona SP-000010: ", "con l'ora della scheda B SCH-4000962-1 della catena con la scheda A SCH-4000961-1 "
                                                                 "fuori dalla regola del centro dopo la fine della sua deroga, scaduta il 2026-11-30",
                      "il primo il 2026-12-07", "giorni: lunedi)", ": rinnovare la deroga (kzero deroga-persona) o chiedere un'altra ora."}),
              1u)
        << tutti(o);
}

// --- K-041, punto 0: le varianti con la scheda B nel JSON di kzero legami-persona (le prove che mancavano al K-039) -------------------

// Punto 0c. L'avviso dell'ora nel JSON di kzero legami-persona con la catena: K-CTR-245 variante 2 all'andata (SP-000010, la B al centro alle
// 08:50, la ditta 08:45) e variante 3 al ritorno (SP-000011, la B dal centro alle 16:10, la ditta 16:00), in ogni periodo, come kzero
// controlla. Sabotaggio: la variante senza il +2 della scheda B (0 e 1).
TEST(Catena, LegamiPersonaLaVarianteDellOraSullaSchedaB) {
    for (const auto& [scheda, variante] : {std::pair<const char*, int>{"SP-000010", 2}, {"SP-000011", 3}}) {
        const JsonDati j = JsonDati::parse(legami_persona(orari39(), scheda, true));
        const JsonDati& per = j.at("schede").at(0).at("periodi");
        ASSERT_FALSE(per.empty()) << j.dump(2);
        for (const JsonDati& x : per) {
            EXPECT_EQ(x.at("stato"), "catena") << x.dump(2);
            EXPECT_EQ(x.at("ora").at("esito"), "diversa") << x.dump(2);
            EXPECT_EQ(x.at("ora").at("sulla_scheda_b"), true) << x.dump(2);
            EXPECT_EQ(x.at("ora").at("avviso"), JsonDati({{"controllo", "K-CTR-245"}, {"variante", variante}})) << x.dump(2);
        }
    }
}

// Punto 0d. L'avviso della finestra nel JSON di kzero legami-persona con la catena: fuori dalla regola sulla B senza deroga K-CTR-220 variante
// 4 (non 2); con la deroga del lunedi' scaduta il 2026-11-30 variante 5 (non 3) il lunedi' 2026-12-07. La variante 5 solo con i dati
// particolari: senza, la deroga e' "riservata" e nessun avviso (come la variante 4). Sabotaggi: la variante 2 al posto della 4; la 3 al posto
// della 5; la deroga mostrata senza i dati particolari.
TEST(Catena, LegamiPersonaLaVarianteDellaFinestraSullaSchedaB) {
    const PacchettoInMemoria m = orario(catene(centro(base39(), "08:30", "16:15", "08:45")), "SP-000010", {"tutti: confermato"});
    const auto finestre = [](const PacchettoInMemoria& k, const char* dal, const char* al, bool particolari) {
        const JsonDati j = JsonDati::parse(le::leggi(
            k, "legami-persona",
            [&](Parametri& p) {
                p.scheda = "SP-000010";
                p.dal = day_from_text(dal);
                p.al = day_from_text(al);
            },
            {true, particolari}, true));
        std::vector<JsonDati> f;
        for (const JsonDati& x : j.at("schede").at(0).at("periodi")) f.push_back(x.at("finestra"));
        return f;
    };
    std::vector<JsonDati> f = finestre(m, "2026-09-14", "2026-09-20", true);
    ASSERT_FALSE(f.empty());
    for (const JsonDati& x : f) {
        EXPECT_EQ(x.at("esito"), "fuori_regola") << x.dump(2);
        EXPECT_EQ(x.at("sulla_scheda_b"), true) << x.dump(2);
        EXPECT_EQ(x.at("deroga"), "nessuna") << x.dump(2);
        EXPECT_EQ(x.at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-220", "variante": 4})")) << x.dump(2);
    }
    for (const JsonDati& x : finestre(m, "2026-09-14", "2026-09-20", false)) {
        EXPECT_EQ(x.at("esito"), "fuori_regola") << x.dump(2);
        EXPECT_EQ(x.at("deroga"), "riservata") << x.dump(2);
        EXPECT_EQ(x.at("avviso"), nullptr) << x.dump(2);
    }
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-10-05");
    p.al = g("2026-11-30");
    const PacchettoInMemoria d = le::passo(m, "deroga-persona", p,
                                           {"giorni: lunedi", "dalle: 08:46", "alle: 08:55", "motivo: terapia del mattino (inventato)",
                                            "autorizzata da: responsabile del centro (inventato)"})
                                     .m;
    // Solo il lunedi' 2026-12-07 (la deroga e' finita il 2026-11-30).
    f = finestre(d, "2026-12-07", "2026-12-07", true);
    ASSERT_EQ(f.size(), 1u);
    EXPECT_EQ(f[0].at("esito"), "fuori_regola") << f[0].dump(2);
    EXPECT_EQ(f[0].at("deroga"), "scaduta") << f[0].dump(2);
    EXPECT_EQ(f[0].at("deroga_al"), "2026-11-30") << f[0].dump(2);
    EXPECT_EQ(f[0].at("avviso"), JsonDati::parse(R"({"controllo": "K-CTR-220", "variante": 5})")) << f[0].dump(2);
    f = finestre(d, "2026-12-07", "2026-12-07", false);
    ASSERT_EQ(f.size(), 1u);
    EXPECT_EQ(f[0].at("deroga"), "riservata") << f[0].dump(2);
    EXPECT_EQ(f[0].at("deroga_al"), nullptr) << f[0].dump(2);
    EXPECT_EQ(f[0].at("avviso"), nullptr) << f[0].dump(2);
}

// Il ritorno al centro di terapie (orario fisso): l'ora della B e' quando arriva il mezzo, non quando la persona parte: "non controllabile"
// (ritorno con l'orario fisso), nessun avviso, anche con l'ora diversa. Come sulla A (K-035).
TEST(Catena, RitornoConLOrarioFissoSullaSchedaB) {
    const PacchettoInMemoria m = orario(catene(centro(base39(), "08:30", "16:15", "", "terapie")), "SP-000011", {"tutti: confermato"});
    const LinkWindow w = finestra_del_giorno(pacchetto(m), "SP-000011", "2026-09-14");
    EXPECT_EQ(w.outcome, LinkWindowOutcome::FixedReturn);
    EXPECT_EQ(link_time_outcome(w), LinkTimeOutcome::FixedReturn);
    EXPECT_TRUE(della(problemi(m, kOra), "SP-000011").empty()) << tutti(problemi(m, kOra));
    EXPECT_TRUE(della(problemi(m, kFinestre), "SP-000011").empty()) << tutti(problemi(m, kFinestre));
}

// --- Il visto sull'ora sulla scheda B ---------------------------------------------------------------------------------------------------

// kzero orario-visto con la catena sulla B: scrive la scheda B, il suo passaggio al centro e le sue ore (non la A ne' il trasbordo), e il visto
// spegne K-CTR-245 il lunedi' (restano il mercoledi' e il giovedi'). Il visto vale finche' niente cambia. Sabotaggi: orario-visto che scrive
// la A o il suo passaggio; il visto che guarda ancora la A; orario-visto che rifiuta la catena sulla B.
TEST(Catena, IlVistoSullaSchedaB) {
    const PacchettoInMemoria m = visto(orari39(), "SP-000010", "lunedi", "2026-09-14");
    const JsonDati v = visti_nel_file(m, "SP-000010");
    ASSERT_EQ(v.size(), 1u) << v.dump(2);
    EXPECT_EQ(v[0].at("scheda_servizio"), "8e3b1d20-28bb-4c5f-9d00-000000000962") << v.dump(2);
    EXPECT_EQ(v[0].at("luogo"), "L-CENTRO");
    EXPECT_EQ(v[0].at("volta"), 1);
    EXPECT_EQ(v[0].at("ora_scheda"), "08:50");
    EXPECT_EQ(v[0].at("orario_ditta"), "08:45");
    EXPECT_EQ(stato_visto(m, "SP-000010"), "lunedi 2026-09-14: vale");
    const std::vector<std::string> o = della(problemi(m, kOra), "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: mercoledi, giovedi)")) << o[0];
    // Al ritorno lo stesso, sulla 4000968 al centro.
    const PacchettoInMemoria r = visto(orari39(), "SP-000011", "giovedi", "2026-09-14");
    EXPECT_EQ(visti_nel_file(r, "SP-000011")[0].at("scheda_servizio"), "8e3b1d20-28bb-4c5f-9d00-000000000968");
    EXPECT_EQ(visti_nel_file(r, "SP-000011")[0].at("ora_scheda"), "16:10");
    EXPECT_TRUE(contiene(della(problemi(r, kOra), "SP-000011").at(0), "giorni: lunedi, mercoledi)"));
}

// Il visto sulla B finisce quando la B cambia, anche con le stesse ore: un'altra scheda B (la 4000972, 08:50); un'altra volta del passaggio al
// centro (una versione nuova della 4000962 che passa due volte dal centro: la 2a alle 08:50); un altro luogo (la scheda persona va alla scuola
// dell'infanzia, la 4000962 anche, alle 08:50). Finisce con l'esito "diversa" e K-CTR-245 torna dal giorno del cambio. Sabotaggi: il visto che
// non finisce quando cambia la scheda B; la volta; il luogo.
TEST(Catena, IlVistoFinisceSeCambiaLaB) {
    const PacchettoInMemoria m = visto(orari39(), "SP-000010", "lunedi", "2026-09-14");
    // a) Un'altra scheda B, con le stesse ore.
    const PacchettoInMemoria s = lega(m, "SP-000010", "2026-11-02", {ca::con_b(ca::kA, "", "SCH-4000972-1 / L-TRASB-PONTE -> L-CENTRO")});
    EXPECT_EQ(stato_visto(s, "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    std::vector<std::string> o = della(problemi(s, kOra), "SP-000010");
    EXPECT_EQ(con(o, {"scheda B SCH-4000972-1", "giorni: lunedi, mercoledi, giovedi)", "il primo il 2026-11-02"}), 1u) << tutti(o);
    // b) Un'altra volta del passaggio al centro (la 4000962 dal 2026-11-02: Ponte 08:25, centro 08:30, Croce 08:40, centro 08:50).
    PacchettoInMemoria v = con_la_962(m,
                                      {{"4000962 / 1", "08:25", "Ponte di Sorgenta, piazzale", "", "#1", "", "", "3,0", ""},
                                       {"4000962 / 1", "08:30", "Centro diurno Il Faro", "", "", "", "", "", ""},
                                       {"4000962 / 1", "08:40", "Croce di Pradello, parcheggio", "", "", "", "", "", ""},
                                       {"4000962 / 1", "08:50", "Centro diurno Il Faro", "", "", "#1", "6,0", "", ""}},
                                      "2026-10-30", "2026-11-02");
    v = lega(v, "SP-000010", "2026-11-02", {ca::con_b(ca::kA, "", "SCH-4000962-1 / L-TRASB-PONTE -> L-CENTRO / 2")});
    ASSERT_TRUE(ora_del_giorno(v, "SP-000010", "2026-11-02").has_value());
    EXPECT_EQ(ora_del_giorno(v, "SP-000010", "2026-11-02")->volta, 2);
    EXPECT_EQ(ora_del_giorno(v, "SP-000010", "2026-11-02")->riga, "L-CENTRO 08:50");
    EXPECT_EQ(stato_visto(v, "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
    o = della(problemi(v, kOra), "SP-000010");
    EXPECT_EQ(con(o, {"L-CENTRO (2a volta)", "giorni: lunedi, mercoledi, giovedi)", "il primo il 2026-11-02"}), 1u) << tutti(o);
    // c) Un altro luogo: dal 2026-11-02 la scheda persona va alla scuola dell'infanzia (L-INFANZIA), la 4000962 anche, alle 08:50.
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-11-02");
    PacchettoInMemoria l = le::passo(m, "cambia-scheda-persona", p, {"arrivo: L-INFANZIA"}).m;
    l = con_la_962(l,
                   {{"4000962 / 1", "08:25", "Ponte di Sorgenta, piazzale", "", "#1", "", "", "3,0", ""},
                    {"4000962 / 1", "08:50", "Scuola infanzia Lagobello", "", "", "#1", "6,0", "", ""}},
                   "2026-10-30", "2026-11-02", "Scuola infanzia Lagobello");
    l = lega(l, "SP-000010", "2026-11-02", {ca::con_b(ca::kA, "", "SCH-4000962-1 / L-TRASB-PONTE -> L-INFANZIA")});
    ASSERT_TRUE(ora_del_giorno(l, "SP-000010", "2026-11-02").has_value());
    EXPECT_EQ(ora_del_giorno(l, "SP-000010", "2026-11-02")->riga, "L-INFANZIA 08:50");
    EXPECT_EQ(stato_visto(l, "SP-000010"), "lunedi 2026-09-14: finito 2026-11-02 " + esito_n(LinkTimeOutcome::Different));
}

// Un visto con le ore della scheda A (scritto prima della catena o a mano: la A al trasbordo alle 08:21) non vale per la B: finisce il primo
// giorno della catena, e K-CTR-245 resta su tutti i giorni. Sabotaggio: il visto sulla A che vale per la B.
TEST(Catena, IlVistoSullaANonValePerLaB) {
    const PacchettoInMemoria m = cambia(visto(orari39(), "SP-000010", "lunedi", "2026-09-14"), "schede_persona.json", [](JsonDati& d) {
        for (JsonDati& c : d.at("schede"))
            if (c.at("codice") == "SP-000010") {
                JsonDati& v = c.at("visti_ora")[0];
                v["scheda_servizio"] = "8e3b1d20-28bb-4c5f-9d00-000000000961";
                v["luogo"] = "L-TRASB-PONTE";
                v["ora_scheda"] = "08:21";
            }
    });
    EXPECT_EQ(stato_visto(m, "SP-000010"), "lunedi 2026-09-14: finito 2026-09-14 " + esito_n(LinkTimeOutcome::Different));
    const std::vector<std::string> o = della(problemi(m, kOra), "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: lunedi, mercoledi, giovedi)")) << o[0];
}

// D2 dell'arbitro: un giorno in cui la parte B non vale (un'interruzione della sola 4000972 il lunedi' 2026-10-19) si salta: non chiude e
// non copre il visto, come un giorno in cui il legame non vale; "altra ditta" resta un cambio che chiude. Sabotaggi: il giorno della parte B
// che non vale che chiude il visto; l'altra ditta che non lo chiude.
TEST(Catena, IlGiornoDellaParteBCheNonValeSiSalta) {
    const auto righe = [](const std::string& file) {
        return kzero::prove::schede::righe_tsv(kzero::prove::elenco_a_mano::leggi_testo(ca::kCartella39 + "/" + file));
    };
    kzero::prove::schede::Fogli f{righe("schede.tsv"), righe("fermate.tsv"), righe("date.tsv"), {{"Nr", "Dal", "Al"}, {"4000972 / 1", "19/10/2026", "19/10/2026"}}};
    for (auto& x : f.schede)
        if (x.at(0) == "4000972 / 1") x.at(16) = "#169";
    PacchettoInMemoria m = kzero::prove::posti::con_tutte_le_schede(base(), f, "2026-09-10");
    m = orario(lega(centro(m, "08:30", "16:15"), "SP-000010", "2026-09-14", {ca::con_b(ca::kA, "", "SCH-4000972-1 / L-TRASB-PONTE -> L-CENTRO")}),
               "SP-000010", {"tutti: confermato"});
    ASSERT_FALSE(ora_del_giorno(m, "SP-000010", "2026-10-19").has_value());   // la parte B non vale
    ASSERT_TRUE(giorno(pacchetto(m), "SP-000010", "2026-10-19").valid);
    const PacchettoInMemoria v = visto(m, "SP-000010", "lunedi", "2026-09-14");
    EXPECT_EQ(stato_visto(v, "SP-000010"), "lunedi 2026-09-14: vale");
    const std::vector<std::string> o = della(problemi(v, kOra), "SP-000010");
    ASSERT_EQ(o.size(), 1u) << tutti(o);
    EXPECT_TRUE(contiene(o[0], "giorni: mercoledi, giovedi)")) << o[0];
    // L'altra ditta dal 2026-10-19 (il lunedi') chiude il visto.
    Parametri p = le::par();
    p.scheda = "SP-000010";
    p.dal = g("2026-10-19");
    const PacchettoInMemoria a = lega(v, "SP-000010", "2026-10-19", {ca::kA + " / altra ditta: BETA"});
    EXPECT_EQ(stato_visto(a, "SP-000010"), "lunedi 2026-09-14: finito 2026-10-19 " + esito_n(LinkTimeOutcome::OtherCompany));
}

// kzero orario-visto accetta i giorni con la catena sulla B che vale solo se l'ora e' diversa; rifiuta (K-ERR-075) l'altra ditta e la parte B
// che non vale (le prove del K-038 qui sopra, Catena.IlVistoSullOraConLaCatena) e l'ora uguale. Sabotaggi: orario-visto che rifiuta la catena
// sulla B; che accetta l'altra ditta.
TEST(Catena, OrarioVistoSullaSchedaB) {
    const auto x = le::passo(orari39(), "orario-visto", par_visto("SP-000010", "mercoledi", "2026-09-14"), {kMotivo});
    EXPECT_TRUE(contiene(x.uscita, "SCH-4000962-1 (la scheda B della catena)")) << x.uscita;
    EXPECT_TRUE(contiene(x.uscita, "L-CENTRO (1a volta)")) << x.uscita;
    EXPECT_FALSE(contiene(x.uscita, "L-TRASB-PONTE")) << x.uscita;
    // L'ora uguale: la 4000963 al centro alle 08:45 il lunedi' (la persona 08:45).
    const PacchettoInMemoria u = orario(con_la_b("SCH-4000963-1 / L-TRASB-PONTE -> L-CENTRO", centro(base39(), "08:30", "16:15")), "SP-000010",
                                        {"tutti: confermato"});
    EXPECT_TRUE(contiene(errore_visto(u, "SP-000010", "lunedi", "2026-09-14"), "K-ERR-075: Il primo giorno valido da --dal, il 2026-09-14, non ha "
                                                                               "l'ora diversa: l'ora della scheda (08:45) e' uguale all'orario della "
                                                                               "ditta."))
        << errore_visto(u, "SP-000010", "lunedi", "2026-09-14");
    EXPECT_TRUE(contiene(errore_visto(u, "SP-000010", "giovedi", "2026-09-14"), "la parte B della catena non vale quel giorno"));
    const PacchettoInMemoria a = orario(lega(centro(base39(), "08:30", "16:15"), "SP-000010", "2026-09-14", {ca::kA + " / altra ditta: BETA"}),
                                        "SP-000010", {"tutti: confermato"});
    EXPECT_TRUE(contiene(errore_visto(a, "SP-000010", "lunedi", "2026-09-14"), "la persona prosegue con un'altra ditta"));
}
