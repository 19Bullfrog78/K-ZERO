#pragma once
// K-Zero - schede della ditta (K-029): le schede che la ditta scrive a mano (da zero o copiando una scheda), con la stessa forma delle schede
// del committente; gli stati di ogni versione (bozza, mandata, accettata, respinta, ritirata), scelti sempre a mano; il legame "prende il
// posto di" una scheda del committente, scritto a mano; la scelta tra due schede legate negli stessi giorni; e la regola sola che dice, per
// ogni versione di ogni scheda (del committente e della ditta), in quali giorni conta ("i conti delle schede"). Nessun testo: i problemi
// hanno il loro codice (catalogo dell'API).
//
// Regole (docs/formato-dati.md, "schede_ditta.json"; DECISIONI.md, K-029):
// - conta nei conti solo una versione della ditta accettata, dal giorno da cui vale; bozza, mandata, respinta, ritirata mai;
// - nessuno stato cambia da solo; i passaggi impossibili sono errori, mai corretti;
// - respinta e ritirata sono finali per la versione: dopo si apre una versione nuova della stessa scheda; una versione aperta alla volta;
// - una scheda della ditta accettata e legata prende il posto della scheda del committente nei giorni in cui conta: la scheda del
//   committente non cambia mai, esce dai conti in quei giorni; senza legame e' un giro in piu';
// - mai un legame indovinato; due schede legate negli stessi giorni mai contate due volte e mai una scelta automatica: con una versione del
//   committente nuova (letta dopo l'ultima scelta esplicita) resta la ditta, con l'avviso "da decidere", finche' una persona sceglie.

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "pacchetto.hpp"
#include "schede.hpp"

namespace kzero {

// --- I conti delle schede --------------------------------------------------------------------------------------------------

enum class CardGapReason { ReplacedByCompany, OutByChoice };
// Un periodo del periodo di una versione in cui la versione non conta: sostituita da una scheda della ditta (card: la scheda della ditta)
// oppure, per una scheda della ditta, fuori per una scelta "vale il committente" (card: la scheda del committente della scelta).
struct CardCountGap {
    DateRange range;
    CardGapReason reason = CardGapReason::ReplacedByCompany;
    Code card;
};
// Due schede legate negli stessi giorni con una versione del committente che nessuna scelta esplicita conosceva (K-CTR-201 v0): conta la
// scheda della ditta (gia' in vigore), la versione del committente resta fuori finche' una persona sceglie. Oppure (v1) una scelta "vale il
// committente" che non basta: la scheda del committente resta fuori perche' un'altra scheda della ditta ne prende ancora il posto.
struct CardConflict {
    int variant = 0;
    const ServiceCard* company = nullptr;
    const ServiceCard* client = nullptr;
    const CardVersion* client_version = nullptr;
    const ServiceCard* other = nullptr;   // v1: l'altra scheda della ditta
    DateRange range;
};

class CardCounting {
public:
    explicit CardCounting(const Package& p);
    // La scheda di una versione (nullptr se la versione non e' del pacchetto).
    const ServiceCard* card_of(const CardVersion& v) const;
    // La versione conta quel giorno.
    bool counts(const CardVersion& v, Day d) const;
    // La scheda della ditta conta quel giorno (una versione accettata che vale e nessuna scelta "vale il committente").
    bool company_counts(const ServiceCard& company, Day d) const;
    // La scheda della ditta che quel giorno prende il posto della scheda del committente (nullptr se nessuna).
    const ServiceCard* replaced_by(const ServiceCard& client, Day d) const;
    // La scelta "vale il committente" che quel giorno tiene fuori la scheda della ditta (nullptr se nessuna).
    const CompanyCardWhich* out_by_choice(const ServiceCard& company, Day d) const;
    // L'ultima versione conosciuta della scheda del committente per un legame quel giorno (il legame e l'ultima scelta "vale la ditta").
    int known(const ServiceCard& company, const CompanyCardLink& link, Day d) const;
    // I giorni del periodo della versione in cui non conta, uniti in periodi.
    std::vector<CardCountGap> gaps(const CardVersion& v) const;
    // K-CTR-201.
    std::vector<CardConflict> conflicts() const;
    // La scheda del committente con quell'ID (nullptr se non c'e').
    const ServiceCard* client_card(const std::string& id) const;

private:
    const Package& p_;
    std::map<const CardVersion*, const ServiceCard*> of_;
    std::map<std::string, const ServiceCard*> clients_;
    std::map<std::string, std::vector<std::pair<const ServiceCard*, const CompanyCardLink*>>> links_to_;
    const CompanyCardWhich* choice_at(const ServiceCard& company, const std::string& client_id, Day d) const;
    bool company_version_counts(const CardVersion& v, Day d) const;
};

// --- Stati ------------------------------------------------------------------------------------------------------------------

// Il passaggio di stato e' ammesso (tabella di P6): bozza -> mandata, accettata, ritirata; mandata -> accettata, respinta, ritirata.
bool company_transition_allowed(CompanyCardState from, CompanyCardState to);
// Il periodo in cui una versione della ditta accettata conta, scritto nella versione (vuoto se non conta mai).
inline bool company_version_counts_somewhere(const CardVersion& v) { return v.valid.from <= v.valid.to; }

// --- Il contenuto -----------------------------------------------------------------------------------------------------------

// Una scheda della ditta che non torna: le regole della lettura del committente (card_content_fault, con i totali calcolati) e quelle del
// periodo, dei giorni, delle date e delle interruzioni; almeno una scuola o centro.
struct CompanyCardFault {
    enum class Kind {
        None,
        NoSchools,           // nessuna scuola o centro
        PeriodReversed,      // il periodo finisce prima di cominciare
        NoDays,              // giorni segnati senza nessun giorno
        NoDates,             // date elencate senza nessuna data
        DateOutside,         // una data fuori dal periodo
        BreakReversed,       // un'interruzione finisce prima di cominciare
        BreakOutside,        // un'interruzione fuori dal periodo
        BreaksOverlap,       // due interruzioni si sovrappongono
        DateInBreak,         // una data elencata dentro un'interruzione
        SchoolRowNotInHeader,   // una riga in una scuola (scritta con il codice della scuola) che non e' tra le scuole della scheda
        Content,             // card_content_fault
    } kind = Kind::None;
    std::optional<CardContentFault> content;
    int stop = -1;
};
// Calcola i totali (Totali alunni, km, Tot Giorni) e i riconoscimenti delle righe (riga di scuola, casa), poi controlla.
CompanyCardFault company_card_prepare(Card& k, const Index& idx);

// Il mezzo della scheda della ditta: un mezzo del pacchetto, non ipotetico, dell'azienda del contratto o in prestito a lei in tutti i giorni
// di servizio del periodo della scheda (la regola del K-026, senza prestiti a meta').
bool company_vehicle_allowed(const Vehicle& v, const Code& company, const Card& k, const Index& idx);

// La copia di una versione di una scheda (del committente o della ditta) come contenuto di una scheda della ditta: niente Nr ne' parole del
// profilo, il mezzo riconosciuto (se c'e'), il tipo della versione (o del suo servizio).
Card company_copy_of(const ServiceCard& s, const CardVersion& v, const Index& idx);

// --- I valori dall'ingresso standard ----------------------------------------------------------------------------------------
// Una riga per valore, "campo: valore" (docs/formato-dati.md, "Schede della ditta"); le righe arrivano gia' pulite e nei limiti (l'API).

struct CompanyStopRef {
    Code place;            // il codice scritto (un luogo o una scuola)
    int occurrence = 0;    // la volta (0 = non scritta)
};
struct CompanyStopLine {
    Minutes time = 0;
    Code place;            // il codice scritto (un luogo o una scuola)
    int boarding = 0, alighting = 0;
    std::optional<double> loaded_km, empty_km;
    AssistantMove escort = AssistantMove::None;
};
struct CompanyStopEdit {
    enum class Kind { Remove, AddAfter, AddBefore, MoveAfter, MoveBefore, Time, Boarding, Alighting, LoadedKm, EmptyKm, Escort } kind = Kind::Remove;
    CompanyStopRef ref, target;
    CompanyStopLine stop;   // AddAfter, AddBefore
    Minutes time = 0;
    int number = 0;
    std::optional<double> km;   // vuoto = togliere i km
    AssistantMove escort = AssistantMove::None;
    int line = 0;
};
enum class CompanyLinesMode { Card, State, Which };
enum class CompanyLinesFault {
    None,
    UnknownField,     // una riga che non e' di quel comando
    RepeatedField,    // lo stesso campo due volte
    BadValue,         // un valore scritto male (field dice quale campo)
    StopsAndEdits,    // le fermate intere ("fermata:") insieme a modifiche a pezzi
};
struct CompanyCardLines {
    std::optional<std::string> name, moment;
    std::optional<Direction> direction;
    std::optional<std::vector<Code>> schools;
    std::optional<DateRange> period;
    std::optional<CadenceForm> cadence;
    std::optional<Weekdays> days;
    std::optional<std::vector<Day>> dates;
    std::optional<std::vector<DateRange>> breaks;
    std::optional<Code> calendar;
    bool vehicle_set = false;
    std::optional<Code> vehicle;            // con vehicle_set: vuoto = nessun mezzo
    std::optional<TimeFreedom> freedom;
    std::optional<int> threshold;
    std::optional<CardKind> kind;
    std::optional<bool> individual, equipped;
    bool disabled_set = false;
    std::optional<int> disabled;            // con disabled_set: vuoto = non scritto
    std::optional<std::vector<CompanyStopLine>> stops;
    std::vector<CompanyStopEdit> edits;
    // stato-scheda-ditta e quale-vale
    std::optional<std::string> how, to_whom;
    std::optional<bool> which_company;
    CompanyLinesFault fault = CompanyLinesFault::None;
    std::string field;   // il campo della riga sbagliata
    int line = 0;
    bool empty() const;
};
CompanyCardLines parse_company_card_lines(const std::vector<std::string>& lines, CompanyLinesMode mode);

// Mette le righe nel contenuto della scheda (e nella versione e nel nome). Niente cambia se c'e' un rifiuto.
struct CompanyCardApply {
    enum class Refusal {
        None,
        MissingField,       // da zero: manca un campo che serve (detail: il campo)
        SchoolUnknown,      // una scuola che non c'e' (detail: il codice)
        PlaceUnknown,       // un luogo che non c'e' (detail: il codice)
        CalendarUnknown,
        VehicleUnknown,
        VehicleNotAllowed,  // il mezzo non e' dell'azienda del contratto (o in prestito a lei in tutti i giorni), o e' ipotetico
        StopRefUnknown,     // una fermata indicata che la scheda non ha (detail: il riferimento)
        StopRefAmbiguous,   // il luogo c'e' piu' volte: serve la volta
        StopEditConflict,   // due righe sulla stessa fermata che si contraddicono
        NothingChanged,     // nessun valore cambia
        Content,            // la scheda non torna (fault)
    } refusal = Refusal::None;
    std::string detail;
    int line = 0;
    CompanyCardFault fault;
    std::vector<std::string> what;   // cosa cambia (nome, verso, scuole, periodo, giorni, ..., "dati_particolari")
};
CompanyCardApply apply_company_card_lines(Card& k, CompanyVersion& cv, std::string& name, const CompanyCardLines& in, bool from_zero,
                                          const Code& company, const Index& idx);

// --- Il servizio del committente di una scheda (K-028, D5 del K-029) ---------------------------------------------------------
// Il numero del servizio del committente (il Nr prima della barra) di una versione: per una scheda del committente dal suo Nr; per una
// scheda della ditta attraverso il legame: il numero comune a tutte le schede del committente di cui prende il posto (vuoto se non ha
// legami o se sono di servizi diversi).
struct CardServiceNumber {
    std::string number;
    bool via_link = false;
};
CardServiceNumber card_service_number_of(const Package& p, const ServiceCard& s, const CardVersion& v, const Index& idx);

// --- Controlli (kzero controlla) ---------------------------------------------------------------------------------------------
// K-CTR-201 (da decidere), 202 (schede_ditta.json incoerente), 203 (forse da legare: copia accettata senza legame negli stessi giorni del
// suo originale), 204 (legame che non toglie niente).
// K-043: i controlli che check_company_cards puo' dare (verificati alla compilazione dove nascono). Le uscite li usano per la riga fissa
// "non verificato" (src/api/problemi_mostrati.hpp).
inline constexpr Check kCompanyCardChecks[] = {Check::CompanyCardsToDecide, Check::CompanyCardsInvalid, Check::CompanyCardMaybeLink,
                                               Check::CompanyCardLinkVoid};
void check_company_cards(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
