#pragma once
// K-Zero - i limiti di accesso dei luoghi contro i mezzi delle schede servizio (K-044, K-CTR-250).
//
// Le regole (DECISIONI.md, K-044):
// - si guardano le versioni di scheda servizio (del committente o della ditta) nei giorni in cui girano e contano (PointsCalendar::runs) dentro
//   il periodo del pacchetto, e il luogo di ogni riga, pubblico o privato; non le corse, i turni e i tratti di strada;
// - il mezzo di una riga e' quello della versione, se riconosciuto; sulle righe di un giro con una scelta "mezzo piu' grande" che vale quel
//   giorno (giro_choice_for) e' quello della scelta, e se la scelta non lo scrive, o non e' nel pacchetto, quel giro non si controlla. La riga
//   di confine tra due giri si controlla con il mezzo di tutti e due;
// - in un giorno valgono insieme i limiti "sempre" e quelli a periodo che lo comprendono: per ogni misura la massima piu' bassa, con la sua
//   causa (tutte, se la stessa misura e' scritta piu' volte); un divieto uguale conta una volta con tutte le sue cause;
// - il mezzo non passa con un divieto per il suo codice o che vale per la sua categoria, o con una misura oltre la massima (uguale passa); una
//   misura che il luogo limita e il mezzo non ha e' "non verificabile";
// - (regola del supervisore) un divieto M2 vale anche per i mezzi M3, piu' grandi; un divieto M1 solo per M1 (es. una strada riservata agli
//   autobus) e un divieto M3 solo per M3. Con i divieti M2 e M3 insieme un M3 ha una riga sola, con le due categorie e tutte le cause;
// - un avviso per versione, luogo e mezzo, per ogni gruppo di giorni con lo stesso elenco di limiti (anche nei valori e nelle cause), con i mezzi
//   dell'azienda del contratto che in tutti quei giorni li rispettano tutti. I posti, la pedana e i turni non si guardano.
// L'avviso e' comune: codici, misure, cause e giorni; mai le note, l'indirizzo del luogo o i codici delle persone.
#include <array>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "pacchetto.hpp"

namespace kzero {

// I controlli che check_access_limits puo' dare (la regola del K-043: verificato alla compilazione dove nascono i problemi).
inline constexpr Check kAccessChecks[] = {Check::VehicleOverPlaceLimits};

// Le misure che un luogo puo' limitare, nell'ordine in cui si mostrano.
enum class AccessMeasure { Length, Width, Height, Mass };
inline constexpr std::array<AccessMeasure, 4> kAccessMeasures = {AccessMeasure::Length, AccessMeasure::Width, AccessMeasure::Height,
                                                                 AccessMeasure::Mass};

// I limiti che valgono in un luogo in un giorno (le cause nell'ordine dell'elenco fisso, AccessCause).
struct MeasureLimit {
    double max = 0;
    std::set<AccessCause> causes;
};
struct BanOfDay {
    std::optional<Code> vehicle;
    std::optional<VehicleCategory> category;
    std::set<AccessCause> causes;
};
struct PlaceLimits {
    std::array<std::optional<MeasureLimit>, 4> measures;   // per AccessMeasure
    std::vector<BanOfDay> bans;
};
PlaceLimits place_limits_on(const Place& place, Day d);

// Se un divieto scritto per una categoria vale per un mezzo di quella categoria "vehicle": per la stessa categoria, e M2 anche per M3.
bool category_ban_covers(VehicleCategory banned, VehicleCategory vehicle);

// Un limite che il mezzo non rispetta, o che non si puo' verificare (la misura del mezzo non e' scritta).
struct LimitNotMet {
    std::optional<AccessMeasure> measure;       // una misura...
    double max = 0;
    std::optional<double> vehicle_value;        // nessun valore = non verificabile
    bool vehicle_ban = false;                   // ... oppure un divieto per il mezzo...
    std::set<VehicleCategory> categories;       // ... o per la categoria: quelle scritte nel luogo che valgono per il mezzo (M2, M3 o tutte e due)...
    std::optional<VehicleCategory> larger;      // ... e la categoria del mezzo, se non e' tra quelle scritte: vale perche' il mezzo e' piu' grande
    std::set<AccessCause> causes;
    bool certain() const { return !measure || vehicle_value.has_value(); }
};
std::vector<LimitNotMet> limits_not_met(const PlaceLimits& limits, const Vehicle& vehicle);
// L'elenco dei limiti come testo fisso per il messaggio (Param::Kind::AccessLimits): codici e numeri, le parole le mette il catalogo dell'API.
std::string limits_text(const std::vector<LimitNotMet>& limits);

// I mezzi che passano in un luogo in tutti quei giorni: dell'azienda (o in prestito a lei in tutti quei giorni), mai ipotetici, diversi da
// "current", con tutti i limiti rispettati con le misure scritte. Dal piu' grande al piu' piccolo (posti, poi codice).
std::vector<const Vehicle*> vehicles_that_pass(const Package& p, const Code& company, const Place& place, const Code& current,
                                               const std::vector<Day>& days);

// K-CTR-250 su tutto il pacchetto (solo kzero controlla: check_package).
void check_access_limits(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
