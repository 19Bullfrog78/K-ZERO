// K-Zero - i preavvisi (vedi preavvisi.hpp).
#include "preavvisi.hpp"

#include <algorithm>
#include <map>
#include <set>

#include "controlli.hpp"

namespace kzero {

namespace {

// CL o scheda -> le corse di tutte le sue versioni e deviazioni.
std::unordered_map<Code, std::vector<Code>> owned_trips(const Package& p) {
    std::unordered_map<Code, std::vector<Code>> m;
    for (const LineTrip& t : p.line_register.trips) {
        std::vector<Code>& v = m[t.code];
        for (const LineTripVersion& x : t.versions) v.push_back(x.trip);
        for (const LineDeviation& x : t.deviations) v.push_back(x.trip);
    }
    for (const ServiceCard& c : p.service_cards) {
        std::vector<Code>& v = m[c.code];
        for (const CardVersion& x : c.versions)
            if (!x.trip.empty()) v.push_back(x.trip);
    }
    return m;
}
std::set<Code> codes(const std::vector<Ref>& v) {
    std::set<Code> s;
    for (const Ref& r : v) s.insert(r.code);
    return s;
}

}  // namespace

Code trip_owner(const Package& p, const Code& trip) {
    for (const auto& [chi, corse] : owned_trips(p))
        if (std::find(corse.begin(), corse.end(), trip) != corse.end()) return chi;
    return Code();
}

TripNotices::TripNotices(const Package& p, const Index& idx) : p_(p), idx_(idx) {
    if (p.notices.notices.empty()) return;
    elements_ = owned_trips(p);
    std::vector<const TripNotice*> in_ordine;
    for (const TripNotice& n : p.notices.notices) in_ordine.push_back(&n);
    std::stable_sort(in_ordine.begin(), in_ordine.end(), [](const TripNotice* a, const TripNotice* b) { return a->number < b->number; });
    for (const TripNotice* n : in_ordine)
        for (const Trip* t : trips_of(*n)) by_trip_[t->code].push_back(n);
}

std::vector<const TripNotice*> TripNotices::on(const Code& trip, Day d) const {
    std::vector<const TripNotice*> v;
    if (const auto it = by_trip_.find(trip); it != by_trip_.end())
        for (const TripNotice* n : it->second)
            if (d >= n->valid.from && d <= n->valid.to) v.push_back(n);
    return v;
}

std::vector<const Trip*> TripNotices::trips_of(const TripNotice& n) const {
    std::set<Code> scelte;
    for (const Ref& r : n.trips) {
        const auto it = elements_.find(r.code);
        if (it == elements_.end()) scelte.insert(r.code);
        else scelte.insert(it->second.begin(), it->second.end());
    }
    if (!n.lines.empty()) {
        const std::set<Code> linee = codes(n.lines);
        const auto fa = [&](const LineTripBody& b) { return std::any_of(linee.begin(), linee.end(), [&](const Code& l) { return b.does(l); }); };
        for (const LineTrip& t : p_.line_register.trips) {
            for (const LineTripVersion& x : t.versions)
                if (fa(x)) scelte.insert(x.trip);
            for (const LineDeviation& x : t.deviations)
                if (fa(x)) scelte.insert(x.trip);
        }
    }
    std::set<Code> servizi;
    if (n.lot)
        if (const ServiceLot* l = idx_.lot(n.lot->code)) servizi = codes(l->services);
    std::vector<const Trip*> v;
    for (const Trip& t : p_.trips) {
        const bool sua = scelte.count(t.code) || std::any_of(t.services.begin(), t.services.end(), [&](const Ref& r) {
                             if (servizi.count(r.code)) return true;
                             if (!n.company) return false;
                             const Service* s = idx_.service(r.code);
                             const Contract* c = s ? idx_.contract(s->contract.code) : nullptr;
                             return c && c->company.code == n.company->code;
                         });
        if (sua) v.push_back(&t);
    }
    return v;
}

void check_notices(const Package& p, const Index& idx, std::vector<Problem>& out) {
    const auto add = [&](Check c, const Source& where, std::vector<Param> params) { out.push_back(Problem{c, 0, where, std::move(params)}); };
    const auto manca = [&](const Ref& r, Element e) { add(Check::UnknownReference, r.src, {text_param("codice", r.code), elements_param("elementi", e)}); };
    std::map<int, const Source*> visti;
    std::set<int> tolti;
    for (const RemovedNotice& r : p.notices.removed) tolti.insert(r.number);
    const std::unordered_map<Code, std::vector<Code>> chi = p.notices.notices.empty() ? std::unordered_map<Code, std::vector<Code>>() : owned_trips(p);
    std::set<Code> fatte;   // le corse fatte da una corsa di linea o da una scheda: si indicano con quel codice, se no il preavviso si perde alla prima versione nuova
    for (const auto& [c, v] : chi) fatte.insert(v.begin(), v.end());
    for (const TripNotice& n : p.notices.notices) {
        const auto numero = [&](const std::string& prima) {
            add(Check::DuplicateCode, n.src, {text_param("codice", std::to_string(n.number)), elements_param("elementi", Element::Notice), text_param("prima", prima)});
        };
        if (const auto [it, nuovo] = visti.emplace(n.number, &n.src); !nuovo) numero(it->second->file + " " + it->second->pointer);
        else if (tolti.count(n.number)) numero("preavvisi.json /tolti");
        else if (n.number > p.notices.last) numero("preavvisi.json /ultimo_numero (il numero e' oltre l'ultimo dato)");
        if (n.valid.to < n.valid.from) add(Check::InvertedPeriod, n.src, {date_param("dal", n.valid.from), date_param("al", n.valid.to)});
        for (const Ref& r : n.trips)
            if (!chi.count(r.code) && (!idx.trip(r.code) || fatte.count(r.code))) manca(r, Element::NoticeTrip);
        for (const Ref& r : n.lines)
            if (!p.line_register.line(r.code)) manca(r, Element::Line);
        if (n.lot && !idx.lot(n.lot->code) && !p.line_register.lot(n.lot->code)) manca(*n.lot, Element::Lot);
        if (n.company && !idx.company(n.company->code)) manca(*n.company, Element::Company);
    }
}

}  // namespace kzero
