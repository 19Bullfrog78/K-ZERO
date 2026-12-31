// K-Zero API - comando "giornata": i turni di un giorno del pacchetto (chi li fa e da dove viene l'assegnazione, con
// quale mezzo, corse e attivita' in ordine, tempi fermi, km), tutti oppure di una persona o di un mezzo, in testo o in
// JSON. Il documento JSON si costruisce gia' filtrato secondo le classi dei dati (vista.hpp); il testo si scrive da
// quel documento, cosi' il filtro e' lo stesso per le due uscite.
// Se il pacchetto ha errori nei dati la giornata non si mostra (risultati falsati sono peggio di nessun risultato):
// errore K-ERR-018, che rimanda a kzero controlla. Gli avvisi non bloccano.
#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "accesso.hpp"
#include "annullate_testi.hpp"
#include "preavvisi_testi.hpp"
#include "controllo.hpp"
#include "errori.hpp"
#include "esecutori.hpp"
#include "turni.hpp"
#include "orari.hpp"
#include "vista.hpp"

namespace kzero::api {

namespace {

// --- Etichette --------------------------------------------------------------------------------------------------

const char* nome_ruolo(kzero::ShiftRole r) {
    switch (r) {
        case kzero::ShiftRole::Driver: return "autista";
        case kzero::ShiftRole::Escort: return "assistente";
        case kzero::ShiftRole::SecondDriver: return "secondo_autista";
    }
    return "?";
}

// Giorno della settimana come nei file dei dati (senza apostrofo).
const char* chiave_giorno(kzero::Weekday g) {
    switch (g) {
        case kzero::Weekday::Monday: return "lunedi";
        case kzero::Weekday::Tuesday: return "martedi";
        case kzero::Weekday::Wednesday: return "mercoledi";
        case kzero::Weekday::Thursday: return "giovedi";
        case kzero::Weekday::Friday: return "venerdi";
        case kzero::Weekday::Saturday: return "sabato";
        case kzero::Weekday::Sunday: return "domenica";
    }
    return "?";
}

const char* modo_persona(kzero::PersonSource s) {
    switch (s) {
        case kzero::PersonSource::Rotation: return "rotazione";
        case kzero::PersonSource::Fixed: return "servizio_fisso";
        case kzero::PersonSource::Day: return "giorno";
        case kzero::PersonSource::None: break;
    }
    return "nessuno";
}

const char* modo_mezzo(kzero::VehicleSource s) {
    switch (s) {
        case kzero::VehicleSource::Shift: return "turno";
        case kzero::VehicleSource::Usual: return "abituale";
        case kzero::VehicleSource::Day: return "giorno";
        case kzero::VehicleSource::None: break;
    }
    return "nessuno";
}


// --- Il documento JSON ------------------------------------------------------------------------------------------

// K-014: il perche' di un turno scoperto o senza mezzo per un fatto con le date (riservatezza.hpp).
enum class Motivo { Visibile, Riservato, NonVerificato };

// K-017: perche' un risultato del turno non e' verificato.
constexpr const char* kDipendeDalTipo = "dipende dal tipo di servizio (dato particolare)";

class Giornata {
public:
    Giornata(const kzero::Planner& piano, const Vista& vista, kzero::Day giorno, Motivo motivo)
        : piano_(piano), idx_(piano.index()), vista_(vista), preavvisi_(piano.package(), idx_), giorno_(giorno), motivo_(motivo) {}

    // Dove e' scritta un'assegnazione, filtrata come le posizioni dei problemi (riservatezza.hpp): di base non entra mai
    // in un dato personale o particolare; null se non si puo' mostrare.
    Json posizione(const kzero::Source& s) const {
        const PosizioneMostrata p = vista_.posizione(s);
        if (p.posizione.file.empty()) return Json(nullptr);
        Json j = Json::object();
        j["file"] = p.posizione.file;
        j["puntatore"] = p.posizione.pointer;
        return j;
    }

    // Un luogo: codice e nome, filtrato secondo la classe (la casa di chi va in un luogo sensibile vale come dato
    // particolare: vista.campo, riservatezza.hpp).
    Json luogo(const kzero::Code& codice) const {
        Json j = Json::object();
        j["codice"] = codice;
        const kzero::Place* l = idx_.place(codice);
        j["nome"] = l ? vista_.campo(l->src, "nome", l->name, l->code) : Json(nullptr);
        return j;
    }

    Json calendario(const kzero::Code& codice) const {
        Json j = Json::object();
        j["codice"] = codice;
        const kzero::Calendar* c = idx_.calendar(codice);
        j["nome"] = c && !c->name.empty() ? Json(c->name) : Json(nullptr);
        j["giorni_nel_periodo"] = piano_.days().count(codice);
        return j;
    }

    Json persona(const kzero::Person& x) const {
        Json j = Json::object();
        j["codice"] = x.code;
        j["nome"] = x.name.empty() ? Json(nullptr) : vista_.campo(x.src, "nome", x.name, x.code);
        j["azienda"] = x.company.code;
        j["ipotetica"] = x.hypothetical;
        return j;
    }

    static Json mezzo(const kzero::Vehicle& v) {
        Json j = Json::object();
        j["codice"] = v.code;
        j["azienda"] = v.company.code;
        j["targa"] = v.plate;
        j["categoria"] = nome_categoria_mezzo(v.category);
        j["posti"] = v.seats;
        j["posti_in_piedi"] = v.standing;
        j["uso"] = v.use ? Json(v.use->code) : Json(nullptr);
        j["scorta"] = v.spare;
        j["ipotetico"] = v.hypothetical;
        return j;
    }

    // "P-A", oppure "P-A (Rossi Mario)" con i dati personali.
    std::string rif_persona(const kzero::Person& x) const {
        if (x.name.empty() || !vista_.visibilita().personali) return x.code;
        return x.code + " (" + x.name + ")";
    }
    static std::string rif_mezzo(const kzero::Vehicle& v) { return v.code + " (" + v.plate + ")"; }

    // Perche' la persona prevista non fa il turno quel giorno. I fatti sulle persone (assenze, disponibilita',
    // abilitazioni, autorizzazioni) sono dati personali: di base il motivo non si dice.
    // Senza i dati particolari, il motivo di un fatto con le date non si dice (K-014): lo stesso testo per tutti.
    std::string senza_motivo() const {
        return motivo_ == Motivo::NonVerificato
                   ? " non puo' farlo; il motivo non e' verificato (servono i dati particolari, che l'utente non puo' aprire)."
                   : " non puo' farlo; il motivo e' riservato, perche' puo' dipendere dal tipo di servizio (dato particolare; "
                     "--includi-dati-particolari).";
    }

    std::string motivo_persona(const kzero::ShiftDay& sd) const {
        if (!sd.planned) return "nessuna rotazione, servizio fisso o assegnazione del singolo giorno lo assegna a una persona.";
        const std::string chi = "la persona prevista " + rif_persona(*sd.planned);
        if (motivo_ != Motivo::Visibile && sd.person_impediment != kzero::PersonImpediment::None)
            return chi + senza_motivo() + " Rimedio: un'assegnazione del singolo giorno.";
        const bool personali = vista_.visibilita().personali;
        switch (sd.person_impediment) {
            case kzero::PersonImpediment::LoanNotValid:
                return "il prestito della persona prevista " + rif_persona(*sd.planned) + " all'azienda " + sd.shift->company.code +
                       " non vale quel giorno. Rimedio: un'assegnazione del singolo giorno.";
            case kzero::PersonImpediment::Absent:
                if (personali) return chi + " e' assente (" + sd.absence->type.code + "). Rimedio: un'assegnazione del singolo giorno.";
                break;
            case kzero::PersonImpediment::OutsideAvailability:
                if (personali) return chi + " non e' disponibile in quegli orari. Rimedio: un'assegnazione del singolo giorno.";
                break;
            case kzero::PersonImpediment::LicenceExpired:
                if (personali)
                    return "l'abilitazione " + sd.licence->type.code + " della persona prevista " + rif_persona(*sd.planned) +
                           " e' scaduta. Rimedio: un'assegnazione del singolo giorno.";
                break;
            case kzero::PersonImpediment::AuthorizationExpired:
                if (personali)
                    return "l'autorizzazione del committente " + sd.authorization->client.code + " della persona prevista " +
                           rif_persona(*sd.planned) + " e' scaduta. Rimedio: un'assegnazione del singolo giorno.";
                break;
            case kzero::PersonImpediment::None: return chi + " non fa il turno.";
        }
        return chi + " non puo' farlo (dati personali: riservati). Rimedio: un'assegnazione del singolo giorno.";
    }

    // Perche' un turno da autista che impegna un mezzo quel giorno non ne ha uno.
    std::string motivo_mezzo(const kzero::ShiftDay& sd) const {
        const kzero::Vehicle* v = sd.planned_vehicle;
        const std::string rimedio = " Rimedio: un'assegnazione del singolo giorno con un altro mezzo.";
        if (motivo_ != Motivo::Visibile && sd.vehicle_impediment != kzero::VehicleImpediment::None)
            return "il mezzo previsto " + rif_mezzo(*v) + senza_motivo() + rimedio;
        switch (sd.vehicle_impediment) {
            case kzero::VehicleImpediment::Stopped:
                return "il mezzo " + rif_mezzo(*v) + " e' in fermo (" + sd.stop->type.code + ")." + rimedio;
            case kzero::VehicleImpediment::UseNotAuthorized:
                return "l'autorizzazione del mezzo " + rif_mezzo(*v) + " all'uso " + sd.use_authorization->use.code +
                       " (distrazione) non vale quel giorno." + rimedio;
            case kzero::VehicleImpediment::LoanNotValid:
                return "il prestito del mezzo " + rif_mezzo(*v) + " all'azienda " + sd.shift->company.code + " non vale quel giorno." +
                       rimedio;
            case kzero::VehicleImpediment::None: break;
        }
        switch (sd.version->vehicle_mode) {
            case kzero::ShiftVehicleMode::ToAssign:
                return "il mezzo e' da assegnare e nessuna assegnazione del singolo giorno gliene da' uno.";
            case kzero::ShiftVehicleMode::Usual:
                if (!sd.person) return "il turno usa il mezzo abituale di chi lo fa, ma e' scoperto.";
                return "il turno usa il mezzo abituale di chi lo fa, ma " + rif_persona(*sd.person) + " non ne ha uno.";
            default: break;
        }
        return "nessun mezzo.";
    }

    Json elemento(const kzero::PlannedItem& it, kzero::Minutes fermo_prima, const kzero::Shift& s) const {
        Json j = Json::object();
        if (!it.trip) {
            const kzero::ShiftActivity& a = it.item->activity;
            const kzero::CompanySettings* impostazioni = idx_.settings(s.company.code);
            const kzero::ActivityType* tipo =
                impostazioni ? kzero::CompanySettings::find_in(impostazioni->activities, a.type.code) : nullptr;
            j["tipo"] = "attivita";
            j["attivita"] = a.type.code;
            j["nome"] = tipo && !tipo->name.empty() ? Json(tipo->name) : Json(nullptr);
            j["luogo"] = luogo(a.place.code);
            j["verso"] = a.to_place ? luogo(a.to_place->code) : Json(nullptr);
            j["inizio"] = orario(it.start);
            j["fine"] = orario(it.end);
            j["fermo_prima_minuti"] = fermo_prima;
            j["km_vuoti"] = arrotonda(it.empty_km, 3);
            j["usa_il_mezzo"] = it.uses_vehicle;
            j["nota"] = a.note.empty() ? Json(nullptr) : Json(a.note);
            if (it.cancelled) j["annullata"] = annullate::stato(it.cancelled->state);
            if (it.moved()) j["ora_solita"] = orario(it.usual_start);
            return j;
        }
        const kzero::Trip& t = *it.trip;
        j["tipo"] = "corsa";
        j["corsa"] = t.code;
        j["nome"] = t.name.empty() ? Json(nullptr) : Json(t.name);
        j["intera"] = it.whole;
        j["inizio"] = orario(it.start);
        j["fine"] = orario(it.end);
        j["fermo_prima_minuti"] = fermo_prima;
        // K-022 (giornata 6): i km di un pezzo di una corsa da scheda i cui capi non hanno km non si sanno: null, mai 0.
        j["km_pieni"] = it.km_known ? Json(arrotonda(it.loaded_km, 3)) : Json(nullptr);
        j["km_vuoti"] = it.km_known ? Json(arrotonda(it.empty_km, 3)) : Json(nullptr);
        Json servizi = Json::array();
        bool non_noti = false;
        const kzero::Contract* primo_contratto = nullptr;
        for (const kzero::Ref& r : t.services) {
            const kzero::Service* sv = idx_.service(r.code);
            Json x = Json::object();
            x["codice"] = r.code;
            x["nome"] = sv && !sv->name.empty() ? Json(sv->name) : Json(nullptr);
            x["tipo"] = sv ? vista_.tipo_servizio(*sv) : Json(nullptr);
            const kzero::Contract* c = sv ? idx_.contract(sv->contract.code) : nullptr;
            if (c && !primo_contratto) primo_contratto = c;
            x["contratto"] = sv ? Json(sv->contract.code) : Json(nullptr);
            x["committente"] = c ? Json(c->client.code) : Json(nullptr);
            // K-012 (giornata versione 4): il nome del committente; di un privato e' personale (o legato a un luogo sensibile).
            x["nome_committente"] = c ? vista_.nome_committente(idx_.client(c->client.code)) : Json(nullptr);
            servizi.push_back(x);
            if (sv)
                for (const auto& g : sv->groups) non_noti = non_noti || g.counts == kzero::CountKind::Unknown;
        }
        j["servizi"] = servizi;
        // K-011 aggiunta 1: il modo della corsa per l'azienda del turno (OUT o tachigrafo, forzatura, dichiarazione).
        j["modo"] = vista_.modo_corsa(kzero::trip_mode(t, idx_.settings(s.company.code), idx_, giorno_));
        j["calendario"] = calendario(t.calendar.code);
        // Chi fornisce l'assistente a bordo: il turno, se lo dice; altrimenti il contratto, se a bordo c'e' l'assistente.
        bool a_bordo = it.item->trip.escort.has_value();
        for (const kzero::Passage& ps : t.passages) a_bordo = a_bordo || ps.assistant != kzero::AssistantMove::None;
        const auto fornitore = [](kzero::EscortProvider f) { return f == kzero::EscortProvider::Company ? "azienda" : "committente"; };
        if (it.item->trip.escort) j["assistente"] = fornitore(*it.item->trip.escort);
        else if (a_bordo && primo_contratto) j["assistente"] = fornitore(primo_contratto->escort_provider);
        else j["assistente"] = nullptr;
        const std::vector<kzero::OnBoardAfter> bordo = kzero::on_board(t, idx_);
        Json passaggi = Json::array();
        for (std::size_t k = it.from; k <= it.to && k < t.passages.size(); ++k) {
            const kzero::Passage& ps = t.passages[k];
            Json y = Json::object();
            y["orario"] = orario(ps.time);
            y["partenza"] = ps.departure ? Json(orario(*ps.departure)) : Json(nullptr);
            const Json l = luogo(ps.place.code);
            y["luogo"] = l.at("codice");
            y["nome_luogo"] = l.at("nome");
            y["transito"] = ps.transit;
            int salgono = 0, scendono = 0;
            for (const auto& c : ps.persons) {
                salgono += c.boarding;
                scendono += c.alighting;
            }
            y["salgono"] = salgono;
            y["scendono"] = scendono;
            // I km di un passaggio sono quelli dal passaggio precedente: al primo passaggio del pezzo non contano. K-022: in un pezzo
            // con i km non noti, null (sulla scheda i km di una riga possono venire da prima del pezzo).
            y["km_pieni"] = !it.km_known ? Json(nullptr) : k == it.from || it.cancelled ? Json(0.0) : Json(arrotonda(ps.loaded_km.value_or(0.0), 3));
            y["km_vuoti"] = !it.km_known ? Json(nullptr) : k == it.from || it.cancelled ? Json(0.0) : Json(arrotonda(ps.empty_km.value_or(0.0), 3));
            y["assistente"] = ps.assistant == kzero::AssistantMove::Boards    ? Json("sale")
                              : ps.assistant == kzero::AssistantMove::Alights ? Json("scende")
                                                                              : Json(nullptr);
            Json trasbordi = Json::array();
            for (const auto& h : ps.transfers)
                trasbordi.push_back({{"codice", h.code},
                                     {"azione", h.action == kzero::TransferAction::Deliver ? "consegna" : "ricezione"},
                                     {"persone", h.persons}});
            y["trasbordi"] = trasbordi;
            y["a_bordo"] = non_noti ? Json(nullptr) : Json(bordo[k].total);
            passaggi.push_back(y);
        }
        j["passaggi"] = passaggi;
        if (it.cancelled) j["annullata"] = annullate::stato(it.cancelled->state);   // K-048: solo quando c'e'
        else if (Json p = preavvisi::della_corsa(preavvisi_.on(t.code, giorno_)); !p.empty()) j["preavvisi"] = std::move(p);
        return j;
    }

    Json turno(const kzero::ShiftDay& sd) const {
        const kzero::Shift& s = *sd.shift;
        const kzero::ShiftVersion& v = *sd.version;   // K-047: quella del giorno. Il suo numero lo dice kzero turni --data
        Json j = Json::object();
        j["codice"] = s.code;
        j["nome"] = s.name.empty() ? Json(nullptr) : Json(s.name);
        j["azienda"] = s.company.code;
        j["ruolo"] = nome_ruolo(s.role);
        j["calendario"] = calendario(v.calendar.code);
        j["giorni_nel_periodo"] = piano_.shift_days(s);
        j["inizio"] = sd.stays_home ? Json(nullptr) : Json(orario(sd.start));   // K-048: "non viene": nessuna ora
        j["fine"] = sd.stays_home ? Json(nullptr) : Json(orario(sd.end));
        j["durata_minuti"] = sd.stays_home ? 0 : sd.end - sd.start;
        if (Json a = annullate::turno_json(sd, vista_.visibilita().personali); !a.is_null()) j["annullate"] = std::move(a);
        if (Json p = preavvisi::del_turno(sd, preavvisi_); !p.empty()) j["preavvisi"] = std::move(p);
        j["luogo_inizio"] = luogo(v.start_place.code);
        j["luogo_fine"] = luogo(v.end_place.code);

        // K-017: un risultato non verificato (dipende dal tipo di servizio, che l'utente non puo' aprire) e' null; si vedono la
        // persona e il mezzo previsti.
        j["non_verificato"] = sd.verified() ? Json(nullptr)
                                            : Json{{"persona", !sd.person_verified}, {"mezzo", !sd.vehicle_verified},
                                                   {"a_bordo", !sd.aboard_verified}, {"motivo", kDipendeDalTipo}};
        j["persona"] = sd.person && sd.person_verified ? persona(*sd.person) : Json(nullptr);
        Json assegnazione = Json::object();
        assegnazione["modo"] = modo_persona(sd.person_source);
        if (sd.person_source == kzero::PersonSource::Rotation) {
            assegnazione["rotazione"] = sd.rotation.rotation->code;
            assegnazione["passo"] = sd.rotation.step + 1;
        }
        if (sd.person_source == kzero::PersonSource::Fixed) assegnazione["servizio_fisso"] = sd.fixed->code;
        assegnazione["posizione"] = sd.person_source == kzero::PersonSource::None ? Json(nullptr) : posizione(sd.person_position());
        j["assegnazione"] = assegnazione;
        j["persona_prevista"] = sd.planned && (sd.planned != sd.person || !sd.person_verified) ? persona(*sd.planned) : Json(nullptr);
        const bool scoperto = sd.uncovered() && sd.any_real();   // K-048: con sole cose annullate non c'e' niente da coprire
        j["scoperto"] = sd.person_verified ? Json(scoperto) : Json(nullptr);
        j["motivo_scoperto"] = sd.person_verified && scoperto ? Json(motivo_persona(sd)) : Json(nullptr);

        const bool impegna_il_mezzo = s.role == kzero::ShiftRole::Driver && v.vehicle_mode != kzero::ShiftVehicleMode::None &&
                                      sd.vehicle_start.has_value();
        j["mezzo"] = sd.vehicle && sd.vehicle_verified ? mezzo(*sd.vehicle) : Json(nullptr);
        j["mezzo_da"] = modo_mezzo(sd.vehicle_source);
        // Il mezzo scritto nel turno, quando quel giorno un'assegnazione del singolo giorno ne da' un altro.
        j["mezzo_del_turno"] = sd.vehicle_source == kzero::VehicleSource::Day && v.vehicle_mode == kzero::ShiftVehicleMode::Specific &&
                                       v.vehicle && (!sd.vehicle || sd.vehicle->code != v.vehicle->code)
                                   ? Json(v.vehicle->code)
                                   : Json(nullptr);
        j["posizione_mezzo"] = sd.vehicle_source == kzero::VehicleSource::Day ? posizione(sd.vehicle_position()) : Json(nullptr);
        j["mezzo_previsto"] = sd.planned_vehicle && (sd.planned_vehicle != sd.vehicle || !sd.vehicle_verified) ? mezzo(*sd.planned_vehicle)
                                                                                                             : Json(nullptr);
        const bool senza_mezzo = impegna_il_mezzo && !sd.vehicle;
        j["senza_mezzo"] = sd.vehicle_verified ? Json(senza_mezzo) : Json(nullptr);
        j["motivo_senza_mezzo"] = sd.vehicle_verified && senza_mezzo ? Json(motivo_mezzo(sd)) : Json(nullptr);
        j["a_bordo_di"] = sd.aboard && sd.aboard_verified ? mezzo(*sd.aboard) : Json(nullptr);
        j["a_bordo_previsto"] = sd.aboard && !sd.aboard_verified ? mezzo(*sd.aboard) : Json(nullptr);
        Json competenze = Json::array();
        for (const kzero::Ref& c : v.competences) competenze.push_back(c.code);
        j["competenze_richieste"] = v.competences.empty() ? competenze : vista_.campo(v.src, "competenze_richieste", competenze, s.code);
        j["nota"] = v.note.empty() ? Json(nullptr) : Json(v.note);

        Json elementi = Json::array();
        for (std::size_t i = 0; i < sd.items.size() && !sd.has_cancelled; ++i) {
            const kzero::Minutes fermo = i == 0 ? 0 : std::max<kzero::Minutes>(0, sd.items[i].start - sd.items[i - 1].end);
            elementi.push_back(elemento(sd.items[i], fermo, s));
        }
        // K-048: le cose annullate restano al loro posto, o si tolgono (e i minuti fermi intorno passano a quella dopo); quelle saltate e quelle di un turno che non si fa non si elencano.
        std::optional<kzero::Minutes> finito;
        kzero::Minutes fermo = 0;
        for (const kzero::PlannedItem& i : sd.items) {
            if (!sd.has_cancelled || i.skipped || (sd.stays_home && !i.trip)) continue;
            if (!sd.stays_home && !i.outside) {
                if (finito) fermo += std::max<kzero::Minutes>(0, i.start - *finito);
                finito = std::max(finito.value_or(i.end), i.end);
            }
            if (i.cancelled && i.choices.view == kzero::CancelledView::Removed) continue;
            elementi.push_back(elemento(i, i.outside ? 0 : fermo, s));
            if (!i.outside) fermo = 0;
        }
        j["elementi"] = elementi;
        Json totali = Json::object();
        totali["km_pieni"] = arrotonda(kzero::loaded_km(sd), 3);
        totali["km_vuoti"] = arrotonda(kzero::empty_km(sd), 3);
        totali["pezzi_km_non_noti"] = kzero::unknown_km_parts(sd);
        totali["minuti_fermi"] = kzero::idle_minutes(sd);
        j["totali"] = totali;
        return j;
    }

private:
    const kzero::Planner& piano_;
    const kzero::Index& idx_;
    const Vista& vista_;
    kzero::TripNotices preavvisi_;   // K-048
    kzero::Day giorno_;
    Motivo motivo_ = Motivo::Visibile;
};

// Dettaglio di una persona (assenze) da mostrare solo con i dati personali.
Json personale(const Vista& vista, Json valore) { return vista.visibilita().personali ? valore : Json(kRiservato); }

// Cassaforte (K-010): cosa non e' verificato per chi non puo' aprire una classe. Senza i dati personali tutto il piano del giorno;
// senza i dati particolari (K-017) solo i turni il cui risultato dipende dal tipo di servizio: quanti (tra quelli mostrati).
Json non_verificato(const Visibilita& leggibili, std::size_t turni, std::size_t non_verificati) {
    Json nv = Json::array();
    if (!leggibili.personali)
        nv.push_back({{"servono", "personali"},
                      {"cosa", "chi fa i turni e con quali mezzi: dipende da assenze, disponibilita', abilitazioni e "
                               "autorizzazioni delle persone, che l'utente non puo' aprire"},
                      {"turni", nullptr}});
    if (!leggibili.particolari) {
        const std::string su = " su " + std::to_string(turni);
        const std::string cosa =
            turni == 0 ? std::string("nessun turno da mostrare")
            : non_verificati == 0
                ? "nessun turno" + su + ": chi li fa e con quali mezzi non dipende dagli usi dei mezzi e dalle autorizzazioni richiesti "
                                        "per tipo di servizio (dato particolare)"
                : "in " + std::to_string(non_verificati) + (non_verificati == 1 ? " turno" : " turni") + su +
                      " chi li fa o con quale mezzo, perche' dipende dagli usi dei mezzi e dalle autorizzazioni richiesti per tipo "
                      "di servizio (dato particolare), che l'utente non puo' aprire";
        nv.push_back({{"servono", "particolari"}, {"cosa", cosa}, {"turni", non_verificati}});
    }
    return nv;
}

Json in_json(const DefinizioneComando& comando, const Resoconto& r, const Parametri& par, const Vista& vista,
             const accesso::LetturaPerComando& cf) {
    const kzero::Package& p = r.lettura.pacchetto;
    const kzero::Planner piano(p);
    const kzero::Index& idx = piano.index();
    const kzero::Day d = *par.data;
    const Motivo motivo = !motivo_dei_turni_riservato(p, vista.visibilita()) ? Motivo::Visibile
                          : r.lettura.leggibili.particolari                    ? Motivo::Riservato
                                                                               : Motivo::NonVerificato;
    const Giornata g(piano, vista, d, motivo);

    Json j = documento(comando.schema);
    j["dati_inventati"] = p.manifest.invented;
    j["dati_personali_inclusi"] = vista.visibilita().personali;
    j["dati_particolari_inclusi"] = vista.visibilita().particolari;
    Json pacchetto = Json::object();
    pacchetto["codice"] = p.manifest.code;
    pacchetto["nome"] = p.manifest.name;
    pacchetto["livello"] = p.manifest.level == kzero::Level::Full ? "completo" : "solo_numeri";
    pacchetto["periodo"] = {{"dal", kzero::text_from_day(p.manifest.period.from)}, {"al", kzero::text_from_day(p.manifest.period.to)}};
    j["pacchetto"] = pacchetto;
    j["controllo"] = {{"errori", r.errori}, {"errori_del_piano", r.errori_del_piano}, {"avvisi", r.avvisi}};
    if (cf.cassaforte) {
        Json x = Json::object();
        x["utente"] = cf.utente;
        x["permessi"] = accesso::classi(cf.permessi.personali, cf.permessi.particolari);
        x["conservazione"] = cf.cassaforte->conservazione;
        x["conservazione_scaduta"] = cf.scaduta;
        // Gli avvisi dell'apertura (K-CTR-097, K-CTR-098): la giornata non elenca i problemi, questi si' (ogni apertura).
        Json avvisi = Json::array();
        for (const kzero::Problem& p : cf.avvisi) {
            const accesso::AvvisoMostrato a = accesso::mostra(p);
            avvisi.push_back({{"codice", a.codice}, {"messaggio", a.messaggio}});
        }
        x["avvisi"] = avvisi;
        j["cassaforte"] = x;
    } else {
        j["cassaforte"] = nullptr;
    }
    j["data"] = kzero::text_from_day(d);
    j["giorno_della_settimana"] = chiave_giorno(kzero::weekday_of(d));
    Json festivita = Json::array();
    for (const kzero::HolidayCalendar& h : p.holidays)
        for (const kzero::Holiday& f : h.days)
            if (f.day == d)
                festivita.push_back({{"calendario", h.code}, {"nome", f.name}, {"da_confermare", f.to_confirm}});
    j["festivita"] = festivita;
    // K-048: le corse da riorganizzare di quel giorno, tutte e sempre, qualunque sia il filtro.
    Json allarmi = Json::array();
    for (const kzero::Trip& t : p.trips)
        if (const kzero::Cancellation* c = piano.cancelled().on(t.code, d); c && c->state == kzero::CancelState::ToReorganize && !t.passages.empty())
            allarmi.push_back(annullate::corsa_json(*c, t, t.passages.front().time, t.passages.back().time, d));
    if (!allarmi.empty()) j["da_riorganizzare"] = allarmi;

    const kzero::Person* sola_persona = par.persona.empty() ? nullptr : idx.person(par.persona);
    const kzero::Vehicle* solo_mezzo = par.mezzo.empty() ? nullptr : idx.vehicle(par.mezzo);
    // I turni da mostrare: di una persona (fatti o previsti), di un mezzo (guidato, previsto, a bordo o scritto nel
    // turno) oppure tutti.
    const std::vector<kzero::ShiftDay> giorno = piano.day(d);
    std::vector<const kzero::ShiftDay*> scelti;
    for (const kzero::ShiftDay& sd : giorno) {
        const auto e = [](const auto* x, const auto* y) { return x && y && x->code == y->code; };
        const bool scritto = solo_mezzo && sd.version->vehicle_mode == kzero::ShiftVehicleMode::Specific && sd.version->vehicle &&
                             sd.version->vehicle->code == solo_mezzo->code;   // il mezzo scritto nel turno
        if (sola_persona && !e(sd.person, sola_persona) && !e(sd.planned, sola_persona)) continue;
        if (solo_mezzo && !e(sd.vehicle, solo_mezzo) && !e(sd.planned_vehicle, solo_mezzo) && !e(sd.aboard, solo_mezzo) && !scritto)
            continue;
        scelti.push_back(&sd);
    }
    Json vista_json = Json::object();
    vista_json["tipo"] = sola_persona ? "persona" : solo_mezzo ? "mezzo" : "tutti";
    vista_json["codice"] = sola_persona ? Json(sola_persona->code) : solo_mezzo ? Json(solo_mezzo->code) : Json(nullptr);
    j["vista"] = vista_json;
    if (sola_persona) {
        Json x = g.persona(*sola_persona);
        x["presa_servizio"] = sola_persona->base_place ? g.luogo(sola_persona->base_place->code) : Json(nullptr);
        x["mezzo_abituale"] = sola_persona->usual_vehicle ? Json(sola_persona->usual_vehicle->code) : Json(nullptr);
        Json assenze = Json::array();
        for (const kzero::Absence& a : p.absences)
            if (a.person.code == sola_persona->code && d >= a.days.from && d <= a.days.to)
                assenze.push_back({{"tipo", personale(vista, a.type.code)},
                                   {"dalle", a.start ? personale(vista, orario(*a.start)) : Json(nullptr)},
                                   {"alle", a.end ? personale(vista, orario(*a.end)) : Json(nullptr)}});
        x["assenze"] = assenze;
        j["persona"] = x;
    }
    if (solo_mezzo) {
        Json x = Giornata::mezzo(*solo_mezzo);
        Json fermi = Json::array();
        for (const kzero::VehicleStop& f : p.stops)
            if (f.vehicle.code == solo_mezzo->code && d >= f.days.from && d <= f.days.to)
                fermi.push_back({{"tipo", f.type.code},
                                 {"dalle", f.start ? Json(orario(*f.start)) : Json(nullptr)},
                                 {"alle", f.end ? Json(orario(*f.end)) : Json(nullptr)}});
        x["fermi"] = fermi;
        j["mezzo"] = x;
    }

    // K-017: i totali contano solo cio' che e' certo. Un risultato non verificato (la persona, il mezzo) resta fuori: scoperti e
    // senza mezzo sono quelli certi, le persone e i mezzi quelli che fanno o usano il turno con certezza, i km della persona o del
    // mezzo quelli dei turni che fa o in cui e' usato con certezza. I km di tutti i turni da autista e i tempi fermi dei turni
    // mostrati non dipendono dal piano (i turni mostrati si scelgono per la persona o il mezzo previsti).
    Json turni = Json::array();
    int scoperti = 0, senza_mezzo = 0, non_verificati = 0;
    long long fermi = 0;
    double pieni = 0.0, vuoti = 0.0;
    int pezzi_non_noti = 0;
    std::set<kzero::Code> persone, mezzi;
    for (const kzero::ShiftDay* p_sd : scelti) {
        const kzero::ShiftDay& sd = *p_sd;
        const auto e = [](const auto* x, const auto* y) { return x && y && x->code == y->code; };
        Json t = g.turno(sd);
        scoperti += t.at("scoperto") == true ? 1 : 0;
        senza_mezzo += t.at("senza_mezzo") == true ? 1 : 0;
        non_verificati += sd.verified() ? 0 : 1;
        fermi += kzero::idle_minutes(sd);
        // I km sono quelli dei mezzi guidati: della persona, del mezzo o di tutti i turni da autista del giorno.
        const bool guidato = sd.shift->role == kzero::ShiftRole::Driver &&
                             (!sola_persona || (e(sd.person, sola_persona) && sd.person_verified)) &&
                             (!solo_mezzo || (e(sd.vehicle, solo_mezzo) && sd.vehicle_verified));
        if (guidato) {
            pieni += kzero::loaded_km(sd);
            vuoti += kzero::empty_km(sd);
            pezzi_non_noti += kzero::unknown_km_parts(sd);
        }
        if (sd.person && sd.person_verified) persone.insert(sd.person->code);
        if (sd.vehicle && sd.vehicle_verified) mezzi.insert(sd.vehicle->code);
        turni.push_back(t);
    }
    j["non_verificato"] = non_verificato(r.lettura.leggibili, scelti.size(), static_cast<std::size_t>(non_verificati));
    Json totali = Json::object();
    totali["turni"] = turni.size();
    totali["scoperti"] = scoperti;
    totali["senza_mezzo"] = senza_mezzo;
    totali["non_verificati"] = non_verificati;
    totali["persone"] = persone.size();
    totali["mezzi"] = mezzi.size();
    totali["km_pieni"] = arrotonda(pieni, 3);
    totali["km_vuoti"] = arrotonda(vuoti, 3);
    totali["pezzi_km_non_noti"] = pezzi_non_noti;
    totali["minuti_fermi"] = fermi;
    j["turni"] = turni;
    j["totali"] = totali;
    return j;
}

// --- Il testo, scritto dal documento JSON -----------------------------------------------------------------------

// "L-RIMESSA-ALFA (Valfonda, rimessa Autoservizi Alfa)": il nome solo se si vede e non e' il codice.
std::string luogo_testo(const Json& l) {
    const std::string codice = l.at("codice").get<std::string>();
    const Json& nome = l.at("nome");
    if (nome.is_null() || nome == l.at("codice")) return codice;
    return codice + " (" + nome.get<std::string>() + ")";
}

std::string persona_testo(const Json& x) {
    std::string t = x.at("codice").get<std::string>();
    if (!x.at("nome").is_null() && x.at("nome") != x.at("codice")) t += " " + x.at("nome").get<std::string>();
    if (x.at("ipotetica").get<bool>()) t += " (ipotetica)";
    return t;
}

std::string mezzo_testo(const Json& v) {
    std::string t = v.at("codice").get<std::string>() + " (" + v.at("targa").get<std::string>() + ", " +
                    v.at("categoria").get<std::string>() + ", " + testo(v.at("posti")) + " posti";
    if (v.at("posti_in_piedi").get<int>() > 0) t += " + " + testo(v.at("posti_in_piedi")) + " in piedi";
    if (!v.at("uso").is_null()) t += ", uso " + v.at("uso").get<std::string>();
    t += ")";
    if (v.at("scorta").get<bool>()) t += " (di scorta)";
    if (v.at("ipotetico").get<bool>()) t += " (ipotetico)";
    return t;
}

std::string calendario_testo(const Json& c) {
    std::string t = c.at("codice").get<std::string>();
    if (!c.at("nome").is_null()) t += " \"" + c.at("nome").get<std::string>() + "\"";
    return t;
}

// "nessuno scoperto", "1 scoperto", "2 scoperti".
std::string quanti_turni(long long n, const char* uno, const char* molti) {
    return n == 0 ? std::string("nessuno ") + uno : std::to_string(n) + " " + (n == 1 ? uno : molti);
}

std::string posizione_testo(const Json& p) {
    return p.is_null() ? std::string() : " (" + p.at("file").get<std::string>() + " " + p.at("puntatore").get<std::string>() + ")";
}

std::string km_testo(const Json& pieni, const Json& vuoti) {
    if (pieni.is_null() || vuoti.is_null()) return "km non noti (corsa da scheda: i capi del pezzo non hanno tutti dei km, K-CTR-172)";
    return "km a pieno " + testo(pieni) + ", a vuoto " + testo(vuoti);
}

// I totali dei km (K-022): con pezzi di corse da scheda con i km non noti la somma dei km noti e' un minimo, e lo si dice.
std::string km_totali_testo(const Json& tot) {
    if (tot.at("pezzi_km_non_noti").get<long long>() == 0) return km_testo(tot.at("km_pieni"), tot.at("km_vuoti"));
    return "km a pieno almeno " + testo(tot.at("km_pieni")) + ", a vuoto almeno " + testo(tot.at("km_vuoti"));
}
// "1 pezzo con i km non noti", "2 pezzi con i km non noti"; vuoto se sono tutti noti.
std::string pezzi_non_noti_testo(const Json& tot) {
    const long long n = tot.at("pezzi_km_non_noti").get<long long>();
    return n == 0 ? std::string() : std::to_string(n) + (n == 1 ? " pezzo con i km non noti" : " pezzi con i km non noti");
}

// non_si_fa: per ogni corsa annullata, il motivo e chi l'ha confermata.
void elemento_testo(std::string& t, const Json& e, const std::map<std::string, std::string>& non_si_fa) {
    const long long fermo = e.at("fermo_prima_minuti").get<long long>();
    if (fermo > 0) t += "                (fermo " + durata(fermo) + ")\n";
    const std::string orari = "   " + e.at("inizio").get<std::string>() + "-" + e.at("fine").get<std::string>() + "  ";
    // K-048: una corsa che non si fa e' una riga sola; senza conferma, o da riorganizzare, resta intera: chi la fa si presenta.
    const std::string annullata = e.contains("annullata") ? e.at("annullata").get<std::string>() : std::string();
    const std::string segno = annullata.empty() ? "" : annullata == "non_si_fa" ? "NON SI FA: " : annullata == "da_riorganizzare" ? "DA RIORGANIZZARE: " : "SENZA CONFERMA, presentarsi comunque: ";
    if (e.at("tipo") == "attivita") {
        t += orari + segno + (e.at("nome").is_null() ? std::string("attivita'") : e.at("nome").get<std::string>()) + " (" +
             e.at("attivita").get<std::string>() + ")";
        if (e.at("verso").is_null()) t += ", a " + luogo_testo(e.at("luogo"));
        else t += ", da " + luogo_testo(e.at("luogo")) + " a " + luogo_testo(e.at("verso"));
        if (e.at("km_vuoti").get<double>() > 0) t += ", km a vuoto " + testo(e.at("km_vuoti"));
        if (!e.at("usa_il_mezzo").get<bool>()) t += ", senza il mezzo";
        if (e.contains("ora_solita")) t += " (di solito alle " + e.at("ora_solita").get<std::string>() + ")";
        if (!e.at("nota").is_null()) t += ". Nota: " + e.at("nota").get<std::string>();
        t += "\n";
        return;
    }
    t += orari + segno + "corsa " + e.at("corsa").get<std::string>();
    if (!e.at("nome").is_null()) t += " \"" + e.at("nome").get<std::string>() + "\"";
    if (!e.at("intera").get<bool>()) t += ", solo un pezzo (cambio dell'autista)";
    if (e.contains("preavvisi")) t += "; " + preavvisi::della_corsa_testo(e.at("preavvisi"));   // K-048
    if (annullata == "non_si_fa") {
        t += "; km 0 (annullata)" + (non_si_fa.count(e.at("corsa").get<std::string>()) ? ". " + non_si_fa.at(e.at("corsa").get<std::string>()) : std::string()) + "\n";
        return;
    }
    t += "\n";
    std::string servizi;
    for (const auto& s : e.at("servizi")) {
        servizi += (servizi.empty() ? "" : "; ") + s.at("codice").get<std::string>() + " (tipo " + testo(s.at("tipo")) +
                   ", contratto " + testo(s.at("contratto")) + ", committente " + testo_committente(s) + ")";
    }
    const Json& cal = e.at("calendario");
    t += "                servizi " + servizi + "\n";
    if (!e.at("modo").is_null()) t += "                modo " + testo_modo_corsa(e.at("modo")) + "\n";
    t += "                calendario " + calendario_testo(cal) + ", " + testo(cal.at("giorni_nel_periodo")) + " giorni nel periodo; " +
         (annullata.empty() ? km_testo(e.at("km_pieni"), e.at("km_vuoti")) : std::string("km 0 (annullata)"));
    if (!e.at("assistente").is_null()) t += "; assistente fornito da" + std::string(e.at("assistente") == "azienda" ? "ll'azienda" : "l committente");
    t += "\n";
    for (const auto& ps : e.at("passaggi")) {
        t += "      " + ps.at("orario").get<std::string>() + "  " + ps.at("luogo").get<std::string>();
        if (!ps.at("nome_luogo").is_null() && ps.at("nome_luogo") != ps.at("luogo")) t += "  " + ps.at("nome_luogo").get<std::string>();
        if (!ps.at("partenza").is_null()) t += "  riparte " + ps.at("partenza").get<std::string>();
        if (ps.at("transito").get<bool>()) t += "  transito";
        if (ps.at("salgono").get<int>() > 0) t += "  salgono " + testo(ps.at("salgono"));
        if (ps.at("scendono").get<int>() > 0) t += "  scendono " + testo(ps.at("scendono"));
        if (!ps.at("assistente").is_null()) t += "  " + ps.at("assistente").get<std::string>() + " l'assistente";
        for (const auto& h : ps.at("trasbordi"))
            t += std::string("  ") + (h.at("azione") == "consegna" ? "consegna" : "riceve") + " il trasbordo " +
                 h.at("codice").get<std::string>() + " (" + testo(h.at("persone")) + ")";
        if (ps.at("km_pieni").is_number() && ps.at("km_pieni").get<double>() > 0) t += "  km a pieno " + testo(ps.at("km_pieni"));
        if (ps.at("km_vuoti").is_number() && ps.at("km_vuoti").get<double>() > 0) t += "  km a vuoto " + testo(ps.at("km_vuoti"));
        t += "  a bordo " + (ps.at("a_bordo").is_null() ? std::string("non noto") : testo(ps.at("a_bordo"))) + "\n";
    }
}

std::string assegnazione_testo(const Json& a) {
    const std::string modo = a.at("modo").get<std::string>();
    if (modo == "rotazione")
        return "rotazione " + a.at("rotazione").get<std::string>() + ", passo " + testo(a.at("passo")) + posizione_testo(a.at("posizione"));
    if (modo == "servizio_fisso") return "servizio fisso " + a.at("servizio_fisso").get<std::string>() + posizione_testo(a.at("posizione"));
    if (modo == "giorno") return "assegnazione del singolo giorno" + posizione_testo(a.at("posizione"));
    return "nessuna";
}

void turno_testo(std::string& t, const Json& x) {
    t += "\n" + x.at("codice").get<std::string>();
    if (!x.at("nome").is_null()) t += " \"" + x.at("nome").get<std::string>() + "\"";
    t += (x.at("inizio").is_null() ? std::string("  non si fa") : "  " + x.at("inizio").get<std::string>() + "-" + x.at("fine").get<std::string>() + " (" +
         durata(x.at("durata_minuti").get<long long>()) + ")") + "  azienda " + x.at("azienda").get<std::string>() + ", " +
         testo(x.at("ruolo")) + "\n";
    std::map<std::string, std::string> non_si_fa;
    if (x.contains("annullate")) {   // K-048: in testa al turno
        for (const std::string& r : annullate::turno_testo(x.at("annullate"))) t += "   " + r + "\n";
        for (const Json& c : x.at("annullate").at("corse"))
            if (c.at("stato") == "non_si_fa")
                non_si_fa[c.at("corsa").get<std::string>()] = "Motivo: " + c.at("motivo").get<std::string>() + ". Confermata da: " + c.at("conferma").at("da").get<std::string>() + ", il " +
                                                              c.at("conferma").at("data").get<std::string>() + " alle " + c.at("conferma").at("ora").get<std::string>();
    }
    if (x.contains("preavvisi"))
        for (const std::string& r : preavvisi::del_turno_testo(x.at("preavvisi"))) t += "   " + r + "\n";
    // K-017: i risultati non verificati (dipendono dal tipo di servizio) con la persona e il mezzo previsti.
    const Json& nv = x.at("non_verificato");
    if (!nv.is_null()) {
        std::vector<std::string> cosa;
        if (nv.at("persona").get<bool>()) cosa.push_back("la persona");
        if (nv.at("mezzo").get<bool>()) cosa.push_back("il mezzo");
        if (nv.at("a_bordo").get<bool>()) cosa.push_back("il mezzo a bordo");
        std::string elenco;
        for (std::size_t i = 0; i < cosa.size(); ++i) elenco += (i == 0 ? "" : i + 1 == cosa.size() ? " e " : ", ") + cosa[i];
        t += "   NON VERIFICATO: " + elenco + (cosa.size() == 1 ? " dipende" : " dipendono") + " dal tipo di servizio (dato particolare).\n";
    }
    if (x.at("scoperto").is_null()) {
        t += "   Persona: non verificata - prevista " + persona_testo(x.at("persona_prevista")) + ", " +
             assegnazione_testo(x.at("assegnazione")) + "\n";
    } else if (x.at("scoperto").get<bool>()) {
        t += "   Persona: nessuna - TURNO SCOPERTO: " + x.at("motivo_scoperto").get<std::string>() + "\n";
        if (!x.at("persona_prevista").is_null())
            t += "   Prevista: " + persona_testo(x.at("persona_prevista")) + ", " + assegnazione_testo(x.at("assegnazione")) + "\n";
    } else if (x.at("persona").is_null()) {   // K-048: nessuno, e niente da fare
        t += "   Persona: nessuna\n";
    } else {
        t += "   Persona: " + persona_testo(x.at("persona")) + ", " + assegnazione_testo(x.at("assegnazione")) + "\n";
    }
    const std::string da = x.at("mezzo_da").get<std::string>();
    if (x.at("senza_mezzo").is_null()) {
        t += "   Mezzo: non verificato - previsto " + mezzo_testo(x.at("mezzo_previsto")) + ", " +
             (da == "abituale" ? std::string("mezzo abituale della persona") : std::string("scritto nel turno")) + "\n";
    } else if (!x.at("mezzo").is_null()) {
        t += "   Mezzo: " + mezzo_testo(x.at("mezzo")) + ", " +
             (da == "giorno"     ? "assegnazione del singolo giorno" + posizione_testo(x.at("posizione_mezzo")) +
                                   (x.at("mezzo_del_turno").is_null()
                                        ? std::string()
                                        : ", al posto di " + x.at("mezzo_del_turno").get<std::string>() + " scritto nel turno")
              : da == "abituale" ? std::string("mezzo abituale della persona")
                                 : std::string("scritto nel turno")) +
             "\n";
    } else if (x.at("senza_mezzo").get<bool>()) {
        t += "   Mezzo: nessuno - TURNO SENZA MEZZO: " + x.at("motivo_senza_mezzo").get<std::string>() + "\n";
    } else if (!x.at("a_bordo_di").is_null()) {
        t += "   A bordo del mezzo: " + mezzo_testo(x.at("a_bordo_di")) + " (il mezzo del turno dell'autista)\n";
    } else if (!x.at("a_bordo_previsto").is_null()) {
        t += "   A bordo del mezzo: non verificato - previsto " + mezzo_testo(x.at("a_bordo_previsto")) +
             " (il mezzo del turno dell'autista)\n";
    } else {
        t += "   Mezzo: nessuno (il turno non usa un mezzo)\n";
    }
    const Json& cal = x.at("calendario");
    t += "   Calendario " + calendario_testo(cal) + "; il turno c'e' in " + testo(x.at("giorni_nel_periodo")) + " giorni del periodo\n";
    const Json& comp = x.at("competenze_richieste");
    if (!comp.is_array() || !comp.empty()) {
        std::string c;
        if (comp.is_array())
            for (const auto& k : comp) c += (c.empty() ? "" : ", ") + k.get<std::string>();
        else
            c = testo(comp);
        t += "   Competenze richieste: " + c + "\n";
    }
    t += "   Comincia a " + luogo_testo(x.at("luogo_inizio")) + ", finisce a " + luogo_testo(x.at("luogo_fine")) + "\n";
    if (!x.at("nota").is_null()) t += "   Nota: " + x.at("nota").get<std::string>() + "\n";
    if (!x.at("inizio").is_null())   // "non viene": le corse sono gia' in testa
        for (const auto& e : x.at("elementi")) elemento_testo(t, e, non_si_fa);
    const Json& tot = x.at("totali");
    const std::string pezzi = pezzi_non_noti_testo(tot);
    t += "   Totale del turno: " + km_totali_testo(tot) + (pezzi.empty() ? std::string() : " (" + pezzi + ")") + "; fermo " +
         durata(tot.at("minuti_fermi").get<long long>()) + ".\n";
}

std::string in_testo(const Json& j) {
    std::string t;
    const Json& pk = j.at("pacchetto");
    const std::string giorno = j.at("giorno_della_settimana").get<std::string>();
    const std::string apostrofo = giorno == "sabato" || giorno == "domenica" ? "" : "'";
    t += "Giornata del " + j.at("data").get<std::string>() + ", " + giorno + apostrofo + " - pacchetto " +
         pk.at("codice").get<std::string>() + " \"" + pk.at("nome").get<std::string>() + "\"" +
         (j.at("dati_inventati").get<bool>() ? " (dati inventati)" : "") + "\n";
    if (j.contains("da_riorganizzare"))   // K-048: prima di tutto
        for (const Json& c : j.at("da_riorganizzare")) t += annullate::corsa_testo(c) + "\n";
    if (!j.at("cassaforte").is_null()) {
        const Json& c = j.at("cassaforte");
        std::string permessi;
        for (const auto& x : c.at("permessi")) permessi += (permessi.empty() ? "dati " : " e ") + x.get<std::string>();
        t += "Cassaforte aperta dall'utente " + c.at("utente").get<std::string>() + " (" + permessi + ").\n";
        for (const auto& a : c.at("avvisi"))
            t += "Avviso " + a.at("codice").get<std::string>() + ": " + a.at("messaggio").get<std::string>() + "\n";
    }
    for (const auto& x : j.at("non_verificato"))
        t += "Non verificato (servono i dati " + x.at("servono").get<std::string>() + "): " + x.at("cosa").get<std::string>() + ".\n";
    const Json& v = j.at("vista");
    if (v.at("tipo") == "persona") {
        const Json& x = j.at("persona");
        t += "Persona " + persona_testo(x) + ", azienda " + x.at("azienda").get<std::string>();
        if (!x.at("presa_servizio").is_null()) t += ", presa servizio a " + luogo_testo(x.at("presa_servizio"));
        if (!x.at("mezzo_abituale").is_null()) t += ", mezzo abituale " + x.at("mezzo_abituale").get<std::string>();
        t += "\n";
        for (const auto& a : x.at("assenze")) {
            t += "Assenza: " + testo(a.at("tipo"));
            if (!a.at("dalle").is_null()) t += ", dalle " + testo(a.at("dalle")) + " alle " + testo(a.at("alle"));
            else t += ", tutto il giorno";
            t += "\n";
        }
    } else if (v.at("tipo") == "mezzo") {
        const Json& x = j.at("mezzo");
        t += "Mezzo " + mezzo_testo(x) + ", azienda " + x.at("azienda").get<std::string>() + "\n";
        for (const auto& f : x.at("fermi")) {
            t += "Fermo: " + f.at("tipo").get<std::string>();
            if (!f.at("dalle").is_null()) t += ", dalle " + testo(f.at("dalle")) + " alle " + testo(f.at("alle"));
            else t += ", tutto il giorno";
            t += "\n";
        }
    } else {
        t += "Tutti i turni del giorno\n";
    }
    std::string feste;
    for (const auto& f : j.at("festivita"))
        feste += (feste.empty() ? "" : ", ") + f.at("nome").get<std::string>() + " (" + f.at("calendario").get<std::string>() +
                 (f.at("da_confermare").get<bool>() ? ", da confermare" : "") + ")";
    t += "Festivita': " + (feste.empty() ? std::string("nessuna") : feste) + ".\n";
    const long long del_piano = j.at("controllo").at("errori_del_piano").get<long long>();
    t += "Controllo del pacchetto: " + quanti(j.at("controllo").at("errori").get<long long>(), "errore", "errori") +
         (del_piano > 0 ? " (" + std::to_string(del_piano) + " del piano degli orari, che non bloccano)" : std::string()) + ", " +
         quanti(j.at("controllo").at("avvisi").get<long long>(), "avviso", "avvisi") + " (dettagli con kzero controlla).\n";
    t += std::string("Dati personali: ") + (j.at("dati_personali_inclusi").get<bool>() ? "mostrati" : "sostituiti dal codice") +
         "; dati particolari: " + (j.at("dati_particolari_inclusi").get<bool>() ? "mostrati" : "riservati") + ".\n";
    if (j.at("turni").empty()) t += "\nNessun turno in questo giorno.\n";
    for (const auto& x : j.at("turni")) turno_testo(t, x);
    const Json& tot = j.at("totali");
    const long long non_verificati = tot.at("non_verificati").get<long long>();
    t += "\nTotali: " + quanti(tot.at("turni").get<long long>(), "turno", "turni") + " (" +
         quanti_turni(tot.at("scoperti").get<long long>(), "scoperto", "scoperti") + ", " +
         quanti_turni(tot.at("senza_mezzo").get<long long>(), "senza mezzo", "senza mezzo") +
         (non_verificati > 0 ? ", " + quanti(non_verificati, "non verificato", "non verificati") : std::string()) + "), " +
         (tot.at("persone").get<long long>() == 0 ? std::string("nessuna persona")
                                                   : quanti(tot.at("persone").get<long long>(), "persona", "persone")) +
         ", " +
         quanti(tot.at("mezzi").get<long long>(), "mezzo", "mezzi") + "; " + km_totali_testo(tot) +
         " (dei mezzi guidati" + std::string(v.at("tipo") == "persona" ? " dalla persona" : v.at("tipo") == "mezzo" ? ": solo questo mezzo" : "") +
         (pezzi_non_noti_testo(tot).empty() ? std::string() : "; " + pezzi_non_noti_testo(tot)) + "); fermi " + durata(tot.at("minuti_fermi").get<long long>()) + ".\n";
    return t;
}

}  // namespace

Risultato esegui_giornata(const DefinizioneComando& comando, const Parametri& parametri) {
    const std::string& cartella = parametri.argomenti.at(0);
    std::string nota = "giornata del " + kzero::text_from_day(*parametri.data);
    if (!parametri.persona.empty()) nota += ", persona " + parametri.persona;
    if (!parametri.mezzo.empty()) nota += ", mezzo " + parametri.mezzo;
    return giornata_su(comando, parametri, accesso::leggi_per_comando(cartella, parametri, comando.nome, nota));
}

Risultato giornata_su(const DefinizioneComando& comando, const Parametri& parametri, accesso::LetturaPerComando lc) {
    const std::string& cartella = parametri.argomenti.at(0);
    const Visibilita visibilita = lc.visibilita;
    const Resoconto r = controlla_lettura(std::move(lc.lettura), visibilita);
    // Solo gli errori nei dati bloccano: gli errori del piano (K-011, le regole sugli orari) no, perche' la giornata serve
    // proprio a correggerli (DECISIONI.md).
    if (r.errori_nei_dati() > 0)
        throw ErroreKZero(Errore::PacchettoConErrori,
                          "Il pacchetto ha " + quanti(r.errori_nei_dati(), "errore", "errori") +
                              " nei dati: la giornata non si mostra, perche' sarebbe falsata. Correggere prima gli errori: "
                              "kzero controlla " + cartella + (lc.utente.empty() ? "" : " --utente " + lc.utente));
    const kzero::Package& p = r.lettura.pacchetto;
    const kzero::Day d = *parametri.data;
    if (d < p.manifest.period.from || d > p.manifest.period.to)
        throw ErroreKZero(Errore::DataFuoriPeriodo, "La data " + kzero::text_from_day(d) + " e' fuori dal periodo del pacchetto " +
                                                        p.manifest.code + " (dal " + kzero::text_from_day(p.manifest.period.from) +
                                                        " al " + kzero::text_from_day(p.manifest.period.to) + ").");
    const kzero::Index idx(p);
    if (!parametri.persona.empty() && !idx.person(parametri.persona))
        throw ErroreKZero(Errore::ElementoNonTrovato, "La persona " + parametri.persona + " non c'e' nel pacchetto " + p.manifest.code +
                                                          " (persone.json).");
    if (!parametri.mezzo.empty() && !idx.vehicle(parametri.mezzo))
        throw ErroreKZero(Errore::ElementoNonTrovato, "Il mezzo " + parametri.mezzo + " non c'e' nel pacchetto " + p.manifest.code +
                                                          " (mezzi.json).");
    const Json j = in_json(comando, r, parametri, Vista(r.lettura, visibilita), lc);
    return {parametri.formato == Formato::Json ? testo_json(j) : in_testo(j), 0};
}

}  // namespace kzero::api
