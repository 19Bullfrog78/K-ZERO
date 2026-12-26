// K-Zero - i limiti di accesso dei luoghi contro i mezzi delle schede servizio (K-044). Le regole sono in limiti_luoghi.hpp.
#include "limiti_luoghi.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <utility>

#include "posti.hpp"
#include "punti.hpp"

namespace kzero {

namespace {

// Il punto dove nasce ogni problema di questo file: il controllo deve stare in kAccessChecks (verificato alla compilazione).
template <Check C>
void add(std::vector<Problem>& out, int variant, const Source& where, std::vector<Param> params) {
    static_assert(has_check(kAccessChecks, C), "controllo che check_access_limits non dichiara in kAccessChecks");
    out.push_back(Problem{C, variant, where, std::move(params)});
}

constexpr std::size_t kMaxPassing = 5;   // quanti mezzi che passano si scrivono; degli altri solo il numero

std::optional<double> misura(const Vehicle& m, AccessMeasure x) {
    switch (x) {
        case AccessMeasure::Length: return m.dims.length_m;
        case AccessMeasure::Width: return m.dims.width_m;
        case AccessMeasure::Height: return m.dims.height_m;
        case AccessMeasure::Mass: return m.dims.mass_t;
    }
    return std::nullopt;
}

// Aggiunge un blocco di limiti a quelli del giorno: per una misura la massima piu' bassa (la stessa due volte: tutte le cause).
void unisci(PlaceLimits& out, const AccessLimits& a) {
    const auto una = [&](AccessMeasure x, const std::optional<double>& max, const std::optional<AccessCause>& causa) {
        if (!max) return;
        std::optional<MeasureLimit>& m = out.measures[static_cast<std::size_t>(x)];
        if (m && *max > m->max) return;
        if (!m || *max < m->max) m = MeasureLimit{*max, {}};
        if (causa) m->causes.insert(*causa);
    };
    una(AccessMeasure::Length, a.max_length_m, a.length_cause);
    una(AccessMeasure::Width, a.max_width_m, a.width_cause);
    una(AccessMeasure::Height, a.max_height_m, a.height_cause);
    una(AccessMeasure::Mass, a.max_mass_t, a.mass_cause);
    for (const AccessBan& b : a.bans) {
        const std::optional<Code> mezzo = b.vehicle ? std::optional<Code>(b.vehicle->code) : std::nullopt;
        auto it = std::find_if(out.bans.begin(), out.bans.end(), [&](const BanOfDay& x) { return x.vehicle == mezzo && x.category == b.category; });
        if (it == out.bans.end()) it = out.bans.insert(out.bans.end(), BanOfDay{mezzo, b.category, {}});
        if (b.cause) it->causes.insert(*b.cause);
    }
}

bool ha_limiti(const Place& l) { return l.limits.has_value() || !l.period_limits.empty(); }

// Una misura in millesimi (m o t): un numero intero, senza dipendere dalla lingua del sistema.
std::string millesimi(double x) { return std::to_string(std::llround(x * 1000.0)); }

}  // namespace

PlaceLimits place_limits_on(const Place& place, Day d) {
    PlaceLimits out;
    if (place.limits) unisci(out, *place.limits);
    for (const PeriodLimits& x : place.period_limits)
        if (x.covers(d)) unisci(out, x.limits);
    return out;
}

bool category_ban_covers(VehicleCategory banned, VehicleCategory vehicle) {
    return banned == vehicle || (banned == VehicleCategory::M2 && vehicle == VehicleCategory::M3);
}

std::vector<LimitNotMet> limits_not_met(const PlaceLimits& limits, const Vehicle& vehicle) {
    std::vector<LimitNotMet> out;
    for (const AccessMeasure x : kAccessMeasures) {
        const std::optional<MeasureLimit>& m = limits.measures[static_cast<std::size_t>(x)];
        if (!m) continue;
        const std::optional<double> v = misura(vehicle, x);
        if (v && *v <= m->max) continue;   // uguale passa
        LimitNotMet n;
        n.measure = x;
        n.max = m->max;
        n.vehicle_value = v;
        n.causes = m->causes;
        out.push_back(std::move(n));
    }
    // Prima il divieto per il mezzo, poi quello per la categoria (uno solo, con tutte le categorie scritte che valgono per il mezzo e le loro
    // cause): l'ordine non dipende da come sono scritti.
    LimitNotMet del_mezzo, della_categoria;
    del_mezzo.vehicle_ban = true;
    bool vietato = false;
    for (const BanOfDay& b : limits.bans) {
        if (b.vehicle && *b.vehicle == vehicle.code) {
            vietato = true;
            del_mezzo.causes.insert(b.causes.begin(), b.causes.end());
        } else if (b.category && category_ban_covers(*b.category, vehicle.category)) {
            della_categoria.categories.insert(*b.category);
            della_categoria.causes.insert(b.causes.begin(), b.causes.end());
        }
    }
    if (vietato) out.push_back(std::move(del_mezzo));
    if (!della_categoria.categories.empty()) {
        if (!della_categoria.categories.count(vehicle.category)) della_categoria.larger = vehicle.category;
        out.push_back(std::move(della_categoria));
    }
    return out;
}

// Un limite: tipo, massima, valore del mezzo (vuoto = non scritto), cause (i numeri di AccessCause), separati da ':'; i limiti separati da
// ';'. Per un divieto di categoria al posto della massima le categorie scritte nel luogo (con '+') e al posto del valore la categoria del mezzo,
// solo se il divieto vale perche' il mezzo e' piu' grande. Es. "altezza:2500:2700:6;categoria:M2::2", "categoria:M2:M3:2", "categoria:M2+M3::0,2".
std::string limits_text(const std::vector<LimitNotMet>& limits) {
    static const char* const kMisure[] = {"lunghezza", "larghezza", "altezza", "massa"};
    static const char* const kCategorie[] = {"M1", "M2", "M3"};
    std::string t;
    for (const LimitNotMet& n : limits) {
        if (!t.empty()) t += ';';
        if (n.measure)
            t += std::string(kMisure[static_cast<std::size_t>(*n.measure)]) + ":" + millesimi(n.max) + ":" +
                 (n.vehicle_value ? millesimi(*n.vehicle_value) : std::string());
        else if (n.vehicle_ban)
            t += "mezzo::";
        else {
            t += "categoria:";
            for (auto it = n.categories.begin(); it != n.categories.end(); ++it)
                t += (it == n.categories.begin() ? "" : "+") + std::string(kCategorie[static_cast<std::size_t>(*it)]);
            t += ":" + (n.larger ? std::string(kCategorie[static_cast<std::size_t>(*n.larger)]) : std::string());
        }
        t += ':';
        for (auto it = n.causes.begin(); it != n.causes.end(); ++it) t += (it == n.causes.begin() ? "" : ",") + std::to_string(static_cast<int>(*it));
    }
    return t;
}

std::vector<const Vehicle*> vehicles_that_pass(const Package& p, const Code& company, const Place& place, const Code& current,
                                               const std::vector<Day>& days) {
    std::vector<const Vehicle*> out;
    for (const Vehicle& m : p.vehicles) {
        if (m.hypothetical || m.code == current || !vehicle_available_to(m, company, days)) continue;
        if (std::all_of(days.begin(), days.end(), [&](Day d) { return limits_not_met(place_limits_on(place, d), m).empty(); })) out.push_back(&m);
    }
    std::sort(out.begin(), out.end(), [](const Vehicle* a, const Vehicle* b) { return std::tie(b->seats, a->code) < std::tie(a->seats, b->code); });
    return out;
}

namespace {

// I giorni con lo stesso elenco di limiti, per un luogo e un mezzo della versione.
struct Gruppo {
    std::string limiti;
    bool certo = false;   // almeno un limite non rispettato (non solo misure mancanti)
    std::vector<Day> giorni;
};
struct LuogoEMezzo {
    const Place* luogo = nullptr;
    const Vehicle* mezzo = nullptr;
    std::vector<Gruppo> gruppi;   // nell'ordine del primo giorno
};

// Le versioni di una scheda: per ogni riga con un luogo che ha dei limiti, giorno per giorno, il mezzo di ogni giro della riga.
void una_versione(const Package& p, const Index& idx, const PointsCalendar& cal, const ServiceCard& s, const CardVersion& v, std::vector<Problem>& out) {
    std::vector<const Place*> luoghi;   // per riga: il luogo, se ha dei limiti
    bool uno = false;
    for (const CardStop& r : v.card.stops) {
        const Place* l = idx.place(r.place);
        luoghi.push_back(l && ha_limiti(*l) ? l : nullptr);
        uno = uno || luoghi.back();
    }
    if (!uno) return;
    const Vehicle* della_scheda = nullptr;
    card_vehicle_state(v, idx, &della_scheda);   // nullptr se non e' riconosciuto: gli altri avvisi lo dicono gia'
    const std::vector<CardGiro> giri = card_giri(v.card, idx).giri;
    std::vector<LuogoEMezzo> trovati;
    const DateRange periodo = p.manifest.period;
    for (Day d = periodo.from; d <= periodo.to; ++d) {
        if (card_version_on(s, d) != &v || !cal.runs(v, d)) continue;
        std::set<std::pair<const Place*, const Vehicle*>> visti;   // un luogo che passa due volte con lo stesso mezzo: una volta
        for (const CardGiro& g : giri) {
            const GiroChoice* c = giro_choice_for(p, s, g.number, static_cast<int>(giri.size()), d);
            const Vehicle* mezzo = della_scheda;
            if (c && c->way == GiroWay::BiggerVehicle) mezzo = c->vehicle ? idx.vehicle(c->vehicle->code) : nullptr;
            if (!mezzo) continue;
            for (std::size_t i = g.first_row; i <= g.last_row && i < luoghi.size(); ++i) {
                if (!luoghi[i] || !visti.insert({luoghi[i], mezzo}).second) continue;
                const std::vector<LimitNotMet> limiti = limits_not_met(place_limits_on(*luoghi[i], d), *mezzo);
                if (limiti.empty()) continue;
                auto x = std::find_if(trovati.begin(), trovati.end(), [&](const LuogoEMezzo& y) { return y.luogo == luoghi[i] && y.mezzo == mezzo; });
                if (x == trovati.end()) x = trovati.insert(trovati.end(), LuogoEMezzo{luoghi[i], mezzo, {}});
                const std::string testo = limits_text(limiti);
                auto y = std::find_if(x->gruppi.begin(), x->gruppi.end(), [&](const Gruppo& z) { return z.limiti == testo; });
                if (y == x->gruppi.end())
                    y = x->gruppi.insert(x->gruppi.end(),
                                         Gruppo{testo, std::any_of(limiti.begin(), limiti.end(), [](const LimitNotMet& n) { return n.certain(); }), {}});
                y->giorni.push_back(d);
            }
        }
    }
    const Contract* ct = idx.contract(s.contract.code);
    for (const LuogoEMezzo& x : trovati)
        for (const Gruppo& g : x.gruppi) {
            std::vector<const Vehicle*> passano;
            if (ct) passano = vehicles_that_pass(p, ct->company.code, *x.luogo, x.mezzo->code, g.giorni);
            std::string codici;
            for (std::size_t i = 0; i < passano.size() && i < kMaxPassing; ++i) codici += (i ? ", " : "") + passano[i]->code;
            const std::size_t altri = passano.size() > kMaxPassing ? passano.size() - kMaxPassing : 0;
            Param giorni = days_param("giorni", g.giorni.front());
            giorni.days = g.giorni;
            Param limiti = text_param("limiti", g.limiti);
            limiti.kind = Param::Kind::AccessLimits;
            // Il consiglio del punto di salita: per ogni luogo privato porta a porta, mai secondo chi ci abita.
            const bool porta_a_porta = x.luogo->is_private && x.luogo->type == PlaceType::DoorToDoor;
            add<Check::VehicleOverPlaceLimits>(out, (g.certo ? 0 : 2) + (porta_a_porta ? 1 : 0), v.src,
                                               {ref_param("scheda", Element::ServiceCard, s.code), number_param("versione", v.number),
                                                ref_param("mezzo", Element::Vehicle, x.mezzo->code), number_param("scelto", x.mezzo != della_scheda ? 1 : 0),
                                                ref_param("luogo", Element::Place, x.luogo->code), std::move(giorni), std::move(limiti),
                                                number_param("passano", passano.empty() ? 0 : 1), text_param("mezzi", codici),
                                                number_param("altri", static_cast<long long>(altri))});
        }
}

}  // namespace

void check_access_limits(const Package& p, const Index& idx, std::vector<Problem>& out) {
    const DateRange periodo = p.manifest.period;
    if (p.service_cards.empty() || periodo.from > periodo.to || std::none_of(p.places.begin(), p.places.end(), ha_limiti)) return;
    const PointsCalendar cal(p, idx);
    for (const ServiceCard& s : p.service_cards)
        for (const CardVersion& v : s.versions) una_versione(p, idx, cal, s, v, out);
}

}  // namespace kzero
