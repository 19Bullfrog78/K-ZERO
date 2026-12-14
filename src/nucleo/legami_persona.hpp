#pragma once
// K-Zero - il legame persona -> scheda servizio (K-034): su quale scheda (del committente o della ditta) viaggia la persona di una scheda
// persona, dove sale e dove scende (luogo e volta), da quando e chi l'ha deciso; la proposta (K-Zero propone, una persona conferma); i
// giorni in cui il legame vale; le persone legate a bordo, per il confronto e i posti; i controlli. Nessun testo: i problemi hanno il loro
// codice (catalogo dell'API).
//
// Regole (docs/formato-dati.md, "Legami persona -> scheda servizio"; DECISIONI.md, K-034):
// - il legame sta sulla scheda persona (una persona puo' avere due schede nello stesso verso) e punta ai passaggi (luogo e volta), mai al
//   solo luogo; in un'altra versione della scheda servizio e' lo stesso passaggio solo se il luogo c'e' lo stesso numero di volte: mai
//   riagganciato (K-CTR-239);
// - la storia e' come quella dei punti del K-027: una voce dal giorno D chiude quella di prima al giorno D-1, le voci da D in poi restano
//   scritte, sostituite; una voce tolta resta scritta e non conta; si accorcia soltanto; i giorni prima di D non cambiano mai;
// - il legame vale in un giorno solo se: la persona viaggia (versione, calendario del centro, sospensioni) e il viaggio e' nostro (o da
//   decidere: lato prudente); la scheda servizio e' dello stesso committente e della stessa azienda; ha una versione in vigore che conta e
//   gira; i passaggi si riconoscono (stesse volte, salita prima della discesa); il luogo della persona e' ancora quello della regola (la casa
//   o il punto del giorno, il luogo della scheda persona o, nella coincidenza, un punto di trasbordo autorizzato all'ultimo passaggio
//   all'andata o al primo al ritorno: "da completare");
// - il verso della scheda servizio non conta: conta l'ordine dei passaggi;
// - mai un legame senza conferma: la proposta non scrive niente; i candidati sono ordinati per vicinanza all'orario della persona, mai
//   esclusi; una riga pronta solo per i giorni con un candidato solo;
// - il legame e' comune (codici): il confronto e i posti sono uguali per ogni utente;
// - K-035: la finestra del centro si controlla anche sull'ora della scheda servizio (all'andata la riga dove la persona scende, al ritorno
//   quella dove sale), solo nei giorni in cui il legame conta e solo se l'ora e' diversa dall'orario della persona quel giorno; le regole del
//   K-032 (luogo che conta, accordi, orari autorizzati, deroghe, calendario), mai il bordo della ditta. Fuori dal bordo duro e' comune;
//   coperto da una deroga e deroga scaduta sono dati particolari.

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "case_persona.hpp"
#include "controlli.hpp"
#include "domain_models.hpp"
#include "finestre.hpp"
#include "pacchetto.hpp"
#include "punti.hpp"
#include "schede_persona.hpp"

namespace kzero {

// --- La storia ---------------------------------------------------------------------------------------------------------------------

// I legami della scheda persona (il primo elenco con quel codice; due elenchi: K-CTR-214 variante 15), nullptr se nessuno.
const PersonLinks* person_links_of(const Package& p, const Code& card);
// La voce che vale quel giorno: l'ultima (per dal) che conta, con il dal non dopo il giorno; nullptr se nessuna, o se il giorno e' dopo il
// suo "al" (accorciata: da li' nessun legame, la voce di prima non torna).
const PersonLinkEntry* link_entry_on(const PersonLinks& l, Day d);
// L'ultimo giorno della voce: il suo "al" o il giorno prima della voce dopo che conta (nessun valore: senza fine).
std::optional<Day> link_entry_end(const PersonLinks& l, const PersonLinkEntry& e);
bool link_rule_covers(const PersonLinkRule& r, Weekday w);
// Le regole della voce del giorno per quel giorno della settimana (piu' di una solo in un file scritto a mano: K-CTR-214 variante 15).
std::vector<const PersonLinkRule*> link_rules_on(const PersonLinks& l, Day d);
// Scrive una voce nuova nella storia: le voci che contano con un dal uguale o dopo diventano sostituite, con la data e il riferimento della
// voce nuova; la voce che valeva il giorno prima resta com'e' (finisce da sola il giorno prima della nuova). Restituisce i dal sostituiti.
std::vector<Day> add_link_entry(PersonLinks& l, const PersonLinkEntry& e);

// La scheda servizio ha un contratto dello stesso committente e della stessa azienda del contratto della scheda persona (come il legame del
// K-029); si guarda ogni giorno (K-CTR-238 variante 7) e prima di scrivere (kzero lega-persona).
bool link_same_client_and_company(const ServiceCard& s, const PersonCard& c, const Index& idx);

// --- Il punto di trasbordo (la sola parte del tipo di luogo di card_end_without_school, K-023) ---------------------------------------

// Un luogo pubblico con il blocco "trasbordo" (anche quello di una scuola, es. un asilo): nessun valore se non e' autorizzato.
struct LinkTransferPlace {
    bool verbal = false;   // autorizzato solo a voce (senza documento)
};
std::optional<LinkTransferPlace> link_transfer_place(const Index& idx, const Code& place);

// --- Il legame in un giorno -------------------------------------------------------------------------------------------------------

// Perche' il legame non vale quel giorno: K-CTR-238 (varianti 0-7) e K-CTR-239 (varianti 0-2).
enum class LinkFault {
    None,
    NotRunning,          // 238/0: la scheda servizio non gira (calendario della versione, interruzioni)
    NoVersion,           // 238/1: nessuna versione in vigore
    NotInRegister,       // 238/2: la scheda non e' nel registro
    Replaced,            // 238/3: scheda del committente sostituita da una scheda della ditta
    HomeChanged,         // 238/4: la salita (andata) o la discesa (ritorno) non e' piu' la casa o il punto del giorno
    PlaceChanged,        // 238/5: il luogo della scheda persona (arrivo all'andata, partenza al ritorno) non e' piu' quello della regola
    CompanyCardOut,      // 238/6: la scheda della ditta quel giorno non conta (vale la scheda del committente)
    OtherClientOrCompany,   // 238/7: la scheda servizio e' di un altro committente o di un'altra azienda
    PassageCount,        // 239/0: un luogo c'e' un numero diverso di volte (o non c'e' quella volta)
    ConfirmedGone,       // 239/1: la versione confermata non c'e' piu'
    BoardAfterAlight,    // 239/2: nella versione in vigore la salita non viene prima della discesa
};
Check link_fault_check(LinkFault f);
int link_fault_variant(LinkFault f);
// Le varianti "di giorno" (238: 0, 1, 3, 4, 5, 6): tacciono nei giorni in cui chi fa il viaggio e' da decidere.
bool link_fault_of_day(LinkFault f);
// K-038: le varianti della parte B della catena (stesso controllo di link_fault_check): 238 8 non gira, 9 nessuna versione, 10 non nel
// registro, 11 sostituita, 12 non passa dal luogo della scheda persona o dal trasbordo di A, 13 scheda della ditta fuori dai conti, 14 altro
// committente o azienda; 239 3 volte diverse, 4 versione confermata sparita, 5 salita non prima della discesa. Le varianti di giorno sono le
// stesse di link_fault_of_day (8, 9, 11, 12, 13).
int link_fault_b_variant(LinkFault f);

// La scheda di una parte del legame in un giorno (A o B): la stessa regola per tutte e due, nello stesso ordine (registro, committente e
// azienda, versione, gira, sostituita o fuori dai conti, versione confermata, volte, salita prima della discesa).
struct LinkCardDay {
    LinkFault fault = LinkFault::None;
    const ServiceCard* card = nullptr;
    const CardVersion* card_version = nullptr;   // la versione in vigore
    std::size_t board_row = 0, alight_row = 0;   // senza fault: le righe dei due passaggi nella versione in vigore
    const ServiceCard* replaced_by = nullptr;    // Replaced: la scheda della ditta
    std::string client_card;                     // CompanyCardOut: il codice (o l'ID) della scheda del committente che vale
    Code place;                                  // PassageCount, PlaceChanged: il luogo
    int count_confirmed = 0, count_now = 0;      // PassageCount: le volte nella versione confermata e in quella in vigore
    int occurrence = 0;                          // PassageCount: la volta
};
// K-038: la catena nel giorno (solo se il legame vale, e' da completare e la regola ha il completamento scritto).
enum class LinkChain { None, PartB, OtherCompany };

struct LinkDay {
    const PersonCardVersion* version = nullptr;   // la versione della scheda persona, se la persona viaggia quel giorno con noi
    bool ours = false;          // la persona viaggia (nessuna sospensione, calendario aperto) e il viaggio e' nostro o da decidere
    bool undecided = false;     // chi fa il viaggio e' da decidere (K-CTR-207)
    // Il luogo della persona non si puo' verificare: senza casa (K-CTR-230), casa o punto da decidere (K-CTR-237), luogo non riconosciuto
    // (K-CTR-213). Il legame conta lo stesso (il lato prudente, come nei giorni da decidere), senza K-CTR-238 varianti 4 e 5 e senza K-CTR-240.
    bool blocked = false;
    PersonStop home_stop;       // il lato della casa (o il lato della partenza all'andata, dell'arrivo al ritorno, se nessuno e' la casa)
    const PersonLinks* links = nullptr;
    const PersonLinkEntry* entry = nullptr;
    const PersonLinkRule* rule = nullptr;    // la regola del giorno (nullptr: nessuna regola quel giorno)
    LinkFault fault = LinkFault::None;
    bool valid = false;                      // il legame conta quel giorno
    const ServiceCard* card = nullptr;
    const CardVersion* card_version = nullptr;   // la versione in vigore della scheda servizio
    std::size_t board_row = 0, alight_row = 0;   // valid: le righe dei due passaggi nella versione in vigore
    bool transfer = false, verbal = false;       // valid: fino a (o da) un punto di trasbordo autorizzato: da completare (K-CTR-241)
    const ServiceCard* replaced_by = nullptr;    // Replaced: la scheda della ditta
    std::string client_card;                     // CompanyCardOut: il codice (o l'ID) della scheda del committente che vale
    Code place;                                  // PassageCount: il luogo; HomeChanged, PlaceChanged: il luogo del legame che non torna
    int count_confirmed = 0, count_now = 0;      // PassageCount: le volte nella versione confermata e in quella in vigore
    int occurrence = 0;                          // PassageCount: la volta della regola
    // K-038: la catena (valid e transfer, con il completamento scritto nella regola). La persona e' contata su A fino al trasbordo e, dal
    // K-042, con la parte B che vale anche sulla B dal trasbordo al centro (al ritorno dal centro al trasbordo): linked_rides.
    LinkChain chain = LinkChain::None;
    LinkCardDay b;                               // PartB: la parte B (fault None: vale)
    bool valid_b = false;                        // PartB: la parte B vale quel giorno
    Minutes time_a = 0;                          // chain: l'ora di A al trasbordo (la riga dove scende all'andata, dove sale al ritorno)
    Minutes time_b_transfer = 0, time_b_center = 0;   // valid_b: le ore di B al trasbordo e al luogo della scheda persona
    // valid_b: l'attesa in minuti (andata: B al trasbordo meno A; ritorno: A meno B al trasbordo); negativa = B passa prima di A (K-CTR-246).
    // Una riga della scheda ha un'ora sola: non e' il tempo vero a terra.
    int wait = 0;
    bool chain_complete() const { return chain == LinkChain::OtherCompany || (chain == LinkChain::PartB && valid_b); }
};
LinkDay person_link_day(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Day d);

// --- I giorni delle regole di una voce (kzero lega-persona e conferma-legami) ------------------------------------------------------

// Per ogni regola della voce che conta con il dal "from" nella scheda persona c (p ha gia' la voce): i giorni dal "from" alla fine della voce e
// delle versioni della scheda persona in cui la persona viaggia con noi (o da decidere) e la regola e' quella del giorno. Il comando rifiuta
// una regola senza nessun giorno valido (mandato, 1b: "solo se non ha NESSUN giorno valido"); gli altri giorni hanno i loro avvisi.
struct LinkRuleDays {
    int valid = 0;                    // i giorni in cui il legame conta
    int transfer = 0;                 // di cui fino a (o da) un punto di trasbordo: da completare
    std::optional<Day> first_valid;
    int not_valid = 0;                // i giorni in cui la persona viaggia con noi e il legame non conta
    std::optional<Day> first_fault_day;
    LinkDay first_fault;              // il primo di quei giorni (i puntatori valgono finche' vale p)
    // K-038: con il completamento scritto, dei giorni validi e da completare: con la catena che vale (B valida, o l'altra ditta), con B che
    // non vale, con B che passa prima di A (K-CTR-246, contati anche tra quelli che valgono).
    int chain_valid = 0, chain_b_not_valid = 0, chain_b_before = 0;
    std::optional<Day> first_chain_valid, first_b_fault_day;
    LinkDay first_b_fault;            // il primo giorno con B che non vale
};
std::vector<LinkRuleDays> link_entry_days(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Day from);

// --- Le persone legate a bordo (confronto e posti) ----------------------------------------------------------------------------------

// Le persone legate a bordo di ogni versione di scheda servizio, giorno per giorno, nei giorni di range: solo i legami validi (anche nei
// giorni da decidere e in quelli bloccati: il lato prudente). In ordine di persona, poi di riga. Una persona con due legami uguali (stessa
// versione e stesse righe) una volta sola.
// K-042: con la catena e la parte B che vale quel giorno (anche con la B prima della A, K-CTR-246) la persona e' anche sulla versione della
// B, dalla riga dove sale alla riga dove scende: all'andata dal trasbordo al centro, al ritorno dal centro al trasbordo; mai prima del
// trasbordo ne' dopo il centro. Mai con l'altra ditta, con la parte B che non vale o con il legame da completare.
using LinkedRides = std::map<std::pair<const CardVersion*, Day>, std::vector<LinkedRide>>;
LinkedRides linked_rides(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range);

// K-042: la catena di una persona in un giorno, per la coincidenza dei posti (la regola contro il doppio, DECISIONI.md K-042). Le catene di un
// giorno vengono dagli stessi legami validi di linked_rides (una sola chiamata di person_link_day per scheda persona e giorno).
struct LinkedChain {
    Code person;                         // la persona di oggi
    Code card;                           // la scheda persona
    const CardVersion* a = nullptr;      // la versione in vigore della scheda A
    std::size_t a_row = 0;               // la riga di A al trasbordo: all'andata dove la persona scende, al ritorno dove sale
    bool other_company = false;          // prosegue (andata) o arriva (ritorno) con un'altra ditta
    const CardVersion* b = nullptr;      // la parte B che vale quel giorno: la versione in vigore della B (nullptr: nessuna)
    std::size_t b_row = 0;               // b: la riga di B al trasbordo: all'andata dove la persona sale, al ritorno dove scende
    int wait = 0;                        // b: l'attesa (negativa: la B passa prima della A, K-CTR-246)
    // La catena e' completa per la coincidenza: l'altra ditta, o la parte B che vale con l'attesa 0 o piu' (con K-CTR-246 la coincidenza e'
    // quella di oggi, salvo quando sceglie proprio la sua B).
    bool complete_for_coincidence() const { return other_company || (b && wait >= 0); }
};
using LinkedChains = std::map<Day, std::vector<LinkedChain>>;
struct LinkedOnBoard {
    LinkedRides rides;
    LinkedChains chains;   // per giorno, in ordine di persona, scheda persona
};
LinkedOnBoard linked_on_board(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range);

// --- La proposta --------------------------------------------------------------------------------------------------------------------

struct LinkCandidate {
    const ServiceCard* card = nullptr;
    const CardVersion* version = nullptr;
    LinkPassage board, alight;
    std::size_t board_row = 0, alight_row = 0;
    bool transfer = false, verbal = false;   // fino a (o da) un punto di trasbordo autorizzato: da completare
    std::optional<Minutes> time;             // l'ora della riga al luogo della persona (andata: dove scende; ritorno: dove sale)
    std::optional<Minutes> distance;         // la distanza dall'orario della persona (nessuna: senza ora confrontabile)
    bool same(const LinkCandidate& o) const {
        return card == o.card && board_row == o.board_row && alight_row == o.alight_row;
    }
};
// K-038: una scheda B candidata per completare una regola (la catena A -> B): all'andata passa dal trasbordo di A all'ora di A o dopo e poi dal
// luogo della scheda persona; al ritorno passa dal luogo della scheda persona e poi dal trasbordo di A all'ora di A o prima. Mai una B che
// passa prima di A, mai una B che passa dal centro prima del trasbordo (andata) o dopo (ritorno).
struct LinkChainCandidate {
    const ServiceCard* card = nullptr;
    const CardVersion* version = nullptr;
    LinkPassage board, alight;
    std::size_t board_row = 0, alight_row = 0;
    Minutes time_transfer = 0, time_center = 0;   // le ore di B al trasbordo e al luogo della scheda persona
    int wait = 0;                                 // l'attesa in minuti (0 o piu')
    std::optional<Minutes> distance;              // la distanza dall'orario della persona al centro (nessuna: senza orario)
};
// Perche' un giorno della settimana non ha proposta (oltre ai candidati che mancano).
enum class LinkBlock { None, NoHome, Undecided, TextSide };
// Forse la stessa casa con due codici (K-CTR-243): una scheda che passa da un luogo privato porta a porta che non e' la casa ne' il punto di
// nessuno, e poi dal luogo della persona (all'andata; prima al ritorno).
struct LinkSameHome {
    const ServiceCard* card = nullptr;
    const CardVersion* version = nullptr;
    Code place;
    int occurrence = 1;
};
struct LinkDayProposal {
    Weekday weekday = Weekday::Monday;
    Day day = 0;                              // il primo giorno di quel giorno della settimana dal --dal, nella versione
    bool undecided = false;                   // chi fa il viaggio e' da decidere
    std::optional<Minutes> person_time;       // l'orario della persona (quello della ditta se confermato o cambiato, se no del committente)
    LinkBlock block = LinkBlock::None;
    Code home_place, center_place;            // il luogo del lato della casa (casa o punto) e quello della scheda persona
    bool home_is_home = false;                // il lato della casa e' la casa (non un punto)
    std::vector<LinkCandidate> candidates;    // in ordine: per distanza, poi quelli senza ora; poi scheda e righe
    std::vector<LinkSameHome> same_home;      // senza candidati: forse la stessa casa con due codici
    // K-038: la proposta del completamento (LinkProposal::to_complete). La regola da completare quel giorno della settimana (day: il primo
    // giorno dal --dal in cui il legame vale ed e' da completare), l'ora di A al trasbordo, il trasbordo, le schede B in ordine: attesa piu'
    // corta, poi vicinanza all'orario della persona al centro (senza orario dopo), poi codice della scheda e righe. Nessuna esclusa.
    const PersonLinkRule* chain_rule = nullptr;
    Minutes time_a = 0;
    Code transfer_place;
    bool verbal = false;                      // il trasbordo e' autorizzato solo a voce
    std::vector<LinkChainCandidate> chain;
};
enum class LinkProposalReason { None, NoVersion, NoOurTrips };
struct LinkProposal {
    const PersonCard* card = nullptr;
    const PersonCardVersion* version = nullptr;   // la versione in vigore il --dal
    Code person;
    LinkProposalReason reason = LinkProposalReason::None;
    bool has_link = false;                    // ha gia' una voce con regole il --dal (si propone solo con "tutti")
    // K-038: la voce in vigore il --dal ha una regola da completare (la scheda A finisce, o comincia, a un punto di trasbordo autorizzato, nessun
    // completamento scritto) che vale in qualche giorno: si propone anche senza "tutti", e la proposta e' il completamento (D5). Le regole
    // pronte (ready) sono quelle della voce con la scheda B (i giorni con una B sola).
    bool to_complete = false;
    std::vector<LinkDayProposal> days;        // i giorni della settimana della versione in cui la persona viaggia con noi (o da decidere)
    std::vector<PersonLinkRule> ready;        // le regole pronte: i giorni con un candidato solo (i giorni sempre scritti)
};
// Le schede persona del filtro (card_filter: una scheda; person_filter: le schede della persona e di quelle unite a lei; vuoti: tutte), con
// il --dal "from". Senza filtro solo le schede con viaggi nostri e senza voce con regole il --dal (con "all" anche quelle con il legame).
// Non scrive niente.
std::vector<LinkProposal> propose_links(const Package& p, const Index& idx, Day from, const Code& card_filter, const Code& person_filter, bool all);
// I candidati di un giorno della settimana per la scheda persona c (la versione v, il primo giorno "day"): servono anche a kzero
// conferma-legami (la riga deve essere ancora un candidato) e a K-CTR-243.
LinkDayProposal link_day_proposal(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, const PersonCardVersion& v,
                                  Weekday w, Day day);

// --- I valori dall'ingresso standard (kzero lega-persona, conferma-legami) -------------------------------------------------------------
// Una riga per valore, mai come argomenti; le righe arrivano gia' pulite e nei limiti (lo fa l'API, che le legge).
// - lega-persona: "regola: <scheda> / <luogo> [/ <volta>] -> <luogo> [/ <volta>] [/ <giorni>]" (una riga per regola), oppure "nessuno";
// - conferma-legami: "<SP>: <scheda> / <luogo> / <volta> -> <luogo> / <volta> [/ <giorni>]" (le righe pronte di kzero proponi-legami).
// La scheda e' il codice del registro o l'ID (o il codice di una scheda della ditta); i luoghi i codici; i giorni nomi della settimana
// separati da virgole.
enum class LinkLinesMode { Link, Confirm };
// K-038: la parte B scritta nella coda "/ scheda b: <scheda> / <luogo> [/ volta] -> <luogo> [/ volta]" (senza giorni: quelli della regola).
struct LinkLinePartB {
    std::string card;            // codice o ID della scheda servizio, com'e' scritto
    LinkPassage board, alight;
    bool board_occurrence = false, alight_occurrence = false;
};
struct LinkLine {
    Code person_card;            // conferma: la scheda persona
    std::string card;            // codice o ID della scheda servizio, com'e' scritto
    LinkPassage board, alight;
    bool board_occurrence = false, alight_occurrence = false;   // la volta e' scritta
    std::optional<Weekdays> days;
    int line = 0;                // da 1
    // K-038: il completamento, in una coda dopo la parte A che comincia (dopo una "/") con "scheda b:" o "altra ditta" ("altra ditta: AZ-1").
    // Si cerca dopo la prima "/": l'ID della scheda A, un testo libero, sta prima; gli altri pezzi della parte A sono codici, volte e giorni.
    std::optional<LinkLinePartB> part_b;
    bool other_company = false;
    std::optional<Code> company;
    bool both = false;           // scheda b e altra ditta insieme (il comando rifiuta: K-ERR-074)
    bool completed() const { return part_b.has_value() || other_company; }
};
enum class LinkLinesFault {
    None,
    UnknownField,       // una riga che non e' di quel comando
    Syntax,             // le parti non si leggono (scheda / luogo [/ volta] -> luogo [/ volta] [/ giorni])
    Day,                // un giorno della settimana che non esiste
    Number,             // la volta non e' un numero da 1 a 99
    Missing,            // nessuna regola (e nemmeno "nessuno")
    NobodyWithRules,    // "nessuno" insieme a delle regole
};
struct LinkLines {
    std::vector<LinkLine> rules;
    bool nobody = false;
    LinkLinesFault fault = LinkLinesFault::None;
    int line = 0;
};
LinkLines parse_link_lines(const std::vector<std::string>& lines, LinkLinesMode mode);

// --- K-035: la finestra del centro sull'ora della scheda servizio del legame -------------------------------------------------------

// L'esito di un giorno, nell'ordine (vale il primo; DECISIONI.md, K-035): da completare, luogo diverso, uguale, ritorno con l'orario fisso,
// finestra non controllabile, fuori dal bordo duro, dentro, coperto da una deroga, fuori dalla regola (senza deroga, o dopo la sua fine).
enum class LinkWindowOutcome {
    None,          // il legame non conta quel giorno: nessun esito
    ToComplete,    // da completare (fino a, o da, un punto di trasbordo, K-CTR-241): l'ora al centro non e' sulla scheda
    OtherPlace,    // la riga non e' nel luogo che conta della scheda persona, o quel luogo non e' riconosciuto (solo nei giorni bloccati)
    Same,          // l'ora della scheda e' l'orario della persona: lo controlla gia' il K-032, niente in piu'
    FixedReturn,   // ritorno con l'orario fisso (terapie): l'ora della riga e' quando arriva il mezzo, non quando la persona parte
    Uncheckable,   // la finestra non si controlla (i casi di K-CTR-225: window_uncheckable)
    OutsideHard,   // fuori dal bordo duro (prima dell'apertura o dopo la chiusura): K-CTR-219 variante 2, nessuna deroga lo ammette
    Inside,        // dentro la regola (accordi e orari autorizzati compresi; senza regola, dentro il bordo duro)
    Derogated,     // fuori dalla regola, coperto da una deroga valida quel giorno (dato particolare)
    OutsideRule,   // fuori dalla regola senza deroga: K-CTR-220 variante 2; dopo la fine di una deroga (derogation): variante 3
};
// K-038: perche' un giorno da completare con il completamento scritto non si controlla (finestre K-035 e ora diversa K-037; mai "dentro").
// Dal K-039 la catena con la scheda B che vale si controlla sulla B (link_time_card): restano non controllabili soltanto questi.
enum class LinkChainReason {
    None,           // nessun completamento: da completare
    OtherCompany,   // la persona prosegue (andata) o arriva (ritorno) con un'altra ditta
    PartBNotValid,  // la parte B non vale quel giorno (K-CTR-238 varianti 8 ... 14, K-CTR-239 varianti 3 ... 5)
};
// K-039: la scheda e il passaggio dell'ora del giorno (una sola strada: le finestre, l'ora diversa e la sua chiave, il visto, kzero
// orario-visto e kzero legami-persona). Senza trasbordo la scheda A del legame, con la catena sulla scheda B che vale la scheda B; il passaggio
// e' dove la persona scende all'andata, dove sale al ritorno.
struct LinkTimeCard {
    const ServiceCard* card = nullptr;           // la scheda del registro
    const CardVersion* card_version = nullptr;   // la versione in vigore quel giorno
    std::size_t row = 0;                         // la riga del passaggio nella versione in vigore
    std::string card_id;                         // l'ID della scheda come lo scrive il legame (il visto lo scrive cosi')
    LinkPassage passage;                         // il passaggio come lo scrive il legame (luogo e volta)
    bool part_b = false;                         // e' la scheda B della catena
};
// Nessun valore: il legame non vale quel giorno, e' da completare, la persona prosegue (arriva) con un'altra ditta, la parte B non vale.
std::optional<LinkTimeCard> link_time_card(const LinkDay& ld);
struct LinkWindow {
    LinkWindowOutcome outcome = LinkWindowOutcome::None;
    std::optional<Minutes> card_time;     // l'ora della riga della scheda servizio (andata: dove la persona scende; ritorno: dove sale);
                                          // da completare: nessuna
    std::optional<Minutes> person_time;   // l'orario della persona quel giorno
    bool company_time = false;            // l'orario della persona e' quello della ditta (confermato o cambiato); se no il provvisorio
    WindowUncheckable window_uncheckable = WindowUncheckable::None;   // Uncheckable: la variante di K-CTR-225
    const PersonDerogation* derogation = nullptr;   // Derogated: la deroga che copre; OutsideRule: la deroga finita prima (variante 3)
    // K-038, ToComplete: con il completamento scritto, perche' non si controlla (l'altra ditta; la parte B che non vale quel giorno). None:
    // nessun completamento (da completare). Con la scheda B che vale l'esito e' quello della riga di B (K-039, link_time_card).
    LinkChainReason chain = LinkChainReason::None;
};
// L'esito del giorno d per il legame del giorno ld della scheda persona c (ld da person_link_day dello stesso giorno). Una sola regola per
// kzero controlla e kzero legami-persona: mai due conti diversi. Le deroghe che l'utente non puo' leggere non contano (chi giudica con le
// deroghe chiede i dati particolari).
LinkWindow link_window_on(const Package& p, const Index& idx, const PersonCard& c, const LinkDay& ld, Day d);

// --- K-037: l'ora della scheda servizio del legame e l'orario della ditta ("ora diversa") ------------------------------------------

// L'esito "ora" di un giorno, nell'ordine (vale il primo; DECISIONI.md, K-037): da completare, luogo diverso, orario provvisorio, uguale,
// ritorno con l'orario fisso, diversa (K-CTR-245). Solo dalle due ore e dagli esiti che non dipendono dalle deroghe; i casi di K-CTR-225, il
// bordo duro, la regola e le deroghe non entrano: li' si confrontano le due ore e basta. Nessuna tolleranza: un minuto e' diverso.
enum class LinkTimeOutcome {
    None,          // il legame non conta quel giorno: nessun esito
    ToComplete,    // non controllabile: da completare (fino a, o da, un punto di trasbordo): l'ora al centro non e' sulla scheda
    OtherPlace,    // non controllabile: la riga non e' nel luogo che conta della scheda persona, o quel luogo non e' riconosciuto
    Provisional,   // l'orario della persona quel giorno non e' della ditta (provvisorio del committente): nessun confronto
    Same,          // l'ora della scheda e' l'orario della ditta
    FixedReturn,   // non controllabile: ritorno con l'orario fisso (l'ora della riga e' quando arriva il mezzo)
    Different,     // l'ora della scheda e' diversa dall'orario della ditta: K-CTR-245
    // K-038: non controllabili, al posto di ToComplete quando il completamento e' scritto (LinkWindow::chain). Dal K-039 la catena con la scheda
    // B che vale ha gli esiti della riga di B.
    OtherCompany,   // prosegue con un'altra ditta (andata), arriva da un'altra ditta (ritorno)
    PartBNotValid,  // la parte B non vale quel giorno
};
// Una sola regola per kzero controlla, kzero legami-persona e il visto sull'ora: mai due conti diversi. Legge di w soltanto l'esito (per da
// completare, luogo diverso e ritorno con l'orario fisso), l'ora della scheda, l'orario della persona e se e' della ditta.
LinkTimeOutcome link_time_outcome(const LinkWindow& w);

// --- K-037: il visto sull'ora ----------------------------------------------------------------------------------------------------

// Il giorno d (ld e lw di quel giorno) ha l'ora diversa con gli stessi valori della voce s: il legame vale, l'esito "ora" e' diversa, e sono
// uguali la scheda dell'ora (link_time_card: come la scrive il legame, senza la versione; con la catena la scheda B), il suo passaggio (luogo e
// volta), l'ora della scheda e l'orario della ditta. La voce non dice se la scheda era la A o la B (D4 dell'arbitro del K-039).
bool time_seen_matches(const PersonTimeSeen& s, const LinkDay& ld, const LinkWindow& lw);
// Come finisce una voce (DECISIONI.md, K-037). Al primo cambio: il primo giorno di quel giorno della settimana, dal suo dal, in cui il legame
// vale e non ha l'ora diversa con gli stessi valori (anche prima del periodo del pacchetto); da li' non vale piu', anche se i valori tornano.
// I giorni senza legame valido si saltano: non chiudono e non coprono; cosi' anche i giorni in cui la parte B della catena non vale (D2 del K-039).
// L'altra ditta e' un cambio: chiude. Una voce dello stesso giorno della settimana con un dal piu' recente la
// chiude dal suo dal (togliendo quella, la voce di prima torna, ma solo se non era gia' finita). Una scheda servizio che non e' piu' nel
// registro (il pacchetto intero) la fa finire senza data (D1 dell'arbitro): non e' un errore.
enum class TimeSeenEnd { None, Changed, CardGone };
struct TimeSeenState {
    const PersonTimeSeen* seen = nullptr;
    TimeSeenEnd end = TimeSeenEnd::None;
    std::optional<Day> end_day;                            // Changed: il primo giorno senza gli stessi valori
    LinkTimeOutcome end_outcome = LinkTimeOutcome::None;   // Changed: l'esito "ora" di quel giorno (Different: con altri valori)
    std::optional<Day> closed_from;                        // il dal della voce dopo dello stesso giorno della settimana
    // La voce vale il giorno d: dal suo dal, nel suo giorno della settimana, prima della fine e della voce dopo.
    bool valid_on(Day d) const;
};
// Lo stato di ogni voce dei visti della scheda persona c, nell'ordine dei visti. Si guarda fino all'ultimo giorno delle versioni della scheda
// persona (dopo non ci sono viaggi).
std::vector<TimeSeenState> time_seen_states(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c);
// La voce del giorno d: quella del suo giorno della settimana con il dal piu' recente non dopo d (nullptr: nessuna). Puo' essere finita:
// valid_on lo dice.
const TimeSeenState* time_seen_on(const std::vector<TimeSeenState>& states, Day d);
// K-CTR-245 tace il giorno d (ld e lw di quel giorno): la voce del giorno vale e ha gli stessi valori. Una sola regola per kzero controlla e
// kzero legami-persona.
bool time_seen_silences(const std::vector<TimeSeenState>& states, const LinkDay& ld, const LinkWindow& lw, Day d);
// Il primo giorno da from in poi, del giorno della settimana w, in cui il legame vale (kzero orario-visto: le ore del visto vengono da li'),
// fino all'ultimo giorno delle versioni della scheda persona; nessuno: nullopt.
struct LinkTimeDay {
    Day day = 0;
    LinkDay ld;
    LinkWindow lw;
    LinkTimeOutcome outcome = LinkTimeOutcome::None;
};
std::optional<LinkTimeDay> first_link_time_day(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Weekday w,
                                               Day from);
// Il primo giorno da from in poi, del giorno della settimana w, con l'ora diversa (nessuno: nullopt).
std::optional<LinkTimeDay> first_different_day(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Weekday w,
                                               Day from);

// --- L'attesa massima al trasbordo della catena (K-041) -----------------------------------------------------------------------------
// I limiti dell'attesa al trasbordo per una scheda utente (scheda persona): il massimo del committente e' il parametro del regolamento del
// contratto della SCHEDA UTENTE (come le finestre dei centri, trip_window), quello della ditta il campo dell'azienda dello stesso contratto;
// mai il contratto della scheda A ne' quello della B. Contratto o regolamento che non ci sono: nessun limite del committente; azienda senza il
// campo: nessun limite della ditta. Tutti e due dati comuni. Una regola sola per kzero controlla, kzero confronta-schede, i problemi dei
// comandi che scrivono e kzero legami-persona.
struct TransferWaitLimits {
    const Contract* contract = nullptr;       // il contratto della scheda utente
    const Regulation* regulation = nullptr;   // il suo regolamento (anche senza il parametro)
    const ValueRule* client = nullptr;        // il massimo del committente (nullptr: nessuno)
    std::optional<int> company;               // il massimo della ditta (nullopt: nessuno)
    // La fonte del massimo del committente: il documento (quello del parametro o, senza, quello del regolamento) e il punto.
    std::string client_source() const;
};
TransferWaitLimits transfer_wait_limits(const Index& idx, const PersonCard& c);
// Quale massimo l'attesa supera, sempre "oltre" (strettamente piu' grande: uguale va bene, anche 0 con il massimo 0). Con l'attesa negativa
// (la scheda B prima della A: K-CTR-246) nessuno. Oltre il massimo del committente: il committente, anche se e' oltre anche quello della
// ditta; se no, oltre quello della ditta: la ditta. Un massimo della ditta piu' largo di quello del committente non allarga niente e non da'
// avvisi (il mandato K-041).
enum class TransferWaitOver { None, Client, Company };
TransferWaitOver transfer_wait_over(const TransferWaitLimits& l, int wait);

// --- Controlli (kzero controlla) ---------------------------------------------------------------------------------------------------
// K-CTR-214 (variante 15: legami incoerenti) e, nel periodo del pacchetto, K-CTR-238 ... 248 (check_person_link_days) e le finestre e l'ora
// della scheda legata (check_link_windows: K-CTR-219, 220 e 245).
void check_person_links(const Package& p, const Index& idx, std::vector<Problem>& out);
// K-035: K-CTR-219 variante 2 e K-CTR-220 varianti 2 e 3 nei giorni di range, per scheda persona e scheda servizio (K-039: con la catena
// sulla scheda B, K-CTR-219 variante 3 e K-CTR-220 varianti 4 e 5). In kzero controlla e nei problemi dei comandi che scrivono le schede
// persona (dentro check_person_links); kzero confronta-schede e i posti non cambiano (D3 dell'arbitro). K-037: K-CTR-245 (variante 0 andata,
// 1 ritorno; 2 e 3 sulla scheda B) per scheda persona, scheda servizio, passaggio e coppia di ore (D4 dell'arbitro), indipendente dagli altri:
// nessuno spegne l'altro.
void check_link_windows(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range, std::vector<Problem>& out);
// K-CTR-238 ... 244, 246, 247 e (K-041) 248 nei giorni di range (anche per kzero confronta-schede). only_card (codice o ID): solo i problemi
// dei legami su quella scheda come scheda A (238, 239, 241, 242, 246, 247, 248); vuoto = tutti.
void check_person_link_days(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range, const std::string& only_card,
                            std::vector<Problem>& out);

}  // namespace kzero
