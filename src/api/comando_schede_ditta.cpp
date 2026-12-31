// K-Zero API - le schede della ditta (K-029): kzero nuova-scheda-ditta, cambia-scheda-ditta, stato-scheda-ditta, lega-scheda-ditta,
// quale-vale e togli-scheda-ditta (scrivono schede_ditta.json e, per le versioni accettate, il servizio, la corsa e il calendario; uscita
// "scheda_ditta"), kzero schede-ditta (l'elenco, legge soltanto; uscita "schede_ditta") e kzero riepilogo-scheda (il riepilogo da copiare in
// una mail, legge soltanto; uscita "riepilogo_scheda").
//
// Le regole stanno nel nucleo (schede_ditta.hpp): conta nei conti solo una versione accettata, dal giorno da cui vale; nessuno stato cambia
// da solo; il legame e la scelta tra due schede legate li scrive una persona; la scheda del committente non cambia mai (esce dai conti nei
// giorni in cui una scheda della ditta legata e accettata ne prende il posto: una sospensione nel calendario dei suoi elementi). Come i
// comandi dei punti e dei posti: solo un pacchetto chiuso, i permessi dei dati personali e particolari, i valori sull'ingresso standard,
// --riferimento e --data obbligatori, anteprima senza --scrivi.
#include <algorithm>
#include <cmath>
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
#include "elenco.hpp"
#include "elenco_scrittura.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "posti.hpp"
#include "preavvisi_testi.hpp"
#include "problemi_mostrati.hpp"
#include "punti.hpp"
#include "rifiuti.hpp"
#include "riservatezza.hpp"
#include "schede.hpp"
#include "schede_ditta.hpp"
#include "schede_scrittura.hpp"
#include "turni.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
constexpr const char* kFile = "schede_ditta.json";
const char* kGiorni[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};

const char* nome_stato(kzero::CompanyCardState s) {
    switch (s) {
        case kzero::CompanyCardState::Draft: return "bozza";
        case kzero::CompanyCardState::Sent: return "mandata";
        case kzero::CompanyCardState::Accepted: return "accettata";
        case kzero::CompanyCardState::Rejected: return "respinta";
        case kzero::CompanyCardState::Withdrawn: return "ritirata";
    }
    return "?";
}
std::optional<kzero::CompanyCardState> stato_da(const std::string& s) {
    if (s == "bozza") return kzero::CompanyCardState::Draft;
    if (s == "mandata") return kzero::CompanyCardState::Sent;
    if (s == "accettata") return kzero::CompanyCardState::Accepted;
    if (s == "respinta") return kzero::CompanyCardState::Rejected;
    if (s == "ritirata") return kzero::CompanyCardState::Withdrawn;
    return std::nullopt;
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
std::string testo_giorni(const kzero::Weekdays& w) {
    std::string t;
    for (int i = 0; i < 7; ++i)
        if (w.has(static_cast<kzero::Weekday>(i))) t += (t.empty() ? "" : ", ") + std::string(kGiorni[i]);
    return t.empty() ? std::string("nessuno") : t;
}
std::string km_testo(double v) {
    std::string t = std::to_string(std::llround(v * 1000.0) / 1000.0);
    // al massimo tre decimali, la virgola come sulle schede
    const std::size_t punto = t.find('.');
    if (punto != std::string::npos) {
        while (!t.empty() && t.back() == '0') t.pop_back();
        if (!t.empty() && t.back() == '.') t.pop_back();
    }
    std::replace(t.begin(), t.end(), '.', ',');
    return t;
}
std::string km_testo_opz(const std::optional<double>& v) { return v ? km_testo(*v) : std::string("non scritti"); }

accesso::LetturaPerComando leggi_senza_errori(const Parametri& par, const std::string& comando, const std::string& nota) {
    accesso::LetturaPerComando lc = accesso::leggi_per_comando(par.argomenti.at(0), par, comando, nota);
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " +
                                                          par.argomenti.at(0) + ").");
    return lc;
}

// --- Il documento schede_ditta.json -----------------------------------------------------------------------------------------

JsonDati segno_json(const kzero::ManualMark& m, const kzero::Code& utente) {
    return {{"data", kzero::text_from_day(m.date)}, {"riferimento", m.reference}, {"utente", utente}};
}

JsonDati scheda_json(const kzero::Card& k, const kzero::CompanyVersion& cv) {
    JsonDati j = JsonDati::object();
    j["verso"] = k.direction == kzero::Direction::Return ? "ritorno" : "andata";
    if (!k.service_text.empty()) j["momento"] = k.service_text;
    j["scuole"] = k.schools;
    j["attivazione"] = kzero::text_from_day(k.from);
    j["disattivazione"] = kzero::text_from_day(k.to);
    JsonDati g = JsonDati::array();
    for (int i = 0; i < 7; ++i)
        if (k.days.has(static_cast<kzero::Weekday>(i))) g.push_back(kGiorni[i]);
    j["giorni"] = g;
    j["calendario_base"] = k.base_calendar;
    j["forma_cadenza"] = k.cadence_form == kzero::CadenceForm::ListedDates ? "date_elencate" : "giorni_segnati";
    if (!k.dates.empty()) {
        JsonDati d = JsonDati::array();
        for (kzero::Day x : k.dates) d.push_back(kzero::text_from_day(x));
        j["date"] = d;
    }
    if (!k.breaks.empty()) {
        JsonDati d = JsonDati::array();
        for (const kzero::DateRange& x : k.breaks) d.push_back({{"dal", kzero::text_from_day(x.from)}, {"al", kzero::text_from_day(x.to)}});
        j["interruzioni"] = d;
    }
    if (k.vehicle && k.vehicle->code) j["mezzo"] = {{"codice", *k.vehicle->code}};
    JsonDati lib = {{"tipo", cv.freedom == kzero::TimeFreedom::Free ? "libera" : "fissa"}};
    if (cv.agree_threshold_min) lib["soglia_da_concordare_minuti"] = cv.agree_threshold_min.value();
    j["liberta_oraria"] = lib;
    JsonDati f = JsonDati::array();
    for (const kzero::CardStop& s : k.stops) {
        JsonDati x = {{"orario", kzero::text_from_minutes(s.time)}, {"luogo", s.place}};
        x["riconosciuto"] = s.match == kzero::CardStopMatch::School ? "scuola" : s.match == kzero::CardStopMatch::Home ? "casa" : "luogo";
        x["salgono"] = s.boarding;
        x["scendono"] = s.alighting;
        if (s.loaded_km) x["km_pieni"] = std::round(*s.loaded_km * 1000.0) / 1000.0;
        if (s.empty_km) x["km_vuoti"] = std::round(*s.empty_km * 1000.0) / 1000.0;
        if (s.escort != kzero::AssistantMove::None) x["accompagnatore"] = s.escort == kzero::AssistantMove::Boards ? "sale" : "scende";
        f.push_back(x);
    }
    j["fermate"] = f;
    // Dati particolari.
    if (k.chosen) {
        JsonDati t = {{"tipo", tipo_servizio(k.chosen->kind.kind)}, {"tipo_gruppo", tipo_gruppo(k.chosen->kind.group)}};
        if (!k.chosen->kind.kind_description.empty()) t["tipo_descrizione"] = k.chosen->kind.kind_description;
        if (!k.chosen->kind.group_description.empty()) t["tipo_gruppo_descrizione"] = k.chosen->kind.group_description;
        j["tipo"] = t;
    }
    if (k.individual) j["individualizzato"] = *k.individual;
    if (k.equipped) j["attrezzato"] = *k.equipped;
    if (k.disabled) j["disabili"] = *k.disabled;
    return j;
}

JsonDati documento_ditta(const kzero::Package& p, const std::vector<kzero::ServiceCard>& schede, int ultimo,
                         const std::vector<kzero::RemovedCardVersions>& tolte) {
    (void)p;
    JsonDati d = {{"schema", "schede_ditta"}, {"schema_versione", 1}, {"ultimo_numero", ultimo}};
    JsonDati v = JsonDati::array();
    for (const kzero::ServiceCard& s : schede) {
        JsonDati j = {{"codice", s.code}};
        if (!s.name.empty()) j["nome"] = s.name;
        j["contratto"] = s.contract.code;
        if (s.copied) {
            JsonDati o = {{"da", s.copied->from_client ? "committente" : "ditta"}, {"scheda", s.copied->card}};
            if (!s.copied->id.empty()) o["id"] = s.copied->id;
            o["versione"] = s.copied->version;
            o.update(segno_json(s.copied->mark, s.copied->user));
            j["origine"] = o;
        }
        if (!s.links.empty()) {
            JsonDati l = JsonDati::array();
            for (const kzero::CompanyCardLink& x : s.links) {
                JsonDati y = {{"scheda", x.card_id}};
                if (x.from) y["dal"] = kzero::text_from_day(*x.from);
                if (x.to) y["al"] = kzero::text_from_day(*x.to);
                y["versione_nota"] = x.known;
                y.update(segno_json(x.mark, x.user));
                l.push_back(y);
            }
            j["legami"] = l;
        }
        if (!s.which.empty()) {
            JsonDati l = JsonDati::array();
            for (const kzero::CompanyCardWhich& x : s.which) {
                JsonDati y = {{"scheda", x.card_id}, {"dal", kzero::text_from_day(x.from)}, {"vale", x.company ? "ditta" : "committente"},
                              {"versione_nota", x.known}};
                y.update(segno_json(x.mark, x.user));
                l.push_back(y);
            }
            j["scelte"] = l;
        }
        JsonDati ve = JsonDati::array();
        for (const kzero::CardVersion& x : s.versions) {
            const kzero::CompanyVersion& cv = *x.company;
            JsonDati y = {{"numero", x.number}};
            if (cv.from_version) y["da_versione"] = cv.from_version;
            JsonDati st = JsonDati::array();
            for (const kzero::CompanyCardStateEntry& e : cv.states) {
                JsonDati z = {{"stato", nome_stato(e.state)}};
                z.update(segno_json(e.mark, e.user));
                if (!e.how.empty()) z["come"] = e.how;
                if (!e.to_whom.empty()) z["a_chi"] = e.to_whom;
                if (e.valid_from) z["vale_dal"] = kzero::text_from_day(*e.valid_from);
                st.push_back(z);
            }
            y["stati"] = st;
            if (!cv.edits.empty()) {
                JsonDati m = JsonDati::array();
                for (const kzero::CompanyCardEdit& e : cv.edits) {
                    JsonDati z = segno_json(e.mark, e.user);
                    z["cosa"] = e.what;
                    m.push_back(z);
                }
                y["modifiche"] = m;
            }
            if (kzero::company_version_counts_somewhere(x)) {
                y["dal"] = kzero::text_from_day(x.valid.from);
                y["al"] = kzero::text_from_day(x.valid.to);
            }
            if (x.previous_end) y["al_prima"] = kzero::text_from_day(*x.previous_end);
            if (!x.removed.empty()) y["tolte"] = x.removed;
            if (cv.replaced_by) y["sostituita_da"] = *cv.replaced_by;
            if (!x.service.empty()) y["elementi"] = {{"servizio", x.service}, {"gruppo", x.group}, {"corsa", x.trip}, {"calendario", x.calendar}};
            y["scheda"] = scheda_json(x.card, cv);
            ve.push_back(y);
        }
        j["versioni"] = ve;
        v.push_back(j);
    }
    d["schede"] = v;
    if (!tolte.empty()) {
        JsonDati t = JsonDati::array();
        for (const kzero::RemovedCardVersions& x : tolte)
            t.push_back({{"scheda", x.card}, {"versioni", x.versions}, {"riferimento", x.reference}, {"data", kzero::text_from_day(x.date)}});
        d["tolte"] = t;
    }
    return d;
}

// --- Le schede, gli elementi, il pacchetto nuovo ----------------------------------------------------------------------------

// Le schede della ditta del pacchetto, da cambiare in memoria, con quello che cambia negli elementi.
struct Stato {
    std::vector<kzero::ServiceCard> schede;
    int ultimo = 0;
    std::vector<kzero::RemovedCardVersions> tolte;
    std::vector<std::pair<kzero::Code, int>> elementi_nuovi;   // versioni accettate: servizio, gruppo, corsa, calendario da scrivere
    std::vector<kzero::CardVersion> elementi_via;               // versioni che non contano piu': i loro elementi se ne vanno
    std::vector<std::pair<kzero::Code, int>> calendari_rifatti; // versioni accorciate o riprese: il calendario si rifa'
};

Stato stato_di(const kzero::Package& p) {
    Stato s;
    for (const kzero::ServiceCard& x : p.service_cards)
        if (x.company()) s.schede.push_back(x);
    s.ultimo = p.company_cards_last_number;
    s.tolte = p.removed_company_cards;
    return s;
}

kzero::ServiceCard* scheda_di(Stato& st, const std::string& codice) {
    for (kzero::ServiceCard& s : st.schede)
        if (s.code == codice) return &s;
    return nullptr;
}

// I codici degli elementi di una versione accettata: S-, G-, C-, CAL- con il codice della scheda e, dalla seconda versione, -V2...; un codice
// gia' usato si salta (mai sovrascritto).
void codici_elementi(kzero::CardVersion& v, const kzero::ServiceCard& s, std::set<kzero::Code>& usati) {
    const std::string coda = s.code + (v.number > 1 ? "-V" + std::to_string(v.number) : std::string());
    const auto libero = [&](const std::string& prefisso) {
        std::string c = prefisso + coda;
        for (int k = 2; usati.count(c); ++k) c = prefisso + coda + "-" + std::to_string(k);
        usati.insert(c);
        return c;
    };
    v.service = libero("S-");
    v.group = libero("G-");
    v.trip = libero("C-");
    v.calendar = libero("CAL-");
}

// La corsa di una versione usata da un turno o da un blocco (non si toglie in silenzio quello che e' costruito sopra).
std::string corsa_usata(const kzero::Package& p, const kzero::Code& corsa) {
    if (corsa.empty()) return std::string();
    for (const kzero::Shift& s : p.shifts)   // tutte le versioni (K-047)
        if (kzero::shift_uses_trip(s, corsa)) return s.code;
    for (const kzero::Block& b : p.blocks)
        for (const kzero::Ref& t : b.trips)
            if (t.code == corsa) return b.code;
    return std::string();
}

// Il pacchetto nuovo: schede_ditta.json, gli elementi delle versioni accettate (nuovi, tolti, calendari rifatti), le sospensioni dei conti.
Lettura pacchetto_nuovo(const Lettura& vecchia, const Stato& st) {
    std::map<std::string, JsonDati> out;
    const auto doc = [&](const std::string& file, const char* schema, int versione, const char* elenco) -> JsonDati& {
        if (!out.count(file)) {
            out[file] = vecchia.documenti.count(file) ? vecchia.documenti.at(file)
                                                      : JsonDati{{"schema", schema}, {"schema_versione", versione}, {elenco, JsonDati::array()}};
            if (!out[file].contains(elenco)) out[file][elenco] = JsonDati::array();
        }
        return out[file];
    };
    const kzero::Index idx(vecchia.pacchetto);
    const auto trova = [&](const kzero::Code& codice, int numero) -> std::pair<const kzero::ServiceCard*, const kzero::CardVersion*> {
        for (const kzero::ServiceCard& s : st.schede)
            if (s.code == codice)
                for (const kzero::CardVersion& v : s.versions)
                    if (v.number == numero) return {&s, &v};
        throw std::logic_error("versione della scheda della ditta che non c'e'");
    };
    if (!st.elementi_nuovi.empty() || !st.elementi_via.empty() || !st.calendari_rifatti.empty()) {
        JsonDati& servizi = doc("servizi.json", "servizi", 4, "servizi");
        servizi["schema_versione"] = 4;
        JsonDati& corse = doc("corse.json", "corse", 1, "corse");
        JsonDati& calendari = doc("calendari.json", "calendari", 2, "calendari");
        std::set<kzero::Code> via;
        for (const kzero::CardVersion& v : st.elementi_via)
            for (const kzero::Code& c : {v.service, v.trip, v.calendar}) via.insert(c);
        const auto togli = [&](JsonDati& elenco) {
            JsonDati resta = JsonDati::array();
            for (const JsonDati& x : elenco)
                if (!via.count(x.at("codice").get<std::string>())) resta.push_back(x);
            elenco = resta;
        };
        togli(servizi["servizi"]);
        togli(corse["corse"]);
        togli(calendari["calendari"]);
        for (const auto& [codice, numero] : st.calendari_rifatti) {
            const auto [s, v] = trova(codice, numero);
            for (JsonDati& c : calendari["calendari"])
                if (c.at("codice").get<std::string>() == v->calendar) c = schede::elementi(*s, *v, nullptr, idx).calendario;
        }
        for (const auto& [codice, numero] : st.elementi_nuovi) {
            const auto [s, v] = trova(codice, numero);
            const schede::Elementi e = schede::elementi(*s, *v, nullptr, idx);
            servizi["servizi"].push_back(e.servizio);
            corse["corse"].push_back(e.corsa);
            calendari["calendari"].push_back(e.calendario);
        }
    }
    out[kFile] = documento_ditta(vecchia.pacchetto, st.schede, st.ultimo, st.tolte);
    return schede::con_conti(schede::con_documenti(vecchia, out));
}

// --- I valori dall'ingresso ---------------------------------------------------------------------------------------------------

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

[[noreturn]] void errore_righe(const kzero::CompanyCardLines& x) {
    const std::string riga = x.line > 0 ? "riga " + std::to_string(x.line) + ": " : "";
    std::string m;
    switch (x.fault) {
        case kzero::CompanyLinesFault::UnknownField: m = "\"" + x.field + "\" non e' tra i valori che il comando legge"; break;
        case kzero::CompanyLinesFault::RepeatedField: m = "\"" + x.field + "\" e' scritto due volte"; break;
        case kzero::CompanyLinesFault::BadValue: m = "il valore di \"" + x.field + "\" e' scritto male (docs/formato-dati.md, \"Schede della ditta\")"; break;
        case kzero::CompanyLinesFault::StopsAndEdits:
            m = "le fermate intere (\"fermata: ...\") non vanno insieme alle modifiche a pezzi (togli, aggiungi, sposta...)";
            break;
        case kzero::CompanyLinesFault::None: break;
    }
    throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, " + riga + m + ". Niente e' cambiato.");
}

// Quello che un rifiuto puo' dire del numero dei disabili (dato particolare, rifiuti.hpp): se l'utente l'ha chiesto, o se l'ha scritto lui in questo
// ingresso; se no la frase senza il dato, con il comando che lo mostra (nuova-scheda-ditta non ha le opzioni).
struct NelRifiuto {
    bool disabili = false;
    std::string dove;      // il comando che lo mostra (vuoto: nessun altro)
    bool qui = true;       // questo comando ha --includi-dati-particolari
};
std::string spiegazione_contenuto(const kzero::CompanyCardFault& f, const kzero::Card& k, const NelRifiuto& vista) {
    const auto riga = [&](int i) {
        if (i < 0 || static_cast<std::size_t>(i) >= k.stops.size()) return std::string();
        return " (riga " + std::to_string(i + 1) + ", " + kzero::text_from_minutes(k.stops[static_cast<std::size_t>(i)].time) + " " +
               k.stops[static_cast<std::size_t>(i)].place + ")";
    };
    switch (f.kind) {
        case kzero::CompanyCardFault::Kind::None: return "";
        case kzero::CompanyCardFault::Kind::NoSchools: return "la scheda non ha nessuna scuola o centro";
        case kzero::CompanyCardFault::Kind::PeriodReversed: return "il periodo finisce prima di cominciare";
        case kzero::CompanyCardFault::Kind::NoDays: return "con la cadenza a giorni segnati non c'e' nessun giorno";
        case kzero::CompanyCardFault::Kind::NoDates: return "con la cadenza a date elencate non c'e' nessuna data";
        case kzero::CompanyCardFault::Kind::DateOutside: return "una data e' fuori dal periodo della scheda";
        case kzero::CompanyCardFault::Kind::BreakReversed: return "un'interruzione finisce prima di cominciare";
        case kzero::CompanyCardFault::Kind::BreakOutside: return "un'interruzione esce dal periodo della scheda";
        case kzero::CompanyCardFault::Kind::BreaksOverlap: return "due interruzioni si sovrappongono";
        case kzero::CompanyCardFault::Kind::DateInBreak: return "una data elencata cade dentro un'interruzione";
        case kzero::CompanyCardFault::Kind::SchoolRowNotInHeader: return "una riga e' in una scuola che non e' tra le scuole della scheda";
        case kzero::CompanyCardFault::Kind::Content: break;
    }
    if (!f.content) return "la scheda non torna";
    switch (f.content->fault) {
        case kzero::CardFault::TooFewStops: return "servono almeno due fermate";
        case kzero::CardFault::SchoolRowMissing: return "una scuola della scheda non ha la sua riga tra le fermate";
        case kzero::CardFault::TimeBackwards: return "l'orario torna indietro" + riga(f.stop);
        case kzero::CardFault::SameStopKm: return "due righe di fila nello stesso luogo alla stessa ora: la seconda non ha km" + riga(f.stop);
        case kzero::CardFault::EscortSamePassage: return "l'accompagnatore sale e scende nello stesso passaggio" + riga(f.stop);
        case kzero::CardFault::EscortZero: return "l'accompagnatore sale (o scende) dove non sale (o non scende) nessuno: i numeri lo comprendono" + riga(f.stop);
        case kzero::CardFault::EscortOrder: return "l'accompagnatore scende prima di salire, o sale quando e' gia' a bordo" + riga(f.stop);
        case kzero::CardFault::EscortStillOnBoard: return "alla fine l'accompagnatore e' ancora a bordo";
        case kzero::CardFault::MoreAlightingThanOnBoard: return "scendono piu' persone di quelle a bordo" + riga(f.stop);
        case kzero::CardFault::TotalsBoarding:
        case kzero::CardFault::TotalsAlighting: return "le salite e le discese non tornano: alla fine resterebbe qualcuno a bordo";
        case kzero::CardFault::TooManyDisabled:
            if (vista.disabili) return "i disabili sono piu' delle persone a bordo (accompagnatore escluso)";
            return "le persone a bordo sono poche per un dato gia' scritto sulla scheda" +
                   non_mostrato(Protetto::Particolare, "quale", vista.dove, vista.qui);
        default: return "la scheda non torna";
    }
}

[[noreturn]] void rifiuto(const kzero::CompanyCardApply& a, const kzero::Card& k, const NelRifiuto& vista) {
    const std::string riga = a.line > 0 ? " (riga " + std::to_string(a.line) + " dell'ingresso)" : "";
    std::string m;
    switch (a.refusal) {
        case kzero::CompanyCardApply::Refusal::MissingField: m = "da zero serve anche \"" + a.detail + ": ...\""; break;
        case kzero::CompanyCardApply::Refusal::SchoolUnknown: m = "la scuola '" + a.detail + "' non c'e' nel pacchetto (scuole.json)"; break;
        case kzero::CompanyCardApply::Refusal::PlaceUnknown: m = "il luogo '" + a.detail + "' non c'e' nel pacchetto (luoghi.json, o una scuola)" + riga; break;
        case kzero::CompanyCardApply::Refusal::CalendarUnknown: m = "il calendario '" + a.detail + "' non c'e' nel pacchetto (calendari.json)"; break;
        case kzero::CompanyCardApply::Refusal::VehicleUnknown: m = "il mezzo '" + a.detail + "' non c'e' nel pacchetto (mezzi.json)"; break;
        case kzero::CompanyCardApply::Refusal::VehicleNotAllowed:
            m = "il mezzo " + a.detail + " non e' dell'azienda del contratto (ne' in prestito a lei in tutti i giorni del periodo), o e' ipotetico";
            break;
        case kzero::CompanyCardApply::Refusal::StopRefUnknown: m = "la fermata '" + a.detail + "' non c'e' nella scheda" + riga; break;
        case kzero::CompanyCardApply::Refusal::StopRefAmbiguous:
            m = "la scheda passa piu' volte da '" + a.detail + "': scrivere la volta (es. " + a.detail + "/2)" + riga;
            break;
        case kzero::CompanyCardApply::Refusal::StopEditConflict: m = "due righe sulla stessa fermata si contraddicono ('" + a.detail + "')" + riga; break;
        case kzero::CompanyCardApply::Refusal::NothingChanged: m = "nessun valore cambia"; break;
        case kzero::CompanyCardApply::Refusal::Content: m = "la scheda non torna: " + spiegazione_contenuto(a.fault, k, vista); break;
        case kzero::CompanyCardApply::Refusal::None: break;
    }
    throw ErroreKZero(Errore::SchedaDittaNonAmmessa, "Scheda della ditta non scritta: " + m + ". Niente e' cambiato.");
}

[[noreturn]] void non_ammesso(Errore e, const std::string& m) {
    const char* cosa = e == Errore::StatoSchedaNonAmmesso ? "Passaggio di stato non scritto: "
                       : e == Errore::LegameNonAmmesso    ? "Legame o scelta non scritti: "
                                                          : "Scheda della ditta non scritta: ";
    throw ErroreKZero(e, cosa + m + ". Niente e' cambiato.");
}

// --- Il calcolo dei comandi che scrivono ---------------------------------------------------------------------------------------

enum class Azione { Nuova, Cambia, Stato, StatoTolto, Lega, LegameTolto, QualeVale, Togli };
const char* nome_azione(Azione a) {
    switch (a) {
        case Azione::Nuova: return "scheda_nuova";
        case Azione::Cambia: return "scheda_cambiata";
        case Azione::Stato: return "stato_scritto";
        case Azione::StatoTolto: return "stato_tolto";
        case Azione::Lega: return "legame_scritto";
        case Azione::LegameTolto: return "legame_tolto";
        case Azione::QualeVale: return "scelta_scritta";
        case Azione::Togli: return "scheda_tolta";
    }
    return "?";
}

// Una differenza tra due schede (riepilogo --confronta, legame).
struct Differenza {
    std::string cosa, prima, dopo;
    bool particolare = false;
};

std::string fermata_breve(const kzero::CardStop& s) {
    std::string t = kzero::text_from_minutes(s.time) + " " + s.place;
    if (s.boarding) t += ", salgono " + std::to_string(s.boarding);
    if (s.alighting) t += ", scendono " + std::to_string(s.alighting);
    return t;
}

// Le differenze tra due schede, fermata per fermata: le fermate si allineano per luogo e volta (come i punti degli utenti).
std::vector<Differenza> differenze(const kzero::Card& a, const kzero::Card& b) {
    std::vector<Differenza> out;
    const auto d = [&](const std::string& cosa, const std::string& x, const std::string& y, bool part = false) {
        if (x != y) out.push_back({cosa, x, y, part});
    };
    d("verso", a.direction == kzero::Direction::Return ? "ritorno" : "andata", b.direction == kzero::Direction::Return ? "ritorno" : "andata");
    const auto lista = [](const std::vector<kzero::Code>& v) {
        std::string t;
        for (const kzero::Code& c : v) t += (t.empty() ? "" : ", ") + c;
        return t;
    };
    d("scuole", lista(a.schools), lista(b.schools));
    d("periodo", kzero::text_from_day(a.from) + " - " + kzero::text_from_day(a.to), kzero::text_from_day(b.from) + " - " + kzero::text_from_day(b.to));
    d("giorni", testo_giorni(a.days), testo_giorni(b.days));
    d("calendario", a.base_calendar, b.base_calendar);
    const auto date = [](const std::vector<kzero::Day>& v) {
        std::string t;
        for (kzero::Day x : v) t += (t.empty() ? "" : ", ") + kzero::text_from_day(x);
        return t.empty() ? std::string("nessuna") : t;
    };
    d("date", date(a.dates), date(b.dates));
    const auto interr = [](const std::vector<kzero::DateRange>& v) {
        std::string t;
        for (const kzero::DateRange& x : v) t += (t.empty() ? "" : "; ") + kzero::text_from_day(x.from) + " - " + kzero::text_from_day(x.to);
        return t.empty() ? std::string("nessuna") : t;
    };
    d("interruzioni", interr(a.breaks), interr(b.breaks));
    const auto mezzo = [](const kzero::Card& k) { return k.vehicle && k.vehicle->code ? *k.vehicle->code : std::string("nessuno"); };
    d("mezzo", mezzo(a), mezzo(b));
    d("km", "pieni " + km_testo(a.total_loaded_km) + ", vuoti " + km_testo(a.total_empty_km),
      "pieni " + km_testo(b.total_loaded_km) + ", vuoti " + km_testo(b.total_empty_km));
    // Le fermate, allineate con la sottosequenza comune piu' lunga dei luoghi (le righe che restano nello stesso ordine); delle altre, quelle
    // con lo stesso luogo sono spostate, le altre tolte o aggiunte. Il nome di una fermata: il luogo e, se c'e' piu' volte, la volta (nella
    // scheda nuova; per una tolta, in quella di prima).
    const std::size_t na = a.stops.size(), nb = b.stops.size();
    std::vector<std::vector<int>> lcs(na + 1, std::vector<int>(nb + 1, 0));
    for (std::size_t i = na; i-- > 0;)
        for (std::size_t j = nb; j-- > 0;)
            lcs[i][j] = a.stops[i].place == b.stops[j].place ? lcs[i + 1][j + 1] + 1 : std::max(lcs[i + 1][j], lcs[i][j + 1]);
    std::vector<std::pair<std::size_t, std::size_t>> coppie;
    std::vector<char> usata_a(na, 0), usata_b(nb, 0);
    for (std::size_t i = 0, j = 0; i < na && j < nb;) {
        if (a.stops[i].place == b.stops[j].place) {
            coppie.push_back({i, j});
            usata_a[i] = usata_b[j] = 1;
            ++i;
            ++j;
        } else if (lcs[i + 1][j] >= lcs[i][j + 1]) {
            ++i;
        } else {
            ++j;
        }
    }
    const auto nome = [](const kzero::Card& k, std::size_t r) {
        int volta = 0, tutte = 0;
        for (std::size_t x = 0; x < k.stops.size(); ++x)
            if (k.stops[x].place == k.stops[r].place) {
                ++tutte;
                if (x <= r) ++volta;
            }
        return k.stops[r].place + (tutte > 1 ? "/" + std::to_string(volta) : std::string());
    };
    std::vector<std::pair<std::size_t, std::size_t>> spostate;
    for (std::size_t i = 0; i < na; ++i) {
        if (usata_a[i]) continue;
        for (std::size_t j = 0; j < nb; ++j)
            if (!usata_b[j] && b.stops[j].place == a.stops[i].place) {
                usata_a[i] = usata_b[j] = 1;
                spostate.push_back({i, j});
                break;
            }
    }
    const auto confronta = [&](std::size_t i, std::size_t j) {
        const kzero::CardStop& x = a.stops[i];
        const kzero::CardStop& y = b.stops[j];
        const std::string n = nome(b, j);
        d("orario " + n, kzero::text_from_minutes(x.time), kzero::text_from_minutes(y.time));
        d("salgono " + n, std::to_string(x.boarding), std::to_string(y.boarding));
        d("scendono " + n, std::to_string(x.alighting), std::to_string(y.alighting));
        d("km pieni " + n, km_testo_opz(x.loaded_km), km_testo_opz(y.loaded_km));
        d("km vuoti " + n, km_testo_opz(x.empty_km), km_testo_opz(y.empty_km));
        const auto acc = [](kzero::AssistantMove m) { return m == kzero::AssistantMove::Boards ? "sale" : m == kzero::AssistantMove::Alights ? "scende" : "-"; };
        d("accompagnatore " + n, acc(x.escort), acc(y.escort));
    };
    for (const auto& [i, j] : spostate) {
        out.push_back({"fermata spostata " + nome(b, j), "riga " + std::to_string(i + 1), "riga " + std::to_string(j + 1), false});
        confronta(i, j);
    }
    for (const auto& [i, j] : coppie) confronta(i, j);
    for (std::size_t i = 0; i < na; ++i)
        if (!usata_a[i]) out.push_back({"fermata tolta " + nome(a, i), fermata_breve(a.stops[i]), "", false});
    for (std::size_t j = 0; j < nb; ++j)
        if (!usata_b[j]) out.push_back({"fermata aggiunta " + nome(b, j), "", fermata_breve(b.stops[j]), false});
    // Dati particolari.
    const auto tipo = [](const kzero::Card& k) {
        return k.chosen ? std::string(tipo_servizio(k.chosen->kind.kind)) + " / " + tipo_gruppo(k.chosen->kind.group) : std::string("non noto");
    };
    d("tipo", tipo(a), tipo(b), true);
    const auto sn = [](const std::optional<bool>& x) { return x ? (*x ? std::string("si'") : std::string("no")) : std::string("non noto"); };
    d("individualizzato", sn(a.individual), sn(b.individual), true);
    d("attrezzato", sn(a.equipped), sn(b.equipped), true);
    d("disabili", a.disabled ? std::to_string(*a.disabled) : "non scritto", b.disabled ? std::to_string(*b.disabled) : "non scritto", true);
    return out;
}

struct Uscita {
    Azione azione = Azione::Nuova;
    kzero::Code scheda;
    int versione = 0;
    std::string stato_prima, stato_dopo;
    std::vector<std::string> cosa;                  // cosa cambia
    std::optional<kzero::DateRange> conta;          // da accettata: i giorni in cui conta
    struct Fuori {
        kzero::Code scheda;
        kzero::DateRange periodo;
        bool torna = false;                         // quale-vale "committente": torna nei conti
    };
    std::vector<Fuori> escono;                      // le schede del committente che escono dai conti (o tornano)
    std::vector<kzero::Code> utenti_da_spostare;    // utenti con il punto sulle schede sostituite, nei giorni sostituiti
    int giornate_prima = 0;                         // D1: giornate prima della data della decisione che cambiano
    std::vector<Differenza> differenze;
    kzero::Code confrontata;                        // la scheda delle differenze
    std::string suggerimento;
    int da_versione = 0;
    std::vector<int> tolte;
    bool scheda_via = false;
    std::vector<std::string> limiti;                // D5: i limiti per servizio che valgono attraverso il legame
};

struct Calcolo {
    Lettura vecchia, nuova;
    Uscita u;
    std::string nota;
};

const kzero::ServiceCard* scheda_committente(const kzero::Package& p, const std::string& testo) {
    for (const kzero::ServiceCard& s : p.service_cards)
        if (!s.company() && (s.code == testo || s.id == testo)) return &s;
    return nullptr;
}
const kzero::ServiceCard* scheda_qualsiasi(const kzero::Package& p, const std::string& testo) {
    for (const kzero::ServiceCard& s : p.service_cards)
        if (s.code == testo || s.id == testo) return &s;
    return nullptr;
}
int ultima_versione(const kzero::ServiceCard& s) {
    int n = 0;
    for (const kzero::CardVersion& v : s.versions) n = std::max(n, v.number);
    return n;
}

// Le schede del committente che escono dai conti (o tornano), e gli utenti con il punto su di loro in quei giorni: il confronto dei conti
// prima e dopo, giorno per giorno, sulle schede del committente legate.
void escono_dai_conti(const Lettura& prima, const Lettura& dopo, Uscita& u) {
    const kzero::CardCounting cp(prima.pacchetto), cd(dopo.pacchetto);
    std::set<kzero::Code> utenti;
    for (const kzero::ServiceCard& c : dopo.pacchetto.service_cards) {
        if (c.company()) continue;
        const kzero::ServiceCard* vecchia = nullptr;
        for (const kzero::ServiceCard& x : prima.pacchetto.service_cards)
            if (x.code == c.code) vecchia = &x;
        if (!vecchia) continue;
        for (const kzero::CardVersion& v : c.versions) {
            const kzero::CardVersion* w = nullptr;
            for (const kzero::CardVersion& x : vecchia->versions)
                if (x.number == v.number) w = &x;
            if (!w) continue;
            for (Day d = v.valid.from; d <= v.valid.to; ++d) {
                const bool ora = cd.counts(v, d), allora = cp.counts(*w, d);
                if (ora == allora) continue;
                const bool torna = ora;
                if (!u.escono.empty() && u.escono.back().scheda == c.code && u.escono.back().torna == torna && u.escono.back().periodo.to + 1 == d)
                    u.escono.back().periodo.to = d;
                else
                    u.escono.push_back({c.code, {d, d}, torna});
            }
        }
    }
    // Gli utenti con il punto sulle schede che escono, in quei giorni (il programma non li sposta).
    for (const Uscita::Fuori& f : u.escono) {
        if (f.torna) continue;
        const kzero::ServiceCard* c = nullptr;
        for (const kzero::ServiceCard& x : prima.pacchetto.service_cards)
            if (x.code == f.scheda) c = &x;
        if (!c) continue;
        const kzero::Index idx(prima.pacchetto);
        const kzero::PointsComparison pc = kzero::compare_points(prima.pacchetto, idx, f.periodo, c->code);
        for (const kzero::ComparedVersion& v : pc.versions)
            for (const kzero::ComparedPeriod& pe : v.periods)
                for (const kzero::ComparedPassage& q : pe.passages) {
                    for (const kzero::Code& x : q.boarding) utenti.insert(x);
                    for (const kzero::Code& x : q.alighting) utenti.insert(x);
                }
    }
    u.utenti_da_spostare.assign(utenti.begin(), utenti.end());
}

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe) {
    if (!vecchia.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla).");
    const kzero::Package& p = vecchia.pacchetto;
    const kzero::Index idx(p);
    Calcolo c;
    c.vecchia = vecchia;
    Uscita& u = c.u;
    u.azione = azione;
    Stato st = stato_di(p);
    const kzero::ManualMark segno{par.riferimento, par.data_sblocco ? *par.data_sblocco : 0};
    const auto la_scheda = [&]() -> kzero::ServiceCard& {
        kzero::ServiceCard* s = scheda_di(st, par.scheda);
        if (!s) throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda della ditta '" + par.scheda + "' non c'e' (schede_ditta.json).");
        return *s;
    };
    const auto azienda_di = [&](const kzero::Code& contratto) -> kzero::Code {
        const kzero::Contract* ct = idx.contract(contratto);
        return ct ? ct->company.code : kzero::Code();
    };
    switch (azione) {
        case Azione::Nuova: {
            const kzero::Contract* ct = idx.contract(par.contratto);
            if (!ct) non_ammesso(Errore::SchedaDittaNonAmmessa, "il contratto '" + par.contratto + "' non c'e' nel pacchetto (contratti.json)");
            const kzero::CompanyCardLines in = kzero::parse_company_card_lines(righe, kzero::CompanyLinesMode::Card);
            if (in.fault != kzero::CompanyLinesFault::None) errore_righe(in);
            kzero::ServiceCard s;
            s.origin = kzero::CardOrigin::Company;
            s.code = "SD-" + std::string(6 - std::min<std::size_t>(6, std::to_string(st.ultimo + 1).size()), '0') + std::to_string(st.ultimo + 1);
            s.id = s.code;
            s.contract = kzero::Ref{ct->code, {}};
            s.client = kzero::Ref{ct->client.code, {}};
            kzero::CardVersion v;
            v.number = 1;
            v.valid = kzero::DateRange{1, 0};
            kzero::CompanyVersion cv;
            cv.states.push_back(kzero::CompanyCardStateEntry{kzero::CompanyCardState::Draft, segno, par.utente, {}, {}, std::nullopt, {}});
            if (!par.copia.empty()) {
                const kzero::ServiceCard* o = scheda_qualsiasi(p, par.copia);
                if (!o) non_ammesso(Errore::SchedaDittaNonAmmessa, "la scheda da copiare '" + par.copia + "' non c'e' (codice o ID)");
                const kzero::CardVersion* ov = nullptr;
                for (const kzero::CardVersion& x : o->versions)
                    if (par.versione > 0 ? x.number == par.versione : (!ov || x.number > ov->number)) ov = &x;
                if (!ov) non_ammesso(Errore::SchedaDittaNonAmmessa, "la scheda " + o->code + " non ha la versione " + std::to_string(par.versione));
                v.card = kzero::company_copy_of(*o, *ov, idx);
                // La liberta' oraria: quella della versione della ditta, o del servizio della versione del committente (o del suo profilo).
                if (ov->company) {
                    cv.freedom = ov->company->freedom;
                    cv.agree_threshold_min = ov->company->agree_threshold_min;
                } else if (const kzero::Service* sv = idx.service(ov->service)) {
                    cv.freedom = sv->freedom;
                    cv.agree_threshold_min = sv->agree_threshold_min;
                } else if (const kzero::CardProfile* pr = idx.card_profile(o->profile.code)) {
                    cv.freedom = pr->freedom;
                    cv.agree_threshold_min = pr->agree_threshold_min;
                }
                // Un mezzo che non va bene per la ditta (di un'altra azienda) non si copia: l'uscita lo dice.
                if (v.card.vehicle && v.card.vehicle->code) {
                    const kzero::Vehicle* m = idx.vehicle(*v.card.vehicle->code);
                    if (!m || !kzero::company_vehicle_allowed(*m, ct->company.code, v.card, idx)) {
                        u.cosa.push_back("mezzo non copiato: " + *v.card.vehicle->code + " non e' dell'azienda del contratto");
                        v.card.vehicle.reset();
                    }
                }
                kzero::CompanyCardCopy cp;
                cp.from_client = !o->company();
                cp.card = o->code;
                if (!o->company()) cp.id = o->id;
                cp.version = ov->number;
                cp.mark = segno;
                cp.user = par.utente;
                s.copied = cp;
                if (!o->company())
                    u.suggerimento = "copiata dalla scheda del committente " + o->code + " (versione " + std::to_string(ov->number) +
                                     "): se deve prenderne il posto, kzero lega-scheda-ditta --scheda " + s.code + " --committente " + o->code +
                                     ". Senza legame e' un giro in piu'. Il programma non lega mai da solo.";
            }
            const kzero::ServiceCard* copiata = par.copia.empty() ? nullptr : scheda_qualsiasi(p, par.copia);
            const NelRifiuto vista{par.copia.empty() || in.disabled_set,
                                   copiata && !copiata->company() ? "kzero posti-liberi --scheda " + copiata->code : std::string(), false};
            const kzero::CompanyCardApply a = kzero::apply_company_card_lines(v.card, cv, s.name, in, par.copia.empty(), ct->company.code, idx);
            if (a.refusal != kzero::CompanyCardApply::Refusal::None && a.refusal != kzero::CompanyCardApply::Refusal::NothingChanged) rifiuto(a, v.card, vista);
            if (a.refusal == kzero::CompanyCardApply::Refusal::NothingChanged) {
                // La copia senza modifiche: la scheda deve tornare lo stesso.
                const kzero::CompanyCardFault f = kzero::company_card_prepare(v.card, idx);
                if (f.kind != kzero::CompanyCardFault::Kind::None) {
                    kzero::CompanyCardApply x;
                    x.refusal = kzero::CompanyCardApply::Refusal::Content;
                    x.fault = f;
                    rifiuto(x, v.card, vista);
                }
            } else {
                for (const std::string& w : a.what) u.cosa.push_back(w);
            }
            v.company = cv;
            s.versions.push_back(v);
            st.ultimo += 1;
            st.schede.push_back(s);
            u.scheda = s.code;
            u.versione = 1;
            u.stato_dopo = "bozza";
            c.nota = "scheda della ditta nuova: " + s.code;
            break;
        }
        case Azione::Cambia: {
            kzero::ServiceCard& s = la_scheda();
            const kzero::CompanyCardLines in = kzero::parse_company_card_lines(righe, kzero::CompanyLinesMode::Card);
            if (in.fault != kzero::CompanyLinesFault::None) errore_righe(in);
            const NelRifiuto vista{in.disabled_set || si_vede(accesso::classi_chieste(par), Protetto::Particolare), std::string(), true};
            kzero::CardVersion* aperta = nullptr;
            for (kzero::CardVersion& v : s.versions)
                if (v.company && (v.company->state() == kzero::CompanyCardState::Draft || v.company->state() == kzero::CompanyCardState::Sent))
                    aperta = &v;
            if (aperta && aperta->company->state() == kzero::CompanyCardState::Sent)
                non_ammesso(Errore::SchedaDittaNonAmmessa,
                            "la versione " + std::to_string(aperta->number) + " della scheda " + s.code + " e' mandata: il suo contenuto e' quello che il "
                            "committente ha visto e non si cambia. Per cambiarla: prima kzero stato-scheda-ditta --stato ritirata, poi kzero "
                            "cambia-scheda-ditta (si apre una versione nuova della stessa scheda)");
            if (aperta) {
                if (par.versione > 0 && par.versione != aperta->number)
                    non_ammesso(Errore::SchedaDittaNonAmmessa, "la versione " + std::to_string(aperta->number) +
                                                                   " e' in bozza: si cambia quella (--versione serve solo ad aprire una versione nuova)");
                const kzero::CompanyCardApply a =
                    kzero::apply_company_card_lines(aperta->card, *aperta->company, s.name, in, false, azienda_di(s.contract.code), idx);
                if (a.refusal != kzero::CompanyCardApply::Refusal::None) rifiuto(a, aperta->card, vista);
                aperta->company->edits.push_back(kzero::CompanyCardEdit{segno, par.utente, a.what, {}});
                u.cosa = a.what;
                u.versione = aperta->number;
                u.stato_prima = u.stato_dopo = "bozza";
            } else {
                // Una versione nuova della stessa scheda (correzione 2 dell'arbitro): copia dell'ultima versione (anche respinta o ritirata)
                // o di --versione; una versione aperta alla volta.
                const kzero::CardVersion* base = nullptr;
                for (const kzero::CardVersion& v : s.versions)
                    if (par.versione > 0 ? v.number == par.versione : (!base || v.number > base->number)) base = &v;
                if (!base) non_ammesso(Errore::SchedaDittaNonAmmessa, "la scheda " + s.code + " non ha la versione " + std::to_string(par.versione));
                const int da = base->number;   // base punta dentro s.versions: dopo il push_back non vale piu'
                int numero = ultima_versione(s);
                for (const kzero::RemovedCardVersions& t : st.tolte)
                    if (t.card == s.code)
                        for (int n : t.versions) numero = std::max(numero, n);
                kzero::CardVersion v;
                v.number = numero + 1;
                v.valid = kzero::DateRange{1, 0};
                v.card = base->card;
                kzero::CompanyVersion cv;
                cv.freedom = base->company->freedom;
                cv.agree_threshold_min = base->company->agree_threshold_min;
                cv.from_version = base->number;
                cv.states.push_back(kzero::CompanyCardStateEntry{kzero::CompanyCardState::Draft, segno, par.utente, {}, {}, std::nullopt, {}});
                const kzero::CompanyCardApply a = kzero::apply_company_card_lines(v.card, cv, s.name, in, false, azienda_di(s.contract.code), idx);
                if (a.refusal != kzero::CompanyCardApply::Refusal::None && a.refusal != kzero::CompanyCardApply::Refusal::NothingChanged) rifiuto(a, v.card, vista);
                if (!a.what.empty()) cv.edits.push_back(kzero::CompanyCardEdit{segno, par.utente, a.what, {}});
                u.cosa = a.what;
                v.company = cv;
                s.versions.push_back(v);
                u.versione = v.number;
                u.da_versione = da;
                u.stato_prima = "";
                u.stato_dopo = "bozza";
            }
            u.scheda = s.code;
            c.nota = "scheda della ditta cambiata: " + s.code + ", versione " + std::to_string(u.versione);
            break;
        }
        case Azione::Stato:
        case Azione::StatoTolto: {
            kzero::ServiceCard& s = la_scheda();
            u.scheda = s.code;
            if (azione == Azione::StatoTolto) {
                kzero::CardVersion& v = s.versions.back();
                kzero::CompanyVersion& cv = *v.company;
                if (cv.states.size() < 2)
                    non_ammesso(Errore::StatoSchedaNonAmmesso, "la versione " + std::to_string(v.number) + " e' in bozza: non c'e' uno stato da togliere "
                                                               "(una versione scritta per errore si toglie con kzero togli-scheda-ditta)");
                u.stato_prima = nome_stato(cv.state());
                if (cv.state() == kzero::CompanyCardState::Accepted && kzero::company_version_counts_somewhere(v)) {
                    if (!v.removed.empty())
                        non_ammesso(Errore::StatoSchedaNonAmmesso, "l'accettazione della versione " + std::to_string(v.number) + " ha tolto dai conti "
                                                                   "altre versioni: non si possono rimettere (si toglie solo tutta la scheda, kzero "
                                                                   "togli-scheda-ditta --tutte)");
                    const std::string usata = corsa_usata(p, v.trip);
                    if (!usata.empty())
                        non_ammesso(Errore::StatoSchedaNonAmmesso, "la corsa " + v.trip + " della versione e' usata da " + usata +
                                                                   " (un turno o un blocco): prima toglierla da li'");
                    st.elementi_via.push_back(v);
                    // La versione di prima riprende la sua fine.
                    for (kzero::CardVersion& w : s.versions)
                        if (&w != &v && kzero::company_version_counts_somewhere(w) && v.previous_end && w.valid.to + 1 == v.valid.from) {
                            w.valid.to = *v.previous_end;
                            st.calendari_rifatti.push_back({s.code, w.number});
                        }
                    v.valid = kzero::DateRange{1, 0};
                    v.previous_end.reset();
                    v.service.clear();
                    v.group.clear();
                    v.trip.clear();
                    v.calendar.clear();
                }
                cv.states.pop_back();
                u.versione = v.number;
                u.stato_dopo = nome_stato(cv.state());
                c.nota = "stato tolto: " + s.code + ", versione " + std::to_string(v.number);
                break;
            }
            const std::optional<kzero::CompanyCardState> nuovo = stato_da(par.stato);
            if (par.stato.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --stato: mandata, accettata, respinta o ritirata (oppure --togli).");
            if (!nuovo || *nuovo == kzero::CompanyCardState::Draft)
                throw ErroreKZero(Errore::ValoreNonAmmesso, "--stato e' uno di questi: mandata, accettata, respinta, ritirata.");
            kzero::CardVersion* aperta = nullptr;
            for (kzero::CardVersion& v : s.versions)
                if (v.company && (v.company->state() == kzero::CompanyCardState::Draft || v.company->state() == kzero::CompanyCardState::Sent))
                    aperta = &v;
            if (!aperta)
                non_ammesso(Errore::StatoSchedaNonAmmesso, "la scheda " + s.code + " non ha una versione aperta (in bozza o mandata): l'ultima e' " +
                                                               nome_stato(s.versions.back().company->state()) +
                                                               ". Per proporre di nuovo: kzero cambia-scheda-ditta (si apre una versione nuova)");
            kzero::CompanyVersion& cv = *aperta->company;
            u.versione = aperta->number;
            u.stato_prima = nome_stato(cv.state());
            if (!kzero::company_transition_allowed(cv.state(), *nuovo))
                non_ammesso(Errore::StatoSchedaNonAmmesso, std::string("da ") + nome_stato(cv.state()) + " non si passa a " + nome_stato(*nuovo) +
                                                               " (bozza -> mandata, accettata, ritirata; mandata -> accettata, respinta, ritirata)");
            if (*par.data_sblocco < cv.states.back().mark.date)
                non_ammesso(Errore::StatoSchedaNonAmmesso, "la data " + kzero::text_from_day(*par.data_sblocco) + " e' prima di quella dello stato di "
                                                           "prima (" + kzero::text_from_day(cv.states.back().mark.date) + ")");
            const kzero::CompanyCardLines in = kzero::parse_company_card_lines(righe, kzero::CompanyLinesMode::State);
            if (in.fault != kzero::CompanyLinesFault::None) errore_righe(in);
            if (in.to_whom && *nuovo != kzero::CompanyCardState::Sent)
                non_ammesso(Errore::StatoSchedaNonAmmesso, "\"a chi\" si scrive solo con lo stato mandata");
            if (in.how && *nuovo == kzero::CompanyCardState::Withdrawn)
                non_ammesso(Errore::StatoSchedaNonAmmesso, "con lo stato ritirata non si scrive \"come\" (il riferimento dice perche')");
            if (par.dal && *nuovo != kzero::CompanyCardState::Accepted)
                non_ammesso(Errore::StatoSchedaNonAmmesso, "--dal si scrive solo con lo stato accettata (da quando vale)");
            kzero::CompanyCardStateEntry e{*nuovo, segno, par.utente, in.how.value_or(""), in.to_whom.value_or(""), std::nullopt, {}};
            if (*nuovo == kzero::CompanyCardState::Accepted) {
                if (!par.dal) non_ammesso(Errore::StatoSchedaNonAmmesso, "accettata vuole --dal (da quando vale)");
                const kzero::Day dal = *par.dal;
                const kzero::Card& k = aperta->card;
                if (dal < k.from || dal > k.to)
                    non_ammesso(Errore::StatoSchedaNonAmmesso, "il giorno da cui vale (" + kzero::text_from_day(dal) + ") e' fuori dal periodo della "
                                                               "scheda (" + kzero::text_from_day(k.from) + " - " + kzero::text_from_day(k.to) + ")");
                // Una versione senza giorni di servizio non si accetta; la versione di prima accorciata senza giorni nemmeno.
                const auto giorni = [&](const kzero::Card& kk, kzero::DateRange r) {
                    const kzero::Calendar cal = kzero::card_calendar(kk, "PROVA", r);
                    int n = 0;
                    for (kzero::Day d = r.from; d <= r.to; ++d) n += kzero::calendar_active(cal, d, idx) ? 1 : 0;
                    return n;
                };
                if (giorni(k, {dal, k.to}) == 0)
                    non_ammesso(Errore::StatoSchedaNonAmmesso, "la versione non avrebbe nessun giorno di servizio dal " + kzero::text_from_day(dal));
                e.valid_from = dal;
                std::set<kzero::Code> usati = kzero::all_codes(p, true);
                for (const kzero::ServiceCard& x : p.service_cards)
                    for (const kzero::CardVersion& w : x.versions)
                        for (const kzero::Code& cc : {w.service, w.group, w.trip, w.calendar})
                            if (!cc.empty()) usati.insert(cc);
                // Le versioni accettate di prima: quella che vale il giorno prima finisce il giorno prima, quelle da dal in poi si tolgono.
                for (kzero::CardVersion& w : s.versions) {
                    if (&w == aperta || !kzero::company_version_counts_somewhere(w)) continue;
                    if (w.valid.from >= dal) {
                        const std::string usata = corsa_usata(p, w.trip);
                        if (!usata.empty())
                            non_ammesso(Errore::StatoSchedaNonAmmesso, "la versione " + std::to_string(w.number) + " si toglierebbe dai conti, ma la "
                                                                       "sua corsa " + w.trip + " e' usata da " + usata + " (un turno o un blocco)");
                        st.elementi_via.push_back(w);
                        w.valid = kzero::DateRange{1, 0};
                        w.company->replaced_by = aperta->number;
                        w.service.clear();
                        w.group.clear();
                        w.trip.clear();
                        w.calendar.clear();
                        aperta->removed.push_back(w.number);
                        u.tolte.push_back(w.number);
                    } else if (w.valid.to >= dal) {
                        if (giorni(w.card, {w.valid.from, dal - 1}) == 0)
                            non_ammesso(Errore::StatoSchedaNonAmmesso, "la versione " + std::to_string(w.number) + ", accorciata al giorno prima, "
                                                                       "resterebbe senza giorni di servizio");
                        aperta->previous_end = w.valid.to;
                        w.valid.to = dal - 1;
                        st.calendari_rifatti.push_back({s.code, w.number});
                    }
                }
                aperta->valid = kzero::DateRange{dal, k.to};
                codici_elementi(*aperta, s, usati);
                st.elementi_nuovi.push_back({s.code, aperta->number});
                // I legami: l'accettazione e' la scelta esplicita, con le versioni del committente di oggi.
                for (kzero::CompanyCardLink& l : s.links)
                    if (const kzero::ServiceCard* cc = scheda_committente(p, l.card_id)) l.known = ultima_versione(*cc);
                u.conta = aperta->valid;
                // D1: le giornate prima della data della decisione che cambiano.
                if (dal < *par.data_sblocco) u.giornate_prima = giorni(k, {dal, std::min(*par.data_sblocco - 1, k.to)});
                // D5: i limiti per servizio che valgono attraverso il legame.
            }
            cv.states.push_back(e);
            u.stato_dopo = nome_stato(*nuovo);
            c.nota = std::string("stato della scheda della ditta: ") + s.code + ", versione " + std::to_string(aperta->number) + ", " + nome_stato(*nuovo);
            break;
        }
        case Azione::Lega:
        case Azione::LegameTolto: {
            kzero::ServiceCard& s = la_scheda();
            u.scheda = s.code;
            const kzero::ServiceCard* cc = scheda_committente(p, par.committente);
            if (!cc) {
                if (scheda_qualsiasi(p, par.committente))
                    non_ammesso(Errore::LegameNonAmmesso, "'" + par.committente + "' e' una scheda della ditta: il legame e' solo con una scheda del committente");
                throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda del committente '" + par.committente + "' non c'e' nel registro (codice o ID).");
            }
            u.confrontata = cc->code;
            bool accettata = false;
            for (const kzero::CardVersion& v : s.versions) accettata = accettata || kzero::company_version_counts_somewhere(v);
            if (azione == Azione::LegameTolto) {
                auto it = std::find_if(s.links.begin(), s.links.end(), [&](const kzero::CompanyCardLink& l) { return l.card_id == cc->id && !l.to; });
                if (it == s.links.end()) non_ammesso(Errore::LegameNonAmmesso, "la scheda " + s.code + " non ha un legame aperto con " + cc->code);
                if (accettata) {
                    if (!par.dal) non_ammesso(Errore::LegameNonAmmesso, "la scheda " + s.code + " e' accettata: --dal dice da quando non ne prende piu' il posto");
                    if (it->from && *par.dal <= *it->from) s.links.erase(it);
                    else it->to = *par.dal - 1;
                } else {
                    s.links.erase(it);
                }
                c.nota = "legame tolto: " + s.code + " - " + cc->code;
                break;
            }
            const kzero::Contract* ct = idx.contract(s.contract.code);
            const kzero::Contract* ctc = idx.contract(cc->contract.code);
            if (cc->client.code != s.client.code)
                non_ammesso(Errore::LegameNonAmmesso, "la scheda " + cc->code + " e' di un altro committente (" + cc->client.code + ")");
            if (!ct || !ctc || ct->company.code != ctc->company.code)
                non_ammesso(Errore::LegameNonAmmesso, "la scheda " + cc->code + " e' di un'altra azienda (il suo contratto e' " + cc->contract.code + ")");
            if (cc->versions.empty() || s.versions.empty() || cc->versions.back().card.direction != s.versions.back().card.direction)
                non_ammesso(Errore::LegameNonAmmesso, "la scheda " + cc->code + " e' dell'altro verso");
            if (std::any_of(s.links.begin(), s.links.end(), [&](const kzero::CompanyCardLink& l) { return l.card_id == cc->id && !l.to; }))
                non_ammesso(Errore::LegameNonAmmesso, "la scheda " + s.code + " ha gia' il legame con " + cc->code);
            kzero::CompanyCardLink l;
            l.card_id = cc->id;
            l.known = ultima_versione(*cc);
            l.mark = segno;
            l.user = par.utente;
            if (accettata) {
                if (!par.dal)
                    non_ammesso(Errore::LegameNonAmmesso, "la scheda " + s.code + " e' gia' accettata: --dal dice da quando prende il posto di " + cc->code);
                l.from = *par.dal;
            } else if (par.dal) {
                non_ammesso(Errore::LegameNonAmmesso, "la scheda " + s.code + " non e' accettata: il legame vale da quando lo sara' (senza --dal)");
            }
            s.links.push_back(l);
            // Le differenze tra la proposta (l'ultima versione) e la scheda del committente (la versione in vigore il giorno --dal, o l'ultima).
            const kzero::CardVersion* cv = par.dal ? kzero::card_version_on(*cc, *par.dal) : nullptr;
            if (!cv) cv = &cc->versions.back();
            u.differenze = differenze(cv->card, s.versions.back().card);
            u.versione = s.versions.back().number;
            c.nota = "legame scritto: " + s.code + " - " + cc->code;
            break;
        }
        case Azione::QualeVale: {
            kzero::ServiceCard& s = la_scheda();
            u.scheda = s.code;
            const kzero::ServiceCard* cc = scheda_committente(p, par.committente);
            if (!cc) throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda del committente '" + par.committente + "' non c'e' nel registro (codice o ID).");
            u.confrontata = cc->code;
            if (!std::any_of(s.links.begin(), s.links.end(), [&](const kzero::CompanyCardLink& l) { return l.card_id == cc->id; }))
                non_ammesso(Errore::LegameNonAmmesso, "la scheda " + s.code + " non ha il legame con " + cc->code);
            const kzero::CompanyCardLines in = kzero::parse_company_card_lines(righe, kzero::CompanyLinesMode::Which);
            if (in.fault != kzero::CompanyLinesFault::None) errore_righe(in);
            if (!in.which_company) non_ammesso(Errore::LegameNonAmmesso, "manca \"vale: ditta\" o \"vale: committente\" sull'ingresso");
            // Si sceglie solo dove c'e' da decidere (K-CTR-201): giorni in conflitto dal giorno --dal in poi.
            const kzero::CardCounting conti(p);
            bool da_decidere = false;
            for (const kzero::CardConflict& x : conti.conflicts())
                da_decidere = da_decidere || (x.variant == 0 && x.company->code == s.code && x.client->code == cc->code && x.range.to >= *par.dal);
            if (!da_decidere)
                non_ammesso(Errore::LegameNonAmmesso, "tra " + s.code + " e " + cc->code + " non c'e' niente da decidere dal " + kzero::text_from_day(*par.dal) +
                                                      " (nessuna versione della scheda del committente letta dopo l'ultima scelta in quei giorni)");
            for (const kzero::CompanyCardWhich& w : s.which)
                if (w.card_id == cc->id && w.from == *par.dal)
                    non_ammesso(Errore::LegameNonAmmesso, "c'e' gia' una scelta che comincia il " + kzero::text_from_day(*par.dal));
            kzero::CompanyCardWhich w;
            w.card_id = cc->id;
            w.from = *par.dal;
            w.company = *in.which_company;
            w.known = ultima_versione(*cc);
            w.mark = segno;
            w.user = par.utente;
            s.which.push_back(w);
            u.stato_dopo = *in.which_company ? "vale la ditta" : "vale il committente";
            c.nota = "scelta: " + s.code + " - " + cc->code;
            break;
        }
        case Azione::Togli: {
            kzero::ServiceCard& s = la_scheda();
            u.scheda = s.code;
            std::vector<kzero::CardVersion*> via;
            if (par.tutte) {
                for (kzero::CardVersion& v : s.versions) via.push_back(&v);
            } else {
                via.push_back(&s.versions.back());
                if (!s.versions.back().removed.empty())
                    non_ammesso(Errore::SchedaDittaNonAmmessa, "l'ultima versione ha tolto dai conti altre versioni: non si possono rimettere (si toglie "
                                                               "solo tutta la scheda, --tutte)");
            }
            if (via.size() == s.versions.size())   // K-048
                if (const std::string n = preavvisi::chi_nomina(p, {s.code}); !n.empty()) non_ammesso(Errore::SchedaDittaNonAmmessa, "la scheda " + n);
            kzero::RemovedCardVersions r;
            r.card = s.code;
            r.id = s.code;
            r.reference = par.riferimento;
            r.date = *par.data_sblocco;
            for (kzero::CardVersion* v : via) {
                const std::string usata = corsa_usata(p, v->trip);
                if (!usata.empty())
                    non_ammesso(Errore::SchedaDittaNonAmmessa, "la corsa " + v->trip + " della versione " + std::to_string(v->number) + " e' usata da " +
                                                               usata + " (un turno o un blocco): prima toglierla da li'");
                if (!v->service.empty()) st.elementi_via.push_back(*v);
                r.versions.push_back(v->number);
            }
            if (!par.tutte) {
                kzero::CardVersion& v = s.versions.back();
                if (kzero::company_version_counts_somewhere(v) && v.previous_end)
                    for (kzero::CardVersion& w : s.versions)
                        if (&w != &v && kzero::company_version_counts_somewhere(w) && w.valid.to + 1 == v.valid.from) {
                            w.valid.to = *v.previous_end;
                            st.calendari_rifatti.push_back({s.code, w.number});
                        }
                u.versione = v.number;
                s.versions.pop_back();
            } else {
                s.versions.clear();
            }
            st.tolte.push_back(r);
            u.tolte = r.versions;
            if (s.versions.empty()) {
                u.scheda_via = true;
                st.schede.erase(std::find_if(st.schede.begin(), st.schede.end(), [&](const kzero::ServiceCard& x) { return x.code == r.card; }));
            }
            c.nota = "scheda della ditta tolta: " + r.card;
            break;
        }
    }
    c.nuova = pacchetto_nuovo(vecchia, st);
    escono_dai_conti(c.vecchia, c.nuova, u);
    // D5: i limiti per servizio del committente che valgono per la scheda attraverso il legame (l'uscita dice sempre da dove vengono).
    if (const kzero::ServiceCard* s = scheda_qualsiasi(c.nuova.pacchetto, u.scheda); s && s->company() && !s->versions.empty()) {
        const kzero::Index nidx(c.nuova.pacchetto);
        const kzero::CardServiceNumber n = kzero::card_service_number_of(c.nuova.pacchetto, *s, s->versions.back(), nidx);
        if (n.via_link)
            for (const kzero::SeatLimit& l : c.nuova.pacchetto.seat_limits)
                if (l.level == kzero::SeatLimitLevel::Service && l.client.code == s->client.code && l.service_number == n.number)
                    u.limiti.push_back(std::to_string(l.seats) + " posti dal " + kzero::text_from_day(l.from) + ": dal servizio " + n.number +
                                       " del committente " + l.client.code + ", attraverso il legame");
    }
    return c;
}

// --- L'uscita dei comandi che scrivono -------------------------------------------------------------------------------------------

Json differenze_json(const std::vector<Differenza>& v, bool particolari) {
    Json out = Json::array();
    bool riservato = false;
    for (const Differenza& d : v) {
        if (d.particolare && !particolari) {
            riservato = true;
            continue;
        }
        out.push_back({{"cosa", d.cosa}, {"prima", d.prima}, {"dopo", d.dopo}});
    }
    if (riservato) out.push_back({{"cosa", "dati_particolari"}, {"prima", "riservato"}, {"dopo", "riservato"}});
    return out;
}
std::string differenze_testo(const std::vector<Differenza>& v, bool particolari, const std::string& rientro) {
    std::string t;
    bool riservato = false;
    for (const Differenza& d : v) {
        if (d.particolare && !particolari) {
            riservato = true;
            continue;
        }
        t += rientro + d.cosa + ": " + (d.prima.empty() ? "-" : d.prima) + " -> " + (d.dopo.empty() ? "-" : d.dopo) + "\n";
    }
    if (riservato) t += rientro + "dati particolari: cambiano (riservato: --includi-dati-particolari)\n";
    if (t.empty()) t = rientro + "nessuna differenza\n";
    return t;
}

Risultato uscita(const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto, const cassaforte::Riepilogo& r,
                 std::size_t voci, const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Visibilita v{par.includi_dati_personali, par.includi_dati_particolari};
    const Uscita& u = c.u;
    // Gli avvisi delle schede della ditta e dei posti, sulla scheda toccata e sulle schede del committente che escono o tornano.
    std::set<kzero::Code> schede{u.scheda};
    if (!u.confrontata.empty()) schede.insert(u.confrontata);
    for (const Uscita::Fuori& f : u.escono) schede.insert(f.scheda);
    std::vector<kzero::Problem> tutti;
    const kzero::Index idx(c.nuova.pacchetto);
    kzero::check_company_cards(c.nuova.pacchetto, idx, tutti);
    kzero::check_seats(c.nuova.pacchetto, idx, tutti);
    tutti = kzero::group_by_days(std::move(tutti));
    const Presentatore pr(&c.nuova.pacchetto, &c.nuova.versioni, v);
    struct Problema {
        std::string codice, livello, messaggio;
    };
    std::vector<kzero::Problem> suoi;
    for (kzero::Problem& p : tutti) {
        bool suo = false;
        for (const kzero::Param& x : p.params) suo = suo || ((x.name == "scheda" || x.name == "committente") && schede.count(x.text));
        if (suo) suoi.push_back(std::move(p));
    }
    // K-043: la regola di kzero controlla (problemi_mostrati.hpp), con i controlli di check_company_cards e di check_seats.
    const ProblemiMostrati f =
        problemi_mostrati(suoi, controlli_di(kzero::kCompanyCardChecks, kzero::kSeatsReportChecks, kzero::kGiriDataChecks), c.nuova, v);
    std::vector<Problema> problemi;
    for (const std::size_t i : f.mostrati) {
        const DefinizioneControllo& d = definizione_controllo(suoi[i].check);
        problemi.push_back({d.codice, nome_livello(d.livello), pr.messaggio(suoi[i])});
    }
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["azione"] = nome_azione(u.azione);
        j["scritto"] = scritto;
        j["riferimento"] = par.riferimento;
        j["data"] = par.data_sblocco ? Json(kzero::text_from_day(*par.data_sblocco)) : Json(nullptr);
        j["scheda"] = u.scheda;
        j["versione"] = u.versione ? Json(u.versione) : Json(nullptr);
        j["da_versione"] = u.da_versione ? Json(u.da_versione) : Json(nullptr);
        j["stato_prima"] = u.stato_prima.empty() ? Json(nullptr) : Json(u.stato_prima);
        j["stato_dopo"] = u.stato_dopo.empty() ? Json(nullptr) : Json(u.stato_dopo);
        j["cosa_cambia"] = u.cosa;
        j["conta"] = u.conta ? Json{{"dal", kzero::text_from_day(u.conta->from)}, {"al", kzero::text_from_day(u.conta->to)}} : Json(nullptr);
        j["giornate_prima_della_data"] = u.giornate_prima;
        Json ej = Json::array();
        for (const Uscita::Fuori& f : u.escono)
            ej.push_back({{"scheda", f.scheda}, {"dal", kzero::text_from_day(f.periodo.from)}, {"al", kzero::text_from_day(f.periodo.to)},
                          {"conta", f.torna}});
        j["schede_del_committente"] = ej;
        j["utenti_da_spostare"] = u.utenti_da_spostare;
        j["tolte"] = u.tolte;
        j["scheda_tolta"] = u.scheda_via;
        j["confrontata"] = u.confrontata.empty() ? Json(nullptr) : Json(u.confrontata);
        j["differenze"] = differenze_json(u.differenze, v.particolari);
        j["limiti"] = u.limiti;
        j["suggerimento"] = u.suggerimento.empty() ? Json(nullptr) : Json(u.suggerimento);
        Json pj = Json::array();
        for (const Problema& p : problemi) pj.push_back({{"codice", p.codice}, {"livello", p.livello}, {"messaggio", p.messaggio}});
        j["problemi"] = pj;
        j["problemi_riservati"] = problemi_riservati_json(f.errori_riservati, f.avvisi_riservati);
        j["non_verificato"] = non_verificato_json(f.non_verificati);
        Json av = Json::array();
        for (const accesso::AvvisoMostrato& a : avvisi) av.push_back({{"codice", a.codice.empty() ? Json(nullptr) : Json(a.codice)}, {"messaggio", a.messaggio}});
        j["avvisi"] = av;
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t = scritto ? "" : "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    const std::string ver = u.versione ? ", versione " + std::to_string(u.versione) : std::string();
    switch (u.azione) {
        case Azione::Nuova: t += "Scheda della ditta nuova: " + u.scheda + ver + ", in bozza (non conta nei conti finche' non e' accettata).\n"; break;
        case Azione::Cambia:
            t += "Scheda della ditta " + u.scheda + ver +
                 (u.da_versione ? ": versione nuova, in bozza, copia della versione " + std::to_string(u.da_versione) + "."
                                : ", in bozza: cambiata.") +
                 "\n";
            break;
        case Azione::Stato: t += "Scheda della ditta " + u.scheda + ver + ": da " + u.stato_prima + " a " + u.stato_dopo + ".\n"; break;
        case Azione::StatoTolto: t += "Scheda della ditta " + u.scheda + ver + ": tolto lo stato " + u.stato_prima + " (ora " + u.stato_dopo + ").\n"; break;
        case Azione::Lega:
            t += "Legame scritto: la scheda della ditta " + u.scheda + " prende il posto della scheda del committente " + u.confrontata +
                 " (da quando la scheda della ditta conta; la scheda del committente non cambia mai).\n";
            break;
        case Azione::LegameTolto: t += "Legame tolto: " + u.scheda + " non prende piu' il posto di " + u.confrontata + ".\n"; break;
        case Azione::QualeVale: t += "Scelta scritta tra " + u.scheda + " e " + u.confrontata + ": " + u.stato_dopo + ".\n"; break;
        case Azione::Togli: {
            std::string n;
            for (int x : u.tolte) n += (n.empty() ? "" : ", ") + std::to_string(x);
            t += "Scheda della ditta " + u.scheda + ": tolte le versioni " + n + (u.scheda_via ? " (la scheda non c'e' piu'; il codice non si da' piu')" : "") + ".\n";
            break;
        }
    }
    if (!u.cosa.empty()) {
        std::string n;
        for (const std::string& x : u.cosa) n += (n.empty() ? "" : ", ") + x;
        t += "Cosa cambia: " + n + ".\n";
    }
    if (u.conta) t += "Conta nei conti dal " + kzero::text_from_day(u.conta->from) + " al " + kzero::text_from_day(u.conta->to) + ".\n";
    if (!u.tolte.empty() && u.azione == Azione::Stato) {
        std::string n;
        for (int x : u.tolte) n += (n.empty() ? "" : ", ") + std::to_string(x);
        t += "Versioni accettate che escono dai conti (cominciavano dal giorno da cui vale in poi): " + n + ".\n";
    }
    if (u.giornate_prima > 0)
        t += "Vale da prima della data della decisione: cambiano " + std::to_string(u.giornate_prima) +
             (u.giornate_prima == 1 ? " giornata" : " giornate") + " prima del " + kzero::text_from_day(*par.data_sblocco) + ".\n";
    for (const Uscita::Fuori& f : u.escono)
        t += (f.torna ? "Torna nei conti la scheda del committente " : "Esce dai conti la scheda del committente ") + f.scheda + " dal " +
             kzero::text_from_day(f.periodo.from) + " al " + kzero::text_from_day(f.periodo.to) +
             (f.torna ? ".\n" : " (prende il suo posto " + u.scheda + "; la scheda del committente non cambia).\n");
    if (!u.utenti_da_spostare.empty()) {
        std::string n;
        for (const kzero::Code& x : u.utenti_da_spostare) n += (n.empty() ? "" : ", ") + x;
        t += std::to_string(u.utenti_da_spostare.size()) + (u.utenti_da_spostare.size() == 1 ? " utente ha" : " utenti hanno") +
             " il punto sulle schede che escono dai conti, in quei giorni: " + n + ". Il programma non li sposta (kzero proponi-punti, poi kzero "
             "conferma-punti o kzero assegna-punto).\n";
    }
    if (!u.differenze.empty() || u.azione == Azione::Lega)
        t += "Differenze tra la scheda del committente " + u.confrontata + " e la scheda della ditta " + u.scheda + ":\n" +
             differenze_testo(u.differenze, v.particolari, "  ");
    for (const std::string& l : u.limiti) t += "Limite dei posti: " + l + ".\n";
    if (!u.suggerimento.empty()) t += "Suggerimento: " + u.suggerimento + "\n";
    for (const Problema& p : problemi) t += (p.livello == "errore" ? "Errore " : "Avviso ") + p.codice + ": " + p.messaggio + "\n";
    t += riga_problemi_riservati(f.errori_riservati, f.avvisi_riservati);
    t += righe_non_verificati(f.non_verificati, false);
    t += "Cassaforte " + r.id + ", chiusura numero " + std::to_string(r.generazione) + "; registro degli accessi: " + std::to_string(voci) +
         (voci == 1 ? " voce.\n" : " voci.\n");
    for (const accesso::AvvisoMostrato& a : avvisi) t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    return {t, 0};
}

Risultato esegui_scrittura(Azione azione, const DefinizioneComando& comando, const Parametri& par) {
    const fs::path cartella(par.argomenti.at(0));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    if (par.versione < 0) throw ErroreKZero(Errore::ValoreScrittoMale, "--versione e' un numero da 1 in su.");
    if (azione == Azione::QualeVale && !par.dal) throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: da quando vale la scelta.");
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome);
    const auto ingresso = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*ingresso, par.utente);
    cripto::niente_core_dump();
    // I valori dopo la password, prima di aprire la cassaforte.
    std::vector<std::string> righe;
    if (azione == Azione::Nuova || azione == Azione::Cambia)
        righe = righe_dall_ingresso("Scrivi i valori della scheda, una riga per valore (es. \"verso: andata\", \"fermata: 07:00 / F-PRADELLO / "
                                    "sale 8\", \"togli fermata: F-LAGO\"); una riga vuota per finire.\n");
    else if (azione == Azione::Stato)
        righe = righe_dall_ingresso("Scrivi, se servono, \"come: ...\" e \"a chi: ...\" (mandata); una riga vuota per finire.\n");
    else if (azione == Azione::QualeVale)
        righe = righe_dall_ingresso("Scrivi \"vale: ditta\" o \"vale: committente\"; una riga vuota per finire.\n");
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome,
                                            accesso::classi_chieste(par),
                                            std::string("anteprima delle schede della ditta (") + nome_azione(azione) + ")", accesso::ambiente());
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
    }, accesso::classi_chieste(par));
    return uscita(comando, par, *calcolo, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

// --- L'elenco (kzero schede-ditta) ---------------------------------------------------------------------------------------------

Json stato_json(const kzero::CompanyCardStateEntry& e, const Visibilita& v) {
    Json x = {{"stato", nome_stato(e.state)}, {"data", kzero::text_from_day(e.mark.date)}, {"riferimento", e.mark.reference}, {"utente", e.user},
              {"come", e.how.empty() ? Json(nullptr) : Json(e.how)},
              {"vale_dal", e.valid_from ? Json(kzero::text_from_day(*e.valid_from)) : Json(nullptr)}};
    // "a chi" e' personale: solo con --includi-dati-personali (entro i permessi).
    if (e.state == kzero::CompanyCardState::Sent) x["a_chi"] = v.personali && !e.to_whom.empty() ? Json(e.to_whom) : Json(nullptr);
    return x;
}


Azione azione_di(const DefinizioneComando& c, const Parametri& p) {
    if (c.nome == "nuova-scheda-ditta") return Azione::Nuova;
    if (c.nome == "cambia-scheda-ditta") return Azione::Cambia;
    if (c.nome == "stato-scheda-ditta") return p.togli ? Azione::StatoTolto : Azione::Stato;
    if (c.nome == "lega-scheda-ditta") return p.togli ? Azione::LegameTolto : Azione::Lega;
    if (c.nome == "quale-vale") return Azione::QualeVale;
    return Azione::Togli;
}

}  // namespace

SchedaDittaSu scheda_ditta_su(const DefinizioneComando& comando, const Parametri& par, const Lettura& vecchia, const std::vector<std::string>& righe) {
    const Calcolo c = calcola(azione_di(comando, par), vecchia, par, righe);
    cassaforte::Riepilogo r;
    return {c.nuova, uscita(comando, par, c, true, r, 0, {})};
}

Risultato esegui_nuova_scheda_ditta(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(Azione::Nuova, c, p); }
Risultato esegui_cambia_scheda_ditta(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(Azione::Cambia, c, p); }
Risultato esegui_stato_scheda_ditta(const DefinizioneComando& c, const Parametri& p) {
    return esegui_scrittura(p.togli ? Azione::StatoTolto : Azione::Stato, c, p);
}
Risultato esegui_lega_scheda_ditta(const DefinizioneComando& c, const Parametri& p) {
    return esegui_scrittura(p.togli ? Azione::LegameTolto : Azione::Lega, c, p);
}
Risultato esegui_quale_vale(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(Azione::QualeVale, c, p); }
Risultato esegui_togli_scheda_ditta(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(Azione::Togli, c, p); }

Risultato esegui_schede_ditta(const DefinizioneComando& comando, const Parametri& par) {
    if (!par.stato.empty() && !stato_da(par.stato))
        throw ErroreKZero(Errore::ValoreNonAmmesso, "--stato e' uno di questi: bozza, mandata, accettata, respinta, ritirata.");
    return schede_ditta_su(comando, par, leggi_senza_errori(par, comando.nome, "schede della ditta"));
}

Risultato schede_ditta_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const kzero::CardCounting conti(p);
    std::vector<const kzero::ServiceCard*> schede;
    for (const kzero::ServiceCard& s : p.service_cards) {
        if (!s.company() || (!par.contratto.empty() && s.contract.code != par.contratto)) continue;
        if (!par.stato.empty() && (s.versions.empty() || nome_stato(s.versions.back().company->state()) != par.stato)) continue;
        schede.push_back(&s);
    }
    const auto conta_testo = [&](const kzero::CardVersion& v) -> std::string {
        if (!kzero::company_version_counts_somewhere(v)) return "non conta";
        std::string t = "conta dal " + kzero::text_from_day(v.valid.from) + " al " + kzero::text_from_day(v.valid.to);
        for (const kzero::CardCountGap& g : conti.gaps(v))
            t += "; fuori dal " + kzero::text_from_day(g.range.from) + " al " + kzero::text_from_day(g.range.to) + " (vale " + g.card + ")";
        return t;
    };
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        Json sj = Json::array();
        for (const kzero::ServiceCard* s : schede) {
            Json vj = Json::array();
            for (const kzero::CardVersion& v : s->versions) {
                Json st = Json::array();
                for (const kzero::CompanyCardStateEntry& e : v.company->states) st.push_back(stato_json(e, lc.visibilita));
                Json fuori = Json::array();
                for (const kzero::CardCountGap& g : conti.gaps(v))
                    fuori.push_back({{"dal", kzero::text_from_day(g.range.from)}, {"al", kzero::text_from_day(g.range.to)}, {"vale", g.card}});
                vj.push_back({{"versione", v.number}, {"stato", nome_stato(v.company->state())}, {"stati", st},
                              {"da_versione", v.company->from_version ? Json(v.company->from_version) : Json(nullptr)},
                              {"conta", kzero::company_version_counts_somewhere(v)
                                            ? Json{{"dal", kzero::text_from_day(v.valid.from)}, {"al", kzero::text_from_day(v.valid.to)}}
                                            : Json(nullptr)},
                              {"fuori_dai_conti", fuori}});
            }
            Json lj = Json::array();
            for (const kzero::CompanyCardLink& l : s->links) {
                const kzero::ServiceCard* cc = conti.client_card(l.card_id);
                lj.push_back({{"scheda", cc ? Json(cc->code) : Json(nullptr)}, {"id", l.card_id},
                              {"dal", l.from ? Json(kzero::text_from_day(*l.from)) : Json(nullptr)},
                              {"al", l.to ? Json(kzero::text_from_day(*l.to)) : Json(nullptr)}});
            }
            Json wj = Json::array();
            for (const kzero::CompanyCardWhich& w : s->which) {
                const kzero::ServiceCard* cc = conti.client_card(w.card_id);
                wj.push_back({{"scheda", cc ? Json(cc->code) : Json(w.card_id)}, {"dal", kzero::text_from_day(w.from)},
                              {"vale", w.company ? "ditta" : "committente"}});
            }
            sj.push_back({{"scheda", s->code}, {"nome", s->name.empty() ? Json(nullptr) : Json(s->name)}, {"contratto", s->contract.code},
                          {"committente", s->client.code},
                          {"origine", s->copied ? Json{{"scheda", s->copied->card}, {"versione", s->copied->version},
                                                       {"da", s->copied->from_client ? "committente" : "ditta"}}
                                                : Json(nullptr)},
                          {"legami", lj}, {"scelte", wj}, {"versioni", vj}});
        }
        j["schede"] = sj;
        return {testo_json(j), 0};
    }
    std::string t = "Schede della ditta" + (par.contratto.empty() ? std::string() : ", contratto " + par.contratto) +
                    ". Conta nei conti solo una versione accettata, dal giorno da cui vale.\n";
    if (schede.empty()) t += "Nessuna scheda.\n";
    for (const kzero::ServiceCard* s : schede) {
        t += "Scheda " + s->code + (s->name.empty() ? "" : " (" + s->name + ")") + ", contratto " + s->contract.code + ", committente " +
             s->client.code;
        if (s->copied) t += ", copiata da " + s->copied->card + " (versione " + std::to_string(s->copied->version) + ")";
        t += ".\n";
        for (const kzero::CompanyCardLink& l : s->links) {
            const kzero::ServiceCard* cc = conti.client_card(l.card_id);
            t += "  Prende il posto di " + (cc ? cc->code : "\"" + l.card_id + "\" (non c'e' piu')") +
                 (l.from ? " dal " + kzero::text_from_day(*l.from) : std::string()) + (l.to ? " al " + kzero::text_from_day(*l.to) : std::string()) + ".\n";
        }
        for (const kzero::CompanyCardWhich& w : s->which) {
            const kzero::ServiceCard* cc = conti.client_card(w.card_id);
            t += "  Scelta dal " + kzero::text_from_day(w.from) + ": " + (w.company ? "vale la ditta" : "vale il committente") + " (" +
                 (cc ? cc->code : w.card_id) + ").\n";
        }
        for (const kzero::CardVersion& v : s->versions) {
            std::string storia;
            for (const kzero::CompanyCardStateEntry& e : v.company->states) {
                storia += (storia.empty() ? "" : ", ") + std::string(nome_stato(e.state)) + " il " + kzero::text_from_day(e.mark.date);
                if (e.valid_from) storia += " (vale dal " + kzero::text_from_day(*e.valid_from) + ")";
            }
            t += "  Versione " + std::to_string(v.number) + ": " + nome_stato(v.company->state()) + " (" + storia + "); " + conta_testo(v) + ".\n";
        }
    }
    return {t, 0};
}

// --- Il riepilogo da copiare (kzero riepilogo-scheda) ---------------------------------------------------------------------------

namespace {

// Gli utenti con il punto, come si mostrano: con --includi-dati-personali (entro i permessi); di chi e' legato anche con
// --includi-dati-particolari.
struct UtenteMostrato {
    kzero::Code codice;
    std::optional<std::string> nome, via, scuola;
    std::string tratta;
    std::string nota;   // "ora su <scheda>: non spostato"
};

class Utenti {
public:
    Utenti(const Lettura& l, const Visibilita& v) : idx_(l.pacchetto), legame_(&idx_), v_(v) {}
    UtenteMostrato di(const kzero::Code& c, const std::string& scheda_id) const {
        UtenteMostrato u;
        u.codice = c;
        const kzero::ListUser* lu = idx_.list_user(c);
        if (!lu) return u;
        for (const kzero::UserPoints& up : lu->points)
            for (const kzero::PointEntry& e : up.history)
                for (const kzero::PointRule& r : e.rules)
                    if (r.card_id == scheda_id && u.tratta.empty()) u.tratta = up.leg;
        const kzero::School* sc = idx_.school(lu->school.code);
        if (!v_.personali || (legame_.utente(c) && !v_.particolari)) return u;
        if (!lu->name.empty()) u.nome = lu->name;
        if (lu->home) u.via = lu->home->street + (lu->home->number.empty() ? "" : " " + lu->home->number) +
                               (lu->home->town.empty() ? "" : ", " + lu->home->town);
        u.scuola = sc ? (sc->name.empty() ? sc->code : sc->name) : lu->school.code;
        return u;
    }

private:
    kzero::Index idx_;
    LegameSensibile legame_;
    Visibilita v_;
};

const kzero::CardVersion* versione_scelta(const kzero::ServiceCard& s, int numero, std::optional<kzero::Day> dal) {
    const kzero::CardVersion* out = nullptr;
    for (const kzero::CardVersion& v : s.versions) {
        if (numero > 0) {
            if (v.number == numero) out = &v;
        } else if (!out || v.number > out->number) {
            out = &v;
        }
    }
    if (numero <= 0 && dal && !s.company())
        if (const kzero::CardVersion* v = kzero::card_version_on(s, *dal)) out = v;
    return out;
}

}  // namespace

Risultato esegui_riepilogo_scheda(const DefinizioneComando& comando, const Parametri& par) {
    return riepilogo_scheda_su(comando, par, leggi_senza_errori(par, comando.nome, "riepilogo di una scheda"));
}

Risultato riepilogo_scheda_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    if ((par.dal && !par.al) || (!par.dal && par.al)) throw ErroreKZero(Errore::ParametroObbligatorio, "--dal e --al vanno insieme.");
    if (par.dal && par.al && *par.al < *par.dal) throw ErroreKZero(Errore::ValoreScrittoMale, "--al e' prima di --dal.");
    if (par.versione < 0 || par.versione_confronto < 0) throw ErroreKZero(Errore::ValoreScrittoMale, "Una versione e' un numero da 1 in su.");
    const kzero::ServiceCard* s = scheda_qualsiasi(p, par.scheda);
    if (!s) throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda '" + par.scheda + "' non c'e' (codice o ID, del committente o della ditta).");
    const kzero::CardVersion* v = versione_scelta(*s, par.versione, par.dal);
    if (!v) throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda " + s->code + " non ha la versione " + std::to_string(par.versione) + ".");
    const kzero::Card& k = v->card;
    const bool accettata = !s->company() || kzero::company_version_counts_somewhere(*v);
    // I giorni del riepilogo: il periodo della versione (per una versione non accettata, dal primo giorno del suo periodo: D6), o --dal/--al.
    kzero::DateRange giorni = accettata ? v->valid : kzero::DateRange{k.from, k.to};
    if (par.dal) giorni = kzero::DateRange{std::max(giorni.from, *par.dal), std::min(giorni.to, *par.al)};
    giorni.from = std::max(giorni.from, p.manifest.period.from);
    giorni.to = std::min(giorni.to, p.manifest.period.to);
    // I giri e i posti: per una versione non accettata "come se fosse accettata" (D6), su una copia del pacchetto in memoria (mai scritta).
    kzero::Package simulato = p;
    bool simulazione = false;
    if (!accettata) {
        for (kzero::ServiceCard& x : simulato.service_cards)
            if (x.code == s->code)
                for (kzero::CardVersion& w : x.versions) {
                    if (w.number == v->number) {
                        w.valid = kzero::DateRange{k.from, k.to};
                        // Lo stato accettato solo nella copia in memoria: i conti contano solo le versioni accettate.
                        if (w.company) {
                            w.company->states.push_back(kzero::CompanyCardStateEntry{kzero::CompanyCardState::Accepted, {}, {}, {}, {}, k.from, {}});
                            w.company->replaced_by.reset();
                        }
                        for (kzero::CompanyCardLink& l : x.links) l.known = 1000000;
                    } else {
                        w.valid = kzero::DateRange{1, 0};
                    }
                }
        simulazione = true;
    }
    const kzero::Index sidx(simulato);
    kzero::SeatsReport posti;
    if (giorni.from <= giorni.to) posti = kzero::compute_seats(simulato, sidx, giorni, s->code);
    const kzero::SeatsVersion* sv = nullptr;
    for (const kzero::SeatsVersion& x : posti.versions)
        if (x.card->code == s->code && x.version->number == v->number) sv = &x;
    // Gli utenti con il punto a ogni fermata (K-027): per una versione che conta, dal confronto dei punti; per una versione non accettata e
    // legata (D4 dell'arbitro) quelli con il punto nello stesso luogo sulle schede del committente legate: "ora su ...: non spostati".
    const Utenti utenti(lc.lettura, lc.visibilita);
    std::vector<std::vector<UtenteMostrato>> per_fermata(k.stops.size());
    const kzero::Index idx(p);
    if (giorni.from <= giorni.to) {
        if (accettata) {
            const kzero::PointsComparison pc = kzero::compare_points(p, idx, giorni, s->code);
            std::vector<std::set<kzero::Code>> visti(k.stops.size());
            for (const kzero::ComparedVersion& cv : pc.versions) {
                if (cv.version->number != v->number) continue;
                for (const kzero::ComparedPeriod& pe : cv.periods)
                    for (std::size_t i = 0; i < pe.passages.size() && i < k.stops.size(); ++i) {
                        const kzero::ComparedPassage& q = pe.passages[i];
                        if (q.school) continue;
                        for (const kzero::Code& u : k.direction == kzero::Direction::Outbound ? q.boarding : q.alighting)
                            if (visti[i].insert(u).second) per_fermata[i].push_back(utenti.di(u, s->id));
                    }
            }
        } else if (s->company()) {
            const kzero::CardCounting conti(p);
            for (const kzero::CompanyCardLink& l : s->links) {
                const kzero::ServiceCard* cc = conti.client_card(l.card_id);
                if (!cc) continue;
                const kzero::PointsComparison pc = kzero::compare_points(p, idx, giorni, cc->code);
                for (const kzero::ComparedVersion& cv : pc.versions)
                    for (const kzero::ComparedPeriod& pe : cv.periods)
                        for (std::size_t j = 0; j < pe.passages.size() && j < cv.version->card.stops.size(); ++j) {
                            const kzero::ComparedPassage& q = pe.passages[j];
                            if (q.school) continue;
                            const kzero::Code& luogo = cv.version->card.stops[j].place;
                            // La stessa volta del luogo sulla scheda della ditta, se c'e'; se no la prima.
                            const int volta = kzero::card_occurrence(cv.version->card, j);
                            std::optional<std::size_t> dove;
                            for (std::size_t i = 0; i < k.stops.size() && !dove; ++i)
                                if (k.stops[i].place == luogo && kzero::card_occurrence(k, i) == volta) dove = i;
                            for (std::size_t i = 0; i < k.stops.size() && !dove; ++i)
                                if (k.stops[i].place == luogo) dove = i;
                            for (std::size_t i = dove ? *dove : k.stops.size(); i < k.stops.size(); ++i) {
                                for (const kzero::Code& u : k.direction == kzero::Direction::Outbound ? q.boarding : q.alighting) {
                                    const bool gia = std::any_of(per_fermata[i].begin(), per_fermata[i].end(),
                                                                 [&](const UtenteMostrato& x) { return x.codice == u; });
                                    if (gia) continue;
                                    UtenteMostrato m = utenti.di(u, cc->id);
                                    m.nota = "ora su " + cc->code + ": non spostato";
                                    per_fermata[i].push_back(m);
                                }
                                break;
                            }
                        }
            }
        }
    }
    // Il confronto.
    const kzero::ServiceCard* altra = nullptr;
    const kzero::CardVersion* altra_v = nullptr;
    if (!par.confronta.empty()) {
        altra = scheda_qualsiasi(p, par.confronta);
        if (!altra) throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda da confrontare '" + par.confronta + "' non c'e' (codice o ID).");
        altra_v = versione_scelta(*altra, par.versione_confronto, par.dal);
        if (!altra_v) throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda " + altra->code + " non ha la versione " + std::to_string(par.versione_confronto) + ".");
    }
    const std::vector<Differenza> diff = altra_v ? differenze(altra_v->card, k) : std::vector<Differenza>{};
    // Lo stato e il legame.
    const kzero::CardCounting conti(p);
    std::string stato;
    if (s->company()) {
        stato = nome_stato(v->company->state());
        if (const kzero::CompanyCardStateEntry* e = v->company->entry(kzero::CompanyCardState::Accepted))
            stato += " il " + kzero::text_from_day(e->mark.date) + (e->how.empty() ? "" : " (" + e->how + ")") +
                     (e->valid_from ? ", vale dal " + kzero::text_from_day(*e->valid_from) : "");
        else if (const kzero::CompanyCardStateEntry* m = v->company->entry(kzero::CompanyCardState::Sent))
            stato += " il " + kzero::text_from_day(m->mark.date) + (m->how.empty() ? "" : " (" + m->how + ")");
    } else {
        stato = "scheda del committente, vale dal " + kzero::text_from_day(v->valid.from) + " al " + kzero::text_from_day(v->valid.to);
    }
    std::vector<std::string> legami;
    if (s->company()) {
        for (const kzero::CompanyCardLink& l : s->links) {
            const kzero::ServiceCard* cc = conti.client_card(l.card_id);
            legami.push_back("prende il posto di " + (cc ? cc->code + " (Nr " + cc->versions.back().card.nr + ")" : "\"" + l.card_id + "\""));
        }
    } else {
        for (const kzero::CardCountGap& g : conti.gaps(*v))
            legami.push_back("sostituita dalla scheda della ditta " + g.card + " dal " + kzero::text_from_day(g.range.from) + " al " +
                             kzero::text_from_day(g.range.to));
    }
    for (const kzero::CardConflict& x : conti.conflicts())
        if ((s->company() && x.company == s) || (!s->company() && x.client == s))
            legami.push_back("da decidere dal " + kzero::text_from_day(x.range.from) + " al " + kzero::text_from_day(x.range.to) + " tra " +
                             x.company->code + " e " + x.client->code + " (versione " + std::to_string(x.client_version->number) + "): kzero quale-vale");
    const kzero::Vehicle* mezzo = k.vehicle && k.vehicle->code ? idx.vehicle(*k.vehicle->code) : nullptr;
    const std::string mezzo_testo = mezzo ? mezzo->code + " (" + mezzo->plate + "), " + std::to_string(mezzo->seats) + " posti" +
                                                (mezzo->standing > 0 ? " e " + std::to_string(mezzo->standing) + " in piedi" : std::string())
                                          : k.vehicle && !k.vehicle->written.empty() ? "\"" + k.vehicle->written + "\" (non riconosciuto)"
                                                                                     : std::string("nessuno (posti non calcolabili)");
    const Visibilita& vis = lc.visibilita;
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["scheda"] = s->code;
        j["origine"] = s->company() ? "ditta" : "committente";
        j["nr"] = s->company() ? Json(nullptr) : Json(k.nr);
        j["versione"] = v->number;
        j["contratto"] = s->contract.code;
        j["stato"] = s->company() ? Json(nome_stato(v->company->state())) : Json(nullptr);
        j["stato_testo"] = stato;
        j["legami"] = legami;
        j["verso"] = k.direction == kzero::Direction::Return ? "ritorno" : "andata";
        j["scuole"] = k.schools;
        Json gj = Json::array();
        for (int i = 0; i < 7; ++i)
            if (k.days.has(static_cast<kzero::Weekday>(i))) gj.push_back(kGiorni[i]);
        j["giorni"] = gj;
        j["periodo"] = {{"dal", kzero::text_from_day(k.from)}, {"al", kzero::text_from_day(k.to)}};
        j["calendario"] = k.base_calendar;
        j["mezzo"] = {{"codice", mezzo ? Json(mezzo->code) : Json(nullptr)}, {"posti", mezzo ? Json(mezzo->seats) : Json(nullptr)},
                      {"posti_in_piedi", mezzo ? Json(mezzo->standing) : Json(nullptr)}};
        Json fj = Json::array();
        for (std::size_t i = 0; i < k.stops.size(); ++i) {
            const kzero::CardStop& f = k.stops[i];
            Json uj = Json::array();
            for (const UtenteMostrato& u : per_fermata[i])
                uj.push_back({{"utente", u.codice}, {"nome", u.nome ? Json(*u.nome) : Json(nullptr)}, {"via", u.via ? Json(*u.via) : Json(nullptr)},
                              {"scuola", u.scuola ? Json(*u.scuola) : Json(nullptr)}, {"tratta", u.tratta.empty() ? Json(nullptr) : Json(u.tratta)},
                              {"non_spostato_da", u.nota.empty() ? Json(nullptr) : Json(u.nota)}});
            fj.push_back({{"riga", i + 1}, {"orario", kzero::text_from_minutes(f.time)}, {"luogo", f.place}, {"salgono", f.boarding},
                          {"scendono", f.alighting}, {"utenti", uj}});
        }
        j["fermate"] = fj;
        Json rj = Json::array();
        if (sv)
            for (const kzero::SeatsGiro& g : sv->per_giro)
                for (const kzero::SeatsPeriod& pe : g.periods) {
                    Json gs = Json::array();
                    for (kzero::Weekday w : pe.weekdays) gs.push_back(kGiorni[static_cast<int>(w)]);
                    rj.push_back({{"giro", g.giro.number}, {"partenza", kzero::text_from_minutes(g.from)}, {"arrivo", kzero::text_from_minutes(g.to)},
                                  {"giorni", gs}, {"dal", kzero::text_from_day(pe.days.front())}, {"al", kzero::text_from_day(pe.days.back())},
                                  {"a_bordo", pe.seats.prudent}, {"posti", pe.seats.capacity ? Json(*pe.seats.capacity) : Json(nullptr)},
                                  {"liberi", pe.seats.free_prudent ? Json(*pe.seats.free_prudent) : Json(nullptr)}});
                }
        j["giri"] = rj;
        j["come_se_fosse_accettata"] = simulazione;
        j["confronta"] = altra ? Json{{"scheda", altra->code}, {"versione", altra_v->number}} : Json(nullptr);
        j["differenze"] = differenze_json(diff, vis.particolari);
        return {testo_json(j), 0};
    }
    const auto giorni_testo = [](const std::vector<kzero::Weekday>& ws) {
        std::string t;
        for (kzero::Weekday w : ws) t += (t.empty() ? "" : ", ") + std::string(kGiorni[static_cast<int>(w)]);
        return t;
    };
    std::string t;
    t += "Scheda " + s->code + (s->company() ? " (della ditta)" : " (del committente, Nr " + k.nr + ")") + " - contratto " + s->contract.code +
         " - versione " + std::to_string(v->number) + "\n";
    t += "Stato: " + stato + "\n";
    for (const std::string& l : legami) t += "Legame: " + l + "\n";
    std::string scuole;
    for (const kzero::Code& c : k.schools) {
        const kzero::School* sc = idx.school(c);
        scuole += (scuole.empty() ? "" : ", ") + (sc && !sc->name.empty() ? sc->name + " (" + c + ")" : c);
    }
    t += std::string(k.direction == kzero::Direction::Return ? "Ritorno" : "Andata") + ", scuole: " + scuole + "\n";
    t += "Giorni: " + testo_giorni(k.days) + ", dal " + kzero::text_from_day(k.from) + " al " + kzero::text_from_day(k.to) + " (calendario " +
         k.base_calendar + ")\n";
    t += "Mezzo: " + mezzo_testo + "\n";
    t += "Fermate:\n";
    for (std::size_t i = 0; i < k.stops.size(); ++i) {
        const kzero::CardStop& f = k.stops[i];
        const kzero::Place* pl = idx.place(f.place);
        std::string riga = "  " + std::to_string(i + 1) + "  " + kzero::text_from_minutes(f.time) + "  " +
                           (pl && !pl->name.empty() && !pl->is_private ? pl->name + " (" + f.place + ")" : f.place);
        if (f.boarding) riga += "  salgono " + std::to_string(f.boarding);
        if (f.alighting) riga += "  scendono " + std::to_string(f.alighting);
        if (f.escort != kzero::AssistantMove::None) riga += f.escort == kzero::AssistantMove::Boards ? " (accompagnatore compreso: sale)" : " (accompagnatore compreso: scende)";
        t += riga + "\n";
        for (const UtenteMostrato& u : per_fermata[i]) {
            if (!u.nome) continue;   // senza --includi-dati-personali nessun nome
            t += "       " + *u.nome + (u.via ? ", " + *u.via : std::string()) + (u.scuola ? ", " + *u.scuola : std::string()) +
                 (u.tratta.empty() ? std::string() : ", tratta " + u.tratta) + (u.nota.empty() ? std::string() : " (" + u.nota + ")") + "\n";
        }
    }
    if (sv) {
        t += std::string("Giri e posti liberi") + (simulazione ? " (proposta: come se fosse accettata dal " + kzero::text_from_day(k.from) + ")" : "") +
             ":\n";
        for (const kzero::SeatsGiro& g : sv->per_giro)
            for (const kzero::SeatsPeriod& pe : g.periods)
                t += "  " + std::to_string(g.giro.number) + "o giro " + kzero::text_from_minutes(g.from) + "-" + kzero::text_from_minutes(g.to) + ", " +
                     giorni_testo(pe.weekdays) + " dal " + kzero::text_from_day(pe.days.front()) + " al " + kzero::text_from_day(pe.days.back()) +
                     ": a bordo " + std::to_string(pe.seats.prudent) +
                     (pe.seats.free_prudent ? ", liberi " + std::to_string(*pe.seats.free_prudent) : std::string(", posti non calcolabili")) + "\n";
    } else if (giorni.from > giorni.to) {
        t += "Giri e posti liberi: nessun giorno nel periodo del pacchetto.\n";
    }
    if (altra)
        t += "Cosa cambia rispetto a " + altra->code + " (versione " + std::to_string(altra_v->number) + "):\n" + differenze_testo(diff, vis.particolari, "  ");
    if (!vis.personali) t += "Nomi non mostrati: --includi-dati-personali.\n";
    return {t, 0};
}

}  // namespace kzero::api
