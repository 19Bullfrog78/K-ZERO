// K-Zero API - le schede persona (K-031): kzero leggi-schede-persona (il file del committente con un profilo; uscita
// "lettura_schede_persona"), i comandi a mano che scrivono schede_persona.json (nuova-scheda-persona, cambia-scheda-persona,
// togli-scheda-persona, stessa-persona, cambia-persona, orario-persona, chi-fa-viaggio, sospendi-schede-persona, consegna-persona;
// uscita "scheda_persona") e kzero schede-persona (l'elenco, legge soltanto; uscita "elenco_schede_persona").
//
// Le regole stanno nel nucleo (schede_persona.hpp). Come i comandi delle schede dei giri e della ditta: solo un pacchetto chiuso di
// livello completo, i permessi dei dati personali e particolari (le schede dicono la disabilita' di una persona: nomi e case sono legati,
// D3), i valori sull'ingresso standard dopo la password (mai come argomenti), --riferimento e --data obbligatori, anteprima senza
// --scrivi. Del file del committente si tiene solo l'impronta. Nelle uscite i nomi e le case si vedono solo con i dati personali e
// particolari insieme; le consegne (dato particolare) solo con i particolari.
#include <algorithm>
#include <filesystem>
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
#include "campi_ingresso.hpp"
#include "chiusura.hpp"
#include "controlli_catalogo.hpp"
#include "elenco_scrittura.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "excel.hpp"
#include "riservatezza.hpp"
#include "schede.hpp"
#include "schede_persona.hpp"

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
    return s;
}

JsonDati segno_json(const kzero::ManualMark& m, const kzero::Code& utente) {
    return {{"data", kzero::text_from_day(m.date)}, {"riferimento", m.reference}, {"utente", utente}};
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
    JsonDati d = {{"schema", "schede_persona"}, {"schema_versione", 2}, {"persone_ultimo_numero", st.persone_ultimo},
                  {"schede_ultimo_numero", st.schede_ultimo}};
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
            y["documento"] = e.document;
            y["autorizzata_da"] = e.authorized_by;
            y["dal"] = kzero::text_from_day(e.range.from);
            y["al"] = kzero::text_from_day(e.range.to);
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
    return d;
}

Lettura pacchetto_nuovo(const Lettura& vecchia, const Stato& st) { return elenco::con_documento(vecchia, kFile, documento_persone(st)); }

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
    t += problemi_testo(problemi);
    if (!nomi) t += "I nomi delle persone non sono mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme.\n";
    t += cassaforte_testo(r, voci, avvisi);
    return {t, 0};
}

// --- I comandi a mano: il calcolo -------------------------------------------------------------------------------------------

enum class Azione {
    Nuova, Cambia, Togli, Stessa, Diverse, CambiaPersona, Orario, OrarioTolto, ChiFa, ChiFaTolto, Sospendi, SospensioneTolta, Consegna, ConsegnaTolta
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
    }
    return "?";
}

struct GiornoScelto {
    kzero::Weekday giorno = kzero::Weekday::Monday;
    std::optional<kzero::Minutes> committente;
    std::optional<kzero::PersonTimeState> stato;
    std::optional<kzero::Minutes> orario;
    std::optional<kzero::PersonWho> chi;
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
    std::vector<GiornoScelto> giorni;
    std::optional<kzero::PersonSuspension> sospensione;
    std::optional<kzero::DeliveryException> consegna;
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

std::string spiegazione_modifica(const kzero::PersonEdit& e) {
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
        case kzero::PersonEditFault::EscortByAlone: return "\"accompagnatore di\" vuole l'accompagnatore (\"accompagnatore: si\")";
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

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe, const std::string& cartella) {
    pacchetto_pronto(vecchia, cartella, par.utente);
    const kzero::Package& p = vecchia.pacchetto;
    const kzero::Index idx(p);
    Stato st = stato_di(p);
    Calcolo c;
    Uscita& u = c.u;
    u.azione = azione;
    const kzero::ManualMark segno{par.riferimento, *par.data_sblocco};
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
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "La scheda non si puo' scrivere: " + spiegazione_modifica(e) + ". Niente e' cambiato.");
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
            kzero::add_person_version(s, versione_a_mano(e.content, {dal, e.content.period.to}, par.dal.has_value(), par), st.tolte);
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
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "La scheda " + s.code + " non si puo' cambiare: " + spiegazione_modifica(e) +
                                                                       ". Niente e' cambiato.");
            dal_nel_periodo(dal, e.content);
            if (!kzero::person_version_fits(&s, e.content, {dal, e.content.period.to}))
                throw ErroreKZero(Errore::SchedaPersonaNonAmmessa, "La versione nuova dal " + kzero::text_from_day(dal) + ", o quella di prima che "
                                                                   "finirebbe il giorno prima, non avrebbe nessun giorno con un'ora. Niente e' cambiato.");
            u.cosa = kzero::person_content_changes(base->content, e.content);
            u.tolte = kzero::add_person_version(s, versione_a_mano(e.content, {dal, e.content.period.to}, true, par), st.tolte);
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
            const kzero::PersonCardRemoval r = kzero::remove_person_card(st.schede, st.tolte, u.scheda, par.tutte, par.riferimento, *par.data_sblocco);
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
            }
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
                        if (x.from == dal) u.giorni.push_back({x.day, {}, x.state, x.time, {}});
                    via = s.times.size();
                    s.times.erase(std::remove_if(s.times.begin(), s.times.end(), [&](const kzero::PersonTimeChoice& x) { return x.from == dal; }), s.times.end());
                    via -= s.times.size();
                } else {
                    for (const kzero::PersonWhoChoice& x : s.who)
                        if (x.from == dal) u.giorni.push_back({x.day, {}, {}, {}, x.who});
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
        case Azione::ConsegnaTolta: {
            const kzero::Code chi = persona_viva(st, par.persona, Errore::ConsegnaNonAmmessa, "Niente e' cambiato.")->code;
            const kzero::Day dal = *par.dal;
            u.persona = chi;
            u.toccati = {chi};
            const kzero::PersonLines l = righe_lette(righe, kzero::PersonLinesMode::Delivery);
            if (!l.direction) throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Manca la riga \"verso: andata\" (o ritorno). Niente e' cambiato.");
            if (azione == Azione::ConsegnaTolta) {
                if (l.place || l.home || l.document || l.authorized_by)
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Per togliere un'eccezione basta il verso (con --persona e --dal). Niente e' cambiato.");
                const auto it = std::find_if(st.consegne.begin(), st.consegne.end(), [&](const kzero::DeliveryException& e) {
                    return e.person == chi && e.direction == *l.direction && e.range.from == dal;
                });
                if (it == st.consegne.end())
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "Non c'e' un'eccezione alla consegna per " + chi + " (" + nome_verso(*l.direction) +
                                                                      ") dal " + kzero::text_from_day(dal) + ". Niente e' cambiato.");
                u.consegna = *it;
                st.consegne.erase(it);
                c.nota = "eccezione alla consegna tolta: persona " + chi;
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
            for (const kzero::DeliveryException& e : st.consegne)
                if (e.person == chi && e.direction == *l.direction && e.range.from <= *par.al && e.range.to >= dal)
                    throw ErroreKZero(Errore::ConsegnaNonAmmessa, "C'e' gia' un'eccezione alla consegna per " + chi + " (" + nome_verso(*l.direction) +
                                                                      ") dal " + kzero::text_from_day(e.range.from) + " al " + kzero::text_from_day(e.range.to) +
                                                                      " che si sovrappone. Niente e' cambiato.");
            kzero::DeliveryException e;
            e.person = chi;
            e.direction = *l.direction;
            e.home = l.home;
            e.place = l.place.value_or(std::string());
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
    }
    c.nuova = pacchetto_nuovo(vecchia, st);
    return c;
}

// --- I comandi a mano: l'uscita -----------------------------------------------------------------------------------------------

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r, std::size_t voci,
                 const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Uscita& u = c.u;
    const Visibilita v{par.includi_dati_personali, par.includi_dati_particolari};
    const bool nomi = nomi_visibili(v);
    const kzero::Package& p = c.nuova.pacchetto;
    // Gli avvisi delle schede persona sulle schede e le persone toccate.
    std::vector<kzero::Problem> tutti;
    kzero::check_person_cards(p, kzero::Index(p), tutti);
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
        Json g = Json::array();
        for (const GiornoScelto& x : u.giorni)
            g.push_back({{"giorno", giorno_testo(x.giorno)}, {"orario_committente", ora_json(x.committente)},
                         {"stato", x.stato ? Json(nome_stato_orario(*x.stato)) : Json(nullptr)}, {"orario", ora_json(x.orario)},
                         {"chi", x.chi ? chi_json(*x.chi) : Json(nullptr)}});
        j["giorni"] = g;
        j["sospensione"] = u.sospensione ? Json{{"per", nome_per(u.sospensione->target)}, {"codice", u.sospensione->code},
                                                {"dal", kzero::text_from_day(u.sospensione->range.from)},
                                                {"al", kzero::text_from_day(u.sospensione->range.to)}, {"motivo", nome_motivo(u.sospensione->reason)}}
                                         : Json(nullptr);
        j["consegna"] = consegna_vista ? Json{{"verso", nome_verso(u.consegna->direction)}, {"casa", u.consegna->home},
                                              {"luogo", u.consegna->home ? Json(nullptr) : Json(u.consegna->place)},
                                              {"documento", u.consegna->document},
                                              {"autorizzata_da", nomi ? Json(u.consegna->authorized_by) : Json(nullptr)},
                                              {"dal", kzero::text_from_day(u.consegna->range.from)},
                                              {"al", kzero::text_from_day(u.consegna->range.to)}}
                                       : Json(nullptr);
        j["consegna_riservata"] = u.consegna.has_value() && !consegna_vista;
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
            t += std::string(u.azione == Azione::Consegna ? "Eccezione alla consegna scritta" : "Eccezione alla consegna tolta") + " per la persona " + chi1;
            if (consegna_vista) {
                const kzero::DeliveryException& e = *u.consegna;
                t += " (" + std::string(nome_verso(e.direction)) + "): scende senza un responsabile " + (e.home ? std::string("a casa") : "in " + e.place) +
                     ", dal " + kzero::text_from_day(e.range.from) + " al " + kzero::text_from_day(e.range.to) + ", documento \"" + e.document + "\"" +
                     (nomi ? ", chi l'ha autorizzata: " + e.authorized_by : std::string()) + ". Fuori dal periodo la consegna e' a un responsabile";
            } else {
                t += " (i dettagli sono dati particolari: --includi-dati-particolari)";
            }
            t += ".\n";
            break;
    }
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
            return "Scrivi \"verso: ritorno\", \"luogo: casa\" (o il codice di un luogo), \"documento: ...\", \"autorizzata da: ...\"; una riga "
                   "vuota per finire.\n";
        case Azione::ConsegnaTolta: return "Scrivi \"verso: andata\" o \"verso: ritorno\"; una riga vuota per finire.\n";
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
                                            Visibilita{par.includi_dati_personali, par.includi_dati_particolari}, "anteprima delle " + nota,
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
    });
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
    if (c.nome == "consegna-persona") return p.togli ? Azione::ConsegnaTolta : Azione::Consegna;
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
                                            Visibilita{par.includi_dati_personali, par.includi_dati_particolari},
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
    });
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
    const std::optional<kzero::Day> giorno = par.data;
    const kzero::Index idx(p);
    const auto nome_di = [&](const kzero::Code& persona) -> std::string {
        const kzero::TransportedPerson* t = persona_in(p.transported, persona);
        return nomi && t ? t->name : std::string();
    };
    // Il viaggio di un giorno (con --data): l'orario, chi lo fa, la sospensione, la consegna.
    struct Viaggio {
        std::optional<kzero::PersonTripDay> t;
        std::string consegna;   // "responsabile", "eccezione", "riservata"
    };
    const auto viaggio_di = [&](const kzero::PersonCard& c) -> Viaggio {
        Viaggio x;
        if (!giorno) return x;
        x.t = kzero::person_trip(p, idx, c, *giorno);
        if (!x.t) return x;
        if (!v.particolari) {
            x.consegna = "riservata";
        } else {
            x.consegna = kzero::person_delivery_on(p, c.person, x.t->version->content.direction, *giorno) ? "eccezione" : "responsabile";
        }
        return x;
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
            if (vg.t)
                via = {{"orario_committente", ora_json(vg.t->client_time)}, {"stato", nome_stato_orario(vg.t->state)},
                       {"orario_ditta", ora_json(vg.t->company_time)}, {"chi", chi_json(vg.t->who)},
                       {"sospesa", vg.t->suspension != nullptr},
                       {"motivo", vg.t->suspension ? Json(nome_motivo(vg.t->suspension->reason)) : Json(nullptr)}, {"consegna", vg.consegna}};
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
                co.push_back({{"persona", e.person}, {"verso", nome_verso(e.direction)}, {"casa", e.home},
                              {"luogo", e.home ? Json(nullptr) : Json(e.place)}, {"documento", e.document},
                              {"autorizzata_da", nomi && !e.authorized_by.empty() ? Json(e.authorized_by) : Json(nullptr)},
                              {"dal", kzero::text_from_day(e.range.from)}, {"al", kzero::text_from_day(e.range.to)}});
            }
        }
        j["consegne"] = {{"numero", static_cast<int>(p.deliveries.size())}, {"voci", co}};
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
                     ".\n";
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
                    t += "Eccezione alla consegna: " + e.person + " (" + nome_verso(e.direction) + "), " + (e.home ? std::string("a casa") : "in " + e.place) +
                         ", dal " + kzero::text_from_day(e.range.from) + " al " + kzero::text_from_day(e.range.to) + ", documento \"" + e.document + "\"" +
                         (nomi && !e.authorized_by.empty() ? ", chi l'ha autorizzata: " + e.authorized_by : std::string()) + ".\n";
        }
    }
    (void)consegne_note;
    if (!nomi) t += "Nomi e case non mostrati: servono --includi-dati-personali e --includi-dati-particolari insieme.\n";
    return {t, 0};
}

}  // namespace kzero::api
