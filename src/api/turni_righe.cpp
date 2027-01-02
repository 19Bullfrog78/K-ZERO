// K-Zero API - le righe dei comandi dei turni (vedi turni_righe.hpp).
#include "turni_righe.hpp"

#include <algorithm>
#include <functional>
#include <set>

#include "pacchetto.hpp"
#include "righe_campi.hpp"
#include "tempo.hpp"
#include "turni.hpp"
#include "turni_scrittura.hpp"

namespace kzero::api::turni {

namespace {

using kzero::Code;
using kzero::ShiftItem;
namespace righe_ns = kzero::righe;

constexpr std::size_t kTesto = 300, kNota = 2000;   // come le definizioni "testo" e "nota" dello schema (qui in byte)

struct Riga {   // la riga che si sta leggendo, per i messaggi
    int numero = 0;
    [[noreturn]] void male(const std::string& perche) const { throw RigaSbagliata(numero, perche); }
};

std::string senza_accento(std::string t) {   // "attivita'", "attivita", "attività"
    for (const char* a : {"\xC3\xA0", "a'"})
        if (t.size() > 2 && t.compare(t.size() - 2, 2, a) == 0) t.replace(t.size() - 2, 2, "a");
    return t;
}
bool nessuno(const std::string& v) { return v == "nessuno" || v == "nessuna"; }
Code codice(const std::string& v, const Riga& r, const std::string& cosa) {
    if (!righe_ns::codice_ok(v)) r.male(cosa + " '" + v + "' non e' un codice (lettere senza accenti, cifre, '-', '_' e '.')");
    return v;
}
std::vector<Code> codici(const std::string& v, const Riga& r, const std::string& cosa) {
    std::vector<Code> out;
    for (const std::string& c : righe_ns::dividi(v, ',')) {
        out.push_back(codice(c, r, cosa));
        if (std::count(out.begin(), out.end(), c) > 1) r.male(cosa + " " + c + " e' scritto due volte");
    }
    return out;
}
kzero::Minutes ora(const std::string& v, const Riga& r) {
    const auto m = righe_ns::ora_di(v);
    if (!m) r.male("'" + v + "' non e' un orario HH:MM (al massimo 47:59)");
    return *m;
}
std::pair<kzero::Minutes, kzero::Minutes> dalle_alle(const std::string& v, const Riga& r) {
    const std::vector<std::string> p = righe_ns::dividi(v, '-');
    if (p.size() != 2) r.male("'" + v + "' non e' un orario HH:MM-HH:MM");
    const auto x = std::make_pair(ora(p[0], r), ora(p[1], r));
    if (x.second < x.first) r.male("l'orario " + v + " finisce prima di cominciare (dopo la mezzanotte si continua a contare: 24:15)");
    return x;
}
kzero::Weekdays giorni(std::string v, const Riga& r) {
    kzero::Weekdays w;
    std::replace(v.begin(), v.end(), ',', ' ');
    for (std::string g : righe_ns::parole(v)) {
        while (!g.empty() && g.back() == '\'') g.pop_back();
        if (g.size() > 2 && g.compare(g.size() - 2, 2, "\xC3\xAC") == 0) g.replace(g.size() - 2, 2, "i");
        const auto d = righe_ns::giorno_di(g);
        if (!d) r.male("'" + g + "' non e' un giorno della settimana (lunedi ... domenica)");
        w.add(*d);
    }
    if (w.empty()) r.male("mancano i giorni della settimana");
    return w;
}
std::string testo(const std::string& v, const Riga& r, std::size_t massimo) {
    if (v.empty()) r.male("il testo manca");
    if (v.size() > massimo) r.male("il testo e' troppo lungo (al massimo " + std::to_string(massimo) + " caratteri)");
    return v;
}
// "campo: valore": i due punti di un orario non dividono (es. "sostituisci VUOTO 07:35: attivita: ...").
std::pair<std::string, std::string> campo_e_valore(const std::string& t, const Riga& r) {
    const auto cifra = [&](std::size_t i) { return i < t.size() && t[i] >= '0' && t[i] <= '9'; };
    for (std::size_t i = 0; i < t.size(); ++i)
        if (t[i] == ':' && !(i > 0 && cifra(i - 1) && cifra(i + 1))) return {righe_ns::pulito(t.substr(0, i)), righe_ns::pulito(t.substr(i + 1))};
    r.male("va scritta \"campo: valore\"");
}
// Comincia con quella parola? Restituisce il resto.
std::optional<std::string> dopo(const std::string& t, const std::string& parola) {
    if (t.size() < parola.size() || righe_ns::minuscolo(t.substr(0, parola.size())) != parola) return std::nullopt;
    if (t.size() == parola.size()) return std::string();
    if (t[parola.size()] != ' ' && t[parola.size()] != '\t') return std::nullopt;
    return righe_ns::pulito(t.substr(parola.size()));
}

kzero::TripPoint punto(const std::string& v, const Riga& r) {
    const std::vector<std::string> p = righe_ns::parole(v);
    if (p.empty() || p.size() > 2) r.male("il punto del pezzo e' \"LUOGO\" o \"LUOGO HH:MM\"");
    kzero::TripPoint x;
    x.place.code = codice(p[0], r, "il luogo");
    if (p.size() == 2) x.time = ora(p[1], r);
    return x;
}
// "C-LIN-549 / da F-PRADELLO / a F-VALFONDA-PIAZZA 17:04 / assistente azienda / nota ..."
ShiftItem corsa(const std::string& v, const Riga& r) {
    ShiftItem i;
    i.is_trip = true;
    const std::vector<std::string> p = righe_ns::dividi(v, '/');
    i.trip.trip.code = codice(p[0], r, "la corsa");
    const auto una_volta = [&](bool gia, const char* cosa) {
        if (gia) r.male(std::string("\"") + cosa + "\" e' scritto due volte");
    };
    for (std::size_t k = 1; k < p.size(); ++k) {
        if (const auto x = dopo(p[k], "da")) {
            una_volta(i.trip.from.has_value(), "da");
            i.trip.from = punto(*x, r);
        } else if (const auto y = dopo(p[k], "a")) {
            una_volta(i.trip.to.has_value(), "a");
            i.trip.to = punto(*y, r);
        } else if (const auto z = dopo(p[k], "assistente")) {
            una_volta(i.trip.escort.has_value(), "assistente");
            const std::string chi = righe_ns::minuscolo(*z);
            if (chi != "azienda" && chi != "committente") r.male("l'assistente lo da' \"azienda\" o \"committente\"");
            i.trip.escort = chi == "azienda" ? kzero::EscortProvider::Company : kzero::EscortProvider::Client;
        } else if (dopo(p[k], "nota")) {   // la nota va in fondo: puo' avere delle barre
            const std::size_t dove = v.find(p[k]);
            i.trip.note = testo(*dopo(v.substr(dove), "nota"), r, kNota);
            break;
        } else {
            r.male("\"" + p[k] + "\" non si legge: dopo la corsa si scrive \"da LUOGO\", \"a LUOGO\", \"assistente azienda\", \"nota ...\"");
        }
    }
    return i;
}
std::vector<kzero::Ref> riferimenti(const std::vector<Code>& v) {
    std::vector<kzero::Ref> out;
    for (const Code& c : v) out.push_back({c, {}});
    return out;
}
std::vector<Code> codici_di(const std::vector<kzero::Ref>& v) {
    std::vector<Code> out;
    for (const kzero::Ref& r : v) out.push_back(r.code);
    return out;
}
// "VUOTO / L-RIMESSA / verso F-STAZIONE / 07:35-07:45 / km vuoti 1 / calendario CAL / giorni martedi / serve a C1, C2 / vale con C3 / non vale con C4 / nota ..."
ShiftItem attivita(const std::string& v, const Riga& r) {
    ShiftItem i;
    i.is_trip = false;
    kzero::ShiftActivity& a = i.activity;
    const std::vector<std::string> p = righe_ns::dividi(v, '/');
    if (p.size() < 3) r.male("un'attivita' si scrive \"TIPO / LUOGO / HH:MM-HH:MM\" (e poi, se servono, verso, km vuoti, calendario, giorni, serve a, nota)");
    a.type.code = codice(p[0], r, "l'attivita'");
    a.place.code = codice(p[1], r, "il luogo");
    std::set<std::string> visti;
    const auto una_volta = [&](const char* cosa) {
        if (!visti.insert(cosa).second) r.male(std::string("\"") + cosa + "\" e' scritto due volte");
    };
    for (std::size_t k = 2; k < p.size(); ++k) {
        if (const auto x = dopo(p[k], "verso")) {
            una_volta("verso");
            a.to_place = kzero::Ref{codice(*x, r, "il luogo"), {}};
        } else if (const auto y = dopo(p[k], "km vuoti")) {
            una_volta("km vuoti");
            const auto km = righe_ns::km_di(*y);
            if (!km) r.male("i km vuoti sono un numero (es. 1,5)");
            a.empty_km = *km;
        } else if (const auto z = dopo(p[k], "calendario")) {
            una_volta("calendario");
            a.calendar = kzero::Ref{codice(*z, r, "il calendario"), {}};
        } else if (const auto g = dopo(p[k], "giorni")) {
            una_volta("giorni");
            a.days = giorni(*g, r);
        } else if (const auto s = dopo(p[k], "serve a")) {
            una_volta("serve a");
            a.serves = riferimenti(codici(*s, r, "la corsa"));
        } else if (const auto con = dopo(p[k], "vale con")) {
            una_volta("vale con");
            a.only_with = riferimenti(codici(*con, r, "la corsa"));
        } else if (const auto non = dopo(p[k], "non vale con")) {
            una_volta("non vale con");
            a.not_with = riferimenti(codici(*non, r, "la corsa"));
        } else if (dopo(p[k], "nota")) {
            const std::size_t dove = v.find(p[k]);
            a.note = testo(*dopo(v.substr(dove), "nota"), r, kNota);
            break;
        } else if (!p[k].empty() && p[k][0] >= '0' && p[k][0] <= '9') {
            una_volta("orario");
            std::tie(a.start, a.end) = dalle_alle(p[k], r);
        } else {
            r.male("\"" + p[k] + "\" non si legge: si scrive \"verso LUOGO\", \"HH:MM-HH:MM\", \"km vuoti N\", \"calendario CODICE\", \"giorni ...\", \"serve a CORSA\", \"vale con CORSA\", \"non vale con CORSA\", \"nota ...\"");
        }
    }
    if (!visti.count("orario")) r.male("manca l'orario dell'attivita' (HH:MM-HH:MM)");
    return i;
}
ShiftItem elemento(const std::string& riga, const Riga& r) {
    const auto [campo, valore] = campo_e_valore(riga, r);
    const std::string c = senza_accento(righe_ns::minuscolo(campo));
    if (c == "corsa") return corsa(valore, r);
    if (c == "attivita") return attivita(valore, r);
    r.male("qui va \"corsa: ...\" o \"attivita: ...\"");
}
// "VUOTO 07:35", "C-LIN-549", "VUOTO 07:35 / calendario CAL-SCUOLA / numero 2"
Riferimento riferimento(const std::vector<std::string>& p, const Riga& r) {
    Riferimento x;
    const std::vector<std::string> primo = righe_ns::parole(p[0]);
    if (primo.empty() || primo.size() > 2) r.male("un elemento si indica con il codice e, se serve, l'ora d'inizio (es. \"VUOTO 07:35\", \"C-LIN-549\")");
    x.codice = codice(primo[0], r, "l'elemento");
    if (primo.size() == 2) x.ora = ora(primo[1], r);
    for (std::size_t k = 1; k < p.size(); ++k) {
        const std::string m = righe_ns::minuscolo(p[k]);
        if (const auto l = dopo(p[k], "luogo")) x.luogo = codice(*l, r, "il luogo");
        else if (const auto v = dopo(p[k], "verso")) x.verso = codice(*v, r, "il luogo");
        else if (m == "senza calendario") x.calendario = Code();
        else if (const auto c = dopo(p[k], "calendario")) x.calendario = codice(*c, r, "il calendario");
        else if (m == "senza giorni") x.giorni = kzero::Weekdays();
        else if (const auto g = dopo(p[k], "giorni")) x.giorni = giorni(*g, r);
        else if (m == "senza vale con") x.vale_con = std::vector<Code>();
        else if (const auto con = dopo(p[k], "vale con")) x.vale_con = codici(*con, r, "la corsa");
        else if (const auto non = dopo(p[k], "non vale con")) x.non_vale_con = codici(*non, r, "la corsa");
        else if (const auto f = dopo(p[k], "fine")) x.fine = ora(*f, r);
        else if (const auto n = dopo(p[k], "numero")) {
            const auto q = righe_ns::intero(*n, 1000);
            if (!q || *q == 0) r.male("\"numero\" e' da 1 in su");
            x.numero = *q;
        } else r.male("\"" + p[k] + "\" non si legge: un elemento si distingue con \"luogo\", \"verso\", \"calendario\", \"giorni\", \"vale con\", \"non vale con\", \"fine\" o \"numero\"");
    }
    return x;
}

bool stessi_giorni(const kzero::Weekdays& a, const kzero::Weekdays& b) { return giorni_json(a) == giorni_json(b); }

std::vector<std::size_t> quali(const std::vector<ShiftItem>& elementi, const Riferimento& x, const kzero::Index& idx) {
    std::vector<std::size_t> out;
    for (std::size_t k = 0; k < elementi.size(); ++k) {
        const ShiftItem& i = elementi[k];
        if ((i.is_trip ? i.trip.trip.code : i.activity.type.code) != x.codice) continue;
        const Orari o = orari_di(i, idx);
        if ((x.ora && o.inizio != x.ora) || (x.fine && o.fine != x.fine)) continue;
        const std::string luogo = i.is_trip ? (i.trip.from ? i.trip.from->place.code : Code()) : i.activity.place.code;
        const std::string verso = i.is_trip ? (i.trip.to ? i.trip.to->place.code : Code()) : (i.activity.to_place ? i.activity.to_place->code : Code());
        if ((x.luogo && luogo != *x.luogo) || (x.verso && verso != *x.verso)) continue;
        if (x.calendario && (i.is_trip || !i.activity.calendar ? Code() : i.activity.calendar->code) != *x.calendario) continue;
        if (x.giorni && !stessi_giorni(i.is_trip || !i.activity.days ? kzero::Weekdays() : *i.activity.days, *x.giorni)) continue;
        if (x.vale_con && (i.is_trip ? std::vector<Code>() : codici_di(i.activity.only_with)) != *x.vale_con) continue;
        if (x.non_vale_con && (i.is_trip ? std::vector<Code>() : codici_di(i.activity.not_with)) != *x.non_vale_con) continue;
        out.push_back(k);
    }
    if (x.numero) {
        if (static_cast<std::size_t>(x.numero) > out.size()) return {};
        return {out[static_cast<std::size_t>(x.numero) - 1]};
    }
    return out;
}

}  // namespace

std::string giorni_scritti(const kzero::Weekdays& w) {
    std::string t;
    for (int g = 0; g < 7; ++g)
        if (w.has(static_cast<kzero::Weekday>(g))) t += (t.empty() ? "" : ", ") + std::string(nome_giorno(g));
    return t;
}
kzero::Weekdays giorni_da(const std::string& testo) { return giorni(testo, Riga()); }

Orari orari_di(const ShiftItem& i, const kzero::Index& idx) {
    if (!i.is_trip) return {i.activity.start, i.activity.end};
    const kzero::Trip* t = idx.trip(i.trip.trip.code);
    if (!t || t->passages.empty()) return {};
    const kzero::PartResolution p = kzero::resolve_part(i.trip, *t);
    if (p.problem != kzero::PartProblem::None) return {};
    return {t->passages[p.from].time, t->passages[p.to].time};
}

std::string riga_dell_attivita(const kzero::ShiftActivity& a) {
    std::string t = "attivita: " + a.type.code + " / " + a.place.code;
    if (a.to_place) t += " / verso " + a.to_place->code;
    t += " / " + kzero::text_from_minutes(a.start) + "-" + kzero::text_from_minutes(a.end);
    if (a.empty_km) {
        std::string km = JsonDati(*a.empty_km).dump();
        if (km.size() > 2 && km.compare(km.size() - 2, 2, ".0") == 0) km.erase(km.size() - 2);
        std::replace(km.begin(), km.end(), '.', ',');
        t += " / km vuoti " + km;
    }
    if (a.calendar) t += " / calendario " + a.calendar->code;
    if (a.days) t += " / giorni " + giorni_scritti(*a.days);
    for (const auto& [come, corse] : {std::make_pair(" / serve a ", &a.serves), std::make_pair(" / vale con ", &a.only_with), std::make_pair(" / non vale con ", &a.not_with)})
        for (std::size_t k = 0; k < corse->size(); ++k) t += (k ? ", " : come) + (*corse)[k].code;
    if (!a.note.empty()) {   // in fondo: puo' avere delle barre
        t += " / nota " + a.note;
        std::replace(t.begin(), t.end(), '\n', ' ');   // una nota scritta a mano nel file puo' andare a capo, una riga dell'ingresso no
    }
    return t;
}
std::string riga_della_corsa(const kzero::ShiftTrip& c) {
    std::string t = "corsa: " + c.trip.code;
    const auto punto = [&](const char* quale, const std::optional<kzero::TripPoint>& p) {
        if (p) t += std::string(" / ") + quale + " " + p->place.code + (p->time ? " " + kzero::text_from_minutes(*p->time) : "");
    };
    punto("da", c.from);
    punto("a", c.to);
    if (c.escort) t += std::string(" / assistente ") + (*c.escort == kzero::EscortProvider::Company ? "azienda" : "committente");
    return t;
}
std::string come_si_indica(const std::vector<ShiftItem>& elementi, std::size_t k, const kzero::Index& idx) {
    const ShiftItem& i = elementi[k];
    const Orari o = orari_di(i, idx);
    Riferimento x;
    x.codice = i.is_trip ? i.trip.trip.code : i.activity.type.code;
    std::string t = x.codice;
    const auto solo = [&] { return quali(elementi, x, idx).size() == 1; };
    if (i.is_trip && solo()) return t;   // un'attivita' ha sempre la sua ora: di "VUOTO" ce ne sono molti, e altri possono arrivare
    if (o.inizio) {
        x.ora = o.inizio;
        t += " " + kzero::text_from_minutes(*o.inizio);
    }
    // Quello che distingue, una cosa alla volta, solo se toglie qualche altro elemento.
    const auto prova = [&](const std::string& coda, const std::function<void(Riferimento&)>& f) {
        if (solo()) return;
        Riferimento y = x;
        f(y);
        if (quali(elementi, y, idx).size() == quali(elementi, x, idx).size()) return;
        x = y;
        t += " / " + coda;
    };
    const Code luogo = i.is_trip ? (i.trip.from ? i.trip.from->place.code : Code()) : i.activity.place.code;
    const Code verso = i.is_trip ? (i.trip.to ? i.trip.to->place.code : Code()) : (i.activity.to_place ? i.activity.to_place->code : Code());
    if (!luogo.empty()) prova("luogo " + luogo, [&](Riferimento& y) { y.luogo = luogo; });
    if (!verso.empty()) prova("verso " + verso, [&](Riferimento& y) { y.verso = verso; });
    const Code calendario = i.is_trip || !i.activity.calendar ? Code() : i.activity.calendar->code;
    prova(calendario.empty() ? "senza calendario" : "calendario " + calendario, [&](Riferimento& y) { y.calendario = calendario; });
    const kzero::Weekdays g = i.is_trip || !i.activity.days ? kzero::Weekdays() : *i.activity.days;
    prova(g.empty() ? "senza giorni" : "giorni " + giorni_scritti(g), [&](Riferimento& y) { y.giorni = g; });
    // K-049: le condizioni. Un elenco vuoto si dice solo per "vale con": di due attivita' una sola e' di solito quella dei giorni di una corsa.
    const auto elenco = [](const std::vector<Code>& v) {
        std::string e;
        for (const Code& c : v) e += (e.empty() ? "" : ", ") + c;
        return e;
    };
    const std::vector<Code> con = i.is_trip ? std::vector<Code>() : codici_di(i.activity.only_with), non = i.is_trip ? std::vector<Code>() : codici_di(i.activity.not_with);
    prova(con.empty() ? "senza vale con" : "vale con " + elenco(con), [&](Riferimento& y) { y.vale_con = con; });
    if (!non.empty()) prova("non vale con " + elenco(non), [&](Riferimento& y) { y.non_vale_con = non; });
    if (o.fine) prova("fine " + kzero::text_from_minutes(*o.fine), [&](Riferimento& y) { y.fine = o.fine; });
    if (!solo()) {
        const std::vector<std::size_t> v = quali(elementi, x, idx);
        t += " / numero " + std::to_string(std::find(v.begin(), v.end(), k) - v.begin() + 1);
    }
    return t;
}

std::string in_parole(const ShiftItem& i, const kzero::Index& idx) {
    const Orari o = orari_di(i, idx);
    const std::string quando = o.inizio ? kzero::text_from_minutes(*o.inizio) : std::string();
    if (i.is_trip) return "la corsa " + i.trip.trip.code + (quando.empty() ? "" : " (" + quando + ")");
    return "l'attivita' " + i.activity.type.code + " delle " + quando;
}

kzero::ShiftTrip pezzo_di(const std::string& testo, int riga) {
    Riga r;
    r.numero = riga;
    kzero::ShiftTrip x = corsa("C / " + testo, r).trip;
    if (x.escort || !x.note.empty() || (!x.from && !x.to)) r.male("un pezzo si scrive \"da LUOGO / a LUOGO\"; la corsa intera \"intera\"");
    x.trip.code.clear();
    return x;
}

RigheDelTurno leggi_righe(const std::vector<std::string>& righe, Righe quali) {
    RigheDelTurno out;
    std::set<std::string> visti;
    Riga r;
    int prima_intera = 0;
    for (const std::string& t : righe) {
        ++r.numero;
        const auto letta = campo_e_valore(t, r);
        const std::string &campo = letta.first, &valore = letta.second;   // non [campo, valore]: li usano le funzioni qui sotto (C++17)
        const std::string c = senza_accento(righe_ns::minuscolo(campo));
        const auto solo = [&](std::initializer_list<Righe> chi) {
            if (std::find(chi.begin(), chi.end(), quali) == chi.end()) r.male("\"" + campo + "\" non e' tra i valori che questo comando legge");
            if (!visti.insert(c).second) r.male("\"" + campo + "\" e' scritto due volte");
            if (valore.empty()) r.male("manca il valore di \"" + campo + "\"");
        };
        const auto contenuto = {Righe::Nuovo, Righe::Cambia, Righe::Versione};
        const bool pezzi = quali == Righe::Cambia || quali == Righe::Versione;
        const auto un_elemento = [&] {   // righe intere e modifiche a pezzi non insieme
            if (quali == Righe::Turno) r.male("\"" + campo + "\" non e' tra i valori che questo comando legge: per il contenuto serve --versione");
        };
        if (c == "nome") {
            solo({Righe::Nuovo, Righe::Turno});
            out.nome = nessuno(righe_ns::minuscolo(valore)) ? std::string() : testo(valore, r, kTesto);
        } else if (c == "azienda" || c == "ruolo") {
            if (quali == Righe::Nuovo) r.male("l'azienda e il ruolo si scrivono con --azienda e --ruolo");
            out.azienda_o_ruolo = true;
        } else if (c == "mezzo") {
            solo(contenuto);
            const std::string m = righe_ns::minuscolo(valore);
            if (m == "abituale") out.mezzo = kzero::ShiftVehicleMode::Usual;
            else if (m == "da assegnare" || m == "da_assegnare") out.mezzo = kzero::ShiftVehicleMode::ToAssign;
            else if (m == "nessuno") out.mezzo = kzero::ShiftVehicleMode::None;
            else {
                out.mezzo = kzero::ShiftVehicleMode::Specific;
                out.codice_mezzo = codice(valore, r, "il mezzo");
            }
        } else if (c == "inizio") {
            solo(contenuto);
            out.inizio = codice(valore, r, "il luogo");
        } else if (c == "fine") {
            solo(contenuto);
            out.fine = codice(valore, r, "il luogo");
        } else if (c == "calendario") {
            solo(contenuto);
            out.calendario = codice(valore, r, "il calendario");
        } else if (c == "competenze") {
            solo(contenuto);
            out.competenze = nessuno(righe_ns::minuscolo(valore)) ? std::vector<Code>() : codici(valore, r, "la competenza");
        } else if (c == "nota") {
            solo(contenuto);
            out.nota = nessuno(righe_ns::minuscolo(valore)) ? std::string() : testo(valore, r, kNota);
        } else if (c == "dal" || c == "al") {
            if (quali == Righe::Nuovo || quali == Righe::Cambia) r.male("le date si scrivono con --dal e --al");
            solo({Righe::Versione});
            std::optional<kzero::Day> d;
            if (!nessuno(righe_ns::minuscolo(valore)) && !(d = kzero::day_from_text(valore))) r.male("'" + valore + "' non e' una data AAAA-MM-GG (o \"nessuno\")");
            (c == "dal" ? out.dal : out.al) = d;
        } else if (c == "giorni") {
            if (quali == Righe::Nuovo || quali == Righe::Cambia) r.male("i giorni della settimana si scrivono con --giorni");
            solo({Righe::Versione});
            out.giorni = righe_ns::minuscolo(valore) == "tutti" ? std::nullopt : std::optional<kzero::Weekdays>(giorni(valore, r));
        } else if (c == "corsa" || c == "attivita") {
            un_elemento();
            out.elementi.push_back(c == "corsa" ? corsa(valore, r) : attivita(valore, r));
            if (!prima_intera) prima_intera = r.numero;
        } else if (c == "aggiungi corsa" || c == "aggiungi attivita" || c == "togli" || c == "orario" || dopo(campo, "sostituisci")) {
            un_elemento();
            if (!pezzi) r.male("in un turno nuovo gli elementi si scrivono interi (\"corsa: ...\", \"attivita: ...\")");
            Pezzo p;
            p.riga = r.numero;
            if (valore.empty()) r.male("manca il valore di \"" + campo + "\"");
            if (c == "togli") {
                p.cosa = Pezzo::Cosa::Togli;
                p.quale = riferimento(righe_ns::dividi(valore, '/'), r);
            } else if (c == "orario") {
                p.cosa = Pezzo::Cosa::Orario;
                std::vector<std::string> v = righe_ns::dividi(valore, '/');
                if (v.size() < 2) r.male("si scrive \"orario: VUOTO 07:35 / 07:40-07:50\"");
                std::tie(p.dalle, p.alle) = dalle_alle(v.back(), r);
                v.pop_back();
                p.quale = riferimento(v, r);
            } else if (const auto quale = dopo(campo, "sostituisci")) {
                p.cosa = Pezzo::Cosa::Sostituisci;
                p.quale = riferimento(righe_ns::dividi(*quale, '/'), r);
                p.nuovo = elemento(valore, r);
            } else {
                p.nuovo = c == "aggiungi corsa" ? corsa(valore, r) : attivita(valore, r);
            }
            out.pezzi.push_back(std::move(p));
        } else {
            r.male("\"" + campo + "\" non e' tra i valori che questo comando legge");
        }
        if (prima_intera && !out.pezzi.empty())
            r.male("le righe intere (\"corsa\", \"attivita\") mettono tutti gli elementi da capo, quelle a pezzi (\"aggiungi\", \"togli\", \"sostituisci\", \"orario\") ne cambiano alcuni: o le une o le altre");
    }
    return out;
}

namespace {

[[noreturn]] void no(const std::string& m) { throw RigaNonAmmessa(m); }

// I codici ci sono, e il pezzo di corsa si trova: detto qui, prima di mettere in ordine.
void ci_sono(const ShiftItem& i, const kzero::Shift& s, const kzero::Index& idx) {
    const auto luogo = [&](const Code& c) {
        if (!idx.place(c)) no("il luogo " + c + " non c'e' (luoghi.json)");
    };
    if (i.is_trip) {
        const kzero::Trip* t = idx.trip(i.trip.trip.code);
        if (!t) no("la corsa " + i.trip.trip.code + " non c'e' (corse.json)");
        for (const auto* p : {&i.trip.from, &i.trip.to})
            if (*p) luogo((*p)->place.code);
        const kzero::PartResolution p = kzero::resolve_part(i.trip, *t);
        const std::string dove = p.bad ? p.bad->place.code : std::string();
        if (p.problem == kzero::PartProblem::PlaceNotOnTrip) no("la corsa " + t->code + " non passa da " + dove + (p.bad->time ? " alle " + kzero::text_from_minutes(*p.bad->time) : ""));
        if (p.problem == kzero::PartProblem::Ambiguous) {
            std::string volte;
            for (const kzero::Passage& x : t->passages)
                if (x.place.code == dove) volte += (volte.empty() ? "" : ", ") + dove + " " + kzero::text_from_minutes(x.time);
            no("la corsa " + t->code + " passa da " + dove + " piu' volte: scrivere anche l'ora (" + volte + ")");
        }
        if (p.problem == kzero::PartProblem::Reversed) no("il pezzo della corsa " + t->code + " finisce a " + dove + " prima di cominciare (o nello stesso passaggio)");
        return;
    }
    const kzero::ShiftActivity& a = i.activity;
    const kzero::CompanySettings* az = idx.settings(s.company.code);
    if (!az || !kzero::CompanySettings::find_in(az->activities, a.type.code))
        no("l'azienda " + s.company.code + " non ha l'attivita' " + a.type.code + " (aziende.json, attivita)");
    luogo(a.place.code);
    if (a.to_place) luogo(a.to_place->code);
    if (a.calendar && !idx.calendar(a.calendar->code)) no("il calendario " + a.calendar->code + " non c'e' (calendari.json)");
    for (const auto& [come, corse] : {std::make_pair("serve a", &a.serves), std::make_pair("vale con", &a.only_with), std::make_pair("non vale con", &a.not_with)})
        for (const kzero::Ref& c : *corse)
            if (!idx.trip(c.code)) no("la corsa " + c.code + " di \"" + come + "\" non c'e' (corse.json)");
}

std::size_t trova(const std::vector<ShiftItem>& elementi, const Pezzo& p, const std::string& cosa, const kzero::Index& idx) {
    const std::vector<std::size_t> v = quali(elementi, p.quale, idx);
    const std::string riga = " (riga " + std::to_string(p.riga) + ")";
    if (v.size() == 1) return v[0];
    std::vector<std::string> scelte;
    if (v.empty()) {
        for (std::size_t k = 0; k < elementi.size(); ++k) scelte.push_back(come_si_indica(elementi, k, idx));
        std::string t;
        for (const std::string& x : scelte) t += (t.empty() ? "" : "; ") + x;
        no("nel turno non c'e' " + p.quale.codice + (p.quale.ora ? " " + kzero::text_from_minutes(*p.quale.ora) : "") + riga + ". Ci sono: " + t);
    }
    std::string t;
    for (std::size_t k : v) t += (t.empty() ? "" : "; ") + ("\"" + cosa + come_si_indica(elementi, k, idx) + "\"");
    no("\"" + p.quale.codice + (p.quale.ora ? " " + kzero::text_from_minutes(*p.quale.ora) : "") + "\" indica piu' di un elemento" + riga + ": scrivere uno di questi: " + t);
}

// Una corsa tolta a cui serve l'attivita' a: le righe da scrivere, intere, con le sole corse che restano (ci_sono). quale: come si indica l'attivita' com'era nel turno (vuoto: e' una riga di
// questa scrittura); riga: quella del comando che la cambia gia' (0: nessuna); a_pezzi: il comando cambia il turno a pezzi, e un elemento nuovo si scrive "aggiungi ...".
std::string senza_la_corsa(kzero::ShiftActivity a, const std::set<Code>& ci_sono, const std::string& quale, int riga, bool a_pezzi) {
    a.serves.erase(std::remove_if(a.serves.begin(), a.serves.end(), [&](const kzero::Ref& x) { return !ci_sono.count(x.code); }), a.serves.end());
    const std::string senza = riga_dell_attivita(a);
    if (quale.empty()) return "togliere anche la riga dell'attivita', o scriverla cosi': \"" + std::string(a_pezzi ? "aggiungi " : "") + senza + "\"";
    return (riga ? "al posto della riga " + std::to_string(riga) + " serve una di queste: \"" : std::string("nella stessa scrittura serve anche una di queste righe: \"")) + "togli: " + quale +
           "\" oppure \"sostituisci " + quale + ": " + senza + "\"";
}

// Le corse che questa scrittura toglie, e le attivita' che non tocca ma che valgono, o non valgono, solo nei loro giorni (K-049): le righe che le sistemano, tutte insieme. Senza una corsa
// a cui servire, o senza la corsa con cui valgono, se ne vanno; se no restano senza nominarla.
std::vector<std::string> legate_alle_tolte(const std::vector<ShiftItem>& dopo, const std::vector<std::pair<std::string, int>>& com_era, const std::set<Code>& tolte) {
    std::vector<std::string> righe;
    bool condizioni = false;
    for (std::size_t k = 0; k < dopo.size(); ++k) {
        if (dopo[k].is_trip || com_era[k].first.empty() || com_era[k].second) continue;   // nuova, o gia' cambiata da una riga
        kzero::ShiftActivity a = dopo[k].activity;
        const auto senza = [&](std::vector<kzero::Ref>& corse) {
            const std::size_t n = corse.size();
            corse.erase(std::remove_if(corse.begin(), corse.end(), [&](const kzero::Ref& x) { return tolte.count(x.code) > 0; }), corse.end());
            return corse.size() != n;
        };
        const bool serviva = senza(a.serves), con = senza(a.only_with), non = senza(a.not_with);
        if (!serviva && !con && !non) continue;
        condizioni = condizioni || con || non;
        righe.push_back(con || (serviva && a.serves.empty()) ? "togli: " + com_era[k].first : "sostituisci " + com_era[k].first + ": " + riga_dell_attivita(a));
    }
    return condizioni ? righe : std::vector<std::string>();   // solo "serve a": lo dice il rifiuto di sempre
}

}  // namespace

std::size_t trova_uno(const std::vector<ShiftItem>& elementi, const Pezzo& p, const kzero::Index& idx) {
    return trova(elementi, p, p.cosa == Pezzo::Cosa::Togli ? "togli: " : p.cosa == Pezzo::Cosa::Orario ? "orario: " : "sostituisci ", idx);
}
bool ce_n_e(const std::vector<ShiftItem>& elementi, const Riferimento& r, const kzero::Index& idx) { return !quali(elementi, r, idx).empty(); }
void ci_sono_i_codici(const ShiftItem& i, const kzero::Shift& s, const kzero::Index& idx) { ci_sono(i, s, idx); }

void applica(kzero::ShiftVersion& v, const RigheDelTurno& r, const kzero::Shift& s, const kzero::Index& idx, std::vector<std::string>& cosa) {
    const kzero::ShiftVersion prima = v;
    const JsonDati era = contenuto_json(v);
    if (r.calendario) {
        if (!idx.calendar(*r.calendario)) no("il calendario " + *r.calendario + " non c'e' (calendari.json)");
        v.calendar = {*r.calendario, {}};
    }
    for (const auto& [da, a] : {std::make_pair(&r.inizio, &v.start_place), std::make_pair(&r.fine, &v.end_place)})
        if (*da) {
            if (!idx.place(**da)) no("il luogo " + **da + " non c'e' (luoghi.json)");
            *a = {**da, {}};
        }
    if (r.mezzo) {
        v.vehicle_mode = *r.mezzo;
        v.vehicle.reset();
        if (*r.mezzo == kzero::ShiftVehicleMode::Specific) {
            if (!idx.vehicle(r.codice_mezzo)) no("il mezzo " + r.codice_mezzo + " non c'e' (mezzi.json)");
            v.vehicle = kzero::Ref{r.codice_mezzo, {}};
        }
    }
    if (r.competenze) {
        const kzero::CompanySettings* az = idx.settings(s.company.code);
        v.competences.clear();
        for (const Code& c : *r.competenze) {
            if (!az || !kzero::CompanySettings::find_in(az->competences, c)) no("l'azienda " + s.company.code + " non ha la competenza " + c + " (aziende.json, competenze)");
            v.competences.push_back({c, {}});
        }
    }
    if (r.nota) v.note = *r.nota;
    if (!r.elementi.empty() || !r.pezzi.empty()) {
        std::vector<ShiftItem> dopo_;
        std::vector<std::pair<std::string, int>> com_era;   // degli elementi di dopo_ che c'erano gia': come si indicano, e la riga che li cambia (0: nessuna)
        if (!r.elementi.empty()) {
            dopo_ = r.elementi;
        } else {
            // Tutte le righe parlano del turno com'era: prima si trova ogni elemento, poi si cambia.
            enum class Fine { Resta, Tolto };
            std::vector<Fine> fine(v.items.size(), Fine::Resta);
            std::vector<int> toccato(v.items.size(), 0);
            std::vector<ShiftItem> cambiati = v.items, nuovi;
            for (const Pezzo& p : r.pezzi) {
                if (p.cosa == Pezzo::Cosa::Aggiungi) {
                    nuovi.push_back(p.nuovo);
                    continue;
                }
                const char* scrivere = p.cosa == Pezzo::Cosa::Togli ? "togli: " : p.cosa == Pezzo::Cosa::Orario ? "orario: " : "sostituisci ";
                const std::size_t k = trova(v.items, p, scrivere, idx);
                if (toccato[k]) no("le righe " + std::to_string(toccato[k]) + " e " + std::to_string(p.riga) + " cambiano tutte e due " + in_parole(v.items[k], idx) + ": una riga sola per elemento");
                toccato[k] = p.riga;
                if (p.cosa == Pezzo::Cosa::Togli) {
                    fine[k] = Fine::Tolto;
                } else if (p.cosa == Pezzo::Cosa::Sostituisci) {
                    cambiati[k] = p.nuovo;
                } else {
                    if (v.items[k].is_trip) no("l'orario di una corsa (" + v.items[k].trip.trip.code + ") non e' nel turno: si cambia la corsa (kzero cambia-corsa-linea per una linea)");
                    cambiati[k].activity.start = p.dalle;
                    cambiati[k].activity.end = p.alle;
                }
            }
            for (std::size_t k = 0; k < cambiati.size(); ++k)
                if (fine[k] == Fine::Resta) {
                    dopo_.push_back(std::move(cambiati[k]));
                    com_era.push_back({come_si_indica(v.items, k, idx), toccato[k]});
                }
            dopo_.insert(dopo_.end(), nuovi.begin(), nuovi.end());
            if (dopo_.empty()) no("il turno resterebbe senza corse e attivita': per toglierlo c'e' kzero togli-turno, per farlo finire kzero fine-turno");
        }
        for (const ShiftItem& i : dopo_) ci_sono(i, s, idx);
        com_era.resize(dopo_.size());
        std::set<Code> corse;
        for (const ShiftItem& i : dopo_)
            if (i.is_trip) corse.insert(i.trip.trip.code);
        std::set<Code> tolte;
        for (const ShiftItem& i : v.items)
            if (i.is_trip && !corse.count(i.trip.trip.code)) tolte.insert(i.trip.trip.code);
        if (const std::vector<std::string> servono = legate_alle_tolte(dopo_, com_era, tolte); !servono.empty()) {
            std::string t, quali;
            for (const std::string& x : servono) t += (t.empty() ? "" : "; ") + ("\"" + x + "\"");
            for (const Code& c : tolte) quali += (quali.empty() ? "" : ", ") + c;
            no("nel turno resterebbero delle attivita' legate ai giorni " + std::string(tolte.size() == 1 ? "della corsa " : "delle corse ") + quali + ", che si toglie: nella stessa scrittura servono anche " +
               (servono.size() == 1 ? "questa riga: " : "queste righe: ") + t);
        }
        for (std::size_t k = 0; k < dopo_.size(); ++k)
            if (const ShiftItem& i = dopo_[k]; !i.is_trip)
                for (const kzero::Ref& c : i.activity.serves)
                    if (!corse.count(c.code))
                        no(in_parole(i, idx) + " serve alla corsa " + c.code + ", che nel turno " +
                           (kzero::version_uses_trip(prima, c.code) ? "non ci sarebbe piu': " + senza_la_corsa(i.activity, corse, com_era[k].first, com_era[k].second, r.elementi.empty())
                                                                    : "non c'e': prima mettere la corsa, o toglierla da \"serve a\""));
        // L'ordine: l'ora d'inizio, poi quella di fine; a parita' resta quello di prima.
        std::stable_sort(dopo_.begin(), dopo_.end(), [&](const ShiftItem& a, const ShiftItem& b) {
            const Orari x = orari_di(a, idx), y = orari_di(b, idx);
            return std::make_pair(*x.inizio, *x.fine) < std::make_pair(*y.inizio, *y.fine);
        });
        v.items = std::move(dopo_);
    }
    const JsonDati e = contenuto_json(v);
    for (const char* campo : {"calendario", "mezzo", "inizio", "fine", "elementi", "competenze_richieste", "nota"})
        if (era.contains(campo) != e.contains(campo) || (e.contains(campo) && era.at(campo) != e.at(campo))) cosa.push_back(campo);
}

}  // namespace kzero::api::turni
