#pragma once
// K-Zero - la casa e il punto della persona delle schede persona (K-033). Nessun testo: i problemi hanno il loro codice (catalogo
// dell'API).
//
// Regole (docs/formato-dati.md, "Casa e punto della persona"; DECISIONI.md, K-033):
// - la casa e' un luogo privato porta a porta di luoghi.json; la storia delle case di una persona e' come quella dei punti del K-027: una voce
//   dal giorno D chiude quella di prima al giorno D-1, le voci con un dal uguale o dopo sono sostituite, i giorni prima di D non cambiano mai;
// - con le persone unite ogni persona ha la sua storia: case diverse nello stesso giorno sono "da decidere" (mai una scelta del programma);
//   una voce della persona che resta con "anche per" chiude le voci delle persone elencate, finche' sono unite;
// - il punto fuori casa vale per la persona e il verso, nei suoi giorni e nel suo periodo: li' la persona sale (andata) o scende (ritorno)
//   invece che a casa; due punti del gruppo nello stesso giorno e verso sono "da decidere";
// - la consegna di base e' a un responsabile; un'eccezione vale solo dove la persona scende quel giorno: al centro all'andata, al ritorno nel
//   punto del giorno o, senza punto, a casa. Un'eccezione "a casa" vale per la casa del primo giorno dell'eccezione che ne ha una: dal primo
//   giorno in cui la casa e' diversa (un'altra casa, "nessuna", "da decidere") e' finita per il resto del suo periodo, anche se la casa torna
//   quella di prima (scelta dell'arbitro: nel dubbio vale la protezione). Prima della prima casa vale come prima del K-033;
// - salire fuori casa: il documento lo chiede il regolamento del contratto della scheda (salita_fuori_casa, obbligatorio o consigliato); con
//   piu' schede vince la regola piu' severa. Scendere fuori casa vuole sempre il documento.
#include <optional>
#include <vector>

#include "controlli.hpp"
#include "domain_models.hpp"
#include "pacchetto.hpp"

namespace kzero {

// Le persone del gruppo: la persona di oggi (seguendo le unioni) e tutte quelle unite a lei, in ordine di codice.
std::vector<Code> person_group(const Package& p, const Code& person);

// --- La casa del giorno ---------------------------------------------------------------------------------------------------------
enum class HomeState { Missing, Home, None, Undecided };   // nessuna voce, una casa, "nessuna", da decidere (persone unite)
struct HomeOfDay {
    HomeState state = HomeState::Missing;
    Code home;   // Home
    bool operator==(const HomeOfDay& o) const { return state == o.state && home == o.home; }
    bool operator!=(const HomeOfDay& o) const { return !(*this == o); }
};
HomeOfDay person_home_on(const Package& p, const Code& person, Day d);
// La casa dal-al a pezzi uguali, in ordine (il gruppo della persona di oggi).
struct HomeSpan {
    Day from = 0, to = 0;
    HomeOfDay home;
};
std::vector<HomeSpan> person_home_spans(const Package& p, const Code& person, DateRange r);
// La voce della storia che vale quel giorno per una persona sola (le sue voci e quelle "anche per" del suo gruppo), o nullptr.
const PersonHome* person_home_entry_on(const Package& p, const Code& member, Day d);

// --- Il punto del giorno ------------------------------------------------------------------------------------------------------------
// I giorni della settimana di un punto o di un'eccezione (nessuno = tutti).
bool covers_weekday(const std::optional<Weekdays>& days, Day d);
struct PointOfDay {
    const PersonPoint* point = nullptr;
    bool undecided = false;   // piu' punti del gruppo in quel giorno e verso
};
PointOfDay person_point_on(const Package& p, const Code& person, Direction direction, Day d);

// --- Dove la persona sale e scende ---------------------------------------------------------------------------------------------------
// Il lato della versione (un luogo o un testo), oppure, sul lato della casa, il punto del giorno o la casa del giorno.
enum class PersonStopKind { Side, Point, Home, NoHome, Undecided };
struct PersonStop {
    PersonStopKind kind = PersonStopKind::Side;
    Code place;                          // Side: il luogo (vuoto per un testo); Point: il luogo del punto; Home: la casa
    const PersonPoint* point = nullptr;  // Point
    HomeOfDay home;                      // sul lato della casa: la casa del giorno (anche con un punto)
    bool home_side = false;              // il lato e' quello della casa
};
// departure: la partenza (vero) o l'arrivo (falso) della versione.
PersonStop person_stop_on(const Package& p, const Code& person, const PersonCardVersion& v, bool departure, Day d);

// --- "A casa" e il cambio di casa ------------------------------------------------------------------------------------------------
// La casa di un'eccezione "a casa": la casa del primo giorno del suo periodo che ne ha una, e il primo giorno (dentro il periodo) in cui la
// casa e' diversa: da li' l'eccezione e' finita.
struct HomeExceptionState {
    std::optional<Code> home;      // nessun valore: nel periodo (fino a "fino") nessun giorno con una casa
    Day home_from = 0;             // il primo giorno con la casa
    std::optional<Day> ended_on;   // il primo giorno con una casa diversa
};
HomeExceptionState home_exception_state(const Package& p, const DeliveryException& e, Day until);

// --- La salita fuori casa: le schede che usano un punto e la regola del regolamento -------------------------------------------------
struct PointUse {
    int trips = 0;                                 // i viaggi della persona che passano dal punto nel suo periodo
    std::optional<Day> first;                      // il primo
    std::vector<const PersonCard*> cards;          // le schede di quei viaggi
    std::optional<BoardingDocument> rule;          // la regola piu' severa tra quelle delle schede (solo andata)
    const PersonCard* required_by = nullptr;       // una scheda con la regola "obbligatorio" (per il messaggio)
    std::vector<const PersonCard*> without_rule;   // schede il cui contratto non ha un regolamento con la regola
};
// Il punto (anche uno non ancora scritto): i viaggi del gruppo della persona nel suo verso, nei suoi giorni e periodo, che partono
// (andata) o arrivano (ritorno) dal lato della casa e ci sono (nessuna sospensione, calendario aperto).
PointUse person_point_use(const Package& p, const Index& idx, const PersonPoint& pt);

// --- Per i comandi ---------------------------------------------------------------------------------------------------------------
// Il primo giorno in comune tra due periodi con i loro giorni della settimana (nessuno = tutti), se c'e'.
std::optional<Day> first_common_day(const DateRange& a, const std::optional<Weekdays>& da, const DateRange& b, const std::optional<Weekdays>& db);
// D2: il codice nuovo di una casa o di un punto (dato comune) non deve contenere una parola (almeno tre lettere, dopo normalize_name) del
// nome della persona o dell'indirizzo: chi lo sceglie non deve poter scrivere un dato personale in un dato comune.
enum class CodeReveals { No, Name, Address };
CodeReveals code_reveals(const Code& code, const std::string& name, const std::vector<std::string>& address);
// K-CTR-232: le case della persona, nei giorni della versione dentro il periodo del pacchetto, con un indirizzo diverso da quello che la
// versione scrive sul lato della casa (la via, senza civico o con il civico della casa, con uno qualunque se la casa non lo ha, e la citta'
// uguale al comune o alla frazione); seen: c'e' gia' il "visto" (kzero indirizzo-visto).
struct AddressDiff {
    Code home;
    bool seen = false;
};
std::vector<AddressDiff> file_address_differs(const Package& p, const Index& idx, const PersonCard& c, const PersonCardVersion& v);

// --- Controlli (kzero controlla) -----------------------------------------------------------------------------------------------
// K-CTR-214 (varianti 11-14), 230 (senza casa), 231 (casa da completare), 232 (indirizzo della scheda diverso), 233 (salita fuori casa senza
// l'ok della famiglia), 234 (salita fuori casa senza il documento obbligatorio), 235 (regola della salita mancante), 236 (eccezione alla
// consegna che non vale mai o finita per un cambio di casa), 237 (persone unite con case o punti diversi).
void check_person_homes(const Package& p, const Index& idx, std::vector<Problem>& out);

}  // namespace kzero
