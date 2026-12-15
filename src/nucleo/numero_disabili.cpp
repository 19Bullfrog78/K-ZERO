// K-Zero - il numero dei disabili della scheda servizio contro le schede utente legate (K-043). Le regole sono in numero_disabili.hpp.
#include "numero_disabili.hpp"

#include <algorithm>
#include <utility>

#include "legami_persona.hpp"

namespace kzero {

namespace {

// Il punto dove nasce ogni problema di questo file: il controllo deve stare in kDisabledCountChecks (verificato alla compilazione).
template <Check C>
void add(std::vector<Problem>& out, int variant, const Source& where, std::vector<Param> params) {
    static_assert(has_check(kDisabledCountChecks, C), "controllo che check_disabled_count non dichiara in kDisabledCountChecks");
    out.push_back(Problem{C, variant, where, std::move(params)});
}

// Quello che si raccoglie per una versione: se ha almeno un giorno che conta e, per ogni persona, il primo e l'ultimo giorno in cui e' legata.
struct Raccolta {
    bool giorni = false;
    std::map<Code, std::pair<Day, Day>> periodi;
};

// INSIEME e il primo giorno in cui e' raggiunto: il massimo, giorno per giorno, dei periodi [primo, ultimo] che comprendono il giorno.
// Il massimo si raggiunge per la prima volta sempre in un giorno in cui un periodo comincia (un giorno in cui la versione gira).
std::pair<int, std::optional<Day>> insieme(const std::map<Code, std::pair<Day, Day>>& periodi) {
    std::map<Day, int> cambi;   // il giorno e quanti periodi cominciano (+) o sono finiti il giorno prima (-)
    for (const auto& [persona, x] : periodi) {
        ++cambi[x.first];
        --cambi[x.second + 1];
    }
    int ora = 0, massimo = 0;
    std::optional<Day> dal;
    for (const auto& [giorno, delta] : cambi) {
        ora += delta;
        if (ora > massimo) {
            massimo = ora;
            dal = giorno;
        }
    }
    return {massimo, dal};
}

}  // namespace

DisabledCounts disabled_counts(const Package& p, const Index& idx, const PointsCalendar& cal) {
    DisabledCounts out;
    const DateRange periodo = p.manifest.period;
    if (!p.has_person_cards || p.person_cards.empty() || periodo.from > periodo.to) return out;
    const LinkedRides legati = linked_on_board(p, idx, cal, periodo).rides;
    for (const ServiceCard& s : p.service_cards) {
        // I periodi delle versioni delle schede persona dello stesso committente e della stessa azienda del contratto.
        std::vector<DateRange> in_vigore;
        for (const PersonCard& c : p.person_cards)
            if (link_same_client_and_company(s, c, idx))
                for (const PersonCardVersion& v : c.versions) in_vigore.push_back(v.valid);
        if (in_vigore.empty()) continue;
        const auto una_in_vigore = [&](Day d) {
            return std::any_of(in_vigore.begin(), in_vigore.end(), [&](const DateRange& r) { return r.from <= d && d <= r.to; });
        };
        std::map<const CardVersion*, Raccolta> raccolte;
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const CardVersion* v = card_version_on(s, d);
            if (!v || !cal.runs(*v, d) || !una_in_vigore(d)) continue;
            Raccolta& r = raccolte[v];
            r.giorni = true;
            const auto it = legati.find({v, d});
            if (it == legati.end()) continue;
            for (const LinkedRide& x : it->second) {
                const auto [y, nuovo] = r.periodi.try_emplace(x.person, d, d);
                if (!nuovo) y->second.second = d;
            }
        }
        for (const auto& [v, r] : raccolte) {
            if (!r.giorni) continue;
            DisabledCount k;
            k.all = static_cast<int>(r.periodi.size());
            const auto [quante, dal] = insieme(r.periodi);
            k.together = quante;
            k.together_from = dal;
            out[v] = k;
        }
    }
    return out;
}

void disabled_count_problems(const Package& p, const DisabledCounts& counts, std::vector<Problem>& out) {
    for (const ServiceCard& s : p.service_cards)
        for (const CardVersion& v : s.versions) {
            const auto it = counts.find(&v);
            if (it == counts.end() || !it->second.all || !v.card.disabled) continue;
            const int n = *v.card.disabled;
            const DisabledCount& k = it->second;
            std::vector<Param> par{ref_param("scheda", Element::ServiceCard, s.code), number_param("versione", v.number),
                                   number_param("disabili", n)};
            if (n > *k.all) {
                par.push_back(number_param("persone", *k.all));
                add<Check::DisabledCountMismatch>(out, 0, v.src, std::move(par));
            } else if (n < *k.together) {
                par.push_back(number_param("insieme", *k.together));
                par.push_back(date_param("data", *k.together_from));
                add<Check::DisabledCountMismatch>(out, 1, v.src, std::move(par));
            }
        }
}

void check_disabled_count(const Package& p, const Index& idx, std::vector<Problem>& out) {
    if (!p.has_person_cards || p.person_cards.empty()) return;
    const PointsCalendar cal(p, idx);
    disabled_count_problems(p, disabled_counts(p, idx, cal), out);
}

}  // namespace kzero
