// K-Zero - la storia dei turni (vedi turni_storia.hpp).
#include "turni_storia.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "giorni_corse.hpp"
#include "pacchetto.hpp"

namespace kzero {

namespace {

constexpr Day kInizio = std::numeric_limits<Day>::min(), kFine = std::numeric_limits<Day>::max();
constexpr std::uint8_t kTutti = 0x7F;

std::uint8_t maschera(const Weekdays& w) {
    std::uint8_t m = 0;
    for (int g = 0; g < 7; ++g)
        if (w.has(static_cast<Weekday>(g))) m = static_cast<std::uint8_t>(m | (1u << g));
    return m;
}
std::uint8_t del_giorno(Day d) { return static_cast<std::uint8_t>(1u << static_cast<int>(weekday_of(d))); }
// I giorni della settimana che ci sono davvero tra i due giorni.
std::uint8_t presenti(Day from, Day to) {
    if (from == kInizio || to == kFine || to - from >= 6) return kTutti;
    std::uint8_t m = 0;
    for (Day d = from; d <= to; ++d) m = static_cast<std::uint8_t>(m | del_giorno(d));
    return m;
}

}  // namespace

DaySet DaySet::always() { return of(std::nullopt, std::nullopt); }

DaySet DaySet::of(const std::optional<Day>& from, const std::optional<Day>& to, const std::optional<Weekdays>& days) {
    DaySet x;
    if (from && to && *to < *from) return x;
    x.from_[from.value_or(kInizio)] = days ? maschera(*days) : kTutti;
    if (to && *to < kFine) x.from_[*to + 1] = 0;
    return x;
}

DaySet DaySet::of(const std::vector<ShiftPeriod>& when) {
    if (when.empty()) return always();
    DaySet x;
    for (const ShiftPeriod& p : when) x = x | of(p.from, p.to, p.days);
    return x;
}

std::uint8_t DaySet::at(Day d) const {
    const auto it = from_.upper_bound(d);
    return it == from_.begin() ? std::uint8_t{0} : std::prev(it)->second;
}
bool DaySet::has(Day d) const { return (at(d) & del_giorno(d)) != 0; }
bool DaySet::empty() const { return runs().empty(); }

template <class F> DaySet DaySet::combine(const DaySet& a, const DaySet& b, F f) {
    std::set<Day> tagli = {kInizio};
    for (const DaySet* x : {&a, &b})
        for (const auto& [d, m] : x->from_) tagli.insert(d);
    DaySet out;
    for (Day d : tagli) out.from_[d] = static_cast<std::uint8_t>(f(a.at(d), b.at(d)) & kTutti);
    return out;
}
DaySet DaySet::operator|(const DaySet& o) const { return combine(*this, o, [](unsigned a, unsigned b) { return a | b; }); }
DaySet DaySet::operator&(const DaySet& o) const { return combine(*this, o, [](unsigned a, unsigned b) { return a & b; }); }
DaySet DaySet::operator-(const DaySet& o) const { return combine(*this, o, [](unsigned a, unsigned b) { return a & ~b; }); }

// I tratti con almeno un giorno, il minor numero possibile: due tratti si uniscono quando nei giorni che hanno davvero dicono la stessa cosa (es. un martedi' tolto e ridato).
std::vector<DaySet::Run> DaySet::runs() const {
    std::vector<Run> out;
    struct Tratto {
        Day from = 0, to = 0;
        std::uint8_t mask = 0, noti = 0;
    };
    std::optional<Tratto> adesso, vuoto;
    const auto unibili = [](const Tratto& a, const Tratto& b) { return ((a.mask ^ b.mask) & a.noti & b.noti) == 0; };
    const auto unisci = [](Tratto& a, const Tratto& b) {
        a.mask = static_cast<std::uint8_t>((a.mask & a.noti) | (b.mask & b.noti));
        a.noti = static_cast<std::uint8_t>(a.noti | b.noti);
        a.to = b.to;
    };
    const auto chiudi = [&] {
        if (adesso) out.push_back({adesso->from, adesso->to, (adesso->mask & adesso->noti) == adesso->noti ? kTutti : adesso->mask});
        adesso.reset();
        vuoto.reset();
    };
    for (auto it = from_.begin(); it != from_.end(); ++it) {
        const auto dopo = std::next(it);
        Tratto t{it->first, dopo == from_.end() ? kFine : dopo->first - 1, it->second, 0};
        t.noti = presenti(t.from, t.to);
        t.mask = static_cast<std::uint8_t>(t.mask & t.noti);
        if (!adesso) {
            if (t.mask) adesso = t;
        } else if (!t.mask) {   // un tratto senza giorni si scavalca solo se anche chi viene prima e chi viene dopo quei giorni non li hanno
            Tratto v = vuoto.value_or(t);
            if (vuoto) unisci(v, t);
            if (unibili(*adesso, v)) vuoto = v;
            else chiudi();
        } else {
            Tratto fino = *adesso;
            if (vuoto) unisci(fino, *vuoto);
            if (unibili(fino, t)) {
                unisci(fino, t);
                adesso = fino;
                vuoto.reset();
            } else {
                chiudi();
                adesso = t;
            }
        }
    }
    chiudi();
    return out;
}

std::optional<Day> DaySet::first() const {
    const std::vector<Run> r = runs();
    if (r.empty()) throw std::logic_error("un insieme di giorni vuoto");
    if (r.front().from == kInizio) return std::nullopt;
    Day d = r.front().from;
    while (!has(d)) ++d;
    return d;
}
std::optional<Day> DaySet::last() const {
    const std::vector<Run> r = runs();
    if (r.empty()) throw std::logic_error("un insieme di giorni vuoto");
    if (r.back().to == kFine) return std::nullopt;
    Day d = r.back().to;
    while (!has(d)) --d;
    return d;
}

std::vector<ShiftPeriod> DaySet::periods() const {
    const std::vector<Run> r = runs();
    if (r.empty()) throw std::logic_error("un insieme di giorni vuoto non si scrive");
    std::vector<ShiftPeriod> out;
    for (const Run& x : r) {
        ShiftPeriod p;
        if (x.from != kInizio) p.from = x.from;
        if (x.to != kFine) p.to = x.to;
        if (x.mask != kTutti) {
            p.days.emplace();
            for (int g = 0; g < 7; ++g)
                if (x.mask & (1u << g)) p.days->add(static_cast<Weekday>(g));
        }
        out.push_back(p);
    }
    if (out.size() == 1 && !out[0].from && !out[0].to && !out[0].days) out.clear();
    return out;
}

std::set<Day> shift_version_days(const Shift& s, const ShiftVersion& v, const Index& idx) {
    std::set<Day> out;
    const Calendar* k = idx.calendar(v.calendar.code);
    if (!k) return out;
    for (Day d = k->range.from; d <= k->range.to && !s.closed_on(d); ++d)
        if (v.covers(d) && calendar_active(*k, d, idx)) out.insert(d);
    return out;
}

int next_shift_version(const Shift& s, const std::vector<RemovedShift>& removed) {
    int n = 0;
    for (const ShiftVersion& v : s.versions) n = std::max({n, v.number, v.born_from.value_or(0)});
    for (const RemovedShift& r : removed)
        if (r.code == s.code)
            for (int k : r.versions) n = std::max(n, k);
    return n + 1;
}

ShiftVersion* shift_version_parent(Shift& s, const ShiftVersion& v) {
    for (ShiftVersion& x : s.versions)
        if (v.born_from && x.number == *v.born_from && x.number != v.number) return &x;
    return nullptr;
}

void remove_shift_version(Shift& s, int number) {
    const auto it = std::find_if(s.versions.begin(), s.versions.end(), [&](const ShiftVersion& v) { return v.number == number; });
    if (it == s.versions.end()) throw std::logic_error("la versione da togliere non c'e'");
    const std::optional<int> madre = shift_version_parent(s, *it) ? it->born_from : std::nullopt;
    if (ShiftVersion* m = shift_version_parent(s, *it))   // un periodo scritto a mano puo' non avere nessun giorno (es. "dal lunedi' al martedi', solo sabato"): allora resta com'e'
        if (const DaySet insieme = DaySet::of(m->when) | DaySet::of(it->when); !insieme.empty()) m->when = insieme.periods();
    s.versions.erase(it);
    for (ShiftVersion& v : s.versions)
        if (v.born_from == number) v.born_from = madre;
}

void check_shift_versions(const Package& p, const Index& idx, std::vector<Problem>& out) {
    for (const Shift& s : p.shifts) {
        const auto add = [&](const Source& where, std::vector<Param> params, int variant) {
            params.insert(params.begin(), ref_param("turno", Element::Shift, s.code));
            out.push_back(Problem{Check::ShiftVersionsInvalid, variant, where, std::move(params), false, false});
        };
        std::map<int, int> visti;
        for (const ShiftVersion& v : s.versions) {
            const Param versione = number_param("versione", v.number);
            if (++visti[v.number] == 2) add(v.src, {versione}, 2);
            DaySet prima = DaySet::none();
            for (const ShiftPeriod& q : v.when) {
                if (q.from && q.to && *q.to < *q.from) {
                    add(q.src, {versione, date_param("dal", *q.from), date_param("al", *q.to)}, 1);
                    continue;
                }
                const DaySet questo = DaySet::of(q.from, q.to, q.days), insieme = prima & questo;
                if (!insieme.empty()) add(q.src, {versione}, 4);
                prima = prima | questo;
            }
            for (const ShiftItem& i : v.items)
                if (!i.is_trip)
                    for (const Ref& r : i.activity.serves)
                        if (idx.trip(r.code) &&   // una corsa che non c'e' la dice K-CTR-010
                            std::none_of(v.items.begin(), v.items.end(), [&](const ShiftItem& o) { return o.is_trip && o.trip.trip.code == r.code; }))
                            add(r.src, {versione, ref_param("corsa", Element::Trip, r.code)}, 3);
            // K-049: una condizione parla di una corsa di linea che c'entra con questa versione. La corsa che il turno non fa si puo' nominare, se il turno ha un'altra versione o
            // deviazione della stessa corsa di linea (src/api/turni_seguono.hpp, "non la fa").
            for (const ShiftItem& i : v.items)
                for (const auto* corse : {&i.activity.only_with, &i.activity.not_with})
                    for (const Ref& r : i.is_trip ? std::vector<Ref>() : *corse) {
                        if (!idx.trip(r.code)) continue;
                        const LineTrip* linea = line_trip_of(p.line_register, r.code);
                        const bool c_entra = linea && std::any_of(v.items.begin(), v.items.end(), [&](const ShiftItem& o) { return o.is_trip && line_trip_of(p.line_register, o.trip.trip.code) == linea; });
                        if (!c_entra)
                            out.push_back(Problem{Check::ShiftConditionInvalid, linea ? 0 : 1, r.src, {ref_param("turno", Element::Shift, s.code), versione, ref_param("corsa", Element::Trip, r.code)}, false, false});
                    }
            if (v.born_from && (*v.born_from >= v.number || !s.version(*v.born_from))) add(v.src, {versione, number_param("madre", *v.born_from)}, 5);
        }
        // Un giorno con due versioni: per ogni coppia, tutti i giorni insieme. Una versione con lo stesso numero di un'altra e' gia' detta.
        if (s.versions.size() < 2) continue;
        std::vector<std::set<Day>> giorni;
        for (const ShiftVersion& v : s.versions) giorni.push_back(shift_version_days(s, v, idx));
        for (std::size_t a = 0; a < s.versions.size(); ++a)
            for (std::size_t b = a + 1; b < s.versions.size(); ++b) {
                if (s.versions[a].number == s.versions[b].number) continue;
                Param quando = days_param("giorni", 0);
                quando.days.clear();
                std::set_intersection(giorni[a].begin(), giorni[a].end(), giorni[b].begin(), giorni[b].end(), std::back_inserter(quando.days));
                if (!quando.days.empty())
                    add(s.versions[b].src, {number_param("versione", s.versions[a].number), number_param("altra", s.versions[b].number), quando}, 0);
            }
    }
}

}  // namespace kzero
