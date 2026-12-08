// K-Zero - prove delle finestre dei centri e del calendario delle schede persona (K-032; in fondo le prove che mancavano, K-033 punto 0).
// Dati inventati: il pacchetto di prova di tests/finestre_prove.hpp (il centro socio-educativo SC-SOCIO 09:00-16:30 con la regola 30/30
// del regolamento R-TN e il bordo della ditta 20/20; il centro di terapie SC-TERAPIE con l'orario fisso, senza orari, e l'anticipo 5 della
// ditta; il calendario CAL-SOCIO, chiuso a Natale e aperto a Carnevale; la scuola media con il calendario della scuola). I comandi girano
// sul pacchetto in memoria (senza cassaforte). Ogni prova dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "accesso.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "finestre.hpp"
#include "finestre_prove.hpp"
#include "schede_persona.hpp"

using namespace kzero;
using namespace kzero::api;
namespace fi = kzero::prove::finestre;
namespace pe = kzero::prove::persone;

namespace {

Day g(const char* t) { return *day_from_text(t); }
Minutes ore(const char* t) { return *minutes_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }
Package pacchetto(const PacchettoInMemoria& m) { return pe::lettura(m).pacchetto; }

// (const char*: con una std::string temporanea il compilatore teme un riferimento a un temporaneo)
const PersonCard& scheda(const Package& p, const char* codice) {
    for (const PersonCard& c : p.person_cards)
        if (c.code == codice) return c;
    throw std::logic_error(std::string("scheda persona che non c'e': ") + codice);
}

// La finestra del viaggio della scheda in quel giorno (la versione che vale quel giorno). Il pacchetto deve restare vivo.
TripWindow finestra(const Package& p, const char* codice, const char* giorno) {
    const PersonCard& c = scheda(p, codice);
    const PersonCardVersion* v = person_version_on(c, g(giorno));
    if (!v) throw std::logic_error("nessuna versione quel giorno");
    return trip_window(Index(p), c, *v, g(giorno));
}
std::optional<PersonTripDay> viaggio(const Package& p, const char* codice, const char* giorno) {
    return person_trip(p, Index(p), scheda(p, codice), g(giorno));
}
TimeVerdict ditta(const Package& p, const char* codice, const char* giorno, const char* ora) {
    const TripWindow w = finestra(p, codice, giorno);
    return judge_company_time(p, scheda(p, codice), w, g(giorno), ore(ora)).verdict;
}

// I problemi del pacchetto di quei controlli, con il messaggio (visibilita' piena).
std::vector<std::string> problemi(const PacchettoInMemoria& m, std::initializer_list<Check> solo) {
    const Lettura l = pe::lettura(m);
    const Presentatore pr(&l.pacchetto, &l.versioni, Visibilita{true, true});
    std::vector<std::string> out;
    for (const Problem& p : group_by_days(check_package(l.pacchetto)))
        if (std::find(solo.begin(), solo.end(), p.check) != solo.end())
            out.push_back(definizione_controllo(p.check).codice + " v" + std::to_string(p.variant) + ": " + pr.messaggio(p));
    return out;
}
bool uno_con(const std::vector<std::string>& v, const std::string& x) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& y) { return contiene(y, x); });
}
std::string tutti(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += x + "\n";
    return t;
}

Parametri su(const char* codice, const char* dal) {
    Parametri p = pe::par("telefonata (prova)", "2026-09-12");
    p.scheda = codice;
    p.dal = day_from_text(dal);
    return p;
}
const std::vector<std::string> kDeroga = {"giorni: lunedi", "dalle: 09:30", "alle: 09:45", "motivo: terapia del mattino (inventato)",
                                          "autorizzata da: responsabile del centro (inventato)"};
Parametri deroga_su(const char* codice, const char* dal, const char* al) {
    Parametri p = su(codice, dal);
    p.al = day_from_text(al);
    return p;
}
// La deroga di prova: SP-000001, il lunedi', dal 2026-09-14 al 2026-12-21, 09:30-09:45.
PacchettoInMemoria con_deroga(const PacchettoInMemoria& m) {
    return pe::passo(m, "deroga-persona", deroga_su("SP-000001", "2026-09-14", "2026-12-21"), kDeroga).m;
}
pe::Passo orario(const PacchettoInMemoria& m, const char* codice, const char* dal, const std::vector<std::string>& righe) {
    return pe::passo(m, "orario-persona", su(codice, dal), righe);
}
std::string orario_errore(const PacchettoInMemoria& m, const char* codice, const char* dal, const std::vector<std::string>& righe) {
    return pe::errore([&] { orario(m, codice, dal, righe); });
}
std::string deroga_errore(const PacchettoInMemoria& m, const Parametri& p, const std::vector<std::string>& righe) {
    return pe::errore([&] { pe::passo(m, "deroga-persona", p, righe); });
}

// L'elenco kzero schede-persona sul pacchetto in memoria, con quella visibilita'.
std::string elenco(const PacchettoInMemoria& m, Visibilita v, const char* codice, const char* data = nullptr, bool json = false) {
    Parametri p = pe::par("", "2026-09-12");
    p.argomenti = {"(in memoria)"};
    p.scheda = codice;
    if (data) p.data = day_from_text(data);
    p.includi_dati_personali = v.personali;
    p.includi_dati_particolari = v.particolari;
    if (json) p.formato = Formato::Json;
    accesso::LetturaPerComando lc;
    lc.lettura = pe::lettura(m);
    lc.visibilita = v;
    return schede_persona_su(*trova_comando("schede-persona"), p, std::move(lc)).uscita;
}

}  // namespace

// --- La finestra del viaggio ----------------------------------------------------------------------------------------------------

// Il luogo che conta e' l'arrivo all'andata e la partenza al ritorno; per un centro il bordo duro e' l'orario del giorno, la regola quella
// del regolamento con il bordo della ditta; per una scuola le attese, senza bordo duro e senza bordo della ditta. Sabotaggio: la finestra
// dal luogo sbagliato al ritorno (la casa: non controllabile); il bordo della ditta su una scuola.
TEST(Finestre, IlLuogoCheContaEIlBordoDuro) {
    const Package p = pacchetto(fi::letto());
    const TripWindow a = finestra(p, "SP-000001", "2026-09-14");
    ASSERT_NE(a.institute, nullptr);
    EXPECT_EQ(a.institute->code, "SC-SOCIO");
    EXPECT_TRUE(a.center);
    // Prima si controlla che ci sia, poi si legge: senza la regola (es. un sabotaggio) la prova fallisce, non si ferma.
    ASSERT_TRUE(a.hard);
    EXPECT_EQ(a.hard->from, ore("09:00"));
    EXPECT_EQ(a.hard->to, ore("16:30"));
    EXPECT_EQ(a.rule_kind, WindowRuleKind::Window);
    ASSERT_TRUE(a.rule);
    EXPECT_EQ(a.rule->from, ore("09:00"));
    EXPECT_EQ(a.rule->to, ore("09:30"));
    ASSERT_TRUE(a.company);
    EXPECT_EQ(a.company->to, ore("09:20"));

    const TripWindow r = finestra(p, "SP-000002", "2026-09-14");   // il ritorno: la partenza dal centro
    ASSERT_NE(r.institute, nullptr);
    EXPECT_EQ(r.institute->code, "SC-SOCIO");
    EXPECT_EQ(r.uncheckable, WindowUncheckable::None);
    ASSERT_TRUE(r.rule);
    EXPECT_EQ(r.rule->from, ore("16:00"));
    EXPECT_EQ(r.rule->to, ore("16:30"));
    ASSERT_TRUE(r.company);
    EXPECT_EQ(r.company->from, ore("16:10"));
    EXPECT_EQ(ditta(p, "SP-000002", "2026-09-14", "16:35"), TimeVerdict::OutsideHard);
    EXPECT_EQ(ditta(p, "SP-000002", "2026-09-14", "16:05"), TimeVerdict::OutsideRule);   // dentro la regola, fuori dal bordo della ditta
    EXPECT_EQ(ditta(p, "SP-000002", "2026-09-14", "16:10"), TimeVerdict::Inside);

    const TripWindow s = finestra(p, "SP-000007", "2026-09-14");   // la scuola media: l'attesa concordata
    ASSERT_NE(s.institute, nullptr);
    EXPECT_FALSE(s.center);
    EXPECT_FALSE(s.hard);
    EXPECT_FALSE(s.company);
    EXPECT_EQ(s.rule_kind, WindowRuleKind::Waits);
    ASSERT_TRUE(s.agreed);
    EXPECT_EQ(s.agreed->from, ore("07:35"));
    EXPECT_EQ(s.agreed->to, ore("07:55"));
    EXPECT_EQ(ditta(p, "SP-000007", "2026-09-14", "06:00"), TimeVerdict::OutsideRule);   // nessun bordo duro per le scuole

    EXPECT_EQ(finestra(p, "SP-000006", "2026-09-17").uncheckable, WindowUncheckable::NotInstitute);   // la palestra, non riconosciuta
    EXPECT_EQ(ditta(p, "SP-000006", "2026-09-17", "03:00"), TimeVerdict::Uncheckable);
}

// La regola viene dal regolamento per ogni tipo di centro (R-TN: socio_educativo e diurno 30/30, terapie l'orario fisso); un tipo che manca
// non ha regola (K-CTR-224 variante 0) e vale solo l'orario del centro. Sabotaggio: la regola ignorata per un tipo di centro.
TEST(Finestre, LaRegolaPerOgniTipoDiCentro) {
    const Package p = pacchetto(fi::letto());
    const Regulation* rtn = Index(p).regulation("R-TN");
    ASSERT_NE(rtn, nullptr);
    for (CenterType t : {CenterType::SocioEducational, CenterType::Day}) {
        const CenterWindowValue* v = center_window_value(*rtn, t);
        ASSERT_NE(v, nullptr) << center_type_code(t);
        EXPECT_FALSE(v->fixed_time);
        EXPECT_EQ(v->outbound_min, 30);
        EXPECT_EQ(v->return_min, 30);
    }
    ASSERT_NE(center_window_value(*rtn, CenterType::Therapy), nullptr);
    EXPECT_TRUE(center_window_value(*rtn, CenterType::Therapy)->fixed_time);
    EXPECT_EQ(center_window_value(*rtn, CenterType::Other), nullptr);
    EXPECT_EQ(finestra(p, "SP-000004", "2026-09-15").rule_kind, WindowRuleKind::FixedTime);

    // Senza il tipo socio_educativo nel regolamento: nessuna regola, solo l'orario del centro, e l'avviso.
    const PacchettoInMemoria senza = fi::cambia(fi::letto(), "regolamenti.json", [](JsonDati& d) {
        for (JsonDati& r : d.at("regolamenti"))
            if (r.at("codice") == "R-TN") r.at("parametri").at("finestra_centri").at("valori").at(0)["tipi_centro"] = {"diurno"};
    });
    const Package q = pacchetto(senza);
    const TripWindow w = finestra(q, "SP-000001", "2026-09-14");
    EXPECT_EQ(w.rule_kind, WindowRuleKind::Missing);
    EXPECT_EQ(w.missing, 0);
    EXPECT_EQ(judge_client_time(w, ore("12:00")).verdict, TimeVerdict::Inside);   // vale solo l'orario del centro
    EXPECT_EQ(judge_client_time(w, ore("08:59")).verdict, TimeVerdict::OutsideHard);
    EXPECT_EQ(ditta(q, "SP-000001", "2026-09-14", "09:10"), TimeVerdict::Inside);
    EXPECT_EQ(ditta(q, "SP-000001", "2026-09-14", "12:00"), TimeVerdict::OutsideRule);   // per la ditta vale anche il suo bordo
    EXPECT_TRUE(uno_con(problemi(senza, {Check::WindowRuleMissing}), "K-CTR-224 v0")) << tutti(problemi(senza, {Check::WindowRuleMissing}));
    // Un contratto con un regolamento senza la finestra dei centri: variante 1.
    const PacchettoInMemoria inv = fi::cambia(fi::letto(), "contratti.json", [](JsonDati& d) {
        for (JsonDati& c : d.at("contratti"))
            if (c.at("codice") == "CT-PERSONE") c["regolamento"] = "R-INV";
    });
    EXPECT_TRUE(uno_con(problemi(inv, {Check::WindowRuleMissing}), "K-CTR-224 v1")) << tutti(problemi(inv, {Check::WindowRuleMissing}));
}

// Le terapie: l'orario della scheda e' l'appuntamento (andata: arrivo non dopo; ritorno: partenza non prima della fine della seduta); senza
// l'orario del centro il bordo duro non si controlla ma la regola si'; l'anticipo della ditta all'andata si controlla, al ritorno si scrive
// soltanto. Sabotaggi: l'anticipo ignorato all'andata; l'anticipo controllato al ritorno; la regola non controllata senza l'orario del centro.
TEST(Finestre, TerapieConLOrarioFisso) {
    const PacchettoInMemoria m = fi::letto();
    const Package p = pacchetto(m);
    const TripWindow a = finestra(p, "SP-000004", "2026-09-15");
    EXPECT_EQ(a.uncheckable, WindowUncheckable::TherapyNoTimetable);
    EXPECT_TRUE(a.checkable());
    EXPECT_FALSE(a.hard);
    EXPECT_EQ(a.appointment, ore("10:00"));
    ASSERT_TRUE(a.company);
    EXPECT_EQ(a.company->to, ore("09:55"));
    EXPECT_EQ(ditta(p, "SP-000004", "2026-09-15", "10:05"), TimeVerdict::OutsideRule);
    EXPECT_EQ(ditta(p, "SP-000004", "2026-09-15", "10:00"), TimeVerdict::OutsideRule);   // l'anticipo della ditta
    EXPECT_EQ(ditta(p, "SP-000004", "2026-09-15", "09:55"), TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(a, ore("10:00")).verdict, TimeVerdict::Inside);   // il committente: senza il bordo della ditta

    const TripWindow r = finestra(p, "SP-000005", "2026-09-15");
    EXPECT_FALSE(r.company);
    ASSERT_NE(r.company_entry, nullptr);
    EXPECT_EQ(r.company_entry->lead_min, 5);
    EXPECT_EQ(ditta(p, "SP-000005", "2026-09-15", "10:55"), TimeVerdict::OutsideRule);
    EXPECT_EQ(ditta(p, "SP-000005", "2026-09-15", "11:00"), TimeVerdict::Inside);   // l'anticipo al ritorno non si controlla
    EXPECT_EQ(ditta(p, "SP-000005", "2026-09-15", "11:30"), TimeVerdict::Inside);

    EXPECT_TRUE(contiene(orario_errore(m, "SP-000004", "2026-09-14", {"martedi: confermato"}), "K-ERR-071"));
    const std::string ok = orario(m, "SP-000004", "2026-09-14", {"martedi: 09:50"}).uscita;
    EXPECT_TRUE(contiene(ok, "41 viaggi (41 dentro la regola)")) << ok;
    EXPECT_TRUE(contiene(ok, "bordo della ditta fino alle 09:55 (anticipo 5 minuti)")) << ok;
    EXPECT_TRUE(contiene(orario_errore(m, "SP-000005", "2026-09-14", {"martedi: 10:55"}), "fuori dalla regola"));
    const std::string ritorno = orario(m, "SP-000005", "2026-09-14", {"martedi: confermato"}).uscita;
    EXPECT_TRUE(contiene(ritorno, "anticipo della ditta 5 minuti (al ritorno si scrive soltanto: non si controlla)")) << ritorno;
    EXPECT_TRUE(uno_con(problemi(m, {Check::WindowUncheckable}), "K-CTR-225 v3: Il centro SC-TERAPIE"));
}

// --- Le deroghe --------------------------------------------------------------------------------------------------------------------

// Nessuna deroga supera il bordo duro: il comando la rifiuta, e una deroga scritta nei dati che lo supera non ammette l'orario (K-CTR-222
// variante 1). Sabotaggio: il bordo duro superato con una deroga.
TEST(Finestre, NessunaDerogaSuperaLOrarioDelCentro) {
    const PacchettoInMemoria m = fi::letto();
    std::vector<std::string> righe = kDeroga;
    righe[1] = "dalle: 08:50";
    const std::string e = deroga_errore(m, deroga_su("SP-000001", "2026-09-14", "2026-12-21"), righe);
    EXPECT_TRUE(contiene(e, "K-ERR-070")) << e;
    EXPECT_TRUE(contiene(e, "esce dall'orario del centro")) << e;

    // La stessa deroga scritta nei dati (a mano): non ammette le 08:55.
    const PacchettoInMemoria fuori = fi::cambia(con_deroga(m), "schede_persona.json", [](JsonDati& d) { d.at("deroghe").at(0)["dalle"] = "08:30"; });
    const Package p = pacchetto(fuori);
    const TripWindow w = finestra(p, "SP-000001", "2026-09-21");
    EXPECT_EQ(derogation_covering(p, scheda(p, "SP-000001"), w, g("2026-09-21"), ore("08:55")), nullptr);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-21", "08:55"), TimeVerdict::OutsideHard);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-21", "09:40"), TimeVerdict::Derogated);
    const std::string o = orario_errore(fuori, "SP-000001", "2026-09-14", {"lunedi: 08:55"});
    EXPECT_TRUE(contiene(o, "fuori dall'orario del centro")) << o;
    EXPECT_TRUE(uno_con(problemi(fuori, {Check::WindowDerogationUseless}), "K-CTR-222 v1")) << tutti(problemi(fuori, {Check::WindowDerogationUseless}));
}

// La deroga vale per la sua scheda, i suoi giorni della settimana e il suo periodo; dopo la fine l'orario torna fuori dalla regola, e la
// deroga finita non basta a orario-persona. Sabotaggi: la deroga fuori periodo o in un altro giorno; la deroga finita che ammette l'orario.
TEST(Finestre, LaDerogaValeSoloNeiSuoiGiorniENelSuoPeriodo) {
    const PacchettoInMemoria m = con_deroga(fi::letto());
    const Package p = pacchetto(m);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-21", "09:40"), TimeVerdict::Derogated);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-12-21", "09:40"), TimeVerdict::Derogated);    // l'ultimo giorno
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-22", "09:40"), TimeVerdict::OutsideRule);  // martedi'
    EXPECT_EQ(ditta(p, "SP-000001", "2027-01-11", "09:40"), TimeVerdict::OutsideRule);  // dopo la fine
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-21", "09:50"), TimeVerdict::OutsideRule);  // fuori dalla finestra della deroga
    EXPECT_EQ(ditta(p, "SP-000002", "2026-09-21", "15:40"), TimeVerdict::OutsideRule);  // un'altra scheda
    const PersonCard& c = scheda(p, "SP-000001");
    const TripWindow w = finestra(p, "SP-000001", "2027-01-11");
    const TimeJudgment j = judge_company_time(p, c, w, g("2027-01-11"), ore("09:40"));
    ASSERT_NE(j.derogation, nullptr);   // la deroga finita (K-CTR-220 variante 1)
    EXPECT_EQ(j.derogation->range.to, g("2026-12-21"));

    // Una deroga che comincia dopo: prima del suo dal non vale (e non e' "finita").
    const PacchettoInMemoria dopo = pe::passo(fi::letto(), "deroga-persona", deroga_su("SP-000001", "2026-10-05", "2026-12-21"), kDeroga).m;
    const Package q = pacchetto(dopo);
    const TimeJudgment k = judge_company_time(q, scheda(q, "SP-000001"), finestra(q, "SP-000001", "2026-09-28"), g("2026-09-28"), ore("09:40"));
    EXPECT_EQ(k.verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(k.derogation, nullptr);

    // orario-persona controlla fino alla fine della versione: la deroga finita non basta.
    const std::string e = orario_errore(m, "SP-000001", "2026-09-14", {"lunedi: 09:40"});
    EXPECT_TRUE(contiene(e, "K-ERR-071")) << e;
    EXPECT_TRUE(contiene(e, "dal 2027-01-11, 24 viaggi")) << e;
    EXPECT_TRUE(contiene(e, "o una nuova dopo quella finita il 2026-12-21")) << e;
}

// Un orario della ditta fuori dalla regola (o dal bordo della ditta) si scrive solo con una deroga valida in tutti i giorni in cui vale;
// dentro il bordo duro, mai fuori. Sabotaggio: l'orario della ditta fuori regola accettato senza deroga.
TEST(Finestre, LOrarioDellaDittaFuoriRegolaSoloConUnaDeroga) {
    const PacchettoInMemoria m = fi::letto();
    const std::string presto = orario_errore(m, "SP-000001", "2026-09-14", {"lunedi: 08:55"});
    EXPECT_TRUE(contiene(presto, "K-ERR-071")) << presto;
    EXPECT_TRUE(contiene(presto, "lunedi, 08:55: fuori dall'orario del centro (dal 2026-09-14, 39 viaggi)")) << presto;
    const std::string tardi = orario_errore(m, "SP-000001", "2026-09-14", {"lunedi: 09:40"});
    EXPECT_TRUE(contiene(tardi, "lunedi, 09:40: fuori dalla regola (dal 2026-09-14, 39 viaggi), senza una deroga")) << tardi;
    // Dentro la regola ma fuori dal bordo della ditta: il messaggio lo dice.
    EXPECT_TRUE(contiene(orario_errore(m, "SP-000001", "2026-09-14", {"lunedi: 09:25"}), "lunedi, 09:25: fuori dal bordo della ditta (dal 2026-09-14"));
    EXPECT_TRUE(orario_errore(m, "SP-000001", "2026-09-14", {"lunedi: 09:20"}).empty());
    EXPECT_TRUE(contiene(orario_errore(m, "SP-000002", "2026-09-14", {"lunedi: 16:35"}), "fuori dall'orario del centro"));
    EXPECT_TRUE(contiene(orario_errore(m, "SP-000002", "2026-09-14", {"lunedi: 15:50"}), "fuori dalla regola"));
    // "provvisorio" e "--togli" non controllano nulla.
    EXPECT_TRUE(orario_errore(m, "SP-000002", "2026-09-14", {"venerdi: provvisorio"}).empty());

    // Con la deroga fino al 2026-12-21 e la scelta "confermato" dal 2027-01-11: le 09:40 dal 2026-09-14 valgono solo fino al 2027-01-10.
    const PacchettoInMemoria d = orario(con_deroga(m), "SP-000001", "2027-01-11", {"lunedi: confermato"}).m;
    const pe::Passo x = orario(d, "SP-000001", "2026-09-14", {"lunedi: 09:40"});
    EXPECT_TRUE(contiene(x.uscita, "finestra: 15 viaggi (15 fuori dalla regola, coperti da una deroga)")) << x.uscita;
    EXPECT_TRUE(problemi(x.m, {Check::WindowCompanyOutsideRule}).empty()) << tutti(problemi(x.m, {Check::WindowCompanyOutsideRule}));
    // Tolta la scelta di gennaio (--togli non controlla), le 09:40 valgono anche dopo la deroga: K-CTR-220 variante 1, la deroga finita.
    Parametri t = su("SP-000001", "2027-01-11");
    t.togli = true;
    const PacchettoInMemoria y = pe::passo(x.m, "orario-persona", t).m;
    const std::vector<std::string> v = problemi(y, {Check::WindowCompanyOutsideRule});
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "K-CTR-220 v1")) << v[0];
    EXPECT_TRUE(contiene(v[0], "2026-12-21")) << v[0];
}

// kzero deroga-persona rifiuta una deroga che non torna (K-ERR-070) e la toglie con --togli. Sabotaggio: una deroga che non serve, che si
// sovrappone o in un giorno che la scheda non ha, scritta lo stesso.
TEST(Finestre, LaDerogaSiRifiutaQuandoNonTorna) {
    const PacchettoInMemoria m = fi::letto();
    const Parametri p = deroga_su("SP-000001", "2026-09-14", "2026-12-21");
    const auto con = [](std::size_t i, const std::string& riga) {
        std::vector<std::string> r = kDeroga;
        r[i] = riga;
        return r;
    };
    EXPECT_TRUE(contiene(deroga_errore(m, deroga_su("SP-000001", "2026-09-14", "2026-09-13"), kDeroga), "--al e' prima di --dal"));
    EXPECT_TRUE(contiene(deroga_errore(m, p, {"giorni: lunedi", "dalle: 09:30", "alle: 09:45"}), "Mancano le righe: motivo, autorizzata da"));
    EXPECT_TRUE(contiene(deroga_errore(m, p, con(1, "dalle: 09:50")), "e' dopo \"alle\""));
    EXPECT_TRUE(contiene(deroga_errore(m, p, con(0, "giorni: sabato")), "non ha viaggi il sabato"));
    const std::string inutile = deroga_errore(m, p, {"giorni: lunedi", "dalle: 09:00", "alle: 09:15", "motivo: x", "autorizzata da: y"});
    EXPECT_TRUE(contiene(inutile, "La deroga non serve")) << inutile;
    const PacchettoInMemoria d = con_deroga(m);
    const std::string doppia = deroga_errore(d, deroga_su("SP-000001", "2026-12-14", "2027-01-31"), kDeroga);
    EXPECT_TRUE(contiene(doppia, "si sovrappone")) << doppia;
    // "giorni: tutti": i giorni della scheda nel periodo.
    const pe::Passo tutti_i_giorni = pe::passo(m, "deroga-persona", p, con(0, "giorni: tutti"));
    const Weekdays giorni = pacchetto(tutti_i_giorni.m).person_derogations.at(0).days;
    int quanti = 0;
    for (int i = 0; i < 7; ++i) quanti += giorni.has(static_cast<Weekday>(i)) ? 1 : 0;
    EXPECT_EQ(quanti, 5);
    // Togliere: solo la deroga che comincia quel giorno.
    Parametri t = su("SP-000001", "2026-09-21");
    t.togli = true;
    EXPECT_TRUE(contiene(pe::errore([&] { pe::passo(d, "deroga-persona", t); }), "non ha una deroga dal 2026-09-21"));
    t.dal = day_from_text("2026-09-14");
    EXPECT_TRUE(pacchetto(pe::passo(d, "deroga-persona", t).m).person_derogations.empty());
    // Togliere la scheda (--tutte) toglie anche le sue deroghe.
    Parametri via = su("SP-000001", "2026-09-14");
    via.tutte = true;
    EXPECT_TRUE(pacchetto(pe::passo(d, "togli-scheda-persona", via).m).person_derogations.empty());
}

// Una deroga che non serve piu' (nessun viaggio nei suoi giorni, qui per una sospensione della scheda): K-CTR-222 variante 0. Sabotaggio:
// il controllo che non guarda i viaggi del periodo.
TEST(Finestre, LaDerogaCheNonServePiu) {
    Parametri s = deroga_su("SP-000001", "2026-09-14", "2026-12-21");
    s.scheda = "SP-000001";
    const PacchettoInMemoria m = pe::passo(con_deroga(fi::letto()), "sospendi-schede-persona", s, {"motivo: altro"}).m;
    EXPECT_TRUE(uno_con(problemi(m, {Check::WindowDerogationUseless}), "K-CTR-222 v0")) << tutti(problemi(m, {Check::WindowDerogationUseless}));
    EXPECT_TRUE(problemi(con_deroga(fi::letto()), {Check::WindowDerogationUseless}).empty());
}

// Le deroghe sono dati particolari: senza i particolari "riservate" sempre, anche quando non ce ne sono; "fuori dalla regola" e' comune;
// chi l'ha autorizzata e' personale (con tutti e due i permessi). Sabotaggio: la deroga visibile senza i particolari.
TEST(Finestre, LeDerogheSoloConIParticolari) {
    const PacchettoInMemoria m = con_deroga(fi::letto());
    for (const PacchettoInMemoria& x : {fi::letto(), m}) {
        const std::string senza = elenco(x, Visibilita{true, false}, "SP-000001");
        EXPECT_TRUE(contiene(senza, "Deroghe alle finestre: riservate (dati particolari: --includi-dati-particolari).")) << senza;
        EXPECT_FALSE(contiene(senza, "terapia del mattino")) << senza;
        EXPECT_FALSE(contiene(senza, "09:45")) << senza;
        const std::string json = elenco(x, Visibilita{true, false}, "SP-000001", nullptr, true);
        EXPECT_TRUE(contiene(json, "\"deroghe\": {\n    \"riservate\": true,\n    \"voci\": null\n  }")) << json;
    }
    const std::string solo_particolari = elenco(m, Visibilita{false, true}, "SP-000001");
    EXPECT_TRUE(contiene(solo_particolari, "motivo \"terapia del mattino (inventato)\"")) << solo_particolari;
    EXPECT_FALSE(contiene(solo_particolari, "responsabile del centro")) << solo_particolari;
    EXPECT_TRUE(contiene(elenco(m, Visibilita{true, true}, "SP-000001"), "chi l'ha autorizzata: responsabile del centro (inventato)"));
    EXPECT_FALSE(contiene(elenco(m, Visibilita{true, true}, "SP-000002"), "terapia del mattino"));   // solo le deroghe delle schede mostrate

    // L'uscita dei comandi: senza i particolari il conto "fuori dalla regola" (comune), mai la deroga.
    const PacchettoInMemoria d = orario(m, "SP-000001", "2027-01-11", {"lunedi: confermato"}).m;
    Parametri p = su("SP-000001", "2026-09-14");
    p.includi_dati_particolari = false;
    const std::string o = pe::passo(d, "orario-persona", p, {"lunedi: 09:40"}).uscita;
    EXPECT_TRUE(contiene(o, "15 fuori dalla regola; le deroghe sono dati particolari, si vedono con --includi-dati-particolari")) << o;
    EXPECT_FALSE(contiene(o, "coperti")) << o;
    Parametri q = deroga_su("SP-000002", "2026-09-14", "2026-12-21");
    q.includi_dati_particolari = false;
    const std::string w = pe::passo(m, "deroga-persona", q, {"giorni: venerdi", "dalle: 15:40", "alle: 15:50", "motivo: uscita anticipata (inventato)",
                                                             "autorizzata da: x"}).uscita;
    EXPECT_FALSE(contiene(w, "uscita anticipata")) << w;
    EXPECT_FALSE(contiene(w, "15:40")) << w;
}

// --- La lettura e i controlli ------------------------------------------------------------------------------------------------------

// La lettura non rifiuta mai per la finestra: un orario del committente fuori dall'orario del centro (K-CTR-219 variante 1) o dalla regola
// (K-CTR-221, "orario da confermare") e' un avviso, solo per le schede nuove o cambiate. Sabotaggio: la lettura rifiutata per un orario
// fuori finestra.
TEST(Finestre, LaLetturaNonRifiutaMai) {
    const pe::Passo l = pe::leggi(fi::base(), fi::file_k032(), "2026-09-10", [](Parametri& p) { p.stessa_persona = "2002=2001;2005=2004"; });
    EXPECT_TRUE(contiene(l.uscita, "Nuove 7")) << l.uscita;
    EXPECT_TRUE(contiene(l.uscita, "K-CTR-219")) << l.uscita;
    EXPECT_TRUE(contiene(l.uscita, "K-CTR-221")) << l.uscita;
    const Package p = pacchetto(l.m);
    EXPECT_EQ(scheda(p, "SP-000003").versions.at(0).content.reference(Weekday::Wednesday), ore("08:45"));
    // Rileggere lo stesso file: niente di nuovo, nessun avviso della finestra (solo le schede nuove o cambiate).
    const pe::Passo r = pe::leggi(l.m, fi::file_k032());
    EXPECT_FALSE(contiene(r.uscita, "K-CTR-219")) << r.uscita;
    EXPECT_FALSE(contiene(r.uscita, "K-CTR-221")) << r.uscita;
    // kzero controlla: gli stessi avvisi.
    const PacchettoInMemoria m = fi::letto();
    EXPECT_TRUE(uno_con(problemi(m, {Check::WindowOutsideHard}), "K-CTR-219 v1: Scheda persona SP-000003: 39 viaggi"));
    EXPECT_TRUE(uno_con(problemi(m, {Check::WindowClientOutsideRule}), "K-CTR-221 v0: Scheda persona SP-000002: 39 viaggi"));
}

// Il bordo della ditta e' solo piu' stretto della regola: piu' largo e' un errore (K-CTR-223 variante 0) e non allarga mai la regola; con
// l'altra forma (1), su una scuola (2) o due volte (3) e' un errore. Sabotaggio: il bordo della ditta piu' largo accettato.
TEST(Finestre, IlBordoDellaDittaSoloPiuStretto) {
    const auto con_bordi = [](JsonDati bordi) {
        return fi::cambia(fi::letto(), "aziende.json", [&](JsonDati& d) {
            for (JsonDati& a : d.at("aziende"))
                if (a.at("azienda") == "ALFA") a["finestre_centri"] = bordi;
        });
    };
    EXPECT_TRUE(problemi(fi::letto(), {Check::WindowCompanyInvalid}).empty());
    const PacchettoInMemoria largo = con_bordi(JsonDati::parse(R"([{"scuola": "SC-SOCIO", "andata_minuti": 45, "ritorno_minuti": 20}])"));
    const std::vector<std::string> v = problemi(largo, {Check::WindowCompanyInvalid});
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "K-CTR-223 v0")) << v[0];
    EXPECT_EQ(definizione_controllo(Check::WindowCompanyInvalid).livello, Livello::Errore);
    const Package p = pacchetto(largo);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-14", "09:40"), TimeVerdict::OutsideRule);   // mai oltre la regola

    const PacchettoInMemoria forma = con_bordi(JsonDati::parse(R"([{"scuola": "SC-SOCIO", "anticipo_minuti": 5}, {"scuola": "SC-TERAPIE", "andata_minuti": 5, "ritorno_minuti": 5}])"));
    const std::vector<std::string> f = problemi(forma, {Check::WindowCompanyInvalid});
    EXPECT_EQ(std::count_if(f.begin(), f.end(), [](const std::string& x) { return contiene(x, "K-CTR-223 v1"); }), 2) << tutti(f);
    const Package q = pacchetto(forma);
    EXPECT_EQ(finestra(q, "SP-000001", "2026-09-14").company_entry, nullptr);   // con la forma sbagliata non vale
    EXPECT_EQ(ditta(q, "SP-000001", "2026-09-14", "09:25"), TimeVerdict::Inside);

    const PacchettoInMemoria scuola = con_bordi(JsonDati::parse(R"([{"scuola": "SC-MEDIE", "andata_minuti": 5, "ritorno_minuti": 5}, {"scuola": "SC-SOCIO", "andata_minuti": 20, "ritorno_minuti": 20}, {"scuola": "SC-SOCIO", "andata_minuti": 10, "ritorno_minuti": 10}])"));
    const std::vector<std::string> s = problemi(scuola, {Check::WindowCompanyInvalid});
    EXPECT_TRUE(uno_con(s, "K-CTR-223 v2")) << tutti(s);
    EXPECT_TRUE(uno_con(s, "K-CTR-223 v3")) << tutti(s);
    const Package r = pacchetto(scuola);
    EXPECT_FALSE(finestra(r, "SP-000007", "2026-09-14").company);
    EXPECT_EQ(*finestra(r, "SP-000001", "2026-09-14").company->to, ore("09:20"));   // vale il primo
}

// Gli orari e le regole dei centri che non tornano: K-CTR-228 (arrivo richiesto prima dell'apertura, orario autorizzato fuori), K-CTR-229
// (lo stesso tipo di centro due volte), K-CTR-021 varianti 2 e 3 (l'attesa concordata con un centro piu' larga della regola). Sabotaggio:
// un orario autorizzato fuori dall'orario del centro che allarga la regola.
TEST(Finestre, OrariERegoleDeiCentriCheNonTornano) {
    const PacchettoInMemoria m = fi::cambia(fi::letto(), "scuole.json", [](JsonDati& d) {
        for (JsonDati& s : d.at("scuole"))
            if (s.at("codice") == "SC-SOCIO") {
                JsonDati& o = s.at("orari").at(0);
                o["arrivo_entro"] = "08:50";
                o["orari_autorizzati"] = JsonDati::parse(R"([{"tipo": "arrivo", "orario": "08:45", "accordo": "prova"}, {"tipo": "arrivo", "orario": "09:40", "accordo": "prova"}])");
                o["attesa_concordata"] = JsonDati::parse(R"({"prima_minuti": 40, "dopo_minuti": 40, "accordo": "prova"})");
            }
    });
    const std::vector<std::string> v = problemi(m, {Check::WindowCenterTimesInvalid, Check::WaitOutsideRegulation});
    EXPECT_TRUE(uno_con(v, "K-CTR-228 v0")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-228 v1")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-021 v2")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-021 v3")) << tutti(v);
    const Package p = pacchetto(m);
    const TripWindow w = finestra(p, "SP-000001", "2026-09-14");
    EXPECT_EQ(w.authorized, std::vector<Minutes>{ore("09:40")});   // le 08:45 non valgono
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-14", "08:45"), TimeVerdict::OutsideHard);

    const PacchettoInMemoria doppio = fi::cambia(fi::letto(), "regolamenti.json", [](JsonDati& d) {
        for (JsonDati& r : d.at("regolamenti"))
            if (r.at("codice") == "R-TN")
                r.at("parametri").at("finestra_centri").at("valori").push_back(JsonDati::parse(R"({"tipi_centro": ["diurno"], "orario_fisso": true})"));
    });
    EXPECT_TRUE(uno_con(problemi(doppio, {Check::WindowRuleRepeated}), "K-CTR-229 v0"));
}

// La finestra non controllabile: luogo non riconosciuto (0), piu' scuole nello stesso luogo (1), nessun orario quel giorno (2), terapie
// senza orario (3); orario-persona non rifiuta ma conta i viaggi "non controllabili". Sabotaggio: una scuola scelta a caso tra due.
TEST(Finestre, LaFinestraNonControllabile) {
    const PacchettoInMemoria m = fi::letto();
    const std::vector<std::string> v = problemi(m, {Check::WindowUncheckable});
    EXPECT_TRUE(uno_con(v, "K-CTR-225 v0: Scheda persona SP-000006")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-225 v2: SC-MEDIE")) << tutti(v);
    const std::string o = orario(m, "SP-000006", "2026-09-14", {"giovedi: 13:00"}).uscita;
    EXPECT_TRUE(contiene(o, "41 viaggi (41 non controllabili)")) << o;

    // Un secondo centro nello stesso luogo del SC-SOCIO.
    const PacchettoInMemoria due = fi::cambia(m, "scuole.json", [](JsonDati& d) {
        JsonDati x = d.at("scuole").back();
        for (const JsonDati& s : d.at("scuole"))
            if (s.at("codice") == "SC-SOCIO") x = s;
        x["codice"] = "SC-SOCIO-2";
        x.erase("codici_esterni");
        d.at("scuole").push_back(x);
    });
    const Package p = pacchetto(due);
    EXPECT_EQ(finestra(p, "SP-000001", "2026-09-14").uncheckable, WindowUncheckable::ManyInstitutes);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-14", "12:00"), TimeVerdict::Uncheckable);
    EXPECT_TRUE(uno_con(problemi(due, {Check::WindowUncheckable}), "K-CTR-225 v1"));
}

// --- Il calendario -----------------------------------------------------------------------------------------------------------------

// Il calendario della scuola o del centro del luogo che conta: chiuso = nessun viaggio (Natale al centro, Carnevale alla scuola); il centro
// e' aperto a Carnevale; fuori dal periodo del calendario il viaggio si conta come senza (K-CTR-226 variante 1). Sabotaggio: i viaggi in un
// giorno fuori calendario.
TEST(Finestre, IlCalendarioDelCentro) {
    const PacchettoInMemoria m = fi::letto();
    const Package p = pacchetto(m);
    const std::optional<PersonTripDay> natale = viaggio(p, "SP-000001", "2026-12-28");
    ASSERT_TRUE(natale);
    EXPECT_EQ(natale->calendar, CalendarCover::Closed);
    EXPECT_FALSE(natale->runs());
    const std::optional<PersonTripDay> carnevale = viaggio(p, "SP-000001", "2027-02-08");
    ASSERT_TRUE(carnevale);
    EXPECT_EQ(carnevale->calendar, CalendarCover::Open);
    EXPECT_TRUE(carnevale->runs());
    const std::optional<PersonTripDay> scuola = viaggio(p, "SP-000007", "2027-02-08");
    ASSERT_TRUE(scuola);
    EXPECT_EQ(scuola->calendar, CalendarCover::Closed);
    EXPECT_FALSE(scuola->runs());
    const std::optional<PersonTripDay> giugno = viaggio(p, "SP-000007", "2027-06-14");
    ASSERT_TRUE(giugno);
    EXPECT_EQ(giugno->calendar, CalendarCover::Outside);
    EXPECT_TRUE(giugno->runs());
    EXPECT_TRUE(uno_con(problemi(m, {Check::WindowCalendarMissing}), "K-CTR-226 v1: Il calendario di SC-MEDIE"));
    // I conti passano dal calendario: 195 viaggi della SP-000001 (feste e Natale tolti).
    EXPECT_TRUE(uno_con(problemi(m, {Check::PersonTimesProvisional}), "Scheda persona SP-000001: 195 viaggi"));
    // L'elenco con --data dice il calendario.
    EXPECT_TRUE(contiene(elenco(m, Visibilita{false, false}, "SP-000001", "2026-12-28"), "il calendario dice chiuso: nessun viaggio"));
    EXPECT_TRUE(contiene(elenco(m, Visibilita{false, false}, "SP-000001", "2027-02-08"), "il calendario dice aperto"));
    // Senza il calendario del centro: K-CTR-226 variante 0, e i viaggi a Natale ci sono.
    const PacchettoInMemoria senza = fi::cambia(m, "scuole.json", [](JsonDati& d) {
        for (JsonDati& s : d.at("scuole"))
            if (s.at("codice") == "SC-SOCIO") s.erase("calendario");
    });
    EXPECT_TRUE(uno_con(problemi(senza, {Check::WindowCalendarMissing}), "K-CTR-226 v0"));
    EXPECT_TRUE(viaggio(pacchetto(senza), "SP-000001", "2026-12-28")->runs());
}

// Una sospensione per luogo vale anche con il calendario (anche in un giorno in cui il centro e' aperto); se non toglie nessun giorno in
// piu' del calendario e' un avviso (K-CTR-227), ma resta. Sabotaggio: la sospensione per luogo che non vale piu' con il calendario.
TEST(Finestre, LaSospensionePerLuogoValeAncheConIlCalendario) {
    Parametri s = deroga_su("SP-000001", "2027-02-08", "2027-02-09");
    s.scheda.clear();
    s.luogo = "L-SOCIO";
    const PacchettoInMemoria m = pe::passo(fi::letto(), "sospendi-schede-persona", s, {"motivo: chiusura"}).m;
    const Package p = pacchetto(m);
    const std::optional<PersonTripDay> t = viaggio(p, "SP-000001", "2027-02-08");
    ASSERT_TRUE(t);
    EXPECT_EQ(t->calendar, CalendarCover::Open);
    EXPECT_NE(t->suspension, nullptr);
    EXPECT_FALSE(t->runs());
    EXPECT_TRUE(problemi(m, {Check::WindowSuspensionDouble}).empty());

    Parametri n = deroga_su("SP-000001", "2026-12-24", "2027-01-06");
    n.scheda.clear();
    n.luogo = "L-SOCIO";
    const PacchettoInMemoria d = pe::passo(fi::letto(), "sospendi-schede-persona", n, {"motivo: chiusura"}).m;
    EXPECT_TRUE(uno_con(problemi(d, {Check::WindowSuspensionDouble}), "K-CTR-227 v0")) << tutti(problemi(d, {Check::WindowSuspensionDouble}));
    EXPECT_NE(viaggio(pacchetto(d), "SP-000001", "2026-12-28")->suspension, nullptr);   // la sospensione resta
}

// --- K-033, punto 0: le prove che mancavano al K-032 -----------------------------------------------------------------------------------

namespace {

// Il pacchetto con l'orario del SC-SOCIO cambiato (il primo, quello di tutti i giorni).
PacchettoInMemoria con_orario_socio(const std::function<void(JsonDati&)>& f) {
    return fi::cambia(fi::letto(), "scuole.json", [&](JsonDati& d) {
        for (JsonDati& s : d.at("scuole"))
            if (s.at("codice") == "SC-SOCIO") f(s.at("orari").at(0));
    });
}

}  // namespace

// (1) La deroga vale per la sua scheda: quella della SP-000001 (mercoledi', 09:30-09:45) non ammette l'orario della SP-000003, che va allo
// stesso centro, lo stesso giorno, nello stesso verso. Sabotaggio: la deroga presa senza guardare la scheda.
TEST(Finestre, LaDerogaDiUnaSchedaNonValePerUnAltra) {
    const PacchettoInMemoria m =
        pe::passo(fi::letto(), "deroga-persona", deroga_su("SP-000001", "2026-09-14", "2026-12-21"),
                  {"giorni: mercoledi", "dalle: 09:30", "alle: 09:45", "motivo: terapia del mattino (inventato)", "autorizzata da: responsabile del centro (inventato)"})
            .m;
    const Package p = pacchetto(m);
    const TripWindow w = finestra(p, "SP-000003", "2026-09-16");
    ASSERT_NE(w.institute, nullptr);
    EXPECT_EQ(w.institute->code, "SC-SOCIO");
    EXPECT_EQ(w.direction, Direction::Outbound);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-16", "09:40"), TimeVerdict::Derogated);
    EXPECT_EQ(ditta(p, "SP-000003", "2026-09-16", "09:40"), TimeVerdict::OutsideRule);
    EXPECT_EQ(derogation_covering(p, scheda(p, "SP-000003"), w, g("2026-09-16"), ore("09:40")), nullptr);
    const std::string e = orario_errore(m, "SP-000003", "2026-09-14", {"mercoledi: 09:40"});
    EXPECT_TRUE(contiene(e, "K-ERR-071")) << e;
    EXPECT_TRUE(contiene(e, "mercoledi, 09:40: fuori dalla regola")) << e;
    EXPECT_TRUE(contiene(e, "senza una deroga")) << e;
}

// (2) Gli accordi del centro stringono la regola: con arrivo_entro dentro la regola (09:15), un arrivo tra le 09:15 e la fine della regola
// (09:30) e' fuori dalla regola; con l'attesa concordata piu' stretta della regola (10 minuti all'andata, 15 al ritorno), un orario tra
// l'accordo e la regola e' fuori dalla regola, all'andata e al ritorno, anche dentro il bordo della ditta. Sabotaggi: arrivo_entro ignorato;
// l'attesa concordata ignorata all'andata; l'attesa concordata ignorata al ritorno.
TEST(Finestre, GliAccordiDelCentroStringonoLaRegola) {
    const PacchettoInMemoria a = con_orario_socio([](JsonDati& o) { o["arrivo_entro"] = "09:15"; });
    const Package p = pacchetto(a);
    const TripWindow w = finestra(p, "SP-000001", "2026-09-14");
    ASSERT_TRUE(w.rule);
    ASSERT_TRUE(w.agreed);
    EXPECT_EQ(w.rule->to, ore("09:30"));
    EXPECT_EQ(w.agreed->to, ore("09:15"));
    EXPECT_EQ(judge_client_time(w, ore("09:15")).verdict, TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(w, ore("09:20")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(ditta(p, "SP-000001", "2026-09-14", "09:18"), TimeVerdict::OutsideRule);   // dentro il bordo della ditta (09:20), fuori dall'accordo
    const std::string e = orario_errore(a, "SP-000001", "2026-09-14", {"lunedi: 09:18"});
    EXPECT_TRUE(contiene(e, "lunedi, 09:18: fuori dalla regola (dal 2026-09-14")) << e;
    EXPECT_EQ(judge_client_time(finestra(p, "SP-000002", "2026-09-14"), ore("16:05")).verdict, TimeVerdict::Inside);   // il ritorno non cambia

    const PacchettoInMemoria b =
        con_orario_socio([](JsonDati& o) { o["attesa_concordata"] = JsonDati::parse(R"({"prima_minuti": 10, "dopo_minuti": 15, "accordo": "prova"})"); });
    const Package q = pacchetto(b);
    const TripWindow x = finestra(q, "SP-000001", "2026-09-14");
    ASSERT_TRUE(x.agreed);
    EXPECT_EQ(x.agreed->to, ore("09:10"));
    EXPECT_EQ(judge_client_time(x, ore("09:10")).verdict, TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(x, ore("09:12")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(ditta(q, "SP-000001", "2026-09-14", "09:12"), TimeVerdict::OutsideRule);
    const TripWindow y = finestra(q, "SP-000002", "2026-09-14");
    ASSERT_TRUE(y.rule);
    ASSERT_TRUE(y.agreed);
    EXPECT_EQ(y.rule->from, ore("16:00"));
    EXPECT_EQ(y.agreed->from, ore("16:15"));
    EXPECT_EQ(judge_client_time(y, ore("16:15")).verdict, TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(y, ore("16:10")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(ditta(q, "SP-000002", "2026-09-14", "16:12"), TimeVerdict::OutsideRule);   // dentro il bordo della ditta (16:10), fuori dall'accordo
    const std::string r = orario_errore(b, "SP-000002", "2026-09-14", {"lunedi: 16:12"});
    EXPECT_TRUE(contiene(r, "lunedi, 16:12: fuori dalla regola (dal 2026-09-14")) << r;
    const std::string s = orario_errore(b, "SP-000001", "2026-09-14", {"lunedi: 09:12"});
    EXPECT_TRUE(contiene(s, "lunedi, 09:12: fuori dalla regola (dal 2026-09-14")) << s;
    EXPECT_TRUE(problemi(b, {Check::WaitOutsideRegulation}).empty()) << tutti(problemi(b, {Check::WaitOutsideRegulation}));   // piu' stretta: va bene
}

// (3) Un orario autorizzato vale solo nel suo verso: quello di ripresa al ritorno, quello di arrivo all'andata. Sabotaggio: gli orari
// autorizzati presi per tutti e due i versi.
TEST(Finestre, GliOrariAutorizzatiSoloNelLoroVerso) {
    const auto con_autorizzati = [](const char* json) {
        return con_orario_socio([&](JsonDati& o) { o["orari_autorizzati"] = JsonDati::parse(json); });
    };
    const Package p = pacchetto(con_autorizzati(
        R"([{"tipo": "arrivo", "orario": "09:45", "accordo": "prova"}, {"tipo": "ripresa", "orario": "15:50", "accordo": "prova"}])"));
    const TripWindow a = finestra(p, "SP-000001", "2026-09-14"), r = finestra(p, "SP-000002", "2026-09-14");
    EXPECT_EQ(a.authorized, std::vector<Minutes>{ore("09:45")});
    EXPECT_EQ(r.authorized, std::vector<Minutes>{ore("15:50")});
    EXPECT_EQ(judge_client_time(a, ore("09:45")).verdict, TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(r, ore("15:50")).verdict, TimeVerdict::Inside);

    const Package q = pacchetto(con_autorizzati(
        R"([{"tipo": "ripresa", "orario": "09:45", "accordo": "prova"}, {"tipo": "arrivo", "orario": "15:50", "accordo": "prova"}])"));
    const TripWindow b = finestra(q, "SP-000001", "2026-09-14"), s = finestra(q, "SP-000002", "2026-09-14");
    EXPECT_EQ(b.authorized, std::vector<Minutes>{ore("15:50")});   // all'andata l'arrivo, al ritorno la ripresa
    EXPECT_EQ(s.authorized, std::vector<Minutes>{ore("09:45")});
    EXPECT_EQ(judge_client_time(b, ore("09:45")).verdict, TimeVerdict::OutsideRule);   // la ripresa non vale all'andata
    EXPECT_EQ(judge_client_time(s, ore("15:50")).verdict, TimeVerdict::OutsideRule);   // l'arrivo non vale al ritorno
}

// (4) Una scuola, al ritorno: la regola comincia alla fine delle lezioni (attesa concordata, o se manca quella del regolamento); un ritorno
// prima della fine e' fuori dalla regola. Il pacchetto non ha un ritorno da scuola: la prova gira la versione della SP-000007 (andata alla
// scuola media, 07:55-12:00, attesa concordata dopo 15 minuti). Sabotaggio: la regola del ritorno aperta anche prima della fine delle lezioni.
TEST(Finestre, ScuolaIlRitornoPrimaDellaFineDelleLezioni) {
    const auto ritorno = [](const Package& p, const char* giorno) {
        const PersonCard& c = scheda(p, "SP-000007");
        const PersonCardVersion* v = person_version_on(c, g(giorno));
        if (!v) throw std::logic_error("nessuna versione quel giorno");
        PersonCardVersion r = *v;
        std::swap(r.content.departure, r.content.arrival);
        r.content.direction = Direction::Return;
        return trip_window(Index(p), c, r, g(giorno));
    };
    const Package p = pacchetto(fi::letto());
    const TripWindow w = ritorno(p, "2026-09-14");
    ASSERT_NE(w.institute, nullptr);
    EXPECT_EQ(w.institute->code, "SC-MEDIE");
    EXPECT_FALSE(w.center);
    EXPECT_EQ(w.rule_kind, WindowRuleKind::Waits);
    EXPECT_EQ(w.wait_source, WaitSource::Agreed);
    ASSERT_TRUE(w.rule);
    EXPECT_EQ(w.rule->from, ore("12:00"));
    EXPECT_EQ(w.rule->to, ore("12:15"));
    EXPECT_EQ(judge_client_time(w, ore("11:59")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(judge_client_time(w, ore("11:45")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(judge_client_time(w, ore("12:00")).verdict, TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(w, ore("12:15")).verdict, TimeVerdict::Inside);
    EXPECT_EQ(judge_client_time(w, ore("12:16")).verdict, TimeVerdict::OutsideRule);
    // Senza l'attesa concordata: quella del regolamento (R-TN, 20 minuti dopo), sempre dalla fine delle lezioni.
    const PacchettoInMemoria senza = fi::cambia(fi::letto(), "scuole.json", [](JsonDati& d) {
        for (JsonDati& s : d.at("scuole"))
            if (s.at("codice") == "SC-MEDIE") s.at("orari").at(0).erase("attesa_concordata");
    });
    const Package q = pacchetto(senza);
    const TripWindow x = ritorno(q, "2026-09-14");
    EXPECT_EQ(x.wait_source, WaitSource::Regulation);
    ASSERT_TRUE(x.rule);
    EXPECT_EQ(x.rule->from, ore("12:00"));
    EXPECT_EQ(x.rule->to, ore("12:20"));
    EXPECT_EQ(judge_client_time(x, ore("11:55")).verdict, TimeVerdict::OutsideRule);
    EXPECT_EQ(judge_client_time(x, ore("12:20")).verdict, TimeVerdict::Inside);
}

// (5) Il bordo della ditta piu' largo della regola solo al ritorno (andata 20, ritorno 45 contro 30 e 30) e' K-CTR-223 variante 0, e non
// allarga la regola. Sabotaggio: il confronto fatto solo sull'andata.
TEST(Finestre, IlBordoDellaDittaPiuLargoSoloAlRitorno) {
    const PacchettoInMemoria largo = fi::cambia(fi::letto(), "aziende.json", [](JsonDati& d) {
        for (JsonDati& a : d.at("aziende"))
            if (a.at("azienda") == "ALFA")
                a["finestre_centri"] = JsonDati::parse(R"([{"scuola": "SC-SOCIO", "andata_minuti": 20, "ritorno_minuti": 45}])");
    });
    const std::vector<std::string> v = problemi(largo, {Check::WindowCompanyInvalid});
    ASSERT_EQ(v.size(), 1u) << tutti(v);
    EXPECT_TRUE(contiene(v[0], "K-CTR-223 v0")) << v[0];
    const Package p = pacchetto(largo);
    EXPECT_EQ(ditta(p, "SP-000002", "2026-09-14", "15:50"), TimeVerdict::OutsideRule);   // mai oltre la regola (dalle 16:00)
    EXPECT_EQ(ditta(p, "SP-000002", "2026-09-14", "16:00"), TimeVerdict::Inside);
}

// (6) Una sospensione per luogo che comincia in un giorno in cui il centro e' chiuso (il 2027-01-06, l'ultimo della chiusura di Natale) e
// continua in giorni aperti toglie dei giorni in piu' del calendario: nessun K-CTR-227. Sabotaggio: l'avviso dato guardando solo il primo
// giorno della sospensione.
TEST(Finestre, LaSospensionePerLuogoDaUnGiornoChiusoAGiorniAperti) {
    Parametri s = deroga_su("SP-000001", "2027-01-06", "2027-01-08");
    s.scheda.clear();
    s.luogo = "L-SOCIO";
    const PacchettoInMemoria m = pe::passo(fi::letto(), "sospendi-schede-persona", s, {"motivo: chiusura"}).m;
    EXPECT_TRUE(problemi(m, {Check::WindowSuspensionDouble}).empty()) << tutti(problemi(m, {Check::WindowSuspensionDouble}));
    const Package p = pacchetto(m);
    const std::optional<PersonTripDay> chiuso = viaggio(p, "SP-000001", "2027-01-06");
    ASSERT_TRUE(chiuso);
    EXPECT_EQ(chiuso->calendar, CalendarCover::Closed);
    const std::optional<PersonTripDay> aperto = viaggio(p, "SP-000001", "2027-01-07");
    ASSERT_TRUE(aperto);
    EXPECT_EQ(aperto->calendar, CalendarCover::Open);
    EXPECT_NE(aperto->suspension, nullptr);
    EXPECT_FALSE(aperto->runs());
}

// (7) Senza i dati particolari, l'elenco con --data non dice mai "senza una deroga" (ne' "coperto da una deroga"): lo stesso testo in un
// giorno fuori dalla regola senza deroga (2027-01-11, dopo la fine della deroga) e in uno coperto da una deroga (2026-09-21); in JSON
// "coperto_da_deroga" e' null e "deroga_riservata" e' vero. Sabotaggio: il giudizio della deroga scritto senza guardare i permessi.
TEST(Finestre, SenzaIParticolariMaiSenzaUnaDeroga) {
    const PacchettoInMemoria d = orario(con_deroga(fi::letto()), "SP-000001", "2027-01-11", {"lunedi: confermato"}).m;
    const PacchettoInMemoria x = orario(d, "SP-000001", "2026-09-14", {"lunedi: 09:40"}).m;
    Parametri togli = su("SP-000001", "2027-01-11");
    togli.togli = true;
    const PacchettoInMemoria m = pe::passo(x, "orario-persona", togli).m;   // le 09:40 valgono anche dopo la fine della deroga
    for (const char* giorno : {"2027-01-11", "2026-09-21"})
        for (const Visibilita v : {Visibilita{true, false}, Visibilita{false, false}}) {
            const std::string t = elenco(m, v, "SP-000001", giorno);
            EXPECT_TRUE(contiene(t, "fuori dalla regola (se una deroga lo ammette: dati particolari, --includi-dati-particolari)")) << t;
            EXPECT_FALSE(contiene(t, "senza una deroga")) << t;
            EXPECT_FALSE(contiene(t, "coperto")) << t;
            const std::string j = elenco(m, v, "SP-000001", giorno, true);
            EXPECT_TRUE(contiene(j, "\"coperto_da_deroga\": null")) << j;
            EXPECT_TRUE(contiene(j, "\"deroga_riservata\": true")) << j;
        }
    EXPECT_TRUE(contiene(elenco(m, Visibilita{true, true}, "SP-000001", "2027-01-11"), "fuori dalla regola, senza una deroga"));
    EXPECT_TRUE(contiene(elenco(m, Visibilita{true, true}, "SP-000001", "2026-09-21"), "fuori dalla regola, coperto da una deroga"));
}

// (8) Una deroga che finisce dopo la chiusura del centro ("alle" 16:45, chiusura 16:30) si rifiuta (K-ERR-070); fino alla chiusura si
// scrive. Scritta nei dati a mano, non ammette un orario dopo la chiusura (K-CTR-222 variante 1). Sabotaggio: il bordo duro guardato solo
// sull'inizio della deroga.
TEST(Finestre, LaDerogaNonVaOltreLaChiusura) {
    const PacchettoInMemoria m = fi::letto();
    const Parametri p = deroga_su("SP-000002", "2026-09-14", "2026-12-21");
    const std::vector<std::string> oltre = {"giorni: lunedi", "dalle: 15:40", "alle: 16:45", "motivo: uscita anticipata (inventato)",
                                            "autorizzata da: responsabile del centro (inventato)"};
    const std::string e = deroga_errore(m, p, oltre);
    EXPECT_TRUE(contiene(e, "K-ERR-070")) << e;
    EXPECT_TRUE(contiene(e, "esce dall'orario del centro")) << e;
    std::vector<std::string> fino = oltre;
    fino[2] = "alle: 16:30";
    const PacchettoInMemoria scritta = pe::passo(m, "deroga-persona", p, fino).m;
    const PacchettoInMemoria a_mano = fi::cambia(scritta, "schede_persona.json", [](JsonDati& d) { d.at("deroghe").at(0)["alle"] = "16:45"; });
    const Package q = pacchetto(a_mano);
    EXPECT_EQ(ditta(q, "SP-000002", "2026-09-21", "16:40"), TimeVerdict::OutsideHard);
    EXPECT_EQ(ditta(q, "SP-000002", "2026-09-21", "15:45"), TimeVerdict::Derogated);
    EXPECT_TRUE(uno_con(problemi(a_mano, {Check::WindowDerogationUseless}), "K-CTR-222 v1")) << tutti(problemi(a_mano, {Check::WindowDerogationUseless}));
}
