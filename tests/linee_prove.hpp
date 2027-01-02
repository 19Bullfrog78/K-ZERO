#pragma once
// K-Zero - strumenti delle prove delle linee (K-045): il pacchetto dimostrativo in memoria con un registro delle linee costruito nella prova.
// Dati inventati: B = F-STAZIONE, C = F-PRADELLO, A = F-LAGOBELLO; il contratto CT-LIN (ALFA) vale dal 2026-09-01 al 2027-08-31, come il
// periodo del pacchetto; CAL-FERIALI (lunedi - sabato senza le feste) finisce con il pacchetto.
#include <algorithm>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

#include "chiusura.hpp"
#include "controlli_catalogo.hpp"
#include "controllo.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "formato_dati.hpp"
#include "linee.hpp"
#include "linee_scrittura.hpp"
#include "pacchetto_demo.hpp"
#include "problemi_mostrati.hpp"

namespace kzero::prove::linee {

using kzero::api::JsonDati;
using kzero::api::Lettura;
using kzero::api::PacchettoInMemoria;
namespace scrittura = kzero::api::linee;

inline PacchettoInMemoria pacchetto_demo() {
    const Lettura l = kzero::api::leggi_pacchetto(kzero::api::PacchettoIncorporato("esempi/demo"));
    PacchettoInMemoria m;
    for (const auto& [f, d] : l.documenti) m.file[f] = kzero::api::chiusura::testo_file(d);
    return m;
}
inline Lettura lettura(const PacchettoInMemoria& m) {
    Lettura l = kzero::api::leggi_pacchetto(m);
    if (!l.forma_valida()) {
        std::string t;
        const kzero::api::Presentatore pr(nullptr, &l.versioni, {true, true});
        for (const Problem& p : l.problemi) t += p.where.file + " " + p.where.pointer + ": " + pr.messaggio(p) + "\n";
        throw std::logic_error("pacchetto di prova con errori di forma:\n" + t);
    }
    return l;
}
inline PacchettoInMemoria da_lettura(const Lettura& l) {
    PacchettoInMemoria m;
    for (const auto& [f, d] : l.documenti) m.file[f] = kzero::api::chiusura::testo_file(d);
    return m;
}
inline JsonDati documento(const PacchettoInMemoria& m, const std::string& file) { return JsonDati::parse(m.file.at(file)); }
inline void cambia(PacchettoInMemoria& m, const std::string& file, const std::function<void(JsonDati&)>& f) {
    JsonDati d = documento(m, file);
    f(d);
    m.file[file] = d.dump(2);
}
inline JsonDati& per_codice_json(JsonDati& elenco, const std::string& codice) {
    for (JsonDati& x : elenco)
        if (x.at("codice") == codice) return x;
    throw std::logic_error("codice non trovato: " + codice);
}

inline LineMark segno() { return LineMark{ManualMark{"mail di prova", giorno("2026-09-01")}, "TITOLARE"}; }
inline Weekdays giorni(std::initializer_list<Weekday> v) {
    Weekdays w;
    for (Weekday d : v) w.add(d);
    return w;
}
inline Weekdays lun_ven() { return giorni({Weekday::Monday, Weekday::Tuesday, Weekday::Wednesday, Weekday::Thursday, Weekday::Friday}); }
inline Weekdays sabato() { return giorni({Weekday::Saturday}); }
inline LineStop fermata(const char* hhmm, const std::string& luogo, std::optional<double> km = std::nullopt, bool transito = false) {
    LineStop s;
    s.time = ora(hhmm);
    s.place = luogo;
    s.loaded_km = km;
    s.transit = transito;
    return s;
}
inline LinePart pezzo(const std::string& linea) { return LinePart{Ref{linea, {}}, std::nullopt, std::nullopt, {}}; }
inline LinePart pezzo(const std::string& linea, LinePoint da, LinePoint a) { return LinePart{Ref{linea, {}}, da, a, {}}; }

// Una linea, con gli elementi se una versione la fa (li mette con_registro).
inline ServiceLine linea(int n, const std::string& nome, const std::string& contratto = "CT-LIN", const std::string& lotto = "") {
    ServiceLine l;
    l.code = line_code(n);
    l.name = nome;
    l.contract = Ref{contratto, {}};
    if (!lotto.empty()) l.lot = Ref{lotto, {}};
    l.mark = segno();
    return l;
}
inline LineTripVersion versione(int numero, const char* dal, const char* al, std::vector<LinePart> linee, Weekdays quando, std::vector<LineStop> fermate,
                                const std::string& base = "CAL-FERIALI") {
    LineTripVersion v;
    v.number = numero;
    v.valid = DateRange{giorno(dal), giorno(al)};
    v.mark = segno();
    v.lines = std::move(linee);
    v.days = quando;
    v.stops = std::move(fermate);
    v.base = base;
    return v;
}
inline LineTrip corsa(int n, const std::string& nome, std::vector<LineTripVersion> versioni) {
    LineTrip t;
    t.code = line_trip_code(n);
    t.name = nome;
    t.mark = segno();
    t.versions = std::move(versioni);
    for (LineTripVersion& v : t.versions) {
        const std::string coda = t.code + (v.number > 1 ? "-V" + std::to_string(v.number) : "");
        v.trip = "C-" + coda;
        v.calendar = "CAL-" + coda;
    }
    return t;
}
inline LineRegister registro(std::vector<ServiceLine> linee, std::vector<LineTrip> corse, std::vector<LineLot> lotti = {}) {
    LineRegister r;
    r.present = true;
    r.last_line = static_cast<int>(linee.size());
    r.last_trip = static_cast<int>(corse.size());
    for (ServiceLine& l : linee)
        for (const LineTrip& t : corse)
            for (const LineTripVersion& v : t.versions)
                if (v.does(l.code)) {
                    l.service = "S-" + l.code;
                    l.group = "G-" + l.code;
                    l.calendar = "CAL-" + l.code;
                }
    r.lines = std::move(linee);
    r.trips = std::move(corse);
    r.lots = std::move(lotti);
    return r;
}
inline LineLot lotto(const std::string& codice, const std::string& nome, const std::string& contratto = "CT-LIN") {
    LineLot x;
    x.code = codice;
    x.name = nome;
    x.contract = Ref{contratto, {}};
    x.mark = segno();
    return x;
}
// Il pacchetto con quel registro e i suoi elementi, scritti come li scrivono i comandi.
inline PacchettoInMemoria con_registro(const PacchettoInMemoria& m, const LineRegister& dopo) {
    const Lettura l = lettura(m);
    PacchettoInMemoria out = m;
    for (const auto& [f, d] : scrittura::documenti_dopo(l, l.pacchetto.line_register, dopo)) out.file[f] = d.dump(2);
    return out;
}

// B-C dal lunedi' al venerdi' (la linea 1) e A-B-C il sabato (la linea 2 da A a B, la linea 1 da B a C).
inline std::vector<LineStop> fermate_bc() {
    return {fermata("06:03", "F-STAZIONE"), fermata("06:08", "F-VALFONDA-PIAZZA", std::nullopt, true), fermata("06:20", "F-CASTELROVO-ALTO", 8.4),
            fermata("06:27", "F-PRADELLO", 5.1)};
}
inline std::vector<LineStop> fermate_abc() {
    return {fermata("05:50", "F-LAGOBELLO"), fermata("06:05", "F-STAZIONE", 7.0), fermata("06:22", "F-CASTELROVO-ALTO", 8.4), fermata("06:29", "F-PRADELLO", 5.1)};
}
inline LineRegister due_linee() {
    return registro({linea(1, "La linea delle 6.03"), linea(2, "Pezzo Lagobello - Stazione del sabato")},
                    {corsa(1, "B-C delle 6.03", {versione(1, "2026-09-14", "2027-06-10", {pezzo("LN-000001")}, lun_ven(), fermate_bc())}),
                     corsa(2, "A-B-C del sabato",
                           {versione(1, "2026-09-19", "2027-06-05",
                                     {pezzo("LN-000002", {"F-LAGOBELLO", 0}, {"F-STAZIONE", 0}), pezzo("LN-000001", {"F-STAZIONE", 0}, {"F-PRADELLO", 0})},
                                     sabato(), fermate_abc())})});
}

// --- I cambi temporanei (K-046), scritti nel registro senza passare dai comandi ----------------------------------------------------------

inline LineTrip& corsa_del(LineRegister& r, const std::string& corsa) {
    for (LineTrip& t : r.trips)
        if (t.code == corsa) return t;
    throw std::logic_error("corsa non trovata: " + corsa);
}
// Una deviazione dal contenuto della sua versione (al vuoto: aperta).
inline LineDeviation deviazione(const LineTrip& t, int numero, int versione, const char* dal, const char* al, const std::function<void(LineDeviation&)>& cambia = {}) {
    LineDeviation d;
    static_cast<LineTripBody&>(d) = *line_version(t, versione);
    d.number = numero;
    d.version = versione;
    d.from = giorno(dal);
    if (al && *al) d.to = giorno(al);
    d.reason = "Lavori sulla strada";
    d.mark = segno();
    d.trip = "C-" + t.code + "-D" + std::to_string(numero);
    d.calendar = "CAL-" + t.code + "-D" + std::to_string(numero);
    if (cambia) cambia(d);
    else d.stops.erase(d.stops.begin() + 1);   // una fermata saltata
    return d;
}
inline LineInterruption interruzione(const char* dal, const char* al, LineStopBy chi = LineStopBy::External, const std::string& motivo = "Neve") {
    LineInterruption i;
    i.from = giorno(dal);
    if (al && *al) i.to = giorno(al);
    i.by = chi;
    i.reason = motivo;
    i.mark = segno();
    return i;
}
inline LineExtraDay data_aggiunta(const char* quando, const std::string& motivo = "Fiera") {
    LineExtraDay e;
    e.date = giorno(quando);
    e.reason = motivo;
    e.mark = segno();
    return e;
}
// Il pacchetto con il registro cambiato, e i suoi elementi.
inline PacchettoInMemoria con_cambi(const PacchettoInMemoria& m, const std::function<void(LineRegister&)>& f) {
    LineRegister r = lettura(m).pacchetto.line_register;
    f(r);
    return con_registro(m, r);
}

// I problemi di kzero controlla: "K-CTR-251 v0", con il livello; e i messaggi.
struct Controllo {
    std::map<std::string, int> codici;
    std::vector<std::string> messaggi;
    int errori_nei_dati = 0;
    int quanti(const std::string& c) const {
        int n = 0;
        for (const auto& [k, q] : codici)
            if (k == c || k.rfind(c + " ", 0) == 0) n += q;
        return n;
    }
    std::string testo() const {
        std::string t;
        for (const std::string& m : messaggi) t += m + "\n";
        return t;
    }
};
inline Controllo controlla(const Lettura& l) {
    const kzero::api::Resoconto r = kzero::api::controlla_lettura(l, {true, true});
    Controllo c;
    c.errori_nei_dati = r.errori_nei_dati();
    for (const kzero::api::ProblemaPresentato& p : r.problemi) c.messaggi.push_back(p.codice + ": " + p.messaggio);
    std::vector<Problem> v = check_package(l.pacchetto);
    const std::vector<Problem> e = scrittura::controlla_elementi(l);
    v.insert(v.end(), e.begin(), e.end());
    for (const Problem& p : v) c.codici[kzero::api::definizione_controllo(p.check).codice + " v" + std::to_string(p.variant)] += 1;
    return c;
}
inline Controllo controlla(const PacchettoInMemoria& m) { return controlla(lettura(m)); }

// --- I comandi sul pacchetto in memoria (linea_su) ---------------------------------------------------------------------------------

struct Passo {
    PacchettoInMemoria m;
    std::string uscita;
};
// Senza le opzioni --includi-dati-*, come nell'uso di ogni giorno; chi prova quello che mostrano le accende (test_linee_riservatezza.cpp).
inline kzero::api::Parametri par(const char* data = "2026-09-03") {
    kzero::api::Parametri p;
    p.riferimento = "mail di prova";
    p.data_sblocco = giorno(data);
    p.utente = "TITOLARE";
    return p;
}
using Cambia = std::function<void(kzero::api::Parametri&)>;
inline Passo passo(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const std::vector<std::string>& righe = {}, const char* data = "2026-09-03") {
    kzero::api::Parametri p = par(data);
    if (f) f(p);
    const kzero::api::LineaSu x = kzero::api::linea_su(*kzero::api::trova_comando(comando), p, lettura(m), righe);
    return {da_lettura(x.nuova), x.uscita.uscita};
}
// Le righe di interrompi-corse: il motivo e la conferma, che serve sempre (K-048).
inline std::vector<std::string> con_conferma(const std::string& motivo, const char* quando = "2026-09-03 08:00") {
    return {"motivo: " + motivo, "confermata da: mail del committente", std::string("confermata il: ") + quando};
}
// "K-ERR-076: ..." (vuoto se il comando e' andato).
inline std::string errore(const std::function<void()>& f) {
    try {
        f();
    } catch (const kzero::api::ErroreKZero& e) {
        return e.definizione().codice + ": " + e.messaggio();
    }
    return std::string();
}
inline std::string errore(const PacchettoInMemoria& m, const std::string& comando, const Cambia& f, const std::vector<std::string>& righe = {}, const char* data = "2026-09-03") {
    return errore([&] { passo(m, comando, f, righe, data); });
}
inline std::string elenco(const PacchettoInMemoria& m, const Cambia& f = {}, bool json = false) {
    kzero::api::Parametri p = par();
    if (f) f(p);
    if (json) p.formato = kzero::api::Formato::Json;
    kzero::api::accesso::LetturaPerComando lc;
    lc.lettura = lettura(m);
    lc.visibilita = {true, true};
    return kzero::api::linee_su(*kzero::api::trova_comando("linee"), p, std::move(lc)).uscita;
}

// La corsa di linea che gira quel giorno (il codice in corse.json; vuoto: nessuna). Due volte lo stesso giorno (due versioni, o una versione e la sua deviazione) e' un errore.
inline std::string gira(const Lettura& l, const std::string& corsa, Day d) {
    const Index idx(l.pacchetto);
    std::string out;
    const LineTrip& t = *l.pacchetto.line_register.trip(corsa);
    std::vector<const LineTripBody*> tutte(t.versions.size());
    std::transform(t.versions.begin(), t.versions.end(), tutte.begin(), [](const LineTripVersion& v) { return &v; });
    for (const LineDeviation& x : t.deviations) tutte.push_back(&x);
    for (const LineTripBody* v : tutte)
        if (const Calendar* k = idx.calendar(v->calendar); k && calendar_active(*k, d, idx)) {
            if (!out.empty()) throw std::logic_error("la corsa " + corsa + " gira due volte il " + text_from_day(d) + ": " + out + " e " + v->trip);
            out = v->trip;
        }
    return out;
}
inline std::map<Day, std::string> giorni_della_corsa(const Lettura& l, const std::string& corsa) {
    std::map<Day, std::string> out;
    for (Day d = giorno("2026-09-01"); d <= giorno("2027-08-31"); ++d)
        if (const std::string c = gira(l, corsa, d); !c.empty()) out[d] = c;
    return out;
}
inline std::string ora_di_partenza(const Lettura& l, const std::string& corsa, Day d) {
    const std::string c = gira(l, corsa, d);
    return c.empty() ? "" : text_from_minutes(Index(l.pacchetto).trip(c)->passages.front().time);
}
inline bool contiene(const std::string& t, const std::string& x) { return t.find(x) != std::string::npos; }

// Un turno da autista con le corse date (il mezzo da assegnare), fatto sempre dalla persona P-LN, copia di P-A senza rotazione.
inline PacchettoInMemoria con_turno(PacchettoInMemoria m, const std::string& turno, const std::vector<std::string>& corse, const std::string& calendario = "CAL-FERIALI") {
    cambia(m, "turni.json", [&](JsonDati& d) {
        JsonDati e = JsonDati::array();
        for (const std::string& c : corse) e.push_back({{"corsa", c}});
        JsonDati t = {{"codice", turno}, {"azienda", "ALFA"}, {"ruolo", "autista"}}, v = {{"calendario", calendario}, {"mezzo", {{"modo", "da_assegnare"}}}, {"inizio", "F-STAZIONE"}, {"fine", "F-PRADELLO"},
                                                                                           {"elementi", e}};
        if (d.at("schema_versione").get<int>() >= 2) {   // scritto da un comando: il contenuto sta in una versione
            v["numero"] = 1;
            t["versioni"] = JsonDati::array({v});
        } else {
            t.update(v);
        }
        d["turni"].push_back(t);
    });
    cambia(m, "persone.json", [&](JsonDati& d) {
        for (const JsonDati& x : d["persone"])
            if (x.at("codice") == "P-LN") return;
        JsonDati p = per_codice_json(d["persone"], "P-A");
        p["codice"] = "P-LN";
        p["nome"] = "Verdi Lino";
        d["persone"].push_back(p);
    });
    cambia(m, "servizi_fissi.json", [&](JsonDati& d) {
        d["servizi_fissi"].push_back({{"codice", "SF-" + turno}, {"turno", turno}, {"persona", "P-LN"}, {"calendario", calendario}});
    });
    return m;
}

// Il pacchetto delle prove dei comandi, scritto con i comandi: la linea 1 (B-C, lunedi' - venerdi') nel lotto LOTTO-A, la linea 2 (A-B) fuori, e la
// corsa del sabato A-B-C che fa tutte e due.
inline const std::vector<std::string> kRigheBC = {"nome: La linea delle 6.03", "lotto: LOTTO-A", "codice esterno: Trasporti di prova / linea / B12", "corsa: B-C delle 6.03",
                                                  "dal: 2026-09-14", "al: 2027-06-10", "calendario: CAL-FERIALI", "giorni: lunedi, martedi, mercoledi, giovedi, venerdi",
                                                  "fermata: 06:03 / F-STAZIONE", "fermata: 06:08 / F-VALFONDA-PIAZZA / transito", "fermata: 06:20 / F-CASTELROVO-ALTO / km 8,4",
                                                  "fermata: 06:27 / F-PRADELLO / km 5,1", "km totali: pieni 13,5 / vuoti 0"};
inline const std::vector<std::string> kRigheABC = {"corsa: A-B-C del sabato", "linea: LN-000002 / da F-LAGOBELLO / a F-STAZIONE", "linea: LN-000001 / da F-STAZIONE / a F-PRADELLO",
                                                   "dal: 2026-09-19", "al: 2027-06-05", "calendario: CAL-FERIALI", "giorni: sabato", "fermata: 05:50 / F-LAGOBELLO",
                                                   "fermata: 06:05 / F-STAZIONE / km 7", "fermata: 06:22 / F-CASTELROVO-ALTO / km 8,4", "fermata: 06:29 / F-PRADELLO / km 5,1"};
inline PacchettoInMemoria con_una_linea(const PacchettoInMemoria& m) {
    PacchettoInMemoria x = passo(m, "lotto-linee", [](auto& p) { p.lotto = "LOTTO-A"; p.contratto = "CT-LIN"; }, {"nome: Lotto A", "nota: Affidato a settembre."}).m;
    return passo(x, "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, kRigheBC).m;
}
inline PacchettoInMemoria con_due_linee(const PacchettoInMemoria& m) {
    const PacchettoInMemoria x = passo(con_una_linea(m), "nuova-linea", [](auto& p) { p.contratto = "CT-LIN"; }, {"nome: Pezzo Lagobello - Stazione del sabato"}).m;
    return passo(x, "nuova-corsa-linea", {}, kRigheABC).m;
}

}  // namespace kzero::prove::linee
