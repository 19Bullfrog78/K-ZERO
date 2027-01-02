// K-Zero - il segno sul turno (vedi segni_corse.hpp).
#include "segni_corse.hpp"

#include <algorithm>
#include <set>
#include <tuple>

#include "linee.hpp"
#include "pacchetto.hpp"
#include "turni.hpp"

namespace kzero {

namespace {

bool same_stop(const LineStop& a, const LineStop& b) { return a.place == b.place && a.time == b.time && a.leaves() == b.leaves() && a.transit == b.transit; }

// Il passaggio i di "now", in "before": il primo resta il primo e l'ultimo l'ultimo; gli altri per luogo e volta.
std::optional<std::size_t> same_passage(const std::vector<LineStop>& now, std::size_t i, const std::vector<LineStop>& before) {
    if (i == 0) return 0;
    if (i + 1 == now.size()) return before.size() - 1;
    auto volta = std::count_if(now.begin(), now.begin() + static_cast<std::ptrdiff_t>(i), [&](const LineStop& s) { return s.place == now[i].place; });
    for (std::size_t k = 0; k < before.size(); ++k)
        if (before[k].place == now[i].place && volta-- == 0) return k;
    return std::nullopt;
}

}  // namespace

bool same_stops(const std::vector<LineStop>& a, const std::vector<LineStop>& b) { return std::equal(a.begin(), a.end(), b.begin(), b.end(), same_stop); }

StopsChange stops_change(const std::vector<LineStop>& before, const std::vector<LineStop>& now, std::size_t from, std::size_t to, const std::optional<Part>& part_before) {
    StopsChange c;
    if (before.empty() || now.empty() || to >= now.size() || from > to) return c;
    const bool suo = part_before && part_before->first <= part_before->second && part_before->second < before.size();
    const std::size_t a = suo ? part_before->first : same_passage(now, from, before).value_or(0);
    const std::size_t b = suo ? part_before->second : std::max(a, same_passage(now, to, before).value_or(before.size() - 1));
    const std::vector<LineStop> era(before.begin() + static_cast<std::ptrdiff_t>(a), before.begin() + static_cast<std::ptrdiff_t>(b) + 1),
        adesso(now.begin() + static_cast<std::ptrdiff_t>(from), now.begin() + static_cast<std::ptrdiff_t>(to) + 1);
    // Lo stesso passaggio: lo stesso luogo, la stessa volta nel pezzo.
    std::vector<bool> trovato(era.size(), false);
    std::vector<std::size_t> posti;
    for (std::size_t k = 0; k < adesso.size(); ++k) {
        const LineStop& s = adesso[k];
        std::size_t i = 0;
        while (i < era.size() && (trovato[i] || era[i].place != s.place)) ++i;
        if (i == era.size()) {
            c.added.push_back(s.place);
            continue;
        }
        trovato[i] = true;
        posti.push_back(i);
        if (s.transit != era[i].transit) (s.transit ? c.no_longer_stops : c.now_stops).push_back(s.place);
        const Minutes ora = k == 0 ? s.leaves() : s.time, prima = k == 0 ? era[i].leaves() : era[i].time;
        if (ora == prima && s.leaves() == era[i].leaves()) continue;
        if (c.times.empty()) c.first_time = k == 0;
        c.times.push_back({s.place, ora == prima ? s.leaves() : ora, ora == prima ? era[i].leaves() : prima});
    }
    for (std::size_t i = 0; i < era.size(); ++i)
        if (!trovato[i]) c.skipped.push_back(era[i].place);
    c.order = !std::is_sorted(posti.begin(), posti.end());
    return c;
}

TripSigns::TripSigns(const Package& p, const Index& idx) {
    for (const LineTrip& t : p.line_register.trips) {
        const std::optional<DateRange> tutto = line_trip_range(t);
        if (!tutto) continue;
        const LineDays regola(t, idx);
        // Il primo giorno, da "da" in poi, in cui quella versione gira davvero: non annullata, non deviata.
        const auto primo = [&](const LineTripVersion& v, Day da) -> std::optional<Day> {
            for (Day d = std::max(da, v.valid.from); d <= v.valid.to; ++d)
                if (const LineDay x = regola.on(d); x.version == &v && !x.deviation && x.runs()) return d;
            return std::nullopt;
        };
        for (const LineDeviation& d : t.deviations) trips_[d.trip] = {line_version(t, d.version), &d, {}};
        for (const LineTripVersion& v : t.versions) {
            Of o{&v, nullptr, {}};
            // La versione di prima: quella dell'ultimo giorno in cui la corsa ha girato.
            const LineTripVersion* prima = nullptr;
            for (Day d = v.valid.from; d-- > tutto->from && !prima;)
                if (const LineDay x = regola.on(d); x.version && x.version != &v && x.runs()) prima = x.version;
            if (prima)
                if (const auto g = primo(v, v.mark.mark.date)) o.changes.push_back({v.valid.from, *g, prima->stops, prima->trip, {}});
            for (const LineEdit& e : v.edits)
                if (!e.previous_stops.empty())
                    if (const auto g = primo(v, e.mark.mark.date)) o.changes.push_back({std::max(e.mark.mark.date, v.valid.from), *g, e.previous_stops, {}, e.mark.mark.date});
            trips_[v.trip] = std::move(o);
        }
    }
}

std::optional<TripSign> TripSigns::on(const Code& trip, Day d, std::size_t from, std::size_t to, int days, const std::map<Code, Part>& parts) const {
    const auto i = trips_.find(trip);
    if (i == trips_.end() || !i->second.version) return std::nullopt;
    const Of& o = i->second;
    TripSign s;
    const auto pezzo = [&](const Code& c) -> std::optional<Part> {
        const auto x = parts.find(c);
        return x == parts.end() ? std::nullopt : std::optional<Part>(x->second);
    };
    if (o.deviation) {
        s.deviated = true;
        s.since = o.deviation->from;
        if (o.deviation->to) s.until = line_deviation_range(*o.version, *o.deviation).to;
        s.reason = o.deviation->reason;
        s.change = stops_change(o.version->stops, o.deviation->stops, from, to, pezzo(o.version->trip));
        s.before_trip = o.version->trip;
        return s;
    }
    for (auto c = o.changes.rbegin(); c != o.changes.rend(); ++c) {   // dal piu' nuovo: corretta due volte vale l'ultima
        if (d < c->since || d < c->first || d >= c->first + days) continue;
        s.change = stops_change(c->before, o.version->stops, from, to, pezzo(c->before_trip));
        if (!s.change.any()) continue;
        s.since = c->since;
        s.before_trip = c->before_trip;
        return s;
    }
    return std::nullopt;
}

std::vector<const LineEdit*> edits_back(const Shift& s, const ShiftVersion& v) {
    std::vector<const LineEdit*> out;
    std::optional<Day> nata;   // le correzioni dopo che ne e' nata un'altra versione non sono sue
    for (const ShiftVersion* x = &v; x;) {
        for (auto e = x->edits.rbegin(); e != x->edits.rend(); ++e)
            if (!nata || e->mark.mark.date <= *nata) out.push_back(&*e);
        if (!x->born_from || !x->mark || *x->born_from >= x->number) break;
        nata = nata ? std::min(*nata, x->mark->mark.date) : x->mark->mark.date;
        const auto madre = std::find_if(s.versions.begin(), s.versions.end(), [&](const ShiftVersion& y) { return y.number == *x->born_from; });
        x = madre == s.versions.end() ? nullptr : &*madre;
    }
    return out;
}

CorrectedHours TripSigns::corrected_hours(const ShiftDay& sd, int days) const {
    CorrectedHours out;
    Minutes start = sd.usual_start, end = sd.usual_end;
    for (const LineEdit* e : edits_back(*sd.shift, *sd.version)) {
        std::set<std::pair<Minutes, Minutes>> prima;   // due diverse: non si sa quale
        bool girate = true, comincia = false, finisce = false;   // il turno comincia, o finisce, con la corsa corretta
        std::optional<Day> dal;
        for (const HoursBefore& h : e->hours_before) {
            const auto sua = [&](const PlannedItem& i) { return i.trip && i.trip->code == h.trip; };
            if (h.start != start || h.end != end || std::none_of(sd.items.begin(), sd.items.end(), sua)) continue;
            prima.insert({h.start_before, h.end_before});
            girate = girate && h.ran;
            for (const PlannedItem& i : sd.items) {
                comincia = comincia || (sua(i) && i.start == sd.usual_start);
                finisce = finisce || (sua(i) && i.end == sd.usual_end);
            }
            if (const auto i = trips_.find(h.trip); i != trips_.end())
                for (const Change& c : i->second.changes)
                    if (c.written == e->mark.mark.date && sd.day >= c.since && sd.day >= c.first && sd.day < c.first + days) dal = c.since;
        }
        if (prima.empty()) continue;
        const auto capo = [&](std::optional<CorrectedHours::End>& x, bool con_la_corsa, Minutes adesso, Minutes std::pair<Minutes, Minutes>::*quale) {
            std::set<Minutes> ore;
            for (const auto& o : prima) ore.insert(o.*quale);
            if (x || con_la_corsa || !dal || (ore.size() == 1 && *ore.begin() == adesso)) return;
            x = CorrectedHours::End{*dal, ore.size() == 1 && girate ? std::optional<Minutes>(*ore.begin()) : std::nullopt};
        };
        capo(out.start, comincia, start, &std::pair<Minutes, Minutes>::first);
        capo(out.end, finisce, end, &std::pair<Minutes, Minutes>::second);
        if (prima.size() > 1) break;
        std::tie(start, end) = *prima.begin();   // indietro di una correzione
    }
    return out;
}

std::optional<std::vector<LineStop>> stops_before(const LineTrip& t, const LineTripVersion& com_era, Day date, const Index& idx) {
    LineTrip prima = t;
    for (LineTripVersion& v : prima.versions)
        if (v.number == com_era.number) v = com_era;
    const LineDays regola(prima, idx);
    std::optional<Day> ultimo;
    for (Day d = std::min(date, com_era.valid.to + 1); d-- > com_era.valid.from && !ultimo;)
        if (const LineDay x = regola.on(d); x.version && x.version->number == com_era.number && !x.deviation && x.runs()) ultimo = d;
    if (!ultimo) return std::nullopt;
    for (const LineEdit& e : com_era.edits)   // corretta dopo quel giorno: allora faceva quello di prima della correzione
        if (e.mark.mark.date > *ultimo && !e.previous_stops.empty()) return e.previous_stops;
    return com_era.stops;
}

}  // namespace kzero
