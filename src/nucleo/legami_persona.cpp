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

int link_fault_b_variant(LinkFault f) {
    switch (f) {
        case LinkFault::None: return 0;
        case LinkFault::NotRunning: return 8;
        case LinkFault::NoVersion: return 9;
        case LinkFault::NotInRegister: return 10;
        case LinkFault::Replaced: return 11;
        case LinkFault::HomeChanged:
        case LinkFault::PlaceChanged: return 12;
        case LinkFault::CompanyCardOut: return 13;
        case LinkFault::OtherClientOrCompany: return 14;
        case LinkFault::PassageCount: return 3;
        case LinkFault::ConfirmedGone: return 4;
        case LinkFault::BoardAfterAlight: return 5;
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

// La scheda di una parte del legame (A o B) nel giorno d: nel registro, stesso committente e stessa azienda (ogni giorno: anche un registro
// riletto con un altro contratto), versione in vigore, gira (prima sostituita o fuori dai conti, poi "non gira", come nel K-027), la versione
// confermata, gli stessi passaggi (lo stesso numero di volte del luogo; mai riagganciati), la salita prima della discesa.
LinkFault controlla_scheda(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, const std::string& card_id, int version,
                           const LinkPassage& board, const LinkPassage& alight, Day d, LinkCardDay& out) {
    const auto guasto = [&](LinkFault f) {
        out.fault = f;
        return f;
    };
    const ServiceCard* s = card_by_id(p, card_id);
    if (!s) return guasto(LinkFault::NotInRegister);
    out.card = s;
    if (!stessi_committente_e_azienda(*s, c, idx)) return guasto(LinkFault::OtherClientOrCompany);
    const CardVersion* sv = card_version_on(*s, d);
    if (!sv) return guasto(LinkFault::NoVersion);
    out.card_version = sv;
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
    const CardVersion* confermata = card_version_number(*s, version);
    if (!confermata) return guasto(LinkFault::ConfirmedGone);
    for (const LinkPassage* q : {&board, &alight}) {
        const int prima = card_place_count(confermata->card, q->place), ora = card_place_count(sv->card, q->place);
        if (prima != ora || q->occurrence < 1 || q->occurrence > ora) {
            out.place = q->place;
            out.count_confirmed = prima;
            out.count_now = ora;
            out.occurrence = q->occurrence;
            return guasto(LinkFault::PassageCount);
        }
    }
    const std::size_t sale = *card_passage(sv->card, board.place, board.occurrence);
    const std::size_t scende = *card_passage(sv->card, alight.place, alight.occurrence);
    if (sale >= scende) return guasto(LinkFault::BoardAfterAlight);
    out.board_row = sale;
    out.alight_row = scende;
    return LinkFault::None;
}

// K-038: la catena nel giorno d (il legame A vale ed e' al trasbordo). L'altra ditta: niente da controllare (consegna o riceve all'ora di A).
// La parte B: la regola sola di controlla_scheda, poi i luoghi (salvo nei giorni bloccati, come per A): all'andata sale al trasbordo dove A
// finisce e scende al luogo della scheda persona; al ritorno sale al luogo della scheda persona e scende al trasbordo dove A comincia.
void parte_b(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, const Lati& l, const PersonLinkRule& r, LinkDay& out,
             Day d) {
    const Card& ka = out.card_version->card;
    out.time_a = ka.stops[l.andata ? out.alight_row : out.board_row].time;
    if (r.other_company) {
        out.chain = LinkChain::OtherCompany;
        return;
    }
    out.chain = LinkChain::PartB;
    const LinkPartB& b = *r.part_b;
    if (controlla_scheda(p, idx, cal, c, b.card_id, b.version, b.board, b.alight, d, out.b) != LinkFault::None) return;
    if (!out.blocked) {
        const Code& trasbordo = l.andata ? r.alight.place : r.board.place;
        const Code& b_trasbordo = l.andata ? b.board.place : b.alight.place;
        const Code& b_centro = l.andata ? b.alight.place : b.board.place;
        if (b_trasbordo != trasbordo || b_centro != l.centro.place) {
            out.b.place = b_trasbordo != trasbordo ? b_trasbordo : b_centro;
            out.b.fault = LinkFault::PlaceChanged;
            return;
        }
    }
    const Card& kb = out.b.card_version->card;
    out.valid_b = true;
    out.time_b_transfer = kb.stops[l.andata ? out.b.board_row : out.b.alight_row].time;
    out.time_b_center = kb.stops[l.andata ? out.b.alight_row : out.b.board_row].time;
    out.wait = l.andata ? out.time_b_transfer - out.time_a : out.time_a - out.time_b_transfer;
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
    // La scheda A: la regola sola di controlla_scheda (la stessa della parte B), nello stesso ordine di sempre.
    LinkCardDay a;
    if (controlla_scheda(p, idx, cal, c, r.card_id, r.version, r.board, r.alight, d, a) != LinkFault::None) {
        out.card = a.card;
        out.card_version = a.card_version;
        out.replaced_by = a.replaced_by;
        out.client_card = a.client_card;
        out.place = a.place;
        out.count_confirmed = a.count_confirmed;
        out.count_now = a.count_now;
        out.occurrence = a.occurrence;
        return guasto(a.fault);
    }
    out.card = a.card;
    out.card_version = a.card_version;
    const CardVersion* sv = a.card_version;
    const std::size_t sale = a.board_row;
    const std::size_t scende = a.alight_row;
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
    if (out.transfer && r.completed()) parte_b(p, idx, cal, c, l, r, out, d);
    return out;
}

// --- Le persone legate a bordo ------------------------------------------------------------------------------------------------------

LinkedRides linked_rides(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range) {
    return linked_on_board(p, idx, cal, range).rides;
}

LinkedOnBoard linked_on_board(const Package& p, const Index& idx, const PointsCalendar& cal, DateRange range) {
    LinkedOnBoard tutto;
    LinkedRides& out = tutto.rides;
    if (!p.has_person_cards || p.person_links.empty()) return tutto;
    for (const PersonCard& c : p.person_cards) {
        if (!person_links_of(p, c.code)) continue;
        const Code chi = person_now(p, c.person);
        for (Day d = range.from; d <= range.to; ++d) {
            const LinkDay ld = person_link_day(p, idx, cal, c, d);
            if (!ld.valid) continue;
            out[{ld.card_version, d}].push_back(LinkedRide{chi, c.code, ld.board_row, ld.alight_row});
            if (ld.chain == LinkChain::None) continue;
            // K-042: la catena. Con la parte B che vale la persona e' anche sulla B, dalla riga dove sale a quella dove scende (andata: dal
            // trasbordo al centro; ritorno: dal centro al trasbordo; controlla_scheda: la salita viene prima della discesa).
            LinkedChain k;
            k.person = chi;
            k.card = c.code;
            k.a = ld.card_version;
            k.a_row = ld.version->content.direction == Direction::Outbound ? ld.alight_row : ld.board_row;
            k.other_company = ld.chain == LinkChain::OtherCompany;
            if (ld.chain == LinkChain::PartB && ld.valid_b) {
                out[{ld.b.card_version, d}].push_back(LinkedRide{chi, c.code, ld.b.board_row, ld.b.alight_row});
                k.b = ld.b.card_version;
                k.b_row = ld.version->content.direction == Direction::Outbound ? ld.b.board_row : ld.b.alight_row;
                k.wait = ld.wait;
            }
            tutto.chains[d].push_back(k);
        }
    }
    for (auto& [d, v] : tutto.chains)
        std::sort(v.begin(), v.end(), [](const LinkedChain& a, const LinkedChain& b) { return std::tie(a.person, a.card) < std::tie(b.person, b.card); });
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
    return tutto;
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

namespace {

// K-038: la proposta del completamento per il giorno della settimana w, nel giorno d in cui il legame vale ed e' da completare (ld).
LinkDayProposal proposta_catena(const Package& p, const Index& idx, const PointsCalendar& cal, const PersonCard& c, const PersonCardVersion& v, Weekday w,
                                Day d, const LinkDay& ld) {
    LinkDayProposal out;
    out.weekday = w;
    out.day = d;
    if (const std::optional<PersonTripDay> t = person_trip(p, idx, c, d)) {
        out.undecided = t->who.who == TripWho::Undecided;
        out.person_time = ora_della_persona(*t);
    }
    const Lati l = lati(p, c, v, d);
    const PersonLinkRule& r = *ld.rule;
    out.chain_rule = &r;
    out.home_place = l.casa.place;
    out.center_place = l.centro.place;
    out.home_is_home = l.casa.kind == PersonStopKind::Home;
    out.transfer_place = l.andata ? r.alight.place : r.board.place;
    out.verbal = ld.verbal;
    out.time_a = ld.card_version->card.stops[l.andata ? ld.alight_row : ld.board_row].time;
    if (ld.blocked) {
        // Il luogo della scheda persona non si sa (K-CTR-230, 237, 213): nessuna scheda B si puo' cercare.
        out.block = l.centro.kind == PersonStopKind::NoHome ? LinkBlock::NoHome : l.centro.kind == PersonStopKind::Undecided ? LinkBlock::Undecided
                                                                                                                              : LinkBlock::TextSide;
        if (l.casa.kind == PersonStopKind::NoHome) out.block = LinkBlock::NoHome;
        else if (l.casa.kind == PersonStopKind::Undecided) out.block = LinkBlock::Undecided;
        return out;
    }
    for (const auto& [s, sv] : schede_della_proposta(p, idx, cal, c, w, d)) {
        if (s->id == r.card_id) continue;   // la scheda B e' un'altra scheda
        const Card& k = sv->card;
        for (std::size_t i = 0; i < k.stops.size(); ++i)
            for (std::size_t j = i + 1; j < k.stops.size(); ++j) {
                LinkChainCandidate x;
                if (l.andata) {
                    if (k.stops[i].place != out.transfer_place || k.stops[j].place != out.center_place || k.stops[i].time < out.time_a) continue;
                    x.time_transfer = k.stops[i].time;
                    x.time_center = k.stops[j].time;
                    x.wait = x.time_transfer - out.time_a;
                } else {
                    if (k.stops[i].place != out.center_place || k.stops[j].place != out.transfer_place || k.stops[j].time > out.time_a) continue;
                    x.time_transfer = k.stops[j].time;
                    x.time_center = k.stops[i].time;
                    x.wait = out.time_a - x.time_transfer;
                }
                x.card = s;
                x.version = sv;
                x.board = LinkPassage{k.stops[i].place, card_occurrence(k, i)};
                x.alight = LinkPassage{k.stops[j].place, card_occurrence(k, j)};
                x.board_row = i;
                x.alight_row = j;
                if (out.person_time) x.distance = std::abs(x.time_center - *out.person_time);
                out.chain.push_back(x);
            }
    }
    std::stable_sort(out.chain.begin(), out.chain.end(), [](const LinkChainCandidate& a, const LinkChainCandidate& b) {
        if (a.wait != b.wait) return a.wait < b.wait;
        const bool da = a.distance.has_value(), db = b.distance.has_value();
        if (da != db) return da;
        if (da && *a.distance != *b.distance) return *a.distance < *b.distance;
        return std::tie(a.card->code, a.board_row, a.alight_row) < std::tie(b.card->code, b.board_row, b.alight_row);
    });
    return out;
}

// La regola della voce e' da completare: la scheda A finisce (all'andata) o comincia (al ritorno) a un punto di trasbordo autorizzato e nessun
// completamento e' scritto.
bool regola_da_completare(const Index& idx, const PersonCard& c, const PersonLinkRule& r) {
    if (r.completed() || c.versions.empty()) return false;
    const bool andata = c.versions.front().content.direction == Direction::Outbound;
    return link_transfer_place(idx, andata ? r.alight.place : r.board.place).has_value();
}

}  // namespace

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
        const PersonLinkEntry* voce = nullptr;
        if (const PersonLinks* l = person_links_of(p, c.code)) {
            voce = link_entry_on(*l, from);
            x.has_link = voce && !voce->rules.empty();
        }
        // K-038: la regola da completare il --dal (si guarda nei giorni sotto: deve valere, ed essere al trasbordo, in qualche giorno).
        const bool da_completare =
            x.has_link && x.version && std::any_of(voce->rules.begin(), voce->rules.end(), [&](const PersonLinkRule& r) { return regola_da_completare(idx, c, r); });
        if (da_completare) {
            const PersonCardVersion& v = *x.version;
            const std::optional<Day> fine_voce = link_entry_end(*person_links_of(p, c.code), *voce);
            for (int i = 0; i < 7; ++i) {
                const Weekday w = static_cast<Weekday>(i);
                if (!v.content.has_day(w)) continue;
                Day day = std::max(from, v.valid.from);
                while (day <= v.valid.to && weekday_of(day) != w) ++day;
                const Day fine = fine_voce ? std::min(v.valid.to, *fine_voce) : v.valid.to;
                for (; day <= fine; day += 7) {
                    const LinkDay ld = person_link_day(p, idx, cal, c, day);
                    if (ld.entry != voce || !ld.valid || !ld.transfer || !ld.rule || ld.rule->completed()) continue;
                    x.days.push_back(proposta_catena(p, idx, cal, c, v, w, day, ld));
                    break;
                }
            }
            x.to_complete = !x.days.empty();
            if (x.to_complete) {
                // Le regole pronte: i giorni con una scheda B sola, uniti per regola e scheda B (i giorni sempre scritti).
                for (const LinkDayProposal& g : x.days) {
                    if (g.block != LinkBlock::None || g.chain.size() != 1) continue;
                    const LinkChainCandidate& k = g.chain.front();
                    PersonLinkRule* r = nullptr;
                    for (PersonLinkRule& y : x.ready)
                        if (y.card_id == g.chain_rule->card_id && y.version == g.chain_rule->version && y.board.place == g.chain_rule->board.place &&
                            y.board.occurrence == g.chain_rule->board.occurrence && y.alight.place == g.chain_rule->alight.place &&
                            y.alight.occurrence == g.chain_rule->alight.occurrence && y.part_b->card_id == k.card->id &&
                            y.part_b->version == k.version->number && y.part_b->board.place == k.board.place &&
                            y.part_b->board.occurrence == k.board.occurrence && y.part_b->alight.place == k.alight.place &&
                            y.part_b->alight.occurrence == k.alight.occurrence)
                            r = &y;
                    if (!r) {
                        PersonLinkRule n = *g.chain_rule;
                        n.days = Weekdays();
                        n.part_b = LinkPartB{k.card->id, k.version->number, k.board, k.alight};
                        x.ready.push_back(n);
                        r = &x.ready.back();
                    }
                    r->days->add(g.weekday);
                }
                out.push_back(x);
                continue;
            }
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

// K-038: il pezzo che comincia dopo la "/" in "q" e' l'inizio della coda del completamento ("scheda b: ..." o "altra ditta", "altra ditta: ...").
enum class Coda { No, PartB, OtherCompany };
Coda coda_in(const std::string& v, std::size_t q) {
    const std::size_t fine = v.find('/', q + 1);
    const std::string pezzo = pulito(v.substr(q + 1, fine == std::string::npos ? std::string::npos : fine - q - 1));
    const std::size_t due = pezzo.find(':');
    const std::string parola = normalize_name(pulito(pezzo.substr(0, due)));
    if (parola == "SCHEDA B" && due != std::string::npos) return Coda::PartB;
    if (parola == "ALTRA DITTA") return Coda::OtherCompany;
    return Coda::No;
}
// La prima "/" dopo "da" che apre la coda (npos: nessuna).
std::size_t inizio_coda(const std::string& v, std::size_t da) {
    for (std::size_t q = v.find('/', da); q != std::string::npos; q = v.find('/', q + 1))
        if (coda_in(v, q) != Coda::No) return q;
    return std::string::npos;
}

// "<scheda> / <luogo> [/ <volta>] -> <luogo> [/ <volta>] [/ <giorni>]" (la parte B senza giorni)
std::optional<LinkLinesFault> leggi_parte(const std::string& v, std::string& card, LinkPassage& board, LinkPassage& alight, bool& board_occurrence,
                                          bool& alight_occurrence, std::optional<Weekdays>* days, bool volte_scritte) {
    const std::size_t freccia = v.find("->");
    if (freccia == std::string::npos || v.find("->", freccia + 2) != std::string::npos) return LinkLinesFault::Syntax;
    const std::vector<std::string> sx = dividi(v.substr(0, freccia), '/');
    const std::vector<std::string> dx = dividi(v.substr(freccia + 2), '/');
    if (sx.size() < 2 || sx.size() > 3 || sx[0].empty() || sx[0].size() > 300 || !codice_valido(sx[1])) return LinkLinesFault::Syntax;
    card = sx[0];
    board.place = sx[1];
    if (sx.size() == 3) {
        if (!cifra(sx[2])) return LinkLinesFault::Syntax;
        if (const auto f = volta(sx[2], board.occurrence)) return f;
        board_occurrence = true;
    }
    if (dx.empty() || dx.size() > 3 || !codice_valido(dx[0])) return LinkLinesFault::Syntax;
    alight.place = dx[0];
    std::size_t i = 1;
    if (i < dx.size() && cifra(dx[i])) {
        if (const auto f = volta(dx[i], alight.occurrence)) return f;
        alight_occurrence = true;
        ++i;
    }
    if (i < dx.size()) {
        if (!days || i + 1 != dx.size()) return LinkLinesFault::Syntax;
        const std::optional<Weekdays> g = parse_weekdays(dx[i]);
        if (!g) return LinkLinesFault::Day;
        *days = *g;
    }
    if (volte_scritte && (!board_occurrence || !alight_occurrence)) return LinkLinesFault::Syntax;   // le righe pronte scrivono le volte
    return std::nullopt;
}

// La riga di una regola: la parte A, poi (K-038) la coda del completamento.
std::optional<LinkLinesFault> leggi_regola(const std::string& riga, LinkLine& out, bool volte_scritte) {
    const std::size_t prima = riga.find('/');
    const std::size_t q = prima == std::string::npos ? std::string::npos : inizio_coda(riga, prima);
    if (q != std::string::npos) {
        const std::string coda = riga.substr(q + 1);
        // Un'altra coda dopo la prima: scheda b e altra ditta insieme (o due volte la stessa). La parte B, un ID libero, non ha "/".
        const std::size_t altra = inizio_coda(riga, q + 1);
        if (altra != std::string::npos) {
            out.both = true;
            out.other_company = true;
        }
        if (coda_in(riga, q) == Coda::PartB) {
            LinkLinePartB b;
            const std::size_t due = coda.find(':');
            const std::string resto = coda.substr(due + 1, altra == std::string::npos ? std::string::npos : altra - q - due - 2);
            if (const auto f = leggi_parte(resto, b.card, b.board, b.alight, b.board_occurrence, b.alight_occurrence, nullptr, volte_scritte)) return f;
            out.part_b = b;
        } else {
            out.other_company = true;
            const std::string pezzo = pulito(coda.substr(0, altra == std::string::npos ? std::string::npos : altra - q - 1));
            const std::size_t due = pezzo.find(':');
            if (due != std::string::npos) {
                const std::string az = pulito(pezzo.substr(due + 1));
                if (!codice_valido(az)) return LinkLinesFault::Syntax;
                out.company = az;
            }
        }
    }
    const std::string v = riga.substr(0, q);
    return leggi_parte(v, out.card, out.board, out.alight, out.board_occurrence, out.alight_occurrence, &out.days, volte_scritte);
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

    // K-CTR-214 (15): i legami scritti a mano che non tornano. Ogni causa su una riga sua (docs/controlli.md, cause a-r).
    std::set<Code> schede;
    std::map<Code, const PersonCard*> per_codice;
    for (const PersonCard& c : p.person_cards) {
        schede.insert(c.code);
        per_codice[c.code] = &c;
    }
    std::set<Code> elenchi;
    for (const PersonLinks& l : p.person_links) {
        bool ok = true;
        const PersonCard* sp = schede.count(l.card) ? per_codice[l.card] : nullptr;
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
                // K-038: il completamento.
                ok = ok && !(r.part_b && r.other_company);                     // m. scheda B e altra ditta insieme
                if (r.part_b) {
                    const LinkPartB& b = *r.part_b;
                    ok = ok && b.board.occurrence >= 1 && b.alight.occurrence >= 1;   // n. la volta 0 nella parte B
                    ok = ok && idx.place(b.board.place) && idx.place(b.alight.place);   // o. un luogo della parte B che non c'e'
                    // r. la parte B non tocca il trasbordo della parte A: all'andata sale dove A scende, al ritorno scende dove A sale (il
                    //    verso della scheda persona non cambia mai).
                    if (sp && !sp->versions.empty()) {
                        const bool andata = sp->versions.front().content.direction == Direction::Outbound;
                        ok = ok && (andata ? b.board.place == r.alight.place : b.alight.place == r.board.place);
                    }
                }
                if (r.other_company && r.other_company->company) {
                    const Code& az = *r.other_company->company;
                    ok = ok && idx.company(az);                                // p. l'azienda dell'altra ditta non c'e' in aziende.json
                    const Contract* k = sp ? idx.contract(sp->contract.code) : nullptr;
                    ok = ok && !(k && k->company.code == az);                  // q. l'altra ditta e' l'azienda del contratto della scheda persona
                }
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
            // K-038: la catena (solo nei giorni da completare con il completamento scritto).
            if (ld.chain != LinkChain::None) {
                if (ld.chain_complete()) {
                    ++r.chain_valid;
                    if (!r.first_chain_valid) r.first_chain_valid = d;
                    if (ld.valid_b && ld.wait < 0) ++r.chain_b_before;
                } else {
                    ++r.chain_b_not_valid;
                    if (!r.first_b_fault_day) {
                        r.first_b_fault_day = d;
                        r.first_b_fault = ld;
                    }
                }
            }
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

std::optional<LinkTimeCard> link_time_card(const LinkDay& ld) {
    if (!ld.valid || !ld.rule || !ld.version) return std::nullopt;
    const bool andata = ld.version->content.direction == Direction::Outbound;
    LinkTimeCard out;
    if (!ld.transfer) {
        out.card = ld.card;
        out.card_version = ld.card_version;
        out.row = andata ? ld.alight_row : ld.board_row;
        out.card_id = ld.rule->card_id;
        out.passage = andata ? ld.rule->alight : ld.rule->board;
        return out;
    }
    // K-039: la catena con la scheda B che vale: l'ora al centro e' sulla B (andata: dove la persona scende da B; ritorno: dove sale su B).
    if (ld.chain != LinkChain::PartB || !ld.valid_b || !ld.rule->part_b) return std::nullopt;
    out.card = ld.b.card;
    out.card_version = ld.b.card_version;
    out.row = andata ? ld.b.alight_row : ld.b.board_row;
    out.card_id = ld.rule->part_b->card_id;
    out.passage = andata ? ld.rule->part_b->alight : ld.rule->part_b->board;
    out.part_b = true;
    return out;
}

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
    // a) Da completare: il legame finisce (andata) o comincia (ritorno) a un punto di trasbordo e l'ora al centro non e' su una nostra scheda:
    // nessun completamento, l'altra ditta (K-038) o la parte B che non vale quel giorno. Con la scheda B che vale, l'ora e' quella della B
    // (K-039): da qui in poi le stesse regole, nello stesso ordine, sulla riga della scheda dell'ora.
    const std::optional<LinkTimeCard> ora = link_time_card(ld);
    if (!ora) {
        if (ld.chain == LinkChain::OtherCompany) out.chain = LinkChainReason::OtherCompany;
        else if (ld.chain == LinkChain::PartB) out.chain = LinkChainReason::PartBNotValid;
        return esito(LinkWindowOutcome::ToComplete);
    }
    const bool andata = ld.version->content.direction == Direction::Outbound;
    const Card& k = ora->card_version->card;
    const std::size_t riga = ora->row;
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
    if (w.outcome == LinkWindowOutcome::ToComplete) {
        switch (w.chain) {
            case LinkChainReason::OtherCompany: return LinkTimeOutcome::OtherCompany;
            case LinkChainReason::PartBNotValid: return LinkTimeOutcome::PartBNotValid;
            case LinkChainReason::None: break;
        }
        return LinkTimeOutcome::ToComplete;
    }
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
    if (link_time_outcome(lw) != LinkTimeOutcome::Different) return false;
    const std::optional<LinkTimeCard> x = link_time_card(ld);
    return x && x->card_id == s.card_id && x->passage.place == s.place && x->passage.occurrence == s.occurrence && *lw.card_time == s.card_time &&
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
            // D2 del K-039: un giorno in cui la parte B della catena non vale si salta (non chiude e non copre), come un giorno senza legame.
            if (g.ld.chain == LinkChain::PartB && !g.ld.valid_b) return true;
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
        Conto duro, fuori, scaduta;   // K-CTR-219 v2, 220 v2, 220 v3 (con la catena sulla B: 219 v3, 220 v4, 220 v5)
        Day fine = 0;                 // 220 v3 (v5): la fine della deroga finita piu' recente
        std::map<ChiaveOra, Conto> ora;   // K-CTR-245 (con la catena sulla B: varianti 2 e 3)
        bool andata = true;
    };
    for (const PersonCard* cp : ordine) {
        const PersonCard& c = *cp;
        if (!person_links_of(p, c.code)) continue;
        // Per scheda A e scheda B della catena (vuota: senza catena), codici del registro (K-039, P3: come K-CTR-246): la stessa A con due B
        // diverse da' due avvisi, anche con le stesse ore e lo stesso passaggio.
        std::map<std::pair<Code, Code>, Conti> per_scheda;
        const std::vector<TimeSeenState> visti = time_seen_states(p, idx, cal, c);   // K-037: i visti sull'ora
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const LinkDay ld = person_link_day(p, idx, cal, c, d);
            if (!ld.valid) continue;
            const LinkWindow lw = link_window_on(p, idx, c, ld, d);
            const std::optional<LinkTimeCard> ora = link_time_card(ld);
            if (!ora) continue;   // da completare, altra ditta, parte B che non vale: nessun esito che dia questi avvisi
            const std::pair<Code, Code> chiave{ld.card->code, ora->part_b ? ora->card->code : Code()};
            // K-037: dalle due ore soltanto (mai dagli esiti delle deroghe), prima e indipendente dagli esiti del K-035. Il visto sull'ora spegne
            // soltanto questo avviso. Il passaggio e' quello della scheda dell'ora (con la catena: della B, al centro).
            if (link_time_outcome(lw) == LinkTimeOutcome::Different && !time_seen_silences(visti, ld, lw, d)) {
                Conti& k = per_scheda[chiave];
                k.andata = ld.version->content.direction == Direction::Outbound;
                k.ora[ChiaveOra{ora->passage.place, ora->passage.occurrence, *lw.card_time, *lw.person_time}].add(d, ld.rule->src);
            }
            if (lw.outcome != LinkWindowOutcome::OutsideHard && lw.outcome != LinkWindowOutcome::OutsideRule) continue;
            Conti& k = per_scheda[chiave];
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
            const Code& scheda = voce.first.first;   // nomi veri, non un legame strutturato: la lambda sotto li usa (C++17)
            const Code& scheda_b = voce.first.second;
            const bool b = !scheda_b.empty();   // K-039: l'ora e' della scheda B della catena (varianti con la scheda B)
            const Conti& k = voce.second;
            const auto par = [&](const TripCount& n) {
                std::vector<Param> v{text_param("scheda", c.code), ref_param("scheda_servizio", Element::ServiceCard, scheda)};
                if (b) v.push_back(ref_param("scheda_b", Element::ServiceCard, scheda_b));
                for (Param& x : n.params()) v.push_back(std::move(x));
                return v;
            };
            if (k.duro.n.trips) out.push_back(Problem{Check::WindowOutsideHard, b ? 3 : 2, k.duro.src, par(k.duro.n)});
            if (k.fuori.n.trips) out.push_back(Problem{Check::WindowCompanyOutsideRule, b ? 4 : 2, k.fuori.src, par(k.fuori.n)});
            if (k.scaduta.n.trips) {
                std::vector<Param> v = par(k.scaduta.n);
                v.push_back(date_param("fine", k.fine));
                out.push_back(Problem{Check::WindowCompanyOutsideRule, b ? 5 : 3, k.scaduta.src, std::move(v)});
            }
            for (const auto& o : k.ora) {
                std::vector<Param> v = par(o.second.n);
                v.push_back(text_param("luogo", std::get<0>(o.first)));
                v.push_back(number_param("volta", std::get<1>(o.first)));
                v.push_back(time_param("ora_scheda", std::get<2>(o.first)));
                v.push_back(time_param("orario_ditta", std::get<3>(o.first)));
                out.push_back(Problem{Check::LinkTimeDifferent, (k.andata ? 0 : 1) + (b ? 2 : 0), o.second.src, std::move(v)});
            }
        }
    }
}

namespace {

// K-038: il completamento scritto della regola in una chiave (K-CTR-244): vuota senza completamento.
std::string catena_della_regola(const PersonLinkRule& r) {
    if (r.other_company) return "altra ditta:" + r.other_company->company.value_or("");
    if (!r.part_b) return std::string();
    const LinkPartB& b = *r.part_b;
    return "scheda b:" + b.card_id + "/" + b.board.place + "/" + std::to_string(b.board.occurrence) + "->" + b.alight.place + "/" +
           std::to_string(b.alight.occurrence);
}

}  // namespace

TransferWaitLimits transfer_wait_limits(const Index& idx, const PersonCard& c) {
    TransferWaitLimits l;
    l.contract = idx.contract(c.contract.code);
    if (!l.contract) return l;
    l.regulation = idx.regulation(l.contract->regulation.code);
    if (l.regulation && l.regulation->max_transfer_wait_min) l.client = &*l.regulation->max_transfer_wait_min;
    if (const CompanySettings* cs = idx.settings(l.contract->company.code)) l.company = cs->max_transfer_wait_min;
    return l;
}

std::string TransferWaitLimits::client_source() const {
    if (!client || !regulation) return std::string();
    const RuleSource& f = client->source;
    const std::string doc = f.document.empty() ? regulation->document : f.document;
    return f.point.empty() ? doc : doc + ", " + f.point;
}

TransferWaitOver transfer_wait_over(const TransferWaitLimits& l, int wait) {
    if (wait < 0) return TransferWaitOver::None;   // la scheda B prima della A: K-CTR-246, mai un'attesa oltre il massimo
    if (l.client && wait > l.client->value) return TransferWaitOver::Client;
    if (l.company && wait > *l.company) return TransferWaitOver::Company;
    return TransferWaitOver::None;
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
        std::string chain;   // K-038: il completamento scritto (due catene con la stessa A e un'altra B, o B e altra ditta, sono legami diversi)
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
        // K-CTR-246: la scheda B prima della A, per scheda A, scheda B, passaggio della A al trasbordo e coppia di ore (come K-CTR-245).
        using ChiavePrima = std::tuple<Code, Code, Code, int, Minutes, Minutes>;
        struct Prima {
            TripCount n;
            Source src;
            bool andata = true;
        };
        std::map<ChiavePrima, Prima> prima;
        // K-CTR-248 (K-041): l'attesa sulla scheda B oltre il massimo, raggruppata come K-CTR-246 e in piu' per il massimo superato (di chi e
        // quanti minuti). I limiti sono quelli della scheda utente (il suo contratto), uguali tutti i giorni.
        const TransferWaitLimits limiti = transfer_wait_limits(idx, c);
        using ChiaveOltre = std::tuple<Code, Code, Code, int, Minutes, Minutes, bool, int>;
        std::map<ChiaveOltre, Prima> oltre;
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
            // K-CTR-241: da completare (fino a, o da, un punto di trasbordo), +2 se autorizzato solo a voce; solo senza il completamento scritto
            // (K-038). Con il completamento il trasbordo a voce e' K-CTR-247, in tutti i giorni in cui il legame vale al trasbordo (anche con la
            // parte B che non vale o prima della A: mai perso, mai due volte).
            if (ld.transfer) {
                const Param luogo = text_param("luogo", andata ? r.alight.place : r.board.place);
                if (!r.completed())
                    add(Check::LinkToComplete, (andata ? 0 : 1) + (ld.verbal ? 2 : 0), r.src, {sp, pp, scp, luogo, days_param("giorni", d)});
                else if (ld.verbal)
                    add(Check::LinkChainVerbal, andata ? 0 : 1, r.src, {sp, pp, scp, luogo, days_param("giorni", d)});
            }
            // K-038: la parte B che non vale quel giorno (K-CTR-238 varianti 8 ... 14, K-CTR-239 varianti 3 ... 5), con gli stessi silenzi della A
            // (D2 dell'arbitro): nei giorni da decidere le varianti di giorno, nei giorni bloccati il luogo (che li' non si controlla). La persona
            // resta contata sulla A fino al trasbordo.
            if (ld.chain == LinkChain::PartB && !ld.valid_b) {
                const LinkCardDay& b = ld.b;
                const bool zitto = (ld.undecided && link_fault_of_day(b.fault)) ||
                                   (ld.blocked && (b.fault == LinkFault::HomeChanged || b.fault == LinkFault::PlaceChanged));
                if (!zitto) {
                    const LinkPartB& pb = *r.part_b;
                    std::vector<Param> par = {sp, pp, scp};
                    if (b.card) par.push_back(ref_param("scheda_b", Element::ServiceCard, b.card->code));
                    else par.push_back(text_param("scheda_b", pb.card_id));
                    switch (b.fault) {
                        case LinkFault::NotRunning:
                        case LinkFault::BoardAfterAlight: par.push_back(number_param("versione", b.card_version->number)); break;
                        case LinkFault::Replaced: par.push_back(ref_param("ditta", Element::ServiceCard, b.replaced_by->code)); break;
                        case LinkFault::CompanyCardOut: par.push_back(text_param("committente", b.client_card)); break;
                        case LinkFault::HomeChanged:
                        case LinkFault::PlaceChanged: par.push_back(text_param("luogo", b.place)); break;
                        case LinkFault::PassageCount:
                            par.push_back(text_param("luogo", b.place));
                            par.push_back(number_param("volta", b.occurrence));
                            par.push_back(number_param("confermata", pb.version));
                            par.push_back(number_param("volte_prima", b.count_confirmed));
                            par.push_back(number_param("versione", b.card_version->number));
                            par.push_back(number_param("volte", b.count_now));
                            break;
                        case LinkFault::ConfirmedGone:
                            par.push_back(number_param("confermata", pb.version));
                            par.push_back(number_param("versione", b.card_version->number));
                            break;
                        default: break;
                    }
                    par.push_back(days_param("giorni", d));
                    add(link_fault_check(b.fault), link_fault_b_variant(b.fault), r.src, std::move(par));
                }
            }
            // K-CTR-246: la scheda B passa dal trasbordo prima della A (le ore uguali vanno bene).
            if (ld.valid_b && ld.wait < 0) {
                const LinkPassage& x = andata ? r.alight : r.board;
                Prima& k = prima[ChiavePrima{ld.card->code, ld.b.card->code, x.place, x.occurrence, ld.time_a, ld.time_b_transfer}];
                if (!k.n.trips) k.src = r.src;
                k.andata = andata;
                k.n.add(d);
            }
            // K-CTR-248 (K-041): la persona aspetta sulla scheda B oltre il massimo (negli stessi giorni di K-CTR-246; l'attesa negativa e' solo
            // K-CTR-246: transfer_wait_over).
            if (ld.valid_b) {
                const TransferWaitOver o = transfer_wait_over(limiti, ld.wait);
                if (o != TransferWaitOver::None) {
                    const bool committente = o == TransferWaitOver::Client;
                    const LinkPassage& x = andata ? r.alight : r.board;
                    Prima& k = oltre[ChiaveOltre{ld.card->code, ld.b.card->code, x.place, x.occurrence, ld.time_a, ld.time_b_transfer, committente,
                                                 committente ? limiti.client->value : *limiti.company}];
                    if (!k.n.trips) k.src = r.src;
                    k.andata = andata;
                    k.n.add(d);
                }
            }
            // K-CTR-242 (particolare): la scheda persona vuole l'accompagnatore e la scheda servizio non l'ha sui tratti della persona. Solo con il
            // dato noto (vuoto a chi non puo' leggerlo).
            if (ld.version->content.escort == true) {
                auto g = giri.find(ld.card_version);
                if (g == giri.end()) g = giri.emplace(ld.card_version, card_giri(ld.card_version->card, idx)).first;
                bool manca = false;
                for (std::size_t i = ld.board_row; i < ld.alight_row && i < g->second.escort.size(); ++i) manca = manca || !g->second.escort[i];
                if (manca) add(Check::LinkEscortMissing, 0, r.src, {sp, pp, scp, days_param("giorni", d)});
                // K-038: anche sulla scheda B della catena, sui tratti della persona (variante 1).
                if (ld.valid_b) {
                    auto h = giri.find(ld.b.card_version);
                    if (h == giri.end()) h = giri.emplace(ld.b.card_version, card_giri(ld.b.card_version->card, idx)).first;
                    bool manca_b = false;
                    for (std::size_t i = ld.b.board_row; i < ld.b.alight_row && i < h->second.escort.size(); ++i)
                        manca_b = manca_b || !h->second.escort[i];
                    if (manca_b)
                        add(Check::LinkEscortMissing, 1, r.src,
                            {sp, pp, scp, ref_param("scheda_b", Element::ServiceCard, ld.b.card->code), days_param("giorni", d)});
                }
            }
            validi[{chi, d, ld.version->content.direction}].push_back(
                Valido{&c, &r, ld.card->code, ld.board_row, ld.alight_row, catena_della_regola(r)});
        }
        for (const auto& [k, x] : prima) {
            std::vector<Param> v{text_param("scheda", c.code), ref_param("scheda_servizio", Element::ServiceCard, std::get<0>(k)),
                                 ref_param("scheda_b", Element::ServiceCard, std::get<1>(k))};
            for (Param& y : x.n.params()) v.push_back(std::move(y));
            v.push_back(text_param("luogo", std::get<2>(k)));
            v.push_back(number_param("volta", std::get<3>(k)));
            v.push_back(time_param("ora_a", std::get<4>(k)));
            v.push_back(time_param("ora_b", std::get<5>(k)));
            add(Check::LinkChainBBeforeA, x.andata ? 0 : 1, x.src, std::move(v));
        }
        for (const auto& [k, x] : oltre) {
            const bool committente = std::get<6>(k);
            std::vector<Param> v{text_param("scheda", c.code), ref_param("scheda_servizio", Element::ServiceCard, std::get<0>(k)),
                                 ref_param("scheda_b", Element::ServiceCard, std::get<1>(k))};
            for (Param& y : x.n.params()) v.push_back(std::move(y));
            v.push_back(text_param("luogo", std::get<2>(k)));
            v.push_back(number_param("volta", std::get<3>(k)));
            v.push_back(time_param("ora_a", std::get<4>(k)));
            v.push_back(time_param("ora_b", std::get<5>(k)));
            v.push_back(number_param("attesa", x.andata ? std::get<5>(k) - std::get<4>(k) : std::get<4>(k) - std::get<5>(k)));
            v.push_back(number_param("limite", std::get<7>(k)));
            if (committente) {
                v.push_back(text_param("regolamento", limiti.regulation->code));
                v.push_back(text_param("fonte", limiti.client_source()));
            } else {
                v.push_back(text_param("azienda", limiti.contract->company.code));
            }
            add(Check::LinkChainWaitOver, (x.andata ? 0 : 1) + (committente ? 0 : 2), x.src, std::move(v));
        }
    }
    // K-CTR-244: la stessa persona con due legami validi diversi nello stesso giorno e verso (es. due schede persona di persone unite).
    if (!only_card.empty()) return;
    for (const auto& [k, v] : validi) {
        bool diversi = false;
        for (std::size_t i = 1; i < v.size(); ++i)
            diversi = diversi ||
                      std::tie(v[i].service, v[i].from, v[i].to, v[i].chain) != std::tie(v[0].service, v[0].from, v[0].to, v[0].chain);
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
