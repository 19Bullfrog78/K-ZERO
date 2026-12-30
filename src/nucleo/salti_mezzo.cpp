// K-Zero - i salti del mezzo (vedi salti_mezzo.hpp).
#include "salti_mezzo.hpp"

#include <algorithm>

namespace kzero {

namespace {

const Vehicle* expected_vehicle(const ShiftDay& sd, const Index& idx) {
    if (sd.vehicle_source == VehicleSource::Day || sd.version->vehicle_mode != ShiftVehicleMode::Usual) return sd.planned_vehicle;
    return sd.planned && sd.planned->usual_vehicle ? idx.vehicle(sd.planned->usual_vehicle->code) : nullptr;
}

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
    const auto limit = [&](const Shift& s) -> std::optional<int> {
        const CompanySettings* x = idx_.settings(s.company.code);
        return x ? x->same_place_m : std::nullopt;
    };
    const std::optional<int> uno = limit(*j.shift), due = j.other ? limit(*j.other) : uno;
    if (j.metres && uno && due && *j.metres <= std::min(*uno, *due)) return;
    const auto [it, nuovo] = seen_.emplace(Key{j.before, j.after, j.version, j.other}, out_.size());
    if (nuovo) out_.push_back(std::move(j));
    out_[it->second].days.push_back(d);
}

void VehicleJumps::day(const std::vector<ShiftDay>& plan) {
    std::map<const Vehicle*, std::vector<const ShiftDay*>> con_mezzo;
    std::vector<std::vector<const ShiftDay*>> catene;
    for (const ShiftDay& sd : plan) {
        if (sd.shift->role != ShiftRole::Driver || !sd.vehicle_start) continue;   // nessun elemento usa il mezzo
        if (const Vehicle* v = expected_vehicle(sd, idx_)) con_mezzo[v].push_back(&sd);
        else catene.push_back({&sd});   // da assegnare o non noto: il turno da solo
    }
    // Nell'ordine dei turni del giorno, non dei puntatori: l'uscita e' sempre la stessa.
    for (const ShiftDay& sd : plan)
        for (auto& [v, turni] : con_mezzo)
            if (!turni.empty() && turni.front() == &sd) {
                catene.push_back(turni);
                break;
            }
    for (std::vector<const ShiftDay*>& catena : catene) {
        std::stable_sort(catena.begin(), catena.end(), [](const ShiftDay* a, const ShiftDay* b) { return *a->vehicle_start < *b->vehicle_start; });
        bool accavallati = false;   // il mezzo in due posti insieme: lo dice K-CTR-064, e la catena non si sa
        for (std::size_t k = 1; k < catena.size(); ++k) accavallati = accavallati || *catena[k]->vehicle_start < *catena[k - 1]->vehicle_end;
        if (accavallati) continue;
        const Day d = catena.front()->day;
        VehicleJump qui;   // dov'e' il mezzo adesso
        qui.from = catena.front()->version->start_place.code;
        const Shift* di_chi = catena.front()->shift;
        for (const ShiftDay* sd : catena)
            for (const PlannedItem& i : sd->items) {
                if (!i.uses_vehicle) continue;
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
        fine.shift = catena.back()->shift;
        fine.version = catena.back()->version;
        fine.to = catena.back()->version->end_place.code;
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
