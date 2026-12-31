#pragma once
// K-Zero - le linee (K-045): il registro delle linee affidate e delle corse di linea con le loro versioni (linee.json). Qui le regole: i pezzi
// di una versione, il contenuto che torna, i giorni, le righe dell'ingresso standard, le modifiche a pezzi e i controlli. Nessun testo: i
// problemi hanno il loro codice (catalogo dell'API); i rifiuti li scrive l'API.
//
// Regole (docs/formato-dati.md, "linee.json"; DECISIONI.md, K-045):
// - la LINEA affidata (quello che il committente affida e paga) e la CORSA di linea (il viaggio del mezzo) sono due cose distinte; le linee
//   che una corsa fa, ognuna con il suo pezzo, stanno nella VERSIONE della corsa;
// - ogni tratto della corsa sta in un pezzo e in uno solo; un passaggio si indica con il luogo e la volta, mai con il solo luogo;
// - le versioni di una corsa non si sovrappongono mai; un buco e' ammesso (la corsa non gira); si ordinano per "dal", non per numero;
// - i km che il committente non ha scritto sono "non scritti", mai 0;
// - K-CTR-015 (calendario senza giorni) non guarda mai i calendari del registro: il registro tiene anche gli anni passati e futuri;
// - i cambi temporanei (K-046): deviazioni (di una versione), interruzioni e date aggiunte (della corsa). Cosa fa la corsa un giorno lo dice una
//   regola sola, LineDays: tutti i conti passano da li'.

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "pacchetto.hpp"

namespace kzero {

// --- Codici, calendari, giorni ---------------------------------------------------------------------------------------------

// "LN-000001", "CL-000001"; line_code_number: il numero di un codice con quel prefisso (vuoto se la forma non e' quella).
std::string line_code(int number);
std::string line_trip_code(int number);
std::optional<int> line_code_number(const std::string& prefix, const Code& code);

// I calendari fatti dal registro (delle versioni, delle deviazioni e dei servizi): K-CTR-015 non li guarda; un calendario di base non puo' essere uno di questi.
std::set<Code> line_calendars(const LineRegister& r);
// Il calendario di una versione senza i cambi temporanei: la base, i giorni della settimana, il suo periodo.
Calendar line_version_calendar(const LineTripVersion& v);
// Quanti giorni avrebbe la versione dentro un periodo, senza i cambi temporanei.
int line_version_days(const LineTripVersion& v, DateRange within, const Index& idx);
// La versione che vale quel giorno (nullptr = nessuna, un buco) e l'ultima che finisce prima.
const LineTripVersion* line_version_on(const LineTrip& t, Day d);
const LineTripVersion* line_version_before(const LineTrip& t, Day d);
// Le versioni in ordine di "dal".
std::vector<const LineTripVersion*> line_versions_by_date(const LineTrip& t);

// --- I cambi temporanei (K-046) ---------------------------------------------------------------------------------------------

// La versione con quel numero (nullptr: non c'e'). Le deviazioni di una versione, e le interruzioni e le date aggiunte, in ordine di giorno.
const LineTripVersion* line_version(const LineTrip& t, int number);
std::vector<const LineDeviation*> line_deviations_of(const LineTrip& t, int version);
std::vector<const LineInterruption*> line_interruptions_by_date(const LineTrip& t);
std::vector<const LineExtraDay*> line_extra_days_by_date(const LineTrip& t);
// I giorni veri di una deviazione: dal - al dentro il periodo della versione, mai riscritti (to < from: nessuno).
DateRange line_deviation_range(const LineTripVersion& v, const LineDeviation& d);
// La deviazione prende quel giorno: e' nel suo periodo e, se ha i giorni scritti, e' uno di quelli. Anche se quel giorno la corsa non gira.
bool line_deviation_takes(const LineTripVersion& v, const LineDeviation& d, Day day);
// Il primo giorno in cui finisce una delle linee della versione (vuoto: nessuna ha una fine).
std::optional<Day> line_first_end(const LineRegister& r, const LineTripVersion& v);
// La fine della versione o, se l'ha tagliata la fine di una linea, quella che riprenderebbe annullandola: con questa si confrontano le deviazioni, se no
// un taglio renderebbe sbagliato quello che era giusto.
Day line_version_full_end(const LineRegister& r, const LineTripVersion& v);
// Il primo giorno che prenderebbero tutte e due, fino a "fine" (line_version_full_end). Vuoto: nessuno.
std::optional<Day> line_deviations_meet(const LineDeviation& a, const LineDeviation& b, Day fine);
// La deviazione vista come una versione: il contenuto e i codici suoi, i giorni suoi o della versione, la base della versione, il periodo tagliato.
LineTripVersion line_deviation_as_version(const LineTripVersion& v, const LineDeviation& d);

// Cosa fa la corsa un giorno. UNA REGOLA per tutti (kzero linee, i conti dei comandi, i rifiuti, gli elementi), nell'ordine:
// 1. nessuna versione: non gira; 2. un'interruzione: non gira; 3. una data aggiunta: gira; 4. un giorno della settimana della versione in cui vale il
// calendario di base: gira; se no non gira. Se gira, il contenuto e' della deviazione che prende quel giorno, se c'e'; se no della versione.
struct LineDay {
    const LineTripVersion* version = nullptr;
    const LineDeviation* deviation = nullptr;          // quella che prende il giorno, anche se la corsa non gira
    const LineInterruption* interruption = nullptr;
    const LineExtraDay* extra = nullptr;
    bool planned = false;                              // punto 4, senza guardare interruzioni e date aggiunte
    bool would_run() const { return version && (extra || planned); }   // senza guardare le interruzioni
    bool runs() const { return would_run() && !interruption; }
};
class LineDays {
public:
    LineDays(const LineTrip& t, const Index& idx);     // t e idx devono restare
    LineDay on(Day d) const;
private:
    const LineTrip& trip_;
    const Index& idx_;
    std::vector<Calendar> calendars_;                  // uno per versione, senza i cambi temporanei
};
// Il periodo di tutte le versioni della corsa (vuoto: nessuna).
std::optional<DateRange> line_trip_range(const LineTrip& t);

// Quando qualcuno ha scritto a mano in un calendario del registro, un giorno la corsa puo' fare un altro percorso da quello del registro: la versione al
// posto della deviazione, o al contrario. I passi per scrivere quei giorni nel registro, nell'ordine in cui riescono: ogni deviazione resta con proprio i
// giorni che ha nel file. Un giorno lasciato in mezzo divide la deviazione in due, al bordo la accorcia, se era l'unico la toglie; un giorno preso la allunga
// se e' attaccato, se no ne vuole un'altra, scritta prima di toccare lei (se no andrebbe perso).
struct LineDeviationStep {
    enum class Kind { New, Correct, Remove } kind = Kind::Correct;
    int number = 0;                    // la deviazione; per una nuova, quella di cui ha il motivo e le modifiche
    Day from = 0;
    std::optional<Day> to;             // vuoto = aperta
    std::optional<Weekdays> days;      // vuoti = non si scrivono
    bool rest = false;                 // New: il resto di una deviazione divisa, da scrivere dopo che lei e' stata accorciata
};
// before, after: la corsa prima e dopo il comando che riscriverebbe quei calendari (after sta in r). I passi si fanno prima del comando, ma con i giorni che
// lui lascia, cosi' poi si puo' ripetere. by_hand: ogni giorno in cui il file dice un altro percorso dal registro, e quale (0 la versione, se no la
// deviazione); lost: quelli che il comando perderebbe.
std::vector<LineDeviationStep> line_deviation_steps(const LineTrip& before, const LineTrip& after, const LineRegister& r, const Index& idx,
                                                    const std::map<Day, int>& by_hand, const std::map<Day, int>& lost);

// --- I pezzi ------------------------------------------------------------------------------------------------------------------

enum class LinePartFault {
    None,
    OneSided,         // solo "da" o solo "a"
    Missing,          // piu' linee e una senza pezzo
    PlaceNotOnTrip,   // il luogo (o la volta) non c'e' tra le fermate
    NeedsOccurrence,  // la corsa passa piu' volte da quel luogo: serve la volta
    AtTransit,        // il confine e' un transito
    Reversed,         // "a" non viene dopo "da"
    Overlap,          // due pezzi hanno lo stesso tratto
    Gap,              // un tratto senza pezzo
    LineTwice,        // la stessa linea due volte
};
struct LinePartsResolved {
    LinePartFault fault = LinePartFault::None;
    std::string place;                                        // il luogo del difetto, o la linea (LineTwice, Missing)
    std::vector<std::pair<std::size_t, std::size_t>> range;   // per ogni linea della versione: prima e ultima fermata del suo pezzo
};
LinePartsResolved resolve_line_parts(const LineTripVersion& v);
// Il passaggio della fermata i, con la volta solo se serve.
LinePoint line_point_at(const std::vector<LineStop>& stops, std::size_t i);

// --- Il contenuto che torna -----------------------------------------------------------------------------------------------------

enum class LineContentFault {
    None,
    PeriodReversed,        // il periodo finisce prima di cominciare
    TooFewStops,
    TimeBackwards,         // l'orario torna indietro (stop)
    DepartureBefore,       // la partenza prima dell'arrivo (stop)
    TransitAtEnds,         // la prima o l'ultima fermata in transito (stop)
    TransitDeparture,      // un transito con la partenza (stop)
    SamePlaceTwice,        // due righe di fila nello stesso luogo (stop)
    KmOnFirstStop,         // km sulla prima fermata: i km sono dalla fermata prima
    PlaceUnknown,          // detail: il luogo
    PlacePrivate,          // detail: il luogo (una casa non entra in un file tutto comune)
    BaseUnknown,           // detail: il calendario
    BaseFromLines,         // il calendario di base e' del registro, o ci arriva attraverso altri calendari
    NoWeekdays,
    LineUnknown,           // detail: la linea
    Parts,                 // parts
    DifferentCompanies,    // le linee sono di contratti di aziende diverse
    ConnectionNotOnTrip,   // detail: il luogo della coincidenza (K-CTR-030)
    ConnectionWait,        // la corsa parte prima dell'arrivo da aspettare (K-CTR-028)
    ConnectionGuarantee,   // la corsa arriva dopo la partenza da garantire (K-CTR-029)
};
struct LineContent {
    LineContentFault fault = LineContentFault::None;
    int stop = -1;
    std::string detail;
    LinePartsResolved parts;
};
// Il primo difetto del contenuto di una versione (r: il registro in cui sta, per le linee e i suoi calendari).
LineContent line_content_fault(const LineTripVersion& v, const LineRegister& r, const Index& idx);

// --- I km ------------------------------------------------------------------------------------------------------------------------

// I km di una versione, pieni o vuoti: il totale del committente; se non c'e', la somma delle righe solo se ogni tratto ha i suoi km (un
// tratto con i soli pieni e' tutto a pieno: i vuoti sono 0); se no "non scritti", mai 0.
struct LineKm {
    enum class From { NotWritten, Total, Rows } from = From::NotWritten;
    double km = 0;
};
LineKm line_loaded_km(const LineTripVersion& v);
LineKm line_empty_km(const LineTripVersion& v);

// --- L'ingresso standard ----------------------------------------------------------------------------------------------------------
// Una riga per valore, "campo: valore" (docs/formato-dati.md, "I comandi delle linee").

enum class LineInputMode {
    NewLine,        // kzero nuova-linea: la linea e, se ci sono righe della corsa, la sua corsa
    NewTrip,        // kzero nuova-corsa-linea
    ChangeTrip,     // kzero cambia-corsa-linea
    CorrectVersion, // kzero correggi-corsa-linea --versione
    CorrectTrip,    // kzero correggi-corsa-linea senza --versione: il nome e i codici della corsa
    CorrectLine,    // kzero correggi-linea
    Lot,            // kzero lotto-linee
    NewDeviation,        // kzero nuova-deviazione (K-046)
    CorrectDeviation,    // kzero correggi-deviazione
    NewInterruption,     // kzero interrompi-corse
    CorrectInterruption, // kzero correggi-interruzione
    Confirmation,        // kzero chiudi-interruzione --riapri (K-048): solo la conferma
    ExtraDays,           // kzero aggiungi-date-corsa
};
struct LineStopEdit {
    enum class Kind { Remove, AddAfter, AddBefore, MoveAfter, MoveBefore, Time, Departure, Transit, LoadedKm, EmptyKm } kind = Kind::Remove;
    LinePoint ref, target;
    LineStop stop;                       // AddAfter, AddBefore
    Minutes time = 0;
    std::optional<Minutes> departure;    // vuoto = togliere la partenza
    bool transit = false;
    std::optional<double> km;            // vuoto = togliere i km
    int line = 0;
};
enum class LineInputFault { None, UnknownField, RepeatedField, BadValue, StopsAndEdits };
struct LineInput {
    // La linea (o il lotto: nome e nota).
    std::optional<std::string> name;
    bool lot_set = false;
    std::optional<Code> lot;                      // con lot_set: vuoto = nessun lotto
    std::optional<std::vector<ExternalCode>> external;
    // La corsa.
    std::optional<std::string> trip_name;
    std::optional<std::vector<ExternalCode>> trip_external;
    // La versione.
    std::optional<Day> from, to;
    std::optional<std::vector<LinePart>> lines;
    std::optional<Code> base;
    std::optional<Weekdays> days;
    std::optional<std::vector<LineStop>> stops;
    std::vector<LineStopEdit> edits;
    bool totals_set = false;
    std::optional<double> total_loaded, total_empty;
    std::optional<std::vector<Connection>> connections;
    std::optional<std::string> display_text, note;   // vuoto = togliere
    // I cambi temporanei (K-046).
    std::optional<std::string> reason;
    bool to_open = false;                             // "al: aperta"
    bool days_of_version = false;                     // "giorni: della versione"
    std::optional<LineStopBy> by;
    // La conferma e le scelte di un'interruzione (K-048). Una scelta scritta "dell'azienda" si toglie: *_set, e il valore vuoto.
    std::optional<std::string> confirmed_from;
    std::optional<std::pair<Day, Minutes>> confirmed_when;
    bool view_set = false, hours_set = false, no_trips_set = false;
    CancelledChoices choices;
    LineInputFault fault = LineInputFault::None;
    std::string field;   // il campo della riga sbagliata
    int line = 0;
    bool any_trip() const;   // c'e' almeno una riga della corsa o della versione
    bool empty() const;
};
LineInput parse_line_input(const std::vector<std::string>& rows, LineInputMode mode);
// "committente", "azienda", "causa_esterna" (vuoto: un'altra parola).
std::optional<LineStopBy> line_stop_by(const std::string& text);

// Mette le righe nel contenuto di una versione (non "dal" e "al": li mette il comando). Niente cambia se c'e' un rifiuto.
struct LineApply {
    enum class Refusal {
        None,
        MissingField,       // una corsa nuova: manca un campo che serve (detail)
        StopRefUnknown,     // una fermata indicata che la versione non ha (detail)
        StopRefAmbiguous,   // il luogo c'e' piu' volte: serve la volta
        StopEditConflict,   // due righe sulla stessa fermata che si contraddicono
        PartStopRemoved,    // la fermata di confine di un pezzo non c'e' piu': servono i pezzi nuovi (detail: la fermata)
        PartsNeeded,        // fermate riscritte tutte in una corsa con dei pezzi: servono i pezzi nuovi
        Content,            // content
    } refusal = Refusal::None;
    std::string detail;
    int line = 0;
    LineContent content;
    std::vector<LineStop> stops;     // con Content: le fermate nuove, quelle di content.stop (non quelle di prima)
    std::vector<std::string> what;   // cosa cambia
    bool stops_changed = false;      // fermate tolte, aggiunte o spostate: i km delle righe vicine e i totali sono da riguardare
};
LineApply apply_line_input(LineTripVersion& v, const LineInput& in, bool from_zero, const LineRegister& r, const Index& idx);

// --- Controlli (kzero controlla) -----------------------------------------------------------------------------------------------------

// K-CTR-010 (un riferimento del registro che non c'e', se nessun elemento lo dice gia'), K-CTR-009 (codici doppi), K-CTR-252 (versione tutta
// dentro il periodo del pacchetto senza giorni), K-CTR-253 (versione fuori dalle date del contratto), K-CTR-254 (registro incoerente), K-CTR-255 (una
// deviazione o un'interruzione aperta), K-CTR-258 (un'interruzione senza conferma), K-CTR-260 (una corsa da riorganizzare).
// K-CTR-251 (elementi diversi dal registro) lo fa l'API, con gli elementi come documenti (linee_scrittura.hpp).
inline constexpr Check kLineChecks[] = {Check::LineElementChanged, Check::LineVersionWithoutDays, Check::LineVersionOutsideContract,
                                        Check::LineRegisterInvalid, Check::LineTemporaryOpen,
                                        Check::LineUnconfirmed, Check::LineToReorganize};
// Le versioni (codice della corsa e numero) e le linee di cui K-CTR-254 dice gia' qualcosa: per loro gli avvisi tacciono. Un errore su un cambio
// temporaneo vale per tutte le versioni della corsa: i loro calendari dipendono da lui.
struct LineReported {
    std::set<std::pair<Code, int>> versions;
    std::set<Code> lines;
};
LineReported check_line_register(const Package& p, const Index& idx, std::vector<Problem>& out);   // K-CTR-254, K-CTR-009, K-CTR-010
void check_lines(const Package& p, const Index& idx, std::vector<Problem>& out);                   // tutti, tranne K-CTR-251

}  // namespace kzero
