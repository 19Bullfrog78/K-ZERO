// K-Zero - finestre orarie dei centri e delle scuole per le schede persona, e calendario del luogo (K-032). Regole in finestre.hpp.

#include "finestre.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "schede_persona.hpp"

namespace kzero {

namespace {

bool dentro(const DateRange& r, Day d) { return r.from <= d && d <= r.to; }

// Il bordo della ditta di un'azienda per una scuola o un centro (il primo: due volte e' K-CTR-223 v4).
const CompanyCenterWindow* bordo_ditta(const Index& idx, const Code& company, const Code& school) {
    const CompanySettings* cs = idx.settings(company);
    if (!cs) return nullptr;
    for (const CompanyCenterWindow& e : cs->center_windows)
        if (e.school.code == school) return &e;
    return nullptr;
}

}  // namespace

void TripCount::add(Day d) {
    ++trips;
    if (!first) first = d;
    weekdays.insert(weekday_of(d));
}

std::vector<Param> TripCount::params() const {
    std::string g;
    for (Weekday w : weekdays) g += (g.empty() ? "" : ", ") + std::string(person_weekday_name(w));
    return {number_param("viaggi", trips), date_param("primo", first.value_or(0)), text_param("giorni", g)};
}

const char* center_type_code(CenterType t) {
    switch (t) {
        case CenterType::Day: return "diurno";
        case CenterType::Therapy: return "terapie";
        case CenterType::SocioEducational: return "socio_educativo";
        case CenterType::Other: return "altro";
    }
    return "altro";
}

const CenterWindowValue* center_window_value(const Regulation& r, CenterType t) {
    if (!r.center_window) return nullptr;
    for (const CenterWindowValue& v : r.center_window->values)
        if (std::find(v.center_types.begin(), v.center_types.end(), t) != v.center_types.end()) return &v;
    return nullptr;
}

bool TripWindow::in_rule(Minutes t) const {
    if (!in_hard(t)) return false;
    if (rule_kind == WindowRuleKind::Missing) return true;
    if (agreed && agreed->has(t)) return true;
    return std::find(authorized.begin(), authorized.end(), t) != authorized.end();
}

const Timetable* timetable_on(const School& s, Day d, int* how_many) {
    const Timetable* out = nullptr;
    int n = 0;
    for (const Timetable& t : s.timetables)
        if (dentro(t.period, d) && t.days.has(weekday_of(d))) {
            ++n;
            out = &t;
        }
    if (how_many) *how_many = n;
    return n == 1 ? out : nullptr;
}

std::optional<Code> person_place(const PersonCardContent& k) {
    const PersonSide& s = k.direction == Direction::Outbound ? k.arrival : k.departure;
    if (s.kind != PersonSideKind::Place) return std::nullopt;
    return s.place;
}

const School* person_institute(const Index& idx, const PersonCardContent& k, bool* many) {
    if (many) *many = false;
    const std::optional<Code> luogo = person_place(k);
    if (!luogo) return nullptr;
    const std::vector<const School*>& at = idx.schools_at(*luogo);
    if (at.size() > 1 && many) *many = true;
    return at.size() == 1 ? at.front() : nullptr;
}

CalendarCover institute_calendar_on(const Index& idx, const School* s, Day d) {
    if (!s || !s->calendar) return CalendarCover::None;
    const Calendar* c = idx.calendar(s->calendar->code);
    if (!c) return CalendarCover::None;
    if (!dentro(c->range, d)) return CalendarCover::Outside;
    return calendar_active(*c, d, idx) ? CalendarCover::Open : CalendarCover::Closed;
}

TripWindow trip_window(const Index& idx, const PersonCard& c, const PersonCardVersion& v, Day d) {
    TripWindow w;
    const PersonCardContent& k = v.content;
    const bool andata = k.direction == Direction::Outbound;
    w.direction = k.direction;
    w.place = person_place(k);
    if (!w.place) {
        w.uncheckable = WindowUncheckable::NotInstitute;
        return w;
    }
    const std::vector<const School*>& at = idx.schools_at(*w.place);
    if (at.empty()) {
        w.uncheckable = WindowUncheckable::NotInstitute;
        return w;
    }
    if (at.size() > 1) {
        w.uncheckable = WindowUncheckable::ManyInstitutes;
        return w;
    }
    const School& s = *at.front();
    w.institute = &s;
    w.center = s.kind == InstituteKind::Center;
    w.timetable = timetable_on(s, d);
    const Contract* ct = idx.contract(c.contract.code);
    w.regulation = ct ? idx.regulation(ct->regulation.code) : nullptr;
    const std::optional<Minutes> committente = k.reference(weekday_of(d));
    if (w.center) {
        // La regola del regolamento, per il tipo del centro.
        if (w.regulation && w.regulation->center_window) {
            if (s.center_type) w.value = center_window_value(*w.regulation, *s.center_type);
            w.missing = 0;
        }
        const bool fisso = w.value && w.value->fixed_time;
        const bool minuti = w.value && !w.value->fixed_time && w.value->outbound_min && w.value->return_min;
        if (!w.timetable && !fisso) {
            w.uncheckable = WindowUncheckable::NoTimetable;
            return w;
        }
        if (!w.timetable) w.uncheckable = WindowUncheckable::TherapyNoTimetable;
        if (w.timetable) w.hard = MinuteRange{w.timetable->start, w.timetable->end};
        if (fisso) {
            if (!committente) {   // non succede: ogni giorno della versione ha la sua ora di riferimento (K-CTR-214)
                w.uncheckable = WindowUncheckable::NoTimetable;
                return w;
            }
            w.rule_kind = WindowRuleKind::FixedTime;
            w.appointment = committente;
            w.rule = andata ? MinuteRange{std::nullopt, committente} : MinuteRange{committente, std::nullopt};
            w.agreed = w.rule;
        } else if (minuti) {
            const Timetable& t = *w.timetable;
            w.rule_kind = WindowRuleKind::Window;
            if (andata) {
                MinuteRange r{t.start, t.start + *w.value->outbound_min};
                w.rule = r;
                if (t.arrive_by) r.to = std::min(*r.to, *t.arrive_by);
                if (t.wait) r.to = std::min(*r.to, t.start + t.wait->before_min);
                w.agreed = r;
            } else {
                MinuteRange r{t.end - *w.value->return_min, t.end};
                w.rule = r;
                if (t.wait) r.from = std::max(*r.from, t.end - t.wait->after_min);
                w.agreed = r;
            }
        }
        // Gli orari autorizzati del verso, dentro il bordo duro (fuori: K-CTR-228 v1). Con l'orario fisso non contano: vale l'appuntamento.
        if (w.timetable && !fisso)
            for (const AuthorizedTime& a : w.timetable->authorized)
                if ((a.kind == AuthorizedTimeKind::Arrival) == andata && w.in_hard(a.time)) w.authorized.push_back(a.time);
        // Il bordo della ditta (della nostra azienda, quella del contratto), con la forma della regola.
        if (const CompanyCenterWindow* e = ct ? bordo_ditta(idx, ct->company.code, s.code) : nullptr) {
            const bool e_minuti = e->outbound_min && e->return_min;
            if (fisso) {
                if (e->lead_min && !e_minuti) {
                    w.company_entry = e;
                    if (andata) w.company = MinuteRange{std::nullopt, *committente - *e->lead_min};
                }
            } else if (e_minuti && !e->lead_min && w.timetable) {
                const Timetable& t = *w.timetable;
                w.company_entry = e;
                w.company = andata ? MinuteRange{t.start, t.start + *e->outbound_min} : MinuteRange{t.end - *e->return_min, t.end};
            }
        }
        return w;
    }
    // Una scuola: nessun bordo duro; la regola sono le attese (concordata, se no del regolamento).
    if (!w.timetable) {
        w.uncheckable = WindowUncheckable::NoTimetable;
        return w;
    }
    const Timetable& t = *w.timetable;
    std::optional<int> attesa;
    if (t.wait) {
        attesa = andata ? t.wait->before_min : t.wait->after_min;
        w.wait_source = WaitSource::Agreed;
    } else if (w.regulation) {
        const std::optional<ValueRule>& r = andata ? w.regulation->max_wait_before_min : w.regulation->max_wait_after_min;
        if (r) {
            attesa = r->value;
            w.wait_source = WaitSource::Regulation;
        }
    }
    if (attesa) {
        w.rule_kind = WindowRuleKind::Waits;
        MinuteRange r = andata ? MinuteRange{t.start - *attesa, t.start} : MinuteRange{t.end, t.end + *attesa};
        w.rule = r;
        if (andata && t.arrive_by) r.to = std::min(*r.to, *t.arrive_by);
        w.agreed = r;
    }
    for (const AuthorizedTime& a : t.authorized)
        if ((a.kind == AuthorizedTimeKind::Arrival) == andata) w.authorized.push_back(a.time);
    return w;
}

const PersonDerogation* derogation_covering(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t) {
    if (!w.in_hard(t)) return nullptr;
    for (const PersonDerogation& g : p.person_derogations)
        if (g.known && g.card == c.code && g.days.has(weekday_of(d)) && dentro(g.range, d) && g.from_time <= t && t <= g.to_time) return &g;
    return nullptr;
}

const PersonDerogation* derogation_expired(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t) {
    if (!w.in_hard(t)) return nullptr;
    const PersonDerogation* out = nullptr;
    for (const PersonDerogation& g : p.person_derogations)
        if (g.known && g.card == c.code && g.days.has(weekday_of(d)) && g.range.to < d && g.from_time <= t && t <= g.to_time &&
            (!out || g.range.to > out->range.to))
            out = &g;
    return out;
}

TimeJudgment judge_company_time(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t) {
    if (!w.checkable()) return {TimeVerdict::Uncheckable, nullptr};
    if (!w.in_hard(t)) return {TimeVerdict::OutsideHard, nullptr};
    if (w.allowed(t)) return {TimeVerdict::Inside, nullptr};
    if (const PersonDerogation* g = derogation_covering(p, c, w, d, t)) return {TimeVerdict::Derogated, g};
    return {TimeVerdict::OutsideRule, derogation_expired(p, c, w, d, t)};
}

TimeJudgment judge_client_time(const TripWindow& w, Minutes t) {
    if (!w.checkable()) return {TimeVerdict::Uncheckable, nullptr};
    if (!w.in_hard(t)) return {TimeVerdict::OutsideHard, nullptr};
    if (w.in_rule(t)) return {TimeVerdict::Inside, nullptr};
    return {TimeVerdict::OutsideRule, nullptr};
}

TimeJudgment judge_card_time(const Package& p, const PersonCard& c, const TripWindow& w, Day d, Minutes t) {
    if (!w.checkable()) return {TimeVerdict::Uncheckable, nullptr};
    if (!w.in_hard(t)) return {TimeVerdict::OutsideHard, nullptr};
    if (w.in_rule(t)) return {TimeVerdict::Inside, nullptr};   // in_rule, non allowed: senza il bordo della ditta
    if (const PersonDerogation* g = derogation_covering(p, c, w, d, t)) return {TimeVerdict::Derogated, g};
    return {TimeVerdict::OutsideRule, derogation_expired(p, c, w, d, t)};
}

DerogationDay derogation_on(const PersonDerogation& g, const TripWindow& w) {
    DerogationDay r;
    if (!w.checkable()) {
        r.unknown = true;
        return r;
    }
    if (w.hard && ((w.hard->from && g.from_time < *w.hard->from) || (w.hard->to && g.to_time > *w.hard->to))) r.beyond_hard = true;
    for (Minutes m = g.from_time; m <= g.to_time && !r.needed; ++m)
        if (w.in_hard(m) && !w.allowed(m)) r.needed = true;
    return r;
}

// --- Controlli ------------------------------------------------------------------------------------------------------------------

void check_center_windows(const Package& p, const Index& idx, std::vector<Problem>& out) {
    const auto add = [&](Check c, int variant, const Source& where, std::vector<Param> params) {
        out.push_back(Problem{c, variant, where, std::move(params)});
    };
    // K-CTR-229: lo stesso tipo di centro in due valori di finestra_centri.
    for (const Regulation& r : p.regulations) {
        if (!r.center_window) continue;
        std::set<CenterType> visti, doppi;
        for (const CenterWindowValue& v : r.center_window->values)
            for (CenterType t : v.center_types)
                if (!visti.insert(t).second) doppi.insert(t);
        for (CenterType t : doppi)
            add(Check::WindowRuleRepeated, 0, r.center_window->src,
                {ref_param("regolamento", Element::Regulation, r.code), text_param("tipo", center_type_code(t))});
    }
    // K-CTR-228: gli orari di un centro oltre il suo bordo duro (tutti i centri).
    for (const School& s : p.schools) {
        if (s.kind != InstituteKind::Center) continue;
        for (const Timetable& t : s.timetables) {
            const Param sc = ref_param("scuola", Element::School, s.code);
            if (t.arrive_by && *t.arrive_by < t.start)
                add(Check::WindowCenterTimesInvalid, 0, t.src, {sc, time_param("arrivo_entro", *t.arrive_by), time_param("apertura", t.start)});
            for (const AuthorizedTime& a : t.authorized)
                if (a.time < t.start || a.time > t.end)
                    add(Check::WindowCenterTimesInvalid, 1, t.src,
                        {sc, time_param("orario", a.time), time_param("apertura", t.start), time_param("chiusura", t.end)});
        }
    }
    // K-CTR-223: il bordo della ditta. Si confronta con la regola dei regolamenti dei contratti dell'azienda che hanno schede persona per
    // quel centro.
    std::map<std::pair<Code, Code>, std::set<Code>> regolamenti;   // (azienda, scuola) -> regolamenti
    for (const PersonCard& c : p.person_cards) {
        const Contract* ct = idx.contract(c.contract.code);
        if (!ct) continue;
        for (const PersonCardVersion& v : c.versions)
            if (const School* s = person_institute(idx, v.content)) regolamenti[{ct->company.code, s->code}].insert(ct->regulation.code);
    }
    for (const CompanySettings& cs : p.company_settings) {
        std::set<Code> visti;
        for (const CompanyCenterWindow& e : cs.center_windows) {
            const Param az = ref_param("azienda", Element::Company, cs.company.code), sc = ref_param("scuola", Element::School, e.school.code);
            if (!visti.insert(e.school.code).second) {
                add(Check::WindowCompanyInvalid, 3, e.src, {az, sc});
                continue;
            }
            const School* s = idx.school(e.school.code);
            if (!s) continue;   // il riferimento (controlli.cpp)
            if (s->kind == InstituteKind::School) {
                add(Check::WindowCompanyInvalid, 2, e.src, {az, sc});
                continue;
            }
            const auto it = regolamenti.find({cs.company.code, s->code});
            if (it == regolamenti.end() || !s->center_type) continue;
            const bool e_minuti = e.outbound_min && e.return_min;
            for (const Code& rc : it->second) {
                const Regulation* r = idx.regulation(rc);
                const CenterWindowValue* v = r ? center_window_value(*r, *s->center_type) : nullptr;
                if (!v) continue;   // regola mancante: K-CTR-224
                const Param rg = ref_param("regolamento", Element::Regulation, r->code);
                if (v->fixed_time ? !e.lead_min || e_minuti : e.lead_min || !e_minuti) {
                    add(Check::WindowCompanyInvalid, 1, e.src, {az, sc, rg});
                } else if (!v->fixed_time && v->outbound_min && v->return_min &&
                           (*e.outbound_min > *v->outbound_min || *e.return_min > *v->return_min)) {
                    add(Check::WindowCompanyInvalid, 0, e.src,
                        {az, sc, rg, number_param("andata", *e.outbound_min), number_param("ritorno", *e.return_min),
                         number_param("andata_regola", *v->outbound_min), number_param("ritorno_regola", *v->return_min)});
                }
            }
        }
    }
    if (!p.has_person_cards) return;
    // K-CTR-214 variante 10: le deroghe che non tornano (lo scrive kzero deroga-persona: cambiato a mano).
    std::map<Code, const PersonCard*> schede;
    for (const PersonCard& c : p.person_cards) schede.emplace(c.code, &c);
    for (const PersonDerogation& g : p.person_derogations) {
        if (!g.known) continue;
        const bool ok = schede.count(g.card) && g.range.from <= g.range.to && !g.days.empty() && g.from_time <= g.to_time;
        if (!ok) add(Check::PersonCardsInvalid, 10, g.src, {text_param("codice", g.card)});
    }

    // I viaggi dei giorni del periodo: solo i nostri e quelli da decidere (D13).
    const DateRange periodo = p.manifest.period;
    std::map<std::tuple<Code, Code, int>, TripCount> mancanti;   // K-CTR-224: (scuola, contratto, variante)
    std::map<Code, TripCount> senza_calendario, fuori_calendario;   // K-CTR-226: per scuola
    std::map<Code, TripCount> senza_orario, terapie_senza_orario;   // K-CTR-225 v2 e v3: per scuola
    std::map<Code, TripCount> piu_scuole;                            // K-CTR-225 v1: per luogo
    for (const PersonCard& c : p.person_cards) {
        const Param sp = text_param("scheda", c.code);
        TripCount duro_ditta, duro_committente, fuori_ditta, fuori_dopo_deroga, fuori_committente, non_istituto;
        Day fine_deroga = 0;   // K-CTR-220 v1: la fine della deroga finita piu' recente
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
            if (!t || t->suspension || t->who.who == TripWho::Other) continue;
            if (t->institute) {
                if (t->calendar == CalendarCover::None) senza_calendario[t->institute->code].add(d);
                if (t->calendar == CalendarCover::Outside) fuori_calendario[t->institute->code].add(d);
            }
            if (t->calendar_closed) continue;
            const TripWindow w = trip_window(idx, c, *t->version, d);
            switch (w.uncheckable) {
                case WindowUncheckable::None: break;
                case WindowUncheckable::NotInstitute: non_istituto.add(d); break;
                case WindowUncheckable::ManyInstitutes: piu_scuole[*w.place].add(d); break;
                case WindowUncheckable::NoTimetable: senza_orario[w.institute->code].add(d); break;
                case WindowUncheckable::TherapyNoTimetable: terapie_senza_orario[w.institute->code].add(d); break;
            }
            if (!w.checkable()) continue;
            if (w.rule_kind == WindowRuleKind::Missing) mancanti[{w.institute->code, c.contract.code, w.missing}].add(d);
            if (t->state == PersonTimeState::Provisional) {
                if (!t->client_time) continue;
                const TimeJudgment j = judge_client_time(w, *t->client_time);
                if (j.verdict == TimeVerdict::OutsideHard) duro_committente.add(d);
                if (j.verdict == TimeVerdict::OutsideRule) fuori_committente.add(d);
            } else if (t->company_time) {
                const TimeJudgment j = judge_company_time(p, c, w, d, *t->company_time);
                if (j.verdict == TimeVerdict::OutsideHard) duro_ditta.add(d);
                if (j.verdict == TimeVerdict::OutsideRule) (j.derogation ? fuori_dopo_deroga : fuori_ditta).add(d);
                if (j.verdict == TimeVerdict::OutsideRule && j.derogation) fine_deroga = std::max(fine_deroga, j.derogation->range.to);
            }
        }
        const auto conto = [&](const TripCount& k) {
            std::vector<Param> v{sp};
            for (Param& x : k.params()) v.push_back(std::move(x));
            return v;
        };
        if (duro_ditta.trips) add(Check::WindowOutsideHard, 0, c.src, conto(duro_ditta));
        if (duro_committente.trips) add(Check::WindowOutsideHard, 1, c.src, conto(duro_committente));
        if (fuori_ditta.trips) add(Check::WindowCompanyOutsideRule, 0, c.src, conto(fuori_ditta));
        if (fuori_dopo_deroga.trips) {
            std::vector<Param> v = conto(fuori_dopo_deroga);
            v.push_back(date_param("fine", fine_deroga));
            add(Check::WindowCompanyOutsideRule, 1, c.src, std::move(v));
        }
        if (fuori_committente.trips) add(Check::WindowClientOutsideRule, 0, c.src, conto(fuori_committente));
        if (non_istituto.trips) add(Check::WindowUncheckable, 0, c.src, conto(non_istituto));
    }
    const Source scuole{"scuole.json", "", 0, 0};
    const auto per_scuola = [&](Check k, int variant, const std::map<Code, TripCount>& m) {
        for (const auto& [codice, n] : m) {
            const School* s = idx.school(codice);
            std::vector<Param> v{ref_param("scuola", Element::School, codice)};
            for (Param& x : n.params()) v.push_back(std::move(x));
            add(k, variant, s ? s->src : scuole, std::move(v));
        }
    };
    for (const auto& [luogo, n] : piu_scuole) {
        std::vector<Param> v{ref_param("luogo", Element::Place, luogo)};
        for (Param& x : n.params()) v.push_back(std::move(x));
        const Place* l = idx.place(luogo);
        add(Check::WindowUncheckable, 1, l ? l->src : Source{"luoghi.json", "", 0, 0}, std::move(v));
    }
    per_scuola(Check::WindowUncheckable, 2, senza_orario);
    per_scuola(Check::WindowUncheckable, 3, terapie_senza_orario);
    per_scuola(Check::WindowCalendarMissing, 0, senza_calendario);
    per_scuola(Check::WindowCalendarMissing, 1, fuori_calendario);
    for (const auto& [chiave, n] : mancanti) {
        const auto& [scuola, contratto, variante] = chiave;
        const School* s = idx.school(scuola);
        std::vector<Param> v{ref_param("scuola", Element::School, scuola), ref_param("contratto", Element::Contract, contratto)};
        if (variante == 0 && s && s->center_type) v.push_back(text_param("tipo", center_type_code(*s->center_type)));
        for (Param& x : n.params()) v.push_back(std::move(x));
        add(Check::WindowRuleMissing, variante == 0 && s && s->center_type ? 0 : 1, s ? s->src : scuole, std::move(v));
    }
    // K-CTR-222: le deroghe che non servono, o che escono dal bordo duro, nei viaggi del periodo.
    for (const PersonDerogation& g : p.person_derogations) {
        if (!g.known) continue;
        const auto it = schede.find(g.card);
        if (it == schede.end()) continue;
        const PersonCard& c = *it->second;
        const Day a = std::max(g.range.from, periodo.from), b = std::min(g.range.to, periodo.to);
        if (a > b) continue;
        bool serve = false;
        TripCount oltre;
        for (Day d = a; d <= b; ++d) {
            if (!g.days.has(weekday_of(d))) continue;
            const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
            if (!t || !t->runs() || t->who.who == TripWho::Other) continue;
            const DerogationDay r = derogation_on(g, trip_window(idx, c, *t->version, d));
            serve = serve || r.needed || r.unknown;
            if (r.beyond_hard) oltre.add(d);
        }
        const std::vector<Param> base{text_param("scheda", g.card), date_param("dal", g.range.from), date_param("al", g.range.to)};
        if (!serve) add(Check::WindowDerogationUseless, 0, g.src, base);
        if (oltre.trips) {
            std::vector<Param> v = base;
            for (Param& x : oltre.params()) v.push_back(std::move(x));
            add(Check::WindowDerogationUseless, 1, g.src, std::move(v));
        }
    }
    // K-CTR-227: una sospensione per luogo che non toglie nessun giorno in piu' del calendario della scuola o del centro del luogo.
    for (const PersonSuspension& s : p.person_suspensions) {
        if (s.target != SuspensionTarget::Place || s.range.from > s.range.to) continue;
        const std::vector<const School*>& at = idx.schools_at(s.code);
        if (at.size() != 1 || !at.front()->calendar || !idx.calendar(at.front()->calendar->code)) continue;
        bool toglie = false;
        for (Day d = s.range.from; d <= s.range.to && !toglie; ++d) toglie = institute_calendar_on(idx, at.front(), d) != CalendarCover::Closed;
        if (!toglie)
            add(Check::WindowSuspensionDouble, 0, s.src,
                {ref_param("luogo", Element::Place, s.code), date_param("dal", s.range.from), date_param("al", s.range.to),
                 ref_param("calendario", Element::Calendar, at.front()->calendar->code)});
    }
}

}  // namespace kzero
