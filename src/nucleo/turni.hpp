#pragma once
// K-Zero - turni del giorno: in una data, chi fa ogni turno, con quali corse e attivita', con quale mezzo e da quale
// dei tre modi viene l'assegnazione (assegnazione del singolo giorno > servizio fisso > rotazione: vince il piu'
// preciso, turno per turno). Tiene conto di calendari, festivita', assenze, disponibilita', scadenze e fermi.
// Il programma non inventa assegnazioni: se nessun modo da' una persona, il turno e' scoperto.
// "Giornata della persona" e "giornata del mezzo" sono due viste degli stessi turni.

#include <algorithm>
#include <map>
#include <set>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "annullate.hpp"
#include "controlli.hpp"
#include "giorni_corse.hpp"
#include "pacchetto.hpp"

namespace kzero {

// Da dove viene la persona del turno, e da dove viene il mezzo.
enum class PersonSource { None, Rotation, Fixed, Day };
enum class VehicleSource { None, Shift, Usual, Day };

// Fatti con le date che impediscono alla persona prevista di fare il turno quel giorno.
enum class PersonImpediment { None, Absent, OutsideAvailability, LoanNotValid, LicenceExpired, AuthorizationExpired };

// Fatti con le date che impediscono al mezzo previsto di fare il turno quel giorno.
enum class VehicleImpediment { None, Stopped, UseNotAuthorized, LoanNotValid };

// Una corsa (intera o un pezzo) o un'attivita' del turno, in un giorno in cui c'e'.
struct PlannedItem {
    const ShiftItem* item = nullptr;
    const Trip* trip = nullptr;     // nullptr per un'attivita'
    std::size_t from = 0, to = 0;   // primo e ultimo passaggio del pezzo
    bool whole = true;              // corsa intera
    Minutes start = 0, end = 0;
    double loaded_km = 0.0, empty_km = 0.0;   // km scritti nei dati (corsa o pezzo; attivita': km a vuoto)
    bool km_known = true;           // K-022: false per un pezzo di una corsa da scheda i cui capi non hanno km (km a 0, non noti)
    bool uses_vehicle = true;       // impegna il mezzo del turno
    // K-048. Annullata: la corsa di linea che quel giorno non si fa, o un'attivita' che serve solo a corse annullate. Km zero, e non blocca mai una cosa vera.
    const Cancellation* cancelled = nullptr;
    ResolvedChoices choices;        // con cancelled: come si tratta
    bool skipped = false;           // vera, ma quel giorno non si fa: il turno "non viene", o una pausa saltata da "dopo"
    Minutes usual_start = 0, usual_end = 0;   // le ore del turno: diverse da start ed end solo se "dopo" l'ha spostata
    bool outside = false;           // annullata, e fuori dalla giornata: "dopo" comincia piu' tardi, o finisce prima
    bool real() const { return !cancelled && !skipped; }
    bool moved() const { return start != usual_start; }
};

// Un candidato di una rotazione per un turno in un giorno.
struct RotationCandidate {
    const Rotation* rotation = nullptr;
    std::size_t row = 0;
    int step = 0;
    const Person* person = nullptr;
};

// Perche' vale l'orario solito al posto di "dopo" (K-048).
// Reserve: si sposterebbe una riserva o una reperibilita'. NotVerified: chi legge non puo' aprire i dati personali.
enum class WhyUsual { None, NoTrips, Reserve, Place, OtherShift, VehicleBusy, Absent, Unavailable, Stopped, NotVerified };
// Perche' chi fa il turno viene lo stesso, dove la scelta era "non viene": resta una riserva, o due interruzioni dicono cose diverse.
enum class WhyComes { None, Reserve, Different };
// Un capo del turno con delle corse annullate e la scelta "dopo": spostato, o perche' no.
struct LaterEnd {
    bool asked = false;             // c'era da spostare qualcosa
    WhyUsual why = WhyUsual::None;  // con asked: None = spostato
    std::string other;              // con OtherShift e VehicleBusy: l'altro turno
    Code from, to;                  // con Place: dove finisce quello che c'e' prima, dove comincia quello che resta
    bool moved() const { return asked && why == WhyUsual::None; }
};

// Il turno in un giorno.
struct ShiftDay {
    const Shift* shift = nullptr;
    const ShiftVersion* version = nullptr;   // K-047: la versione di quel giorno (mezzo, luoghi, elementi, competenze)
    Day day = 0;
    std::vector<PlannedItem> items;   // solo corse e attivita' che valgono quel giorno, nell'ordine del turno
    Minutes start = 0, end = 0;       // ricavati dalla prima e dall'ultima corsa o attivita' (anche oltre le 24:00)
    std::optional<Minutes> vehicle_start, vehicle_end;   // quando il turno impegna il mezzo

    // K-048: le corse annullate. Senza, tutto quello che segue resta com'e' qui.
    bool has_cancelled = false;
    bool no_trips = false;            // almeno una corsa annullata, e nessuna corsa vera
    bool stays_home = false;          // nessuna corsa, e l'azienda ha scelto "non viene": il turno c'e', ma non si fa niente. Ore e km zero, persona e mezzo liberi
    WhyComes why_comes = WhyComes::None;
    LaterEnd later_start, later_end;
    Minutes usual_start = 0, usual_end = 0;   // l'inizio e la fine soliti
    // Se la corsa torna: un fatto che oggi tocca solo le cose annullate (K-CTR-259).
    const Absence* absence_if_back = nullptr;
    bool unavailable_if_back = false;
    const VehicleStop* stop_if_back = nullptr;
    bool any_real() const { return std::any_of(items.begin(), items.end(), [](const PlannedItem& i) { return i.real(); }); }

    // Persona: il modo piu' preciso che la da'.
    PersonSource person_source = PersonSource::None;
    const Person* planned = nullptr;   // persona prevista (anche se poi un fatto glielo impedisce)
    const Person* person = nullptr;    // chi fa il turno: nullptr = scoperto
    RotationCandidate rotation;        // con PersonSource::Rotation
    const FixedAssignment* fixed = nullptr;
    const DayAssignment* person_assignment = nullptr;
    PersonImpediment person_impediment = PersonImpediment::None;
    const Absence* absence = nullptr;
    const Licence* licence = nullptr;
    const ClientAuthorization* authorization = nullptr;
    const Loan* person_loan = nullptr;
    // Tutti i candidati di ogni modo (piu' di uno: errore K-CTR-065 o K-CTR-066).
    std::vector<RotationCandidate> rotation_candidates;
    std::vector<const FixedAssignment*> fixed_candidates;
    std::vector<const DayAssignment*> day_candidates;   // tutte le assegnazioni del giorno per questo turno

    // Mezzo.
    VehicleSource vehicle_source = VehicleSource::None;
    const Vehicle* planned_vehicle = nullptr;
    const Vehicle* vehicle = nullptr;   // nullptr = senza mezzo
    const DayAssignment* vehicle_assignment = nullptr;
    VehicleImpediment vehicle_impediment = VehicleImpediment::None;
    const VehicleStop* stop = nullptr;
    const UseAuthorization* use_authorization = nullptr;
    const Loan* vehicle_loan = nullptr;
    // Turni da assistente o da secondo autista: il mezzo su cui la persona e' a bordo (dal turno dell'autista).
    const Vehicle* aboard = nullptr;

    // K-017: con il tipo di un servizio non noto (dato particolare che l'utente non puo' aprire) un fatto che dipende dal tipo si
    // valuta per ogni tipo possibile: uguale per tutti = certo, diverso = non verificato. Il calcolo non legge mai il tipo in
    // altro modo, quindi "certo" o "non verificato" non dicono niente del tipo. Un risultato non verificato tiene il valore
    // previsto (la persona o il mezzo, come se il fatto non ci fosse; il fatto possibile resta in person_impediment o
    // vehicle_impediment) e lo dice qui. Con tutti i tipi noti tutto e' certo.
    bool person_fact_verified = true;    // il fatto sulla persona (o che non ci sia) e' certo
    bool vehicle_fact_verified = true;   // il fatto sul mezzo (o che non ci sia) e' certo
    bool person_verified = true;         // chi fa il turno (person, anche nullptr = scoperto) e' certo
    bool vehicle_verified = true;        // il mezzo del turno (vehicle, anche nullptr = senza mezzo) e' certo
    bool aboard_verified = true;         // il mezzo su cui e' a bordo (aboard) e' certo
    bool verified() const { return person_verified && vehicle_verified && aboard_verified; }

    bool uncovered() const { return person == nullptr; }
    // Punto dei dati in cui e' scritta l'assegnazione della persona (la riga della rotazione, il servizio fisso,
    // l'assegnazione del giorno); il turno se nessun modo da' una persona. Resta lo stesso nei giorni diversi, cosi' i
    // problemi uguali di molti giorni si raggruppano.
    const Source& person_position() const;
    // Punto dei dati in cui e' scritto il mezzo (assegnazione del giorno o turno).
    const Source& vehicle_position() const;
};

// K-047: una versione qualunque del turno ha quella corsa (intera o un pezzo)? "Questa corsa la usa un turno?" guarda sempre tutte le versioni: una corsa usata
// solo in una versione vecchia non si toglie.
bool shift_uses_trip(const Shift& s, const Code& trip);
bool version_uses_trip(const ShiftVersion& v, const Code& trip);

// K-047: le date dei periodi della versione (e la chiusura del turno) toccano quel periodo? Senza guardare il calendario: una versione senza date si'.
bool version_dates_in(const Shift& s, const ShiftVersion& v, DateRange period);

// Inizio assoluto di un orario di un giorno: minuti dall'inizio del 1970-01-01 (per confrontare giorni diversi,
// anche a cavallo della mezzanotte).
inline long long absolute(Day d, Minutes m) { return static_cast<long long>(d) * 1440 + m; }

// Dove sta un pezzo di corsa: i passaggi di inizio e di fine, oppure perche' non si trova.
enum class PartProblem { None, PlaceNotOnTrip, Ambiguous, Reversed };
struct PartResolution {
    PartProblem problem = PartProblem::None;
    std::size_t from = 0, to = 0;
    const TripPoint* bad = nullptr;   // il punto che non va
};
PartResolution resolve_part(const ShiftTrip& part, const Trip& trip);

// Usi dei mezzi ammessi per un servizio di un tipo dato: il regolamento del contratto, se lo dice; altrimenti le norme
// dell'azienda del contratto. Nessun valore = nessuna regola (nessun uso richiesto). Il tipo e' un parametro: con il tipo del
// servizio non noto si chiede per ogni tipo possibile (possible_kinds, K-017).
std::optional<std::vector<Code>> allowed_uses(const Service& s, ServiceKind kind, const Index& idx);
// Gli usi ammessi per ogni tipo possibile del servizio: uno solo se il tipo e' noto, uno per tipo dello schema se non lo e'.
using UsesByKind = std::vector<std::optional<std::vector<Code>>>;
UsesByKind allowed_uses_by_kind(const Service& s, const Index& idx);

// K-014: i requisiti dei dati che dipendono dal tipo di servizio (dato particolare: rivela il servizio per disabili), fuori
// dagli orari (per gli orari: kind_dependence, orari.hpp). Lo dicono i dati, mai il nome:
// - gli usi dei mezzi per tipo di servizio: regolamenti (usi_dei_mezzi) e norme (usi_per_servizio), allowed_uses;
// - l'autorizzazione del committente per tipo di servizio: regolamenti (autorizzazione_del_committente),
//   required_authorizations;
// - il vincolo di destinazione di un mezzo che nomina tipi di servizio (ammessi.tipi_servizio);
// - le condizioni dei regolamenti con tipi di servizio (assistente a bordo, adulto alla fermata). Oggi nessuna uscita le usa:
//   kzero dimostrazione guarda solo le condizioni sul grado e sui posti.
// Senza i dati particolari i problemi che nascono da questi requisiti si contano soltanto (Problem::by_service_kind) e, se il
// pacchetto ne ha almeno uno, i turni scoperti o senza mezzo per un fatto con le date si mostrano tutti con lo stesso testo,
// senza la causa (DECISIONI.md, K-014).
// K-017: per chi non puo' leggere il tipo (non noto) ogni requisito si valuta per ogni tipo possibile dello schema: uguale per
// tutti = certo, diverso = non verificato (Outcome). Ogni nuovo requisito del tipo va qui e si valuta allo stesso modo.
struct KindRequirements {
    std::vector<const Regulation*> vehicle_uses;           // regolamenti con usi dei mezzi per tipo
    std::vector<const Norms*> service_uses;                // norme con usi per tipo di servizio
    std::vector<const Regulation*> client_authorization;   // regolamenti con l'autorizzazione del committente per tipo
    std::vector<const Vehicle*> constraints;               // mezzi con un vincolo di destinazione per tipo
    std::vector<const Regulation*> conditions;             // regolamenti con condizioni per tipo
    bool any() const {
        return !vehicle_uses.empty() || !service_uses.empty() || !client_authorization.empty() || !constraints.empty() ||
               !conditions.empty();
    }
};
KindRequirements kind_requirements(const Package& p);

// Requisiti di guida: la persona puo' guidare il mezzo secondo le norme? Missing = manca un'abilitazione (sempre
// sbagliato); Expired = le avrebbe, ma quel giorno una e' scaduta (fatto con la data).
enum class LicenceStatus { Ok, Missing, Expired };
struct LicenceResult {
    LicenceStatus status = LicenceStatus::Ok;
    const DrivingRequirement* requirement = nullptr;   // il requisito non soddisfatto
    const Licence* expired = nullptr;                  // con Expired: un'abilitazione scaduta
};
LicenceResult check_licences(const Person& p, const Vehicle& v, const Norms& n, Day d);

// Autorizzazioni del committente che servono all'autista per le corse di un turno in un giorno: una per committente, con il
// primo servizio che la chiede.
struct RequiredAuthorization {
    const Contract* contract = nullptr;   // il committente e' quello del contratto
    const Service* service = nullptr;
    // K-017: Yes = la chiede con certezza; Unverified = solo per alcuni tipi possibili dei servizi (tipo non noto).
    Outcome required = Outcome::Yes;
};
std::vector<RequiredAuthorization> required_authorizations(const ShiftDay& sd, const Index& idx);

// Quando il turno e' davvero occupato (K-048): dal primo all'ultimo elemento, ma si divide dove c'e' una cosa annullata. Senza cose annullate un pezzo solo, com'era prima.
// vehicle: solo gli elementi che usano il mezzo (se non ce n'e' nessuno, tutto il turno).
struct Span {
    Minutes start = 0, end = 0;
};
std::vector<Span> real_spans(const ShiftDay& sd, bool vehicle);
// I buchi: dalla fine della cosa vera prima all'inizio di quella dopo (all'inizio e alla fine del turno, dall'orario solito), con la prima corsa annullata che c'e' dentro.
struct Hole {
    Span span;
    const PlannedItem* item = nullptr;
};
std::vector<Hole> cancelled_holes(const ShiftDay& sd, bool vehicle);

// Lo stesso posto per il mezzo: lo stesso luogo, o entro i metri scritti dall'azienda (di tutte e due, il numero piu' piccolo). Un luogo privato non e' mai lo stesso di un altro.
bool same_place(const Code& a, const Code& b, const CompanySettings* one, const CompanySettings* two, const Index& idx);
// Il mezzo previsto: l'assegnazione del giorno, quello del turno, o l'abituale della persona prevista. Mai un fatto che dipende dal tipo di servizio (K-014, K-017).
const Vehicle* expected_vehicle(const ShiftDay& sd, const Index& idx);

// Totali di un turno in un giorno: km a pieno e a vuoto scritti nei dati, minuti fermi tra un elemento e l'altro.
double loaded_km(const ShiftDay& sd);
double empty_km(const ShiftDay& sd);
// K-022: i pezzi di corse da scheda con i km non noti (non contati in loaded_km ed empty_km, che sono la somma dei km noti).
int unknown_km_parts(const ShiftDay& sd);
Minutes idle_minutes(const ShiftDay& sd);

// Luogo in cui finisce e in cui comincia un elemento del turno (per le pause tra un elemento e l'altro).
const Code& end_place(const PlannedItem& it);
const Code& start_place(const PlannedItem& it);

// Tragitto casa -> ricovero del mezzo (andata e ritorno), in km in linea d'aria; nessun valore senza coordinate.
inline std::optional<double> commute_km(const Person& p, const Coord& depot) {
    if (!p.home || !p.home->coord) return std::nullopt;
    return 2.0 * air_km(*p.home->coord, depot);
}

// Chi fa ogni turno, giorno per giorno. Prepara una volta sola gli indici (calendari, assegnazioni, assenze, fermi).
class Planner {
public:
    explicit Planner(const Package& p);
    Planner(const Planner&) = delete;
    Planner& operator=(const Planner&) = delete;

    const Package& package() const { return p_; }
    const Index& index() const { return idx_; }
    const CalendarDays& days() const { return days_; }

    // Tutti i turni che ci sono nel giorno d (dentro il periodo del pacchetto), in ordine di inizio e di codice.
    // only: solo quei turni (nullptr: tutti). Il risultato di ognuno e' lo stesso se dentro ci sono anche i turni che fanno le stesse corse (il mezzo a bordo) e se quel giorno, quello
    // prima e quello dopo non c'e' niente di annullato (l'orario "dopo" guarda tutti gli altri).
    std::vector<ShiftDay> day(Day d, const std::set<const Shift*>* only = nullptr) const;

    // L'elemento del turno c'e' nel giorno d? Una corsa se vale il suo calendario (e il pezzo si trova nella corsa),
    // un'attivita' se vale il suo calendario (o non ne ha), se e' uno dei suoi giorni, se valgono le sue condizioni (K-049) e, se serve a delle corse,
    // se ne gira almeno una (K-047). I giorni della versione del turno si guardano a parte.
    // Una corsa annullata non c'e' (K-048: item_cancelled).
    bool item_on(const ShiftItem& item, Day d) const;
    // Quel giorno e' annullata: una corsa di linea, o un'attivita' che serve solo a corse che non girano, almeno una annullata.
    const Cancellation* item_cancelled(const ShiftItem& item, Day d) const;
    const CancelledTrips& cancelled() const { return cancelled_; }
    // Tratta quella corsa, quel giorno, come da riorganizzare anche se il suo calendario gira: per vedere se puo' tornare (src/api/ritorni.hpp).
    void hold(const Code& trip, Day d, const LineTrip* line, bool on) { cancelled_.hold(trip, d, line, on); }
    // La versione del turno che vale il giorno d (K-047): nei suoi periodi, nel suo calendario, prima della chiusura del turno;
    // nullptr = quel giorno il turno non c'e'. Due versioni lo stesso giorno sono un errore (K-CTR-257): vale il numero piu' basso.
    const ShiftVersion* version_on(const Shift& s, Day d) const;
    // Quello che il turno fa il giorno d (versione, elementi, inizio e fine, quando usa il mezzo), senza dire chi lo fa ne' con quale mezzo. Falso: non c'e'.
    bool what_it_does(const Shift& s, Day d, ShiftDay& sd) const;
    // Il turno c'e' il giorno d: ha una versione, con almeno una corsa o un'attivita', anche annullata.
    bool shift_on(const Shift& s, Day d) const;
    // K-049: quando comincerebbe e finirebbe il turno quel giorno, all'ora solita, se ogni corsa (la chiave) fosse quella di prima (il valore). Vuoto: nel turno quella di prima non c'e'.
    std::optional<Span> hours_with(const ShiftDay& sd, const std::map<Code, Code>& before) const;
    // In quanti giorni del periodo del pacchetto c'e' il turno, con tutte le sue versioni.
    int shift_days(const Shift& s) const;

    // La corsa e' fatta da una scheda (i km dei passaggi coprono tratti piu' lunghi: part_km).
    bool card_trip(const Code& trip) const { return card_trips_.count(trip) > 0; }

    // Usi dei mezzi ammessi per un servizio del pacchetto, per ogni tipo possibile (allowed_uses_by_kind), calcolati una volta
    // sola.
    const UsesByKind& uses_of(const Service& s) const;

private:
    bool activity_day(const ShiftActivity& a, Day d) const;   // il calendario, i giorni della settimana e le condizioni: non "serve a"
    void resolve_person(ShiftDay& sd) const;
    void resolve_vehicle(ShiftDay& sd) const;
    void person_facts(ShiftDay& sd) const;
    void person_vehicle_facts(ShiftDay& sd) const;
    void vehicle_facts(ShiftDay& sd) const;
    void aboard(ShiftDay& sd, const std::vector<ShiftDay>& day) const;
    void cancelled_day(ShiftDay& sd) const;   // K-048: nessuna corsa vera: viene o non viene
    void person_and_vehicle(ShiftDay& sd) const;
    // K-048, "dopo": i capi del turno che si possono spostare (il luogo torna), e se alla nuova ora la persona e il mezzo ci sono.
    static bool on_reserve(const PlannedItem& i, const CompanySettings* s);
    std::vector<PlannedItem> later_items(const ShiftDay& sd, bool start, LaterEnd& out) const;
    void later(std::vector<ShiftDay>& out, Day d) const;
    static void hours_of(ShiftDay& sd);              // inizio, fine e quando usa il mezzo, dagli elementi
    std::vector<ShiftDay> usual_day(Day d, const std::set<const Shift*>* only = nullptr) const;   // il piano con l'orario solito, senza "a bordo"

    // Corsa e pezzo di ogni elemento-corsa dei turni: non cambiano da un giorno all'altro, si calcolano una volta sola.
    struct TripItem {
        const Trip* trip = nullptr;
        const std::vector<char>* days = nullptr;   // giorni del calendario della corsa
        PartResolution part;
    };

    const Package& p_;
    Index idx_;
    CalendarDays days_;
    CancelledTrips cancelled_;
    LineTripDays line_days_;      // K-049: di quale corsa e' il giorno, per le corse nominate nelle condizioni
    std::unordered_map<const ShiftItem*, TripItem> trip_items_;
    std::unordered_map<const ShiftItem*, std::vector<const ShiftItem*>> serves_;   // K-047: le corse della stessa versione a cui serve un'attivita'
    std::set<Code> card_trips_;   // K-021: le corse fatte da una scheda (i km dei passaggi coprono tratti piu' lunghi)
    std::unordered_map<const Service*, UsesByKind> service_uses_;
    // Per ogni rotazione, riga e passo: i turni del passo (posizioni in Package::shifts) e la persona della riga.
    struct RotationRowPlan {
        const Person* person = nullptr;
        std::vector<std::vector<std::size_t>> steps;   // vuoto = riposo
    };
    std::vector<std::vector<RotationRowPlan>> rotation_plan_;
    std::map<std::pair<Day, Code>, std::vector<const DayAssignment*>> day_assignments_;
    std::map<Code, std::vector<const FixedAssignment*>> fixed_;
    std::map<Code, std::vector<const Absence*>> absences_;
    std::map<Code, std::vector<const VehicleStop*>> stops_;
};

// I controlli sui turni che si fanno giorno per giorno, solo da un giorno a un altro e con quel piano (controlli_turni.cpp): i problemi non sono raggruppati, ognuno ha un giorno solo.
void check_shift_days(const Planner& plan, Day from, Day to, std::vector<Problem>& out);

}  // namespace kzero
