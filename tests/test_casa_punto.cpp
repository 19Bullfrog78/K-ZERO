// K-Zero - prove della casa e del punto della persona delle schede persona (K-033). Dati inventati: il pacchetto di prova del K-032
// (tests/finestre_prove.hpp) con le aggiunte di tests/esempi/k033-casa (il regolamento R-OBB, che vuole il documento per salire fuori casa,
// e il contratto CT-OBB) e, come tests/programma/prepara_k033.cmake, la scheda SP-000008 della persona nuova PT-000006 (CT-OBB, andata il
// lunedi'), le case, i punti e il trasloco scritti con i comandi. I comandi girano sul pacchetto in memoria (senza cassaforte). Ogni prova
// dice il sabotaggio che la fa fallire.
#include <gtest/gtest.h>

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

#include "accesso.hpp"
#include "case_persona.hpp"
#include "controlli.hpp"
#include "controlli_catalogo.hpp"
#include "finestre_prove.hpp"
#include "schede_persona.hpp"

using namespace kzero;
using namespace kzero::api;
namespace fi = kzero::prove::finestre;
namespace pe = kzero::prove::persone;

namespace {

Day g(const char* t) { return *day_from_text(t); }
bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }
Package pacchetto(const PacchettoInMemoria& m) { return pe::lettura(m).pacchetto; }

const std::string kCartella33 = KZERO_CARTELLA_PROVE "/esempi/k033-casa";

Parametri par() { return pe::par("telefonata del 12/9 (prova)", "2026-09-12"); }
Parametri per(const char* persona, const char* dal, const char* al = nullptr) {
    Parametri p = par();
    p.persona = persona;
    p.dal = day_from_text(dal);
    if (al) p.al = day_from_text(al);
    return p;
}
PacchettoInMemoria passo(const PacchettoInMemoria& m, const char* comando, const Parametri& p, const std::vector<std::string>& righe) {
    return pe::passo(m, comando, p, righe).m;
}
std::string errore(const PacchettoInMemoria& m, const char* comando, const Parametri& p, const std::vector<std::string>& righe) {
    return pe::errore([&] { pe::passo(m, comando, p, righe); });
}

// Il regolamento R-OBB e il contratto CT-OBB in coda, la scheda SP-000008 della persona nuova PT-000006 (CT-OBB, andata il lunedi').
PacchettoInMemoria base() {
    const JsonDati a = JsonDati::parse(kzero::prove::elenco_a_mano::leggi_testo(kCartella33 + "/aggiunte.json"));
    PacchettoInMemoria m = fi::cambia(fi::letto(), "regolamenti.json", [&](JsonDati& d) {
        for (const JsonDati& x : a.at("regolamenti")) d.at("regolamenti").push_back(x);
    });
    m = fi::cambia(m, "contratti.json", [&](JsonDati& d) {
        for (const JsonDati& x : a.at("contratti")) d.at("contratti").push_back(x);
    });
    Parametri p = par();
    p.contratto = "CT-OBB";
    return passo(m, "nuova-scheda-persona", p,
                 {"nome: Verdi, Anna", "dal: 2026-09-14", "al: 2027-06-30", "partenza: casa", "via: Via delle Rose 4", "citta: Montebrino",
                  "arrivo: L-SOCIO", "lunedi: 09:00"});
}
const std::vector<std::string> kCasa1 = {"casa: CASA-0001", "via: Via dei Castagni", "civico: 7", "frazione: Borgo di sopra",
                                         "comune: Pradello", "cap: 38099", "coordinate: 46.4102, 11.0598"};
const std::vector<std::string> kCasa4 = {"casa: CASA-0004", "via: Via dei Mulini", "civico: 2", "comune: Valfonda",
                                         "coordinate: 46.3990, 11.0488"};
// Le case: PT-000001 CASA-0001 completa, PT-000002 CASA-0003 (civico 5, il file dice 3), PT-000004 "nessuna", PT-000006 CASA-0002 senza
// civico ne' coordinate; PT-000003 e PT-000005 senza casa.
PacchettoInMemoria con_case(const PacchettoInMemoria& b) {
    PacchettoInMemoria m = passo(b, "casa-persona", per("PT-000001", "2026-09-14"), kCasa1);
    m = passo(m, "casa-persona", per("PT-000006", "2026-09-14"), {"casa: CASA-0002", "via: Via delle Rose", "comune: Montebrino"});
    m = passo(m, "casa-persona", per("PT-000002", "2026-09-14"),
              {"casa: CASA-0003", "via: Via del Lago", "civico: 5", "comune: Lagobello", "coordinate: 46.3851, 11.0717"});
    return passo(m, "casa-persona", per("PT-000004", "2026-09-14"), {"casa: nessuna"});
}
const std::vector<std::string> kNonni = {"verso: ritorno", "luogo: PP-05", "nome: casa dei nonni", "via: Via dei Tigli", "civico: 12",
                                         "comune: Pradello", "giorni: mercoledi",
                                         "documento: modulo firmato dai genitori il 10/9, la nonna lo riceve (inventato)",
                                         "autorizzata da: la madre (inventato)"};
const std::vector<std::string> kAutonomia = {"verso: ritorno", "luogo: F-PRADELLO", "giorni: venerdi",
                                             "documento: modulo di autonomia firmato il 10/9 (inventato)", "autorizzata da: il padre (inventato)",
                                             "consegna: nessuno"};
// I punti di PT-000001: PU-000001 andata il lunedi' a F-PRADELLO senza documento, PU-000002 ritorno il mercoledi' dai nonni, PU-000003
// ritorno il venerdi' a F-PRADELLO in autonomia (con l'eccezione legata).
PacchettoInMemoria con_punti(const PacchettoInMemoria& c) {
    PacchettoInMemoria m = passo(c, "punto-persona", per("PT-000001", "2026-09-14", "2027-06-30"),
                                 {"verso: andata", "luogo: F-PRADELLO", "giorni: lunedi"});
    m = passo(m, "punto-persona", per("PT-000001", "2026-09-14", "2027-06-30"), kNonni);
    return passo(m, "punto-persona", per("PT-000001", "2026-09-14", "2027-06-30"), kAutonomia);
}
const std::vector<std::string> kACasa = {"verso: ritorno", "luogo: casa", "giorni: lunedi", "documento: modulo firmato il 10/9 (inventato)",
                                         "autorizzata da: la madre (inventato)"};
// L'eccezione "a casa" del lunedi' (ritorno) di PT-000001 e il trasloco a CASA-0004 dal 2027-01-11.
PacchettoInMemoria con_trasloco(const PacchettoInMemoria& c) {
    PacchettoInMemoria m = passo(c, "consegna-persona", per("PT-000001", "2026-09-14", "2027-06-30"), kACasa);
    return passo(m, "casa-persona", per("PT-000001", "2027-01-11"), kCasa4);
}

const PersonCard& scheda(const Package& p, const char* codice) {
    for (const PersonCard& c : p.person_cards)
        if (c.code == codice) return c;
    throw std::logic_error(std::string("scheda persona che non c'e': ") + codice);
}
HomeOfDay casa(const Package& p, const char* persona, const char* giorno) { return person_home_on(p, persona, g(giorno)); }
std::string punto(const Package& p, const char* persona, Direction verso, const char* giorno) {
    const PointOfDay x = person_point_on(p, persona, verso, g(giorno));
    return x.undecided ? "da decidere" : x.point ? x.point->code : "";
}
// L'eccezione alla consegna che vale per il viaggio della scheda quel giorno (vuoto: la consegna a un responsabile).
std::string consegna(const Package& p, const char* codice, const char* giorno) {
    const PersonCard& c = scheda(p, codice);
    const PersonCardVersion* v = person_version_on(c, g(giorno));
    if (!v) throw std::logic_error("nessuna versione quel giorno");
    const DeliveryException* e = person_delivery_on(p, c.person, *v, g(giorno));
    if (!e) return "";
    return e->home ? "casa" : e->place;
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
// L'elenco kzero schede-persona sul pacchetto in memoria, con quella visibilita'.
std::string elenco(const PacchettoInMemoria& m, Visibilita v, const char* persona, const char* data = nullptr, bool json = false) {
    Parametri p = pe::par("", "2026-09-12");
    p.argomenti = {"(in memoria)"};
    p.persona = persona;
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

// --- La casa del giorno ------------------------------------------------------------------------------------------------------------

// Sabotaggi: un trasloco che cambia i giorni prima del suo dal; la casa di un'altra persona.
TEST(CasaPunto, casa_del_giorno_e_trasloco) {
    const PacchettoInMemoria c = con_case(base());
    const PacchettoInMemoria t = passo(c, "casa-persona", per("PT-000001", "2027-01-11"), kCasa4);
    const Package p = pacchetto(t);
    EXPECT_EQ(casa(p, "PT-000001", "2026-09-13").state, HomeState::Missing);
    EXPECT_EQ(casa(p, "PT-000001", "2026-09-14").home, "CASA-0001");
    EXPECT_EQ(casa(p, "PT-000001", "2027-01-10").home, "CASA-0001");   // i giorni prima del trasloco non cambiano
    EXPECT_EQ(casa(p, "PT-000001", "2027-01-11").home, "CASA-0004");
    EXPECT_EQ(casa(p, "PT-000002", "2027-01-11").home, "CASA-0003");   // ogni persona la sua casa
    EXPECT_EQ(casa(p, "PT-000004", "2026-10-01").state, HomeState::None);
    EXPECT_EQ(casa(p, "PT-000003", "2026-10-01").state, HomeState::Missing);
    // Il lato della casa del viaggio: l'andata parte da casa, il ritorno arriva a casa.
    const PersonCard& andata = scheda(p, "SP-000001");
    const PersonStop s = person_stop_on(p, andata.person, *person_version_on(andata, g("2027-01-08")), true, g("2027-01-08"));
    EXPECT_EQ(s.kind, PersonStopKind::Home);
    EXPECT_EQ(s.place, "CASA-0001");
    const PersonStop s2 = person_stop_on(p, andata.person, *person_version_on(andata, g("2027-01-11")), true, g("2027-01-11"));
    EXPECT_EQ(s2.place, "CASA-0004");
    // Una voce con un dal prima sostituisce quelle dopo (marcate "sostituite"): i giorni prima del suo dal restano.
    const Package q = pacchetto(passo(t, "casa-persona", per("PT-000001", "2026-12-01"), {"casa: CASA-0003"}));
    EXPECT_EQ(casa(q, "PT-000001", "2026-11-30").home, "CASA-0001");
    EXPECT_EQ(casa(q, "PT-000001", "2027-02-01").home, "CASA-0003");
    int sostituite = 0;
    for (const PersonHome& e : q.person_homes) sostituite += e.person == "PT-000001" && e.replaced.has_value();
    EXPECT_EQ(sostituite, 1);
}

// Sabotaggio: niente cambia accettato; un codice che rivela il nome o l'indirizzo; un codice gia' usato.
TEST(CasaPunto, casa_rifiutata) {
    const PacchettoInMemoria b = base();
    const PacchettoInMemoria c = con_case(b);
    EXPECT_TRUE(contiene(errore(c, "casa-persona", per("PT-000001", "2026-10-01"), {"casa: CASA-0001"}), "K-ERR-072")) << "niente cambia";
    EXPECT_TRUE(contiene(errore(b, "casa-persona", per("PT-000001", "2026-09-14"), {"casa: CASA-NERI", "via: Via dei Castagni"}), "K-ERR-072"));
    EXPECT_TRUE(contiene(errore(b, "casa-persona", per("PT-000001", "2026-09-14"), {"casa: CASTAGNI-7", "via: Via dei Castagni"}), "K-ERR-072"));
    EXPECT_TRUE(contiene(errore(b, "casa-persona", per("PT-000001", "2026-09-14"), {"casa: L-SOCIO"}), "K-ERR-072")) << "un luogo pubblico";
    EXPECT_TRUE(contiene(errore(c, "casa-persona", per("PT-000003", "2026-09-14"), {"casa: CASA-0001", "via: Via Nuova"}), "K-ERR-072"))
        << "un codice che c'e' gia' con le righe dell'indirizzo";
    EXPECT_TRUE(contiene(errore(b, "casa-persona", per("PT-000001", "2026-09-14"), {"casa: nessuna", "via: Via dei Castagni"}), "K-ERR-072"));
    EXPECT_TRUE(contiene(errore(b, "casa-persona", per("PT-000001", "2026-09-14"), {"casa: CASA-0009", "civico: 3"}), "K-ERR-072"))
        << "il civico senza la via";
    // Il codice nuovo non rivela parole del nome o dell'indirizzo (tre lettere almeno).
    EXPECT_EQ(code_reveals("CASA-NERI", "Neri, Paolo", {"Via dei Castagni"}), CodeReveals::Name);
    EXPECT_EQ(code_reveals("CASTAGNI7", "Neri, Paolo", {"Via dei Castagni"}), CodeReveals::Address);
    EXPECT_EQ(code_reveals("CASA-0001", "Neri, Paolo", {"Via dei Castagni", "7"}), CodeReveals::No);
}

// La correzione dell'indirizzo: cambia solo i campi scritti; il vecchio testo insieme ai campi e' rifiutato (togliere la riga
// "indirizzo:"). Sabotaggio: una correzione che non registra i campi cambiati.
TEST(CasaPunto, correzione_dell_indirizzo) {
    const PacchettoInMemoria c = con_case(base());
    Parametri p = par();
    p.casa = "CASA-0002";
    const PacchettoInMemoria m = passo(c, "indirizzo-casa", p, {"civico: 4", "coordinate: 46.3702, 11.0911"});
    const Package q = pacchetto(m);
    ASSERT_FALSE(q.addresses_written.empty());
    EXPECT_EQ(q.addresses_written.back().home, "CASA-0002");
    EXPECT_EQ(q.addresses_written.back().fields, (std::vector<std::string>{"civico", "coordinate"}));
    EXPECT_FALSE(uno_con(problemi(m, {Check::HomeToComplete}), "CASA-0002"));
    EXPECT_TRUE(uno_con(problemi(c, {Check::HomeToComplete}), "CASA-0002"));
    const std::string e = errore(c, "indirizzo-casa", p, {"indirizzo: Via delle Rose 4", "civico: 4"});
    EXPECT_TRUE(contiene(e, "K-ERR-072")) << e;
    EXPECT_TRUE(contiene(e, "indirizzo:")) << e;
    EXPECT_TRUE(contiene(errore(m, "indirizzo-casa", p, {"civico: 4"}), "K-ERR-072")) << "nessun campo cambiato";
}

// --- La lettura del file e l'indirizzo diverso ---------------------------------------------------------------------------------------

// Sabotaggi: una lettura del file che cambia la casa; "indirizzo diverso" mai dato; il "visto" che vale per un'altra versione.
TEST(CasaPunto, lettura_con_un_indirizzo_diverso) {
    const PacchettoInMemoria c = con_case(base());
    const pe::Passo l = pe::leggi(c, fi::file_k032(), "2026-09-20");
    const Package prima = pacchetto(c), dopo = pacchetto(l.m);
    ASSERT_EQ(prima.person_homes.size(), dopo.person_homes.size());
    for (std::size_t i = 0; i < prima.person_homes.size(); ++i) EXPECT_EQ(prima.person_homes[i].home, dopo.person_homes[i].home);
    const std::vector<std::string> d = problemi(l.m, {Check::HomeAddressDiffers});
    ASSERT_EQ(d.size(), 1u) << tutti(d);
    EXPECT_TRUE(contiene(d.front(), "Scheda persona SP-000003, versione 1")) << d.front();
    EXPECT_TRUE(contiene(d.front(), "CASA-0003")) << d.front();
    // La via del file con il civico ("Via dei Castagni 7") e' quella della casa CASA-0001: nessun avviso.
    EXPECT_FALSE(uno_con(d, "SP-000001"));
    // Il "visto" per quella versione spegne l'avviso.
    Parametri v = par();
    v.scheda = "SP-000003";
    const PacchettoInMemoria visto = passo(l.m, "indirizzo-visto", v, {});
    EXPECT_TRUE(problemi(visto, {Check::HomeAddressDiffers}).empty());
    EXPECT_TRUE(contiene(errore(visto, "indirizzo-visto", v, {}), "K-ERR-072")) << "gia' visto";
    // Una versione nuova della scheda (cambiata a mano) torna a dare l'avviso: il "visto" e' per la versione.
    Parametri n = par();
    n.scheda = "SP-000003";
    n.dal = day_from_text("2026-11-04");
    const PacchettoInMemoria nuova = passo(visto, "cambia-scheda-persona", n, {"mercoledi: 08:50"});
    EXPECT_TRUE(uno_con(problemi(nuova, {Check::HomeAddressDiffers}), "SP-000003, versione 2"));
}

// --- Il punto fuori casa -------------------------------------------------------------------------------------------------------------

// Sabotaggio: un punto che vale fuori dal suo periodo, dai suoi giorni o dal suo verso.
TEST(CasaPunto, punto_nel_suo_periodo_giorni_e_verso) {
    const Package p = pacchetto(con_punti(con_case(base())));
    EXPECT_EQ(punto(p, "PT-000001", Direction::Outbound, "2026-09-14"), "PU-000001");   // lunedi'
    EXPECT_EQ(punto(p, "PT-000001", Direction::Outbound, "2026-09-15"), "");           // martedi'
    EXPECT_EQ(punto(p, "PT-000001", Direction::Return, "2026-09-14"), "");             // lunedi', ritorno
    EXPECT_EQ(punto(p, "PT-000001", Direction::Outbound, "2026-09-07"), "");           // prima del dal
    EXPECT_EQ(punto(p, "PT-000001", Direction::Outbound, "2027-07-05"), "");           // dopo l'al
    EXPECT_EQ(punto(p, "PT-000001", Direction::Return, "2026-09-16"), "PU-000002");    // mercoledi'
    EXPECT_EQ(punto(p, "PT-000001", Direction::Return, "2026-09-18"), "PU-000003");    // venerdi'
    EXPECT_EQ(punto(p, "PT-000002", Direction::Outbound, "2026-09-16"), "");           // un'altra persona
    // Dove la persona scende: il punto del giorno, poi la casa.
    const PersonCard& r = scheda(p, "SP-000002");
    const PersonStop mer = person_stop_on(p, r.person, *person_version_on(r, g("2026-09-16")), false, g("2026-09-16"));
    EXPECT_EQ(mer.kind, PersonStopKind::Point);
    EXPECT_EQ(mer.place, "PP-05");
    const PersonStop gio = person_stop_on(p, r.person, *person_version_on(r, g("2026-09-17")), false, g("2026-09-17"));
    EXPECT_EQ(gio.kind, PersonStopKind::Home);
    EXPECT_EQ(gio.place, "CASA-0001");
}

// Sabotaggi: una discesa fuori casa accettata senza documento; "obbligatorio" accettato senza documento; "manca l'ok" non dato con
// "consigliato"; la regola presa dal regolamento di un altro contratto.
TEST(CasaPunto, documento_della_famiglia) {
    const PacchettoInMemoria c = con_case(base());
    const Parametri p1 = per("PT-000001", "2026-09-14", "2027-06-30");
    // Scendere fuori casa vuole sempre il documento.
    EXPECT_TRUE(contiene(errore(c, "punto-persona", p1, {"verso: ritorno", "luogo: F-PRADELLO", "giorni: martedi"}), "K-ERR-073"));
    // R-TN "consigliato": il punto si scrive, con l'avviso K-CTR-233; con il documento, nessun avviso.
    const PacchettoInMemoria senza = passo(c, "punto-persona", p1, {"verso: andata", "luogo: F-PRADELLO", "giorni: lunedi"});
    EXPECT_TRUE(uno_con(problemi(senza, {Check::BoardingDocumentMissing}), "PU-000001"));
    Parametri completa = par();
    completa.punto = "PU-000001";
    const PacchettoInMemoria con = passo(senza, "punto-persona", completa,
                                         {"documento: modulo firmato il 10/9 (inventato)", "autorizzata da: la madre (inventato)"});
    EXPECT_TRUE(problemi(con, {Check::BoardingDocumentMissing, Check::BoardingDocumentRequired}).empty());
    // La regola e' quella del contratto della scheda: R-TN per PT-000001, anche se nel pacchetto c'e' R-OBB.
    const Package q = pacchetto(senza);
    const PointUse u = person_point_use(q, Index(q), q.person_points.front());
    ASSERT_TRUE(u.rule.has_value());
    EXPECT_EQ(*u.rule, BoardingDocument::Advised);
    // R-OBB "obbligatorio" (contratto CT-OBB della scheda SP-000008): rifiutato senza documento, il messaggio dice regolamento e scheda.
    const Parametri p6 = per("PT-000006", "2026-09-14", "2027-06-30");
    const std::string e = errore(c, "punto-persona", p6, {"verso: andata", "luogo: F-MONTEBRINO", "giorni: lunedi"});
    EXPECT_TRUE(contiene(e, "K-ERR-073")) << e;
    EXPECT_TRUE(contiene(e, "R-OBB")) << e;
    EXPECT_TRUE(contiene(e, "art. 9")) << e;
    EXPECT_TRUE(contiene(e, "SP-000008")) << e;
    const PacchettoInMemoria obb = passo(c, "punto-persona", p6,
                                         {"verso: andata", "luogo: F-MONTEBRINO", "giorni: lunedi",
                                          "documento: modulo della Comunita' (inventato)", "autorizzata da: il padre (inventato)"});
    EXPECT_TRUE(problemi(obb, {Check::BoardingDocumentRequired}).empty());
    // Il regolamento cambiato dopo: K-CTR-234 sul punto senza documento.
    const PacchettoInMemoria dopo = fi::cambia(senza, "contratti.json", [](JsonDati& d) {
        for (JsonDati& x : d.at("contratti"))
            if (x.at("codice") == "CT-PERSONE") x["regolamento"] = "R-OBB";
    });
    EXPECT_TRUE(uno_con(problemi(dopo, {Check::BoardingDocumentRequired}), "il regolamento R-OBB del contratto CT-PERSONE"));
    // "consegna: nessuno" all'andata: rifiutato.
    EXPECT_TRUE(contiene(errore(c, "punto-persona", p1,
                                {"verso: andata", "luogo: F-PRADELLO", "giorni: martedi", "documento: modulo (inventato)",
                                 "autorizzata da: la madre (inventato)", "consegna: nessuno"}),
                         "K-ERR-073"));
}

// Sabotaggio: la regola meno severa scelta tra due schede con contratti diversi.
TEST(CasaPunto, vince_la_regola_piu_severa) {
    PacchettoInMemoria c = con_case(base());
    Parametri n = par();
    n.contratto = "CT-PERSONE";
    n.persona = "PT-000006";
    c = passo(c, "nuova-scheda-persona", n,
              {"dal: 2026-09-14", "al: 2027-06-30", "partenza: casa", "via: Via delle Rose 4", "citta: Montebrino", "arrivo: L-SOCIO",
               "martedi: 09:00"});
    // Un punto per tutti i giorni: passano viaggi di tutte e due le schede (R-TN consigliato e R-OBB obbligatorio).
    const Parametri p6 = per("PT-000006", "2026-09-14", "2027-06-30");
    const std::string e = errore(c, "punto-persona", p6, {"verso: andata", "luogo: F-MONTEBRINO", "giorni: tutti"});
    EXPECT_TRUE(contiene(e, "K-ERR-073")) << e;
    EXPECT_TRUE(contiene(e, "R-OBB")) << e;
    // Solo il martedi' (la scheda del CT-PERSONE): consigliato, il punto si scrive.
    const PacchettoInMemoria m = passo(c, "punto-persona", p6, {"verso: andata", "luogo: F-MONTEBRINO", "giorni: martedi"});
    const Package q = pacchetto(m);
    const PointUse u = person_point_use(q, Index(q), q.person_points.back());
    ASSERT_TRUE(u.rule.has_value());
    EXPECT_EQ(*u.rule, BoardingDocument::Advised);
}

// Il regolamento del contratto senza la regola: K-CTR-235 e il punto non e' rifiutato.
TEST(CasaPunto, regola_della_salita_mancante) {
    PacchettoInMemoria c = fi::cambia(con_case(base()), "regolamenti.json", [](JsonDati& d) {
        for (JsonDati& r : d.at("regolamenti"))
            if (r.at("codice") == "R-OBB") r.at("parametri").erase("salita_fuori_casa");
    });
    const PacchettoInMemoria m = passo(c, "punto-persona", per("PT-000006", "2026-09-14", "2027-06-30"),
                                       {"verso: andata", "luogo: F-MONTEBRINO", "giorni: lunedi"});
    const std::vector<std::string> v = problemi(m, {Check::BoardingRuleMissing, Check::BoardingDocumentMissing});
    EXPECT_TRUE(uno_con(v, "K-CTR-235 v0: Il punto PU-000001 (andata): il contratto CT-OBB della scheda SP-000008")) << tutti(v);
    EXPECT_TRUE(uno_con(v, "K-CTR-233")) << tutti(v);
}

// --- La consegna -----------------------------------------------------------------------------------------------------------------

// Sabotaggi: l'autonomia senza un'eccezione valida (fuori dai suoi giorni); un'eccezione che vale in un altro luogo.
TEST(CasaPunto, consegna_nel_punto_e_autonomia) {
    const PacchettoInMemoria m = con_punti(con_case(base()));
    const Package p = pacchetto(m);
    EXPECT_EQ(consegna(p, "SP-000002", "2026-09-18"), "F-PRADELLO");   // venerdi': autonomia alla fermata
    EXPECT_EQ(consegna(p, "SP-000002", "2026-09-16"), "");             // mercoledi': dai nonni, a un responsabile
    EXPECT_EQ(consegna(p, "SP-000002", "2026-09-17"), "");             // giovedi': a casa, a un responsabile
    // L'eccezione legata al punto: stesso luogo, giorni e periodo.
    ASSERT_EQ(p.deliveries.size(), 1u);
    EXPECT_EQ(p.deliveries.front().point, "PU-000003");
    // Un punto in piu' il martedi' alla stessa fermata del venerdi', senza autonomia: l'eccezione del venerdi' non vale il martedi' (i suoi
    // giorni), anche se la persona scende nel suo luogo.
    const PacchettoInMemoria martedi = passo(m, "punto-persona", per("PT-000001", "2026-09-14", "2027-06-30"),
                                             {"verso: ritorno", "luogo: F-PRADELLO", "giorni: martedi", "documento: modulo (inventato)",
                                              "autorizzata da: la madre (inventato)"});
    EXPECT_EQ(consegna(pacchetto(martedi), "SP-000002", "2026-09-15"), "");             // martedi': al punto, a un responsabile
    EXPECT_EQ(consegna(pacchetto(martedi), "SP-000002", "2026-09-18"), "F-PRADELLO");   // venerdi': l'autonomia
    // Un'eccezione in un luogo dove la persona non scende (il martedi' scende in F-PRADELLO): non vale, avviso K-CTR-236 (0).
    const PacchettoInMemoria altrove = passo(martedi, "consegna-persona", per("PT-000001", "2026-09-14", "2027-06-30"),
                                             {"verso: ritorno", "luogo: F-MONTEBRINO", "giorni: martedi", "documento: modulo (inventato)",
                                              "autorizzata da: la madre (inventato)"});
    EXPECT_EQ(consegna(pacchetto(altrove), "SP-000002", "2026-09-15"), "");
    EXPECT_TRUE(uno_con(problemi(altrove, {Check::DeliveryNeverValid}), "K-CTR-236 v0"));
    // Il punto con l'eccezione legata non si toglie prima di lei.
    Parametri t = par();
    t.punto = "PU-000003";
    t.togli = true;
    EXPECT_TRUE(contiene(errore(m, "punto-persona", t, {}), "K-ERR-073"));
}

// Sabotaggi (scelta dell'arbitro): l'eccezione "a casa" che continua dopo un trasloco; che torna a valere quando torna la casa di prima.
TEST(CasaPunto, a_casa_finisce_con_il_trasloco) {
    const PacchettoInMemoria t = con_trasloco(con_case(base()));
    const Package p = pacchetto(t);
    EXPECT_EQ(consegna(p, "SP-000002", "2027-01-04"), "casa");   // lunedi' prima del trasloco
    EXPECT_EQ(consegna(p, "SP-000002", "2027-01-11"), "");       // lunedi' dopo
    EXPECT_EQ(consegna(p, "SP-000002", "2027-03-01"), "");
    const std::vector<std::string> v = problemi(t, {Check::DeliveryNeverValid});
    EXPECT_TRUE(uno_con(v, "K-CTR-236 v1: L'eccezione alla consegna \"a casa\" della persona PT-000001 e' finita il 2027-01-11")) << tutti(v);
    // La casa di prima torna dal 2027-02-01: l'eccezione resta finita.
    const Package q = pacchetto(passo(t, "casa-persona", per("PT-000001", "2027-02-01"), {"casa: CASA-0001"}));
    EXPECT_EQ(consegna(q, "SP-000002", "2027-02-01"), "");
    EXPECT_EQ(consegna(q, "SP-000002", "2027-01-04"), "casa");
    // "nessuna" o una casa da decidere finiscono l'eccezione allo stesso modo.
    const Package r = pacchetto(passo(con_trasloco(con_case(base())), "casa-persona", per("PT-000001", "2026-12-01"), {"casa: nessuna"}));
    EXPECT_EQ(consegna(r, "SP-000002", "2026-11-30"), "casa");
    EXPECT_EQ(consegna(r, "SP-000002", "2026-12-07"), "");
    // Prima della prima casa l'eccezione vale come prima del K-033.
    const PacchettoInMemoria senza_casa = passo(base(), "consegna-persona", per("PT-000001", "2026-09-14", "2027-06-30"), kACasa);
    const Package s = pacchetto(passo(senza_casa, "casa-persona", per("PT-000001", "2026-10-05"), kCasa1));
    EXPECT_EQ(consegna(s, "SP-000002", "2026-09-28"), "casa");
    EXPECT_EQ(consegna(s, "SP-000002", "2026-10-05"), "casa");   // la prima casa: l'eccezione vale per lei
}

// --- Accorciare ---------------------------------------------------------------------------------------------------------------------

// Sabotaggi: un accorciamento che cambia i giorni prima della data; un accorciamento che allunga; prima del dal accettato.
TEST(CasaPunto, accorciare_punto_ed_eccezione) {
    const PacchettoInMemoria m = con_punti(con_case(base()));
    Parametri a = par();
    a.punto = "PU-000003";
    a.fino_al = day_from_text("2026-11-30");
    const PacchettoInMemoria corto = passo(m, "punto-persona", a, {});
    const Package p = pacchetto(corto);
    EXPECT_EQ(punto(p, "PT-000001", Direction::Return, "2026-11-27"), "PU-000003");   // venerdi' prima della data
    EXPECT_EQ(punto(p, "PT-000001", Direction::Return, "2026-12-04"), "");            // dopo: a casa
    EXPECT_EQ(consegna(p, "SP-000002", "2026-11-27"), "F-PRADELLO");
    EXPECT_EQ(consegna(p, "SP-000002", "2026-12-04"), "");                            // l'eccezione legata accorciata con lui
    ASSERT_EQ(p.deliveries.size(), 1u);
    EXPECT_EQ(p.deliveries.front().range.to, g("2026-11-30"));
    ASSERT_EQ(p.deliveries.front().shortened.size(), 1u);
    EXPECT_EQ(p.deliveries.front().shortened.front().previous_to, g("2027-06-30"));
    EXPECT_TRUE(problemi(corto, {Check::PersonDeliveryEnding}).empty()) << "la revoca e' una fine voluta";
    Parametri prima = a;
    prima.fino_al = day_from_text("2026-09-13");
    EXPECT_TRUE(contiene(errore(m, "punto-persona", prima, {}), "K-ERR-073"));
    prima.punto = "PU-000001";   // senza un'eccezione legata: il rifiuto e' proprio quello della data prima del dal
    const std::string e1 = errore(m, "punto-persona", prima, {});
    EXPECT_TRUE(contiene(e1, "prima del primo giorno del punto")) << e1;
    Parametri dopo = a;
    dopo.fino_al = day_from_text("2027-07-30");
    EXPECT_TRUE(contiene(errore(m, "punto-persona", dopo, {}), "K-ERR-073"));
    // La revoca dell'autonomia: l'eccezione accorciata, il punto resta (dopo la data si scende al punto, a un responsabile).
    Parametri r = per("PT-000001", "2026-09-14");
    r.fino_al = day_from_text("2026-11-30");
    const Package q = pacchetto(passo(m, "consegna-persona", r, {"verso: ritorno", "luogo: F-PRADELLO"}));
    EXPECT_EQ(punto(q, "PT-000001", Direction::Return, "2026-12-04"), "PU-000003");
    EXPECT_EQ(consegna(q, "SP-000002", "2026-11-27"), "F-PRADELLO");
    EXPECT_EQ(consegna(q, "SP-000002", "2026-12-04"), "");
    Parametri r2 = r;
    r2.fino_al = day_from_text("2026-09-10");
    EXPECT_TRUE(contiene(errore(m, "consegna-persona", r2, {"verso: ritorno", "luogo: F-PRADELLO"}), "K-ERR-069"));
    Parametri r3 = r;
    r3.fino_al = day_from_text("2027-06-30");
    EXPECT_TRUE(contiene(errore(m, "consegna-persona", r3, {"verso: ritorno", "luogo: F-PRADELLO"}), "K-ERR-069"));
}

// --- Le persone unite ------------------------------------------------------------------------------------------------------------

// Sabotaggio: una casa o un punto persi dopo un'unione; una casa scelta dal programma tra due diverse.
TEST(CasaPunto, persone_unite) {
    const PacchettoInMemoria m = con_punti(con_case(base()));
    Parametri u = par();
    u.persona = "PT-000002";
    u.come = "PT-000001";
    const PacchettoInMemoria unite = passo(m, "stessa-persona", u, {});
    const Package p = pacchetto(unite);
    // Case diverse nello stesso giorno: da decidere, avviso K-CTR-237.
    EXPECT_EQ(casa(p, "PT-000001", "2026-10-01").state, HomeState::Undecided);
    EXPECT_TRUE(uno_con(problemi(unite, {Check::PersonUnionConflict}), "K-CTR-237 v0: La persona PT-000001"));
    // I punti restano, anche per le schede della persona unita (PT-000002 ora e' PT-000001).
    EXPECT_EQ(punto(p, "PT-000001", Direction::Return, "2026-09-16"), "PU-000002");
    EXPECT_EQ(punto(p, "PT-000002", Direction::Return, "2026-09-16"), "PU-000002");
    EXPECT_EQ(punto(p, "PT-000002", Direction::Outbound, "2026-09-14"), "PU-000001");
    // Una voce sulla persona che resta, "anche per" quella unita: la casa torna una.
    const Package q = pacchetto(passo(unite, "casa-persona", per("PT-000001", "2026-10-05"), {"casa: CASA-0001"}));
    EXPECT_EQ(casa(q, "PT-000001", "2026-10-05").home, "CASA-0001");
    EXPECT_EQ(casa(q, "PT-000001", "2026-10-01").state, HomeState::Undecided);   // i giorni prima non cambiano
    // Unite con la stessa casa: nessun conflitto, la casa resta.
    const PacchettoInMemoria stessa = passo(m, "casa-persona", per("PT-000002", "2026-09-14"), {"casa: CASA-0001"});
    const Package s = pacchetto(passo(stessa, "stessa-persona", u, {}));
    EXPECT_EQ(casa(s, "PT-000001", "2026-10-01").home, "CASA-0001");
}

// --- Chi vede l'indirizzo e il documento ----------------------------------------------------------------------------------------------

// Sabotaggio: l'indirizzo della casa visibile con i soli dati personali (e' un dato legato); il documento visibile senza i particolari.
TEST(CasaPunto, chi_vede_indirizzo_e_documento) {
    const PacchettoInMemoria m = con_punti(con_case(base()));
    const std::string tutto = elenco(m, Visibilita{true, true}, "PT-000001", "2026-09-16");
    EXPECT_TRUE(contiene(tutto, "Via dei Castagni")) << tutto;
    EXPECT_TRUE(contiene(tutto, "la nonna lo riceve")) << tutto;
    for (const Visibilita v : {Visibilita{false, false}, Visibilita{true, false}, Visibilita{false, true}}) {
        const std::string t = elenco(m, v, "PT-000001", "2026-09-16");
        EXPECT_FALSE(contiene(t, "Castagni")) << t;
        EXPECT_FALSE(contiene(t, "Tigli")) << t;
        EXPECT_FALSE(contiene(t, "Borgo di sopra")) << t;
        EXPECT_FALSE(contiene(t, "la madre")) << t;
        const std::string j = elenco(m, v, "PT-000001", "2026-09-16", true);
        EXPECT_FALSE(contiene(j, "Castagni")) << j;
        EXPECT_FALSE(contiene(j, "la madre")) << j;
        if (!v.particolari) {
            EXPECT_FALSE(contiene(t, "la nonna lo riceve")) << t;
            EXPECT_FALSE(contiene(j, "la nonna lo riceve")) << j;
        }
    }
}
