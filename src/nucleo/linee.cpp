// K-Zero - le linee (K-045): vedi linee.hpp.
#include "linee.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <stdexcept>

#include "righe_campi.hpp"

namespace kzero {

// --- Codici, calendari, giorni ---------------------------------------------------------------------------------------------

namespace {
std::string codice(const char* prefisso, int n) {
    const std::string c = std::to_string(n);
    return prefisso + std::string(6 - std::min<std::size_t>(6, c.size()), '0') + c;
}
}  // namespace

std::string line_code(int number) { return codice("LN-", number); }
std::string line_trip_code(int number) { return codice("CL-", number); }

std::optional<int> line_code_number(const std::string& prefix, const Code& code) {
    if (code.size() != prefix.size() + 6 || code.rfind(prefix, 0) != 0) return std::nullopt;
    return righe::intero(code.substr(prefix.size()), 999999);
}

std::set<Code> line_calendars(const LineRegister& r) {
    std::set<Code> s;
    for (const ServiceLine& l : r.lines)
        if (!l.calendar.empty()) s.insert(l.calendar);
    for (const LineTrip& t : r.trips) {
        for (const LineTripVersion& v : t.versions)
            if (!v.calendar.empty()) s.insert(v.calendar);
        for (const LineDeviation& d : t.deviations)
            if (!d.calendar.empty()) s.insert(d.calendar);
    }
    return s;
}

Calendar line_version_calendar(const LineTripVersion& v) {
    Calendar c;
    c.code = v.calendar;
    c.base = Ref{v.base, v.src};
    c.range = v.valid;
    c.days = v.days;
    c.src = v.src;
    return c;
}

int line_version_days(const LineTripVersion& v, DateRange within, const Index& idx) {
    const Calendar c = line_version_calendar(v);
    int n = 0;
    for (Day d = std::max(v.valid.from, within.from); d <= std::min(v.valid.to, within.to); ++d) n += calendar_active(c, d, idx) ? 1 : 0;
    return n;
}

const LineTripVersion* line_version_on(const LineTrip& t, Day d) {
    for (const LineTripVersion& v : t.versions)
        if (v.valid.from <= d && d <= v.valid.to) return &v;
    return nullptr;
}

const LineTripVersion* line_version_before(const LineTrip& t, Day d) {
    const LineTripVersion* out = nullptr;
    for (const LineTripVersion& v : t.versions)
        if (v.valid.to < d && (!out || v.valid.to > out->valid.to)) out = &v;
    return out;
}

std::vector<const LineTripVersion*> line_versions_by_date(const LineTrip& t) {
    std::vector<const LineTripVersion*> v;
    for (const LineTripVersion& x : t.versions) v.push_back(&x);
    std::stable_sort(v.begin(), v.end(), [](const LineTripVersion* a, const LineTripVersion* b) { return a->valid.from < b->valid.from; });
    return v;
}

// --- I cambi temporanei (K-046) ---------------------------------------------------------------------------------------------

const LineTripVersion* line_version(const LineTrip& t, int number) {
    for (const LineTripVersion& v : t.versions)
        if (v.number == number) return &v;
    return nullptr;
}

namespace {
template <class T, class Giorno>
std::vector<const T*> per_giorno(const std::vector<T>& v, Giorno giorno) {
    std::vector<const T*> out;
    for (const T& x : v) out.push_back(&x);
    std::stable_sort(out.begin(), out.end(), [&](const T* a, const T* b) { return giorno(*a) < giorno(*b); });
    return out;
}
}  // namespace

std::vector<const LineDeviation*> line_deviations_of(const LineTrip& t, int version) {
    std::vector<const LineDeviation*> v = per_giorno(t.deviations, [](const LineDeviation& d) { return d.from; });
    v.erase(std::remove_if(v.begin(), v.end(), [&](const LineDeviation* d) { return d->version != version; }), v.end());
    return v;
}
std::vector<const LineInterruption*> line_interruptions_by_date(const LineTrip& t) {
    return per_giorno(t.interruptions, [](const LineInterruption& x) { return x.from; });
}
std::vector<const LineExtraDay*> line_extra_days_by_date(const LineTrip& t) {
    return per_giorno(t.extra_days, [](const LineExtraDay& x) { return x.date; });
}

DateRange line_deviation_range(const LineTripVersion& v, const LineDeviation& d) {
    return {std::max(v.valid.from, d.from), d.to ? std::min(v.valid.to, *d.to) : v.valid.to};
}

bool line_deviation_takes(const LineTripVersion& v, const LineDeviation& d, Day day) {
    const DateRange r = line_deviation_range(v, d);
    return d.version == v.number && r.from <= day && day <= r.to && (!d.days || d.days->has(weekday_of(day)));
}

std::optional<Day> line_first_end(const LineRegister& r, const LineTripVersion& v) {
    std::optional<Day> x;
    for (const LinePart& p : v.lines)
        if (const ServiceLine* l = r.line(p.line.code); l && l->end && (!x || l->end->from < *x)) x = l->end->from;
    return x;
}

Day line_version_full_end(const LineRegister& r, const LineTripVersion& v) {
    const std::optional<Day> x = line_first_end(r, v);
    return v.before_line_end && x && v.valid.to == *x - 1 ? std::max(v.valid.to, *v.before_line_end) : v.valid.to;
}

std::optional<Day> line_deviations_meet(const LineDeviation& a, const LineDeviation& b, Day fine) {
    const auto giorno = [](const LineDeviation& d, Day g) { return !d.days || d.days->has(weekday_of(g)); };
    // Il giorno della settimana si ripete ogni 7 giorni: dopo una settimana in comune non cambia piu' niente.
    const Day dal = std::max(a.from, b.from), al = std::min({a.to.value_or(fine), b.to.value_or(fine), fine, dal + 6});
    for (Day d = dal; d <= al; ++d)
        if (giorno(a, d) && giorno(b, d)) return d;
    return std::nullopt;
}

LineTripVersion line_deviation_as_version(const LineTripVersion& v, const LineDeviation& d) {
    LineTripVersion x;
    static_cast<LineTripBody&>(x) = d;
    x.number = v.number;
    x.valid = line_deviation_range(v, d);
    x.mark = d.mark;
    x.edits = d.edits;
    x.base = v.base;
    x.days = d.days ? *d.days : v.days;
    return x;
}

LineDays::LineDays(const LineTrip& t, const Index& idx) : trip_(t), idx_(idx) {
    for (const LineTripVersion& v : t.versions) calendars_.push_back(line_version_calendar(v));
}

LineDay LineDays::on(Day d) const {
    LineDay x;
    x.version = line_version_on(trip_, d);
    for (const LineInterruption& i : trip_.interruptions)
        if (!x.interruption && i.covers(d)) x.interruption = &i;
    for (const LineExtraDay& e : trip_.extra_days)
        if (!x.extra && e.date == d) x.extra = &e;
    if (!x.version) return x;
    x.planned = calendar_active(calendars_[static_cast<std::size_t>(x.version - trip_.versions.data())], d, idx_);
    for (const LineDeviation& y : trip_.deviations)
        if (!x.deviation && line_deviation_takes(*x.version, y, d)) x.deviation = &y;
    return x;
}

std::optional<DateRange> line_trip_range(const LineTrip& t) {
    std::optional<DateRange> r;
    for (const LineTripVersion& v : t.versions) r = r ? DateRange{std::min(r->from, v.valid.from), std::max(r->to, v.valid.to)} : v.valid;
    return r;
}

namespace {
const LineDeviation* deviazione_numero(const LineTrip& t, int n) {
    for (const LineDeviation& d : t.deviations)
        if (d.number == n) return &d;
    return nullptr;
}
// Dei giorni di fila di una deviazione, senza in mezzo un giorno in cui la corsa gira e non la fa.
struct GiorniDiFila {
    std::vector<Day> giorni;
    bool suoi = false;   // nei giorni della settimana e nella versione della deviazione: basta il periodo. Se no ne vogliono una loro
};
}  // namespace

std::vector<LineDeviationStep> line_deviation_steps(const LineTrip& before, const LineTrip& after, const LineRegister& r, const Index& idx,
                                                    const std::map<Day, int>& by_hand, const std::map<Day, int>& lost) {
    using Kind = LineDeviationStep::Kind;
    // Chi fa ogni giorno in cui la corsa girerebbe (0: la versione), con i giorni persi al loro posto. Le interruzioni non contano: la deviazione prende
    // anche quei giorni. Un giorno in cui comincia a girare solo con il comando non fa un pezzo da solo: scritta prima, la deviazione non avrebbe giorni.
    std::map<Day, int> chi;
    const LineDays regola(after, idx), regola_prima(before, idx);
    if (const std::optional<DateRange> tutto = line_trip_range(after))
        for (Day d = tutto->from; d <= tutto->to; ++d)
            if (const LineDay x = regola.on(d); x.would_run() && (lost.count(d) || regola_prima.on(d).would_run())) chi[d] = x.deviation ? x.deviation->number : 0;
    std::vector<int> quali, prendono;   // prima quelle che lasciano dei giorni, poi quelle che li prendono: mai due sullo stesso giorno
    const auto una_volta = [&](std::vector<int>& v, int n) {
        if (n > 0 && std::find(v.begin(), v.end(), n) == v.end()) v.push_back(n);
    };
    for (const auto& [d, n] : lost)
        if (const auto it = chi.find(d); it != chi.end() && it->second != n) {
            una_volta(quali, it->second);
            una_volta(prendono, n);
            it->second = n;
        }
    for (int n : prendono) una_volta(quali, n);

    std::vector<LineDeviationStep> out, resto;
    for (const int n : quali) {
        const LineDeviation* x = deviazione_numero(after, n);   // vuota: il comando la toglie
        if (!deviazione_numero(before, n)) continue;            // scritta da questo comando: nei file non c'e' ancora
        const LineTripVersion* v = x ? line_version(after, x->version) : nullptr;
        const auto suo = [&](Day d) { return x && v->valid.from <= d && d <= v->valid.to && (!x->days || x->days->has(weekday_of(d))); };
        const auto a_mano = [&](Day d) {
            const auto it = by_hand.find(d);
            return it != by_hand.end() && it->second == n;
        };
        // Una deviazione non prende mai un giorno di un'altra, nemmeno uno in cui la corsa non gira (la festa di un'altra che vale solo il martedi'). Una senza
        // giorni scritti comincia al primo giorno di questo tratto o dopo: il giorno preso glielo toglie, e lei comincia dopo.
        const auto libero = [&](Day da, Day a) {
            for (Day d = da; d <= a; ++d)
                for (const LineDeviation& y : after.deviations)
                    if (const LineTripVersion* w = line_version(after, y.version); y.number != n && y.days && w && line_deviation_takes(*w, y, d)) return false;
            return true;
        };
        std::vector<GiorniDiFila> pezzi;
        std::vector<Day> non_suoi;   // giorni che prenderebbe anche lei, ma che fa un altro
        int suoi = -1, altri = -1;   // il pezzo che continua
        for (const auto& [d, q] : chi) {
            int& pezzo = suo(d) ? suoi : altri;
            if (suo(d)) altri = -1;
            if (q != n) {
                if (suo(d)) non_suoi.push_back(d);
                pezzo = -1;
                continue;
            }
            if (pezzo < 0 || !libero(pezzi[static_cast<std::size_t>(pezzo)].giorni.back() + 1, d - 1) ||
                line_version_on(after, d) != line_version_on(after, pezzi[static_cast<std::size_t>(pezzo)].giorni.back())) {
                pezzo = static_cast<int>(pezzi.size());
                pezzi.push_back({{}, suo(d)});
            }
            pezzi[static_cast<std::size_t>(pezzo)].giorni.push_back(d);
        }
        // Piu' di due pezzi, ma sempre gli stessi giorni della settimana: basta scrivere quelli.
        if (x && pezzi.size() > 2) {
            LineDeviation y = *x;
            y.days = Weekdays();
            for (const auto& [d, q] : chi)
                if (q == n) y.days->add(weekday_of(d));
            bool torna = std::all_of(chi.begin(), chi.end(), [&](const auto& c) { return line_deviation_takes(*v, y, c.first) == (c.second == n); });
            for (int i = 0; i < 7; ++i) torna = torna && (!y.days->has(static_cast<Weekday>(i)) || v->days.has(static_cast<Weekday>(i)));
            for (const LineDeviation& z : after.deviations)
                torna = torna && (z.number == n || z.version != x->version || !line_deviations_meet(y, z, line_version_full_end(r, *v)));
            if (torna) {
                out.push_back({Kind::Correct, n, x->from, x->to, y.days, false});
                continue;
            }
        }
        // Il periodo di un pezzo suo: fin dove arriva la deviazione, o fino al giorno prima (o dal giorno dopo) di uno che fa un altro.
        const auto dal = [&](const GiorniDiFila& p) {
            const Day d = p.giorni.front();
            if (x->to && d > *x->to) return d;
            const auto q = std::lower_bound(non_suoi.begin(), non_suoi.end(), d);
            return q != non_suoi.begin() && *(q - 1) >= x->from ? *(q - 1) + 1 : std::min(x->from, d);
        };
        const auto al = [&](const GiorniDiFila& p) -> std::optional<Day> {
            const Day d = p.giorni.back();
            if (d < x->from) return d;
            const auto q = std::upper_bound(non_suoi.begin(), non_suoi.end(), d);
            if (q != non_suoi.end() && (!x->to || *q <= *x->to)) return *q - 1;
            return x->to ? std::optional<Day>(std::max(*x->to, d)) : std::nullopt;
        };
        // Resta la stessa deviazione, con lo stesso codice della corsa, un pezzo dentro il suo periodo: quello con piu' giorni presi a mano, che riscrivendola
        // andrebbero persi, o il primo. Se il suo periodo non ha piu' giorni, il primo pezzo suo.
        const GiorniDiFila* resta = nullptr;
        std::ptrdiff_t quanti = -1;
        for (const GiorniDiFila& p : pezzi) {
            const bool dentro = p.suoi && p.giorni.back() >= x->from && (!x->to || p.giorni.front() <= *x->to);
            const std::ptrdiff_t suoi_a_mano = dentro ? std::count_if(p.giorni.begin(), p.giorni.end(), a_mano) : -1;
            if (p.suoi && (!resta || suoi_a_mano > quanti)) {
                resta = &p;
                quanti = suoi_a_mano;
            }
        }
        // Prima i giorni presi a mano che lei non tiene, poi lei; il resto, che oggi e' ancora suo, dopo tutte.
        for (const GiorniDiFila& p : pezzi) {
            if (&p == resta) continue;
            const std::optional<Weekdays> giorni = p.suoi ? x->days : std::nullopt;
            for (std::size_t i = 0, k = 0; i < p.giorni.size(); i = k) {
                const bool preso = a_mano(p.giorni[i]);
                for (k = i; k < p.giorni.size() && a_mano(p.giorni[k]) == preso;) ++k;
                if (preso) out.push_back({Kind::New, n, p.giorni[i], p.giorni[k - 1], giorni, false});
                else resto.push_back({Kind::New, n, i > 0 ? p.giorni[i - 1] + 1 : dal(p), k < p.giorni.size() ? std::optional<Day>(p.giorni[k] - 1) : al(p), giorni, true});
            }
        }
        if (resta) {
            if (dal(*resta) != x->from || al(*resta) != x->to) out.push_back({Kind::Correct, n, dal(*resta), al(*resta), std::nullopt, false});
        } else if (x) {
            out.push_back({Kind::Remove, n, x->from, x->to, std::nullopt, false});
        }
    }
    out.insert(out.end(), resto.begin(), resto.end());
    return out;
}

// --- I pezzi ------------------------------------------------------------------------------------------------------------------

LinePoint line_point_at(const std::vector<LineStop>& stops, std::size_t i) {
    int volta = 0, tutte = 0;
    for (std::size_t k = 0; k < stops.size(); ++k)
        if (stops[k].place == stops[i].place) {
            ++tutte;
            if (k <= i) ++volta;
        }
    return {stops[i].place, tutte > 1 ? volta : 0};
}

namespace {
// La fermata del passaggio: il luogo e la volta. Mai il solo luogo quando la corsa ci passa piu' volte (un anello).
LinePartFault trova_passaggio(const std::vector<LineStop>& stops, const LinePoint& p, std::size_t& dove) {
    std::vector<std::size_t> quali;
    for (std::size_t i = 0; i < stops.size(); ++i)
        if (stops[i].place == p.place) quali.push_back(i);
    if (quali.empty() || p.occurrence > static_cast<int>(quali.size())) return LinePartFault::PlaceNotOnTrip;
    if (p.occurrence == 0 && quali.size() > 1) return LinePartFault::NeedsOccurrence;
    dove = quali[p.occurrence == 0 ? 0 : static_cast<std::size_t>(p.occurrence - 1)];
    return LinePartFault::None;
}
}  // namespace

LinePartsResolved resolve_line_parts(const LineTripVersion& v) {
    LinePartsResolved out;
    const auto difetto = [&](LinePartFault f, const std::string& luogo) {
        out.fault = f;
        out.place = luogo;
        out.range.clear();
        return out;
    };
    std::set<Code> viste;
    for (const LinePart& p : v.lines)
        if (!viste.insert(p.line.code).second) return difetto(LinePartFault::LineTwice, p.line.code);
    if (v.stops.size() < 2) return out;   // lo dice il contenuto (TooFewStops)
    const std::size_t ultima = v.stops.size() - 1;
    for (const LinePart& p : v.lines) {
        if (p.from.has_value() != p.to.has_value()) return difetto(LinePartFault::OneSided, p.line.code);
        if (!p.from) {
            if (v.lines.size() > 1) return difetto(LinePartFault::Missing, p.line.code);
            out.range.push_back({0, ultima});
            continue;
        }
        std::size_t a = 0, b = 0;
        for (const auto& [punto, dove] : {std::pair<const LinePoint*, std::size_t*>{&*p.from, &a}, {&*p.to, &b}}) {
            const LinePartFault f = trova_passaggio(v.stops, *punto, *dove);
            if (f != LinePartFault::None) return difetto(f, punto->place + (punto->occurrence ? "/" + std::to_string(punto->occurrence) : ""));
            if (v.stops[*dove].transit) return difetto(LinePartFault::AtTransit, punto->place);
        }
        if (b <= a) return difetto(LinePartFault::Reversed, p.line.code);
        out.range.push_back({a, b});
    }
    // Ogni tratto (da una fermata alla dopo) in un pezzo, e in uno solo.
    std::vector<int> quanti(ultima, 0);
    for (const auto& [a, b] : out.range)
        for (std::size_t i = a; i < b; ++i) ++quanti[i];
    for (std::size_t i = 0; i < ultima; ++i) {
        if (quanti[i] > 1) return difetto(LinePartFault::Overlap, v.stops[i].place);
        if (quanti[i] == 0) return difetto(LinePartFault::Gap, v.stops[i].place);
    }
    return out;
}

// --- Il contenuto che torna -----------------------------------------------------------------------------------------------------

namespace {

// Il calendario e' del registro delle linee, o ci arriva seguendo la base e i calendari aggiunti o tolti?
bool arriva_a(const Code& calendario, const std::set<Code>& delle_linee, const Index& idx) {
    std::set<Code> visti;
    std::vector<Code> da_vedere{calendario};
    while (!da_vedere.empty()) {
        const Code c = da_vedere.back();
        da_vedere.pop_back();
        if (delle_linee.count(c)) return true;
        if (!visti.insert(c).second) continue;
        const Calendar* k = idx.calendar(c);
        if (!k) continue;
        if (k->base) da_vedere.push_back(k->base->code);
        for (const auto* x : {&k->adds, &k->removes})
            for (const CalendarLink& l : *x)
                if (l.kind == CalendarLinkKind::Calendar) da_vedere.push_back(l.ref.code);
    }
    return false;
}

}  // namespace

LineContent line_content_fault(const LineTripVersion& v, const LineRegister& r, const Index& idx) {
    LineContent out;
    const auto ferma = [&](LineContentFault f, int stop = -1, std::string detail = std::string()) {
        out.fault = f;
        out.stop = stop;
        out.detail = std::move(detail);
        return out;
    };
    if (v.valid.to < v.valid.from) return ferma(LineContentFault::PeriodReversed);
    if (v.stops.size() < 2) return ferma(LineContentFault::TooFewStops);
    for (std::size_t i = 0; i < v.stops.size(); ++i) {
        const LineStop& s = v.stops[i];
        const int n = static_cast<int>(i);
        const Place* pl = idx.place(s.place);
        if (!pl) return ferma(LineContentFault::PlaceUnknown, n, s.place);
        if (pl->is_private) return ferma(LineContentFault::PlacePrivate, n, s.place);
        if (s.transit && (i == 0 || i + 1 == v.stops.size())) return ferma(LineContentFault::TransitAtEnds, n);
        if (s.transit && s.departure) return ferma(LineContentFault::TransitDeparture, n);
        if (s.departure && *s.departure < s.time) return ferma(LineContentFault::DepartureBefore, n);
        if (i == 0 && (s.loaded_km || s.empty_km)) return ferma(LineContentFault::KmOnFirstStop, n);
        if (i > 0 && s.place == v.stops[i - 1].place) return ferma(LineContentFault::SamePlaceTwice, n);
        if (i > 0 && s.time < v.stops[i - 1].leaves()) return ferma(LineContentFault::TimeBackwards, n);
    }
    if (arriva_a(v.base, line_calendars(r), idx)) return ferma(LineContentFault::BaseFromLines, -1, v.base);
    if (!idx.calendar(v.base)) return ferma(LineContentFault::BaseUnknown, -1, v.base);
    if (v.days.empty()) return ferma(LineContentFault::NoWeekdays);
    for (const LinePart& p : v.lines)
        if (!r.line(p.line.code)) return ferma(LineContentFault::LineUnknown, -1, p.line.code);
    out.parts = resolve_line_parts(v);
    if (out.parts.fault != LinePartFault::None) return ferma(LineContentFault::Parts);
    std::set<Code> aziende;
    for (const LinePart& p : v.lines)
        if (const Contract* c = idx.contract(r.line(p.line.code)->contract.code)) aziende.insert(c->company.code);
    if (aziende.size() > 1) return ferma(LineContentFault::DifferentCompanies);
    // Le coincidenze, con le regole di K-CTR-028 ... 030 (controlli.cpp): sono errori che fermano la giornata.
    for (const Connection& c : v.connections) {
        const LineStop* prima = nullptr;
        const LineStop* ultima = nullptr;
        for (const LineStop& s : v.stops)
            if (s.place == c.place.code) {
                if (!prima) prima = &s;
                ultima = &s;
            }
        if (!prima) return ferma(LineContentFault::ConnectionNotOnTrip, -1, c.place.code);
        if (c.kind == ConnectionKind::WaitArrival && prima->leaves() < c.time) return ferma(LineContentFault::ConnectionWait, -1, c.place.code);
        if (c.kind == ConnectionKind::GuaranteeDeparture && ultima->time > c.time)
            return ferma(LineContentFault::ConnectionGuarantee, -1, c.place.code);
    }
    return out;
}

// --- I km ------------------------------------------------------------------------------------------------------------------------

namespace {
bool righe_complete(const LineTripVersion& v) {
    for (std::size_t i = 1; i < v.stops.size(); ++i)
        if (!v.stops[i].loaded_km && !v.stops[i].empty_km) return false;
    return v.stops.size() >= 2;
}
LineKm km_di_una_specie(const LineTripVersion& v, const std::optional<double>& totale, std::optional<double> LineStop::*campo) {
    if (totale) return {LineKm::From::Total, *totale};
    if (!righe_complete(v)) return {};
    double t = 0;
    for (std::size_t i = 1; i < v.stops.size(); ++i) t += (v.stops[i].*campo).value_or(0.0);
    return {LineKm::From::Rows, righe::tre_decimali(t)};
}
}  // namespace

LineKm line_loaded_km(const LineTripVersion& v) { return km_di_una_specie(v, v.total_loaded_km, &LineStop::loaded_km); }
LineKm line_empty_km(const LineTripVersion& v) { return km_di_una_specie(v, v.total_empty_km, &LineStop::empty_km); }

// --- L'ingresso standard ----------------------------------------------------------------------------------------------------------

bool LineInput::any_trip() const {
    return trip_name || trip_external || from || to || lines || base || days || stops || !edits.empty() || totals_set || connections || display_text ||
           note;
}
bool LineInput::empty() const { return !name && !lot_set && !external && !any_trip(); }

namespace {

using namespace righe;

constexpr std::size_t kTestoMassimo = 300, kNotaMassima = 2000;   // come le definizioni "testo" e "nota" dello schema (qui in byte)
bool testo_ok(const std::string& t) { return !t.empty() && t.size() <= kTestoMassimo; }

// LUOGO[/VOLTA]
std::optional<LinePoint> passaggio_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    if (p.size() > 2 || !codice_ok(p[0])) return std::nullopt;
    LinePoint r{p[0], 0};
    if (p.size() == 2) {
        const auto v = intero(p[1], 100);
        if (!v || *v < 1) return std::nullopt;
        r.occurrence = *v;
    }
    return r;
}
// HH:MM / LUOGO [/ parte HH:MM] [/ transito] [/ km N] [/ km vuoti N]
std::optional<LineStop> fermata_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    if (p.size() < 2) return std::nullopt;
    LineStop f;
    const auto ora = ora_di(p[0]);
    if (!ora || !codice_ok(p[1])) return std::nullopt;
    f.time = *ora;
    f.place = p[1];
    std::set<std::string> visti;
    for (std::size_t i = 2; i < p.size(); ++i) {
        const std::vector<std::string> w = parole(minuscolo(p[i]));
        if (w.size() == 2 && w[0] == "parte") {
            const auto m = ora_di(w[1]);
            if (!m || !visti.insert("parte").second) return std::nullopt;
            f.departure = *m;
        } else if (w.size() == 1 && w[0] == "transito") {
            if (!visti.insert("transito").second) return std::nullopt;
            f.transit = true;
        } else if (w.size() == 2 && w[0] == "km") {
            const auto n = km_di(w[1]);
            if (!n || !visti.insert("km").second) return std::nullopt;
            f.loaded_km = *n;
        } else if (w.size() == 3 && w[0] == "km" && w[1] == "vuoti") {
            const auto n = km_di(w[2]);
            if (!n || !visti.insert("vuoti").second) return std::nullopt;
            f.empty_km = *n;
        } else {
            return std::nullopt;
        }
    }
    return f;
}
// SISTEMA / TIPO / CODICE
std::optional<ExternalCode> esterno_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    if (p.size() != 3 || !testo_ok(p[0]) || !testo_ok(p[1]) || !testo_ok(p[2])) return std::nullopt;
    return ExternalCode{p[0], p[1], p[2]};
}
// LN-000001 [/ da LUOGO[/VOLTA] / a LUOGO[/VOLTA]]: le parti cominciano con "da " e "a ", la volta resta attaccata al suo luogo.
std::optional<LinePart> linea_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    LinePart x;
    if (p.empty() || !codice_ok(p[0])) return std::nullopt;
    x.line = Ref{p[0], {}};
    for (std::size_t i = 1; i < p.size(); ++i) {
        const std::vector<std::string> w = parole(p[i]);
        if (w.size() != 2) return std::nullopt;
        const std::string quale = minuscolo(w[0]);
        std::string rif = w[1];
        // La volta: un pezzo dopo fatto di sole cifre.
        if (i + 1 < p.size() && intero(p[i + 1], 100)) rif += "/" + p[++i];
        const auto r = passaggio_di(rif);
        if (!r) return std::nullopt;
        std::optional<LinePoint>* dove = quale == "da" ? &x.from : quale == "a" ? &x.to : nullptr;
        if (!dove || *dove) return std::nullopt;
        *dove = *r;
    }
    return x;
}
// LUOGO / aspettare_arrivo|garantire_partenza HH:MM / servizio esterno
std::optional<Connection> coincidenza_di(const std::string& t) {
    const std::size_t a = t.find('/');
    const std::size_t b = a == std::string::npos ? a : t.find('/', a + 1);
    if (b == std::string::npos) return std::nullopt;
    Connection c;
    const std::string luogo = pulito(t.substr(0, a));
    const std::vector<std::string> w = parole(minuscolo(t.substr(a + 1, b - a - 1)));
    c.external_service = pulito(t.substr(b + 1));
    if (!codice_ok(luogo) || w.size() != 2 || !testo_ok(c.external_service)) return std::nullopt;
    c.place = Ref{luogo, {}};
    if (w[0] == "aspettare_arrivo") c.kind = ConnectionKind::WaitArrival;
    else if (w[0] == "garantire_partenza") c.kind = ConnectionKind::GuaranteeDeparture;
    else return std::nullopt;
    const auto m = ora_di(w[1]);
    if (!m) return std::nullopt;
    c.time = *m;
    return c;
}

const std::set<std::string>& campi_del_modo(LineInputMode m) {
    static const std::set<std::string> versione = {"linea",     "calendario", "giorni",        "fermata",       "km totali", "coincidenza",
                                                   "testo esposto", "nota",   "dal",           "al"};
    static const std::set<std::string> pezzi = {"togli fermata", "aggiungi fermata", "sposta fermata", "orario", "parte", "transito", "km"};
    const auto con = [](std::set<std::string> a, std::initializer_list<const char*> b) {
        for (const char* x : b) a.insert(x);
        return a;
    };
    const auto senza = [](std::set<std::string> a, std::initializer_list<const char*> b) {
        for (const char* x : b) a.erase(x);
        return a;
    };
    static const std::set<std::string> versione_e_pezzi = [] {
        std::set<std::string> x = versione;
        x.insert(pezzi.begin(), pezzi.end());
        return x;
    }();
    static const std::set<std::string> nuova_linea =
        con(senza(versione, {"linea"}), {"nome", "lotto", "codice esterno", "corsa", "codice esterno corsa"});
    static const std::set<std::string> nuova_corsa = con(versione, {"corsa", "codice esterno corsa"});
    static const std::set<std::string> cambia = senza(versione_e_pezzi, {"dal"});
    static const std::set<std::string> corsa = {"corsa", "codice esterno corsa"};
    static const std::set<std::string> linea = {"nome", "lotto", "codice esterno"};
    static const std::set<std::string> lotto = {"nome", "nota"};
    static const std::set<std::string> deviazione = con(senza(versione_e_pezzi, {"calendario", "dal", "al"}), {"motivo"});
    static const std::set<std::string> deviazione_corretta = con(deviazione, {"dal", "al"});
    static const std::set<std::string> motivo = {"motivo"};
    static const std::set<std::string> conferma = {"confermata da", "confermata il"};   // K-048
    static const std::set<std::string> interruzione_nuova = con(conferma, {"motivo", "come si vede", "orario autista", "senza corse"});
    static const std::set<std::string> interruzione_corretta = con(interruzione_nuova, {"dal", "al", "decisa da"});
    switch (m) {
        case LineInputMode::NewLine: return nuova_linea;
        case LineInputMode::NewTrip: return nuova_corsa;
        case LineInputMode::ChangeTrip: return cambia;
        case LineInputMode::CorrectVersion: return versione_e_pezzi;
        case LineInputMode::CorrectTrip: return corsa;
        case LineInputMode::CorrectLine: return linea;
        case LineInputMode::NewDeviation: return deviazione;
        case LineInputMode::CorrectDeviation: return deviazione_corretta;
        case LineInputMode::NewInterruption: return interruzione_nuova;
        case LineInputMode::Confirmation: return conferma;
        case LineInputMode::ExtraDays: return motivo;
        case LineInputMode::CorrectInterruption: return interruzione_corretta;
        case LineInputMode::Lot: break;
    }
    return lotto;
}

}  // namespace

std::optional<LineStopBy> line_stop_by(const std::string& text) {
    if (text == "committente") return LineStopBy::Client;
    if (text == "azienda") return LineStopBy::Company;
    if (text == "causa_esterna" || text == "causa esterna") return LineStopBy::External;
    return std::nullopt;
}

LineInput parse_line_input(const std::vector<std::string>& rows, LineInputMode mode) {
    LineInput in;
    int n = 0;
    const auto sbagliata = [&](LineInputFault f, const std::string& campo) {
        in.fault = f;
        in.field = campo;
        in.line = n;
        return in;
    };
    const std::set<std::string>& ammessi = campi_del_modo(mode);
    std::set<std::string> visti;
    for (const std::string& riga : rows) {
        ++n;
        const std::size_t due = riga.find(':');
        if (due == std::string::npos) return sbagliata(LineInputFault::UnknownField, pulito(riga));
        const std::string originale = pulito(riga.substr(0, due));
        std::string campo = minuscolo(originale);
        const std::string valore = pulito(riga.substr(due + 1));
        const auto male = [&] { return sbagliata(LineInputFault::BadValue, campo); };
        // "aggiungi fermata dopo RIF: ..." e "aggiungi fermata prima RIF: ...".
        std::string aggiunta;
        if (campo.rfind("aggiungi fermata ", 0) == 0) {
            aggiunta = campo;
            campo = "aggiungi fermata";
        }
        if (!ammessi.count(campo)) return sbagliata(LineInputFault::UnknownField, aggiunta.empty() ? campo : aggiunta);
        // I campi con piu' righe; "nessuno" o "nessuna" da solo toglie tutto.
        if (campo == "fermata") {
            const auto f = fermata_di(valore);
            if (!f) return male();
            if (!in.stops) in.stops.emplace();
            in.stops->push_back(*f);
            continue;
        }
        if (campo == "linea") {
            const auto x = linea_di(valore);
            if (!x) return male();
            if (!in.lines) in.lines.emplace();
            in.lines->push_back(*x);
            continue;
        }
        if (campo == "codice esterno" || campo == "codice esterno corsa") {
            auto& v = campo == "codice esterno" ? in.external : in.trip_external;
            if (minuscolo(valore) == "nessuno") {
                if (v) return sbagliata(LineInputFault::RepeatedField, campo);
                v.emplace();
                visti.insert(campo + " nessuno");
                continue;
            }
            const auto x = esterno_di(valore);
            if (!x) return male();
            if (visti.count(campo + " nessuno")) return sbagliata(LineInputFault::RepeatedField, campo);
            if (!v) v.emplace();
            v->push_back(*x);
            continue;
        }
        if (campo == "coincidenza") {
            if (minuscolo(valore) == "nessuna") {
                if (in.connections) return sbagliata(LineInputFault::RepeatedField, campo);
                in.connections.emplace();
                visti.insert("coincidenza nessuna");
                continue;
            }
            const auto x = coincidenza_di(valore);
            if (!x) return male();
            if (visti.count("coincidenza nessuna")) return sbagliata(LineInputFault::RepeatedField, campo);
            if (!in.connections) in.connections.emplace();
            in.connections->push_back(*x);
            continue;
        }
        // Le modifiche a pezzi delle fermate.
        const auto modifica = [&](LineStopEdit e) {
            e.line = n;
            in.edits.push_back(std::move(e));
        };
        if (campo == "togli fermata") {
            const auto r = passaggio_di(valore);
            if (!r) return male();
            LineStopEdit e;
            e.kind = LineStopEdit::Kind::Remove;
            e.ref = *r;
            modifica(e);
            continue;
        }
        if (campo == "aggiungi fermata") {
            const std::vector<std::string> w = parole(originale);   // con le maiuscole come scritte (i codici le contano)
            const std::string dove = w.size() == 4 ? minuscolo(w[2]) : std::string();
            if (dove != "dopo" && dove != "prima") return sbagliata(LineInputFault::UnknownField, aggiunta.empty() ? campo : aggiunta);
            const auto r = passaggio_di(w[3]);
            const auto f = fermata_di(valore);
            if (!r || !f) return male();
            LineStopEdit e;
            e.kind = dove == "dopo" ? LineStopEdit::Kind::AddAfter : LineStopEdit::Kind::AddBefore;
            e.target = *r;
            e.stop = *f;
            modifica(e);
            continue;
        }
        if (campo == "sposta fermata") {
            const std::vector<std::string> w = parole(valore);
            const std::string dove = w.size() == 3 ? minuscolo(w[1]) : std::string();
            if (dove != "dopo" && dove != "prima") return male();
            const auto a = passaggio_di(w[0]), b = passaggio_di(w[2]);
            if (!a || !b) return male();
            LineStopEdit e;
            e.kind = dove == "dopo" ? LineStopEdit::Kind::MoveAfter : LineStopEdit::Kind::MoveBefore;
            e.ref = *a;
            e.target = *b;
            modifica(e);
            continue;
        }
        if (campo == "orario" || campo == "parte" || campo == "transito") {
            const std::vector<std::string> w = parole(valore);
            const auto r = w.size() == 2 ? passaggio_di(w[0]) : std::nullopt;
            if (!r) return male();
            LineStopEdit e;
            e.ref = *r;
            if (campo == "transito") {
                const std::string m = minuscolo(w[1]);
                if (m != "si" && m != "no") return male();
                e.kind = LineStopEdit::Kind::Transit;
                e.transit = m == "si";
            } else {
                const auto t = ora_di(w[1]);
                const bool togli = campo == "parte" && w[1] == "-";
                if (!t && !togli) return male();
                e.kind = campo == "orario" ? LineStopEdit::Kind::Time : LineStopEdit::Kind::Departure;
                if (campo == "orario") e.time = *t;
                else e.departure = t;
            }
            modifica(e);
            continue;
        }
        if (campo == "km") {
            const std::vector<std::string> w = parole(valore);
            const auto r = w.size() == 3 ? passaggio_di(w[0]) : std::nullopt;
            const std::string quali = w.size() == 3 ? minuscolo(w[1]) : std::string();
            if (!r || (quali != "pieni" && quali != "vuoti")) return male();
            LineStopEdit e;
            e.kind = quali == "pieni" ? LineStopEdit::Kind::LoadedKm : LineStopEdit::Kind::EmptyKm;
            e.ref = *r;
            if (w[2] != "-") {
                e.km = km_di(w[2]);
                if (!e.km) return male();
            }
            modifica(e);
            continue;
        }
        // I campi scritti una volta sola.
        if (!visti.insert(campo).second) return sbagliata(LineInputFault::RepeatedField, campo);
        if (campo == "nome") {
            if (!testo_ok(valore)) return male();
            in.name = valore;
        } else if (campo == "corsa") {
            if (!testo_ok(valore)) return male();
            in.trip_name = valore;
        } else if (campo == "lotto") {
            in.lot_set = true;
            if (minuscolo(valore) != "nessuno") {
                if (!codice_ok(valore)) return male();
                in.lot = valore;
            }
        } else if (campo == "motivo") {
            if (!testo_ok(valore)) return male();
            in.reason = valore;
        } else if (campo == "confermata da") {   // K-048
            if (!testo_ok(valore)) return male();
            in.confirmed_from = valore;
        } else if (campo == "confermata il") {
            const std::size_t spazio = valore.find(' ');
            const auto d = day_from_text(valore.substr(0, spazio));
            const auto o = spazio == std::string::npos ? std::nullopt : ora_di(pulito(valore.substr(spazio)));
            if (!d || !o || *o >= 1440) return male();
            in.confirmed_when = {*d, *o};
        } else if (campo == "come si vede" || campo == "orario autista" || campo == "senza corse") {
            const std::string v = minuscolo(valore);
            const bool azienda = v == "dell'azienda";
            if (campo == "come si vede") {
                in.view_set = true;
                if (v == "resta" || v == "tolta") in.choices.view = v == "tolta" ? CancelledView::Removed : CancelledView::Stays;
                else if (!azienda) return male();
            } else if (campo == "orario autista") {
                in.hours_set = true;
                if (v == "solito" || v == "dopo") in.choices.hours = v == "dopo" ? CancelledHours::Later : CancelledHours::Usual;
                else if (!azienda) return male();
            } else {
                in.no_trips_set = true;
                if (v == "viene" || v == "non viene" || v == "non_viene") in.choices.no_trips = v == "viene" ? NoTripsDay::Comes : NoTripsDay::StaysHome;
                else if (!azienda) return male();
            }
        } else if (campo == "decisa da") {
            in.by = line_stop_by(minuscolo(valore));
            if (!in.by) return male();
        } else if (campo == "al" && minuscolo(valore) == "aperta" && (mode == LineInputMode::CorrectDeviation || mode == LineInputMode::CorrectInterruption)) {
            in.to_open = true;
        } else if (campo == "giorni" && minuscolo(valore) == "della versione" && mode == LineInputMode::CorrectDeviation) {
            in.days_of_version = true;
        } else if (campo == "dal" || campo == "al") {
            const auto d = day_from_text(valore);
            if (!d) return male();
            (campo == "dal" ? in.from : in.to) = *d;
        } else if (campo == "calendario") {
            if (!codice_ok(valore)) return male();
            in.base = valore;
        } else if (campo == "giorni") {
            Weekdays w;
            if (minuscolo(valore) == "tutti") {
                for (int i = 0; i < 7; ++i) w.add(static_cast<Weekday>(i));
            } else {
                for (const std::string& g : dividi(valore, ',')) {
                    const auto x = giorno_di(g);
                    if (!x || w.has(*x)) return male();
                    w.add(*x);
                }
            }
            in.days = w;
        } else if (campo == "km totali") {
            // "pieni N", "vuoti N", tutti e due separati da "/", o "non scritti". Quello che non e' scritto resta "non scritto".
            in.totals_set = true;
            if (minuscolo(valore) != "non scritti")
                for (const std::string& x : dividi(valore, '/')) {
                    const std::vector<std::string> w = parole(minuscolo(x));
                    const auto k = w.size() == 2 ? km_di(w[1]) : std::nullopt;
                    std::optional<double>* dove = !k ? nullptr : w[0] == "pieni" ? &in.total_loaded : w[0] == "vuoti" ? &in.total_empty : nullptr;
                    if (!dove || *dove) return male();
                    *dove = *k;
                }
        } else if (campo == "testo esposto") {
            if (valore.size() > kTestoMassimo) return male();
            in.display_text = valore;
        } else {   // nota
            if (valore.size() > kNotaMassima) return male();
            in.note = valore;
        }
    }
    if (in.stops && !in.edits.empty()) {
        n = in.edits.front().line;
        return sbagliata(LineInputFault::StopsAndEdits, "fermata");
    }
    return in;
}

// --- Le righe nella versione ---------------------------------------------------------------------------------------------------------

namespace {

bool stesse_fermate(const std::vector<LineStop>& a, const std::vector<LineStop>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].place != b[i].place) return false;
    return true;
}
bool stesso_punto(const std::optional<LinePoint>& a, const std::optional<LinePoint>& b) {
    return a.has_value() == b.has_value() && (!a || (a->place == b->place && a->occurrence == b->occurrence));
}
bool stessi_pezzi(const std::vector<LinePart>& a, const std::vector<LinePart>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].line.code != b[i].line.code || !stesso_punto(a[i].from, b[i].from) || !stesso_punto(a[i].to, b[i].to)) return false;
    return true;
}
bool stesse_coincidenze(const std::vector<Connection>& a, const std::vector<Connection>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].place.code != b[i].place.code || a[i].external_service != b[i].external_service || a[i].time != b[i].time || a[i].kind != b[i].kind)
            return false;
    return true;
}
bool stessi_giorni(const Weekdays& a, const Weekdays& b) {
    for (int i = 0; i < 7; ++i)
        if (a.has(static_cast<Weekday>(i)) != b.has(static_cast<Weekday>(i))) return false;
    return true;
}

// I pezzi come si scrivono: in ordine lungo la corsa, la volta solo se serve, e un pezzo solo che e' tutta la corsa senza "da" e "a".
void pezzi_in_ordine(LineTripVersion& v, const std::vector<std::pair<std::size_t, std::size_t>>& range) {
    std::vector<std::size_t> ordine;
    for (std::size_t i = 0; i < v.lines.size(); ++i) ordine.push_back(i);
    std::stable_sort(ordine.begin(), ordine.end(), [&](std::size_t a, std::size_t b) { return range[a].first < range[b].first; });
    std::vector<LinePart> nuovi;
    for (std::size_t i : ordine) {
        LinePart p = v.lines[i];
        if (v.lines.size() == 1) {
            p.from.reset();
            p.to.reset();
        } else {
            p.from = line_point_at(v.stops, range[i].first);
            p.to = line_point_at(v.stops, range[i].second);
        }
        nuovi.push_back(std::move(p));
    }
    v.lines = std::move(nuovi);
}

struct Riga {
    LineStop stop;
    bool tolta = false;
    int id = 0;      // il numero della fermata di prima; da kNuova in su: aggiunta adesso
};
constexpr int kNuova = 1000000;

}  // namespace

LineApply apply_line_input(LineTripVersion& v, const LineInput& in, bool from_zero, const LineRegister& r, const Index& idx) {
    LineApply out;
    LineTripVersion nuova = v;
    const auto rifiuta = [&](LineApply::Refusal x, const std::string& detail, int line = 0) {
        out.refusal = x;
        out.detail = detail;
        out.line = line;
        return out;
    };
    const auto cosa = [&](const char* c) { out.what.push_back(c); };
    if (from_zero)
        for (const auto& [c_e, campo] : {std::pair<bool, const char*>{in.lines || !v.lines.empty(), "linea"}, {in.base.has_value(), "calendario"},
                                         {in.days.has_value(), "giorni"}, {in.stops.has_value(), "fermata"}})
            if (!c_e) return rifiuta(LineApply::Refusal::MissingField, campo);

    // Le fermate: tutte ("fermata: ...") oppure a pezzi. I pezzi delle linee seguono il loro passaggio, non il testo.
    const std::vector<LineStop> prima = nuova.stops;
    const LinePartsResolved pezzi_prima = resolve_line_parts(nuova);
    const bool con_pezzi = nuova.lines.size() > 1;
    std::vector<int> id_dopo;   // per ogni fermata nuova, il numero di quella di prima (kNuova: aggiunta)
    if (in.stops) {
        nuova.stops = *in.stops;
        if (con_pezzi && !in.lines && !stesse_fermate(prima, nuova.stops)) return rifiuta(LineApply::Refusal::PartsNeeded, std::string());
        for (std::size_t i = 0; i < nuova.stops.size(); ++i) id_dopo.push_back(static_cast<int>(i));
    } else {
        std::vector<Riga> righe;
        for (std::size_t i = 0; i < prima.size(); ++i) righe.push_back({prima[i], false, static_cast<int>(i)});
        // I riferimenti LUOGO[/VOLTA] sono sempre alle fermate com'erano prima del comando.
        const auto trova = [&](const LinePoint& p, int line, int& id) -> bool {
            std::size_t dove = 0;
            const LinePartFault f = trova_passaggio(prima, p, dove);
            if (f != LinePartFault::None) {
                rifiuta(f == LinePartFault::NeedsOccurrence ? LineApply::Refusal::StopRefAmbiguous : LineApply::Refusal::StopRefUnknown,
                        p.place + (p.occurrence ? "/" + std::to_string(p.occurrence) : ""), line);
                return false;
            }
            id = static_cast<int>(dove);
            return true;
        };
        const auto posizione = [&](int id) {
            std::size_t i = 0;
            while (i < righe.size() && righe[i].id != id) ++i;
            return i;
        };
        std::map<int, std::set<std::string>> toccate;
        const auto tocca = [&](int id, const std::string& c, int line) -> bool {
            if (toccate[id].count("togli") || (c == "togli" && !toccate[id].empty()) || !toccate[id].insert(c).second) {
                rifiuta(LineApply::Refusal::StopEditConflict, prima[static_cast<std::size_t>(id)].place, line);
                return false;
            }
            return true;
        };
        int prossima = kNuova;
        for (const LineStopEdit& e : in.edits) {
            int id = 0, dove = 0;
            switch (e.kind) {
                case LineStopEdit::Kind::Remove:
                    if (!trova(e.ref, e.line, id) || !tocca(id, "togli", e.line)) return out;
                    righe[posizione(id)].tolta = true;
                    break;
                case LineStopEdit::Kind::Time:
                case LineStopEdit::Kind::Departure:
                case LineStopEdit::Kind::Transit:
                case LineStopEdit::Kind::LoadedKm:
                case LineStopEdit::Kind::EmptyKm: {
                    if (!trova(e.ref, e.line, id) || !tocca(id, std::to_string(static_cast<int>(e.kind)), e.line)) return out;
                    LineStop& s = righe[posizione(id)].stop;
                    if (e.kind == LineStopEdit::Kind::Time) s.time = e.time;
                    if (e.kind == LineStopEdit::Kind::Departure) s.departure = e.departure;
                    if (e.kind == LineStopEdit::Kind::Transit) s.transit = e.transit;
                    if (e.kind == LineStopEdit::Kind::LoadedKm) s.loaded_km = e.km;
                    if (e.kind == LineStopEdit::Kind::EmptyKm) s.empty_km = e.km;
                    break;
                }
                case LineStopEdit::Kind::MoveAfter:
                case LineStopEdit::Kind::MoveBefore: {
                    if (!trova(e.ref, e.line, id) || !trova(e.target, e.line, dove) || !tocca(id, "sposta", e.line)) return out;
                    if (id == dove || toccate[dove].count("togli")) return rifiuta(LineApply::Refusal::StopEditConflict, e.target.place, e.line);
                    const Riga x = righe[posizione(id)];
                    righe.erase(righe.begin() + static_cast<std::ptrdiff_t>(posizione(id)));
                    const std::size_t p = posizione(dove) + (e.kind == LineStopEdit::Kind::MoveAfter ? 1 : 0);
                    righe.insert(righe.begin() + static_cast<std::ptrdiff_t>(p), x);
                    break;
                }
                case LineStopEdit::Kind::AddAfter:
                case LineStopEdit::Kind::AddBefore: {
                    if (!trova(e.target, e.line, dove)) return out;
                    if (toccate[dove].count("togli")) return rifiuta(LineApply::Refusal::StopEditConflict, e.target.place, e.line);
                    std::size_t p = posizione(dove);
                    if (e.kind == LineStopEdit::Kind::AddAfter) {
                        ++p;   // dopo quelle gia' aggiunte dopo la stessa fermata, nell'ordine delle righe
                        while (p < righe.size() && righe[p].id >= kNuova) ++p;
                    }
                    righe.insert(righe.begin() + static_cast<std::ptrdiff_t>(p), Riga{e.stop, false, prossima++});
                    break;
                }
            }
        }
        nuova.stops.clear();
        for (const Riga& x : righe)
            if (!x.tolta) {
                nuova.stops.push_back(x.stop);
                id_dopo.push_back(x.id);
            }
    }
    if (!from_zero) {
        const std::vector<LineStop>& a = prima;
        const std::vector<LineStop>& b = nuova.stops;
        if (!stesse_fermate(a, b)) {
            cosa("fermate");
            out.stops_changed = true;
        } else {
            bool orari = false, transiti = false, km = false;
            for (std::size_t i = 0; i < a.size(); ++i) {
                orari = orari || a[i].time != b[i].time || a[i].departure != b[i].departure;
                transiti = transiti || a[i].transit != b[i].transit;
                km = km || a[i].loaded_km != b[i].loaded_km || a[i].empty_km != b[i].empty_km;
            }
            if (orari) cosa("orari");
            if (transiti) cosa("transiti");
            if (km) cosa("km");
        }
    }

    // Le linee e i loro pezzi.
    if (in.lines) {
        nuova.lines = *in.lines;
    } else if (con_pezzi && pezzi_prima.fault == LinePartFault::None) {
        const auto dove_adesso = [&](std::size_t id) -> std::optional<std::size_t> {
            for (std::size_t i = 0; i < id_dopo.size(); ++i)
                if (id_dopo[i] == static_cast<int>(id)) return i;
            return std::nullopt;
        };
        for (std::size_t i = 0; i < nuova.lines.size(); ++i) {
            const auto a = dove_adesso(pezzi_prima.range[i].first), b = dove_adesso(pezzi_prima.range[i].second);
            if (!a || !b)
                return rifiuta(LineApply::Refusal::PartStopRemoved, prima[!a ? pezzi_prima.range[i].first : pezzi_prima.range[i].second].place);
            nuova.lines[i].from = line_point_at(nuova.stops, *a);
            nuova.lines[i].to = line_point_at(nuova.stops, *b);
        }
    }
    if (in.base) nuova.base = *in.base;
    if (in.days) nuova.days = *in.days;
    if (in.totals_set) {
        nuova.total_loaded_km = in.total_loaded;
        nuova.total_empty_km = in.total_empty;
    }
    if (in.connections) nuova.connections = *in.connections;
    if (in.display_text) nuova.display_text = *in.display_text;
    if (in.note) nuova.note = *in.note;

    const LineContent c = line_content_fault(nuova, r, idx);
    if (c.fault != LineContentFault::None) {
        out.content = c;
        out.stops = nuova.stops;
        return rifiuta(LineApply::Refusal::Content, c.detail);
    }
    pezzi_in_ordine(nuova, c.parts.range);
    if (!from_zero) {
        if (!stessi_pezzi(v.lines, nuova.lines)) cosa("linee");
        if (nuova.base != v.base) cosa("calendario");
        if (!stessi_giorni(nuova.days, v.days)) cosa("giorni");
        if (nuova.total_loaded_km != v.total_loaded_km || nuova.total_empty_km != v.total_empty_km) cosa("km_totali");
        if (!stesse_coincidenze(nuova.connections, v.connections)) cosa("coincidenze");
        if (nuova.display_text != v.display_text) cosa("testo_esposto");
        if (nuova.note != v.note) cosa("nota");
    }
    v = std::move(nuova);
    return out;
}

// --- Controlli ---------------------------------------------------------------------------------------------------------------------

namespace {

// La corsa di corse.json ha gli stessi orari, fermate e coincidenze della versione? Allora i suoi difetti li dicono gia' i controlli delle corse.
bool stessa_corsa(const LineTripVersion& v, const Trip* t) {
    if (!t || t->passages.size() != v.stops.size() || !stesse_coincidenze(t->connections, v.connections)) return false;
    for (std::size_t i = 0; i < v.stops.size(); ++i) {
        const Passage& p = t->passages[i];
        const LineStop& s = v.stops[i];
        if (p.place.code != s.place || p.time != s.time || p.departure != s.departure || p.transit != s.transit) return false;
    }
    return true;
}

std::string tra_parentesi(const std::string& t) { return t.empty() ? t : " (" + t + ")"; }
int motivo_dei_pezzi(LinePartFault f) { return static_cast<int>(f); }
int motivo_del_contenuto(LineContentFault f) { return static_cast<int>(f); }

}  // namespace

LineReported check_line_register(const Package& p, const Index& idx, std::vector<Problem>& out) {
    LineReported detti;
    const LineRegister& r = p.line_register;
    if (!r.present) return detti;
    const auto add = [&](Check c, const Source& where, std::vector<Param> params, int variant = 0) {
        out.push_back(Problem{c, variant, where, std::move(params)});
    };
    const auto linea = [](const Code& c, const char* nome = "linea") { return ref_param(nome, Element::Line, c); };
    const auto corsa = [](const Code& c) { return ref_param("corsa", Element::LineTrip, c); };
    const auto versione = [](int n, const char* nome = "versione") { return number_param(nome, n); };
    // Codici doppi.
    const auto doppi = [&](const auto& v, Element e) {
        std::map<Code, const Source*> visti;
        for (const auto& x : v)
            if (const auto [it, nuovo] = visti.emplace(x.code, &x.src); !nuovo)
                add(Check::DuplicateCode, x.src,
                    {text_param("codice", x.code), elements_param("elementi", e), text_param("prima", it->second->file + " " + it->second->pointer)});
    };
    doppi(r.lots, Element::LineLot);
    doppi(r.lines, Element::Line);
    doppi(r.trips, Element::LineTrip);
    // Riferimenti: si dicono qui solo se nessun elemento fatto dal registro li dice gia' (un problema solo per lo stesso fatto).
    const auto manca = [&](const Code& c, Element e, const Source& where) {
        add(Check::UnknownReference, where, {text_param("codice", c), elements_param("elementi", e)});
    };
    for (const LineLot& l : r.lots)
        if (const ServiceLot* g = idx.lot(l.code); !idx.contract(l.contract.code) && !(g && g->contract.code == l.contract.code))
            manca(l.contract.code, Element::Contract, l.contract.src);
    for (const ServiceLine& l : r.lines) {
        if (const Service* s = idx.service(l.service); !idx.contract(l.contract.code) && !(s && s->contract.code == l.contract.code))
            manca(l.contract.code, Element::Contract, l.contract.src);
        if (const auto n = line_code_number("LN-", l.code); !n || *n > r.last_line)
            add(Check::LineRegisterInvalid, l.src, {text_param("codice", l.code), number_param("ultimo", r.last_line)}, 7);
        if (!l.lot) continue;
        const LineLot* lotto = r.lot(l.lot->code);
        if (!lotto) {
            add(Check::LineRegisterInvalid, l.lot->src, {linea(l.code), text_param("lotto", l.lot->code)}, 4);
            detti.lines.insert(l.code);
        } else if (lotto->contract.code != l.contract.code) {
            add(Check::LineRegisterInvalid, l.lot->src,
                {linea(l.code), ref_param("contratto", Element::Contract, l.contract.code), ref_param("lotto", Element::LineLot, lotto->code),
                 ref_param("contratto_lotto", Element::Contract, lotto->contract.code)},
                5);
            detti.lines.insert(l.code);
        }
    }
    // Il primo difetto del contenuto di una versione o di una deviazione (x), se nessun altro controllo lo dice gia'. chi: i parametri che la nominano;
    // var_pezzi, var_contenuto: le varianti di K-CTR-254; segna: gli avvisi su di lei tacciono, ma il problema lo dice un altro controllo.
    const auto contenuto = [&](const LineTripVersion& x, std::vector<Param> chi, int var_pezzi, int var_contenuto, bool manca_una,
                               const std::function<void(int, std::vector<Param>)>& detta, const std::function<void()>& segna) {
        const LineContent c = line_content_fault(x, r, idx);
        const Trip* trip = idx.trip(x.trip);
        const auto con = [&](std::initializer_list<Param> altri) {
            std::vector<Param> p = chi;
            p.insert(p.end(), altri.begin(), altri.end());
            return p;
        };
        switch (c.fault) {
            case LineContentFault::None:
            case LineContentFault::PeriodReversed: break;
            case LineContentFault::LineUnknown:
                if (!manca_una) throw std::logic_error("linea che manca e non detta");
                break;
            case LineContentFault::Parts:
                detta(var_pezzi, con({number_param("motivo", motivo_dei_pezzi(c.parts.fault)), text_param("dove", tra_parentesi(c.parts.place))}));
                break;
            case LineContentFault::PlaceUnknown:
                if (!(trip && std::any_of(trip->passages.begin(), trip->passages.end(), [&](const Passage& y) { return y.place.code == c.detail; })))
                    manca(c.detail, Element::Place, x.stops[static_cast<std::size_t>(c.stop)].src);
                break;
            case LineContentFault::BaseUnknown: {
                const Calendar* k = idx.calendar(x.calendar);
                if (!(k && k->base && k->base->code == x.base)) manca(x.base, Element::Calendar, x.src);
                break;
            }
            case LineContentFault::BaseFromLines:
                // La base arriva proprio a questo calendario: e' un giro, e lo dice K-CTR-049 (o K-CTR-016) sui calendari.
                if (const Calendar* k = idx.calendar(x.calendar); k && k->base && k->base->code == x.base && arriva_a(x.base, {x.calendar}, idx)) {
                    segna();
                    break;
                }
                detta(var_contenuto, con({number_param("motivo", motivo_del_contenuto(c.fault)), text_param("dove", " (" + x.base + ")")}));
                break;
            case LineContentFault::TimeBackwards:
            case LineContentFault::DepartureBefore:
            case LineContentFault::ConnectionNotOnTrip:
            case LineContentFault::ConnectionWait:
            case LineContentFault::ConnectionGuarantee:
                if (stessa_corsa(x, trip)) break;   // lo dicono K-CTR-017 e K-CTR-028 ... 030 sulla corsa
                [[fallthrough]];
            case LineContentFault::TooFewStops:
            case LineContentFault::TransitAtEnds:
            case LineContentFault::TransitDeparture:
            case LineContentFault::SamePlaceTwice:
            case LineContentFault::KmOnFirstStop:
            case LineContentFault::PlacePrivate:
            case LineContentFault::NoWeekdays:
            case LineContentFault::DifferentCompanies:
                detta(var_contenuto, con({number_param("motivo", motivo_del_contenuto(c.fault)),
                                          text_param("dove", tra_parentesi(c.stop >= 0 ? x.stops[static_cast<std::size_t>(c.stop)].place : c.detail))}));
                break;
        }
    };
    // I cambi temporanei di una corsa (K-046): solo quello che nessun comando puo' scrivere. NON sono errori: l'al di una deviazione dopo la fine della versione,
    // una data o un'interruzione di giorni senza versione, una data in cui la corsa gira gia'.
    const auto cambi_temporanei = [&](const LineTrip& t) {
        bool uno = false;
        const auto detta = [&](int variante, const Source& where, std::vector<Param> params) {
            add(Check::LineRegisterInvalid, where, std::move(params), variante);
            uno = true;
        };
        const auto rovesciato = [&](int cosa, Day dal, const std::optional<Day>& al, const Source& where) {
            if (!al || *al >= dal) return false;
            detta(11, where, {corsa(t.code), number_param("cosa", cosa), date_param("dal", dal), date_param("al", *al)});
            return true;
        };
        std::set<int> numeri;
        std::map<int, std::vector<const LineDeviation*>> buone;
        for (const LineDeviation& d : t.deviations) {
            const auto chi = [&](std::initializer_list<Param> altri) {
                std::vector<Param> p = {corsa(t.code), number_param("deviazione", d.number), versione(d.version)};
                p.insert(p.end(), altri.begin(), altri.end());
                return p;
            };
            if (!numeri.insert(d.number).second) detta(17, d.src, chi({}));
            const LineTripVersion* v = line_version(t, d.version);
            if (!v) {
                detta(10, d.src, chi({}));
                continue;
            }
            if (detti.versions.count({t.code, v->number})) continue;   // della sua versione si dice gia' qualcosa
            if (rovesciato(0, d.from, d.to, d.src)) continue;
            if (d.from < v->valid.from || d.from > v->valid.to) {
                detta(20, d.src, chi({date_param("dal", d.from), date_param("versione_dal", v->valid.from), date_param("versione_al", v->valid.to)}));
                continue;
            }
            std::vector<Code> sue, della_versione;
            for (const LinePart& p : d.lines) sue.push_back(p.line.code);
            for (const LinePart& p : v->lines) della_versione.push_back(p.line.code);
            std::sort(sue.begin(), sue.end());
            std::sort(della_versione.begin(), della_versione.end());
            if (sue != della_versione) {
                detta(14, d.src, chi({}));
                continue;
            }
            bool fuori = false;
            for (int g = 0; d.days && g < 7; ++g) fuori = fuori || (d.days->has(static_cast<Weekday>(g)) && !v->days.has(static_cast<Weekday>(g)));
            if (fuori) {
                detta(13, d.src, chi({}));
                continue;
            }
            contenuto(line_deviation_as_version(*v, d), chi({}), 15, 16, false, [&](int variante, std::vector<Param> p) { detta(variante, d.src, std::move(p)); }, [&] { uno = true; });
            const Day fine = line_version_full_end(r, *v);
            for (const LineDeviation* e : buone[v->number])
                if (const std::optional<Day> g = line_deviations_meet(*e, d, fine)) {
                    detta(12, d.src, chi({number_param("altra", e->number), date_param("giorno", *g)}));
                    break;
                }
            buone[v->number].push_back(&d);
        }
        const LineInterruption* prima = nullptr;   // quella che finisce piu' tardi tra le precedenti
        for (const LineInterruption* i : line_interruptions_by_date(t)) {
            if (rovesciato(1, i->from, i->to, i->src)) continue;
            if (prima && prima->covers(i->from)) detta(18, i->src, {corsa(t.code), date_param("dal", prima->from), date_param("altra", i->from)});
            if (!prima || (prima->to && (!i->to || *i->to > *prima->to))) prima = i;
        }
        std::set<Day> date;
        for (const LineExtraDay* e : line_extra_days_by_date(t)) {
            if (!date.insert(e->date).second) {
                detta(21, e->src, {corsa(t.code), date_param("giorno", e->date)});
                continue;
            }
            for (const LineInterruption& i : t.interruptions)
                if (i.covers(e->date)) {
                    detta(19, e->src, {corsa(t.code), date_param("giorno", e->date), date_param("dal", i.from)});
                    break;
                }
        }
        if (uno)
            for (const LineTripVersion& v : t.versions) detti.versions.insert({t.code, v.number});
    };
    for (const LineTrip& t : r.trips) {
        if (const auto n = line_code_number("CL-", t.code); !n || *n > r.last_trip)
            add(Check::LineRegisterInvalid, t.src, {text_param("codice", t.code), number_param("ultimo", r.last_trip)}, 7);
        std::set<int> numeri;
        const LineTripVersion* precedente = nullptr;   // quella che finisce piu' tardi tra le precedenti per "dal"
        for (const LineTripVersion* pv : line_versions_by_date(t)) {
            const LineTripVersion& v = *pv;
            const auto detta = [&](int variante, const Source& where, std::vector<Param> params) {
                add(Check::LineRegisterInvalid, where, std::move(params), variante);
                detti.versions.insert({t.code, v.number});
            };
            if (!numeri.insert(v.number).second) detta(9, v.src, {corsa(t.code), versione(v.number)});
            const bool rovesciata = v.valid.to < v.valid.from;
            if (rovesciata) {
                const Calendar* k = idx.calendar(v.calendar);
                if (!(k && k->range.from == v.valid.from && k->range.to == v.valid.to))   // se no lo dice K-CTR-012 sul calendario
                    detta(1, v.src, {corsa(t.code), versione(v.number), date_param("dal", v.valid.from), date_param("al", v.valid.to)});
                else
                    detti.versions.insert({t.code, v.number});
                continue;
            }
            if (precedente && v.valid.from <= precedente->valid.to)
                detta(0, v.src,
                      {corsa(t.code), versione(v.number), versione(precedente->number, "altra"), date_param("dal", v.valid.from),
                       date_param("al", std::min(v.valid.to, precedente->valid.to))});
            if (!precedente || v.valid.to > precedente->valid.to) precedente = &v;
            // Le linee che non ci sono e quelle gia' finite.
            bool manca_una = false;
            for (const LinePart& x : v.lines) {
                const ServiceLine* l = r.line(x.line.code);
                if (!l) {
                    detta(3, x.line.src, {corsa(t.code), versione(v.number), text_param("linea", x.line.code)});
                    manca_una = true;
                } else if (l->end && v.valid.to >= l->end->from) {
                    detta(6, v.src, {corsa(t.code), versione(v.number), date_param("al", v.valid.to), linea(l->code), date_param("fine", l->end->from)});
                }
            }
            contenuto(v, {corsa(t.code), versione(v.number)}, 2, 8, manca_una, [&](int variante, std::vector<Param> params) { detta(variante, v.src, std::move(params)); },
                      [&] { detti.versions.insert({t.code, v.number}); });
        }
        cambi_temporanei(t);
    }
    return detti;
}

void check_lines(const Package& p, const Index& idx, std::vector<Problem>& out) {
    if (!p.line_register.present) return;
    const LineReported detti = check_line_register(p, idx, out);
    const DateRange periodo = p.manifest.period;
    const auto add = [&](Check c, const Source& where, std::vector<Param> params) { out.push_back(Problem{c, 0, where, std::move(params)}); };
    // Quello che e' senza fine resta finche' una persona non la scrive (il programma non usa l'orologio): un avviso per ognuno, con fin dove vale adesso.
    for (const LineTrip& t : p.line_register.trips) {
        const Param corsa = ref_param("corsa", Element::LineTrip, t.code);
        const LineDays giorni(t, idx);
        const auto conta = [&](Day dal, Day al, const std::function<bool(const LineDay&)>& si) {
            for (Day d = dal; d <= al; ++d)
                if (const LineDay x = giorni.on(d); x.would_run() && si(x)) return true;
            return false;
        };
        for (const LineDeviation& d : t.deviations) {
            const LineTripVersion* v = line_version(t, d.version);
            if (d.to || !v || detti.versions.count({t.code, d.version})) continue;
            const DateRange suoi = line_deviation_range(*v, d);
            const bool gira = conta(suoi.from, suoi.to, [&](const LineDay& x) { return x.deviation == &d; });
            out.push_back(Problem{Check::LineTemporaryOpen, 0, d.src,
                                  {corsa, number_param("versione", d.version), number_param("deviazione", d.number), date_param("dal", d.from), date_param("al", suoi.to),
                                   number_param("niente", gira ? 0 : 1)}});
        }
        const bool detta = std::any_of(t.versions.begin(), t.versions.end(), [&](const LineTripVersion& v) { return detti.versions.count({t.code, v.number}) > 0; });
        const std::optional<DateRange> tutto = line_trip_range(t);
        for (const LineInterruption& i : t.interruptions) {   // K-048: solo se ferma almeno un giorno del pacchetto
            if (detta || (i.confirmation && !i.to_reorganize)) continue;
            Param giorni;
            giorni.name = "giorni";
            giorni.kind = Param::Kind::Days;
            const LineDays regola(t, idx);
            std::optional<Minutes> ora;
            for (Day d = std::max(i.from, periodo.from); tutto && d <= std::min({i.to.value_or(periodo.to), periodo.to, tutto->to}); ++d)
                if (const LineDay x = regola.on(d); x.would_run()) {
                    giorni.days.push_back(d);
                    if (!ora) ora = (x.deviation ? x.deviation->stops : x.version->stops).front().leaves();
                }
            if (giorni.days.empty()) continue;
            out.push_back(Problem{i.to_reorganize ? Check::LineToReorganize : Check::LineUnconfirmed, 0, i.src,
                                  {corsa, text_param("codice", t.code), date_param("dal", i.from), time_param("ora", *ora), text_param("motivo", i.reason), std::move(giorni)}});
        }
        for (const LineInterruption& i : t.interruptions) {
            if (i.to || detta) continue;
            const bool ferma = tutto && conta(std::max(i.from, tutto->from), tutto->to, [](const LineDay&) { return true; });
            std::vector<Param> params = {corsa, date_param("dal", i.from)};
            if (ferma) params.push_back(date_param("al", tutto->to));
            out.push_back(Problem{Check::LineTemporaryOpen, ferma ? 1 : 2, i.src, std::move(params)});
        }
    }
    for (const LineTrip& t : p.line_register.trips)
        for (const LineTripVersion& v : t.versions) {
            if (detti.versions.count({t.code, v.number})) continue;
            const Param corsa = ref_param("corsa", Element::LineTrip, t.code), numero = number_param("versione", v.number);
            // Una versione tutta dentro il periodo del pacchetto senza nessun giorno (al posto di K-CTR-015). Fuori, o a cavallo, no: il registro
            // tiene anche gli anni passati e quelli che verranno.
            if (v.valid.from >= periodo.from && v.valid.to <= periodo.to && idx.calendar(v.base) && line_version_days(v, v.valid, idx) == 0)
                add(Check::LineVersionWithoutDays, v.src,
                    {corsa, numero, date_param("dal", v.valid.from), date_param("al", v.valid.to), ref_param("calendario", Element::Calendar, v.base)});
            // Le date del contratto di ogni linea della versione.
            std::set<Code> contratti;
            for (const LinePart& x : v.lines) {
                const ServiceLine* l = p.line_register.line(x.line.code);
                const Contract* c = l ? idx.contract(l->contract.code) : nullptr;
                if (!c || !contratti.insert(c->code).second) continue;
                if ((c->valid_from && v.valid.from < *c->valid_from) || (c->valid_to && v.valid.to > *c->valid_to))
                    add(Check::LineVersionOutsideContract, v.src,
                        {corsa, numero, date_param("dal", v.valid.from), date_param("al", v.valid.to), ref_param("contratto", Element::Contract, c->code),
                         text_param("periodo", (c->valid_from ? "dal " + text_from_day(*c->valid_from) : std::string()) +
                                                   (c->valid_from && c->valid_to ? " " : "") +
                                                   (c->valid_to ? "al " + text_from_day(*c->valid_to) : std::string()))});
            }
        }
}

}  // namespace kzero
