#pragma once
// K-Zero - strumenti delle prove delle linee (K-045): il pacchetto dimostrativo in memoria con un registro delle linee costruito nella prova.
// Dati inventati: B = F-STAZIONE, C = F-PRADELLO, A = F-LAGOBELLO; il contratto CT-LIN (ALFA) vale dal 2026-09-01 al 2027-08-31, come il
// periodo del pacchetto; CAL-FERIALI (lunedi - sabato senza le feste) finisce con il pacchetto.
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

#include "chiusura.hpp"
#include "controlli_catalogo.hpp"
#include "controllo.hpp"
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

}  // namespace kzero::prove::linee
