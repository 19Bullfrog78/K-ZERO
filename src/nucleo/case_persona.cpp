// K-Zero - la casa e il punto della persona (K-033). Regole in case_persona.hpp.
#include "case_persona.hpp"

#include <algorithm>
#include <map>
#include <set>

#include "ricerca.hpp"
#include "schede_persona.hpp"

namespace kzero {

namespace {

bool dentro(const DateRange& r, Day d) { return r.from <= d && d <= r.to; }

// Il valore di una voce della storia.
HomeOfDay valore_di(const PersonHome& e) {
    HomeOfDay h;
    if (e.home) {
        h.state = HomeState::Home;
        h.home = *e.home;
    } else {
        h.state = HomeState::None;
    }
    return h;
}

std::optional<Day> primo_comune(const DateRange& a, const std::optional<Weekdays>& ga, const DateRange& b, const std::optional<Weekdays>& gb) {
    return first_common_day(a, ga, b, gb);
}

int numero_pu(const Code& c) {
    if (c.size() != 9 || c.compare(0, 3, "PU-") != 0) return 0;
    int n = 0;
    for (std::size_t i = 3; i < c.size(); ++i) {
        if (c[i] < '0' || c[i] > '9') return 0;
        n = n * 10 + (c[i] - '0');
    }
    return n;
}

const char* nome_giorno(Weekday w) { return person_weekday_name(w); }

std::string giorni_testo(const std::set<Weekday>& g) {
    std::string t;
    for (Weekday w : g) t += (t.empty() ? "" : ", ") + std::string(nome_giorno(w));
    return t;
}

// Il lato della casa di una versione: la partenza all'andata, l'arrivo al ritorno (se e' davvero la casa).
const PersonSide* lato_casa(const PersonCardVersion& v) {
    const PersonSide& s = v.content.direction == Direction::Outbound ? v.content.departure : v.content.arrival;
    return s.kind == PersonSideKind::Home ? &s : nullptr;
}

}  // namespace

std::vector<Code> person_group(const Package& p, const Code& person) {
    const Code chi = person_now(p, person);
    std::set<Code> g{chi};
    for (const TransportedPerson& t : p.transported)
        if (person_now(p, t.code) == chi) g.insert(t.code);
    return std::vector<Code>(g.begin(), g.end());
}

const PersonHome* person_home_entry_on(const Package& p, const Code& member, Day d) {
    const Code chi = person_now(p, member);
    const PersonHome* scelta = nullptr;
    for (const PersonHome& e : p.person_homes) {
        if (e.replaced || e.from > d) continue;
        // Le voci della persona, e quelle della persona che resta (o di un'altra del gruppo) scritte "anche per" lei, finche' sono unite.
        const bool sua = e.person == member;
        const bool anche = !sua && std::find(e.also_for.begin(), e.also_for.end(), member) != e.also_for.end() && person_now(p, e.person) == chi;
        if (!sua && !anche) continue;
        if (!scelta || e.from >= scelta->from) scelta = &e;   // a parita' di giorno l'ultima scritta (due voci uguali: K-CTR-214)
    }
    return scelta;
}

HomeOfDay person_home_on(const Package& p, const Code& person, Day d) {
    std::vector<HomeOfDay> valori;
    for (const Code& m : person_group(p, person)) {
        const PersonHome* e = person_home_entry_on(p, m, d);
        if (!e) continue;
        const HomeOfDay h = valore_di(*e);
        if (std::find(valori.begin(), valori.end(), h) == valori.end()) valori.push_back(h);
    }
    if (valori.empty()) return HomeOfDay{};
    if (valori.size() == 1) return valori.front();
    HomeOfDay u;
    u.state = HomeState::Undecided;
    return u;
}

std::vector<HomeSpan> person_home_spans(const Package& p, const Code& person, DateRange r) {
    std::vector<HomeSpan> out;
    if (r.from > r.to) return out;
    const std::vector<Code> g = person_group(p, person);
    std::set<Day> cambi{r.from};
    for (const PersonHome& e : p.person_homes) {
        if (e.replaced || e.from <= r.from || e.from > r.to) continue;
        bool del_gruppo = std::find(g.begin(), g.end(), e.person) != g.end();
        for (const Code& a : e.also_for) del_gruppo = del_gruppo || std::find(g.begin(), g.end(), a) != g.end();
        if (del_gruppo) cambi.insert(e.from);
    }
    for (auto it = cambi.begin(); it != cambi.end(); ++it) {
        const auto dopo = std::next(it);
        const Day al = dopo == cambi.end() ? r.to : *dopo - 1;
        const HomeOfDay h = person_home_on(p, person, *it);
        if (!out.empty() && out.back().home == h) out.back().to = al;
        else out.push_back(HomeSpan{*it, al, h});
    }
    return out;
}

bool covers_weekday(const std::optional<Weekdays>& days, Day d) { return !days || days->has(weekday_of(d)); }

std::optional<Day> first_common_day(const DateRange& a, const std::optional<Weekdays>& da, const DateRange& b, const std::optional<Weekdays>& db) {
    const Day dal = std::max(a.from, b.from), al = std::min(a.to, b.to);
    for (Day d = dal; d <= al && d < dal + 7; ++d)
        if (covers_weekday(da, d) && covers_weekday(db, d)) return d;
    return std::nullopt;
}

namespace {
// Le parole di un testo normalizzato (lettere e cifre; un byte oltre l'ASCII conta come lettera).
std::vector<std::string> parole(const std::string& normalizzato) {
    std::vector<std::string> out;
    std::string w;
    for (char ch : normalizzato) {
        const unsigned char x = static_cast<unsigned char>(ch);
        if ((x >= 'A' && x <= 'Z') || (x >= 'a' && x <= 'z') || (x >= '0' && x <= '9') || x >= 0x80) {
            w += static_cast<char>(x >= 'a' && x <= 'z' ? x - 'a' + 'A' : x);
        } else if (!w.empty()) {
            out.push_back(w);
            w.clear();
        }
    }
    if (!w.empty()) out.push_back(w);
    return out;
}
int lettere(const std::string& w) {
    int n = 0;
    for (char ch : w) n += (ch >= '0' && ch <= '9') ? 0 : 1;
    return n;
}
}  // namespace

CodeReveals code_reveals(const Code& code, const std::string& name, const std::vector<std::string>& address) {
    std::string unito;   // il codice senza separatori: "CASA-ROSSI-2" -> "CASAROSSI2"
    for (const std::string& w : parole(normalize_name(code))) unito += w;
    const auto dentro_il_codice = [&](const std::string& testo) {
        for (const std::string& w : parole(normalize_name(testo)))
            if (lettere(w) >= 3 && unito.find(w) != std::string::npos) return true;
        return false;
    };
    if (!name.empty() && dentro_il_codice(name)) return CodeReveals::Name;
    for (const std::string& a : address)
        if (!a.empty() && dentro_il_codice(a)) return CodeReveals::Address;
    return CodeReveals::No;
}

PointOfDay person_point_on(const Package& p, const Code& person, Direction direction, Day d) {
    const Code chi = person_now(p, person);
    PointOfDay out;
    for (const PersonPoint& pt : p.person_points) {
        if (pt.direction != direction || !dentro(pt.range, d) || !covers_weekday(pt.days, d) || person_now(p, pt.person) != chi) continue;
        if (out.point) out.undecided = true;
        else out.point = &pt;
    }
    return out;
}

PersonStop person_stop_on(const Package& p, const Code& person, const PersonCardVersion& v, bool departure, Day d) {
    const PersonSide& s = departure ? v.content.departure : v.content.arrival;
    PersonStop out;
    if (s.kind != PersonSideKind::Home) {
        out.kind = PersonStopKind::Side;
        if (s.kind == PersonSideKind::Place) out.place = s.place;
        return out;
    }
    out.home_side = true;
    out.home = person_home_on(p, person, d);
    const PointOfDay pt = person_point_on(p, person, v.content.direction, d);
    if (pt.undecided) {
        out.kind = PersonStopKind::Undecided;
        return out;
    }
    if (pt.point) {
        out.kind = PersonStopKind::Point;
        out.point = pt.point;
        out.place = pt.point->place;
        return out;
    }
    switch (out.home.state) {
        case HomeState::Home:
            out.kind = PersonStopKind::Home;
            out.place = out.home.home;
            break;
        case HomeState::Undecided: out.kind = PersonStopKind::Undecided; break;
        case HomeState::Missing:
        case HomeState::None: out.kind = PersonStopKind::NoHome; break;
    }
    return out;
}

HomeExceptionState home_exception_state(const Package& p, const DeliveryException& e, Day until) {
    HomeExceptionState out;
    for (const HomeSpan& s : person_home_spans(p, e.person, DateRange{e.range.from, std::min(e.range.to, until)})) {
        if (!out.home) {
            if (s.home.state == HomeState::Home) {
                out.home = s.home.home;
                out.home_from = s.from;
            }
            continue;
        }
        if (s.home.state != HomeState::Home || s.home.home != *out.home) {
            out.ended_on = s.from;
            break;
        }
    }
    return out;
}

PointUse person_point_use(const Package& p, const Index& idx, const PersonPoint& pt) {
    PointUse out;
    const Code chi = person_now(p, pt.person);
    for (const PersonCard& c : p.person_cards) {
        if (person_now(p, c.person) != chi) continue;
        bool verso = false;
        for (const PersonCardVersion& v : c.versions) verso = verso || (v.content.direction == pt.direction && lato_casa(v));
        if (!verso) continue;
        bool usata = false;
        for (Day d = pt.range.from; d <= pt.range.to; ++d) {
            if (!covers_weekday(pt.days, d)) continue;
            const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
            if (!t || !t->runs() || t->version->content.direction != pt.direction || !lato_casa(*t->version)) continue;
            ++out.trips;
            if (!out.first || d < *out.first) out.first = d;
            usata = true;
        }
        if (!usata) continue;
        out.cards.push_back(&c);
        if (pt.direction != Direction::Outbound) continue;
        const Contract* ct = idx.contract(c.contract.code);
        const Regulation* r = ct ? idx.regulation(ct->regulation.code) : nullptr;
        if (!r || !r->boarding_outside) {
            out.without_rule.push_back(&c);
            continue;
        }
        const BoardingDocument b = r->boarding_outside->document;
        if (b == BoardingDocument::Required) {
            out.rule = b;
            if (!out.required_by) out.required_by = &c;
        } else if (!out.rule) {
            out.rule = b;
        }
    }
    return out;
}

// --- Controlli -------------------------------------------------------------------------------------------------------------------

std::vector<AddressDiff> file_address_differs(const Package& p, const Index& idx, const PersonCard& c, const PersonCardVersion& v) {
    std::vector<AddressDiff> out;
    const PersonSide* s = lato_casa(v);
    if (!s || !s->address || s->address->street.empty() || s->address->town.empty()) return out;
    const DateRange periodo = p.manifest.period;
    const DateRange r{std::max(v.valid.from, periodo.from), std::min(v.valid.to, periodo.to)};
    if (r.from > r.to) return out;
    std::set<Code> fatte;
    for (const HomeSpan& h : person_home_spans(p, c.person, r)) {
        if (h.home.state != HomeState::Home || !fatte.insert(h.home.home).second) continue;
        const Place* l = idx.place(h.home.home);
        if (!l || l->street.empty() || (l->municipality.empty() && l->hamlet.empty())) continue;
        // La via della scheda comprende di solito il civico ("Via dei Castagni 7"): uguale alla via della casa, senza civico o con il suo
        // civico; se la casa non ha il civico (da completare, K-CTR-231), con un civico qualunque (una parola finale che comincia con una
        // cifra): l'indirizzo non e' diverso, e' piu' preciso.
        const std::string citta = normalize_name(s->address->town);
        const std::string via = normalize_name(s->address->street);
        const std::string via_casa = normalize_name(l->street);
        bool stessa_via = via == via_casa;
        if (!l->number.empty()) stessa_via = stessa_via || via == normalize_name(l->street + " " + l->number);
        else if (via.size() > via_casa.size() + 1 && via.compare(0, via_casa.size(), via_casa) == 0 && via[via_casa.size()] == ' ') {
            const std::string resto = via.substr(via_casa.size() + 1);
            stessa_via = resto.find(' ') == std::string::npos && resto.front() >= '0' && resto.front() <= '9';
        }
        const bool uguale = stessa_via &&
                            ((!l->municipality.empty() && citta == normalize_name(l->municipality)) ||
                             (!l->hamlet.empty() && citta == normalize_name(l->hamlet)));
        if (uguale) continue;
        AddressDiff a;
        a.home = h.home.home;
        for (const AddressSeen& x : p.addresses_seen) a.seen = a.seen || (x.card == c.code && x.version == v.number && x.home == a.home);
        out.push_back(a);
    }
    return out;
}

void check_person_homes(const Package& p, const Index& idx, std::vector<Problem>& out) {
    if (!p.has_person_cards) return;
    const auto add = [&](Check c, int variant, const Source& where, std::vector<Param> params) {
        out.push_back(Problem{c, variant, where, std::move(params)});
    };
    std::set<Code> persone;
    for (const TransportedPerson& t : p.transported) persone.insert(t.code);
    const auto casa_pap = [&](const Code& c) {
        const Place* l = idx.place(c);
        return l && l->is_private && l->type == PlaceType::DoorToDoor;
    };

    // K-CTR-214 (11): la storia delle case.
    std::set<std::pair<Code, Day>> voci;
    for (const PersonHome& e : p.person_homes) {
        bool ok = persone.count(e.person) > 0 && (!e.home || casa_pap(*e.home));
        for (const Code& a : e.also_for) ok = ok && persone.count(a) > 0 && a != e.person;
        if (!e.replaced) ok = voci.insert({e.person, e.from}).second && ok;
        if (!ok) add(Check::PersonCardsInvalid, 11, e.src, {text_param("codice", e.person), date_param("dal", e.from)});
    }
    // K-CTR-214 (12): i punti; (13, particolare): la discesa fuori casa senza documento, l'eccezione legata a un punto che non torna.
    std::map<Code, const PersonPoint*> punti;
    for (std::size_t i = 0; i < p.person_points.size(); ++i) {
        const PersonPoint& pt = p.person_points[i];
        const Place* l = idx.place(pt.place);
        const int n = numero_pu(pt.code);
        bool ok = n > 0 && n <= p.points_last_number && punti.emplace(pt.code, &pt).second;
        ok = ok && persone.count(pt.person) && l && l->type != PlaceType::ExternalShelter && pt.range.from <= pt.range.to &&
             (!pt.days || !pt.days->empty());
        for (std::size_t j = 0; ok && j < i; ++j) {
            const PersonPoint& x = p.person_points[j];
            if (x.person == pt.person && x.direction == pt.direction && primo_comune(x.range, x.days, pt.range, pt.days)) ok = false;
        }
        if (!ok) add(Check::PersonCardsInvalid, 12, pt.src, {text_param("codice", pt.code)});
        if (pt.direction == Direction::Return && pt.document_known && !pt.has_document)
            add(Check::PersonCardsInvalid, 13, pt.src, {text_param("codice", pt.code)});
    }
    for (const DeliveryException& e : p.deliveries) {
        if (!e.known || e.point.empty()) continue;
        const auto it = punti.find(e.point);
        // K-034 (D2): anche un punto dell'altro verso o con un altro codice persona (i comandi scrivono l'eccezione sempre con il suo punto e la
        // stessa persona, anche dopo un'unione: le unioni spostano solo le schede persona).
        if (it == punti.end() || e.home || it->second->place != e.place || it->second->direction != e.direction || it->second->person != e.person)
            add(Check::PersonCardsInvalid, 13, e.src, {text_param("codice", e.point)});
    }
    // K-CTR-214 (14): correzioni e "visto" che rimandano a una casa o a una scheda che non c'e'.
    std::set<Code> schede;
    for (const PersonCard& c : p.person_cards) schede.insert(c.code);
    for (const AddressWritten& a : p.addresses_written)
        if (!casa_pap(a.home)) add(Check::PersonCardsInvalid, 14, a.src, {text_param("codice", a.home)});
    for (const AddressSeen& a : p.addresses_seen)
        if (!casa_pap(a.home) || !schede.count(a.card)) add(Check::PersonCardsInvalid, 14, a.src, {text_param("codice", a.card)});

    const DateRange periodo = p.manifest.period;
    // K-CTR-230: la persona senza casa nei viaggi del periodo (il lato della casa, la casa che manca o "nessuna").
    for (const PersonCard& c : p.person_cards) {
        if (!persone.count(c.person)) continue;
        int senza = 0, con = 0;
        std::optional<Day> primo;
        std::set<Weekday> giorni;
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
            if (!t || !t->runs() || !lato_casa(*t->version)) continue;
            const HomeOfDay h = person_home_on(p, c.person, d);
            if (h.state == HomeState::Missing || h.state == HomeState::None) {
                ++senza;
                if (!primo) primo = d;
                giorni.insert(weekday_of(d));
            } else {
                ++con;
            }
        }
        if (senza)
            add(Check::PersonWithoutHome, con ? 1 : 0, c.src,
                {text_param("scheda", c.code), text_param("persona", person_now(p, c.person)), number_param("viaggi", senza),
                 date_param("primo", *primo), text_param("giorni", giorni_testo(giorni))});
    }
    // K-CTR-231: le case delle persone e i loro punti privati, da completare.
    std::vector<Code> luoghi;
    std::set<Code> visti;
    for (const PersonHome& e : p.person_homes)
        if (!e.replaced && e.home && visti.insert(*e.home).second) luoghi.push_back(*e.home);
    for (const PersonPoint& pt : p.person_points)
        if (casa_pap(pt.place) && visti.insert(pt.place).second) luoghi.push_back(pt.place);
    for (const Code& c : luoghi) {
        const Place* l = idx.place(c);
        if (!l || !casa_pap(c)) continue;
        int variante = -1;
        if (l->street.empty() && l->address.empty() && !l->coord) variante = 2;
        else if (l->street.empty() && !l->address.empty()) variante = 1;
        else if (!l->street.empty() && l->number.empty() && !l->coord) variante = 0;
        if (variante >= 0) add(Check::HomeToComplete, variante, l->src, {text_param("luogo", c)});
    }
    // K-CTR-232: l'indirizzo della scheda diverso da quello della casa (file_address_differs).
    for (const PersonCard& c : p.person_cards) {
        if (!persone.count(c.person)) continue;
        for (const PersonCardVersion& v : c.versions)
            for (const AddressDiff& a : file_address_differs(p, idx, c, v))
                if (!a.seen)
                    add(Check::HomeAddressDiffers, 0, v.src, {text_param("scheda", c.code), number_param("versione", v.number), text_param("casa", a.home)});
    }
    // K-CTR-233, 234, 235: la salita fuori casa (i punti all'andata).
    for (const PersonPoint& pt : p.person_points) {
        if (pt.direction != Direction::Outbound || !persone.count(pt.person)) continue;
        const PointUse u = person_point_use(p, idx, pt);
        if (!u.trips) continue;
        if (!u.without_rule.empty()) {
            const PersonCard& c = *u.without_rule.front();
            add(Check::BoardingRuleMissing, 0, pt.src, {text_param("punto", pt.code), text_param("scheda", c.code), text_param("contratto", c.contract.code)});
        }
        if (!pt.document_known || pt.has_document) continue;
        if (u.rule == BoardingDocument::Required) {
            const PersonCard& c = *u.required_by;
            const Contract* ct = idx.contract(c.contract.code);
            add(Check::BoardingDocumentRequired, 0, pt.src,
                {text_param("punto", pt.code), text_param("scheda", c.code), text_param("contratto", c.contract.code),
                 text_param("regolamento", ct ? ct->regulation.code : std::string())});
        } else {
            add(Check::BoardingDocumentMissing, 0, pt.src, {text_param("punto", pt.code)});
        }
    }
    // K-CTR-236: l'eccezione alla consegna che non vale mai (nessun viaggio scende li' nei suoi giorni) o "a casa" finita per un cambio di casa.
    for (const DeliveryException& e : p.deliveries) {
        if (!e.known || !persone.count(e.person) || e.range.from > e.range.to) continue;
        if (e.home) {
            const HomeExceptionState s = home_exception_state(p, e, e.range.to);
            if (s.ended_on) {
                add(Check::DeliveryNeverValid, 1, e.src, {text_param("persona", e.person), date_param("dal", *s.ended_on), date_param("al", e.range.to)});
                continue;
            }
        }
        const Code chi = person_now(p, e.person);
        bool usata = false;
        for (const PersonCard& c : p.person_cards) {
            if (usata || person_now(p, c.person) != chi) continue;
            for (Day d = e.range.from; d <= e.range.to && !usata; ++d) {
                if (!covers_weekday(e.days, d)) continue;
                const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
                if (!t || !t->runs() || t->version->content.direction != e.direction) continue;
                usata = person_delivery_on(p, c.person, *t->version, d) == &e;
            }
        }
        if (!usata) add(Check::DeliveryNeverValid, 0, e.src, {text_param("persona", e.person), date_param("dal", e.range.from), date_param("al", e.range.to)});
    }
    // K-CTR-237: persone unite con case diverse (0) o punti diversi (1) negli stessi giorni del periodo.
    for (const TransportedPerson& t : p.transported) {
        if (t.merged_into || person_group(p, t.code).size() < 2) continue;
        for (const HomeSpan& h : person_home_spans(p, t.code, periodo))
            if (h.home.state == HomeState::Undecided) {
                add(Check::PersonUnionConflict, 0, t.src, {text_param("persona", t.code), date_param("primo", h.from)});
                break;
            }
        for (Day d = periodo.from; d <= periodo.to; ++d)
            if (person_point_on(p, t.code, Direction::Outbound, d).undecided || person_point_on(p, t.code, Direction::Return, d).undecided) {
                add(Check::PersonUnionConflict, 1, t.src, {text_param("persona", t.code), date_param("primo", d)});
                break;
            }
    }
}

}  // namespace kzero
