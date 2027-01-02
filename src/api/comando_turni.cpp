// K-Zero API - i turni (K-047): i comandi che scrivono turni.json (nuovo-turno, cambia-turno, correggi-turno, fine-turno, togli-turno) e l'elenco (turni).
// Il QUANDO sta nei parametri, il COSA sull'ingresso (turni_righe.hpp). Di chi sono i giorni lo dice turni_storia.hpp: "cambia" li prende solo alla versione da cui parte, "togli"
// li ridanno a quella da cui era nata. Come i comandi delle linee: pacchetto chiuso, i due permessi, anteprima senza --scrivi, valori dopo la password, la voce nel registro.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#define KZERO_ISATTY 1
#endif

#include "accesso.hpp"
#include "annullate_testi.hpp"
#include "campi_ingresso.hpp"
#include "chiusura.hpp"
#include "controlli_catalogo.hpp"
#include "elenco.hpp"
#include "elenco_scrittura.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "orari.hpp"
#include "preavvisi_testi.hpp"
#include "problemi_mostrati.hpp"
#include "problemi_nuovi.hpp"
#include "segni_testi.hpp"
#include "rifiuti.hpp"
#include "ristampa.hpp"
#include "ritorni.hpp"
#include "righe_campi.hpp"
#include "salti_mezzo.hpp"
#include "schede_scrittura.hpp"
#include "turni.hpp"
#include "turni_righe.hpp"
#include "turni_scrittura.hpp"
#include "turni_storia.hpp"
#include "vista.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
using kzero::Code;
using kzero::Day;
using kzero::DaySet;
using kzero::Shift;
using kzero::ShiftVersion;

constexpr std::size_t kRigheTurni = 200;   // come le linee: un turno lungo non sta nelle 64 righe degli altri comandi

std::string data(Day d) { return kzero::text_from_day(d); }
std::string ora_testo(kzero::Minutes m) { return kzero::text_from_minutes(m); }
Day oggi(const Parametri& p) { return p.data_sblocco ? *p.data_sblocco : 0; }   // --data: scritta dall'utente (il programma non usa l'orologio)
std::string elenco_di(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : sep) + x;
    return t;
}
std::string giornate(std::size_t n) { return std::to_string(n) + (n == 1 ? " giornata" : " giornate"); }
double tondo(double v) { return std::round(v * 1000.0) / 1000.0; }
std::string km_testo(double v) {
    std::string t = std::to_string(tondo(v));
    while (t.back() == '0') t.pop_back();
    if (t.back() == '.') t.pop_back();
    std::replace(t.begin(), t.end(), '.', ',');
    return t;
}
std::string durata_testo(kzero::Minutes m) {
    const int h = m / 60, r = m % 60;
    const std::string min = std::to_string(r) + (r == 1 ? " minuto" : " minuti");
    if (!h) return min;
    return std::to_string(h) + (h == 1 ? " ora" : " ore") + (r ? " e " + min : "");
}
std::string periodo_testo(const kzero::ShiftPeriod& p) {
    std::string t = p.from && p.to ? (*p.from == *p.to ? "il " + data(*p.from) : "dal " + data(*p.from) + " al " + data(*p.to))
                    : p.from       ? "dal " + data(*p.from)
                    : p.to         ? "fino al " + data(*p.to)
                                   : std::string();
    if (p.days && !(p.from && p.to && *p.from == *p.to)) t += (t.empty() ? "" : ", ") + std::string("solo ") + turni::giorni_scritti(*p.days);
    return t;
}
std::string quando_testo(const std::vector<kzero::ShiftPeriod>& v) {
    if (v.empty()) return "sempre";
    std::vector<std::string> t;
    for (const kzero::ShiftPeriod& p : v) t.push_back(periodo_testo(p));
    return elenco_di(t, "; ");
}
Json quando_json(const std::vector<kzero::ShiftPeriod>& v) {
    Json a = Json::array();
    for (const kzero::ShiftPeriod& p : v)
        a.push_back({{"dal", p.from ? Json(data(*p.from)) : Json(nullptr)}, {"al", p.to ? Json(data(*p.to)) : Json(nullptr)},
                     {"giorni", p.days ? Json(turni::giorni_json(*p.days)) : Json(nullptr)}});
    return a;
}
const char* ruolo_codice(kzero::ShiftRole r) {
    return r == kzero::ShiftRole::Driver ? "autista" : r == kzero::ShiftRole::Escort ? "assistente" : "secondo_autista";
}
std::string mezzo_testo(const ShiftVersion& v) {
    switch (v.vehicle_mode) {
        case kzero::ShiftVehicleMode::Specific: return v.vehicle->code;
        case kzero::ShiftVehicleMode::Usual: return "quello abituale di chi lo fa";
        case kzero::ShiftVehicleMode::ToAssign: return "da assegnare";
        case kzero::ShiftVehicleMode::None: break;
    }
    return "nessuno";
}

[[noreturn]] void non_ammesso(std::string m) {
    if (!m.empty() && m.back() == '.') m.pop_back();   // il messaggio di un problema ha gia' il suo punto
    throw ErroreKZero(Errore::TurnoNonAmmesso, "Turno non scritto: " + m + ". Niente e' cambiato.");
}
[[noreturn]] void non_trovato(const std::string& m) { throw ErroreKZero(Errore::TurnoNonTrovato, m + " (kzero turni li elenca). Niente e' cambiato."); }

enum class Azione { Nuovo, Cambia, CorreggiVersione, CorreggiTurno, Fine, FineAnnullata, TogliTurno, TogliVersione };
const char* nome_azione(Azione a) {
    switch (a) {
        case Azione::Nuovo: return "turno nuovo";
        case Azione::Cambia: return "cambio";
        case Azione::CorreggiVersione: return "correzione della versione";
        case Azione::CorreggiTurno: return "correzione del turno";
        case Azione::Fine: return "fine";
        case Azione::FineAnnullata: return "fine annullata";
        case Azione::TogliTurno: return "turno tolto";
        case Azione::TogliVersione: return "versione tolta";
    }
    return "?";
}

// --- Le giornate -----------------------------------------------------------------------------------------------------------------------------------------------------

struct Giornate {
    std::set<Day> giorni;
    // In periodi: dello stesso periodo sono due giorni senza, in mezzo, un giorno di "tutti" (es. il fine settimana, se il turno quel giorno non c'e').
    std::vector<kzero::DateRange> periodi(const std::set<Day>& tutti) const {
        std::vector<kzero::DateRange> v;
        for (Day d : giorni) {
            const auto dopo = v.empty() ? tutti.end() : tutti.upper_bound(v.back().to);
            if (!v.empty() && (dopo == tutti.end() || *dopo >= d)) v.back().to = d;
            else v.push_back({d, d});
        }
        return v;
    }
};
Json giornate_json(const Giornate& g, const std::set<Day>& tutti) {
    Json v = Json::array();
    for (const kzero::DateRange& r : g.periodi(tutti)) v.push_back({{"dal", data(r.from)}, {"al", data(r.to)}});
    return {{"quante", g.giorni.size()}, {"periodi", v}};
}
std::string giornate_testo(const Giornate& g, const std::set<Day>& tutti) {
    const std::vector<kzero::DateRange> p = g.periodi(tutti);
    if (p.size() > 5) return giornate(g.giorni.size()) + " tra il " + data(p.front().from) + " e il " + data(p.back().to);
    std::vector<std::string> v;
    for (const kzero::DateRange& r : p) v.push_back(r.from == r.to ? "il " + data(r.from) : "dal " + data(r.from) + " al " + data(r.to));
    return giornate(g.giorni.size()) + ", " + elenco_di(v);
}

// Quello che si dice di una giornata del turno, prima e dopo.
struct Misura {
    bool c_e = false;
    kzero::Minutes inizio = 0, fine = 0;
    double pieni = 0, vuoti = 0;   // la somma di quelli noti
    int non_noti = 0;              // le corse, i pezzi e i viaggi a vuoto con i km non scritti: mai contati come 0
    std::string mezzo;
    auto chiave() const { return std::make_tuple(c_e, inizio, fine, tondo(pieni), tondo(vuoti), non_noti, mezzo); }
};
bool km_noti(const kzero::PlannedItem& i) {
    if (i.trip) return i.km_known && kzero::route_km(*i.trip).known;
    return !i.item->activity.to_place || !i.uses_vehicle || i.item->activity.empty_km.has_value();
}
Misura misura(const kzero::ShiftDay& sd) {
    Misura m;
    m.c_e = true;
    m.inizio = sd.start;
    m.fine = sd.end;
    m.mezzo = mezzo_testo(*sd.version);
    for (const kzero::PlannedItem& i : sd.items) {
        m.pieni += i.loaded_km;
        m.vuoti += i.empty_km;
        m.non_noti += km_noti(i) ? 0 : 1;
    }
    return m;
}
std::string misura_testo(const Misura& m) {
    if (!m.c_e) return "il turno non c'e'";
    std::string t = ora_testo(m.inizio) + "-" + ora_testo(m.fine) + " (" + durata_testo(m.fine - m.inizio) + "), km a pieno " + km_testo(m.pieni) + ", a vuoto " + km_testo(m.vuoti);
    if (m.non_noti) t += " (almeno: " + std::to_string(m.non_noti) + (m.non_noti == 1 ? " elemento ha" : " elementi hanno") + " i km non scritti)";
    return t + ", mezzo " + m.mezzo;
}
Json misura_json(const Misura& m) {
    if (!m.c_e) return nullptr;
    return {{"inizio", ora_testo(m.inizio)}, {"fine", ora_testo(m.fine)}, {"durata_minuti", m.fine - m.inizio}, {"km_pieni", tondo(m.pieni)}, {"km_vuoti", tondo(m.vuoti)},
            {"elementi_con_km_non_noti", m.non_noti}, {"mezzo", m.mezzo}};
}
// Quello che il turno fa quel giorno, per vedere se una giornata cambia: non il calendario ne' i giorni scritti, che dicono solo quando.
std::string cosa_fa(const kzero::ShiftDay& sd) {
    JsonDati j = turni::contenuto_json(*sd.version);
    j.erase("calendario");
    j["elementi"] = JsonDati::array();
    for (const kzero::PlannedItem& i : sd.items) {
        JsonDati e = turni::elemento_json(*i.item);
        for (const char* campo : {"calendario", "giorni", "serve_a", "vale_con", "non_vale_con"}) e.erase(campo);
        if (i.cancelled) e["annullata"] = annullate::stato(i.cancelled->state);
        j["elementi"].push_back(e);
    }
    return j.dump();
}

struct Gruppo {   // le giornate che cambiano allo stesso modo
    Misura prima, dopo;
    std::set<Day> giorni;
};
struct VersioneToccata {
    int numero = 0;
    const char* stato = "";
    std::optional<std::vector<kzero::ShiftPeriod>> prima, dopo;   // vuoto: non c'era, non c'e' piu'
    std::size_t giorni_prima = 0, giorni_dopo = 0;                // nel periodo del pacchetto
};
struct CorsaScoperta {
    Code corsa;
    std::set<Day> giorni;
};
struct Uscita {
    Azione azione = Azione::Nuovo;
    std::string titolo;
    Code turno;
    int versione = 0;
    std::vector<std::string> cosa;
    std::vector<VersioneToccata> versioni;
    Giornate cambiate, tolte, passate;
    std::set<Day> del_turno;   // i giorni in cui il turno c'era o c'e': servono a dividere le giornate in periodi
    std::vector<Gruppo> gruppi;
    std::vector<CorsaScoperta> scoperte;
    std::vector<std::string> informazioni, da_fare;
    std::vector<kzero::Problem> problemi;   // i problemi nuovi, errori e avvisi, com'escono dal nucleo
    ristampa::Esito ristampa;               // K-048: i fogli che non valgono piu' e chi fa quei turni
};
struct Calcolo {
    Lettura nuova;
    Uscita u;
    std::string nota;
};

bool errore_nei_dati(const kzero::Problem& p) {
    const DefinizioneControllo& d = definizione_controllo(p.check);
    return d.livello == Livello::Errore && !d.piano;
}
// Un errore dentro il turno: la scrittura e' sbagliata, nessun altro comando la rimette a posto.
bool dentro_il_turno(const kzero::Problem& p) {
    switch (p.check) {
        case kzero::Check::ShiftPartInvalid:
        case kzero::Check::ShiftItemsOrder:
        case kzero::Check::ShiftAtShelterNever:
        case kzero::Check::ShiftVersionsInvalid:
        case kzero::Check::ShiftConditionInvalid:
        case kzero::Check::UnknownReference: return true;
        case kzero::Check::ShiftVehicleInconsistent: return p.variant < 2;
        default: return false;
    }
}
std::string valore(const kzero::Problem& p, const char* nome) {
    for (const kzero::Param& x : p.params)
        if (x.name == nome) return x.text;
    return std::string();
}

// --- Chi usa il turno ------------------------------------------------------------------------------------------------------------------------------------------------

struct ChiLoUsa {
    std::vector<std::string> comuni;    // rotazioni, servizi fissi, assegnazioni del giorno
    std::vector<Code> persone;          // chi lo evita: un dato personale
};
ChiLoUsa chi_lo_usa(const kzero::Package& p, const Code& turno) {
    ChiLoUsa out;
    for (const kzero::Rotation& r : p.rotations)
        if (std::any_of(r.rows.begin(), r.rows.end(), [&](const kzero::RotationRow& riga) {
                return std::any_of(riga.steps.begin(), riga.steps.end(), [&](const kzero::RotationStep& s) {
                    return std::any_of(s.shifts.begin(), s.shifts.end(), [&](const kzero::Ref& t) { return t.code == turno; });
                });
            }))
            out.comuni.push_back("la rotazione " + r.code);
    for (const kzero::FixedAssignment& f : p.fixed)
        if (f.shift.code == turno) out.comuni.push_back("il servizio fisso " + f.code);
    std::vector<std::string> date;
    for (const kzero::DayAssignment& a : p.day_assignments)
        if (a.shift.code == turno) date.push_back(data(a.date));
    if (!date.empty()) out.comuni.push_back(std::string(date.size() == 1 ? "l'assegnazione" : "le assegnazioni") + " del singolo giorno (" + elenco_di(date) + ")");
    for (const kzero::Person& x : p.persons)
        if (std::any_of(x.preferences.begin(), x.preferences.end(), [&](const kzero::Preference& f) {
                return std::any_of(f.shifts.begin(), f.shifts.end(), [&](const kzero::Ref& t) { return t.code == turno; });
            }))
            out.persone.push_back(x.code);
    return out;
}

// --- Il comando ------------------------------------------------------------------------------------------------------------------------------------------------------

struct Comando {
    const Lettura& vecchia;
    const Parametri& par;
    const std::vector<std::string>& righe;
    const kzero::Index idx;
    kzero::Package p;       // il pacchetto con i turni cambiati (serve solo la parte dei turni)
    Uscita u;
    std::string nota;
    kzero::LineMark segno;
    turni::RigheDelTurno dette;
    ShiftVersion com_era;   // correggi: la versione prima

    Comando(const Lettura& v, const Parametri& q, const std::vector<std::string>& rr)
        : vecchia(v), par(q), righe(rr), idx(v.pacchetto), p(v.pacchetto), segno{{q.riferimento, oggi(q)}, q.utente} {}

    void leggi(turni::Righe quali) {
        try {
            dette = turni::leggi_righe(righe, quali);
        } catch (const turni::RigaSbagliata& e) {
            throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(e.riga) + ": " + e.what() + ". Niente e' cambiato.");
        }
    }
    void applica(ShiftVersion& v, const Shift& s) {
        try {
            turni::applica(v, dette, s, idx, u.cosa);
        } catch (const turni::RigaNonAmmessa& e) {
            non_ammesso(e.what());
        }
    }
    std::optional<kzero::Weekdays> giorni_del_parametro() const {
        if (par.giorni.empty()) return std::nullopt;
        try {
            return turni::giorni_da(par.giorni);
        } catch (const turni::RigaSbagliata& e) {
            throw ErroreKZero(Errore::ValoreScrittoMale, std::string("--giorni: ") + e.what() + ".");
        }
    }
    // Il periodo scritto con --dal, --al e --giorni.
    DaySet del_comando() const {
        if (par.dal && par.al && *par.al < *par.dal) throw ErroreKZero(Errore::ValoreScrittoMale, "--al (" + data(*par.al) + ") viene prima di --dal (" + data(*par.dal) + ").");
        const DaySet n = DaySet::of(par.dal, par.al, giorni_del_parametro());
        if (n.empty()) non_ammesso("tra --dal e --al non c'e' nessuno dei giorni di --giorni");
        return n;
    }
    std::string periodo_del_comando() const {
        kzero::ShiftPeriod x{par.dal, par.al, giorni_del_parametro(), {}};
        const std::string t = periodo_testo(x);
        return t.empty() ? "sempre" : t;
    }

    Shift& turno() {
        for (Shift& s : p.shifts)
            if (s.code == par.turno) return s;
        non_trovato("Il turno '" + par.turno + "' non c'e'");
    }
    static ShiftVersion& versione(Shift& s, int n) {
        for (ShiftVersion& v : s.versions)
            if (v.number == n) return v;
        versione_non_trovata(s, n);
    }
    [[noreturn]] static void versione_non_trovata(const Shift& s, int n) {
        std::vector<std::string> ci_sono;
        for (const ShiftVersion& v : s.versions) ci_sono.push_back(std::to_string(v.number));
        non_trovato("Il turno " + s.code + " non ha la versione " + std::to_string(n) + " (ha: " + elenco_di(ci_sono) + ")");
    }
    std::string chi(const ShiftVersion& v) const { return "la versione " + std::to_string(v.number) + " (" + quando_testo(v.when) + ")"; }
    std::string libero(const Code& voluto) const {
        const std::set<Code> usati = kzero::all_codes(vecchia.pacchetto, true);
        for (int k = 2;; ++k) {
            const std::string coda = "-" + std::to_string(k);
            const std::string c = voluto.substr(0, 64 - coda.size()) + coda;
            if (!usati.count(c)) return c;
        }
    }
    // Quello che un comando pronto ha gia' scritto, per i rifiuti che ne propongono un altro.
    std::string come_scritto(bool con_al = true) const {
        std::string t = "--turno " + par.turno;
        if (par.dal) t += " --dal " + data(*par.dal);
        if (par.al && con_al) t += " --al " + data(*par.al);
        if (!par.giorni.empty()) t += " --giorni \"" + turni::giorni_scritti(*giorni_del_parametro()) + "\"";
        return t;
    }

    void azienda_e_ruolo_no() {
        if (!dette.azienda_o_ruolo) return;
        const Code nuovo = libero(par.turno);
        const ChiLoUsa chi_lo = chi_lo_usa(vecchia.pacchetto, par.turno);
        non_ammesso("l'azienda e il ruolo di un turno non si cambiano. Si chiude il turno (kzero fine-turno --turno " + par.turno +
                    " --dal GIORNO) e se ne fa uno nuovo da quel giorno, con un codice nuovo (kzero nuovo-turno --turno " + nuovo + " --copia " + par.turno +
                    " --azienda ... --ruolo ... --dal GIORNO)" + (chi_lo.comuni.empty() ? "" : ". Poi si aggiorna chi lo usa: " + elenco_di(chi_lo.comuni)));
    }

    // --- nuovo-turno
    void nuovo() {
        leggi(turni::Righe::Nuovo);
        if (const std::set<Code> usati = kzero::all_codes(vecchia.pacchetto, true); usati.count(par.turno)) {
            const bool turno_di_prima = std::any_of(p.removed_shifts.begin(), p.removed_shifts.end(), [&](const kzero::RemovedShift& x) { return x.code == par.turno; }) ||
                                        std::count(p.seen_shifts.begin(), p.seen_shifts.end(), par.turno);
            non_ammesso("il codice " + par.turno + (turno_di_prima && !idx.shift(par.turno) ? " era di un turno che non c'e' piu', e non si riusa" : " c'e' gia'") + "; e' libero " +
                        libero(par.turno));
        }
        Shift s;
        s.code = par.turno;
        s.mark = segno;
        ShiftVersion v;
        if (!par.copia.empty()) {
            const Shift* da = idx.shift(par.copia);
            if (!da) non_trovato("Il turno '" + par.copia + "' da copiare non c'e'");
            s.company = da->company;
            s.role = da->role;
            s.name = da->name;
            if (!par.versione && da->versions.size() > 1) {
                std::vector<std::string> quali;
                for (const ShiftVersion& x : da->versions) quali.push_back("--versione " + std::to_string(x.number) + " (" + quando_testo(x.when) + ")");
                non_ammesso("il turno " + da->code + " ha piu' versioni: dire quale copiare: " + elenco_di(quali, "; "));
            }
            const ShiftVersion* quella = par.versione ? da->version(par.versione) : &da->versions.front();
            if (!quella) versione_non_trovata(*da, par.versione);
            v = *quella;
            v.born_from.reset();
            v.when.clear();
            v.edits.clear();
        } else if (par.versione) {
            throw ErroreKZero(Errore::ParametriIncompatibili, "--versione va con --copia.");
        }
        if (!par.azienda.empty()) {
            const auto& aziende = p.manifest.companies;
            if (std::none_of(aziende.begin(), aziende.end(), [&](const kzero::Company& c) { return c.code == par.azienda; })) non_ammesso("l'azienda " + par.azienda + " non c'e' (pacchetto.json)");
            s.company = {par.azienda, {}};
        }
        if (par.ruolo == "autista") s.role = kzero::ShiftRole::Driver;
        else if (par.ruolo == "assistente") s.role = kzero::ShiftRole::Escort;
        else if (par.ruolo == "secondo-autista") s.role = kzero::ShiftRole::SecondDriver;
        else if (!par.ruolo.empty()) throw ErroreKZero(Errore::ValoreScrittoMale, "--ruolo e' \"autista\", \"assistente\" o \"secondo-autista\".");
        if (par.copia.empty()) {
            std::vector<std::string> manca;
            if (par.azienda.empty()) manca.push_back("--azienda");
            if (par.ruolo.empty()) manca.push_back("--ruolo");
            if (!manca.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Per un turno nuovo serve " + elenco_di(manca, " e ") + " (oppure --copia).");
            if (!dette.calendario) manca.push_back("\"calendario: ...\"");
            if (!dette.mezzo && s.role == kzero::ShiftRole::Driver) manca.push_back("\"mezzo: ...\" (un codice, abituale, da assegnare o nessuno)");
            if (!dette.inizio) manca.push_back("\"inizio: LUOGO\"");
            if (!dette.fine) manca.push_back("\"fine: LUOGO\"");
            if (dette.elementi.empty()) manca.push_back("almeno una \"corsa: ...\" o una \"attivita: ...\"");
            if (!manca.empty()) non_ammesso("per un turno nuovo serve anche " + elenco_di(manca, "; "));
            v.vehicle_mode = kzero::ShiftVehicleMode::None;
        }
        applica(v, s);
        if (dette.nome) s.name = *dette.nome;
        v.number = 1;
        v.mark = segno;
        v.when = del_comando().periods();
        u.cosa.clear();   // e' tutto nuovo
        s.versions = {v};
        u.versione = 1;
        u.titolo = "Turno " + s.code + (s.name.empty() ? "" : " \"" + s.name + "\"") + ": nuovo, azienda " + s.company.code + ", " +
                   (s.role == kzero::ShiftRole::SecondDriver ? "secondo autista" : ruolo_codice(s.role)) + (par.copia.empty() ? "" : ", copia di " + par.copia) + ". Vale " + quando_testo(v.when) + ".";
        nota = "turno nuovo: " + s.code;
        p.shifts.push_back(std::move(s));
    }

    // Le versioni con almeno un giorno vero in quel periodo. nascosti: anche i giorni dopo la fine del turno, che tornerebbero se la si annulla.
    std::vector<int> con_giorni(const Shift& s, const DaySet& n, bool nascosti = false) const {
        std::vector<int> v;
        for (const ShiftVersion& x : s.versions) {
            const std::set<Day> g = nascosti ? anche_nascosti(x) : kzero::shift_version_days(s, x, idx);
            if (std::any_of(g.begin(), g.end(), [&](Day d) { return n.has(d); })) v.push_back(x.number);
        }
        return v;
    }
    bool senza_giorni(const Shift& s, const ShiftVersion& v) const { return kzero::shift_version_days(s, v, idx).empty(); }
    // I giorni di una versione come se il turno non finisse: quelli dopo la fine tornano annullandola.
    std::set<Day> anche_nascosti(const ShiftVersion& v) const { return kzero::shift_version_days(Shift(), v, idx); }

    // --- cambia-turno
    void cambia() {
        leggi(turni::Righe::Cambia);
        azienda_e_ruolo_no();
        Shift& s = turno();
        if (s.closed_on(*par.dal))
            non_ammesso("il turno " + s.code + " finisce il " + data(s.closing->from) + ", e dal " + data(*par.dal) + " non c'e' piu' (kzero fine-turno --togli annulla la fine)");
        const DaySet n = del_comando();
        if (s.closing && (n & DaySet::of(std::nullopt, s.closing->from - 1)).empty())   // comincia prima della fine, ma i giorni di --giorni sono tutti dopo
            non_ammesso("il turno " + s.code + " finisce il " + data(s.closing->from) + ", e in quel periodo (" + periodo_del_comando() +
                        ") non c'e' nessun giorno prima della fine: cominciare prima, o scegliere altri giorni (kzero fine-turno --togli annulla la fine)");
        const std::vector<int> quali = con_giorni(s, n);
        ShiftVersion nuova;
        int da = par.versione;
        if (da) versione(s, da);
        if (da && !std::count(quali.begin(), quali.end(), da)) {
            std::vector<std::string> v;
            for (int k : quali) v.push_back(std::to_string(k));
            non_ammesso("la versione " + std::to_string(da) + " in quel periodo (" + periodo_del_comando() + ") non ha nessun giorno" +
                        (v.empty() ? ": in quei giorni il turno non c'e'" : ". Ne ha la versione " + elenco_di(v)));
        }
        if (!da && quali.size() > 1) {
            std::vector<std::string> v;
            for (int k : quali) {
                const ShiftVersion& x = versione(s, k);
                const DaySet suoi = n & DaySet::of(x.when);
                const std::optional<Day> fine = suoi.last();
                const std::set<Day> g = kzero::shift_version_days(s, x, idx);
                if (std::all_of(g.begin(), g.end(), [&](Day d) { return n.has(d); })) {   // prenderebbe tutti i suoi giorni: e' una correzione
                    v.push_back("la " + std::to_string(k) + " (" + quando_testo(x.when) + ", tutta in quel periodo): kzero correggi-turno --turno " + s.code + " --versione " + std::to_string(k));
                    continue;
                }
                std::string c = "la " + std::to_string(k) + " (" + quando_testo(x.when) + "): kzero cambia-turno " + come_scritto(false);
                if (par.al || fine) c += " --al " + data(par.al && (!fine || *par.al < *fine) ? *par.al : *fine);
                v.push_back(c + " --versione " + std::to_string(k));
            }
            non_ammesso("in quel periodo (" + periodo_del_comando() + ") valgono piu' versioni del turno " + s.code +
                        ", e ogni comando cambia i giorni di una sola. Dire quale: " + elenco_di(v, "; "));
        }
        if (!da && quali.size() == 1) da = quali[0];
        nuova.number = kzero::next_shift_version(s, p.removed_shifts);
        if (da) {
            ShiftVersion& madre = versione(s, da);
            const DaySet suoi = DaySet::of(madre.when);
            const std::optional<Day> fine = suoi.last();
            if (par.al && fine && *par.al > *fine)
                non_ammesso("la versione " + std::to_string(da) + " vale fino al " + data(*fine) + ", e --al e' dopo (" + data(*par.al) + "). Fermarsi li' (--al " + data(*fine) +
                            "), oppure prima allungarla (kzero correggi-turno --turno " + s.code + " --versione " + std::to_string(da) + ", con la riga \"al: " + data(*par.al) + "\")");
            const int numero = nuova.number;
            nuova = madre;
            nuova.number = numero;
            nuova.born_from = da;
            nuova.when = (n & suoi).periods();
            const DaySet resta = suoi - n;
            const std::set<Day> suoi_giorni = kzero::shift_version_days(s, madre, idx);
            if (resta.empty() || std::all_of(suoi_giorni.begin(), suoi_giorni.end(), [&](Day d) { return n.has(d); }))
                non_ammesso("cosi' " + chi(madre) + " resterebbe senza nessun giorno: se era scritta male e' una correzione (kzero correggi-turno --turno " + s.code + " --versione " +
                            std::to_string(da) + ")");
            madre.when = resta.periods();
        } else {
            // In quel periodo il turno non c'e': si copia l'ultima versione di prima, senza legame (togliendola quei giorni tornano senza turno).
            const ShiftVersion* ultima = nullptr;
            Day quando = 0;
            for (const ShiftVersion& x : s.versions) {
                const std::set<Day> g = kzero::shift_version_days(s, x, idx);
                const auto prima = g.lower_bound(*par.dal);
                if (prima != g.begin() && (!ultima || *std::prev(prima) > quando)) {
                    ultima = &x;
                    quando = *std::prev(prima);
                }
            }
            if (!ultima)
                non_ammesso("prima del " + data(*par.dal) + " il turno " + s.code + " non c'e' mai: non c'e' una versione da cui partire. Per farlo cominciare prima si corregge la prima "
                            "versione (kzero correggi-turno --turno " + s.code + " --versione " + std::to_string(s.versions.front().number) + ", con la riga \"dal: ...\")");
            const int numero = nuova.number;
            nuova = *ultima;
            nuova.number = numero;
            nuova.born_from.reset();
            // I giorni dalla fine del turno in poi, se una versione li ha, restano suoi: annullando la fine non devono averne due. Quelli prima sono liberi, e uno c'e' (vedi sopra).
            DaySet liberi = n;
            std::vector<std::string> di_altre;
            if (s.closing)
                for (int k : con_giorni(s, n, true)) {
                    liberi = liberi - (DaySet::of(versione(s, k).when) & DaySet::of(s.closing->from, std::nullopt));
                    di_altre.push_back(std::to_string(k));
                }
            nuova.when = liberi.periods();
            u.informazioni.push_back("In quel periodo il turno non c'era: la versione " + std::to_string(numero) + " parte dal contenuto della versione " + std::to_string(ultima->number) +
                                     ", l'ultima di prima (" + data(quando) + "). Togliendola, quei giorni tornano senza turno.");
            if (!di_altre.empty())
                u.informazioni.push_back("Il turno finisce il " + data(s.closing->from) + ": i giorni da li' in poi sono ancora della versione " + elenco_di(di_altre) + ", per quando si annulla la fine.");
        }
        nuova.mark = segno;
        nuova.edits.clear();
        applica(nuova, s);
        if (u.cosa.empty()) non_ammesso("non cambierebbe niente: scrivere sull'ingresso quello che cambia (es. \"mezzo: ALFA-05\", \"orario: VUOTO 07:35 / 07:40-07:50\")");
        u.versione = nuova.number;
        u.titolo = "Turno " + s.code + ": versione " + std::to_string(nuova.number) + " nuova, vale " + quando_testo(nuova.when) + (da ? "; parte dalla versione " + std::to_string(da) : "") + ".";
        nota = "turno " + s.code + ": versione " + std::to_string(nuova.number) + " nuova";
        const Code calendario = nuova.calendar.code;
        s.versions.push_back(nuova);
        if (senza_giorni(s, s.versions.back()))
            non_ammesso("la versione nuova non avrebbe nessun giorno: vale " + quando_testo(nuova.when) + ", ma in quei giorni" +
                        (s.closing ? ", prima della fine del turno (" + data(s.closing->from) + ")," : std::string()) + " il calendario " + calendario +
                        " non c'e' mai. Scrivere anche \"calendario: ...\", o altri giorni");
        std::sort(s.versions.begin(), s.versions.end(), [](const ShiftVersion& a, const ShiftVersion& b) { return a.number < b.number; });
    }

    // --- correggi-turno --versione
    void correggi_versione() {
        leggi(turni::Righe::Versione);
        azienda_e_ruolo_no();
        Shift& s = turno();
        ShiftVersion& v = versione(s, par.versione);
        com_era = v;
        const std::set<Day> giorni_prima = kzero::shift_version_days(s, v, idx);
        applica(v, s);
        if (dette.dal || dette.al || dette.giorni) correggi_date(s, v);
        if (u.cosa.empty()) non_ammesso("non cambierebbe niente: scrivere sull'ingresso quello che era sbagliato");
        v.edits.push_back({segno, u.cosa});
        if (!giorni_prima.empty() && senza_giorni(s, v))
            non_ammesso("la versione " + std::to_string(v.number) + " resterebbe senza nessun giorno (" + quando_testo(v.when) + ", calendario " + v.calendar.code +
                        "). Per toglierla c'e' kzero togli-turno --versione " + std::to_string(v.number));
        u.versione = v.number;
        u.titolo = "Turno " + s.code + ": corretta la versione " + std::to_string(v.number) + ", vale " + quando_testo(v.when) + ".";
        nota = "turno " + s.code + ": corretta la versione " + std::to_string(v.number);
        gemelle(s, v);
    }
    void correggi_date(Shift& s, ShiftVersion& v) {
        const DaySet era = DaySet::of(v.when);
        std::vector<kzero::ShiftPeriod> q = v.when;
        if (q.empty()) q.push_back({});
        // Si guarda il primo periodo per "dal" e l'ultimo per "al"; quelli che restano fuori se ne vanno.
        if (dette.dal) {
            const std::optional<Day> dal = *dette.dal;
            if (dal) q.erase(q.begin(), std::find_if(q.begin(), q.end(), [&](const kzero::ShiftPeriod& x) { return !x.to || *x.to >= *dal; }));
            if (q.empty()) non_ammesso("\"dal: " + data(*dal) + "\" viene dopo la fine della versione " + std::to_string(v.number) + " (" + quando_testo(v.when) + ")");
            q.front().from = dal;
        }
        if (dette.al) {
            const std::optional<Day> al = *dette.al;
            if (al)
                while (!q.empty() && q.back().from && *q.back().from > *al) q.pop_back();
            if (q.empty()) non_ammesso("\"al: " + data(*al) + "\" viene prima dell'inizio della versione " + std::to_string(v.number) + " (" + quando_testo(v.when) + ")");
            q.back().to = al;
        }
        if (dette.giorni) {
            if (q.size() > 1)
                non_ammesso("la versione " + std::to_string(v.number) + " vale in piu' periodi (" + quando_testo(v.when) +
                            "): con \"giorni\" non si capirebbe quale cambiare. Si cambia la versione che ha gli altri giorni, o si usa kzero cambia-turno --giorni");
            q.front().days = *dette.giorni;
        }
        DaySet adesso = DaySet::none();
        for (const kzero::ShiftPeriod& x : q) adesso = adesso | DaySet::of(x.from, x.to, x.days);
        if (adesso.empty()) non_ammesso("con quelle date la versione " + std::to_string(v.number) + " non avrebbe nessun giorno");
        if (adesso == era) return;
        const DaySet in_piu = adesso - era, in_meno = era - adesso;
        const std::string se_stessa = std::to_string(v.number);
        ShiftVersion* madre = kzero::shift_version_parent(s, v);
        // I giorni in piu' si prendono solo dalla versione da cui era nata; se li ha un'altra, non si toccano.
        for (int k : con_giorni(s, in_piu, true)) {
            if (k == v.number || (madre && k == madre->number)) continue;
            const ShiftVersion& altra = versione(s, k);
            non_ammesso("quei giorni li ha gia' " + chi(altra) + ", e la versione " + se_stessa + (madre ? " puo' prenderli solo alla versione " + std::to_string(madre->number) + ", da cui e' nata"
                                                                                                         : " non e' nata da lei") +
                        ". Prima si correggono le date di quella (kzero correggi-turno --turno " + s.code + " --versione " + std::to_string(k) + ")");
        }
        if (madre) {
            std::set<Day> suoi = kzero::shift_version_days(s, *madre, idx);
            if (suoi.empty()) suoi = anche_nascosti(*madre);   // solo giorni dopo la fine del turno: anche quelli sono suoi
            const DaySet resta = (DaySet::of(madre->when) - in_piu) | in_meno;
            if (!suoi.empty() && std::none_of(suoi.begin(), suoi.end(), [&](Day d) { return resta.has(d); }))
                non_ammesso("cosi' " + chi(*madre) + " resterebbe senza nessun giorno: se non serve piu' si toglie (kzero togli-turno --turno " + s.code + " --versione " +
                            std::to_string(madre->number) + ")");
            if (!resta.empty()) madre->when = resta.periods();
        } else if (!in_meno.empty()) {
            u.informazioni.push_back("La versione " + se_stessa + " non e' nata da un'altra: i giorni che lascia restano senza turno.");
        }
        v.when = adesso.periods();
        for (const auto& [scritto, campo] : {std::make_pair(dette.dal.has_value(), "dal"), std::make_pair(dette.al.has_value(), "al"), std::make_pair(dette.giorni.has_value(), "giorni")})
            if (scritto) u.cosa.push_back(campo);
    }
    // D1: un pezzo corretto qui che un'altra versione ha ancora com'era. Si dice, con il comando pronto; non si corregge da solo.
    void gemelle(const Shift& s, const ShiftVersion& v) {
        std::vector<JsonDati> adesso;
        for (const kzero::ShiftItem& i : v.items) adesso.push_back(turni::elemento_json(i));
        for (const ShiftVersion& w : s.versions) {
            if (w.number == v.number) continue;
            std::vector<std::string> quali;
            for (const kzero::ShiftItem& i : com_era.items) {
                const JsonDati j = turni::elemento_json(i);
                if (std::find(adesso.begin(), adesso.end(), j) != adesso.end()) continue;
                if (std::any_of(w.items.begin(), w.items.end(), [&](const kzero::ShiftItem& o) { return turni::elemento_json(o) == j; })) quali.push_back(turni::in_parole(i, idx));
            }
            if (quali.empty()) continue;
            std::string r;
            for (const std::string& x : righe) r += (r.empty() ? "" : "\" e \"") + x;
            u.informazioni.push_back("La versione " + std::to_string(w.number) + " (" + quando_testo(w.when) + ") ha ancora com'era: " + elenco_di(quali) +
                                     ". Se e' sbagliata anche li': kzero correggi-turno --turno " + s.code + " --versione " + std::to_string(w.number) + ", con \"" + r + "\".");
        }
    }

    // Un giorno di due versioni (K-CTR-257): qui lo farebbe il comando, non una mano nel file, con un calendario che ha dei giorni in piu' o con dei giorni che tornano a una versione che
    // adesso ne ha di piu'. Si dice di chi sono quei giorni e come fare. Anche quelli dopo la fine del turno: se no annullarla non si potrebbe piu'.
    using Doppi = std::map<std::pair<int, int>, std::set<Day>>;   // per ogni coppia di versioni, i giorni che hanno tutte e due
    Doppi doppi(const Shift& s) const {
        Doppi out;
        std::vector<std::set<Day>> g;
        for (const ShiftVersion& v : s.versions) g.push_back(anche_nascosti(v));
        for (std::size_t a = 0; a < g.size(); ++a)
            for (std::size_t b = a + 1; b < g.size(); ++b) {
                std::set<Day> x;
                std::set_intersection(g[a].begin(), g[a].end(), g[b].begin(), g[b].end(), std::inserter(x, x.end()));
                if (!x.empty()) out[{s.versions[a].number, s.versions[b].number}] = std::move(x);
            }
        return out;
    }
    void un_giorno_di_due_versioni(bool fine_annullata) {
        const Shift* prima = idx.shift(par.turno);
        const auto quello = std::find_if(p.shifts.begin(), p.shifts.end(), [&](const Shift& s) { return s.code == par.turno; });
        if (!prima || quello == p.shifts.end()) return;
        const Shift& dopo = *quello;
        const Doppi gia_c_erano = fine_annullata ? Doppi() : doppi(*prima);   // nascosti dalla fine: li dice il comando che la annulla
        const auto nuovi = [&](const Shift& s) {
            Doppi out = doppi(s);
            for (auto i = out.begin(); i != out.end();) {
                if (const auto era = gia_c_erano.find(i->first); era != gia_c_erano.end())
                    for (Day d : era->second) i->second.erase(d);
                i = i->second.empty() ? out.erase(i) : std::next(i);
            }
            return out;
        };
        // Prima chi quei giorni li ha gia', poi chi li avrebbe anche.
        std::map<int, std::set<Day>> prima_di;
        for (const ShiftVersion& v : prima->versions) prima_di[v.number] = anche_nascosti(v);
        const auto era_sua = [&](int n, Day d) { return prima_di[n].count(d) > 0; };
        Doppi di_chi;
        for (const auto& [due, g] : nuovi(dopo))
            for (Day d : g) di_chi[era_sua(due.second, d) && !era_sua(due.first, d) ? std::make_pair(due.second, due.first) : due].insert(d);
        if (di_chi.empty()) return;
        const auto nome = [&](int n) { return "la versione " + std::to_string(n) + " (" + quando_testo(dopo.version(n)->when) + ", calendario " + dopo.version(n)->calendar.code + ")"; };
        const auto quali = [&](const std::set<Day>& g, int di) {
            kzero::Weekdays w;
            for (Day d : g) w.add(kzero::weekday_of(d));
            const bool pochi = g.size() > 1 && turni::giorni_json(w).size() < 4;
            return giornate_testo({g}, anche_nascosti(*dopo.version(di))) + (pochi ? ", solo " + turni::giorni_scritti(w) : "") + (dopo.closed_on(*g.begin()) ? ", dopo la fine del turno" : "");
        };
        std::vector<std::string> fatti, strade;
        if (fine_annullata) {
            for (const auto& [due, g] : di_chi) fatti.push_back(nome(due.first) + " e " + nome(due.second) + " hanno tutte e due " + quali(g, due.first));
            strade.push_back("prima si accorcia una delle due (es. kzero correggi-turno --turno " + par.turno + " --versione " + std::to_string(di_chi.begin()->first.second) + ", con la riga \"al: " +
                             data(prima->closing->from - 1) + "\")");
        }
        // Si propone solo una strada che va in fondo: provata qui, non lascia giorni di due versioni.
        const auto va_bene = [&](const Shift& s) {
            return nuovi(s).empty() && std::none_of(s.versions.begin(), s.versions.end(), [&](const ShiftVersion& v) { return v.number == u.versione && senza_giorni(s, v); });
        };
        for (auto i = di_chi.begin(); i != di_chi.end() && !fine_annullata; ++i) {
            const auto [gia, anche] = i->first;
            const std::set<Day>& g = i->second;
            const bool uno = g.size() == 1;
            fatti.push_back(quali(g, gia) + (uno ? ": e' gia' un giorno del" : ": sono gia' giorni del") + nome(gia) + ", e " + (uno ? "l'" : "li ") + "avrebbe anche " + nome(anche));
            if (anche == u.versione)
                if (const std::optional<kzero::Weekdays> w = altri_giorni(dopo, di_chi, va_bene))
                    strade.push_back(std::string("scrivere anche ") + (prima->version(anche) ? "la riga \"giorni: " : "--giorni \"") + turni::giorni_scritti(*w) + "\", cosi' " +
                                     (uno ? "quel giorno resta" : "quei giorni restano") + " alla versione " + std::to_string(gia));
            Shift senza = dopo;
            kzero::remove_shift_version(senza, gia);
            if (gia != u.versione && va_bene(senza))
                strade.push_back("se la versione " + std::to_string(gia) + " non serve piu', prima toglierla (kzero togli-turno --turno " + par.turno + " --versione " + std::to_string(gia) + ")");
            strade.push_back(anche == u.versione ? "un calendario che quei giorni non ha"
                                                 : "prima correggere il calendario della versione " + std::to_string(anche) + " (kzero correggi-turno --turno " + par.turno + " --versione " +
                                                       std::to_string(anche) + ")");
        }
        std::vector<std::string> una_volta;
        for (const std::string& x : strade)
            if (std::find(una_volta.begin(), una_volta.end(), x) == una_volta.end()) una_volta.push_back(x);
        non_ammesso("un giorno e' di una versione sola (K-CTR-257). " + elenco_di(fatti, "; ") + ". Come fare: " + elenco_di(una_volta, "; oppure "));
    }
    // I giorni della settimana che la versione che si scrive puo' tenere senza prenderne a un'altra. Niente: vale in piu' periodi (la riga "giorni" non si puo' scrivere), o non basta.
    std::optional<kzero::Weekdays> altri_giorni(Shift s, const Doppi& di_chi, const std::function<bool(const Shift&)>& va_bene) const {
        ShiftVersion& v = versione(s, u.versione);
        if (v.when.size() > 1) return std::nullopt;
        kzero::Weekdays presi, restano;
        for (const auto& [due, g] : di_chi)
            if (due.second == v.number)
                for (Day d : g) presi.add(kzero::weekday_of(d));
        for (int k = 0; k < 7; ++k)
            if (const auto w = static_cast<kzero::Weekday>(k); !presi.has(w) && (v.when.empty() || !v.when.front().days || v.when.front().days->has(w))) restano.add(w);
        const DaySet suoi = DaySet::of(v.when), nuovi = restano.empty() ? DaySet::none() : suoi & DaySet::of(std::nullopt, std::nullopt, restano);
        if (nuovi.empty()) return std::nullopt;
        if (ShiftVersion* madre = kzero::shift_version_parent(s, v)) madre->when = (DaySet::of(madre->when) | (suoi - nuovi)).periods();
        v.when = nuovi.periods();
        return va_bene(s) ? std::optional<kzero::Weekdays>(restano) : std::nullopt;
    }

    // --- correggi-turno
    void correggi_turno() {
        leggi(turni::Righe::Turno);
        azienda_e_ruolo_no();
        Shift& s = turno();
        if (!dette.nome || *dette.nome == s.name) non_ammesso("non cambierebbe niente: senza --versione si corregge il nome (\"nome: ...\" o \"nome: nessuno\")");
        s.name = *dette.nome;
        u.cosa = {"nome"};
        s.edits.push_back({segno, u.cosa});
        u.titolo = "Turno " + s.code + ": " + (s.name.empty() ? "adesso non ha un nome." : "adesso si chiama \"" + s.name + "\".");
        nota = "turno " + s.code + ": corretto il nome";
    }

    // --- fine-turno
    void fine() {
        if (!par.dal) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: il primo giorno senza il turno (oppure --togli, per annullare la fine).");
        Shift& s = turno();
        if (s.closing) non_ammesso("il turno " + s.code + " finisce gia' il " + data(s.closing->from) + ": prima si annulla (kzero fine-turno --turno " + s.code + " --togli)");
        std::set<Day> suoi;
        for (const ShiftVersion& v : s.versions) {
            const std::set<Day> g = kzero::shift_version_days(s, v, idx);
            suoi.insert(g.begin(), g.end());
        }
        const auto primo_senza = suoi.lower_bound(*par.dal);
        if (primo_senza == suoi.begin())
            non_ammesso(suoi.empty() ? "il turno " + s.code + " non ha nessun giorno"
                                     : "il turno " + s.code + " comincia il " + data(*suoi.begin()) + ": resterebbe senza nessun giorno. Per toglierlo c'e' kzero togli-turno");
        s.closing = kzero::ShiftClosing{*par.dal, segno};
        u.titolo = "Turno " + s.code + ": dal " + data(*par.dal) + " non c'e' piu'. L'ultimo giorno con il turno e' il " + data(*std::prev(primo_senza)) + ".";
        if (primo_senza == suoi.end()) u.informazioni.push_back("Da quel giorno il turno non aveva gia' nessuna giornata nei suoi calendari.");
        if (const ChiLoUsa chi_lo = chi_lo_usa(vecchia.pacchetto, s.code); !chi_lo.comuni.empty())
            u.informazioni.push_back("Lo nominano ancora: " + elenco_di(chi_lo.comuni) + ". Restano com'erano: dal " + data(*par.dal) + " non danno piu' niente.");
        nota = "turno " + s.code + ": finisce il " + data(*par.dal);
    }
    void fine_annullata() {
        Shift& s = turno();
        if (!s.closing) non_ammesso("il turno " + s.code + " non ha una fine da annullare");
        u.titolo = "Turno " + s.code + ": la fine del " + data(s.closing->from) + " e' annullata, e il turno torna com'era.";
        s.closing.reset();
        nota = "turno " + s.code + ": fine annullata";
    }

    // --- togli-turno
    void togli_turno() {
        const Shift s = turno();
        const ChiLoUsa chi_lo = chi_lo_usa(vecchia.pacchetto, s.code);
        if (!chi_lo.comuni.empty() || !chi_lo.persone.empty()) {
            std::vector<std::string> v = chi_lo.comuni;
            if (!chi_lo.persone.empty()) {
                const std::string quante = chi_lo.persone.size() == 1 ? "la preferenza di una persona" : "le preferenze di " + std::to_string(chi_lo.persone.size()) + " persone";
                v.push_back(quante + " che lo evita" + (chi_lo.persone.size() == 1 ? "" : "no") +
                            (si_vede(accesso::classi_chieste(par), Protetto::Personale) ? " (evita_turni: " + elenco_di(chi_lo.persone) + ")" : non_mostrato(Protetto::Personale, "chi e'")));
            }
            non_ammesso("il turno " + s.code + " lo usa " + elenco_di(v, "; ") + ": prima toglierlo da li'. Se il turno finisce, invece, non si toglie: kzero fine-turno --turno " + s.code +
                        " --dal GIORNO, e i giorni gia' fatti restano");
        }
        p.shifts.erase(std::find_if(p.shifts.begin(), p.shifts.end(), [&](const Shift& x) { return x.code == s.code; }));
        p.removed_shifts.push_back({s.code, {}, segno});
        u.titolo = "Turno " + s.code + ": tolto, con " + (s.versions.size() == 1 ? "la sua versione" : "le sue " + std::to_string(s.versions.size()) + " versioni") + ". Il codice non si riusa.";
        nota = "turno tolto: " + s.code;
    }
    void togli_versione() {
        Shift& s = turno();
        const ShiftVersion v = versione(s, par.versione);
        if (s.versions.size() == 1)
            non_ammesso("la versione " + std::to_string(v.number) + " e' l'unica del turno " + s.code + ": per togliere il turno, kzero togli-turno senza --versione");
        const ShiftVersion* madre = kzero::shift_version_parent(s, v);
        const std::string a_chi = madre ? "I suoi giorni tornano alla versione " + std::to_string(madre->number) + "." : std::string("I suoi giorni restano senza turno: non e' nata da un'altra versione.");
        kzero::remove_shift_version(s, v.number);
        p.removed_shifts.push_back({s.code, {v.number}, segno});
        u.versione = v.number;
        u.titolo = "Turno " + s.code + ": tolta la versione " + std::to_string(v.number) + " (" + quando_testo(v.when) + "). " + a_chi + " Il numero non si riusa.";
        nota = "turno " + s.code + ": tolta la versione " + std::to_string(v.number);
    }
};

// Le giornate che cambiano, contate sui giorni veri del periodo del pacchetto, quello che cambia in ognuna, e le corse che restano senza turno.
void giorno_per_giorno(const Lettura& prima, const Lettura& dopo, const Code& turno, Day data_del_comando, Uscita& u) {
    const kzero::Planner a(prima.pacchetto), b(dopo.pacchetto);
    const Shift *sa = a.index().shift(turno), *sb = b.index().shift(turno);
    const kzero::DateRange periodo = prima.pacchetto.manifest.period;
    std::map<std::string, Gruppo> gruppi;
    std::map<Code, std::set<Day>> scoperte;
    std::map<Code, std::vector<const Shift*>> chi_la_fa;   // i turni da autista che hanno la corsa, in una versione qualunque
    const auto la_fa_qualcuno = [&](const Code& corsa, Day d) {
        const auto [it, nuova] = chi_la_fa.emplace(corsa, std::vector<const Shift*>());
        if (nuova)
            for (const Shift& s : dopo.pacchetto.shifts)
                if (s.role == kzero::ShiftRole::Driver && kzero::shift_uses_trip(s, corsa)) it->second.push_back(&s);
        return std::any_of(it->second.begin(), it->second.end(), [&](const Shift* s) {
            const ShiftVersion* v = b.version_on(*s, d);
            return v && std::any_of(v->items.begin(), v->items.end(), [&](const kzero::ShiftItem& i) { return i.is_trip && i.trip.trip.code == corsa && b.item_on(i, d); });
        });
    };
    for (Day d = periodo.from; d <= periodo.to; ++d) {
        kzero::ShiftDay x, y;
        const bool c_era = sa && a.what_it_does(*sa, d, x), c_e = sb && b.what_it_does(*sb, d, y);
        if (c_era || c_e) u.del_turno.insert(d);
        if (c_era == c_e && (!c_era || cosa_fa(x) == cosa_fa(y))) continue;
        u.cambiate.giorni.insert(d);
        if (d < data_del_comando) u.passate.giorni.insert(d);
        if (c_era && !c_e) u.tolte.giorni.insert(d);
        const Misura m = c_era ? misura(x) : Misura(), n = c_e ? misura(y) : Misura();
        Gruppo& g = gruppi[misura_testo(m) + "|" + misura_testo(n)];
        g.prima = m;
        g.dopo = n;
        g.giorni.insert(d);
        if (c_era && sa->role == kzero::ShiftRole::Driver)
            for (const kzero::PlannedItem& i : x.items)
                if (i.trip && !scoperte[i.trip->code].count(d) && !la_fa_qualcuno(i.trip->code, d)) scoperte[i.trip->code].insert(d);
    }
    for (auto& [k, g] : gruppi) u.gruppi.push_back(std::move(g));
    std::stable_sort(u.gruppi.begin(), u.gruppi.end(), [](const Gruppo& x, const Gruppo& y) { return *x.giorni.begin() < *y.giorni.begin(); });
    for (auto& [c, g] : scoperte)
        if (!g.empty()) u.scoperte.push_back({c, std::move(g)});
}

void versioni_toccate(const Lettura& prima, const Lettura& dopo, const Code& turno, Uscita& u) {
    const kzero::Index a(prima.pacchetto), b(dopo.pacchetto);
    const Shift *sa = a.shift(turno), *sb = b.shift(turno);
    const kzero::DateRange periodo = prima.pacchetto.manifest.period;
    const auto quanti = [&](const Shift& s, const ShiftVersion& v, const kzero::Index& i) {
        std::size_t n = 0;
        for (Day d : kzero::shift_version_days(s, v, i)) n += d >= periodo.from && d <= periodo.to ? 1 : 0;
        return n;
    };
    std::set<int> numeri;
    for (const Shift* s : {sa, sb})
        if (s)
            for (const ShiftVersion& v : s->versions) numeri.insert(v.number);
    for (int n : numeri) {
        const ShiftVersion *va = sa ? sa->version(n) : nullptr, *vb = sb ? sb->version(n) : nullptr;
        VersioneToccata x;
        x.numero = n;
        if (va) {
            x.prima = va->when;
            x.giorni_prima = quanti(*sa, *va, a);
        }
        if (vb) {
            x.dopo = vb->when;
            x.giorni_dopo = quanti(*sb, *vb, b);
        }
        if (va && vb) {
            const bool contenuto = turni::contenuto_json(*va) != turni::contenuto_json(*vb);
            const bool giorni = quando_testo(va->when) != quando_testo(vb->when) || x.giorni_prima != x.giorni_dopo;
            if (!contenuto && !giorni) continue;
            x.stato = contenuto || u.versione == n ? "corretta" : x.giorni_dopo < x.giorni_prima ? "con meno giorni" : "con piu' giorni";
        } else {
            x.stato = vb ? "nuova" : "tolta";
        }
        u.versioni.push_back(std::move(x));
    }
}

// Come si chiude un errore tra turni, e quale altro turno c'entra (P5).
struct Strada {
    Code altro;
    std::string cosa;
    bool si_scrive = true;   // falso: l'altro turno non si tocca (il mezzo glielo da' un'assegnazione del singolo giorno, o lo dice gia' un altro errore)
    std::map<std::pair<Code, Code>, std::set<Day>> assegnazioni;   // turno e mezzo: i giorni in cui glielo da' un'assegnazione, e si cambia quella
};
// Le strade di uno o piu' errori, ognuna una volta sola; le assegnazioni di uno stesso turno insieme, con tutte le date.
std::string come_si_chiude(const std::vector<Strada>& strade, const Code& turno) {
    std::map<std::pair<Code, Code>, std::set<Day>> tutte;
    std::vector<std::string> v;
    for (const Strada& s : strade)
        for (const auto& [chi, g] : s.assegnazioni) tutte[chi].insert(g.begin(), g.end());
    for (const auto& [chi, g] : tutte) {
        std::vector<std::string> date;
        for (Day d : g) date.push_back(data(d));
        v.push_back((chi.first == turno ? std::string("questo turno") : "il turno " + chi.first) + " ha " + chi.second + " per " + (date.size() == 1 ? "un'assegnazione" : "delle assegnazioni") +
                    " del singolo giorno (" + elenco_di(date) + "): si cambia li' (assegnazioni.json)");
    }
    for (const Strada& s : strade)
        if (!s.cosa.empty() && std::find(v.begin(), v.end(), s.cosa) == v.end()) v.push_back(s.cosa);
    return elenco_di(v, "; ");
}
const std::vector<Day>* giorni_del(const kzero::Problem& p) {
    for (const kzero::Param& x : p.params)
        if (x.kind == kzero::Param::Kind::Days) return &x.days;
    return nullptr;
}
// Il mezzo in due turni insieme (K-CTR-064): come si chiude dipende da dove ognuno dei due lo prende quel giorno. insieme: gli altri errori della stessa uscita.
void strada_del_mezzo(const kzero::Problem& p, const kzero::Planner& piano, const Code& turno, const std::vector<kzero::Problem>& insieme, Strada& s) {
    const Code uno = valore(p, "turno"), due = valore(p, "altro"), mezzo = valore(p, "mezzo");
    std::set<Day> giorni;
    if (const std::vector<Day>* g = giorni_del(p)) giorni.insert(g->begin(), g->end());
    // Nei giorni in cui i due turni hanno anche la stessa corsa il mezzo e' in due posti per quello: vale la strada di K-CTR-062, e questa non c'entra.
    for (const kzero::Problem& x : insieme)
        if (x.check == kzero::Check::TripInTwoShifts && p.variant == 0 && std::set<Code>{valore(x, "turno"), valore(x, "altro")} == std::set<Code>{uno, due})
            for (Day d : *giorni_del(x)) giorni.erase(d);
    bool nel_turno = false, abituale = false;
    for (Day d : giorni) {
        bool una = false;
        const Day prima = d - (p.variant ? 1 : 0);   // variante 1: "altro" e' del giorno prima
        for (const kzero::DayAssignment& a : piano.package().day_assignments)
            for (const auto& [t, g] : {std::make_pair(uno, d), std::make_pair(due, prima)})
                if (a.date == g && a.shift.code == t && a.vehicle && a.vehicle->code == mezzo) {
                    s.assegnazioni[{t, mezzo}].insert(g);
                    una = true;
                }
        if (una) continue;
        nel_turno = true;
        const kzero::Shift* x = piano.index().shift(s.altro);
        const ShiftVersion* v = x ? piano.version_on(*x, s.altro == uno ? d : prima) : nullptr;
        abituale = abituale || (v && v->vehicle_mode == kzero::ShiftVehicleMode::Usual);
    }
    const Code primo = s.altro == uno ? due : uno;
    const std::string questo = primo == turno ? "questo" : "il turno " + primo;   // un errore tra altri due turni, che prima era coperto da questo
    if (nel_turno)
        s.cosa = (abituale ? "il turno " + s.altro + " ha " + mezzo + " perche' e' il mezzo abituale di chi lo fa; " : std::string()) + "se i due mezzi si scambiano: prima il turno " + s.altro +
                 " con \"mezzo: da assegnare\", poi " + questo + " con il mezzo nuovo, poi il turno " + s.altro + " con il suo; se no, un altro mezzo o un altro orario";
    s.si_scrive = nel_turno;
}
Strada strada_di(const kzero::Problem& p, const kzero::Planner& piano, const Code& turno, const std::vector<kzero::Problem>& insieme) {
    const kzero::Package& pk = piano.package();
    Strada s;
    const Code a = valore(p, "turno"), b = valore(p, "altro");
    s.altro = a == turno ? b : a;
    switch (p.check) {
        case kzero::Check::TripInTwoShifts: {
            const Code corsa = valore(p, "corsa");
            bool a_pezzi = false;
            for (const Shift& x : pk.shifts)
                if (x.code == turno || x.code == s.altro)
                    for (const ShiftVersion& v : x.versions)
                        for (const kzero::ShiftItem& i : v.items) a_pezzi = a_pezzi || (i.is_trip && i.trip.trip.code == corsa && (i.trip.from || i.trip.to));
            s.cosa = a_pezzi ? "il punto di cambio della corsa " + corsa + " si sposta in tutti e due i turni, e non c'e' un ordine senza errori: con --accetta-errori si scrive questo, e poi il turno " + s.altro
                             : "prima togliere la corsa " + corsa + " dal turno " + s.altro + " (kzero cambia-turno --turno " + s.altro + ", con \"togli: " + corsa + "\"), poi metterla in questo";
            break;
        }
        case kzero::Check::TripPartsGap: {
            const Code corsa = valore(p, "corsa");
            Day quando = 0;   // chi ha gli altri pezzi, il primo giorno del problema
            if (const std::vector<Day>* g = giorni_del(p); g && !g->empty()) quando = g->front();
            for (const Shift& x : pk.shifts)
                if (const ShiftVersion* v = x.code == turno ? nullptr : piano.version_on(x, quando); v && kzero::version_uses_trip(*v, corsa)) s.altro = x.code;
            s.cosa = "il pezzo che manca della corsa " + corsa + " va messo nel turno " + (s.altro.empty() ? "di chi la fa" : s.altro) + ": non c'e' un ordine senza errori, quindi con --accetta-errori si scrive "
                     "questo, e poi l'altro";
            break;
        }
        case kzero::Check::VehicleOverlap:
            if (!s.altro.empty()) strada_del_mezzo(p, piano, turno, insieme, s);
            break;
        case kzero::Check::PersonOverlap:
            s.cosa = s.altro.empty() ? std::string() : "prima cambiare il turno " + s.altro + ", o chi lo fa";
            break;
        default: s.altro.clear(); break;
    }
    return s;
}

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe) {
    if (!vecchia.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla).");
    const Visibilita vista = accesso::classi_chieste(par);
    Comando c(vecchia, par, righe);
    // Una storia cambiata a mano che non torna: prima si rimette a posto, se no il comando ragionerebbe su giorni sbagliati.
    {
        std::vector<kzero::Problem> v;
        kzero::check_shift_versions(vecchia.pacchetto, c.idx, v);
        for (const kzero::Problem& x : v)
            if (valore(x, "turno") == par.turno) non_ammesso("il turno ha gia' un errore nella sua storia (" + problemi_di_un_rifiuto({x}, vecchia, vista) + ")");
    }
    c.u.azione = azione;
    c.u.turno = par.turno;
    switch (azione) {
        case Azione::Nuovo: c.nuovo(); break;
        case Azione::Cambia: c.cambia(); break;
        case Azione::CorreggiVersione: c.correggi_versione(); break;
        case Azione::CorreggiTurno: c.correggi_turno(); break;
        case Azione::Fine: c.fine(); break;
        case Azione::FineAnnullata: c.fine_annullata(); break;
        case Azione::TogliTurno: c.togli_turno(); break;
        case Azione::TogliVersione: c.togli_versione(); break;
    }
    c.un_giorno_di_due_versioni(azione == Azione::FineAnnullata);
    // I codici di tutti i turni che ci sono, prima e dopo: anche quelli che un giorno qualcuno togliera' a mano dal file.
    std::set<Code> visti(c.p.seen_shifts.begin(), c.p.seen_shifts.end());
    for (const kzero::Package* q : std::initializer_list<const kzero::Package*>{&vecchia.pacchetto, &c.p})
        for (const Shift& s : q->shifts)
            if (visti.insert(s.code).second) c.p.seen_shifts.push_back(s.code);
    Calcolo out;
    out.nuova = schede::con_documenti(vecchia, {{turni::kFile, turni::documento(c.p)}});
    Uscita& u = c.u;
    const kzero::Package& pk = out.nuova.pacchetto;
    giorno_per_giorno(vecchia, out.nuova, par.turno, oggi(par), u);
    versioni_toccate(vecchia, out.nuova, par.turno, u);
    u.problemi = problemi_nuovi(vecchia, out.nuova, true);
    u.ristampa = ristampa::cosa_cambia(vecchia, out.nuova, oggi(par));

    // Gli errori: dentro il turno, un'assegnazione in un giorno senza turno (sempre rifiutati), gli altri errori nei dati (solo con --accetta-errori).
    std::vector<kzero::Problem> dentro, altri;
    std::vector<std::string> assegnazioni;
    for (const kzero::Problem& x : u.problemi) {
        if (!errore_nei_dati(x)) continue;
        if (x.check == kzero::Check::AssignmentOnDayWithoutShift) {
            for (const kzero::Param& q : x.params)
                if (q.kind == kzero::Param::Kind::Date) assegnazioni.push_back(data(static_cast<Day>(q.number)));
        } else {
            (dentro_il_turno(x) ? dentro : altri).push_back(x);
        }
    }
    if (!dentro.empty()) non_ammesso(problemi_di_un_rifiuto(dentro, out.nuova, vista));
    if (!assegnazioni.empty())
        non_ammesso("il turno " + par.turno + " non ci sarebbe piu' in " + (assegnazioni.size() == 1 ? "un giorno che ha" : "dei giorni che hanno") +
                    " un'assegnazione del singolo giorno (K-CTR-058): " + elenco_di(assegnazioni) + ". Prima si toglie l'assegnazione (assegnazioni.json)");
    if (!altri.empty() && !par.accetta_errori) {
        std::vector<Strada> strade;
        const kzero::Planner piano(pk);
        for (const kzero::Problem& x : altri) strade.push_back(strada_di(x, piano, par.turno, altri));
        const std::string come = come_si_chiude(strade, par.turno);
        throw ErroreKZero(Errore::ErroriNuoviNelPacchetto,
                          "Turno non scritto: il pacchetto avrebbe " + std::string(altri.size() == 1 ? "un errore nuovo" : "degli errori nuovi") + ", e kzero giornata si fermerebbe. " +
                              problemi_di_un_rifiuto(altri, out.nuova, vista) + (come.empty() ? "" : " Come fare: " + come + ".") +
                              " Con --accetta-errori si scrive lo stesso, e kzero giornata resta ferma finche' l'errore non e' chiuso. Niente e' cambiato.");
    }
    if (par.accetta_errori && altri.empty()) u.informazioni.push_back("--accetta-errori non serviva: nessun errore nuovo nei dati.");

    // Una versione che ha i suoi giorni, ma in nessuno una corsa o un'attivita': il turno non c'e', e le giornate che cambiano sono "nessuna".
    if (u.versione && azione != Azione::TogliVersione) {
        const kzero::Planner piano(pk);
        const Shift& s = *piano.index().shift(par.turno);
        const ShiftVersion& v = *s.version(u.versione);
        std::set<Day> suoi;
        for (Day d : kzero::shift_version_days(s, v, piano.index()))
            if (piano.days().in_period(d)) suoi.insert(d);
        if (!suoi.empty() && std::none_of(suoi.begin(), suoi.end(), [&](Day d) { return piano.shift_on(s, d); }))
            u.informazioni.push_back("Attenzione: la versione " + std::to_string(v.number) + " vale in " + giornate(suoi.size()) + ", ma in quei giorni non gira nessuna delle sue corse e non c'e' nessuna "
                                     "attivita': il turno non c'e'. Controllare il calendario (" + v.calendar.code + ").");
    }

    // K-048: una corsa da riorganizzare che adesso si puo' rimettere. Non torna da sola: si dice, con il comando.
    {
        std::map<std::pair<Code, Day>, std::set<Day>> si_puo;
        for (const ritorni::Giro& g : ritorni::liberate(vecchia, out.nuova))
            for (const kzero::LineInterruption& i : pk.line_register.trip(g.corsa)->interruptions)
                if (i.covers(g.giorno)) si_puo[{g.corsa, i.from}].insert(g.giorno);
        for (const auto& [quale, g] : si_puo)
            u.informazioni.push_back("La corsa " + quale.first + ", che era da riorganizzare, adesso si puo' rimettere " + ritorni::giorni_testo(g) + ": kzero togli-interruzione --corse " + quale.first +
                                     " --dal " + data(quale.second) + ". Finche' non lo si fa resta ferma, e nessuno la fa.");
    }

    if (azione == Azione::TogliTurno && !u.passate.giorni.empty())
        u.informazioni.push_back("Il turno aveva giornate gia' passate: se e' stato fatto davvero non si toglie, si chiude (kzero fine-turno --turno " + par.turno +
                                 " --dal GIORNO), e la sua storia resta.");
    if (const Shift* s = kzero::Index(pk).shift(par.turno); s && (azione == Azione::Nuovo || azione == Azione::Cambia || azione == Azione::CorreggiVersione) && chi_lo_usa(pk, s->code).comuni.empty())
        u.da_fare.push_back("Nessuno fa ancora il turno " + s->code + ": rotazioni, servizi fissi e assegnazioni si scrivono ancora a mano (rotazioni.json, servizi_fissi.json, assegnazioni.json)");
    out.u = std::move(u);
    out.nota = c.nota;
    return out;
}

// --- L'uscita dei comandi che scrivono -------------------------------------------------------------------------------------------------------------------------------

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r, std::size_t voci,
                 const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Uscita& u = c.u;
    const Visibilita vista{par.includi_dati_personali, par.includi_dati_particolari};
    const Presentatore pr(&c.nuova.pacchetto, &c.nuova.versioni, vista);
    const ProblemiMostrati f = problemi_mostrati(u.problemi, tutti_i_controlli(), c.nuova, vista);
    struct Mostrato {
        const DefinizioneControllo* d;
        std::string messaggio;
        Strada strada;
        std::string come;   // come si chiude
    };
    std::vector<Mostrato> aperti, orari, altri;
    int piano_riservati = f.errori_del_piano;
    std::optional<kzero::Planner> piano;
    std::set<Code> altri_turni;
    for (const std::size_t i : f.mostrati) {
        const kzero::Problem& x = u.problemi[i];
        const DefinizioneControllo& d = definizione_controllo(x.check);
        if (d.livello == Livello::Errore && d.piano) --piano_riservati;
        if (errore_nei_dati(x) && !piano) piano.emplace(c.nuova.pacchetto);
        Mostrato m{&d, pr.messaggio(x), errore_nei_dati(x) ? strada_di(x, *piano, u.turno, u.problemi) : Strada(), ""};
        m.come = come_si_chiude({m.strada}, u.turno);
        if (!m.strada.altro.empty() && m.strada.si_scrive) altri_turni.insert(m.strada.altro);
        (errore_nei_dati(x) ? aperti : d.livello == Livello::Errore ? orari : altri).push_back(std::move(m));
    }
    const bool ferma = std::any_of(u.problemi.begin(), u.problemi.end(), errore_nei_dati);
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["azione"] = nome_azione(u.azione);
        j["scritto"] = scritto;
        j["riferimento"] = par.riferimento;
        j["data"] = data(oggi(par));
        j["turno"] = u.turno;
        j["versione"] = u.versione ? Json(u.versione) : Json(nullptr);
        j["cosa_cambia"] = u.cosa;
        Json v = Json::array();
        for (const VersioneToccata& x : u.versioni)
            v.push_back({{"versione", x.numero}, {"stato", x.stato}, {"prima", x.prima ? quando_json(*x.prima) : Json(nullptr)}, {"dopo", x.dopo ? quando_json(*x.dopo) : Json(nullptr)},
                         {"giornate_prima", x.giorni_prima}, {"giornate_dopo", x.giorni_dopo}});
        j["versioni"] = v;
        j["giornate_cambiate"] = giornate_json(u.cambiate, u.del_turno);
        j["giornate_tolte"] = giornate_json(u.tolte, u.del_turno);
        j["giornate_prima_della_data"] = giornate_json(u.passate, u.del_turno);
        Json g = Json::array();
        for (const Gruppo& x : u.gruppi) g.push_back({{"giornate", giornate_json({x.giorni}, u.del_turno)}, {"prima", misura_json(x.prima)}, {"dopo", misura_json(x.dopo)}});
        j["prima_e_dopo"] = g;
        Json s = Json::array();
        for (const CorsaScoperta& x : u.scoperte) s.push_back({{"corsa", x.corsa}, {"giornate", giornate_json({x.giorni}, u.del_turno)}});
        j["corse_senza_turno"] = s;
        j["informazioni"] = u.informazioni;
        j["da_fare_a_mano"] = u.da_fare;
        const auto elenco = [](const std::vector<Mostrato>& w, bool con_strada) {
            Json a = Json::array();
            for (const Mostrato& m : w) {
                Json x = {{"codice", m.d->codice}, {"messaggio", m.messaggio}};
                if (con_strada) {
                    x["altro_turno"] = m.strada.altro.empty() ? Json(nullptr) : Json(m.strada.altro);
                    x["come_si_chiude"] = m.come.empty() ? Json(nullptr) : Json(m.come);
                }
                a.push_back(x);
            }
            return a;
        };
        j["errori_aperti"] = elenco(aperti, true);
        j["giornata_ferma"] = ferma;
        j["errori_degli_orari"] = elenco(orari, false);
        j["avvisi_nuovi"] = elenco(altri, false);
        j["problemi_riservati"] = problemi_riservati_json(f.errori_riservati, f.avvisi_riservati);
        j["non_verificato"] = non_verificato_json(f.non_verificati);
        Json av = Json::array();
        for (const accesso::AvvisoMostrato& a : avvisi) av.push_back({{"codice", a.codice.empty() ? Json(nullptr) : Json(a.codice)}, {"messaggio", a.messaggio}});
        j["avvisi"] = av;
        ristampa::nel_json(j, u.ristampa, vista);
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t = scritto ? "" : "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    t += u.titolo + "\n";
    if (ferma) {
        t += "ERRORI RIMASTI APERTI: kzero giornata e' ferma finche' non si chiudono" +
             (altri_turni.empty() ? std::string() : ". L'altro turno da scrivere: " + elenco_di({altri_turni.begin(), altri_turni.end()})) + ".\n";
        for (const Mostrato& m : aperti) t += "  Errore " + m.d->codice + ": " + m.messaggio + (m.come.empty() ? "" : " Come si chiude: " + m.come + ".") + "\n";
        if (const int n = f.errori_riservati - piano_riservati) t += "  " + riga_problemi_riservati(n, 0);
    }
    if (!u.cosa.empty()) {
        std::vector<std::string> v = u.cosa;
        for (std::string& x : v) std::replace(x.begin(), x.end(), '_', ' ');
        t += "Cosa cambia: " + elenco_di(v) + ".\n";
    }
    for (const VersioneToccata& x : u.versioni) {
        t += "  versione " + std::to_string(x.numero) + ": " + x.stato + ", " + quando_testo(x.dopo ? *x.dopo : *x.prima) + ", " + giornate(x.dopo ? x.giorni_dopo : x.giorni_prima) + " nel periodo";
        if (x.prima && x.dopo) t += " (prima: " + quando_testo(*x.prima) + ", " + giornate(x.giorni_prima) + ")";
        t += ".\n";
    }
    t += "Giornate che cambiano: " + (u.cambiate.giorni.empty() ? std::string("nessuna") : giornate_testo(u.cambiate, u.del_turno)) + ".\n";
    std::size_t scritti = 0;
    for (const Gruppo& g : u.gruppi) {
        if (++scritti > 6) {
            t += "  ... e altri " + std::to_string(u.gruppi.size() - 6) + " modi (tutti con --formato json)\n";
            break;
        }
        t += "  " + giornate_testo({g.giorni}, u.del_turno) + "\n    prima: " + misura_testo(g.prima) + "\n    dopo:  " + misura_testo(g.dopo) + "\n";
    }
    if (!u.tolte.giorni.empty()) t += "Giorni che restano senza il turno: " + giornate_testo(u.tolte, u.del_turno) + ".\n";
    if (!u.passate.giorni.empty())
        t += "Attenzione: cambiano anche giorni gia' passati alla data del comando (" + data(oggi(par)) + "): " + giornate_testo(u.passate, u.del_turno) + ".\n";
    for (const CorsaScoperta& x : u.scoperte) t += "La corsa " + x.corsa + " resta senza turno: " + giornate_testo({x.giorni}, u.del_turno) + ".\n";
    for (const std::string& x : u.informazioni) t += x + "\n";
    for (const std::string& x : u.da_fare) t += x + ".\n";
    if (!orari.empty() || piano_riservati) {
        t += "ERRORI NUOVI sugli orari di lavoro (non fermano niente, ma vanno guardati):\n";
        for (const Mostrato& m : orari) t += "  Errore " + m.d->codice + ": " + m.messaggio + "\n";
        if (piano_riservati) t += "  " + riga_problemi_riservati(piano_riservati, 0);
    }
    for (const Mostrato& m : altri) t += "Avviso nuovo " + m.d->codice + ": " + m.messaggio + "\n";
    t += riga_problemi_riservati(0, f.avvisi_riservati);
    t += righe_non_verificati(f.non_verificati, false);
    t += ristampa::in_fondo(u.ristampa, vista);
    t += "Cassaforte " + r.id + ", chiusura numero " + std::to_string(r.generazione) + "; registro degli accessi: " + std::to_string(voci) + (voci == 1 ? " voce.\n" : " voci.\n");
    for (const accesso::AvvisoMostrato& a : avvisi) t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    return {t, 0};
}

std::vector<std::string> righe_dall_ingresso() {
    std::function<int()> byte = accesso::ambiente().valori;
    if (!byte) {
#if defined(KZERO_ISATTY)
        if (::isatty(0))
            std::fputs("Scrivi i valori, una riga per valore (es. \"mezzo: ALFA-05\", \"corsa: C-LIN-549\", \"attivita: VUOTO / LUOGO / verso LUOGO / 07:35-07:45 / km vuoti 1\"); una riga "
                       "vuota per finire.\n", stderr);
#endif
        byte = campi::ingresso_standard();
    }
    const campi::Righe r = campi::leggi(byte, kRigheTurni);
    if (r.motivo != campi::Motivo::Nessuno)
        throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(r.riga) + ": " + campi::spiegazione(r.motivo, kRigheTurni) + ". Niente e' cambiato.");
    return r.righe;
}

Azione azione_di(const DefinizioneComando& c, const Parametri& p) {
    if (c.nome == "nuovo-turno") return Azione::Nuovo;
    if (c.nome == "cambia-turno") return Azione::Cambia;
    if (c.nome == "correggi-turno") return p.versione ? Azione::CorreggiVersione : Azione::CorreggiTurno;
    if (c.nome == "fine-turno") return p.togli ? Azione::FineAnnullata : Azione::Fine;
    return p.versione ? Azione::TogliVersione : Azione::TogliTurno;
}
bool con_ingresso(Azione a) { return a == Azione::Nuovo || a == Azione::Cambia || a == Azione::CorreggiVersione || a == Azione::CorreggiTurno; }

}  // namespace

Risultato esegui_turno(const DefinizioneComando& comando, const Parametri& par) {
    const Azione azione = azione_di(comando, par);
    const fs::path cartella(par.argomenti.at(0));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    if (par.versione < 0) throw ErroreKZero(Errore::ValoreScrittoMale, "--versione e' un numero da 1 in su.");
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome);
    const auto ingresso = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*ingresso, par.utente);
    cripto::niente_core_dump();
    std::vector<std::string> righe;   // i valori dopo la password, prima di aprire la cassaforte
    if (con_ingresso(azione)) righe = righe_dall_ingresso();
    const Visibilita mostrate = accesso::classi_chieste(par);
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome, mostrate, std::string("anteprima dei turni (") + nome_azione(azione) + ")", accesso::ambiente());
        elenco::permessi(a.cassaforte.permessi(), par.utente, comando.nome);
        const ValoriCassaforte v = chiusura::valori_di(a.cassaforte);
        const Calcolo c = calcola(azione, leggi_pacchetto(CartellaSuDisco(cartella), &v), par, righe);
        const cassaforte::Riepilogo r = a.cassaforte.riepilogo();
        return uscita(comando, par, c, false, r, a.registro.voci.size(), elenco::avvisi_di(r, par.utente));
    }
    std::optional<Calcolo> calcolo;
    const cassaforte::Riepilogo r = elenco::scrivi(cartella, manifesto, par.utente, password, comando.nome, [&](const Lettura& vecchia) {
        calcolo = calcola(azione, vecchia, par, righe);
        return std::make_pair(calcolo->nuova, calcolo->nota);
    }, mostrate);
    return uscita(comando, par, *calcolo, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

TurnoSu turno_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::vector<std::string>& righe) {
    const Calcolo c = calcola(azione_di(comando, par), vecchia, par, righe);
    return {c.nuova, uscita(comando, par, c, true, cassaforte::Riepilogo(), 0, {})};
}

// --- L'elenco (kzero turni) ------------------------------------------------------------------------------------------------------------------------------------------

Risultato esegui_turni(const DefinizioneComando& comando, const Parametri& par) {
    accesso::LetturaPerComando lc = accesso::leggi_per_comando(par.argomenti.at(0), par, comando.nome, "elenco dei turni");
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " + par.argomenti.at(0) + ").");
    return turni_su(comando, par, std::move(lc));
}

Risultato turni_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const Visibilita mostra = accesso::classi_chieste(par);
    const Vista vista(lc.lettura, {mostra.personali && lc.visibilita.personali, mostra.particolari && lc.visibilita.particolari});
    const kzero::Planner piano(p);
    const kzero::Index& idx = piano.index();
    const kzero::DateRange pk = p.manifest.period;
    if (!par.turno.empty() && !idx.shift(par.turno)) non_trovato("Il turno '" + par.turno + "' non c'e'");
    if (par.data && (*par.data < pk.from || *par.data > pk.to))
        throw ErroreKZero(Errore::DataFuoriPeriodo, "Il " + data(*par.data) + " e' fuori dal periodo del pacchetto (dal " + data(pk.from) + " al " + data(pk.to) + ").");
    const auto luogo = [&](const Code& c) -> Json {
        const kzero::Place* l = idx.place(c);
        return {{"codice", c}, {"nome", l ? vista.campo(l->src, "nome", l->name, l->code) : Json(nullptr)}};
    };
    // I salti del mezzo (K-CTR-256): chi non puo' aprire i dati personali non li vede, perche' con il mezzo abituale conta chi fa il turno.
    const bool salti_noti = lc.lettura.leggibili.personali;
    std::map<const ShiftVersion*, std::vector<const kzero::VehicleJump*>> salti;
    std::vector<kzero::VehicleJump> tutti_i_salti;
    if (salti_noti) {
        if (par.data) {
            kzero::VehicleJumps j(idx);
            j.day(piano.day(*par.data));
            tutti_i_salti = j.found();
        } else {
            tutti_i_salti = kzero::vehicle_jumps(piano);
        }
        for (const kzero::VehicleJump& j : tutti_i_salti) salti[j.version].push_back(&j);
    }
    // K-048: con --data, il turno com'e' davvero quel giorno: le corse annullate, l'orario spostato, "non viene".
    const std::vector<kzero::ShiftDay> del_piano = par.data ? piano.day(*par.data) : std::vector<kzero::ShiftDay>();
    const kzero::TripNotices preavvisi_(p, idx);
    const kzero::TripSigns segni_(p, idx);
    Json elenco = Json::array();
    for (const Shift& s : p.shifts) {
        const auto quel = std::find_if(del_piano.begin(), del_piano.end(), [&](const kzero::ShiftDay& x) { return x.shift == &s && x.has_cancelled; });
        const kzero::ShiftDay* sd = quel == del_piano.end() ? nullptr : &*quel;
        if ((!par.turno.empty() && s.code != par.turno) || (!par.azienda.empty() && s.company.code != par.azienda)) continue;
        const ShiftVersion* del_giorno = par.data ? piano.version_on(s, *par.data) : nullptr;
        if (par.data && (!del_giorno || !piano.shift_on(s, *par.data))) continue;
        Json t = {{"codice", s.code}, {"nome", s.name.empty() ? Json(nullptr) : Json(s.name)}, {"azienda", s.company.code}, {"ruolo", ruolo_codice(s.role)},
                  {"finisce_dal", s.closing ? Json(data(s.closing->from)) : Json(nullptr)}, {"giornate_nel_periodo", piano.shift_days(s)}};
        const kzero::CompanySettings* az = idx.settings(s.company.code);
        Json versioni = Json::array();
        for (const ShiftVersion& v : s.versions) {
            if (del_giorno && &v != del_giorno) continue;
            // Le giornate vere di questa versione, e di ogni suo elemento.
            std::set<Day> giorni;
            std::vector<std::size_t> quante(v.items.size(), 0);
            std::vector<std::map<std::string, std::set<Day>>> annullate(v.items.size());   // K-048: per ogni stato, i giorni
            std::vector<std::map<const kzero::TripNotice*, std::set<Day>>> forse(v.items.size());   // i preavvisi, con i giorni in cui la corsa gira
            for (Day d : kzero::shift_version_days(s, v, idx)) {
                if (d < pk.from || d > pk.to || piano.version_on(s, d) != &v) continue;
                bool uno = false;
                for (std::size_t k = 0; k < v.items.size(); ++k)
                    if (piano.item_on(v.items[k], d)) {
                        ++quante[k];
                        uno = true;
                        if (v.items[k].is_trip && !preavvisi_.none())
                            for (const kzero::TripNotice* n : preavvisi_.on(v.items[k].trip.trip.code, d)) forse[k][n].insert(d);
                    } else if (const kzero::Cancellation* c = piano.item_cancelled(v.items[k], d)) {
                        annullate[k][annullate::stato(c->state)].insert(d);
                        uno = true;
                    }
                if (uno) giorni.insert(d);
            }
            Json competenze = Json::array();
            for (const kzero::Ref& c : v.competences) competenze.push_back(c.code);
            Json x = {{"versione", v.number},
                      {"nata_da", v.born_from ? Json(*v.born_from) : Json(nullptr)},
                      {"quando", quando_json(v.when)},
                      {"calendario", v.calendar.code},
                      {"giornate_nel_periodo", giorni.size()},
                      {"prima_giornata", giorni.empty() ? Json(nullptr) : Json(data(*giorni.begin()))},
                      {"ultima_giornata", giorni.empty() ? Json(nullptr) : Json(data(*giorni.rbegin()))},
                      {"mezzo", mezzo_testo(v)},
                      {"inizio", luogo(v.start_place.code)},
                      {"fine", luogo(v.end_place.code)},
                      {"competenze_richieste", v.competences.empty() ? competenze : vista.campo(v.src, "competenze_richieste", competenze, s.code)},
                      {"nota", v.note.empty() ? Json(nullptr) : Json(v.note)}};
            x["scritta"] = v.mark ? Json{{"data", data(v.mark->mark.date)}, {"riferimento", v.mark->mark.reference}, {"utente", v.mark->user}} : Json(nullptr);
            if (sd) x["annullate"] = annullate::turno_json(*sd, vista.visibilita().personali);
            const auto oggi = std::find_if(del_piano.begin(), del_piano.end(), [&](const kzero::ShiftDay& g) { return g.shift == &s; });
            if (oggi != del_piano.end()) {
                if (Json c = segni::del_turno(*oggi, piano, segni_, luogo); !c.is_null()) x["cambi"] = std::move(c);   // K-049
                if (Json n = preavvisi::del_turno(*oggi, preavvisi_); !n.empty()) x["preavvisi"] = std::move(n);
            }
            Json elementi = Json::array();
            for (std::size_t k = 0; k < v.items.size(); ++k) {
                const kzero::ShiftItem& i = v.items[k];
                turni::Orari o = turni::orari_di(i, idx);
                if (sd) {
                    const auto quello = std::find_if(sd->items.begin(), sd->items.end(), [&](const kzero::PlannedItem& y) { return y.item == &i; });
                    if (quello == sd->items.end() || quello->skipped || (sd->stays_home && !quello->trip) || (quello->cancelled && quello->choices.view == kzero::CancelledView::Removed)) continue;
                    o.inizio = quello->start;
                    o.fine = quello->end;
                } else if (del_giorno && !piano.item_on(i, *par.data)) {
                    continue;
                }
                Json e = {{"tipo", i.is_trip ? "corsa" : "attivita"}, {"codice", i.is_trip ? i.trip.trip.code : i.activity.type.code}, {"come_si_indica", turni::come_si_indica(v.items, k, idx)},
                          {"dalle", o.inizio ? Json(ora_testo(*o.inizio)) : Json(nullptr)}, {"alle", o.fine ? Json(ora_testo(*o.fine)) : Json(nullptr)}, {"giornate_nel_periodo", quante[k]}};
                Json da = nullptr, a = nullptr, nome = nullptr, pieni = nullptr, vuoti = nullptr;
                bool intera = true;
                if (i.is_trip) {
                    if (const kzero::Trip* c = idx.trip(i.trip.trip.code)) {
                        nome = c->name.empty() ? Json(nullptr) : Json(c->name);
                        const kzero::PartResolution r = kzero::resolve_part(i.trip, *c);
                        if (r.problem == kzero::PartProblem::None && !c->passages.empty()) {
                            da = luogo(c->passages[r.from].place.code);
                            a = luogo(c->passages[r.to].place.code);
                            intera = r.from == 0 && r.to + 1 == c->passages.size();
                            const kzero::PartKm km = intera ? kzero::PartKm{} : kzero::part_km(*c, r.from, r.to, piano.card_trip(c->code));
                            if (intera ? kzero::route_km(*c).known : km.known && kzero::route_km(*c).known) {
                                pieni = tondo(intera ? c->loaded_km() : km.loaded);
                                vuoti = tondo(intera ? c->empty_km() : km.empty);
                            }
                        }
                    }
                    e["assistente"] = i.trip.escort ? Json(*i.trip.escort == kzero::EscortProvider::Company ? "azienda" : "committente") : Json(nullptr);
                    e["nota"] = i.trip.note.empty() ? Json(nullptr) : Json(i.trip.note);
                } else {
                    const kzero::ActivityType* tipo = az ? kzero::CompanySettings::find_in(az->activities, i.activity.type.code) : nullptr;
                    nome = tipo && !tipo->name.empty() ? Json(tipo->name) : Json(nullptr);
                    da = luogo(i.activity.place.code);
                    a = i.activity.to_place ? luogo(i.activity.to_place->code) : Json(nullptr);
                    // Un'attivita' che non sposta il mezzo ha 0 km; una che lo sposta e non li ha scritti non si sa.
                    const bool sposta = i.activity.to_place && (!tipo || tipo->uses_vehicle);
                    pieni = 0;
                    vuoti = i.activity.empty_km ? Json(tondo(*i.activity.empty_km)) : sposta ? Json(nullptr) : Json(0);
                    e["assistente"] = nullptr;
                    e["nota"] = i.activity.note.empty() ? Json(nullptr) : Json(i.activity.note);
                }
                e["nome"] = nome;
                e["da"] = da;
                e["a"] = a;
                e["intera"] = intera;
                const bool annullata = par.data && std::any_of(annullate[k].begin(), annullate[k].end(), [&](const auto& x) { return x.second.count(*par.data) > 0; });
                // K-048: quel giorno i suoi km sono zero, non "non scritti".
                e["km_pieni"] = annullata ? Json(0.0) : pieni;
                e["km_vuoti"] = annullata ? Json(0.0) : vuoti;
                e["calendario"] = !i.is_trip && i.activity.calendar ? Json(i.activity.calendar->code) : Json(nullptr);
                e["giorni"] = !i.is_trip && i.activity.days ? Json(turni::giorni_json(*i.activity.days)) : Json(nullptr);
                Json serve = Json::array();
                if (!i.is_trip)
                    for (const kzero::Ref& c : i.activity.serves) serve.push_back(c.code);
                e["serve_a"] = serve;
                if (!i.is_trip)   // K-049: solo quando ci sono
                    for (const auto& [campo, corse] : {std::make_pair("vale_con", &i.activity.only_with), std::make_pair("non_vale_con", &i.activity.not_with)})
                        for (const kzero::Ref& c : *corse) e[campo].push_back(c.code);
                if (oggi != del_piano.end())
                    for (const kzero::PlannedItem& y : oggi->items)
                        if (y.item == &i)
                            if (Json c = segni::della_corsa(y, *oggi, segni_, idx, luogo); !c.is_null()) e["cambio"] = std::move(c);
                if (!annullate[k].empty()) {
                    Json a = Json::array();
                    for (const auto& [stato, g] : annullate[k]) {
                        Json giorni_a = Json::array();
                        for (Day d : g)
                            if (!par.data || d == *par.data) giorni_a.push_back(data(d));
                        if (!giorni_a.empty()) a.push_back({{"stato", stato}, {"giorni", giorni_a}});
                    }
                    if (!a.empty()) e["annullata"] = a;
                }
                Json n = Json::array();
                for (const auto& [chi, g] : forse[k]) {
                    if (par.data && !g.count(*par.data)) continue;
                    Json giorni_n = Json::array();
                    for (Day d : g)
                        if (!par.data || d == *par.data) giorni_n.push_back(data(d));
                    n.push_back({{"numero", chi->number}, {"motivo", chi->reason}, {"giorni", giorni_n}});
                }
                std::sort(n.begin(), n.end(), [](const Json& a, const Json& b) { return a.at("numero").get<int>() < b.at("numero").get<int>(); });
                if (!n.empty()) e["preavvisi"] = n;
                elementi.push_back(e);
            }
            x["elementi"] = elementi;
            Json sj = salti_noti ? Json::array() : Json(nullptr);
            if (const auto i = salti.find(&v); i != salti.end())
                for (const kzero::VehicleJump* k : i->second)
                    sj.push_back({{"dove", k->kind == kzero::VehicleJump::Kind::End ? "fine" : k->kind == kzero::VehicleJump::Kind::Handover ? "passaggio" : k->before ? "in_mezzo" : "inizio"},
                                  {"dopo", k->before ? Json(kzero::item_words(*k->before, k->before_start)) : Json(nullptr)},
                                  {"prima", k->after ? Json(kzero::item_words(*k->after, k->after_start)) : Json(nullptr)},
                                  {"altro_turno", k->other ? Json(k->other->code) : Json(nullptr)}, {"mezzo_a", luogo(k->from)}, {"comincia_a", luogo(k->to)},
                                  {"metri", k->metres ? Json(static_cast<int>(*k->metres + 0.5)) : Json(nullptr)}, {"giornate", k->days.size()}});
            x["salti_del_mezzo"] = sj;
            versioni.push_back(x);
        }
        t["versioni"] = versioni;
        elenco.push_back(t);
    }
    Json j = documento(comando.schema);
    j["pacchetto"] = {{"codice", p.manifest.code}, {"dal", data(pk.from)}, {"al", data(pk.to)}};
    j["data"] = par.data ? Json(data(*par.data)) : Json(nullptr);
    j["dati_personali_inclusi"] = vista.visibilita().personali;
    j["dati_particolari_inclusi"] = vista.visibilita().particolari;
    j["turni"] = elenco;
    if (par.formato == Formato::Json) return {testo_json(j), 0};

    // Il testo si scrive dal documento gia' filtrato.
    const auto nome_luogo = [](const Json& l) {
        if (l.is_null()) return std::string();
        const std::string c = l.at("codice").get<std::string>();
        return l.at("nome").is_string() && l.at("nome") != c ? c + " (" + l.at("nome").get<std::string>() + ")" : c;
    };
    const auto km = [](const Json& v) { return v.is_null() ? std::string("non scritti") : km_testo(v.get<double>()); };
    std::string t = "Turni" + (par.data ? " del " + data(*par.data) : std::string()) + ": " + std::to_string(elenco.size()) + ". Le giornate sono quelle del periodo del pacchetto (dal " + data(pk.from) +
                    " al " + data(pk.to) + ").\n";
    for (const Json& s : elenco) {
        t += "\n" + s.at("codice").get<std::string>() + (s.at("nome").is_null() ? "" : " \"" + s.at("nome").get<std::string>() + "\"") + "  azienda " + s.at("azienda").get<std::string>() + ", " +
             (s.at("ruolo") == "secondo_autista" ? "secondo autista" : s.at("ruolo").get<std::string>()) + ", " + giornate(s.at("giornate_nel_periodo").get<std::size_t>()) +
             (s.at("finisce_dal").is_null() ? "" : "; dal " + s.at("finisce_dal").get<std::string>() + " non c'e' piu'") + "\n";
        for (const Json& v : s.at("versioni")) {
            const Shift& sh = *idx.shift(s.at("codice").get<std::string>());
            t += "  Versione " + std::to_string(v.at("versione").get<int>()) + ": " + quando_testo(sh.version(v.at("versione").get<int>())->when) + "; calendario " + v.at("calendario").get<std::string>() +
                 "; " + giornate(v.at("giornate_nel_periodo").get<std::size_t>());
            if (!v.at("prima_giornata").is_null()) t += " (dal " + v.at("prima_giornata").get<std::string>() + " al " + v.at("ultima_giornata").get<std::string>() + ")";
            if (!v.at("nata_da").is_null()) t += "; nata dalla " + std::to_string(v.at("nata_da").get<int>());
            t += "\n    Mezzo: " + v.at("mezzo").get<std::string>() + ". Comincia a " + nome_luogo(v.at("inizio")) + ", finisce a " + nome_luogo(v.at("fine")) + ".\n";
            const Json& comp = v.at("competenze_richieste");
            if (comp.is_string()) t += "    Competenze richieste: " + comp.get<std::string>() + "\n";
            else if (!comp.empty()) t += "    Competenze richieste: " + elenco_di(comp.get<std::vector<std::string>>()) + "\n";
            if (!v.at("nota").is_null()) t += "    Nota: " + v.at("nota").get<std::string>() + "\n";
            if (v.contains("annullate"))
                for (const std::string& r : annullate::turno_testo(v.at("annullate"), annullate::chi_lo_fa(s.at("ruolo") == "assistente" ? kzero::ShiftRole::Escort : kzero::ShiftRole::Driver)))
                    t += "    " + r + "\n";
            if (v.contains("cambi"))
                for (const std::string& r : segni::del_turno_testo(v.at("cambi"))) t += "    " + r + ".\n";
            if (v.contains("preavvisi"))
                for (const std::string& r : preavvisi::del_turno_testo(v.at("preavvisi"))) t += "    " + r + "\n";
            for (const Json& e : v.at("elementi")) {
                t += "    " + (e.at("dalle").is_null() ? std::string("  ?  ") : e.at("dalle").get<std::string>()) + "-" + (e.at("alle").is_null() ? std::string("  ?  ") : e.at("alle").get<std::string>()) + "  " +
                     (e.at("tipo") == "corsa" ? "corsa " : "") + e.at("codice").get<std::string>() + (e.at("nome").is_null() ? "" : " \"" + e.at("nome").get<std::string>() + "\"");
                if (!e.at("intera").get<bool>()) t += " (un pezzo)";
                if (!e.at("da").is_null()) t += ", " + std::string(e.at("a").is_null() ? "a " : "da ") + nome_luogo(e.at("da"));
                if (!e.at("a").is_null()) t += " a " + nome_luogo(e.at("a"));
                if (e.contains("annullata") && par.data) t += "; km 0 (annullata)";
                else if (e.at("tipo") == "corsa") t += "; km a pieno " + km(e.at("km_pieni")) + ", a vuoto " + km(e.at("km_vuoti"));
                else if (e.at("km_vuoti").is_null() || e.at("km_vuoti") != 0) t += "; km a vuoto " + km(e.at("km_vuoti"));
                if (!e.at("calendario").is_null()) t += "; calendario " + e.at("calendario").get<std::string>();
                if (!e.at("giorni").is_null()) t += "; solo " + elenco_di(e.at("giorni").get<std::vector<std::string>>());
                if (!e.at("serve_a").empty()) t += "; serve a " + elenco_di(e.at("serve_a").get<std::vector<std::string>>());
                if (e.contains("vale_con")) t += "; vale con " + elenco_di(e.at("vale_con").get<std::vector<std::string>>());
                if (e.contains("non_vale_con")) t += "; non vale con " + elenco_di(e.at("non_vale_con").get<std::vector<std::string>>());
                if (!e.at("assistente").is_null()) t += "; assistente: " + e.at("assistente").get<std::string>();
                if (!par.data && e.at("giornate_nel_periodo") != v.at("giornate_nel_periodo")) t += "; " + giornate(e.at("giornate_nel_periodo").get<std::size_t>());
                if (!e.at("nota").is_null()) t += "; nota: " + e.at("nota").get<std::string>();
                if (e.contains("cambio")) t += "; " + segni::della_corsa_testo(e.at("cambio"));   // K-049
                if (e.contains("annullata"))   // K-048
                    for (const Json& a : e.at("annullata")) {
                        std::set<Day> g;
                        for (const Json& d : a.at("giorni")) g.insert(*kzero::day_from_text(d.get<std::string>()));
                        const std::string stato = a.at("stato").get<std::string>();
                        t += std::string("; ") + (stato == "non_si_fa" ? "NON SI FA" : stato == "da_riorganizzare" ? "DA RIORGANIZZARE" : "SENZA CONFERMA, presentarsi comunque") +
                             (par.data ? "" : ": " + giornate(g.size()) + " (" + ritorni::giorni_testo(g) + ")");
                    }
                if (e.contains("preavvisi"))
                    for (const Json& a : e.at("preavvisi")) {
                        std::set<Day> g;
                        for (const Json& d : a.at("giorni")) g.insert(*kzero::day_from_text(d.get<std::string>()));
                        t += "; POTREBBE NON FARSI (" + a.at("motivo").get<std::string>() + "): presentarsi comunque" + (par.data ? "" : ", " + giornate(g.size()) + " (" + ritorni::giorni_testo(g) + ")");
                    }
                t += "\n";
            }
            for (const Json& k : v.at("salti_del_mezzo").is_null() ? Json::array() : v.at("salti_del_mezzo")) {
                t += "    SALTO: " + (k.at("altro_turno").is_null() ? std::string() : "il turno " + k.at("altro_turno").get<std::string>() + " lascia qui il mezzo, ") + "il mezzo e' a " + nome_luogo(k.at("mezzo_a")) +
                     (k.at("dopo").is_null() ? ", dove comincia il turno" : ", dopo " + k.at("dopo").get<std::string>()) + ", ma " +
                     (k.at("prima").is_null() ? std::string("il turno finisce") : k.at("prima").get<std::string>() + " comincia") + " a " + nome_luogo(k.at("comincia_a")) +
                     (k.at("metri").is_null() ? "" : " (" + std::to_string(k.at("metri").get<int>()) + " metri in linea d'aria)") + ": " + giornate(k.at("giornate").get<std::size_t>()) + " (K-CTR-256)\n";
            }
        }
    }
    if (!salti_noti) t += "\nSe il mezzo e' dove comincia ogni elemento (K-CTR-256): non controllato, servono i dati personali, che l'utente non puo' aprire.\n";
    return {t, 0};
}

}  // namespace kzero::api
