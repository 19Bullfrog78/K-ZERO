#pragma once
// K-Zero - il segno sul turno (K-049, punto 3): una corsa di linea deviata, o con un orario o un percorso nuovo, si vede subito. Qui le regole, nessun testo.
// - una deviazione si segna in tutti i suoi giorni, mai dopo;
// - un orario o un percorso nuovo (una versione nuova, o una versione corretta) si segna per N giorni di calendario, contati dal primo giorno, dalla data scritta in poi, in cui la corsa gira
//   davvero con quel contenuto: un giorno annullato o deviato non conta, e una lettera arrivata tardi si segna da quando e' scritta;
// - "prima" e' quello che la corsa faceva l'ultimo giorno in cui ha girato prima del cambio: con degli orari che non hanno mai girato nessun segno;
// - conta quello che cambia per chi guida, nel suo pezzo: i luoghi, le ore, dove ci si ferma. Mai i km, le note, i codici, le coincidenze.

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "domain_models.hpp"

namespace kzero {

class Index;
struct ShiftDay;

// Le fermate come le vede chi guida: uguali se sono gli stessi luoghi, alle stesse ore, con le stesse soste.
bool same_stops(const std::vector<LineStop>& a, const std::vector<LineStop>& b);

// Che cosa cambia per chi fa quel pezzo (i passaggi da from a to della corsa di adesso).
struct StopsChange {
    struct Time {
        Code place;
        Minutes now = 0, before = 0;
    };
    std::vector<Code> skipped, added;            // non ci passa piu'; ci passa adesso
    std::vector<Code> no_longer_stops, now_stops;   // ci passa senza fermarsi; adesso si ferma
    std::vector<Time> times;                     // gli stessi passaggi, con un'altra ora
    bool first_time = false;                     // times comincia dalla prima fermata del pezzo
    bool order = false;                          // gli stessi luoghi in un altro ordine
    bool route() const { return !skipped.empty() || !added.empty() || !no_longer_stops.empty() || !now_stops.empty() || order; }
    bool any() const { return route() || !times.empty(); }
};
// part_before: il pezzo che lo stesso turno fa della corsa di prima; senza, gli stessi capi cercati per luogo e volta.
using Part = std::pair<std::size_t, std::size_t>;
StopsChange stops_change(const std::vector<LineStop>& before, const std::vector<LineStop>& now, std::size_t from, std::size_t to, const std::optional<Part>& part_before = std::nullopt);

struct TripSign {
    bool deviated = false;              // se no un orario o un percorso nuovo
    Day since = 0;                      // dal (nuovo): il primo giorno della versione, o la data della correzione
    std::optional<Day> until;           // deviata: l'ultimo giorno; vuoto: la fine non e' ancora decisa
    std::string reason;                 // deviata: il motivo (testo comune)
    StopsChange change;
    Code before_trip;                   // la corsa di prima in corse.json: quella della versione, o della versione di prima; vuota: la stessa, corretta
};

// Le correzioni di una versione del turno, dalla piu' nuova; poi quelle della versione da cui e' nata, scritte prima che nascesse.
std::vector<const LineEdit*> edits_back(const Shift& s, const ShiftVersion& v);

// La correzione di una corsa di linea ha spostato le attivita' del turno, e con loro l'inizio o la fine.
struct CorrectedHours {
    struct End {
        Day since = 0;                  // da quando vale la correzione
        std::optional<Minutes> before;  // vuoto: l'ora di prima non si sa (non ha mai girato, o in giorni diversi era diversa)
    };
    std::optional<End> start, end;
};

class TripSigns {
public:
    TripSigns(const Package& p, const Index& idx);
    // Il segno di quella corsa, quel giorno, per chi ne fa i passaggi da from a to. days: per quanti giorni si segna un orario nuovo (0: mai). parts: i pezzi che lo stesso turno fa delle
    // altre corse, per dire "prima" del pezzo suo anche quando il punto di cambio non c'e' piu'.
    std::optional<TripSign> on(const Code& trip, Day d, std::size_t from, std::size_t to, int days, const std::map<Code, Part>& parts = {}) const;

    // L'inizio e la fine del turno spostati da una correzione, negli stessi giorni in cui la correzione si segna, e solo se le ore del turno sono ancora quelle scritte allora. Se il turno comincia
    // (o finisce) con la corsa corretta lo dice gia' il suo segno.
    CorrectedHours corrected_hours(const ShiftDay& sd, int days) const;

private:
    struct Change {                     // un cambio di contenuto di una versione, dal piu' vecchio
        Day since = 0, first = 0;       // da quando vale; il primo giorno in cui gira davvero
        std::vector<LineStop> before;
        Code before_trip;
        std::optional<Day> written;     // una correzione: quando e' stata scritta
    };
    struct Of {
        const LineTripVersion* version = nullptr;
        const LineDeviation* deviation = nullptr;
        std::vector<Change> changes;
    };
    std::map<Code, Of> trips_;
};

// Le fermate che la versione faceva l'ultimo giorno in cui ha girato prima di quella data, non deviata (per la correzione che si sta scrivendo: com_era e' la versione prima di
// correggerla). Vuoto: con quella versione non si e' mai girato.
std::optional<std::vector<LineStop>> stops_before(const LineTrip& t, const LineTripVersion& com_era, Day date, const Index& idx);

}  // namespace kzero
