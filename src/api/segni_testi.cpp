// K-Zero API - il segno sul turno (vedi segni_testi.hpp).
#include "segni_testi.hpp"

#include <map>

#include "pacchetto.hpp"

namespace kzero::api::segni {

namespace {

using kzero::Code;
using kzero::text_from_day;
using kzero::text_from_minutes;

// Per quanti giorni si segna un cambio.
int quanti_giorni(const kzero::ShiftDay& sd, const kzero::Index& idx) {
    const kzero::CompanySettings* az = idx.settings(sd.shift->company.code);
    return az ? az->sign_days.value_or(kGiorni) : kGiorni;
}
std::optional<kzero::TripSign> segno(const kzero::PlannedItem& i, const kzero::ShiftDay& sd, const kzero::TripSigns& segni, const kzero::Index& idx) {
    if (!i.trip) return std::nullopt;
    // I pezzi che lo stesso turno fa delle altre corse; se della corsa ne fa piu' d'uno, quello con lo stesso numero.
    const auto numero = [&](const kzero::ShiftItem& x) {
        std::size_t n = 0;
        for (const kzero::ShiftItem& y : sd.version->items) {
            if (&y == &x) break;
            n += y.is_trip && y.trip.trip.code == x.trip.trip.code;
        }
        return n;
    };
    std::map<Code, kzero::Part> pezzi;
    for (const kzero::ShiftItem& x : sd.version->items) {
        const kzero::Trip* t = x.is_trip && x.trip.trip.code != i.trip->code && numero(x) == numero(*i.item) ? idx.trip(x.trip.trip.code) : nullptr;
        if (!t) continue;
        if (const kzero::PartResolution r = kzero::resolve_part(x.trip, *t); r.problem == kzero::PartProblem::None) pezzi[t->code] = {r.from, r.to};
    }
    return segni.on(i.trip->code, sd.day, i.from, i.to, quanti_giorni(sd, idx), pezzi);
}
Json scrivi(const kzero::TripSign& s, const Luogo& luogo) {
    const auto luoghi = [&](const std::vector<Code>& v) {
        Json j = Json::array();
        for (const Code& c : v) j.push_back(luogo(c));
        return j;
    };
    Json orari = Json::array();
    for (const auto& t : s.change.times) orari.push_back({{"luogo", luogo(t.place)}, {"adesso", text_from_minutes(t.now)}, {"prima", text_from_minutes(t.before)}});
    return {{"tipo", s.deviated ? "deviata" : s.change.route() ? "percorso_nuovo" : "orario_nuovo"},
            {"dal", text_from_day(s.since)},
            {"al", s.until ? Json(text_from_day(*s.until)) : Json(nullptr)},
            {"motivo", s.deviated ? Json(s.reason) : Json(nullptr)},
            {"non_passa_da", luoghi(s.change.skipped)},
            {"passa_da", luoghi(s.change.added)},
            {"non_ferma_a", luoghi(s.change.no_longer_stops)},
            {"ferma_a", luoghi(s.change.now_stops)},
            {"altro_ordine", s.change.order},
            {"comincia_dalla_prima_fermata", s.change.first_time},
            {"orari", orari}};
}
std::string luogo_testo(const Json& l) {
    const std::string c = l.at("codice").get<std::string>();
    return l.at("nome").is_string() && l.at("nome") != c ? l.at("nome").get<std::string>() + " (" + c + ")" : c;
}

}  // namespace

Json della_corsa(const kzero::PlannedItem& i, const kzero::ShiftDay& sd, const kzero::TripSigns& segni, const kzero::Index& idx, const Luogo& luogo) {
    const auto s = segno(i, sd, segni, idx);
    return s ? scrivi(*s, luogo) : Json(nullptr);
}

std::string della_corsa_testo(const Json& c) {
    const std::string tipo = c.at("tipo").get<std::string>();
    const bool deviata = tipo == "deviata";
    std::string t = deviata ? (c.at("al").is_null() ? std::string("DEVIATA, fine non ancora decisa") : "DEVIATA fino al " + c.at("al").get<std::string>()) + " (" + c.at("motivo").get<std::string>() + ")"
                            : std::string(tipo == "percorso_nuovo" ? "PERCORSO NUOVO" : "ORARIO NUOVO") + " dal " + c.at("dal").get<std::string>();
    std::vector<std::string> v;
    const auto luoghi = [&](const char* campo, const char* come) {
        std::string x;
        for (const Json& l : c.at(campo)) x += (x.empty() ? "" : ", ") + luogo_testo(l);
        if (!x.empty()) v.push_back(come + x);
    };
    luoghi("non_passa_da", "non passa da ");
    luoghi("passa_da", "passa da ");
    luoghi("non_ferma_a", "passa senza fermarsi a ");
    luoghi("ferma_a", "adesso si ferma a ");
    if (c.at("altro_ordine").get<bool>()) v.push_back("le fermate sono in un altro ordine");
    const Json& orari = c.at("orari");
    if (!orari.empty()) {   // la partenza basta; se resta quella, la prima fermata che cambia
        const Json& o = orari[0];
        const bool partenza = c.at("comincia_dalla_prima_fermata").get<bool>();
        v.push_back((partenza ? (v.empty() && !deviata ? std::string() : std::string("parte alle ")) : luogo_testo(o.at("luogo")) + " ") + o.at("adesso").get<std::string>() + (deviata ? ", di solito " : ", prima ") +
                    o.at("prima").get<std::string>() + (partenza || orari.size() < 2 ? std::string() : orari.size() == 2 ? std::string(", e un'altra fermata") : ", e altre " + std::to_string(orari.size() - 1) + " fermate"));
    }
    for (std::size_t k = 0; k < v.size(); ++k) t += (k ? "; " : ": ") + v[k];
    return t;
}

Json del_turno(const kzero::ShiftDay& sd, const kzero::Planner& piano, const kzero::TripSigns& segni, const Luogo& luogo) {
    Json corse = Json::array();
    std::map<Code, Code> prima;
    for (const kzero::PlannedItem& i : sd.items)
        if (const auto s = segno(i, sd, segni, piano.index())) {
            if (!s->before_trip.empty()) prima[i.trip->code] = s->before_trip;
            // Una corsa che non si fa (con la conferma) lo dice accanto a lei, prima del segno: in cima al turno il segno da solo farebbe credere che si fa. L'ora del turno invece resta sua.
            if (i.cancelled && i.cancelled->state == kzero::CancelState::Confirmed) continue;
            Json c = scrivi(*s, luogo);
            c["corsa"] = i.trip->code;
            c["ora"] = text_from_minutes(i.trip->passages[i.from].leaves());
            corse.push_back(std::move(c));
        }
    // Le ore del turno con la corsa di prima; se la corsa e' corretta nel turno non c'e' piu', e le ore di prima sono scritte nella correzione. Dove le corse annullate l'hanno gia' spostato lo
    // dicono loro (K-048).
    const auto era = prima.empty() || sd.stays_home ? std::nullopt : piano.hours_with(sd, prima);
    const kzero::CorrectedHours corrette = sd.stays_home ? kzero::CorrectedHours() : segni.corrected_hours(sd, quanti_giorni(sd, piano.index()));
    const auto capo = [](kzero::Minutes adesso, kzero::Minutes solito, const std::optional<kzero::Minutes>& di_prima, const std::optional<kzero::CorrectedHours::End>& corretta) -> Json {
        if (adesso != solito) return nullptr;
        const auto ora = [](const std::optional<kzero::Minutes>& m) { return m ? Json(text_from_minutes(*m)) : Json(nullptr); };
        if (di_prima && *di_prima != solito) return {{"adesso", ora(adesso)}, {"di_solito", ora(di_prima)}, {"prima", nullptr}, {"dal", nullptr}};
        if (corretta) return {{"adesso", ora(adesso)}, {"di_solito", nullptr}, {"prima", ora(corretta->before)}, {"dal", text_from_day(corretta->since)}};
        return nullptr;
    };
    const auto lato = [&](kzero::Minutes kzero::Span::*quale) { return era ? std::optional<kzero::Minutes>((*era).*quale) : std::nullopt; };
    Json cambiato = {{"comincia", capo(sd.start, sd.usual_start, lato(&kzero::Span::start), corrette.start)}, {"finisce", capo(sd.end, sd.usual_end, lato(&kzero::Span::end), corrette.end)}};
    if (cambiato.at("comincia").is_null() && cambiato.at("finisce").is_null()) cambiato = nullptr;
    if (corse.empty() && cambiato.is_null()) return nullptr;
    return {{"turno_cambiato", cambiato}, {"corse", corse}};
}

std::vector<std::string> del_turno_testo(const Json& t) {
    std::vector<std::string> v;
    if (const Json& c = t.at("turno_cambiato"); !c.is_null()) {
        std::string aperta;   // l'inizio e la fine nella stessa riga, se il cambio e' lo stesso
        for (const auto& [campo, come] : {std::make_pair("comincia", "comincia alle "), std::make_pair("finisce", "finisce alle ")}) {
            const Json& o = c.at(campo);
            if (o.is_null()) continue;
            const std::string testa = "TURNO CAMBIATO" + (o.at("dal").is_null() ? std::string() : " dal " + o.at("dal").get<std::string>()) + ": ";
            const std::string x = come + o.at("adesso").get<std::string>() + (!o.at("di_solito").is_null() ? ", di solito alle " + o.at("di_solito").get<std::string>()
                                                                              : !o.at("prima").is_null()   ? ", prima alle " + o.at("prima").get<std::string>()
                                                                                                           : std::string());
            if (testa == aperta) v.back() += "; " + x;
            else v.push_back(testa + x);
            aperta = testa;
        }
    }
    for (const Json& c : t.at("corse")) v.push_back(della_corsa_testo(c) + ". Corsa delle " + c.at("ora").get<std::string>() + " (" + c.at("corsa").get<std::string>() + ")");
    return v;
}

}  // namespace kzero::api::segni
