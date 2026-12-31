// K-Zero API - come si dicono le corse annullate (vedi annullate_testi.hpp).
#include "annullate_testi.hpp"

#include <algorithm>

#include "salti_mezzo.hpp"

namespace kzero::api::annullate {

namespace {
using kzero::CancelState;
std::string data(kzero::Day d) { return kzero::text_from_day(d); }
std::string testo_di(const Json& j, const char* k) { return j.at(k).get<std::string>(); }
const char* chi(kzero::LineStopBy b) { return b == kzero::LineStopBy::Company ? "azienda" : b == kzero::LineStopBy::External ? "causa_esterna" : "committente"; }

// Perche' a un capo del turno vale l'orario solito, dove la scelta era "dopo".
std::string perche_solito(const kzero::LaterEnd& e, bool personali) {
    using W = kzero::WhyUsual;
    switch (e.why) {
        case W::Reserve: return "c'e' una riserva o una reperibilita', che ha il suo orario e non si sposta";
        case W::Place: return "il luogo non torna: quello che c'e' prima finisce a " + e.from + ", quello che resta comincia a " + e.to;
        case W::OtherShift: return "chi lo fa a quell'ora e' nel turno " + e.other;
        case W::VehicleBusy: return "a quell'ora il mezzo e' nel turno " + e.other;
        case W::Absent: return personali ? "chi lo fa a quell'ora e' assente" : "chi lo fa a quell'ora non c'e'";
        case W::Unavailable: return personali ? "chi lo fa a quell'ora non e' disponibile" : "chi lo fa a quell'ora non c'e'";
        case W::Stopped: return "a quell'ora il mezzo e' in fermo";
        case W::NotVerified: return "le assenze e gli orari di chi lo fa sono dati personali che l'utente non puo' aprire, quindi non si sa se alla nuova ora c'e'";
        case W::NoTrips:
        case W::None: break;
    }
    return "";
}
}  // namespace

std::string ora(kzero::Minutes m) { return kzero::text_from_minutes(m); }

const char* stato(CancelState s) {
    switch (s) {
        case CancelState::Confirmed: return "non_si_fa";
        case CancelState::Unconfirmed: return "senza_conferma";
        case CancelState::ByHand: return "fermata_a_mano";
        case CancelState::ToReorganize: break;
    }
    return "da_riorganizzare";
}
const char* titolo(CancelState s) { return s == CancelState::Confirmed ? "NON SI FA" : s == CancelState::ToReorganize ? "DA RIORGANIZZARE" : "SENZA CONFERMA"; }

Json corsa_json(const kzero::Cancellation& c, const kzero::Trip& t, kzero::Minutes start, kzero::Minutes end, kzero::Day d) {
    Json j = Json::object();
    j["stato"] = stato(c.state);
    j["corsa"] = t.code;
    j["nome"] = t.name.empty() ? Json(nullptr) : Json(t.name);
    j["corsa_di_linea"] = c.line ? Json(c.line->code) : Json(nullptr);
    j["dalle"] = ora(start);
    j["alle"] = ora(end);
    const kzero::LineInterruption* i = c.interruption;
    j["interruzione_dal"] = i ? Json(data(i->from)) : Json(nullptr);
    j["motivo"] = i ? Json(i->reason) : Json(nullptr);
    j["decisa_da"] = i ? Json(chi(i->by)) : Json(nullptr);
    j["conferma"] = i && i->confirmation ? Json{{"da", i->confirmation->from}, {"data", data(i->confirmation->date)}, {"ora", ora(i->confirmation->time)}} : Json(nullptr);
    const std::string corsa = c.line ? c.line->code : t.code;
    std::string comando;
    if (c.state == CancelState::Unconfirmed)
        comando = "kzero correggi-interruzione --corse " + corsa + " --dal " + data(i->from) + ", con le righe \"confermata da: ...\" e \"confermata il: AAAA-MM-GG HH:MM\"";
    if (c.state == CancelState::ByHand)
        comando = "kzero interrompi-corse --corse " + corsa + " --dal " + data(d) + " --al " + data(d) + " --decisa-da committente, con le righe \"motivo: ...\", \"confermata da: ...\" e \"confermata il: "
                  "AAAA-MM-GG HH:MM\"";
    if (c.state == CancelState::ToReorganize) comando = "kzero togli-interruzione --corse " + corsa + " --dal " + (i ? data(i->from) : data(d));
    j["comando"] = comando.empty() ? Json(nullptr) : Json(comando);
    return j;
}

std::string corsa_testo(const Json& c) {
    const std::string s = testo_di(c, "stato");
    const std::string quale = "corsa delle " + testo_di(c, "dalle") + " (" + testo_di(c, "corsa") + (c.at("nome").is_null() ? "" : ", " + testo_di(c, "nome")) + ")";
    const std::string motivo = c.at("motivo").is_null() ? "" : testo_di(c, "motivo");
    if (s == "non_si_fa") {
        const Json& k = c.at("conferma");
        return "NON SI FA: " + quale + ". Motivo: " + motivo + ". Confermata da: " + testo_di(k, "da") + ", il " + testo_di(k, "data") + " alle " + testo_di(k, "ora") + ".";
    }
    if (s == "da_riorganizzare")
        return "DA RIORGANIZZARE: la " + quale + " si deve fare, nessuno la fa. Come fare: " + testo_di(c, "comando") + " (dice chi la tiene ferma e i passi).";
    return "SENZA CONFERMA: la " + quale + " risulta annullata (" + (s == "fermata_a_mano" ? std::string("nel calendario scritto a mano") : "nel registro, motivo: " + motivo) +
           "), ma non e' scritto chi l'ha confermata. Presentarsi comunque. Se e' confermata: " + testo_di(c, "comando") + ".";
}

Json turno_json(const kzero::ShiftDay& sd, bool personali) {
    if (!sd.has_cancelled) return nullptr;
    Json j = Json::object();
    Json corse = Json::array(), saltate = Json::array();
    const kzero::PlannedItem* prima = nullptr;   // la prima corsa annullata con la conferma
    for (const kzero::PlannedItem& i : sd.items) {
        if (i.cancelled && i.trip) {
            Json c = corsa_json(*i.cancelled, *i.trip, i.usual_start, i.usual_end, sd.day);
            c["come_si_vede"] = i.choices.view == kzero::CancelledView::Removed ? "tolta" : "resta";
            corse.push_back(std::move(c));
            if (!prima) prima = &i;
        }
        if (i.skipped) saltate.push_back(kzero::item_words(*i.item, i.usual_start));
    }
    j["corse"] = corse;
    j["attivita_saltate"] = saltate;
    j["orario_solito"] = {{"dalle", ora(sd.usual_start)}, {"alle", ora(sd.usual_end)}};
    const auto capo = [&](const kzero::LaterEnd& e, kzero::Minutes adesso) -> Json {
        if (!e.asked) return nullptr;
        return {{"spostato", e.moved()}, {"ora", ora(adesso)}, {"perche_solito", e.moved() ? Json(nullptr) : Json(perche_solito(e, personali))}};
    };
    j["inizio"] = capo(sd.later_start, sd.start);
    j["fine"] = capo(sd.later_end, sd.end);
    Json senza = nullptr;
    if (sd.no_trips) {
        senza = Json{{"scelta", sd.stays_home ? "non_viene" : "viene"}, {"perche_viene", nullptr}, {"per_farlo_venire", nullptr}};
        if (sd.why_comes == kzero::WhyComes::Reserve) senza["perche_viene"] = "nel turno resta una riserva o una reperibilita'";
        if (sd.why_comes == kzero::WhyComes::Different) senza["perche_viene"] = "le interruzioni delle sue corse dicono cose diverse";
        if (sd.stays_home && prima && prima->cancelled->line && prima->cancelled->interruption)
            senza["per_farlo_venire"] = "kzero correggi-interruzione --corse " + prima->cancelled->line->code + " --dal " + data(prima->cancelled->interruption->from) + ", con la riga \"senza corse: viene\"";
    }
    j["senza_corse"] = senza;
    return j;
}

bool viene_a_disposizione(const Json& t) {
    const Json& senza = t.at("senza_corse");
    return !senza.is_null() && senza.at("scelta") == "viene" && senza.at("perche_viene").is_null() &&
           std::all_of(t.at("corse").begin(), t.at("corse").end(), [](const Json& c) { return c.at("stato") == "non_si_fa"; });
}

const char* chi_lo_fa(kzero::ShiftRole r) { return r == kzero::ShiftRole::Escort ? "chi fa il turno" : "l'autista"; }

std::vector<std::string> turno_testo(const Json& t, const std::string& chi) {
    std::vector<std::string> v;
    if (t.is_null()) return v;
    const Json& senza = t.at("senza_corse");
    std::string saltate;
    for (const Json& x : t.at("attivita_saltate")) saltate += (saltate.empty() ? "" : ", ") + x.get<std::string>();
    if (!senza.is_null() && senza.at("scelta") == "non_viene") v.push_back("NESSUNA CORSA: non serve presentarsi. Se la corsa torna, " + chi + " non c'e'.");
    for (const Json& c : t.at("corse"))
        if (c.at("stato") != "non_si_fa" || c.at("come_si_vede") == "tolta" || (!senza.is_null() && senza.at("scelta") == "non_viene")) v.push_back(corsa_testo(c));
    if (!senza.is_null() && senza.at("scelta") == "non_viene" && !saltate.empty())
        v.push_back("Quel giorno non si fanno: " + saltate + "." + (senza.at("per_farlo_venire").is_null() ? "" : " Per farlo venire lo stesso: " + testo_di(senza, "per_farlo_venire") + "."));
    if (!senza.is_null() && !senza.at("perche_viene").is_null()) v.push_back("Nessuna corsa, ma chi fa il turno viene lo stesso, all'ora solita: " + testo_di(senza, "perche_viene") + ".");
    if (!senza.is_null() && viene_a_disposizione(t)) v.push_back("Nessuna corsa: chi fa il turno viene lo stesso, all'ora solita, a disposizione.");
    const Json &a = t.at("inizio"), &b = t.at("fine"), &solito = t.at("orario_solito");
    if (!a.is_null() && a.at("spostato") == true)
        v.push_back("ORARIO SPOSTATO: comincia alle " + testo_di(a, "ora") + " invece delle " + testo_di(solito, "dalle") + ". Se la corsa torna, " + chi + " non c'e'.");
    if (!b.is_null() && b.at("spostato") == true)
        v.push_back("ORARIO SPOSTATO: finisce alle " + testo_di(b, "ora") + " invece delle " + testo_di(solito, "alle") + ". Se la corsa torna, " + chi + " non c'e'.");
    if ((!senza.is_null() ? senza.at("scelta") != "non_viene" : true) && !saltate.empty()) v.push_back("Pausa che quel giorno si salta: " + saltate + ".");
    if (!a.is_null() && a.at("spostato") == false) v.push_back("Comincia all'ora solita, non piu' tardi: " + testo_di(a, "perche_solito") + ".");
    if (!b.is_null() && b.at("spostato") == false) v.push_back("Finisce all'ora solita, non prima: " + testo_di(b, "perche_solito") + ".");
    return v;
}

}  // namespace kzero::api::annullate
