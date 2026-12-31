#pragma once
// K-Zero API - i comandi pronti per cambiare un turno in certi giorni (K-048). Una regola sola per i passi della corsa che torna (ritorni.hpp) e per quelli di interrompi-corse: un comando
// per periodo, mai uno per giorno e mai solo il primo giorno; ogni comando tocca solo quei giorni, e kzero cambia-turno lo accetta (una versione alla volta; se sono tutti i giorni della
// versione e' una correzione).

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "domain_models.hpp"
#include "giorni.hpp"
#include "pacchetto.hpp"
#include "turni.hpp"
#include "turni_storia.hpp"

namespace kzero::api::turno_giorni {

// I giorni di ogni versione che un comando non deve toccare senza dirlo. vuoti: contano anche quelli in cui il turno ha una versione ma non fa niente (es. il sabato, se la sua corsa non gira):
// serve quando il comando aggiunge un'attivita', che in quei giorni farebbe nascere un turno. Fuori dal periodo del pacchetto non si sa che cosa fa, e contano sempre.
inline std::map<int, std::set<kzero::Day>> per_versione(const kzero::Planner& piano, const kzero::Shift& s, bool vuoti = false) {
    const kzero::DateRange& periodo = piano.days().period();
    std::map<int, std::set<kzero::Day>> m;
    for (const kzero::ShiftVersion& v : s.versions)
        for (kzero::Day d : kzero::shift_version_days(s, v, piano.index()))
            if (vuoti || d < periodo.from || d > periodo.to || piano.shift_on(s, d)) m[v.number].insert(d);
    return m;
}
inline std::set<kzero::Day> tutti(const kzero::Planner& piano, const kzero::Shift& s, bool vuoti = false) {
    std::set<kzero::Day> t;
    for (const auto& [n, g] : per_versione(piano, s, vuoti)) t.insert(g.begin(), g.end());
    return t;
}
// " --dal A --al B" per ogni periodo; dal secondo in poi "; poi lo stesso con --dal C --al D".
inline std::string periodi(const std::string& inizio, const std::vector<kzero::DateRange>& p, const std::string& fine) {
    const auto quando = [](const kzero::DateRange& r) { return " --dal " + kzero::text_from_day(r.from) + " --al " + kzero::text_from_day(r.to); };
    std::string t;
    for (std::size_t k = 0; k < p.size(); ++k) t += k ? (k == 1 ? "; poi lo stesso con" : ", poi") + quando(p[k]) : inizio + quando(p[k]) + fine;
    return t;
}
// "kzero cambia-turno --turno T-1 --dal A --al B, con \"mezzo: ...\"". righe: quelle da scrivere, che possono dipendere dalla versione. aggiunge: tra le righe c'e' un'attivita' nuova.
inline std::string cambia(const kzero::Planner& piano, const kzero::Code& turno, const std::set<kzero::Day>& giorni, const std::function<std::vector<std::string>(const kzero::ShiftVersion&)>& righe,
                          bool aggiunge = false) {
    const kzero::Shift* s = piano.index().shift(turno);
    std::string t;
    if (!s || giorni.empty()) return t;
    const std::set<kzero::Day> del_turno = tutti(piano, *s, aggiunge);
    for (const auto& [numero, suoi] : per_versione(piano, *s, aggiunge)) {
        const auto v = std::find_if(s->versions.begin(), s->versions.end(), [n = numero](const kzero::ShiftVersion& x) { return x.number == n; });
        std::set<kzero::Day> da_cambiare;
        for (kzero::Day d : giorni)
            if (suoi.count(d)) da_cambiare.insert(d);
        if (da_cambiare.empty()) continue;
        std::string con;
        for (const std::string& x : righe(*v)) con += (con.empty() ? ", con \"" : "\" e \"") + x;
        if (!con.empty()) con += "\"";
        t += t.empty() ? "" : "; e ";
        t += da_cambiare == suoi ? "kzero correggi-turno --turno " + turno + " --versione " + std::to_string(numero) + con
                                 : periodi("kzero cambia-turno --turno " + turno, giorni::periodi(da_cambiare, del_turno), con);
    }
    return t;
}

}  // namespace kzero::api::turno_giorni
