// K-Zero API - i posti liberi per giro (K-028): kzero posti-liberi (il resoconto, legge soltanto), kzero limite-posti e kzero scelta-giro
// (scrivono giri.json). Uscite: schemi "posti_liberi" e "decisione_giro".
//
// Il calcolo sta nel nucleo (posti.hpp): il giro finisce allo scarico a scuola (mai "a bordo 0"), a bordo il massimo sui tratti del giro
// (scheda e punti, piu' le altre schede), i posti dal mezzo della scheda con fits(), il limite dell'azienda (il piu' preciso vince), per la
// Provincia il numero piu' prudente. Le scelte le scrive una persona: mai una scelta automatica; la scheda e il registro non cambiano mai.
// I valori (posti, nota, strada, mezzo) arrivano dall'ingresso standard, mai dagli argomenti; --riferimento e --data sono obbligatori per
// scrivere una voce nuova; senza --scrivi anteprima. Come i punti del K-027: solo un pacchetto chiuso, con la scrittura e i permessi
// dell'elenco (elenco_scrittura.hpp).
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
#include "numero_disabili.hpp"
#include "posti.hpp"
#include "problemi_mostrati.hpp"
#include "riservatezza.hpp"
#include "schede.hpp"

namespace kzero::api {

namespace {

namespace fs = std::filesystem;
constexpr const char* kFileGiri = "giri.json";

const char* nome_giorno(kzero::Weekday g) {
    static const char* nomi[] = {"lunedi", "martedi", "mercoledi", "giovedi", "venerdi", "sabato", "domenica"};
    return nomi[static_cast<int>(g)];
}
const char* nome_stato(kzero::SeatsState s) {
    switch (s) {
        case kzero::SeatsState::Inside: return "dentro";
        case kzero::SeatsState::ToDecide: return "da_decidere";
        case kzero::SeatsState::Decided: return "deciso";
        case kzero::SeatsState::Serious: return "grave";
        case kzero::SeatsState::NotComputable: return "non_calcolabili";
    }
    return "?";
}
std::string testo_stato(kzero::SeatsState s) {
    std::string t = nome_stato(s);
    std::replace(t.begin(), t.end(), '_', ' ');
    return t;
}
const char* nome_strada(kzero::GiroWay w) {
    switch (w) {
        case kzero::GiroWay::SecondGiro: return "secondo_giro";
        case kzero::GiroWay::BiggerVehicle: return "mezzo_piu_grande";
        case kzero::GiroWay::AllBoard: return "salgono_tutti";
    }
    return "?";
}
const char* testo_strada(kzero::GiroWay w) {
    switch (w) {
        case kzero::GiroWay::SecondGiro: return "un secondo giro";
        case kzero::GiroWay::BiggerVehicle: return "un mezzo piu' grande";
        case kzero::GiroWay::AllBoard: return "per ora salgono tutti";
    }
    return "?";
}
const char* nome_livello_limite(kzero::SeatLimitLevel l) {
    switch (l) {
        case kzero::SeatLimitLevel::Vehicle: return "mezzo";
        case kzero::SeatLimitLevel::Service: return "servizio";
        case kzero::SeatLimitLevel::Giro: return "giro";
    }
    return "?";
}
const char* nome_stato_mezzo(kzero::SeatsVehicle s) {
    switch (s) {
        case kzero::SeatsVehicle::Recognized: return "riconosciuto";
        case kzero::SeatsVehicle::NotWritten: return "non_scritto";
        case kzero::SeatsVehicle::NotRecognized: return "non_riconosciuto";
        case kzero::SeatsVehicle::Gone: return "non_piu_nel_pacchetto";
    }
    return "?";
}
const char* nome_rifiuto(kzero::StandingRefusal r) {
    switch (r) {
        case kzero::StandingRefusal::None: return "ammessi";
        case kzero::StandingRefusal::NoRule: return "nessuna_regola";
        case kzero::StandingRefusal::NoPlaces: return "mezzo_senza_posti_in_piedi";
        case kzero::StandingRefusal::Grade: return "grado";
        case kzero::StandingRefusal::Duration: return "durata";
        case kzero::StandingRefusal::Km: return "km";
        case kzero::StandingRefusal::KmUnknown: return "km_non_noti";
        case kzero::StandingRefusal::Use: return "uso_del_mezzo";
    }
    return "?";
}
const char* testo_rifiuto(kzero::StandingRefusal r) {
    switch (r) {
        case kzero::StandingRefusal::None: return "";
        case kzero::StandingRefusal::NoRule: return "il regolamento non li ammette";
        case kzero::StandingRefusal::NoPlaces: return "il mezzo non ha posti in piedi";
        case kzero::StandingRefusal::Grade: return "a bordo c'e' un grado escluso dal regolamento";
        case kzero::StandingRefusal::Duration: return "il tratto in piedi dura piu' di quanto ammette il regolamento";
        case kzero::StandingRefusal::Km: return "il tratto in piedi e' piu' lungo dei km ammessi dal regolamento";
        case kzero::StandingRefusal::KmUnknown: return "i km del tratto in piedi non si sanno (non verificato)";
        case kzero::StandingRefusal::Use: return "il mezzo non ha l'uso che il regolamento chiede";
    }
    return "";
}

// I nomi, come si mostrano: con --includi-dati-personali (entro i permessi); di chi e' legato anche con --includi-dati-particolari.
class Nomi {
public:
    Nomi(const Lettura& l, const Visibilita& v) : idx_(l.pacchetto), legame_(&idx_), v_(v) {
        for (const kzero::ClientList& x : l.pacchetto.client_lists)
            for (const kzero::ListUser& u : x.users) nomi_[u.code] = u.name;
    }
    std::optional<std::string> di(const kzero::Code& c) const {
        if (!v_.personali) return std::nullopt;
        if (legame_.utente(c) && !v_.particolari) return std::nullopt;
        const auto it = nomi_.find(c);
        if (it == nomi_.end() || it->second.empty()) return std::nullopt;
        return it->second;
    }

private:
    kzero::Index idx_;
    LegameSensibile legame_;
    Visibilita v_;
    std::map<kzero::Code, std::string> nomi_;
};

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

[[noreturn]] void errore_righe(const kzero::GiriLines& x) {
    const std::string riga = x.line > 0 ? "riga " + std::to_string(x.line) + ": " : "";
    std::string m;
    switch (x.fault) {
        case kzero::GiriLinesFault::UnknownField: m = "la riga non e' tra quelle che il comando legge"; break;
        case kzero::GiriLinesFault::RepeatedField: m = "lo stesso valore e' scritto due volte"; break;
        case kzero::GiriLinesFault::Number: m = "i posti sono un numero da 1 a 999"; break;
        case kzero::GiriLinesFault::Way: m = "la strada e' una di queste: secondo_giro, mezzo_piu_grande, salgono_tutti"; break;
        case kzero::GiriLinesFault::Code: m = "il mezzo si scrive con il suo codice (mezzi.json)"; break;
        case kzero::GiriLinesFault::Missing: m = "manca il valore che serve (\"posti: ...\" per un limite, \"strada: ...\" per una scelta)"; break;
        case kzero::GiriLinesFault::VehicleWithoutBigger: m = "il mezzo si scrive solo con la strada mezzo_piu_grande"; break;
        case kzero::GiriLinesFault::None: break;
    }
    throw ErroreKZero(Errore::CampiScrittiMale, "Valori dall'ingresso, " + riga + m + ". Niente e' cambiato.");
}

// --- Il documento giri.json --------------------------------------------------------------------------------------------------

Json giro_json(const kzero::GiroRef& r) { return {{"scheda", r.card_id}, {"giro", r.giro}, {"versione", r.version}, {"giri", r.giri}}; }

Json limite_json(const kzero::SeatLimit& l) {
    Json x = Json::object();
    switch (l.level) {
        case kzero::SeatLimitLevel::Vehicle: x["mezzo"] = l.vehicle.code; break;
        case kzero::SeatLimitLevel::Service: x["servizio"] = {{"committente", l.client.code}, {"numero", l.service_number}}; break;
        case kzero::SeatLimitLevel::Giro: x["giro"] = giro_json(l.giro); break;
    }
    x["posti"] = l.seats;
    x["dal"] = kzero::text_from_day(l.from);
    if (l.to) x["al"] = kzero::text_from_day(*l.to);
    x["riferimento"] = l.mark.reference;
    x["data"] = kzero::text_from_day(l.mark.date);
    if (!l.note.empty()) x["nota"] = l.note;
    return x;
}

Json scelta_json(const kzero::GiroChoice& c) {
    Json x = {{"giro", giro_json(c.giro)}, {"strada", nome_strada(c.way)}};
    if (c.vehicle) x["mezzo"] = c.vehicle->code;
    x["dal"] = kzero::text_from_day(c.from);
    if (c.to) x["al"] = kzero::text_from_day(*c.to);
    x["riferimento"] = c.mark.reference;
    x["data"] = kzero::text_from_day(c.mark.date);
    x["utente"] = c.user;
    return x;
}

JsonDati documento_giri(const std::vector<kzero::SeatLimit>& limiti, const std::vector<kzero::GiroChoice>& scelte) {
    Json l = Json::array(), s = Json::array();
    for (const kzero::SeatLimit& x : limiti) l.push_back(limite_json(x));
    for (const kzero::GiroChoice& x : scelte) s.push_back(scelta_json(x));
    return JsonDati::parse(Json{{"schema", "giri"}, {"schema_versione", 1}, {"limiti", l}, {"scelte", s}}.dump());
}

// --- Il resoconto (kzero posti-liberi) ---------------------------------------------------------------------------------------

accesso::LetturaPerComando leggi_senza_errori(const Parametri& par, const std::string& comando, const std::string& nota) {
    accesso::LetturaPerComando lc = accesso::leggi_per_comando(par.argomenti.at(0), par, comando, nota);
    if (!lc.lettura.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla " +
                                                          par.argomenti.at(0) + ").");
    return lc;
}

std::string giorni_settimana(const std::vector<kzero::Weekday>& v) {
    std::string t;
    for (kzero::Weekday w : v) t += (t.empty() ? "" : ", ") + std::string(nome_giorno(w));
    return t;
}
std::string periodo_testo(const kzero::SeatsPeriod& pe) {
    const std::vector<kzero::Day>& d = pe.days;
    return giorni_settimana(pe.weekdays) +
           (d.size() == 1 ? " " + kzero::text_from_day(d.front())
                          : " dal " + kzero::text_from_day(d.front()) + " al " + kzero::text_from_day(d.back()) + " (" + std::to_string(d.size()) + " giorni)");
}

std::string limite_testo(const kzero::SeatLimit& l, bool via_legame = false) {
    std::string t = "limite " + std::to_string(l.seats) + " (";
    switch (l.level) {
        case kzero::SeatLimitLevel::Giro: t += "del giro"; break;
        case kzero::SeatLimitLevel::Service:
            // K-029 (D5): per una scheda della ditta il limite del servizio vale attraverso il legame, e l'uscita lo dice sempre.
            t += (via_legame ? "dal servizio " : "del servizio ") + l.service_number + " di " + l.client.code + (via_legame ? ", attraverso il legame" : "");
            break;
        case kzero::SeatLimitLevel::Vehicle: t += "del mezzo " + l.vehicle.code; break;
    }
    return t + ")";
}

// Le cose da mostrare per un periodo di un giro (testo).
std::string periodo_righe(const kzero::SeatsPeriod& pe, const Nomi& nomi) {
    const kzero::GiroSeats& g = pe.seats;
    const auto con_nomi = [&](const std::vector<kzero::Code>& v) {
        std::string t;
        for (const kzero::Code& x : v) {
            const auto n = nomi.di(x);
            t += (t.empty() ? "" : ", ") + x + (n ? " \"" + *n + "\"" : "");
        }
        return t;
    };
    std::string t = "    " + periodo_testo(pe) + ": a bordo " + std::to_string(g.card) + " secondo la scheda";
    // I pezzi del conto secondo i punti (K-034: le persone legate a parte, mai tra gli utenti dell'elenco).
    const auto pezzi_dei_punti = [&](bool utenti) {
        std::vector<std::string> pezzi;
        if (utenti) {
            pezzi.push_back(std::to_string(g.active) + (g.active == 1 ? " attivo" : " attivi"));
            if (g.unlocked) pezzi.push_back(std::to_string(g.unlocked) + (g.unlocked == 1 ? " sbloccato" : " sbloccati"));
            if (g.doubles) pezzi.push_back(std::to_string(g.doubles) + (g.doubles == 1 ? " doppia" : " doppie"));
        }
        if (g.linked) pezzi.push_back(std::to_string(g.linked) + (g.linked == 1 ? " persona legata" : " persone legate"));
        if (g.escort) pezzi.push_back("1 accompagnatore");
        if (g.others) pezzi.push_back(std::to_string(g.others) + " da altre schede");
        std::string x;
        for (std::size_t i = 0; i < pezzi.size(); ++i) x += (i ? ", " : "") + pezzi[i];
        return x;
    };
    if (g.points) {
        // D5 a: c'e' l'elenco ma nessun suo utente ha il punto sulla scheda: il conto e' completo con le sole persone legate.
        t += ", " + std::to_string(*g.points) + " secondo i punti (" + pezzi_dei_punti(!g.no_list_users);
        if (g.no_list_users) t += std::string(g.linked || g.escort || g.others ? "; " : "") + "nessun utente dell'elenco su questa scheda";
        t += ")";
    } else if (g.points_at_least) {
        // D5 b: senza l'elenco del committente il conto non e' completo.
        t += ", almeno " + std::to_string(*g.points_at_least) + " secondo i punti (manca l'elenco del committente: contate solo le persone legate; " +
             pezzi_dei_punti(false) + ")";
    } else {
        t += " (senza l'elenco del committente: niente punti)";
    }
    t += ".";
    if (!g.others_from.empty()) {
        t += " Da altre schede: ";
        for (std::size_t i = 0; i < g.others_from.size(); ++i)
            t += (i ? ", " : "") + g.others_from[i].card + " " + std::to_string(g.others_from[i].count) +
                 (g.others_from[i].coincidence ? " (coincidenza non contata dalla scheda)" : "");
        t += ".";
    }
    if (g.maybe_incomplete) {
        std::string s;
        for (const kzero::Code& c : g.unknown_cards) s += (s.empty() ? "" : ", ") + c;
        t += " A bordo forse incompleto: le schede " + s + " girano negli stessi orari senza mezzo riconosciuto.";
    }
    if (g.state == kzero::SeatsState::NotComputable) {
        t += " Posti non calcolabili (mezzo della scheda non riconosciuto)";
        if (g.limit) t += "; " + limite_testo(*g.limit, g.limit_via_link);
        t += ".";
    } else {
        if (g.standing > 0) t += " In piedi ammessi: " + std::to_string(g.standing) + ".";
        else if (g.standing_needed) t += std::string(" In piedi non ammessi: ") + testo_rifiuto(g.standing_refusal) + ".";
        t += " Capienza " + std::to_string(*g.capacity) + (g.limit ? " (" + limite_testo(*g.limit, g.limit_via_link) + ")" : " (i posti del mezzo)") + "; liberi " +
             std::to_string(*g.free_prudent);
        if (g.free_standing > 0) t += ", di cui " + std::to_string(g.free_standing) + " in piedi";
        if (g.prudent_from == kzero::PrudentFrom::Card && g.points)
            t += " (il numero della scheda: " + std::to_string(g.card - *g.points) +
                 (g.card - *g.points == 1 ? " persona in piu' dei punti, forse senza punto" : " persone in piu' dei punti, forse senza punto") +
                 "; secondo i punti liberi " + std::to_string(*g.free_points) + ")";
        else if (g.prudent_from == kzero::PrudentFrom::Points) {
            const int punti = g.points ? *g.points : *g.points_at_least;
            t += std::string(g.points ? " (il numero dei punti: " : " (almeno il numero dei punti: ") + std::to_string(punti - g.card) +
                 (punti - g.card == 1 ? " persona in piu' della scheda" : " persone in piu' della scheda") + "; secondo la scheda liberi " +
                 std::to_string(*g.free_card) + ")";
        }
        else if (g.points)
            t += " (la scheda e i punti uguali)";
        t += ".";
    }
    std::string stato = " " + testo_stato(g.state);
    stato[1] = static_cast<char>(std::toupper(static_cast<unsigned char>(stato[1])));
    t += stato;
    if (g.reason == kzero::SeatsReason::ActiveOverLimit) t += ": attivi oltre il limite (K-CTR-194)";
    else if (g.reason == kzero::SeatsReason::ExtraOverLimit) t += ": sbloccati o doppie oltre il limite, salgono solo sugli avanzi (K-CTR-196)";
    else if (g.reason == kzero::SeatsReason::OverVehicle) t += ": oltre i posti del mezzo (K-CTR-195)";
    if (g.choice) {
        t += std::string(g.choice_invalid ? "; la scelta scritta non vale" : g.state == kzero::SeatsState::Decided ? "; deciso" : "; c'e' una scelta") +
             ": " + testo_strada(g.choice->way) + (g.choice->vehicle ? ", il mezzo " + g.choice->vehicle->code : std::string()) + " (" +
             g.choice->mark.reference + ", " + kzero::text_from_day(g.choice->mark.date) + ", " + g.choice->user + ")";
    }
    t += ".\n";
    if (!g.active_users.empty() || !g.unlocked_users.empty() || !g.double_users.empty()) {
        t += "      Con il punto:";
        if (!g.active_users.empty()) t += " attivi " + con_nomi(g.active_users) + ";";
        if (!g.unlocked_users.empty()) t += " sbloccati " + con_nomi(g.unlocked_users) + ";";
        if (!g.double_users.empty()) t += " doppie " + con_nomi(g.double_users) + ";";
        t.back() = '.';
        t += "\n";
    }
    // K-034: le persone legate solo con il codice (uguale per ogni utente).
    if (!g.linked_persons.empty()) {
        t += "      Persone legate:";
        for (std::size_t i = 0; i < g.linked_persons.size(); ++i) t += (i ? ", " : " ") + g.linked_persons[i];
        t += ".\n";
    }
    return t;
}

Json utenti_json(const std::vector<kzero::Code>& v, const Nomi& nomi) {
    Json a = Json::array();
    for (const kzero::Code& x : v) {
        const auto n = nomi.di(x);
        a.push_back({{"utente_elenco", x}, {"nome", n ? Json(*n) : Json(nullptr)}});
    }
    return a;
}

Json periodo_json(const kzero::SeatsPeriod& pe, const Nomi& nomi) {
    const kzero::GiroSeats& g = pe.seats;
    Json gs = Json::array(), giorni = Json::array();
    for (kzero::Weekday w : pe.weekdays) gs.push_back(nome_giorno(w));
    for (kzero::Day d : pe.days) giorni.push_back(kzero::text_from_day(d));
    Json altre = Json::array();
    for (const kzero::OtherOnBoard& o : g.others_from) altre.push_back({{"scheda", o.card}, {"persone", o.count}, {"coincidenza", o.coincidence}});
    Json sconosciute = Json::array();
    for (const kzero::Code& c : g.unknown_cards) sconosciute.push_back(c);
    Json legate = Json::array();
    for (const kzero::Code& c : g.linked_persons) legate.push_back({{"persona", c}});
    const auto opz = [](const std::optional<int>& x) { return x ? Json(*x) : Json(nullptr); };
    Json limite = nullptr;
    if (g.limit)
        limite = {{"posti", g.limit->seats}, {"livello", nome_livello_limite(g.limit->level)},
                  {"servizio", g.limit->level == kzero::SeatLimitLevel::Service ? Json(g.limit->service_number) : Json(nullptr)},
                  {"dal", kzero::text_from_day(g.limit->from)}, {"al", g.limit->to ? Json(kzero::text_from_day(*g.limit->to)) : Json(nullptr)},
                  {"riferimento", g.limit->mark.reference}, {"attraverso_il_legame", g.limit_via_link}};
    Json scelta = nullptr;
    if (g.choice)
        scelta = {{"strada", nome_strada(g.choice->way)}, {"mezzo", g.choice->vehicle ? Json(g.choice->vehicle->code) : Json(nullptr)},
                  {"dal", kzero::text_from_day(g.choice->from)}, {"al", g.choice->to ? Json(kzero::text_from_day(*g.choice->to)) : Json(nullptr)},
                  {"riferimento", g.choice->mark.reference}, {"data", kzero::text_from_day(g.choice->mark.date)}, {"utente", g.choice->user},
                  {"vale", !g.choice_invalid}};
    const char* motivo = g.reason == kzero::SeatsReason::ActiveOverLimit  ? "attivi_oltre_il_limite"
                         : g.reason == kzero::SeatsReason::ExtraOverLimit ? "sbloccati_o_doppie_oltre_il_limite"
                         : g.reason == kzero::SeatsReason::OverVehicle    ? "oltre_i_posti_del_mezzo"
                                                                          : nullptr;
    return {{"giorni_settimana", gs},
            {"dal", kzero::text_from_day(pe.days.front())},
            {"al", kzero::text_from_day(pe.days.back())},
            {"giorni", giorni},
            {"a_bordo",
             {{"scheda", g.card}, {"punti", opz(g.points)}, {"punti_almeno", opz(g.points_at_least)}, {"elenco_mancante", g.list_missing},
              {"nessun_utente_elenco", g.no_list_users}, {"attivi", g.active}, {"sbloccati", g.unlocked}, {"doppie", g.doubles},
              {"persone_legate", g.linked}, {"accompagnatore", g.escort}, {"altre_schede", g.others}, {"con_diritto", g.active_load}, {"prudente", g.prudent},
              {"prudente_da", g.prudent_from == kzero::PrudentFrom::Card ? "scheda" : g.prudent_from == kzero::PrudentFrom::Points ? "punti" : "uguali"},
              {"forse_incompleto", g.maybe_incomplete}, {"schede_sconosciute", sconosciute}}},
            {"utenti", {{"attivi", utenti_json(g.active_users, nomi)}, {"sbloccati", utenti_json(g.unlocked_users, nomi)},
                        {"doppie", utenti_json(g.double_users, nomi)}}},
            {"persone_legate", legate},
            {"altre_schede", altre},
            {"posti", {{"a_sedere", opz(g.seats)}, {"in_piedi_ammessi", g.standing}, {"in_piedi_servirebbero", g.standing_needed},
                       {"in_piedi", g.standing_needed ? Json(nome_rifiuto(g.standing_refusal)) : Json(nullptr)}}},
            {"limite", limite},
            {"capienza", opz(g.capacity)},
            {"liberi", {{"scheda", opz(g.free_card)}, {"punti", opz(g.free_points)}, {"prudente", opz(g.free_prudent)}, {"di_cui_in_piedi", g.free_standing}}},
            {"stato", nome_stato(g.state)},
            {"motivo", motivo ? Json(motivo) : Json(nullptr)},
            {"scelta", scelta}};
}

// I problemi del resoconto: quelli dei posti delle schede mostrate (giorni raggruppati) e K-CTR-171 di quelle schede (D7: l'accompagnatore
// si conta come lo scrive la scheda; se il regolamento lo chiede e la scheda non lo scrive, l'avviso lo ricorda).
// K-043: i controlli che kzero posti-liberi puo' dare, per la riga "non verificato": quelli di compute_seats, K-CTR-171 e K-CTR-249 (il
// numero dei disabili della scheda contro le schede utente legate, punto 2: i conti di tutto il periodo del pacchetto, "conti").
constexpr kzero::Check kDalleSchede[] = {kzero::Check::CardEscortMissing};
std::vector<kzero::Check> controlli_di_posti_liberi() {
    return controlli_di(kzero::kSeatsReportChecks, kDalleSchede, kzero::kDisabledCountChecks);
}
std::vector<kzero::Problem> problemi_del_resoconto(const kzero::Package& p, const kzero::Index& idx, kzero::SeatsReport& r,
                                                   const kzero::DisabledCounts& conti) {
    std::set<kzero::Code> schede;
    for (const kzero::SeatsVersion& v : r.versions) schede.insert(v.card->code);
    std::vector<kzero::Problem> tutti = std::move(r.problems);
    std::vector<kzero::Problem> registro;
    kzero::check_cards(p, idx, registro);
    for (kzero::Problem& x : registro)
        if (x.check == kzero::Check::CardEscortMissing) tutti.push_back(std::move(x));
    kzero::disabled_count_problems(p, conti, tutti);
    std::vector<kzero::Problem> out;
    for (kzero::Problem& x : kzero::group_by_days(std::move(tutti))) {
        bool suo = false;
        for (const kzero::Param& q : x.params) suo = suo || (q.name == "scheda" && schede.count(q.text));
        if (suo) out.push_back(std::move(x));
    }
    return out;
}

// K-043 (P5): la riga del numero dei disabili della scheda e delle persone delle schede utente legate alla versione. Senza i dati particolari
// la riga dipende solo dalle persone legate (TUTTE), mai dal numero, e non dice mai "disabili"; con il numero scritto e nessun conto, il perche'.
std::string riga_disabili(const kzero::Card& k, const kzero::DisabledCount* c, bool particolari) {
    const bool persone = c && c->all && *c->all > 0;
    const std::string legate = persone ? "Persone delle schede utente legate: " + std::to_string(*c->all) + " (insieme al massimo " +
                                             std::to_string(*c->together) + ")."
                                       : std::string();
    if (!particolari) return persone ? "  " + legate + "\n" : std::string();
    if (!k.disabled) return persone ? "  Disabili sulla scheda: non scritto. " + legate + "\n" : std::string();
    const std::string n = "  Disabili sulla scheda: " + std::to_string(*k.disabled) + ". ";
    if (persone) return n + legate + "\n";
    if (c && c->all) return n + "Persone delle schede utente legate: nessuna.\n";
    return n + "Nessuna scheda utente di questo committente nei giorni della scheda: nessun confronto.\n";
}

}  // namespace

Risultato esegui_posti_liberi(const DefinizioneComando& comando, const Parametri& par) {
    return posti_liberi_su(comando, par, leggi_senza_errori(par, comando.nome, "posti liberi per giro"));
}

Risultato posti_liberi_su(const DefinizioneComando& comando, const Parametri& par, accesso::LetturaPerComando lc) {
    const kzero::Package& p = lc.lettura.pacchetto;
    const kzero::Index idx(p);
    if (!par.scheda.empty() && !std::any_of(p.service_cards.begin(), p.service_cards.end(),
                                            [&](const kzero::ServiceCard& s) { return s.code == par.scheda || s.id == par.scheda; }))
        throw ErroreKZero(Errore::SchedaNonTrovata, "La scheda '" + par.scheda + "' non c'e' nel registro delle schede (codice o ID).");
    if ((par.dal && !par.al) || (!par.dal && par.al)) throw ErroreKZero(Errore::ParametroObbligatorio, "--dal e --al vanno insieme.");
    if (par.dal && par.al && *par.al < *par.dal) throw ErroreKZero(Errore::ValoreScrittoMale, "--al e' prima di --dal.");
    const kzero::DateRange periodo = par.dal ? kzero::DateRange{*par.dal, *par.al} : p.manifest.period;
    kzero::SeatsReport r = kzero::compute_seats(p, idx, periodo, par.scheda);
    // K-043: i conti delle schede utente legate su tutto il periodo del pacchetto, mai sul periodo chiesto: non dipendono dai giorni del comando,
    // dal numero scritto o dall'utente (dati comuni). La stessa funzione di kzero controlla (src/nucleo/numero_disabili.hpp).
    const kzero::PointsCalendar cal(p, idx);
    const kzero::DisabledCounts conti = kzero::disabled_counts(p, idx, cal);
    const auto conti_di = [&](const kzero::CardVersion* v) -> const kzero::DisabledCount* {
        const auto it = conti.find(v);
        return it == conti.end() ? nullptr : &it->second;
    };
    const std::vector<kzero::Problem> problemi = problemi_del_resoconto(p, idx, r, conti);
    // K-043: la regola di kzero controlla (problemi_mostrati.hpp).
    const ProblemiMostrati f = problemi_mostrati(problemi, controlli_di_posti_liberi(), lc.lettura, lc.visibilita);
    const Nomi nomi(lc.lettura, lc.visibilita);
    const Presentatore pr(&lc.lettura.pacchetto, &lc.lettura.versioni, lc.visibilita);
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["dal"] = kzero::text_from_day(periodo.from);
        j["al"] = kzero::text_from_day(periodo.to);
        j["scheda"] = par.scheda.empty() ? Json(nullptr) : Json(par.scheda);
        Json vj = Json::array();
        for (const kzero::SeatsVersion& v : r.versions) {
            const kzero::Card& k = v.version->card;
            const kzero::DisabledCount* c = conti_di(v.version);
            Json giri = Json::array();
            for (const kzero::SeatsGiro& g : v.per_giro) {
                Json per = Json::array();
                for (const kzero::SeatsPeriod& pe : g.periods) per.push_back(periodo_json(pe, nomi));
                giri.push_back({{"giro", g.giro.number}, {"partenza", kzero::text_from_minutes(g.from)}, {"arrivo", kzero::text_from_minutes(g.to)},
                                {"prima_riga", g.giro.first_row + 1}, {"ultima_riga", g.giro.last_row + 1}, {"senza_scuola", g.giro.without_school},
                                {"periodi", per}});
            }
            Json mezzo = {{"stato", nome_stato_mezzo(v.vehicle_state)},
                          {"scritto", k.vehicle ? Json(k.vehicle->written) : Json(nullptr)},
                          {"codice", v.vehicle ? Json(v.vehicle->code) : Json(nullptr)},
                          {"targa", v.vehicle ? Json(v.vehicle->plate) : Json(nullptr)},
                          {"posti", v.vehicle ? Json(v.vehicle->seats) : Json(nullptr)},
                          {"posti_in_piedi", v.vehicle ? Json(v.vehicle->standing) : Json(nullptr)}};
            vj.push_back({{"scheda", v.card->code}, {"id", v.card->id}, {"origine", v.card->company() ? "ditta" : "committente"},
                          {"nr", v.card->company() ? Json(nullptr) : Json(k.nr)}, {"versione", v.version->number},
                          {"verso", k.direction == kzero::Direction::Outbound ? "andata" : "ritorno"}, {"servizio", k.service_text},
                          {"dal", kzero::text_from_day(v.version->valid.from)}, {"al", kzero::text_from_day(v.version->valid.to)},
                          {"mezzo", mezzo}, {"numeri_che_non_tornano", v.giri.numbers_wrong},
                          {"disabili_scritti", !lc.visibilita.particolari ? Json("riservato") : k.disabled ? Json(*k.disabled) : Json(nullptr)},
                          {"persone_schede_utente", c && c->all ? Json(*c->all) : Json(nullptr)},
                          {"persone_schede_utente_insieme", c && c->together ? Json(*c->together) : Json(nullptr)}, {"giri", giri}});
        }
        j["versioni"] = vj;
        Json pj = Json::array();
        for (const std::size_t i : f.mostrati) {
            const DefinizioneControllo& d = definizione_controllo(problemi[i].check);
            pj.push_back({{"codice", d.codice}, {"livello", nome_livello(d.livello)}, {"messaggio", pr.messaggio(problemi[i])}});
        }
        j["problemi"] = pj;
        j["problemi_riservati"] = problemi_riservati_json(f.errori_riservati, f.avvisi_riservati);
        j["non_verificato"] = non_verificato_json(f.non_verificati);
        return {testo_json(j), 0};
    }
    std::string t = "Posti liberi per giro, dal " + kzero::text_from_day(periodo.from) + " al " + kzero::text_from_day(periodo.to) +
                    (par.scheda.empty() ? "" : ", scheda " + par.scheda) +
                    ". Per la Provincia vale il numero piu' prudente tra la scheda e i punti degli utenti (meno posti liberi). I posti sono "
                    "quelli del mezzo scritto sulla scheda, non del mezzo dei turni. Il programma non cambia la scheda e non sceglie.\n";
    for (const kzero::SeatsVersion& v : r.versions) {
        const kzero::Card& k = v.version->card;
        // K-029: una scheda della ditta non ha il Nr del committente.
        t += "Scheda " + v.card->code + " (" + (v.card->company() ? std::string("della ditta") : k.nr) +
             (k.service_text.empty() ? std::string() : ", " + k.service_text) + "), versione " + std::to_string(v.version->number) + ", dal " +
             kzero::text_from_day(v.version->valid.from) + " al " + kzero::text_from_day(v.version->valid.to) + ": ";
        if (v.vehicle)
            t += "mezzo della scheda " + v.vehicle->code + " (" + v.vehicle->plate + "), " + std::to_string(v.vehicle->seats) + " posti a sedere" +
                 (v.vehicle->standing > 0 ? " e " + std::to_string(v.vehicle->standing) + " in piedi" : std::string()) + ".\n";
        else
            t += std::string(v.vehicle_state == kzero::SeatsVehicle::NotWritten ? "mezzo della scheda non scritto"
                             : v.vehicle_state == kzero::SeatsVehicle::NotRecognized ? "mezzo della scheda \"" + k.vehicle->written + "\" non riconosciuto"
                                                                                       : "mezzo della scheda non piu' nel pacchetto") +
                 ": posti non calcolabili.\n";
        if (v.giri.numbers_wrong) t += "  I numeri della scheda non tornano: un giro solo, a bordo i Totali alunni (K-CTR-191).\n";
        t += riga_disabili(k, conti_di(v.version), lc.visibilita.particolari);
        for (const kzero::SeatsGiro& g : v.per_giro) {
            t += "  " + std::to_string(g.giro.number) + "o giro " + kzero::text_from_minutes(g.from) + "-" + kzero::text_from_minutes(g.to) + ":\n";
            for (const kzero::SeatsPeriod& pe : g.periods) t += periodo_righe(pe, nomi);
        }
    }
    for (const std::size_t i : f.mostrati) {
        const DefinizioneControllo& d = definizione_controllo(problemi[i].check);
        t += std::string(d.livello == Livello::Errore ? "Errore " : "Avviso ") + d.codice + ": " + pr.messaggio(problemi[i]) + "\n";
    }
    t += riga_problemi_riservati(f.errori_riservati, f.avvisi_riservati);
    t += righe_non_verificati(f.non_verificati, false);
    if (!lc.visibilita.personali) t += "Nomi non mostrati: --includi-dati-personali.\n";
    return {t, 0};
}

// --- I comandi che scrivono (kzero limite-posti e kzero scelta-giro) ---------------------------------------------------------

namespace {

enum class Azione { Limite, LimiteChiuso, LimiteTolto, Scelta, SceltaChiusa, SceltaTolta };
const char* nome_azione(Azione a) {
    switch (a) {
        case Azione::Limite: return "limite_aggiunto";
        case Azione::LimiteChiuso: return "limite_chiuso";
        case Azione::LimiteTolto: return "limite_tolto";
        case Azione::Scelta: return "scelta_aggiunta";
        case Azione::SceltaChiusa: return "scelta_chiusa";
        case Azione::SceltaTolta: return "scelta_tolta";
    }
    return "?";
}
bool di_limite(Azione a) { return a == Azione::Limite || a == Azione::LimiteChiuso || a == Azione::LimiteTolto; }

// Lo stato di un giro (prima e dopo): gli stati dei suoi periodi, in ordine e senza doppi.
struct StatoGiro {
    kzero::Code scheda;
    int versione = 0, giro = 0;
    kzero::Minutes partenza = 0, arrivo = 0;
    std::vector<std::string> prima, dopo;
};

struct Calcolo {
    Lettura vecchia, nuova;
    std::optional<kzero::SeatLimit> limite;   // il limite scritto, chiuso o tolto
    std::optional<kzero::GiroChoice> scelta;  // la scelta scritta, chiusa o tolta
    std::vector<StatoGiro> giri;
    std::set<kzero::Code> schede;             // le schede toccate
    std::string nota;
};

[[noreturn]] void non_ammesso(Azione a, const std::string& m) {
    if (di_limite(a)) throw ErroreKZero(Errore::LimitePostiNonAmmesso, "Limite dei posti non scritto: " + m + ". Niente e' cambiato.");
    throw ErroreKZero(Errore::SceltaGiroNonAmmessa, "Scelta sul giro non scritta: " + m + ". Niente e' cambiato.");
}

const kzero::ServiceCard* scheda_da(const kzero::Package& p, const std::string& testo) {
    for (const kzero::ServiceCard& s : p.service_cards)
        if (s.code == testo || s.id == testo) return &s;
    return nullptr;
}

// Il giro della scheda nella versione in vigore il giorno dal (D2 del K-027: con la versione e quanti giri aveva).
kzero::GiroRef giro_da(Azione a, const kzero::Package& p, const kzero::Index& idx, const Parametri& par, kzero::Day dal) {
    const kzero::ServiceCard* s = scheda_da(p, par.scheda);
    if (!s) non_ammesso(a, "la scheda '" + par.scheda + "' non c'e' nel registro delle schede (codice o ID)");
    const kzero::CardVersion* v = kzero::card_version_on(*s, dal);
    if (!v) non_ammesso(a, "la scheda " + s->code + " non ha una versione in vigore il " + kzero::text_from_day(dal));
    const int giri = static_cast<int>(kzero::card_giri(v->card, idx).giri.size());
    if (par.giro < 1 || par.giro > giri)
        non_ammesso(a, "la versione " + std::to_string(v->number) + " della scheda " + s->code + " ha " + std::to_string(giri) +
                           (giri == 1 ? " giro" : " giri") + ": il giro " + std::to_string(par.giro) + " non c'e'");
    kzero::GiroRef r;
    r.card_id = s->id;
    r.giro = par.giro;
    r.version = v->number;
    r.giri = giri;
    return r;
}

bool periodi_in_comune(kzero::Day da1, std::optional<kzero::Day> a1, kzero::Day da2, std::optional<kzero::Day> a2) {
    const kzero::Day f1 = a1 ? *a1 : 1000000000, f2 = a2 ? *a2 : 1000000000;
    return da1 <= f2 && da2 <= f1;
}

bool stessa_cosa(const kzero::SeatLimit& a, const kzero::SeatLimit& b) {
    if (a.level != b.level) return false;
    switch (a.level) {
        case kzero::SeatLimitLevel::Vehicle: return a.vehicle.code == b.vehicle.code;
        case kzero::SeatLimitLevel::Service: return a.client.code == b.client.code && a.service_number == b.service_number;
        case kzero::SeatLimitLevel::Giro:
            return a.giro.card_id == b.giro.card_id && a.giro.giro == b.giro.giro && a.giro.giri == b.giro.giri;
    }
    return false;
}

// La cosa del limite dai parametri: --mezzo, --servizio con --committente, oppure --scheda con --giro.
kzero::SeatLimit cosa_del_limite(const kzero::Package& p, const kzero::Index& idx, const Parametri& par, kzero::Day giorno, Azione a) {
    const int quante = (!par.mezzo.empty() ? 1 : 0) + (!par.servizio.empty() ? 1 : 0) + (!par.scheda.empty() ? 1 : 0);
    if (quante != 1)
        throw ErroreKZero(Errore::ParametroObbligatorio, "Un limite e' per un mezzo (--mezzo), per un servizio del committente (--servizio con "
                                                         "--committente) o per un giro (--scheda con --giro): uno solo.");
    kzero::SeatLimit l;
    if (!par.mezzo.empty()) {
        l.level = kzero::SeatLimitLevel::Vehicle;
        if (!idx.vehicle(par.mezzo)) non_ammesso(a, "il mezzo '" + par.mezzo + "' non c'e' nel pacchetto (mezzi.json)");
        l.vehicle = kzero::Ref{par.mezzo, {}};
    } else if (!par.servizio.empty()) {
        if (par.committente.empty()) throw ErroreKZero(Errore::ParametroObbligatorio, "--servizio vuole --committente (il servizio e' di un committente).");
        l.level = kzero::SeatLimitLevel::Service;
        if (!idx.client(par.committente)) non_ammesso(a, "il committente '" + par.committente + "' non c'e' nel pacchetto");
        bool c_e = false;
        for (const kzero::ServiceCard& s : p.service_cards)
            if (s.client.code == par.committente)
                for (const kzero::CardVersion& v : s.versions) c_e = c_e || kzero::card_service_of(p, s, v, idx) == par.servizio;
        if (!c_e) non_ammesso(a, "nessuna scheda del committente " + par.committente + " e' del servizio " + par.servizio + " (il Nr prima della barra)");
        l.client = kzero::Ref{par.committente, {}};
        l.service_number = par.servizio;
    } else {
        if (par.giro == 0) throw ErroreKZero(Errore::ParametroObbligatorio, "--scheda vuole --giro (il numero del giro, da 1).");
        l.level = kzero::SeatLimitLevel::Giro;
        l.giro = giro_da(a, p, idx, par, giorno);
    }
    return l;
}

// I mezzi della scheda nelle versioni che il periodo tocca (per il limite: mai sopra i loro posti).
void mai_sopra_i_posti(const kzero::Package& p, const kzero::Index& idx, const kzero::SeatLimit& l) {
    const auto controlla = [&](const kzero::Vehicle& m, const std::string& dove) {
        if (l.seats > m.seats + std::max(m.standing, 0))
            non_ammesso(Azione::Limite, "il limite " + std::to_string(l.seats) + " e' sopra i posti del mezzo " + m.code + dove + " (" +
                                            std::to_string(m.seats) + " a sedere e " + std::to_string(std::max(m.standing, 0)) + " in piedi)");
    };
    if (l.level == kzero::SeatLimitLevel::Vehicle) {
        controlla(*idx.vehicle(l.vehicle.code), "");
        return;
    }
    for (const kzero::ServiceCard& s : p.service_cards)
        for (const kzero::CardVersion& v : s.versions) {
            if (!periodi_in_comune(l.from, l.to, v.valid.from, v.valid.to)) continue;
            const bool tocca = l.level == kzero::SeatLimitLevel::Service
                                   ? s.client.code == l.client.code && kzero::card_service_of(p, s, v, idx) == l.service_number
                                   : s.id == l.giro.card_id;
            if (!tocca) continue;
            const kzero::Vehicle* m = nullptr;
            if (kzero::card_vehicle_state(v, idx, &m) == kzero::SeatsVehicle::Recognized) controlla(*m, " della scheda " + s.code);
        }
}

// Le schede che un limite tocca (per mostrare gli stati dei loro giri).
std::set<kzero::Code> schede_del_limite(const kzero::Package& p, const kzero::Index& idx, const kzero::SeatLimit& l) {
    std::set<kzero::Code> out;
    for (const kzero::ServiceCard& s : p.service_cards)
        for (const kzero::CardVersion& v : s.versions) {
            bool tocca = false;
            switch (l.level) {
                case kzero::SeatLimitLevel::Vehicle: {
                    const kzero::Vehicle* m = nullptr;
                    tocca = kzero::card_vehicle_state(v, idx, &m) == kzero::SeatsVehicle::Recognized && m->code == l.vehicle.code;
                    break;
                }
                case kzero::SeatLimitLevel::Service: tocca = s.client.code == l.client.code && kzero::card_service_of(p, s, v, idx) == l.service_number; break;
                case kzero::SeatLimitLevel::Giro: tocca = s.id == l.giro.card_id; break;
            }
            if (tocca) out.insert(s.code);
        }
    return out;
}

// Gli stati dei giri delle schede toccate nel periodo, prima e dopo (solo i giri toccati: con un giro, solo quello).
std::vector<StatoGiro> stati(const Lettura& prima, const Lettura& dopo, const std::set<kzero::Code>& schede, kzero::DateRange periodo,
                             const std::optional<kzero::GiroRef>& solo) {
    std::map<std::tuple<kzero::Code, int, int>, StatoGiro> m;
    std::vector<std::tuple<kzero::Code, int, int>> ordine;
    const auto raccogli = [&](const Lettura& l, bool e_prima) {
        const kzero::Index idx(l.pacchetto);
        for (const kzero::Code& c : schede) {
            const kzero::SeatsReport r = kzero::compute_seats(l.pacchetto, idx, periodo, c);
            for (const kzero::SeatsVersion& v : r.versions)
                for (const kzero::SeatsGiro& g : v.per_giro) {
                    if (solo && !kzero::giro_ref_matches(*solo, *v.card, g.giro.number, static_cast<int>(v.per_giro.size()))) continue;
                    const auto k = std::make_tuple(v.card->code, v.version->number, g.giro.number);
                    if (!m.count(k)) {
                        ordine.push_back(k);
                        m[k] = StatoGiro{v.card->code, v.version->number, g.giro.number, g.from, g.to, {}, {}};
                    }
                    std::vector<std::string>& s = e_prima ? m[k].prima : m[k].dopo;
                    for (const kzero::SeatsPeriod& pe : g.periods) {
                        const std::string x = nome_stato(pe.seats.state);
                        if (std::find(s.begin(), s.end(), x) == s.end()) s.push_back(x);
                    }
                }
        }
    };
    raccogli(prima, true);
    raccogli(dopo, false);
    std::vector<StatoGiro> out;
    for (const auto& k : ordine) out.push_back(m[k]);
    return out;
}

kzero::DateRange periodo_della_voce(const kzero::Package& p, kzero::Day dal, std::optional<kzero::Day> al) {
    return kzero::DateRange{std::max(dal, p.manifest.period.from), std::min(al ? *al : p.manifest.period.to, p.manifest.period.to)};
}

Calcolo calcola(Azione azione, const Lettura& vecchia, const Parametri& par, const std::vector<std::string>& righe) {
    if (!vecchia.forma_valida())
        throw ErroreKZero(Errore::PacchettoConErrori, "Il pacchetto ha errori nella forma dei file: prima vanno corretti (kzero controlla).");
    const kzero::Package& p = vecchia.pacchetto;
    const kzero::Index idx(p);
    Calcolo c;
    c.vecchia = vecchia;
    std::vector<kzero::SeatLimit> limiti = p.seat_limits;
    std::vector<kzero::GiroChoice> scelte = p.giro_choices;
    kzero::DateRange periodo{0, -1};
    std::optional<kzero::GiroRef> solo;
    if (di_limite(azione)) {
        const kzero::Day giorno = azione == Azione::LimiteChiuso ? *par.fino_al : *par.dal;
        kzero::SeatLimit l = cosa_del_limite(p, idx, par, giorno, azione);
        if (l.level == kzero::SeatLimitLevel::Giro) solo = l.giro;
        if (azione == Azione::Limite) {
            const kzero::GiriLines in = kzero::parse_giri_lines(righe, kzero::GiriLinesMode::Limit);
            if (in.fault != kzero::GiriLinesFault::None) errore_righe(in);
            l.seats = *in.seats;
            l.note = in.note;
            l.from = *par.dal;
            l.to = par.al;
            l.mark = kzero::ManualMark{par.riferimento, *par.data_sblocco};
            mai_sopra_i_posti(p, idx, l);
            for (const kzero::SeatLimit& x : limiti)
                if (stessa_cosa(x, l) && periodi_in_comune(x.from, x.to, l.from, l.to))
                    non_ammesso(azione, "c'e' gia' un limite per la stessa cosa che vale in uno di quei giorni (dal " + kzero::text_from_day(x.from) +
                                            "): prima chiuderlo (--fino-al) o toglierlo (--togli)");
            limiti.push_back(l);
            c.limite = l;
        } else {
            std::optional<std::size_t> quale;
            for (std::size_t i = 0; i < limiti.size(); ++i) {
                if (!stessa_cosa(limiti[i], l)) continue;
                if (azione == Azione::LimiteChiuso ? limiti[i].covers(*par.fino_al) : limiti[i].from == *par.dal) quale = i;
            }
            if (!quale)
                non_ammesso(azione, azione == Azione::LimiteChiuso ? "nessun limite per quella cosa vale il " + kzero::text_from_day(*par.fino_al) + ": niente da chiudere"
                                                                   : "nessun limite per quella cosa comincia il " + kzero::text_from_day(*par.dal));
            if (azione == Azione::LimiteChiuso) {
                limiti[*quale].to = *par.fino_al;
                c.limite = limiti[*quale];
            } else {
                c.limite = limiti[*quale];
                limiti.erase(limiti.begin() + static_cast<std::ptrdiff_t>(*quale));
            }
        }
        c.schede = schede_del_limite(p, idx, *c.limite);
        periodo = periodo_della_voce(p, c.limite->from, azione == Azione::LimiteChiuso ? std::nullopt : c.limite->to);
        c.nota = std::string("limite dei posti (") + nome_azione(azione) + "): " + nome_livello_limite(c.limite->level);
    } else {
        if (par.scheda.empty() || par.giro == 0)
            throw ErroreKZero(Errore::ParametroObbligatorio, "Una scelta e' per un giro di una scheda: --scheda e --giro.");
        const kzero::Day giorno = azione == Azione::SceltaChiusa ? *par.fino_al : *par.dal;
        const kzero::GiroRef g = giro_da(azione, p, idx, par, giorno);
        solo = g;
        const kzero::ServiceCard* s = scheda_da(p, par.scheda);
        c.schede.insert(s->code);
        if (azione == Azione::Scelta) {
            const kzero::GiriLines in = kzero::parse_giri_lines(righe, kzero::GiriLinesMode::Choice);
            if (in.fault != kzero::GiriLinesFault::None) errore_righe(in);
            kzero::GiroChoice x;
            x.giro = g;
            x.way = *in.way;
            if (in.vehicle) x.vehicle = kzero::Ref{*in.vehicle, {}};
            x.from = *par.dal;
            x.to = par.al;
            x.mark = kzero::ManualMark{par.riferimento, *par.data_sblocco};
            x.user = par.utente;
            for (const kzero::GiroChoice& o : scelte)
                if (o.giro.card_id == g.card_id && o.giro.giro == g.giro && o.giro.giri == g.giri && periodi_in_comune(o.from, o.to, x.from, x.to))
                    non_ammesso(azione, "c'e' gia' una scelta per quel giro che vale in uno di quei giorni (dal " + kzero::text_from_day(o.from) +
                                            "): prima chiuderla (--fino-al) o toglierla (--togli)");
            periodo = periodo_della_voce(p, x.from, x.to);
            // Il mezzo piu' grande (D12): se scritto, dell'azienda (o in prestito a lei in tutti quei giorni), non ipotetico, con abbastanza
            // posti per tutti quelli a bordo del giro in quei giorni.
            if (x.vehicle) {
                const kzero::Vehicle* m = idx.vehicle(x.vehicle->code);
                if (!m) non_ammesso(azione, "il mezzo '" + x.vehicle->code + "' non c'e' nel pacchetto (mezzi.json)");
                const kzero::SeatsReport r = kzero::compute_seats(p, idx, periodo, s->code);
                int serve = 0;
                std::vector<kzero::Day> giorni;
                for (const kzero::SeatsVersion& v : r.versions)
                    for (const kzero::SeatsGiro& gg : v.per_giro)
                        if (kzero::giro_ref_matches(g, *s, gg.giro.number, static_cast<int>(v.per_giro.size())))
                            for (const kzero::SeatsPeriod& pe : gg.periods) {
                                serve = std::max(serve, pe.seats.prudent);
                                giorni.insert(giorni.end(), pe.days.begin(), pe.days.end());
                            }
                const kzero::Vehicle* attuale = nullptr;
                if (const kzero::CardVersion* v = kzero::card_version_on(*s, giorno)) kzero::card_vehicle_state(*v, idx, &attuale);
                const std::vector<const kzero::Vehicle*> adatti = kzero::bigger_vehicles(p, idx, *s, attuale, serve, giorni);
                if (std::find(adatti.begin(), adatti.end(), m) == adatti.end())
                    non_ammesso(azione, "il mezzo " + m->code + " non va bene per il giro: serve un mezzo dell'azienda del contratto (o in prestito a "
                                        "lei in tutti quei giorni), non ipotetico, diverso da quello della scheda, con almeno " + std::to_string(serve) +
                                        " posti (chi e' a bordo, il conto piu' prudente)");
            }
            scelte.push_back(x);
            c.scelta = x;
        } else {
            std::optional<std::size_t> quale;
            for (std::size_t i = 0; i < scelte.size(); ++i) {
                const kzero::GiroChoice& o = scelte[i];
                if (o.giro.card_id != g.card_id || o.giro.giro != g.giro || o.giro.giri != g.giri) continue;
                if (azione == Azione::SceltaChiusa ? o.covers(*par.fino_al) : o.from == *par.dal) quale = i;
            }
            if (!quale)
                non_ammesso(azione, azione == Azione::SceltaChiusa ? "nessuna scelta per quel giro vale il " + kzero::text_from_day(*par.fino_al) + ": niente da chiudere"
                                                                   : "nessuna scelta per quel giro comincia il " + kzero::text_from_day(*par.dal));
            if (azione == Azione::SceltaChiusa) {
                scelte[*quale].to = *par.fino_al;
                c.scelta = scelte[*quale];
            } else {
                c.scelta = scelte[*quale];
                scelte.erase(scelte.begin() + static_cast<std::ptrdiff_t>(*quale));
            }
            periodo = periodo_della_voce(p, c.scelta->from, azione == Azione::SceltaChiusa ? std::nullopt : c.scelta->to);
        }
        c.nota = std::string("scelta sul giro (") + nome_azione(azione) + "): " + s->code + ", giro " + std::to_string(g.giro);
    }
    c.nuova = elenco::con_documento(vecchia, kFileGiri, documento_giri(limiti, scelte));
    // "Per ora salgono tutti" non vale oltre i posti del mezzo (ne' senza i posti: non si puo' verificare): rifiutata.
    if (azione == Azione::Scelta && c.scelta->way == kzero::GiroWay::AllBoard) {
        const kzero::Index nidx(c.nuova.pacchetto);
        const kzero::ServiceCard* s = scheda_da(c.nuova.pacchetto, par.scheda);
        const kzero::SeatsReport r = kzero::compute_seats(c.nuova.pacchetto, nidx, periodo, s->code);
        int oltre = 0, senza = 0;
        std::optional<kzero::Day> primo;
        for (const kzero::SeatsVersion& v : r.versions)
            for (const kzero::SeatsGiro& gg : v.per_giro) {
                if (!kzero::giro_ref_matches(c.scelta->giro, *s, gg.giro.number, static_cast<int>(v.per_giro.size()))) continue;
                for (const kzero::SeatsPeriod& pe : gg.periods) {
                    const bool no = pe.seats.choice_invalid || pe.seats.state == kzero::SeatsState::NotComputable;
                    if (!no) continue;
                    (pe.seats.choice_invalid ? oltre : senza) += static_cast<int>(pe.days.size());
                    if (!primo || pe.days.front() < *primo) primo = pe.days.front();
                }
            }
        if (oltre > 0)
            non_ammesso(azione, "\"per ora salgono tutti\" non e' ammessa oltre i posti del mezzo: il giro e' oltre in " + std::to_string(oltre) +
                                    (oltre == 1 ? " giorno" : " giorni") + " (il primo e' il " + kzero::text_from_day(*primo) +
                                    "). Le strade: un secondo giro o un mezzo piu' grande");
        if (senza > 0)
            non_ammesso(azione, "\"per ora salgono tutti\" vuole i posti del mezzo, e in " + std::to_string(senza) + (senza == 1 ? " giorno" : " giorni") +
                                    " il mezzo della scheda non e' riconosciuto (il primo e' il " + kzero::text_from_day(*primo) +
                                    "): non si puo' verificare che stiano tutti nei posti");
    }
    if (periodo.from <= periodo.to) c.giri = stati(c.vecchia, c.nuova, c.schede, periodo, solo);
    return c;
}

Risultato uscita(Azione azione, const DefinizioneComando& comando, const Parametri& par, const Calcolo& c, bool scritto,
                 const cassaforte::Riepilogo& r, std::size_t voci, const std::vector<accesso::AvvisoMostrato>& avvisi) {
    const Visibilita v{par.includi_dati_personali, par.includi_dati_particolari};
    // Gli avvisi sui posti e sui dati di giri.json delle schede toccate, sul pacchetto nuovo.
    std::vector<kzero::Problem> tutti;
    const kzero::Index idx(c.nuova.pacchetto);
    kzero::check_seats(c.nuova.pacchetto, idx, tutti);
    tutti = kzero::group_by_days(std::move(tutti));
    const Presentatore pr(&c.nuova.pacchetto, &c.nuova.versioni, v);
    struct Problema {
        std::string codice, livello, messaggio;
    };
    std::vector<kzero::Problem> suoi;
    for (kzero::Problem& p : tutti) {
        bool suo = p.where.file == kFileGiri;
        for (const kzero::Param& x : p.params) suo = suo || (x.name == "scheda" && c.schede.count(x.text));
        if (suo) suoi.push_back(std::move(p));
    }
    // K-043: la regola di kzero controlla (problemi_mostrati.hpp), con i controlli di check_seats.
    const ProblemiMostrati f = problemi_mostrati(suoi, controlli_di(kzero::kSeatsReportChecks, kzero::kGiriDataChecks), c.nuova, v);
    std::vector<Problema> problemi;
    for (const std::size_t i : f.mostrati) {
        const DefinizioneControllo& d = definizione_controllo(suoi[i].check);
        problemi.push_back({d.codice, nome_livello(d.livello), pr.messaggio(suoi[i])});
    }
    if (par.formato == Formato::Json) {
        Json j = documento(comando.schema);
        j["comando"] = comando.nome;
        j["utente"] = par.utente;
        j["azione"] = nome_azione(azione);
        j["scritto"] = scritto;
        j["riferimento"] = par.riferimento.empty() ? Json(nullptr) : Json(par.riferimento);
        j["data"] = par.data_sblocco ? Json(kzero::text_from_day(*par.data_sblocco)) : Json(nullptr);
        j["limite"] = c.limite ? limite_json(*c.limite) : Json(nullptr);
        j["scelta"] = c.scelta ? scelta_json(*c.scelta) : Json(nullptr);
        Json gj = Json::array();
        for (const StatoGiro& g : c.giri)
            gj.push_back({{"scheda", g.scheda}, {"versione", g.versione}, {"giro", g.giro}, {"partenza", kzero::text_from_minutes(g.partenza)},
                          {"arrivo", kzero::text_from_minutes(g.arrivo)}, {"stati_prima", g.prima}, {"stati_dopo", g.dopo}});
        j["giri"] = gj;
        Json pj = Json::array();
        for (const Problema& p : problemi) pj.push_back({{"codice", p.codice}, {"livello", p.livello}, {"messaggio", p.messaggio}});
        j["problemi"] = pj;
        j["problemi_riservati"] = problemi_riservati_json(f.errori_riservati, f.avvisi_riservati);
        j["non_verificato"] = non_verificato_json(f.non_verificati);
        Json av = Json::array();
        for (const accesso::AvvisoMostrato& a : avvisi)
            av.push_back({{"codice", a.codice.empty() ? Json(nullptr) : Json(a.codice)}, {"messaggio", a.messaggio}});
        j["avvisi"] = av;
        j["cassaforte"] = {{"id", r.id}, {"generazione", r.generazione}, {"voci_registro", voci}};
        return {testo_json(j), 0};
    }
    std::string t = scritto ? "" : "Anteprima (niente e' stato scritto: per scrivere, --scrivi).\n";
    const auto periodo = [](kzero::Day da, std::optional<kzero::Day> a) {
        return "dal " + kzero::text_from_day(da) + (a ? " al " + kzero::text_from_day(*a) : std::string(" senza fine"));
    };
    if (c.limite) {
        const kzero::SeatLimit& l = *c.limite;
        const std::string cosa = l.level == kzero::SeatLimitLevel::Vehicle   ? "del mezzo " + l.vehicle.code
                                 : l.level == kzero::SeatLimitLevel::Service ? "del servizio " + l.service_number + " del committente " + l.client.code
                                                                             : "del giro " + std::to_string(l.giro.giro) + " della scheda " + l.giro.card_id +
                                                                                   " (scritto sulla versione " + std::to_string(l.giro.version) + ", " +
                                                                                   std::to_string(l.giro.giri) + (l.giro.giri == 1 ? " giro)" : " giri)");
        t += std::string(azione == Azione::Limite ? "Limite dei posti scritto" : azione == Azione::LimiteChiuso ? "Limite dei posti chiuso" : "Limite dei posti tolto") +
             ": " + std::to_string(l.seats) + " posti " + cosa + ", " + periodo(l.from, l.to) + " (" + l.mark.reference + ", " +
             kzero::text_from_day(l.mark.date) + ")" + (l.note.empty() ? "" : "; nota: \"" + l.note + "\"") +
             ". L'accompagnatore e chi viene da altre schede sono dentro il limite.\n";
    }
    if (c.scelta) {
        const kzero::GiroChoice& s = *c.scelta;
        t += std::string(azione == Azione::Scelta ? "Scelta scritta" : azione == Azione::SceltaChiusa ? "Scelta chiusa" : "Scelta tolta") + ": " +
             testo_strada(s.way) + (s.vehicle ? ", il mezzo " + s.vehicle->code : std::string()) + ", per il giro " + std::to_string(s.giro.giro) +
             " della scheda " + s.giro.card_id + " (scritto sulla versione " + std::to_string(s.giro.version) + "), " + periodo(s.from, s.to) +
             " (" + s.mark.reference + ", " + kzero::text_from_day(s.mark.date) + ", utente " + s.user +
             "). La scheda non cambia: la scelta serve alle schede proposte e al calcolo.\n";
    }
    for (const StatoGiro& g : c.giri) {
        const auto lista = [](const std::vector<std::string>& v) {
            std::string x;
            for (std::string s : v) {
                std::replace(s.begin(), s.end(), '_', ' ');
                x += (x.empty() ? "" : ", ") + s;
            }
            return x.empty() ? std::string("nessun giorno") : x;
        };
        t += "  Scheda " + g.scheda + ", versione " + std::to_string(g.versione) + ", " + std::to_string(g.giro) + "o giro " +
             kzero::text_from_minutes(g.partenza) + "-" + kzero::text_from_minutes(g.arrivo) + ": prima " + lista(g.prima) + "; dopo " +
             lista(g.dopo) + ".\n";
    }
    for (const Problema& p : problemi) t += (p.livello == "errore" ? "Errore " : "Avviso ") + p.codice + ": " + p.messaggio + "\n";
    t += riga_problemi_riservati(f.errori_riservati, f.avvisi_riservati);
    t += righe_non_verificati(f.non_verificati, false);
    t += "Cassaforte " + r.id + ", chiusura numero " + std::to_string(r.generazione) + "; registro degli accessi: " + std::to_string(voci) +
         (voci == 1 ? " voce.\n" : " voci.\n");
    for (const accesso::AvvisoMostrato& a : avvisi) t += "Avviso" + (a.codice.empty() ? "" : " " + a.codice) + ": " + a.messaggio + "\n";
    return {t, 0};
}

Risultato esegui_scrittura(bool limite, const DefinizioneComando& comando, const Parametri& par) {
    const fs::path cartella(par.argomenti.at(0));
    const bool scrivere = !par.scrivi.empty();
    if (scrivere) elenco::stessa_cartella(cartella.string(), par.scrivi);
    if (par.togli && par.fino_al)
        throw ErroreKZero(Errore::ParametriIncompatibili, "--togli e --fino-al non vanno insieme: togliere una voce scritta per errore, o chiuderne una.");
    const Azione azione = limite ? (par.togli ? Azione::LimiteTolto : par.fino_al ? Azione::LimiteChiuso : Azione::Limite)
                                 : (par.togli ? Azione::SceltaTolta : par.fino_al ? Azione::SceltaChiusa : Azione::Scelta);
    const bool nuova = azione == Azione::Limite || azione == Azione::Scelta;
    if (nuova && (par.riferimento.empty() || !par.data_sblocco))
        throw ErroreKZero(Errore::ParametroObbligatorio, "Ogni limite o scelta vuole --riferimento (es. chi l'ha decisa e quando) e --data (scritta da "
                                                         "chi la scrive).");
    if (!par.fino_al && !par.dal)
        throw ErroreKZero(Errore::ParametroObbligatorio, "Serve --dal: da quando vale (con --togli: quale voce togliere, quella che comincia quel giorno).");
    if (par.dal && par.al && *par.al < *par.dal) throw ErroreKZero(Errore::ValoreScrittoMale, "--al e' prima di --dal.");
    const ManifestoLetto manifesto = accesso::manifesto_con_cassaforte(cartella);
    elenco::permessi_prima_della_password(cartella, par.utente, comando.nome);
    const auto ingresso = accesso::ingresso(par);
    const cripto::Segreto password = accesso::chiedi_password(*ingresso, par.utente);
    cripto::niente_core_dump();
    // I valori dopo la password, prima di aprire la cassaforte.
    std::vector<std::string> righe;
    if (azione == Azione::Limite)
        righe = righe_dall_ingresso("Scrivi i posti (posti: 15) e, se serve, una nota (nota: ...); una riga vuota per finire.\n");
    else if (azione == Azione::Scelta)
        righe = righe_dall_ingresso("Scrivi la strada (strada: secondo_giro, mezzo_piu_grande o salgono_tutti) e, con il mezzo piu' grande, se lo sai, "
                                    "il mezzo (mezzo: ...); una riga vuota per finire.\n");
    if (!scrivere) {
        accesso::Apertura a = accesso::apri(cartella, manifesto, par.utente, password, comando.nome,
                                            Visibilita{par.includi_dati_personali, par.includi_dati_particolari},
                                            std::string("anteprima dei giri (") + nome_azione(azione) + ")", accesso::ambiente());
        elenco::permessi(a.cassaforte.permessi(), par.utente, comando.nome);
        const ValoriCassaforte v = chiusura::valori_di(a.cassaforte);
        const Calcolo c = calcola(azione, leggi_pacchetto(CartellaSuDisco(cartella), &v), par, righe);
        const cassaforte::Riepilogo r = a.cassaforte.riepilogo();
        return uscita(azione, comando, par, c, false, r, a.registro.voci.size(), elenco::avvisi_di(r, par.utente));
    }
    std::optional<Calcolo> calcolo;
    const cassaforte::Riepilogo r = elenco::scrivi(cartella, manifesto, par.utente, password, comando.nome, [&](const Lettura& vecchia) {
        calcolo = calcola(azione, vecchia, par, righe);
        return std::make_pair(calcolo->nuova, calcolo->nota);
    });
    return uscita(azione, comando, par, *calcolo, true, r, r.registro_voci, elenco::avvisi_di(r, par.utente));
}

}  // namespace

Risultato esegui_limite_posti(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(true, c, p); }
Risultato esegui_scelta_giro(const DefinizioneComando& c, const Parametri& p) { return esegui_scrittura(false, c, p); }

}  // namespace kzero::api
