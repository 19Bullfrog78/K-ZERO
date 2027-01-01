#pragma once
// K-Zero - di quale corsa e' il giorno (K-049). Una corsa di linea ha piu' elementi in corse.json (le versioni, le deviazioni) e ogni giorno ne fa uno. Le condizioni di un'attivita' del
// turno ("vale con", "non vale con") e chi segue la corsa (src/api/turni_seguono.hpp) chiedono sempre qui. Una regola sola:
// - se nel file quel giorno gira almeno un elemento della corsa, il giorno e' di chi gira (anche con un calendario scritto a mano, K-CTR-251);
// - se non ne gira nessuno, e' dell'elemento che girerebbe per il registro (LineDay::would_run): una corsa annullata tiene il suo giorno;
// - un giorno in cui la corsa non e' prevista (un sabato, una festa) non e' di nessuno.

#include <map>
#include <set>
#include <vector>

#include "domain_models.hpp"

namespace kzero {

class Index;

// La corsa di linea di cui quella corsa (corse.json) e' una versione o una deviazione; nullptr: nessuna.
const LineTrip* line_trip_of(const LineRegister& r, const Code& trip);

// Di chi sono i giorni di una corsa di linea, per tutta la sua vita (non solo nel periodo del pacchetto).
std::map<Day, std::set<Code>> line_trip_owners(const LineTrip& t, const Index& idx);

// Di chi sono i giorni delle corse nominate nelle condizioni dei turni.
class LineTripDays {
public:
    LineTripDays(const Package& p, const Index& idx);
    bool is_day_of(const Code& trip, Day d) const {
        const auto i = days_.find(trip);
        return i != days_.end() && i->second.count(d) > 0;
    }

private:
    std::map<Code, std::set<Day>> days_;
};

}  // namespace kzero
