// K-Zero API - gli orari attorno alla corsa (vedi orari_attorno.hpp).
#include "orari_attorno.hpp"

#include <algorithm>
#include <functional>
#include <memory>
#include <tuple>

#include "giorni.hpp"
#include "giorni_corse.hpp"
#include "pacchetto.hpp"
#include "salti_mezzo.hpp"
#include "segni_corse.hpp"
#include "strade_turni.hpp"
#include "turni.hpp"
#include "turni_righe.hpp"
#include "turni_scrittura.hpp"
#include "turni_storia.hpp"
#include "turno_giorni.hpp"

namespace kzero::api::attorno {

namespace {

using kzero::Code;
using kzero::Day;
using kzero::Minutes;
using kzero::Shift;
using kzero::ShiftDay;
using kzero::ShiftItem;
using kzero::ShiftVersion;
using kzero::text_from_minutes;
using Cambio = seguono::Cambio;

std::string dalle_alle(const Ore& o) { return text_from_minutes(o.first) + "-" + text_from_minutes(o.second); }
std::string minuti(int n) { return std::to_string(n) + (n == 1 ? " minuto" : " minuti"); }
bool c_e(const std::vector<kzero::Ref>& v, const Code& c) {
    return std::any_of(v.begin(), v.end(), [&](const kzero::Ref& r) { return r.code == c; });
}

// Una cosa vera del turno in un giorno.
struct Cosa {
    std::size_t k = 0;                 // il posto nella versione del turno
    const ShiftItem* item = nullptr;
    bool corsa = false;
    bool attesa = false, pausa = false, riserva = false;   // si adatta alla corsa; interruzione; disponibilita' o reperibilita' senza il mezzo: non si sposta
    bool mezzo = true;
    Minutes dalle = 0, alle = 0, parte = 0;                 // parte: la partenza dal primo passaggio del pezzo
    Code da, a;
    Ore ore() const { return {dalle, alle}; }
    Code codice() const { return corsa ? item->trip.trip.code : item->activity.type.code; }
    std::string parole() const { return corsa ? "la corsa " + codice() + " (" + dalle_alle(ore()) + ")" : "l'attivita' " + codice() + " " + dalle_alle(ore()); }
};
using Lista = std::vector<Cosa>;
bool prima_di(const Cosa& a, const Cosa& b) { return std::tie(a.dalle, a.alle) < std::tie(b.dalle, b.alle); }
bool sopra(const Cosa& a, const Cosa& b) { return a.dalle < b.alle && b.dalle < a.alle; }

// Quello che fa il turno in un giorno, con quella versione. Vuoto: il turno non c'e', o e' di un'altra versione.
struct Giornata {
    Lista cose;
    std::set<std::size_t> ci_sono;     // anche le cose annullate
    std::optional<Ore> turno;
};
Giornata giornata(const kzero::Planner& piano, const Shift& s, const ShiftVersion& v, Day d) {
    Giornata g;
    ShiftDay sd;
    if (!piano.what_it_does(s, d, sd) || sd.version != &v) return g;
    const kzero::CompanySettings* az = piano.index().settings(s.company.code);
    g.turno = Ore{sd.start, sd.end};
    for (const kzero::PlannedItem& i : sd.items) {
        Cosa c;
        c.k = static_cast<std::size_t>(i.item - v.items.data());
        g.ci_sono.insert(c.k);
        if (!i.real()) continue;
        c.item = i.item;
        c.corsa = i.item->is_trip;
        c.mezzo = i.uses_vehicle;
        c.dalle = c.parte = i.start;
        c.alle = i.end;
        c.da = kzero::start_place(i);
        c.a = kzero::end_place(i);
        if (c.corsa) c.parte = i.trip->passages[i.from].leaves();
        else if (const kzero::ActivityType* t = az ? kzero::CompanySettings::find_in(az->activities, i.item->activity.type.code) : nullptr) {
            c.pausa = t->time && *t->time == kzero::TimeCategory::Break;
            c.riserva = !t->uses_vehicle && t->time && (*t->time == kzero::TimeCategory::Availability || *t->time == kzero::TimeCategory::OnCall);
            c.attesa = t->adapts && !c.pausa && !c.riserva;
        }
        g.cose.push_back(std::move(c));
    }
    std::stable_sort(g.cose.begin(), g.cose.end(), prima_di);
    return g;
}

// Che cosa c'e' attorno a una corsa: i minuti (le attese non contano: sono minuti che restano), quello che le sta sopra, se il mezzo e' dove deve.
struct Intorno {
    std::optional<int> margine, dopo;          // prima della partenza; fino alla cosa dopo
    const Cosa *precede = nullptr, *segue = nullptr;
    bool salto_prima = false, salto_dopo = false;
    std::string da_dove, verso_dove;           // i luoghi del salto
    std::vector<const Cosa*> si_accavalla;
};
Intorno intorno(const Lista& v, std::size_t t, const Shift& s, const kzero::Index& idx) {
    Intorno x;
    const Cosa& c = v[t];
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i == t) continue;
        if (sopra(v[i], c)) x.si_accavalla.push_back(&v[i]);
        if (v[i].attesa) continue;
        const bool prima = i < t;
        if (prima && (!x.precede || v[i].alle >= x.precede->alle)) x.precede = &v[i];
        if (!prima && !x.segue) x.segue = &v[i];
    }
    if (x.precede) x.margine = c.parte - x.precede->alle;
    if (x.segue) x.dopo = x.segue->dalle - c.alle;
    if (s.role != kzero::ShiftRole::Driver) return x;   // un assistente non porta il mezzo
    const kzero::CompanySettings* az = idx.settings(s.company.code);
    // Solo tra due cose del turno: dove il mezzo e' all'inizio e alla fine dipende anche dagli altri turni che lo usano quel giorno, e lo dice K-CTR-256 (comando_linee.cpp).
    Code qui, poi;
    for (std::size_t i = 0; i < t; ++i)
        if (v[i].mezzo) qui = v[i].a;
    for (std::size_t i = v.size(); i-- > t + 1;)
        if (v[i].mezzo) poi = v[i].da;
    x.salto_prima = !qui.empty() && !kzero::same_place(qui, c.da, az, az, idx);
    x.salto_dopo = !poi.empty() && !kzero::same_place(c.a, poi, az, az, idx);
    x.da_dove = qui;
    x.verso_dove = poi;
    return x;
}

// Le ore nuove di alcune cose del turno: il posto nella versione -> le ore (vuote: quei giorni non c'e').
using Mosse = std::map<std::size_t, std::optional<Ore>>;
Lista con(const Lista& v, const Mosse& m) {
    Lista w;
    for (Cosa c : v) {
        if (const auto i = m.find(c.k); i != m.end() && !c.corsa) {
            if (!i->second) continue;
            std::tie(c.dalle, c.alle) = *i->second;
            c.parte = c.dalle;
        }
        w.push_back(std::move(c));
    }
    std::stable_sort(w.begin(), w.end(), prima_di);
    return w;
}

// Le cose prima (o dopo) una corsa, che si spostano una dopo l'altra. Dopo la corsa e' tutto uguale con l'orologio al contrario: le ore si leggono e si scrivono con il segno cambiato.
struct Passo {
    const Cosa* cosa = nullptr;
    Minutes dalle = 0, alle = 0;       // nuove, nel verso della lista
    bool via = false;
};
class Fila {
public:
    // v: nell'ordine in cui il turno le fa. indietro: le cose prima della corsa; se no quelle dopo.
    Fila(std::vector<const Cosa*> v, bool indietro) : indietro_(indietro) {
        if (!indietro) std::reverse(v.begin(), v.end());
        for (const Cosa* c : v) passi_.push_back({c, dalle(*c), alle(*c), false});
    }
    std::vector<Passo>& passi() { return passi_; }
    Minutes nel_verso(Minutes m) const { return indietro_ ? m : -m; }
    Minutes dalle(const Cosa& c) const { return indietro_ ? c.dalle : -c.alle; }
    Minutes alle(const Cosa& c) const { return indietro_ ? c.alle : -c.dalle; }

    // Il passo i e' gia' spostato: quelli prima lo seguono se erano attaccati (stessa durata), o se adesso si toccano e solo di quanto serve. fermi: non si toccano (li ha scritti una persona).
    bool segui(std::size_t i, const std::set<std::size_t>& fermi, std::string& perche) {
        for (; i > 0; --i) {
            Passo &x = passi_[i], &y = passi_[i - 1];
            const bool attaccata = alle(*y.cosa) == dalle(*x.cosa), toccata = y.alle > x.dalle;
            if (!attaccata && !toccata) return true;
            if (fermi.count(y.cosa->k)) return true;
            if (y.cosa->corsa || y.cosa->riserva) {
                if (!toccata) return true;
                perche = x.cosa->pausa          ? "la " + x.cosa->codice() + " " + dalle_alle(x.cosa->ore()) + " si accorcerebbe"
                         : y.cosa->corsa        ? "andrebbe spostata un'altra corsa (" + y.cosa->codice() + " " + dalle_alle(y.cosa->ore()) + ")"
                                                : "andrebbe spostata la " + y.cosa->codice() + " " + dalle_alle(y.cosa->ore());
                return false;
            }
            const Minutes durata = y.alle - y.dalle;
            if (y.cosa->attesa && i > 1 && passi_[i - 2].cosa->corsa && alle(*passi_[i - 2].cosa) == dalle(*y.cosa)) {   // un'attesa attaccata alla corsa che ha prima: si accorcia
                y.alle = x.dalle;
                if (y.alle <= y.dalle) {
                    y.via = true;
                    if (passi_[i - 2].alle > x.dalle) {
                        perche = "andrebbe spostata un'altra corsa (" + passi_[i - 2].cosa->codice() + " " + dalle_alle(passi_[i - 2].cosa->ore()) + ")";
                        return false;
                    }
                }
                return true;
            }
            y.alle = x.dalle;
            y.dalle = y.alle - durata;
            if (indietro_ && y.dalle < 0) {
                perche = "il turno comincerebbe il giorno prima";
                return false;
            }
        }
        return true;
    }
    void mosse(Mosse& m) const {
        for (const Passo& p : passi_) {
            const Ore o = indietro_ ? Ore{p.dalle, p.alle} : Ore{-p.alle, -p.dalle};
            if (p.via) m[p.cosa->k] = std::nullopt;
            else if (o != p.cosa->ore()) m[p.cosa->k] = o;
        }
    }

private:
    bool indietro_;
    std::vector<Passo> passi_;
};

struct Dove {   // una versione di un turno, nel pacchetto nuovo
    std::size_t turno = 0, versione = 0;
    bool operator<(const Dove& o) const { return std::tie(turno, versione) < std::tie(o.turno, o.versione); }
};

class Attorno {
public:
    Attorno(const Lettura& vecchia, const Lettura& nuova, const seguono::Esito& chi, const seguono::Divise& righe, const kzero::LineMark& segno)
        : vp_(vecchia.pacchetto), np_(nuova.pacchetto), era_(vecchia.pacchetto), righe_(righe), segno_(segno) {
        for (const Cambio& c : chi.cambi) cambi_[{c.turno, c.versione}].push_back(&c);
        ricalcola();
    }

    Esito fai() {
        for (const auto& [x, suoi] : cambi_)
            for (const Cambio* c : suoi) candidati_[{x, c->corsa}] = candidati(x, *c);
        righe_scritte();
        for (const auto& c : cambi_) un_turno(c.first);
        for (Situazione& s : situazioni_)   // scritte le ore nel turno non c'e' piu' niente da proporre: "turni: come proposto" resta solo se serve a un altro turno
            if (s.prima_il_turno)
                s.perche_no += ", poi ripetere questo comando " + strade::come_si_ripete(righe_, {s.turno}, righe_.come_proposto && !proposta_usata_ ? std::set<int>{righe_.come_proposto} : std::set<int>());
        if (!situazioni_.empty()) throw Ferma(std::move(situazioni_), turni::documento(np_));
        if (righe_.margine && !margine_usato_) inutile(righe_.margine, "\"margine: accettato\" non serve: i minuti prima della partenza bastano");
        if (righe_.come_proposto && !proposta_usata_) inutile(righe_.come_proposto, "\"turni: come proposto\" non serve: non c'e' niente da proporre");
        for (const auto& [x, suoi] : cambi_)
            for (const Cambio* c : suoi)
                if (c->non_la_fa) da_togliere(x, *c);
                else {
                    racconta(x, *c);
                    ore_di_prima(x, *c);
                }
        if (cambiato_) e_.documento = turni::documento(np_);
        return std::move(e_);
    }

private:
    [[noreturn]] static void inutile(int riga, const std::string& perche) { throw seguono::Ferma(false, "riga " + std::to_string(riga) + ": " + perche + ": togliere la riga"); }
    void ricalcola() { piano_ = std::make_unique<kzero::Planner>(np_); }
    Shift& turno(const Dove& x) { return np_.shifts[x.turno]; }
    ShiftVersion& versione(const Dove& x) { return np_.shifts[x.turno].versions[x.versione]; }
    Giornata oggi(const Dove& x, Day d) { return giornata(*piano_, turno(x), versione(x), d); }
    // La stessa versione del turno prima del comando.
    const Giornata& allora(const Dove& x, Day d) {
        const auto [i, nuova] = allora_.emplace(std::make_pair(x, d), Giornata());
        if (nuova) i->second = giornata(era_, vp_.shifts[x.turno], vp_.shifts[x.turno].versions[x.versione], d);
        return i->second;
    }
    // I minuti minimi prima della partenza scritti dall'azienda del turno; -1: non li ha scritti.
    int minimo_di(const Dove& x) {
        const kzero::CompanySettings* az = piano_->index().settings(turno(x).company.code);
        return az && az->min_before_departure ? *az->min_before_departure : -1;
    }
    static const Cambio* di(const std::vector<const Cambio*>& v, const Code& corsa) {
        for (const Cambio* c : v)
            if (c->corsa == corsa) return c;
        return nullptr;
    }

    // --- La corsa com'era ---------------------------------------------------------------------------------------------------------------
    struct Com_era {
        bool c_e = false;
        Lista cose;
        std::size_t dove = 0;       // la corsa nella lista
        Intorno attorno;
    };
    // Il pezzo numero n di quella corsa prima del comando: quel giorno, o l'ultimo in cui il turno l'ha fatta (dopo un periodo fermo).
    Com_era com_era(const Dove& x, const Code& corsa, Day d, std::size_t n) {
        Com_era e;
        Code prima = corsa;
        if (const Cambio* c = di(cambi_.at(x), corsa))
            if (const auto i = c->prima.find(d); i != c->prima.end()) prima = i->second;
        if (prima.empty()) return e;
        const auto prova = [&](Day g) {
            const Giornata& y = allora(x, g);
            std::size_t quale = 0;
            for (std::size_t k = 0; k < y.cose.size(); ++k)
                if (y.cose[k].corsa && y.cose[k].codice() == prima && quale++ == n) {
                    e.c_e = true;
                    e.cose = y.cose;
                    e.dove = k;
                    e.attorno = intorno(e.cose, k, vp_.shifts[x.turno], era_.index());
                    return true;
                }
            return false;
        };
        if (prova(d)) return e;
        const auto [i, nuovo] = ultimo_.emplace(std::make_tuple(x, prima, d), std::nullopt);
        if (nuovo)
            for (Day g = d; g-- > era_.days().period().from;)
                if (prova(g)) {
                    i->second = g;
                    return e;
                }
        if (i->second) prova(*i->second);
        return e;
    }

    // --- Chi c'e' nei giorni della corsa ------------------------------------------------------------------------------------------------
    std::vector<ShiftItem> candidati(const Dove& x, const Cambio& c) {
        std::set<std::size_t> quali;
        for (const auto& g : c.prima)
            for (const std::size_t k : oggi(x, g.first).ci_sono) quali.insert(k);
        std::vector<ShiftItem> v;
        for (std::size_t k = 0; k < versione(x).items.size(); ++k)
            if (quali.count(k) && !versione(x).items[k].is_trip) v.push_back(versione(x).items[k]);
        return v;
    }
    // Le attivita' che restano a chi non la fa piu', come si indicano in questo comando. Quelle che servono anche un'altra corsa del turno no: la corsa si fa.
    void da_togliere(const Dove& x, const Cambio& c) {
        const std::vector<ShiftItem>& chi = candidati_.at({x, c.corsa});
        const auto& righe = righe_di_.find({x, c.corsa});
        const kzero::LineTrip* t = kzero::line_trip_of(np_.line_register, c.corsa);
        std::vector<seguono::Togliere>& v = e_.da_togliere[{turno(x).code, versione(x).number, c.corsa}];
        for (std::size_t k = 0; k < chi.size(); ++k) {
            const auto& serve = chi[k].activity.serves;
            if (std::any_of(serve.begin(), serve.end(), [&](const kzero::Ref& r) { return !t || kzero::line_trip_of(np_.line_register, r.code) != t; })) continue;
            const turni::Pezzo* gia = nullptr;
            if (righe != righe_di_.end())
                if (const auto i = righe->second.find(k); i != righe->second.end()) gia = i->second;
            if (gia && gia->cosa == turni::Pezzo::Cosa::Togli) continue;
            seguono::Togliere y{"togli: " + turni::come_si_indica(chi, k, piano_->index()), gia ? gia->riga : 0, {}};
            for (const auto& g : c.prima)
                if (const kzero::DateRange& p = piano_->days().period(); g.first >= p.from && g.first <= p.to && piano_->item_on(chi[k], g.first)) y.giorni.insert(g.first);
            v.push_back(std::move(y));
        }
    }
    std::size_t posto_di(const Dove& x, const ShiftItem& i) {
        const ShiftVersion& v = versione(x);
        const JsonDati y = turni::elemento_json(i);
        for (std::size_t k = 0; k < v.items.size(); ++k)
            if (turni::elemento_json(v.items[k]) == y) return k;
        return v.items.size();
    }

    // I giorni di quella corsa, in quella versione, che questo comando non cambia: li' il turno fa gia' la stessa corsa, e le sue attivita' non si toccano.
    std::set<Day> altri_giorni(const Dove& x, const Code& corsa) {
        const auto [i, nuovo] = altri_.emplace(std::make_pair(x, corsa), std::set<Day>());
        if (!nuovo) return i->second;
        std::set<Day> toccati;
        for (const Cambio* c : cambi_.at(x))
            for (const auto& g : c->prima) toccati.insert(g.first);
        const kzero::LineTrip* t = kzero::line_trip_of(np_.line_register, corsa);
        if (!t) return i->second;
        const auto di_chi = kzero::line_trip_owners(*t, piano_->index());
        for (Day d : kzero::shift_version_days(Shift(), versione(x), piano_->index()))
            if (const auto g = di_chi.find(d); g != di_chi.end() && g->second.count(corsa) && !toccati.count(d)) i->second.insert(d);
        return i->second;
    }

    // --- Scrivere: solo nei giorni della corsa ------------------------------------------------------------------------------------------
    // L'attivita' c'e' anche in giorni che non sono di quella corsa? Fuori dal periodo del pacchetto, nel dubbio, si'.
    bool solo_sua(const Dove& x, const ShiftItem& i, const Code& corsa) {
        const kzero::ShiftActivity& a = i.activity;
        if (c_e(a.only_with, corsa) || (a.serves.size() == 1 && a.serves.front().code == corsa)) return true;
        const kzero::LineTrip* t = kzero::line_trip_of(np_.line_register, corsa);
        if (!t) return false;
        const auto di_chi = kzero::line_trip_owners(*t, piano_->index());
        const kzero::DateRange& periodo = piano_->days().period();
        for (Day d : kzero::shift_version_days(Shift(), versione(x), piano_->index())) {
            if (const auto g = di_chi.find(d); g != di_chi.end() && g->second.count(corsa)) continue;
            if (d < periodo.from || d > periodo.to || piano_->item_on(i, d) || piano_->item_cancelled(i, d)) return false;
        }
        return true;
    }
    // Una versione del turno con quelle ore, e le righe di kzero correggi-turno che farebbero lo stesso.
    struct Scritta {
        std::vector<ShiftItem> elementi;
        std::vector<std::string> righe;
    };
    Scritta scritta(const Dove& x, const Code& corsa, const Mosse& m, const std::vector<ShiftItem>& nuovi) {
        const ShiftVersion& v = versione(x);
        const kzero::Index& idx = piano_->index();
        std::set<Code> sorelle;   // le altre versioni e deviazioni della stessa corsa di linea
        if (const kzero::LineTrip* t = kzero::line_trip_of(np_.line_register, corsa)) {
            for (const kzero::LineTripVersion& y : t->versions) sorelle.insert(y.trip);
            for (const kzero::LineDeviation& y : t->deviations) sorelle.insert(y.trip);
            sorelle.erase(corsa);
        }
        const auto senza = [](std::vector<kzero::Ref>& r, const std::set<Code>& quali) {
            r.erase(std::remove_if(r.begin(), r.end(), [&](const kzero::Ref& y) { return quali.count(y.code) > 0; }), r.end());
        };
        Scritta s;
        for (std::size_t k = 0; k < v.items.size(); ++k) {
            const auto mossa = m.find(k);
            if (mossa == m.end()) {
                s.elementi.push_back(v.items[k]);
                continue;
            }
            const std::string come = turni::come_si_indica(v.items, k, idx);
            ShiftItem resta = v.items[k], sua = v.items[k];
            if (mossa->second) std::tie(sua.activity.start, sua.activity.end) = *mossa->second;
            if (solo_sua(x, v.items[k], corsa)) {
                if (mossa->second) s.elementi.push_back(sua);
                s.righe.push_back(mossa->second ? "orario: " + come + " / " + dalle_alle(*mossa->second) : "togli: " + come);
                continue;
            }
            resta.activity.not_with.push_back({corsa, {}});
            senza(resta.activity.serves, {corsa});
            s.elementi.push_back(resta);
            s.righe.push_back("sostituisci " + come + ": " + turni::riga_dell_attivita(resta.activity));
            if (!mossa->second) continue;
            sua.activity.only_with.push_back({corsa, {}});
            senza(sua.activity.not_with, sorelle);
            senza(sua.activity.serves, sorelle);
            s.righe.push_back("aggiungi " + turni::riga_dell_attivita(sua.activity));
            s.elementi.push_back(std::move(sua));
        }
        for (ShiftItem i : nuovi) {
            if (!c_e(i.activity.only_with, corsa)) i.activity.only_with.push_back({corsa, {}});
            s.elementi.push_back(std::move(i));
        }
        return s;
    }
    // Lo stesso elemento della versione nel pacchetto di prima. Questo comando puo' avergli tolto dalle condizioni una corsa che non c'e' piu' (una deviazione tolta).
    std::optional<std::size_t> com_era_scritto(const Dove& x, const ShiftItem& i) {
        const auto senza = [](ShiftItem y, const kzero::Index& idx) {
            for (std::vector<kzero::Ref>* r : {&y.activity.serves, &y.activity.only_with, &y.activity.not_with})
                r->erase(std::remove_if(r->begin(), r->end(), [&](const kzero::Ref& c) { return !idx.trip(c.code); }), r->end());
            return y;
        };
        const JsonDati y = turni::elemento_json(senza(i, era_.index()));
        const std::vector<ShiftItem>& v = vp_.shifts[x.turno].versions[x.versione].items;
        for (std::size_t k = 0; k < v.size(); ++k) {
            if (v[k].is_trip) continue;
            const ShiftItem z = senza(v[k], piano_->index());
            if (v[k].activity.only_with.empty() == z.activity.only_with.empty() && turni::elemento_json(z) == y) return k;   // se no era solo della corsa tolta
        }
        return std::nullopt;
    }
    // Le ore da scrivere prima nel turno, solo per i giorni che questo comando cambia: kzero cambia-turno con tutte le righe, anche per quello che segue attaccato (cambia-turno non lo trascina).
    std::string prima_nel_turno(const Dove& x, const Code& corsa, const Mosse& m, const std::vector<ShiftItem>& nuovi) {
        const std::vector<ShiftItem>& v = vp_.shifts[x.turno].versions[x.versione].items;
        const Cambio& c = *di(cambi_.at(x), corsa);
        std::vector<std::pair<Minutes, std::string>> righe;
        for (const auto& [k, o] : m) {
            const auto era = com_era_scritto(x, versione(x).items[k]);
            if (!era) return "cambiare il turno " + turno(x).code + " solo per questi giorni, con quelle ore (kzero cambia-turno)";
            const std::string come = turni::come_si_indica(v, *era, era_.index());
            righe.push_back({v[*era].activity.start, o ? "orario: " + come + " / " + dalle_alle(*o) : "togli: " + come});
        }
        std::stable_sort(righe.begin(), righe.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        turno_giorni::Righe r;
        for (const auto& y : righe) r.push_back(y.second);
        for (const ShiftItem& i : nuovi) r.push_back("aggiungi " + turni::riga_dell_attivita(i.activity));
        std::set<Day> giorni;
        for (const auto& g : c.prima)
            if (const kzero::DateRange& p = piano_->days().period(); g.first >= p.from && g.first <= p.to) giorni.insert(g.first);
        const bool aperto = !c.prima.empty() && strade::senza_fine(vp_.line_register, c.prima.rbegin()->second, np_.line_register, corsa);
        return "cambiare il turno solo per questi giorni (" + turno_giorni::cambia(era_, turno(x).code, giorni, r, !nuovi.empty(), aperto) + ")";
    }
    void scrivi(const Dove& x, const Code& corsa, const Mosse& m, const std::vector<ShiftItem>& nuovi = {}) {
        if (m.empty() && nuovi.empty()) return;
        ShiftVersion& v = versione(x);
        std::vector<ShiftItem> e = scritta(x, corsa, m, nuovi).elementi;
        v.items = std::move(e);
        std::stable_sort(v.items.begin(), v.items.end(), [&](const ShiftItem& a, const ShiftItem& b) {
            const turni::Orari p = turni::orari_di(a, piano_->index()), q = turni::orari_di(b, piano_->index());
            return std::make_pair(p.inizio.value_or(99999), p.fine.value_or(99999)) < std::make_pair(q.inizio.value_or(99999), q.fine.value_or(99999));
        });
        if (v.edits.size() == vp_.shifts[x.turno].versions[x.versione].edits.size()) v.edits.push_back({segno_, {"elementi"}, {}});   // una traccia per comando
        cambiato_ = true;
        ricalcola();
    }

    // --- Le ore che tornano -------------------------------------------------------------------------------------------------------------
    // Un giorno solo: le attese attaccate alla corsa arrivano fino a lei; con sposta anche quello che non torna si sposta (prima all'indietro, dopo in avanti).
    bool un_giorno(const Dove& x, const Lista& oggi_, std::size_t t, const Com_era& era, bool sposta, Mosse& m, std::string& perche) {
        const Cosa& c = oggi_[t];
        const Ore erano = era.c_e ? era.cose[era.dove].ore() : c.ore();
        std::vector<const Cosa*> prima, dopo;
        for (std::size_t i = 0; i < oggi_.size(); ++i)
            if (i != t) (oggi_[i].dalle < erano.first ? prima : dopo).push_back(&oggi_[i]);
        const int minimo = minimo_di(x);
        const Intorno qui = intorno(oggi_, t, turno(x), piano_->index());
        const auto copre = [&](const std::vector<const Cosa*>& v) { return std::any_of(v.begin(), v.end(), [&](const Cosa* y) { return sopra(*y, c); }); };
        for (const bool indietro : {true, false}) {
            Fila fila(indietro ? prima : dopo, indietro);
            std::vector<Passo>& v = fila.passi();
            const Minutes attacco = fila.nel_verso(indietro ? c.dalle : c.alle), era_attacco = fila.nel_verso(indietro ? erano.first : erano.second);
            std::size_t n = v.size();
            while (n > 0 && v[n - 1].cosa->attesa && (fila.alle(*v[n - 1].cosa) == era_attacco || fila.alle(*v[n - 1].cosa) == attacco || fila.alle(*v[n - 1].cosa) > attacco)) --n;
            const bool stretto = indietro && pochi_minuti(qui.margine, era, minimo);
            if (sposta && n > 0 && (stretto || copre(indietro ? prima : dopo))) {
                Passo& y = v[n - 1];
                Minutes limite = attacco;
                if (indietro) {   // il minimo dell'azienda; senza, i minuti di prima
                    int quanti = era.c_e && era.attorno.margine ? std::max(0, *era.attorno.margine) : 0;
                    if (minimo >= 0) quanti = minimo;
                    limite = std::min<Minutes>(limite, c.parte - quanti);
                }
                if (y.alle > limite) {
                    if (y.cosa->corsa || y.cosa->riserva) {
                        perche = y.cosa->riserva ? "andrebbe spostata la " + y.cosa->codice() + " " + dalle_alle(y.cosa->ore())
                                 : sopra(*y.cosa, c) ? "andrebbe spostata un'altra corsa (" + y.cosa->codice() + " " + dalle_alle(y.cosa->ore()) + ")"
                                                     : "prima c'e' un'altra corsa (" + y.cosa->codice() + " " + dalle_alle(y.cosa->ore()) + "): i minuti si possono solo accettare";
                        return false;
                    }
                    const Minutes durata = y.alle - y.dalle;
                    y.alle = limite;
                    y.dalle = limite - durata;
                    if (indietro && y.dalle < 0) {
                        perche = "il turno comincerebbe il giorno prima";
                        return false;
                    }
                    if (!fila.segui(n - 1, {}, perche)) return false;
                }
            }
            // Le attese: da dove finisce quello che c'e' prima (se erano attaccate; se no da dove cominciavano) fino alla corsa.
            for (std::size_t k = n; k < v.size(); ++k) {
                const bool attaccata = k > 0 && fila.alle(*v[k - 1].cosa) == fila.dalle(*v[k].cosa);
                if (k > 0 && !v[k - 1].via && (attaccata || v[k - 1].alle > v[k].dalle)) v[k].dalle = v[k - 1].alle;
                if (k + 1 == v.size()) v[k].alle = attacco;
                v[k].via = v[k].dalle >= v[k].alle || v[k].dalle >= attacco;
            }
            fila.mosse(m);
        }
        return true;
    }
    static bool pochi_minuti(const std::optional<int>& adesso, const Com_era& era, int minimo) {
        if (!adesso || *adesso < 0 || *adesso >= minimo) return false;
        return !era.c_e || !era.attorno.margine || *adesso < *era.attorno.margine;
    }

    // Tutti i giorni insieme: le ore nuove di un'attivita' sono uguali in tutti, perche' le condizioni dicono "con quella corsa", non quale giorno.
    std::optional<Mosse> tutti_i_giorni(const Dove& x, const Code& corsa, const std::vector<Day>& giorni, bool sposta, std::string& perche) {
        std::map<std::size_t, std::set<std::optional<Ore>>> volute;
        for (Day d : giorni) {
            const Giornata g = oggi(x, d);
            std::size_t n = 0;
            for (std::size_t t = 0; t < g.cose.size(); ++t) {
                if (!g.cose[t].corsa || g.cose[t].codice() != corsa) continue;
                Mosse m;
                if (!un_giorno(x, g.cose, t, com_era(x, corsa, d, n++), sposta, m, perche)) return std::nullopt;
                for (const auto& [k, o] : m) volute[k].insert(o);
            }
        }
        Mosse m;
        for (const auto& [k, o] : volute) {
            if (o.size() > 1) {
                const ShiftItem& i = versione(x).items[k];
                std::string quali;
                for (const std::optional<Ore>& y : o) quali += (quali.empty() ? "" : ", ") + (y ? dalle_alle(*y) : std::string("nessuna"));
                perche = i.activity.type.code + " " + dalle_alle({i.activity.start, i.activity.end}) + " dovrebbe avere ore diverse in giorni diversi (" + quali +
                         "): servono due versioni del turno (kzero cambia-turno, solo per alcuni giorni), o un orario scritto a mano che vada bene in tutti quei giorni";
                return std::nullopt;
            }
            m[k] = *o.begin();
        }
        if (!m.empty())
            if (const std::set<Day> altri = altri_giorni(x, corsa); !altri.empty()) {
                perche = "in altri " + std::to_string(altri.size()) + " giorni il turno fa la stessa corsa con quelle ore, e cambierebbero anche li': prima " + prima_nel_turno(x, corsa, m, {});
                prima_il_turno_ = true;
                return std::nullopt;
            }
        return m;
    }

    // --- Che cosa non torna -------------------------------------------------------------------------------------------------------------
    struct Problemi {
        std::map<std::string, std::set<Day>> quali;     // il testo -> i giorni
        std::map<std::string, std::string> luoghi;      // il mezzo non e' dove comincia la corsa: il testo -> la riga da completare
        bool accavalla = false;
        std::set<Day> giorni;
        bool nessuno() const { return quali.empty() && luoghi.empty(); }
    };
    Problemi problemi(const Dove& x, const Code& corsa, const std::vector<Day>& giorni, const Mosse& m) {
        Problemi p;
        const bool suo = di(cambi_.at(x), corsa) != nullptr;
        const int minimo = minimo_di(x);
        for (Day d : giorni) {
            const Lista v = con(oggi(x, d).cose, m);
            std::size_t n = 0;
            for (std::size_t t = 0; t < v.size(); ++t) {
                if (!v[t].corsa || v[t].codice() != corsa) continue;
                const Com_era era = com_era(x, corsa, d, n++);
                const Intorno qui = intorno(v, t, turno(x), piano_->index());
                const auto dico = [&](const std::string& testo) {
                    p.quali[testo].insert(d);
                    p.giorni.insert(d);
                };
                const std::string io = suo ? "la corsa (" + dalle_alle(v[t].ore()) + ")" : v[t].parole();
                for (const Cosa* y : qui.si_accavalla) {
                    const bool gia = era.c_e && std::any_of(era.attorno.si_accavalla.begin(), era.attorno.si_accavalla.end(), [&](const Cosa* z) { return z->codice() == y->codice() && z->ore() == y->ore(); });
                    if (gia || (!suo && y->corsa && di(cambi_.at(x), y->codice()))) continue;   // due corse: lo dice gia' quella che cambia
                    p.accavalla = true;
                    dico(io + " si accavalla con " + y->parole());
                }
                if (pochi_minuti(qui.margine, era, minimo)) {
                    margini_ = true;
                    if (!righe_.margine) {
                        const std::string dove = suo ? "alla prima fermata (" + v[t].da + ", " + text_from_minutes(v[t].parte) + ")" : "prima della corsa " + corsa + " (" + v[t].da + ", " + text_from_minutes(v[t].parte) + ")";
                        dico(dove + (*qui.margine == 1 ? " resta " : " restano ") + minuti(*qui.margine) + (era.c_e && era.attorno.margine ? ", prima " + std::to_string(*era.attorno.margine) : "") +
                             "; il minimo dell'azienda e' " + std::to_string(minimo));
                    } else {
                        margine_usato_ = true;
                    }
                }
                if (!suo || !era.c_e) continue;
                if (qui.salto_prima && !era.attorno.salto_prima) {
                    p.giorni.insert(d);
                    p.luoghi["il mezzo e' a " + qui.da_dove + ", e la corsa comincia a " + v[t].da] = riga_del_luogo(x, corsa, qui.precede, qui.da_dove, v[t].da, true);
                }
                if (qui.salto_dopo && !era.attorno.salto_dopo) {
                    p.giorni.insert(d);
                    p.luoghi["la corsa finisce a " + v[t].a + ", e poi il mezzo parte da " + qui.verso_dove] = riga_del_luogo(x, corsa, qui.segue, v[t].a, qui.verso_dove, false);
                }
            }
        }
        return p;
    }
    // La riga da completare quando cambia il luogo: un viaggio che c'e' gia' con l'altro capo giusto, o uno in piu'. Ore e km li scrive chi conosce la strada.
    std::string riga_del_luogo(const Dove& x, const Code& corsa, const Cosa* vicina, const Code& da, const Code& a, bool prima) {
        const auto righe = [&](kzero::ShiftActivity y) {
            y.place.code = prima ? y.place.code : da;
            y.to_place = kzero::Ref{prima ? a : vicina->a, {}};
            y.only_with.clear();
            y.not_with.clear();
            const bool serviva = !y.serves.empty();
            y.serves.clear();
            if (serviva) y.serves.push_back({corsa, {}});
            std::string t = turni::riga_dell_attivita(y);
            const std::string ore = dalle_alle({y.start, y.end});
            if (const std::size_t i = t.find(ore); i != std::string::npos) t.replace(i, ore.size(), "HH:MM-HH:MM");
            if (const std::size_t i = t.find("km vuoti "); i != std::string::npos) t.replace(i, t.find(" /", i) == std::string::npos ? std::string::npos : t.find(" /", i) - i, "km vuoti KM");
            return t;
        };
        if (vicina && !vicina->corsa && vicina->item->activity.to_place) return "sostituisci " + come(x, corsa, *vicina) + ": " + righe(vicina->item->activity);
        return "aggiungi attivita: TIPO / " + da + " / verso " + a + " / HH:MM-HH:MM / km vuoti KM";
    }
    // Come si indica un'attivita' nelle righe del comando della linea: tra quelle che ci sono nei giorni della corsa.
    std::string come(const Dove& x, const Code& corsa, const Cosa& c) {
        const auto i = candidati_.find({x, corsa});
        if (i == candidati_.end()) return "";
        const JsonDati y = turni::elemento_json(*c.item);
        for (std::size_t k = 0; k < i->second.size(); ++k)
            if (turni::elemento_json(i->second[k]) == y) return turni::come_si_indica(i->second, k, piano_->index());
        return "";
    }

    // --- Un turno -----------------------------------------------------------------------------------------------------------------------
    void un_turno(const Dove& x) {
        const std::vector<const Cambio*>& suoi = cambi_.at(x);
        std::set<Day> giorni;
        for (const Cambio* c : suoi)
            if (!c->non_la_fa)
                for (const auto& g : c->prima)
                    if (g.first >= piano_->days().period().from && g.first <= piano_->days().period().to) giorni.insert(g.first);
        // Le corse di quei giorni nell'ordine della giornata: prima quelle che cambiano, poi le altre (una deviazione tolta puo' lasciare sbagliato il viaggio verso la corsa dopo).
        std::vector<Code> corse;
        std::map<Code, std::set<Day>> quando;
        for (Day d : giorni)
            for (const Cosa& c : oggi(x, d).cose)
                if (c.corsa) {
                    if (!quando.count(c.codice())) corse.push_back(c.codice());
                    quando[c.codice()].insert(d);
                }
        std::stable_sort(corse.begin(), corse.end(), [&](const Code& a, const Code& b) { return (di(suoi, a) != nullptr) > (di(suoi, b) != nullptr); });
        for (const Code& corsa : corse) una_corsa(x, corsa, {quando[corsa].begin(), quando[corsa].end()});
    }
    void una_corsa(const Dove& x, const Code& corsa, const std::vector<Day>& giorni) {
        const bool a_mano = scritti_.count(x) > 0, di_linea = kzero::line_trip_of(np_.line_register, corsa) != nullptr;
        std::string perche;
        const auto attese = di_linea ? tutti_i_giorni(x, corsa, giorni, false, perche) : std::optional<Mosse>(Mosse());
        const Mosse fino_alla_corsa = attese.value_or(Mosse());
        const Problemi p = problemi(x, corsa, giorni, fino_alla_corsa);
        if (p.nessuno()) return scrivi(x, corsa, fino_alla_corsa);
        Situazione s;
        s.turno = turno(x).code;
        s.versione = versione(x).number;
        s.una_sola = turno(x).versions.size() == 1;
        const Cambio* suo = di(cambi_.at(x), corsa);
        s.corsa = suo ? corsa : cambi_.at(x).front()->corsa;
        s.giorni = p.giorni;
        for (const Cambio* c : cambi_.at(x))
            for (const auto& g : c->prima)
                if (piano_->shift_on(turno(x), g.first)) s.tutti.insert(g.first);
        for (const auto& q : p.quali) s.cosa.push_back(q.first);
        s.solo_minuti = !p.accavalla && p.luoghi.empty();
        s.puo_non_farla = puo_non_farla(x, s.corsa);
        std::optional<Mosse> m;
        if (!di_linea) s.perche_no = "la corsa " + corsa + " non e' una corsa di linea: gli orari attorno a lei li scrive una persona";
        else if (a_mano) s.perche_no = "gli orari di questo turno sono scritti a mano in queste righe, e non bastano; senza, il comando ne propone";
        else {
            prima_il_turno_ = false;
            m = tutti_i_giorni(x, corsa, giorni, true, s.perche_no);
            s.prima_il_turno = prima_il_turno_;
        }
        // Il mezzo altrove: con un accavallamento puo' essere solo l'ordine che e' saltato (la corsa e' finita sopra il suo viaggio); se la proposta rimette l'ordine non c'e' piu'.
        std::map<std::string, std::string> luoghi = p.accavalla ? std::map<std::string, std::string>() : p.luoghi;
        if (m) {
            const Problemi dopo = problemi(x, corsa, giorni, *m);
            luoghi = dopo.luoghi;
            if (!dopo.luoghi.empty()) s.perche_no = "il luogo non e' quello di prima, e quanto ci vuole per arrivarci non si inventa";
            else if (!dopo.quali.empty()) s.perche_no = "anche spostando quello che c'e' attorno " + dopo.quali.begin()->first;
            if (!dopo.nessuno()) m.reset();
        }
        for (const auto& [testo_, riga] : luoghi) {
            s.cosa.push_back(testo_);
            s.a_mano.push_back(riga);
        }
        if (!m) {
            situazioni_.push_back(std::move(s));
            return scrivi(x, corsa, fino_alla_corsa);
        }
        // La proposta, con le ore di sempre accanto; si scrive solo se una persona l'ha confermata, ma le altre corse del turno si guardano come se ci fosse.
        const Ore erano = com_era(x, corsa, giorni.front(), 0).c_e ? com_era(x, corsa, giorni.front(), 0).cose[com_era(x, corsa, giorni.front(), 0).dove].ore() : Ore{0, 0};
        const Cosa *ultima = nullptr, *prossima = nullptr;
        const Giornata esempio = oggi(x, giorni.front());
        for (const auto& [k, o] : *m) {
            const kzero::ShiftActivity& a = versione(x).items[k].activity;
            s.proposta.push_back({a.type.code, a.place.code, Ore{a.start, a.end}, o});
        }
        std::stable_sort(s.proposta.begin(), s.proposta.end(), [](const Spostata& a, const Spostata& b) { return a.prima < b.prima; });
        for (const Cosa& c : esempio.cose) {
            if (c.corsa || c.attesa || !m->count(c.k) || !m->at(c.k)) continue;
            if (c.dalle < erano.first) ultima = &c;
            else if (!prossima) prossima = &c;
        }
        if (suo)
            for (const Cosa* c : {ultima, prossima})
                if (c) s.orari.push_back("orario: " + come(x, corsa, *c) + " / " + dalle_alle(*m->at(c->k)));
        if (righe_.come_proposto) proposta_usata_ = true;
        else situazioni_.push_back(std::move(s));
        scrivi(x, corsa, *m);
    }
    // "non la fa" si puo' scrivere? Con una correzione della corsa di sempre no: varrebbe anche per i giorni gia' fatti.
    bool puo_non_farla(const Dove& x, const Code& corsa) {
        const Cambio* c = di(cambi_.at(x), corsa);
        if (!c) return true;
        if (std::none_of(c->prima.begin(), c->prima.end(), [&](const auto& g) { return g.second == corsa; })) return true;
        const kzero::LineTrip* t = kzero::line_trip_of(np_.line_register, corsa);
        return std::any_of(versione(x).items.begin(), versione(x).items.end(), [&](const ShiftItem& i) {
            return i.is_trip && i.trip.trip.code != corsa && kzero::line_trip_of(np_.line_register, i.trip.trip.code) == t;
        });
    }

    // --- Le righe scritte a mano --------------------------------------------------------------------------------------------------------
    void righe_scritte() {
        std::map<std::pair<Dove, Code>, std::vector<const turni::Pezzo*>> per_turno;
        for (const seguono::RigaDellAttivita& r : righe_.attivita) {
            bool trovata = false;
            for (const auto& [x, suoi] : cambi_) {
                if (turno(x).code != r.turno || (r.versione && versione(x).number != r.versione)) continue;
                scritti_.insert(x);
                for (const Cambio* c : suoi) {
                    const auto& chi = candidati_.at({x, c->corsa});
                    if (suoi.size() > 1 && r.pezzo.cosa != turni::Pezzo::Cosa::Aggiungi && !turni::ce_n_e(chi, r.pezzo.quale, piano_->index())) continue;   // e' delle attivita' dell'altra corsa
                    trovata = true;
                    per_turno[{x, c->corsa}].push_back(&r.pezzo);
                }
            }
            if (!trovata)
                throw seguono::Ferma(false, "riga " + std::to_string(r.pezzo.riga) + ": il turno " + r.turno + (r.versione ? " versione " + std::to_string(r.versione) : "") +
                                                (piano_->index().shift(r.turno) ? " in quei giorni non segue questa corsa, o non ha quell'attivita': togliere la riga" : " non c'e' (kzero turni li elenca)"));
        }
        for (const auto& [dove, pezzi] : per_turno) a_mano(dove.first, dove.second, pezzi);
    }
    void a_mano(const Dove& x, const Code& corsa, const std::vector<const turni::Pezzo*>& pezzi) {
        const std::vector<ShiftItem>& chi = candidati_.at({x, corsa});
        const kzero::Index& idx = piano_->index();
        Mosse m;
        std::set<std::size_t> scritte;
        std::map<std::size_t, Ore> al_posto;   // sostituite: quello che era attaccato segue le ore di quella nuova
        std::vector<ShiftItem> nuovi;
        try {
            for (const turni::Pezzo* p : pezzi) {
                const auto attivita = [&](const ShiftItem& i) {
                    if (i.is_trip) throw seguono::Ferma(false, "riga " + std::to_string(p->riga) + ": qui si scrivono solo le attivita'; la corsa il turno la fa, o si scrive \"turno " + turno(x).code + ": non la fa\"");
                    turni::ci_sono_i_codici(i, turno(x), idx);
                    nuovi.push_back(i);
                };
                if (p->cosa == turni::Pezzo::Cosa::Aggiungi) {
                    attivita(p->nuovo);
                    continue;
                }
                const std::size_t quale = turni::trova_uno(chi, *p, idx), k = posto_di(x, chi[quale]);
                righe_di_[{x, corsa}][quale] = p;
                if (!scritte.insert(k).second) throw seguono::Ferma(false, "riga " + std::to_string(p->riga) + ": " + turni::in_parole(versione(x).items[k], idx) + " ha gia' un'altra riga");
                if (p->cosa == turni::Pezzo::Cosa::Orario) m[k] = Ore{p->dalle, p->alle};
                else m[k] = std::nullopt;
                if (p->cosa == turni::Pezzo::Cosa::Sostituisci) {
                    attivita(p->nuovo);
                    al_posto[k] = Ore{p->nuovo.activity.start, p->nuovo.activity.end};
                }
            }
        } catch (const turni::RigaNonAmmessa& e) {
            throw seguono::Ferma(false, e.what());
        }
        // Quello che era attaccato segue, con la stessa durata (2c): prima della corsa all'indietro, dopo in avanti. Le ore scritte a mano non si toccano.
        Mosse tutte = m;
        for (const auto& [k, o] : m)
            if (o) insieme(x, corsa, k, *o, scritte, tutte);
        for (const auto& [k, o] : al_posto) insieme(x, corsa, k, o, scritte, tutte);
        if (const std::set<Day> altri = altri_giorni(x, corsa); !altri.empty()) {
            std::set<int> tolte;
            for (const turni::Pezzo* p : pezzi) tolte.insert(p->riga);
            throw seguono::Ferma(false, "riga " + std::to_string(pezzi.front()->riga) + ": in altri " + std::to_string(altri.size()) + " giorni il turno " + turno(x).code + " fa la stessa corsa " + corsa +
                                            ", e la riga cambierebbe anche quelli: prima " + prima_nel_turno(x, corsa, tutte, nuovi) + ", poi ripetere questo comando " + strade::come_si_ripete(righe_, {turno(x).code}, tolte));
        }
        scrivi(x, corsa, tutte, nuovi);
    }
    void insieme(const Dove& x, const Code& corsa, std::size_t k, const Ore& o, const std::set<std::size_t>& scritte, Mosse& m) {
        const Cambio& c = *di(cambi_.at(x), corsa);
        const kzero::Trip* t = piano_->index().trip(corsa);
        for (const auto& g : c.prima) {
            const Day d = g.first;
            const Lista v = oggi(x, d).cose;
            const auto i = std::find_if(v.begin(), v.end(), [&](const Cosa& y) { return y.k == k; });
            if (i == v.end()) continue;
            Minutes qui = t && !t->passages.empty() ? t->passages.front().time : 0;
            if (const Com_era era = com_era(x, corsa, d, 0); era.c_e) qui = era.cose[era.dove].dalle;
            const bool indietro = i->dalle < qui;
            std::vector<const Cosa*> lato;
            for (const Cosa& y : v)
                if (!(y.corsa && y.codice() == corsa) && (y.dalle < qui) == indietro) lato.push_back(&y);
            Fila fila(lato, indietro);
            for (std::size_t n = 0; n < fila.passi().size(); ++n) {
                Passo& p = fila.passi()[n];
                if (p.cosa->k != k) continue;
                std::tie(p.dalle, p.alle) = indietro ? o : Ore{-o.second, -o.first};
                std::string perche;
                fila.segui(n, scritte, perche);   // quello che non si puo' spostare resta: se si accavalla lo dice il controllo
                break;
            }
            // Un'attesa attaccata tra lei e la corsa: da dove finisce adesso fino alla corsa.
            if (const auto qui_ = std::find_if(v.begin(), v.end(), [&](const Cosa& y) { return y.corsa && y.codice() == corsa; }); qui_ != v.end()) {
                std::vector<Passo>& p = fila.passi();
                const Minutes attacco = fila.nel_verso(indietro ? qui_->dalle : qui_->alle);
                for (std::size_t n = 1; n < p.size(); ++n)
                    if (p[n - 1].cosa->k == k && p[n].cosa->attesa && fila.alle(*p[n - 1].cosa) == fila.dalle(*p[n].cosa)) {
                        p[n].dalle = p[n - 1].alle;
                        p[n].alle = std::max(attacco, p[n].dalle);
                        p[n].via = p[n].dalle >= p[n].alle;
                    }
            }
            Mosse sue;
            fila.mosse(sue);
            for (const auto& [n, ore] : sue) {
                if (scritte.count(n)) continue;
                const auto [j, nuova] = m.emplace(n, ore);
                if (!nuova && j->second != ore)
                    throw seguono::Ferma(false, "nel turno " + turno(x).code + " " + turni::in_parole(versione(x).items[n], piano_->index()) + " dovrebbe spostarsi in modi diversi in giorni diversi: scrivere anche la sua riga");
            }
        }
    }

    // --- Com'e' andata ------------------------------------------------------------------------------------------------------------------
    static std::map<std::tuple<Code, Code, Code>, std::vector<Ore>> per_tipo(const Lista& v) {
        std::map<std::tuple<Code, Code, Code>, std::vector<Ore>> m;
        for (const Cosa& c : v)
            if (!c.corsa) m[{c.codice(), c.item->activity.place.code, c.item->activity.to_place ? c.item->activity.to_place->code : Code()}].push_back(c.ore());
        return m;
    }
    static std::vector<Spostata> spostate(const Lista& prima, const Lista& dopo) {
        std::vector<Spostata> v;
        auto a = per_tipo(prima), b = per_tipo(dopo);
        for (const auto& x : b) a[x.first];
        for (auto& [quale, erano] : a) {
            std::vector<Ore> adesso = b[quale];
            const std::vector<Ore> ferme = erano;   // quelle con le stesse ore non si contano
            for (const Ore& o : ferme)
                if (const auto i = std::find(adesso.begin(), adesso.end(), o); i != adesso.end()) {
                    adesso.erase(i);
                    erano.erase(std::find(erano.begin(), erano.end(), o));
                }
            for (std::size_t k = 0; k < std::max(erano.size(), adesso.size()); ++k)
                v.push_back({std::get<0>(quale), std::get<1>(quale), k < erano.size() ? std::optional<Ore>(erano[k]) : std::nullopt, k < adesso.size() ? std::optional<Ore>(adesso[k]) : std::nullopt});
        }
        std::stable_sort(v.begin(), v.end(), [](const Spostata& x, const Spostata& y) { return (x.adesso ? x.adesso : x.prima) < (y.adesso ? y.adesso : y.prima); });
        return v;
    }
    void racconta(const Dove& x, const Cambio& c) {
        std::vector<Orari> v;
        for (const auto& g : c.prima) {
            const Day d = g.first;
            const Giornata adesso = oggi(x, d);
            if (std::none_of(adesso.cose.begin(), adesso.cose.end(), [&](const Cosa& y) { return y.corsa && y.codice() == c.corsa; })) continue;   // annullata, o fuori dal periodo
            Orari o;
            o.turno = *adesso.turno;
            const Com_era prima = com_era(x, c.corsa, d, 0);
            if (prima.c_e) {
                if (const Giornata& y = allora(x, d); y.turno) o.turno_prima = y.turno;
                o.spostate = spostate(prima.cose, adesso.cose);
            }
            std::map<Code, std::size_t> quante;
            for (std::size_t t = 0; t < adesso.cose.size(); ++t) {
                const Cosa& y = adesso.cose[t];
                if (!y.corsa) continue;
                const Com_era era = com_era(x, y.codice(), d, quante[y.codice()]++);
                const Intorno qui = intorno(adesso.cose, t, turno(x), piano_->index());
                const bool sua = y.codice() == c.corsa;
                const std::optional<int> erano = era.c_e ? era.attorno.margine : std::nullopt;
                if (qui.margine && (sua || (erano && *erano != *qui.margine))) o.partenze.push_back({y.codice(), y.da, y.parte, erano, *qui.margine});
                if (!sua || !era.c_e) continue;
                if (qui.margine && erano && *qui.margine > *erano) o.attese.push_back(attesa(x, c, *qui.precede, false, y.da, y.parte, *erano, *qui.margine));
                if (qui.dopo && era.attorno.dopo && *qui.dopo > *era.attorno.dopo) o.attese.push_back(attesa(x, c, *qui.segue, true, y.a, y.alle, *era.attorno.dopo, *qui.dopo));
            }
            const auto uguale = std::find_if(v.begin(), v.end(), [&](const Orari& y) { return firma(y) == firma(o); });
            if (uguale != v.end()) uguale->giorni.insert(d);
            else {
                o.giorni = {d};
                v.push_back(std::move(o));
            }
        }
        e_.orari[{turno(x).code, versione(x).number, c.corsa}] = std::move(v);
    }
    // Corretta la corsa di sempre, nel turno quella di prima non c'e' piu': se le attivita' si sono spostate le ore di prima si scrivono nella traccia, e il foglio le dice ("TURNO CAMBIATO dal").
    // Di solito: anche nei giorni con una corsa annullata.
    void ore_di_prima(const Dove& x, const Cambio& c) {
        std::vector<kzero::LineEdit>& tracce = versione(x).edits;
        const ShiftVersion& com_era = vp_.shifts[x.turno].versions[x.versione];
        const kzero::LineTrip* t = kzero::line_trip_of(np_.line_register, c.corsa);
        if (tracce.size() == com_era.edits.size() || !t || std::none_of(t->versions.begin(), t->versions.end(), [&](const kzero::LineTripVersion& v) { return v.trip == c.corsa; })) return;
        const Shift& era = vp_.shifts[x.turno];
        const kzero::DateRange& periodo = era_.days().period();
        const Day data = segno_.mark.date;
        // Le ore che il turno ha fatto davvero con quella corsa, prima di oggi: quelle del file, tornando indietro nelle correzioni scritte dopo.
        std::set<Ore> vere;
        Day ultimo = periodo.from;
        for (Day g = periodo.from; g < std::min(data, periodo.to + 1); ++g) {
            ShiftDay sd;
            if (!era_.what_it_does(era, g, sd) || std::none_of(sd.items.begin(), sd.items.end(), [&](const kzero::PlannedItem& i) { return i.trip && i.trip->code == c.corsa && i.real(); })) continue;
            ultimo = g;
            vere.insert(indietro(era, *sd.version, c.corsa, {sd.usual_start, sd.usual_end}, g));
        }
        std::set<std::tuple<Ore, Ore, bool>> coppie, ferme;   // adesso, prima, ha girato
        for (const auto& [d, prima] : c.prima) {
            ShiftDay a, b;
            if (prima != c.corsa || d < data || d < periodo.from || d > periodo.to || !era_.what_it_does(era, d, a) || !piano_->what_it_does(turno(x), d, b) || a.version != &com_era || b.version != &versione(x)) continue;
            const Ore adesso{b.usual_start, b.usual_end}, scritte{a.usual_start, a.usual_end};
            const Ore di_prima = indietro(era, com_era, c.corsa, scritte, ultimo);
            const bool girate = vere.count(di_prima) > 0;
            (adesso == scritte || (girate && adesso == di_prima) ? ferme : coppie).insert({adesso, girate ? di_prima : scritte, girate});
        }
        // Un giorno con le stesse ore di adesso, che pero' non sono cambiate: quale sia dei due il foglio non lo sa, e non dice "prima".
        for (const auto& f : ferme)
            if (std::any_of(coppie.begin(), coppie.end(), [&](const auto& y) { return std::get<0>(y) == std::get<0>(f); })) coppie.insert(f);
        for (const auto& [adesso, prima, girate] : coppie) tracce.back().hours_before.push_back({c.corsa, adesso.first, adesso.second, prima.first, prima.second, girate});
        cambiato_ = cambiato_ || !coppie.empty();
    }
    // Le ore del turno prima delle correzioni della corsa scritte dopo quel giorno. kzero correggi-turno invece vuol dire che il turno era scritto male: quelle di adesso sono quelle vere.
    static Ore indietro(const Shift& s, const ShiftVersion& v, const Code& corsa, Ore ore, Day dopo) {
        for (const kzero::LineEdit* e : kzero::edits_back(s, v)) {
            if (e->mark.mark.date <= dopo) continue;
            const auto h = std::find_if(e->hours_before.begin(), e->hours_before.end(), [&](const kzero::HoursBefore& y) { return y.trip == corsa && Ore{y.start, y.end} == ore; });
            if (h != e->hours_before.end()) ore = {h->start_before, h->end_before};
        }
        return ore;
    }
    static std::string firma(const Orari& o) {
        JsonDati t = {o.turno_prima ? dalle_alle(*o.turno_prima) : "", dalle_alle(o.turno)};
        for (const Partenza& p : o.partenze) t.push_back({p.corsa, p.luogo, p.ora, p.prima ? JsonDati(*p.prima) : JsonDati(nullptr), p.adesso});
        for (const Attesa& a : o.attese) t.push_back({a.dopo, a.prima, a.adesso, a.riga});
        for (const Spostata& s : o.spostate) t.push_back({s.attivita, s.luogo, s.prima ? dalle_alle(*s.prima) : "", s.adesso ? dalle_alle(*s.adesso) : ""});
        return t.dump();
    }
    // La corsa aspetta piu' di prima: le righe per spostare quello che le sta accanto, se si puo'.
    Attesa attesa(const Dove& x, const Cambio& c, const Cosa& accanto, bool dopo, const Code& luogo, Minutes ora, int prima, int adesso) {
        Attesa a;
        a.dopo = dopo;
        a.luogo = luogo;
        a.ora = ora;
        a.prima = prima;
        a.adesso = adesso;
        if (accanto.corsa || accanto.riserva || accanto.pausa || !altri_giorni(x, c.corsa).empty()) return a;
        const int quanto = (adesso - prima) * (dopo ? -1 : 1);
        const Ore nuove{accanto.dalle + quanto, accanto.alle + quanto};
        const std::string quale = come(x, c.corsa, accanto);
        if (quale.empty()) return a;   // l'ha gia' spostata questo comando
        a.riga = "orario: " + quale + " / " + dalle_alle(nuove);
        Mosse m{{accanto.k, nuove}};
        insieme(x, c.corsa, accanto.k, nuove, {accanto.k}, m);
        a.correggi = scritta(x, c.corsa, m, {}).righe;
        return a;
    }

    const kzero::Package& vp_;
    kzero::Package np_;
    const kzero::Planner era_;
    std::unique_ptr<kzero::Planner> piano_;
    const seguono::Divise& righe_;
    kzero::LineMark segno_;
    std::map<Dove, std::vector<const Cambio*>> cambi_;
    std::map<std::pair<Dove, Code>, std::vector<ShiftItem>> candidati_;   // le attivita' nei giorni della corsa, prima di spostarle
    std::map<std::pair<Dove, Code>, std::map<std::size_t, const turni::Pezzo*>> righe_di_;   // la riga scritta a mano di quell'attivita' (il posto in candidati_)
    std::map<std::pair<Dove, Day>, Giornata> allora_;
    std::map<std::tuple<Dove, Code, Day>, std::optional<Day>> ultimo_;
    std::map<std::pair<Dove, Code>, std::set<Day>> altri_;
    std::set<Dove> scritti_;
    std::vector<Situazione> situazioni_;
    bool prima_il_turno_ = false, cambiato_ = false, margini_ = false, margine_usato_ = false, proposta_usata_ = false;
    Esito e_;
};

std::string nella_riga(const Code& turno, int versione, bool una_sola) { return "turno " + turno + (una_sola ? "" : " versione " + std::to_string(versione)); }

}  // namespace

Esito sistema(const Lettura& vecchia, const Lettura& nuova, const seguono::Esito& chi, const seguono::Divise& righe, const kzero::LineMark& segno) {
    if (chi.cambi.empty() && righe.attivita.empty() && !righe.margine && !righe.come_proposto) return {};
    return Attorno(vecchia, nuova, chi, righe, segno).fai();
}

std::string rifiuto(const std::vector<Situazione>& v, bool con_righe) {
    std::string t;
    for (const Situazione& s : v) {
        const std::string chi = nella_riga(s.turno, s.versione, s.una_sola);
        t += "Turno " + s.turno + (s.una_sola ? "" : " (versione " + std::to_string(s.versione) + ")") + ", " + giorni::testo(s.giorni, s.tutti, 5) + ", con la corsa " + s.corsa + ": ";
        for (std::size_t k = 0; k < s.cosa.size(); ++k) t += (k ? "; " : "") + s.cosa[k];
        t += ".\n";
        if (!s.proposta.empty()) {
            std::string p;
            for (const Spostata& x : s.proposta) p += (p.empty() ? "" : ", ") + x.attivita + " " + (x.adesso ? dalle_alle(*x.adesso) : std::string("non c'e'")) + " (di solito " + dalle_alle(*x.prima) + ")";
            t += "  Proposta: " + p + ".\n  Per scriverla: \"turni: come proposto\".\n";
            for (const std::string& x : s.orari) t += "  Per altre ore: \"" + chi + ": " + x + "\".\n";
        } else {
            t += "  Nessuna proposta: " + s.perche_no + ".\n";
            for (const std::string& x : s.a_mano) t += "  Da completare con le ore e i km veri: \"" + chi + ": " + x + "\".\n";
        }
        if (s.solo_minuti) t += "  Per lasciare le ore di prima: \"margine: accettato\".\n";
        t += s.puo_non_farla ? "  Se il turno non puo' farla: \"" + chi + ": non la fa\".\n"
                             : "  Con una correzione della corsa di sempre il turno non puo' non farla (varrebbe anche per i giorni gia' fatti): se l'orario cambia da un giorno in poi c'e' kzero cambia-corsa-linea.\n";
    }
    return "Linee e turni non scritti: la corsa cambia orario, e attorno a lei qualcosa non torna.\n" + t + "Ripetere il comando " +
           (con_righe ? "con --righe e, sull'ingresso, la riga scelta (una per turno)" : "con in piu' la riga scelta (una per turno)") + ". Niente e' cambiato.";
}

std::string testo(const std::vector<Orari>& v, const seguono::Voce& chi, bool scritto) {
    std::string t;
    const bool corretta = chi.al_posto_di == chi.corsa;
    const std::string come = corretta || chi.torna ? " (prima " : " (di solito ";
    std::set<Day> tutti;
    for (const Orari& o : v) tutti.insert(o.giorni.begin(), o.giorni.end());
    for (const Orari& o : v) {
        const std::string quando = v.size() > 1 ? giorni::testo(o.giorni, tutti, 3) + ": " : "";
        std::string ore = quando + "comincia alle " + text_from_minutes(o.turno.first) + (o.turno_prima && o.turno_prima->first != o.turno.first ? " (prima " + text_from_minutes(o.turno_prima->first) + ")" : "") +
                          ", finisce alle " + text_from_minutes(o.turno.second) + (o.turno_prima && o.turno_prima->second != o.turno.second ? " (prima " + text_from_minutes(o.turno_prima->second) + ")" : "");
        for (const Partenza& p : o.partenze)
            ore += "; alla partenza delle " + text_from_minutes(p.ora) + " da " + p.luogo + " " + minuti(p.adesso) + (!p.prima ? "" : *p.prima == p.adesso ? ", come prima" : ", prima " + std::to_string(*p.prima));
        t += "      " + ore + ".\n";
        if (!o.spostate.empty()) {
            std::string s;
            for (const Spostata& x : o.spostate)
                s += (s.empty() ? "" : ", ") + x.attivita + " " + (x.adesso ? dalle_alle(*x.adesso) : "non c'e'") + (x.prima ? come + dalle_alle(*x.prima) + ")" : come + "non c'e')");
            // Corretta la corsa di sempre non c'e' un "di solito" ne' "quei giorni": e' cambiato il turno.
            t += std::string(corretta && !chi.deviazione ? "      Nel turno: " : chi.torna ? "      In quei giorni: " : "      Solo in quei giorni: ") + s + ".\n";
        }
        for (const Attesa& a : o.attese) {
            t += std::string("      ASPETTA ") + (a.adesso == 1 ? "1 MINUTO" : std::to_string(a.adesso) + " MINUTI") + " a " + a.luogo + (a.dopo ? " dopo l'arrivo delle " : " prima della partenza delle ") + text_from_minutes(a.ora) +
                 ", prima " + std::to_string(a.prima) + ".";
            if (!a.riga.empty() && !scritto) t += std::string(a.dopo ? " Per ripartire prima" : " Per cominciare dopo") + ", nello stesso comando: \"" + nella_riga(chi.turno, chi.versione, chi.una_sola) + ": " + a.riga + "\".";
            if (!a.correggi.empty() && scritto) {
                t += std::string(a.dopo ? " Per ripartire prima" : " Per cominciare dopo") + ": kzero correggi-turno --turno " + chi.turno + " --versione " + std::to_string(chi.versione) + ", con ";
                for (std::size_t k = 0; k < a.correggi.size(); ++k) t += (k ? " e \"" : "\"") + a.correggi[k] + "\"";
                t += ".";
            }
            t += "\n";
        }
    }
    return t;
}

Json json(const std::vector<Orari>& v, const seguono::Voce& chi, bool scritto) {
    const auto ore = [](const std::optional<Ore>& o) { return o ? Json({{"dalle", text_from_minutes(o->first)}, {"alle", text_from_minutes(o->second)}}) : Json(nullptr); };
    Json out = Json::array();
    std::set<Day> tutti;
    for (const Orari& o : v) tutti.insert(o.giorni.begin(), o.giorni.end());
    for (const Orari& o : v) {
        Json partenze = Json::array(), attese = Json::array(), spostate = Json::array();
        for (const Partenza& p : o.partenze)
            partenze.push_back({{"corsa", p.corsa}, {"luogo", p.luogo}, {"ora", text_from_minutes(p.ora)}, {"minuti_prima", p.prima ? Json(*p.prima) : Json(nullptr)}, {"minuti", p.adesso}});
        for (const Attesa& a : o.attese)
            attese.push_back({{"quando", a.dopo ? "dopo" : "prima"}, {"luogo", a.luogo}, {"ora", text_from_minutes(a.ora)}, {"minuti_prima", a.prima}, {"minuti", a.adesso},
                              {"riga", a.riga.empty() || scritto ? Json(nullptr) : Json(nella_riga(chi.turno, chi.versione, chi.una_sola) + ": " + a.riga)},
                              {"righe_correggi_turno", scritto ? Json(a.correggi) : Json::array()}});
        for (const Spostata& s : o.spostate) spostate.push_back({{"attivita", s.attivita}, {"luogo", s.luogo}, {"di_solito", ore(s.prima)}, {"adesso", ore(s.adesso)}});
        out.push_back({{"giornate", giorni::json(o.giorni, tutti)}, {"di_solito", ore(o.turno_prima)}, {"adesso", ore(o.turno)}, {"partenze", partenze}, {"attese", attese}, {"spostate", spostate}});
    }
    return out;
}

std::vector<std::vector<Orari>> per_voce(const Esito& e, const seguono::Esito& chi) {
    std::vector<std::vector<Orari>> out;
    for (const seguono::Voce& x : chi.voci) {
        std::vector<Orari> v;
        if (const auto i = e.orari.find({x.turno, x.versione, x.corsa}); i != e.orari.end() && !x.non_la_fa)
            for (Orari o : i->second) {
                std::set<Day> suoi;
                std::set_intersection(o.giorni.begin(), o.giorni.end(), x.giorni.begin(), x.giorni.end(), std::inserter(suoi, suoi.end()));
                if (suoi.empty()) continue;
                o.giorni = std::move(suoi);
                v.push_back(std::move(o));
            }
        out.push_back(std::move(v));
    }
    return out;
}

}  // namespace kzero::api::attorno
