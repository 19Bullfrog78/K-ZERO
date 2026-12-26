#pragma once
// K-Zero - posti liberi per giro (K-028): i giri di ogni scheda del committente, chi e' a bordo in ogni giro (secondo la scheda e secondo
// i punti degli utenti del K-027, piu' chi viene da altre schede), i posti del mezzo della scheda, il limite dell'azienda, i posti liberi
// e lo stato di ogni giro (dentro, da decidere, deciso, grave, non calcolabili), con gli avvisi. Nessun testo: i problemi hanno il loro
// codice (catalogo dell'API).
//
// Regole (docs/formato-dati.md, "Posti liberi per giro"; DECISIONI.md, K-028):
// - il giro finisce (andata) alla riga di scuola dove scendono alunni, se dopo salgono altri alunni (con piu' righe di scuola di fila,
//   all'ultima); al ritorno comincia alla riga di scuola dove salgono alunni, se prima ne sono scesi (con piu' righe di fila, alla prima).
//   Alunni = St. Car. e St. Scar. senza l'accompagnatore. Il giro e' il tempo tra due confini: il tratto che parte dalla scuola e' del giro
//   dopo, e chi resta a bordo (l'accompagnatore, chi va piu' avanti) occupa posti anche li'. Mai "a bordo 0 = giro finito";
// - a bordo = il massimo sui tratti del giro, accompagnatore compreso: secondo la scheda (i suoi numeri) e secondo i punti (le persone
//   diverse su ogni tratto: una doppia sullo stesso giro e' un posto), piu' chi viene da altre schede (stesso mezzo riconosciuto, stesso
//   giorno, tratti che si sovrappongono nel tempo; e la coincidenza del K-023 quando la scheda che prosegue non conta chi arriva);
// - posti dal mezzo della scheda riconosciuto nella copia e ancora nel pacchetto (come K-CTR-171), con fits() (domain_models.hpp); senza:
//   "non calcolabili", mai un numero inventato. In piedi solo se il regolamento lo ammette per quel giro;
// - il limite dell'azienda (giri.json) e' un dato: vince il piu' preciso (giro, servizio, mezzo); mai sopra i posti del mezzo;
// - per la Provincia vale il numero piu' prudente tra la scheda e i punti (meno posti liberi);
// - mai una scelta automatica: le scelte le scrive una persona; la scheda e il registro non cambiano mai.

#include <optional>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "pacchetto.hpp"
#include "punti.hpp"

namespace kzero {

// K-043: i controlli che compute_seats puo' dare (Posti li verifica alla compilazione: has_check) e quelli dei dati di giri.json che
// check_seats aggiunge (ControlliGiri). Le uscite li usano per la riga fissa "non verificato" (src/api/problemi_mostrati.hpp).
inline constexpr Check kSeatsReportChecks[] = {Check::SeatsGiriOdd,  Check::SeatsNotComputable,  Check::SeatsMaybeIncomplete,
                                               Check::SeatsToDecide, Check::SeatsExtraOverLimit, Check::SeatsSerious,
                                               Check::SeatsWheelchairs, Check::SeatsCoincidence};
inline constexpr Check kGiriDataChecks[] = {Check::GiriDataInvalid, Check::GiriRefNotValid, Check::InvertedPeriod, Check::UnknownReference};

// --- I giri di una scheda ---------------------------------------------------------------------------------------------------

// Un giro: le righe dalla prima all'ultima (l'ultima riga di un giro e' la prima del giro dopo); i tratti del giro vanno dalla riga
// first_row alla last_row - 1 (il tratto i va dalla riga i alla i + 1).
struct CardGiro {
    int number = 1;
    std::size_t first_row = 0, last_row = 0;
    bool without_school = false;   // andata: un giro con salite di alunni e nessuno scarico a scuola (fuori dalla coincidenza): K-CTR-191 v1
};
struct CardGiri {
    std::vector<CardGiro> giri;
    std::vector<int> load;        // a bordo sul tratto i, accompagnatore compreso (secondo la scheda)
    std::vector<char> escort;     // l'accompagnatore e' a bordo sul tratto i
    bool numbers_wrong = false;   // K-CTR-191 v0: a bordo sotto 0 o qualcuno a bordo alla fine: un giro solo, a bordo = Totali alunni
};
CardGiri card_giri(const Card& k, const Index& idx);
// Il numero del giro (da 1) a cui appartiene il tratto seg.
int giro_of_segment(const CardGiri& g, std::size_t seg);

// --- Il mezzo della scheda ---------------------------------------------------------------------------------------------------

enum class SeatsVehicle { Recognized, NotWritten, NotRecognized, Gone };
// Il mezzo della versione: il codice riconosciuto nella copia, se e' ancora nel pacchetto (la regola di K-CTR-171, D8 del K-026).
SeatsVehicle card_vehicle_state(const CardVersion& v, const Index& idx, const Vehicle** out);

// --- Limiti e scelte (giri.json) ---------------------------------------------------------------------------------------------

// Il limite e la scelta riguardano questo giro di questa versione? (Stessa scheda, stesso numero del giro, la versione ha lo stesso numero
// di giri di quella su cui sono stati scritti: mai riagganciati.)
bool giro_ref_matches(const GiroRef& r, const ServiceCard& s, int giro, int giri);
// Il numero del servizio della versione (il Nr prima del separatore del profilo), vuoto se il profilo non c'e'. K-029 (D5): per una scheda
// della ditta attraverso il legame (card_service_number_of, schede_ditta.hpp).
std::string card_service_of(const Package& p, const ServiceCard& s, const CardVersion& v, const Index& idx);
// Il limite che vale quel giorno per un giro di una versione: il piu' preciso (giro, servizio, mezzo); a pari livello il piu' basso
// (periodi che si sovrappongono sono un errore di dato, K-CTR-197 variante 1). nullptr = nessun limite.
const SeatLimit* seat_limit_for(const Package& p, const Index& idx, const ServiceCard& s, const CardVersion& v, int giro, int giri,
                                const Vehicle* vehicle, Day d);
// La scelta che vale quel giorno per il giro (la prima nell'ordine del file; periodi sovrapposti: K-CTR-197 variante 1).
const GiroChoice* giro_choice_for(const Package& p, const ServiceCard& s, int giro, int giri, Day d);

// --- I posti per giro -------------------------------------------------------------------------------------------------------

// Perche' i posti in piedi non contano in un giro (quando servirebbero: piu' persone dei posti a sedere).
enum class StandingRefusal { None, NoRule, NoPlaces, Grade, Duration, Km, KmUnknown, Use };
enum class SeatsState { Inside, ToDecide, Decided, Serious, NotComputable };
// Il motivo di "da decidere" (o "deciso"): gli attivi oltre il limite (K-CTR-194), o gli sbloccati e le doppie (K-CTR-196); grave = oltre
// i posti del mezzo (K-CTR-195).
enum class SeatsReason { None, ActiveOverLimit, ExtraOverLimit, OverVehicle };
enum class PrudentFrom { Same, Card, Points };

// Una scheda che porta persone sullo stesso mezzo durante il giro (il massimo nel giro), o una coincidenza (K-023) non contata dalla
// scheda che prosegue.
struct OtherOnBoard {
    Code card;
    int count = 0;
    bool coincidence = false;
    bool operator==(const OtherOnBoard& o) const { return card == o.card && count == o.count && coincidence == o.coincidence; }
};

// Il risultato di un giro in un giorno (uguale per tutti i giorni di un periodo).
struct GiroSeats {
    // A bordo (il massimo sui tratti del giro).
    int card = 0;                          // secondo la scheda, con l'accompagnatore e le altre schede
    // Secondo i punti: gli utenti dell'elenco con il punto e, dal K-034, le persone legate, con l'accompagnatore e le altre schede. Un numero
    // vuol dire sempre un conto completo: senza l'elenco del committente quel giorno nessun valore (list_missing), anche con persone legate.
    std::optional<int> points;
    // K-034 (D5 dell'arbitro). b) Manca l'elenco del committente quel giorno (anche fuori dal suo anno scolastico): con persone legate nel giro
    // il conto delle sole persone legate (con l'accompagnatore e le altre schede) e' "almeno" (points_at_least). a) C'e' l'elenco ma nessun
    // suo utente ha il punto sulla scheda quel giorno: il conto e' completo con le sole persone legate (no_list_users).
    bool list_missing = false;
    std::optional<int> points_at_least;
    bool no_list_users = false;
    int active = 0, unlocked = 0, doubles = 0, escort = 0, others = 0;   // nel tratto piu' carico (dei punti, o della scheda senza punti)
    int linked = 0;                        // K-034: le persone legate nel tratto piu' carico (contano tra gli attivi, mai sbloccati o doppie)
    std::vector<Code> active_users, unlocked_users, double_users;     // a bordo nel giro (attivi, sospesi sbloccati, doppie: D10)
    std::vector<Code> linked_persons;      // K-034: le persone legate a bordo nel giro (una volta per persona, il codice di oggi)
    std::vector<OtherOnBoard> others_from;                             // le altre schede a bordo nel giro
    int active_load = 0;                   // il piu' prudente degli attivi: il massimo tra la scheda e i punti senza sbloccati e doppie
                                           // (con le persone legate; senza l'elenco almeno le persone legate)
    int prudent = 0;                       // il piu' prudente: il massimo tra la scheda e i punti (o il loro "almeno")
    PrudentFrom prudent_from = PrudentFrom::Same;
    bool maybe_incomplete = false;         // K-CTR-193: un'altra scheda sovrapposta, senza mezzo riconosciuto
    std::vector<Code> unknown_cards;
    // I posti (con il mezzo riconosciuto).
    std::optional<int> seats;              // a sedere, conducente escluso
    int standing = 0;                      // in piedi ammessi in questo giro (0 se non ammessi o non servono)
    bool standing_needed = false;          // a bordo piu' persone dei posti a sedere
    StandingRefusal standing_refusal = StandingRefusal::None;
    const SeatLimit* limit = nullptr;      // il limite che vale (con il suo livello)
    bool limit_via_link = false;           // K-029 (D5): il limite del servizio vale per una scheda della ditta attraverso il legame
    std::optional<int> capacity;           // il limite, o i posti (a sedere e in piedi ammessi), mai oltre i posti ammessi
    std::optional<int> free_card, free_points, free_prudent;   // liberi: capienza - a bordo (sotto 0 come sono)
    int free_standing = 0;                 // di cui in piedi (D3)
    SeatsState state = SeatsState::Inside;
    SeatsReason reason = SeatsReason::None;
    const GiroChoice* choice = nullptr;
    bool choice_invalid = false;           // "salgono tutti" oltre i posti del mezzo: non vale
};
struct SeatsPeriod {
    std::vector<Weekday> weekdays;         // i giorni della settimana uniti (D9: stesso risultato, stesse settimane)
    std::vector<Day> days;                 // in ordine
    GiroSeats seats;
};
struct SeatsGiro {
    CardGiro giro;
    Minutes from = 0, to = 0;              // ora della prima e dell'ultima riga del giro
    std::vector<SeatsPeriod> periods;      // per giorno della settimana, poi per data
};
struct SeatsVersion {
    const ServiceCard* card = nullptr;
    const CardVersion* version = nullptr;
    SeatsVehicle vehicle_state = SeatsVehicle::NotWritten;
    const Vehicle* vehicle = nullptr;
    CardGiri giri;
    std::vector<SeatsGiro> per_giro;
};
struct SeatsReport {
    std::vector<SeatsVersion> versions;    // nell'ordine del registro, solo le versioni che girano nei giorni chiesti
    std::vector<Problem> problems;         // K-CTR-191 ... 196, 199, 200 (giorni non ancora raggruppati)
};
// I posti liberi per giro nei giorni di range. only_card: solo la scheda con quel codice o ID (vuoto = tutte); le altre schede contano
// lo stesso per chi e' a bordo.
SeatsReport compute_seats(const Package& p, const Index& idx, DateRange range, const std::string& only_card = std::string());

// I mezzi piu' grandi per un giro (la strada "mezzo piu' grande"): i mezzi dell'azienda del contratto, e quelli in prestito a lei in tutti
// quei giorni, mai gli ipotetici, ne' il mezzo della scheda, con capienza (il loro limite di mezzo, se c'e', o i posti a sedere) per
// needed persone. Solo i posti: disponibilita' nei turni, pedana, usi e vincoli non si controllano.
// Il mezzo e' dell'azienda, o in prestito a lei in tutti quei giorni (senza giorni: solo i suoi).
bool vehicle_available_to(const Vehicle& m, const Code& company, const std::vector<Day>& days);
std::vector<const Vehicle*> bigger_vehicles(const Package& p, const Index& idx, const ServiceCard& s, const Vehicle* current, int needed,
                                            const std::vector<Day>& days);

// --- I valori dall'ingresso standard (kzero limite-posti e scelta-giro) -----------------------------------------------------------
// Come i campi del K-020: una riga per valore, mai come argomenti; le righe arrivano gia' pulite e nei limiti (lo fa l'API).
// - limite-posti: "posti: <numero da 1 a 999>", "nota: <testo>" (facoltativa);
// - scelta-giro: "strada: secondo_giro|mezzo_piu_grande|salgono_tutti", "mezzo: <codice>" (solo con mezzo_piu_grande, facoltativo).
enum class GiriLinesMode { Limit, Choice };
enum class GiriLinesFault {
    None,
    UnknownField,    // una riga che non e' di quel comando
    RepeatedField,   // lo stesso campo due volte
    Number,          // i posti non sono un numero da 1 a 999
    Way,             // una strada che non e' tra le tre
    Code,            // il mezzo non e' un codice
    Missing,         // manca il valore che serve (i posti, la strada)
    VehicleWithoutBigger,   // il mezzo con una strada che non e' "mezzo piu' grande"
};
struct GiriLines {
    std::optional<int> seats;
    std::string note;
    std::optional<GiroWay> way;
    std::optional<Code> vehicle;
    GiriLinesFault fault = GiriLinesFault::None;
    int line = 0;
};
GiriLines parse_giri_lines(const std::vector<std::string>& lines, GiriLinesMode mode);

// --- Controlli (kzero controlla) -------------------------------------------------------------------------------------------
// I dati di giri.json (K-CTR-010, 012, 197, 198) e i posti per giro nel periodo del pacchetto.
void check_seats(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
