// K-Zero API - i turni: turni.json versione 3 dal modello (vedi turni_scrittura.hpp).
#include "turni_scrittura.hpp"

#include "tempo.hpp"

namespace kzero::api::turni {

namespace {

std::string data(kzero::Day d) { return kzero::text_from_day(d); }

JsonDati segno_json(const kzero::LineMark& m) { return {{"data", data(m.mark.date)}, {"riferimento", m.mark.reference}, {"utente", m.user}}; }
void storia(JsonDati& j, const std::optional<kzero::LineMark>& scritta, const std::vector<kzero::LineEdit>& correzioni) {
    if (scritta) j["scritta"] = segno_json(*scritta);
    for (const kzero::LineEdit& e : correzioni) {
        JsonDati x = segno_json(e.mark);
        x["cosa"] = e.what;
        if (!e.hours_before.empty()) {   // K-049
            const auto ore = [](kzero::Minutes dalle, kzero::Minutes alle) { return JsonDati{{"dalle", kzero::text_from_minutes(dalle)}, {"alle", kzero::text_from_minutes(alle)}}; };
            for (const kzero::HoursBefore& h : e.hours_before)
                x["ore_di_prima"].push_back({{"corsa", h.trip}, {"adesso", ore(h.start, h.end)}, {"prima", ore(h.start_before, h.end_before)}, {"ha_girato", h.ran}});
        }
        j["correzioni"].push_back(x);
    }
}
JsonDati riferimenti(const std::vector<kzero::Ref>& v) {
    JsonDati a = JsonDati::array();
    for (const kzero::Ref& r : v) a.push_back(r.code);
    return a;
}
JsonDati punto(const kzero::TripPoint& p) {
    JsonDati j = {{"luogo", p.place.code}};
    if (p.time) j["orario"] = kzero::text_from_minutes(*p.time);
    return j;
}
JsonDati mezzo(const kzero::ShiftVersion& v) {
    switch (v.vehicle_mode) {
        case kzero::ShiftVehicleMode::Specific: return {{"modo", "preciso"}, {"codice", v.vehicle->code}};
        case kzero::ShiftVehicleMode::Usual: return {{"modo", "abituale"}};
        case kzero::ShiftVehicleMode::ToAssign: return {{"modo", "da_assegnare"}};
        case kzero::ShiftVehicleMode::None: break;
    }
    return {{"modo", "nessuno"}};
}
JsonDati versione_json(const kzero::ShiftVersion& v) {
    JsonDati j = contenuto_json(v);
    j["numero"] = v.number;
    if (v.born_from) j["nata_da"] = *v.born_from;
    for (const kzero::ShiftPeriod& p : v.when) {
        JsonDati q = JsonDati::object();
        if (p.from) q["dal"] = data(*p.from);
        if (p.to) q["al"] = data(*p.to);
        if (p.days) q["giorni"] = giorni_json(*p.days);
        j["quando"].push_back(q);
    }
    storia(j, v.mark, v.edits);
    return j;
}

}  // namespace

const char* nome_giorno(int g) {
    static const char* nomi[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
    return nomi[g];
}

JsonDati giorni_json(const kzero::Weekdays& w) {
    JsonDati a = JsonDati::array();
    for (int g = 0; g < 7; ++g)
        if (w.has(static_cast<kzero::Weekday>(g))) a.push_back(nome_giorno(g));
    return a;
}

JsonDati elemento_json(const kzero::ShiftItem& i) {
    JsonDati j = JsonDati::object();
    if (i.is_trip) {
        j["corsa"] = i.trip.trip.code;
        if (i.trip.from) j["da"] = punto(*i.trip.from);
        if (i.trip.to) j["a"] = punto(*i.trip.to);
        if (i.trip.escort) j["assistente"] = *i.trip.escort == kzero::EscortProvider::Company ? "azienda" : "committente";
        if (!i.trip.note.empty()) j["nota"] = i.trip.note;
        return j;
    }
    const kzero::ShiftActivity& a = i.activity;
    j["attivita"] = a.type.code;
    j["luogo"] = a.place.code;
    if (a.to_place) j["verso"] = a.to_place->code;
    j["dalle"] = kzero::text_from_minutes(a.start);
    j["alle"] = kzero::text_from_minutes(a.end);
    if (a.empty_km) j["km_vuoti"] = *a.empty_km;
    if (a.calendar) j["calendario"] = a.calendar->code;
    if (a.days) j["giorni"] = giorni_json(*a.days);
    if (!a.serves.empty()) j["serve_a"] = riferimenti(a.serves);
    if (!a.only_with.empty()) j["vale_con"] = riferimenti(a.only_with);
    if (!a.not_with.empty()) j["non_vale_con"] = riferimenti(a.not_with);
    if (!a.note.empty()) j["nota"] = a.note;
    return j;
}

JsonDati contenuto_json(const kzero::ShiftVersion& v) {
    JsonDati j = {{"calendario", v.calendar.code}, {"mezzo", mezzo(v)}, {"inizio", v.start_place.code}, {"fine", v.end_place.code}, {"elementi", JsonDati::array()}};
    for (const kzero::ShiftItem& i : v.items) j["elementi"].push_back(elemento_json(i));
    if (!v.competences.empty()) j["competenze_richieste"] = riferimenti(v.competences);
    if (!v.note.empty()) j["nota"] = v.note;
    return j;
}

JsonDati turno_json(const kzero::Shift& s) {
    JsonDati j = {{"codice", s.code}, {"azienda", s.company.code}, {"versioni", JsonDati::array()}};
    j["ruolo"] = s.role == kzero::ShiftRole::Driver ? "autista" : s.role == kzero::ShiftRole::Escort ? "assistente" : "secondo_autista";
    if (!s.name.empty()) j["nome"] = s.name;
    if (s.closing) {
        j["chiusura"] = {{"dal", data(s.closing->from)}};
        if (s.closing->mark) j["chiusura"]["scritta"] = segno_json(*s.closing->mark);
    }
    storia(j, s.mark, s.edits);
    for (const kzero::ShiftVersion& v : s.versions) j["versioni"].push_back(versione_json(v));
    return j;
}

JsonDati documento(const kzero::Package& p) {
    JsonDati d = {{"schema", "turni"}, {"schema_versione", kVersione}, {"turni", JsonDati::array()}};
    for (const kzero::Shift& s : p.shifts) d["turni"].push_back(turno_json(s));
    for (const kzero::RemovedShift& t : p.removed_shifts) {
        JsonDati x = segno_json(t.mark);
        x["elemento"] = t.code;
        if (!t.versions.empty()) x["versioni"] = t.versions;
        d["tolti"].push_back(x);
    }
    if (!p.seen_shifts.empty()) d["codici_visti"] = p.seen_shifts;
    return d;
}

}  // namespace kzero::api::turni
