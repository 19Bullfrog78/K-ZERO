// K-Zero - il legame persona -> scheda servizio (K-034): vedi legami_persona.hpp.
#include "legami_persona.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>

#include "posti.hpp"
#include "ricerca.hpp"

namespace kzero {

// --- La storia ---------------------------------------------------------------------------------------------------------------------

const PersonLinks* person_links_of(const Package& p, const Code& card) {
    for (const PersonLinks& l : p.person_links)
        if (l.card == card) return &l;
    return nullptr;
}

const PersonLinkEntry* link_entry_on(const PersonLinks& l, Day d) {
    const PersonLinkEntry* out = nullptr;
    for (const PersonLinkEntry& e : l.history)
        if (e.counts() && e.from <= d && (!out || e.from >= out->from)) out = &e;
    if (out && out->to && d > *out->to) return nullptr;
    return out;
}

std::optional<Day> link_entry_end(const PersonLinks& l, const PersonLinkEntry& e) {
    std::optional<Day> out = e.to;
    for (const PersonLinkEntry& x : l.history)
        if (&x != &e && x.counts() && x.from > e.from && (!out || x.from - 1 < *out)) out = x.from - 1;
    return out;
}

bool link_rule_covers(const PersonLinkRule& r, Weekday w) { return !r.days || r.days->has(w); }

std::vector<const PersonLinkRule*> link_rules_on(const PersonLinks& l, Day d) {
    std::vector<const PersonLinkRule*> out;
    const PersonLinkEntry* e = link_entry_on(l, d);
    if (!e) return out;
    const Weekday w = weekday_of(d);
    for (const PersonLinkRule& r : e->rules)
        if (link_rule_covers(r, w)) out.push_back(&r);
    return out;
}

std::vector<Day> add_link_entry(PersonLinks& l, const PersonLinkEntry& e) {
    std::vector<Day> out;
    for (PersonLinkEntry& x : l.history)
        if (x.counts() && x.from >= e.from) {
            x.replaced = LinkMark{e.mark.date, e.mark.reference, Code()};
            out.push_back(x.from);
        }
    // Nell'ordine dei dal: dopo le voci con lo stesso dal (le sostituite restano prima).
    const auto pos = std::upper_bound(l.history.begin(), l.history.end(), e.from,
                                      [](Day d, const PersonLinkEntry& x) { return d < x.from; });
    l.history.insert(pos, e);
    return out;
}

// --- Il punto di trasbordo ---------------------------------------------------------------------------------------------------------

std::optional<LinkTransferPlace> link_transfer_place(const Index& idx, const Code& place) {
    // Lo stesso criterio di schede.cpp (card_end_without_school) e di K-CTR-023, solo la parte del tipo di luogo (P8): un luogo pubblico
    // con il blocco "trasbordo".
    const Place* l = idx.place(place);
    if (!l || l->is_private || !l->transfer) return std::nullopt;
    return LinkTransferPlace{l->transfer->verbal && l->transfer->document.empty()};
}

// --- Il legame in un giorno -------------------------------------------------------------------------------------------------------

Check link_fault_check(LinkFault f) {
    switch (f) {
        case LinkFault::PassageCount:
        case LinkFault::ConfirmedGone:
        case LinkFault::BoardAfterAlight: return Check::LinkPassageChanged;
        default: return Check::LinkNotValid;
    }
}

int link_fault_variant(LinkFault f) {
    switch (f) {
        case LinkFault::None: return 0;
        case LinkFault::NotRunning: return 0;
        case LinkFault::NoVersion: return 1;
        case LinkFault::NotInRegister: return 2;
        case LinkFault::Replaced: return 3;
        case LinkFault::HomeChanged: return 4;
        case LinkFault::PlaceChanged: return 5;
        case LinkFault::CompanyCardOut: return 6;
        case LinkFault::OtherClientOrCompany: return 7;
        case LinkFault::PassageCount: return 0;
        case LinkFault::ConfirmedGone: return 1;
        case LinkFault::BoardAfterAlight: return 2;
    }
    return 0;
}

bool link_fault_of_day(LinkFault f) {
    switch (f) {
        case LinkFault::NotRunning:
        case LinkFault::NoVersion:
        case LinkFault::Replaced:
        case LinkFault::HomeChanged:
        case LinkFault::PlaceChanged:
        case LinkFault::CompanyCardOut: return true;
        default: return false;
    }
}

namespace {

// La scheda servizio ha un contratto dello stesso committente e della stessa azienda del contratto della scheda persona.
bool stessi_committente_e_azienda(const ServiceCard& s, const PersonCard& c, const Index& idx) {
    if (s.client.code != c.client.code) return false;
    const Contract* a = idx.contract(s.contract.code);
    const Contract* b = idx.contract(c.contract.code);
    return a && b && a->company.code == b->company.code;
}

// La riga e' nell'ultimo passaggio della scheda (le righe di fila nello stesso luogo alla stessa ora sono un passaggio solo, K-023).
bool ultimo_passaggio(const Card& k, std::size_t riga) {
    for (std::size_t j = riga + 1; j < k.stops.size(); ++j)
        if (k.stops[j].place != k.stops[riga].place || k.stops[j].time != k.stops[riga].time) return false;
    return riga < k.stops.size();
}
bool primo_passaggio(const Card& k, std::size_t riga) {
    for (std::size_t j = 0; j < riga && j < k.stops.size(); ++j)
        if (k.stops[j].place != k.stops[riga].place || k.stops[j].time != k.stops[riga].time) return false;
    return riga < k.stops.size();
}

// Il lato della casa e quello del centro della versione: all'andata la partenza e l'arrivo, al ritorno l'arrivo e la partenza.
struct Lati {
    PersonStop casa, centro;
    bool andata = true;
    // Il legame non si puo' verificare: senza casa (K-CTR-230), casa o punto da decidere (K-CTR-237), luogo non riconosciuto (K-CTR-213).
    bool bloccato() const {
        const auto bloccato_lato = [](const PersonStop& s) {
            return s.kind == PersonStopKind::NoHome || s.kind == PersonStopKind::Undecided || (s.kind == PersonStopKind::Side && s.place.empty());
        };
        return bloccato_lato(casa) || bloccato_lato(centro);
    }
};
Lati lati(const Package& p, const PersonCard& c, const PersonCardVersion& v, Day d) {
    Lati out;
    out.andata = v.content.direction == Direction::Outbound;
    out.casa = person_stop_on(p, c.person, v, out.andata, d);
    out.centro = person_stop_on(p, c.person, v, !out.andata, d);
    return out;
}

}  // namespace

LinkDay person_link_day(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Day d) {
    LinkDay out;
    const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
    // La persona viaggia quel giorno (versione, calendario del centro, sospensioni) e il viaggio e' nostro o da decidere (le scelte a mano
    // del K-031 comprese): negli altri giorni il legame non conta e non dice niente.
    if (!t || !t->runs() || t->who.who == TripWho::Other) return out;
    out.version = t->version;
    out.ours = true;
    out.undecided = t->who.who == TripWho::Undecided;
    const PersonCardVersion& v = *t->version;
    const Lati l = lati(p, c, v, d);
    out.home_stop = l.casa;
    out.blocked = l.bloccato();
    out.links = person_links_of(p, c.code);
    if (out.links) {
        const std::vector<const PersonLinkRule*> regole = link_rules_on(*out.links, d);
        out.entry = link_entry_on(*out.links, d);
        if (!regole.empty()) out.rule = regole.front();   // piu' di una: solo in un file scritto a mano (K-CTR-214 variante 15)
    }
    if (!out.rule) return out;
    const PersonLinkRule& r = *out.rule;
    const auto guasto = [&](LinkFault f) {
        out.fault = f;
        return out;
    };
    const ServiceCard* s = card_by_id(p, r.card_id);
    if (!s) return guasto(LinkFault::NotInRegister);
    out.card = s;
    // Stesso committente e stessa azienda, ogni giorno (cambio 3 dell'arbitro: anche un registro riletto con un altro contratto).
    if (!stessi_committente_e_azienda(*s, c, idx)) return guasto(LinkFault::OtherClientOrCompany);
    const CardVersion* sv = card_version_on(*s, d);
    if (!sv) return guasto(LinkFault::NoVersion);
    out.card_version = sv;
    // "La scheda gira" come nel K-027 (PointsCalendar::runs, con le interruzioni del K-023), nello stesso ordine: prima sostituita o fuori
    // dai conti, poi "non gira".
    if (!cal.runs(*sv, d)) {
        if (!s->company()) {
            if (const ServiceCard* x = cal.counting().replaced_by(*s, d)) {
                out.replaced_by = x;
                return guasto(LinkFault::Replaced);
            }
        } else if (const CompanyCardWhich* w = cal.counting().out_by_choice(*s, d)) {
            const ServiceCard* k = cal.counting().client_card(w->card_id);
            out.client_card = k ? k->code : w->card_id;
            return guasto(LinkFault::CompanyCardOut);
        }
        return guasto(LinkFault::NotRunning);
    }
    // I passaggi: gli stessi solo se il luogo c'e' lo stesso numero di volte della versione confermata; mai riagganciati.
    const CardVersion* confermata = card_version_number(*s, r.version);
    if (!confermata) return guasto(LinkFault::ConfirmedGone);
    for (const LinkPassage* q : {&r.board, &r.alight}) {
        const int prima = card_place_count(confermata->card, q->place), ora = card_place_count(sv->card, q->place);
        if (prima != ora || q->occurrence < 1 || q->occurrence > ora) {
            out.place = q->place;
            out.count_confirmed = prima;
            out.count_now = ora;
            out.occurrence = q->occurrence;
            return guasto(LinkFault::PassageCount);
        }
    }
    const std::size_t sale = *card_passage(sv->card, r.board.place, r.board.occurrence);
    const std::size_t scende = *card_passage(sv->card, r.alight.place, r.alight.occurrence);
    if (sale >= scende) return guasto(LinkFault::BoardAfterAlight);
    out.board_row = sale;
    out.alight_row = scende;
    // Il luogo della persona: il lato della casa (la casa o il punto del giorno, o il luogo della versione) e quello del centro (il luogo
    // della versione o, nella coincidenza, un punto di trasbordo autorizzato all'ultimo passaggio all'andata, al primo al ritorno).
    const Code& lato_casa = l.andata ? r.board.place : r.alight.place;
    const Code& lato_centro = l.andata ? r.alight.place : r.board.place;
    const std::size_t riga_centro = l.andata ? scende : sale;
    const bool capo = l.andata ? ultimo_passaggio(sv->card, riga_centro) : primo_passaggio(sv->card, riga_centro);
    const std::optional<LinkTransferPlace> tr = link_transfer_place(idx, lato_centro);
    const bool trasbordo = capo && tr.has_value();
    const bool a_voce = trasbordo && tr->verbal;
    if (!out.blocked) {
        if (lato_casa != l.casa.place) {
            out.place = lato_casa;
            return guasto(l.casa.home_side ? LinkFault::HomeChanged : LinkFault::PlaceChanged);
        }
        if (lato_centro != l.centro.place) {
            if (!trasbordo) {
                out.place = lato_centro;
                return guasto(LinkFault::PlaceChanged);
            }
            out.transfer = true;
            out.verbal = a_voce;
        }
    } else if (trasbordo && lato_centro != l.centro.place) {
        // Nei giorni bloccati (K-CTR-230, 237, 213) il luogo della persona non si controlla (niente 238 varianti 4 e 5): il legame conta,
        // il lato prudente; "da completare" se finisce (o comincia) a un punto di trasbordo che non e' il luogo della versione.
        out.transfer = true;
        out.verbal = a_voce;
    }
    out.valid = true;
    return out;
}

// --- Le persone legate a bordo ------------------------------------------------------------------------------------------------------

LinkedRides linked_rides(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range) {
    LinkedRides out;
    if (!p.has_person_cards || p.person_links.empty()) return out;
    for (const PersonCard& c : p.person_cards) {
        if (!person_links_of(p, c.code)) continue;
        const Code chi = person_now(p, c.person);
        for (Day d = range.from; d <= range.to; ++d) {
            const LinkDay ld = person_link_day(p, idx, cal, c, d);
            if (!ld.valid) continue;
            out[{ld.card_version, d}].push_back(LinkedRide{chi, c.code, ld.board_row, ld.alight_row});
        }
    }
    for (auto& [k, v] : out) {
        // In ordine di persona, poi di riga; due legami uguali della stessa persona una volta sola (la scheda persona con il codice piu' basso).
        std::sort(v.begin(), v.end(), [](const LinkedRide& a, const LinkedRide& b) {
            return std::tie(a.person, a.from_row, a.to_row, a.card) < std::tie(b.person, b.from_row, b.to_row, b.card);
        });
        v.erase(std::unique(v.begin(), v.end(),
                            [](const LinkedRide& a, const LinkedRide& b) {
                                return a.person == b.person && a.from_row == b.from_row && a.to_row == b.to_row;
                            }),
                v.end());
    }
    return out;
}

// --- La proposta --------------------------------------------------------------------------------------------------------------------

namespace {

// La versione gira in quel giorno della settimana dal giorno "day" in poi (P9, cambio 7: mai un solo giorno di calendario, cosi' un --dal in
// vacanza o in un'interruzione non da' una proposta vuota falsa).
bool gira_nel_giorno(const PointsCalendar& cal, const CardVersion& v, Weekday w, Day day) {
    Day x = std::max(day, v.valid.from);
    while (x <= v.valid.to && weekday_of(x) != w) ++x;
    for (; x <= v.valid.to; x += 7)
        if (cal.runs(v, x)) return true;
    return false;
}

// Le schede servizio della proposta per la scheda persona: stesso committente e stessa azienda, la versione in vigore il giorno "day" che conta
// e gira in quel giorno della settimana.
std::vector<std::pair<const ServiceCard*, const CardVersion*>> schede_della_proposta(const Package& p, const Index& idx, const PointsCalendar& cal,
                                                                                     const PersonCard& c, Weekday w, Day day) {
    std::vector<std::pair<const ServiceCard*, const CardVersion*>> out;
    for (const ServiceCard& s : p.service_cards) {
        if (!stessi_committente_e_azienda(s, c, idx)) continue;
        const CardVersion* v = card_version_on(s, day);
        if (!v || !cal.counting().counts(*v, day) || !gira_nel_giorno(cal, *v, w, day)) continue;
        out.push_back({&s, v});
    }
    return out;
}

// I luoghi che quel giorno sono la casa o il punto di qualcuno (le case di ogni persona, anche unite; i punti fuori casa; i punti degli
// utenti dell'elenco): un luogo porta a porta della scheda che non e' tra questi puo' essere la stessa casa con un altro codice (K-CTR-243).
std::set<Code> luoghi_di_qualcuno(const Package& p, Day d) {
    std::set<Code> out;
    for (const TransportedPerson& t : p.transported)
        if (const PersonHome* e = person_home_entry_on(p, t.code, d))
            if (e->home) out.insert(*e->home);
    for (const PersonPoint& pt : p.person_points)
        if (pt.range.from <= d && d <= pt.range.to && covers_weekday(pt.days, d)) out.insert(pt.place);
    for (const ClientList& l : p.client_lists)
        for (const ListUser& u : l.users)
            for (const UserPoints& up : u.points)
                for (const PointRule* r : point_rules_on(up, d)) out.insert(r->place.code);
    return out;
}

std::optional<Minutes> ora_della_persona(const PersonTripDay& t) {
    if (t.state != PersonTimeState::Provisional && t.company_time) return t.company_time;
    return t.client_time;
}

}  // namespace

LinkDayProposal link_day_proposal(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, const PersonCardVersion& v,
                                  Weekday w, Day day) {
    LinkDayProposal out;
    out.weekday = w;
    out.day = day;
    if (const std::optional<PersonTripDay> t = person_trip(p, idx, c, day)) {
        out.undecided = t->who.who == TripWho::Undecided;
        out.person_time = ora_della_persona(*t);
    }
    const Lati l = lati(p, c, v, day);
    const auto blocco = [](const PersonStop& s) {
        if (s.kind == PersonStopKind::NoHome) return LinkBlock::NoHome;
        if (s.kind == PersonStopKind::Undecided) return LinkBlock::Undecided;
        if (s.kind == PersonStopKind::Side && s.place.empty()) return LinkBlock::TextSide;
        return LinkBlock::None;
    };
    out.block = blocco(l.casa);
    if (out.block == LinkBlock::None) out.block = blocco(l.centro);
    if (out.block != LinkBlock::None) return out;
    out.home_place = l.casa.place;
    out.center_place = l.centro.place;
    out.home_is_home = l.casa.kind == PersonStopKind::Home;
    const std::vector<std::pair<const ServiceCard*, const CardVersion*>> schede = schede_della_proposta(p, idx, cal, c, w, day);
    for (const auto& [s, sv] : schede) {
        const Card& k = sv->card;
        for (std::size_t i = 0; i < k.stops.size(); ++i)
            for (std::size_t j = i + 1; j < k.stops.size(); ++j) {
                const Code& a = k.stops[i].place;
                const Code& b = k.stops[j].place;
                LinkCandidate x;
                if (l.andata) {
                    // Sale alla casa (o al punto); scende al centro, o all'ultimo passaggio se e' un punto di trasbordo autorizzato.
                    if (a != out.home_place) continue;
                    if (b == out.center_place) {
                        x.time = k.stops[j].time;
                    } else {
                        // Un passaggio solo per la fine: l'ultima riga.
                        if (j + 1 != k.stops.size()) continue;
                        const std::optional<LinkTransferPlace> tr = link_transfer_place(idx, b);
                        if (!tr) continue;
                        x.transfer = true;
                        x.verbal = tr->verbal;
                    }
                } else {
                    if (b != out.home_place) continue;
                    if (a == out.center_place) {
                        x.time = k.stops[i].time;
                    } else {
                        if (i != 0) continue;
                        const std::optional<LinkTransferPlace> tr = link_transfer_place(idx, a);
                        if (!tr) continue;
                        x.transfer = true;
                        x.verbal = tr->verbal;
                    }
                }
                x.card = s;
                x.version = sv;
                x.board = LinkPassage{a, card_occurrence(k, i)};
                x.alight = LinkPassage{b, card_occurrence(k, j)};
                x.board_row = i;
                x.alight_row = j;
                if (x.time && out.person_time) x.distance = std::abs(*x.time - *out.person_time);
                out.candidates.push_back(x);
            }
    }
    // Per vicinanza all'orario della persona (mai esclusi), poi quelli senza ora; poi scheda e righe.
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const LinkCandidate& a, const LinkCandidate& b) {
        const bool da = a.distance.has_value(), db = b.distance.has_value();
        if (da != db) return da;
        if (da && *a.distance != *b.distance) return *a.distance < *b.distance;
        return std::tie(a.card->code, a.board_row, a.alight_row) < std::tie(b.card->code, b.board_row, b.alight_row);
    });
    // K-CTR-243: senza candidati, con la casa sul lato della casa, una scheda che passa da un luogo porta a porta che non e' la casa ne' il
    // punto di nessuno e poi dal luogo della persona (all'andata; prima al ritorno).
    if (out.candidates.empty() && l.casa.kind == PersonStopKind::Home) {
        const std::set<Code> di_qualcuno = luoghi_di_qualcuno(p, day);
        for (const auto& [s, sv] : schede) {
            const Card& k = sv->card;
            for (std::size_t i = 0; i < k.stops.size(); ++i) {
                const Place* x = idx.place(k.stops[i].place);
                if (!x || !x->is_private || x->type != PlaceType::DoorToDoor || di_qualcuno.count(x->code)) continue;
                bool centro = false;
                for (std::size_t j = 0; j < k.stops.size() && !centro; ++j)
                    centro = k.stops[j].place == out.center_place && (l.andata ? j > i : j < i);
                if (!centro) continue;
                LinkSameHome h{s, sv, x->code, card_occurrence(k, i)};
                const bool gia = std::any_of(out.same_home.begin(), out.same_home.end(),
                                             [&](const LinkSameHome& y) { return y.card == h.card && y.place == h.place && y.occurrence == h.occurrence; });
                if (!gia) out.same_home.push_back(h);
            }
        }
    }
    return out;
}

std::vector<LinkProposal> propose_links(const Package& p, const Index& idx, Day from, const Code& card_filter, const Code& person_filter, bool all) {
    std::vector<LinkProposal> out;
    if (!p.has_person_cards) return out;
    const PointsCalendar cal(p, idx);
    const bool filtro = !card_filter.empty() || !person_filter.empty();
    const Code persona_filtro = person_filter.empty() ? Code() : person_now(p, person_filter);
    std::vector<const PersonCard*> schede;
    for (const PersonCard& c : p.person_cards) schede.push_back(&c);
    std::sort(schede.begin(), schede.end(), [](const PersonCard* a, const PersonCard* b) { return a->code < b->code; });
    for (const PersonCard* cp : schede) {
        const PersonCard& c = *cp;
        if (!card_filter.empty() && c.code != card_filter) continue;
        if (!person_filter.empty() && person_now(p, c.person) != persona_filtro) continue;
        LinkProposal x;
        x.card = &c;
        x.person = person_now(p, c.person);
        x.version = person_version_on(c, from);
        if (const PersonLinks* l = person_links_of(p, c.code)) {
            const PersonLinkEntry* e = link_entry_on(*l, from);
            x.has_link = e && !e->rules.empty();
        }
        if (x.has_link && !all) continue;
        if (!x.version) {
            x.reason = LinkProposalReason::NoVersion;
            if (filtro) out.push_back(x);
            continue;
        }
        const PersonCardVersion& v = *x.version;
        for (int i = 0; i < 7; ++i) {
            const Weekday w = static_cast<Weekday>(i);
            if (!v.content.has_day(w)) continue;
            Day day = std::max(from, v.valid.from);
            while (day <= v.valid.to && weekday_of(day) != w) ++day;
            if (day > v.valid.to) continue;
            const std::optional<PersonTripDay> t = person_trip(p, idx, c, day);
            if (!t || t->who.who == TripWho::Other) continue;
            x.days.push_back(link_day_proposal(p, idx, cal, c, v, w, day));
        }
        if (x.days.empty()) {
            x.reason = LinkProposalReason::NoOurTrips;
            if (filtro) out.push_back(x);
            continue;
        }
        // Le regole pronte: i giorni con un candidato solo, uniti per candidato (i giorni sempre scritti).
        for (const LinkDayProposal& g : x.days) {
            if (g.block != LinkBlock::None || g.candidates.size() != 1) continue;
            const LinkCandidate& k = g.candidates.front();
            PersonLinkRule* r = nullptr;
            for (PersonLinkRule& y : x.ready)
                if (y.card_id == k.card->id && y.version == k.version->number && y.board.place == k.board.place && y.board.occurrence == k.board.occurrence &&
                    y.alight.place == k.alight.place && y.alight.occurrence == k.alight.occurrence)
                    r = &y;
            if (!r) {
                PersonLinkRule n;
                n.days = Weekdays();
                n.card_id = k.card->id;
                n.version = k.version->number;
                n.board = k.board;
                n.alight = k.alight;
                x.ready.push_back(n);
                r = &x.ready.back();
            }
            r->days->add(g.weekday);
        }
        out.push_back(x);
    }
    return out;
}

// --- I valori dall'ingresso standard ----------------------------------------------------------------------------------------------

namespace {

std::string pulito(const std::string& t) {
    std::size_t a = 0, b = t.size();
    while (a < b && (t[a] == ' ' || t[a] == '\t')) ++a;
    while (b > a && (t[b - 1] == ' ' || t[b - 1] == '\t')) --b;
    return t.substr(a, b - a);
}

std::vector<std::string> dividi(const std::string& t, char sep) {
    std::vector<std::string> out;
    std::size_t a = 0;
    for (;;) {
        const std::size_t b = t.find(sep, a);
        out.push_back(pulito(t.substr(a, b == std::string::npos ? std::string::npos : b - a)));
        if (b == std::string::npos) break;
        a = b + 1;
    }
    return out;
}

bool codice_valido(const std::string& c) {
    if (c.empty() || c.size() > 64 || !std::isalnum(static_cast<unsigned char>(c[0]))) return false;
    for (char x : c)
        if (!std::isalnum(static_cast<unsigned char>(x)) && x != '-' && x != '_' && x != '.') return false;
    return true;
}

bool cifra(const std::string& t) { return !t.empty() && std::isdigit(static_cast<unsigned char>(t[0])); }

std::optional<LinkLinesFault> volta(const std::string& t, int& out) {
    if (t.empty() || t.size() > 2 || !std::all_of(t.begin(), t.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
        return LinkLinesFault::Number;
    const int n = std::stoi(t);
    if (n < 1 || n > 99) return LinkLinesFault::Number;
    out = n;
    return std::nullopt;
}

// "<scheda> / <luogo> [/ <volta>] -> <luogo> [/ <volta>] [/ <giorni>]"
std::optional<LinkLinesFault> leggi_regola(const std::string& v, LinkLine& out, bool volte_scritte) {
    const std::size_t freccia = v.find("->");
    if (freccia == std::string::npos || v.find("->", freccia + 2) != std::string::npos) return LinkLinesFault::Syntax;
    const std::vector<std::string> sx = dividi(v.substr(0, freccia), '/');
    const std::vector<std::string> dx = dividi(v.substr(freccia + 2), '/');
    if (sx.size() < 2 || sx.size() > 3 || sx[0].empty() || sx[0].size() > 300 || !codice_valido(sx[1])) return LinkLinesFault::Syntax;
    out.card = sx[0];
    out.board.place = sx[1];
    if (sx.size() == 3) {
        if (!cifra(sx[2])) return LinkLinesFault::Syntax;
        if (const auto f = volta(sx[2], out.board.occurrence)) return f;
        out.board_occurrence = true;
    }
    if (dx.empty() || dx.size() > 3 || !codice_valido(dx[0])) return LinkLinesFault::Syntax;
    out.alight.place = dx[0];
    std::size_t i = 1;
    if (i < dx.size() && cifra(dx[i])) {
        if (const auto f = volta(dx[i], out.alight.occurrence)) return f;
        out.alight_occurrence = true;
        ++i;
    }
    if (i < dx.size()) {
        if (i + 1 != dx.size()) return LinkLinesFault::Syntax;
        const std::optional<Weekdays> g = parse_weekdays(dx[i]);
        if (!g) return LinkLinesFault::Day;
        out.days = *g;
    }
    if (volte_scritte && (!out.board_occurrence || !out.alight_occurrence)) return LinkLinesFault::Syntax;   // le righe pronte scrivono le volte
    return std::nullopt;
}

}  // namespace

LinkLines parse_link_lines(const std::vector<std::string>& lines, LinkLinesMode mode) {
    LinkLines out;
    const auto ferma = [&](LinkLinesFault f, int riga) {
        out.fault = f;
        out.line = riga;
        out.rules.clear();
        return out;
    };
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const int riga = static_cast<int>(i) + 1;
        const std::string r = pulito(lines[i]);
        if (r.empty()) continue;
        if (mode == LinkLinesMode::Link && normalize_name(r) == "NESSUNO") {
            if (out.nobody) return ferma(LinkLinesFault::Syntax, riga);
            out.nobody = true;
            continue;
        }
        const std::size_t due = r.find(':');
        if (due == std::string::npos) return ferma(LinkLinesFault::UnknownField, riga);
        const std::string campo = pulito(r.substr(0, due)), valore = pulito(r.substr(due + 1));
        LinkLine x;
        x.line = riga;
        if (mode == LinkLinesMode::Confirm) {
            // "<SP>: <regola>" con le volte scritte.
            if (!codice_valido(campo)) return ferma(LinkLinesFault::Syntax, riga);
            x.person_card = campo;
            if (const auto f = leggi_regola(valore, x, true)) return ferma(*f, riga);
        } else {
            if (normalize_name(campo) != "REGOLA") return ferma(LinkLinesFault::UnknownField, riga);
            if (const auto f = leggi_regola(valore, x, false)) return ferma(*f, riga);
        }
        out.rules.push_back(x);
    }
    if (mode == LinkLinesMode::Link && out.nobody && !out.rules.empty()) return ferma(LinkLinesFault::NobodyWithRules, 0);
    if (!out.nobody && out.rules.empty()) return ferma(LinkLinesFault::Missing, 0);
    return out;
}

// --- Controlli (kzero controlla) ---------------------------------------------------------------------------------------------------

void check_person_links(const Package& p, const Index& idx, std::vector<Problem>& out) {
    if (!p.has_person_cards) return;
    const auto add = [&](Check c, int variant, const Source& where, std::vector<Param> params) {
        out.push_back(Problem{c, variant, where, std::move(params)});
    };

    // K-CTR-214 (15): i legami scritti a mano che non tornano. Ogni causa su una riga sua (docs/controlli.md, cause a-l).
    std::set<Code> schede;
    for (const PersonCard& c : p.person_cards) schede.insert(c.code);
    std::set<Code> elenchi;
    for (const PersonLinks& l : p.person_links) {
        bool ok = true;
        ok = ok && schede.count(l.card) > 0;                                   // a. la scheda persona c'e'
        ok = elenchi.insert(l.card).second && ok;                              // b. un elenco solo per scheda persona
        std::set<Day> dal;
        for (const PersonLinkEntry& e : l.history) {
            if (e.counts()) ok = dal.insert(e.from).second && ok;              // c. due voci che contano con lo stesso dal
            ok = ok && (!e.to || *e.to >= e.from);                             // d. "al" prima del "dal"
            ok = ok && !(e.replaced && e.removed);                             // e. sostituita e tolta insieme
            ok = ok && (!e.replaced || (e.replaced->date && !e.replaced->reference.empty()));   // f. sostituita senza data o riferimento
            ok = ok && (!e.removed || (e.removed->date && !e.removed->reference.empty() && !e.removed->user.empty()));   // g. tolta senza data,
                                                                                                                      //    riferimento o utente
            for (const LinkShortening& a : e.shortened)
                ok = ok && a.mark.date && !a.mark.reference.empty() && !a.mark.user.empty() && e.to &&
                     (!a.previous_to || *a.previous_to > *e.to);               // h. accorciata senza data, riferimento, utente o "al"
            for (std::size_t i = 0; i < e.rules.size(); ++i) {
                const PersonLinkRule& r = e.rules[i];
                ok = ok && (!r.days || !r.days->empty());                      // i. una regola con l'elenco dei giorni vuoto
                ok = ok && r.board.occurrence >= 1 && r.alight.occurrence >= 1;   // j. la volta 0
                ok = ok && idx.place(r.board.place) && idx.place(r.alight.place);   // k. un luogo che non c'e'
                for (std::size_t j = 0; j < i; ++j)
                    for (int w = 0; w < 7; ++w)                                // l. due regole della stessa voce con un giorno in comune
                        ok = ok && !(link_rule_covers(e.rules[j], static_cast<Weekday>(w)) && link_rule_covers(r, static_cast<Weekday>(w)));
            }
        }
        if (!ok) add(Check::PersonCardsInvalid, 15, l.src, {text_param("codice", l.card)});
    }
    // K-037: K-CTR-214 (16): i visti sull'ora che non tornano (un altro visto con lo stesso giorno e lo stesso dal, la volta 0, l'ora della
    // scheda uguale all'orario della ditta; forma sbagliata e campi mancanti li ferma lo schema, D2 dell'arbitro). Una scheda servizio che non
    // e' piu' nel registro non e' un errore: il visto finisce (D1). (17, particolare): il motivo manca o e' vuoto, solo se l'utente puo'
    // leggerlo.
    for (const PersonCard& c : p.person_cards) {
        std::set<std::pair<int, Day>> chiavi;
        for (const PersonTimeSeen& s : c.times_seen) {
            const std::vector<Param> v{text_param("codice", c.code), text_param("giorno", person_weekday_name(s.day)), date_param("dal", s.from)};
            const bool doppione = !chiavi.insert({static_cast<int>(s.day), s.from}).second;
            if (doppione || s.occurrence < 1 || s.card_time == s.company_time) add(Check::PersonCardsInvalid, 16, s.src, v);
            const bool vuoto = !s.reason || s.reason->find_first_not_of(" \t") == std::string::npos;
            if (s.reason_known && vuoto) add(Check::PersonCardsInvalid, 17, s.src, v);
        }
    }

    // Nel periodo del pacchetto: K-CTR-238 ... 244, giorno per giorno (i giorni uguali si uniscono dopo).
    const PointsCalendar cal(p, idx);
    check_person_link_days(p, idx, cal, p.manifest.period, std::string(), out);
    check_link_windows(p, idx, cal, p.manifest.period, out);   // K-035: le finestre sull'ora della scheda del legame
}

bool link_same_client_and_company(const ServiceCard& s, const PersonCard& c, const Index& idx) { return stessi_committente_e_azienda(s, c, idx); }

std::vector<LinkRuleDays> link_entry_days(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Day from) {
    std::vector<LinkRuleDays> out;
    const PersonLinks* l = person_links_of(p, c.code);
    if (!l) return out;
    const PersonLinkEntry* e = nullptr;
    for (const PersonLinkEntry& x : l->history)
        if (x.counts() && x.from == from) e = &x;
    if (!e) return out;
    out.resize(e->rules.size());
    Day fine = from;
    for (const PersonCardVersion& v : c.versions) fine = std::max(fine, v.valid.to);
    if (const std::optional<Day> fe = link_entry_end(*l, *e)) fine = std::min(fine, *fe);
    for (Day d = from; d <= fine; ++d) {
        const LinkDay ld = person_link_day(p, idx, cal, c, d);
        if (!ld.ours || !ld.rule || ld.entry != e) continue;
        const auto i = static_cast<std::size_t>(ld.rule - e->rules.data());
        if (i >= out.size()) continue;
        LinkRuleDays& r = out[i];
        if (ld.valid) {
            ++r.valid;
            if (ld.transfer) ++r.transfer;
            if (!r.first_valid) r.first_valid = d;
        } else {
            ++r.not_valid;
            if (!r.first_fault_day) {
                r.first_fault_day = d;
                r.first_fault = ld;
            }
        }
    }
    return out;
}

// --- K-035: la finestra del centro sull'ora della scheda servizio del legame -------------------------------------------------------

LinkWindow link_window_on(const Package& p, const Index& idx, const PersonCard& c, const LinkDay& ld, Day d) {
    LinkWindow out;
    if (!ld.valid) return out;
    const auto esito = [&](LinkWindowOutcome o) {
        out.outcome = o;
        return out;
    };
    if (const std::optional<PersonTripDay> t = person_trip(p, idx, c, d)) {
        out.person_time = ora_della_persona(*t);
        out.company_time = t->state != PersonTimeState::Provisional && t->company_time.has_value();
    }
    // a) Da completare: il legame finisce (andata) o comincia (ritorno) a un punto di trasbordo; l'ora al centro non e' sulla scheda A.
    if (ld.transfer) return esito(LinkWindowOutcome::ToComplete);
    const bool andata = ld.version->content.direction == Direction::Outbound;
    const Card& k = ld.card_version->card;
    const std::size_t riga = andata ? ld.alight_row : ld.board_row;
    out.card_time = k.stops[riga].time;
    // d) Luogo diverso: la riga non e' nel luogo che conta della scheda persona (solo nei giorni bloccati, dove il luogo non si controlla), o
    // quel luogo non e' riconosciuto: la sua ora non e' quella al centro, anche se fosse uguale all'orario della persona (prima di "uguale").
    const std::optional<Code> luogo = person_place(ld.version->content);
    if (!luogo || k.stops[riga].place != *luogo) return esito(LinkWindowOutcome::OtherPlace);
    // c) Uguale all'orario della persona: lo controlla gia' il K-032 (niente doppio avviso).
    if (out.person_time && *out.person_time == *out.card_time) return esito(LinkWindowOutcome::Same);
    const TripWindow w = trip_window(idx, c, *ld.version, d);
    // e) Ritorno con l'orario fisso (terapie): l'ora della riga e' quando arriva il mezzo, non quando la persona parte.
    if (!andata && w.rule_kind == WindowRuleKind::FixedTime) return esito(LinkWindowOutcome::FixedReturn);
    // f) La finestra non si controlla (i casi di K-CTR-225; con l'orario fisso senza l'orario del centro la regola si', il bordo duro no).
    if (!w.checkable()) {
        out.window_uncheckable = w.uncheckable;
        return esito(LinkWindowOutcome::Uncheckable);
    }
    // g) ... l): il bordo duro, la regola, le deroghe (mai il bordo della ditta).
    const TimeJudgment j = judge_card_time(p, c, w, d, *out.card_time);
    out.derogation = j.derogation;
    switch (j.verdict) {
        case TimeVerdict::OutsideHard: return esito(LinkWindowOutcome::OutsideHard);
        case TimeVerdict::Inside: return esito(LinkWindowOutcome::Inside);
        case TimeVerdict::Derogated: return esito(LinkWindowOutcome::Derogated);
        case TimeVerdict::OutsideRule: return esito(LinkWindowOutcome::OutsideRule);
        case TimeVerdict::Uncheckable: break;   // non succede: la finestra si controlla
    }
    out.window_uncheckable = w.uncheckable;
    return esito(LinkWindowOutcome::Uncheckable);
}

// --- K-037: l'ora della scheda servizio del legame e l'orario della ditta ------------------------------------------------------------

LinkTimeOutcome link_time_outcome(const LinkWindow& w) {
    // a) e b) Non controllabile: da completare (l'ora al centro non e' sulla scheda) o luogo diverso (la riga non e' al centro).
    if (w.outcome == LinkWindowOutcome::None) return LinkTimeOutcome::None;
    if (w.outcome == LinkWindowOutcome::ToComplete) return LinkTimeOutcome::ToComplete;
    if (w.outcome == LinkWindowOutcome::OtherPlace) return LinkTimeOutcome::OtherPlace;
    // c) L'orario della persona quel giorno non e' della ditta: nessun confronto (D3 dell'arbitro: prima di "uguale").
    if (!w.company_time || !w.person_time || !w.card_time) return LinkTimeOutcome::Provisional;
    // d) Le due ore, senza tolleranza.
    if (*w.card_time == *w.person_time) return LinkTimeOutcome::Same;
    // e) Ritorno con l'orario fisso: l'ora della riga e' quando arriva il mezzo, non quando la persona parte.
    if (w.outcome == LinkWindowOutcome::FixedReturn) return LinkTimeOutcome::FixedReturn;
    // f) Tutti gli altri esiti (fuori dal bordo duro, dentro, coperto, fuori dalla regola, finestra non controllabile): diversa.
    return LinkTimeOutcome::Different;
}

const LinkPassage& link_time_passage(const PersonLinkRule& r, Direction d) { return d == Direction::Outbound ? r.alight : r.board; }

// --- K-037: il visto sull'ora ----------------------------------------------------------------------------------------------------

namespace {

// L'ultimo giorno delle versioni della scheda persona: dopo non ci sono viaggi.
Day ultimo_giorno_della_scheda(const PersonCard& c) {
    Day ultimo = 0;
    for (const PersonCardVersion& v : c.versions) ultimo = std::max({ultimo, v.valid.to, v.content.period.to});
    return ultimo;
}

// Il primo giorno da from in poi del giorno della settimana w.
Day primo_del_giorno(Day from, Weekday w) {
    Day d = from;
    while (weekday_of(d) != w) ++d;
    return d;
}

// I giorni del giorno della settimana w, da from a to, in cui il legame vale: f(giorno) torna falso per fermarsi.
template <typename F>
void giorni_del_legame(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Weekday w, Day from, Day to, F f) {
    for (Day d = primo_del_giorno(from, w); d <= to; d += 7) {
        LinkDay ld = person_link_day(p, idx, cal, c, d);
        if (!ld.valid) continue;   // i giorni senza legame valido si saltano: non chiudono e non coprono
        LinkWindow lw = link_window_on(p, idx, c, ld, d);
        const LinkTimeOutcome o = link_time_outcome(lw);
        if (!f(LinkTimeDay{d, std::move(ld), std::move(lw), o})) return;
    }
}

}  // namespace

bool time_seen_matches(const PersonTimeSeen& s, const LinkDay& ld, const LinkWindow& lw) {
    if (!ld.valid || !ld.rule || !ld.version || link_time_outcome(lw) != LinkTimeOutcome::Different) return false;
    const LinkPassage& x = link_time_passage(*ld.rule, ld.version->content.direction);
    return ld.rule->card_id == s.card_id && x.place == s.place && x.occurrence == s.occurrence && *lw.card_time == s.card_time &&
           *lw.person_time == s.company_time;
}

bool TimeSeenState::valid_on(Day d) const {
    if (!seen || end == TimeSeenEnd::CardGone || d < seen->from || weekday_of(d) != seen->day) return false;
    if (end_day && d >= *end_day) return false;
    return !closed_from || d < *closed_from;
}

std::vector<TimeSeenState> time_seen_states(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c) {
    std::vector<TimeSeenState> out;
    const Day ultimo = ultimo_giorno_della_scheda(c);
    for (const PersonTimeSeen& s : c.times_seen) {
        TimeSeenState st;
        st.seen = &s;
        for (const PersonTimeSeen& o : c.times_seen)
            if (o.day == s.day && o.from > s.from && (!st.closed_from || o.from < *st.closed_from)) st.closed_from = o.from;
        if (!card_by_id(p, s.card_id)) {
            st.end = TimeSeenEnd::CardGone;
            out.push_back(st);
            continue;
        }
        // Fino al giorno prima della voce dopo: da li' vale quella, e la fine di questa non conta piu'.
        const Day fine = st.closed_from ? *st.closed_from - 1 : ultimo;
        giorni_del_legame(p, idx, cal, c, s.day, s.from, fine, [&](const LinkTimeDay& g) {
            if (time_seen_matches(s, g.ld, g.lw)) return true;
            st.end = TimeSeenEnd::Changed;
            st.end_day = g.day;
            st.end_outcome = g.outcome;
            return false;
        });
        out.push_back(st);
    }
    return out;
}

const TimeSeenState* time_seen_on(const std::vector<TimeSeenState>& states, Day d) {
    const Weekday w = weekday_of(d);
    const TimeSeenState* out = nullptr;
    for (const TimeSeenState& s : states)
        if (s.seen->day == w && s.seen->from <= d && (!out || s.seen->from > out->seen->from)) out = &s;
    return out;
}

bool time_seen_silences(const std::vector<TimeSeenState>& states, const LinkDay& ld, const LinkWindow& lw, Day d) {
    const TimeSeenState* s = time_seen_on(states, d);
    return s && s->valid_on(d) && time_seen_matches(*s->seen, ld, lw);
}

std::optional<LinkTimeDay> first_link_time_day(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Weekday w,
                                               Day from) {
    std::optional<LinkTimeDay> out;
    giorni_del_legame(p, idx, cal, c, w, from, ultimo_giorno_della_scheda(c), [&](const LinkTimeDay& g) {
        out = g;
        return false;
    });
    return out;
}

std::optional<LinkTimeDay> first_different_day(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, Weekday w,
                                               Day from) {
    std::optional<LinkTimeDay> out;
    giorni_del_legame(p, idx, cal, c, w, from, ultimo_giorno_della_scheda(c), [&](const LinkTimeDay& g) {
        if (g.outcome != LinkTimeOutcome::Different) return true;
        out = g;
        return false;
    });
    return out;
}

void check_link_windows(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange periodo, std::vector<Problem>& out) {
    if (!p.has_person_cards || p.person_links.empty()) return;
    std::vector<const PersonCard*> ordine;
    for (const PersonCard& c : p.person_cards) ordine.push_back(&c);
    std::stable_sort(ordine.begin(), ordine.end(), [](const PersonCard* a, const PersonCard* b) { return a->code < b->code; });
    // I viaggi contati, con la posizione: la regola del legame del primo giorno contato.
    struct Conto {
        TripCount n;
        Source src;
        void add(Day d, const Source& s) {
            if (!n.trips) src = s;
            n.add(d);
        }
    };
    // K-037: l'ora diversa, per passaggio (luogo e volta) e coppia di ore (l'ora della scheda, l'orario della ditta).
    using ChiaveOra = std::tuple<Code, int, Minutes, Minutes>;
    struct Conti {
        Conto duro, fuori, scaduta;   // K-CTR-219 v2, 220 v2, 220 v3
        Day fine = 0;                 // 220 v3: la fine della deroga finita piu' recente
        std::map<ChiaveOra, Conto> ora;   // K-CTR-245
        bool andata = true;
    };
    for (const PersonCard* cp : ordine) {
        const PersonCard& c = *cp;
        if (!person_links_of(p, c.code)) continue;
        std::map<Code, Conti> per_scheda;   // per scheda servizio (codice del registro)
        const std::vector<TimeSeenState> visti = time_seen_states(p, idx, cal, c);   // K-037: i visti sull'ora
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const LinkDay ld = person_link_day(p, idx, cal, c, d);
            if (!ld.valid) continue;
            const LinkWindow lw = link_window_on(p, idx, c, ld, d);
            // K-037: dalle due ore soltanto (mai dagli esiti delle deroghe), prima e indipendente dagli esiti del K-035. Il visto sull'ora spegne
            // soltanto questo avviso.
            if (link_time_outcome(lw) == LinkTimeOutcome::Different && !time_seen_silences(visti, ld, lw, d)) {
                const Direction verso = ld.version->content.direction;
                const LinkPassage& x = link_time_passage(*ld.rule, verso);
                Conti& k = per_scheda[ld.card->code];
                k.andata = verso == Direction::Outbound;
                k.ora[ChiaveOra{x.place, x.occurrence, *lw.card_time, *lw.person_time}].add(d, ld.rule->src);
            }
            if (lw.outcome != LinkWindowOutcome::OutsideHard && lw.outcome != LinkWindowOutcome::OutsideRule) continue;
            Conti& k = per_scheda[ld.card->code];
            if (lw.outcome == LinkWindowOutcome::OutsideHard) {
                k.duro.add(d, ld.rule->src);
            } else if (lw.derogation) {
                k.scaduta.add(d, ld.rule->src);
                k.fine = std::max(k.fine, lw.derogation->range.to);
            } else {
                k.fuori.add(d, ld.rule->src);
            }
        }
        for (const auto& voce : per_scheda) {
            const Code& scheda = voce.first;   // un nome vero, non un legame strutturato: la lambda sotto lo usa (C++17)
            const Conti& k = voce.second;
            const auto par = [&](const TripCount& n) {
                std::vector<Param> v{text_param("scheda", c.code), ref_param("scheda_servizio", Element::ServiceCard, scheda)};
                for (Param& x : n.params()) v.push_back(std::move(x));
                return v;
            };
            if (k.duro.n.trips) out.push_back(Problem{Check::WindowOutsideHard, 2, k.duro.src, par(k.duro.n)});
            if (k.fuori.n.trips) out.push_back(Problem{Check::WindowCompanyOutsideRule, 2, k.fuori.src, par(k.fuori.n)});
            if (k.scaduta.n.trips) {
                std::vector<Param> v = par(k.scaduta.n);
                v.push_back(date_param("fine", k.fine));
                out.push_back(Problem{Check::WindowCompanyOutsideRule, 3, k.scaduta.src, std::move(v)});
            }
            for (const auto& o : k.ora) {
                std::vector<Param> v = par(o.second.n);
                v.push_back(text_param("luogo", std::get<0>(o.first)));
                v.push_back(number_param("volta", std::get<1>(o.first)));
                v.push_back(time_param("ora_scheda", std::get<2>(o.first)));
                v.push_back(time_param("orario_ditta", std::get<3>(o.first)));
                out.push_back(Problem{Check::LinkTimeDifferent, k.andata ? 0 : 1, o.second.src, std::move(v)});
            }
        }
    }
}

void check_person_link_days(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange periodo, const std::string& only_card,
                            std::vector<Problem>& out) {
    if (!p.has_person_cards) return;
    const auto add = [&](Check c, int variant, const Source& where, std::vector<Param> params) {
        out.push_back(Problem{c, variant, where, std::move(params)});
    };
    // Con una scheda sola: solo i problemi dei legami su quella scheda.
    const auto scelta = [&](const LinkDay& ld) {
        if (only_card.empty()) return true;
        if (ld.card) return ld.card->code == only_card || ld.card->id == only_card;
        return ld.rule && ld.rule->card_id == only_card;
    };
    std::map<const CardVersion*, CardGiri> giri;
    // K-CTR-244: i legami validi della stessa persona in un giorno e verso.
    struct Valido {
        const PersonCard* card;
        const PersonLinkRule* rule;
        Code service;
        std::size_t from, to;
    };
    std::map<std::tuple<Code, Day, Direction>, std::vector<Valido>> validi;
    // K-CTR-243: la proposta (senza candidati) per scheda persona, versione, giorno della settimana, casa e versioni in vigore delle schede.
    std::map<std::tuple<Code, int, int, Code, std::vector<const CardVersion*>>, LinkDayProposal> proposte;
    std::vector<const PersonCard*> ordine;
    for (const PersonCard& c : p.person_cards) ordine.push_back(&c);
    std::stable_sort(ordine.begin(), ordine.end(), [](const PersonCard* a, const PersonCard* b) { return a->code < b->code; });
    for (const PersonCard* cp : ordine) {
        const PersonCard& c = *cp;
        const Code chi = person_now(p, c.person);
        const Param sp = text_param("scheda", c.code), pp = text_param("persona", chi);
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const LinkDay ld = person_link_day(p, idx, cal, c, d);
            if (!ld.ours) continue;
            if (!ld.rule) {
                if (!only_card.empty()) continue;
                // K-CTR-240 (legame mancante) solo senza nessuna regola quel giorno, mai nei giorni da decidere ne' in quelli con K-CTR-230, 237
                // o 213 (cambio 1 dell'arbitro).
                if (ld.undecided || ld.blocked) continue;
                add(Check::LinkMissing, 0, c.src, {sp, pp, days_param("giorni", d)});
                // K-CTR-243: forse la stessa casa con due codici.
                if (ld.home_stop.kind != PersonStopKind::Home) continue;
                std::vector<const CardVersion*> in_vigore;
                for (const ServiceCard& s : p.service_cards)
                    if (s.client.code == c.client.code)
                        if (const CardVersion* v = card_version_on(s, d)) in_vigore.push_back(v);
                const auto chiave = std::make_tuple(c.code, ld.version->number, static_cast<int>(weekday_of(d)), ld.home_stop.place, in_vigore);
                auto it = proposte.find(chiave);
                if (it == proposte.end())
                    it = proposte.emplace(chiave, link_day_proposal(p, idx, cal, c, *ld.version, weekday_of(d), d)).first;
                const LinkDayProposal& g = it->second;
                if (!g.candidates.empty()) continue;
                // Variante 0 all'andata (la casa, poi il luogo della persona), 1 al ritorno (il luogo della persona, poi la casa): K-035, punto 0.
                const int verso = ld.version->content.direction == Direction::Return ? 1 : 0;
                for (const LinkSameHome& h : g.same_home)
                    add(Check::LinkMaybeSameHome, verso, c.src,
                        {sp, pp, ref_param("scheda_servizio", Element::ServiceCard, h.card->code), text_param("luogo", h.place),
                         number_param("volta", h.occurrence), text_param("casa", ld.home_stop.place), days_param("giorni", d)});
                continue;
            }
            const PersonLinkRule& r = *ld.rule;
            if (!scelta(ld)) continue;
            if (ld.fault != LinkFault::None) {
                // Nei giorni da decidere tacciono le varianti di giorno di K-CTR-238; nei giorni bloccati le varianti 4 e 5 (non si calcolano).
                if (ld.undecided && link_fault_of_day(ld.fault)) continue;
                if (ld.blocked && (ld.fault == LinkFault::HomeChanged || ld.fault == LinkFault::PlaceChanged)) continue;
                const Check k = link_fault_check(ld.fault);
                const int var = link_fault_variant(ld.fault);
                std::vector<Param> par = {sp, pp};
                if (ld.card) par.push_back(ref_param("scheda_servizio", Element::ServiceCard, ld.card->code));
                else par.push_back(text_param("scheda_servizio", r.card_id));
                switch (ld.fault) {
                    case LinkFault::NotRunning:
                    case LinkFault::BoardAfterAlight: par.push_back(number_param("versione", ld.card_version->number)); break;
                    case LinkFault::Replaced: par.push_back(ref_param("ditta", Element::ServiceCard, ld.replaced_by->code)); break;
                    case LinkFault::CompanyCardOut: par.push_back(text_param("committente", ld.client_card)); break;
                    case LinkFault::HomeChanged:
                    case LinkFault::PlaceChanged: par.push_back(text_param("luogo", ld.place)); break;
                    case LinkFault::PassageCount:
                        par.push_back(text_param("luogo", ld.place));
                        par.push_back(number_param("volta", ld.occurrence));
                        par.push_back(number_param("confermata", r.version));
                        par.push_back(number_param("volte_prima", ld.count_confirmed));
                        par.push_back(number_param("versione", ld.card_version->number));
                        par.push_back(number_param("volte", ld.count_now));
                        break;
                    case LinkFault::ConfirmedGone:
                        par.push_back(number_param("confermata", r.version));
                        par.push_back(number_param("versione", ld.card_version->number));
                        break;
                    default: break;
                }
                par.push_back(days_param("giorni", d));
                add(k, var, r.src, std::move(par));
                continue;
            }
            if (!ld.valid) continue;
            const bool andata = ld.version->content.direction == Direction::Outbound;
            const Param scp = ref_param("scheda_servizio", Element::ServiceCard, ld.card->code);
            // K-CTR-241: da completare (fino a, o da, un punto di trasbordo), +2 se autorizzato solo a voce.
            if (ld.transfer)
                add(Check::LinkToComplete, (andata ? 0 : 1) + (ld.verbal ? 2 : 0), r.src,
                    {sp, pp, scp, text_param("luogo", andata ? r.alight.place : r.board.place), days_param("giorni", d)});
            // K-CTR-242 (particolare): la scheda persona vuole l'accompagnatore e la scheda servizio non l'ha sui tratti della persona. Solo con il
            // dato noto (vuoto a chi non puo' leggerlo).
            if (ld.version->content.escort == true) {
                auto g = giri.find(ld.card_version);
                if (g == giri.end()) g = giri.emplace(ld.card_version, card_giri(ld.card_version->card, idx)).first;
                bool manca = false;
                for (std::size_t i = ld.board_row; i < ld.alight_row && i < g->second.escort.size(); ++i) manca = manca || !g->second.escort[i];
                if (manca) add(Check::LinkEscortMissing, 0, r.src, {sp, pp, scp, days_param("giorni", d)});
            }
            validi[{chi, d, ld.version->content.direction}].push_back(Valido{&c, &r, ld.card->code, ld.board_row, ld.alight_row});
        }
    }
    // K-CTR-244: la stessa persona con due legami validi diversi nello stesso giorno e verso (es. due schede persona di persone unite).
    if (!only_card.empty()) return;
    for (const auto& [k, v] : validi) {
        bool diversi = false;
        for (std::size_t i = 1; i < v.size(); ++i)
            diversi = diversi || std::tie(v[i].service, v[i].from, v[i].to) != std::tie(v[0].service, v[0].from, v[0].to);
        if (!diversi) continue;
        std::set<Code> sp;
        for (const Valido& x : v) sp.insert(x.card->code);
        std::string elenco;
        for (const Code& x : sp) elenco += (elenco.empty() ? "" : ", ") + x;
        add(Check::LinkTwoLinks, 0, v.front().card->src,
            {text_param("persona", std::get<0>(k)), text_param("verso", std::get<2>(k) == Direction::Outbound ? "andata" : "ritorno"),
             text_param("schede", elenco), days_param("giorni", std::get<1>(k))});
    }
}

}  // namespace kzero
