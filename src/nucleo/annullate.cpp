// K-Zero - le corse di linea annullate (vedi annullate.hpp).
#include "annullate.hpp"

#include <algorithm>

#include "linee.hpp"
#include "pacchetto.hpp"

namespace kzero {

ResolvedChoices resolved_choices(const Cancellation& c, const CompanySettings* s) {
    ResolvedChoices r;
    if (c.state != CancelState::Confirmed || !c.interruption) return r;
    const CancelledChoices &uno = c.interruption->choices, due = s ? s->cancelled : CancelledChoices();
    r.view = uno.view ? *uno.view : due.view.value_or(r.view);
    r.hours = uno.hours ? *uno.hours : due.hours.value_or(r.hours);
    r.no_trips = uno.no_trips ? *uno.no_trips : due.no_trips.value_or(r.no_trips);
    return r;
}

CancelledTrips::CancelledTrips(const Package& p, const Index& idx, const CalendarDays& days) {
    const DateRange periodo = days.period();
    for (const LineTrip& t : p.line_register.trips) {
        const std::optional<DateRange> suo = line_trip_range(t);
        if (!suo) continue;
        std::vector<const std::vector<char>*> nel_file;   // i calendari di tutti i suoi elementi
        for (const LineTripVersion& v : t.versions) nel_file.push_back(days.days_of(v.calendar));
        for (const LineDeviation& d : t.deviations) nel_file.push_back(days.days_of(d.calendar));
        const LineDays regola(t, idx);
        for (Day d = std::max(periodo.from, suo->from); d <= std::min(periodo.to, suo->to); ++d) {
            if (std::any_of(nel_file.begin(), nel_file.end(), [&](const std::vector<char>* g) { return days.active(g, d); })) continue;
            const LineDay x = regola.on(d);
            if (!x.would_run()) continue;
            Cancellation c;
            c.line = &t;
            c.interruption = x.interruption;
            c.state = !x.interruption                 ? CancelState::ByHand
                      : x.interruption->to_reorganize ? CancelState::ToReorganize
                      : x.interruption->confirmation  ? CancelState::Confirmed
                                                      : CancelState::Unconfirmed;
            days_[x.deviation ? x.deviation->trip : x.version->trip].emplace(d, c);
        }
    }
}

const Cancellation* CancelledTrips::on(const Code& trip, Day d) const {
    if (days_.empty()) return nullptr;
    const auto t = days_.find(trip);
    if (t == days_.end()) return nullptr;
    const auto g = t->second.find(d);
    return g == t->second.end() ? nullptr : &g->second;
}

void CancelledTrips::hold(const Code& trip, Day d, const LineTrip* line, bool on) {
    if (on) days_[trip][d] = Cancellation{CancelState::ToReorganize, line, nullptr};
    else if (const auto t = days_.find(trip); t != days_.end()) t->second.erase(d);
}

}  // namespace kzero
