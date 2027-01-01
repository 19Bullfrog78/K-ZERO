// K-Zero API - cosa ristampare e chi avvisare (vedi ristampa.hpp).
#include "ristampa.hpp"

#include <algorithm>
#include <functional>
#include <map>
#include <tuple>

#include "annullate_testi.hpp"
#include "giorni.hpp"
#include "giorni_corse.hpp"
#include "linee.hpp"
#include "preavvisi.hpp"
#include "turni.hpp"
#include "turni_scrittura.hpp"

namespace kzero::api::ristampa {

namespace {

using kzero::Code;
using kzero::Day;
using kzero::PlannedItem;
using kzero::ShiftDay;

constexpr std::size_t kPeriodi = 5, kTurni = 30;   // oltre, il testo dice quanti ne mancano; il JSON ha tutto

std::string data(Day d) { return kzero::text_from_day(d); }

// Gli elementi di un file che sono diversi, o non ci sono in uno dei due (per codice; per un preavviso, il numero).
std::set<Code> diversi(const JsonDati& a, const JsonDati& b, const char* elenco, const char* chiave = "codice") {
    std::set<Code> out;
    if (a == b) return out;
    const auto per_codice = [&](const JsonDati& d) {
        std::map<Code, const JsonDati*> m;
        if (d.is_object() && d.contains(elenco))
            for (const JsonDati& c : d.at(elenco)) m[c.at(chiave).is_string() ? c.at(chiave).get<std::string>() : c.at(chiave).dump()] = &c;
        return m;
    };
    const auto p = per_codice(a), q = per_codice(b);
    for (const auto& [c, j] : p)
        if (const auto i = q.find(c); i == q.end() || !(*j == *i->second)) out.insert(c);
    for (const auto& [c, j] : q)
        if (!p.count(c)) out.insert(c);
    return out;
}

std::string in_fila(const std::set<Code>& v) {
    std::string t;
    for (const Code& c : v) t += (t.empty() ? "" : ", ") + c;
    return t;
}

const JsonDati& documento(const Lettura& l, const char* file) {
    static const JsonDati niente;
    const auto i = l.documenti.find(file);
    return i == l.documenti.end() ? niente : i->second;
}

// Quello che kzero giornata mostra del turno quel giorno, tranne chi lo fa, il calendario e quante giornate ha: due giorni uguali hanno lo stesso foglio.
class Fogli {
public:
    Fogli(const Lettura& l, const std::set<Code>& corse) : l_(l), piano_(l.pacchetto), preavvisi_(l.pacchetto, piano_.index()), corse_(corse) {}
    const kzero::Planner& piano() const { return piano_; }

    // I turni che possono essere cambiati: loro, o una corsa che hanno (il contenuto, i giorni, un'interruzione, un preavviso). Tutti gli altri restano uguali, tranne chi dipende da
    // uno di questi lo stesso giorno, o quello prima o dopo (l'assistente a bordo, l'orario "dopo").
    std::set<Code> possono_cambiare(const std::set<Code>& turni, const std::set<Code>& linee, const std::set<Code>& calendari, const std::set<Code>& preavvisi) const {
        std::set<Code> corse = corse_;
        for (const kzero::LineTrip& t : l_.pacchetto.line_register.trips) {
            if (!linee.count(t.code)) continue;
            for (const kzero::LineTripVersion& v : t.versions) corse.insert(v.trip);
            for (const kzero::LineDeviation& d : t.deviations) corse.insert(d.trip);
        }
        for (const kzero::Trip& t : l_.pacchetto.trips)
            if (calendari.count(t.calendar.code)) corse.insert(t.code);
        for (const kzero::TripNotice& n : l_.pacchetto.notices.notices)
            if (preavvisi.count(std::to_string(n.number)))
                for (const kzero::Trip* t : preavvisi_.trips_of(n)) corse.insert(t->code);
        std::set<Code> out = turni;
        for (const kzero::Shift& s : l_.pacchetto.shifts)
            if (std::any_of(corse.begin(), corse.end(), [&](const Code& c) { return kzero::shift_uses_trip(s, c); })) out.insert(s.code);
        return out;
    }
    void guarda(const std::set<Code>& turni) {
        for (const kzero::Shift& s : l_.pacchetto.shifts)
            if (turni.count(s.code)) guardati_.push_back(&s);
        // Con loro gli assistenti e i secondi autisti delle stesse corse (il loro foglio dice il mezzo dell'autista), e gli autisti di tutte le corse di questi.
        std::map<Code, std::vector<const kzero::Shift*>> chi_la_fa;
        const auto corse_di = [](const kzero::Shift& s, const std::function<void(const Code&)>& f) {
            for (const kzero::ShiftVersion& v : s.versions)
                for (const kzero::ShiftItem& i : v.items)
                    if (i.is_trip) f(i.trip.trip.code);
        };
        for (const kzero::Shift& s : l_.pacchetto.shifts) corse_di(s, [&](const Code& c) { chi_la_fa[c].push_back(&s); });
        insieme_.insert(guardati_.begin(), guardati_.end());
        for (const bool autisti : {false, true}) {
            const std::set<const kzero::Shift*> gia = insieme_;
            for (const kzero::Shift* s : gia)
                if ((s->role == kzero::ShiftRole::Driver) != autisti)
                    corse_di(*s, [&](const Code& c) {
                        for (const kzero::Shift* x : chi_la_fa[c])
                            if ((x->role == kzero::ShiftRole::Driver) == autisti) insieme_.insert(x);
                    });
        }
        for (const auto& [c, giorni] : piano_.cancelled().all())
            for (const auto& [d, x] : giorni) annullate_.insert(d);
    }
    // I turni di quel giorno che possono essere cambiati; con delle corse annullate vicine tutti, perche' l'orario "dopo" guarda anche gli altri.
    std::vector<ShiftDay> giorno(Day d, bool tutti) const { return piano_.day(d, tutti ? nullptr : &insieme_); }
    bool annullate_vicine(Day d) const {
        const auto i = annullate_.lower_bound(d - 1);
        return i != annullate_.end() && *i <= d + 1;
    }
    // Quello che fanno quel giorno quei turni, senza chi li fa: se nei due pacchetti e' uguale, quel giorno nessun foglio cambia. Qui contano anche le scelte: l'orario "dopo" si calcola solo
    // guardando il giorno intero.
    std::string in_breve(Day d, const char* quale) {
        std::string t;
        for (const kzero::Shift* s : guardati_) {
            ShiftDay sd;
            if (!piano_.what_it_does(*s, d, sd)) continue;
            t += s->code + "=" + di(sd, quale);
            for (const PlannedItem& i : sd.items)
                if (i.cancelled) t += "|" + std::to_string(static_cast<int>(i.choices.view)) + std::to_string(static_cast<int>(i.choices.hours)) + std::to_string(static_cast<int>(i.choices.no_trips));
            t += "\n";
        }
        return t;
    }

    // Conta quello che si legge sul foglio, non la scelta scritta: una scelta diversa che non cambia niente non fa ristampare (M3). Quindi le righe in testa come le scrive kzero giornata, e di
    // ogni elemento quello che si vede.
    std::string di(const ShiftDay& sd, const char* quale) {
        std::string t = versione(*sd.version, *sd.shift);
        const auto n = [&](long long x) { t += "|" + std::to_string(x); };
        n(sd.start);
        n(sd.end);
        t += "|" + (sd.vehicle ? sd.vehicle->code : sd.aboard ? sd.aboard->code : Code());
        if (sd.has_cancelled)
            for (const std::string& r : annullate::turno_testo(annullate::turno_json(sd, true), annullate::chi_lo_fa(sd.shift->role))) t += "|" + r;
        if (sd.stays_home) return t;   // "non serve presentarsi": le corse sono in testa, gli elementi non si scrivono
        for (const PlannedItem& i : sd.items) {
            if (i.cancelled && i.choices.view == kzero::CancelledView::Removed) continue;   // non e' nell'elenco: lo dice la riga in testa
            t += ";" + elemento(*i.item);
            n(i.start);
            n(i.end);
            n(i.skipped);
            if (i.trip && corse_.count(i.trip->code)) t += quale;   // la corsa e' un'altra: nei due pacchetti il foglio e' diverso
            if (i.cancelled) {
                t += std::string("|") + annullate::stato(i.cancelled->state);
                if (const kzero::LineInterruption* x = i.cancelled->interruption; x && i.trip)
                    t += "|" + x->reason + "|" + (x->confirmation ? x->confirmation->from + data(x->confirmation->date) + kzero::text_from_minutes(x->confirmation->time) : std::string());
            } else if (i.trip && !preavvisi_.none()) {
                for (const kzero::TripNotice* p : preavvisi_.on(i.trip->code, sd.day)) t += "|preavviso " + std::to_string(p->number) + " " + p->reason;
            }
        }
        return t;
    }

private:
    const std::string& versione(const kzero::ShiftVersion& v, const kzero::Shift& s) {
        auto [i, nuovo] = versioni_.emplace(&v, "");
        if (nuovo) {
            JsonDati j = kzero::api::turni::contenuto_json(v);
            for (const char* c : {"calendario", "elementi"}) j.erase(c);
            i->second = j.dump() + "|" + s.name + "|" + std::to_string(static_cast<int>(s.role));
        }
        return i->second;
    }
    const std::string& elemento(const kzero::ShiftItem& x) {
        auto [i, nuovo] = elementi_.emplace(&x, "");
        if (nuovo) {
            JsonDati j = kzero::api::turni::elemento_json(x);
            for (const char* c : {"calendario", "giorni", "serve_a", "vale_con", "non_vale_con"}) j.erase(c);
            i->second = j.dump();
        }
        return i->second;
    }

    const Lettura& l_;
    kzero::Planner piano_;
    kzero::TripNotices preavvisi_;
    const std::set<Code>& corse_;
    std::vector<const kzero::Shift*> guardati_;
    std::set<const kzero::Shift*> insieme_;
    std::set<Day> annullate_;   // i giorni con almeno una corsa annullata
    std::map<const kzero::ShiftVersion*, std::string> versioni_;
    std::map<const kzero::ShiftItem*, std::string> elementi_;
};

std::string foglio_dice(const ShiftDay& prima, const Code& corsa) {
    const std::string chi = annullate::chi_lo_fa(prima.shift->role), dice = chi + " ha un foglio che dice ";
    const auto ora = [](kzero::Minutes m) { return kzero::text_from_minutes(m); };
    if (prima.stays_home) return dice + "di non presentarsi";
    if (prima.later_start.moved()) return dice + "di cominciare alle " + ora(prima.start) + " invece delle " + ora(prima.usual_start);
    if (prima.later_end.moved()) return dice + "di finire alle " + ora(prima.end) + " invece delle " + ora(prima.usual_end);
    for (const PlannedItem& i : prima.items) {
        if (!i.trip || i.trip->code != corsa || !i.cancelled) continue;
        if (i.cancelled->state == kzero::CancelState::Confirmed) return dice + "NON SI FA";
        if (i.cancelled->state == kzero::CancelState::ToReorganize) return chi + " puo' avere un foglio che dice NON SI FA, quello di quando era annullata";
    }
    return chi + " ha un foglio che la dice annullata, senza conferma";
}

}  // namespace

Esito cosa_cambia(const Lettura& prima, const Lettura& dopo, Day oggi) {
    Esito e;
    const kzero::DateRange a = prima.pacchetto.manifest.period, b = dopo.pacchetto.manifest.period;
    if (prima.pacchetto.shifts.empty() && dopo.pacchetto.shifts.empty() && prima.pacchetto.line_register.trips.empty()) return e;
    const std::set<Code> corse = diversi(documento(prima, "corse.json"), documento(dopo, "corse.json"), "corse");
    Fogli p(prima, corse), q(dopo, corse);
    bool cambiano_le_linee = false;
    {
        // I turni come li scriverebbe un comando: un file alla versione 1 passa alla 2 senza che i turni cambino.
        const std::set<Code> turni = diversi(kzero::api::turni::documento(prima.pacchetto), kzero::api::turni::documento(dopo.pacchetto), "turni"),
                             linee = diversi(documento(prima, "linee.json"), documento(dopo, "linee.json"), "corse"),
                             calendari = diversi(documento(prima, "calendari.json"), documento(dopo, "calendari.json"), "calendari"),
                             preavvisi = diversi(documento(prima, "preavvisi.json"), documento(dopo, "preavvisi.json"), "preavvisi", "numero");
        cambiano_le_linee = !linee.empty();
        std::set<Code> tutti;   // gli stessi turni nei due pacchetti
        for (const Fogli* f : {&p, &q}) {
            const std::set<Code> x = f->possono_cambiare(turni, linee, calendari, preavvisi);
            tutti.insert(x.begin(), x.end());
        }
        for (Fogli* f : {&p, &q}) f->guarda(tutti);
    }
    std::map<std::pair<Code, bool>, std::set<Day>> fogli;
    std::map<Code, std::set<Code>> altrove;
    const auto gira = [&](const kzero::LineTrip& l, Day d) {   // con una versione o una deviazione qualunque
        const auto uno = [&](const kzero::LineTripBody& b) { return q.piano().days().active(b.calendar, d); };
        return std::any_of(l.versions.begin(), l.versions.end(), uno) || std::any_of(l.deviations.begin(), l.deviations.end(), uno);
    };
    std::map<std::pair<Code, Code>, Chi> chi;
    std::map<std::pair<Code, Code>, Torna> tornano;   // corsa di linea ed elemento
    std::map<std::tuple<Code, Code, std::string>, std::set<Day>> dicono;
    const Day primo = std::max(oggi, std::min(a.from, b.from)), ultimo = std::max(a.to, b.to);
    std::map<Day, bool> cambiati;
    const auto cambia = [&](Day d) {
        const auto [i, nuovo] = cambiati.emplace(d, false);
        if (nuovo) i->second = p.in_breve(d, "prima") != q.in_breve(d, "dopo");
        return i->second;
    };
    for (Day d = primo; d <= ultimo; ++d) {
        if (!cambia(d) && !cambia(d - 1) && !cambia(d + 1)) continue;
        std::map<Code, const ShiftDay*> era, e_;
        const bool tutti = p.annullate_vicine(d) || q.annullate_vicine(d);
        const std::vector<ShiftDay> x = p.giorno(d, tutti), y = q.giorno(d, tutti);
        for (const ShiftDay& s : x) era[s.shift->code] = &s;
        for (const ShiftDay& s : y) e_[s.shift->code] = &s;
        const auto avvisa = [&](const ShiftDay& s) {
            const kzero::Person* chi_lo_fa = s.person ? s.person : s.person_verified ? nullptr : s.planned;
            Chi& c = chi[{s.shift->code, chi_lo_fa ? chi_lo_fa->code : Code()}];
            c.turno = s.shift->code;
            c.persona = chi_lo_fa ? chi_lo_fa->code : Code();
            c.nome = chi_lo_fa ? chi_lo_fa->name : std::string();
            c.giorni.insert(d);
        };
        for (const auto& [t, s] : era)
            if (!e_.count(t)) {
                fogli[{t, true}].insert(d);
                avvisa(*s);
                if (cambiano_le_linee)
                    for (const PlannedItem& w : s->items)
                        if (const kzero::LineTrip* l = w.trip ? kzero::line_trip_of(dopo.pacchetto.line_register, w.trip->code) : nullptr; l && gira(*l, d)) altrove[t].insert(l->code);
            }
        for (const auto& [t, s] : e_) {
            const auto i = era.find(t);
            if (i != era.end() && p.di(*i->second, "prima") == q.di(*s, "dopo")) continue;
            fogli[{t, false}].insert(d);
            avvisa(*s);
            if (i == era.end()) continue;
            for (const PlannedItem& w : s->items) {   // una corsa che era annullata e si fa di nuovo
                if (!w.trip || !w.real()) continue;
                const kzero::Cancellation* c = p.piano().cancelled().on(w.trip->code, d);
                if (c && c->line) dicono[{w.trip->code, t, foglio_dice(*i->second, w.trip->code)}].insert(d);
            }
        }
    }
    // Le corse che tornano, anche senza nessun turno.
    for (const auto& [codice, suoi] : p.piano().cancelled().all()) {
        const kzero::Trip* corsa = q.piano().index().trip(codice);
        if (!corsa) continue;
        for (const auto& [d, c] : suoi) {
            if (d < primo || !c.line || q.piano().cancelled().on(codice, d) || !q.piano().days().active(corsa->calendar.code, d)) continue;
            Torna& t = tornano[{c.line->code, codice}];
            t.corsa = c.line->code;
            t.elemento = codice;
            t.nome = corsa->name;
            t.ora = corsa->passages.front().time;
            t.giorni.insert(d);
        }
    }
    // I giorni in cui quei turni ci sono, prima o dopo: per dirli a periodi.
    std::map<Code, std::set<Day>> ci_sono;
    for (const auto& [k, g] : fogli)
        if (std::set<Day>& v = ci_sono[k.first]; v.empty())
            for (const Fogli* f : {&p, &q})
                if (const kzero::Shift* s = f->piano().index().shift(k.first))
                    for (Day d = primo; d <= ultimo; ++d)
                        if (f->piano().shift_on(*s, d)) v.insert(d);
    for (auto& [k, g] : fogli) e.fogli.push_back({k.first, std::move(g), ci_sono[k.first], k.second, k.second ? altrove[k.first] : std::set<Code>()});
    for (auto& [k, c] : chi) {
        c.tutti = ci_sono[c.turno];
        e.chi.push_back(std::move(c));
    }
    for (auto& [k, t] : tornano) {
        const kzero::LineDays regola(*dopo.pacchetto.line_register.trip(t.corsa), q.piano().index());
        for (Day d = *t.giorni.begin(); d <= *t.giorni.rbegin(); ++d)
            if (regola.on(d).would_run()) t.tutti.insert(d);
        for (const auto& [quale, g] : dicono)
            if (std::get<0>(quale) == t.elemento)
                t.nei_turni.push_back("turno " + std::get<1>(quale) + ": " + std::get<2>(quale) + (g.size() == t.giorni.size() ? std::string() : ", " + giorni::testo(g, t.tutti, 0)));
        e.tornano.push_back(std::move(t));
    }
    std::sort(e.tornano.begin(), e.tornano.end(), [](const Torna& a, const Torna& b) { return std::tie(*a.giorni.begin(), a.ora, a.elemento) < std::tie(*b.giorni.begin(), b.ora, b.elemento); });
    return e;
}

namespace {

// Il nome solo con i dati personali; se no nemmeno il codice della persona.
std::string chi_testo(const Chi& c, const Visibilita& vista) {
    if (!vista.personali) return "chi fa il turno " + c.turno;
    if (c.persona.empty()) return "nessuno: il turno " + c.turno + " e' scoperto";
    return c.persona + (c.nome.empty() ? "" : " (" + c.nome + ")") + ", turno " + c.turno;
}
// Senza i dati personali una riga sola per turno: due persone diverse non si devono contare.
std::vector<Chi> da_dire(const std::vector<Chi>& v, const Visibilita& vista) {
    if (vista.personali) return v;
    std::map<Code, Chi> per_turno;
    for (const Chi& c : v) {
        Chi& x = per_turno[c.turno];
        x.turno = c.turno;
        x.tutti = c.tutti;
        x.giorni.insert(c.giorni.begin(), c.giorni.end());
    }
    std::vector<Chi> out;
    for (auto& [t, c] : per_turno) out.push_back(std::move(c));
    return out;
}

}  // namespace

Json tornano_json(const Esito& e) {
    Json v = Json::array();
    for (const Torna& t : e.tornano)
        v.push_back({{"corsa", t.corsa}, {"elemento", t.elemento}, {"ora", kzero::text_from_minutes(t.ora)}, {"giornate", giorni::json(t.giorni, t.tutti)}, {"nei_turni", t.nei_turni}});
    return v;
}
void nel_json(Json& j, const Esito& e, const Visibilita& vista) {
    Json f = Json::array(), a = Json::array();
    for (const Foglio& x : e.fogli) f.push_back({{"turno", x.turno}, {"giornate", giorni::json(x.giorni, x.tutti)}, {"non_c_e_piu", x.non_c_e_piu}});
    for (const Chi& c : da_dire(e.chi, vista)) {
        const bool nome = vista.personali && !c.persona.empty();
        a.push_back({{"turno", c.turno}, {"chi", chi_testo(c, vista)}, {"persona", nome ? Json(c.persona) : Json(nullptr)}, {"nome", nome && !c.nome.empty() ? Json(c.nome) : Json(nullptr)},
                     {"giornate", giorni::json(c.giorni, c.tutti)}});
    }
    j["da_ristampare"] = f;
    j["da_avvisare"] = a;
}
std::string tornano_testo(const Esito& e) {
    std::string t;
    for (const Torna& x : e.tornano) {
        t += "LA CORSA TORNA: la corsa " + x.elemento + " delle " + kzero::text_from_minutes(x.ora) + " si fa di nuovo, " + giorni::testo(x.giorni, x.tutti, 0) + ".\n";
        for (const std::string& n : x.nei_turni) t += "  " + n + ".\n";
    }
    return t;
}
std::string in_fondo(const Esito& e, const Visibilita& vista) {
    if (e.fogli.empty()) return "DA RISTAMPARE: niente.\n";
    std::string t = "DA RISTAMPARE (un foglio gia' stampato non vale piu'):\n";
    const auto altri = [&](std::size_t quanti) {
        if (quanti > kTurni) t += "  - e altri " + std::to_string(quanti - kTurni) + " (tutti con --formato json).\n";
    };
    for (std::size_t k = 0; k < e.fogli.size() && k < kTurni; ++k) {
        const Foglio& f = e.fogli[k];
        t += "  - turno " + f.turno + ", " + giorni::testo(f.giorni, f.tutti, kPeriodi) + (f.non_c_e_piu ? ": in quei giorni il turno non c'e' piu', il foglio va tolto" : "") +
             (f.altrove.empty() ? std::string() : std::string(f.altrove.size() == 1 ? " (la corsa " : " (le corse ") + in_fila(f.altrove) + (f.altrove.size() == 1 ? " si fa" : " si fanno") + ", ma non in questo turno)") + ".\n";
    }
    altri(e.fogli.size());
    t += "DA AVVISARE (K-Zero non lo fa):\n";
    const std::vector<Chi> chi = da_dire(e.chi, vista);
    for (std::size_t k = 0; k < chi.size() && k < kTurni; ++k) t += "  - " + chi_testo(chi[k], vista) + ", " + giorni::testo(chi[k].giorni, chi[k].tutti, kPeriodi) + ".\n";
    altri(chi.size());
    return t;
}

}  // namespace kzero::api::ristampa
