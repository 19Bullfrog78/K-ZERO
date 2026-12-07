// K-Zero - prove dei posti liberi per giro (K-028). Dati inventati (tests/esempi/k028-posti, posti_prove.hpp): le nove schede, gli utenti
// della dimostrazione, il limite 15 del servizio 4000911 e il limite 5 del suo 3o giro. Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "controlli_catalogo.hpp"
#include "posti_prove.hpp"

using namespace kzero;
using namespace kzero::api;
using namespace kzero::prove;
using namespace kzero::prove::posti;

namespace {

Day g(const char* t) { return *day_from_text(t); }
const DateRange kSettimana{*day_from_text("2026-11-23"), *day_from_text("2026-11-27")};   // da lunedi' a venerdi'
const Day kLunedi = *day_from_text("2026-11-23"), kMercoledi = *day_from_text("2026-11-25");

// I posti di un giro quel giorno (fallisce se la scheda non gira quel giorno).
struct Giro {
    const SeatsVersion* versione = nullptr;
    const SeatsGiro* giro = nullptr;
    const GiroSeats* posti = nullptr;
};
Giro giro_di(const SeatsReport& r, const char* scheda, int numero, Day d) {
    for (const SeatsVersion& v : r.versions) {
        if (v.card->code != scheda) continue;
        for (const SeatsGiro& sg : v.per_giro) {
            if (sg.giro.number != numero) continue;
            for (const SeatsPeriod& pe : sg.periods)
                if (std::find(pe.days.begin(), pe.days.end(), d) != pe.days.end()) return {&v, &sg, &pe.seats};
        }
    }
    throw std::logic_error(std::string("giro che non c'e': ") + scheda + " " + std::to_string(numero) + " " + text_from_day(d));
}
const SeatsVersion& versione_di(const SeatsReport& r, const char* scheda) {
    for (const SeatsVersion& v : r.versions)
        if (v.card->code == scheda) return v;
    throw std::logic_error(std::string("scheda che non c'e': ") + scheda);
}
SeatsReport posti_di(const Lettura& l, DateRange periodo = kSettimana) { return compute_seats(l.pacchetto, Index(l.pacchetto), periodo); }

// "codice vN: messaggio" dei problemi (tutti visibili, giorni raggruppati).
std::vector<std::string> messaggi(const Lettura& l, std::vector<Problem> v, std::optional<Check> solo = std::nullopt) {
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(std::move(v)))
        if (!solo || p.check == *solo) out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
bool contiene(const std::vector<std::string>& v, const std::string& testo) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& x) { return x.find(testo) != std::string::npos; });
}
std::vector<Problem> controlli(const Lettura& l) {
    std::vector<Problem> v;
    check_seats(l.pacchetto, Index(l.pacchetto), v);
    return v;
}

// Una scheda fatta a mano (per i casi strani): righe (luogo, riga di scuola, salgono, scendono, accompagnatore), ogni 5 minuti.
struct Riga {
    const char* luogo;
    bool scuola;
    int sale, scende;
    AssistantMove acc = AssistantMove::None;
};
Card scheda_a_mano(Direction verso, const std::vector<Riga>& righe) {
    Card k;
    k.direction = verso;
    k.schools = {"SC-PRIM"};
    Minutes t = 7 * 60;
    for (const Riga& r : righe) {
        CardStop s;
        s.time = t;
        t += 5;
        s.place = r.luogo;
        s.match = r.scuola ? CardStopMatch::School : CardStopMatch::Name;
        s.boarding = r.sale;
        s.alighting = r.scende;
        s.escort = r.acc;
        k.pupils += r.sale;
        k.stops.push_back(s);
    }
    return k;
}

}  // namespace

// --- Il giro (P1) --------------------------------------------------------------------------------------------------------------

// K-028 (P1): l'andata a tre giri. Il giro finisce allo scarico a scuola se dopo salgono altri alunni: 1o giro righe 1-3 (07:00-07:15, a
// bordo 14), 2o 3-6 (07:15-07:35, 16), 3o 6-8 (07:35-07:50, 5); i giri sono di seguito. Sabotaggio: tutta la scheda un giro solo.
TEST(Posti, AndataATreGiri) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const SeatsVersion& v = versione_di(r, "SCH-4000911-1");
    ASSERT_EQ(v.giri.giri.size(), 3u);
    EXPECT_EQ(v.giri.giri[0].first_row, 0u);
    EXPECT_EQ(v.giri.giri[0].last_row, 2u);
    EXPECT_EQ(v.giri.giri[1].last_row, 5u);
    EXPECT_EQ(v.giri.giri[2].last_row, 7u);
    EXPECT_EQ(text_from_minutes(v.per_giro[1].from) + "-" + text_from_minutes(v.per_giro[1].to), "07:15-07:35");
    EXPECT_EQ(giro_di(r, "SCH-4000911-1", 1, kLunedi).posti->card, 14);
    EXPECT_EQ(giro_di(r, "SCH-4000911-1", 2, kLunedi).posti->card, 16);
    EXPECT_EQ(giro_di(r, "SCH-4000911-1", 3, kLunedi).posti->card, 5);
}

// K-028 (P1): l'infanzia a due giri. Dopo lo scarico all'asilo delle 07:45 l'accompagnatore resta a bordo (a bordo 1, mai 0), e il giro
// finisce lo stesso; il tratto che parte dall'asilo e' del 2o giro, con l'accompagnatore. Sabotaggio: giro finito solo quando a bordo non c'e'
// nessuno (con l'accompagnatore che resta, mai: un giro solo).
TEST(Posti, IlGiroFinisceAncheConLAccompagnatoreABordo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const SeatsVersion& v = versione_di(r, "SCH-4000912-1");
    ASSERT_EQ(v.giri.giri.size(), 2u);
    EXPECT_EQ(v.giri.giri[0].last_row, 4u);
    EXPECT_EQ(v.giri.load.at(4), 1);   // sul tratto dopo l'asilo c'e' l'accompagnatore
    EXPECT_EQ(v.giri.escort.at(4), 1);
    EXPECT_EQ(giro_of_segment(v.giri, 4), 2);
}

// K-028 (P1): chi resta a bordo passa al giro dopo e occupa posti anche li'. La 4000914/1 porta anche due persone al centro diurno, che
// scendono dopo l'asilo: nel 2o giro sono a bordo dal tratto che parte dall'asilo (con l'accompagnatore: 3), poi con i quattro bambini (7). Lo
// scarico al centro (non e' una scuola della scheda) non chiude il giro. Sabotaggio: nel giro dopo contati solo quelli che salgono nel giro
// (e l'accompagnatore).
TEST(Posti, ChiVaPiuAvantiContaNelGiroDopo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const SeatsVersion& v = versione_di(r, "SCH-4000914-1");
    ASSERT_EQ(v.giri.giri.size(), 2u);
    EXPECT_EQ(v.giri.giri[1].first_row, 3u);
    EXPECT_EQ(v.giri.giri[1].last_row, 6u);
    EXPECT_EQ(v.giri.load.at(3), 3);
    EXPECT_EQ(giro_di(r, "SCH-4000914-1", 1, kLunedi).posti->card, 6);
    EXPECT_EQ(giro_di(r, "SCH-4000914-1", 2, kLunedi).posti->card, 7);
}

// K-028 (P1): il ritorno. Il 2o giro comincia alla scuola delle 13:05 (salgono alunni dopo le discese): 1o giro 12:40-13:05 (8), 2o
// 13:05-13:20 (7: chi va a Montebrino resta a bordo e conta anche nel 2o).
TEST(Posti, RitornoADueGiri) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const SeatsVersion& v = versione_di(r, "SCH-4000915-1");
    ASSERT_EQ(v.giri.giri.size(), 2u);
    EXPECT_EQ(v.giri.giri[0].last_row, 3u);
    EXPECT_EQ(giro_di(r, "SCH-4000915-1", 1, kLunedi).posti->card, 8);
    EXPECT_EQ(giro_di(r, "SCH-4000915-1", 2, kLunedi).posti->card, 7);
    // ORO MARA scende a Pradello nel 2o giro (il punto): contata li'.
    EXPECT_EQ(giro_di(r, "SCH-4000915-1", 2, kLunedi).posti->points, 1);
    EXPECT_EQ(giro_di(r, "SCH-4000915-1", 1, kLunedi).posti->points, 0);
}

// K-028 (P1, casi strani): due righe di scuola di fila senza salite in mezzo sono uno scarico solo (il giro finisce all'ultima); al ritorno
// due righe di scuola di fila con salite sono un carico solo (comincia alla prima); i numeri che non tornano danno un giro solo con i Totali
// alunni (K-CTR-191 v0); un giro con salite e nessuno scarico a scuola e' segnato (v1). Sabotaggio: due scuole di fila contate come due giri.
TEST(Posti, CasiStraniDelGiro) {
    const Lettura l = punti::lettura(pacchetto_k028());
    const Index idx(l.pacchetto);
    const Card andata = scheda_a_mano(Direction::Outbound, {{"F-PRADELLO", false, 6, 0}, {"L-PRIM", true, 0, 3}, {"L-MEDIE", true, 0, 3},
                                                           {"F-CASTELROVO", false, 4, 0}, {"L-PRIM", true, 0, 4}});
    const CardGiri a = card_giri(andata, idx);
    ASSERT_EQ(a.giri.size(), 2u);
    EXPECT_EQ(a.giri[0].last_row, 2u);
    const Card ritorno = scheda_a_mano(Direction::Return, {{"L-PRIM", true, 4, 0}, {"L-MEDIE", true, 4, 0}, {"F-PRADELLO", false, 0, 8},
                                                          {"L-PRIM", true, 3, 0}, {"F-CASTELROVO", false, 0, 3}});
    const CardGiri b = card_giri(ritorno, idx);
    ASSERT_EQ(b.giri.size(), 2u);
    EXPECT_EQ(b.giri[0].last_row, 3u);
    const Card sbagliata = scheda_a_mano(Direction::Outbound, {{"F-PRADELLO", false, 3, 0}, {"L-PRIM", true, 0, 5}, {"F-CASTELROVO", false, 4, 0},
                                                              {"L-PRIM", true, 0, 2}});
    const CardGiri c = card_giri(sbagliata, idx);
    EXPECT_TRUE(c.numbers_wrong);
    ASSERT_EQ(c.giri.size(), 1u);
    EXPECT_EQ(*std::max_element(c.load.begin(), c.load.end()), 7);   // i Totali alunni
    const Card senza = scheda_a_mano(Direction::Outbound, {{"F-PRADELLO", false, 3, 0}, {"L-PRIM", true, 0, 3}, {"F-CASTELROVO", false, 2, 0},
                                                          {"F-MONTEBRINO", false, 0, 2}});
    const CardGiri d = card_giri(senza, idx);
    ASSERT_EQ(d.giri.size(), 2u);
    EXPECT_FALSE(d.giri[0].without_school);
    EXPECT_TRUE(d.giri[1].without_school);
}

// --- A bordo (P2-P4) ---------------------------------------------------------------------------------------------------------

// K-028 (P4): chi viene da un'altra scheda sullo stesso mezzo. Il disabile della 4000913/1 (stesso mezzo ALFA-01, 07:05-08:20) e' a bordo
// in tutti e due i giri della 4000912/1, separato tra le altre schede. Sabotaggio: le altre schede sullo stesso mezzo ignorate.
TEST(Posti, DisabileDiUnAltraSchedaSulloStessoMezzo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    for (int n : {1, 2}) {
        const GiroSeats& x = *giro_di(r, "SCH-4000912-1", n, kLunedi).posti;
        const auto it = std::find_if(x.others_from.begin(), x.others_from.end(), [](const OtherOnBoard& o) { return o.card == "SCH-4000913-1"; });
        ASSERT_NE(it, x.others_from.end()) << n;
        EXPECT_EQ(it->count, 1) << n;
        EXPECT_FALSE(it->coincidence) << n;
    }
    // 1o giro: l'accompagnatore, 5 bambini, il disabile della 4000913/1 e quello della coincidenza (sotto): 8.
    EXPECT_EQ(giro_di(r, "SCH-4000912-1", 1, kLunedi).posti->card, 8);
}

// K-028 (correzione dell'arbitro a P4): il disabile arriva con la sua scheda individuale (4000919/1) al punto di trasbordo vicino all'asilo
// (Croce di Pradello, 07:12) e resta sul mezzo dell'asilo per i giri; la scheda dell'asilo (4000912/1) passa da li' alle 07:15 e non lo conta
// (St. Car. 0): la differenza (1) e' a bordo dal trasbordo alla fine della scheda, in tutti e due i giri, tra le altre schede, con K-CTR-200
// v0. Se la scheda dell'asilo lo conta gia' (St. Car. 1 li'), niente da aggiungere: mai contato due volte. Sabotaggio: disabile in
// coincidenza non contato sulla scheda dell'asilo.
TEST(Posti, DisabileInCoincidenzaSullaSchedaDellAsilo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    for (int n : {1, 2}) {
        const GiroSeats& x = *giro_di(r, "SCH-4000912-1", n, kLunedi).posti;
        const auto it = std::find_if(x.others_from.begin(), x.others_from.end(), [](const OtherOnBoard& o) { return o.card == "SCH-4000919-1"; });
        ASSERT_NE(it, x.others_from.end()) << n;
        EXPECT_EQ(it->count, 1) << n;
        EXPECT_TRUE(it->coincidence) << n;
    }
    const std::vector<std::string> m = messaggi(l, r.problems, Check::SeatsCoincidence);
    ASSERT_EQ(m.size(), 1u);
    EXPECT_EQ(m[0].rfind("K-CTR-200 v0: Scheda SCH-4000912-1 (versione 1): al punto di trasbordo L-TRASB-CROCE (Croce di Pradello, parcheggio) "
                         "(alle 07:15) arriva 1 persona dalle schede SCH-4000919-1 (coincidenza), e sulla scheda li' ne salgono 0: quella che "
                         "manca e' contata a bordo dal trasbordo alla fine della scheda, tra le altre schede,",
                         0),
              0u)
        << m[0];
    // La scheda dell'asilo che lo conta gia' (un bambino in piu' a Croce di Pradello e uno in meno a Castelrovo): niente da aggiungere.
    prove::schede::Fogli f = fogli_k028();
    for (auto& x : f.fermate) {
        if (x.at(0) == "4000912 / 1" && x.at(1) == "07:15") x.at(4) = "#1";
        if (x.at(0) == "4000912 / 1" && x.at(1) == "07:30") x.at(4) = "#1";
    }
    PacchettoInMemoria base = prove::schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(base.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    base.file["mezzi.json"] = mezzi.dump(2);
    const Lettura l2 = punti::lettura(con_tutte_le_schede(base, f, "2026-09-10"));
    const SeatsReport r2 = posti_di(l2);
    for (int n : {1, 2})
        for (const OtherOnBoard& o : giro_di(r2, "SCH-4000912-1", n, kLunedi).posti->others_from) EXPECT_NE(o.card, "SCH-4000919-1") << n;
    EXPECT_TRUE(messaggi(l2, r2.problems, Check::SeatsCoincidence).empty());
}

// K-028 (correzione a P4, al ritorno): chi prende al punto di trasbordo la sua scheda individuale (ritorno, che comincia li') era a bordo
// della scheda che passa da li' prima (dalla sua scuola): se quella non lo conta tra le discese li', e' a bordo dall'inizio al trasbordo.
TEST(Posti, CoincidenzaAlRitorno) {
    prove::schede::Fogli f = fogli_k028();
    // La 4000915/1 passa dal punto di trasbordo alle 12:45, dopo la scuola, senza discese; la 4000920/1 (individuale, ritorno) parte da li'.
    std::vector<std::string> riga = {"4000915 / 1", "12:45", "Croce di Pradello, parcheggio", "", "", "", "1,0", "", ""};
    for (std::size_t i = 0; i < f.fermate.size(); ++i)
        if (f.fermate[i].at(0) == "4000915 / 1" && f.fermate[i].at(1) == "12:50") {
            f.fermate.insert(f.fermate.begin() + static_cast<std::ptrdiff_t>(i), riga);
            break;
        }
    for (auto& x : f.fermate)
        if (x.at(0) == "4000915 / 1" && x.at(1) == "12:50") x.at(6) = "4,5";
    std::vector<std::string> s = f.schede.at(9);   // la 4000919/1 come modello
    s.at(0) = "4000920 / 1";
    s.at(1) = "8e3b1d20-28bb-4c5f-9d00-000000000920";
    s.at(2) = "Ritorno Mezzogiorno";
    s.at(3) = "Scuola primaria Valfonda";
    s.at(19) = "SCOLASTICO";
    s.at(4) = "14/09/2026";
    f.schede.push_back(s);
    f.fermate.push_back({"4000920 / 1", "12:50", "Croce di Pradello, parcheggio", "", "#1", "", "", "4,0", ""});
    f.fermate.push_back({"4000920 / 1", "13:02", "Castelrovo, Alto", "", "", "#1", "3,0", "", ""});
    PacchettoInMemoria base = prove::schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(base.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    base.file["mezzi.json"] = mezzi.dump(2);
    const Lettura l = punti::lettura(con_tutte_le_schede(base, f, "2026-09-10"));
    const SeatsReport r = posti_di(l);
    const GiroSeats& x = *giro_di(r, "SCH-4000915-1", 1, kLunedi).posti;
    EXPECT_EQ(x.card, 9);   // gli 8 della scheda e quello che prosegue con la 4000920/1
    std::vector<std::string> m;
    for (const std::string& x : messaggi(l, r.problems, Check::SeatsCoincidence))
        if (x.rfind("K-CTR-200 v1", 0) == 0) m.push_back(x);   // (c'e' anche la coincidenza di andata della 4000912/1)
    ASSERT_EQ(m.size(), 1u);
    EXPECT_NE(m[0].find("K-CTR-200 v1: Scheda SCH-4000915-1 (versione 1): al punto di trasbordo L-TRASB-CROCE"), std::string::npos) << m[0];
    EXPECT_NE(m[0].find("prosegue 1 persona con le schede SCH-4000920-1"), std::string::npos) << m[0];
    // Il 2o giro (dalle 13:05) non ce l'ha: e' sceso prima.
    for (const OtherOnBoard& o : giro_di(r, "SCH-4000915-1", 2, kLunedi).posti->others_from) EXPECT_NE(o.card, "SCH-4000920-1");
}

// K-028 (Y7 dell'arbitro, correzione a P4): la scheda che prosegue la coincidenza e' solo una scheda dello stesso verso. La 4000912/1 (andata)
// passa da Croce di Pradello alle 07:11, prima che arrivi la 4000919/1 (07:12): nessuna scheda di andata dopo. La 4000921/1 (ritorno,
// inventata) passa da li' alle 07:30 senza discese, ma va nell'altro verso: mai presa come scheda dopo. K-CTR-200 v2 ("va visto a mano") sulla
// 4000919/1 e nessuno in piu' a bordo della 4000921/1. Sabotaggio: il verso ignorato nella ricerca della scheda B.
TEST(Posti, CoincidenzaSenzaSchedaDelloStessoVerso) {
    prove::schede::Fogli f = fogli_k028();
    for (auto& x : f.fermate)
        if (x.at(0) == "4000912 / 1" && x.at(1) == "07:15") x.at(1) = "07:11";
    std::vector<std::string> s = f.schede.at(5);   // la 4000915/1 (ritorno) come modello
    ASSERT_EQ(s.at(0), "4000915 / 1");
    s.at(0) = "4000921 / 1";
    s.at(1) = "8e3b1d20-28bb-4c5f-9d00-000000000921";
    s.at(13) = "#2";
    s.at(17) = "2,5";
    s.at(18) = "1,0";
    s.at(23) = "";
    f.schede.push_back(s);
    f.fermate.push_back({"4000921 / 1", "07:20", "Scuola primaria Valfonda", "", "#2", "", "", "1,0", ""});
    f.fermate.push_back({"4000921 / 1", "07:30", "Croce di Pradello, parcheggio", "", "", "", "1,5", "", ""});
    f.fermate.push_back({"4000921 / 1", "07:40", "Castelrovo, Bivio", "", "", "#2", "1,0", "", ""});
    const Lettura l = punti::lettura(con_tutte_le_schede(base_k028(), f, "2026-09-10"));
    const SeatsReport r = posti_di(l);
    const std::vector<std::string> m = messaggi(l, r.problems, Check::SeatsCoincidence);
    ASSERT_EQ(m.size(), 1u) << (m.empty() ? std::string() : m.front());
    EXPECT_EQ(m[0].rfind("K-CTR-200 v2: Scheda SCH-4000919-1 (versione 1)", 0), 0u) << m[0];
    const GiroSeats& b = *giro_di(r, "SCH-4000921-1", 1, kLunedi).posti;
    EXPECT_EQ(b.card, 2);
    EXPECT_TRUE(b.others_from.empty());
    for (int n : {1, 2})
        for (const OtherOnBoard& o : giro_di(r, "SCH-4000912-1", n, kLunedi).posti->others_from) EXPECT_NE(o.card, "SCH-4000919-1") << n;
}

// K-028 (P2, P3, P8): la scheda ha piu' persone dei punti (le due persone per il centro non hanno un punto): a bordo secondo la scheda 6 e 7,
// secondo i punti 4 e 5 (accompagnatore compreso); per la Provincia vale la scheda (meno liberi). Sabotaggio: i posti liberi dai soli punti.
TEST(Posti, IlNumeroPiuPrudente) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const GiroSeats& a = *giro_di(r, "SCH-4000914-1", 1, kLunedi).posti;
    const GiroSeats& b = *giro_di(r, "SCH-4000914-1", 2, kLunedi).posti;
    EXPECT_EQ(a.points, 4);
    EXPECT_EQ(b.points, 5);
    EXPECT_EQ(a.prudent, 6);
    EXPECT_EQ(b.prudent, 7);
    EXPECT_EQ(a.prudent_from, PrudentFrom::Card);
    EXPECT_EQ(*a.free_prudent, 16 - 6);
    EXPECT_EQ(*a.free_points, 16 - 4);
    EXPECT_EQ(*b.free_prudent, 16 - 7);
}

// K-028 (P3): una persona una volta per giro. LILLA NINO ha la doppia sullo stesso giro (Pradello e Castelrovo, 1o giro della 4000911/1): un
// posto solo; PERLA GINO ha la doppia su giri diversi (Castelrovo nel 1o, Lagobello nel 2o): conta in tutti e due. Tutte e due "doppie" (D10).
// Sabotaggio: la doppia sullo stesso giro contata due volte.
TEST(Posti, DoppiaSulloStessoGiroUnPostoSolo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const GiroSeats& primo = *giro_di(r, "SCH-4000911-1", 1, kLunedi).posti;
    const GiroSeats& secondo = *giro_di(r, "SCH-4000911-1", 2, kLunedi).posti;
    const Code lilla = punti::codice_di(pacchetto_dimostrazione(), "LILLA NINO"), perla = punti::codice_di(pacchetto_dimostrazione(), "PERLA GINO");
    EXPECT_EQ(primo.points, 2);
    EXPECT_EQ(primo.double_users, (std::vector<Code>{std::min(lilla, perla), std::max(lilla, perla)}));
    EXPECT_EQ(primo.doubles, 2);
    EXPECT_EQ(secondo.points, 1);
    EXPECT_EQ(secondo.double_users, std::vector<Code>{perla});
}

// K-028 (P3): l'accompagnatore e' a bordo nei numeri dei punti: sulla 4000914/1, 1o giro, 3 bambini con il punto e l'accompagnatore = 4;
// sulla 4000912/1 (nessun bambino con il punto) l'accompagnatore e le due persone delle altre schede = 3. Sabotaggio: l'accompagnatore non
// contato a bordo (nei punti).
TEST(Posti, AccompagnatoreABordo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const GiroSeats& a = *giro_di(r, "SCH-4000914-1", 1, kLunedi).posti;
    EXPECT_EQ(a.points, 4);
    EXPECT_EQ(a.escort, 1);
    EXPECT_EQ(a.active, 3);
    EXPECT_EQ(giro_di(r, "SCH-4000912-1", 2, kLunedi).posti->points, 3);
}

// K-028 (P3): il sospeso sbloccato solo il mercoledi' (OCRA DINO, 3o giro della 4000911/1): il mercoledi' 6 a bordo, oltre il limite del giro
// (5), K-CTR-196 con il suo codice; gli altri giorni 5, dentro (liberi 0). Sabotaggio: lo sblocco del mercoledi' contato anche il lunedi'.
TEST(Posti, SbloccatoSoloIlMercolediOltreIlLimite) {
    const PacchettoInMemoria m = pacchetto_dimostrazione();
    const Lettura l = punti::lettura(m);
    const SeatsReport r = posti_di(l);
    const GiroSeats& lun = *giro_di(r, "SCH-4000911-1", 3, kLunedi).posti;
    const GiroSeats& mer = *giro_di(r, "SCH-4000911-1", 3, kMercoledi).posti;
    EXPECT_EQ(lun.points, 5);
    EXPECT_EQ(lun.state, SeatsState::Inside);
    EXPECT_EQ(*lun.free_prudent, 0);
    EXPECT_EQ(mer.points, 6);
    EXPECT_EQ(mer.unlocked, 1);
    EXPECT_EQ(mer.unlocked_users, std::vector<Code>{punti::codice_di(m, "OCRA DINO")});
    EXPECT_EQ(mer.state, SeatsState::ToDecide);
    EXPECT_EQ(mer.reason, SeatsReason::ExtraOverLimit);
    const std::vector<std::string> v = messaggi(l, r.problems, Check::SeatsExtraOverLimit);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_NE(v[0].find("ci sono 6 persone, 1 oltre il limite del giro (5); chi ha diritto (5) ci sta, il 2026-11-25. Sbloccati e doppie salgono "
                        "solo sugli avanzi: " + punti::codice_di(m, "OCRA DINO")),
              std::string::npos)
        << v[0];
}

// K-028 (P3): chi non frequenta non conta nei posti. AMBRA LUCA non frequenta dal 23/11: il 3o giro della 4000911/1 ha 4 attivi il lunedi'
// (e 5 il mercoledi', con lo sbloccato: dentro). Sabotaggio: chi non frequenta contato nei posti.
TEST(Posti, ChiNonFrequentaNonContaNeiPosti) {
    const PacchettoInMemoria m = punti::con_elenco(pacchetto_dimostrazione(), [](ClientList& l, const Package&) {
        NotAttending x;
        x.from = g("2026-11-23");
        x.reason = NotAttendingReason::Family;
        x.mark = ManualMark{"telefonata della famiglia (prova)", g("2026-11-20")};
        punti::utente(l, "AMBRA LUCA").not_attending.push_back(x);
    });
    const Lettura l = punti::lettura(m);
    const SeatsReport r = posti_di(l);
    EXPECT_EQ(giro_di(r, "SCH-4000911-1", 3, kLunedi).posti->points, 4);
    EXPECT_EQ(giro_di(r, "SCH-4000911-1", 3, kMercoledi).posti->points, 5);
    EXPECT_EQ(giro_di(r, "SCH-4000911-1", 3, kMercoledi).posti->state, SeatsState::Inside);
}

// --- Posti e limiti (P5-P7) --------------------------------------------------------------------------------------------------

// K-028 (P7): il limite del servizio (15) per tutti i giri della 4000911/1: capienza 15, il 2o giro (16) oltre: da decidere (K-CTR-194 v0),
// con i mezzi piu' grandi dell'azienda. Sabotaggio: il limite ignorato (valgono i 17 posti del mezzo).
TEST(Posti, LimiteDelServizio) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const GiroSeats& x = *giro_di(r, "SCH-4000911-1", 2, kLunedi).posti;
    ASSERT_TRUE(x.limit);
    EXPECT_EQ(x.limit->level, SeatLimitLevel::Service);
    EXPECT_EQ(x.capacity, 15);
    EXPECT_EQ(x.seats, 17);
    EXPECT_EQ(*x.free_prudent, -1);
    EXPECT_EQ(x.state, SeatsState::ToDecide);
    EXPECT_EQ(x.reason, SeatsReason::ActiveOverLimit);
    const std::vector<std::string> v = messaggi(l, r.problems, Check::SeatsToDecide);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0],
              "K-CTR-194 v0: Scheda SCH-4000911-1 (versione 1), 2o giro (07:15-07:35): a bordo 16 con diritto (il conto piu' prudente tra la scheda e "
              "i punti), oltre il limite del servizio 4000911 (15), entro i posti del mezzo ALFA-17 (AA 117 AA): 17 a sedere, dal 2026-11-23 al "
              "2026-11-27 (5 giorni). Da decidere: un secondo giro; un mezzo piu' grande (mezzi dell'azienda con abbastanza posti: ALFA-01, "
              "ALFA-02, ALFA-05; la disponibilita' nei turni, la pedana, gli usi e i vincoli non sono controllati); oppure per ora salgono tutti. "
              "La scelta la scrive una persona (kzero scelta-giro): il programma non sceglie e non cambia la scheda.");
}

// K-028 (D1 A): il limite del servizio vale per tutte le schede del servizio, anche per quella del periodo dopo con un altro ID (4000911/2
// dal 07/01/2027, la stessa corsa): capienza 15 anche li'. Sabotaggio: il limite del servizio legato all'ID della scheda.
TEST(Posti, LimiteDelServizioAncheNelPeriodoDopo) {
    prove::schede::Fogli f = fogli_k028();
    std::vector<std::string> nuova;
    for (auto& x : f.schede)
        if (x.at(0) == "4000911 / 1") {
            x.at(5) = "22/12/2026";
            x.at(16) = "#71";
            nuova = x;
        }
    nuova.at(0) = "4000911 / 2";
    nuova.at(1) = "8e3b1d20-28bb-4c5f-9d00-000000000921";
    nuova.at(4) = "07/01/2027";
    nuova.at(5) = "12/06/2027";
    nuova.at(16) = "#99";
    f.schede.push_back(nuova);
    std::vector<std::vector<std::string>> righe;
    for (const auto& x : f.fermate)
        if (x.at(0) == "4000911 / 1") {
            righe.push_back(x);
            righe.back().at(0) = "4000911 / 2";
        }
    f.fermate.insert(f.fermate.end(), righe.begin(), righe.end());
    PacchettoInMemoria m = prove::schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(m.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    m.file["mezzi.json"] = mezzi.dump(2);
    m = con_tutte_le_schede(m, f, "2026-09-10");
    const Lettura l = punti::lettura(con_giri(m, JsonDati::array({limite_servizio("4000911", 15)})));
    const SeatsReport r = posti_di(l, DateRange{g("2027-01-11"), g("2027-01-15")});
    const GiroSeats& x = *giro_di(r, "SCH-4000911-2", 2, g("2027-01-11")).posti;
    ASSERT_TRUE(x.limit);
    EXPECT_EQ(x.limit->level, SeatLimitLevel::Service);
    EXPECT_EQ(x.capacity, 15);
}

// K-028 (P7): vince il limite piu' preciso, giorno per giorno: il limite del giro (5, 3o giro) vince su quello del servizio (15) e su quello
// del mezzo (14 per ALFA-17); il servizio vince sul mezzo negli altri giri. Sabotaggio: il limite del giro ignorato a favore di quello del mezzo.
TEST(Posti, VinceIlLimitePiuPreciso) {
    const PacchettoInMemoria base = con_i_punti(pacchetto_k028());
    const Package p = punti::lettura(base).pacchetto;
    const PacchettoInMemoria m = con_giri(
        base, JsonDati::array({limite_mezzo("ALFA-17", 14), limite_servizio("4000911", 15), limite_giro(giro_ref(p, "SCH-4000911-1", 3), 5)}));
    const Lettura l = punti::lettura(m);
    const SeatsReport r = posti_di(l);
    const GiroSeats& terzo = *giro_di(r, "SCH-4000911-1", 3, kLunedi).posti;
    ASSERT_TRUE(terzo.limit);
    EXPECT_EQ(terzo.limit->level, SeatLimitLevel::Giro);
    EXPECT_EQ(terzo.capacity, 5);
    const GiroSeats& primo = *giro_di(r, "SCH-4000911-1", 1, kLunedi).posti;
    EXPECT_EQ(primo.limit->level, SeatLimitLevel::Service);
    EXPECT_EQ(primo.capacity, 15);
    // Senza il limite del servizio vale quello del mezzo.
    const Lettura l2 = punti::lettura(con_giri(base, JsonDati::array({limite_mezzo("ALFA-17", 14), limite_giro(giro_ref(p, "SCH-4000911-1", 3), 5)})));
    const SeatsReport r2 = posti_di(l2);
    EXPECT_EQ(giro_di(r2, "SCH-4000911-1", 1, kLunedi).posti->capacity, 14);
    EXPECT_EQ(giro_di(r2, "SCH-4000911-1", 3, kLunedi).posti->capacity, 5);
    // Il limite con le date: dal 25/11 il 3o giro non ha piu' il suo (vale il mezzo).
    JsonDati lg = limite_giro(giro_ref(p, "SCH-4000911-1", 3), 5);
    lg["al"] = "2026-11-24";
    const Lettura l3 = punti::lettura(con_giri(base, JsonDati::array({limite_mezzo("ALFA-17", 14), lg})));
    const SeatsReport r3 = posti_di(l3);
    EXPECT_EQ(giro_di(r3, "SCH-4000911-1", 3, kLunedi).posti->capacity, 5);
    EXPECT_EQ(giro_di(r3, "SCH-4000911-1", 3, kMercoledi).posti->capacity, 14);
}

// K-028 (P6, D3): i posti in piedi ammessi. La media (4000917/1) su ALFA-05 (35 a sedere e 20 in piedi): 38 a bordo per 4 minuti e 1,5 km;
// il regolamento R-TN li ammette (non l'infanzia, al massimo 10 minuti e 5 km): capienza 55, liberi 17, tutti in piedi. Dentro.
TEST(Posti, PostiInPiediAmmessi) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport rr = posti_di(l);
        const GiroSeats& x = *giro_di(rr, "SCH-4000917-1", 1, kLunedi).posti;
    EXPECT_TRUE(x.standing_needed);
    EXPECT_EQ(x.standing_refusal, StandingRefusal::None);
    EXPECT_EQ(x.standing, 20);
    EXPECT_EQ(x.capacity, 55);
    EXPECT_EQ(*x.free_prudent, 17);
    EXPECT_EQ(x.free_standing, 17);
    EXPECT_EQ(x.state, SeatsState::Inside);
}

// K-028 (P6): mai per un grado escluso. L'infanzia (4000918/1) sullo stesso ALFA-05 con 37 a bordo: in piedi non ammessi (grado), oltre i 35
// posti a sedere: grave (K-CTR-195 v0, due strade). Sabotaggio: i posti in piedi contati per l'infanzia.
TEST(Posti, PostiInPiediMaiPerLInfanzia) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const SeatsReport r = posti_di(l);
    const GiroSeats& x = *giro_di(r, "SCH-4000918-1", 1, kLunedi).posti;
    EXPECT_TRUE(x.standing_needed);
    EXPECT_EQ(x.standing_refusal, StandingRefusal::Grade);
    EXPECT_EQ(x.standing, 0);
    EXPECT_EQ(x.capacity, 35);
    EXPECT_EQ(x.state, SeatsState::Serious);
    EXPECT_EQ(x.reason, SeatsReason::OverVehicle);
    const std::vector<std::string> v = messaggi(l, r.problems, Check::SeatsSerious);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_NE(v[0].find("K-CTR-195 v0: Scheda SCH-4000918-1 (versione 1), 1o giro (08:10-08:25): grave: a bordo 37 con diritto"), std::string::npos);
    EXPECT_NE(v[0].find("\"Per ora salgono tutti\" non e' ammessa oltre i posti del mezzo."), std::string::npos);
}

// K-028 (P6, D13): la condizione sull'uso del mezzo (regolamenti.json versione 4, "esercente di linea"): con l'uso di linea ALFA-05 (uso
// LINEA) ha i posti in piedi; con l'uso proprio no (uso del mezzo). Con i km del tratto non scritti, non ammessi (non verificato).
TEST(Posti, PostiInPiediConLUsoDelMezzo) {
    const PacchettoInMemoria base = pacchetto_dimostrazione();
    const auto con_usi = [&](const std::vector<std::string>& usi) {
        PacchettoInMemoria m = base;
        JsonDati d = JsonDati::parse(m.file.at("regolamenti.json"));
        // Gli usi dei mezzi vogliono la versione 4; il demo puo' essere gia' oltre (dal K-032 la 5, con la finestra dei centri).
        d["schema_versione"] = std::max(d.value("schema_versione", 0), 4);
        for (JsonDati& x : d.at("regolamenti"))
            if (x.at("codice") == "R-TN") x.at("parametri").at("passeggeri_in_piedi")["usi_dei_mezzi"] = usi;
        m.file["regolamenti.json"] = d.dump(2);
        return m;
    };
    {
        const Lettura l = punti::lettura(con_usi({"LINEA"}));
        EXPECT_EQ(giro_di(posti_di(l), "SCH-4000917-1", 1, kLunedi).posti->standing, 20);
    }
    {
        const Lettura l = punti::lettura(con_usi({"PROPRIO"}));   // ALFA-05 ha l'uso di linea e l'autorizzazione all'NCC, non l'uso proprio
        const SeatsReport rr = posti_di(l);
        const GiroSeats& x = *giro_di(rr, "SCH-4000917-1", 1, kLunedi).posti;
        EXPECT_EQ(x.standing_refusal, StandingRefusal::Use);
        EXPECT_EQ(x.state, SeatsState::Serious);
    }
    {
        // Un uso che le norme non hanno: K-CTR-010.
        const Lettura l = punti::lettura(con_usi({"USO-CHE-NON-C-E"}));
        std::vector<Problem> v = check_package(l.pacchetto);
        EXPECT_TRUE(std::any_of(v.begin(), v.end(), [](const Problem& p) {
            return p.check == Check::UnknownReference && p.where.pointer.find("passeggeri_in_piedi") != std::string::npos;
        }));
    }
    // I km del tratto in piedi non scritti (la riga delle 07:44 senza km): non ammessi.
    prove::schede::Fogli f = fogli_k028();
    for (auto& x : f.fermate)
        if (x.at(0) == "4000917 / 1" && x.at(1) == "07:44") x.at(6) = "";
    for (auto& x : f.fermate)
        if (x.at(0) == "4000917 / 1" && x.at(1) == "07:48") x.at(6) = "2,5";
    PacchettoInMemoria m = prove::schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(m.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    m.file["mezzi.json"] = mezzi.dump(2);
    const Lettura l = punti::lettura(con_tutte_le_schede(m, f, "2026-09-10"));
    EXPECT_EQ(giro_di(posti_di(l), "SCH-4000917-1", 1, kLunedi).posti->standing_refusal, StandingRefusal::KmUnknown);
}

// K-028 (Y5 dell'arbitro, P6): i posti in piedi non oltre la durata massima del regolamento. La media (4000917/1) con l'arrivo a scuola alle
// 07:58 invece che alle 07:48: 38 a bordo per 14 minuti, oltre i 10 di R-TN (i km restano 1,5): in piedi non ammessi, oltre i 35 posti a
// sedere: grave (K-CTR-195). Con l'arrivo alle 07:54 (10 minuti, non oltre) sono ammessi. Sabotaggio: tolto il controllo della durata in
// in_piedi.
TEST(Posti, PostiInPiediNonOltreLaDurata) {
    const auto con_arrivo = [](const char* ora) {
        prove::schede::Fogli f = fogli_k028();
        for (auto& x : f.fermate)
            if (x.at(0) == "4000917 / 1" && x.at(1) == "07:48") x.at(1) = ora;
        return punti::lettura(con_tutte_le_schede(base_k028(), f, "2026-09-10"));
    };
    {
        const Lettura l = con_arrivo("07:58");
        const SeatsReport r = posti_di(l);
        const GiroSeats& x = *giro_di(r, "SCH-4000917-1", 1, kLunedi).posti;
        EXPECT_TRUE(x.standing_needed);
        EXPECT_EQ(x.standing_refusal, StandingRefusal::Duration);
        EXPECT_EQ(x.standing, 0);
        EXPECT_EQ(x.capacity, 35);
        EXPECT_EQ(x.state, SeatsState::Serious);
        EXPECT_EQ(x.reason, SeatsReason::OverVehicle);
        EXPECT_TRUE(contiene(messaggi(l, r.problems, Check::SeatsSerious), "K-CTR-195 v0: Scheda SCH-4000917-1 (versione 1), 1o giro"));
    }
    {
        const Lettura l = con_arrivo("07:54");
        const SeatsReport r = posti_di(l);   // il resoconto in una variabile: x punta dentro di lui
        const GiroSeats& x = *giro_di(r, "SCH-4000917-1", 1, kLunedi).posti;
        EXPECT_EQ(x.standing_refusal, StandingRefusal::None);
        EXPECT_EQ(x.standing, 20);
        EXPECT_EQ(x.state, SeatsState::Inside);
    }
}

// K-028 (P5, D2): senza il mezzo riconosciuto i posti non si calcolano, anche con un limite scritto (non si puo' controllare contro i posti):
// "non calcolabili" (K-CTR-192 v1), a bordo si vede lo stesso. Sabotaggio: i posti inventati senza mezzo riconosciuto.
TEST(Posti, SenzaMezzoRiconosciutoNonCalcolabili) {
    const PacchettoInMemoria base = pacchetto_dimostrazione();
    const Lettura l = punti::lettura(con_giri(base, JsonDati::array({limite_servizio("4000916", 10)})));
    const SeatsReport r = posti_di(l);
    const GiroSeats& x = *giro_di(r, "SCH-4000916-1", 1, kLunedi).posti;
    EXPECT_EQ(x.state, SeatsState::NotComputable);
    EXPECT_FALSE(x.seats);
    EXPECT_FALSE(x.capacity);
    EXPECT_FALSE(x.free_prudent);
    EXPECT_FALSE(x.free_card);
    EXPECT_EQ(x.card, 4);
    EXPECT_EQ(versione_di(r, "SCH-4000916-1").vehicle_state, SeatsVehicle::NotRecognized);
    EXPECT_TRUE(contiene(messaggi(l, r.problems, Check::SeatsNotComputable),
                         "K-CTR-192 v1: Scheda SCH-4000916-1 (versione 1): il mezzo scritto \"ZZ 916 ZZ\" non e' riconosciuto"));
}

// K-028 (P5): fits() con i posti in piedi (standing_ok): chi non trova un posto a sedere sta in piedi; senza, come prima del K-028.
TEST(Posti, FitsConIPostiInPiedi) {
    Vehicle v;
    v.seats = 35;
    v.standing = 20;
    Load l;
    l.seated = 37;
    l.escort = true;
    EXPECT_FALSE(fits(v, l).admitted);
    EXPECT_EQ(fits(v, l).free_seats, -3);
    EXPECT_EQ(fits(v, l).standing_used, 0);
    l.standing_ok = true;
    const Fit f = fits(v, l);
    EXPECT_TRUE(f.admitted);
    EXPECT_EQ(f.standing_used, 3);
    EXPECT_EQ(f.free_standing, 17);
    l.seated = 60;
    EXPECT_FALSE(fits(v, l).admitted);
}

// K-028 (P4, D6): a bordo forse incompleto. Un'altra scheda della stessa azienda negli stessi orari con il mezzo non riconosciuto (la 4000916/1
// spostata alle 07:30): non si sa se e' sul mezzo (K-CTR-193), mai ignorata in silenzio.
TEST(Posti, ABordoForseIncompleto) {
    prove::schede::Fogli f = fogli_k028();
    for (auto& x : f.fermate) {
        if (x.at(0) == "4000916 / 1" && x.at(1) == "09:00") x.at(1) = "07:30";
        if (x.at(0) == "4000916 / 1" && x.at(1) == "09:20") x.at(1) = "07:50";
    }
    PacchettoInMemoria m = prove::schede::pacchetto_k026();
    JsonDati mezzi = JsonDati::parse(m.file.at("mezzi.json"));
    const JsonDati in_piu = JsonDati::parse(elenco_a_mano::leggi_testo(kCartella28 + "/mezzi_in_piu.json"));
    for (const JsonDati& x : in_piu.at("mezzi")) mezzi.at("mezzi").push_back(x);
    m.file["mezzi.json"] = mezzi.dump(2);
    const Lettura l = punti::lettura(con_tutte_le_schede(m, f, "2026-09-10"));
    const SeatsReport r = posti_di(l);
    const GiroSeats& x = *giro_di(r, "SCH-4000911-1", 2, kLunedi).posti;
    EXPECT_TRUE(x.maybe_incomplete);
    EXPECT_EQ(x.unknown_cards, std::vector<Code>{"SCH-4000916-1"});
    EXPECT_FALSE(giro_di(r, "SCH-4000911-1", 1, kLunedi).posti->maybe_incomplete);   // 07:00-07:15: non si sovrappone
    EXPECT_TRUE(contiene(messaggi(l, r.problems, Check::SeatsMaybeIncomplete), "Scheda SCH-4000911-1 (versione 1), 2o giro: le schede SCH-4000916-1"));
}

// K-028 (Y9 dell'arbitro, D6): "a bordo forse incompleto" solo per le schede della stessa azienda. La 4000916/1 spostata alle 07:30 come in
// ABordoForseIncompleto, ma letta con il contratto dell'asilo (CT-ASILO, ditta BETA): una scheda di un'altra azienda, con il mezzo non
// riconosciuto, non puo' essere sul mezzo della 4000911/1 (ALFA): nessun K-CTR-193. Sabotaggio: tolta la condizione "stessa azienda".
TEST(Posti, SchedaDiUnAltraAziendaNonRendeIncompleto) {
    prove::schede::Fogli f = fogli_k028();
    for (auto& x : f.fermate) {
        if (x.at(0) == "4000916 / 1" && x.at(1) == "09:00") x.at(1) = "07:30";
        if (x.at(0) == "4000916 / 1" && x.at(1) == "09:20") x.at(1) = "07:50";
    }
    // Due letture: le altre schede con il contratto CT-SCU, la 4000916/1 con CT-ASILO.
    const auto parte = [](const prove::schede::Righe& v, bool sola) {
        prove::schede::Righe out{v.at(0)};
        for (std::size_t i = 1; i < v.size(); ++i)
            if ((v[i].at(0) == "4000916 / 1") == sola) out.push_back(v[i]);
        return out;
    };
    const prove::schede::Fogli altre{parte(f.schede, false), parte(f.fermate, false), f.date, {}};
    const prove::schede::Fogli sola{parte(f.schede, true), parte(f.fermate, true), f.date, {}};
    ASSERT_EQ(sola.schede.size(), 2u);
    PacchettoInMemoria m = con_tutte_le_schede(base_k028(), altre, "2026-09-10");
    m = con_tutte_le_schede(m, sola, "2026-09-10", "CT-ASILO");
    const Lettura l = punti::lettura(m);
    for (const ServiceCard& s : l.pacchetto.service_cards) {
        if (s.code == "SCH-4000916-1") {
            EXPECT_EQ(s.contract.code, "CT-ASILO");
        }
    }
    const SeatsReport r = posti_di(l);
    for (int n : {2, 3}) {
        const GiroSeats& x = *giro_di(r, "SCH-4000911-1", n, kLunedi).posti;
        EXPECT_FALSE(x.maybe_incomplete) << n;
        EXPECT_TRUE(x.unknown_cards.empty()) << n;
    }
    EXPECT_TRUE(messaggi(l, r.problems, Check::SeatsMaybeIncomplete).empty());
}

// --- Le scelte -----------------------------------------------------------------------------------------------------------------

// K-028: mai una scelta automatica. Senza scelta il 2o giro della 4000911/1 resta "da decidere" (anche se ci starebbero tutti nei posti del
// mezzo); con la scelta "per ora salgono tutti" diventa "deciso" (K-CTR-194 v1, con il riferimento). Sabotaggio: "salgono tutti" senza scelta.
TEST(Posti, SalgonoTuttiSoloConLaScelta) {
    const PacchettoInMemoria base = pacchetto_dimostrazione();
    {
        const Lettura l = punti::lettura(base);
        const SeatsReport rr = posti_di(l);
        const GiroSeats& x = *giro_di(rr, "SCH-4000911-1", 2, kLunedi).posti;
        EXPECT_EQ(x.state, SeatsState::ToDecide);
        EXPECT_FALSE(x.choice);
    }
    const Package p = punti::lettura(base).pacchetto;
    const JsonDati limiti = JsonDati::parse(base.file.at("giri.json")).at("limiti");
    const Lettura l = punti::lettura(con_giri(base, limiti, JsonDati::array({scelta(giro_ref(p, "SCH-4000911-1", 2), "salgono_tutti")})));
    const SeatsReport r = posti_di(l);
    const GiroSeats& x = *giro_di(r, "SCH-4000911-1", 2, kLunedi).posti;
    EXPECT_EQ(x.state, SeatsState::Decided);
    ASSERT_TRUE(x.choice);
    EXPECT_EQ(x.choice->way, GiroWay::AllBoard);
    EXPECT_FALSE(x.choice_invalid);
    const std::vector<std::string> v = messaggi(l, r.problems, Check::SeatsToDecide);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_NE(v[0].find("K-CTR-194 v1"), std::string::npos);
    EXPECT_NE(v[0].find("Deciso (riunione del 10/9 (prova), 2026-09-10): per ora salgono tutti."), std::string::npos) << v[0];
}

// K-028 (Y2 dell'arbitro): una scelta con la fine ("al") vale solo nel suo periodo. "Per ora salgono tutti" sul 2o giro della 4000911/1 dal 14/09
// al 24/11: lunedi' 23 e martedi' 24 "deciso" (K-CTR-194 v1); da mercoledi' 25 il giro torna "da decidere" e l'avviso torna (K-CTR-194 v0).
// Sabotaggio: giro_choice_for senza le date della scelta.
TEST(Posti, SceltaConLaFineValeSoloNelPeriodo) {
    const PacchettoInMemoria base = pacchetto_dimostrazione();
    const Package p = punti::lettura(base).pacchetto;
    const JsonDati limiti = JsonDati::parse(base.file.at("giri.json")).at("limiti");
    JsonDati s = scelta(giro_ref(p, "SCH-4000911-1", 2), "salgono_tutti");
    s["al"] = "2026-11-24";
    const Lettura l = punti::lettura(con_giri(base, limiti, JsonDati::array({s})));
    const SeatsReport r = posti_di(l);
    for (const char* d : {"2026-11-23", "2026-11-24"}) {
        const GiroSeats& x = *giro_di(r, "SCH-4000911-1", 2, g(d)).posti;
        EXPECT_EQ(x.state, SeatsState::Decided) << d;
        EXPECT_TRUE(x.choice) << d;
    }
    for (const char* d : {"2026-11-25", "2026-11-26", "2026-11-27"}) {
        const GiroSeats& x = *giro_di(r, "SCH-4000911-1", 2, g(d)).posti;
        EXPECT_EQ(x.state, SeatsState::ToDecide) << d;
        EXPECT_FALSE(x.choice) << d;
    }
    const std::vector<std::string> v = messaggi(l, r.problems, Check::SeatsToDecide);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_TRUE(contiene(v, "K-CTR-194 v1: Scheda SCH-4000911-1 (versione 1), 2o giro")) << v[0] << "\n" << v[1];
    EXPECT_TRUE(contiene(v, "K-CTR-194 v0: Scheda SCH-4000911-1 (versione 1), 2o giro")) << v[0] << "\n" << v[1];
}

// K-028: "per ora salgono tutti" non vale oltre i posti del mezzo: sulla 4000918/1 (grave) la scelta resta scritta ma non vale (stato grave,
// K-CTR-195 v2); un secondo giro invece decide (K-CTR-195 v1). Sabotaggio: "salgono tutti" accettata oltre i posti del mezzo.
TEST(Posti, SalgonoTuttiNonValeOltreIPostiDelMezzo) {
    const PacchettoInMemoria base = pacchetto_dimostrazione();
    const Package p = punti::lettura(base).pacchetto;
    const JsonDati limiti = JsonDati::parse(base.file.at("giri.json")).at("limiti");
    {
        const Lettura l = punti::lettura(con_giri(base, limiti, JsonDati::array({scelta(giro_ref(p, "SCH-4000918-1", 1), "salgono_tutti")})));
        const SeatsReport r = posti_di(l);
        const GiroSeats& x = *giro_di(r, "SCH-4000918-1", 1, kLunedi).posti;
        EXPECT_EQ(x.state, SeatsState::Serious);
        EXPECT_TRUE(x.choice_invalid);
        EXPECT_TRUE(contiene(messaggi(l, r.problems, Check::SeatsSerious), "K-CTR-195 v2"));
    }
    {
        const Lettura l = punti::lettura(con_giri(base, limiti, JsonDati::array({scelta(giro_ref(p, "SCH-4000918-1", 1), "secondo_giro")})));
        const SeatsReport r = posti_di(l);
        const GiroSeats& x = *giro_di(r, "SCH-4000918-1", 1, kLunedi).posti;
        EXPECT_EQ(x.state, SeatsState::Decided);
        EXPECT_FALSE(x.choice_invalid);
        EXPECT_TRUE(contiene(messaggi(l, r.problems, Check::SeatsSerious), "K-CTR-195 v1"));
    }
}

// --- I dati di giri.json -------------------------------------------------------------------------------------------------------

// K-028: limiti e scelte incoerenti (K-CTR-197, errore) e riferimenti che non valgono (K-CTR-198, K-CTR-010, K-CTR-012).
TEST(Posti, DatiDiGiriIncoerenti) {
    const PacchettoInMemoria base = pacchetto_dimostrazione();
    const Package p = punti::lettura(base).pacchetto;
    GiroRef quarto = giro_ref(p, "SCH-4000911-1", 3);
    quarto.giro = 4;
    GiroRef sparita = giro_ref(p, "SCH-4000911-1", 1);
    sparita.card_id = "scheda-che-non-c-e";
    JsonDati rovesciato = limite_mezzo("ALFA-02", 10, "2026-11-01");
    rovesciato["al"] = "2026-10-01";
    JsonDati con_mezzo = scelta(giro_ref(p, "SCH-4000911-1", 2), "salgono_tutti");
    con_mezzo["mezzo"] = "ALFA-05";
    JsonDati altra_azienda = scelta(giro_ref(p, "SCH-4000918-1", 1), "mezzo_piu_grande");
    altra_azienda["mezzo"] = "BETA-02";
    JsonDati ipotetico = scelta(giro_ref(p, "SCH-4000915-1", 1), "mezzo_piu_grande");
    ipotetico["mezzo"] = "ALFA-X30";
    const Lettura l = punti::lettura(con_giri(base,
                                              JsonDati::array({limite_mezzo("ALFA-17", 40), limite_servizio("4000911", 20, "2027-01-01"),
                                                               limite_mezzo("ALFA-01", 10), limite_mezzo("ALFA-01", 12, "2026-12-01"),
                                                               limite_giro(quarto, 4), limite_giro(sparita, 4), rovesciato,
                                                               limite_mezzo("MEZZO-CHE-NON-C-E", 4)}),
                                              JsonDati::array({con_mezzo, altra_azienda, ipotetico})));
    const std::vector<std::string> v = messaggi(l, controlli(l));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v0: Il limite dei posti del mezzo ALFA-17 (AA 117 AA) (40) e' sopra i suoi posti (17 a sedere e 0 in piedi)"));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v5: Il limite dei posti (20) e' sopra i posti del mezzo ALFA-17 (AA 117 AA) della scheda SCH-4000911-1"));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v1: Due limiti dei posti per la stessa cosa"));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v2: Il limite di un giro dice il giro 4 di una versione con 3 giri"));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v3: La scelta di un giro ha il mezzo ALFA-05 (AA 105 AA), ma la strada non e' \"mezzo piu' grande\""));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v4: La scelta di un giro ha il mezzo BETA-02 (BB 202 BB), che non e' dell'azienda ALFA"));
    EXPECT_TRUE(contiene(v, "K-CTR-197 v6: La scelta di un giro ha il mezzo ALFA-X30"));
    EXPECT_TRUE(contiene(v, "K-CTR-198 v1: Il limite del giro 1 e' su una scheda con l'ID \"scheda-che-non-c-e\""));
    const std::vector<Problem> tutti = check_package(l.pacchetto);
    EXPECT_TRUE(std::any_of(tutti.begin(), tutti.end(), [](const Problem& x) { return x.check == Check::InvertedPeriod && x.where.file == "giri.json"; }));
    EXPECT_TRUE(std::any_of(tutti.begin(), tutti.end(), [](const Problem& x) { return x.check == Check::UnknownReference && x.where.file == "giri.json"; }));
    EXPECT_EQ(definizione_controllo(Check::GiriDataInvalid).livello, Livello::Errore);
}

// K-028 (P7): il giro di un'altra versione non si riaggancia. Il limite del 3o giro e' scritto sulla versione 1 (3 giri); la versione 2 dal
// 11/01/2027 ha 2 giri (il terzo giro tolto): K-CTR-198 v0, e sulla versione 2 il limite del giro non vale (vale quello del servizio).
TEST(Posti, IlGiroDiUnAltraVersioneNonSiRiaggancia) {
    PacchettoInMemoria m = pacchetto_dimostrazione();
    prove::schede::Fogli f = fogli_k028();
    std::vector<std::vector<std::string>> fermate;
    for (const auto& x : f.fermate)
        if (!(x.at(0) == "4000911 / 1" && (x.at(1) == "07:42" || x.at(1) == "07:50"))) fermate.push_back(x);
    f.fermate = fermate;
    for (auto& x : f.schede)
        if (x.at(0) == "4000911 / 1") {
            x.at(13) = "#30";
            x.at(17) = "15,0";
            x.at(18) = "10,0";
        }
    const Lettura l0 = punti::lettura(m);
    const Index idx(l0.pacchetto);
    const CardProfile* pr = idx.card_profile("PS-CVA");
    const CardsRead cr = read_cards(CardTables{prove::schede::tabella(f.schede), prove::schede::tabella(f.fermate), prove::schede::tabella(f.date), {}}, *pr, idx, false);
    DateChoices sc;
    sc.by_nr["4000911/1"] = DateChoice{DateChoice::Kind::Date, g("2027-01-11")};
    sc.file.kind = DateChoice::Kind::Activation;
    const CardsMerge x = merge_cards(l0.pacchetto, *pr, "CT-SCU", g("2027-01-05"), "mail del committente", sc, cr);
    for (const auto& [file, doc] : kzero::api::schede::documenti_dopo(l0, x.cards, l0.pacchetto.removed_cards, x.added, x.removed, x.cuts, x.new_homes))
        m.file[file] = chiusura::testo_file(doc);
    const Lettura l = punti::lettura(m);
    const std::vector<std::string> v = messaggi(l, controlli(l), Check::GiriRefNotValid);
    EXPECT_TRUE(contiene(v, "K-CTR-198 v0: Il limite del giro 3 della scheda SCH-4000911-1 e' stato scritto sulla versione 1, con 3 giri; la "
                            "versione 2 ha 2 giri"));
    const SeatsReport r = posti_di(l, DateRange{g("2027-01-11"), g("2027-01-15")});
    const GiroSeats& secondo = *giro_di(r, "SCH-4000911-1", 2, g("2027-01-11")).posti;
    ASSERT_TRUE(secondo.limit);
    EXPECT_EQ(secondo.limit->level, SeatLimitLevel::Service);
}

// --- I valori dall'ingresso ------------------------------------------------------------------------------------------------------

// K-028: le righe di kzero limite-posti e scelta-giro (come i campi del K-020: mai come argomenti).
TEST(Posti, RigheDallIngresso) {
    const GiriLines a = parse_giri_lines({"posti: 15", "nota: un sedile rotto"}, GiriLinesMode::Limit);
    EXPECT_EQ(a.fault, GiriLinesFault::None);
    EXPECT_EQ(a.seats, 15);
    EXPECT_EQ(a.note, "un sedile rotto");
    EXPECT_EQ(parse_giri_lines({"posti: 0"}, GiriLinesMode::Limit).fault, GiriLinesFault::Number);
    EXPECT_EQ(parse_giri_lines({"posti: 1000"}, GiriLinesMode::Limit).fault, GiriLinesFault::Number);
    EXPECT_EQ(parse_giri_lines({"posti: quindici"}, GiriLinesMode::Limit).fault, GiriLinesFault::Number);
    EXPECT_EQ(parse_giri_lines({"nota: senza posti"}, GiriLinesMode::Limit).fault, GiriLinesFault::Missing);
    EXPECT_EQ(parse_giri_lines({"posti: 3", "posti: 4"}, GiriLinesMode::Limit).fault, GiriLinesFault::RepeatedField);
    EXPECT_EQ(parse_giri_lines({"strada: salgono_tutti"}, GiriLinesMode::Limit).fault, GiriLinesFault::UnknownField);
    const GiriLines b = parse_giri_lines({"strada: mezzo piu' grande", "mezzo: ALFA-05"}, GiriLinesMode::Choice);
    EXPECT_EQ(b.fault, GiriLinesFault::None);
    EXPECT_EQ(b.way, GiroWay::BiggerVehicle);
    EXPECT_EQ(b.vehicle, "ALFA-05");
    EXPECT_EQ(parse_giri_lines({"strada: salgono_tutti"}, GiriLinesMode::Choice).way, GiroWay::AllBoard);
    EXPECT_EQ(parse_giri_lines({"strada: secondo giro"}, GiriLinesMode::Choice).way, GiroWay::SecondGiro);
    EXPECT_EQ(parse_giri_lines({"strada: tutti a piedi"}, GiriLinesMode::Choice).fault, GiriLinesFault::Way);
    EXPECT_EQ(parse_giri_lines({"strada: salgono_tutti", "mezzo: ALFA-05"}, GiriLinesMode::Choice).fault, GiriLinesFault::VehicleWithoutBigger);
    EXPECT_EQ(parse_giri_lines({"strada: mezzo_piu_grande", "mezzo: ALFA 05!"}, GiriLinesMode::Choice).fault, GiriLinesFault::Code);
    EXPECT_EQ(parse_giri_lines({"mezzo: ALFA-05"}, GiriLinesMode::Choice).fault, GiriLinesFault::Missing);
}

// K-028: il catalogo sceglie le parole dal numero ({numero:=zero|uno|due}): il nucleo da' solo il numero, le parole stanno nel catalogo.
TEST(Posti, SceltaDelTestoNelCatalogo) {
    const Lettura l = punti::lettura(pacchetto_dimostrazione());
    const std::vector<std::string> v = messaggi(l, posti_di(l).problems);
    EXPECT_TRUE(contiene(v, "oltre il limite del servizio 4000911 (15)"));
    EXPECT_TRUE(contiene(v, "1 oltre il limite del giro (5)"));
    EXPECT_TRUE(contiene(v, "un mezzo piu' grande (nessun mezzo dell'azienda ha abbastanza posti;"));
}
