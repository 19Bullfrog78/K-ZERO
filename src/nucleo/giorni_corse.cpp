// K-Zero - di quale corsa e' il giorno (vedi giorni_corse.hpp).
#include "giorni_corse.hpp"

#include <algorithm>
#include <utility>

#include "linee.hpp"
#include "pacchetto.hpp"

namespace kzero {

const LineTrip* line_trip_of(const LineRegister& r, const Code& trip) {
    for (const LineTrip& t : r.trips) {
        const auto sua = [&](const LineTripBody& b) { return b.trip == trip; };
        if (std::any_of(t.versions.begin(), t.versions.end(), sua) || std::any_of(t.deviations.begin(), t.deviations.end(), sua)) return &t;
    }
    return nullptr;
}

std::map<Day, std::set<Code>> line_trip_owners(const LineTrip& t, const Index& idx) {
    std::map<Day, std::set<Code>> out;
    const std::optional<DateRange> r = line_trip_range(t);
    if (!r) return out;
    std::vector<std::pair<Code, const Calendar*>> nel_file;
    for (const LineTripVersion& v : t.versions) nel_file.push_back({v.trip, idx.calendar(v.calendar)});
    for (const LineDeviation& x : t.deviations) nel_file.push_back({x.trip, idx.calendar(x.calendar)});
    DateRange tutto = *r;   // un calendario scritto a mano puo' girare fuori dalle versioni
    for (const auto& [corsa, k] : nel_file)
        if (k) tutto = {std::min(tutto.from, k->range.from), std::max(tutto.to, k->range.to)};
    const LineDays regola(t, idx);
    for (Day d = tutto.from; d <= tutto.to; ++d) {
        std::set<Code> di_chi;
        for (const auto& [corsa, k] : nel_file)
            if (k && calendar_active(*k, d, idx)) di_chi.insert(corsa);
        if (di_chi.empty())
            if (const LineDay x = regola.on(d); x.would_run()) di_chi.insert(x.deviation ? x.deviation->trip : x.version->trip);
        if (!di_chi.empty()) out.emplace(d, std::move(di_chi));
    }
    return out;
}

LineTripDays::LineTripDays(const Package& p, const Index& idx) {
    std::set<Code> nominate;
    for (const Shift& s : p.shifts)
        for (const ShiftVersion& v : s.versions)
            for (const ShiftItem& i : v.items)
                if (!i.is_trip)
                    for (const auto* corse : {&i.activity.only_with, &i.activity.not_with})
                        for (const Ref& r : *corse) nominate.insert(r.code);
    std::set<const LineTrip*> linee;
    for (const Code& c : nominate)
        if (const LineTrip* t = line_trip_of(p.line_register, c)) linee.insert(t);
    for (const LineTrip* t : linee)
        for (const auto& [d, di_chi] : line_trip_owners(*t, idx))
            for (const Code& c : di_chi)
                if (nominate.count(c)) days_[c].insert(d);
}

}  // namespace kzero
