// K-Zero API - le linee: elementi, registro, confronto (vedi linee_scrittura.hpp).
#include "linee_scrittura.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>

#include "linee_a_mano.hpp"

namespace kzero::api::linee {

namespace {

const char* kGiorni[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};

double km(double v) { return std::round(v * 1000.0) / 1000.0; }

JsonDati giorni_json(const kzero::Weekdays& w) {
    JsonDati g = JsonDati::array();
    for (int i = 0; i < 7; ++i)
        if (w.has(static_cast<kzero::Weekday>(i))) g.push_back(kGiorni[i]);
    return g;
}
JsonDati esterni_json(const std::vector<kzero::ExternalCode>& v) {
    JsonDati a = JsonDati::array();
    for (const kzero::ExternalCode& e : v) a.push_back({{"sistema", e.system}, {"tipo", e.type}, {"codice", e.code}});
    return a;
}
JsonDati coincidenze_json(const std::vector<kzero::Connection>& v) {
    JsonDati a = JsonDati::array();
    for (const kzero::Connection& c : v)
        a.push_back({{"luogo", c.place.code}, {"servizio_esterno", c.external_service}, {"orario", kzero::text_from_minutes(c.time)},
                     {"tipo", c.kind == kzero::ConnectionKind::WaitArrival ? "aspettare_arrivo" : "garantire_partenza"}});
    return a;
}

JsonDati corsa(const kzero::LineRegister& r, const kzero::LineTrip& t, const kzero::LineTripVersion& v) {
    JsonDati c = {{"codice", v.trip}, {"nome", t.name}};
    if (!t.external.empty()) c["codici_esterni"] = esterni_json(t.external);
    JsonDati servizi = JsonDati::array();
    for (const kzero::LinePart& p : v.lines)   // tutte le linee della versione, nell'ordine dei pezzi
        if (const kzero::ServiceLine* l = r.line(p.line.code)) servizi.push_back(l->service);
    c["servizi"] = servizi;
    c["calendario"] = v.calendar;
    JsonDati ps = JsonDati::array();
    for (const kzero::LineStop& s : v.stops) {
        JsonDati x = {{"luogo", s.place}, {"orario", kzero::text_from_minutes(s.time)}};
        if (s.departure) x["partenza"] = kzero::text_from_minutes(*s.departure);
        if (s.transit) x["transito"] = true;
        if (s.loaded_km || s.empty_km) {
            JsonDati m = JsonDati::object();
            if (s.loaded_km) m["pieni"] = km(*s.loaded_km);
            if (s.empty_km) m["vuoti"] = km(*s.empty_km);
            x["km"] = m;
        }
        ps.push_back(x);
    }
    c["passaggi"] = ps;
    // I km totali solo se il committente li ha scritti tutti e due (D5): con uno solo, il conto dei 50 km degli orari di lavoro (route_km)
    // conterebbe 0 l'altro. Quello che manca resta "non scritto", nel registro e nell'elenco.
    if (v.total_loaded_km && v.total_empty_km) c["km_totali"] = {{"pieni", km(*v.total_loaded_km)}, {"vuoti", km(*v.total_empty_km)}};
    if (!v.connections.empty()) c["coincidenze"] = coincidenze_json(v.connections);
    if (!v.display_text.empty()) c["testo_esposto"] = v.display_text;
    if (!v.note.empty()) c["nota"] = v.note;
    return c;
}
// Il motivo delle sospensioni fatte dal registro: fisso, come nel K-023. Quello vero, e chi l'ha deciso, stanno solo in linee.json.
constexpr const char* kSospensione = "Interruzione della corsa di linea";

// La deviazione che prende quel giorno (nullptr: la versione).
const kzero::LineDeviation* deviazione_del(const kzero::LineTrip& t, const kzero::LineTripVersion& v, kzero::Day g) {
    for (const kzero::LineDeviation& d : t.deviations)
        if (kzero::line_deviation_takes(v, d, g)) return &d;
    return nullptr;
}
// Il calendario di una versione (d = nullptr) o di una sua deviazione. Le date e le sospensioni si tagliano sul suo periodo (fuori sarebbero K-CTR-013).
// Le interruzioni stanno in tutti i calendari della corsa; una data aggiunta in uno solo, quello del contenuto che vale quel giorno: vince su "toglie",
// quindi nel calendario sbagliato farebbe girare la corsa due volte. Una data aggiunta di un giorno in cui la corsa gira gia' non cambia niente e resta.
JsonDati calendario(const kzero::LineTrip& t, const kzero::LineTripVersion& v, const kzero::LineDeviation* d) {
    const kzero::LineTripVersion x = d ? kzero::line_deviation_as_version(v, *d) : v;
    const std::string quale = d ? " (deviazione " + std::to_string(d->number) + ")" : v.number > 1 ? " (versione " + std::to_string(v.number) + ")" : std::string();
    JsonDati c = {{"codice", x.calendar},
                  {"nome", "Corsa di linea " + t.code + quale},
                  {"base", x.base},
                  {"dal", kzero::text_from_day(x.valid.from)},
                  {"al", kzero::text_from_day(x.valid.to)},
                  {"giorni", giorni_json(x.days)}};
    const auto dentro = [&](kzero::Day g) { return x.valid.from <= g && g <= x.valid.to; };
    JsonDati date = JsonDati::array(), sospensioni = JsonDati::array(), toglie = JsonDati::array();
    for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(t))
        if (dentro(e->date) && deviazione_del(t, v, e->date) == d &&
            std::none_of(t.interruptions.begin(), t.interruptions.end(), [&](const kzero::LineInterruption& i) { return i.covers(e->date); }))
            date.push_back(kzero::text_from_day(e->date));
    for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(t)) {
        const kzero::Day dal = std::max(i->from, x.valid.from), al = i->to ? std::min(*i->to, x.valid.to) : x.valid.to;
        if (dal <= al) sospensioni.push_back({{"dal", kzero::text_from_day(dal)}, {"al", kzero::text_from_day(al)}, {"motivo", kSospensione}});
    }
    if (!d)
        for (const kzero::LineDeviation* y : kzero::line_deviations_of(t, v.number))
            if (const kzero::DateRange r = kzero::line_deviation_range(v, *y); r.from <= r.to) toglie.push_back(y->calendar);
    if (!date.empty()) c["date_aggiunte"] = date;
    if (!sospensioni.empty()) c["sospensioni"] = sospensioni;
    if (!toglie.empty()) c["toglie"] = {{"calendari", toglie}};
    return c;
}

// Le corse che il registro fa, in ordine di "dal": ogni versione, poi le sue deviazioni con almeno un giorno nel periodo della versione.
void ogni_corsa(const kzero::LineTrip& t, const std::function<void(const kzero::LineTripVersion&, const kzero::LineTripVersion&, const kzero::LineDeviation*)>& fai) {
    for (const kzero::LineTripVersion* v : kzero::line_versions_by_date(t)) {
        fai(*v, *v, nullptr);
        for (const kzero::LineDeviation* d : kzero::line_deviations_of(t, v->number))
            if (const kzero::LineTripVersion x = kzero::line_deviation_as_version(*v, *d); x.valid.from <= x.valid.to) fai(*v, x, d);
    }
}

// Il servizio e il calendario di una linea, dalle versioni e dalle deviazioni di tutte le corse che la fanno (in ordine di corsa e di "dal").
void servizio(const kzero::LineRegister& r, const kzero::ServiceLine& l, Elementi& e) {
    JsonDati calendari = JsonDati::array(), fermate = JsonDati::array();
    std::set<kzero::Code> luoghi;
    std::optional<kzero::DateRange> periodo;
    for (const kzero::LineTrip& t : r.trips)
        ogni_corsa(t, [&](const kzero::LineTripVersion&, const kzero::LineTripVersion& v, const kzero::LineDeviation*) {
            if (!v.does(l.code)) return;
            calendari.push_back(v.calendar);
            periodo = periodo ? kzero::DateRange{std::min(periodo->from, v.valid.from), std::max(periodo->to, v.valid.to)} : v.valid;
            // La domanda: i luoghi del suo pezzo, senza i transiti, ognuno una volta sola (due volte sarebbe K-CTR-175).
            const kzero::LinePartsResolved p = kzero::resolve_line_parts(v);
            for (std::size_t i = 0; i < p.range.size() && i < v.lines.size(); ++i) {
                if (v.lines[i].line.code != l.code) continue;
                for (std::size_t k = p.range[i].first; k <= p.range[i].second; ++k)
                    if (!v.stops[k].transit && luoghi.insert(v.stops[k].place).second) fermate.push_back({{"luogo", v.stops[k].place}});
            }
        });
    if (!periodo || l.service.empty()) return;
    JsonDati g = {{"codice", l.group}, {"tipo", "utenti_linea"}, {"verso", "andata"}, {"conteggi", "non_noti"}, {"fermate", fermate}};
    JsonDati s = {{"codice", l.service}, {"nome", l.name}};
    if (!l.external.empty()) s["codici_esterni"] = esterni_json(l.external);
    s["tipo"] = "linea";
    s["contratto"] = l.contract.code;
    s["calendario"] = l.calendar;
    s["liberta_oraria"] = {{"tipo", "fissa"}};
    s["domanda"] = {{"gruppi", JsonDati::array({g})}};
    e.servizi.push_back({l.service, s});
    e.calendari.push_back({l.calendar, JsonDati{{"codice", l.calendar},
                                                {"nome", "Linea " + l.code},
                                                {"dal", kzero::text_from_day(periodo->from)},
                                                {"al", kzero::text_from_day(periodo->to)},
                                                {"giorni", JsonDati::array()},
                                                {"aggiunge", {{"calendari", calendari}}}}});
}

}  // namespace

Elementi elementi(const kzero::LineRegister& r) {
    Elementi e;
    for (const kzero::LineTrip& t : r.trips)
        ogni_corsa(t, [&](const kzero::LineTripVersion& v, const kzero::LineTripVersion& x, const kzero::LineDeviation* d) {
            e.corse.push_back({x.trip, corsa(r, t, x)});
            e.calendari.push_back({x.calendar, calendario(t, v, d)});
        });
    for (const kzero::ServiceLine& l : r.lines) servizio(r, l, e);
    for (const kzero::LineLot& x : r.lots) {
        std::vector<kzero::Code>& v = e.lotti[x.code];
        for (const kzero::ServiceLine& l : r.lines)   // anche una linea finita resta nel suo lotto
            if (l.lot && l.lot->code == x.code && !l.service.empty()) v.push_back(l.service);
    }
    return e;
}

namespace {
JsonDati solo(const JsonDati& x, const std::vector<const char*>& campi) {
    JsonDati o = JsonDati::object();
    for (const char* c : campi)
        if (x.contains(c)) o[c] = x.at(c);
    return o;
}
}  // namespace

JsonDati calendario_comune(const JsonDati& c) {
    return solo(c, {"nome", "base", "dal", "al", "giorni", "date_aggiunte", "date_tolte", "sospensioni", "aggiunge", "toglie"});
}

// --- Il registro come documento ------------------------------------------------------------------------------------------------

JsonDati segno(const kzero::LineMark& m) {
    return {{"data", kzero::text_from_day(m.mark.date)}, {"riferimento", m.mark.reference}, {"utente", m.user}};
}
JsonDati conferma(const kzero::LineConfirmation& c) {
    return {{"da", c.from}, {"data", kzero::text_from_day(c.date)}, {"ora", kzero::text_from_minutes(c.time)}};
}
void con_scelte(JsonDati& j, const kzero::CancelledChoices& c) {
    if (c.view) j["come_si_vede"] = *c.view == kzero::CancelledView::Removed ? "tolta" : "resta";
    if (c.hours) j["orario_autista"] = *c.hours == kzero::CancelledHours::Later ? "dopo" : "solito";
    if (c.no_trips) j["senza_corse"] = *c.no_trips == kzero::NoTripsDay::StaysHome ? "non_viene" : "viene";
}
JsonDati fermata(const kzero::LineStop& s) {
    JsonDati x = {{"orario", kzero::text_from_minutes(s.time)}, {"luogo", s.place}};
    if (s.departure) x["partenza"] = kzero::text_from_minutes(*s.departure);
    if (s.transit) x["transito"] = true;
    return x;
}
void con_correzioni(JsonDati& j, const std::vector<kzero::LineEdit>& v) {
    if (v.empty()) return;
    JsonDati a = JsonDati::array();
    for (const kzero::LineEdit& e : v) {
        JsonDati x = segno(e.mark);
        x["cosa"] = e.what;
        if (e.previous_confirmation) x["conferma_di_prima"] = conferma(*e.previous_confirmation);
        for (const kzero::LineStop& s : e.previous_stops) x["fermate_di_prima"].push_back(fermata(s));
        a.push_back(x);
    }
    j["correzioni"] = a;
}

namespace {

JsonDati passaggio(const kzero::LinePoint& p) {
    JsonDati x = {{"luogo", p.place}};
    if (p.occurrence) x["volta"] = p.occurrence;
    return x;
}
// Quello che la corsa fa, in una versione o in una deviazione.
void con_contenuto(JsonDati& j, const kzero::LineTripBody& v) {
    JsonDati linee = JsonDati::array();
    for (const kzero::LinePart& p : v.lines) {
        JsonDati x = {{"linea", p.line.code}};
        if (p.from) x["da"] = passaggio(*p.from);
        if (p.to) x["a"] = passaggio(*p.to);
        linee.push_back(x);
    }
    j["linee"] = linee;
    JsonDati fermate = JsonDati::array();
    for (const kzero::LineStop& s : v.stops) {
        JsonDati x = fermata(s);
        if (s.loaded_km) x["km_pieni"] = km(*s.loaded_km);
        if (s.empty_km) x["km_vuoti"] = km(*s.empty_km);
        fermate.push_back(x);
    }
    j["fermate"] = fermate;
    if (v.total_loaded_km || v.total_empty_km) {
        JsonDati t = JsonDati::object();
        if (v.total_loaded_km) t["pieni"] = km(*v.total_loaded_km);
        if (v.total_empty_km) t["vuoti"] = km(*v.total_empty_km);
        j["km_totali"] = t;
    }
    if (!v.connections.empty()) j["coincidenze"] = coincidenze_json(v.connections);
    if (!v.display_text.empty()) j["testo_esposto"] = v.display_text;
    if (!v.note.empty()) j["nota"] = v.note;
    j["elementi"] = {{"corsa", v.trip}, {"calendario", v.calendar}};
}
JsonDati versione_json(const kzero::LineTripVersion& v) {
    JsonDati j = {{"numero", v.number}, {"dal", kzero::text_from_day(v.valid.from)}, {"al", kzero::text_from_day(v.valid.to)}, {"scritta", segno(v.mark)}};
    con_correzioni(j, v.edits);
    if (v.shortens) {
        JsonDati a = {{"versione", v.shortens->version}, {"al_prima", kzero::text_from_day(v.shortens->previous_end)},
                      {"al", kzero::text_from_day(v.shortens->end)}};
        if (v.shortens->before_line_end) a["fine_annullabile"] = kzero::text_from_day(*v.shortens->before_line_end);
        j["accorcia"] = a;
    }
    if (v.before_line_end) j["al_prima_della_fine"] = kzero::text_from_day(*v.before_line_end);
    j["calendario_base"] = v.base;
    j["giorni"] = giorni_json(v.days);
    con_contenuto(j, v);
    return j;
}
const char* decisa_da(kzero::LineStopBy b) {
    return b == kzero::LineStopBy::Company ? "azienda" : b == kzero::LineStopBy::External ? "causa_esterna" : "committente";
}
// I cambi temporanei di una corsa (K-046). Solo quello che c'e': una corsa senza e' scritta come nella versione 1.
void con_i_cambi_temporanei(JsonDati& j, const kzero::LineTrip& t) {
    JsonDati deviazioni = JsonDati::array(), interruzioni = JsonDati::array(), date = JsonDati::array();
    for (const kzero::LineTripVersion* v : kzero::line_versions_by_date(t))
        for (const kzero::LineDeviation* d : kzero::line_deviations_of(t, v->number)) {
            JsonDati x = {{"numero", d->number}, {"versione", d->version}, {"dal", kzero::text_from_day(d->from)}};
            if (d->to) x["al"] = kzero::text_from_day(*d->to);
            if (d->days) x["giorni"] = giorni_json(*d->days);
            x["motivo"] = d->reason;
            x["scritta"] = segno(d->mark);
            con_correzioni(x, d->edits);
            con_contenuto(x, *d);
            deviazioni.push_back(x);
        }
    for (const kzero::LineInterruption* i : kzero::line_interruptions_by_date(t)) {
        JsonDati x = {{"dal", kzero::text_from_day(i->from)}};
        if (i->to) x["al"] = kzero::text_from_day(*i->to);
        x["decisa_da"] = decisa_da(i->by);
        x["motivo"] = i->reason;
        if (i->confirmation) x["conferma"] = conferma(*i->confirmation);
        con_scelte(x, i->choices);
        if (i->to_reorganize) x["da_riorganizzare"] = {{"data", kzero::text_from_day(i->to_reorganize->date)}, {"riferimento", i->to_reorganize->reference}};
        x["scritta"] = segno(i->mark);
        con_correzioni(x, i->edits);
        interruzioni.push_back(x);
    }
    for (const kzero::LineExtraDay* e : kzero::line_extra_days_by_date(t))
        date.push_back({{"data", kzero::text_from_day(e->date)}, {"motivo", e->reason}, {"scritta", segno(e->mark)}});
    if (!deviazioni.empty()) j["deviazioni"] = deviazioni;
    if (!interruzioni.empty()) j["interruzioni"] = interruzioni;
    if (!date.empty()) j["date_aggiunte"] = date;
}

}  // namespace

JsonDati contenuto(const kzero::LineTripBody& v) {
    JsonDati j = JsonDati::object();
    con_contenuto(j, v);
    j.erase("elementi");
    return j;
}

JsonDati registro(const kzero::LineRegister& r) {
    JsonDati d = {{"schema", "linee"}, {"schema_versione", kVersione}, {"ultimo_numero_linea", r.last_line}, {"ultimo_numero_corsa", r.last_trip}};
    if (!r.lots.empty()) {
        JsonDati a = JsonDati::array();
        for (const kzero::LineLot& x : r.lots) {
            JsonDati j = {{"codice", x.code}};
            if (!x.name.empty()) j["nome"] = x.name;
            j["contratto"] = x.contract.code;
            if (!x.note.empty()) j["nota"] = x.note;
            j["scritta"] = segno(x.mark);
            con_correzioni(j, x.edits);
            a.push_back(j);
        }
        d["lotti"] = a;
    }
    JsonDati linee = JsonDati::array();
    for (const kzero::ServiceLine& l : r.lines) {
        JsonDati j = {{"codice", l.code}, {"nome", l.name}, {"contratto", l.contract.code}};
        if (l.lot) j["lotto"] = l.lot->code;
        if (!l.external.empty()) j["codici_esterni"] = esterni_json(l.external);
        j["scritta"] = segno(l.mark);
        con_correzioni(j, l.edits);
        if (l.end) {
            JsonDati f = segno(l.end->mark);
            f["dal"] = kzero::text_from_day(l.end->from);
            f["decisa_da"] = l.end->by == kzero::LineEndBy::Company ? "azienda" : "committente";
            j["fine"] = f;
        }
        if (!l.service.empty()) j["elementi"] = {{"servizio", l.service}, {"gruppo", l.group}, {"calendario", l.calendar}};
        linee.push_back(j);
    }
    d["linee"] = linee;
    JsonDati corse = JsonDati::array();
    for (const kzero::LineTrip& t : r.trips) {
        JsonDati j = {{"codice", t.code}, {"nome", t.name}};
        if (!t.external.empty()) j["codici_esterni"] = esterni_json(t.external);
        j["scritta"] = segno(t.mark);
        con_correzioni(j, t.edits);
        JsonDati v = JsonDati::array();
        for (const kzero::LineTripVersion* x : kzero::line_versions_by_date(t)) v.push_back(versione_json(*x));
        j["versioni"] = v;
        con_i_cambi_temporanei(j, t);
        corse.push_back(j);
    }
    d["corse"] = corse;
    if (!r.removed.empty()) {
        JsonDati a = JsonDati::array();
        for (const kzero::RemovedLine& x : r.removed) {
            JsonDati j = segno(x.mark);
            j["elemento"] = x.code;
            if (!x.versions.empty()) j["versioni"] = x.versions;
            if (!x.deviations.empty()) j["deviazioni"] = x.deviations;
            for (const auto& [campo, giorni] : {std::pair<const char*, const std::vector<kzero::Day>*>{"interruzioni", &x.interruptions}, {"date_aggiunte", &x.extra_days}})
                for (const kzero::Day g : *giorni) j[campo].push_back(kzero::text_from_day(g));
            a.push_back(j);
        }
        d["tolte"] = a;
    }
    return d;
}

// --- I file che cambiano ---------------------------------------------------------------------------------------------------------

namespace {

// I campi del registro nell'elemento che c'e' gia': gli altri (scritti a mano) restano.
void metti(JsonDati& x, const JsonDati& atteso, const std::vector<const char*>& campi) {
    for (const char* c : campi) {
        if (atteso.contains(c)) x[c] = atteso.at(c);
        else x.erase(c);
    }
}
void unisci_servizio(JsonDati& x, const JsonDati& atteso) {
    metti(x, atteso, {"nome", "codici_esterni", "tipo", "contratto", "calendario", "liberta_oraria"});
    const JsonDati& g = atteso.at("domanda").at("gruppi").at(0);
    for (JsonDati& y : x["domanda"]["gruppi"])
        if (y.at("codice") == g.at("codice")) {
            metti(y, g, {"tipo", "verso", "conteggi", "fermate"});
            return;
        }
    x["domanda"]["gruppi"].push_back(g);
}
// Tutto il calendario: quello che c'era scritto a mano (date, sospensioni, collegamenti) lo guarda prima scritto_a_mano, che ferma il comando se un
// giorno si perderebbe (K-046, D3).
void unisci_calendario(JsonDati& x, const JsonDati& atteso) {
    metti(x, atteso, {"nome", "base", "dal", "al", "giorni", "date_aggiunte", "date_tolte", "sospensioni", "aggiunge", "toglie"});
}
void unisci_corsa(JsonDati& x, const JsonDati& atteso) { x = atteso; }

std::map<kzero::Code, const JsonDati*> per_codice(const std::vector<std::pair<kzero::Code, JsonDati>>& v) {
    std::map<kzero::Code, const JsonDati*> m;
    for (const auto& [c, x] : v) m.emplace(c, &x);
    return m;
}

}  // namespace

std::map<std::string, JsonDati> documenti_dopo(const Lettura& vecchia, const kzero::LineRegister& prima, const kzero::LineRegister& dopo) {
    std::map<std::string, JsonDati> out;
    const Elementi a = elementi(prima), b = elementi(dopo);
    const auto doc = [&](const std::string& file, const char* schema, int versione, const char* elenco) -> JsonDati& {
        const auto it = out.find(file);
        if (it != out.end()) return it->second;
        const auto v = vecchia.documenti.find(file);
        JsonDati& d = out[file] = v != vecchia.documenti.end() ? v->second : JsonDati{{"schema", schema}, {"schema_versione", versione}, {elenco, JsonDati::array()}};
        if (!d.contains(elenco)) d[elenco] = JsonDati::array();
        return d;
    };
    // Solo gli elementi che cambiano: quelli di un'altra linea, o cambiati a mano e non toccati da questo comando, restano com'erano.
    const auto aggiorna = [&](const char* file, const char* schema, int versione, const std::vector<std::pair<kzero::Code, JsonDati>>& va,
                              const std::vector<std::pair<kzero::Code, JsonDati>>& vb, void (*unisci)(JsonDati&, const JsonDati&)) {
        const auto ma = per_codice(va), mb = per_codice(vb);
        std::set<kzero::Code> via;
        for (const auto& [c, x] : ma)
            if (!mb.count(c)) via.insert(c);
        std::vector<std::pair<kzero::Code, const JsonDati*>> cambiati;
        for (const auto& [c, x] : vb) {
            const auto it = ma.find(c);
            if (it == ma.end() || *it->second != x) cambiati.push_back({c, &x});
        }
        if (via.empty() && cambiati.empty()) return;
        JsonDati& elenco = doc(file, schema, versione, schema)[schema];
        JsonDati resta = JsonDati::array();
        for (JsonDati& x : elenco)
            if (!via.count(x.at("codice").get<std::string>())) resta.push_back(std::move(x));
        for (const auto& nuovo : cambiati) {
            const auto it = std::find_if(resta.begin(), resta.end(), [&](const JsonDati& y) { return y.at("codice").get<std::string>() == nuovo.first; });
            if (it == resta.end()) resta.push_back(*nuovo.second);
            else unisci(*it, *nuovo.second);
        }
        elenco = std::move(resta);
    };
    aggiorna("servizi.json", "servizi", 4, a.servizi, b.servizi, unisci_servizio);
    aggiorna("corse.json", "corse", 1, a.corse, b.corse, unisci_corsa);
    aggiorna("calendari.json", "calendari", 2, a.calendari, b.calendari, unisci_calendario);
    // "aggiunge" c'e' dalla versione 2 di calendari.json (la 2 contiene la 1).
    if (const auto it = out.find("calendari.json"); it != out.end() && it->second.at("schema_versione").get<int>() < 2)
        for (const JsonDati& c : it->second.at("calendari"))
            if (c.contains("aggiunge") || c.contains("toglie")) {
                it->second["schema_versione"] = 2;
                break;
            }
    // I lotti: si toccano solo i servizi delle linee; il gruppo sparisce solo quando non ne ha piu' nessuno.
    std::set<kzero::Code> lotti;
    for (const auto* e : {&a, &b})
        for (const auto& [c, v] : e->lotti) lotti.insert(c);
    for (const kzero::Code& c : lotti) {
        const auto ia = a.lotti.find(c), ib = b.lotti.find(c);
        const std::vector<kzero::Code> vuoto;
        const std::vector<kzero::Code>& sa = ia == a.lotti.end() ? vuoto : ia->second;
        const std::vector<kzero::Code>& sb = ib == b.lotti.end() ? vuoto : ib->second;
        const kzero::LineLot* la = prima.lot(c);
        const kzero::LineLot* lb = dopo.lot(c);
        const bool testi = la && lb && (la->name != lb->name || la->note != lb->note);
        if (sa == sb && !testi) continue;
        JsonDati& gruppi = doc("gruppi_servizi.json", "gruppi_servizi", 1, "gruppi_servizi")["gruppi_servizi"];
        auto g = std::find_if(gruppi.begin(), gruppi.end(), [&](const JsonDati& x) { return x.at("codice").get<std::string>() == c; });
        if (g == gruppi.end()) {
            if (sb.empty()) continue;   // nessun gruppo da scrivere: nome e nota restano nel registro
            gruppi.push_back({{"codice", c}, {"contratto", lb->contract.code}, {"servizi", JsonDati::array()}});
            g = gruppi.end() - 1;
        }
        if (lb && (testi || (*g).at("servizi").empty())) {
            if (lb->name.empty()) (*g).erase("nome");
            else (*g)["nome"] = lb->name;
            if (lb->note.empty()) (*g).erase("nota");
            else (*g)["nota"] = lb->note;
        }
        JsonDati servizi = JsonDati::array();
        for (const JsonDati& s : (*g).at("servizi")) {
            const std::string x = s.get<std::string>();
            const bool della_linea = std::find(sa.begin(), sa.end(), x) != sa.end();
            if (!della_linea || std::find(sb.begin(), sb.end(), x) != sb.end()) servizi.push_back(x);
        }
        for (const kzero::Code& x : sb)
            if (std::find(servizi.begin(), servizi.end(), JsonDati(x)) == servizi.end()) servizi.push_back(x);
        if (servizi.empty()) gruppi.erase(g);
        else (*g)["servizi"] = servizi;
    }
    out[kFile] = registro(dopo);
    return out;
}

// --- K-CTR-251 -----------------------------------------------------------------------------------------------------------------------

namespace {

JsonDati servizio_comune(const JsonDati& s, const kzero::Code& gruppo) {
    JsonDati o = solo(s, {"nome", "codici_esterni", "contratto", "calendario", "liberta_oraria"});
    if (s.contains("domanda"))
        for (const JsonDati& g : s.at("domanda").at("gruppi")) {
            if (g.at("codice").get<std::string>() != gruppo) continue;
            JsonDati y = solo(g, {"codice", "verso", "conteggi"});
            y["fermate"] = JsonDati::array();
            for (const JsonDati& f : g.at("fermate")) y["fermate"].push_back(solo(f, {"luogo", "salgono", "scendono"}));
            o["gruppo"] = y;
        }
    return o;
}
const JsonDati* trova(const Lettura& l, const std::string& file, const char* elenco, const kzero::Code& codice) {
    const auto it = l.documenti.find(file);
    if (it == l.documenti.end() || !it->second.contains(elenco)) return nullptr;
    for (const JsonDati& x : it->second.at(elenco))
        if (x.contains("codice") && x.at("codice") == codice) return &x;
    return nullptr;
}
// Il primo campo diverso, in ordine di nome (vuoto = uguali).
std::string primo_diverso(const JsonDati& a, const JsonDati& b) {
    std::set<std::string> chiavi;
    for (const JsonDati* x : {&a, &b})
        for (const auto& [k, v] : x->items()) chiavi.insert(k);
    for (const std::string& k : chiavi)
        if (!a.contains(k) || !b.contains(k) || a.at(k) != b.at(k)) return k;
    return std::string();
}

}  // namespace

std::vector<kzero::Problem> controlla_elementi(const Lettura& l) {
    std::vector<kzero::Problem> out;
    const kzero::LineRegister& r = l.pacchetto.line_register;
    if (!r.present) return out;
    const kzero::Index idx(l.pacchetto);
    std::vector<kzero::Problem> scarto;   // i problemi del registro li da' il nucleo: qui serve sapere di chi parlano
    const kzero::LineReported detti = kzero::check_line_register(l.pacchetto, idx, scarto);
    const Elementi e = elementi(r);
    const auto servizi = per_codice(e.servizi), corse = per_codice(e.corse), calendari = per_codice(e.calendari);
    const auto problema = [&](int variante, const kzero::Source& dove, std::vector<kzero::Param> p) {
        out.push_back(kzero::Problem{kzero::Check::LineElementChanged, variante, dove, std::move(p)});
    };
    const auto confronta = [&](const std::string& di, const kzero::Source& dove, const char* cosa, const char* file, const char* elenco,
                               const kzero::Code& codice, kzero::Element tipo, const JsonDati& atteso,
                               const std::function<JsonDati(const JsonDati&)>& comuni) {
        std::vector<kzero::Param> p = {kzero::text_param("di", di), kzero::text_param("cosa", cosa), kzero::ref_param("codice", tipo, codice)};
        const JsonDati* x = trova(l, file, elenco, codice);
        if (!x) return problema(1, dove, std::move(p));
        const std::string d = primo_diverso(comuni(atteso), comuni(*x));
        if (d.empty()) return;
        p.push_back(kzero::text_param("campo", d));
        problema(0, dove, std::move(p));
    };
    const auto intero = [](const JsonDati& x) { return x; };
    std::set<kzero::Code> calendari_detti;   // delle versioni di cui il registro dice gia' un errore
    for (const kzero::LineTrip& t : r.trips)
        for (const kzero::LineTripVersion& v : t.versions)
            if (detti.versions.count({t.code, v.number})) {
                calendari_detti.insert(v.calendar);
                for (const kzero::LineDeviation* d : kzero::line_deviations_of(t, v.number)) calendari_detti.insert(d->calendar);
            }
    for (const kzero::ServiceLine& x : r.lines) {
        // Una linea con una versione di cui il registro dice gia' un errore: i suoi elementi dipendono da quella, niente avvisi in piu'.
        bool detta = detti.lines.count(x.code) > 0;
        for (const kzero::LineTrip& t : r.trips)
            for (const kzero::LineTripVersion& v : t.versions) detta = detta || (v.does(x.code) && detti.versions.count({t.code, v.number}) > 0);
        for (const kzero::LineTrip& t : r.trips)   // anche per una deviazione con una linea che la sua versione non fa (K-CTR-254)
            for (const kzero::LineDeviation& d : t.deviations) detta = detta || (d.does(x.code) && detti.versions.count({t.code, d.version}) > 0);
        // ... e nemmeno se nel file il suo calendario aggiunge quello di una versione detta (es. li' la linea e' scritta con un altro codice).
        if (const kzero::Calendar* k = idx.calendar(x.calendar))
            for (const kzero::CalendarLink& a : k->adds) detta = detta || calendari_detti.count(a.ref.code) > 0;
        if (detta) continue;
        const std::string di = "Linea " + x.code;
        const bool con_corse = std::any_of(r.trips.begin(), r.trips.end(), [&](const kzero::LineTrip& t) {
            return std::any_of(t.versions.begin(), t.versions.end(), [&](const kzero::LineTripVersion& v) { return v.does(x.code); });
        });
        if (!con_corse) continue;   // nessuna corsa: nessun elemento
        const auto s = servizi.find(x.service);
        if (s == servizi.end()) {   // una corsa la fa, ma il registro non dice i suoi elementi
            problema(1, x.src, {kzero::text_param("di", di), kzero::text_param("cosa", "il servizio"), kzero::text_param("codice", "della linea")});
            continue;
        }
        confronta(di, x.src, "il servizio", "servizi.json", "servizi", x.service, kzero::Element::Service, *s->second,
                  [&](const JsonDati& y) { return servizio_comune(y, x.group); });
        confronta(di, x.src, "il calendario", "calendari.json", "calendari", x.calendar, kzero::Element::Calendar, *calendari.at(x.calendar), calendario_comune);
        if (!x.lot) continue;
        // Il lotto: il servizio nel suo gruppo, e il gruppo con il nome, la nota e il contratto del registro (una volta per lotto).
        const JsonDati* g = trova(l, "gruppi_servizi.json", "gruppi_servizi", x.lot->code);
        const bool c_e = g && std::any_of(g->at("servizi").begin(), g->at("servizi").end(), [&](const JsonDati& y) { return y == x.service; });
        if (!c_e)
            problema(2, x.src, {kzero::text_param("di", di), kzero::text_param("lotto", x.lot->code), kzero::ref_param("codice", kzero::Element::Service, x.service)});
    }
    for (const kzero::LineLot& x : r.lots) {
        const auto it = e.lotti.find(x.code);
        const JsonDati* g = trova(l, "gruppi_servizi.json", "gruppi_servizi", x.code);
        if (!g || it == e.lotti.end() || it->second.empty()) continue;
        // Il contratto diverso da quello di una sua linea lo dice gia' K-CTR-254: niente avviso in piu' sullo stesso lotto.
        if (std::any_of(r.lines.begin(), r.lines.end(), [&](const kzero::ServiceLine& y) { return y.lot && y.lot->code == x.code && detti.lines.count(y.code); })) continue;
        JsonDati atteso = {{"contratto", x.contract.code}};
        if (!x.name.empty()) atteso["nome"] = x.name;
        if (!x.note.empty()) atteso["nota"] = x.note;
        const std::string d = primo_diverso(atteso, solo(*g, {"nome", "nota", "contratto"}));
        if (!d.empty())
            problema(3, x.src, {kzero::text_param("di", "Lotto " + x.code), kzero::text_param("lotto", x.code), kzero::text_param("campo", d)});
    }
    for (const kzero::LineTrip& t : r.trips)
        ogni_corsa(t, [&](const kzero::LineTripVersion& v, const kzero::LineTripVersion& x, const kzero::LineDeviation* d) {
            if (detti.versions.count({t.code, v.number})) return;
            const std::string di = "Corsa di linea " + t.code + (d ? " (deviazione " + std::to_string(d->number) + ")" : " (versione " + std::to_string(v.number) + ")");
            confronta(di, x.src, "la corsa", "corse.json", "corse", x.trip, kzero::Element::Trip, *corse.at(x.trip), intero);
            confronta(di, x.src, "il calendario", "calendari.json", "calendari", x.calendar, kzero::Element::Calendar, *calendari.at(x.calendar), calendario_comune);
        });
    // K-047: una corsa che per una scritta a mano gira due volte lo stesso giorno, con i giorni (una volta per corsa).
    for (const kzero::LineTrip& t : r.trips) {
        std::set<kzero::Code> diversi;
        bool detta = false;
        ogni_corsa(t, [&](const kzero::LineTripVersion& v, const kzero::LineTripVersion& x, const kzero::LineDeviation*) {
            detta = detta || detti.versions.count({t.code, v.number}) > 0;
            const JsonDati* k = trova(l, "calendari.json", "calendari", x.calendar);
            if (k && calendario_comune(*k) != calendario_comune(*calendari.at(x.calendar))) diversi.insert(x.calendar);
        });
        if (detta || diversi.empty()) continue;
        const DueVolte due = due_volte(t, idx, diversi);
        if (due.giorni.empty()) continue;
        std::string quali;
        for (const kzero::Code& c : due.calendari) quali += (quali.empty() ? "" : ", ") + c;
        kzero::Param giorni = kzero::days_param("giorni", due.giorni.front());
        giorni.days = due.giorni;
        problema(4, t.src, {kzero::text_param("di", "Corsa di linea " + t.code), giorni, kzero::text_param("calendari", quali), kzero::number_param("quanti", static_cast<long long>(due.calendari.size()))});
    }
    return out;
}

}  // namespace kzero::api::linee
