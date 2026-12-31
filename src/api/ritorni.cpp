// K-Zero API - la corsa annullata che torna (vedi ritorni.hpp).
#include "ritorni.hpp"

#include <algorithm>
#include <map>
#include <optional>
#include <tuple>

#include "controlli_catalogo.hpp"
#include "linee_scrittura.hpp"
#include "problemi_nuovi.hpp"
#include "salti_mezzo.hpp"
#include "schede_scrittura.hpp"
#include "turni_righe.hpp"

namespace kzero::api::ritorni {

namespace {

using kzero::Code;
using kzero::Day;
using kzero::LineDay;
using kzero::LineTrip;
using kzero::Problem;

std::string data(Day d) { return kzero::text_from_day(d); }
bool nei_dati(const Problem& p) {
    const DefinizioneControllo& d = definizione_controllo(p.check);
    return d.livello == Livello::Errore && !d.piano;
}
std::string valore(const Problem& p, const char* nome) {
    for (const kzero::Param& x : p.params)
        if (x.name == nome) return x.text;
    return std::string();
}
// I giorni di un problema: l'elenco, o la data sola (K-CTR-067 ha una data, non un elenco).
std::set<Day> giorni_di(const Problem& p) {
    std::set<Day> g;
    for (const kzero::Param& x : p.params) {
        if (x.kind == kzero::Param::Kind::Days) g.insert(x.days.begin(), x.days.end());
        if (x.kind == kzero::Param::Kind::Date) g.insert(static_cast<Day>(x.number));
    }
    return g;
}
bool prima_di(const Giro& a, const Giro& b) { return std::tie(a.giorno, a.ora, a.elemento) < std::tie(b.giorno, b.ora, b.elemento); }

// Gli errori nei dati intorno a un giorno, con quel piano. Il giorno prima e quello dopo per i turni a cavallo della mezzanotte.
std::map<std::string, Problem> errori_intorno(const kzero::Planner& piano, Day d) {
    std::vector<Problem> v;
    kzero::check_shift_days(piano, d - 1, d + 1, v);
    std::map<std::string, Problem> m;
    for (Problem& p : v) {
        if (!nei_dati(p)) continue;
        std::string k = chiave_di(p);
        for (Day g : giorni_di(p)) k += "|" + data(g);
        m.emplace(std::move(k), std::move(p));
    }
    return m;
}

Lettura con_registro(const Lettura& vecchia, const kzero::LineRegister& dopo) {
    return schede::con_documenti(vecchia, linee::documenti_dopo(vecchia, vecchia.pacchetto.line_register, dopo));
}

// Le corse da provare, in ordine (giorno, ora, codice), con gli altri giorni sospetti ancora fermi: ognuna torna se non fa nascere nessun errore. Restano fermate quelle che no.
std::vector<Trattenuta> provale(kzero::Planner& piano, const std::vector<Giro>& sospette) {
    for (const Giro& g : sospette) piano.hold(g.elemento, g.giorno, nullptr, true);
    std::vector<Trattenuta> out;
    for (const Giro& g : sospette) {
        const std::map<std::string, Problem> ferma = errori_intorno(piano, g.giorno);
        piano.hold(g.elemento, g.giorno, nullptr, false);
        Trattenuta t{g, {}};
        for (auto& [k, p] : errori_intorno(piano, g.giorno))
            if (!ferma.count(k)) t.errori.push_back(std::move(p));
        if (t.errori.empty()) continue;
        piano.hold(g.elemento, g.giorno, nullptr, true);
        out.push_back(std::move(t));
    }
    return out;
}

const kzero::LineInterruption* interruzione_di(const LineTrip& t, Day d) {
    for (const kzero::LineInterruption& i : t.interruptions)
        if (i.covers(d)) return &i;
    return nullptr;
}

}  // namespace

Esito rimetti(const Lettura& vecchia, const kzero::LineRegister& dopo, const kzero::LineMark& comando) {
    Esito e;
    e.registro = dopo;
    const kzero::Index idx(vecchia.pacchetto);
    const kzero::DateRange periodo = vecchia.pacchetto.manifest.period;
    // I giorni che tornano. Fuori dal periodo del pacchetto non ci sono turni da guardare: tornano e basta.
    std::vector<Giro> tornano;
    for (const LineTrip& t : dopo.trips) {
        const LineTrip* era = vecchia.pacchetto.line_register.trip(t.code);
        if (!era || era->interruptions.empty()) continue;
        const kzero::LineDays a(*era, idx), b(t, idx);
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const LineDay x = a.on(d);
            if (!x.would_run() || !x.interruption) continue;
            if (const LineDay y = b.on(d); y.runs())
                tornano.push_back({t.code, y.deviation ? y.deviation->trip : y.version->trip, d, (y.deviation ? y.deviation->stops : y.version->stops).front().leaves()});
        }
    }
    std::sort(tornano.begin(), tornano.end(), prima_di);
    if (tornano.empty()) return e;
    const Lettura nuova = con_registro(vecchia, dopo);
    std::set<Day> vicini;   // i giorni degli errori nuovi, con quello prima e quello dopo: solo li' si prova una corsa alla volta
    for (const Problem& p : problemi_nuovi(vecchia, nuova, false))
        if (nei_dati(p))
            for (Day d : giorni_di(p)) vicini.insert({d - 1, d, d + 1});
    std::vector<Giro> sospette;
    for (const Giro& g : tornano)
        if (vicini.count(g.giorno)) sospette.push_back(g);
    if (!sospette.empty()) {
        kzero::Planner piano(nuova.pacchetto);
        e.trattenute = provale(piano, sospette);
    }
    std::set<std::pair<Code, Day>> ferme;
    for (const Trattenuta& t : e.trattenute) ferme.insert({t.giro.corsa, t.giro.giorno});
    for (const Giro& g : tornano)
        if (!ferme.count({g.corsa, g.giorno})) e.tornate.push_back(g);
    // I giorni trattenuti restano interruzioni della corsa, piu' d'una se in mezzo la corsa torna: come quella di prima, piu' l'allarme.
    for (LineTrip& t : e.registro.trips) {
        std::vector<Day> sue;
        for (const Trattenuta& x : e.trattenute)
            if (x.giro.corsa == t.code) sue.push_back(x.giro.giorno);
        if (sue.empty()) continue;
        const LineTrip& era = *vecchia.pacchetto.line_register.trip(t.code);
        const LineTrip voluta = t;
        const kzero::LineDays regola(voluta, idx);
        for (std::size_t k = 0; k < sue.size();) {
            const kzero::LineInterruption& madre = *interruzione_di(era, sue[k]);
            Day fine = sue[k];
            std::size_t n = k + 1;
            for (; n < sue.size() && interruzione_di(era, sue[n]) == &madre; ++n) {
                bool di_fila = true;
                for (Day d = fine + 1; d < sue[n] && di_fila; ++d) {
                    const LineDay y = regola.on(d);
                    di_fila = !y.runs() && !y.interruption;
                }
                if (!di_fila) break;
                fine = sue[n];
            }
            kzero::LineInterruption resta = madre;
            resta.from = sue[k];
            resta.to = fine;
            if (!madre.to_reorganize || madre.from != resta.from || madre.to != resta.to) {
                std::vector<std::string> cosa;
                if (madre.from != resta.from) cosa.push_back("dal");
                if (madre.to != resta.to) cosa.push_back("al");
                if (!madre.to_reorganize) cosa.push_back("da_riorganizzare");
                resta.edits.push_back({comando, cosa, {}});
            }
            if (!madre.to_reorganize) resta.to_reorganize = comando.mark;
            t.interruptions.push_back(std::move(resta));
            k = n;
        }
        std::sort(t.interruptions.begin(), t.interruptions.end(), [](const kzero::LineInterruption& a, const kzero::LineInterruption& b) { return a.from < b.from; });
        // Quella tolta non e' tolta, se qualche suo giorno resta.
        auto& tolte = e.registro.removed;
        const std::size_t gia = vecchia.pacchetto.line_register.removed.size();
        for (std::size_t k = gia; k < tolte.size(); ++k)
            if (tolte[k].code == t.code && !tolte[k].interruptions.empty()) tolte.erase(tolte.begin() + static_cast<std::ptrdiff_t>(k--));
    }
    return e;
}

std::vector<Giro> liberate(const Lettura& prima, const Lettura& dopo) {
    std::vector<Giro> v;
    const auto da_riorganizzare = [](const Lettura& l) {
        return std::any_of(l.pacchetto.line_register.trips.begin(), l.pacchetto.line_register.trips.end(), [](const LineTrip& t) {
            return std::any_of(t.interruptions.begin(), t.interruptions.end(), [](const kzero::LineInterruption& i) { return i.to_reorganize.has_value(); });
        });
    };
    if (!da_riorganizzare(dopo)) return v;
    // Quelle che si possono rimettere in un pacchetto: si provano come farebbe il comando, senza scrivere niente.
    const auto libere = [](const Lettura& l) {
        kzero::LineRegister voluto = l.pacchetto.line_register;
        for (LineTrip& t : voluto.trips)
            t.interruptions.erase(std::remove_if(t.interruptions.begin(), t.interruptions.end(), [](const kzero::LineInterruption& i) { return i.to_reorganize.has_value(); }), t.interruptions.end());
        return rimetti(l, voluto, {}).tornate;
    };
    std::set<std::pair<Code, Day>> gia;
    for (const Giro& g : libere(prima)) gia.insert({g.corsa, g.giorno});
    for (const Giro& g : libere(dopo))
        if (!gia.count({g.corsa, g.giorno})) v.push_back(g);
    return v;
}

// --- Che cosa si dice -----------------------------------------------------------------------------------------------

std::string giorni_testo(const std::set<Day>& g) {
    std::string t;
    for (const auto& [dal, al] : periodi_di_giorni({g.begin(), g.end()})) t += (t.empty() ? "" : ", ") + (dal == al ? "il " + data(dal) : "dal " + data(dal) + " al " + data(al));
    return t;
}

namespace {

std::string tra_virgolette(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "\"" : "\" e \"") + x;
    return t + "\"";
}
// Le righe per togliere una corsa da una versione del turno, con le attivita' che servono solo a lei.
std::vector<std::string> righe_per_togliere(const kzero::ShiftVersion& v, const Code& corsa, const kzero::Index& idx) {
    std::vector<std::string> r;
    for (std::size_t k = 0; k < v.items.size(); ++k) {
        const kzero::ShiftItem& i = v.items[k];
        const bool sua = i.is_trip ? i.trip.trip.code == corsa : i.activity.serves.size() == 1 && i.activity.serves.front().code == corsa;
        if (sua) r.push_back("togli: " + turni::come_si_indica(v.items, k, idx));
    }
    return r;
}

// I giorni dell'allarme per periodi: due giorni stanno nello stesso periodo se in mezzo la corsa non girerebbe mai (un fine settimana, una festa).
std::string quando_testo(const Allarme& a, const LineTrip& corsa, const kzero::Index& idx) {
    const kzero::LineDays regola(corsa, idx);
    std::string t;
    for (auto i = a.giorni.begin(); i != a.giorni.end();) {
        const Day dal = *i;
        Day al = dal;
        int quanti = 1;
        for (++i; i != a.giorni.end(); ++i, ++quanti) {
            bool di_fila = true;
            for (Day d = al + 1; d < *i && di_fila; ++d) di_fila = !regola.on(d).would_run();
            if (!di_fila) break;
            al = *i;
        }
        t += (t.empty() ? "" : ", ") + (dal == al ? "il " + data(dal) : "dal " + data(dal) + " al " + data(al) + " (" + std::to_string(quanti) + " giornate)");
    }
    return t;
}

class Passi {
public:
    Passi(const Lettura& l, const Visibilita& vista) : p_(l.pacchetto), piano_(l.pacchetto), vista_(vista) {}
    const kzero::Planner& piano() const { return piano_; }

    // Il comando per cambiare un turno quel giorno. Una versione che ha solo quei giorni si corregge, o si toglie.
    std::string cambia(const Code& turno, Day d, const std::vector<std::string>& righe) const {
        const kzero::Shift* s = piano_.index().shift(turno);
        const kzero::ShiftVersion* v = s ? piano_.version_on(*s, d) : nullptr;
        if (v && solo_quel_giorno(*s, *v, d)) return "kzero correggi-turno --turno " + turno + " --versione " + std::to_string(v->number) + ", con " + tra_virgolette(righe);
        return "kzero cambia-turno --turno " + turno + " --dal " + data(d) + " --al " + data(d) + ", con " + tra_virgolette(righe);
    }

    void aggiungi(Allarme& a, const Trattenuta& t) const {
        const Giro& g = t.giro;
        const auto uno = [](std::vector<std::string>& v, const std::string& x) {
            if (std::find(v.begin(), v.end(), x) == v.end()) v.push_back(x);
        };
        for (const Problem& p : t.errori) {
            const Code turno = valore(p, "turno"), altro = valore(p, "altro"), mezzo = valore(p, "mezzo");
            const std::set<Day> giorni = giorni_di(p);
            const Day d = giorni.empty() ? g.giorno : *giorni.begin();   // il giorno di "turno"; con la variante 1 "altro" e' del giorno prima
            const Code suo = ha_la_corsa(turno, g) ? turno : ha_la_corsa(altro, g) ? altro : turno;
            const Code chi = suo == turno ? altro : turno;
            const Day quando = chi == altro ? d - (p.variant ? 1 : 0) : d;
            switch (p.check) {
                case kzero::Check::PersonOverlap:
                case kzero::Check::VehicleOverlap: {
                    const bool persona = p.check == kzero::Check::PersonOverlap;
                    uno(a.perche, (persona ? std::string("chi fa il turno " + suo) : "il mezzo " + mezzo + " del turno " + suo) + " e' nel turno " + chi + ore(chi, quando) + ", il " + data(quando));
                    uno(a.passi, persona ? libera_la_persona(chi, quando) : libera_il_mezzo(chi, mezzo, quando));
                    uno(a.passi, altro_turno(suo, g));
                    break;
                }
                case kzero::Check::ShiftItemsOrder: {
                    uno(a.perche, "nel turno " + turno + " alla stessa ora c'e' un'altra cosa, il " + data(d));
                    uno(a.passi, svuota(turno, g));
                    break;
                }
                case kzero::Check::TripInTwoShifts: {
                    uno(a.perche, "la corsa e' in due turni, " + turno + " e " + altro + ", il " + data(d));
                    const kzero::Shift* s = piano_.index().shift(turno);
                    const kzero::ShiftVersion* v = s ? piano_.version_on(*s, d) : nullptr;
                    uno(a.passi, "lasciarla in uno solo, togliendola dall'altro (es. " + cambia(turno, d, v ? righe_per_togliere(*v, g.elemento, piano_.index()) : std::vector<std::string>{"togli: " + g.elemento}) + ")");
                    break;
                }
                case kzero::Check::TripPartsGap:
                    uno(a.perche, "un pezzo della corsa non e' in nessun turno, il " + data(d));
                    uno(a.passi, "mettere il pezzo che manca in un turno (kzero cambia-turno, con \"aggiungi corsa: " + g.elemento + " / da ... / a ...\")");
                    break;
                case kzero::Check::DayAssignmentAgainstFact:
                    uno(a.perche, p.variant < 5 ? "l'assegnazione del " + data(d) + " da' il turno " + turno + " a chi quel giorno non puo' farlo"
                                                : "l'assegnazione del " + data(d) + " da' al turno " + turno + " un mezzo che quel giorno non puo' farlo");
                    uno(a.passi, cambia_l_assegnazione(turno, d));
                    break;
                default: {
                    const DefinizioneControllo& def = definizione_controllo(p.check);
                    uno(a.perche, "darebbe l'errore " + def.codice + " (" + def.descrizione + ")" + (turno.empty() ? "" : " nel turno " + turno) + ", il " + data(d));
                    uno(a.passi, turno.empty() ? "sistemare i dati che danno quell'errore" : "cambiare chi fa il turno " + turno + ", o il suo mezzo, quel giorno: " + cambia_l_assegnazione(turno, d));
                    break;
                }
            }
        }
    }

    // Una corsa tornata che nessuno fa. Vuoto: la fa qualcuno, tutta.
    std::string scoperta(const Giro& g, const std::vector<kzero::ShiftDay>& giorno) const {
        const kzero::Trip* corsa = piano_.index().trip(g.elemento);
        if (!corsa || corsa->passages.empty()) return "";
        std::vector<std::pair<std::size_t, std::size_t>> pezzi;
        std::string perche;
        for (const kzero::ShiftDay& sd : giorno) {
            if (sd.shift->role != kzero::ShiftRole::Driver) continue;
            for (const kzero::PlannedItem& i : sd.items) {
                if (i.trip != corsa || !i.real()) continue;
                pezzi.push_back({i.from, i.to});
                if (!perche.empty()) continue;
                if (sd.person_verified && !sd.person) {
                    perche = "il turno " + sd.shift->code + " e' scoperto";
                    if (sd.planned) {
                        const bool vedi = vista_.personali;
                        perche += ": chi dovrebbe farlo";
                        if (vedi) perche += " (" + sd.planned->code + ")";
                        perche += vedi && sd.person_impediment == kzero::PersonImpediment::Absent                ? " e' assente"
                                  : vedi && sd.person_impediment == kzero::PersonImpediment::OutsideAvailability ? " non e' disponibile in quegli orari"
                                                                                                                 : " quel giorno non puo'";
                        if (!vedi) perche += " (il motivo con --includi-dati-personali)";
                    }
                } else if (sd.vehicle_verified && !sd.vehicle) {
                    perche = "il turno " + sd.shift->code + " e' senza mezzo";
                }
            }
        }
        if (!perche.empty()) return perche;
        if (pezzi.empty()) return "nessun turno la fa";
        std::sort(pezzi.begin(), pezzi.end());
        std::size_t fin_qui = 0;
        for (const auto& [da, a] : pezzi) {
            if (da > fin_qui) break;
            fin_qui = std::max(fin_qui, a);
        }
        return pezzi.front().first == 0 && fin_qui + 1 == corsa->passages.size() ? "" : "nessun turno ne fa un pezzo, da " + corsa->passages[pezzi.front().first == 0 ? fin_qui : 0].place.code;
    }
    std::string passo_della_scoperta(const std::string& perche, const Giro& g) const {
        if (perche.rfind("il turno ", 0) == 0) {
            const Code turno = perche.substr(9, perche.find(' ', 9) - 9);
            return cambia_l_assegnazione(turno, g.giorno) + (perche.find("senza mezzo") == std::string::npos ? "" : ", oppure " + cambia(turno, g.giorno, {"mezzo: ..."}));
        }
        return "metterla in un turno: kzero cambia-turno --turno ... --dal " + data(g.giorno) + " --al " + data(g.giorno) + ", con \"aggiungi corsa: " + g.elemento + "\"";
    }

private:
    bool solo_quel_giorno(const kzero::Shift& s, const kzero::ShiftVersion& v, Day d) const {
        int n = 0;
        for (Day g = piano_.days().period().from; g <= piano_.days().period().to; ++g) n += piano_.version_on(s, g) == &v ? 1 : 0;
        return n == 1 && piano_.version_on(s, d) == &v;
    }
    bool ha_la_corsa(const Code& turno, const Giro& g) const {
        const kzero::Shift* s = turno.empty() ? nullptr : piano_.index().shift(turno);
        const kzero::ShiftVersion* v = s ? piano_.version_on(*s, g.giorno) : nullptr;
        return v && kzero::version_uses_trip(*v, g.elemento);
    }
    std::string ore(const Code& turno, Day d) const {
        const kzero::Shift* s = piano_.index().shift(turno);
        kzero::ShiftDay sd;
        return s && piano_.what_it_does(*s, d, sd) ? " (" + kzero::text_from_minutes(sd.start) + "-" + kzero::text_from_minutes(sd.end) + ")" : "";
    }
    const kzero::DayAssignment* assegnazione(const Code& turno, Day d, bool mezzo) const {
        for (const kzero::DayAssignment& a : p_.day_assignments)
            if (a.date == d && a.shift.code == turno && (mezzo ? a.vehicle.has_value() : a.person.has_value())) return &a;
        return nullptr;
    }
    std::string cambia_l_assegnazione(const Code& turno, Day d) const {
        const bool c_e = assegnazione(turno, d, false) || assegnazione(turno, d, true);
        return c_e ? "cambiare l'assegnazione del " + data(d) + " per il turno " + turno + " (assegnazioni.json: kzero esporta, la modifica, kzero richiudi)"
                   : "scrivere un'assegnazione del " + data(d) + " per il turno " + turno + " (assegnazioni.json: kzero esporta, la modifica, kzero richiudi)";
    }
    std::string libera_la_persona(const Code& turno, Day d) const {
        return "liberare la persona dal turno " + turno + ": " + cambia_l_assegnazione(turno, d) + (assegnazione(turno, d, false) ? "" : ", con un'altra persona");
    }
    std::string libera_il_mezzo(const Code& turno, const Code& mezzo, Day d) const {
        if (assegnazione(turno, d, true)) return "liberare il mezzo " + mezzo + " dal turno " + turno + ": " + cambia_l_assegnazione(turno, d);
        return "liberare il mezzo " + mezzo + " dal turno " + turno + ": " + cambia(turno, d, {"mezzo: da assegnare"});
    }
    std::string altro_turno(const Code& suo, const Giro& g) const {
        const kzero::Shift* s = piano_.index().shift(suo);
        const kzero::ShiftVersion* v = s ? piano_.version_on(*s, g.giorno) : nullptr;
        if (!v || !kzero::version_uses_trip(*v, g.elemento)) return "oppure dare la corsa a un altro turno";
        return "oppure dare la corsa a un altro turno: prima toglierla dal suo (" + cambia(suo, g.giorno, righe_per_togliere(*v, g.elemento, piano_.index())) + "), poi metterla nell'altro (kzero cambia-turno --turno ... --dal " +
               data(g.giorno) + " --al " + data(g.giorno) + ", con \"aggiungi corsa: " + g.elemento + "\")";
    }
    // Il turno cambiato per quel giorno mentre la corsa era ferma: si toglie la versione che ha l'altra cosa; se la versione vale anche altri giorni, si toglie l'altra cosa.
    std::string svuota(const Code& turno, const Giro& g) const {
        const kzero::Shift* s = piano_.index().shift(turno);
        const kzero::ShiftVersion* v = s ? piano_.version_on(*s, g.giorno) : nullptr;
        if (!v) return "togliere l'altra cosa dal turno " + turno;
        if (v->born_from && s->versions.size() > 1 && solo_quel_giorno(*s, *v, g.giorno))
            return "togliere la versione " + std::to_string(v->number) + " del turno " + turno + ", scritta per quel giorno: kzero togli-turno --turno " + turno + " --versione " + std::to_string(v->number);
        std::vector<std::string> righe;
        const kzero::Trip* corsa = piano_.index().trip(g.elemento);
        for (std::size_t k = 0; k < v->items.size() && corsa; ++k) {
            const kzero::ShiftItem& i = v->items[k];
            const turni::Orari o = turni::orari_di(i, piano_.index());
            if ((i.is_trip && i.trip.trip.code == g.elemento) || !o.inizio || !o.fine || !(piano_.item_on(i, g.giorno))) continue;
            if (*o.inizio < corsa->passages.back().time && corsa->passages.front().time < *o.fine) righe.push_back("togli: " + turni::come_si_indica(v->items, k, piano_.index()));
        }
        return righe.empty() ? "togliere l'altra cosa dal turno " + turno : "togliere l'altra cosa dal turno: " + cambia(turno, g.giorno, righe);
    }

    const kzero::Package& p_;
    kzero::Planner piano_;
    Visibilita vista_;
};

}  // namespace

std::vector<Allarme> allarmi(const Esito& e, const Lettura& nuova, Day oggi, const Visibilita& vista) {
    std::vector<Allarme> out;
    if (e.trattenute.empty() && (e.tornate.empty() || nuova.pacchetto.shifts.empty())) return out;
    const Passi passi(nuova, vista);
    const auto nuovo = [&](const Giro& g, bool tornata) {
        Allarme a;
        a.corsa = g.corsa;
        a.elemento = g.elemento;
        a.ora = g.ora;
        a.tornata = tornata;
        if (const LineTrip* t = nuova.pacchetto.line_register.trip(g.corsa)) a.nome = t->name;
        a.giorni.insert(g.giorno);
        return a;
    };
    // I giorni trattenuti uno dopo l'altro (nel registro sono un'interruzione sola): un allarme per interruzione.
    std::map<std::pair<Code, Day>, std::size_t> di_chi;
    for (const Trattenuta& t : e.trattenute) {
        const LineTrip* corsa = nuova.pacchetto.line_register.trip(t.giro.corsa);
        const kzero::LineInterruption* i = corsa ? interruzione_di(*corsa, t.giro.giorno) : nullptr;
        const auto [it, primo] = di_chi.emplace(std::make_pair(t.giro.corsa, i ? i->from : t.giro.giorno), out.size());
        if (primo) out.push_back(nuovo(t.giro, false));
        out[it->second].giorni.insert(t.giro.giorno);
        passi.aggiungi(out[it->second], t);
    }
    for (const auto& [quale, k] : di_chi) out[k].passi.push_back("poi rimetterla: kzero togli-interruzione --corse " + quale.first + " --dal " + data(quale.second));
    // Tornata, ma nessuno la fa: solo i giorni da --data in poi, e solo se il pacchetto ha dei turni (come K-CTR-080).
    if (!nuova.pacchetto.shifts.empty()) {
        std::map<std::tuple<Code, std::string>, std::size_t> scoperte;
        std::vector<kzero::ShiftDay> piano;
        Day del = 0;
        for (const Giro& g : e.tornate) {
            if (g.giorno < oggi) continue;
            if (piano.empty() || del != g.giorno) piano = passi.piano().day(del = g.giorno);
            const std::string perche = passi.scoperta(g, piano);
            if (perche.empty()) continue;
            const auto [it, primo] = scoperte.emplace(std::make_tuple(g.elemento, perche), out.size());
            if (primo) {
                out.push_back(nuovo(g, true));
                out.back().perche.push_back(perche);
                out.back().passi.push_back(passi.passo_della_scoperta(perche, g));
            }
            out[it->second].giorni.insert(g.giorno);
        }
    }
    const kzero::Index idx(nuova.pacchetto);
    for (Allarme& a : out) a.quando = quando_testo(a, *nuova.pacchetto.line_register.trip(a.corsa), idx);
    return out;
}

Json allarme_json(const Allarme& a) {
    Json g = Json::array();
    for (Day d : a.giorni) g.push_back(data(d));
    return {{"corsa", a.corsa}, {"elemento", a.elemento}, {"nome", a.nome.empty() ? Json(nullptr) : Json(a.nome)}, {"ora", kzero::text_from_minutes(a.ora)}, {"stato", a.tornata ? "tornata_senza_nessuno" : "da_riorganizzare"},
            {"giorni", g}, {"perche", a.perche}, {"passi", a.passi}};
}

std::string allarme_testo(const Allarme& a) {
    std::string t = "ATTENZIONE: la corsa " + a.corsa + (a.nome.empty() ? "" : " \"" + a.nome + "\"") + " delle " + kzero::text_from_minutes(a.ora) + " SI DEVE FARE e nessuno la fa, " + a.quando + ".\n";
    t += a.tornata ? "  E' tornata, ma" : "  Resta ferma, DA RIORGANIZZARE:";
    for (std::size_t k = 0; k < a.perche.size(); ++k) t += (k ? "; " : " ") + a.perche[k];
    t += ".\n";
    for (std::size_t k = 0; k < a.passi.size(); ++k) t += "  " + std::to_string(k + 1) + ". " + a.passi[k] + ".\n";
    return t;
}

}  // namespace kzero::api::ritorni
