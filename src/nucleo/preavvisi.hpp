#pragma once
// K-Zero - i preavvisi (K-048, preavvisi.json): corse che potrebbero non farsi. Non cambiano niente: ne' orari, ne' km, ne' ore, ne' controlli. Dicono solo, accanto alla corsa,
// che potrebbe non farsi e che chi la fa si presenta comunque. Una corsa annullata non ne ha: vale quello che dice l'annullamento, e tolta l'interruzione il preavviso torna.
// La scelta resta com'e' stata scritta e si guarda ogni giorno: vale anche per le versioni, le deviazioni e le corse scritte dopo.

#include <unordered_map>
#include <vector>

#include "controlli.hpp"
#include "pacchetto.hpp"

namespace kzero {

class TripNotices {
public:
    TripNotices(const Package& p, const Index& idx);
    bool none() const { return by_trip_.empty(); }
    // I preavvisi di una corsa (corse.json) un giorno, in ordine di numero.
    std::vector<const TripNotice*> on(const Code& trip, Day d) const;
    // Le corse che un preavviso comprende (corse.json, nell'ordine del file), qualunque sia il giorno.
    std::vector<const Trip*> trips_of(const TripNotice& n) const;

private:
    const Package& p_;
    const Index& idx_;
    std::unordered_map<Code, std::vector<const TripNotice*>> by_trip_;
    std::unordered_map<Code, std::vector<Code>> elements_;   // CL o scheda -> le corse di tutte le sue versioni
};

// Da chi e' fatta una corsa di corse.json: il codice CL, o il codice della scheda (del committente o della ditta). Vuoto: da nessuno, si indica con il suo codice.
Code trip_owner(const Package& p, const Code& trip);

// Preavvisi scritti a mano che non tornano: una corsa, una linea, un lotto o un'azienda che non c'e' (K-CTR-010), "dal" dopo "al" (K-CTR-012), un numero ripetuto o oltre
// l'ultimo dato (K-CTR-009). Nessun comando li produce.
void check_notices(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
