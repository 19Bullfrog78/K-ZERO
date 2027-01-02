// K-Zero - turni del giorno: chi fa ogni turno in una data (vedi turni.hpp).
#include "turni.hpp"

#include <algorithm>
#include <set>
#include <tuple>

#include "schede.hpp"

namespace kzero {

const Source& ShiftDay::person_position() const {
    switch (person_source) {
        case PersonSource::Day: return person_assignment->src;
        case PersonSource::Fixed: return fixed->src;
        case PersonSource::Rotation: return rotation.rotation->rows[rotation.row].src;   // la riga della persona
        case PersonSource::None: break;
    }
    return shift->src;
}

const Source& ShiftDay::vehicle_position() const {
    switch (vehicle_source) {
        case VehicleSource::Day: return vehicle_assignment->src;
        case VehicleSource::Shift:
        case VehicleSource::Usual: return version->vehicle_src;
        case VehicleSource::None: break;
    }
    return shift->src;
}

bool version_uses_trip(const ShiftVersion& v, const Code& trip) {
    return std::any_of(v.items.begin(), v.items.end(), [&](const ShiftItem& i) { return i.is_trip && i.trip.trip.code == trip; });
}
bool shift_uses_trip(const Shift& s, const Code& trip) {
    return std::any_of(s.versions.begin(), s.versions.end(), [&](const ShiftVersion& v) { return version_uses_trip(v, trip); });
}

bool version_dates_in(const Shift& s, const ShiftVersion& v, DateRange period) {
    if (s.closing) period.to = std::min(period.to, s.closing->from - 1);
    if (period.to < period.from) return false;
    return v.when.empty() || std::any_of(v.when.begin(), v.when.end(), [&](const ShiftPeriod& p) {
               return (!p.from || *p.from <= period.to) && (!p.to || *p.to >= period.from);
           });
}

double loaded_km(const ShiftDay& sd) {
    double t = 0;
    for (const PlannedItem& it : sd.items) t += it.loaded_km;
    return t;
}

double empty_km(const ShiftDay& sd) {
    double t = 0;
    for (const PlannedItem& it : sd.items) t += it.empty_km;
    return t;
}

int unknown_km_parts(const ShiftDay& sd) {
    int n = 0;
    for (const PlannedItem& it : sd.items) n += it.km_known ? 0 : 1;
    return n;
}

bool same_place(const Code& a, const Code& b, const CompanySettings* one, const CompanySettings* two, const Index& idx) {
    if (a == b) return true;
    const Place *x = idx.place(a), *y = idx.place(b);
    if (!x || !y || x->is_private || y->is_private || !x->coord || !y->coord || !one || !one->same_place_m || !two || !two->same_place_m) return false;
    return air_km(*x->coord, *y->coord) * 1000.0 <= std::min(*one->same_place_m, *two->same_place_m);
}

const Vehicle* expected_vehicle(const ShiftDay& sd, const Index& idx) {
    if (sd.vehicle_source == VehicleSource::Day || sd.version->vehicle_mode != ShiftVehicleMode::Usual) return sd.planned_vehicle;
    return sd.planned && sd.planned->usual_vehicle ? idx.vehicle(sd.planned->usual_vehicle->code) : nullptr;
}

// --- Le corse annullate (K-048) ------------------------------------------------------------------------------------

std::vector<Span> real_spans(const ShiftDay& sd, bool vehicle) {
    if (vehicle && std::none_of(sd.items.begin(), sd.items.end(), [](const PlannedItem& i) { return i.uses_vehicle; })) vehicle = false;
    std::vector<Span> v;
    bool open = false;
    for (const PlannedItem& i : sd.items) {
        if (i.cancelled) open = false;
        if (!i.real() || (vehicle && !i.uses_vehicle)) continue;
        if (open) {
            v.back().start = std::min(v.back().start, i.start);
            v.back().end = std::max(v.back().end, i.end);
        } else {
            v.push_back({i.start, i.end});
        }
        open = true;
    }
    return v;
}

std::vector<Hole> cancelled_holes(const ShiftDay& sd, bool vehicle) {
    std::vector<Hole> v;
    if (!sd.has_cancelled) return v;
    if (vehicle && std::none_of(sd.items.begin(), sd.items.end(), [](const PlannedItem& i) { return i.uses_vehicle; })) vehicle = false;
    Minutes from = sd.usual_start;
    const PlannedItem* item = nullptr;   // la prima cosa annullata del buco: una corsa, se c'e'
    bool uses = false;
    const auto close = [&](Minutes to) {
        if (item && (uses || !vehicle) && from < to) v.push_back({{from, to}, item});
        item = nullptr;
        uses = false;
    };
    for (const PlannedItem& i : sd.items) {
        if (i.cancelled) {
            if (i.cancelled->state == CancelState::ToReorganize) continue;   // un fatto, un avviso (K-CTR-260)
            if (!item || (!item->trip && i.trip)) item = &i;
            uses = uses || i.uses_vehicle;
        } else if (i.real() && (!vehicle || i.uses_vehicle)) {
            close(i.start);
            from = std::max(from, i.end);
        }
    }
    close(sd.usual_end);
    return v;
}

Minutes idle_minutes(const ShiftDay& sd) {
    Minutes t = 0;
    if (sd.has_cancelled) {   // una cosa annullata non e' "fermo", e una vera puo' starci dentro; le pause saltate e le cose fuori dalla giornata non contano
        std::optional<Minutes> end;
        if (sd.stays_home) return 0;
        for (const PlannedItem& i : sd.items) {
            if (i.skipped || i.outside) continue;
            if (end) t += std::max(0, i.start - *end);
            end = std::max(end.value_or(i.end), i.end);
        }
        return t;
    }
    for (std::size_t i = 1; i < sd.items.size(); ++i) t += std::max(0, sd.items[i].start - sd.items[i - 1].end);
    return t;
}

const Code& end_place(const PlannedItem& it) {
    if (it.trip) return it.trip->passages[it.to].place.code;
    const ShiftActivity& a = it.item->activity;
    return a.to_place ? a.to_place->code : a.place.code;
}

const Code& start_place(const PlannedItem& it) {
    if (it.trip) return it.trip->passages[it.from].place.code;
    return it.item->activity.place.code;
}

// --- Pezzi di corsa ----------------------------------------------------------------------------------------------

namespace {

// Passaggio della corsa che corrisponde al punto: indice, oppure il problema.
PartProblem find_point(const TripPoint& p, const Trip& t, std::size_t& index) {
    std::size_t found = 0;
    for (std::size_t i = 0; i < t.passages.size(); ++i) {
        const Passage& ps = t.passages[i];
        if (ps.place.code != p.place.code) continue;
        if (p.time && ps.time != *p.time) continue;
        if (found++ == 0) index = i;
    }
    if (found == 0) return PartProblem::PlaceNotOnTrip;
    if (found > 1) return PartProblem::Ambiguous;
    return PartProblem::None;
}

}  // namespace

PartResolution resolve_part(const ShiftTrip& part, const Trip& trip) {
    PartResolution r;
    if (trip.passages.empty()) {
        r.problem = PartProblem::PlaceNotOnTrip;
        r.bad = part.from ? &*part.from : part.to ? &*part.to : nullptr;
        return r;
    }
    r.from = 0;
    r.to = trip.passages.size() - 1;
    if (part.from) {
        r.problem = find_point(*part.from, trip, r.from);
        if (r.problem != PartProblem::None) {
            r.bad = &*part.from;
            return r;
        }
    }
    if (part.to) {
        r.problem = find_point(*part.to, trip, r.to);
        if (r.problem != PartProblem::None) {
            r.bad = &*part.to;
            return r;
        }
    }
    if ((part.from || part.to) && r.from >= r.to) {
        r.problem = PartProblem::Reversed;
        r.bad = part.to ? &*part.to : &*part.from;
    }
    return r;
}

// --- Usi dei mezzi, requisiti di guida, autorizzazioni ----------------------------------------------------------

std::optional<std::vector<Code>> allowed_uses(const Service& s, ServiceKind kind, const Index& idx) {
    const auto codes = [](const std::vector<Ref>& refs) {
        std::vector<Code> v;
        for (const Ref& r : refs) v.push_back(r.code);
        return v;
    };
    const auto has_kind = [kind](const std::vector<ServiceKind>& kinds) {
        return std::find(kinds.begin(), kinds.end(), kind) != kinds.end();
    };
    if (const Regulation* r = idx.regulation_of(s); r && r->vehicle_uses)
        for (const ServiceUses& u : r->vehicle_uses->values)
            if (has_kind(u.kinds)) return codes(u.uses);
    const Contract* c = idx.contract(s.contract.code);
    if (const Norms* n = c ? idx.norms_of(c->company.code) : nullptr)
        for (const ServiceUsesNorm& u : n->service_uses)
            if (has_kind(u.value.kinds)) return codes(u.value.uses);
    return std::nullopt;
}

UsesByKind allowed_uses_by_kind(const Service& s, const Index& idx) {
    UsesByKind v;
    for (const ServiceKind k : possible_kinds(s.kind)) v.push_back(allowed_uses(s, k, idx));
    return v;
}

KindRequirements kind_requirements(const Package& p) {
    KindRequirements k;
    const auto with_kinds = [](const std::optional<ConditionsRule>& r) {
        return r && std::any_of(r->conditions.begin(), r->conditions.end(),
                                [](const PassengerCondition& c) { return !c.service_kinds.empty(); });
    };
    for (const Regulation& r : p.regulations) {
        if (r.vehicle_uses && !r.vehicle_uses->values.empty()) k.vehicle_uses.push_back(&r);
        if (r.client_authorization && !r.client_authorization->kinds.empty()) k.client_authorization.push_back(&r);
        if (with_kinds(r.assistant) || with_kinds(r.adult_at_dropoff)) k.conditions.push_back(&r);
    }
    for (const Norms& n : p.norms)
        if (!n.service_uses.empty()) k.service_uses.push_back(&n);
    for (const Vehicle& v : p.vehicles)
        if (v.constraint && !v.constraint->kinds.empty()) k.constraints.push_back(&v);
    return k;
}

namespace {

bool has_licence(const Person& p, const Code& type) {
    for (const Licence& l : p.licences)
        if (l.type.code == type) return true;
    return false;
}

bool valid_licence(const Person& p, const Code& type, Day d) {
    for (const Licence& l : p.licences)
        if (l.type.code == type && l.valid_on(d)) return true;
    return false;
}

const Licence* licence_of(const Person& p, const Code& type) {
    for (const Licence& l : p.licences)
        if (l.type.code == type) return &l;
    return nullptr;
}

bool requirement_matches(const DrivingRequirement& r, const Vehicle& v) {
    if (std::find(r.categories.begin(), r.categories.end(), v.category) == r.categories.end()) return false;
    if (r.min_seats && v.seats < *r.min_seats) return false;
    if (r.max_seats && v.seats > *r.max_seats) return false;
    if (r.trailer && *r.trailer != v.trailer) return false;
    if (!r.uses.empty()) {
        // L'uso della carta di circolazione o un uso autorizzato (distrazione), con qualunque data: prudenza.
        bool any = false;
        for (const Ref& u : r.uses) {
            any = any || (v.use && v.use->code == u.code);
            for (const UseAuthorization& a : v.use_authorizations) any = any || a.use.code == u.code;
        }
        if (!any) return false;
    }
    return true;
}

bool alternative_applies(const LicenceAlternative& a, const Vehicle& v) {
    if (a.max_seats && v.seats > *a.max_seats) return false;
    if (a.max_length_m && (!v.dims.length_m || *v.dims.length_m > *a.max_length_m)) return false;
    return true;
}

}  // namespace

LicenceResult check_licences(const Person& p, const Vehicle& v, const Norms& n, Day d) {
    LicenceResult expired;
    for (const DrivingRequirement& r : n.requirements) {
        if (!requirement_matches(r, v)) continue;
        const LicenceAlternative* static_ok = nullptr;
        bool day_ok = false;
        for (const LicenceAlternative& a : r.alternatives) {
            if (!alternative_applies(a, v)) continue;
            bool all = !a.licences.empty(), all_valid = !a.licences.empty();
            for (const Ref& l : a.licences) {
                all = all && has_licence(p, l.code);
                all_valid = all_valid && valid_licence(p, l.code, d);
            }
            if (all && !static_ok) static_ok = &a;
            day_ok = day_ok || all_valid;
        }
        if (!static_ok) return {LicenceStatus::Missing, &r, nullptr};
        if (!day_ok && expired.status == LicenceStatus::Ok) {
            expired.status = LicenceStatus::Expired;
            expired.requirement = &r;
            for (const Ref& l : static_ok->licences)
                if (!valid_licence(p, l.code, d)) {
                    expired.expired = licence_of(p, l.code);
                    break;
                }
        }
    }
    return expired;
}

std::vector<RequiredAuthorization> required_authorizations(const ShiftDay& sd, const Index& idx) {
    std::vector<RequiredAuthorization> out;
    std::map<Code, std::size_t> clients;
    for (const PlannedItem& it : sd.items) {
        if (!it.trip || !it.real()) continue;
        for (const Ref& sr : it.trip->services) {
            const Service* s = idx.service(sr.code);
            const Contract* c = s ? idx.contract(s->contract.code) : nullptr;
            const Regulation* r = c ? idx.regulation(c->regulation.code) : nullptr;
            if (!r || !r->client_authorization) continue;
            // K-017: per ogni tipo possibile del servizio (uno solo se noto).
            const auto& kinds = r->client_authorization->kinds;
            bool yes = false, no = false;
            for (const ServiceKind k : possible_kinds(s->kind)) (std::find(kinds.begin(), kinds.end(), k) != kinds.end() ? yes : no) = true;
            const Outcome required = outcome_of(yes, no);
            if (required == Outcome::No) continue;
            const auto [pos, inserted] = clients.emplace(c->client.code, out.size());
            if (inserted) out.push_back({c, s, required});
            else if (out[pos->second].required == Outcome::Unverified && required == Outcome::Yes) out[pos->second] = {c, s, required};
        }
    }
    return out;
}

// --- Il piano di un giorno ---------------------------------------------------------------------------------------

Planner::Planner(const Package& p) : p_(p), idx_(p), days_(idx_, p.manifest.period), cancelled_(p, idx_, days_), line_days_(p, idx_) {
    for (const Service& s : p.services) service_uses_.emplace(&s, allowed_uses_by_kind(s, idx_));
    // Rotazioni: turni di ogni passo e persona di ogni riga cercati una volta sola (un turno doppio vale il primo, come
    // nell'indice; un turno che non esiste si salta: K-CTR-010).
    std::unordered_map<Code, std::size_t> shift_pos;
    for (std::size_t i = 0; i < p.shifts.size(); ++i) shift_pos.emplace(p.shifts[i].code, i);
    for (const Rotation& r : p.rotations) {
        std::vector<RotationRowPlan> rows;
        for (const RotationRow& row : r.rows) {
            RotationRowPlan rp;
            rp.person = idx_.person(row.person.code);
            for (const RotationStep& st : row.steps) {
                std::vector<std::size_t> shifts;
                if (!st.rest)
                    for (const Ref& sh : st.shifts) {
                        const auto it = shift_pos.find(sh.code);
                        if (it != shift_pos.end()) shifts.push_back(it->second);
                    }
                rp.steps.push_back(std::move(shifts));
            }
            rows.push_back(std::move(rp));
        }
        rotation_plan_.push_back(std::move(rows));
    }
    card_trips_ = card_trips(p);
    for (const Shift& s : p.shifts)
        for (const ShiftVersion& v : s.versions)
            for (const ShiftItem& item : v.items) {
                if (!item.is_trip) {
                    if (item.activity.serves.empty()) continue;
                    std::vector<const ShiftItem*>& corse = serves_[&item];
                    for (const ShiftItem& other : v.items)
                        if (other.is_trip && std::any_of(item.activity.serves.begin(), item.activity.serves.end(), [&](const Ref& r) { return r.code == other.trip.trip.code; }))
                            corse.push_back(&other);
                    continue;
                }
                TripItem ti;
                ti.trip = idx_.trip(item.trip.trip.code);
                if (ti.trip) {
                    ti.days = days_.days_of(ti.trip->calendar.code);
                    ti.part = resolve_part(item.trip, *ti.trip);
                }
                trip_items_.emplace(&item, ti);
            }
    for (const DayAssignment& a : p.day_assignments) day_assignments_[{a.date, a.shift.code}].push_back(&a);
    for (const FixedAssignment& f : p.fixed) fixed_[f.shift.code].push_back(&f);
    for (const Absence& a : p.absences) absences_[a.person.code].push_back(&a);
    for (const VehicleStop& s : p.stops) stops_[s.vehicle.code].push_back(&s);
}

namespace {

// Un fatto che vale nei giorni [from, to], ogni giorno dalle start alle end (senza orari: tutto il giorno), si
// sovrappone all'intervallo assoluto [a, b) del turno? Si guardano anche il giorno prima e quello dopo (orari oltre
// le 24:00 e turni a cavallo della mezzanotte).
bool overlaps(DateRange days, const std::optional<Minutes>& start, const std::optional<Minutes>& end, Day d, long long a,
              long long b) {
    for (Day k = d - 1; k <= d + 1; ++k) {
        if (k < days.from || k > days.to) continue;
        const long long s = absolute(k, start.value_or(0));
        const long long e = absolute(k, end.value_or(1440));
        if (s < b && a < e) return true;
    }
    return false;
}

// La persona e' disponibile per tutto il turno? Se per quel giorno vale almeno una riga di disponibilita', il turno
// deve stare dentro una fascia di quel giorno della settimana; senza righe per quel giorno, nessun limite.
bool available(const Person& p, Day d, Minutes start, Minutes end) {
    bool declared = false;
    for (const Availability& a : p.availability) {
        if (!a.covers_date(d)) continue;
        declared = true;
        if (a.days.has(weekday_of(d)) && start >= a.start && end <= a.end) return true;
    }
    return !declared;
}

}  // namespace

void Planner::resolve_person(ShiftDay& sd) const {
    const Code& code = sd.shift->code;
    const auto da = day_assignments_.find({sd.day, code});
    if (da != day_assignments_.end()) sd.day_candidates = da->second;
    for (const DayAssignment* a : sd.day_candidates)
        if (a->person) {
            sd.planned = idx_.person(a->person->code);
            sd.person_source = PersonSource::Day;
            sd.person_assignment = a;
            break;
        }
    const auto fx = fixed_.find(code);
    if (fx != fixed_.end())
        for (const FixedAssignment* f : fx->second)
            if (days_.active(f->calendar.code, sd.day)) sd.fixed_candidates.push_back(f);
    if (sd.person_source == PersonSource::None && !sd.fixed_candidates.empty()) {
        sd.planned = idx_.person(sd.fixed_candidates.front()->person.code);
        sd.person_source = PersonSource::Fixed;
        sd.fixed = sd.fixed_candidates.front();
    }
    if (sd.person_source == PersonSource::None && !sd.rotation_candidates.empty()) {
        sd.rotation = sd.rotation_candidates.front();
        sd.planned = sd.rotation.person;
        sd.person_source = PersonSource::Rotation;
    }
    sd.person = sd.planned;
}

// Fatti con le date sulla persona prevista che non dipendono dal mezzo ne' dal tipo di servizio: assenza, disponibilita',
// prestito. Sempre certi.
void Planner::person_facts(ShiftDay& sd) const {
    const Person* p = sd.planned;
    if (!p) return;
    // K-048: solo quando c'e' una cosa vera da fare. Un fatto che tocca solo le cose annullate si dice (K-CTR-259), ma non toglie la persona.
    const std::vector<Span> vere = real_spans(sd, false);
    const auto assente = [&](const std::vector<Span>& quando) -> const Absence* {
        const auto ab = absences_.find(p->code);
        if (ab != absences_.end())
            for (const Absence* x : ab->second)
                for (const Span& s : quando)
                    if (overlaps(x->days, x->start, x->end, sd.day, absolute(sd.day, s.start), absolute(sd.day, s.end))) return x;
        return nullptr;
    };
    const auto disponibile = [&](const std::vector<Span>& quando) {
        return std::all_of(quando.begin(), quando.end(), [&](const Span& s) { return available(*p, sd.day, s.start, s.end); });
    };
    if (sd.absence = assente(vere); sd.absence) sd.person_impediment = PersonImpediment::Absent;
    if (sd.person_impediment == PersonImpediment::None && !disponibile(vere)) sd.person_impediment = PersonImpediment::OutsideAvailability;
    if (sd.has_cancelled && sd.person_impediment == PersonImpediment::None) {
        std::vector<Span> buchi;
        for (const Hole& h : cancelled_holes(sd, false)) buchi.push_back(h.span);
        sd.absence_if_back = assente(buchi);
        sd.unavailable_if_back = !sd.absence_if_back && !disponibile(buchi);
    }
    if (vere.empty()) return;
    if (sd.person_impediment == PersonImpediment::None && p->company.code != sd.shift->company.code) {
        const Loan* any = nullptr;
        bool covered = false;
        for (const Loan& l : p->loans)
            if (l.company.code == sd.shift->company.code) {
                if (!any) any = &l;
                covered = covered || l.covers(sd.day);
            }
        if (any && !covered) {   // senza nessun prestito a quell'azienda e' un errore (K-CTR-073), non un fatto
            sd.person_impediment = PersonImpediment::LoanNotValid;
            sd.person_loan = any;
        }
    }
    // Un fatto con le date colpisce un turno ricorrente: quel giorno il turno e' scoperto (avviso). Su
    // un'assegnazione del singolo giorno la persona resta: e' un errore (K-CTR-067).
    if (sd.person_impediment != PersonImpediment::None && sd.person_source != PersonSource::Day) sd.person = nullptr;
}

// Fatti con le date sull'autista che dipendono dal mezzo del turno: abilitazione scaduta per quel mezzo, autorizzazione del
// committente scaduta (chiesta per tipo di servizio). Ci sono solo se il mezzo c'e': con il mezzo non verificato (K-017) anche
// il fatto non e' verificato; l'autorizzazione chiesta solo per alcuni tipi possibili non e' verificata.
void Planner::person_vehicle_facts(ShiftDay& sd) const {
    const Person* p = sd.planned;
    if (!p || sd.person_impediment != PersonImpediment::None || sd.shift->role != ShiftRole::Driver || !sd.vehicle || !sd.any_real()) return;
    bool certain = true;
    if (const Norms* n = idx_.norms_of(sd.shift->company.code)) {
        const LicenceResult r = check_licences(*p, *sd.vehicle, *n, sd.day);
        if (r.status == LicenceStatus::Expired) {
            sd.person_impediment = PersonImpediment::LicenceExpired;
            sd.licence = r.expired;
        }
    }
    if (sd.person_impediment == PersonImpediment::None) {
        const ClientAuthorization* possible = nullptr;   // scaduta, per un'autorizzazione chiesta solo per alcuni tipi
        for (const RequiredAuthorization& ra : required_authorizations(sd, idx_)) {
            const ClientAuthorization* any = nullptr;
            bool valid = false;
            for (const ClientAuthorization& x : p->authorizations)
                if (x.client.code == ra.contract->client.code) {
                    if (!any) any = &x;
                    valid = valid || x.valid_on(sd.day);
                }
            if (!any || valid) continue;   // senza nessuna autorizzazione e' un errore (K-CTR-068), non un fatto
            if (ra.required == Outcome::Yes) {
                sd.person_impediment = PersonImpediment::AuthorizationExpired;
                sd.authorization = any;
                break;
            }
            if (!possible) possible = any;
        }
        if (sd.person_impediment == PersonImpediment::None && possible) {
            sd.person_impediment = PersonImpediment::AuthorizationExpired;
            sd.authorization = possible;
            certain = false;
        }
    }
    if (sd.person_impediment == PersonImpediment::None) return;
    certain = certain && sd.vehicle_verified;
    sd.person_fact_verified = certain;
    if (sd.person_source == PersonSource::Day) return;   // la persona resta: e' un errore (K-CTR-067)
    if (certain) sd.person = nullptr;
    else sd.person_verified = false;   // tiene la persona prevista
}

void Planner::resolve_vehicle(ShiftDay& sd) const {
    if (sd.shift->role != ShiftRole::Driver) return;
    for (const DayAssignment* a : sd.day_candidates)
        if (a->vehicle) {
            sd.planned_vehicle = idx_.vehicle(a->vehicle->code);
            sd.vehicle_source = VehicleSource::Day;
            sd.vehicle_assignment = a;
            break;
        }
    if (sd.vehicle_source == VehicleSource::None) {
        switch (sd.version->vehicle_mode) {
            case ShiftVehicleMode::Specific:
                sd.vehicle_source = VehicleSource::Shift;
                if (sd.version->vehicle) sd.planned_vehicle = idx_.vehicle(sd.version->vehicle->code);
                break;
            case ShiftVehicleMode::Usual:
                sd.vehicle_source = VehicleSource::Usual;
                if (sd.person && sd.person->usual_vehicle) sd.planned_vehicle = idx_.vehicle(sd.person->usual_vehicle->code);
                break;
            case ShiftVehicleMode::ToAssign:
            case ShiftVehicleMode::None: break;
        }
    }
    sd.vehicle = sd.planned_vehicle;
}

void Planner::vehicle_facts(ShiftDay& sd) const {
    const Vehicle* v = sd.planned_vehicle;
    if (!v) return;
    // K-048: come per la persona, solo quando il mezzo serve a una cosa vera.
    const std::vector<Span> vere = real_spans(sd, true);
    const auto fermo = [&](const std::vector<Span>& quando) -> const VehicleStop* {
        const auto st = stops_.find(v->code);
        if (st != stops_.end())
            for (const VehicleStop* s : st->second)
                for (const Span& q : quando)
                    if (overlaps(s->days, s->start, s->end, sd.day, absolute(sd.day, q.start), absolute(sd.day, q.end))) return s;
        return nullptr;
    };
    if (sd.stop = fermo(vere); sd.stop) sd.vehicle_impediment = VehicleImpediment::Stopped;
    if (sd.has_cancelled && sd.vehicle_impediment == VehicleImpediment::None) {
        std::vector<Span> buchi;
        for (const Hole& h : cancelled_holes(sd, true)) buchi.push_back(h.span);
        sd.stop_if_back = fermo(buchi);
    }
    if (vere.empty()) return;
    if (sd.vehicle_impediment == VehicleImpediment::None && v->company.code != sd.shift->company.code) {
        const Loan* any = nullptr;
        bool covered = false;
        for (const Loan& l : v->loans)
            if (l.company.code == sd.shift->company.code) {
                if (!any) any = &l;
                covered = covered || l.covers(sd.day);
            }
        if (any && !covered) {
            sd.vehicle_impediment = VehicleImpediment::LoanNotValid;
            sd.vehicle_loan = any;
        }
    }
    // L'uso del mezzo che chiede il servizio dipende dal tipo di servizio (K-014): per ogni tipo possibile (K-017). Il primo
    // servizio per cui il mezzo non va con certezza decide; se nessuno e' certo, il primo per cui non va con alcuni tipi lo rende
    // non verificato.
    const UseAuthorization* possible = nullptr;
    if (sd.vehicle_impediment == VehicleImpediment::None && v->use) {
        for (const PlannedItem& it : sd.items) {
            if (!it.trip || !it.real() || sd.vehicle_impediment != VehicleImpediment::None) continue;
            for (const Ref& sr : it.trip->services) {
                const Service* s = idx_.service(sr.code);
                if (!s) continue;
                bool yes = false, no = false;
                const UseAuthorization* failing = nullptr;
                for (const std::optional<std::vector<Code>>& allowed : uses_of(*s)) {
                    const auto ok = [&allowed](const Code& u) { return std::find(allowed->begin(), allowed->end(), u) != allowed->end(); };
                    const UseAuthorization* any = nullptr;
                    bool valid = false;
                    if (allowed && !ok(v->use->code))
                        for (const UseAuthorization& x : v->use_authorizations)
                            if (ok(x.use.code)) {
                                if (!any) any = &x;
                                valid = valid || (sd.day >= x.period.from && sd.day <= x.period.to);
                            }
                    // Senza nessuna autorizzazione e' un errore (K-CTR-069), non un fatto.
                    if (any && !valid) {
                        yes = true;
                        if (!failing) failing = any;
                    } else {
                        no = true;
                    }
                }
                const Outcome o = outcome_of(yes, no);
                if (o == Outcome::Yes) {
                    sd.vehicle_impediment = VehicleImpediment::UseNotAuthorized;
                    sd.use_authorization = failing;
                    break;
                }
                if (o == Outcome::Unverified && !possible) possible = failing;
            }
        }
        if (sd.vehicle_impediment == VehicleImpediment::None && possible) {
            sd.vehicle_impediment = VehicleImpediment::UseNotAuthorized;
            sd.use_authorization = possible;
            sd.vehicle_fact_verified = false;
        }
    }
    if (sd.vehicle_impediment == VehicleImpediment::None || sd.vehicle_source == VehicleSource::Day) return;
    // Su un turno ricorrente il mezzo non c'e' quel giorno; con il fatto non verificato il turno tiene il mezzo previsto.
    if (sd.vehicle_fact_verified) sd.vehicle = nullptr;
    else sd.vehicle_verified = false;
}

void Planner::aboard(ShiftDay& sd, const std::vector<ShiftDay>& day) const {
    // Il mezzo e' quello del primo turno da autista (nell'ordine dei turni) che fa un pezzo delle stesse corse, per la prima corsa
    // del turno che ne ha uno. K-017: un mezzo non verificato puo' non esserci, e allora sarebbe quello dopo: si raccolgono i
    // mezzi possibili fino al primo certo; tutti uguali = certo.
    std::vector<const Vehicle*> possible;
    bool certain = false;
    for (const PlannedItem& it : sd.items) {
        if (!it.trip || !it.real() || certain) continue;
        for (const ShiftDay& other : day) {
            if (other.shift->role != ShiftRole::Driver || !other.vehicle) continue;
            const bool shares = std::any_of(other.items.begin(), other.items.end(),
                                            [&it](const PlannedItem& o) { return o.real() && o.trip == it.trip && o.from < it.to && it.from < o.to; });
            if (!shares) continue;
            possible.push_back(other.vehicle);
            if (other.vehicle_verified) {
                certain = true;
                break;
            }
        }
    }
    if (!certain) possible.push_back(nullptr);   // nessun mezzo, se quelli non verificati non ci sono
    sd.aboard = possible.front();
    sd.aboard_verified = std::all_of(possible.begin(), possible.end(), [&possible](const Vehicle* v) { return v == possible.front(); });
    // Il secondo autista deve avere le abilitazioni per quel mezzo (per ognuno dei mezzi possibili).
    if (sd.shift->role != ShiftRole::SecondDriver || !sd.person || sd.person_impediment != PersonImpediment::None) return;
    const Norms* n = idx_.norms_of(sd.shift->company.code);
    if (!n) return;
    bool yes = false, no = false;
    const Licence* expired = nullptr;
    for (const Vehicle* v : possible) {
        const LicenceResult r = v ? check_licences(*sd.person, *v, *n, sd.day) : LicenceResult{};
        if (r.status == LicenceStatus::Expired) {
            yes = true;
            if (!expired) expired = r.expired;
        } else {
            no = true;
        }
    }
    const Outcome o = outcome_of(yes, no);
    if (o == Outcome::No) return;
    sd.person_impediment = PersonImpediment::LicenceExpired;
    sd.licence = expired;
    sd.person_fact_verified = o == Outcome::Yes;
    if (sd.person_source == PersonSource::Day) return;
    if (o == Outcome::Yes) sd.person = nullptr;
    else sd.person_verified = false;
}

bool Planner::activity_day(const ShiftActivity& a, Day d) const {
    if ((a.calendar && !days_.active(a.calendar->code, d)) || (a.days && !a.days->has(weekday_of(d)))) return false;
    return std::all_of(a.only_with.begin(), a.only_with.end(), [&](const Ref& t) { return line_days_.is_day_of(t.code, d); }) &&
           std::none_of(a.not_with.begin(), a.not_with.end(), [&](const Ref& t) { return line_days_.is_day_of(t.code, d); });
}

bool Planner::item_on(const ShiftItem& item, Day d) const {
    if (!item.is_trip) {
        const ShiftActivity& a = item.activity;
        if (!activity_day(a, d)) return false;
        if (a.serves.empty()) return true;
        const auto it = serves_.find(&item);
        return it != serves_.end() && std::any_of(it->second.begin(), it->second.end(), [&](const ShiftItem* t) { return item_on(*t, d); });
    }
    if (cancelled_.on(item.trip.trip.code, d)) return false;
    const auto it = trip_items_.find(&item);
    if (it == trip_items_.end()) {   // elemento che non viene dai turni del pacchetto
        const Trip* t = idx_.trip(item.trip.trip.code);
        return t && days_.active(t->calendar.code, d) && resolve_part(item.trip, *t).problem == PartProblem::None;
    }
    const TripItem& ti = it->second;
    return ti.trip && days_.active(ti.days, d) && ti.part.problem == PartProblem::None;
}

const Cancellation* Planner::item_cancelled(const ShiftItem& item, Day d) const {
    if (cancelled_.none()) return nullptr;
    if (item.is_trip) {
        const Cancellation* c = cancelled_.on(item.trip.trip.code, d);
        const auto it = trip_items_.find(&item);
        return c && it != trip_items_.end() && it->second.trip && it->second.part.problem == PartProblem::None ? c : nullptr;
    }
    const ShiftActivity& a = item.activity;
    if (a.serves.empty() || !activity_day(a, d)) return nullptr;
    const auto it = serves_.find(&item);
    if (it == serves_.end()) return nullptr;
    // Se una delle sue corse gira l'attivita' si fa. Se no, tra le annullate conta la piu' prudente: senza conferma l'autista si presenta anche per lei.
    const Cancellation* c = nullptr;
    const auto prudenza = [](const Cancellation& x) { return x.state == CancelState::ToReorganize ? 2 : x.state == CancelState::Confirmed ? 0 : 1; };
    for (const ShiftItem* t : it->second) {
        if (item_on(*t, d)) return nullptr;
        if (const Cancellation* x = item_cancelled(*t, d); x && (!c || prudenza(*x) > prudenza(*c))) c = x;
    }
    return c;
}

const UsesByKind& Planner::uses_of(const Service& s) const {
    const auto it = service_uses_.find(&s);
    if (it != service_uses_.end()) return it->second;
    static const UsesByKind nessuna_regola;   // servizio che non e' nel pacchetto
    return nessuna_regola;
}

const ShiftVersion* Planner::version_on(const Shift& s, Day d) const {
    if (s.closed_on(d)) return nullptr;
    const ShiftVersion* quale = nullptr;
    for (const ShiftVersion& v : s.versions)
        if ((!quale || v.number < quale->number) && days_.active(v.calendar.code, d) && v.covers(d)) quale = &v;
    return quale;
}

bool Planner::shift_on(const Shift& s, Day d) const {
    const ShiftVersion* v = version_on(s, d);
    return v && std::any_of(v->items.begin(), v->items.end(), [&](const ShiftItem& it) { return item_on(it, d) || item_cancelled(it, d); });
}

std::optional<Span> Planner::hours_with(const ShiftDay& sd, const std::map<Code, Code>& before) const {
    std::set<Code> di_prima;
    for (const auto& x : before) {
        if (!version_uses_trip(*sd.version, x.second)) return std::nullopt;
        di_prima.insert(x.second);
    }
    const auto suo = [&](const Code& c) { return !before.count(c) && (di_prima.count(c) || line_days_.is_day_of(c, sd.day)); };
    const auto corsa = [&](const ShiftItem& i) {
        const Code& c = i.trip.trip.code;
        if (di_prima.count(c)) return trip_items_.at(&i).part.problem == PartProblem::None;
        return !before.count(c) && (item_on(i, sd.day) || item_cancelled(i, sd.day));
    };
    std::optional<Span> out;
    for (const ShiftItem& i : sd.version->items) {
        Span s{i.activity.start, i.activity.end};
        if (i.is_trip) {
            if (!corsa(i)) continue;
            const TripItem& t = trip_items_.at(&i);
            s = {t.trip->passages[t.part.from].time, t.trip->passages[t.part.to].time};
        } else {
            const ShiftActivity& a = i.activity;
            if ((a.calendar && !days_.active(a.calendar->code, sd.day)) || (a.days && !a.days->has(weekday_of(sd.day)))) continue;
            if (!std::all_of(a.only_with.begin(), a.only_with.end(), [&](const Ref& t) { return suo(t.code); }) || std::any_of(a.not_with.begin(), a.not_with.end(), [&](const Ref& t) { return suo(t.code); })) continue;
            if (!a.serves.empty()) {
                const auto it = serves_.find(&i);
                if (it == serves_.end() || std::none_of(it->second.begin(), it->second.end(), [&](const ShiftItem* t) { return corsa(*t); })) continue;
            }
        }
        out = out ? Span{std::min(out->start, s.start), std::max(out->end, s.end)} : s;
    }
    return out;
}

int Planner::shift_days(const Shift& s) const {
    int n = 0;
    const DateRange& period = days_.period();
    for (Day d = period.from; d <= period.to; ++d) n += shift_on(s, d) ? 1 : 0;
    return n;
}

bool Planner::what_it_does(const Shift& s, Day d, ShiftDay& sd) const {
    const ShiftVersion* v = version_on(s, d);
    if (!v) return false;
    sd.shift = &s;
    sd.version = v;
    sd.day = d;
    const CompanySettings* settings = idx_.settings(s.company.code);
    for (const ShiftItem& item : v->items) {
        const Cancellation* annullata = item_cancelled(item, d);
        if (!annullata && !item_on(item, d)) continue;   // corsa o attivita' che quel giorno non c'e' (o pezzo sbagliato: K-CTR-054)
        PlannedItem pi;
        pi.item = &item;
        pi.cancelled = annullata;
        if (item.is_trip) {
            const TripItem& ti = trip_items_.at(&item);
            const Trip* t = ti.trip;
            const PartResolution& pr = ti.part;
            pi.trip = t;
            pi.from = pr.from;
            pi.to = pr.to;
            pi.whole = pr.from == 0 && pr.to + 1 == t->passages.size();
            pi.start = t->passages[pr.from].time;
            pi.end = t->passages[pr.to].time;
            if (pi.whole) {
                pi.loaded_km = t->loaded_km();
                pi.empty_km = t->empty_km();
            } else {
                // K-021: in una corsa fatta da una scheda i km di un passaggio coprono il tratto dal passaggio prima che ha dei
                // km: se i capi del pezzo non ne hanno, i km del pezzo non si sanno (contati 0, con l'avviso K-CTR-172).
                const PartKm k = part_km(*t, pr.from, pr.to, card_trips_.count(t->code) > 0);
                pi.loaded_km = k.loaded;
                pi.empty_km = k.empty;
                pi.km_known = k.known;
            }
        } else {
            const ShiftActivity& a = item.activity;
            pi.start = a.start;
            pi.end = a.end;
            pi.empty_km = a.empty_km.value_or(0.0);
            const ActivityType* type = settings ? CompanySettings::find_in(settings->activities, a.type.code) : nullptr;
            pi.uses_vehicle = !type || type->uses_vehicle;
        }
        if (annullata) {   // i suoi km sono zero: non "non noti"
            sd.has_cancelled = true;
            pi.loaded_km = pi.empty_km = 0.0;
            pi.km_known = true;
            pi.choices = resolved_choices(*annullata, settings);
            // Un'attivita' che serve a piu' corse annullate: la scelta piu' prudente tra le loro.
            if (!item.is_trip)
                for (const ShiftItem* t : serves_.at(&item))
                    if (const Cancellation* x = item_cancelled(*t, d)) {
                        const ResolvedChoices r = resolved_choices(*x, settings);
                        if (r.view == CancelledView::Stays) pi.choices.view = r.view;
                        if (r.hours == CancelledHours::Usual) pi.choices.hours = r.hours;
                    }
        }
        pi.usual_start = pi.start;
        pi.usual_end = pi.end;
        sd.items.push_back(pi);
    }
    if (sd.items.empty()) return false;   // quel giorno il turno non ha niente da fare: non c'e'
    if (sd.has_cancelled) cancelled_day(sd);
    hours_of(sd);
    sd.usual_start = sd.start;
    sd.usual_end = sd.end;
    return true;
}

// Una riserva o una reperibilita' vera: disponibilita' o reperibilita', senza mezzo; anche se il tempo dell'attivita' non e' scritto. Ha un orario suo, che non dipende dalle corse: con lei
// chi fa il turno viene lo stesso ("senza corse"), e "dopo" non la sposta. Una regola sola.
bool Planner::on_reserve(const PlannedItem& i, const CompanySettings* s) {
    if (i.trip || i.cancelled || i.uses_vehicle) return false;
    const ActivityType* t = s ? CompanySettings::find_in(s->activities, i.item->activity.type.code) : nullptr;
    return !t || !t->time || *t->time == TimeCategory::Availability || *t->time == TimeCategory::OnCall;
}

void Planner::cancelled_day(ShiftDay& sd) const {
    bool corsa_vera = false, conferma = true;
    std::set<NoTripsDay> scelte;
    for (const PlannedItem& i : sd.items) {
        if (!i.trip) continue;
        corsa_vera = corsa_vera || !i.cancelled;
        if (!i.cancelled) continue;
        conferma = conferma && i.cancelled->state == CancelState::Confirmed;
        scelte.insert(i.choices.no_trips);
    }
    sd.no_trips = !corsa_vera && !scelte.empty();
    if (!sd.no_trips || !conferma || !scelte.count(NoTripsDay::StaysHome)) return;
    const CompanySettings* s = idx_.settings(sd.shift->company.code);
    const bool riserva = std::any_of(sd.items.begin(), sd.items.end(), [&](const PlannedItem& i) { return on_reserve(i, s); });
    sd.why_comes = scelte.size() > 1 ? WhyComes::Different : riserva ? WhyComes::Reserve : WhyComes::None;
    sd.stays_home = sd.why_comes == WhyComes::None;
    if (!sd.stays_home) return;
    for (PlannedItem& i : sd.items) {
        i.skipped = !i.cancelled;
        i.loaded_km = i.empty_km = 0.0;
        i.km_known = true;
    }
}

// "Dopo" a un capo del turno. All'inizio: il blocco sono le attivita' vere prima della prima cosa annullata, il punto d'arrivo e' la prima cosa vera dopo quel gruppo di cose
// annullate (saltando le pause); il blocco si sposta tutto insieme e finisce dove comincia il punto d'arrivo. Alla fine lo stesso, al contrario. Una cosa annullata con l'orario
// solito conta come una che resta. Una riserva o una reperibilita' nel blocco lo ferma tutto. Vuoto: niente da spostare, o non si puo' (out dice perche').
std::vector<PlannedItem> Planner::later_items(const ShiftDay& sd, bool start, LaterEnd& out) const {
    out = LaterEnd();
    if (!sd.has_cancelled || sd.no_trips) return {};
    const CompanySettings* s = idx_.settings(sd.shift->company.code);
    std::vector<PlannedItem> v = sd.items;
    if (!start) std::reverse(v.begin(), v.end());
    const auto dopo = [](const PlannedItem& i) { return i.cancelled && i.choices.hours == CancelledHours::Later; };
    const auto pausa = [&](const PlannedItem& i) {
        if (i.trip || i.cancelled) return false;
        const ActivityType* t = s ? CompanySettings::find_in(s->activities, i.item->activity.type.code) : nullptr;
        return t && t->time && *t->time == TimeCategory::Break;
    };
    std::size_t blocco = 0;
    while (blocco < v.size() && !v[blocco].trip && !v[blocco].cancelled) ++blocco;
    if (blocco == v.size() || !dopo(v[blocco])) return {};
    std::size_t arrivo = blocco;
    while (arrivo < v.size() && (dopo(v[arrivo]) || pausa(v[arrivo]))) ++arrivo;
    if (arrivo == v.size()) return {};
    out.asked = true;
    // Una riserva o una reperibilita' tra quello che si sposterebbe: il turno comincia (o finisce) comunque con lei, all'ora sua. Non c'e' niente da guadagnare, e spostata nessuno
    // risponderebbe alla sua ora.
    if (std::any_of(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(blocco), [&](const PlannedItem& i) { return on_reserve(i, s); })) {
        out.why = WhyUsual::Reserve;
        return {};
    }
    if (!p_.personal_known) {   // senza le assenze e gli orari delle persone non si sa se alla nuova ora chi lo fa c'e': nel dubbio viene all'ora solita
        out.why = WhyUsual::NotVerified;
        return {};
    }
    const PlannedItem& qui = v[arrivo];
    // Il luogo: dove finisce il blocco (o dove comincia il turno) deve cominciare quello che resta.
    const Code& prima = blocco ? (start ? end_place(v[blocco - 1]) : start_place(v[blocco - 1])) : (start ? sd.version->start_place.code : sd.version->end_place.code);
    const Code& poi = start ? start_place(qui) : end_place(qui);
    if (!same_place(prima, poi, s, s, idx_)) {
        out.why = WhyUsual::Place;
        out.from = start ? prima : poi;
        out.to = start ? poi : prima;
        return {};
    }
    const Minutes di_quanto = !blocco ? 0 : start ? qui.start - v[blocco - 1].end : qui.end - v[blocco - 1].start;
    if (blocco && (start ? di_quanto <= 0 : di_quanto >= 0)) {   // le ore non lasciano spazio: niente da guadagnare
        out = LaterEnd();
        return {};
    }
    for (std::size_t k = 0; k < blocco; ++k) {
        v[k].start += di_quanto;
        v[k].end += di_quanto;
    }
    for (std::size_t k = blocco; k < arrivo; ++k) (v[k].cancelled ? v[k].outside : v[k].skipped) = true;
    if (!start) std::reverse(v.begin(), v.end());
    std::stable_sort(v.begin(), v.end(), [](const PlannedItem& a, const PlannedItem& b) { return a.start < b.start; });
    return v;
}

void Planner::hours_of(ShiftDay& sd) {
    std::optional<Minutes> a, b;
    sd.vehicle_start.reset();
    sd.vehicle_end.reset();
    for (const PlannedItem& i : sd.items) {
        if (i.outside || (i.skipped && !sd.stays_home)) continue;
        a = std::min(a.value_or(i.start), i.start);
        b = std::max(b.value_or(i.end), i.end);
        if (!i.uses_vehicle || !i.real()) continue;
        sd.vehicle_start = std::min(sd.vehicle_start.value_or(i.start), i.start);
        sd.vehicle_end = std::max(sd.vehicle_end.value_or(i.end), i.end);
    }
    sd.start = a.value_or(sd.start);
    sd.end = b.value_or(sd.end);
}

// Lo spostamento vale solo se alla nuova ora la persona e il mezzo ci sono: nessun altro loro turno vero (ne' all'ora solita ne' a quella che avrebbe spostato: cosi' due turni con
// "dopo" non dipendono dall'ordine), nessuna assenza, nessuna indisponibilita', nessun fermo. Cosi' "dopo" non fa mai nascere un errore che con "solito" non c'e'.
void Planner::later(std::vector<ShiftDay>& out, Day d) const {
    struct Spostato {
        ShiftDay intero;   // con tutti e due i capi spostati, se si puo'
        bool uno = false;
    };
    const auto spostato = [&](const ShiftDay& sd) {
        Spostato x{sd, false};
        for (const bool inizio : {true, false}) {
            LaterEnd e;
            if (std::vector<PlannedItem> v = later_items(x.intero, inizio, e); !v.empty()) {
                x.intero.items = std::move(v);
                x.uno = true;
            }
            (inizio ? x.intero.later_start : x.intero.later_end) = e;
        }
        if (x.uno) hours_of(x.intero);
        return x;
    };
    std::vector<Spostato> oggi;
    for (const ShiftDay& sd : out) oggi.push_back(spostato(sd));
    if (std::none_of(oggi.begin(), oggi.end(), [](const Spostato& x) { return x.uno; })) {
        for (std::size_t k = 0; k < out.size(); ++k) {
            out[k].later_start = oggi[k].intero.later_start;
            out[k].later_end = oggi[k].intero.later_end;
        }
        return;
    }
    // Gli altri turni della persona e del mezzo, anche il giorno prima e quello dopo, all'ora solita e a quella spostata.
    std::vector<ShiftDay> altri = out;
    for (const Spostato& x : oggi) altri.push_back(x.intero);
    for (const Day k : {d - 1, d + 1})
        for (const ShiftDay& sd : usual_day(k)) {
            altri.push_back(sd);
            if (Spostato x = spostato(sd); x.uno) altri.push_back(std::move(x.intero));
        }
    const auto si_toccano = [&](const ShiftDay& a, const ShiftDay& b, bool mezzo) {
        for (const Span& x : real_spans(a, mezzo))
            for (const Span& y : real_spans(b, mezzo))
                if (absolute(a.day, x.start) < absolute(b.day, y.end) && absolute(b.day, y.start) < absolute(a.day, x.end)) return true;
        return false;
    };
    for (std::size_t k = 0; k < out.size(); ++k) {
        out[k].later_start = oggi[k].intero.later_start;
        out[k].later_end = oggi[k].intero.later_end;
        if (!oggi[k].uno) continue;
        for (const bool inizio : {true, false}) {
            LaterEnd e;
            ShiftDay x = out[k];
            std::vector<PlannedItem> v = later_items(x, inizio, e);
            if (v.empty()) continue;
            x.items = std::move(v);
            hours_of(x);
            // La persona e il mezzo da capo, con le ore nuove.
            ShiftDay da_capo;
            what_it_does(*x.shift, d, da_capo);
            da_capo.items = x.items;
            da_capo.later_start = x.later_start;
            da_capo.later_end = x.later_end;
            hours_of(da_capo);
            da_capo.rotation_candidates = x.rotation_candidates;
            person_and_vehicle(da_capo);
            if (da_capo.person_impediment == PersonImpediment::Absent) e.why = WhyUsual::Absent;
            else if (da_capo.person_impediment == PersonImpediment::OutsideAvailability) e.why = WhyUsual::Unavailable;
            else if (da_capo.vehicle_impediment == VehicleImpediment::Stopped) e.why = WhyUsual::Stopped;
            const Vehicle* mezzo = expected_vehicle(da_capo, idx_);
            const auto guarda = [&](const ShiftDay& altro) {
                if (e.why != WhyUsual::None || (altro.shift == x.shift && altro.day == x.day)) return;
                if (da_capo.planned && altro.planned == da_capo.planned && si_toccano(da_capo, altro, false)) e.why = WhyUsual::OtherShift;
                else if (mezzo && altro.shift->role == ShiftRole::Driver && x.shift->role == ShiftRole::Driver && expected_vehicle(altro, idx_) == mezzo && si_toccano(da_capo, altro, true))
                    e.why = WhyUsual::VehicleBusy;
                if (e.why != WhyUsual::None) e.other = altro.shift->code;
            };
            for (const ShiftDay& a : altri) guarda(a);
            (inizio ? da_capo.later_start : da_capo.later_end) = e;
            if (e.why == WhyUsual::None) out[k] = std::move(da_capo);
            else (inizio ? out[k].later_start : out[k].later_end) = e;
        }
    }
}

void Planner::person_and_vehicle(ShiftDay& sd) const {
    resolve_person(sd);
    person_facts(sd);
    resolve_vehicle(sd);
    vehicle_facts(sd);
    person_vehicle_facts(sd);
    // Il mezzo abituale e' di chi fa il turno: se il turno e' scoperto non c'e'; se chi lo fa non e' verificato, nemmeno il
    // mezzo (K-017).
    if (sd.vehicle_source == VehicleSource::Usual && sd.vehicle) {
        if (!sd.person) {
            sd.vehicle = nullptr;
            sd.vehicle_verified = sd.person_verified;
        } else if (!sd.person_verified) {
            sd.vehicle_verified = false;
        }
    }
}

std::vector<ShiftDay> Planner::day(Day d, const std::set<const Shift*>* only) const {
    std::vector<ShiftDay> out = usual_day(d, only);
    if (!cancelled_.none()) later(out, d);

    // Assistenti e secondi autisti: il mezzo e' quello del turno dell'autista che fa le stesse corse. Il secondo
    // autista deve avere le abilitazioni per quel mezzo.
    for (ShiftDay& sd : out)
        if (sd.shift->role != ShiftRole::Driver) aboard(sd, out);

    std::stable_sort(out.begin(), out.end(), [](const ShiftDay& a, const ShiftDay& b) {
        return std::tie(a.start, a.shift->code) < std::tie(b.start, b.shift->code);
    });
    return out;
}

std::vector<ShiftDay> Planner::usual_day(Day d, const std::set<const Shift*>* only) const {
    std::vector<ShiftDay> out;
    if (!days_.in_period(d)) return out;

    // Candidati delle rotazioni valide quel giorno, turno per turno (una sola passata sulle righe).
    std::vector<std::vector<RotationCandidate>> rotation_candidates(p_.shifts.size());
    for (std::size_t ri = 0; ri < p_.rotations.size(); ++ri) {
        const Rotation& r = p_.rotations[ri];
        if (!r.valid_on(d, p_.manifest.period.to)) continue;
        const int step = r.step_index(d);
        for (std::size_t i = 0; i < r.rows.size(); ++i) {
            const RotationRowPlan& row = rotation_plan_[ri][i];
            if (static_cast<std::size_t>(step) >= row.steps.size()) continue;   // riga piu' corta del ciclo (K-CTR-057)
            for (const std::size_t s : row.steps[static_cast<std::size_t>(step)]) rotation_candidates[s].push_back({&r, i, step, row.person});
        }
    }

    for (std::size_t si = 0; si < p_.shifts.size(); ++si) {
        if (only && !only->count(&p_.shifts[si])) continue;
        ShiftDay sd;
        if (!what_it_does(p_.shifts[si], d, sd)) continue;
        sd.rotation_candidates = std::move(rotation_candidates[si]);
        person_and_vehicle(sd);
        out.push_back(std::move(sd));
    }
    return out;
}

}  // namespace kzero
