// K-Zero API - la corsa annullata che torna (vedi ritorni.hpp).
#include "ritorni.hpp"

#include <algorithm>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <tuple>

#include "controlli_catalogo.hpp"
#include "giorni.hpp"
#include "linee_scrittura.hpp"
#include "motivi_turni.hpp"
#include "problemi_mostrati.hpp"
#include "problemi_nuovi.hpp"
#include "salti_mezzo.hpp"
#include "schede_scrittura.hpp"
#include "turni_righe.hpp"
#include "turno_giorni.hpp"

namespace kzero::api::ritorni {

namespace {

using kzero::Code;
using kzero::Day;
using kzero::LineDay;
using kzero::LineTrip;
using kzero::Problem;

std::string data(Day d) { return kzero::text_from_day(d); }
Json giorni_json(const std::set<Day>& g) {
    Json v = Json::array();
    for (Day d : g) v.push_back(data(d));
    return v;
}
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
    // Un giorno prima di --data e' passato: la corsa era davvero annullata, e non si deve piu' fare. Resta com'era, senza allarme. Un allarme gia' scritto invece resta: quella si doveva fare.
    const auto passato = [&](const Code& corsa, Day d) { return d < comando.mark.date && !interruzione_di(*vecchia.pacchetto.line_register.trip(corsa), d)->to_reorganize; };
    const auto prima = std::stable_partition(e.trattenute.begin(), e.trattenute.end(), [&](const Trattenuta& t) { return !passato(t.giro.corsa, t.giro.giorno); });
    e.passate.assign(std::make_move_iterator(prima), std::make_move_iterator(e.trattenute.end()));
    e.trattenute.erase(prima, e.trattenute.end());
    // I giorni che non tornano restano interruzioni della corsa, piu' d'una se in mezzo la corsa torna: come quella di prima, piu' l'allarme (non per i giorni passati).
    for (LineTrip& t : e.registro.trips) {
        std::vector<Day> sue;
        for (const std::vector<Trattenuta>* v : {&e.trattenute, &e.passate})
            for (const Trattenuta& x : *v)
                if (x.giro.corsa == t.code) sue.push_back(x.giro.giorno);
        if (sue.empty()) continue;
        std::sort(sue.begin(), sue.end());
        const LineTrip& era = *vecchia.pacchetto.line_register.trip(t.code);
        const LineTrip voluta = t;
        const kzero::LineDays regola(voluta, idx);
        for (std::size_t k = 0; k < sue.size();) {
            const kzero::LineInterruption& madre = *interruzione_di(era, sue[k]);
            Day fine = sue[k];
            const bool allarme = !passato(t.code, sue[k]);
            std::size_t n = k + 1;
            for (; n < sue.size() && interruzione_di(era, sue[n]) == &madre && passato(t.code, sue[n]) != allarme; ++n) {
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
            std::vector<std::string> cosa;
            if (madre.from != resta.from) cosa.push_back("dal");
            if (madre.to != resta.to) cosa.push_back("al");
            if (allarme && !madre.to_reorganize) cosa.push_back("da_riorganizzare");
            if (!cosa.empty()) resta.edits.push_back({comando, cosa, {}});
            if (allarme && !madre.to_reorganize) resta.to_reorganize = comando.mark;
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

// Le righe per togliere delle corse da una versione del turno: le corse, le attivita' che servono solo a loro; una che serve anche a un'altra corsa resta, senza di loro.
std::vector<std::string> righe_per_togliere(const kzero::ShiftVersion& v, const std::set<Code>& corse, const kzero::Index& idx) {
    std::vector<std::string> r;
    for (std::size_t k = 0; k < v.items.size(); ++k) {
        const kzero::ShiftItem& i = v.items[k];
        if (i.is_trip) {
            if (corse.count(i.trip.trip.code)) r.push_back("togli: " + turni::come_si_indica(v.items, k, idx));
            continue;
        }
        kzero::ShiftActivity a = i.activity;
        a.serves.erase(std::remove_if(a.serves.begin(), a.serves.end(), [&](const kzero::Ref& x) { return corse.count(x.code) > 0; }), a.serves.end());
        if (a.serves.size() == i.activity.serves.size()) continue;
        r.push_back(a.serves.empty() ? "togli: " + turni::come_si_indica(v.items, k, idx) : "sostituisci " + turni::come_si_indica(v.items, k, idx) + ": " + turni::riga_dell_attivita(a));
    }
    return r;
}

// Dei giorni di una corsa, per periodi: due giorni stanno nello stesso periodo se in mezzo la corsa non girerebbe mai (un fine settimana, una festa). Mai tagliato.
std::string quando_testo(const std::set<Day>& giorni, const LineTrip& corsa, const kzero::Index& idx) {
    const kzero::LineDays regola(corsa, idx);
    std::set<Day> tutti = giorni;
    for (Day d = *giorni.begin(); d <= *giorni.rbegin(); ++d)
        if (regola.on(d).would_run()) tutti.insert(d);
    return giorni::testo(giorni, tutti, 0);
}

std::string elenco(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (std::size_t k = 0; k < v.size(); ++k) t += (k == 0 ? "" : k + 1 == v.size() ? " e " : sep) + v[k];
    return t;
}
void uno(std::vector<std::string>& v, const std::string& x) {
    if (std::find(v.begin(), v.end(), x) == v.end()) v.push_back(x);
}

// Un fatto o un'azione che vale per piu' giorni: si dice una volta sola, con tutti i suoi giorni.
struct Voce {
    std::string chiave;
    int ordine = 0;
    std::set<Day> giorni;
    std::function<std::string(const std::set<Day>&)> testo;
};
void metti(std::vector<Voce>& v, const std::string& chiave, Day d, std::function<std::string(const std::set<Day>&)> testo, int ordine = 0) {
    auto i = std::find_if(v.begin(), v.end(), [&](const Voce& x) { return x.chiave == chiave; });
    if (i == v.end()) i = v.insert(v.end(), {chiave, ordine, {}, std::move(testo)});
    i->giorni.insert(d);
}
std::vector<std::string> dette(std::vector<Voce> v) {
    std::stable_sort(v.begin(), v.end(), [](const Voce& a, const Voce& b) { return a.ordine < b.ordine; });
    std::vector<std::string> r;
    for (const Voce& x : v) r.push_back(x.testo(x.giorni));
    return r;
}

// Chi tiene ferma una corsa, e che cosa si fa, per tutte le corse del comando insieme.
class Passi {
public:
    Passi(const Lettura& l, const Visibilita& vista)
        : l_(l), p_(l.pacchetto), piano_(l.pacchetto), vista_(vista), motivo_(motivi::motivo_dei_turni(l, vista)),
          pr_(vista.personali || vista.particolari ? &l.pacchetto : nullptr, vista.personali || vista.particolari ? &l.versioni : nullptr, vista) {}
    const kzero::Planner& piano() const { return piano_; }

    // Perche' una corsa resta ferma quel giorno; con i passi (da_fare), anche che cosa si fa.
    void ferma(std::vector<Voce>& perche, const Trattenuta& t, bool da_fare) {
        const Giro& g = t.giro;
        const std::set<Code> tolta_da = da_fare ? in_un_turno_solo(t) : std::set<Code>();
        for (const Problem& p : t.errori) {
            const Code turno = valore(p, "turno"), altro = valore(p, "altro"), mezzo = valore(p, "mezzo");
            const std::set<Day> giorni = giorni_di(p);
            const Day d = giorni.empty() ? g.giorno : *giorni.begin();   // il giorno di "turno"; con la variante 1 "altro" e' del giorno prima
            const Code suo = ha_la_corsa(turno, g) ? turno : ha_la_corsa(altro, g) ? altro : turno;
            const Code chi = suo == turno ? altro : turno;
            const Day quando = chi == altro ? d - (p.variant ? 1 : 0) : d;
            const auto fatto = [&](const std::string& cosa, const Code& di_chi, Day giorno) {
                metti(perche, cosa, giorno, [this, cosa, di_chi, corsa = g.corsa](const std::set<Day>& v) { return cosa + ", " + quando_c_e(di_chi, v, corsa); });
            };
            switch (p.check) {
                case kzero::Check::PersonOverlap:
                case kzero::Check::VehicleOverlap: {
                    const bool persona = p.check == kzero::Check::PersonOverlap;
                    fatto((persona ? "chi fa il turno " + suo : "il mezzo " + mezzo + " del turno " + suo) + " e' nel turno " + chi + ore(chi, quando), chi, quando);
                    if (!da_fare || tolta_da.count(suo)) break;   // la corsa resta all'altro turno
                    if (persona) libera_la_persona(chi, quando);
                    else libera_il_mezzo(chi, mezzo, quando);
                    cedi(suo, g, Occupato{chi, quando, persona});
                    break;
                }
                case kzero::Check::ShiftItemsOrder:
                    fatto("nel turno " + turno + " alla stessa ora c'e' un'altra cosa", turno, d);
                    if (!da_fare || tolta_da.count(turno)) break;
                    svuota(turno, g);
                    cedi(turno, g);
                    break;
                case kzero::Check::TripInTwoShifts:
                    fatto("la corsa e' in due turni, " + turno + " e " + altro, turno, d);
                    break;
                case kzero::Check::TripPartsGap:
                    fatto("un pezzo della corsa non e' in nessun turno", "", d);
                    if (da_fare) in_un_turno(g, buchi(g));
                    break;
                default:
                    if (riservato(p)) {   // K-014: lo stesso testo per ogni causa, anche per quelle che non dipendono dal tipo di servizio
                        const std::string cosa = "nel turno " + turno + " chi lo fa o il suo mezzo non puo' farlo";
                        metti(perche, "riservato|" + turno, d, [this, cosa, turno](const std::set<Day>& v) {
                            return cosa + ", " + quando_c_e(turno, v) + "; " + motivi::senza_motivo(motivo_ == motivi::Motivo::Visibile ? motivi::Motivo::Riservato : motivo_);
                        });
                    } else {
                        catalogo(perche, p, turno, d);
                    }
                    if (da_fare && !turno.empty()) cambia_chi(turno, d);
                    break;
            }
        }
    }

    // Una corsa tornata che nessuno fa, o non tutta: perche', e che cosa si fa.
    bool scoperta(std::vector<Voce>& perche, const Giro& g, const std::vector<kzero::ShiftDay>& giorno) {
        const kzero::Trip* corsa = piano_.index().trip(g.elemento);
        if (!corsa || corsa->passages.empty()) return false;
        bool qualcuno = false, manca = false;
        const auto detto = [&](const std::string& x) {
            manca = true;
            metti(perche, x, g.giorno, [x](const std::set<Day>&) { return x; });
        };
        for (const kzero::ShiftDay& sd : giorno) {
            if (sd.shift->role != kzero::ShiftRole::Driver || std::none_of(sd.items.begin(), sd.items.end(), [&](const kzero::PlannedItem& i) { return i.trip == corsa && i.real(); })) continue;
            const Code& turno = sd.shift->code;
            qualcuno = true;
            if (sd.person_verified && !sd.person) {
                detto("il turno " + turno + " e' scoperto: " + motivi::perche_scoperto(sd, motivo_, vista_.personali));
                assegna("assegna|" + turno, "", turno, g.giorno);
            } else if (sd.vehicle_verified && !sd.vehicle) {
                detto("il turno " + turno + " e' senza mezzo: " + motivi::perche_senza_mezzo(sd, motivo_, vista_.personali));
                sul_turno(turno, "dare un mezzo al turno " + turno, g.giorno, {"mezzo: ..."});
                turni_[turno].senza_mezzo.insert(g.giorno);
            }
        }
        if (!qualcuno) {   // un pezzo che manca e' un errore nei dati (K-CTR-061): il giorno resta fermo, e non arriva qui
            detto("nessun turno la fa");
            kzero::ShiftTrip intera;
            intera.trip.code = g.elemento;
            in_un_turno(g, {intera});
        }
        return manca;
    }
    void rimetti(const Code& corsa, Day dal) {
        metti(passi_, "rimetti|" + corsa + "|" + data(dal), dal,
              [corsa, dal](const std::set<Day>&) { return "poi rimettere la corsa " + corsa + ": kzero togli-interruzione --corse " + corsa + " --dal " + data(dal); }, 2);
    }
    // Nell'ordine in cui si fanno: prima si libera il posto, o si da' la corsa a un altro turno; poi le corse si rimettono.
    std::vector<std::string> passi() const { return dette(passi_); }

private:
    struct SulTurno {                          // i comandi su un turno, tutti insieme: due di fila sugli stessi giorni sarebbero rifiutati
        std::vector<std::string> cosa;
        turno_giorni::RighePerGiorno righe;
        std::set<Day> senza_mezzo;             // qui va bene anche un'assegnazione del giorno
    };
    struct Occupato {                          // chi tiene la persona o il mezzo, e il suo giorno
        Code turno;
        Day giorno = 0;
        bool persona = false;
    };
    struct Ceduta {                            // le corse che un turno puo' dare a un altro
        std::vector<Code> corse;               // CL-000001
        std::map<Day, std::set<Code>> giorni;  // il codice che la corsa ha quel giorno
        std::map<Day, std::vector<Occupato>> da;
    };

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
    // I giorni a parole. Quelli di un turno: due stanno nello stesso periodo se in mezzo il turno non c'e' (e, se si parla di una corsa, nemmeno lei girerebbe).
    std::string quando_c_e(const Code& turno, const std::set<Day>& giorni, const Code& corsa = Code()) const {
        const kzero::Shift* s = turno.empty() ? nullptr : piano_.index().shift(turno);
        const LineTrip* t = corsa.empty() ? nullptr : p_.line_register.trip(corsa);
        std::set<Day> tutti = s ? turno_giorni::tutti(piano_, *s) : giorni;
        if (t) {
            const kzero::LineDays regola(*t, piano_.index());
            for (Day d = *giorni.begin(); d <= *giorni.rbegin(); ++d)
                if (regola.on(d).would_run()) tutti.insert(d);
        }
        return s || t ? giorni::testo(giorni, tutti, 0) : giorni_testo(giorni);
    }

    // --- Perche'

    // Chi lo puo' leggere lo dicono le regole che ci sono: il motivo dei turni (K-014) per i controlli che possono dipendere dal tipo di servizio, e quella di tutti i problemi (K-043).
    bool riservato(const Problem& p) const {
        return (definizione_controllo(p.check).dal_tipo && motivo_ != motivi::Motivo::Visibile) || problemi_mostrati({p}, {}, l_, vista_).mostrati.empty();
    }
    // Il messaggio del catalogo, con il motivo vero. Lo stesso problema in piu' giorni: una volta sola.
    void catalogo(std::vector<Voce>& perche, const Problem& p, const Code& turno, Day d) const {
        Problem senza_data = p;   // la chiave: lo stesso problema, in un altro giorno
        senza_data.params.erase(std::remove_if(senza_data.params.begin(), senza_data.params.end(), [](const kzero::Param& x) { return x.kind == kzero::Param::Kind::Date; }), senza_data.params.end());
        metti(perche, "catalogo|" + chiave_di(senza_data), d, [this, p, turno](const std::set<Day>& v) {
            Problem q = p;
            bool elenco_giorni = false;
            for (kzero::Param& x : q.params) {
                if (x.kind == kzero::Param::Kind::Days) {
                    x.days.assign(v.begin(), v.end());
                    elenco_giorni = true;
                }
                if (x.kind == kzero::Param::Kind::Date) x.number = *v.begin();
            }
            std::string t = pr_.messaggio(q);
            if (!t.empty() && t.back() == '.') t.pop_back();
            if (t.size() > 1 && t[0] >= 'A' && t[0] <= 'Z' && (t[1] >= 'a' || t[1] == '\'')) t[0] = static_cast<char>(t[0] - 'A' + 'a');
            if (!elenco_giorni && v.size() > 1) t += "; lo stesso " + quando_c_e(turno, {std::next(v.begin()), v.end()});
            return t + " (" + definizione_controllo(q.check).codice + ")";
        });
    }

    // --- Che cosa si fa: liberare il posto (0)

    void sul_turno(const Code& turno, const std::string& cosa, Day d, const std::vector<std::string>& righe) {
        SulTurno& t = turni_[turno];
        uno(t.cosa, cosa);
        for (const std::string& r : righe) uno(t.righe[d], r);
        metti(passi_, "turno|" + turno, d, [this, turno](const std::set<Day>&) {
            const SulTurno& x = turni_.at(turno);
            const std::string comandi = turno_giorni::cambia(piano_, turno, x.righe);
            return elenco(x.cosa) + (comandi.empty() ? "" : ": " + comandi) + (x.senza_mezzo.empty() ? "" : "; oppure " + assegnazioni(turno, x.senza_mezzo));
        });
    }
    // Le assegnazioni del giorno si scrivono ancora a mano.
    std::string assegnazioni(const Code& turno, const std::set<Day>& giorni) const {
        std::set<Day> c_e, nuove;
        for (Day d : giorni) (assegnazione(turno, d, false) || assegnazione(turno, d, true) ? c_e : nuove).insert(d);
        std::string t;
        if (!c_e.empty()) t = c_e.size() == 1 ? "cambiare l'assegnazione del " + data(*c_e.begin()) : "cambiare le assegnazioni, " + quando_c_e(turno, c_e) + ",";
        if (!nuove.empty()) t += (t.empty() ? "" : " e ") + (nuove.size() == 1 ? "scrivere un'assegnazione del " + data(*nuove.begin()) : "scrivere un'assegnazione per ogni giorno, " + quando_c_e(turno, nuove) + ",");
        return t + " per il turno " + turno + " (assegnazioni.json: kzero esporta, la modifica, kzero richiudi)";
    }
    void assegna(const std::string& chiave, const std::string& cosa, const Code& turno, Day d, const std::string& coda = std::string()) {
        metti(passi_, chiave, d, [this, cosa, turno, coda](const std::set<Day>& v) { return (cosa.empty() ? "" : cosa + ": ") + assegnazioni(turno, v) + coda; });
    }
    void libera_la_persona(const Code& turno, Day d) { assegna("persona|" + turno, "liberare la persona dal turno " + turno, turno, d, ", con un'altra persona"); }
    void libera_il_mezzo(const Code& turno, const Code& mezzo, Day d) {
        const std::string cosa = "liberare il mezzo " + mezzo + " dal turno " + turno;
        if (assegnazione(turno, d, true)) assegna("mezzo|" + turno + "|" + mezzo, cosa, turno, d);
        else sul_turno(turno, cosa, d, {"mezzo: da assegnare"});
    }
    void cambia_chi(const Code& turno, Day d) {
        metti(passi_, "chi|" + turno, d, [this, turno](const std::set<Day>& v) {
            return "cambiare chi fa il turno " + turno + ", o il suo mezzo, " + (v.size() == 1 ? "quel giorno: " : "in quei giorni: ") + assegnazioni(turno, v);
        });
    }
    // Il turno cambiato mentre la corsa era ferma: si toglie la versione scritta solo per quei giorni; se vale anche altri giorni, si toglie l'altra cosa.
    void svuota(const Code& turno, const Giro& g) {
        da_svuotare_[turno][g.giorno].insert(g.elemento);
        metti(passi_, "svuota|" + turno, g.giorno, [this, turno](const std::set<Day>&) { return svuotare(turno); });
    }
    // Le righe che tolgono dal turno, quel giorno, quello che sta alla stessa ora delle corse che devono tornare.
    std::vector<std::string> l_altra_cosa(const Code& turno, Day d) const {
        std::vector<std::string> righe;
        const auto t = da_svuotare_.find(turno);
        const kzero::Shift* s = piano_.index().shift(turno);
        const kzero::ShiftVersion* v = t == da_svuotare_.end() || !t->second.count(d) || !s ? nullptr : piano_.version_on(*s, d);
        for (std::size_t k = 0; v && k < v->items.size(); ++k) {
            const std::set<Code>& corse = t->second.at(d);
            const kzero::ShiftItem& i = v->items[k];
            const turni::Orari o = turni::orari_di(i, piano_.index());
            if ((i.is_trip && corse.count(i.trip.trip.code)) || !o.inizio || !o.fine || !piano_.item_on(i, d)) continue;
            if (std::any_of(corse.begin(), corse.end(), [&](const Code& c) {
                    const kzero::Trip* x = piano_.index().trip(c);
                    return x && *o.inizio < x->passages.back().time && x->passages.front().time < *o.fine;
                }))
                righe.push_back("togli: " + turni::come_si_indica(v->items, k, piano_.index()));
        }
        return righe;
    }
    std::string svuotare(const Code& turno) const {
        const std::map<Day, std::set<Code>>& giorni = da_svuotare_.at(turno);
        const kzero::Shift* s = piano_.index().shift(turno);
        std::vector<std::string> t;
        std::set<Day> tolti;
        for (const auto& [numero, suoi] : s ? turno_giorni::per_versione(piano_, *s) : std::map<int, std::set<Day>>()) {
            const auto v = std::find_if(s->versions.begin(), s->versions.end(), [n = numero](const kzero::ShiftVersion& x) { return x.number == n; });
            if (!v->born_from || s->versions.size() < 2 || !std::all_of(suoi.begin(), suoi.end(), [&](Day d) { return giorni.count(d) > 0; })) continue;
            t.push_back("togliere la versione " + std::to_string(numero) + " del turno " + turno + ", scritta per " + (suoi.size() == 1 ? "quel giorno" : "quei giorni") + ": kzero togli-turno --turno " + turno +
                        " --versione " + std::to_string(numero));
            tolti.insert(suoi.begin(), suoi.end());
        }
        turno_giorni::RighePerGiorno righe;
        for (const auto& x : giorni)
            if (!tolti.count(x.first)) righe[x.first] = l_altra_cosa(turno, x.first);
        if (const std::string comandi = turno_giorni::cambia(piano_, turno, righe); !comandi.empty()) t.push_back("togliere l'altra cosa dal turno: " + comandi);
        return t.empty() ? "togliere l'altra cosa dal turno " + turno : elenco(t, "; ");
    }
    // La corsa in due turni: resta a uno solo. Si toglie da quello che ha il posto occupato, se si puo' (forse l'hanno gia' data a un altro, e non l'hanno tolta dal suo); se no dall'altro. Quelli da
    // cui si toglie non hanno altro da fare.
    std::set<Code> in_un_turno_solo(const Trattenuta& t) {
        const Giro& g = t.giro;
        std::map<Code, std::vector<Occupato>> da;
        for (const Problem& p : t.errori)
            if (p.check == kzero::Check::PersonOverlap || p.check == kzero::Check::VehicleOverlap)
                for (const auto& [suo, chi, prima] : {std::make_tuple(valore(p, "turno"), valore(p, "altro"), p.variant ? 1 : 0), std::make_tuple(valore(p, "altro"), valore(p, "turno"), 0)})
                    if (ha_la_corsa(suo, g)) da[suo].push_back({chi, g.giorno - prima, p.check == kzero::Check::PersonOverlap});
        std::set<Code> via;
        for (const Problem& p : t.errori) {
            if (p.check != kzero::Check::TripInTwoShifts) continue;
            const Code turno = valore(p, "turno"), altro = valore(p, "altro");
            if (via.count(turno) || via.count(altro)) continue;
            const auto si_puo = [&](const Code& x) { return !per_toglierla(x, g.giorno, {g.elemento}).empty() && basta_toglierle(x, g.giorno, {g.elemento}, da[x]); };
            Code da_chi;
            for (const bool occupato : {true, false})
                for (const Code& x : {turno, altro})
                    if (da_chi.empty() && da[x].empty() != occupato && si_puo(x)) da_chi = x;
            const Code resta = da_chi == turno ? altro : turno;
            if (da_chi.empty()) {
                const std::string cosa = "lasciare la corsa " + g.corsa + " in un turno solo, " + turno + " o " + altro + ": l'altro ha solo lei, e si toglie (kzero togli-turno)";
                metti(passi_, "due|" + turno + "|" + altro, g.giorno, [cosa](const std::set<Day>&) { return cosa; });
                continue;
            }
            sul_turno(da_chi, "lasciare la corsa " + g.corsa + " solo nel turno " + resta, g.giorno, per_toglierla(da_chi, g.giorno, {g.elemento}));
            via.insert(da_chi);
        }
        return via;
    }
    // Le righe che tolgono quelle corse dal turno, quel giorno; nessuna se il turno resterebbe vuoto (kzero si rifiuta) o se non le ha.
    std::vector<std::string> per_toglierla(const Code& turno, Day d, const std::set<Code>& corse) const {
        const kzero::Shift* s = piano_.index().shift(turno);
        const kzero::ShiftVersion* v = s ? piano_.version_on(*s, d) : nullptr;
        if (!v) return {};
        const std::vector<std::string> r = righe_per_togliere(*v, corse, piano_.index());
        const auto tolte = std::count_if(r.begin(), r.end(), [](const std::string& x) { return x.rfind("togli: ", 0) == 0; });
        return static_cast<std::size_t>(tolte) == v->items.size() ? std::vector<std::string>() : r;
    }
    // Un turno che sceglie chi legge: la corsa che nessuno fa, o il pezzo che manca.
    void in_un_turno(const Giro& g, const std::vector<kzero::ShiftTrip>& pezzi) {
        uno(mancano_, g.corsa);
        for (const kzero::ShiftTrip& x : pezzi) uno(altrove_[g.giorno], "aggiungi " + turni::riga_della_corsa(x));
        metti(passi_, "in un turno", g.giorno, [this](const std::set<Day>&) {
            return std::string("mettere in un turno ") + (mancano_.size() == 1 ? "la corsa " : "le corse ") + elenco(mancano_) + ": " + un_altro(altrove_, mancano_);
        });
    }
    std::string un_altro(const turno_giorni::RighePerGiorno& righe, const std::vector<Code>& corse) const {
        std::set<Day> tutti;
        for (const Code& c : corse)
            if (const LineTrip* t = p_.line_register.trip(c); t && !righe.empty()) {
                const kzero::LineDays regola(*t, piano_.index());
                for (Day d = righe.begin()->first; d <= righe.rbegin()->first; ++d)
                    if (regola.on(d).would_run()) tutti.insert(d);
            }
        for (const auto& x : righe) tutti.insert(x.first);
        return turno_giorni::cambia_un_altro(righe, tutti) + (corse.size() > 1 ? "; se vanno in turni diversi, un comando per turno" : "");
    }
    // I pezzi della corsa che nessun turno ha, quel giorno, dal piano: con l'ora, se il luogo si passa due volte.
    std::vector<kzero::ShiftTrip> buchi(const Giro& g) const {
        const kzero::Trip* corsa = piano_.index().trip(g.elemento);
        std::vector<std::pair<std::size_t, std::size_t>> pezzi;
        for (const kzero::ShiftDay& sd : piano_.day(g.giorno))
            if (sd.shift->role == kzero::ShiftRole::Driver)
                for (const kzero::PlannedItem& i : sd.items)
                    if (corsa && i.trip == corsa) pezzi.push_back({i.from, i.to});
        std::sort(pezzi.begin(), pezzi.end());
        std::vector<kzero::ShiftTrip> out;
        const auto punto = [&](std::size_t k) {
            kzero::TripPoint x;
            x.place.code = corsa->passages[k].place.code;
            if (std::count_if(corsa->passages.begin(), corsa->passages.end(), [&](const auto& y) { return y.place.code == x.place.code; }) > 1) x.time = corsa->passages[k].time;
            return x;
        };
        const auto manca = [&](std::size_t da, std::size_t a) {
            kzero::ShiftTrip x;
            x.trip.code = g.elemento;
            x.from = punto(da);
            x.to = punto(a);
            out.push_back(x);
        };
        std::size_t fin_qui = 0;
        for (const auto& [da, a] : pezzi) {
            if (da > fin_qui) manca(fin_qui, da);
            fin_qui = std::max(fin_qui, a);
        }
        if (corsa && fin_qui + 1 < corsa->passages.size()) manca(fin_qui, corsa->passages.size() - 1);
        return out;
    }

    // --- Oppure: la corsa a un altro turno (1)

    void cedi(const Code& turno, const Giro& g, const std::optional<Occupato>& da = std::nullopt) {   // senza "da": alla stessa ora il turno ha un'altra cosa
        Ceduta& c = cedute_[turno];
        uno(c.corse, g.corsa);
        c.giorni[g.giorno].insert(g.elemento);
        std::vector<Occupato>& suoi = c.da[g.giorno];
        if (da) suoi.push_back(*da);
        metti(passi_, "cedi|" + turno, g.giorno, [this, turno](const std::set<Day>&) { return cedere(turno); }, 1);
    }
    // Senza quelle corse il turno lascia libero il posto a chi lo occupa? Un turno senza corse annullate tiene la persona e il mezzo dalla prima all'ultima cosa: se ha qualcosa prima e qualcosa
    // dopo, togliergli la corsa in mezzo non basta (K-CTR-063, 064).
    bool basta_toglierle(const Code& turno, Day d, const std::set<Code>& corse, const std::vector<Occupato>& da) const {
        kzero::ShiftDay senza;
        if (!piano_.what_it_does(*piano_.index().shift(turno), d, senza)) return false;
        senza.items.erase(std::remove_if(senza.items.begin(), senza.items.end(),
                                         [&](const kzero::PlannedItem& i) {
                                             const auto& serve = i.item->activity.serves;
                                             return i.trip ? corse.count(i.trip->code) > 0 : !serve.empty() && std::all_of(serve.begin(), serve.end(), [&](const kzero::Ref& x) { return corse.count(x.code) > 0; });
                                         }),
                          senza.items.end());
        return std::none_of(da.begin(), da.end(), [&](const Occupato& o) {
            kzero::ShiftDay altro;
            const kzero::Shift* s = piano_.index().shift(o.turno);
            if (!s || !piano_.what_it_does(*s, o.giorno, altro)) return false;
            for (const kzero::Span& a : kzero::real_spans(senza, !o.persona))
                for (const kzero::Span& b : kzero::real_spans(altro, !o.persona))
                    if (kzero::absolute(d, a.start) < kzero::absolute(o.giorno, b.end) && kzero::absolute(o.giorno, b.start) < kzero::absolute(d, a.end)) return true;
            return false;
        });
    }
    // Le corse dello stesso turno insieme, giorno per giorno con il codice che hanno quel giorno. Dove dare via la corsa non si puo' (il turno resterebbe vuoto, e kzero si rifiuta) o non basta, si
    // cambia il mezzo del turno, o chi lo fa: la strada arriva sempre in fondo.
    std::string cedere(const Code& turno) const {
        const Ceduta& c = cedute_.at(turno);
        const bool una = c.corse.size() == 1;
        const std::string quali = std::string(una ? "la corsa " : "le corse ") + elenco(c.corse);
        turno_giorni::RighePerGiorno via, altrove;
        std::set<Day> vuoto, non_basta;
        for (const auto& [d, corse] : c.giorni) {
            const std::vector<std::string> r = per_toglierla(turno, d, corse);
            if (r.empty()) {
                vuoto.insert(d);
            } else if (!basta_toglierle(turno, d, corse, c.da.at(d))) {
                non_basta.insert(d);
            } else {
                via[d] = r;
                for (const kzero::ShiftItem& i : piano_.version_on(*piano_.index().shift(turno), d)->items)
                    if (i.is_trip && corse.count(i.trip.trip.code)) altrove[d].push_back("aggiungi " + turni::riga_della_corsa(i.trip));
            }
        }
        // Il turno si cambia con un comando dopo l'altro, tutti insieme: due liste separate non saprebbero quando un giorno e' l'ultimo di una versione.
        turno_giorni::RighePerGiorno righe = via;
        std::set<Day> altro_mezzo, mezzo_a_mano, altra_persona;
        for (const std::set<Day>* g : {&vuoto, &non_basta})
            for (Day d : *g)
                for (const Occupato& o : c.da.at(d)) {
                    (o.persona ? altra_persona : assegnazione(turno, d, true) ? mezzo_a_mano : altro_mezzo).insert(d);
                }
        for (Day d : altro_mezzo) righe[d] = {"mezzo: ..."};
        std::set<Day> anche_l_altra;   // la corsa resta al turno: quello che ha alla stessa ora va tolto lo stesso
        for (const std::set<Day>* g : {&vuoto, &non_basta})
            for (Day d : *g)
                for (const std::string& r : l_altra_cosa(turno, d)) {
                    righe[d].push_back(r);
                    anche_l_altra.insert(d);
                }
        const auto perche = [&](const std::set<Day>& g, const char* cosa) {   // perche' dare via la corsa non si puo', o non basta
            std::string x;
            for (const bool resta_vuoto : {true, false}) {
                std::set<Day> suoi;
                std::set_intersection(g.begin(), g.end(), (resta_vuoto ? vuoto : non_basta).begin(), (resta_vuoto ? vuoto : non_basta).end(), std::inserter(suoi, suoi.end()));
                if (suoi.empty()) continue;
                const std::string quando = suoi.size() == 1 ? "quel giorno" : "in quei giorni";
                x += resta_vuoto ? ", che " + quando + " ha solo " + quali : " (" + quando + " non basta togliergli " + quali + ": " + cosa + " gli serve anche prima e dopo)";
            }
            return x;
        };
        const std::string comandi = turno_giorni::cambia(piano_, turno, righe), un_mezzo = "un altro mezzo al turno " + turno + perche(altro_mezzo, "il mezzo");
        std::vector<std::string> t, resta;   // dove la corsa resta al suo turno
        if (!altro_mezzo.empty()) resta.push_back("dare " + un_mezzo);
        if (!anche_l_altra.empty()) resta.push_back("togliere l'altra cosa dal turno " + turno);
        if (!via.empty())
            t.push_back("dare " + quali + " a un altro turno" + (resta.empty() ? "" : ", e " + elenco(resta)) + ": prima " +
                        (resta.empty() ? (una ? "toglierla dal turno " : "toglierle dal turno ") : "cambiare il turno ") + turno + " (" + comandi + "), poi " + (una ? "metterla" : "metterle") +
                        " nell'altro (" + un_altro(altrove, c.corse) + ")");
        else if (!resta.empty())
            t.push_back(elenco(resta) + ": " + comandi);
        if (!mezzo_a_mano.empty()) t.push_back("dare un altro mezzo al turno " + turno + perche(mezzo_a_mano, "il mezzo") + ": " + assegnazioni(turno, mezzo_a_mano));
        if (!altra_persona.empty()) t.push_back("dare un'altra persona al turno " + turno + perche(altra_persona, "la persona") + ": " + assegnazioni(turno, altra_persona));
        std::string testo;
        for (const std::string& x : t) testo += (testo.empty() ? "oppure " : "; e ") + x;
        return testo;
    }

    const Lettura& l_;
    const kzero::Package& p_;
    kzero::Planner piano_;
    Visibilita vista_;
    motivi::Motivo motivo_;
    Presentatore pr_;
    std::vector<Voce> passi_;
    std::map<Code, SulTurno> turni_;
    std::map<Code, std::map<Day, std::set<Code>>> da_svuotare_;
    turno_giorni::RighePerGiorno altrove_;
    std::vector<Code> mancano_;
    std::map<Code, Ceduta> cedute_;
};

Json elementi_json(const Allarme& a) {
    Json v = Json::array();
    for (const Pezzo& x : a.elementi) v.push_back({{"elemento", x.elemento}, {"ora", kzero::text_from_minutes(x.ora)}, {"giorni", giorni_json(x.giorni)}});
    return v;
}
Json parte_json(const std::optional<Parte>& p) { return p ? Json{{"giorni", giorni_json(p->giorni)}, {"perche", p->perche}} : Json(nullptr); }
// "la corsa CL-000003 \"Delle 9\" delle 09:00"; se in quei giorni l'ora o il codice cambiano, ognuna con i suoi.
std::string corsa_testo(const Allarme& a) {
    std::string t = "la corsa " + a.corsa + (a.nome.empty() ? "" : " \"" + a.nome + "\"");
    if (a.elementi.size() == 1) return t + " delle " + kzero::text_from_minutes(a.elementi.front().ora);
    for (std::size_t k = 0; k < a.elementi.size(); ++k)
        t += std::string(k == 0 ? " " : k + 1 == a.elementi.size() ? " e " : ", ") + "delle " + kzero::text_from_minutes(a.elementi[k].ora) + " (" + a.elementi[k].elemento + ", " + a.elementi[k].quando + ")";
    return t;
}

}  // namespace

DaFare da_fare(const Esito& e, const Lettura& nuova, Day oggi, const Visibilita& vista) {
    DaFare out;
    if (e.trattenute.empty() && e.passate.empty() && (e.tornate.empty() || nuova.pacchetto.shifts.empty())) return out;
    Passi passi(nuova, vista);
    const kzero::Index idx(nuova.pacchetto);
    std::vector<std::vector<Voce>> ferme, tornate, passate;   // perche', allarme per allarme
    const auto nella = [&](std::vector<Allarme>& v, std::vector<std::vector<Voce>>& a, std::vector<std::vector<Voce>>& b, const Giro& g) {
        std::size_t k = static_cast<std::size_t>(std::find_if(v.begin(), v.end(), [&](const Allarme& x) { return x.corsa == g.corsa; }) - v.begin());
        if (k == v.size()) {
            v.push_back({});
            v.back().corsa = g.corsa;
            if (const LineTrip* t = nuova.pacchetto.line_register.trip(g.corsa)) v.back().nome = t->name;
        }
        a.resize(v.size());
        b.resize(v.size());
        Allarme& x = v[k];
        x.giorni.insert(g.giorno);
        auto p = std::find_if(x.elementi.begin(), x.elementi.end(), [&](const Pezzo& y) { return y.elemento == g.elemento && y.ora == g.ora; });
        if (p == x.elementi.end()) p = x.elementi.insert(x.elementi.end(), {g.elemento, g.ora, {}, ""});
        p->giorni.insert(g.giorno);
        return k;
    };
    const auto parte = [](std::optional<Parte>& p, Day d) {
        if (!p) p.emplace();
        p->giorni.insert(d);
    };
    std::set<std::pair<Code, Day>> da_rimettere;
    for (const Trattenuta& t : e.trattenute) {
        const std::size_t k = nella(out.allarmi, ferme, tornate, t.giro);
        parte(out.allarmi[k].ferma, t.giro.giorno);
        passi.ferma(ferme[k], t, true);
        const LineTrip* corsa = nuova.pacchetto.line_register.trip(t.giro.corsa);
        if (const kzero::LineInterruption* i = corsa ? interruzione_di(*corsa, t.giro.giorno) : nullptr) da_rimettere.insert({t.giro.corsa, i->from});
    }
    for (const auto& [corsa, dal] : da_rimettere) passi.rimetti(corsa, dal);
    // Tornata, ma nessuno la fa: solo i giorni da --data in poi, e solo se il pacchetto ha dei turni (come K-CTR-080).
    if (!nuova.pacchetto.shifts.empty()) {
        std::vector<kzero::ShiftDay> piano;
        Day del = 0;
        for (const Giro& g : e.tornate) {
            if (g.giorno < oggi) continue;
            if (piano.empty() || del != g.giorno) piano = passi.piano().day(del = g.giorno);
            std::vector<Voce> v;
            if (!passi.scoperta(v, g, piano)) continue;
            const std::size_t k = nella(out.allarmi, ferme, tornate, g);
            parte(out.allarmi[k].tornata, g.giorno);
            for (Voce& x : v) metti(tornate[k], x.chiave, g.giorno, std::move(x.testo));
        }
    }
    std::vector<std::vector<Voce>> niente;
    for (const Trattenuta& t : e.passate) {
        const std::size_t k = nella(out.passate, passate, niente, t.giro);
        parte(out.passate[k].ferma, t.giro.giorno);
        passi.ferma(passate[k], t, false);
    }
    const auto a_parole = [&](std::vector<Allarme>& v, std::vector<std::vector<Voce>>& a, std::vector<std::vector<Voce>>& b) {
        for (std::size_t k = 0; k < v.size(); ++k) {
            Allarme& x = v[k];
            const LineTrip& corsa = *nuova.pacchetto.line_register.trip(x.corsa);
            const auto quando = [&](const std::set<Day>& g) { return quando_testo(g, corsa, idx); };
            x.quando = quando(x.giorni);
            for (Pezzo& p : x.elementi) p.quando = quando(p.giorni);
            if (x.ferma) {
                x.ferma->quando = quando(x.ferma->giorni);
                x.ferma->perche = dette(a[k]);
            }
            if (x.tornata) {
                x.tornata->quando = quando(x.tornata->giorni);
                for (const Voce& y : b[k]) x.tornata->perche.push_back(y.testo(y.giorni) + (y.giorni == x.giorni ? "" : ", " + quando(y.giorni)));   // se non valgono per tutti, i giorni si dicono
            }
        }
    };
    a_parole(out.allarmi, ferme, tornate);
    a_parole(out.passate, passate, niente);
    out.passi = passi.passi();
    return out;
}

namespace {

// Chi fa le corse di quelle linee, giorno per giorno: nel file, quindi anche con un calendario scritto a mano.
class ChiLeFa {
public:
    ChiLeFa(const Lettura& l, const std::set<Code>& linee) : piano_(l.pacchetto) {
        for (const LineTrip& t : l.pacchetto.line_register.trips) {
            if (!linee.count(t.code)) continue;
            for (const kzero::LineTripVersion& v : t.versions) corse_.push_back({t.code, piano_.index().trip(v.trip)});
            for (const kzero::LineDeviation& d : t.deviations) corse_.push_back({t.code, piano_.index().trip(d.trip)});
        }
        corse_.erase(std::remove_if(corse_.begin(), corse_.end(), [](const auto& c) { return !c.second || c.second->passages.empty(); }), corse_.end());
        for (const kzero::Shift& s : l.pacchetto.shifts)
            if (std::any_of(corse_.begin(), corse_.end(), [&](const auto& c) { return kzero::shift_uses_trip(s, c.second->code); })) loro_.insert(&s);
    }
    // Le corse che quel giorno girano, e quelle che nessuno fa: nessun turno, o il turno scoperto o senza mezzo.
    std::pair<std::vector<Giro>, std::set<Code>> il(Day d) const {
        std::pair<std::vector<Giro>, std::set<Code>> out;
        for (const auto& [linea, t] : corse_)
            if (piano_.days().active(t->calendar.code, d)) {
                const kzero::Passage& p = t->passages.front();
                out.first.push_back({linea, t->code, d, p.departure.value_or(p.time)});
            }
        if (out.first.empty()) return out;
        const std::vector<kzero::ShiftDay> piano = piano_.day(d, piano_.cancelled().none() ? &loro_ : nullptr);   // con delle annullate l'orario "dopo" guarda tutti gli altri turni
        for (const Giro& g : out.first) {
            bool qualcuno = false, manca = false;
            for (const kzero::ShiftDay& sd : piano)
                if (sd.shift->role == kzero::ShiftRole::Driver && std::any_of(sd.items.begin(), sd.items.end(), [&](const kzero::PlannedItem& i) { return i.trip && i.trip->code == g.elemento && i.real(); })) {
                    qualcuno = true;
                    manca = manca || (sd.person_verified && !sd.person) || (sd.vehicle_verified && !sd.vehicle);
                }
            if (!qualcuno || manca) out.second.insert(g.elemento);
        }
        return out;
    }

private:
    kzero::Planner piano_;
    std::vector<std::pair<Code, const kzero::Trip*>> corse_;
    std::set<const kzero::Shift*> loro_;
};

}  // namespace

DaFare nessuno_le_fa(const Lettura& prima, const Lettura& dopo, const std::set<Code>& linee, Day oggi, const Visibilita& vista) {
    DaFare out;
    if (linee.empty() || dopo.pacchetto.shifts.empty()) return out;
    const ChiLeFa a(prima, linee), b(dopo, linee);
    const kzero::DateRange periodo = dopo.pacchetto.manifest.period;
    Esito e;
    for (Day d = std::max(oggi, periodo.from); d <= periodo.to; ++d) {
        const auto adesso = b.il(d);
        if (adesso.second.empty()) continue;
        const auto era = a.il(d);
        for (const Giro& g : adesso.first) {
            if (!adesso.second.count(g.elemento)) continue;
            // Anche prima, quel giorno, la corsa girava e non la faceva nessuno: non l'ha fatto questo comando.
            if (std::any_of(era.first.begin(), era.first.end(), [&](const Giro& x) { return x.corsa == g.corsa && era.second.count(x.elemento); })) continue;
            e.tornate.push_back(g);
        }
    }
    if (e.tornate.empty()) return out;
    out = da_fare(e, dopo, oggi, vista);
    out.per_un_cambio = true;
    return out;
}

Json allarmi_json(const DaFare& d) {
    Json v = Json::array();
    for (const Allarme& a : d.allarmi)
        v.push_back({{"corsa", a.corsa}, {"nome", a.nome.empty() ? Json(nullptr) : Json(a.nome)}, {"giorni", giorni_json(a.giorni)}, {"elementi", elementi_json(a)}, {"da_riorganizzare", parte_json(a.ferma)},
                     {"tornata_senza_nessuno", parte_json(a.tornata)}});
    return v;
}
Json passate_json(const DaFare& d) {
    Json v = Json::array();
    for (const Allarme& a : d.passate)
        v.push_back({{"corsa", a.corsa}, {"nome", a.nome.empty() ? Json(nullptr) : Json(a.nome)}, {"giorni", giorni_json(a.giorni)}, {"elementi", elementi_json(a)}, {"perche", a.ferma->perche}});
    return v;
}

std::string allarmi_testo(const DaFare& d) {
    std::string t;
    const auto perche = [](const Parte& p) {
        std::string x;
        for (const std::string& y : p.perche) x += (x.empty() ? "" : "; ") + y;
        return x;
    };
    for (const Allarme& a : d.allarmi) {
        t += "ATTENZIONE: " + corsa_testo(a) + " SI DEVE FARE e nessuno la fa, " + a.quando + ".\n";
        if (a.ferma) t += "  Resta ferma, DA RIORGANIZZARE" + (a.tornata ? ", " + a.ferma->quando : "") + ": " + perche(*a.ferma) + ".\n";
        if (a.tornata) t += (d.per_un_cambio ? "  Perche': " : "  E' tornata, ma ") + perche(*a.tornata) + ".\n";
    }
    if (!d.passi.empty()) t += "COME FARE, in ordine:\n";
    for (std::size_t k = 0; k < d.passi.size(); ++k) t += "  " + std::to_string(k + 1) + ". " + d.passi[k] + ".\n";
    return t;
}
std::string passate_testo(const DaFare& d) {
    std::string t;
    for (const Allarme& a : d.passate) {
        std::string x;
        for (const std::string& y : a.ferma->perche) x += (x.empty() ? "" : "; ") + y;
        t += "Resta annullata, com'era, " + corsa_testo(a) + ", " + a.quando + ": " + (a.giorni.size() == 1 ? "e' un giorno gia' passato" : "sono giorni gia' passati") + ", e non puo' tornare. Il suo posto: " + x + ".\n";
    }
    return t;
}

}  // namespace kzero::api::ritorni
