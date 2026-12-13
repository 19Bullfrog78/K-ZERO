// K-Zero - schede persona (K-031): vedi schede_persona.hpp.
#include "schede_persona.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <set>
#include <stdexcept>
#include <tuple>

#include "case_persona.hpp"
#include "elenco.hpp"
#include "ricerca.hpp"
#include "schede.hpp"

namespace kzero {

namespace {

const char* const kGiorni[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
// Al massimo 300 byte: la misura dei testi del formato.
constexpr std::size_t kTestoMassimo = 300;

std::string pulito(const std::string& s) { return clean_cell(s); }
bool stessa_parola(const std::string& a, const std::string& b) {
    const std::string x = normalize_name(a);
    return !x.empty() && x == normalize_name(b);
}
bool una_di(const std::string& t, const std::vector<std::string>& parole) {
    return std::any_of(parole.begin(), parole.end(), [&](const std::string& p) { return stessa_parola(t, p); });
}
bool solo_cifre(const std::string& t) {
    return !t.empty() && std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; });
}
// Divide con un separatore di uno o piu' caratteri; i pezzi puliti dagli spazi.
std::vector<std::string> dividi(const std::string& t, const std::string& sep) {
    std::vector<std::string> out;
    if (sep.empty()) {
        out.push_back(pulito(t));
        return out;
    }
    std::size_t a = 0;
    for (;;) {
        const std::size_t b = t.find(sep, a);
        out.push_back(pulito(t.substr(a, b == std::string::npos ? std::string::npos : b - a)));
        if (b == std::string::npos) break;
        a = b + sep.size();
    }
    return out;
}
// Le parole di un nome normalizzato (separate da uno spazio).
std::vector<std::string> parole_di(const std::string& nome) {
    std::vector<std::string> out;
    std::string w;
    for (char c : normalize_name(nome)) {
        if (c == ' ') {
            if (!w.empty()) out.push_back(w);
            w.clear();
        } else {
            w += c;
        }
    }
    if (!w.empty()) out.push_back(w);
    return out;
}
bool codice_ok(const std::string& c) {
    if (c.empty() || c.size() > 64) return false;
    const auto ok = [](char x) { return (x >= 'A' && x <= 'Z') || (x >= 'a' && x <= 'z') || (x >= '0' && x <= '9'); };
    if (!ok(c[0])) return false;
    return std::all_of(c.begin(), c.end(), [&](char x) { return ok(x) || x == '.' || x == '_' || x == '-'; });
}
// Il numero di un codice "PT-000001" o "SP-000001" (0 se il codice non ha quella forma).
int numero_del_codice(const Code& c, const std::string& prefisso) {
    if (c.size() != prefisso.size() + 6 || c.compare(0, prefisso.size(), prefisso) != 0) return 0;
    const std::string n = c.substr(prefisso.size());
    return solo_cifre(n) ? std::stoi(n) : 0;
}
Code codice_numero(const std::string& prefisso, int n) {
    if (n < 1 || n > 999999) throw std::logic_error("schede persona: numero del codice oltre 999999");
    std::string cifre = std::to_string(n);
    return prefisso + std::string(6 - cifre.size(), '0') + cifre;
}
bool dentro(const DateRange& r, Day d) { return r.from <= d && d <= r.to; }

// Un numero di Excel come lo scrive il file ("36526.375", "0.354166666666667", "6.9444444444444441E-3"): la parte intera e la
// frazione, senza passare da un numero con la virgola per la parte intera (che deve restare esatta).
std::optional<std::pair<long long, double>> numero_excel(const std::string& t) {
    if (t.empty() || t.size() > 40) return std::nullopt;
    std::string cifre;
    long punto = -1;
    std::size_t i = 0;
    for (; i < t.size() && t[i] != 'e' && t[i] != 'E'; ++i) {
        if (t[i] == '.') {
            if (punto >= 0) return std::nullopt;
            punto = static_cast<long>(cifre.size());
            continue;
        }
        if (t[i] < '0' || t[i] > '9') return std::nullopt;
        cifre += t[i];
    }
    if (cifre.empty()) return std::nullopt;
    if (punto < 0) punto = static_cast<long>(cifre.size());
    long esponente = 0;
    if (i < t.size()) {
        ++i;
        bool meno = false;
        if (i < t.size() && (t[i] == '+' || t[i] == '-')) meno = t[i++] == '-';
        const std::string e = t.substr(i);
        if (!solo_cifre(e) || e.size() > 2) return std::nullopt;
        esponente = std::stol(e) * (meno ? -1 : 1);
    }
    const long pos = punto + esponente;
    std::string intera, frazione;
    if (pos <= 0) frazione = std::string(static_cast<std::size_t>(-pos), '0') + cifre;
    else if (pos >= static_cast<long>(cifre.size())) intera = cifre + std::string(static_cast<std::size_t>(pos) - cifre.size(), '0');
    else {
        intera = cifre.substr(0, static_cast<std::size_t>(pos));
        frazione = cifre.substr(static_cast<std::size_t>(pos));
    }
    const std::size_t z = intera.find_first_not_of('0');
    intera = z == std::string::npos ? std::string() : intera.substr(z);
    if (intera.size() > 7) return std::nullopt;
    double f = 0, peso = 0.1;
    for (std::size_t k = 0; k < frazione.size() && k < 18; ++k) {
        f += (frazione[k] - '0') * peso;
        peso /= 10;
    }
    return std::make_pair(intera.empty() ? 0LL : std::stoll(intera), f);
}

// --- Le colonne del profilo nel foglio ---------------------------------------------------------------------------------------

struct GiornoColonne {
    Weekday day = Weekday::Monday;
    std::string title;
    int arrival = -1, departure = -1, single = -1;   // due righe dei titoli: arrivo e partenza; una riga: l'ora di riferimento
};
struct Colonne {
    PersonTitleFault fault = PersonTitleFault::None;
    std::string titolo;
    int number = -1, year = -1, from = -1, to = -1, person = -1, departure = -1, arrival = -1;
    int equipped = -1, escort = -1, renew = -1, companies = -1;
    int dep_addr[4] = {-1, -1, -1, -1}, arr_addr[4] = {-1, -1, -1, -1};
    std::vector<GiornoColonne> days;
    std::map<int, std::string> titoli;   // colonna -> il titolo del profilo (per i messaggi)
    std::vector<int> lette;              // tutte le colonne che si leggono, in ordine
};

// Una colonna semplice: il titolo sopra e' quello del profilo e sotto non c'e' niente o c'e' lo stesso (casella unita in verticale).
bool titolo_semplice(const std::pair<std::string, std::string>& t, const std::string& titolo) {
    const std::string n = normalize_name(titolo);
    if (n.empty()) return false;
    return normalize_name(t.first) == n && (normalize_name(t.second).empty() || normalize_name(t.second) == n);
}

Colonne colonne_di(const PersonSheet& sheet, const PersonProfile& pr) {
    Colonne c;
    if (!sheet.has_titles) {
        c.fault = PersonTitleFault::NoTitles;
        return c;
    }
    std::set<int> usate;
    const auto metti = [&](int col, const std::string& titolo) -> bool {
        if (!usate.insert(col).second) {   // due titoli del profilo sulla stessa colonna: come una colonna ripetuta
            c.fault = PersonTitleFault::Repeated;
            c.titolo = titolo;
            return false;
        }
        c.titoli[col] = titolo;
        return true;
    };
    const auto trova = [&](const std::string& titolo, int& dove) -> bool {
        if (titolo.empty()) return true;   // il profilo non la legge
        std::vector<int> v;
        for (std::size_t i = 0; i < sheet.titles.size(); ++i)
            if (titolo_semplice(sheet.titles[i], titolo)) v.push_back(static_cast<int>(i));
        if (v.size() != 1) {
            c.fault = v.empty() ? PersonTitleFault::Missing : PersonTitleFault::Repeated;
            c.titolo = titolo;
            return false;
        }
        dove = v.front();
        return metti(dove, titolo);
    };
    const PersonProfile::Columns& k = pr.cols;
    if (!trova(k.number, c.number) || !trova(k.year, c.year) || !trova(k.from, c.from) || !trova(k.to, c.to) ||
        !trova(k.person, c.person) || !trova(k.departure, c.departure) || !trova(k.arrival, c.arrival) || !trova(k.equipped, c.equipped) ||
        !trova(k.escort, c.escort) || !trova(k.renew, c.renew) || !trova(k.companies, c.companies))
        return c;
    const std::string* dep[4] = {&pr.departure_address.street, &pr.departure_address.street2, &pr.departure_address.town,
                                 &pr.departure_address.valley};
    const std::string* arr[4] = {&pr.arrival_address.street, &pr.arrival_address.street2, &pr.arrival_address.town,
                                 &pr.arrival_address.valley};
    for (int i = 0; i < 4; ++i)
        if (!trova(*dep[i], c.dep_addr[i]) || !trova(*arr[i], c.arr_addr[i])) return c;
    std::set<Weekday> visti;
    for (const PersonProfileDay& d : pr.days) {
        if (!visti.insert(d.day).second) continue;   // lo stesso giorno due volte nel profilo: K-CTR sul profilo
        GiornoColonne g;
        g.day = d.day;
        g.title = d.title;
        if (pr.title_rows == 2) {
            const auto ora = [&](const std::string& sotto, int& dove) -> bool {
                const std::string titolo = d.title + " / " + sotto;
                std::vector<int> v;
                for (std::size_t i = 0; i < sheet.titles.size(); ++i)
                    if (stessa_parola(sheet.titles[i].first, d.title) && stessa_parola(sheet.titles[i].second, sotto))
                        v.push_back(static_cast<int>(i));
                if (v.size() != 1) {
                    c.fault = v.empty() ? PersonTitleFault::Missing : PersonTitleFault::Repeated;
                    c.titolo = titolo;
                    return false;
                }
                dove = v.front();
                return metti(dove, titolo);
            };
            if (!ora(pr.time_arrival, g.arrival) || !ora(pr.time_departure, g.departure)) return c;
        } else if (!trova(d.title, g.single)) {
            return c;
        }
        c.days.push_back(g);
    }
    std::sort(c.days.begin(), c.days.end(), [](const GiornoColonne& a, const GiornoColonne& b) { return a.day < b.day; });
    c.lette.assign(usate.begin(), usate.end());
    return c;
}

// --- Le celle di una riga -----------------------------------------------------------------------------------------------------

struct LetturaRiga {
    const PersonSheet::Row& riga;
    const Colonne& col;
    PersonRowRead& out;

    const PersonSheetCell* cella(int c) const {
        if (c < 0 || static_cast<std::size_t>(c) >= riga.cells.size() || !riga.cells[static_cast<std::size_t>(c)]) return nullptr;
        return &*riga.cells[static_cast<std::size_t>(c)];
    }
    std::string testo(int c) const {
        const PersonSheetCell* x = cella(c);
        return x ? pulito(x->text) : std::string();
    }
    bool ferma(PersonRowFault f, int c) {
        out.fault = f;
        out.column = c >= 0 ? c + 1 : 0;
        const auto it = col.titoli.find(c);
        out.column_title = it == col.titoli.end() ? std::string() : it->second;
        return false;
    }
};

enum class SiNo { Vuoto, Si, No, Male };
SiNo si_no_cella(const PersonSheetCell* c, const PersonProfile& pr) {
    if (!c) return SiNo::Vuoto;
    const std::string t = pulito(c->text);
    switch (c->kind) {
        case PersonSheetCell::Kind::Bool: return t == "1" ? SiNo::Si : t == "0" ? SiNo::No : SiNo::Male;
        case PersonSheetCell::Kind::Text:
            if (t.empty()) return SiNo::Vuoto;
            if (una_di(t, pr.true_words)) return SiNo::Si;
            if (una_di(t, pr.false_words)) return SiNo::No;
            return SiNo::Male;
        default: return SiNo::Male;
    }
}

// L'anno della scheda: il primo anno (e il secondo, con due anni).
std::optional<std::pair<int, int>> anni_di(const std::string& testo, const PersonProfile& pr) {
    std::string t = pulito(testo);
    if (t.size() > 2 && t.compare(t.size() - 2, 2, ".0") == 0) t.resize(t.size() - 2);
    const auto anno = [](const std::string& x) -> std::optional<int> {
        if (x.size() != 4 || !solo_cifre(x)) return std::nullopt;
        const int a = std::stoi(x);
        if (a < 1900 || a > 2100) return std::nullopt;
        return a;
    };
    if (pr.year_form == PersonYearForm::OneYear) {
        const auto a = anno(t);
        if (!a) return std::nullopt;
        return std::make_pair(*a, *a);
    }
    std::string primo, secondo;
    const std::string sep = pulito(pr.year_sep);
    if (sep.empty()) {
        if (t.size() != 8) return std::nullopt;
        primo = t.substr(0, 4);
        secondo = t.substr(4);
    } else {
        const std::vector<std::string> p = dividi(t, sep);
        if (p.size() != 2) return std::nullopt;
        primo = p[0];
        secondo = p[1];
    }
    const auto a = anno(primo), b = anno(secondo);
    if (!a || !b || *b != *a + 1) return std::nullopt;
    return std::make_pair(*a, *b);
}

// Le ricerche dei luoghi: scuole e centri per codice esterno, luoghi pubblici per codice esterno e per nome (P11).
struct Ricerche {
    std::map<std::string, std::vector<Code>> scuole;
    PlaceSearch luoghi;
    const PersonProfile& pr;
    const Index& idx;
    Ricerche(const Package& p, const PersonProfile& profilo, const Index& indice) : luoghi(p.places), pr(profilo), idx(indice) {
        if (pr.ext_system.empty() || pr.ext_school.empty()) return;
        for (const School& s : p.schools)
            for (const ExternalCode& e : s.external)
                if (PlaceSearch::external_key(e.system, e.type, e.code) == PlaceSearch::external_key(pr.ext_system, pr.ext_school, e.code)) {
                    auto& v = scuole[normalize_name(e.code)];
                    if (std::find(v.begin(), v.end(), s.code) == v.end()) v.push_back(s.code);
                }
    }
    // Il lato non della casa: un luogo se il risultato e' uno solo, altrimenti il testo com'e'.
    PersonSide lato(const std::string& testo) const {
        PersonSide s;
        if (const auto it = scuole.find(normalize_name(testo)); it != scuole.end()) {
            const School* sc = it->second.size() == 1 ? idx.school(it->second.front()) : nullptr;
            if (sc && idx.place(sc->place.code)) {
                s.kind = PersonSideKind::Place;
                s.place = sc->place.code;
                s.match = PersonPlaceMatch::School;
                return s;
            }
            s.kind = PersonSideKind::Text;
            s.text = testo;
            return s;
        }
        PlaceSearch::Result r;
        s.match = PersonPlaceMatch::ExternalCode;
        if (!pr.ext_system.empty() && !pr.ext_place.empty()) r = luoghi.by_external_code(pr.ext_system, pr.ext_place, testo);
        if (r.outcome == PlaceSearch::Outcome::Unknown) {
            r = luoghi.by_name(testo);
            s.match = PersonPlaceMatch::Name;
        }
        if (r.outcome == PlaceSearch::Outcome::Found) {
            s.kind = PersonSideKind::Place;
            s.place = r.codes.front();
            return s;
        }
        s.kind = PersonSideKind::Text;
        s.match = PersonPlaceMatch::Code;
        s.text = testo;
        return s;
    }
};

std::optional<PersonAddress> indirizzo(const LetturaRiga& z, const int (&c)[4]) {
    PersonAddress a{z.testo(c[0]), z.testo(c[1]), z.testo(c[2]), z.testo(c[3])};
    if (a.empty()) return std::nullopt;
    return a;
}

bool leggi_riga(LetturaRiga& z, const PersonProfile& pr, const Ricerche& cerca, const Code& company, bool date1904) {
    const Colonne& col = z.col;
    PersonRowRead& out = z.out;
    PersonCardContent& k = out.content;
    // Le celle che servono: illeggibili (un errore di Excel, troppo lunghe, non UTF-8) fermano la riga.
    for (int c : col.lette)
        if (const PersonSheetCell* x = z.cella(c))
            if (x->kind == PersonSheetCell::Kind::Unreadable || x->text.size() > kTestoMassimo || !card_text_utf8(x->text))
                return z.ferma(PersonRowFault::Unreadable, c);
    // Numero (senza ".0" di un numero di Excel), anno, persona.
    std::string numero = z.testo(col.number);
    if (const PersonSheetCell* x = z.cella(col.number); x && x->kind == PersonSheetCell::Kind::Number && numero.size() > 2 &&
                                                         numero.compare(numero.size() - 2, 2, ".0") == 0)
        numero.resize(numero.size() - 2);
    out.number = numero;
    if (numero.empty()) return z.ferma(PersonRowFault::NumberMissing, col.number);
    const auto anni = anni_di(z.testo(col.year), pr);
    if (!anni) return z.ferma(PersonRowFault::YearBad, col.year);
    out.year = anni->first;
    out.name = z.testo(col.person);
    if (out.name.empty()) return z.ferma(PersonRowFault::PersonMissing, col.person);
    // Dal e Al.
    const auto dal = card_cell_date(z.testo(col.from), pr.date_sep, date1904);
    if (!dal) return z.ferma(PersonRowFault::DateBad, col.from);
    const auto al = card_cell_date(z.testo(col.to), pr.date_sep, date1904);
    if (!al) return z.ferma(PersonRowFault::DateBad, col.to);
    if (*al < *dal) return z.ferma(PersonRowFault::PeriodReversed, col.to);
    if (*dal < day_from_ymd(anni->first, 1, 1)) return z.ferma(PersonRowFault::PeriodOutsideYear, col.from);
    if (*al > day_from_ymd(anni->second, 12, 31)) return z.ferma(PersonRowFault::PeriodOutsideYear, col.to);
    k.period = {*dal, *al};
    // Il verso: la casa e' il lato vuoto (o con una parola della casa del profilo); il centro e' dall'altra parte.
    const std::string partenza = z.testo(col.departure), arrivo = z.testo(col.arrival);
    const bool casa_p = partenza.empty() || una_di(partenza, pr.home_words);
    const bool casa_a = arrivo.empty() || una_di(arrivo, pr.home_words);
    if (casa_p == casa_a) return z.ferma(PersonRowFault::DirectionUnknown, col.departure);
    k.direction = casa_p ? Direction::Outbound : Direction::Return;
    const auto lato = [&](bool casa, const std::string& testo, const int (&c)[4], bool& testo_rimasto) {
        PersonSide s;
        if (casa) {
            s.kind = PersonSideKind::Home;
            s.address = indirizzo(z, c);
            return s;
        }
        s = cerca.lato(testo);
        if (s.kind == PersonSideKind::Text) {
            s.address = indirizzo(z, c);
            testo_rimasto = true;
        }
        return s;
    };
    k.departure = lato(casa_p, partenza, col.dep_addr, out.departure_text);
    k.arrival = lato(casa_a, arrivo, col.arr_addr, out.arrival_text);
    // Le ore: l'arrivo all'andata, la partenza al ritorno (quella di riferimento); l'altra solo se scritta.
    const bool andata = k.direction == Direction::Outbound;
    for (const GiornoColonne& g : col.days) {
        std::optional<Minutes> arr, par;
        const auto leggi_ora = [&](int c, std::optional<Minutes>& dove) -> bool {
            const PersonSheetCell* x = z.cella(c);
            if (!x || pulito(x->text).empty()) return true;
            const PersonTimeRead t = person_time(*x, pr.time_sep, pr.fake_date, date1904);
            if (t.other_date) return z.ferma(PersonRowFault::TimeWithDate, c);
            if (!t.time) return z.ferma(PersonRowFault::TimeBad, c);
            dove = t.time;
            return true;
        };
        int riferimento = -1;
        if (g.single >= 0) {
            if (!leggi_ora(g.single, andata ? arr : par)) return false;
            riferimento = g.single;
        } else {
            if (!leggi_ora(g.arrival, arr) || !leggi_ora(g.departure, par)) return false;
            riferimento = andata ? g.arrival : g.departure;
        }
        if (!arr && !par) continue;
        if (!(andata ? arr : par)) return z.ferma(PersonRowFault::ReferenceMissing, riferimento);
        k.days.push_back(PersonDayTimes{g.day, arr, par});
    }
    if (k.days.empty()) return z.ferma(PersonRowFault::NoDays, col.days.empty() ? -1 : (col.days.front().single >= 0 ? col.days.front().single : col.days.front().arrival));
    // Le caselle si/no.
    const auto si_no = [&](int c, std::optional<bool>& dove) -> bool {
        if (c < 0) return true;
        switch (si_no_cella(z.cella(c), pr)) {
            case SiNo::Vuoto: return true;
            case SiNo::Si: dove = true; return true;
            case SiNo::No: dove = false; return true;
            case SiNo::Male: return z.ferma(PersonRowFault::BoolBad, c);
        }
        return true;
    };
    if (!si_no(col.renew, k.renew) || !si_no(col.equipped, k.equipped) || !si_no(col.escort, k.escort)) return false;
    if (k.escort && *k.escort) k.escort_by = pr.escort_by;
    // Le ditte.
    if (col.companies >= 0) {
        const std::string t = z.testo(col.companies);
        if (!t.empty())
            for (const std::string& d : dividi(t, pulito(pr.companies_sep).empty() ? pr.companies_sep : pulito(pr.companies_sep))) {
                if (d.empty()) return z.ferma(PersonRowFault::CompaniesBad, col.companies);
                PersonCompany pc;
                pc.text = d;
                for (const PersonProfileCompany& x : pr.companies)
                    if (stessa_parola(x.text, d)) {
                        pc.company = x.company;
                        break;
                    }
                k.companies.push_back(pc);
            }
    }
    k.who = person_who_from(k.companies, company, pr.without_companies);
    k.kind = pr.kind;
    return true;
}

}  // namespace

// --- Le ore di Excel e chi fa i viaggi ----------------------------------------------------------------------------------------

PersonTimeRead person_time(const PersonSheetCell& c, const std::string& sep, std::optional<Day> fake_date, bool date1904) {
    PersonTimeRead out;
    const std::string t = pulito(c.text);
    if (t.empty() || t.size() > 40) return out;
    if (c.kind == PersonSheetCell::Kind::Text) {
        // "H<sep>MM" (un testo).
        const std::string s = pulito(sep);
        const std::size_t i = s.empty() ? std::string::npos : t.find(s);
        if (i == std::string::npos) return out;
        const std::string h = pulito(t.substr(0, i)), m = pulito(t.substr(i + s.size()));
        if (!solo_cifre(h) || !solo_cifre(m) || h.size() > 2 || m.size() != 2) return out;
        const int hh = std::stoi(h), mm = std::stoi(m);
        if (hh > 47 || mm > 59) return out;
        out.time = hh * 60 + mm;
        return out;
    }
    if (c.kind != PersonSheetCell::Kind::Number) return out;
    const auto n = numero_excel(t);
    if (!n) return out;
    const long long minuti = std::llround(n->second * 1440.0);
    if (minuti >= 1440) return out;   // arrotondata al giorno dopo: non e' un'ora di quel giorno
    if (n->first != 0 && fake_date) {
        // La parte della data (D12): con la data finta del profilo deve essere quella, altrimenti la riga si ferma; senza, si ignora.
        std::optional<Day> giorno;
        if (date1904) giorno = day_from_ymd(1904, 1, 1) + static_cast<Day>(n->first);
        else if (n->first >= 61) giorno = day_from_ymd(1899, 12, 30) + static_cast<Day>(n->first);
        if (!giorno || *giorno != *fake_date) {
            out.other_date = true;
            return out;
        }
    }
    out.time = static_cast<Minutes>(minuti);
    return out;
}

PersonWho person_who_from(const std::vector<PersonCompany>& companies, const Code& company, TripWho without) {
    PersonWho w;
    if (companies.empty()) {
        w.who = without;
        return w;
    }
    // La stessa ditta scritta due volte e' una ditta sola.
    std::vector<const PersonCompany*> diverse;
    for (const PersonCompany& c : companies) {
        const bool gia = std::any_of(diverse.begin(), diverse.end(), [&](const PersonCompany* x) {
            return (x->company && c.company) ? *x->company == *c.company : (!x->company && !c.company && stessa_parola(x->text, c.text));
        });
        if (!gia) diverse.push_back(&c);
    }
    if (diverse.size() > 1) {
        w.who = TripWho::Undecided;
        return w;
    }
    const PersonCompany& d = *diverse.front();
    if (d.company && *d.company == company) {
        w.who = TripWho::Ours;
        return w;
    }
    w.who = TripWho::Other;   // D5: una ditta sola e non e' la nostra
    if (d.company) w.company = *d.company;
    else w.other = d.text;
    return w;
}

// --- La lettura con il profilo -------------------------------------------------------------------------------------------

PersonCardsRead read_person_cards(const PersonSheet& sheet, const PersonProfile& profile, const Package& p, const Code& company) {
    PersonCardsRead out;
    const Colonne col = colonne_di(sheet, profile);
    if (col.fault != PersonTitleFault::None) {
        out.fault = col.fault;
        out.fault_title = col.titolo;
        return out;
    }
    const Index idx(p);
    const Ricerche cerca(p, profile, idx);
    for (const PersonSheet::Row& r : sheet.rows) {
        PersonRowRead x;
        x.row = r.number;
        LetturaRiga z{r, col, x};
        leggi_riga(z, profile, cerca, company, sheet.date1904);
        out.rows.push_back(std::move(x));
    }
    // Lo stesso Numero (con lo stesso anno) su piu' righe: si fermano tutte, il programma non sceglie.
    std::map<std::pair<std::string, int>, int> quante;
    for (const PersonRowRead& x : out.rows)
        if (x.fault == PersonRowFault::None) ++quante[{x.number, x.year}];
    for (PersonRowRead& x : out.rows)
        if (x.fault == PersonRowFault::None && quante[{x.number, x.year}] > 1) {
            x.fault = PersonRowFault::NumberRepeated;
            x.column = col.number + 1;
            x.column_title = profile.cols.number;
        }
    return out;
}

// --- Contenuti e versioni -----------------------------------------------------------------------------------------------------

bool same_person_content(const PersonCardContent& a, const PersonCardContent& b) {
    return a.period.from == b.period.from && a.period.to == b.period.to && a.renew == b.renew && a.direction == b.direction &&
           a.departure == b.departure && a.arrival == b.arrival && a.days == b.days && a.companies == b.companies && a.who == b.who &&
           a.equipped == b.equipped && a.escort == b.escort && a.escort_by == b.escort_by && a.kind == b.kind;
}

std::vector<std::string> person_content_changes(const PersonCardContent& a, const PersonCardContent& b) {
    std::vector<std::string> out;
    if (a.period.from != b.period.from || a.period.to != b.period.to) out.push_back("periodo");
    if (a.renew != b.renew) out.push_back("rinnovo");
    if (a.direction != b.direction) out.push_back("verso");
    if (a.departure != b.departure) out.push_back("partenza");
    if (a.arrival != b.arrival) out.push_back("arrivo");
    if (!(a.days == b.days)) out.push_back("orari");
    if (!(a.companies == b.companies)) out.push_back("ditte");
    if (a.who != b.who) out.push_back("chi");
    if (a.equipped != b.equipped || a.escort != b.escort || a.escort_by != b.escort_by || a.kind != b.kind) out.push_back("dati_particolari");
    return out;
}

bool person_version_has_days(const PersonCardContent& c, DateRange range) {
    if (range.to < range.from) return false;
    for (Day d = range.from; d <= range.to && d < range.from + 7; ++d)
        if (c.has_day(weekday_of(d))) return true;
    return false;
}

Code next_person_code(const Package& p, int& last, const std::string& prefix) {
    const std::set<Code> usati = all_codes(p, true);
    for (;;) {
        const Code c = codice_numero(prefix, ++last);
        if (!usati.count(c)) return c;
    }
}

// --- I luoghi ricordati (K-040) ------------------------------------------------------------------------------------------------

RememberedPlaces::RememberedPlaces(const Package& p)
    : private_(private_door_to_door(p)), codes_(p.remembered_places.begin(), p.remembered_places.end()) {}

void RememberedPlaces::place(const Code& c) {
    if (!private_.count(c)) return;
    codes_.insert(c);
    now_.insert(c);
}

void RememberedPlaces::sides(const PersonCardVersion& v) {
    for (const PersonSide* lato : {&v.content.departure, &v.content.arrival})
        if (lato->kind == PersonSideKind::Place) place(lato->place);
}

void remember_link_places(RememberedPlaces& r, const std::vector<PersonLinks>& links, const Code& card) {
    for (const PersonLinks& l : links) {
        if (l.card != card) continue;
        for (const PersonLinkEntry& e : l.history)
            for (const PersonLinkRule& x : e.rules) {
                r.place(x.board.place);
                r.place(x.alight.place);
                if (x.part_b) {
                    r.place(x.part_b->board.place);
                    r.place(x.part_b->alight.place);
                }
            }
    }
}

// --- Le versioni -------------------------------------------------------------------------------------------------------------

bool person_version_fits(const PersonCard* c, const PersonCardContent& k, DateRange r) {
    if (!person_version_has_days(k, r)) return false;
    if (c)
        for (const PersonCardVersion& v : c->versions)
            if (v.valid.from < r.from && v.valid.to >= r.from && !person_version_has_days(v.content, {v.valid.from, r.from - 1})) return false;
    return true;
}

std::vector<int> add_person_version(PersonCard& c, PersonCardVersion v, const std::vector<RemovedPersonCardVersions>& removed,
                                    RememberedPlaces& remembered) {
    int numero = 1;
    for (const PersonCardVersion& x : c.versions) {
        numero = std::max(numero, x.number + 1);
        for (int n : x.removed) numero = std::max(numero, n + 1);
    }
    for (const RemovedPersonCardVersions& t : removed)
        if (t.card == c.code)
            for (int n : t.versions) numero = std::max(numero, n + 1);
    v.number = numero;
    v.removed.clear();
    v.previous_end.reset();
    std::vector<PersonCardVersion> restano;
    for (const PersonCardVersion& x : c.versions) {
        if (x.valid.from >= v.valid.from) {
            v.removed.push_back(x.number);
            remembered.sides(x);
        } else {
            restano.push_back(x);
        }
    }
    if (!restano.empty() && restano.back().valid.to >= v.valid.from) {
        v.previous_end = restano.back().valid.to;
        restano.back().valid.to = v.valid.from - 1;
    }
    std::vector<int> tolte = v.removed;
    restano.push_back(std::move(v));
    c.versions = std::move(restano);
    return tolte;
}

PersonCardRemoval remove_person_card(std::vector<PersonCard>& cards, std::vector<RemovedPersonCardVersions>& removed, const Code& card, bool all,
                                     const std::string& reference, Day date, RememberedPlaces& remembered) {
    PersonCardRemoval out;
    const auto it = std::find_if(cards.begin(), cards.end(), [&](const PersonCard& c) { return c.code == card; });
    if (it == cards.end() || it->versions.empty()) throw std::logic_error("scheda persona da togliere che non c'e'");
    if (all) {
        for (const PersonCardVersion& v : it->versions) {
            out.removed.push_back(v.number);
            remembered.sides(v);
        }
        cards.erase(it);
        out.card_gone = true;
    } else {
        const PersonCardVersion ultima = it->versions.back();
        if (!ultima.removed.empty()) {
            out.refused = true;
            return out;
        }
        out.removed.push_back(ultima.number);
        remembered.sides(ultima);
        it->versions.pop_back();
        if (!it->versions.empty() && ultima.previous_end) {
            it->versions.back().valid.to = *ultima.previous_end;
            out.restored_version = it->versions.back().number;
            out.restored_to = *ultima.previous_end;
        }
        if (it->versions.empty()) {
            cards.erase(it);
            out.card_gone = true;
        }
    }
    RemovedPersonCardVersions t;
    t.card = card;
    t.versions = out.removed;
    t.reference = reference;
    t.date = date;
    removed.push_back(std::move(t));
    return out;
}

// --- Le modifiche a mano ---------------------------------------------------------------------------------------------------------

PersonEdit apply_person_lines(const PersonCardContent* base, const PersonLines& l, const Package& p, const Index& idx, const PersonProfile* profile,
                              const Code& company, int year) {
    (void)p;
    PersonEdit out;
    PersonCardContent& k = out.content;
    if (base) k = *base;
    const auto male = [&](PersonEditFault f, std::string detail = {}) {
        out.fault = f;
        out.detail = std::move(detail);
        return out;
    };
    // Il periodo del committente.
    if (!base && (!l.from || !l.to)) return male(PersonEditFault::PeriodMissing);
    if (l.from) k.period.from = *l.from;
    if (l.to) k.period.to = *l.to;
    if (k.period.to < k.period.from) return male(PersonEditFault::PeriodReversed);
    if (year > 0) {
        const int ultimo = profile && profile->year_form == PersonYearForm::OneYear ? year : year + 1;
        if (k.period.from < day_from_ymd(year, 1, 1) || k.period.to > day_from_ymd(ultimo, 12, 31)) return male(PersonEditFault::PeriodOutsideYear);
    }
    // I lati: la casa da un lato solo; il verso viene da li'. Una casa scritta dove c'era gia' la casa la tiene com'era (con l'indirizzo).
    if (!base && (!l.departure || !l.arrival)) return male(PersonEditFault::SidesMissing);
    for (const auto& [riga, lato] : {std::make_pair(&l.departure, &k.departure), std::make_pair(&l.arrival, &k.arrival)}) {
        if (!*riga) continue;
        if ((*riga)->kind == PersonSideKind::Home && lato->kind == PersonSideKind::Home && base) continue;
        *lato = **riga;
    }
    const bool casa_partenza = k.departure.kind == PersonSideKind::Home, casa_arrivo = k.arrival.kind == PersonSideKind::Home;
    if (casa_partenza == casa_arrivo) return male(PersonEditFault::SidesBad);
    const Direction verso = casa_partenza ? Direction::Outbound : Direction::Return;
    if (l.direction && *l.direction != verso) return male(PersonEditFault::DirectionDiffers);
    if (base && base->direction != verso) return male(PersonEditFault::DirectionChanged);
    k.direction = verso;
    for (const PersonSide* s : {&k.departure, &k.arrival})
        if (s->kind == PersonSideKind::Place && !idx.place(s->place)) return male(PersonEditFault::PlaceUnknown, s->place);
    if (l.address) (casa_partenza ? k.departure : k.arrival).address = l.address->empty() ? std::nullopt : l.address;
    // I giorni: l'ora di riferimento (l'arrivo all'andata, la partenza al ritorno); "no" toglie il giorno.
    for (const PersonDayLine& d : l.days) {
        k.days.erase(std::remove_if(k.days.begin(), k.days.end(), [&](const PersonDayTimes& t) { return t.day == d.day; }), k.days.end());
        if (d.remove) continue;
        PersonDayTimes t;
        t.day = d.day;
        (verso == Direction::Outbound ? t.arrival : t.departure) = d.time;
        k.days.push_back(t);
    }
    std::sort(k.days.begin(), k.days.end(), [](const PersonDayTimes& a, const PersonDayTimes& b) { return a.day < b.day; });
    if (k.days.empty()) return male(PersonEditFault::NoDays);
    if (l.renew_set) k.renew = l.renew;
    // Le ditte: con il profilo della scheda la sua tabella; poi il codice di un'azienda del pacchetto.
    if (l.companies) {
        k.companies.clear();
        for (const PersonCompany& c : *l.companies) {
            PersonCompany pc = c;
            if (profile)
                for (const PersonProfileCompany& x : profile->companies)
                    if (stessa_parola(x.text, c.text)) {
                        pc.company = x.company;
                        break;
                    }
            if (!pc.company && idx.company(c.text)) pc.company = c.text;
            k.companies.push_back(std::move(pc));
        }
    }
    if (l.who) {
        if (l.who->who == TripWho::Other && !l.who->company.empty()) {
            if (!idx.company(l.who->company)) return male(PersonEditFault::CompanyUnknown, l.who->company);
            if (l.who->company == company) return male(PersonEditFault::CompanyOurs, l.who->company);
        }
        k.who = *l.who;
    } else if (l.companies || !base) {
        k.who = person_who_from(k.companies, company, profile ? profile->without_companies : TripWho::Undecided);
    }
    // I dati particolari.
    if (l.equipped_set) k.equipped = l.equipped;
    if (l.escort_set) {
        k.escort = l.escort;
        if (!(k.escort && *k.escort)) k.escort_by.reset();
        else if (!k.escort_by && profile) k.escort_by = profile->escort_by;
    }
    if (l.escort_by) {
        if (!(k.escort && *k.escort)) return male(PersonEditFault::EscortByAlone);
        k.escort_by = l.escort_by;
    }
    if (l.kind) {
        k.kind = l.kind;
        k.kind_known = true;
    } else if (!base && profile) {
        k.kind = profile->kind;
    }
    if (base && same_person_content(*base, k)) return male(PersonEditFault::Unchanged);
    return out;
}

// --- La lettura nel pacchetto ----------------------------------------------------------------------------------------------

namespace {

bool codice_persona(const std::string& t) { return numero_del_codice(t, "PT-") > 0; }

// La persona di una riga dopo --stessa-persona: una persona che c'e' gia', quella nuova di un'altra riga, o niente (la riga si ferma).
struct PersonaDellaRiga {
    bool fatta = false;
    bool ferma = false;
    Code code;      // una persona che c'e' gia'
    int row = -1;   // la riga la cui persona nuova e' anche questa
};

}  // namespace

PersonCardsMerge merge_person_cards(const Package& p, const PersonReading& r, const PersonCardsRead& read) {
    PersonCardsMerge out;
    out.cards = p.person_cards;
    out.persons = p.transported;
    out.persons_last = p.persons_last_number;
    out.cards_last = p.person_cards_last_number;
    RememberedPlaces ricordati(p);
    out.remembered_places = ricordati.codes();
    const auto problema = [&](Check c, int variante, std::vector<Param> par, int riga) {
        Problem x{c, variante, Source{}, std::move(par)};
        x.where.line = riga;
        out.problems.push_back(std::move(x));
    };
    const auto esistente = [&](const std::string& numero, int anno) -> int {
        for (std::size_t i = 0; i < out.cards.size(); ++i)
            if (out.cards[i].client.code == r.client && !out.cards[i].number.empty() && out.cards[i].number == numero && out.cards[i].year == anno)
                return static_cast<int>(i);
        return -1;
    };
    const auto persona = [&](const Code& c) -> const TransportedPerson* {
        for (const TransportedPerson& t : out.persons)
            if (t.code == c) return &t;
        return nullptr;
    };
    // --stessa-persona: tutto si controlla prima (un errore ferma la lettura intera, K-ERR).
    std::map<std::string, std::vector<std::size_t>> per_numero;
    for (std::size_t i = 0; i < read.rows.size(); ++i)
        if (!read.rows[i].number.empty()) per_numero[read.rows[i].number].push_back(i);
    std::map<std::string, Code> persona_del_pacchetto;   // destinazione = un Numero del pacchetto: la sua persona
    const auto sbaglia = [&](SamePersonFault f, const std::string& chiave) {
        out.same_fault = f;
        out.same_detail = chiave;
        return out;
    };
    for (const auto& [chiave, dest] : r.same_person) {
        const auto it = per_numero.find(chiave);
        if (it == per_numero.end()) return sbaglia(SamePersonFault::KeyNotInFile, chiave);
        for (std::size_t i : it->second)
            if (read.rows[i].year && esistente(chiave, read.rows[i].year) >= 0) return sbaglia(SamePersonFault::KeyNotNew, chiave);
        if (codice_persona(dest)) {
            const TransportedPerson* t = persona(dest);
            if (!t) return sbaglia(SamePersonFault::TargetUnknown, chiave);
            if (t->merged_into) return sbaglia(SamePersonFault::TargetMerged, chiave);
            continue;
        }
        if (dest == chiave) return sbaglia(SamePersonFault::Cycle, chiave);
        if (const auto f = per_numero.find(dest); f != per_numero.end()) {
            if (f->second.size() != 1) return sbaglia(SamePersonFault::TargetUnknown, chiave);
            continue;
        }
        std::set<Code> chi;
        for (const PersonCard& c : p.person_cards)
            if (c.client.code == r.client && c.number == dest) chi.insert(person_now(p, c.person));
        if (chi.size() != 1) return sbaglia(SamePersonFault::TargetUnknown, chiave);
        persona_del_pacchetto[dest] = *chi.begin();
    }
    for (const auto& [chiave, dest] : r.same_person) {
        std::set<std::string> visti{chiave};
        std::string x = dest;
        while (r.same_person.count(x)) {
            if (!visti.insert(x).second) return sbaglia(SamePersonFault::Cycle, chiave);
            x = r.same_person.at(x);
        }
    }

    // Prima passata: cosa succede a ogni riga (nessuna scrittura).
    struct Piano {
        int card = -1;   // la scheda che c'e' gia'
        Day dal = 0;
        ChoiceMode modo = ChoiceMode::Activation;
        ChoiceFrom da = ChoiceFrom::None;
        bool sopra_mano = false;   // versione nuova su una modifica a mano (K-CTR-216 v1)
    };
    std::vector<Piano> piani(read.rows.size());
    out.outcomes.resize(read.rows.size());
    const auto ferma = [&](std::size_t i, PersonRowFault f, std::vector<Param> extra = {}) {
        const PersonRowRead& x = read.rows[i];
        PersonCardOutcome& o = out.outcomes[i];
        o.kind = PersonCardOutcome::Kind::Stopped;
        o.fault = f;
        std::vector<Param> par = {text_param("scheda", x.number.empty() ? std::string("senza Numero") : x.number),
                                  number_param("riga", x.row), text_param("colonna", x.column_title)};
        for (Param& e : extra) par.push_back(std::move(e));
        problema(Check::PersonCardRowStopped, static_cast<int>(f), std::move(par), x.row);
    };
    for (std::size_t i = 0; i < read.rows.size(); ++i) {
        const PersonRowRead& x = read.rows[i];
        PersonCardOutcome& o = out.outcomes[i];
        Piano& pi = piani[i];
        o.row = x.row;
        o.number = x.number;
        if (x.fault != PersonRowFault::None) {
            ferma(i, x.fault);
            continue;
        }
        const PersonCardContent& k = x.content;
        pi.card = esistente(x.number, x.year);
        if (pi.card >= 0 && out.cards[static_cast<std::size_t>(pi.card)].contract.code != r.contract) {
            const PersonCard& c = out.cards[static_cast<std::size_t>(pi.card)];
            ferma(i, PersonRowFault::ContractDiffers, {text_param("codice", c.code), ref_param("contratto", Element::Contract, c.contract.code)});
            continue;
        }
        if (pi.card >= 0) {
            const PersonCard& c = out.cards[static_cast<std::size_t>(pi.card)];
            o.card = c.code;
            o.person = person_now(p, c.person);
            if (!c.versions.empty()) {
                const PersonCardVersion& ultima = c.versions.back();
                // Uguale all'ultima versione: niente da fare, prima di ogni scelta di data (K-025).
                if (same_person_content(ultima.content, k)) {
                    o.kind = PersonCardOutcome::Kind::Same;
                    o.version = ultima.number;
                    o.valid = ultima.valid;
                    o.choice_unused = r.by_number.count(x.number) > 0;
                    continue;
                }
                // D9: l'ultima versione e' a mano e il file e' quello di prima: la modifica a mano resta.
                if (ultima.origin == PersonVersionOrigin::Manual) {
                    const PersonCardVersion* dal_file = nullptr;
                    for (auto v = c.versions.rbegin(); v != c.versions.rend(); ++v)
                        if (v->origin == PersonVersionOrigin::File) {
                            dal_file = &*v;
                            break;
                        }
                    if (dal_file && same_person_content(dal_file->content, k)) {
                        o.kind = PersonCardOutcome::Kind::ManualKept;
                        o.version = ultima.number;
                        o.valid = ultima.valid;
                        o.choice_unused = r.by_number.count(x.number) > 0;
                        continue;
                    }
                    pi.sopra_mano = true;
                }
            }
        }
        // La data da cui vale (come le schede dei giri).
        const bool serve_scelta = k.period.from < r.taken;
        PersonDateChoice scelta;
        const auto it = r.by_number.find(x.number);
        if (it != r.by_number.end() && (serve_scelta || it->second.kind == PersonDateChoice::Kind::Date)) {
            scelta = it->second;
            pi.da = ChoiceFrom::Card;
        } else if (serve_scelta && r.file_choice.kind != PersonDateChoice::Kind::None) {
            scelta = r.file_choice;
            pi.da = ChoiceFrom::File;
        }
        pi.dal = k.period.from;
        if (serve_scelta || pi.da != ChoiceFrom::None) {
            switch (scelta.kind) {
                case PersonDateChoice::Kind::None:
                    ferma(i, PersonRowFault::ChoiceMissing, {date_param("dal", k.period.from), date_param("presa_in_carico", r.taken)});
                    continue;
                case PersonDateChoice::Kind::Activation: pi.dal = k.period.from; pi.modo = ChoiceMode::Activation; break;
                case PersonDateChoice::Kind::TakenInCharge: pi.dal = r.taken; pi.modo = ChoiceMode::TakenInCharge; break;
                case PersonDateChoice::Kind::Date: pi.dal = scelta.date; pi.modo = ChoiceMode::Date; break;
            }
        }
        if (pi.dal < k.period.from) {
            ferma(i, PersonRowFault::ChoiceBeforeStart, {date_param("scelta", pi.dal), date_param("dal", k.period.from), date_param("al", k.period.to)});
            continue;
        }
        if (pi.dal > k.period.to) {
            ferma(i, PersonRowFault::ChoiceAfterEnd, {date_param("scelta", pi.dal), date_param("dal", k.period.from), date_param("al", k.period.to)});
            continue;
        }
        // Una versione senza giorni, o che lascerebbe senza giorni quella di prima accorciata, non si scrive.
        if (!person_version_fits(pi.card >= 0 ? &out.cards[static_cast<std::size_t>(pi.card)] : nullptr, k, {pi.dal, k.period.to})) {
            ferma(i, PersonRowFault::VersionWithoutDays);
            continue;
        }
        o.kind = pi.card >= 0 ? PersonCardOutcome::Kind::NewVersion : PersonCardOutcome::Kind::New;
        o.valid = {pi.dal, k.period.to};
    }

    // Seconda passata: la persona delle schede nuove con --stessa-persona (una riga del file che si ferma ferma anche questa).
    std::vector<PersonaDellaRiga> chi(read.rows.size());
    const std::function<PersonaDellaRiga(std::size_t)> risolvi = [&](std::size_t i) -> PersonaDellaRiga {
        if (chi[i].fatta) return chi[i];
        PersonaDellaRiga z;
        z.fatta = true;
        const PersonCardOutcome& o = out.outcomes[i];
        if (o.kind == PersonCardOutcome::Kind::Stopped) {
            z.ferma = true;
        } else if (o.kind != PersonCardOutcome::Kind::New) {
            z.code = o.person;
        } else if (const auto m = r.same_person.find(read.rows[i].number); m == r.same_person.end()) {
            z.row = static_cast<int>(i);
        } else if (codice_persona(m->second)) {
            z.code = m->second;
        } else if (const auto f = per_numero.find(m->second); f != per_numero.end()) {
            const PersonaDellaRiga d = risolvi(f->second.front());
            if (d.ferma) {
                ferma(i, PersonRowFault::SamePersonStopped, {text_param("altra", m->second)});
                z.ferma = true;
            } else {
                z.code = d.code;
                z.row = d.row;
            }
        } else {
            z.code = persona_del_pacchetto[m->second];
        }
        chi[i] = z;
        return z;
    };
    for (std::size_t i = 0; i < read.rows.size(); ++i) risolvi(i);

    // Terza passata: le persone nuove (nell'ordine del file), poi le schede e le versioni.
    const std::set<Code> usati = all_codes(p, true);
    const auto nuovo = [&](int& ultimo, const std::string& prefisso) {
        for (;;) {
            const Code c = codice_numero(prefisso, ++ultimo);
            if (!usati.count(c)) return c;
        }
    };
    std::map<std::size_t, Code> nate;   // riga -> la sua persona nuova
    std::vector<Code> persone_nuove;
    for (std::size_t i = 0; i < read.rows.size(); ++i) {
        if (out.outcomes[i].kind != PersonCardOutcome::Kind::New || chi[i].row != static_cast<int>(i)) continue;
        TransportedPerson t;
        t.code = nuovo(out.persons_last, "PT-");
        t.name = read.rows[i].name;
        t.mark = ManualMark{r.reference, r.taken};
        t.user = r.user;
        t.from_file = true;
        nate[i] = t.code;
        persone_nuove.push_back(t.code);
        out.persons.push_back(std::move(t));
    }
    for (std::size_t i = 0; i < read.rows.size(); ++i) {
        const PersonRowRead& x = read.rows[i];
        PersonCardOutcome& o = out.outcomes[i];
        const Piano& pi = piani[i];
        if (o.kind == PersonCardOutcome::Kind::Stopped) continue;
        if (o.kind == PersonCardOutcome::Kind::New) {
            o.person = chi[i].row >= 0 ? nate[static_cast<std::size_t>(chi[i].row)] : chi[i].code;
            o.new_person = chi[i].row == static_cast<int>(i);
        }
        // K-CTR-215: il nome sulla scheda e' diverso da quello della persona (la persona non cambia mai da sola).
        if (const TransportedPerson* t = persona(o.person); t && !o.new_person && !t->name.empty() && !stessa_parola(t->name, x.name))
            problema(Check::PersonNameDiffers, 0, {text_param("scheda", x.number), text_param("persona", o.person)}, x.row);
        if (o.kind == PersonCardOutcome::Kind::Same) continue;
        if (o.kind == PersonCardOutcome::Kind::ManualKept) {
            problema(Check::PersonManualKept, 0, {text_param("scheda", x.number), text_param("codice", o.card), number_param("versione", o.version)},
                     x.row);
            continue;
        }
        if (x.departure_text || x.arrival_text)
            problema(Check::PersonSideUnrecognized, x.departure_text && x.arrival_text ? 2 : x.departure_text ? 0 : 1,
                     {text_param("scheda", x.number)}, x.row);
        PersonCardVersion nv;
        nv.valid = o.valid;
        nv.taken = r.taken;
        nv.reference = r.reference;
        nv.user = r.user;
        nv.origin = PersonVersionOrigin::File;
        nv.mode = pi.modo;
        nv.from = pi.da;
        nv.content = x.content;
        if (o.kind == PersonCardOutcome::Kind::New) {
            nv.number = 1;
            PersonCard c;
            c.code = nuovo(out.cards_last, "SP-");
            c.client = Ref{r.client, {}};
            c.contract = Ref{r.contract, {}};
            c.profile = Ref{r.profile, {}};
            c.number = x.number;
            c.year = x.year;
            c.person = o.person;
            c.versions.push_back(nv);
            o.card = c.code;
            o.version = 1;
            out.cards.push_back(std::move(c));
            continue;
        }
        // Versione nuova: le versioni dalla data scelta in poi si tolgono; quella che vale il giorno prima finisce il giorno prima.
        PersonCard& c = out.cards[static_cast<std::size_t>(pi.card)];
        o.changes = person_content_changes(c.versions.back().content, x.content);
        o.removed = add_person_version(c, nv, p.removed_person_cards, ricordati);
        const int numero = c.versions.back().number;
        o.version = numero;
        if (pi.sopra_mano)
            problema(Check::PersonManualKept, 1, {text_param("scheda", x.number), text_param("codice", c.code), number_param("versione", numero)}, x.row);
    }
    // K-CTR-210: le persone nuove con lo stesso nome (o forse la stessa) di un'altra persona.
    std::map<Code, int> riga_della;
    for (const auto& [i, c] : nate) riga_della[c] = read.rows[i].row;
    for (const PersonPair& pp : person_pairs(out.persons, p.person_decisions, persone_nuove)) {
        const Code& nuova = riga_della.count(pp.b->code) ? pp.b->code : pp.a->code;
        problema(Check::PersonMaybeSame, pp.variant, {text_param("persona", pp.a->code), text_param("altra", pp.b->code)}, riga_della[nuova]);
    }
    std::stable_sort(out.problems.begin(), out.problems.end(), [](const Problem& a, const Problem& b) { return a.where.line < b.where.line; });
    std::stable_sort(out.cards.begin(), out.cards.end(), [](const PersonCard& a, const PersonCard& b) { return a.code < b.code; });
    std::stable_sort(out.persons.begin(), out.persons.end(), [](const TransportedPerson& a, const TransportedPerson& b) { return a.code < b.code; });
    out.remembered_places = ricordati.codes();
    out.remembered_now = ricordati.now();
    return out;
}

// --- Le persone ------------------------------------------------------------------------------------------------------------

bool person_same_name(const std::string& a, const std::string& b) { return stessa_parola(a, b); }

namespace {

// Una lettera cambiata, in piu' o in meno.
bool una_lettera(const std::string& a, const std::string& b) {
    if (a == b) return false;
    if (a.size() == b.size()) {
        int diverse = 0;
        for (std::size_t i = 0; i < a.size(); ++i) diverse += a[i] != b[i];
        return diverse == 1;
    }
    const std::string& lunga = a.size() > b.size() ? a : b;
    const std::string& corta = a.size() > b.size() ? b : a;
    if (lunga.size() != corta.size() + 1) return false;
    std::size_t i = 0;
    while (i < corta.size() && corta[i] == lunga[i]) ++i;
    return corta.compare(i, std::string::npos, lunga, i + 1, std::string::npos) == 0;
}

bool forse_la_stessa(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    if (a.empty() || b.empty() || a == b) return false;
    std::vector<std::string> sa = a, sb = b;
    std::sort(sa.begin(), sa.end());
    std::sort(sb.begin(), sb.end());
    if (sa == sb) return true;   // le stesse parole in un altro ordine
    const std::vector<std::string>& corta = sa.size() < sb.size() ? sa : sb;
    const std::vector<std::string>& lunga = sa.size() < sb.size() ? sb : sa;
    if (corta.size() >= 2 && corta.size() < lunga.size() && std::includes(lunga.begin(), lunga.end(), corta.begin(), corta.end())) return true;
    if (a.size() != b.size()) return false;
    int diverse = -1;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] == b[i]) continue;
        if (diverse >= 0) return false;
        diverse = static_cast<int>(i);
    }
    if (diverse < 0) return false;
    const std::string& x = a[static_cast<std::size_t>(diverse)];
    const std::string& y = b[static_cast<std::size_t>(diverse)];
    return std::max(x.size(), y.size()) >= 4 && una_lettera(x, y);
}

}  // namespace

bool person_maybe_same(const std::string& a, const std::string& b) {
    if (person_same_name(a, b)) return false;
    return forse_la_stessa(parole_di(a), parole_di(b));
}

std::vector<PersonPair> person_pairs(const std::vector<TransportedPerson>& persons, const std::vector<PersonDecision>& decisions,
                                     const std::vector<Code>& only) {
    std::vector<PersonPair> out;
    std::set<std::pair<Code, Code>> diverse;
    for (const PersonDecision& d : decisions)
        if (!d.same) {
            diverse.insert({d.person, d.other});
            diverse.insert({d.other, d.person});
        }
    const std::set<Code> solo(only.begin(), only.end());
    std::vector<const TransportedPerson*> vive;
    std::vector<std::string> nomi;
    std::vector<std::vector<std::string>> parole;
    for (const TransportedPerson& t : persons)
        if (!t.merged_into && !t.name.empty()) {
            vive.push_back(&t);
            nomi.push_back(normalize_name(t.name));
            parole.push_back(parole_di(t.name));
        }
    for (std::size_t i = 0; i < vive.size(); ++i)
        for (std::size_t j = i + 1; j < vive.size(); ++j) {
            if (!solo.empty() && !solo.count(vive[i]->code) && !solo.count(vive[j]->code)) continue;
            if (diverse.count({vive[i]->code, vive[j]->code})) continue;
            int variante = -1;
            if (!nomi[i].empty() && nomi[i] == nomi[j]) variante = 0;
            else if (forse_la_stessa(parole[i], parole[j])) variante = 1;
            if (variante >= 0) out.push_back(PersonPair{vive[i], vive[j], variante});
        }
    return out;
}

Code person_now(const Package& p, const Code& person) {
    Code c = person;
    for (std::size_t k = 0; k <= p.transported.size(); ++k) {
        const TransportedPerson* t = nullptr;
        for (const TransportedPerson& x : p.transported)
            if (x.code == c) t = &x;
        if (!t || !t->merged_into) return c;
        c = *t->merged_into;
    }
    return c;
}

// --- Il viaggio di un giorno --------------------------------------------------------------------------------------------------

const PersonCardVersion* person_version_on(const PersonCard& c, Day d) {
    const PersonCardVersion* out = nullptr;
    for (const PersonCardVersion& v : c.versions)
        if (dentro(v.valid, d)) out = &v;
    return out;
}

const PersonSuspension* person_suspension_on(const Package& p, const PersonCard& c, const PersonCardVersion& v, Day d) {
    const Code chi = person_now(p, c.person);
    for (const PersonSuspension& s : p.person_suspensions) {
        if (!dentro(s.range, d)) continue;
        switch (s.target) {
            case SuspensionTarget::Card:
                if (s.code == c.code) return &s;
                break;
            case SuspensionTarget::Person:
                if (person_now(p, s.code) == chi) return &s;
                break;
            case SuspensionTarget::Place:
                if ((v.content.departure.kind == PersonSideKind::Place && v.content.departure.place == s.code) ||
                    (v.content.arrival.kind == PersonSideKind::Place && v.content.arrival.place == s.code))
                    return &s;
                break;
        }
    }
    return nullptr;
}

const DeliveryException* person_delivery_on(const Package& p, const Code& person, const PersonCardVersion& v, Day d) {
    const Code chi = person_now(p, person);
    // Dove la persona scende (K-033): il centro all'andata; al ritorno il punto del giorno o, senza punto, la casa del giorno.
    const PersonStop scende = person_stop_on(p, person, v, false, d);
    for (const DeliveryException& e : p.deliveries) {
        if (!e.known || e.direction != v.content.direction || !dentro(e.range, d) || !covers_weekday(e.days, d) || person_now(p, e.person) != chi)
            continue;
        bool vale = false;
        switch (scende.kind) {
            case PersonStopKind::Side: vale = !e.home && !scende.place.empty() && e.place == scende.place; break;
            case PersonStopKind::Point: vale = !e.home && e.place == scende.place; break;
            // "A casa": la casa del primo giorno dell'eccezione che ne ha una; dal primo giorno con una casa diversa e' finita (K-033, scelta
            // dell'arbitro). Senza casa vale solo se nel suo periodo, fino a quel giorno, non c'e' ancora stata una casa.
            case PersonStopKind::Home: vale = e.home && !home_exception_state(p, e, d).ended_on; break;
            case PersonStopKind::NoHome: vale = e.home && !home_exception_state(p, e, d).home; break;
            case PersonStopKind::Undecided: break;   // un punto o una casa da decidere: nessuna eccezione, la consegna a un responsabile
        }
        if (vale) return &e;
    }
    return nullptr;
}

std::optional<PersonTripDay> person_trip(const Package& p, const Index& idx, const PersonCard& c, Day d) {
    const PersonCardVersion* v = person_version_on(c, d);
    const Weekday w = weekday_of(d);
    if (!v || !v->content.has_day(w)) return std::nullopt;
    PersonTripDay t;
    t.version = v;
    t.client_time = v->content.reference(w);
    // L'orario: l'ultima scelta per quel giorno della settimana, dal suo giorno in poi.
    for (const PersonTimeChoice& s : c.times)
        if (s.day == w && s.from <= d && (!t.time_choice || s.from >= t.time_choice->from)) t.time_choice = &s;
    if (const PersonTimeChoice* s = t.time_choice) {
        t.state = s->state;
        if (s->state == PersonTimeState::Confirmed) t.company_time = s->client_time;
        if (s->state == PersonTimeState::Changed) t.company_time = s->time;
        t.client_changed = s->state != PersonTimeState::Provisional && s->client_time != t.client_time;
    }
    // Chi fa il viaggio: la regola del file, poi l'ultima scelta a mano.
    t.who = v->content.who;
    for (const PersonWhoChoice& s : c.who)
        if (s.day == w && s.from <= d && (!t.who_choice || s.from >= t.who_choice->from)) t.who_choice = &s;
    if (const PersonWhoChoice* s = t.who_choice) {
        t.who = s->who;
        std::vector<std::string> ora;
        for (const PersonCompany& x : v->content.companies) ora.push_back(x.text);
        t.companies_changed = ora != s->client_companies;
    }
    t.suspension = person_suspension_on(p, c, *v, d);
    t.institute = person_institute(idx, v->content);
    t.calendar = institute_calendar_on(idx, t.institute, d);
    t.calendar_closed = t.calendar == CalendarCover::Closed;
    return t;
}

// --- I valori dall'ingresso standard ----------------------------------------------------------------------------------------

namespace {
// La chiave di una parola scritta da una persona: senza accenti, spazi e segni ridotti a uno spazio, in minuscolo ("Lunedì" e
// "LUNEDI" valgono "lunedi"); si confronta con le parole del programma, scritte in minuscolo e senza accenti.
std::string chiave(const std::string& t) {
    std::string n = normalize_name(t);
    for (char& c : n)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return n;
}
}  // namespace

const char* person_weekday_name(Weekday w) { return kGiorni[static_cast<int>(w)]; }

std::optional<Weekday> person_weekday_from(const std::string& t) {
    const std::string n = chiave(t);
    for (int i = 0; i < 7; ++i)
        if (n == kGiorni[i]) return static_cast<Weekday>(i);
    return std::nullopt;
}

namespace {

std::optional<bool> si_no_testo(const std::string& t) {
    const std::string n = chiave(t);
    if (n == "si") return true;
    if (n == "no") return false;
    return std::nullopt;
}
std::optional<ServiceKind> tipo_servizio_di(const std::string& t) {
    const std::string m = chiave(t);
    if (m == "linea") return ServiceKind::Line;
    if (m == "scolastico") return ServiceKind::School;
    if (m == "disabili") return ServiceKind::Disability;
    if (m == "ncc") return ServiceKind::Ncc;
    if (m == "altro") return ServiceKind::Other;
    return std::nullopt;
}
std::optional<GroupType> tipo_gruppo_di(const std::string& t) {
    const std::string m = chiave(t);
    if (m == "studenti") return GroupType::Students;
    if (m == "disabili") return GroupType::Disabled;
    if (m == "utenti linea") return GroupType::LineUsers;
    if (m == "adulti autorizzati") return GroupType::AuthorizedAdults;
    if (m == "altro") return GroupType::Other;
    return std::nullopt;
}
// "tipo / gruppo", ognuno con ": descrizione" per "altro" (come le schede della ditta).
std::optional<CardKind> tipo_di(const std::string& t) {
    const std::vector<std::string> p = dividi(t, "/");
    if (p.size() != 2) return std::nullopt;
    CardKind k;
    const auto parte = [](const std::string& x, std::string& descr) -> std::string {
        const std::size_t c = x.find(':');
        if (c == std::string::npos) return pulito(x);
        descr = pulito(x.substr(c + 1));
        return pulito(x.substr(0, c));
    };
    const auto s = tipo_servizio_di(parte(p[0], k.kind_description));
    const auto g = tipo_gruppo_di(parte(p[1], k.group_description));
    if (!s || !g) return std::nullopt;
    if ((*s == ServiceKind::Other) != !k.kind_description.empty()) return std::nullopt;
    if ((*g == GroupType::Other) != !k.group_description.empty()) return std::nullopt;
    if (k.kind_description.size() > kTestoMassimo || k.group_description.size() > kTestoMassimo) return std::nullopt;
    k.kind = *s;
    k.group = *g;
    return k;
}
// "nostra", "ditta CODICE", "altra Nome", "da decidere".
std::optional<PersonWho> chi_di(const std::string& t) {
    PersonWho w;
    const std::string n = chiave(t);
    if (n == "nostra") {
        w.who = TripWho::Ours;
        return w;
    }
    if (n == "da decidere") {
        w.who = TripWho::Undecided;
        return w;
    }
    const std::size_t sp = t.find(' ');
    if (sp == std::string::npos) return std::nullopt;
    const std::string prima = chiave(t.substr(0, sp)), resto = pulito(t.substr(sp + 1));
    if (resto.empty() || resto.size() > kTestoMassimo) return std::nullopt;
    w.who = TripWho::Other;
    if (prima == "ditta" && codice_ok(resto)) {
        w.company = resto;
        return w;
    }
    if (prima == "altra") {
        w.other = resto;
        return w;
    }
    return std::nullopt;
}
std::optional<PersonSide> lato_di(const std::string& t) {
    PersonSide s;
    if (chiave(t) == "casa") return s;
    if (!codice_ok(t)) return std::nullopt;
    s.kind = PersonSideKind::Place;
    s.place = t;
    s.match = PersonPlaceMatch::Code;
    return s;
}
std::optional<Direction> verso_di(const std::string& t) {
    const std::string n = chiave(t);
    if (n == "andata") return Direction::Outbound;
    if (n == "ritorno") return Direction::Return;
    return std::nullopt;
}
std::optional<EscortBy> di_chi(const std::string& t) {
    const std::string n = chiave(t);
    if (n == "committente") return EscortBy::Client;
    if (n == "famiglia") return EscortBy::Family;
    if (n == "centro") return EscortBy::Center;
    if (n == "azienda") return EscortBy::Company;
    if (n == "altro") return EscortBy::Other;
    return std::nullopt;
}
std::optional<int> anno_di(const std::string& t) {
    std::string a = t;
    if (t.size() == 9 && (t[4] == '/' || t[4] == '-')) {
        if (!solo_cifre(t.substr(5)) || !solo_cifre(t.substr(0, 4)) || std::stoi(t.substr(5)) != std::stoi(t.substr(0, 4)) + 1) return std::nullopt;
        a = t.substr(0, 4);
    }
    if (a.size() != 4 || !solo_cifre(a)) return std::nullopt;
    const int n = std::stoi(a);
    if (n < 1900 || n > 2100) return std::nullopt;
    return n;
}

}  // namespace

std::vector<std::string> PersonLines::AddressLines::fields() const {
    std::vector<std::string> out;
    if (name) out.push_back("nome");
    if (legacy) out.push_back("indirizzo");
    if (street) out.push_back("via");
    if (number) out.push_back("civico");
    if (hamlet) out.push_back("frazione");
    if (municipality) out.push_back("comune");
    if (postcode) out.push_back("cap");
    if (coord_set) out.push_back("coordinate");
    if (note) out.push_back("nota");
    return out;
}

namespace {

// "46.0712, 11.1213": due numeri decimali (con il punto) separati da una virgola, latitudine e longitudine nei loro limiti (WGS84).
std::optional<double> decimale_di(const std::string& t) {
    if (t.empty() || t.size() > 20) return std::nullopt;
    std::size_t i = 0;
    if (t[0] == '-' || t[0] == '+') ++i;
    bool cifre = false, punto = false;
    for (; i < t.size(); ++i) {
        if (t[i] >= '0' && t[i] <= '9') cifre = true;
        else if (t[i] == '.' && !punto) punto = true;
        else return std::nullopt;
    }
    if (!cifre) return std::nullopt;
    return std::strtod(t.c_str(), nullptr);
}
std::optional<Coord> coordinate_di(const std::string& t) {
    const std::vector<std::string> v = dividi(t, ",");
    if (v.size() != 2) return std::nullopt;
    const std::optional<double> lat = decimale_di(v[0]), lon = decimale_di(v[1]);
    if (!lat || !lon || *lat < -90.0 || *lat > 90.0 || *lon < -180.0 || *lon > 180.0) return std::nullopt;
    return Coord{*lat, *lon};
}

}  // namespace

PersonLines parse_person_lines(const std::vector<std::string>& lines, PersonLinesMode mode) {
    PersonLines in;
    std::set<std::string> visti;
    int n = 0;
    const auto sbagliata = [&](PersonLinesFault f, const std::string& campo) {
        in.fault = f;
        in.field = campo;
        in.line = n;
        return in;
    };
    PersonAddress indirizzo;
    bool con_indirizzo = false;
    bool tutti = false, un_giorno = false;
    for (const std::string& riga : lines) {
        ++n;
        const std::size_t due = riga.find(':');
        if (due == std::string::npos) return sbagliata(PersonLinesFault::UnknownField, pulito(riga));
        const std::string campo = chiave(riga.substr(0, due));
        const std::string valore = pulito(riga.substr(due + 1));
        if (campo.empty()) return sbagliata(PersonLinesFault::UnknownField, pulito(riga.substr(0, due)));
        if (!visti.insert(campo).second) return sbagliata(PersonLinesFault::RepeatedField, campo);
        const auto male = [&]() { return sbagliata(PersonLinesFault::BadValue, campo); };
        const auto testo = [&](std::optional<std::string>& dove, bool vuoto_ok) -> bool {
            if ((!vuoto_ok && valore.empty()) || valore.size() > kTestoMassimo) return false;
            dove = valore;
            return true;
        };
        // I giorni (tutti i modi che li hanno).
        const std::optional<Weekday> giorno = person_weekday_from(campo);
        const bool e_tutti = campo == "tutti";
        if ((giorno || e_tutti) && (mode == PersonLinesMode::Card || mode == PersonLinesMode::Times || mode == PersonLinesMode::Who)) {
            if (e_tutti && mode == PersonLinesMode::Card) return sbagliata(PersonLinesFault::UnknownField, campo);
            if ((e_tutti && un_giorno) || (giorno && tutti)) return sbagliata(PersonLinesFault::RepeatedField, campo);
            (e_tutti ? tutti : un_giorno) = true;
            PersonDayLine d;
            d.all = e_tutti;
            if (giorno) d.day = *giorno;
            d.line = n;
            if (mode == PersonLinesMode::Card) {
                if (chiave(valore) == "no") {
                    d.remove = true;
                } else {
                    const auto m = minutes_from_text(valore);
                    if (!m || *m >= 48 * 60) return male();
                    d.time = *m;
                }
            } else if (mode == PersonLinesMode::Times) {
                const std::string v = chiave(valore);
                if (v == "confermato") d.state = PersonTimeState::Confirmed;
                else if (v == "provvisorio") d.state = PersonTimeState::Provisional;
                else {
                    const auto m = minutes_from_text(valore);
                    if (!m || *m >= 48 * 60) return male();
                    d.state = PersonTimeState::Changed;
                    d.time = *m;
                }
            } else {
                const auto w = chi_di(valore);
                if (!w) return male();
                d.who = *w;
            }
            in.days.push_back(d);
            continue;
        }
        // K-033: le righe dell'indirizzo (casa, correzione, luogo nuovo di un punto).
        if (mode == PersonLinesMode::Home || mode == PersonLinesMode::Address || mode == PersonLinesMode::Point) {
            PersonLines::AddressLines& a = in.address_lines;
            const bool vuoto_ok = mode == PersonLinesMode::Address;
            std::optional<std::string>* dove = campo == "nome"       ? &a.name
                                               : campo == "indirizzo" ? &a.legacy
                                               : campo == "via"       ? &a.street
                                               : campo == "civico"    ? &a.number
                                               : campo == "frazione"  ? &a.hamlet
                                               : campo == "comune"    ? &a.municipality
                                               : campo == "cap"       ? &a.postcode
                                               : campo == "nota"      ? &a.note
                                                                      : nullptr;
            if (dove) {
                if (!testo(*dove, vuoto_ok)) return male();
                continue;
            }
            if (campo == "coordinate") {
                a.coord_set = true;
                if (valore.empty()) {
                    if (!vuoto_ok) return male();
                    continue;
                }
                a.coord = coordinate_di(valore);
                if (!a.coord) return male();
                continue;
            }
        }
        // I giorni di un'eccezione alla consegna o di un punto (K-033): "giorni: lunedi, venerdi" o "tutti".
        if (campo == "giorni" && (mode == PersonLinesMode::Delivery || mode == PersonLinesMode::Point)) {
            if (chiave(valore) == "tutti") {
                in.all_days = true;
                in.weekdays = std::vector<Weekday>{};
                continue;
            }
            std::vector<Weekday> g;
            for (const std::string& x : dividi(valore, ",")) {
                const std::optional<Weekday> w = person_weekday_from(x);
                if (!w || std::find(g.begin(), g.end(), *w) != g.end()) return male();
                g.push_back(*w);
            }
            if (g.empty()) return male();
            std::sort(g.begin(), g.end());
            in.weekdays = g;
            continue;
        }
        switch (mode) {
            case PersonLinesMode::Home:
                if (campo != "casa") return sbagliata(PersonLinesFault::UnknownField, campo);
                if (chiave(valore) == "nessuna") {
                    in.home_none = true;
                } else {
                    if (!codice_ok(valore)) return male();
                    in.home_code = valore;
                }
                continue;
            case PersonLinesMode::Address: return sbagliata(PersonLinesFault::UnknownField, campo);
            case PersonLinesMode::Point:
                if (campo == "verso") {
                    in.direction = verso_di(valore);
                    if (!in.direction) return male();
                } else if (campo == "luogo") {
                    if (!codice_ok(valore)) return male();
                    in.place = valore;
                } else if (campo == "documento") {
                    if (!testo(in.document, false)) return male();
                } else if (campo == "autorizzata da") {
                    if (!testo(in.authorized_by, false)) return male();
                } else if (campo == "consegna") {
                    const std::string v = chiave(valore);
                    if (v == "nessuno") in.delivery_none = true;
                    else if (v == "responsabile") in.delivery_none = false;
                    else return male();
                } else {
                    return sbagliata(PersonLinesFault::UnknownField, campo);
                }
                continue;
            case PersonLinesMode::Name:
                if (campo != "nome") return sbagliata(PersonLinesFault::UnknownField, campo);
                if (!testo(in.name, false)) return male();
                continue;
            case PersonLinesMode::Suspension:
                if (campo != "motivo") return sbagliata(PersonLinesFault::UnknownField, campo);
                {
                    const std::string v = chiave(valore);
                    if (v == "chiusura") in.reason = SuspensionReason::Closure;
                    else if (v == "assenza") in.reason = SuspensionReason::Absence;
                    else if (v == "altro") in.reason = SuspensionReason::Other;
                    else return male();
                }
                continue;
            case PersonLinesMode::Delivery:
                if (campo == "verso") {
                    in.direction = verso_di(valore);
                    if (!in.direction) return male();
                } else if (campo == "luogo") {
                    const auto s = lato_di(valore);
                    if (!s) return male();
                    in.home = s->kind == PersonSideKind::Home;
                    if (!in.home) in.place = s->place;
                } else if (campo == "documento") {
                    if (!testo(in.document, false)) return male();
                } else if (campo == "autorizzata da") {
                    if (!testo(in.authorized_by, false)) return male();
                } else {
                    return sbagliata(PersonLinesFault::UnknownField, campo);
                }
                continue;
            case PersonLinesMode::Derogation:
                if (campo == "giorni") {
                    if (chiave(valore) == "tutti") {
                        in.all_days = true;
                        in.weekdays = std::vector<Weekday>{};
                        continue;
                    }
                    std::vector<Weekday> g;
                    for (const std::string& x : dividi(valore, ",")) {
                        const std::optional<Weekday> w = person_weekday_from(x);
                        if (!w || std::find(g.begin(), g.end(), *w) != g.end()) return male();
                        g.push_back(*w);
                    }
                    if (g.empty()) return male();
                    std::sort(g.begin(), g.end());
                    in.weekdays = g;
                } else if (campo == "dalle" || campo == "alle") {
                    const auto m = minutes_from_text(valore);
                    if (!m || *m >= 48 * 60) return male();
                    (campo == "dalle" ? in.from_time : in.to_time) = *m;
                } else if (campo == "motivo") {
                    if (!testo(in.motive, false)) return male();
                } else if (campo == "autorizzata da") {
                    if (!testo(in.authorized_by, false)) return male();
                } else {
                    return sbagliata(PersonLinesFault::UnknownField, campo);
                }
                continue;
            case PersonLinesMode::TimeSeen:
                // K-037: solo il motivo; vuoto si legge, e lo rifiuta il comando (K-ERR-075, con il suo messaggio).
                if (campo != "motivo") return sbagliata(PersonLinesFault::UnknownField, campo);
                if (!testo(in.motive, true)) return male();
                continue;
            case PersonLinesMode::Times:
            case PersonLinesMode::Who: return sbagliata(PersonLinesFault::UnknownField, campo);
            case PersonLinesMode::Card: break;
        }
        // La scheda.
        if (campo == "nome") {
            if (!testo(in.name, false)) return male();
        } else if (campo == "numero") {
            if (!testo(in.number, false)) return male();
        } else if (campo == "anno") {
            in.year = anno_di(valore);
            if (!in.year) return male();
        } else if (campo == "dal" || campo == "al") {
            const auto d = day_from_text(valore);
            if (!d) return male();
            (campo == "dal" ? in.from : in.to) = *d;
        } else if (campo == "verso") {
            in.direction = verso_di(valore);
            if (!in.direction) return male();
        } else if (campo == "partenza" || campo == "arrivo") {
            const auto s = lato_di(valore);
            if (!s) return male();
            (campo == "partenza" ? in.departure : in.arrival) = *s;
        } else if (campo == "via" || campo == "via2" || campo == "citta" || campo == "valle") {
            if (valore.size() > kTestoMassimo) return male();
            (campo == "via" ? indirizzo.street : campo == "via2" ? indirizzo.street2 : campo == "citta" ? indirizzo.town : indirizzo.valley) = valore;
            con_indirizzo = true;
        } else if (campo == "rinnovo" || campo == "attrezzato" || campo == "accompagnatore") {
            std::optional<bool> b;
            if (!valore.empty()) {
                b = si_no_testo(valore);
                if (!b) return male();
            }
            if (campo == "rinnovo") {
                in.renew_set = true;
                in.renew = b;
            } else if (campo == "attrezzato") {
                in.equipped_set = true;
                in.equipped = b;
            } else {
                in.escort_set = true;
                in.escort = b;
            }
        } else if (campo == "accompagnatore di") {
            in.escort_by = di_chi(valore);
            if (!in.escort_by) return male();
        } else if (campo == "ditte") {
            std::vector<PersonCompany> v;
            if (!valore.empty())
                for (const std::string& d : dividi(valore, ";")) {
                    if (d.empty() || d.size() > kTestoMassimo) return male();
                    v.push_back(PersonCompany{d, std::nullopt});
                }
            in.companies = v;
        } else if (campo == "fa") {
            in.who = chi_di(valore);
            if (!in.who) return male();
        } else if (campo == "tipo") {
            in.kind = tipo_di(valore);
            if (!in.kind) return male();
        } else {
            return sbagliata(PersonLinesFault::UnknownField, campo);
        }
    }
    if (con_indirizzo) in.address = indirizzo;
    return in;
}

// --- Controlli (kzero controlla) ---------------------------------------------------------------------------------------------

namespace {

std::string giorni_testo(const std::set<Weekday>& g) {
    std::string t;
    for (Weekday w : g) t += (t.empty() ? "" : ", ") + std::string(person_weekday_name(w));
    return t;
}

// Una scelta (orario o chi) e' usata se in qualche giorno dal suo "dal" (fino alla scelta dopo per lo stesso giorno della settimana) la
// scheda ha quel viaggio.
template <typename Scelta>
bool scelta_usata(const PersonCard& c, const std::vector<Scelta>& tutte, const Scelta& s) {
    Day fine = std::numeric_limits<Day>::max();
    for (const Scelta& x : tutte)
        if (&x != &s && x.day == s.day && x.from > s.from) fine = std::min(fine, x.from - 1);
    for (const PersonCardVersion& v : c.versions) {
        if (!v.content.has_day(s.day)) continue;
        const Day a = std::max(v.valid.from, s.from), b = std::min(v.valid.to, fine);
        if (a > b) continue;
        if (b - a >= 6) return true;
        for (Day d = a; d <= b; ++d)
            if (weekday_of(d) == s.day) return true;
    }
    return false;
}

}  // namespace

void check_person_cards(const Package& p, const Index& idx, std::vector<Problem>& out) {
    const auto add = [&](Check c, int variant, const Source& where, std::vector<Param> params) {
        out.push_back(Problem{c, variant, where, std::move(params)});
    };
    // K-CTR-218: i profili di lettura.
    std::set<Code> profili;
    for (const PersonProfile& pr : p.person_profiles) {
        const Param pp = text_param("profilo", pr.code);
        if (!profili.insert(pr.code).second) add(Check::PersonProfileInvalid, 0, pr.src, {pp});
        if (!idx.client(pr.client.code)) add(Check::PersonProfileInvalid, 1, pr.src, {pp, text_param("committente", pr.client.code)});
        for (const PersonProfileCompany& d : pr.companies)
            if (!idx.company(d.company)) add(Check::PersonProfileInvalid, 2, pr.src, {pp, text_param("azienda", d.company)});
        // Lo stesso giorno due volte, o due colonne semplici con lo stesso titolo (non si saprebbe quale leggere).
        std::set<Weekday> giorni;
        std::set<std::string> titoli;
        std::string doppio;
        for (const PersonProfileDay& d : pr.days) {
            if (!giorni.insert(d.day).second && doppio.empty()) doppio = d.title;
            if (pr.title_rows == 1 && !titoli.insert(normalize_name(d.title)).second && doppio.empty()) doppio = d.title;
        }
        const PersonProfile::Columns& k = pr.cols;
        const PersonProfileAddress* indirizzi[2] = {&pr.departure_address, &pr.arrival_address};
        std::vector<const std::string*> semplici = {&k.number, &k.year, &k.from, &k.to, &k.person, &k.departure, &k.arrival,
                                                    &k.equipped, &k.escort, &k.renew, &k.companies};
        for (const PersonProfileAddress* a : indirizzi)
            for (const std::string* t : {&a->street, &a->street2, &a->town, &a->valley}) semplici.push_back(t);
        for (const std::string* t : semplici)
            if (!t->empty() && !titoli.insert(normalize_name(*t)).second && doppio.empty()) doppio = *t;
        if (pr.title_rows == 2 && normalize_name(pr.time_arrival) == normalize_name(pr.time_departure) && doppio.empty()) doppio = pr.time_arrival;
        if (!doppio.empty()) add(Check::PersonProfileInvalid, 3, pr.src, {pp, text_param("titolo", doppio)});
    }
    if (!p.has_person_cards) return;
    // K-CTR-019 (variante 11): le schede persona sono persone una per una, solo nel livello completo.
    if (p.manifest.level == Level::NumbersOnly && (!p.transported.empty() || !p.person_cards.empty()))
        add(Check::NumbersOnlyPersonalData, 11, Source{"schede_persona.json", "", 0, 0},
            {number_param("persone", static_cast<long long>(p.transported.size()))});
    const DateRange periodo = p.manifest.period;
    std::map<Code, const TransportedPerson*> persone;
    std::map<Code, const PersonCard*> schede;
    // K-CTR-214: schede_persona.json che non torna (lo scrivono i comandi: cambiato a mano).
    for (const TransportedPerson& t : p.transported) {
        const Param pp = text_param("codice", t.code);
        const int n = numero_del_codice(t.code, "PT-");
        if (n == 0 || n > p.persons_last_number || !persone.emplace(t.code, &t).second) add(Check::PersonCardsInvalid, 0, t.src, {pp});
    }
    for (const TransportedPerson& t : p.transported) {
        if (!t.merged_into) continue;
        // Unita a una persona che c'e', diversa, senza giri.
        bool ok = *t.merged_into != t.code && persone.count(*t.merged_into);
        Code c = t.code;
        for (std::size_t k = 0; ok && k <= p.transported.size(); ++k) {
            const auto it = persone.find(c);
            if (it == persone.end() || !it->second->merged_into) break;
            c = *it->second->merged_into;
            if (k == p.transported.size()) ok = false;
        }
        if (!ok) add(Check::PersonCardsInvalid, 9, t.src, {text_param("codice", t.code)});
    }
    std::map<std::tuple<Code, std::string, int>, int> numeri;
    for (const PersonCard& c : p.person_cards) {
        const Param sp = text_param("codice", c.code);
        const int n = numero_del_codice(c.code, "SP-");
        if (n == 0 || n > p.person_cards_last_number || !schede.emplace(c.code, &c).second) add(Check::PersonCardsInvalid, 0, c.src, {sp});
        const auto pt = persone.find(c.person);
        if (pt == persone.end() || pt->second->merged_into) add(Check::PersonCardsInvalid, 1, c.src, {sp});
        const Contract* ct = idx.contract(c.contract.code);
        if (!ct || ct->client.code != c.client.code) add(Check::PersonCardsInvalid, 7, c.src, {sp});
        if (!c.number.empty() && ++numeri[{c.client.code, c.number, c.year}] == 2) add(Check::PersonCardsInvalid, 8, c.src, {sp});
        if (c.versions.empty()) add(Check::PersonCardsInvalid, 2, c.src, {sp, number_param("versione", 0)});
        for (std::size_t i = 0; i < c.versions.size(); ++i) {
            const PersonCardVersion& v = c.versions[i];
            const PersonCardContent& k = v.content;
            bool ok = v.valid.from <= v.valid.to && v.valid.from >= k.period.from && v.valid.to <= k.period.to && k.period.from <= k.period.to &&
                      person_version_has_days(k, v.valid);
            if (i > 0) ok = ok && v.valid.from > c.versions[i - 1].valid.to && v.number > c.versions[i - 1].number;
            const bool casa_p = k.departure.kind == PersonSideKind::Home, casa_a = k.arrival.kind == PersonSideKind::Home;
            ok = ok && casa_p != casa_a && (k.direction == Direction::Outbound) == casa_p;
            for (const PersonSide* s : {&k.departure, &k.arrival})
                if (s->kind == PersonSideKind::Place) ok = ok && idx.place(s->place) != nullptr;
            for (std::size_t d = 0; d < k.days.size(); ++d) {
                ok = ok && k.reference(k.days[d].day).has_value();
                if (d > 0) ok = ok && k.days[d].day > k.days[d - 1].day;
            }
            if (k.who.who == TripWho::Other && !k.who.company.empty()) ok = ok && idx.company(k.who.company) != nullptr;
            if (!ok) add(Check::PersonCardsInvalid, 2, v.src, {sp, number_param("versione", v.number)});
        }
        // Le scelte: due con lo stesso giorno e lo stesso "dal", o che non tornano.
        std::set<std::pair<int, Day>> orari, chi;
        for (const PersonTimeChoice& s : c.times) {
            const bool ok = orari.insert({static_cast<int>(s.day), s.from}).second && (s.state == PersonTimeState::Changed) == s.time.has_value();
            if (!ok) add(Check::PersonCardsInvalid, 3, s.src, {sp, text_param("giorno", person_weekday_name(s.day))});
        }
        for (const PersonWhoChoice& s : c.who) {
            const bool ok = chi.insert({static_cast<int>(s.day), s.from}).second &&
                            (s.who.who != TripWho::Other || s.who.company.empty() || idx.company(s.who.company));
            if (!ok) add(Check::PersonCardsInvalid, 3, s.src, {sp, text_param("giorno", person_weekday_name(s.day))});
        }
    }
    for (const PersonSuspension& s : p.person_suspensions) {
        bool ok = s.range.from <= s.range.to;
        switch (s.target) {
            case SuspensionTarget::Card: ok = ok && schede.count(s.code); break;
            case SuspensionTarget::Person: ok = ok && persone.count(s.code); break;
            case SuspensionTarget::Place: ok = ok && idx.place(s.code); break;
        }
        if (!ok) add(Check::PersonCardsInvalid, 4, s.src, {text_param("codice", s.code)});
    }
    for (const DeliveryException& e : p.deliveries) {
        if (!e.known) continue;
        const bool ok = persone.count(e.person) && !e.document.empty() && !e.authorized_by.empty() && e.range.from <= e.range.to &&
                        (e.home || idx.place(e.place));
        if (!ok) add(Check::PersonCardsInvalid, 5, e.src, {text_param("codice", e.person)});
    }
    for (const PersonDecision& d : p.person_decisions)
        if (!persone.count(d.person) || !persone.count(d.other) || d.person == d.other)
            add(Check::PersonCardsInvalid, 6, d.src, {text_param("codice", d.person)});

    // Gli avvisi sul periodo del pacchetto (mai l'orologio).
    for (const PersonCard& c : p.person_cards) {
        const Param sp = text_param("scheda", c.code);
        if (c.versions.empty()) continue;
        // K-CTR-206: l'ultima versione finisce dentro il periodo e nessun'altra scheda della persona continua quel verso.
        const PersonCardVersion& ultima = c.versions.back();
        const Day fine = ultima.valid.to;
        if (fine >= periodo.from && fine < periodo.to) {
            const Code chi = person_now(p, c.person);
            bool continua = false;
            for (const PersonCard& x : p.person_cards) {
                if (&x == &c || person_now(p, x.person) != chi) continue;
                const PersonCardVersion* v = person_version_on(x, fine + 1);
                continua = continua || (v && v->content.direction == ultima.content.direction);
            }
            if (!continua) add(Check::PersonCardExpired, ultima.content.renew.value_or(false) ? 1 : 0, ultima.src, {sp, date_param("fine", fine)});
        }
        // K-CTR-207, 208, 209, 212: i viaggi dei giorni del periodo.
        int da_decidere = 0, provvisori = 0, nostri = 0, altri = 0;
        std::optional<Day> primo_dd, primo_pr, primo_orario, primo_ditte;
        std::set<Weekday> g_dd, g_pr, g_orario, g_ditte;
        for (Day d = periodo.from; d <= periodo.to; ++d) {
            const std::optional<PersonTripDay> t = person_trip(p, idx, c, d);
            if (!t || !t->runs()) continue;
            const Weekday w = weekday_of(d);
            switch (t->who.who) {
                case TripWho::Undecided:
                    ++da_decidere;
                    if (!primo_dd) primo_dd = d;
                    g_dd.insert(w);
                    break;
                case TripWho::Ours:
                    ++nostri;
                    if (t->state == PersonTimeState::Provisional) {
                        ++provvisori;
                        if (!primo_pr) primo_pr = d;
                        g_pr.insert(w);
                    }
                    break;
                case TripWho::Other: ++altri; break;
            }
            if (t->client_changed) {
                if (!primo_orario) primo_orario = d;
                g_orario.insert(w);
            }
            if (t->companies_changed) {
                if (!primo_ditte) primo_ditte = d;
                g_ditte.insert(w);
            }
        }
        if (da_decidere)
            add(Check::PersonTripsUndecided, 0, c.src, {sp, number_param("viaggi", da_decidere), date_param("primo", *primo_dd), text_param("giorni", giorni_testo(g_dd))});
        if (provvisori)
            add(Check::PersonTimesProvisional, 0, c.src, {sp, number_param("viaggi", provvisori), date_param("primo", *primo_pr), text_param("giorni", giorni_testo(g_pr))});
        if (primo_orario) add(Check::PersonClientChanged, 0, c.src, {sp, date_param("primo", *primo_orario), text_param("giorni", giorni_testo(g_orario))});
        if (primo_ditte) add(Check::PersonClientChanged, 1, c.src, {sp, date_param("primo", *primo_ditte), text_param("giorni", giorni_testo(g_ditte))});
        if (altri && !nostri && !da_decidere) add(Check::PersonCardNoOurs, 0, c.src, {sp});
        // K-CTR-217: una scelta su un viaggio che la scheda non ha piu'.
        for (const PersonTimeChoice& s : c.times)
            if (!scelta_usata(c, c.times, s))
                add(Check::PersonChoiceVoid, 0, s.src, {sp, text_param("giorno", person_weekday_name(s.day)), date_param("dal", s.from)});
        for (const PersonWhoChoice& s : c.who)
            if (!scelta_usata(c, c.who, s))
                add(Check::PersonChoiceVoid, 1, s.src, {sp, text_param("giorno", person_weekday_name(s.day)), date_param("dal", s.from)});
    }
    // K-CTR-210: stessa persona? (senza i nomi: solo i codici).
    for (const PersonPair& pp : person_pairs(p.transported, p.person_decisions))
        add(Check::PersonMaybeSame, pp.variant, pp.b->src, {text_param("persona", pp.a->code), text_param("altra", pp.b->code)});
    // K-CTR-211: un'eccezione di consegna che finisce dentro il periodo (dopo torna la consegna di base). K-033: non quella accorciata a mano
    // (--fino-al, la revoca dell'autonomia): la fine e' voluta, non c'e' niente da rinnovare.
    for (const DeliveryException& e : p.deliveries)
        if (e.known && e.shortened.empty() && e.range.to >= periodo.from && e.range.to < periodo.to)
            add(Check::PersonDeliveryEnding, 0, e.src, {text_param("persona", e.person), date_param("fine", e.range.to)});
}

}  // namespace kzero
