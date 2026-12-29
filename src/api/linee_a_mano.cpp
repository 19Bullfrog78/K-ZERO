// K-Zero API - quello che e' scritto a mano nei calendari del registro delle linee (vedi linee_a_mano.hpp).
#include "linee_a_mano.hpp"

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

#include "lettore.hpp"
#include "linee.hpp"
#include "pacchetto.hpp"

namespace kzero::api::linee {

namespace {

using kzero::Code;
using kzero::DateRange;
using kzero::Day;
using kzero::LineDay;
using kzero::LineDeviation;
using kzero::LineRegister;
using kzero::LineTrip;
using kzero::LineTripVersion;
using kzero::ServiceLine;

const char* kGiorni[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};

std::string data(Day d) { return kzero::text_from_day(d); }
std::string periodo(DateRange r) { return "dal " + data(r.from) + " al " + data(r.to); }
std::string elenco_di(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : sep) + x;
    return t;
}
std::string giorni_testo(const kzero::Weekdays& w) {
    std::vector<std::string> v;
    for (int i = 0; i < 7; ++i)
        if (w.has(static_cast<kzero::Weekday>(i))) v.push_back(kGiorni[i]);
    return v.size() == 7 ? "tutti i giorni" : elenco_di(v);
}

const JsonDati* calendario_nel_file(const Lettura& l, const Code& codice) {
    const auto it = l.documenti.find("calendari.json");
    if (it == l.documenti.end()) return nullptr;
    for (const JsonDati& x : it->second.at("calendari"))
        if (x.at("codice") == codice) return &x;
    return nullptr;
}
JsonDati elenco_del(const JsonDati& x, const char* campo) { return x.contains(campo) ? x.at(campo) : JsonDati::array(); }
bool c_e(const JsonDati& elenco, const JsonDati& x) { return std::find(elenco.begin(), elenco.end(), x) != elenco.end(); }
JsonDati in_piu(const JsonDati& a, const JsonDati& b) {   // quello che a ha e b no
    JsonDati o = JsonDati::array();
    for (const JsonDati& x : a)
        if (!c_e(b, x)) o.push_back(x);
    return o;
}
Day giorno(const JsonDati& x) { return *kzero::day_from_text(x.get<std::string>()); }

// Un calendario scritto come documento, per chiedergli i giorni prima di metterlo nel pacchetto.
kzero::Calendar calendario_da(const JsonDati& c) {
    kzero::Calendar k;
    k.code = c.at("codice").get<std::string>();
    if (c.contains("base")) k.base = kzero::Ref{c.at("base").get<std::string>(), {}};
    k.range = {giorno(c.at("dal")), giorno(c.at("al"))};
    for (int i = 0; i < 7; ++i)
        if (c_e(c.at("giorni"), kGiorni[i])) k.days.add(static_cast<kzero::Weekday>(i));
    for (const JsonDati& x : elenco_del(c, "date_aggiunte")) k.added.push_back({giorno(x), {}});
    for (const JsonDati& x : elenco_del(c, "date_tolte")) k.removed.push_back({giorno(x), {}});
    for (const JsonDati& x : elenco_del(c, "sospensioni")) k.suspensions.push_back({{giorno(x.at("dal")), giorno(x.at("al"))}, x.at("motivo").get<std::string>(), {}});
    for (const auto& [campo, dove] : {std::pair<const char*, std::vector<kzero::CalendarLink>*>{"aggiunge", &k.adds}, {"toglie", &k.removes}})
        if (c.contains(campo))
            for (const auto& [chiave, tipo] : {std::pair<const char*, kzero::CalendarLinkKind>{"calendari", kzero::CalendarLinkKind::Calendar},
                                               {"festivita", kzero::CalendarLinkKind::Holidays}})
                for (const JsonDati& x : elenco_del(c.at(campo), chiave)) dove->push_back({tipo, kzero::Ref{x.get<std::string>(), {}}});
    return k;
}

// Cosa c'e' di diverso nel file, detto a una persona (i testi di un calendario sono comuni).
std::string differenze(const JsonDati& nel_file, const JsonDati& atteso) {
    std::vector<std::string> v;
    for (const bool mancano : {false, true}) {   // quello che c'e' in piu', poi quello del registro che qualcuno ha tolto
        const JsonDati &a = mancano ? atteso : nel_file, &b = mancano ? nel_file : atteso;
        const std::string prima = mancano ? "tolte le " : "";
        for (const auto& [campo, nome] : {std::pair<const char*, const char*>{"date_aggiunte", "date aggiunte"}, {"date_tolte", "date tolte"}}) {
            std::vector<std::string> date;
            for (const JsonDati& x : in_piu(elenco_del(a, campo), elenco_del(b, campo))) date.push_back(x.get<std::string>());
            if (!date.empty()) v.push_back(prima + nome + " " + elenco_di(date));
        }
        for (const JsonDati& x : in_piu(elenco_del(a, "sospensioni"), elenco_del(b, "sospensioni")))
            v.push_back((mancano ? "tolta la sospensione dal " : "sospensione dal ") + x.at("dal").get<std::string>() + " al " + x.at("al").get<std::string>() +
                        (mancano ? std::string() : " (motivo: " + x.at("motivo").get<std::string>() + ")"));
    }
    for (const char* campo : {"aggiunge", "toglie"})
        if (nel_file.contains(campo) != atteso.contains(campo) || (atteso.contains(campo) && nel_file.at(campo) != atteso.at(campo)))
            v.push_back(std::string("i collegamenti di \"") + campo + "\"");
    for (const char* campo : {"nome", "base", "dal", "al", "giorni"})
        if (nel_file.contains(campo) != atteso.contains(campo) || (atteso.contains(campo) && nel_file.at(campo) != atteso.at(campo))) v.push_back(std::string("\"") + campo + "\"");
    if (v.empty()) v.push_back("un altro ordine delle date o delle sospensioni");
    return elenco_di(v, "; ");
}

// Cosa fa la corsa un giorno secondo i calendari scritti nei file: kFerma, il percorso della versione (0), il numero di una deviazione, o kDueVolte.
constexpr int kFerma = -1, kDueVolte = -2;
struct QuelGiorno {
    int cosa = kFerma;
    std::vector<const kzero::LineTripBody*> corse;   // quelle che girano, con il loro contenuto
};
QuelGiorno secondo_i_file(const LineTrip& t, const kzero::Index& idx, Day d) {
    QuelGiorno x;
    const auto guarda = [&](const kzero::LineTripBody& corsa, int numero) {
        const kzero::Calendar* k = idx.calendar(corsa.calendar);
        if (!k || !kzero::calendar_active(*k, d, idx)) return;
        x.cosa = x.corse.empty() ? numero : kDueVolte;
        x.corse.push_back(&corsa);
    };
    for (const LineTripVersion& v : t.versions) guarda(v, 0);
    for (const LineDeviation& y : t.deviations) guarda(y, y.number);
    return x;
}
int numero_di(const LineDay& x) { return x.deviation ? x.deviation->number : 0; }
int secondo_il_registro(const LineDay& x) { return x.runs() ? numero_di(x) : kFerma; }
const LineDeviation* deviazione_numero(const LineTrip& t, int n) {
    const auto it = std::find_if(t.deviations.begin(), t.deviations.end(), [&](const LineDeviation& d) { return d.number == n; });
    return it == t.deviations.end() ? nullptr : &*it;
}
std::string quale_percorso(int cosa) { return cosa == 0 ? "il percorso della versione" : "la deviazione " + std::to_string(cosa); }

using Rompe = std::function<bool(Day)>;
// I giorni in periodi: uno non passa mai sopra un giorno che non c'entra (rompe).
std::vector<DateRange> in_periodi(const std::set<Day>& giorni, const Rompe& rompe) {
    std::vector<DateRange> periodi;
    for (Day d : giorni) {
        bool da_solo = periodi.empty();
        for (Day g = da_solo ? d : periodi.back().to + 1; g < d && !da_solo; ++g) da_solo = rompe(g);
        if (da_solo) periodi.push_back({d, d});
        else periodi.back().to = d;
    }
    return periodi;
}
// Detti a una persona: uno per uno finche' sono pochi, se no in periodi.
std::string giorni_detti(const std::set<Day>& giorni, const Rompe& rompe) {
    std::vector<std::string> v;
    if (giorni.size() <= 5) {
        for (Day d : giorni) v.push_back(data(d));
        return "il " + elenco_di(v);
    }
    const std::vector<DateRange> periodi = in_periodi(giorni, rompe);
    for (std::size_t i = 0; i < periodi.size() && i < 10; ++i)
        v.push_back(periodi[i].from == periodi[i].to ? "il " + data(periodi[i].from) : periodo(periodi[i]));
    if (periodi.size() > 10) v.push_back("e cosi' via");
    return elenco_di(v) + " (" + std::to_string(giorni.size()) + " giorni)";
}
// Le date di un comando: tutte, separate da ";".
std::string date_del_comando(const std::set<Day>& g) {
    std::vector<std::string> v;
    for (Day d : g) v.push_back(data(d));
    return "\"" + elenco_di(v, ";") + "\"";
}

// Un passo di line_deviation_steps detto a una persona, con il comando e le date. Il comando rifiutato corregge proprio quella deviazione (sua_correzione): il
// passo comprende gia' il periodo che chiedeva, e gli altri suoi valori vanno scritti li'.
std::string passo_testo(const kzero::LineDeviationStep& x, const LineTrip& prima, bool sua_correzione, const std::vector<std::string>& cosa) {
    using Kind = kzero::LineDeviationStep::Kind;
    const std::string corsa = " --corsa " + prima.code, lei = corsa + " --deviazione " + std::to_string(x.number);
    if (x.kind == Kind::Remove) return "kzero togli-deviazione" + lei + " (non le resta nessun giorno)";
    if (x.kind == Kind::New)
        return "kzero nuova-deviazione" + corsa + " --dal " + data(x.from) + (x.to ? " --al " + data(*x.to) : std::string(", senza --al,")) + " con " +
               (x.days ? "\"giorni: " + giorni_testo(*x.days) + "\" e " : std::string()) + "lo stesso motivo e le stesse modifiche della deviazione " + std::to_string(x.number) +
               (x.rest ? "" : " (intanto in quei giorni la corsa risulta due volte: alla fine una sola)");
    const LineDeviation& era = *deviazione_numero(prima, x.number);
    std::vector<std::string> righe;
    if (x.from != era.from) righe.push_back("\"dal: " + data(x.from) + "\"");
    if (x.to != era.to) righe.push_back("\"al: " + (x.to ? data(*x.to) : std::string("aperta")) + "\"");
    if (x.days) righe.push_back("\"giorni: " + giorni_testo(*x.days) + "\"");
    if (sua_correzione && std::any_of(cosa.begin(), cosa.end(), [&](const std::string& c) { return c != "dal" && c != "al" && (c != "giorni" || !x.days); }))
        righe.push_back("gli altri valori di questo comando");
    return "kzero correggi-deviazione" + lei + " con " + elenco_di(righe);
}

// Di chi e' un calendario: una corsa e il suo contenuto (deviazione 0: la versione), oppure una linea.
struct DiChi {
    const LineTrip* corsa = nullptr;
    int versione = 0, deviazione = 0;
    const ServiceLine* linea = nullptr;
};

// Il registro prima e dopo il comando, e le domande su un giorno.
class PrimaEDopo {
public:
    PrimaEDopo(const LineRegister& a, const kzero::Index& ia, const LineRegister& b, const kzero::Index& ib) : a_(a), b_(b), ia_(ia) {
        for (const LineTrip& t : a.trips) {
            prima_.emplace(t.code, kzero::LineDays(t, ia));
            for (const LineTripVersion& v : t.versions) chi_[v.calendar] = {&t, v.number, 0, nullptr};
            for (const LineDeviation& d : t.deviations) chi_[d.calendar] = {&t, d.version, d.number, nullptr};
        }
        for (const LineTrip& t : b.trips) dopo_.emplace(t.code, kzero::LineDays(t, ib));
        for (const ServiceLine& l : a.lines)
            if (!l.calendar.empty()) chi_[l.calendar] = {nullptr, 0, 0, &l};
    }
    const DiChi& di(const Code& calendario) const { return chi_.at(calendario); }
    LineDay prima(const DiChi& x, Day d) const { return prima_.at(x.corsa->code).on(d); }
    LineDay dopo(const DiChi& x, Day d) const {
        const auto it = dopo_.find(x.corsa->code);
        return it == dopo_.end() ? LineDay{} : it->second.on(d);
    }
    // La regola del registro: quel giorno vale proprio quel calendario?
    bool vale_prima(const DiChi& x, Day d) const { return vale(x, d, a_, prima_); }
    bool vale_dopo(const DiChi& x, Day d) const { return vale(x, d, b_, dopo_); }
    // Almeno una versione (della corsa, o di una corsa che fa la linea) copre quel giorno.
    bool con_versione_prima(const DiChi& x, Day d) const { return con_versione(x, d, a_, prima_); }
    bool con_versione_dopo(const DiChi& x, Day d) const { return con_versione(x, d, b_, dopo_); }
    bool gira_dopo(const DiChi& x, Day d) const { return x.corsa ? dopo(x, d).runs() : vale_dopo(x, d); }
    // Il comando ha deciso che quel giorno la corsa non gira: la versione non arriva piu' li', c'e' l'interruzione che si scrive, o non e' piu' uno dei suoi giorni.
    enum class Perche { No, SenzaVersione, Interrotta, NonPiuSuo };
    Perche deciso(const DiChi& x, Day d) const {
        if (gira_dopo(x, d)) return Perche::No;
        if (con_versione_prima(x, d) && !con_versione_dopo(x, d)) return Perche::SenzaVersione;
        if (interrotta(x, d, b_, dopo_) && !interrotta(x, d, a_, prima_)) return Perche::Interrotta;
        return vale_prima(x, d) || (x.corsa && prima(x, d).runs()) ? Perche::NonPiuSuo : Perche::No;
    }
    // Il registro di quel giorno dice le stesse cose prima e dopo.
    bool uguale(const DiChi& x, Day d) const {
        if (!x.corsa) return vale_prima(x, d) == vale_dopo(x, d);
        const LineDay p = prima(x, d), q = dopo(x, d);
        const auto versione = [](const LineDay& y) { return y.version ? y.version->number : 0; };
        return p.runs() == q.runs() && versione(p) == versione(q) && numero_di(p) == numero_di(q) && (p.interruption != nullptr) == (q.interruption != nullptr);
    }
    // I giorni da guardare: quelli del calendario nel file (anche le date fuori dal periodo) e quelli delle versioni, prima e dopo.
    DateRange da_guardare(const Code& calendario) const {
        const DiChi& x = di(calendario);
        const kzero::Calendar& k = *ia_.calendar(calendario);
        DateRange tutto = k.range;
        const auto allarga = [&](const std::optional<DateRange>& r) {
            if (r) tutto = {std::min(tutto.from, r->from), std::max(tutto.to, r->to)};
        };
        for (const kzero::DayEntry& e : k.added) allarga(DateRange{e.day, e.day});
        for (const LineRegister* r : {&a_, &b_})
            for (const LineTrip& t : r->trips)
                if (!x.corsa || t.code == x.corsa->code) allarga(kzero::line_trip_range(t));
        return tutto;
    }

private:
    using Regole = std::map<Code, kzero::LineDays>;
    static bool una(const DiChi& x, Day d, const LineRegister& r, const Regole& regole, const std::function<bool(const LineDay&)>& f) {
        for (const LineTrip& t : r.trips)
            if (!x.corsa || t.code == x.corsa->code)
                if (const LineDay y = regole.at(t.code).on(d); y.version && (x.corsa || (y.deviation ? y.deviation->does(x.linea->code) : y.version->does(x.linea->code))) && f(y)) return true;
        return false;
    }
    static bool vale(const DiChi& x, Day d, const LineRegister& r, const Regole& regole) {
        return una(x, d, r, regole, [&](const LineDay& y) { return y.runs() && (!x.corsa || (y.version->number == x.versione && numero_di(y) == x.deviazione)); });
    }
    static bool con_versione(const DiChi& x, Day d, const LineRegister& r, const Regole& regole) {
        return una(x, d, r, regole, [](const LineDay&) { return true; });
    }
    static bool interrotta(const DiChi& x, Day d, const LineRegister& r, const Regole& regole) {
        return una(x, d, r, regole, [](const LineDay& y) { return y.interruption != nullptr; });
    }
    const LineRegister &a_, &b_;
    const kzero::Index& ia_;
    Regole prima_, dopo_;
    std::map<Code, DiChi> chi_;
};

std::map<Code, JsonDati> calendari_attesi(const LineRegister& r) {
    std::map<Code, JsonDati> m;
    for (const auto& [c, x] : elementi(r).calendari) m.emplace(c, x);
    return m;
}

}  // namespace

// --- Quello che resta ---------------------------------------------------------------------------------------------------------------------------------

std::map<Code, JsonDati> da_tenere(const Lettura& vecchia, const Lettura& dopo_, const ComandoAMano& comando) {
    std::map<Code, JsonDati> out;
    Lettura dopo = dopo_;   // i calendari tenuti ci entrano man mano: quello di una versione dipende da quelli delle sue deviazioni ("toglie")
    const LineRegister &a = vecchia.pacchetto.line_register, &b = dopo.pacchetto.line_register;
    const kzero::Index ia(vecchia.pacchetto), ib(dopo.pacchetto);
    const PrimaEDopo r(a, ia, b, ib);
    const std::map<Code, JsonDati> attesi = calendari_attesi(a), nuovi = calendari_attesi(b);
    std::vector<Code> ordine;
    for (const int giro : {0, 1, 2})   // le deviazioni, le versioni, le linee
        for (const auto& [c, x] : attesi)
            if (const DiChi& di = r.di(c); giro == (di.linea ? 2 : di.deviazione ? 0 : 1)) ordine.push_back(c);
    for (const Code& codice : ordine) {
        const JsonDati& atteso = attesi.at(codice);
        const auto nuovo = nuovi.find(codice);
        const JsonDati* f = calendario_nel_file(vecchia, codice);
        if (nuovo == nuovi.end() || !f || calendario_comune(*f) == calendario_comune(atteso)) continue;
        const DiChi& di = r.di(codice);
        const kzero::Calendar& k = *ia.calendar(codice);
        const DateRange tutto = r.da_guardare(codice);
        std::set<Day> restano, superati;
        bool svegliati = false;   // una scritta che non cambiava niente (es. un giorno tolto alla versione, che faceva la deviazione) e che adesso cambierebbe un giorno
        for (Day d = tutto.from; d <= tutto.to; ++d) {
            const bool nel_file = kzero::calendar_active(k, d, ia);
            if (nel_file == r.vale_prima(di, d)) {   // non e' un giorno a mano: dopo il comando il file dice quello che dice il registro
                svegliati = svegliati || kzero::calendar_active(k, d, ib) != r.vale_dopo(di, d);
                continue;
            }
            if (di.corsa && secondo_i_file(*di.corsa, ia, d).cosa == kDueVolte) {   // un errore, non una scelta: vale il registro, se il calendario si riscrive
                if (nuovo->second == atteso) restano.insert(d);
                continue;
            }
            const bool gira = r.gira_dopo(di, d);
            // Adesso quel giorno la fa un'altra versione: la data scritta a mano su questa farebbe girare la corsa due volte.
            if (nel_file && gira && di.corsa && r.dopo(di, d).version->number != di.versione) superati.insert(d);
            else if (nel_file && !gira && !r.con_versione_prima(di, d)) restano.insert(d);
            else if ((comando.tiene && r.uguale(di, d)) || nuovo->second == atteso) restano.insert(d);
            else if (comando.tiene && nel_file && gira && di.corsa && numero_di(r.dopo(di, d)) != di.deviazione) restano.insert(d);   // la data la porta un altro percorso: prima i passi
        }
        JsonDati m = *calendario_nel_file(dopo, codice);   // quello del registro, con i campi che il registro non conosce
        for (const auto& [campo, v] : nuovo->second.items()) m[campo] = v;
        for (const char* campo : {"date_aggiunte", "date_tolte", "sospensioni", "aggiunge", "toglie"})
            if (!nuovo->second.contains(campo)) m.erase(campo);
        const auto metti = [&](const char* campo, JsonDati v) {
            if (v.empty()) m.erase(campo);
            else {
                std::sort(v.begin(), v.end(), [](const JsonDati& x, const JsonDati& y) { return x.is_object() ? x.at("dal") < y.at("dal") : x < y; });
                m[campo] = std::move(v);
            }
        };
        const bool riscritto = nuovo->second != atteso;
        if (riscritto ? restano.empty() : superati.empty() && !svegliati) continue;
        const kzero::Calendar& del_registro = *ib.calendar(codice);
        std::map<Day, bool> voluto;
        for (Day d = tutto.from; d <= tutto.to; ++d) voluto[d] = restano.count(d) ? kzero::calendar_active(k, d, ia) : riscritto ? kzero::calendar_active(del_registro, d, ib) : r.vale_dopo(di, d);
        const auto diversi = [&] {
            const kzero::Calendar x = calendario_da(m);
            std::vector<Day> v;
            for (const auto& [d, gira] : voluto)
                if (kzero::calendar_active(x, d, ib) != gira) v.push_back(d);
            return v;
        };
        // Prima le date e le sospensioni, una per una com'erano (una sospensione senza i giorni che il comando ha deciso).
        for (const char* campo : {"date_aggiunte", "date_tolte"}) {
            JsonDati v = elenco_del(m, campo);
            for (const JsonDati& x : in_piu(elenco_del(*f, campo), elenco_del(atteso, campo)))
                if (restano.count(giorno(x)) && !c_e(v, x)) v.push_back(x);
            const JsonDati via = in_piu(elenco_del(atteso, campo), elenco_del(*f, campo));
            v.erase(std::remove_if(v.begin(), v.end(), [&](const JsonDati& x) { return c_e(via, x) && restano.count(giorno(x)); }), v.end());
            metti(campo, v);
        }
        JsonDati sospensioni = elenco_del(m, "sospensioni");
        for (const JsonDati& x : in_piu(elenco_del(*f, "sospensioni"), elenco_del(atteso, "sospensioni"))) {
            std::optional<DateRange> pezzo;
            const auto chiudi = [&] {
                if (pezzo && std::any_of(restano.begin(), restano.end(), [&](Day d) { return pezzo->from <= d && d <= pezzo->to; }))
                    sospensioni.push_back({{"dal", data(pezzo->from)}, {"al", data(pezzo->to)}, {"motivo", x.at("motivo")}});
                pezzo.reset();
            };
            for (Day d = giorno(x.at("dal")); d <= giorno(x.at("al")); ++d) {
                if (const auto v = voluto.find(d); (v != voluto.end() && v->second) || !r.uguale(di, d)) chiudi();
                else if (pezzo) pezzo->to = d;
                else pezzo = DateRange{d, d};
            }
            chiudi();
        }
        const JsonDati via = in_piu(elenco_del(atteso, "sospensioni"), elenco_del(*f, "sospensioni"));
        sospensioni.erase(std::remove_if(sospensioni.begin(), sospensioni.end(),
                                         [&](const JsonDati& x) {
                                             return c_e(via, x) && std::any_of(restano.begin(), restano.end(), [&](Day d) { return giorno(x.at("dal")) <= d && d <= giorno(x.at("al")); });
                                         }),
                          sospensioni.end());
        metti("sospensioni", sospensioni);
        // Se non basta: il periodo, i giorni o i collegamenti cambiati a mano, dove il comando non li cambia. Se ancora no, giorno per giorno.
        if (!diversi().empty()) {
            const JsonDati com_era = m;
            for (const char* campo : {"base", "dal", "al", "giorni", "aggiunge", "toglie"}) {
                if (atteso.contains(campo) != nuovo->second.contains(campo) || (atteso.contains(campo) && atteso.at(campo) != nuovo->second.at(campo))) continue;
                if (f->contains(campo)) m[campo] = f->at(campo);
                else m.erase(campo);
            }
            if (!diversi().empty()) m = com_era;
        }
        JsonDati aggiunte = elenco_del(m, "date_aggiunte"), tolte = elenco_del(m, "date_tolte");
        for (Day d : diversi()) (voluto.at(d) ? aggiunte : tolte).push_back(data(d));
        metti("date_aggiunte", aggiunte);
        metti("date_tolte", tolte);
        for (kzero::Calendar& x : dopo.pacchetto.calendars)
            if (x.code == codice) x = calendario_da(m);
        out.emplace(codice, std::move(m));
    }
    return out;
}

// --- Quello che si dice --------------------------------------------------------------------------------------------------------------------------------

namespace {

// I giorni scritti a mano di una corsa ancora da portare nel registro.
struct DaScrivere {
    std::set<Day> ferma, gira;       // nel file non gira; nel file gira, e nel registro serve una data aggiunta
    std::map<Day, int> altro;        // quale percorso fa nel file (0: la versione)
};
// I comandi per scriverli, nell'ordine in cui riescono: prima le interruzioni e le date, che tengono il resto com'e', poi le deviazioni. Vuoto se una deviazione
// non serve: bastano i comandi detti giorno per giorno. prima, poi: la corsa nei registri di prima e di dopo il comando (r).
std::vector<std::string> passi_della_corsa(const LineTrip& prima, const LineTrip& poi, const LineRegister& r, const kzero::Index& ia, const kzero::Index& ib, const DaScrivere& x,
                                           const ComandoAMano& comando, bool& al_posto) {
    const auto con_le_date = [&](LineTrip t) {
        for (Day d : x.gira)
            if (std::none_of(t.extra_days.begin(), t.extra_days.end(), [&](const kzero::LineExtraDay& e) { return e.date == d; })) {
                kzero::LineExtraDay e;
                e.date = d;
                t.extra_days.push_back(e);
            }
        return t;
    };
    const LineTrip era = con_le_date(prima), sara = con_le_date(poi);
    const kzero::LineDays regola(era, ia);
    std::map<Day, int> persi = x.altro, a_mano;
    if (const std::optional<DateRange> tutto = kzero::line_trip_range(era))
        for (Day d = tutto->from; d <= tutto->to; ++d)
            if (const int oggi = secondo_i_file(prima, ia, d).cosa; oggi >= 0 && oggi != secondo_il_registro(regola.on(d))) {
                a_mano[d] = oggi;
                if (x.gira.count(d)) persi[d] = oggi;   // scritta come data aggiunta farebbe un altro percorso
            }
    if (persi.empty()) return {};
    std::vector<std::string> passi;
    const std::string corsa = prima.code;
    for (const DateRange& p : in_periodi(x.ferma, [&](Day d) { return secondo_i_file(prima, ia, d).cosa != kFerma; }))
        passi.push_back("kzero interrompi-corse --corse " + corsa + " --dal " + data(p.from) + " --al " + data(p.to));
    if (!x.gira.empty()) passi.push_back("kzero aggiungi-date-corsa --corsa " + corsa + " --date " + date_del_comando(x.gira));
    for (const kzero::LineDeviationStep& y : kzero::line_deviation_steps(era, sara, r, ib, a_mano, persi)) {
        const bool sua_correzione = y.kind != kzero::LineDeviationStep::Kind::New && comando.corregge == y.number;
        al_posto = al_posto || sua_correzione;
        passi.push_back(passo_testo(y, prima, sua_correzione, comando.cosa));
    }
    return passi;
}

}  // namespace

AMano scritto_a_mano(const Lettura& vecchia, const Lettura& nuova, const ComandoAMano& comando) {
    AMano out;
    const LineRegister &a = vecchia.pacchetto.line_register, &b = nuova.pacchetto.line_register;
    const kzero::Index ia(vecchia.pacchetto), ib(nuova.pacchetto);
    const PrimaEDopo r(a, ia, b, ib);
    const std::map<Code, JsonDati> dopo = calendari_attesi(b);
    std::vector<std::string> persi;
    std::map<Code, DaScrivere> persi_di, tenuti_di;   // per corsa
    bool persi_di_una_linea = false;
    for (const auto& [codice, atteso] : elementi(a).calendari) {
        const auto poi = dopo.find(codice);
        const JsonDati* f = calendario_nel_file(vecchia, codice);
        const JsonDati* adesso = calendario_nel_file(nuova, codice);
        if (!f || calendario_comune(*f) == calendario_comune(atteso)) continue;
        const bool non_toccato = poi != dopo.end() && poi->second == atteso && adesso && *adesso == *f;
        if (non_toccato && !comando.tiene) continue;   // non si riscrive: quello che c'e' scritto a mano resta
        const DiChi& di = r.di(codice);
        const std::string cosa = "nel calendario " + codice + " c'era scritto a mano: " + differenze(*f, atteso);
        const LineTrip* corsa_dopo = di.corsa ? b.trip(di.corsa->code) : nullptr;
        if (di.corsa ? !corsa_dopo : !b.line(di.linea->code)) {
            out.informazioni.push_back("Se ne va con " + (di.corsa ? "la corsa " + di.corsa->code : "la linea " + di.linea->code) + " anche quello che " + cosa + ".");
            continue;
        }
        const kzero::Calendar& k = *ia.calendar(codice);
        const kzero::Calendar* k_dopo = ib.calendar(codice);
        const bool resta = poi != dopo.end() && adesso && calendario_comune(*adesso) != calendario_comune(poi->second);
        const DateRange tutto = r.da_guardare(codice);
        using Perche = PrimaEDopo::Perche;
        std::set<Day> ferma, gira;                           // i giorni persi: il file dice che non gira, che gira
        std::map<std::pair<int, int>, std::set<Day>> altro;  // che fa un altro percorso: quale nel file, quale dopo
        std::map<int, std::set<Day>> doppie;                 // girava due volte (cosa fa adesso): non si perde niente
        std::map<std::pair<int, bool>, std::set<Day>> gia;   // il registro cambia, ma nel file la corsa faceva gia' quello che fa adesso; con lo stesso contenuto?
        std::set<Day> ancora;                                // fa lo stesso percorso, ma due volte: quello scritto a mano in un altro calendario c'e' ancora
        std::map<Perche, std::set<Day>> decisi;              // nel file girava, e il comando ha deciso di no
        std::set<Day> fermi_tenuti, girano_tenuti, fuori_tenuti, due_volte_adesso;   // restano nel file com'erano
        std::map<std::pair<int, int>, std::set<Day>> altro_tenuti;
        bool uguali = false;                                 // giorni a mano in cui non cambia niente
        for (Day d = tutto.from; d <= tutto.to; ++d) {
            const bool nel_file = kzero::calendar_active(k, d, ia);
            if (nel_file == r.vale_prima(di, d)) continue;
            const bool tenuto = resta && k_dopo && kzero::calendar_active(*k_dopo, d, ib) == nel_file && r.vale_dopo(di, d) != nel_file;
            if (!di.corsa) {
                const bool poi_vale = k_dopo && kzero::calendar_active(*k_dopo, d, ib);
                if (tenuto) (nel_file ? fuori_tenuti : fermi_tenuti).insert(d);
                else if (poi_vale == nel_file) uguali = true;
                else if (const Perche p = r.deciso(di, d); nel_file && p != Perche::No) decisi[p].insert(d);
                else (nel_file ? gira : ferma).insert(d);
                continue;
            }
            const QuelGiorno era = secondo_i_file(*di.corsa, ia, d), sara = secondo_i_file(*corsa_dopo, ib, d);
            const int oggi = era.cosa, poi_fa = sara.cosa;
            const LineDay secondo_lui = r.dopo(di, d);
            if (tenuto && oggi >= 0 && poi_fa == kDueVolte && comando.tiene) {   // la data aggiunta la fa un altro percorso: finche' non si fanno i passi, tutti e due
                due_volte_adesso.insert(d);
                tenuti_di[di.corsa->code].altro[d] = oggi;
                continue;
            }
            if (non_toccato) continue;
            const bool lo_stesso = std::all_of(sara.corse.begin(), sara.corse.end(), [&](const auto* x) { return !era.corse.empty() && contenuto(*x) == contenuto(*era.corse.front()); });
            if (tenuto && oggi == poi_fa) {
                DaScrivere& x = tenuti_di[di.corsa->code];
                if (oggi == kFerma) {
                    fermi_tenuti.insert(d);
                    x.ferma.insert(d);
                } else if (!secondo_lui.version) {
                    fuori_tenuti.insert(d);
                } else if (!secondo_lui.runs()) {
                    girano_tenuti.insert(d);
                    x.gira.insert(d);
                } else {
                    altro_tenuti[{oggi, secondo_il_registro(secondo_lui)}].insert(d);
                    x.altro[d] = oggi;
                }
            } else if (oggi == kDueVolte && poi_fa != kFerma) {   // due volte lo stesso giorno e' un errore: togliendone una non si perde niente
                doppie[poi_fa].insert(d);
            } else if (oggi >= 0 && poi_fa == kDueVolte && lo_stesso) {   // il comando scrive quel giorno nel registro, con lo stesso percorso: non si perde (i passi, sotto)
                ancora.insert(d);
            } else if (oggi == poi_fa) {
                if (secondo_il_registro(r.prima(di, d)) == secondo_il_registro(secondo_lui)) uguali = true;
                else gia[{oggi, lo_stesso}].insert(d);
            } else if (oggi == kFerma) {
                ferma.insert(d);
                persi_di[di.corsa->code].ferma.insert(d);
            } else if (const Perche p = r.deciso(di, d); poi_fa == kFerma && p != Perche::No) {
                decisi[p].insert(d);
            } else if (poi_fa == kFerma) {
                gira.insert(d);
                persi_di[di.corsa->code].gira.insert(d);
            } else {
                altro[{oggi, poi_fa}].insert(d);
                persi_di[di.corsa->code].altro[d] = oggi;
            }
        }
        const std::string quale = di.corsa ? "la corsa " + di.corsa->code : "la linea " + di.linea->code, chi_corse = di.corsa ? "--corse " + di.corsa->code : "--linee " + di.linea->code;
        const auto gira_nel_file = [&](Day d) { return di.corsa ? secondo_i_file(*di.corsa, ia, d).cosa != kFerma : kzero::calendar_active(k, d, ia); };
        const auto detti = [&](const std::set<Day>& g) { return giorni_detti(g, [&](Day d) { return !g.count(d) && gira_nel_file(d); }); };
        // Il percorso che fa nel file, se non e' quello che avrebbe con una data aggiunta.
        const auto percorso = [&](const std::set<Day>& g) {
            std::set<int> quali;
            for (Day d : g)
                if (di.corsa)
                    if (const int oggi = secondo_i_file(*di.corsa, ia, d).cosa; oggi >= 0 && oggi != numero_di(r.prima(di, d))) quali.insert(oggi);
            return quali.size() == 1 ? ", e fa " + quale_percorso(*quali.begin()) : std::string();
        };
        const auto interruzioni = [&](const std::set<Day>& g) {
            const std::vector<DateRange> periodi = in_periodi(g, gira_nel_file);
            std::vector<std::string> x;
            for (std::size_t i = 0; i < periodi.size() && i < 5; ++i) x.push_back("--dal " + data(periodi[i].from) + " --al " + data(periodi[i].to));
            return "kzero interrompi-corse " + chi_corse + " " + elenco_di(x, ", poi ") + (periodi.size() > 5 ? ", e cosi' via" : "");
        };
        const std::string aggiungi = "kzero aggiungi-date-corsa" + (di.corsa ? " --corsa " + di.corsa->code : std::string());
        // Quello che il comando ha deciso.
        std::string deciso;
        for (const auto& [p, g] : decisi)
            deciso += " Nel file " + quale + " girava " + detti(g) + ": adesso non gira, perche' " +
                      (p == Perche::SenzaVersione ? (g.size() == 1 ? "quel giorno non ha" : "in quei giorni non ha") + std::string(" piu' nessuna versione")
                       : p == Perche::Interrotta  ? std::string("e' dentro l'interruzione scritta adesso")
                                                  : std::string("con questo comando non e' piu' uno dei suoi giorni")) +
                      ". L'ha deciso chi scrive: non e' un giorno perso.";
        if (ferma.empty() && gira.empty() && altro.empty()) {
            if (resta || !due_volte_adesso.empty()) {
                std::string t = "Nel calendario " + codice + " resta com'era quello che e' scritto a mano: " + differenze(*adesso, poi->second) + ".";
                if (!fermi_tenuti.empty()) t += " Nel file " + quale + " non gira " + detti(fermi_tenuti) + ", nel registro si': per scriverlo li', " + interruzioni(fermi_tenuti) + ".";
                if (!girano_tenuti.empty())
                    t += " Nel file " + quale + " gira anche " + detti(girano_tenuti) + percorso(girano_tenuti) + ", nel registro no: per scriverlo li', " + aggiungi + " --date " +
                         date_del_comando(girano_tenuti) + ".";
                if (!fuori_tenuti.empty()) {
                    const LineTripVersion* v = di.corsa ? kzero::line_version_before(*corsa_dopo, *fuori_tenuti.begin()) : nullptr;
                    const std::string primo = data(*fuori_tenuti.begin()), ultimo = data(*fuori_tenuti.rbegin());
                    t += " Nel file " + quale + " gira anche " + detti(fuori_tenuti) + ", ma nel registro " + (fuori_tenuti.size() == 1 ? "quel giorno" : "in quei giorni") +
                         " non ha nessuna versione: per scriverlo li' prima " +
                         (v ? "allungare la versione (kzero correggi-corsa-linea --corsa " + di.corsa->code + " --versione " + std::to_string(v->number) + ", \"al: " + ultimo +
                                  "\") o scriverne una (kzero cambia-corsa-linea --corsa " + di.corsa->code + " --dal " + primo + ", \"al: " + ultimo + "\")"
                            : std::string("allungare la versione (kzero correggi-corsa-linea, \"dal: ") + primo + "\")") +
                         ", poi, se non e' uno dei suoi giorni, " + aggiungi + ".";
                }
                for (const auto& [x, g] : altro_tenuti) t += " Nel file " + quale + " " + detti(g) + " fa " + quale_percorso(x.first) + ", nel registro " + quale_percorso(x.second) + ".";
                if (!due_volte_adesso.empty())
                    t += " " + std::string(1, static_cast<char>(quale[0] - 'a' + 'A')) + quale.substr(1) + " gira " + detti(due_volte_adesso) + ", ma per adesso risulta due volte: con il percorso scritto a mano (" +
                         quale_percorso(di.deviazione) + ") e con quello del registro.";
                out.informazioni.push_back(t);
            }
            if (non_toccato) continue;
            std::string giorni = deciso;
            for (const auto& [adesso_fa, g] : doppie)
                giorni += " Nel file " + quale + " girava due volte " + detti(g) + ": adesso " + (adesso_fa == kDueVolte ? std::string("gira ancora due volte") : "una volta sola, e fa " + quale_percorso(adesso_fa)) + ".";
            for (const auto& [x, g] : gia)
                giorni += " Nel file " + quale + (x.first == kFerma ? " era gia' ferma " : " faceva gia' " + quale_percorso(x.first) + " ") + detti(g) +
                          (x.second ? ": le giornate contate seguono il registro, ma per chi viaggia in quei giorni non cambia niente." : ": adesso con il contenuto nuovo.");
            if (!ancora.empty())
                giorni += " Finche' non si riscrive anche il calendario dove quei giorni sono scritti a mano, " + quale + " risulta due volte, con lo stesso percorso, " + detti(ancora) + ".";
            if (resta && giorni.empty()) continue;   // resta tutto: l'ha gia' detto
            if (giorni.empty()) giorni = " Nei giorni scritti a mano " + quale + " fa lo stesso di prima.";
            else if (uguali) giorni += " Negli altri giorni scritti a mano fa lo stesso di prima.";
            out.informazioni.push_back("Attenzione: " + cosa + (resta ? ". Dove il comando cambia qualcosa adesso vale quello del registro delle linee." : ". Adesso vale quello del registro delle linee, e quello che era scritto (anche il motivo) non c'e' piu'.") + giorni);
            continue;
        }
        if (!deciso.empty()) out.informazioni.push_back("Attenzione: " + cosa + "." + deciso);
        const auto date = [](const std::set<Day>& v) {
            std::vector<std::string> x;
            for (Day d : v)
                if (x.size() < 10) x.push_back(data(d));
            return elenco_di(x) + (v.size() > 10 ? " e altri " + std::to_string(v.size() - 10) + " giorni" : std::string());
        };
        std::vector<std::string> come;
        if (!ferma.empty())   // un'interruzione per periodo: mai sopra un giorno in cui nel file la corsa gira
            come.push_back("nel file " + quale + " non gira il " + date(ferma) + ": scriverlo come interruzione (" + interruzioni(ferma) + ")");
        if (!gira.empty()) come.push_back("nel file " + quale + " gira anche il " + date(gira) + percorso(gira) + ": scriverlo come data aggiunta (" + aggiungi + ")");
        persi_di_una_linea = persi_di_una_linea || !di.corsa;
        for (const auto& [x, g] : altro)
            come.push_back("nel file " + detti(g) + " " + quale + " fa " + quale_percorso(x.first) + ", dopo " + (x.second == kDueVolte ? std::string("girerebbe due volte") : "farebbe " + quale_percorso(x.second)));
        persi.push_back(cosa + ". Con questo comando si perderebbe: " + elenco_di(come, "; "));
    }
    if (!persi.empty()) {
        std::vector<std::string> passi;
        bool al_posto = false;
        for (const auto& [corsa, x] : persi_di)   // un comando puo' perdere giorni di piu' corse (un'interruzione, la fine di una linea): ognuna con i suoi passi
            for (std::string& p : passi_della_corsa(*a.trip(corsa), *b.trip(corsa), b, ia, ib, x, comando, al_posto)) passi.push_back(std::move(p));
        if (!passi.empty() && persi_di_una_linea) passi.insert(passi.begin(), "quello che e' detto sopra per la linea");
        out.rifiuto = elenco_di(persi, ". ") + (passi.empty() ? "" : ". Per scrivere quei giorni nel registro: " + elenco_di(passi, "; poi ")) +
                      (al_posto ? ". Non serve ripetere questo comando: e' gia' nei passi" : ". Poi ripetere il comando");
        return out;
    }
    for (const auto& [corsa, x] : tenuti_di) {   // si parte dal pacchetto di dopo: questo comando e' riuscito
        bool al_posto = false;
        if (const std::vector<std::string> passi = passi_della_corsa(*b.trip(corsa), *b.trip(corsa), b, ib, ib, x, {}, al_posto); !passi.empty())
            out.informazioni.push_back("Per scrivere nel registro quei giorni della corsa " + corsa + ": " + elenco_di(passi, "; poi ") + ".");
    }
    return out;
}

DueVolte due_volte(const LineTrip& corsa, const kzero::Index& idx, const std::set<Code>& diversi) {
    DueVolte x;
    std::vector<Code> suoi;
    for (const LineTripVersion& v : corsa.versions) suoi.push_back(v.calendar);
    for (const LineDeviation& d : corsa.deviations) suoi.push_back(d.calendar);
    std::optional<DateRange> tutto = kzero::line_trip_range(corsa);
    for (const Code& c : suoi) {
        const kzero::Calendar* k = idx.calendar(c);
        if (diversi.count(c)) x.calendari.push_back(c);
        if (!k) continue;
        DateRange r = k->range;
        for (const kzero::DayEntry& e : k->added) r = {std::min(r.from, e.day), std::max(r.to, e.day)};
        tutto = tutto ? DateRange{std::min(tutto->from, r.from), std::max(tutto->to, r.to)} : r;
    }
    if (x.calendari.empty() || !tutto) return x;   // tutti come il registro: la regola non fa mai girare la corsa due volte
    for (Day d = tutto->from; d <= tutto->to; ++d)
        if (secondo_i_file(corsa, idx, d).cosa == kDueVolte) x.giorni.push_back(d);
    return x;
}

}  // namespace kzero::api::linee
