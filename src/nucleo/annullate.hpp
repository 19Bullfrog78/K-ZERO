#pragma once
// K-Zero - le corse di linea annullate (K-048). Una corsa del registro delle linee che un giorno girerebbe e non gira: per un'interruzione (linee.json), o perche' qualcuno l'ha
// fermata a mano nel suo calendario. Resta nei turni di quel giorno e si vede: mai sparita in silenzio. Principio (REGOLE.md): nel dubbio la corsa si fa e l'autista c'e'.
// - Se nel file gira anche una sola versione o deviazione della corsa, quel giorno la corsa si fa, e nessuna parte e' annullata.
// - Si vede una volta sola: l'elemento che quel giorno girerebbe (la deviazione, se prende il giorno; se no la versione).
// - Senza una conferma scritta non si dice mai "non si fa": l'autista si presenta comunque.

#include <map>
#include <set>
#include <unordered_map>
#include <utility>

#include "domain_models.hpp"

namespace kzero {

class CalendarDays;
class Index;

enum class CancelState {
    Confirmed,      // NON SI FA: un'interruzione con la sua conferma
    Unconfirmed,    // un'interruzione senza conferma (K-CTR-258)
    ByHand,         // fermata a mano nel calendario: nel registro niente (K-CTR-251)
    ToReorganize,   // si deve fare, ma rimetterla quel giorno darebbe un errore (K-CTR-260)
};
struct Cancellation {
    CancelState state = CancelState::Confirmed;
    const LineTrip* line = nullptr;
    const LineInterruption* interruption = nullptr;   // vuota: ByHand (e un giorno trattenuto per prova)
};

// Le scelte che valgono: quelle dell'interruzione, poi quelle dell'azienda del turno, poi resta, solito, viene. Senza conferma, a mano o da riorganizzare: sempre queste ultime.
struct ResolvedChoices {
    CancelledView view = CancelledView::Stays;
    CancelledHours hours = CancelledHours::Usual;
    NoTripsDay no_trips = NoTripsDay::Comes;
};
ResolvedChoices resolved_choices(const Cancellation& c, const CompanySettings* s);

// Le corse annullate nel periodo del pacchetto, corsa per corsa (corse.json) e giorno per giorno.
class CancelledTrips {
public:
    CancelledTrips(const Package& p, const Index& idx, const CalendarDays& days);
    const Cancellation* on(const Code& trip, Day d) const;
    bool none() const { return days_.empty(); }
    const std::unordered_map<Code, std::map<Day, Cancellation>>& all() const { return days_; }
    // Per vedere se una corsa puo' tornare: quel giorno si tratta come se fosse da riorganizzare, anche se il suo calendario gira. on = false: non piu'.
    void hold(const Code& trip, Day d, const LineTrip* line, bool on);

private:
    std::unordered_map<Code, std::map<Day, Cancellation>> days_;
};

}  // namespace kzero
