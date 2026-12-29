// K-Zero API - le schede persona (K-031): kzero leggi-schede-persona (il file del committente con un profilo; uscita
// "lettura_schede_persona"), i comandi a mano che scrivono schede_persona.json (nuova-scheda-persona, cambia-scheda-persona,
// togli-scheda-persona, stessa-persona, cambia-persona, orario-persona, chi-fa-viaggio, sospendi-schede-persona, consegna-persona,
// deroga-persona (K-032);
// uscita "scheda_persona") e kzero schede-persona (l'elenco, legge soltanto; uscita "elenco_schede_persona").
//
// Le regole stanno nel nucleo (schede_persona.hpp). Come i comandi delle schede dei giri e della ditta: solo un pacchetto chiuso di
// livello completo, i permessi dei dati personali e particolari (le schede dicono la disabilita' di una persona: nomi e case sono legati,
// D3), i valori sull'ingresso standard dopo la password (mai come argomenti), --riferimento e --data obbligatori, anteprima senza
// --scrivi. Del file del committente si tiene solo l'impronta. Nelle uscite i nomi e le case si vedono solo con i dati personali e
// particolari insieme; le consegne (dato particolare) solo con i particolari.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#define KZERO_ISATTY 1
#endif

#include "accesso.hpp"
#include "campi_ingresso.hpp"
#include "chiusura.hpp"
#include "controlli_catalogo.hpp"
#include "elenco_scrittura.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "excel.hpp"
#include "case_persona.hpp"
#include "legami_persona.hpp"
#include "rifiuti.hpp"
#include "riservatezza.hpp"
#include "schede.hpp"
#include "schede_persona.hpp"
#include "schede_scrittura.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
constexpr const char* kFile = "schede_persona.json";
// Per il messaggio dei permessi (K-ERR-023): quello che scrivono i comandi delle schede persona (D3: ogni persona e ogni scheda sono
// legate ai dati sulla salute).
constexpr const char* kCosaScritta = "le schede persona (nomi e case delle persone, legati ai loro dati particolari)";

// --- I nomi dei valori ----------------------------------------------------------------------------------------------------------

const char* nome_verso(kzero::Direction d) { return d == kzero::Direction::Return ? "ritorno" : "andata"; }
const char* nome_fa(kzero::TripWho w) {
    return w == kzero::TripWho::Ours ? "nostra" : w == kzero::TripWho::Other ? "altra" : "da_decidere";
}
const char* nome_stato_orario(kzero::PersonTimeState s) {
    return s == kzero::PersonTimeState::Confirmed ? "confermato" : s == kzero::PersonTimeState::Changed ? "cambiato" : "provvisorio";
}
const char* nome_di_chi(kzero::EscortBy e) {
    switch (e) {
        case kzero::EscortBy::Client: return "committente";
        case kzero::EscortBy::Family: return "famiglia";
        case kzero::EscortBy::Center: return "centro";
        case kzero::EscortBy::Company: return "azienda";
        case kzero::EscortBy::Other: return "altro";
    }
    return "altro";
}
const char* nome_motivo(kzero::SuspensionReason r) {
    return r == kzero::SuspensionReason::Closure ? "chiusura" : r == kzero::SuspensionReason::Absence ? "assenza" : "altro";
}
const char* nome_per(kzero::SuspensionTarget t) {
    return t == kzero::SuspensionTarget::Card ? "scheda" : t == kzero::SuspensionTarget::Person ? "persona" : "luogo";
}
const char* nome_riconosciuto(kzero::PersonPlaceMatch m) {
    switch (m) {
        case kzero::PersonPlaceMatch::School: return "scuola";
        case kzero::PersonPlaceMatch::ExternalCode: return "codice_esterno";
        case kzero::PersonPlaceMatch::Name: return "nome";
        case kzero::PersonPlaceMatch::Code: return "codice";
    }
    return "codice";
}
const char* nome_modo(kzero::ChoiceMode m) {
    return m == kzero::ChoiceMode::Activation ? "attivazione" : m == kzero::ChoiceMode::TakenInCharge ? "presa_in_carico" : "data";
}
const char* nome_da(kzero::ChoiceFrom f) { return f == kzero::ChoiceFrom::File ? "file" : f == kzero::ChoiceFrom::Card ? "scheda" : "nessuna"; }
const char* nome_esito(kzero::PersonCardOutcome::Kind k) {
    switch (k) {
        case kzero::PersonCardOutcome::Kind::New: return "nuova";
        case kzero::PersonCardOutcome::Kind::NewVersion: return "versione_nuova";
        case kzero::PersonCardOutcome::Kind::Same: return "uguale";
        case kzero::PersonCardOutcome::Kind::ManualKept: return "a_mano_resta";
        case kzero::PersonCardOutcome::Kind::Stopped: return "ferma";
    }
    return "ferma";
}
const char* tipo_servizio(kzero::ServiceKind k) {
    switch (k) {
        case kzero::ServiceKind::Line: return "linea";
        case kzero::ServiceKind::School: return "scolastico";
        case kzero::ServiceKind::Disability: return "disabili";
        case kzero::ServiceKind::Ncc: return "ncc";
        case kzero::ServiceKind::Other: return "altro";
    }
    return "altro";
}
const char* tipo_gruppo(kzero::GroupType g) {
    switch (g) {
        case kzero::GroupType::Students: return "studenti";
        case kzero::GroupType::Disabled: return "disabili";
        case kzero::GroupType::LineUsers: return "utenti_linea";
        case kzero::GroupType::AuthorizedAdults: return "adulti_autorizzati";
        case kzero::GroupType::Other: return "altro";
    }
    return "altro";
}
std::string giorno_testo(kzero::Weekday w) { return kzero::person_weekday_name(w); }
std::string ora_opz(const std::optional<kzero::Minutes>& m) { return m ? kzero::text_from_minutes(*m) : std::string("non scritta"); }
Json ora_json(const std::optional<kzero::Minutes>& m) { return m ? Json(kzero::text_from_minutes(*m)) : Json(nullptr); }
std::string chi_testo(const kzero::PersonWho& w) {
    switch (w.who) {
        case kzero::TripWho::Ours: return "la nostra ditta";
        case kzero::TripWho::Undecided: return "da decidere";
        case kzero::TripWho::Other:
            return "un'altra ditta" + (!w.company.empty() ? " (" + w.company + ")" : !w.other.empty() ? " (\"" + w.other + "\")" : std::string());
    }
    return "da decidere";
}
Json chi_json(const kzero::PersonWho& w) {
    return {{"fa", nome_fa(w.who)}, {"azienda", w.company.empty() ? Json(nullptr) : Json(w.company)},
            {"nome", w.other.empty() ? Json(nullptr) : Json(w.other)}};
}
std::string elenco_testo(const std::vector<std::string>& v) {
    std::string t;
    for (const std::string& x : v) t += (t.empty() ? "" : ", ") + x;
    return t;
}
std::string numeri_testo(const std::vector<int>& v) {
    std::string t;
    for (int x : v) t += (t.empty() ? "" : ", ") + std::to_string(x);
    return t;
}

// --- Il documento schede_persona.json -------------------------------------------------------------------------------------------

struct Stato {
    int persone_ultimo = 0, schede_ultimo = 0;
    std::vector<kzero::TransportedPerson> persone;
    std::vector<kzero::PersonDecision> decisioni;
    std::vector<kzero::PersonCard> schede;
    std::vector<kzero::PersonSuspension> sospensioni;
    std::vector<kzero::DeliveryException> consegne;
    std::vector<kzero::PersonDerogation> deroghe;   // K-032
    std::vector<kzero::RemovedPersonCardVersions> tolte;
    // K-033
    int punti_ultimo = 0;
    std::vector<kzero::PersonHome> case_;
    std::vector<kzero::PersonPoint> punti;
    std::vector<kzero::AddressWritten> scritti;
    std::vector<kzero::AddressSeen> visti;
    std::vector<kzero::PersonLinks> legami;   // K-034
    std::vector<kzero::Code> ricordati;       // K-040: i luoghi ricordati delle schede utente (si allungano soltanto)
    std::optional<JsonDati> luoghi;   // luoghi.json cambiato (una casa o un luogo nuovo, un indirizzo corretto)
};

Stato stato_di(const kzero::Package& p) {
    Stato s;
    s.persone_ultimo = p.persons_last_number;
    s.schede_ultimo = p.person_cards_last_number;
    s.persone = p.transported;
    s.decisioni = p.person_decisions;
    s.schede = p.person_cards;
    s.sospensioni = p.person_suspensions;
    s.consegne = p.deliveries;
    s.deroghe = p.person_derogations;
    s.tolte = p.removed_person_cards;
    s.punti_ultimo = p.points_last_number;
    s.case_ = p.person_homes;
    s.punti = p.person_points;
    s.scritti = p.addresses_written;
    s.visti = p.addresses_seen;
    s.legami = p.person_links;
    s.ricordati = p.remembered_places;
    return s;
}

// K-040: una riga per ogni luogo ricordato da un comando o da una lettura (solo il codice, con qualunque permesso).
std::string ricordati_testo(const std::vector<kzero::Code>& ricordati) {
    std::string t;
    for (const kzero::Code& x : ricordati)
        t += "Il luogo privato " + x + " resta in luoghi.json, legato (l'indirizzo si vede solo con i dati personali e particolari insieme): una scheda utente l'ha usato. Si cancella solo a mano, se nessun altro dato lo usa.\n";
    return t;
}

JsonDati segno_json(const kzero::ManualMark& m, const kzero::Code& utente) {
    return {{"data", kzero::text_from_day(m.date)}, {"riferimento", m.reference}, {"utente", utente}};
}

// K-033: i giorni della settimana (nessuno = tutti) e gli accorciamenti di un punto o di un'eccezione alla consegna.
JsonDati giorni_json(const kzero::Weekdays& g) {
    JsonDati v = JsonDati::array();
    for (int i = 0; i < 7; ++i)
        if (g.has(static_cast<kzero::Weekday>(i))) v.push_back(kzero::person_weekday_name(static_cast<kzero::Weekday>(i)));
    return v;
}
JsonDati accorciamenti_json(const std::vector<kzero::Shortening>& v) {
    JsonDati a = JsonDati::array();
    for (const kzero::Shortening& s : v) {
        JsonDati y = {{"al_prima", kzero::text_from_day(s.previous_to)}};
        y.update(segno_json(s.mark, s.user));
        a.push_back(y);
    }
    return a;
}

// K-034: la storia dei legami di una scheda persona.
JsonDati segno_legame_json(const kzero::LinkMark& m) {
    JsonDati j = JsonDati::object();
    if (m.date) j["data"] = kzero::text_from_day(*m.date);
    if (!m.reference.empty()) j["riferimento"] = m.reference;
    if (!m.user.empty()) j["utente"] = m.user;
    return j;
}
JsonDati passaggio_json(const kzero::LinkPassage& x) { return {{"luogo", x.place}, {"volta", x.occurrence}}; }
JsonDati legami_json(const std::vector<kzero::PersonLinkEntry>& storia) {
    JsonDati a = JsonDati::array();
    for (const kzero::PersonLinkEntry& e : storia) {
        JsonDati y = {{"dal", kzero::text_from_day(e.from)}};
        if (e.to) y["al"] = kzero::text_from_day(*e.to);
        y["origine"] = e.origin == kzero::LinkOrigin::Proposal ? "proposta" : "a_mano";
        JsonDati r = JsonDati::array();
        for (const kzero::PersonLinkRule& x : e.rules) {
            JsonDati z = JsonDati::object();
            if (x.days) z["giorni"] = giorni_json(*x.days);
            z["scheda_servizio"] = x.card_id;
            z["versione"] = x.version;
            z["sale"] = passaggio_json(x.board);
            z["scende"] = passaggio_json(x.alight);
            if (x.part_b)
                z["scheda_b"] = {{"scheda_servizio", x.part_b->card_id}, {"versione", x.part_b->version}, {"sale", passaggio_json(x.part_b->board)},
                                 {"scende", passaggio_json(x.part_b->alight)}};
            if (x.other_company) {
                z["altra_ditta"] = JsonDati::object();
                if (x.other_company->company) z["altra_ditta"]["azienda"] = *x.other_company->company;
            }
            r.push_back(z);
        }
        y["regole"] = r;
        if (e.replaced) y["sostituita"] = segno_legame_json(*e.replaced);
        if (e.removed) y["tolta"] = segno_legame_json(*e.removed);
        if (!e.shortened.empty()) {
            JsonDati s = JsonDati::array();
            for (const kzero::LinkShortening& x : e.shortened) {
                JsonDati z = JsonDati::object();
                if (x.previous_to) z["al_prima"] = kzero::text_from_day(*x.previous_to);
                z.update(segno_legame_json(x.mark));
                s.push_back(z);
            }
            y["accorciamenti"] = s;
        }
        y.update(segno_json(e.mark, e.user));
        a.push_back(y);
    }
    return a;
}

JsonDati lato_json(const kzero::PersonSide& s) {
    JsonDati j = {{"tipo", s.kind == kzero::PersonSideKind::Home ? "casa" : s.kind == kzero::PersonSideKind::Place ? "luogo" : "testo"}};
    if (s.kind == kzero::PersonSideKind::Place) {
        j["luogo"] = s.place;
        j["riconosciuto"] = nome_riconosciuto(s.match);
        return j;
    }
    if (s.kind == kzero::PersonSideKind::Text) j["testo"] = s.text;
    if (s.address && !s.address->empty()) {
        JsonDati a = JsonDati::object();
        if (!s.address->street.empty()) a["via"] = s.address->street;
        if (!s.address->street2.empty()) a["via2"] = s.address->street2;
        if (!s.address->town.empty()) a["citta"] = s.address->town;
        if (!s.address->valley.empty()) a["valle"] = s.address->valley;
        j["indirizzo"] = a;
    }
    return j;
}

JsonDati contenuto_json(const kzero::PersonCardContent& k) {
    // Chi scrive ha i dati particolari (permessi): un tipo che c'e' ma non si legge qui non puo' esserci.
    if (!k.kind_known) throw std::logic_error("scheda persona con il tipo non noto da scrivere");
    JsonDati j = {{"dal", kzero::text_from_day(k.period.from)}, {"al", kzero::text_from_day(k.period.to)}};
    if (k.renew) j["rinnovo"] = *k.renew;
    j["verso"] = nome_verso(k.direction);
    j["partenza"] = lato_json(k.departure);
    j["arrivo"] = lato_json(k.arrival);
    JsonDati g = JsonDati::array();
    for (const kzero::PersonDayTimes& t : k.days) {
        JsonDati x = {{"giorno", kzero::person_weekday_name(t.day)}};
        if (t.arrival) x["arrivo"] = kzero::text_from_minutes(*t.arrival);
        if (t.departure) x["partenza"] = kzero::text_from_minutes(*t.departure);
        g.push_back(x);
    }
    j["giorni"] = g;
    if (!k.companies.empty()) {
        JsonDati d = JsonDati::array();
        for (const kzero::PersonCompany& c : k.companies) {
            JsonDati x = {{"testo", c.text}};
            if (c.company) x["azienda"] = *c.company;
            d.push_back(x);
        }
        j["ditte"] = d;
    }
    JsonDati chi = {{"fa", nome_fa(k.who.who)}};
    if (!k.who.company.empty()) chi["azienda"] = k.who.company;
    if (!k.who.other.empty()) chi["nome"] = k.who.other;
    j["chi"] = chi;
    if (k.equipped) j["attrezzato"] = *k.equipped;
    if (k.escort) j["accompagnatore"] = *k.escort;
    if (k.escort_by) j["accompagnatore_di"] = nome_di_chi(*k.escort_by);
    if (k.kind) {
        JsonDati t = {{"tipo", tipo_servizio(k.kind->kind)}, {"tipo_gruppo", tipo_gruppo(k.kind->group)}};
        if (!k.kind->kind_description.empty()) t["tipo_descrizione"] = k.kind->kind_description;
        if (!k.kind->group_description.empty()) t["tipo_gruppo_descrizione"] = k.kind->group_description;
        j["tipo"] = t;
    }
    return j;
}

JsonDati documento_persone(const Stato& st) {
    JsonDati d = {{"schema", "schede_persona"}, {"schema_versione", 7}, {"persone_ultimo_numero", st.persone_ultimo},
                  {"schede_ultimo_numero", st.schede_ultimo}};
    if (st.punti_ultimo > 0) d["punti_ultimo_numero"] = st.punti_ultimo;
    std::vector<const kzero::TransportedPerson*> persone;
    for (const kzero::TransportedPerson& t : st.persone) persone.push_back(&t);
    std::stable_sort(persone.begin(), persone.end(), [](auto a, auto b) { return a->code < b->code; });
    JsonDati pj = JsonDati::array();
    for (const kzero::TransportedPerson* t : persone) {
        if (t->name.empty()) throw std::logic_error("persona senza nome da scrivere");   // chi scrive ha i permessi
        JsonDati x = {{"codice", t->code}, {"nome", t->name}};
        if (t->merged_into) x["unita_a"] = *t->merged_into;
        JsonDati n = {{"da", t->from_file ? "file" : "a_mano"}};
        n.update(segno_json(t->mark, t->user));
        x["nata"] = n;
        pj.push_back(x);
    }
    d["persone"] = pj;
    if (!st.decisioni.empty()) {
        JsonDati v = JsonDati::array();
        for (const kzero::PersonDecision& x : st.decisioni) {
            JsonDati y = {{"persona", x.person}, {"altra", x.other}, {"stessa", x.same}};
            y.update(segno_json(x.mark, x.user));
            v.push_back(y);
        }
        d["decisioni"] = v;
    }
    std::vector<const kzero::PersonCard*> schede;
    for (const kzero::PersonCard& c : st.schede) schede.push_back(&c);
    std::stable_sort(schede.begin(), schede.end(), [](auto a, auto b) { return a->code < b->code; });
    JsonDati sj = JsonDati::array();
    for (const kzero::PersonCard* c : schede) {
        JsonDati x = {{"codice", c->code}, {"committente", c->client.code}, {"contratto", c->contract.code}};
        if (!c->profile.code.empty()) x["profilo"] = c->profile.code;
        if (!c->number.empty()) x["numero"] = c->number;
        if (c->year > 0) x["anno"] = c->year;
        x["persona"] = c->person;
        JsonDati ve = JsonDati::array();
        for (const kzero::PersonCardVersion& v : c->versions) {
            JsonDati y = {{"numero", v.number}, {"dal", kzero::text_from_day(v.valid.from)}, {"al", kzero::text_from_day(v.valid.to)}};
            if (v.previous_end) y["al_prima"] = kzero::text_from_day(*v.previous_end);
            if (!v.removed.empty()) y["tolte"] = v.removed;
            y["origine"] = v.origin == kzero::PersonVersionOrigin::Manual ? "a_mano" : "file";
            y["scelta"] = nome_modo(v.mode);
            y["scelta_da"] = nome_da(v.from);
            y["data"] = kzero::text_from_day(v.taken);
            y["riferimento"] = v.reference;
            y["utente"] = v.user;
            y["scheda"] = contenuto_json(v.content);
            ve.push_back(y);
        }
        x["versioni"] = ve;
        if (!c->times.empty()) {
            JsonDati o = JsonDati::array();
            for (const kzero::PersonTimeChoice& s : c->times) {
                JsonDati y = {{"giorno", kzero::person_weekday_name(s.day)}, {"dal", kzero::text_from_day(s.from)}, {"stato", nome_stato_orario(s.state)}};
                if (s.time) y["orario"] = kzero::text_from_minutes(*s.time);
                if (s.client_time) y["orario_committente"] = kzero::text_from_minutes(*s.client_time);
                y.update(segno_json(s.mark, s.user));
                o.push_back(y);
            }
            x["orari"] = o;
        }
        if (!c->who.empty()) {
            JsonDati o = JsonDati::array();
            for (const kzero::PersonWhoChoice& s : c->who) {
                JsonDati y = {{"giorno", kzero::person_weekday_name(s.day)}, {"dal", kzero::text_from_day(s.from)}, {"fa", nome_fa(s.who.who)}};
                if (!s.who.company.empty()) y["azienda"] = s.who.company;
                if (!s.who.other.empty()) y["nome"] = s.who.other;
                y["ditte_committente"] = s.client_companies;
                y.update(segno_json(s.mark, s.user));
                o.push_back(y);
            }
            x["chi_fa"] = o;
        }
        if (!c->times_seen.empty()) {   // K-037 (versione 5): i visti sull'ora; il motivo particolare
            JsonDati o = JsonDati::array();
            for (const kzero::PersonTimeSeen& s : c->times_seen) {
                if (!s.reason_known) throw std::logic_error("visto sull'ora con il motivo non noto da scrivere");   // chi scrive ha i permessi
                JsonDati y = {{"giorno", kzero::person_weekday_name(s.day)}, {"dal", kzero::text_from_day(s.from)}, {"scheda_servizio", s.card_id},
                              {"luogo", s.place}, {"volta", s.occurrence}, {"ora_scheda", kzero::text_from_minutes(s.card_time)},
                              {"orario_ditta", kzero::text_from_minutes(s.company_time)}};
                if (s.reason) y["motivo"] = *s.reason;
                y.update(segno_json(s.mark, s.user));
                o.push_back(y);
            }
            x["visti_ora"] = o;
        }
        sj.push_back(x);
    }
    d["schede"] = sj;
    if (!st.sospensioni.empty()) {
        JsonDati v = JsonDati::array();
        for (const kzero::PersonSuspension& s : st.sospensioni) {
            JsonDati y = {{"per", nome_per(s.target)}, {"codice", s.code}, {"dal", kzero::text_from_day(s.range.from)},
                          {"al", kzero::text_from_day(s.range.to)}, {"motivo", nome_motivo(s.reason)}};
            y.update(segno_json(s.mark, s.user));
            v.push_back(y);
        }
        d["sospensioni"] = v;
    }
    if (!st.consegne.empty()) {
        JsonDati v = JsonDati::array();
        for (const kzero::DeliveryException& e : st.consegne) {
            if (!e.known) throw std::logic_error("consegna non nota da scrivere");   // chi scrive ha i permessi
            JsonDati y = {{"persona", e.person}, {"verso", nome_verso(e.direction)}};
            if (e.home) y["casa"] = true;
            else y["luogo"] = e.place;
            if (e.days) y["giorni"] = giorni_json(*e.days);   // K-033
            if (!e.point.empty()) y["punto"] = e.point;
            y["documento"] = e.document;
            y["autorizzata_da"] = e.authorized_by;
            y["dal"] = kzero::text_from_day(e.range.from);
            y["al"] = kzero::text_from_day(e.range.to);
            if (!e.shortened.empty()) y["accorciamenti"] = accorciamenti_json(e.shortened);
            y.update(segno_json(e.mark, e.user));
            v.push_back(y);
        }
        d["consegne"] = v;
    }
    if (!st.deroghe.empty()) {   // K-032 (versione 2): dato particolare, "autorizzata da" personale
        JsonDati v = JsonDati::array();
        for (const kzero::PersonDerogation& g : st.deroghe) {
            if (!g.known) throw std::logic_error("deroga non nota da scrivere");   // chi scrive ha i permessi
            JsonDati giorni = JsonDati::array();
            for (int i = 0; i < 7; ++i)
                if (g.days.has(static_cast<kzero::Weekday>(i))) giorni.push_back(kzero::person_weekday_name(static_cast<kzero::Weekday>(i)));
            JsonDati y = {{"scheda", g.card}, {"giorni", giorni}, {"dal", kzero::text_from_day(g.range.from)},
                          {"al", kzero::text_from_day(g.range.to)}, {"dalle", kzero::text_from_minutes(g.from_time)},
                          {"alle", kzero::text_from_minutes(g.to_time)}, {"motivo", g.reason}, {"autorizzata_da", g.authorized_by}};
            y.update(segno_json(g.mark, g.user));
            v.push_back(y);
        }
        d["deroghe"] = v;
    }
    if (!st.tolte.empty()) {
        JsonDati v = JsonDati::array();
        for (const kzero::RemovedPersonCardVersions& x : st.tolte)
            v.push_back({{"scheda", x.card}, {"versioni", x.versions}, {"riferimento", x.reference}, {"data", kzero::text_from_day(x.date)}});
        d["tolte"] = v;
    }
    // K-033 (versione 3): la storia delle case (in ordine di persona e di dal), i punti (in ordine di codice), le correzioni e i "visto".
    if (!st.case_.empty()) {
        std::vector<const kzero::PersonHome*> v;
        for (const kzero::PersonHome& e : st.case_) v.push_back(&e);
        std::stable_sort(v.begin(), v.end(), [](auto a, auto b) { return std::make_pair(a->person, a->from) < std::make_pair(b->person, b->from); });
        JsonDati a = JsonDati::array();
        for (const kzero::PersonHome* e : v) {
            JsonDati y = {{"persona", e->person}, {"dal", kzero::text_from_day(e->from)}};
            if (e->home) y["casa"] = *e->home;
            else y["nessuna"] = true;
            if (!e->also_for.empty()) y["anche_per"] = e->also_for;
            if (e->replaced) y["sostituita"] = {{"riferimento", e->replaced->reference}, {"data", kzero::text_from_day(e->replaced->date)}};
            y.update(segno_json(e->mark, e->user));
            a.push_back(y);
        }
        d["case"] = a;
    }
    if (!st.punti.empty()) {
        std::vector<const kzero::PersonPoint*> v;
        for (const kzero::PersonPoint& x : st.punti) v.push_back(&x);
        std::stable_sort(v.begin(), v.end(), [](auto a, auto b) { return a->code < b->code; });
        JsonDati a = JsonDati::array();
        for (const kzero::PersonPoint* x : v) {
            if (!x->document_known) throw std::logic_error("punto con il documento non noto da scrivere");   // chi scrive ha i permessi
            JsonDati y = {{"codice", x->code}, {"persona", x->person}, {"verso", nome_verso(x->direction)}};
            if (x->days) y["giorni"] = giorni_json(*x->days);
            y["dal"] = kzero::text_from_day(x->range.from);
            y["al"] = kzero::text_from_day(x->range.to);
            y["luogo"] = x->place;
            y["documento"] = x->has_document ? JsonDati{{"testo", x->document}, {"autorizzata_da", x->authorized_by}} : JsonDati{{"nessuno", true}};
            if (!x->shortened.empty()) y["accorciamenti"] = accorciamenti_json(x->shortened);
            y.update(segno_json(x->mark, x->user));
            a.push_back(y);
        }
        d["punti"] = a;
    }
    if (!st.scritti.empty()) {
        JsonDati a = JsonDati::array();
        for (const kzero::AddressWritten& x : st.scritti) {
            JsonDati y = {{"casa", x.home}, {"campi", x.fields}};
            y.update(segno_json(x.mark, x.user));
            a.push_back(y);
        }
        d["indirizzi_scritti"] = a;
    }
    if (!st.visti.empty()) {
        JsonDati a = JsonDati::array();
        for (const kzero::AddressSeen& x : st.visti) {
            JsonDati y = {{"scheda", x.card}, {"versione", x.version}, {"casa", x.home}};
            y.update(segno_json(x.mark, x.user));
            a.push_back(y);
        }
        d["indirizzi_visti"] = a;
    }
    // K-034 (versione 4): i legami, in ordine di scheda persona; la storia nell'ordine dei dal (le sostituite e le tolte comprese).
    if (!st.legami.empty()) {
        std::vector<const kzero::PersonLinks*> v;
        for (const kzero::PersonLinks& x : st.legami)
            if (!x.history.empty()) v.push_back(&x);
        std::stable_sort(v.begin(), v.end(), [](auto a, auto b) { return a->card < b->card; });
        JsonDati a = JsonDati::array();
        for (const kzero::PersonLinks* x : v) a.push_back({{"scheda", x->card}, {"storia", legami_json(x->history)}});
        if (!a.empty()) d["legami"] = a;
    }
    // K-040 (versione 7): i luoghi ricordati delle schede utente, in ordine e senza doppioni, solo se ce ne sono.
    if (!st.ricordati.empty()) {
        const std::set<kzero::Code> v(st.ricordati.begin(), st.ricordati.end());
        d["luoghi_ricordati"] = std::vector<kzero::Code>(v.begin(), v.end());
    }
    return d;
}

Lettura pacchetto_nuovo(const Lettura& vecchia, const Stato& st) {
    if (!st.luoghi) return elenco::con_documento(vecchia, kFile, documento_persone(st));
    return schede::con_documenti(vecchia, {{kFile, documento_persone(st)}, {"luoghi.json", *st.luoghi}});
}

// --- K-033: luoghi.json (la casa o il luogo nuovo di un punto, la correzione dell'indirizzo) ---------------------------------------

JsonDati& luoghi_di(Stato& st, const Lettura& vecchia) {
    if (!st.luoghi) {
        const auto it = vecchia.documenti.find("luoghi.json");
        st.luoghi = it != vecchia.documenti.end() ? it->second : JsonDati{{"schema", "luoghi"}, {"schema_versione", 3}, {"luoghi", JsonDati::array()}};
        if (!st.luoghi->contains("luoghi_privati")) (*st.luoghi)["luoghi_privati"] = JsonDati::array();
    }
    return *st.luoghi;
}

JsonDati* luogo_privato_in(JsonDati& luoghi, const kzero::Code& codice) {
    if (!luoghi.contains("luoghi_privati")) return nullptr;
    for (JsonDati& x : luoghi["luoghi_privati"])
        if (x.contains("codice") && x.at("codice") == codice) return &x;
    return nullptr;
}

// I campi dell'indirizzo nel luogo privato (JSON), nell'ordine fisso di indirizzi_scritti.
const std::vector<std::pair<const char*, const char*>>& campi_indirizzo() {
    static const std::vector<std::pair<const char*, const char*>> c = {{"nome", "nome"},         {"indirizzo", "indirizzo"}, {"via", "via"},
                                                                       {"civico", "civico"},     {"frazione", "frazione"},   {"comune", "comune"},
                                                                       {"cap", "cap"},           {"coordinate", "coordinate"}, {"nota", "nota"}};
    return c;
}

// Le righe dell'indirizzo sul luogo privato: un valore vuoto toglie il campo. Restituisce i nomi dei campi che cambiano.
std::vector<std::string> indirizzo_su(JsonDati& luogo, const kzero::PersonLines::AddressLines& a) {
    const JsonDati prima = luogo;
    const auto metti = [&](const char* campo, const std::optional<std::string>& v) {
        if (!v) return;
        if (v->empty()) luogo.erase(campo);
        else luogo[campo] = *v;
    };
    metti("nome", a.name);
    metti("indirizzo", a.legacy);
    metti("via", a.street);
    metti("civico", a.number);
    metti("frazione", a.hamlet);
    metti("comune", a.municipality);
    metti("cap", a.postcode);
    metti("nota", a.note);
    if (a.coord_set) {
        if (a.coord) luogo["coordinate"] = {{"lat", a.coord->lat}, {"lon", a.coord->lon}};
        else luogo.erase("coordinate");
    }
    std::vector<std::string> cambiati;
    for (const auto& [campo, nome] : campi_indirizzo()) {
        const bool c1 = prima.contains(campo), c2 = luogo.contains(campo);
        if (c1 != c2 || (c1 && prima.at(campo) != luogo.at(campo))) cambiati.push_back(nome);
    }
    return cambiati;
}

// La forma dell'indirizzo (luoghi.json versione 3): il vecchio indirizzo (un testo solo) non va con via o civico; il civico vuole la via.
// riga_scritta: chi scrive ha scritto la riga "indirizzo:" (con un valore); altrimenti il vecchio indirizzo c'era gia'.
void indirizzo_in_forma(const JsonDati& luogo, Errore errore, bool riga_scritta) {
    if (luogo.contains("indirizzo") && (luogo.contains("via") || luogo.contains("civico")))
        throw ErroreKZero(errore, riga_scritta ? std::string("Il vecchio \"indirizzo\" (un testo solo) non va insieme a \"via\" o \"civico\": togli la "
                                                             "riga \"indirizzo:\" e scrivi l'indirizzo a campi (via, civico, frazione, comune, cap). "
                                                             "Niente e' cambiato.")
                                               : std::string("La casa ha il vecchio \"indirizzo\" (un testo solo), che non va insieme a \"via\" o "
                                                             "\"civico\": aggiungi la riga \"indirizzo:\" vuota, che lo toglie, e scrivi l'indirizzo "
                                                             "a campi. Il programma non divide mai il vecchio testo. Niente e' cambiato."));
    if (luogo.contains("civico") && !luogo.contains("via"))
        throw ErroreKZero(errore, "Il civico vuole la via (riga \"via: ...\"). Niente e' cambiato.");
}

// luoghi.json passa alla versione 3 quando un luogo privato ha l'indirizzo a campi.
void luoghi_alla_versione(JsonDati& luoghi) {
    bool a_campi = false;
    if (luoghi.contains("luoghi_privati"))
        for (const JsonDati& x : luoghi.at("luoghi_privati")) a_campi = a_campi || x.contains("via") || x.contains("civico") || x.contains("frazione") || x.contains("cap");
    if (a_campi && luoghi.value("schema_versione", 0) < 3) luoghi["schema_versione"] = 3;
}

// D2: il codice nuovo di una casa o di un punto e' un dato comune: mai una parola del nome della persona o dell'indirizzo; e' nuovo nel
// pacchetto. Il luogo nuovo e' sempre un luogo privato porta a porta (P14), mai uno pubblico.
std::vector<std::string> luogo_nuovo(Stato& st, const Lettura& vecchia, const kzero::Code& codice, const kzero::PersonLines::AddressLines& a,
                                     const std::string& nome_persona, Errore errore, const char* che_cosa) {
    if (kzero::all_codes(vecchia.pacchetto, true).count(codice))
        throw ErroreKZero(errore, "Il codice " + codice + " c'e' gia' nel pacchetto (non e' un luogo che si puo' usare come " + che_cosa +
                                      "): un codice nuovo, o quello di un luogo che c'e'. Niente e' cambiato.");
    std::vector<std::string> indirizzo;
    for (const std::optional<std::string>* x : {&a.name, &a.legacy, &a.street, &a.hamlet, &a.municipality})
        if (*x) indirizzo.push_back(**x);
    switch (kzero::code_reveals(codice, nome_persona, indirizzo)) {
        case kzero::CodeReveals::Name:
            throw ErroreKZero(errore, "Il codice " + codice + " contiene una parola del nome della persona: il codice e' un dato comune (si vede "
                                                              "senza permessi). Scegli un codice senza nomi, es. CASA-0007. Niente e' cambiato.");
        case kzero::CodeReveals::Address:
            throw ErroreKZero(errore, "Il codice " + codice + " contiene una parola dell'indirizzo (nome, via, frazione o comune): il codice e' un "
                                                              "dato comune (si vede senza permessi). Scegli un codice senza indirizzo, es. CASA-0007. "
                                                              "Niente e' cambiato.");
        case kzero::CodeReveals::No: break;
    }
    JsonDati luogo = {{"codice", codice}, {"tipo", "porta_a_porta"}};
    const std::vector<std::string> campi = indirizzo_su(luogo, a);
    indirizzo_in_forma(luogo, errore, true);
    JsonDati& luoghi = luoghi_di(st, vecchia);
    luoghi["luoghi_privati"].push_back(luogo);
    luoghi_alla_versione(luoghi);
    return campi;
}

// K-034, punto 0 (difetto E1 trovato dall'arbitro): chi usa ancora un luogo. Ogni valore di testo uguale al codice, in ogni file del pacchetto
// (con i valori della cassaforte gia' uniti: chi scrive le schede persona ha tutti e due i permessi), voci sostituite, accorciate e storie
// comprese; non conta solo il luogo stesso in luoghi.json. Si cercano i valori, non i campi: un riferimento in un file o in un campo nuovo
// conta da solo, senza un elenco da tenere aggiornato.
struct UsoDelLuogo {
    std::string file;
    std::string percorso;   // il puntatore JSON del valore
    std::string elemento;   // il codice (o l'ID, la scheda, la persona) dell'elemento piu' vicino che lo contiene, se c'e'
};

std::vector<UsoDelLuogo> usi_del_luogo(const Lettura& l, const kzero::Code& luogo) {
    std::vector<UsoDelLuogo> usi;
    for (const auto& voce : l.documenti) {
        // (nomi veri, non legami strutturati: la funzione qui sotto li cattura, e in C++17 non si puo')
        const std::string& file = voce.first;
        const JsonDati& doc = voce.second;
        const std::function<void(const JsonDati&, const std::string&, const std::string&)> cerca = [&](const JsonDati& x, const std::string& p,
                                                                                                        const std::string& elemento) {
            if (x.is_string()) {
                if (x.get<std::string>() == luogo) usi.push_back({file, p.empty() ? "/" : p, elemento});
                return;
            }
            if (x.is_object()) {
                std::string e = elemento;
                for (const char* chiave : {"codice", "id", "scheda", "persona"})
                    if (x.contains(chiave) && x.at(chiave).is_string()) {
                        e = x.at(chiave).get<std::string>();
                        break;
                    }
                for (const auto& [k, v] : x.items()) cerca(v, p + "/" + k, e);
            } else if (x.is_array()) {
                for (std::size_t i = 0; i < x.size(); ++i) cerca(x[i], p + "/" + std::to_string(i), elemento);
            }
        };
        if (file == "luoghi.json" && doc.is_object()) {   // il luogo stesso non lo usa
            for (const auto& [k, v] : doc.items()) {
                if (!v.is_array()) {
                    cerca(v, "/" + k, "");
                    continue;
                }
                for (std::size_t i = 0; i < v.size(); ++i) {
                    const JsonDati& y = v[i];
                    if (y.is_object() && y.contains("codice") && y.at("codice").is_string() && y.at("codice").get<std::string>() == luogo) continue;
                    cerca(y, "/" + k + "/" + std::to_string(i), "");
                }
            }
            continue;
        }
        cerca(doc, "", "");
    }
    return usi;
}

// Dopo il togli di un punto: il luogo privato porta a porta del punto se ne va se nessuno lo usa piu' (il suo indirizzo con lui). Se lo usa
// ancora qualcuno resta, ma solo se resta legato per un altro dato (la casa o il punto di un'altra persona, il porta a porta sensibile...):
// se no il suo indirizzo si vedrebbe con i soli dati personali, e il togli si rifiuta dicendo chi lo usa. Restituisce vero se il luogo e'
// tolto, falso se resta (legato); un luogo pubblico non si guarda (restituisce nullopt).
std::optional<bool> luogo_del_punto_tolto(Stato& st, const Lettura& vecchia, const kzero::Code& luogo, const kzero::Code& punto) {
    const kzero::Index idx_vecchio(vecchia.pacchetto);
    const kzero::Place* x = idx_vecchio.place(luogo);
    if (!x || x->type != kzero::PlaceType::DoorToDoor) return std::nullopt;
    const auto in_documento = vecchia.documenti.find("luoghi.json");
    if (in_documento == vecchia.documenti.end() || !in_documento->second.contains("luoghi_privati")) return std::nullopt;
    bool privato = false;
    for (const JsonDati& y : in_documento->second.at("luoghi_privati"))
        privato = privato || (y.contains("codice") && y.at("codice") == luogo);
    if (!privato) return std::nullopt;
    const Lettura prova = pacchetto_nuovo(vecchia, st);
    const std::vector<UsoDelLuogo> usi = usi_del_luogo(prova, luogo);
    if (usi.empty()) {
        JsonDati& privati = luoghi_di(st, vecchia)["luoghi_privati"];
        for (std::size_t i = 0; i < privati.size(); ++i)
            if (privati[i].contains("codice") && privati[i].at("codice") == luogo) {
                privati.erase(i);
                break;
            }
        return true;
    }
    const kzero::Index idx(prova.pacchetto);
    if (LegameSensibile(&idx).casa(luogo)) return false;
    std::string chi;
    const std::size_t mostrati = std::min<std::size_t>(usi.size(), 5);
    for (std::size_t i = 0; i < mostrati; ++i)
        chi += (i ? "; " : "") + usi[i].file + " " + usi[i].percorso + (usi[i].elemento.empty() ? "" : " (in " + usi[i].elemento + ")");
    if (usi.size() > mostrati) chi += "; e altri " + std::to_string(usi.size() - mostrati);
    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso,
                      "Il luogo privato " + luogo + " del punto " + punto + " e' usato ancora da: " + chi + ". Senza il punto non sarebbe piu' legato, e il "
                      "suo indirizzo si vedrebbe con i soli dati personali: prima si cambia o si toglie chi lo usa (o si scrive un punto o una casa "
                      "di una persona in quel luogo), poi si toglie il punto. Niente e' cambiato.");
}

// --- Il pacchetto, il profilo, il contratto -----------------------------------------------------------------------------------

void pacchetto_pronto(const Lettura& l, const std::string& cartella, const std::string& utente) {
    if (!l.usato("pacchetto.json") || !l.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " +
                                                          cartella + " --utente " + utente + ").");
    if (l.pacchetto.manifest.level == kzero::Level::NumbersOnly)
        throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "Il pacchetto e' di livello \"solo numeri\": le schede persona (una persona per "
                                                           "scheda, con il nome e la casa) stanno solo in un pacchetto di livello \"completo\" "
                                                           "(docs/formato-dati.md). Niente e' cambiato.");
}

const kzero::PersonProfile& profilo_di(const Lettura& l, const std::string& codice) {
    for (const kzero::PersonProfile& p : l.pacchetto.person_profiles)
        if (p.code == codice) return p;
    throw ErroreKZero(Errore::ProfiloNonTrovato, "Il profilo delle schede persona '" + codice + "' non c'e' nel pacchetto (profili_schede_persona.json).");
}

const kzero::Contract& contratto_di(const kzero::Index& idx, const std::string& codice, const kzero::PersonProfile* pr) {
    const kzero::Contract* ct = idx.contract(codice);
    if (!ct) throw ErroreKZero(Errore::ContrattoNonValido, "Il contratto '" + codice + "' non c'e' nel pacchetto (contratti.json). Niente e' cambiato.");
    if (pr && ct->client.code != pr->client.code)
        throw ErroreKZero(Errore::ContrattoNonValido, "Il contratto '" + codice + "' e' del committente " + ct->client.code + ", il profilo " +
                                                          pr->code + " del committente " + pr->client.code + ". Niente e' stato letto.");
    return *ct;
}

// --- Il file del committente ------------------------------------------------------------------------------------------------------

struct FileExcel {
    std::string byte;
    std::string impronta;   // del file si tiene solo questa, mai il nome
};

FileExcel leggi_file(const std::string& percorso) {
    const FileLetto f = leggi_file_esterno(percorso, excel::limiti().file_byte);
    switch (f.esito) {
        case FileLetto::Esito::Letto: break;
        case FileLetto::Esito::TroppoGrande:
            throw ErroreKZero(Errore::FileExcelNonValido, "Il file e' piu' grande del massimo (" +
                                                              std::to_string(excel::limiti().file_byte / (1024 * 1024)) +
                                                              " MB): non e' un normale file di schede.");
        case FileLetto::Esito::NonNormale:
            throw ErroreKZero(Errore::FileDaLeggereIlleggibile, "Quello indicato non e' un file normale (es. una cartella o un dispositivo): "
                                                                "indicare il file .xlsx delle schede persona.");
        case FileLetto::Esito::CollegamentoRotto:
            throw ErroreKZero(Errore::FileDaLeggereIlleggibile, "Il file indicato e' un collegamento che non porta a nessun file.");
        default:
            throw ErroreKZero(Errore::FileDaLeggereIlleggibile, "Il file indicato non c'e' o non si puo' leggere (permessi, disco).");
    }
    return {f.testo, cripto::esadecimale(cripto::impronta(f.testo))};
}

// Il foglio come lo vede chi lo guarda: con le caselle unite, ogni casella della zona ha il valore della prima. Le righe dei titoli
// (una o due, dal profilo); poi le righe con almeno un valore loro (un testo vuoto non e' un valore).
kzero::PersonSheet foglio_di(const FileExcel& f, const kzero::PersonProfile& pr) {
    excel::Foglio fo;
    try {
        fo = excel::leggi_foglio_con_unioni(f.byte, pr.sheet);
    } catch (const excel::ErroreExcel& e) {
        if (e.motivo == excel::ErroreExcel::Motivo::VecchioXls) throw ErroreKZero(Errore::FormatoXls, e.what());
        throw ErroreKZero(Errore::FileExcelNonValido, std::string(e.what()) + " (foglio \"" + pr.sheet + "\") Niente e' stato letto.");
    }
    kzero::PersonSheet s;
    s.date1904 = fo.date1904;
    std::uint32_t colonne = 0;
    for (const excel::Riga& r : fo.righe)
        if (!r.celle.empty()) colonne = std::max(colonne, r.celle.back().colonna);
    for (const excel::Unione& u : fo.unioni) colonne = std::max(colonne, u.colonna2);
    const auto cella = [&](std::uint32_t riga, std::uint32_t colonna) -> std::optional<kzero::PersonSheetCell> {
        const excel::Cella* c = excel::cella_vista(fo, riga, colonna);
        if (!c) return std::nullopt;
        kzero::PersonSheetCell x;
        switch (c->tipo) {
            case excel::Cella::Tipo::Testo: x.kind = kzero::PersonSheetCell::Kind::Text; break;
            case excel::Cella::Tipo::Numero: x.kind = kzero::PersonSheetCell::Kind::Number; break;
            case excel::Cella::Tipo::VeroFalso: x.kind = kzero::PersonSheetCell::Kind::Bool; break;
            case excel::Cella::Tipo::Errore:
            case excel::Cella::Tipo::TroppoLunga: x.kind = kzero::PersonSheetCell::Kind::Unreadable; break;
        }
        x.text = c->testo;
        return x;
    };
    const auto testo = [&](std::uint32_t riga, std::uint32_t colonna) {
        const auto c = cella(riga, colonna);
        return c && c->kind != kzero::PersonSheetCell::Kind::Unreadable ? kzero::clean_cell(c->text) : std::string();
    };
    const std::uint32_t titoli = static_cast<std::uint32_t>(pr.title_rows);
    s.has_titles = !fo.righe.empty() && fo.righe.front().numero <= titoli;
    for (std::uint32_t c = 1; c <= colonne; ++c) s.titles.emplace_back(testo(1, c), titoli >= 2 ? testo(2, c) : std::string());
    for (const excel::Riga& r : fo.righe) {
        if (r.numero <= titoli) continue;
        const bool suo = std::any_of(r.celle.begin(), r.celle.end(), [](const excel::Cella& c) {
            return c.tipo != excel::Cella::Tipo::Testo || !kzero::clean_cell(c.testo).empty();
        });
        if (!suo) continue;
        kzero::PersonSheet::Row x;
        x.number = static_cast<int>(r.numero);
        for (std::uint32_t c = 1; c <= colonne; ++c) x.cells.push_back(cella(r.numero, c));
        s.rows.push_back(std::move(x));
    }
    return s;
}

void titoli_ok(const kzero::PersonCardsRead& l, const kzero::PersonProfile& pr) {
    switch (l.fault) {
        case kzero::PersonTitleFault::None: return;
        case kzero::PersonTitleFault::NoTitles:
            throw ErroreKZero(Errore::ColonnaMancante, "Il foglio \"" + pr.sheet + "\" e' vuoto: mancano anche le righe dei titoli. Niente e' stato letto.");
        case kzero::PersonTitleFault::Missing:
            throw ErroreKZero(Errore::ColonnaMancante, "Nelle righe dei titoli del foglio \"" + pr.sheet + "\" manca la colonna \"" + l.fault_title +
                                                           "\" del profilo " + pr.code + ": forse il modello e' di un'altra versione, o il profilo "
                                                           "e' sbagliato. Niente e' stato letto.");
        case kzero::PersonTitleFault::Repeated:
            throw ErroreKZero(Errore::ColonnaMancante, "Nelle righe dei titoli del foglio \"" + pr.sheet + "\" la colonna \"" + l.fault_title +
                                                           "\" del profilo " + pr.code + " c'e' piu' di una volta: non si sa quale leggere. "
                                                           "Niente e' stato letto.");
    }
}

// --- Le scelte della lettura (--validita, --validita-scheda, --stessa-persona) ---------------------------------------------------

struct Scelte {
    kzero::PersonDateChoice file;
    std::map<std::string, kzero::PersonDateChoice> per_numero;
    std::map<std::string, std::string> stessa;
};

std::optional<kzero::PersonDateChoice> scelta_di(const std::string& v) {
    kzero::PersonDateChoice c;
    if (v == "attivazione") c.kind = kzero::PersonDateChoice::Kind::Activation;
    else if (v == "presa-in-carico") c.kind = kzero::PersonDateChoice::Kind::TakenInCharge;
    else if (const auto d = kzero::day_from_text(v)) {
        c.kind = kzero::PersonDateChoice::Kind::Date;
        c.date = *d;
    } else
        return std::nullopt;
    return c;
}

// "a=b;c=d": le voci pulite, mai vuote; la stessa chiave due volte e' un errore.
std::optional<std::map<std::string, std::string>> coppie(const std::string& t) {
    std::map<std::string, std::string> out;
    std::size_t a = 0;
    for (;;) {
        const std::size_t b = t.find(';', a);
        const std::string voce = kzero::clean_cell(t.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (!voce.empty()) {
            const std::size_t u = voce.find('=');
            if (u == std::string::npos) return std::nullopt;
            const std::string k = kzero::clean_cell(voce.substr(0, u)), v = kzero::clean_cell(voce.substr(u + 1));
            if (k.empty() || v.empty() || !out.emplace(k, v).second) return std::nullopt;
        }
        if (b == std::string::npos) break;
        a = b + 1;
    }
    return out;
}

Scelte scelte_di(const Parametri& par) {
    Scelte s;
    const std::string forme = " (attivazione, presa-in-carico, oppure una data AAAA-MM-GG). Niente e' stato letto.";
    if (!par.validita.empty()) {
        const auto c = scelta_di(par.validita);
        if (!c) throw ErroreKZero(Errore::ValiditaScrittaMale, "--validita non e' una scelta" + forme);
        s.file = *c;
    }
    if (!par.validita_schede.empty()) {
        const auto v = coppie(par.validita_schede);
        if (!v) throw ErroreKZero(Errore::ValiditaScrittaMale, "--validita-scheda: ogni voce si scrive Numero=scelta, separate da \";\", ogni "
                                                               "Numero una volta sola" + forme);
        for (const auto& [numero, valore] : *v) {
            const auto c = scelta_di(valore);
            if (!c) throw ErroreKZero(Errore::ValiditaScrittaMale, "--validita-scheda: la scelta della scheda " + numero + " non e' una scelta" + forme);
            s.per_numero[numero] = *c;
        }
    }
    if (!par.stessa_persona.empty()) {
        const auto v = coppie(par.stessa_persona);
        if (!v) throw ErroreKZero(Errore::ValoreScrittoMale, "--stessa-persona: ogni voce si scrive Numero=Numero (un'altra riga del file o una "
                                                             "scheda del pacchetto) oppure Numero=PT-000001 (una persona), separate da \";\", "
                                                             "ogni Numero una volta sola. Niente e' stato letto.");
        s.stessa = *v;
    }
    return s;
}

// K-025 (D1-bis), anche qui: ogni Numero di --validita-scheda deve essere nel file (una scelta scritta male non si perde in silenzio).
void scelte_nel_file(const Scelte& s, const kzero::PersonCardsRead& l, const kzero::PersonProfile& pr) {
    std::set<std::string> nel_file;
    for (const kzero::PersonRowRead& r : l.rows)
        if (!r.number.empty()) nel_file.insert(r.number);
    std::vector<std::string> mancano;
    for (const auto& [numero, scelta] : s.per_numero)
        if (!nel_file.count(numero)) mancano.push_back(numero);
    if (mancano.empty()) return;
    throw ErroreKZero(Errore::SchedaDellaSceltaNonNelFile,
                      std::string("--validita-scheda nomina ") + (mancano.size() == 1 ? "la scheda " : "le schede ") + elenco_testo(mancano) +
                          ", che " + (mancano.size() == 1 ? "non e'" : "non sono") + " nel foglio \"" + pr.sheet +
                          "\" del file: forse il Numero e' scritto male. Niente e' stato letto.");
}

void stessa_persona_ok(const kzero::PersonCardsMerge& m) {
    const std::string d = m.same_detail;
    switch (m.same_fault) {
        case kzero::SamePersonFault::None: return;
        case kzero::SamePersonFault::KeyNotInFile:
            throw ErroreKZero(Errore::PersonaNonAmmessa, "--stessa-persona: la scheda " + d + " (prima di \"=\") non e' nel file. Niente e' stato letto.");
        case kzero::SamePersonFault::KeyNotNew:
            throw ErroreKZero(Errore::PersonaNonAmmessa, "--stessa-persona: la scheda " + d + " c'e' gia' nel pacchetto, con la sua persona: la persona "
                                                         "di una scheda che c'e' gia' si cambia con kzero stessa-persona. Niente e' stato letto.");
        case kzero::SamePersonFault::TargetUnknown:
            throw ErroreKZero(Errore::PersonaNonAmmessa, "--stessa-persona: \"" + d + "\" (dopo \"=\") non e' una riga del file, ne' una scheda del "
                                                         "pacchetto con una persona sola, ne' una persona del pacchetto. Niente e' stato letto.");
        case kzero::SamePersonFault::TargetMerged:
            throw ErroreKZero(Errore::PersonaNonAmmessa, "--stessa-persona: la persona " + d + " e' gia' unita a un'altra persona: si scrive "
                                                         "quella. Niente e' stato letto.");
        case kzero::SamePersonFault::Cycle:
            throw ErroreKZero(Errore::PersonaNonAmmessa, "--stessa-persona: le schede rimandano l'una all'altra in giro (" + d + "): una deve "
                                                         "rimandare a una persona o a una scheda che non rimanda. Niente e' stato letto.");
    }
}

// --- Le uscite: problemi e visibilita' ----------------------------------------------------------------------------------------

struct Problema {
    std::string codice, livello, messaggio;
    int riga = 0;
};
struct Problemi {
    std::vector<Problema> elenco;
    int riservati = 0;
};

void mostra_problema(Problemi& out, const kzero::Problem& p, const Presentatore& pr, const Visibilita& v) {
    const DefinizioneControllo& d = definizione_controllo(p.check);
    if (d.rivela_problema(p) == Classe::Particolare && !v.particolari) {
        ++out.riservati;
        return;
    }
    out.elenco.push_back({d.codice, nome_livello(d.livello), pr.messaggio(p), p.where.line});
}

Json problemi_json(const Problemi& p, bool con_riga) {
    Json a = Json::array();
    for (const Problema& x : p.elenco) {
        Json y = {{"codice", x.codice}, {"livello", x.livello}, {"messaggio", x.messaggio}};
        if (con_riga) y["riga"] = x.riga > 0 ? Json(x.riga) : Json(nullptr);
        a.push_back(y);
    }
    return a;
}
std::string problemi_testo(const Problemi& p) {
    std::string t;
    for (const Problema& x : p.elenco) t += (x.livello == "errore" ? "Errore " : "Avviso ") + x.codice + ": " + x.messaggio + "\n";
    if (p.riservati)
        t += std::to_string(p.riservati) + (p.riservati == 1 ? " problema" : " problemi") + " sui dati particolari, non elencati: "
             "--includi-dati-particolari.\n";
    return t;
}
Json avvisi_json(const std::vector<accesso::AvvisoMostrato>& avvisi) {
    Json av = Json::array();
    for (const accesso::AvvisoMostrato& a : avvisi) av.push_back({{"codice", a.codice.empty() ? Json(nullptr) : Json(a.codice)}, {"messaggio", a.messaggio}});
    return av;
}
std::string cassaforte_testo(const cassaforte::Riepilogo& r, std::size_t voci, const std::vector<accesso::AvvisoMostrato>& avvisi) {
    std::string t = "Cassaforte " + r.id + ", chiusura numero " + std::to_string(r.generazione) + "; registro degli accessi: " + std::to_string(voci) +
                    (voci == 1 ? " voce.\n" : " voci.\n");
    for (const accesso::AvvisoMostrato& a : avvisi) t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    return t;
}

// I nomi e le case delle schede persona sono legati (D3): si vedono solo con i dati personali e particolari insieme.
bool nomi_visibili(const Visibilita& v) { return v.personali && v.particolari; }

const kzero::TransportedPerson* persona_in(const std::vector<kzero::TransportedPerson>& v, const kzero::Code& c) {
    for (const kzero::TransportedPerson& t : v)
        if (t.code == c) return &t;
    return nullptr;
}

// --- leggi-schede-persona: il calcolo e l'uscita ------------------------------------------------------------------------------

struct Lettura_ {
    kzero::PersonCardsRead letto;
    kzero::PersonCardsMerge confronto;
    Lettura nuova;
    std::string committente, azienda;
};

Lettura_ calcola_lettura(const Lettura& vecchia, const Parametri& par, const kzero::PersonSheet& foglio, const Scelte& s, const std::string& cartella) {
    pacchetto_pronto(vecchia, cartella, par.utente);
    const kzero::PersonProfile& pr = profilo_di(vecchia, par.profilo);
    const kzero::Index idx(vecchia.pacchetto);
    const kzero::Contract& ct = contratto_di(idx, par.contratto, &pr);
    Lettura_ c;
    c.committente = pr.client.code;
    c.azienda = ct.company.code;
    c.letto = kzero::read_person_cards(foglio, pr, vecchia.pacchetto, c.azienda);
    titoli_ok(c.letto, pr);
    kzero::PersonReading r;
    r.contract = par.contratto;
    r.company = c.azienda;
    r.client = pr.client.code;
    r.profile = pr.code;
    r.taken = *par.data_sblocco;
    r.reference = par.riferimento;
    r.user = par.utente;
    r.file_choice = s.file;
    r.by_number = s.per_numero;
    r.same_person = s.stessa;
    c.confronto = kzero::merge_person_cards(vecchia.pacchetto, r, c.letto);
    stessa_persona_ok(c.confronto);
    Stato st = stato_di(vecchia.pacchetto);
    st.schede = c.confronto.cards;
    st.persone = c.confronto.persons;
    st.persone_ultimo = c.confronto.persons_last;
    st.schede_ultimo = c.confronto.cards_last;
    st.ricordati = c.confronto.remembered_places;
    c.nuova = pacchetto_nuovo(vecchia, st);
    return c;
}

std::string nota_lettura(const Lettura_& c) {
    std::map<std::string, int> conti;
    for (const kzero::PersonCardOutcome& o : c.confronto.outcomes) ++conti[nome_esito(o.kind)];
    int nuove = 0;
    for (const kzero::PersonCardOutcome& o : c.confronto.outcomes) nuove += o.new_person ? 1 : 0;
    std::string t;
    for (const auto& [k, n] : conti) t += (t.empty() ? "" : ", ") + k + " " + std::to_string(n);
    if (nuove) t += ", persone nuove " + std::to_string(nuove);
    return t.empty() ? std::string("nessuna scheda") : t;
}

Risultato uscita_lettura(const DefinizioneComando& comando, const Parametri& par, const Lettura_& c, const std::string& impronta, bool scritto,
                         const cassaforte::Riepilogo& r, std::size_t voci, const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Visibilita v{par.includi_dati_personali, par.includi_dati_particolari};
    const bool nomi = nomi_visibili(v);
    const Presentatore pr(&c.nuova.pacchetto, &c.nuova.versioni, v);
    Problemi problemi;
    for (const kzero::Problem& p : c.confronto.problems) mostra_problema(problemi, p, pr, v);
    // K-032: gli orari provvisori del committente fuori dalla finestra (K-CTR-219 variante 1 e K-CTR-221) delle schede scritte da questa
    // lettura, nei giorni senza una scelta della ditta: avvisi. La lettura non rifiuta mai un orario del committente. K-033: anche
    // l'indirizzo della versione scritta diverso da quello della casa della persona (K-CTR-232): la lettura non cambia mai la casa.
    {
        std::set<kzero::Code> scritte;
        std::set<std::pair<kzero::Code, long long>> versioni_scritte;   // K-CTR-232: solo la versione scritta, non quelle di prima
        for (const kzero::PersonCardOutcome& o : c.confronto.outcomes)
            if (o.kind == kzero::PersonCardOutcome::Kind::New || o.kind == kzero::PersonCardOutcome::Kind::NewVersion) {
                scritte.insert(o.card);
                versioni_scritte.insert({o.card, o.version});
            }
        std::vector<kzero::Problem> finestre;
        if (!scritte.empty()) {
            const kzero::Index idx(c.nuova.pacchetto);
            kzero::check_center_windows(c.nuova.pacchetto, idx, finestre);
            kzero::check_person_homes(c.nuova.pacchetto, idx, finestre);
        }
        for (const kzero::Problem& p : finestre) {
            if (!(p.check == kzero::Check::WindowOutsideHard && p.variant == 1) && p.check != kzero::Check::WindowClientOutsideRule &&
                p.check != kzero::Check::HomeAddressDiffers)
                continue;
            bool sua = false;
            for (const kzero::Param& x : p.params) sua = sua || (x.name == "scheda" && scritte.count(x.text));
            if (sua && p.check == kzero::Check::HomeAddressDiffers) {
                kzero::Code scheda;
                long long versione = 0;
                for (const kzero::Param& x : p.params) {
                    if (x.name == "scheda") scheda = x.text;
                    if (x.name == "versione") versione = x.number;
                }
                sua = versioni_scritte.count({scheda, versione}) > 0;
            }
            if (sua) mostra_problema(problemi, p, pr, v);
        }
    }
    std::map<std::string, int> conti;
    int persone_nuove = 0;
    for (const kzero::PersonCardOutcome& o : c.confronto.outcomes) {
        ++conti[nome_esito(o.kind)];
        persone_nuove += o.new_person ? 1 : 0;
    }
    const auto conto = [&](const char* k) { return conti.count(k) ? conti.at(k) : 0; };
    const auto versione_di = [&](const kzero::PersonCardOutcome& o) -> const kzero::PersonCardVersion* {
        for (const kzero::PersonCard& s : c.confronto.cards)
            if (s.code == o.card)
                for (const kzero::PersonCardVersion& x : s.versions)
                    if (x.number == o.version) return &x;
        return nullptr;
    };
    const auto nome_di = [&](const kzero::Code& persona) -> std::string {
        const kzero::TransportedPerson* t = persona_in(c.confronto.persons, persona);
        return nomi && t ? t->name : std::string();
    };
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["pacchetto"] = {{"codice", c.nuova.pacchetto.manifest.code}, {"nome", c.nuova.pacchetto.manifest.name}};
        j["profilo"] = par.profilo;
        j["committente"] = c.committente;
        j["contratto"] = par.contratto;
        j["azienda"] = c.azienda;
        j["presa_in_carico"] = kzero::text_from_day(*par.data_sblocco);
        j["riferimento"] = par.riferimento;
        j["impronta"] = impronta;
        j["scritto"] = scritto;
        j["righe"] = static_cast<int>(c.letto.rows.size());
        j["conteggi"] = {{"nuove", conto("nuova")}, {"versioni_nuove", conto("versione_nuova")}, {"uguali", conto("uguale")},
                         {"a_mano_restano", conto("a_mano_resta")}, {"ferme", conto("ferma")}, {"persone_nuove", persone_nuove}};
        Json schede = Json::array();
        for (const kzero::PersonCardOutcome& o : c.confronto.outcomes) {
            const kzero::PersonCardVersion* ver = versione_di(o);
            const bool ferma = o.kind == kzero::PersonCardOutcome::Kind::Stopped;
            const bool scritta = o.kind == kzero::PersonCardOutcome::Kind::New || o.kind == kzero::PersonCardOutcome::Kind::NewVersion;
            const std::string nome = ferma || o.person.empty() ? std::string() : nome_di(o.person);
            schede.push_back({{"riga", o.row}, {"numero", o.number.empty() ? Json(nullptr) : Json(o.number)}, {"esito", nome_esito(o.kind)},
                              {"codice", o.card.empty() ? Json(nullptr) : Json(o.card)}, {"versione", o.version ? Json(o.version) : Json(nullptr)},
                              {"dal", ferma ? Json(nullptr) : Json(kzero::text_from_day(o.valid.from))},
                              {"al", ferma ? Json(nullptr) : Json(kzero::text_from_day(o.valid.to))},
                              {"persona", o.person.empty() ? Json(nullptr) : Json(o.person)}, {"persona_nuova", o.new_person},
                              {"nome", nome.empty() ? Json(nullptr) : Json(nome)},
                              {"verso", ver ? Json(nome_verso(ver->content.direction)) : Json(nullptr)},
                              {"chi", ver ? chi_json(ver->content.who) : Json(nullptr)},
                              {"scelta", scritta && ver ? Json{{"modo", nome_modo(ver->mode)}, {"da", nome_da(ver->from)}} : Json(nullptr)},
                              {"cosa_cambia", o.changes}, {"versioni_tolte", o.removed}, {"scelta_scheda_non_usata", o.choice_unused}});
        }
        j["schede"] = schede;
        j["luoghi_ricordati"] = c.confronto.remembered_now;   // K-040: solo codici, con qualunque permesso
        j["problemi"] = problemi_json(problemi, true);
        j["problemi_riservati"] = problemi.riservati;
        j["nomi_mostrati"] = nomi;
        j["avvisi"] = avvisi_json(avvisi);
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t = scritto ? "" : "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    t += "Schede persona del file (profilo " + par.profilo + ", committente " + c.committente + ", contratto " + par.contratto + ", presa in carico " +
         kzero::text_from_day(*par.data_sblocco) + "): " + std::to_string(c.letto.rows.size()) +
         (c.letto.rows.size() == 1 ? " riga letta.\n" : " righe lette.\n");
    t += "Nuove " + std::to_string(conto("nuova")) + ", versioni nuove " + std::to_string(conto("versione_nuova")) + ", uguali " +
         std::to_string(conto("uguale")) + ", modifiche a mano che restano " + std::to_string(conto("a_mano_resta")) + ", ferme " +
         std::to_string(conto("ferma")) + "; persone nuove " + std::to_string(persone_nuove) + ".\n";
    for (const kzero::PersonCardOutcome& o : c.confronto.outcomes) {
        t += "Riga " + std::to_string(o.row) + (o.number.empty() ? "" : ", Numero " + o.number) + ": ";
        if (o.kind == kzero::PersonCardOutcome::Kind::Stopped) {
            t += "ferma (il perche' qui sotto).\n";
            continue;
        }
        const kzero::PersonCardVersion* ver = versione_di(o);
        const std::string nome = nome_di(o.person);
        switch (o.kind) {
            case kzero::PersonCardOutcome::Kind::New: t += "nuova, " + o.card; break;
            case kzero::PersonCardOutcome::Kind::NewVersion: t += "versione nuova di " + o.card; break;
            case kzero::PersonCardOutcome::Kind::Same: t += "uguale a " + o.card; break;
            case kzero::PersonCardOutcome::Kind::ManualKept: t += "resta la modifica a mano di " + o.card; break;
            case kzero::PersonCardOutcome::Kind::Stopped: break;
        }
        t += " versione " + std::to_string(o.version) + ", dal " + kzero::text_from_day(o.valid.from) + " al " + kzero::text_from_day(o.valid.to);
        if (ver) t += ", " + std::string(nome_verso(ver->content.direction));
        t += ", persona " + o.person + (o.new_person ? " (nuova)" : "") + (nome.empty() ? "" : " (" + nome + ")");
        if (ver) t += ". Chi fa i viaggi: " + chi_testo(ver->content.who);
        if (!o.changes.empty()) t += ". Cambia: " + elenco_testo(o.changes);
        if (!o.removed.empty()) t += ". Versioni tolte: " + numeri_testo(o.removed);
        if (o.choice_unused) t += ". La scelta --validita-scheda non serviva";
        t += ".\n";
    }
    t += ricordati_testo(c.confronto.remembered_now);
    t += problemi_testo(problemi);
    if (!nomi) t += "I nomi delle persone non sono mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme.\n";
    t += cassaforte_testo(r, voci, avvisi);
    return {t, 0};
}

// --- I comandi a mano: il calcolo -------------------------------------------------------------------------------------------

enum class Azione {
    Nuova, Cambia, Togli, Stessa, Diverse, CambiaPersona, Orario, OrarioTolto, ChiFa, ChiFaTolto, Sospendi, SospensioneTolta, Consegna, ConsegnaTolta,
    Deroga, DerogaTolta,   // K-032
    // K-033
    Casa, Indirizzo, IndirizzoVisto, IndirizzoVistoTolto, Punto, PuntoCompletato, PuntoTolto, PuntoAccorciato, ConsegnaAccorciata,
    // K-034
    Legame, LegameTolto, LegameAccorciato, LegamiConfermati,
    // K-037
    OrarioVisto, OrarioVistoTolto
};
const char* nome_azione(Azione a) {
    switch (a) {
        case Azione::Nuova: return "nuova";
        case Azione::Cambia: return "cambia";
        case Azione::Togli: return "togli";
        case Azione::Stessa: return "stessa_persona";
        case Azione::Diverse: return "persone_diverse";
        case Azione::CambiaPersona: return "cambia_persona";
        case Azione::Orario: return "orario";
        case Azione::OrarioTolto: return "orario_tolto";
        case Azione::ChiFa: return "chi_fa";
        case Azione::ChiFaTolto: return "chi_fa_tolto";
        case Azione::Sospendi: return "sospensione";
        case Azione::SospensioneTolta: return "sospensione_tolta";
        case Azione::Consegna: return "consegna";
        case Azione::ConsegnaTolta: return "consegna_tolta";
        case Azione::Deroga: return "deroga";
        case Azione::DerogaTolta: return "deroga_tolta";
        case Azione::Casa: return "casa";
        case Azione::Indirizzo: return "indirizzo";
        case Azione::IndirizzoVisto: return "indirizzo_visto";
        case Azione::IndirizzoVistoTolto: return "indirizzo_visto_tolto";
        case Azione::Punto: return "punto";
        case Azione::PuntoCompletato: return "punto_completato";
        case Azione::PuntoTolto: return "punto_tolto";
        case Azione::PuntoAccorciato: return "punto_accorciato";
        case Azione::ConsegnaAccorciata: return "consegna_accorciata";
        case Azione::Legame: return "legame";
        case Azione::LegameTolto: return "legame_tolto";
        case Azione::LegameAccorciato: return "legame_accorciato";
        case Azione::LegamiConfermati: return "legami_confermati";
        case Azione::OrarioVisto: return "orario_visto";
        case Azione::OrarioVistoTolto: return "orario_visto_tolto";
    }
    return "?";
}

// K-032: la finestra sui viaggi di una scelta d'orario (dal --dal alla fine della versione in vigore; i viaggi che si fanno, nostri o da
// decidere, come kzero controlla). Fuori dalla regola e' un fatto comune (orari e finestre sono comuni); coperti da una deroga e dopo la fine
// della deroga sono dati particolari.
struct FinestraScelta {
    int viaggi = 0, dentro = 0, coperti = 0, non_controllabili = 0, solo_regola = 0;
    std::string regola;   // la finestra del primo viaggio controllato (testo comune)
    std::string perche;   // il motivo del primo viaggio non controllabile
};

struct GiornoScelto {
    kzero::Weekday giorno = kzero::Weekday::Monday;
    std::optional<kzero::Minutes> committente;
    std::optional<kzero::PersonTimeState> stato;
    std::optional<kzero::Minutes> orario;
    std::optional<kzero::PersonWho> chi;
    std::optional<FinestraScelta> finestra;   // K-032: con l'orario della ditta (confermato o cambiato)
};

// K-034: una voce del legame scritta, con i giorni in cui ogni regola vale (dal suo dal alla fine della voce e della scheda persona).
struct GiorniRegola {
    int validi = 0, da_completare = 0, non_validi = 0;
    std::optional<kzero::Day> primo, primo_non_valido;
    std::string perche;   // il motivo del primo giorno non valido (testo comune)
    // K-038: con il completamento scritto, dei giorni da completare: con la catena che vale, con la scheda B che non vale (il primo e
    // perche'), con la scheda B che passa prima della A (K-CTR-246).
    int catena = 0, b_non_valida = 0, b_prima = 0;
    std::optional<kzero::Day> primo_b_non_valido;
    std::string perche_b;
};
struct RegolaScritta {
    kzero::PersonLinkRule regola;
    kzero::Code scheda_servizio;   // il codice del registro (la regola ha l'ID)
    kzero::Code scheda_b;          // K-038: il codice della scheda B nel registro (se c'e')
    GiorniRegola giorni;
    bool come_prima = false;       // K-038: copiata com'era dalla voce in vigore (il completamento con kzero conferma-legami): non si controlla
};
struct LegameScritto {
    kzero::Code scheda;            // la scheda persona
    kzero::Day dal = 0;
    bool nessuno = false;
    std::vector<RegolaScritta> regole;
    std::vector<kzero::Day> sostituite;   // i dal delle voci sostituite
};

// K-037: il visto sull'ora scritto o tolto. Tutto comune tranne il motivo (dentro seen, particolare).
struct VistoOra {
    kzero::PersonTimeSeen seen;
    std::optional<kzero::Day> primo;   // scritto: il primo giorno valido, da cui vengono le ore
    bool fuori_orario_centro = false;   // scritto: l'ora della scheda e' fuori dall'orario del centro quel giorno (K-CTR-219 resta)
    std::optional<bool> sulla_b;        // K-039, scritto: le ore vengono dalla scheda B della catena (il visto non lo scrive: D4)
};

struct Uscita {
    Azione azione = Azione::Nuova;
    kzero::Code scheda, persona, altra;
    int versione = 0;
    std::optional<kzero::DateRange> valida;
    bool persona_nuova = false;
    std::vector<std::string> cosa;
    std::vector<int> tolte;
    bool scheda_via = false;
    int ripresa = 0;
    kzero::Day ripresa_al = 0;
    std::vector<kzero::Code> spostate;   // stessa persona: le schede passate all'altra
    int sospensioni_via = 0;             // scheda tolta del tutto: le sue sospensioni
    int deroghe_via = 0;                 // e le sue deroghe (K-032; dato particolare)
    std::vector<GiornoScelto> giorni;
    std::optional<kzero::PersonSuspension> sospensione;
    std::optional<kzero::DeliveryException> consegna;
    std::optional<kzero::PersonDerogation> deroga;   // K-032 (dato particolare)
    int deroga_viaggi = 0;                           // i viaggi del periodo della deroga nei suoi giorni (comune)
    // K-033
    std::optional<kzero::PersonHome> casa;     // la voce scritta (kzero casa-persona)
    int case_sostituite = 0;                   // le voci con un dal uguale o dopo, sostituite
    kzero::Code luogo;                         // la casa corretta, la casa nuova o il luogo nuovo di un punto (vuoto: nessuno)
    bool luogo_nuovo = false;                  // un luogo privato porta a porta nuovo in luoghi.json
    bool luogo_tolto = false;                  // K-034 (E1): il luogo privato del punto tolto tolto anche da luoghi.json (falso: resta, legato)
    std::vector<std::string> campi;           // i campi dell'indirizzo scritti (solo i nomi)
    std::vector<kzero::Code> case_viste;       // kzero indirizzo-visto: le case segnate (o tolte)
    std::optional<kzero::PersonPoint> punto;   // il punto scritto, completato, tolto o accorciato
    std::optional<kzero::Day> al_prima;        // accorciamento: la fine di prima
    // K-034: il legame (tutto comune: codici, giorni, date)
    std::vector<LegameScritto> legami;           // le voci scritte (una per scheda persona; conferma-legami: piu' schede)
    std::optional<kzero::Day> legame_dal;        // tolta o accorciata: il dal della voce
    std::optional<kzero::Day> legame_vale_dal;   // tolta: la voce che vale dal suo dal (nessuna: da li' nessun legame)
    bool legame_vale_nessuno = false;            // ... ed e' una voce "nessuno"
    std::optional<kzero::Day> legame_al;         // accorciata: l'ultimo giorno nuovo
    std::optional<kzero::Day> legame_al_prima;   // accorciata: l'ultimo giorno di prima (nessuno: senza fine)
    std::optional<kzero::Day> legame_dopo;       // accorciata: il dal della voce dopo che conta, se c'e'
    int legami_via = 0;                          // scheda tolta del tutto: le voci dei suoi legami (cambio 11 dell'arbitro)
    std::vector<kzero::Code> ricordati;          // K-040: i luoghi ricordati da questo comando (versioni e legami che se ne vanno)
    bool luogo_ricordato = false;                // K-040: il luogo (punto-persona) e' tra i luoghi ricordati
    std::optional<VistoOra> visto_ora;           // K-037
    std::set<kzero::Code> toccati;       // per gli avvisi
};

struct Calcolo {
    Uscita u;
    Lettura nuova;
    std::string nota;
};

[[noreturn]] void errore_righe(const kzero::PersonLines& x) {
    const std::string riga = x.line > 0 ? "riga " + std::to_string(x.line) + ": " : "";
    std::string m;
    switch (x.fault) {
        case kzero::PersonLinesFault::UnknownField: m = "\"" + x.field + "\" non e' tra i valori che il comando legge"; break;
        case kzero::PersonLinesFault::RepeatedField: m = "\"" + x.field + "\" e' scritto due volte (o un giorno insieme a \"tutti\")"; break;
        case kzero::PersonLinesFault::BadValue: m = "il valore di \"" + x.field + "\" e' scritto male (docs/formato-dati.md, \"Schede persona\")"; break;
        case kzero::PersonLinesFault::None: break;
    }
    throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, " + riga + m + ". Niente e' cambiato.");
}

kzero::PersonLines righe_lette(const std::vector<std::string>& righe, kzero::PersonLinesMode modo) {
    kzero::PersonLines l = kzero::parse_person_lines(righe, modo);
    if (l.fault != kzero::PersonLinesFault::None) errore_righe(l);
    return l;
}

// Le frasi di un rifiuto senza il dato protetto (rifiuti.hpp, K-046): i dati di un'eccezione alla consegna, di una deroga, del documento di un punto e
// dell'accompagnatore sono particolari.
const char* kDoveSchedePersona = "kzero schede-persona";
std::string non_si_vede(const std::string& cosa) { return non_mostrato(Protetto::Particolare, cosa, kDoveSchedePersona); }

// vista: le classi chieste; accompagnatore_scritto: la riga "accompagnatore" e' nell'ingresso di questo comando.
std::string spiegazione_modifica(const kzero::PersonEdit& e, const Visibilita& vista, bool accompagnatore_scritto) {
    switch (e.fault) {
        case kzero::PersonEditFault::PeriodMissing: return "una scheda nuova vuole \"dal\" e \"al\" (il periodo del committente)";
        case kzero::PersonEditFault::PeriodReversed: return "\"al\" e' prima di \"dal\"";
        case kzero::PersonEditFault::PeriodOutsideYear: return "il periodo e' fuori dagli anni della scheda";
        case kzero::PersonEditFault::SidesMissing: return "una scheda nuova vuole \"partenza\" e \"arrivo\" (casa, oppure il codice di un luogo)";
        case kzero::PersonEditFault::SidesBad: return "la casa deve stare da un lato solo: nella partenza (andata) o nell'arrivo (ritorno)";
        case kzero::PersonEditFault::DirectionDiffers:
            return "il verso scritto non e' quello dei lati (la casa nella partenza e' l'andata, nell'arrivo il ritorno)";
        case kzero::PersonEditFault::DirectionChanged: return "il verso di una scheda non si cambia: l'altro verso e' un'altra scheda (kzero nuova-scheda-persona)";
        case kzero::PersonEditFault::PlaceUnknown: return "il luogo " + e.detail + " non c'e' nel pacchetto (luoghi.json)";
        case kzero::PersonEditFault::CompanyUnknown: return "l'azienda " + e.detail + " non c'e' nel pacchetto (aziende.json)";
        case kzero::PersonEditFault::CompanyOurs: return e.detail + " e' la nostra ditta: si scrive \"fa: nostra\"";
        case kzero::PersonEditFault::EscortByAlone:
            return "\"accompagnatore di\" vuole l'accompagnatore (\"accompagnatore: si\")" +
                   (accompagnatore_scritto || si_vede(vista, Protetto::Particolare) ? std::string(": sulla scheda non c'e'")
                                                                                   : non_si_vede("se la scheda ce l'ha"));
        case kzero::PersonEditFault::NoDays: return "la scheda non avrebbe nessun giorno con un'ora";
        case kzero::PersonEditFault::Unchanged: return "niente cambia rispetto alla versione da cui si parte";
        case kzero::PersonEditFault::None: break;
    }
    return std::string();
}

kzero::PersonCard* scheda_in(Stato& st, const std::string& codice) {
    for (kzero::PersonCard& c : st.schede)
        if (c.code == codice) return &c;
    throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "La scheda persona '" + codice + "' non c'e' nel pacchetto (schede_persona.json).");
}
kzero::TransportedPerson* persona_viva(Stato& st, const std::string& codice, Errore errore, const std::string& dopo) {
    for (kzero::TransportedPerson& t : st.persone)
        if (t.code == codice) {
            if (t.merged_into)
                throw ErroreKZero(errore, "La persona " + codice + " e' unita alla persona " + *t.merged_into + " (stessa persona): si scrive quella. " + dopo);
            return &t;
        }
    throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "La persona '" + codice + "' non c'e' nel pacchetto (schede_persona.json).");
}

const kzero::PersonProfile* profilo_della(const kzero::Package& p, const kzero::PersonCard& c) {
    if (c.profile.code.empty()) return nullptr;
    for (const kzero::PersonProfile& x : p.person_profiles)
        if (x.code == c.profile.code) return &x;
    return nullptr;
}

kzero::PersonCardVersion versione_a_mano(const kzero::PersonCardContent& k, kzero::DateRange valida, bool con_data, const Parametri& par) {
    kzero::PersonCardVersion v;
    v.valid = valida;
    v.taken = *par.data_sblocco;
    v.reference = par.riferimento;
    v.user = par.utente;
    v.origin = kzero::PersonVersionOrigin::Manual;
    v.mode = con_data ? kzero::ChoiceMode::Date : kzero::ChoiceMode::Activation;
    v.from = con_data ? kzero::ChoiceFrom::Card : kzero::ChoiceFrom::None;
    v.content = k;
    return v;
}

void dal_nel_periodo(kzero::Day dal, const kzero::PersonCardContent& k) {
    if (dal < k.period.from || dal > k.period.to)
        throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "--dal (" + kzero::text_from_day(dal) + ") e' fuori dal periodo della scheda (dal " +
                                                               kzero::text_from_day(k.period.from) + " al " + kzero::text_from_day(k.period.to) +
                                                               "). Niente e' cambiato.");
}

// I giorni di una scelta: quelli scritti, o tutti quelli della versione ("tutti"); ognuno deve essere nella versione.
std::vector<kzero::PersonDayLine> giorni_della_scelta(const kzero::PersonLines& l, const kzero::PersonCardVersion& v, const kzero::PersonCard& c,
                                                      kzero::Day dal) {
    std::vector<kzero::PersonDayLine> out;
    for (const kzero::PersonDayLine& d : l.days) {
        if (!d.all) {
            if (!v.content.has_day(d.day))
                throw ErroreKZero(Errore::SceltaViaggioNonAmmessa, "La scheda " + c.code + " (versione " + std::to_string(v.number) + ", che vale il " +
                                                                       kzero::text_from_day(dal) + ") non ha viaggi il " + giorno_testo(d.day) +
                                                                       ". Niente e' cambiato.");
            out.push_back(d);
            continue;
        }
        for (const kzero::PersonDayTimes& t : v.content.days) {
            kzero::PersonDayLine x = d;
            x.all = false;
            x.day = t.day;
            out.push_back(x);
        }
    }
    if (out.empty())
        throw ErroreKZero(Errore::SceltaViaggioNonAmmessa, "Nessun giorno scritto sull'ingresso (es. \"lunedi: confermato\", \"tutti: nostra\"). "
                                                           "Niente e' cambiato.");
    return out;
}

// --- K-032: le finestre dei centri nei comandi a mano --------------------------------------------------------------------------

std::string ora_testo(kzero::Minutes m) { return kzero::text_from_minutes(m); }

std::string intervallo_testo(const kzero::MinuteRange& r) {
    if (r.from && r.to) return ora_testo(*r.from) + "-" + ora_testo(*r.to);
    if (r.to) return "fino alle " + ora_testo(*r.to);
    if (r.from) return "dalle " + ora_testo(*r.from);
    return "a qualunque ora";
}

std::string non_controllabile_testo(kzero::WindowUncheckable u) {
    switch (u) {
        case kzero::WindowUncheckable::NotInstitute: return "il luogo che conta non e' una scuola o un centro, o non e' riconosciuto";
        case kzero::WindowUncheckable::ManyInstitutes: return "nel luogo che conta ci sono piu' scuole o centri";
        case kzero::WindowUncheckable::NoTimetable: return "la scuola o il centro non ha un orario per quel giorno (o ne ha due)";
        case kzero::WindowUncheckable::TherapyNoTimetable:
            return "il centro non ha un orario per quel giorno: l'orario del centro non si controlla, l'appuntamento si'";
        case kzero::WindowUncheckable::None: break;
    }
    return std::string();
}

// La finestra di un giorno in italiano: l'orario del centro (il bordo duro), la regola e da dove viene, gli accordi, gli orari autorizzati,
// il bordo della ditta. Dati comuni (orari dei centri, regolamenti, aziende).
std::string regola_testo(const kzero::TripWindow& w) {
    const bool andata = w.direction == kzero::Direction::Outbound;
    const std::string chi = w.institute ? std::string(w.center ? "del centro " : "della scuola ") + w.institute->code : std::string();
    std::vector<std::string> parti;
    if (w.hard) parti.push_back("orario " + chi + " " + intervallo_testo(*w.hard));
    switch (w.rule_kind) {
        case kzero::WindowRuleKind::FixedTime:
            parti.push_back(andata ? "orario fisso: arrivo non dopo l'appuntamento delle " + ora_testo(*w.appointment)
                                   : "orario fisso: partenza non prima della fine della seduta, alle " + ora_testo(*w.appointment));
            break;
        case kzero::WindowRuleKind::Window: {
            std::string r = "regola " + intervallo_testo(*w.rule) + " (finestra_centri del regolamento " + w.regulation->code + ")";
            if (w.agreed->from != w.rule->from || w.agreed->to != w.rule->to) r += ", con gli accordi " + chi + " " + intervallo_testo(*w.agreed);
            parti.push_back(r);
            break;
        }
        case kzero::WindowRuleKind::Waits: {
            std::string r = *w.wait_source == kzero::WaitSource::Agreed ? "attesa concordata " + chi + ": " + intervallo_testo(*w.rule)
                                                                         : "attesa del regolamento " + w.regulation->code + ": " + intervallo_testo(*w.rule);
            if (w.agreed->to != w.rule->to) r += ", con l'arrivo entro " + intervallo_testo(*w.agreed);
            parti.push_back(r);
            break;
        }
        case kzero::WindowRuleKind::Missing:
            parti.push_back(w.center ? "nessuna regola per il centro (K-CTR-224): vale solo il suo orario" : "nessuna attesa per la scuola: nessuna regola");
            break;
    }
    if (!w.authorized.empty()) {
        std::vector<std::string> a;
        for (kzero::Minutes m : w.authorized) a.push_back(ora_testo(m));
        parti.push_back(std::string("orari autorizzati ") + (andata ? "all'arrivo " : "alla partenza ") + elenco_testo(a));
    }
    const std::optional<int> anticipo = w.company_entry ? w.company_entry->lead_min : std::nullopt;
    if (w.company) parti.push_back("bordo della ditta " + intervallo_testo(*w.company) + (anticipo ? " (anticipo " + std::to_string(*anticipo) + " minuti)" : ""));
    else if (anticipo)
        parti.push_back("anticipo della ditta " + std::to_string(*anticipo) + " minuti (al ritorno si scrive soltanto: non si controlla)");
    std::string t;
    for (const std::string& x : parti) t += (t.empty() ? "" : "; ") + x;
    return t;
}

// Il primo giorno d >= da con quel giorno della settimana.
kzero::Day primo_giorno(kzero::Day da, kzero::Weekday w) {
    kzero::Day d = da;
    while (kzero::weekday_of(d) != w) ++d;
    return d;
}

// kzero orario-persona: la finestra sui viaggi delle scelte (dal --dal alla fine della versione in vigore quel giorno, D11; le versioni dopo
// le giudica kzero controlla). Fuori dall'orario del centro, o fuori dalla regola (o dal bordo della ditta) senza una deroga valida quel
// giorno: K-ERR-071, niente cambia. Una deroga finita prima non basta (P10): il messaggio la ricorda, perche' si rinnovi.
// La deroga scaduta (K-CTR-220 v1) nasce solo dopo (una scelta tolta, una versione nuova della scheda): la dice kzero controlla.
void finestra_delle_scelte(const kzero::Package& p, const kzero::Index& idx, const kzero::PersonCard& s, kzero::Day dal, std::vector<GiornoScelto>& giorni,
                           const Visibilita& vista) {
    struct Fuori {
        kzero::Minutes ora = 0;
        kzero::Day primo = 0;
        int viaggi = 0;
        std::string regola;
        const kzero::PersonDerogation* finita = nullptr;   // una deroga che ammetteva l'orario, finita prima (la piu' recente)
        bool solo_ditta = true;                            // dentro la regola in tutti quei viaggi: fuori solo dal bordo della ditta
    };
    std::vector<std::pair<kzero::Weekday, Fuori>> duro, regola;
    const kzero::PersonCardVersion* in_vigore = kzero::person_version_on(s, dal);
    const kzero::Day fine = in_vigore ? in_vigore->valid.to : dal - 1;
    for (GiornoScelto& g : giorni) {
        if (!g.stato || *g.stato == kzero::PersonTimeState::Provisional) continue;
        FinestraScelta f;
        Fuori fuori_duro, fuori_regola;
        for (kzero::Day d = primo_giorno(dal, g.giorno); d <= fine; d += 7) {
            const std::optional<kzero::PersonTripDay> t = kzero::person_trip(p, idx, s, d);
            if (!t || !t->runs() || t->who.who == kzero::TripWho::Other || !t->time_choice || t->time_choice->from != dal || !t->company_time) continue;
            const kzero::TripWindow w = kzero::trip_window(idx, s, *t->version, d);
            const kzero::TimeJudgment j = kzero::judge_company_time(p, s, w, d, *t->company_time);
            ++f.viaggi;
            if (w.uncheckable == kzero::WindowUncheckable::TherapyNoTimetable) {
                ++f.solo_regola;
                if (f.perche.empty()) f.perche = non_controllabile_testo(w.uncheckable);
            }
            if (j.verdict == kzero::TimeVerdict::Uncheckable) {
                ++f.non_controllabili;
                if (f.perche.empty()) f.perche = non_controllabile_testo(w.uncheckable);
                continue;
            }
            if (f.regola.empty()) f.regola = regola_testo(w);
            Fuori* x = nullptr;
            switch (j.verdict) {
                case kzero::TimeVerdict::Inside: ++f.dentro; break;
                case kzero::TimeVerdict::Derogated: ++f.coperti; break;
                case kzero::TimeVerdict::OutsideRule:
                    // Una deroga finita prima non ammette l'orario (P10: solo una deroga valida quel giorno): si rinnova.
                    x = &fuori_regola;
                    x->solo_ditta = x->solo_ditta && w.in_rule(*t->company_time);
                    if (j.derogation && (!x->finita || j.derogation->range.to > x->finita->range.to)) x->finita = j.derogation;
                    break;
                case kzero::TimeVerdict::OutsideHard: x = &fuori_duro; break;
                case kzero::TimeVerdict::Uncheckable: break;
            }
            if (!x) continue;
            if (!x->viaggi) {
                x->primo = d;
                x->ora = *t->company_time;
                x->regola = regola_testo(w);
            }
            ++x->viaggi;
        }
        if (fuori_duro.viaggi) duro.push_back({g.giorno, fuori_duro});
        if (fuori_regola.viaggi) regola.push_back({g.giorno, fuori_regola});
        g.finestra = f;
    }
    if (duro.empty() && regola.empty()) return;
    std::string m = "L'orario della ditta esce dalla finestra";
    const auto quanti = [](const Fuori& x) {
        return " (dal " + kzero::text_from_day(x.primo) + ", " + std::to_string(x.viaggi) + (x.viaggi == 1 ? " viaggio" : " viaggi") + ")";
    };
    for (const auto& [giorno, x] : duro)
        m += "; " + giorno_testo(giorno) + ", " + ora_testo(x.ora) + ": fuori dall'orario del centro" + quanti(x) + ", che nessuna deroga supera [" +
             x.regola + "]";
    for (const auto& [giorno, x] : regola)
        m += "; " + giorno_testo(giorno) + ", " + ora_testo(x.ora) + (x.solo_ditta ? ": fuori dal bordo della ditta" : ": fuori dalla regola") + quanti(x) +
             ", senza una deroga della scheda che lo ammetta: prima la deroga (kzero deroga-persona" +
             (x.finita && si_vede(vista, Protetto::Particolare) ? std::string(", o una nuova dopo quella finita il ") + kzero::text_from_day(x.finita->range.to)
                                                                : std::string()) + ") [" + x.regola + "]";
    // La stessa frase che una deroga finita ci sia o no: le deroghe sono sempre riservate nella stessa forma (K-035).
    if (!regola.empty() && !si_vede(vista, Protetto::Particolare)) m += non_si_vede("se una deroga lo ammetteva prima");
    throw ErroreKZero(Errore::OrarioFuoriFinestra, m + ". Niente e' cambiato.");
}

// --- K-034: il legame persona -> scheda servizio ------------------------------------------------------------------------------

std::string lato_breve(const kzero::PersonSide& s) {
    switch (s.kind) {
        case kzero::PersonSideKind::Home: return "casa";
        case kzero::PersonSideKind::Place: return s.place;
        case kzero::PersonSideKind::Text: return "un testo non riconosciuto";
    }
    return "?";
}

// Perche' il legame non vale quel giorno (testo comune: solo codici).
std::string perche_non_vale(const kzero::LinkDay& ld) {
    const kzero::PersonCardVersion* v = ld.version;
    switch (ld.fault) {
        case kzero::LinkFault::NotInRegister: return "la scheda servizio non c'e' nel registro delle schede";
        case kzero::LinkFault::OtherClientOrCompany: return "la scheda servizio e' di un altro committente o di un'altra azienda";
        case kzero::LinkFault::NoVersion: return "la scheda servizio non ha una versione in vigore";
        case kzero::LinkFault::Replaced:
            return "la scheda del committente e' sostituita dalla scheda della ditta " + (ld.replaced_by ? ld.replaced_by->code : std::string("?"));
        case kzero::LinkFault::CompanyCardOut: return "la scheda della ditta non conta: vale la scheda del committente " + ld.client_card;
        case kzero::LinkFault::NotRunning: return "la scheda servizio non gira (il calendario della versione o un'interruzione)";
        case kzero::LinkFault::PassageCount:
            return "il luogo " + ld.place + " c'e' " + std::to_string(ld.count_now) + " volte nella versione in vigore e " +
                   std::to_string(ld.count_confirmed) + " in quella confermata (la regola dice la volta " + std::to_string(ld.occurrence) + ")";
        case kzero::LinkFault::ConfirmedGone: return "la versione confermata della scheda servizio non c'e' piu'";
        case kzero::LinkFault::BoardAfterAlight: return "nella versione in vigore la salita non viene prima della discesa";
        case kzero::LinkFault::HomeChanged:
            return "il luogo " + ld.place + " non e' la casa o il punto della persona (" +
                   (ld.home_stop.place.empty() ? std::string("nessuno") : ld.home_stop.place) + ")";
        case kzero::LinkFault::PlaceChanged:
            return "il luogo " + ld.place + " non e' quello della scheda persona (partenza " + (v ? lato_breve(v->content.departure) : "?") +
                   ", arrivo " + (v ? lato_breve(v->content.arrival) : "?") +
                   ") ne' un punto di trasbordo autorizzato all'ultimo passaggio (andata) o al primo (ritorno): se la persona prosegue con un "
                   "trasbordo, prima si autorizza il trasbordo (un luogo di tipo punto_trasbordo o il blocco trasbordo del luogo)";
        case kzero::LinkFault::None: break;
    }
    return std::string();
}

// K-038: perche' la parte B della catena non vale quel giorno (testo comune: solo codici).
std::string perche_b_non_vale(const kzero::LinkDay& ld) {
    const kzero::LinkCardDay& b = ld.b;
    const std::string sb = "la scheda B" + (b.card ? " " + b.card->code : std::string());
    switch (b.fault) {
        case kzero::LinkFault::NotInRegister: return "la scheda B non c'e' nel registro delle schede";
        case kzero::LinkFault::OtherClientOrCompany: return sb + " e' di un altro committente o di un'altra azienda";
        case kzero::LinkFault::NoVersion: return sb + " non ha una versione in vigore";
        case kzero::LinkFault::Replaced:
            return sb + " e' sostituita dalla scheda della ditta " + (b.replaced_by ? b.replaced_by->code : std::string("?"));
        case kzero::LinkFault::CompanyCardOut: return sb + " (della ditta) non conta: vale la scheda del committente " + b.client_card;
        case kzero::LinkFault::NotRunning: return sb + " non gira (il calendario della versione o un'interruzione)";
        case kzero::LinkFault::PassageCount:
            return "il luogo " + b.place + " c'e' " + std::to_string(b.count_now) + " volte nella versione in vigore della scheda B e " +
                   std::to_string(b.count_confirmed) + " in quella confermata (la regola dice la volta " + std::to_string(b.occurrence) + ")";
        case kzero::LinkFault::ConfirmedGone: return "la versione confermata della scheda B non c'e' piu'";
        case kzero::LinkFault::BoardAfterAlight: return "nella versione in vigore della scheda B la salita non viene prima della discesa";
        case kzero::LinkFault::HomeChanged:
        case kzero::LinkFault::PlaceChanged:
            return "il luogo " + b.place + " della scheda B non e' il punto di trasbordo della scheda A ne' il luogo della scheda persona";
        case kzero::LinkFault::None: break;
    }
    return std::string();
}

const kzero::ServiceCard* scheda_servizio_di(const kzero::Package& p, const std::string& x) {
    for (const kzero::ServiceCard& s : p.service_cards)
        if (s.code == x || s.id == x) return &s;
    return nullptr;
}

bool stesso_passaggio(const kzero::LinkPassage& a, const kzero::LinkPassage& b) { return a.place == b.place && a.occurrence == b.occurrence; }

kzero::LinkLines righe_dei_legami(const std::vector<std::string>& righe, kzero::LinkLinesMode modo) {
    const kzero::LinkLines l = kzero::parse_link_lines(righe, modo);
    const std::string riga = l.line > 0 ? "riga " + std::to_string(l.line) + ": " : "";
    std::string m;
    switch (l.fault) {
        case kzero::LinkLinesFault::None: return l;
        case kzero::LinkLinesFault::UnknownField:
            m = modo == kzero::LinkLinesMode::Link ? "si scrivono soltanto righe \"regola: ...\" oppure \"nessuno\""
                                                   : "si scrivono soltanto le righe pronte di kzero proponi-legami (\"SP-000001: ...\")";
            break;
        case kzero::LinkLinesFault::Syntax:
            m = modo == kzero::LinkLinesMode::Link
                    ? "la regola non si legge: \"regola: <scheda> / <luogo> [/ <volta>] -> <luogo> [/ <volta>] [/ <giorni>]\", con il completamento "
                      "di un legame da completare in coda (\"/ scheda b: <scheda> / <luogo> [/ <volta>] -> <luogo> [/ <volta>]\" oppure \"/ altra "
                      "ditta[: <azienda>]\"); \"nessuno\" una volta sola"
                    : "la riga non si legge: \"SP-000001: <scheda> / <luogo> / <volta> -> <luogo> / <volta> [/ <giorni>]\", con il completamento in "
                      "coda (\"/ scheda b: <scheda> / <luogo> / <volta> -> <luogo> / <volta>\" oppure \"/ altra ditta[: <azienda>]\")";
            break;
        case kzero::LinkLinesFault::Day: m = "un giorno della settimana che non esiste (lunedi ... domenica, separati da virgole)"; break;
        case kzero::LinkLinesFault::Number: m = "la volta e' un numero da 1 a 99"; break;
        case kzero::LinkLinesFault::Missing: m = "nessuna regola (e nemmeno \"nessuno\")"; break;
        case kzero::LinkLinesFault::NobodyWithRules: m = "\"nessuno\" non va insieme alle regole"; break;
    }
    throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, " + riga + m + ". Niente e' cambiato.");
}

// Due regole della stessa voce con un giorno della settimana in comune: rifiutate (K-CTR-214 variante 15 in un file scritto a mano).
void giorni_senza_sovrapposizioni(const std::vector<kzero::PersonLinkRule>& regole, const kzero::Code& scheda) {
    for (std::size_t i = 0; i < regole.size(); ++i)
        for (std::size_t j = i + 1; j < regole.size(); ++j)
            for (int g = 0; g < 7; ++g) {
                const auto w = static_cast<kzero::Weekday>(g);
                if (kzero::link_rule_covers(regole[i], w) && kzero::link_rule_covers(regole[j], w))
                    throw ErroreKZero(Errore::LegamePersonaNonAmmesso, "Due regole per la scheda persona " + scheda + " valgono tutte e due il " + giorno_testo(w) +
                                                                ": un giorno, una regola sola (le altre con i loro giorni). Niente e' cambiato.");
            }
}

// Scrive la voce nella storia della scheda persona e guarda i suoi giorni: una regola senza nessun giorno valido e' rifiutata (mandato, 1b),
// con il motivo del primo giorno in cui la persona viaggia con noi e la regola non vale. K-038: "scritte" (il completamento con kzero
// conferma-legami) dice quali regole ha scritto l'utente; le altre sono copiate com'erano dalla voce in vigore e non si rifiutano.
LegameScritto scrivi_voce(Stato& st, const Lettura& vecchia, const kzero::PersonCard& sp, const kzero::PersonLinkEntry& e,
                          const std::vector<bool>* scritte = nullptr) {
    kzero::PersonLinks* l = nullptr;
    for (kzero::PersonLinks& x : st.legami)
        if (x.card == sp.code) l = &x;
    if (!l) {
        st.legami.push_back(kzero::PersonLinks{});
        st.legami.back().card = sp.code;
        std::stable_sort(st.legami.begin(), st.legami.end(), [](const kzero::PersonLinks& a, const kzero::PersonLinks& b) { return a.card < b.card; });
        for (kzero::PersonLinks& x : st.legami)
            if (x.card == sp.code) l = &x;
    }
    LegameScritto out;
    out.scheda = sp.code;
    out.dal = e.from;
    out.nessuno = e.rules.empty();
    out.sostituite = kzero::add_link_entry(*l, e);
    if (e.rules.empty()) return out;
    const Lettura prova = pacchetto_nuovo(vecchia, st);
    const kzero::Package& p = prova.pacchetto;
    const kzero::Index idx(p);
    const kzero::PointsCalendar cal(p, idx);
    const kzero::PersonCard* c = nullptr;
    for (const kzero::PersonCard& x : p.person_cards)
        if (x.code == sp.code) c = &x;
    if (!c) throw std::logic_error("scheda persona sparita nella prova del legame");
    const std::vector<kzero::LinkRuleDays> giorni = kzero::link_entry_days(p, idx, cal, *c, e.from);
    for (std::size_t i = 0; i < e.rules.size(); ++i) {
        const kzero::PersonLinkRule& r = e.rules[i];
        const kzero::ServiceCard* s = kzero::card_by_id(p, r.card_id);
        RegolaScritta w;
        w.regola = r;
        w.scheda_servizio = s ? s->code : r.card_id;
        if (r.part_b) {
            const kzero::ServiceCard* b = kzero::card_by_id(p, r.part_b->card_id);
            w.scheda_b = b ? b->code : r.part_b->card_id;
        }
        if (i < giorni.size()) {
            const kzero::LinkRuleDays& g = giorni[i];
            w.giorni.validi = g.valid;
            w.giorni.da_completare = g.transfer;
            w.giorni.non_validi = g.not_valid;
            w.giorni.primo = g.first_valid;
            w.giorni.primo_non_valido = g.first_fault_day;
            if (g.first_fault_day) w.giorni.perche = perche_non_vale(g.first_fault);
            w.giorni.catena = g.chain_valid;
            w.giorni.b_non_valida = g.chain_b_not_valid;
            w.giorni.b_prima = g.chain_b_before;
            w.giorni.primo_b_non_valido = g.first_b_fault_day;
            if (g.first_b_fault_day) w.giorni.perche_b = perche_b_non_vale(g.first_b_fault);
        }
        w.come_prima = scritte && i < scritte->size() && !(*scritte)[i];
        if (w.come_prima) {
            out.regole.push_back(w);
            continue;
        }
        if (w.giorni.validi == 0) {
            const std::string sul = "La regola sulla scheda " + w.scheda_servizio + " (" + r.board.place + " -> " + r.alight.place + ") non ha nessun giorno valido";
            if (w.giorni.primo_non_valido)
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, sul + ": il " + kzero::text_from_day(*w.giorni.primo_non_valido) + " (il primo giorno in cui " +
                                                                sp.code + " viaggia con la nostra ditta) " + w.giorni.perche + ". Niente e' cambiato.");
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, sul + ": dal " + kzero::text_from_day(e.from) + " " + sp.code +
                                                            " non viaggia mai con la nostra ditta nei giorni della regola (versioni, calendario del centro, "
                                                            "sospensioni, chi fa il viaggio). Niente e' cambiato.");
        }
        // K-038: una catena senza nessun giorno valido e' rifiutata come una regola (D8: B prima di A si scrive, e l'uscita lo dice).
        if (r.completed() && w.giorni.catena == 0) {
            const std::string sul = "La catena della regola sulla scheda " + w.scheda_servizio + " (" + r.board.place + " -> " + r.alight.place + ")";
            if (w.giorni.da_completare == 0)
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, sul + " non ha nessun giorno da completare: nei giorni in cui vale la scheda A non " +
                                                                "arriva (o non parte) a un punto di trasbordo autorizzato, e il completamento non serve. "
                                                                "Niente e' cambiato.");
            // Ogni giorno da completare della regola completata ha la catena che vale o la parte B che non vale (link_entry_days): senza
            // nessuno dei due la regola riletta non e' quella scritta, un errore interno, mai un'uscita fatta su dati sbagliati.
            if (!w.giorni.primo_b_non_valido) throw std::logic_error("catena riletta diversa da quella scritta (nessun giorno della parte B)");
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, sul + " non ha nessun giorno valido: il " + kzero::text_from_day(*w.giorni.primo_b_non_valido) +
                                                            " (il primo giorno da completare) " + w.giorni.perche_b + ". Niente e' cambiato.");
        }
        out.regole.push_back(w);
    }
    return out;
}

// Una regola scritta a mano (kzero lega-persona): la scheda servizio e i due passaggi nella versione in vigore il primo giorno della regola
// dal --dal. Rifiuta subito quello che non va in nessun giorno.
kzero::PersonLinkRule regola_a_mano(const kzero::Package& p, const kzero::Index& idx, const kzero::PersonCard& sp, const kzero::LinkLine& x, kzero::Day dal) {
    const std::string riga = "Riga " + std::to_string(x.line) + ": ";
    const kzero::ServiceCard* s = scheda_servizio_di(p, x.card);
    if (!s)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda servizio '" + x.card + "' non c'e' nel registro delle schede (il codice, l'ID del "
                                                           "committente o il codice di una scheda della ditta). Niente e' cambiato.");
    if (!kzero::link_same_client_and_company(*s, sp, idx))
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda " + s->code + " e' di un altro committente o di un'altra azienda: il legame va "
                                                           "solo su una scheda dello stesso committente e della stessa azienda del contratto della "
                                                           "scheda persona (" + sp.contract.code + "). Niente e' cambiato.");
    // La versione: quella in vigore il primo giorno dal --dal in cui la regola vale per il giorno della settimana.
    kzero::Day fine = dal;
    for (const kzero::PersonCardVersion& v : sp.versions) fine = std::max(fine, v.valid.to);
    for (const kzero::CardVersion& v : s->versions) fine = std::max(fine, v.valid.to);
    kzero::PersonLinkRule r;
    r.days = x.days;
    r.card_id = s->id;
    r.board = x.board;
    r.alight = x.alight;
    const kzero::CardVersion* v = nullptr;
    for (kzero::Day d = dal; d <= fine && !v; ++d)
        if (kzero::link_rule_covers(r, kzero::weekday_of(d))) v = kzero::card_version_on(*s, d);
    if (!v)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda " + s->code + " non ha una versione in vigore dal " + kzero::text_from_day(dal) +
                                                           " nei giorni della regola. Niente e' cambiato.");
    r.version = v->number;
    const kzero::Card& k = v->card;
    for (const auto& [q, scritta, nome] : {std::make_tuple(&r.board, x.board_occurrence, "di salita"), std::make_tuple(&r.alight, x.alight_occurrence, "di discesa")}) {
        const int volte = kzero::card_place_count(k, q->place);
        if (volte == 0)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "il luogo " + std::string(nome) + " " + q->place + " non c'e' nella versione " +
                                                               std::to_string(v->number) + " della scheda " + s->code + ". Niente e' cambiato.");
        if (!scritta && volte > 1)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "il luogo " + q->place + " c'e' " + std::to_string(volte) + " volte nella versione " +
                                                               std::to_string(v->number) + " della scheda " + s->code + ": scrivi la volta (es. \"" +
                                                               q->place + " / 2\"). Niente e' cambiato.");
        if (q->occurrence > volte)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "il luogo " + q->place + " c'e' " + std::to_string(volte) + (volte == 1 ? " volta" : " volte") +
                                                               " nella versione " + std::to_string(v->number) + " della scheda " + s->code +
                                                               ", non " + std::to_string(q->occurrence) + ". Niente e' cambiato.");
    }
    const std::optional<std::size_t> sale = kzero::card_passage(k, r.board.place, r.board.occurrence);
    const std::optional<std::size_t> scende = kzero::card_passage(k, r.alight.place, r.alight.occurrence);
    if (!sale || !scende || *sale >= *scende)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "nella versione " + std::to_string(v->number) + " della scheda " + s->code + " il passaggio di "
                                                           "salita (" + r.board.place + ") non viene prima di quello di discesa (" + r.alight.place +
                                                           "): il verso della scheda non conta, conta l'ordine dei passaggi. Niente e' cambiato.");
    return r;
}

// K-038: la catena di una regola scritta (uscita scheda_persona versione 6): il completamento e i giorni da completare con la catena che vale,
// con la scheda B che non vale (il primo e perche'), con la scheda B prima della A.
Json catena_scritta_json(const kzero::Package& p, const RegolaScritta& x) {
    const kzero::PersonLinkRule& r = x.regola;
    if (!r.completed()) return Json(nullptr);
    Json j = {{"tipo", r.part_b ? "scheda_b" : "altra_ditta"}};
    if (r.part_b) {
        const kzero::ServiceCard* b = kzero::card_by_id(p, r.part_b->card_id);
        j["scheda_b"] = {{"scheda_servizio", b ? b->code : r.part_b->card_id},
                         {"id", r.part_b->card_id},
                         {"versione", r.part_b->version},
                         {"sale", {{"luogo", r.part_b->board.place}, {"volta", r.part_b->board.occurrence}}},
                         {"scende", {{"luogo", r.part_b->alight.place}, {"volta", r.part_b->alight.occurrence}}}};
        j["azienda"] = nullptr;
    } else {
        j["scheda_b"] = nullptr;
        j["azienda"] = r.other_company->company ? Json(*r.other_company->company) : Json(nullptr);
    }
    j["giorni_catena"] = x.giorni.catena;
    j["giorni_b_non_valida"] = x.giorni.b_non_valida;
    j["primo_giorno_b_non_valida"] = x.giorni.primo_b_non_valido ? Json(kzero::text_from_day(*x.giorni.primo_b_non_valido)) : Json(nullptr);
    j["perche_b"] = x.giorni.perche_b.empty() ? Json(nullptr) : Json(x.giorni.perche_b);
    j["giorni_b_prima_di_a"] = x.giorni.b_prima;
    return j;
}
std::string catena_scritta_testo(const RegolaScritta& x) {
    const kzero::PersonLinkRule& r = x.regola;
    if (!r.completed()) return std::string();
    const auto giorni = [](int n) { return std::to_string(n) + (n == 1 ? " giorno" : " giorni"); };
    std::string t = "    Catena: ";
    if (r.part_b)
        t += "poi la scheda B " + x.scheda_b + " (versione " + std::to_string(r.part_b->version) + "), sale a " + r.part_b->board.place + " (" +
             std::to_string(r.part_b->board.occurrence) + "a volta), scende a " + r.part_b->alight.place + " (" +
             std::to_string(r.part_b->alight.occurrence) + "a volta)";
    else
        t += "un'altra ditta" + (r.other_company->company ? " (" + *r.other_company->company + ")" : std::string()) + " al punto di trasbordo";
    t += ". Vale " + giorni(x.giorni.catena) + ".";
    if (x.giorni.b_prima)
        t += " In " + giorni(x.giorni.b_prima) + " la scheda B passa dal trasbordo prima della scheda A: avviso K-CTR-246 (kzero controlla).";
    if (x.giorni.b_non_valida)
        t += " La scheda B non vale in " + giorni(x.giorni.b_non_valida) + " (il primo il " + kzero::text_from_day(*x.giorni.primo_b_non_valido) + ": " +
             x.giorni.perche_b + "): vedi gli avvisi.";
    return t + "\n";
}

// K-038: il completamento scritto nella coda della riga (lega-persona e conferma-legami) per la regola A "r" della scheda persona sp: la scheda
// B (le stesse regole della A, la versione in vigore il primo giorno della regola dal --dal) o l'altra ditta. Rifiuta subito quello che non va
// in nessun giorno (K-ERR-074); i giorni li guarda scrivi_voce (nessun giorno con la catena valida: rifiutata).
void completa_a_mano(const kzero::Package& p, const kzero::Index& idx, const kzero::PersonCard& sp, const kzero::LinkLine& x, kzero::PersonLinkRule& r,
                     kzero::Day dal) {
    if (!x.completed()) return;
    const std::string riga = "Riga " + std::to_string(x.line) + ": ";
    if (x.both)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "scheda b e altra ditta insieme: una catena ha un completamento solo (la scheda B, oppure un'altra "
                                                           "ditta al punto di trasbordo). Niente e' cambiato.");
    const bool andata = sp.versions.empty() || sp.versions.front().content.direction == kzero::Direction::Outbound;
    const kzero::Code& trasbordo = andata ? r.alight.place : r.board.place;
    if (!kzero::link_transfer_place(idx, trasbordo))
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la regola non e' da completare: la scheda A " + std::string(andata ? "scende a " : "sale a ") +
                                                           trasbordo + ", che non e' un punto di trasbordo autorizzato. Il completamento (scheda b o "
                                                           "altra ditta) serve solo a un legame che " +
                                                           (andata ? "finisce" : "comincia") + " a un punto di trasbordo. Niente e' cambiato.");
    if (x.other_company) {
        kzero::LinkOtherCompany o;
        if (x.company) {
            if (!idx.company(*x.company))
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "l'azienda " + *x.company + " dell'altra ditta non c'e' in aziende.json (si puo' "
                                                                   "anche scrivere soltanto \"altra ditta\"). Niente e' cambiato.");
            const kzero::Contract* k = idx.contract(sp.contract.code);
            if (k && k->company.code == *x.company)
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "l'azienda " + *x.company + " e' quella del contratto della scheda persona (" +
                                                                   sp.contract.code + "): non e' un'altra ditta. Se la persona prosegue con una "
                                                                   "scheda della nostra ditta, si scrive \"scheda b: ...\". Niente e' cambiato.");
            o.company = *x.company;
        }
        r.other_company = o;
        return;
    }
    const kzero::LinkLinePartB& xb = *x.part_b;
    const kzero::ServiceCard* s = scheda_servizio_di(p, xb.card);
    if (!s)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda B '" + xb.card + "' non c'e' nel registro delle schede (il codice, l'ID del "
                                                           "committente o il codice di una scheda della ditta). Niente e' cambiato.");
    if (s->id == r.card_id)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda B " + s->code + " e' la stessa scheda A: la catena va su due schede diverse. "
                                                           "Niente e' cambiato.");
    if (!kzero::link_same_client_and_company(*s, sp, idx))
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda B " + s->code + " e' di un altro committente o di un'altra azienda: la scheda B va "
                                                           "solo su una scheda dello stesso committente e della stessa azienda del contratto della "
                                                           "scheda persona (" + sp.contract.code + "). Se la persona prosegue con un'altra ditta, si "
                                                           "scrive \"altra ditta\" (con l'azienda, se si sa). Niente e' cambiato.");
    const kzero::Code& b_trasbordo = andata ? xb.board.place : xb.alight.place;
    if (b_trasbordo != trasbordo)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda B " + std::string(andata ? "sale a " : "scende a ") + b_trasbordo +
                                                           ": deve " + (andata ? "salire" : "scendere") + " al punto di trasbordo dove la scheda A " +
                                                           (andata ? "finisce" : "comincia") + " (" + trasbordo + "). Niente e' cambiato.");
    kzero::Day fine = dal;
    for (const kzero::PersonCardVersion& v : sp.versions) fine = std::max(fine, v.valid.to);
    for (const kzero::CardVersion& v : s->versions) fine = std::max(fine, v.valid.to);
    const kzero::CardVersion* v = nullptr;
    kzero::Day giorno = dal;
    for (kzero::Day d = dal; d <= fine && !v; ++d)
        if (kzero::link_rule_covers(r, kzero::weekday_of(d)) && (v = kzero::card_version_on(*s, d))) giorno = d;
    if (!v)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda B " + s->code + " non ha una versione in vigore dal " + kzero::text_from_day(dal) +
                                                           " nei giorni della regola. Niente e' cambiato.");
    kzero::LinkPartB b;
    b.card_id = s->id;
    b.version = v->number;
    b.board = xb.board;
    b.alight = xb.alight;
    const kzero::Card& k = v->card;
    for (const auto& [q, scritta, nome] : {std::make_tuple(&b.board, xb.board_occurrence, "di salita"), std::make_tuple(&b.alight, xb.alight_occurrence, "di discesa")}) {
        const int volte = kzero::card_place_count(k, q->place);
        if (volte == 0)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "il luogo " + std::string(nome) + " " + q->place + " non c'e' nella versione " +
                                                               std::to_string(v->number) + " della scheda B " + s->code + ". Niente e' cambiato.");
        if (!scritta && volte > 1)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "il luogo " + q->place + " c'e' " + std::to_string(volte) + " volte nella versione " +
                                                               std::to_string(v->number) + " della scheda B " + s->code + ": scrivi la volta (es. \"" +
                                                               q->place + " / 2\"). Niente e' cambiato.");
        if (q->occurrence > volte)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "il luogo " + q->place + " c'e' " + std::to_string(volte) + (volte == 1 ? " volta" : " volte") +
                                                               " nella versione " + std::to_string(v->number) + " della scheda B " + s->code +
                                                               ", non " + std::to_string(q->occurrence) + ". Niente e' cambiato.");
    }
    const std::optional<std::size_t> sale = kzero::card_passage(k, b.board.place, b.board.occurrence);
    const std::optional<std::size_t> scende = kzero::card_passage(k, b.alight.place, b.alight.occurrence);
    if (!sale || !scende || *sale >= *scende)
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "nella versione " + std::to_string(v->number) + " della scheda B " + s->code + " il passaggio "
                                                           "di salita (" + b.board.place + ") non viene prima di quello di discesa (" + b.alight.place +
                                                           "). Niente e' cambiato.");
    // Il luogo della scheda persona (arrivo all'andata, partenza al ritorno) quel giorno, se si sa: la scheda B deve passarci.
    if (const kzero::PersonCardVersion* pv = kzero::person_version_on(sp, giorno)) {
        const kzero::PersonStop centro = kzero::person_stop_on(p, sp.person, *pv, !andata, giorno);
        const kzero::Code& b_centro = andata ? b.alight.place : b.board.place;
        if (!centro.place.empty() && centro.place != b_centro)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga + "la scheda B " + std::string(andata ? "scende a " : "sale a ") + b_centro + ": deve " +
                                                               (andata ? "scendere" : "salire") + " al luogo della scheda persona (" + centro.place +
                                                               ", il " + kzero::text_from_day(giorno) + "). Niente e' cambiato.");
    }
    r.part_b = b;
}

// K-038: kzero conferma-legami con le righe del completamento (P12 e la correzione dell'arbitro). La voce nuova dal --dal e' la copia di
// quella in vigore il --dal (con il suo "al"), con il completamento nei giorni delle righe; le altre regole e gli altri giorni restano come sono.
// Se dopo il --dal c'e' gia' una voce che conta, niente cambia: completare ora la sostituirebbe senza che l'utente lo voglia. Ogni riga dev'essere
// ancora una proposta: la parte A uguale a una regola da completare della voce, la scheda B ancora candidata in ogni suo giorno.
kzero::PersonLinkEntry voce_completata(const kzero::Package& p, const kzero::Index& idx, const kzero::PersonCard& sp, const kzero::LinkProposal& x,
                                       const std::vector<const kzero::LinkLine*>& righe, kzero::Day dal,
                                       const std::function<std::string(const kzero::LinkLine&)>& riga, std::vector<bool>& scritte) {
    const kzero::PersonLinks* l = kzero::person_links_of(p, sp.code);
    const kzero::PersonLinkEntry* e0 = l ? kzero::link_entry_on(*l, dal) : nullptr;
    if (!e0 || e0->rules.empty())
        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*righe.front()) + "il " + kzero::text_from_day(dal) + " la scheda persona non ha un legame da "
                                                                           "completare (si lega con kzero lega-persona). Niente e' cambiato.");
    for (const kzero::PersonLinkEntry& y : l->history)
        if (y.counts() && y.from > dal)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*righe.front()) + "dopo il --dal c'e' gia' la voce del legame del " +
                                                                               kzero::text_from_day(y.from) + ": completare ora la sostituirebbe. Si completa "
                                                                               "con --dal " + kzero::text_from_day(y.from) + " (o un giorno dopo), oppure si "
                                                                               "riscrive il legame con kzero lega-persona. Niente e' cambiato.");
    kzero::PersonLinkEntry e;
    e.from = dal;
    e.to = e0->to;
    e.origin = kzero::LinkOrigin::Proposal;
    e.rules = e0->rules;
    for (kzero::PersonLinkRule& r : e.rules) r.src = kzero::Source{};
    scritte.assign(e.rules.size(), false);
    for (const kzero::LinkLine* r : righe) {
        const kzero::ServiceCard* s = scheda_servizio_di(p, r->card);
        if (!s)
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "la scheda servizio '" + r->card + "' non c'e' nel registro delle schede. Niente "
                                                                   "e' cambiato.");
        std::size_t i = e.rules.size();
        for (std::size_t j = 0; j < e.rules.size(); ++j)
            if (e.rules[j].card_id == s->id && stesso_passaggio(e.rules[j].board, r->board) && stesso_passaggio(e.rules[j].alight, r->alight)) i = j;
        if (i == e.rules.size())
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "la parte A (" + s->code + " " + r->board.place + " -> " + r->alight.place +
                                                                   ") non e' una regola del legame in vigore il " + kzero::text_from_day(dal) +
                                                                   ": si completa soltanto la regola che c'e' (kzero proponi-legami di nuovo). Niente e' "
                                                                   "cambiato.");
        const kzero::PersonLinkRule regola = e.rules[i];
        if (regola.completed())
            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "la regola su " + s->code + " e' gia' completata: per cambiare il completamento si "
                                                                   "riscrive il legame con kzero lega-persona. Niente e' cambiato.");
        // I giorni: quelli della riga, tutti nella regola; senza giorni tutti quelli della regola.
        kzero::Weekdays giorni, resto;
        for (int g = 0; g < 7; ++g) {
            const auto w = static_cast<kzero::Weekday>(g);
            if (!kzero::link_rule_covers(regola, w)) {
                if (r->days && r->days->has(w))
                    throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "il " + giorno_testo(w) + " non e' un giorno della regola da completare. "
                                                                           "Niente e' cambiato.");
                continue;
            }
            if (!r->days || r->days->has(w)) giorni.add(w);
            else resto.add(w);
        }
        kzero::PersonLinkRule completata = regola;
        if (!resto.empty()) completata.days = giorni;
        completa_a_mano(p, idx, sp, *r, completata, dal);
        if (completata.part_b) {
            // La scheda B ancora candidata in ogni giorno della riga in cui la persona viaggia con noi (la proposta del completamento).
            for (int g = 0; g < 7; ++g) {
                const auto w = static_cast<kzero::Weekday>(g);
                if (!giorni.has(w)) continue;
                const kzero::LinkDayProposal* d = nullptr;
                for (const kzero::LinkDayProposal& y : x.days)
                    if (y.weekday == w && y.chain_rule) d = &y;
                if (!d) continue;   // quel giorno la regola non e' da completare: lo dicono i giorni della voce (scrivi_voce)
                bool candidata = false;
                for (const kzero::LinkChainCandidate& k : d->chain)
                    candidata = candidata || (k.card->id == completata.part_b->card_id && stesso_passaggio(k.board, completata.part_b->board) &&
                                              stesso_passaggio(k.alight, completata.part_b->alight));
                if (!candidata)
                    throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "il " + giorno_testo(w) + " (dal " + kzero::text_from_day(d->day) + ") la scheda B " +
                                                                           r->part_b->card + " " + completata.part_b->board.place + " -> " +
                                                                           completata.part_b->alight.place + " non e' una candidata: non passa dal trasbordo di "
                                                                           "A all'ora di A o dopo (andata; prima al ritorno) e poi dal luogo della scheda persona, "
                                                                           "o i dati sono cambiati dopo la proposta (kzero proponi-legami di nuovo). Niente e' "
                                                                           "cambiato.");
            }
        }
        e.rules[i] = completata;
        scritte[i] = true;
        if (!resto.empty()) {
            kzero::PersonLinkRule altra = regola;
            altra.days = resto;
            e.rules.insert(e.rules.begin() + static_cast<std::ptrdiff_t>(i) + 1, altra);
            scritte.insert(scritte.begin() + static_cast<std::ptrdiff_t>(i) + 1, false);
        }
    }
    giorni_senza_sovrapposizioni(e.rules, sp.code);
    return e;
}

// K-037: perche' un giorno non ha l'ora diversa (kzero orario-visto), e come finisce un visto.
std::string esito_ora_testo(kzero::LinkTimeOutcome o, const kzero::LinkWindow& w, bool andata) {
    switch (o) {
        case kzero::LinkTimeOutcome::ToComplete: return "il legame e' da completare (trasbordo): l'ora al centro non e' sulla scheda";
        case kzero::LinkTimeOutcome::OtherCompany:
            return std::string(andata ? "la persona prosegue con un'altra ditta" : "la persona arriva da un'altra ditta") +
                   ": l'ora al centro non e' sulle nostre schede";
        case kzero::LinkTimeOutcome::PartBNotValid: return "la parte B della catena non vale quel giorno: l'ora al centro non si sa";
        case kzero::LinkTimeOutcome::OtherPlace:
            return "la riga della scheda non e' nel luogo che conta della scheda persona (o quel luogo non e' riconosciuto)";
        case kzero::LinkTimeOutcome::Provisional:
            return "l'orario della persona e' quello provvisorio del committente: l'ora si confronta solo con l'orario della ditta (kzero orario-persona)";
        case kzero::LinkTimeOutcome::Same:
            return "l'ora della scheda (" + ora_testo(*w.card_time) + ") e' uguale all'orario della ditta";
        case kzero::LinkTimeOutcome::FixedReturn: return "ritorno con l'orario fisso: l'ora della riga e' quando arriva il mezzo, non si confronta";
        case kzero::LinkTimeOutcome::Different:
            return "l'ora della scheda (" + ora_testo(*w.card_time) + ") e l'orario della ditta (" + ora_testo(*w.person_time) + ") sono altri";
        case kzero::LinkTimeOutcome::None: break;
    }
    return "il legame non vale";
}
const char* codice_esito_ora(kzero::LinkTimeOutcome o) {
    switch (o) {
        case kzero::LinkTimeOutcome::ToComplete: return "da_completare";
        case kzero::LinkTimeOutcome::OtherCompany: return "altra_ditta";
        case kzero::LinkTimeOutcome::PartBNotValid: return "parte_b_non_vale";
        case kzero::LinkTimeOutcome::OtherPlace: return "luogo_diverso";
        case kzero::LinkTimeOutcome::Provisional: return "provvisorio";
        case kzero::LinkTimeOutcome::Same: return "uguale";
        case kzero::LinkTimeOutcome::FixedReturn: return "ritorno_orario_fisso";
        case kzero::LinkTimeOutcome::Different: return "diversa";
        case kzero::LinkTimeOutcome::None: break;
    }
    return "nessuno";
}
// Lo stato di un visto nel pacchetto (kzero::TimeSeenState) nella forma che l'utente vede: comune (date e codici).
struct StatoVisto {
    kzero::Day dal = 0;
    std::string stato;   // vale, finito, chiuso, scheda_servizio_tolta
    std::optional<kzero::Day> fine;   // finito: il primo giorno senza gli stessi valori; chiuso: il dal del visto dopo
    kzero::LinkTimeOutcome perche = kzero::LinkTimeOutcome::None;   // finito: l'esito di quel giorno
};
StatoVisto stato_visto(const kzero::TimeSeenState& x) {
    StatoVisto s;
    s.dal = x.seen->from;
    if (x.end == kzero::TimeSeenEnd::CardGone) {
        s.stato = "scheda_servizio_tolta";
    } else if (x.end_day) {
        s.stato = "finito";
        s.fine = x.end_day;
        s.perche = x.end_outcome;
    } else if (x.closed_from) {
        s.stato = "chiuso";
        s.fine = x.closed_from;
    } else {
        s.stato = "vale";
    }
    return s;
}
std::string stato_visto_testo(const StatoVisto& s) {
    if (s.stato == "scheda_servizio_tolta") return "finito: la scheda servizio non e' piu' nel registro";
    if (s.stato == "chiuso") return "chiuso dal visto del " + kzero::text_from_day(*s.fine);
    if (s.stato == "vale") return "vale, finche' niente cambia, fino all'ultimo giorno della scheda persona";
    std::string perche;
    switch (s.perche) {
        case kzero::LinkTimeOutcome::Same: perche = "l'ora della scheda e' uguale all'orario della ditta"; break;
        case kzero::LinkTimeOutcome::Provisional: perche = "l'orario della persona e' provvisorio"; break;
        case kzero::LinkTimeOutcome::Different: perche = "l'ora e' diversa con altri valori: scheda servizio, passaggio o ore"; break;
        case kzero::LinkTimeOutcome::ToComplete: perche = "il legame e' da completare: l'ora non si confronta"; break;
        case kzero::LinkTimeOutcome::OtherCompany: perche = "un'altra ditta: l'ora al centro non e' sulle nostre schede"; break;
        case kzero::LinkTimeOutcome::PartBNotValid: perche = "la parte B della catena non vale: l'ora al centro non si sa"; break;
        case kzero::LinkTimeOutcome::OtherPlace: perche = "la riga non e' nel luogo che conta: l'ora non si confronta"; break;
        case kzero::LinkTimeOutcome::FixedReturn: perche = "ritorno con l'orario fisso: l'ora non si confronta"; break;
        case kzero::LinkTimeOutcome::None: break;
    }
    return "finito il " + kzero::text_from_day(*s.fine) + " (primo cambio: " + perche + "; non torna piu', anche se i valori tornano)";
}
Json stato_visto_json(const StatoVisto& s) {
    return {{"dal", kzero::text_from_day(s.dal)},
            {"stato", s.stato},
            {"fine", s.fine ? Json(kzero::text_from_day(*s.fine)) : Json(nullptr)},
            {"fine_perche", s.stato == "finito" ? Json(codice_esito_ora(s.perche)) : Json(nullptr)}};
}

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe, const std::string& cartella) {
    pacchetto_pronto(vecchia, cartella, par.utente);
    const kzero::Package& p = vecchia.pacchetto;
    const kzero::Index idx(p);
    Stato st = stato_di(p);
    Calcolo c;
    Uscita& u = c.u;
    u.azione = azione;
    const kzero::ManualMark segno{par.riferimento, *par.data_sblocco};
    const Visibilita vista = accesso::classi_chieste(par);
    const bool vede = si_vede(vista, Protetto::Particolare);   // i rifiuti che nominano un dato particolare (rifiuti.hpp)
    switch (azione) {
        case Azione::Nuova: {
            const kzero::Contract& ct = contratto_di(idx, par.contratto, nullptr);
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Card);
            if (!par.persona.empty() && l.name)
                throw ErroreKZero(Errore::PersonaNonAmmessa, "Con --persona il nome non si scrive: e' quello della persona (si cambia con kzero "
                                                             "cambia-persona). Niente e' cambiato.");
            if (par.persona.empty() && !l.name)
                throw ErroreKZero(Errore::PersonaNonAmmessa, "Manca la persona: --persona PT-000001 (una persona che c'e' gia') oppure la riga "
                                                             "\"nome: ...\" (una persona nuova). Niente e' cambiato.");
            const int anno = l.year.value_or(0);
            if (l.number)
                for (const kzero::PersonCard& x : st.schede)
                    if (x.client.code == ct.client.code && x.number == *l.number && x.year == anno)
                        throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "C'e' gia' la scheda " + x.code + " con lo stesso committente, Numero e "
                                                                           "anno: si cambia con kzero cambia-scheda-persona. Niente e' cambiato.");
            const kzero::PersonEdit e = kzero::apply_person_lines(nullptr, l, p, idx, nullptr, ct.company.code, anno);
            if (e.fault != kzero::PersonEditFault::None)
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "La scheda non si puo' scrivere: " + spiegazione_modifica(e, vista, true) + ". Niente e' cambiato.");   // e' tutta nell'ingresso
            const kzero::Day dal = par.dal ? *par.dal : e.content.period.from;
            dal_nel_periodo(dal, e.content);
            if (!kzero::person_version_fits(nullptr, e.content, {dal, e.content.period.to}))
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "Dal " + kzero::text_from_day(dal) + " al " + kzero::text_from_day(e.content.period.to) +
                                                                       " la scheda non avrebbe nessun giorno con un'ora. Niente e' cambiato.");
            if (par.persona.empty()) {
                kzero::TransportedPerson t;
                t.code = kzero::next_person_code(p, st.persone_ultimo, "PT-");
                t.name = *l.name;
                t.mark = segno;
                t.user = par.utente;
                t.from_file = false;
                st.persone.push_back(t);
                u.persona = t.code;
                u.persona_nuova = true;
            } else {
                u.persona = persona_viva(st, par.persona, Errore::PersonaNonAmmessa, "Niente e' cambiato.")->code;
            }
            kzero::PersonCard s;
            s.code = kzero::next_person_code(p, st.schede_ultimo, "SP-");
            s.client = ct.client;
            s.contract = kzero::Ref{ct.code, {}};
            s.number = l.number.value_or(std::string());
            s.year = anno;
            s.person = u.persona;
            kzero::RememberedPlaces ricordati(p);   // una scheda nuova non toglie niente
            kzero::add_person_version(s, versione_a_mano(e.content, {dal, e.content.period.to}, par.dal.has_value(), par), st.tolte, ricordati);
            u.scheda = s.code;
            u.versione = s.versions.back().number;
            u.valida = s.versions.back().valid;
            st.schede.push_back(std::move(s));
            u.toccati = {u.scheda, u.persona};
            c.nota = "scheda persona nuova " + u.scheda + " (persona " + u.persona + (u.persona_nuova ? ", nuova" : "") + ")";
            break;
        }
        case Azione::Cambia: {
            kzero::PersonCard& s = *scheda_in(st, par.scheda);
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Card);
            if (l.name || l.number || l.year)
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "Nome, numero e anno non si cambiano qui: il nome e' della persona (kzero "
                                                                   "cambia-persona); numero e anno sono la scheda del committente. Niente e' cambiato.");
            const kzero::Day dal = *par.dal;
            const kzero::PersonCardVersion* base = kzero::person_version_on(s, dal);
            if (!base) base = &s.versions.back();
            const kzero::Contract& ct = contratto_di(idx, s.contract.code, nullptr);
            const kzero::PersonEdit e = kzero::apply_person_lines(&base->content, l, p, idx, profilo_della(p, s), ct.company.code, s.year);
            if (e.fault != kzero::PersonEditFault::None)
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "La scheda " + s.code + " non si puo' cambiare: " + spiegazione_modifica(e, vista, l.escort_set) +
                                                                       ". Niente e' cambiato.");
            dal_nel_periodo(dal, e.content);
            if (!kzero::person_version_fits(&s, e.content, {dal, e.content.period.to}))
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "La versione nuova dal " + kzero::text_from_day(dal) + ", o quella di prima che "
                                                                   "finirebbe il giorno prima, non avrebbe nessun giorno con un'ora. Niente e' cambiato.");
            u.cosa = kzero::person_content_changes(base->content, e.content);
            kzero::RememberedPlaces ricordati(p);
            u.tolte = kzero::add_person_version(s, versione_a_mano(e.content, {dal, e.content.period.to}, true, par), st.tolte, ricordati);
            st.ricordati = ricordati.codes();
            u.ricordati = ricordati.now();
            u.scheda = s.code;
            u.versione = s.versions.back().number;
            u.valida = s.versions.back().valid;
            u.persona = s.person;
            u.toccati = {u.scheda, u.persona};
            c.nota = "scheda persona " + u.scheda + " cambiata a mano, versione " + std::to_string(u.versione);
            break;
        }
        case Azione::Togli: {
            const kzero::PersonCard& s = *scheda_in(st, par.scheda);
            u.scheda = s.code;
            u.persona = s.person;
            kzero::RememberedPlaces ricordati(p);
            const kzero::PersonCardRemoval r =
                kzero::remove_person_card(st.schede, st.tolte, u.scheda, par.tutte, par.riferimento, *par.data_sblocco, ricordati);
            if (r.refused)
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "L'ultima versione della scheda " + u.scheda + " ha tolto altre versioni "
                                                                   "(cominciavano dalla sua data in poi): non si possono rimettere. Si toglie solo "
                                                                   "tutta la scheda (--tutte). Niente e' cambiato.");
            u.tolte = r.removed;
            u.scheda_via = r.card_gone;
            u.ripresa = r.restored_version;
            u.ripresa_al = r.restored_to;
            if (r.card_gone) {
                const auto prima = st.sospensioni.size();
                st.sospensioni.erase(std::remove_if(st.sospensioni.begin(), st.sospensioni.end(), [&](const kzero::PersonSuspension& x) {
                                         return x.target == kzero::SuspensionTarget::Card && x.code == u.scheda;
                                     }),
                                     st.sospensioni.end());
                u.sospensioni_via = static_cast<int>(prima - st.sospensioni.size());
                const auto deroghe = st.deroghe.size();
                st.deroghe.erase(std::remove_if(st.deroghe.begin(), st.deroghe.end(), [&](const kzero::PersonDerogation& x) { return x.card == u.scheda; }),
                                 st.deroghe.end());
                u.deroghe_via = static_cast<int>(deroghe - st.deroghe.size());
                // K-040: i luoghi dei legami restano legati per sempre, prima di cancellare i legami (un ordine fisso).
                kzero::remember_link_places(ricordati, st.legami, u.scheda);
                // K-034 (cambio 11 dell'arbitro): mai legami di una scheda persona che non c'e'.
                for (auto it = st.legami.begin(); it != st.legami.end();)
                    if (it->card == u.scheda) {
                        u.legami_via += static_cast<int>(it->history.size());
                        it = st.legami.erase(it);
                    } else {
                        ++it;
                    }
            }
            st.ricordati = ricordati.codes();
            u.ricordati = ricordati.now();
            u.toccati = {u.scheda, u.persona};
            c.nota = "scheda persona tolta: " + u.scheda + (u.tolte.size() == 1 ? ", versione " : ", versioni ") + numeri_testo(u.tolte);
            break;
        }
        case Azione::Stessa:
        case Azione::Diverse: {
            kzero::TransportedPerson& a = *persona_viva(st, par.persona, Errore::PersonaNonAmmessa, "Niente e' cambiato.");
            kzero::TransportedPerson& b = *persona_viva(st, par.come, Errore::PersonaNonAmmessa, "Niente e' cambiato.");
            if (a.code == b.code)
                throw ErroreKZero(Errore::PersonaNonAmmessa, "--persona e --come sono la stessa persona. Niente e' cambiato.");
            u.persona = a.code;
            u.altra = b.code;
            if (azione == Azione::Diverse) {
                for (const kzero::PersonDecision& d : st.decisioni)
                    if (!d.same && ((d.person == a.code && d.other == b.code) || (d.person == b.code && d.other == a.code)))
                        throw ErroreKZero(Errore::PersonaNonAmmessa, "E' gia' scritto che " + a.code + " e " + b.code + " sono persone diverse. "
                                                                     "Niente e' cambiato.");
            } else {
                // Le schede passano all'altra persona; la persona resta, unita (il codice non torna mai).
                a.merged_into = b.code;
                for (kzero::PersonCard& s : st.schede)
                    if (s.person == a.code) {
                        s.person = b.code;
                        u.spostate.push_back(s.code);
                    }
            }
            kzero::PersonDecision d;
            d.person = a.code;
            d.other = b.code;
            d.same = azione == Azione::Stessa;
            d.mark = segno;
            d.user = par.utente;
            st.decisioni.push_back(d);
            u.toccati = {a.code, b.code};
            for (const kzero::Code& x : u.spostate) u.toccati.insert(x);
            c.nota = std::string(azione == Azione::Stessa ? "stessa persona: " : "persone diverse: ") + a.code + " e " + b.code;
            break;
        }
        case Azione::CambiaPersona: {
            kzero::TransportedPerson& t = *persona_viva(st, par.persona, Errore::PersonaNonAmmessa, "Niente e' cambiato.");
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Name);
            if (!l.name) throw ErroreKZero(Errore::PersonaNonAmmessa, "Manca la riga \"nome: ...\". Niente e' cambiato.");
            if (*l.name == t.name) throw ErroreKZero(Errore::PersonaNonAmmessa, "Il nome e' gia' quello. Niente e' cambiato.");
            t.name = *l.name;
            u.persona = t.code;
            u.cosa = {"nome"};
            u.toccati = {t.code};
            c.nota = "persona " + t.code + ": nome cambiato";
            break;
        }
        case Azione::Orario:
        case Azione::ChiFa:
        case Azione::OrarioTolto:
        case Azione::ChiFaTolto: {
            kzero::PersonCard& s = *scheda_in(st, par.scheda);
            const kzero::Day dal = *par.dal;
            u.scheda = s.code;
            u.persona = s.person;
            u.valida = kzero::DateRange{dal, dal};
            u.toccati = {s.code, s.person};
            const bool orario = azione == Azione::Orario || azione == Azione::OrarioTolto;
            if (azione == Azione::OrarioTolto || azione == Azione::ChiFaTolto) {
                std::size_t via = 0;
                if (orario) {
                    for (const kzero::PersonTimeChoice& x : s.times)
                        if (x.from == dal) u.giorni.push_back({x.day, {}, x.state, x.time, {}, {}});
                    via = s.times.size();
                    s.times.erase(std::remove_if(s.times.begin(), s.times.end(), [&](const kzero::PersonTimeChoice& x) { return x.from == dal; }), s.times.end());
                    via -= s.times.size();
                } else {
                    for (const kzero::PersonWhoChoice& x : s.who)
                        if (x.from == dal) u.giorni.push_back({x.day, {}, {}, {}, x.who, {}});
                    via = s.who.size();
                    s.who.erase(std::remove_if(s.who.begin(), s.who.end(), [&](const kzero::PersonWhoChoice& x) { return x.from == dal; }), s.who.end());
                    via -= s.who.size();
                }
                if (via == 0)
                    throw ErroreKZero(Errore::SceltaViaggioNonAmmessa, std::string("La scheda ") + s.code + " non ha scelte " +
                                                                           (orario ? "sull'orario" : "su chi fa il viaggio") + " dal " +
                                                                           kzero::text_from_day(dal) + ". Niente e' cambiato.");
                c.nota = "scheda persona " + s.code + (orario ? ": tolte scelte sull'orario" : ": tolte scelte su chi fa") + " dal " + kzero::text_from_day(dal);
                break;
            }
            const kzero::PersonCardVersion* v = kzero::person_version_on(s, dal);
            if (!v)
                throw ErroreKZero(Errore::SceltaViaggioNonAmmessa, "La scheda " + s.code + " non vale il " + kzero::text_from_day(dal) +
                                                                       ": una scelta comincia in un giorno in cui la scheda vale. Niente e' cambiato.");
            const kzero::PersonLines l = righe_lette(righe, orario ? kzero::PersonLinesMode::Times : kzero::PersonLinesMode::Who);
            const kzero::Contract& ct = contratto_di(idx, s.contract.code, nullptr);
            for (const kzero::PersonDayLine& d : giorni_della_scelta(l, *v, s, dal)) {
                GiornoScelto g;
                g.giorno = d.day;
                g.committente = v->content.reference(d.day);
                if (orario) {
                    kzero::PersonTimeChoice x;
                    x.day = d.day;
                    x.from = dal;
                    x.state = d.state;
                    if (d.state == kzero::PersonTimeState::Changed) x.time = d.time;
                    x.client_time = g.committente;
                    x.mark = segno;
                    x.user = par.utente;
                    s.times.erase(std::remove_if(s.times.begin(), s.times.end(), [&](const kzero::PersonTimeChoice& y) { return y.day == x.day && y.from == dal; }),
                                  s.times.end());
                    s.times.push_back(x);
                    g.stato = x.state;
                    g.orario = x.time;
                } else {
                    if (d.who.who == kzero::TripWho::Other && !d.who.company.empty()) {
                        if (!idx.company(d.who.company))
                            throw ErroreKZero(Errore::SceltaViaggioNonAmmessa, "L'azienda " + d.who.company + " non c'e' nel pacchetto (aziende.json). "
                                                                               "Niente e' cambiato.");
                        if (d.who.company == ct.company.code)
                            throw ErroreKZero(Errore::SceltaViaggioNonAmmessa, d.who.company + " e' la nostra ditta: si scrive \"nostra\". Niente e' "
                                                                               "cambiato.");
                    }
                    kzero::PersonWhoChoice x;
                    x.day = d.day;
                    x.from = dal;
                    x.who = d.who;
                    for (const kzero::PersonCompany& pc : v->content.companies) x.client_companies.push_back(pc.text);
                    x.mark = segno;
                    x.user = par.utente;
                    s.who.erase(std::remove_if(s.who.begin(), s.who.end(), [&](const kzero::PersonWhoChoice& y) { return y.day == x.day && y.from == dal; }),
                                s.who.end());
                    s.who.push_back(x);
                    g.chi = x.who;
                }
                u.giorni.push_back(g);
            }
            std::stable_sort(s.times.begin(), s.times.end(), [](const auto& a, const auto& b) { return a.day != b.day ? a.day < b.day : a.from < b.from; });
            std::stable_sort(s.who.begin(), s.who.end(), [](const auto& a, const auto& b) { return a.day != b.day ? a.day < b.day : a.from < b.from; });
            if (orario) finestra_delle_scelte(p, idx, s, dal, u.giorni, vista);
            c.nota = "scheda persona " + s.code + (orario ? ": scelte sull'orario" : ": scelte su chi fa") + " dal " + kzero::text_from_day(dal);
            break;
        }
        case Azione::Sospendi:
        case Azione::SospensioneTolta: {
            const int quanti = (!par.scheda.empty() ? 1 : 0) + (!par.persona.empty() ? 1 : 0) + (!par.luogo.empty() ? 1 : 0);
            if (quanti != 1)   // due insieme li rifiuta gia' la tabella dei parametri
                throw ErroreKZero(Errore::ParametroObbligatorio, "Serve cosa sospendere: --scheda, --persona oppure --luogo (uno solo).");
            kzero::PersonSuspension x;
            if (!par.scheda.empty()) {
                x.target = kzero::SuspensionTarget::Card;
                x.code = scheda_in(st, par.scheda)->code;
            } else if (!par.persona.empty()) {
                x.target = kzero::SuspensionTarget::Person;
                x.code = persona_viva(st, par.persona, Errore::SospensioneNonAmmessa, "Niente e' cambiato.")->code;
            } else {
                if (!idx.place(par.luogo))
                    throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "Il luogo '" + par.luogo + "' non c'e' nel pacchetto (luoghi.json).");
                x.target = kzero::SuspensionTarget::Place;
                x.code = par.luogo;
            }
            const kzero::Day dal = *par.dal;
            u.toccati = {x.code};
            if (azione == Azione::SospensioneTolta) {
                const auto it = std::find_if(st.sospensioni.begin(), st.sospensioni.end(), [&](const kzero::PersonSuspension& y) {
                    return y.target == x.target && y.code == x.code && y.range.from == dal;
                });
                if (it == st.sospensioni.end())
                    throw ErroreKZero(Errore::SospensioneNonAmmessa, std::string("Non c'e' una sospensione per ") + nome_per(x.target) + " " + x.code +
                                                                         " dal " + kzero::text_from_day(dal) + ". Niente e' cambiato.");
                u.sospensione = *it;
                st.sospensioni.erase(it);
                c.nota = std::string("sospensione tolta: ") + nome_per(x.target) + " " + x.code;
                break;
            }
            if (!par.al) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --al: l'ultimo giorno della sospensione.");
            if (*par.al < dal) throw ErroreKZero(Errore::SospensioneNonAmmessa, "--al e' prima di --dal. Niente e' cambiato.");
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Suspension);
            if (!l.reason)
                throw ErroreKZero(Errore::SospensioneNonAmmessa, "Manca la riga \"motivo: chiusura\" (o assenza, altro). Niente e' cambiato.");
            for (const kzero::PersonSuspension& y : st.sospensioni)
                if (y.target == x.target && y.code == x.code && y.range.from <= *par.al && y.range.to >= dal)
                    throw ErroreKZero(Errore::SospensioneNonAmmessa, "C'e' gia' una sospensione per " + std::string(nome_per(x.target)) + " " + x.code +
                                                                         " dal " + kzero::text_from_day(y.range.from) + " al " + kzero::text_from_day(y.range.to) +
                                                                         " che si sovrappone. Niente e' cambiato.");
            x.range = {dal, *par.al};
            x.reason = *l.reason;
            x.mark = segno;
            x.user = par.utente;
            st.sospensioni.push_back(x);
            std::stable_sort(st.sospensioni.begin(), st.sospensioni.end(), [](const auto& a, const auto& b) {
                return std::make_tuple(static_cast<int>(a.target), a.code, a.range.from) < std::make_tuple(static_cast<int>(b.target), b.code, b.range.from);
            });
            u.sospensione = x;
            c.nota = std::string("sospensione: ") + nome_per(x.target) + " " + x.code;
            break;
        }
        case Azione::Consegna:
        case Azione::ConsegnaTolta:
        case Azione::ConsegnaAccorciata: {
            const kzero::Code chi = persona_viva(st, par.persona, Errore::ConsegnaNonAmmessa, "Niente e' cambiato.")->code;
            const kzero::Day dal = *par.dal;
            u.persona = chi;
            u.toccati = {chi};
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Delivery);
            if (!l.direction) throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Manca la riga \"verso: andata\" (o ritorno). Niente e' cambiato.");
            if (azione != Azione::Consegna) {
                // K-033: dallo stesso giorno ci possono essere eccezioni in luoghi diversi: "luogo:" sceglie quella giusta.
                if (l.document || l.authorized_by || l.weekdays)
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Per togliere o accorciare un'eccezione bastano il verso e, se dal --dal ce n'e' piu' "
                                                                  "d'una, il luogo. Niente e' cambiato.");
                std::vector<std::size_t> trovate;
                for (std::size_t i = 0; i < st.consegne.size(); ++i) {
                    const kzero::DeliveryException& e = st.consegne[i];
                    if (e.known && e.person == chi && e.direction == *l.direction && e.range.from == dal && (!l.home || e.home) &&
                        (!l.place || (!e.home && e.place == *l.place)))
                        trovate.push_back(i);
                }
                if (trovate.empty())
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Non c'e' un'eccezione alla consegna per " + chi + " (" + nome_verso(*l.direction) +
                                                                      ") dal " + kzero::text_from_day(dal) + ". Niente e' cambiato.");
                if (trovate.size() > 1)
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa,
                                      (vede ? "Dal " + kzero::text_from_day(dal) + " ci sono " + std::to_string(trovate.size()) + " eccezioni alla consegna per " + chi +
                                                  " (" + nome_verso(*l.direction) + "): scrivi anche la riga \"luogo: ...\""
                                            : "Per " + chi + " (" + nome_verso(*l.direction) + ") dal " + kzero::text_from_day(dal) +
                                                  " serve anche la riga \"luogo: ...\"" + non_si_vede("quali eccezioni alla consegna ci sono")) +
                                          ". Niente e' cambiato.");
                kzero::DeliveryException& e = st.consegne[trovate.front()];
                if (azione == Azione::ConsegnaTolta) {
                    u.consegna = e;
                    st.consegne.erase(st.consegne.begin() + static_cast<std::ptrdiff_t>(trovate.front()));
                    c.nota = "eccezione alla consegna tolta: persona " + chi;
                    break;
                }
                // --fino-al: si accorcia soltanto (la revoca dell'autonomia); i giorni prima della fine nuova non cambiano.
                const kzero::Day fino = *par.fino_al;
                if (fino < e.range.from)
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "--fino-al (" + kzero::text_from_day(fino) + ") e' prima del primo giorno dell'eccezione" +
                                                                      (vede ? " (" + kzero::text_from_day(e.range.from) + ")" : non_si_vede("quale giorno")) +
                                                                      ": per toglierla tutta, --togli. Niente e' cambiato.");
                if (fino >= e.range.to)
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Un'eccezione si accorcia soltanto: --fino-al deve essere prima del suo ultimo giorno" +
                                                                      (vede ? " (" + kzero::text_from_day(e.range.to) + ")" : non_si_vede("quale giorno")) +
                                                                      ". Per allungarla, un'eccezione nuova con il documento. Niente e' cambiato.");
                u.al_prima = e.range.to;
                e.shortened.push_back(kzero::Shortening{e.range.to, segno, par.utente});
                e.range.to = fino;
                u.consegna = e;
                c.nota = "eccezione alla consegna accorciata: persona " + chi;
                break;
            }
            if (!par.al) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --al: l'ultimo giorno dell'eccezione (vale solo nel suo periodo).");
            if (*par.al < dal) throw ErroreKZero(Errore::ConsegnaNonAmmessa, "--al e' prima di --dal. Niente e' cambiato.");
            std::vector<std::string> mancano;
            if (!l.place && !l.home) mancano.push_back("luogo");
            if (!l.document) mancano.push_back("documento");
            if (!l.authorized_by) mancano.push_back("autorizzata da");
            if (!mancano.empty())
                throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Mancano le righe: " + elenco_testo(mancano) + ". Un'eccezione alla consegna si scrive "
                                                              "sempre con il luogo, il documento e chi l'ha autorizzata. Niente e' cambiato.");
            if (l.place && !idx.place(*l.place))
                throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Il luogo " + *l.place + " non c'e' nel pacchetto (luoghi.json). Niente e' cambiato.");
            std::optional<kzero::Weekdays> giorni;   // K-033: nessuno = tutti
            if (l.weekdays && !l.all_days) {
                kzero::Weekdays g;
                for (kzero::Weekday w : *l.weekdays) g.add(w);
                giorni = g;
            }
            // K-033: si sovrappone un'eccezione della stessa persona, verso e luogo, in un giorno in comune.
            for (const kzero::DeliveryException& e : st.consegne)
                if (e.known && e.person == chi && e.direction == *l.direction && e.home == l.home && (l.home || e.place == *l.place) &&
                    kzero::first_common_day(e.range, e.days, {dal, *par.al}, giorni))
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "C'e' gia' un'eccezione alla consegna per " + chi + " (" + nome_verso(*l.direction) +
                                                                      ", stesso luogo) che si sovrappone" +
                                                                      (vede ? ", dal " + kzero::text_from_day(e.range.from) + " al " + kzero::text_from_day(e.range.to)
                                                                            : non_si_vede("quando vale")) + ". Niente e' cambiato.");
            kzero::DeliveryException e;
            e.person = chi;
            e.direction = *l.direction;
            e.home = l.home;
            e.place = l.place.value_or(std::string());
            e.days = giorni;
            e.document = *l.document;
            e.authorized_by = *l.authorized_by;
            e.range = {dal, *par.al};
            e.mark = segno;
            e.user = par.utente;
            st.consegne.push_back(e);
            std::stable_sort(st.consegne.begin(), st.consegne.end(), [](const auto& a, const auto& b) {
                return std::make_tuple(a.person, static_cast<int>(a.direction), a.range.from) <
                       std::make_tuple(b.person, static_cast<int>(b.direction), b.range.from);
            });
            u.consegna = e;
            c.nota = "eccezione alla consegna: persona " + chi;
            break;
        }
        case Azione::Deroga:
        case Azione::DerogaTolta: {
            kzero::PersonCard& s = *scheda_in(st, par.scheda);
            const kzero::Day dal = *par.dal;
            u.scheda = s.code;
            u.persona = s.person;
            u.toccati = {s.code, s.person};
            if (azione == Azione::DerogaTolta) {
                const auto it = std::find_if(st.deroghe.begin(), st.deroghe.end(), [&](const kzero::PersonDerogation& g) {
                    return g.known && g.card == s.code && g.range.from == dal;
                });
                if (it == st.deroghe.end())
                    throw ErroreKZero(Errore::DerogaNonAmmessa, "La scheda " + s.code + " non ha una deroga dal " + kzero::text_from_day(dal) +
                                                                    ". Niente e' cambiato.");
                u.deroga = *it;
                st.deroghe.erase(it);
                c.nota = "deroga tolta: scheda persona " + s.code;
                break;
            }
            if (!par.al) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --al: l'ultimo giorno della deroga (vale solo nel suo periodo).");
            if (*par.al < dal) throw ErroreKZero(Errore::DerogaNonAmmessa, "--al e' prima di --dal. Niente e' cambiato.");
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Derogation);
            std::vector<std::string> mancano;
            if (!l.weekdays) mancano.push_back("giorni");
            if (!l.from_time) mancano.push_back("dalle");
            if (!l.to_time) mancano.push_back("alle");
            if (!l.motive) mancano.push_back("motivo");
            if (!l.authorized_by) mancano.push_back("autorizzata da");
            if (!mancano.empty())
                throw ErroreKZero(Errore::DerogaNonAmmessa, "Mancano le righe: " + elenco_testo(mancano) + ". Una deroga si scrive sempre con i "
                                                            "giorni, la finestra (dalle, alle), il motivo e chi l'ha autorizzata. Niente e' cambiato.");
            if (*l.from_time > *l.to_time)
                throw ErroreKZero(Errore::DerogaNonAmmessa, "\"dalle\" (" + ora_testo(*l.from_time) + ") e' dopo \"alle\" (" + ora_testo(*l.to_time) +
                                                                "). Niente e' cambiato.");
            // I giorni della settimana: quelli scritti, o "tutti" quelli che la scheda ha nel periodo della deroga; ognuno deve essere un giorno
            // della scheda in quel periodo.
            std::set<kzero::Weekday> della_scheda;
            for (kzero::Day d = dal; d <= *par.al && della_scheda.size() < 7; ++d)
                if (const kzero::PersonCardVersion* v = kzero::person_version_on(s, d))
                    if (v->content.has_day(kzero::weekday_of(d))) della_scheda.insert(kzero::weekday_of(d));
            std::vector<kzero::Weekday> giorni = l.all_days ? std::vector<kzero::Weekday>(della_scheda.begin(), della_scheda.end()) : *l.weekdays;
            if (giorni.empty())
                throw ErroreKZero(Errore::DerogaNonAmmessa, "La scheda " + s.code + " non ha viaggi dal " + kzero::text_from_day(dal) + " al " +
                                                                kzero::text_from_day(*par.al) + ". Niente e' cambiato.");
            for (kzero::Weekday w : giorni)
                if (!della_scheda.count(w))
                    throw ErroreKZero(Errore::DerogaNonAmmessa, "La scheda " + s.code + " non ha viaggi il " + giorno_testo(w) + " dal " +
                                                                    kzero::text_from_day(dal) + " al " + kzero::text_from_day(*par.al) +
                                                                    ". Niente e' cambiato.");
            kzero::PersonDerogation g;
            g.card = s.code;
            for (kzero::Weekday w : giorni) g.days.add(w);
            g.range = {dal, *par.al};
            g.from_time = *l.from_time;
            g.to_time = *l.to_time;
            g.reason = *l.motive;
            g.authorized_by = *l.authorized_by;
            g.mark = segno;
            g.user = par.utente;
            for (const kzero::PersonDerogation& x : st.deroghe)
                if (x.known && x.card == s.code && x.range.from <= g.range.to && x.range.to >= g.range.from)
                    for (kzero::Weekday w : giorni)
                        if (x.days.has(w))
                            throw ErroreKZero(Errore::DerogaNonAmmessa, "C'e' gia' una deroga della scheda " + s.code + " che si sovrappone" +
                                                                            (vede ? ", il " + giorno_testo(w) + ", dal " + kzero::text_from_day(x.range.from) + " al " +
                                                                                        kzero::text_from_day(x.range.to)
                                                                                  : non_si_vede("quando vale")) + ". Niente e' cambiato.");
            // La finestra della deroga nei giorni del suo periodo: mai oltre l'orario del centro; deve servire almeno in un giorno.
            bool serve = false;
            for (kzero::Day d = dal; d <= *par.al; ++d) {
                if (!g.days.has(kzero::weekday_of(d))) continue;
                const std::optional<kzero::PersonTripDay> t = kzero::person_trip(p, idx, s, d);
                if (!t || !t->runs() || t->who.who == kzero::TripWho::Other) continue;
                ++u.deroga_viaggi;
                const kzero::TripWindow w = kzero::trip_window(idx, s, *t->version, d);
                const kzero::DerogationDay r = kzero::derogation_on(g, w);
                if (r.beyond_hard)
                    throw ErroreKZero(Errore::DerogaNonAmmessa, "La finestra della deroga (" + ora_testo(g.from_time) + "-" + ora_testo(g.to_time) +
                                                                    ") esce dall'orario del centro il " + kzero::text_from_day(d) + " (" +
                                                                    giorno_testo(kzero::weekday_of(d)) + ") [" + regola_testo(w) +
                                                                    "]: nessuna deroga supera l'orario del centro. Niente e' cambiato.");
                serve = serve || r.needed || r.unknown;
            }
            if (!serve)
                throw ErroreKZero(Errore::DerogaNonAmmessa,
                                  u.deroga_viaggi == 0
                                      ? "La scheda " + s.code + " non ha viaggi nei giorni della deroga, dal " + kzero::text_from_day(dal) + " al " +
                                            kzero::text_from_day(*par.al) + " (sospesi, chiusi per il calendario o fatti da un'altra ditta): la deroga "
                                                                            "non serve. Niente e' cambiato."
                                      : "La deroga non serve: nei suoi giorni la regola ammette gia' tutta la finestra " + ora_testo(g.from_time) + "-" +
                                            ora_testo(g.to_time) + ". Niente e' cambiato.");
            st.deroghe.push_back(g);
            std::stable_sort(st.deroghe.begin(), st.deroghe.end(), [](const auto& a, const auto& b) {
                return std::make_tuple(a.card, a.range.from) < std::make_tuple(b.card, b.range.from);
            });
            u.deroga = g;
            c.nota = "deroga: scheda persona " + s.code;
            break;
        }
        // --- K-037: il visto sull'ora ---------------------------------------------------------------------------------------------------
        case Azione::OrarioVisto:
        case Azione::OrarioVistoTolto: {
            kzero::PersonCard& s = *scheda_in(st, par.scheda);
            const kzero::Weekday giorno = *kzero::person_weekday_from(par.giorno);
            const kzero::Day dal = *par.dal;
            u.scheda = s.code;
            u.persona = s.person;
            u.toccati = {s.code, s.person};
            const auto stesso = [&](const kzero::PersonTimeSeen& x) { return x.day == giorno && x.from == dal; };
            const std::string quale = "il " + giorno_testo(giorno) + " dal " + kzero::text_from_day(dal);
            if (azione == Azione::OrarioVistoTolto) {
                const auto it = std::find_if(s.times_seen.begin(), s.times_seen.end(), stesso);
                if (it == s.times_seen.end())
                    throw ErroreKZero(Errore::VistoOraNonAmmesso, "La scheda " + s.code + " non ha un visto sull'ora " + quale + ". Niente e' cambiato.");
                u.visto_ora = VistoOra{*it, std::nullopt, false, std::nullopt};
                // Il visto se ne va con il suo motivo: il file si riscrive senza, e la cassaforte con lui (DECISIONI.md, K-037).
                s.times_seen.erase(it);
                c.nota = "visto sull'ora tolto: scheda persona " + s.code;
                break;
            }
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::TimeSeen);
            if (!l.motive || l.motive->empty())
                throw ErroreKZero(Errore::VistoOraNonAmmesso, "Manca il motivo (riga \"motivo: ...\"): un visto sull'ora si scrive sempre con il perche'. "
                                                              "Niente e' cambiato.");
            if (std::any_of(s.times_seen.begin(), s.times_seen.end(), stesso))
                throw ErroreKZero(Errore::VistoOraNonAmmesso, "La scheda " + s.code + " ha gia' un visto sull'ora " + quale + ": per cambiarlo, prima si "
                                                              "toglie (--togli). Niente e' cambiato.");
            // Le ore vengono dal primo giorno valido da --dal (dal pacchetto com'e': il visto non cambia ne' i legami ne' gli orari).
            const kzero::PersonCard* k = nullptr;
            for (const kzero::PersonCard& x : p.person_cards)
                if (x.code == s.code) k = &x;
            const kzero::PointsCalendar cal(p, idx);
            const std::optional<kzero::LinkTimeDay> g = kzero::first_link_time_day(p, idx, cal, *k, giorno, dal);
            if (!g)
                throw ErroreKZero(Errore::VistoOraNonAmmesso, "Dal " + kzero::text_from_day(dal) + " nessun " + giorno_testo(giorno) + " della scheda " +
                                                              s.code + " ha il legame che vale (la persona viaggia con la nostra ditta, o da "
                                                              "decidere, e il legame conta): non c'e' un'ora da vedere. Niente e' cambiato.");
            if (g->outcome != kzero::LinkTimeOutcome::Different) {
                const std::optional<kzero::LinkTimeDay> dopo = kzero::first_different_day(p, idx, cal, *k, giorno, g->day + 1);
                throw ErroreKZero(Errore::VistoOraNonAmmesso,
                                  "Il primo giorno valido da --dal, il " + kzero::text_from_day(g->day) + ", non ha l'ora diversa: " +
                                      esito_ora_testo(g->outcome, g->lw, g->ld.version->content.direction == kzero::Direction::Outbound) + ". " +
                                      (dopo ? "Il primo " + giorno_testo(giorno) + " con l'ora diversa e' il " + kzero::text_from_day(dopo->day) +
                                                  ": si scrive --dal " + kzero::text_from_day(dopo->day) + "."
                                            : "Da li' in poi nessun " + giorno_testo(giorno) + " della scheda ha l'ora diversa.") +
                                      " Niente e' cambiato.");
            }
            // La scheda e il passaggio dell'ora (K-039: con la catena la scheda B e il suo passaggio al centro): la stessa strada dell'avviso.
            const std::optional<kzero::LinkTimeCard> x = kzero::link_time_card(g->ld);
            if (!x) throw std::logic_error("orario-visto: l'ora diversa senza la scheda dell'ora");
            kzero::PersonTimeSeen v;
            v.day = giorno;
            v.from = dal;
            v.card_id = x->card_id;
            v.place = x->passage.place;
            v.occurrence = x->passage.occurrence;
            v.card_time = *g->lw.card_time;
            v.company_time = *g->lw.person_time;
            v.reason = *l.motive;
            v.mark = segno;
            v.user = par.utente;
            s.times_seen.push_back(v);
            std::stable_sort(s.times_seen.begin(), s.times_seen.end(), [](const kzero::PersonTimeSeen& a, const kzero::PersonTimeSeen& b) {
                return std::make_pair(static_cast<int>(a.day), a.from) < std::make_pair(static_cast<int>(b.day), b.from);
            });
            u.visto_ora = VistoOra{v, g->day, g->lw.outcome == kzero::LinkWindowOutcome::OutsideHard, x->part_b};
            c.nota = "visto sull'ora: scheda persona " + s.code;
            break;
        }
        // --- K-033: la casa ---------------------------------------------------------------------------------------------------------
        case Azione::Casa: {
            const kzero::TransportedPerson& t = *persona_viva(st, par.persona, Errore::CasaNonAmmessa, "Niente e' cambiato.");
            const kzero::Code chi = t.code;
            const kzero::Day dal = *par.dal;
            u.persona = chi;
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Home);
            if (!l.home_code && !l.home_none)
                throw ErroreKZero(Errore::CasaNonAmmessa, "Manca la riga \"casa: CODICE\" (una casa del pacchetto, o un codice nuovo con le righe "
                                                          "dell'indirizzo) oppure \"casa: nessuna\". Niente e' cambiato.");
            if (l.home_none && l.address_lines.any())
                throw ErroreKZero(Errore::CasaNonAmmessa, "Con \"casa: nessuna\" non si scrive un indirizzo. Niente e' cambiato.");
            if (l.home_code) {
                if (const kzero::Place* luogo = idx.place(*l.home_code)) {
                    if (l.address_lines.any())
                        throw ErroreKZero(Errore::CasaNonAmmessa, "La casa " + *l.home_code + " c'e' gia': il suo indirizzo si corregge con kzero "
                                                                  "indirizzo-casa --casa " + *l.home_code + " (vale per tutti i giorni). Niente e' cambiato.");
                    if (!luogo->is_private)
                        throw ErroreKZero(Errore::CasaNonAmmessa, *l.home_code + " e' un luogo pubblico: la casa e' sempre un luogo privato porta a porta "
                                                                  "(una fermata dove la persona sale o scende si scrive come punto fuori casa: kzero "
                                                                  "punto-persona). Niente e' cambiato.");
                    if (luogo->type != kzero::PlaceType::DoorToDoor)
                        throw ErroreKZero(Errore::CasaNonAmmessa, *l.home_code + " e' il ricovero di un mezzo presso un'abitazione, non una casa porta a "
                                                                  "porta. Niente e' cambiato.");
                } else {
                    u.campi = luogo_nuovo(st, vecchia, *l.home_code, l.address_lines, t.name, Errore::CasaNonAmmessa, "casa");
                    u.luogo_nuovo = true;
                }
                u.luogo = *l.home_code;
            }
            const std::vector<kzero::Code> gruppo = kzero::person_group(p, chi);
            const auto del_gruppo = [&](const kzero::PersonHome& e) {
                bool si = std::find(gruppo.begin(), gruppo.end(), e.person) != gruppo.end();
                for (const kzero::Code& a : e.also_for) si = si || std::find(gruppo.begin(), gruppo.end(), a) != gruppo.end();
                return si;
            };
            kzero::HomeOfDay nuova;
            nuova.state = l.home_none ? kzero::HomeState::None : kzero::HomeState::Home;
            if (l.home_code) nuova.home = *l.home_code;
            bool dopo = false;
            for (const kzero::PersonHome& e : st.case_) dopo = dopo || (!e.replaced && e.from >= dal && del_gruppo(e));
            if (!dopo && kzero::person_home_on(p, chi, dal) == nuova)
                throw ErroreKZero(Errore::CasaNonAmmessa, "Dal " + kzero::text_from_day(dal) + " la casa di " + chi + " e' gia' " +
                                                              (l.home_none ? std::string("\"nessuna\"") : *l.home_code) + ": niente cambia. Niente e' cambiato.");
            kzero::PersonHome e;
            e.person = chi;
            e.from = dal;
            if (l.home_code) e.home = *l.home_code;
            for (const kzero::Code& x : gruppo)
                if (x != chi) e.also_for.push_back(x);
            e.mark = segno;
            e.user = par.utente;
            // Le voci con un dal uguale o dopo (della persona e delle persone unite a lei) sono sostituite: i giorni prima non cambiano.
            for (kzero::PersonHome& x : st.case_)
                if (!x.replaced && x.from >= dal && del_gruppo(x)) {
                    x.replaced = segno;
                    ++u.case_sostituite;
                }
            st.case_.push_back(e);
            u.casa = e;
            u.toccati = {chi};
            for (const kzero::Code& x : gruppo) u.toccati.insert(x);
            if (!u.luogo.empty()) u.toccati.insert(u.luogo);
            for (const kzero::PersonCard& s : st.schede)
                if (u.toccati.count(s.person)) u.toccati.insert(s.code);
            c.nota = "casa: persona " + chi;
            break;
        }
        case Azione::Indirizzo: {
            const kzero::Place* luogo = idx.place(par.casa);
            if (!luogo || !luogo->is_private || luogo->type != kzero::PlaceType::DoorToDoor)
                throw ErroreKZero(Errore::CasaNonAmmessa, "'" + par.casa + "' non e' una casa porta a porta del pacchetto (luoghi.json, luoghi privati). "
                                                                           "Niente e' cambiato.");
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Address);
            if (!l.address_lines.any())
                throw ErroreKZero(Errore::CasaNonAmmessa, "Nessuna riga dell'indirizzo sull'ingresso (es. \"via: ...\", \"civico: 12\"; una riga con il "
                                                          "valore vuoto toglie il campo). Niente e' cambiato.");
            JsonDati* x = luogo_privato_in(luoghi_di(st, vecchia), par.casa);
            if (!x) throw std::logic_error("casa del pacchetto che non c'e' in luoghi.json");
            u.campi = indirizzo_su(*x, l.address_lines);
            indirizzo_in_forma(*x, Errore::CasaNonAmmessa, l.address_lines.legacy && !l.address_lines.legacy->empty());
            if (u.campi.empty())
                throw ErroreKZero(Errore::CasaNonAmmessa, "L'indirizzo della casa " + par.casa + " e' gia' cosi': niente cambia. Niente e' cambiato.");
            luoghi_alla_versione(*st.luoghi);
            kzero::AddressWritten w;
            w.home = par.casa;
            w.fields = u.campi;
            w.mark = segno;
            w.user = par.utente;
            st.scritti.push_back(w);
            u.luogo = par.casa;
            u.toccati = {par.casa};
            for (const kzero::PersonHome& e : st.case_)
                if (e.home && *e.home == par.casa) u.toccati.insert(e.person);
            for (const kzero::PersonCard& s : st.schede)
                if (u.toccati.count(s.person)) u.toccati.insert(s.code);
            c.nota = "indirizzo corretto: casa " + par.casa;
            break;
        }
        case Azione::IndirizzoVisto:
        case Azione::IndirizzoVistoTolto: {
            if (par.versione < 0) throw ErroreKZero(Errore::ValoreScrittoMale, "--versione e' un numero da 1 in su.");
            const kzero::PersonCard& s = *scheda_in(st, par.scheda);
            const kzero::PersonCardVersion* v = nullptr;
            for (const kzero::PersonCardVersion& x : s.versions)
                if (par.versione > 0 ? x.number == par.versione : (!v || x.number > v->number)) v = &x;
            if (!v)
                throw ErroreKZero(Errore::CasaNonAmmessa, "La scheda " + s.code + " non ha la versione " + std::to_string(par.versione) +
                                                              ". Niente e' cambiato.");
            u.scheda = s.code;
            u.versione = v->number;
            u.persona = s.person;
            u.toccati = {s.code, s.person};
            if (azione == Azione::IndirizzoVistoTolto) {
                for (auto it = st.visti.begin(); it != st.visti.end();) {
                    if (it->card == s.code && it->version == v->number) {
                        u.case_viste.push_back(it->home);
                        it = st.visti.erase(it);
                    } else {
                        ++it;
                    }
                }
                if (u.case_viste.empty())
                    throw ErroreKZero(Errore::CasaNonAmmessa, "La versione " + std::to_string(v->number) + " della scheda " + s.code +
                                                                  " non ha un \"visto\" sull'indirizzo. Niente e' cambiato.");
                c.nota = "visto tolto: scheda persona " + s.code;
                break;
            }
            const std::vector<kzero::AddressDiff> diversi = kzero::file_address_differs(p, idx, s, *v);
            if (diversi.empty())
                throw ErroreKZero(Errore::CasaNonAmmessa, "La versione " + std::to_string(v->number) + " della scheda " + s.code +
                                                              " non scrive un indirizzo diverso da quello della casa della persona (K-CTR-232): non c'e' "
                                                              "niente da segnare. Niente e' cambiato.");
            for (const kzero::AddressDiff& a : diversi) {
                if (a.seen) continue;
                kzero::AddressSeen x;
                x.card = s.code;
                x.version = v->number;
                x.home = a.home;
                x.mark = segno;
                x.user = par.utente;
                st.visti.push_back(x);
                u.case_viste.push_back(a.home);
            }
            if (u.case_viste.empty())
                throw ErroreKZero(Errore::CasaNonAmmessa, "La versione " + std::to_string(v->number) + " della scheda " + s.code +
                                                              " ha gia' il \"visto\" per ogni casa. Niente e' cambiato.");
            c.nota = "indirizzo visto: scheda persona " + s.code;
            break;
        }
        // --- K-033: il punto fuori casa ------------------------------------------------------------------------------------------------
        case Azione::Punto: {
            if (par.persona.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --persona (o --punto per un punto che c'e').");
            if (!par.dal) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: il primo giorno del punto.");
            if (!par.al) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --al: l'ultimo giorno del punto (vale solo nel suo periodo).");
            const kzero::TransportedPerson& t = *persona_viva(st, par.persona, Errore::PuntoPersonaNonAmmesso, "Niente e' cambiato.");
            const kzero::Code chi = t.code;
            const kzero::DateRange periodo{*par.dal, *par.al};
            if (periodo.to < periodo.from) throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "--al e' prima di --dal. Niente e' cambiato.");
            u.persona = chi;
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Point);
            if (!l.direction) throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Manca la riga \"verso: andata\" (o ritorno). Niente e' cambiato.");
            if (!l.place)
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Manca la riga \"luogo: CODICE\" (una fermata, un altro luogo, o un codice nuovo con le righe "
                                                           "dell'indirizzo). Niente e' cambiato.");
            const bool andata = *l.direction == kzero::Direction::Outbound;
            std::string minuscolo = *l.place;
            std::transform(minuscolo.begin(), minuscolo.end(), minuscolo.begin(), [](unsigned char x) { return static_cast<char>(std::tolower(x)); });
            if (minuscolo == "casa")
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Il punto e' fuori casa: \"luogo:\" e' il codice di una fermata, di un altro luogo o di un luogo "
                                                           "nuovo. Niente e' cambiato.");
            const bool c_e_documento = l.document || l.authorized_by;
            if (c_e_documento && (!l.document || !l.authorized_by))
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "\"documento:\" e \"autorizzata da:\" vanno insieme. Niente e' cambiato.");
            if (l.delivery_none && *l.delivery_none && andata)
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "\"consegna: nessuno\" vale solo al ritorno (dove la persona scende): all'andata la persona sale. "
                                                           "Niente e' cambiato.");
            if (!andata && !c_e_documento)
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Per scendere fuori casa serve sempre il documento della famiglia: scrivi \"documento: ...\" "
                                                           "e \"autorizzata da: ...\". Niente e' cambiato.");
            kzero::PersonPoint pt;
            pt.person = chi;
            pt.direction = *l.direction;
            if (l.weekdays && !l.all_days) {
                kzero::Weekdays g;
                for (kzero::Weekday w : *l.weekdays) g.add(w);
                pt.days = g;
            }
            pt.range = periodo;
            pt.place = *l.place;
            pt.document_known = true;
            pt.has_document = c_e_documento;
            if (c_e_documento) {
                pt.document = *l.document;
                pt.authorized_by = *l.authorized_by;
            }
            pt.mark = segno;
            pt.user = par.utente;
            // I viaggi che passano dal punto e la regola dei regolamenti (sulle schede di oggi: il luogo non serve).
            const kzero::PointUse uso = kzero::person_point_use(p, idx, pt);
            if (!uso.trips)
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Nessun viaggio di " + chi + " (" + nome_verso(pt.direction) + ", nei giorni e nel periodo del "
                                                                                          "punto) parte da casa o arriva a casa: il punto non servirebbe. "
                                                                                          "Niente e' cambiato.");
            for (const kzero::PersonPoint& x : st.punti)
                if (person_now(p, x.person) == chi && x.person == chi && x.direction == pt.direction)
                    if (const std::optional<kzero::Day> d = kzero::first_common_day(x.range, x.days, pt.range, pt.days))
                        throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "C'e' gia' il punto " + x.code + " (" + nome_verso(x.direction) + ", dal " +
                                                                       kzero::text_from_day(x.range.from) + " al " + kzero::text_from_day(x.range.to) +
                                                                       ") che vale anche il " + kzero::text_from_day(*d) +
                                                                       ": si sovrappone (si accorcia con --punto " + x.code + " --fino-al, o si toglie). "
                                                                       "Niente e' cambiato.");
            if (const kzero::Place* luogo = idx.place(pt.place)) {
                if (l.address_lines.any())
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Il luogo " + pt.place + " c'e' gia': l'indirizzo di una casa si corregge con kzero "
                                                               "indirizzo-casa. Niente e' cambiato.");
                if (luogo->type == kzero::PlaceType::ExternalShelter)
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, pt.place + " e' il ricovero di un mezzo, non un punto dove salire o scendere. Niente "
                                                                          "e' cambiato.");
                bool sempre_casa = true;
                for (const kzero::HomeSpan& h : kzero::person_home_spans(p, chi, pt.range))
                    sempre_casa = sempre_casa && h.home.state == kzero::HomeState::Home && h.home.home == pt.place;
                if (sempre_casa)
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, pt.place + " e' la casa di " + chi + " in tutti i giorni del punto: il punto e' fuori "
                                                                                                     "casa. Niente e' cambiato.");
            } else {
                u.campi = luogo_nuovo(st, vecchia, pt.place, l.address_lines, t.name, Errore::PuntoPersonaNonAmmesso, "punto");
                u.luogo_nuovo = true;
                u.luogo = pt.place;
            }
            // Salire fuori casa: il documento lo chiede il regolamento del contratto della scheda; con piu' schede vince la regola piu' severa.
            if (andata && !c_e_documento && uso.rule == kzero::BoardingDocument::Required) {
                const kzero::PersonCard& s = *uso.required_by;
                const kzero::Contract* ct = idx.contract(s.contract.code);
                const kzero::Regulation* r = ct ? idx.regulation(ct->regulation.code) : nullptr;
                std::string fonte;
                if (r && r->boarding_outside) {
                    const kzero::RuleSource& f = r->boarding_outside->source;
                    fonte = (f.document.empty() ? std::string("punto ") : f.document + ", punto ") + f.point;
                    if (f.point.empty()) fonte = f.document;
                }
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso,
                                  "Il regolamento " + (r ? r->code : std::string("?")) + (fonte.empty() ? "" : " (" + fonte + ")") + " del contratto " +
                                      s.contract.code + " (scheda " + s.code + ") chiede il documento per salire fuori casa (\"obbligatorio\"). Prima: 1) "
                                      "il documento firmato da chi puo' autorizzarlo; 2) il punto, con le righe \"documento: ...\" e \"autorizzata da: "
                                      "...\". Niente e' cambiato.");
            }
            pt.code = kzero::next_person_code(p, st.punti_ultimo, "PU-");
            if (l.delivery_none && *l.delivery_none) {   // al ritorno: l'eccezione alla consegna legata, nello stesso luogo, giorni e periodo
                kzero::DeliveryException e;
                e.person = chi;
                e.direction = kzero::Direction::Return;
                e.place = pt.place;
                e.days = pt.days;
                e.document = pt.document;
                e.authorized_by = pt.authorized_by;
                e.range = pt.range;
                e.point = pt.code;
                e.mark = segno;
                e.user = par.utente;
                for (const kzero::DeliveryException& x : st.consegne)
                    if (x.known && x.person == chi && x.direction == e.direction && !x.home && x.place == e.place &&
                        kzero::first_common_day(x.range, x.days, e.range, e.days))
                        throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "C'e' gia' un'eccezione alla consegna per " + chi + " nello stesso luogo che si sovrappone" +
                                                                       (vede ? ", dal " + kzero::text_from_day(x.range.from) + " al " + kzero::text_from_day(x.range.to)
                                                                             : non_si_vede("quando vale")) + ". Niente e' cambiato.");
                st.consegne.push_back(e);
                std::stable_sort(st.consegne.begin(), st.consegne.end(), [](const auto& a, const auto& b) {
                    return std::make_tuple(a.person, static_cast<int>(a.direction), a.range.from) <
                           std::make_tuple(b.person, static_cast<int>(b.direction), b.range.from);
                });
                u.consegna = e;
            }
            st.punti.push_back(pt);
            u.punto = pt;
            u.toccati = {chi, pt.code};
            if (!u.luogo.empty()) u.toccati.insert(u.luogo);
            c.nota = "punto fuori casa: persona " + chi;
            break;
        }
        case Azione::PuntoCompletato:
        case Azione::PuntoTolto:
        case Azione::PuntoAccorciato: {
            const auto it = std::find_if(st.punti.begin(), st.punti.end(), [&](const kzero::PersonPoint& x) { return x.code == par.punto; });
            if (it == st.punti.end())
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Il punto '" + par.punto + "' non c'e' nel pacchetto (schede_persona.json). Niente e' cambiato.");
            kzero::PersonPoint& pt = *it;
            u.persona = pt.person;
            u.toccati = {pt.person, pt.code};
            std::vector<kzero::DeliveryException*> legate;
            for (kzero::DeliveryException& e : st.consegne)
                if (e.known && e.point == pt.code) legate.push_back(&e);
            if (azione == Azione::PuntoCompletato) {
                const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Point);
                if (l.direction || l.place || l.weekdays || l.delivery_none || l.address_lines.any())
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Con --punto si scrivono soltanto \"documento:\" e \"autorizzata da:\" (per il resto, un punto "
                                                               "nuovo). Niente e' cambiato.");
                if (!l.document || !l.authorized_by)
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Servono le righe \"documento: ...\" e \"autorizzata da: ...\". Niente e' cambiato.");
                if (pt.has_document)
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, (vede ? "Il punto " + pt.code + " ha gia' il documento"
                                                                            : "Il documento del punto " + pt.code + " non si puo' completare" + non_si_vede("se c'e' gia'")) +
                                                                                       ": per un documento nuovo, si accorcia il punto (--fino-al) e se ne scrive "
                                                                                       "uno nuovo dal giorno dopo. Niente e' cambiato.");
                pt.has_document = true;
                pt.document = *l.document;
                pt.authorized_by = *l.authorized_by;
                u.punto = pt;
                c.nota = "documento del punto: " + pt.code;
                break;
            }
            if (azione == Azione::PuntoTolto) {
                if (!legate.empty())
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Al punto " + pt.code + " e' legata un'eccezione alla consegna: prima si toglie quella (kzero "
                                                                   "consegna-persona --persona " + legate.front()->person + " --dal " +
                                                                   (vede ? kzero::text_from_day(legate.front()->range.from) : std::string("GIORNO")) +
                                                                   " --togli, con \"verso: ritorno\")" + (vede ? "" : non_si_vede("da quando vale")) +
                                                                   ". Niente e' cambiato.");
                u.punto = pt;
                const kzero::Code luogo = pt.place;
                st.punti.erase(it);
                // K-034, punto 0 (E1): il luogo privato del punto se ne va se nessuno lo usa piu', resta se e' ancora legato, se no rifiuto.
                if (const std::optional<bool> tolto = luogo_del_punto_tolto(st, vecchia, luogo, par.punto)) {
                    u.luogo = luogo;
                    u.luogo_tolto = *tolto;
                    u.luogo_ricordato = std::find(st.ricordati.begin(), st.ricordati.end(), luogo) != st.ricordati.end();
                    u.toccati.insert(luogo);
                }
                c.nota = "punto tolto: " + par.punto;
                break;
            }
            // --fino-al: si accorcia soltanto, il punto e l'eccezione legata; i giorni prima della fine nuova non cambiano.
            const kzero::Day fino = *par.fino_al;
            if (fino < pt.range.from)
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "--fino-al (" + kzero::text_from_day(fino) + ") e' prima del primo giorno del punto (" +
                                                               kzero::text_from_day(pt.range.from) + "): per toglierlo tutto, --togli. Niente e' cambiato.");
            if (fino >= pt.range.to)
                throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, "Un punto si accorcia soltanto: --fino-al deve essere prima del suo ultimo giorno (" +
                                                               kzero::text_from_day(pt.range.to) + "). Per allungarlo, un punto nuovo. Niente e' cambiato.");
            for (kzero::DeliveryException* e : legate)
                if (e->range.from > fino)
                    throw ErroreKZero(Errore::PuntoPersonaNonAmmesso, (vede ? "L'eccezione alla consegna legata al punto comincia dopo il " + kzero::text_from_day(fino)
                                                                         : "L'eccezione alla consegna legata al punto non si puo' accorciare cosi'" + non_si_vede("quando vale")) +
                                                                   ": prima si toglie quella. Niente e' cambiato.");
            u.al_prima = pt.range.to;
            pt.shortened.push_back(kzero::Shortening{pt.range.to, segno, par.utente});
            pt.range.to = fino;
            for (kzero::DeliveryException* e : legate)
                if (e->range.to > fino) {
                    e->shortened.push_back(kzero::Shortening{e->range.to, segno, par.utente});
                    e->range.to = fino;
                    u.consegna = *e;
                }
            u.punto = pt;
            c.nota = "punto accorciato: " + par.punto;
            break;
        }
        // K-034: il legame persona -> scheda servizio. Comune (codici); K-Zero propone, una persona conferma.
        case Azione::Legame: {
            if (!par.dal) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: il primo giorno della voce del legame.");
            const kzero::PersonCard& sp = *scheda_in(st, par.scheda);
            const kzero::LinkLines l = righe_dei_legami(righe, kzero::LinkLinesMode::Link);
            kzero::PersonLinkEntry e;
            e.from = *par.dal;
            e.origin = kzero::LinkOrigin::Manual;
            e.mark = segno;
            e.user = par.utente;
            for (const kzero::LinkLine& x : l.rules) {
                e.rules.push_back(regola_a_mano(p, idx, sp, x, *par.dal));
                completa_a_mano(p, idx, sp, x, e.rules.back(), *par.dal);   // K-038: la catena, se c'e' la coda
            }
            giorni_senza_sovrapposizioni(e.rules, sp.code);
            u.scheda = sp.code;
            u.persona = sp.person;
            u.legami.push_back(scrivi_voce(st, vecchia, sp, e));
            u.toccati = {sp.code, sp.person};
            c.nota = "legame: scheda persona " + sp.code;
            break;
        }
        case Azione::LegamiConfermati: {
            const kzero::LinkLines l = righe_dei_legami(righe, kzero::LinkLinesMode::Confirm);
            std::vector<kzero::Code> ordine;
            std::map<kzero::Code, std::vector<const kzero::LinkLine*>> per_scheda;
            for (const kzero::LinkLine& x : l.rules) {
                if (!per_scheda.count(x.person_card)) ordine.push_back(x.person_card);
                per_scheda[x.person_card].push_back(&x);
            }
            for (const kzero::Code& codice : ordine) {
                const auto riga = [&](const kzero::LinkLine& x) { return "Riga " + std::to_string(x.line) + " (" + codice + "): "; };
                const kzero::PersonCard* sp = nullptr;
                for (const kzero::PersonCard& x : st.schede)
                    if (x.code == codice) sp = &x;
                if (!sp)
                    throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*per_scheda[codice].front()) + "la scheda persona non c'e' nel pacchetto. Niente "
                                                                                                   "e' cambiato.");
                const std::vector<kzero::LinkProposal> pr = kzero::propose_links(p, idx, *par.dal, codice, std::string(), true);
                if (pr.empty() || pr.front().reason != kzero::LinkProposalReason::None)
                    throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*per_scheda[codice].front()) + "dal " + kzero::text_from_day(*par.dal) +
                                                                    " la scheda persona non ha una versione in vigore con viaggi della nostra ditta: non "
                                                                    "e' piu' una proposta (kzero proponi-legami di nuovo). Niente e' cambiato.");
                const kzero::LinkProposal& x = pr.front();
                // K-038: le righe con la coda del completamento (scheda b o altra ditta) completano la voce in vigore (P12): tutte o nessuna.
                const std::vector<const kzero::LinkLine*>& righe_sp = per_scheda[codice];
                const auto completa = [](const kzero::LinkLine* r) { return r->completed(); };
                if (std::any_of(righe_sp.begin(), righe_sp.end(), completa)) {
                    for (const kzero::LinkLine* r : righe_sp)
                        if (!r->completed())
                            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "per la stessa scheda persona o tutte le righe completano un legame "
                                                                                   "(\"/ scheda b: ...\" o \"/ altra ditta\") o nessuna: si confermano "
                                                                                   "in due volte. Niente e' cambiato.");
                    std::vector<bool> scritte;
                    kzero::PersonLinkEntry e = voce_completata(p, idx, *sp, x, righe_sp, *par.dal, riga, scritte);
                    e.mark = segno;
                    e.user = par.utente;
                    u.legami.push_back(scrivi_voce(st, vecchia, *sp, e, &scritte));
                    u.toccati.insert(codice);
                    u.toccati.insert(sp->person);
                    continue;
                }
                kzero::PersonLinkEntry e;
                e.from = *par.dal;
                e.origin = kzero::LinkOrigin::Proposal;
                e.mark = segno;
                e.user = par.utente;
                for (const kzero::LinkLine* r : per_scheda[codice]) {
                    const kzero::ServiceCard* s = scheda_servizio_di(p, r->card);
                    if (!s)
                        throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "la scheda servizio '" + r->card + "' non c'e' nel registro delle schede. "
                                                                               "Niente e' cambiato.");
                    std::vector<kzero::Weekday> giorni;
                    for (const kzero::LinkDayProposal& g : x.days)
                        if (!r->days || r->days->has(g.weekday)) giorni.push_back(g.weekday);
                    if (r->days)
                        for (int i = 0; i < 7; ++i) {
                            const auto w = static_cast<kzero::Weekday>(i);
                            if (r->days->has(w) && std::find(giorni.begin(), giorni.end(), w) == giorni.end())
                                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "il " + giorno_testo(w) + " la persona non viaggia con la nostra "
                                                                                       "ditta (dal " + kzero::text_from_day(*par.dal) + ", nella versione in "
                                                                                       "vigore): non e' una proposta. Niente e' cambiato.");
                        }
                    int versione = 0;
                    for (kzero::Weekday w : giorni) {
                        const kzero::LinkDayProposal* g = nullptr;
                        for (const kzero::LinkDayProposal& y : x.days)
                            if (y.weekday == w) g = &y;
                        const kzero::LinkCandidate* k = nullptr;
                        for (const kzero::LinkCandidate& y : g->candidates)
                            if (y.card == s && stesso_passaggio(y.board, r->board) && stesso_passaggio(y.alight, r->alight)) k = &y;
                        if (!k)
                            throw ErroreKZero(Errore::LegamePersonaNonAmmesso, riga(*r) + "il " + giorno_testo(w) + " (dal " + kzero::text_from_day(g->day) + ") " +
                                                                        s->code + " " + r->board.place + " / " + std::to_string(r->board.occurrence) +
                                                                        " -> " + r->alight.place + " / " + std::to_string(r->alight.occurrence) +
                                                                        " non e' piu' un candidato: i dati sono cambiati dopo la proposta (kzero "
                                                                        "proponi-legami di nuovo). Niente e' cambiato.");
                        if (!versione) versione = k->version->number;
                    }
                    kzero::PersonLinkRule rr;
                    rr.days = r->days;
                    rr.card_id = s->id;
                    rr.version = versione;
                    rr.board = r->board;
                    rr.alight = r->alight;
                    e.rules.push_back(rr);
                }
                giorni_senza_sovrapposizioni(e.rules, codice);
                u.legami.push_back(scrivi_voce(st, vecchia, *sp, e));
                u.toccati.insert(codice);
                u.toccati.insert(sp->person);
            }
            c.nota = "legami confermati: " + std::to_string(ordine.size()) + (ordine.size() == 1 ? " scheda persona" : " schede persona");
            break;
        }
        case Azione::LegameTolto:
        case Azione::LegameAccorciato: {
            const kzero::PersonCard& sp = *scheda_in(st, par.scheda);
            u.scheda = sp.code;
            u.persona = sp.person;
            u.toccati = {sp.code, sp.person};
            kzero::PersonLinks* l = nullptr;
            for (kzero::PersonLinks& x : st.legami)
                if (x.card == sp.code) l = &x;
            if (!l || l->history.empty())
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, "La scheda persona " + sp.code + " non ha legami. Niente e' cambiato.");
            const kzero::LinkMark segno_legame{*par.data_sblocco, par.riferimento, par.utente};
            if (azione == Azione::LegameTolto) {
                if (!par.dal) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: il primo giorno della voce da togliere.");
                kzero::PersonLinkEntry* e = nullptr;
                std::string dal_delle_voci;
                for (kzero::PersonLinkEntry& x : l->history)
                    if (x.counts()) {
                        if (x.from == *par.dal) e = &x;
                        dal_delle_voci += (dal_delle_voci.empty() ? "" : ", ") + kzero::text_from_day(x.from);
                    }
                if (!e)
                    throw ErroreKZero(Errore::LegamePersonaNonAmmesso, "La scheda persona " + sp.code + " non ha una voce del legame che comincia il " +
                                                                    kzero::text_from_day(*par.dal) + " e che conta (le voci che contano cominciano: " +
                                                                    (dal_delle_voci.empty() ? std::string("nessuna") : dal_delle_voci) +
                                                                    "). Niente e' cambiato.");
                // D3 = A: la voce resta scritta, segnata "tolta"; non si ripristina (si scrive una voce nuova).
                e->removed = segno_legame;
                u.legame_dal = *par.dal;
                if (const kzero::PersonLinkEntry* ora = kzero::link_entry_on(*l, *par.dal)) {
                    u.legame_vale_dal = ora->from;
                    u.legame_vale_nessuno = ora->rules.empty();
                }
                c.nota = "legame tolto: scheda persona " + sp.code + " dal " + kzero::text_from_day(*par.dal);
                break;
            }
            // --fino-al: si accorcia soltanto la voce in vigore quel giorno (cambio 6: la fine di prima, data, riferimento, utente).
            const kzero::Day fino = *par.fino_al;
            const kzero::PersonLinkEntry* ora = kzero::link_entry_on(*l, fino);
            if (!ora)
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, "Il " + kzero::text_from_day(fino) + " la scheda persona " + sp.code +
                                                                " non ha un legame in vigore: non c'e' niente da accorciare. Niente e' cambiato.");
            if (ora->rules.empty())
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, "Il " + kzero::text_from_day(fino) + " vale la voce del " + kzero::text_from_day(ora->from) +
                                                                " senza legame (\"nessuno\"): non c'e' niente da accorciare. Niente e' cambiato.");
            const std::optional<kzero::Day> fine = kzero::link_entry_end(*l, *ora);
            if (fine && fino >= *fine)
                throw ErroreKZero(Errore::LegamePersonaNonAmmesso, "Un legame si accorcia soltanto: --fino-al deve essere prima dell'ultimo giorno della voce del " +
                                                                kzero::text_from_day(ora->from) + " (" + kzero::text_from_day(*fine) +
                                                                "). Per cambiarlo, una voce nuova. Niente e' cambiato.");
            kzero::PersonLinkEntry* e = nullptr;
            for (kzero::PersonLinkEntry& x : l->history)
                if (&x == ora) e = &x;
            e->shortened.push_back(kzero::LinkShortening{e->to, segno_legame});
            e->to = fino;
            u.legame_dal = e->from;
            u.legame_al = fino;
            u.legame_al_prima = fine;
            for (const kzero::PersonLinkEntry& x : l->history)
                if (x.counts() && x.from > fino && (!u.legame_dopo || x.from < *u.legame_dopo)) u.legame_dopo = x.from;
            c.nota = "legame accorciato: scheda persona " + sp.code + " fino al " + kzero::text_from_day(fino);
            break;
        }
    }
    c.nuova = pacchetto_nuovo(vecchia, st);
    return c;
}

// --- I comandi a mano: l'uscita -----------------------------------------------------------------------------------------------

// K-032: la finestra di una scelta d'orario, in una riga; i coperti da una deroga (dato particolare) solo con i particolari.
std::string finestra_testo(const FinestraScelta& f, const Visibilita& v) {
    if (f.viaggi == 0) return "    finestra: nessun viaggio da giudicare (sospesi, chiusi per il calendario o fatti da un'altra ditta).\n";
    std::vector<std::string> parti;
    if (f.dentro) parti.push_back(std::to_string(f.dentro) + " dentro la regola");
    if (v.particolari) {
        if (f.coperti) parti.push_back(std::to_string(f.coperti) + " fuori dalla regola, coperti da una deroga");
    } else if (f.coperti) {
        parti.push_back(std::to_string(f.coperti) + " fuori dalla regola; le deroghe sono dati particolari, si vedono con --includi-dati-particolari");
    }
    if (f.non_controllabili) parti.push_back(std::to_string(f.non_controllabili) + " non controllabili");
    std::string t = "    finestra: " + std::to_string(f.viaggi) + (f.viaggi == 1 ? " viaggio" : " viaggi") + " (" + elenco_testo(parti) + ")";
    if (!f.regola.empty()) t += "; " + f.regola;
    if (!f.perche.empty()) t += "; " + std::string(f.solo_regola && !f.non_controllabili ? "solo in parte: " : "non controllabile: ") + f.perche;
    return t + ".\n";
}

// --- K-033: la casa, l'indirizzo e il punto nell'uscita ---------------------------------------------------------------------------

const char* nome_stato_casa(kzero::HomeState s) {
    switch (s) {
        case kzero::HomeState::Home: return "casa";
        case kzero::HomeState::None: return "nessuna";
        case kzero::HomeState::Missing: return "manca";
        case kzero::HomeState::Undecided: return "da_decidere";
    }
    return "manca";
}
std::string casa_testo(const kzero::HomeOfDay& h) {
    switch (h.state) {
        case kzero::HomeState::Home: return h.home;
        case kzero::HomeState::None: return "nessuna casa";
        case kzero::HomeState::Missing: return "casa non scritta";
        case kzero::HomeState::Undecided: return "da decidere (persone unite con case diverse)";
    }
    return std::string();
}
// Fin dove mostrare la casa giorno per giorno: la fine del periodo del pacchetto o dell'ultima versione delle schede del gruppo.
kzero::Day fine_delle_case(const kzero::Package& p, const kzero::Code& chi, kzero::Day dal) {
    kzero::Day fine = std::max(dal, p.manifest.period.to);
    for (const kzero::PersonCard& s : p.person_cards)
        if (kzero::person_now(p, s.person) == chi)
            for (const kzero::PersonCardVersion& v : s.versions) fine = std::max(fine, v.valid.to);
    return fine;
}
// Le altre persone (non unite a chi) con la stessa casa quel giorno.
std::vector<kzero::Code> stessa_casa(const kzero::Package& p, const kzero::Code& chi, const kzero::Code& casa, kzero::Day d) {
    std::vector<kzero::Code> out;
    for (const kzero::TransportedPerson& t : p.transported) {
        if (t.merged_into || t.code == chi) continue;
        const kzero::HomeOfDay h = kzero::person_home_on(p, t.code, d);
        if (h.state == kzero::HomeState::Home && h.home == casa) out.push_back(t.code);
    }
    return out;
}
// L'indirizzo di un luogo privato (dato personale, legato): solo con i dati personali e particolari insieme.
Json indirizzo_json(const kzero::Place& l) {
    const auto o = [](const std::string& x) { return x.empty() ? Json(nullptr) : Json(x); };
    return {{"nome", o(l.name)},          {"indirizzo", o(l.address)}, {"via", o(l.street)}, {"civico", o(l.number)},
            {"frazione", o(l.hamlet)},    {"comune", o(l.municipality)}, {"cap", o(l.postcode)},
            {"coordinate", l.coord ? Json{{"lat", l.coord->lat}, {"lon", l.coord->lon}} : Json(nullptr)}, {"nota", o(l.note)}};
}
// Un numero delle coordinate senza gli zeri in fondo (46.100000 -> 46.1).
std::string gradi_testo(double x) {
    char b[32];
    std::snprintf(b, sizeof b, "%.6f", x);
    std::string s = b;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
std::string indirizzo_testo(const kzero::Place& l) {
    std::vector<std::string> a;
    if (!l.name.empty()) a.push_back("nome: " + l.name);
    if (!l.address.empty()) a.push_back("indirizzo (un testo solo): " + l.address);
    if (!l.street.empty()) a.push_back("via: " + l.street);
    if (!l.number.empty()) a.push_back("civico: " + l.number);
    if (!l.hamlet.empty()) a.push_back("frazione: " + l.hamlet);
    if (!l.municipality.empty()) a.push_back("comune: " + l.municipality);
    if (!l.postcode.empty()) a.push_back("cap: " + l.postcode);
    if (l.coord) a.push_back("coordinate: " + gradi_testo(l.coord->lat) + ", " + gradi_testo(l.coord->lon));
    if (!l.note.empty()) a.push_back("nota: " + l.note);
    if (a.empty()) return "nessun dato dell'indirizzo";
    std::string t;
    for (const std::string& x : a) t += (t.empty() ? "" : "; ") + x;
    return t;
}
std::vector<std::string> giorni_nomi(const std::optional<kzero::Weekdays>& g) {
    std::vector<std::string> v;
    if (!g) return v;
    for (int i = 0; i < 7; ++i)
        if (g->has(static_cast<kzero::Weekday>(i))) v.push_back(giorno_testo(static_cast<kzero::Weekday>(i)));
    return v;
}
const char* nome_regola(kzero::BoardingDocument b) { return b == kzero::BoardingDocument::Required ? "obbligatorio" : "consigliato"; }

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r, std::size_t voci,
                 const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Uscita& u = c.u;
    const Visibilita v{par.includi_dati_personali, par.includi_dati_particolari};
    const bool nomi = nomi_visibili(v);
    const kzero::Package& p = c.nuova.pacchetto;
    // Gli avvisi delle schede persona sulle schede e le persone toccate.
    std::vector<kzero::Problem> tutti;
    const kzero::Index idx(p);
    kzero::check_person_cards(p, idx, tutti);
    kzero::check_center_windows(p, idx, tutti);   // K-032
    kzero::check_person_homes(p, idx, tutti);     // K-033
    kzero::check_person_links(p, idx, tutti);     // K-034
    tutti = kzero::group_by_days(std::move(tutti));
    const Presentatore pr(&p, &c.nuova.versioni, v);
    Problemi problemi;
    for (const kzero::Problem& x : tutti) {
        bool suo = false;
        for (const kzero::Param& y : x.params) suo = suo || u.toccati.count(y.text);
        if (suo) mostra_problema(problemi, x, pr, v);
    }
    const auto nome_di = [&](const kzero::Code& persona) -> std::string {
        if (!nomi || persona.empty()) return std::string();
        const kzero::TransportedPerson* t = persona_in(p.transported, persona);
        return t ? t->name : std::string();
    };
    const bool consegna_vista = u.consegna && v.particolari;
    const bool deroga_vista = u.deroga && v.particolari;   // K-032: la deroga e' un dato particolare ("autorizzata da" personale, tra i legati)
    // K-033: la casa giorno per giorno dal --dal, le altre persone con la stessa casa; l'indirizzo (legato) solo con i nomi; il punto con i
    // suoi viaggi e la regola (comuni) e il documento (particolare).
    std::vector<kzero::HomeSpan> case_dal;
    std::vector<kzero::Code> con_la_stessa;
    if (u.casa) {
        case_dal = kzero::person_home_spans(p, u.persona, {u.casa->from, fine_delle_case(p, u.persona, u.casa->from)});
        if (u.casa->home) con_la_stessa = stessa_casa(p, u.persona, *u.casa->home, u.casa->from);
    }
    const kzero::Place* luogo_scritto = u.luogo.empty() || u.azione == Azione::PuntoTolto ? nullptr : idx.place(u.luogo);
    std::optional<kzero::PointUse> uso;
    if (u.punto) uso = kzero::person_point_use(p, idx, *u.punto);
    const bool accorciato_visto = u.al_prima && (u.azione == Azione::PuntoAccorciato || v.particolari);
    // K-037: lo stato del visto scritto e di quello di prima dello stesso giorno della settimana (che il nuovo chiude, o che con --togli
    // torna, se non era gia' finito), nel pacchetto nuovo. Il motivo solo con i dati particolari.
    std::optional<StatoVisto> visto_stato, visto_prima;
    if (u.visto_ora) {
        const kzero::PointsCalendar cal(p, idx);
        const kzero::PersonTimeSeen& w = u.visto_ora->seen;
        for (const kzero::PersonCard& k : p.person_cards) {
            if (k.code != u.scheda) continue;
            for (const kzero::TimeSeenState& x : kzero::time_seen_states(p, idx, cal, k)) {
                if (x.seen->day != w.day) continue;
                if (x.seen->from == w.from) {
                    if (u.azione == Azione::OrarioVisto) visto_stato = stato_visto(x);
                } else if (x.seen->from < w.from && (!visto_prima || x.seen->from > visto_prima->dal)) {
                    visto_prima = stato_visto(x);
                }
            }
        }
    }
    const kzero::ServiceCard* scheda_del_visto = u.visto_ora ? kzero::card_by_id(p, u.visto_ora->seen.card_id) : nullptr;
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["azione"] = nome_azione(u.azione);
        j["scritto"] = scritto;
        j["riferimento"] = par.riferimento;
        j["data"] = kzero::text_from_day(*par.data_sblocco);
        j["scheda"] = u.scheda.empty() ? Json(nullptr) : Json(u.scheda);
        j["versione"] = u.versione ? Json(u.versione) : Json(nullptr);
        j["valida"] = u.valida ? Json{{"dal", kzero::text_from_day(u.valida->from)}, {"al", kzero::text_from_day(u.valida->to)}} : Json(nullptr);
        j["persona"] = u.persona.empty() ? Json(nullptr) : Json(u.persona);
        j["persona_nuova"] = u.persona_nuova;
        const std::string n1 = nome_di(u.persona), n2 = nome_di(u.altra);
        j["nome"] = n1.empty() ? Json(nullptr) : Json(n1);
        j["altra"] = u.altra.empty() ? Json(nullptr) : Json(u.altra);
        j["nome_altra"] = n2.empty() ? Json(nullptr) : Json(n2);
        j["nomi_mostrati"] = nomi;
        j["cosa_cambia"] = u.cosa;
        j["versioni_tolte"] = u.tolte;
        j["scheda_tolta"] = u.scheda_via;
        j["versione_ripresa"] = u.ripresa ? Json{{"versione", u.ripresa}, {"al", kzero::text_from_day(u.ripresa_al)}} : Json(nullptr);
        j["schede_spostate"] = u.spostate;
        j["sospensioni_tolte"] = u.sospensioni_via;
        j["deroghe_tolte"] = v.particolari ? Json(u.deroghe_via) : Json(nullptr);
        Json g = Json::array();
        for (const GiornoScelto& x : u.giorni) {
            Json f = nullptr;
            if (x.finestra) {
                const FinestraScelta& w = *x.finestra;
                f = {{"viaggi", w.viaggi},
                     {"dentro", w.dentro},
                     {"fuori_regola", w.coperti},
                     {"coperti_da_deroga", v.particolari ? Json(w.coperti) : Json(nullptr)},
                     {"non_controllabili", w.non_controllabili},
                     {"solo_regola", w.solo_regola},
                     {"regola", w.regola.empty() ? Json(nullptr) : Json(w.regola)},
                     {"non_controllabile_perche", w.perche.empty() ? Json(nullptr) : Json(w.perche)}};
            }
            g.push_back({{"giorno", giorno_testo(x.giorno)}, {"orario_committente", ora_json(x.committente)},
                         {"stato", x.stato ? Json(nome_stato_orario(*x.stato)) : Json(nullptr)}, {"orario", ora_json(x.orario)},
                         {"chi", x.chi ? chi_json(*x.chi) : Json(nullptr)}, {"finestra", f}});
        }
        j["giorni"] = g;
        j["sospensione"] = u.sospensione ? Json{{"per", nome_per(u.sospensione->target)}, {"codice", u.sospensione->code},
                                                {"dal", kzero::text_from_day(u.sospensione->range.from)},
                                                {"al", kzero::text_from_day(u.sospensione->range.to)}, {"motivo", nome_motivo(u.sospensione->reason)}}
                                         : Json(nullptr);
        j["consegna"] = consegna_vista ? Json{{"verso", nome_verso(u.consegna->direction)}, {"casa", u.consegna->home},
                                              {"luogo", u.consegna->home ? Json(nullptr) : Json(u.consegna->place)},
                                              {"giorni", u.consegna->days ? Json(giorni_nomi(u.consegna->days)) : Json(nullptr)},
                                              {"punto", u.consegna->point.empty() ? Json(nullptr) : Json(u.consegna->point)},
                                              {"documento", u.consegna->document},
                                              {"autorizzata_da", nomi ? Json(u.consegna->authorized_by) : Json(nullptr)},
                                              {"dal", kzero::text_from_day(u.consegna->range.from)},
                                              {"al", kzero::text_from_day(u.consegna->range.to)}}
                                       : Json(nullptr);
        j["consegna_riservata"] = u.consegna.has_value() && !consegna_vista;
        if (deroga_vista) {
            const kzero::PersonDerogation& d = *u.deroga;
            Json gg = Json::array();
            for (int i = 0; i < 7; ++i)
                if (d.days.has(static_cast<kzero::Weekday>(i))) gg.push_back(giorno_testo(static_cast<kzero::Weekday>(i)));
            j["deroga"] = {{"giorni", gg},
                           {"dal", kzero::text_from_day(d.range.from)},
                           {"al", kzero::text_from_day(d.range.to)},
                           {"dalle", ora_testo(d.from_time)},
                           {"alle", ora_testo(d.to_time)},
                           {"motivo", d.reason},
                           {"autorizzata_da", nomi ? Json(d.authorized_by) : Json(nullptr)},
                           {"viaggi", u.azione == Azione::Deroga ? Json(u.deroga_viaggi) : Json(nullptr)}};
        } else {
            j["deroga"] = nullptr;
        }
        j["deroga_riservata"] = u.deroga.has_value() && !deroga_vista;
        // K-033
        if (u.casa) {
            Json giorni = Json::array();
            for (const kzero::HomeSpan& h : case_dal)
                giorni.push_back({{"dal", kzero::text_from_day(h.from)}, {"al", kzero::text_from_day(h.to)}, {"stato", nome_stato_casa(h.home.state)},
                                  {"casa", h.home.state == kzero::HomeState::Home ? Json(h.home.home) : Json(nullptr)}});
            j["casa"] = {{"dal", kzero::text_from_day(u.casa->from)},
                         {"casa", u.casa->home ? Json(*u.casa->home) : Json(nullptr)},
                         {"nessuna", !u.casa->home},
                         {"anche_per", u.casa->also_for},
                         {"voci_sostituite", u.case_sostituite},
                         {"giorni", giorni},
                         {"stessa_casa", con_la_stessa}};
        } else {
            j["casa"] = nullptr;
        }
        j["luogo"] = u.luogo.empty() ? Json(nullptr)
                                     : Json{{"codice", u.luogo},
                                            {"nuovo", u.luogo_nuovo},
                                            {"tolto", u.luogo_tolto},
                                            {"ricordato", u.luogo_ricordato},
                                            {"campi_scritti", u.campi},
                                            {"indirizzo", nomi && luogo_scritto ? indirizzo_json(*luogo_scritto) : Json(nullptr)}};
        j["indirizzo_riservato"] = !u.luogo.empty() && u.azione != Azione::PuntoTolto && !nomi;
        j["indirizzo_visto"] = u.azione == Azione::IndirizzoVisto || u.azione == Azione::IndirizzoVistoTolto
                                   ? Json{{"scheda", u.scheda}, {"versione", u.versione}, {"case", u.case_viste}}
                                   : Json(nullptr);
        if (u.punto) {
            const kzero::PersonPoint& pt = *u.punto;
            Json senza = Json::array();
            for (const kzero::PersonCard* s : uso->without_rule) senza.push_back(s->code);
            j["punto"] = {{"codice", pt.code},
                          {"persona", pt.person},
                          {"verso", nome_verso(pt.direction)},
                          {"giorni", pt.days ? Json(giorni_nomi(pt.days)) : Json(nullptr)},
                          {"dal", kzero::text_from_day(pt.range.from)},
                          {"al", kzero::text_from_day(pt.range.to)},
                          {"luogo", pt.place},
                          {"viaggi", uso->trips},
                          {"primo", uso->first ? Json(kzero::text_from_day(*uso->first)) : Json(nullptr)},
                          {"regola", uso->rule ? Json(nome_regola(*uso->rule)) : Json(nullptr)},
                          {"schede_senza_regola", senza},
                          {"documento", v.particolari ? Json{{"scritto", pt.has_document},
                                                              {"testo", pt.has_document ? Json(pt.document) : Json(nullptr)},
                                                              {"autorizzata_da", pt.has_document && nomi ? Json(pt.authorized_by) : Json(nullptr)}}
                                                      : Json(nullptr)}};
        } else {
            j["punto"] = nullptr;
        }
        j["documento_riservato"] = u.punto.has_value() && !v.particolari;
        j["accorciato"] = accorciato_visto ? Json{{"al_prima", kzero::text_from_day(*u.al_prima)},
                                                  {"al", kzero::text_from_day(u.azione == Azione::PuntoAccorciato ? u.punto->range.to : u.consegna->range.to)}}
                                           : Json(nullptr);
        // K-034: il legame (comune: codici, giorni, date).
        const auto giorno_o_null = [](const std::optional<kzero::Day>& d) { return d ? Json(kzero::text_from_day(*d)) : Json(nullptr); };
        if (!u.legami.empty() || u.legame_dal) {
            Json scritte = Json::array();
            for (const LegameScritto& w : u.legami) {
                Json regole = Json::array();
                for (const RegolaScritta& x : w.regole)
                    regole.push_back({{"giorni", x.regola.days ? Json(giorni_nomi(x.regola.days)) : Json(nullptr)},
                                      {"scheda_servizio", x.scheda_servizio},
                                      {"id", x.regola.card_id},
                                      {"versione", x.regola.version},
                                      {"sale", {{"luogo", x.regola.board.place}, {"volta", x.regola.board.occurrence}}},
                                      {"scende", {{"luogo", x.regola.alight.place}, {"volta", x.regola.alight.occurrence}}},
                                      {"giorni_validi", x.giorni.validi},
                                      {"da_completare", x.giorni.da_completare},
                                      {"primo_giorno", giorno_o_null(x.giorni.primo)},
                                      {"giorni_non_validi", x.giorni.non_validi},
                                      {"primo_giorno_non_valido", giorno_o_null(x.giorni.primo_non_valido)},
                                      {"perche", x.giorni.perche.empty() ? Json(nullptr) : Json(x.giorni.perche)},
                                      {"catena", catena_scritta_json(p, x)},
                                      {"come_prima", x.come_prima}});
                Json sostituite = Json::array();
                for (kzero::Day d : w.sostituite) sostituite.push_back(kzero::text_from_day(d));
                scritte.push_back({{"scheda_persona", w.scheda}, {"dal", kzero::text_from_day(w.dal)}, {"nessuno", w.nessuno}, {"regole", regole},
                                   {"voci_sostituite", sostituite}});
            }
            j["legame"] = {{"voci", scritte},
                           {"tolta", u.azione == Azione::LegameTolto ? Json{{"dal", giorno_o_null(u.legame_dal)},
                                                                           {"vale_dal", giorno_o_null(u.legame_vale_dal)},
                                                                           {"vale_nessuno", u.legame_vale_nessuno}}
                                                                     : Json(nullptr)},
                           {"accorciata", u.azione == Azione::LegameAccorciato ? Json{{"dal", giorno_o_null(u.legame_dal)},
                                                                                     {"al", giorno_o_null(u.legame_al)},
                                                                                     {"al_prima", giorno_o_null(u.legame_al_prima)},
                                                                                     {"voce_dopo", giorno_o_null(u.legame_dopo)}}
                                                                               : Json(nullptr)}};
        } else {
            j["legame"] = nullptr;
        }
        j["legami_tolti"] = u.legami_via;
        j["luoghi_ricordati"] = u.ricordati;   // K-040: solo codici, con qualunque permesso
        if (u.visto_ora) {   // K-037: tutto comune tranne il motivo; "motivo riservato" sempre nella stessa forma senza i dati particolari
            const kzero::PersonTimeSeen& w = u.visto_ora->seen;
            j["visto_ora"] = {{"giorno", giorno_testo(w.day)},
                              {"dal", kzero::text_from_day(w.from)},
                              {"scheda_servizio", scheda_del_visto ? scheda_del_visto->code : w.card_id},
                              {"id", w.card_id},
                              {"luogo", w.place},
                              {"volta", w.occurrence},
                              {"ora_scheda", ora_testo(w.card_time)},
                              {"orario_ditta", ora_testo(w.company_time)},
                              {"primo_giorno", u.visto_ora->primo ? Json(kzero::text_from_day(*u.visto_ora->primo)) : Json(nullptr)},
                              {"sulla_scheda_b", u.visto_ora->sulla_b ? Json(*u.visto_ora->sulla_b) : Json(nullptr)},
                              {"fuori_orario_centro", u.azione == Azione::OrarioVisto ? Json(u.visto_ora->fuori_orario_centro) : Json(nullptr)},
                              {"motivo", v.particolari && w.reason ? Json(*w.reason) : Json(nullptr)},
                              {"motivo_riservato", !v.particolari},
                              {"stato", visto_stato ? stato_visto_json(*visto_stato) : Json(nullptr)},
                              {"prima", visto_prima ? stato_visto_json(*visto_prima) : Json(nullptr)}};
        } else {
            j["visto_ora"] = nullptr;
        }
        j["problemi"] = problemi_json(problemi, false);
        j["problemi_riservati"] = problemi.riservati;
        j["avvisi"] = avvisi_json(avvisi);
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t = scritto ? "" : "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    const std::string n1 = nome_di(u.persona), n2 = nome_di(u.altra);
    const std::string chi1 = u.persona + (n1.empty() ? "" : " (" + n1 + ")"), chi2 = u.altra + (n2.empty() ? "" : " (" + n2 + ")");
    const std::string periodo = u.valida ? "dal " + kzero::text_from_day(u.valida->from) + " al " + kzero::text_from_day(u.valida->to) : std::string();
    switch (u.azione) {
        case Azione::Nuova:
            t += "Scheda persona nuova " + u.scheda + ", versione " + std::to_string(u.versione) + ", " + periodo + "; persona " + chi1 +
                 (u.persona_nuova ? ", nuova" : "") + ".\n";
            break;
        case Azione::Cambia:
            t += "Scheda persona " + u.scheda + ": versione nuova " + std::to_string(u.versione) + " (a mano), " + periodo + "; cambia: " +
                 elenco_testo(u.cosa) + ". I giorni prima del " + kzero::text_from_day(u.valida->from) + " non cambiano.\n";
            if (!u.tolte.empty()) t += "Versioni tolte (cominciavano da quel giorno in poi): " + numeri_testo(u.tolte) + ".\n";
            break;
        case Azione::Togli:
            t += "Scheda persona " + u.scheda + ": " + (u.tolte.size() == 1 ? "tolta la versione " : "tolte le versioni ") + numeri_testo(u.tolte) +
                 (u.scheda_via ? " (la scheda non c'e' piu'; il codice non si da' piu')" : "") + ".\n";
            if (u.ripresa) t += "La versione " + std::to_string(u.ripresa) + " riprende la sua fine: vale fino al " + kzero::text_from_day(u.ripresa_al) + ".\n";
            if (u.sospensioni_via) t += "Tolte anche le sue sospensioni: " + std::to_string(u.sospensioni_via) + ".\n";
            if (u.scheda_via)   // K-032: le deroghe sono dati particolari: senza, "riservato" sempre (anche quando non ce n'erano)
                t += v.particolari ? "Tolte anche le sue deroghe: " + std::to_string(u.deroghe_via) + ".\n"
                                   : std::string("Le sue deroghe, se ne aveva, sono tolte anche loro (dati particolari: --includi-dati-particolari).\n");
            if (u.legami_via)   // K-034 (cambio 11): mai legami di una scheda persona che non c'e'
                t += "Tolti anche i suoi legami: " + std::to_string(u.legami_via) + (u.legami_via == 1 ? " voce.\n" : " voci.\n");
            break;
        case Azione::Stessa:
            t += "Stessa persona: " + chi1 + " e' la persona " + chi2 + ". Le schede passano a " + u.altra +
                 (u.spostate.empty() ? " (nessuna scheda)" : ": " + elenco_testo(u.spostate)) + "; " + u.persona + " resta unita a " + u.altra +
                 " (il codice non si da' piu').\n";
            break;
        case Azione::Diverse: t += "Persone diverse: " + chi1 + " e " + chi2 + ". L'avviso \"stessa persona?\" non torna per loro.\n"; break;
        case Azione::CambiaPersona: t += "Persona " + chi1 + ": nome cambiato.\n"; break;
        case Azione::Orario:
        case Azione::ChiFa:
            t += "Scheda persona " + u.scheda + ", dal " + kzero::text_from_day(u.valida->from) + " (i giorni prima non cambiano):\n";
            for (const GiornoScelto& x : u.giorni) {
                t += "  " + giorno_testo(x.giorno) + ": orario del committente " + ora_opz(x.committente);
                if (x.stato) {
                    t += ", orario della ditta " + std::string(nome_stato_orario(*x.stato));
                    if (*x.stato == kzero::PersonTimeState::Changed) t += " " + ora_opz(x.orario);
                    if (*x.stato == kzero::PersonTimeState::Confirmed) t += " " + ora_opz(x.committente);
                }
                if (x.chi) t += ", chi fa il viaggio: " + chi_testo(*x.chi);
                t += ".\n";
                if (x.finestra) t += finestra_testo(*x.finestra, v);
            }
            break;
        case Azione::OrarioTolto:
        case Azione::ChiFaTolto: {
            std::vector<std::string> g;
            for (const GiornoScelto& x : u.giorni) g.push_back(giorno_testo(x.giorno));
            t += "Scheda persona " + u.scheda + ": tolte le scelte " + (u.azione == Azione::OrarioTolto ? "sull'orario" : "su chi fa il viaggio") +
                 " dal " + kzero::text_from_day(u.valida->from) + " (" + elenco_testo(g) + "); valgono di nuovo quelle di prima.\n";
            break;
        }
        case Azione::Sospendi:
        case Azione::SospensioneTolta: {
            const kzero::PersonSuspension& s = *u.sospensione;
            t += std::string(u.azione == Azione::Sospendi ? "Sospensione scritta: " : "Sospensione tolta: ") + nome_per(s.target) + " " + s.code +
                 ", dal " + kzero::text_from_day(s.range.from) + " al " + kzero::text_from_day(s.range.to) + ", motivo " + nome_motivo(s.reason) + ".\n";
            break;
        }
        case Azione::Consegna:
        case Azione::ConsegnaTolta:
        case Azione::ConsegnaAccorciata:
            t += std::string(u.azione == Azione::Consegna       ? "Eccezione alla consegna scritta"
                             : u.azione == Azione::ConsegnaTolta ? "Eccezione alla consegna tolta"
                                                                 : "Eccezione alla consegna accorciata") +
                 " per la persona " + chi1;
            if (consegna_vista) {
                const kzero::DeliveryException& e = *u.consegna;
                const std::vector<std::string> gg = giorni_nomi(e.days);
                t += " (" + std::string(nome_verso(e.direction)) + "): scende senza un responsabile " + (e.home ? std::string("a casa") : "in " + e.place) +
                     (gg.empty() ? std::string() : ", il " + elenco_testo(gg)) + ", dal " + kzero::text_from_day(e.range.from) + " al " +
                     kzero::text_from_day(e.range.to) + ", documento \"" + e.document + "\"" +
                     (nomi ? ", chi l'ha autorizzata: " + e.authorized_by : std::string()) +
                     (e.point.empty() ? std::string() : ", legata al punto " + e.point);
                if (u.azione == Azione::ConsegnaAccorciata)
                    t += "; prima valeva fino al " + kzero::text_from_day(*u.al_prima) + ": dal " + kzero::text_from_day(e.range.to + 1) +
                         " la consegna torna a un responsabile (i giorni prima non cambiano)";
                else
                    t += ". Fuori dal periodo" + std::string(gg.empty() ? "" : " e dai suoi giorni") + " la consegna e' a un responsabile";
            } else {
                t += " (i dettagli sono dati particolari: --includi-dati-particolari)";
            }
            t += ".\n";
            break;
        case Azione::Deroga:
        case Azione::DerogaTolta:
            t += std::string(u.azione == Azione::Deroga ? "Deroga scritta" : "Deroga tolta") + " per la scheda persona " + u.scheda;
            if (deroga_vista) {
                const kzero::PersonDerogation& d = *u.deroga;
                std::vector<std::string> gg;
                for (int i = 0; i < 7; ++i)
                    if (d.days.has(static_cast<kzero::Weekday>(i))) gg.push_back(giorno_testo(static_cast<kzero::Weekday>(i)));
                t += ": " + elenco_testo(gg) + ", dal " + kzero::text_from_day(d.range.from) + " al " + kzero::text_from_day(d.range.to) + ", ammessi gli orari dalle " +
                     ora_testo(d.from_time) + " alle " + ora_testo(d.to_time) + " (mai oltre l'orario del centro), motivo \"" + d.reason + "\"" +
                     (nomi ? ", chi l'ha autorizzata: " + d.authorized_by : std::string()) + ".";
                if (u.azione == Azione::Deroga)
                    t += " Viaggi nei suoi giorni: " + std::to_string(u.deroga_viaggi) + ". Fuori dal periodo vale di nuovo la regola";
                else
                    t += " Da ora quegli orari tornano fuori dalla regola: kzero controlla lo dice";
            } else {
                t += " (i dettagli sono dati particolari: --includi-dati-particolari)";
            }
            t += ".\n";
            break;
        // K-033
        case Azione::Casa: {
            const kzero::PersonHome& e = *u.casa;
            t += "Casa della persona " + chi1 + " dal " + kzero::text_from_day(e.from) + " (i giorni prima non cambiano): " +
                 (e.home ? *e.home + (u.luogo_nuovo ? " (nuova: un luogo privato porta a porta in luoghi.json)" : "") : std::string("nessuna casa")) + ".\n";
            if (!e.also_for.empty()) t += "Vale anche per le persone unite a lei: " + elenco_testo(e.also_for) + ".\n";
            if (u.case_sostituite) t += "Voci della storia sostituite (cominciavano da quel giorno in poi): " + std::to_string(u.case_sostituite) + ".\n";
            t += "La casa giorno per giorno:";
            for (const kzero::HomeSpan& h : case_dal)
                t += " dal " + kzero::text_from_day(h.from) + " al " + kzero::text_from_day(h.to) + ": " + casa_testo(h.home) + ";";
            t.back() = '.';
            t += "\n";
            if (!con_la_stessa.empty()) t += "La stessa casa, quel giorno, anche per: " + elenco_testo(con_la_stessa) + ".\n";
            break;
        }
        case Azione::Indirizzo:
            t += "Casa " + u.luogo + ": indirizzo corretto (" + elenco_testo(u.campi) + "). Vale per tutti i giorni: l'indirizzo e' uno solo (per un "
                                                                                        "trasloco, kzero casa-persona).\n";
            break;
        case Azione::IndirizzoVisto:
            t += "Scheda persona " + u.scheda + ", versione " + std::to_string(u.versione) + ": \"visto\" sull'indirizzo della scheda diverso da quello di " +
                 elenco_testo(u.case_viste) + ". L'avviso K-CTR-232 non torna per questa versione e queste case; torna con una versione nuova o un'altra casa.\n";
            break;
        case Azione::IndirizzoVistoTolto:
            t += "Scheda persona " + u.scheda + ", versione " + std::to_string(u.versione) + ": tolto il \"visto\" (" + elenco_testo(u.case_viste) +
                 "): l'avviso K-CTR-232 torna.\n";
            break;
        case Azione::Punto:
        case Azione::PuntoCompletato:
        case Azione::PuntoTolto:
        case Azione::PuntoAccorciato: {
            const kzero::PersonPoint& pt = *u.punto;
            const bool andata = pt.direction == kzero::Direction::Outbound;
            const std::vector<std::string> gg = giorni_nomi(pt.days);
            const std::string chi_p = pt.person + (nome_di(pt.person).empty() ? "" : " (" + nome_di(pt.person) + ")");
            const std::string descrizione = "per la persona " + chi_p + " (" + nome_verso(pt.direction) + "): " + (andata ? "sale in " : "scende in ") +
                                            pt.place + (u.luogo_nuovo ? " (nuovo: un luogo privato porta a porta in luoghi.json)" : "") + ", " +
                                            (gg.empty() ? std::string("tutti i giorni") : elenco_testo(gg)) + ", dal " +
                                            kzero::text_from_day(pt.range.from) + " al " + kzero::text_from_day(pt.range.to);
            switch (u.azione) {
                case Azione::Punto: t += "Punto fuori casa " + pt.code + " " + descrizione + ".\n"; break;
                case Azione::PuntoCompletato: t += "Punto fuori casa " + pt.code + ": documento scritto (" + descrizione + ").\n"; break;
                case Azione::PuntoTolto:
                    t += "Punto fuori casa " + pt.code + " tolto (il codice non si da' piu'): era " + descrizione + ".\n";
                    if (!u.luogo.empty())
                        t += u.luogo_tolto ? "Tolto anche il luogo privato " + u.luogo + " da luoghi.json, con il suo indirizzo: nessun altro dato lo usava.\n"
                                           : "Il luogo privato " + u.luogo + " resta in luoghi.json: lo usano altri dati, e resta legato (l'indirizzo si vede "
                                             "solo con i dati personali e particolari insieme).\n";
                    if (u.luogo_ricordato) t += "E' tra i luoghi ricordati delle schede utente: resta nascosto per sempre; si cancella solo a mano.\n";
                    break;
                default:
                    t += "Punto fuori casa " + pt.code + " accorciato: vale fino al " + kzero::text_from_day(pt.range.to) + " (prima fino al " +
                         kzero::text_from_day(*u.al_prima) + "); i giorni prima non cambiano. Ora: " + descrizione + ".\n";
                    break;
            }
            if (u.azione != Azione::PuntoTolto) {
                t += "Viaggi che passano dal punto: " + std::to_string(uso->trips) +
                     (uso->first ? " (il primo il " + kzero::text_from_day(*uso->first) + ")" : std::string()) + ".\n";
                if (andata) {
                    if (uso->rule)
                        t += std::string("Regola del regolamento per salire fuori casa: documento ") + nome_regola(*uso->rule) +
                             (uso->required_by ? " (contratto della scheda " + uso->required_by->code + ")" : std::string()) + ".\n";
                    if (!uso->without_rule.empty()) {
                        std::vector<std::string> s;
                        for (const kzero::PersonCard* x : uso->without_rule) s.push_back(x->code);
                        t += "Schede il cui contratto non ha la regola (salita_fuori_casa): " + elenco_testo(s) + ".\n";
                    }
                }
            }
            if (v.particolari)
                t += pt.has_document ? "Documento della famiglia: \"" + pt.document + "\"" + (nomi ? ", chi l'ha autorizzato: " + pt.authorized_by : std::string()) + ".\n"
                                     : std::string("Documento della famiglia: nessuno, per ora.\n");
            else
                t += "Il documento della famiglia e' un dato particolare: --includi-dati-particolari.\n";
            if (u.consegna && (u.azione == Azione::Punto || u.azione == Azione::PuntoAccorciato)) {
                if (consegna_vista)
                    t += std::string(u.azione == Azione::Punto ? "Scritta anche l'eccezione alla consegna legata: " : "Accorciata anche l'eccezione alla consegna legata: ") +
                         "scende senza un responsabile in " + u.consegna->place + ", fino al " + kzero::text_from_day(u.consegna->range.to) + ".\n";
                else
                    t += "Cambiata anche l'eccezione alla consegna legata (dato particolare: --includi-dati-particolari).\n";
            }
            break;
        }
        case Azione::Legame:
        case Azione::LegamiConfermati:
            for (const LegameScritto& w : u.legami) {
                t += "Legame della scheda persona " + w.scheda + " dal " + kzero::text_from_day(w.dal) +
                     (u.azione == Azione::LegamiConfermati ? " (proposta confermata)" : " (a mano)") +
                     (w.nessuno ? ": nessun legame da quel giorno.\n" : ":\n");
                for (const RegolaScritta& r : w.regole) {
                    const std::vector<std::string> g = giorni_nomi(r.regola.days);
                    t += "  " + (g.empty() ? std::string("tutti i giorni") : elenco_testo(g)) + ": scheda " + r.scheda_servizio + " (versione " +
                         std::to_string(r.regola.version) + "), sale a " + r.regola.board.place + " (" + std::to_string(r.regola.board.occurrence) +
                         "a volta), scende a " + r.regola.alight.place + " (" + std::to_string(r.regola.alight.occurrence) + "a volta). Vale " +
                         std::to_string(r.giorni.validi) + (r.giorni.validi == 1 ? " giorno" : " giorni") +
                         (r.giorni.primo ? " (il primo il " + kzero::text_from_day(*r.giorni.primo) + ")" : std::string()) +
                         (r.giorni.da_completare ? ", di cui " + std::to_string(r.giorni.da_completare) + " da completare (trasbordo)" : std::string()) +
                         (r.come_prima ? " (com'era: la regola della voce in vigore negli altri giorni, non completata)" : std::string()) + ".\n";
                    if (r.giorni.non_validi)
                        t += "    Non vale in " + std::to_string(r.giorni.non_validi) + (r.giorni.non_validi == 1 ? " giorno" : " giorni") +
                             " in cui la persona viaggia con noi (il primo il " + kzero::text_from_day(*r.giorni.primo_non_valido) + ": " + r.giorni.perche +
                             "): vedi gli avvisi.\n";
                    t += catena_scritta_testo(r);
                }
                if (!w.sostituite.empty()) {
                    std::vector<std::string> d;
                    for (kzero::Day x : w.sostituite) d.push_back(kzero::text_from_day(x));
                    t += "  Voci sostituite (restano scritte, non contano): dal " + elenco_testo(d) + ".\n";
                }
                t += "  I giorni prima del " + kzero::text_from_day(w.dal) + " non cambiano.\n";
            }
            break;
        case Azione::OrarioVisto:
        case Azione::OrarioVistoTolto: {
            const kzero::PersonTimeSeen& w = u.visto_ora->seen;
            const std::string giorno = giorno_testo(w.day);
            t += std::string(u.azione == Azione::OrarioVisto ? "Visto sull'ora scritto" : "Visto sull'ora tolto") + " per la scheda persona " + u.scheda +
                 ", " + giorno + " dal " + kzero::text_from_day(w.from) + ": scheda servizio " + (scheda_del_visto ? scheda_del_visto->code : w.card_id) +
                 (u.visto_ora->sulla_b.value_or(false) ? std::string(" (la scheda B della catena)") : std::string()) + ", passaggio " + w.place + " (" + std::to_string(w.occurrence) + "a volta), la scheda dice " + ora_testo(w.card_time) +
                 ", l'orario della ditta e' " + ora_testo(w.company_time) +
                 (u.visto_ora->primo ? " (dal primo giorno valido, il " + kzero::text_from_day(*u.visto_ora->primo) + ")" : std::string()) + ".\n";
            t += v.particolari ? (w.reason ? "  Motivo: \"" + *w.reason + "\".\n" : std::string("  Motivo: non scritto.\n"))
                               : std::string("  Il motivo e' un dato particolare: --includi-dati-particolari.\n");
            if (u.azione == Azione::OrarioVisto) {
                t += "  Spegne soltanto l'avviso K-CTR-245 e finisce al primo cambio (scheda servizio, passaggio, ora della scheda o orario della ditta): " +
                     (visto_stato ? stato_visto_testo(*visto_stato) : std::string("non vale")) + ".\n";
                if (u.visto_ora->fuori_orario_centro)
                    t += "  L'ora della scheda e' fuori dall'orario del centro: l'avviso K-CTR-219 resta (il visto non lo spegne).\n";
            } else {
                t += "  Se ne va anche il motivo, anche dalla cassaforte. Dal " + kzero::text_from_day(w.from) + " l'avviso K-CTR-245 torna dove l'ora e' "
                     "diversa" + (visto_prima && visto_prima->stato == "vale" ? std::string(", tranne dove vale il visto di prima") : std::string()) + ".\n";
            }
            if (visto_prima)
                t += "  Il visto di prima del " + giorno + ", dal " + kzero::text_from_day(visto_prima->dal) + ": " + stato_visto_testo(*visto_prima) + ".\n";
            break;
        }
        case Azione::LegameTolto:
            t += "Legame della scheda persona " + u.scheda + ": tolta la voce del " + kzero::text_from_day(*u.legame_dal) +
                 " (resta scritta, segnata \"tolta\", e non conta piu'; non si ripristina: si scrive una voce nuova).\n";
            t += u.legame_vale_dal ? "Dal " + kzero::text_from_day(*u.legame_dal) + " vale la voce del " + kzero::text_from_day(*u.legame_vale_dal) +
                                         (u.legame_vale_nessuno ? " (nessun legame)" : std::string()) + ".\n"
                                   : "Dal " + kzero::text_from_day(*u.legame_dal) + " nessun legame.\n";
            break;
        case Azione::LegameAccorciato:
            t += "Legame della scheda persona " + u.scheda + ": la voce del " + kzero::text_from_day(*u.legame_dal) + " vale fino al " +
                 kzero::text_from_day(*u.legame_al) + " (prima " +
                 (u.legame_al_prima ? "fino al " + kzero::text_from_day(*u.legame_al_prima) : std::string("senza fine")) + "). Dal giorno dopo nessun legame" +
                 (u.legame_dopo ? " fino alla voce del " + kzero::text_from_day(*u.legame_dopo) : std::string()) + ". I giorni prima non cambiano.\n";
            break;
    }
    if (!u.luogo.empty() && (u.azione == Azione::Casa || u.azione == Azione::Indirizzo || u.azione == Azione::Punto) &&
        (u.luogo_nuovo || u.azione == Azione::Indirizzo)) {
        if (nomi && luogo_scritto) t += "Indirizzo di " + u.luogo + ": " + indirizzo_testo(*luogo_scritto) + ".\n";
        else t += "L'indirizzo e' un dato personale legato: si vede con --includi-dati-personali e --includi-dati-particolari insieme.\n";
    }
    t += ricordati_testo(u.ricordati);
    t += problemi_testo(problemi);
    if (!nomi && (!u.persona.empty() || !u.altra.empty()))
        t += "I nomi delle persone non sono mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme.\n";
    t += cassaforte_testo(r, voci, avvisi);
    return {t, 0};
}

// --- I valori dall'ingresso -------------------------------------------------------------------------------------------------

std::vector<std::string> righe_dall_ingresso(const char* aiuto) {
    std::function<int()> byte = accesso::ambiente().valori;
    if (!byte) {
#if defined(KZERO_ISATTY)
        if (::isatty(0)) std::fputs(aiuto, stderr);
#else
        (void)aiuto;
#endif
        byte = campi::ingresso_standard();
    }
    const campi::Righe r = campi::leggi(byte);
    if (r.motivo != campi::Motivo::Nessuno)
        throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, riga " + std::to_string(r.riga) + ": " + campi::spiegazione(r.motivo) +
                                                        ". Niente e' cambiato.");
    return r.righe;
}

const char* aiuto_di(Azione a) {
    switch (a) {
        case Azione::Nuova:
        case Azione::Cambia:
            return "Scrivi i valori della scheda, una riga per valore (es. \"dal: 2026-09-14\", \"partenza: casa\", \"arrivo: L-CENTRO\", "
                   "\"lunedi: 08:30\", \"ditte: ...\", \"fa: nostra\"); una riga vuota per finire.\n";
        case Azione::CambiaPersona: return "Scrivi \"nome: Cognome, Nome\"; una riga vuota per finire.\n";
        case Azione::Orario: return "Scrivi i giorni, es. \"lunedi: confermato\", \"martedi: 08:10\", \"tutti: provvisorio\"; una riga vuota per finire.\n";
        case Azione::ChiFa: return "Scrivi i giorni, es. \"lunedi: nostra\", \"martedi: ditta AZ-X\", \"tutti: da decidere\"; una riga vuota per finire.\n";
        case Azione::Sospendi: return "Scrivi \"motivo: chiusura\" (o assenza, altro); una riga vuota per finire.\n";
        case Azione::Consegna:
            return "Scrivi \"verso: ritorno\", \"luogo: casa\" (o il codice di un luogo), \"documento: ...\", \"autorizzata da: ...\", \"giorni: ...\" "
                   "(se non tutti); una riga vuota per finire.\n";
        case Azione::ConsegnaTolta:
        case Azione::ConsegnaAccorciata:
            return "Scrivi \"verso: andata\" o \"verso: ritorno\" (e \"luogo: ...\" se dal --dal ce n'e' piu' d'una); una riga vuota per finire.\n";
        case Azione::Casa:
            return "Scrivi \"casa: CODICE\" (una casa del pacchetto, o un codice nuovo con le righe dell'indirizzo: via, civico, frazione, comune, cap, "
                   "coordinate, nome, nota) oppure \"casa: nessuna\"; una riga vuota per finire.\n";
        case Azione::Indirizzo:
            return "Scrivi le righe dell'indirizzo da cambiare (via, civico, frazione, comune, cap, coordinate, nome, nota; \"indirizzo:\" e' il vecchio "
                   "testo solo); una riga con il valore vuoto toglie il campo; una riga vuota per finire.\n";
        case Azione::Punto:
            return "Scrivi \"verso: andata\" (o ritorno), \"luogo: CODICE\", \"giorni: lunedi\" (o tutti), \"documento: ...\", \"autorizzata da: ...\", "
                   "\"consegna: nessuno\" (solo al ritorno); una riga vuota per finire.\n";
        case Azione::PuntoCompletato: return "Scrivi \"documento: ...\" e \"autorizzata da: ...\"; una riga vuota per finire.\n";
        case Azione::Legame:
            return "Scrivi una riga per regola, \"regola: <scheda> / <luogo dove sale> [/ volta] -> <luogo dove scende> [/ volta] [/ lunedi, martedi]\" "
                   "(un legame da completare con in coda \"/ scheda b: <scheda> / <luogo> [/ volta] -> <luogo> [/ volta]\" oppure \"/ altra ditta\"), "
                   "oppure \"nessuno\"; una riga vuota per finire.\n";
        case Azione::LegamiConfermati: return "Scrivi le righe pronte di kzero proponi-legami, una per riga; una riga vuota per finire.\n";
        case Azione::Deroga:
            return "Scrivi \"giorni: lunedi, mercoledi\" (o \"tutti\"), \"dalle: 09:30\", \"alle: 09:45\", \"motivo: ...\", \"autorizzata da: ...\"; una "
                   "riga vuota per finire.\n";
        case Azione::OrarioVisto: return "Scrivi \"motivo: ...\" (perche' l'ora della scheda va bene cosi'); una riga vuota per finire.\n";
        default: return nullptr;
    }
}

Risultato esegui_scrittura(Azione azione, const DefinizioneComando& comando, const Parametri& par) {
    const fs::path cartella(par.argomenti.at(0));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome, kCosaScritta);
    const auto ingresso = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*ingresso, par.utente);
    cripto::niente_core_dump();
    // I valori dopo la password, prima di aprire la cassaforte.
    std::vector<std::string> righe;
    if (const char* aiuto = aiuto_di(azione)) righe = righe_dall_ingresso(aiuto);
    const std::string nota = std::string("schede persona (") + nome_azione(azione) + ")";
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome,
                                            accesso::classi_chieste(par), "anteprima delle " + nota,
                                            accesso::ambiente());
        elenco::permessi(a.cassaforte.permessi(), par.utente, comando.nome, kCosaScritta);
        const ValoriCassaforte v = chiusura::valori_di(a.cassaforte);
        const Calcolo c = calcola(azione, leggi_pacchetto(CartellaSuDisco(cartella), &v), par, righe, cartella.string());
        const cassaforte::Riepilogo r = a.cassaforte.riepilogo();
        return uscita(comando, par, c, false, r, a.registro.voci.size(), elenco::avvisi_di(r, par.utente));
    }
    std::optional<Calcolo> calcolo;
    const cassaforte::Riepilogo r = elenco::scrivi(cartella, manifesto, par.utente, password, comando.nome, [&](const Lettura& vecchia) {
        calcolo = calcola(azione, vecchia, par, righe, cartella.string());
        return std::make_pair(calcolo->nuova, calcolo->nota);
    }, accesso::classi_chieste(par));
    return uscita(comando, par, *calcolo, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

Azione azione_di(const DefinizioneComando& c, const Parametri& p) {
    if (c.nome == "nuova-scheda-persona") return Azione::Nuova;
    if (c.nome == "cambia-scheda-persona") return Azione::Cambia;
    if (c.nome == "togli-scheda-persona") return Azione::Togli;
    if (c.nome == "stessa-persona") return p.no ? Azione::Diverse : Azione::Stessa;
    if (c.nome == "cambia-persona") return Azione::CambiaPersona;
    if (c.nome == "orario-persona") return p.togli ? Azione::OrarioTolto : Azione::Orario;
    if (c.nome == "chi-fa-viaggio") return p.togli ? Azione::ChiFaTolto : Azione::ChiFa;
    if (c.nome == "sospendi-schede-persona") return p.togli ? Azione::SospensioneTolta : Azione::Sospendi;
    if (c.nome == "consegna-persona") return p.togli ? Azione::ConsegnaTolta : p.fino_al ? Azione::ConsegnaAccorciata : Azione::Consegna;
    if (c.nome == "casa-persona") return Azione::Casa;
    if (c.nome == "indirizzo-casa") return Azione::Indirizzo;
    if (c.nome == "indirizzo-visto") return p.togli ? Azione::IndirizzoVistoTolto : Azione::IndirizzoVisto;
    if (c.nome == "punto-persona") {
        if (p.punto.empty()) return Azione::Punto;
        return p.togli ? Azione::PuntoTolto : p.fino_al ? Azione::PuntoAccorciato : Azione::PuntoCompletato;
    }
    if (c.nome == "deroga-persona") return p.togli ? Azione::DerogaTolta : Azione::Deroga;
    if (c.nome == "lega-persona") return p.togli ? Azione::LegameTolto : p.fino_al ? Azione::LegameAccorciato : Azione::Legame;
    if (c.nome == "conferma-legami") return Azione::LegamiConfermati;
    if (c.nome == "orario-visto") return p.togli ? Azione::OrarioVistoTolto : Azione::OrarioVisto;
    throw std::logic_error("comando delle schede persona sconosciuto");
}

// --- L'elenco (kzero schede-persona) -------------------------------------------------------------------------------------------

Json lato_uscita(const kzero::PersonSide& s, bool nomi) {
    Json j = {{"tipo", s.kind == kzero::PersonSideKind::Home ? "casa" : s.kind == kzero::PersonSideKind::Place ? "luogo" : "testo"},
              {"luogo", s.kind == kzero::PersonSideKind::Place ? Json(s.place) : Json(nullptr)},
              {"testo", s.kind == kzero::PersonSideKind::Text && nomi ? Json(s.text) : Json(nullptr)}};
    if (nomi && s.address && !s.address->empty())
        j["indirizzo"] = {{"via", s.address->street}, {"via2", s.address->street2}, {"citta", s.address->town}, {"valle", s.address->valley}};
    else
        j["indirizzo"] = nullptr;
    return j;
}
std::string lato_testo(const kzero::PersonSide& s, bool nomi) {
    std::string t;
    switch (s.kind) {
        case kzero::PersonSideKind::Home: t = "casa"; break;
        case kzero::PersonSideKind::Place: t = s.place; break;
        case kzero::PersonSideKind::Text: t = nomi ? "\"" + s.text + "\" (non riconosciuto)" : std::string("un luogo non riconosciuto (il testo e' riservato)"); break;
    }
    if (nomi && s.address && !s.address->empty()) {
        std::vector<std::string> a;
        for (const std::string* x : {&s.address->street, &s.address->street2, &s.address->town, &s.address->valley})
            if (!x->empty()) a.push_back(*x);
        t += " (" + elenco_testo(a) + ")";
    }
    return t;
}


// --- K-032: finestre e calendario nell'elenco --------------------------------------------------------------------------------

Json intervallo_json(const std::optional<kzero::MinuteRange>& r) {
    if (!r) return nullptr;
    return {{"dalle", ora_json(r->from)}, {"alle", ora_json(r->to)}};
}
const char* codice_non_controllabile(kzero::WindowUncheckable u) {
    switch (u) {
        case kzero::WindowUncheckable::NotInstitute: return "non_scuola";
        case kzero::WindowUncheckable::ManyInstitutes: return "piu_scuole";
        case kzero::WindowUncheckable::NoTimetable: return "senza_orario";
        case kzero::WindowUncheckable::TherapyNoTimetable: return "terapia_senza_orario";
        case kzero::WindowUncheckable::None: break;
    }
    return "";
}
const char* nome_regola(kzero::WindowRuleKind k) {
    switch (k) {
        case kzero::WindowRuleKind::Window: return "finestra";
        case kzero::WindowRuleKind::FixedTime: return "orario_fisso";
        case kzero::WindowRuleKind::Waits: return "attese";
        case kzero::WindowRuleKind::Missing: return "mancante";
    }
    return "mancante";
}
// Il testo della finestra di un giorno: la regola, o perche' non si controlla.
std::string finestra_del_giorno(const kzero::TripWindow& w) {
    if (!w.checkable()) return "non controllabile: " + non_controllabile_testo(w.uncheckable);
    std::string t = regola_testo(w);
    if (w.uncheckable == kzero::WindowUncheckable::TherapyNoTimetable) t += "; " + non_controllabile_testo(w.uncheckable);
    return t;
}
Json finestra_json(const kzero::TripWindow& w) {
    const bool da_regolamento = w.regulation && (w.rule_kind == kzero::WindowRuleKind::Window || w.rule_kind == kzero::WindowRuleKind::FixedTime ||
                                                 (w.rule_kind == kzero::WindowRuleKind::Waits && w.wait_source == kzero::WaitSource::Regulation));
    Json a = Json::array();
    for (kzero::Minutes m : w.authorized) a.push_back(ora_testo(m));
    return {{"controllabile", w.checkable()},
            {"non_controllabile", w.uncheckable == kzero::WindowUncheckable::None ? Json(nullptr) : Json(codice_non_controllabile(w.uncheckable))},
            {"scuola", w.institute ? Json(w.institute->code) : Json(nullptr)},
            {"centro", w.institute ? Json(w.center) : Json(nullptr)},
            {"orario_centro", intervallo_json(w.hard)},
            {"regola", w.checkable() ? Json(nome_regola(w.rule_kind)) : Json(nullptr)},
            {"regolamento", da_regolamento ? Json(w.regulation->code) : Json(nullptr)},
            {"attesa", w.wait_source ? Json(*w.wait_source == kzero::WaitSource::Agreed ? "concordata" : "regolamento") : Json(nullptr)},
            {"intervallo_regola", intervallo_json(w.rule)},
            {"con_accordi", intervallo_json(w.agreed)},
            {"appuntamento", ora_json(w.appointment)},
            {"autorizzati", a},
            {"bordo_ditta", intervallo_json(w.company)},
            {"anticipo_ditta_minuti", w.company_entry && w.company_entry->lead_min ? Json(*w.company_entry->lead_min) : Json(nullptr)},
            {"testo", finestra_del_giorno(w)}};
}

// La finestra di una versione per un giorno della settimana, a tratti di giorni consecutivi con la stessa finestra (gli orari dei centri
// cambiano con i periodi).
struct Tratto {
    kzero::Day dal = 0, al = 0;
    kzero::TripWindow w;
    std::string testo;
};
std::vector<Tratto> tratti_della_finestra(const kzero::Index& idx, const kzero::PersonCard& c, const kzero::PersonCardVersion& x, kzero::Weekday g) {
    std::vector<Tratto> out;
    if (x.valid.from > x.valid.to) return out;
    for (kzero::Day d = primo_giorno(x.valid.from, g); d <= x.valid.to; d += 7) {
        Tratto t;
        t.w = kzero::trip_window(idx, c, x, d);
        t.testo = finestra_del_giorno(t.w);
        if (!out.empty() && out.back().testo == t.testo) {
            out.back().al = d;
            continue;
        }
        t.dal = t.al = d;
        out.push_back(std::move(t));
    }
    return out;
}

const char* nome_calendario(kzero::CalendarCover c) {
    switch (c) {
        case kzero::CalendarCover::None: return "nessuno";
        case kzero::CalendarCover::Outside: return "fuori_periodo";
        case kzero::CalendarCover::Open: return "aperto";
        case kzero::CalendarCover::Closed: return "chiuso";
    }
    return "nessuno";
}
std::string calendario_testo(kzero::CalendarCover c) {
    switch (c) {
        case kzero::CalendarCover::None: return "nessun calendario (il viaggio si conta come senza calendario)";
        case kzero::CalendarCover::Outside: return "fuori dal periodo del calendario (il viaggio si conta come senza calendario)";
        case kzero::CalendarCover::Open: return "il calendario dice aperto";
        case kzero::CalendarCover::Closed: return "il calendario dice chiuso: nessun viaggio";
    }
    return std::string();
}

// Il giudizio dell'orario di un giorno (con --data). Fuori dalla regola e' un fatto comune (orari e finestre sono comuni); se una deroga lo
// copre e' un dato particolare (con l'orario della ditta: quello provvisorio del committente non guarda le deroghe).
const char* nome_giudizio(kzero::TimeVerdict k) {
    switch (k) {
        case kzero::TimeVerdict::Inside: return "dentro";
        case kzero::TimeVerdict::Derogated:
        case kzero::TimeVerdict::OutsideRule: return "fuori_regola";
        case kzero::TimeVerdict::OutsideHard: return "fuori_orario_centro";
        case kzero::TimeVerdict::Uncheckable: return "non_controllabile";
    }
    return "non_controllabile";
}
std::string giudizio_testo(kzero::TimeVerdict k, bool della_ditta, bool particolari) {
    switch (k) {
        case kzero::TimeVerdict::Inside: return "dentro la finestra";
        case kzero::TimeVerdict::Derogated:
        case kzero::TimeVerdict::OutsideRule:
            if (!della_ditta) return "fuori dalla regola: un orario da confermare";
            if (!particolari) return "fuori dalla regola (se una deroga lo ammette: dati particolari, --includi-dati-particolari)";
            return k == kzero::TimeVerdict::Derogated ? "fuori dalla regola, coperto da una deroga" : "fuori dalla regola, senza una deroga";
        case kzero::TimeVerdict::OutsideHard: return "fuori dall'orario del centro";
        case kzero::TimeVerdict::Uncheckable: return "non controllabile";
    }
    return std::string();
}

}  // namespace

// --- leggi-schede-persona -----------------------------------------------------------------------------------------------------

Risultato esegui_leggi_schede_persona(const DefinizioneComando& comando, const Parametri& par) {
    const std::string& percorso_file = par.argomenti.at(0);
    const fs::path cartella(par.argomenti.at(1));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    // Prima il file (e i suoi errori), senza password: un file rovinato non apre niente.
    const FileExcel file = leggi_file(percorso_file);
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome, kCosaScritta);
    // Il profilo, il contratto e i luoghi sono dati comuni (file normali): i titoli e le scelte si controllano prima della password.
    const Lettura senza_valori = leggi_pacchetto(CartellaSuDisco(cartella));
    pacchetto_pronto(senza_valori, cartella.string(), par.utente);
    const kzero::PersonProfile& profilo = profilo_di(senza_valori, par.profilo);
    const kzero::PersonSheet foglio = foglio_di(file, profilo);
    const Scelte scelte = scelte_di(par);
    {
        const kzero::Index idx(senza_valori.pacchetto);
        const kzero::Contract& ct = contratto_di(idx, par.contratto, &profilo);
        const kzero::PersonCardsRead letto = kzero::read_person_cards(foglio, profilo, senza_valori.pacchetto, ct.company.code);
        titoli_ok(letto, profilo);
        scelte_nel_file(scelte, letto, profilo);
    }
    const auto in = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*in, par.utente);
    cripto::niente_core_dump();
    const std::string nota_base = "schede persona, profilo " + par.profilo + ", contratto " + par.contratto + ", file " + file.impronta.substr(0, 16);
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome,
                                            accesso::classi_chieste(par),
                                            "anteprima della lettura delle " + nota_base, accesso::ambiente());
        elenco::permessi(a.cassaforte.permessi(), par.utente, comando.nome, kCosaScritta);
        const ValoriCassaforte v = chiusura::valori_di(a.cassaforte);
        const Lettura_ c = calcola_lettura(leggi_pacchetto(CartellaSuDisco(cartella), &v), par, foglio, scelte, cartella.string());
        const cassaforte::Riepilogo r = a.cassaforte.riepilogo();
        return uscita_lettura(comando, par, c, file.impronta, false, r, a.registro.voci.size(), elenco::avvisi_di(r, par.utente));
    }
    std::optional<Lettura_> calcolo;
    const cassaforte::Riepilogo r = elenco::scrivi(cartella, manifesto, par.utente, password, comando.nome, [&](const Lettura& vecchia) {
        calcolo = calcola_lettura(vecchia, par, foglio, scelte, cartella.string());
        return std::make_pair(calcolo->nuova, "lettura delle " + nota_base + ": " + nota_lettura(*calcolo));
    }, accesso::classi_chieste(par));
    return uscita_lettura(comando, par, *calcolo, file.impronta, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

SchedePersonaLette leggi_schede_persona_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::string& file_xlsx) {
    const kzero::PersonProfile& profilo = profilo_di(vecchia, par.profilo);
    const FileExcel f{file_xlsx, cripto::esadecimale(cripto::impronta(file_xlsx))};
    const kzero::PersonSheet foglio = foglio_di(f, profilo);
    const Scelte scelte = scelte_di(par);
    {
        const kzero::Index idx(vecchia.pacchetto);
        const kzero::Contract& ct = contratto_di(idx, par.contratto, &profilo);
        const kzero::PersonCardsRead letto = kzero::read_person_cards(foglio, profilo, vecchia.pacchetto, ct.company.code);
        titoli_ok(letto, profilo);
        scelte_nel_file(scelte, letto, profilo);
    }
    const Lettura_ c = calcola_lettura(vecchia, par, foglio, scelte, "(in memoria)");
    cassaforte::Riepilogo r;
    return {c.nuova, uscita_lettura(comando, par, c, f.impronta, true, r, 0, {})};
}

// --- I comandi a mano -----------------------------------------------------------------------------------------------------------

Risultato esegui_scheda_persona(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(azione_di(c, p), c, p); }

SchedaPersonaSu scheda_persona_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::vector<std::string>& righe) {
    const Calcolo c = calcola(azione_di(comando, par), vecchia, par, righe, "(in memoria)");
    cassaforte::Riepilogo r;
    return {c.nuova, uscita(comando, par, c, true, r, 0, {})};
}

// --- kzero schede-persona ---------------------------------------------------------------------------------------------------------

Risultato esegui_schede_persona(const DefinizioneComando& comando, const Parametri& par) {
    return schede_persona_su(comando, par, accesso::leggi_per_comando(par.argomenti.at(0), par, comando.nome, "elenco delle schede persona"));
}

Risultato schede_persona_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " +
                                                          par.argomenti.at(0) + ").");
    const kzero::Package& p = lc.lettura.pacchetto;
    const Visibilita& v = lc.visibilita;
    const bool nomi = nomi_visibili(v);
    if (!par.persona.empty() && !persona_in(p.transported, par.persona))
        throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "La persona '" + par.persona + "' non c'e' nel pacchetto (schede_persona.json).");
    std::vector<const kzero::PersonCard*> schede;
    bool trovata = par.scheda.empty();
    for (const kzero::PersonCard& c : p.person_cards) {
        if (!par.contratto.empty() && c.contract.code != par.contratto) continue;
        if (!par.persona.empty() && kzero::person_now(p, c.person) != kzero::person_now(p, par.persona)) continue;
        if (!par.scheda.empty() && c.code != par.scheda) continue;
        trovata = true;
        schede.push_back(&c);
    }
    if (!trovata) throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "La scheda persona '" + par.scheda + "' non c'e' nel pacchetto (schede_persona.json).");
    // K-032: le deroghe delle schede mostrate (con i dati particolari).
    const auto mostrata = [&](const kzero::Code& scheda) {
        return std::any_of(schede.begin(), schede.end(), [&](const kzero::PersonCard* c) { return c->code == scheda; });
    };
    const std::optional<kzero::Day> giorno = par.data;
    const kzero::Index idx(p);
    const auto nome_di = [&](const kzero::Code& persona) -> std::string {
        const kzero::TransportedPerson* t = persona_in(p.transported, persona);
        return nomi && t ? t->name : std::string();
    };
    // Il viaggio di un giorno (con --data): l'orario, chi lo fa, la sospensione, la consegna, il calendario e la finestra (K-032).
    struct Viaggio {
        std::optional<kzero::PersonTripDay> t;
        std::string consegna;   // "responsabile", "eccezione", "riservata"
        std::optional<kzero::TripWindow> w;   // il viaggio si fa, nostro o da decidere, con un orario
        kzero::Minutes ora = 0;
        bool della_ditta = false;             // l'orario della ditta (con le deroghe) o quello provvisorio del committente (senza)
        kzero::TimeVerdict giudizio = kzero::TimeVerdict::Uncheckable;
        std::optional<kzero::PersonStop> lato;   // K-033: sul lato della casa, dove la persona sale (andata) o scende (ritorno)
    };
    const auto viaggio_di = [&](const kzero::PersonCard& c) -> Viaggio {
        Viaggio x;
        if (!giorno) return x;
        x.t = kzero::person_trip(p, idx, c, *giorno);
        if (!x.t) return x;
        {
            const kzero::PersonCardVersion& ve = *x.t->version;
            const bool partenza = ve.content.direction == kzero::Direction::Outbound;
            const kzero::PersonStop s = kzero::person_stop_on(p, c.person, ve, partenza, *giorno);
            if (s.home_side) x.lato = s;
        }
        if (!v.particolari) {
            x.consegna = "riservata";
        } else {
            x.consegna = kzero::person_delivery_on(p, c.person, *x.t->version, *giorno) ? "eccezione" : "responsabile";
        }
        if (x.t->runs() && x.t->who.who != kzero::TripWho::Other) {
            x.della_ditta = x.t->state != kzero::PersonTimeState::Provisional && x.t->company_time;
            const std::optional<kzero::Minutes> ora = x.della_ditta ? x.t->company_time : x.t->client_time;
            if (ora) {
                x.w = kzero::trip_window(idx, c, *x.t->version, *giorno);
                x.ora = *ora;
                x.giudizio = x.della_ditta ? kzero::judge_company_time(p, c, *x.w, *giorno, x.ora).verdict : kzero::judge_client_time(*x.w, x.ora).verdict;
            }
        }
        return x;
    };
    // La finestra di una versione per i suoi giorni della settimana.
    const auto finestre_di = [&](const kzero::PersonCard& c, const kzero::PersonCardVersion& x) {
        std::vector<std::pair<kzero::Weekday, std::vector<Tratto>>> out;
        for (const kzero::PersonDayTimes& d : x.content.days) out.push_back({d.day, tratti_della_finestra(idx, c, x, d.day)});
        return out;
    };
    const auto luogo_json = [&](const kzero::PersonCardContent& k) -> Json {
        bool piu = false;
        const kzero::School* s = kzero::person_institute(idx, k, &piu);
        const std::optional<kzero::Code> luogo = kzero::person_place(k);
        return {{"luogo", luogo ? Json(*luogo) : Json(nullptr)}, {"scuola", s ? Json(s->code) : Json(nullptr)}, {"piu_scuole", piu},
                {"calendario", s && s->calendar ? Json(s->calendar->code) : Json(nullptr)}};
    };
    const auto luogo_testo = [&](const kzero::PersonCardContent& k) -> std::string {
        bool piu = false;
        const kzero::School* s = kzero::person_institute(idx, k, &piu);
        const std::optional<kzero::Code> luogo = kzero::person_place(k);
        if (!luogo) return "un luogo non riconosciuto: nessuna finestra, nessun calendario";
        if (piu) return *luogo + ", con piu' scuole o centri: nessuna finestra, nessun calendario";
        if (!s) return *luogo + ", che non e' una scuola o un centro: nessuna finestra, nessun calendario";
        return std::string(s->kind == kzero::InstituteKind::Center ? "il centro " : "la scuola ") + s->code + " (" + *luogo + "), " +
               (s->calendar ? "calendario " + s->calendar->code : std::string("senza calendario"));
    };

    // K-033: le persone mostrate (con --persona il suo gruppo; con --scheda o --contratto le persone delle schede mostrate; senza, tutte),
    // le loro case (codici: dati comuni), i loro punti e gli indirizzi dei luoghi privati (legati: solo con i nomi).
    std::set<kzero::Code> persone_mostrate;
    for (const kzero::TransportedPerson& tp : p.transported) {
        const kzero::Code ora = kzero::person_now(p, tp.code);
        bool si = par.persona.empty() && par.scheda.empty() && par.contratto.empty();
        if (!par.persona.empty()) si = ora == kzero::person_now(p, par.persona);
        else if (!si)
            for (const kzero::PersonCard* c : schede) si = si || kzero::person_now(p, c->person) == ora;
        if (si) persone_mostrate.insert(tp.code);
    }
    std::vector<const kzero::PersonHome*> case_mostrate;
    for (const kzero::PersonHome& e : p.person_homes)
        if (persone_mostrate.count(e.person)) case_mostrate.push_back(&e);
    std::stable_sort(case_mostrate.begin(), case_mostrate.end(),
                     [](auto a, auto b) { return std::make_pair(a->person, a->from) < std::make_pair(b->person, b->from); });
    std::vector<const kzero::PersonPoint*> punti_mostrati;
    for (const kzero::PersonPoint& x : p.person_points)
        if (persone_mostrate.count(x.person)) punti_mostrati.push_back(&x);
    std::stable_sort(punti_mostrati.begin(), punti_mostrati.end(), [](auto a, auto b) { return a->code < b->code; });
    std::set<kzero::Code> luoghi_privati;   // le case e i luoghi privati dei punti mostrati
    for (const kzero::PersonHome* e : case_mostrate)
        if (e->home) luoghi_privati.insert(*e->home);
    for (const kzero::PersonPoint* x : punti_mostrati)
        if (const kzero::Place* l = idx.place(x->place); l && l->is_private) luoghi_privati.insert(x->place);
    std::vector<const kzero::AddressWritten*> correzioni;
    for (const kzero::AddressWritten& a : p.addresses_written)
        if (luoghi_privati.count(a.home)) correzioni.push_back(&a);
    const auto lato_json = [&](const std::optional<kzero::PersonStop>& s) -> Json {
        if (!s) return nullptr;
        return {{"stato", nome_stato_casa(s->home.state)},
                {"casa", s->home.state == kzero::HomeState::Home ? Json(s->home.home) : Json(nullptr)},
                {"punto", s->point ? Json(s->point->code) : Json(nullptr)},
                {"punto_da_decidere", s->kind == kzero::PersonStopKind::Undecided},
                {"dove", s->kind == kzero::PersonStopKind::Point || s->kind == kzero::PersonStopKind::Home ? Json(s->place) : Json(nullptr)}};
    };
    const auto lato_testo_casa = [&](const kzero::PersonStop& s, bool andata) -> std::string {
        const std::string verbo = andata ? "sale " : "scende ";
        switch (s.kind) {
            case kzero::PersonStopKind::Point: return verbo + "al punto " + s.point->code + " (" + s.place + ")";
            case kzero::PersonStopKind::Home: return verbo + "a casa (" + s.place + ")";
            case kzero::PersonStopKind::NoHome:
                return s.home.state == kzero::HomeState::None ? std::string("nessuna casa: non si sa dove ") + (andata ? "sale" : "scende")
                                                              : std::string("casa non scritta: non si sa dove ") + (andata ? "sale" : "scende");
            case kzero::PersonStopKind::Undecided:
                return std::string("da decidere: ") + (s.home.state == kzero::HomeState::Undecided ? "persone unite con case diverse" : "piu' punti nello stesso giorno");
            case kzero::PersonStopKind::Side: break;
        }
        return std::string();
    };

    int consegne_note = 0;
    for (const kzero::DeliveryException& e : p.deliveries) consegne_note += e.known ? 1 : 0;
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["pacchetto"] = {{"codice", p.manifest.code}, {"nome", p.manifest.name}};
        j["giorno"] = giorno ? Json(kzero::text_from_day(*giorno)) : Json(nullptr);
        j["nomi_mostrati"] = nomi;
        j["particolari_mostrati"] = v.particolari;
        Json pj = Json::array();
        for (const kzero::TransportedPerson& t : p.transported) {
            if (!par.persona.empty() && kzero::person_now(p, t.code) != kzero::person_now(p, par.persona)) continue;
            Json sc = Json::array();
            for (const kzero::PersonCard& c : p.person_cards)
                if (c.person == t.code) sc.push_back(c.code);
            pj.push_back({{"codice", t.code}, {"nome", nomi && !t.name.empty() ? Json(t.name) : Json(nullptr)},
                          {"unita_a", t.merged_into ? Json(*t.merged_into) : Json(nullptr)}, {"nata", t.from_file ? "file" : "a_mano"},
                          {"data", kzero::text_from_day(t.mark.date)}, {"schede", sc}});
        }
        j["persone"] = pj;
        Json sj = Json::array();
        for (const kzero::PersonCard* c : schede) {
            Json vj = Json::array();
            for (const kzero::PersonCardVersion& x : c->versions) {
                const kzero::PersonCardContent& k = x.content;
                Json g = Json::array();
                for (const kzero::PersonDayTimes& d : k.days)
                    g.push_back({{"giorno", giorno_testo(d.day)}, {"arrivo", ora_json(d.arrival)}, {"partenza", ora_json(d.departure)}});
                Json dj = Json::array();
                for (const kzero::PersonCompany& d : k.companies) dj.push_back({{"testo", d.text}, {"azienda", d.company ? Json(*d.company) : Json(nullptr)}});
                Json part = nullptr;
                if (v.particolari)
                    part = {{"attrezzato", k.equipped ? Json(*k.equipped) : Json(nullptr)},
                            {"accompagnatore", k.escort ? Json(*k.escort) : Json(nullptr)},
                            {"accompagnatore_di", k.escort_by ? Json(nome_di_chi(*k.escort_by)) : Json(nullptr)},
                            {"tipo", k.kind ? Json(std::string(tipo_servizio(k.kind->kind)) + " / " + tipo_gruppo(k.kind->group)) : Json(nullptr)}};
                vj.push_back({{"versione", x.number}, {"dal", kzero::text_from_day(x.valid.from)}, {"al", kzero::text_from_day(x.valid.to)},
                              {"origine", x.origin == kzero::PersonVersionOrigin::Manual ? "a_mano" : "file"},
                              {"periodo", {{"dal", kzero::text_from_day(k.period.from)}, {"al", kzero::text_from_day(k.period.to)}}},
                              {"rinnovo", k.renew ? Json(*k.renew) : Json(nullptr)}, {"verso", nome_verso(k.direction)},
                              {"partenza", lato_uscita(k.departure, nomi)}, {"arrivo", lato_uscita(k.arrival, nomi)}, {"giorni", g},
                              {"ditte", dj}, {"chi", chi_json(k.who)}, {"particolari", part}});
                Json fj = Json::array();
                for (const auto& [giorno_s, tratti] : finestre_di(*c, x)) {
                    Json tj = Json::array();
                    for (const Tratto& tr : tratti)
                        tj.push_back({{"dal", kzero::text_from_day(tr.dal)}, {"al", kzero::text_from_day(tr.al)}, {"finestra", finestra_json(tr.w)}});
                    fj.push_back({{"giorno", giorno_testo(giorno_s)}, {"tratti", tj}});
                }
                vj.back()["luogo_che_conta"] = luogo_json(k);
                vj.back()["finestre"] = fj;
            }
            Json oj = Json::array();
            for (const kzero::PersonTimeChoice& s : c->times)
                oj.push_back({{"giorno", giorno_testo(s.day)}, {"dal", kzero::text_from_day(s.from)}, {"stato", nome_stato_orario(s.state)},
                              {"orario", ora_json(s.time)}, {"orario_committente", ora_json(s.client_time)}});
            Json cj = Json::array();
            for (const kzero::PersonWhoChoice& s : c->who)
                cj.push_back({{"giorno", giorno_testo(s.day)}, {"dal", kzero::text_from_day(s.from)}, {"chi", chi_json(s.who)}});
            const Viaggio vg = viaggio_di(*c);
            Json via = nullptr;
            if (vg.t) {
                Json fin = nullptr;
                if (vg.w)
                    fin = {{"orario", ora_testo(vg.ora)},
                           {"di", vg.della_ditta ? "ditta" : "committente"},
                           {"giudizio", nome_giudizio(vg.giudizio)},
                           {"coperto_da_deroga", vg.della_ditta && v.particolari && (vg.giudizio == kzero::TimeVerdict::Derogated ||
                                                                                      vg.giudizio == kzero::TimeVerdict::OutsideRule)
                                                     ? Json(vg.giudizio == kzero::TimeVerdict::Derogated)
                                                     : Json(nullptr)},
                           {"deroga_riservata", vg.della_ditta && !v.particolari && (vg.giudizio == kzero::TimeVerdict::Derogated ||
                                                                                     vg.giudizio == kzero::TimeVerdict::OutsideRule)},
                           {"finestra", finestra_json(*vg.w)}};
                via = {{"orario_committente", ora_json(vg.t->client_time)}, {"stato", nome_stato_orario(vg.t->state)},
                       {"orario_ditta", ora_json(vg.t->company_time)}, {"chi", chi_json(vg.t->who)},
                       {"sospesa", vg.t->suspension != nullptr},
                       {"motivo", vg.t->suspension ? Json(nome_motivo(vg.t->suspension->reason)) : Json(nullptr)}, {"consegna", vg.consegna},
                       {"calendario", nome_calendario(vg.t->calendar)}, {"finestra", fin}, {"lato_casa", lato_json(vg.lato)}};
            }
            const std::string n = nome_di(c->person);
            sj.push_back({{"codice", c->code}, {"committente", c->client.code}, {"contratto", c->contract.code},
                          {"profilo", c->profile.code.empty() ? Json(nullptr) : Json(c->profile.code)},
                          {"numero", c->number.empty() ? Json(nullptr) : Json(c->number)}, {"anno", c->year ? Json(c->year) : Json(nullptr)},
                          {"persona", c->person}, {"nome", n.empty() ? Json(nullptr) : Json(n)}, {"versioni", vj}, {"orari", oj}, {"chi_fa", cj},
                          {"viaggio", via}});
        }
        j["schede"] = sj;
        Json so = Json::array();
        for (const kzero::PersonSuspension& s : p.person_suspensions)
            so.push_back({{"per", nome_per(s.target)}, {"codice", s.code}, {"dal", kzero::text_from_day(s.range.from)},
                          {"al", kzero::text_from_day(s.range.to)}, {"motivo", nome_motivo(s.reason)}});
        j["sospensioni"] = so;
        Json co = nullptr;
        if (v.particolari) {
            co = Json::array();
            for (const kzero::DeliveryException& e : p.deliveries) {
                if (!e.known) continue;
                Json acc = Json::array();
                for (const kzero::Shortening& s : e.shortened)
                    acc.push_back({{"al_prima", kzero::text_from_day(s.previous_to)}, {"data", kzero::text_from_day(s.mark.date)}, {"riferimento", s.mark.reference}});
                co.push_back({{"persona", e.person}, {"verso", nome_verso(e.direction)}, {"casa", e.home},
                              {"luogo", e.home ? Json(nullptr) : Json(e.place)}, {"documento", e.document},
                              {"autorizzata_da", nomi && !e.authorized_by.empty() ? Json(e.authorized_by) : Json(nullptr)},
                              {"dal", kzero::text_from_day(e.range.from)}, {"al", kzero::text_from_day(e.range.to)},
                              {"giorni", e.days ? Json(giorni_nomi(e.days)) : Json(nullptr)},
                              {"punto", e.point.empty() ? Json(nullptr) : Json(e.point)}, {"accorciamenti", acc}});
            }
        }
        j["consegne"] = {{"numero", static_cast<int>(p.deliveries.size())}, {"voci", co}};
        Json de = nullptr;
        if (v.particolari) {
            de = Json::array();
            for (const kzero::PersonDerogation& g : p.person_derogations) {
                if (!g.known || !mostrata(g.card)) continue;
                Json gg = Json::array();
                for (int i = 0; i < 7; ++i)
                    if (g.days.has(static_cast<kzero::Weekday>(i))) gg.push_back(giorno_testo(static_cast<kzero::Weekday>(i)));
                de.push_back({{"scheda", g.card}, {"giorni", gg}, {"dal", kzero::text_from_day(g.range.from)}, {"al", kzero::text_from_day(g.range.to)},
                              {"dalle", ora_testo(g.from_time)}, {"alle", ora_testo(g.to_time)}, {"motivo", g.reason},
                              {"autorizzata_da", nomi && !g.authorized_by.empty() ? Json(g.authorized_by) : Json(nullptr)},
                              {"data", kzero::text_from_day(g.mark.date)}, {"riferimento", g.mark.reference}});
            }
        }
        j["deroghe"] = {{"riservate", !v.particolari}, {"voci", de}};   // senza i particolari "riservato" sempre, anche senza deroghe
        // K-033
        Json ca = Json::array();
        for (const kzero::PersonHome* e : case_mostrate)
            ca.push_back({{"persona", e->person}, {"dal", kzero::text_from_day(e->from)}, {"casa", e->home ? Json(*e->home) : Json(nullptr)},
                          {"nessuna", !e->home}, {"anche_per", e->also_for},
                          {"sostituita", e->replaced ? Json{{"data", kzero::text_from_day(e->replaced->date)}, {"riferimento", e->replaced->reference}} : Json(nullptr)},
                          {"data", kzero::text_from_day(e->mark.date)}, {"riferimento", e->mark.reference}});
        j["case"] = ca;
        Json pu = Json::array();
        for (const kzero::PersonPoint* x : punti_mostrati) {
            Json acc = Json::array();
            for (const kzero::Shortening& s : x->shortened)
                acc.push_back({{"al_prima", kzero::text_from_day(s.previous_to)}, {"data", kzero::text_from_day(s.mark.date)}, {"riferimento", s.mark.reference}});
            pu.push_back({{"codice", x->code}, {"persona", x->person}, {"verso", nome_verso(x->direction)},
                          {"giorni", x->days ? Json(giorni_nomi(x->days)) : Json(nullptr)}, {"dal", kzero::text_from_day(x->range.from)},
                          {"al", kzero::text_from_day(x->range.to)}, {"luogo", x->place}, {"accorciamenti", acc},
                          {"documento", v.particolari && x->document_known
                                            ? Json{{"scritto", x->has_document},
                                                   {"testo", x->has_document ? Json(x->document) : Json(nullptr)},
                                                   {"autorizzata_da", x->has_document && nomi ? Json(x->authorized_by) : Json(nullptr)}}
                                            : Json(nullptr)},
                          {"data", kzero::text_from_day(x->mark.date)}, {"riferimento", x->mark.reference}});
        }
        j["punti"] = {{"voci", pu}, {"documenti_riservati", !v.particolari}};
        Json in = nullptr;
        if (nomi) {
            in = Json::array();
            for (const kzero::Code& l : luoghi_privati)
                if (const kzero::Place* x = idx.place(l)) in.push_back({{"luogo", l}, {"indirizzo", indirizzo_json(*x)}});
        }
        Json corr = Json::array();
        for (const kzero::AddressWritten* a : correzioni)
            corr.push_back({{"casa", a->home}, {"campi", a->fields}, {"data", kzero::text_from_day(a->mark.date)}, {"riferimento", a->mark.reference}});
        j["indirizzi"] = {{"riservati", !nomi}, {"voci", in}, {"correzioni", corr}};
        return {testo_json(j), 0};
    }
    std::string t = "Schede persona" + (par.contratto.empty() ? std::string() : ", contratto " + par.contratto) +
                    (giorno ? ", viaggi del " + kzero::text_from_day(*giorno) : std::string()) + ".\n";
    if (schede.empty()) t += "Nessuna scheda.\n";
    for (const kzero::PersonCard* c : schede) {
        const std::string n = nome_di(c->person);
        t += "Scheda " + c->code + (c->number.empty() ? " (scritta a mano)" : ", Numero " + c->number) + ", committente " + c->client.code +
             ", contratto " + c->contract.code + ", persona " + c->person + (n.empty() ? "" : " (" + n + ")") + ".\n";
        for (const kzero::PersonCardVersion& x : c->versions) {
            const kzero::PersonCardContent& k = x.content;
            std::vector<std::string> g;
            for (const kzero::PersonDayTimes& d : k.days) g.push_back(giorno_testo(d.day) + " " + ora_opz(k.reference(d.day)));
            t += "  Versione " + std::to_string(x.number) + (x.origin == kzero::PersonVersionOrigin::Manual ? " (a mano)" : "") + ": vale dal " +
                 kzero::text_from_day(x.valid.from) + " al " + kzero::text_from_day(x.valid.to) + "; " + nome_verso(k.direction) + " da " +
                 lato_testo(k.departure, nomi) + " a " + lato_testo(k.arrival, nomi) + "; " + elenco_testo(g) + "; chi fa i viaggi: " + chi_testo(k.who) + ".\n";
            if (v.particolari && (k.equipped || k.escort || k.kind)) {
                std::vector<std::string> pp;
                if (k.equipped) pp.push_back(std::string("mezzo attrezzato ") + (*k.equipped ? "si'" : "no"));
                if (k.escort) pp.push_back(std::string("accompagnatore ") + (*k.escort ? "si'" : "no") + (k.escort_by ? std::string(" (") + nome_di_chi(*k.escort_by) + ")" : ""));
                if (k.kind) pp.push_back(std::string("tipo ") + tipo_servizio(k.kind->kind) + " / " + tipo_gruppo(k.kind->group));
                t += "    " + elenco_testo(pp) + ".\n";
            }
            t += "    Luogo che conta: " + luogo_testo(k) + ".\n";
            // Le finestre: i giorni con la stessa finestra (un tratto solo) insieme; con piu' tratti, giorno per giorno.
            std::vector<std::pair<std::string, std::vector<std::string>>> uguali;
            for (const auto& [giorno_s, tratti] : finestre_di(*c, x)) {
                if (tratti.size() == 1) {
                    const std::string& unico = tratti.front().testo;
                    auto it = std::find_if(uguali.begin(), uguali.end(), [&unico](const auto& u) { return u.first == unico; });
                    if (it == uguali.end()) uguali.push_back({tratti.front().testo, {giorno_testo(giorno_s)}});
                    else it->second.push_back(giorno_testo(giorno_s));
                    continue;
                }
                std::string r;
                for (const Tratto& tr : tratti)
                    r += (r.empty() ? "" : "; ") + std::string("dal ") + kzero::text_from_day(tr.dal) + " al " + kzero::text_from_day(tr.al) + ": " + tr.testo;
                t += "    Finestra " + giorno_testo(giorno_s) + ": " + r + ".\n";
            }
            for (const auto& [testo_f, gg] : uguali) t += "    Finestra (" + elenco_testo(gg) + "): " + testo_f + ".\n";
        }
        for (const kzero::PersonTimeChoice& s : c->times)
            t += "  Orario della ditta, " + giorno_testo(s.day) + " dal " + kzero::text_from_day(s.from) + ": " + nome_stato_orario(s.state) +
                 (s.time ? " " + kzero::text_from_minutes(*s.time) : std::string()) + " (orario del committente allora: " + ora_opz(s.client_time) + ").\n";
        for (const kzero::PersonWhoChoice& s : c->who)
            t += "  Chi fa il viaggio, " + giorno_testo(s.day) + " dal " + kzero::text_from_day(s.from) + ": " + chi_testo(s.who) + ".\n";
        const Viaggio vg = viaggio_di(*c);
        if (giorno) {
            if (!vg.t) {
                t += "  Il " + kzero::text_from_day(*giorno) + ": nessun viaggio.\n";
            } else {
                t += "  Il " + kzero::text_from_day(*giorno) + ": orario del committente " + ora_opz(vg.t->client_time) + ", della ditta " +
                     nome_stato_orario(vg.t->state) + (vg.t->company_time ? " " + kzero::text_from_minutes(*vg.t->company_time) : std::string()) +
                     "; chi lo fa: " + chi_testo(vg.t->who) +
                     (vg.t->suspension ? std::string("; sospeso (") + nome_motivo(vg.t->suspension->reason) + ")" : std::string()) + "; consegna " +
                     (vg.consegna == "riservata" ? "riservata (--includi-dati-particolari)"
                                                 : vg.consegna == "eccezione" ? "con l'eccezione scritta" : "a un responsabile") +
                     "; " + calendario_testo(vg.t->calendar) + ".\n";
                if (vg.w)
                    t += "    Finestra: l'orario " + std::string(vg.della_ditta ? "della ditta " : "del committente (provvisorio) ") + ora_testo(vg.ora) +
                         " e' " + giudizio_testo(vg.giudizio, vg.della_ditta, v.particolari) + " [" + finestra_del_giorno(*vg.w) + "].\n";
                if (vg.lato) t += "    Lato della casa: " + lato_testo_casa(*vg.lato, vg.t->version->content.direction == kzero::Direction::Outbound) + ".\n";
            }
        }
    }
    for (const kzero::PersonSuspension& s : p.person_suspensions)
        t += std::string("Sospensione: ") + nome_per(s.target) + " " + s.code + " dal " + kzero::text_from_day(s.range.from) + " al " +
             kzero::text_from_day(s.range.to) + " (" + nome_motivo(s.reason) + ").\n";
    if (!p.deliveries.empty()) {
        if (!v.particolari) {
            t += "Eccezioni alla consegna: " + std::to_string(p.deliveries.size()) + " (dati particolari: --includi-dati-particolari).\n";
        } else {
            for (const kzero::DeliveryException& e : p.deliveries)
                if (e.known)
                {
                    const std::vector<std::string> gg = giorni_nomi(e.days);
                    t += "Eccezione alla consegna: " + e.person + " (" + nome_verso(e.direction) + "), " + (e.home ? std::string("a casa") : "in " + e.place) +
                         (gg.empty() ? std::string() : ", il " + elenco_testo(gg)) + ", dal " + kzero::text_from_day(e.range.from) + " al " +
                         kzero::text_from_day(e.range.to) + ", documento \"" + e.document + "\"" +
                         (nomi && !e.authorized_by.empty() ? ", chi l'ha autorizzata: " + e.authorized_by : std::string()) +
                         (e.point.empty() ? std::string() : ", legata al punto " + e.point) + ".\n";
                    for (const kzero::Shortening& s : e.shortened)
                        t += "  Accorciata il " + kzero::text_from_day(s.mark.date) + " (" + s.mark.reference + "): prima fino al " + kzero::text_from_day(s.previous_to) + ".\n";
                }
        }
    }
    // Le deroghe: senza i dati particolari "riservato" sempre, anche quando non ce ne sono (il loro numero direbbe chi ne ha).
    if (!v.particolari) {
        t += "Deroghe alle finestre: riservate (dati particolari: --includi-dati-particolari).\n";
    } else {
        int quante = 0;
        for (const kzero::PersonDerogation& g : p.person_derogations) {
            if (!g.known || !mostrata(g.card)) continue;
            ++quante;
            std::vector<std::string> gg;
            for (int i = 0; i < 7; ++i)
                if (g.days.has(static_cast<kzero::Weekday>(i))) gg.push_back(giorno_testo(static_cast<kzero::Weekday>(i)));
            t += "Deroga: scheda " + g.card + ", " + elenco_testo(gg) + ", dal " + kzero::text_from_day(g.range.from) + " al " +
                 kzero::text_from_day(g.range.to) + ", orari dalle " + ora_testo(g.from_time) + " alle " + ora_testo(g.to_time) + ", motivo \"" + g.reason +
                 "\"" + (nomi && !g.authorized_by.empty() ? ", chi l'ha autorizzata: " + g.authorized_by : std::string()) + ".\n";
        }
        if (quante == 0) t += "Deroghe alle finestre: nessuna.\n";
    }
    // K-033: la storia delle case, i punti fuori casa, gli indirizzi (con i nomi) e le correzioni.
    for (const kzero::PersonHome* e : case_mostrate)
        t += "Casa di " + e->person + " dal " + kzero::text_from_day(e->from) + ": " + (e->home ? *e->home : std::string("nessuna")) +
             (e->also_for.empty() ? std::string() : " (anche per " + elenco_testo(e->also_for) + ")") + "; scritta il " +
             kzero::text_from_day(e->mark.date) + " (" + e->mark.reference + ")" +
             (e->replaced ? "; sostituita il " + kzero::text_from_day(e->replaced->date) + " (" + e->replaced->reference + "): non conta piu'" : std::string()) +
             ".\n";
    for (const kzero::PersonPoint* x : punti_mostrati) {
        const std::vector<std::string> gg = giorni_nomi(x->days);
        t += "Punto fuori casa " + x->code + ": " + x->person + " (" + nome_verso(x->direction) + "), " +
             (x->direction == kzero::Direction::Outbound ? "sale in " : "scende in ") + x->place + ", " +
             (gg.empty() ? std::string("tutti i giorni") : elenco_testo(gg)) + ", dal " + kzero::text_from_day(x->range.from) + " al " +
             kzero::text_from_day(x->range.to) + "; documento della famiglia: " +
             (!v.particolari || !x->document_known ? std::string("riservato (--includi-dati-particolari)")
              : x->has_document                    ? "\"" + x->document + "\"" + (nomi ? ", chi l'ha autorizzato: " + x->authorized_by : std::string())
                                                   : std::string("nessuno")) +
             ".\n";
        for (const kzero::Shortening& s : x->shortened)
            t += "  Accorciato il " + kzero::text_from_day(s.mark.date) + " (" + s.mark.reference + "): prima fino al " + kzero::text_from_day(s.previous_to) + ".\n";
    }
    if (nomi) {
        for (const kzero::Code& l : luoghi_privati)
            if (const kzero::Place* x = idx.place(l)) t += "Indirizzo di " + l + ": " + indirizzo_testo(*x) + ".\n";
    }
    for (const kzero::AddressWritten* a : correzioni)
        t += "Indirizzo di " + a->home + " corretto il " + kzero::text_from_day(a->mark.date) + " (" + a->mark.reference + "): " + elenco_testo(a->fields) + ".\n";
    (void)consegne_note;
    if (!nomi) t += "Nomi e case non mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme.\n";
    return {t, 0};
}

// --- K-034: kzero proponi-legami e kzero legami-persona (leggono soltanto; solo codici; dal K-035 la finestra sull'ora della scheda in
// kzero legami-persona: la deroga che copre o e' scaduta solo con i dati particolari, senza la stessa uscita per tutti) -------------

namespace {

const char* nome_blocco(kzero::LinkBlock b) {
    switch (b) {
        case kzero::LinkBlock::NoHome: return "senza_casa";
        case kzero::LinkBlock::Undecided: return "da_decidere";
        case kzero::LinkBlock::TextSide: return "luogo_testo";
        case kzero::LinkBlock::None: break;
    }
    return "nessuno";
}
std::string blocco_testo(kzero::LinkBlock b) {
    switch (b) {
        case kzero::LinkBlock::NoHome: return "la persona non ha una casa quel giorno: nessuna proposta (vedi l'avviso K-CTR-230)";
        case kzero::LinkBlock::Undecided: return "la casa o il punto e' da decidere: nessuna proposta (vedi l'avviso K-CTR-237)";
        case kzero::LinkBlock::TextSide:
            return "un luogo della scheda persona non e' riconosciuto (testo): nessuna proposta (vedi l'avviso K-CTR-213)";
        case kzero::LinkBlock::None: break;
    }
    return std::string();
}
std::string riga_pronta_legame(const kzero::Package& p, const kzero::Code& scheda, const kzero::PersonLinkRule& r) {
    const kzero::ServiceCard* s = kzero::card_by_id(p, r.card_id);
    std::string t = scheda + ": " + (s ? s->code : r.card_id) + " / " + r.board.place + " / " + std::to_string(r.board.occurrence) + " -> " +
                    r.alight.place + " / " + std::to_string(r.alight.occurrence);
    const std::vector<std::string> g = giorni_nomi(r.days);
    if (!g.empty()) {
        t += " / ";
        for (std::size_t i = 0; i < g.size(); ++i) t += (i ? ", " : "") + g[i];
    }
    // K-038: la coda del completamento.
    if (r.part_b) {
        const kzero::ServiceCard* b = kzero::card_by_id(p, r.part_b->card_id);
        t += " / scheda b: " + (b ? b->code : r.part_b->card_id) + " / " + r.part_b->board.place + " / " + std::to_string(r.part_b->board.occurrence) +
             " -> " + r.part_b->alight.place + " / " + std::to_string(r.part_b->alight.occurrence);
    } else if (r.other_company) {
        t += " / altra ditta" + (r.other_company->company ? ": " + *r.other_company->company : std::string());
    }
    return t;
}
std::string attesa_testo(int minuti) { return std::to_string(minuti) + (minuti == 1 ? " minuto" : " minuti"); }
Json passaggio_uscita(const kzero::LinkPassage& x, const kzero::Card* k, std::optional<std::size_t> riga) {
    Json j = {{"luogo", x.place}, {"volta", x.occurrence}};
    j["riga"] = riga ? Json(*riga + 1) : Json(nullptr);
    j["orario"] = k && riga && *riga < k->stops.size() ? Json(kzero::text_from_minutes(k->stops[*riga].time)) : Json(nullptr);
    return j;
}
std::string distanza_testo(const kzero::LinkCandidate& c) {
    if (!c.time) return c.transfer ? "senza ora confrontabile (trasbordo)" : "senza ora";
    std::string t = "ora " + kzero::text_from_minutes(*c.time);
    if (c.distance) t += " (" + std::to_string(*c.distance) + (*c.distance == 1 ? " minuto" : " minuti") + " dall'orario della persona)";
    return t;
}
// K-038: le schede B candidate di un giorno (proposte_legami versione 2).
Json catena_proposta_json(const kzero::Package& p, const kzero::LinkDayProposal& g) {
    if (!g.chain_rule) return Json(nullptr);
    const kzero::ServiceCard* a = kzero::card_by_id(p, g.chain_rule->card_id);
    Json b = Json::array();
    for (const kzero::LinkChainCandidate& c : g.chain)
        b.push_back({{"scheda", c.card->code},
                     {"id", c.card->id},
                     {"versione", c.version->number},
                     {"sale", passaggio_uscita(c.board, &c.version->card, c.board_row)},
                     {"scende", passaggio_uscita(c.alight, &c.version->card, c.alight_row)},
                     {"ora_trasbordo", kzero::text_from_minutes(c.time_transfer)},
                     {"ora_centro", kzero::text_from_minutes(c.time_center)},
                     {"attesa_minuti", c.wait},
                     {"distanza_minuti", c.distance ? Json(*c.distance) : Json(nullptr)}});
    return {{"scheda_a", a ? a->code : g.chain_rule->card_id},
            {"sale", {{"luogo", g.chain_rule->board.place}, {"volta", g.chain_rule->board.occurrence}}},
            {"scende", {{"luogo", g.chain_rule->alight.place}, {"volta", g.chain_rule->alight.occurrence}}},
            {"trasbordo", g.transfer_place},
            {"a_voce", g.verbal},
            {"ora_a", kzero::text_from_minutes(g.time_a)},
            {"schede_b", b}};
}

const kzero::PersonCard* scheda_persona_cercata(const kzero::Package& p, const Parametri& par) {
    if (!par.persona.empty() && !persona_in(p.transported, par.persona))
        throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "La persona '" + par.persona + "' non c'e' nel pacchetto (schede_persona.json).");
    if (par.scheda.empty()) return nullptr;
    for (const kzero::PersonCard& c : p.person_cards)
        if (c.code == par.scheda) return &c;
    throw ErroreKZero(Errore::SchedaPersonaNonTrovata, "La scheda persona '" + par.scheda + "' non c'e' nel pacchetto (schede_persona.json).");
}

accesso::LetturaPerComando lettura_dei_legami(const DefinizioneComando& comando, const Parametri& par, const char* nota) {
    accesso::LetturaPerComando lc = accesso::leggi_per_comando(par.argomenti.at(0), par, comando.nome, nota);
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " +
                                                          par.argomenti.at(0) + ").");
    return lc;
}

}  // namespace

Risultato esegui_proponi_legami(const DefinizioneComando& comando, const Parametri& par) {
    return proponi_legami_su(comando, par, lettura_dei_legami(comando, par, "proposta dei legami delle schede persona"));
}

Risultato proponi_legami_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const kzero::Index idx(p);
    scheda_persona_cercata(p, par);
    const std::vector<kzero::LinkProposal> proposte = kzero::propose_links(p, idx, *par.dal, par.scheda, par.persona, par.tutti);
    std::vector<std::string> pronte;
    for (const kzero::LinkProposal& x : proposte)
        for (const kzero::PersonLinkRule& r : x.ready) pronte.push_back(riga_pronta_legame(p, x.card->code, r));
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["dal"] = kzero::text_from_day(*par.dal);
        Json schede = Json::array();
        for (const kzero::LinkProposal& x : proposte) {
            Json giorni = Json::array();
            for (const kzero::LinkDayProposal& g : x.days) {
                Json cand = Json::array();
                for (const kzero::LinkCandidate& c : g.candidates)
                    cand.push_back({{"scheda", c.card->code},
                                    {"id", c.card->id},
                                    {"versione", c.version->number},
                                    {"sale", passaggio_uscita(c.board, &c.version->card, c.board_row)},
                                    {"scende", passaggio_uscita(c.alight, &c.version->card, c.alight_row)},
                                    {"orario", c.time ? Json(kzero::text_from_minutes(*c.time)) : Json(nullptr)},
                                    {"distanza_minuti", c.distance ? Json(*c.distance) : Json(nullptr)},
                                    {"trasbordo", c.transfer},
                                    {"a_voce", c.verbal}});
                Json stessa = Json::array();
                for (const kzero::LinkSameHome& h : g.same_home)
                    stessa.push_back({{"scheda", h.card->code}, {"id", h.card->id}, {"versione", h.version->number}, {"luogo", h.place}, {"volta", h.occurrence}});
                giorni.push_back({{"giorno", giorno_testo(g.weekday)},
                                  {"dal", kzero::text_from_day(g.day)},
                                  {"catena", catena_proposta_json(p, g)},
                                  {"chi_da_decidere", g.undecided},
                                  {"orario_persona", g.person_time ? Json(kzero::text_from_minutes(*g.person_time)) : Json(nullptr)},
                                  {"blocco", g.block == kzero::LinkBlock::None ? Json(nullptr) : Json(nome_blocco(g.block))},
                                  {"lato_casa", g.home_place.empty() ? Json(nullptr) : Json(g.home_place)},
                                  {"casa", g.home_is_home},
                                  {"lato_centro", g.center_place.empty() ? Json(nullptr) : Json(g.center_place)},
                                  {"candidati", cand},
                                  {"stessa_casa", stessa}});
            }
            Json pr = Json::array();
            for (const kzero::PersonLinkRule& r : x.ready) {
                const kzero::ServiceCard* s = kzero::card_by_id(p, r.card_id);
                pr.push_back({{"giorni", r.days ? Json(giorni_nomi(r.days)) : Json(nullptr)},
                              {"scheda", s ? s->code : r.card_id},
                              {"id", r.card_id},
                              {"versione", r.version},
                              {"sale", {{"luogo", r.board.place}, {"volta", r.board.occurrence}}},
                              {"scende", {{"luogo", r.alight.place}, {"volta", r.alight.occurrence}}},
                              {"scheda_b", r.part_b ? Json{{"scheda", kzero::card_by_id(p, r.part_b->card_id) ? kzero::card_by_id(p, r.part_b->card_id)->code
                                                                                                                 : r.part_b->card_id},
                                                           {"id", r.part_b->card_id},
                                                           {"versione", r.part_b->version},
                                                           {"sale", {{"luogo", r.part_b->board.place}, {"volta", r.part_b->board.occurrence}}},
                                                           {"scende", {{"luogo", r.part_b->alight.place}, {"volta", r.part_b->alight.occurrence}}}}
                                                    : Json(nullptr)},
                              {"riga", riga_pronta_legame(p, x.card->code, r)}});
            }
            const char* motivo = x.reason == kzero::LinkProposalReason::NoVersion    ? "nessuna_versione"
                                 : x.reason == kzero::LinkProposalReason::NoOurTrips ? "nessun_viaggio_nostro"
                                                                                     : nullptr;
            schede.push_back({{"scheda_persona", x.card->code},
                              {"persona", x.person},
                              {"versione", x.version ? Json(x.version->number) : Json(nullptr)},
                              {"verso", x.version ? Json(nome_verso(x.version->content.direction)) : Json(nullptr)},
                              {"motivo", motivo ? Json(motivo) : Json(nullptr)},
                              {"ha_legame", x.has_link},
                              {"da_completare", x.to_complete},
                              {"giorni", giorni},
                              {"pronte", pr}});
        }
        j["schede"] = schede;
        j["righe_pronte"] = pronte;
        return {testo_json(j), 0};
    }
    std::string t = "Proposta dei legami dal " + kzero::text_from_day(*par.dal) +
                    " (K-Zero propone, una persona conferma: niente e' scritto; solo codici, uguale per ogni utente).\n";
    if (proposte.empty())
        t += par.tutti ? "Nessuna scheda persona con viaggi della nostra ditta.\n"
                       : "Nessuna scheda persona da legare (con viaggi della nostra ditta e senza legame; con --tutti anche quelle con il legame).\n";
    for (const kzero::LinkProposal& x : proposte) {
        t += "Scheda persona " + x.card->code + " (persona " + x.person + ")";
        if (x.reason == kzero::LinkProposalReason::NoVersion) {
            t += ": nessuna versione in vigore il " + kzero::text_from_day(*par.dal) + ".\n";
            continue;
        }
        if (x.reason == kzero::LinkProposalReason::NoOurTrips) {
            t += ": nessun viaggio della nostra ditta dal " + kzero::text_from_day(*par.dal) + " (versione " + std::to_string(x.version->number) + ").\n";
            continue;
        }
        t += ", versione " + std::to_string(x.version->number) + ", " + nome_verso(x.version->content.direction) +
             (x.to_complete ? " (legame da completare: si cercano le schede B)" : x.has_link ? " (ha gia' un legame)" : std::string()) + ":\n";
        for (const kzero::LinkDayProposal& g : x.days) {
            t += "  " + giorno_testo(g.weekday) + " (dal " + kzero::text_from_day(g.day) + ")" +
                 (g.undecided ? ", chi fa il viaggio e' da decidere" : std::string()) + ": ";
            if (g.chain_rule) {
                // K-038: il completamento della regola (la catena A -> B).
                const bool andata = x.version->content.direction == kzero::Direction::Outbound;
                const kzero::ServiceCard* a = kzero::card_by_id(p, g.chain_rule->card_id);
                t += "la scheda A " + (a ? a->code : g.chain_rule->card_id) + (andata ? " arriva al trasbordo " : " parte dal trasbordo ") + g.transfer_place +
                     " alle " + kzero::text_from_minutes(g.time_a) + (g.verbal ? " (trasbordo autorizzato a voce)" : "");
                if (g.block != kzero::LinkBlock::None) {
                    t += "; " + blocco_testo(g.block) + ".\n";
                    continue;
                }
                t += "; la persona " + std::string(andata ? "va a " : "parte da ") + g.center_place +
                     (g.person_time ? ", orario " + kzero::text_from_minutes(*g.person_time) : std::string(", senza orario della persona")) + ".\n";
                if (g.chain.empty()) {
                    kzero::PersonLinkRule r = *g.chain_rule;
                    r.days = kzero::Weekdays();
                    r.days->add(g.weekday);
                    r.other_company = kzero::LinkOtherCompany{};
                    t += "    Nessuna scheda B: nessuna scheda dello stesso committente e della stessa azienda passa dal trasbordo " +
                         std::string(andata ? "all'ora della scheda A o dopo e poi dal luogo della persona" : "dopo il luogo della persona, all'ora della scheda A o prima") +
                         ". Se la persona prosegue con un'altra ditta (anche una ditta dello stesso pacchetto), si scrive con kzero conferma-legami: " +
                         riga_pronta_legame(p, x.card->code, r) + " (con l'azienda, se si sa: \"/ altra ditta: <azienda>\").\n";
                    continue;
                }
                for (std::size_t i = 0; i < g.chain.size(); ++i) {
                    const kzero::LinkChainCandidate& c = g.chain[i];
                    t += "    " + std::to_string(i + 1) + ". scheda B " + c.card->code + " (versione " + std::to_string(c.version->number) + "): " + c.board.place +
                         " / " + std::to_string(c.board.occurrence) + " -> " + c.alight.place + " / " + std::to_string(c.alight.occurrence) +
                         ", al trasbordo " + kzero::text_from_minutes(c.time_transfer) + " (attesa " + attesa_testo(c.wait) + "), " +
                         (andata ? "al centro " : "dal centro ") + kzero::text_from_minutes(c.time_center) +
                         (c.distance ? " (" + attesa_testo(*c.distance) + " dall'orario della persona)" : std::string()) + ".\n";
                }
                continue;
            }
            if (g.block != kzero::LinkBlock::None) {
                t += blocco_testo(g.block) + ".\n";
                continue;
            }
            const std::string lato_casa = (g.home_is_home ? "casa " : std::string()) + g.home_place;
            t += (x.version->content.direction == kzero::Direction::Return ? "sale a " + g.center_place + ", scende a " + lato_casa
                                                                           : "sale a " + lato_casa + ", scende a " + g.center_place) +
                 (g.person_time ? ", orario della persona " + kzero::text_from_minutes(*g.person_time) : std::string(", senza orario della persona")) +
                 ".\n";
            if (g.candidates.empty()) {
                t += "    Nessun candidato: nessuna scheda dello stesso committente e della stessa azienda passa da quei luoghi in quell'ordine.";
                if (!g.same_home.empty())
                    t += " Forse la stessa casa con due codici (avviso K-CTR-243): se la casa della scheda e' quella della persona, si scrive con il "
                         "codice della scheda (kzero casa-persona).";
                t += "\n";
                for (const kzero::LinkSameHome& h : g.same_home)
                    t += "      La scheda " + h.card->code + " (versione " + std::to_string(h.version->number) + ") passa da " + h.place + " (" +
                         std::to_string(h.occurrence) + "a volta), che non e' la casa ne' il punto di nessuno.\n";
                continue;
            }
            for (std::size_t i = 0; i < g.candidates.size(); ++i) {
                const kzero::LinkCandidate& c = g.candidates[i];
                t += "    " + std::to_string(i + 1) + ". " + c.card->code + " (versione " + std::to_string(c.version->number) + "): " + c.board.place + " / " +
                     std::to_string(c.board.occurrence) + " -> " + c.alight.place + " / " + std::to_string(c.alight.occurrence) + ", " + distanza_testo(c) +
                     (c.transfer ? std::string(", fino al trasbordo: da completare") + (c.verbal ? " (trasbordo autorizzato a voce)" : "") : std::string()) +
                     ".\n";
            }
        }
    }
    if (!pronte.empty()) {
        t += "Righe pronte per kzero conferma-legami (una per regola; i giorni con piu' candidati restano da scegliere a mano, kzero lega-persona; "
             "una riga con \"/ scheda b: ...\" completa il legame che c'e'):\n";
        for (const std::string& r : pronte) t += "  " + r + "\n";
    }
    return {t, 0};
}

namespace {

// K-035: la finestra del centro sull'ora della scheda servizio del legame (kzero::link_window_on), nella forma che l'utente vede. Senza i dati
// particolari una deroga non cambia niente: coperto, scaduto e senza deroga sono lo stesso "fuori dalla regola", senza date (ne' nell'uscita
// ne' nella chiave dei periodi, che cosi' non si spezzano mai all'inizio o alla fine di una deroga).
struct FinestraVista {
    std::string esito;   // uguale, dentro, fuori_orario_centro, fuori_regola, non_controllabile; vuoto: il legame non vale o manca
    std::optional<kzero::Minutes> ora_scheda, ora_persona;
    bool della_ditta = false;
    std::string deroga;   // solo con fuori_regola: nessuna, copre, scaduta (dati particolari) o riservata (senza)
    std::optional<kzero::Day> deroga_dal, deroga_al;   // copre e scaduta, solo con i dati particolari
    std::string perche;   // non_controllabile: da_completare, altra_ditta, parte_b_non_vale (K-038), luogo_diverso, ritorno_orario_fisso,
                          // finestra
    bool andata = true;   // per il testo dell'altra ditta
    kzero::WindowUncheckable finestra = kzero::WindowUncheckable::None;   // perche' finestra: la variante di K-CTR-225
    bool sulla_b = false;   // K-039: l'ora e' della scheda B della catena (kzero::link_time_card)
    bool operator==(const FinestraVista& o) const {
        return esito == o.esito && ora_scheda == o.ora_scheda && ora_persona == o.ora_persona && della_ditta == o.della_ditta &&
               deroga == o.deroga && deroga_dal == o.deroga_dal && deroga_al == o.deroga_al && perche == o.perche && finestra == o.finestra &&
               andata == o.andata && sulla_b == o.sulla_b;
    }
};

FinestraVista finestra_vista(const kzero::LinkWindow& w, bool andata, bool sulla_b, bool particolari) {
    FinestraVista f;
    if (w.outcome == kzero::LinkWindowOutcome::None) return f;
    f.andata = andata;
    f.sulla_b = sulla_b;
    f.ora_scheda = w.card_time;
    f.ora_persona = w.person_time;
    f.della_ditta = w.company_time;
    const auto non_controllabile = [&](const char* perche) {
        f.esito = "non_controllabile";
        f.perche = perche;
    };
    switch (w.outcome) {
        case kzero::LinkWindowOutcome::None: break;
        case kzero::LinkWindowOutcome::ToComplete:
            // K-038: con il completamento scritto, il perche' della catena (dal K-039 con la scheda B che vale gli esiti sono quelli della B).
            switch (w.chain) {
                case kzero::LinkChainReason::OtherCompany: non_controllabile("altra_ditta"); break;
                case kzero::LinkChainReason::PartBNotValid: non_controllabile("parte_b_non_vale"); break;
                case kzero::LinkChainReason::None: non_controllabile("da_completare"); break;
            }
            break;
        case kzero::LinkWindowOutcome::OtherPlace: non_controllabile("luogo_diverso"); break;
        case kzero::LinkWindowOutcome::FixedReturn: non_controllabile("ritorno_orario_fisso"); break;
        case kzero::LinkWindowOutcome::Uncheckable:
            non_controllabile("finestra");
            f.finestra = w.window_uncheckable;
            break;
        case kzero::LinkWindowOutcome::Same: f.esito = "uguale"; break;
        case kzero::LinkWindowOutcome::Inside: f.esito = "dentro"; break;
        case kzero::LinkWindowOutcome::OutsideHard: f.esito = "fuori_orario_centro"; break;
        case kzero::LinkWindowOutcome::Derogated:
        case kzero::LinkWindowOutcome::OutsideRule:
            f.esito = "fuori_regola";
            if (!particolari) {
                f.deroga = "riservata";
                break;
            }
            f.deroga = w.outcome == kzero::LinkWindowOutcome::Derogated ? "copre" : w.derogation ? "scaduta" : "nessuna";
            if (w.derogation) {
                f.deroga_dal = w.derogation->range.from;
                f.deroga_al = w.derogation->range.to;
            }
            break;
    }
    return f;
}

// L'avviso di kzero controlla che dice la stessa cosa (K-CTR-219 variante 2, K-CTR-220 varianti 2 e 3 solo con i dati particolari, K-CTR-225;
// con la scheda B le varianti 3, 4 e 5).
std::optional<std::pair<kzero::Check, int>> avviso_della_finestra(const FinestraVista& f) {
    // K-039: con l'ora della scheda B le varianti con la scheda B (K-CTR-219 variante 3, K-CTR-220 varianti 4 e 5).
    if (f.esito == "fuori_orario_centro") return std::make_pair(kzero::Check::WindowOutsideHard, f.sulla_b ? 3 : 2);
    if (f.esito == "fuori_regola" && f.deroga == "nessuna") return std::make_pair(kzero::Check::WindowCompanyOutsideRule, f.sulla_b ? 4 : 2);
    if (f.esito == "fuori_regola" && f.deroga == "scaduta") return std::make_pair(kzero::Check::WindowCompanyOutsideRule, f.sulla_b ? 5 : 3);
    if (f.perche == "finestra") {
        switch (f.finestra) {
            case kzero::WindowUncheckable::NotInstitute: return std::make_pair(kzero::Check::WindowUncheckable, 0);
            case kzero::WindowUncheckable::ManyInstitutes: return std::make_pair(kzero::Check::WindowUncheckable, 1);
            case kzero::WindowUncheckable::NoTimetable: return std::make_pair(kzero::Check::WindowUncheckable, 2);
            case kzero::WindowUncheckable::TherapyNoTimetable:
            case kzero::WindowUncheckable::None: break;
        }
    }
    return std::nullopt;
}

Json finestra_legame_json(const FinestraVista& f) {
    if (f.esito.empty()) return nullptr;
    Json avviso = nullptr;
    if (const auto a = avviso_della_finestra(f)) avviso = {{"controllo", definizione_controllo(a->first).codice}, {"variante", a->second}};
    return {{"esito", f.esito},
            {"sulla_scheda_b", f.sulla_b},
            {"ora_scheda", ora_json(f.ora_scheda)},
            {"ora_persona", ora_json(f.ora_persona)},
            {"di", f.ora_persona ? Json(f.della_ditta ? "ditta" : "committente") : Json(nullptr)},
            {"deroga", f.deroga.empty() ? Json(nullptr) : Json(f.deroga)},
            {"deroga_dal", f.deroga_dal ? Json(kzero::text_from_day(*f.deroga_dal)) : Json(nullptr)},
            {"deroga_al", f.deroga_al ? Json(kzero::text_from_day(*f.deroga_al)) : Json(nullptr)},
            {"perche", f.perche.empty() ? Json(nullptr) : Json(f.perche)},
            {"avviso", avviso}};
}

// su_b: con l'ora della scheda B, quale B e quale passaggio (" B SCH-... al passaggio L-... (1a volta)"); vuoto senza.
std::string finestra_legame_testo(const FinestraVista& f, const std::string& su_b) {
    std::string t = "finestra sull'ora della scheda" + su_b + (f.ora_scheda ? " " + ora_testo(*f.ora_scheda) : std::string()) + " (orario della persona " +
                    (f.ora_persona ? ora_testo(*f.ora_persona) + (f.della_ditta ? ", della ditta" : ", provvisorio") : std::string("non scritto")) +
                    "): ";
    const auto avviso = [&]() {
        const auto a = avviso_della_finestra(f);
        return a ? " (avviso " + std::string(definizione_controllo(a->first).codice) + ")" : std::string();
    };
    if (f.esito == "uguale") return t + "uguale all'orario della persona, che si controlla gia' (kzero schede-persona --data): niente in piu'";
    if (f.esito == "dentro") return t + "dentro la finestra";
    if (f.esito == "fuori_orario_centro") return t + "fuori dall'orario del centro: nessuna deroga lo ammette e il calcolo non usa quell'ora" + avviso();
    if (f.esito == "fuori_regola") {
        const std::string periodo =
            f.deroga_dal && f.deroga_al ? " dal " + kzero::text_from_day(*f.deroga_dal) + " al " + kzero::text_from_day(*f.deroga_al) : std::string();
        if (f.deroga == "copre") return t + "fuori dalla regola, coperto da una deroga (" + periodo.substr(1) + ")";
        if (f.deroga == "scaduta") return t + "fuori dalla regola, dopo la fine della sua deroga (" + periodo.substr(1) + ")" + avviso();
        if (f.deroga == "nessuna") return t + "fuori dalla regola, senza una deroga" + avviso();
        return t + "fuori dalla regola (se una deroga lo ammette: dati particolari, --includi-dati-particolari)";
    }
    t += "non controllabile: ";
    if (f.perche == "da_completare") return t + "il legame e' da completare (trasbordo): l'ora al centro non e' sulla scheda";
    if (f.perche == "altra_ditta")
        return t + (f.andata ? "la persona prosegue con un'altra ditta" : "la persona arriva da un'altra ditta") + ": l'ora al centro non e' sulle nostre schede";
    if (f.perche == "parte_b_non_vale") return t + "la parte B della catena non vale: l'ora al centro non si sa";
    if (f.perche == "luogo_diverso")
        return t + "la riga della scheda non e' nel luogo che conta della scheda persona (o quel luogo non e' riconosciuto): non e' l'ora al centro";
    if (f.perche == "ritorno_orario_fisso") return t + "ritorno con l'orario fisso: l'ora della riga e' quando arriva il mezzo, non quando la persona esce";
    return t + non_controllabile_testo(f.finestra) + avviso();
}

// K-037: l'esito "ora" di un giorno (kzero::link_time_outcome) e il visto che spegne K-CTR-245. Solo dati comuni: i periodi non si spezzano
// mai sul motivo del visto ne' sulle deroghe (P9 dell'arbitro).
struct OraVista {
    std::string esito;    // diversa, uguale, provvisorio, non_controllabile; vuoto: il legame non vale
    std::string perche;   // non_controllabile: da_completare, altra_ditta, parte_b_non_vale (K-038), luogo_diverso, ritorno_orario_fisso
    std::optional<kzero::Minutes> ora_scheda, orario_ditta;
    std::optional<kzero::Day> visto;   // diversa: il dal del visto che vale quel giorno (l'avviso tace)
    bool andata = true;
    bool sulla_b = false;   // K-039: l'ora e' della scheda B della catena (kzero::link_time_card)
    bool operator==(const OraVista& o) const {
        return esito == o.esito && perche == o.perche && ora_scheda == o.ora_scheda && orario_ditta == o.orario_ditta && visto == o.visto &&
               andata == o.andata && sulla_b == o.sulla_b;
    }
};

OraVista ora_vista(const kzero::LinkDay& ld, const kzero::LinkWindow& w, const std::vector<kzero::TimeSeenState>& visti, kzero::Day d) {
    OraVista o;
    const kzero::LinkTimeOutcome e = kzero::link_time_outcome(w);
    if (e == kzero::LinkTimeOutcome::None) return o;
    o.andata = ld.version->content.direction == kzero::Direction::Outbound;
    const std::optional<kzero::LinkTimeCard> x = kzero::link_time_card(ld);
    o.sulla_b = x && x->part_b;
    o.ora_scheda = w.card_time;
    if (w.company_time) o.orario_ditta = w.person_time;
    switch (e) {
        case kzero::LinkTimeOutcome::ToComplete:
        case kzero::LinkTimeOutcome::OtherCompany:
        case kzero::LinkTimeOutcome::PartBNotValid:
        case kzero::LinkTimeOutcome::OtherPlace:
        case kzero::LinkTimeOutcome::FixedReturn:
            o.esito = "non_controllabile";
            o.perche = codice_esito_ora(e);
            break;
        case kzero::LinkTimeOutcome::Provisional: o.esito = "provvisorio"; break;
        case kzero::LinkTimeOutcome::Same: o.esito = "uguale"; break;
        case kzero::LinkTimeOutcome::Different:
            o.esito = "diversa";
            if (kzero::time_seen_silences(visti, ld, w, d)) o.visto = kzero::time_seen_on(visti, d)->seen->from;
            break;
        case kzero::LinkTimeOutcome::None: break;
    }
    return o;
}

Json ora_legame_json(const OraVista& o) {
    if (o.esito.empty()) return nullptr;
    const bool avviso = o.esito == "diversa" && !o.visto;
    return {{"esito", o.esito},
            {"sulla_scheda_b", o.sulla_b},
            {"perche", o.perche.empty() ? Json(nullptr) : Json(o.perche)},
            {"ora_scheda", ora_json(o.ora_scheda)},
            {"orario_ditta", ora_json(o.orario_ditta)},
            {"visto_dal", o.visto ? Json(kzero::text_from_day(*o.visto)) : Json(nullptr)},
            {"avviso", avviso ? Json{{"controllo", definizione_controllo(kzero::Check::LinkTimeDifferent).codice},
                                     {"variante", (o.andata ? 0 : 1) + (o.sulla_b ? 2 : 0)}}
                              : Json(nullptr)}};
}

// su_b come in finestra_legame_testo.
std::string ora_legame_testo(const OraVista& o, const std::string& su_b) {
    std::string t = "ora della scheda" + su_b + " e orario della ditta: ";
    if (o.esito == "provvisorio") return t + "l'orario della persona e' provvisorio, si confronta solo quello della ditta (kzero orario-persona)";
    if (o.esito == "uguale") return t + "uguali (" + ora_testo(*o.ora_scheda) + ")";
    if (o.esito == "non_controllabile") {
        if (o.perche == "da_completare") return t + "non si confrontano (legame da completare)";
        if (o.perche == "altra_ditta")
            return t + "non si confrontano (" + (o.andata ? "la persona prosegue con un'altra ditta" : "la persona arriva da un'altra ditta") + ")";
        if (o.perche == "parte_b_non_vale") return t + "non si confrontano (la parte B della catena non vale)";
        if (o.perche == "luogo_diverso") return t + "non si confrontano (la riga non e' nel luogo che conta)";
        return t + "non si confrontano (ritorno con l'orario fisso)";
    }
    t += "diversi, la scheda dice " + ora_testo(*o.ora_scheda) + ", la ditta " + ora_testo(*o.orario_ditta);
    if (o.visto) return t + ", con il visto sull'ora del " + kzero::text_from_day(*o.visto) + " (l'avviso K-CTR-245 tace)";
    return t + " (avviso " + definizione_controllo(kzero::Check::LinkTimeDifferent).codice + ")";
}

// Lo stato del legame in un giorno, per i periodi di kzero legami-persona: i giorni di fila (dello stesso giorno della settimana) con la stessa
// chiave (dal K-035 anche la finestra nella forma vista, dal K-037 l'esito "ora") stanno in un periodo.
struct StatoLegame {
    std::string stato;           // vale, da_completare, catena, altra_ditta (K-038), non_vale, nessun_legame
    const kzero::PersonLinkEntry* voce = nullptr;
    const kzero::PersonLinkRule* regola = nullptr;
    const kzero::ServiceCard* scheda = nullptr;
    const kzero::CardVersion* versione = nullptr;
    std::size_t sale = 0, scende = 0;
    bool a_voce = false, da_decidere = false, non_verificabile = false;
    kzero::LinkFault guasto = kzero::LinkFault::None;
    std::string perche;
    FinestraVista finestra;   // K-035: solo nei giorni in cui il legame vale
    OraVista ora;             // K-037: solo nei giorni in cui il legame vale
    // K-038, stati catena e altra_ditta: il verso, l'ora di A al trasbordo; con la scheda B, se vale quel giorno (con la versione, le righe, le
    // ore al trasbordo e al centro e l'attesa) o perche' no.
    bool andata = true;
    kzero::Minutes ora_a = 0;
    bool b_vale = false;
    const kzero::CardVersion* versione_b = nullptr;
    std::size_t b_sale = 0, b_scende = 0;
    kzero::LinkFault guasto_b = kzero::LinkFault::None;
    std::string perche_b;
    kzero::Minutes ora_b_trasbordo = 0, ora_b_centro = 0;
    int attesa = 0;
    // K-041: i due massimi dell'attesa al trasbordo della scheda utente (uguali tutti i giorni: non entrano nel confronto) e quale l'attesa
    // supera (dipende solo dall'attesa, gia' nel confronto). Solo nei giorni in cui la parte B vale.
    kzero::TransferWaitLimits limiti;
    kzero::TransferWaitOver oltre = kzero::TransferWaitOver::None;
    // K-039: la scheda e il passaggio dell'ora quando sono della scheda B (kzero::link_time_card; non entra nel confronto: lo dicono gia' la
    // regola, la versione e le righe di B).
    std::optional<kzero::LinkTimeCard> ora_su_b;
    bool operator==(const StatoLegame& o) const {
        return stato == o.stato && voce == o.voce && regola == o.regola && scheda == o.scheda && versione == o.versione && sale == o.sale &&
               scende == o.scende && a_voce == o.a_voce && da_decidere == o.da_decidere && non_verificabile == o.non_verificabile &&
               guasto == o.guasto && perche == o.perche && finestra == o.finestra && ora == o.ora && andata == o.andata && ora_a == o.ora_a &&
               b_vale == o.b_vale && versione_b == o.versione_b && b_sale == o.b_sale && b_scende == o.b_scende && guasto_b == o.guasto_b &&
               perche_b == o.perche_b && ora_b_trasbordo == o.ora_b_trasbordo && ora_b_centro == o.ora_b_centro && attesa == o.attesa;
    }
};
struct PeriodoLegame {
    kzero::Weekday giorno = kzero::Weekday::Monday;
    std::vector<kzero::Day> giorni;
    StatoLegame s;
};

StatoLegame stato_del_giorno(const kzero::Package& p, const kzero::Index& idx, const kzero::PersonCard& c, const kzero::LinkDay& ld, kzero::Day d,
                             bool particolari, const std::vector<kzero::TimeSeenState>& visti) {
    StatoLegame s;
    s.voce = ld.entry;
    s.regola = ld.rule;
    s.da_decidere = ld.undecided;
    s.non_verificabile = ld.blocked;
    if (!ld.rule) {
        s.stato = "nessun_legame";
        return s;
    }
    s.scheda = ld.card;
    if (ld.valid) {
        s.stato = !ld.transfer                             ? "vale"
                  : ld.chain == kzero::LinkChain::PartB        ? "catena"
                  : ld.chain == kzero::LinkChain::OtherCompany ? "altra_ditta"
                                                               : "da_completare";
        s.versione = ld.card_version;
        s.sale = ld.board_row;
        s.scende = ld.alight_row;
        s.a_voce = ld.verbal;
        s.andata = ld.version->content.direction == kzero::Direction::Outbound;
        const kzero::LinkWindow w = kzero::link_window_on(p, idx, c, ld, d);
        const std::optional<kzero::LinkTimeCard> ora = kzero::link_time_card(ld);
        if (ora && ora->part_b) s.ora_su_b = ora;
        s.finestra = finestra_vista(w, s.andata, s.ora_su_b.has_value(), particolari);
        s.ora = ora_vista(ld, w, visti, d);
        if (ld.chain != kzero::LinkChain::None) s.ora_a = ld.time_a;
        if (ld.chain == kzero::LinkChain::PartB) {
            s.b_vale = ld.valid_b;
            if (ld.valid_b) {
                // Come per la A: la versione e le righe solo nei giorni in cui la parte B vale.
                s.versione_b = ld.b.card_version;
                s.b_sale = ld.b.board_row;
                s.b_scende = ld.b.alight_row;
                s.ora_b_trasbordo = ld.time_b_transfer;
                s.ora_b_centro = ld.time_b_center;
                s.attesa = ld.wait;
                s.limiti = kzero::transfer_wait_limits(idx, c);   // K-041
                s.oltre = kzero::transfer_wait_over(s.limiti, s.attesa);
            } else {
                s.guasto_b = ld.b.fault;
                s.perche_b = perche_b_non_vale(ld);
            }
        }
        return s;
    }
    s.stato = "non_vale";
    s.guasto = ld.fault;
    s.perche = perche_non_vale(ld);
    return s;
}

std::vector<PeriodoLegame> periodi_dei_legami(const kzero::Package& p, const kzero::Index& idx, const kzero::PointsCalendar& cal, const kzero::PersonCard& c,
                                              kzero::DateRange periodo, bool particolari) {
    std::vector<PeriodoLegame> out;
    std::map<int, std::size_t> ultimo;   // giorno della settimana -> l'ultimo periodo
    const std::vector<kzero::TimeSeenState> visti = kzero::time_seen_states(p, idx, cal, c);   // K-037
    for (kzero::Day d = periodo.from; d <= periodo.to; ++d) {
        const kzero::LinkDay ld = kzero::person_link_day(p, idx, cal, c, d);
        if (!ld.ours) continue;
        const StatoLegame s = stato_del_giorno(p, idx, c, ld, d, particolari, visti);
        const kzero::Weekday w = kzero::weekday_of(d);
        const auto it = ultimo.find(static_cast<int>(w));
        if (it != ultimo.end() && out[it->second].s == s && out[it->second].giorni.back() + 7 == d) {
            out[it->second].giorni.push_back(d);
            continue;
        }
        ultimo[static_cast<int>(w)] = out.size();
        out.push_back(PeriodoLegame{w, {d}, s});
    }
    std::stable_sort(out.begin(), out.end(), [](const PeriodoLegame& a, const PeriodoLegame& b) {
        return std::make_pair(static_cast<int>(a.giorno), a.giorni.front()) < std::make_pair(static_cast<int>(b.giorno), b.giorni.front());
    });
    return out;
}

// K-037: i visti sull'ora della scheda persona, tutti (anche quelli finiti), con il loro stato. Il motivo solo con i dati particolari; senza,
// "riservato" sempre nella stessa forma, anche quando nel file manca (P8 dell'arbitro).
Json visti_ora_json(const kzero::Package& p, const kzero::Index& idx, const kzero::PointsCalendar& cal, const kzero::PersonCard& c, bool particolari) {
    Json a = Json::array();
    for (const kzero::TimeSeenState& x : kzero::time_seen_states(p, idx, cal, c)) {
        const kzero::PersonTimeSeen& w = *x.seen;
        const kzero::ServiceCard* s = kzero::card_by_id(p, w.card_id);
        Json y = {{"giorno", giorno_testo(w.day)},
                  {"dal", kzero::text_from_day(w.from)},
                  {"scheda_servizio", s ? s->code : w.card_id},
                  {"id", w.card_id},
                  {"luogo", w.place},
                  {"volta", w.occurrence},
                  {"ora_scheda", ora_testo(w.card_time)},
                  {"orario_ditta", ora_testo(w.company_time)},
                  {"data", kzero::text_from_day(w.mark.date)},
                  {"riferimento", w.mark.reference},
                  {"utente", w.user},
                  {"motivo", particolari && w.reason ? Json(*w.reason) : Json(nullptr)},
                  {"motivo_riservato", !particolari}};
        y["stato"] = stato_visto_json(stato_visto(x));
        a.push_back(y);
    }
    return a;
}
std::string visti_ora_testo(const kzero::Package& p, const kzero::Index& idx, const kzero::PointsCalendar& cal, const kzero::PersonCard& c,
                            bool particolari) {
    const std::vector<kzero::TimeSeenState> visti = kzero::time_seen_states(p, idx, cal, c);
    if (visti.empty()) return std::string();
    std::string t = "  Visti sull'ora (spengono soltanto K-CTR-245; finiscono al primo cambio):\n";
    for (const kzero::TimeSeenState& x : visti) {
        const kzero::PersonTimeSeen& w = *x.seen;
        const kzero::ServiceCard* s = kzero::card_by_id(p, w.card_id);
        t += "    " + giorno_testo(w.day) + " dal " + kzero::text_from_day(w.from) + ": scheda servizio " + (s ? s->code : w.card_id) + ", passaggio " +
             w.place + " (" + std::to_string(w.occurrence) + "a volta), la scheda " + ora_testo(w.card_time) + ", la ditta " + ora_testo(w.company_time) +
             " (scritto il " + kzero::text_from_day(w.mark.date) + ", riferimento \"" + w.mark.reference + "\", utente " + w.user + "); motivo " +
             (!particolari ? std::string("riservato (--includi-dati-particolari)") : w.reason ? "\"" + *w.reason + "\"" : std::string("non scritto")) +
             "; " + stato_visto_testo(stato_visto(x)) + ".\n";
    }
    return t;
}

// K-041: il massimo del committente (il regolamento del contratto della scheda utente, con la fonte) e quello della ditta (l'azienda dello stesso
// contratto) nell'uscita di kzero legami-persona: minuti null = nessuno; senza contratto o regolamento, regolamento e fonte null.
Json limite_committente_json(const kzero::TransferWaitLimits& l) {
    Json fonte = nullptr;
    if (l.client) {
        const kzero::RuleSource& f = l.client->source;
        fonte = {{"documento", f.document.empty() ? l.regulation->document : f.document},
                 {"punto", f.point.empty() ? Json(nullptr) : Json(f.point)},
                 {"riferimenti", f.references.empty() ? Json(nullptr) : Json(f.references)}};
    }
    return {{"minuti", l.client ? Json(l.client->value) : Json(nullptr)},
            {"regolamento", l.regulation ? Json(l.regulation->code) : Json(nullptr)},
            {"fonte", fonte}};
}
Json limite_ditta_json(const kzero::TransferWaitLimits& l) {
    return {{"minuti", l.company ? Json(*l.company) : Json(nullptr)}, {"azienda", l.contract ? Json(l.contract->company.code) : Json(nullptr)}};
}

// K-038: la catena di un periodo (stati catena e altra_ditta). Solo codici e ore: tutto comune.
template <typename CodiceScheda>
Json catena_legame_json(const StatoLegame& s, const CodiceScheda& codice_scheda) {
    if (s.stato != "catena" && s.stato != "altra_ditta") return nullptr;
    Json j = {{"ora_a", kzero::text_from_minutes(s.ora_a)}, {"scheda_b", nullptr},          {"altra_ditta", nullptr},
              {"attesa", nullptr},                            {"limite_committente", nullptr}, {"limite_ditta", nullptr},
              {"avviso", nullptr}};
    if (s.regola->other_company)
        j["altra_ditta"] = {{"azienda", s.regola->other_company->company ? Json(*s.regola->other_company->company) : Json(nullptr)},
                            {"verso", s.andata ? "consegnata" : "ricevuta"}};
    if (s.regola->part_b) {
        const kzero::LinkPartB& b = *s.regola->part_b;
        const kzero::Card* k = s.versione_b ? &s.versione_b->card : nullptr;
        Json motivo = nullptr;
        if (s.guasto_b != kzero::LinkFault::None)
            motivo = {{"controllo", definizione_controllo(kzero::link_fault_check(s.guasto_b)).codice},
                      {"variante", kzero::link_fault_b_variant(s.guasto_b)},
                      {"testo", s.perche_b}};
        j["scheda_b"] = {{"scheda_servizio", codice_scheda(b.card_id)},
                         {"versione", s.versione_b ? Json(s.versione_b->number) : Json(nullptr)},
                         {"sale", passaggio_uscita(b.board, k, k ? std::optional<std::size_t>(s.b_sale) : std::nullopt)},
                         {"scende", passaggio_uscita(b.alight, k, k ? std::optional<std::size_t>(s.b_scende) : std::nullopt)},
                         {"vale", s.b_vale},
                         {"motivo", motivo},
                         {"ora_trasbordo", s.b_vale ? Json(kzero::text_from_minutes(s.ora_b_trasbordo)) : Json(nullptr)},
                         {"ora_centro", s.b_vale ? Json(kzero::text_from_minutes(s.ora_b_centro)) : Json(nullptr)}};
        if (s.b_vale) {
            j["attesa"] = s.attesa;
            // K-041: i due massimi accanto all'attesa (minuti null = nessuno), anche con l'attesa negativa; null con l'altra ditta e con la
            // parte B che non vale (come l'attesa).
            j["limite_committente"] = limite_committente_json(s.limiti);
            j["limite_ditta"] = limite_ditta_json(s.limiti);
            if (s.attesa < 0)
                j["avviso"] = {{"controllo", definizione_controllo(kzero::Check::LinkChainBBeforeA).codice}, {"variante", s.andata ? 0 : 1}};
            else if (s.oltre != kzero::TransferWaitOver::None)
                j["avviso"] = {{"controllo", definizione_controllo(kzero::Check::LinkChainWaitOver).codice},
                               {"variante", (s.andata ? 0 : 1) + (s.oltre == kzero::TransferWaitOver::Client ? 0 : 2)}};
        }
    }
    return j;
}

std::string minuti_testo(int n) { return std::to_string(n) + (n == 1 ? " minuto" : " minuti"); }

// Il testo dei due massimi, dopo l'attesa: "massimo del committente: nessuno (regolamento R-TN); massimo della ditta ALFA: 10 minuti"; con il
// massimo del committente il regolamento e la fonte tra parentesi.
std::string limiti_testo(const kzero::TransferWaitLimits& l) {
    std::string t = "massimo del committente: " + (l.client ? minuti_testo(l.client->value) : std::string("nessuno"));
    if (l.regulation) t += " (regolamento " + l.regulation->code + (l.client ? ", " + l.client_source() : std::string()) + ")";
    t += "; massimo della ditta";
    if (l.contract) t += " " + l.contract->company.code;
    return t + ": " + (l.company ? minuti_testo(*l.company) : std::string("nessuno"));
}

template <typename CodiceScheda>
std::string catena_legame_testo(const StatoLegame& s, const CodiceScheda& codice_scheda) {
    const std::string ora_a = kzero::text_from_minutes(s.ora_a);
    if (s.regola->other_company) {
        const std::string az = s.regola->other_company->company ? " (" + *s.regola->other_company->company + ")" : std::string();
        return s.andata ? "al trasbordo, alle " + ora_a + ", la persona e' consegnata a un'altra ditta" + az
                        : "al trasbordo la persona e' ricevuta da un'altra ditta" + az + " e sale sulla scheda A alle " + ora_a;
    }
    const kzero::LinkPartB& b = *s.regola->part_b;
    std::string t = "scheda B " + codice_scheda(b.card_id);
    if (!s.b_vale) {
        const DefinizioneControllo& d = definizione_controllo(kzero::link_fault_check(s.guasto_b));
        return t + " (sale a " + b.board.place + ", scende a " + b.alight.place + "): la parte B non vale: " + s.perche_b + " (" + d.codice + ")";
    }
    const kzero::Card& k = s.versione_b->card;
    t += " versione " + std::to_string(s.versione_b->number) + ", sale " + kzero::text_from_minutes(k.stops[s.b_sale].time) + " " + b.board.place +
         " (" + std::to_string(b.board.occurrence) + "a volta), scende " + kzero::text_from_minutes(k.stops[s.b_scende].time) + " " + b.alight.place +
         " (" + std::to_string(b.alight.occurrence) + "a volta); ";
    const std::string ora_b = kzero::text_from_minutes(s.ora_b_trasbordo);
    t += s.andata ? "al trasbordo la scheda A arriva alle " + ora_a + " e la scheda B parte alle " + ora_b + ", al centro la scheda B arriva alle " +
                        kzero::text_from_minutes(s.ora_b_centro)
                  : "dal centro la scheda B parte alle " + kzero::text_from_minutes(s.ora_b_centro) + ", al trasbordo la scheda B arriva alle " + ora_b +
                        " e la scheda A parte alle " + ora_a;
    // K-041: oltre il massimo l'avviso K-CTR-248 (di chi e' il massimo superato) subito dopo l'attesa; poi i due massimi, anche con l'attesa
    // negativa (K-CTR-246).
    const std::string limiti = "; " + limiti_testo(s.limiti);
    if (s.attesa >= 0) {
        t += ": attesa al trasbordo " + minuti_testo(s.attesa);
        if (s.oltre != kzero::TransferWaitOver::None)
            t += std::string(s.oltre == kzero::TransferWaitOver::Client ? ", oltre il massimo del committente" : ", oltre il massimo della ditta") +
                 " (avviso " + definizione_controllo(kzero::Check::LinkChainWaitOver).codice + ")";
        return t + limiti;
    }
    // Attesa negativa (K-CTR-246): all'andata la B passa dal trasbordo prima della A; al ritorno vi arriva dopo la partenza della A.
    return t + (s.andata ? ": la scheda B passa dal trasbordo " + minuti_testo(-s.attesa) + " prima della scheda A"
                         : ": la scheda B arriva al trasbordo " + minuti_testo(-s.attesa) + " dopo la partenza della scheda A") +
           " (avviso " + definizione_controllo(kzero::Check::LinkChainBBeforeA).codice + ")" + limiti;
}

std::string segno_legame_testo(const kzero::LinkMark& m) {
    std::string t = m.date ? "il " + kzero::text_from_day(*m.date) : std::string("senza data");
    t += m.reference.empty() ? ", senza riferimento" : ", riferimento \"" + m.reference + "\"";
    if (!m.user.empty()) t += ", utente " + m.user;
    return t;
}

}  // namespace

Risultato esegui_legami_persona(const DefinizioneComando& comando, const Parametri& par) {
    return legami_persona_su(comando, par, lettura_dei_legami(comando, par, "legami delle schede persona"));
}

Risultato legami_persona_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const kzero::Index idx(p);
    scheda_persona_cercata(p, par);
    if ((par.dal && !par.al) || (!par.dal && par.al)) throw ErroreKZero(Errore::ParametroObbligatorio, "--dal e --al vanno insieme.");
    if (par.dal && par.al && *par.al < *par.dal) throw ErroreKZero(Errore::ValoreScrittoMale, "--al e' prima di --dal.");
    const kzero::DateRange periodo = par.dal ? kzero::DateRange{*par.dal, *par.al} : p.manifest.period;
    const kzero::PointsCalendar cal(p, idx);
    // K-035: le deroghe solo con i dati particolari (permessi e parametro insieme); senza, la stessa uscita con o senza deroga.
    const bool particolari = lc.visibilita.particolari;
    std::vector<const kzero::PersonCard*> schede;
    for (const kzero::PersonCard& c : p.person_cards) {
        if (!par.scheda.empty() && c.code != par.scheda) continue;
        if (!par.persona.empty() && kzero::person_now(p, c.person) != kzero::person_now(p, par.persona)) continue;
        schede.push_back(&c);
    }
    std::stable_sort(schede.begin(), schede.end(), [](const kzero::PersonCard* a, const kzero::PersonCard* b) { return a->code < b->code; });
    const auto codice_scheda = [&](const std::string& id) {
        const kzero::ServiceCard* s = kzero::card_by_id(p, id);
        return s ? s->code : id;
    };
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["dal"] = kzero::text_from_day(periodo.from);
        j["al"] = kzero::text_from_day(periodo.to);
        Json sj = Json::array();
        for (const kzero::PersonCard* c : schede) {
            const kzero::PersonLinks* l = kzero::person_links_of(p, c->code);
            Json storia = l ? Json::parse(legami_json(l->history).dump()) : Json::array();
            Json per = Json::array();
            for (const PeriodoLegame& x : periodi_dei_legami(p, idx, cal, *c, periodo, particolari)) {
                Json giorni = Json::array();
                for (kzero::Day d : x.giorni) giorni.push_back(kzero::text_from_day(d));
                const StatoLegame& s = x.s;
                const kzero::Card* k = s.versione ? &s.versione->card : nullptr;
                Json motivo = nullptr;
                if (s.guasto != kzero::LinkFault::None) {
                    const DefinizioneControllo& d = definizione_controllo(kzero::link_fault_check(s.guasto));
                    motivo = {{"controllo", d.codice}, {"variante", kzero::link_fault_variant(s.guasto)}, {"testo", s.perche}};
                }
                per.push_back({{"giorno", giorno_testo(x.giorno)},
                               {"dal", kzero::text_from_day(x.giorni.front())},
                               {"al", kzero::text_from_day(x.giorni.back())},
                               {"giorni", giorni},
                               {"stato", s.stato},
                               {"voce_dal", s.voce ? Json(kzero::text_from_day(s.voce->from)) : Json(nullptr)},
                               {"scheda_servizio", s.regola ? Json(codice_scheda(s.regola->card_id)) : Json(nullptr)},
                               {"versione", s.versione ? Json(s.versione->number) : Json(nullptr)},
                               {"sale", s.regola ? passaggio_uscita(s.regola->board, k, k ? std::optional<std::size_t>(s.sale) : std::nullopt) : Json(nullptr)},
                               {"scende", s.regola ? passaggio_uscita(s.regola->alight, k, k ? std::optional<std::size_t>(s.scende) : std::nullopt) : Json(nullptr)},
                               {"a_voce", s.a_voce},
                               {"motivo", motivo},
                               {"chi_da_decidere", s.da_decidere},
                               {"luogo_non_verificabile", s.non_verificabile},
                               {"finestra", finestra_legame_json(s.finestra)},
                               {"ora", ora_legame_json(s.ora)},
                               {"catena", catena_legame_json(s, codice_scheda)}});
            }
            sj.push_back({{"scheda_persona", c->code},
                          {"persona", kzero::person_now(p, c->person)},
                          {"storia", storia},
                          {"visti_ora", visti_ora_json(p, idx, cal, *c, particolari)},
                          {"periodi", per}});
        }
        j["schede"] = sj;
        return {testo_json(j), 0};
    }
    std::string t = "Legami delle schede persona dal " + kzero::text_from_day(periodo.from) + " al " + kzero::text_from_day(periodo.to) +
                    " (solo codici; legge soltanto).\n";
    if (schede.empty()) t += "Nessuna scheda persona.\n";
    for (const kzero::PersonCard* c : schede) {
        t += "Scheda persona " + c->code + " (persona " + kzero::person_now(p, c->person) + "):\n";
        const kzero::PersonLinks* l = kzero::person_links_of(p, c->code);
        if (!l || l->history.empty()) {
            t += "  Nessuna voce del legame.\n";
        } else {
            t += "  Storia (anche le voci sostituite e tolte, che non contano):\n";
            for (const kzero::PersonLinkEntry& e : l->history) {
                t += "    dal " + kzero::text_from_day(e.from) + (e.to ? " al " + kzero::text_from_day(*e.to) : std::string()) + " (" +
                     (e.origin == kzero::LinkOrigin::Proposal ? "proposta confermata" : "a mano") + ", scritta il " + kzero::text_from_day(e.mark.date) +
                     ", riferimento \"" + e.mark.reference + "\", utente " + e.user + "): ";
                if (e.rules.empty()) t += "nessun legame";
                for (std::size_t i = 0; i < e.rules.size(); ++i) {
                    const kzero::PersonLinkRule& r = e.rules[i];
                    const std::vector<std::string> g = giorni_nomi(r.days);
                    t += std::string(i ? "; " : "") + (g.empty() ? std::string("tutti i giorni") : elenco_testo(g)) + ": " + codice_scheda(r.card_id) +
                         " versione " + std::to_string(r.version) + ", sale a " + r.board.place + " (" + std::to_string(r.board.occurrence) +
                         "a volta), scende a " + r.alight.place + " (" + std::to_string(r.alight.occurrence) + "a volta)";
                    if (r.part_b)
                        t += ", con la scheda B " + codice_scheda(r.part_b->card_id) + " versione " + std::to_string(r.part_b->version) + " (sale a " +
                             r.part_b->board.place + " (" + std::to_string(r.part_b->board.occurrence) + "a volta), scende a " + r.part_b->alight.place +
                             " (" + std::to_string(r.part_b->alight.occurrence) + "a volta))";
                    if (r.other_company)
                        t += ", con un'altra ditta" + (r.other_company->company ? " (" + *r.other_company->company + ")" : std::string(" (azienda non scritta)"));
                }
                t += ".";
                if (e.replaced) t += " Sostituita (" + segno_legame_testo(*e.replaced) + ").";
                if (e.removed) t += " Tolta (" + segno_legame_testo(*e.removed) + ").";
                for (const kzero::LinkShortening& x : e.shortened)
                    t += " Accorciata (prima " + (x.previous_to ? "fino al " + kzero::text_from_day(*x.previous_to) : std::string("senza fine")) + "; " +
                         segno_legame_testo(x.mark) + ").";
                t += "\n";
            }
        }
        t += visti_ora_testo(p, idx, cal, *c, particolari);
        const std::vector<PeriodoLegame> per = periodi_dei_legami(p, idx, cal, *c, periodo, particolari);
        if (per.empty()) {
            t += "  Nessun viaggio della nostra ditta nel periodo.\n";
            continue;
        }
        t += "  Giorni in cui la persona viaggia con la nostra ditta (o da decidere):\n";
        for (const PeriodoLegame& x : per) {
            const StatoLegame& s = x.s;
            t += "    " + giorno_testo(x.giorno) +
                 (x.giorni.size() == 1 ? " " + kzero::text_from_day(x.giorni.front())
                                       : " dal " + kzero::text_from_day(x.giorni.front()) + " al " + kzero::text_from_day(x.giorni.back()) + " (" +
                                             std::to_string(x.giorni.size()) + " giorni)") +
                 ": ";
            if (s.stato == "nessun_legame") {
                t += "nessun legame";
                if (!s.da_decidere && !s.non_verificabile) t += " (avviso K-CTR-240)";
            } else if (s.stato == "non_vale") {
                const DefinizioneControllo& d = definizione_controllo(kzero::link_fault_check(s.guasto));
                t += "il legame non vale: " + s.perche + " (" + d.codice + ")";
            } else {
                const kzero::Card& k = s.versione->card;
                const bool catena = s.stato == "catena" || s.stato == "altra_ditta";
                t += std::string(s.stato == "vale"           ? "vale"
                                 : s.stato == "catena"        ? "catena con la scheda B"
                                 : s.stato == "altra_ditta"   ? "catena con un'altra ditta"
                                                              : "da completare (trasbordo, avviso K-CTR-241)") +
                     ", " + (catena ? std::string("scheda A ") : std::string()) + codice_scheda(s.regola->card_id) + " versione " +
                     std::to_string(s.versione->number) + ", sale " + kzero::text_from_minutes(k.stops[s.sale].time) + " " + s.regola->board.place +
                     " (" + std::to_string(s.regola->board.occurrence) + "a volta), scende " + kzero::text_from_minutes(k.stops[s.scende].time) + " " +
                     s.regola->alight.place + " (" + std::to_string(s.regola->alight.occurrence) + "a volta)" +
                     (s.a_voce ? std::string(", trasbordo autorizzato a voce") + (catena ? " (avviso K-CTR-247)" : "") : std::string());
                if (catena) t += "; " + catena_legame_testo(s, codice_scheda);
            }
            if (s.da_decidere) t += "; chi fa il viaggio e' da decidere";
            if (s.non_verificabile) t += "; il luogo della persona non si puo' verificare (vedi i suoi avvisi)";
            t += ".\n";
            // K-039: con l'ora della scheda B, quale B e quale passaggio (dove la persona scende da B all'andata, dove sale su B al ritorno).
            const std::string su_b = s.ora_su_b ? " B " + codice_scheda(s.ora_su_b->card_id) + " al passaggio " + s.ora_su_b->passage.place + " (" +
                                                      std::to_string(s.ora_su_b->passage.occurrence) + "a volta)"
                                                : std::string();
            if (!s.finestra.esito.empty()) t += "      " + finestra_legame_testo(s.finestra, su_b) + ".\n";
            if (!s.ora.esito.empty()) t += "      " + ora_legame_testo(s.ora, su_b) + ".\n";
        }
    }
    return {t, 0};
}

}  // namespace kzero::api
