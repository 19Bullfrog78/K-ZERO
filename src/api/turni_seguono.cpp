// K-Zero API - i turni seguono le linee (vedi turni_seguono.hpp).
#include "turni_seguono.hpp"

#include <algorithm>
#include <iterator>
#include <tuple>

#include "giorni.hpp"
#include "giorni_corse.hpp"
#include "pacchetto.hpp"
#include "righe_campi.hpp"
#include "salti_mezzo.hpp"
#include "turni.hpp"
#include "turni_righe.hpp"
#include "turni_scrittura.hpp"
#include "turni_storia.hpp"

namespace kzero::api::seguono {

namespace {

using kzero::Code;
using kzero::Day;
using kzero::LineTrip;
using kzero::Shift;
using kzero::ShiftItem;
using kzero::ShiftVersion;
namespace righe_ns = kzero::righe;

std::string elenco(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : sep) + x;
    return t;
}
bool c_e(const std::vector<kzero::Ref>& v, const Code& c) {
    return std::any_of(v.begin(), v.end(), [&](const kzero::Ref& r) { return r.code == c; });
}
void via(std::vector<kzero::Ref>& v, const Code& c) {
    v.erase(std::remove_if(v.begin(), v.end(), [&](const kzero::Ref& r) { return r.code == c; }), v.end());
}
void dopo_di(std::vector<kzero::Ref>& v, const Code& quale, const Code& nuova) {
    const auto i = std::find_if(v.begin(), v.end(), [&](const kzero::Ref& r) { return r.code == quale; });
    if (i != v.end() && !c_e(v, nuova)) v.insert(std::next(i), kzero::Ref{nuova, {}});
}
std::string nome_turno(const Shift& s, const ShiftVersion& v) { return "turno " + s.code + (s.versions.size() > 1 ? " (versione " + std::to_string(v.number) + ")" : ""); }

// Le fermate di un elemento della corsa di linea.
const kzero::LineTripBody* corpo(const LineTrip& t, const Code& corsa) {
    for (const kzero::LineTripVersion& v : t.versions)
        if (v.trip == corsa) return &v;
    for (const kzero::LineDeviation& d : t.deviations)
        if (d.trip == corsa) return &d;
    return nullptr;
}
bool stesse_fermate(const kzero::LineTripBody& a, const kzero::LineTripBody& b) {
    return std::equal(a.stops.begin(), a.stops.end(), b.stops.begin(), b.stops.end(),
                      [](const kzero::LineStop& x, const kzero::LineStop& y) { return x.place == y.place && x.time == y.time && x.departure == y.departure && x.transit == y.transit; });
}

// Il passaggio i della corsa di prima, in quella nuova: il primo resta il primo e l'ultimo l'ultimo (il pezzo comincia, o finisce, con la corsa); gli altri solo se sono certi, cioe' se le
// fermate sono gli stessi luoghi nello stesso ordine (cambiano gli orari) o se il luogo c'e' una volta sola prima e dopo. In un anello la stessa volta puo' essere un altro passaggio.
std::optional<std::size_t> stesso_passaggio(const kzero::Trip& prima, std::size_t i, const kzero::Trip& nuova) {
    if (i == 0) return 0;
    if (i + 1 == prima.passages.size()) return nuova.passages.size() - 1;
    const auto stesso_luogo = [](const kzero::Passage& a, const kzero::Passage& b) { return a.place.code == b.place.code; };
    if (std::equal(prima.passages.begin(), prima.passages.end(), nuova.passages.begin(), nuova.passages.end(), stesso_luogo)) return i;
    const auto volte = [&](const kzero::Trip& t) { return std::count_if(t.passages.begin(), t.passages.end(), [&](const kzero::Passage& p) { return stesso_luogo(p, prima.passages[i]); }); };
    if (volte(prima) != 1 || volte(nuova) != 1) return std::nullopt;
    return static_cast<std::size_t>(std::find_if(nuova.passages.begin(), nuova.passages.end(), [&](const kzero::Passage& p) { return stesso_luogo(p, prima.passages[i]); }) - nuova.passages.begin());
}
// Il punto del turno per quel passaggio: l'ora solo se la corsa passa di li' piu' volte, o se era gia' scritta.
kzero::TripPoint punto(const kzero::Trip& t, std::size_t i, bool con_ora) {
    kzero::TripPoint p;
    p.place.code = t.passages[i].place.code;
    if (con_ora || std::count_if(t.passages.begin(), t.passages.end(), [&](const kzero::Passage& x) { return x.place.code == p.place.code; }) > 1) p.time = t.passages[i].time;
    return p;
}
// Lo stesso pezzo nella corsa nuova. Vuoto: un suo capo non si riconosce, o non resta niente.
std::optional<kzero::ShiftTrip> stesso_pezzo(const kzero::ShiftTrip& x, const kzero::Trip& prima, const kzero::Trip& nuova) {
    kzero::ShiftTrip y = x;
    y.trip.code = nuova.code;
    if (!x.from && !x.to) return y;
    const kzero::PartResolution r = kzero::resolve_part(x, prima);
    if (r.problem != kzero::PartProblem::None) return std::nullopt;
    const std::optional<std::size_t> da = stesso_passaggio(prima, r.from, nuova), a = stesso_passaggio(prima, r.to, nuova);
    if (!da || !a || *da >= *a) return std::nullopt;
    if (x.from) y.from = punto(nuova, *da, x.from->time.has_value());
    if (x.to) y.to = punto(nuova, *a, x.to->time.has_value());
    return y;
}
std::string pezzo_testo(const kzero::ShiftTrip& x) {
    const auto dove = [](const kzero::TripPoint& p) { return p.place.code + (p.time ? " " + kzero::text_from_minutes(*p.time) : ""); };
    return (x.from ? "da " + dove(*x.from) : std::string("dall'inizio")) + (x.to ? " a " + dove(*x.to) : " alla fine");
}

// --- Chi segue ----------------------------------------------------------------------------------------------------------------------

struct Linea {   // una corsa di linea che cambia
    const LineTrip *era = nullptr, *adesso = nullptr;
    std::map<Day, std::set<Code>> prima, dopo;   // di chi e' ogni giorno
    std::set<Code> elementi, tolti, corretti;    // tutti (di prima e di adesso), quelli che se ne vanno, quelli con altri orari o fermate e lo stesso codice
};

class Seguito {
public:
    Seguito(const Lettura& vecchia, const Lettura& nuova, const std::vector<Riga>& righe, const kzero::LineMark& segno)
        : vp_(vecchia.pacchetto), np_(nuova.pacchetto), vidx_(vecchia.pacchetto), nidx_(nuova.pacchetto), righe_(righe), usate_(righe.size(), 0), segno_(segno), turni_(nuova.pacchetto.shifts) {}

    Esito fai() {
        for (const LineTrip& t : vp_.line_register.trips) {
            const LineTrip* adesso = np_.line_register.trip(t.code);
            if (!adesso) continue;   // la corsa intera se ne va: chi la usa la ferma (comando_linee.cpp)
            if (std::optional<Linea> l = linea(t, *adesso)) linee_.push_back(std::move(*l));
        }
        for (const Linea& l : linee_) e_.linee.insert(l.era->code);
        // Prima si aggiunge e poi si toglie: se no un'attivita' che serviva solo alla corsa che se ne va sparirebbe, e quella di sempre resterebbe senza.
        for (const Linea& l : linee_) {
            correggi_i_pezzi(l);
            aggiungi(l);
        }
        for (const Linea& l : linee_) togli(l);
        for (std::size_t k = 0; k < righe_.size(); ++k)
            if (!usate_[k])
                throw Ferma(false, "riga " + std::to_string(righe_[k].numero) + ": il turno " + righe_[k].turno + (righe_[k].versione ? " versione " + std::to_string(righe_[k].versione) : "") +
                                      (nidx_.shift(righe_[k].turno) ? " in quei giorni non segue questa corsa: togliere la riga" : " non c'e' (kzero turni li elenca)"));
        if (!mancano_.empty()) senza_punto_di_cambio();
        for (const Linea& l : linee_) chi_segue(l);
        if (!cambiati_.empty()) {
            kzero::Package p = np_;
            p.shifts = std::move(turni_);
            e_.documento = turni::documento(p);
        }
        return std::move(e_);
    }

private:
    struct Dove {   // una versione di un turno, nell'elenco nuovo
        std::size_t turno = 0, versione = 0;
        bool operator<(const Dove& o) const { return std::tie(turno, versione) < std::tie(o.turno, o.versione); }
    };

    std::optional<Linea> linea(const LineTrip& era, const LineTrip& adesso) const {
        Linea l;
        l.era = &era;
        l.adesso = &adesso;
        for (const LineTrip* t : {&era, &adesso}) {
            for (const kzero::LineTripVersion& v : t->versions) l.elementi.insert(v.trip);
            for (const kzero::LineDeviation& d : t->deviations) l.elementi.insert(d.trip);
        }
        for (const Code& c : l.elementi) {
            const kzero::LineTripBody *a = corpo(era, c), *b = corpo(adesso, c);
            if (a && !b) l.tolti.insert(c);
            if (a && b && !stesse_fermate(*a, *b)) l.corretti.insert(c);
        }
        l.prima = kzero::line_trip_owners(era, vidx_);
        l.dopo = kzero::line_trip_owners(adesso, nidx_);
        if (l.prima == l.dopo && l.tolti.empty() && l.corretti.empty()) return std::nullopt;
        return l;
    }

    Shift& turno(const Dove& d) { return turni_[d.turno]; }
    ShiftVersion& versione(const Dove& d) { return turni_[d.turno].versions[d.versione]; }
    // I giorni della versione, anche quelli nascosti dalla fine del turno: annullandola tornano, e il turno deve avere la corsa giusta.
    const std::set<Day>& giorni(const Dove& d) {
        const auto [i, nuovo] = giorni_.emplace(d, std::set<Day>());
        if (nuovo) i->second = kzero::shift_version_days(Shift(), versione(d), nidx_);
        return i->second;
    }
    bool visibile(const Dove& x, Day d) { return !turno(x).closed_on(d); }
    template <class F> void ogni_versione(F f) {
        for (std::size_t s = 0; s < turni_.size(); ++s)
            for (std::size_t v = 0; v < turni_[s].versions.size(); ++v) f(Dove{s, v});
    }
    static bool ha(const ShiftVersion& v, const Code& corsa) { return kzero::version_uses_trip(v, corsa); }
    static bool ha_una(const ShiftVersion& v, const std::set<Code>& corse) {
        return std::any_of(corse.begin(), corse.end(), [&](const Code& c) { return ha(v, c); });
    }
    void cambiata(const Dove& d) {
        if (!cambiati_.insert(d).second) return;
        versione(d).edits.push_back({segno_, {"elementi"}, {}});
    }
    // La riga scritta per quel turno; la segna come usata.
    const Riga* riga(const Dove& d, Riga::Cosa cosa) {
        const Riga* r = nullptr;
        for (std::size_t k = 0; k < righe_.size(); ++k)
            if (righe_[k].turno == turno(d).code && (!righe_[k].versione || righe_[k].versione == versione(d).number) && righe_[k].cosa == cosa) {
                usate_[k] = 1;
                if (!r) r = &righe_[k];
            }
        return r;
    }
    std::vector<kzero::ShiftTrip> pezzi_scritti(const Dove& d, const Code& corsa) {
        std::vector<kzero::ShiftTrip> v;
        if (riga(d, Riga::Cosa::Pezzo))
            for (const Riga& r : righe_)
                if (r.cosa == Riga::Cosa::Pezzo && r.turno == turno(d).code && (!r.versione || r.versione == versione(d).number)) {
                    v.push_back(r.pezzo);
                    v.back().trip.code = corsa;
                }
        return v;
    }

    // La stessa corsa con altri orari o altre fermate: un pezzo scritto con l'ora prende quella nuova, e un punto di cambio che non c'e' piu' ferma.
    void correggi_i_pezzi(const Linea& l) {
        for (const Code& c : l.corretti) {
            const kzero::Trip *prima = vidx_.trip(c), *nuova = nidx_.trip(c);
            if (!prima || !nuova || prima->passages.empty() || nuova->passages.empty()) continue;
            ogni_versione([&](const Dove& d) {
                ShiftVersion& v = versione(d);
                if (!ha(v, c)) return;
                if (riga(d, Riga::Cosa::NonLaFa)) return non_la_fa_piu(l, d, c);
                const std::vector<kzero::ShiftTrip> scritti = pezzi_scritti(d, c);
                if (!scritti.empty()) return metti_i_pezzi(d, c, scritti);
                for (ShiftItem& i : v.items) {
                    if (!i.is_trip || i.trip.trip.code != c) continue;
                    if (const auto y = stesso_pezzo(i.trip, *prima, *nuova)) {
                        if (turni::elemento_json(i) == turni::elemento_json(ShiftItem{true, *y, {}, {}})) continue;
                        i.trip = *y;
                        cambiata(d);
                    } else {
                        mancano_.push_back({d, c});
                    }
                }
                if (in_ordine(v)) cambiata(d);   // anche solo l'ordine: il file vuole gli elementi in ordine di orario (K-CTR-055)
            });
        }
    }
    void metti_i_pezzi(const Dove& d, const Code& corsa, const std::vector<kzero::ShiftTrip>& pezzi) {
        ShiftVersion& v = versione(d);
        const auto i = std::find_if(v.items.begin(), v.items.end(), [&](const ShiftItem& x) { return x.is_trip && x.trip.trip.code == corsa; });
        ShiftItem modello = i == v.items.end() ? ShiftItem() : *i;
        v.items.erase(std::remove_if(v.items.begin(), v.items.end(), [&](const ShiftItem& x) { return x.is_trip && x.trip.trip.code == corsa; }), v.items.end());
        for (const kzero::ShiftTrip& p : pezzi) {
            modello.is_trip = true;
            modello.trip.trip = p.trip;
            modello.trip.from = p.from;
            modello.trip.to = p.to;
            v.items.push_back(modello);
        }
        in_ordine(v);
        cambiata(d);
    }
    // L'ora d'inizio, poi quella di fine (come turni_righe.cpp). Un pezzo che non si trova resta in fondo: lo dira' K-CTR-054.
    // Vero: ha cambiato qualcosa.
    bool in_ordine(ShiftVersion& v) const {
        const auto prima_di = [&](const ShiftItem& a, const ShiftItem& b) {
            const turni::Orari x = turni::orari_di(a, nidx_), y = turni::orari_di(b, nidx_);
            return std::make_pair(x.inizio.value_or(99999), x.fine.value_or(99999)) < std::make_pair(y.inizio.value_or(99999), y.fine.value_or(99999));
        };
        if (std::is_sorted(v.items.begin(), v.items.end(), prima_di)) return false;
        std::stable_sort(v.items.begin(), v.items.end(), prima_di);
        return true;
    }
    std::set<Day> suoi_giorni(const Linea& l, const Dove& d, const Code& corsa) {
        std::set<Day> g;
        for (Day x : giorni(d))
            if (const auto i = l.dopo.find(x); i != l.dopo.end() && i->second.count(corsa)) g.insert(x);
        return g;
    }

    struct Aggiunta {
        Code nuova, prima;              // la corsa da aggiungere, e quella che il turno faceva
        std::set<Day> servono, di_altri;   // i giorni in cui la faceva: quelli che restano senza nessuno, quelli in cui un altro turno ha gia' la corsa nuova
    };

    // Quale corsa (di prima) faceva quella versione del turno quel giorno; vuota: nessuna.
    Code faceva(const Linea& l, const Dove& x, Day d) {
        const ShiftVersion& v = versione(x);
        if (const auto i = l.prima.find(d); i != l.prima.end()) {
            for (const Code& c : i->second)
                if (ha(v, c)) return c;
            return Code();
        }
        // Un giorno in cui la corsa prima non girava (es. dopo l'estate): la segue il turno che la faceva l'ultima volta, se la versione di quel giorno ha ancora la corsa.
        auto ultimo = l.prima.lower_bound(d);
        if (ultimo == l.prima.begin() || !ha_una(v, l.elementi)) return Code();
        --ultimo;
        const Shift& s = turno(x);
        for (const Code& c : ultimo->second)
            if (std::any_of(s.versions.begin(), s.versions.end(), [&](const ShiftVersion& w) { return ha(w, c); })) {
                if (ha(v, c)) return c;
                for (auto k = std::make_reverse_iterator(std::next(ultimo)); k != l.prima.rend(); ++k)   // l'ultima delle sue che questa versione ha
                    for (const Code& y : k->second)
                        if (ha(v, y)) return y;
            }
        return Code();
    }
    // Un turno il cui calendario non arriva ancora ai giorni nuovi (l'anno prossimo) la prende lo stesso, se e' lo stesso di sempre: quando il calendario si allunga la corsa c'e' gia'.
    bool non_ancora(const Linea& l, const Dove& x, const Code& nuova) {
        const Shift& s = turno(x);
        if (s.versions.size() != 1 || !s.versions.front().when.empty() || s.closing) return false;
        const auto primo = std::find_if(l.dopo.begin(), l.dopo.end(), [&](const auto& g) { return g.second.count(nuova) > 0; });
        return primo != l.dopo.end() && !giorni(x).empty() && *giorni(x).rbegin() < primo->first;
    }

    void aggiungi(const Linea& l) {
        // Com'erano i turni: un turno che prende la corsa adesso non la toglie agli altri che la facevano.
        const std::vector<Shift> com_erano = turni_;
        std::vector<std::pair<Dove, Aggiunta>> tutte;
        ogni_versione([&](const Dove& x) {
            std::map<Code, Aggiunta> sue;
            for (Day d : giorni(x)) {
                const auto n = l.dopo.find(d);
                if (n == l.dopo.end()) continue;
                for (const Code& nuova : n->second) {
                    if (ha(versione(x), nuova)) continue;
                    const Code prima = faceva(l, x, d);
                    if (prima.empty()) continue;
                    Aggiunta& a = sue[nuova];
                    a.nuova = nuova;
                    if (a.prima.empty()) a.prima = prima;
                    (un_altro_ce_l_ha(com_erano, x, nuova, prima, d) ? a.di_altri : a.servono).insert(d);
                }
            }
            for (const Code& nuova : l.elementi)
                if (!sue.count(nuova) && corpo(*l.adesso, nuova) && !corpo(*l.era, nuova) && !ha(versione(x), nuova) && non_ancora(l, x, nuova))
                    if (const Code prima = faceva(l, x, std::find_if(l.dopo.begin(), l.dopo.end(), [&](const auto& g) { return g.second.count(nuova) > 0; })->first); !prima.empty())
                        sue[nuova] = {nuova, prima, {*giorni(x).rbegin()}, {}};
            for (auto& [c, a] : sue)
                if (!a.servono.empty()) tutte.push_back({x, std::move(a)});
        });
        for (auto& [x, a] : tutte) {
            if (riga(x, Riga::Cosa::NonLaFa)) {
                non_la_fa(x, a);
                continue;
            }
            non_in_giorni_di_altri(l, com_erano, x, a);
            const kzero::Trip *prima = vidx_.trip(a.prima), *nuova = nidx_.trip(a.nuova);
            if (!prima || !nuova || prima->passages.empty() || nuova->passages.empty()) continue;   // un riferimento rotto: lo dice K-CTR-010
            ShiftVersion& v = versione(x);
            std::vector<ShiftItem> sue;
            bool tutto = true;
            for (const ShiftItem& i : v.items)
                if (i.is_trip && i.trip.trip.code == a.prima) {
                    const auto y = stesso_pezzo(i.trip, *prima, *nuova);
                    tutto = tutto && y;
                    if (y) sue.push_back(ShiftItem{true, *y, {}, {}});
                }
            const std::vector<kzero::ShiftTrip> scritti = pezzi_scritti(x, a.nuova);
            if (!tutto && scritti.empty()) {
                mancano_.push_back({x, a.nuova});
                continue;
            }
            if (sue.empty()) sue.push_back(ShiftItem{true, {kzero::Ref{a.nuova, {}}, std::nullopt, std::nullopt, std::nullopt, {}}, {}, {}});
            attivita(v, a.prima, a.nuova, true);
            v.items.insert(v.items.end(), sue.begin(), sue.end());
            if (!scritti.empty()) metti_i_pezzi(x, a.nuova, scritti);
            in_ordine(v);
            cambiata(x);
        }
    }
    // Un altro turno dello stesso ruolo ha gia', quel giorno, la corsa nuova nel pezzo che questo prenderebbe?
    bool un_altro_ce_l_ha(const std::vector<Shift>& turni, const Dove& x, const Code& nuova, const Code& prima, Day d) {
        const kzero::Trip *t = nidx_.trip(nuova), *p = vidx_.trip(prima);
        if (!t || !p) return false;
        std::vector<std::pair<std::size_t, std::size_t>> miei;
        for (const ShiftItem& i : versione(x).items)
            if (i.is_trip && i.trip.trip.code == prima)
                if (const auto y = stesso_pezzo(i.trip, *p, *t))
                    if (const kzero::PartResolution r = kzero::resolve_part(*y, *t); r.problem == kzero::PartProblem::None) miei.push_back({r.from, r.to});
        bool altro = false;
        for (std::size_t s = 0; s < turni.size() && !altro; ++s) {
            if (s == x.turno || turni[s].role != turno(x).role) continue;
            for (std::size_t v = 0; v < turni[s].versions.size() && !altro; ++v) {
                const Dove y{s, v};
                if (!ha(turni[s].versions[v], nuova) || !giorni(y).count(d) || !visibile(y, d)) continue;
                for (const ShiftItem& i : turni[s].versions[v].items) {
                    if (!i.is_trip || i.trip.trip.code != nuova) continue;
                    const kzero::PartResolution r = kzero::resolve_part(i.trip, *t);
                    if (r.problem != kzero::PartProblem::None) continue;
                    altro = altro || miei.empty() || std::any_of(miei.begin(), miei.end(), [&](const auto& m) { return r.from < m.second && m.first < r.to; });
                }
            }
        }
        return altro;
    }
    // La corsa entra in tutta la versione del turno. Se cosi' la prenderebbe anche in giorni in cui la faceva un altro, o in cui questo turno non la faceva, ci si ferma.
    void non_in_giorni_di_altri(const Linea& l, const std::vector<Shift>& com_erano, const Dove& x, const Aggiunta& a) {
        std::set<Day> non_suoi = a.di_altri, tutti;
        for (Day d : suoi_giorni(l, x, a.nuova)) {
            tutti.insert(d);
            if (l.prima.count(d) && visibile(x, d) && faceva(l, x, d).empty()) non_suoi.insert(d);
        }
        if (non_suoi.empty()) return;
        const Shift& s = turno(x);
        const ShiftVersion& v = versione(x);
        std::set<Code> di_chi;
        for (std::size_t k = 0; k < com_erano.size(); ++k)
            for (std::size_t w = 0; w < com_erano[k].versions.size(); ++w)
                if (const Dove y{k, w}; k != x.turno && com_erano[k].role == s.role && ha(com_erano[k].versions[w], a.nuova) &&
                                        std::any_of(non_suoi.begin(), non_suoi.end(), [&](Day d) { return giorni(y).count(d) && visibile(y, d); }))
                    di_chi.insert(com_erano[k].code);
        const std::string chi = di_chi.empty() ? "non la fa nessuno" : "la fa il turno " + elenco({di_chi.begin(), di_chi.end()}, " e il turno ");
        const kzero::LineDeviation* deviata = nullptr;
        for (const kzero::LineDeviation& d : l.adesso->deviations)
            if (d.trip == a.nuova) deviata = &d;
        const std::string inizio = "la corsa " + a.nuova + " " + giorni::testo(non_suoi, tutti, 0) + " " + chi + ", e " + giorni::testo(a.servono, tutti, 0) + " tocca al " + nome_turno(s, v) +
                                   ". Una corsa entra in tutta la versione del turno, quindi la farebbe anche nei giorni che non sono suoi";
        if (deviata)
            throw Ferma(false, inizio + ". Come fare: lasciare la deviazione " + std::to_string(deviata->number) + " com'era, e per i giorni in piu' (" + giorni::testo(a.servono, tutti, 0) +
                                   ") scrivere una deviazione nuova, con lo stesso motivo e le stesse modifiche (kzero nuova-deviazione --corsa " + l.adesso->code + " --dal " +
                                   kzero::text_from_day(*a.servono.begin()) + " --al " + kzero::text_from_day(*a.servono.rbegin()) + ")");
        std::string comandi;
        for (const kzero::DateRange& r : giorni::periodi(a.servono, tutti))
            comandi += (comandi.empty() ? "kzero cambia-turno --turno " + s.code : std::string(", poi lo stesso con")) + " --dal " + kzero::text_from_day(r.from) + " --al " + kzero::text_from_day(r.to) +
                       (comandi.empty() ? ", con \"aggiungi corsa: " + a.nuova + "\"" : "");
        throw Ferma(false, inizio + ". Come fare: prima dare la corsa al turno solo per i giorni che restano senza nessuno (" + comandi + "), poi ripetere questo comando");
    }

    // Le attivita' della versione nei giorni della corsa nuova sono quelle che c'erano con quella di prima: una che valeva solo con lei si copia, una che non valeva con lei non vale
    // nemmeno con la nuova. serve: anche "serve a" (no, per un turno che la corsa nuova non la fa: le attivita' che servono solo a lei quei giorni non ci sono).
    void attivita(ShiftVersion& v, const Code& prima, const Code& nuova, bool serve) const {
        std::vector<ShiftItem> copie;
        for (ShiftItem& i : v.items) {
            if (i.is_trip) continue;
            kzero::ShiftActivity& a = i.activity;
            if (c_e(a.only_with, prima)) {
                if (c_e(a.only_with, nuova)) continue;
                ShiftItem y = i;
                const bool serviva = c_e(y.activity.serves, prima);
                std::replace_if(y.activity.only_with.begin(), y.activity.only_with.end(), [&](const kzero::Ref& r) { return r.code == prima; }, kzero::Ref{nuova, {}});
                via(y.activity.not_with, nuova);
                if (serviva && serve) dopo_di(y.activity.serves, prima, nuova);
                if (serviva) via(y.activity.serves, prima);
                if (serviva && y.activity.serves.empty()) continue;
                copie.push_back(std::move(y));
                continue;
            }
            dopo_di(a.not_with, prima, nuova);
            if (serve) dopo_di(a.serves, prima, nuova);
        }
        v.items.insert(v.items.end(), copie.begin(), copie.end());
    }

    void non_la_fa(const Dove& x, const Aggiunta& a) {
        ShiftVersion& v = versione(x);
        const JsonDati era = turni::contenuto_json(v);
        attivita(v, a.prima, a.nuova, false);
        in_ordine(v);
        if (turni::contenuto_json(v) != era) cambiata(x);
        dette_no(x, a.nuova, a.prima, a.servono);
    }
    // Lo stesso per una corsa che il turno ha gia' (corretta, con lo stesso codice): se ne va dal turno. La corsa di sempre non si puo': sarebbe tolta anche dai giorni gia' fatti.
    void non_la_fa_piu(const Linea& l, const Dove& x, const Code& corsa) {
        ShiftVersion& v = versione(x);
        const std::set<Day> giorni = suoi_giorni(l, x, corsa);
        v.items.erase(std::remove_if(v.items.begin(), v.items.end(),
                                     [&](ShiftItem& i) {
                                         if (i.is_trip) return i.trip.trip.code == corsa;
                                         const bool serviva = c_e(i.activity.serves, corsa);
                                         via(i.activity.serves, corsa);
                                         return serviva && i.activity.serves.empty();
                                     }),
                      v.items.end());
        if (!ha_una(v, l.elementi))
            throw Ferma(false, "nel " + nome_turno(turno(x), v) + " la corsa " + corsa + " e' quella di sempre, anche nei giorni gia' fatti: con una correzione il turno non puo' non farla. Se l'orario cambia da un "
                                   "giorno in poi si scrive con kzero cambia-corsa-linea, e li' \"non la fa\" vale da quel giorno; se il turno non doveva averla, prima si toglie dal turno (kzero correggi-turno --turno " +
                                   turno(x).code + " --versione " + std::to_string(v.number) + ")");
        cambiata(x);
        dette_no(x, corsa, corsa, giorni);
    }
    void dette_no(const Dove& x, const Code& nuova, const Code& prima, const std::set<Day>& giorni) {
        Cambio c{x.turno, x.versione, nuova, true, {}};
        for (Day d : giorni) c.prima[d] = prima;
        e_.cambi.push_back(std::move(c));
        Voce y = voce(x, nuova, prima);
        y.giorni = mostrati(x, giorni);
        y.non_la_fa = true;
        e_.voci.push_back(std::move(y));   // quello che resta si legge alla fine, dal turno com'e' dopo tutte le righe (che_cosa_resta)
    }

    Voce voce(const Dove& x, const Code& nuova, const Code& prima) {
        Voce y;
        y.turno = turno(x).code;
        y.versione = versione(x).number;
        y.una_sola = turno(x).versions.size() == 1;
        y.ruolo = turno(x).role;
        y.corsa = nuova;
        y.al_posto_di = prima;
        for (const LineTrip& t : np_.line_register.trips)
            for (const kzero::LineDeviation& d : t.deviations) y.deviazione = y.deviazione || d.trip == nuova;
        for (const LineTrip& t : vp_.line_register.trips)
            for (const kzero::LineDeviation& d : t.deviations) y.torna = y.torna || (d.trip == prima && !y.deviazione);
        return y;
    }
    std::set<Day> mostrati(const Dove& x, const std::set<Day>& giorni) {
        std::set<Day> g;
        for (Day d : giorni)
            if (d >= np_.manifest.period.from && d <= np_.manifest.period.to && visibile(x, d)) g.insert(d);
        return g;
    }
    // Come finisce, giorno per giorno: il turno aveva una corsa di quella linea e adesso ne ha un'altra, o la stessa con altri orari. Anche quando nel turno non si scrive niente: accorciata
    // una deviazione, quello che aveva gia' tutte e due torna da solo.
    void chi_segue(const Linea& l) {
        ogni_versione([&](const Dove& x) {
            std::map<std::pair<Code, Code>, std::set<Day>> come;
            std::map<Code, Cambio> cambi;
            const ShiftVersion& era = np_.shifts[x.turno].versions[x.versione];
            Code ultima;   // l'ultima che faceva, prima di quel giorno
            auto fino_a = l.prima.begin();
            const auto quale = [&](const std::set<Code>& corse) {
                for (const Code& c : corse)
                    if (ha(era, c)) ultima = c;
            };
            for (Day d : giorni(x)) {
                for (; fino_a != l.prima.end() && fino_a->first < d; ++fino_a) quale(fino_a->second);
                const auto n = l.dopo.find(d), p = l.prima.find(d);
                if (n == l.dopo.end()) continue;
                Code adesso, prima;
                for (const Code& c : n->second)
                    if (ha(versione(x), c)) adesso = c;
                if (p != l.prima.end())
                    for (const Code& c : p->second)
                        if (ha(era, c)) prima = c;
                if (adesso.empty() || (adesso == prima && !l.corretti.count(adesso))) continue;
                come[{adesso, prima}].insert(d);
                Cambio& c = cambi.try_emplace(adesso, Cambio{x.turno, x.versione, adesso, false, {}}).first->second;
                c.prima[d] = p != l.prima.end() ? prima : ultima;
            }
            for (auto& c : cambi) e_.cambi.push_back(std::move(c.second));
            for (const auto& [quali, g] : come) {
                Voce y = voce(x, quali.first, quali.second);
                y.giorni = mostrati(x, g);
                y.aggiunta = !ha(era, quali.first);
                for (const ShiftItem& i : versione(x).items)
                    if (i.is_trip && i.trip.trip.code == quali.first && (i.trip.from || i.trip.to)) y.pezzi.push_back(pezzo_testo(i.trip));
                e_.voci.push_back(std::move(y));
            }
        });
    }

    // Una corsa che se ne va (una deviazione o una versione tolta): le sue attivita', le condizioni, "serve a".
    void togli(const Linea& l) {
        for (const Code& c : l.tolti)
            ogni_versione([&](const Dove& x) {
                ShiftVersion& v = versione(x);
                const bool l_aveva = ha(v, c);
                const std::size_t n = v.items.size();
                bool altro = false;
                v.items.erase(std::remove_if(v.items.begin(), v.items.end(),
                                             [&](ShiftItem& i) {
                                                 if (i.is_trip) return i.trip.trip.code == c;
                                                 kzero::ShiftActivity& a = i.activity;
                                                 if (c_e(a.only_with, c)) return true;
                                                 altro = altro || c_e(a.serves, c) || c_e(a.not_with, c);
                                                 const bool serviva = c_e(a.serves, c);
                                                 via(a.serves, c);
                                                 via(a.not_with, c);
                                                 return serviva && a.serves.empty();   // senza una corsa a cui servire ci sarebbe tutti i giorni
                                             }),
                              v.items.end());
                if (!altro && v.items.size() == n) return;
                cambiata(x);
                if (!l_aveva || ha_una(v, l.elementi)) return;
                // Il turno resta senza la corsa di linea. Va bene solo se ha altre corse, e in quei giorni la corsa la fa un altro o non gira piu' per una scelta scritta.
                bool gira = false;
                for (Day d : giorni(x))
                    if (const auto p = l.prima.find(d); p != l.prima.end() && p->second.count(c)) gira = gira || l.dopo.count(d) > 0;
                const bool ha_altre = std::any_of(v.items.begin(), v.items.end(), [](const ShiftItem& i) { return i.is_trip; });
                if (gira && ha_altre) return;
                const Shift& s = turno(x);
                const std::string togliere = "kzero togli-turno --turno " + s.code + (s.versions.size() > 1 ? " --versione " + std::to_string(v.number) : "");
                throw Ferma(false, "la corsa " + c + " e' usata dal " + nome_turno(s, v) + (ha_altre ? ", e in quei giorni non c'e' un'altra corsa di " + l.era->code + " da mettere al suo posto: prima toglierla da li' (kzero correggi-turno --turno " +
                                                                                                         s.code + " --versione " + std::to_string(v.number) + ", con \"togli: " + c + "\")"
                                                                                                   : ", che ha solo lei" + std::string(gira ? ", e in quei giorni la corsa la fa gia' un altro turno" : "") + ": prima togliere il turno (" + togliere +
                                                                                                         "), poi ripetere questo comando"));
            });
    }

    // Il punto di cambio non c'e' piu': chi fa quale pezzo lo dice una persona, con una riga per turno.
    [[noreturn]] void senza_punto_di_cambio() {
        const Code corsa = mancano_.front().second;
        const kzero::Trip& t = *nidx_.trip(corsa);
        std::set<Dove> chi;
        for (const auto& [x, c] : mancano_)
            if (c == corsa) chi.insert(x);
        // Anche gli altri turni che ne hanno un pezzo: il punto nuovo riguarda tutti e due.
        std::vector<std::string> nomi, righe;
        for (const Dove& x : chi) nomi.push_back(nome_turno(turno(x), versione(x)));
        ogni_versione([&](const Dove& x) {
            bool ne_ha = chi.count(x) > 0;
            for (const ShiftItem& i : versione(x).items) ne_ha = ne_ha || (i.is_trip && i.trip.trip.code == corsa && (i.trip.from || i.trip.to));
            // Una riga per turno, per tutte le sue versioni di quei giorni: se prima si scrive il capo del turno (kzero cambia-turno) i numeri delle versioni cambiano.
            const std::string riga_ = "turno " + turno(x).code + ": pezzo: da LUOGO / a LUOGO";
            if (ne_ha && std::find(righe.begin(), righe.end(), riga_) == righe.end()) righe.push_back(riga_);
        });
        std::vector<std::string> fermate;
        for (const kzero::Passage& p : t.passages) fermate.push_back(p.place.code + " " + kzero::text_from_minutes(p.time));
        std::string m = "il pezzo della corsa che fa il " + elenco(nomi, " e il ") + " comincia o finisce in un passaggio che nella corsa " + corsa + " non si riconosce (il punto di cambio non c'e' piu'). Chi fa quale "
                        "pezzo lo dice chi scrive, con una riga per turno nello stesso comando: ";
        for (std::size_t k = 0; k < righe.size(); ++k) m += (k ? "; " : "") + ("\"" + righe[k] + "\"");
        throw Ferma(true, m + ". I passaggi sono: " + elenco(fermate) + ". Se la corsa la fa uno solo: \"turno " + turno(*chi.begin()).code + ": pezzo: intera\", e per l'altro \"turno ...: non la fa\"");
    }

    const kzero::Package &vp_, &np_;
    const kzero::Index vidx_, nidx_;
    const std::vector<Riga>& righe_;
    std::vector<char> usate_;
    kzero::LineMark segno_;
    std::vector<Shift> turni_;
    std::vector<Linea> linee_;
    std::map<Dove, std::set<Day>> giorni_;
    std::set<Dove> cambiati_;
    std::vector<std::pair<Dove, Code>> mancano_;
    Esito e_;
};

}  // namespace

// --- Le righe ------------------------------------------------------------------------------------------------------------------------

Divise dividi(const std::vector<std::string>& righe) {
    Divise out;
    for (std::size_t k = 0; k < righe.size(); ++k) {
        const int numero = static_cast<int>(k) + 1;
        const auto male = [&](const std::string& perche) { throw turni::RigaSbagliata(numero, perche); };
        const std::size_t due = righe[k].find(':');
        const std::vector<std::string> campo = righe_ns::parole(righe_ns::minuscolo(righe[k].substr(0, due)));
        if (due != std::string::npos && campo.size() == 1 && (campo[0] == "turni" || campo[0] == "margine")) {
            int& dove = campo[0] == "turni" ? out.come_proposto : out.margine;
            const std::string vuole = campo[0] == "turni" ? "come proposto" : "accettato";
            if (righe_ns::minuscolo(righe_ns::pulito(righe[k].substr(due + 1))) != vuole) male("si scrive \"" + campo[0] + ": " + vuole + "\"");
            if (dove) male("\"" + campo[0] + "\" e' scritto due volte");
            dove = numero;
            continue;
        }
        if (due == std::string::npos || campo.empty() || campo[0] != "turno") {
            out.linea.push_back(righe[k]);
            out.numeri.push_back(numero);
            continue;
        }
        Riga r;
        r.numero = numero;
        const std::vector<std::string> nome = righe_ns::parole(righe[k].substr(0, due));
        const auto versione = nome.size() == 4 && campo[2] == "versione" ? righe_ns::intero(nome[3], 100000) : std::nullopt;
        if ((nome.size() != 2 && !versione) || !righe_ns::codice_ok(nome[1])) male("si scrive \"turno CODICE: ...\" o \"turno CODICE versione N: ...\"");
        r.turno = nome[1];
        r.versione = versione.value_or(0);
        const std::string cosa = righe_ns::pulito(righe[k].substr(due + 1));
        const std::string piccolo = righe_ns::minuscolo(cosa);
        if (piccolo == "non la fa") {
            r.cosa = Riga::Cosa::NonLaFa;
        } else if (const std::size_t q = cosa.find(':'); q != std::string::npos && righe_ns::pulito(piccolo.substr(0, q)) == "pezzo") {
            r.cosa = Riga::Cosa::Pezzo;
            const std::string p = righe_ns::pulito(cosa.substr(q + 1));
            if (righe_ns::minuscolo(p) != "intera") r.pezzo = turni::pezzo_di(p, numero);
        } else if (const std::string inizio = righe_ns::parole(piccolo.substr(0, piccolo.find(':'))).empty() ? std::string() : righe_ns::parole(piccolo.substr(0, piccolo.find(':')))[0];
                   inizio == "orario" || inizio == "togli" || inizio == "aggiungi" || inizio == "sostituisci") {
            turni::RigheDelTurno una;
            try {
                una = turni::leggi_righe({cosa}, turni::Righe::Versione);
            } catch (const turni::RigaSbagliata& e) {
                male(e.what());
            }
            una.pezzi.front().riga = numero;
            out.attivita.push_back({r.turno, r.versione, una.pezzi.front()});
            continue;
        } else {
            male("dopo \"turno " + r.turno + ":\" si scrive \"non la fa\", \"pezzo: da LUOGO / a LUOGO\", \"pezzo: intera\", \"orario: ATTIVITA 05:50 / 05:45-05:53\", \"togli: ...\", \"sostituisci ...: attivita: ...\" o "
                 "\"aggiungi attivita: ...\"");
        }
        for (const Riga& x : out.turni)
            if (x.turno == r.turno && x.versione == r.versione && (x.cosa == Riga::Cosa::NonLaFa || r.cosa == Riga::Cosa::NonLaFa))
                male("il turno " + r.turno + " ha gia' la riga " + std::to_string(x.numero) + ": o non la fa, o dice come la fa");
        out.turni.push_back(std::move(r));
    }
    return out;
}

Esito segui(const Lettura& vecchia, const Lettura& nuova, const std::vector<Riga>& righe, const kzero::LineMark& segno) { return Seguito(vecchia, nuova, righe, segno).fai(); }

// --- L'uscita ------------------------------------------------------------------------------------------------------------------------

void che_cosa_resta(Esito& e, const kzero::Package& finito) {
    if (std::none_of(e.voci.begin(), e.voci.end(), [](const Voce& x) { return x.non_la_fa; })) return;
    const kzero::Planner piano(finito);
    for (Voce& x : e.voci) {
        const Shift* s = x.non_la_fa ? piano.index().shift(x.turno) : nullptr;
        if (!s) continue;
        std::map<std::tuple<kzero::Minutes, kzero::Minutes, std::string>, int> sue;   // in ordine di orario, una volta sola
        for (Day d : x.giorni) {
            kzero::ShiftDay sd;
            if (!piano.what_it_does(*s, d, sd) || sd.version->number != x.versione) continue;
            for (const kzero::PlannedItem& i : sd.items)
                if (!i.trip && i.real()) ++sue[{i.start, i.end, kzero::item_words(*i.item, i.start)}];
        }
        x.restano.clear();
        for (const auto& y : sue) x.restano.push_back(std::get<2>(y.first));
    }
}

namespace {
// I giorni che cambiano in quel turno: un periodo non passa sopra a quelli di un'altra voce.
std::set<Day> del_turno(const Esito& e, const Code& turno) {
    std::set<Day> tutti;
    for (const Voce& y : e.voci)
        if (y.turno == turno) tutti.insert(y.giorni.begin(), y.giorni.end());
    return tutti;
}
}  // namespace
Json voci_json(const Esito& e, const std::vector<Json>& orari) {
    Json v = Json::array();
    for (std::size_t k = 0; k < e.voci.size(); ++k) {
        const Voce& x = e.voci[k];
        v.push_back({{"turno", x.turno}, {"versione", x.versione}, {"corsa", x.corsa}, {"al_posto_di", x.al_posto_di == x.corsa || x.al_posto_di.empty() ? Json(nullptr) : Json(x.al_posto_di)}, {"corretta", x.al_posto_di == x.corsa}, {"non_la_fa", x.non_la_fa},
                     {"pezzi", x.pezzi}, {"restano", x.restano}, {"giornate", giorni::json(x.giorni, del_turno(e, x.turno))}, {"orari", k < orari.size() ? orari[k] : Json::array()}});
    }
    return v;
}
std::string voci_testo(const Esito& e, const std::vector<std::string>& orari) {
    if (e.voci.empty()) return "";
    std::string t = "I TURNI CHE SEGUONO (con lo stesso comando):\n";
    for (std::size_t k = 0; k < e.voci.size(); ++k) {
        const Voce& x = e.voci[k];
        const std::set<Day> tutti = del_turno(e, x.turno);
        t += "  - turno " + x.turno + (x.una_sola ? "" : " (versione " + std::to_string(x.versione) + ")") + ", " +
             (x.giorni.empty() ? std::string("nessuna giornata nel periodo del pacchetto") : giorni::testo(x.giorni, tutti, 5)) + ": ";
        if (x.non_la_fa) {
            t += "NON FA la corsa " + x.corsa + ", come scritto" + (x.restano.empty() ? "" : ". In quei giorni si fanno lo stesso: " + elenco(x.restano));
        } else {
            t += "fa la corsa " + x.corsa + (x.corsa == x.al_posto_di ? " con gli orari e le fermate nuovi" : x.al_posto_di.empty() ? "" : " al posto di " + x.al_posto_di);
            if (!x.pezzi.empty()) t += ", " + elenco(x.pezzi, " e ");
        }
        t += ".\n" + (k < orari.size() ? orari[k] : std::string());
    }
    return t;
}

}  // namespace kzero::api::seguono
