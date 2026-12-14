// K-Zero - schede della ditta (K-029): vedi schede_ditta.hpp.
#include "schede_ditta.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <sstream>
#include <tuple>

#include "ricerca.hpp"

namespace kzero {

// --- I conti delle schede --------------------------------------------------------------------------------------------------

CardCounting::CardCounting(const Package& p) : p_(p) {
    for (const ServiceCard& s : p.service_cards) {
        for (const CardVersion& v : s.versions) of_[&v] = &s;
        if (!s.company()) clients_.emplace(s.id, &s);
    }
    for (const ServiceCard& s : p.service_cards)
        if (s.company())
            for (const CompanyCardLink& l : s.links) links_to_[l.card_id].push_back({&s, &l});
}

const ServiceCard* CardCounting::card_of(const CardVersion& v) const {
    const auto it = of_.find(&v);
    return it == of_.end() ? nullptr : it->second;
}

const ServiceCard* CardCounting::client_card(const std::string& id) const {
    const auto it = clients_.find(id);
    return it == clients_.end() ? nullptr : it->second;
}

const CompanyCardWhich* CardCounting::choice_at(const ServiceCard& company, const std::string& client_id, Day d) const {
    const CompanyCardWhich* out = nullptr;
    for (const CompanyCardWhich& w : company.which)
        if (w.card_id == client_id && w.from <= d && (!out || w.from >= out->from)) out = &w;
    return out;
}

const CompanyCardWhich* CardCounting::out_by_choice(const ServiceCard& company, Day d) const {
    for (const CompanyCardLink& l : company.links) {
        if (!l.covers(d)) continue;
        const CompanyCardWhich* w = choice_at(company, l.card_id, d);
        if (w && !w->company) return w;
    }
    return nullptr;
}

bool CardCounting::company_counts(const ServiceCard& company, Day d) const {
    bool vale = false;
    for (const CardVersion& v : company.versions) vale = vale || company_version_counts(v, d);
    return vale && !out_by_choice(company, d);
}

// Solo una versione accettata (e non tolta da una versione accettata dopo) conta, nei giorni in cui vale. Lo stato si guarda anche qui, non
// solo nella lettura: un periodo scritto a mano in una bozza (K-CTR-202 v2) non la fa mai contare.
bool CardCounting::company_version_counts(const CardVersion& v, Day d) const {
    return v.company && v.company->state() == CompanyCardState::Accepted && !v.company->replaced_by && v.valid.from <= d && d <= v.valid.to;
}

const ServiceCard* CardCounting::replaced_by(const ServiceCard& client, Day d) const {
    const auto it = links_to_.find(client.id);
    if (it == links_to_.end()) return nullptr;
    for (const auto& [ditta, legame] : it->second)
        if (legame->covers(d) && company_counts(*ditta, d)) return ditta;
    return nullptr;
}

int CardCounting::known(const ServiceCard& company, const CompanyCardLink& link, Day d) const {
    int k = link.known;
    if (const CompanyCardWhich* w = choice_at(company, link.card_id, d); w && w->company) k = std::max(k, w->known);
    return k;
}

bool CardCounting::counts(const CardVersion& v, Day d) const {
    if (d < v.valid.from || d > v.valid.to) return false;
    const ServiceCard* s = card_of(v);
    if (!s) return true;
    if (s->company()) return company_version_counts(v, d) && company_counts(*s, d);
    return replaced_by(*s, d) == nullptr;
}

std::vector<CardCountGap> CardCounting::gaps(const CardVersion& v) const {
    std::vector<CardCountGap> out;
    const ServiceCard* s = card_of(v);
    if (!s) return out;
    for (Day d = v.valid.from; d <= v.valid.to; ++d) {
        std::optional<CardCountGap> g;
        if (s->company()) {
            if (const CompanyCardWhich* w = out_by_choice(*s, d)) {
                const ServiceCard* c = client_card(w->card_id);
                g = CardCountGap{{d, d}, CardGapReason::OutByChoice, c ? c->code : w->card_id};
            }
        } else if (const ServiceCard* x = replaced_by(*s, d)) {
            g = CardCountGap{{d, d}, CardGapReason::ReplacedByCompany, x->code};
        }
        if (!g) continue;
        if (!out.empty() && out.back().range.to + 1 == d && out.back().reason == g->reason && out.back().card == g->card)
            out.back().range.to = d;
        else
            out.push_back(*g);
    }
    return out;
}

std::vector<CardConflict> CardCounting::conflicts() const {
    std::vector<CardConflict> out;
    // Un giorno si unisce all'avviso con la stessa chiave (variante, scheda della ditta, scheda del committente, versione, altra scheda) il cui
    // periodo finisce il giorno prima, anche se non e' l'ultimo scritto (K-030): due avvisi diversi negli stessi giorni si alternano
    // nell'elenco. L'ordine resta quello in cui ogni avviso compare la prima volta.
    using Chiave = std::tuple<int, const ServiceCard*, const ServiceCard*, const CardVersion*, const ServiceCard*>;
    std::map<Chiave, std::size_t> ultimo;   // per ogni chiave, l'avviso piu' recente
    const auto aggiungi = [&](CardConflict c, Day d) {
        const Chiave k{c.variant, c.company, c.client, c.client_version, c.other};
        const auto it = ultimo.find(k);
        if (it != ultimo.end() && out[it->second].range.to + 1 == d) {
            out[it->second].range.to = d;
            return;
        }
        c.range = {d, d};
        ultimo[k] = out.size();
        out.push_back(c);
    };
    for (const ServiceCard& c : p_.service_cards) {
        if (c.company()) continue;
        const auto it = links_to_.find(c.id);
        if (it == links_to_.end()) continue;
        for (const CardVersion& cv : c.versions)
            for (Day d = cv.valid.from; d <= cv.valid.to; ++d) {
                // v0: la scheda della ditta conta e ne prende il posto, ma questa versione del committente nessuna scelta la conosceva.
                for (const auto& [ditta, legame] : it->second) {
                    if (!legame->covers(d) || !company_counts(*ditta, d)) continue;
                    if (cv.number > known(*ditta, *legame, d)) aggiungi(CardConflict{0, ditta, &c, &cv, nullptr, {}}, d);
                    break;
                }
                // v1: una scheda della ditta fuori per "vale il committente", ma il committente resta fuori per un'altra.
                const ServiceCard* sostituta = replaced_by(c, d);
                if (!sostituta) continue;
                for (const auto& [ditta, legame] : it->second) {
                    if (ditta == sostituta || !legame->covers(d)) continue;
                    const CompanyCardWhich* w = out_by_choice(*ditta, d);
                    if (w && w->card_id == c.id) aggiungi(CardConflict{1, ditta, &c, &cv, sostituta, {}}, d);
                }
            }
    }
    return out;
}

// --- Stati ------------------------------------------------------------------------------------------------------------------

bool company_transition_allowed(CompanyCardState from, CompanyCardState to) {
    switch (from) {
        case CompanyCardState::Draft:
            return to == CompanyCardState::Sent || to == CompanyCardState::Accepted || to == CompanyCardState::Withdrawn;
        case CompanyCardState::Sent:
            return to == CompanyCardState::Accepted || to == CompanyCardState::Rejected || to == CompanyCardState::Withdrawn;
        case CompanyCardState::Accepted:
        case CompanyCardState::Rejected:
        case CompanyCardState::Withdrawn: return false;
    }
    return false;
}

// --- Il contenuto -----------------------------------------------------------------------------------------------------------

namespace {

double tre_decimali(double v) { return std::round(v * 1000.0) / 1000.0; }

// Il luogo scritto (un luogo o una scuola) e come si riconosce la riga: scuola (il luogo di una scuola della scheda), casa, luogo.
struct LuogoScritto {
    Code place;
    bool school_code = false;   // scritto con il codice di una scuola
    Code school;
};
std::optional<LuogoScritto> luogo_scritto(const Code& c, const Index& idx) {
    if (const School* s = idx.school(c)) return LuogoScritto{s->place.code, true, s->code};
    if (idx.place(c)) return LuogoScritto{c, false, {}};
    return std::nullopt;
}

}  // namespace

CompanyCardFault company_card_prepare(Card& k, const Index& idx) {
    CompanyCardFault f;
    const auto ferma = [&](CompanyCardFault::Kind kind, int stop = -1) {
        f.kind = kind;
        f.stop = stop;
        return f;
    };
    // Le righe: di scuola se il luogo e' quello di una scuola della scheda; casa se e' un luogo privato; altrimenti un luogo.
    std::set<Code> luoghi_scuole;
    for (const Code& sc : k.schools)
        if (const School* s = idx.school(sc)) luoghi_scuole.insert(s->place.code);
    for (CardStop& s : k.stops) {
        const Place* pl = idx.place(s.place);
        if (luoghi_scuole.count(s.place)) s.match = CardStopMatch::School;
        else if (pl && pl->is_private) s.match = CardStopMatch::Home;
        else s.match = CardStopMatch::ExternalCode;
    }
    // I totali, calcolati.
    k.pupils = 0;
    double pieni = 0, vuoti = 0;
    for (const CardStop& s : k.stops) {
        k.pupils += s.boarding;
        pieni += s.loaded_km.value_or(0.0);
        vuoti += s.empty_km.value_or(0.0);
    }
    k.total_loaded_km = tre_decimali(pieni);
    k.total_empty_km = tre_decimali(vuoti);
    if (k.schools.empty()) return ferma(CompanyCardFault::Kind::NoSchools);
    if (k.to < k.from) return ferma(CompanyCardFault::Kind::PeriodReversed);
    if (k.cadence_form == CadenceForm::MarkedDays && k.days.empty()) return ferma(CompanyCardFault::Kind::NoDays);
    if (k.cadence_form == CadenceForm::ListedDates) {
        if (k.dates.empty()) return ferma(CompanyCardFault::Kind::NoDates);
        for (Day d : k.dates)
            if (d < k.from || d > k.to) return ferma(CompanyCardFault::Kind::DateOutside);
    }
    std::sort(k.dates.begin(), k.dates.end());
    k.dates.erase(std::unique(k.dates.begin(), k.dates.end()), k.dates.end());
    std::sort(k.breaks.begin(), k.breaks.end(), [](const DateRange& a, const DateRange& b) { return a.from < b.from; });
    for (std::size_t j = 0; j < k.breaks.size(); ++j) {
        const DateRange& b = k.breaks[j];
        if (b.to < b.from) return ferma(CompanyCardFault::Kind::BreakReversed);
        if (b.from < k.from || b.to > k.to) return ferma(CompanyCardFault::Kind::BreakOutside);
        if (j > 0 && b.from <= k.breaks[j - 1].to) return ferma(CompanyCardFault::Kind::BreaksOverlap);
        for (Day d : k.dates)
            if (d >= b.from && d <= b.to) return ferma(CompanyCardFault::Kind::DateInBreak);
    }
    if (const std::optional<CardContentFault> c = card_content_fault(k, idx, true)) {
        f.kind = CompanyCardFault::Kind::Content;
        f.content = c;
        f.stop = c->stop;
        return f;
    }
    k.total_days = card_days(k, idx);
    return f;
}

bool company_vehicle_allowed(const Vehicle& v, const Code& company, const Card& k, const Index& idx) {
    if (v.hypothetical) return false;
    if (v.company.code == company) return true;
    const CardLoanCover c = card_vehicle_loan(v, company, k, DateRange{k.from, k.to}, idx);
    return c.any_loan && c.days > 0 && c.covered == c.days;
}

Card company_copy_of(const ServiceCard& s, const CardVersion& v, const Index& idx) {
    Card k = v.card;
    if (!s.company()) {
        k.nr.clear();
        k.calendar_word.clear();
        k.cadence_word.clear();
        k.is_change = false;
        // Il tipo: quello scelto per la versione, o quello del suo servizio (versioni scritte prima del K-024).
        if (!k.chosen)
            if (const Service* sv = idx.service(v.service))
                if (sv->kind.known() && !sv->groups.empty() && sv->groups.front().type.known()) {
                    Card::ChosenKind ck;
                    ck.kind.kind = sv->kind.value();
                    ck.kind.kind_description = sv->kind_description;
                    ck.kind.group = sv->groups.front().type.value();
                    ck.kind.group_description = sv->groups.front().type_description;
                    k.chosen = ck;
                }
        // Il mezzo: solo il codice del mezzo riconosciuto (la targa scritta dal committente non e' un codice).
        if (k.vehicle && k.vehicle->code) {
            CardVehicle m;
            m.code = k.vehicle->code;
            k.vehicle = m;
        } else {
            k.vehicle.reset();
        }
    }
    if (k.chosen) {
        k.chosen->from_rule = false;
        k.chosen->rule.clear();
    }
    for (CardStop& f : k.stops) {
        f.row = 0;
        f.src = Source{};
    }
    return k;
}

// --- I valori dall'ingresso standard ----------------------------------------------------------------------------------------

bool CompanyCardLines::empty() const {
    return !name && !moment && !direction && !schools && !period && !cadence && !days && !dates && !breaks && !calendar && !vehicle_set &&
           !freedom && !kind && !individual && !equipped && !disabled_set && !stops && edits.empty() && !how && !to_whom && !which_company;
}

namespace {

std::string pulito(std::string t) {
    std::size_t a = 0, b = t.size();
    while (a < b && (t[a] == ' ' || t[a] == '\t')) ++a;
    while (b > a && (t[b - 1] == ' ' || t[b - 1] == '\t')) --b;
    return t.substr(a, b - a);
}
std::string minuscolo(std::string t) {
    for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return t;
}
std::vector<std::string> dividi(const std::string& t, char sep) {
    std::vector<std::string> out;
    std::string x;
    for (char c : t) {
        if (c == sep) {
            out.push_back(pulito(x));
            x.clear();
        } else {
            x += c;
        }
    }
    out.push_back(pulito(x));
    return out;
}
// Le parole separate da spazi.
std::vector<std::string> parole(const std::string& t) {
    std::vector<std::string> out;
    std::istringstream in(t);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}
bool codice_ok(const std::string& c) {
    if (c.empty() || c.size() > 64) return false;
    return std::all_of(c.begin(), c.end(), [](char x) {
        return std::isalnum(static_cast<unsigned char>(x)) || x == '-' || x == '_' || x == '.';
    });
}
std::optional<int> intero(const std::string& t, int massimo) {
    if (t.empty() || t.size() > 6 || !std::all_of(t.begin(), t.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
        return std::nullopt;
    const int n = std::stoi(t);
    if (n > massimo) return std::nullopt;
    return n;
}
// Un numero di km: cifre con la virgola o il punto (al massimo tre decimali), da 0 a 9999.
std::optional<double> km_di(std::string t) {
    std::replace(t.begin(), t.end(), ',', '.');
    if (t.empty() || t.size() > 9) return std::nullopt;
    int punti = 0, decimali = 0;
    for (char c : t) {
        if (c == '.') {
            if (++punti > 1) return std::nullopt;
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(c))) return std::nullopt;
        if (punti) ++decimali;
    }
    if (t.front() == '.' || t.back() == '.' || decimali > 3) return std::nullopt;
    const double v = std::stod(t);
    if (v > 9999) return std::nullopt;
    return tre_decimali(v);
}
std::optional<Weekday> giorno_di(const std::string& t) {
    static const char* nomi[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
    const std::string m = minuscolo(t);
    for (int i = 0; i < 7; ++i)
        if (m == nomi[i]) return static_cast<Weekday>(i);
    return std::nullopt;
}
std::optional<std::pair<Day, Day>> due_date(const std::string& t) {
    const std::vector<std::string> p = parole(t);
    if (p.size() != 2) return std::nullopt;
    const auto a = day_from_text(p[0]), b = day_from_text(p[1]);
    if (!a || !b) return std::nullopt;
    return std::make_pair(*a, *b);
}
// LUOGO[/VOLTA]
std::optional<CompanyStopRef> rif_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    if (p.size() > 2 || !codice_ok(p[0])) return std::nullopt;
    CompanyStopRef r;
    r.place = p[0];
    if (p.size() == 2) {
        const auto v = intero(p[1], 100);
        if (!v || *v < 1) return std::nullopt;
        r.occurrence = *v;
    }
    return r;
}
// HH:MM / LUOGO [/ sale N] [/ scende N] [/ km N] [/ km vuoti N] [/ accompagnatore sale|scende]
std::optional<CompanyStopLine> fermata_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    if (p.size() < 2) return std::nullopt;
    CompanyStopLine f;
    const auto ora = minutes_from_text(p[0]);
    if (!ora || !codice_ok(p[1])) return std::nullopt;
    f.time = *ora;
    f.place = p[1];
    std::set<std::string> visti;
    for (std::size_t i = 2; i < p.size(); ++i) {
        const std::vector<std::string> w = parole(minuscolo(p[i]));
        if (w.size() == 2 && (w[0] == "sale" || w[0] == "salgono")) {
            const auto n = intero(w[1], 10000);
            if (!n || !visti.insert("sale").second) return std::nullopt;
            f.boarding = *n;
        } else if (w.size() == 2 && (w[0] == "scende" || w[0] == "scendono")) {
            const auto n = intero(w[1], 10000);
            if (!n || !visti.insert("scende").second) return std::nullopt;
            f.alighting = *n;
        } else if (w.size() == 2 && w[0] == "km") {
            const auto n = km_di(w[1]);
            if (!n || !visti.insert("km").second) return std::nullopt;
            f.loaded_km = *n;
        } else if (w.size() == 3 && w[0] == "km" && w[1] == "vuoti") {
            const auto n = km_di(w[2]);
            if (!n || !visti.insert("vuoti").second) return std::nullopt;
            f.empty_km = *n;
        } else if (w.size() == 2 && w[0] == "accompagnatore" && (w[1] == "sale" || w[1] == "scende")) {
            if (!visti.insert("acc").second) return std::nullopt;
            f.escort = w[1] == "sale" ? AssistantMove::Boards : AssistantMove::Alights;
        } else {
            return std::nullopt;
        }
    }
    return f;
}
std::optional<ServiceKind> tipo_servizio_di(const std::string& t) {
    const std::string m = minuscolo(t);
    if (m == "linea") return ServiceKind::Line;
    if (m == "scolastico") return ServiceKind::School;
    if (m == "disabili") return ServiceKind::Disability;
    if (m == "ncc") return ServiceKind::Ncc;
    if (m == "altro") return ServiceKind::Other;
    return std::nullopt;
}
std::optional<GroupType> tipo_gruppo_di(const std::string& t) {
    const std::string m = minuscolo(t);
    if (m == "studenti") return GroupType::Students;
    if (m == "disabili") return GroupType::Disabled;
    if (m == "utenti_linea") return GroupType::LineUsers;
    if (m == "adulti_autorizzati") return GroupType::AuthorizedAdults;
    if (m == "altro") return GroupType::Other;
    return std::nullopt;
}
// "tipo / gruppo", ognuno con ": descrizione" per "altro".
std::optional<CardKind> tipo_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, '/');
    if (p.size() != 2) return std::nullopt;
    CardKind k;
    const auto parte = [](const std::string& x, std::string& descr) -> std::string {
        const std::size_t c = x.find(':');
        if (c == std::string::npos) return pulito(x);
        descr = pulito(x.substr(c + 1));
        return pulito(x.substr(0, c));
    };
    const auto s = tipo_servizio_di(parte(p[0], k.kind_description));
    const auto g = tipo_gruppo_di(parte(p[1], k.group_description));
    if (!s || !g) return std::nullopt;
    if ((*s == ServiceKind::Other) != !k.kind_description.empty()) return std::nullopt;
    if ((*g == GroupType::Other) != !k.group_description.empty()) return std::nullopt;
    k.kind = *s;
    k.group = *g;
    return k;
}
std::optional<bool> si_no(const std::string& t) {
    const std::string m = minuscolo(t);
    if (m == "si" || m == "si'" || m == "sì") return true;
    if (m == "no") return false;
    return std::nullopt;
}
bool testo_ok(const std::string& t) { return t.size() <= 300; }

}  // namespace

CompanyCardLines parse_company_card_lines(const std::vector<std::string>& lines, CompanyLinesMode mode) {
    CompanyCardLines in;
    std::set<std::string> visti;
    int n = 0;
    const auto sbagliata = [&](CompanyLinesFault f, const std::string& campo) {
        in.fault = f;
        in.field = campo;
        in.line = n;
        return in;
    };
    for (const std::string& riga : lines) {
        ++n;
        const std::size_t due = riga.find(':');
        if (due == std::string::npos) return sbagliata(CompanyLinesFault::UnknownField, pulito(riga));
        const std::string campo = minuscolo(pulito(riga.substr(0, due)));
        const std::string valore = pulito(riga.substr(due + 1));
        const auto unico = [&](const std::string& c) { return visti.insert(c).second; };
        const auto male = [&](const std::string& c) { return sbagliata(CompanyLinesFault::BadValue, c); };
        if (mode == CompanyLinesMode::State) {
            if (campo == "come") {
                if (!unico(campo)) return sbagliata(CompanyLinesFault::RepeatedField, campo);
                if (valore.empty() || !testo_ok(valore)) return male(campo);
                in.how = valore;
            } else if (campo == "a chi") {
                if (!unico(campo)) return sbagliata(CompanyLinesFault::RepeatedField, campo);
                if (valore.empty() || !testo_ok(valore)) return male(campo);
                in.to_whom = valore;
            } else {
                return sbagliata(CompanyLinesFault::UnknownField, campo);
            }
            continue;
        }
        if (mode == CompanyLinesMode::Which) {
            if (campo != "vale") return sbagliata(CompanyLinesFault::UnknownField, campo);
            if (!unico(campo)) return sbagliata(CompanyLinesFault::RepeatedField, campo);
            const std::string m = minuscolo(valore);
            if (m != "ditta" && m != "committente") return male(campo);
            in.which_company = m == "ditta";
            continue;
        }
        // Le modifiche a pezzi delle fermate.
        const auto modifica = [&](CompanyStopEdit e) {
            e.line = n;
            in.edits.push_back(e);
        };
        if (campo == "togli fermata") {
            const auto r = rif_di(valore);
            if (!r) return male(campo);
            CompanyStopEdit e;
            e.kind = CompanyStopEdit::Kind::Remove;
            e.ref = *r;
            modifica(e);
            continue;
        }
        if (campo.rfind("aggiungi fermata ", 0) == 0) {
            const std::vector<std::string> w = parole(campo.substr(17));
            if (w.size() != 2 || (w[0] != "dopo" && w[0] != "prima")) return sbagliata(CompanyLinesFault::UnknownField, campo);
            // Il riferimento con le maiuscole come scritte (i codici le contano).
            const std::string originale = pulito(riga.substr(0, due));
            const std::size_t sp = originale.find_last_of(' ');
            const auto r = rif_di(originale.substr(sp + 1));
            const auto f = fermata_di(valore);
            if (!r || !f) return male("aggiungi fermata");
            CompanyStopEdit e;
            e.kind = w[0] == "dopo" ? CompanyStopEdit::Kind::AddAfter : CompanyStopEdit::Kind::AddBefore;
            e.target = *r;
            e.stop = *f;
            modifica(e);
            continue;
        }
        if (campo == "sposta fermata") {
            const std::vector<std::string> w = parole(valore);
            if (w.size() != 3 || (w[1] != "dopo" && w[1] != "prima")) return male(campo);
            const auto a = rif_di(w[0]), b = rif_di(w[2]);
            if (!a || !b) return male(campo);
            CompanyStopEdit e;
            e.kind = w[1] == "dopo" ? CompanyStopEdit::Kind::MoveAfter : CompanyStopEdit::Kind::MoveBefore;
            e.ref = *a;
            e.target = *b;
            modifica(e);
            continue;
        }
        if (campo == "orario" || campo == "salgono" || campo == "scendono" || campo == "accompagnatore") {
            const std::vector<std::string> w = parole(valore);
            if (w.size() != 2) return male(campo);
            const auto r = rif_di(w[0]);
            if (!r) return male(campo);
            CompanyStopEdit e;
            e.ref = *r;
            if (campo == "orario") {
                const auto t = minutes_from_text(w[1]);
                if (!t) return male(campo);
                e.kind = CompanyStopEdit::Kind::Time;
                e.time = *t;
            } else if (campo == "accompagnatore") {
                const std::string m = minuscolo(w[1]);
                if (m != "sale" && m != "scende" && m != "nessuno") return male(campo);
                e.kind = CompanyStopEdit::Kind::Escort;
                e.escort = m == "sale" ? AssistantMove::Boards : m == "scende" ? AssistantMove::Alights : AssistantMove::None;
            } else {
                const auto x = intero(w[1], 10000);
                if (!x) return male(campo);
                e.kind = campo == "salgono" ? CompanyStopEdit::Kind::Boarding : CompanyStopEdit::Kind::Alighting;
                e.number = *x;
            }
            modifica(e);
            continue;
        }
        if (campo == "km") {
            const std::vector<std::string> w = parole(valore);
            if (w.size() != 3) return male(campo);
            const auto r = rif_di(w[0]);
            const std::string quali = minuscolo(w[1]);
            if (!r || (quali != "pieni" && quali != "vuoti")) return male(campo);
            CompanyStopEdit e;
            e.kind = quali == "pieni" ? CompanyStopEdit::Kind::LoadedKm : CompanyStopEdit::Kind::EmptyKm;
            e.ref = *r;
            if (w[2] != "-") {
                const auto k = km_di(w[2]);
                if (!k) return male(campo);
                e.km = *k;
            }
            modifica(e);
            continue;
        }
        if (campo == "fermata") {
            const auto f = fermata_di(valore);
            if (!f) return male(campo);
            if (!in.stops) in.stops.emplace();
            in.stops->push_back(*f);
            continue;
        }
        // I campi della scheda: una volta sola.
        if (!unico(campo)) {
            static const std::set<std::string> noti = {"nome", "verso", "momento", "scuole", "periodo", "cadenza", "giorni", "date",
                                                       "interruzioni", "calendario", "mezzo", "liberta", "tipo", "individualizzato",
                                                       "attrezzato", "disabili"};
            return sbagliata(noti.count(campo) ? CompanyLinesFault::RepeatedField : CompanyLinesFault::UnknownField, campo);
        }
        if (campo == "nome") {
            if (!testo_ok(valore)) return male(campo);
            in.name = valore;
        } else if (campo == "momento") {
            if (!testo_ok(valore)) return male(campo);
            in.moment = valore;
        } else if (campo == "verso") {
            const std::string m = minuscolo(valore);
            if (m != "andata" && m != "ritorno") return male(campo);
            in.direction = m == "andata" ? Direction::Outbound : Direction::Return;
        } else if (campo == "scuole") {
            std::vector<Code> v;
            for (const std::string& c : dividi(valore, ',')) {
                if (!codice_ok(c) || std::find(v.begin(), v.end(), c) != v.end()) return male(campo);
                v.push_back(c);
            }
            in.schools = v;
        } else if (campo == "periodo") {
            const auto d = due_date(valore);
            if (!d) return male(campo);
            in.period = DateRange{d->first, d->second};
        } else if (campo == "cadenza") {
            const std::string m = minuscolo(valore);
            if (m != "giorni_segnati" && m != "date_elencate") return male(campo);
            in.cadence = m == "giorni_segnati" ? CadenceForm::MarkedDays : CadenceForm::ListedDates;
        } else if (campo == "giorni") {
            Weekdays w;
            if (!valore.empty())
                for (const std::string& g : dividi(valore, ',')) {
                    const auto x = giorno_di(g);
                    if (!x || w.has(*x)) return male(campo);
                    w.add(*x);
                }
            in.days = w;
        } else if (campo == "date") {
            std::vector<Day> v;
            if (!valore.empty())
                for (const std::string& g : dividi(valore, ',')) {
                    const auto x = day_from_text(g);
                    if (!x) return male(campo);
                    v.push_back(*x);
                }
            in.dates = v;
        } else if (campo == "interruzioni") {
            std::vector<DateRange> v;
            if (!valore.empty() && minuscolo(valore) != "nessuna")
                for (const std::string& g : dividi(valore, ';')) {
                    const auto x = due_date(g);
                    if (!x) return male(campo);
                    v.push_back({x->first, x->second});
                }
            in.breaks = v;
        } else if (campo == "calendario") {
            if (!codice_ok(valore)) return male(campo);
            in.calendar = valore;
        } else if (campo == "mezzo") {
            in.vehicle_set = true;
            if (minuscolo(valore) != "nessuno") {
                if (!codice_ok(valore)) return male(campo);
                in.vehicle = valore;
            }
        } else if (campo == "liberta") {
            const std::vector<std::string> w = parole(minuscolo(valore));
            if (w.empty() || w.size() > 2 || (w[0] != "libera" && w[0] != "fissa")) return male(campo);
            in.freedom = w[0] == "libera" ? TimeFreedom::Free : TimeFreedom::Fixed;
            if (w.size() == 2) {
                const auto x = intero(w[1], 1440);
                if (!x) return male(campo);
                in.threshold = *x;
            }
        } else if (campo == "tipo") {
            const auto k = tipo_di(valore);
            if (!k) return male(campo);
            in.kind = *k;
        } else if (campo == "individualizzato" || campo == "attrezzato") {
            const auto b = si_no(valore);
            if (!b) return male(campo);
            (campo == "individualizzato" ? in.individual : in.equipped) = *b;
        } else if (campo == "disabili") {
            in.disabled_set = true;
            if (minuscolo(valore) != "non scritto") {
                const auto x = intero(valore, 10000);
                if (!x) return male(campo);
                in.disabled = *x;
            }
        } else {
            return sbagliata(CompanyLinesFault::UnknownField, campo);
        }
    }
    if (in.stops && !in.edits.empty()) {
        n = in.edits.front().line;
        return sbagliata(CompanyLinesFault::StopsAndEdits, "fermata");
    }
    return in;
}

namespace {

// Le fermate della versione di prima, con il loro riferimento (luogo e volta): le modifiche a pezzi si riferiscono a queste.
struct Riga {
    CardStop stop;
    bool removed = false;
    int id = 0;
};

}  // namespace

CompanyCardApply apply_company_card_lines(Card& k, CompanyVersion& cv, std::string& name, const CompanyCardLines& in, bool from_zero,
                                          const Code& company, const Index& idx) {
    CompanyCardApply out;
    Card nuova = k;
    CompanyVersion nv = cv;
    std::string nome = name;
    const auto rifiuta = [&](CompanyCardApply::Refusal r, const std::string& detail, int line = 0) {
        out.refusal = r;
        out.detail = detail;
        out.line = line;
        return out;
    };
    const auto cosa = [&](const char* c) {
        if (std::find(out.what.begin(), out.what.end(), c) == out.what.end()) out.what.push_back(c);
    };
    if (from_zero) {
        const std::vector<std::pair<bool, const char*>> servono = {
            {in.direction.has_value(), "verso"}, {in.schools.has_value(), "scuole"},     {in.period.has_value(), "periodo"},
            {in.cadence.has_value(), "cadenza"}, {in.calendar.has_value(), "calendario"}, {in.freedom.has_value(), "liberta"},
            {in.kind.has_value(), "tipo"},       {in.stops.has_value(), "fermata"}};
        for (const auto& [c_e, campo] : servono)
            if (!c_e) return rifiuta(CompanyCardApply::Refusal::MissingField, campo);
    }
    if (in.name && *in.name != nome) {
        nome = *in.name;
        cosa("nome");
    }
    if (in.moment && *in.moment != nuova.service_text) {
        nuova.service_text = *in.moment;
        cosa("momento");
    }
    if (in.direction && *in.direction != nuova.direction) {
        nuova.direction = *in.direction;
        cosa("verso");
    }
    if (in.schools) {
        for (const Code& c : *in.schools)
            if (!idx.school(c)) return rifiuta(CompanyCardApply::Refusal::SchoolUnknown, c);
        if (*in.schools != nuova.schools) {
            nuova.schools = *in.schools;
            cosa("scuole");
        }
    }
    if (in.period && (in.period->from != nuova.from || in.period->to != nuova.to)) {
        nuova.from = in.period->from;
        nuova.to = in.period->to;
        cosa("periodo");
    }
    if (in.cadence && *in.cadence != nuova.cadence_form) {
        nuova.cadence_form = *in.cadence;
        cosa("cadenza");
    }
    if (in.days) {
        bool uguali = true;
        for (int i = 0; i < 7; ++i) uguali = uguali && in.days->has(static_cast<Weekday>(i)) == nuova.days.has(static_cast<Weekday>(i));
        if (!uguali) {
            nuova.days = *in.days;
            cosa("giorni");
        }
    }
    if (in.dates) {
        std::vector<Day> d = *in.dates;
        std::sort(d.begin(), d.end());
        d.erase(std::unique(d.begin(), d.end()), d.end());
        if (d != nuova.dates) {
            nuova.dates = d;
            cosa("date");
        }
    }
    if (in.breaks) {
        bool uguali = in.breaks->size() == nuova.breaks.size();
        for (std::size_t i = 0; uguali && i < in.breaks->size(); ++i)
            uguali = (*in.breaks)[i].from == nuova.breaks[i].from && (*in.breaks)[i].to == nuova.breaks[i].to;
        if (!uguali) {
            nuova.breaks = *in.breaks;
            cosa("interruzioni");
        }
    }
    if (in.calendar) {
        if (!idx.calendar(*in.calendar)) return rifiuta(CompanyCardApply::Refusal::CalendarUnknown, *in.calendar);
        if (*in.calendar != nuova.base_calendar) {
            nuova.base_calendar = *in.calendar;
            cosa("calendario");
        }
    }
    if (in.vehicle_set) {
        const std::optional<Code> prima = nuova.vehicle ? nuova.vehicle->code : std::nullopt;
        if (in.vehicle) {
            if (!idx.vehicle(*in.vehicle)) return rifiuta(CompanyCardApply::Refusal::VehicleUnknown, *in.vehicle);
            CardVehicle m;
            m.code = *in.vehicle;
            nuova.vehicle = m;
        } else {
            nuova.vehicle.reset();
        }
        if (prima != (nuova.vehicle ? nuova.vehicle->code : std::nullopt)) cosa("mezzo");
    }
    if (in.freedom && (*in.freedom != nv.freedom || in.threshold != nv.agree_threshold_min)) {
        nv.freedom = *in.freedom;
        nv.agree_threshold_min = in.threshold;
        cosa("liberta");
    }
    bool particolari = false;
    if (in.kind && (!nuova.chosen || nuova.chosen->kind != *in.kind)) {
        Card::ChosenKind ck;
        ck.kind = *in.kind;
        nuova.chosen = ck;
        particolari = true;
    }
    if (in.individual && nuova.individual != in.individual) {
        nuova.individual = in.individual;
        particolari = true;
    }
    if (in.equipped && nuova.equipped != in.equipped) {
        nuova.equipped = in.equipped;
        particolari = true;
    }
    if (in.disabled_set && nuova.disabled != in.disabled) {
        nuova.disabled = in.disabled;
        particolari = true;
    }
    if (from_zero) {
        if (!nuova.individual) nuova.individual = false;
        if (!nuova.equipped) nuova.equipped = false;
    }
    // Le fermate: tutte (fermata:) oppure a pezzi.
    const auto luogo_di = [&](const Code& c, Code& luogo) -> bool {
        const auto l = luogo_scritto(c, idx);
        if (!l) return false;
        luogo = l->place;
        return true;
    };
    std::set<Code> scritte_come_scuola;   // codici di scuole scritti al posto di un luogo
    const auto nuova_fermata = [&](const CompanyStopLine& f, CardStop& s, int line) -> bool {
        s = CardStop{};
        s.time = f.time;
        if (!luogo_di(f.place, s.place)) {
            rifiuta(CompanyCardApply::Refusal::PlaceUnknown, f.place, line);
            return false;
        }
        if (idx.school(f.place)) scritte_come_scuola.insert(f.place);
        s.boarding = f.boarding;
        s.alighting = f.alighting;
        s.loaded_km = f.loaded_km;
        s.empty_km = f.empty_km;
        s.escort = f.escort;
        return true;
    };
    std::vector<CardStop> fermate = nuova.stops;
    if (in.stops) {
        std::vector<CardStop> v;
        for (const CompanyStopLine& f : *in.stops) {
            CardStop s;
            if (!nuova_fermata(f, s, 0)) return out;
            v.push_back(s);
        }
        fermate = v;
    } else if (!in.edits.empty()) {
        std::vector<Riga> righe;
        for (std::size_t i = 0; i < nuova.stops.size(); ++i) righe.push_back({nuova.stops[i], false, static_cast<int>(i)});
        // Il riferimento LUOGO[/VOLTA] tra le righe di prima.
        const auto trova = [&](const CompanyStopRef& r, int line, int& id) -> bool {
            Code luogo;
            if (!luogo_di(r.place, luogo)) {
                rifiuta(CompanyCardApply::Refusal::StopRefUnknown, r.place, line);
                return false;
            }
            std::vector<int> quali;
            for (const Riga& x : righe)
                if (x.id < static_cast<int>(nuova.stops.size()) && nuova.stops[static_cast<std::size_t>(x.id)].place == luogo) quali.push_back(x.id);
            std::sort(quali.begin(), quali.end());
            if (quali.empty() || (r.occurrence > static_cast<int>(quali.size()))) {
                rifiuta(CompanyCardApply::Refusal::StopRefUnknown, r.place + (r.occurrence ? "/" + std::to_string(r.occurrence) : ""), line);
                return false;
            }
            if (r.occurrence == 0 && quali.size() > 1) {
                rifiuta(CompanyCardApply::Refusal::StopRefAmbiguous, r.place, line);
                return false;
            }
            id = quali[static_cast<std::size_t>(r.occurrence == 0 ? 0 : r.occurrence - 1)];
            return true;
        };
        const auto posizione = [&](int id) -> std::size_t {
            for (std::size_t i = 0; i < righe.size(); ++i)
                if (righe[i].id == id) return i;
            return righe.size();
        };
        std::map<int, std::set<std::string>> toccate;   // riga -> cose cambiate (per i conflitti)
        const auto tocca = [&](int id, const std::string& c, int line) -> bool {
            if (toccate[id].count("togli") || (c == "togli" && !toccate[id].empty()) || !toccate[id].insert(c).second) {
                rifiuta(CompanyCardApply::Refusal::StopEditConflict, nuova.stops[static_cast<std::size_t>(id)].place, line);
                return false;
            }
            return true;
        };
        int prossimo = static_cast<int>(nuova.stops.size()) + 1000;
        for (const CompanyStopEdit& e : in.edits) {
            int id = 0;
            switch (e.kind) {
                case CompanyStopEdit::Kind::Remove:
                    if (!trova(e.ref, e.line, id) || !tocca(id, "togli", e.line)) return out;
                    righe[posizione(id)].removed = true;
                    break;
                case CompanyStopEdit::Kind::Time:
                case CompanyStopEdit::Kind::Boarding:
                case CompanyStopEdit::Kind::Alighting:
                case CompanyStopEdit::Kind::LoadedKm:
                case CompanyStopEdit::Kind::EmptyKm:
                case CompanyStopEdit::Kind::Escort: {
                    if (!trova(e.ref, e.line, id) || !tocca(id, std::to_string(static_cast<int>(e.kind)), e.line)) return out;
                    CardStop& s = righe[posizione(id)].stop;
                    if (e.kind == CompanyStopEdit::Kind::Time) s.time = e.time;
                    if (e.kind == CompanyStopEdit::Kind::Boarding) s.boarding = e.number;
                    if (e.kind == CompanyStopEdit::Kind::Alighting) s.alighting = e.number;
                    if (e.kind == CompanyStopEdit::Kind::LoadedKm) s.loaded_km = e.km;
                    if (e.kind == CompanyStopEdit::Kind::EmptyKm) s.empty_km = e.km;
                    if (e.kind == CompanyStopEdit::Kind::Escort) s.escort = e.escort;
                    break;
                }
                case CompanyStopEdit::Kind::MoveAfter:
                case CompanyStopEdit::Kind::MoveBefore: {
                    int dove = 0;
                    if (!trova(e.ref, e.line, id) || !trova(e.target, e.line, dove) || !tocca(id, "sposta", e.line)) return out;
                    if (id == dove || toccate[dove].count("togli")) return rifiuta(CompanyCardApply::Refusal::StopEditConflict, e.target.place, e.line);
                    Riga r = righe[posizione(id)];
                    righe.erase(righe.begin() + static_cast<std::ptrdiff_t>(posizione(id)));
                    const std::size_t p = posizione(dove) + (e.kind == CompanyStopEdit::Kind::MoveAfter ? 1 : 0);
                    righe.insert(righe.begin() + static_cast<std::ptrdiff_t>(p), r);
                    break;
                }
                case CompanyStopEdit::Kind::AddAfter:
                case CompanyStopEdit::Kind::AddBefore: {
                    int dove = 0;
                    if (!trova(e.target, e.line, dove)) return out;
                    if (toccate[dove].count("togli")) return rifiuta(CompanyCardApply::Refusal::StopEditConflict, e.target.place, e.line);
                    Riga r;
                    if (!nuova_fermata(e.stop, r.stop, e.line)) return out;
                    r.id = prossimo++;
                    // Dopo le righe gia' aggiunte dopo la stessa riga (nell'ordine delle righe dell'ingresso).
                    std::size_t p = posizione(dove);
                    if (e.kind == CompanyStopEdit::Kind::AddAfter) {
                        ++p;
                        while (p < righe.size() && righe[p].id >= static_cast<int>(nuova.stops.size()) + 1000) ++p;
                    }
                    righe.insert(righe.begin() + static_cast<std::ptrdiff_t>(p), r);
                    break;
                }
            }
        }
        fermate.clear();
        for (const Riga& r : righe)
            if (!r.removed) fermate.push_back(r.stop);
    }
    // Le fermate cambiate? (luogo, ordine, orari, numeri, km, accompagnatore)
    {
        bool luoghi = fermate.size() != nuova.stops.size(), orari = false, numeri = false, km = false, acc = false;
        for (std::size_t i = 0; !luoghi && i < fermate.size(); ++i) luoghi = fermate[i].place != nuova.stops[i].place;
        if (!luoghi)
            for (std::size_t i = 0; i < fermate.size(); ++i) {
                orari = orari || fermate[i].time != nuova.stops[i].time;
                numeri = numeri || fermate[i].boarding != nuova.stops[i].boarding || fermate[i].alighting != nuova.stops[i].alighting;
                km = km || fermate[i].loaded_km != nuova.stops[i].loaded_km || fermate[i].empty_km != nuova.stops[i].empty_km;
                acc = acc || fermate[i].escort != nuova.stops[i].escort;
            }
        if (luoghi) cosa("fermate");
        if (orari) cosa("orari");
        if (numeri) cosa("numeri");
        if (km) cosa("km");
        if (acc) cosa("accompagnatore");
        nuova.stops = fermate;
    }
    if (particolari) cosa("dati_particolari");
    // Una scuola scritta come luogo di una riga deve essere tra le scuole della scheda.
    for (const Code& sc : scritte_come_scuola)
        if (std::find(nuova.schools.begin(), nuova.schools.end(), sc) == nuova.schools.end()) {
            out.fault.kind = CompanyCardFault::Kind::SchoolRowNotInHeader;
            return rifiuta(CompanyCardApply::Refusal::Content, sc);
        }
    const CompanyCardFault f = company_card_prepare(nuova, idx);
    if (f.kind != CompanyCardFault::Kind::None) {
        out.fault = f;
        return rifiuta(CompanyCardApply::Refusal::Content, std::string());
    }
    if (nuova.vehicle && nuova.vehicle->code) {
        const Vehicle* m = idx.vehicle(*nuova.vehicle->code);
        if (!m || !company_vehicle_allowed(*m, company, nuova, idx)) return rifiuta(CompanyCardApply::Refusal::VehicleNotAllowed, *nuova.vehicle->code);
    }
    if (!from_zero && out.what.empty()) return rifiuta(CompanyCardApply::Refusal::NothingChanged, std::string());
    k = nuova;
    cv = nv;
    name = nome;
    return out;
}

// --- Il servizio del committente di una scheda --------------------------------------------------------------------------------

CardServiceNumber card_service_number_of(const Package& p, const ServiceCard& s, const CardVersion& v, const Index& idx) {
    CardServiceNumber out;
    if (!s.company()) {
        if (const CardProfile* pr = idx.card_profile(s.profile.code)) out.number = card_service_number(v.card.nr, *pr);
        return out;
    }
    std::optional<std::string> comune;
    for (const CompanyCardLink& l : s.links) {
        const ServiceCard* c = nullptr;
        for (const ServiceCard& x : p.service_cards)
            if (!x.company() && x.id == l.card_id) c = &x;
        if (!c || c->versions.empty() || c->client.code != s.client.code) return out;
        const CardProfile* pr = idx.card_profile(c->profile.code);
        if (!pr) return out;
        const std::string n = card_service_number(c->versions.back().card.nr, *pr);
        if (comune && *comune != n) return out;
        comune = n;
    }
    if (comune && !comune->empty()) {
        out.number = *comune;
        out.via_link = true;
    }
    return out;
}

// --- Controlli ----------------------------------------------------------------------------------------------------------------

namespace {

Param scheda_param(const ServiceCard& s) { return ref_param("scheda", Element::ServiceCard, s.code); }

// K-043: ogni controllo dato da check_company_cards sta in kCompanyCardChecks (schede_ditta.hpp), verificato alla compilazione.
template <Check C>
void add(std::vector<Problem>& out, int variant, const Source& where, std::vector<Param> params) {
    static_assert(has_check(kCompanyCardChecks, C), "un controllo nuovo delle schede della ditta va in kCompanyCardChecks (schede_ditta.hpp)");
    out.push_back(Problem{C, variant, where, std::move(params)});
}

}  // namespace

void check_company_cards(const Package& p, const Index& idx, std::vector<Problem>& out) {
    if (!p.has_company_cards) return;
    const CardCounting conti(p);
    std::set<std::string> id_committente;
    for (const ServiceCard& s : p.service_cards)
        if (!s.company()) id_committente.insert(s.id);
    // K-CTR-202: schede_ditta.json incoerente (lo scrivono i comandi: cambiato a mano).
    for (const ServiceCard& s : p.service_cards) {
        if (!s.company()) continue;
        const Param sp = scheda_param(s);
        if (id_committente.count(s.code)) add<Check::CompanyCardsInvalid>(out, 6, s.src, {sp});
        int numero = 0;
        if (s.code.size() == 9 && s.code.rfind("SD-", 0) == 0 && std::all_of(s.code.begin() + 3, s.code.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
            numero = std::stoi(s.code.substr(3));
        if (numero == 0 || numero > p.company_cards_last_number) add<Check::CompanyCardsInvalid>(out, 7, s.src, {sp});
        const Contract* ct = idx.contract(s.contract.code);
        int aperte = 0;
        std::vector<const CardVersion*> accettate;
        for (const CardVersion& v : s.versions) {
            if (!v.company) continue;
            const CompanyVersion& cv = *v.company;
            const Param vp = number_param("versione", v.number);
            if (cv.states.empty() || cv.states.front().state != CompanyCardState::Draft) add<Check::CompanyCardsInvalid>(out, 0, v.src, {sp, vp});
            for (std::size_t i = 1; i < cv.states.size(); ++i) {
                if (!company_transition_allowed(cv.states[i - 1].state, cv.states[i].state)) add<Check::CompanyCardsInvalid>(out, 0, cv.states[i].src, {sp, vp});
                if (cv.states[i].mark.date < cv.states[i - 1].mark.date) add<Check::CompanyCardsInvalid>(out, 1, cv.states[i].src, {sp, vp});
            }
            const CompanyCardState st = cv.state();
            if (st == CompanyCardState::Draft || st == CompanyCardState::Sent) ++aperte;
            const bool accettata = st == CompanyCardState::Accepted;
            const bool conta = company_version_counts_somewhere(v);
            if (accettata) {
                const CompanyCardStateEntry* e = cv.entry(CompanyCardState::Accepted);
                const bool fuori = !e->valid_from || *e->valid_from < v.card.from || *e->valid_from > v.card.to;
                if (fuori || (!conta && !cv.replaced_by) || (conta && (v.valid.from < v.card.from || v.valid.to > v.card.to)))
                    add<Check::CompanyCardsInvalid>(out, 2, v.src, {sp, vp});
                if (conta) accettate.push_back(&v);
            } else if (conta) {
                add<Check::CompanyCardsInvalid>(out, 2, v.src, {sp, vp});
            }
            // La scheda deve tornare (scritta a mano: i comandi non scrivono una scheda che non torna).
            Card k = v.card;
            if (company_card_prepare(k, idx).kind != CompanyCardFault::Kind::None) add<Check::CompanyCardsInvalid>(out, 8, v.src, {sp, vp});
        }
        if (aperte > 1) add<Check::CompanyCardsInvalid>(out, 3, s.src, {sp});
        for (std::size_t i = 0; i < accettate.size(); ++i)
            for (std::size_t j = i + 1; j < accettate.size(); ++j)
                if (accettate[i]->valid.from <= accettate[j]->valid.to && accettate[j]->valid.from <= accettate[i]->valid.to)
                    add<Check::CompanyCardsInvalid>(out, 4, accettate[j]->src, {sp, number_param("versione", accettate[j]->number)});
        // I legami: con una scheda del committente dello stesso committente, della stessa azienda e dello stesso verso.
        for (const CompanyCardLink& l : s.links) {
            const ServiceCard* c = conti.client_card(l.card_id);
            if (!c) {
                bool della_ditta = false;
                for (const ServiceCard& x : p.service_cards) della_ditta = della_ditta || (x.company() && x.id == l.card_id);
                if (della_ditta) add<Check::CompanyCardsInvalid>(out, 5, l.src, {sp, text_param("id", l.card_id)});
                else add<Check::CompanyCardLinkVoid>(out, 0, l.src, {sp, text_param("id", l.card_id)});
                continue;
            }
            const Contract* cc = idx.contract(c->contract.code);
            const bool stesso_verso = c->versions.empty() || s.versions.empty() || c->versions.back().card.direction == s.versions.back().card.direction;
            if (c->client.code != s.client.code || !ct || !cc || cc->company.code != ct->company.code || !stesso_verso)
                add<Check::CompanyCardsInvalid>(out, 5, l.src, {sp, text_param("id", l.card_id)});
        }
    }
    // K-CTR-201: da decidere.
    for (const CardConflict& c : conti.conflicts()) {
        std::vector<Param> par = {scheda_param(*c.company), ref_param("committente", Element::ServiceCard, c.client->code),
                                  number_param("versione", c.client_version->number), date_param("dal", c.range.from), date_param("al", c.range.to)};
        if (c.variant == 1) par.push_back(ref_param("altra", Element::ServiceCard, c.other->code));
        add<Check::CompanyCardsToDecide>(out, c.variant, c.client_version->src, std::move(par));
    }
    // K-CTR-203 (D7 B, solo la variante 0): una scheda della ditta accettata, copiata da una scheda del committente, senza legame con lei,
    // che conta negli stessi giorni del suo originale: un giro in piu'. Un suggerimento, mai un legame.
    for (const ServiceCard& s : p.service_cards) {
        if (!s.company() || !s.copied || !s.copied->from_client) continue;
        const bool legata = std::any_of(s.links.begin(), s.links.end(), [&](const CompanyCardLink& l) { return l.card_id == s.copied->id; });
        if (legata) continue;
        const ServiceCard* c = conti.client_card(s.copied->id);
        if (!c) continue;
        std::optional<DateRange> insieme;
        for (const CardVersion& v : s.versions)
            for (Day d = v.valid.from; d <= v.valid.to; ++d) {
                if (!conti.counts(v, d)) continue;
                bool anche = false;
                for (const CardVersion& w : c->versions) anche = anche || conti.counts(w, d);
                if (!anche) continue;
                if (!insieme) insieme = DateRange{d, d};
                insieme->to = std::max(insieme->to, d);
                insieme->from = std::min(insieme->from, d);
            }
        if (insieme)
            add<Check::CompanyCardMaybeLink>(out, 0, s.src,
                {scheda_param(s), ref_param("committente", Element::ServiceCard, c->code), date_param("dal", insieme->from), date_param("al", insieme->to)});
    }
}

}  // namespace kzero
