// K-Zero - posti liberi per giro (K-028): vedi posti.hpp.
#include "posti.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "legami_persona.hpp"
#include "ricerca.hpp"
#include "schede.hpp"
#include "schede_ditta.hpp"
#include "schede_persona.hpp"

namespace kzero {

// --- I giri di una scheda ---------------------------------------------------------------------------------------------------

namespace {

bool riga_di_scuola(const CardStop& s) { return s.match == CardStopMatch::School; }

}  // namespace

CardGiri card_giri(const Card& k, const Index& idx) {
    CardGiri g;
    const std::size_t n = k.stops.size();
    const std::size_t tratti = n > 0 ? n - 1 : 0;
    g.load.assign(tratti, 0);
    g.escort.assign(tratti, 0);
    if (n < 2) {
        g.giri.push_back(CardGiro{1, 0, 0, false});
        return g;
    }
    // A bordo sui tratti, con l'accompagnatore (i numeri della scheda lo comprendono).
    int a_bordo = 0;
    bool accompagnatore = false, sbagliati = false;
    for (std::size_t i = 0; i < n; ++i) {
        a_bordo += k.stops[i].boarding - k.stops[i].alighting;
        if (k.stops[i].escort == AssistantMove::Boards) accompagnatore = true;
        if (k.stops[i].escort == AssistantMove::Alights) accompagnatore = false;
        if (a_bordo < 0) sbagliati = true;
        if (i < tratti) {
            g.load[i] = a_bordo;
            g.escort[i] = accompagnatore ? 1 : 0;
        }
    }
    if (a_bordo != 0) sbagliati = true;
    if (sbagliati) {
        // K-CTR-191 variante 0: un giro solo, a bordo = Totali alunni (tutti insieme: il numero del committente piu' prudente).
        g.numbers_wrong = true;
        std::fill(g.load.begin(), g.load.end(), std::max(k.pupils, 0));
        g.giri.push_back(CardGiro{1, 0, n - 1, false});
        return g;
    }
    const auto salgono = [&](std::size_t i) { return card_boarding(k.stops[i]) > 0; };
    const auto scendono = [&](std::size_t i) { return card_alighting(k.stops[i]) > 0; };
    std::vector<std::size_t> confini;
    if (k.direction == Direction::Outbound) {
        // Andata: il giro finisce alla riga di scuola con discese di alunni, se dopo salgono altri alunni; con piu' righe di scuola di
        // fila senza salite in mezzo, all'ultima. Se nella stessa riga salgono anche alunni, il giro finisce li' (chi sale e' del dopo).
        for (std::size_t i = 1; i + 1 < n; ++i) {
            if (!riga_di_scuola(k.stops[i]) || !scendono(i)) continue;
            bool confine = salgono(i);
            for (std::size_t j = i + 1; !confine && j < n; ++j) {
                if (riga_di_scuola(k.stops[j]) && scendono(j)) break;   // lo scarico continua: il confine e' piu' avanti
                if (salgono(j)) confine = true;
            }
            if (confine) confini.push_back(i);
        }
    } else {
        // Ritorno: il giro comincia alla riga di scuola con salite di alunni, se prima ne sono scesi; con piu' righe di scuola di fila
        // senza discese in mezzo, alla prima. Se nella stessa riga scendono anche alunni, sono del giro prima.
        for (std::size_t i = 1; i + 1 < n; ++i) {
            if (!riga_di_scuola(k.stops[i]) || !salgono(i)) continue;
            bool confine = scendono(i);
            for (std::size_t j = i; !confine && j-- > 0;) {
                if (riga_di_scuola(k.stops[j]) && salgono(j)) break;   // il carico continua: il confine e' piu' indietro
                if (scendono(j)) confine = true;
            }
            if (confine) confini.push_back(i);
        }
    }
    std::vector<std::size_t> bordi{0};
    bordi.insert(bordi.end(), confini.begin(), confini.end());
    bordi.push_back(n - 1);
    // La coincidenza del K-023 (la scheda finisce al punto di trasbordo): l'ultimo giro non va a scuola, ed e' giusto cosi'.
    const std::optional<CardTransferEnd> coincidenza = card_transfer_end(k, idx);
    for (std::size_t x = 0; x + 1 < bordi.size(); ++x) {
        CardGiro giro{static_cast<int>(x) + 1, bordi[x], bordi[x + 1], false};
        if (k.direction == Direction::Outbound && !(coincidenza && !coincidenza->at_start && x + 2 == bordi.size())) {
            // Le salite del giro sono nelle righe first..last-1, gli scarichi a scuola nelle righe first+1..last.
            bool sale = false, scarico = false;
            for (std::size_t i = giro.first_row; i < giro.last_row; ++i) sale = sale || salgono(i);
            for (std::size_t i = giro.first_row + 1; i <= giro.last_row; ++i) scarico = scarico || (riga_di_scuola(k.stops[i]) && scendono(i));
            giro.without_school = sale && !scarico;
        }
        g.giri.push_back(giro);
    }
    return g;
}

int giro_of_segment(const CardGiri& g, std::size_t seg) {
    for (const CardGiro& x : g.giri)
        if (seg >= x.first_row && seg < x.last_row) return x.number;
    return g.giri.empty() ? 1 : g.giri.back().number;
}

// --- Il mezzo della scheda ---------------------------------------------------------------------------------------------------

SeatsVehicle card_vehicle_state(const CardVersion& v, const Index& idx, const Vehicle** out) {
    if (out) *out = nullptr;
    if (!v.card.vehicle) return SeatsVehicle::NotWritten;
    if (!v.card.vehicle->code) return SeatsVehicle::NotRecognized;
    const Vehicle* m = idx.vehicle(*v.card.vehicle->code);
    if (!m) return SeatsVehicle::Gone;
    if (out) *out = m;
    return SeatsVehicle::Recognized;
}

// --- Limiti e scelte ---------------------------------------------------------------------------------------------------------

bool giro_ref_matches(const GiroRef& r, const ServiceCard& s, int giro, int giri) {
    return r.card_id == s.id && r.giro == giro && r.giri == giri;
}

std::string card_service_of(const Package& p, const ServiceCard& s, const CardVersion& v, const Index& idx) {
    return card_service_number_of(p, s, v, idx).number;
}

namespace {
int rango(SeatLimitLevel l) { return l == SeatLimitLevel::Giro ? 3 : l == SeatLimitLevel::Service ? 2 : 1; }
std::string pulito(const std::string& t) {
    std::size_t a = 0, b = t.size();
    while (a < b && t[a] == ' ') ++a;
    while (b > a && t[b - 1] == ' ') --b;
    return t.substr(a, b - a);
}
}  // namespace

const SeatLimit* seat_limit_for(const Package& p, const Index& idx, const ServiceCard& s, const CardVersion& v, int giro, int giri,
                                const Vehicle* vehicle, Day d) {
    const SeatLimit* out = nullptr;
    std::optional<std::string> servizio;
    for (const SeatLimit& l : p.seat_limits) {
        if (!l.covers(d)) continue;
        bool vale = false;
        switch (l.level) {
            case SeatLimitLevel::Giro: vale = giro_ref_matches(l.giro, s, giro, giri); break;
            case SeatLimitLevel::Service:
                if (l.client.code != s.client.code) break;
                if (!servizio) servizio = card_service_of(p, s, v, idx);
                vale = !servizio->empty() && pulito(l.service_number) == *servizio;
                break;
            case SeatLimitLevel::Vehicle: vale = vehicle && l.vehicle.code == vehicle->code; break;
        }
        if (!vale) continue;
        if (!out || rango(l.level) > rango(out->level) || (rango(l.level) == rango(out->level) && l.seats < out->seats)) out = &l;
    }
    return out;
}

const GiroChoice* giro_choice_for(const Package& p, const ServiceCard& s, int giro, int giri, Day d) {
    for (const GiroChoice& c : p.giro_choices)
        if (c.covers(d) && giro_ref_matches(c.giro, s, giro, giri)) return &c;
    return nullptr;
}

// --- I mezzi piu' grandi -------------------------------------------------------------------------------------------------------

bool vehicle_available_to(const Vehicle& m, const Code& company, const std::vector<Day>& days) {
    if (m.company.code == company) return true;
    return !days.empty() && std::all_of(days.begin(), days.end(), [&](Day d) {
        return std::any_of(m.loans.begin(), m.loans.end(), [&](const Loan& l) { return l.company.code == company && l.covers(d); });
    });
}

std::vector<const Vehicle*> bigger_vehicles(const Package& p, const Index& idx, const ServiceCard& s, const Vehicle* current, int needed,
                                            const std::vector<Day>& days) {
    std::vector<const Vehicle*> out;
    const Contract* ct = idx.contract(s.contract.code);
    if (!ct) return out;
    const Code& azienda = ct->company.code;
    for (const Vehicle& m : p.vehicles) {
        if (m.hypothetical || (current && m.code == current->code)) continue;
        if (!vehicle_available_to(m, azienda, days)) continue;
        // La capienza: il suo limite di mezzo (il piu' basso in quei giorni), se c'e', o i posti a sedere.
        int capienza = m.seats;
        for (const SeatLimit& l : p.seat_limits)
            if (l.level == SeatLimitLevel::Vehicle && l.vehicle.code == m.code &&
                std::any_of(days.begin(), days.end(), [&](Day d) { return l.covers(d); }))
                capienza = std::min(capienza, l.seats);
        if (capienza >= needed) out.push_back(&m);
    }
    std::sort(out.begin(), out.end(), [](const Vehicle* a, const Vehicle* b) { return std::tie(a->seats, a->code) < std::tie(b->seats, b->code); });
    return out;
}

// --- I posti per giro -------------------------------------------------------------------------------------------------------

namespace {

Param card_param(const ServiceCard& s) { return ref_param("scheda", Element::ServiceCard, s.code); }

// I km scritti sulla scheda tra due righe (dalla riga a alla riga b): si sanno solo se i capi hanno dei km (o sono i capi della scheda),
// come part_km del K-022. Sono i km pieni e vuoti insieme (il conto piu' prudente).
std::optional<double> km_tra(const Card& k, std::size_t a, std::size_t b) {
    const auto con_km = [&](std::size_t i) { return k.stops[i].loaded_km || k.stops[i].empty_km; };
    if (!(a == 0 || con_km(a)) || !(b + 1 >= k.stops.size() || con_km(b))) return std::nullopt;
    double km = 0;
    for (std::size_t i = a + 1; i <= b && i < k.stops.size(); ++i) km += k.stops[i].loaded_km.value_or(0.0) + k.stops[i].empty_km.value_or(0.0);
    return km;
}

// Un tratto [a1, a2] e uno [b1, b2] nel tempo si sovrappongono: con una durata in comune; un tratto di 0 minuti se cade dentro l'altro.
bool si_sovrappongono(Minutes a1, Minutes a2, Minutes b1, Minutes b2) {
    if (a1 < a2 && b1 < b2) return std::max(a1, b1) < std::min(a2, b2);
    if (a1 == a2 && b1 < b2) return b1 < a1 && a1 < b2;
    if (b1 == b2 && a1 < a2) return a1 < b1 && b1 < a2;
    return false;
}

struct Fonte {   // da altre schede su un tratto
    Code card;
    int count = 0;
    bool coincidence = false;
};

// Una versione che gira quel giorno, con quello che serve per il giorno.
struct Giorno {
    const ServiceCard* s = nullptr;
    const CardVersion* v = nullptr;
    std::size_t ver = 0;                                // indice nelle versioni
    bool punti = false;                                 // c'e' il confronto dei punti quel giorno
    std::vector<std::vector<Code>> persone;             // per tratto: gli utenti a bordo (persone diverse)
    bool utenti = false;                                // con l'elenco: almeno un suo utente ha il punto sulla scheda quel giorno
    std::vector<std::vector<Code>> legate;              // K-034: per tratto, le persone legate a bordo (una volta per persona)
    bool con_legate = false;
    std::vector<int> coinc;                             // per tratto: da una coincidenza non contata
    std::vector<std::vector<Fonte>> fonti;              // per tratto: le altre schede (sovrapposte e coincidenze)
    std::vector<int> altre;                             // per tratto: da altre schede (totale)
    std::set<Code> doppie;                              // gli utenti "doppi" quel giorno (D10)
    std::map<Code, const CardVersion*> sconosciute;     // K-CTR-193: altre schede sovrapposte senza mezzo riconosciuto
};

struct Versione {
    const ServiceCard* s = nullptr;
    const CardVersion* v = nullptr;
    CardGiri giri;
    SeatsVehicle stato = SeatsVehicle::NotWritten;
    const Vehicle* mezzo = nullptr;
    Code azienda;
    const Regulation* regolamento = nullptr;
    std::optional<CardTransferEnd> coincidenza;
    std::vector<Grade> gradi;                           // i gradi delle scuole dell'intestazione
    bool scelta = true;                                 // e' tra quelle chieste
};

std::string firma(const GiroSeats& g) {
    std::ostringstream o;
    const auto lista = [&](const std::vector<Code>& v) {
        for (const Code& c : v) o << c << ',';
        o << ';';
    };
    o << g.card << '|' << (g.points ? std::to_string(*g.points) : "-") << '|' << g.list_missing << '|'
      << (g.points_at_least ? std::to_string(*g.points_at_least) : "-") << '|' << g.no_list_users << '|' << g.active << '|' << g.unlocked << '|'
      << g.doubles << '|' << g.escort << '|' << g.others << '|' << g.linked << '|';
    lista(g.active_users);
    lista(g.unlocked_users);
    lista(g.double_users);
    lista(g.linked_persons);
    for (const OtherOnBoard& x : g.others_from) o << x.card << ':' << x.count << ':' << x.coincidence << ',';
    o << '|' << g.active_load << '|' << g.prudent << '|' << static_cast<int>(g.prudent_from) << '|' << g.maybe_incomplete << '|';
    lista(g.unknown_cards);
    o << (g.seats ? std::to_string(*g.seats) : "-") << '|' << g.standing << '|' << g.standing_needed << '|' << static_cast<int>(g.standing_refusal)
      << '|' << static_cast<const void*>(g.limit) << '|' << g.limit_via_link << '|' << (g.capacity ? std::to_string(*g.capacity) : "-") << '|'
      << (g.free_card ? std::to_string(*g.free_card) : "-") << '|' << (g.free_points ? std::to_string(*g.free_points) : "-") << '|'
      << (g.free_prudent ? std::to_string(*g.free_prudent) : "-") << '|' << g.free_standing << '|' << static_cast<int>(g.state) << '|'
      << static_cast<int>(g.reason) << '|' << static_cast<const void*>(g.choice) << '|' << g.choice_invalid;
    return o.str();
}

Day lunedi_di(Day d) { return d - static_cast<int>(weekday_of(d)); }

class Posti {
public:
    Posti(const Package& p, const Index& idx, DateRange range, const std::string& only) : p_(p), idx_(idx), range_(range), only_(only), cal_(p, idx) {}

    SeatsReport run() {
        prepara();
        punti();
        // I giorni, uno alla volta: le versioni che girano, le coincidenze, le altre schede, i giri.
        std::map<Day, std::vector<std::size_t>> per_giorno;
        for (std::size_t i = 0; i < versioni_.size(); ++i) {
            const CardVersion& v = *versioni_[i].v;
            const Day da = std::max(range_.from, v.valid.from), a = std::min(range_.to, v.valid.to);
            for (Day d = da; d <= a; ++d)
                if (cal_.runs(v, d)) per_giorno[d].push_back(i);
        }
        // Per i periodi: per versione, giro e giorno della settimana l'ultimo periodo e la sua firma.
        periodi_.assign(versioni_.size(), {});
        for (std::size_t i = 0; i < versioni_.size(); ++i) periodi_[i].resize(versioni_[i].giri.giri.size());
        std::vector<char> con_giorni(versioni_.size(), 0);
        for (const auto& [d, quali] : per_giorno) {
            std::vector<Giorno> g;
            for (std::size_t i : quali) {
                con_giorni[i] = 1;
                g.push_back(giorno(i, d));
            }
            coincidenze(g, d);
            altre_schede(g, d);
            for (const Giorno& x : g)
                if (versioni_[x.ver].scelta) giri_del_giorno(x, d);
        }
        SeatsReport out;
        for (std::size_t i = 0; i < versioni_.size(); ++i) {
            const Versione& x = versioni_[i];
            if (!x.scelta || !con_giorni[i]) continue;
            per_versione(x);
            SeatsVersion sv;
            sv.card = x.s;
            sv.version = x.v;
            sv.vehicle_state = x.stato;
            sv.vehicle = x.mezzo;
            sv.giri = x.giri;
            for (std::size_t k = 0; k < x.giri.giri.size(); ++k) {
                SeatsGiro sg;
                sg.giro = x.giri.giri[k];
                sg.from = x.v->card.stops.empty() ? 0 : x.v->card.stops[sg.giro.first_row].time;
                sg.to = x.v->card.stops.empty() ? 0 : x.v->card.stops[sg.giro.last_row].time;
                sg.periods = unisci(periodi_[i][k]);
                sv.per_giro.push_back(std::move(sg));
            }
            out.versions.push_back(std::move(sv));
        }
        out.problems = std::move(problemi_);
        return out;
    }

private:
    struct Periodo {
        Weekday weekday = Weekday::Monday;
        std::vector<Day> days;
        GiroSeats seats;
        std::string firma;
    };

    // K-043: ogni controllo dato qui sta in kSeatsReportChecks (posti.hpp), verificato alla compilazione.
    template <Check C>
    void add(int variant, const Source& where, std::vector<Param> params) {
        static_assert(has_check(kSeatsReportChecks, C), "un controllo nuovo di compute_seats va in kSeatsReportChecks (posti.hpp)");
        problemi_.push_back(Problem{C, variant, where, std::move(params)});
    }

    void prepara() {
        for (const ServiceCard& s : p_.service_cards)
            for (const CardVersion& v : s.versions) {
                Versione x;
                x.s = &s;
                x.v = &v;
                x.giri = card_giri(v.card, idx_);
                x.stato = card_vehicle_state(v, idx_, &x.mezzo);
                if (const Contract* ct = idx_.contract(s.contract.code)) {
                    x.azienda = ct->company.code;
                    x.regolamento = idx_.regulation(ct->regulation.code);
                }
                x.coincidenza = card_transfer_end(v.card, idx_);
                for (const Code& sc : v.card.schools)
                    if (const School* scuola = idx_.school(sc))
                        if (scuola->grade) x.gradi.push_back(*scuola->grade);
                x.scelta = only_.empty() || s.code == only_ || s.id == only_;
                indice_[&v] = versioni_.size();
                versioni_.push_back(std::move(x));
            }
    }

    // Il confronto dei punti del K-027 (tutte le schede: chi e' a bordo conta anche per le altre), giorno per giorno.
    void punti() {
        confronto_ = compare_points(p_, idx_, range_);
        for (const ComparedVersion& cv : confronto_.versions)
            for (const ComparedPeriod& pe : cv.periods)
                for (Day d : pe.days) periodo_[{cv.version, d}] = &pe;
        // K-034: le persone legate, anche nei giorni senza l'elenco del committente (D5 b dell'arbitro). K-042: con la persona della catena
        // sulla B, e le catene del giorno per la coincidenza (una sola strada: linked_on_board).
        LinkedOnBoard legate = linked_on_board(p_, idx_, cal_, range_);
        legate_ = std::move(legate.rides);
        catene_ = std::move(legate.chains);
        for (const PersonCard& c : p_.person_cards) schede_persona_[c.code] = &c;
    }

    Giorno giorno(std::size_t i, Day d) {
        const Versione& x = versioni_[i];
        Giorno g;
        g.s = x.s;
        g.v = x.v;
        g.ver = i;
        const std::size_t tratti = x.giri.load.size();
        g.persone.resize(tratti);
        g.coinc.assign(tratti, 0);
        g.fonti.resize(tratti);
        g.altre.assign(tratti, 0);
        const auto it = periodo_.find({x.v, d});
        if (it != periodo_.end()) {
            g.punti = true;
            const ComparedPeriod& pe = *it->second;
            for (const ComparedPassage& q : pe.passages) g.doppie.insert(q.doubles.begin(), q.doubles.end());
            for (const ComparedRide& r : pe.rides)
                for (std::size_t j = r.from_row; j < r.to_row && j < tratti; ++j)
                    if (std::find(g.persone[j].begin(), g.persone[j].end(), r.user) == g.persone[j].end()) g.persone[j].push_back(r.user);
            for (auto& v : g.persone) std::sort(v.begin(), v.end());
            g.utenti = !pe.rides.empty();
        }
        // K-034 (D5 d): una persona legata una volta per persona, sui tratti uniti di tutti i suoi legami validi.
        g.legate.resize(tratti);
        const auto lt = legate_.find({x.v, d});
        if (lt != legate_.end())
            for (const LinkedRide& r : lt->second) {
                for (std::size_t j = r.from_row; j < r.to_row && j < tratti; ++j)
                    if (std::find(g.legate[j].begin(), g.legate[j].end(), r.person) == g.legate[j].end()) {
                        g.legate[j].push_back(r.person);
                        g.con_legate = true;
                    }
                // P13: la carrozzina di una persona legata non e' contata (K-CTR-199 variante 1, dato particolare).
                const auto c = schede_persona_.find(r.card);
                if (c != schede_persona_.end())
                    if (const PersonCardVersion* pv = person_version_on(*c->second, d); pv && pv->content.equipped == true)
                        attrezzate_[x.v].insert({r.person, r.card});
            }
        for (auto& v : g.legate) std::sort(v.begin(), v.end());
        return g;
    }

    // Quanti a bordo di una versione sul tratto j, senza le altre schede sovrapposte (per le altre schede): il piu' prudente tra la scheda e
    // i punti, piu' le coincidenze non contate.
    int proprio(const Giorno& g, std::size_t j) const {
        const Versione& x = versioni_[g.ver];
        const int punti =
            g.punti || g.con_legate ? static_cast<int>(g.persone[j].size() + g.legate[j].size()) + x.giri.escort[j] : 0;
        return std::max(x.giri.load[j], punti) + g.coinc[j];
    }

    // P4 (correzione dell'arbitro): nella coincidenza A -> B chi scende da A al punto di trasbordo (al netto dell'accompagnatore, che li'
    // finisce davvero) si confronta con i St. Car. di B in quella riga: se B ne ha gia' abbastanza niente da aggiungere (mai contato due
    // volte); se no la differenza e' a bordo di B dal trasbordo alla fine (al ritorno: dall'inizio al trasbordo), da altre schede. Anche con
    // mezzi diversi. B: un'altra scheda che gira quel giorno, nello stesso verso, che passa dal punto di trasbordo dopo A (al ritorno: prima)
    // e, se c'e', una che porta alla scuola della coincidenza (al ritorno: che ne viene); a pari, la prima dopo A (l'ultima prima). Piu'
    // schede alla pari: su tutte (non si sa su quale: il conto prudente).
    // K-042 (la regola contro il doppio, DECISIONI.md): le persone della catena sono contate sulla B dal loro legame, quindi mai due volte.
    // Per ogni A, da chi arriva si tolgono le persone (non le schede persona) con la catena completa che scendono da quella A alla riga che la
    // coincidenza conta (al ritorno salgono), anche nei giorni bloccati, e (caso 11c) quelle con la B prima della A (K-CTR-246) la cui B e' tra le
    // B che la coincidenza sceglie per quella A: mai sotto zero per quella A. Su ogni B, alla riga della coincidenza, dai St. Car. (al ritorno
    // St. Scar.) si tolgono tutte le persone che salgono (scendono) su quella versione a quella riga dal loro legame quel giorno, da qualunque
    // A, con l'attesa positiva o negativa (D2): mai sotto zero. Il messaggio dice i numeri scritti e quanti ne sono stati tolti (D1).
    void coincidenze(std::vector<Giorno>& g, Day d) {
        static const std::vector<LinkedChain> nessuna;
        const auto kt = catene_.find(d);
        const std::vector<LinkedChain>& catene = kt != catene_.end() ? kt->second : nessuna;
        struct Arrivo {
            std::size_t a;    // indice in g
            int scritti = 0;  // scritti sulla scheda A
            int legate = 0;   // di cui contati dal loro legame (sulla B): il minimo tra gli scritti e le persone tolte
            int quanti() const { return scritti - legate; }
        };
        std::map<std::pair<std::size_t, std::size_t>, std::vector<Arrivo>> su_b;   // (indice in g di B, riga) -> chi arriva
        for (std::size_t ia = 0; ia < g.size(); ++ia) {
            const Versione& A = versioni_[g[ia].ver];
            if (!A.coincidenza || A.giri.numbers_wrong || A.v->card.stops.size() < 2) continue;
            const Card& ka = A.v->card;
            const bool andata = !A.coincidenza->at_start;
            const CardStop& qui = andata ? ka.stops.back() : ka.stops.front();
            const std::size_t riga_a = andata ? ka.stops.size() - 1 : 0;
            const int quanti = andata ? card_alighting(qui) : card_boarding(qui);
            if (quanti <= 0) continue;
            const School* scuola = idx_.school(A.coincidenza->school);
            struct Candidata {
                std::size_t b, riga;
                bool scuola;
                Minutes ora;
            };
            std::vector<Candidata> c;
            for (std::size_t ib = 0; ib < g.size(); ++ib) {
                const Versione& B = versioni_[g[ib].ver];
                if (B.s == A.s || B.v->card.direction != ka.direction || B.giri.numbers_wrong) continue;
                const Card& kb = B.v->card;
                std::optional<std::size_t> riga;
                if (andata) {
                    for (std::size_t r = 0; r + 1 < kb.stops.size() && !riga; ++r)
                        if (kb.stops[r].place == A.coincidenza->place && kb.stops[r].time >= qui.time) riga = r;
                } else {
                    for (std::size_t r = kb.stops.size(); r-- > 1 && !riga;)
                        if (kb.stops[r].place == A.coincidenza->place && kb.stops[r].time <= qui.time) riga = r;
                }
                if (!riga) continue;
                bool alla_scuola = false;
                if (scuola) {
                    if (andata) {
                        for (std::size_t r = *riga + 1; r < kb.stops.size(); ++r)
                            alla_scuola = alla_scuola || (riga_di_scuola(kb.stops[r]) && kb.stops[r].place == scuola->place.code);
                    } else {
                        for (std::size_t r = 0; r < *riga; ++r)
                            alla_scuola = alla_scuola || (riga_di_scuola(kb.stops[r]) && kb.stops[r].place == scuola->place.code);
                    }
                }
                c.push_back({ib, *riga, alla_scuola, kb.stops[*riga].time});
            }
            const auto meglio = [&](const Candidata& x, const Candidata& y) {   // x prima di y
                if (x.scuola != y.scuola) return x.scuola;
                return andata ? x.ora < y.ora : x.ora > y.ora;
            };
            std::vector<const Candidata*> scelte;   // le B che la coincidenza sceglie (piu' d'una alla pari)
            if (!c.empty()) {
                const Candidata* migliore = &c.front();
                for (const Candidata& x : c)
                    if (meglio(x, *migliore)) migliore = &x;
                for (const Candidata& x : c)
                    if (!meglio(*migliore, x)) scelte.push_back(&x);
            }
            // K-042: le persone da togliere da chi arriva da questa A (persone, non schede persona).
            std::set<Code> tolte;
            for (const LinkedChain& k : catene) {
                if (k.a != A.v || k.a_row != riga_a) continue;
                bool togli = k.complete_for_coincidence();
                // Caso 11c: con la B prima della A (K-CTR-246) la coincidenza e' quella di oggi, salvo quando sceglie proprio la sua B.
                for (const Candidata* x : scelte) togli = togli || (k.b && versioni_[g[x->b].ver].v == k.b);
                if (togli) tolte.insert(k.person);
            }
            const Arrivo arrivo{ia, quanti, std::min(quanti, static_cast<int>(tolte.size()))};
            if (scelte.empty()) {
                // Nessuna B: il numero gia' ridotto; se nessuno resta (tutti contati sulla loro B o con l'altra ditta), nessun avviso.
                if (arrivo.quanti() > 0)
                    add<Check::SeatsCoincidence>(2, A.v->src,
                        {card_param(*A.s), number_param("versione", A.v->number), ref_param("luogo", Element::Place, A.coincidenza->place),
                         time_param("orario", qui.time), number_param("numero", arrivo.quanti()), number_param("verso", andata ? 0 : 1),
                         ref_param("scuola", Element::School, A.coincidenza->school), days_param("giorni", d)});
                continue;
            }
            for (const Candidata* x : scelte) su_b[{x->b, x->riga}].push_back(arrivo);
        }
        for (const auto& [chiave, arrivi] : su_b) {
            Giorno& B = g[chiave.first];
            const Versione& vb = versioni_[B.ver];
            const Card& kb = vb.v->card;
            const std::size_t r = chiave.second;
            const bool andata = kb.direction == Direction::Outbound;
            int scritti = 0, legate_arrivano = 0, arrivano = 0;
            std::vector<std::pair<Code, int>> da;   // le schede A e quanti ne arrivano, gia' ridotti
            for (const Arrivo& x : arrivi) {
                scritti += x.scritti;
                legate_arrivano += x.legate;
                arrivano += x.quanti();
                da.push_back({versioni_[g[x.a].ver].s->code, x.quanti()});
            }
            std::sort(da.begin(), da.end());
            const int contati = andata ? card_boarding(kb.stops[r]) : card_alighting(kb.stops[r]);
            // K-042: le persone che salgono (al ritorno scendono) su questa versione a questa riga dal loro legame, da qualunque A.
            std::set<Code> dal_legame;
            for (const LinkedChain& k : catene)
                if (k.b == vb.v && k.b_row == r) dal_legame.insert(k.person);
            const int legate_contati = std::min(contati, static_cast<int>(dal_legame.size()));
            const int mancano = arrivano - (contati - legate_contati);
            if (mancano <= 0) continue;   // B li conta gia': mai due volte
            const std::size_t dal = andata ? r : 0, al = andata ? kb.stops.size() - 1 : r;
            for (std::size_t j = dal; j < al && j < B.coinc.size(); ++j) {
                B.coinc[j] += mancano;
                int resto = mancano;
                for (const auto& [codice, quanti] : da) {
                    if (resto <= 0) break;
                    const int qui = std::min(quanti, resto);
                    if (qui <= 0) continue;   // K-042: una A ridotta a 0 si salta, non ferma le altre
                    B.fonti[j].push_back({codice, qui, true});
                    resto -= qui;
                }
            }
            std::string schede;
            for (const auto& [codice, quanti] : da) schede += (schede.empty() ? "" : ", ") + codice;
            add<Check::SeatsCoincidence>(andata ? 0 : 1, vb.v->src,
                {card_param(*vb.s), number_param("versione", vb.v->number), ref_param("luogo", Element::Place, kb.stops[r].place),
                 time_param("orario", kb.stops[r].time), text_param("schede", schede), number_param("arrivano", scritti),
                 number_param("legate_arrivano", legate_arrivano), number_param("contati", contati),
                 number_param("legate_contati", legate_contati), number_param("mancano", mancano), days_param("giorni", d)});
        }
    }

    // P4: le altre schede con lo stesso mezzo riconosciuto, che girano lo stesso giorno, con tratti che si sovrappongono nel tempo; e
    // (K-CTR-193, D6) quelle della stessa azienda, sovrapposte, senza mezzo riconosciuto: non si sa se sono sul mezzo.
    void altre_schede(std::vector<Giorno>& g, Day d) {
        (void)d;
        for (Giorno& A : g) {
            const Versione& va = versioni_[A.ver];
            if (!va.scelta || !va.mezzo) continue;
            const Card& ka = va.v->card;
            if (ka.stops.size() < 2) continue;
            for (const Giorno& B : g) {
                if (&B == &A) continue;
                const Versione& vb = versioni_[B.ver];
                if (vb.s == va.s) continue;
                const Card& kb = vb.v->card;
                if (kb.stops.size() < 2) continue;
                if (vb.mezzo && vb.mezzo->code == va.mezzo->code) {
                    for (std::size_t i = 0; i + 1 < ka.stops.size(); ++i) {
                        int massimo = 0;
                        for (std::size_t j = 0; j + 1 < kb.stops.size(); ++j)
                            if (si_sovrappongono(ka.stops[i].time, ka.stops[i + 1].time, kb.stops[j].time, kb.stops[j + 1].time))
                                massimo = std::max(massimo, proprio(B, j));
                        if (massimo <= 0) continue;
                        A.altre[i] += massimo;
                        A.fonti[i].push_back({vb.s->code, massimo, false});
                    }
                } else if (!vb.mezzo && vb.azienda == va.azienda &&
                           si_sovrappongono(ka.stops.front().time, ka.stops.back().time, kb.stops.front().time, kb.stops.back().time)) {
                    A.sconosciute[vb.s->code] = vb.v;
                }
            }
        }
    }

    // I posti in piedi del giro: contano solo se il regolamento lo ammette (P6). Le regole del regolamento del contratto della scheda e,
    // con altre schede a bordo nel giro, anche dei loro.
    StandingRefusal in_piedi(const Versione& x, const CardGiro& giro, const std::vector<int>& totale, const std::vector<const Versione*>& altre,
                             Day d) const {
        const Vehicle& m = *x.mezzo;
        std::vector<const Versione*> tutte{&x};
        tutte.insert(tutte.end(), altre.begin(), altre.end());
        std::vector<Grade> gradi;
        for (const Versione* v : tutte) gradi.insert(gradi.end(), v->gradi.begin(), v->gradi.end());
        // Il tratto in piedi: dal primo all'ultimo tratto del giro con piu' persone dei posti a sedere.
        std::optional<std::size_t> primo, ultimo;
        for (std::size_t i = giro.first_row; i < giro.last_row; ++i)
            if (totale[i] > m.seats) {
                if (!primo) primo = i;
                ultimo = i;
            }
        const Card& k = x.v->card;
        const Minutes durata = primo ? k.stops[*ultimo + 1].time - k.stops[*primo].time : 0;
        const std::optional<double> km = primo ? km_tra(k, *primo, *ultimo + 1) : std::optional<double>(0.0);
        for (const Versione* v : tutte) {
            if (!v->regolamento || !v->regolamento->standing) return StandingRefusal::NoRule;
        }
        if (m.standing <= 0) return StandingRefusal::NoPlaces;
        for (const Versione* v : tutte) {
            const StandingRule& r = *v->regolamento->standing;
            for (Grade gr : gradi)
                if (std::find(r.forbidden_grades.begin(), r.forbidden_grades.end(), gr) != r.forbidden_grades.end()) return StandingRefusal::Grade;
            if (r.max_minutes && durata > *r.max_minutes) return StandingRefusal::Duration;
            if (r.max_km) {
                if (!km) return StandingRefusal::KmUnknown;
                if (*km > *r.max_km) return StandingRefusal::Km;
            }
            if (!r.uses.empty()) {
                bool uso = false;
                for (const Ref& u : r.uses) {
                    uso = uso || (m.use && m.use->code == u.code);
                    for (const UseAuthorization& a : m.use_authorizations)
                        uso = uso || (a.use.code == u.code && a.period.from <= d && d <= a.period.to);
                }
                if (!uso) return StandingRefusal::Use;
            }
        }
        return StandingRefusal::None;
    }

    void giri_del_giorno(const Giorno& g, Day d) {
        const Versione& x = versioni_[g.ver];
        const Card& k = x.v->card;
        const int n_giri = static_cast<int>(x.giri.giri.size());
        for (std::size_t gi = 0; gi < x.giri.giri.size(); ++gi) {
            const CardGiro& giro = x.giri.giri[gi];
            GiroSeats r;
            std::vector<int> totale(x.giri.load.size(), 0);
            std::set<Code> attivi, sbloccati, doppie, legate;
            // K-034: il conto dei punti c'e' con l'elenco (completo) o, senza, con persone legate nel giro ("almeno").
            bool legate_nel_giro = false;
            for (std::size_t i = giro.first_row; i < giro.last_row && i < g.legate.size(); ++i) legate_nel_giro = legate_nel_giro || !g.legate[i].empty();
            const bool conto = g.punti || legate_nel_giro;
            std::map<Code, std::pair<int, bool>> fonti;   // scheda -> (massimo, coincidenza)
            int massimo_punti = -1, massimo_attivi = -1;
            std::size_t carico = giro.first_row;
            for (std::size_t i = giro.first_row; i < giro.last_row; ++i) {
                const int altre = g.altre[i] + g.coinc[i];
                const int scheda = x.giri.load[i] + altre;
                r.card = std::max(r.card, scheda);
                int att = 0, sbl = 0, dop = 0;
                for (const Code& u : g.persone[i]) {
                    if (g.doppie.count(u)) {
                        ++dop;
                        doppie.insert(u);
                    } else if (const ListUser* lu = idx_.list_user(u); lu && lu->active) {
                        ++att;
                        attivi.insert(u);
                    } else {
                        ++sbl;
                        sbloccati.insert(u);
                    }
                }
                // Le persone legate contano tra gli attivi (hanno diritto al servizio), mai tra sbloccati o doppie (D5 d).
                const int leg = static_cast<int>(g.legate[i].size());
                legate.insert(g.legate[i].begin(), g.legate[i].end());
                const int punti = static_cast<int>(g.persone[i].size()) + leg + x.giri.escort[i] + altre;
                const int solo_attivi = att + leg + x.giri.escort[i] + altre;
                totale[i] = conto ? std::max(scheda, punti) : scheda;
                if (conto) {
                    if (punti > massimo_punti) {
                        massimo_punti = punti;
                        carico = i;
                        r.active = att;
                        r.unlocked = sbl;
                        r.doubles = dop;
                        r.linked = leg;
                        r.escort = x.giri.escort[i];
                        r.others = altre;
                    }
                    massimo_attivi = std::max(massimo_attivi, solo_attivi);
                } else if (scheda > massimo_punti) {
                    massimo_punti = scheda;
                    carico = i;
                    r.escort = x.giri.escort[i];
                    r.others = altre;
                }
                for (const Fonte& f : g.fonti[i]) {
                    auto& v = fonti[f.card];
                    v.first = std::max(v.first, f.count);
                    v.second = v.second || f.coincidence;
                }
            }
            (void)carico;
            r.list_missing = !g.punti;
            r.no_list_users = g.punti && !g.utenti;
            if (g.punti) r.points = std::max(massimo_punti, 0);
            else if (legate_nel_giro) r.points_at_least = std::max(massimo_punti, 0);
            r.active_users.assign(attivi.begin(), attivi.end());
            r.unlocked_users.assign(sbloccati.begin(), sbloccati.end());
            r.double_users.assign(doppie.begin(), doppie.end());
            r.linked_persons.assign(legate.begin(), legate.end());
            for (const auto& [c, v] : fonti) r.others_from.push_back({c, v.first, v.second});
            r.active_load = conto ? std::max(r.card, std::max(massimo_attivi, 0)) : r.card;
            // Il numero piu' prudente resta il massimo tra la scheda e i punti (senza l'elenco: il loro "almeno").
            const std::optional<int> secondo_i_punti = r.points ? r.points : r.points_at_least;
            r.prudent = secondo_i_punti ? std::max(r.card, *secondo_i_punti) : r.card;
            r.prudent_from = !secondo_i_punti || r.card > *secondo_i_punti ? PrudentFrom::Card
                             : *secondo_i_punti > r.card                   ? PrudentFrom::Points
                                                                            : PrudentFrom::Same;
            // K-CTR-193: altre schede sovrapposte al giro senza mezzo riconosciuto.
            for (const auto& [c, vb] : g.sconosciute) {
                if (vb->card.stops.size() < 2 || k.stops.empty()) continue;
                if (si_sovrappongono(k.stops[giro.first_row].time, k.stops[giro.last_row].time, vb->card.stops.front().time, vb->card.stops.back().time))
                    r.unknown_cards.push_back(c);
            }
            r.maybe_incomplete = !r.unknown_cards.empty();
            r.choice = giro_choice_for(p_, *x.s, giro.number, n_giri, d);
            if (!x.mezzo) {
                r.state = SeatsState::NotComputable;
            } else {
                const Vehicle& m = *x.mezzo;
                r.seats = m.seats;
                for (std::size_t i = giro.first_row; i < giro.last_row; ++i) r.standing_needed = r.standing_needed || totale[i] > m.seats;
                if (r.standing_needed) {
                    std::vector<const Versione*> altre;
                    for (const OtherOnBoard& o : r.others_from)
                        for (const Versione& v : versioni_)
                            if (v.s->code == o.card && v.v == card_version_on(*v.s, d)) altre.push_back(&v);
                    r.standing_refusal = in_piedi(x, giro, totale, altre, d);
                    if (r.standing_refusal == StandingRefusal::None) r.standing = m.standing;
                }
                // Il conto dei posti con fits() (domain_models.hpp): l'accompagnatore occupa un posto, in piedi solo se ammessi.
                const int acc = r.escort > 0 ? 1 : 0;
                const auto ci_sta = [&](int persone) {
                    Load l;
                    l.seated = std::max(persone - acc, 0);
                    l.escort = acc > 0 && persone > 0;
                    l.standing_ok = r.standing > 0;
                    return fits(m, l);
                };
                const int ammessi = m.seats + r.standing;
                r.limit = seat_limit_for(p_, idx_, *x.s, *x.v, giro.number, n_giri, &m, d);
                r.limit_via_link = r.limit && r.limit->level == SeatLimitLevel::Service && x.s->company();
                r.capacity = r.limit ? std::min(r.limit->seats, ammessi) : ammessi;
                r.free_card = *r.capacity - r.card;
                if (r.points) r.free_points = *r.capacity - *r.points;
                r.free_prudent = *r.capacity - r.prudent;
                if (r.standing > 0 && *r.free_prudent > 0) r.free_standing = std::max(0, *r.free_prudent - std::max(0, ci_sta(r.prudent).free_seats));
                if (!ci_sta(r.active_load).admitted) {
                    r.state = SeatsState::Serious;
                    r.reason = SeatsReason::OverVehicle;
                } else if (r.active_load > *r.capacity) {
                    r.state = SeatsState::ToDecide;
                    r.reason = SeatsReason::ActiveOverLimit;
                } else if (r.prudent > *r.capacity) {
                    r.state = SeatsState::ToDecide;
                    r.reason = SeatsReason::ExtraOverLimit;
                }
                if (r.choice) {
                    if (r.state == SeatsState::Serious && r.choice->way == GiroWay::AllBoard) r.choice_invalid = true;
                    else if (r.state == SeatsState::Serious || r.state == SeatsState::ToDecide) r.state = SeatsState::Decided;
                }
            }
            problemi_del_giro(x, giro, r, d);
            // Il periodo: per giorno della settimana, i giorni di fila (di quel giorno della settimana) con lo stesso risultato.
            std::vector<Periodo>& pp = periodi_[g.ver][gi];
            const std::string f = firma(r);
            const Weekday w = weekday_of(d);
            Periodo* ultimo = nullptr;
            for (auto it = pp.rbegin(); it != pp.rend(); ++it)
                if (it->weekday == w) {
                    ultimo = &*it;
                    break;
                }
            if (ultimo && ultimo->firma == f) {
                ultimo->days.push_back(d);
            } else {
                pp.push_back(Periodo{w, {d}, std::move(r), f});
            }
        }
    }

    void problemi_del_giro(const Versione& x, const CardGiro& giro, const GiroSeats& r, Day d) {
        if (r.state == SeatsState::NotComputable || r.state == SeatsState::Inside) return;
        const Card& k = x.v->card;
        std::vector<Param> par = {card_param(*x.s), number_param("versione", x.v->number), number_param("giro", giro.number),
                                  time_param("partenza", k.stops[giro.first_row].time), time_param("arrivo", k.stops[giro.last_row].time),
                                  ref_param("mezzo", Element::Vehicle, x.mezzo->code), number_param("posti", x.mezzo->seats),
                                  number_param("in_piedi", r.standing), number_param("capienza", *r.capacity)};
        // Il livello del limite: 0 giro, 1 servizio (con il numero), 2 mezzo, 3 nessun limite (i posti del mezzo).
        const int livello = !r.limit ? 3 : r.limit->level == SeatLimitLevel::Giro ? 0 : r.limit->level == SeatLimitLevel::Service ? 1 : 2;
        par.push_back(number_param("livello", livello));
        par.push_back(text_param("servizio", r.limit && r.limit->level == SeatLimitLevel::Service ? r.limit->service_number : std::string()));
        const auto strade = [&](std::vector<Param>& v, int quanti) {
            std::string mezzi;
            for (const Vehicle* m : bigger_vehicles(p_, idx_, *x.s, x.mezzo, quanti, {d})) mezzi += (mezzi.empty() ? "" : ", ") + m->code;
            v.push_back(number_param("n_mezzi", mezzi.empty() ? 0 : 1));
            v.push_back(text_param("mezzi", mezzi));
        };
        const auto scelta = [&](std::vector<Param>& v) {
            v.push_back(number_param("strada", static_cast<int>(r.choice->way)));
            v.push_back(number_param("con_mezzo", r.choice->vehicle ? 1 : 0));
            v.push_back(text_param("mezzo_scelto", r.choice->vehicle ? r.choice->vehicle->code : std::string()));
            v.push_back(text_param("riferimento", r.choice->mark.reference));
            v.push_back(date_param("data_scelta", r.choice->mark.date));
        };
        par.push_back(number_param("a_bordo", r.active_load));
        // "Deciso" solo con una scelta che vale (mai una scelta che non c'e').
        const bool deciso = r.state == SeatsState::Decided && r.choice && !r.choice_invalid;
        if (r.reason == SeatsReason::OverVehicle) {
            int variante = 0;
            if (r.choice && r.choice_invalid) variante = 2;
            else if (deciso) variante = 1;
            if (variante != 1) strade(par, r.prudent);
            if (variante >= 1) scelta(par);
            par.push_back(days_param("giorni", d));
            add<Check::SeatsSerious>(variante, x.v->src, std::move(par));
        } else if (r.reason == SeatsReason::ActiveOverLimit) {
            const int variante = deciso ? 1 : 0;
            if (variante == 0) strade(par, r.prudent);
            else scelta(par);
            par.push_back(days_param("giorni", d));
            add<Check::SeatsToDecide>(variante, x.v->src, std::move(par));
        } else if (r.reason == SeatsReason::ExtraOverLimit) {
            const int variante = deciso ? 1 : 0;
            std::vector<Code> chi = r.unlocked_users;
            chi.insert(chi.end(), r.double_users.begin(), r.double_users.end());
            std::sort(chi.begin(), chi.end());
            std::string utenti;
            for (const Code& c : chi) utenti += (utenti.empty() ? "" : ", ") + c;
            par.push_back(number_param("tutti", r.prudent));
            par.push_back(number_param("oltre", r.prudent - *r.capacity));
            par.push_back(number_param("n_utenti", chi.empty() ? 0 : 1));
            par.push_back(text_param("utenti", utenti));
            if (variante == 1) scelta(par);
            par.push_back(days_param("giorni", d));
            add<Check::SeatsExtraOverLimit>(variante, x.v->src, std::move(par));
        }
    }

    // I problemi di una versione (una volta, non per giorno): i giri (K-CTR-191), i posti non calcolabili (192), le carrozzine (199), e i
    // giorni con il conto forse incompleto (193).
    void per_versione(const Versione& x) {
        const Param sp = card_param(*x.s), vp = number_param("versione", x.v->number);
        if (x.giri.numbers_wrong) add<Check::SeatsGiriOdd>(0, x.v->src, {sp, vp, number_param("totali", x.v->card.pupils)});
        for (const CardGiro& g : x.giri.giri)
            if (g.without_school)
                add<Check::SeatsGiriOdd>(1, x.v->src,
                    {sp, vp, number_param("giro", g.number), time_param("partenza", x.v->card.stops[g.first_row].time),
                     time_param("arrivo", x.v->card.stops[g.last_row].time)});
        if (x.stato != SeatsVehicle::Recognized) {
            std::vector<Param> par{sp, vp};
            if (x.v->card.vehicle) par.push_back(text_param("targa", x.v->card.vehicle->written));
            if (x.stato == SeatsVehicle::Gone) par.push_back(text_param("codice", *x.v->card.vehicle->code));
            add<Check::SeatsNotComputable>(x.stato == SeatsVehicle::NotWritten ? 0 : x.stato == SeatsVehicle::NotRecognized ? 1 : 2, x.v->src, par);
        }
        if (x.v->card.equipped && *x.v->card.equipped) add<Check::SeatsWheelchairs>(0, x.v->src, {sp, vp});
        // P13 (K-034): una persona legata con la scheda persona attrezzata vale un posto; la sua carrozzina non e' contata.
        if (const auto a = attrezzate_.find(x.v); a != attrezzate_.end())
            for (const auto& [persona, scheda] : a->second)
                add<Check::SeatsWheelchairs>(1, x.v->src, {sp, vp, text_param("persona", persona), text_param("scheda_persona", scheda)});
        // K-CTR-193, giorno per giorno (raggruppati dopo).
        for (std::size_t k = 0; k < x.giri.giri.size(); ++k)
            for (const Periodo& pe : periodi_[indice_.at(x.v)][k])
                if (pe.seats.maybe_incomplete) {
                    std::string schede;
                    for (const Code& c : pe.seats.unknown_cards) schede += (schede.empty() ? "" : ", ") + c;
                    for (Day d : pe.days)
                        add<Check::SeatsMaybeIncomplete>(0, x.v->src,
                            {sp, vp, number_param("giro", x.giri.giri[k].number), text_param("schede", schede), days_param("giorni", d)});
                }
    }

    // D9: i giorni della settimana con lo stesso risultato e le stesse settimane in un periodo solo.
    std::vector<SeatsPeriod> unisci(const std::vector<Periodo>& pp) const {
        std::vector<SeatsPeriod> out;
        std::vector<std::tuple<std::string, Day, Day>> chiavi;
        for (const Periodo& pe : pp) {
            const auto k = std::make_tuple(pe.firma, lunedi_di(pe.days.front()), lunedi_di(pe.days.back()));
            std::size_t i = 0;
            while (i < chiavi.size() && chiavi[i] != k) ++i;
            if (i == chiavi.size()) {
                chiavi.push_back(k);
                out.push_back(SeatsPeriod{{pe.weekday}, pe.days, pe.seats});
            } else {
                out[i].weekdays.push_back(pe.weekday);
                out[i].days.insert(out[i].days.end(), pe.days.begin(), pe.days.end());
                std::sort(out[i].days.begin(), out[i].days.end());
            }
        }
        for (SeatsPeriod& s : out) std::sort(s.weekdays.begin(), s.weekdays.end());
        return out;
    }

    const Package& p_;
    const Index& idx_;
    DateRange range_;
    std::string only_;
    PointsCalendar cal_;
    LinkedRides legate_;                                                     // K-034
    LinkedChains catene_;                                                    // K-042
    std::map<Code, const PersonCard*> schede_persona_;
    std::map<const CardVersion*, std::set<std::pair<Code, Code>>> attrezzate_;   // P13: persona e scheda persona attrezzata
    std::vector<Versione> versioni_;
    std::map<const CardVersion*, std::size_t> indice_;
    PointsComparison confronto_;
    std::map<std::pair<const CardVersion*, Day>, const ComparedPeriod*> periodo_;
    std::vector<std::vector<std::vector<Periodo>>> periodi_;   // versione -> giro -> periodi
    std::vector<Problem> problemi_;
};

}  // namespace

SeatsReport compute_seats(const Package& p, const Index& idx, DateRange range, const std::string& only_card) {
    return Posti(p, idx, range, only_card).run();
}

// --- I valori dall'ingresso standard ----------------------------------------------------------------------------------------

GiriLines parse_giri_lines(const std::vector<std::string>& lines, GiriLinesMode mode) {
    GiriLines out;
    const auto ferma = [&](GiriLinesFault f, int riga) {
        out.fault = f;
        out.line = riga;
        return out;
    };
    std::set<std::string> visti;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const int riga = static_cast<int>(i) + 1;
        const std::string r = pulito(lines[i]);
        if (r.empty()) continue;
        const std::size_t due = r.find(':');
        if (due == std::string::npos) return ferma(GiriLinesFault::UnknownField, riga);
        const std::string campo = normalize_name(r.substr(0, due)), valore = pulito(r.substr(due + 1));
        if (!visti.insert(campo).second) return ferma(GiriLinesFault::RepeatedField, riga);
        if (mode == GiriLinesMode::Limit && campo == "POSTI") {
            if (valore.empty() || valore.size() > 3 || !std::all_of(valore.begin(), valore.end(), [](char c) { return c >= '0' && c <= '9'; }))
                return ferma(GiriLinesFault::Number, riga);
            const int n = std::stoi(valore);
            if (n < 1 || n > 999) return ferma(GiriLinesFault::Number, riga);
            out.seats = n;
        } else if (mode == GiriLinesMode::Limit && campo == "NOTA") {
            if (valore.empty() || valore.size() > 2000) return ferma(GiriLinesFault::Missing, riga);
            out.note = valore;
        } else if (mode == GiriLinesMode::Choice && campo == "STRADA") {
            const std::string s = normalize_name(valore);
            if (s == "SECONDO GIRO") out.way = GiroWay::SecondGiro;
            else if (s == "MEZZO PIU GRANDE") out.way = GiroWay::BiggerVehicle;
            else if (s == "SALGONO TUTTI") out.way = GiroWay::AllBoard;
            else return ferma(GiriLinesFault::Way, riga);
        } else if (mode == GiriLinesMode::Choice && campo == "MEZZO") {
            const bool codice = !valore.empty() && valore.size() <= 64 && std::isalnum(static_cast<unsigned char>(valore[0])) &&
                                std::all_of(valore.begin(), valore.end(), [](char c) {
                                    return std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.';
                                });
            if (!codice) return ferma(GiriLinesFault::Code, riga);
            out.vehicle = valore;
        } else {
            return ferma(GiriLinesFault::UnknownField, riga);
        }
    }
    if (mode == GiriLinesMode::Limit && !out.seats) return ferma(GiriLinesFault::Missing, 0);
    if (mode == GiriLinesMode::Choice && !out.way) return ferma(GiriLinesFault::Missing, 0);
    if (out.vehicle && out.way != GiroWay::BiggerVehicle) return ferma(GiriLinesFault::VehicleWithoutBigger, 0);
    return out;
}

// --- Controlli (kzero controlla) -------------------------------------------------------------------------------------------

namespace {

bool periodi_in_comune(Day da1, std::optional<Day> a1, Day da2, std::optional<Day> a2) {
    const Day fine1 = a1 ? *a1 : 1000000000, fine2 = a2 ? *a2 : 1000000000;
    return da1 <= fine2 && da2 <= fine1;
}

std::string chiave(const SeatLimit& l) {
    switch (l.level) {
        case SeatLimitLevel::Vehicle: return "m|" + l.vehicle.code;
        case SeatLimitLevel::Service: return "s|" + l.client.code + "|" + pulito(l.service_number);
        case SeatLimitLevel::Giro: return "g|" + l.giro.card_id + "|" + std::to_string(l.giro.giro) + "|" + std::to_string(l.giro.giri);
    }
    return "";
}

class ControlliGiri {
public:
    ControlliGiri(const Package& p, const Index& idx, std::vector<Problem>& out) : p_(p), idx_(idx), out_(out) {}

    void run() {
        for (std::size_t i = 0; i < p_.seat_limits.size(); ++i) limite(p_.seat_limits[i], i);
        for (std::size_t i = 0; i < p_.giro_choices.size(); ++i) scelta(p_.giro_choices[i], i);
    }

private:
    // K-043: ogni controllo dato qui sta in kGiriDataChecks (posti.hpp), verificato alla compilazione.
    template <Check C>
    void add(const Source& where, std::vector<Param> params, int variant = 0) {
        static_assert(has_check(kGiriDataChecks, C), "un controllo nuovo dei giri va in kGiriDataChecks (posti.hpp)");
        out_.push_back(Problem{C, variant, where, std::move(params)});
    }

    // Il giro scritto: il numero entro i giri (K-CTR-197 variante 2), la scheda nel registro e, versione per versione, lo stesso numero di
    // giri (K-CTR-198). Restituisce la scheda se c'e'.
    const ServiceCard* giro(const GiroRef& r, Day dal, std::optional<Day> al, bool limite) {
        const Param tipo = number_param("cosa", limite ? 0 : 1);
        if (r.giro > r.giri) add<Check::GiriDataInvalid>(r.src, {tipo, number_param("giro", r.giro), number_param("giri", r.giri)}, 2);
        const ServiceCard* s = card_by_id(p_, r.card_id);
        if (!s) {
            add<Check::GiriRefNotValid>(r.src, {tipo, text_param("id", r.card_id), number_param("giro", r.giro)}, 1);
            return nullptr;
        }
        for (const CardVersion& v : s->versions) {
            if (!periodi_in_comune(dal, al, v.valid.from, v.valid.to)) continue;
            const int giri = static_cast<int>(card_giri(v.card, idx_).giri.size());
            if (giri != r.giri)
                add<Check::GiriRefNotValid>(r.src,
                    {tipo, ref_param("scheda", Element::ServiceCard, s->code), number_param("giro", r.giro), number_param("scritta", r.version),
                     number_param("giri_prima", r.giri), number_param("versione", v.number), number_param("giri", giri)},
                    0);
        }
        return s;
    }

    void limite(const SeatLimit& l, std::size_t i) {
        if (l.to && *l.to < l.from) add<Check::InvertedPeriod>(l.src, {date_param("dal", l.from), date_param("al", *l.to)});
        // Periodi che si sovrappongono per la stessa cosa (K-CTR-197 variante 1).
        for (std::size_t j = 0; j < i; ++j) {
            const SeatLimit& o = p_.seat_limits[j];
            if (chiave(o) == chiave(l) && periodi_in_comune(o.from, o.to, l.from, l.to)) {
                add<Check::GiriDataInvalid>(l.src, {number_param("cosa", 0)}, 1);
                break;
            }
        }
        // Mai sopra i posti del mezzo, a sedere e in piedi (K-CTR-197 variante 0 per il limite di un mezzo, 5 per quello di un servizio o
        // di un giro, contro il mezzo della scheda di ogni versione che lo usa).
        const auto sopra = [&](const Vehicle& m, const ServiceCard* s) {
            if (l.seats <= m.seats + std::max(m.standing, 0)) return;
            std::vector<Param> par{number_param("limite", l.seats), ref_param("mezzo", Element::Vehicle, m.code), number_param("posti", m.seats),
                                   number_param("in_piedi", std::max(m.standing, 0))};
            if (s) par.push_back(ref_param("scheda", Element::ServiceCard, s->code));
            add<Check::GiriDataInvalid>(l.src, std::move(par), s ? 5 : 0);
        };
        switch (l.level) {
            case SeatLimitLevel::Vehicle: {
                const Vehicle* m = idx_.vehicle(l.vehicle.code);
                if (!m) add<Check::UnknownReference>(l.vehicle.src, {text_param("codice", l.vehicle.code), elements_param("elementi", Element::Vehicle)});
                else sopra(*m, nullptr);
                break;
            }
            case SeatLimitLevel::Service: {
                if (!idx_.client(l.client.code))
                    add<Check::UnknownReference>(l.client.src, {text_param("codice", l.client.code), elements_param("elementi", Element::Client)});
                for (const ServiceCard& s : p_.service_cards) {
                    if (s.client.code != l.client.code) continue;
                    for (const CardVersion& v : s.versions) {
                        if (card_service_of(p_, s, v, idx_) != pulito(l.service_number) || !periodi_in_comune(l.from, l.to, v.valid.from, v.valid.to)) continue;
                        const Vehicle* m = nullptr;
                        if (card_vehicle_state(v, idx_, &m) == SeatsVehicle::Recognized) sopra(*m, &s);
                    }
                }
                break;
            }
            case SeatLimitLevel::Giro: {
                const ServiceCard* s = giro(l.giro, l.from, l.to, true);
                if (s)
                    for (const CardVersion& v : s->versions) {
                        if (!periodi_in_comune(l.from, l.to, v.valid.from, v.valid.to)) continue;
                        const Vehicle* m = nullptr;
                        if (card_vehicle_state(v, idx_, &m) == SeatsVehicle::Recognized) sopra(*m, s);
                    }
                break;
            }
        }
    }

    void scelta(const GiroChoice& c, std::size_t i) {
        if (c.to && *c.to < c.from) add<Check::InvertedPeriod>(c.src, {date_param("dal", c.from), date_param("al", *c.to)});
        for (std::size_t j = 0; j < i; ++j) {
            const GiroChoice& o = p_.giro_choices[j];
            if (o.giro.card_id == c.giro.card_id && o.giro.giro == c.giro.giro && o.giro.giri == c.giro.giri &&
                periodi_in_comune(o.from, o.to, c.from, c.to)) {
                add<Check::GiriDataInvalid>(c.src, {number_param("cosa", 1)}, 1);
                break;
            }
        }
        const ServiceCard* s = giro(c.giro, c.from, c.to, false);
        if (!c.vehicle) return;
        if (c.way != GiroWay::BiggerVehicle) {
            add<Check::GiriDataInvalid>(c.src, {ref_param("mezzo", Element::Vehicle, c.vehicle->code)}, 3);
            return;
        }
        const Vehicle* m = idx_.vehicle(c.vehicle->code);
        if (!m) {
            add<Check::UnknownReference>(c.vehicle->src, {text_param("codice", c.vehicle->code), elements_param("elementi", Element::Vehicle)});
            return;
        }
        const Contract* ct = s ? idx_.contract(s->contract.code) : nullptr;
        if (!ct) return;
        bool prestito = false;
        for (const Loan& l : m->loans) prestito = prestito || l.company.code == ct->company.code;
        if (m->hypothetical)
            add<Check::GiriDataInvalid>(c.src, {ref_param("mezzo", Element::Vehicle, m->code)}, 6);
        else if (m->company.code != ct->company.code && !prestito)
            add<Check::GiriDataInvalid>(c.src, {ref_param("mezzo", Element::Vehicle, m->code), ref_param("azienda", Element::Company, ct->company.code)}, 4);
    }

    const Package& p_;
    const Index& idx_;
    std::vector<Problem>& out_;
};

}  // namespace

void check_seats(const Package& p, const Index& idx, std::vector<Problem>& out) {
    ControlliGiri(p, idx, out).run();
    const SeatsReport r = compute_seats(p, idx, p.manifest.period);
    out.insert(out.end(), r.problems.begin(), r.problems.end());
}

}  // namespace kzero
