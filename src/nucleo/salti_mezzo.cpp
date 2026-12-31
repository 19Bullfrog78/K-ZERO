// K-Zero - i salti del mezzo (vedi salti_mezzo.hpp).
#include "salti_mezzo.hpp"

#include <algorithm>

namespace kzero {

namespace {

}  // namespace

std::string item_words(const ShiftItem& i, Minutes start) {
    return i.is_trip ? "la corsa " + i.trip.trip.code + " (" + text_from_minutes(start) + ")" : "l'attivita' " + i.activity.type.code + " delle " + text_from_minutes(start);
}

void VehicleJumps::check(VehicleJump j, Day d) {
    if (j.from == j.to) return;
    const Place *a = idx_.place(j.from), *b = idx_.place(j.to);
    if (!a || !b) return;   // un luogo che non c'e' lo dice K-CTR-010
    j.private_place = a->is_private || b->is_private;
    if (!j.private_place && a->coord && b->coord) j.metres = air_km(*a->coord, *b->coord) * 1000.0;
    // Lo stesso posto per l'azienda; in un passaggio tra due aziende serve il numero di tutte e due, e vale il piu' piccolo.
    const CompanySettings* uno = idx_.settings(j.shift->company.code);
    if (same_place(j.from, j.to, uno, j.other ? idx_.settings(j.other->company.code) : uno, idx_)) return;
    const auto [it, nuovo] = seen_.emplace(Key{j.before, j.after, j.version, j.other}, out_.size());
    if (nuovo) out_.push_back(std::move(j));
    out_[it->second].days.push_back(d);
}

void VehicleJumps::day(const std::vector<ShiftDay>& plan) {
    // K-048: si va per pezzi veri, non per turni interi: nel buco di una corsa annullata il mezzo puo' essere andato altrove. Senza corse annullate un turno e' un pezzo solo.
    struct Pezzo {
        const ShiftDay* sd = nullptr;
        Span span;
    };
    std::map<const Vehicle*, std::vector<Pezzo>> con_mezzo;
    std::vector<std::vector<Pezzo>> catene;
    for (const ShiftDay& sd : plan) {
        if (sd.shift->role != ShiftRole::Driver || !sd.vehicle_start) continue;   // nessun elemento vero usa il mezzo
        const Vehicle* v = expected_vehicle(sd, idx_);
        if (!v) catene.emplace_back();   // da assegnare o non noto: il turno da solo
        std::vector<Pezzo>& dove = v ? con_mezzo[v] : catene.back();
        for (const Span& s : real_spans(sd, true)) dove.push_back({&sd, s});
    }
    // Nell'ordine dei turni del giorno, non dei puntatori: l'uscita e' sempre la stessa.
    for (const ShiftDay& sd : plan)
        for (auto& [v, pezzi] : con_mezzo)
            if (!pezzi.empty() && pezzi.front().sd == &sd) {
                catene.push_back(pezzi);
                break;
            }
    for (std::vector<Pezzo>& catena : catene) {
        std::stable_sort(catena.begin(), catena.end(), [](const Pezzo& a, const Pezzo& b) { return a.span.start < b.span.start; });
        bool accavallati = false;   // il mezzo in due posti insieme: lo dice K-CTR-064, e la catena non si sa
        for (std::size_t k = 1; k < catena.size(); ++k) accavallati = accavallati || catena[k].span.start < catena[k - 1].span.end;
        if (accavallati) continue;
        const Day d = catena.front().sd->day;
        VehicleJump qui;   // dov'e' il mezzo adesso
        qui.from = catena.front().sd->version->start_place.code;
        const Shift* di_chi = catena.front().sd->shift;
        for (const auto& [sd, span] : catena)
            for (const PlannedItem& i : sd->items) {
                if (!i.uses_vehicle || !i.real() || i.start < span.start || i.end > span.end) continue;
                VehicleJump j = qui;
                j.kind = di_chi == sd->shift ? VehicleJump::Kind::Inside : VehicleJump::Kind::Handover;
                j.shift = sd->shift;
                j.version = sd->version;
                j.other = di_chi == sd->shift ? nullptr : di_chi;
                j.after = i.item;
                j.after_start = i.start;
                j.to = start_place(i);
                check(std::move(j), d);
                qui.before = i.item;
                qui.before_start = i.start;
                qui.from = end_place(i);
                di_chi = sd->shift;
            }
        VehicleJump fine = qui;
        fine.kind = VehicleJump::Kind::End;
        fine.shift = catena.back().sd->shift;
        fine.version = catena.back().sd->version;
        fine.to = catena.back().sd->version->end_place.code;
        check(std::move(fine), d);
    }
}

std::vector<VehicleJump> vehicle_jumps(const Planner& plan) {
    VehicleJumps j(plan.index());
    const DateRange& r = plan.days().period();
    for (Day d = r.from; d <= r.to; ++d) j.day(plan.day(d));
    return j.found();
}

}  // namespace kzero
