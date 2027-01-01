#pragma once
// K-Zero API - dei giorni di servizio detti per periodi (K-048): due giorni stanno nello stesso periodo se in mezzo non c'e' un altro giorno di "tutti" (es. il fine settimana, se il
// turno o la corsa quel giorno non c'e'). Una sola regola per i fogli da ristampare e per le corse che tornano.

#include <set>
#include <string>
#include <vector>

#include "domain_models.hpp"
#include "uscita.hpp"

namespace kzero::api::giorni {

inline std::vector<kzero::DateRange> periodi(const std::set<kzero::Day>& g, const std::set<kzero::Day>& tutti) {
    std::vector<kzero::DateRange> v;
    for (kzero::Day d : g) {
        const auto dopo = v.empty() ? tutti.end() : tutti.upper_bound(v.back().to);
        if (!v.empty() && (dopo == tutti.end() || *dopo >= d)) v.back().to = d;
        else v.push_back({d, d});
    }
    return v;
}
inline Json json(const std::set<kzero::Day>& g, const std::set<kzero::Day>& tutti) {
    Json v = Json::array();
    for (const kzero::DateRange& r : periodi(g, tutti)) v.push_back({{"dal", kzero::text_from_day(r.from)}, {"al", kzero::text_from_day(r.to)}});
    return {{"quante", g.size()}, {"periodi", v}};
}
// "il 2027-02-03"; "dal 2027-02-03 al 2027-02-12 (8 giornate), il 2027-02-16". massimo: oltre tanti periodi dice quanti ne mancano (0: mai tagliato).
inline std::string testo(const std::set<kzero::Day>& g, const std::set<kzero::Day>& tutti, std::size_t massimo) {
    const std::vector<kzero::DateRange> p = periodi(g, tutti);
    std::string t;
    for (std::size_t k = 0; k < p.size() && (!massimo || k < massimo); ++k) {
        t += (k ? ", " : "") + (p[k].from == p[k].to ? "il " + kzero::text_from_day(p[k].from) : "dal " + kzero::text_from_day(p[k].from) + " al " + kzero::text_from_day(p[k].to));
        std::size_t quanti = 0;
        for (auto i = g.lower_bound(p[k].from); i != g.end() && *i <= p[k].to; ++i) ++quanti;
        if (quanti > 1) t += " (" + std::to_string(quanti) + " giornate)";
    }
    if (massimo && p.size() > massimo) t += " e altri " + std::to_string(p.size() - massimo) + " periodi, in tutto " + std::to_string(g.size()) + " giornate fino al " + kzero::text_from_day(p.back().to) + " (tutti con --formato json)";
    return t;
}

}  // namespace kzero::api::giorni
