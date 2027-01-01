// K-Zero - prove dei comandi dei turni (K-047, punto 2): nuovo-turno, cambia-turno, correggi-turno, fine-turno, togli-turno, turni. Dati inventati (il demo).
#include <random>
#include <regex>

#include "turni_prove.hpp"
#include "turni_righe.hpp"
#include "turni_storia.hpp"

using namespace kzero;
using namespace kzero::prove;
using namespace kzero::prove::turni;

namespace {

const PacchettoInMemoria& demo_2() {
    static const PacchettoInMemoria m = alla_2(pacchetto_demo());
    return m;
}
using R = std::vector<std::string>;
// Un turno intero, con le righe non in ordine: presa del mezzo, viaggio a vuoto, due corse nuove (copie di quelle di linea, che nessun turno fa), pausa, rientro.
const PacchettoInMemoria& con_corse() {
    static const PacchettoInMemoria m = [] {
        PacchettoInMemoria x = demo_2();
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
const R kMattina = {"nome: Mattina", "calendario: CAL-LV-FER", "mezzo: ALFA-X30", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA",
                    "corsa: C-X-2", "attivita: VUOTO / F-STAZIONE / verso L-RIMESSA-ALFA / 08:58-09:06 / km vuoti 1", "corsa: C-X-1",
                    "attivita': PRESA / L-RIMESSA-ALFA / 07:15-07:30", "attivita: ATTESA / F-PRADELLO / 08:15-08:25",
                    "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1 / serve a C-X-1", "nota: Turno di prova."};
const char* kNuovo = "--turno T-MATTINA --azienda ALFA --ruolo autista";
const PacchettoInMemoria& con_mattina() {
    static const PacchettoInMemoria m = passo_turno(con_corse(), "nuovo-turno", riga(kNuovo), kMattina).m;
    return m;
}
std::vector<std::string> indicati(const PacchettoInMemoria& m, const std::string& turno, int numero = 1) {
    const JsonDati d = JsonDati::parse(elenco_turni(m, riga("--turno " + turno), true).uscita);
    std::vector<std::string> v;
    for (const JsonDati& x : d.at("turni")[0].at("versioni"))
        if (x.at("versione") == numero)
            for (const JsonDati& e : x.at("elementi")) v.push_back(e.at("come_si_indica").get<std::string>());
    return v;
}
std::map<Day, std::string> giornate_del_turno(const PacchettoInMemoria& m, const std::string& turno, const char* dal, const char* al) {
    const Lettura l = lettura(m);
    const Planner piano(l.pacchetto);
    std::map<Day, std::string> out;
    for (Day d = giorno(dal); d <= giorno(al); ++d) {
        ShiftDay x;
        if (!piano.what_it_does(*piano.index().shift(turno), d, x)) continue;
        JsonDati e = JsonDati::array();
        for (const PlannedItem& i : x.items) e.push_back(kzero::api::turni::elemento_json(*i.item));
        out[d] = kzero::api::turni::contenuto_json(*x.version).at("mezzo").dump() + e.dump();
    }
    return out;
}
int errori(const PacchettoInMemoria& m) { return controlla(m).errori_nei_dati; }
int da_assegnare(const PacchettoInMemoria& m, const std::string& turno, const char* d) { return versione_del(lettura(m), turno, giorno(d)); }

}  // namespace

#define ERRORE(m, comando, parametri, righe, codice, pezzo)              \
    do {                                                                 \
        const std::string e_ = errore_turno(m, comando, riga(parametri), righe); \
        EXPECT_TRUE(contiene(e_, codice)) << e_;                         \
        EXPECT_TRUE(contiene(e_, pezzo)) << "manca \"" << (pezzo) << "\" in:\n" << e_; \
    } while (false)

// --- nuovo-turno ------------------------------------------------------------------------------------------------------------------------------------------------------

// Le righe in un ordine qualunque: gli elementi vanno in ordine di orario. Sabotaggio: l'ordine delle righe.
TEST(TurniComandi, NuovoTurno) {
    const Passo p = passo_turno(con_corse(), "nuovo-turno", riga(kNuovo), kMattina);
    C_E(p.uscita, "Turno T-MATTINA \"Mattina\": nuovo, azienda ALFA, autista. Vale sempre.");
    C_E(p.uscita, "dopo:  07:15-09:06 (1 ora e 51 minuti), km a pieno 30,2, a vuoto 2, mezzo ALFA-X30");
    C_E(p.uscita, "prima: il turno non c'e'");
    C_E(p.uscita, "Nessuno fa ancora il turno T-MATTINA");
    EXPECT_EQ(indicati(p.m, "T-MATTINA"), (R{"PRESA 07:15", "VUOTO 07:35", "C-X-1", "ATTESA 08:15", "C-X-2", "VUOTO 08:58"}));
    EXPECT_EQ(errori(p.m), 0);
    const JsonDati t = turno_json(p.m, "T-MATTINA");
    EXPECT_EQ(t.at("scritta").at("utente"), "TITOLARE");
    EXPECT_EQ(t.at("versioni")[0].at("scritta").at("data"), "2026-10-01");
    EXPECT_FALSE(t.at("versioni")[0].contains("quando"));
    EXPECT_EQ(documento(p.m, "turni.json").at("schema_versione"), 2);
    EXPECT_FALSE(nella_giornata(p.m, "2026-10-15", "T-MATTINA").is_null());
    // Solo un periodo e certi giorni.
    const Passo q = passo_turno(con_corse(), "nuovo-turno", riga(std::string(kNuovo) + " --dal 2026-11-02 --al 2026-11-30 --giorni \"martedi', giovedi\""), kMattina);
    EXPECT_EQ(giornate_del_turno(q.m, "T-MATTINA", "2026-09-01", "2027-08-31").size(), 8u);
    // Cosa manca, e i valori che non vanno.
    ERRORE(con_corse(), "nuovo-turno", kNuovo, R{"nome: Senza niente"}, "K-ERR-079", "serve anche \"calendario: ...\"; \"mezzo: ...\"");
    ERRORE(con_corse(), "nuovo-turno", "--turno T-X --azienda ALFA", kMattina, "K-ERR-0", "serve --ruolo");
    ERRORE(con_corse(), "nuovo-turno", "--turno T-X --azienda GAMMA --ruolo autista", kMattina, "K-ERR-079", "l'azienda GAMMA non c'e'");
    for (const auto& [vecchia, nuova, pezzo] : std::vector<std::tuple<std::string, std::string, std::string>>{
             {"corsa: C-X-2", "corsa: C-NIENTE", "la corsa C-NIENTE non c'e'"},
             {"corsa: C-X-2", "corsa: C-X-2 / da L-SUP", "la corsa C-X-2 non passa da L-SUP"},
             {"mezzo: ALFA-X30", "mezzo: ALFA-99", "il mezzo ALFA-99 non c'e'"},
             {"inizio: L-RIMESSA-ALFA", "inizio: L-NIENTE", "il luogo L-NIENTE non c'e'"},
             {"calendario: CAL-LV-FER", "calendario: CAL-NIENTE", "il calendario CAL-NIENTE non c'e'"},
             {"nota: Turno di prova.", "competenze: VOLARE", "non ha la competenza VOLARE"},
             {"attivita: ATTESA / F-PRADELLO / 08:15-08:25", "attivita: BALLO / F-PRADELLO / 08:15-08:25", "non ha l'attivita' BALLO"}}) {
        R r = kMattina;
        *std::find(r.begin(), r.end(), vecchia) = nuova;
        ERRORE(con_corse(), "nuovo-turno", kNuovo, r, "K-ERR-079", pezzo);
    }
}

// Un codice gia' usato si rifiuta, anche da un altro elemento o da un turno tolto (dal comando, o a mano dal file), e il messaggio ne propone uno libero (D3).
// Sabotaggi: codici_visti non scritto; il codice proposto gia' usato.
TEST(TurniComandi, IlCodiceNonSiRiusa) {
    ERRORE(con_mattina(), "nuovo-turno", kNuovo, kMattina, "K-ERR-079", "il codice T-MATTINA c'e' gia'; e' libero T-MATTINA-2");
    ERRORE(con_mattina(), "nuovo-turno", "--turno C-X-1 --azienda ALFA --ruolo autista", kMattina, "K-ERR-079", "il codice C-X-1 c'e' gia'");
    const PacchettoInMemoria tolto = passo_turno(con_mattina(), "togli-turno", riga("--turno T-MATTINA")).m;
    ERRORE(tolto, "nuovo-turno", kNuovo, kMattina, "K-ERR-079", "era di un turno che non c'e' piu', e non si riusa; e' libero T-MATTINA-2");
    PacchettoInMemoria a_mano = con_mattina();
    cambia(a_mano, "turni.json", [](JsonDati& d) {
        JsonDati& t = d["turni"];
        t.erase(std::find_if(t.begin(), t.end(), [](const JsonDati& x) { return x.at("codice") == "T-MATTINA"; }));
    });
    ERRORE(a_mano, "nuovo-turno", kNuovo, kMattina, "K-ERR-079", "era di un turno che non c'e' piu'");
    // Un turno del file di prima, tolto a mano dopo che un comando l'ha visto.
    cambia(a_mano, "turni.json", [](JsonDati& d) { d["turni"].erase(d["turni"].begin()); });   // T-PRIMO, usato: qui conta solo il codice
    cambia(a_mano, "rotazioni.json", [](JsonDati& d) { d["rotazioni"].erase(d["rotazioni"].begin()); });
    ERRORE(a_mano, "nuovo-turno", "--turno T-PRIMO --azienda ALFA --ruolo autista", kMattina, "K-ERR-079", "era di un turno che non c'e' piu'");
}

TEST(TurniComandi, CopiaDiUnAltro) {
    const Passo p = passo_turno(con_mattina(), "nuovo-turno", riga("--turno T-SAB --copia T-MATTINA"), {"calendario: CAL-SAB-FER", "nome: Sabato", "mezzo: da assegnare"});
    C_E(p.uscita, "copia di T-MATTINA");
    JsonDati a = turno_json(p.m, "T-MATTINA").at("versioni")[0], b = turno_json(p.m, "T-SAB").at("versioni")[0];
    EXPECT_EQ(a.at("elementi"), b.at("elementi"));
    EXPECT_EQ(b.at("calendario"), "CAL-SAB-FER");
    EXPECT_EQ(turno_json(p.m, "T-SAB").at("azienda"), "ALFA");
    // Dal lunedi' al sabato, solo la domenica: in sei giorni un giorno della settimana manca, e non resta niente (T4). Sabotaggio: sei giorni presi per una settimana intera.
    ERRORE(con_mattina(), "nuovo-turno", "--turno T-SAB --copia T-MATTINA --dal 2027-02-01 --al 2027-02-06 --giorni domenica", R{"calendario: CAL-SEMPRE"}, "K-ERR-079",
           "tra --dal e --al non c'e' nessuno dei giorni di --giorni");
    EXPECT_NO_THROW(passo_turno(con_mattina(), "nuovo-turno", riga("--turno T-SAB --copia T-MATTINA --dal 2027-02-01 --al 2027-02-07 --giorni domenica --accetta-errori"), {"calendario: CAL-SEMPRE"}));
    // Un'altra azienda: si puo' (P2), se ha le stesse attivita'.
    ERRORE(con_mattina(), "nuovo-turno", "--turno T-B --copia T-MATTINA --azienda BETA", R{"calendario: CAL-SAB-FER"}, "K-ERR", "");
    // Con piu' versioni si dice quale.
    const PacchettoInMemoria due = passo_turno(con_mattina(), "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01"), {"mezzo: da assegnare"}).m;
    ERRORE(due, "nuovo-turno", "--turno T-SAB --copia T-MATTINA", R{"calendario: CAL-SAB-FER"}, "K-ERR-079", "--versione 2 (dal 2027-02-01)");
    const PacchettoInMemoria tre = passo_turno(due, "nuovo-turno", riga("--turno T-SAB --copia T-MATTINA --versione 2"), {"calendario: CAL-SAB-FER"}).m;
    EXPECT_EQ(turno_json(tre, "T-SAB").at("versioni")[0].at("mezzo").at("modo"), "da_assegnare");
    EXPECT_FALSE(turno_json(tre, "T-SAB").at("versioni")[0].contains("nata_da"));
}

// --- cambia-turno --------------------------------------------------------------------------------------------------------------------------------------------------------

// I giorni prima di X non cambiano mai; da X in poi il cambio; chi fa il turno resta (le rotazioni puntano al codice). Sabotaggi: un giorno prima di X; il primo giorno senza
// turno, o con due versioni; la rotazione che non trova piu' il turno.
TEST(TurniComandi, CambiaDaUnaData) {
    const PacchettoInMemoria& m = demo_2();
    const Passo p = passo_turno(m, "cambia-turno", riga("--turno T-PRIMO --dal 2027-02-01"), {"togli: PAUSA 09:10", "orario: VUOTO 07:35 / 07:32-07:42"});
    C_E(p.uscita, "Turno T-PRIMO: versione 2 nuova, vale dal 2027-02-01; parte dalla versione 1.");
    C_E(p.uscita, "versione 1: con meno giorni, fino al 2027-01-31");
    C_E(p.uscita, "Cosa cambia: elementi.");
    const auto a = giornate_del_turno(m, "T-PRIMO", "2026-09-01", "2027-08-31"), b = giornate_del_turno(p.m, "T-PRIMO", "2026-09-01", "2027-08-31");
    ASSERT_EQ(a.size(), b.size());
    int cambiate = 0;
    for (const auto& [d, x] : a) {
        ASSERT_TRUE(b.count(d)) << text_from_day(d);
        EXPECT_EQ(x == b.at(d), d < giorno("2027-02-01")) << text_from_day(d);
        cambiate += x != b.at(d);
    }
    C_E(p.uscita, "Giornate che cambiano: " + std::to_string(cambiate) + " giornate");
    EXPECT_EQ(giornata(m, "2027-01-29").uscita, giornata(p.m, "2027-01-29").uscita);
    EXPECT_EQ(nella_giornata(m, "2027-02-01", "T-PRIMO").at("persona"), nella_giornata(p.m, "2027-02-01", "T-PRIMO").at("persona"));
    EXPECT_FALSE(nella_giornata(p.m, "2027-02-01", "T-PRIMO").at("persona").is_null());
    EXPECT_EQ(errori(p.m), 0);
    // Le giornate gia' passate alla data del comando si dicono.
    C_E(passo_turno(m, "cambia-turno", riga("--turno T-PRIMO --dal 2026-09-28"), {"nota: Nuova"}).uscita, "cambiano anche giorni gia' passati alla data del comando (2026-10-01): 3 giornate, dal 2026-09-28 al 2026-09-30");
    NON_C_E(p.uscita, "gia' passati");
    ERRORE(m, "cambia-turno", "--turno T-PRIMO --dal 2027-02-01", R{"mezzo: ALFA-05"}, "K-ERR-079", "non cambierebbe niente");
    ERRORE(m, "cambia-turno", "--turno T-NIENTE --dal 2027-02-01", R{"mezzo: ALFA-05"}, "K-ERR-080", "Il turno 'T-NIENTE' non c'e'");
}

// "Il martedi' un mezzo piu' grande, da febbraio a marzo": due versioni, e gli altri giorni restano com'erano. Sabotaggio: il cambio che tocca gli altri giorni.
TEST(TurniComandi, SoloIlMartediFinoAUnaData) {
    const Passo p = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01 --al 2027-03-31 --giorni martedi"), {"mezzo: ALFA-07"});
    const JsonDati t = turno_json(p.m, "T-SCUOLA-1");
    ASSERT_EQ(t.at("versioni").size(), 2u);
    EXPECT_EQ(t.at("versioni")[0].at("quando"),
              JsonDati::parse(R"([{"al":"2027-01-31"},{"dal":"2027-02-01","al":"2027-03-31","giorni":["lunedi","mercoledi","giovedi","venerdi","sabato","domenica"]},{"dal":"2027-04-01"}])"));
    EXPECT_EQ(t.at("versioni")[1].at("quando"), JsonDati::parse(R"([{"dal":"2027-02-01","al":"2027-03-31","giorni":["martedi"]}])"));
    EXPECT_EQ(t.at("versioni")[1].at("nata_da"), 1);
    const auto a = giornate_del_turno(demo_2(), "T-SCUOLA-1", "2026-09-01", "2027-08-31"), b = giornate_del_turno(p.m, "T-SCUOLA-1", "2026-09-01", "2027-08-31");
    ASSERT_EQ(a.size(), b.size());
    for (const auto& [d, x] : a) {
        const bool cambia = d >= giorno("2027-02-01") && d <= giorno("2027-03-31") && weekday_of(d) == Weekday::Tuesday;
        EXPECT_EQ(x != b.at(d), cambia) << text_from_day(d);
    }
    // Togliendola, la 1 torna esattamente com'era.
    const PacchettoInMemoria q = passo_turno(p.m, "togli-turno", riga("--turno T-SCUOLA-1 --versione 2")).m;
    EXPECT_FALSE(turno_json(q, "T-SCUOLA-1").at("versioni")[0].contains("quando"));
    EXPECT_EQ(giornate_del_turno(q, "T-SCUOLA-1", "2026-09-01", "2027-08-31"), a);
}

// Piu' versioni nel periodo: ci si ferma, con il comando pronto per ognuna (D2). I comandi pronti riescono.
TEST(TurniComandi, PiuVersioniNelPeriodo) {
    const PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01 --al 2027-03-31 --giorni martedi"), {"mezzo: ALFA-07"}).m;
    for (const char* parametri : {"--turno T-SCUOLA-1 --dal 2027-03-01", "--turno T-SCUOLA-1 --dal 2027-03-01 --al 2027-03-20", "--turno T-SCUOLA-1 --dal 2026-10-01"}) {
        const std::string e = errore_turno(m, "cambia-turno", riga(parametri), {"nota: Nuova"});
        C_E(e, "K-ERR-079");
        C_E(e, "valgono piu' versioni del turno T-SCUOLA-1");
        std::vector<std::string> pronti;
        static const std::regex re("kzero ([a-z]+-turno) ([^;]*--versione [0-9]+)");
        for (std::sregex_iterator i(e.begin(), e.end(), re), fine; i != fine; ++i) pronti.push_back((*i)[1].str() + " " + (*i)[2].str());
        ASSERT_EQ(pronti.size(), 2u) << e;
        PacchettoInMemoria x = m;
        for (const std::string& c : pronti) {
            const std::size_t dove = c.find(' ');
            ASSERT_NO_THROW(x = passo_turno(x, c.substr(0, dove), riga(c.substr(dove + 1)), {"nota: Nuova"}).m) << c;
        }
        EXPECT_EQ(errori(x), 0);
        // Nel periodo tutte le giornate hanno la nota nuova.
        kzero::api::Parametri q;
        riga(parametri)(q);
        for (Day d = *q.dal; d <= q.al.value_or(giorno("2027-08-31")); d += 3) {
            const JsonDati t = nella_giornata(x, text_from_day(d).c_str(), "T-SCUOLA-1");
            if (t.is_null()) continue;
            EXPECT_EQ(t.at("nota"), "Nuova") << text_from_day(d);
        }
    }
}

// Di chi sono i giorni (P4): --al oltre la fine della versione, tutti i giorni di una versione, un periodo senza turno, un calendario che quei giorni non c'e'.
TEST(TurniComandi, DiChiSonoIGiorni) {
    const PacchettoInMemoria m = passo_turno(demo_2(), "correggi-turno", riga("--turno T-RISERVA --versione 1"), {"al: 2027-04-30"}).m;
    ERRORE(m, "cambia-turno", "--turno T-RISERVA --dal 2027-04-01 --al 2027-05-31", R{"nota: X"}, "K-ERR-079", "vale fino al 2027-04-30, e --al e' dopo");
    ERRORE(m, "cambia-turno", "--turno T-RISERVA --dal 2026-09-01", R{"nota: X"}, "K-ERR-079", "resterebbe senza nessun giorno: se era scritta male e' una correzione");
    // Senza --al il cambio arriva alla fine della versione.
    Passo p = passo_turno(m, "cambia-turno", riga("--turno T-RISERVA --dal 2027-04-01"), {"nota: X"});
    EXPECT_EQ(turno_json(p.m, "T-RISERVA").at("versioni")[1].at("quando"), JsonDati::parse(R"([{"dal":"2027-04-01","al":"2027-04-30"}])"));
    // Un periodo senza turno: si copia l'ultima versione di prima, senza legame; togliendola, quei giorni tornano senza turno.
    p = passo_turno(m, "cambia-turno", riga("--turno T-RISERVA --dal 2027-06-01 --al 2027-06-30"), {"nota: Estate"});
    C_E(p.uscita, "In quel periodo il turno non c'era: la versione 2 parte dal contenuto della versione 1");
    EXPECT_FALSE(turno_json(p.m, "T-RISERVA").at("versioni")[1].contains("nata_da"));
    EXPECT_FALSE(nella_giornata(p.m, "2027-06-04", "T-RISERVA").is_null());
    const Passo q = passo_turno(p.m, "togli-turno", riga("--turno T-RISERVA --versione 2"));
    C_E(q.uscita, "I suoi giorni restano senza turno");
    C_E(q.uscita, "Giorni che restano senza il turno: ");
    EXPECT_EQ(giornate_del_turno(q.m, "T-RISERVA", "2026-09-01", "2027-08-31"), giornate_del_turno(m, "T-RISERVA", "2026-09-01", "2027-08-31"));
    ERRORE(m, "cambia-turno", "--turno T-RISERVA --dal 2027-06-01 --giorni domenica", R{"nota: X"}, "K-ERR-079", "il calendario CAL-MAR-VEN non c'e' mai");
    ERRORE(m, "cambia-turno", "--turno T-RISERVA --dal 2027-06-02 --al 2027-06-02 --giorni martedi", R{"nota: X"}, "K-ERR-079", "non c'e' nessuno dei giorni di --giorni");
}

// --- correggi-turno -------------------------------------------------------------------------------------------------------------------------------------------------------

TEST(TurniComandi, CorreggiUnaVersione) {
    const Passo p = passo_turno(demo_2(), "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), {"sostituisci VUOTO 07:37: attivita: VUOTO / L-MEDIE / verso L-RIMESSA-ALFA / 07:38-07:55 / km vuoti 3,5"});
    C_E(p.uscita, "Turno T-SCUOLA-1: corretta la versione 1");
    C_E(p.uscita, "cambiano anche giorni gia' passati alla data del comando (2026-10-01)");
    const JsonDati v = turno_json(p.m, "T-SCUOLA-1").at("versioni")[0];
    EXPECT_EQ(v.at("correzioni")[0].at("cosa"), JsonDati({"elementi"}));
    EXPECT_EQ(v.at("elementi")[2].at("dalle"), "07:38");
    // Il nome, senza --versione; l'azienda e il ruolo no, e il messaggio dice come si fa e chi aggiornare (P2).
    const Passo n = passo_turno(demo_2(), "correggi-turno", riga("--turno T-SCUOLA-1"), {"nome: Scuola del mattino"});
    EXPECT_EQ(turno_json(n.m, "T-SCUOLA-1").at("nome"), "Scuola del mattino");
    C_E(n.uscita, "Giornate che cambiano: nessuna");
    EXPECT_FALSE(turno_json(passo_turno(n.m, "correggi-turno", riga("--turno T-SCUOLA-1"), {"nome: nessuno"}).m, "T-SCUOLA-1").contains("nome"));
    ERRORE(demo_2(), "correggi-turno", "--turno T-PRIMO", R{"azienda: BETA"}, "K-ERR-079", "kzero nuovo-turno --turno T-PRIMO-2 --copia T-PRIMO");
    ERRORE(demo_2(), "correggi-turno", "--turno T-PRIMO --versione 1", R{"ruolo: assistente"}, "K-ERR-079", "Poi si aggiorna chi lo usa: la rotazione ROT-ALFA");
    ERRORE(demo_2(), "correggi-turno", "--turno T-PRIMO --versione 4", R{"nota: X"}, "K-ERR-080", "non ha la versione 4 (ha: 1)");
    ERRORE(demo_2(), "correggi-turno", "--turno T-PRIMO", R{"mezzo: ALFA-05"}, "K-ERR-050", "non e' tra i valori");
}

// Le date corrette: i giorni lasciati tornano alla versione da cui era nata, quelli in piu' si prendono solo da li' (P4). Sabotaggi: i giorni lasciati persi; quelli presi a
// un'altra versione.
TEST(TurniComandi, CorreggiLeDate) {
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-RISERVA --dal 2027-02-01"), {"nota: Due"}).m;
    const auto quale = [](const PacchettoInMemoria& x, const char* d) { return da_assegnare(x, "T-RISERVA", d); };
    EXPECT_EQ(quale(m, "2027-01-26"), 1);   // il martedi' e il venerdi' di scuola
    EXPECT_EQ(quale(m, "2027-02-02"), 2);
    const PacchettoInMemoria tardi = passo_turno(m, "correggi-turno", riga("--turno T-RISERVA --versione 2"), {"dal: 2027-03-01"}).m;
    EXPECT_EQ(quale(tardi, "2027-02-26"), 1);
    EXPECT_EQ(quale(tardi, "2027-03-02"), 2);
    const PacchettoInMemoria presto = passo_turno(m, "correggi-turno", riga("--turno T-RISERVA --versione 2"), {"dal: 2027-01-01", "giorni: martedi, mercoledi"}).m;
    EXPECT_EQ(quale(presto, "2027-01-12"), 2);
    EXPECT_EQ(quale(presto, "2027-01-15"), 1);   // venerdi'
    EXPECT_EQ(quale(presto, "2027-06-04"), 1);
    EXPECT_EQ(turno_json(presto, "T-RISERVA").at("versioni")[1].at("correzioni")[0].at("cosa"), JsonDati({"dal", "giorni"}));
    // Tutti i giorni della madre: no.
    ERRORE(m, "correggi-turno", "--turno T-RISERVA --versione 2", R{"dal: nessuno"}, "K-ERR-079", "la versione 1 (fino al 2027-01-31) resterebbe senza nessun giorno");
    // La 3 nasce dalla 1 e non puo' prendere i giorni della 2; la 1 non puo' riprendersi quelli della 2.
    m = passo_turno(m, "cambia-turno", riga("--turno T-RISERVA --dal 2027-01-01 --al 2027-01-31"), {"nota: Tre"}).m;
    ERRORE(m, "correggi-turno", "--turno T-RISERVA --versione 3", R{"al: 2027-03-31"}, "K-ERR-079", "quei giorni li ha gia' la versione 2 (dal 2027-02-01), e la versione 3 puo' prenderli solo alla versione 1");
    ERRORE(m, "correggi-turno", "--turno T-RISERVA --versione 1", R{"al: 2027-01-31"}, "K-ERR-079", "quei giorni li ha gia' la versione 3");
    // La 1 accorciata: i giorni che lascia restano senza turno, detto e contato.
    const Passo corta = passo_turno(m, "correggi-turno", riga("--turno T-RISERVA --versione 1"), {"al: 2026-12-15"});
    C_E(corta.uscita, "i giorni che lascia restano senza turno");
    C_E(corta.uscita, "Giorni che restano senza il turno: ");
    EXPECT_EQ(quale(corta.m, "2026-12-18"), 0);
    // Piu' periodi: "giorni" sarebbe ambiguo.
    const PacchettoInMemoria q = passo_turno(demo_2(), "cambia-turno", riga("--turno T-RISERVA --dal 2027-02-01 --al 2027-02-28"), {"nota: Due"}).m;
    ERRORE(q, "correggi-turno", "--turno T-RISERVA --versione 1", R{"giorni: martedi"}, "K-ERR-079", "vale in piu' periodi");
}

// D1: un pezzo corretto in una versione che un'altra ha ancora sbagliato: lo dice, con il comando pronto, e non la corregge. Sabotaggio: non lo dice.
TEST(TurniComandi, LoStessoErroreInUnAltraVersione) {
    const PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01"), {"mezzo: ALFA-07"}).m;
    const Passo p = passo_turno(m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 2"), {"orario: VUOTO 07:37 / 07:38-07:55"});
    C_E(p.uscita, "La versione 1 (fino al 2027-01-31) ha ancora com'era: l'attivita' VUOTO delle 07:37. Se e' sbagliata anche li': kzero correggi-turno --turno T-SCUOLA-1 --versione 1, con \"orario: VUOTO 07:37 "
                  "/ 07:38-07:55\".");
    EXPECT_EQ(turno_json(p.m, "T-SCUOLA-1").at("versioni")[0].at("elementi")[2].at("dalle"), "07:37");
    const Passo q = passo_turno(p.m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), {"orario: VUOTO 07:37 / 07:38-07:55"});
    NON_C_E(q.uscita, "ha ancora com'era");
}

// --- fine-turno, togli-turno --------------------------------------------------------------------------------------------------------------------------------------------------

TEST(TurniComandi, FineEFineAnnullata) {
    const Passo p = passo_turno(demo_2(), "fine-turno", riga("--turno T-SCUOLA-1 --dal 2027-03-01"));   // un lunedi': l'ultimo giorno e' il venerdi' prima
    C_E(p.uscita, "dal 2027-03-01 non c'e' piu'. L'ultimo giorno con il turno e' il 2027-02-26.");
    C_E(p.uscita, "Lo nominano ancora: il servizio fisso SF-SCUOLA-1");
    C_E(p.uscita, "La corsa C-AM-1 resta senza turno: ");
    EXPECT_FALSE(nella_giornata(p.m, "2027-02-26", "T-SCUOLA-1").is_null());
    EXPECT_TRUE(nella_giornata(p.m, "2027-03-01", "T-SCUOLA-1").is_null());
    ERRORE(p.m, "fine-turno", "--turno T-SCUOLA-1 --dal 2027-04-01", R{}, "K-ERR-079", "finisce gia' il 2027-03-01");
    ERRORE(p.m, "cambia-turno", "--turno T-SCUOLA-1 --dal 2027-04-01", R{"nota: X"}, "K-ERR-079", "finisce il 2027-03-01");
    const Passo q = passo_turno(p.m, "fine-turno", riga("--turno T-SCUOLA-1 --togli"));
    JsonDati t = turno_json(q.m, "T-SCUOLA-1");
    EXPECT_EQ(t, turno_json(demo_2(), "T-SCUOLA-1"));
    ERRORE(q.m, "fine-turno", "--turno T-SCUOLA-1 --togli", R{}, "K-ERR-079", "non ha una fine da annullare");
    ERRORE(demo_2(), "fine-turno", "--turno T-SCUOLA-1 --dal 2026-09-01", R{}, "K-ERR-079", "resterebbe senza nessun giorno");
}

// I giorni dopo la fine del turno non si vedono, ma restano di chi li aveva: un cambio, o una correzione, non li prende a un'altra versione, se no annullare la fine darebbe due
// versioni allo stesso giorno. Trovato dalle prove a caso.
TEST(TurniComandi, IGiorniNascostiDallaFineRestanoDiChiLiAveva) {
    PacchettoInMemoria m = passo_turno(demo_2(), "correggi-turno", riga("--turno T-RISERVA --versione 1"), {"al: 2027-01-31"}).m;
    m = passo_turno(m, "cambia-turno", riga("--turno T-RISERVA --dal 2027-04-01"), {"nota: Due"}).m;   // nel buco: senza madre
    m = passo_turno(m, "fine-turno", riga("--turno T-RISERVA --dal 2027-03-01")).m;                    // la 2 adesso non si vede
    const PacchettoInMemoria tre = passo_turno(passo_turno(m, "cambia-turno", riga("--turno T-RISERVA --dal 2027-02-02"), {"nota: Tre"}).m, "fine-turno", riga("--turno T-RISERVA --togli")).m;
    EXPECT_EQ(da_assegnare(tre, "T-RISERVA", "2027-02-02"), 3);
    EXPECT_EQ(da_assegnare(tre, "T-RISERVA", "2027-03-23"), 3);
    EXPECT_EQ(da_assegnare(tre, "T-RISERVA", "2027-04-02"), 2);
    EXPECT_EQ(errori(tre), 0);
    ERRORE(m, "correggi-turno", "--turno T-RISERVA --versione 1", R{"al: 2027-05-31"}, "K-ERR-079", "quei giorni li ha gia' la versione 2");
}

// E1: una fine subito dopo un periodo senza turno (le vacanze di Natale), e un cambio che comincia in quel periodo. La versione nuova prende i giorni fino alla fine, quelli dopo restano della 1:
// annullando la fine nessun giorno ne ha due. Quando prima della fine non resta nessun giorno, un rifiuto che dice perche', mai un errore interno. Sabotaggi: tolto a "liberi" il periodo intero;
// l'insieme vuoto non guardato.
TEST(TurniComandi, UnCambioNelPeriodoSenzaTurnoPrimaDellaFine) {
    const PacchettoInMemoria m = passo_turno(demo_2(), "fine-turno", riga("--turno T-SCUOLA-3 --dal 2027-01-07")).m;
    const R righe = {"nota: x", "calendario: CAL-SEMPRE"};
    Passo p;
    ASSERT_NO_THROW(p = passo_turno(m, "cambia-turno", riga("--turno T-SCUOLA-3 --dal 2026-12-25"), righe));
    C_E(p.uscita, "versione 2 nuova, vale dal 2026-12-25 al 2027-01-06.");
    C_E(p.uscita, "Il turno finisce il 2027-01-07: i giorni da li' in poi sono ancora della versione 1");
    EXPECT_EQ(turno_json(p.m, "T-SCUOLA-3").at("versioni")[1].at("quando"), JsonDati::parse(R"([{"dal":"2026-12-25","al":"2027-01-06"}])"));
    const auto quale = [](const PacchettoInMemoria& x, const char* d) { return da_assegnare(x, "T-SCUOLA-3", d); };
    EXPECT_EQ(quale(p.m, "2026-12-22"), 1);
    EXPECT_EQ(quale(p.m, "2026-12-25"), 2);
    EXPECT_EQ(quale(p.m, "2027-01-06"), 2);
    EXPECT_EQ(quale(p.m, "2027-01-07"), 0);
    // Annullata la fine: la 1 ritrova i suoi giorni, e nessun giorno ne ha due (versione_del lo controlla).
    const Lettura q = lettura(passo_turno(p.m, "fine-turno", riga("--turno T-SCUOLA-3 --togli")).m);
    for (Day d = giorno("2026-09-01"); d <= giorno("2027-08-31"); ++d) {
        const bool natale = d >= giorno("2026-12-25") && d <= giorno("2027-01-06");
        EXPECT_EQ(versione_del(q, "T-SCUOLA-3", d), natale ? 2 : versione_del(lettura(demo_2()), "T-SCUOLA-3", d)) << text_from_day(d);
    }
    // Il primo venerdi' e' dopo la fine; lo stesso con un turno di un giorno solo della settimana e --al.
    ERRORE(m, "cambia-turno", "--turno T-SCUOLA-3 --dal 2027-01-04 --giorni venerdi", righe, "K-ERR-079", "finisce il 2027-01-07, e in quel periodo (dal 2027-01-04, solo venerdi) non c'e' nessun giorno prima della fine");
    const PacchettoInMemoria r = passo_turno(demo_2(), "fine-turno", riga("--turno T-REPERIBILE --dal 2027-01-20")).m;   // un mercoledi'
    ERRORE(r, "cambia-turno", "--turno T-REPERIBILE --dal 2027-01-18 --al 2027-02-28 --giorni mercoledi", righe, "K-ERR-079", "non c'e' nessun giorno prima della fine");
    EXPECT_EQ(turno_json(passo_turno(r, "cambia-turno", riga("--turno T-REPERIBILE --dal 2027-01-18 --al 2027-02-28"), righe).m, "T-REPERIBILE").at("versioni")[1].at("quando"),
              JsonDati::parse(R"([{"dal":"2027-01-18","al":"2027-01-19"}])"));
    // Prima della fine dei giorni ci sono, ma il calendario non li ha: lo dice, e non da' la colpa al calendario per quelli dopo.
    ERRORE(m, "cambia-turno", "--turno T-SCUOLA-3 --dal 2026-12-25", R{"nota: x"}, "K-ERR-079", "ma in quei giorni, prima della fine del turno (2027-01-07), il calendario CAL-SCUOLA-LV non c'e' mai");
}

// E1: una versione si allunga sui giorni che quella da cui e' nata ha solo dopo la fine del turno: rifiutato, se no sarebbero di tutte e due e la fine non si annullerebbe piu'. Sabotaggio:
// guardati solo i giorni che si vedono.
TEST(TurniComandi, LaMadreConSoloGiorniDopoLaFine) {
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-RISERVA --dal 2026-10-01 --al 2027-02-28"), {"nota: Due"}).m;
    m = passo_turno(m, "correggi-turno", riga("--turno T-RISERVA --versione 1"), {"dal: 2027-03-01"}).m;
    m = passo_turno(m, "fine-turno", riga("--turno T-RISERVA --dal 2027-02-01")).m;   // della 1 non si vede piu' niente
    ERRORE(m, "correggi-turno", "--turno T-RISERVA --versione 2", R{"al: nessuno"}, "K-ERR-079", "la versione 1 (dal 2027-03-01) resterebbe senza nessun giorno");
    const PacchettoInMemoria q = passo_turno(passo_turno(m, "correggi-turno", riga("--turno T-RISERVA --versione 2"), {"al: 2027-03-31"}).m, "fine-turno", riga("--turno T-RISERVA --togli")).m;
    EXPECT_EQ(da_assegnare(q, "T-RISERVA", "2027-03-23"), 2);
    EXPECT_EQ(da_assegnare(q, "T-RISERVA", "2027-04-02"), 1);
}

// Un periodo scritto a mano che non ha nessun giorno (dal lunedi' al martedi', solo il sabato): togliere la versione non e' un errore interno. Sabotaggio: l'unione vuota scritta.
TEST(TurniComandi, UnPeriodoAManoSenzaGiorni) {
    const PacchettoInMemoria m = due_versioni(demo_2(), "T-RISERVA", JsonDati::parse(R"([{"dal":"2027-01-04","al":"2027-01-05","giorni":["sabato"]}])"),
                                              JsonDati::parse(R"([{"dal":"2027-02-01","al":"2027-02-02","giorni":["domenica"]}])"), [](JsonDati&) {});
    EXPECT_NO_THROW(passo_turno(m, "togli-turno", riga("--turno T-RISERVA --versione 2")));
}

// M1: un calendario che da' alla versione dei giorni che ha gia' un'altra. Non e' il file cambiato a mano: il rifiuto dice di chi sono quei giorni, e ogni strada che propone va in fondo.
// Sabotaggi: il messaggio di kzero controlla; una strada che non funziona; i giorni dopo la fine non guardati.
TEST(TurniComandi, UnGiornoDiDueVersioni) {
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-01-02 --giorni sabato"), {"calendario: CAL-SAB-FER", "togli: C-AM-1"}).m;
    const R sempre = {"calendario: CAL-SEMPRE"};
    std::string e = errore_turno(m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), sempre);
    C_E(e, "K-ERR-079");
    C_E(e, "34 giornate, dal 2027-01-02 al 2027-08-28, solo sabato: sono gia' giorni della versione 2 (dal 2027-01-02, solo sabato, calendario CAL-SAB-FER), e li avrebbe anche la versione 1 (sempre, calendario "
           "CAL-SEMPRE)");
    const std::string giorni = "giorni: lunedi, martedi, mercoledi, giovedi, venerdi, domenica";
    C_E(e, "scrivere anche la riga \"" + giorni + "\", cosi' quei giorni restano alla versione 2");
    C_E(e, "prima toglierla (kzero togli-turno --turno T-SCUOLA-1 --versione 2)");
    NON_C_E(e, "cambiato a mano");
    NON_C_E(e, "..");
    // Le strade, fino in fondo: con i giorni; togliendo la 2; con un calendario che quei giorni non ha.
    EXPECT_EQ(errori(passo_turno(m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), {sempre[0], giorni}).m), 0);
    EXPECT_EQ(errori(passo_turno(passo_turno(m, "togli-turno", riga("--turno T-SCUOLA-1 --versione 2")).m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), sempre).m), 0);
    EXPECT_EQ(errori(passo_turno(m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), {"calendario: CAL-LV-FER"}).m), 0);
    // Lo stesso con cambia-turno: li' i giorni sono un parametro.
    e = errore_turno(m, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-03-01 --versione 1"), sempre);
    C_E(e, "25 giornate, dal 2027-03-06 al 2027-08-28, solo sabato: sono gia' giorni della versione 2");
    C_E(e, "scrivere anche --giorni \"lunedi, martedi, mercoledi, giovedi, venerdi, domenica\"");
    EXPECT_EQ(errori(passo_turno(m, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-03-01 --versione 1 --giorni \"lunedi, martedi, mercoledi, giovedi, venerdi, domenica\""), sempre).m), 0);
    // Una versione in piu' periodi: la riga "giorni" non si puo' scrivere, e non si propone. Un giorno solo.
    PacchettoInMemoria periodi = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01 --al 2027-02-28"), {"nota: Due"}).m;
    periodi = passo_turno(periodi, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-04-10 --al 2027-04-10"), {"calendario: CAL-SEMPRE", "togli: C-AM-1"}).m;
    e = errore_turno(periodi, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), sempre);
    C_E(e, "1 giornata, il 2027-04-10: e' gia' un giorno della versione 3");
    NON_C_E(e, "\"giorni:");
    C_E(e, "prima toglierla (kzero togli-turno --turno T-SCUOLA-1 --versione 3)");
    // I sabati di due versioni, una nata dall'altra: toglierne una sola non basta, e non si propone.
    PacchettoInMemoria divisi = passo_turno(m, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-03-06 --versione 2"), {"nota: Tre"}).m;
    e = errore_turno(divisi, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), sempre);
    C_E(e, "sono gia' giorni della versione 2 (dal 2027-01-02 al 2027-03-05, solo sabato, calendario CAL-SAB-FER)");
    C_E(e, "sono gia' giorni della versione 3 (dal 2027-03-06, solo sabato, calendario CAL-SAB-FER)");
    C_E(e, "la riga \"" + giorni + "\"");
    NON_C_E(e, "togli-turno");
    EXPECT_EQ(errori(passo_turno(divisi, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), {sempre[0], giorni}).m), 0);
    // Dei giorni che tornano a una versione che adesso ha un altro calendario: togliendo la 2, i sabati della 3 sarebbero anche della 1.
    PacchettoInMemoria tre = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01"), {"nota: Due"}).m;
    tre = passo_turno(tre, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-03-01 --giorni sabato"), {"calendario: CAL-SAB-FER", "togli: C-AM-1"}).m;
    tre = passo_turno(tre, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), sempre).m;
    e = errore_turno(tre, "togli-turno", riga("--turno T-SCUOLA-1 --versione 2"));
    C_E(e, "sono gia' giorni della versione 3");
    C_E(e, "prima correggere il calendario della versione 1 (kzero correggi-turno --turno T-SCUOLA-1 --versione 1)");
    tre = passo_turno(tre, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), {"calendario: CAL-SCUOLA-LV"}).m;
    EXPECT_EQ(errori(passo_turno(tre, "togli-turno", riga("--turno T-SCUOLA-1 --versione 2")).m), 0);
    // I giorni dopo la fine del turno: rifiutato adesso, se no la fine non si potrebbe piu' annullare. Scritti a mano, lo dice chi la annulla.
    m = passo_turno(m, "fine-turno", riga("--turno T-SCUOLA-1 --dal 2027-01-02")).m;   // la 2 non si vede piu'
    e = errore_turno(m, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 1"), sempre);
    C_E(e, "dopo la fine del turno: sono gia' giorni della versione 2");
    const PacchettoInMemoria a_mano = nel_turno(m, "T-SCUOLA-1", [](JsonDati& t) { versione(t, 1)["calendario"] = "CAL-SEMPRE"; });
    e = errore_turno(a_mano, "fine-turno", riga("--turno T-SCUOLA-1 --togli"));
    C_E(e, "hanno tutte e due 34 giornate");
    C_E(e, "kzero correggi-turno --turno T-SCUOLA-1 --versione 2, con la riga \"al: 2027-01-01\"");
}

// Un'assegnazione del singolo giorno in un giorno che resta senza turno: sempre rifiutato, con le date, anche con l'opzione (fine, cambia, correggi, togli). Sabotaggio:
// con l'opzione passa.
TEST(TurniComandi, UnAssegnazioneInUnGiornoSenzaTurno) {
    for (const char* opzione : {"", " --accetta-errori"}) {
        ERRORE(demo_2(), "fine-turno", std::string("--turno T-SCUOLA-1 --dal 2026-10-20") + opzione, R{}, "K-ERR-079", "(K-CTR-058): 2026-10-20. Prima si toglie l'assegnazione");
        ERRORE(demo_2(), "correggi-turno", std::string("--turno T-SCUOLA-1 --versione 1") + opzione, R{"giorni: mercoledi, giovedi"}, "K-ERR-079", "2026-10-19, 2026-10-20");
        ERRORE(demo_2(), "cambia-turno", std::string("--turno T-SCUOLA-1 --dal 2026-10-01") + opzione, R{"calendario: CAL-GIO"}, "K-ERR-079", "un'assegnazione del singolo giorno (K-CTR-058)");
    }
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-RISERVA --dal 2026-10-20 --al 2026-10-23"), {"calendario: CAL-SEMPRE"}).m;
    EXPECT_EQ(errori(m), 0);
}

// Un turno nominato da ognuno dei quattro posti non si toglie, e il messaggio dice da chi; chi lo evita e' un dato personale: senza l'opzione si conta. Sabotaggi: ognuno dei
// quattro posti non guardato; la persona detta senza l'opzione.
TEST(TurniComandi, UnTurnoUsatoNonSiToglie) {
    ERRORE(demo_2(), "togli-turno", "--turno T-PRIMO", R{}, "K-ERR-079", "lo usa la rotazione ROT-ALFA");
    ERRORE(demo_2(), "togli-turno", "--turno T-RISERVA", R{}, "K-ERR-079", "lo usa il servizio fisso SF-RISERVA");
    PacchettoInMemoria m = con_mattina();
    cambia(m, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].push_back({{"data", "2026-12-01"}, {"turno", "T-MATTINA"}, {"persona", "P-LN"}}); });
    cambia(m, "persone.json", [&](JsonDati& d) {
        JsonDati p = per_codice_json(d["persone"], "P-A");
        p["codice"] = "P-LN";
        p["nome"] = "Verdi Lino";
        p.erase("preferenze");
        d["persone"].push_back(p);
    });
    ERRORE(m, "togli-turno", "--turno T-MATTINA", R{}, "K-ERR-079", "l'assegnazione del singolo giorno (2026-12-01)");
    PacchettoInMemoria q = con_mattina();
    cambia(q, "persone.json", [](JsonDati& d) { per_codice_json(d["persone"], "P-A")["preferenze"].push_back({{"tipo", "evita_turni"}, {"turni", {"T-MATTINA"}}}); });
    const std::string e = errore_turno(q, "togli-turno", riga("--turno T-MATTINA"));
    C_E(e, "la preferenza di una persona che lo evita (chi e' e' un dato personale");
    NON_C_E(e, "P-A");
    C_E(errore_turno(q, "togli-turno", riga("--turno T-MATTINA --includi-dati-personali")), "(evita_turni: P-A)");
}

TEST(TurniComandi, TogliUnaVersione) {
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-RISERVA --dal 2027-02-01"), {"nota: Due"}).m;
    m = passo_turno(m, "cambia-turno", riga("--turno T-RISERVA --dal 2027-03-01"), {"nota: Tre"}).m;   // nata dalla 2
    // Tolta la 2: i suoi giorni alla 1, e la 3 diventa figlia della 1. Il numero 2 non si riusa. Sabotaggi: le figlie perse; il numero riusato.
    const Passo p = passo_turno(m, "togli-turno", riga("--turno T-RISERVA --versione 2"));
    C_E(p.uscita, "I suoi giorni tornano alla versione 1.");
    const JsonDati t = turno_json(p.m, "T-RISERVA");
    ASSERT_EQ(t.at("versioni").size(), 2u);
    EXPECT_EQ(t.at("versioni")[1].at("nata_da"), 1);
    EXPECT_EQ(da_assegnare(p.m, "T-RISERVA", "2027-02-02"), 1);
    EXPECT_EQ(da_assegnare(p.m, "T-RISERVA", "2027-03-02"), 3);
    const PacchettoInMemoria tolta_3 = passo_turno(p.m, "togli-turno", riga("--turno T-RISERVA --versione 3")).m;
    EXPECT_EQ(giornate_del_turno(tolta_3, "T-RISERVA", "2026-09-01", "2027-08-31"), giornate_del_turno(demo_2(), "T-RISERVA", "2026-09-01", "2027-08-31"));
    const PacchettoInMemoria quarta = passo_turno(tolta_3, "cambia-turno", riga("--turno T-RISERVA --dal 2027-02-01"), {"nota: Quattro"}).m;
    EXPECT_EQ(turno_json(quarta, "T-RISERVA").at("versioni")[1].at("numero"), 4);
    ERRORE(tolta_3, "togli-turno", "--turno T-RISERVA --versione 1", R{}, "K-ERR-079", "e' l'unica del turno T-RISERVA");
    // La 1, da cui sono nate le altre: i suoi giorni restano senza turno, detto e contato.
    const Passo senza = passo_turno(m, "togli-turno", riga("--turno T-RISERVA --versione 1"));
    C_E(senza.uscita, "I suoi giorni restano senza turno");
    C_E(senza.uscita, "Giorni che restano senza il turno: ");
    EXPECT_FALSE(turno_json(senza.m, "T-RISERVA").at("versioni")[0].contains("nata_da"));
    EXPECT_EQ(errori(senza.m), 0);
    // Un turno intero con giornate passate: si toglie, e l'uscita propone fine-turno.
    C_E(passo_turno(con_mattina(), "togli-turno", riga("--turno T-MATTINA")).uscita, "si chiude (kzero fine-turno --turno T-MATTINA");
}

// --- Gli errori ------------------------------------------------------------------------------------------------------------------------------------------------------------

// Dentro il turno: sempre rifiutato, anche con l'opzione. Sabotaggio: con l'opzione passa.
TEST(TurniComandi, UnErroreDentroIlTurno) {
    const std::string p = "--turno T-MATTINA --dal 2027-02-01 --accetta-errori";
    ERRORE(con_mattina(), "cambia-turno", p, R{"orario: ATTESA 08:15 / 08:10-08:25"}, "K-ERR-079", "K-CTR-055");        // sopra la corsa
    NON_C_E(errore_turno(con_mattina(), "cambia-turno", riga(p), {"orario: ATTESA 08:15 / 08:10-08:25"}), ".. Niente");   // M1: il messaggio di un problema ha gia' il suo punto
    ERRORE(con_mattina(), "cambia-turno", p, R{"mezzo: nessuno"}, "K-ERR-079", "K-CTR-056");
    ERRORE(demo_2(), "cambia-turno", "--turno T-B-ACCOMP --dal 2027-02-01 --accetta-errori", R{"mezzo: BETA-01"}, "K-ERR-079", "K-CTR-056");
    ERRORE(con_mattina(), "cambia-turno", p, R{"togli: C-X-1"}, "K-ERR-079", "l'attivita' VUOTO delle 07:35 serve alla corsa C-X-1, che nel turno non ci sarebbe piu'");
    ERRORE(con_mattina(), "cambia-turno", p, R{"aggiungi attivita: VUOTO / L-RIMESSA-ALFA / 10:00-10:10 / serve a C-LIN-533"}, "K-ERR-079", "serve alla corsa C-LIN-533, che nel turno non c'e'");
    // Nella stessa scrittura anche l'attivita': si puo'.
    const Passo ok = passo_turno(con_mattina(), "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01"),
                                 {"togli: C-X-1", "sostituisci VUOTO 07:35: attivita: VUOTO / L-RIMESSA-ALFA / verso F-PRADELLO / 07:35-07:55 / km vuoti 6,4 / serve a C-X-2"});
    C_E(ok.uscita, "La corsa C-X-1 resta senza turno: ");
    EXPECT_EQ(errori(ok.m), 0);
    PacchettoInMemoria mai = con_mattina();   // K-CTR-059: l'azienda vuole i mezzi sempre in rimessa
    cambia(mai, "aziende.json", [](JsonDati& d) { d["aziende"][0]["impostazioni"]["ricovero_vicino_a_casa"] = "mai"; });
    const std::string e = errore_turno(mai, "cambia-turno", riga(p), {"fine: PR-01"});
    C_E(e, "K-ERR-079");
    C_E(e, "K-CTR-059");
}

// Tra i turni: rifiutato di base, con la strada; una corsa si sposta in due comandi senza errori, togliendola prima.
TEST(TurniComandi, SpostareUnaCorsa) {
    PacchettoInMemoria m = passo_turno(con_mattina(), "nuovo-turno", riga("--turno T-ALTRO --azienda ALFA --ruolo autista"),
                                       {"calendario: CAL-LV-FER", "mezzo: da assegnare", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PRESA / L-RIMESSA-ALFA / 05:00-05:10"}).m;
    const std::string e = errore_turno(m, "cambia-turno", riga("--turno T-ALTRO --dal 2027-02-01"), {"aggiungi corsa: C-X-2"});
    C_E(e, "K-ERR-078");
    C_E(e, "K-CTR-062");
    C_E(e, "prima togliere la corsa C-X-2 dal turno T-MATTINA (kzero cambia-turno --turno T-MATTINA, con \"togli: C-X-2\"), poi metterla in questo");
    C_E(e, "Con --accetta-errori si scrive lo stesso");
    m = passo_turno(m, "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01"), {"togli: C-X-2"}).m;
    EXPECT_EQ(errori(m), 0);
    m = passo_turno(m, "cambia-turno", riga("--turno T-ALTRO --dal 2027-02-01"), {"aggiungi corsa: C-X-2"}).m;
    EXPECT_EQ(errori(m), 0);
    // L'opzione quando non serve: lo dice.
    C_E(passo_turno(con_mattina(), "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01 --accetta-errori"), {"nota: X"}).uscita, "--accetta-errori non serviva");
}

// Scambiare i mezzi di due turni: in tre comandi senza errori, o in due con l'opzione, fino in fondo. Sabotaggi: scritto senza l'opzione; con l'opzione, non detto.
TEST(TurniComandi, ScambiareIMezzi) {
    // Due turni alla stessa ora, T-UNO con ALFA-X30 e T-DUE con ALFA-07.
    PacchettoInMemoria m = demo_2();
    for (const auto& [t, x] : {std::make_pair("T-UNO", "ALFA-X30"), std::make_pair("T-DUE", "ALFA-07")})
        m = passo_turno(m, "nuovo-turno", riga(std::string("--turno ") + t + " --azienda ALFA --ruolo autista"),
                        {"calendario: CAL-LV-FER", std::string("mezzo: ") + x, "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: PULIZIA / L-RIMESSA-ALFA / 09:00-11:00"}).m;
    const auto mezzo = [](const std::string& turno, const std::string& quale) {
        return [=](const PacchettoInMemoria& x, const std::string& opzioni) { return passo_turno(x, "cambia-turno", riga("--turno " + turno + " --dal 2027-02-01" + opzioni), {"mezzo: " + quale}); };
    };
    const std::string e = errore_turno(m, "cambia-turno", riga("--turno T-UNO --dal 2027-02-01"), {"mezzo: ALFA-07"});
    C_E(e, "K-ERR-078");
    C_E(e, "K-CTR-064");
    C_E(e, "Come fare: se i due mezzi si scambiano: prima il turno T-DUE con \"mezzo: da assegnare\", poi questo con il mezzo nuovo, poi il turno T-DUE con il suo; se no, un altro mezzo o un altro orario.");
    EXPECT_EQ(errori(mezzo("T-UNO", "da assegnare")(m, "").m), 0);   // "se no": un altro mezzo, o un altro orario
    EXPECT_EQ(errori(passo_turno(m, "cambia-turno", riga("--turno T-UNO --dal 2027-02-01"), {"mezzo: ALFA-07", "orario: PULIZIA 09:00 / 11:00-12:00"}).m), 0);
    PacchettoInMemoria tre = mezzo("T-DUE", "da assegnare")(m, "").m;
    tre = mezzo("T-UNO", "ALFA-07")(tre, "").m;
    tre = passo_turno(tre, "correggi-turno", riga("--turno T-DUE --versione 2"), {"mezzo: ALFA-X30"}).m;
    EXPECT_EQ(errori(tre), 0);
    const Passo a = mezzo("T-UNO", "ALFA-07")(m, " --accetta-errori");
    C_E(a.uscita, "ERRORI RIMASTI APERTI: kzero giornata e' ferma finche' non si chiudono. L'altro turno da scrivere: T-DUE");
    C_E(a.uscita, "Come si chiude: ");
    EXPECT_GT(errori(a.m), 0);
    const Passo b = mezzo("T-DUE", "ALFA-X30")(a.m, "");   // chiude: nessun errore nuovo
    NON_C_E(b.uscita, "ERRORI RIMASTI APERTI");
    EXPECT_EQ(errori(b.m), 0);
    EXPECT_EQ(nella_giornata(b.m, "2027-02-02", "T-UNO").at("mezzo").at("codice"), "ALFA-07");
    const JsonDati j = uscita_json(m, "cambia-turno", riga("--turno T-UNO --dal 2027-02-01 --accetta-errori"), {"mezzo: ALFA-07"});
    EXPECT_EQ(j.at("giornata_ferma"), true);
    EXPECT_EQ(j.at("errori_aperti")[0].at("altro_turno"), "T-DUE");
}

// E2: il mezzo in due posti. Da dove l'altro turno lo prende quel giorno decide il consiglio, e ogni consiglio si segue fino in fondo.
const R kPulizia = {"calendario: CAL-LV-FER", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA"};
R pulizia(const std::string& mezzo, const std::string& orario) {
    R r = kPulizia;
    r.push_back("mezzo: " + mezzo);
    r.push_back("attivita: PULIZIA / L-RIMESSA-ALFA / " + orario);
    return r;
}
PacchettoInMemoria senza_assegnazioni(PacchettoInMemoria m, const std::string& turno) {   // T-SCUOLA-1 riprende il suo mezzo, il 19 e il 20 ottobre
    cambia(m, "assegnazioni.json", [&](JsonDati& d) {
        JsonDati resta = JsonDati::array();
        for (const JsonDati& a : d["assegnazioni"])
            if (a.at("turno") != turno) resta.push_back(a);
        d["assegnazioni"] = resta;
    });
    return m;
}
const char* kXNuovo = "--turno T-X --azienda ALFA --ruolo autista";

// a) L'altro turno ha quel mezzo per un'assegnazione del singolo giorno: si dice, con le date, e che si cambia li'. Cambiare il turno non serve. Sabotaggio: il consiglio dello scambio.
TEST(TurniComandi, IlMezzoDiUnAssegnazione) {
    const R righe = pulizia("ALFA-07", "07:00-07:30");
    const std::string e = errore_turno(demo_2(), "nuovo-turno", riga(kXNuovo), righe);
    C_E(e, "K-CTR-064");
    C_E(e, "Come fare: il turno T-SCUOLA-1 ha ALFA-07 per delle assegnazioni del singolo giorno (2026-10-19, 2026-10-20): si cambia li' (assegnazioni.json).");
    NON_C_E(e, "si scambiano");
    const PacchettoInMemoria inutile = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2026-10-01"), {"mezzo: da assegnare"}).m;
    ERRORE(inutile, "nuovo-turno", kXNuovo, righe, "K-ERR-078", "K-CTR-064");   // il vicolo cieco di prima
    EXPECT_EQ(errori(passo_turno(senza_assegnazioni(demo_2(), "T-SCUOLA-1"), "nuovo-turno", riga(kXNuovo), righe).m), 0);
    // Con l'opzione: come si chiude, e nessun altro turno da scrivere.
    const Passo a = passo_turno(demo_2(), "nuovo-turno", riga(std::string(kXNuovo) + " --accetta-errori"), righe);
    C_E(a.uscita, "finche' non si chiudono.\n");
    C_E(a.uscita, "Come si chiude: il turno T-SCUOLA-1 ha ALFA-07 per delle assegnazioni");
    EXPECT_EQ(errori(senza_assegnazioni(a.m, "T-SCUOLA-1")), 0);
    // Alcuni giorni per un'assegnazione, altri perche' e' scritto nel turno: tutte e due le strade.
    const PacchettoInMemoria misti = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01"), {"mezzo: ALFA-07"}).m;
    const std::string due = errore_turno(misti, "nuovo-turno", riga(kXNuovo), righe);
    C_E(due, "(2026-10-19, 2026-10-20): si cambia li' (assegnazioni.json); se i due mezzi si scambiano: prima il turno T-SCUOLA-1");
    PacchettoInMemoria x = passo_turno(senza_assegnazioni(misti, "T-SCUOLA-1"), "correggi-turno", riga("--turno T-SCUOLA-1 --versione 2"), {"mezzo: da assegnare"}).m;
    EXPECT_EQ(errori(passo_turno(x, "nuovo-turno", riga(kXNuovo), righe).m), 0);
}

// b) Il mezzo abituale di chi fa l'altro turno: si dice, senza dire chi e', e lo scambio funziona. Sabotaggio: non detto.
TEST(TurniComandi, IlMezzoAbitualeDellAltroTurno) {
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-01-07"), {"mezzo: abituale"}).m;
    m = passo_turno(m, "nuovo-turno", riga(std::string(kXNuovo) + " --dal 2027-01-07"), pulizia("ALFA-07", "07:00-07:30")).m;
    const std::string dal = " --dal 2027-02-01";
    const std::string e = errore_turno(m, "cambia-turno", riga("--turno T-X" + dal), {"mezzo: ALFA-01"});
    C_E(e, "K-CTR-064");
    C_E(e, "Come fare: il turno T-SCUOLA-1 ha ALFA-01 perche' e' il mezzo abituale di chi lo fa; se i due mezzi si scambiano: prima il turno T-SCUOLA-1 con \"mezzo: da assegnare\"");
    NON_C_E(e, "P-E");
    PacchettoInMemoria x = passo_turno(m, "cambia-turno", riga("--turno T-SCUOLA-1" + dal), {"mezzo: da assegnare"}).m;
    x = passo_turno(x, "cambia-turno", riga("--turno T-X" + dal), {"mezzo: ALFA-01"}).m;
    x = passo_turno(x, "correggi-turno", riga("--turno T-SCUOLA-1 --versione 3"), {"mezzo: ALFA-07"}).m;
    EXPECT_EQ(errori(x), 0);
    // Un mezzo scritto nel turno: niente mezzo abituale.
    NON_C_E(errore_turno(demo_2(), "nuovo-turno", riga(std::string(kXNuovo) + dal), pulizia("ALFA-01", "07:00-07:30")), "abituale");
}

// d) Solo i giorni in cui i due turni hanno anche la stessa corsa: negli altri il consiglio del mezzo resta. Sabotaggio: tolto per tutti i giorni.
TEST(TurniComandi, LaStessaCorsaSoloAlcuniGiorni) {
    PacchettoInMemoria m = con_mattina();
    cambia(m, "corse.json", [](JsonDati& d) { per_codice_json(d["corse"], "C-X-1")["calendario"] = "CAL-GIO"; });
    R righe = pulizia("ALFA-X30", "07:20-07:40");
    righe.push_back("corsa: C-X-1");
    const std::string e = errore_turno(m, "nuovo-turno", riga(kXNuovo), righe);
    C_E(e, "prima togliere la corsa C-X-1 dal turno T-MATTINA");
    C_E(e, "se i due mezzi si scambiano: prima il turno T-MATTINA");
}

// e) E' questo turno ad avere il mezzo da un'assegnazione: vale lo stesso, si cambia li'. Sabotaggio: guardato solo l'altro turno.
TEST(TurniComandi, IlMezzoDiUnAssegnazioneDiQuestoTurno) {
    const PacchettoInMemoria m = passo_turno(demo_2(), "nuovo-turno", riga(kXNuovo), pulizia("ALFA-07", "05:00-05:45")).m;
    const R righe = {"aggiungi attivita: PULIZIA / L-RIMESSA-ALFA / 05:30-05:40"};
    const std::string e = errore_turno(m, "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2026-10-01"), righe);
    C_E(e, "K-CTR-064");
    C_E(e, "Come fare: questo turno ha ALFA-07 per delle assegnazioni del singolo giorno (2026-10-19, 2026-10-20): si cambia li' (assegnazioni.json).");
    NON_C_E(e, "si scambiano");
    EXPECT_EQ(errori(passo_turno(senza_assegnazioni(m, "T-SCUOLA-1"), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2026-10-01"), righe).m), 0);
}

// K-048, 0b: a cavallo della mezzanotte l'altro turno e' del giorno prima, e la sua assegnazione anche. Sabotaggio: cercata nel giorno di questo turno (d - (p.variant ? 1 : 0) -> d).
TEST(TurniComandi, IlMezzoDiUnAssegnazioneDelGiornoPrima) {
    PacchettoInMemoria m = passo_turno(demo_2(), "nuovo-turno", riga("--turno T-SERA --azienda ALFA --ruolo autista"), pulizia("da assegnare", "23:30-24:30")).m;
    cambia(m, "assegnazioni.json", [](JsonDati& d) { d["assegnazioni"].push_back({{"data", "2026-10-21"}, {"turno", "T-SERA"}, {"mezzo", "ALFA-X30"}}); });
    ASSERT_EQ(errori(m), 0);
    const R righe = pulizia("ALFA-X30", "00:05-00:20");
    const std::string e = errore_turno(m, "nuovo-turno", riga(kXNuovo), righe);
    C_E(e, "del giorno prima");
    C_E(e, "Come fare: il turno T-SERA ha ALFA-X30 per un'assegnazione del singolo giorno (2026-10-21): si cambia li' (assegnazioni.json).");
    NON_C_E(e, "si scambiano");
    EXPECT_EQ(errori(passo_turno(senza_assegnazioni(m, "T-SERA"), "nuovo-turno", riga(kXNuovo), righe).m), 0);
}

// Spostare il punto di cambio di una corsa divisa tra due turni (C-LIN-549, T-PRIMO e T-SECONDO): non c'e' un ordine senza errori, serve l'opzione, e alla fine e' tutto a posto.
TEST(TurniComandi, SpostareIlPuntoDiCambio) {
    PacchettoInMemoria m = demo_2();
    const std::string dal = " --dal 2027-02-01";
    // T-PRIMO (dal lunedi' al venerdi') e T-SECONDO (gli stessi giorni): dalla piazza a Castelrovo Alto.
    const R primo = {"sostituisci C-LIN-549: corsa: C-LIN-549 / a F-CASTELROVO-ALTO", "sostituisci A-PIEDI 17:05: attivita: A-PIEDI / F-CASTELROVO-ALTO / verso L-RIMESSA-ALFA / 17:05-17:15"};
    const R secondo = {"sostituisci C-LIN-549: corsa: C-LIN-549 / da F-CASTELROVO-ALTO", "sostituisci A-PIEDI 16:50: attivita: A-PIEDI / L-RIMESSA-ALFA / verso F-CASTELROVO-ALTO / 16:25-16:35"};
    std::string e = errore_turno(m, "cambia-turno", riga("--turno T-PRIMO" + dal), primo);
    C_E(e, "K-CTR-061");
    C_E(e, "--accetta-errori");
    e = errore_turno(m, "cambia-turno", riga("--turno T-SECONDO" + dal), secondo);
    C_E(e, "K-CTR-062");
    C_E(e, "non c'e' un ordine senza errori");
    // E2 d: i due turni hanno lo stesso mezzo, e quel giorno sono sulla stessa corsa: vale solo il consiglio di K-CTR-062. Sabotaggio: anche quello di K-CTR-064.
    C_E(e, "K-CTR-064");
    NON_C_E(e, "si scambiano");
    NON_C_E(e, "un altro mezzo");
    const JsonDati j = uscita_json(m, "cambia-turno", riga("--turno T-SECONDO" + dal + " --accetta-errori"), secondo);
    for (const JsonDati& x : j.at("errori_aperti")) EXPECT_EQ(x.at("come_si_chiude").is_null(), x.at("codice") == "K-CTR-064") << x;
    const Passo a = passo_turno(m, "cambia-turno", riga("--turno T-PRIMO" + dal + " --accetta-errori"), primo);
    C_E(a.uscita, "L'altro turno da scrivere: T-SECONDO");
    EXPECT_GT(errori(a.m), 0);
    const Passo b = passo_turno(a.m, "cambia-turno", riga("--turno T-SECONDO" + dal), secondo);
    EXPECT_EQ(errori(b.m), 0) << controlla(b.m).testo();
    for (const char* t : {"T-PRIMO", "T-SECONDO"}) EXPECT_EQ(nella_giornata(b.m, "2027-01-29", t), nella_giornata(m, "2027-01-29", t));
}

// Un altro errore nei dati: rifiutato di base, scritto con l'opzione. Il motivo passa dalla regola dei rifiuti: un'abilitazione che manca (K-CTR-068) e' un dato personale, un
// mezzo non adatto al servizio (K-CTR-069) un dato particolare, contato soltanto. Sabotaggio: il messaggio senza la regola.
TEST(TurniComandi, UnErroreNeiDatiCheSiPuoAccettare) {
    const auto prova = [](const PacchettoInMemoria& m, const std::string& parametri, const R& righe, const std::string& codice, const std::string& senza, const std::string& con, const std::string& scritto) {
        const std::string e = errore_turno(m, "cambia-turno", riga(parametri), righe), tutto = errore_turno(m, "cambia-turno", riga(parametri + " --includi-dati-personali --includi-dati-particolari"), righe);
        C_E(e, "K-ERR-078");
        C_E(e, senza);
        NON_C_E(e, con);
        C_E(tutto, codice);
        C_E(tutto, con);
        const Passo x = passo_turno(m, "cambia-turno", riga(parametri + " --accetta-errori"), righe);
        C_E(x.uscita, "ERRORI RIMASTI APERTI");
        C_E(x.uscita, scritto);
        NON_C_E(x.uscita, con);
        EXPECT_GT(errori(x.m), 0);
    };
    PacchettoInMemoria libero = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-2 --dal 2027-02-01"), {"mezzo: da assegnare"}).m;
    prova(libero, "--turno T-SCUOLA-1 --dal 2027-02-01", {"mezzo: ALFA-02"}, "K-CTR-068", "senza un'abilitazione richiesta dalle norme (dati personali: riservati)", "serve una di: D",
          "senza un'abilitazione richiesta dalle norme (dati personali: riservati)");
    prova(con_mattina(), "--turno T-MATTINA --dal 2027-02-01", {"mezzo: ALFA-07"}, "K-CTR-069", "1 errore sui dati particolari (salute): qui si dice solo quanti sono", "K-CTR-069",
          "non elencati uno per uno: 1 errore e nessun avviso");
}

// Gli errori degli orari di lavoro si dicono, non fermano.
TEST(TurniComandi, GliErroriDegliOrariNonFermano) {
    const Passo p = passo_turno(demo_2(), "cambia-turno", riga("--turno T-NOTTE --dal 2027-02-01"), {"aggiungi attivita: RISERVA / L-RIMESSA-ALFA / 06:00-22:50"});
    C_E(p.uscita, "ERRORI NUOVI sugli orari di lavoro (non fermano niente");
    NON_C_E(p.uscita, "RIMASTI APERTI");
    EXPECT_NO_THROW(giornata(p.m, "2027-02-02"));
}

// --- Le righe ----------------------------------------------------------------------------------------------------------------------------------------------------------------

// Un elemento da togliere si indica in un modo che non e' ambiguo: se lo e', il messaggio da' le scelte, e ogni scelta ne indica uno solo. Sabotaggio: ne prende uno a caso.
TEST(TurniComandi, UnElementoAmbiguo) {
    const PacchettoInMemoria m = passo_turno(con_mattina(), "correggi-turno", riga("--turno T-MATTINA --versione 1"),
                                             {"aggiungi attivita: PULIZIA / L-RIMESSA-ALFA / 09:10-09:20 / calendario CAL-SCUOLA-LV / giorni martedi", "aggiungi attivita: PULIZIA / F-STAZIONE / 09:10-09:20 / giorni venerdi",
                                              "aggiungi attivita: PULIZIA / L-RIMESSA-ALFA / 09:10-09:20 / giorni mercoledi, giovedi"}).m;
    const std::string e = errore_turno(m, "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01"), {"togli: PULIZIA 09:10"});
    C_E(e, "indica piu' di un elemento (riga 1): scrivere uno di questi");
    std::vector<std::string> scelte;
    static const std::regex re("\"(togli: [^\"]*)\"");
    for (std::sregex_iterator i(e.begin(), e.end(), re), fine; i != fine; ++i) scelte.push_back((*i)[1]);
    ASSERT_EQ(scelte.size(), 3u) << e;
    std::set<std::string> rimasti;
    for (const std::string& s : scelte) {
        const PacchettoInMemoria x = passo_turno(m, "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01"), {s}).m;
        const JsonDati t = turno_json(x, "T-MATTINA");
        EXPECT_EQ(t.at("versioni")[1].at("elementi").size() + 1, t.at("versioni")[0].at("elementi").size()) << s;
        rimasti.insert(t.at("versioni")[1].at("elementi").dump());
    }
    EXPECT_EQ(rimasti.size(), 3u);
    ERRORE(m, "cambia-turno", "--turno T-MATTINA --dal 2027-02-01", R{"togli: VUOTO 07:36"}, "K-ERR-079", "nel turno non c'e' VUOTO 07:36 (riga 1). Ci sono: PRESA 07:15; VUOTO 07:35; C-X-1");
    // kzero turni dice proprio quelle scelte.
    for (const std::string& s : scelte) EXPECT_TRUE([&] { const auto v = indicati(m, "T-MATTINA"); return std::find(v.begin(), v.end(), s.substr(7)) != v.end(); }()) << s;
    // Due elementi uguali in tutto: il numero.
    std::vector<ShiftItem> gemelli(2);
    for (ShiftItem& i : gemelli) {
        i.is_trip = false;
        i.activity.type.code = "PULIZIA";
    }
    EXPECT_EQ(kzero::api::turni::come_si_indica(gemelli, 1, Index(lettura(m).pacchetto)), "PULIZIA 00:00 / numero 2");
}

// Le righe parlano del turno com'era: le ore indicate non cambiano mentre si leggono, e un elemento si cambia una volta sola.
TEST(TurniComandi, LeRigheParlanoDelTurnoComEra) {
    const std::string p = "--turno T-MATTINA --dal 2027-02-01";
    const PacchettoInMemoria m = passo_turno(con_mattina(), "cambia-turno", riga(p), {"orario: VUOTO 08:58 / 09:00-09:10", "aggiungi attivita: VUOTO / L-RIMESSA-ALFA / 08:56-08:58", "orario: PRESA 07:15 / 07:10-07:20"}).m;
    EXPECT_EQ(indicati(m, "T-MATTINA", 2), (R{"PRESA 07:10", "VUOTO 07:35", "C-X-1", "ATTESA 08:15", "C-X-2", "VUOTO 08:56", "VUOTO 09:00"}));
    ERRORE(con_mattina(), "cambia-turno", p, (R{"orario: VUOTO 08:58 / 09:00-09:10", "togli: VUOTO 08:58"}), "K-ERR-079", "le righe 1 e 2 cambiano tutte e due l'attivita' VUOTO delle 08:58");
    ERRORE(con_mattina(), "cambia-turno", p, (R{"corsa: C-X-1", "togli: VUOTO 08:58"}), "K-ERR-050", "riga 2");
    ERRORE(con_mattina(), "cambia-turno", p, R{"orario: C-X-1 / 07:00-07:30"}, "K-ERR-079", "l'orario di una corsa (C-X-1) non e' nel turno");
    for (const auto& [r, pezzo] : std::vector<std::pair<std::string, std::string>>{{"mezzo ALFA-05", "campo: valore"},
                                                                                {"colore: rosso", "\"colore\" non e' tra i valori"},
                                                                                {"nome: X", "\"nome\" non e' tra i valori"},
                                                                                {"dal: 2027-01-01", "si scrivono con --dal"},
                                                                                {"aggiungi attivita: VUOTO / L-X", "un'attivita' si scrive"},
                                                                                {"aggiungi attivita: VUOTO / L-X / 08:00-07:00", "finisce prima di cominciare"},
                                                                                {"aggiungi attivita: VUOTO / L-X / 08:00-48:00", "non e' un orario"},
                                                                                {"aggiungi attivita: VUOTO / L-X / 08:00-09:00 / km vuoti due", "un numero"},
                                                                                {"aggiungi attivita: VUOTO / L-X / 08:00-09:00 / giorni festivo", "non e' un giorno"},
                                                                                {"aggiungi corsa: C-X-1 / assistente nessuno", "\"azienda\" o \"committente\""},
                                                                                {"togli: ", "manca il valore"},
                                                                                {"mezzo: a b", "non e' un codice"}})
        ERRORE(con_mattina(), "cambia-turno", p, R{r}, "K-ERR-050", pezzo);
}

// M3: un turno che nei suoi giorni non ha niente da fare (le corse girano gli altri giorni): lo dice, invece di "giornate che cambiano: nessuna" e basta. Sabotaggio: non lo dice.
TEST(TurniComandi, UnTurnoCheNonHaMaiNienteDaFare) {
    const R righe = {"calendario: CAL-MAR-VEN", "mezzo: da assegnare", "inizio: L-RIMESSA-ALFA", "fine: L-CENTRO", "corsa: C-VAL-3"};
    const char* riga_attesa = "vale in 69 giornate, ma in quei giorni non gira nessuna delle sue corse e non c'e' nessuna attivita': il turno non c'e'. Controllare il calendario (CAL-MAR-VEN).";
    const Passo p = passo_turno(demo_2(), "nuovo-turno", riga("--turno T-V --azienda ALFA --ruolo autista"), righe);
    C_E(p.uscita, "69 giornate nel periodo");
    C_E(p.uscita, "Giornate che cambiano: nessuna.");
    C_E(p.uscita, std::string("Attenzione: la versione 1 ") + riga_attesa);
    C_E(passo_turno(p.m, "correggi-turno", riga("--turno T-V --versione 1"), {"nota: X"}).uscita, riga_attesa);
    // Basta un giorno con qualcosa da fare, e non lo dice.
    const Passo q = passo_turno(p.m, "correggi-turno", riga("--turno T-V --versione 1"), {"aggiungi attivita: PULIZIA / L-CENTRO / 09:00-09:10 / giorni martedi"});
    NON_C_E(q.uscita, "Controllare il calendario");
    NON_C_E(passo_turno(con_corse(), "nuovo-turno", riga(kNuovo), kMattina).uscita, "Controllare il calendario");
}

// M4: una corsa tolta a cui serve un'attivita': il rifiuto da' le due righe intere, e ognuna, copiata, va bene. Sabotaggi: "serve a" lasciato; l'attivita' indicata com'e' dopo la modifica.
TEST(TurniComandi, LeRighePronteDiServeA) {
    const std::string p = "--turno T-MATTINA --dal 2027-02-01";
    const auto pronte = [](const std::string& e) {
        std::vector<std::string> v;
        static const std::regex re("\"((togli|sostituisci|attivita)[^\"]*)\"");
        for (std::sregex_iterator i(e.begin(), e.end(), re), fine; i != fine; ++i) v.push_back((*i)[1]);
        return v;
    };
    std::string e = errore_turno(con_mattina(), "cambia-turno", riga(p), {"togli: C-X-1"});
    EXPECT_EQ(pronte(e), (R{"togli: VUOTO 07:35", "sostituisci VUOTO 07:35: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1"})) << e;
    for (const std::string& x : pronte(e)) {
        const JsonDati t = turno_json(passo_turno(con_mattina(), "cambia-turno", riga(p), {"togli: C-X-1", x}).m, "T-MATTINA");
        EXPECT_EQ(t.at("versioni")[1].at("elementi").size(), x[0] == 't' ? 4u : 5u) << x;
        EXPECT_FALSE(contiene(t.at("versioni")[1].dump(), "serve_a")) << x;
    }
    // Tutti i campi, e un'altra corsa a cui serve ancora.
    const char* intera = "VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1,25 / calendario CAL-SCUOLA-LV / giorni martedi, giovedi / serve a ";
    const PacchettoInMemoria m = passo_turno(con_mattina(), "correggi-turno", riga("--turno T-MATTINA --versione 1"),
                                             {std::string("sostituisci VUOTO 07:35: attivita: ") + intera + "C-X-1, C-X-2 / nota Porta A / porta B"}).m;
    e = errore_turno(m, "cambia-turno", riga(p), {"togli: C-X-1"});
    C_E(e, std::string("\"sostituisci VUOTO 07:35: attivita: ") + intera + "C-X-2 / nota Porta A / porta B\"");
    EXPECT_NO_THROW(passo_turno(m, "cambia-turno", riga(p), {"togli: C-X-1", pronte(e).back()}));
    e = errore_turno(m, "cambia-turno", riga(p), {"togli: C-X-1", "togli: C-X-2"});   // tolte tutte e due: nelle righe pronte non ne resta nessuna
    for (const std::string& x : pronte(e)) EXPECT_NO_THROW(passo_turno(m, "cambia-turno", riga(p), {"togli: C-X-1", "togli: C-X-2", x})) << x;
    // Un'attivita' nuova di questa scrittura: la riga "aggiungi", senza la corsa.
    e = errore_turno(con_mattina(), "cambia-turno", riga(p), {"togli: C-X-1", "togli: VUOTO 07:35", "aggiungi attivita: PULIZIA / L-RIMESSA-ALFA / 09:30-09:40 / serve a C-X-1"});
    C_E(e, "o scriverla cosi': \"aggiungi attivita: PULIZIA / L-RIMESSA-ALFA / 09:30-09:40\"");
    // L'attivita' che la stessa scrittura cambia gia': al posto di quella riga. Con le righe intere: la riga dell'attivita'.
    e = errore_turno(con_mattina(), "cambia-turno", riga(p), {"togli: C-X-1", "orario: VUOTO 07:35 / 07:36-07:46"});
    C_E(e, "al posto della riga 2 serve una di queste: \"togli: VUOTO 07:35\" oppure \"sostituisci VUOTO 07:35: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:36-07:46 / km vuoti 1\"");
    for (const std::string& x : pronte(e)) EXPECT_NO_THROW(passo_turno(con_mattina(), "cambia-turno", riga(p), {"togli: C-X-1", x}));
    e = errore_turno(con_mattina(), "cambia-turno", riga(p), {"corsa: C-X-2", "attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45 / serve a C-X-1"});
    C_E(e, "togliere anche la riga dell'attivita', o scriverla cosi': \"attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45\"");
    EXPECT_NO_THROW(passo_turno(con_mattina(), "cambia-turno", riga(p), {"corsa: C-X-2", pronte(e).back()}));
}

// I km non scritti non sono mai 0: contati a parte, "almeno". Sabotaggio: contati come 0.
TEST(TurniComandi, IKmNonNotiNonSonoZero) {
    const Passo p = passo_turno(con_mattina(), "cambia-turno", riga("--turno T-MATTINA --dal 2027-02-01"), {"sostituisci VUOTO 07:35: attivita: VUOTO / L-RIMESSA-ALFA / verso F-STAZIONE / 07:35-07:45"});
    C_E(p.uscita, "a vuoto 1 (almeno: 1 elemento ha i km non scritti)");
    C_E(p.uscita, "prima: 07:15-09:06 (1 ora e 51 minuti), km a pieno 30,2, a vuoto 2, mezzo");
    const std::string t = elenco_turni(p.m, riga("--turno T-MATTINA")).uscita;
    C_E(t, "07:35-07:45  VUOTO \"Trasferimento a vuoto\", da L-RIMESSA-ALFA (Valfonda, rimessa Autoservizi Alfa) a F-STAZIONE (Valfonda, Stazione FVV); km a vuoto non scritti");
}

// --- kzero turni ----------------------------------------------------------------------------------------------------------------------------------------------------------------

TEST(TurniComandi, LElenco) {
    PacchettoInMemoria m = passo_turno(demo_2(), "cambia-turno", riga("--turno T-SCUOLA-1 --dal 2027-02-01 --al 2027-03-31 --giorni martedi"), {"mezzo: ALFA-07", "competenze: PEDANA"}).m;
    m = passo_turno(m, "fine-turno", riga("--turno T-SCUOLA-1 --dal 2027-06-01")).m;
    const std::string t = elenco_turni(m, riga("--turno T-SCUOLA-1")).uscita;
    C_E(t, "T-SCUOLA-1 \"Scuola 1\"  azienda ALFA, autista, ");
    C_E(t, "; dal 2027-06-01 non c'e' piu'");
    C_E(t, "Versione 2: dal 2027-02-01 al 2027-03-31, solo martedi; calendario CAL-SCUOLA-LV; ");
    C_E(t, "nata dalla 1");
    C_E(t, "Competenze richieste: riservato");
    NON_C_E(t, "PEDANA");
    const std::string aperto = elenco_turni(m, riga("--turno T-SCUOLA-1"), false, {true, true}).uscita;
    C_E(aperto, "Competenze richieste: PEDANA");
    // Con --data solo la versione di quel giorno, e i suoi elementi.
    const auto del = [&](const char* d) { return JsonDati::parse(elenco_turni(m, riga(std::string("--data ") + d), true).uscita); };
    const auto versione_nel = [&](const char* d) {
        const JsonDati j = del(d);
        for (const JsonDati& x : j.at("turni"))
            if (x.at("codice") == "T-SCUOLA-1") return x.at("versioni").size() == 1 ? x.at("versioni")[0].at("versione").get<int>() : -1;
        return 0;
    };
    EXPECT_EQ(versione_nel("2027-02-01"), 1);
    EXPECT_EQ(versione_nel("2027-02-02"), 2);
    EXPECT_EQ(versione_nel("2027-06-01"), 0);
    EXPECT_EQ(del("2027-02-02").at("turni").size(), JsonDati::parse(giornata(m, "2027-02-02", true).uscita).at("turni").size());
    // Un luogo privato: senza i dati personali solo il codice.
    NON_C_E(elenco_turni(m, riga("--turno T-AUTO")).uscita, "PR-01 (");
    ERRORE(m, "cambia-turno", "--turno T-X --dal 2027-01-01", R{"nota: X"}, "K-ERR-080", "T-X");
    EXPECT_TRUE(contiene(errore([&] { elenco_turni(m, riga("--turno T-X")); }), "K-ERR-080"));
    EXPECT_TRUE(contiene(errore([&] { elenco_turni(m, riga("--data 2030-01-01")); }), "fuori dal periodo"));
}

// --- A caso, con un seme fisso --------------------------------------------------------------------------------------------------------------------------------------------------

namespace {

// Un modello a parte, giorno per giorno: ogni versione ha i suoi giorni (tutti, anche quelli che il suo calendario non ha) e il suo calendario. Dopo ogni comando il programma deve dire la
// stessa cosa.
struct Modello {
    struct Versione {
        std::set<Day> suoi;
        const std::set<Day>* calendario = nullptr;
        int nata_da = 0;    // 0: nessuna
        std::string nota;   // il contenuto: ogni scrittura ne mette una diversa
    };
    std::map<int, Versione> versioni;
    int ultimo = 1;
    std::optional<Day> fine;
    bool finito(Day d) const { return fine && d >= *fine; }
    // I giorni veri; nascosti: anche quelli dopo la fine del turno.
    std::set<Day> giorni(int n, bool nascosti = false) const {
        const Versione& v = versioni.at(n);
        std::set<Day> g;
        for (Day d : v.suoi)
            if (v.calendario->count(d) && (nascosti || !finito(d))) g.insert(d);
        return g;
    }
    std::string del(Day d) const {
        for (const auto& [n, v] : versioni)
            if (!finito(d) && v.suoi.count(d) && v.calendario->count(d)) return v.nota;
        return std::string();
    }
    bool un_giorno_di_due() const {   // anche dopo la fine: annullarla deve restare possibile
        std::set<Day> visti;
        for (const auto& [n, v] : versioni)
            for (Day d : giorni(n, true))
                if (!visti.insert(d).second) return true;
        return false;
    }
};

// Le strade della storia a caso che devono esserci tutte (E1): una fine subito dopo un periodo senza turno, e un cambio che comincia in quel periodo, riuscito e rifiutato.
struct Strade {
    int fine_dopo_un_buco = 0, cambio_nel_buco = 0, solo_dopo_la_fine = 0;   // cambio_nel_buco: riuscito, e nel suo periodo un'altra versione ha dei giorni dopo la fine
};

void racconta(unsigned seme, Strade& strade) {
    std::mt19937 caso(seme);
    const auto tra = [&](int a, int b) { return a + static_cast<int>(caso() % static_cast<unsigned>(b - a + 1)); };
    PacchettoInMemoria m = passo_turno(demo_2(), "nuovo-turno", riga("--turno T-CASO --azienda ALFA --ruolo autista"),
                                       {"calendario: CAL-FERIALI", "mezzo: nessuno", "inizio: L-RIMESSA-ALFA", "fine: L-RIMESSA-ALFA", "attivita: RISERVA / L-RIMESSA-ALFA / 08:00-12:00", "nota: N0"}).m;
    Modello x;
    const Lettura l0 = lettura(m);
    const Index i0(l0.pacchetto);
    const DateRange pk = l0.pacchetto.manifest.period;
    std::map<std::string, std::set<Day>> calendari;
    for (const char* c : {"CAL-FERIALI", "CAL-SEMPRE"}) {
        const Calendar& cal = *i0.calendar(c);
        for (Day d = cal.range.from; d <= cal.range.to; ++d)
            if (calendar_active(cal, d, i0)) calendari[c].insert(d);
    }
    const std::set<Day>& tutti = calendari.at("CAL-SEMPRE");
    x.versioni[1] = {tutti, &calendari.at("CAL-FERIALI"), 0, "N0"};
    // Un turno rifiutato lo dice con K-ERR-079: un'uscita 3 (K-ERR-009, o un'eccezione che non e' un errore del programma) e' sempre un guasto.
    const auto rifiuto = [&](const std::string& comando, const std::string& parametri, const R& righe) {
        std::string e;
        EXPECT_NO_THROW(e = errore_turno(m, comando, riga(parametri), righe)) << "errore interno: " << comando << " " << parametri << " " << (righe.empty() ? "" : righe.back());
        EXPECT_FALSE(contiene(e, "K-ERR-009")) << e;
        return e;
    };
    int riusciti = 0, rifiutati = 0;
    const std::string t = "--turno T-CASO";
    for (int giro = 1; giro <= 30; ++giro) {
        SCOPED_TRACE(giro);
        const std::string nota = "N" + std::to_string(giro);
        Modello y = x;
        std::string comando, parametri = t;
        R righe;
        bool si_puo = true;
        const int cosa = tra(0, 9);
        std::vector<int> versioni;
        for (const auto& [n, v] : x.versioni) versioni.push_back(n);
        const int una = versioni[static_cast<std::size_t>(tra(0, static_cast<int>(versioni.size()) - 1))];
        // Il primo giorno del periodo senza turno che finisce proprio quando il turno finisce, se c'e'.
        std::optional<Day> buco;
        if (x.fine)
            for (Day d = *x.fine - 1; d > pk.from && x.del(d).empty(); --d) buco = d;
        bool nel_buco = false, nascosti = false;
        if (cosa <= 4) {   // cambia
            comando = "cambia-turno";
            nel_buco = buco && tra(0, 2) > 0;
            const Day dal = nel_buco ? *buco + tra(0, *x.fine - 1 - *buco) : pk.from + tra(0, 340), al = dal + tra(0, 90);
            const bool con_al = tra(0, nel_buco ? 3 : 1) == 1, con_giorni = tra(0, 1);
            const int g1 = tra(0, 6), g2 = tra(0, 6);
            parametri += " --dal " + text_from_day(dal);
            if (con_al) parametri += " --al " + text_from_day(al);
            if (con_giorni) parametri += std::string(" --giorni \"") + kzero::api::turni::nome_giorno(g1) + ", " + kzero::api::turni::nome_giorno(g2) + "\"";
            righe = {"nota: " + nota};
            const std::set<Day>* calendario = nullptr;
            if (const int c = tra(0, 3); c < 2 || nel_buco) {   // con i giorni feriali un buco resta un buco
                const char* quale = c == 0 && !nel_buco ? "CAL-FERIALI" : "CAL-SEMPRE";
                calendario = &calendari.at(quale);
                righe.push_back(std::string("calendario: ") + quale);
            }
            std::set<Day> dentro;
            for (Day d : tutti)
                if (d >= dal && (!con_al || d <= al) && (!con_giorni || static_cast<int>(weekday_of(d)) == g1 || static_cast<int>(weekday_of(d)) == g2)) dentro.insert(d);
            const auto comuni = [&](const std::set<Day>& a) {
                std::set<Day> g;
                std::set_intersection(a.begin(), a.end(), dentro.begin(), dentro.end(), std::inserter(g, g.end()));
                return g;
            };
            std::map<int, std::set<Day>> presi;
            for (int n : versioni)
                if (std::set<Day> g = comuni(x.giorni(n)); !g.empty()) presi[n] = std::move(g);
            int da = 0;
            if (presi.size() > 1) {
                EXPECT_TRUE(contiene(rifiuto(comando, parametri, righe), "valgono piu' versioni"));
                da = std::next(presi.begin(), tra(0, static_cast<int>(presi.size()) - 1))->first;
                parametri += " --versione " + std::to_string(da);
            } else if (presi.size() == 1) {
                da = presi.begin()->first;
            }
            const int n = x.ultimo + 1;
            if (dentro.empty() || x.finito(dal)) {
                si_puo = false;
            } else if (x.finito(*dentro.begin())) {   // comincia prima della fine, ma i suoi giorni sono tutti dopo
                si_puo = false;
                ++strade.solo_dopo_la_fine;
                EXPECT_TRUE(contiene(rifiuto(comando, parametri, righe), "non c'e' nessun giorno prima della fine")) << parametri;
            } else if (da) {
                // Oltre la fine della versione: si rifiuta. Il modello non sa le date scritte: guarda solo il messaggio.
                if (con_al && contiene(rifiuto(comando, parametri, righe), "e --al e' dopo")) {
                    EXPECT_LT(*x.giorni(da).rbegin(), al);
                    ++rifiutati;
                    continue;
                }
                si_puo = presi[da].size() < x.giorni(da).size();
                Modello::Versione nuova = x.versioni.at(da);
                nuova.suoi = comuni(nuova.suoi);
                nuova.nata_da = da;
                for (Day d : dentro) y.versioni.at(da).suoi.erase(d);
                y.versioni[n] = nuova;
            } else {
                int ultima = 0;
                Day quando = 0;
                for (int k : versioni)
                    for (Day d : x.giorni(k))
                        if (d < dal && (!ultima || d > quando)) {
                            ultima = k;
                            quando = d;
                        }
                si_puo = ultima != 0;
                Modello::Versione nuova = x.versioni.at(ultima ? ultima : una);
                nuova.nata_da = 0;
                nuova.suoi = dentro;
                // I giorni dalla fine in poi restano di chi li ha.
                for (int k : versioni)
                    if (!comuni(x.giorni(k, true)).empty()) {
                        nascosti = true;
                        for (Day d : x.versioni.at(k).suoi)
                            if (x.finito(d)) nuova.suoi.erase(d);
                    }
                y.versioni[n] = nuova;
            }
            if (y.versioni.count(n)) {
                y.versioni.at(n).nota = nota;
                if (calendario) y.versioni.at(n).calendario = calendario;
                si_puo = si_puo && !y.giorni(n).empty();
            }
            y.ultimo = n;
        } else if (cosa <= 6) {   // correggi le date: al, o dal, di una versione con un periodo solo
            comando = "correggi-turno";
            parametri += " --versione " + std::to_string(una);
            const Day nuovo = pk.from + tra(0, 340);
            const bool fine = tra(0, 1);
            righe = {std::string(fine ? "al: " : "dal: ") + text_from_day(nuovo), "nota: " + nota};
            Modello::Versione& v = y.versioni.at(una);
            v.nota = nota;
            const std::string e = rifiuto(comando, parametri, righe);
            if (!e.empty()) {   // i motivi possibili dipendono dalle date scritte, che il modello non ha
                EXPECT_TRUE(contiene(e, "K-ERR-079")) << e;
                ++rifiutati;
                continue;
            }
            JsonDati adesso = turno_json(m, "T-CASO");
            const JsonDati prima = versione(adesso, una);
            const JsonDati q = prima.value("quando", JsonDati::array({JsonDati::object()}));
            const JsonDati& p = fine ? q.back() : q.front();
            const bool in_piu = fine ? p.contains("al") && nuovo > giorno(p.at("al").get<std::string>()) : p.contains("dal") && nuovo < giorno(p.at("dal").get<std::string>());
            std::set<int> giorni_suoi;
            if (p.contains("giorni"))
                for (const JsonDati& g : p.at("giorni"))
                    for (int k = 0; k < 7; ++k)
                        if (g == kzero::api::turni::nome_giorno(k)) giorni_suoi.insert(k);
            Modello::Versione* madre = v.nata_da ? &y.versioni.at(v.nata_da) : nullptr;
            for (Day d : tutti) {
                if (v.suoi.count(d) && (fine ? d > nuovo : d < nuovo)) {
                    v.suoi.erase(d);
                    if (madre) madre->suoi.insert(d);
                } else if (in_piu && (giorni_suoi.empty() || giorni_suoi.count(static_cast<int>(weekday_of(d)))) &&
                           (fine ? d > giorno(p.at("al").get<std::string>()) && d <= nuovo : d < giorno(p.at("dal").get<std::string>()) && d >= nuovo)) {
                    v.suoi.insert(d);
                    if (madre) madre->suoi.erase(d);
                }
            }
        } else if (cosa <= 7 && versioni.size() > 1) {   // togli una versione
            comando = "togli-turno";
            parametri += " --versione " + std::to_string(una);
            const Modello::Versione via = x.versioni.at(una);
            if (via.nata_da) y.versioni.at(via.nata_da).suoi.insert(via.suoi.begin(), via.suoi.end());
            y.versioni.erase(una);
            for (auto& [n, v] : y.versioni)
                if (v.nata_da == una) v.nata_da = via.nata_da;
        } else {   // la fine, o annullarla
            comando = "fine-turno";
            Day dal = pk.from + tra(30, 340);
            if (!x.fine && tra(0, 2) > 0) {   // subito dopo un periodo senza turno: il primo giorno con il turno dopo uno senza
                Day d = dal;
                while (d < pk.to && !(x.del(d - 1).empty() && !x.del(d).empty())) ++d;
                if (d < pk.to) {
                    dal = d;
                    ++strade.fine_dopo_un_buco;
                }
            }
            if (x.fine) y.fine.reset();
            else y.fine = dal;
            parametri += x.fine ? " --togli" : " --dal " + text_from_day(dal);
            si_puo = x.fine || std::any_of(versioni.begin(), versioni.end(), [&](int n) { return !x.giorni(n).empty() && *x.giorni(n).begin() < dal; });
        }
        if (!si_puo || y.un_giorno_di_due()) {
            EXPECT_TRUE(contiene(rifiuto(comando, parametri, righe), "K-ERR-079")) << comando << " " << parametri << " " << (righe.empty() ? "" : righe.back());
            ++rifiutati;
            continue;
        }
        JsonDati u;
        ASSERT_NO_THROW(u = uscita_json(m, comando, riga(parametri), righe)) << comando << " " << parametri << " " << (righe.empty() ? "" : righe.back());
        const PacchettoInMemoria dopo = passo_turno(m, comando, riga(parametri), righe).m;
        const Lettura l = lettura(dopo);
        const Planner piano(l.pacchetto);
        const Shift& s = *piano.index().shift("T-CASO");
        int cambiate = 0, tolte = 0, passate = 0;
        for (Day d = pk.from; d <= pk.to; ++d) {
            const ShiftVersion* v = piano.version_on(s, d);
            ASSERT_EQ(v ? v->note : std::string(), y.del(d)) << comando << " " << parametri << " " << (righe.empty() ? "" : righe[0]) << ": " << text_from_day(d);
            if (x.del(d) == y.del(d)) continue;
            ++cambiate;
            tolte += y.del(d).empty();
            passate += d < giorno("2026-10-01");
        }
        EXPECT_EQ(u.at("giornate_cambiate").at("quante"), cambiate) << comando << " " << parametri;
        EXPECT_EQ(u.at("giornate_tolte").at("quante"), tolte);
        EXPECT_EQ(u.at("giornate_prima_della_data").at("quante"), passate);
        EXPECT_EQ(errori(dopo), 0);   // nessun errore nuovo, e mai due versioni lo stesso giorno
        if (comando == "cambia-turno") {   // P4: tolta la versione appena nata, ogni giorno ha la stessa versione di prima, compresi i giorni senza turno e quelli nascosti dalla fine
            const PacchettoInMemoria indietro = passo_turno(dopo, "togli-turno", riga(t + " --versione " + std::to_string(y.ultimo))).m;
            EXPECT_EQ(turno_json(indietro, "T-CASO"), turno_json(m, "T-CASO")) << comando << " " << parametri;
            strade.cambio_nel_buco += nascosti;
        }
        if (y.fine) {   // la fine si puo' sempre annullare
            EXPECT_NO_THROW(passo_turno(dopo, "fine-turno", riga(t + " --togli"))) << comando << " " << parametri;
        }
        m = dopo;
        x = y;
        ++riusciti;
    }
    EXPECT_GE(riusciti, 8);
    EXPECT_GE(rifiutati, 1);
    EXPECT_GE(strade.fine_dopo_un_buco, 1);
}
Strade storia_a_caso(unsigned seme) {
    Strade s;
    racconta(seme, s);
    return s;
}

}  // namespace

// I semi sono fissi: tre passano dal cambio che comincia nel periodo senza turno prima della fine, due dal periodo con dei giorni solo dopo la fine (E1).
TEST(TurniComandi, StoriaACaso1) {
    const Strade s = storia_a_caso(471);
    EXPECT_GE(s.cambio_nel_buco, 1);
}
TEST(TurniComandi, StoriaACaso2) {
    const Strade s = storia_a_caso(472);
    EXPECT_GE(s.solo_dopo_la_fine, 1);
}
TEST(TurniComandi, StoriaACaso3) {
    const Strade s = storia_a_caso(473);
    EXPECT_GE(s.cambio_nel_buco, 1);
}
TEST(TurniComandi, StoriaACaso4) {
    const Strade s = storia_a_caso(474);
    EXPECT_GE(s.cambio_nel_buco, 1);
    EXPECT_GE(s.solo_dopo_la_fine, 1);
}
