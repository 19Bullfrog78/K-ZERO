// K-Zero API - i preavvisi (vedi preavvisi_testi.hpp).
#include "preavvisi_testi.hpp"

#include <algorithm>

#include "errori.hpp"
#include "linee_scrittura.hpp"
#include "righe_campi.hpp"

namespace kzero::api::preavvisi {

namespace {
std::string data(kzero::Day d) { return kzero::text_from_day(d); }
void codici(JsonDati& j, const char* campo, const std::vector<kzero::Ref>& v) {
    if (v.empty()) return;
    j[campo] = JsonDati::array();
    for (const kzero::Ref& r : v) j[campo].push_back(r.code);
}
}  // namespace

Valori leggi(const std::vector<std::string>& righe, bool con_date) {
    Valori v;
    int n = 0;
    std::set<std::string> visti;
    for (const std::string& r : righe) {
        ++n;
        const auto male = [&](const std::string& perche) {
            throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(n) + ": " + perche + ". Niente e' cambiato.");
        };
        const std::size_t due = r.find(':');
        const std::string campo = kzero::righe::minuscolo(kzero::righe::pulito(r.substr(0, due)));
        const std::string valore = due == std::string::npos ? std::string() : kzero::righe::pulito(r.substr(due + 1));
        const bool data_ = campo == "dal" || campo == "al";
        if (due == std::string::npos || (campo != "motivo" && !(data_ && con_date)))
            male("\"" + campo + "\" non e' tra i valori che questo comando legge (" + (con_date ? "dal, al, motivo" : "motivo") + ")");
        if (!visti.insert(campo).second) male("\"" + campo + "\" e' scritto due volte");
        if (data_) {
            const std::optional<kzero::Day> d = kzero::day_from_text(valore);
            if (!d) male("\"" + campo + "\" e' una data AAAA-MM-GG (es. 2027-02-03)");
            (campo == "dal" ? v.dal : v.al) = d;
        } else {
            if (valore.empty() || valore.size() > 300) male("\"motivo\" e' un testo da 1 a 300 byte (es. neve), senza nomi di persone e senza motivi di salute");
            v.motivo = valore;
        }
    }
    return v;
}

JsonDati documento(const kzero::NoticeRegister& r) {
    JsonDati d = {{"schema", "preavvisi"}, {"schema_versione", 1}, {"ultimo_numero", r.last}, {"preavvisi", JsonDati::array()}};
    for (const kzero::TripNotice& n : r.notices) {
        JsonDati j = {{"numero", n.number}};
        codici(j, "corse", n.trips);
        codici(j, "linee", n.lines);
        if (n.lot) j["lotto"] = n.lot->code;
        if (n.company) j["azienda"] = n.company->code;
        j["dal"] = data(n.valid.from);
        j["al"] = data(n.valid.to);
        j["motivo"] = n.reason;
        j["scritta"] = linee::segno(n.mark);
        linee::con_correzioni(j, n.edits);
        d["preavvisi"].push_back(std::move(j));
    }
    for (const kzero::RemovedNotice& x : r.removed) {
        JsonDati j = linee::segno(x.mark);
        j["numero"] = x.number;
        d["tolti"].push_back(std::move(j));
    }
    return d;
}

Json della_corsa(const std::vector<const kzero::TripNotice*>& v) {
    Json j = Json::array();
    for (const kzero::TripNotice* n : v) j.push_back({{"numero", n->number}, {"motivo", n->reason}});
    return j;
}
std::string della_corsa_testo(const Json& v) {
    std::string t;
    for (const Json& x : v) t += (t.empty() ? "" : "; ") + x.at("motivo").get<std::string>();
    return t.empty() ? "" : "POTREBBE NON FARSI (" + t + "): presentarsi comunque";
}

Json del_turno(const kzero::ShiftDay& sd, const kzero::TripNotices& n) {
    Json j = Json::array();
    if (n.none()) return j;
    for (const kzero::PlannedItem& i : sd.items)
        if (i.trip && i.real())
            for (const kzero::TripNotice* p : n.on(i.trip->code, sd.day))
                j.push_back({{"corsa", i.trip->code}, {"dalle", kzero::text_from_minutes(i.start)}, {"numero", p->number}, {"motivo", p->reason}});
    return j;
}
std::vector<std::string> del_turno_testo(const Json& v) {
    std::vector<std::string> out;
    for (std::size_t k = 0; k < v.size();) {   // piu' preavvisi della stessa corsa in una riga: si vedono tutti i motivi
        const std::string corsa = v[k].at("corsa").get<std::string>(), ora = v[k].at("dalle").get<std::string>();
        std::string motivi;
        for (; k < v.size() && v[k].at("corsa") == corsa && v[k].at("dalle") == ora; ++k) motivi += (motivi.empty() ? "" : "; ") + v[k].at("motivo").get<std::string>();
        out.push_back("POTREBBE NON FARSI: corsa delle " + ora + " (" + corsa + "). Motivo: " + motivi + ". Presentarsi comunque.");
    }
    return out;
}

std::string chi_nomina(const kzero::Package& p, const std::set<kzero::Code>& codici) {
    std::set<int> numeri;
    std::set<kzero::Code> nominati;
    for (const kzero::TripNotice& n : p.notices.notices) {
        const auto guarda = [&](const kzero::Ref& r) {
            if (!codici.count(r.code)) return;
            numeri.insert(n.number);
            nominati.insert(r.code);
        };
        for (const kzero::Ref& r : n.trips) guarda(r);
        for (const kzero::Ref& r : n.lines) guarda(r);
        if (n.lot) guarda(*n.lot);
    }
    if (numeri.empty()) return "";
    std::string chi, t, c;
    for (const kzero::Code& x : nominati) chi += (chi.empty() ? "" : ", ") + x;
    for (int n : numeri) {
        t += (t.empty() ? "" : ", ") + std::to_string(n);
        c += (c.empty() ? "" : ";") + std::to_string(n);
    }
    return chi + (nominati.size() == 1 ? " e' " : " sono ") + (numeri.size() == 1 ? "nel preavviso " : "nei preavvisi ") + t + " (corse che potrebbero non farsi): prima kzero togli-preavviso --numeri \"" + c + "\"";
}

}  // namespace kzero::api::preavvisi
