#pragma once
// Modelli di dominio K-Zero: un solo modello dati per 4 o 500 mezzi, per aziende, consorzi ed enti di ogni paese.
// Orari = minuti dalla mezzanotte del giorno di servizio, anche oltre le 24:00 (07:45 -> 465; 25:30 -> 1530).
// Date = giorni dal 1970-01-01. Distanze in km; dove il nome dice altro vale il nome (_m = metri, _t = tonnellate).
// Ogni elemento ha un codice testuale scelto da chi scrive i dati, unico per tipo di elemento.
// Il nucleo riceve dati gia' controllati nella forma (dagli schemi JSON, nell'API): qui ci sono il modello
// e le regole del mestiere. Nessun valore di regola e nessun nome di committente: stanno nei dati
// (regolamenti e contratti).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <iterator>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "tempo.hpp"

namespace kzero {

using Code = std::string;   // codice K-Zero di un elemento

struct Coord {
    double lat = 0.0;   // WGS84, gradi decimali
    double lon = 0.0;
};

// Distanza in linea d'aria (km). Provvisoria: verra' sostituita dalla matrice delle distanze stradali.
inline double air_km(const Coord& a, const Coord& b) {
    constexpr double R = 6371.0, D = 3.14159265358979 / 180.0;
    const double dlat = (b.lat - a.lat) * D, dlon = (b.lon - a.lon) * D;
    const double h = std::sin(dlat / 2) * std::sin(dlat / 2) +
                     std::cos(a.lat * D) * std::cos(b.lat * D) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2 * R * std::asin(std::sqrt(h));
}

struct TimeWindow {
    Minutes open = 0;   // primo istante ammesso
    Minutes close = 0;  // ultimo istante ammesso
};

struct DateRange {
    Day from = 0;   // primo giorno compreso
    Day to = 0;     // ultimo giorno compreso
};

// Dove sta un dato nel pacchetto: file e percorso JSON standard (es. "corse.json", "/corse/3/passaggi/4").
// Lo scrive chi legge i file (l'API); il nucleo lo usa solo per dire dove sta un problema.
struct Source {
    std::string file;
    std::string pointer;
    int line = 0;     // riga e colonna nel file (0 = non note): servono quando il file non e' un JSON valido
    int column = 0;
};

// Riferimento a un altro elemento: il suo codice e il punto dei dati in cui e' scritto.
struct Ref {
    Code code;
    Source src;
};

// Codice dello stesso elemento in un altro sistema, es. sistema "Trasporti Provinciali", tipo "fermata", codice "6220PF".
struct ExternalCode {
    std::string system;
    std::string type;
    std::string code;
};

// --- Elenchi fissi ----------------------------------------------------------------
// Dove un valore dipende dal paese o dal committente c'e' "Other" con una descrizione nei dati.

enum class Grade { Kindergarten, Primary, LowerSecondary, UpperSecondary };   // infanzia ... secondaria di II grado

enum class VehicleCategory { M1, M2, M3 };   // categorie europee dei veicoli per persone

// Tipo di servizio dichiarato dal committente. Dal K-012 anche l'NCC (noleggio con conducente: gite, turismo, eventi): dice la
// natura del servizio, non la licenza del mezzo. "Promiscuo" non si dichiara: lo ricava derive_service sulla corsa.
enum class ServiceKind { Line, School, Disability, Ncc, Other };

// Tutti i tipi di servizio dello schema dei servizi (una prova lo confronta con lo schema), per valutare un requisito quando il
// tipo non e' noto (K-017).
inline constexpr ServiceKind kServiceKinds[] = {ServiceKind::Line, ServiceKind::School, ServiceKind::Disability, ServiceKind::Ncc,
                                                ServiceKind::Other};

// Chi viaggia: tipo di un gruppo di passeggeri della domanda.
enum class GroupType { Students, Disabled, LineUsers, AuthorizedAdults, Other };

// K-017: un dato particolare obbligatorio che l'utente puo' non poter leggere (pacchetto chiuso, senza il permesso dei dati
// particolari): il tipo di un servizio e quello di un gruppo. Non noto non diventa mai un valore (nessun "altro" di comodo):
// non c'e' un confronto diretto ne' una conversione, cosi' il compilatore rifiuta ogni uso che lo dimentica. Chi lo usa chiede
// known() e poi value(), oppure valuta il suo requisito per ogni valore possibile (possible_kinds). value() su un valore non
// noto e' un errore del programma (uscita 3), mai un risultato inventato.
template <class T>
class MaybeKnown {
public:
    MaybeKnown(T v) : v_(v) {}   // un valore noto (dai dati, o nelle prove)
    static MaybeKnown unknown() { return MaybeKnown(); }
    bool known() const { return v_.has_value(); }
    const T& value() const {
        if (!v_) throw std::logic_error("un dato non noto (K-017) e' stato letto come noto");
        return *v_;
    }

private:
    MaybeKnown() = default;
    std::optional<T> v_;
};

// I tipi che un servizio puo' avere: il suo, se e' noto; altrimenti tutti quelli dello schema. Mai ricavati da altri dati (codici
// esterni, nomi, gruppi): cosi' un esito "certo" o "non verificato" non dice niente del tipo (K-017).
inline std::vector<ServiceKind> possible_kinds(const MaybeKnown<ServiceKind>& k) {
    if (k.known()) return {k.value()};
    return {std::begin(kServiceKinds), std::end(kServiceKinds)};
}

// K-017: l'esito di un fatto che dipende dal tipo di servizio, valutato per ogni tipo possibile: uguale per tutti = certo (No o
// Yes), diverso = non verificato (Unverified). Con il tipo noto e' sempre certo.
enum class Outcome { No, Yes, Unverified };
// L'esito di una domanda fatta per ogni tipo possibile: c'e' stato almeno un si', almeno un no.
inline Outcome outcome_of(bool some_yes, bool some_no) {
    return some_yes && some_no ? Outcome::Unverified : some_yes ? Outcome::Yes : Outcome::No;
}
// "Almeno uno" tra esiti indipendenti (es. un servizio della corsa per cui il mezzo non va): certo se uno e' certo, non verificato
// se nessuno e' certo e uno non e' verificato.
inline Outcome any_of_outcomes(Outcome a, Outcome b) {
    if (a == Outcome::Yes || b == Outcome::Yes) return Outcome::Yes;
    if (a == Outcome::Unverified || b == Outcome::Unverified) return Outcome::Unverified;
    return Outcome::No;
}

enum class CenterType { Day, Therapy, SocioEducational, Other };   // diurno, terapie, socio-educativo, altro

// Esigenze di salute di una persona o di un gruppo (dati particolari).
enum class Need { Wheelchair, Assistant, Other };

// Rapporto di lavoro di una persona (persone.json). Sono "lavoro dipendente", per il significato del formato: tempo pieno,
// part-time, a chiamata, tempo determinato, stagionale (docs/formato-dati.md).
enum class EmploymentKind {
    Owner, FamilyHelper, Partner, FullTime, PartTime, OnCall, FixedTerm, Seasonal, SelfEmployed, Volunteer, Other
};
inline bool is_employee(EmploymentKind k) {
    return k == EmploymentKind::FullTime || k == EmploymentKind::PartTime || k == EmploymentKind::OnCall ||
           k == EmploymentKind::FixedTerm || k == EmploymentKind::Seasonal;
}

enum class ShiftRole { Driver, Escort, SecondDriver };   // autista, assistente a bordo, secondo autista

// Macro categorie di una corsa, ricavate da chi trasporta (vedi derive_service).
enum class ServiceType {
    Line,        // Servizi di Linee
    Disability,  // Servizi Handicap (disabili)
    School,      // Servizi Scolastici
    Ncc,         // Noleggio con conducente (K-012): gite, turismo, eventi
    Mixed,       // Servizi promiscui (fino al K-011 "ibridi")
    Other        // solo gruppi di tipo "altro"
};

// --- Luoghi -------------------------------------------------------------------------

enum class PlaceType {
    Stop,             // fermata pubblica
    School,           // scuola
    Center,           // centro (diurno, terapie, socio-educativo...)
    Depot,            // rimessa
    ExternalShelter,  // ricovero esterno
    Parking,          // punto di sosta del mezzo
    TransferPoint,    // punto di trasbordo
    DoorToDoor,       // punto porta a porta: la casa del passeggero (luogo privato)
};

enum class BanReason { Sign, Experience, Other };   // cartello, esperienza dell'autista, altro

// Che cosa limita l'accesso (K-044, luoghi.json versione 4): l'elenco e' fisso, nell'ordine in cui le cause si mostrano. Il motivo di un
// divieto (BanReason) dice come lo si sa, la causa dice che cosa c'e'.
enum class AccessCause { NarrowRoad, TightBend, NoTurningSpace, WeightLimit, LowHeight, UnpavedOrSteep, BadRoad, Other };

// Divieto di accesso per un mezzo preciso oppure per una categoria di mezzi.
struct AccessBan {
    std::optional<Ref> vehicle;
    std::optional<VehicleCategory> category;
    BanReason reason = BanReason::Sign;
    std::optional<AccessCause> cause;   // luoghi.json versione 4
    std::string note;                   // mai sui luoghi privati (la spiegazione va nella nota del luogo)
    Source src;
};

struct AccessLimits {
    std::optional<double> max_length_m, max_width_m, max_height_m, max_mass_t;
    // La causa di ogni misura massima (luoghi.json versione 4): mai senza la sua misura.
    std::optional<AccessCause> length_cause, width_cause, height_cause, mass_cause;
    std::vector<AccessBan> bans;
};

// Un giorno di ogni anno (K-044): mese 1-12 e giorno.
struct YearDay {
    int month = 1, day = 1;
};

// Un periodo in cui valgono dei limiti (K-044), con il primo e l'ultimo giorno compresi: con due date precise (from, to) oppure ripetuto ogni
// anno (yearly_from, yearly_to), anche a cavallo di capodanno (dal 15/11 al 15/4). Si confrontano mese e giorno: negli anni non bisestili un
// periodo che finisce il 29/2 finisce il 28/2, uno che comincia il 29/2 comincia l'1/3.
struct AccessPeriod {
    bool yearly = false;
    Day from = 0, to = 0;             // date precise
    YearDay yearly_from, yearly_to;   // ogni anno
    Source src;
    bool covers(Day d) const {
        if (!yearly) return from <= d && d <= to;
        int y = 0, m = 0, g = 0;
        ymd_from_day(d, y, m, g);
        const std::pair<int, int> x{m, g}, a{yearly_from.month, yearly_from.day}, b{yearly_to.month, yearly_to.day};
        return a <= b ? a <= x && x <= b : x >= a || x <= b;
    }
};

// Limiti che valgono solo nei loro periodi, insieme a quelli che valgono sempre (K-044).
struct PeriodLimits {
    std::vector<AccessPeriod> periods;
    AccessLimits limits;
    Source src;
    bool covers(Day d) const {
        for (const AccessPeriod& x : periods)
            if (x.covers(d)) return true;
        return false;
    }
};

// Autorizzazione di un punto di trasbordo: chi l'ha data, quando, con quale documento oppure "a voce".
struct TransferAuthorization {
    std::string authorized_by;
    Day date = 0;
    std::string document;   // vuoto = nessun documento
    bool verbal = false;    // autorizzato a voce
    std::string note;
    Source src;
};

struct Place {
    Code code;
    PlaceType type = PlaceType::Stop;
    bool is_private = false;   // casa di una persona: punto porta a porta o ricovero presso un'abitazione
    std::string name;          // nome ufficiale
    std::vector<std::string> alt_names;
    std::string address;       // indirizzo in un testo solo (solo luoghi privati; dalla versione 3 di luoghi.json il vecchio modo)
    std::string municipality;  // comune
    // K-033 (luoghi.json versione 3, solo luoghi privati): l'indirizzo a campi, dati personali (legati se il luogo e' la casa o il punto
    // di una persona). Il vecchio indirizzo in un testo solo non va mai insieme a via o civico, e il programma non lo divide mai.
    std::string street, number, hamlet, postcode;   // via, civico, frazione, cap
    std::optional<Coord> coord;
    std::vector<ExternalCode> external;
    // I limiti di accesso (dalla versione 4 di luoghi.json, K-044, anche sui luoghi privati): quelli che valgono sempre e quelli a periodo.
    // Valgono per il luogo, non per la persona; li confronta con i mezzi limiti_luoghi.hpp.
    std::optional<AccessLimits> limits;
    std::vector<PeriodLimits> period_limits;
    std::optional<TransferAuthorization> transfer;   // presente = punto di trasbordo autorizzato
    // Luogo sensibile (K-009, scelta di chi scrive i dati): dire che una persona ci va lascia capire un dato sulla
    // salute (es. un centro diurno o di terapia). Nelle uscite che lasciano riconoscere un passeggero (il nome o la
    // casa) senza i dati particolari, il legame con questo luogo e' riservato (API: LegameSensibile).
    bool sensitive = false;
    std::string note;
    Source src;
};

// Tratto di strada tra due luoghi con i suoi limiti (es. sottopasso, strada stretta).
struct RoadSegment {
    Code code;
    std::string name;
    Ref from, to;
    bool both_directions = true;
    AccessLimits limits;
    std::string note;
    Source src;
};

// --- Regolamenti: i parametri di un territorio o di un committente -------------------
// Il programma non conosce nessun valore: li legge da qui. Ogni parametro ha la sua fonte.

struct RuleSource {
    std::string document;     // vuoto = il documento del regolamento
    std::string point;        // punto del documento (es. "1.B.1")
    std::string references;   // altre norme citate
};

struct ValueRule {
    int value = 0;
    RuleSource source;
    Source src;
};

struct GradeValue {
    std::vector<Grade> grades;
    int value = 0;
};

struct GradeValuesRule {
    std::vector<GradeValue> values;
    RuleSource source;
    Source src;

    // Valore per un grado, se il regolamento lo fissa.
    std::optional<int> for_grade(Grade g) const {
        for (const auto& v : values)
            if (std::find(v.grades.begin(), v.grades.end(), g) != v.grades.end()) return v.value;
        return std::nullopt;
    }
};

// Una condizione vale se a bordo c'e' almeno uno dei gradi, dei tipi di gruppo e delle esigenze elencati
// (un elenco vuoto non pone condizioni) e il mezzo ha piu' posti per i passeggeri di seats_over.
struct PassengerCondition {
    std::vector<Grade> grades;
    std::vector<GroupType> group_types;
    std::vector<Need> needs;
    std::vector<ServiceKind> service_kinds;
    std::vector<CenterType> center_types;
    std::optional<int> seats_over;
};

// Regola fatta di condizioni alternative: basta che ne valga una.
struct ConditionsRule {
    std::vector<PassengerCondition> conditions;
    RuleSource source;
    Source src;
};

struct GradesRule {
    std::vector<Grade> grades;
    RuleSource source;
    Source src;
};

struct StandingRule {
    std::vector<Grade> forbidden_grades;   // gradi per cui i passeggeri in piedi non sono mai ammessi
    std::optional<int> max_minutes;
    std::optional<double> max_km;
    RuleSource source;
    Source src;
    // K-028 (regolamenti.json versione 4): i posti in piedi contano solo su un mezzo con uno di questi usi (carta di circolazione, o
    // un'autorizzazione all'uso valida quel giorno; es. l'uso "di linea": l'esercente di linea). Vuoto = nessuna condizione sull'uso.
    std::vector<Ref> uses;
};

struct PassengerSet {
    std::vector<Grade> grades;
    std::vector<GroupType> group_types;
};

struct ForbiddenCombination {
    PassengerSet first, second;   // chi sta nel primo insieme non viaggia con chi sta nel secondo
};

struct CombinationsRule {
    std::vector<ForbiddenCombination> combinations;
    RuleSource source;
    Source src;
};

// Usi dei mezzi (carta di circolazione) ammessi per alcuni tipi di servizio, es. scolastico e disabili: linea o
// noleggio con conducente. Sta nelle norme di un paese e, se un territorio decide diversamente, nel regolamento.
struct ServiceUses {
    std::vector<ServiceKind> kinds;
    std::vector<Ref> uses;   // codici degli usi (norme del paese)
    Source src;
};

struct ServiceUsesRule {
    std::vector<ServiceUses> values;
    RuleSource source;
    Source src;
};

// Per alcuni tipi di servizio l'autista ha bisogno di un'autorizzazione del committente (es. un cartellino di
// riconoscimento per i servizi speciali).
struct ClientAuthorizationRule {
    std::vector<ServiceKind> kinds;
    RuleSource source;
    Source src;
};

// La finestra oraria dei centri (K-032, regolamenti.json versione 5), per tipo di centro: i minuti dopo l'apertura entro cui arrivare
// (andata) e prima della chiusura da cui partire (ritorno), oppure l'orario fisso (l'orario della scheda e' l'appuntamento all'andata e la
// fine della seduta al ritorno: arrivo non dopo, partenza non prima, nessun margine). I numeri stanno nei dati, mai nel programma.
struct CenterWindowValue {
    std::vector<CenterType> center_types;
    std::optional<int> outbound_min, return_min;   // con la finestra
    bool fixed_time = false;                        // l'orario fisso
};
struct CenterWindowRule {
    std::vector<CenterWindowValue> values;
    RuleSource source;
    Source src;
};

// La salita fuori casa nelle schede persona (K-033, regolamenti.json versione 6): il documento della famiglia per salire a un punto (es.
// una fermata) invece che a casa e' obbligatorio (senza, il punto non si scrive) o consigliato (si scrive, con l'avviso). Per scendere fuori
// casa il documento serve sempre: non e' un parametro.
enum class BoardingDocument { Required, Advised };   // obbligatorio, consigliato
struct BoardingOutsideRule {
    BoardingDocument document = BoardingDocument::Advised;
    RuleSource source;
    std::string note;
    Source src;
};

struct Regulation {
    Code code;
    std::string authority;   // ente
    std::string title;
    std::string document;
    std::optional<Day> valid_from, valid_to;
    std::optional<ValueRule> max_wait_before_min;   // attesa massima prima dell'inizio delle lezioni
    std::optional<ValueRule> max_wait_after_min;    // attesa massima dopo la fine delle lezioni
    std::optional<ValueRule> max_home_stop_m;
    std::optional<ValueRule> max_stop_school_m;
    std::optional<ValueRule> min_stop_distance_m;
    std::optional<GradeValuesRule> min_home_school_m;
    std::optional<GradeValuesRule> min_pupils;      // alunni minimi per attivare un servizio
    std::optional<GradeValuesRule> max_ride_min;    // durata massima a bordo
    std::optional<ConditionsRule> assistant;        // quando serve l'assistente a bordo
    std::optional<ConditionsRule> adult_at_dropoff; // quando serve un adulto alla fermata di discesa
    std::optional<GradesRule> dropoff_without_adult;  // discesa senza adulto ammessa con l'autorizzazione dei genitori
    std::optional<StandingRule> standing;
    std::optional<CombinationsRule> forbidden;
    std::optional<ServiceUsesRule> vehicle_uses;                 // usi dei mezzi per tipo di servizio (versione 2)
    std::optional<ClientAuthorizationRule> client_authorization; // autorizzazione del committente (versione 2)
    std::optional<CenterWindowRule> center_window;               // finestra oraria dei centri (versione 5, K-032)
    std::optional<BoardingOutsideRule> boarding_outside;         // salita fuori casa (versione 6, K-033)
    std::optional<ValueRule> max_transfer_wait_min;              // attesa massima al trasbordo della catena (versione 7, K-041)
    Source src;
};

// --- Orari di lavoro (K-011): categorie di tempo, regimi e tipi di regola -----------------------------------------
// Le leggi sugli orari, i contratti collettivi e le scelte delle aziende sono dati (norme.json, aziende.json,
// persone.json): il programma conosce solo i tipi di regola, cioe' COME si conta. I NUMERI e le fonti stanno nei dati.
// Ogni regola ha una lettura certa e, se la legge e' incerta, una lettura prudente piu' severa: violare la certa e' un
// errore, violare solo la prudente un avviso "da confermare". Il programma non sceglie mai la lettura piu' comoda per
// dire "regolare" e, senza dati, non dice mai "regolare".

// Categoria di un minuto del lavoro di una persona (Reg. CE 561/2006 art. 4 e 16, D.Lgs. 234/2007 art. 3). Il riposo
// (tra due giornate) non e' una categoria degli elementi: e' il tempo fuori dalle giornate.
enum class TimeCategory {
    Driving,        // guida
    OtherWork,      // altre mansioni
    Availability,   // disponibilita' sul posto (pronto a partire, attesa con il mezzo)
    OnCall,         // reperibilita' (fuori dal posto di lavoro, a chiamata)
    Break,          // interruzione (pausa, libero da ogni servizio)
};
inline constexpr int kTimeCategories = 5;

// Soste non scritte tra due elementi della giornata (aziende.json versione 2): fino a N minuti una categoria, oltre
// un'altra (es. fino a 30 minuti disponibilita', oltre interruzione). Senza "oltre" vale sempre la prima.
struct UnwrittenStops {
    TimeCategory category = TimeCategory::Availability;
    std::optional<int> over_minutes;
    TimeCategory category_over = TimeCategory::Break;
    Source src;
};

// Famiglia di una regola: guida, riposi, lavoro, notturno, giornate. Un regime che vale per tutta la settimana (nota INL
// 61/2021) dice per quali famiglie e quali famiglie di un altro regime esclude.
enum class RuleFamily { Driving, Rest, Work, Night, Days };

// Tipi di regola: un elenco chiuso. Ognuno sa come si conta; i numeri stanno nei dati.
enum class RuleType {
    WorkCount,           // conteggio_lavoro: quali categorie e quali soste contano come lavoro
    MaxWork,             // lavoro_massimo: nel giorno, nella settimana, nel mese, in media su un periodo; straordinario
    ContinuousDriving,   // guida_continua: guida massima prima di un'interruzione che azzera il conto
    MaxDriving,          // guida_massima: tra due riposi, nel giorno, nella settimana, in due settimane; estensioni
    ContinuousWork,      // lavoro_continuo: lavoro massimo senza pausa e pause in base al lavoro del giorno
    DailyRest,           // riposo_giornaliero: nelle 24 ore, regolare, frazionato, ridotto, media
    WeeklyRest,          // riposo_settimanale: minimo, ridotto, entro N periodi di 24 ore, due settimane, cumulo, compensazione
    NightWork,           // lavoro_notturno: conteggio di una fascia e limite di lavoro con lavoro notturno
    MaxDays,             // giornate_massime: giornate di lavoro in un periodo mobile di anni
    MaxSpan,             // ampiezza_massima: dalla prima all'ultima attivita' della giornata
    ConsecutiveDays,     // giorni_consecutivi: giorni di lavoro di fila
};

// Il "giorno" di una regola lo dice la regola.
enum class RulePeriod {
    Workday,        // giornata: i turni che la persona comincia in quel giorno di calendario, anche oltre la mezzanotte
    Day24,          // 24_ore: le 24 ore dall'inizio della giornata
    Week,           // settimana: lunedi' 00:00 - domenica 24:00
    TwoWeeks,       // due_settimane: due settimane consecutive
    Month,          // mese di calendario
    BetweenRests,   // tra_due_riposi: il periodo tra due riposi giornalieri (o settimanali)
};

enum class RestMeasure {
    From24hStart,     // 24_ore_dall_inizio: nelle 24 ore dall'inizio della giornata un riposo ininterrotto
    From24hEndRest,   // 24_ore_dalla_fine_del_riposo: entro 24 ore dalla fine del riposo precedente un nuovo riposo
    BetweenWorkdays,  // tra_due_giornate: dalla fine di una giornata all'inizio della successiva
};

// Interruzione (o pausa) in parti, nell'ordine: es. 45, oppure 15 seguita da 30.
struct BreakPattern {
    std::vector<int> parts;
    bool occasional_only = false;   // vale solo per i servizi occasionali del regime
};

// Tempo inoperoso contato in parte come lavoro (L. 138/1958 art. 6 lett. f: il 12% fuori residenza).
struct IdleShare {
    std::vector<TimeCategory> categories;
    int percent = 0;
};

struct PauseNeed {
    int work_over = 0;   // con un lavoro del giorno oltre questi minuti...
    int pause = 0;       // ...pause per almeno questi minuti
};

struct ExceptBreaks {   // giornate escluse dalla media: con "quante" interruzioni di almeno "minuti"
    int minutes = 0;
    int count = 1;
};

// I parametri di una lettura (certa o prudente) di una regola. Ogni tipo usa i suoi; gli altri restano vuoti.
struct RuleParams {
    // conteggio_lavoro
    std::string measure_name;                  // es. "lavoro effettivo", "orario di lavoro"
    std::vector<TimeCategory> categories;      // categorie contate (conteggio); categorie che interrompono (guida continua)
    std::optional<int> stops_up_to;            // soste (interruzioni, reperibilita') fino a N minuti contate per intero
    std::optional<IdleShare> idle_away;        // tempo inoperoso fuori residenza contato in parte
    std::optional<IdleShare> idle_home;        // tempo inoperoso in residenza contato in parte
    // lavoro_massimo, guida_massima, ampiezza_massima, lavoro_notturno, guida_continua, lavoro_continuo
    std::optional<int> max_minutes;
    std::optional<int> normal_minutes;         // oltre il normale e fino al massimo: straordinario (avviso)
    std::optional<int> average_weeks, average_months, average_days;   // media su un periodo mobile
    std::optional<int> extension_max;          // guida_massima: estensione ammessa...
    std::optional<int> extension_times;        // ...al massimo tante volte a settimana
    // guida_continua
    std::vector<BreakPattern> resets;
    std::optional<int> short_counted_up_to;    // interruzioni brevi contate nella guida...
    std::optional<int> short_counted_count;    // ...le prime N
    std::optional<int> terminus_stops_over;    // eccezione: tutte le soste ai capolinea della giornata oltre N minuti
    // lavoro_continuo
    std::optional<int> fraction_min;           // pause in parti di almeno N minuti
    std::vector<PauseNeed> pauses;
    // riposo_giornaliero, riposo_settimanale
    std::optional<int> min_minutes;
    std::vector<int> split;                    // riposo frazionato: parti nell'ordine (es. 180, 540)
    std::optional<int> reduced_min;            // riposo ridotto: almeno tanti minuti...
    std::optional<int> reduced_times;          // ...al massimo tante volte (tra due riposi settimanali)
    std::optional<int> rest_average_min;       // media del riposo giornaliero...
    std::optional<int> rest_average_days;      // ...su tanti giorni consecutivi
    std::optional<int> rest_average_exclude_from;   // senza i riposi di almeno tanti minuti (il settimanale)
    std::vector<ExceptBreaks> rest_average_except;   // salvo le giornate con queste interruzioni
    bool on_call_interrupts = true;            // la reperibilita' interrompe il riposo
    std::optional<int> two_weeks_regular;      // in due settimane consecutive almeno tanti riposi regolari
    std::optional<int> within_24h_periods;     // il riposo settimanale comincia entro tanti periodi di 24 ore
    std::optional<int> cumulation_weeks;       // un riposo lungo vale per tante settimane accanto (cumulo)
    std::optional<int> compensation_weeks;     // riduzione compensata entro la fine della N-esima settimana dopo...
    std::optional<int> compensation_attached;  // ...attaccata a un riposo di almeno tanti minuti
    // lavoro_notturno
    std::optional<Minutes> band_from, band_to; // fascia (anche a cavallo della mezzanotte: 22:00-05:00)
    // giornate_massime, giorni_consecutivi
    std::optional<int> max_days;
    std::optional<int> years;
};

// Straordinario (es. L. 138/1958 art. 3): cosa chiede la legge, scritto nei dati.
struct Overtime {
    std::string notice;            // es. "denuncia entro 48 ore all'Ispettorato del lavoro e alla Motorizzazione civile"
    std::string recurring;         // es. "lo straordinario non meramente saltuario e' vietato, salvo speciali esigenze"
    bool recurring_to_confirm = false;
};

struct WorkRule {
    Code code;
    RuleType type = RuleType::MaxWork;
    RuleFamily family = RuleFamily::Work;
    RulePeriod period = RulePeriod::Workday;
    RestMeasure measure = RestMeasure::From24hStart;
    RuleParams certain;                    // lettura certa
    std::optional<RuleParams> prudent;     // lettura prudente (piu' severa), se la legge e' incerta
    std::string prudent_note;
    std::optional<Overtime> overtime;
    RuleSource source;
    bool to_confirm = false;               // senza lettura certa: solo avvisi
    std::string note;
    Source src;
};

// Valori di una condizione, certi o da confermare (es. i rapporti di lavoro a cui vale una legge).
template <class T>
struct Applies {
    bool present = false;            // la condizione c'e' (senza: vale per tutti)
    std::vector<T> certain, to_confirm;
};

// Persone trasportabili compreso il conducente (posti + posti in piedi + 1).
struct VehicleCondition {
    int persons_over = 0;
    bool to_confirm = false;
};

struct RouteCondition {
    std::optional<double> up_to_km, over_km;   // percorso della corsa fino a / oltre N km
    bool to_confirm = false;
};

// Corse escluse da un regime (es. servizi regolari di linea con percorso fino a 50 km, Reg. 561/2006 art. 3 a).
struct RegimeExclusion {
    std::vector<ServiceKind> kinds;
    // insieme_a (K-011 aggiunta 1): la voce vale per i suoi tipi solo se la corsa ha anche uno di questi tipi (es. i disabili
    // sulla stessa corsa dello scolastico: "chi sale in piu' non cambia il tipo di servizio"). Vuoto: sempre.
    std::vector<ServiceKind> together_with;
    std::optional<double> route_up_to_km;
    bool to_confirm = false;
    RuleSource source;
    std::string note;
    Source src;
};

// Come contano, per le regole di guida e di interruzione del regime, i minuti di guida delle corse che il regime esclude
// (o forse esclude: da confermare), es. Reg. 561/2006 art. 6 c. 5: "altre mansioni" (K-011 aggiunta 1). Nella lettura certa
// la categoria "certain", nella prudente "prudent"; le corse da confermare nella prudente sono sempre guida. Per il
// conteggio del lavoro restano lavoro come ogni altro minuto.
struct ExcludedDriving {
    TimeCategory certain = TimeCategory::OtherWork;
    TimeCategory prudent = TimeCategory::Driving;
    RuleSource source;
    std::string note;
    Source src;
};

enum class ExclusionEffect { Exclude, ToConfirm };   // l'altro regime non vale, oppure vale solo come "da confermare"

struct RegimeOverride {
    Ref regime;
    std::vector<RuleFamily> families;
    ExclusionEffect effect = ExclusionEffect::Exclude;
    Source src;
};

// Casi della legge che il programma non tratta (es. la multipresenza del Reg. 561/2006): se compaiono, un avviso.
enum class UntreatedCase { MultiManning };

struct UntreatedCaseEntry {
    UntreatedCase kind = UntreatedCase::MultiManning;
    RuleSource source;
    std::string note;
    Source src;
};

enum class RegimeKind { Law, CollectiveAgreement };   // legge, contratto collettivo

// Un regime: un insieme di regole di una fonte (una legge, un contratto collettivo), con dove si applica.
struct Regime {
    Code code;
    std::string name;
    RegimeKind kind = RegimeKind::Law;
    RuleSource source;
    std::optional<Day> valid_from, valid_to;
    bool to_confirm = false;
    std::string note;
    // Dove si applica. Condizioni sulla persona: ruolo del turno, rapporto, contratto collettivo. Condizioni sulla corsa:
    // tipo di servizio, mezzo, percorso, esclusioni (anche prese da un altro regime: come_regime).
    Applies<ShiftRole> roles;
    Applies<EmploymentKind> employments;
    Applies<std::string> agreements;
    Applies<ServiceKind> service_kinds;
    std::optional<VehicleCondition> vehicle;
    std::optional<RouteCondition> route;
    std::vector<RegimeExclusion> exclusions;
    std::optional<ExcludedDriving> excluded_driving;   // guida delle corse escluse (es. art. 6 c. 5 del 561)
    std::optional<Ref> like;   // come_regime: le condizioni sulla corsa e le esclusioni di un altro regime
    // Con come_regime e l'estensione alla settimana dell'altro regime: nei giorni della settimana senza le corse che lo
    // fanno valere, questo regime vale solo da confermare (di base: la legge non lo dice, K-011 aggiunta 1) o con certezza.
    bool like_extension_to_confirm = true;
    // Servizi occasionali (gite, noleggi): per le interruzioni che valgono solo per loro. Dal K-012 (norme versione 3) tipo
    // per tipo certi o da confermare (es. l'NCC certo, "altro" da confermare); la versione 2 aveva un solo "da confermare"
    // per tutto l'elenco, che si legge mettendo tutti i tipi tra i certi o tutti tra quelli da confermare.
    Applies<ServiceKind> occasional;
    RuleSource occasional_source;
    std::string occasional_note;
    // Estensione: una corsa che lo fa scattare vale per tutta la settimana, per queste famiglie.
    bool week_extension = false;
    std::vector<RuleFamily> extension_families;
    std::vector<RegimeOverride> overrides;   // altri regimi esclusi nei giorni (o nelle settimane) in cui vale
    std::vector<UntreatedCaseEntry> untreated;
    std::vector<WorkRule> rules;
    Source src;
};

// Cambio dell'ora (ora legale): un dato del paese, con la fonte (in Europa la direttiva 2000/84/CE). L'orologio salta
// dalle "from" alle "to" di quel giorno (es. 03:00 -> 02:00 l'ultima domenica di ottobre in Italia).
struct ClockChange {
    Day day = 0;
    Minutes from = 0, to = 0;
    Source src;
};

// Scelte dell'azienda o della persona sugli orari (livello 3): facoltative, preferenza oppure limite rigido.
enum class ChoiceStrength { Preference, Limit };

struct WorkChoice {
    RuleType type = RuleType::MaxWork;   // lavoro_massimo, guida_massima, ampiezza_massima, riposo_giornaliero, giorni_consecutivi
    RulePeriod period = RulePeriod::Workday;
    int value = 0;                       // minuti (o giorni per giorni_consecutivi)
    ChoiceStrength strength = ChoiceStrength::Preference;
    std::string note;
    Source src;
};

// La chiave della pausa fuori dal posto (rientro), decisa dal supervisore il 20/10: fermo minimo, fattore della guida a vuoto
// in piu', km a vuoto in piu' al massimo (facoltativo), forza. Ogni campo della persona vince su quello dell'azienda.
struct ReturnKey {
    std::optional<int> min_stop;          // minuti
    std::optional<double> driving_factor;
    std::optional<double> max_empty_km;
    std::optional<ChoiceStrength> strength;
    Source src;
};

// Speciali esigenze dell'azienda per una regola (es. lo straordinario della L. 138/1958 art. 3), con il riferimento.
struct SpecialNeed {
    Ref rule;
    std::string reference;
    std::string note;
    Source src;
};

// Giornate di lavoro prima del periodo del pacchetto (rapporto a chiamata): quante, contate da quando.
struct PriorDays {
    int days = 0;
    Day counted_from = 0;
    Source src;
};

// --- Norme di un paese: abilitazioni, usi dei mezzi, requisiti per guidare ----------------------------------
// Tutto e' un dato con la fonte: nessuna patente, nessun uso e nessun requisito e' scritto nel codice.

// Una voce di un elenco delle norme: un'abilitazione (es. patente D1, CQC persone) o un uso dei mezzi (es. servizio
// di linea, noleggio con conducente, uso proprio).
struct NormEntry {
    Code code;
    std::string name;
    std::optional<RuleSource> source;
    std::string note;
    Source src;
};

// Un modo per soddisfare un requisito: tutte queste abilitazioni insieme, se il mezzo rispetta i limiti indicati
// (es. patente D1 solo fino a 16 posti e 8 m di lunghezza).
struct LicenceAlternative {
    std::vector<Ref> licences;
    std::optional<int> max_seats;          // posti per i passeggeri
    std::optional<double> max_length_m;    // un mezzo senza lunghezza non rispetta il limite (prudenza)
    Source src;
};

// Requisito per guidare i mezzi di alcune categorie: vale se il mezzo e' di una delle categorie, ha i posti
// indicati, il rimorchio indicato e (se ci sono usi) uno degli usi. L'autista deve soddisfare una delle alternative.
// Valgono tutti i requisiti che corrispondono al mezzo (es. la patente per le dimensioni e la CQC per l'uso).
struct DrivingRequirement {
    std::vector<VehicleCategory> categories;
    std::optional<int> min_seats, max_seats;
    std::optional<bool> trailer;
    std::vector<Ref> uses;
    std::vector<LicenceAlternative> alternatives;
    RuleSource source;
    bool to_confirm = false;
    std::string note;
    Source src;
};

struct ServiceUsesNorm {
    ServiceUses value;
    RuleSource source;
    bool to_confirm = false;
    std::string note;
    Source src;
};

struct Norms {
    Code code;
    std::string name;
    std::string country;   // ISO 3166-1, es. "IT"
    std::vector<NormEntry> licences;
    std::vector<NormEntry> uses;
    std::vector<DrivingRequirement> requirements;
    std::vector<ServiceUsesNorm> service_uses;
    // Versione 2 (K-011): leggi e contratti collettivi sugli orari, cambi dell'ora.
    std::vector<Regime> regimes;
    std::vector<ClockChange> clock_changes;
    RuleSource clock_source;
    std::vector<std::string> health_words;   // versione 4 (K-018): parole sulla salute del paese
    std::string note;
    Source src;

    const NormEntry* licence(const Code& c) const {
        for (const auto& e : licences)
            if (e.code == c) return &e;
        return nullptr;
    }
    const NormEntry* use(const Code& c) const {
        for (const auto& e : uses)
            if (e.code == c) return &e;
        return nullptr;
    }
};

// --- Calendari ----------------------------------------------------------------------

struct DayEntry {
    Day day = 0;
    Source src;
};

struct Suspension {
    DateRange range;
    std::string reason;   // es. "chiusura del centro"
    Source src;
};

// Calendario delle festivita' di un paese o di un territorio (es. le feste nazionali, il santo patrono di un
// comune), con la fonte. Nessuna festivita' e' scritta nel codice, nemmeno quelle mobili come Pasqua: le date
// sono dati.
struct Holiday {
    Day day = 0;
    std::string name;          // es. "Natale"
    bool to_confirm = false;   // da confermare
    std::string note;
    Source src;
};

struct HolidayCalendar {
    Code code;
    std::string name;
    std::string country;     // codice ISO 3166-1 del paese, es. "IT"
    std::string territory;   // vuoto = tutto il paese
    RuleSource source;       // documento, punto, riferimenti
    std::vector<Holiday> days;
    std::string note;
    Source src;

    bool contains(Day d) const {
        for (const auto& h : days)
            if (h.day == d) return true;
        return false;
    }
};

// Un calendario puo' aggiungere o togliere i giorni di altri calendari o di calendari delle festivita'.
enum class CalendarLinkKind { Calendar, Holidays };

struct CalendarLink {
    CalendarLinkKind kind = CalendarLinkKind::Calendar;
    Ref ref;
};

// Un calendario vale in un giorno se (in quest'ordine, il primo che decide vince):
// - il giorno non e' una data tolta e non cade in una sospensione (altrimenti no);
// - il giorno e' una data aggiunta (allora si');
// - il giorno sta nel periodo (altrimenti no);
// - il giorno non e' un giorno di un calendario tolto (removes; altrimenti no);
// - il giorno e' un giorno di un calendario aggiunto (adds; allora si');
// - il giorno e' uno dei giorni della settimana e, se c'e' una base, vale anche la base.
struct Calendar {
    Code code;
    std::string name;
    std::vector<ExternalCode> external;
    std::optional<Ref> base;   // calendario di partenza: vale solo nei giorni in cui vale anche la base
    DateRange range;
    Weekdays days;
    std::vector<DayEntry> added, removed;
    std::vector<Suspension> suspensions;
    std::vector<CalendarLink> adds, removes;   // giorni di altri calendari aggiunti e tolti
    Source src;
};

// --- Scuole e centri (prima "Destination") ---------------------------------------------

// Attesa concordata con la scuola: minuti accettati prima e dopo le lezioni.
struct AgreedWait {
    int before_min = 0;
    int after_min = 0;
    std::string agreement;   // riferimento dell'accordo
    Source src;
};

enum class AuthorizedTimeKind { Arrival, Pickup };   // arrivo, ripresa

struct AuthorizedTime {
    AuthorizedTimeKind kind = AuthorizedTimeKind::Arrival;
    Minutes time = 0;
    std::string agreement;
};

// Orario di una scuola o di un centro in un periodo e in alcuni giorni della settimana.
struct Timetable {
    DateRange period;
    Weekdays days;
    Minutes start = 0;   // inizio delle lezioni o apertura
    Minutes end = 0;     // fine delle lezioni o chiusura
    std::optional<Minutes> arrive_by;   // ora di arrivo richiesta (es. centro: entro le 09:00)
    std::optional<AgreedWait> wait;
    std::vector<AuthorizedTime> authorized;
    Source src;
};

enum class InstituteKind { School, Center };

struct School {
    Code code;
    std::string name;
    Ref place;
    InstituteKind kind = InstituteKind::School;
    std::optional<Grade> grade;              // solo scuole
    std::optional<CenterType> center_type;   // solo centri
    std::string center_type_description;
    std::vector<ExternalCode> external;
    std::vector<Timetable> timetables;
    std::optional<int> max_ride_min;              // durata massima a bordo
    std::optional<Minutes> earliest_boarding;     // ora piu' presto di salita
    std::optional<Ref> calendar;                  // K-032 (scuole.json versione 2): i giorni di apertura per le schede persona
    Source src;
};

// --- Committenti, contratti, gruppi di servizi -----------------------------------------

// Committente: un ente (scuola, Comune, agenzia...: dati comuni) oppure, dal K-012, un privato (una persona: nome e nota sono
// dati personali, nella cassaforte; legati a un luogo sensibile come quelli dei passeggeri, riservatezza.hpp).
struct Client {
    Code code;
    std::string name;   // per un privato puo' mancare (pacchetto "solo numeri", o un utente senza il permesso)
    std::vector<ExternalCode> external;
    bool is_private = false;   // committenti_privati (committenti.json versione 2)
    std::string note;          // la nota di un privato (dato personale); quella di un ente non serve al calcolo
    Source src;
};

// Regole del committente sul mezzo (nel contratto, oppure nel servizio se diverse).
struct VehicleRules {
    std::optional<int> min_seats;          // mezzo minimo: posti per i passeggeri
    std::optional<int> max_seats;          // mezzo massimo ammesso
    std::optional<bool> ramp_required;     // pedana obbligatoria
    std::optional<int> max_ride_min;       // durata massima a bordo
    std::string recognized_category;       // categoria riconosciuta: quella richiesta, anche con un mezzo piu' grande
    Source src;
};

// Chi fornisce e paga l'assistente: lo stabilisce il contratto.
enum class EscortProvider {
    Client,     // Provincia, Comune, associazione: per l'azienda occupa solo un posto
    Company     // l'azienda: va pianificato e pagato come l'autista
};

// Contratto con un committente: le regole che valgono per i suoi servizi.
struct Contract {
    Code code;
    std::string name;
    Ref client;
    Ref company;
    Ref regulation;   // regolamento che vale per i suoi servizi
    std::optional<Day> valid_from, valid_to;
    EscortProvider escort_provider = EscortProvider::Client;
    VehicleRules rules;
    std::vector<ExternalCode> external;
    Source src;
};

// Gruppo di servizi affidati insieme (es. un "lotto").
struct ServiceLot {
    Code code;
    std::string name;
    Ref contract;
    std::vector<Ref> services;
    Source src;
};

// --- Servizi e domanda ------------------------------------------------------------------

enum class Direction { Outbound, Return };            // andata verso la scuola o il centro; ritorno
enum class CountKind { Exact, Estimated, Unknown };    // conteggi esatti, stimati, non noti (linee)

// Persone che salgono e scendono a una fermata secondo la domanda.
struct DemandStop {
    Ref place;
    int boarding = 0;
    int alighting = 0;
    int wheelchairs = 0;   // persone che salgono qui e viaggiano sedute sulla carrozzina (dato particolare)
    int folded_aids = 0;   // ausili piegati da caricare qui, carrozzine piegate comprese (dato particolare)
    Source src;
};

enum class PassengerStatus { Active, Suspended, Unlocked };   // attivo, sospeso, sbloccato dal committente
enum class Assignment { Proposed, Locked };   // proposta dal programma; scelta a mano e bloccata

struct StopAssignment {
    Ref place;
    Assignment mode = Assignment::Proposed;
};

// Come viaggia una persona con la carrozzina: seduta sulla carrozzina (servono pedana e posto carrozzina)
// oppure su un posto normale, con la carrozzina piegata da caricare (un ausilio piegato).
enum class WheelchairUse { None, Seated, Folded };

struct Needs {   // dati particolari
    WheelchairUse wheelchair = WheelchairUse::None;
    int folded_aids = 0;     // altri ausili dichiarati che viaggiano piegati (es. deambulatore)
    bool assistant = false;
    std::string other;

    // Ausili piegati da caricare: la carrozzina piegata e gli altri ausili.
    int folded_items() const { return (wheelchair == WheelchairUse::Folded ? 1 : 0) + folded_aids; }
};

struct Home {   // dati personali
    std::string address;
    std::string municipality;
    std::optional<Coord> coord;
};

// Un passeggero della domanda (solo nel livello "completo").
struct Passenger {
    Code code;
    std::string name;   // dato personale
    Home home;
    PassengerStatus status = PassengerStatus::Active;
    std::string status_reference;
    std::optional<StopAssignment> boarding, alighting;
    std::string reason;   // motivo scritto a mano (dato personale)
    Needs needs;
    Source src;

    bool travels() const { return status != PassengerStatus::Suspended; }
};

// Chi deve andare da dove a dove ed entro quando: un gruppo della domanda di un servizio.
struct PassengerGroup {
    Code code;
    std::string name;
    MaybeKnown<GroupType> type = GroupType::Students;   // dato particolare: non noto a chi non puo' leggerlo (K-017)
    std::string type_description;
    Direction direction = Direction::Outbound;
    std::optional<Ref> school;   // scuola o centro di arrivo (andata) o di partenza (ritorno)
    std::optional<TimeWindow> window;
    CountKind counts = CountKind::Exact;
    std::vector<DemandStop> stops;
    bool assistant_required = false;   // dato particolare
    std::vector<Passenger> passengers;
    Source src;

    int total_boarding() const {
        int n = 0;
        for (const auto& s : stops) n += s.boarding;
        return n;
    }
    int total_alighting() const {
        int n = 0;
        for (const auto& s : stops) n += s.alighting;
        return n;
    }
};

enum class TimeFreedom { Fixed, Free };   // orari del committente; liberi dentro il regolamento

// Il lavoro che un committente affida con un contratto: si paga, si perde, si rinuncia, si scambia.
struct Service {
    Code code;
    std::string name;
    std::vector<ExternalCode> external;
    MaybeKnown<ServiceKind> kind = ServiceKind::School;   // dato particolare: non noto a chi non puo' leggerlo (K-017)
    std::string kind_description;
    Ref contract;
    Ref calendar;
    TimeFreedom freedom = TimeFreedom::Fixed;
    std::optional<int> agree_threshold_min;   // oltre questo spostamento un cambio d'orario e' "da concordare"
    VehicleRules rules;                       // proprie del servizio, se diverse dal contratto
    std::vector<PassengerGroup> groups;       // la domanda
    std::vector<Ref> competences;             // competenze richieste a chi lo fa (versione 2; dato particolare)
    std::optional<bool> individual;           // K-021, versione 4: servizio individualizzato, per una persona sola (dato particolare)
    Source src;
};

// --- Corse (prima "Route") e passaggi (prima "StopVisit") --------------------------------

enum class TransferAction { Deliver, Receive };   // consegna, ricezione

// Meta' di un trasbordo: la consegna su una corsa o la ricezione su un'altra, con lo stesso codice.
struct TransferHalf {
    Code code;
    TransferAction action = TransferAction::Deliver;
    Ref group;
    int persons = 0;
    std::optional<Ref> passenger;
    Source src;
};

// Persone di un gruppo che salgono e scendono in un passaggio (come "St. Car." e "St. Scar." sulle schede).
struct PassageCount {
    Ref group;
    int boarding = 0;
    int alighting = 0;
    Source src;
};

enum class AssistantMove { None, Boards, Alights };

struct Passage {
    Ref place;
    Minutes time = 0;                   // arrivo nel luogo
    std::optional<Minutes> departure;   // partenza, se il mezzo aspetta
    bool transit = false;               // passa senza fermarsi
    std::vector<PassageCount> persons;
    AssistantMove assistant = AssistantMove::None;
    std::vector<TransferHalf> transfers;
    std::optional<double> loaded_km, empty_km;   // km dal passaggio precedente, come li scrive il committente
    Source src;

    Minutes leaves() const { return departure ? *departure : time; }
};

enum class ConnectionKind { WaitArrival, GuaranteeDeparture };   // aspettare l'arrivo; garantire la partenza

// Coincidenza con un servizio esterno (es. "treno FTM n. 3").
struct Connection {
    Ref place;
    std::string external_service;
    Minutes time = 0;   // arrivo (aspettare l'arrivo) o partenza (garantire la partenza) del servizio esterno
    ConnectionKind kind = ConnectionKind::WaitArrival;
    Source src;
};

// Corsa: il viaggio vero di un mezzo. Puo' soddisfare piu' servizi (allora e' promiscua).
struct Trip {
    Code code;
    std::string name;
    std::vector<ExternalCode> external;
    std::vector<Ref> services;
    Ref calendar;
    std::vector<Passage> passages;
    std::optional<double> total_loaded_km, total_empty_km;   // totali della scheda del committente
    std::vector<Connection> connections;
    std::string display_text;   // testo da esporre sul mezzo
    Source src;

    Minutes start() const { return passages.empty() ? 0 : passages.front().time; }
    Minutes end() const { return passages.empty() ? 0 : passages.back().time; }
    // Km a pieno e a vuoto: i totali della scheda; senza totali, la somma dei tratti.
    double loaded_km() const {
        if (total_loaded_km) return *total_loaded_km;
        double t = 0;
        for (const auto& p : passages) t += p.loaded_km.value_or(0.0);
        return t;
    }
    double empty_km() const {
        if (total_empty_km) return *total_empty_km;
        double t = 0;
        for (const auto& p : passages) t += p.empty_km.value_or(0.0);
        return t;
    }
};

// --- Mezzi e rimesse ---------------------------------------------------------------------

enum class Fuel { Diesel, Petrol, Methane, Lpg, Hybrid, Electric, Hydrogen, Other };

struct Dimensions {
    std::optional<double> length_m, width_m, height_m, mass_t, rear_overhang_m;
};

struct Power {
    Fuel fuel = Fuel::Diesel;
    std::string description;
    std::optional<double> battery_kwh;          // elettrici: capacita' della batteria
    std::optional<double> consumption_kwh_km;   // elettrici: consumo medio
    std::optional<int> min_charge_percent;      // elettrici: carica minima
};

// Persona o mezzo prestato a un'altra azienda (subaffidamento, consorzio, noleggio con conducente): ammesso nei
// turni di quell'azienda solo se dichiarato, con il riferimento dell'accordo.
struct Loan {
    Ref company;             // azienda che lo riceve
    std::string agreement;   // riferimento dell'accordo
    std::optional<Day> from, to;
    Source src;

    bool covers(Day d) const { return (!from || d >= *from) && (!to || d <= *to); }
};

// Autorizzazione a un uso in piu' rispetto alla carta di circolazione (in Italia la "distrazione": es. un mezzo di
// linea che fa noleggio), per singolo mezzo e con le date. Chi la rilascia e' un dato.
struct UseAuthorization {
    Ref use;                  // l'uso autorizzato
    std::string authority;    // ente che la rilascia
    std::string reference;    // riferimento del documento
    DateRange period;
    std::string prescriptions;
    Source src;
};

// Vincolo di destinazione: il mezzo fa solo certi servizi (per tipo o per contratto), fino a una data.
struct DestinationConstraint {
    std::vector<ServiceKind> kinds;
    std::vector<Ref> contracts;
    std::optional<Day> until;
    std::string source;   // da dove viene il vincolo (es. il contributo pubblico)
    std::string note;
    Source src;
};

struct Vehicle {
    Code code;
    Ref company;
    std::string plate;
    std::vector<ExternalCode> external;
    VehicleCategory category = VehicleCategory::M2;
    int seats = 0;                      // posti per i passeggeri, conducente escluso (sul libretto S.1 lo comprende)
    int standing = 0;                   // posti in piedi, solo se previsti dal libretto (S.2)
    int wheelchair_places = 0;          // carrozzine trasportabili al massimo
    int seats_lost_per_wheelchair = 0;  // posti a sedere persi per ogni carrozzina caricata
    bool has_ramp = false;              // pedana o sollevatore
    int ramp_seconds = 0;               // tempo per azionare la pedana a ogni fermata
    int aids_in_trunk = 0;              // ausili piegati che entrano nel bagagliaio (0 = niente bagagliaio)
    // Posti occupati da un ausilio piegato fissato tra i sedili (cinghie o ancoraggi): scelta facoltativa
    // dell'azienda. Nessun valore = tra i sedili non e' ammesso.
    std::optional<int> seats_per_aid_between;
    bool trailer = false;
    Dimensions dims;
    Power power;
    std::optional<double> daily_fixed_cost;   // nella valuta del pacchetto: assicurazione, bollo, ammortamento
    std::optional<double> cost_per_km;
    bool hypothetical = false;          // non ancora in flotta (scenari)
    // Versione 2 di mezzi.json.
    std::optional<Ref> use;                       // uso della carta di circolazione (norme del paese)
    std::vector<UseAuthorization> use_authorizations;
    std::optional<DestinationConstraint> constraint;
    bool spare = false;                           // mezzo di scorta: non usarlo non e' un avviso
    std::vector<Loan> loans;
    Source src;
};

// Rimessa o ricovero di un'azienda (prima "ParkingSpot").
struct Depot {
    Code code;
    Ref place;
    Ref company;
    bool charging = false;            // ricarica per i mezzi elettrici
    std::optional<int> capacity;      // quanti mezzi ci stanno
    Source src;
};

// Chi e che cosa deve stare sul mezzo.
struct Load {
    int seated = 0;        // passeggeri sui posti a sedere (anche chi ha la carrozzina piegata)
    int wheelchairs = 0;   // passeggeri seduti sulla propria carrozzina
    int folded_aids = 0;   // ausili piegati da caricare: carrozzine piegate, deambulatori...
    bool escort = false;   // l'assistente occupa un posto
    // K-028: i posti in piedi del mezzo sono ammessi per questo viaggio (lo decide il regolamento, mai il programma): chi non trova un
    // posto a sedere sta in piedi, fino ai posti in piedi del libretto. Falso = solo seduti, come prima del K-028.
    bool standing_ok = false;
};

// Esito: ci sta o no, dove vanno gli ausili piegati, quanti posti a sedere restano liberi.
struct Fit {
    bool admitted = false;
    int aids_in_trunk = 0;
    int aids_between_seats = 0;
    int free_seats = 0;   // posti a sedere ancora liberi; negativo = mancano posti
    int standing_used = 0;   // K-028: in piedi (solo con standing_ok): chi non trova un posto a sedere
    int free_standing = 0;   // K-028: posti in piedi ancora liberi (0 senza standing_ok)
    explicit operator bool() const { return admitted; }
};

// Ci sta questo carico sul mezzo?
// - chi viaggia seduto sulla carrozzina ha bisogno della pedana e di un posto carrozzina, e toglie posti a sedere;
// - l'assistente occupa un posto;
// - gli ausili piegati vanno prima nel bagagliaio; quelli che non ci stanno vanno tra i sedili, legati e
//   bloccati, solo se il mezzo lo ammette e se i posti che occupano sono liberi; altrimenti non e' ammesso;
// - K-028: con i posti in piedi ammessi (standing_ok) chi non trova un posto a sedere sta in piedi, fino ai posti in piedi del mezzo.
// Si contano gli ausili, non il loro volume. Nessun valore nel codice: tutto viene dal mezzo.
inline Fit fits(const Vehicle& v, const Load& load) {
    Fit f;
    f.aids_in_trunk = std::min(load.folded_aids, std::max(v.aids_in_trunk, 0));
    const int other_aids = load.folded_aids - f.aids_in_trunk;
    const bool between_allowed = v.seats_per_aid_between.has_value();
    if (between_allowed) f.aids_between_seats = other_aids;
    const int seats_for_aids = between_allowed ? other_aids * *v.seats_per_aid_between : 0;
    f.free_seats = v.seats - load.wheelchairs * v.seats_lost_per_wheelchair - (load.escort ? 1 : 0) - seats_for_aids -
                   load.seated;
    const bool wheelchairs_ok = load.wheelchairs == 0 || (v.has_ramp && load.wheelchairs <= v.wheelchair_places);
    const bool aids_ok = other_aids == 0 || between_allowed;
    const int standing = load.standing_ok ? std::max(v.standing, 0) : 0;
    f.standing_used = f.free_seats < 0 ? std::min(-f.free_seats, standing) : 0;
    f.free_standing = standing - f.standing_used;
    f.admitted = wheelchairs_ok && aids_ok && f.free_seats + standing >= 0;
    return f;
}

// Costo di una giornata del mezzo: quota fissa + km percorsi. Nessun valore se manca uno dei due costi.
inline std::optional<double> day_cost(const Vehicle& v, double total_km) {
    if (!v.daily_fixed_cost || !v.cost_per_km) return std::nullopt;
    return *v.daily_fixed_cost + total_km * *v.cost_per_km;
}

// Quanti giri servono per portare tutti con un mezzo (solo posti a sedere).
inline int trips_needed(const Vehicle& v, int passengers) {
    return v.seats > 0 ? (passengers + v.seats - 1) / v.seats : 0;
}

// --- Tempi di sosta (facoltativi finche' non confermati) -----------------------------------

enum class DwellKind { Student, Kindergarten, Disabled };   // studente, infanzia, disabile

struct PassengerDwell {
    DwellKind kind = DwellKind::Student;
    int boarding_s = 0;    // secondi per ogni passeggero che sale
    int alighting_s = 0;   // secondi per ogni passeggero che scende
};

struct DwellTimes {
    std::optional<int> per_stop_s;   // parte fissa per fermata
    std::vector<PassengerDwell> per_passenger;
    std::optional<int> school_unload_s;   // scarico a scuola
    Source src;
};

// --- Persone (autisti e assistenti a bordo) -------------------------------------------------------------
// Codice, azienda, presa servizio, mezzo abituale, ipotetica e prestiti sono dati comuni; il resto e' personale.
// Minimizzazione: nessun campo per codice fiscale, telefoni, mail, data di nascita, idoneita' medica.

enum class PersonRole { Driver, Escort };   // autista, assistente a bordo


struct HoursLimits {   // ore (con decimali) per giorno, settimana, mese
    std::optional<double> day, week, month;
};

struct DatedHours {
    std::optional<Day> from, to;
    std::optional<HoursLimits> planned, max;
    Source src;
};

// Fascia di disponibilita': nei giorni indicati, dalle alle.
struct Availability {
    std::optional<Day> from, to;
    Weekdays days;
    Minutes start = 0, end = 0;
    Source src;

    bool covers_date(Day d) const { return (!from || d >= *from) && (!to || d <= *to); }
};

struct HourlyCost {
    std::optional<Day> from, to;
    double value = 0.0;
    Source src;
};

// Abilitazione (patente, CQC...): il tipo e' un codice delle norme del paese.
struct Licence {
    Ref type;
    std::optional<Day> expiry;   // ultimo giorno di validita'
    std::string reference;
    Source src;

    bool valid_on(Day d) const { return !expiry || d <= *expiry; }
};

// Autorizzazione del committente (es. cartellino di riconoscimento per i servizi speciali).
struct ClientAuthorization {
    Ref client;
    std::string reference;
    std::optional<Day> expiry;
    Source src;

    bool valid_on(Day d) const { return !expiry || d <= *expiry; }
};

// Preferenza della persona: dato morbido (avviso se non rispettata), distinto dalla disponibilita' (rigida).
enum class PreferenceKind { FreeDays, TimeWindow, AvoidShifts, MaxBreak, Other };

struct Preference {
    PreferenceKind kind = PreferenceKind::Other;
    std::optional<Day> from, to;
    Weekdays days;                 // giorni liberi
    Minutes start = 0, end = 0;    // fascia oraria
    std::vector<Ref> shifts;       // turni da evitare
    int max_break_min = 0;         // pausa massima dentro un turno
    std::string description;
    Source src;

    bool covers_date(Day d) const { return (!from || d >= *from) && (!to || d <= *to); }
};

struct Person {
    Code code;
    Ref company;
    std::vector<PersonRole> roles;
    std::string name;                 // personale
    std::optional<Home> home;         // personale
    std::optional<Ref> base_place;    // rimessa o luogo abituale di presa servizio
    std::optional<Ref> usual_vehicle; // mezzo abituale
    bool hypothetical = false;        // non ancora assunta (scenari)
    EmploymentKind employment = EmploymentKind::Other;
    std::string employment_description;
    std::string agreement_code, agreement_name;   // contratto collettivo
    std::vector<DatedHours> hours;
    std::vector<Availability> availability;
    std::vector<HourlyCost> hourly_cost;
    std::vector<Licence> licences;
    std::vector<ClientAuthorization> authorizations;
    std::vector<Ref> competences;
    std::vector<Preference> preferences;
    std::vector<Loan> loans;
    // Versione 2 (K-011): scelte sugli orari per la persona (vincono su quelle dell'azienda), chiave del rientro, giornate
    // di lavoro prima del pacchetto (dati personali).
    std::vector<WorkChoice> choices;
    std::optional<ReturnKey> return_key;
    std::optional<PriorDays> prior_days;
    std::string note;                 // personale
    Source src;

    bool has_role(PersonRole r) const { return std::find(roles.begin(), roles.end(), r) != roles.end(); }
    bool has_competence(const Code& c) const {
        for (const auto& k : competences)
            if (k.code == c) return true;
        return false;
    }
};

// Assenza programmata: solo il tipo (elenco dell'azienda), mai la causa.
struct Absence {
    Ref person;
    Ref type;
    DateRange days;
    std::optional<Minutes> start, end;   // solo una parte di ogni giorno
    Source src;
};

// Fermo programmato di un mezzo (es. revisione).
struct VehicleStop {
    Ref vehicle;
    Ref type;
    DateRange days;
    std::optional<Minutes> start, end;
    std::string note;
    Source src;
};

// Il segno di una modifica a mano: il riferimento (es. la mail) e la data. Dell'elenco utenti (K-020), delle schede, delle linee e dei turni.
struct ManualMark {
    std::string reference;   // dato comune (entra nell'avviso sui nomi liberi)
    Day date = 0;            // scritta dall'utente (il programma non usa l'orologio)
};
struct LineMark {            // quando, con quale riferimento e da chi (linee, K-045; turni, K-047)
    ManualMark mark;
    Code user;
};
// La conferma scritta che una corsa non si fa (K-048): con che cosa, e quando.
struct LineConfirmation {
    std::string from;        // dato comune (entra nell'avviso sui nomi liberi)
    Day date = 0;
    Minutes time = 0;
    bool operator==(const LineConfirmation& o) const { return from == o.from && date == o.date && time == o.time; }
    bool operator!=(const LineConfirmation& o) const { return !(*this == o); }
};
struct LineStop {
    Code place;
    Minutes time = 0;
    std::optional<Minutes> departure;
    bool transit = false;
    std::optional<double> loaded_km, empty_km;   // dalla fermata prima; vuoti = non scritti
    Source src;
    Minutes leaves() const { return departure ? *departure : time; }
};
// Le ore del turno, di solito, prima e dopo la correzione di una corsa di linea che ha spostato le sue attivita' (K-049, turni.json versione 3).
struct HoursBefore {
    Code trip;                   // la corsa corretta
    Minutes start = 0, end = 0;  // adesso
    Minutes start_before = 0, end_before = 0;
    bool ran = true;             // le ore di prima hanno girato davvero almeno un giorno; se no non si dicono
};
struct LineEdit {            // una correzione: quali cose (mai i valori)
    LineMark mark;
    std::vector<std::string> what;
    std::optional<LineConfirmation> previous_confirmation = {};   // K-048: solo la conferma di prima resta scritta
    std::vector<LineStop> previous_stops = {};   // K-049 (linee.json versione 4), solo in una versione: le fermate che faceva l'ultimo giorno in cui ha girato prima della correzione
    std::vector<HoursBefore> hours_before = {};   // K-049 (turni.json versione 3), solo in una versione: una voce per ogni coppia di ore diversa; vuoto: le ore del turno sono rimaste quelle
};

// Che cosa fa l'azienda del turno con una corsa di linea annullata (K-048, aziende.json versione 8). Vuoto: non ha scelto. Le stesse scelte per una singola interruzione vincono.
enum class CancelledView { Stays, Removed };        // resta al suo posto con NON SI FA; tolta dall'elenco, con una riga in testa
enum class CancelledHours { Usual, Later };         // l'orario solito; comincia dopo, o finisce prima
enum class NoTripsDay { Comes, StaysHome };         // nel turno non resta nessuna corsa: viene lo stesso; non viene
struct CancelledChoices {
    std::optional<CancelledView> view;
    std::optional<CancelledHours> hours;
    std::optional<NoTripsDay> no_trips;
    bool empty() const { return !view && !hours && !no_trips; }
    bool operator==(const CancelledChoices& o) const { return view == o.view && hours == o.hours && no_trips == o.no_trips; }
};

// --- Turni del giorno, rotazioni, servizi fissi, assegnazioni del singolo giorno, blocchi -----------------
// Il turno del giorno e' l'unita' di base: il lavoro di una persona in un giorno. Chi lo fa lo dicono tre modi, dal
// piu' generale al piu' preciso (vince il piu' preciso, turno per turno): rotazione, servizio fisso, assegnazione del
// singolo giorno. Se nessuno da' una persona il turno e' scoperto: il programma non inventa assegnazioni.


// Mezzo del turno: preciso, il mezzo abituale dell'autista, da assegnare, nessuno.
enum class ShiftVehicleMode { Specific, Usual, ToAssign, None };

// Passaggio di una corsa che segna l'inizio o la fine di un pezzo: luogo e, se la corsa ci passa piu' volte, orario.
struct TripPoint {
    Ref place;
    std::optional<Minutes> time;
    Source src;
};

// Una corsa del turno, intera o un pezzo (cambio dell'autista lungo la corsa in un punto di cambio).
struct ShiftTrip {
    Ref trip;
    std::optional<TripPoint> from, to;
    std::optional<EscortProvider> escort;   // chi fornisce l'assistente su questa corsa, se diverso dal contratto
    std::string note;                     // ammessa nel file, non mostrata da nessuna uscita
};

// Attivita' senza passeggeri (tipo dall'elenco dell'azienda): luogo, orari, eventuali km a vuoto scritti a mano.
struct ShiftActivity {
    Ref type;
    Ref place;
    std::optional<Ref> to_place;
    Minutes start = 0, end = 0;
    std::optional<double> empty_km;
    std::optional<Ref> calendar;   // giorni in cui c'e' l'attivita' (dentro quelli del turno)
    std::optional<Weekdays> days;  // turni.json versione 2 (K-047): solo certi giorni della settimana, oltre al calendario
    std::vector<Ref> serves;       // versione 2: le corse a cui serve (nella stessa versione del turno): c'e' solo se ne gira almeno una
    // Versione 3 (K-049): l'attivita' c'e' solo nei giorni di tutte quelle corse di linea, e in nessuno di quelle altre (giorni_corse.hpp: di chi e' il giorno, anche se e' annullata).
    std::vector<Ref> only_with, not_with;
    std::string note;
};

struct ShiftItem {
    bool is_trip = true;
    ShiftTrip trip;
    ShiftActivity activity;
    Source src;
};

// Un periodo in cui vale una versione (K-047): senza dal = dall'inizio, senza al = senza fine, senza giorni = tutti.
struct ShiftPeriod {
    std::optional<Day> from, to;
    std::optional<Weekdays> days;
    Source src;
    bool covers(Day d) const { return (!from || d >= *from) && (!to || d <= *to) && (!days || days->has(weekday_of(d))); }
};
// Quello che il turno e' in certi giorni. Un giorno e' di una versione sola. Un turno di turni.json versione 1 ha una versione sola, senza periodi.
struct ShiftVersion {
    int number = 1;                  // mai riusato nel turno; la riconosce anche nella cassaforte
    std::optional<int> born_from;    // la versione da cui ha preso i giorni: togliendo questa tornano a lei
    std::vector<ShiftPeriod> when;   // vuoto = sempre
    Ref calendar;
    ShiftVehicleMode vehicle_mode = ShiftVehicleMode::None;
    std::optional<Ref> vehicle;   // solo con il mezzo preciso
    Source vehicle_src;           // dove e' scritto il mezzo del turno
    Ref start_place, end_place;
    std::vector<ShiftItem> items;
    std::vector<Ref> competences;   // competenze richieste (dato particolare)
    std::string note;
    std::optional<LineMark> mark;   // vuoto = scritta a mano nel file
    std::vector<LineEdit> edits;
    Source src;

    // I suoi periodi, senza guardare il calendario ne' la chiusura del turno.
    bool covers(Day d) const {
        return when.empty() || std::any_of(when.begin(), when.end(), [d](const ShiftPeriod& p) { return p.covers(d); });
    }
};
struct ShiftClosing {   // il turno finisce: il primo giorno senza; le versioni restano come sono
    Day from = 0;
    std::optional<LineMark> mark;
};
struct Shift {
    Code code;          // lo stesso per tutta la vita: rotazioni, servizi fissi, assegnazioni e preferenze puntano a lui
    std::string name;   // nome dato dall'azienda (es. "Primo")
    Ref company;
    ShiftRole role = ShiftRole::Driver;
    std::optional<ShiftClosing> closing;
    std::optional<LineMark> mark;
    std::vector<LineEdit> edits;
    std::vector<ShiftVersion> versions;
    Source src;

    bool closed_on(Day d) const { return closing && d >= closing->from; }
    const ShiftVersion* version(int number) const {
        for (const ShiftVersion& v : versions)
            if (v.number == number) return &v;
        return nullptr;
    }
};
struct RemovedShift {   // tolto perche' scritto per errore: un turno intero (versions vuoto) o delle versioni
    Code code;
    std::vector<int> versions;
    LineMark mark;
};

enum class RotationUnit { Day, Month };   // passi di un giorno o di un mese di calendario

struct RotationStep {
    bool rest = false;            // "riposo"
    std::vector<Ref> shifts;      // turni del passo
    Source src;
};

struct RotationRow {
    Ref person;
    std::vector<RotationStep> steps;
    Source src;
};

struct Rotation {
    Code code;
    std::string name;
    RotationUnit unit = RotationUnit::Day;
    int length = 1;                 // passi del ciclo
    Day start = 0;                  // giorno del primo passo
    std::optional<Day> from, to;    // validita' (senza dal: dalla partenza; senza al: fino alla fine del pacchetto)
    std::vector<RotationRow> rows;
    std::string note;
    Source src;

    // Passo del ciclo (da 0 a length - 1) nel giorno d: il ciclo si conta dalla partenza anche prima e dopo.
    int step_index(Day d) const {
        long long k = 0;
        if (unit == RotationUnit::Day) {
            k = static_cast<long long>(d) - start;
        } else {
            int y1 = 0, m1 = 0, d1 = 0, y2 = 0, m2 = 0, d2 = 0;
            ymd_from_day(start, y1, m1, d1);
            ymd_from_day(d, y2, m2, d2);
            k = (static_cast<long long>(y2) * 12 + m2) - (static_cast<long long>(y1) * 12 + m1);
        }
        const long long n = length > 0 ? length : 1;
        return static_cast<int>(((k % n) + n) % n);
    }
    bool valid_on(Day d, Day package_end) const { return d >= from.value_or(start) && d <= to.value_or(package_end); }
};

// Servizio fisso: un turno sempre alla stessa persona, nei giorni del suo calendario.
struct FixedAssignment {
    Code code;
    Ref shift;
    Ref person;
    Ref calendar;
    std::string note;   // dato personale
    Source src;
};

// Assegnazione del singolo giorno: la persona, il mezzo o tutti e due.
struct DayAssignment {
    Day date = 0;
    Ref shift;
    std::optional<Ref> person, vehicle;
    std::string note;   // dato personale
    Source src;
};

enum class BlockStrength { VehicleFixed, AllFixed };   // mezzo fisso, tutto fisso

// Blocco: vincolo per il calcolo futuro (le corse restano a quel mezzo).
struct Block {
    Code code;
    Ref vehicle;
    std::vector<Ref> trips;
    std::optional<Day> from, to;
    BlockStrength strength = BlockStrength::VehicleFixed;
    std::string note;
    Source src;

    bool valid_on(Day d) const { return (!from || d >= *from) && (!to || d <= *to); }
};

// --- Pacchetto dati ------------------------------------------------------------------------

struct Company {
    Code code;
    std::string name;
    Source src;
};

// --- Elenchi e impostazioni di un'azienda ---------------------------------------------------------------------
// L'organizzazione la sceglie l'azienda: i tipi di attivita', di assenza, di fermo dei mezzi e le competenze sono
// elenchi nei dati, con i nomi dell'azienda. Nel codice c'e' solo cio' che serve a un controllo.

enum class ShelterNearHome { Preferred, Allowed, Never };     // ricovero dei mezzi vicino a casa dell'autista
enum class DriverVehiclePairing { None, Preferred, Fixed };   // abbinamento autista-mezzo

struct ActivityType {
    Code code;
    std::string name;
    bool uses_vehicle = true;   // l'attivita' impegna il mezzo del turno (es. pulizia si', spostamento a piedi no)
    std::optional<TimeCategory> time;   // categoria di tempo (aziende.json versione 2); senza: presunta, con un avviso
    std::string note;
    Source src;
    bool adapts = false;        // versione 9 (K-049): attaccata a una corsa, si accorcia o si allunga con lei (es. l'attesa in fermata)
};

struct ListEntry {
    Code code;
    std::string name;
    std::string note;
    Source src;
};

// --- Modo delle corse: OUT o tachigrafo (K-011 aggiunta 1, supervisore 28/10) ---------------------------------------------
// L'azienda sceglie, per tipo di servizio, per servizio o per corsa, se una corsa si fa "out" (con le regole nazionali, dove
// la legge lo permette) oppure "tachigrafo" (seguendo le regole del regime che la legge esclude, es. il Reg. 561/2006, anche
// dove la legge non lo chiede). Il programma non impone un modo: la legge resta sopra e il programma dice cosa si rischia.
enum class TripModeKind { Out, Tachograph };
// Corsa con servizi di tipi (o servizi) con scelte diverse: decide l'azienda; di base la scelta piu' prudente (tachigrafo).
enum class MixedModes { MostPrudent, Out, Tachograph };

// Chi ha scritto una forzatura o una dichiarazione, quando e perche'. Il motivo (scritto a mano) e chi sono dati personali.
struct ModeJustification {
    std::string reason;
    std::string who;
    Day when = 0;
    std::optional<Day> until;   // forzatura: vale fino a questo giorno (incluso), facoltativo
    Source src;
};

struct ModeEntry {
    TripModeKind mode = TripModeKind::Out;
    std::optional<ServiceKind> kind;   // per tipo di servizio
    std::optional<Ref> service;        // per servizio
    std::optional<Ref> trip;           // per corsa
    std::optional<ChoiceStrength> strength;   // tachigrafo: preferenza (avviso) o limite (errore su un turno ricorrente)
    // Solo con "out" su un servizio o una corsa: forzatura (dove la legge, con i dati scritti, vuole il regime) oppure
    // dichiarazione (dove l'esclusione e' da confermare: da li' esclusa con certezza).
    std::optional<ModeJustification> forcing, declaration;
    std::string note;
    Source src;
};

struct TripModes {
    Ref regime;                          // il regime che il tachigrafo segue (es. R-561); vale anche per chi lo segue (come_regime)
    std::vector<ModeEntry> by_kind, by_service, by_trip;
    MixedModes mixed = MixedModes::MostPrudent;
    ChoiceStrength strength = ChoiceStrength::Preference;   // forza di base del tachigrafo
    std::string note;
    Source src;
};

// Il bordo della ditta sulla finestra oraria di un centro (K-032, aziende.json versione 5): solo piu' stretto della regola del regolamento.
// Con la finestra: i minuti dopo l'apertura (andata) e prima della chiusura (ritorno); con l'orario fisso: l'anticipo (all'andata l'arrivo
// almeno tanti minuti prima dell'appuntamento; al ritorno il mezzo sul posto almeno tanti minuti prima della fine: si controlla con il legame
// ai giri, K-034).
struct CompanyCenterWindow {
    Ref school;
    std::optional<int> outbound_min, return_min;
    std::optional<int> lead_min;
    Source src;
};

struct CompanySettings {
    Ref company;
    std::optional<Ref> norms;   // norme del paese che valgono per l'azienda
    ShelterNearHome shelter = ShelterNearHome::Allowed;
    DriverVehiclePairing pairing = DriverVehiclePairing::None;
    std::vector<ActivityType> activities;
    std::vector<ListEntry> absence_types, stop_types, competences;
    // Versione 2 (K-011): orari di lavoro.
    std::optional<UnwrittenStops> unwritten;   // obbligatorio nella versione 2; senza (versione 1): presunto, con un avviso
    std::vector<WorkChoice> choices;           // scelte dell'azienda sugli orari
    std::optional<ReturnKey> return_key;       // chiave della pausa fuori dal posto (rientro)
    std::vector<SpecialNeed> special_needs;
    std::optional<int> days_margin;            // avviso quando mancano tante giornate al limite (giornate_massime)
    std::optional<TripModes> trip_modes;       // OUT o tachigrafo (K-011 aggiunta 1)
    std::vector<std::string> health_words;     // versione 4 (K-018): parole sulla salute dell'azienda, in piu' delle norme
    std::vector<CompanyCenterWindow> center_windows;   // versione 5 (K-032): il bordo della ditta sulle finestre dei centri
    std::optional<int> same_place_m;                   // versione 7 (K-047): sotto questi metri, in linea d'aria, per il mezzo e' lo stesso posto (K-CTR-256)
    CancelledChoices cancelled;                        // versione 8 (K-048): le corse annullate
    std::optional<int> min_before_departure;           // versione 9 (K-049): i minuti minimi prima della partenza; senza, nessun controllo sui minuti
    std::optional<int> sign_days;                      // versione 9 (K-049): per quanti giorni kzero giornata segna un orario o un percorso nuovo (0: mai)
    std::optional<int> max_transfer_wait_min;          // versione 6 (K-041): l'attesa massima della ditta al trasbordo della catena
    std::string note;
    Source src;

    template <class T>
    static const T* find_in(const std::vector<T>& v, const Code& c) {
        for (const auto& e : v)
            if (e.code == c) return &e;
        return nullptr;
    }
};

enum class Level { NumbersOnly, Full };                      // "solo numeri", "completo"

// Un falso allarme (K-018, manifesto versione 3): un avviso sui testi comuni spento per un testo preciso, con il motivo. Vale
// solo per quel controllo, quel file, quel campo, quell'elemento e quel testo (uguale carattere per carattere).
struct FalseAlarm {
    std::string check;     // codice del controllo, es. "K-CTR-137" (il catalogo dell'API)
    std::string file;      // es. "servizi.json"
    std::string field;     // il campo come nella tabella dei testi comuni, es. "servizi[].nome"
    std::string element;   // codice dell'elemento piu' vicino con un codice; vuoto se non c'e'
    std::string text;
    std::string reason;    // testo comune
    Day when = 0;
    Source src;
};
enum class Origin { Manual, Computed, Imported, Scenario };  // rilevato a mano, calcolato, importato, scenario

// Manifesto del pacchetto: chi, quando, da dove viene, che livello di dati contiene.
struct Manifest {
    Code code;
    std::string name;
    bool invented = false;   // dati inventati (esempi, prove)
    std::vector<Company> companies;
    DateRange period;
    Origin origin = Origin::Manual;
    std::string derived_from;   // codice del pacchetto da cui deriva
    std::string origin_note;
    Level level = Level::NumbersOnly;
    std::string timezone;   // nome IANA, es. "Europe/Rome": gli orari sono orari locali di questo fuso
    std::string currency;   // codice ISO 4217, es. "EUR": i costi sono in questa valuta
    int transfer_margin_min = 0;   // margine dei trasbordi: la corsa che riceve arriva prima di questo
    // Manifesto versione 2 (K-010). Il porta a porta lascia capire un dato sulla salute (scelta di chi scrive i dati).
    bool door_to_door_sensitive = false;
    // La cassaforte dei dati personali: codice (32 cifre esadecimali) e generazione dei dati; vuoto = nessuna cassaforte.
    std::string vault_id;
    int vault_generation = 0;
    bool has_vault() const { return !vault_id.empty(); }
    // Manifesto versione 3 (K-018): i falsi allarmi sui testi comuni, scritti da chi prepara i dati (li usa il controllo dei
    // testi liberi dell'API, src/api/testi_liberi.hpp).
    std::vector<FalseAlarm> false_alarms;
    Source src;
};

// --- Elenco utenti del committente (K-019) -------------------------------------------------------------------------
// Il committente manda l'elenco degli utenti trasportati in un suo file (oggi Excel), una riga per utente. Come e' fatto quel
// file sta in un profilo di lettura (profili_elenchi.json), un dato: titoli delle colonne, parole dello stato, sigle e
// separatori. Il programma conosce solo le forme (es. orari "per tratta" o "per giorno"), mai le parole di un committente.

// Una tratta del file (es. "AM" = andata mattina) e il verso che ha in K-Zero.
struct ProfileLeg {
    std::string code;
    Direction direction = Direction::Outbound;
    std::string name;
};
struct ProfileDay {
    std::string code;   // es. "LU"
    Weekday day = Weekday::Monday;
};
// Un periodo delle voci per giorno (es. "o", "f1", "rm") e la tratta che vuol dire.
struct ProfilePeriod {
    std::string code;
    std::string leg;
    std::string name;
};
struct ProfileCompany {
    std::string text;   // la ditta come la scrive il file
    Ref company;        // l'azienda del pacchetto
};
enum class TimesForm { ByLeg, ByDay };   // per_tratta, per_giorno (docs/formato-dati.md, profili_elenchi.json)
struct ProfileTimes {
    std::string column;
    TimesForm form = TimesForm::ByLeg;
    std::string item_sep, time_sep;
    std::string leg_sep, days_sep;                                        // per_tratta
    std::string day_start, date_open, date_close, date_sep, day_month_sep;   // per_giorno
    Source src;
};
struct ReadingProfile {
    Code code;
    std::string name;
    Ref client;
    std::string sheet;          // vuoto = il primo foglio
    int start_month = 9;        // mese d'inizio dell'anno scolastico
    std::string ext_system, ext_school_type, ext_stop_type;
    struct Columns {
        std::string name, school, status, routes, stop, town, hamlet, street, number, class_number, section;
    } columns;
    std::vector<std::string> active_words, suspended_words;
    std::string note_sep;
    std::vector<ProfileLeg> legs;
    std::vector<ProfileDay> days;
    std::vector<ProfilePeriod> periods;
    std::string company_sep;
    std::vector<ProfileTimes> times;
    std::vector<ProfileCompany> companies;
    Source src;

    const ProfileLeg* leg(const std::string& code) const {
        for (const ProfileLeg& l : legs)
            if (l.code == code) return &l;
        return nullptr;
    }
};

// Casa di un utente dell'elenco (dati personali), come nel file: comune, frazione, via, civico.
struct ListUserHome {
    std::string town, hamlet, street, number;
    bool operator==(const ListUserHome& o) const {
        return town == o.town && hamlet == o.hamlet && street == o.street && number == o.number;
    }
    bool operator!=(const ListUserHome& o) const { return !(*this == o); }
};
// La ditta che fa una tratta per l'utente: un'azienda del pacchetto, oppure un'altra ditta con il nome com'e'.
struct ListUserLeg {
    std::string leg;
    std::optional<Ref> company;
    std::string other_company;
    Source src;
};
struct ListUserTime {
    std::string leg;
    Weekday day = Weekday::Monday;
    Minutes time = 0;
    std::string period;   // la sigla del periodo, se la voce ne ha una
    DateRange dates;      // date intere (senza date nel file: tutto l'anno scolastico)
    Source src;
    std::string column;   // K-020: la colonna del profilo da cui viene (profili[].orari[].colonna); vuota nei dati della versione 1
};
// Sblocco scritto dall'utente di K-Zero (kzero sblocco): per una tratta, con il riferimento e la data scritta da lui. Dal K-027 anche
// per giorni della settimana e per periodo (senza giorni ne' periodo: sempre, come gli sblocchi di prima) e a voce (chi l'ha detto).
struct ListUserUnlock {
    std::string leg;
    std::string reference;
    Day date = 0;
    Source src;
    bool all_days = true;            // K-027: senza giorni = tutti i giorni della settimana
    Weekdays days;                   // K-027: con all_days falso, i giorni
    std::optional<Day> from, to;     // K-027: periodo (manca = da sempre, senza fine)
    bool by_voice = false;           // K-027: detto a voce dal committente
    std::string who;                 // K-027: a voce, chi l'ha detto (dato personale; vuoto a chi non puo' leggerlo)

    ListUserUnlock() = default;
    // Uno sblocco "sempre" (come prima del K-027).
    ListUserUnlock(std::string l, std::string r, Day d, Source s) : leg(std::move(l)), reference(std::move(r)), date(d), src(std::move(s)) {}

    // Vale in quel giorno (giorno della settimana e periodo)?
    bool covers(Day d) const { return (all_days || days.has(weekday_of(d))) && (!from || d >= *from) && (!to || d <= *to); }
};

enum class StopMatch { ExternalCode, Name };

// --- Modifiche a mano dell'elenco (K-020) ---------------------------------------------------------------------------------
// Le novita' che il committente manda per mail, una alla volta: l'utente di K-Zero le scrive a mano (kzero cambia-in-elenco e gli
// altri comandi), con un riferimento (es. la mail) e una data scritta da lui. Il programma non sa se il file del committente che
// arriva dopo e' piu' vecchio o piu' nuovo delle mail: si ricorda il valore di prima (l'ultimo venuto dal file, o quello scritto
// all'aggiunta di un utente aggiunto a mano) e alla lettura vince l'informazione piu' nuova; quando non si puo' sapere, resta la
// modifica a mano e un avviso lo dice (docs/formato-dati.md, "Modifiche a mano").
// (ManualMark sta sopra i turni.)
enum class ListField { Name, Home, School, Class, Section, Status, Stop, Routes, Times, OutOfList };
struct ListUser;
// Un campo cambiato a mano e non ancora confermato dal file. "before" tiene il valore di prima, solo in quel campo (gli altri
// campi di before non contano); per gli orari, solo gli orari della colonna.
struct ManualField {
    ListField field = ListField::Name;
    std::string column;   // per gli orari: la colonna del profilo
    ManualMark mark;      // l'ultima modifica a mano del campo
    std::shared_ptr<ListUser> before;
    Source src;
};
// --- Punti degli utenti dell'elenco (K-027) ------------------------------------------------------------------------------------
// Per ogni utente dell'elenco e ogni tratta della nostra azienda, la storia dei punti: su quale scheda (per ID, mai per Nr) e a quale
// passaggio sale (andata) o scende (ritorno), da quando, chi l'ha deciso. Il passaggio e' il luogo e la volta (una scheda puo' passare
// due volte dallo stesso luogo in giri diversi), con la versione su cui la persona ha confermato: in un'altra versione e' lo stesso
// passaggio solo se il luogo c'e' lo stesso numero di volte, mai riagganciato (D2 dell'arbitro). Una voce nuova dal giorno D chiude
// quella di prima al giorno D-1: i giorni prima non cambiano mai. K-Zero propone, una persona conferma: mai un punto senza conferma.
struct PointRule {
    bool all_days = true;   // senza giorni = sempre
    Weekdays days;
    std::string card_id;    // l'ID della scheda del committente (schede[].id)
    Ref place;              // il luogo del passaggio
    int occurrence = 1;     // la volta (da 1)
    int version = 1;        // la versione della scheda su cui si e' confermato
    Source src;

    bool covers(Weekday w) const { return all_days || days.has(w); }
};
enum class PointOrigin { Proposal, Manual };                   // proposta confermata, scritta a mano
enum class PointSource { None, IndicatedStop, StreetTable };   // da dove veniva il luogo della proposta
struct PointEntry {
    Day from = 0;
    ManualMark mark;                       // riferimento e data scritta dall'utente di K-Zero
    PointOrigin origin = PointOrigin::Manual;
    PointSource source = PointSource::None;
    std::string consent;                   // doppia tratta (regole con luoghi diversi): il consenso del committente
    std::vector<PointRule> rules;          // vuoto = da quel giorno nessun punto
    std::optional<ManualMark> replaced;    // sostituita da una voce nuova con un dal uguale o prima: non conta piu'
    Source src;
};
struct UserPoints {
    std::string leg;                       // la sigla della tratta del profilo
    std::vector<PointEntry> history;       // nell'ordine dei dal (le sostituite comprese)
    Source src;
};
// "Non frequenta": un periodo in cui un utente iscritto e attivo al momento non usa il mezzo, senza toglierlo dall'elenco. Il motivo e'
// una scelta fissa (D8 dell'arbitro: per pianificare basta sapere che non frequenta); la nota e' facoltativa e personale. Chi non c'e' piu'
// e non tornera' (es. trasferito) non e' un periodo: si toglie dall'elenco (kzero togli-da-elenco, K-020).
enum class NotAttendingReason { Family, OtherVehicle, Absent, Other };   // famiglia, altro_mezzo, assente, altro
struct NotAttending {
    Day from = 0;
    std::optional<Day> to;                 // manca = senza fine
    std::vector<std::string> legs;         // vuoto = tutte le tratte della nostra azienda
    NotAttendingReason reason = NotAttendingReason::Other;
    std::string note;                      // personale; vuota a chi non puo' leggerla (o non scritta)
    ManualMark mark;                       // riferimento (chi l'ha detto) e data scritta dall'utente di K-Zero
    Source src;

    bool covers(Day d, const std::string& leg) const {
        if (d < from || (to && d > *to)) return false;
        if (legs.empty()) return true;
        for (const std::string& l : legs)
            if (l == leg) return true;
        return false;
    }
};

struct ListUser {
    Code code;
    std::string name;                       // personale; vuoto se l'utente non puo' leggerlo
    std::optional<ListUserHome> home;       // personale
    Ref school;
    std::optional<int> class_number;        // personale (K-019, D1)
    std::string section;                    // personale
    bool active = true;                     // attivo o sospeso
    std::string status_note;                // personale
    std::optional<Ref> stop;                // fermata riconosciuta
    StopMatch stop_match = StopMatch::ExternalCode;
    std::string stop_text;                  // fermata non riconosciuta, il testo (personale)
    std::vector<ListUserLeg> legs;
    std::vector<ListUserTime> times;
    std::vector<ListUserUnlock> unlocks;
    bool out_of_list = false;               // non piu' nell'elenco del committente: resta per uno sblocco, mai nel piano
    // K-020: modifiche a mano.
    std::optional<ManualMark> added;        // aggiunto a mano, non ancora portato da un file
    std::optional<ManualMark> removed;      // tolto a mano: mai nel piano; se ne va alla prima lettura completa senza di lui
    std::vector<ManualField> manual;        // campi cambiati a mano, non ancora confermati dal file
    // K-027: i punti (per tratta) e i periodi in cui non frequenta. Una lettura dell'elenco non li cambia mai.
    std::vector<UserPoints> points;
    std::vector<NotAttending> not_attending;
    Source src;

    const UserPoints* points_of(const std::string& leg) const {
        for (const UserPoints& p : points)
            if (p.leg == leg) return &p;
        return nullptr;
    }

    // Nel piano: ne' fuori elenco ne' tolto a mano.
    bool in_plan() const { return !out_of_list && !removed; }
    const ManualField* manual_field(ListField f, const std::string& column = std::string()) const {
        for (const ManualField& m : manual)
            if (m.field == f && m.column == column) return &m;
        return nullptr;
    }
};
// L'elenco di un committente, com'era all'ultima lettura.
struct ClientList {
    Ref client;
    Ref profile;
    int first_year = 0;          // anno scolastico first_year-(first_year+1)
    bool has_last_reading = false;
    std::string last_fingerprint;
    bool last_complete = false;
    std::vector<ListUser> users;
    Source src;
};

// --- Schede dei servizi del committente (K-021) ----------------------------------------------------------------------------
// Il committente manda una scheda per ogni giro (un servizio, un verso, un periodo). Chi le riceve le copia in un modello Excel di
// K-Zero; come e' fatto il modello sta in un profilo (profili_schede.json), un dato: nomi dei fogli, titoli, parole, separatori. Il
// programma conosce solo le forme (es. cadenze a giorni segnati o a date elencate), mai le parole di un committente. Le schede lette
// stanno nel registro (schede_servizi.json) con le loro versioni; ognuna fa un servizio, un gruppo, una corsa e un calendario.

enum class CadenceForm { MarkedDays, ListedDates };   // giorni_segnati, date_elencate
struct CardProfileCadence {
    std::string word;
    CadenceForm form = CadenceForm::MarkedDays;
};
struct CardProfileService {   // un testo di verso e momento (es. "Andata Mattino") e il verso in K-Zero
    std::string text;
    Direction direction = Direction::Outbound;
};
struct CardProfileDay {
    std::string column;   // titolo della colonna del giorno (es. "Lu")
    Weekday day = Weekday::Monday;
};
// K-024: il tipo che il profilo, o una sua regola, da' ai servizi fatti dalle schede: tipo del servizio e del gruppo, con le
// descrizioni per "altro". Dati particolari (dal profilo alla versione 3): non noti a chi non puo' leggerli (K-017).
struct CardKind {
    ServiceKind kind = ServiceKind::School;
    std::string kind_description;
    GroupType group = GroupType::Students;
    std::string group_description;
    bool operator==(const CardKind& o) const {
        return kind == o.kind && kind_description == o.kind_description && group == o.group && group_description == o.group_description;
    }
    bool operator!=(const CardKind& o) const { return !(*this == o); }
};
// K-024: le colonne del foglio Schede che una regola del tipo puo' guardare (solo testi: verso e momento, scuole, calendario,
// cadenza; risposta D3 dell'arbitro).
enum class CardRuleColumn { Service, Schools, Calendar, Cadence };   // servizio, scuole, calendario, cadenza
// K-024: una regola del tipo del profilo: se il valore della colonna (o, per le scuole, una delle scuole) e' uno dei valori, la
// scheda ha il tipo della regola. Colonna e valori sono parole del committente (dati comuni); il tipo e' un dato particolare.
struct CardTypeRule {
    Code code;
    CardRuleColumn column = CardRuleColumn::Calendar;
    std::vector<std::string> values;
    std::optional<CardKind> kind;   // non noto a chi non puo' leggere i dati particolari
    Source src;
};
struct CardProfile {
    Code code;
    std::string name;
    Ref client;
    std::string sheet_cards, sheet_stops, sheet_dates;
    std::string ext_system, ext_card, ext_nr, ext_service, ext_school, ext_stop, ext_calendar;
    struct CardColumns {
        std::string nr, id, service, schools, from, to, pupils, individual, equipped, total_days, total_loaded_km, total_empty_km,
            calendar, cadence, new_or_change;
        std::string disabled;   // K-024 (versione 3), facoltativo: il numero dei disabili a bordo (vuoto = il modello non lo ha)
        std::string vehicle;    // K-026 (versione 4), facoltativo: il mezzo della scheda, la targa (vuoto = il modello non lo ha)
    } card_cols;
    struct StopColumns {
        std::string nr, time, point, home, boarding, alighting, loaded_km, empty_km, escort;
    } stop_cols;
    struct DateColumns {
        std::string nr, date;
    } date_cols;
    // K-023 (versione 2 del profilo): il foglio delle interruzioni, facoltativo (vuoto = il modello non lo ha) e i suoi titoli.
    std::string sheet_breaks;
    struct BreakColumns {
        std::string nr, from, to;
    } break_cols;
    std::vector<CardProfileDay> days;
    std::vector<std::string> mark_words;
    std::vector<CardProfileService> services;
    std::string schools_sep, nr_sep, date_sep, time_sep;
    std::vector<CardProfileCadence> cadences;
    std::string escort_word;
    std::vector<std::string> escort_boards, escort_alights;
    std::vector<std::string> new_words, change_words;
    // Il tipo dei servizi fatti dalle schede quando nessuna regola scatta. Dato particolare dalla versione 3 (K-024): non noto a chi non
    // puo' leggerlo; nelle versioni 1 e 2 e' un dato comune (avviso K-CTR-178).
    std::optional<CardKind> kind = CardKind{};
    std::vector<CardTypeRule> type_rules;   // K-024 (versione 3): le regole del tipo, nell'ordine del profilo
    TimeFreedom freedom = TimeFreedom::Free;
    std::optional<int> agree_threshold_min;
    Source src;
};

enum class CardStopMatch { School, ExternalCode, Name, Home };   // scuola, codice esterno, nome, casa (codice del luogo privato)
struct CardStop {
    Minutes time = 0;
    Code place;
    CardStopMatch match = CardStopMatch::ExternalCode;
    int boarding = 0, alighting = 0;              // come sulla scheda: l'accompagnatore compreso
    std::optional<double> loaded_km, empty_km;    // scritti su questa riga: dal passaggio prima che ha dei km (mai 0 se vuoti)
    AssistantMove escort = AssistantMove::None;   // l'accompagnatore sale o scende qui
    int row = 0;                                  // riga del foglio delle fermate (0 se la scheda viene dal registro)
    Source src;
};
// K-026: una lettura che ha completato il mezzo della copia dell'ultima versione di una scheda uguale (D1 dell'arbitro): la copia non
// aveva il testo, o lo aveva senza un mezzo riconosciuto (o con un mezzo che non c'e' piu'), e il file ora lo da'. Mai un testo diverso
// (quello e' una versione nuova).
struct CardVehicleAddition {
    Day date = 0;                        // la presa in carico (--data) della lettura
    std::string reference;               // il --riferimento della lettura
    bool text = false;                   // ha aggiunto il testo scritto (la copia non lo aveva)
    bool code = false;                   // ha aggiunto il codice del mezzo riconosciuto
    std::optional<Code> previous_code;   // il codice che c'era, di un mezzo che non era piu' nel pacchetto
};
// K-026: il mezzo della scheda, come lo scrive il committente (la targa). Dato comune. Non e' il mezzo del turno: corse e turni non lo
// usano.
struct CardVehicle {
    std::string written;                       // la cella come sul file (spazi esterni tolti)
    std::optional<Code> code;                  // il mezzo riconosciuto dalla targa (vuoto = non riconosciuto)
    std::vector<CardVehicleAddition> additions;
};
// Una scheda come e' stata letta (la copia nel registro).
struct Card {
    std::string nr;
    std::string service_text;   // verso e momento, come sul file
    Direction direction = Direction::Outbound;
    std::vector<Code> schools;
    Day from = 0, to = 0;       // attivazione, disattivazione
    Weekdays days;
    int pupils = 0;             // Totali alunni (l'accompagnatore compreso)
    std::optional<bool> individual, equipped;   // dati particolari: non noti a chi non puo' leggerli
    int total_days = 0;
    double total_loaded_km = 0, total_empty_km = 0;
    std::string calendar_word;
    Code base_calendar;
    std::string cadence_word;
    CadenceForm cadence_form = CadenceForm::MarkedDays;
    bool is_change = false;     // "Modifica" (altrimenti "Scheda nuova")
    std::vector<CardStop> stops;
    std::vector<Day> dates;     // con la cadenza a date elencate
    std::vector<DateRange> breaks;   // K-023: interruzioni (dal, al compresi) in ordine, senza sovrapposizioni, dentro il periodo
    // K-024: il numero dei disabili a bordo, se la scheda lo scrive (dato particolare; vuoto = non scritto, o non noto a chi non puo'
    // leggerlo: mai 0).
    std::optional<int> disabled;
    // K-024: il tipo scelto per la scheda (dato particolare): dal profilo o da una sua regola. Vuoto = non noto (versioni scritte prima
    // del K-024, o chi non puo' leggerlo).
    struct ChosenKind {
        CardKind kind;
        bool from_rule = false;
        Code rule;   // con from_rule: il codice della regola
    };
    std::optional<ChosenKind> chosen;
    // K-026: il mezzo della scheda (vuoto = non scritto: cella vuota, profilo senza la colonna, versione di prima del K-026).
    std::optional<CardVehicle> vehicle;
};
enum class ChoiceMode { Activation, TakenInCharge, Date };   // attivazione, presa in carico, un'altra data
enum class ChoiceFrom { None, File, Card };                   // nessuna scelta serviva, --validita, --validita-scheda

// --- Schede della ditta (K-029) --------------------------------------------------------------------------------------------
// La ditta scrive a mano le sue schede (schede_ditta.json), da zero o copiando una scheda: stessa forma delle schede del committente.
// Ogni versione ha la sua storia degli stati, scelti sempre a mano (data, riferimento, utente): bozza, mandata, accettata, respinta,
// ritirata. Conta nei conti solo una versione accettata, dal giorno da cui vale. Nessuno stato cambia da solo.
enum class CompanyCardState { Draft, Sent, Accepted, Rejected, Withdrawn };   // bozza, mandata, accettata, respinta, ritirata
struct CompanyCardStateEntry {
    CompanyCardState state = CompanyCardState::Draft;
    ManualMark mark;                   // la data scritta dall'utente di K-Zero e il riferimento
    Code user;                         // l'utente di K-Zero che l'ha scritto (dato comune)
    std::string how;                   // come (mandata, accettata, respinta): testo comune
    std::string to_whom;               // a chi (mandata): dato personale, vuoto a chi non puo' leggerlo (o non scritto)
    std::optional<Day> valid_from;     // accettata: da quando vale
    Source src;
};
// Una modifica a mano di una versione in bozza: quali cose sono cambiate (mai i valori: "dati_particolari" per il tipo e le caselle).
struct CompanyCardEdit {
    ManualMark mark;
    Code user;
    std::vector<std::string> what;
    Source src;
};
struct CompanyVersion {
    std::vector<CompanyCardStateEntry> states;   // in ordine; la prima e' sempre la bozza (quando la versione e' nata)
    std::vector<CompanyCardEdit> edits;
    int from_version = 0;              // aperta come copia di questa versione della stessa scheda (0 = la prima versione)
    std::optional<int> replaced_by;    // accettata, poi tolta dai conti da una versione accettata dopo con un dal uguale o prima
    TimeFreedom freedom = TimeFreedom::Free;   // la liberta' oraria del servizio (dato comune)
    std::optional<int> agree_threshold_min;
    CompanyCardState state() const { return states.empty() ? CompanyCardState::Draft : states.back().state; }
    const CompanyCardStateEntry* entry(CompanyCardState s) const {
        for (const CompanyCardStateEntry& e : states)
            if (e.state == s) return &e;
        return nullptr;
    }
};
struct CardVersion {
    int number = 1;
    DateRange valid;                     // dove vale in K-Zero
    std::optional<Day> previous_end;     // la fine che aveva la versione di prima, se questa l'ha accorciata
    std::vector<int> removed;            // versioni tolte da questa (cominciavano dalla sua data in poi)
    Day taken = 0;                       // presa in carico
    std::string reference;
    ChoiceMode mode = ChoiceMode::Activation;
    ChoiceFrom from = ChoiceFrom::None;
    Code service, group, trip, calendar;
    Card card;
    // K-029: solo per le versioni delle schede della ditta. Il periodo "valid" e' quello in cui conta (dal giorno da cui vale alla fine,
    // accorciata da una versione accettata dopo); per una versione non accettata, o tolta, e' vuoto (from > to): non conta mai.
    std::optional<CompanyVersion> company;
    Source src;
};
// K-029: da dove viene una scheda della ditta copiata (un fatto, non un legame).
struct CompanyCardCopy {
    bool from_client = true;   // da una scheda del committente (o da un'altra scheda della ditta)
    Code card;                 // il codice della scheda copiata
    std::string id;            // il suo ID (per una scheda del committente)
    int version = 1;
    ManualMark mark;
    Code user;
};
// K-029: il legame "questa scheda della ditta prende il posto di quella scheda del committente", scritto a mano. Senza dal: da quando la
// scheda della ditta conta (scritto prima dell'accettazione); con dal e al: scritto su una scheda gia' accettata, o tolto da un giorno.
// known: l'ultima versione della scheda del committente conosciuta all'ultima scelta esplicita (accettazione, legame, quale vale): una
// versione nuova letta dopo e' "da decidere" (K-CTR-201).
struct CompanyCardLink {
    std::string card_id;       // l'ID della scheda del committente
    std::optional<Day> from, to;
    int known = 0;
    ManualMark mark;
    Code user;
    Source src;
    bool covers(Day d) const { return (!from || d >= *from) && (!to || d <= *to); }
};
// K-029: la scelta tra due schede legate negli stessi giorni (kzero quale-vale): dal giorno from vale la ditta (company) o il committente.
struct CompanyCardWhich {
    std::string card_id;       // l'ID della scheda del committente
    Day from = 0;
    bool company = true;
    int known = 0;             // l'ultima versione della scheda del committente conosciuta alla scelta
    ManualMark mark;
    Code user;
    Source src;
};
enum class CardOrigin { Client, Company };   // del committente (schede_servizi.json), della ditta (schede_ditta.json, K-029)
struct ServiceCard {
    Code code;
    std::string id;   // l'ID della scheda del committente; per una scheda della ditta il suo codice (K-029)
    Ref client, profile, contract;   // per una scheda della ditta: il committente del contratto, nessun profilo
    std::vector<CardVersion> versions;
    // K-029: le schede della ditta.
    CardOrigin origin = CardOrigin::Client;
    std::string name;                         // nome facoltativo (comune)
    std::optional<CompanyCardCopy> copied;
    std::vector<CompanyCardLink> links;
    std::vector<CompanyCardWhich> which;
    Source src;
    bool company() const { return origin == CardOrigin::Company; }
};
// Versioni tolte con kzero togli-scheda (scritte per errore): restano scritte con il riferimento e la data; i loro numeri non si
// danno piu'.
struct RemovedCardVersions {
    Code card;
    std::string id;
    std::vector<int> versions;
    std::string reference;
    Day date = 0;
    Source src;
};

// --- Schede persona (K-031) ------------------------------------------------------------------------------------------------
// La domanda di trasporto di una persona (di solito con disabilita'): una scheda per verso (andata o ritorno), con il periodo, i giorni,
// l'ora di riferimento del committente per giorno, la partenza e l'arrivo (la casa, un luogo, o un testo non riconosciuto), le ditte del
// file. Si legge da un file del committente con un profilo (profili_schede_persona.json) o si scrive a mano; sta in schede_persona.json con
// le sue versioni (come le schede dei giri: i giorni prima della data scelta non cambiano mai). Le scelte della ditta (orario confermato o
// cambiato, chi fa il viaggio) stanno fuori dalle versioni, con le loro date: una lettura nuova non le cancella mai. Nessun elemento del
// piano: il legame con i giri e il calcolo sono di dopo (K-032). La persona e' un'entita' sua (PT-000001): mai unita a un'altra per nome
// senza la conferma di una persona. Le Note del file non si leggono mai.

// Profilo di lettura (dati comuni, tranne il tipo).
struct PersonProfileDay {
    std::string title;          // il titolo del giorno nella prima riga dei titoli (es. "Lunedi'")
    Weekday day = Weekday::Monday;
};
struct PersonProfileAddress {   // i titoli delle colonne dell'indirizzo di un lato (vuoti = il profilo non le legge)
    std::string street, street2, town, valley;
};
struct PersonProfileCompany {   // un testo della colonna delle ditte e l'azienda del pacchetto che vuol dire
    std::string text;
    Code company;
};
enum class EscortBy { Client, Family, Center, Company, Other };   // committente, famiglia, centro, azienda, altro
enum class PersonYearForm { TwoYears, OneYear };                  // due_anni (es. 20262027), un_anno (es. 2026)
enum class TripWho { Ours, Other, Undecided };                    // nostra, altra, da_decidere
struct PersonProfile {
    Code code;
    std::string name;
    Ref client;
    std::string sheet;
    int title_rows = 1;          // 1 o 2
    // Codici esterni (come le schede dei giri): il sistema, il tipo delle scuole e dei centri, il tipo dei luoghi pubblici (vuoti = non si
    // cercano per codice, solo per nome).
    std::string ext_system, ext_school, ext_place;
    struct Columns {
        std::string number, year, from, to, person, departure, arrival;
        std::string equipped, escort, renew, companies;   // facoltative (vuote = il file non le ha)
    } cols;
    PersonProfileAddress departure_address, arrival_address;
    std::vector<PersonProfileDay> days;
    std::string time_arrival, time_departure;   // i titoli sotto (o accanto a) ogni giorno
    std::string time_sep = ":";
    std::optional<Day> fake_date;               // la data finta delle ore scritte come data e ora (D12)
    std::string date_sep = "/";
    PersonYearForm year_form = PersonYearForm::TwoYears;
    std::string year_sep;
    std::vector<std::string> true_words, false_words, home_words;
    std::optional<EscortBy> escort_by;          // chi mette l'accompagnatore della colonna (particolare con l'accompagnatore)
    std::string companies_sep = ";";
    TripWho without_companies = TripWho::Undecided;   // nessuna ditta scritta: nostra o da_decidere (obbligatorio nel profilo)
    std::vector<PersonProfileCompany> companies;
    std::optional<CardKind> kind;               // il tipo delle schede (particolare): non noto a chi non puo' leggerlo
    Source src;
};

// L'indirizzo di un lato come nel file (dato personale).
struct PersonAddress {
    std::string street, street2, town, valley;
    bool empty() const { return street.empty() && street2.empty() && town.empty() && valley.empty(); }
    bool operator==(const PersonAddress& o) const {
        return street == o.street && street2 == o.street2 && town == o.town && valley == o.valley;
    }
    bool operator!=(const PersonAddress& o) const { return !(*this == o); }
};
enum class PersonSideKind { Home, Place, Text };                  // casa, luogo, testo (non riconosciuto)
enum class PersonPlaceMatch { School, ExternalCode, Name, Code };   // scuola o centro, codice esterno, nome, codice scritto a mano
struct PersonSide {
    PersonSideKind kind = PersonSideKind::Home;
    Code place;                                  // Place
    PersonPlaceMatch match = PersonPlaceMatch::Code;
    std::string text;                            // Text: la cella come nel file (personale)
    std::optional<PersonAddress> address;        // Home e Text: l'indirizzo del lato (personale)
    bool operator==(const PersonSide& o) const {
        return kind == o.kind && place == o.place && text == o.text && address == o.address;
    }
    bool operator!=(const PersonSide& o) const { return !(*this == o); }
};
struct PersonDayTimes {
    Weekday day = Weekday::Monday;
    std::optional<Minutes> arrival, departure;   // le ore scritte dal committente (almeno quella di riferimento)
    bool operator==(const PersonDayTimes& o) const { return day == o.day && arrival == o.arrival && departure == o.departure; }
};
struct PersonCompany {
    std::string text;                 // come nel file (o scritto a mano)
    std::optional<Code> company;      // l'azienda del pacchetto (tabella del profilo), se c'e'
    bool operator==(const PersonCompany& o) const { return text == o.text && company == o.company; }
};
// Chi fa i viaggi secondo il file (o la scheda scritta a mano): la regola del profilo al momento della lettura, scritta nella versione.
struct PersonWho {
    TripWho who = TripWho::Undecided;
    Code company;          // Other: l'azienda del pacchetto (vuoto se non riconosciuta)
    std::string other;     // Other senza azienda: il nome com'e'
    bool operator==(const PersonWho& o) const { return who == o.who && company == o.company && other == o.other; }
    bool operator!=(const PersonWho& o) const { return !(*this == o); }
};
struct PersonCardContent {
    DateRange period;                     // Dal e Al del committente
    std::optional<bool> renew;            // si rinnova ogni anno (vuoto = non scritto)
    Direction direction = Direction::Outbound;
    PersonSide departure, arrival;
    std::vector<PersonDayTimes> days;     // in ordine di giorno, solo i giorni con un'ora
    std::vector<PersonCompany> companies;
    PersonWho who;
    // Dati particolari: vuoti a chi non puo' leggerli (o non scritti).
    std::optional<bool> equipped, escort;
    std::optional<EscortBy> escort_by;
    std::optional<CardKind> kind;
    bool kind_known = true;               // falso: il tipo c'e' ma l'utente non puo' leggerlo (K-017)

    // L'ora di riferimento di un giorno: l'arrivo per l'andata, la partenza per il ritorno.
    std::optional<Minutes> reference(Weekday w) const {
        for (const PersonDayTimes& t : days)
            if (t.day == w) return direction == Direction::Outbound ? t.arrival : t.departure;
        return std::nullopt;
    }
    bool has_day(Weekday w) const {
        for (const PersonDayTimes& t : days)
            if (t.day == w) return true;
        return false;
    }
};
enum class PersonVersionOrigin { File, Manual };   // file, a_mano
struct PersonCardVersion {
    int number = 1;
    DateRange valid;                     // dove vale in K-Zero
    std::optional<Day> previous_end;     // la fine che aveva la versione di prima, se questa l'ha accorciata
    std::vector<int> removed;            // versioni tolte da questa (cominciavano dalla sua data in poi)
    Day taken = 0;                       // presa in carico o data della modifica a mano (--data)
    std::string reference;
    Code user;
    PersonVersionOrigin origin = PersonVersionOrigin::File;
    ChoiceMode mode = ChoiceMode::Activation;
    ChoiceFrom from = ChoiceFrom::None;
    PersonCardContent content;
    Source src;
};
enum class PersonTimeState { Provisional, Confirmed, Changed };   // provvisorio, confermato, cambiato
// Una scelta della ditta sull'orario di un giorno della settimana, dal giorno from (chiude quella di prima al giorno prima).
struct PersonTimeChoice {
    Weekday day = Weekday::Monday;
    Day from = 0;
    PersonTimeState state = PersonTimeState::Confirmed;
    std::optional<Minutes> time;          // cambiato: l'orario della ditta
    std::optional<Minutes> client_time;   // l'orario di riferimento del committente quando si e' scelto
    ManualMark mark;
    Code user;
    Source src;
};
// Una scelta a mano su chi fa il viaggio di un giorno della settimana, dal giorno from.
struct PersonWhoChoice {
    Weekday day = Weekday::Monday;
    Day from = 0;
    PersonWho who;
    std::vector<std::string> client_companies;   // le ditte del committente (i testi) quando si e' scelto
    ManualMark mark;
    Code user;
    Source src;
};
// K-037: il visto sull'ora. Una persona ha guardato la differenza tra l'ora della scheda servizio del legame e l'orario della ditta, per un
// giorno della settimana dal giorno from, e va bene cosi': spegne soltanto K-CTR-245, finche' i valori restano gli stessi (finisce al primo
// cambio: legami_persona.hpp). Chiave: giorno e dal. Tutto comune tranne il motivo (particolare).
struct PersonTimeSeen {
    Weekday day = Weekday::Monday;
    Day from = 0;
    std::string card_id;                 // la scheda servizio come la scrive il legame (l'ID del committente o il codice di una scheda della ditta)
    Code place;                          // il passaggio da cui viene l'ora (all'andata dove la persona scende, al ritorno dove sale): il luogo
    int occurrence = 1;                  // ... e la volta (da 1; 0 solo in un file scritto a mano: K-CTR-214 variante 16)
    Minutes card_time = 0;               // l'ora della scheda
    Minutes company_time = 0;            // l'orario della ditta
    std::optional<std::string> reason;   // il motivo (particolare): manca a chi non puo' leggerlo
    bool reason_known = true;            // falso: l'utente non puo' leggere il motivo (non si sa se c'e'); vero: manca davvero se non c'e'
    ManualMark mark;
    Code user;
    Source src;
};
struct PersonCard {
    Code code;                    // SP-000001
    Ref client, contract, profile;   // profile vuoto: scheda scritta a mano
    std::string number;           // il Numero del committente (vuoto: scritta a mano senza)
    int year = 0;                 // il primo anno (0: non scritto)
    Code person;                  // PT-000001
    std::vector<PersonCardVersion> versions;
    std::vector<PersonTimeChoice> times;    // in ordine
    std::vector<PersonWhoChoice> who;       // in ordine
    std::vector<PersonTimeSeen> times_seen;   // K-037: i visti sull'ora, in ordine
    Source src;
};
// La persona: solo il nome (personale; tra i legati: la scheda stessa dice la disabilita', D3).
struct TransportedPerson {
    Code code;                     // PT-000001
    std::string name;              // "Cognome, Nome" come nel file; vuoto a chi non puo' leggerlo
    std::optional<Code> merged_into;   // unita a un'altra persona (stessa persona confermata): il codice non torna mai
    ManualMark mark;               // quando e' nata
    Code user;
    bool from_file = true;
    Source src;
};
// "Stessa persona" (le schede di person passano a other) o "persone diverse" (l'avviso non torna per quella coppia).
struct PersonDecision {
    Code person, other;
    bool same = true;
    ManualMark mark;
    Code user;
    Source src;
};
enum class SuspensionTarget { Card, Person, Place };          // scheda, persona, luogo
enum class SuspensionReason { Closure, Absence, Other };      // chiusura, assenza, altro
struct PersonSuspension {
    SuspensionTarget target = SuspensionTarget::Card;
    Code code;
    DateRange range;
    SuspensionReason reason = SuspensionReason::Other;
    ManualMark mark;
    Code user;
    Source src;
};
// L'eccezione alla consegna di base (a un responsabile): scendere senza un responsabile in un luogo, con il documento, chi l'ha
// autorizzata e il periodo. Dato particolare ("autorizzata da" personale: tra i legati). known falso: c'e' ma l'utente non puo' leggerla.
// K-033: un accorciamento (--fino-al) di un punto o di un'eccezione alla consegna: la fine di prima, chi e quando. Si accorcia soltanto.
struct Shortening {
    Day previous_to = 0;
    ManualMark mark;
    Code user;
};
struct DeliveryException {
    bool known = true;
    Code person;
    Direction direction = Direction::Return;
    bool home = false;             // a casa (altrimenti il luogo)
    Code place;
    std::string document;
    std::string authorized_by;     // personale; vuoto a chi non puo' leggerlo
    DateRange range;
    std::optional<Weekdays> days;  // K-033 (versione 3): i giorni della settimana in cui vale (nessuno = tutti)
    Code point;                    // K-033: il punto fuori casa scritto insieme (kzero punto-persona, consegna: nessuno)
    std::vector<Shortening> shortened;   // K-033: gli accorciamenti, in ordine
    ManualMark mark;
    Code user;
    Source src;
};
// La deroga alla finestra oraria del centro (K-032): per una scheda, alcuni giorni della settimana, dal-al, la finestra ammessa (dalle-alle,
// mai oltre il bordo duro). Dato particolare ("autorizzata da" personale: tra i legati). known falso: c'e' ma l'utente non puo' leggerla.
struct PersonDerogation {
    bool known = true;
    Code card;
    Weekdays days;
    DateRange range;
    Minutes from_time = 0, to_time = 0;   // dalle, alle
    std::string reason;                    // il motivo (particolare)
    std::string authorized_by;             // personale; vuoto a chi non puo' leggerlo
    ManualMark mark;
    Code user;
    Source src;
};
// --- Casa e punto della persona (K-033, schede_persona.json versione 3) ----------------------------------------------------------
// La casa di una persona e' un luogo privato porta a porta di luoghi.json (lo stesso tipo delle case delle schede dei giri), con una storia
// come i punti del K-027: una voce dal giorno D chiude quella di prima al giorno D-1, le voci con un dal uguale o dopo diventano sostituite,
// i giorni prima di D non cambiano mai. Solo codici (dati comuni); l'indirizzo sta nel luogo, legato. Con le persone unite ogni persona ha la
// sua storia: case diverse nello stesso giorno sono "da decidere" (mai una scelta); una voce scritta sulla persona che resta con "anche per"
// chiude anche le voci delle persone unite a lei (finche' sono unite).
struct PersonHome {
    Code person;
    Day from = 0;
    std::optional<Code> home;              // nessun valore: "nessuna" (da quel giorno nessuna casa)
    std::vector<Code> also_for;            // anche per le persone unite a questa quando si e' scritta la voce
    std::optional<ManualMark> replaced;    // sostituita da una voce nuova con un dal uguale o prima: non conta piu'
    ManualMark mark;
    Code user;
    Source src;
};
// Il punto fuori casa: dove la persona sale (andata) o scende (ritorno) invece che a casa, in alcuni giorni della settimana (nessuno = tutti),
// solo dal-al. Codici comuni; il documento della famiglia (e chi l'ha autorizzato) particolare: document_known falso a chi non puo' leggerlo.
struct PersonPoint {
    Code code;                     // PU-000001
    Code person;
    Direction direction = Direction::Outbound;
    std::optional<Weekdays> days;  // nessuno = tutti i giorni
    DateRange range;
    Code place;
    bool document_known = true;    // falso: il documento c'e' (o "nessuno") ma l'utente non puo' leggerlo
    bool has_document = false;
    std::string document;          // il testo (particolare)
    std::string authorized_by;     // personale tra i legati; vuoto a chi non puo' leggerlo
    std::vector<Shortening> shortened;   // gli accorciamenti, in ordine
    ManualMark mark;
    Code user;
    Source src;
};
// Una correzione dell'indirizzo di una casa (kzero indirizzo-casa): solo i nomi dei campi cambiati, mai i valori.
struct AddressWritten {
    Code home;
    std::vector<std::string> fields;
    ManualMark mark;
    Code user;
    Source src;
};
// "Visto, va bene" sull'indirizzo della scheda diverso da quello della casa (K-CTR-232), per una versione di una scheda e una casa.
struct AddressSeen {
    Code card;
    int version = 1;
    Code home;
    ManualMark mark;
    Code user;
    Source src;
};
struct RemovedPersonCardVersions {
    Code card;
    std::vector<int> versions;
    std::string reference;
    Day date = 0;
    Source src;
};

// --- Il legame persona -> scheda servizio (K-034, schede_persona.json versione 4) -------------------------------------------------
// Per ogni scheda persona (SP), la storia dei legami con la scheda su cui la persona viaggia: la scheda del committente (il suo ID, mai il
// Nr) o una scheda della ditta (il suo codice SD), il passaggio dove sale e quello dove scende (luogo e volta) e la versione su cui una
// persona ha confermato. Come i punti del K-027: una voce dal giorno D chiude quella di prima al giorno D-1, le voci da D in poi restano
// scritte, sostituite, i giorni prima di D non cambiano mai; in un'altra versione e' lo stesso passaggio solo se il luogo c'e' lo stesso
// numero di volte, mai riagganciato. Tutto comune (solo codici, giorni, date, riferimenti). K-Zero propone, una persona conferma.
struct LinkPassage {
    Code place;
    int occurrence = 1;      // la volta (da 1; 0 solo in un file scritto a mano: K-CTR-214 variante 15)
};
// K-038 (schede_persona.json versione 6): il completamento di una regola "da completare" (la scheda A finisce, o comincia, a un punto di
// trasbordo autorizzato). La catena A -> B: la scheda B (stesse regole della A: registro, stesso committente e stessa azienda, versione
// confermata, passaggi con luogo e volta) sale al trasbordo dove A finisce e scende al luogo della scheda persona (andata), o sale al luogo
// della scheda persona e scende al trasbordo dove A comincia (ritorno). Oppure un'altra ditta consegna (o riceve) la persona al trasbordo,
// all'ora di A. Mai tutte e due (K-CTR-214 variante 15). Tutto comune (solo codici).
struct LinkPartB {
    std::string card_id;            // come PersonLinkRule::card_id
    int version = 1;                // la versione della scheda B su cui si e' confermato
    LinkPassage board, alight;      // sale, scende
};
struct LinkOtherCompany {
    std::optional<Code> company;    // l'azienda (aziende.json), se si sa; mai quella del contratto della scheda persona
};
struct PersonLinkRule {
    std::optional<Weekdays> days;   // i giorni della settimana (nessuno = tutti i giorni della scheda persona)
    std::string card_id;            // l'ID della scheda del committente o il codice della scheda della ditta (schede[].id)
    int version = 1;                // la versione della scheda su cui si e' confermato
    LinkPassage board, alight;      // sale, scende
    std::optional<LinkPartB> part_b;                // K-038: la catena con la scheda B
    std::optional<LinkOtherCompany> other_company;  // K-038: un'altra ditta al trasbordo
    Source src;
    bool completed() const { return part_b.has_value() || other_company.has_value(); }
};
enum class LinkOrigin { Proposal, Manual };   // proposta confermata, scritta a mano
// Il segno di una voce sostituita, tolta o accorciata: data e riferimento (in un file scritto a mano possono mancare: K-CTR-214 variante 15).
struct LinkMark {
    std::optional<Day> date;
    std::string reference;
    Code user;   // tolta e accorciata (vuoto per la sostituita)
};
struct LinkShortening {
    std::optional<Day> previous_to;   // la fine di prima (nessuna: la voce non aveva fine)
    LinkMark mark;
};
struct PersonLinkEntry {
    Day from = 0;
    std::optional<Day> to;                  // --fino-al: l'ultimo giorno (nessuno: fino alla voce dopo)
    LinkOrigin origin = LinkOrigin::Manual;
    ManualMark mark;                        // riferimento e data scritta dall'utente di K-Zero
    Code user;
    std::vector<PersonLinkRule> rules;      // vuoto = da quel giorno nessun legame
    std::optional<LinkMark> replaced;       // sostituita da una voce nuova con un dal uguale o prima: non conta piu'
    std::optional<LinkMark> removed;        // tolta (scritta per errore, --togli): non conta piu'; non si ripristina
    std::vector<LinkShortening> shortened;  // gli accorciamenti (--fino-al), in ordine
    Source src;
    bool counts() const { return !replaced && !removed; }
};
struct PersonLinks {
    Code card;                              // la scheda persona (SP-000001)
    std::vector<PersonLinkEntry> history;   // nell'ordine dei dal (le sostituite e le tolte comprese)
    Source src;
};

// --- Stradario di un'azienda (K-027) -------------------------------------------------------------------------------------------
// Per ogni via (comune, frazione, numeri civici) il punto di raccolta degli utenti che abitano li': per tutti, per un grado di scuola o
// per una scuola. Una delle fonti della proposta dei punti. Dati comuni.
enum class StreetSide { All, Even, Odd };   // tutti, pari, dispari
struct StreetRow {
    std::string town, hamlet, street;
    std::optional<int> number_from, number_to;   // i civici (insieme); mancano = tutta la via
    StreetSide side = StreetSide::All;
    std::optional<Ref> school;
    std::optional<Grade> grade;
    Ref point;
    Source src;
};
struct StreetTable {
    Ref company;
    std::vector<StreetRow> rows;
    Source src;
};

// --- Giri delle schede: limiti dei posti e scelte dell'azienda (K-028) ---------------------------------------------------------
// Decisioni dell'azienda sui giri delle schede del committente (giri.json, tutto comune). Il programma le registra e le controlla, non
// ne prende mai una da solo; la scheda e il registro delle schede non cambiano mai.
// Il giro di una scheda: l'ID della scheda, il numero del giro (da 1) nella versione su cui la persona l'ha scritto, e quanti giri aveva
// quella versione. In un'altra versione e' lo stesso giro solo se ha lo stesso numero di giri: altrimenti un avviso, mai riagganciato
// (come il passaggio dei punti del K-027).
struct GiroRef {
    std::string card_id;
    int giro = 1;
    int version = 1;
    int giri = 1;
    Source src;
};
// Il limite dei posti dell'azienda: per un mezzo (il valore di partenza), per un servizio del committente (il numero prima della barra
// del Nr: tutte le sue schede, anche quelle del periodo dopo) o per un giro. Vince il piu' preciso, giorno per giorno: giro, servizio,
// mezzo. L'accompagnatore e chi viene da altre schede sono dentro il limite.
enum class SeatLimitLevel { Vehicle, Service, Giro };
struct SeatLimit {
    SeatLimitLevel level = SeatLimitLevel::Vehicle;
    Ref vehicle;                  // Vehicle
    Ref client;                   // Service: il committente
    std::string service_number;   // Service: il numero del servizio
    GiroRef giro;                 // Giro
    int seats = 0;
    Day from = 0;
    std::optional<Day> to;        // manca = senza fine
    ManualMark mark;              // riferimento e data scritti dall'utente di K-Zero
    std::string note;
    Source src;
    bool covers(Day d) const { return d >= from && (!to || d <= *to); }
};
// La scelta per un giro oltre il limite (o oltre i posti del mezzo): una delle tre strade. Mai una scelta automatica.
enum class GiroWay { SecondGiro, BiggerVehicle, AllBoard };   // secondo giro, mezzo piu' grande, per ora salgono tutti
struct GiroChoice {
    GiroRef giro;
    GiroWay way = GiroWay::SecondGiro;
    std::optional<Ref> vehicle;   // con il mezzo piu' grande, se l'azienda lo sa gia' (D12)
    Day from = 0;
    std::optional<Day> to;
    ManualMark mark;
    Code user;                    // l'utente di K-Zero che l'ha scritta (D4: il codice, dato comune)
    Source src;
    bool covers(Day d) const { return d >= from && (!to || d <= *to); }
};

// --- Linee (K-045) ---------------------------------------------------------------------------------------------------------
// Il registro delle linee (linee.json, docs/formato-dati.md). Due cose distinte: la LINEA AFFIDATA (quello che il committente affida e
// paga, dentro un contratto e forse un lotto) e la CORSA DI LINEA (il viaggio del mezzo, con le sue versioni nel tempo). Una versione dice
// quali linee fa, ognuna con il suo pezzo: linee e pezzi stanno nella versione, non sulla corsa. Tutto comune.
// (LineMark e LineEdit stanno sopra i turni.)
// Un passaggio di una versione: il luogo e, se la corsa ci passa piu' volte, la volta (0 = non scritta).
struct LinePoint {
    Code place;
    int occurrence = 0;
};
struct LinePart {            // una linea che la versione fa; senza da e a = tutta la corsa
    Ref line;
    std::optional<LinePoint> from, to;
    Source src;
};
// La versione che questa ha accorciato (kzero cambia-corsa-linea): togliendo questa, quella riprende la sua fine.
struct LineShortened {
    int version = 0;
    Day previous_end = 0;                  // la fine che aveva
    Day end = 0;                           // la fine messa dal comando
    std::optional<Day> before_line_end;    // se la sua fine era gia' tagliata dalla fine di una linea: la fine ancora prima
};
// Quello che la corsa fa, in una versione o in una sua deviazione.
struct LineTripBody {
    std::vector<LinePart> lines;
    std::vector<LineStop> stops;
    std::optional<double> total_loaded_km, total_empty_km;   // vuoti = non scritti
    std::vector<Connection> connections;
    std::string display_text, note;
    Code trip, calendar;                   // gli elementi
    Source src;
    bool does(const Code& line) const {
        for (const LinePart& p : lines)
            if (p.line.code == line) return true;
        return false;
    }
};
struct LineTripVersion : LineTripBody {
    int number = 1;
    DateRange valid;
    LineMark mark;
    std::vector<LineEdit> edits;
    std::optional<LineShortened> shortens;
    std::optional<Day> before_line_end;    // accorciata dalla fine di una linea: la fine che aveva (la "traccia" della fine tagliata)
    Code base;                             // il calendario di base
    Weekdays days;
};
// I cambi temporanei di una corsa (K-046). Una deviazione e' di UNA versione, che non si taglia e non cambia codice: per un po' la corsa fa un altro
// percorso o altri orari. Le linee e il calendario di base sono sempre quelli della versione.
struct LineDeviation : LineTripBody {
    int number = 1;                        // dentro la corsa, mai riusato
    int version = 1;
    Day from = 0;
    std::optional<Day> to;                 // vuoto = aperta: fino alla fine della versione
    std::optional<Weekdays> days;          // vuoti = quelli della versione
    std::string reason;
    LineMark mark;
    std::vector<LineEdit> edits;
};
enum class LineStopBy { Client, Company, External };   // chi ha deciso un'interruzione: il committente, l'azienda, una causa esterna
struct LineInterruption {                  // la corsa non si fa: vale per tutte le versioni e le deviazioni, anche scritte dopo
    Day from = 0;                          // la riconosce: due della stessa corsa non si sovrappongono
    std::optional<Day> to;                 // vuoto = aperta
    LineStopBy by = LineStopBy::Client;
    std::string reason;
    LineMark mark;
    std::vector<LineEdit> edits;
    // Versione 3 (K-048).
    std::optional<LineConfirmation> confirmation;   // vuota: nessuno ha scritto chi l'ha confermata, e l'autista si presenta
    CancelledChoices choices;                       // le scelte solo per questa
    std::optional<ManualMark> to_reorganize;        // la corsa si deve fare, ma rimetterla in questi giorni darebbe un errore
    Source src;
    bool covers(Day d) const { return from <= d && (!to || d <= *to); }
};
struct LineExtraDay {                      // un giorno in cui la corsa si fa anche se non sarebbe uno dei suoi
    Day date = 0;
    std::string reason;
    LineMark mark;
    Source src;
};
struct LineTrip {
    Code code;                             // CL-000001
    std::string name;
    std::vector<ExternalCode> external;
    LineMark mark;
    std::vector<LineEdit> edits;
    std::vector<LineTripVersion> versions;
    std::vector<LineDeviation> deviations;         // K-046, dalla versione 2 di linee.json
    std::vector<LineInterruption> interruptions;
    std::vector<LineExtraDay> extra_days;
    Source src;
};
enum class LineEndBy { Client, Company };  // la fine decisa dal committente o dall'azienda
struct LineEnd {
    Day from = 0;                          // il primo giorno in cui la linea non si fa piu'
    LineEndBy by = LineEndBy::Client;
    LineMark mark;
};
struct ServiceLine {
    Code code;                             // LN-000001
    std::string name;
    Ref contract;
    std::optional<Ref> lot;
    std::vector<ExternalCode> external;
    LineMark mark;
    std::vector<LineEdit> edits;
    std::optional<LineEnd> end;
    Code service, group, calendar;         // gli elementi: vuoti se nessuna versione di corsa la fa
    Source src;
};
struct LineLot {
    Code code;
    std::string name;
    Ref contract;
    std::string note;
    LineMark mark;
    std::vector<LineEdit> edits;
    Source src;
};
struct RemovedLine {                       // tolto perche' scritto per errore: una linea, un lotto, o qualcosa di una corsa
    Code code;
    std::vector<int> versions;
    LineMark mark;
    std::vector<int> deviations = {};      // K-046: i loro numeri non si danno piu'
    std::vector<Day> interruptions = {};   // il primo giorno di ognuna
    std::vector<Day> extra_days = {};
};
struct LineRegister {
    bool present = false;                  // linee.json c'e'
    int last_line = 0, last_trip = 0;
    std::vector<LineLot> lots;
    std::vector<ServiceLine> lines;
    std::vector<LineTrip> trips;
    std::vector<RemovedLine> removed;
    const ServiceLine* line(const Code& c) const {
        for (const ServiceLine& x : lines)
            if (x.code == c) return &x;
        return nullptr;
    }
    const LineTrip* trip(const Code& c) const {
        for (const LineTrip& x : trips)
            if (x.code == c) return &x;
        return nullptr;
    }
    const LineLot* lot(const Code& c) const {
        for (const LineLot& x : lots)
            if (x.code == c) return &x;
        return nullptr;
    }
};

// Un preavviso (K-048, preavvisi.json): delle corse che potrebbero non farsi. Non cambia niente: chi le fa si presenta comunque. Resta la scelta com'e' stata fatta (uno solo dei
// quattro modi), e ogni giorno si guarda quali corse comprende: vale anche per quelle scritte dopo.
struct TripNotice {
    int number = 0;                        // mai riusato
    std::vector<Ref> trips;                // codici CL, codici di schede (servizio o della ditta), corse che non sono ne' di linea ne' da una scheda
    std::vector<Ref> lines;
    std::optional<Ref> lot, company;
    DateRange valid;
    std::string reason;
    LineMark mark;
    std::vector<LineEdit> edits;
    Source src;
};
struct RemovedNotice {
    int number = 0;
    LineMark mark;
};
struct NoticeRegister {
    bool present = false;                  // preavvisi.json c'e'
    int last = 0;
    std::vector<TripNotice> notices;
    std::vector<RemovedNotice> removed;
};

// Tutti i dati di un pacchetto. I luoghi privati (case) stanno insieme ai pubblici, segnati da is_private.
struct Package {
    Manifest manifest;
    // K-048: falso se chi legge non puo' aprire i dati personali (cassaforte): assenze e orari delle persone mancano, e non vuol dire che non ci sono.
    bool personal_known = true;
    std::vector<CompanySettings> company_settings;
    std::vector<Norms> norms;
    std::vector<Place> places;
    std::vector<RoadSegment> segments;
    std::vector<Regulation> regulations;
    std::vector<HolidayCalendar> holidays;
    std::vector<Calendar> calendars;
    std::vector<School> schools;
    std::vector<Client> clients;
    std::vector<Contract> contracts;
    std::vector<ServiceLot> lots;
    std::vector<Service> services;
    std::vector<Trip> trips;
    std::vector<Vehicle> vehicles;
    std::vector<Depot> depots;
    std::optional<DwellTimes> dwell;
    std::vector<Person> persons;
    std::vector<Absence> absences;
    std::vector<VehicleStop> stops;
    std::vector<Shift> shifts;
    std::vector<RemovedShift> removed_shifts;   // turni.json versione 2 (K-047): quello che i comandi hanno tolto
    std::vector<Code> seen_shifts;              // i codici dei turni visti dai comandi: non si danno piu', nemmeno se tolti a mano dal file
    std::vector<Rotation> rotations;
    std::vector<FixedAssignment> fixed;
    std::vector<DayAssignment> day_assignments;
    std::vector<Block> blocks;
    // K-019: profili di lettura ed elenchi utenti dei committenti.
    std::vector<ReadingProfile> reading_profiles;
    std::vector<ClientList> client_lists;
    int list_last_number = 0;    // ultimo numero dei codici degli utenti dell'elenco dato dal programma
    // K-021: profili delle schede dei servizi e registro delle schede lette.
    std::vector<CardProfile> card_profiles;
    std::vector<ServiceCard> service_cards;   // dal K-029 anche le schede della ditta (origin Company), dopo quelle del committente
    std::vector<RemovedCardVersions> removed_cards;
    // K-029: schede_ditta.json (il numero dell'ultimo codice dato, le versioni tolte per errore).
    bool has_company_cards = false;
    int company_cards_last_number = 0;
    std::vector<RemovedCardVersions> removed_company_cards;
    // K-027: gli stradari delle aziende.
    std::vector<StreetTable> street_tables;
    // K-028: le decisioni dell'azienda sui giri delle schede (giri.json).
    std::vector<SeatLimit> seat_limits;
    std::vector<GiroChoice> giro_choices;
    // K-031: le schede persona (profili_schede_persona.json, schede_persona.json).
    std::vector<PersonProfile> person_profiles;
    bool has_person_cards = false;
    int persons_last_number = 0, person_cards_last_number = 0;
    std::vector<TransportedPerson> transported;
    std::vector<PersonDecision> person_decisions;
    std::vector<PersonCard> person_cards;
    std::vector<PersonSuspension> person_suspensions;
    std::vector<DeliveryException> deliveries;
    std::vector<PersonDerogation> person_derogations;   // K-032
    // K-033 (schede_persona.json versione 3): la casa e il punto della persona.
    int points_last_number = 0;
    std::vector<PersonHome> person_homes;     // nell'ordine del file (le sostituite comprese)
    std::vector<PersonPoint> person_points;
    std::vector<AddressWritten> addresses_written;
    std::vector<AddressSeen> addresses_seen;
    std::vector<RemovedPersonCardVersions> removed_person_cards;
    // K-034 (schede_persona.json versione 4): i legami delle schede persona con le schede servizio.
    std::vector<PersonLinks> person_links;
    // K-040 (schede_persona.json versione 7): i luoghi ricordati delle schede utente (solo codici, nell'ordine del file; schede_persona.hpp,
    // RememberedPlaces).
    std::vector<Code> remembered_places;
    // K-045: il registro delle linee (linee.json).
    NoticeRegister notices;   // K-048
    LineRegister line_register;
};

// --- Regole del mestiere sulle corse --------------------------------------------------------

// Categoria della corsa ricavata da chi trasporta e dove lo porta:
// - piu' servizi sulla stessa corsa, anche se uno e' NCC    -> Promiscuo
// - un solo servizio NCC                                   -> NCC: i gruppi non cambiano la categoria (una gita
//                                                             scolastica porta studenti ma e' NCC; K-012)
// - gruppi di tipi diversi (studenti, disabili, utenti
//   di linea, altro; gli adulti autorizzati non contano)    -> Promiscuo
// - studenti verso un centro (non una scuola)              -> Promiscuo
// - solo utenti di linea / disabili / studenti / altro     -> Linea / Handicap / Scolastico / Altro
// I gruppi sono quelli che salgono o scendono nei passaggi; se la corsa non ne nomina nessuno valgono
// i gruppi del suo servizio (anche anonimi, anche con conteggi non noti), e senza gruppi il tipo dichiarato
// dal committente. Se la corsa non elenca i servizi (un errore nei dati, K-CTR-034) i servizi sono quelli dei suoi gruppi,
// solo per riconoscere l'NCC: i gruppi di un solo servizio NCC = NCC; di piu' servizi, uno NCC = Promiscuo; altrimenti i
// tipi dei gruppi, come sempre. Nessun valore se la corsa non ha ne' servizi ne' gruppi.
// K-017: la categoria nasce dai tipi dei servizi e dei gruppi (dati particolari). Se uno dei tipi che servono non e' noto (chi
// non puo' leggerlo), la categoria non e' nota: mai ricavata da un tipo inventato. Piu' servizi fanno sempre il promiscuo.
using TripCategory = MaybeKnown<std::optional<ServiceType>>;
template <class FindService, class FindGroup, class FindSchool, class FindGroupService>
TripCategory derive_service(const Trip& t, FindService find_service, FindGroup find_group, FindSchool find_school,
                            FindGroupService find_group_service) {
    const auto is = [](ServiceType x) { return TripCategory(std::optional<ServiceType>(x)); };
    std::set<Code> services;
    for (const auto& s : t.services) services.insert(s.code);
    if (services.size() > 1) return is(ServiceType::Mixed);

    std::set<Code> group_codes;
    for (const auto& p : t.passages) {
        for (const auto& c : p.persons) group_codes.insert(c.group.code);
        for (const auto& h : p.transfers) group_codes.insert(h.group.code);
    }
    const Service* service = services.empty() ? nullptr : find_service(*services.begin());
    if (service && !service->kind.known()) return TripCategory::unknown();
    if (service && service->kind.value() == ServiceKind::Ncc) return is(ServiceType::Ncc);
    if (services.empty()) {
        std::set<Code> of_groups;
        bool ncc = false;
        for (const auto& g : group_codes)
            if (const Service* s = find_group_service(g)) {
                if (!s->kind.known()) return TripCategory::unknown();
                of_groups.insert(s->code);
                ncc = ncc || s->kind.value() == ServiceKind::Ncc;
            }
        if (ncc) return is(of_groups.size() > 1 ? ServiceType::Mixed : ServiceType::Ncc);
    }
    std::vector<const PassengerGroup*> groups;
    for (const auto& g : group_codes)
        if (const PassengerGroup* pg = find_group(g)) groups.push_back(pg);
    if (groups.empty() && service)
        for (const auto& g : service->groups) groups.push_back(&g);

    bool students = false, disabled = false, line = false, other = false, students_to_center = false;
    for (const PassengerGroup* g : groups) {
        if (!g->type.known()) return TripCategory::unknown();
        switch (g->type.value()) {
            case GroupType::Students: {
                students = true;
                const School* s = g->school ? find_school(g->school->code) : nullptr;
                if (s && s->kind == InstituteKind::Center) students_to_center = true;
                break;
            }
            case GroupType::Disabled: disabled = true; break;
            case GroupType::LineUsers: line = true; break;
            case GroupType::Other: other = true; break;
            case GroupType::AuthorizedAdults: break;   // viaggiano con l'autorizzazione del servizio
        }
    }
    const int kinds = int(students) + int(disabled) + int(line) + int(other);
    if (kinds > 1 || students_to_center) return is(ServiceType::Mixed);
    if (disabled) return is(ServiceType::Disability);
    if (students) return is(ServiceType::School);
    if (line) return is(ServiceType::Line);
    if (other) return is(ServiceType::Other);
    if (!service) return TripCategory(std::optional<ServiceType>());
    switch (service->kind.value()) {
        case ServiceKind::Line: return is(ServiceType::Line);
        case ServiceKind::School: return is(ServiceType::School);
        case ServiceKind::Disability: return is(ServiceType::Disability);
        case ServiceKind::Ncc: return is(ServiceType::Ncc);
        case ServiceKind::Other: return is(ServiceType::Other);
    }
    return TripCategory(std::optional<ServiceType>());
}

// Chi viaggia insieme su una corsa: serve alle regole dei regolamenti.
struct OnBoard {
    std::vector<Grade> grades;
    std::vector<GroupType> group_types;
    std::vector<Need> needs;
    std::vector<ServiceKind> service_kinds;
    std::vector<CenterType> center_types;
    bool assistant_requested = false;   // un gruppo o un passeggero chiede l'assistente
};

// Vale la condizione di un regolamento per chi e' a bordo di un mezzo con quei posti per i passeggeri?
inline bool condition_holds(const PassengerCondition& c, const OnBoard& b, int passenger_seats) {
    const auto any = [](const auto& wanted, const auto& present) {
        if (wanted.empty()) return true;
        for (const auto& w : wanted)
            if (std::find(present.begin(), present.end(), w) != present.end()) return true;
        return false;
    };
    return any(c.grades, b.grades) && any(c.group_types, b.group_types) && any(c.needs, b.needs) &&
           any(c.service_kinds, b.service_kinds) && any(c.center_types, b.center_types) &&
           (!c.seats_over || passenger_seats > *c.seats_over);
}

// Serve l'assistente a bordo? Si' se un gruppo o un passeggero lo chiede, oppure se vale una delle
// condizioni del regolamento (es. infanzia sui mezzi con piu' di 8 posti per i passeggeri).
inline bool needs_assistant(const ConditionsRule* rule, const OnBoard& b, int passenger_seats) {
    if (b.assistant_requested) return true;
    if (!rule) return false;
    for (const auto& c : rule->conditions)
        if (condition_holds(c, b, passenger_seats)) return true;
    return false;
}

// --- Pesi del calcolo ----------------------------------------------------------------------------------------

// Quanto pesa ogni voce nel calcolo. I valori sono DA DECIDERE con l'azienda (mandato del calcolo), non ancora usati.
// La pausa fuori dal posto non ha un peso: la giudica la chiave del rientro nei dati (K-011, orari.hpp); i pesi delle
// preferenze e il costo delle scelte arriveranno con il calcolo.
struct ObjectiveWeights {
    double per_empty_km = 1.0;              // ogni km a vuoto
    double per_idle_minute = 0.05;          // ogni minuto di mezzo fermo
    double per_commute_km = 0.5;            // ogni km casa-ricovero dell'autista
};

}  // namespace kzero
