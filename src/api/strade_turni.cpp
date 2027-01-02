// K-Zero API - le strade dei rifiuti quando i turni seguono le linee (vedi strade_turni.hpp).
#include "strade_turni.hpp"

#include <algorithm>
#include <map>

#include "giorni_corse.hpp"
#include "problemi_mostrati.hpp"
#include "ritorni.hpp"
#include "salti_mezzo.hpp"
#include "turni.hpp"
#include "turno_giorni.hpp"

namespace kzero::api::strade {

using kzero::Code;
using kzero::Day;

namespace {

std::string elenco_di(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : sep) + x;
    return t;
}
std::string valore(const kzero::Problem& p, const char* nome) {
    for (const kzero::Param& x : p.params)
        if (x.name == nome) return x.text;
    return std::string();
}
// Quell'elemento della corsa vale senza una fine.
bool aperta(const kzero::LineRegister& r, const Code& corsa) {
    const kzero::LineTrip* t = kzero::line_trip_of(r, corsa);
    if (!t) return false;
    for (const kzero::LineDeviation& d : t->deviations)
        if (d.trip == corsa) return !d.to;
    for (const kzero::LineTripVersion& v : t->versions)
        if (v.trip == corsa) return std::none_of(t->versions.begin(), t->versions.end(), [&](const kzero::LineTripVersion& y) { return y.valid.from > v.valid.to; });
    return false;
}

}  // namespace

bool senza_fine(const kzero::LineRegister& vecchio, const Code& prima, const kzero::LineRegister& nuovo, const Code& corsa) {
    return aperta(nuovo, corsa) && (prima.empty() || aperta(vecchio, prima));
}

std::string come_si_ripete(const seguono::Divise& righe, const std::set<Code>& turni, const std::set<int>& tolte) {
    std::set<Code> con_versione;
    for (const seguono::Riga& r : righe.turni)
        if (r.versione && turni.count(r.turno) && !tolte.count(r.numero)) con_versione.insert(r.turno);
    for (const seguono::RigaDellAttivita& r : righe.attivita)
        if (r.versione && turni.count(r.turno) && !tolte.count(r.pezzo.riga)) con_versione.insert(r.turno);
    std::string t;
    for (const int n : tolte) t += (t.empty() ? "" : " e ") + std::to_string(n);
    if (!t.empty()) t = (tolte.size() == 1 ? "senza la riga " : "senza le righe ") + t;
    if (!con_versione.empty())
        t += (t.empty() ? "" : ", e ") + ("con le righe del turno " + elenco_di({con_versione.begin(), con_versione.end()})) + " scritte una volta sola e senza \"versione N\" (le sue versioni avranno un numero nuovo)";
    return t.empty() ? "com'e'" : t;
}

std::string dei_turni(const std::vector<kzero::Problem>& tutti, const Lettura& nuova, const seguono::Esito& e, const Visibilita& vista, bool in_coda) {
    std::vector<kzero::Problem> errori;   // un errore riservato si conta soltanto: nemmeno la strada dice di quale turno e' (K-014)
    for (const std::size_t i : problemi_mostrati(tutti, tutti_i_controlli(), nuova, vista).mostrati) errori.push_back(tutti[i]);
    std::map<Code, std::set<Day>> assegnazioni, quando;   // quando: i giorni del problema, per turno
    std::set<Code> nominati;
    for (const kzero::Problem& p : errori) {
        for (const char* chi : {"turno", "altro"})
            if (const Code c = valore(p, chi); !c.empty()) {
                nominati.insert(c);
                // Due turni a cavallo della notte (variante 1): "altro" e' del giorno prima.
                const int indietro = p.variant == 1 && std::string(chi) == "altro" && (p.check == kzero::Check::VehicleOverlap || p.check == kzero::Check::PersonOverlap) ? 1 : 0;
                for (const kzero::Param& x : p.params) {
                    if (x.kind == kzero::Param::Kind::Days)
                        for (Day d : x.days) quando[c].insert(d - indietro);
                    if (x.kind == kzero::Param::Kind::Date) quando[c].insert(static_cast<Day>(x.number));
                }
            }
        for (const kzero::Param& x : p.params)
            if (x.kind == kzero::Param::Kind::Date && !valore(p, "turno").empty()) assegnazioni[valore(p, "turno")].insert(static_cast<Day>(x.number));
    }
    std::vector<std::string> v;
    for (const auto& [turno, giorni] : assegnazioni) {
        std::set<Day> sue;
        for (const kzero::DayAssignment& a : nuova.pacchetto.day_assignments)
            if (a.shift.code == turno && giorni.count(a.date)) sue.insert(a.date);
        if (!sue.empty())
            v.push_back("il turno " + turno + " ha " + (sue.size() == 1 ? "un'assegnazione" : "delle assegnazioni") + " del singolo giorno, " + ritorni::giorni_testo(sue) +
                        ": prima cambiarl" + (sue.size() == 1 ? "a o toglierla" : "e o toglierle") + " (assegnazioni.json: kzero esporta, la modifica, kzero richiudi), poi ripetere questo comando");
    }
    // Un turno che non la fa e che in quei giorni ha ancora delle attivita': sono loro a dare noia, e togliendole la corsa la fa l'altro.
    for (const Code& turno : nominati) {
        std::vector<std::string> righe;
        for (const seguono::Voce& x : e.voci)
            if (x.non_la_fa && x.turno == turno)
                for (const seguono::Togliere& y : x.da_togliere)
                    if (std::any_of(y.giorni.begin(), y.giorni.end(), [&](Day d) { return quando[turno].count(d) > 0; }))
                        if (const std::string r = "\"turno " + turno + (x.una_sola ? "" : " versione " + std::to_string(x.versione)) + ": " + y.riga + "\"" + (y.al_posto_di ? " (al posto della riga " + std::to_string(y.al_posto_di) + ")" : "");
                            std::find(righe.begin(), righe.end(), r) == righe.end())
                            righe.push_back(r);
        if (!righe.empty())
            v.push_back("se il turno " + turno + " in quei giorni non fa nemmeno " + (righe.size() == 1 ? "l'attivita' che gli resta" : "le attivita' che gli restano") + ", lo stesso comando con in piu' " +
                        (righe.size() == 1 ? "la riga " : "le righe ") + elenco_di(righe, " e "));
    }
    std::set<Code> dette;
    for (const seguono::Voce& x : e.voci)
        if (x.aggiunta && !x.non_la_fa && (nominati.empty() || nominati.count(x.turno)) && dette.insert(x.turno).second)
            v.push_back("se il turno " + x.turno + " non puo' farla, lo stesso comando con in piu' la riga \"turno " + x.turno + ": non la fa\": la linea si scrive, e la corsa si da' poi a un altro turno");
    if (in_coda) return v.empty() ? "" : "; oppure " + elenco_di(v, "; oppure ");
    return v.empty() ? "" : " Come fare: " + elenco_di(v, "; oppure ") + ".";
}

// La riga da completare per ogni salto: il viaggio dal posto dov'e' il mezzo a quello dove dovrebbe essere.
std::string righe_del_viaggio(const std::vector<kzero::Problem>& salti) {
    std::vector<std::string> v;
    for (const kzero::Problem& p : salti)
        if (const std::string r = "\"turno " + valore(p, "turno") + ": aggiungi attivita: TIPO / " + valore(p, "da") + " / verso " + valore(p, "a") + " / HH:MM-HH:MM / km vuoti KM\""; std::find(v.begin(), v.end(), r) == v.end())
            v.push_back(r);
    return elenco_di(v, "; ");
}

std::string dei_capi(const std::vector<kzero::Problem>& salti, const Lettura& vecchia, const kzero::LineRegister& nuovo, const seguono::Esito& e) {
    std::map<Code, std::map<Day, std::set<std::string>>> per_turno;
    for (const kzero::Problem& p : salti) {
        const bool fine = p.variant == static_cast<int>(kzero::VehicleJump::Kind::End),
                   inizio = p.variant == static_cast<int>(kzero::VehicleJump::Kind::Inside) && valore(p, "dopo") == kzero::kAtShiftStart;
        if (!fine && !inizio) continue;
        const std::string riga = fine ? "fine: " + valore(p, "da") : "inizio: " + valore(p, "a");
        for (const kzero::Param& x : p.params)
            if (x.kind == kzero::Param::Kind::Days)
                for (Day d : x.days) per_turno[valore(p, "turno")][d].insert(riga);
    }
    if (per_turno.empty()) return "";
    const kzero::Planner piano(vecchia.pacchetto);
    std::vector<std::string> comandi;
    for (const auto& [turno, giorni] : per_turno) {
        bool aperto = false;
        for (const seguono::Voce& x : e.voci) aperto = aperto || (x.turno == turno && !x.non_la_fa && senza_fine(vecchia.pacchetto.line_register, x.al_posto_di, nuovo, x.corsa));
        turno_giorni::RighePerGiorno righe;
        for (const auto& [d, r] : giorni) righe[d] = {r.begin(), r.end()};
        if (const std::string c = turno_giorni::cambia(piano, turno, righe, false, aperto); !c.empty()) comandi.push_back(c);
    }
    return elenco_di(comandi, "; e ");
}

}  // namespace kzero::api::strade
