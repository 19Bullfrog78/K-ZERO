// K-Zero - prove di K-CTR-256 (K-047, punto 3): il mezzo non e' dove comincia la corsa. Dati inventati (il demo, con un turno di prova o due).
#include "problemi_mostrati.hpp"
#include "salti_mezzo.hpp"
#include "turni_prove.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::turni;

namespace {

using R = std::vector<std::string>;
const char *kPresa = "attivita: PRESA / L-RIMESSA-ALFA / 07:15-07:30", *kVuoto = "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1",
           *kPrima = "corsa: C-X-1", *kSeconda = "corsa: C-X-2", *kRientro = "attivita: VUOTO / F-STAZIONE / verso L-RIMESSA-ALFA / 08:58-09:06 / km vuoti 1";   // X-1: stazione - Pradello; X-2: al contrario

const PacchettoInMemoria& base() {
    static const PacchettoInMemoria m = [] {
        PacchettoInMemoria x = alla_2(pacchetto_demo());
        cambia(x, "corse.json", [](JsonDati& d) {
            for (const auto& [da, nome] : std::map<std::string, std::string>{{"C-LIN-533", "C-X-1"}, {"C-LIN-537", "C-X-2"}}) {
                JsonDati c = per_codice_json(d["corse"], da);
                c["codice"] = nome;
                d["corse"].push_back(c);
            }
        });
        return x;
    }();
    return m;
}
PacchettoInMemoria con(const PacchettoInMemoria& m, const std::string& turno, const R& elementi, const std::string& mezzo = "ALFA-X30", const std::string& fine = "L-RIMESSA-ALFA",
                       const std::string& inizio = "L-RIMESSA-ALFA", const std::string& calendario = "CAL-LV-FER") {
    R r = {"calendario: " + calendario, "mezzo: " + mezzo, "inizio: " + inizio, "fine: " + fine};
    r.insert(r.end(), elementi.begin(), elementi.end());
    return passo_turno(m, "nuovo-turno", riga("--turno " + turno + " --azienda ALFA --ruolo autista --accetta-errori"), r).m;
}
std::vector<Problem> salti(const PacchettoInMemoria& m) {
    const Lettura l = lettura(m);
    std::vector<Problem> v;
    for (Problem& p : check_package(l.pacchetto))
        if (p.check == Check::ShiftVehicleJump) v.push_back(std::move(p));
    return v;
}
std::string testo(const PacchettoInMemoria& m, const std::vector<Problem>& v, kzero::api::Visibilita mostra = {true, true}) {
    const Lettura l = lettura(m);
    const kzero::api::Presentatore pr(&l.pacchetto, &l.versioni, mostra);
    std::string t;
    for (const Problem& p : v) t += pr.messaggio(p) + "\n";
    return t;
}
std::string salti_testo(const PacchettoInMemoria& m) { return testo(m, salti(m)); }
std::size_t giorni_di(const Problem& p) {
    for (const Param& x : p.params)
        if (x.kind == Param::Kind::Days) return x.days.size();
    return 0;
}
PacchettoInMemoria metri(PacchettoInMemoria m, std::optional<int> alfa, std::optional<int> beta = std::nullopt) {
    cambia(m, "aziende.json", [&](JsonDati& d) {
        d["schema_versione"] = 7;
        for (JsonDati& a : d["aziende"])
            if (const auto& x = a.at("azienda") == "ALFA" ? alfa : beta) a["stesso_posto_metri"] = *x;
    });
    return m;
}

}  // namespace

// Il demo non ha salti, su tutto l'anno; un turno fatto bene nemmeno.
TEST(SaltiDelMezzo, NessunAvvisoFalso) {
    EXPECT_EQ(salti(pacchetto_demo()).size(), 0u);
    EXPECT_EQ(salti_testo(con(base(), "T-X", {kPresa, kVuoto, kPrima, kSeconda, kRientro})), "");
}

// All'inizio, in mezzo, alla fine: un avviso solo per salto, con tutti i giorni. Sabotaggi: ognuno dei tre non guardato; un avviso al giorno.
TEST(SaltiDelMezzo, InizioInMezzoFine) {
    const PacchettoInMemoria inizio = con(base(), "T-X", {kPresa, kPrima, kSeconda, kRientro});
    std::vector<Problem> v = salti(inizio);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].variant, 0);
    EXPECT_EQ(giorni_di(v[0]), 255u);
    std::string t = testo(inizio, v);
    C_E(t, "Nel turno T-X il mezzo e' a L-RIMESSA-ALFA (Valfonda, rimessa Autoservizi Alfa), dopo l'attivita' PRESA delle 07:15, ma la corsa C-X-1 (07:52) comincia a F-STAZIONE");
    C_E(t, "metri in linea d'aria), in 255 giorni");
    C_E(t, "un'attivita' che usa il mezzo (es. un viaggio a vuoto) da L-RIMESSA-ALFA");
    C_E(salti_testo(con(base(), "T-X", {kPrima, kSeconda, kRientro})), "dove comincia il turno, ma la corsa C-X-1 (07:52) comincia a F-STAZIONE");
    const PacchettoInMemoria mezzo = con(base(), "T-X", {kPresa, kVuoto, kPrima, "attivita: PULIZIA / L-RIMESSA-ALFA / 08:30-08:40"});
    v = salti(mezzo);
    ASSERT_EQ(v.size(), 1u);
    C_E(testo(mezzo, v), "a F-PRADELLO (Pradello, Piazza), dopo la corsa C-X-1 (07:52), ma l'attivita' PULIZIA delle 08:30 comincia a L-RIMESSA-ALFA");
    const PacchettoInMemoria fine = con(base(), "T-X", {kPresa, kVuoto, kPrima, kSeconda});
    v = salti(fine);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].variant, 1);
    C_E(testo(fine, v), "alla fine il mezzo e' a F-STAZIONE (Valfonda, Stazione FVV), dopo la corsa C-X-2 (08:25), ma il turno finisce a L-RIMESSA-ALFA");
    EXPECT_EQ(v[0].where.pointer.find("/fine") != std::string::npos, true) << v[0].where.pointer;
}

// Una pausa o uno spostamento a piedi non muovono il mezzo: l'avviso resta. Sabotaggio: a piedi lo fa sparire.
TEST(SaltiDelMezzo, APiediIlMezzoRestaDovEra) {
    const std::string t = salti_testo(con(base(), "T-X", {kPresa, "attivita: A-PIEDI / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45", kPrima, kSeconda, kRientro}));
    C_E(t, "dopo l'attivita' PRESA delle 07:15, ma la corsa C-X-1 (07:52) comincia a F-STAZIONE");
    // Un turno in cui nessun elemento usa il mezzo non ha salti.
    EXPECT_EQ(salti_testo(con(base(), "T-X", {"attivita: A-PIEDI / F-STAZIONE / verso F-PRADELLO / 07:35-07:45"})), "");
}

// Il mezzo passato di mano: il primo turno non deve riportarlo, il secondo lo prende dove l'ha lasciato il primo. Sabotaggi: ogni turno da solo; il passaggio non guardato.
TEST(SaltiDelMezzo, IlPassaggioDiMano) {
    const PacchettoInMemoria primo = con(base(), "T-UNO", {kPresa, kVuoto, kPrima});
    ASSERT_EQ(salti(primo).size(), 1u);   // da solo: finisce a Pradello, e non torna in rimessa
    const PacchettoInMemoria due = con(primo, "T-DUE", {"attivita: A-PIEDI / L-RIMESSA-ALFA / verso F-PRADELLO / 08:00-08:20", kSeconda, kRientro});
    EXPECT_EQ(salti_testo(due), "");
    // Il secondo lo prende in un altro posto.
    const PacchettoInMemoria altrove = con(primo, "T-DUE", {"attivita: PULIZIA / L-RIMESSA-ALFA / 09:10-09:20"});
    const std::vector<Problem> v = salti(altrove);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].variant, 2);
    C_E(testo(altrove, v), "Il turno T-UNO lascia il mezzo a F-PRADELLO (Pradello, Piazza), dopo la corsa C-X-1 (07:52), ma nel turno T-DUE, che lo prende dopo, l'attivita' PULIZIA delle 09:10 comincia a L-RIMESSA-ALFA");
    // Solo nei giorni in cui lo prendono tutti e due: il sabato T-UNO e' da solo.
    const PacchettoInMemoria sabato = con(con(base(), "T-UNO", {kPresa, kVuoto, kPrima}, "ALFA-X30", "L-RIMESSA-ALFA", "L-RIMESSA-ALFA", "CAL-FERIALI"), "T-DUE", {kSeconda, kRientro});
    const std::vector<Problem> s = salti(sabato);
    ASSERT_EQ(s.size(), 1u);
    EXPECT_EQ(s[0].variant, 1);
    EXPECT_EQ(giorni_di(s[0]), 305u - 255u);
}

// T1: il primo turno finisce alla stessa ora in cui il secondo comincia. Non si accavallano (K-CTR-064 tace), e se il mezzo e' in un altro posto l'avviso c'e'. Sabotaggio: la stessa ora presa per
// un accavallamento.
TEST(SaltiDelMezzo, IlPassaggioAllaStessaOra) {
    const PacchettoInMemoria m = con(con(base(), "T-UNO", {kPresa, kVuoto, kPrima}), "T-DUE", {"attivita: PULIZIA / L-RIMESSA-ALFA / 08:15-08:25"});   // C-X-1 arriva a Pradello alle 08:15
    EXPECT_EQ(controlla(m).quanti("K-CTR-064"), 0);
    const std::vector<Problem> v = salti(m);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0].variant, 2);
    C_E(testo(m, v), "Il turno T-UNO lascia il mezzo a F-PRADELLO (Pradello, Piazza), dopo la corsa C-X-1 (07:52), ma nel turno T-DUE, che lo prende dopo, l'attivita' PULIZIA delle 08:15 comincia a L-RIMESSA-ALFA");
}

// T2: conta quando un turno prende il mezzo, non quando comincia: T-UNO comincia prima (una pausa alle 05:00) ma il mezzo lo prende alle 12:00, dopo T-DUE. Sabotaggio: l'ordine del piano, per
// inizio del turno.
TEST(SaltiDelMezzo, LOrdineEQuandoPrendonoIlMezzo) {
    const PacchettoInMemoria m = con(con(base(), "T-UNO", {"attivita: PAUSA / L-RIMESSA-ALFA / 05:00-05:10", "attivita: PULIZIA / L-RIMESSA-ALFA / 12:00-12:10"}), "T-DUE",
                                     {"attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 06:00-06:10 / km vuoti 1"});
    const std::vector<Problem> v = salti(m);
    ASSERT_EQ(v.size(), 1u) << testo(m, v);
    EXPECT_EQ(v[0].variant, 2);
    C_E(testo(m, v), "Il turno T-DUE lascia il mezzo a F-STAZIONE (Valfonda, Stazione FVV), dopo l'attivita' VUOTO delle 06:00, ma nel turno T-UNO, che lo prende dopo, l'attivita' PULIZIA delle 12:00 comincia a "
                     "L-RIMESSA-ALFA");
}

// Due turni che si accavallano sullo stesso mezzo: lo dice K-CTR-064, qui niente. Da assegnare: ogni turno da solo.
TEST(SaltiDelMezzo, AccavallatiODaAssegnare) {
    const PacchettoInMemoria insieme = con(con(base(), "T-UNO", {kPresa, kPrima, kRientro}), "T-DUE", {"attivita: PULIZIA / F-PRADELLO / 07:20-07:40"});
    EXPECT_GT(controlla(insieme).quanti("K-CTR-064"), 0);
    EXPECT_EQ(salti_testo(insieme), "");
    const PacchettoInMemoria soli = con(con(base(), "T-UNO", {kPresa, kVuoto, kPrima}, "da assegnare"), "T-DUE", {kSeconda, kRientro}, "da assegnare");
    const std::vector<Problem> v = salti(soli);
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].variant, 1);   // T-UNO non riporta il mezzo
    EXPECT_EQ(v[1].variant, 0);   // T-DUE lo prende in rimessa
}

// Il mezzo abituale: quello della persona prevista, anche se quel giorno e' assente; un'assegnazione del giorno vince. P-E ha ALFA-01.
TEST(SaltiDelMezzo, IlMezzoAbitualeDellaPersonaPrevista) {
    PacchettoInMemoria m = nel_turno(pacchetto_demo(), "T-SCUOLA-1", [](JsonDati& t) {
        versione(t, 1)["mezzo"] = {{"modo", "abituale"}};
        versione(t, 1)["elementi"].erase(versione(t, 1)["elementi"].begin() + 2);   // senza il rientro: il mezzo resta alle medie
    });
    // Assente per una settimana: il turno resta scoperto, ma il mezzo previsto e' lo stesso. (Chi fa davvero il turno puo' dipendere dal tipo di servizio, K-014.)
    cambia(m, "assenze.json", [](JsonDati& d) { d["assenze"].push_back({{"persona", "P-E"}, {"tipo", "FERIE"}, {"dal", "2026-11-09"}, {"al", "2026-11-13"}}); });
    // Il giovedi' T-VAL-4 usa ALFA-01 dopo, e comincia in rimessa: il passaggio. Gli altri giorni la fine.
    const std::vector<Problem> v = salti(m);
    ASSERT_EQ(v.size(), 2u) << testo(m, v);
    std::map<int, std::size_t> quanti;
    for (const Problem& p : v) quanti[p.variant] = giorni_di(p);
    const PacchettoInMemoria scritto = nel_turno(m, "T-SCUOLA-1", [](JsonDati& t) { versione(t, 1)["mezzo"] = {{"modo", "preciso"}, {"codice", "ALFA-01"}}; });
    std::map<int, std::size_t> con_il_codice;
    for (const Problem& p : salti(scritto)) con_il_codice[p.variant] = giorni_di(p);
    EXPECT_EQ(quanti, con_il_codice);
    EXPECT_GT(quanti[2], 0u);
}

// Due luoghi vicinissimi (D4): i metri li scrive l'azienda; senza il numero l'avviso c'e', con i metri. In un passaggio tra due aziende serve il numero di tutte e due, e vale il
// piu' piccolo. Senza coordinate, o con un luogo privato, l'avviso c'e'. Sabotaggi: il numero di una sola; il piu' grande; la distanza di un luogo privato detta.
TEST(SaltiDelMezzo, DueLuoghiVicini) {
    PacchettoInMemoria m = base();   // F-VICINA a circa 100 metri dalla stazione
    cambia(m, "luoghi.json", [](JsonDati& d) {
        JsonDati l = per_codice_json(d["luoghi"], "F-STAZIONE");
        l["codice"] = "F-VICINA";
        l["nome"] = "Stazione, lato bar";
        l.erase("codici_esterni");
        l["coordinate"]["lat"] = l["coordinate"]["lat"].get<double>() + 0.0009;
        d["luoghi"].push_back(l);
    });
    const char* fino_a_vicina = "attivita: VUOTO / L-RIMESSA-ALFA / verso F-VICINA / 07:35-07:45 / km vuoti 1";
    const PacchettoInMemoria x = con(m, "T-X", {kPresa, fino_a_vicina, kPrima, kSeconda, kRientro});
    C_E(salti_testo(x), "comincia a F-STAZIONE (Valfonda, Stazione FVV) (100 metri in linea d'aria)");
    EXPECT_EQ(salti_testo(metri(x, 150)), "");
    EXPECT_EQ(salti(metri(x, 99)).size(), 1u);
    EXPECT_EQ(salti(metri(x, std::nullopt, 150)).size(), 1u);   // il numero e' di un'altra azienda
    // Il passaggio tra due aziende: T-B di BETA prende il mezzo di ALFA.
    PacchettoInMemoria y = con(m, "T-X", {kPresa, "attivita: VUOTO / L-RIMESSA-ALFA / verso F-VICINA / 07:35-07:45 / km vuoti 1"});
    y = passo_turno(y, "nuovo-turno", riga("--turno T-B --azienda BETA --ruolo autista --accetta-errori"),
                    {"calendario: CAL-LV-FER", "mezzo: ALFA-X30", "inizio: L-RIMESSA-BETA", "fine: F-STAZIONE", "attivita: SOSTA / F-STAZIONE / 09:00-09:10"}).m;
    EXPECT_EQ(salti(y).size(), 1u);
    EXPECT_EQ(salti(metri(y, 150)).size(), 1u);
    EXPECT_EQ(salti(metri(y, std::nullopt, 150)).size(), 1u);
    EXPECT_EQ(salti(metri(y, 150, 99)).size(), 1u);
    EXPECT_EQ(salti(metri(y, 150, 120)).size(), 0u);
    // Senza coordinate, e con un luogo privato.
    PacchettoInMemoria senza = metri(x, 500);
    cambia(senza, "luoghi.json", [](JsonDati& d) { per_codice_json(d["luoghi"], "F-VICINA").erase("coordinate"); });
    C_E(salti_testo(senza), "(distanza non nota: mancano le coordinate)");
    const PacchettoInMemoria casa = metri(con(m, "T-X", {"attivita: PULIZIA / PR-01 / 07:00-07:10"}, "ALFA-X30", "PR-01"), 500);
    const std::vector<Problem> v = salti(casa);
    ASSERT_EQ(v.size(), 1u);
    NON_C_E(testo(casa, v), "metri");
    NON_C_E(testo(casa, v, {false, false}), "PR-01 (");
    // Oltre 500 metri lo schema lo rifiuta.
    EXPECT_THROW(salti(metri(x, 501)), std::logic_error);
    EXPECT_THROW(salti(metri(x, 0)), std::logic_error);
}

// Chi non puo' aprire i dati personali: il controllo non e' fatto, e lo dicono kzero controlla e kzero turni. Sabotaggio: un elenco vuoto, come se non ci fossero salti.
TEST(SaltiDelMezzo, SenzaIDatiPersonaliNonEFatto) {
    const PacchettoInMemoria m = con(base(), "T-X", {kPresa, kPrima, kSeconda, kRientro});
    const auto con_permessi = [&](const std::string& comando, bool personali, bool json) {
        kzero::api::Parametri p;
        p.argomenti = {"prova"};
        p.turno = comando == "turni" ? "T-X" : "";
        p.formato = json ? kzero::api::Formato::Json : kzero::api::Formato::Testo;
        kzero::api::accesso::LetturaPerComando lc;
        lc.lettura = lettura(m);
        lc.lettura.leggibili = lc.visibilita = {personali, false};
        const auto& c = *kzero::api::trova_comando(comando);
        return (comando == "turni" ? kzero::api::turni_su(c, p, std::move(lc)) : kzero::api::controlla_su(c, p, std::move(lc))).uscita;
    };
    C_E(con_permessi("turni", true, false), "SALTO: il mezzo e' a L-RIMESSA-ALFA (Valfonda, rimessa Autoservizi Alfa), dopo l'attivita' PRESA delle 07:15, ma la corsa C-X-1 (07:52) comincia a F-STAZIONE");
    C_E(con_permessi("controlla", true, false), "K-CTR-256");
    const std::string senza = con_permessi("turni", false, false);
    NON_C_E(senza, "SALTO");
    C_E(senza, "(K-CTR-256): non controllato, servono i dati personali");
    EXPECT_TRUE(JsonDati::parse(con_permessi("turni", false, true)).at("turni")[0].at("versioni")[0].at("salti_del_mezzo").is_null());
    C_E(con_permessi("controlla", false, false), "K-CTR-256");   // nella riga dei controlli non fatti
    NON_C_E(con_permessi("controlla", false, false), "Nel turno T-X il mezzo e'");
}

// Il salto nasce dal comando, e l'uscita lo dice; un'attivita' che serve a una corsa ferma quel giorno non c'e', e il mezzo si segue lo stesso.
TEST(SaltiDelMezzo, NellUscitaDeiComandi) {
    const PacchettoInMemoria bene = con(base(), "T-X", {kPresa, kVuoto, kPrima, kSeconda, kRientro});
    const Passo p = passo_turno(bene, "cambia-turno", riga("--turno T-X --dal 2027-02-01"), {"togli: VUOTO 07:35"});
    C_E(p.uscita, "Avviso nuovo K-CTR-256: Nel turno T-X il mezzo e' a L-RIMESSA-ALFA");
    C_E(p.uscita, "in 150 giorni tra il 2027-02-01");
}
