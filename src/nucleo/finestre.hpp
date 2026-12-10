#pragma once
// K-Zero - finestre orarie dei centri e delle scuole per le schede persona, e calendario del luogo (K-032). Nessun testo: i problemi
// hanno il loro codice (catalogo dell'API).
//
// Regole (docs/formato-dati.md, "Finestre dei centri"; DECISIONI.md, K-032):
// - il luogo che conta e' l'arrivo all'andata e la partenza al ritorno (lo stesso dell'ora di riferimento della scheda); la scuola o il
//   centro di quel luogo, se e' uno solo (mai uno scelto a caso); l'orario del giorno, se e' uno solo;
// - centri: il bordo duro e' l'orario del giorno (dall'apertura alla chiusura, per i due versi), che nessuna deroga supera; la regola e'
//   quella del regolamento del contratto della scheda (finestra_centri, per tipo di centro), stretta dagli accordi del centro
//   (arrivo_entro, attesa_concordata) e allargata dagli orari autorizzati, mai oltre il bordo duro; con l'orario fisso (le terapie) la
//   regola e' l'appuntamento (andata: arrivo non dopo; ritorno: partenza non prima della fine della seduta), senza accordi ne' orari
//   autorizzati, e senza l'orario del centro il bordo duro non si controlla ma la regola vale;
// - scuole: nessun bordo duro; la regola sono le attese (quella concordata, se no quella del regolamento), con arrivo_entro e gli orari
//   autorizzati; nessun bordo della ditta;
// - il bordo della ditta (aziende.json) stringe la regola, autorizzati compresi: minuti con la finestra, anticipo con l'orario fisso (al
//   ritorno l'anticipo si scrive soltanto); con la forma sbagliata non vale (un errore);
// - la deroga (schede_persona.json, dato particolare) vale per la sua scheda, i suoi giorni della settimana e il suo periodo, con la sua
//   finestra (dalle-alle) dentro il bordo duro;
// - il calendario del luogo che conta dice i giorni di apertura; fuori dal suo periodo (o senza) i viaggi si contano come senza calendario;
// - K-035: l'ora della scheda servizio di un legame (legami_persona.hpp) si giudica con le stesse regole, senza il bordo della ditta
//   (judge_card_time): fuori dal bordo duro mai, nemmeno con una deroga.
// Nessun numero nel programma: minuti e orari sono dati.

#include <optional>
#include <set>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "pacchetto.hpp"

namespace kzero {

// Un intervallo di minuti, estremi compresi; senza un estremo e' aperto da quel lato.
struct MinuteRange {
    std::optional<Minutes> from, to;
    bool has(Minutes t) const { return (!from || *from <= t) && (!to || t <= *to); }
};

// Perche' la finestra non si controlla (K-CTR-225, la variante e' il numero).
enum class WindowUncheckable {
    None = -1,
    NotInstitute = 0,         // il luogo non e' una scuola o un centro, o non e' riconosciuto (un testo)
    ManyInstitutes = 1,       // piu' scuole o centri nello stesso luogo
    NoTimetable = 2,          // nessun orario della scuola o del centro quel giorno, o due insieme
    TherapyNoTimetable = 3,   // orario fisso senza l'orario del centro: il bordo duro non si controlla, la regola si'
};

enum class WindowRuleKind { Window, FixedTime, Waits, Missing };   // finestra del regolamento, orario fisso, attese (scuole), mancante
enum class WaitSource { Agreed, Regulation };                       // scuole: attesa concordata o del regolamento

// La finestra del viaggio di una scheda in un giorno.
struct TripWindow {
    Direction direction = Direction::Outbound;
    std::optional<Code> place;                  // il luogo che conta (vuoto: un testo non riconosciuto)
    const School* institute = nullptr;
    const Timetable* timetable = nullptr;       // l'orario del giorno
    WindowUncheckable uncheckable = WindowUncheckable::None;
    bool center = false;
    std::optional<MinuteRange> hard;            // il bordo duro (centri con l'orario del giorno)
    WindowRuleKind rule_kind = WindowRuleKind::Missing;
    int missing = 1;                            // Missing: la variante di K-CTR-224 (0 il tipo di centro, 1 il resto)
    const Regulation* regulation = nullptr;
    const CenterWindowValue* value = nullptr;   // il valore di finestra_centri per il tipo del centro
    std::optional<WaitSource> wait_source;      // Waits: da dove viene l'attesa del verso
    std::optional<MinuteRange> rule;            // la regola (Window, Waits, FixedTime), prima degli accordi
    std::optional<MinuteRange> agreed;          // la regola che vale, con gli accordi (arrivo_entro, attesa_concordata)
    std::vector<Minutes> authorized;            // gli orari autorizzati del verso (centri: solo quelli dentro il bordo duro)
    const CompanyCenterWindow* company_entry = nullptr;   // il bordo della ditta che vale (nullptr: nessuno, o con la forma sbagliata)
    std::optional<MinuteRange> company;         // il bordo della ditta in ore (quello che si controlla)
    std::optional<Minutes> appointment;         // FixedTime: l'appuntamento (andata) o la fine della seduta (ritorno)

    // La finestra si controlla almeno in parte (con TherapyNoTimetable la regola si', il bordo duro no).
    bool checkable() const { return uncheckable == WindowUncheckable::None || uncheckable == WindowUncheckable::TherapyNoTimetable; }
    bool in_hard(Minutes t) const { return !hard || hard->has(t); }
    // Dentro la regola (accordi compresi) o un orario autorizzato, e dentro il bordo duro; senza regola basta il bordo duro.
    bool in_rule(Minutes t) const;
    // in_rule e dentro il bordo della ditta.
    bool allowed(Minutes t) const { return in_rule(t) && (!company || company->has(t)); }
};

// Il codice del tipo di centro nei dati (scuole.json): diurno, terapie, socio_educativo, altro.
const char* center_type_code(CenterType t);
// Il valore di finestra_centri del regolamento per un tipo di centro (il primo: lo stesso tipo due volte e' K-CTR-229).
const CenterWindowValue* center_window_value(const Regulation& r, CenterType t);
// L'orario della scuola o del centro in quel giorno: nessun valore se non ce n'e' nessuno o ce ne sono due.
const Timetable* timetable_on(const School& s, Day d, int* how_many = nullptr);
// Il luogo che conta della versione (vuoto: un testo non riconosciuto) e la sua scuola o il suo centro (nullptr: nessuno o piu' di uno;
// many: piu' di uno).
std::optional<Code> person_place(const PersonCardContent& k);
const School* person_institute(const Index& idx, const PersonCardContent& k, bool* many = nullptr);

// Il calendario del luogo che conta in un giorno.
enum class CalendarCover {
    None,      // nessun calendario (o il calendario non c'e', o piu' scuole nel luogo): i viaggi si contano come senza (K-CTR-226 v0)
    Outside,   // il giorno e' fuori dal periodo del calendario: come senza (K-CTR-226 v1)
    Open,
    Closed,
};
CalendarCover institute_calendar_on(const Index& idx, const School* s, Day d);

// La finestra del viaggio della scheda (versione v) nel giorno d.
TripWindow trip_window(const Index& idx, const PersonCard& c, const PersonCardVersion& v, Day d);

// La deroga della scheda che vale quel giorno (giorno della settimana e periodo) e la cui finestra, dentro il bordo duro, contiene t; le
// deroghe che l'utente non puo' leggere non contano (chi giudica con le deroghe chiede i dati particolari).
const PersonDerogation* derogation_covering(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t);
// Una deroga della scheda per quel giorno della settimana, la cui finestra contiene t, finita prima di d (K-CTR-220 v1).
const PersonDerogation* derogation_expired(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t);

// Il giudizio di un orario.
enum class TimeVerdict {
    Inside,        // dentro la regola (accordi, orari autorizzati e, per la ditta, il suo bordo compresi)
    Derogated,     // fuori dalla regola, coperto da una deroga (dato particolare)
    OutsideRule,   // fuori dalla regola, senza deroga
    OutsideHard,   // fuori dal bordo duro: mai
    Uncheckable,   // la finestra non si controlla
};
struct TimeJudgment {
    TimeVerdict verdict = TimeVerdict::Uncheckable;
    const PersonDerogation* derogation = nullptr;   // Derogated: la deroga; OutsideRule: una deroga finita prima (K-CTR-220 v1)
};
// L'orario della ditta (confermato o cambiato): bordo duro, regola con il bordo della ditta, deroghe.
TimeJudgment judge_company_time(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t);
// L'orario provvisorio del committente: bordo duro e regola, senza il bordo della ditta e senza le deroghe (K-CTR-219 v1, 221).
TimeJudgment judge_client_time(const TripWindow& w, Minutes t);
// K-035: l'ora della scheda servizio del legame (la scrive il committente): bordo duro, regola (accordi e orari autorizzati compresi), deroghe
// della scheda persona; mai il bordo della ditta, che vale solo per gli orari della ditta (DECISIONI.md, K-035).
TimeJudgment judge_card_time(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t);

// La finestra della deroga in quel giorno, dentro il bordo duro, e se esce dal bordo duro (K-CTR-222 v1). Serve (la deroga ammette un
// minuto che la regola, con il bordo della ditta, non ammette)?
struct DerogationDay {
    bool beyond_hard = false;   // dalle o alle fuori dal bordo duro
    bool needed = false;        // almeno un minuto della finestra (dentro il bordo duro) non e' gia' ammesso
    bool unknown = false;       // la finestra non si controlla quel giorno: non si sa
};
DerogationDay derogation_on(const PersonDerogation& g, const TripWindow& w);

// I viaggi contati di un controllo per scheda persona (K-CTR-219 ... 226, e dal K-035 K-CTR-219 e 220 sull'ora della scheda del legame):
// quanti, il primo giorno, i giorni della settimana; i parametri viaggi, primo e giorni del messaggio.
struct TripCount {
    int trips = 0;
    std::optional<Day> first;
    std::set<Weekday> weekdays;
    void add(Day d);
    std::vector<Param> params() const;
};

// --- Controlli (kzero controlla) ---------------------------------------------------------------------------------------------------
// K-CTR-219 ... 229 e K-CTR-021 (varianti 2 e 3, per le schede persona; i servizi li controlla controlli.cpp); K-CTR-214 variante 10 (le
// deroghe che non tornano). Solo sui viaggi nostri e su quelli da decidere (D13), nei giorni del periodo del pacchetto (mai l'orologio).
void check_center_windows(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
