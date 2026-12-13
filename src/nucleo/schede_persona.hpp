#pragma once
// K-Zero - schede persona (K-031): la domanda di trasporto di una persona, letta dal file del committente con un profilo o scritta a
// mano; le versioni (come le schede dei giri: i giorni prima della data scelta non cambiano mai); le persone (mai unite per nome senza
// la conferma di una persona); le scelte della ditta per giorno della settimana (orario confermato o cambiato, chi fa il viaggio), fuori
// dalle versioni; le sospensioni; l'eccezione alla consegna di base. Nessun testo: i problemi hanno il loro codice (catalogo dell'API).
//
// Regole (docs/formato-dati.md, "schede_persona.json"; DECISIONI.md, K-031):
// - una scheda e' un verso: andata (il centro nell'arrivo, la casa nella partenza) o ritorno; la casa e' il lato vuoto (o una parola del
//   profilo), il suo indirizzo nelle colonne dell'indirizzo di quel lato; le Note non si leggono mai;
// - una cella vuota (anche un testo vuoto) e' "non scritto", mai falso e mai 0;
// - un file con poche schede non toglie mai le altre: togliere e' solo a mano;
// - la scheda si riconosce dal committente, dal Numero e dall'anno; mai dal nome;
// - una scheda nuova fa nascere una persona nuova, a meno che una persona dica che e' la stessa (--stessa-persona, kzero stessa-persona);
//   stesso nome o "forse la stessa" sono solo avvisi;
// - l'orario del committente si mostra sempre; quello della ditta ha lo stato (provvisorio, confermato, cambiato); una scelta ricorda
//   l'orario del committente di quel momento e una lettura nuova non la cancella mai;
// - chi fa il viaggio: dal file con la regola del profilo (nessuna ditta: quello che dice il profilo; una ditta sola: la nostra o
//   un'altra; piu' ditte: da decidere, anche se una e' la nostra), poi le scelte a mano;
// - la consegna di base e' a un responsabile; un'eccezione vale solo nel suo periodo, con il documento.

#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "finestre.hpp"
#include "pacchetto.hpp"

namespace kzero {

// --- Il foglio del committente, come lo vede chi lo guarda (dall'API: le caselle unite gia' applicate) ------------------------

struct PersonSheetCell {
    enum class Kind { Text, Number, Bool, Unreadable } kind = Kind::Text;
    std::string text;   // come nel file (un numero come scritto, es. "46279", "36526.375"; un vero/falso "1" o "0")
};
struct PersonSheet {
    bool has_titles = true;   // il foglio ha le righe dei titoli
    // Per colonna (0 = A): il titolo sopra e quello sotto (con una riga sola, sotto e' vuoto), come si vedono.
    std::vector<std::pair<std::string, std::string>> titles;
    struct Row {
        int number = 0;                                    // da 1, come nel file
        std::vector<std::optional<PersonSheetCell>> cells;   // per colonna, come si vedono (vuota = nessun valore)
    };
    std::vector<Row> rows;   // dopo i titoli, solo le righe con almeno un valore loro (non solo quello di una casella unita)
    bool date1904 = false;
};

// --- La lettura con il profilo -------------------------------------------------------------------------------------------

enum class PersonTitleFault { None, NoTitles, Missing, Repeated };
// Perche' una riga si ferma (K-CTR-205, la variante e' il numero).
enum class PersonRowFault {
    None = -1,
    Unreadable = 0,       // una cella con un errore di Excel o troppo lunga, in una colonna che serve
    NumberMissing,        // il Numero vuoto
    YearBad,              // l'anno vuoto o scritto male
    PersonMissing,        // la persona vuota
    DateBad,              // Dal o Al vuoti o scritti male
    PeriodReversed,       // Al prima di Dal
    PeriodOutsideYear,    // il periodo fuori dagli anni della scheda
    DirectionUnknown,     // non si capisce il verso: la casa da tutti e due i lati, o da nessuno
    TimeBad,              // un'ora scritta male
    TimeWithDate,         // un'ora con una data diversa dalla data finta del profilo
    ReferenceMissing,     // un giorno con un'ora, ma non quella di riferimento (l'arrivo all'andata, la partenza al ritorno)
    NoDays,               // nessun giorno con un'ora
    BoolBad,              // una casella si/no con un valore che non e' vero/falso ne' una parola del profilo
    CompaniesBad,         // un testo vuoto tra due separatori delle ditte
    NumberRepeated,       // lo stesso Numero (con lo stesso anno) su piu' righe del file
    ContractDiffers,      // la scheda c'e' gia' con un altro contratto
    ChoiceMissing,        // il Dal e' prima della presa in carico: serve una scelta (--validita), il programma non sceglie
    ChoiceBeforeStart,    // la data scelta e' prima del Dal
    ChoiceAfterEnd,       // la data scelta e' dopo l'Al
    VersionWithoutDays,   // la versione (o quella di prima, accorciata) non avrebbe nessun giorno
    SamePersonStopped,    // --stessa-persona rimanda a una scheda del file che si e' fermata
};
struct PersonRowRead {
    int row = 0;
    std::string number;   // il Numero come nel file (senza ".0")
    int year = 0;         // il primo anno
    std::string name;     // la persona come nel file, pulita dagli spazi (personale)
    PersonCardContent content;
    PersonRowFault fault = PersonRowFault::None;
    int column = 0;       // la colonna della cella che ferma la riga (da 1; 0 = nessuna)
    std::string column_title;   // il suo titolo nel profilo (es. "Dal", "Lunedi' / Arrivo")
    bool departure_text = false, arrival_text = false;   // un lato non riconosciuto, rimasto testo (K-CTR-213)
};
struct PersonCardsRead {
    PersonTitleFault fault = PersonTitleFault::None;
    std::string fault_title;
    std::vector<PersonRowRead> rows;
};
// Legge le righe con il profilo. company: la nostra ditta (l'azienda del contratto della lettura).
PersonCardsRead read_person_cards(const PersonSheet& sheet, const PersonProfile& profile, const Package& p, const Code& company);

// Chi fa i viaggi secondo le ditte scritte (la regola del profilo; senza profilo, nessuna ditta = da decidere). Una regola sola.
PersonWho person_who_from(const std::vector<PersonCompany>& companies, const Code& company, TripWho without);

// Le ore di Excel: un numero di data e ora (si prende la frazione del giorno, arrotondata al minuto; la parte della data deve essere
// 0 o la data finta, se il profilo la scrive) oppure un testo "H<sep>MM". Nessun valore: scritta male; date_ok falso: un'altra data.
struct PersonTimeRead {
    std::optional<Minutes> time;
    bool other_date = false;
};
PersonTimeRead person_time(const PersonSheetCell& c, const std::string& sep, std::optional<Day> fake_date, bool date1904);

// --- La lettura nel pacchetto ----------------------------------------------------------------------------------------------

struct PersonDateChoice {
    enum class Kind { None, Activation, TakenInCharge, Date } kind = Kind::None;
    Day date = 0;
};
struct PersonReading {
    Code contract, company, client, profile;
    Day taken = 0;                 // la presa in carico (--data)
    std::string reference;
    Code user;
    PersonDateChoice file_choice;                          // --validita
    std::map<std::string, PersonDateChoice> by_number;     // --validita-scheda, per Numero
    std::map<std::string, std::string> same_person;        // --stessa-persona: Numero -> Numero del file o PT-000001
};
struct PersonCardOutcome {
    enum class Kind { New, NewVersion, Same, ManualKept, Stopped } kind = Kind::Stopped;
    int row = 0;
    std::string number;
    Code card;
    int version = 0;
    DateRange valid;
    Code person;
    bool new_person = false;
    bool choice_unused = false;   // una scelta --validita-scheda per una scheda uguale: non serviva
    PersonRowFault fault = PersonRowFault::None;
    std::vector<std::string> changes;   // NewVersion: cosa cambia (periodo, verso, partenza, arrivo, orari, ditte, chi, rinnovo, dati_particolari)
    std::vector<int> removed;           // NewVersion: le versioni tolte (cominciavano dalla data scelta in poi)
};
enum class SamePersonFault {
    None,
    KeyNotInFile,     // il Numero prima di "=" non e' nel file
    KeyNotNew,        // il Numero prima di "=" e' una scheda che c'e' gia': la persona si cambia con kzero stessa-persona
    TargetUnknown,    // dopo "=" un Numero che non e' ne' nel file ne' nel pacchetto, o una persona che non c'e'
    TargetMerged,     // dopo "=" una persona gia' unita a un'altra
    Cycle,            // i Numeri rimandano l'uno all'altro
};
struct PersonCardsMerge {
    std::vector<PersonCard> cards;               // tutte le schede del pacchetto, nuove comprese
    std::vector<TransportedPerson> persons;      // tutte le persone, nuove comprese
    int persons_last = 0, cards_last = 0;
    std::vector<PersonCardOutcome> outcomes;     // nell'ordine del file
    std::vector<Problem> problems;               // K-CTR-205, 210, 213, 215, 216 (posizione: la riga del file)
    SamePersonFault same_fault = SamePersonFault::None;
    std::string same_detail;
    // K-040: i luoghi ricordati dopo la lettura (l'elenco intero) e quelli delle versioni che la lettura ha tolto, in ordine.
    std::vector<Code> remembered_places, remembered_now;
};
PersonCardsMerge merge_person_cards(const Package& p, const PersonReading& r, const PersonCardsRead& read);

// Due contenuti uguali (quello che conta per una versione nuova; il nome della persona no).
bool same_person_content(const PersonCardContent& a, const PersonCardContent& b);
// Cosa cambia tra due contenuti (nomi dei campi, nell'ordine fisso; "dati_particolari" per attrezzato, accompagnatore e tipo).
std::vector<std::string> person_content_changes(const PersonCardContent& a, const PersonCardContent& b);
// La versione ha almeno un giorno nel periodo (un giorno della settimana con un'ora).
bool person_version_has_days(const PersonCardContent& c, DateRange range);

// Il codice nuovo di una persona o di una scheda (PT-000001, SP-000001): dopo l'ultimo numero, saltando un codice gia' usato da un
// qualunque elemento del pacchetto.
Code next_person_code(const Package& p, int& last, const std::string& prefix);

// --- I luoghi ricordati delle schede utente (K-040) ------------------------------------------------------------------------------
// Un luogo privato porta a porta che una scheda utente ha usato e non usa piu' resta legato per sempre (l'indirizzo si vede solo con i dati
// personali e particolari insieme; riservatezza.hpp, LegameSensibile): il lato (partenza o arrivo di tipo luogo) di una versione che se ne
// va, sostituita (lettura, cambia-scheda-persona) o tolta (togli-scheda-persona, con e senza --tutte), e i luoghi dei legami (A e parte B,
// tutta la storia) cancellati con la loro scheda. L'elenco (schede_persona.json versione 7, "luoghi_ricordati") si allunga soltanto, in
// ordine e senza doppioni: K-Zero non toglie mai un codice, nemmeno quando il luogo torna in una versione presente, e non cancella mai il
// luogo (lo decide la ditta, a mano). Mai un luogo pubblico, mai un ricovero (private_door_to_door). Le strade passano tutte da qui:
// add_person_version, remove_person_card e remember_link_places.
class RememberedPlaces {
public:
    // L'elenco del pacchetto (p.remembered_places) e i suoi luoghi privati porta a porta.
    explicit RememberedPlaces(const Package& p);
    // Ricorda il luogo se e' un luogo privato porta a porta del pacchetto (anche se e' gia' nell'elenco o se una versione presente lo usa).
    void place(const Code& c);
    // I due lati di una versione che se ne va.
    void sides(const PersonCardVersion& v);
    // L'elenco intero, in ordine.
    std::vector<Code> codes() const { return {codes_.begin(), codes_.end()}; }
    // I luoghi ricordati da questa operazione (anche quelli gia' nell'elenco), in ordine: per l'uscita.
    std::vector<Code> now() const { return {now_.begin(), now_.end()}; }

private:
    std::set<Code> private_, codes_, now_;
};
// I luoghi dei legami della scheda (tutta la storia: le voci sostituite e tolte comprese; A e parte B, sale e scende), prima di cancellarli
// con la scheda che se ne va.
void remember_link_places(RememberedPlaces& r, const std::vector<PersonLinks>& links, const Code& card);

// --- Le versioni (una regola sola per il file e per le modifiche a mano) --------------------------------------------------------

// La versione con quel contenuto, da r.from a r.to, avrebbe almeno un giorno, e la versione di prima della scheda (c, se c'e'), accorciata
// al giorno prima, anche.
bool person_version_fits(const PersonCard* c, const PersonCardContent& k, DateRange r);
// Aggiunge la versione v (valida da v.valid.from): le versioni dalla sua data in poi si tolgono, quella che vale il giorno prima finisce il
// giorno prima (e ricorda la fine che aveva); il numero e' dopo tutti quelli gia' dati, anche alle versioni tolte. Restituisce le
// versioni tolte; v.number e v.removed li scrive la funzione. K-040: i luoghi delle versioni tolte vanno nei luoghi ricordati.
std::vector<int> add_person_version(PersonCard& c, PersonCardVersion v, const std::vector<RemovedPersonCardVersions>& removed,
                                    RememberedPlaces& remembered);

// Togliere una scheda scritta per errore: l'ultima versione (quella di prima riprende la sua fine) o tutte (la scheda non c'e' piu'; il
// codice non si da' piu'). Non si toglie da sola un'ultima versione che ne ha tolte altre: si toglie tutta la scheda. K-040: i luoghi delle
// versioni tolte vanno nei luoghi ricordati (quelli dei legami, quando la scheda se ne va, con remember_link_places).
struct PersonCardRemoval {
    bool refused = false;              // l'ultima versione ne ha tolte altre: solo --tutte
    std::vector<int> removed;
    bool card_gone = false;
    int restored_version = 0;          // la versione che riprende la sua fine (0: nessuna)
    Day restored_to = 0;
};
PersonCardRemoval remove_person_card(std::vector<PersonCard>& cards, std::vector<RemovedPersonCardVersions>& removed, const Code& card, bool all,
                                     const std::string& reference, Day date, RememberedPlaces& remembered);


// --- Le persone ------------------------------------------------------------------------------------------------------------

// Stesso nome (confrontato come i nomi dei luoghi: maiuscole, accenti, punteggiatura, spazi).
bool person_same_name(const std::string& a, const std::string& b);
// "Forse la stessa", regola fissa: le stesse parole in un altro ordine; tutte le parole di un nome nell'altro (almeno due); una sola
// lettera diversa (cambiata, in piu' o in meno) in una sola parola di almeno 4 lettere, le altre uguali e nello stesso ordine. Mai per due
// nomi uguali (quello e' lo stesso nome).
bool person_maybe_same(const std::string& a, const std::string& b);
// Le coppie da avvisare (K-CTR-210): persone non unite, con lo stesso nome (variante 0) o forse la stessa (1), senza la decisione
// "persone diverse". only: se non vuoto, solo le coppie con almeno una di queste persone.
struct PersonPair {
    const TransportedPerson* a = nullptr;
    const TransportedPerson* b = nullptr;
    int variant = 0;
};
std::vector<PersonPair> person_pairs(const std::vector<TransportedPerson>& persons, const std::vector<PersonDecision>& decisions,
                                     const std::vector<Code>& only = {});
// La persona di oggi (seguendo le unioni).
Code person_now(const Package& p, const Code& person);

// --- Il viaggio di un giorno --------------------------------------------------------------------------------------------------

struct PersonTripDay {
    const PersonCardVersion* version = nullptr;
    std::optional<Minutes> client_time;          // l'ora di riferimento del committente (sempre)
    PersonTimeState state = PersonTimeState::Provisional;
    std::optional<Minutes> company_time;         // confermato: l'orario confermato; cambiato: quello della ditta
    const PersonTimeChoice* time_choice = nullptr;
    bool client_changed = false;                 // il committente ha cambiato l'orario dopo la scelta (K-CTR-209 v0)
    PersonWho who;
    const PersonWhoChoice* who_choice = nullptr;
    bool companies_changed = false;              // il committente ha cambiato le ditte dopo la scelta (K-CTR-209 v1)
    const PersonSuspension* suspension = nullptr;   // sospesa quel giorno (per la scheda, la persona o un luogo)
    // K-032: la scuola o il centro del luogo che conta (l'arrivo all'andata, la partenza al ritorno; nullptr: nessuno o piu' di uno) e il
    // suo calendario quel giorno; chiuso per il calendario: nessun viaggio.
    const School* institute = nullptr;
    CalendarCover calendar = CalendarCover::None;
    bool calendar_closed = false;
    // C'e' il viaggio: la versione vale ed e' un giorno della scheda, il calendario non lo toglie, nessuna sospensione lo toglie (la
    // sospensione vince sempre). Tutti i conti passano da qui.
    bool runs() const { return !suspension && !calendar_closed; }
};
// Il viaggio della scheda in quel giorno: nessun valore se nessuna versione vale quel giorno o la versione non ha quel giorno della
// settimana. Il calendario e' quello della scuola o del centro del luogo che conta (scuole.json versione 2); fuori dal suo periodo, o senza,
// il viaggio si conta come senza calendario (K-CTR-226).
std::optional<PersonTripDay> person_trip(const Package& p, const Index& idx, const PersonCard& c, Day d);
// La versione che vale quel giorno.
const PersonCardVersion* person_version_on(const PersonCard& c, Day d);
// La sospensione che vale quel giorno per la scheda (per la scheda, la sua persona o un luogo della versione).
const PersonSuspension* person_suspension_on(const Package& p, const PersonCard& c, const PersonCardVersion& v, Day d);
// L'eccezione di consegna che vale quel giorno per la persona, nel verso della versione e nel luogo dove la persona scende: l'arrivo della
// versione (all'andata il centro o la scuola, un'eccezione con quel luogo; al ritorno la casa, un'eccezione "a casa"). nullptr: la consegna di
// base, a un responsabile. Un'eccezione scritta per un altro luogo non vale mai (K-033, punto 0), nemmeno con un arrivo non riconosciuto.
const DeliveryException* person_delivery_on(const Package& p, const Code& person, const PersonCardVersion& v, Day d);

// --- I valori dall'ingresso standard ----------------------------------------------------------------------------------------
// Una riga per valore, "campo: valore" (docs/formato-dati.md, "Schede persona"); le righe arrivano gia' pulite e nei limiti (l'API).

enum class PersonLinesMode { Card, Name, Times, Who, Suspension, Delivery, Derogation, Home, Address, Point, TimeSeen };
enum class PersonLinesFault { None, UnknownField, RepeatedField, BadValue };
struct PersonDayLine {
    bool all = false;                    // "tutti"
    Weekday day = Weekday::Monday;
    // Card: l'ora di riferimento (vuota con remove)
    std::optional<Minutes> time;
    bool remove = false;                 // Card: "lunedi: no" toglie il giorno
    // Times
    PersonTimeState state = PersonTimeState::Confirmed;
    // Who
    PersonWho who;
    int line = 0;
};
struct PersonLines {
    // Card
    std::optional<std::string> name, number;
    std::optional<int> year;
    std::optional<Day> from, to;
    std::optional<Direction> direction;
    std::optional<PersonSide> departure, arrival;   // casa o un luogo (codice, da controllare)
    std::optional<PersonAddress> address;           // l'indirizzo del lato della casa (righe "via", "via2", "citta", "valle")
    bool renew_set = false;
    std::optional<bool> renew;                      // con renew_set: vuoto = non scritto
    std::optional<std::vector<PersonCompany>> companies;
    std::optional<PersonWho> who;
    bool equipped_set = false, escort_set = false;
    std::optional<bool> equipped, escort;
    std::optional<EscortBy> escort_by;
    std::optional<CardKind> kind;
    std::vector<PersonDayLine> days;   // Card, Times, Who
    // Suspension
    std::optional<SuspensionReason> reason;
    // Delivery
    bool home = false;
    std::optional<Code> place;
    std::optional<std::string> document, authorized_by;   // authorized_by anche per la deroga
    // Derogation (K-032): "giorni: lunedi, mercoledi" (o "tutti": i giorni della scheda), "dalle", "alle", "motivo" (un testo)
    bool all_days = false;
    std::optional<std::vector<Weekday>> weekdays;
    std::optional<Minutes> from_time, to_time;
    std::optional<std::string> motive;   // anche TimeSeen (K-037): "motivo" soltanto, vuoto compreso
    // K-033. Home: "casa: CODICE" o "casa: nessuna", con le righe dell'indirizzo per un codice nuovo. Address: solo le righe dell'indirizzo
    // (a pezzi: una riga vuota toglie il campo). Point: "verso", "giorni" (anche Delivery), "luogo" (un codice), "documento", "autorizzata
    // da", "consegna: responsabile|nessuno", con le righe dell'indirizzo per un luogo nuovo.
    std::optional<Code> home_code;
    bool home_none = false;
    struct AddressLines {
        // Una riga scritta: il valore (vuoto = togliere il campo, solo in Address).
        std::optional<std::string> name, legacy, street, number, hamlet, municipality, postcode, note;
        bool coord_set = false;
        std::optional<Coord> coord;   // con coord_set: vuoto = togliere
        bool any() const {
            return name || legacy || street || number || hamlet || municipality || postcode || note || coord_set;
        }
        // I nomi dei campi scritti, nell'ordine fisso (come in indirizzi_scritti).
        std::vector<std::string> fields() const;
    } address_lines;
    std::optional<bool> delivery_none;   // "consegna: nessuno" (vero) o "responsabile" (falso)
    PersonLinesFault fault = PersonLinesFault::None;
    std::string field;
    int line = 0;
};
PersonLines parse_person_lines(const std::vector<std::string>& lines, PersonLinesMode mode);

// --- Le modifiche a mano ---------------------------------------------------------------------------------------------------------

enum class PersonEditFault {
    None,
    PeriodMissing,      // scheda nuova senza dal o senza al
    PeriodReversed,     // al prima di dal
    PeriodOutsideYear,  // il periodo fuori dagli anni della scheda
    SidesMissing,       // scheda nuova senza partenza o senza arrivo
    SidesBad,           // la casa non e' da un lato solo
    DirectionDiffers,   // il verso scritto non e' quello dei lati (la casa nella partenza: andata)
    DirectionChanged,   // il verso di una scheda non si cambia (e' un'altra scheda)
    PlaceUnknown,       // un luogo che non c'e' nel pacchetto (detail: il codice)
    CompanyUnknown,     // "fa: ditta CODICE" con un'azienda che non c'e' (detail: il codice)
    CompanyOurs,        // "fa: ditta CODICE" con la nostra ditta: si scrive "nostra"
    EscortByAlone,      // "accompagnatore di" senza l'accompagnatore
    NoDays,             // nessun giorno con un'ora
    Unchanged,          // niente cambia
};
struct PersonEdit {
    PersonCardContent content;
    PersonEditFault fault = PersonEditFault::None;
    std::string detail;
};
// Le righe sul contenuto: base = la versione da cui si parte (nullptr: scheda nuova); profile = il profilo della scheda (nullptr: scritta a
// mano: le ditte si riconoscono solo dal codice dell'azienda, nessuna ditta = da decidere); company = la nostra ditta; year = il primo anno
// della scheda (0: non scritto). Le righe dell'indirizzo, se ce n'e' una, scrivono l'indirizzo intero della casa. Il verso viene dai lati
// (la casa nella partenza: andata). Le ditte cambiate senza "fa" rifanno chi fa con la regola del profilo. Nome, numero e anno non sono
// del contenuto (li guarda l'API).
PersonEdit apply_person_lines(const PersonCardContent* base, const PersonLines& l, const Package& p, const Index& idx, const PersonProfile* profile,
                              const Code& company, int year);

// --- Controlli (kzero controlla) ---------------------------------------------------------------------------------------------
// K-CTR-206 (scheda scaduta), 207 (viaggi da decidere), 208 (orari provvisori dei nostri viaggi), 209 (il committente ha cambiato orario o
// ditte dopo la scelta), 210 (stessa persona?), 211 (eccezione di consegna che finisce prima del pacchetto), 212 (nessun viaggio nostro),
// 214 (schede_persona.json incoerente), 217 (scelta su un viaggio che la scheda non ha piu'). Rispetto al periodo del pacchetto: mai
// l'orologio.
void check_person_cards(const Package& p, const Index& idx, std::vector<Problem>& out);

// I giorni della settimana in testo ("lunedi", ...), e il contrario.
const char* person_weekday_name(Weekday w);
std::optional<Weekday> person_weekday_from(const std::string& t);

}  // namespace kzero
