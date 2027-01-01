// K-Zero API - i problemi nuovi (vedi problemi_nuovi.hpp).
#include "problemi_nuovi.hpp"

#include <algorithm>
#include <map>
#include <set>

#include "controlli_catalogo.hpp"
#include "problemi_mostrati.hpp"

namespace kzero::api {

namespace {

}  // namespace

std::string chiave_di(const kzero::Problem& p) {
    std::string k = std::to_string(static_cast<int>(p.check)) + "|" + std::to_string(p.variant);
    for (const kzero::Param& x : p.params) {
        if (x.kind == kzero::Param::Kind::Days || x.name == "prima") continue;   // "prima": la posizione di un codice doppio
        k += "|" + x.name + "=" + x.text + ":" + std::to_string(x.number) + ":" + std::to_string(x.decimal);
    }
    return k;
}

std::vector<kzero::Problem> problemi_nuovi(const Lettura& prima, const Lettura& dopo, bool avvisi) {
    struct Visti {
        int quanti = 0;
        std::set<kzero::Day> giorni;
    };
    const auto tutti = [&](const Lettura& l) {
        std::vector<kzero::Problem> v;
        for (kzero::Problem& p : kzero::check_package(l.pacchetto))
            if (avvisi || definizione_controllo(p.check).livello == Livello::Errore) v.push_back(std::move(p));
        return v;
    };
    std::map<std::string, Visti> gia;
    for (const kzero::Problem& p : tutti(prima)) {
        Visti& x = gia[chiave_di(p)];
        ++x.quanti;
        for (const kzero::Param& q : p.params)
            if (q.kind == kzero::Param::Kind::Days) x.giorni.insert(q.days.begin(), q.days.end());
    }
    std::vector<kzero::Problem> out;
    for (kzero::Problem& p : tutti(dopo)) {
        const auto it = gia.find(chiave_di(p));
        bool con_giorni = false, nuovo = it == gia.end();
        for (kzero::Param& q : p.params) {
            if (q.kind != kzero::Param::Kind::Days) continue;
            con_giorni = true;
            if (it == gia.end()) continue;
            q.days.erase(std::remove_if(q.days.begin(), q.days.end(), [&](kzero::Day d) { return it->second.giorni.count(d) > 0; }), q.days.end());
            nuovo = nuovo || !q.days.empty();
        }
        if (!con_giorni && it != gia.end()) nuovo = --it->second.quanti < 0;
        if (nuovo) out.push_back(std::move(p));
    }
    return out;
}

std::string problemi_di_un_rifiuto(const std::vector<kzero::Problem>& v, const Lettura& l, const Visibilita& vista) {
    const bool con_i_nomi = vista.personali || vista.particolari;
    const Presentatore pr(con_i_nomi ? &l.pacchetto : nullptr, con_i_nomi ? &l.versioni : nullptr, vista);
    const ProblemiMostrati f = problemi_mostrati(v, tutti_i_controlli(), l, vista);
    std::string t;
    const auto aggiungi = [&](const std::string& x) { t += (t.empty() ? "" : " ") + x; };
    for (const std::size_t i : f.mostrati) aggiungi(definizione_controllo(v[i].check).codice + ": " + pr.messaggio(v[i]));
    if (f.errori_riservati)
        aggiungi(std::to_string(f.errori_riservati) + (f.errori_riservati == 1 ? " errore" : " errori") +
                 " sui dati particolari (salute): qui si dice solo quanti sono; quali, con --includi-dati-particolari.");
    return t;
}

}  // namespace kzero::api
