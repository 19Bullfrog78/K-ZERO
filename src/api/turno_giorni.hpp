#pragma once
// K-Zero API - i comandi pronti per cambiare un turno in certi giorni (K-048). Una regola sola per i passi della corsa che torna (ritorni.hpp) e per quelli di interrompi-corse: un comando
// per periodo, mai uno per giorno e mai solo il primo giorno; ogni comando tocca solo quei giorni, e kzero cambia-turno lo accetta (una versione alla volta; se sono tutti i giorni della
// versione e' una correzione).

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "domain_models.hpp"
#include "giorni.hpp"
#include "pacchetto.hpp"
#include "turni.hpp"
#include "turni_righe.hpp"
#include "turni_storia.hpp"

namespace kzero::api::turno_giorni {

// I giorni di ogni versione che un comando non deve toccare senza dirlo. vuoti: contano anche quelli in cui il turno ha una versione ma non fa niente (es. il sabato, se la sua corsa non gira):
// serve quando il comando aggiunge un'attivita', che in quei giorni farebbe nascere un turno. Fuori dal periodo del pacchetto non si sa che cosa fa, e contano sempre.
// chiesti: giorni che contano sempre (il comando li nomina, anche se prima il turno quel giorno non faceva niente).
inline std::map<int, std::set<kzero::Day>> per_versione(const kzero::Planner& piano, const kzero::Shift& s, bool vuoti = false, const std::set<kzero::Day>& chiesti = {}) {
    const kzero::DateRange& periodo = piano.days().period();
    std::map<int, std::set<kzero::Day>> m;
    for (const kzero::ShiftVersion& v : s.versions)
        for (kzero::Day d : kzero::shift_version_days(s, v, piano.index()))
            if (vuoti || chiesti.count(d) || d < periodo.from || d > periodo.to || piano.shift_on(s, d)) m[v.number].insert(d);
    return m;
}
inline std::set<kzero::Day> tutti(const kzero::Planner& piano, const kzero::Shift& s, bool vuoti = false) {
    std::set<kzero::Day> t;
    for (const auto& [n, g] : per_versione(piano, s, vuoti)) t.insert(g.begin(), g.end());
    return t;
}
using Righe = std::vector<std::string>;
using RighePerGiorno = std::map<kzero::Day, Righe>;   // cosa si scrive nel turno, giorno per giorno

inline std::string con(const Righe& righe) {
    std::string t;
    for (const std::string& x : righe) t += (t.empty() ? ", con \"" : "\" e \"") + x;
    return t.empty() ? t : t + "\"";
}
// I giorni della settimana che bastano a dire quei giorni, dal primo all'ultimo: nessun altro giorno della versione cade in quelli. Vuoto: non si puo'.
inline std::optional<kzero::Weekdays> della_settimana(const std::set<kzero::Day>& g, const std::set<kzero::Day>& tutti) {
    kzero::Weekdays w;
    for (kzero::Day d : g) w.add(kzero::weekday_of(d));
    for (auto d = tutti.lower_bound(*g.begin()); d != tutti.end() && *d <= *g.rbegin(); ++d)
        if (w.has(kzero::weekday_of(*d)) && !g.count(*d)) return std::nullopt;
    return w;
}
// " --dal A --al B" per ogni periodo; dal secondo in poi "; poi lo stesso con --dal C --al D". senza_al: l'ultimo periodo non finisce.
inline std::string periodi(const std::string& inizio, const std::vector<kzero::DateRange>& p, const std::string& fine, bool senza_al = false) {
    std::string t;
    for (std::size_t k = 0; k < p.size(); ++k) {
        const std::string quando = " --dal " + kzero::text_from_day(p[k].from) + (senza_al && k + 1 == p.size() ? "" : " --al " + kzero::text_from_day(p[k].to));
        t += k ? (k == 1 ? "; poi lo stesso con" : ", poi") + quando : inizio + quando + fine;
    }
    return t;
}
// I giorni che hanno le stesse righe, insieme, nell'ordine del primo giorno. Un giorno senza righe non c'e': mai un comando senza niente da scrivere.
inline std::vector<std::pair<Righe, std::set<kzero::Day>>> con_le_stesse_righe(const RighePerGiorno& righe, const std::set<kzero::Day>* solo = nullptr) {
    std::vector<std::pair<Righe, std::set<kzero::Day>>> v;
    for (const auto& [d, r] : righe) {
        if (r.empty() || (solo && !solo->count(d))) continue;
        auto i = std::find_if(v.begin(), v.end(), [&, r_ = &r](const auto& x) { return x.first == *r_; });
        if (i == v.end()) i = v.insert(v.end(), {r, {}});
        i->second.insert(d);
    }
    return v;
}
// "kzero cambia-turno --turno T-1 --dal A --al B, con \"mezzo: ...\"". I comandi si fanno uno dopo l'altro, come sono scritti: ognuno prende dei giorni a una versione sola, e l'ultimo, se
// toglierebbe alla versione tutti quelli che le restano, e' una correzione (kzero cambia-turno si rifiuta). aggiunge: tra le righe c'e' un'attivita' nuova.
// Se negli stessi giorni il turno ha anche un'altra versione il comando dice quale (--versione), e ce n'e' uno per versione. senza_fine: un cambio che non finisce; se arriva all'ultimo
// giorno della versione non si scrive --al.
inline std::string cambia(const kzero::Planner& piano, const kzero::Code& turno, const RighePerGiorno& righe, bool aggiunge = false, bool senza_fine = false) {
    const kzero::Shift* s = piano.index().shift(turno);
    if (!s) return "";
    std::set<kzero::Day> chiesti;
    for (const auto& x : righe) chiesti.insert(x.first);
    const std::map<int, std::set<kzero::Day>> versioni = per_versione(piano, *s, aggiunge, chiesti);
    std::string t;
    const auto uno = [&](const std::string& x) { t += (t.empty() ? "" : "; e ") + x; };
    for (const auto& [numero, suoi] : versioni) {
        const auto gruppi = con_le_stesse_righe(righe, &suoi);
        std::size_t toccati = 0;
        for (const auto& g : gruppi) toccati += g.second.size();
        const std::string quale = " --versione " + std::to_string(numero), correggi = "kzero correggi-turno --turno " + turno + quale;
        const bool tutti_ = toccati == suoi.size();
        if (tutti_ && gruppi.size() == 1) {
            uno(correggi + con(gruppi[0].first));
            continue;
        }
        for (std::size_t k = 0; k < gruppi.size(); ++k) {
            std::vector<kzero::DateRange> p = giorni::periodi(gruppi[k].second, suoi);
            const bool ultimo = tutti_ && k + 1 == gruppi.size();
            if (ultimo) p.pop_back();   // quando restano solo questi giorni
            // Piu' di due periodi (il turno c'e' anche di sabato, la corsa no): con i giorni della settimana basta un comando, e nel turno una versione sola.
            const std::optional<kzero::Weekdays> w = p.size() > 2 && !ultimo ? della_settimana(gruppi[k].second, suoi) : std::nullopt;
            if (w) p = {{p.front().from, p.back().to}};
            const auto conta = [&](kzero::Day d) { return !w || w->has(kzero::weekday_of(d)); };
            const bool senza_al = senza_fine && !p.empty() && std::none_of(suoi.upper_bound(p.back().to), suoi.end(), conta);
            bool altre = false;
            for (const auto& [n, g] : versioni)
                for (std::size_t q = 0; q < p.size() && n != numero; ++q)
                    for (auto d = g.lower_bound(p[q].from); d != g.end() && (*d <= p[q].to || (senza_al && q + 1 == p.size())); ++d) altre = altre || conta(*d);
            if (!p.empty())
                uno(periodi("kzero cambia-turno --turno " + turno + (altre ? quale : std::string()), p, (w ? " --giorni \"" + turni::giorni_scritti(*w) + "\"" : std::string()) + con(gruppi[k].first), senza_al));
            if (ultimo) uno(correggi + con(gruppi[k].first));
        }
    }
    return t;
}
inline std::string cambia(const kzero::Planner& piano, const kzero::Code& turno, const std::set<kzero::Day>& giorni, const Righe& righe, bool aggiunge = false, bool senza_fine = false) {
    RighePerGiorno m;
    for (kzero::Day d : giorni) m[d] = righe;
    return cambia(piano, turno, m, aggiunge, senza_fine);
}
// Un turno che sceglie chi legge: i periodi sono quelli delle corse (tutti: i giorni in cui girerebbero).
inline std::string cambia_un_altro(const RighePerGiorno& righe, const std::set<kzero::Day>& tutti) {
    std::string t;
    for (const auto& [r, g] : con_le_stesse_righe(righe)) t += (t.empty() ? "" : "; e ") + periodi("kzero cambia-turno --turno ...", giorni::periodi(g, tutti), con(r));
    return t;
}

}  // namespace kzero::api::turno_giorni
