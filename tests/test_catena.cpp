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
    const LinkDay solo_a = giorno(pacchetto(con_le_a(base())), "SP-000010", "2026-09-14");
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
    EXPECT_EQ(j.at("schema_versione"), 6);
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
    // Scritta nel file (schede_persona versione 6).
    const JsonDati f = JsonDati::parse(x.m.file.at("schede_persona.json"));
    EXPECT_EQ(f.at("schema_versione"), 6);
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
    const PersonLinks* l = person_links_of(pacchetto(y.m), "SP-000010");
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
}  // namespace

// Il centro privato della scheda persona SP-000012 (PAP-354, un luogo privato porta a porta) e' dove scende la scheda B: con la catena e' legato
// (tutta la storia, come i luoghi della A, K-034 cambio 10), e il suo indirizzo va nella sezione dei legati della cassaforte: chi ha i soli
// dati personali non lo vede. Senza la catena (solo la A, fino a Croce) no. Sabotaggio: il luogo privato della parte B non legato.
TEST(Catena, CentroPrivatoDellaParteBLegato) {
    const PacchettoInMemoria spento = porta_a_porta_spento(base());
    const PacchettoInMemoria solo_a = lega(spento, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"});
    EXPECT_FALSE(legato(solo_a, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(solo_a, "Via dei Gelsi"), "personali");
    const PacchettoInMemoria catena =
        lega(solo_a, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE / scheda b: SCH-4000971-1 / L-TRASB-CROCE -> PAP-354"});
    EXPECT_TRUE(giorno(pacchetto(catena), "SP-000012", "2026-09-14").chain_complete());
    EXPECT_TRUE(legato(catena, "PAP-354"));
    EXPECT_EQ(sezione_dell_indirizzo(catena, "Via dei Gelsi"), "legati");
    EXPECT_FALSE(legato(catena, "L-TRASB-CROCE"));   // una fermata pubblica resta comune
    // La voce con la catena sostituita da una senza: il luogo resta legato (la storia non sparisce mai).
    const PacchettoInMemoria dopo = lega(catena, "SP-000012", "2026-09-14", {"regola: SCH-4000970-1 / PAP-353 -> L-TRASB-CROCE"});
    EXPECT_TRUE(legato(dopo, "PAP-354"));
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

